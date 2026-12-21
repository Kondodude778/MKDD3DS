#include <dolphin/os.h>
#include <dolphin/ai.h>
extern void ddDacOpen(void);
extern void ddDacPush(const s16 *,unsigned,unsigned);
static OSAlarm timer;
static OSTime next;
static s16 *pcm;
static s16 *(*movie)(s32);
static AIDCallback callback;
static unsigned bytes,hz=32000;
static int playing,initialized;

// Maintain the producer clock even if the device has no DSP firmware.
// Movie-only playback uses the same cadence as a 7-subframe JAS frame.
static void tick(OSAlarm *alarm,OSContext *ctx){
    (void)ctx;
    unsigned frames=playing?bytes/4:560,rate=playing?hz:32000;
    if(!frames||(!playing&&!movie))return;
    if(playing){
        ddDacPush(pcm,frames,rate);
        if(callback)callback();
    }else{
        s16 *data=movie(frames);
        if(data)ddDacPush(data,frames,rate);
    }
    if(!playing&&!movie)return;
    OSTime interval=(40500000LL*frames+rate/2)/rate;
    next+=interval;
    OSTime now=OSGetTime();
    if(next<=now)next=now+interval;
    OSSetAlarm(alarm,next-now,tick);
}
static void schedule(void){
    OSCancelAlarm(&timer);
    if(playing||movie){
        next=OSGetTime();
        OSSetAlarm(&timer,1,tick);
    }
}
void AIInit(u8 *stack){
    (void)stack;
    int old=OSDisableInterrupts();
    if(!initialized){OSCreateAlarm(&timer);ddDacOpen();initialized=1;}
    OSRestoreInterrupts(old);
}
void ddMovieClock(s16 *(*provider)(s32)){
    if(provider)AIInit(NULL);
    int old=OSDisableInterrupts();
    movie=provider;
    if(initialized&&!playing)schedule();
    OSRestoreInterrupts(old);
}
void AIInitDMA(u32 ptr,u32 size){
    if(!ptr||!size||size>3200||size%4)return;
    int old=OSDisableInterrupts();
    pcm=(s16*)ptr;bytes=size;
    OSRestoreInterrupts(old);
}
AIDCallback AIRegisterDMACallback(AIDCallback cb){
    int old=OSDisableInterrupts();
    AIDCallback previous=callback;
    callback=cb;
    OSRestoreInterrupts(old);
    return previous;
}
void AISetDSPSampleRate(u32 rate){__atomic_store_n(&hz,rate?48000:32000,__ATOMIC_RELAXED);}
u32 AIGetDSPSampleRate(void){return __atomic_load_n(&hz,__ATOMIC_RELAXED)==48000;}
void AIStartDMA(void){
    AIInit(NULL);
    int old=OSDisableInterrupts();
    if(bytes&&!playing){playing=1;schedule();}
    OSRestoreInterrupts(old);
}
void AIStopDMA(void){
    int old=OSDisableInterrupts();
    if(playing){playing=0;schedule();}
    OSRestoreInterrupts(old);
}
