// PAL ItemObj motion, 80215f50..80216168, 80216e84, 80217058,
// 80219774..80219968 and 80219bbc. All positions are world-space.
#include "Sato/ItemSuccession.h"
#include "Sato/ObjUtility.h"
#include "Yamamoto/kartCtrl.h"

using JGeometry::TVec3f;

void ItemObj::getModelUpDir(TVec3f *out){
    const auto &m=mModel.getBaseTRMtx();
    out->set(m[0][1],m[1][1],m[2][1]);
}
void ItemObj::getModelFrDir(TVec3f *out){
    const auto &m=mModel.getBaseTRMtx();
    out->set(m[0][2],m[1][2],m[2][2]);
}
void ItemObj::rotationRad(float &angle,float step){
    constexpr float pi=3.14159274f;
    angle+=step;
    if(angle>=pi)angle-=2*pi;
    else if(angle<=-pi)angle+=2*pi;
}
void ItemObj::QuatRotX(float angle,Quaternion *q){
    *q={__builtin_sinf(.5f*angle),0,0,__builtin_cosf(.5f*angle)};
}
void ItemObj::QuatRotY(float angle,Quaternion *q){
    *q={0,__builtin_sinf(.5f*angle),0,__builtin_cosf(.5f*angle)};
}
void ItemObj::getCompVecLength(TVec3f &dir,float &length){
    TVec3f axis,kart,delta;
    const auto &m=ObjUtility::getKartBodyMtx(mOwnerNum);
    axis.set(m[0][0],m[1][0],m[2][0]);
    axis.normalize();
    kart.set(m[0][3],m[1][3],m[2][3]);
    delta.sub(mPos,kart);
    axis.scale(-delta.dot(axis));
    length=axis.length();
    axis.normalize();
    dir=axis;
}
void ItemObj::setCollideAddVel(const TVec3f &direction,const float &amount){
    TVec3f impulse;
    impulse.scale(amount,direction);
    mVel.add(impulse);
}
void ItemObj::doMovePos(){
    if(mVel.y< -95.f)mVel.y=-95.f;
    mPos.add(mVel);
}
void ItemObj::setVelMax(){
    mVel.normalize();
    mVel.scale(mMaxVel);
}
extern "C" double ddCameraGekkoSeedForView(double);
extern "C" double ddCamGekkoSeedSquare(double);
namespace {
static inline float ddFireN2(const TVec3f& v){
    return (float)((double)v.z*v.z+(float)(v.x*v.x))+(float)(v.y*v.y);
}
static inline float ddFireMag(const TVec3f& v){
    const float n=ddFireN2(v);
    if(n==0.f)return n;
    const double seed=ddCameraGekkoSeedForView(n);
    const float sq=(float)ddCamGekkoSeedSquare(seed);
    const float half=(float)(seed*.5);
    const float t=-(float)((double)sq*n-3.);
    return n*(half*t);
}
static inline void ddFireNorm(TVec3f& v){
    const float n=ddFireN2(v);
    if(!(n>32.f*1.1920928955078125e-7f))return;
    const float seed=(float)ddCameraGekkoSeedForView(n);
    const float corr=-(float)((double)n*(float)(seed*seed)-3.);
    v.scale((.5f*seed)*corr);
}
static inline float ddFireRoot(float n){return n>0.f?(float)(ddCameraGekkoSeedForView(n)*(double)n):n;}
}
void ItemObj::setVelUpDown(float up,float down){
    // PAL 80219774 and 8021989C use Gekko magnitude and normalization for every kind.
    const float speed=ddFireMag(mVel), y=mVel.y;
    if(speed==mMaxVel)return;
    mVel.y=0.f; ddFireNorm(mVel);
    mVel.scale(ddFireRoot((float)(speed*speed)-(float)(y*y))*(speed>mMaxVel?down:up));
    mVel.y=y;
    const float after=ddFireMag(mVel);
    if((speed>mMaxVel&&after<mMaxVel)||(speed<mMaxVel&&after>mMaxVel)){ddFireNorm(mVel);mVel.scale(mMaxVel);}
}

