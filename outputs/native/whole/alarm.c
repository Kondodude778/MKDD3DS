// All alarms currently submitted by the recovered game are one-shot.
// The queue lock protects deadlines. The interrupt gate covers the entire
// callback so a cancelling caller may safely free a stack-allocated alarm.
#ifdef DD_HOST_ALARM
#include "host_alarm.h"
#else
#include <dolphin/os.h>
extern void ddAlarmLock(void);
extern void ddAlarmUnlock(void);
extern void ddAlarmWake(void);
extern void ddAlarmWait(s64 ns);
extern int ddStartAlarm(void (*entry)(void *));
#endif
static OSAlarm *head;
static int launched;
static s64 nanos(s64 ticks){
    // Round up fractional nanoseconds. Long deadlines are rechecked in
    // bounded windows to avoid overflowing tick products.
    if(ticks>40500000LL*60)ticks=40500000LL*60;
    return (ticks*2000+80)/81;
}
static void removeAlarm(OSAlarm *a){
    if(!a->handler)return;
    if(a->prev)a->prev->next=a->next;
    else head=a->next;
    if(a->next)a->next->prev=a->prev;
    a->prev=a->next=NULL;
    a->handler=NULL;
}
static void service(void *unused){
    (void)unused;
    for(;;){
        ddAlarmLock();
        while(!head)ddAlarmWait(-1);
        s64 remaining=head->fire-OSGetTime();
        if(remaining>0){
            ddAlarmWait(nanos(remaining));
            ddAlarmUnlock();
            continue;
        }
        // Do not keep an alarm pointer while dropping the lock.
        ddAlarmUnlock();
        int enabled=OSDisableInterrupts();
        ddAlarmLock();
        OSAlarm *due=head;
        OSAlarmHandler cb=NULL;
        if(due&&due->fire<=OSGetTime()){
            cb=due->handler;
            removeAlarm(due);
        }
        ddAlarmUnlock();
        if(cb)cb(due,OSGetCurrentContext());
        OSRestoreInterrupts(enabled);
    }
}
void OSCreateAlarm(OSAlarm *a){*a=(OSAlarm){0};}
void OSCancelAlarm(OSAlarm *a){
    int enabled=OSDisableInterrupts();
    ddAlarmLock();
    int first=head==a;
    removeAlarm(a);
    if(first)ddAlarmWake();
    ddAlarmUnlock();
    OSRestoreInterrupts(enabled);
}
void OSSetAlarm(OSAlarm *a,s64 ticks,OSAlarmHandler cb){
    if(!cb){OSCancelAlarm(a);return;}
    int enabled=OSDisableInterrupts();
    ddAlarmLock();
    if(!launched)launched=ddStartAlarm(service);
    if(!launched){
        ddAlarmUnlock();
        OSRestoreInterrupts(enabled);
        OSPanic(__FILE__,__LINE__,"Unable to start alarm thread");
        return;
    }
    removeAlarm(a);
    s64 now=OSGetTime();
    a->fire=ticks<=0?now:ticks>__INT64_MAX__-now?__INT64_MAX__:now+ticks;
    a->handler=cb;
    OSAlarm *before=NULL,*after=head;
    while(after&&after->fire<=a->fire){before=after;after=after->next;}
    a->prev=before;a->next=after;
    if(before)before->next=a;
    else head=a;
    if(after)after->prev=a;
    if(!before)ddAlarmWake();
    ddAlarmUnlock();
    OSRestoreInterrupts(enabled);
}
