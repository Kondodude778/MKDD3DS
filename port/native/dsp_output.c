extern void ddShellCount122(unsigned,unsigned,unsigned);
extern volatile int ddAudioTraceEnabled;extern void ddStateEvent(const char*,unsigned,unsigned,unsigned);extern void ddStateQueue(unsigned,const short*,unsigned,unsigned);
// NDSP consumes a private linear copy, so the JAS and movie producers can
// immediately recycle their buffers. Calls are serialized by the AI gate.
#include <3ds.h>
// J232. Direct fallback cues do not pass through JAISe.
extern float ddEffectGain232(unsigned);
// Keep a fixed effects bus. Volume on the Options screen is BGM only.
// JAI sequences and streamed music each receive the setting exactly once.
static float ddDirectLevel=1.f,ddSourceMix[24][12];
static unsigned ddFinalMask,ddHwMode=1;
static int ddNdsAudioLive;
static void ddWriteFinal(unsigned ch) {
    // CH0 already has the JAS master. CH1 is the logo, CH2 streams.
    // Bypass channels share headroom with JAS instead of adding at full level.
    float gain=ch?ddDirectLevel:1.f;
    if(ch>=3)gain*=.82f;
    float mix[12];for(unsigned i=0;i<12;i++)mix[i]=ddSourceMix[ch][i]*gain;
    ndspChnSetMix(ch,mix);
}
static void ddFinalMix(unsigned ch,const float *source){
    if(ch>=24||!source)return;
    for(unsigned i=0;i<12;i++)ddSourceMix[ch][i]=source[i];
    ddFinalMask|=1u<<ch;ddWriteFinal(ch);
}
static void ddFinalMaster(float relative){
    ddDirectLevel=relative;
    if(ddNdsAudioLive)for(unsigned ch=1;ch<24;ch++)if(ddFinalMask&(1u<<ch))ddWriteFinal(ch);
}
void ddSetHardwareMixMode(unsigned mode){
    if(mode>2)return;
    ddHwMode=mode;if(ddNdsAudioLive)ndspSetOutputMode((ndspOutputMode)mode);
}

#include <string.h>
#include <stdlib.h>
static unsigned dacBusy190;
enum { CH=0, FRAMES=800, SLOTS=6 };
static ndspWaveBuf queue[SLOTS];
static int16_t *pool;
static unsigned current,rate;
static int attempted;
static void closeAudio(void){
    if(!pool)return;
    ndspChnWaveBufClear(CH);
    ndspExit();
    linearFree(pool);
    pool=NULL;
}
void ddDacOpen(void){
    if(attempted)return;
    attempted=1;
    Result initResult=ndspInit();if(ddAudioTraceEnabled)ddStateEvent("ndsp-init",0,(unsigned)initResult,0);if(R_FAILED(initResult))return;
    pool=linearAlloc(SLOTS*FRAMES*4);
    if(!pool){ndspExit();return;}
    ddNdsAudioLive=1;ndspSetOutputMode((ndspOutputMode)ddHwMode);
    ndspChnReset(CH);
    ndspChnSetInterp(CH,NDSP_INTERP_LINEAR);
    ndspChnSetFormat(CH,NDSP_FORMAT_STEREO_PCM16);
    float mix[12]={1,1};
    ddFinalMix(CH,mix);
    atexit(closeAudio);
}
void ddDacPush(const int16_t *data,unsigned frames,unsigned hz){
    if(!pool||!data||!frames||frames>FRAMES)return;
    if(hz!=rate){
        ndspChnWaveBufClear(CH);
        ndspChnSetRate(CH,(float)hz);
        memset(queue,0,sizeof(queue));
        current=0;rate=hz;
    }
    ndspWaveBuf *w=queue+current;
    if(w->status!=NDSP_WBUF_FREE&&w->status!=NDSP_WBUF_DONE){__atomic_fetch_add(&dacBusy190,1,__ATOMIC_RELAXED);return;}
    int16_t *dst=pool+current*FRAMES*2;
    // PAL JAS interleaves right then left. NDSP is left then right.
    for(unsigned i=0;i<frames;i++){
        dst[2*i]=data[2*i+1];
        dst[2*i+1]=data[2*i];
    }
    DSP_FlushDataCache(dst,frames*4);
    memset(w,0,sizeof *w);
    w->data_pcm16=dst;
    w->nsamples=frames;
    ndspChnWaveBufAdd(CH,w);
    current=(current+1)%SLOTS;
}

// A one-shot has its own NDSP channel, independent of the THP DMA clock.
static ndspWaveBuf voice;
static void stopLogo(void){
    if(!voice.data_pcm16)return;
    ndspChnWaveBufClear(1);
    linearFree((void*)voice.data_pcm16);
    memset(&voice,0,sizeof voice);
}
void ddPlayLogo(const int16_t *pcm,unsigned count,unsigned hz){
    ddDacOpen();
    if(!pool||!pcm||!count||!hz)return;
    if(!voice.data_pcm16)atexit(stopLogo);
    stopLogo();
    void *copy=linearAlloc(count*2);
    if(!copy)return;
    memcpy(copy,pcm,count*2);
    DSP_FlushDataCache(copy,count*2);
    ndspChnReset(1);
    ndspChnSetRate(1,(float)hz);
    ndspChnSetFormat(1,NDSP_FORMAT_MONO_PCM16);
    float mix[12]={1,1};
    ddFinalMix(1,mix);
    voice.data_pcm16=copy;voice.nsamples=count;
    ndspChnWaveBufAdd(1,&voice);
}

