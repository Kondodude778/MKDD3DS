// ARM item families absent from the recovered source. Reuse the shared PAL
// state, collision and model interfaces. Flight tuning, fuses, and chain
// motion are provisional and need in-race comparison.
#include "Sato/ItemBomb.h"
#include "Sato/ItemBanana.h"
#include "Sato/ItemThunder.h"
#include "Sato/ItemWanWan.h"
#include "Sato/AnmController.h"
#include "Sato/ObjUtility.h"
#include "Sato/JPEffectMgr.h"
#include "Kaneshige/RaceMgr.h"
#include "Yamamoto/kartCtrl.h"
using JGeometry::TVec3f;
namespace {
struct Clips {
    J3DAnmTransform *bones[3];
    J3DMtxCalc *calc[3];
    unsigned count;
    void load(J3DModelData *model,const char *a,const char *b,const char *c=nullptr){
        *this={};
        const char *paths[]={a,b,c};
        for(auto name:paths){
            if(!model||!name)return;
            auto data=ObjUtility::getPtrMainArc(const_cast<char*>(name));
            if(!data)return;
            J3DAnmObjTrans::setupTransAnmData(bones+count,calc+count,model,data);
            if(!calc[count])return;
            ++count;
        }
    }
};
Clips banana,big,bomb,wan;
struct Motion {
    AnmController controller;
    unsigned count=0;
    void init(ItemObj &o,Clips &c,JKRSolidHeap *heap,u32 views,u32 flags){
        if(!c.count){o.ItemObj::createModel(heap,views,flags);return;}
        o.mModel.createDifferedModel(heap,views,flags|0x1000200,true);
        count=c.count;
        controller.InitRegistration(count,&o.mModel);
        for(unsigned i=0;i<count;i++){
            controller.RegisterTrans(i,c.bones[i],c.calc[i]);
            controller.getFrameCtrl(i)->setAttribute(2);
        }
        controller.ChangeTransAnm(0);
    }
    void update(ItemObj &o,unsigned index){
        if(count){
            if(index>=count)index=0;
            if(controller.getNowTransNo()!=index)controller.ChangeTransAnm(index);
            controller.FrameProc();
            controller.SetAnimation();
        }
        o.ItemObj::update();
    }
};
template<class T> Motion &motion(T &o){return *static_cast<Motion*>(o.ddMotion);}
template<class T> void prepare(T &o){
    o.ddMotion=new Motion;
    o.mJuggle=new ItemJuggle(&o);
    o.mBuild=new ItemBuild(&o);
}
void resetItem(ItemObj &o,int reaction,float height,float rebound,float wall){
    o.resetObject();o.mKartReaction=reaction;o.mHeightOffset=height;
    o._28=rebound;o._2c=wall;o.mLerpRatio=.2f;o.mMaxVel=15.f;
    if(o.mBounds)o.mBounds->setScale(1.f);
}
void equip(ItemObj &o){
    o.mEquipFlags=0;o.mVel.zero();o._34={0,0,0,1};
    if(o.mMulti)o.mMulti->ParamInit(JGeometry::TVec3s(0,0,0));
    else o.mpHandAnmMtx=o.getHandAnmMtx();
}
void tick(ItemObj &o,float equipScale=1.f){
    if(!o.tstAnyObjectHitting()){
        if(o.mState==1||o.mState==5)o.doEquipScaleUp(equipScale);
        else if(o.mState==4||o.mState==6){o.doFallScaling();o.setScaleCol(o.mEquipScale);}
        else if(o.mState==7)o.doForceDisappearScaleDown();
        else if(o.mState==2||o.mState==3)o.calcScale(equipScale,1.f,1.05f);
    }
    o.ItemObj::doUniv();
}
void launch(ItemObj &o,bool backwards,float speed,float lift){
    TVec3f v,kart;
    o.setInitThrowDir(&v,lift,false);
    v.scale(speed);
    if(backwards){v.x=-v.x;v.z=-v.z;}
    ObjUtility::getKartVel(o.mOwnerNum,&kart);
    v.add(kart);
    o.mEquipFlags=~0u;
    o.initCommonMoveFall(v);
    o.setFrameNoColKart(30,false);
}
void finish(ItemObj &o){o.mEquipFlags=0;o._12c&=~3u;o.mState=10;o.initEnd();}
void vanish(ItemObj &o){
    o.mEquipFlags=0;o._12c&=~3u;o.mVel.zero();
}
void shrink(ItemObj &o){
    o.doForceDisappearScaleDown();o.mModel.setBaseScale(o.mDisScaleAnm);
    if(o.mWaitFrame>=12)finish(o);
}
JSUList<GeoObjSupervisor> thunderTargets;
}
ItemBanana::ItemBanana(u32 k):ItemObj(k){prepare(*this);reset();}
ItemBanana::~ItemBanana()=default;
void ItemBanana::reset(){resetItem(*this,0,20,0,.2f);}
const char *ItemBanana::getBmdFileName(){return "/Item/item_banana.bmd";}
u32 ItemBanana::getModelDataAppendLoadFlg(){return 0x1000200;}
void ItemBanana::loadAnmData(J3DModelData *m){
    banana.load(m,"/Item/item_banana_a.bck","/Item/item_banana_b.bck","/Item/item_banana_die.bck");
}
void ItemBanana::createModel(JKRSolidHeap *h,u32 v,u32 f){motion(*this).init(*this,banana,h,v,f);}
void ItemBanana::createColModel(J3DModelData *){createBoundSphere(mItemKind==4?70.f:20.f,1.f);}
void ItemBanana::update(){motion(*this).update(*this,mState==8?2:(mTransferFlags&2)?1:0);}
void ItemBanana::doUniv(){tick(*this);}
void ItemBanana::initEquip(){equip(*this);}
void ItemBanana::doEquip(){mMulti->MoveEquip();}
// PAL 8021abcc. Normal use drops behind the kart. Compensate for
// lateral distance from the passenger hand to the kart center.
void ItemBanana::initRelease(){
    mEquipFlags=~0u;
    _12c|=3;
    if(mItemKind==15)_12c&=~1u;
    setFrameNoColKart(10,false);
    QuatRotY((2*getItemRnd()->get_ufloat_1()-1)*3.14f,&_44);
    ObjUtility::getKartZdir(mOwnerNum,&mVel);
    mVel.scale(-mMaxVel);
    TVec3f side;
    float len=0;
    getCompVecLength(side,len);
    if(len>0){side.scale(len*3.f/__builtin_sqrtf(360.f));mVel.add(side);}
    _240=mVel;
}
void ItemBanana::initSpRelease(){
    mMaxVel=50;
    setInitThrowDir(&_240,.5f,false);
    calcBananaFirstQuat(_240);
    mVel.scale(mMaxVel,_240);
    mEquipFlags=~0u;
    _12c|=3;
    if(mItemKind==15)_12c&=~1u;
    setFrameNoColKart(10,false);
}
void ItemBanana::doRelease(){moveFall();}
void ItemBanana::doSpRelease(){doRelease();}
void ItemBanana::initDisappear(){vanish(*this);}
void ItemBanana::doDisappear(){shrink(*this);}
void ItemBanana::doFall(){moveFall();}
void ItemBanana::moveNormal(CrsGround &ground){moveCommonAttr(ground,true);}
float ItemBanana::getItemBoundRatio()const{return _2c;}
const bool ItemBanana::checkKartColDisappear(int){return mState!=8;}
void ItemBanana::initOccur(const TVec3f &p,const TVec3f &v){ItemObj::initOccur(p,v);}
ItemBananaBig::ItemBananaBig(u32 k):ItemBanana(k){reset();}
void ItemBananaBig::reset(){resetItem(*this,1,70,0,.2f);}
const char *ItemBananaBig::getBmdFileName(){return "/Item/item_banana_sp.bmd";}
void ItemBananaBig::loadAnmData(J3DModelData *m){
    big.load(m,"/Item/item_banana_sp_a.bck","/Item/item_banana_sp_b.bck","/Item/item_banana_sp_die.bck");
}
void ItemBananaBig::createModel(JKRSolidHeap *h,u32 v,u32 f){motion(*this).init(*this,big,h,v,f);}
void ItemBananaBig::doUniv(){tick(*this,.7f);}
void ItemBananaBig::initEquip(){equip(*this);}
void ItemBananaBig::callHitItemSound(ItemObj*){if(mSoundMgr)mSoundMgr->setSe(0x4005f);}
ItemObj::ItemColFlag ItemBananaBig::calcColReaction(ItemObj *o){return o->getKind()==3?cColFlag_0:ItemObj::calcColReaction(o);}
void ItemBananaBig::initDisappear(){vanish(*this);}

