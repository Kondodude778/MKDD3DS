// The first two Dolphin thread queues become a light lock and two conditions.
// Keep the queue's public buffer, head and occupancy at their original offsets.
#ifdef DD_HOST_SYNC
#include "host_sync.h"
#else
#include <3ds.h>
typedef void *Message;
typedef struct {
    LightLock lock;
    CondVar readable,writable;
    unsigned reserved;
    Message *items;
    long capacity,head,used;
} Queue;
_Static_assert(sizeof(Queue)==32 && __builtin_offsetof(Queue,items)==16,"OSMessageQueue ABI");
_Static_assert(sizeof(RecursiveLock)<=24 && _Alignof(RecursiveLock)<=4,"OSMutex ABI");
#endif
#include "worker.inc"
void OSInitMutex(RecursiveLock *m){RecursiveLock_Init(m);}
void OSLockMutex(RecursiveLock *m){RecursiveLock_Lock(m);held++;}
void OSUnlockMutex(RecursiveLock *m){RecursiveLock_Unlock(m);if(held)held--;}
int OSTryLockMutex(RecursiveLock *m){if(RecursiveLock_TryLock(m))return 0;held++;return 1;}

void OSInitMessageQueue(Queue *q,Message *items,long n){
    LightLock_Init(&q->lock);
    CondVar_Init(&q->readable);
    CondVar_Init(&q->writable);
    q->items=items;q->capacity=n;q->head=q->used=0;
}
static int sendMessage(Queue *q,Message item,long flags,int front){
    checkpoint();
    if(!q->items||q->capacity<=0)return 0;
    LightLock_Lock(&q->lock);
    while(q->used==q->capacity){
        if(!(flags&1)){LightLock_Unlock(&q->lock);return 0;}
        waitQueue(&q->writable,&q->lock);
    }
    if(front)q->head=q->head?q->head-1:q->capacity-1;
    long pos=front?q->head:q->head+q->used;
    if(pos>=q->capacity)pos-=q->capacity;
    q->items[pos]=item;
    q->used++;
    CondVar_Signal(&q->readable);
    LightLock_Unlock(&q->lock);
    return 1;
}
int OSSendMessage(Queue *q,Message m,long flags){return sendMessage(q,m,flags,0);}
int OSJamMessage(Queue *q,Message m,long flags){return sendMessage(q,m,flags,1);}
int OSReceiveMessage(Queue *q,Message *out,long flags){
    checkpoint();
    if(!q->items||q->capacity<=0)return 0;
    LightLock_Lock(&q->lock);
    while(!q->used){
        if(!(flags&1)){LightLock_Unlock(&q->lock);return 0;}
        waitQueue(&q->readable,&q->lock);
    }
    if(out)*out=q->items[q->head];
    if(++q->head==q->capacity)q->head=0;
    q->used--;
    CondVar_Signal(&q->writable);
    LightLock_Unlock(&q->lock);
    return 1;
}

