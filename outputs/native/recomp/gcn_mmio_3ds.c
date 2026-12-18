#include "gcn_mmio_3ds.h"
#include "gcn_guest_clock.h"
#include "gcn_boot_log.h"
#include "gcn_runtime_3ds.h"
#include "gcn_pica_frames.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdatomic.h>

/* INT_DI, as used by the upstream PI interrupt controller. */
enum { PI_DI = 0x00000004u, PI_SI = 0x00000008u, PI_EXI = 0x00000010u, PI_AI = 0x00000020u, PI_DSP = 0x00000040u, PI_VI = 0x00000100u, PI_PE_TOKEN=0x200,PI_PE_FINISH=0x400,PI_CP=0x800 };
static MkddMmio *active;
static struct { MkddMmio *owner;MkddGxFifo *gx;MkddDsp *dsp;MkddAi *ai;MkddVi *vi;MkddExi *exi;MkddSi *si;MkddPe *pe; } wired;
uint8_t g_gp_buf[64];
uint32_t g_gp_len;
volatile uint32_t g_mkdd_gx_parse_errors;
extern volatile unsigned g_mkdd_fifo_failure_reason;
static atomic_flag gp_lock=ATOMIC_FLAG_INIT;
static int cp_address(uint32_t a) { return (a&0xffffffc0u)==0xcc000000u && !(a&1); }
static int cp_metric_read16(uint32_t a,uint16_t *value) {
    if ((a&0xffffffc0u)!=0xcc000040u || (a&1) || a>0xcc000066u) return 0;
    /* Dolphin's CP backend reports the performance counters as fixed zeroes
       and CLKS_PER_VTX_OUT as four; these counters are not modeled here. */
    *value=(a==0xcc000064u)?4:0;
    return 1;
}
static uint32_t unbound_read(const char *device,uint32_t address) {
    char line[96];
    snprintf(line,sizeof line,"Unbound %s read at %08lX; returning reset value",device,(unsigned long)address);
    mkdd_boot_log(line);
    return 0;
}
static uint16_t cp_read(uint32_t a) { return active->cp_regs[(a&0x3e)>>1]; }
static void cp_write(uint32_t a,uint16_t v) {
    unsigned r=(a&0x3e)>>1;
    /* CP clear acknowledges status bits; other registers are simple latches
       because the GX parser, rather than a physical GP, consumes commands. */
    if (r==2) active->cp_regs[0]&=(uint16_t)~v;
    else active->cp_regs[r]=v;
}
void gp_flush_line(void) {
    if (!active || !active->gx) abort();
    g_mkdd_fifo_failure_reason=0;
    if (!mkdd_gx_fifo_feed(active->gx,g_gp_buf,g_gp_len)) {
        static unsigned reported;
        if (reported++<32) {
            MkddGxFifo *gx=active->gx;
            char line[220];
            snprintf(line,sizeof line,
                "GX FIFO failure: reason=%u chunk=%lu first=%02X pending=%lu pending_op=%02X vertices=%u vertex_bytes=%lu/%lu discard=%lu list_depth=%u",
                g_mkdd_fifo_failure_reason,(unsigned long)g_gp_len,g_gp_len?g_gp_buf[0]:0,
                (unsigned long)gx->pending_size,gx->pending_size?gx->pending[0]:0,
                gx->vertices_remaining,(unsigned long)gx->vertex_received,
                (unsigned long)gx->vertex_size,(unsigned long)gx->discarded_vertex_bytes,
                gx->display_list_depth);
            mkdd_boot_log(line);
        }
        /* A renderer gap or a bad display-list command should lose that GX
           chunk, not terminate the whole game process. Reset partial command
           state so later FIFO writes can still render subsequent frames. */
        __atomic_add_fetch(&g_mkdd_gx_parse_errors,1,__ATOMIC_RELAXED);
        mkdd_gx_fifo_abort_frame(active->gx);
    }
    g_gp_len=0;
}
static void gp_lock_acquire(void) { while (atomic_flag_test_and_set_explicit(&gp_lock,memory_order_acquire)) {} }
static void gp_lock_release(void) { atomic_flag_clear_explicit(&gp_lock,memory_order_release); }
extern volatile unsigned mkdd_native_course_id,mkdd_native_course_enable;
unsigned mkdd_native_course_fast_calls;
int mkdd_native_course_camera(const uint8_t *source,unsigned course) {
    if(!source||!mkdd_native_course_enable||course!=mkdd_native_course_id||
       !mkdd_pica_native_course_available(course))return 0;
    gp_lock_acquire();
    MkddGxFifo *f=active?active->gx:NULL;
    if(!f || f->display_list_depth){gp_lock_release();return 0;}
    if(g_gp_len)gp_flush_line();
    if(f->pending_size||f->vertices_remaining||f->vertex_received||f->discarded_vertex_bytes||f->xf_registers[0x26]){
        gp_lock_release();return 0;
    }
    float view[12],projection[6];
    for(unsigned i=0;i<12;i++){uint32_t word;memcpy(&word,source+4*i,4);word=__builtin_bswap32(word);memcpy(view+i,&word,4);}
    for(unsigned i=0;i<6;i++){uint32_t word=f->xf_registers[0x20+i];memcpy(projection+i,&word,4);}
    gp_lock_release();
    for(unsigned i=0;i<12;i++)if(!isfinite(view[i]))return 0;
    for(unsigned i=0;i<6;i++)if(!isfinite(projection[i]))return 0;
    /* Reject stale, identity or non-perspective projection state. */
    if(fabsf(projection[0])<.01f||fabsf(projection[2])<.01f||projection[5]>=0)return 0;
    int submitted=mkdd_pica_native_course_active(view,projection);
    if(submitted)++mkdd_native_course_fast_calls;
    return submitted;
}
/* Native matrix submission, serialized with scalar gather-pipe stores.
   Drain preceding commands first. Never consume an unfinished command. */
