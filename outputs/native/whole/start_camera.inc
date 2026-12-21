// PAL KartDemoCam opening sequence, Release_eu 802ce8e8..802cf758,
// 802d0aa4..802d11c8. Keep the original 0x3c tick field in the class.
#include "Kaneshige/RaceMgr.h"
#include "Yamamoto/kartCamera.h"
#include "Kameda/J2DManager.h"
#include "dolphin/mtx.h"

namespace {
using Pos = JGeometry::TVec3f;
CrsData *openingCourse(){
    return RaceMgr::getCurrentManager()->getCourse()->getCrsData();
}
void aim(KartCam *cam,const CrsData::Camera *shot){
    auto &p=cam->mCameraPos;
    auto &t=cam->mCameraLookPos;
    if(shot->getKind()==1){
        Pos dir;
        shot->getFrontDirection(&dir);
        t.set(p.x+10*dir.x,p.y+10*dir.y,p.z+10*dir.z);
    }
    Vec eye={p.x,p.y,p.z},target={t.x,t.y,t.z},up={0,1,0};
    C_MTXLookAt(cam->mMtx,&eye,&up,&target);
}
void approach(Pos &p,const Pos &end,float amount){
    p.x+=(end.x-p.x)*amount;
    p.y+=(end.y-p.y)*amount;
    p.z+=(end.z-p.z)*amount;
}
const Pos *pathPoint(CrsData *course,const CrsData::Camera *shot,unsigned i){
    int id=shot->getPathID();
    if(id<0||id>=course->getPathNumber())return nullptr;
    auto point=course->getPointData(id,i);
    return point?&point->pos:nullptr;
}
}
void KartDemoCam::Init(KartCam *cam){
    mCam=cam;mBody=cam->getBody();_38=0;mStartId=-1;
    mLastPhase=_3b=0;mShotTick=0;
    _4c=1000.f;_50=_54=_58=0;
}
u8 KartDemoCam::GetStartID(){
    mStartId=openingCourse()->getStartCameraID();
    return mCam->GetCameraMode()==2||mStartId!=-1;
}
void KartDemoCam::InitStartID(bool last){
    _38=1;
    if(last)SetLastDemo();
    else InitStartDemoCam();
}
void KartDemoCam::SetLastDemo(){
    _38|=4;mLastPhase=1;mShotTick=0;
    if(!mCam->mCamNo)mCam->mCtrl->mBitfield|=2;
    InitLastCam();
}
void KartDemoCam::InitStartDemoCam(){
    auto course=openingCourse();
    auto shot=course->getCameraData(mStartId);
    if(!shot)return;
    mShotTick=0;
    if(shot->getKind()==6)shot->getPosition(&mCam->mCameraPos);
    else {
        auto first=pathPoint(course,shot,0);
        if(!first)return;
        mCam->mCameraPos.set(*first);
    }
    shot->getTargetPos(&mCam->mCameraLookPos);
    mCam->SetFovy(shot->getFovy());
    aim(mCam,shot);
}
void KartDemoCam::SetNextID(){
    auto shot=openingCourse()->getCameraData(mStartId);
    mStartId=shot?shot->getNextCameraID():-1;
    if(mStartId>=0){InitStartDemoCam();return;}
    if(!(_38&12)&&GETJ2DManager())GETJ2DManager()->startPreRace();
    _38|=4;mLastPhase=0;
}
void KartDemoCam::StartDemoCam(){
    if(_38&4){LastCam();return;}
    auto course=openingCourse();
    auto shot=course->getCameraData(mStartId);
    if(!shot)return;
    unsigned kind=shot->getKind();
    if(kind!=1&&kind!=4&&kind!=5&&kind!=6)return;
    Pos &moving=kind==6?mCam->mCameraLookPos:mCam->mCameraPos;
    const Pos *end=kind==6?&shot->mTargetPos2:pathPoint(course,shot,1);
    if(!end)return;
    float rate=.0005f*shot->getPathSpeed();
    if(shot->getTime()){
        if(mShotTick<65535)++mShotTick;
        if(mShotTick>=shot->getTime()){SetNextID();return;}
    }else{
        float x=end->x-moving.x,y=end->y-moving.y,z=end->z-moving.z;
        if(rate<=0||rate*rate*(x*x+y*y+z*z)<25.f){SetNextID();return;}
    }
    approach(moving,*end,rate);
    if(kind==5)approach(mCam->mCameraLookPos,shot->mTargetPos2,.01f);
    float f=mCam->GetFovy();
    mCam->SetFovy(shot->getFovy2()?f+.01f*(shot->getFovy2()-f):shot->getFovy());
    aim(mCam,shot);
}
void KartDemoCam::StartDemoView(){StartDemoCam();}
void KartDemoCam::DoExecution(){
    if(!(_38&1))return;
    if(_38&4){
        _38=0;mCam->SetCameraMode(0);mCam->InitOutView();
        if(!mCam->mCamNo)mCam->mCtrl->mBitfield|=2;
    }else{
        if(!(_38&8)&&GETJ2DManager())GETJ2DManager()->startPreRace();
        _38|=8;
    }
}
