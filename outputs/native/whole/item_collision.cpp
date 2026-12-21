// PAL ItemObj collision dispatch and frame masks. Keep the original
// model-derived bounds separately from the currently selected collider.
#include "Sato/ItemObj.h"
#include "Sato/ItemObjMgr.h"
#include "Yamamoto/kartCtrl.h"

bool ItemObj::tstAnyObjectHitting(){
    u32 hits;
    __builtin_memcpy(&hits,_132+2,sizeof hits);
    return hits || (mTransferFlags & 0x0d);
}
void ItemObj::createBoundSphere(J3DModelData *model){
    mBounds=new ObjColSphere(model,mDisScaleAnm);
    static_assert(sizeof _114==sizeof mBounds);
    __builtin_memcpy(_114,&mBounds,sizeof mBounds);
}
void ItemObj::createBoundSphere(f32 radius,f32 scale){
    mBounds=new ObjColSphere(radius,scale);
}
void ItemObj::setScaleCol(f32 scale){
    mDisScaleAnm.set(scale,scale,scale);
    if(mBounds)mBounds->setScale(scale);
}
namespace {
u32 ownerBit(int owner){
    // PPC slw uses the low six bits. Owner -1 selects no kart.
    unsigned shift=static_cast<unsigned>(owner)&63;
    return shift<32?1u<<shift:0;
}
enum {Elapsed,Limit,Active,AllKarts};
}
// PAL 80216168 and 802161ac. During immunity the mask must be reapplied
// every tick. Collision resumes strictly after the specified frame.
void ItemObj::setFrameNoColKart(u8 frames,bool all){
    _1fd[Active]=1;
    _1fd[Elapsed]=0;
    _1fd[Limit]=frames;
    _1fd[AllKarts]=all;
    mEquipFlags=all?0:mEquipFlags&~ownerBit(mOwnerNum);
}
void ItemObj::doFrameNoColKart(){
    if(!_1fd[Active])return;
    if(++_1fd[Elapsed]>_1fd[Limit]){
        _1fd[Active]=_1fd[Elapsed]=0;
        mEquipFlags=_1fd[AllKarts]?~0u:mEquipFlags|ownerBit(mOwnerNum);
    }else{
        mEquipFlags=_1fd[AllKarts]?0:mEquipFlags&~ownerBit(mOwnerNum);
    }
}
void ItemObj::calcColPos(){
    const auto &m=mModel.getBaseTRMtx();
    const f32 offset=_6c*mDisScaleAnm.y;
    mColPos.set(mPos.x+m[0][1]*offset,mPos.y+m[1][1]*offset,mPos.z+m[2][1]*offset);
}
bool ItemObj::IsHitKart(int kart,const JGeometry::TVec3f &pos,f32 radius){
    if(((GetKartCtrl()->GetKartStatus(kart)&0xb80000u)||
         GetItemObjMgr()->tstColReactionKart(kart,this))&&(_12c&0x100))return false;
    return mBounds->IsHitSphere(mColPos,pos,radius);
}
bool ItemObj::IsHitObject(ObjColBase *self,const JGeometry::TVec3f &pos,ObjColBase *other){
    switch(self->getKind()){
        case ObjColBase::SPHERE:
            return other->IsHitSphere(pos,mColPos,self->getRadius()*self->getScale());
        case ObjColBase::CYLINDER:
            return other->IsHitCylinder(pos,mColPos,*static_cast<ObjColCylinder*>(self));
        default:return false;
    }
}
void ItemObj::checkStartColItemFrame(u32 start){
    if(mWaitFrame>=start)_12c|=1;
}
