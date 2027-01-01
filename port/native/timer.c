// DD_J286
// DD_J284
#include <3ds.h>
#include <time.h>
#include <dolphin/vi.h>

unsigned long __OSBusClock=162000000;
unsigned long __OSCoreClock=486000000;
enum { RATE=40500000 };
static LightLock lock=1; // libctru unlocked state
static int started;
static s64 origin;
static u64 epoch;
static s64 elapsed(u64 ticks){
    return (ticks/SYSCLOCK_ARM11)*RATE+(ticks%SYSCLOCK_ARM11)*RATE/SYSCLOCK_ARM11;
}
// osGetTime reports milliseconds since 1900. Dolphin uses 2000-01-01.
// Sample wall time only once so that changing the RTC cannot rewind a race.
// Only APT writes this two-slot clock. Readers on the VI/alarm threads
// always have a published slot even if they interrupt the writer.
typedef struct {u64 lost,hold;} Virtual286;
static Virtual286 clocks286[2];
static unsigned current286;
static u64 live286(void){
    unsigned v;
    u64 lost,hold,now;
    do{
        v=__atomic_load_n(&current286,__ATOMIC_ACQUIRE);
        Virtual286 *p=clocks286+(v&1);
        lost=__atomic_load_n(&p->lost,__ATOMIC_RELAXED);
        hold=__atomic_load_n(&p->hold,__ATOMIC_RELAXED);
        now=hold?hold:svcGetSystemTick();
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
    }while(v!=__atomic_load_n(&current286,__ATOMIC_RELAXED));
    return now-lost;
}
void ddClockPark286(int pause){
    unsigned v=__atomic_load_n(&current286,__ATOMIC_ACQUIRE);
    Virtual286 a=clocks286[v&1],*b=clocks286+((v+1)&1);
    if(!!pause==!!a.hold)return;
    u64 now=svcGetSystemTick();
    if(pause)a.hold=now;
    else{a.lost+=now-a.hold;a.hold=0;}
    __atomic_store_n(&b->lost,a.lost,__ATOMIC_RELAXED);
    __atomic_store_n(&b->hold,a.hold,__ATOMIC_RELAXED);
    __atomic_store_n(&current286,v+1,__ATOMIC_RELEASE);
}
s64 OSGetTime(void){
    if(!__atomic_load_n(&started,__ATOMIC_ACQUIRE)){
        LightLock_Lock(&lock);
        if(!started){
            origin=((s64)osGetTime()-3155673600000LL)*(RATE/1000);
            epoch=live286();
            __atomic_store_n(&started,1,__ATOMIC_RELEASE);
        }
        LightLock_Unlock(&lock);
    }
    return origin+elapsed(live286()-epoch);
}
unsigned long OSGetTick(void){return (unsigned long)OSGetTime();}
void OSYieldThread(void){svcSleepThread(0);}
typedef struct {int sec,min,hour,mday,mon,year,wday,yday,msec,usec;} Calendar;
void OSTicksToCalendarTime(s64 ticks,Calendar *c){
    s64 fraction=ticks%RATE;
    if(fraction<0)fraction+=RATE;
    time_t t=(time_t)((ticks-fraction)/RATE+946684800);
    struct tm tm;
    if(!gmtime_r(&t,&tm)){*c=(Calendar){0};return;}
    int us=(int)(fraction*1000000/RATE);
    *c=(Calendar){tm.tm_sec,tm.tm_min,tm.tm_hour,tm.tm_mday,tm.tm_mon,
        tm.tm_year+1900,tm.tm_wday,tm.tm_yday,us/1000,us%1000};
}

// The Dolphin time base is 40.5 MHz. Keep fractional ticks, never round
// milliseconds or feed a variable dt into the original simulation.
static unsigned clockEpoch;
void ddResetClock(void){__atomic_add_fetch(&clockEpoch,1,__ATOMIC_RELEASE);}
__attribute__((noinline)) s64 ddFrameTime(void){return OSGetTime();}
unsigned ddStepsDue(unsigned scene){
    static unsigned lastScene,epochSeen,lastHz;
    static s64 cursor;
    // The original PAL50 run loop advances once per 50-Hz VI, while
    // EURGB60/NTSC advance at 60. Preserve this rate even when draws skip.
    unsigned hz=VIGetTvFormat()==VI_PAL?50:60;
    const s64 quantum=RATE/hz;
    unsigned generation=__atomic_load_n(&clockEpoch,__ATOMIC_ACQUIRE);
    if(!scene){lastScene=0;return 1;}
    s64 now=ddFrameTime();
    static unsigned priorVI284;
    unsigned vi=VIGetRetraceCount(),viSpan=vi-priorVI284;
    priorVI284=vi;
    if(lastScene!=scene||generation!=epochSeen||lastHz!=hz||now<cursor){
        lastScene=scene;
        epochSeen=generation;
        lastHz=hz;
        cursor=now;
        return 1;
    }
    // A suspended process did not receive the corresponding VIs. A slow
    // render with the VI thread still running must keep all its simulation.
    if(now-cursor>RATE/2 && (s64)viSpan*quantum<(now-cursor)/2){
        extern void ddMissedVI284(void);
        ddMissedVI284();
        cursor=now;
        return 1;
    }
    s64 steps=(now-cursor)/quantum;
    // No frame-count cap: even a single 200 ms presentation owes 12
    // updates. Real suspend/resume and scene changes reset the epoch.
    cursor+=steps*quantum;
    return (unsigned)steps;
}
