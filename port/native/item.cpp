// Shared PAL item lifecycle. Keep state callbacks as native member pointers,
// including virtual overrides. PPC member-pointer descriptors are 12 bytes.
#include "Sato/ItemObj.h"
#include "Sato/ItemObjMgr.h"
#include "Sato/ItemSuccession.h"
#include "Kaneshige/RaceMgr.h"
using JGeometry::TVec3f;
namespace {
// Unnamed fields are addressed inside their declared padding arrays. The
// surrounding offsets differ on ARM, in particular after mStateFunc.
template<class T> T readField(const u8 *p){
    T v;__builtin_memcpy(&v,p,sizeof v);return v;
}
template<class T> void writeField(u8 *p,T value){__builtin_memcpy(p,&value,sizeof value);}
}
ItemObj::ItemObj(u32 kind):mItemKind(kind),mModel(1),mShadow(nullptr),mBounds(nullptr),
    _114{},mKartReaction(17),mStateFunc(nullptr),_150(this),_160(this),_170(this),_180(this),
    mMiniGameLink(this),mSuccessionItemLink(this),mJuggle(nullptr),mBuild(nullptr),
    mShadowOffsetScale(1),mSoundMgr(nullptr),mAnmPlayer(new ItemDarkAnmPlayer(kind)),mShadowScaleY(1){
    resetObject();
    createSoundMgr();
}
void ItemObj::createSoundMgr(){
    if(!mSoundMgr)mSoundMgr=new GameAudio::ObjectSoundMgr(&mPos,nullptr);
}
void ItemObj::reset(){resetObject();}
void ItemObj::resetNoColParam(){__builtin_memset(_1fd,0,4);}
void ItemObj::chkSetFlgByKind(){
    if(IsSpecialItem(mItemKind))_12c|=0x10;
    if(mItemKind==2||mItemKind==13||(_12c&0x10))_12c|=0x1000;
}
void ItemObj::clearAllFlg(){
    _12c=mEquipFlags=mTransferFlags=0;
    writeField(_132+2,0u);
    chkSetFlgByKind();
}
void ItemObj::resetObject(){
    mPos.zero();_10.zero();mColPos.zero();_28=_2c=mMaxVel=0;
    _34=_44=Quaternion{0,0,0,1};
    mLerpRatio=0;mDisScaleAnm.zero();mEquipScale=.0001f;
    mHeightOffset=_6c=0;mVel.zero();
    mState=0;mWaitFrame=0;mOwnerNum=-1;mDriverNum=255;mpHandAnmMtx=nullptr;
    writeField(_13c,255u);_1fc=0;mSucKind=16;
    _1a4.initiate();mSuccessionParent=nullptr;mOrigOwnerNum=-1;mOrigDriverNum=0;
    __builtin_memset(_1c9+3,0,32);writeField(_1c9+27,1.f);
    _1ec=1;mMulti=mJuggle;resetNoColParam();
    __builtin_memset(_1fd+7,0,12);_240.zero();mNormal.set(0,1,0);
    __builtin_memset(_260,0,25);writeField(_260+28,0.f);
    PSMTXIdentity(_210);
    mDirectHitKartNo=-1;mColorID=0;
    writeField(_299+3,0.f);writeField(_299+7,0.f);writeField(_299+11,1.f);
    _2a8=0;
    if(mModel.getModel()){
        Mtx pose;stQt2Mtx(pose,&_34);mModel.setBaseTRMtx(pose);
    }
    __builtin_memset(_288,0,sizeof _288);__builtin_memset(_290,0,sizeof _290);_24c=0;
    clearAllFlg();
    if(mBounds)mBounds->setScale(1);
    if(mAnmPlayer)mAnmPlayer->reset();
}
void ItemObj::update(){mModel.update(0);}
void ItemObj::viewCalc(u32 view){mModel.viewCalc(view);}
void ItemObj::setCurrentViewNo(u32 view){mModel.setCurrentViewNo(view);}
const char *ItemObj::getBmdFileName(){return nullptr;}
bool ItemObj::IsJuggleItem() const{return false;}
f32 ItemObj::getItemBoundRatio() const{return 1.f;}
JSUListIterator<ItemObj> ItemObj::selectSucChild(){return JSUListIterator<ItemObj>(&_1a4);}
const bool ItemObj::checkKartColDisappear(int){return true;}
void ItemObj::createModel(JKRSolidHeap *heap,u32 a,u32 flags){mModel.createModel(heap,a,flags|0x60000);}
void ItemObj::loadmodel(J3DModelData *data){mModel.setModelData(data);createColModel(data);}
void ItemObj::createColModel(J3DModelData *data){createBoundSphere(data);}
void ItemObj::loadshadowmodel(J3DModelData *data){
    mShadow=new ShadowModel(15,ShadowModel::cShadowKind_Geo,255);
    if(mShadow)mShadow->setModelData(data);
}
void ItemObj::createShadowModel(JKRSolidHeap *heap,u32 a,u32 b){
    if(!mShadow||!mShadow->createModel(heap,a,b))return;
    CrsGround ground(RCMGetCourse());ground.search(mPos,_10);
    auto &base=const_cast<Mtx&>(mModel.getBaseTRMtx());
    base[1][3]=ground.getHeight();
    mShadow->setBaseTRMtx(base);mShadow->setBaseScale(mDisScaleAnm);
    mShadow->clrVisibleAll();
}
void ItemObj::setModelMatrixAndScale(Quaternion q){
    Mtx pose;stQt2Mtx(pose,&q);
    pose[0][3]=mPos.x;pose[1][3]=mPos.y;pose[2][3]=mPos.z;
    TVec3f scale=mDisScaleAnm;scale.scale(readField<float>(_299+11));
    mModel.setBaseScale(scale);mModel.setBaseTRMtx(pose);
}
void ItemObj::doStateUniv(){mWaitFrame=0;resetNoColParam();}
void ItemObj::doUniv(){(this->*mStateFunc)();}
// PAL base hooks are single blr instructions. Derived classes override them.
void ItemObj::doSucReleaseFunc(ItemObj*){}
void ItemObj::doSucSpReleaseFunc(ItemObj*){}
void ItemObj::executeGeoObjHitCallBack(GeographyObj*){}
void ItemObj::setStateOccur(const TVec3f &pos,const TVec3f &vel){
    mStateFunc=&ItemObj::doOccur;mState=6;
    GetItemObjMgr()->deleteItemKeepMax(this);
    if(mShadow)mShadow->setVisibleAll();
    initOccur(pos,vel);
}
#include "Kaneshige/KartInfo.h"
#include "Yamamoto/kartCamera.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartBody.h"
static inline __attribute__((always_inline)) KartBody *remote190(unsigned k){
    auto rm=RCMGetManager();auto ctrl=GetKartCtrl();
    if(k-1>=7 || !rm || !ctrl || k>=rm->getKartNumber() ||
       rm->getCameraNumber()!=1 || !rm->isRaceModeGp() ||
       rm->getRacePhase()!=PHASE_RUNNING || !rm->isAbleStart())return nullptr;
    auto info=rm->getKartInfo(k);auto cam=rm->getCamera(0);
    auto p=cam?cam->GetCameraPos():nullptr;
    auto b=ctrl->getKartBody(k),player=ctrl->getKartBody(0);
    if(!info||!info->isComKart()||!b||!player||!p)return nullptr;
    auto distant=[&](const auto &o) __attribute__((always_inline)){
        float x=b->mPos.x-o.x,y=b->mPos.y-o.y,z=b->mPos.z-o.z;
        float d=x*x+y*y+z*z;return d>=1600.f*1600.f && __builtin_isfinite(d);
    };
    return distant(*p)&&distant(player->mPos)?b:nullptr;
}
static inline __attribute__((always_inline)) void socket190(ItemObj *o,bool special){
    const auto k=o->getKind();
    // Only projectiles. Normal fruit release is rearward, unlike shells.
    if(k>15 || !(0xab1fu & (1u<<k)))return;
    auto b=remote190(o->getOwnerNum());if(!b)return;
    bool drop=k==3 || k==4 || k==15;
    float along=drop==special?100.f:-100.f;
    auto &p=b->mPos;auto &f=b->_308;auto &u=b->_2fc;
    o->mPos.set(p.x+along*f.x+80.f*u.x,p.y+along*f.y+80.f*u.y,p.z+along*f.z+80.f*u.z);
    o->_10=o->mPos;
}
void ItemObj::setStateRelease(bool init){
    mState=2;mStateFunc=&ItemObj::doRelease;doStateUniv();
    auto mgr=GetItemObjMgr();
    mgr->setItemUseTrigger(mOwnerNum,mDriverNum);
    if(init){socket190(this,false);initRelease();}
    if(mItemKind==7)mgr->deleteItemKeepMax(this);
    else if(mItemKind!=12&&!IsSuccessionItem()){
        if(IsSuccessionChildItem())mgr->deleteItemByKartEquipItemListSuc(this);
        else mgr->deleteItemByKartEquipItemList(this);
    }
}
void ItemObj::setStateDisappear(bool init){
    if(!isCertainState())return;
    mStateFunc=&ItemObj::doDisappear;
    auto mgr=GetItemObjMgr();
    if(mItemKind==7||mItemKind==21||mItemKind==12)mgr->releaseItemByKartEquipItemList(this);
    mgr->deleteItemByMoveList(this);
    mState=8;doStateUniv();
    if(mShadow)mShadow->clrVisibleAll();
    if(init)initDisappear();
}
void ItemObj::setStateForceDisappear(){
    if(!isCertainState())return;
    mStateFunc=&ItemObj::doForceDisappear;
    if(mState==StateEquip)_12c|=0x400;
    mState=7;doStateUniv();
    if(mShadow)mShadow->clrVisibleAll();
    initForceDisappear();
}
void ItemObj::initFall(){mEquipFlags=~0u;initmoveFall();}
void ItemObj::doFall(){moveFall();}
void ItemObj::initOccur(const TVec3f &pos,const TVec3f &vel){
    mEquipFlags=~0u;mOwnerNum=-1;mDriverNum=0;
    initCommonMoveFall(vel);
    mPos=pos;_10=mPos;_12c&=~1u;
}
void ItemObj::initCommonMoveFall(const TVec3f &vel){
    mVel=vel;_12c|=3;setFrameNoColKart(30,true);initCommonMoveFallMtx();
}
void ItemObj::initCommonMoveFallMtx(){
    TVec3f dir=mVel;stVecNormalize(dir);_240=dir;
    calcBananaFirstQuat(dir);_34=_44;initMoveColGround();
}
void ItemObj::initMoveColGround(){stMtx2Qt(&_34,mModel.getBaseTRMtx());}
void ItemObj::calcBananaFirstQuat(const TVec3f &dir){
    Quaternion spin;
    QuatRotY((2*getItemRnd()->get_ufloat_1()-1)*3.14f,&spin);
    TVec3f up(0,1,0),x,y;
    y.negate(dir);x.cross(y,up);stVecNormalize(x);
    up.cross(x,y);stVecNormalize(up);
    Mtx m;stMakeRMtx(m,x,y,up);stMtx2Qt(&_44,m);
    PSQUATMultiply(&_44,&spin,&_44);
}
void ItemObj::doFallScaling(){mEquipScale=mEquipScale<3.f?mEquipScale+.2f:3.f;}
ItemObj::ItemColFlag ItemObj::calcColReaction(ItemObj *other){
    switch(other->getKind()){
        case 3:case 5:case 6:case 10:return cColFlag_0;
        default:return cColFlag_4;
    }
}
void ItemObj::doHeartWaiting(){
    TVec3f pos=getHandOffsetPos();
    PSMTXMultVec(mpHandAnmMtx,&pos,&mPos);
}
void ItemObj::calcDarkRatio(){
    bool rear=mState==StateEquip&&mOwnerNum>=0&&mOwnerNum<RCMGetManager()->getKartNumber()
        &&ItemObjMgr::getNowTandemDriverNum(mOwnerNum)!=mDriverNum;
    float tick=readField<float>(_299+7);
    if(rear?tick>=20:tick<=0)return;
    tick+=rear?1.f:-1.f;
    writeField(_299+7,tick);writeField(_299+3,tick*.05f);writeField(_299+11,1.f-.2f*(tick*.05f));
}
void ItemObj::checkPriorityNormal(){
    if(mItemKind!=10&&mState==8)return;
    _1ec=(mTransferFlags&2)&&PSVECMag(&mVel)<3.f&&readField<u32>(_13c)!=1?0:1;
}
void ItemObj::checkPrioritySpecial(){
    _1ec=(mTransferFlags&2)&&PSVECMag(&mVel)<3.f&&readField<u32>(_13c)!=1?0:2;
}
void ItemObj::calc(){
    if(mState==9){doHeartWaiting();++mWaitFrame;return;}
    mTransferFlags&=~0x80;
    doUniv();calcDarkRatio();
    if(!IsSuccessionItem()){
        calcColPos();
        if(mItemKind!=8&&mItemKind!=7&&mItemKind!=12){
            if(_12c&16)checkPrioritySpecial();else checkPriorityNormal();
        }
    }
    doFrameNoColKart();
    // B6-191: equip shadow is rebuilt from the current wrist on display.
    extern bool ddIntermediateStep;
    if(mShadow&&(mShadow->getFlags()&15)==15 &&
       !(ddIntermediateStep && mState==StateEquip && remote190(mOwnerNum))){
        float height=readField<float>(_260+28),sy=mShadowScaleY;
        if(mState==StateEquip){if(auto hand=getHandAnmMtx()){height=hand[1][3];sy=1;}}
        else if(!(mTransferFlags&0x80)){
            CrsGround ground(RCMGetCourse());ground.search(mPos,_10);height=ground.getHeight();
        }
        Mtx pose;PSMTXIdentity(pose);
        pose[0][3]=mPos.x;pose[1][3]=height;pose[2][3]=mPos.z;
        mShadow->setBaseTRMtx(pose);
        TVec3f scale=mDisScaleAnm;scale.scale(mShadowOffsetScale);scale.y*=sy;
        mShadow->setBaseScale(scale);
    }
    if(mSoundMgr)mSoundMgr->frameWork();
    CrsArea area;area.search(0,mPos);
    if(mAnmPlayer)static_cast<ItemDarkAnmPlayer*>(mAnmPlayer)->calc(area,readField<float>(_299+3));
    ++mWaitFrame;_10=mPos;
}

