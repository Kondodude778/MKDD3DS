// Release_eu 802B3260..802B3380. The viewport and scissor are independent.
// Each pass restores its perspective after the previous J2D orthographic pass.
#include "Kaneshige/KartMtx.h"
#include "Kaneshige/RaceMgr.h"
#include <dolphin/gx.h>
GrafPort::GrafPort(int x,int y,int w,int h,float fov,float nearZ,float farZ)
    : J2DPerspGraph(x,y,w,h,fov,nearZ,farZ),
      mCamAspect(1),mCamNear(0),mCamFar(0) {}
void GrafPort::SetParam(float aspect,float nearZ,float farZ){
    mCamAspect=aspect;
    mCamNear=nearZ;
    mCamFar=farZ;
}
void GrafPort::setPort(){
    J2DGrafContext::setPort();
    KartMtxPerspective(mMtx44,mFovY,mCamAspect,mCamNear,mCamFar,
                       RaceMgr::getCurrentManager()->isMirror());
    GXSetProjection(mMtx44,GX_PERSPECTIVE);
}
