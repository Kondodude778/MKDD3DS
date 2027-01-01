extern "C" void ddShellCount122(unsigned,unsigned,unsigned);
extern "C" void ddBindShellBank132(unsigned);
#include "Inagaki/GameSoundMgr.h"
extern "C" unsigned ddScoreIsReady();extern "C" volatile int ddAudioTraceEnabled;extern "C" void ddStateEvent(const char*,unsigned,unsigned,unsigned);
#include "JSystem/JAudio/Interface/JAISoundHandles.h"
extern "C" unsigned ddUseAuthoredVoiceBank(unsigned);
extern "C" bool ddOriginalLogoReady();
#include "JSystem/JAudio/JAUSeqCollection.h"
#include "JSystem/JAudio/Interface/JAISe.h"
#include "JSystem/JAudio/System/JASWaveBank.h"
#include "JSystem/JAudio/System/JASBNKParser.h"
#include "JSystem/JAudio/System/JASDsp.h"
#include "JSystem/JAudio/System/JASDriver.h"
#include "JSystem/JAudio/System/JASCmdStack.h"
#include "JSystem/JAudio/Interface/JAISeq.h"
extern "C" void *malloc(__SIZE_TYPE__);extern "C" void free(void*);
#include <stdlib.h>
#include "JSystem/JAudio/Interface/JAISeqDataMgr.h"
#include "JSystem/JAudio/Interface/JAISeqMgr.h"
#include "JSystem/JAudio/System/JASSeqParser.h"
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
// The BAA itself is released after init. Only SE00 offsets and the parsed
// track events survive. No game heap allocations during a button press.
struct CueNote {
    unsigned id,tick,gate,velocity,volume,offset,bytes,count,loop,end,rate,target,gain,attack,hold,decay,sustain,release;
};
static constexpr CueNote cueNotes[]={
#include "cue_notes.inc"
};
static s16 cueWave[89728],cueMix[204000];
extern "C" void ddPlayCue(const s16 *,unsigned,unsigned);
static bool ddHudEnvelope(const CueNote*,float,float&);
// PAL SC commands B4, note C0, C7. The gate retunes the held voice
// every 20 ticks without starting a new attack or resetting the wave.
// One attack plus three complete sweeps in a looping 60-tick descriptor.
// Close the source wave phase over the loop by distributing at most
// half a wave period over 20000 samples. No DSP work on refresh.
static unsigned ddShellSweep131(const CueNote &note,float ratio,float volume){
    const unsigned span=(note.end-note.loop)*32000u;
    unsigned step[84],total=0;
    float pitch=float(note.rate);
    for(unsigned i=0;i<84;i++){
        step[i]=unsigned(pitch+.5f);
        total+=step[i]*(i==83?80u:240u); // 26 + 27 + 27 at the end
        pitch*=ratio;
    }
    int delta=int(((total+span/2)/span)*span)-int(total);
    int adjust=delta/20000,rem=delta%20000,error=0;
    unsigned phase=0;
    int gain=int(volume*(note.sustain/32768.f)*16384.f);
    for(unsigned j=0;j<26666;j++){
        unsigned offset=j<6666?0:j<13333?6666:j<20000?13333:20000;
        unsigned ix=phase/32000;
        if(ix>=note.end){phase-=span;ix=phase/32000;}
        if(j<320){
            float age=(j/80+1)*1.5f;
            gain=int(volume*(age<note.attack?age/note.attack:note.sustain/32768.f)*16384.f);
        }
        cueMix[j]=int(cueWave[ix])*gain/16384;
        phase+=step[(j-offset)/80];
        if(j>=6666){
            phase+=adjust;error+=rem;
            if(error>=20000){phase++;error-=20000;}
            if(error<=-20000){phase--;error+=20000;}
        }
    }
    return 26666;
}
static unsigned renderCuePart(unsigned id,const Set &set,const CueNote *notes,unsigned nn){
    unsigned count=0,previous=~0u;
    for(unsigned i=0;i<nn;i++){const CueNote &note=notes[i];
        if(note.id!=id)continue;
        if(!note.count||note.count>89728||note.offset>set.bytes||note.bytes>set.bytes-note.offset||
           ((note.count+15)/16)*9>note.bytes||note.end>note.count||
           (note.end&&note.loop>=note.end))return 0;
        if(note.offset!=previous){
            decodeJas(cueWave,note.count,set.data+note.offset);
            previous=note.offset;
        }
        // JASTrack's initial tempo and timebase are 120 and 48.
        unsigned first=note.tick*32000/96,last=(note.tick+note.gate)*32000/96;
        if(last>204000||first>=last)return 0;
        if(last>count){
            __builtin_memset(cueMix+count,0,(last-count)*sizeof(s16));
            count=last;
        }
        // JASTrack::gateOn sweeps in semitones from the previous key.
        // Evaluate the exponential only once per note. The channel envelope
        // runs in 80-sample DSP updates with a 48000/DAC time increment.
        unsigned phase=0,step=note.rate;
        float pitch=float(step);
        float ratio=note.target==note.rate?1.f:
            __builtin_powf(float(note.target)/pitch,80.f/(last-first));
        float velocity=note.velocity/127.f;
        float volume=velocity*velocity*(note.volume/127.f)*(note.gain/4096.f);
        if(id-0x40001u<3u && !first && note.gate==20 && note.attack==5 &&
           !note.hold&&!note.decay&&note.end&&note.end<=2454&&note.rate>=13000&&
           note.rate<=54000&&note.target<=68000&&note.target>=note.rate&&volume<=1.f)
            return ddShellSweep131(note,ratio,volume);
        int gain=0;
        for(unsigned j=first;j<last;j++){
            if((j-first)%80==0){
                float time=((j-first)/80+1)*1.5f;
                float sustain=note.sustain/32768.f;
                float env=1.f;
                if(time<note.attack)env=time/note.attack;
                else if(time>=note.attack+note.hold){
                    float age=time-note.attack-note.hold;
                    env=age<note.decay?1.f+(sustain-1.f)*age/note.decay:sustain;
                }
                ddHudEnvelope(&note,time,env);gain=int(volume*env*16384.f);
                step=unsigned(pitch+.5f);
                pitch*=ratio;
            }
            unsigned ix=phase/32000;
            while(note.end&&ix>=note.end){
                phase-=(note.end-note.loop)*32000;
                ix=phase/32000;
            }
            if(ix>=note.count)break;
            int value=int(cueWave[ix])*gain/16384;
            if(last-j<64 && !(id==0x4008b && note.end) && id!=0x20066)value=value*int(last-j)/64;
            value+=cueMix[j];
            cueMix[j]=value>32767?32767:value< -32768?-32768:value;
            phase+=step;
        }
    }
    return count;
}

static unsigned renderCue(unsigned,const Set&);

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
    
    sets[id]={dst,bytes,count};
    dst+=bytes;room-=bytes;
    __atomic_fetch_or(&loaded,1u<<id,__ATOMIC_RELEASE);
    return true;
}
}
// BAA bytecode lengths from JAUAudioArcInterpreter::readCommand_, and 'baac'
// from CustomArcLoader. No guess-on-unknown stride. Banks and WAVES use the
// size in IBNK/WSYS, not the next header entry's offset.
static unsigned ddAudioArcWord(const unsigned char *p){return (unsigned(p[0])<<24)|(unsigned(p[1])<<16)|(unsigned(p[2])<<8)|p[3];}
static inline unsigned ddAudioTag(const char *s){return ddAudioArcWord((const unsigned char*)s);}
struct DdBaaRow {unsigned tag,id,begin,end,aux;};
template<class Visit> static bool ddBaaEach(const unsigned char *b,unsigned n,Visit visit){
    if(!b||n<8||ddAudioArcWord(b)!=ddAudioTag("AA_<"))return false;
    unsigned at=4;bool list=false;
    for(unsigned i=0;i<4096&&at<=n-4;++i){
        DdBaaRow r{ddAudioArcWord(b+at),0,0,0,0};at+=4;
        if(r.tag==ddAudioTag(">_AA"))return !list;
        unsigned words=0,kind=0;
        if(r.tag==ddAudioTag("ws  ")){words=3;kind=1;}
        else if(r.tag==ddAudioTag("bnk ")){words=2;kind=1;}
        else if(r.tag==ddAudioTag("bsc ")||r.tag==ddAudioTag("bst ")||r.tag==ddAudioTag("bstn")||r.tag==ddAudioTag("baac")){words=2;kind=2;}
        else if(r.tag==ddAudioTag("bms ")){words=3;kind=3;}
        else if(r.tag==ddAudioTag("bmsa")||r.tag==ddAudioTag("dsqb")||r.tag==ddAudioTag("sect")){words=1;}
        else if(r.tag==ddAudioTag("bsft")){words=1;kind=4;}
        else if(r.tag==ddAudioTag("bl_<")){if(list)return false;list=true;words=2;}
        else if(r.tag==ddAudioTag(">_bl")){if(!list)return false;list=false;}
        else return false;
        if(words>(n-at)/4)return false;
        if(words)r.id=ddAudioArcWord(b+at);
        if(words>1)r.aux=ddAudioArcWord(b+at+4);
        if(kind==1){r.begin=r.aux;r.aux=words==3?ddAudioArcWord(b+at+8):0;
            if(n<8||r.begin>n-8||ddAudioArcWord(b+r.begin)!=ddAudioTag(words==3?"WSYS":"IBNK"))return false;
            unsigned bytes=ddAudioArcWord(b+r.begin+4);if(bytes<8||bytes>n-r.begin)return false;r.end=r.begin+bytes;
        }else if(kind==2){r.begin=r.id;r.end=r.aux;r.id=r.aux=0;if(r.begin>=r.end||r.end>n)return false;}
        else if(kind==3){r.begin=r.aux;r.end=ddAudioArcWord(b+at+8);r.aux=0;if(r.begin>=r.end||r.end>n)return false;}
        else if(kind==4){r.begin=r.id;r.id=0;r.end=n;if(n<8||r.begin>n-8||ddAudioArcWord(b+r.begin)!=ddAudioTag("bsft"))return false;}
        visit(r);at+=4*words;
    }
    return false;
}