J3DAnmTextureSRTKey *ItemFakeItemBox::mAnmTex;
J3DAnmTexPattern *ItemFakeItemBox::sTexPattern;
ItemFakeItemBox::ItemFakeItemBox(u32 k):ItemBanana(k){__builtin_memset(_2b0,0,sizeof _2b0);createBoundSphere(40,1);reset();}
void ItemFakeItemBox::reset(){resetItem(*this,4,100,0,.2f);}
const char *ItemFakeItemBox::getBmdFileName(){return "/Item/niseItembox.bmd";}
void ItemFakeItemBox::loadAnmData(J3DModelData *m){
    if(!m)return;
    J3DAnmObjMaterial::setupTexPatternAnmData(&sTexPattern,m,ObjUtility::getPtrMainArc("/Item/niseItembox.btp"));
    J3DAnmObjMaterial::setupTexSRTAnmData(&mAnmTex,m,ObjUtility::getPtrMainArc("/Item/niseItembox.btk"));
}
void ItemFakeItemBox::createModel(JKRSolidHeap *h,u32 v,u32 f){
    mModel.createDifferedModel(h,v,f|0x1000200,true);
    auto mat=new J3DAnmObjMaterial;
    mat->setExModel(&mModel);
    if(mAnmTex)mat->attach(mAnmTex);
    if(sTexPattern)mat->attach(sTexPattern);
    __builtin_memcpy(_2b0,&mat,sizeof mat);
}
void ItemFakeItemBox::doUniv(){
    J3DAnmObjMaterial *mat;
    __builtin_memcpy(&mat,_2b0,sizeof mat);
    if(mat)mat->anmFrameProc();
    tick(*this,.6f);
}
void ItemFakeItemBox::initEquip(){equip(*this);}
void ItemFakeItemBox::callHitItemSound(ItemObj*){if(mSoundMgr)mSoundMgr->setSe(0x4005f);}
void ItemFakeItemBox::moveNormal(CrsGround &g){moveCommonAttr(g,true);}
ItemObj::ItemColFlag ItemFakeItemBox::calcColReaction(ItemObj *o){return ItemObj::calcColReaction(o);}
void ItemFakeItemBox::initDisappear(){vanish(*this);}
void ItemFakeItemBox::doDisappear(){shrink(*this);}
const bool ItemFakeItemBox::checkKartColDisappear(int){return mState!=8;}
float ItemFakeItemBox::getForceEfctOffsetScale()const{return .6f;}
void ItemFakeItemBox::initFall(){ItemObj::initFall();}