// Native PAL course, battle and results streams. Keep preparation separate
// so the outgoing track can play until the game issues its start event.
#include "pal_ast.h"
enum { MUSIC=2, MUSIC_SLOTS=3 };
static PalAst songs[2],*playing=songs,*pending=songs+1;
static unsigned track,ready,nextMusic;
static int16_t *musicData;
static ndspWaveBuf musicQueue[MUSIC_SLOTS];
// Only valid for the pending file and only while the channel is idle.
// Partially prepared streams are allowed. Playback consumes the prefix once.
static unsigned ddReadyBlocks,ddReadyFrames[MUSIC_SLOTS],ddReadyEnd;
// Retail JAISoundFader / JAISoundParamsTransition::TTransition. One
// unpaused game-audio framework invocation, not one submitted video frame.
typedef struct {float value,delta,target; unsigned left;} DdTransition;
static DdTransition streamFade={1,0,1,0},slipPan={.5f,0,.5f,0};
static float streamProperty,gameBgmGain=1.f,optionGain=.90f;
static unsigned streamAge;static unsigned audioClock;static int streamReleaseNext;
static void moveValue(DdTransition *s,float x,unsigned n){
    if(!n){s->value=x;s->delta=0;s->target=x;s->left=0;return;}
    s->left=n;s->delta=(x-s->value)/(float)n;s->target=x;
}
static void advanceValue(DdTransition *s){
    if(s->left>1){--s->left;s->value+=s->delta;}
    else if(s->left){s->left=0;s->value=s->target;}
}
static DdTransition ddThunderRamp={1,0,1,0};
static void musicMix(void){
    if(!track)return;
    float x=streamProperty*gameBgmGain*streamFade.value*ddThunderRamp.value;
    float mix[12]={x,x};ddFinalMix(MUSIC,mix);
}
static DdTransition ddStreamProgramGain={1,0,1,0};
void ddSetStreamProgramGain(float x,unsigned ticks){moveValue(&ddStreamProgramGain,x,ticks);gameBgmGain=ddStreamProgramGain.value;musicMix();}
void ddThunderStream(float x,unsigned n){moveValue(&ddThunderRamp,x,n);musicMix();}
void ddBgmGain(float x){gameBgmGain=x;musicMix();}
void ddOptionVolume(int v){
    if(v < -10)v=-10;else if(v>10)v=10;
    // -10 mutes the music; 0 leaves headroom for race and title cues.
    optionGain=v<=0?.09f*(float)(10+v):.90f+.03f*(float)v;
}
float ddOptionGain(void){return optionGain;}
unsigned ddAudioClock(void){return audioClock;}
static void musicClear(void){
    if(musicData)ndspChnWaveBufClear(MUSIC);
    memset(musicQueue,0,sizeof musicQueue);
    streamReleaseNext=streamAge=0;nextMusic=track=0;moveValue(&streamFade,1.f,0);
    astClose(playing);
}
// A stop is addressed to the current stream. A full scene teardown also
// closes the pending AST; do not discard a prepared successor on a fade.
void ddMusicFadeOut(unsigned ticks){
    if(!track)return;
    if(!ticks){musicClear();return;}
    streamReleaseNext=0;
    moveValue(&streamFade,0.f,ticks);
}
static void tickSlipPan(void);
static void tickSpeechPitch(void);
// 1 is the opening logo's one-shot channel. BMS never clears that sound:
// wait for it to finish. 1 is otherwise independent of the DMA chain (0),
// AST stream (2), race voices and effects. Buffered ~35ms at 32kHz.
extern int ddOriginalScoreActive(void);
extern void ddScoreFramework(void);
extern unsigned ddRenderScoreBlock(int16_t*,unsigned);
// Three original 80-frame subframes per descriptor, in submission order.
// Count actual DSP periods only. Target 60/75 ms; grow further
// after repeated gaps or a low-water event, up to 120 ms.
enum {DD_SCORE_BLOCK=240,DD_SCORE_SLOTS=16};
static ndspWaveBuf ddScoreQ[DD_SCORE_SLOTS];
static unsigned ddClockLast,ddClockSamples,ddClockCursor,ddClockRing[32];
static unsigned ddScoreNext;static int ddScoreCh,ddScorePaused;
// Queue observations are made after the menu worker joins. The AI callback
// owns only dacBusy, read with an atomic snapshot. No I/O inside a pump.
static unsigned stats190[10],dacBase190,submitted190;
static unsigned reserve190,hold190,started190;
void ddAudioReset190(void){
    memset(stats190,0,sizeof stats190);
    dacBase190=__atomic_load_n(&dacBusy190,__ATOMIC_RELAXED);
}
void ddAudioStats190(unsigned *dst){
    memcpy(dst,stats190,sizeof stats190);
    dst[10]=__atomic_load_n(&dacBusy190,__ATOMIC_RELAXED)-dacBase190;
}
// At SE retirement the final release subframes can still be in the mixer.
// Wait for the descriptor containing that tail, never for unrelated BGM.
unsigned ddTailStamp190(void){return submitted190;}
int ddTailPending190(unsigned stamp,int running){
    if(!ddScoreCh||ddScorePaused||!submitted190)return 0;
    unsigned newer=submitted190-stamp;
    if(newer<4 && running)return 1;
    unsigned ago=newer<4?0:newer-4;
    if(ago>=DD_SCORE_SLOTS)return 0;
    unsigned i=(ddScoreNext+DD_SCORE_SLOTS-1-ago)%DD_SCORE_SLOTS;
    unsigned s=ddScoreQ[i].status;
    return s!=NDSP_WBUF_FREE&&s!=NDSP_WBUF_DONE;
}
extern int ddLive61(void);
__attribute__((noinline,noipa)) unsigned ddClock192(void){
    return (unsigned)(svcGetSystemTick()/(SYSCLOCK_ARM11/1000u));
}
static __attribute__((noinline,noipa)) unsigned ddQueueTarget(unsigned now,unsigned used){
    unsigned d=now-ddClockLast;
    if(d){
        ddClockLast=now;
        if(d>48){ddClockCursor=ddClockSamples=0;}
        else{
            ddClockRing[ddClockCursor++&31u]=d;
            if(ddClockSamples<32)++ddClockSamples;
        }
    }
    unsigned peak=0,second=0;
    for(unsigned i=0;i<ddClockSamples;i++){
        unsigned v=ddClockRing[i];
        if(v>=peak){second=peak;peak=v;}else if(v>second)second=v;
    }
    // The first long draw matters. A load gap >240ms is already
    // excluded above. Keep room for one DSP block being consumed.
    (void)second;
    // Reserve one descriptor for playback and one for mix/submit jitter.
    unsigned wanted=2+(peak*160+DD_SCORE_BLOCK-1)/DD_SCORE_BLOCK;

    if(d&&started190){
        ++stats190[0];
        stats190[1]+=used==0;stats190[2]+=used==1;
        stats190[3]+=used==DD_SCORE_SLOTS;
        if(d>stats190[4])stats190[4]=d;
        if(d>48){reserve190=hold190=0;}
        else if(used<=3 && d>=3){
            // A near-empty ring justifies reacting to one long gap. Build
            // reserve gradually; do not synchronously render 120 ms at once.
            unsigned limit=5+(d*160+DD_SCORE_BLOCK-1)/DD_SCORE_BLOCK;
            if(used<=1 && limit<13)limit=13;
            if(limit>DD_SCORE_SLOTS)limit=DD_SCORE_SLOTS;
            if(limit>reserve190)reserve190=limit;
            hold190=64;
        }else if(hold190)--hold190;
        else if(reserve190){--reserve190;hold190=7;}
    }
    if(wanted<reserve190)wanted=reserve190;
    // 75ms for race bursts (observed 60ms), 60ms outside races.
    unsigned floor192=ddLive61()?10u:8u;
    wanted=wanted<floor192?floor192:wanted>DD_SCORE_SLOTS?DD_SCORE_SLOTS:wanted;
    if(wanted>stats190[5])stats190[5]=wanted;
    if(used>stats190[6])stats190[6]=used;
    return wanted;

}
static unsigned ddScoreUsed(void){
    unsigned used=0;
    for(unsigned j=0;j<DD_SCORE_SLOTS;j++){
        unsigned st=ddScoreQ[j].status;
        used+=st!=NDSP_WBUF_FREE&&st!=NDSP_WBUF_DONE;
    }
    return used;
}