#include "Kaneshige/KartLoader.h"
#include "Sato/JPEffectMgr.h"
MtxPtr ItemObj::getHandAnmMtx(){
    if(mOwnerNum<0 || mOwnerNum>=RCMGetManager()->getKartNumber() || unsigned(mDriverNum)>1)return nullptr;
    auto loader=RCMGetKartLoader(mOwnerNum);
    auto driver=loader?loader->getExModelDriver(mDriverNum):nullptr;
    if(!driver||!driver->getModel()||!driver->getModelData()||!driver->getModelData()->getJointName())return nullptr;
    // PAL DriverLoader::_c[16] (offset 0x2c). Slot 17 is HandR2.
    auto index=driver->getModelData()->getJointName()->getIndex("wrist_r1");
    return index>=0?driver->getModel()->getAnmMtx(index):nullptr;
}
void ItemObj::doDeleteList(){
    if(IsSuccessionItem())return;
    if(IsSuccessionChildItem())GetItemObjMgr()->deleteItemByKartEquipItemListSuc(this);
    else GetItemObjMgr()->deleteItemByKartEquipItemList(this);
}
bool ItemObj::disappearAllChild(bool init){
    if(!IsSuccessionItem())return false;
    bool empty=false;
    for(unsigned i=_1a4.getNumLinks();i;i--){
        auto child=selectSucChild();
        if(!child.isAvailable())break;
        if(init)child->setStateDisappear(true);
        _1a4.remove(&child->mSuccessionItemLink);
        empty=!_1a4.getFirst();
    }
    return empty;
}
void ItemObj::initForceDisappear(){
    _12c&=~3u;mEquipFlags=0;
    auto race=RCMGetManager();
    if(mOwnerNum>=0&&mOwnerNum<race->getKartNumber()&&race->getKartInfo(mOwnerNum)->isGhostKart())return;
    TVec3f pos=mPos;pos.y+=mEquipScale*_6c;
    auto emitter=GetJPAMgr()->createEmt((_12c&0x200)?"mk_item_out_b":"mk_item_out_a",pos);
    writeField(_288,emitter);
    if(emitter)emitter->setGlobalScale(mEquipScale*getForceEfctOffsetScale());
}
void ItemObj::doForceDisappear(){
    if(_12c&0x400)executeEquipHandFunc();
    mModel.setBaseScale(mDisScaleAnm);
    auto emitter=readField<JPABaseEmitter*>(_288);
    if(emitter){
        emitter->setGlobalTranslation(mPos);
        if(emitter->isEnableDeleteEmitter())writeField(_288,0u);
    }
    if(mWaitFrame<80)return;
    GetItemObjMgr()->releaseItemByKartEquipItemList(this);
    GetItemObjMgr()->deleteItemByMoveList(this);
    writeField(_288,0u);doDeleteList();
    mState=10;initEnd();
}

