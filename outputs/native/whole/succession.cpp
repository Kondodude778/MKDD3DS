// PAL multi-item lifecycle, 8022d4f4..8022fea0. The recovered header
// names the layout blocks but leaves the animation fields opaque.
#include "Sato/ItemSuccession.h"
#include "Sato/ObjUtility.h"
#include "Kaneshige/RaceMgr.h"
#include "JSystem/J3D/J3DTransform.h"
using JGeometry::TVec3f;
void ddStartTransfer(ItemObj &);
namespace {
template<typename T> T load(const u8 *p){T v;__builtin_memcpy(&v,p,sizeof v);return v;}
template<typename T> void store(u8 *p,T v){__builtin_memcpy(p,&v,sizeof v);}
template<class Fn> void each(ItemObjSuc &s,Fn f){
    for(auto link=s._1a4.getFirst();link;){
        auto next=link->getNext();
        f(*link->getObject());
        link=next;
    }
}
void transfer(ItemObj &item){
    unsigned duration=item._260[24];
    item.doHandOneEquip(true,duration?float(item.mWaitFrame)/duration:1.f);
    if(item.mWaitFrame>=duration){
        item._34={0,0,0,1};
        item.setStateEquip(true,false);
    }
}
void multiPose(ItemObj &item,const TVec3f &offset){
    if(!item.mpHandAnmMtx)return;
    item.mPos.add(offset);
    Mtx m;
    PSMTXCopy(item.mModel.getBaseTRMtx(),m);
    m[0][3]=item.mPos.x;m[1][3]=item.mPos.y;m[2][3]=item.mPos.z;
    item.mModel.setBaseTRMtx(m);
}
}
float ItemObjSuc::sJuggleXLength=35.f;
float ItemObjSuc::sJuggleGravity=-.45f;
float ItemObjSuc::sJuggleGravityUpRatio=2.1f;
float ItemObjSuc::sJuggleAnmOverFrame=16.5f;

void ItemObjSuc::reset(){
    ItemObj::reset();
    _2dc=_2e0=_2f0=0;
    _2e4=_2e8=_2ec=_2fc=0;
    _2f4=1;_2f8=1;
}
void ItemObjSuc::setSucMultiType(cMultiType type){
    store(_2c8+12,u32(type));
    mEquipInitFunc=type==cMultiType_1?&ItemObjSuc::initBuildEquip:&ItemObjSuc::initJuggleEquip;
    mEquipDoFunc=type==cMultiType_1?&ItemObjSuc::doBuildEquip:&ItemObjSuc::doJuggleEquip;
}
void ItemObjSuc::initEquip(){(this->*mEquipInitFunc)();}
void ItemObjSuc::doEquip(){(this->*mEquipDoFunc)();}
void ItemObjSuc::initJuggleEquip(){
    unsigned count=_1fc?_1fc:1;
    _2e8=58/count-8;
    _2dc=sJuggleXLength;_2e0=sJuggleGravity;_2e4=count-1;
    unsigned delay=8;
    each(*this,[&](ItemObj &child){
        auto j=child.mJuggle->_8;
        store(j+20,delay);delay+=58/count;
        j[5]=50;j[12]=8;store(j+8,0u);
        store(j+36,_2dc);store(j+40,float(_2e4));store(j+44,_2e0);
        store(j+16,sJuggleAnmOverFrame);
    });
    _2ec=0;store(_2c8+16,count);
}
void ItemObjSuc::doJuggleEquip(){
    unsigned n=getSuccessionItemNum();
    if(n==load<u32>(_2c8+16))return;
    _2dc=sJuggleXLength*float(n)/(_1fc?_1fc:1);
    _2e0*=sJuggleGravityUpRatio;
    _2e4=n?n-1:0;
    _2ec=n==1;
    each(*this,[&](ItemObj &child){
        auto j=child.mJuggle->_8;
        store(j+8,n*_2e8+_2e4*j[12]);
    });
    store(_2c8+16,n);
}
void ItemObjSuc::initBuildEquip(){
    _2ec=getSuccessionItemNum()==1;
    ItemBuild *prev=nullptr;
    u8 i=0;
    each(*this,[&](ItemObj &child){
        auto b=child.mBuild->_8;
        b[36]=i;b[37]=_2fc?10:10*i;b[38]=_2ec;
        store(b+40,prev);prev=child.mBuild;++i;
    });
    store(_2c8+16,u32(i));
}
void ItemObjSuc::setInitBuildAppend(){
    auto last=load<u32>(_2c8+16);
    initBuildEquip();
    store(_2c8+16,last);
}
void ItemObjSuc::doBuildEquip(){
    unsigned n=getSuccessionItemNum(),old=load<u32>(_2c8+16);
    if(n==old)return;
    u8 index=0;
    ItemBuild *prev=nullptr;
    each(*this,[&](ItemObj &child){
        auto b=child.mBuild->_8;
        b[36]=index++;
        store(b+40,prev);prev=child.mBuild;
        b[38]=n==1;
        if(n==1&&old>1&&RCMGetManager()->getRaceMode()!=6)child.setHandOffsetData();
    });
    store(_2c8+16,n);
}
JSUListIterator<ItemObj> ItemObjSuc::selectSucChild(){
    auto best=_1a4.getFirst();
    if(load<u32>(_2c8+12)==1||!best)return best;
    for(auto l=best;l;l=l->getNext()){
        auto j=l->getObject()->mJuggle->_8;
        if(load<u32>(j+48)==1)return l;
        if(load<float>(j+56)<load<float>(best->getObject()->mJuggle->_8+56))best=l;
    }
    return best;
}
void ItemObjSuc::initDivested(){
    ddStartTransfer(*this);
    _2f4=0;
}
void ItemObjSuc::doDivested(){
    doEquip();
    bool equipped=false;
    each(*this,[&](ItemObj &child){if(child.mState==StateEquip)equipped=true;});
    if(equipped){_2f4=1;mTransferFlags&=~0x40;setStateEquip(false,false);}
}
// PAL 8022fe28 returns immediately. The children own the disappearance.
void ItemObjSuc::initForceDisappear(){}
void ItemObjSuc::doForceDisappear(){
    doEquip();
    if(mWaitFrame>80&&disappearAllChild(false)){mState=10;initEnd();}
}