#define ddScoreReport40(...) ((void)0)
static int16_t*ddScoreMem;

static void ddScoreClose(void){
    if(ddScoreCh)ndspChnWaveBufClear(1);ddScoreCh=0;
    if(ddScoreMem){linearFree(ddScoreMem);ddScoreMem=NULL;}
}
extern int ddDspWorkAvailable(void);
extern int ddDspWorkBegin(void(*)(unsigned,unsigned),unsigned,unsigned);
extern void ddDspWorkWait(void);
extern void ddDspExternalScoreWorker(int);
static int ddMenuAudioEnabled=1,ddMenuDefer,ddMenuRunning;
static unsigned ddMenuPending,ddMenuDrawCursor,ddMenuDrawN,ddMenuDrawArmed;
static u64 ddMenuDrawStart,ddMenuDrawTicks[4];
void ddMenuAudioExperimentEnable(int on){ddMenuAudioEnabled=!!on;}
void ddMenuAudioSetDefer(int on){
    unsigned costly=0;
    for(unsigned i=0;i<ddMenuDrawN;i++)costly+=ddMenuDrawTicks[i]>=SYSCLOCK_ARM11/125; // 8 ms
    ddMenuDefer=ddMenuAudioEnabled&&on&&costly>=2&&ddDspWorkAvailable();
}
unsigned dry132[2];
static unsigned masks132[DD_SCORE_SLOTS];
void ddResetShellBuf132(void){memset(masks132,0,sizeof masks132);}
static void ddCountMask132(unsigned mask,unsigned field){
    for(unsigned j=0;mask;j++,mask>>=1)if(mask&1)ddShellCount122(0x40001+j,field,1);
}
static void ddScoreFill(unsigned count){
    while(count--){
        ndspWaveBuf*w=ddScoreQ+ddScoreNext;if(w->status!=NDSP_WBUF_FREE&&w->status!=NDSP_WBUF_DONE){++stats190[7];return;}
        if(w->status==NDSP_WBUF_DONE)ddCountMask132(masks132[ddScoreNext],20);
        masks132[ddScoreNext]=0;
        dry132[0]=dry132[1]=0;
        int16_t*pcm=ddScoreMem+2*DD_SCORE_BLOCK*ddScoreNext;unsigned n=ddRenderScoreBlock(pcm,DD_SCORE_BLOCK);if(!n){++stats190[8];return;}
        DSP_FlushDataCache(pcm,4*n);memset(w,0,sizeof *w);w->data_pcm16=pcm;w->nsamples=n;ndspChnWaveBufAdd(1,w);
        started190=1;++submitted190;
        masks132[ddScoreNext]=dry132[0]|dry132[1];
        ddCountMask132(masks132[ddScoreNext],19);
        if(ddAudioTraceEnabled)ddStateQueue(1,pcm,n,w->status);ddScoreNext=(ddScoreNext+1)%DD_SCORE_SLOTS;
    }
}
static void ddMenuAudioJob(unsigned first,unsigned end){
    ddDspExternalScoreWorker(1);ddScoreFill(end-first);ddDspExternalScoreWorker(0);
}
void ddMenuAudioBeginDraw(void){
    if(ddMenuPending&&!ddMenuRunning){
        if(ddDspWorkAvailable()&&ddDspWorkBegin(ddMenuAudioJob,0,ddMenuPending))ddMenuRunning=1;
        else {ddScoreFill(ddMenuPending);ddMenuPending=0;}
    }
    if(ddMenuAudioEnabled){ddMenuDrawStart=svcGetSystemTick();ddMenuDrawArmed=1;}
}
void ddMenuAudioFinish(void){
    // Record draw cost before waiting. The join itself must not make an
    // otherwise lightweight page appear suitable for further offload.
    if(ddMenuDrawArmed){
        u64 t=svcGetSystemTick()-ddMenuDrawStart;ddMenuDrawArmed=0;
        if(t&&t<=SYSCLOCK_ARM11*2ULL){
            if(t>SYSCLOCK_ARM11/10)t=SYSCLOCK_ARM11/10;
            ddMenuDrawTicks[ddMenuDrawCursor++&3]=t;if(ddMenuDrawN<4)++ddMenuDrawN;
        }
    }
    if(ddMenuRunning){ddDspWorkWait();ddMenuRunning=0;ddMenuPending=0;}
    if(ddMenuPending){ddScoreFill(ddMenuPending);ddMenuPending=0;}
}
static void ddScoreTick(int paused){
    // No score-framework mutation while a previous menu draw owns the worker.
    ddMenuAudioFinish();
    if(!paused)ddScoreFramework();int active=ddOriginalScoreActive();
    if(!active&&!ddScoreCh)return;
    if(voice.data_pcm16 && voice.status!=NDSP_WBUF_DONE && voice.status!=NDSP_WBUF_FREE)return;
    if(!ddScoreCh){
        ddDacOpen();if(!pool)return;
        if(!ddScoreMem){ddScoreMem=linearAlloc(DD_SCORE_SLOTS*DD_SCORE_BLOCK*2*sizeof(int16_t));if(!ddScoreMem)return;atexit(ddScoreClose);}
        ndspChnReset(1);ndspChnSetRate(1,32000.f);ndspChnSetFormat(1,NDSP_FORMAT_STEREO_PCM16);
        // Master already applied by JAS DSP. Do not multiply twice.
        float mix[12]={1,1};ndspChnSetMix(1,mix);if(ddAudioTraceEnabled)ddStateEvent("sequence-output",1,(unsigned)(mix[0]*1000.f),(unsigned)(mix[1]*1000.f));ddFinalMask&=~(1u<<1);
        memset(ddScoreQ,0,sizeof ddScoreQ);ddScoreNext=0;ddScorePaused=0;ddScoreCh=1;started190=reserve190=hold190=0;ddClockSamples=ddClockCursor=0;ddClockLast=ndspGetFrameCount();
    }
    if(ddScorePaused!=!!paused){ndspChnSetPaused(1,!!paused);ddScorePaused=!!paused;}
    if(paused)return;
    unsigned used=ddScoreUsed();
    if(!active){if(!used)ddScoreCh=0;return;}
    unsigned now=ndspGetFrameCount(),want=ddQueueTarget(now,used);
    unsigned needed=want>used?want-used:0;
    // Bound each synchronous work burst. Never spin on a draining ring.
    if(needed>8)needed=8;
    ddScoreReport40(opened?2:ddMenuDefer?3:0,now,used,want,needed);
    if(ddMenuDefer&&needed&&used>1)ddMenuPending=needed;
    else ddScoreFill(needed);
}

