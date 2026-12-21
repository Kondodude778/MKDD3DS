#include <3ds.h>
#include <time.h>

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
s64 OSGetTime(void){
    if(!__atomic_load_n(&started,__ATOMIC_ACQUIRE)){
        LightLock_Lock(&lock);
        if(!started){
            origin=((s64)osGetTime()-3155673600000LL)*(RATE/1000);
            epoch=svcGetSystemTick();
            __atomic_store_n(&started,1,__ATOMIC_RELEASE);
        }
        LightLock_Unlock(&lock);
    }
    return origin+elapsed(svcGetSystemTick()-epoch);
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
    static unsigned lastScene,epochSeen;
    static s64 cursor;
    const s64 quantum=RATE/60;
    unsigned generation=__atomic_load_n(&clockEpoch,__ATOMIC_ACQUIRE);
    if(!scene){lastScene=0;return 1;}
    s64 now=ddFrameTime();
    if(lastScene!=scene||generation!=epochSeen||now<cursor){
        lastScene=scene;
        epochSeen=generation;
        cursor=now;
        return 1;
    }
    s64 steps=(now-cursor)/quantum;
    // No frame-count cap: even a single 200 ms presentation owes 12
    // updates. Real suspend/resume and scene changes reset the epoch.
    cursor+=steps*quantum;
    return (unsigned)steps;
}
