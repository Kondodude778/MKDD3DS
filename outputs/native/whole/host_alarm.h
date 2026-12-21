#include <pthread.h>
#include <stdint.h>
#include <time.h>
#include <stdlib.h>
typedef int64_t s64;
typedef struct Alarm OSAlarm;
typedef void (*OSAlarmHandler)(OSAlarm *,void *);
struct Alarm{OSAlarmHandler handler;unsigned tag;s64 fire;OSAlarm *prev,*next;};
static pthread_mutex_t alarmLock=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t updated=PTHREAD_COND_INITIALIZER;
static void ddAlarmLock(void){pthread_mutex_lock(&alarmLock);}
static void ddAlarmUnlock(void){pthread_mutex_unlock(&alarmLock);}
static void ddAlarmWake(void){pthread_cond_signal(&updated);}
static void ddAlarmWait(s64 ns){
    if(ns<0)pthread_cond_wait(&updated,&alarmLock);
    else{
        struct timespec delay={ns/1000000000,ns%1000000000};
        pthread_cond_timedwait_relative_np(&updated,&alarmLock,&delay);
    }
}
static void (*alarmEntry)(void *);
static void *alarmMain(void *arg){alarmEntry(arg);return NULL;}
static int ddStartAlarm(void (*entry)(void *)){
    pthread_t id;
    alarmEntry=entry;
    if(pthread_create(&id,NULL,alarmMain,NULL))return 0;
    pthread_detach(id);
    return 1;
}
static s64 OSGetTime(void){
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC,&ts);
    return ts.tv_sec*40500000LL+ts.tv_nsec*81LL/2000;
}
#define OSGetCurrentContext() NULL
#define OSPanic(...) abort()