// Called only on the main thread after the draw worker joins. The logic
// path still owns framework, effects, pause, transitions and actor ticks.
static void ddScoreService40(unsigned mid){
    if(!ddScoreCh||ddScorePaused||ddMenuPending||ddMenuRunning||!ddOriginalScoreActive())return;
    if(voice.data_pcm16&&voice.status!=NDSP_WBUF_DONE&&voice.status!=NDSP_WBUF_FREE)return;
    unsigned now=ndspGetFrameCount();
    if(now==ddClockLast || (mid && (unsigned)(now-ddClockLast)<4))return;
    unsigned used=ddScoreUsed(),want=ddQueueTarget(now,used);
    // Maintain a small bridge through physics without performing another
    // long-running mix at the end of an already slow draw.
    unsigned needed=want>used?want-used:0;
    if(used<=3){if(needed>8)needed=8;}else if(needed>5)needed=5;
    ddScoreReport40(1,now,used,want,needed);
    if(needed)ddScoreFill(needed);
}
void ddScoreAfterDraw40(void){ddScoreService40(0);}
void ddScoreAfterStage40(void){ddScoreService40(1);}

void ddAudioLogicTick(int paused){
    ++audioClock;ddScoreTick(0);
    if(track && !streamAge)streamAge=1;
    if(streamReleaseNext&&track){musicClear();}
    extern void ddAwardTimer(int);ddAwardTimer(paused);
    if(ddThunderRamp.left){advanceValue(&ddThunderRamp);musicMix();}
    if(ddStreamProgramGain.left){advanceValue(&ddStreamProgramGain);gameBgmGain=ddStreamProgramGain.value;musicMix();}
    if(streamFade.left&&track){
        advanceValue(&streamFade);musicMix();
        if(!streamFade.left&&streamFade.value<.01f)streamReleaseNext=1;
    }
    if(!paused){tickSlipPan();tickSpeechPitch();}
}
void ddMusicStop(void){
    musicClear();
    astClose(pending);ready=ddReadyBlocks=ddReadyEnd=0;
}
static void musicExit(void){
    ddMusicStop();
    if(musicData)linearFree(musicData);
    musicData=NULL;
}
unsigned ddMusicID(void){return track;}
unsigned ddPreparedStreamID(void){return ready;}
unsigned ddReportedStreamID(void){return track&&streamAge?track:~0u;}
void ddMusicPrepare(unsigned id){
    if(ready!=id){
        ddReadyBlocks=ddReadyEnd=0;
        ready=astOpen(pending,id)?id:0;
    }
}
static int ddStreamBuffers(void){
    if(musicData)return 1;
    musicData=linearAlloc(4*AST_FRAMES*MUSIC_SLOTS);
    if(!musicData)return 0;
    atexit(musicExit);
    return 1;
}
// PAL stream IDs 0..15 race and 16..31 final lap. Apply exactly
// once after decode, before flush, including prefetched and loop blocks.
// One gain per stereo pair keeps the original pan. The limiter has
// unity slope at the knee, with no look-ahead, delay or extra buffers.
__attribute__((noinline)) static void ddRaceLevel178(unsigned id,int16_t *pcm,unsigned frames){
    if(id-0x02000000u>=32u)return;
    for(unsigned i=0;i<frames;i++,pcm+=2){
        int l=pcm[0],r=pcm[1],a=l<0?-l:l,b=r<0?-r:r;
        int p=a>b?a:b;
        if(p<=12288){
            pcm[0]=(l*5)/4;pcm[1]=(r*5)/4;
        }else{
            float peak=p*1.25f,extra=peak-15360.f;
            float limited=25600.f-104857600.f/(10240.f+extra);
            float factor=limited/(float)p;
            pcm[0]=(int16_t)(a==p?(l<0?-limited:limited):l*factor);
            pcm[1]=(int16_t)(b==p?(r<0?-limited:limited):r*factor);
        }
    }
}
static void ddReadAhead(void){
    if(!ready||ddReadyEnd||ddReadyBlocks>=MUSIC_SLOTS||!pool)return;
    if(!ddStreamBuffers())return;
    const unsigned slot=ddReadyBlocks;
    int16_t *pcm=musicData+2*AST_FRAMES*slot;
    const unsigned n=astRead(pending,pcm);
    if(!n){ddReadyEnd=1;return;}
    ddRaceLevel178(ready,pcm,n);
    DSP_FlushDataCache(pcm,n*4);
    ddReadyFrames[slot]=n;
    ++ddReadyBlocks;
}
// DD_BATTLE314. Build the playable prefix while the loading screen is
// still up, even if the full AST was too large for the ordinary heap.
// Use only idle PCM slots. The countdown keeps ownership of audible start.
void ddPrimeBattle314(unsigned id){
    if(!id||track||(ready&&ready!=id))return;
    ddMusicPrepare(id);
    for(unsigned i=0;i<MUSIC_SLOTS && ready==id;i++){
        const unsigned before=ddReadyBlocks;
        ddReadAhead();
        if(before==ddReadyBlocks)break;
    }
}
void ddMusicPump(void){
    if(!track){ddReadAhead();return;}
    for(unsigned i=0;i<MUSIC_SLOTS;i++){
        ndspWaveBuf *w=musicQueue+nextMusic;
        if(!i&&w->status==NDSP_WBUF_DONE&&musicQueue[(nextMusic+MUSIC_SLOTS-1)%MUSIC_SLOTS].status==NDSP_WBUF_DONE)++stats190[9];
        if(w->status!=NDSP_WBUF_FREE&&w->status!=NDSP_WBUF_DONE)return;
        int16_t *pcm=musicData+2*AST_FRAMES*nextMusic;
        const int buffered=nextMusic<ddReadyBlocks;
        unsigned frames=buffered?ddReadyFrames[nextMusic]:ddReadyEnd?0:astRead(playing,pcm);
        if(!frames){
            for(unsigned j=0;j<MUSIC_SLOTS;j++){
                unsigned status=musicQueue[j].status;
                if(status!=NDSP_WBUF_FREE&&status!=NDSP_WBUF_DONE)return;
            }
            musicClear();return;
        }
        if(!buffered){ddRaceLevel178(track,pcm,frames);DSP_FlushDataCache(pcm,frames*4);}
        memset(w,0,sizeof *w);
        w->data_pcm16=pcm;w->nsamples=frames;
        ndspChnWaveBufAdd(MUSIC,w);
        nextMusic=(nextMusic+1)%MUSIC_SLOTS;
    }
}
static ndspWaveBuf kartVoice[6][2];
static void pauseRaceWaves(int);
void ddMusicPause(int paused){
    pauseRaceWaves(paused);
    for(unsigned i=0;i<6;i++)if(kartVoice[i][0].data_pcm16&&ndspChnIsPaused(7+i)!=!!paused)
        ndspChnSetPaused(7+i,!!paused);
    if(track&&ndspChnIsPaused(MUSIC))ndspChnSetPaused(MUSIC,false); // the retail pause ducks this stream instead
}
void ddMusicStart(unsigned id,float gain){
    ddMusicPrepare(id);
    musicClear();
    if(!ready)return;
    ddDacOpen();
    if(!pool){ddMusicStop();return;}
    if(!ddStreamBuffers()){ddMusicStop();return;}
    PalAst *tmp=playing;playing=pending;pending=tmp;
    track=ready;ready=0;
    ndspChnReset(MUSIC);
    ndspChnSetRate(MUSIC,(float)playing->rate);
    ndspChnSetFormat(MUSIC,NDSP_FORMAT_STEREO_PCM16);
    moveValue(&ddThunderRamp,1.f,0);streamProperty=gain;musicMix();
    // musicClear set nextMusic to zero and released the old queue.
    // Consume the prepared slots before reading the remainder in order.
    ddMusicPump();
    ddReadyBlocks=ddReadyEnd=0;
}

