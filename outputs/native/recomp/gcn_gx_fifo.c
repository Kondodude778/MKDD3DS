#include "gcn_gx_fifo.h"
volatile unsigned g_mkdd_fifo_failure_reason;
#include <string.h>
#ifdef __3DS__
#include <3ds.h>
#include <stdio.h>
#include "gcn_boot_log.h"
volatile uint32_t g_mkdd_list_us,g_mkdd_list_samples;
extern volatile unsigned mkdd_driver_display_list_scope,mkdd_native_kart_scope;
extern int mkdd_pica_match_driver_packet(const uint8_t *,size_t);
extern int mkdd_pica_draw_driver_packet(unsigned,const MkddGxFifo *);
extern unsigned mkdd_native_driver_draw_enabled,mkdd_native_driver_replace_enabled;
uint32_t mkdd_driver_packet_counts[3],mkdd_driver_packet_ticks[3];
#endif
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
static size_t attr(unsigned desc,size_t direct) { return desc==1?direct:desc==2?1:desc==3?2:0; }
size_t mkdd_gx_vertex_size(const MkddGxFifo *f,unsigned vat) {
    static const unsigned component[8]={1,1,2,2,4,0,0,0};
    static const unsigned color[8]={2,3,4,2,3,4,0,0};
    if (!f || vat>7) return 0;
    uint32_t lo=f->cp[0x50],hi=f->cp[0x60],a=f->cp[0x70+vat],b=f->cp[0x80+vat],c=f->cp[0x90+vat];
    size_t n=!!(lo&1);
    for (unsigned i=0;i<8;i++) n+=!!(lo&(2u<<i));
    unsigned desc=(lo>>9)&3,fmt=(a>>1)&7;
    if (desc==1 && !component[fmt]) return 0;
    n+=attr(desc,((a&1)?3:2)*component[fmt]);
    desc=(lo>>11)&3;fmt=(a>>10)&7;
    if (desc==1 && !component[fmt]) return 0;
    if (desc==1) n+=(((a>>9)&1)?9:3)*component[fmt];
    else if (desc>=2) n+=(desc==2?1:2)*((((a>>9)&1)&&((a>>31)&1))?3:1);
    for (unsigned i=0;i<2;i++) {
        desc=(lo>>(13+2*i))&3;fmt=(a>>(14+4*i))&7;
        if (desc==1 && !color[fmt]) return 0;
        n+=attr(desc,color[fmt]);
    }
    unsigned cnt[8]={(a>>21)&1,b&1,(b>>9)&1,(b>>18)&1,(b>>27)&1,(c>>5)&1,(c>>14)&1,(c>>23)&1};
    unsigned types[8]={(a>>22)&7,(b>>1)&7,(b>>10)&7,(b>>19)&7,(b>>28)&7,(c>>6)&7,(c>>15)&7,(c>>24)&7};
    for (unsigned i=0;i<8;i++) {
        desc=(hi>>(2*i))&3;
        if (desc==1 && !component[types[i]]) return 0;
        n+=attr(desc,(cnt[i]?2:1)*component[types[i]]);
    }
    return n<=256?n:0;
}
void mkdd_gx_set_draw_callbacks(MkddGxFifo *f,const MkddGxDrawCallbacks *cb,void *opaque) {
    if (!f) return;
    if (cb) f->draw=*cb;else memset(&f->draw,0,sizeof(f->draw));
    f->draw_opaque=opaque;f->run_vertices=NULL;f->native_list=NULL;
}
void mkdd_gx_set_pe_callbacks(MkddGxFifo *f,const MkddGxPeCallbacks *cb,void *opaque) {
    if (!f) return;
    if (cb) f->pe=*cb;else memset(&f->pe,0,sizeof(f->pe));
    f->pe_opaque=opaque;
}
void mkdd_gx_fifo_abort_frame(MkddGxFifo *f) {
    if (!f) return;
    memset(f->pending,0,sizeof(f->pending));
    f->pending_size=0;
    memset(f->vertex,0,sizeof(f->vertex));
    f->vertex_size=0;
    f->vertex_received=0;
    f->discarded_vertex_bytes=0;
    f->vertices_remaining=0;
    f->display_list_depth=0;
    f->bp_write_mask=0;
    f->bp_mask_pending=0;
}
static size_t command_size(const uint8_t *p, size_t n) {
    if (!n) return 0;
    switch (p[0]) {
    case 0x00: case 0x44: case 0x48: return 1;
    case 0x08: return 6;
    case 0x20: case 0x28: case 0x30: case 0x38: return 5;
    case 0x40: return 9;
    case 0x61: return 5;
    case 0x10: return n<5 ? 5 : 5+4*((be32(p+1)>>16 & 15)+1);
    default:
        if ((p[0]&0xf8)==0x80 || ((p[0]&0xf8)>=0x90 && (p[0]&0xf8)<=0xb8)) return 3;
        return SIZE_MAX;
    }
}
static int run_list(MkddGxFifo *f,uint32_t address,uint32_t size) {
        if (!f->memory || f->display_list_depth>=8 || size>MKDD_GCN_RAM_BYTES) return 0;
        if (!size) return 1;
        const uint8_t *data=mkdd_gcn_memory_resolve(f->memory,address,size);
        if (!data) return 0;
#ifdef __3DS__
        bool matched_driver=false;
        if (mkdd_driver_display_list_scope || mkdd_native_kart_scope) {
            int packet=mkdd_pica_match_driver_packet(data,size);
            if (packet>=0) {
                matched_driver=true;
                if (mkdd_native_driver_draw_enabled) {
                    u64 begin=svcGetSystemTick();
                    bool submitted=mkdd_pica_draw_driver_packet((unsigned)packet,f);
                    unsigned mode=submitted?1:2;
                    __atomic_add_fetch(&mkdd_driver_packet_ticks[mode],
                        (uint32_t)(svcGetSystemTick()-begin),__ATOMIC_RELAXED);
                    __atomic_add_fetch(&mkdd_driver_packet_counts[mode],1,__ATOMIC_RELAXED);
                    if (submitted && mkdd_native_driver_replace_enabled) return 1;
                }
                static unsigned match_reports;
                if (match_reports++<16) {
                    char line[96];
                    snprintf(line,sizeof line,"Matched native driver packet %d size=%lu",packet,(unsigned long)size);
                    mkdd_boot_log(line);
                }
            }
            static unsigned driver_list_reports;
            if (driver_list_reports++<64) {
                char line[96];
                snprintf(line,sizeof line,"Driver GX list: address=%08lX size=%lu depth=%u",
                         (unsigned long)address,(unsigned long)size,f->display_list_depth);
                mkdd_boot_log(line);
            }
        }
#endif
        f->display_list_depth++;
#ifdef __3DS__
        static unsigned list_count;
        bool sample=f->display_list_depth==1 && (++list_count&127u)==0;
        u64 start=sample?svcGetSystemTick():0;
        u64 driver_start=matched_driver?svcGetSystemTick():0;
#endif
        int compiled=f->native_list && f->native_list(f->draw_opaque,data,size);
        int ok=compiled || (mkdd_gx_fifo_feed(f,data,size) && !f->pending_size && !f->vertices_remaining);
#ifdef __3DS__
        if (matched_driver) {
            __atomic_add_fetch(&mkdd_driver_packet_ticks[0],
                (uint32_t)(svcGetSystemTick()-driver_start),__ATOMIC_RELAXED);
            __atomic_add_fetch(&mkdd_driver_packet_counts[0],1,__ATOMIC_RELAXED);
        }
        if (sample) {
            uint32_t elapsed=(uint32_t)((svcGetSystemTick()-start)/268u);
            __atomic_add_fetch(&g_mkdd_list_us,elapsed,__ATOMIC_RELAXED);
            __atomic_add_fetch(&g_mkdd_list_samples,1,__ATOMIC_RELAXED);
            static unsigned slow_reports;
            if (elapsed>=5000 && slow_reports<32) {
                ++slow_reports;
                char line[120];
                snprintf(line,sizeof line,"GX slow list: address=%08lX bytes=%lu us=%lu",
                         (unsigned long)address,(unsigned long)size,(unsigned long)elapsed);
                mkdd_boot_log(line);
            }
        }
#endif
        ++f->transform_epoch;
        f->display_list_depth--;
        return ok;
}