#include "Sato/GeographyObjMgr.h"
#include "Sato/ObjUtility.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/KartSound.h"
#include "JSystem/J3D/J3DTransform.h"

// PAL 8021a0b4 is a return-only base slot. Concrete items use simpleDraw.
void ItemObj::drawSimpleModel(u32,MtxPtr,J3DUClipper*,MtxPtr){}
extern "C" unsigned ddDynamic183;
void ItemObj::simpleDraw(u32 view,MtxPtr m,u32 flags){
    TVec3f scale=mDisScaleAnm;
    scale.scale(readField<float>(_299+11));
    mModel.setScale(scale);
    unsigned before183=ddDynamic183;
    ddDynamic183=0; // every item, including a local hand, uses the baked stream
    mModel.simpleDraw(view,m,flags);
    ddDynamic183=before183;
}
void ItemObj::setStateSpRelease(bool init){
    mState=3;mStateFunc=&ItemObj::doSpRelease;doStateUniv();
    GetItemObjMgr()->setItemUseTrigger(mOwnerNum,mDriverNum);
    if(init){socket190(this,true);initSpRelease();}
    doDeleteList();
}
void ItemObj::setStateFall(bool init){
    if(mState==4||mState==10)return;
    if(mState==9){mState=10;initEnd();return;}
    mStateFunc=&ItemObj::doFall;
    if(mItemKind==21)GetItemObjMgr()->releaseItemByKartEquipItemList(this);
    if(mShadow)mShadow->setVisibleAll();
    _12c&=~0x80u;mState=4;doStateUniv();
    if(init)initFall();
    doDeleteList();
}
void ItemObj::initmoveFall(){
    TVec3f dir,kart;
    getItemRnd()->getArbitUnitVecXZ(dir,.3f);
    PSMTXMultVecSR(ObjUtility::getKartBodyMtx(mOwnerNum),&dir,&dir);
    dir.y=0;dir.negate();stVecNormalize(dir);dir.y+=2.f;stVecNormalize(dir);
    dir.scale(25.f*(.3f*getItemRnd()->get_ufloat_1()+.7f));
    ObjUtility::getKartVel(mOwnerNum,&kart);
    dir.add(kart);initCommonMoveFall(dir);
}

