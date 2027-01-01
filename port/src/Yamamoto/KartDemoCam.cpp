#include "Yamamoto/KartDemoCam.h"
extern "C" bool ddActualIntroDispatch(KartDemoCam*,unsigned,unsigned);
#include "Yamamoto/KartDemoCam.h"

#include "JSystem/JAudio/JASFakeMatch2.h"

// comments inside functions are inline functions being called in that function



void KartDemoCam::ChaseFovy(const CrsData::Camera *) {
    // void KartCam::SetFovy(float) {}
    // void CrsData::Camera::getFovy() const {}
    // void CrsData::Camera::getFovy2() const {}
}

void KartDemoCam::DoInitCol() {}

void KartDemoCam::DoCol() {}

void KartDemoCam::InitFixCam() {
    // void CrsData::Camera::getPosition(JGeometry::TVec3<float> *) const {}
}

void KartDemoCam::DoFixCam() {}

void KartDemoCam::InitFixSearchCam() {}

void KartDemoCam::DoFixSearchCam() {}

void KartDemoCam::InitFixChaseCam() {}

void KartDemoCam::DoFixChaseCam() {}

void KartDemoCam::InitChaseCam() {}

void KartDemoCam::DoChaseCam() {}

void KartDemoCam::InitFixPathCam() {
    // void CrsData::Camera::getPathID() const {}
}

void KartDemoCam::DoFixPathCam() {
    // void CrsData::Camera::getPathSpeed() const {}
}

void KartDemoCam::InitChasePathCam() {}

void KartDemoCam::DoChasePathCam() {}

void KartDemoCam::InitFixSplCam() {}

void KartDemoCam::DoFixSplCam() {}

void KartDemoCam::InitChaseSplCam() {}

void KartDemoCam::DoChaseSplCam() {}

void KartDemoCam::InitFixPalaCam() {
    // void CrsData::Camera::getTargetPos2(JGeometry::TVec3<float> *) const {}
    // void CrsData::Camera::getTargetPos(JGeometry::TVec3<float> *) const {}
}

void KartDemoCam::DoFixPalaCam() {}

void KartDemoCam::InitDemoPathCam() {}

void KartDemoCam::DoDemoPathCam() {}

void KartDemoCam::InitDemoParallelView() {}

void KartDemoCam::DemoParallelView() {}

void KartDemoCam::InitDemoGoalView() {}

void KartDemoCam::DemoGoalView() {}

void KartDemoCam::MapView() {}



void KartDemoCam::DemoInitID() {
    // void CrsData::Camera::getKind() const {}
}

void KartDemoCam::InitID() {
    if(ddActualIntroDispatch(this,5u,0))return;}

void KartDemoCam::DoDemoView() {}

void KartDemoCam::LiveViewChange() {}

void KartDemoCam::DoPathEnd(JGeometry::TVec3<float> *, float *) {}

void KartDemoCam::InitStartFixPathCam() {}



void KartDemoCam::InitStartPathCam() {}



void KartDemoCam::InitStartLookPathCam() {}



void KartDemoCam::InitStartOnlyPathCam() {}



void KartDemoCam::InitStartFixCam() {}



void KartDemoCam::InitStartChasePathCam() {}



void KartDemoCam::InitVsLastCam() {}

void KartDemoCam::VsLastCam() {}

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
    if(ddActualIntroDispatch(this,0u,last))return;
    _38=1;
    if(last)SetLastDemo();
    else InitStartDemoCam();
}
void KartDemoCam::SetLastDemo(){
    if(ddActualIntroDispatch(this,2u,0))return;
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
    if(ddActualIntroDispatch(this,3u,0))return;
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
void KartDemoCam::StartDemoView(){
    if(ddActualIntroDispatch(this,1u,0))return;StartDemoCam();}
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
// Release_eu DemoView 802ce51c, DoDemoView 802ce140. The racing
// camera changes mode without calling KartCam::Init again at the line.
#include "Yamamoto/kartBody.h"
void KartDemoCam::DemoView(){
    if(ddActualIntroDispatch(this,4u,0))return;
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
















#include "Osako/kartPad.h"
#include "Kaneshige/RaceDirector.h"
#include "Kameda/J2DManager.h"
#include "Yamamoto/KartDemoCam.h"
#include "Yamamoto/KartMath.h"
#include "Yamamoto/kartCtrl.h"
#include "Sato/GeographyObj.h"
#include "Sato/GeographyObjMgr.h"
#include "Sato/ObjUtility.h"
#include "Kaneshige/RaceMgr.h"
#include "Inagaki/GameSoundMgr.h"
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "Shiraiwa/AnmPlayer.h"
#include "JSystem/JMath/JMath.h"
namespace {
namespace camz {
using HV=JGeometry::TVec3f;
struct HCtx { uint32_t r[32],lr,ctr,xer_ca;unsigned char cr[8];union {double d;uint64_t u;} f[32];double ps1[32];};
template<class T> static inline uint32_t hp(const T*p){return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));}
template<class T> static inline T hld(uint32_t p){T v;__builtin_memcpy(&v,(const void*)p,sizeof(T));return v;}
template<class T> static inline void hst(uint32_t p,T v){__builtin_memcpy((void*)p,&v,sizeof(T));}
#define LD8(x) hld<uint8_t>(x)
#define LD16(x) hld<uint16_t>(x)
#define LDS16(x) hld<int16_t>(x)
#define LD32(x) hld<uint32_t>(x)
#define LD64(x) (uint64_t(LD32(x))<<32|LD32((x)+4))
#define LDF32(x) hld<float>(x)
#define ST8(x,v) hst<uint8_t>(x,v)
#define ST16(x,v) hst<uint16_t>(x,v)
#define ST32(x,v) hst<uint32_t>(x,v)
#define ST64(x,v) do{uint64_t q=(v);ST32(x,q>>32);ST32((x)+4,q);}while(0)
#define STF32(x,v) hst<float>(x,v)
#define SET_CR0(x) (c->cr[0]=CMPS(x,0))
#define ROTL(x,n) (uint32_t((x)<<((n)&31))|uint32_t((x)>>((32-(n))&31)))
#define CMPU(a,b) (uint32_t(a)<uint32_t(b)?8:(uint32_t(a)>uint32_t(b)?4:2))
#define CMPS(a,b) (int32_t(a)<int32_t(b)?8:(int32_t(a)>int32_t(b)?4:2))
#define FCMP(a,b) ((a)<(b)?8:((a)>(b)?4:((a)==(b)?2:1)))
#define CRB(n) ((c->cr[(n)/4]>>(3-((n)&3)))&1)
#define SET_CRB(n,b) do{unsigned char mask=1u<<(3-((n)&3)); c->cr[(n)/4]=(c->cr[(n)/4]&~mask)|((b)?mask:0);}while(0)
static inline uint32_t hcr(HCtx*c){uint32_t x=0;for(auto i:c->cr)x=(x<<4)|i;return x;}
#define GET_CR() hcr(c)
static inline void psq_load(HCtx*c,uint32_t ea,int r,bool one,int){c->f[r].d=LDF32(ea);c->ps1[r]=one?1.f:LDF32(ea+4);}
static inline void psq_store(HCtx*c,uint32_t ea,int r,bool one,int){STF32(ea,c->f[r].d);if(!one)STF32(ea+4,c->ps1[r]);}
template<unsigned PC> static inline void hVirtual(HCtx*c);
static inline double fma(double a,double b,double c){return a*b+c;}

static const KartGamePad* kartPadTable[4]={&gGamePad1P,&gGamePad2P,&gGamePad3P,&gGamePad4P};
static inline int32_t FCTIWZ(double v){return !(v>=-2147483648.)?INT32_MIN:v>2147483647.?INT32_MAX:(int32_t)v;}

// Static native lift from the supplied PAL function listing (gen_heyho_core.py).
static inline void h80019c4c(HCtx *c);
static inline void h800a9d6c(HCtx *c);
static inline void h800aa4a0(HCtx *c);
static inline void h801246c0(HCtx *c);
static inline void h8017e68c(HCtx *c);
static inline void h8017e6f8(HCtx *c);
static inline void h8017e790(HCtx *c);
static inline void h8017e7c4(HCtx *c);
static inline void h8017e848(HCtx *c);
static inline void h8017e874(HCtx *c);
static inline void h8019f7e4(HCtx *c);
static inline void h8029e080(HCtx *c);
static inline void h802a2384(HCtx *c);
static inline void h802a272c(HCtx *c);
static void h802cd298(HCtx *c);
static void h802ce8e8(HCtx *c);
static void h802cec2c(HCtx *c);
static void h802cf098(HCtx *c);
static void h802cf3c4(HCtx *c);
static void h802cf758(HCtx *c);
static void h802cf97c(HCtx *c);
static void h802d0aa4(HCtx *c);
static void h802d0ff4(HCtx *c);
static void h802d11c8(HCtx *c);
static void h802d15c8(HCtx *c);
static void h802d16a4(HCtx *c);
static void h802d170c(HCtx *c);
static void h802d1768(HCtx *c);
static void h802d1d74(HCtx *c);
static void h802d1f00(HCtx *c);
static void h802d1f60(HCtx *c);
static void h802cd298(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); }
 ST32((c->r[1] + (uint32_t)44), c->r[31]);
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->r[4] = 0x80360000u;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 c->r[4]=hp(kartPadTable);
 c->r[31] = c->r[3];
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); }
 c->r[3] = LD32((c->r[4] + (uint32_t)4));
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); }
 c->r[0] = LD32((c->r[3] + (uint32_t)24));
 c->r[0] = c->r[0] & 0x40u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CD2F0; }
 { uint32_t ea = (c->r[31] + (uint32_t)76); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].d=0x1.4000000000000p+4; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)76); STF32(ea, c->f[0].d); }
