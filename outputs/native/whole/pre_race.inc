// PAL PreRace2D timing (80153694, 801537dc, 801544e8). J2DManager
// already gates calc on pause and race start. The layout is separate.
#include "Kaneshige/RaceMgr.h"
#include "Kameda/J2DManager.h"
PreRace2D::PreRace2D(JKRHeap *) {
    mWipeType=RaceMgr::getManager()->isCrsDemoMode()?0:1;
    init();
}
void PreRace2D::init(){
    mFrame=mStatus=0;
    mRootFrame=mPictureFrame=0.f;
}
void PreRace2D::start(){
    mFrame=mWipeType?1:180;
    mStatus=0;
}
void PreRace2D::calc(){
    if(mWipeType==1){
        if(!mFrame)return;
        if(mFrame>=30){
            GETJ2DManager()->mDuration=0;
            mStatus=4;mFrame=0;
        }else{
            GETJ2DManager()->mDuration=30-mFrame;
            mStatus=3;++mFrame;
        }
        return;
    }
    if(mFrame<180){
        mStatus=0;
        if(mFrame==179)mFrame=0;
    }else if(mFrame==180)mStatus=1;
    else if(mFrame==181)mStatus=2;
    else if(mFrame<250)mStatus=3;
    else{
        mStatus=4;mWipeType=1;mFrame=0;
        return;
    }
    if(++mPictureFrame>=60.f)mPictureFrame=0.f;
    mRootFrame=mFrame++;
    if(mStatus==3)mRootFrame=mPictureFrame=200.f;
}
