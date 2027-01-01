extern "C" { extern const unsigned char *ddAssets307[61];
}
// DD_J292
extern "C" {extern int ddPilot,ddCinema,ddHideTop,ddBattle,ddWantAuto; extern unsigned ddEdges; void ddARMStart(int);}
extern "C" { unsigned ddOptimized268=0; int ddFull224=0; int ddMode238=0; }
// LCD184
// ABlog184
extern "C" int ddSetLCD(int);
extern "C" void ddLoadArt190(const void*,const void*);
extern "C" unsigned ddTailStamp190();
extern "C" int ddTailPending190(unsigned,int);
extern "C" int ddLowerUI;
extern "C" const void* ddPlateUI(unsigned);
#include "dolphin/dvd.h"
extern "C" int ddMovieFilesComplete(const char*,unsigned,unsigned);
extern "C" __attribute__((noinline)) int ddMovieAssetsReady(const char*file){
    DVDFileInfo mov{},arc{};if(!DVDOpen(file,&mov))return 0;
    if(!DVDOpen("Movie/Opening.arc",&arc)){DVDClose(&mov);return 0;}
    unsigned a=mov.length,b=arc.length;DVDClose(&arc);DVDClose(&mov);
    return ddMovieFilesComplete(file,a,b);
}
#include "Kameda/Cup2D.h"
#include <math.h>
#include <stdint.h>
#include "Kameda/SceneRecord.h"
#include "Osako/SystemRecord.h"
#include "Sato/JPEffectMgr.h"
#include "JSystem/J3D/J3DSys.h"
#include "Kameda/SequenceInfo.h"
#include "Kameda/PrintMemoryCard.h"
#include "Osako/AppMgr.h"
#include "Osako/RaceApp.h"
#include "Kaneshige/RaceInfo.h"
#include "dolphin/dvd.h"
#include "dolphin/os/OSTime.h"
#include "Kawano/SceneTitleLine.h"
#include "Osako/NameEntryHelper.h"
#include "Osako/CardMgr.h"
#include "dolphin/card.h"
#include "Osako/SystemFile.h"
#include "Osako/SystemRecord.h"
#include "Osako/CardAgent.h"
#include "Kameda/SceneOption.h"
#include "Shiraiwa/SecretScene.h"
#include "Osako/AwardApp.h"
#include "Kameda/CharacterSelect3D.h"
extern "C" bool ddSelect3DReady(const CharacterSelect3D *);
// PAL SceneFactory and persistent J2D screens. Animation controllers are
// independent per pane, with one decoded copy per clip per screen.
#include "Kameda/SceneFactory.h"
#include "Kameda/SceneTitle.h"
#include "Inagaki/GameAudioMain.h"
#include "JSystem/JAudio/Interface/JAISeMgr.h"
#include "JSystem/J2D/J2DScreen.h"
#include "JSystem/J2D/J2DAnmLoader.h"
#include "JSystem/J2D/J2DGrafContext.h"
#include "Osako/SequenceApp.h"
#include "Osako/MenuBackground.h"
#include "Osako/MenuTitleLine.h"
#include "Osako/system.h"
#include "Osako/kartPad.h"
#include "kartLocale.h"
#include <stdio.h>
#include "Kameda/SceneMenu.h"
#include "Kameda/SceneCourseSelect.h"
#include "Kameda/SequenceInfo.h"
#include "Kaneshige/RaceInfo.h"
#include "Osako/AppMgr.h"
#include "Osako/RaceApp.h"
#include "Osako/ResMgr.h"
#include "Osako/Kart2DCommon.h"
#include "JSystem/J2D/J2DPicture.h"
#include "JSystem/J2D/J2DMaterial.h"
extern "C" int ddDecodeMenuClip(void *,const void *,unsigned);
#include "Osako/FontMgr.h"
#include "Kameda/ReadPrintMessage.h"
#include "Kaneshige/KartChecker.h"
// Solo178. Reset only when leaving a series.
extern "C" void ddResetVS178(),ddLaunchVS178();
bool ddPerformance191=false;
bool ddSoloVS163=false;
// DD_SHADOW271
extern "C" { bool ddExtended271=false; }
bool ddKarts163=false,ddItems163=false,ddModern163=false,ddShadow163=false;
extern "C" int ddOptions163Read(void);
extern "C" {extern unsigned ddCustom260;void ddReadCustom260(void);int ddSaveCustom260(unsigned);}
extern "C" int ddOptions163Write(unsigned,unsigned);
extern "C" {unsigned ddCourseStyle245=0;extern unsigned ddTracks245;}
extern "C" {extern unsigned ddCPU246;unsigned ddCPUSlot246(unsigned);unsigned ddCPUDefault246(unsigned);int ddWrite246(unsigned,unsigned,unsigned);}
bool ddNarrow246;
float ddCursorX245,ddCursorY245;
const ResTIMG *ddTitle245=nullptr;
JUtility::TColor ddTitleBlack245(0,0,0,0),ddTitleWhite245(255,252,171,255);
extern "C" long ddReadAsset(const char*,void*,unsigned long,unsigned long);
static void *read257(unsigned i,JKRHeap *heap,unsigned char *bank){
    struct Row {const char*path,*name;unsigned off,len,sum;};
    static const Row rows[]={
{"SceneData/English/courseselect.arc","coname_luigi_circuit.bti",70112,8224,1536577098u},
{"SceneData/English/courseselect.arc","coname_peach_beach.bti",86560,8224,1063193928u},
{"SceneData/English/courseselect.arc","coname_baby_park.bti",4320,8224,450264593u},
{"SceneData/English/courseselect.arc","coname_kara_kara_desert.bti",45440,8224,2467082155u},
{"SceneData/English/courseselect.arc","coname_kinoko_bridge.bti",53664,8224,3119379671u},
{"SceneData/English/courseselect.arc","coname_mario_circuit.bti",78336,8224,984449040u},
{"SceneData/English/courseselect.arc","coname_daisy_ship.bti",20768,8224,142038976u},
{"SceneData/English/courseselect.arc","coname_waluigi_stadium.bti",111232,8224,3669272823u},
{"SceneData/English/courseselect.arc","coname_sherbet_land.bti",103008,8224,3921094599u},
{"SceneData/English/courseselect.arc","coname_kinoko_city.bti",61888,8224,3922438165u},
{"SceneData/English/courseselect.arc","coname_yoshi_circuit.bti",127680,8224,820301928u},
{"SceneData/English/courseselect.arc","coname_dk_mountain.bti",37216,8224,582576550u},
{"SceneData/English/courseselect.arc","coname_wario_colosseum.bti",119456,8224,3517119492u},
{"SceneData/English/courseselect.arc","coname_dino_dino_jungle.bti",28992,8224,858785688u},
{"SceneData/English/courseselect.arc","coname_bowser_castle.bti",12544,8224,3122681687u},
{"SceneData/English/courseselect.arc","coname_rainbow_road.bti",94784,8224,2846879224u},
{"SceneData/English/lanentry.arc","button_b.bti",24128,544,4196907183u},
{"SceneData/English/menu.arc","vs_back_entry.bti",228288,4128,62947976u},
{"SceneData/English/menu.arc","vs_entry.bti",232416,4128,2979996061u},
{"Course/Koopa.arc","kpfirebar1.bck",1098080,480,3814479194u},
{"Course/Koopa.arc","kpfirebar1.bmd",1098560,11616,1626498946u},
{"Course/Waluigi.arc","wl_wall1.bca",1362496,532,4086550398u},
{"Course/Waluigi.arc","wl_wall1.bmd",1363040,19456,1257288204u},
{"Course/Rainbow.arc","rainbow_course.bmd",644192,1492704,1319131689u},
{"SceneData/English/menu.arc","mario.bti",161760,2080,2859976050u},
{"SceneData/English/menu.arc","peach.bti",279904,2080,1092471167u},
{"SceneData/English/menu.arc","yoshi.bti",296512,2080,2175568324u},
{"SceneData/English/menu.arc","koopa.bti",275744,2080,2180903161u},
{"SceneData/English/menu.arc","commonwindow01.bti",249440,96,3216073994u},
{"SceneData/English/menu.arc","stream03.bti",294432,2080,1126421530u},
{"Course/Koopa.arc","koopa_sky.bmd",919328,76288,3098666654u},
{"Course/Koopa.arc","koopa_sky.btk",998560,832,1500021758u},
{"Course/Koopa.arc","koopa_sky.brk",995616,2944,1473647534u},
{"Course/Nokonoko.arc","car_item1.bmd",1972736,24352,2260726086u},
{"Course/Patapata.arc","car_item1.bmd",2080288,24352,2260726086u},
{"Course/Diddy.arc","diddy_course.btk",1493280,1248,662283428u},
{"Course/Donkey.arc","donkey_course.btk",1696704,1408,511817594u},

    };
    if(!heap||i>=sizeof rows/sizeof *rows)return nullptr;
    const Row&r=rows[i];
    if(bank&&(i>=16||r.len!=8224||r.off<4320||r.off-4320>15*8224))return nullptr;
    auto b=bank?bank+(r.off-4320):(unsigned char*)heap->alloc(r.len,32);
    if(!b||(!bank&&ddReadAsset(r.path,b,r.off,r.len)!=long(r.len)))return nullptr;
    unsigned sum=2166136261u;
    for(unsigned j=0;j<r.len;j++)sum=(sum^b[j])*16777619u;
    return sum==r.sum?b:nullptr;
}
void *ddFile245(unsigned i,JKRHeap *heap){return read257(i,heap,nullptr);}
static void names257(JKRHeap *h,const ResTIMG **names){
    constexpr unsigned bytes=16*8224;
    auto bank=static_cast<unsigned char*>(h->alloc(bytes,32));
    if(bank&&ddReadAsset("SceneData/English/courseselect.arc",bank,4320,bytes)!=long(bytes)){
        h->free(bank);bank=nullptr;
    }
    for(unsigned i=0;i<16;i++){
        void *img=read257(i,h,bank);
        if(bank&&!img)img=ddFile245(i,h);
        names[i]=static_cast<const ResTIMG*>(img);
    }
}
