namespace {
// PAL 80342468. X and Z share the horizontal curve.
constexpr float equipXZ[]={.0001f,.1f,.230208f,.522222f,.828125f,1,.993956f,.8992f,
    .767467f,.650489f,.6f,.630933f,.7088f,.8112f,.915733f,1};
constexpr float equipY[]={.0001f,.188889f,.411111f,.7f,.988889f,1.211111f,1.3f,1.248f,
    1.124f,.976f,.852f,.8f,.83125f,.9f,.96875f,1};
constexpr float disappearXZ[]={1,1.060372f,1.195699f,1.337298f,1.416487f,1.364581f,
    1.191844f,.97072f,.7258f,.481677f,.262941f,.094185f};
constexpr float disappearY[]={1,.910904f,.730136f,.587474f,.612697f,.832814f,
    1.109365f,1.292958f,1.318254f,1.192908f,.924041f,.52216f};
unsigned word(const u8 *ptr){
    unsigned value;
    __builtin_memcpy(&value,ptr,sizeof value);
    return value;
}
}
void ItemObj::calcEquipAnmScaleUp(TVec3f &scale,u32 delay){
    if(_2a8<delay){scale.setAll(.0001f);return;}
    unsigned i=_2a8-delay;
    if(i>=16){scale.setAll(1.f);mTransferFlags|=0x20;}
    else scale.set(equipXZ[i],equipY[i],equipXZ[i]);
}
void ItemObj::executeEquipScaleUp(u32 delay,float factor){
    calcEquipAnmScaleUp(mDisScaleAnm,delay);
    mDisScaleAnm.scale(mEquipScale*factor);
    ++_2a8;
}
void ItemObj::doEquipScaleUp(float equip){
    if((mTransferFlags&0x20)||(mState!=1&&mState!=5))return;
    mEquipScale=equip;
    unsigned delay=3;
    float factor=1.f;
    if(IsSuccessionChildItem()){
        auto parent=mSuccessionParent;
        delay=0;
        switch(word(parent->_2c8+12)){
        case 0:delay=word(mJuggle->_8+20);break;
        case 1:
            delay=mBuild->_8[0x2d-8];
            if(parent->getSuccessionItemNum()>1)factor=getThunderScale();
            break;
        }
    }
    executeEquipScaleUp(delay,factor);
}
void ItemObj::calcForceDisappearScaleDown(TVec3f &scale,u32 delay){
    if(mWaitFrame<delay){scale.setAll(1.f);return;}
    unsigned i=mWaitFrame-delay;
    if(i>=12)scale.zero();
    else scale.set(disappearXZ[i],disappearY[i],disappearXZ[i]);
}
void ItemObj::doForceDisappearScaleDown(){
    calcForceDisappearScaleDown(mDisScaleAnm,0);
    mDisScaleAnm.scale(mEquipScale);
}
void ItemObj::calcScale(float equip,float limit,float multiplier){
    if((mTransferFlags&0xd)||word(_132+2))return;
    switch(mState){
    case 1:case 5:doEquipScaleUp(equip);return;
    case 7:doForceDisappearScaleDown();return;
    case 4:case 6:
        mEquipScale=mEquipScale<3.f?mEquipScale+.2f:3.f;
        break;
    case 2:case 3:
        if(mEquipScale<limit){
            mEquipScale*=multiplier;
            if(mEquipScale>limit)mEquipScale=limit;
        }
        break;
    default:return;
    }
    mDisScaleAnm.setAll(mEquipScale);
    if(mBounds)mBounds->setScale(mEquipScale);
}

// PAL 8021a230. KartCtrl already implements the same flag and scale lookup.
#include "Yamamoto/kartCtrl.h"
float ItemObj::getThunderScale(){
    return GetKartCtrl()->GetKartScale(mOwnerNum);
}

