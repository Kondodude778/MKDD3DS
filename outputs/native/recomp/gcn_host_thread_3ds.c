#include "gcn_host_thread_3ds.h"
#include "gcn_boot_log.h"
#include <stdio.h>
#include <stdlib.h>

struct MkddHostThread {
    Thread thread;
    LightEvent wake;
    MkddHostThreadEntry entry;
    void *arg;
};
static void entrypoint(void *opaque) {
    MkddHostThread *self=opaque;
    char line[160];
    snprintf(line,sizeof line,"Host entry began: self=%08lX callback=%08lX arg=%08lX wake=%d",(unsigned long)(uintptr_t)self,(unsigned long)(uintptr_t)self->entry,(unsigned long)(uintptr_t)self->arg,self->wake.state);
    mkdd_boot_log(line);
    LightEvent_Wait(&self->wake);
    snprintf(line,sizeof line,"Host entry signaled: callback=%08lX arg=%08lX wake=%d",(unsigned long)(uintptr_t)self->entry,(unsigned long)(uintptr_t)self->arg,self->wake.state);
    mkdd_boot_log(line);
    self->entry(self,self->arg);
}
MkddHostThread *mkdd_host_thread_create(MkddHostThreadEntry entry,void *arg,size_t stack_bytes,int priority) {
    if (!entry || stack_bytes<16384 || stack_bytes>4*1024*1024 || priority<0x18 || priority>0x3f) return NULL;
    MkddHostThread *t=calloc(1,sizeof(*t));if (!t) return NULL;
    LightEvent_Init(&t->wake,RESET_ONESHOT);t->entry=entry;t->arg=arg;
    char line[160];snprintf(line,sizeof line,"Creating host worker: self=%08lX callback=%08lX arg=%08lX wake=%d",(unsigned long)(uintptr_t)t,(unsigned long)(uintptr_t)entry,(unsigned long)(uintptr_t)arg,t->wake.state);
    mkdd_boot_log(line);
    t->thread=threadCreate(entrypoint,t,stack_bytes,priority,-2,false);
    if (!t->thread) {
        mkdd_boot_log("Default worker placement failed; retrying on core 0");
        t->thread=threadCreate(entrypoint,t,stack_bytes,priority,0,false);
        if (!t->thread) {
            snprintf(line,sizeof line,"Worker creation failed: stack=%lu priority=%d",
                     (unsigned long)stack_bytes,priority);
            mkdd_boot_log(line);
            free(t);
            return NULL;
        }
    }
    return t;
}
void mkdd_host_thread_signal(MkddHostThread *t) { if (t) LightEvent_Signal(&t->wake); }
void mkdd_host_thread_wait(MkddHostThread *t) { if (t) LightEvent_Wait(&t->wake); }
bool mkdd_host_thread_is_current(MkddHostThread *t) { return t && t->thread==threadGetCurrent(); }
bool mkdd_host_thread_current_details(uintptr_t *entry,uintptr_t *arg,int *wake) {
    Thread current=threadGetCurrent();if (!current) return false;
    const uintptr_t *fields=(const uintptr_t *)current;
    if (fields[1]!=(uintptr_t)entrypoint || !fields[2]) return false;
    MkddHostThread *t=(MkddHostThread *)fields[2];
    if (entry) *entry=(uintptr_t)t->entry;
    if (arg) *arg=(uintptr_t)t->arg;
    if (wake) *wake=t->wake.state;
    return true;
}
bool mkdd_host_thread_transfer(MkddHostThread *current,MkddHostThread *target) {
    if (!current || !target || current==target) return false;
    LightEvent_Signal(&target->wake);
    LightEvent_Wait(&current->wake);
    return true;
}
bool mkdd_host_thread_join(MkddHostThread *t,u64 timeout_ns) {
    /* A wait can return a positive informational timeout. Only zero means
       the thread actually terminated; never free a still-running worker. */
    if (!t || threadJoin(t->thread,timeout_ns)!=0) return false;
    threadFree(t->thread);free(t);return true;
}
