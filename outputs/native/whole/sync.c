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