// System effects own channels 3-6. Never clear a stream or an active
// movie buffer to play a menu sound. NDSP reads the private linear copy.
static ndspWaveBuf cueBuffers[4];
static unsigned cueIndex,registeredCues,cueCapacity[4];
static void releaseCues(void){
    for(unsigned i=0;i<4;i++)if(cueBuffers[i].data_pcm16){
        ndspChnWaveBufClear(3+i);
        linearFree((void*)cueBuffers[i].data_pcm16);
        memset(&cueBuffers[i],0,sizeof cueBuffers[i]);
    }
}
static unsigned objectSlots,movingSlots,eventSlots;
static unsigned systemCueIDs[4],systemRaceIDs[11];
static ndspWaveBuf movingTail[2];
static int waveIdle(const ndspWaveBuf *wave){
    unsigned status=wave->status;
    return status==NDSP_WBUF_FREE||status==NDSP_WBUF_DONE;
}

// Prefer finished channels. Only steal in rotation order when all eligible
// voices are busy. Event channels must stay clear of moving loop tails.
static unsigned pickCue(unsigned limit){
    unsigned first=limit,ordinary=limit;
    for(unsigned n=0;n<limit;n++){
        unsigned i=(cueIndex+n)%limit;
        if(movingSlots&(1u<<i))continue;
        if(first==limit)first=i;
        if(waveIdle(&cueBuffers[i]))return i;
        if(ordinary==limit&&!(eventSlots&(1u<<i)))ordinary=i;
    }
    // Keep long event audio alive when a shorter cue can be replaced.
    return ordinary<limit?ordinary:first;
}