L_802CD2F0:
 c->r[0] = LD32((c->r[3] + (uint32_t)24));
 c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CD30C; }
 { uint32_t ea = (c->r[31] + (uint32_t)76); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].d=0x1.4000000000000p+4; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)76); STF32(ea, c->f[0].d); }
L_802CD30C:
 { uint32_t ea = (c->r[31] + (uint32_t)76); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].d=0x1.3880000000000p+13; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(1))) { goto L_802CD320; }
 { uint32_t ea = (c->r[31] + (uint32_t)76); STF32(ea, c->f[0].d); }
L_802CD320:
 { uint32_t ea = (c->r[31] + (uint32_t)76); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].d=0x1.9000000000000p+5; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_802CD334; }
 { uint32_t ea = (c->r[31] + (uint32_t)76); STF32(ea, c->f[0].d); }
L_802CD334:
 c->f[3].d=0x1.1dcf1e0000000p-5; c->ps1[3]=c->f[3].d;
 { uint32_t ea = (c->r[3] + (uint32_t)72); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)84); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].d=0x1.6543180000000p+0; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(fma(c->f[3].d, c->f[2].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)84); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)76); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)88); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)84); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
 { double v = (double)(float)(fma(c->f[3].d, c->f[2].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)88); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)88); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(1))) { goto L_802CD370; }
 { uint32_t ea = (c->r[31] + (uint32_t)88); STF32(ea, c->f[0].d); }
L_802CD370:
 { uint32_t ea = (c->r[31] + (uint32_t)88); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].d=-0x1.6543180000000p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_802CD384; }
 { uint32_t ea = (c->r[31] + (uint32_t)88); STF32(ea, c->f[0].d); }
L_802CD384:
 c->r[5] = LD32(c->r[31]);
 c->r[4] = c->r[31] + (uint32_t)140;
 c->r[3]=hp(GetKartCtrl());
 { uint32_t ea = (c->r[31] + (uint32_t)76); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[5] = c->r[5] + (uint32_t)488;
 { uint32_t ea = (c->r[31] + (uint32_t)88); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)84); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 h802a2384(c);
 c->r[3] = LD32(c->r[31]);
 c->r[5] = c->r[1] + (uint32_t)8;
 { uint32_t ea = (c->r[31] + (uint32_t)140); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)144); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)148); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); }
 c->r[6] = LD32(c->r[31]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[0] = LD8((c->r[31] + (uint32_t)59));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_802CD540; }
 c->r[3] = 0x78u;
 c->r[4] = 0x50u;
 c->r[5]=0;
 SET_CRB(6, CRB(6) ^ CRB(6));
 h80019c4c(c);
 c->r[6] = LD32(c->r[31]);
 c->r[3] = 0x78u;
 c->r[4] = 0x64u;
 c->r[5]=0;
 { uint32_t ea = (c->r[6] + (uint32_t)488); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 SET_CRB(6, !(CRB(6) ^ CRB(6)));
 h80019c4c(c);
 c->r[6] = LD32(c->r[31]);
 c->r[3] = 0x78u;
 c->r[4] = 0x78u;
 c->r[5]=0;
 { uint32_t ea = (c->r[6] + (uint32_t)492); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 SET_CRB(6, !(CRB(6) ^ CRB(6)));
 h80019c4c(c);
 c->r[6] = LD32(c->r[31]);
 c->r[3] = 0x78u;
 c->r[4] = 0x8Cu;
 c->r[5]=0;
 { uint32_t ea = (c->r[6] + (uint32_t)496); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 SET_CRB(6, !(CRB(6) ^ CRB(6)));
 h80019c4c(c);
 c->r[3] = 0x122u;
 c->r[4] = 0x50u;
 c->r[5]=0;
 SET_CRB(6, CRB(6) ^ CRB(6));
 h80019c4c(c);
 c->r[6] = LD32(c->r[31]);
 c->r[3] = 0x122u;
 c->r[4] = 0x64u;
 c->r[5]=0;
 { uint32_t ea = (c->r[6] + (uint32_t)500); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 SET_CRB(6, !(CRB(6) ^ CRB(6)));
 h80019c4c(c);
 c->r[6] = LD32(c->r[31]);
 c->r[3] = 0x122u;
 c->r[4] = 0x78u;
 c->r[5]=0;
 { uint32_t ea = (c->r[6] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 SET_CRB(6, !(CRB(6) ^ CRB(6)));
 h80019c4c(c);
 c->r[6] = LD32(c->r[31]);
 c->r[3] = 0x122u;
 c->r[4] = 0x8Cu;
 c->r[5]=0;
 { uint32_t ea = (c->r[6] + (uint32_t)508); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 SET_CRB(6, !(CRB(6) ^ CRB(6)));
 h80019c4c(c);
 c->f[1].d=0x1.6800000000000p+7; c->ps1[1]=c->f[1].d;
 c->r[0] = 0x43300000u;
 c->r[3] = 0x80340000u;
 c->f[0].d=0x1.920c4a0000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[1].d * c->f[31].d); c->f[2].d = v; c->ps1[2] = v; }
 c->r[5]=0;
 ST32((c->r[1] + (uint32_t)32), c->r[0]);
 c->r[6] = 0x168u;
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = 0x78u;
 { double v = (double)(float)(c->f[2].d / c->f[0].d); c->f[3].d = v; c->ps1[3] = v; }
 c->f[2].d=0x1.6800000000000p+8; c->ps1[2]=c->f[2].d;
 c->r[4] = 0xA0u;
 c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[3].d);
 { uint32_t ea = (c->r[1] + (uint32_t)24); ST64(ea, c->f[0].u); }
 c->r[0] = LD32((c->r[1] + (uint32_t)28));
 { int32_t x = (int32_t)c->r[0], y = (int32_t)c->r[6]; int bad = (y == 0) || (x == INT32_MIN && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(-fma(c->f[2].d, c->f[0].d, -c->f[3].d)); c->f[1].d = v; c->ps1[1] = v; }
 SET_CRB(6, !(CRB(6) ^ CRB(6)));
 h80019c4c(c);
 c->f[2].d=0x1.6800000000000p+7; c->ps1[2]=c->f[2].d;
 c->r[3] = 0x80340000u;
 { uint32_t ea = (c->r[31] + (uint32_t)88); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[5]=0;
 c->f[0].d=0x1.920c4a0000000p+1; c->ps1[0]=c->f[0].d;
 c->r[3] = 0x78u;
 { double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->r[4] = 0xB4u;
 { double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
 SET_CRB(6, !(CRB(6) ^ CRB(6)));
 h80019c4c(c);
L_802CD540:
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
 c->r[0] = LD32((c->r[1] + (uint32_t)68));
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
 c->r[31] = LD32((c->r[1] + (uint32_t)44));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)64;
 return;
}
static void h802ce8e8(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-128); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)132), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[29].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[5]=hp(RCMGetManager());
 c->r[30] = c->r[3];
 c->r[4] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[29]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[29];
 h8017e790(c);
 c->r[31] = c->r[3];
 c->r[3] = c->r[29];
 c->r[0] = LDS16((c->r[31] + (uint32_t)60));
 c->r[5] = 0x1u;
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); }
 c->r[4]=hp(RCMGetManager());
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); }
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[5] = LD32(c->r[30]);
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[5] + (uint32_t)488); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); }
 { double v0 = (double)(float)(c->f[1].d - c->f[2].d), v1 = (double)(float)(c->ps1[1] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[5] + (uint32_t)496); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); }
 c->r[3] = LD32((c->r[4] + (uint32_t)68));
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[29] = c->r[3];
 c->r[3] = c->r[1] + (uint32_t)12;
 c->r[28] = LDS16((c->r[29] + (uint32_t)62));
 h800aa4a0(c);
 c->r[3] = c->r[28] ^ 0x80000000u;
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)52), c->r[3]);
 c->r[3] = LDS16((c->r[29] + (uint32_t)52));
 ST32((c->r[1] + (uint32_t)48), c->r[0]);
 c->f[2].d=0x1.0000080000000p+52;
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 c->f[3].d=0x1.0624de0000000p-11; c->ps1[3]=c->f[3].d;
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 if ((CRB(2))) { goto L_802CEA58; }
 c->r[3] = LD16((c->r[30] + (uint32_t)60));
 c->cr[0] = CMPU(c->r[3], 0xFFFFu);
 if ((!CRB(0))) { goto L_802CEA00; }
 c->r[0] = c->r[3] + (uint32_t)1;
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
L_802CEA00:
 c->r[3] = LD16((c->r[30] + (uint32_t)60));
 c->r[0] = LDS16((c->r[29] + (uint32_t)52));
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((CRB(0))) { goto L_802CEAAC; }
 c->r[3] = LD16((c->r[30] + (uint32_t)56));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CEA28; }
 c->r[3] = c->r[30];
 h802d16a4(c);
 goto L_802CEA50;
L_802CEA28:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CEA48; }
 c->r[3] = c->r[30];
 h802d1f00(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CEA50; }
 c->r[0] = 0x0u;
 goto L_802CEAB4;
L_802CEA48:
 c->r[3] = c->r[30];
 h802d0ff4(c);
L_802CEA50:
 c->r[0] = 0x1u;
 goto L_802CEAB4;
L_802CEA58:
 c->f[0].d=0x1.4000000000000p+2; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_802CEAAC; }
 c->r[3] = LD16((c->r[30] + (uint32_t)56));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CEA7C; }
 c->r[3] = c->r[30];
 h802d16a4(c);
 goto L_802CEAA4;
L_802CEA7C:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CEA9C; }
 c->r[3] = c->r[30];
 h802d1f00(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CEAA4; }
 c->r[0] = 0x0u;
 goto L_802CEAB4;
