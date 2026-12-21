// PAL CenterLine controller, 802266e8..802272dc. Branch selection is
// virtual and the shell controllers may change direction during that call.
#include "Kaneshige/CenterLine.h"
#include "Yamamoto/kartCtrl.h"
#include "JSystem/JMath/JMath.h"

using JGeometry::TVec3f;
namespace {
TVec3f horizontal(const TVec3f &to,const TVec3f &from){
    return TVec3f(to.x-from.x,0.f,to.z-from.z);
}
}

void CLPointController::reset(){
    mPrev=mNext=nullptr;
    _c.zero();
    _18.zero();
    mIsReverse=false;
}
void CLPointController::init_ByKartIndex(int kart){
    mPrev=GetKartCtrl()->GetKartCenterPtr(kart);
    mNext=calcNextPoint(mPrev);
    calcCLDir();
}
void CLPointController::init_ByCLPointPtr(CLPoint *point){
    mPrev=point->getPrevPoint(0);
    mNext=point;
    calcCLDir();
}
bool CLPointController::chkArriveAtFwPoint(const TVec3f &pos,float radius){
    TVec3f next;
    mNext->getPosition(&next);
    return horizontal(next,pos).length()<radius;
}
bool CLPointController::chkIsOverFwPoint(const TVec3f &pos){
    TVec3f next,cross;
    mNext->getPosition(&next);
    TVec3f delta=horizontal(pos,next);
    cross.cross(_c,delta);
    // The game compares the table-quantized angle in degrees.
    return __builtin_fabsf(JMAAtan2Radian(cross.length(),_c.dot(delta)))*57.29578f<90.f;
}
bool CLPointController::doNextChkIsOverFwPoint(const TVec3f &pos){
    if(!chkIsOverFwPoint(pos))return false;
    changeNextPoint();
    return true;
}
void CLPointController::changeNextPoint(){
    mPrev=mNext;
    mNext=calcNextPoint(mPrev);
    calcCLDir();
}
void CLPointController::calcCLDir(){
    TVec3f next,prev;
    mNext->getPosition(&next);
    mPrev->getPosition(&prev);
    _c=horizontal(next,prev);
    _c.normalize();
    _18.set(_c.z,0.f,-_c.x);
}
void CLPointController::calcFirstCLbyAngle(const TVec3f &pos,int limit,float threshold){
    CLPoint *prev=mPrev;
    for(int i=0;i<limit;i++){
        CLPoint *candidate=calcNextPoint(prev);
        TVec3f next,target;
        mNext->getPosition(&next);
        candidate->getPosition(&target);
        // Preserve the original forward point as the pivot throughout.
        TVec3f dir=horizontal(target,next),approach=horizontal(next,pos);
        dir.normalize();
        approach.normalize();
        if(i==limit-1||approach.dot(dir)<threshold){
            mPrev=prev;
            mNext=candidate;
            break;
        }
        prev=candidate;
    }
    calcCLDir();
}
CLPoint *CLPointController::calcNextPoint(CLPoint *point){
    int i=findNextPointNo(point);
    return mIsReverse?point->getPrevPoint(i):point->getNextPoint(i);
}
// PAL 80226ef8 selects the first branch unless overridden.
int CLPointController::findNextPointNo(CLPoint *){return 0;}
void CLPointController::recursiveTargetCalc(CLPoint *point,int group,int *branch,u8 *depth,bool *found){
    if(++*depth>2)return;
    int n=mIsReverse?point->getPrevPointNumber():point->getNextPointNumber();
    for(int i=0;i<n;i++){
        if(*depth==1)*branch=i;
        CLPoint *p=mIsReverse?point->getPrevPoint(i):point->getNextPoint(i);
        if(p->getGroupID()==group)*found=true;
        else if(p->getDivPoint()){
            recursiveTargetCalc(p->getDivPoint(),group,branch,depth,found);
            --*depth;
        }
        if(*found)return;
    }
}
