#include <assert.h>
#include <pthread.h>
#include <stdint.h>
typedef void *Message;
typedef pthread_mutex_t LightLock;
typedef pthread_mutex_t RecursiveLock;
typedef pthread_cond_t CondVar;
typedef struct {
    LightLock lock;
    CondVar readable,writable;
    Message *items;
    long capacity,head,used;
} Queue;
#define LightLock_Init(p) pthread_mutex_init(p,NULL)
#define LightLock_Lock pthread_mutex_lock
#define LightLock_Unlock pthread_mutex_unlock
#define CondVar_Init(p) pthread_cond_init(p,NULL)
#define CondVar_Wait pthread_cond_wait
#define CondVar_Signal pthread_cond_signal
#define RecursiveLock_Lock pthread_mutex_lock
#define RecursiveLock_Unlock pthread_mutex_unlock
#define RecursiveLock_TryLock pthread_mutex_trylock
static void RecursiveLock_Init(RecursiveLock *p){
    pthread_mutexattr_t a;
    assert(!pthread_mutexattr_init(&a));
    assert(!pthread_mutexattr_settype(&a,PTHREAD_MUTEX_RECURSIVE));
    assert(!pthread_mutex_init(p,&a));
    pthread_mutexattr_destroy(&a);
}
#include <sched.h>
typedef struct {int state,paused;void *result;} HostRecord;
static _Thread_local void *bound;
static void ddBindThread(void *t){bound=t;}
static void ddThreadState(void *record,int state,int count,void *value){
    *(HostRecord *)record=(HostRecord){state,count,value};
}
