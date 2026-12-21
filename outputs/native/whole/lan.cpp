// Handheld pad transport and PAL LAN menus. No external broadband adapter
// is present. Never manufacture remote entrants or start an unlinked race.
#include "Osako/NetGameMgr.h"
#include "Osako/BBAMgr.h"
#include "Osako/LANPlayInfo.h"
#include "Osako/LANEntry.h"
#include "Osako/LANTitle.h"
#include "Kaneshige/RaceDirector.h"
#ifndef DEBUG
s16 RaceDirector::sForceWaitDemoTime=0;
#endif
BBAMgr *BBAMgr::mspBBAMgr;
NetGameMgr *NetGameMgr::mspNetGameMgr;
namespace {
struct Frame {KartPadData pads[16];u32 tick;};
struct LocalTransport {
    Frame pending,current;
    u32 retrace,last;
    bool ready;
};
static_assert(sizeof(LocalTransport)<0x96c);
struct LanPage {
    J2DScreen *background,*front;
    unsigned selection;
    int ticks;
    LanPage(JKRArchive *archive,const char *name,JKRArchive *back,const char *backgroundName)
        :background(new J2DScreen),front(new J2DScreen),selection(0),ticks(0){
        background->setPriority(backgroundName,0x20000,back);
        front->setPriority(name,0x20000,archive);
    }
    void start(){ticks=0;selection=0;}
    void animate(){++ticks;background->animation();front->animation();}
    void draw(const J2DGrafContext *g){
        background->draw(0,0,g);
        front->draw(0,0,g);
    }
};
static_assert(alignof(LanPage)<=4);
LanPage &page(u8 *p){return *reinterpret_cast<LanPage*>(p);}
LocalTransport &local(u8 *p){return *reinterpret_cast<LocalTransport*>(p);}
}
BBAMgr::BBAMgr(JKRHeap *){mspBBAMgr=this;}
void BBAMgr::create(JKRHeap *heap){if(!mspBBAMgr)new(heap,4) BBAMgr(heap);}
void NetGameMgr::create(JKRHeap *heap){
    if(!mspNetGameMgr)mspNetGameMgr=new(heap,4) NetGameMgr;
}
NetGameMgr::NetGameMgr():_0{},mState(0),_970{},mNetworkNum(0),_C59{},mNetworkCubes(1),
    _12e9{},_12ec(0),_12ee(0),_12ef{},mPadConvData{},_1304{}{
    new(_0) LocalTransport{};
    initPadConv();
}
void NetGameMgr::initPadConv(){for(unsigned i=0;i<16;i++)mPadConvData[i]=i;}
void NetGameMgr::retraceCallback(u32 tick){
    if(mspNetGameMgr)__atomic_store_n(&local(mspNetGameMgr->_0).retrace,tick,__ATOMIC_RELEASE);
}
void NetGameMgr::adjustFrame(){
    auto &t=local(_0);
    t.last=__atomic_load_n(&t.retrace,__ATOMIC_ACQUIRE);
}
void NetGameMgr::framework(){
    if(mState==0x14){
        PadMgr::setKartPadInput(PadMgr::Input_Local);
        mState=0;
    }
}
void NetGameMgr::progressReadData(){
    auto &t=local(_0);
    t.pending=Frame{};
    t.pending.tick=t.last;
    for(unsigned i=0;i<4;i++)PadMgr::getPadData(i,PadMgr::Input_Local,&t.pending.pads[i]);
    t.ready=true;
}
void NetGameMgr::fetchPadData(){
    auto &t=local(_0);
    if(t.ready){t.current=t.pending;t.ready=false;}
}
void NetGameMgr::getKartPad(u8 port,KartPadData *out){
    *out=port<16?local(_0).current.pads[mPadConvData[port]&15]:KartPadData{};
}
void NetGameMgr::end(bool reset){
    auto &t=local(_0);
    t.ready=false;t.current=Frame{};
    initPadConv();
    mState=reset?0:0x14;
    if(reset)PadMgr::setKartPadInput(PadMgr::Input_Local);
}
void NetGameMgr::awake(){progressReadData();fetchPadData();mState=0xd;}
void NetGameMgr::sleep(){local(_0).ready=false;mState=0xf;}