L_802CEA9C:
 c->r[3] = c->r[30];
 h802d0ff4(c);
L_802CEAA4:
 c->r[0] = 0x1u;
 goto L_802CEAB4;
L_802CEAAC:
 c->f[29].u = c->f[1].u;
 c->r[0] = 0x0u;
L_802CEAB4:
 c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CEC00; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 2, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802CEB40; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_802CEB04; }
 c->f[31].u = c->f[4].u;
 goto L_802CEB28;
L_802CEB04:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_802CEB28:
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); }
L_802CEB40:
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
 c->r[3] = 0x43300000u;
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[3].d = v0; c->ps1[3] = v1; }
 ST32((c->r[1] + (uint32_t)48), c->r[3]);
 { double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1; }
 c->f[2].d=0x1.0000000000000p+52;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 1, 0); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 1, 0, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[3].d), v1 = (double)(float)(c->ps1[1] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[4] + (uint32_t)488); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 3, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[4] + (uint32_t)496); psq_store(c, ea, 1, 1, 0); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); }
 c->r[0] = LD16((c->r[31] + (uint32_t)64));
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[1].u = LD64(ea); }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 if ((!CRB(2))) { goto L_802CEBCC; }
 c->r[0] = LD16((c->r[31] + (uint32_t)50));
 ST32((c->r[1] + (uint32_t)48), c->r[3]);
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 goto L_802CEBE8;
L_802CEBCC:
 c->r[3]=hp(GetKartCtrl());
 c->r[4] = c->r[1] + (uint32_t)8;
 c->f[2].d=0x1.47ae140000000p-7; c->ps1[2]=c->f[2].d;
 h802a272c(c);
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
L_802CEBE8:
 c->r[6] = LD32(c->r[30]);
 c->r[5] = c->r[1] + (uint32_t)36;
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
L_802CEC00:
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[29].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)132));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)128;
 return;
}
static void h802cec2c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-160); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)164), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[29].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[28].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 28, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[27].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 27, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[5]=hp(RCMGetManager());
 c->r[30] = c->r[3];
 c->r[4] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[29]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[29];
 h8017e790(c);
 c->r[31] = c->r[3];
 c->r[3] = c->r[29];
 c->r[0] = LDS16((c->r[31] + (uint32_t)60));
 c->r[5] = 0x1u;
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); }
 c->r[4]=hp(RCMGetManager());
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); }
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[5] = LD32(c->r[30]);
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[5] + (uint32_t)488); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); }
 { double v0 = (double)(float)(c->f[1].d - c->f[2].d), v1 = (double)(float)(c->ps1[1] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[5] + (uint32_t)496); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); }
 c->r[3] = LD32((c->r[4] + (uint32_t)68));
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[29] = c->r[3];
 c->r[3] = c->r[1] + (uint32_t)12;
 c->r[28] = LDS16((c->r[29] + (uint32_t)62));
 h800aa4a0(c);
 c->r[3] = c->r[28] ^ 0x80000000u;
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)52), c->r[3]);
 c->r[3] = LDS16((c->r[29] + (uint32_t)52));
 ST32((c->r[1] + (uint32_t)48), c->r[0]);
 c->f[2].d=0x1.0000080000000p+52;
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 c->f[3].d=0x1.0624de0000000p-11; c->ps1[3]=c->f[3].d;
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 if ((CRB(2))) { goto L_802CEDAC; }
 c->r[3] = LD16((c->r[30] + (uint32_t)60));
 c->cr[0] = CMPU(c->r[3], 0xFFFFu);
 if ((!CRB(0))) { goto L_802CED54; }
 c->r[0] = c->r[3] + (uint32_t)1;
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
L_802CED54:
 c->r[3] = LD16((c->r[30] + (uint32_t)60));
 c->r[0] = LDS16((c->r[29] + (uint32_t)52));
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((CRB(0))) { goto L_802CEE00; }
 c->r[3] = LD16((c->r[30] + (uint32_t)56));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CED7C; }
 c->r[3] = c->r[30];
 h802d16a4(c);
 goto L_802CEDA4;
L_802CED7C:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CED9C; }
 c->r[3] = c->r[30];
 h802d1f00(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CEDA4; }
 c->r[0] = 0x0u;
 goto L_802CEE08;
L_802CED9C:
 c->r[3] = c->r[30];
 h802d0ff4(c);
L_802CEDA4:
 c->r[0] = 0x1u;
 goto L_802CEE08;
L_802CEDAC:
 c->f[0].d=0x1.4000000000000p+2; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_802CEE00; }
 c->r[3] = LD16((c->r[30] + (uint32_t)56));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CEDD0; }
 c->r[3] = c->r[30];
 h802d16a4(c);
 goto L_802CEDF8;
L_802CEDD0:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CEDF0; }
 c->r[3] = c->r[30];
 h802d1f00(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CEDF8; }
 c->r[0] = 0x0u;
 goto L_802CEE08;
L_802CEDF0:
 c->r[3] = c->r[30];
 h802d0ff4(c);
L_802CEDF8:
 c->r[0] = 0x1u;
 goto L_802CEE08;
L_802CEE00:
 c->f[27].u = c->f[1].u;
 c->r[0] = 0x0u;
L_802CEE08:
 c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CF05C; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 2, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[29].d, c->f[29].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[29], c->ps1[29], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802CEE94; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_802CEE58; }
 c->f[31].u = c->f[4].u;
 goto L_802CEE7C;
L_802CEE58:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_802CEE7C:
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); }
L_802CEE94:
 c->r[3] = c->r[1] + (uint32_t)12;
 { uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 0, 0, 0); }
 { double v0 = (double)(float)(c->f[0].d + c->f[1].d), v1 = (double)(float)(c->ps1[0] + c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[4] + (uint32_t)488); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[4] + (uint32_t)496); psq_store(c, ea, 0, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 0, 0, 0); }
 { double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); }
 h800aa4a0(c);
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 3, 0, 0); }
 c->r[3] = 0x803D0000u;
 c->f[0].d=0x1.47ae140000000p-7; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
 { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[27].d = v; c->ps1[27] = v; }
 c->f[2].d=0x1.0000000000000p+5; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802CEF9C; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_802CEF60; }
 c->f[30].u = c->f[4].u;
 goto L_802CEF84;
L_802CEF60:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[30].u = c->f[0].u;
L_802CEF84:
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); }
L_802CEF9C:
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
 c->r[3] = 0x43300000u;
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[3].d = v0; c->ps1[3] = v1; }
 ST32((c->r[1] + (uint32_t)48), c->r[3]);
 { double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1; }
 c->f[2].d=0x1.0000000000000p+52;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 1, 0); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 1, 0, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[3].d), v1 = (double)(float)(c->ps1[1] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[4] + (uint32_t)500); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 3, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[4] + (uint32_t)508); psq_store(c, ea, 1, 1, 0); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); }
 c->r[0] = LD16((c->r[31] + (uint32_t)64));
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[1].u = LD64(ea); }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 if ((!CRB(2))) { goto L_802CF028; }
 c->r[0] = LD16((c->r[31] + (uint32_t)50));
 ST32((c->r[1] + (uint32_t)48), c->r[3]);
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 goto L_802CF044;
L_802CF028:
 c->r[3]=hp(GetKartCtrl());
 c->r[4] = c->r[1] + (uint32_t)8;
 c->f[2].d=0x1.47ae140000000p-7; c->ps1[2]=c->f[2].d;
 h802a272c(c);
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
L_802CF044:
 c->r[6] = LD32(c->r[30]);
 c->r[5] = c->r[1] + (uint32_t)36;
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
L_802CF05C:
 { uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)144); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)128); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); c->f[29].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 28, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); c->f[28].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 27, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[27].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)164));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)160;
 return;
}
static void h802cf098(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-112); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)116), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[29].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[5]=hp(RCMGetManager());
 c->r[30] = c->r[3];
 c->r[4] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->r[31] = c->r[3];
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); }
 c->r[3]=hp(RCMGetManager());
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 0, 0, 0); }
 { double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); }
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[29] = c->r[3];
 c->r[3] = c->r[1] + (uint32_t)12;
 c->r[28] = LDS16((c->r[29] + (uint32_t)62));
 h800aa4a0(c);
 c->r[3] = c->r[28] ^ 0x80000000u;
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)44), c->r[3]);
 c->r[3] = LDS16((c->r[29] + (uint32_t)52));
 ST32((c->r[1] + (uint32_t)40), c->r[0]);
 c->f[2].d=0x1.0000080000000p+52;
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 c->f[3].d=0x1.0624de0000000p-11; c->ps1[3]=c->f[3].d;
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 if ((CRB(2))) { goto L_802CF1F0; }
 c->r[3] = LD16((c->r[30] + (uint32_t)60));
 c->cr[0] = CMPU(c->r[3], 0xFFFFu);
 if ((!CRB(0))) { goto L_802CF198; }
 c->r[0] = c->r[3] + (uint32_t)1;
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
L_802CF198:
 c->r[3] = LD16((c->r[30] + (uint32_t)60));
 c->r[0] = LDS16((c->r[29] + (uint32_t)52));
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((CRB(0))) { goto L_802CF244; }
 c->r[3] = LD16((c->r[30] + (uint32_t)56));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CF1C0; }
 c->r[3] = c->r[30];
 h802d16a4(c);
 goto L_802CF1E8;
L_802CF1C0:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CF1E0; }
 c->r[3] = c->r[30];
 h802d1f00(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CF1E8; }
 c->r[0] = 0x0u;
 goto L_802CF24C;
L_802CF1E0:
 c->r[3] = c->r[30];
 h802d0ff4(c);
