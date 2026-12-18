#include "gcn_guest_scheduler_3ds.h"
#include "gcn_context_bindings.h"
#include "gcn_context_3ds.h"
#include "gcn_host_thread_3ds.h"
#include "gcn_guest_clock.h"
#include "gcn_boot_log.h"
#include "gcn_dispatch_3ds.h"
#include <stdio.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_WORKERS=32, CTX_SRR0=0x198 };
typedef struct GuestWorker {
    MkddHostThread *host;
    CPU cpu;
    MkddContextBinding *resume;
    uint32_t context,entry;
    jmp_buf stop_jump;
    atomic_int retired;
} GuestWorker;
static struct {
    mkdd_gcn_memory *memory;
    MkddContextBindings *bindings;
    GuestWorker *workers[MAX_WORKERS];
    unsigned count;
    size_t stack_bytes;
    int priority;
    atomic_int stopping;
} sched;
extern void orig_OSSaveContext(CPU *c);
void mkdd_guest_report_memory_fault(uint32_t address,size_t size,int write) {
    char line[240];
    for (unsigned i=0;i<sched.count;i++) {
        GuestWorker *w=sched.workers[i];
        if (!w || !mkdd_host_thread_is_current(w->host)) continue;
        CPU *c=&w->cpu;
        snprintf(line,sizeof line,"Guest memory fault: address=%08lX size=%lu write=%d entry=%08lX context=%08lX lr=%08lX sp=%08lX r3=%08lX r29=%08lX r30=%08lX r31=%08lX",
            (unsigned long)address,(unsigned long)size,write,(unsigned long)w->entry,(unsigned long)w->context,(unsigned long)c->lr,(unsigned long)c->r[1],(unsigned long)c->r[3],(unsigned long)c->r[29],(unsigned long)c->r[30],(unsigned long)c->r[31]);
        mkdd_boot_log(line);return;
    }
    /* For a non-guest libctru thread, record its entry and argument too.  The
       libctru Thread_tag begins with handle, entry, argument. */
    Thread current=threadGetCurrent();
    const uintptr_t *fields=(const uintptr_t *)current;
    snprintf(line,sizeof line,"Guest memory fault: address=%08lX size=%lu write=%d; worker unknown; workers=%u thread=%08lX thread_entry=%08lX thread_arg=%08lX",
             (unsigned long)address,(unsigned long)size,write,sched.count,(unsigned long)(uintptr_t)current,
             (unsigned long)(current?fields[1]:0),(unsigned long)(current?fields[2]:0));
    mkdd_boot_log(line);
    uintptr_t entry=0,arg=0;int wake=0;
    if (mkdd_host_thread_current_details(&entry,&arg,&wake)) {
        snprintf(line,sizeof line,"Host worker details: callback=%08lX arg=%08lX wake=%d",(unsigned long)entry,(unsigned long)arg,wake);
        mkdd_boot_log(line);
    }
    if (current && fields[1]) {
        const uint32_t *code=(const uint32_t *)fields[1];
        snprintf(line,sizeof line,"Host thread entry instructions: %08lX %08lX %08lX %08lX",(unsigned long)code[0],(unsigned long)code[1],(unsigned long)code[2],(unsigned long)code[3]);
        mkdd_boot_log(line);
    }
}
static uint32_t read32(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
static void deliver_interrupt(CPU *cpu,uint32_t exception) {
    if (!cpu || !cpu->host || (exception!=4 && exception!=8)) abort();
    uint8_t *low=mkdd_gcn_memory_resolve(sched.memory,0x80000000,0x3100);
    if (!low) abort();
    uint32_t context=read32(low+0xd4),handler=read32(low+0x3000+4*exception);
    MkddContextBinding *binding=mkdd_binding_get(sched.bindings,context,1);
    if (!binding || !handler || !mkdd_context_save_exception(sched.memory,context,cpu,0) ||
        !mkdd_binding_save(sched.bindings,binding,cpu,cpu->host,MKDD_BIND_EXCEPTION)) abort();
    if (setjmp(*mkdd_binding_jmpbuf(binding))) return;
    cpu->spr[26]=0;cpu->spr[27]=cpu->msr;cpu->msr&=~MSR_EE;
    cpu->r[3]=exception;cpu->r[4]=context;
    call_indirect(cpu,handler);
    abort(); /* The guest exception handler must load a context. */
}
static int vector_read32(uint32_t address,uint32_t *value) {
    uint8_t *p=mkdd_gcn_memory_resolve(sched.memory,address,4);
    if (!p || !value) return 0;
    *value=read32(p);return 1;
}
static int vector_write32(uint32_t address,uint32_t value) {
    uint8_t *p=mkdd_gcn_memory_resolve(sched.memory,address,4);
    if (!p) return 0;
    p[0]=(uint8_t)(value>>24);p[1]=(uint8_t)(value>>16);p[2]=(uint8_t)(value>>8);p[3]=(uint8_t)value;return 1;
}
static int32_t sx16(uint32_t i) { return (int16_t)i; }
static int32_t sx26(uint32_t i) { return ((int32_t)(i<<6))>>6; }
static int32_t sx16b(uint32_t i) { return (int16_t)(i&0xfffcu); }
static int vector_bc_taken(CPU *c,uint32_t i) {
    uint32_t bo=(i>>21)&31,bi=(i>>16)&31;int ctr_ok=1;
    if (!(bo&4)) { c->ctr--;ctr_ok=((bo&2)!=0)==(c->ctr==0); }
    int cond_ok=(bo&16) || ((((c->cr[bi>>2]>>(3-(bi&3)))&1)!=0)==((bo&8)!=0));
    return ctr_ok&&cond_ok;
}
/* The DSI vector is assembled by the guest OS at 0x300 and is absent from the
   DOL recompilation. Interpret its small prologue until it calls translated code. */
static int run_dsi_vector(CPU *c,uint32_t pc) {
    uint32_t return_pc=0;
    for (unsigned steps=0;steps<10000;steps++) {
        if (mkdd_recomp_find(pc|0x80000000u)) {
            call_indirect(c,pc|0x80000000u);
            if (!return_pc) return 1;
            pc=return_pc;return_pc=0;continue;
        }
        if ((pc&0x3fffffffu)>=0x4000u) return 0;
        uint32_t i,op,d,a,b,next=pc+4;
        if (!vector_read32(pc,&i)) return 0;
        op=i>>26;d=(i>>21)&31;a=(i>>16)&31;b=(i>>11)&31;
        switch (op) {
        case 10:c->cr[(i>>23)&7]=CMPU(c->r[a],i&0xffff);break;
        case 11:c->cr[(i>>23)&7]=CMPS((int32_t)c->r[a],sx16(i));break;
        case 14:c->r[d]=(a?c->r[a]:0)+(uint32_t)sx16(i);break;
        case 15:c->r[d]=(a?c->r[a]:0)+(i<<16);break;
        case 16:
            if (vector_bc_taken(c,i)) {
                uint32_t target=(i&2)?(uint32_t)sx16b(i):pc+(uint32_t)sx16b(i);
                if (i&1) { c->lr=next;return_pc=next; }
                next=target;
            }
            break;
        case 18: {
            uint32_t target=(i&2)?(uint32_t)(sx26(i)&~3):pc+(uint32_t)(sx26(i)&~3);
            if (i&1) { c->lr=next;return_pc=next; }
            next=target;break;
        }
        case 19: {
            uint32_t xo=(i>>1)&0x3ff;
            if (xo==16) {
                if (vector_bc_taken(c,i)) { uint32_t target=c->lr&~3u;if(i&1){c->lr=next;return_pc=next;}next=target; }
            } else if (xo==528) {
                if (vector_bc_taken(c,i)) { uint32_t target=c->ctr&~3u;if(i&1){c->lr=next;return_pc=next;}next=target; }
            } else if (xo==50) { c->msr=c->spr[27];return 1; }
            else if (xo!=150) return 0;
            break;
        }
        case 21: {
            uint32_t sh=b,mb=(i>>6)&31,me=(i>>1)&31,r=ROTL(c->r[d],sh);
            uint32_t mask=(mb<=me)?((0xffffffffu>>mb)&(0xffffffffu<<(31-me))):((0xffffffffu>>mb)|(0xffffffffu<<(31-me)));
            c->r[a]=r&mask;if(i&1)c->cr[0]=CMPS((int32_t)c->r[a],0);break;
        }
        case 24:c->r[a]=c->r[d]|(i&0xffff);break;
        case 25:c->r[a]=c->r[d]|(i<<16);break;
        case 28:c->r[a]=c->r[d]&(i&0xffff);c->cr[0]=CMPS((int32_t)c->r[a],0);break;
        case 29:c->r[a]=c->r[d]&(i<<16);c->cr[0]=CMPS((int32_t)c->r[a],0);break;
        case 31: {
            uint32_t xo=(i>>1)&0x3ff,spr=((i>>16)&31)|(((i>>11)&31)<<5);
            switch(xo) {
            case 0:c->cr[(i>>23)&7]=CMPS((int32_t)c->r[a],(int32_t)c->r[b]);break;
            case 32:c->cr[(i>>23)&7]=CMPU(c->r[a],c->r[b]);break;
            case 19:c->r[d]=cpu_get_cr(c);break;
            case 144:{ uint32_t fxm=(i>>12)&255,v=c->r[d];for(int f=0;f<8;f++)if(fxm&(0x80>>f))c->cr[f]=(v>>(28-4*f))&15;break; }
            case 83:c->r[d]=c->msr;break;
            case 146:c->msr=c->r[d];break;
            case 339:c->r[d]=hle_mfspr(c,spr);break;
            case 467:hle_mtspr(c,spr,c->r[d]);break;
            case 28:c->r[a]=c->r[d]&c->r[b];if(i&1)c->cr[0]=CMPS((int32_t)c->r[a],0);break;
            case 444:c->r[a]=c->r[d]|c->r[b];if(i&1)c->cr[0]=CMPS((int32_t)c->r[a],0);break;
            case 316:c->r[a]=c->r[d]^c->r[b];if(i&1)c->cr[0]=CMPS((int32_t)c->r[a],0);break;
            case 23:{uint32_t ea=(a?c->r[a]:0)+c->r[b],v;if(!vector_read32(ea,&v))return 0;c->r[d]=v;break;}
            case 151:{uint32_t ea=(a?c->r[a]:0)+c->r[b];if(!vector_write32(ea,c->r[d]))return 0;break;}
            case 54:case 86:case 246:case 278:case 598:case 854:case 982:case 306:case 566:break;
            default:return 0;
            }
            break;
        }
        case 32:{uint32_t ea=(a?c->r[a]:0)+(uint32_t)sx16(i),v;if(!vector_read32(ea,&v))return 0;c->r[d]=v;break;}
        case 36:{uint32_t ea=(a?c->r[a]:0)+(uint32_t)sx16(i);if(!vector_write32(ea,c->r[d]))return 0;break;}
        default:return 0;
        }
        pc=next;
    }
    return 0;
}
int mkdd_guest_handle_dsi(uint32_t address,uint32_t dsisr) {
    static _Thread_local int delivering;
    if (delivering || !sched.bindings || !sched.memory) return 0;
    for (unsigned i=0;i<sched.count;i++) {
        GuestWorker *w=sched.workers[i];
        if (!w || !mkdd_host_thread_is_current(w->host)) continue;
        CPU *c=&w->cpu;delivering=1;
        c->spr[19]=address;c->spr[18]=dsisr;c->spr[26]=c->lr;c->spr[27]=c->msr;
        c->msr&=~(0x8000u|0x4000u|0x2000u|0x800u|0x400u|0x200u|0x100u|0x20u|0x10u);
        int handled=run_dsi_vector(c,0x80000300u);delivering=0;
        return handled;
    }
    return 0;
}
static void resume(GuestWorker *worker) {
    if (!worker->resume || !mkdd_binding_resume_here(sched.bindings,worker->resume,&worker->cpu,worker)) abort();
    abort();
}
static void run_worker(MkddHostThread *host,void *arg) {
    GuestWorker *worker=arg;
    char line[176];
    snprintf(line,sizeof line,"Guest worker entered: host=%08lX context=%08lX entry=%08lX",
        (unsigned long)(uintptr_t)host,(unsigned long)worker->context,(unsigned long)worker->entry);
    mkdd_boot_log(line);
    if (setjmp(worker->stop_jump)) return;
    if (atomic_load(&sched.stopping) || atomic_load(&worker->retired)) return;
    CPU *cpu=&worker->cpu;cpu->host=worker;
    if (worker->context) {
        uint8_t *p=mkdd_gcn_memory_resolve(sched.memory,worker->context,0x2c8);
        if (!p || !mkdd_context_restore(sched.memory,worker->context,cpu)) {
            snprintf(line,sizeof line,"Guest context restore failed: context=%08lX",(unsigned long)worker->context);
            mkdd_boot_log(line);abort();
        }
        worker->entry=read32(p+CTX_SRR0);cpu->host=worker;
        uint32_t root=cpu->r[3],owner=0,callback=0;
        uint8_t *root_ptr=mkdd_gcn_memory_resolve(sched.memory,root,4);
        if (root_ptr) {
            owner=read32(root_ptr);
            if (owner<=UINT32_MAX-16) {
                uint8_t *callback_ptr=mkdd_gcn_memory_resolve(sched.memory,owner+12,4);
                if (callback_ptr) callback=read32(callback_ptr);
            }
        }
        snprintf(line,sizeof line,"Guest thread context: ctx=%08lX pc=%08lX r3=%08lX callback_owner=%08lX callback=%08lX lr=%08lX",
            (unsigned long)worker->context,(unsigned long)worker->entry,(unsigned long)root,
            (unsigned long)owner,(unsigned long)callback,(unsigned long)cpu->lr);
        mkdd_boot_log(line);
    } else cpu->msr=0x2032;
    snprintf(line,sizeof line,"Guest entry call: context=%08lX pc=%08lX",
        (unsigned long)worker->context,(unsigned long)worker->entry);
    mkdd_boot_log(line);
    call_indirect(cpu,worker->entry);
    if (worker->context) for (;;) call_indirect(cpu,cpu->lr);
}
static GuestWorker *create_worker(uint32_t context,uint32_t entry) {
    unsigned slot=sched.count;
    for (unsigned i=1;i<sched.count;i++) {
        GuestWorker *old=sched.workers[i];
        if (!old) { slot=i;break; }
        if (atomic_load(&old->retired) && old->host && mkdd_host_thread_join(old->host,0)) {
            old->host=NULL;free(old);sched.workers[i]=NULL;slot=i;break;
        }
    }
    if (slot==sched.count && sched.count>=MAX_WORKERS) {
        mkdd_boot_log("Guest context switch failed: all scheduler worker slots in use");
        return NULL;
    }
    GuestWorker *w=calloc(1,sizeof(*w));if (!w) { mkdd_boot_log("Worker allocation failed");return NULL; }
    w->context=context;w->entry=entry;
    w->host=mkdd_host_thread_create(run_worker,w,sched.stack_bytes,sched.priority);
    if (!w->host) {
        mkdd_boot_log("Guest context switch failed: host thread creation rejected");
        free(w);return NULL;
    }
    sched.workers[slot]=w;if (slot==sched.count) sched.count++;return w;
}
int mkdd_guest_scheduler_start(mkdd_gcn_memory *memory,uint32_t entry,size_t stack_bytes,int priority) {
    if (sched.bindings || !memory || !entry) return 0;
    sched.memory=memory;sched.stack_bytes=stack_bytes;sched.priority=priority;
    atomic_store(&sched.stopping,0);sched.bindings=mkdd_bindings_create(memory);
    if (!sched.bindings) { mkdd_boot_log("Worker context allocation failed");memset(&sched,0,sizeof(sched));return 0; }
    GuestWorker *boot=create_worker(0,entry);
    if (!boot) { mkdd_bindings_destroy(sched.bindings);memset(&sched,0,sizeof(sched));return 0; }
    mkdd_guest_set_interrupt_handler(deliver_interrupt);
    mkdd_host_thread_signal(boot->host);return 1;
}
int mkdd_guest_scheduler_join_boot(uint64_t timeout) {
    if (!sched.bindings || !sched.count || !sched.workers[0]->host) return 0;
    if (!mkdd_host_thread_join(sched.workers[0]->host,timeout)) return 0;
    sched.workers[0]->host=NULL;return 1;
}
int mkdd_guest_scheduler_stop(uint64_t timeout) {
    if (!sched.bindings || !sched.count || sched.workers[0]->host) return 0;
    atomic_store(&sched.stopping,1);
    for (unsigned i=1;i<sched.count;i++) if (sched.workers[i] && sched.workers[i]->host) mkdd_host_thread_signal(sched.workers[i]->host);
    for (unsigned i=1;i<sched.count;i++) {
        GuestWorker *w=sched.workers[i];
        if (!w) continue;
        if (w->host && !mkdd_host_thread_join(w->host,timeout)) return 0;
        w->host=NULL;
    }
    for (unsigned i=0;i<sched.count;i++) free(sched.workers[i]);
    mkdd_guest_set_interrupt_handler(NULL);
    mkdd_bindings_destroy(sched.bindings);memset(&sched,0,sizeof(sched));return 1;
}
jmp_buf *hle_context_jmpbuf(CPU *cpu) {
    if (!cpu || !cpu->host || !sched.bindings) abort();
    MkddContextBinding *binding=mkdd_binding_get(sched.bindings,cpu->r[3],1);
    if (!binding) abort();return mkdd_binding_jmpbuf(binding);
}
void hle_OSSaveContext(CPU *cpu) {
    if (!cpu || !cpu->host || !sched.bindings) abort();
    uint32_t context=cpu->r[3];
    MkddContextBinding *binding=mkdd_binding_get(sched.bindings,context,1);
    if (!binding) abort();orig_OSSaveContext(cpu);
    if (!mkdd_binding_save(sched.bindings,binding,cpu,cpu->host,MKDD_BIND_SAVED)) abort();
}
/* OSExitThread has finished unlinking the guest thread and is about to
   reschedule. Retire its host stack on the final context handoff. */
void mkdd_guest_mark_current_exited(CPU *cpu) {
    if (cpu && cpu->host) {
        GuestWorker *worker=cpu->host;
        if (worker!=sched.workers[0]) atomic_store(&worker->retired,1);
    }
}
void hle_OSLoadContext(CPU *cpu) {
    if (!cpu || !cpu->host || !sched.bindings) abort();
    GuestWorker *self=cpu->host;uint32_t context=cpu->r[3];
    uint8_t *context_bytes=mkdd_gcn_memory_resolve(sched.memory,context,0x2c8);
    if (!context_bytes || (context&3)) {
        char line[96];
        snprintf(line,sizeof line,"Guest context switch failed: invalid target %08lX from %08lX",
            (unsigned long)context,(unsigned long)self->context);
        mkdd_boot_log(line);
        abort();
    }
    context_bytes[0x1a3]&=(uint8_t)~2u;
    MkddContextBinding *binding=mkdd_binding_get(sched.bindings,context,0);
    GuestWorker *target=NULL;
    if (binding && mkdd_binding_valid(sched.bindings,binding)) {
        CPU saved;void *owner;MkddBindKind kind;
        if (!mkdd_binding_snapshot(binding,&saved,&owner,&kind)) abort();
        target=owner;
        if (target==self) { if (!mkdd_binding_resume_here(sched.bindings,binding,cpu,self)) abort(); }
        target->resume=binding;
    } else {
        if (binding) {
            CPU saved;void *owner;MkddBindKind kind;
            if (mkdd_binding_snapshot(binding,&saved,&owner,&kind)) {
                GuestWorker *old=owner;
                if (!old || old==self || !old->host) abort();
                mkdd_bindings_retire_owner(sched.bindings,old);
                atomic_store(&old->retired,1);
                mkdd_host_thread_signal(old->host);
            }
        }
        target=create_worker(context,0);if (!target) abort();
    }
    self->resume=NULL;
    if (atomic_load(&self->retired) && target!=self) {
        mkdd_bindings_retire_owner(sched.bindings,self);
        mkdd_host_thread_signal(target->host);
        longjmp(self->stop_jump,1);
    }
    if (!mkdd_host_thread_transfer(self->host,target->host)) {
        mkdd_boot_log("Guest context switch failed: host thread handoff rejected");
        abort();
    }
    if (atomic_load(&sched.stopping) || atomic_load(&self->retired)) longjmp(self->stop_jump,1);
    resume(self);
}