void ItemJuggle::ParamInit(const JGeometry::TVec3<s16> &){
    __builtin_memset(_8,0,sizeof _8);
    store(_8+48,1u);
    mObj->mpHandAnmMtx=mObj->getHandAnmMtx();
}
void ItemJuggle::DoEquipScaleUp(float size){
    unsigned tick=load<u32>(_8);
    if(tick<load<u32>(_8+20))mObj->mEquipScale=.2f;
    else if(mObj->mEquipScale<size)mObj->mEquipScale=size*float(mObj->_2a8-tick)/20.f;
    else mObj->mEquipScale=size;
}
void ItemJuggle::InitMoveDivested(){ddStartTransfer(*mObj);}
void ItemJuggle::MoveDivested(){transfer(*mObj);}
void ItemJuggle::MoveEquip(){
    if(!mObj->IsSuccessionChildItem()){mObj->doHandOneEquip(false,0);return;}
    unsigned tick=load<u32>(_8),delay=load<u32>(_8+20);
    store(_8,tick+1);
    auto parent=mObj->mSuccessionParent;
    if(tick<delay||parent->_2ec){mObj->doHandOneEquip(false,0);return;}
    // Approximate the moving hand and airborne portions with one ballistic
    // arc per cycle. Keep the launch offsets and count-dependent PAL timing.
    unsigned rest=_8[12],flight=load<u32>(_8+8);
    if(!flight)flight=_8[5];
    unsigned phase=(tick-delay)%(flight+rest);
    _8[4]=phase;
    store(_8+48,u32(phase<rest));
    float y=0;
    if(phase>=rest)y=-.5f*parent->_2e0*(phase-rest)*(flight+rest-phase);
    store(_8+56,y);
    TVec3f sideways;
    ObjUtility::getKartXdir(mObj->mOwnerNum,&sideways);
    sideways.y=0;stVecNormalize(sideways);
    float a=6.28318531f*phase/(flight+rest);
    sideways.scale(-parent->_2dc*__builtin_sinf(a));
    sideways.y=y;
    sideways.scale(mObj->getThunderScale());
    mObj->doHandOneEquip(false,0);
    multiPose(*mObj,sideways);
}
void ItemBuild::ParamInit(const JGeometry::TVec3<s16> &rot){
    __builtin_memset(_8,0,sizeof _8);
    _35=0;
    __builtin_memset(_36,0,sizeof _36);
    mObj->mpHandAnmMtx=mObj->getHandAnmMtx();
    if(mObj->IsSuccessionChildItem()&&mObj->mSuccessionParent->getSuccessionItemNum()>1)
        J3DGetTranslateRotateMtx(rot.x,rot.y,rot.z,0,0,0,mObj->_210);
}
void ItemBuild::DoEquipScaleUp(float size){mObj->executeEquipScaleUp(_8[37],size);}
void ItemBuild::InitMoveDivested(){ddStartTransfer(*mObj);}
void ItemBuild::MoveDivested(){transfer(*mObj);}
void ItemBuild::MoveEquip(){
    if(!mObj->IsSuccessionChildItem()||_35||!_8[36]){
        mObj->doHandOneEquip(false,0);return;
    }
    auto prev=load<ItemBuild*>(_8+40);
    if(!prev){mObj->doHandOneEquip(false,0);return;}
    // The stack follows the previous item's center. Spring and spin are
    // approximate until the per-character angular parameters are restored.
    auto lower=prev->mObj;
    TVec3f target=lower->mPos;
    target.y+=(mObj->mHeightOffset+lower->mHeightOffset)*mObj->getThunderScale();
    mObj->doHandOneEquip(false,0);
    TVec3f delta;
    delta.sub(target,mObj->mPos);
    multiPose(*mObj,delta);
}
