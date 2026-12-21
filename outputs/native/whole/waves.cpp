#include "Inagaki/GameAudioMgr.h"
#include "Inagaki/GameSoundTable.h"
#include "Inagaki/GameAudioCamera.h"
// PAL resident wave sets. The DVD task owns the BAA until init returns.
// Publish a set only after its entire referenced byte range is resident.
#include "Inagaki/GameAudioMain.h"
#include "JSystem/JKernel/JKRAram.h"
#include <string.h>
extern "C" void *ddAramMap(u32,u32);
extern "C" long ddReadAsset(const char *,void *,unsigned long,unsigned long);
extern "C" void ddPlayLogo(const s16 *,unsigned,unsigned);
extern "C" const u8 *ddJasCoefficients();
template<> JAUSoundTable *JASGlobalInstance<JAUSoundTable>::sInstance=nullptr;
namespace {
u32 be(const u8 *p){return (u32(p[0])<<24)|(u32(p[1])<<16)|(u32(p[2])<<8)|p[3];}
// Decode the PAL BST before the DVD task releases the BAA. Only the
// audio heap copy is mutable (initAudibleSw updates each SE record).
bool decodeBST(JAUSoundTable &table,JKRSolidHeap *heap,const u8 *src,u32 len){
    if(len<32||memcmp(src,"BST ",4))return false;
    const u32 root=be(src+12);
    if(root<16||root>len-4||(root&3)||be(src+root)!=3)return false;
    auto dst=static_cast<u8*>(heap->alloc(len,4));
    if(!dst)return false;
    memcpy(dst,src,len);
    auto swap32=[&](u32 at){
        u32 value=be(src+at);
        memcpy(dst+at,&value,4);
        return value;
    };
    auto swap16=[&](u32 at){dst[at]=src[at+1];dst[at+1]=src[at];};
    u32 next=root;
    // PAL directories are contiguous, with the item records following
    // the final group. Reject overlapping offsets before publishing.
    auto directory=[&](u32 at,u32 prefix,u32 limit){
        if(at!=next||at>len-prefix)return false;
        u32 count=swap32(at);
        if(!count||count>limit||count>(len-at-prefix)/4)return false;
        next=at+prefix+4*count;
        for(u32 i=at+prefix;i<next;i+=4)swap32(i);
        return true;
    };
    if(!directory(root,4,3))return false;
    for(unsigned s=0;s<3;s++)
        if(!directory(be(src+root+4+4*s),4,255))return false;
    for(unsigned pass=0;pass<2;pass++)for(unsigned s=0;s<3;s++){
        u32 section=be(src+root+4+4*s);
        for(u32 g=0;g<be(src+section);g++){
            u32 group=be(src+section+4+4*g);
            if(!pass){
                if(!directory(group,8,65535))return false;
                swap32(group+4);
                continue;
            }
            for(u32 i=0;i<be(src+group);i++){
                u32 entry=be(src+group+8+4*i),at=entry&0xffffff;
                u32 bytes=s==0?20:s==1?12:16;
                if(entry>>24!=(s+1)*16||at<next||(at&3)||at>len-bytes)return false;
                swap16(at+2);swap32(at+4);swap16(at+10);
                if(bytes>=16)swap32(at+12);
                if(bytes==20)swap16(at+16);
                next=at+bytes;
            }
        }
    }
    table.mTable.mRes=dst;
    table.mTable._4=reinterpret_cast<JAUSoundTableRoot*>(dst+root);
    return true;
}
struct Set {
    const u8 *data;
    unsigned bytes,entries;
};
Set sets[4];
unsigned loaded;
s16 *logo;
unsigned samples,hz;
static void decodeJas(s16 *pcm,unsigned n,const u8 *p){
    const u8 *coef=ddJasCoefficients();
    int prev=0,older=0;
    for(unsigned i=0;i<n;i+=16,p+=9){
        const u8 *pair=coef+4*(*p&15);
        int a=s16(pair[0]*256+pair[1]),b=s16(pair[2]*256+pair[3]);
        for(unsigned j=0;j<16&&i+j<n;j++){
            int r=(p[1+j/2]>>(j%2?0:4))&15;
            int y=((prev*a+older*b)>>11)+((r^8)-8)*(1<<(*p>>4));
            older=prev;
            pcm[i+j]=prev=y>32767?32767:y< -32768?-32768:y;
        }
    }
}
#include "system_cues.inc"
bool decodeLogo(JKRSolidHeap *heap,const u8 *entry,const u8 *data){
    if(entry[1]!=0)return false;
    unsigned n=be(entry+28),size=be(entry+12);
    if(!n||n>192000||((n+15)/16)*9>size)return false;
    u32 bits=be(entry+4);
    float rate;
    __builtin_memcpy(&rate,&bits,4);
    if(!(rate>=8000&&rate<=48000))return false;
    auto pcm=(s16*)heap->alloc(2*n,32);
    if(!pcm)return false;
    decodeJas(pcm,n,data+be(entry+8));
    samples=n;hz=unsigned(rate);logo=pcm;
    return true;
}
bool loadSet(JKRSolidHeap *heap,const u8 *ws,u32 remaining,unsigned id,u8 *&dst,u32 &room){
    if(remaining<24||memcmp(ws,"WSYS",4))return false;
    u32 len=be(ws+4),win=be(ws+16);
    if(len>remaining||len<116||win>len-12||memcmp(ws+win,"WINF",4)||be(ws+win+4)!=1)return false;
    u32 off=be(ws+win+8);
    if(off>len-116)return false;
    auto desc=ws+off;
    u32 count=be(desc+112);
    if(!count||count>(len-off-116)/4)return false;
    char path[128]="AudioRes/Waves/";
    unsigned i=0;
    for(;i<112&&desc[i];i++){
        char c=desc[i];
        if(c=='/'||c=='\\'||c==':')return false;
        path[15+i]=c;
    }
    if(i==112||i<4||memcmp(desc+i-3,".aw",3))return false;
    u32 end=0;
    for(u32 j=0;j<count;j++){
        u32 pos=be(desc+116+4*j);
        if(pos>len-44)return false;
        u32 start=be(ws+pos+8),size=be(ws+pos+12);
        if(!size||start>room||size>room-start)return false;
        if(start+size>end)end=start+size;
    }
    u32 bytes=(end+31)&~31u;
    if(bytes>room||ddReadAsset(path,dst,0,bytes)!=long(bytes))return false;
    if(id==0&&!decodeLogo(heap,ws+be(desc+116),dst))return false;
    sets[id]={dst,bytes,count};
    dst+=bytes;room-=bytes;
    __atomic_fetch_or(&loaded,1u<<id,__ATOMIC_RELEASE);
    return true;
}
}
namespace GameAudio {
template<> CustomAudience<4>::CustomAudience(){
    for(int i=0;i<4;++i)init(i);
}
template<> CustomAudience<4>::~CustomAudience()=default;
template<> JAIAudible *CustomAudience<4>::newAudible(const JGeometry::TVec3f &pos,JAISoundID id,const JGeometry::TVec3f *prev,u32 channels){
    return JAUDopplerAudience<4>::newAudible(pos,id,prev,channels);
}
void Main::init(JKRSolidHeap *heap,u32 room,void *file,void *,u32 len){
    auto baa=(const u8 *)file;
    auto ar=JKRAram::getManager();
    if(!ar||!heap||!baa||len<8||memcmp(baa,"AA_<",4))return;
    if(room>ar->getAudioMemSize())room=ar->getAudioMemSize();
    auto dst=(u8*)ddAramMap(ar->getAudioMemory(),room);
    if(!dst)return;
    // CameraInfo owns persistent CrsAreas. Never allocate them from the
    // current scene heap, which is freed during the race transition.
    if(!JASDram){
        JASDram=heap;
        JASDsp::initBuffer();
    }
    static JAUSoundTable table(true);
    if(len<16||be(baa+4)!=0x62737420)return;
    u32 begin=be(baa+8),end=be(baa+12);
    if(begin>=end||end>len||!decodeBST(table,heap,baa+begin,end-begin)){
        OSReport("Invalid PAL BST\n");
        return;
    }
    static CustomSoundTable soundInfo;
    soundInfo.initAudibleSw();
    mTable=&soundInfo;
    static FxLineConfig effects(heap);
    mConfig=&effects;
    static CustomAudience<4> listener;
    static CustomMgr manager;
    static CameraMgr camera(4,&listener);
    mAudience=&listener;
    mMgr=&manager;
    manager.getSeMgr().setAudience(mAudience);
    mCamera=&camera;
    bool seen[4]={};
    for(u32 at=4;at<=len-4;){
        u32 cmd=be(baa+at);
        if(cmd==0x3e5f4141)break;
        unsigned step=cmd==0x77732020||cmd==0x626d7320?16:cmd==0x62736674?8:12;
        if(step>len-at)return;
        if(cmd==0x77732020){
            u32 bank=be(baa+at+4),pos=be(baa+at+8);
            unsigned id=bank==5?STREAM3:bank;
            if((bank==0||bank==1||bank==5)&&!seen[id]){
                seen[id]=true;
                if(pos>len||!loadSet(heap,baa+pos,len-pos,id,dst,room))
                    OSReport("Failed to read wave set %lu\n",bank);
            }
        }
        at+=step;
    }
}
bool Main::isWaveLoaded(WS_ID id){
    return unsigned(id)<4&&(__atomic_load_n(&loaded,__ATOMIC_ACQUIRE)&(1u<<id));
}
extern "C" bool ddMenuVoice(unsigned id);
extern "C" void ddEventPCM(unsigned,const s16 *,unsigned,unsigned);
extern "C" int ddMovingPCM(unsigned,unsigned,const s16*,unsigned,unsigned,unsigned,unsigned);
static bool jugemFlying;
static bool eventCue(unsigned id){
    if(!(__atomic_load_n(&loaded,__ATOMIC_ACQUIRE)&2))return false;
    if(id==0x20066&&jugemFlying)return true;
    if(jugemFlying&&id==0x20067){
        ddMovingPCM(0,0,nullptr,0,0,0,0);
        jugemFlying=false;
    }
    unsigned n=renderCue(id,sets[1]);
    if(!n)return false;
    auto table=JASGlobalInstance<JAUSoundTable>::getInstance();
    unsigned gain=4096;
    if(table&&table->getResource()){
        auto item=table->getData(JAISoundID(id));
        if(item)gain=gain*item->_8/255;
    }
    if(!gain)return true;
    if(id==0x20066){
        for(auto &note:cueNotes)if(note.id==id&&note.end){
            unsigned loop=((note.end-note.loop)*32000u*60+note.rate/2)/note.rate;
            jugemFlying=ddMovingPCM(0,id,cueMix,n,loop,gain,128);
            return jugemFlying;
        }
    }
    ddEventPCM(id,cueMix,n,gain);
    return true;
}
void Main::startSystemSe(u32 id){
    if(jugemFlying && id==0x20001){
        ddMovingPCM(0,0,nullptr,0,0,0,0);
        jugemFlying=false;
    }
    if((id>>16)==2&&ddMenuVoice(id))return;
    if((id>=0x2005c&&id<=0x20067)||id==0x40005||(id>>16)==1){
        if(eventCue(id))return;
    }
    if((id>>16)==2&&isWaveLoaded(STREAM1)){
        unsigned frames=renderCue(id&65535,sets[1]);
        if(frames)ddPlayCue(cueMix,frames,32000);
    }
    if(id==0x30334&&isWaveLoaded(STREAM0))ddPlayLogo(logo,samples,hz);
}
}