uint32_t mkdd_xf_uploads[3];
unsigned mkdd_palette_pairs;
int mkdd_palette_commit(const float *m,unsigned slot,unsigned norm) {
    if(slot>=10 || norm>=10)return 0;
    gp_lock_acquire();
    MkddGxFifo *f=active?active->gx:NULL;
    if(!f || f->display_list_depth){gp_lock_release();return 0;}
    if(g_gp_len)gp_flush_line();
    if(f->pending_size || f->vertices_remaining || f->discarded_vertex_bytes ||
       f->vertex_received || f->display_list_depth){gp_lock_release();return 0;}
    /* XF register words are host order. Keep both vertex-cache boundaries. */
    memcpy(f->xf_memory+12*slot,m,48);
    for(unsigned j=0;j<3;j++)memcpy(f->xf_memory+1024+9*norm+3*j,m+4*j,12);
    f->transform_epoch+=2;
    ++mkdd_palette_pairs;
    gp_lock_release();
    return 1;
}
int mkdd_direct_xf(const uint8_t *src,unsigned row,unsigned cols,unsigned rows) {
    if(!src || row>=2048 || (cols!=3 && cols!=4) || (rows!=2 && rows!=3) ||
       cols*rows>2048-row)return 0;
    gp_lock_acquire();
    MkddGxFifo *f=active?active->gx:NULL;
    if(!f || f->display_list_depth){gp_lock_release();return 0;}
    if(g_gp_len)gp_flush_line();
    if(f->pending_size || f->vertices_remaining || f->discarded_vertex_bytes ||
       f->vertex_received || f->display_list_depth){
        gp_lock_release();
        __atomic_fetch_add(&mkdd_xf_uploads[2],1,__ATOMIC_RELAXED);
        return 0;
    }
    unsigned changed=0;
    for(unsigned y=0;y<rows;y++)for(unsigned x=0;x<cols;x++){
        uint32_t word;
        memcpy(&word,src+16*y+4*x,4);
        word=__builtin_bswap32(word);
        changed|=f->xf_memory[row]^word;
        f->xf_memory[row++]=word;
    }
    /* A load is also a vertex-cache boundary, even for identical matrices. */
    ++f->transform_epoch;
    gp_lock_release();
    __atomic_fetch_add(&mkdd_xf_uploads[!changed],1,__ATOMIC_RELAXED);
    return 1;
}
/* Return zero only if no part of the new list was consumed. A failed
   nested command may already have issued draws and must never be replayed. */
/* J3D shape CP setup. Commit the complete set under one FIFO lock.
   Decline before writing any CP register if a partial command is active. */
