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
    if(!colors&&mModel.getModelData())if(auto data=ObjUtility::getPtrMainArc(name))
        J3DAnmObjMaterial::setupTevRegAnmData(&colors,mModel.getModelData(),data);
}
void TBalloon::createModel(JKRSolidHeap *,u32){
    if(colors){ddMotion.attach(colors);ddMotion.setFrame(ddState[0]);}
    mModel.hide();
}
void TBalloon::calc(){
    if(ddHidden)return;
    PSMTXIdentity(mRotMtx);
    mRotMtx[0][3]=mPos.x;mRotMtx[1][3]=mPos.y;mRotMtx[2][3]=mPos.z;
}
void TBalloon::update(){
    if(!ddHidden)mModel.setBaseTRMtx(mRotMtx);
}
void TBalloon::viewCalc(u32 view){if(!ddHidden)GeographyObj::viewCalc(view);}
void TBalloon::setCurrentViewNo(u32 view){if(!ddHidden)GeographyObj::setCurrentViewNo(view);}

TBalloonManager::TBalloonManager():TMapObjHioNode(0x26af),mKartIdx(0),mIsWinning(false){
    setObjFlagNoCollision();
}
void TBalloonManager::reset(){resetObject();mIsWinning=false;ddSteal=0;}
void TBalloonManager::robRivalOfBalloon(u32 rival){
    if(rival!=mKartIdx&&rival<8)ddSteal=20;
}
void TBalloonManager::calc(){
    if(!ddRack)return;
    auto checker=RCMGetKartChecker(mKartIdx);
    auto g=GetGeoObjMgr();
    int count=g->isBalloonBattle()?checker->getBalloonNumber():
              g->isEscapeBattle()?int(checker->isRabbit()):checker->getRobberyItemNumber();
    if(count>8)count=8;
    auto &body=ObjUtility::getKartBodyMtx(mKartIdx);
    for(int i=0;i<8;i++){
        auto b=ddRack->ddBalloons[i];
        if(!b)continue;
        b->ddHidden=i>=count;
        if(b->ddHidden)continue;
        // Approximate the tether with a fan above and behind the kart.
        float side=44.f*(i-.5f*(count-1));
        float rise=155.f+(i&1)*28.f;
        if(ddSteal&&i==count-1)rise+=ddSteal*3.f;
        b->mPos.set(body[0][3]+body[0][0]*side-body[0][2]*80.f,
                    body[1][3]+rise,body[2][3]+body[2][0]*side-body[2][2]*80.f);
        b->mScale.set(1.f,1.f,1.f);
    }
    if(ddSteal)--ddSteal;
}
void ddGeoCreateBattleObjects(GeographyObjManager &g){
    colors=nullptr;
    TBalloonString::sSupervisor=new TBalloonSupervisor;
    int n=RCMGetManager()->getKartNumber();
    for(int k=0;k<n&&k<8;k++){
        auto mgr=g.balloons[k]=new TBalloonManager;
        mgr->mKartIdx=k;
        auto rack=mgr->ddRack=new TBalloonString;
        attach(g,mgr,144);
        attach(g,rack,141);
        for(int i=0;i<(g.isEscapeBattle()?1:8);++i){
            auto b=rack->ddBalloons[i]=new TBalloon;
            b->ddState[0]=k;
            attach(g,b,77);
        }
    }
}