// GameSoundTable::getSoundInfo_ assigns the PAL property volume per ID.
// Shared AST files can legitimately have different mix levels.
extern "C" float ddStreamGain(unsigned id){
    auto table=JASGlobalInstance<JAUSoundTable>::getInstance();
    if(!table||!table->getResource()||(id>>16)!=0x200)return 0.f;
    auto item=table->getData(JAISoundID(id));
    return item?item->_8/255.f:0.f;
}

extern "C" void ddSubmitKartVoice(unsigned,const s16 *,unsigned,unsigned);
static bool slotPlaying[2];
extern "C" void ddStopSlot(unsigned i){
    if(i<2&&slotPlaying[i]){
        ddSubmitKartVoice(i,nullptr,0,0);
        slotPlaying[i]=false;
    }
}
extern "C" bool ddKartCue(unsigned id){
    unsigned k;
    switch(id){
    case 0x1000f:case 0x10010:k=id-0x1000f;break;
    case 0x10033:case 0x100cd:k=2;break;
    case 0x10034:k=3;break;
    case 0x10014:case 0x10037:k=4;break;
    case 0x10013:case 0x10030:k=5;break;
    default:return (id>>16)==1&&GameAudio::eventCue(id);
    }
    if(k<2&&slotPlaying[k])return true;
    if(!(__atomic_load_n(&loaded,__ATOMIC_ACQUIRE)&2))return false;
    unsigned n=renderCue(id,sets[1]);
    if(!n)return false;
    ddSubmitKartVoice(k,cueMix,n,k<2?9000:0);
    if(k<2)slotPlaying[k]=true;
    return true;
}