namespace {
// The hand parameter archive is read-only and big endian. Decode only the
// selected 20-byte entry, leaving the shared table intact for other karts.
ItemObj::ItemHandOffsetData handRecord(ItemObj *item){
    auto &src=GetItemObjMgr()->getHandOffsetData(item);
    const auto p=reinterpret_cast<const u8*>(&src);
    ItemObj::ItemHandOffsetData out{};
    for(unsigned i=0;i<3;i++){
        writeField(reinterpret_cast<u8*>(&out)+4*i,__builtin_bswap32(readField<u32>(p+4*i)));
        out._c[i]=__builtin_bswap16(readField<u16>(p+12+2*i));
    }
    return out;
}
}
void ItemObj::setHandOffsetPos(ItemHandOffsetData *data){
    __builtin_memcpy(_260+12,data,12);__builtin_memcpy(_260,data,12);
}
void ItemObj::setHandOffsetData(){
    auto data=handRecord(this);
    setHandOffsetPos(&data);
    J3DGetTranslateRotateMtx(data._c[0],data._c[1],data._c[2],0,0,0,_210);
}
void ItemObj::setStateHeartWaiting(u8 color){
    mState=9;mWaitFrame=0;_12c|=0x80;
    mpHandAnmMtx=getHandAnmMtx();setHandOffsetData();
    mColorID=color;mStateFunc=&ItemObj::doHeartWaiting;
    if(mSoundMgr)mSoundMgr->setSe(0x1007f);
}
void ItemObj::setStateEquip(bool init,bool heart){
    mStateFunc=&ItemObj::doEquip;
    if(mShadow)mShadow->setVisibleAll();
    _12c&=~0x80u;doStateUniv();
    if(IsSuccessionChildItem()&&mMulti==mBuild&&
       (mSuccessionParent->getSuccessionItemNum()>1||GetGeoObjMgr()->isBombBattle())){
        auto data=handRecord(this);setHandOffsetPos(&data);
    }else setHandOffsetData();
    mState=StateEquip;
    if(init)initEquip();
    if(!heart)return;
    _12c|=0x4000;
    char base[]="mk_heartGet";
    for(unsigned i=0;i<2;i++){
        auto emitter=GetJPAMgr()->createEmt(ObjUtility::concatSimpleFileName(base,i),mPos);
        if(!emitter)continue;
        auto race=RCMGetManager();
        if(!race->isLANMode()){
            unsigned flags=emitter->mResource->getDyn()->getResUserWork();
            unsigned views=race->getConsoleNumber();
            if(((flags&2)&&views>1)||((flags&(1u<<(views+3)))&&!GetKartCtrl()->CheckCamera(mOwnerNum))){
                GetJPAMgr()->deleteEmt(emitter);continue;
            }
        }
        emitter->setStatus(0x40);
        writeField(_290+4*i,emitter);
    }
    GetKartCtrl()->getKartSound(mOwnerNum)->DoHeartVoice();
}

