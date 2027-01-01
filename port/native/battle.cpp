// DD_BATTLE263
// Native battle attachment pass. KartChecker owns the score, including
// theft and restarts. Do not maintain a second counter in the render graph.
#include "Sato/GeographyObjMgr.h"
#include "Sato/ObjUtility.h"
#include "Kaneshige/RaceMgr.h"

namespace {
J3DAnmTevRegKey *colors;
void attach(GeographyObjManager &g,GeographyObj *o,int slot){
    o->_110=slot;
    if(!g.representatives[slot])g.representatives[slot]=o;
    g.contactLists[0].append(&o->mObjLink);
    o->mModel.show();
}
}
TBalloonSupervisor::~TBalloonSupervisor(){
    if(TBalloonString::sSupervisor==this)TBalloonString::sSupervisor=nullptr;
}
void TBalloonSupervisor::reset(){
    for(auto l=ddStrings.getFirst();l;l=l->getNext())l->getObject()->reset();
}
void TBalloonSupervisor::calc(){
    for(auto l=ddStrings.getFirst();l;l=l->getNext())l->getObject()->calc();
}
TBalloonString::TBalloonString():TMapObjHioNode(0x26ad),ddState{},ddBalloons{},ddLink(this){
    setObjFlagNoCollision();
    sSupervisor->ddStrings.append(&ddLink);
}
void TBalloonString::reset(){
    resetObject();
    for(auto b:ddBalloons)if(b)b->ddHidden=true;
}
void TBalloonString::calc(){
    bool visible=false;
    for(auto b:ddBalloons)if(b&&!b->ddHidden)visible=true;
    if(visible)clrObjFlagHidding();else setObjFlagHidding();
}
TBalloon::TBalloon():GeographyObj(0x26ae),ddState{},ddHidden(true){
    setObjFlagMainResource();setObjFlagSimpleDraw();setObjFlagNoCollision();
}
TBalloon::~TBalloon()=default;
void TBalloon::reset(){resetObject();ddHidden=true;}
void TBalloon::loadAnimation(){
    char name[]="/Objects/MiniGame_Balloon.brk";
    if(!colors&&mModel.getModelData())if(auto data=ObjUtility::getPtrCourseArc(name))
        J3DAnmObjMaterial::setupTevRegAnmData(&colors,mModel.getModelData(),data);
}
void TBalloon::createModel(JKRSolidHeap *,u32){
    mModel.setSimpleTevReg(0);
    if(colors){ddMotion.attach(colors);ddMotion.setFrame(ddState[0]);}
    mModel.hide();
}
void TBalloon::calc(){
    if(ddHidden)return;
    PSMTXIdentity(mRotMtx);
    JGeometry::TVec3f up,right,front;
    __builtin_memcpy(&up.x,ddState+4,12);
    if(up.squared()>.5f){
        right.set(up.y,-up.x,0.f);
        if(right.squared()>1.e-6f)right.normalize();else right.set(1,0,0);
        front.cross(right,up);
        mRotMtx[0][0]=right.x;mRotMtx[1][0]=right.y;mRotMtx[2][0]=right.z;
        mRotMtx[0][1]=up.x;mRotMtx[1][1]=up.y;mRotMtx[2][1]=up.z;
        mRotMtx[0][2]=front.x;mRotMtx[1][2]=front.y;mRotMtx[2][2]=front.z;
    }
    mRotMtx[0][3]=mPos.x;mRotMtx[1][3]=mPos.y;mRotMtx[2][3]=mPos.z;
}
void TBalloon::update(){
    if(!ddHidden)mModel.setBaseTRMtx(mRotMtx);
}
void TBalloon::viewCalc(u32 view){if(!ddHidden)GeographyObj::viewCalc(view);}
void TBalloon::setCurrentViewNo(u32 view){if(!ddHidden)GeographyObj::setCurrentViewNo(view);}