static void playCue(const int16_t *pcm,unsigned count,unsigned hz,unsigned gain,unsigned pan,int object,unsigned systemID){
    if(!pcm||!count||count>204000||!hz)return;
    ddDacOpen();
    if(!pool)return;
    if(!registeredCues){atexit(releaseCues);registeredCues=1;}
    unsigned idx=pickCue(object==2?2:4);
    cueIndex=idx+1;
    unsigned ch=3+idx;
    ndspWaveBuf *wave=&cueBuffers[idx];
    void *copy=(void*)wave->data_pcm16;
    if(!copy||cueCapacity[idx]<count){
        unsigned capacity=count>56000?count:56000;
        void *replacement=linearAlloc(capacity*2);
        if(!replacement)return;
        ndspChnWaveBufClear(ch);
        if(copy)linearFree(copy);
        cueCapacity[idx]=capacity;
        copy=replacement;
    }else ndspChnWaveBufClear(ch);
    systemCueIDs[idx]=systemID;
    if(object==2)eventSlots|=1u<<idx;
    else eventSlots&=~(1u<<idx);
    memcpy(copy,pcm,count*2);
    DSP_FlushDataCache(copy,count*2);
    memset(wave,0,sizeof *wave);
    wave->data_pcm16=copy;wave->nsamples=count;
    ndspChnReset(ch);
    ndspChnSetRate(ch,(float)hz);
    ndspChnSetFormat(ch,NDSP_FORMAT_MONO_PCM16);
    if(object)objectSlots|=1u<<idx;
    else objectSlots&=~(1u<<idx);
    float v=gain/8192.f;
    float mix[12]={v,v};
    if(pan<128)mix[1]*=pan/128.f;
    else mix[0]*=(256-pan)/128.f;
    ddFinalMix(ch,mix);
    ndspChnWaveBufAdd(ch,wave);
}

void ddPlayCue(const int16_t *pcm,unsigned count,unsigned hz){
    playCue(pcm,count,hz,4096,128,0,0);
}
void ddPlaySystemPCM(unsigned id,const int16_t *pcm,unsigned count,unsigned hz,unsigned gain,int event){
    // A fallback cue bypasses the authored JAI path above.
    if(id==0x2000c)gain=gain*56/100;
    else if(id==0x20003)gain=gain*72/100;
    else if(id==0x20000)gain=gain*76/100;
    playCue(pcm,count,hz,(unsigned)(gain*ddEffectGain232(id)),128,event?2:0,id);
}
void ddEventPCM(unsigned id,const int16_t *pcm,unsigned count,unsigned gain){
    playCue(pcm,count,32000,(unsigned)(gain*ddEffectGain232(id)),128,2,0);
}
void ddObjectPCM(unsigned id,const int16_t *pcm,unsigned count,unsigned gain,unsigned pan){
    playCue(pcm,count,32000,(unsigned)(gain*ddEffectGain232(id)),pan,1,0);
}

// Borrow cue channels 5/6 while moving items are audible. The first
// descriptor owns the whole allocation, including a possible loop tail.
int ddMovingPCM(unsigned slot,unsigned id,const int16_t *pcm,unsigned n,unsigned loop,unsigned gain,unsigned pan){
    if(slot>1||n>56000||loop>n||pan>256)return 0;
    unsigned idx=slot+2,ch=idx+3,mask=1u<<idx;
    ndspWaveBuf *w=&cueBuffers[idx];
    if(!id){
        if(!(movingSlots&mask))return 1;
        ndspChnWaveBufClear(ch);
        movingSlots&=~mask;objectSlots&=~mask;
        return 1;
    }
    if(n){
        if(!pcm||!loop)return 0;
        ddDacOpen();
        if(!pool)return 0;
        if(!registeredCues){atexit(releaseCues);registeredCues=1;}
        ndspChnWaveBufClear(ch);
        int16_t *copy=(int16_t*)w->data_pcm16;
        if(!copy){cueCapacity[idx]=56000;copy=linearAlloc(56000*2);}
        if(!copy)return 0;
        memcpy(copy,pcm,n*2);
        DSP_FlushDataCache(copy,n*2);
        memset(w,0,sizeof *w);
        w->data_pcm16=copy;
        w->nsamples=n==loop?n:n-loop;
        w->looping=n==loop;
        ndspChnReset(ch);
        ndspChnSetRate(ch,32000);
        ndspChnSetFormat(ch,NDSP_FORMAT_MONO_PCM16);
        systemCueIDs[idx]=0;movingSlots|=mask;objectSlots|=mask;
    }
    if(!(movingSlots&mask))return 0;
    float v=gain/8192.f*ddEffectGain232(id);
    // Only the ordinary rolling shells on NDSP 5/6. Keep distance-based
    // arbitration and panning untouched. Limit headroom before the master
    // and leave the generated PCM (including the loop tail) unchanged.
    if(id-0x40001u<3u){
        v*=3.f;
        if(v>.5625f)v=.5625f;
    }
    float mix[12]={v,v};
    if(id-0x40001u<3u){
        // J131 stereo. Match JAS equal-power pan while preserving the
        // J127 centre gain. Linear balance lost 3 dB towards either edge.
        float angle=pan*(1.5707963267948966f/256.f);
        mix[0]=v*1.41421356237f*__builtin_cosf(angle);
        mix[1]=v*1.41421356237f*__builtin_sinf(angle);
        if(!pan)mix[1]=0;
        if(pan==256)mix[0]=0;
    }else if(pan<128)mix[1]*=pan/128.f;
    else mix[0]*=(256-pan)/128.f;
    ddFinalMix(ch,mix);
    if(id>=0x40001u&&id<=0x40003u){
        static unsigned last[2],seen[2];
        if(n){last[slot]=0;seen[slot]=0;}
        ddShellCount122(id,n?5:6,1);
        ddShellCount122(id,9,gain);
        float loud=(mix[0]>mix[1]?mix[0]:mix[1])*ddDirectLevel;
        if(loud>=0 && loud<=32.f)ddShellCount122(id,10,(unsigned)(loud*4096.f+.5f));
        if(!n&&ndspChnIsPlaying(ch)){
            unsigned pos=ndspChnGetSamplePos(ch);
            ddShellCount122(id,7,1);
            if(seen[slot]&&pos!=last[slot])ddShellCount122(id,8,1);
            ddShellCount122(id,11,pos);
            last[slot]=pos;seen[slot]=1;
        }
    }
    if(n){
        ndspChnWaveBufAdd(ch,w);
        if(n>loop){
            ndspWaveBuf *tail=&movingTail[slot];
            memset(tail,0,sizeof *tail);
            tail->data_pcm16=w->data_pcm16+(n-loop);
            tail->nsamples=loop;
            tail->looping=1;
            ndspChnWaveBufAdd(ch,tail);
        }
    }
    return 1;
}