void ItemObj::initHeartDisappear(){
    mState=10;initEnd();
    if(mShadow)mShadow->clrVisibleAll();
    _12c&=~3u;mEquipFlags=0;deleteEffect();
}
void ItemObj::callHitKartSound(int kart){
    if((GetKartCtrl()->GetKartStatus(kart)&0x40000)&&(_12c&0x8000)&&mSoundMgr)
        mSoundMgr->setSe(0x10079);
}
// PAL 80219f88. The base class has no item/item hit sound.
void ItemObj::callHitItemSound(ItemObj*){}

void ItemObj::setMultiType(cMultiType type){
    if(type==cMultiType_0)mMulti=mJuggle;
    if(type==cMultiType_1)mMulti=mBuild;
}
ItemObj::cMultiType ItemObj::getCharaMultiType(int owner,u8 driver){
    // PAL 8035fe5c indexes by character ID, including the none entry.
    switch(RCMGetManager()->getKartInfo(owner)->getDriverCharID(driver)){
        case 2:case 4:case 5:case 8:case 9:case 12:case 14:case 15:case 19:case 20:
            return cMultiType_1;
        default:return cMultiType_0;
    }
}

// PAL 80218498..80218a6c and 80218d98..80218fa4.
#include "Kaneshige/Course/CrsArea.h"
void ItemObj::moveCannon(CrsGround &){
    setStateDisappear(true);
}
void ItemObj::moveRescue(CrsGround &ground){
    if(mPos.y<=ground.getHeight()+mHeightOffset*mDisScaleAnm.y)setStateDisappear(true);
    else moveNormal(ground);
}
void ItemObj::moveCommonAttr(CrsGround &ground,bool land){
    ground.getNormal(&mNormal);
    if(!land){moveNormal(ground);return;}
    const float floor=ground.getHeight()+mHeightOffset*mDisScaleAnm.y;
    if(mPos.y>floor)return;
    mTransferFlags|=0x102;
    mPos.y=floor;
    mVel.scale(_28);
    TVec3f surface;
    ground.getVelocity(&surface);
    if(surface.isZero()&&RCMGetCourse()->getCourseID()!=0x38)mVel.y=-mVel.y;
    const auto &base=mModel.getBaseTRMtx();
    if(base[0][1]!=mNormal.x||base[1][1]!=mNormal.y||base[2][1]!=mNormal.z){
        Mtx m;
        stQt2Mtx(m,&_34);
        const TVec3f up(m[0][1],m[1][1],m[2][1]);
        stVec2QtUpdate(_34,_44,up,mNormal);
    }
    mVel.x=surface.x;
    mVel.z=surface.z;
}
void ItemObj::doMoveColGround(Quaternion *extra,bool land){
    mTransferFlags&=~6u;
    TVec3f pos=mPos,prev=_10;
    pos.y-=mHeightOffset*mDisScaleAnm.y;
    prev.y-=mHeightOffset*mDisScaleAnm.y;
    CrsGround ground(RCMGetCourse());
    ground.search(pos,prev);
    writeField(_260+28,ground.getHeight());
    mTransferFlags|=0x80;
    writeField(_13c,u32(ground.getAttribute()));
    if(!ground.isItemInvalGround()){
        switch(ground.getAttribute()){
        case CrsGround::Attr_2: moveColWall(ground);break;
        case CrsGround::Attr_5:case CrsGround::Attr_10:case CrsGround::Attr_Pipe:
        case CrsGround::Attr_14:case CrsGround::Attr_15:case CrsGround::Attr_255:
            moveRescue(ground);break;
        case CrsGround::Attr_Cannon: moveCannon(ground);break;
        default: moveCommonAttr(ground,land);break;
        }
    }
    // A virtual response may have changed both the center and the scale.
    pos=mPos;
    pos.y-=mHeightOffset*mDisScaleAnm.y;
    CrsArea area;
    area.searchRoof(pos);
    if(area.isInside()){
        TVec3f roof;
        area.getRoofPosition(&roof);
        if(roof.y>ground.getHeight()&&pos.y+100.f>roof.y){
            mVel.y=0;
            mVel.x*=.5f;
            mVel.z*=.5f;
            mPos.y=roof.y-100.f+mHeightOffset*mDisScaleAnm.y;
        }
    }
    if(ground.getAttribute()==CrsGround::Attr_18&&(mState==4||mState==6)
       &&mWaitFrame>180&&(mTransferFlags&2))setStateForceDisappear();
    Quaternion q;
    stQtLerp(&q,&_34,&_44,mLerpRatio);
    _34=q;
    if(extra)PSQUATMultiply(&q,extra,&q);
    setModelMatrixAndScale(q);
}