int mkdd_direct_shape(unsigned pos,unsigned norm,unsigned color,int use_norm,
                      unsigned pos_mtx,unsigned nrm_mtx) {
    gp_lock_acquire();
    MkddGxFifo *f=active?active->gx:NULL;
    if(!f || f->display_list_depth){gp_lock_release();return 0;}
    if(g_gp_len)gp_flush_line();
    if(f->pending_size || f->vertices_remaining || f->discarded_vertex_bytes ||
       f->vertex_received || f->display_list_depth){gp_lock_release();return 0;}
    f->cp[0xa0]=pos&0x7fffffffu;
    if(use_norm)f->cp[0xa1]=norm&0x7fffffffu;
    f->cp[0xa2]=color&0x7fffffffu;
    f->cp[0xac]=pos_mtx&0x3fffffffu;f->cp[0xbc]=48;
    f->cp[0xad]=nrm_mtx&0x3fffffffu;f->cp[0xbd]=36;
    f->transform_epoch+=6+use_norm;
    gp_lock_release();
    return 1;
}
int mkdd_direct_array(unsigned i,uint32_t addr,unsigned stride) {
    if(i>=16)return 0;
    gp_lock_acquire();
    MkddGxFifo *f=active?active->gx:NULL;
    if(!f || f->display_list_depth){gp_lock_release();return 0;}
    if(g_gp_len)gp_flush_line();
    if(f->pending_size || f->vertices_remaining || f->discarded_vertex_bytes ||
       f->vertex_received || f->display_list_depth){gp_lock_release();return 0;}
    f->cp[0xa0+i]=addr;
    f->cp[0xb0+i]=stride;
    f->transform_epoch+=2;
    gp_lock_release();
    return 1;
}
int mkdd_submit_list(uint32_t address,uint32_t size) {
    gp_lock_acquire();
    MkddGxFifo *f=active?active->gx:NULL;
    if(!f || f->display_list_depth){gp_lock_release();return 0;}
    if(g_gp_len)gp_flush_line();
    if(f->pending_size || f->vertices_remaining || f->vertex_received || f->discarded_vertex_bytes){
        gp_lock_release();return 0;
    }
    g_mkdd_fifo_failure_reason=0;
    if(!mkdd_gx_run_list(f,address,size)){
        __atomic_add_fetch(&g_mkdd_gx_parse_errors,1,__ATOMIC_RELAXED);
        mkdd_gx_fifo_abort_frame(f);
    }
    gp_lock_release();
    return 1;
}
static int gp_append(const uint8_t *data,size_t count) {
    gp_lock_acquire();
    /* A guest may context-switch between narrow stores.  Never let a second
       guest thread append over a partially accumulated FIFO line. */
    if (g_gp_len>32 || count>32) { gp_lock_release();return 0; }
    if (g_gp_len+count>32) gp_flush_line();
    memcpy(g_gp_buf+g_gp_len,data,count);g_gp_len+=(uint32_t)count;
    if (g_gp_len==32) gp_flush_line();
    gp_lock_release();return 1;
}
/* Matrix uploads are consecutive word stores to the same gather pipe.
   Keep the scalar store boundaries when a command starts on an odd byte. */
