// PAL 802a0a60..802a12f4. The start-grid body pose consumes all four
// wheel contacts immediately after NormalInit, before the first tick.
#include "Yamamoto/kartBody.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartParams.h"
#include <string.h>
extern float *ddSusSettings[21];

void KartSus::InitSettingParam(int wheel){
    int id=mBody->mIdx;
    const float *tune=ddSusSettings[id];
    const TireOp &t=TireOpData[id][wheel];
    const ArmOp &a=ArmOpData[id][wheel];
    const DumpOp &d=DumpOpData[id][wheel];
    mWheel=mLoader->getExModelWheel(wheel);
    mArm=mLoader->getExModelArm(wheel);
    mShock=mLoader->getExModelShock(wheel);
    _b0=_b4=_b8=tune[wheel<2?12:14];
    mTireRadius=t._8;
    PSMTXRotRad(_128,'z',(wheel&1)?0.174444f:-0.174444f);
    _128[0][3]=t._10;
    _128[1][3]=tune[wheel<2?13:15];
    _128[2][3]=t._14;
    PSMTXIdentity(_158);
    PSMTXIdentity(_188);
    for(int i=0;i<3;i++)_188[i][3]=_128[i][3];
    PSMTXIdentity(_1b8);
    _1b8[0][3]=a._0;_1b8[1][3]=a._4;_1b8[2][3]=a._8;
    PSMTXIdentity(_218);
    _218[0][3]=d._0;_218[1][3]=d._4;_218[2][3]=d._8;
}

void KartSus::InitTirePose(int wheel){
    const int id=mBody->mIdx;
    const TireOp &t=TireOpData[id][wheel];
    JGeometry::TVec3f local(_128[0][3]+t._c,_128[1][3]-mTireRadius-_b0,_128[2][3]);
    PSMTXMultVec(mBody->_110,&local,&_cc);
    mCrsGnd.reset();
    mCrsGnd.search(_cc,_cc);
    mCrsGnd.getNormal(&_e4);
    local.y=0;
    PSMTXMultVec(mBody->_110,&local,&_c0);
    _c0.y=mGroundHeight=mCrsGnd.getHeight();
    const BodyOp &body=*BodyOpData[id];
    float offset=mTireRadius-_b0*(wheel<2?body._8:body._c);
    _c0.x+=_e4.x*offset;
    _c0.y+=_e4.y*offset;
    _c0.z+=_e4.z*offset;
    _284.set(0,1,0);
    for(auto &point:_78)point=_c0;
}
void KartSus::Init(int wheel){
    _10c=_110=_278=0;
    mContactArmScale=TireParamsData[mBody->mIdx]->_18;
    mLowSpeedScale=0;
    _124=0;
    _d8.zero();_f0.zero();
    InitSettingParam(wheel);
    InitTirePose(wheel);
}
void KartSus::NormalInit(int wheel){Init(wheel);}
void KartSus::ResetInit(int wheel){Init(wheel);}