// PAL 802175e8. The scripted occurrence state leaves the sole timer tick
// to calc(). Ordinary falling items also tick it here before moving.
void ItemObj::moveFall(){
    checkStartColItemFrame(30);
    if(mState!=6)doFrameNoColKart();
    mVel.scale(.98f);
    mVel.y-=1.5f;
    doMovePos();
    doMoveColGround(nullptr,true);
    if(!(mTransferFlags&2)&&PSVECMag(&mVel)>0.f){
        TVec3f direction=mVel;
        stVecNormalize(direction);
        stVec2QtUpdate(_44,_240,direction);
    }
    _240=mVel;
    stVecNormalize(_240);
}

// PAL 8021424c. Each child takes the new owner before its own callback.
void ItemObj::setStateDivested(bool init){
    mStateFunc=&ItemObj::doDivested;
    doStateUniv();
    if(!IsSuccessionChildItem())setHandOffsetData();
    mState=StateDivested;
    if(IsSuccessionItem()){
        for(auto link=_1a4.getFirst();link;link=link->getNext()){
            auto child=link->getObject();
            child->mOwnerNum=mOwnerNum;
            child->mDriverNum=mDriverNum;
            child->mOrigOwnerNum=mOrigOwnerNum;
            child->mOrigDriverNum=mOrigDriverNum;
            child->setStateDivested(true);
        }
    }
    if(init)initDivested();
}