// Two independent roulette voices, two result chimes and one engine boost.
// The loop starts after the attack. Never restart a rolling track every tick.
static void clearKartVoice(unsigned k){
    if(!kartVoice[k][0].data_pcm16)return;
    ndspChnWaveBufClear(7+k);
    linearFree((void *)kartVoice[k][0].data_pcm16);
    memset(kartVoice[k],0,sizeof kartVoice[k]);
}
static void clearKartVoices(void){
    for(unsigned i=0;i<6;i++)clearKartVoice(i);
}
void ddSubmitKartVoice(unsigned k,const int16_t *pcm,unsigned n,unsigned loop){
    if(k>=6||loop>n||n>137000)return;
    clearKartVoice(k);
    if(!n||!pcm)return;
    ddDacOpen();
    if(!pool)return;
    static int registered;
    if(!registered){atexit(clearKartVoices);registered=1;}
    int16_t *data=linearAlloc(n*2);
    if(!data)return;
    memcpy(data,pcm,n*2);
    DSP_FlushDataCache(data,n*2);
    ndspWaveBuf *w=kartVoice[k];
    w->data_pcm16=data;w->nsamples=n-loop;
    ndspChnReset(7+k);
    ndspChnSetRate(7+k,32000);
    ndspChnSetFormat(7+k,NDSP_FORMAT_MONO_PCM16);
    float level=k==4?.625f:.5f*ddEffectGain232(0x1000fu);float mix[12]={level,level};
    ddFinalMix(7+k,mix);
    if(w->nsamples)ndspChnWaveBufAdd(7+k,w);
    if(loop){
        w[1].data_pcm16=data+n-loop;
        w[1].nsamples=loop;w[1].looping=1;
        ndspChnWaveBufAdd(7+k,w+1);
    }
}