// Release_eu 802a12f4. Keep ground history in world coordinates. Apply
// suspension forces at the contact patch so pitch and roll use real torque.
#include "Yamamoto/kartThunder.h"
#include "Yamamoto/kartRescue.h"
#include "Yamamoto/kartCannon.h"
#include <math.h>
using DDVec=JGeometry::TVec3f;
void KartSus::DoSusAction(int index){
    auto b=mBody;
    int wheel=index&3,id=b->mIdx,axle=wheel<2?0:2;
    if(!wheel)b->mTouchNum=0;
    auto tune=ddSusSettings[id];
    const TireOp &t=TireOpData[id][wheel];
    DDVec anchor(_128[0][3]+t._c,_128[1][3],_128[2][3]),sample;
    if(b->getThunder()->mFlags&1){
        float scale=b->getThunder()->getScale();
        anchor.x*=scale;anchor.z*=scale;
    }
    PSMTXMultVec(b->_110,&anchor,&_c0);
    anchor.y-=mTireRadius+_b4;
    PSMTXMultVec(b->_110,&anchor,&sample);
    mCrsGnd.search(sample,_cc);
    int attr=mCrsGnd.getAttribute();
    mLoad=0;_124&=~5;
    if(attr!=2&&attr!=18){
        mCrsGnd.getNormal(&_e4);
        _cc=sample;
        _78[3].set(sample.x,mCrsGnd.getHeight(),sample.z);
        mGroundHeight=.000125f*_78[0].y+.007125f*_78[1].y+.135375f*_78[2].y+.857375f*_78[3].y;
        _c0.y=__builtin_fmaxf(_c0.y,mGroundHeight);
    }
    _284.set(sample.x,mGroundHeight,sample.z);
    for(int i=0;i<3;i++)_78[i]=_78[i+1];
    auto &up=b->_2fc;
    if(attr==2||attr==18||attr==10||up.y<0||(up.y<.1f&&!(b->mCarStatus&0x100000))||
       ((b->getRescue()->mFlags|b->getCannon()->mFlags)&0x20)){
        _b4=_b0;return;
    }
    DDVec arm;
    arm.sub(_c0,_284);
    float dist=arm.length(),len=dist-mTireRadius;
    if(len>_b0){
        _b4=__builtin_fminf(_b0,_b4+.35f*(_b0-_b4));
    }else{
        _124|=1;++b->mTouchNum;
        len=__builtin_fmaxf(0,len);
        float delta=len-_b4;
        float damping=len==_b0?0:delta*tune[delta>=0?5:4]*__builtin_fmaxf(.1f,1-__builtin_fabsf(delta)/tune[11]);
        float gain=2-len/(_b0*tune[7]);
        if(gain>1)gain*=.98f;
        gain=__builtin_fminf(tune[8],__builtin_fmaxf(tune[9],gain));
        mLoad=b->_3a4*__builtin_fminf(95.f,91.f*(tune[axle]*gain*(_b0-len)*.00002f-tune[axle+1]*damping*.000025f));
        if(!(b->mGameStatus&4))mLoad=b->_3a4;
        float side=(b->mCarStatus&3)?.2f:.73f;
        DDVec force(up.x*mLoad*side,up.y*mLoad,up.z*mLoad*side);
        _d8.set(_c0.x-up.x*dist,_c0.y-up.y*dist,_c0.z-up.z*dist);
        b->DoForce(&_d8,&force);
        _b4=len;
    }
    DDVec weight(0.f,tune[6]*b->_3ac,0.f);
    b->DoForce(&_c0,&weight);
}

// Normal driving branch. Resolve slip in the road tangent plane and
// limit the combined traction vector by the available wheel load.
void KartSus::DoTireAction(){
    auto b=mBody;
    if(!(b->mGameStatus&4)||mLoad<=0)return;
    DDVec axis,forward,arm,velocity,lateral,force;
    DDVec local(_128[0][0],_128[1][0],_128[2][0]);
    PSMTXMultVecSR(b->_110,&local,&axis);
    forward.cross(axis,_e4);
    float mag=forward.length();
    if(mag<.0001f)return;
    forward.scale(1.f/mag);
    arm.sub(_d8,b->mPos);
    // GM4P01 DoTireAction 802a1b3c..802a1d88. The angular part
    // uses a scaled arm. The force itself acts at the real contact.
    if(b->_458<=30.f&&!(b->mCarStatus&3))
        GetKartCtrl()->ChaseFnumber(&mLowSpeedScale,.4f,.2f);
    else mLowSpeedScale=1.f;
    arm.scale(5.f*mContactArmScale*mLowSpeedScale);
    bool spiral=b->mBodyGround.getSpiralCode()==1;
    velocity.cross(b->_2c0,arm);
    velocity.scale(spiral?.221f:.15f);
    velocity.add(b->mVel);
    velocity.x-=600.f*_110*forward.x;
    velocity.y-=600.f*_110*forward.y;
    velocity.z-=600.f*_110*forward.z;
    DDVec normal;
    GetKartCtrl()->VectorElement(&normal,&velocity,&_e4);
    normal.scale(spiral?2.3f:2.15f);
    velocity.sub(normal);
    lateral.cross(_e4,forward);
    float slip=velocity.dot(lateral);
    float longitudinal=-velocity.dot(forward)*mLoad;
    float corner=-((b->mCarStatus&3)?250.f:280.f)*slip*mLoad;
    force.scale(longitudinal,forward);
    lateral.scale(corner);
    force.add(lateral);
    int attr=mCrsGnd.getAttribute();
    float grip=attr==6?0:attr==3?b->_534:b->_530;
    mag=force.length();
    if(mag>0&&mag>grip*mLoad)force.scale(__builtin_fmaxf(0,grip*mLoad)/mag);
    b->DoForce(&_d8,&force);
    float reaction=4.f*force.dot(forward)/b->_3a4;
    _110-=reaction;
}