L_802CF1E8:
 c->r[0] = 0x1u;
 goto L_802CF24C;
L_802CF1F0:
 c->f[0].d=0x1.4000000000000p+2; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_802CF244; }
 c->r[3] = LD16((c->r[30] + (uint32_t)56));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CF214; }
 c->r[3] = c->r[30];
 h802d16a4(c);
 goto L_802CF23C;
L_802CF214:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CF234; }
 c->r[3] = c->r[30];
 h802d1f00(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CF23C; }
 c->r[0] = 0x0u;
 goto L_802CF24C;
L_802CF234:
 c->r[3] = c->r[30];
 h802d0ff4(c);
L_802CF23C:
 c->r[0] = 0x1u;
 goto L_802CF24C;
L_802CF244:
 c->f[29].u = c->f[1].u;
 c->r[0] = 0x0u;
L_802CF24C:
 c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CF398; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 2, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802CF2D8; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_802CF29C; }
 c->f[31].u = c->f[4].u;
 goto L_802CF2C0;
L_802CF29C:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_802CF2C0:
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); }
L_802CF2D8:
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
 c->r[3] = 0x43300000u;
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[3].d = v0; c->ps1[3] = v1; }
 ST32((c->r[1] + (uint32_t)40), c->r[3]);
 { double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1; }
 c->f[2].d=0x1.0000000000000p+52;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 1, 0); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 1, 0, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[3].d), v1 = (double)(float)(c->ps1[1] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[4] + (uint32_t)500); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 3, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[4] + (uint32_t)508); psq_store(c, ea, 1, 1, 0); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); }
 c->r[0] = LD16((c->r[31] + (uint32_t)64));
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[1].u = LD64(ea); }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 if ((!CRB(2))) { goto L_802CF364; }
 c->r[0] = LD16((c->r[31] + (uint32_t)50));
 ST32((c->r[1] + (uint32_t)40), c->r[3]);
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 goto L_802CF380;
L_802CF364:
 c->r[3]=hp(GetKartCtrl());
 c->r[4] = c->r[1] + (uint32_t)8;
 c->f[2].d=0x1.47ae140000000p-7; c->ps1[2]=c->f[2].d;
 h802a272c(c);
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
L_802CF380:
 c->r[6] = LD32(c->r[30]);
 c->r[5] = c->r[1] + (uint32_t)24;
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
L_802CF398:
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[29].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)116));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)112;
 return;
}
static void h802cf3c4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-144); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)148), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[29].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[5]=hp(RCMGetManager());
 c->r[30] = c->r[3];
 c->r[4] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[29]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[29];
 h8017e790(c);
 c->r[0] = c->r[3];
 c->r[3] = c->r[29];
 c->r[31] = c->r[0];
 c->r[5] = 0x1u;
 c->r[0] = LDS16((c->r[31] + (uint32_t)60));
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); }
 c->r[4]=hp(RCMGetManager());
 { uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[1].d); }
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[5] = LD32(c->r[30]);
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[5] + (uint32_t)488); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); }
 { double v0 = (double)(float)(c->f[1].d - c->f[2].d), v1 = (double)(float)(c->ps1[1] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[5] + (uint32_t)496); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 0, 1, 0); }
 c->r[3] = LD32((c->r[4] + (uint32_t)68));
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[29] = c->r[3];
 c->r[3] = c->r[1] + (uint32_t)24;
 c->r[28] = LDS16((c->r[29] + (uint32_t)62));
 h800aa4a0(c);
 c->r[3] = c->r[28] ^ 0x80000000u;
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)68), c->r[3]);
 c->r[3] = LDS16((c->r[29] + (uint32_t)52));
 ST32((c->r[1] + (uint32_t)64), c->r[0]);
 c->f[2].d=0x1.0000080000000p+52;
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
 c->f[3].d=0x1.0624de0000000p-11; c->ps1[3]=c->f[3].d;
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 if ((CRB(2))) { goto L_802CF538; }
 c->r[3] = LD16((c->r[30] + (uint32_t)60));
 c->cr[0] = CMPU(c->r[3], 0xFFFFu);
 if ((!CRB(0))) { goto L_802CF4E0; }
 c->r[0] = c->r[3] + (uint32_t)1;
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
L_802CF4E0:
 c->r[3] = LD16((c->r[30] + (uint32_t)60));
 c->r[0] = LDS16((c->r[29] + (uint32_t)52));
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((CRB(0))) { goto L_802CF58C; }
 c->r[3] = LD16((c->r[30] + (uint32_t)56));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CF508; }
 c->r[3] = c->r[30];
 h802d16a4(c);
 goto L_802CF530;
L_802CF508:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CF528; }
 c->r[3] = c->r[30];
 h802d1f00(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CF530; }
 c->r[0] = 0x0u;
 goto L_802CF594;
L_802CF528:
 c->r[3] = c->r[30];
 h802d0ff4(c);
L_802CF530:
 c->r[0] = 0x1u;
 goto L_802CF594;
L_802CF538:
 c->f[0].d=0x1.4000000000000p+2; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_802CF58C; }
 c->r[3] = LD16((c->r[30] + (uint32_t)56));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CF55C; }
 c->r[3] = c->r[30];
 h802d16a4(c);
 goto L_802CF584;
L_802CF55C:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CF57C; }
 c->r[3] = c->r[30];
 h802d1f00(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CF584; }
 c->r[0] = 0x0u;
 goto L_802CF594;
L_802CF57C:
 c->r[3] = c->r[30];
 h802d0ff4(c);
L_802CF584:
 c->r[0] = 0x1u;
 goto L_802CF594;
L_802CF58C:
 c->f[29].u = c->f[1].u;
 c->r[0] = 0x0u;
L_802CF594:
 c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CF72C; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 2, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802CF620; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_802CF5E4; }
 c->f[31].u = c->f[4].u;
 goto L_802CF608;
L_802CF5E4:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_802CF608:
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 0, 1, 0); }
L_802CF620:
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
 c->r[3] = c->r[31];
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 1, 0); }
 c->r[4] = c->r[1] + (uint32_t)12;
 { double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 0, 1, 0); }
 c->r[5] = LD32(c->r[30]);
 { uint32_t ea = (c->r[5] + (uint32_t)488); psq_load(c, ea, 0, 0, 0); }
 { double v0 = (double)(float)(c->f[0].d + c->f[1].d), v1 = (double)(float)(c->ps1[0] + c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[5] + (uint32_t)488); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[5] + (uint32_t)496); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[5] + (uint32_t)496); psq_store(c, ea, 0, 1, 0); }
 h8017e7c4(c);
 c->r[4] = LD32(c->r[30]);
 c->r[3] = 0x43300000u;
 c->f[4].d=0x1.4000000000000p+3; c->ps1[4]=c->f[4].d;
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)64), c->r[3]);
 { double v = (double)(float)(fma(c->f[4].d, c->f[1].d, c->f[0].d)); c->f[1].d = v; c->ps1[1] = v; }
 c->f[2].d=0x1.0000000000000p+52;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[4] + (uint32_t)500); STF32(ea, c->f[1].d); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)492); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(fma(c->f[4].d, c->f[3].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[1].d); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)496); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(fma(c->f[4].d, c->f[3].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)508); STF32(ea, c->f[1].d); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); }
 c->r[0] = LD16((c->r[31] + (uint32_t)64));
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[1].u = LD64(ea); }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 if ((!CRB(2))) { goto L_802CF6F8; }
 c->r[0] = LD16((c->r[31] + (uint32_t)50));
 ST32((c->r[1] + (uint32_t)64), c->r[3]);
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 goto L_802CF714;
L_802CF6F8:
 c->r[3]=hp(GetKartCtrl());
 c->r[4] = c->r[1] + (uint32_t)8;
 c->f[2].d=0x1.47ae140000000p-7; c->ps1[2]=c->f[2].d;
 h802a272c(c);
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
L_802CF714:
 c->r[6] = LD32(c->r[30]);
 c->r[5] = c->r[1] + (uint32_t)48;
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
L_802CF72C:
 { uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)128); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); c->f[29].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)148));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)144;
 return;
}
static void h802cf758(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[5]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->r[31] = c->r[3];
 c->r[3]=hp(RCMGetManager());
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[29] = c->r[3];
 c->r[3] = c->r[1] + (uint32_t)24;
 c->r[28] = LDS16((c->r[29] + (uint32_t)62));
 h800aa4a0(c);
 c->r[3] = c->r[28] ^ 0x80000000u;
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)44), c->r[3]);
 c->r[3] = LDS16((c->r[29] + (uint32_t)52));
 ST32((c->r[1] + (uint32_t)40), c->r[0]);
 c->f[2].d=0x1.0000080000000p+52;
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 c->f[3].d=0x1.0624de0000000p-11; c->ps1[3]=c->f[3].d;
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 if ((CRB(2))) { goto L_802CF858; }
 c->r[3] = LD16((c->r[30] + (uint32_t)60));
 c->cr[0] = CMPU(c->r[3], 0xFFFFu);
 if ((!CRB(0))) { goto L_802CF800; }
 c->r[0] = c->r[3] + (uint32_t)1;
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
L_802CF800:
 c->r[3] = LD16((c->r[30] + (uint32_t)60));
 c->r[0] = LDS16((c->r[29] + (uint32_t)52));
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((CRB(0))) { goto L_802CF8AC; }
 c->r[3] = LD16((c->r[30] + (uint32_t)56));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CF828; }
 c->r[3] = c->r[30];
 h802d16a4(c);
 goto L_802CF850;
L_802CF828:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CF848; }
 c->r[3] = c->r[30];
 h802d1f00(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CF850; }
 c->r[0] = 0x0u;
 goto L_802CF8B0;