void mkdd_gp_matrix_words(const uint32_t *words,unsigned count) {
    gp_lock_acquire();
    for (unsigned i=0;i<count;i++) {
        if (g_gp_len>28) gp_flush_line();
        uint32_t word=__builtin_bswap32(words[i]);
        memcpy(g_gp_buf+g_gp_len,&word,4);
        g_gp_len+=4;
        if (g_gp_len==32) gp_flush_line();
    }
    gp_lock_release();
}
int gp_store32_safe(uint32_t a,uint32_t v) { (void)a;v=__builtin_bswap32(v);return gp_append((const uint8_t *)&v,4); }
int gp_store16_safe(uint32_t a,uint32_t v) { (void)a;uint8_t p[2]={(uint8_t)(v>>8),(uint8_t)v};return gp_append(p,2); }
int gp_store8_safe(uint32_t a,uint32_t v) { (void)a;uint8_t p=(uint8_t)v;return gp_append(&p,1); }
static void update(MkddMmio *m) {
    if (m->interrupt) m->interrupt(m->opaque, (m->pi_status & m->pi_mask) != 0);
}
void mkdd_mmio_bind(MkddMmio *m, MkddDi *di, void (*interrupt)(void *, int), void *opaque) {
    /* A runtime may be stopped and started again in the same process.  Drop
       any partial gather-pipe line while no guest workers are running. */
    gp_lock_acquire();
    memset(g_gp_buf,0,sizeof(g_gp_buf));g_gp_len=0;
    gp_lock_release();
    if (!m) { active = NULL;memset(&wired,0,sizeof wired); return; }
    memset(m, 0, sizeof(*m)); m->di = di; m->interrupt = interrupt; m->opaque = opaque;
    /* CP_STATUS starts with ReadIdle and CommandIdle set (bits 2 and 3). */
    m->cp_regs[0]=0x000c;
    active = m;
}
void mkdd_mmio_set_devices(MkddMmio *m,MkddGxFifo *gx,MkddDsp *dsp,MkddAi *ai,MkddVi *vi,MkddExi *exi,MkddSi *si,MkddPe *pe) {
    if (!m || m!=active) abort();
    wired.owner=m;wired.gx=gx;wired.dsp=dsp;wired.ai=ai;wired.vi=vi;wired.exi=exi;wired.si=si;wired.pe=pe;
    m->gx=gx;m->dsp=dsp;m->ai=ai;m->vi=vi;m->exi=exi;m->si=si;m->pe=pe;
}
static void repair_devices(void) {
    /* These are host-side ownership links, never guest-visible register
       state.  Restore them unconditionally: a stale non-null pointer is no
       safer than a null one, and a guest reset must not detach a device. */
    if (!active) return;
    mkdd_runtime_repair_mmio(active);
    if (!wired.owner) return;
    active->gx=wired.gx;active->dsp=wired.dsp;active->ai=wired.ai;
    active->vi=wired.vi;active->exi=wired.exi;active->si=wired.si;active->pe=wired.pe;
}
void mkdd_mmio_di_interrupt(void *opaque, int asserted) {
    MkddMmio *m = opaque;
    if (asserted) m->pi_status |= PI_DI; else m->pi_status &= ~PI_DI;
    update(m);
}
void mkdd_mmio_dsp_interrupt(void *opaque, int asserted) {
    MkddMmio *m=opaque;
    if (asserted) m->pi_status |= PI_DSP; else m->pi_status &= ~PI_DSP;
    update(m);
}
void mkdd_mmio_ai_interrupt(void *opaque, int asserted) {
    MkddMmio *m=opaque;
    if (asserted) m->pi_status |= PI_AI; else m->pi_status &= ~PI_AI;
    update(m);
}
void mkdd_mmio_vi_interrupt(void *opaque, int asserted) {
    MkddMmio *m=opaque;
    if (asserted) m->pi_status |= PI_VI; else m->pi_status &= ~PI_VI;
    update(m);
}
void mkdd_mmio_exi_interrupt(void *opaque,int asserted) {
    MkddMmio *m=opaque;if (asserted) m->pi_status|=PI_EXI;else m->pi_status&=~PI_EXI;update(m);
}
void mkdd_mmio_si_interrupt(void *opaque,int asserted) {
    MkddMmio *m=opaque;if (asserted) m->pi_status|=PI_SI;else m->pi_status&=~PI_SI;update(m);
}
void mkdd_mmio_pe_interrupt(void *opaque,int token,int finish) {
    MkddMmio *m=opaque;m->pi_status=(m->pi_status&~(PI_PE_TOKEN|PI_PE_FINISH))|(token?PI_PE_TOKEN:0)|(finish?PI_PE_FINISH:0);update(m);
}
uint32_t mmio_read32(uint32_t a) {
    repair_devices();
    if (!active || (a & 3)) abort();
    if (cp_address(a) && cp_address(a+2)) return (uint32_t)cp_read(a)<<16|cp_read(a+2);
    uint16_t metric_hi,metric_lo;
    if (cp_metric_read16(a,&metric_hi) && cp_metric_read16(a+2,&metric_lo))
        return (uint32_t)metric_hi<<16|metric_lo;
    if ((a&0xffffffc0u)==0xcc001000u && active->pe) {
        uint16_t hi,lo;if (!mkdd_pe_read16(active->pe,a&0x3f,&hi) || !mkdd_pe_read16(active->pe,(a+2)&0x3f,&lo)) abort();
        return (uint32_t)hi<<16|lo;
    }
    if ((a&0xffffff00u)==0xcc004000u) {
        unsigned i=(a&0xff)/2;return (uint32_t)active->mi_regs[i]<<16|active->mi_regs[i+1];
    }
    if ((a & 0xfffffc00u) == 0xcc006000u) return active->di ? mkdd_di_read(active->di, a & 0x3ff) : unbound_read("DI",a);
    if ((a & 0xfffffc00u) == 0xcc006400u) {
        if (!active->si) return unbound_read("SI",a);
        uint32_t value;if (!mkdd_si_read(active->si,a&0x3ff,&value)) abort();return value;
    }
    if ((a & 0xfffffc00u) == 0xcc006800u) {
        if (!active->exi) return unbound_read("EXI",a);
        uint32_t value;if (!mkdd_exi_read(active->exi,a&0x3ff,&value)) abort();return value;
    }
    if ((a & 0xfffff000u)==0xcc002000u) {
        /* A zero/invalid VI device link previously aborted every guest worker
           during early boot. Treat the reset-state registers as zero while
           logging the broken link; valid VI bindings keep the normal path. */
        if (!active->vi) return unbound_read("VI",a);
        return (uint32_t)mkdd_vi_read16(active->vi,a&0xff,mkdd_guest_clock_ticks())<<16 |
               mkdd_vi_read16(active->vi,(a+2)&0xff,mkdd_guest_clock_ticks());
    }
    if ((a & 0xfffffc00u) == 0xcc006c00u) {
        if (!active->ai) return unbound_read("AI",a);
        mkdd_ai_advance(active->ai,mkdd_guest_clock_ticks());
        uint32_t value; if (!mkdd_ai_read(active->ai,a&0x3ff,&value)) abort(); return value;
    }
    if ((a & 0xfffff000u) == 0xcc005000u) {
        if (!active->dsp) return unbound_read("DSP",a);
        uint16_t hi,lo;
        if (!mkdd_dsp_read16(active->dsp,a&0xff,&hi) || !mkdd_dsp_read16(active->dsp,(a+2)&0xff,&lo)) abort();
        return (uint32_t)hi<<16|lo;
    }
    if (a == 0xcc003000u) return active->pi_status | 0x10000;
    if (a == 0xcc003004u) return active->pi_mask;
    if (a == 0xcc00300cu) return active->fifo_base;
    if (a == 0xcc003010u) return active->fifo_end;
    if (a == 0xcc003014u) return active->fifo_write;
    /* Reset register: no external reset request is asserted. */
    if (a == 0xcc003024u) return 0;
    if (a == 0xcc00302cu) return 0x246500b1;
    return unbound_read("MMIO",a);
}
uint16_t mmio_read16(uint32_t a) {
    repair_devices();
    if (a & 1) abort();
    if (active && cp_address(a)) return cp_read(a);
    if (active && active->pe && (a&0xffffffc0u)==0xcc001000u) { uint16_t value;if (!mkdd_pe_read16(active->pe,a&0x3f,&value)) abort();return value; }
    if (active && (a&0xffffff00u)==0xcc004000u) return active->mi_regs[(a&0xff)/2];
    if (active && active->vi && (a&0xfffff000u)==0xcc002000u)
        return mkdd_vi_read16(active->vi,a&0xff,mkdd_guest_clock_ticks());
    if (active && active->dsp && (a & 0xfffff000u)==0xcc005000u) {
        uint16_t value; if (!mkdd_dsp_read16(active->dsp,a&0xff,&value)) abort(); return value;
    }
    uint32_t v = mmio_read32(a & ~3u); return (uint16_t)((a & 2) ? v : v >> 16);
}
uint8_t mmio_read8(uint32_t a) { return (uint8_t)(mmio_read32(a & ~3u) >> (24 - 8 * (a & 3))); }
void mmio_write32(uint32_t a, uint32_t v) {
    repair_devices();
    if (!active || (a & 3)) abort();
    if (cp_address(a) && cp_address(a+2)) { cp_write(a,(uint16_t)(v>>16));cp_write(a+2,(uint16_t)v);return; }
    if ((a&0xffffffc0u)==0xcc001000u && active->pe) {
        if (!mkdd_pe_write16(active->pe,a&0x3f,(uint16_t)(v>>16)) || !mkdd_pe_write16(active->pe,(a+2)&0x3f,(uint16_t)v)) abort();return;
    }
    if ((a&0xffffff00u)==0xcc004000u) {
        unsigned i=(a&0xff)/2;active->mi_regs[i]=(uint16_t)(v>>16);active->mi_regs[i+1]=(uint16_t)v;return;
    }
    if ((a&0xfffff000u)==0xcc002000u && active->vi) {
        mkdd_vi_write16(active->vi,a&0xff,(uint16_t)(v>>16));
        mkdd_vi_write16(active->vi,(a+2)&0xff,(uint16_t)v);return;
    }
    if ((a&0xfffff000u)==0xcc005000u && active->dsp) {
        if (!mkdd_dsp_write16(active->dsp,a&0xff,(uint16_t)(v>>16)) ||
            !mkdd_dsp_write16(active->dsp,(a+2)&0xff,(uint16_t)v)) abort();
        return;
    }
    if ((a & 0xfffffc00u) == 0xcc006000u && active->di) { mkdd_di_write(active->di, a & 0x3ff, v); return; }
    if ((a & 0xfffffc00u) == 0xcc006400u && active->si) { if (!mkdd_si_write(active->si,a&0x3ff,v)) abort();return; }
    if ((a & 0xfffffc00u) == 0xcc006800u && active->exi) { if (!mkdd_exi_write(active->exi,a&0x3ff,v)) abort();return; }
    if ((a & 0xfffffc00u) == 0xcc006c00u && active->ai) {
        mkdd_ai_advance(active->ai,mkdd_guest_clock_ticks());
        if (!mkdd_ai_write(active->ai,a&0x3ff,v)) abort();
        return;
    }
    if (a == 0xcc003004u) { active->pi_mask = v; update(active); return; }
    if (a == 0xcc003018u) {
        /* PI_FIFO_RESET: GXAbortFrame writes bit 0 to discard the write-gather
           pipe and reset CP FIFO state. It is a reset command, not a pointer. */
        if (v&1u) {
            gp_lock_acquire();
            memset(g_gp_buf,0,sizeof(g_gp_buf));g_gp_len=0;
            if (active->gx) mkdd_gx_fifo_abort_frame(active->gx);
            active->cp_regs[0]=0x000c; /* read idle + command idle */
            active->cp_regs[1]=0x0010; /* linked, GP reads disabled */
            active->cp_regs[2]=0;
            active->cp_regs[3]=0;
            active->cp_regs[5]=0;
            active->pi_status&=~PI_CP;
            update(active);
            gp_lock_release();
        }
        return;
    }
    if (a==0xcc00300cu || a==0xcc003010u || a==0xcc003014u) {
        if (g_gp_len) gp_flush_line();
        if (a==0xcc00300cu) active->fifo_base=v&0x03ffffe0u;
        else if (a==0xcc003010u) active->fifo_end=v&0x07ffffe0u;
        else active->fifo_write=v&0x07ffffe0u;
        return;
    }
    /* Other PI writes and unsupported devices must not silently succeed. */
    abort();
}
void mmio_write16(uint32_t a, uint16_t v) {
    repair_devices();
    if (active && cp_address(a)) { cp_write(a,v);return; }
    if (active && active->pe && !(a&1) && (a&0xffffffc0u)==0xcc001000u) { if (!mkdd_pe_write16(active->pe,a&0x3f,v)) abort();return; }
    if (active && !(a&1) && (a&0xffffff00u)==0xcc004000u) { active->mi_regs[(a&0xff)/2]=v;return; }
    if (active && active->vi && !(a&1) && (a&0xfffff000u)==0xcc002000u) {
        mkdd_vi_write16(active->vi,a&0xff,v);return;
    }
    if (active && active->dsp && !(a&1) && (a&0xfffff000u)==0xcc005000u && mkdd_dsp_write16(active->dsp,a&0xff,v)) return;
    abort();
}
void mmio_write8(uint32_t a, uint8_t v) { (void)a; (void)v; abort(); }