// PAL 80200894 writes only the rotation block. Callers may have an
// existing translation. An effectively zero axis produces cos(a) * I.
namespace JGeometry {
template<> void TRotation3<TMtx34f>::setRotate(const TVec3f &axis,float angle){
    TVec3f v=axis;
    if(v.isZero())v.zero();else v.normalize();
    const float x=v.x,y=v.y,z=v.z;
    const float s=__builtin_sinf(angle),c=__builtin_cosf(angle),t=1.f-c;
    mMtx[0][0]=c+t*x*x; mMtx[0][1]=t*x*y-s*z; mMtx[0][2]=t*x*z+s*y;
    mMtx[1][0]=t*x*y+s*z; mMtx[1][1]=c+t*y*y; mMtx[1][2]=t*y*z-s*x;
    mMtx[2][0]=t*x*z-s*y; mMtx[2][1]=t*y*z+s*x; mMtx[2][2]=c+t*z*z;
}
}
namespace {
void rotateVelocity(TVec3f &dst,const TVec3f &src,const TVec3f &axis,float radians){
    JGeometry::TRot3f m;
    m.setRotate(axis,radians);
    m.mMtx[0][3]=m.mMtx[1][3]=m.mMtx[2][3]=0;
    PSMTXMultVec(m,&src,&dst);
}
float slopeAngle(const TVec3f &a,const TVec3f &b){
    TVec3f cross;
    cross.cross(a,b);
    return __builtin_fabsf(JMAAtan2Radian(PSVECMag(&cross),a.dot(b)));
}
constexpr float toDegrees=57.29577951f;
}
// PAL 802158dc, 802196b0, 80219ea8. The body matrix may carry scale.
void ItemObj::getVelStickXThrow(TVec3f *out,float strength,float deadzone){
    out->zero();
    float stick=GetKartCtrl()->GetItemStickX(mOwnerNum);
    if(__builtin_fabsf(stick)>deadzone){
        ObjUtility::getKartXdir(mOwnerNum,out);
        out->scale(-stick*strength);
    }
}
void ItemObj::setInitThrowDir(TVec3f *out,float lift,bool keepUphill){
    TVec3f up;
    ObjUtility::getKartZdir(mOwnerNum,out);
    if(keepUphill&&out->y>0.f)return;
    ObjUtility::getKartYdir(mOwnerNum,&up);
    up.scale(lift);
    out->add(up);
    stVecNormalize(*out);
}
void ItemObj::calcAllUseInitVel(u8 index,float spacing){
    TVec3f up;
    ObjUtility::getKartYdir(mOwnerNum,&up);
    const float degrees=index*spacing-spacing*(.5f*(mSuccessionParent->get_1fc()-1));
    rotateVelocity(mVel,mVel,up,degrees*.01745329252f);
    _12c&=~1u;
}
// PAL 80219968, 80219088. Keep the sign test in quantized angle space
// so an exactly perpendicular heading uses the same branch as PAL.
void ItemObj::calcGndNormal(TVec3f *normal,CrsGround &ground,float limit,float weight){
    TVec3f target;
    ground.getNormal(&target);
    if(slopeAngle(*normal,target)*toDegrees>limit){
        target.scale(weight);
        normal->add(target);
        stVecNormalize(*normal);
    }
}
void ItemObj::doMoveGndParallel(const TVec3f &direction,float bounce){
    TVec3f up,heading,slope,axis;
    up.set(0,1,0);
    float angle=slopeAngle(up,mNormal);
    heading.set(mVel.x,0.f,mVel.z);
    stVecNormalize(heading);
    slope.set(mNormal.x,0.f,mNormal.z);
    float length=PSVECMag(&slope);
    stVecNormalize(slope);
    if(!slope.isZero())angle*=(1.f-length)*__builtin_fabsf(slope.dot(heading));
    axis.cross(up,direction);
    if(slopeAngle(heading,mNormal)*toDegrees>=90.f)angle=-angle;
    rotateVelocity(mVel,direction,axis,angle);
    if(mItemKind==9){
        ddFireNorm(mVel);
        mVel.scale(ddFireRoot((float)(mMaxVel*mMaxVel)-(float)(bounce*bounce)));
    }else{
        stVecNormalize(mVel);
        float remaining=mMaxVel*mMaxVel-bounce*bounce;
        mVel.scale(remaining>0.f?__builtin_sqrtf(remaining):remaining);
    }
    mVel.y+=bounce;
}

// PAL 80219318: released item velocity incorporates the driver's body,
// vertical aim, horizontal aim or hand offset, then the original cap.
void ItemObj::initThrowVel(float forwardScale,float upScale,float handStrength){
    TVec3f carry;GetKartCtrl()->GetBodyVel(mOwnerNum,&carry);
    carry.y*=.3f;mVel.add(carry);
    float y=GetKartCtrl()->GetItemStickY(mOwnerNum);
    if(y>0.f){
        if(y<.8f)y*=.6f;
        TVec3f forward,up;ObjUtility::getKartZdir(mOwnerNum,&forward);ObjUtility::getKartYdir(mOwnerNum,&up);
        forward.scale(y*forwardScale);up.scale(y*upScale);forward.add(up);mVel.add(forward);
    }
    float x=GetKartCtrl()->GetItemStickX(mOwnerNum);TVec3f side;ObjUtility::getKartXdir(mOwnerNum,&side);
    if(__builtin_fabsf(x)>.1f){side.scale(-x*35.f);mVel.add(side);}
    else{
        TVec3f center,delta;ObjUtility::getKartPos(mOwnerNum,&center);delta.sub(mPos,center);
        // Paired-single dot product: round y*y and fused x*x+y*y before z.
        float dot=static_cast<float>(double(delta.x)*double(side.x)+double(delta.y*side.y));
        dot+=delta.z*side.z;side.scale(-dot);
        float length=PSVECMag(&side);stVecNormalize(side);
        side.scale((-handStrength*length)/(2.f*mVel.y));mVel.add(side);
    }
    if(PSVECMag(&mVel)>300.f){stVecNormalize(mVel);mVel.scale(300.f);}
}