L_802CF848:
 c->r[3] = c->r[30];
 h802d0ff4(c);
L_802CF850:
 c->r[0] = 0x1u;
 goto L_802CF8B0;
L_802CF858:
 c->f[0].d=0x1.4000000000000p+2; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_802CF8AC; }
 c->r[3] = LD16((c->r[30] + (uint32_t)56));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CF87C; }
 c->r[3] = c->r[30];
 h802d16a4(c);
 goto L_802CF8A4;
L_802CF87C:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CF89C; }
 c->r[3] = c->r[30];
 h802d1f00(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CF8A4; }
 c->r[0] = 0x0u;
 goto L_802CF8B0;
L_802CF89C:
 c->r[3] = c->r[30];
 h802d0ff4(c);
L_802CF8A4:
 c->r[0] = 0x1u;
 goto L_802CF8B0;
L_802CF8AC:
 c->r[0] = 0x0u;
L_802CF8B0:
 c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CF968; }
 c->r[4] = LD32(c->r[30]);
 c->r[3] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)40), c->r[3]);
 { uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->f[2].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->r[0] = LD16((c->r[31] + (uint32_t)64));
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[1].u = LD64(ea); }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 if ((!CRB(2))) { goto L_802CF90C; }
 c->r[0] = LD16((c->r[31] + (uint32_t)50));
 ST32((c->r[1] + (uint32_t)40), c->r[3]);
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)44), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 goto L_802CF928;
L_802CF90C:
 c->r[3]=hp(GetKartCtrl());
 c->r[4] = c->r[1] + (uint32_t)8;
 c->f[2].d=0x1.47ae140000000p-7; c->ps1[2]=c->f[2].d;
 h802a272c(c);
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
L_802CF928:
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->r[5] = c->r[1] + (uint32_t)12;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); }
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[4] = 0x80340000u;
 c->r[3] = LD32(c->r[30]);
 c->r[4]=0;
 c->r[5] = 0x20u;
 h8029e080(c);
L_802CF968:
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)68));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)64;
 return;
}
static void h802cf97c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-176); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)180), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[29].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[28].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 28, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[27].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 27, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->r[30] = c->r[3];
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); }
 c->r[3]=hp(RCMGetManager());
 { uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[1].d); }
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[29]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[29];
 h8017e790(c);
 c->r[31] = c->r[3];
 c->r[3] = c->r[29];
 c->r[0] = LDS16((c->r[31] + (uint32_t)60));
 c->r[5] = 0x1u;
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)48); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); }
 { double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); }
 c->r[28] = LDS16((c->r[31] + (uint32_t)62));
 c->cr[0] = CMPS((int32_t)c->r[28], 0);
 if ((!CRB(2))) { goto L_802CFA48; }
 c->r[28] = 0x1u;
L_802CFA48:
 c->cr[0] = CMPS((int32_t)c->r[28], 100);
 if ((!CRB(1))) { goto L_802CFA54; }
 c->r[28] = 0x64u;
L_802CFA54:
 c->r[3] = c->r[1] + (uint32_t)12;
 h800aa4a0(c);
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 6, 0, 0); }
 c->r[4] = c->r[28] ^ 0x80000000u;
 c->r[0] = 0x43300000u;
 c->r[3] = 0x803D0000u;
 ST32((c->r[1] + (uint32_t)76), c->r[4]);
 { double v0 = (double)(float)(c->f[6].d * c->f[6].d), v1 = (double)(float)(c->ps1[6] * c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
 ST32((c->r[1] + (uint32_t)72), c->r[0]);
 { double v0 = (double)(float)(fma(c->f[27].d, c->f[27].d, c->f[6].d)), v1 = (double)(float)(fma(c->ps1[27], c->ps1[27], c->ps1[6])); c->f[5].d = v0; c->ps1[5] = v1; }
 c->f[4].d=0x1.0000080000000p+52;
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[3].u = LD64(ea); }
 c->f[2].d=0x1.0000000000000p+5; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[3].d - c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 c->f[4].d=0x1.0624de0000000p-11; c->ps1[4]=c->f[4].d;
 { double v0 = (double)(float)(c->f[5].d + c->ps1[6]), v1 = (double)(float)(c->ps1[6]); c->f[5].d = v0; c->ps1[5] = v1; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
 { double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[28].d = v; c->ps1[28] = v; }
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802CFB08; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_802CFACC; }
 c->f[31].u = c->f[5].u;
 goto L_802CFAF0;
L_802CFACC:
 { double v = 1.0 / sqrt(c->f[5].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_802CFAF0:
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); }
L_802CFB08:
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1; }
 c->r[3]=hp(RCMGetManager());
 { double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); }
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[29] = c->r[3];
 c->r[3] = c->r[1] + (uint32_t)12;
 c->r[28] = LDS16((c->r[29] + (uint32_t)62));
 h800aa4a0(c);
 c->r[3] = c->r[28] ^ 0x80000000u;
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)76), c->r[3]);
 c->r[3] = LDS16((c->r[29] + (uint32_t)52));
 ST32((c->r[1] + (uint32_t)72), c->r[0]);
 c->f[2].d=0x1.0000080000000p+52;
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
 c->f[3].d=0x1.0624de0000000p-11; c->ps1[3]=c->f[3].d;
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 if ((CRB(2))) { goto L_802CFBE4; }
 c->r[3] = LD16((c->r[30] + (uint32_t)60));
 c->cr[0] = CMPU(c->r[3], 0xFFFFu);
 if ((!CRB(0))) { goto L_802CFB8C; }
 c->r[0] = c->r[3] + (uint32_t)1;
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
L_802CFB8C:
 c->r[3] = LD16((c->r[30] + (uint32_t)60));
 c->r[0] = LDS16((c->r[29] + (uint32_t)52));
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((CRB(0))) { goto L_802CFC38; }
 c->r[3] = LD16((c->r[30] + (uint32_t)56));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CFBB4; }
 c->r[3] = c->r[30];
 h802d16a4(c);
 goto L_802CFBDC;
L_802CFBB4:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CFBD4; }
 c->r[3] = c->r[30];
 h802d1f00(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CFBDC; }
 c->r[0] = 0x0u;
 goto L_802CFC3C;
L_802CFBD4:
 c->r[3] = c->r[30];
 h802d0ff4(c);
L_802CFBDC:
 c->r[0] = 0x1u;
 goto L_802CFC3C;
L_802CFBE4:
 c->f[0].d=0x1.4000000000000p+2; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_802CFC38; }
 c->r[3] = LD16((c->r[30] + (uint32_t)56));
 c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CFC08; }
 c->r[3] = c->r[30];
 h802d16a4(c);
 goto L_802CFC30;
L_802CFC08:
 c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802CFC28; }
 c->r[3] = c->r[30];
 h802d1f00(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CFC30; }
 c->r[0] = 0x0u;
 goto L_802CFC3C;
L_802CFC28:
 c->r[3] = c->r[30];
 h802d0ff4(c);
L_802CFC30:
 c->r[0] = 0x1u;
 goto L_802CFC3C;
L_802CFC38:
 c->r[0] = 0x0u;
L_802CFC3C:
 c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802CFE1C; }
 c->r[4] = LD32(c->r[30]);
 c->r[3] = c->r[1] + (uint32_t)36;
 { uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 1, 0, 0); }
 c->f[2].d=0x1.e000000000000p+4; c->ps1[2]=c->f[2].d;
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[4] + (uint32_t)488); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[4] + (uint32_t)496); psq_store(c, ea, 0, 1, 0); }
 c->r[5] = LD32((c->r[30] + (uint32_t)4));
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[5] + (uint32_t)348); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)364); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); }
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); }
 h800aa4a0(c);
 { uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 3, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
 c->f[28].u = c->f[1].u;
 { double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1; }
 c->f[2].d=0x1.0000000000000p+5; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[29].d, c->f[29].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[29], c->ps1[29], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802CFD40; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_802CFD04; }
 c->f[30].u = c->f[4].u;
 goto L_802CFD28;
L_802CFD04:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[30].u = c->f[0].u;
L_802CFD28:
 { uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)36); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 0, 1, 0); }
L_802CFD40:
 c->f[0].d=0x1.3333340000000p-1; c->ps1[0]=c->f[0].d;
 c->r[3] = 0x43300000u;
 { uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 3, 0, 0); }
 { double v = (double)(float)(c->f[28].d * c->f[0].d); c->f[28].d = v; c->ps1[28] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 1, 0); }
 ST32((c->r[1] + (uint32_t)72), c->r[3]);
 c->f[2].d=0x1.0000000000000p+52;
 { double v0 = (double)(float)(c->f[3].d * c->f[28].d), v1 = (double)(float)(c->ps1[3] * c->f[28].d); c->f[3].d = v0; c->ps1[3] = v1; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)36); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 1, 1, 0); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 1, 0, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[3].d), v1 = (double)(float)(c->ps1[1] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[4] + (uint32_t)500); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 3, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[4] + (uint32_t)508); psq_store(c, ea, 1, 1, 0); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); }
 c->r[0] = LD16((c->r[31] + (uint32_t)64));
 ST32((c->r[1] + (uint32_t)76), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[1].u = LD64(ea); }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 if ((!CRB(2))) { goto L_802CFDD4; }
 c->r[0] = LD16((c->r[31] + (uint32_t)50));
 ST32((c->r[1] + (uint32_t)72), c->r[3]);
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)76), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 goto L_802CFDF0;
L_802CFDD4:
 c->r[3]=hp(GetKartCtrl());
 c->r[4] = c->r[1] + (uint32_t)8;
 c->f[2].d=0x1.47ae140000000p-7; c->ps1[2]=c->f[2].d;
 h802a272c(c);
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
L_802CFDF0:
 c->r[6] = LD32(c->r[30]);
 c->r[5] = c->r[1] + (uint32_t)60;
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[4] = 0x80340000u;
 c->r[3] = LD32(c->r[30]);
 c->r[4]=0;
 c->r[5] = 0x2Au;
 h8029e080(c);
