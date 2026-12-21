// PAL 8026ed54 and 8026f408. Preserve the index of each gap in the line.
#include "flare_state.h"
#include "Osako/System.h"
#include "Kaneshige/RaceMgr.h"

namespace {
struct Slot { int texture; float size; u8 r,g,b; };
// PAL 80366418, texture 5 denotes an unused slot.
constexpr Slot line[]={
    {1,10.f,35,70,175}, {5,0,0,0,0},
    {3,.7f,100,100,200}, {3,1.f,75,170,75},
    {0,2.f,125,125,50}, {0,1.5f,60,30,30},
    {5,0,0,0,0}, {5,0,0,0,0},
    {1,.35f,245,160,255}, {0,3.37f,125,30,0},
    {3,.8f,125,75,75}, {3,1.f,170,125,75},
    {3,1.57f,100,150,195}, {0,2.27f,0,50,125},
    {1,.3f,185,200,255}, {1,3.8f,150,40,40},
    {0,5.f,45,140,145}, {0,2.f,30,100,175},
    {5,0,0,0,0}, {5,0,0,0,0}, {2,10.f,255,255,255}
};
static_assert(sizeof(line)/sizeof(*line)==21);
}

void ddFlareInitLayout(DDFlareView &v){
    const int views=RCMGetManager()->getConsoleNumber();
    float aspect=1;
    if(views==2)aspect=System::getPerspAspectDiv2()/System::getPerspAspect();
    else if(views>=3)aspect=System::getPerspAspectDiv4()/System::getPerspAspect();
    const float sx=(v.right-v.left)/(aspect*System::get2DVpW());
    const float sy=(v.bottom-v.top)/System::get2DVpH();
    v.spacing=0;
    for(int i=0;i<21;++i){
        const Slot &s=line[i];
        auto &sprite=v.sprites[i];
        sprite.texture=s.texture==5?-1:s.texture;
        sprite.scaleX=sx*s.size;
        sprite.scaleY=sy*s.size;
        sprite.x=sprite.y=0;
        sprite.rgba=(u32(s.r)<<24)|(u32(s.g)<<16)|(u32(s.b)<<8);
        sprite.tinted=s.texture!=2;
    }
}

void ddFlareLayout(DDFlareView &v,float dx,float dy){
    // Horizontal alignment retains the last set of offsets on PAL.
    if(dy==0.f)return;
    float height=__builtin_fabsf(dy);
    const float step=2.f*(1.05f*height)/21.f;
    const float square=dx*dx+height*height;
    if(square>32.f*__FLT_EPSILON__)height*=1.f/__builtin_sqrtf(square);
    v.spacing=step/height;
    for(int i=0;i<21;++i)if(v.sprites[i].texture>=0)
        v.sprites[i].y=(step*i)/height;
}