#ifndef DD_HOST_SYNC
// Prefer independent New3DS application cores. If inaccessible, use the
// original developer kit's official system-core reservation with restoration.
#include <stdlib.h>
typedef void (*DdDspJob)(unsigned,unsigned);
static Thread ddDspWorker;
static LightEvent ddDspRequest,ddDspDone,ddDspStarting;
static DdDspJob ddDspJobFn;
static unsigned ddDspFirst,ddDspLast;
static int ddDspAttempted,ddDspStopping,ddDspCore=-1;
static unsigned ddDspBusy;
static u32 ddDspOldBudget;static int ddDspBudgetChanged;
// Public libctru SVCGetProcessorID. Some emulators leave the input R0 untouched
// for this unimplemented service. Detect only that *specific* behavior using
// two independent sentinels; never convert a mismatch/other error to success.
typedef struct {int requested,observation,mainObservation,accepted,ideal;u32 challenge,response,tid;Thread self;Result idealResult,maskResult;u8 mask[4];} DdCoreProof;
static DdCoreProof ddCoreProof[2];static u32 ddCoreSerial;
static int ddCoreProbeWord(u32 seed){
#if defined(__arm__)
 register u32 r0 __asm__("r0")=seed;
 __asm__ volatile("bl svcGetProcessorID":"+r"(r0)::"r1","r2","r3","r12","lr","cc","memory");return (int)r0;
#else
 return ddTestCoreWord(seed);
#endif
}
static int ddObserveCore(void){
 const u32 a=0x51cd3106u,b=0x218f4a59u;u32 x=ddCoreProbeWord(a),y=ddCoreProbeWord(b);
 if(x<4&&y<4)return y;
 return x==a&&y==b?-2:-3; // -2 unsupported/unwritten, -3 incoherent error.
}
static u32 ddProofResponse(u32 n,int requested,u32 tid){
 u32 x=(n^(0x9e3779b9u*(requested+1)))+tid;return ((x<<13)|(x>>19))^0xd13a71c5u;
}
static void ddProofInit(unsigned i,int requested){
 DdCoreProof *p=ddCoreProof+i;__atomic_store_n(&p->accepted,0,__ATOMIC_RELEASE);p->self=NULL;p->tid=0;p->observation=-3;p->requested=requested;p->mainObservation=ddObserveCore();
 p->response=0;p->ideal=-1;p->idealResult=-1;p->maskResult=-1;for(unsigned k=0;k<4;k++)p->mask[k]=0xff;
 __atomic_store_n(&p->challenge,++ddCoreSerial*0x71be92f1u,__ATOMIC_RELEASE);
}
static int ddProofOnWorker(unsigned i){
 DdCoreProof*p=ddCoreProof+i;u32 ticket=__atomic_load_n(&p->challenge,__ATOMIC_ACQUIRE);int actual=ddObserveCore();u32 tid=0;if(svcGetThreadId(&tid,CUR_THREAD_HANDLE)!=0)tid=0;
 p->self=threadGetCurrent();p->tid=tid;p->observation=actual;__atomic_store_n(&p->response,ddProofResponse(ticket,p->requested,tid),__ATOMIC_RELEASE);return actual>=0?actual:-1;
}
static int ddProofCheck(unsigned i,Thread thread){
 DdCoreProof*p=ddCoreProof+i;
 u32 answer=__atomic_load_n(&p->response,__ATOMIC_ACQUIRE);
 if(!thread||p->self!=thread||!p->self||answer!=ddProofResponse(p->challenge,p->requested,p->tid))return 0;
 // ThreadGetCurrent==thread and the nonce prove actual worker execution. Accept
 // affinity without proof of residency only if both callers explicitly saw the unsupported service.
 if(p->observation!=p->requested && !(p->mainObservation==-2&&p->observation==-2))return 0;
 s32 ideal=-1;u8 mask[4]={0xa5,0xa5,0xa5,0xa5};Handle h=threadGetHandle(thread);
 p->idealResult=svcGetThreadIdealProcessor(&ideal,h);if(p->idealResult==0&&ideal>=0&&ideal<4)p->ideal=ideal;
 p->maskResult=svcGetThreadAffinityMask(mask,h,4);for(unsigned k=0;k<4;k++)p->mask[k]=p->maskResult==0&&mask[k]<=1?mask[k]:0xff;
 __atomic_store_n(&p->accepted,1,__ATOMIC_RELEASE);return 1;
}
int ddWorkerRequestedCore(unsigned i){return i<2&&__atomic_load_n(&ddCoreProof[i].accepted,__ATOMIC_ACQUIRE)?ddCoreProof[i].requested:-1;}
int ddWorkerReportedCore(unsigned i){return i<2&&__atomic_load_n(&ddCoreProof[i].accepted,__ATOMIC_ACQUIRE)&&ddCoreProof[i].observation>=0?ddCoreProof[i].observation:-1;}
int ddWorkerProofInfo(unsigned i,unsigned field){if(i>=2)return -1;DdCoreProof*p=ddCoreProof+i;switch(field){
 case 0:return p->mainObservation;case 1:return p->observation;case 2:return p->accepted;case 3:return p->tid;case 4:return p->ideal;
 case 5:return p->idealResult;case 6:return p->maskResult;case 7:return p->mask[0]|(p->mask[1]<<8)|(p->mask[2]<<16)|((u32)p->mask[3]<<24);default:return -1;}}