L_802CFE1C:
 { uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)160); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)144); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)128); c->f[29].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 28, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); c->f[28].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 27, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); c->f[27].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)180));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)176;
 return;
}
static void h802d0aa4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[6] = 0x80340000u;
 ST32((c->r[1] + (uint32_t)100), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[31]=0;
 c->r[5]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[0] = LD16((c->r[3] + (uint32_t)48));
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((CRB(2))) { goto L_802D0B00; }
 if ((!CRB(0))) { goto L_802D0AF0; }
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_802D0D80; }
 goto L_802D0E90;
L_802D0AF0:
 c->cr[0] = CMPS((int32_t)c->r[0], 6);
 if ((CRB(2))) { goto L_802D0CC8; }
 if ((!CRB(0))) { goto L_802D0E90; }
 goto L_802D0BE4;
L_802D0B00:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[28]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[28];
 h8017e790(c);
 c->r[29] = c->r[3];
 c->r[3] = c->r[28];
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e848(c);
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[3] = c->r[28];
 c->r[5] = 0x0u;
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 c->r[6] = LD32(c->r[30]);
 c->r[4] = 0x43300000u;
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[0] = 0x0u;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 c->r[5] = c->r[1] + (uint32_t)56;
 { uint32_t ea = (c->r[6] + (uint32_t)488); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 ST32((c->r[1] + (uint32_t)72), c->r[4]);
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[6] + (uint32_t)492); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[6] + (uint32_t)496); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[2].d); }
 c->r[4] = LD16((c->r[29] + (uint32_t)50));
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)76), c->r[4]);
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[29] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); }
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)484;
 c->r[5] = 0x13u;
 h8029e080(c);
 goto L_802D0E90;
L_802D0BE4:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[28]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[28];
 h8017e790(c);
 c->r[0] = 0x0u;
 c->r[29] = c->r[3];
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
 c->r[3] = c->r[28];
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e848(c);
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[3] = c->r[28];
 c->r[5] = 0x0u;
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 c->r[4] = LD32(c->r[30]);
 c->r[0] = 0x43300000u;
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[5] = c->r[1] + (uint32_t)44;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 ST32((c->r[1] + (uint32_t)72), c->r[0]);
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[4] + (uint32_t)492); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)496); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[2].d); }
 c->r[0] = LD16((c->r[29] + (uint32_t)50));
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)76), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[29] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); }
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)504;
 c->r[5] = 0x14u;
 h8029e080(c);
 goto L_802D0E90;
L_802D0CC8:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[4] = 0x0u;
 c->r[0] = 0x43300000u;
 ST16((c->r[30] + (uint32_t)60), c->r[4]);
 c->r[5] = c->r[1] + (uint32_t)32;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 ST32((c->r[1] + (uint32_t)72), c->r[0]);
 { uint32_t ea = (c->r[4] + (uint32_t)492); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)496); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[2].d); }
 c->r[0] = LD16((c->r[3] + (uint32_t)50));
 c->r[4] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)76), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)328); STF32(ea, c->f[0].d); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)500); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)508); STF32(ea, c->f[0].d); }
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)524;
 c->r[5] = 0x15u;
 h8029e080(c);
 goto L_802D0E90;
L_802D0D80:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[28]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[28];
 h8017e790(c);
 c->r[0] = 0x0u;
 c->r[29] = c->r[3];
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
 c->r[3] = c->r[28];
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e848(c);
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[3] = c->r[28];
 c->r[5] = 0x0u;
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 c->r[5] = LD32(c->r[30]);
 c->r[0] = 0x43300000u;
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[4] = c->r[1] + (uint32_t)20;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[5] + (uint32_t)488); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 ST32((c->r[1] + (uint32_t)72), c->r[0]);
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[5] + (uint32_t)492); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 c->r[3] = c->r[29];
 { uint32_t ea = (c->r[5] + (uint32_t)496); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); }
 c->r[0] = LD16((c->r[29] + (uint32_t)50));
 c->r[5] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)76), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)328); STF32(ea, c->f[0].d); }
 h8017e7c4(c);
 c->r[3] = LD32(c->r[30]);
 c->r[5] = c->r[1] + (uint32_t)8;
 c->f[2].d=0x1.4000000000000p+3; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); }
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)548;
 c->r[5] = 0x16u;
 h8029e080(c);
L_802D0E90:
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)100));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)96;
 return;
}
static void h802d0ff4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[5]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[0] = LDS16((c->r[3] + (uint32_t)66));
 ST32((c->r[31] + (uint32_t)68), c->r[0]);
 c->r[0] = LD32((c->r[31] + (uint32_t)68));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(0))) { goto L_802D103C; }
 c->r[3] = c->r[31];
 h802d0aa4(c);
 goto L_802D1064;
L_802D103C:
 c->r[0] = LD16((c->r[31] + (uint32_t)56));
 c->r[0] = c->r[0] & 0xCu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802D1050; }
 c->r[3]=hp(GETJ2DManager());
 h801246c0(c);
L_802D1050:
 c->r[3] = LD16((c->r[31] + (uint32_t)56));
 c->r[0] = 0x0u;
 c->r[3] = c->r[3] | 0x4u;
 ST16((c->r[31] + (uint32_t)56), c->r[3]);
 ST8((c->r[31] + (uint32_t)58), c->r[0]);
L_802D1064:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h802d11c8(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[6] = 0x80340000u;
 ST32((c->r[1] + (uint32_t)100), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[31]=0;
 c->r[5]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[0] = LD16((c->r[3] + (uint32_t)48));
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((CRB(2))) { goto L_802D1224; }
 if ((!CRB(0))) { goto L_802D1214; }
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_802D14A4; }
 goto L_802D15B4;
L_802D1214:
 c->cr[0] = CMPS((int32_t)c->r[0], 6);
 if ((CRB(2))) { goto L_802D13EC; }
 if ((!CRB(0))) { goto L_802D15B4; }
 goto L_802D1308;
L_802D1224:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[28]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[28];
 h8017e790(c);
 c->r[29] = c->r[3];
 c->r[3] = c->r[28];
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e848(c);
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[3] = c->r[28];
 c->r[5] = 0x0u;
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 c->r[6] = LD32(c->r[30]);
 c->r[4] = 0x43300000u;
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[0] = 0x0u;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 c->r[5] = c->r[1] + (uint32_t)56;
 { uint32_t ea = (c->r[6] + (uint32_t)488); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 ST32((c->r[1] + (uint32_t)72), c->r[4]);
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[6] + (uint32_t)492); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[6] + (uint32_t)496); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[2].d); }
 c->r[4] = LD16((c->r[29] + (uint32_t)50));
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)76), c->r[4]);
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[29] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); }
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)484;
 c->r[5] = 0xBu;
 h8029e080(c);
 goto L_802D15B4;
L_802D1308:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[28]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[28];
 h8017e790(c);
 c->r[0] = 0x0u;
 c->r[29] = c->r[3];
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
 c->r[3] = c->r[28];
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e848(c);
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[3] = c->r[28];
 c->r[5] = 0x0u;
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 c->r[4] = LD32(c->r[30]);
 c->r[0] = 0x43300000u;
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[5] = c->r[1] + (uint32_t)44;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 ST32((c->r[1] + (uint32_t)72), c->r[0]);
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[4] + (uint32_t)492); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)496); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[2].d); }
 c->r[0] = LD16((c->r[29] + (uint32_t)50));
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)76), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[29] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); }
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)504;
 c->r[5] = 0xCu;
 h8029e080(c);
 goto L_802D15B4;
L_802D13EC:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[4] = 0x0u;
 c->r[0] = 0x43300000u;
 ST16((c->r[30] + (uint32_t)60), c->r[4]);
 c->r[5] = c->r[1] + (uint32_t)32;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 ST32((c->r[1] + (uint32_t)72), c->r[0]);
 { uint32_t ea = (c->r[4] + (uint32_t)492); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)496); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[2].d); }
 c->r[0] = LD16((c->r[3] + (uint32_t)50));
 c->r[4] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)76), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)328); STF32(ea, c->f[0].d); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)500); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)508); STF32(ea, c->f[0].d); }
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)524;
 c->r[5] = 0xDu;
 h8029e080(c);
 goto L_802D15B4;
L_802D14A4:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[28]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[28];
 h8017e790(c);
 c->r[0] = 0x0u;
 c->r[29] = c->r[3];
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
 c->r[3] = c->r[28];
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e848(c);
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[3] = c->r[28];
 c->r[5] = 0x0u;
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 c->r[5] = LD32(c->r[30]);
 c->r[0] = 0x43300000u;
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[4] = c->r[1] + (uint32_t)20;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[5] + (uint32_t)488); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 ST32((c->r[1] + (uint32_t)72), c->r[0]);
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[5] + (uint32_t)492); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 c->r[3] = c->r[29];
 { uint32_t ea = (c->r[5] + (uint32_t)496); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); }
 c->r[0] = LD16((c->r[29] + (uint32_t)50));
 c->r[5] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)76), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)328); STF32(ea, c->f[0].d); }
 h8017e7c4(c);
 c->r[3] = LD32(c->r[30]);
 c->r[5] = c->r[1] + (uint32_t)8;
 c->f[2].d=0x1.4000000000000p+3; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); }
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)548;
 c->r[5] = 0xEu;
 h8029e080(c);
