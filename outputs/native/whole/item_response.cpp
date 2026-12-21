// PAL 80216abc, 80216ebc and 80217900-802183bc.
#include "Sato/GeographyObj.h"

using JGeometry::TVec3f;

namespace {
// Ordinary rebounds reject a separating velocity. Jump and scenery
// rebounds instead project even separating contacts onto the XZ plane.
bool reflectDirection(TVec3f normal, TVec3f velocity, TVec3f &out, bool planar){
    out.zero();
    if(velocity.length()<=0.f)return false;
    normal.normalize();
    velocity.normalize();
    float dot=normal.dot(velocity);
    if(!planar && dot>0.f)return false;
    normal.scale(2.f*dot);
    out.sub(velocity,normal);
    if(planar)out.y=0.f;
    out.normalize();
    return true;
}

bool stopped(const ItemObj &obj){
    return obj.mState!=8 && obj.mVel.length()<3.f && (obj.mTransferFlags&2);
}
}

void ItemObj::doReflectGeoObj(GeographyObj *geo,float ratio){
    const auto *bound=geo->getBounds(0);
    const float speed=mVel.length();
    TVec3f separation,direction;
    if(bound->getKind()==ObjColBase::CUBE){
        separation=bound->getPos();
        reflectDirection(separation,mVel,direction,true);
    }else{
        TVec3f center;
        geo->getPosition(&center);
        separation.sub(_10,center);
        separation.y=0.f;
        separation.normalize();
        if(bound->getKind()==ObjColBase::CYLINDER)direction=bound->getPos();
        else{
            direction.sub(mPos,center);
            direction.normalize();
        }
    }
    separation.scale(bound->getBoundDepth());
    // ItemObjMgr applies the accumulated correction after all contacts.
    Vec delta;
    __builtin_memcpy(&delta,_1fd+7,sizeof delta);
    delta.x+=separation.x;
    delta.y+=separation.y;
    delta.z+=separation.z;
    __builtin_memcpy(_1fd+7,&delta,sizeof delta);
    direction.scale(speed*ratio);
    mVel=direction;
}

void ItemObj::doGeoObjectCol(GeographyObj *geo){
    if(mItemKind==8 && mState==8)return;
    switch(geo->getItemReaction().tstFlg(mItemKind)){
    case 1:doReflectGeoObj(geo,_2c);break;
    case 2:setStateDisappear(true);break;
    case 3:{
        TVec3f direction; direction.zero();
        float power=0.f;
        geo->getItemThrowDirPow(&direction,&power,*this);
        setCollideAddVel(direction,power);
        break;
    }
    }
    executeGeoObjHitCallBack(geo);
}

void ItemObj::colItemReflect(ItemObj *a, ItemObj *b, ItemColFlag first, ItemColFlag second){
    TVec3f normal;
    normal.sub(a->mPos,b->mPos);
    const float speed=(a->mVel.length()+b->mVel.length())*.5f+5.f;
    if(a->mItemKind!=b->mItemKind)normal.y=0.f;
    normal.normalize();
    for(int i=0;i<2;i++){
        auto obj=i?b:a;
        if(i)normal.scale(-1.f);
        switch(i?second:first){
        case cColFlag_0:obj->doColMoveReflect(normal,speed);break;
        case cColFlag_1:obj->doColMoveJumpDown(normal,speed);break;
        case cColFlag_2:obj->doColMoveReflectAndStopDisappear(normal,speed);break;
        case cColFlag_3:obj->doColMoveReflectJumpDownAndDisappear(normal,speed);break;
        case cColFlag_4:obj->setStateDisappear(true);break;
        default:break;
        }
    }
}

void ItemObj::doColMoveReflect(TVec3f normal,float speed){
    if(mVel.x==0.f && mVel.z==0.f){
        mVel.add(normal);
        mVel.z+=.1f;
    }
    TVec3f reflected;
    mVel=reflectDirection(normal,mVel,reflected,false)?reflected:normal;
    mVel.scale(speed*getItemBoundRatio());
}
void ItemObj::doColMoveReflectAndStopDisappear(TVec3f normal,float speed){
    if(stopped(*this))setStateDisappear(true);
    else doColMoveReflect(normal,speed);
}
void ItemObj::doColMoveJumpDown(TVec3f normal,float speed){
    doColMoveCommonJumpAndReflect(normal,speed,true);
}
void ItemObj::doColMoveReflectJumpDownAndDisappear(TVec3f normal,float speed){
    if(stopped(*this))setStateDisappear(true);
    else doColMoveCommonJumpAndReflect(normal,speed,false);
}
void ItemObj::doColMoveCommonJumpAndReflect(TVec3f normal,float speed,bool reverse){
    TVec3f reflected;
    reflectDirection(normal,mVel,reflected,true);
    reflected.scale(reverse?-2.f:2.f);
    mVel.normalize();
    mVel.add(reflected);
    mVel.normalize();
    mVel.scale(.4f*speed);
    mVel.y+=32.f;
}

// PAL 80218a6c. Bounce on the horizontal plane, but keep the original
// (unscaled) contact normal for pushing the item clear of the wall.
void ItemObj::moveColWall(CrsGround &ground){
    mTransferFlags|=4;
    TVec3f normal,hit,direction;
    ground.getWallNormal(&normal,&hit);
    const float speed=PSVECMag(&mVel);
    reflectDirection(normal,mVel,direction,true);
    mVel.scale(speed*_2c,direction);
    hit.y+=mDisScaleAnm.y*mHeightOffset;
    normal.scale(5.f);
    mPos.add(hit,normal);
}