BombEffectObj::BombEffectObj():mBlastBound(new ObjColSphere(1,1)),mSphere2(new ObjColSphere(1,1)),mObjSndMgr(nullptr){reset();}
BombEffectObj::~BombEffectObj(){delete mBlastBound;delete mSphere2;}
void BombEffectObj::reset(){_4=0;_10.zero();mBlastBound->setRadius(0);mSphere2->setRadius(0);}
void BombEffectObj::init(const JGeometry::TMtx34f &m,u8 type,float scale){
    _4=0;_10.set(m.mMtx[0][3],m.mMtx[1][3],m.mMtx[2][3]);
    mBlastBound->setScale(scale);mSphere2->setScale(scale);
    mBlastBound->setRadius(40);mSphere2->setRadius(type?350:250);
    if(GetJPAMgr())GetJPAMgr()->createEmt("mk_bomb",_10);
}
bool BombEffectObj::execute(){
    ++_4;
    float progress=_4>=10?1.f:.1f*_4;
    mBlastBound->setRadius(_4>20?0:mSphere2->getRadius()*progress);
    return _4>=30;
}
ItemBomb::ItemBomb(u32 k):ItemObj(k){prepare(*this);createBoundSphere(30,1);reset();}
void ItemBomb::reset(){resetItem(*this,8,30,.3f,.5f);mBounds->setRadius(30);}
const char *ItemBomb::getBmdFileName(){return "/Item/item_bomb_L.bmd";}
void ItemBomb::loadAnmData(J3DModelData *m){
    bomb.load(m,"/Item/item_bomb_L_wait_a.bck","/Item/item_bomb_L_down.bck","/Item/item_bomb_L_wait_b.bck");
}
void ItemBomb::createModel(JKRSolidHeap *h,u32 v,u32 f){motion(*this).init(*this,bomb,h,v,f);}
void ItemBomb::update(){motion(*this).update(*this,mState==8?1:(mTransferFlags&2)?2:0);}
void ItemBomb::deleteEffect(){ItemObj::deleteEffect();}
bool ItemBomb::IsHitKart(int k,const TVec3f &p,float r){return ItemObj::IsHitKart(k,p,r);}
void ItemBomb::doUniv(){tick(*this);}
ItemObj::ItemColFlag ItemBomb::calcColReaction(ItemObj *){return mState==8?cColFlag_5:cColFlag_4;}
void ItemBomb::initEquip(){equip(*this);}
void ItemBomb::doEquip(){mMulti->MoveEquip();}
void ItemBomb::initRelease(){launch(*this,false,55,.5f);}
void ItemBomb::initSpRelease(){launch(*this,true,20,.25f);}
void ItemBomb::doRelease(){
    moveFall();
    if(mState!=8&&mWaitFrame>=180)setStateDisappear(true);
}
void ItemBomb::doSpRelease(){doRelease();}
u8 ItemBomb::getMaxBombReactFrame(){return 20;}
void ItemBomb::initDisappear(){
    mVel.zero();mEquipFlags=~0u;_12c|=0x80;
    mBounds->setScale(1);mBounds->setRadius(40);
    if(GetJPAMgr())GetJPAMgr()->createEmt("mk_bomb",mPos);
}
void ItemBomb::doDisappear(){
    if(mWaitFrame>=getMaxBombReactFrame()){finish(*this);return;}
    mBounds->setRadius(40.f+12.f*mWaitFrame);
    mDisScaleAnm.zero();mModel.setBaseScale(mDisScaleAnm);
}
void ItemBomb::initFall(){ItemObj::initFall();}
void ItemBomb::initDivested(){initmoveDivested();}
void ItemBomb::doFall(){doRelease();}
void ItemBomb::initOccur(const TVec3f &p,const TVec3f &v){ItemObj::initOccur(p,v);}
void ItemBomb::initForceDisappear(){ItemObj::initForceDisappear();}
void ItemBomb::moveNormal(CrsGround &g){moveCommonAttr(g,true);}
void ItemBomb::moveCannon(CrsGround &){setStateForceDisappear();}
const bool ItemBomb::checkKartColDisappear(int){return mState!=8;}
void ItemBomb::setCurrentViewNo(u32 view){ItemObj::setCurrentViewNo(view);}
ItemBombSuc::ItemBombSuc(u32 k):ItemObjSuc(k){reset();}
void ItemBombSuc::reset(){ItemObjSuc::reset();mKartReaction=8;_1fc=3;mSucKind=8;}