extern "C" const void* ddPlateUI(unsigned i){return i<21?ddAssets307[21+i]:nullptr;}
extern "C" {int ddGroupUI;}
extern int ddZFrame248;
// Scope the reveal to a single menu pass. All other pictures use retail draws.
struct DDZScope248 {
    int saved;
    explicit DDZScope248(int tick):saved(ddZFrame248){ddZFrame248=tick<0?20:tick;}
    ~DDZScope248(){ddZFrame248=saved;}
};
static inline void ddAdvanceZ248(int &t){if(t<20)++t;}

namespace {

static bool arenaSelected=false;
static int arenaReturn263;
extern "C" void ddBattleReturn263(int mode){arenaReturn263=mode;}
static int arenaIdx=0,ruleIdx=0;


static constexpr float uiFit[16][3]={{177.4561404f,3.1140351f,0.8991228f},{188.8242574f,-8.8861386f,1.0148515f},{174.2592593f,-1.4814815f,0.9490741f},{146.7652174f,-39.9652174f,1.2695652f},{171.8082524f,-9.3689320f,0.9951456f},{167.1843434f,-13.5606061f,1.0353535f},{181.2295082f,12.4590164f,0.8401639f},{175.4273504f,4.3589744f,0.8760684f},{141.2857143f,-70.3571429f,1.4642857f},{176.3626126f,-5.5855856f,0.9234234f},{159.6065574f,-33.1803279f,1.1967213f},{182.5200000f,15.0400000f,0.8200000f},{171.4302885f,-5.1682692f,0.9855769f},{160.8130081f,-30.1544715f,1.1869919f},{162.0000000f,-26.5748031f,1.1496063f},{156.9047619f,-23.9880952f,1.2202381f}};

// Options185
static float pageOffset185;
static bool clockSlide264;static int lcdRow; static bool skipPlayerCount; static float engineMixLCD,modeTravelLCD;
static constexpr u64 lcdName(const char* s){
    u64 v=0;while(*s)v=(v<<8)|u8(*s++);return v;
}
// Filter only the current draw call. Parent matrices, BCK clocks and visibility
// remain owned by the retail panels.
extern "C" int ddPaneUI(J2DPane* p,Mtx m){
    auto transform=[&](float x,float y,float s,float tx,float ty){
        for(int j=0;j<4;++j){m[0][j]*=s;m[1][j]*=s;}
        m[0][3]+=tx-x*s;m[1][3]+=ty-y*s;
        return 1;
    };
    if(ddGroupUI==15){
        for(auto q=p;q;q=q->getParentPane())if(q->lcdTag()==SceneOption::mTag_cursor[5]){
            auto &g=*q->getGlobalMtx();
            m[0][3]+=ddCursorX245-g[0][3];m[1][3]+=ddCursorY245-g[1][3];return 1;
        }
        return 0;
    }
    if(ddGroupUI==13){
        for(auto q=p;q;q=q->getParentPane()){
            auto t=q->lcdTag();
            if(t==SceneOption::mTag_menu[5]||t==SceneOption::mTag_cursor[5])return 1;
        }
        return 0;
    }
    if(ddGroupUI==12){
        // Keep the six lower labels left aligned through the entire BCK pulse.
        // Coordinates are in the original 608-wide menu, before LCD scaling.
        for(int i=0;i<6;i++){
            if(p->lcdTag()==SceneOption::mTag_menu[i]){
                float left=m[0][3]+p->lcdLeft184()*m[0][0];
                m[0][3]+=57.f+pageOffset185-left;
                return 1;
            }
        }
        // Translate each arrow as a unit, keeping every BCK displacement.
        for(auto q=p;q;q=q->getParentPane())for(int i=0;i<4;i++){
            if(q->lcdTag()==SceneOption::mTag_cursorl1[i]){m[0][3]+=34.f;return 1;}
            if(q->lcdTag()==SceneOption::mTag_cursorr1[i]){m[0][3]-=34.f;return 1;}
        }
        return 1;
    }
    if(ddGroupUI==7)return p->lcdTag()==lcdName("Back")||p->lcdTag()==lcdName("B_mozi");
    for(auto q=p;q;q=q->getParentPane()){
        const auto tag=q->lcdTag();
        if(ddGroupUI==11){
            // The brochure is drawn at -64. Keep its confirmation, border
            // and glints in the same coordinate system, below the preview.
            if(tag==lcdName("N_OK"))return transform(0,0,1,0,376);
            if(tag==lcdName("CupTro")){
                // Centre on the bottom rail without discarding the animated
                // NWCourse entrance, or changing the medal for this cup.
                const float x=m[0][3],y=m[1][3];
                return transform(x,y,.62f,x-83.f,y+317.f);
            }
            if(tag==lcdName("NBest1"))return transform(0,0,1,0,32);
        }
        if(ddGroupUI==9||ddGroupUI==10){
            if((tag>>16)==lcdName("Emario")){
                int players=int((tag>>8)&255)-48,slot=int(tag&255)-49;
                if(ddGroupUI!=9||players!=lcdRow||players<1||players>4)return 0;
                float scale=players==1?3.1f:players==2?2.35f:players==3?1.9f:1.55f;
                auto a=*q->getGlobalMtx();
                return transform(a[0][3],a[1][3],scale,304+(slot-.5f*(players-1))*85*scale,257);
            }
            if(ddGroupUI==10&&(tag>>8)==lcdName("ENplay"))return transform(0,0,1,137,0);
        }
        if(ddGroupUI<=2){
            if(tag==lcdName("MtaName"))return ddGroupUI==1&&lcdRow==1;
            if(tag==lcdName("N_Pw_gp1")){
                if(ddGroupUI!=1||lcdRow==1||lcdRow==3||engineMixLCD<=0.f)return 0;
                auto a=*q->getGlobalMtx();
                return transform(a[0][3]+480,a[1][3]+180,2.1f,304+modeTravelLCD+610.f*(1.f-engineMixLCD),254);
            }
            int i=tag==lcdName("MNgpP11")?0:tag==lcdName("MNtaP11")?1:tag==lcdName("MNVspc1")?2:tag==lcdName("MMinPN11")?3:-1;
            if(i>=0){
                if(ddGroupUI==2||engineMixLCD>=1.f||i!=lcdRow)return 0;
                auto a=*q->getGlobalMtx();
                return transform(a[0][3],a[1][3],2.1f,304+modeTravelLCD-610.f*engineMixLCD,260);
            }
            if(ddGroupUI==2&&(tag==lcdName("MgpmN2")||tag==lcdName("MtamN")||tag==lcdName("MvsN1")||tag==lcdName("MminiN1"))){
                // The rotating emblem is a sibling of the centred label.
                // Its parent is two units below the top of the highlight.
                const auto leaf=p->lcdTag();
                if(leaf==lcdName("Mgpm2")||leaf==lcdName("Mtam")||leaf==lcdName("Mvs1")||leaf==lcdName("Mmini1")){
                    const float x=m[0][3],y=m[1][3];
                    return transform(x,y,1.25f,x+84.f,(*q->getGlobalMtx())[1][3]-2.f);
                }
                return transform(0,0,1,84,0);
            }
        }
        if(ddGroupUI==3||ddGroupUI==4){
            int i=tag==lcdName("NRecCo1")?0:tag==lcdName("NRecCo2")?1:-1;
            if(i>=0)return ddGroupUI==3&&lcdRow==i&&transform(484,i?239:120,1.65f,304,260);
            if(ddGroupUI==4&&(tag==lcdName("RecM1")||tag==lcdName("RecM2")||tag==lcdName("RecM3"))){
                const float dy=tag==lcdName("RecM1")?9.f:tag==lcdName("RecM2")?6.f:5.f;
                const float x=m[0][3],y=m[1][3];
                return transform(x,y,1.25f,x+80.f,y+dy);
            }
        }
        if(tag==lcdName("NRandom"))return ddGroupUI==6;
        if(ddGroupUI==8&&(tag==lcdName("Cha1")||tag==lcdName("Cha2"))){
            auto a=*q->getGlobalMtx();
            if(tag==lcdName("Cha2")){
                // Match the portrait offset within the first row's frame.
                if(p->lcdTag()==lcdName("CP2"))m[1][3]-=1.f;
                if(p->lcdTag()==lcdName("CC2")){m[0][3]-=1.f;m[1][3]-=63.f;}
                if(p->lcdTag()==lcdName("CWC2"))m[1][3]-=1.f;
            }
            return transform(a[0][3],a[1][3],1.52f,a[0][3],a[1][3]+(tag==lcdName("Cha2")?43.8f:0.f));
        }
    }
    return ddGroupUI==11||ddGroupUI==10||ddGroupUI==2||ddGroupUI==4||ddGroupUI==5||ddGroupUI==8;
}

// All lengths are in 608x448 menu space. Transfer one extra slot's worth
// of width between icons so neither end of the row jumps on a direction change.
struct CupRow223 {
    float weight[5]{}, start[5]{};
    int target=-1, age=0;
    void reset(int selected){
        target=selected;age=8;
        for(int i=0;i<5;++i)weight[i]=float(i==selected);
    }
    void tick(int selected){
        if(target<0){reset(selected);return;}
        if(selected!=target){
            for(int i=0;i<5;++i)start[i]=weight[i];
            target=selected;age=0;
        }
        if(age==8)return;
        float u=float(++age)/8.f;
        u=u*u*(3.f-2.f*u);
        for(int i=0;i<5;++i)weight[i]=start[i]+(float(i==target)-start[i])*u;
    }
    void draw(J2DScreen &screen,J2DGrafContext *graf,int i,int n,float shift,float spread,bool ring) const {
        if(n<1||n>5||unsigned(i)>=unsigned(n))return;
        // Only the chosen emblem and ring travel to the centre. All other
        // centres stay fixed, including on cancel. Clear the path first.
        float gap=32.f+(5-n)*16.f;
        float pitch=64.f+gap;
        float before=0.f;
        for(int k=0;k<i;++k)before+=weight[k];
        float dx=pitch*(i-.5f*(n-1))+108.f*(before+.5f*weight[i]-.5f);
        float u=1.f-spread;
        if(i==target)dx*=1.f-u*u*u*(4.f-3.f*u);
        float x=304.f+dx+shift;
        // The tour badge contains four emblems and has a wider visible
        // silhouette. Fit it to the same ring without scaling the ring down.
        const bool tour=i==4&&!ring;
        const float retire=u<.4f?1.f-2.5f*u:0.f;
        const float zoom=(1.f+.72f*weight[i])*(tour?64.f/82.f:1.f)*(i==target?1.f:retire);
        float sx=screen.getScaleX(),sy=screen.getScaleY();
        screen.updateScale(sx*zoom,sy*zoom);
        // Correct the BLO origins (+1,+1, or +2,+1 for the tour).
        screen.draw(x-(tour?2.f:1.f)*sx*zoom,224.f-sy*zoom,graf);
        screen.updateScale(sx,sy);
    }
};

static unsigned extra163(){
 return (ddExtended271?4096u:0u)|(ddOptimized268<<5)|unsigned(ddModern163)|(unsigned(ddItems163)<<1)|(unsigned(ddKarts163)<<2)|(unsigned(ddShadow163)<<3)|(unsigned(skipPlayerCount)<<4)|(unsigned(ddFull224)<<6)|(ddMode238==1?256u:ddMode238==3?512u:0u);
}
extern "C" unsigned ddOpts184(){return extra163()|(ddCourseStyle245<<10);}
static void apply163(unsigned x){
 ddOptimized268=(x>>5)&1;ddModern163=x&1;ddItems163=x&2;ddKarts163=x&4;ddShadow163=x&8;ddExtended271=ddShadow163&&(x&4096);skipPlayerCount=x&16;ddFull224=int((x>>6)&3);ddMode238=(x&256)?1:(x&512)?3:0;
}
extern "C" int ddMenuRead291();
extern "C" int ddMenuWrite291(unsigned);
static int lastSolo291=-1;
static void load163(){
 static bool loaded=false;if(loaded)return;
 lastSolo291=ddMenuRead291();
 int mask=ddOptions163Read();if(mask>=0)apply163(unsigned(mask));loaded=true;
}
void *clip(JKRArchive *arc,JKRHeap *heap,const char *name){
    auto src=JKRFileLoader::getGlbResource(name,arc);
    if(!src)return nullptr;
    unsigned size=arc->getExpandedResSize(src);
    if(size<64||size>0x1000000)return nullptr;
    auto dst=heap->alloc(size,4);
    if(dst&&ddDecodeMenuClip(dst,src,size))return dst;
    if(dst)heap->free(dst);
    return nullptr;
}
J2DAnmBase *bindClip(J2DScreen &screen,J2DPane *pane,void *data){
    if(!data||!pane)return nullptr;
    auto a=J2DAnmLoaderDataBase::load(data);
    if(!a)return nullptr;
    a->searchUpdateMaterialID(&screen);
    pane->setAnimation(a);
    return a;
}
// PAL frontend requests; the existing audio engine resolves its authorized local sequence data.
enum DDMenuAudioPoint { DDMusicTitle, DDMusicMain, DDMusicOptions, DDMusicGhost };
static __attribute__((noinline)) void ddRetailMenuSequence(DDMenuAudioPoint point,int arg=0){
    auto audio=GetGameAudioMain();if(!audio)return;
    switch(point){
    case DDMusicTitle:
        if(arg!=1||audio->getPlayingSequenceID()!=0x01000000)audio->startSequenceBgm(0x01000000);
        break;
    case DDMusicMain:
        if(audio->getPlayingSequenceID()!=0x01000001)audio->startSequenceBgm(0x01000001);
        break;
    case DDMusicOptions:audio->startSequenceBgm(0x01000002);break;
    case DDMusicGhost:if(arg==2)audio->startSequenceBgm(0x01000001);break;
    }
}
void menuCue(unsigned id){
    if(auto audio=GetGameAudioMain())audio->startSystemSe(id);
}
bool confirm(){return gGamePad1P.testTrigger(JUTGamePad::A|JUTGamePad::START);}
int direction(){
    if(gGamePad1P.testRepeat(JUTGamePad::MAINSTICK_UP|JUTGamePad::DPAD_UP))return -1;
    if(gGamePad1P.testRepeat(JUTGamePad::MAINSTICK_DOWN|JUTGamePad::DPAD_DOWN))return 1;
    return 0;
}
// PAL SceneTitle::title (8012DAB0) and SceneTitle::demo (8012E10C).
// Rotation state lives in SceneTitle::mDemoFlag, not a persistent SystemRecord.
class RetailTitleIdle {
    int idle=0,elapsed=-1;
    bool opening=false,committed=false,rootHidden=false;
    // Wait-demo setup only mutates these value fields and the cycling selector.
    // A loader abort can restore volatile setup before the app switch. Never roll
    // back unrelated sequence state or CardAgent/SystemRecord.
    bool hasPrefetchSnapshot=false;u16 oldSelector=0;
    alignas(RaceInfo) u8 oldRace[sizeof(RaceInfo)];
    u8 oldDemoKarts[sizeof(gSequenceInfo.mDemoKart)];
    void snapshot(){__builtin_memcpy(oldRace,&gRaceInfo,sizeof oldRace);__builtin_memcpy(oldDemoKarts,gSequenceInfo.mDemoKart,sizeof oldDemoKarts);oldSelector=RaceInfo::sWaitDemoSelector;hasPrefetchSnapshot=true;}
    void undo(){if(hasPrefetchSnapshot){__builtin_memcpy(&gRaceInfo,oldRace,sizeof oldRace);__builtin_memcpy(gSequenceInfo.mDemoKart,oldDemoKarts,sizeof oldDemoKarts);RaceInfo::sWaitDemoSelector=oldSelector;hasPrefetchSnapshot=false;}}
    static ECourseID chooseCourse(u32 timeLow){
        // Twelve course IDs at 8033c0b8 + 12*i (the first three cups, in order).
        static const u32 ids[12]={0x24,0x22,0x21,0x32,0x28,0x25,0x23,0x2a,0x33,0x29,0x26,0x2d};
        return ECourseID(ids[timeLow%12]);}
    static bool hasOpening(){
        const char *file=(KartLocale::getVideoMode()==VideoMode_PAL&&KartLocale::getVideoFrameMode()==VideoFrameMode_50Hz)
            ?"Movie/play1_50.thp":"Movie/play1.thp";
        return DVDConvertPathToEntrynum(file)>=0 && ddMovieAssetsReady(file);}
    static void blackFade(int ticks){if(auto f=SYSTEM_GetFader()){f->setColor(JUtility::TColor(0,0,0,255));SYSTEM_StartFadeOut(ticks);}}
public:
    bool inDemoPhase() const { return elapsed>=0 || committed; }
    void reset(){hasPrefetchSnapshot=false;idle=0;elapsed=-1;opening=committed=rootHidden=false;}
    __attribute__((noinline)) bool tick(J2DScreen&screen,bool menuOpen,bool accept,bool back){
        if(committed)return true;
        if(elapsed>=0){
            // The loader can roll back a pending
            // asset load without writing card/profile state. Normal race-menu setup
            // owns its own RaceInfo; never run a demo record through a human result.
            if(accept||back){undo();if(rootHidden)if(auto p=screen.search('root'))p->show();reset();SYSTEM_StartFadeIn(15);return true;}
            const int wait=opening?120:15;if(elapsed==0)blackFade(wait);
            if(elapsed==wait){if(auto p=screen.search('root'))p->hide();rootHidden=true;}
            if(elapsed++<=wait)return true;
            if(opening){SceneTitle::mDemoFlag=1;AppMgr::requestTitleOpening();committed=true;}
            else if(ResMgr::isFinishLoadingArc(ResMgr::mcArcCourse)){
                if(++SceneTitle::mDemoFlag>3)SceneTitle::mDemoFlag=0;
                hasPrefetchSnapshot=false;AppMgr::deleteCurrentApp();RaceApp::call();committed=true;
            }
            return true;
        }
        if(menuOpen||!(SYSTEM_IsFadingIn())){idle=0;return false;}
        // 8012DAC4. The timeout wins ties with Start/A. B has no idle effect.
        if(++idle<900){if(accept)idle=0;return false;}
        idle=0;opening=SceneTitle::mDemoFlag==0;
        ECourseID course=chooseCourse((u32)OSGetTime());
        if(opening){
            // This engine requires the original THP. Missing optional media must not
            // enter MoviePlayer's open assertion or be replaced with made-up media.
            if(!hasOpening()){SceneTitle::mDemoFlag=1;return false;}
            if(auto snd=GetGameAudioMain())snd->fadeOutAll(120);
        }else{
            snapshot();gRaceInfo.settingForWaitDemo(SceneTitle::mDemoFlag==3);
            ResMgr::loadCourseData(course,gRaceInfo.getConsoleNumber()<2?ResMgr::mcOrder_2:ResMgr::mcOrder_1);
        }
        elapsed=0;return true;
    }
};

// PAL 8012DC00 / 8012DC74, ordinary title Start/A only. This is a read
// request; the idle/attract clock never calls the card subsystem.
static __attribute__((noinline)) bool retailTitleGate(bool &pending,bool confirm){
    if(pending){
        if(CardAgent::getState()!=0)return false;
        if(auto print=CardAgent::getPrintMemoryCard()){
            if(!((const u8*)print)[0xd])menuCue(0x20003);
            print->setStuff(0,0,0);
        }
        pending=false;return true;
    }
    if(!confirm)return false;
    if(CardAgent::msFlags&2){menuCue(0x20003);return true;}
    if(CardAgent::getPrintMemoryCard()){pending=true;CardAgent::ask(CardAgent::mcCommand2,0);}
    return false;
}
// SceneTitle::nextScene (PAL 8012E010): start visual fade one tick after
// the button/cue, hold the old BGM fade, then wait for the real scene archive.
class RetailTitleHandoff {
    int age=-1;
    Scene::SceneType target=Scene::SCENE_NONE;
public:
    void clear(){age=-1;target=Scene::SCENE_NONE;}
    void begin(Scene::SceneType t){age=0;target=t;}
    bool options257()const{return target==Scene::SCENE_OPTION;}
    __attribute__((noinline)) bool tick(){
        if(age<0)return false;
        if(!age&&options257()){
            auto seq=SequenceApp::ptr();
            if(!seq||!seq->ready(target)||!seq->createScene(target))return true;
        }
        if(!age)if(auto f=SYSTEM_GetFader()){
            f->setColor(JUtility::TColor(0,0,0,255));SYSTEM_StartFadeOut(15);
        }
        if(age++<=15)return true;
        if(target==Scene::SCENE_OPTION&&SYSTEM_GetFader()&&!SYSTEM_IsFadingOut())return true;
        auto seq=SequenceApp::ptr();
        if(seq&&seq->ready(target)){
            gSequenceInfo.init();gRaceInfo.reset();seq->setNextScene(target);clear();
        }
        return true;
    }
};

// Match B_mozi TEX0: menu_back.blo (4x6), menu_back.btk
// (2x about .5,.5, -2/+2 over 360 ticks). One repeating GPU quad.
static __attribute__((noinline,noclone)) void cartScroll238b(J2DPicture*pic,unsigned frame){
    Mtx id;PSMTXIdentity(id);GXLoadPosMtxImm(id,GX_PNMTX0);GXSetCurrentMtx(GX_PNMTX0);
    const float t=float(frame)*(2.f/360.f);
    const float w=608.f/8.f,h=448.f/12.f;
    pic->drawOut(0.f,0.f,608.f,448.f,(.5f+t)*w,(.5f-t)*h,w,h);
}
extern "C" J2DPicture *ddBattlePlate247(JKRHeap *heap){
    if(!ddAssets307[42])return nullptr;
    return new(heap,0) J2DPicture((const ResTIMG*)ddAssets307[42]);
}
extern "C" void ddBattleScroll247(J2DPicture *pic,unsigned tick){
    cartScroll238b(pic,tick%360);
}
class Title final:public SceneTitle {
    RetailTitleHandoff handoff;
    RetailTitleIdle idleDemo;
    bool readingCard=false,waitTitleWave=true;
    J2DScreen screen;
    J2DPane *pane[13]{};
    J2DAnmBase *transform[13]{},*color[13]{},*scroll=nullptr;
    unsigned phase=0,selected=0,age[4]{},pulse[4]{};
    bool opened=false;
public:
    bool fromOptions257=false;
    unsigned warm257=0;
    bool moving257()const{return handoff.options257()||fromOptions257;}
    unsigned lcdTick=0;
    J2DPicture *back237=nullptr;
    unsigned cartFrame238b=0;
    J2DPicture *parade[16]{};
    Title(JKRArchive *a,JKRHeap *h):SceneTitle(a,h){
        if(ddAssets307[42])back237=new(h,0) J2DPicture((const ResTIMG*)ddAssets307[42]);
        if(ddAssets307[26])for(unsigned i=0;i<16;i++)parade[i]=new(h,0) J2DPicture((const ResTIMG*)ddAssets307[26+i]);
        if(!screen.setPriority("title.blo",0x40000,a))OSPanic(__FILE__,__LINE__,"title layout");
        auto bck=clip(a,h,"title.bck"),brk=clip(a,h,"title.brk");
        for(int i=0;i<13;i++){
            pane[i]=screen.search(mTitleBckBrkTag[i]);
            transform[i]=bindClip(screen,pane[i],bck);
            color[i]=bindClip(screen,pane[i],brk);
            if(!transform[i]||!color[i])OSPanic(__FILE__,__LINE__,"title pane %d",i);
        }
        scroll=bindClip(screen,pane[12],clip(a,h,"title.btk"));
        if(!scroll)OSPanic(__FILE__,__LINE__,"title scroll");
    }
    void init() override{
        ddResetVS178();ddSoloVS163=false;arenaSelected=false;arenaReturn263=0;ddWantAuto=ddHideTop=ddCinema=0;
        load163();handoff.clear();ddRetailMenuSequence(DDMusicTitle,gRaceInfo.mWaitDemoResult);waitTitleWave=true;readingCard=false;idleDemo.reset();if(auto root=screen.search('root'))root->show();
        phase=selected=0;opened=false;
        for(int i=0;i<4;i++)age[i]=pulse[i]=0;
        for(int i=0;i<12;i++)pane[i]->hide();
        pane[12]->show();
        auto seq=SequenceApp::ptr();
        fromOptions257=seq&&seq->ddCoursePrevious()==SCENE_OPTION&&SYSTEM_GetFader()&&SYSTEM_IsFadingOut();
        warm257=fromOptions257?1:0;
        if(!warm257)SYSTEM_StartFadeIn(15);
    }
    void draw() override{
        mOrtho->setPort();
        screen.draw(0,0,mOrtho);
        if(ddSetLCD(1)){
            GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_TEX0,GX_TEX_ST,GX_U16,15);
            if(back237)cartScroll238b(back237,cartFrame238b);
            float d=(lcdTick%4480)*.4f;int first=int(d/112.f);
            for(int j=-1;j<4;++j){
                int k=(first+j+16)%16;auto f=uiFit[k];
                float cx=48+(first+j)*112-d,scale=.68f;
                if(!parade[k]||cx < -52||cx>372)continue;
                parade[k]->draw((cx+(f[0]-235)*scale)*1.9f,(120+(f[1]-120)*scale)*448/240,
                    128*f[2]*scale*1.9f,256*f[2]*scale*448/240,false,false,false);
            }
            ddSetLCD(0);
        }
        if(warm257==1)warm257=2;
    }
    void calc() override{
        if(warm257==1)return;
        if(warm257==2){warm257=0;SYSTEM_StartFadeIn(15);}
        if(fromOptions257&&SYSTEM_IsFadingIn())fromOptions257=false;
        if(++cartFrame238b==360)cartFrame238b=0;
        ++lcdTick;
        const bool showMenu=opened;
        bool waitWaveThisFrame=waitTitleWave;
        if(waitTitleWave&&(SYSTEM_IsFadingIn())){auto a=GetGameAudioMain();if(!a||a->isWaveLoaded(GameAudioMain::STREAM3))waitTitleWave=false;}
        // PAL dispatch switches from title (8012DAB0) to demo (8012E10C).
        // Once prefetch starts, ordinary menu buttons no longer drive the
        // loader's explicit abort path, even while waiting for the course.
        bool demoBusy=handoff.tick()||waitWaveThisFrame;
        if(!demoBusy){
            const bool titleInput=!idleDemo.inDemoPhase();
            demoBusy=idleDemo.tick(screen,opened||readingCard,titleInput&&confirm(),
                                   titleInput&&gGamePad1P.testTrigger(JUTGamePad::B));
        }
        if(!demoBusy&&(SYSTEM_IsFadingIn())){
            if(readingCard||!opened){
                if(retailTitleGate(readingCard,confirm())){opened=true;selected=0;}
            }else{
                // Only the two main-stick repeat bits reach 8012DE04/8012DE6C.
                // Leave the shared direction() helper alone for other scenes.
                int delta=gGamePad1P.testRepeat(JUTGamePad::MAINSTICK_UP)?-1:
                          gGamePad1P.testRepeat(JUTGamePad::MAINSTICK_DOWN)?1:0;
                if(delta)menuCue(0x20000);
                selected=(selected+3+delta)%3; // PAL skips fourth LAN row offline
                if(confirm()&&selected<3){if(auto a=GetGameAudioMain())a->fadeOutAll(15);menuCue(selected==0?0x20001:0x20002);}
                if(confirm()&&selected==0)handoff.begin(SCENE_MENU);
                else if(confirm()&&selected==1)handoff.begin(SCENE_RECORD);
                else if(confirm()&&selected==2)handoff.begin(SCENE_OPTION);
                if(selected==2&&delta)if(auto seq=SequenceApp::ptr())seq->ready(SCENE_OPTION);
            }
        }
        // PAL 8012d98c and 8012e328. The arrows and label use
        // different frame ranges even though they share the BCK.
        phase=(phase+1)%240;
        scroll->setFrame(phase);
        color[12]->setFrame(phase);
        if(showMenu)pane[12]->hide();else pane[12]->show();
        for(unsigned i=0;i<4;i++){
            bool active=showMenu&&selected==i;
            if(active){
                if(age[i]<89)++age[i];
                if(pulse[i]<4)++pulse[i];
            }else{
                age[i]=0;
                if(pulse[i])--pulse[i];
            }
            for(unsigned k=i;k<12;k+=4){
                // PAL 8012e358..78 keeps the LAN row hidden offline.
                if(showMenu&&i!=3)pane[k]->show();else pane[k]->hide();
                transform[k]->setFrame(k<8?age[i]:pulse[i]);
                color[k]->setFrame(k<8?age[i]:unsigned(active));
            }
        }
        screen.animation();
    }
};
#include "selection.inc"
#include "records.inc"
}
extern "C" bool ddMotion257(Scene *p,int type){
    if(!p)return false;
    if(type==Scene::SCENE_OPTION)return static_cast<NativeOptions*>(p)->moving257();
    if(type==Scene::SCENE_TITLE)return static_cast<Title*>(p)->moving257();
    return false;
}
SceneFactory *SceneFactory::mspSceneFactory;
SceneFactory::SceneFactory():mArchives{},mCourseName(nullptr),mBattleName(nullptr),mCup(nullptr){}
SceneFactory::~SceneFactory(){
    NativeOptions::release260();
    delete mCup;mCup=nullptr;
    for(auto a:mArchives)if(a)a->unmount();
    if(mspSceneFactory==this)mspSceneFactory=nullptr;
}
// The normal card transaction still starts on Start/A. Inspect a temporary
// SystemFile first, because the localized title archive is mounted before then.
extern "C" int ddTitleRead262(const char*,void*,unsigned);
extern "C" __attribute__((noinline)) bool ddTitleSpecial262(JKRHeap *heap){
    if(gSystemRecord.isGameUnlocked(SystemRecord::SpecialEnding))return true;
    if(CardAgent::msFlags&2)return false;
    auto tmp=new(heap,32) SystemFile;
    if(!tmp)return false;
    tmp->setPart(SaveFile::mcHeader);
    bool special=false;
    if(ddTitleRead262(tmp->getFileName(),tmp->getBuf(),tmp->getFileSize())){
        tmp->checkData();
        special=tmp->mSectionCount>0 &&
            tmp->mFileData[tmp->mCurrentIndex].mSystemRecord.isGameUnlocked(SystemRecord::SpecialEnding);
    }
    tmp->SystemFile::~SystemFile();
    heap->free(tmp);
    return special;
}
void SceneFactory::loadData(Scene::SceneType type,JKRHeap *heap){
    // GM4P01 SceneFactory 8013f0cc: slots 8/9/10/12/13 are shared
    // by multiple views and are independent of the localised scene archive.
    auto mount=[&](int slot,const char *path){
        if(!mArchives[slot])mArchives[slot]=JKRMountArchive(path,JKRArchive::MOUNT_MEM,heap,JKRArchive::MOUNT_DIRECTION_HEAD);
        if(!mArchives[slot])OSReport("Missing scene %s\n",path);
    };
    auto local=[&](int slot,const char *name){
        if(mArchives[slot])return;
        char path[96];snprintf(path,sizeof path,"/SceneData/%s/%s.arc",KartLocale::getLanguageName(),name);mount(slot,path);
    };
    if(type==Scene::SCENE_GP_NEXT)return;
    if(type==Scene::SCENE_MENU||type==Scene::SCENE_COURSE||type==Scene::SCENE_RECORD||type==Scene::SCENE_OPTION||type==Scene::SCENE_GHOST_LOAD_SAVE) local(8,"titleline");
    if(type==Scene::SCENE_TITLE||type==Scene::SCENE_MENU||type==Scene::SCENE_COURSE||type==Scene::SCENE_GHOST_LOAD_SAVE)mount(9,"/SceneData/back.arc");
    if(type==Scene::SCENE_RECORD||type==Scene::SCENE_GHOST_LOAD_SAVE)local(10,"coursename");
    if(type==Scene::SCENE_COURSE||type==Scene::SCENE_RECORD)mount(12,"/SceneData/cup2d.arc");
    if(type==Scene::SCENE_MENU||type==Scene::SCENE_SECRET)mount(13,"/SceneData/selectAnm.arc");
    switch(type){
        case Scene::SCENE_TITLE: if(!mArchives[0])local(0,ddTitleSpecial262(heap)?"title2":"title");break;
        case Scene::SCENE_MENU: local(1,"menu");local(11,"battlename");break;
        case Scene::SCENE_OPTION:
            local(2,"option");
            if(mArchives[2])NativeOptions::prepare260(heap);
            break;
        case Scene::SCENE_COURSE: local(3,"courseselect");if(arenaSelected){local(1,"menu");local(4,"mapselect");local(11,"battlename");}break;
        case Scene::SCENE_RECORD: local(5,"record");break;
        case Scene::SCENE_GHOST_LOAD_SAVE: local(6,"ghostdata");break;
        case Scene::SCENE_SECRET: local(14,"secret");break;
        default:break;
    }
}
Scene *SceneFactory::createScene(Scene::SceneType type,JKRHeap *heap){
    if((type==Scene::SCENE_COURSE||type==Scene::SCENE_RECORD)&&mArchives[12]&&!mCup)mCup=new(heap,4)Cup2D(mArchives[12]);
    if(type==Scene::SCENE_GHOST_LOAD_SAVE&&mArchives[6])return new(heap,4) NativeGhost(mArchives[6],heap);
    if(type==Scene::SCENE_COURSE&&mArchives[3])return new(heap,4) RetailCourseScene(mArchives[3],heap,mCup);
    if(type==Scene::SCENE_RECORD&&mArchives[5])return new(heap,4) NativeRecords(mArchives[5],heap);
    if(type==Scene::SCENE_OPTION&&mArchives[2])return new(heap,4) NativeOptions(mArchives[2],heap);
    if(type==Scene::SCENE_SECRET&&mArchives[14])return new(heap,4) SecretScene(mArchives[14],heap);
    if(type==Scene::SCENE_GP_NEXT)return new(heap,4) GPNext(mArchives[3],heap);
    if(type==Scene::SCENE_TITLE&&mArchives[type])return new(heap,4) Title(mArchives[type],heap);
    if(type==Scene::SCENE_MENU&&mArchives[type])return new(heap,4) DriverCount(mArchives[type],heap);
    OSReport("Unavailable scene %d\n",int(type));
    return nullptr;
}

extern "C" __attribute__((noipa)) void ddARMStart(int mode){
    ddWantAuto=mode&1;ddCinema=ddHideTop=0;
    if(mode<4)return;
    gRaceInfo.mRaceMode=ERaceMode(mode>>1);
    gRaceInfo.mKartNum=4;gRaceInfo.mPlayerNum=4;
    gRaceInfo.mConsoleNum=1;gRaceInfo.mStatusNum=1;
    for(int i=0;i<4;i++){
        auto k=gRaceInfo.getKartInfo(i);
        gRaceInfo.setKart(i,k->getKartID(),k->getDriverCharID(0),gpaKartPad[i],k->getDriverCharID(1),nullptr);
        gRaceInfo.setStartPosIdx(i,i);
    }
    gRaceInfo.setConsoleTarget(0,0,false);
}