LANPlayInfo gLANPlayInfo;
LANPlayInfo::LANPlayInfo(){init();}
void LANPlayInfo::init(){
    __builtin_memset(_0,0,sizeof _0);
    __builtin_memset(_0+0x3c,1,8);
}
void LANPlayInfo::saveInfo(LANSelectMode *ui){
    _0[0]=ui->mModeItem->mIdx;_0[1]=ui->mPowerItem->mIdx;
    _0[2]=ui->mOrderItem->mIdx;_0[3]=ui->mCourseSelectItem->mIdx;
    _0[4]=ui->mCourseSelectItem->mIdxSw;_0[5]=ui->mLapItem->mIdx;
    _0[6]=ui->mTagItem->mIdx;_0[7]=ui->mDisplayItem->mIdx;
    _0[8]=ui->mCourseSelectItem->getValueMode();
}
void LANPlayInfo::resumeInfo(LANSelectMode *ui){
    ui->mModeItem->mIdx=_0[0];ui->mPowerItem->mIdx=_0[1];
    ui->mOrderItem->mIdx=_0[2];ui->mLapItem->mIdx=_0[5];
    ui->mTagItem->mIdx=_0[6];ui->mDisplayItem->mIdx=_0[7];
    ui->mCourseSelectItem->changeValueMode(LANSelectMode::SelectableItemSw::ValueMode(_0[8]));
    ui->mCourseSelectItem->mIdx=_0[3];ui->mCourseSelectItem->mIdxSw=_0[4];
}
ECourseID LANPlayInfo::getCrsID(){
    static const ECourseID races[]={LUIGI_CIRCUIT,PEACH_BEACH,BABY_PARK,DRY_DRY_DESERT,
        MUSHROOM_BRIDGE,MARIO_CIRCUIT,DAISY_CRUISER,WALUIGI_STADIUM,
        SHERBET_LAND,MUSHROOM_CITY,YOSHI_CIRCUIT,DK_MOUNTAIN,
        WARIO_COLOSSEUM,DINO_DINO_JUNGLE,BOWSER_CASTLE,RAINBOW_ROAD};
    static const ECourseID arenas[]={MINI_1,MINI_2,MINI_3,MINI_4,MINI_6,MINI_5};
    return _0[0]?arenas[_0[3]%6]:races[_0[3]%16];
}
ResMgr::CourseOrder LANPlayInfo::getCrsOrder(){return ResMgr::mcOrder_1;}
LANTitle::LANTitle(JKRArchive *a){new(_0) LanPage(a,"LANTitle.blo",a,"Back2.blo");}
void LANTitle::start(){page(_0).start();}
void LANTitle::draw(const J2DGrafContext *g){page(_0).draw(g);}
int LANTitle::calc(){
    auto &p=page(_0);p.animate();
    auto pad=gpaKartPad[0];
    if(pad->testTrigger(KartGamePad::B))return 3;
    if(pad->testRepeat(KartGamePad::MAINSTICK_UP|KartGamePad::MAINSTICK_DOWN))p.selection^=1;
    return pad->testTrigger(KartGamePad::A)?int(1+p.selection):0;
}
LANEntry::LANEntry(JKRArchive *a,JKRArchive *b){new(_0) LanPage(a,"LANEntry.blo",b,"Back1.blo");}
void LANEntry::start(){page(_0).start();}
void LANEntry::draw(const J2DGrafContext *g){page(_0).draw(g);}
int LANEntry::calc(){
    page(_0).animate();
    if(gpaKartPad[0]->testTrigger(KartGamePad::B))return 2;
    return NetGameMgr::ptr()->getNetworkCubes()>1&&gpaKartPad[0]->testTrigger(KartGamePad::A)?1:0;
}