float ItemObj::sDivestedGravity=-.5f;
u8 ItemObj::sTransferFrame=30;
void ItemObj::initMaxDivestedFrame(){
    _260[24]=mOrigOwnerNum==mOwnerNum?sTransferFrame:sDivestedFrame;
    writeField(_1c9+31,-float(_260[24])*sDivestedGravity);
}
void ddStartTransfer(ItemObj &);
void ItemObj::initmoveDivested(){
    if(IsSuccessionChildItem()){mMulti->InitMoveDivested();return;}
    ddStartTransfer(*this);
}
void ddStartTransfer(ItemObj &obj){
    TVec3f kart,delta;
    ObjUtility::getKartPos(obj.mOwnerNum,&kart);
    delta.sub(obj.mPos,kart);
    writeField(obj._1c9+3,delta);
    obj.mpHandAnmMtx=obj.getHandAnmMtx();
    stMtx2Qt(&obj._44,obj.mModel.getBaseTRMtx());
    Quaternion source=obj._44;
    if(obj.mpHandAnmMtx)stMtx2Qt(&source,obj.mpHandAnmMtx);
    writeField(obj._1c9+15,source);
    obj.initMaxDivestedFrame();
}
void ItemObj::moveDivested(){
    if(IsSuccessionChildItem()){mMulti->MoveDivested();return;}
    unsigned frames=_260[24];
    doHandOneEquip(true,frames?float(mWaitFrame)/frames:1.f);
    if(mWaitFrame>=frames){
        _34={0,0,0,1};
        setStateEquip(true,false);
    }
}
void ItemObj::doPosLerp(TVec3f *out,const TVec3f &target,float t){
    TVec3f start;
    ObjUtility::getKartPos(mOwnerNum,&start);
    start.add(readField<TVec3f>(_1c9+3));
    out->sub(target,start);
    out->scale(t);
    out->add(start);
    const float frame=mWaitFrame;
    out->y+=sDivestedGravity*frame*frame+readField<float>(_1c9+31)*frame;
}
void ItemObj::doRotationLerp(JGeometry::TPos3f *out,Mtx offset,float t){
    auto hand=mpHandAnmMtx;
    if(mOwnerNum>=0&&mOwnerNum<RCMGetManager()->getKartNumber()&&unsigned(mDriverNum)<2){
        auto loader=RCMGetKartLoader(mOwnerNum);
        auto driver=loader?loader->getExModelDriver(mDriverNum):nullptr;
        if(driver&&driver->getModel()&&driver->getModelData()&&driver->getModelData()->getJointName()){
            int index=driver->getModelData()->getJointName()->getIndex("hand_r_pos");
            if(index>=0)hand=driver->getModel()->getAnmMtx(index);
        }
    }
    if(hand)stMtx2Qt(&_44,hand);
    auto source=readField<Quaternion>(_1c9+15);
    Quaternion q;
    stQtLerp(&q,&source,&_44,t);
    stQt2Mtx(*out,&q);
    if(offset)PSMTXConcat(*out,offset,*out);
}
void ItemObj::doHandOneEquip(bool transfer,float t){
    if(!mpHandAnmMtx)mpHandAnmMtx=getHandAnmMtx();
    if(!mpHandAnmMtx)return;
    TVec3f target;
    PSMTXMultVec(mpHandAnmMtx,&getHandOffsetPos(),&target);
    JGeometry::TPos3f pose;
    if(transfer){
        doPosLerp(&mPos,target,t);
        doRotationLerp(&pose,_210,t);
    }else{
        mPos=target;
        Mtx rotation;
        stQt2Mtx(rotation,&_34);
        PSMTXConcat(_210,rotation,rotation);
        PSMTXConcat(mpHandAnmMtx,rotation,pose);
    }
    pose.mMtx[0][3]=mPos.x;pose.mMtx[1][3]=mPos.y;pose.mMtx[2][3]=mPos.z;
    TVec3f scale=mDisScaleAnm;
    scale.scale(readField<float>(_299+11));
    mModel.setBaseScale(scale);
    mModel.setBaseTRMtx(pose);
    if(_12c&0x4000){
        for(unsigned i=0;i<2;i++){
            auto e=readField<JPABaseEmitter*>(_290+4*i);
            if(!e)continue;
            e->setGlobalTranslation(mPos);
            e->setGlobalScale(mEquipScale*getForceEfctOffsetScale());
            if(e->isEnableDeleteEmitter()){
                GetJPAMgr()->deleteEmt(e);
                writeField(_290+4*i,0u);
                _12c&=~0x4000u;
            }
        }
    }
}