// 13 motor, 14 impact, 15/16 occupants, 17 movement. Rate updates
// preserve the running motor loop instead of retriggering its attack.
static ndspWaveBuf raceWave[11][2];
static unsigned speaker[2],nextSpeaker;
static unsigned speechOwner[2],speechID[2],speechBaseRate[2];
static DdTransition speechPitch[2];
static void tickSpeechPitch(void){
    for(unsigned j=0;j<2;j++)if(speechOwner[j]&&speechPitch[j].left){
        ndspWaveBuf *w=raceWave[j+2];
        if(waveIdle(w)&&waveIdle(w+1)){speechOwner[j]=0;continue;}
        advanceValue(speechPitch+j);
        float rate=speechBaseRate[j]*speechPitch[j].value;
        if(rate<1000.f)rate=1000.f;else if(rate>96000.f)rate=96000.f;
        ndspChnSetRate(15+j,rate);
    }
}
void ddRetuneSpeech(unsigned owner,float p){
    if(!(p>0.f))return;
    for(unsigned j=0;j<2;j++)if(speechOwner[j]==owner)
        moveValue(speechPitch+j,p,20);
}
unsigned ddPhysicalSpeech(unsigned owner){
    if(!owner)return 0;
    for(unsigned j=0;j<2;j++)if(speechOwner[j]==owner){
        ndspWaveBuf *w=raceWave[j+2];
        if(w[0].data_pcm16&&(!waveIdle(w)||!waveIdle(w+1)))return speechID[j];
    }
    return 0;
}
extern unsigned ddAwardLive(unsigned);
unsigned ddActiveSpeech(unsigned owner){unsigned a=ddAwardLive(owner);return a?a:ddPhysicalSpeech(owner);}
void ddClaimSpeech(unsigned token,unsigned owner,unsigned id,unsigned rate,float pitch){
    for(unsigned j=0;j<2;j++)if(speaker[j]==token){
        speechOwner[j]=owner;speechID[j]=id;speechBaseRate[j]=rate;moveValue(speechPitch+j,pitch,0);
    }
}
static float slipGain;
static void slipMix(void){
    // Ordinary JAS stereo buses use sine-scaled pan. No new audio is
    // produced: these are NDSP gains only. Caller supplies original [0,1].
    float p=slipPan.value;
    if(p<0)p=0;else if(p>1)p=1;
    float mix[12]={slipGain*__builtin_sinf((1.f-p)*1.5707963267948966f),
                   slipGain*__builtin_sinf(p*1.5707963267948966f)};
    ddFinalMix(18,mix);
}
static int slipHasPan;
void ddSlipPan(float target){
    slipHasPan=1;moveValue(&slipPan,target,3);
}
static void tickSlipPan(void){
    if(slipPan.left){advanceValue(&slipPan);if(raceWave[5][0].data_pcm16)slipMix();}
}
static void clearRaceWave(unsigned i){
    ndspWaveBuf *w=raceWave[i];
    if(!w->data_pcm16)return;
    ndspChnWaveBufClear(13+i);
    linearFree((void*)w->data_pcm16);
    memset(w,0,sizeof raceWave[i]);systemRaceIDs[i]=0;
    if(i==2||i==3){speechOwner[i-2]=0;speechID[i-2]=0;}
}
static void endRaceWaves(void){
    for(unsigned i=0;i<4;i++)if(objectSlots&(1u<<i))ndspChnWaveBufClear(3+i);
    eventSlots=objectSlots=movingSlots=0;
    for(unsigned i=0;i<11;i++)clearRaceWave(i);
    speaker[0]=speaker[1]=nextSpeaker=0;
    speechOwner[0]=speechOwner[1]=0;
    slipHasPan=0;moveValue(&slipPan,.5f,0);
}
static void pauseRaceWaves(int pause){
    for(unsigned i=0;i<4;i++)if(objectSlots&(1u<<i))ndspChnSetPaused(3+i,!!pause);
    for(unsigned i=0;i<11;i++)if(raceWave[i][0].data_pcm16&&ndspChnIsPaused(13+i)!=!!pause)
        ndspChnSetPaused(13+i,!!pause);
}
int ddRaceWave(unsigned flags,unsigned id,const int16_t *pcm,unsigned n,unsigned loop,unsigned hz,unsigned gain){
    if(id==~0u){endRaceWaves();clearKartVoices();return 1;}
    unsigned i=flags&255;
    if(i==0&&!id&&!n&&!hz){clearRaceWave(0);return 1;}
    if(i==23&&!id&&!n){clearRaceWave(5);return 1;}
    if(i>=26&&i<=28&&!id&&!n){clearRaceWave(i-18);return 1;}
    unsigned max=((flags&1024u)&&i>=2&&i<=21&&(id>>16)==3&&((id&65535u)%41)==37)?262144u:170000u;
    if(i>28||loop>n||n>max||hz<1000||hz>96000)return 0;
    if(i>=22)i-=18;
    else if(i>=2){
        unsigned slot=speaker[0]==i?0:speaker[1]==i?1:2;
        if(slot==2){
            // A rate-only update for an evicted speaker owns no channel.
            if(!pcm||!n)return 0;
            slot=nextSpeaker;
            ndspWaveBuf *current=raceWave[slot+2],*other=raceWave[(slot^1)+2];
            if((!waveIdle(current)||!waveIdle(current+1)) &&
               waveIdle(other)&&waveIdle(other+1))slot^=1;
            nextSpeaker=slot^1;
        }
        speaker[slot]=i;
        i=slot+2;
    }
    ndspWaveBuf *w=raceWave[i];
    unsigned ch=13+i;
    unsigned bytes=flags&256?1:2;
    if(pcm&&n){
        ddDacOpen();
        if(!pool)return 0;
        static int registered;
        if(!registered){atexit(endRaceWaves);registered=1;}
        clearRaceWave(i);
        uint8_t *copy=linearAlloc(n*bytes);
        if(!copy)return 0;
        memcpy(copy,pcm,n*bytes);
        DSP_FlushDataCache(copy,n*bytes);
        ndspChnReset(ch);
        ndspChnSetFormat(ch,bytes==1?NDSP_FORMAT_MONO_PCM8:NDSP_FORMAT_MONO_PCM16);
        w[0].data_pcm16=(int16_t*)copy;
        w[0].nsamples=n-loop;
        if(loop){
            w[1].data_pcm16=(int16_t*)(copy+(n-loop)*bytes);
            w[1].nsamples=loop;
            w[1].looping=1;
        }
    }
    if(!w->data_pcm16)return 0;
    if(pcm&&n)systemRaceIDs[i]=(id>>16)==2?id:0;
    ndspChnSetRate(ch,(float)hz);
    float v=gain/8192.f;
    if(v>1.f)v=1.f;
    // i=0 motor, 2/3 voices, 8..10 distant engines. Keep their own envelopes.
    if(i==1 || (i>=4 && i<=7))v*=ddEffectGain232(id);
    float mix[12]={v,v};
    if(i>=8){
        int pan=(int)((flags>>16)&255)-128;
        mix[pan<0?1:0]*=1.f-(pan<0?-pan:pan)/128.f;
    }
    if((flags&512)&&(i==2||i==3)){
        float p=(float)((flags>>16)&255)/255.f;
        mix[0]=v*__builtin_sinf((1.f-p)*1.5707963267948966f);
        mix[1]=v*__builtin_sinf(p*1.5707963267948966f);
    }
    if(i==5)slipGain=v;
    if(i==5&&slipHasPan)slipMix();else ddFinalMix(ch,mix);
    if(pcm&&n){
        if(n>loop)ndspChnWaveBufAdd(ch,w);
        if(loop)ndspChnWaveBufAdd(ch,w+1);
    }
    return 1;
}

// Stop only the effect whose game handle still owns the channel. Other
// simultaneous effects/music/voices are never stopped by an ID-only request.
void ddStopSystemID(unsigned id){
    if(!id)return;
    for(unsigned i=0;i<4;i++)if(systemCueIDs[i]==id){
        if(!(movingSlots&(1u<<i)))ndspChnWaveBufClear(3+i);
        systemCueIDs[i]=0;eventSlots&=~(1u<<i);objectSlots&=~(1u<<i);
    }
    for(unsigned i=0;i<11;i++)if(systemRaceIDs[i]==id)clearRaceWave(i);
    if(id==0x30334)stopLogo();
}
void ddActorMix(unsigned owner,float gain,float pan){
    if(!(gain>=0.f)||!(pan>=0.f&&pan<=1.f))return;
    if(gain>1.f)gain=1.f;
    for(unsigned j=0;j<2;j++)if(speechOwner[j]==owner){
        float mix[12]={gain*__builtin_sinf((1.f-pan)*1.5707963267948966f),gain*__builtin_sinf(pan*1.5707963267948966f)};
        ddFinalMix(15+j,mix);return;
    }
}

void ddEndPhysicalSpeech(unsigned owner){if(owner)for(unsigned i=0;i<2;++i)if(speechOwner[i]==owner)clearRaceWave(i+2);}
unsigned ddAwardDspClock(void){ddDacOpen();return ddNdsAudioLive?ndspGetFrameCount():0;}