// Durations are wall ticks, including preemption. Publish modulo 2^32.
static unsigned jobs130[9];
static inline void job130(unsigned i,unsigned n){
    __atomic_fetch_add(jobs130+i,n,__ATOMIC_RELAXED);
}
unsigned ddJob130(unsigned i){return __atomic_load_n(jobs130+i,__ATOMIC_RELAXED);}
static inline unsigned now130(void){return (unsigned)svcGetSystemTick();}
static void ddDspWorkerLoop(void *unused){
    (void)unused;
    __atomic_store_n(&ddDspCore,ddProofOnWorker(0),__ATOMIC_RELEASE);
    LightEvent_Signal(&ddDspStarting);
    for(;;){
        LightEvent_Wait(&ddDspRequest);
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        if(__atomic_load_n(&ddDspStopping,__ATOMIC_ACQUIRE))return;
        unsigned t130=now130();
        ddDspJobFn(ddDspFirst,ddDspLast);
        job130(1,now130()-t130);job130(0,1);
        __atomic_thread_fence(__ATOMIC_RELEASE);
        LightEvent_Signal(&ddDspDone);
    }
}
static void ddDspWorkerStop(void){
    if(!ddDspWorker)return;
    __atomic_store_n(&ddCoreProof[0].accepted,0,__ATOMIC_RELEASE);
    __atomic_store_n(&ddDspStopping,1,__ATOMIC_RELEASE);
    LightEvent_Signal(&ddDspRequest);
    threadJoin(ddDspWorker,U64_MAX);threadFree(ddDspWorker);ddDspWorker=NULL;
    __atomic_store_n(&ddDspCore,-1,__ATOMIC_RELEASE);
}
static void ddDspWorkerClose(void){
    ddDspWorkerStop();
    if(ddDspBudgetChanged){APT_SetAppCpuTimeLimit(ddDspOldBudget);ddDspBudgetChanged=0;}
}
static int ddDspTryCore(int core){ddProofInit(0,core);
    __atomic_store_n(&ddDspStopping,0,__ATOMIC_RELEASE);
    __atomic_store_n(&ddDspCore,-1,__ATOMIC_RELEASE);
    LightEvent_Init(&ddDspRequest,RESET_ONESHOT);
    LightEvent_Init(&ddDspDone,RESET_ONESHOT);
    LightEvent_Init(&ddDspStarting,RESET_ONESHOT);
    ddDspWorker=threadCreate(ddDspWorkerLoop,NULL,0x8000,0x30,core,false);
    if(!ddDspWorker)return 0;
    LightEvent_Wait(&ddDspStarting);
    if(!ddProofCheck(0,ddDspWorker)){ddDspWorkerStop();return 0;}
    return 1;
}
int ddDspWorkAvailable(void){
    int expected=0;
    if(__atomic_compare_exchange_n(&ddDspAttempted,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
        bool newer=false;
        if(R_SUCCEEDED(APT_CheckNew3DS(&newer))&&newer){
            if(!ddDspTryCore(2)&&!ddDspTryCore(3)){
                u32 budget=0;
                // Only reserve if prior allocation can be restored.
                if(R_SUCCEEDED(APT_GetAppCpuTimeLimit(&budget))){
                    if(budget>=80||R_SUCCEEDED(APT_SetAppCpuTimeLimit(80))){
                        if(budget<80){ddDspBudgetChanged=1;ddDspOldBudget=budget;}
                        ddDspTryCore(1);
                    }
                }
            }
            if(ddDspWorker)atexit(ddDspWorkerClose);
            else ddDspWorkerClose();
        }
        __atomic_store_n(&ddDspAttempted,2,__ATOMIC_RELEASE);
    }else if(expected!=2)return 0;
    return ddDspWorker!=NULL;
}
int ddDspWorkerCore(void){return __atomic_load_n(&ddDspCore,__ATOMIC_ACQUIRE);}
#include <stdint.h>
// Measure the entire group, including dispatch and join. Prefer serial until
// a substantial local speedup is observed. Quiet groups never dispatch.
// Timings steer scheduling only, not DSP state or audio output.
typedef struct {
 uint64_t serial,parallel;
 uint16_t ns,np,cooldown,age;
 uint8_t fast;
} DdDspBin;
static inline unsigned ddAdaptiveBin(unsigned score){unsigned i=score/8;return i>7?7:i;}
static inline int ddAdaptiveSelect(DdDspBin *b,unsigned score){
 if(score<18)return 0;
 if(b->cooldown){--b->cooldown;return 0;}
 if(b->ns<6)return 0;
 if(b->np<4)return 1;
 if(b->fast){
   // Recalibrate on real work periodically. Serial probe does not alter audio.
   if(!(++b->age&31))return 0;
   return 1;
 }
 return 0;
}
static inline void ddAdaptiveObserve(DdDspBin*b,int split,uint64_t elapsed){
 if(!elapsed||elapsed>1000000000ULL)return; // broken clock or host stall
 if(split){
   if(b->np<4){b->parallel+=elapsed;++b->np;}
   else b->parallel=b->parallel-b->parallel/4+elapsed;
 }else{
   if(b->ns<6){b->serial+=elapsed;++b->ns;}
   else b->serial=b->serial-b->serial/6+elapsed;
 }
 if(b->np>=4&&b->ns>=6){
   // 20% headroom for frame-level merge and timing noise.
   int fast=b->parallel*6*5 < b->serial*4*4;
   if(fast)b->fast=1;
   else{b->fast=0;b->cooldown=384;b->ns=b->np=b->age=0;b->serial=b->parallel=0;}
 }
}

static DdDspBin ddDspBins[8];
uint64_t ddDspMeasureTick(void){return svcGetSystemTick();}
int ddDspAdaptivePermit(unsigned score){return ddAdaptiveSelect(ddDspBins+ddAdaptiveBin(score),score);}
void ddDspAdaptiveResult(unsigned score,int split,uint64_t elapsed){if(score>=18)ddAdaptiveObserve(ddDspBins+ddAdaptiveBin(score),split,elapsed);}

int ddDspWorkBegin(DdDspJob fn,unsigned first,unsigned last){
    if(__atomic_load_n(&ddDspAttempted,__ATOMIC_ACQUIRE)!=2||!ddDspWorker||!fn||first>=last)return 0;
    unsigned idle=0;
    if(!__atomic_compare_exchange_n(&ddDspBusy,&idle,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
        return 0;
    ddDspJobFn=fn;ddDspFirst=first;ddDspLast=last;
    __atomic_thread_fence(__ATOMIC_RELEASE);LightEvent_Signal(&ddDspRequest);return 1;
}
void ddDspWorkWait(void){
    unsigned t130=now130();
    LightEvent_Wait(&ddDspDone);__atomic_thread_fence(__ATOMIC_ACQUIRE);
    job130(2,now130()-t130);
    __atomic_store_n(&ddDspBusy,0,__ATOMIC_RELEASE);
}

static LightLock alarmLock=1;
static CondVar alarmChanged;
void ddAlarmLock(void){LightLock_Lock(&alarmLock);}
void ddAlarmUnlock(void){LightLock_Unlock(&alarmLock);}
void ddAlarmWake(void){CondVar_Signal(&alarmChanged);}
void ddAlarmWait(s64 ns){
    if(ns<0)CondVar_Wait(&alarmChanged,&alarmLock);
    else CondVar_WaitTimeout(&alarmChanged,&alarmLock,ns);
}
int ddStartAlarm(void (*entry)(void *)){
    return threadCreate(entry,NULL,0x8000,0x2b,-2,true)!=NULL;
}
void ddSleepTicks(s64 ticks){
    if(ticks<=0){svcSleepThread(0);return;}
    while(ticks>0){
        s64 t=ticks>40500000LL*60?40500000LL*60:ticks;
        svcSleepThread((t*2000+80)/81);
        ticks-=t;
    }
}
#endif

// One producer/render thread, one bounded CPU-only helper. No GPU API, APT budget
// request, or persistent game pointer on the helper. Original scene owner fences
// every successful launch before returning to gameplay or destroying any asset.
#ifndef DD_HOST_SYNC
#include <stdlib.h>
extern int ddDspWorkAvailable(void) __attribute__((weak));
extern int ddDspWorkerCore(void) __attribute__((weak));
extern void ddShadowWorkBatch(void);
static Thread swThread;static LightEvent swWake,swDone,swStart;
static int swTried,swActual=-1,swQuit,swRunning,swShared;
extern int ddDspWorkBegin(void (*)(unsigned,unsigned),unsigned,unsigned) __attribute__((weak));
extern void ddDspWorkWait(void) __attribute__((weak));
unsigned ddMeshSharedBatches,ddMeshSharedBusy;
static void swOnDsp(unsigned first,unsigned last){(void)first;(void)last;ddShadowWorkBatch();}
typedef void(*DdBandFn)(void*,unsigned,unsigned);
static DdBandFn swBandFn;static void*swBandArg;static unsigned swBandLo,swBandHi,swBandFP,swRaised;
static unsigned swBandReadFP(void){unsigned t;__asm__ volatile("vmrs %0,fpscr":"=r"(t));return t;}
static void swBandSetFP(unsigned f){__asm__ volatile("vmsr fpscr,%0"::"r"(f):"memory");}
static void swLoop(void *u){
 (void)u;__atomic_store_n(&swActual,ddProofOnWorker(1),__ATOMIC_RELEASE);LightEvent_Signal(&swStart);
 for(;;){LightEvent_Wait(&swWake);__atomic_thread_fence(__ATOMIC_ACQUIRE);
  if(__atomic_load_n(&swQuit,__ATOMIC_ACQUIRE))return;
  unsigned off130=swBandFn?6:3,t130=now130();
  if(swBandFn){unsigned fp=swBandReadFP();swBandSetFP((fp&~0x07c0009fu)|(swBandFP&0x07c0009fu));
     swBandFn(swBandArg,swBandLo,swBandHi);swRaised=swBandReadFP()&0x9fu;swBandSetFP(fp);
  }else ddShadowWorkBatch();
  job130(off130+1,now130()-t130);job130(off130,1);
  __atomic_thread_fence(__ATOMIC_RELEASE);LightEvent_Signal(&swDone);
 }
}
void ddMeshWorkWait(void){
 if(swRunning==2){ddDspWorkWait();swRunning=0;return;}
 if(swRunning){unsigned t130=now130();LightEvent_Wait(&swDone);__atomic_thread_fence(__ATOMIC_ACQUIRE);
  job130(swRunning==3?8:5,now130()-t130);swRunning=0;}
}
static void swClose(void){if(!swThread)return;__atomic_store_n(&ddCoreProof[1].accepted,0,__ATOMIC_RELEASE);ddMeshWorkWait();__atomic_store_n(&swQuit,1,__ATOMIC_RELEASE);
 LightEvent_Signal(&swWake);threadJoin(swThread,U64_MAX);threadFree(swThread);swThread=NULL;swActual=-1;}
int ddMeshWorkerCore(void){return __atomic_load_n(&swActual,__ATOMIC_ACQUIRE);}
int ddMeshWorkAvailable(void){
 if(swTried)return swThread!=NULL||swShared;
 swTried=1;bool modern=false;if(!ddDspWorkAvailable||!ddDspWorkerCore||R_FAILED(APT_CheckNew3DS(&modern))||!modern)return 0;
 (void)ddDspWorkAvailable();int reserved=ddWorkerRequestedCore(0);if(reserved<0)return 0;
 for(int core=3;core>=2;--core){if(core==reserved)continue;ddProofInit(1,core);
  __atomic_store_n(&swQuit,0,__ATOMIC_RELEASE);__atomic_store_n(&swActual,-1,__ATOMIC_RELEASE);
  LightEvent_Init(&swWake,RESET_ONESHOT);LightEvent_Init(&swDone,RESET_ONESHOT);LightEvent_Init(&swStart,RESET_ONESHOT);
  swThread=threadCreate(swLoop,NULL,0x6000,0x33,core,false);if(!swThread)continue;
  LightEvent_Wait(&swStart);if(!ddProofCheck(1,swThread)){swClose();continue;}
  atexit(swClose);return 1;
 }
 // The original DSP owner holds/restores any system-core allocation. The mesh
 // borrows only through its guarded one-task CAS, never overwrites a descriptor.
 swShared=ddDspWorkBegin&&ddDspWorkWait&&reserved>=1;return swShared;
}
int ddMeshSharesDSP(void){return swShared;}
int ddMeshWorkStart(void){
 if(swRunning)return 0;
 if(!swThread){if(!swShared)return 0;
  if(!ddDspWorkBegin(swOnDsp,0,1)){++ddMeshSharedBusy;return 0;}
  swRunning=2;++ddMeshSharedBatches;return 1;
 }swRunning=1;__atomic_thread_fence(__ATOMIC_RELEASE);LightEvent_Signal(&swWake);return 1;}
#endif


// Dedicated verified graphics helper only; never competes for the shared DSP lease.
// Read-only early admission for the speculative static-ground snapshots. The original actual dispatcher rechecks.
// Only the render batch owner may collect its own pending workers.
int ddCollectMesh215(void){
 if(swRunning!=1||!LightEvent_TryWait(&swDone))return 0;
 __atomic_thread_fence(__ATOMIC_ACQUIRE);swRunning=0;return 1;
}
int ddCollectAssist215(void){
 if(!LightEvent_TryWait(&ddDspDone))return 0;
 __atomic_thread_fence(__ATOMIC_ACQUIRE);
 __atomic_store_n(&ddDspBusy,0,__ATOMIC_RELEASE);return 1;
}
int ddGndBandAdmission98(void){return swThread!=0&&!swShared&&!swRunning&&ddWorkerRequestedCore(1)>=2;}
int ddRasterBandStart(DdBandFn fn,void*arg,unsigned first,unsigned end){
 if(!fn||first>=end||swRunning||!ddMeshWorkAvailable()||!swThread||ddWorkerRequestedCore(1)<2)return 0;
 unsigned fp=swBandReadFP();if(fp&0x9f00u)return 0;
 swBandFn=fn;swBandArg=arg;swBandLo=first;swBandHi=end;swBandFP=fp;swRaised=0;swRunning=3;
 __atomic_thread_fence(__ATOMIC_RELEASE);LightEvent_Signal(&swWake);return 1;
}
int ddHarvest155(DdBandFn fn){if(swRunning!=3||swBandFn!=fn||!LightEvent_TryWait(&swDone))return 0;
 __atomic_thread_fence(__ATOMIC_ACQUIRE);swRunning=0;unsigned fp=swBandReadFP();swBandSetFP(fp|swRaised);swBandFn=NULL;swBandArg=NULL;return 1;
}
void ddRasterBandWait(void){if(swRunning!=3)return;ddMeshWorkWait();
 unsigned fp=swBandReadFP();swBandSetFP(fp|swRaised);swBandFn=NULL;swBandArg=NULL;}
