// NDSP consumes a private linear copy, so the JAS and movie producers can
// immediately recycle their buffers. Calls are serialized by the AI gate.
#include <3ds.h>
#include <string.h>
#include <stdlib.h>
enum { CH=0, FRAMES=800, SLOTS=4 };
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
    if(R_FAILED(ndspInit()))return;
    pool=linearAlloc(SLOTS*FRAMES*4);
    if(!pool){ndspExit();return;}
    ndspChnReset(CH);
    ndspChnSetInterp(CH,NDSP_INTERP_LINEAR);
    ndspChnSetFormat(CH,NDSP_FORMAT_STEREO_PCM16);
    float mix[12]={1,1};
    ndspChnSetMix(CH,mix);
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
    if(w->status!=NDSP_WBUF_FREE&&w->status!=NDSP_WBUF_DONE)return;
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
    ndspChnSetMix(1,mix);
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
static void musicClear(void){
    if(musicData)ndspChnWaveBufClear(MUSIC);
    memset(musicQueue,0,sizeof musicQueue);
    nextMusic=track=0;
    astClose(playing);
}
void ddMusicStop(void){
    musicClear();
    astClose(pending);ready=0;
}
static void musicExit(void){
    ddMusicStop();
    if(musicData)linearFree(musicData);
    musicData=NULL;
}
unsigned ddMusicID(void){return track;}
void ddMusicPrepare(unsigned id){
    if(ready!=id)ready=astOpen(pending,id)?id:0;
}
void ddMusicPump(void){
    if(!track)return;
    for(unsigned i=0;i<MUSIC_SLOTS;i++){
        ndspWaveBuf *w=musicQueue+nextMusic;
        if(w->status!=NDSP_WBUF_FREE&&w->status!=NDSP_WBUF_DONE)return;
        int16_t *pcm=musicData+2*AST_FRAMES*nextMusic;
        unsigned frames=astRead(playing,pcm);
        if(!frames){
            for(unsigned j=0;j<MUSIC_SLOTS;j++){
                unsigned status=musicQueue[j].status;
                if(status!=NDSP_WBUF_FREE&&status!=NDSP_WBUF_DONE)return;
            }
            musicClear();return;
        }
        DSP_FlushDataCache(pcm,frames*4);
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
    if(track&&ndspChnIsPaused(MUSIC)!=!!paused)ndspChnSetPaused(MUSIC,!!paused);
}
void ddMusicStart(unsigned id,float gain){
    ddMusicPrepare(id);
    musicClear();
    if(!ready)return;
    ddDacOpen();
    if(!pool){ddMusicStop();return;}
    if(!musicData){
        musicData=linearAlloc(4*AST_FRAMES*MUSIC_SLOTS);
        if(!musicData){ddMusicStop();return;}
        atexit(musicExit);
    }
    PalAst *tmp=playing;playing=pending;pending=tmp;
    track=ready;ready=0;
    ndspChnReset(MUSIC);
    ndspChnSetRate(MUSIC,(float)playing->rate);
    ndspChnSetFormat(MUSIC,NDSP_FORMAT_STEREO_PCM16);
    float mix[12]={gain,gain};
    ndspChnSetMix(MUSIC,mix);
    ddMusicPump();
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
static unsigned objectSlots,movingSlots;
static ndspWaveBuf movingTail[2];
static void playCue(const int16_t *pcm,unsigned count,unsigned hz,unsigned gain,unsigned pan,int object){
    if(!pcm||!count||count>204000||!hz)return;
    ddDacOpen();
    if(!pool)return;
    if(!registeredCues){atexit(releaseCues);registeredCues=1;}
    unsigned idx;
    if(object==2)idx=cueIndex++%2;
    else do {idx=cueIndex++%4;} while(movingSlots&(1u<<idx));
    unsigned ch=3+idx;
    ndspWaveBuf *wave=&cueBuffers[idx];
    ndspChnWaveBufClear(ch);
    void *copy=(void*)wave->data_pcm16;
    if(!copy||cueCapacity[idx]<count){
        if(copy)linearFree(copy);
        wave->data_pcm16=NULL;
        cueCapacity[idx]=count>56000?count:56000;
        copy=linearAlloc(cueCapacity[idx]*2);
        if(!copy)return;
    }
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
    ndspChnSetMix(ch,mix);
    ndspChnWaveBufAdd(ch,wave);
}

void ddPlayCue(const int16_t *pcm,unsigned count,unsigned hz){
    playCue(pcm,count,hz,4096,128,0);
}
void ddEventPCM(unsigned id,const int16_t *pcm,unsigned count,unsigned gain){
    (void)id;
    playCue(pcm,count,32000,gain,128,2);
}
void ddObjectPCM(unsigned id,const int16_t *pcm,unsigned count,unsigned gain,unsigned pan){
    (void)id;
    playCue(pcm,count,32000,gain,pan,1);
}

// Borrow cue channels 5/6 while moving items are audible. The first
// descriptor owns the whole allocation, including a possible loop tail.
int ddMovingPCM(unsigned slot,unsigned id,const int16_t *pcm,unsigned n,unsigned loop,unsigned gain,unsigned pan){
    if(slot>1||n>56000||loop>n||pan>256)return 0;
    unsigned idx=slot+2,ch=idx+3,mask=1u<<idx;
    ndspWaveBuf *w=&cueBuffers[idx];
    if(!id){
        if(movingSlots&mask)ndspChnWaveBufClear(ch);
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
        movingSlots|=mask;objectSlots|=mask;
    }
    if(!(movingSlots&mask))return 0;
    float v=gain/8192.f;
    float mix[12]={v,v};
    if(pan<128)mix[1]*=pan/128.f;
    else mix[0]*=(256-pan)/128.f;
    ndspChnSetMix(ch,mix);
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
    float mix[12]={.5f,.5f};
    ndspChnSetMix(7+k,mix);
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
static void clearRaceWave(unsigned i){
    ndspWaveBuf *w=raceWave[i];
    if(!w->data_pcm16)return;
    ndspChnWaveBufClear(13+i);
    linearFree((void*)w->data_pcm16);
    memset(w,0,sizeof raceWave[i]);
}
static void endRaceWaves(void){
    for(unsigned i=0;i<4;i++)if(objectSlots&(1u<<i))ndspChnWaveBufClear(3+i);
    objectSlots=movingSlots=0;
    for(unsigned i=0;i<11;i++)clearRaceWave(i);
    speaker[0]=speaker[1]=nextSpeaker=0;
}
static void pauseRaceWaves(int pause){
    for(unsigned i=0;i<4;i++)if(objectSlots&(1u<<i))ndspChnSetPaused(3+i,!!pause);
    for(unsigned i=0;i<11;i++)if(raceWave[i][0].data_pcm16&&ndspChnIsPaused(13+i)!=!!pause)
        ndspChnSetPaused(13+i,!!pause);
}
int ddRaceWave(unsigned flags,unsigned id,const int16_t *pcm,unsigned n,unsigned loop,unsigned hz,unsigned gain){
    if(id==~0u){endRaceWaves();clearKartVoices();return 1;}
    unsigned i=flags&255;
    if(i==23&&!id&&!n){clearRaceWave(5);return 1;}
    if(i>=26&&i<=28&&!id&&!n){clearRaceWave(i-18);return 1;}
    if(i>28||loop>n||n>170000||hz<1000||hz>96000)return 0;
    if(i>=22)i-=18;
    else if(i>=2){
        unsigned slot=speaker[0]==i?0:speaker[1]==i?1:nextSpeaker++&1;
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
    ndspChnSetRate(ch,(float)hz);
    float v=gain/8192.f;
    if(v>1.f)v=1.f;
    float mix[12]={v,v};
    if(i>=8){
        int pan=(int)((flags>>16)&255)-128;
        mix[pan<0?1:0]*=1.f-(pan<0?-pan:pan)/128.f;
    }
    ndspChnSetMix(ch,mix);
    if(pcm&&n){
        if(n>loop)ndspChnWaveBufAdd(ch,w);
        if(loop)ndspChnWaveBufAdd(ch,w+1);
    }
    return 1;
}
