#pragma once
#include <3ds.h>
#include <stddef.h>
typedef struct MkddHostThread MkddHostThread;
typedef void (*MkddHostThreadEntry)(MkddHostThread *thread,void *arg);
/* Creates a suspended worker. Resume it with signal; its entry may wait for
   further one-shot signals. Guest scheduling/context policy is separate. */
MkddHostThread *mkdd_host_thread_create(MkddHostThreadEntry entry,void *arg,size_t stack_bytes,int priority);
void mkdd_host_thread_signal(MkddHostThread *thread);
void mkdd_host_thread_wait(MkddHostThread *thread);
/* Hand execution to another parked guest worker, then wait to be resumed.
   The caller must own the guest execution baton and must not pass itself. */
bool mkdd_host_thread_transfer(MkddHostThread *current,MkddHostThread *target);
/* Join only after entry returns. Returns false on timeout; retains ownership. */
bool mkdd_host_thread_join(MkddHostThread *thread,u64 timeout_ns);
bool mkdd_host_thread_is_current(MkddHostThread *thread);
bool mkdd_host_thread_current_details(uintptr_t *entry,uintptr_t *arg,int *wake);
