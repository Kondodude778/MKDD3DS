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

// A140 Z. Only the visibility/fade tail needs a completed depth copy.
// Layout and the next capture position still run for every logic tick.
extern "C" int ddDepthPending140(unsigned view);
extern "C" unsigned ddDepthReady140(unsigned view);
extern "C" void ddFence(void);
extern "C" { unsigned ddFlareStats140[4]; }
namespace {
struct Fade140 { DDFlareView *v; unsigned threshold; float factor; };
constexpr unsigned Limit140=64, Never140=0x1000000u;
Fade140 fades140[Limit140];
unsigned length140;
void advance140(DDFlareView &v,bool visible,float factor){
    v.visible=visible;
    v.alpha+=visible?2:-4;
    if(v.alpha<0)v.alpha=0;
    if(v.alpha>v.maxAlpha)v.alpha=v.maxAlpha;
    screenFade(v,factor);
}
}
// Called once the existing queue drain has published all four views.
// A threshold of zero always passes, Never140 always fails, including
// invisible ticks between visible ones belonging to the same capture.
extern "C" int ddFlarePending145(){return length140!=0;}
extern "C" void ddFlareResolve140(){
    for(unsigned i=0;i<length140;++i){
        const auto &a=fades140[i];
        advance140(*a.v,ddDepthReady140(a.v->view)>=a.threshold,a.factor);
    }
    ddFlareStats140[1]+=length140;
    length140=0;
}
extern "C" void ddFlareBarrier140(){
    if(!length140)return;
    ddFence();
    // FrameBegin failure leaves the old ready mask, just as ddDepthRead does.
    if(length140)ddFlareResolve140();
}
extern "C" void ddFlareDrop140(DDFlareView *view){
    unsigned kept=0;
    if(view)for(unsigned i=0;i<length140;++i)
        if(fades140[i].v!=view)fades140[kept++]=fades140[i];
    ddFlareStats140[3]+=length140-kept;
    length140=kept;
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

    bool visible=depth>=0 && v.x>=v.left && v.x<=v.right && v.y>=v.top && v.y<=v.bottom;
    const float factor=1.f-.7f*SiUtil::getNormalRange(__builtin_fabsf(dx),0,halfWidth);
    if(length140==Limit140){
        ++ddFlareStats140[2];
        ddFlareBarrier140();
    }
    bool pending=false;
    unsigned threshold=visible?0u:Never140;
    if(visible){
        auto drawer=RCMGetManager()->mRaceDrawer;
        if(auto z=drawer?drawer->ddCaptureMgr():nullptr){
            pending=ddDepthPending140(v.view);
            if(pending)threshold=u32(depth);
            else {
                visible=z->getZValue(8,v.view)>=u32(depth);
                threshold=visible?0u:Never140;
            }
            z->setPosition(8,v.view,s16(v.x),s16(v.y));
        }
    }
    if(pending||length140){
        fades140[length140++]={&v,threshold,factor};
        ++ddFlareStats140[0];
    }else advance140(v,visible,factor);
}