// First playable note of each PAL race program. Voice samples live in
// the race BAAC sub-bank, separate from selection and awards.
namespace {
struct RaceSample { unsigned id,offset,count,codec,loop,end,rate,gain; };
constexpr RaceSample samplesByID[]={
#include "race_samples.inc"
};
extern "C" int ddRaceWave(unsigned,unsigned,const s16 *,unsigned,unsigned,unsigned,unsigned);
static unsigned motorID=~0u,roadID[3],roadTime[3];
static unsigned lastImpact=0u-60;
static unsigned soundTick,lastRoll=~1u;
static u8 speech[75200];
static const RaceSample *lookup(unsigned id){
    unsigned a=0,b=sizeof(samplesByID)/sizeof(*samplesByID);
    while(a<b){
        unsigned m=a+(b-a)/2;
        if(samplesByID[m].id==id)return samplesByID+m;
        if(samplesByID[m].id<id)a=m+1;else b=m;
    }
    return nullptr;
}
bool raceWave(unsigned id,unsigned channel,float pitch,float volume,unsigned skip=0,unsigned mix=0,bool reuse=false){
    auto w=lookup(id);
    if(!w||!(pitch>0.f)||!(volume>0.f))return false;
    unsigned hz=unsigned(w->rate*pitch);
    if(hz>96000)hz=96000;
    if(hz<1000)hz=1000;
    auto table=JASGlobalInstance<JAUSoundTable>::getInstance();
    if(table&&table->getResource()){
        auto item=table->getData(JAISoundID(id));
        if(item)volume*=item->_8/255.f;
    }
    unsigned gain=unsigned(w->gain*volume);
    if(channel>=26&&!gain)return false;
    if(reuse)return ddRaceWave(channel|mix,id,nullptr,0,0,hz,gain);
    if((channel==0&&motorID==id)||(channel==23&&roadID[0]==id&&w->end))
        return ddRaceWave(channel,id,nullptr,0,0,hz,gain);
    unsigned size=w->codec==2?w->count:((w->count+15)/16)*9;
    const u8 *data;
    if((id>>16)==3||(id>>16)==2){
        const char *file=(id>>16)==2?"AudioRes/Waves/SelectVoice_0.aw":"AudioRes/Waves/Voice_0.aw";
        if(size>sizeof speech||ddReadAsset(file,speech,w->offset,size)!=long(size))return false;
        data=speech;
    }else{
        if(!(__atomic_load_n(&loaded,__ATOMIC_ACQUIRE)&2)||w->offset>sets[1].bytes||size>sets[1].bytes-w->offset)return false;
        data=sets[1].data+w->offset;
    }
    if(w->codec!=2){
        if(w->count>sizeof cueMix/sizeof(*cueMix))return false;
        decodeJas(cueMix,w->count,data);
        data=(const u8*)cueMix;
    }
    unsigned loop=(channel==0||channel==23||channel>=26)&&w->end?w->end-w->loop:0;
    if(skip>w->count-loop)skip=w->count-loop;
    data+=skip*(w->codec==2?1:2);
    int ok=ddRaceWave(channel|mix|(w->codec==2?256:0),id,(const s16*)data,w->count-skip,loop,hz,gain);
    if(ok&&channel==0)motorID=id;
    return ok;
}
}
// NDSP 21..23 keep stable owners across changes in distance order.
namespace {
struct RivalMotor {unsigned id,skip;float pitch,volume,d2,side;};
RivalMotor rivals[8];
unsigned owner[3],playing[3];
}
extern "C" void ddRivalMotor(unsigned k,unsigned id,float pitch,float volume,unsigned skip){
    if(k&&k<8)rivals[k]={id,skip,pitch,volume,0,0};
}
extern "C" void ddRivalMix(unsigned k,float x,float y,float z,float side){
    if(k){
        if(k<8){rivals[k].d2=x*x+y*y+z*z;rivals[k].side=side;}
        return;
    }
    // Smooth distance rolloff. Favor current owners near a tie to avoid
    // restarting engine attacks as two cars run alongside one another.
    bool selected[8]={};
    unsigned slots[3]={};
    for(unsigned n=0;n<3;n++){
        float best=2500.f*2500.f;
        unsigned pick=0;
        for(unsigned j=1;j<8;j++){
            auto &r=rivals[j];
            if(selected[j]||!r.id||!(r.volume>0&&r.pitch>0)||!(r.d2<2500.f*2500.f))continue;
            float score=r.d2;
            for(auto old:owner)if(old==j)score*=.8f;
            if(score<best){best=score;pick=j;}
        }
        if(!pick)break;
        selected[pick]=true;
    }
    for(unsigned n=0;n<3;n++)if(selected[owner[n]]){
        slots[n]=owner[n];selected[owner[n]]=false;
    }
    for(unsigned n=0;n<3;n++){
        if(!slots[n])for(unsigned j=1;j<8;j++)if(selected[j]){
            slots[n]=j;selected[j]=false;break;
        }
        unsigned j=slots[n];
        auto &r=rivals[j];
        if(j){
            float gain=.44f*(1.f-r.d2/6250000.f)/(1.f+r.d2/490000.f);
            float pan=r.side/__builtin_sqrtf(r.d2+90000.f);
            if(pan>1)pan=1;
            if(pan< -1)pan=-1;
            if(gain*r.volume>.002f&&raceWave(r.id,26+n,r.pitch,gain*r.volume,r.skip,
                    unsigned(128.f+pan*112.f)<<16,owner[n]==j&&playing[n]==r.id)){
                owner[n]=j;playing[n]=r.id;continue;
            }
        }
        if(owner[n])ddRaceWave(26+n,0,nullptr,0,0,0,0);
        owner[n]=playing[n]=0;
    }
    memset(rivals,0,sizeof rivals);
}
// For level sounds the game calls setSe again each tick. Keep the closest
// audible sources on two persistent channels. Only retain numeric identity.
namespace {
struct MovingCue {unsigned source,id,gain,pan;};
MovingCue current[2],queued[2];
void requestMoving(MovingCue next){
    for(auto &q:queued)if(q.source==next.source){q=next;return;}
    auto &q=queued[0].gain<queued[1].gain?queued[0]:queued[1];
    if(next.gain>q.gain)q=next;
}
void updateMoving(){
    MovingCue slots[2]={};
    for(unsigned i=0;i<2;i++)for(auto &q:queued)
        if(q.source&&q.source==current[i].source){slots[i]=q;q={};break;}
    for(unsigned i=0;i<2;i++){
        auto &old=current[i];
        auto &next=slots[i];
        if(!next.source)for(auto &q:queued)if(q.source){next=q;q={};break;}
        if(next.source){
            bool reuse=next.source==old.source&&next.id==old.id;
            unsigned n=reuse?0:renderCue(next.id,sets[1]);
            unsigned loop=n;
            if(n&&next.id==0x4008b)for(auto &note:cueNotes)if(note.id==next.id&&note.end){
                loop=((note.end-note.loop)*160000u+note.rate/2)/note.rate;
                break;
            }
            if((reuse||n)&&GameAudio::ddMovingPCM(i,next.id,reuse?nullptr:cueMix,n,loop,next.gain,next.pan)){
                old=next;continue;
            }
        }
        if(old.source)GameAudio::ddMovingPCM(i,0,nullptr,0,0,0,0);
        old={};
    }
}
}
static float listener[6];
static bool haveListener;
extern "C" void ddListener(float x,float y,float z,float a,float b,float c){
    updateMoving();
    listener[0]=x;listener[1]=y;listener[2]=z;
    listener[3]=a;listener[4]=b;listener[5]=c;
    haveListener=true;
}
extern "C" void ddObjectPCM(unsigned,const s16 *,unsigned,unsigned,unsigned);
extern "C" bool ddObjectCue(unsigned id,float x,float y,float z,unsigned source){
    if(!haveListener||(id>>16)!=4||!(__atomic_load_n(&loaded,__ATOMIC_ACQUIRE)&2))return false;
    bool supported=false;
    for(auto &note:cueNotes)if(note.id==id){supported=true;break;}
    if(!supported)return false;
    x-=listener[0];y-=listener[1];z-=listener[2];
    float d=x*x+y*y+z*z;
    if(!(d<6250000.f))return true;
    float pan=(x*listener[3]+y*listener[4]+z*listener[5])/__builtin_sqrtf(d+90000.f);
    if(!(pan>=-1.001f&&pan<=1.001f))pan=0;
    float volume=(1.f-d/6250000.f)/(1.f+d/490000.f);
    auto table=JASGlobalInstance<JAUSoundTable>::getInstance();
    if(table&&table->getResource()){
        auto item=table->getData(JAISoundID(id));
        if(item)volume*=item->_8/255.f;
    }
    unsigned gain=unsigned(4096.f*volume);
    if(!gain)return true;
    if(id==0x40001||id==0x40002||id==0x40003||id==0x40061||id==0x4008b){
        if(source)requestMoving({source,id,gain,unsigned(128.f+112.f*pan)});
        return true;
    }
    unsigned n=renderCue(id,sets[1]);
    if(!n||n>56000)return false;
    ddObjectPCM(id,cueMix,n,gain,unsigned(128.f+112.f*pan));
    return true;
}
extern "C" void ddStopRaceSound(){
    haveListener=false;
    GameAudio::jugemFlying=false;
    memset(queued,0,sizeof queued);
    memset(current,0,sizeof current);
    memset(rivals,0,sizeof rivals);
    memset(owner,0,sizeof owner);
    memset(playing,0,sizeof playing);
    motorID=~0u;
    for(auto &id:roadID)id=0;
    lastImpact=soundTick-60;lastRoll=soundTick-2;
    ddStopSlot(0);ddStopSlot(1);
    ddRaceWave(0,~0u,nullptr,0,0,0,0);
}
extern "C" void ddMotor(unsigned id,float pitch,float volume,unsigned skip){
    ++soundTick;
    raceWave(id,0,pitch,volume,skip);
}
extern "C" void ddSpeech(unsigned id,unsigned character,float pitch){
    if((id>>16)==3)raceWave(id,2+character%20,pitch,1.f);
}
extern "C" bool ddImpact(unsigned id,float degree){
    if(soundTick-lastImpact<60)return false;
    if(!raceWave(id,1,1.f,.8f*(degree+.6f)))return false;
    lastImpact=soundTick;
    return true;
}
extern "C" bool ddMotionSe(unsigned id){
    // KartCrash requests this sound on every update while rolling.
    if(id==0x10011){
        unsigned age=soundTick-lastRoll;
        lastRoll=soundTick;
        if(age<=1)return true;
    }else if(id==0x1001b||id==0x1001c)lastRoll=soundTick-2;
    return raceWave(id,22,1.f,1.f);
}

extern "C" void ddRoad(unsigned channel,unsigned id,float pitch,float volume){
    if(channel<23||channel>25)return;
    auto &old=roadID[channel-23];
    auto &t=roadTime[channel-23];
    if(!id||!(volume>0)||!(pitch>0)){
        if(old&&channel==23)ddRaceWave(channel,0,nullptr,0,0,0,0);
        old=0;
        return;
    }
    if(channel!=23&&old==id&&soundTick-t<=1){t=soundTick;return;}
    if(raceWave(id,channel,pitch,volume)){old=id;t=soundTick;}
}

extern "C" bool ddMenuVoice(unsigned id){
    if(id>=0x2000e&&id<=0x20021)return raceWave(id,2+(id-0x2000e),1.f,1.f);
    if(id>=0x20048&&id<=0x2005b)return raceWave(id,2+(id-0x20048),1.f,1.f);
    if(id==0x20001)return raceWave(id,22,1.f,1.f);
    return false;
}
