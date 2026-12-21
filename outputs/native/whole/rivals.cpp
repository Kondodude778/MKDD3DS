// Whole PAL rival controllers. The public headers keep opaque data arrays.
// Native state lives in those arrays, not at Gekko multiple-inheritance offsets.
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/KartChecker.h"
#include "Sato/RivalKart.h"
#include "Sato/stMath.h"
#include "Sato/RivalBodyCtrl.h"
#include "Sato/RivalItemCtrl.h"
#include "Sato/RivalSpeedCtrl.h"
#include "Sato/ObjUtility.h"
#include "Sato/ItemObjMgr.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/kartCtrl.h"
#include "Osako/kartPad.h"
#include "JSystem/JKernel/JKRHeap.h"
using JGeometry::TVec3f;
namespace {
struct Navigation {
    CLPointController line;
    TVec3f goal;
    float steering,angle;
    bool blocked,unstable;
    unsigned drift,swap,wall;
    bool initialized;
};
struct Drive { float accel,base,limit; bool stopped; RivalKart *kart; };
struct Use { ItemObj *item; unsigned delay,seed; bool front; };
static_assert(sizeof(Navigation)<=sizeof(RivalBodyCtrl::_20));
static_assert(sizeof(Drive)<=sizeof(RivalSpeedCtrl::_20));
static_assert(sizeof(Use)<=sizeof(RivalItemCtrl::_20));
Navigation &nav(RivalBodyCtrl *b){return *reinterpret_cast<Navigation*>(b->_20);}
Drive &drive(RivalSpeedCtrl *s){return *reinterpret_cast<Drive*>(s->_20);}
Use &use(RivalItemCtrl *i){return *reinterpret_cast<Use*>(i->_20);}
int rankOrder[8],topPlayer,lowestPlayer;
float distance[8],courseRatio,curveRatio;
int nKarts(){int n=RCMGetManager()->getKartNumber();return n>8?8:n;}
int nPlayers(){return RCMGetManager()->mRaceInfo->getPlayerKartNumber();}
KartGamePad *pad(RivalKart *k){return GetKartCtrl()->GetDriveCont(k->mNo);}
float clamp(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
unsigned randomStep(Use &u){u.seed=u.seed*1664525u+1013904223u;return u.seed>>9;}
void hold(RivalKart *k,u32 mask){if(auto p=pad(k))p->mButtons.mButton|=mask;}
void tap(RivalKart *k,u32 mask){if(auto p=pad(k))p->mButtons.mTrigger|=mask;}
int courseIndex(unsigned id){
    // PAL jump table 803621c0.
    static constexpr u8 index[]={2,1,6,0,5,10,19,4,9,7,12,13,11,19,14,19,15,3,8,19,19,19,19,19,19,19,19,16,17,18,19};
    return id-0x21u<sizeof index?index[id-0x21]:0;
}
int half(const u8 *p){return s16((p[0]<<8)|p[1]);}
}
u32 RivalBodyCtrl::sCommonFlgs;
RivalCtrlBase::RivalCtrlBase(RivalKart *kart):mRival(kart){}
bool RivalCtrlBase::isRival()const{
    auto info=RCMGetManager()->mRaceInfo;
    int k=mRival->mNo;
    return k>=nPlayers()&&(k==info->mRivalKarts[0]||k==info->mRivalKarts[1]);
}

RivalBodyCtrl::RivalBodyCtrl(RivalKart *k):RivalCtrlBase(k){new (_20) Navigation{};}
RivalBodyCtrl::~RivalBodyCtrl(){nav(this).~Navigation();}
void RivalBodyCtrl::reset(){
    topPlayer=lowestPlayer=-1;sCommonFlgs=0;
    for(int i=0;i<8;i++){rankOrder[i]=i;distance[i]=0;}
}
void RivalBodyCtrl::chkPlayerKartCondition(){
    // PAL 80243710 tests rank 1 among player karts and retains the last tie.
    sCommonFlgs&=~2u;topPlayer=lowestPlayer=-1;
    int last=1;
    for(int i=0;i<nPlayers()&&i<8;i++){
        auto c=RCMGetKartChecker(i);
        if(!c)continue;
        int rank=c->getRank();
        if(rank==1){sCommonFlgs|=2;topPlayer=i;}
        if(rank>=last){last=rank;lowestPlayer=i;}
    }
}
void RivalBodyCtrl::setRankArray(){
    int count=nKarts(),rank[8];
    for(int i=0;i<count;i++){
        auto check=RCMGetKartChecker(i);
        rank[i]=check&&check->getRank()>0?check->getRank():9;
        distance[i]=check?check->getTotalUnitDist():0;
        int j=i;
        while(j>0&&rank[rankOrder[j-1]]>rank[i]){rankOrder[j]=rankOrder[j-1];--j;}
        rankOrder[j]=i;
    }
}
void RivalBodyCtrl::resetBodyData(){
    auto &b=nav(this);
    b.goal.zero();b.steering=b.angle=0;
    b.blocked=b.unstable=false;b.drift=b.swap=b.wall=0;
}
void RivalBodyCtrl::init(){
    resetBodyData();
    auto &b=nav(this);
    b.line.reset();
    auto first=RCMGetCourse()->getFirstCLPoint(mRival->mNo);
    if(first&&first->getPrevPointNumber())b.line.init_ByCLPointPtr(first);
    resetPointData();
    b.initialized=true;
}
void RivalBodyCtrl::resetPointData(){
    auto &b=nav(this);
    b.drift=0;
    if(auto p=b.line.getNext())p->getPosition(&b.goal);
}
void RivalBodyCtrl::comebackRescure(CLPoint *p,bool advance){
    if(!p||!p->getPrevPointNumber())return;
    resetBodyData();
    nav(this).line.init_ByCLPointPtr(p);
    if(advance)doNextPoint(true);
    resetPointData();
}
void RivalBodyCtrl::chkBodyCondition(){
    if(!nav(this).initialized)mRival->Init();
    const auto status=mRival->mBody->mCarStatus;
    nav(this).blocked=(status&0x01580800u)!=0;
    nav(this).unstable=(status&0x05580c10u)!=0;
}
void RivalBodyCtrl::doNextPoint(bool force){
    auto &b=nav(this);
    CLPoint *p=b.line.getNext();
    if(!p||!p->getNextPointNumber())return;
    const auto &pos=mRival->mBody->mPos;
    if(force||b.line.chkIsOverFwPoint(pos)||b.line.chkArriveAtFwPoint(pos,100.f)){
        b.line.changeNextPoint();
        b.line.getNext()->getPosition(&b.goal);
    }
}
void RivalBodyCtrl::doColWallCtrl(){
    auto &b=nav(this);
    if(mRival->mBody->mBodyGround.getAttribute()==CrsGround::Attr_2){
        if(++b.wall>=30){
            if(auto p=GetKartCtrl()->GetKartCenterPtr(mRival->mNo))comebackRescure(p,true);
            b.wall=0;
        }
    }else b.wall=0;
}
// PAL 80245db0: correct the basis as a unit, keeping the physics
// origin and the offset used by the driver and kart meshes distinct.
void RivalBodyCtrl::doRotPose(TVec3f dir,float amount){
    auto body=mRival->mBody;
    if(dir.isZero())return;
    dir.normalize();
    dir.scale(body->mSpeedScale*amount);
    TVec3f forward=body->_308,right,up;
    forward.add(dir);
    if(forward.isZero())return;
    forward.normalize();
    right.cross(body->_2fc,forward);
    if(right.isZero())return;
    right.normalize();
    up.cross(forward,right);
    up.normalize();
    body->_2f0=right;body->_2fc=up;body->_308=forward;
    auto &m=body->_110;
    m[0][0]=right.x;m[1][0]=right.y;m[2][0]=right.z;
    m[0][1]=up.x;m[1][1]=up.y;m[2][1]=up.z;
    m[0][2]=forward.x;m[1][2]=forward.y;m[2][2]=forward.z;
    PSMTXCopy(m,body->mPlayerPosMtx);
    float offset=GetKartCtrl()->GetKartBodyOffset(mRival->mNo);
    for(int i=0;i<3;i++)body->mPlayerPosMtx[i][3]+=offset*m[i][1];
}
void RivalBodyCtrl::doRotPosSterr(const TVec3f &dir){
    TVec3f forward,cross;
    ObjUtility::getKartZdir(mRival->mNo,&forward);
    forward.y=0;forward.normalize();
    cross.cross(dir,forward);
    auto &b=nav(this);
    b.angle=JMAAtan2Radian(cross.length(),dir.dot(forward))*57.2957795f;
    if(b.angle<=7.f)b.angle=0;
    auto speed=mRival->getSpeedCtrl();
    if(b.angle<7.f||(b.angle>=15.f&&speed&&speed->getMaxSpeed()>60.f))
        doRotPose(dir,(mRival->mBody->mCarStatus&0x40)?.075f:.15f);
    b.steering=clamp((cross.y>0.f?1.f:-1.f)*.7f*b.angle/15.f,-1.f,1.f);
    if(auto p=pad(mRival))p->mMainStick.mX=b.steering;
}
void RivalBodyCtrl::doSterrCtrl(){
    auto &b=nav(this);
    if(!b.line.getNext()||b.blocked)return;
    doNextPoint(false);
    TVec3f dir;
    dir.sub(b.goal,mRival->mBody->mPos);dir.y=0;
    if(!dir.isZero()){dir.normalize();doRotPosSterr(dir);}
}
void RivalBodyCtrl::doDriftCtrl(){
    auto &b=nav(this);
    auto point=b.line.getNext();
    if(!point||!point->getPointData()||b.unstable){b.drift=0;return;}
    auto data=point->getPointData();
    if(data->driftDir&&b.angle>15.f&&mRival->mBody->mTouchNum>=2){
        if(!b.drift)tap(mRival,0x20);
        b.drift=1+data->driftDuration;
    }
    if(b.drift){hold(mRival,0x20);--b.drift;}
}
void RivalBodyCtrl::doChangeDriverCtrl(){
    auto &b=nav(this);
    if(b.swap){--b.swap;return;}
    auto mgr=GetItemObjMgr();
    if(!mgr||b.unstable)return;
    int id=mRival->mNo;
    u8 tandem=mgr->getNowTandemDriverNum(id);
    if(tandem<2&&!mgr->getKartEquipItem(id,tandem)&&mgr->getKartEquipItem(id,1-tandem)){
        tap(mRival,0x10);b.swap=60;
    }
}
// PAL 80245544, 802468e0 and 802468e4 are literal blr routines.
void RivalBodyCtrl::doStateFlgCtrl(){}
RivalAwardBodyCtrl::RivalAwardBodyCtrl(RivalKart *k):RivalBodyCtrl(k){}
void RivalAwardBodyCtrl::doDriftCtrl(){}
void RivalAwardBodyCtrl::doChangeDriverCtrl(){}
void RivalAwardBodyCtrl::doNextPoint(bool force){RivalBodyCtrl::doNextPoint(force);}
void RivalAwardBodyCtrl::doRotPosSterr(const TVec3f &d){RivalBodyCtrl::doRotPosSterr(d);}
RivalAward2ndBodyCtrl::RivalAward2ndBodyCtrl(RivalKart *k):RivalAwardBodyCtrl(k){}
void RivalAward2ndBodyCtrl::doNextPoint(bool force){RivalAwardBodyCtrl::doNextPoint(force);}
void RivalAward2ndBodyCtrl::doSterrCtrl(){RivalAwardBodyCtrl::doSterrCtrl();}

float RivalSpeedCtrl::sCrsLevelParam;
int RivalSpeedCtrl::sComStrengthState;
u8 RivalSpeedCtrl::sConfusedFightModeFlg;
u8 RivalSpeedCtrl::sComWeakPointSwapFlg;
void RivalSpeedCtrl::LoadCrsLevelParam(){
    // PAL 80246f54, 374-byte big-endian table in MRAM.arc.
    sCrsLevelParam=0;courseRatio=curveRatio=1;
    char name[]="/Enemy/EnemyKart.dat";
    auto data=static_cast<const u8*>(ObjUtility::getPtrMainArc(name));
    if(!data||half(data)!=3||half(data+2)!=3||half(data+4)!=20)return;
    unsigned level=unsigned(RCMGetManager()->getRaceLevel());
    int index=courseIndex(RCMGetCourse()->getCourseID());
    data+=6+2*((level>2?2:level)*60+3*index);
    sCrsLevelParam=half(data);
    courseRatio=.01f*half(data+2);
    curveRatio=.01f*half(data+4);
}
namespace {
// PAL 8024704c builds the list once before any speed controller.
// Draw without replacement and retain the assigned rank across a retry.
u8 startRank[8],pool[8];
int available;
void assignRank(int k){
    if(unsigned(k)>=8)return;
    auto info=RCMGetManager()->mRaceInfo;
    if(k<nPlayers()){startRank[k]=nKarts()-k;return;}
    for(int i=0;i<2;i++)if(k==info->mRivalKarts[i]){
        startRank[k]=RivalSpeedCtrl::sComStrengthState==2?1:1+(i^int(RivalSpeedCtrl::sComWeakPointSwapFlg));
        return;
    }
    if(!available){startRank[k]=8;return;}
    int pick=stGetRnd(2)->getRandomMax(available-1);
    startRank[k]=pool[pick];
    --available;
    for(int i=pick;i<available;i++)pool[i]=pool[i+1];
}
}
void RivalSpeedCtrl::ResetInit(){
    auto info=RCMGetManager()->mRaceInfo;
    sComStrengthState=1;
    sComWeakPointSwapFlg=0;
    int human=0,com=0;
    for(int i=0;i<nKarts();i++){
        int &best=i<nPlayers()?human:com;
        if(info->mPointTable[i]>best)best=info->mPointTable[i];
    }
    int a=info->mRivalKarts[0],b=info->mRivalKarts[1];
    if(human-com<=-5){
        sComStrengthState=0;
        if(unsigned(a)<8&&unsigned(b)<8)sComWeakPointSwapFlg=info->mPointTable[a]>info->mPointTable[b];
    }else if(info->getRaceLevel()!=LVL_50CC&&human-com>=4)sComStrengthState=2;
    int reserved=(a>=0)+(b>=0);
    available=0;
    for(int r=reserved+1;r<=nKarts()-nPlayers();r++)pool[available++]=r;
}
void RivalSpeedCtrl::StartInit(){
    sConfusedFightModeFlg=0;
    ResetInit();
}
RivalSpeedCtrl::RivalSpeedCtrl(RivalKart *k):RivalCtrlBase(k),mMaxSpeed(0),mOffsetMaxSpeed(0){
    new (_20) Drive{};drive(this).kart=k;
    assignRank(k->mNo);
    // PAL acceleration per kart ID at 80362160.
    static constexpr float rates[]={.75f,.5f,1,1.5f,1,1.5f,.75f,.5f,.75f,.5f,.75f,1.5f,1,1.5f,1,.75f,1,1.5f,.5f,1.5f,.75f};
    unsigned id=RCMGetManager()->getKartInfo(k->mNo)->getKartID();
    drive(this).accel=id<21&&!sConfusedFightModeFlg?rates[id]:2.f;
}
void RivalSpeedCtrl::reset(){
    Drive &d=drive(this);
    d.stopped=false;d.base=d.limit=GetKartCtrl()->GetMaxSpeed(mRival->mNo);
    mMaxSpeed=mOffsetMaxSpeed=0;
}
void RivalSpeedCtrl::init(){
    reset();
    if(!sConfusedFightModeFlg)initStartDash();
}
void RivalSpeedCtrl::initStartDash(){
    // 80247348, tables 80361fec..803620ab. Only the two seeded
    // rivals compare a random draw. Other entrants compare against zero.
    static constexpr float dash[3][8]={
        {},{1,.9f,.5f,.2f},{1,1,1,.8f,.6f,.3f}
    };
    static constexpr float spin[3][8]={
        {0,0,0,0,.1f,.3f,.6f,.7f},{0,0,0,0,0,0,.2f,.3f},{}
    };
    int k=mRival->mNo;
    if(k<nPlayers()||unsigned(k)>=8)return;
    unsigned rank=startRank[k]-1;
    if(rank>=8)return;
    unsigned level=RCMGetManager()->getRaceLevel();
    if(level>2)level=2;
    float roll=stGetRnd(2)->get_ufloat_1();
    bool seeded=isRival();
    auto &result=mRival->mBody->_5c2;
    result=0;
    if((seeded?roll:0.f)<dash[level][rank]||dash[level][rank]>=1.f){
        result=1;
        mMaxSpeed=drive(this).limit;
    }else if(!seeded&&spin[level][rank]>0)result=2;
}
void RivalSpeedCtrl::doAccelCtrl(){if(!drive(this).stopped)mMaxSpeed+=drive(this).accel;}
void RivalSpeedCtrl::clampMaxSpeed(){
    if(mMaxSpeed>drive(this).limit)mMaxSpeed=drive(this).limit;
}
void RivalSpeedCtrl::stop(){drive(this).stopped=true;mMaxSpeed=0;}
void RivalSpeedCtrl::doPlayerDistSpeedCtrl(){
    if(lowestPlayer<0||mRival->mNo<nPlayers())return;
    int target=topPlayer>=0?topPlayer:lowestPlayer;
    mOffsetMaxSpeed=clamp((distance[target]-distance[mRival->mNo])*courseRatio,-1.f,1.f)*sCrsLevelParam;
}
void RivalSpeedCtrl::doCurveDegSpdCtrl(){
    auto &b=nav(mRival->mBodyCtrl);
    drive(this).limit*=1-clamp((b.angle-15.f)/150.f,0,.35f)*clamp(curveRatio,0,1);
}
void RivalSpeedCtrl::doSpeedCtrl(){
    auto &d=drive(this);
    if(d.stopped)return;
    hold(mRival,0x100);
    d.base=GetKartCtrl()->GetMaxSpeed(mRival->mNo);
    mOffsetMaxSpeed=0;
    doPlayerDistSpeedCtrl();
    d.limit=d.base+mOffsetMaxSpeed;
    if(d.limit<0)d.limit=0;
    doCurveDegSpdCtrl();
    if(!nav(mRival->mBodyCtrl).blocked)doAccelCtrl();
    clampMaxSpeed();
}
RivalAwardDemoSpeedCtrl::RivalAwardDemoSpeedCtrl(RivalKart *k):RivalSpeedCtrl(k),_4c{}{}
void RivalAwardDemoSpeedCtrl::reset(){RivalSpeedCtrl::reset();__builtin_memset(_4c,0,sizeof _4c);}
void RivalAwardDemoSpeedCtrl::initStartDash(){drive(this).kart->mBody->_5c2=0;}
void RivalAwardDemoSpeedCtrl::doAccelCtrl(){mMaxSpeed+=1;}
void RivalAwardDemoSpeedCtrl::stop(){_4c[2]=1;}
void RivalAwardDemoSpeedCtrl::stop_immediately(){_4c[3]=1;}
void RivalAwardDemoSpeedCtrl::doAccelMaxSpdCtrl(){
    drive(this).limit=30.f;
    doAccelCtrl();clampMaxSpeed();
}
void RivalAwardDemoSpeedCtrl::doSpeedCtrl(){
    unsigned ticks=_4c[0]+256*_4c[1];
    if(_4c[2]&&!_4c[3]){
        ++ticks;_4c[0]=u8(ticks);_4c[1]=u8(ticks>>8);
        if(ticks>=300)_4c[3]=1;
    }
    if(_4c[3]){mMaxSpeed=0;return;}
    hold(drive(this).kart,0x100);
    // The recovered header omits the virtual qualifier at PAL slot 0x34.
    if(RCMGetManager()->isAwardDemoMode()&&drive(this).kart->mNo!=0)
        static_cast<RivalAwardDemo2ndSpeedCtrl*>(this)->doAccelMaxSpdCtrl();
    else doAccelMaxSpdCtrl();
}
RivalAwardDemo2ndSpeedCtrl::RivalAwardDemo2ndSpeedCtrl(RivalKart *k):RivalAwardDemoSpeedCtrl(k),_50{}{}
RivalAwardDemo2ndSpeedCtrl::~RivalAwardDemo2ndSpeedCtrl()=default;
void RivalAwardDemo2ndSpeedCtrl::reset(){RivalAwardDemoSpeedCtrl::reset();__builtin_memset(_50,0,sizeof _50);}
void RivalAwardDemo2ndSpeedCtrl::set_speeddown(){_50[0]=1;}
void RivalAwardDemo2ndSpeedCtrl::doAccelCtrl(){} // PAL 8024838c
void RivalAwardDemo2ndSpeedCtrl::doAccelMaxSpdCtrl(){
    TVec3f delta;
    delta.sub(nav(drive(this).kart->mBodyCtrl).goal,drive(this).kart->mBody->mPos);
    drive(this).limit=clamp(delta.length()*.05f,1.f,30.f);
    if(_50[0]){mMaxSpeed*=.95f;_50[0]=0;}
    else mMaxSpeed+=1.f;
    clampMaxSpeed();
}
RivalStaffRollDemoSpeedCtrl::RivalStaffRollDemoSpeedCtrl(RivalKart *k):RivalAwardDemoSpeedCtrl(k),_50{}{}
RivalStaffRollDemoSpeedCtrl::~RivalStaffRollDemoSpeedCtrl()=default;
void RivalStaffRollDemoSpeedCtrl::reset(){RivalAwardDemoSpeedCtrl::reset();mMaxSpeed=60;_50[0]=0;}
void RivalStaffRollDemoSpeedCtrl::stop_immediately(){_50[0]=1;}
void RivalStaffRollDemoSpeedCtrl::doSpeedCtrl(){if(_50[0])mMaxSpeed=0;else hold(drive(this).kart,0x100);}

RivalItemCtrl::RivalItemCtrl(RivalKart *k):RivalCtrlBase(k){new (_20) Use{};}
RivalItemCtrl::~RivalItemCtrl()=default;
void RivalItemCtrl::reset(){use(this)={nullptr,0,unsigned(mRival->mNo)+1,false};}
void RivalItemCtrl::init(){reset();}
void RivalItemCtrl::setThrowFlg(bool canThrowBack){
    auto &u=use(this);
    auto checker=RCMGetKartChecker(mRival->mNo);
    u.front=!canThrowBack||((!checker||checker->getRank()!=1)&&randomStep(u)>=1677722u);
}
void RivalItemCtrl::startItem(ItemObj *item){
    auto &u=use(this);
    u.item=item;
    const unsigned id=item->getKind();
    setThrowFlg(id!=3&&id!=4);
    // PAL dispatch 80361d18 and the individual initItem routines.
    unsigned minimum=30,range=90;
    switch(id){
    case 2:case 10:case 11:case 13:case 14:range=30;break;
    case 3:case 4:case 15:minimum=0;range=240;break;
    case 5:case 6:case 7:case 18:minimum=60;range=180;break;
    case 12:minimum=60;range=60;break;
    }
    u.delay=minimum+unsigned(float(range+1)*(float(randomStep(u))/8388608.f));
}
void RivalItemCtrl::triggerButton(){tap(mRival,GetKartCtrl()->getKartPad(mRival->mNo)->mItemMask);}
void RivalItemCtrl::triggerButtonStickFront(float amount){triggerButton();if(auto p=pad(mRival))p->mMainStick.mY=amount;}
void RivalItemCtrl::triggerButtonStickBack(float amount){triggerButtonStickFront(-amount);}
void RivalItemCtrl::doItemCtrl(){
    if((mRival->mBody->mGameStatus&0x20)||nav(mRival->mBodyCtrl).blocked)return;
    auto mgr=GetItemObjMgr();
    if(!mgr)return;
    auto item=mgr->getKartEquipItem(mRival->mNo);
    auto &u=use(this);
    if(!item){u.item=nullptr;return;}
    if(item!=u.item)startItem(item);
    if(item->getState()!=ItemObj::StateEquip||nav(mRival->mBodyCtrl).swap>30)return;
    if(u.delay){--u.delay;return;}
    switch(item->getKind()){
    case 0:case 1:case 2:case 3:case 4:case 8:case 9:case 11:case 15:case 17:case 19:case 21:
        if(u.front)triggerButtonStickFront(1);else triggerButtonStickBack(1);
        break;
    default:triggerButton();break;
    }
    u.delay=30;
}