L_802D15B4:
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)100));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)96;
 return;
}
static void h802d15c8(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[6] = 0x80340000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[31]=0;
 c->r[5]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[0] = LD16((c->r[3] + (uint32_t)48));
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((CRB(2))) { goto L_802D1624; }
 if ((!CRB(0))) { goto L_802D1614; }
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_802D1678; }
 goto L_802D1690;
L_802D1614:
 c->cr[0] = CMPS((int32_t)c->r[0], 6);
 if ((CRB(2))) { goto L_802D165C; }
 if ((!CRB(0))) { goto L_802D1690; }
 goto L_802D1640;
L_802D1624:
 c->r[3] = c->r[30];
 h802ce8e8(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)572;
 c->r[5] = 0xFu;
 h8029e080(c);
 goto L_802D1690;
L_802D1640:
 c->r[3] = c->r[30];
 h802cec2c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)592;
 c->r[5] = 0x10u;
 h8029e080(c);
 goto L_802D1690;
L_802D165C:
 c->r[3] = c->r[30];
 h802cf098(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)608;
 c->r[5] = 0x11u;
 h8029e080(c);
 goto L_802D1690;
L_802D1678:
 c->r[3] = c->r[30];
 h802cf3c4(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)628;
 c->r[5] = 0x12u;
 h8029e080(c);
L_802D1690:
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h802d16a4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[5]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[31]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[31];
 h8017e790(c);
 c->r[0] = LDS16((c->r[3] + (uint32_t)66));
 ST32((c->r[30] + (uint32_t)68), c->r[0]);
 c->r[0] = LD32((c->r[30] + (uint32_t)68));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_802D16F0; }
 c->r[3] = c->r[31];
 h8017e6f8(c);
 ST32((c->r[30] + (uint32_t)68), c->r[3]);
L_802D16F0:
 c->r[3] = c->r[30];
 h802d11c8(c);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h802d170c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[4]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[4] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e6f8(c);
 ST32((c->r[31] + (uint32_t)68), c->r[3]);
 c->r[0] = LD32((c->r[31] + (uint32_t)68));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(0))) { goto L_802D1754; }
 c->r[3] = c->r[31];
 h802d11c8(c);
 c->r[0] = LD16((c->r[31] + (uint32_t)56));
 c->r[0] = c->r[0] | 0x100u;
 ST16((c->r[31] + (uint32_t)56), c->r[0]);
L_802D1754:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h802d1768(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-128); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[6] = 0x80340000u;
 ST32((c->r[1] + (uint32_t)132), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)112); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[31]=0;
 c->r[5]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[0] = LD16((c->r[3] + (uint32_t)48));
 c->cr[0] = CMPS((int32_t)c->r[0], 5);
 if ((CRB(2))) { goto L_802D19CC; }
 if ((!CRB(0))) { goto L_802D17CC; }
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_802D1B68; }
 if ((!CRB(0))) { goto L_802D17C0; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_802D17E4; }
 goto L_802D1D60;
L_802D17C0:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_802D18E8; }
 goto L_802D1D60;
L_802D17CC:
 c->cr[0] = CMPS((int32_t)c->r[0], 257);
 if ((CRB(2))) { goto L_802D1C7C; }
 if ((!CRB(0))) { goto L_802D1D60; }
 c->cr[0] = CMPS((int32_t)c->r[0], 7);
 if ((!CRB(0))) { goto L_802D1D60; }
 goto L_802D1AB0;
L_802D17E4:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[0] = 0x0u;
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
 c->r[29] = c->r[3];
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 c->r[4] = c->r[1] + (uint32_t)92;
 { uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->r[5] = LD32(c->r[30]);
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)488); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[5] + (uint32_t)492); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[5] + (uint32_t)496); STF32(ea, c->f[2].d); }
 c->r[5] = LD32(c->r[30]);
 { uint32_t ea = (c->r[5] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)500); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[5] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)504); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[5] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)508); STF32(ea, c->f[0].d); }
 h8017e7c4(c);
 c->r[3] = LD32(c->r[30]);
 c->r[0] = 0x43300000u;
 c->f[3].d=0x1.9000000000000p+6; c->ps1[3]=c->f[3].d;
 c->r[5] = c->r[1] + (uint32_t)80;
 { uint32_t ea = (c->r[1] + (uint32_t)92); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)500); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)104), c->r[0]);
 { double v = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[1] + (uint32_t)96); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)504); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[1] + (uint32_t)100); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)508); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); }
 c->r[0] = LD16((c->r[29] + (uint32_t)50));
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)108), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)104); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)16;
 c->r[5] = 0x1Fu;
 h8029e080(c);
 goto L_802D1D60;
L_802D18E8:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[28]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[28];
 h8017e790(c);
 c->r[29] = c->r[3];
 c->r[3] = c->r[28];
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e848(c);
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[3] = c->r[28];
 c->r[5] = 0x0u;
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 c->r[6] = LD32(c->r[30]);
 c->r[4] = 0x43300000u;
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[0] = 0x0u;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 c->r[5] = c->r[1] + (uint32_t)68;
 { uint32_t ea = (c->r[6] + (uint32_t)488); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 ST32((c->r[1] + (uint32_t)104), c->r[4]);
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[6] + (uint32_t)492); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[6] + (uint32_t)496); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[2].d); }
 c->r[4] = LD16((c->r[29] + (uint32_t)50));
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)108), c->r[4]);
 { uint32_t ea = (c->r[1] + (uint32_t)104); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[29] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); }
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)484;
 c->r[5] = 0xBu;
 h8029e080(c);
 goto L_802D1D60;
L_802D19CC:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[28]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[28];
 h8017e790(c);
 c->r[0] = 0x0u;
 c->r[29] = c->r[3];
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
 c->r[3] = c->r[28];
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e848(c);
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[3] = c->r[28];
 c->r[5] = 0x0u;
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 c->r[4] = LD32(c->r[30]);
 c->r[0] = 0x43300000u;
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[5] = c->r[1] + (uint32_t)56;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 ST32((c->r[1] + (uint32_t)104), c->r[0]);
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[4] + (uint32_t)492); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)496); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[2].d); }
 c->r[0] = LD16((c->r[29] + (uint32_t)50));
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)108), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)104); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[29] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); }
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)504;
 c->r[5] = 0xCu;
 h8029e080(c);
 goto L_802D1D60;
L_802D1AB0:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[4] = 0x0u;
 c->r[0] = 0x43300000u;
 ST16((c->r[30] + (uint32_t)60), c->r[4]);
 c->r[5] = c->r[1] + (uint32_t)44;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 ST32((c->r[1] + (uint32_t)104), c->r[0]);
 { uint32_t ea = (c->r[4] + (uint32_t)492); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)496); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[2].d); }
 c->r[0] = LD16((c->r[3] + (uint32_t)50));
 c->r[4] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)108), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)104); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)328); STF32(ea, c->f[0].d); }
 c->r[4] = LD32(c->r[30]);
 { uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)500); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)508); STF32(ea, c->f[0].d); }
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)524;
 c->r[5] = 0xDu;
 h8029e080(c);
 goto L_802D1D60;
L_802D1B68:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[28]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[28];
 h8017e790(c);
 c->r[0] = 0x0u;
 c->r[29] = c->r[3];
 ST16((c->r[30] + (uint32_t)60), c->r[0]);
 c->r[3] = c->r[28];
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e848(c);
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[3] = c->r[28];
 c->r[5] = 0x0u;
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 c->r[5] = LD32(c->r[30]);
 c->r[0] = 0x43300000u;
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[4] = c->r[1] + (uint32_t)32;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[5] + (uint32_t)488); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 ST32((c->r[1] + (uint32_t)104), c->r[0]);
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[5] + (uint32_t)492); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 c->r[3] = c->r[29];
 { uint32_t ea = (c->r[5] + (uint32_t)496); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[2].d); }
 c->r[0] = LD16((c->r[29] + (uint32_t)50));
 c->r[5] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)108), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)104); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)328); STF32(ea, c->f[0].d); }
 h8017e7c4(c);
 c->r[3] = LD32(c->r[30]);
 c->r[5] = c->r[1] + (uint32_t)20;
 c->f[2].d=0x1.4000000000000p+3; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); }
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); }
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)548;
 c->r[5] = 0xEu;
 h8029e080(c);
 goto L_802D1D60;
L_802D1C7C:
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[28]=hp(RCMGetManager()->getCourse()->getCrsData());
 c->r[3] = c->r[28];
 h8017e790(c);
 c->r[29] = c->r[3];
 c->r[3] = c->r[28];
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e848(c);
 c->r[0] = LDS16((c->r[29] + (uint32_t)60));
 c->r[3] = c->r[28];
 c->r[5] = 0x0u;
 c->r[4] = c->r[0] & 0xFFFFu;
 h8017e874(c);
 c->r[4] = LD32(c->r[30]);
 c->r[0] = 0x43300000u;
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[5] = c->r[1] + (uint32_t)8;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[3].d=0x1.e000000000000p+4; c->ps1[3]=c->f[3].d;
 { uint32_t ea = (c->r[4] + (uint32_t)492); STF32(ea, c->f[1].d); }
 c->f[1].d=0x1.0000000000000p+52;
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 ST32((c->r[1] + (uint32_t)104), c->r[0]);
 { uint32_t ea = (c->r[4] + (uint32_t)496); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); }
 c->r[4] = LD32((c->r[30] + (uint32_t)4));
 c->r[3] = LD32(c->r[30]);
 { uint32_t ea = (c->r[4] + (uint32_t)348); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)364); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[4].d); }
 c->r[0] = LD16((c->r[29] + (uint32_t)50));
 c->r[3] = LD32(c->r[30]);
 ST32((c->r[1] + (uint32_t)108), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)104); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); }
 c->r[6] = LD32(c->r[30]);
 c->r[3] = c->r[6] + (uint32_t)128;
 c->r[4] = c->r[6] + (uint32_t)488;
 c->r[6] = c->r[6] + (uint32_t)500;
 h800a9d6c(c);
 c->r[3] = LD32(c->r[30]);
 c->r[4] = c->r[31] + (uint32_t)168;
 c->r[5] = 0x29u;
 h8029e080(c);