// 802151fc -> 802147e4, state 7. The fireball group (21) handles
// its own disappearance. Other grouped items also notify each child.
void ItemObj::setChildStateForceDisappear(){
    if(mState==7)return;
    mWaitFrame=0;
    setStateForceDisappear();
    if(mItemKind==21)return;
    if(!_1a4.getNumLinks()){
        GetItemObjMgr()->releaseItemByKartEquipItemList(this);
        mState=10;
        initEnd();
        return;
    }
    for(auto link=_1a4.getFirst();link;link=link->getNext())
        link->getObject()->setStateForceDisappear();
}

// PAL 80225c7c checks the first driver's pad even when the passenger
// gets the item. Do not select the CPU table for a one-pad GP team.
#include "Sato/ObjUtility.h"
bool ObjUtility::isPlayerDriver(const int &kart){
    return RCMGetManager()->getKartInfo(kart)->getPad(0)!=nullptr;
}
int ItemObj::getSpecialKind(const int &kart,const u8 &driver){
    // 8021a008, jump table 8035feb0, one entry per partner pair.
    static constexpr unsigned char kinds[]={7,17,14,21,8,11,4,1,12,8};
    unsigned id=RCMGetManager()->getKartInfo(kart)->getDriverCharID(driver);
    return id>=1&&id<=20?kinds[(id-1)/2]:16;
}
