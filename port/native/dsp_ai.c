// DD_J286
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
static int playing,initialized,homeHeld;
static OSTime homeDelay=1;

// Maintain the producer clock even if the device has no DSP firmware.
// Movie-only playback uses the same cadence as a 7-subframe JAS frame.
static void tick(OSAlarm *alarm,OSContext *ctx){
    extern unsigned ai286,beat286;
    __atomic_add_fetch(&beat286,1,__ATOMIC_RELAXED);
    __atomic_store_n(&ai286,1,__ATOMIC_RELAXED);
    (void)ctx;
    unsigned frames=playing?bytes/4:560,rate=playing?hz:32000;
    if(!frames||(!playing&&!movie))return;
    if(playing){
        ddDacPush(pcm,frames,rate);
        __atomic_store_n(&ai286,2,__ATOMIC_RELAXED);if(callback)callback();
    }else{
        s16 *data=movie(frames);
        __atomic_store_n(&ai286,3,__ATOMIC_RELAXED);if(data)ddDacPush(data,frames,rate);
    }
    if(!playing&&!movie)return;
    OSTime interval=(40500000LL*frames+rate/2)/rate;
    next+=interval;
    OSTime now=OSGetTime();
    if(next<=now)next=now+interval;
    __atomic_store_n(&ai286,4,__ATOMIC_RELAXED);OSSetAlarm(alarm,next-now,tick);__atomic_store_n(&ai286,0,__ATOMIC_RELAXED);
}
static void schedule(void){
    OSCancelAlarm(&timer);
    if(homeHeld){homeDelay=1;return;}
    if(playing||movie){
        next=OSGetTime();
        OSSetAlarm(&timer,1,tick);
    }
}
// service() holds this same Dolphin interrupt gate across the entire callback.
 // Do not destroy an NDSP queue or stop/reinitialize DMA/THP on an APT transition.
void ddAiHomeGate(int hold){
    int old=OSDisableInterrupts();
    if(!!hold!=homeHeld){
        homeHeld=!!hold;
        if(hold){
            homeDelay=1;
            if(initialized && timer.handler){
                OSTime remaining=timer.fire-OSGetTime();
                if(remaining>0)homeDelay=remaining;
                OSCancelAlarm(&timer);
            }
        }else if(initialized && (playing||movie)){
            next=OSGetTime()+homeDelay;OSSetAlarm(&timer,homeDelay,tick);
        }
    }
    OSRestoreInterrupts(old);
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