ItemThunder::ItemThunder(u32 k):ItemObj(k){prepare(*this);reset();}
ItemThunder::~ItemThunder()=default;
void ItemThunder::entrySuperVisor(GeoObjSupervisor *s){if(s)thunderTargets.append(&s->mLink2);}
void ItemThunder::reset(){resetItem(*this,12,26,.5f,.5f);}
const char *ItemThunder::getBmdFileName(){return "/Item/item_thunder.bmd";}
void ItemThunder::createModel(JKRSolidHeap *h,u32 v,u32 f){ItemObj::createModel(h,v,f);}
void ItemThunder::doUniv(){tick(*this);}
void ItemThunder::initEquip(){equip(*this);}
void ItemThunder::doEquip(){doHandOneEquip(false,0);}
void ItemThunder::initRelease(){
    if(mOwnerNum>=0)GetKartCtrl()->getKartBody(mOwnerNum)->getThunder()->MakeThunder();
    for(auto l=thunderTargets.getFirst();l;l=l->getNext())l->getObject()->thunderDownAll();
    setStateDisappear(true);
}
void ItemThunder::doRelease(){setStateDisappear(true);}
void ItemThunder::initDisappear(){vanish(*this);}
void ItemThunder::doDisappear(){shrink(*this);}
void ItemThunder::initFall(){ItemObj::initFall();}
void ItemThunder::doFall(){moveFall();}
void ItemThunder::initForceDisappear(){ItemObj::initForceDisappear();}
const bool ItemThunder::checkKartColDisappear(int){return mState!=8;}

