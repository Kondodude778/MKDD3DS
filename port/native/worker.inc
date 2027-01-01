// Included by sync.c so cancellation and queue waits share one protocol.
// Detached OS handles are owned by libctru. The game record remains valid
// until the worker publishes completion under the registry lock.
typedef void *(*Entry)(void *);
typedef struct {
    void *record,*arg;
    Entry entry;
    int paused,stop,detached,slow;
    LightLock *waiting;
    CondVar *condition;
} Worker;
static Worker slots[48];
static _Thread_local Worker *self;
static _Thread_local unsigned held;
static _Thread_local int masked;
#ifdef DD_HOST_SYNC
static LightLock registry=PTHREAD_MUTEX_INITIALIZER,critical=PTHREAD_MUTEX_INITIALIZER;
static CondVar changed=PTHREAD_COND_INITIALIZER;
#define CondVar_Broadcast pthread_cond_broadcast
#define LightLock_TryLock pthread_mutex_trylock
#else
static LightLock registry=1,critical=1;
static CondVar changed;
extern void ddBindThread(void *);
extern void ddThreadState(void *,int,int,void *);
#endif
static Worker *findWorker(void *record){
    if(record)for(unsigned i=0;i<sizeof slots/sizeof *slots;i++)
        if(slots[i].record==record)return &slots[i];
    return NULL;
}
static void finishWorker(void *value){
    Worker *w=self;
    if(masked){masked=0;LightLock_Unlock(&critical);}
    LightLock_Lock(&registry);
    ddThreadState(w->record,w->detached||w->stop?0:8,0,value);
    w->record=NULL;
    self=NULL;
    CondVar_Broadcast(&changed);
    LightLock_Unlock(&registry);
}
static void exitWorker(void){
    finishWorker(NULL);
#ifdef DD_HOST_SYNC
    pthread_exit(NULL);
#else
    threadExit(0);
#endif
}
static void checkpoint(void){
    Worker *w=self;
    if(!w||held||masked||!__atomic_load_n(&w->slow,__ATOMIC_ACQUIRE))return;
    LightLock_Lock(&registry);
    while(w->paused&&!w->stop)CondVar_Wait(&changed,&registry);
    int stopped=w->stop;
    LightLock_Unlock(&registry);
    if(stopped)exitWorker();
}
#ifdef DD_HOST_SYNC
static void *workerMain(void *arg)
#else
static void workerMain(void *arg)
#endif
{
    Worker *w=arg;
    self=w;
    ddBindThread(w->record);
    checkpoint();
    void *value=w->entry(w->arg);
    finishWorker(value);
#ifdef DD_HOST_SYNC
    return NULL;
#endif
}
int ddCreateWorker(void *record,Entry entry,void *arg,unsigned size,int priority,int detached){
    if(!record||!entry||!size||priority<0||priority>31)return 0;
    LightLock_Lock(&registry);
    Worker *w=NULL;
    if(!findWorker(record))for(unsigned i=0;i<sizeof slots/sizeof *slots;i++){
        if(!slots[i].record){w=&slots[i];break;}
    }
    if(!w){LightLock_Unlock(&registry);return 0;}
    *w=(Worker){.record=record,.entry=entry,.arg=arg,.paused=1,.detached=detached,.slow=1};
    ddThreadState(record,1,1,NULL);
#ifdef DD_HOST_SYNC
    pthread_t thread;
    int ok=pthread_create(&thread,NULL,workerMain,w)==0;
    if(ok)pthread_detach(thread);
#else
    // Match the normal application priority range and preserve relative order.
    // Allow the scheduler to use available cores, with a default-core fallback.
    if(size<0x8000)size=0x8000;
    int prio=0x20+priority;
    if(prio>0x3f)prio=0x3f;
    Thread thread=threadCreate(workerMain,w,size,prio,-1,true);
    if(!thread)thread=threadCreate(workerMain,w,size,prio,-2,true);
    int ok=thread!=NULL;
#endif
    if(!ok){ddThreadState(record,0,0,NULL);w->record=NULL;}
    LightLock_Unlock(&registry);
    return ok;
}
int OSIsThreadTerminated(void *record){
    LightLock_Lock(&registry);
    int done=!findWorker(record);
    LightLock_Unlock(&registry);
    return done;
}
void OSDetachThread(void *record){
    LightLock_Lock(&registry);
    Worker *w=findWorker(record);
    if(w)w->detached=1;
    LightLock_Unlock(&registry);
}
long OSResumeThread(void *record){
    LightLock_Lock(&registry);
    Worker *w=findWorker(record);
    int old=w?w->paused:0;
    if(old){
        w->paused--;
        ddThreadState(record,w->paused?1:2,w->paused,NULL);
        if(!w->paused){
            __atomic_store_n(&w->slow,w->stop,__ATOMIC_RELEASE);
            CondVar_Broadcast(&changed);
        }
    }
    LightLock_Unlock(&registry);
    return old;
}
long OSSuspendThread(void *record){
    LightLock_Lock(&registry);
    Worker *w=findWorker(record);
    int old=w?w->paused:0;
    if(w){
        ddThreadState(record,1,++w->paused,NULL);
        __atomic_store_n(&w->slow,1,__ATOMIC_RELEASE);
    }
    int own=w&&w==self;
    LightLock_Unlock(&registry);
    if(own)checkpoint();
    return old;
}
void OSCancelThread(void *record){
    LightLock_Lock(&registry);
    Worker *w=findWorker(record);
    if(!w){LightLock_Unlock(&registry);return;}
    w->stop=1;
    __atomic_store_n(&w->slow,1,__ATOMIC_RELEASE);
    CondVar_Broadcast(&changed);
    if(w==self){LightLock_Unlock(&registry);checkpoint();return;}
    while(w->record==record){
        if(w->waiting){
            // The waiter registers before releasing the queue lock. Acquire
            // both locks without inverting lock order or losing a signal.
            if(LightLock_TryLock(w->waiting)){
                LightLock_Unlock(&registry);
#ifdef DD_HOST_SYNC
                sched_yield();
#else
                svcSleepThread(100000);
#endif
                LightLock_Lock(&registry);
                continue;
            }
            CondVar_Broadcast(w->condition);
            LightLock_Unlock(w->waiting);
        }
        CondVar_Wait(&changed,&registry);
    }
    LightLock_Unlock(&registry);
}
static void waitQueue(CondVar *cv,LightLock *lock){
    Worker *w=self;
    if(!w||held||masked){CondVar_Wait(cv,lock);return;}
    LightLock_Lock(&registry);
    int wait=!w->stop&&!w->paused;
    if(wait){w->waiting=lock;w->condition=cv;}
    LightLock_Unlock(&registry);
    if(wait)CondVar_Wait(cv,lock);
    LightLock_Lock(&registry);
    w->waiting=NULL;w->condition=NULL;
    int pause=w->paused||w->stop;
    LightLock_Unlock(&registry);
    if(pause){
        LightLock_Unlock(lock);
        checkpoint();
        LightLock_Lock(lock);
    }
}
int OSDisableInterrupts(void){
    if(masked)return 0;
    LightLock_Lock(&critical);masked=1;return 1;
}
int OSEnableInterrupts(void){
    if(!masked)return 1;
    masked=0;LightLock_Unlock(&critical);return 0;
}
int OSRestoreInterrupts(int enabled){
    return enabled?OSEnableInterrupts():OSDisableInterrupts();
}