/* Direct callers observe the same entry invalidation as opcode 0x40. */
int mkdd_gx_run_list(MkddGxFifo *f,uint32_t address,uint32_t size) {
    if(!f || f->pending_size || f->vertices_remaining || f->vertex_received ||
       f->discarded_vertex_bytes)return 0;
    ++f->transform_epoch;
    return run_list(f,address&0x03ffffffu,size);
}
static int execute(MkddGxFifo *f, const uint8_t *p) {
    /* Commands including nested calls can change array data or transforms. */
    if (p[0] && p[0]<0x80) ++f->transform_epoch;
    if (p[0]==0x08) {
        unsigned reg=p[1];
        uint32_t value=be32(p+2);
        if (f->cp[reg]!=value) {
            f->cp[reg]=value;
            if (reg==0x50 || reg==0x60) memset(f->draw_stride,0,sizeof(f->draw_stride));
            else if (reg>=0x70 && reg<0x98 && (reg&15u)<8u)
                f->draw_stride[reg&7u]=0;
        }
    }
    else if (p[0]==0x61) {
        uint32_t v=be32(p+1), reg=v>>24; v&=0xffffff;
        if (reg==0xfe) { f->bp_write_mask=v; f->bp_mask_pending=1; }
        else {
            if (f->bp_mask_pending) {
                v=(f->bp[reg]&~f->bp_write_mask)|(v&f->bp_write_mask);
                f->bp_mask_pending=0;
            }
            f->bp[reg]=v;
            /* Konst and regular TEV colors share write addresses but live
               in separate banks. Konst writes must preserve font colors. */
            if (reg>=0xe0 && reg<=0xe7 && !(v&0x800000u))
                f->tev_regular[reg-0xe0]=v;
            if (reg==0x45 && (v&2) && f->pe.finish) f->pe.finish(f->pe_opaque);
            else if ((reg==0x47 || reg==0x48) && f->pe.token)
                f->pe.token(f->pe_opaque,(uint16_t)v,reg==0x48);
            /* GX_LoadTlut: BP 0x64 is the 32-byte-unit RAM source;
               BP 0x65 selects a 512-byte-unit TMEM destination and
               gives size in 16-entry (32-byte) blocks. */
            if (reg==0x65 && f->memory) {
                size_t dst=(size_t)(v&0x3ffu)*512u;
                size_t bytes=(size_t)((v>>10)&0x3ffu)*32u;
                uint64_t src=(uint64_t)f->bp[0x64]*32u;
                if (bytes && dst<=sizeof(f->tlut) && bytes<=sizeof(f->tlut)-dst && src<=UINT32_MAX) {
                    const uint8_t *palette=mkdd_gcn_memory_resolve(f->memory,(uint32_t)src,bytes);
                    if (palette) memcpy(f->tlut+dst,palette,bytes);
                }
            }
            if (reg==0x52 && f->efb_copy && !f->efb_copy(f->efb_copy_opaque,(f->bp[0x4b]&0x1fffff)<<5,v)) return 0;
        }
    }
    else if (p[0]==0x10) {
        uint32_t h=be32(p+1), addr=h&0xffff, n=((h>>16)&15)+1;
        if (!((addr<0x800 && n<=0x800-addr) || (addr>=0x1000 && addr<0x1100 && n<=0x1100-addr))) return 0;
        for (uint32_t i=0;i<n;i++,addr++) {
            if (addr<0x800) f->xf_memory[addr]=be32(p+5+4*i);
            else if (addr>=0x1000 && addr<0x1100) f->xf_registers[addr-0x1000]=be32(p+5+4*i);
            else return 0;
        }
    } else if (p[0]==0x20 || p[0]==0x28 || p[0]==0x30 || p[0]==0x38) {
        uint32_t w=be32(p+1), index=w>>16, count=((w>>12)&15)+1, addr=w&0xfff;
        unsigned array=12+((p[0]-0x20)>>3);
        uint64_t src=(uint64_t)(f->cp[0xa0+array]&0x03ffffff)+(uint64_t)index*(f->cp[0xb0+array]&255);
        if (!f->memory || addr>=0x800 || count>0x800-addr || src>UINT32_MAX) return 0;
        const uint8_t *data=mkdd_gcn_memory_resolve(f->memory,(uint32_t)src,count*4);
        if (!data) return 0;
        for (unsigned i=0;i<count;i++) f->xf_memory[addr+i]=be32(data+4*i);
    } else if (p[0]==0x40) {
        uint32_t address=be32(p+1)&0x03ffffff, size=be32(p+5);
        return run_list(f,address,size);
    } else if (p[0]&0x80) {
        unsigned vat=p[0]&7u;
        size_t stride=f->draw_stride[vat];
        if (!stride) {
            stride=mkdd_gx_vertex_size(f,vat);
            f->draw_stride[vat]=(uint16_t)stride;
        }
        uint16_t count=(uint16_t)((uint16_t)p[1]<<8|p[2]);
        if (!stride || !f->draw.begin || !f->draw.vertex || !f->draw.end) { g_mkdd_fifo_failure_reason=1;return 0; }
        /* Begin returns 2 when the renderer needs no vertex data. */
        int mode=f->draw.begin(f->draw_opaque,f,p[0]&0xf8,p[0]&7,count,stride);
        if (!mode) { g_mkdd_fifo_failure_reason=2;return 0; }
        if (mode==2 && count) f->discarded_vertex_bytes=(size_t)count*stride;
        f->vertex_size=stride;f->vertex_received=0;f->vertices_remaining=count;
        if (!count && !f->draw.end(f->draw_opaque)) return 0;
    }
    return 1;
}
int mkdd_gx_fifo_feed(MkddGxFifo *f, const uint8_t *data, size_t size) {
    if (!f || (!data && size)) return 0;
    while (size) {
        if (f->discarded_vertex_bytes) {
            size_t n=size<f->discarded_vertex_bytes?size:f->discarded_vertex_bytes;
            data+=n;
            size-=n;
            f->discarded_vertex_bytes-=n;
            if (!f->discarded_vertex_bytes) {
                f->vertices_remaining=0;
                if (!f->draw.end(f->draw_opaque)) { g_mkdd_fifo_failure_reason=3;return 0; }
            }
            continue;
        }
        if (f->vertices_remaining) {
            /* Most display lists present all vertices contiguously. Only
               consume a full primitive here; fragmented streams use the
               existing scalar decoder, including its partial vertex state. */
            size_t bytes=f->vertices_remaining*f->vertex_size;
            if(!f->vertex_received && f->run_vertices && bytes<=size) {
                if(!f->run_vertices(f->draw_opaque,data,f->vertex_size,f->vertices_remaining)){
                    g_mkdd_fifo_failure_reason=4;return 0;
                }
                f->vertices_remaining=0;
                data+=bytes; size-=bytes;
                if(!f->draw.end(f->draw_opaque)){g_mkdd_fifo_failure_reason=3;return 0;}
                continue;
            }
            while (!f->vertex_received && f->vertices_remaining && size>=f->vertex_size) {
                size_t stride=f->vertex_size;
                if (!f->draw.vertex(f->draw_opaque,data,stride)) { g_mkdd_fifo_failure_reason=4;return 0; }
                data+=stride;
                size-=stride;
                if (!--f->vertices_remaining && !f->draw.end(f->draw_opaque)) { g_mkdd_fifo_failure_reason=3;return 0; }
            }
            if (!f->vertices_remaining || !size) continue;
            size_t n=f->vertex_size-f->vertex_received;
            if (n>size) n=size;
            memcpy(f->vertex+f->vertex_received,data,n);
            f->vertex_received+=n;data+=n;size-=n;
            if (f->vertex_received==f->vertex_size) {
                if (!f->draw.vertex(f->draw_opaque,f->vertex,f->vertex_size)) { g_mkdd_fifo_failure_reason=4;return 0; }
                f->vertex_received=0;
                if (!--f->vertices_remaining && !f->draw.end(f->draw_opaque)) { g_mkdd_fifo_failure_reason=3;return 0; }
            }
            continue;
        }
        if (!f->pending_size) {
            if (data[0]==0) {
                do { ++data; --size; } while (size && !*data);
                continue;
            }
            size_t need=command_size(data,size);
            if (need==SIZE_MAX || need>sizeof(f->pending)) { g_mkdd_fifo_failure_reason=5;return 0; }
            if (need<=size) {
                if (!execute(f,data)) return 0;
                data+=need;
                size-=need;
                continue;
            }
        }
        if (!f->pending_size) {
            f->pending[f->pending_size++]=*data++;
            --size;
        }
        size_t need=command_size(f->pending,f->pending_size);
        if (need==SIZE_MAX || need>sizeof(f->pending) || need<f->pending_size) {
            g_mkdd_fifo_failure_reason=5;return 0;
        }
        size_t remaining=need-f->pending_size;
        size_t chunk=size<remaining?size:remaining;
        memcpy(f->pending+f->pending_size,data,chunk);
        f->pending_size+=chunk;
        data+=chunk;
        size-=chunk;
        if (f->pending_size==need) {
            /* A split XF command's first five bytes only describe its size. */
            if (f->pending[0]==0x10 && need==5) continue;
            uint8_t command[sizeof(f->pending)];
            memcpy(command,f->pending,need);
            f->pending_size=0;
            if (!execute(f,command)) return 0;
        }
    }
    return 1;
}