ItemWanWanObj::ItemWanWanObj(u32 k):ItemObj(k){prepare(*this);reset();}
void ItemWanWanObj::reset(){resetItem(*this,9,320,0,1);mLerpRatio=.18f;mMaxVel=120;}
const char *ItemWanWanObj::getBmdFileName(){return "/Item/wanwan.bmd";}
void ItemWanWanObj::loadAnmData(J3DModelData *m){wan.load(m,"/Item/wanwan.bck","/Item/wanwan_die.bck");}
void ItemWanWanObj::createModel(JKRSolidHeap *h,u32 v,u32 f){motion(*this).init(*this,wan,h,v,f);}
void ItemWanWanObj::update(){motion(*this).update(*this,mState==8);}
void ItemWanWanObj::drawSimpleModel(u32 v,Mtx m,J3DUClipper *,Mtx){simpleDraw(v,m,0);}
void ItemWanWanObj::viewCalc(u32 v){ItemObj::viewCalc(v);}
void ItemWanWanObj::setCurrentViewNo(u32 v){ItemObj::setCurrentViewNo(v);}
void ItemWanWanObj::doUniv(){tick(*this,.25f);}
ItemObj::ItemColFlag ItemWanWanObj::calcColReaction(ItemObj *){return cColFlag_0;}
void ItemWanWanObj::initEquip(){equip(*this);}
void ItemWanWanObj::doEquip(){doHandOneEquip(false,0);}
void ItemWanWanObj::initRelease(){launch(*this,false,mMaxVel,.1f);}
void ItemWanWanObj::doRelease(){
    if(mWaitFrame>=480){setStateDisappear(true);return;}
    TVec3f forward;
    ObjUtility::getKartZdir(mOwnerNum,&forward);
    forward.scale(mMaxVel);
    mVel.x+=.1f*(forward.x-mVel.x);mVel.z+=.1f*(forward.z-mVel.z);
    mVel.y-=2.5f;
    doMovePos();doMoveColGround(nullptr,false);
}
void ItemWanWanObj::initDisappear(){vanish(*this);}
void ItemWanWanObj::doDisappear(){shrink(*this);}
void ItemWanWanObj::initFall(){ItemObj::initFall();}
void ItemWanWanObj::doFall(){moveFall();}
void ItemWanWanObj::moveNormal(CrsGround &g){
    float y=g.getHeight()+mHeightOffset*mDisScaleAnm.y;
    if(mPos.y<=y){mPos.y=y;mVel.y=24.f;mTransferFlags|=2;}
}
const bool ItemWanWanObj::checkKartColDisappear(int){return false;}
float ItemWanWanObj::getForceEfctOffsetScale()const{return 2.f;}
void ItemWanWanObj::executeGeoObjHitCallBack(GeographyObj *obj){doReflectGeoObj(obj,1);}
