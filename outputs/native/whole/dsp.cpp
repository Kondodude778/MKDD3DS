// Native JAS channel blocks, one 80-sample render per four releases.
// Uses the local JAudio mixer conventions, without guest memory or DSP tasks.
#include "JSystem/JAudio/System/JASDsp.h"
#include "Inagaki/GameAudioMain.h"
#include "Inagaki/GameSoundMgr.h"
namespace GameAudio {
CustomAudience<4> *ShoreSoundMgr::smAudience=nullptr;
template<> f32 CustomAudience<4>::smCameraVolume[4]={1,1,1,1};
int GoalFanfareDelayFrame=90; // PAL 803d7660
}
extern "C" void *ddAramMap(u32,u32);
extern "C" void completeTask(u16) asm("DspFinishWork");
namespace {
using JASDsp::TChannel;
using JASDsp::Fxline;
static_assert(sizeof(TChannel)==0x180&&sizeof(Fxline)==32);
constexpr unsigned N=80;
struct Voice {
    s16 prev,older,block[16],hist[4];
    unsigned at,end,phase;
};
struct Delay { s16 tail[8]; unsigned pos; };
Voice voices[64];
Delay line[4];
TChannel *channels;
Fxline *effects;
s16 filter[640],coef[32];
s32 bus[11][N];
const u16 keys[]={0xd00,0xd60,0xdc0,0xe20,0xe80,0xee0,0xca0,0xf40,0xfa0,0xb00,0x9a0};
unsigned count,remaining,gain=0x4000;
s16 *left,*right;
DSPCallback notify;
u32 mailbox;
void send(u16 id){
    __atomic_store_n(&mailbox,0xf3550000u|id,__ATOMIC_RELEASE);
    if(notify)notify(nullptr);
}
int indexFor(u16 id){
    for(int i=0;i<11;i++)if(id==keys[i])return i;
    return -1;
}
inline s16 sat(s64 x){return x>32767?32767:x< -32768?-32768:x;}
bool refill(TChannel &ch,Voice &v){
    unsigned src=ch._100,skip=0;
    bool compressed=src==5||src==9;
    unsigned size=compressed?src:src/8;
    if(!ch._74){
        if(!ch._102||ch._114<=ch._110)return false;
        unsigned start=ch._110;
        if(compressed){
            v.prev=ch._104;v.older=ch._106;
            skip=start%16;
        }
        ch._70=ch._118+size*(compressed?start/16:start);
        ch._74=ch._114-start+skip;
    }
    if(ch._74<0)return false;
    const u8 *p=(const u8 *)ddAramMap(ch._70,size);
    if(!p)return false;
    v.at=skip;
    if(compressed){
        v.end=ch._74<16?ch._74:16;
        const s16 *pair=coef+2*(*p&15);
        unsigned bits=src==5?2:4;
        int step=(src==5?4:1)<<(*p>>4);
        for(unsigned i=0;i<v.end;i++){
            int r=(p[1+i*bits/8]>>(8-bits-(i*bits%8)))&((1<<bits)-1);
            if(r>=(1<<(bits-1)))r-=1<<bits;
            int pred=(pair[0]*v.prev+pair[1]*v.older)>>11;
            v.older=v.prev;
            v.block[i]=v.prev=sat(pred+step*r);
        }
    }else{
        v.end=1;
        v.block[0]=src==16?(s16)(p[0]*256+p[1]):(s8)*p*256;
    }
    ch._74-=v.end;ch._70+=size;
    return true;
}
void mix(int id,const s16 *samples,int cur,int target){
    if(id<0||(!cur&&!target))return;
    for(int i=0;i<(int)N;i++)
        bus[id][i]+=(samples[i]*(cur+(target-cur)*i/(int)N))>>15;
}
void render(unsigned i){
    TChannel &ch=channels[i];
    if(!ch.mIsActive||ch.mIsFinished)return;
    Voice &v=voices[i];
    unsigned src=ch._100;
    if(ch._08){
        v={};
        ch._70=ch._118;
        ch._74=ch._114;
        if(src==16||src==8){
            ch._70+=ch._68*(src/8);
            ch._74=ch._114>ch._68?ch._114-ch._68:0;
        }
        ch._60=0;ch._08=0;
    }
    if(ch.mPauseFlag)return;
    s16 samples[N];
    bool end=false;
    for(unsigned t=0;t<N;t++){
        if(src==5||src==9||src==8||src==16){
            const s16 *c=filter+4*((ch._60>>6)&63);
            int sum=0;
            for(int k=0;k<4;k++)sum+=c[k]*v.hist[k];
            samples[t]=sat(sum>>15);
            unsigned pos=ch._60+(u16)ch.mPitch;
            ch._60=pos&4095;
            for(unsigned j=pos>>12;j;j--){
                if(!end&&v.at==v.end&&!refill(ch,v))end=true;
                v.hist[0]=v.hist[1];v.hist[1]=v.hist[2];v.hist[2]=v.hist[3];
                v.hist[3]=end?0:v.block[v.at++];
            }
        }else{
            int phase=(v.phase>>12)&63;
            switch(src){
            case 0:case 3:samples[t]=phase<(src?16:32)?16384:-16384;break;
            case 1:samples[t]=phase*1024-32768;break;
            case 7:case 10:case 4:case 11:case 12:
                samples[t]=filter[256+(src==4?1:src==11?2:src==12?3:0)*64+phase];break;
            default:samples[t]=0;end=true;break;
            }
            v.phase+=(u16)ch.mPitch;
        }
    }
    if(ch._58){
        int x=(ch._50>>8)&127,y=ch._50&127;
        const s16 *pan=filter+512;
        int cur=ch._54,next=ch.mForcedStop?0:ch._56;
        for(unsigned j=0;j<4;j++){
            int level=pan[(j&1)?x:127-x]*pan[(j&2)?y:127-y]>>15;
            mix(j<2?j:9-j,samples,cur*level>>15,next*level>>15);
        }
        int fx=(ch._52>>8)&127;
        for(auto &m:ch._10){
            int id=indexFor(m.busConnect);
            if(id>=2&&id<=5)mix(id,samples,cur*fx/127*23170>>15,next*fx/127*23170>>15);
        }
        ch._54=next;
    }else for(auto &m:ch._10){
        int next=ch.mForcedStop?0:m._02;
        mix(indexFor(m.busConnect),samples,m._04,next);
        m._04=next;
    }
    if(ch.mForcedStop||end)ch.mIsFinished=1;
}
void effect(unsigned j,bool sendBack){
    Fxline &fx=effects[j];
    if(!fx._00||!fx._02||!fx._04)return;
    Delay &d=line[j];
    d.pos%=fx._02;
    s16 *data=fx._04+d.pos*N;
    if(sendBack){
        for(unsigned k=0;k<N;k++)data[k]=sat(bus[j+2][k]);
        ++d.pos;return;
    }
    s16 temp[N+8],out[N];
    __builtin_memcpy(temp,d.tail,16);
    __builtin_memcpy(temp+8,data,N*2);
    __builtin_memcpy(d.tail,temp+N,16);
    for(unsigned k=0;k<N;k++){
        u32 sum=0;
        for(unsigned n=0;n<8;n++)sum+=temp[k+n]*fx.mFilterTable[n];
        out[k]=sat((s32)sum>>15);
    }
    mix(indexFor(fx._08),out,(s16)fx._0A,(s16)fx._0A);
    mix(indexFor(fx._0C),out,(s16)fx._0E,(s16)fx._0E);
}
}
extern "C" u32 DSPCheckMailFromDSP(){return __atomic_load_n(&mailbox,__ATOMIC_ACQUIRE)!=0;}
extern "C" u32 DSPReadMailFromDSP(){return __atomic_exchange_n(&mailbox,0,__ATOMIC_ACQ_REL);}
void DspBoot(DSPCallback cb){
    notify=cb;mailbox=0;remaining=0;
    __builtin_memset(voices,0,sizeof voices);
    __builtin_memset(line,0,sizeof line);
}
void DspFinishWork(u16 id){completeTask(id);}
void DsetupTable(u32 n,u32 base,u32 res,u32 adpcm,u32 fx){
    channels=(TChannel*)base;count=n<64?n:64;effects=(Fxline*)fx;
    // These two JAS tables are defined as packed words and bytes respectively.
    for(unsigned i=0;i<640;i++)filter[i]=(s16)(((u32*)res)[i/2]>>((1-i%2)*16));
    const u8 *p=(const u8*)adpcm;
    for(unsigned i=0;i<32;i++)coef[i]=(s16)(p[i*2]*256+p[i*2+1]);
}
void DsetMixerLevel(float level){gain=level<0?0:level>8?32768:unsigned(level*4096);}
void DsyncFrame2(u32 n,u32 l,u32 r){remaining=n;left=(s16*)l;right=(s16*)r;}
void DSPReleaseHalt2(u32 group){
    if(!remaining||group>=4||!left||!right)return;
    if(!group){
        __builtin_memset(bus,0,sizeof bus);
        if(effects)for(unsigned j=0;j<4;j++)effect(j,false);
    }
    for(unsigned i=16*group;i<count&&i<16*(group+1);i++)render(i);
    if(group!=3)return;
    if(effects)for(unsigned j=0;j<4;j++)effect(j,true);
    for(unsigned k=0;k<N;k++){
        s32 center=((s64)bus[8][k]*23170)>>15;
        left[k]=sat((bus[0][k]+center+((s64)bus[7][k]*23170>>15))*gain>>12);
        right[k]=sat((bus[1][k]+center+((s64)bus[6][k]*23170>>15))*gain>>12);
    }
    left+=N;right+=N;
    --remaining;
    send(0xff00|remaining);
}
