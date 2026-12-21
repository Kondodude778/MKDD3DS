// PAL 8026eef4..8026f408. Project the world source once per camera.
// Depth is from the previous capture. Request the next sample without
// introducing a GPU wait during simulation.
#include "Kaneshige/RaceMgr.h"
#include "Osako/system.h"
#include "Shiraiwa/SiUtil.h"
#include "Yamamoto/kartCamera.h"
#include "flare_state.h"
#include <math.h>

namespace {
// PAL 8026e6dc..8026e888. The wash and the individual sprites fade at
// different rates. Losing visibility during the attack still contributes
// that frame's +8 before release. Do not restart during release.
void screenFade(DDFlareView &v,float factor){
    switch(v.screenMode){
    case 0:
        if(v.visible&&!v.wasVisible){
            v.screenMode=1;
            v.screenAccumulator=0;
            v.wasVisible=true;
        }
        break;
    case 1:
        if(v.wasVisible&&!v.visible){
            v.screenMode=3;
            v.wasVisible=false;
        }
        v.screenAccumulator+=8;
        if(v.screenAccumulator>v.screenMax){
            v.screenAccumulator=v.screenMax;
            v.screenMode=2;
        }
        break;
    case 2:
        if(!v.visible){
            v.screenMode=3;
            v.wasVisible=false;
        }
        v.screenAccumulator-=4;
        if(v.screenAccumulator<v.screenMin)v.screenAccumulator=v.screenMin;
        break;
    case 3:
        v.screenAccumulator-=4;
        if(v.screenAccumulator<0){
            v.screenAccumulator=0;
            v.screenMode=0;
        }
        break;
    }
    v.screenAlpha=int(v.screenAccumulator*factor);
}
}

void ddFlareCalc(DDFlareView &v,const JGeometry::TVec3f &source){
    JGeometry::TVec2f point;
    int depth=SiUtil::getScreenPosCheckMirror(v.view,source,&point);
    if(depth<0){
        auto camera=RCMGetCamera(v.view);
        point.x=camera->GetVpPosh()-1;
        point.y=camera->GetVpPosv()-1;
    }
    JGeometry::TBox2f viewport;
    SiUtil::getViewport(&viewport,v.view);
    v.left=viewport.i.x; v.top=viewport.i.y;
    v.right=viewport.f.x; v.bottom=viewport.f.y;
    v.x=point.x; v.y=point.y;
    float halfWidth=(v.right-v.left)*.5f;
    float height=v.bottom-v.top;
    float screenHeight=System::get2DVpH();
    if(height<=0 || halfWidth<=0 || screenHeight<=0)return;
    float dx=v.right-halfWidth-v.x,dy=v.bottom-height*.5f-v.y;
    float radius=120.f*(height/screenHeight);
    v.distance=(dx*dx+dy*dy)/(radius*radius);
    if(v.distance>1.f)v.distance=1.f;
    v.angle=atan2f(-dx,dy);
    ddFlareLayout(v,dx,dy);

    v.visible=depth>=0 && v.x>=v.left && v.x<=v.right && v.y>=v.top && v.y<=v.bottom;
    if(v.visible){
        auto drawer=RCMGetManager()->mRaceDrawer;
        if(auto z=drawer?drawer->ddCaptureMgr():nullptr){
            auto previous=z->getZValue(8,v.view);
            z->setPosition(8,v.view,s16(v.x),s16(v.y));
            if(previous<u32(depth))v.visible=false;
        }
    }
    v.alpha+=v.visible?2:-4;
    if(v.alpha<0)v.alpha=0;
    if(v.alpha>v.maxAlpha)v.alpha=v.maxAlpha;
    screenFade(v,1.f-.7f*SiUtil::getNormalRange(__builtin_fabsf(dx),0,halfWidth));
}