L_802D1D60:
 { uint32_t ea = (c->r[1] + (uint32_t)112); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)132));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)128;
 return;
}
static void h802d1d74(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[6] = 0x80340000u;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)20); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); }
 c->r[29] = c->r[3];
 c->r[31]=0;
 c->r[5]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[0] = LD16((c->r[29] + (uint32_t)56));
 c->r[30] = c->r[3];
 c->r[0] = c->r[0] & 0x400u; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802D1DF0; }
 c->r[3]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[3] + (uint32_t)24));
 h8019f7e4(c);
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 if ((CRB(0))) { goto L_802D1DF0; }
 c->r[3]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[3] + (uint32_t)24));
 h8019f7e4(c);
 ST32((c->r[29] + (uint32_t)68), c->r[3]);
 c->r[3] = c->r[29];
 c->r[0] = LD16((c->r[29] + (uint32_t)56));
 c->r[0] = c->r[0] | 0x400u;
 ST16((c->r[29] + (uint32_t)56), c->r[0]);
 h802d1768(c);
 goto L_802D1EEC;
L_802D1DF0:
 c->r[3]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[3] + (uint32_t)24));
 h8019f7e4(c);
 c->cr[0] = CMPS((int32_t)c->r[3], 0);
 if ((CRB(0))) { goto L_802D1E1C; }
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[29] + (uint32_t)68));
 c->r[3] = LD32((c->r[3] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[30] = c->r[3];
L_802D1E1C:
 c->r[0] = LD16((c->r[30] + (uint32_t)48));
 c->cr[0] = CMPS((int32_t)c->r[0], 5);
 if ((CRB(2))) { goto L_802D1E90; }
 if ((!CRB(0))) { goto L_802D1E50; }
 c->cr[0] = CMPS((int32_t)c->r[0], 1);
 if ((CRB(2))) { goto L_802D1EC8; }
 if ((!CRB(0))) { goto L_802D1E44; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_802D1E68; }
 goto L_802D1EEC;
L_802D1E44:
 c->cr[0] = CMPS((int32_t)c->r[0], 4);
 if ((!CRB(0))) { goto L_802D1E74; }
 goto L_802D1EEC;
L_802D1E50:
 c->cr[0] = CMPS((int32_t)c->r[0], 257);
 if ((CRB(2))) { goto L_802D1EE4; }
 if ((!CRB(0))) { goto L_802D1EEC; }
 c->cr[0] = CMPS((int32_t)c->r[0], 7);
 if ((!CRB(0))) { goto L_802D1EEC; }
 goto L_802D1EAC;
L_802D1E68:
 c->r[3] = c->r[29];
 h802cf758(c);
 goto L_802D1EEC;
L_802D1E74:
 c->r[3] = c->r[29];
 h802ce8e8(c);
 c->r[3] = LD32(c->r[29]);
 c->r[4] = c->r[31] + (uint32_t)572;
 c->r[5] = 0xFu;
 h8029e080(c);
 goto L_802D1EEC;
L_802D1E90:
 c->r[3] = c->r[29];
 h802cec2c(c);
 c->r[3] = LD32(c->r[29]);
 c->r[4] = c->r[31] + (uint32_t)592;
 c->r[5] = 0x10u;
 h8029e080(c);
 goto L_802D1EEC;
L_802D1EAC:
 c->r[3] = c->r[29];
 h802cf098(c);
 c->r[3] = LD32(c->r[29]);
 c->r[4] = c->r[31] + (uint32_t)608;
 c->r[5] = 0x11u;
 h8029e080(c);
 goto L_802D1EEC;
L_802D1EC8:
 c->r[3] = c->r[29];
 h802cf3c4(c);
 c->r[3] = LD32(c->r[29]);
 c->r[4] = c->r[31] + (uint32_t)628;
 c->r[5] = 0x12u;
 h8029e080(c);
 goto L_802D1EEC;
L_802D1EE4:
 c->r[3] = c->r[29];
 h802cf97c(c);
L_802D1EEC:
 { uint32_t ea = (c->r[1] + (uint32_t)20); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h802d1f00(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[5]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e790(c);
 c->r[0] = LDS16((c->r[3] + (uint32_t)66));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_802D1F3C; }
 c->r[3] = 0x0u;
 goto L_802D1F4C;
L_802D1F3C:
 ST32((c->r[31] + (uint32_t)68), c->r[0]);
 c->r[3] = c->r[31];
 h802d1768(c);
 c->r[3] = 0x1u;
L_802D1F4C:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h802d1f60(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[4]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[4] + (uint32_t)68));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e68c(c);
 ST32((c->r[31] + (uint32_t)68), c->r[3]);
 c->r[0] = LD16((c->r[31] + (uint32_t)56));
 c->r[0] = c->r[0] | 0x200u;
 ST16((c->r[31] + (uint32_t)56), c->r[0]);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}

#define HR(n) c->r[n]
#define HF(n) c->f[n].d
#define HPT(n,t) ((t*)HR(n))
#define HME(t) HPT(3,t)
#define HW(addr,body) static inline void h##addr(HCtx*c){body;}
HW(80019c4c,(void)c) // retail development-camera print at fixed screen coordinates; no camera state return
HW(800a9d6c,C_MTXLookAt((MtxPtr)HR(3),HPT(4,Vec),HPT(5,Vec),HPT(6,Vec)))
HW(800aa4a0,HF(1)=PSVECMag(HPT(3,Vec)))
HW(801246c0,if(HR(3))HME(J2DManager)->startPreRace())
HW(8017e68c,HR(3)=HME(CrsData)->getStartCameraID())
HW(8017e6f8,HR(3)=HME(CrsData)->getStartLoserCameraID())
HW(8017e790,HR(3)=hp(HME(CrsData)->getCameraData((int32_t)HR(4))))
HW(8017e7c4,HME(CrsData::Camera)->getFrontDirection(HPT(4,HV)))
HW(8017e848,HR(3)=hp(HME(CrsData)->getPathData(HR(4))))
HW(8017e874,HR(3)=hp(HME(CrsData)->getPointData(HR(4),HR(5))))
HW(8019f7e4,HR(3)=HR(3)?HME(RaceDirector)->requestDemoCameraID():uint32_t(-1))
HW(8029e080,(void)c) // PAL's debug-only camera-state label
HW(802a2384,HME(KartMath)->PolarToCross(HPT(4,Vec),HPT(5,Vec),HF(1),HF(2),HF(3)))
HW(802a272c,HME(KartMath)->ChaseFnumber(HPT(4,float),HF(1),HF(2)))
using FN=void(*)(HCtx*);static void run(FN F,KartDemoCam*demo){
 HCtx c{};alignas(8) unsigned char stack[1536];c.r[1]=hp(stack+sizeof(stack)-32);c.r[3]=hp(demo);F(&c);}
static bool binding(KartDemoCam *o,bool validated=true){auto r=RCMGetManager();if(!o||!o->mCam||!r||!r->getCourse()||!r->getCourse()->getCrsData())return false;
 return !validated||(o->mStartId>=0&&o->mStartId<r->getCourse()->getCrsData()->getCameraNumber());}
}
}

void KartDemoCam::ObjectView(){if(mCam&&GetKartCtrl())camz::run(camz::h802cd298,this);}
void KartDemoCam::DoStartFixPathCam(){if(camz::binding(this))camz::run(camz::h802ce8e8,this);}
void KartDemoCam::DoStartPathCam(){if(camz::binding(this))camz::run(camz::h802cec2c,this);}
void KartDemoCam::DoStartLookPathCam(){if(camz::binding(this))camz::run(camz::h802cf098,this);}
void KartDemoCam::DoStartOnlyPathCam(){if(camz::binding(this))camz::run(camz::h802cf3c4,this);}
void KartDemoCam::DoStartFixCam(){if(camz::binding(this))camz::run(camz::h802cf758,this);}
void KartDemoCam::DoStartChasePathCam(){if(camz::binding(this))camz::run(camz::h802cf97c,this);}
void KartDemoCam::InitStartMapCam(){if(camz::binding(this))camz::run(camz::h802d11c8,this);}
void KartDemoCam::StartMapCam(){if(camz::binding(this))camz::run(camz::h802d15c8,this);}
void KartDemoCam::SetMapNextID(){if(camz::binding(this))camz::run(camz::h802d16a4,this);}
void KartDemoCam::SetUpMapID(){if(camz::binding(this,false))camz::run(camz::h802d170c,this);}
void KartDemoCam::InitStaffView(){if(camz::binding(this))camz::run(camz::h802d1768,this);}
void KartDemoCam::StaffView(){if(camz::binding(this))camz::run(camz::h802d1d74,this);}
void KartDemoCam::SetStaffNextID(){if(camz::binding(this))camz::run(camz::h802d1f00,this);}
void KartDemoCam::SetUpStaffID(){if(camz::binding(this,false))camz::run(camz::h802d1f60,this);}

#undef HR
#undef HF
#undef HPT
#undef HME
#undef HW
#undef LD8
#undef LD16
#undef LDS16
#undef LD32
#undef LD64
#undef LDF32
#undef ST8
#undef ST16
#undef ST32
#undef ST64
#undef STF32
#undef SET_CR0
#undef ROTL
#undef CMPU
#undef CMPS
#undef FCMP
#undef CRB
#undef SET_CRB
#undef GET_CR