namespace {
// static sequence sources from ORIGINAL embedded bms commands only.
// bmsa marks a dependency on the sequence archive, not inline bytecode.
// Immutable buffered data survives System::startAudioTask deleting GCKart.baa.
struct DeepSeqDesc { unsigned id; const u8 *bytes; unsigned size; };
class DeepSeqSource final:public JAISeqDataMgr {
    DeepSeqDesc saved[80]{};unsigned count=0;JAISeqDataUser *user=nullptr;
public:
    bool attach(JKRSolidHeap *h,const u8*b,unsigned n){
        if(count)return true;DeepSeqDesc entries[80]{};unsigned alias[80]{},i=0,bytes=0;bool ok=true;
        if(!ddBaaEach(b,n,[&](const DdBaaRow &r){
            if(r.tag!=ddAudioTag("bms ")||!ok)return;
            if(i>=80){ok=false;return;}
            unsigned len=r.end-r.begin,j=0,which=i;
            for(;j<i;j++){if(entries[j].id==r.id){ok=false;return;}
                if(entries[j].size==len&&!__builtin_memcmp(entries[j].bytes,b+r.begin,len))which=alias[j];}
            if(which==i){if(bytes>0x100000u-len||len>0x100000u){ok=false;return;}bytes+=len;}
            entries[i]={r.id,b+r.begin,len};alias[i]=which;i++;
        })||!ok||!i||!bytes||bytes>n)return false;
        auto pool=(u8*)h->alloc(bytes,32);if(!pool)return false;unsigned off=0;
        for(unsigned j=0;j<i;j++){auto &e=entries[j];if(alias[j]==j){__builtin_memcpy(pool+off,e.bytes,e.size);
            saved[j]={e.id,pool+off,e.size};off+=e.size;}else saved[j]={e.id,saved[alias[j]].bytes,e.size};}
        count=i;return true;
    }
    JAISeqDataResult getSeqData(JAISoundID id,JAISeqData*o) override{
        if(!o)return JAI_ASYNC_RESULT_0;
        for(unsigned i=0;i<count;i++)if(saved[i].id==id.mId.mFullId){o->set((void*)saved[i].bytes,0);return JAI_ASYNC_RESULT_OK;}
        return JAI_ASYNC_RESULT_0;
    }
    bool setSeqDataUser(JAISeqDataUser*p) override{if(user&&p&&p!=user)return false;user=p;return true;}
    JAISeqDataResult releaseSeqData() override{
        // Owned by the persistent audio heap, never by a temporary course.
        if(user)for(unsigned i=0;i<count;i++){
            JAISeqDataRegion range{const_cast<u8*>(saved[i].bytes),saved[i].size};
            if(user->isUsingSeqData(range))return JAI_ASYNC_RESULT_RETRY;
        }return JAI_ASYNC_RESULT_OK;
    }
    unsigned size()const{return count;}
    unsigned length(const void *base)const{for(unsigned i=0;i<count;i++)if(base==saved[i].bytes)return saved[i].size;return 0;}
};
static DeepSeqSource ddNativeSequenceSource;
static void ddInstallSequenceSource(JKRSolidHeap *heap,const u8 *b,unsigned n){
    auto seq=JASGlobalInstance<JAISeqMgr>::getInstance();
    if(seq&&!seq->getSeqDataMgr()&&ddNativeSequenceSource.attach(heap,b,n))
        seq->setSeqDataMgr(&ddNativeSequenceSource);
}

}
namespace {
// Name entries may alias exactly the same AST. Preserve index and spelling.
// Both retail programs call JAUAudioArcLoader::readBSFT; neither requires
// the port-specific loose "GCKartPAL.bsft" copy to open the user's audio.
static char ddNames[256][124];static unsigned ddNameCount;
static bool ddRegisterStreamNames(const u8*b,unsigned n){
    unsigned count=0;bool valid=true,found=false;
    if(!ddBaaEach(b,n,[&](const DdBaaRow &r){
        if(r.tag!=ddAudioTag("bsft"))return;if(found){valid=false;return;}found=true;
        const u8*p=b+r.begin;unsigned len=r.end-r.begin;count=ddAudioArcWord(p+4);
        if(!count||count>256||count>(len-8)/4){valid=false;return;}
        for(unsigned i=0;i<count;i++){
            unsigned off=ddAudioArcWord(p+8+i*4);
            if(off>=len||off<8+4*count){valid=false;break;}
            unsigned j=0;for(;j<123&&off+j<len&&p[off+j];++j){
                unsigned c=p[off+j];if(c<' '||c>126||c==':'||c=='\\'){valid=false;return;}
            }
            if(off+j>=len||j>=123||j<=16||__builtin_memcmp(p+off,"AudioRes/Stream/",16)||p[off+j]){valid=false;return;}
            __builtin_memcpy(ddNames[i],p+off,j);ddNames[i][j]=0;if(__builtin_strstr(ddNames[i],"..")){valid=false;return;}
        }
    })||!valid||!found)return false;
    __atomic_store_n(&ddNameCount,count,__ATOMIC_RELEASE);return true;
}
extern "C" const char *ddOriginalStreamName(unsigned i){
    unsigned count=__atomic_load_n(&ddNameCount,__ATOMIC_ACQUIRE);return i<count?ddNames[i]:nullptr;
}

}
namespace {static bool ddRegisterScoreBank(JKRSolidHeap*,const u8*,unsigned,unsigned,unsigned);static void ddLoadHudCues(const unsigned char*,unsigned);static void ddLoadAwardSamples(const unsigned char*,unsigned);static void loadEngineExtras(const u8 *,unsigned);}
extern "C" unsigned ddAuthoredSeReady();
namespace {static bool ddSeRequested(unsigned,unsigned,const JGeometry::TVec3f*);static void ddEndSe(unsigned);}
namespace GameAudio {
// PAL 801179b4 and 80117d3c / US 80117984 and 80117d0c. Only the
// single listener is specialized; this does not implement multiplayer.
// Keep the original 16-bit source halves numeric on little-endian hosts.
static void ddMarkPosition(JAIAudible *x,JAISoundID sid){
    if(!x)return;auto m=Main::getAudio();auto t=m?m->getSoundTable():nullptr;if(!t)return;
    u32 f=t->getSwBit(sid);JAUAudibleParam p{};p._00.half.f0=t->getAudibleSw(sid);
    p._00.half.f1=(f&0xfff)|((f>>4)&0x7000)|(Parameters::getRaceMode()==2?0x8000:0);
    static_cast<JAUDopplerAudible<4>*>(x)->setAudibleParam(p);
}
template<> void CustomAudience<4>::mixChannelOut(const JASSoundParams &in,JAIAudible *x,int i){
    if(numPlayers_!=1){JAUDopplerAudience<4>::mixChannelOut(in,x,i);return;}
    if(!x||i!=0)return;auto a=static_cast<JAUDopplerAudible<4>*>(x);auto c=a->getChannel(i);if(!c)return;
    auto p=a->getAudibleParam();u16 hi=p._00.half.f0,lo=p._00.half.f1;
    JASSoundParams out;float d=c->_2C;const auto &s=setting_;
    if(hi&0x400){
        unsigned b=(lo>>12)&7;
        // A144 ordered distance bands. Load only the selected band's pair.
        float threshold=s._04,slope=s._44;
        switch(b){
        case 1:threshold=mDistanceThreshold2x;slope=mVolumeSlope2x;break;
        case 2:threshold=mDistanceThreshold3x;slope=mVolumeSlope3x;break;
        case 3:threshold=mDistanceThreshold4x;slope=mVolumeSlope4x;break;
        case 4:threshold=mDistanceThresholdHalf;slope=mVolumeSlopeHalf;break;
        case 5:threshold=mDistanceThresholdQuarter;slope=mVolumeSlopeQuarter;break;
        case 6:threshold=mDistanceThresholdSixth;slope=mVolumeSlopeSixth;break;
        case 7:threshold=mDistanceThresholdEighth;slope=mVolumeSlopeEighth;break;
        }
        out.mVolume=d>threshold?s.minVolume:d<s._08?1.f:1.f+slope*(d-s._08);
        if(hi&1){float h=__builtin_fabsf(state[i]._3c.y-a->mPos.y);if(h>1500.f)h=1500.f;if(h>300.f)out.mVolume*=(1200.f-(h-300.f))/1200.f;}
        out.mVolume*=smCameraVolume[i];
    }
    if(hi&0x40){float z=c->_14.z;out.mDolby=z>s._14?s._18:z<s._10?s._20:(z<0?s._3c:s._40)*z+s._1c;}
    if(hi&0x80){float lateral=d<=32.f*__FLT_EPSILON__?0.f:c->_14.x/d;out.mPan=lateral*s._2c+.5f;if(Parameters::getMirrorSwitch())out.mPan=1.f-out.mPan;}
    if(hi&0x200)out.mFxMix=d>s._04?s._28:d<s._08?s._24:s._4c*(d-s._08)+s._24;
    out.mFxMix+=mEchoRate[i];
    if((hi>>12)&&Main::getAudio()&&!Main::getAudio()->ddDopplerPaused()){
        float f=calcPitchDoppler_(c->_20,state[i]._30,a->absPos_.velocity_,(hi>>12)*(1.f/15.f));
        float last=c->_30;
        if(last>0){if(!(last>f*s._34||f>last*s._34)){last=f;c->_30=f;}out.mPitch=last;}
        else if(f>0){out.mPitch=f;c->_30=f;}
    }
    a->getOuterParams(i)->combine(in,out);
}
// PAL 80117750..80117960 controls whether a distant sound can own a real
// channel at all. TT uses different thresholds from GP for profiles 4..7.
static __attribute__((noinline,used)) u32 ddAudiencePriority(const CustomAudience<4>& aud,u16 hi,u16 lo,float distance){
    if(!(hi&0x800))return 0;
    const auto &s=aud.setting_;unsigned b=(lo>>12)&7;
    const float thresholds[8]={s._04,aud.mDistanceThreshold2x,aud.mDistanceThreshold3x,aud.mDistanceThreshold4x,aud.mDistanceThresholdHalf,aud.mDistanceThresholdQuarter,aud.mDistanceThresholdSixth,aud.mDistanceThresholdEighth};
    float limit=s._04;
    if(b){if(!(lo&0x8000)){limit=thresholds[b];if(distance>limit)return ~0u;}else if(b<4){limit=thresholds[b];}}
    if(distance>limit)return hi&0x100?~0u:s._38;
    return distance<s._08?0u:(u32)(s._48*(distance-s._08));
}
template<> u32 CustomAudience<4>::calcPriority(JAIAudible *x){
    if(numPlayers_!=1)return JAUDopplerAudience<4>::calcPriority(x);
    if(!x)return ~0u;auto a=static_cast<JAUDopplerAudible<4>*>(x);auto c=a->getChannel(0);
    auto p=a->getAudibleParam();state[0].convertAbsToRel(a,0);if(!(p._00.half.f0&0x800))return 0;
    return c?ddAudiencePriority(*this,p._00.half.f0,p._00.half.f1,c->_2C):~0u;
}

template<> CustomAudience<4>::CustomAudience(){
    for(int i=0;i<4;++i)init(i);initSlopesAndThresholds();
}
template<> CustomAudience<4>::~CustomAudience()=default;
template<> JAIAudible *CustomAudience<4>::newAudible(const JGeometry::TVec3f &pos,JAISoundID id,const JGeometry::TVec3f *prev,u32 channels){
    auto a=JAUDopplerAudience<4>::newAudible(pos,id,prev,channels);ddMarkPosition(a,id);return a;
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
    // PAL 80114150..80114360. Only tide sounds use these camera settings.
    static CustomAudience<4> shore;
    auto &z=shore.setting_;
    z._04=19000.f;z._08=3000.f;z.minVolume=0.f;z._10=-1500.f;z._14=2200.f;
    z._20=.1f;z._1c=.2f;z._18=.5f;z._30=400.f;z._2c=.25f;z._34=1.3f;z._38=100;
    shore.updateSetting();shore.initSlopesAndThresholds();ShoreSoundMgr::setAudience(&shore);
    static CustomMgr manager;
    static CameraMgr camera(4,&listener);
    mAudience=&listener;
    mMgr=&manager;
    manager.getSeMgr().setAudience(mAudience);
    mCamera=&camera;
    if(!ddBaaEach(baa,len,[](const DdBaaRow&){})){OSReport("Invalid BAA command stream\n");return;}
    bool seen[4]={};
    ddBaaEach(baa,len,[&](const DdBaaRow &r){
        if(r.tag==ddAudioTag("ws  ")){unsigned bank=r.id,id=bank==5?STREAM3:bank;
            if((bank==0||bank==1||bank==5)&&!seen[id]){seen[id]=true;
                if(!loadSet(heap,baa+r.begin,r.end-r.begin,id,dst,room))OSReport("Failed to read wave set %u\n",bank);}
        }
    });
    loadEngineExtras(baa,len);ddLoadAwardSamples(baa,len);ddLoadHudCues(baa,len);ddInstallSequenceSource(heap,baa,len);ddRegisterStreamNames(baa,len);if(sets[STREAM3].bytes){auto base=ar->getAudioMemory();auto addr=base+unsigned(sets[STREAM3].data-(const u8*)ddAramMap(base,1));ddRegisterScoreBank(heap,baa,len,addr,sets[STREAM3].bytes);}
    float unity=1;__builtin_memcpy(_a0,&unity,4);updateBgmVolume(0);
    if(ddAudioTraceEnabled)ddStateEvent("archive-ready",loaded,ddScoreIsReady(),ddOriginalLogoReady());
    JASSeqParser::registerSeqCallback(&Main::processSeqCallback);
}
bool Main::isWaveLoaded(WS_ID id){
    return unsigned(id)<4&&(__atomic_load_n(&loaded,__ATOMIC_ACQUIRE)&(1u<<id));
}
extern "C" bool ddMenuVoice(unsigned id);
extern "C" void ddEventPCM(unsigned,const s16 *,unsigned,unsigned);
extern "C" int ddMovingPCM(unsigned,unsigned,const s16*,unsigned,unsigned,unsigned,unsigned);
static bool jugemFlying;
extern "C" void ddPlaySystemPCM(unsigned,const s16*,unsigned,unsigned,unsigned,int);
static bool eventCue(unsigned id,bool system=false){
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
    if(system)ddPlaySystemPCM(id,cueMix,n,32000,gain,1);else ddEventPCM(id,cueMix,n,gain);
    return true;
}
extern "C" void ddStopSystemID(unsigned);
void Main::stopSystemSe(u32 id){
    if(id==0x20066&&jugemFlying){ddMovingPCM(0,0,nullptr,0,0,0,0);jugemFlying=false;}
    JAISoundHandles sys(_84,4);if(auto h=sys.getHandleSoundID(JAISoundID(id))){if(*h)(*h)->stop();}
    ddStopSystemID(id);ddEndSe(id);
}
void Main::startSystemSe(u32 id){
    if(ddAudioTraceEnabled)ddStateEvent("system-request",id,ddAuthoredSeReady(),ddOriginalLogoReady());
    if(jugemFlying && id==0x20001){
        ddMovingPCM(0,0,nullptr,0,0,0,0);
        jugemFlying=false;
    }
    if(ddAuthoredSeReady()&&((id>>16)==2||id==0x30334)){
        if(id==0x30334&&!ddOriginalLogoReady())return;
        if(((id>=0x2000e&&id<=0x20021)||(id>=0x20048&&id<=0x2005b)||id==0x20001)&&!ddUseAuthoredVoiceBank(0))return;
        JAISoundHandles sys(_84,4);JAISoundHandle *h=sys.getHandleSoundID(JAISoundID(id));
        if(!h)h=sys.getFreeHandle();
        // Retail still calls the manager with a null (untracked) handle when
        // all four tracked system events are busy. The JAI category retains
        // its own independent priority/voice cap.
        bool ok=mMgr&&mMgr->startSound(JAISoundID(id),h,nullptr);if(ddAudioTraceEnabled&&(id==0x30334||!ok))ddStateEvent("system-handle",id,ok,h&&*h?(*h)->getID().mId.mFullId:~0u);return;
    }
    if((id>>16)==2&&ddMenuVoice(id))return;
    if((id>>16)==2&&ddAuthoredSeReady()){ddSeRequested(id,0,nullptr);return;}
    if((id>=0x2005c&&id<=0x20067)||id==0x40005||(id>>16)==1){
        if(eventCue(id,true))return;
    }
    if((id>>16)==2&&isWaveLoaded(STREAM1)){
        unsigned frames=renderCue(id&65535,sets[1]);
        if(frames){ddPlaySystemPCM(id,cueMix,frames,32000,4096,0);return;}
        ddSeRequested(id,0,nullptr);
    }
    if(id==0x30334)ddSeRequested(id,0,nullptr);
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
#include "special_engine.inc"
// Index, never recreate, a retail sample. Selection has two namespaces:
// bnk's header +8 is the JAS bank/program number; the BAA command argument
// names its WSYS. Do not use the race Voice_0.aw as a substitute for bank 7.
struct DeepAward { RaceSample sample; char path[128]; };
static DeepAward ddAwards[20];static unsigned ddAwardsMask;
static unsigned ddAwardIndex(unsigned id){unsigned i=id-0x30000;return i<820&&(i%41)==37?i/41:20;}
static const DeepAward *ddAward(unsigned id){unsigned i=ddAwardIndex(id);return i<20&&(__atomic_load_n(&ddAwardsMask,__ATOMIC_ACQUIRE)&(1u<<i))?ddAwards+i:nullptr;}
static bool ddAwardGate(EngineView sc,unsigned id,unsigned &program,unsigned &key,unsigned &velocity){
    if(!sc.has(0,12)||sc.u(0,2)!=0x5343||sc.u(2,2)<=3||sc.u(4,4)>sc.n)return false;
    unsigned g=sc.u(8+4*3,4),idx=id&0xffff;
    if(!sc.has(g,4)||idx>=sc.u(g,4)||!sc.has(g,8+4*idx))return false;
    unsigned pc=sc.u(g+4+4*idx,4),ret[8],depth=0,bank=~0u,prog=~0u;
    // Only a self-contained WAIT-UNTIL-SAMPLE-END gate followed by FINISH
    // is eligible for the wave adapter. CPUSYNC, child tracks, random choice,
    // authored waits, envelopes and multiple actions stay with the sequencer.
    bool attacked=false;
    for(unsigned i=0;i<96&&sc.has(pc,1);++i){
        unsigned op=sc.u(pc++,1);
        if(op==0xff){if(!attacked||depth)return false;program=(bank<<8)|prog;return true;}
        if(op==0xc7||op==0xc3){if(!sc.has(pc,3))return false;if(op==0xc3){if(depth==8)return false;ret[depth++]=pc+3;}pc=sc.u(pc,3);continue;}
        if(op==0xc5){if(!depth)return false;pc=ret[--depth];continue;}
        if(attacked)return false;
        if(op==0xe1){if(!sc.has(pc,2))return false;bank=sc.u(pc,1);prog=sc.u(pc+1,1);pc+=2;continue;}
        if(op==0xe2||op==0xe3){if(!sc.has(pc,1))return false;(op==0xe2?bank:prog)=sc.u(pc++,1);continue;}
        if(op>=128||!sc.has(pc,3)||sc.u(pc,1)!=0||!sc.u(pc+1,1)||sc.u(pc+1,1)>127||sc.u(pc+2,1)!=0||bank!=7||prog>=128)return false;
        key=op;velocity=sc.u(pc+1,1);pc+=3;attacked=true;
    }
    return false;
}
static bool ddAwardWave(EngineView ib,EngineView ws,unsigned id,unsigned prog,unsigned key,unsigned vel,DeepAward &out){
    if(!ib.tag(0,"IBNK")||ib.u(8,4)!=7||!ws.tag(0,"WSYS"))return false;
    unsigned inst=ib.u(36+4*(prog&255),4),v=0,r=0;float gain,pitch;
    if(ib.tag(inst,"PER2")){
        if(!ib.has(inst,140+4*key))return false;
        r=ib.u(inst+136+4*key,4);if(!ib.has(r,20)||!engRegion(ib,r+16,vel,v))return false;
        gain=ib.f(r);pitch=ib.f(r+4);
    }else if(ib.tag(inst,"INST")){
        if(!ib.has(inst,44)||!engRegion(ib,inst+40,key,r)||!ib.has(r,8)||!engRegion(ib,r+4,vel,v))return false;
        gain=ib.f(inst+8);pitch=ib.f(inst+12);
    }else return false;
    unsigned target=ib.u(v+4,4)&65535,win=ws.u(16,4),ct=ws.u(20,4);
    if(!ws.has(win,12)||!ws.has(ct,16))return false;
    unsigned groups=ws.u(win+4,4);
    if(!groups||groups>32||ws.u(ct+8,4)!=groups||!ws.has(win,8+groups*4)||!ws.has(ct,12+groups*4))return false;
    for(unsigned k=0;k<groups;k++){
        unsigned desc=ws.u(win+8+4*k,4),scene=ws.u(ct+12+4*k,4);
        if(!ws.has(desc,116)||!ws.has(scene,16))return false;
        unsigned ctrl=ws.u(scene+12,4);if(!ws.has(ctrl,8))return false;
        unsigned count=ws.u(ctrl+4,4);if(count!=ws.u(desc+112,4)||count>32768||!ws.has(ctrl,8+4*count)||!ws.has(desc,116+4*count))return false;
        for(unsigned j=0;j<count;j++){
            unsigned ref=ws.u(ctrl+8+4*j,4);if(!ws.has(ref,4))return false;
            if((ws.u(ref,4)&65535)!=target)continue;
            unsigned w=ws.u(desc+116+4*j,4);if(!ws.has(w,36))return false;
            unsigned codec=ws.u(w+1,1),endLoop=ws.u(w+16,4)?ws.u(w+24,4):0,n=endLoop?endLoop:ws.u(w+28,4),startLoop=endLoop?ws.u(w+20,4):0;
            if((codec!=0&&codec!=2)||(endLoop&&startLoop>=endLoop)||!n||n>262144||((codec==0?((n+15)/16)*9:n)>ws.u(w+12,4)))return false;
            unsigned end=0;for(;end<111&&ws.b[desc+end];end++){
                unsigned c=ws.b[desc+end];if(!(c>='a'&&c<='z')&&!(c>='A'&&c<='Z')&&!(c>='0'&&c<='9')&&c!='_'&&c!='.'&&c!='-')return false;
            }
            if(end<4||end>=111||__builtin_memcmp(ws.b+desc+end-3,".aw",3))return false;
            float rate=ws.f(w+4)*pitch*ib.f(v+12);
            if(ib.tag(inst,"INST"))rate*=__builtin_exp2f(((int)key-(int)ws.u(w+2,1))/12.f);
            float g=vel/127.f;float level=gain*ib.f(v+8)*g*g*4096.f;
            if(!(rate>=1000&&rate<=96000&&level>=0&&level<=65535))return false;
            out.sample={id,ws.u(w+8,4),n,codec,startLoop,endLoop,unsigned(rate+.5f),unsigned(level+.5f)};
            __builtin_memcpy(out.path,"AudioRes/Waves/",15);__builtin_memcpy(out.path+15,ws.b+desc,end);out.path[15+end]=0;return true;
        }
    }
    return false;
}
// Compile the reachable control-flow graph, not generated bank-7 PCM or a list
// guessed from note #1. Each child's branch is represented exactly once:
// finite-state loops never become an invented recording with a fixed duration.
enum {DD_AWAIT=1,DD_ASYNC=2,DD_ABRANCH=3,DD_AJUMP=4,DD_ABANK=5,DD_ANOTE=6,DD_AEND=7};
struct AwardNode {unsigned pc,prog,op,arg,go,alt;};
struct AwardProgram {AwardNode node[64];unsigned count;};
static AwardProgram ddAwardProg[20];
static DeepAward ddAwardSounds[192];
static unsigned ddAwardSoundCount,ddGraphMask,ddAwardFileReady;
static char ddAwardArcName[128];static unsigned ddAwardMaxByte;
static bool ddAWMidi(EngineView s,unsigned &p,unsigned &v){v=0;for(int j=0;j<4&&s.has(p,1);j++){unsigned a=s.u(p++,1);v=(v<<7)|(a&127);if(a<128)return true;}return false;}
static unsigned ddAwardNode(AwardProgram &p,unsigned pc,unsigned program){
    for(unsigned i=0;i<p.count;i++)if(p.node[i].pc==pc&&p.node[i].prog==program)return i;
    if(p.count>=64)return ~0u;unsigned slot=p.count++;p.node[slot]={pc,program,0,0,0,0};return slot;
}
static unsigned ddAWResolve(EngineView ib,EngineView ws,unsigned id,unsigned program,unsigned key,unsigned vel){
    DeepAward w{};if(!ddAwardWave(ib,ws,id,program,key,vel,w))return ~0u;
    for(unsigned i=0;i<ddAwardSoundCount;i++){auto &a=ddAwardSounds[i];
        if(!__builtin_memcmp(&a.sample.offset,&w.sample.offset,7*sizeof(unsigned))&&!__builtin_strcmp(a.path,w.path))return i;}
    if(ddAwardSoundCount>=192)return ~0u;
    if(!ddAwardArcName[0])__builtin_memcpy(ddAwardArcName,w.path,sizeof ddAwardArcName);
    if(__builtin_strcmp(ddAwardArcName,w.path))return ~0u;
    unsigned size=w.sample.codec==0?((w.sample.count+15)/16)*9:w.sample.count;
    if(w.sample.offset>~0u-size)return ~0u;unsigned end=w.sample.offset+size;if(end>ddAwardMaxByte)ddAwardMaxByte=end;
    ddAwardSounds[ddAwardSoundCount]=w;return ddAwardSoundCount++;
}
static bool ddBuildAward(AwardProgram &graph,EngineView sc,EngineView ib,EngineView ws,unsigned id){
    if(!sc.has(0,24)||sc.u(0,2)!=0x5343||sc.u(2,2)<=3||sc.u(4,4)>sc.n)return false;
    unsigned g=sc.u(20,4),i=id&65535;if(!sc.has(g,4)||i>=sc.u(g,4)||!sc.has(g,8+4*i))return false;
    unsigned parent=sc.u(g+4+4*i,4);
    if(!sc.has(parent,9)||sc.u(parent,1)!=0xc1||sc.u(parent+1,1)!=0||sc.u(parent+5,1)!=0xc7)return false;
    // The shared parent only waits for its child; validate every byte in that
    // particular routine instead of discarding a possible second sound part.
    unsigned idle=sc.u(parent+6,3);
    if(!sc.has(idle,18)||sc.u(idle,1)!=0xda||sc.u(idle+1,1)!=3||sc.u(idle+2,1)!=0x60||
       sc.u(idle+3,2)!=0||sc.u(idle+5,1)!=0xc8||sc.u(idle+6,1)!=1||sc.u(idle+7,3)!=idle+16||
       sc.u(idle+10,2)!=0xf001||sc.u(idle+12,1)!=0xc7||sc.u(idle+13,3)!=idle||sc.u(idle+16,1)!=0xff)return false;
    graph.count=0;ddAwardNode(graph,sc.u(parent+2,3),~0u);unsigned attacks=0;
    for(unsigned at=0;at<graph.count;at++){
        auto &node=graph.node[at];unsigned pc=node.pc,prog=node.prog;if(!sc.has(pc,1))return false;unsigned op=sc.u(pc++,1),next=pc;
        if(op==0xff){node.op=DD_AEND;continue;}
        if(op==0xf0){node.op=DD_AWAIT;if(!ddAWMidi(sc,pc,node.arg))return false;next=pc;}
        else if(op==0xf9){if(!sc.has(pc,2)||sc.u(pc,2)!=10)return false;node.op=DD_ASYNC;next=pc+2;}
        else if(op==0xc8){if(!sc.has(pc,4)||sc.u(pc,1)!=3)return false;node.op=DD_ABRANCH;node.alt=ddAwardNode(graph,sc.u(pc+1,3),prog);if(node.alt==~0u)return false;next=pc+4;}
        else if(op==0xc7){if(!sc.has(pc,3))return false;node.op=DD_AJUMP;next=sc.u(pc,3);}
        else if(op==0xe1){if(!sc.has(pc,2))return false;node.op=DD_ABANK;prog=sc.u(pc,2);if(prog>>8!=7)return false;node.arg=prog;next=pc+2;}
        else if(op<128){
            if(prog>>8!=7||!sc.has(pc,2)||sc.u(pc,1)!=0||!sc.u(pc+1,1)||sc.u(pc+1,1)>127)return false;
            unsigned vel=sc.u(pc+1,1);pc+=2;node.op=DD_ANOTE;
            if(!ddAWMidi(sc,pc,node.alt))return false;
            node.arg=ddAWResolve(ib,ws,id,prog,op,vel);if(node.arg==~0u)return false;next=pc;attacks++;
        }else return false;
        node.go=ddAwardNode(graph,next,prog);if(node.go==~0u)return false;
    }
    return attacks!=0;
}
struct AwardVm {unsigned node,wait,gate,reg,status;};
// Returns original metadata index, never an audio sample. Caller advances
// exactly one BMS tick and reports whether the previous attached note is done.
static __attribute__((noinline)) int ddAWTick(const AwardProgram &p,AwardVm &v,bool noteDone,unsigned sync){
    if(!v.status)return -1;
    if(v.wait){if(--v.wait)return -1;}else if(v.gate&&!noteDone)return -1;v.gate=0;
    for(unsigned budget=0;budget<128&&v.node<p.count;budget++){
        const auto &e=p.node[v.node];v.node=e.go;
        switch(e.op){
        case DD_AWAIT:if((v.wait=e.arg))return -1;break;
        case DD_ASYNC:v.reg=sync;break;
        case DD_ABRANCH:if(v.reg==1)v.node=e.alt;break;
        case DD_AJUMP:case DD_ABANK:break;
        case DD_ANOTE:v.wait=e.alt;v.gate=!e.alt;return int(e.arg);
        default:v.status=0;return -1;
        }
    }
    v.status=0;return -1; // corrupted or zero-time infinite program
}

extern "C" __attribute__((noinline)) int ddAdvanceAward(unsigned character,AwardVm *v,unsigned done,unsigned sync){return character>=20||!(ddGraphMask&(1u<<character))?-1:ddAWTick(ddAwardProg[character],*v,done,sync);}

static __attribute__((noinline)) void ddLoadAwardSamples(const unsigned char *b,unsigned n){
    EngineView root{b,n},dyn{},sc{};unsigned indices[32]{},sizes[32]{},mask=0;
    auto collect=[&](const DdBaaRow &r){if(r.tag==ddAudioTag("baac"))dyn=root.at(r.begin,r.end-r.begin);else if(r.tag==ddAudioTag("bsc "))sc=root.at(r.begin,r.end-r.begin);
        else if(r.tag==ddAudioTag("ws  ")&&r.id<32){indices[r.id]=r.begin;sizes[r.id]=r.end-r.begin;}};
    if(!ddBaaEach(b,n,collect)||!sc.n||!dyn.has(0,8))return;
    unsigned count=dyn.u(0,4);if(!count||count>32||!dyn.has(4,4*count))return;
    EngineView bank{},ws{};unsigned matches=0;
    for(unsigned i=0;i<count;i++){
        unsigned from=dyn.u(4+i*4,4),to=i+1<count?dyn.u(8+i*4,4):dyn.n;
        if(to<=from||from<4+4*count||to>dyn.n)return;
        auto sub=dyn.at(from,to-from);EngineView ib{},local[32]{};unsigned set=~0u;bool inList=false;
        bool ok=ddBaaEach(sub.b,sub.n,[&](const DdBaaRow&r){
            if(r.tag==ddAudioTag("bl_<"))inList=true;if(r.tag==ddAudioTag(">_bl"))inList=false;
            if(!inList&&r.tag==ddAudioTag("bnk ")&&sub.u(r.begin+8,4)==7){ib=sub.at(r.begin,r.end-r.begin);set=r.id;matches++;}
            if(r.tag==ddAudioTag("ws  ")&&r.id<32)local[r.id]=sub.at(r.begin,r.end-r.begin);
        });
        if(!ok)return;
        if(ib.n&&set<32){bank=ib;ws=local[set].n?local[set]:root.at(indices[set],sizes[set]);}
    }
    if(matches!=1||!bank.n||!ws.n)return;
    for(unsigned i=0;i<20;i++){
        unsigned id=0x30000+41*i+37,prog=0,key=0,vel=0;DeepAward row{};
        if(ddBuildAward(ddAwardProg[i],sc,bank,ws,id))ddGraphMask|=1u<<i;
        if(ddAwardGate(sc,id,prog,key,vel)&&ddAwardWave(bank,ws,id,prog,key,vel,row)){ddAwards[i]=row;mask|=1u<<i;}
    }
    u8 check=0;ddAwardFileReady=ddGraphMask&&ddAwardMaxByte&&ddReadAsset(ddAwardArcName,&check,ddAwardMaxByte-1,1)==1;
    __atomic_store_n(&ddAwardsMask,mask,__ATOMIC_RELEASE);
}

// Finite authored HUD effects only. Treat commands that would change tempo,
// choose a register-dependent path, start another part or modulate an
// undocumented parameter as unsupported, instead of playing only a prefix.
static constexpr unsigned ddHudIds[]={0x23,0x36,0x37,0x38,0x39,0x3a,0x3b,0x3c,0x3d,0x3e,0x3f,0x40,0x41,0x42,0x43,0x5f,0x60,0x61,0x62,0x63,0x64};
static CueNote ddHudNotes[768];static unsigned ddHudUsed,ddHudBegin[21],ddHudCount[21],ddHudOK;
struct DdHudEnvelope {unsigned short length[12],volume[12];unsigned char count;};
static DdHudEnvelope ddEnv[16];static unsigned ddNEnv;static signed char ddEnvID[768];
static bool ddHudEnvelope(const CueNote *note,float t,float &out){
    unsigned long long addr=(unsigned long long)note,base=(unsigned long long)ddHudNotes;
    if(addr<base||addr>=base+sizeof ddHudNotes)return false;int id=ddEnvID[(addr-base)/sizeof(CueNote)];
    if(id<0||unsigned(id)>=ddNEnv)return false;const auto &e=ddEnv[id];float f=0;
    for(unsigned i=0;i<e.count;i++){float next=e.volume[i]/32768.f,dt=e.length[i];if(dt&&t<dt){out=f+(next-f)*(t/dt);return true;}f=next;t-=dt;}
    out=f;return true;
}
static int ddLoadEnvelope(EngineView s,unsigned p){
    DdHudEnvelope v{};for(unsigned i=0;i<=12;++i){if(!s.has(p,6))return -1;unsigned mode=s.u(p,2);
        if(mode==14||mode==15){if(!i)return -1;v.count=i;for(unsigned j=0;j<ddNEnv;j++)if(!__builtin_memcmp(&ddEnv[j],&v,sizeof v))return j;
            if(ddNEnv>=16)return -1;ddEnv[ddNEnv]=v;return ddNEnv++;}
        if(mode||i==12||s.u(p+4,2)>32767)return -1;v.length[i]=s.u(p+2,2);v.volume[i]=s.u(p+4,2);p+=6;
    }return -1;
}
static bool ddHudWave(EngineView ib,EngineView ws,unsigned program,unsigned key,unsigned to,unsigned vel,CueNote& note){
    if(ib.u(8,4)!=(program>>8)||(program&255)>=128)return false;
    unsigned inst=ib.u(36+4*(program&255),4),v=0,r=0;float gain,pitch;
    bool drum=ib.tag(inst,"PER2");
    if(drum){
        if(!ib.has(inst,140+4*key))return false;r=ib.u(inst+136+4*key,4);if(!ib.has(r,20)||!engRegion(ib,r+16,vel,v))return false;gain=ib.f(r);pitch=ib.f(r+4);
    }else if(ib.tag(inst,"INST")){
        if(!ib.has(inst,44)||!engRegion(ib,inst+40,key,r)||!ib.has(r,8)||!engRegion(ib,r+4,vel,v))return false;gain=ib.f(inst+8);pitch=ib.f(inst+12);
    }else return false;
    unsigned target=ib.u(v+4,4)&65535,win=ws.u(16,4),ct=ws.u(20,4);
    if(!ws.has(win,12)||!ws.has(ct,16)||ws.u(win+4,4)!=1||ws.u(ct+8,4)!=1)return false;
    unsigned desc=ws.u(win+8,4),scene=ws.u(ct+12,4);if(!ws.has(desc,116)||!ws.has(scene,16)||!ws.has(desc,10)||__builtin_memcmp(ws.b+desc,"se00_0.aw",10))return false;
    unsigned ctrl=ws.u(scene+12,4);if(!ws.has(ctrl,8))return false;unsigned count=ws.u(ctrl+4,4);
    if(!count||count!=ws.u(desc+112,4)||count>32768||!ws.has(ctrl,8+4*count)||!ws.has(desc,116+4*count))return false;
    for(unsigned j=0;j<count;j++){
        unsigned ref=ws.u(ctrl+8+4*j,4);if(!ws.has(ref,4))return false;if((ws.u(ref,4)&65535)!=target)continue;
        unsigned w=ws.u(desc+116+4*j,4);if(!ws.has(w,36)||ws.u(w+1,1)!=0)return false;
        note.end=ws.u(w+16,4)?ws.u(w+24,4):0;note.loop=note.end?ws.u(w+20,4):0;note.count=note.end?note.end:ws.u(w+28,4);
        note.offset=ws.u(w+8,4);note.bytes=ws.u(w+12,4);
        if(!note.count||note.count>89728||(note.end&&note.loop>=note.end)||((note.count+15)/16)*9>note.bytes)return false;
        float rate=ws.f(w+4)*pitch*ib.f(v+12);
        if(!drum)rate*=__builtin_exp2f(((int)key-(int)ws.u(w+2,1))/12.f);
        float final=rate*__builtin_exp2f(((int)to-(int)key)/12.f),level=gain*ib.f(v+8)*4096.f;
        if(!(rate>=1000&&rate<=1000000&&final>=1000&&final<=1000000&&level>=0&&level<=65535))return false;
        note.rate=unsigned(rate+.5f);note.target=unsigned(final+.5f);note.gain=unsigned(level+.5f);return true;
    }return false;
}
static bool ddHudMidi(EngineView s,unsigned &p,unsigned &v){
    v=0;for(unsigned i=0;i<4&&s.has(p,1);i++){unsigned b=s.u(p++,1);v=(v<<7)|(b&127);if(b<128)return true;}return false;
}
static bool ddHudTrack(EngineView s,EngineView ib,EngineView ws,unsigned pc,unsigned id,unsigned &free){
    int osc=-1;unsigned tick=0,prog=~0u,previous=60,vol=127,env[5]={0,0,0,32767,0},stack[8],depth=0;
    for(unsigned i=0;i<512&&s.has(pc,1);i++){
        unsigned op=s.u(pc++,1),n=0;
        if(op==0xff)return depth==0;
        if(op==0xc3||op==0xc7){if(!s.has(pc,3))return false;if(op==0xc3){if(depth==8)return false;stack[depth++]=pc+3;}pc=s.u(pc,3);continue;}
        if(op==0xc5){if(!depth)return false;pc=stack[--depth];continue;}
        if(op==0xf0){if(!ddHudMidi(s,pc,n)||n>600-tick)return false;tick+=n;continue;}
        if(op==0xe1){if(!s.has(pc,2))return false;prog=s.u(pc,2);pc+=2;continue;}
        if(op==0xe8){if(!s.has(pc,4)||s.u(pc,1)!=0||(osc=ddLoadEnvelope(s,s.u(pc+1,3)))<0)return false;pc+=4;continue;}
        if(op==0xe9){osc=-1;if(!s.has(pc,10))return false;for(int j=0;j<5;j++){env[j]=s.u(pc,2);pc+=2;}continue;}
        if(op==0xb4){if(!s.has(pc,1))return false;previous=s.u(pc++,1);if(previous>127)return false;continue;}
        if(op==0xb8||op==0xb9){unsigned bytes=op==0xb8?1:2;if(!s.has(pc,1+bytes)||s.u(pc++,1)!=0)return false;vol=s.u(pc,bytes)>>(bytes==2?8:0);pc+=bytes;if(vol>127)return false;continue;}
        if(op==0xba){if(!s.has(pc,4)||s.u(pc,1)||s.u(pc+2,2))return false;vol=s.u(pc+1,1);pc+=4;if(vol>127)return false;continue;}
        if(op>=128||!s.has(pc,2)||free>=768)return false;
        unsigned flags=s.u(pc++,1),vel=s.u(pc++,1);
        if((flags&~128u)||!vel||vel>127||!ddHudMidi(s,pc,n))return false;
        CueNote c{};c.id=id;c.tick=tick;c.volume=vol;c.velocity=vel;c.attack=env[0];c.hold=env[1];c.decay=env[2];c.sustain=env[3];c.release=env[4];
        if(!ddHudWave(ib,ws,prog,(flags&128)?previous:op,op,vel,c))return false;previous=op;
        if(!n){if(c.end)return false; // cannot invent an end for indefinite hardware loops.
            double mean=c.rate==c.target?c.rate:(double(c.target)-c.rate)/__builtin_log(double(c.target)/c.rate);
            n=unsigned(__builtin_ceil(c.count*96./mean));}
        if(!n||n>600-tick)return false;c.gate=n;ddEnvID[free]=osc;ddHudNotes[free++]=c;tick+=n;
    }return false;
}
static bool ddHudSequence(EngineView s,EngineView ib,EngineView ws,unsigned id,unsigned &offset){
    if(!s.has(0,20)||s.u(0,2)!=0x5343||s.u(2,2)<=2||s.u(4,4)>s.n)return false;
    unsigned g=s.u(16,4);if(!s.has(g,4)||id>=s.u(g,4)||!s.has(g,8+4*id))return false;
    unsigned pc=s.u(g+4+4*id,4);if(!s.has(pc,1))return false;
    unsigned old=offset,mask=0;
    if(s.u(pc,1)!=0xc1){if(!ddHudTrack(s,ib,ws,pc,id,offset)){offset=old;return false;}return offset>old;}
    while(s.has(pc,5)&&s.u(pc,1)==0xc1){
        unsigned channel=s.u(pc+1,1);if(channel>=16||(mask&(1u<<channel))||!ddHudTrack(s,ib,ws,s.u(pc+2,3),id,offset)){offset=old;return false;}
        mask|=1u<<channel;pc+=5;
    }
    // Validate the parent as well; a bank match is not proof of complete audio.
    if(s.has(pc,4)&&s.u(pc,1)==0xc7){unsigned idle=s.u(pc+1,3);
        if(!s.has(idle,17)||s.u(idle,1)!=0xda||s.u(idle+1,4)!=0x03600000||s.u(idle+5,2)!=0xc801||s.u(idle+7,3)!=idle+16||
           s.u(idle+10,2)!=0xf001||s.u(idle+12,1)!=0xc7||s.u(idle+13,3)!=idle||s.u(idle+16,1)!=0xff){offset=old;return false;}pc=idle+16;
    }
    while(s.has(pc,1)&&s.u(pc,1)==0xf0){unsigned wait;pc++;if(!ddHudMidi(s,pc,wait)){offset=old;return false;}}
    if(!s.has(pc,1)||s.u(pc,1)!=0xff){offset=old;return false;}
    return offset>old;
}
static void ddLoadHudCues(const unsigned char *b,unsigned n){
    EngineView root{b,n},sc{},ib{},ws{};unsigned used=0,mask=0;
    if(!ddBaaEach(b,n,[&](const DdBaaRow &r){
        if(r.tag==ddAudioTag("bsc "))sc=root.at(r.begin,r.end-r.begin);
        if(r.tag==ddAudioTag("ws  ")&&r.id==1)ws=root.at(r.begin,r.end-r.begin);
        if(r.tag==ddAudioTag("bnk ")&&r.id==1&&root.u(r.begin+8,4)==0)ib=root.at(r.begin,r.end-r.begin);
    })||!sc.n||!ib.n||!ws.n)return;
    for(unsigned i=0;i<21;i++){
        unsigned begin=used;
        if(ddHudSequence(sc,ib,ws,ddHudIds[i],used)){mask|=1u<<i;ddHudBegin[i]=begin;ddHudCount[i]=used-begin;}
    }
    ddHudUsed=used;__atomic_store_n(&ddHudOK,mask,__ATOMIC_RELEASE);
}

static unsigned renderCue(unsigned id,const Set &set){
    unsigned mid=id>>16==2?id&65535:id;
    unsigned mask=__atomic_load_n(&ddHudOK,__ATOMIC_ACQUIRE);
    for(unsigned i=0;mask&&i<21;i++)if((mask&(1u<<i))&&mid==ddHudIds[i])return renderCuePart(mid,set,ddHudNotes+ddHudBegin[i],ddHudCount[i]);
    return renderCuePart(id,set,cueNotes,sizeof(cueNotes)/sizeof(*cueNotes));
}
extern "C" __attribute__((noinline,used)) void ddAudioCoverage(unsigned *v){
    if(!v)return;v[0]=ddNativeSequenceSource.size();v[1]=__atomic_load_n(&ddAwardsMask,__ATOMIC_ACQUIRE);
    v[2]=__atomic_load_n(&ddHudOK,__ATOMIC_ACQUIRE);v[3]=ddHudUsed;
}
// Original SC-based one-shot/level fallback for previously silent world and
// menu requests. Never replace an authored race/selection/award voice bank
// with the bank-0 SFX provider. Short-lived observers keep levels alive only
// while the actor sends them; the original JAI category budgets arbitrate.
static JAUSeqDataMgr_SeqCollection ddSeCollection;
struct DeepSeSource {unsigned owner=0,id=0;JAISoundHandle handle;};
static DeepSeSource ddLevelOwners[32];
static bool ddLogoBankReady;static bool ddSeReady;extern "C" unsigned ddAuthoredSeReady(){return ddSeReady;}static const void* ddOriginalSCBase;static unsigned ddOriginalSCSize;
static bool ddInstallEffectSource(JKRSolidHeap*h,const u8*b,unsigned n){
    if(ddSeReady)return true;EngineView s{};EngineView root{b,n};
    if(!ddBaaEach(b,n,[&](const DdBaaRow&r){if(r.tag==ddAudioTag("bsc "))s=root.at(r.begin,r.end-r.begin);})||!s.n||s.n>131072||s.u(0,2)!=0x5343)return false;
    if(h->getFreeSize()<s.n+0x18000)return false;auto data=h->alloc(s.n,32);if(!data)return false;__builtin_memcpy(data,s.b,s.n);
    ddSeCollection.init(data);ddOriginalSCBase=data;ddOriginalSCSize=s.n;if(!ddSeCollection.isValid())return false;
    JASPoolAllocObject<JAISe>::newMemPool(100);JASPoolAllocObject<JAUDopplerAudible<4>>::newMemPool(102);
    auto mgr=JAISeMgr::getInstance();if(!mgr||mgr->getSeqDataMgr())return false;
    mgr->setSeqDataMgr(&ddSeCollection);JAISeCategoryArrangement a{};
    for(unsigned i=0;i<5;i++){a.mItems[i].mMaxActiveSe=(i==2||i==3)?4:8;a.mItems[i].mMaxInactiveSe=(i==2||i==3)?16:12;}
    mgr->setCategoryArrangement(a);ddSeReady=true;return true;
}
static bool ddHasSeAudio(){auto m=JAISeMgr::getInstance();return ddSeReady&&m&&m->isActive();}
static void ddEffectFramework(){auto m=JAISeMgr::getInstance();if(ddSeReady&&m&&m->isActive()){m->calc();m->mixOut();}}
static bool ddSeRequested(unsigned id,unsigned owner,const JGeometry::TVec3f *pos){
    unsigned cat=id>>16;if(!ddSeReady||!(cat==2||cat==4||(id==0x30334&&ddLogoBankReady)))return false;
    auto game=GameAudio::Main::getAudio();auto t=game?game->getSoundTable():nullptr;auto manager=game?game->getCustomMgr():nullptr;
    if(!t||!manager)return false;JAISeqData found(nullptr,0);
    if(ddSeCollection.getSeqData(JAISoundID(id),&found)!=JAI_ASYNC_RESULT_OK)return false;
    auto mgr=JAISeMgr::getInstance();if(!mgr)return false;
    bool level=t->getLevelFlag(JAISoundID(id));DeepSeSource*free=nullptr;
    for(auto &k:ddLevelOwners){
        if(k.handle.isSoundAttached()){
            if((level||!owner)&&k.id==id&&k.owner==owner)return manager->startSound(JAISoundID(id),&k.handle,pos);
        }else if(!free)free=&k;
    }
    if(!free)return false;
    if(!manager->startSound(JAISoundID(id),&free->handle,pos))return false;
    free->owner=owner;free->id=id;return true;
}
static void ddEndSe(unsigned id){for(auto &q:ddLevelOwners)if(q.id==id&&q.handle.isSoundAttached())q.handle->stop();}

// JAS expects native s16 triples. Scores and SC are immutable big-endian
// source files. Cache only real table entries; an unregistered source/offset
// is never cast or treated as a newly-authored envelope.
static struct {const void* key;JASOscillator::Point* data;} ddOscCache[96];
static JASOscillator::Point ddOscPoints[1024];static unsigned ddOscUsed,ddOscNext;
extern "C" const void *ddJasAuthoredEnvelope(const void *base,unsigned pos){
    unsigned n=base==ddOriginalSCBase?ddOriginalSCSize:ddNativeSequenceSource.length(base);
    if(!base||pos>=n)return nullptr;auto key=(const u8*)base+pos;
    for(unsigned i=0;i<ddOscNext;i++)if(ddOscCache[i].key==key)return ddOscCache[i].data;
    if(ddOscNext>=96)return nullptr;EngineView src{(const u8*)base,n};unsigned k=0;
    while(k<256&&src.has(pos+6*k,6)){unsigned mode=src.u(pos+6*k,2);++k;if(mode>=13&&mode<=15)break;if(mode>3)return nullptr;}
    if(!k||!src.has(pos,6*k)||src.u(pos+6*k-6,2)<13||ddOscUsed+k>1024)return nullptr;
    auto dst=ddOscPoints+ddOscUsed;
    for(unsigned j=0;j<k;j++){s16 vals[3];for(unsigned i=0;i<3;i++)vals[i]=(s16)src.u(pos+6*j+2*i,2);__builtin_memcpy(dst+j,vals,6);}
    ddOscCache[ddOscNext++]={key,dst};ddOscUsed+=k;return dst;
}
// Convert an authorized on-disc IBNK to a temporary, aligned native-endian
// buffer, then let the original JASBNKParser construct the retail instruments.
// No patch to the source bank and no manufactured bank/oscillator/wave.
static bool ddSwapScoreBank(EngineView src,u8*dst,unsigned bankID){
    if(!dst||!src.tag(0,"IBNK")||src.u(8,4)!=bankID||!src.has(0x3b4,12*4))return false;
    __builtin_memcpy(dst,src.b,src.n);
    auto w=[&](unsigned p){u32 x=src.u(p,4);__builtin_memcpy(dst+p,&x,4);return unsigned(x);};
    auto h=[&](unsigned p){u16 x=src.u(p,2);__builtin_memcpy(dst+p,&x,2);return unsigned(x);};
    auto point=[&](unsigned p){
        if(!p)return true;
        for(int i=0;i<256&&src.has(p,6);++i,p+=6){unsigned mode=h(p);h(p+2);h(p+4);if(mode>=13&&mode<=15)return true;if(mode>3)return false;}
        return false;
    };
    auto vels=[&](unsigned p){
        if(!src.has(p,4))return false;unsigned count=w(p);if(!count||count>128||!src.has(p+4,count*4))return false;
        for(unsigned i=0;i<count;i++){unsigned off=w(p+4+i*4);if(!off||!src.has(off,16))return false;w(off+4);w(off+8);w(off+12);}return true;
    };
    auto effect=[&](unsigned p){if(!p)return true;if(!src.has(p,12))return false;w(p+4);w(p+8);return true;};
    w(0);w(4);w(8);w(32);
    for(unsigned i=0;i<128;i++){
        unsigned p=w(36+4*i);if(!p)continue;
        if(!src.tag(p,"INST")||!src.has(p,44))return false;w(p);w(p+8);w(p+12);
        for(unsigned j=0;j<2;j++){
            unsigned q=w(p+16+4*j);if(q){if(!src.has(q,24))return false;w(q+4);if(!point(w(q+8))||!point(w(q+12)))return false;w(q+16);w(q+20);}
            if(!effect(w(p+24+4*j))||!effect(w(p+32+4*j)))return false;
        }
        unsigned n=w(p+40);if(!n||n>128||!src.has(p+44,4*n))return false;
        for(unsigned j=0;j<n;j++){unsigned k=w(p+44+4*j);if(!k||!src.has(k,8)||!vels(k+4))return false;}
    }
    for(unsigned i=0;i<12;i++){
        unsigned p=w(0x3b4+4*i);if(!p)continue;
        if(!src.tag(p,"PER2")||!src.has(p,0x408))return false;w(p);
        for(unsigned j=0;j<128;j++){unsigned k=w(p+136+4*j);h(p+0x308+j*2);if(!k)continue;
            if(!src.has(k,20))return false;w(k);w(k+4);if(!effect(w(k+8))||!effect(w(k+12))||!vels(k+16))return false;}
    }return true;
}
class DeepBgmWaves final:public JASWaveBank{
    class Handle final:public JASWaveHandle {public:JASWaveInfo info;unsigned address=0;
        const JASWaveInfo *getWaveInfo()const override{return &info;}int getWavePtr()const override{return address;}};
    Handle *waves=nullptr;unsigned count=0;int index[512];
public:
    bool bind(JKRSolidHeap *heap,EngineView ws,unsigned base,unsigned size,const char*file,const u32 *ready=nullptr){
        if(!ws.tag(0,"WSYS")||!size||!base)return false;unsigned win=ws.u(16,4),ct=ws.u(20,4);
        if(!ws.has(win,12)||!ws.has(ct,16)||ws.u(win+4,4)!=1||ws.u(ct+8,4)!=1)return false;
        unsigned d=ws.u(win+8,4),scene=ws.u(ct+12,4);if(!ws.has(d,116)||!ws.has(scene,16)||__builtin_memcmp(ws.b+d,file,__builtin_strlen(file)+1))return false;
        unsigned ctrl=ws.u(scene+12,4);if(!ws.has(ctrl,8))return false;unsigned n=ws.u(ctrl+4,4);
        if(!n||n>512||ws.u(d+112,4)!=n||!ws.has(d+116,4*n)||!ws.has(ctrl+8,4*n))return false;
        for(auto&k:index)k=-1;waves=new(heap,4)Handle[n];if(!waves)return false;
        for(unsigned i=0;i<n;++i){
            unsigned w=ws.u(d+116+4*i,4),c=ws.u(ctrl+8+4*i,4);
            if(!ws.has(w,36)||!ws.has(c,4))return false;unsigned id=ws.u(c,4)&65535,off=ws.u(w+8,4),len=ws.u(w+12,4);
            if(id>=512||index[id]>=0||off>=size||len>size-off)return false;index[id]=i;
            auto &z=waves[i];auto &v=z.info;z.address=base+off;if(ready)v._24=ready;v._00=ws.u(w+1,1);v._01=ws.u(w+2,1);v._04=ws.f(w+4);v._08=off;v._0c=len;
            v._10=ws.u(w+16,4);v._14=ws.u(w+20,4);v._18=ws.u(w+24,4);v._1c=ws.u(w+28,4);v._20=ws.u(w+32,2);v._22=ws.u(w+34,2);
        }count=n;return true;
    }
    JASWaveHandle*getWaveHandle(u32 id)const override{return count&&id<512&&index[id]>=0?waves+index[id]:nullptr;}
    JASWaveArc*getWaveArc(u32) override{return nullptr;}u32 getArcCount()const override{return 1;}
};
// Only one dynamic WSYS-3 bank is resident in the GameCube ARAM tail at a
// time (selection or race). Game-facing addresses stay offsets, not ARM
// pointers. An old channel's real JASWaveInfo availability flag is cleared
// before its bytes can be reused, matching JASChannel's disposal check.
struct DynamicVoiceBank {DeepBgmWaves waves; JASBank *bank=nullptr;const char*file=nullptr;u32 live=0,bytes=0;};
static DynamicVoiceBank ddDynamicVoice[3];static u8 *ddDynamicAddr;static unsigned ddDynamicRoom;static int ddDynamicKind=-1;
static void ddInstallRaceVoiceBanks(JKRSolidHeap*h,const u8*b,unsigned n,u32 address,unsigned room){
    EngineView root{b,n},dyn{};if(!ddSeReady||!address||!room||!ddBaaEach(b,n,[&](const DdBaaRow&r){if(r.tag==ddAudioTag("baac"))dyn=root.at(r.begin,r.end-r.begin);})||!dyn.has(0,12))return;
    unsigned sections=dyn.u(0,4);if(sections<2||sections>32||!dyn.has(4,4*sections))return;
    auto table=JASGlobalInstance<JASDefaultBankTable>::getInstance();if(!table)return;
    ddDynamicAddr=(u8*)ddAramMap(address,room);ddDynamicRoom=room;if(!ddDynamicAddr)return;
    for(unsigned kind=0;kind<3;kind++){
        unsigned want=kind==2?7:kind==1?2:6;const char *file=kind==2?"CommendationVoice_0.aw":kind==1?"Voice_0.aw":"SelectVoice_0.aw";
        EngineView ib{},ws{};unsigned matches=0;
        for(unsigned i=0;i<sections;i++){
            unsigned a=dyn.u(4+4*i,4),end=i+1<sections?dyn.u(8+4*i,4):dyn.n;if(a>=end||end>dyn.n)return;auto sub=dyn.at(a,end-a);EngineView layer{},w{};
            if(!ddBaaEach(sub.b,sub.n,[&](const DdBaaRow&r){if(r.tag==ddAudioTag("bnk ")&&r.id==3&&sub.u(r.begin+8,4)==want){matches++;layer=sub.at(r.begin,r.end-r.begin);}
                if(r.tag==ddAudioTag("ws  ")&&r.id==3)w=sub.at(r.begin,r.end-r.begin);}))return;
            if(layer.n){ib=layer;ws=w;}
        }
        if(matches!=1||!ib.n||!ws.n||ib.n>131072||h->getFreeSize()<0x10000)continue;
        auto d=ws.u(ws.u(16,4)+8,4);if(!ws.has(d,116)||__builtin_memcmp(ws.b+d,file,__builtin_strlen(file)+1))continue;
        unsigned count=ws.u(d+112,4),needed=0;if(count>512||!ws.has(d+116,4*count))continue;
        bool bad=false;for(unsigned j=0;j<count;j++){unsigned w=ws.u(d+116+4*j,4),off=ws.u(w+8,4),len=ws.u(w+12,4);
            if(!ws.has(w,36)||!len||off>=room||len>room-off){bad=true;break;}if(off+len>needed)needed=off+len;}
        needed=(needed+31)&~31u;if(bad||!needed||needed>room)continue;
        auto &r=ddDynamicVoice[kind];auto copy=(u8*)malloc(ib.n);if(!copy)continue;
        bool ok=ddSwapScoreBank(ib,copy,want)&&r.waves.bind(h,ws,address,needed,file,&r.live);
        auto bank=ok?JASBNKParser::createBank(copy,h):nullptr;free(copy);if(!bank)continue;
        bank->assignWaveBank(&r.waves);r.bank=bank;r.file=kind==2?"AudioRes/Waves/CommendationVoice_0.aw":kind==1?"AudioRes/Waves/Voice_0.aw":"AudioRes/Waves/SelectVoice_0.aw";r.bytes=needed;table->registBank(want,bank);
    }
}
extern "C" __attribute__((noinline)) unsigned ddUseAuthoredVoiceBank(unsigned kind){
    if(kind>=3||!ddDynamicAddr)return 0;auto &bank=ddDynamicVoice[kind];if(!bank.bank||!bank.bytes||bank.bytes>ddDynamicRoom)return 0;
    if(int(kind)==ddDynamicKind&&bank.live)return 1;
    for(auto &other:ddDynamicVoice)other.live=0;ddDynamicKind=-1;
    if(ddReadAsset(bank.file,ddDynamicAddr,0,bank.bytes)!=long(bank.bytes))return 0;
    bank.live=1;ddDynamicKind=int(kind);return 1;
}
// 0x30334 is an authored SC program with TWO child tracks. Its two
// individual speech recordings live in WSYS 0, IBNK number 3, not bank 0.
static DeepBgmWaves ddIntroWaves;
static void ddInstallIntro(JKRSolidHeap*h,EngineView b,unsigned arRoot){
    if(ddLogoBankReady||!sets[0].bytes)return;EngineView ib{},ws{};
    auto t=JASGlobalInstance<JASDefaultBankTable>::getInstance();if(!t)return;
    if(!ddBaaEach(b.b,b.n,[&](const DdBaaRow&r){if(r.id!=0)return;
        if(r.tag==ddAudioTag("bnk ")&&b.u(r.begin+8,4)==3)ib=b.at(r.begin,r.end-r.begin);
        if(r.tag==ddAudioTag("ws  "))ws=b.at(r.begin,r.end-r.begin);
    })||!ib.n||ib.n>0x10000||!ws.n)return;
    auto c=(u8*)malloc(ib.n);if(!c)return;
    bool ok=ddSwapScoreBank(ib,c,3)&&ddIntroWaves.bind(h,ws,arRoot,sets[0].bytes,"NintendoLogoMario_0.aw");
    auto bank=ok?JASBNKParser::createBank(c,h):nullptr;free(c);if(!bank)return;
    bank->assignWaveBank(&ddIntroWaves);t->registBank(3,bank);ddLogoBankReady=true;
}
// Use original JASBNKParser, JAISeq/JASTrack scheduler and original JAS
// channel/envelope allocation, followed by the port's existing 64-voice DSP
// implementation. Only the already-resident bgm_0.aw is addressable.
static bool ddScoreReady,ddScoreRunning;
static DeepBgmWaves ddScoreWaves,ddEffectWaves;
extern "C" unsigned ddScoreIsReady(){return ddScoreReady;}
static __attribute__((noinline)) bool ddRegisterScoreBank(JKRSolidHeap*h,const u8 *raw,unsigned len,unsigned int base,unsigned size){
    if(ddScoreReady)return true;EngineView b{raw,len},ib{},ws{},ib0{},ws0{};auto table=JASGlobalInstance<JASDefaultBankTable>::getInstance();
    if(!h||!base||!size||!table||!ddNativeSequenceSource.size())return false;
    if(!ddBaaEach(raw,len,[&](const DdBaaRow&r){
        if(r.tag==ddAudioTag("bnk ")&&r.id==5&&b.u(r.begin+8,4)==5)ib=b.at(r.begin,r.end-r.begin);
        if(r.tag==ddAudioTag("bnk ")&&r.id==1&&b.u(r.begin+8,4)==0)ib0=b.at(r.begin,r.end-r.begin);
        if(r.tag==ddAudioTag("ws  ")&&r.id==1)ws0=b.at(r.begin,r.end-r.begin);
        if(r.tag==ddAudioTag("ws  ")&&r.id==5)ws=b.at(r.begin,r.end-r.begin);
    })||!ib.n||ib.n>131072||!ws.n||h->getFreeSize()<0x40000)return false;
    u8 *converted=(u8*)malloc(ib.n);if(!converted)return false;
    bool good=ddSwapScoreBank(ib,converted,5)&&ddScoreWaves.bind(h,ws,base,size,"bgm_0.aw");
    auto bank=good?JASBNKParser::createBank(converted,h):nullptr;free(converted);if(!bank)return false;
    bank->assignWaveBank(&ddScoreWaves);table->registBank(5,bank);
    if(!ib0.n||ib0.n>131072||!ws0.n||!sets[1].bytes)return false;
    auto c0=(u8*)malloc(ib0.n);if(!c0)return false;
    auto b0=base-(unsigned)(sets[GameAudio::Main::STREAM3].data-sets[1].data);
    ddBindShellBank132(b0);
    good=ddSwapScoreBank(ib0,c0,0)&&ddEffectWaves.bind(h,ws0,b0,sets[1].bytes,"se00_0.aw");
    auto bank0=good?JASBNKParser::createBank(c0,h):nullptr;free(c0);if(!bank0)return false;
    bank0->assignWaveBank(&ddEffectWaves);table->registBank(0,bank0);
    // Pools and DSP table are persistent; only active scores incur mixing.
    JASPoolAllocObject_MultiThreaded<JASTrack>::newMemPool(96);
    JASPoolAllocObject_MultiThreaded<JASTrack::TChannelMgr>::newMemPool(180);
    JASPoolAllocObject_MultiThreaded<JASChannel>::newMemPool(72);
    JASPoolAllocObject<JAISeq>::newMemPool(3);
    JASPoolAllocObject<JAISoundChild>::newMemPool(18);
    JASChannel::initBankDisposeMsgQueue();
    JASDSPChannel::initAll();
    ddInstallEffectSource(h,raw,len);if(auto ar=JKRAram::getManager())ddInstallIntro(h,b,ar->getAudioMemory());
    if(auto ar=JKRAram::getManager()){unsigned first=ar->getAudioMemory(),used=(base-first)+size,max=ar->getAudioMemSize();
        if(used<max)ddInstallRaceVoiceBanks(h,raw,len,first+used,max-used);}
    ddScoreReady=true;return true;
}
extern "C" void ddScoreFramework(){
    if(!ddScoreReady)return;auto seq=JASGlobalInstance<JAISeqMgr>::getInstance();
    ddEffectFramework();if(!seq||!seq->isActive()){bool tail=ddHasSeAudio();if(tail){ddScoreRunning=true;return;}tail=false;if(ddScoreRunning)for(unsigned i=0;i<64;i++){auto ch=JASDsp::getDSPHandle(i);tail|=ch&&ch->mIsActive&&!ch->mIsFinished;}ddScoreRunning=tail;return;}
    seq->calc();seq->mixOut();ddScoreRunning=seq->isActive()||ddHasSeAudio();
}
extern "C" int ddOriginalScoreActive(){return ddScoreRunning;}
extern "C" void ddDspManualScoreRelease(int);
extern "C" unsigned ddRenderScoreBlock(s16* stereo,unsigned frames){
    if(!ddScoreReady||!ddScoreRunning||!stereo||frames%80||frames>1600)return 0;
    ddDspManualScoreRelease(1);
    for(unsigned k=0;k<frames;k+=80){
        s16 l[80],r[80];JASDsp::syncFrame(1,(u32)l,(u32)r);
        JASPortCmd::execAllCommand();JASDriver::DSPSyncCallback();
        JASChannel::receiveBankDisposeMsg();JASDSPChannel::updateAll();
        JASDriver::subframeCallback();JASLfo::updateFreeRun(32028.5f/JASDriver::getDacRate());
        // updateAll releases the actual DSP in four groups of sixteen.
        for(unsigned i=0;i<80;i++){stereo[2*(k+i)]=l[i];stereo[2*(k+i)+1]=r[i];}
    }
    ddDspManualScoreRelease(0);
    return frames;
}
constexpr RaceSample samplesByID[]={
#include "race_samples.inc"
};
extern "C" int ddRaceWave(unsigned,unsigned,const s16 *,unsigned,unsigned,unsigned,unsigned);
static unsigned motorID=~0u,roadID[3],roadTime[3];

static unsigned soundTick,lastRoll=~1u;
static u8 speech[75200];
static const RaceSample *lookup(unsigned id){
    if(auto award=ddAward(id))return &award->sample;
    unsigned extra=id>=16&&id<20?id-16:id>=36&&id<40?id-32:8;
    if(extra<8)return __atomic_load_n(&engineExtraPublished,__ATOMIC_ACQUIRE)&&engineExtras[extra].count?&engineExtras[extra]:nullptr;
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
        if(auto award=ddAward(id))file=award->path;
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
    if((next.id-0x40001u)<3)ddShellCount122(next.id,4,1);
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
            unsigned loop=(next.id-0x40001u<3u&&n==26666)?20000:n;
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
// Two direct voices follow listener gain. Compare each owner once, using
// its current request in preference to its previous mix. Keep incumbents
// on ties. Overflow stays on the original ObjectSoundMgr/JAI path.
static bool ddShellSlotsFull(unsigned source,unsigned gain){
    unsigned better=0;
    for(unsigned i=0;i<4;++i){
        const auto &q=i<2?queued[i]:current[i-2];
        if(!q.source || q.id-0x40001u>=3u || q.source==source)continue;
        if(i>=2&&(queued[0].source==q.source||queued[1].source==q.source))continue;
        if(q.gain>=gain && ++better==2)return true;
    }
    return false;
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
static bool ddActorCoeffs(unsigned,unsigned,float,float,float,float&,float&);
extern "C" bool ddObjectCue(unsigned id,float x,float y,float z,unsigned source){
    if((id-0x40001u)<3)ddShellCount122(id,3,1);
    if(ddAuthoredSeReady()&&(id==0x40057||id==0x40074)){JGeometry::TVec3f p{x,y,z};return ddSeRequested(id,source,&p);}
    if(!haveListener||(id>>16)!=4||!(__atomic_load_n(&loaded,__ATOMIC_ACQUIRE)&2))return false;
    bool supported=false;
    for(auto &note:cueNotes)if(note.id==id){supported=true;break;}
    if(!supported)return false;
    // Only the three ordinary rolling-shell loops: their PAL BST is a level
    // source, category 4, with authored range and mirror-aware stereo. Other
    // fallback sounds do not inherit this policy or require a loaded audience.
    if(id>=0x40001&&id<=0x40003&&ddAuthoredSeReady()){
        auto game=GameAudio::Main::getAudio();auto aud=game?game->getAudience():nullptr;
        auto table=JASGlobalInstance<JAUSoundTable>::getInstance();
        auto item=table&&table->getResource()?table->getData(JAISoundID(id)):nullptr;
        float v,pan;
        if(aud&&aud->getMaxChannels()==1&&item&&
           ddActorCoeffs(id,0,x,y,z,v,pan)&&v>=0.f&&v<=1.f&&pan>=0.f&&pan<=1.f){
            unsigned gain=unsigned(4096.f*(v*(item->_8/255.f)));
            if(source&&gain){
                if(ddShellSlotsFull(source,gain))return false;
                requestMoving({source,id,gain,unsigned(pan*256.f+.5f)});
            }
            return true;
        }
    }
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
static void ddAbortAward(unsigned);
extern "C" void ddStopRaceSound(){ddAbortAward(0);
    haveListener=false;
    GameAudio::jugemFlying=false;
    memset(queued,0,sizeof queued);
    memset(current,0,sizeof current);
    memset(rivals,0,sizeof rivals);
    memset(owner,0,sizeof owner);
    memset(playing,0,sizeof playing);
    motorID=~0u;
    for(auto &id:roadID)id=0;
    lastRoll=soundTick-2;
    ddStopSlot(0);ddStopSlot(1);
    ddRaceWave(0,~0u,nullptr,0,0,0,0);
}
extern "C" void ddMotor(unsigned id,float pitch,float volume,unsigned skip){
    ++soundTick;
    if(!lookup(id)){
        if(motorID!=~0u){ddRaceWave(0,0,nullptr,0,0,0,0);motorID=~0u;}
        return;
    }
    raceWave(id,0,pitch,volume,skip);
}
extern "C" void ddSpeech(unsigned id,unsigned character,float pitch){
    if((id>>16)==3)raceWave(id,2+character%20,pitch,1.f);
}

// GM4E01 80117d60..80117ef0 and 80117f60..80117ffc: the single-listener
// volume/pan branch. Use the game camera (not the kart origin); switches and
// range class come from the authored BST entry.
extern "C" void ddClaimSpeech(unsigned,unsigned,unsigned,unsigned,float);
extern "C" __attribute__((noinline)) void ddVoiceSpatial(const GameAudio::CustomAudience<4> *aud,
            unsigned sw,unsigned bits,bool mirror,float dist,float heightDiff,float side,float *out){
    float v=1.f;
    if(sw&0x400){
        float ref=aud->setting_._04,slope=aud->setting_._44;
        const unsigned range=(bits>>16)&7;
        if(range){
            const float ranges[]={aud->mDistanceThreshold2x,aud->mDistanceThreshold3x,aud->mDistanceThreshold4x,
                aud->mDistanceThresholdHalf,aud->mDistanceThresholdQuarter,aud->mDistanceThresholdSixth,aud->mDistanceThresholdEighth};
            const float slopes[]={aud->mVolumeSlope2x,aud->mVolumeSlope3x,aud->mVolumeSlope4x,aud->mVolumeSlopeHalf,
                aud->mVolumeSlopeQuarter,aud->mVolumeSlopeSixth,aud->mVolumeSlopeEighth};
            ref=ranges[range-1];slope=slopes[range-1];
        }
        if(dist>ref)v=aud->setting_.minVolume;
        else if(dist>=aud->setting_._08)v=1.f+slope*(dist-aud->setting_._08);
        if(sw&1){
            float height=__builtin_fabsf(heightDiff);
            if(height>1500.f)height=1500.f;
            if(height>300.f)v*=(1200.f-(height-300.f))/1200.f;
        }
        v*=GameAudio::CustomAudience<4>::smCameraVolume[0];
    }
    float pan=.5f;
    if(sw&0x80){
        float a=dist<=JGeometry::TUtilf::epsilon()?0.f:side/dist;
        pan=.5f+a*aud->setting_._2c;
        if(mirror)pan=1.f-pan;
    }
    if(pan<0.f)pan=0.f;else if(pan>1.f)pan=1.f;
    out[0]=v;out[1]=pan;
}
static bool ddActorCoeffs(unsigned id,unsigned rival,float px,float py,float pz,float &v,float &pan){
    auto game=GameAudio::Main::getAudio();
    auto aud=game?game->getAudience():nullptr;
    auto tab=game?game->getSoundTable():nullptr;
    if(!aud||!tab||!JASGlobalInstance<JAUSoundTable>::getInstance()||!JASGlobalInstance<JAUSoundTable>::getInstance()->getResource())return false;
    const unsigned sw=tab->getAudibleSw(JAISoundID(id));
    const unsigned bits=tab->getSwBit(JAISoundID(id));
    // The single-screen renderer listens to camera 0. Surround/secondary
    // listeners are not silently treated as additional stereo sources.
    JGeometry::TVec3f pos,unit,relative;
    pos.set(px,py,pz);
    auto &state=aud->state[0];
    float dist=state.convertAbsToRel(pos,&unit,&relative);
    float control[2];
    ddVoiceSpatial(aud,sw,bits,GameAudio::Parameters::getMirrorSwitch(),dist,state._3c.y-py,relative.x,control);
    v=control[0];pan=control[1];
    if(!(v>=0.f))return false;
    if(rival)v*=.55f;
    return true;
}
extern "C" void ddActorMix(unsigned,float,float);
static void applyActorMix(unsigned owner,unsigned id,float v,float pan){
    auto bank=lookup(id);
    auto tab=JASGlobalInstance<JAUSoundTable>::getInstance();
    if(!bank||!tab||!tab->getResource())return;
    auto item=tab->getData(JAISoundID(id));
    if(item)v*=item->_8/255.f;
    ddActorMix(owner,(float)unsigned(bank->gain*v)/8192.f,pan);
}
extern "C" void ddRefreshActorSpeech(unsigned owner,unsigned id,unsigned rival,float px,float py,float pz){
    if(!owner||rival>1)return;
    float v,pan;if(ddActorCoeffs(id,rival,px,py,pz,v,pan))applyActorMix(owner,id,v,pan);
}
// Run the supplied child control graph on the NDSP output clock. The host
// services it from game ticks, not from a render-count guess. At most two
// occupants win a single-player award. Never substitute a race or menu wave.
extern "C" void *malloc(__SIZE_TYPE__);extern "C" void free(void*);
extern "C" unsigned ddAwardDspClock();
extern "C" unsigned ddPhysicalSpeech(unsigned);
extern "C" void ddEndPhysicalSpeech(unsigned);
struct AwardSession {unsigned owner,id,character,last;unsigned long long sub;
    float pitch,volume,pan;AwardVm vm;bool release;};
static AwardSession ddAwardSessions[2];
static void ddAbortAward(unsigned owner){
    for(auto &s:ddAwardSessions)if(s.owner&&(!owner||s.owner==owner)){
        ddEndPhysicalSpeech(s.owner);s={};
    }
}
extern "C" unsigned ddAwardLive(unsigned owner){
    if(owner)for(auto &s:ddAwardSessions)if(s.owner==owner&&s.vm.status)return s.id;return 0;
}
static unsigned ddAwardCurrent(unsigned id){unsigned i=ddAwardIndex(id);return i<20?ddGraphMask&(1u<<i):0;}
static bool ddBeginAward(unsigned owner,unsigned id,unsigned ch,float pitch,float v,float pan){
    if(!ddAwardCurrent(id)||!ddAwardFileReady||ch>=20)return false;
    AwardSession *dest=nullptr;
    for(auto &s:ddAwardSessions){if(s.owner==owner){dest=&s;break;}if(!s.owner&&!dest)dest=&s;}
    if(!dest)return false;
    ddEndPhysicalSpeech(owner);*dest={owner,id,ch,ddAwardDspClock(),0,pitch,v,pan,{0,0,0,0,1},false};
    return true;
}
static bool ddEmitAward(AwardSession &s,const DeepAward &def){
    const RaceSample &w=def.sample;unsigned n=w.count,bytes=w.codec==0?((n+15)/16)*9:n;
    if(!n||n>262144||!bytes||bytes>262144||!ddAwardFileReady)return false;
    auto raw=(u8*)malloc(bytes);if(!raw)return false;
    if(ddReadAsset(def.path,raw,w.offset,bytes)!=long(bytes)){free(raw);return false;}
    s16 *pcm=(s16*)raw;
    if(w.codec==0){pcm=(s16*)malloc(2*n);if(!pcm){free(raw);return false;}decodeJas(pcm,n,raw);free(raw);}
    unsigned flags=2+s.character+(1u<<9)+(1u<<10)+(unsigned(255*s.pan+.5f)<<16);
    if(w.codec==2)flags|=256;
    unsigned rate=unsigned(w.rate*s.pitch);if(rate<1000)rate=1000;if(rate>96000)rate=96000;
    auto t=JASGlobalInstance<JAUSoundTable>::getInstance();float g=s.volume;
    if(t&&t->getResource()){auto item=t->getData(JAISoundID(s.id));if(item)g*=item->_8/255.f;}
    int ok=ddRaceWave(flags,s.id,pcm,n,w.end?w.end-w.loop:0,rate,unsigned(w.gain*g));
    free(pcm);if(!ok)return false;
    ddClaimSpeech(2+s.character,s.owner,s.id,w.rate,s.pitch);return true;
}
extern "C" void ddAwardTimer(int paused){
    for(auto &s:ddAwardSessions)if(s.owner){unsigned now=ddAwardDspClock(),diff=now-s.last;s.last=now;
        if(paused)continue;
        // 160 stereo frames per NDSP service, SOCCLK / 512 Hz; default
        // JAS 120 bpm, 48 ticks/quarter. Reject an unsampled suspend gap.
        if(diff>150){ddAbortAward(s.owner);continue;}
        s.sub+=(unsigned long long)diff*160*96*512;
        while(s.owner && s.sub>=16756991u){s.sub-=16756991u;
            if(s.release&&s.vm.wait==1){ddEndPhysicalSpeech(s.owner);s.release=false;}
            int note=ddAdvanceAward(ddAwardIndex(s.id),&s.vm,!ddPhysicalSpeech(s.owner),1);
            if(note>=0){
                if(!ddEmitAward(s,ddAwardSounds[note])){ddAbortAward(s.owner);break;}
                s.release=s.vm.wait!=0;
            }else if(!s.vm.status){ddAbortAward(s.owner);break;}
        }
    }
}

extern "C" void ddActorSpeech(unsigned owner,unsigned id,unsigned character,
                             unsigned rival,float pitch,float px,float py,float pz){
    if(!owner||character>=20||rival>1||(id>>16)!=3)return;
    float v,pan;if(!ddActorCoeffs(id,rival,px,py,pz,v,pan)||!(v>0.f))return;
    if(ddAwardCurrent(id)){ddBeginAward(owner,id,character,pitch,v,pan);return;}
    ddAbortAward(owner);
    unsigned token=2+character;
    // A separate bit opts into continuous stereo pan. Quantize only at the
    // boundary to the genuinely available stereo channels.
    unsigned side=(unsigned)(pan*255.f+.5f);
    auto bank=lookup(id);
    if(bank&&raceWave(id,token,pitch,v,0,(1u<<9)|(side<<16))){
        ddClaimSpeech(token,owner,id,bank->rate,pitch);
        applyActorMix(owner,id,v,pan);
    }
}
extern "C" bool ddImpact(unsigned id,float degree){
    // Gate is owned by each KartSoundMgr (native framework clock).
    if(!raceWave(id,1,1.f,.8f*(degree+.6f)))return false;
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
    if(((id>=0x2000e&&id<=0x20021)||(id>=0x20048&&id<=0x2005b)||id==0x20001)&&ddUseAuthoredVoiceBank(0))
        return ddSeRequested(id,0,nullptr);
    if(id>=0x2000e&&id<=0x20021)return raceWave(id,2+(id-0x2000e),1.f,1.f);
    if(id>=0x20048&&id<=0x2005b)return raceWave(id,2+(id-0x20048),1.f,1.f);
    if(id==0x20001)return raceWave(id,22,1.f,1.f);
    return false;
}

extern "C" void ddEndPendingAward(unsigned owner){ddAbortAward(owner);} extern "C" unsigned ddVoiceBanksActive(){return ddDynamicKind>=0;}

extern "C" bool ddOriginalLogoReady(){return ddLogoBankReady;}

extern "C" unsigned ddOriginalAwardLoaded(){return ddDynamicKind==2&&ddDynamicVoice[2].live&&ddDynamicVoice[2].bank;}
