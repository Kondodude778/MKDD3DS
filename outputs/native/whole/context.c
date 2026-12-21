#include <dolphin/os.h>

// A non-game libctru thread has its own Dolphin record. The thread launcher
// binds its caller-provided record before entering a game thread function.
static _Thread_local OSThread *active;
static _Thread_local OSThread fallback;
void ddBindThread(OSThread *record){active=record;}
OSThread *OSGetCurrentThread(void){
    if(!active){
        fallback.state=OS_THREAD_STATE_RUNNING;
        fallback.base=fallback.priority=16;
        active=&fallback;
    }
    return active;
}
OSContext *OSGetCurrentContext(void){return &OSGetCurrentThread()->context;}
u32 OSGetStackPointer(void){
    u32 result;
    __asm__ volatile("mov %0, sp":"=r"(result));
    return result;
}
_Static_assert(sizeof(OSMessageQueue)==32 && __builtin_offsetof(OSMessageQueue,msgArray)==16,"OS queue layout");
_Static_assert(sizeof(OSMutex)==24,"OS mutex layout");

extern int ddCreateWorker(void *,OSThreadStartFunction,void *,unsigned,int,int);
void ddThreadState(OSThread *t,int state,int count,void *value){
    t->suspend=count;
    t->val=value;
    t->state=state;
}
BOOL OSCreateThread(OSThread *t,OSThreadStartFunction entry,void *arg,void *stack,
                    u32 bytes,OSPriority priority,u16 attr){
    if(!t||!entry||!stack||bytes<4||priority<0||priority>31||!OSIsThreadTerminated(t))return FALSE;
    *t=(OSThread){.attr=attr,.priority=priority,.base=priority,.stackBase=stack,
                  .stackEnd=(u32 *)((u8 *)stack-bytes)};
    *t->stackEnd=OS_THREAD_STACK_MAGIC;
    return ddCreateWorker(t,entry,arg,bytes,priority,attr&OS_THREAD_ATTR_DETACH);
}

// Preserve the JUT software error routing table. Hardware faults on 3DS
// use the system ARM exception handler, not Gekko's interrupt vectors.
OSErrorHandler __OSErrorTable[OS_ERROR_MAX];
u32 __OSFpscrEnableBits;
OSErrorHandler OSSetErrorHandler(OSError code,OSErrorHandler handler){
    if(code>=OS_ERROR_MAX)return NULL;
    return __atomic_exchange_n(&__OSErrorTable[code],handler,__ATOMIC_ACQ_REL);
}
void OSFillFPUContext(OSContext *ctx){
    __asm__ volatile("vmrs %0, fpscr" : "=r"(ctx->fpscr));
    __asm__ volatile("vstmia %0, {d0-d15}" :: "r"(ctx->fpr) : "memory");
    __builtin_memset(ctx->fpr+16,0,16*sizeof(double));
}
