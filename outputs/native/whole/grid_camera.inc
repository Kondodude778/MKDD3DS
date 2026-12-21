// Release_eu KartCam 802b3154, 802b60a0, 802b6240 and KartDemoCam
// 802d0044..802d0aa4. Keep the original short-angle table quantization.
#include "Kaneshige/RaceMgr.h"
#include "Shiraiwa/JugemMain.h"
#include "Sato/GeographyObjMgr.h"
#include "Kameda/J2DManager.h"
#include "JSystem/JMath/JMath.h"
#include "Yamamoto/kartBody.h"
#include "dolphin/mtx.h"

namespace {
using Point=JGeometry::TVec3f;
float yawOf(const KartBody *b){return __builtin_atan2f(b->_308.x,b->_308.z);}
s16 angleKey(float r){return (s16)(int)((180.f*r/3.141f)*16384.f/90.f);}
Point orbit(const Point &p,float distance,float pitch,float yaw){
    auto a=angleKey(pitch),b=angleKey(yaw);
    float horizontal=distance*JMACosShort(a);
    Point q;
    q.set(p.x+horizontal*JMASinShort(b),p.y+distance*JMASinShort(a),p.z+horizontal*JMACosShort(b));
    return q;
}
void updateView(KartCam *c){
    auto &p=c->mCameraPos;
    auto &q=c->mCameraLookPos;
    Vec eye={p.x,p.y,p.z},up={0,1,0},target={q.x,q.y,q.z};
    C_MTXLookAt(c->mMtx,&eye,&up,&target);
}
Point focus(KartCam *c){
    auto b=c->mTargetBody;
    Point p;
    p.set(b->mPlayerPosMtx[0][3]-b->_350.x,b->mPlayerPosMtx[1][3]-(b->_350.y+c->_17c),
          b->mPlayerPosMtx[2][3]-b->_350.z);
    return p;
}
float pitchOf(KartCam *c){return 3.141f*c->mTargetBody->_4e8/180.f+3.141f*c->_180/180.f;}
float converge(float value,float goal,u16 &timer,u16 duration){
    value+=(goal-value)*(float(timer)/duration);
    if(timer<duration)++timer;
    return value;
}
}
void KartCam::SetClipper(){
    mClipper.setAspect(mAspect);mClipper.setNear(100.f);
    mClipper.setFar(mFar);mClipper.setFovy(mFovY);
    mClipper.calcViewFrustum();
    _16c=mAspect;_170=100.f;_174=mFar;_178=mFovY;
}
void KartCam::CheckClipper(){
    if(_16c!=mAspect||_174!=mFar||_178!=mFovY)SetClipper();
}
void KartCam::SetFovyData(){
    auto race=RaceMgr::getManager();
    int n=race->getCameraNumber(),i=n==2?1:n==3||n==4?2:0;
    mFovY=viewdata[i==2?3:i].fovY;
    int mode=race->getRaceMode();
    if(mode<4||mode>7)return;
    auto kart=race->getKartInfo(mCamNo);
    bool plant=kart->getDriverCharID(0)==0x14||kart->getDriverCharID(1)==0x14;
    auto data=mode==4?balloonMinidata:mode==5?turtleMinidata:mode==6?bombMinidata:devilMinidata;
    if(plant)data=mode<=5?balloonPakkunMinidata:mode==6?bombPakkunMinidata:devilPakkunMinidata;
    mFovY=data[i].fovY;
}
void KartCam::InitOutView(){
    _184=_1a4=_164=0;_1b8=3.14f;
    SetFovyData();
    _1c0=_1c4=_1c8=_1a0=0;_e6=0;
    mCameraLookPos=focus(this);
    _1ac=pitchOf(this);_18c=mTargetBody->_4e4;
    mCameraPos=_200=_20c=orbit(mCameraLookPos,_18c,_1ac,yawOf(mTargetBody)+_1b8);
    updateView(this);
    InitRaceBackView();
    mFlags&=~0x20;
}
void KartCam::DoLookChase(){
    Point p=focus(this);
    mCameraLookPos.x=p.x;mCameraLookPos.z=p.z;
    mCameraLookPos.y+=.89f*(p.y-mCameraLookPos.y);
}
void KartDemoCam::InitLastCam(){
    auto c=mCam;
    mShotTick=mPathTick=mLookTick=0;
    mLookRate=mCamKartDiffLength=0;
    c->InitOutView();
    float yaw=yawOf(mBody);
    if(RaceMgr::getManager()->getCameraNumber()!=1){
        c->_18c*=3.5f;
        c->mCameraPos=orbit(c->mCameraLookPos,c->_18c,c->_1ac,yaw+3.14f);
        updateView(c);
        return;
    }
    auto signal=GetGeoObjMgr()->getJugem(c->mCamNo);
    c->_18c*=.95f;c->_1ac*=.15f;
    _a4=c->mCameraLookPos;
    mCamKartDiff=orbit(_a4,c->_18c,c->_1ac,yaw+3.14f);
    c->mCameraLookPos=orbit(signal->getPosition(),80,0,yaw+3.14f);
    auto curve=c->mPathData;
    curve[0]=c->mCameraPos=orbit(c->mCameraLookPos,200,-.523333f,yaw+2.09333f);
    curve[1]=orbit(_a4,1.3f*mBody->_4e4,0,yaw+1.046666f);
    curve[2]=orbit(_a4,mBody->_4e4,0,yaw+1.91888f);
    curve[3]=mCamKartDiff;
    c->_1b0=c->_1b4=0;
    c->mPathSpline->setAll(curve);
    updateView(c);
}
void KartDemoCam::LastCam(){
    if(RaceMgr::getManager()->getCameraNumber()!=1){VsLastCam();return;}
    auto c=mCam;
    auto &eye=c->mCameraPos;
    auto &look=c->mCameraLookPos;
    switch(mLastPhase){
    case 1:
        if(++mShotTick>=(GETJ2DManager()->getPreRaceWipeType()?3:10))mLastPhase=2;
        break;
    case 2:
        c->mPathData[0]=eye;
        if(++mShotTick>=5)mLastPhase=4;
        break;
    case 4:{
        Point d;d.sub(_a4,look);
        mLookRate=converge(mLookRate,.08f,mLookTick,3200);
        float step=__builtin_sqrtf(d.x*d.x+d.y*d.y+d.z*d.z)*mLookRate;
        look.x+=d.x*mLookRate;look.y+=d.y*mLookRate;look.z+=d.z*mLookRate;
        c->mPathSpline->setAll(c->mPathData);
        c->mPathSpline->getBezierPoint(&eye,c->_1b0);
        c->_1b0=mCamKartDiffLength=converge(mCamKartDiffLength,1,mPathTick,2000);
        if((mBody->mGameStatus&4)&&c->_1b0>=.9999f&&step<.01f){
            mLastPhase=5;mShotTick=0;
        }
        break;
    }
    case 5:{
        c->DoLookChase();
        float pitch=pitchOf(c);
        c->_1ac+=(pitch-c->_1ac)*.04f;
        c->_18c+=(mBody->_4e4-c->_18c)*.02f;
        eye=c->_200=orbit(look,c->_18c,c->_1ac,yawOf(mBody)+3.14f);
        if((mBody->mCarStatus&0x8000)||c->_1ac>=pitch-.01f||c->mCtrl->GetCarSpeed(mBody->mMynum)>=5.f){
            _38=0;c->SetCameraMode(0);c->OutView();
        }
        break;
    }
    }
    updateView(c);
}
void KartCam::SetPtr(){
    auto r=RaceMgr::getManager();
    int views=r->getCameraNumber();
    if(r->isCrsDemoMode()||r->getRaceMode()==8)mPtr=0;
    else if(views==2)mPtr=1+mCamNo;
    else if(views==3||views==4)mPtr=3+mCamNo;
    else mPtr=0;
}
void KartCam::DoMoveCamera(Point *goal,Point *pos){
    const auto b=mTargetBody;
    if(b->mCarStatus&0x500800){_164=0;return;}
    Point d;d.sub(*goal,*pos);
    float target=0,rate=.0052f;
    if(mPtr==7){target=1;rate=.6f;}
    else if(b->mCarStatus&3){
        bool sliding=__builtin_fabsf(b->mSterrNorm)>.017444f;
        target=sliding?.15f:.3f;rate=sliding?.05f:.02f;
    }else if(b->mCarStatus&4){target=.65f;rate=.3f;}
    else if(d.x==0&&d.y==0&&d.z==0)return;
    else if(b->_458<=30){target=.1f;rate=.05f;}
    else if(b->_458>130)target=b->_4ec;
    _164+=(target-_164)*rate;
    pos->x+=d.x*_164;pos->y+=d.y*_164;pos->z+=d.z*_164;
}
// Ordinary driving. Rescue, water, ceilings and special collision
// responses still need their individual PAL camera branches.
void KartCam::OutView(){
    auto b=mTargetBody;
    DoLookChase();
    float slope=__builtin_fabsf(b->_464)/.174444f;
    if(slope>1)slope=1;
    if(slope<.1f)slope=0;
    _1a8=-b->_464*(.7f*slope);
    _184+=(_1a8+_1a4-_184)*.1f;
    float pitch=_1ac+_184+_1c4;
    float floor=(b->mCarStatus&0x8100000000ULL)?-1.395555f:-.174444f;
    if(pitch<floor)pitch=floor;
    if(pitch>1.55305f)pitch=1.55305f;
    _18c+=(b->_4e4+_1c0+_1c8-_18c)*.1f;
    _1c8*=.95f;
    auto goal=orbit(mCameraLookPos,_18c,pitch,yawOf(b)+_1b8+_1d0);
    _1dc=_200;
    _200.y=goal.y;
    DoMoveCamera(&goal,&_200);
    Point d;d.sub(_200,mCameraLookPos);
    float len2=d.x*d.x+d.y*d.y+d.z*d.z;
    if(len2>1.e-6f){
        float factor=_18c/__builtin_sqrtf(len2);
        _200.set(mCameraLookPos.x+d.x*factor,mCameraLookPos.y+d.y*factor,mCameraLookPos.z+d.z*factor);
    }else _200=goal;
    mCameraPos=_20c=_200;
    updateView(this);
}
