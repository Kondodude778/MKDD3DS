// Release_eu DemoView 802ce51c, DoDemoView 802ce140. The racing
// camera changes mode without calling KartCam::Init again at the line.
#include "Yamamoto/kartBody.h"
void KartDemoCam::DemoView(){
    auto c=mCam;
    auto course=openingCourse();
    c->mArea.searchCamera(mBody->mPos);
    int id=c->mArea.getCameraID();
    auto shot=id>=0&&id<course->getCameraNumber()?course->getCameraData(id):nullptr;
    auto &eye=c->mCameraPos;
    auto &look=c->mCameraLookPos;
    unsigned kind=shot?shot->getKind():~0u;
    Pos target;
    auto &mtx=mBody->mPlayerPosMtx;
    target.set(mtx[0][3],mtx[1][3]+(kind==0x100?0.f:30.f),mtx[2][3]);
    auto first=kind==0x101?pathPoint(course,shot,0):nullptr;
    auto end=first?pathPoint(course,shot,1):nullptr;
    if(kind!=0x100&&kind!=0x102&&!end){
        // PAL no-area polar view (radius 500, elevation 20 degrees).
        c->mCurCamIdx=-1;
        c->SetFovy(viewdata[c->mPtr<8?c->mPtr:0].fovY);
        look.set(mtx[0][3]-mBody->_350.x,mtx[1][3]-mBody->_350.y,mtx[2][3]-mBody->_350.z);
        eye.set(look.x,look.y+500.f*__builtin_sinf(.348888f),look.z+500.f*__builtin_cosf(.348888f));
        Vec a={eye.x,eye.y,eye.z},b={look.x,look.y,look.z},up={0,1,0};
        C_MTXLookAt(c->mMtx,&a,&up,&b);
        return;
    }
    if(id!=c->mCurCamIdx){
        c->mCurCamIdx=id;
        c->SetFovy(shot->getFovy());
        if(first)eye.set(*first);
        else shot->getPosition(&eye);
        look.set(target);
        if(kind==0x102)mCamKartDiff.sub(eye,look);
    }else{
        if(end){
            int speed=shot->getPathSpeed();
            approach(eye,*end,.0005f*(speed==0?1:speed>100?100:speed));
        }
        approach(look,target,kind==0x100?.3f:.6f);
        if(kind==0x102)eye.add(look,mCamKartDiff);
        float f=c->GetFovy();
        c->SetFovy(shot->getFovy2()?f+.01f*(shot->getFovy2()-f):shot->getFovy());
    }
    aim(c,shot);
}