#include "Sato/JPEffectMgr.h"
static bool taken263[8];
static void ddResetCord247(unsigned);
TBalloonManager::TBalloonManager():TMapObjHioNode(0x26af),mKartIdx(0),mIsWinning(false){
    setObjFlagNoCollision();
}
void TBalloonManager::reset(){resetObject();ddResetCord247(mKartIdx);mIsWinning=false;ddSteal=0;}
void TBalloonManager::robRivalOfBalloon(u32 rival){
    if(rival!=mKartIdx&&rival<8){ddSteal=20;taken263[rival]=true;}
}
#include "Sato/StringObj.h"
#include <math.h>
namespace {
using V247 = JGeometry::TVec3f;
// Each life has its own three nodes. The manager lives in the same race
// heap as the visible model, and the table is rebound at each race creation.
struct Cord247 {
    ExStringNodeManager *nodes;
    bool live;
};
static Cord247 cords247[8][3];
// Detached balloons use spare models in the same rack. No extra score owner,
// collision, allocations or attachment to a kart that has already retired.
struct Flight263 {
    float start;
    unsigned sound;
};
static Flight263 flight263[8][3];
static void resetFlight263(unsigned k){
    for(auto &f:flight263[k])f={};
    taken263[k]=false;
}
static void pop263(TBalloon *b,unsigned sound){
    static const char *const tint[]={
        "mk_balloon_red","mk_balloon_blue","mk_balloon_green","mk_balloon_yellow",
        "mk_balloon_pink","mk_balloon_orange","mk_balloon_lightb","mk_balloon_purple"};
    if(auto mgr=JPEffectMgr::getEffectMgr()){
        const char *fx[]={"mk_balloon_a","mk_balloon_b",tint[b->ddState[0]&7]};
        for(auto name:fx)if(auto e=mgr->createEmt(name,b->mPos))e->setGlobalScale(b->mScale);
    }
    if(auto sm=b->getSoundMgr())sm->setSe(sound);
    b->ddHidden=true;
}
static void fly263(TBalloon *b,TBalloon *live,Cord247 &q,Flight263 &f,unsigned lost){
    if(!b)return;
    if(lost){
        b->ddHidden=false;
        b->mPos=live->mPos;b->mScale=live->mScale;
        __builtin_memcpy(b->ddState+4,live->ddState+4,12);
        // Preserve a little sideways drift from the cord. Its last node
        // also contains the vertical impulse for the NEXT tethered tick.
        b->mVel.scale(.22f,q.nodes->_34[2].mVel);
        b->mVel.y=2.f;
        f={b->mPos.y,lost};
        return;
    }
    if(!f.sound)return;
    b->mVel.x*=.87f;b->mVel.z*=.87f;
    b->mVel.y=b->mVel.y*.90f+1.65f;
    b->mPos.add(b->mVel);
    if(b->mPos.y-f.start>=150.f){
        pop263(b,f.sound);f={};
    }
}
static void ddBindCords247(unsigned k,bool active){
    resetFlight263(k);
    for(auto &q:cords247[k]){
        q={};
        if(active)q.nodes=new ExStringNodeManager(3,30.f,false,false,0);
    }
}
}
static void ddResetCord247(unsigned k){
    if(k<8){resetFlight263(k);for(auto &q:cords247[k])q.live=false;}
}
void TBalloonManager::calc(){
    if(!ddRack||mKartIdx>=8||!GetGeoObjMgr()->isBalloonBattle())return;
    auto rm=RCMGetManager();
    auto info=rm->getKartInfo(mKartIdx);
    int count=RCMGetKartChecker(mKartIdx)->getBalloonNumber();
    if(count>3)count=3;
    // PAL 8027eedc/ef58, anchor and rope tables at 80368030/60.
    const bool tall=info->getDriverCharID(0)==20||info->getDriverCharID(1)==20;
    const float h[]={70,80,100,120},z[]={-25,-20,-30,-30};
    unsigned row=unsigned(info->getKartWeight())+tall;
    if(row>3)row=3;
    V247 hook,front;
    ObjUtility::getKartPos(mKartIdx,&hook);
    ObjUtility::getKartZdir(mKartIdx,&front);
    float d=front.x*front.x+front.z*front.z;
    if(!(d>1e-6f)){front.set(0,0,1);d=1;}
    float inv=1.f/__builtin_sqrtf(d);
    float fx=front.x*inv,fz=front.z*inv;
    hook.x+=fx*z[row];hook.y+=h[row]+(mIsWinning?30.f:0.f);hook.z+=fz*z[row];
    const float length=(tall?180.f:100.f)/3.f;
    const float power=rm->isAbleStart()?20.f:5.f;
    for(int i=0;i<3;i++){
        auto b=ddRack->ddBalloons[i];
        auto &q=cords247[mKartIdx][i];
        if(!b||!q.nodes)continue;
        b->ddHidden=i>=count;
        unsigned lost=b->ddHidden&&q.live&&!taken263[mKartIdx]?(count<=0&&i==0?0x40076u:0x40075u):0;
        fly263(ddRack->ddBalloons[3+i],b,q,flight263[mKartIdx][i],lost);
        if(b->ddHidden){q.live=false;continue;}
        const float side=.4f*(i-.5f*(count-1));
        const float gain=1.f/__builtin_sqrtf(1.f+side*side);
        V247 dir;dir.set(side*fz*gain,gain,-side*fx*gain);
        auto &n=*q.nodes;
        V247 delta;delta.sub(hook,n._34[0].mPos);
        if(!q.live||!(delta.squared()<450.f*450.f)){
            n.resetNodeAll(&hook);
            n.setNodeLengthAll(length);
            n._24=1.f;n._20=.9f;n._1c=-.3f;
            for(int j=0;j<3;j++){
                auto &p=n._34[j];
                p._30=0;
                p.mPos.scale(j*length,dir);p.mPos.add(hook);
            }
            q.live=true;
        }
        // PAL 8027f080: constrain first, re-anchor, then push the tail.
        n.calc();n.setNodePos(0,hook);
        V247 v;v.scale(power,dir);n.addNodeVel(2,v);
        b->mPos=n._34[2].mPos;
        V247 up;up.sub(b->mPos,n._34[1].mPos);
        if(up.squared()>1e-6f)up.normalize();else up=dir;
        __builtin_memcpy(b->ddState+4,&up.x,12);
        b->mScale.set(.35f,.35f,.35f);
    }
    taken263[mKartIdx]=false;
    if(ddSteal)--ddSteal;
}

void ddGeoCreateBattleObjects(GeographyObjManager &g){
    colors=nullptr;
    TBalloonString::sSupervisor=new TBalloonSupervisor;
    int n=RCMGetManager()->getKartNumber();
    for(int k=0;k<n&&k<8;k++){
        auto mgr=g.balloons[k]=new TBalloonManager;
        mgr->mKartIdx=k;ddBindCords247(k,g.isBalloonBattle());
        auto rack=mgr->ddRack=new TBalloonString;
        attach(g,mgr,144);
        attach(g,rack,141);
        for(int i=0;i<(g.isEscapeBattle()?1:8);++i){
            auto b=rack->ddBalloons[i]=new TBalloon;
            b->ddState[0]=k;
            attach(g,b,77);
            if(i>=3&&i<6&&g.isBalloonBattle())b->createSoundMgr();
        }
    }
}

// The race heap owns this storage. Never walk a previous course list.
void ddResetBalloon227(){
    TBalloonString::sSupervisor=nullptr;
}
