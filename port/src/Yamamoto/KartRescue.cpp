#include "Yamamoto/KartRescue.h"
#include "Kameda/WipeManager.h"
#include "Kaneshige/Course/Course.h"

#include "JSystem/JAudio/JASFakeMatch2.h"

// comments inside functions are inline functions being called in that function



void KartRescue::DoKeep() {}

void KartRescue::GetJugemuStatus() {
    // void CrsGround::operator= (const CrsGround &) {} implicit most likely
    // void GeographyObj::getObjData() const {}
}



void KartRescue::SetJugemuPose(int, KartBody *) {}

void KartRescue::DoMove(KartBody *) {}

void KartRescue::SetHookPos(KartBody *) {}

void KartRescue::DoCatch() {
    // void KartChecker::beginWarp(JugemPoint *) {}
    // void KartCam::SetFlag(unsigned short) {}
}













// Retail post-rescue/cannon motion. This file does not activate or synthesize
// the trigger, cutscene, centerline manager, or the Lakitu model.
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/KartDossin.h"
#include "Yamamoto/KartItem.h"
#include "Yamamoto/KartGame.h"
namespace {
template<class T> static T ddRecRead(const void* p,unsigned off){
    T x;__builtin_memcpy(&x,(const unsigned char*)p+off,sizeof x);return x;
}
template<class T> static void ddRecWrite(void* p,unsigned off,T v){
    __builtin_memcpy((unsigned char*)p+off,&v,sizeof v);
}
}
#if defined(DD_RETAIL_CANNON)
void KartCannon::Init(int k){
    ddRecWrite(this,4,GetKartCtrl()->getKartBody(k));mFlags=_9[0]=_9[1]=0;
}
void KartCannon::DoAfterCannonCrl(){
    auto b=ddRecRead<KartBody*>(this,4);
    b->mWg.z=b->mWg.y=0;
    if(_9[1]!=3)return;
    auto pad=GetKartCtrl()->GetCoDriveCont(b->mMynum);if(!pad)return;
    float v=pad->getMainStickY()-.1f;
    if((b->_464<-.17444400489330292f&&v>0)||(b->_464>.6803330183029175f&&v<0))v=0;
    b->mWg.x=.034888800233602524f*v;
}
#else
void KartRescue::Init(int k){
    mFlags=0;ddRecWrite<u8>(this,0x76,0);ddRecWrite<u8>(this,0x77,0);
    ddRecWrite<u32>(this,0x78,1);ddRecWrite<float>(this,0x80,0);ddRecWrite<float>(this,0x84,0);
    _8c.zero();_98.zero();_a4.zero();_b0.zero();_bc.zero();_c8.zero();
    ddRecWrite(this,4,GetKartCtrl()->getKartBody(k));ddRecWrite<u32>(this,8,0);
}
void KartRescue::DoAfterRescueCrl(){
    auto b=ddRecRead<KartBody*>(this,4);u8 state=_75[1],mode=_75[0];
    if(state>3)return;
    auto discard=[&](){b->getItem()->FallAllItem();b->getGame()->DoItmCancel();};
    if(state==0)discard();
    if(state==3||mode==2||mode==4){
        b->_2cc.zero();b->mVel.zero();b->mWg.zero();
        b->_4d8=b->_4d4=b->_4c4=b->_4c0=b->_3cc=b->mTireAngle=b->_394=b->mLiftframe=0.f;
        b->getDossin()->mVelocity.zero();b->_2b4.zero();b->_29c.zero();b->_284.zero();if(state!=3)b->_3c8=0;
    }
    if(state==1&&mode==4){
        auto point=ddRecRead<const char*>(this,0x70);
        if(point){
            // CenterLinePoint coordinates are already native. Keep the
            // paired-single squared-length and the retail Newton iteration.
            float x=ddRecRead<float>(point,4)-b->mPos.x;
            float y=ddRecRead<float>(point,8)-b->mPos.y;
            float z=ddRecRead<float>(point,12)-b->mPos.z;
            float n=__builtin_fmaf(z,z,x*x)+y*y;
            if(n>32.f*1.1920928955078125e-7f){
                float q=(float)(1.0/__builtin_sqrt((double)n));
                q=(.5f*q)*(-__builtin_fmaf(n,q*q,-3.f));x*=q;z*=q;
            }
            b->mVel.y=-10.f/b->mSpeedScale;
            b->mVel.x=x*(8.f/b->mSpeedScale);b->mVel.z=z*(8.f/b->mSpeedScale);
        }
    }
    if(state==1||state==2)b->mWg.y=0;
    if(state!=0)discard();
}
#endif

#include <stdint.h>
#include <math.h>
#include "Yamamoto/KartRescue.h"
#include "Yamamoto/kartCtrl.h"
#include "Kaneshige/RaceMgr.h"
extern "C" double fma(double,double,double);
namespace ddrescue {
template<class T> static T* p(uint32_t n){return reinterpret_cast<T*>(uintptr_t(n));}
template<class T> static uint32_t p32(T* v){return uint32_t(uintptr_t(v));}
template<class T> static T rd(uint32_t a){T v;__builtin_memcpy(&v,p<void>(a),sizeof v);return v;}
template<class T> static void wr(uint32_t a,T v){__builtin_memcpy(p<void>(a),&v,sizeof v);}
static uint8_t LD8(uint32_t a){return rd<uint8_t>(a);}
static uint16_t LD16(uint32_t a){return rd<uint16_t>(a);}
static int16_t LDS16(uint32_t a){return rd<int16_t>(a);}
static uint32_t LD32(uint32_t a){return rd<uint32_t>(a);}
static void ST32(uint32_t a,uint32_t v){wr(a,v);}
static uint64_t LD64(uint32_t a){return (uint64_t(LD32(a))<<32)|LD32(a+4);}
static void ST64(uint32_t a,uint64_t v){ST32(a,uint32_t(v>>32));ST32(a+4,uint32_t(v));}
static void ST16(uint32_t a,uint16_t v){wr(a,v);}
static void ST8(uint32_t a,uint8_t v){wr(a,v);}
static float LDF32(uint32_t a){return rd<float>(a);}
static void STF32(uint32_t a,float v){wr(a,v);}
struct CPU{uint32_t r[32];union{uint64_t u;double d;} f[32];double ps1[32];uint32_t lr,ctr;uint8_t cr[8];uint8_t xer_ca;};
static void psq_load(CPU*c,uint32_t ea,int fr,int w,int){c->f[fr].d=LDF32(ea);c->ps1[fr]=w?1.0:LDF32(ea+4);}
static void psq_store(CPU*c,uint32_t ea,int fr,int w,int){STF32(ea,float(c->f[fr].d));if(!w)STF32(ea+4,float(c->ps1[fr]));}
#define GCN_CLZ32(x) ((x)?__builtin_clz(x):32)
#define CRB(n) ((c->cr[(n)>>2]>>(3-((n)&3)))&1)
#define SET_CRB(n,v) do{int bit=3-((n)&3);c->cr[(n)>>2]=(c->cr[(n)>>2]&~(1<<bit))|((v)<<bit);}while(0)
static unsigned CMPS(int32_t a,int32_t b){return a<b?8:a>b?4:2;}
static unsigned CMPU(uint32_t a,uint32_t b){return a<b?8:a>b?4:2;}
static unsigned FCMP(double a,double b){return a<b?8:a>b?4:a==b?2:1;}
#define SET_CR0(v) (c->cr[0]=CMPS((int32_t)(v),0))
#define ROTL(x,n) (((uint32_t)(x)<<(n))|((uint32_t)(x)>>((32-(n))&31)))
#define RET() return

#define R(n) c->r[n]
static void fn_80180370(CPU*c){c->f[1].d=p<CrsGround>(R(3))->getHeight();}
static void fn_802A2880(CPU*c){p<KartCtrl>(R(3))->SetPosePosMatrix(p<float[4]>(R(4)),p<float[4]>(R(5)),p<Vec>(R(6)));}
static void fn_802B1AE8(CPU*c){c->f[1].d=p<KartCtrl>(R(3))->GetKartBodyOffset(R(4));}
static void fn_8018913C(CPU*c){p<RaceMgr>(R(3))->getStartPoint(p<JGeometry::TVec3f>(R(4)),p<JGeometry::TVec3f>(R(5)),R(6));}
static void fn_802BEA6C(CPU*);
static void fn_800A9740(CPU*);
static void fn_800AA0A0(CPU*);
static void fn_800AA504(CPU*);
static const uint32_t ident[12]={0x3f800000u,0x0u,0x0u,0x0u,0x0u,0x3f800000u,0x0u,0x0u,0x0u,0x0u,0x3f800000u,0x0u};
static void fn_802BEA6C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-272); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)276), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)256); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)240); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)224); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)208); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)192); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 26, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
;
c->r[30] = c->r[3];
c->r[3]=p32(ident);
c->r[0] = 0x6u;
c->r[6] = c->r[1] + (uint32_t)88;
c->r[31] = LD32((c->r[30] + (uint32_t)4));
c->r[5] = c->r[3] + (uint32_t)-4;
c->ctr = c->r[0];
L_802BEACC:
c->r[3] = LD32((c->r[5] + (uint32_t)4));
{ uint32_t ea = (c->r[5] + (uint32_t)8); c->r[0] = LD32(ea); c->r[5] = ea; }
ST32((c->r[6] + (uint32_t)4), c->r[3]); 
{ uint32_t ea = (c->r[6] + (uint32_t)8); ST32(ea, c->r[0]); c->r[6] = ea; } 
c->ctr--; if ((c->ctr != 0)) {  goto L_802BEACC; }
c->r[0] = c->r[4] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802BEC28; }
{ uint32_t ea = (c->r[31] + (uint32_t)776); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)780); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)784); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)572); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[0].d); } 
c->r[0] = LD8((c->r[30] + (uint32_t)117));
c->cr[0] = CMPU(c->r[0], 0x6u);
if ((!CRB(2))) { goto L_802BEB4C; }
c->r[3]=p32(RCMGetManager());
c->r[4] = c->r[30] + (uint32_t)188;
c->r[6] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[30] + (uint32_t)200;
c->lr = 0x802BEB38u; fn_8018913C(c);
{ uint32_t ea = (c->r[30] + (uint32_t)192); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.c200000000000p+10;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)192); STF32(ea, c->f[0].d); } 
goto L_802BF07C;
L_802BEB4C:
c->r[3] = LD32(c->r[30]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802BF07C; }
c->r[3] = LD32(c->r[3]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802BEB80; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)188); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)192); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)196); STF32(ea, c->f[0].d); } 
goto L_802BEB90;
L_802BEB80:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)196); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)192); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)188); STF32(ea, c->f[0].d); } 
L_802BEB90:
c->r[4] = LD32(c->r[30]);
c->r[3] = LD32(c->r[4]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802BEC14; }
c->r[3] = LDS16((c->r[3] + (uint32_t)12));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)144), c->r[0]); 
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[1].d = 0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)148), c->r[3]); 
c->f[2].d = c->ps1[2] = 0x1.a36e2e0000000p-14;
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)152), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
ST32((c->r[1] + (uint32_t)160), c->r[0]); 
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)200); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[4]);
c->r[0] = LDS16((c->r[3] + (uint32_t)14));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)156), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)152); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)204); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[4]);
c->r[0] = LDS16((c->r[3] + (uint32_t)16));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)164), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)208); STF32(ea, c->f[0].d); } 
L_802BEC14:
{ uint32_t ea = (c->r[30] + (uint32_t)192); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.c200000000000p+10;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)192); STF32(ea, c->f[0].d); } 
goto L_802BF07C;
L_802BEC28:
c->r[0] = LD32(c->r[30]);
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802BEC40; }
c->r[0] = LD8((c->r[30] + (uint32_t)117));
c->cr[0] = CMPU(c->r[0], 0x6u);
if ((!CRB(2))) { goto L_802BEC74; }
L_802BEC40:
{ uint32_t ea = (c->r[30] + (uint32_t)188); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)192); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)196); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)200); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)204); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)208); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[0].d); } 
goto L_802BECB8;
L_802BEC74:
{ uint32_t ea = (c->r[31] + (uint32_t)776); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)780); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)784); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)572); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[0].d); } 
c->lr = 0x802BECACu; fn_80180370(c);
c->f[0].d = c->ps1[0] = 0x1.c200000000000p+10;
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[0].d); } 
L_802BECB8:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)272;
c->r[5] = c->r[1] + (uint32_t)92;
c->r[6] = c->r[1] + (uint32_t)80;
c->lr = 0x802BECCCu; fn_802A2880(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)320;
c->r[5] = c->r[1] + (uint32_t)92;
c->r[6] = c->r[1] + (uint32_t)80;
c->lr = 0x802BECE0u; fn_802A2880(c);
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[3] = c->r[1] + (uint32_t)56;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->r[4] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[1].d); } 
c->r[5] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[1].d); } 
c->lr = 0x802BED04u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802BED88; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802BED4C; }
c->f[31].u = c->f[4].u;
goto L_802BED70;
L_802BED4C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802BED70:
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 0, 1, 0); } 
L_802BED88:
c->r[3] = c->r[1] + (uint32_t)44;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x802BED98u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[27].d, c->f[27].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[27], c->ps1[27], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802BEE1C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802BEDE0; }
c->f[30].u = c->f[4].u;
goto L_802BEE04;
L_802BEDE0:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802BEE04:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); } 
L_802BEE1C:
c->r[3] = c->r[1] + (uint32_t)32;
c->r[4] = c->r[1] + (uint32_t)44;
c->r[5] = c->r[1] + (uint32_t)56;
c->lr = 0x802BEE2Cu; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[26].d, c->f[26].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[26], c->ps1[26], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802BEEB0; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802BEE74; }
c->f[29].u = c->f[4].u;
goto L_802BEE98;
L_802BEE74:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_802BEE98:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
L_802BEEB0:
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)304); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)276); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)308); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)280); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)312); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)284); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)300); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)316); STF32(ea, c->f[0].d); } 
c->r[0] = LD32(c->r[30]);
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_802BEFD4; }
c->r[0] = LD32((c->r[31] + (uint32_t)1400));
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[0] = c->r[0] & 0x10u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802BEF30; }
c->r[4] = 0x0u;
L_802BEF30:
{ int32_t x = (int32_t)c->r[4]; c->r[3] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
c->r[0] = 0x43300000u;
{ uint32_t x = c->r[3], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[3] = r; c->xer_ca = (uint8_t)(t >> 32); }
ST32((c->r[1] + (uint32_t)160), c->r[0]); 
c->r[0] = c->r[3] ^ 0x80000000u;
c->f[1].d = 0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)164), c->r[0]); 
c->r[3] = ROTL(c->r[4], 1) & 0x1u;
c->r[0] = c->r[4] & 0x1u;
c->f[2].d = c->ps1[2] = -0x1.f400000000000p+7;
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[0].u = LD64(ea); }
c->r[0] = c->r[0] ^ c->r[3];
{ uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[0] = r; } SET_CR0(c->r[0]);
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
if ((CRB(2))) { goto L_802BEF78; }
c->f[1].d = c->ps1[1] = 0x1.9000000000000p+6;
goto L_802BEF7C;
L_802BEF78:
c->f[1].d = c->ps1[1] = -0x1.9000000000000p+6;
L_802BEF7C:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[3] = c->r[31] + (uint32_t)272;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); } 
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[2].d); } 
c->lr = 0x802BEF9Cu; fn_800AA0A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)284); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)300); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)316); STF32(ea, c->f[0].d); } 
L_802BEFD4:
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31] + (uint32_t)272;
c->r[4] = c->r[31] + (uint32_t)320;
{ uint32_t ea = (c->r[31] + (uint32_t)572); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)576); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)580); STF32(ea, c->f[0].d); } 
c->lr = 0x802BEFF8u; fn_800A9740(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802BF004u; fn_802B1AE8(c);
{ uint32_t ea = (c->r[31] + (uint32_t)324); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)332); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)340); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)348); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)356); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)364); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)364); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)304); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)752); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)756); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)760); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)308); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)276); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)764); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)768); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)772); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)312); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)280); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)776); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)780); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)784); STF32(ea, c->f[2].d); } 
L_802BF07C:
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)256); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)240); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)224); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)208); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[26].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)168); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)276));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)272;
RET();
}
static void fn_800A9740(CPU* c) {
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)16); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)24); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)32); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)40); psq_store(c, ea, 5, 0, 0); } 
RET();
}
static void fn_800AA0A0(CPU* c) {
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 6, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[6].d), v1 = (double)(float)(c->ps1[0] * c->ps1[6]); c->f[8].d = v0; c->ps1[8] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 4, 0, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[6].d), v1 = (double)(float)(c->ps1[2] * c->ps1[6]); c->f[10].d = v0; c->ps1[10] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 7, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d * c->f[6].d), v1 = (double)(float)(c->ps1[4] * c->ps1[6]); c->f[12].d = v0; c->ps1[12] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[8].d + c->ps1[8]), v1 = (double)(float)(c->ps1[8]); c->f[8].d = v0; c->ps1[8] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 5, 0, 0); }
{ double v0 = (double)(float)(c->f[10].d + c->ps1[10]), v1 = (double)(float)(c->ps1[10]); c->f[10].d = v0; c->ps1[10] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[12].d + c->ps1[12]), v1 = (double)(float)(c->ps1[12]); c->f[12].d = v0; c->ps1[12] = v1;  }
{ double v0 = (double)(float)(fma(c->f[1].d, c->f[7].d, c->f[8].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[7], c->ps1[8])); c->f[9].d = v0; c->ps1[9] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } 
{ double v0 = (double)(float)(fma(c->f[3].d, c->f[7].d, c->f[10].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[7], c->ps1[10])); c->f[11].d = v0; c->ps1[11] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 11, 1, 0); } 
{ double v0 = (double)(float)(fma(c->f[5].d, c->f[7].d, c->f[12].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[7], c->ps1[12])); c->f[13].d = v0; c->ps1[13] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 13, 1, 0); } 
RET();
}
static void fn_800AA504(CPU* c) {
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = c->ps1[1], v1 = c->f[1].d; c->f[6].d = v0; c->ps1[6] = v1; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v0 = (double)(float)(c->f[1].d * c->f[2].d), v1 = (double)(float)(c->ps1[1] * c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[1].d * c->f[0].d), v1 = (double)(float)(c->ps1[1] * c->f[0].d); c->f[7].d = v0; c->ps1[7] = v1;  }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[3].d, -c->f[4].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[3], -c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[6].d, -c->f[7].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[6], -c->ps1[7])); c->f[8].d = v0; c->ps1[8] = v1;  }
{ double v0 = c->ps1[5], v1 = c->ps1[5]; c->f[9].d = v0; c->ps1[9] = v1; }
{ double v0 = c->f[5].d, v1 = c->ps1[8]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } 
{ double v0 = -c->f[10].d, v1 = -c->ps1[10]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 10, 0, 0); } 
RET();
}
static void run(KartRescue *self,u8 phase){
    if(!self)return;
    alignas(16) uint8_t stk[1280];CPU c={};
    c.r[1]=p32(stk+sizeof(stk)-32);c.r[3]=p32(self);c.r[4]=phase;
    fn_802BEA6C(&c);
}
}
#undef R
#undef GCN_CLZ32
#undef CRB
#undef SET_CRB
#undef SET_CR0
#undef ROTL
#undef RET
__attribute__((noinline)) void KartRescue::SetPose(u8 phase){ddrescue::run(this,phase);}

// GM4P01 802BF754 KartRescue::MakeRescue: initial state/side effects.
// Kept isolated until the actual full rescue state chain is implemented.
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/KartAnime.h"
#include "Yamamoto/KartDamage.h"
#include "Yamamoto/KartGame.h"
#include "Yamamoto/KartItem.h"
#include "Yamamoto/KartStar.h"
#include "Yamamoto/KartSound.h"
#include "Kaneshige/RaceMgr.h"
#include "Sato/JPEffectPerformer.h"
namespace {
template<class T> static T ddRescueRead(const void *p,unsigned off){
    T x;__builtin_memcpy(&x,(const unsigned char*)p+off,sizeof x);return x;
}
template<class T> static void ddRescueWrite(void *p,unsigned off,T v){
    __builtin_memcpy((unsigned char*)p+off,&v,sizeof v);
}
}
void KartRescue::MakeRescue(GeographyObj *object,u8 mode){auto self=this;
    auto b=ddRescueRead<KartBody*>(self,4);
    auto ctrl=GetKartCtrl();
    if(!b||!ctrl)return;
    const int k=b->mMynum;self->_75[0]=mode;
    if(b->mCarStatus&0x40000ULL)b->mKartStar->StopStar();
    b->getItem()->KillWanWan();
    b->mCarStatus&=0xfffe7ffffffffffcULL;
    b->getGame()->MakeClear();
    b->mCarStatus=0;b->_584=9;self->_75[1]=self->_75[2]=self->mFlags=0;
    ddRescueWrite(self,0x88,ctrl->GetCarSpeed(k));
    b->mCarStatus=0x400000ULL;
    b->getDamage()->ClrAllDamage();
    auto anime=ctrl->getKartAnime(k);
    if(anime->IsDrive(k))anime->mDamageFlags|=0x40000ULL;
    ddRescueWrite(self,0x70,object);
    self->Init(k);
    auto current=ddRescueRead<KartBody*>(self,4);
    JugemPoint *point=nullptr;
    if(mode==4&&object&&object->mObjData&&RCMGetCourse())
        point=RCMGetCourse()->searchJugemPoint(u16(object->mObjData->mParam2));
    else point=current->mBodyGround.getJugemPoint();
    ddRescueWrite(self,0,point);
    self->mGround=current->mBodyGround;
    b->getItem()->FallAllItem();b->getGame()->DoItmCancel();
    // Escape battle is outside the single-player target.
    b->_5c3&=~2u;
    auto sound=ctrl->getKartSound(k);
    if(mode==3){
        JGeometry::TVec3f zero;zero.zero();JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(39),k,zero,0);
        sound->DoKartsetSeSound(0x10081);sound->DoAllVoice(4);
    }
    if((mode==3||mode==4)&&!anime->IsDangerPlusAnime(k)&&!anime->IsDamage(k)){
        anime->mFlags|=b->_460>=0.f?0x04000000ULL:0x02000000ULL;
        sound->DoStaggerVoice();
    }
    if(mode==5)sound->DoAllVoice(4);
}

// GM4P01 802bf0c0..802bf54c; this fragment belongs to KartRescue.cpp.
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartCamera.h"
#include "Yamamoto/KartDemoCam.h"
#include "Yamamoto/KartThunder.h"
#include "Yamamoto/KartAnime.h"
#include "Shiraiwa/JugemMain.h"
extern "C" TJugem *ddRescueJugemPose(int,KartBody*,const JGeometry::TVec3f*,Mtx);
extern "C" void ddRescueJugemCut(TJugem*);
namespace {
template<class T> T &rescueField(KartRescue *r,unsigned offset){return *reinterpret_cast<T*>((u8*)r+offset);}
}
void KartRescue::DoTop(){
    auto b=rescueField<KartBody*>(this,4);auto c=GetKartCtrl();if(!b||!c)return;
    mFlags|=0x20;SetPose(1);rescueField<f32>(this,0x80)=10.f;
    if(auto t=b->getThunder())t->ClearThunder();
    _a4=b->mPos;
    int k=b->mMynum;
    if(c->CheckCamera(k)){
        int view=c->GetCameraNum(k);
        if(unsigned(view)<4){
            auto &basis=rescueField<Mtx>(this,0xd4);PSMTXCopy(b->_110,basis);
            for(int i=0;i<3;i++)basis[i][3]=0;
            Mtx turn;c->RotYMatrix(turn,3.14f);PSMTXConcat(basis,turn,basis);
            ddRescueJugemPose(view,b,&_98,basis);
            if(auto cam=c->getKartCam(view)){
                if(cam->GetCameraMode()==2){if(auto d=cam->GetDemoCam())d->InitID();}
                else{cam->InitDropRescueView();cam->SetFlag(0x10);}
            }
        }
    }
    if(auto a=c->getKartAnime(k))a->mFlags|=0x20000ULL; // +14 is low word on PPC.
}
bool KartRescue::DoDrop(){
    auto b=rescueField<KartBody*>(this,4);auto c=GetKartCtrl();if(!b||!c)return false;
    const int k=b->mMynum;TJugem *actor=nullptr;
    if(c->CheckCamera(k)){
        const int view=c->GetCameraNum(k);
        if(unsigned(view)<4){
            auto cam=c->getKartCam(view);if(cam&&cam->GetCameraMode()!=2)cam->SetFlag(0x10);
            actor=ddRescueJugemPose(view,b,&_98,rescueField<Mtx>(this,0xd4));
        }
    }
    _a4.y-=12.f;b->_2cc.zero();b->mVel.zero();
    JGeometry::TVec3f local(0.f,_98.y,_98.z),where,force(0.f,rescueField<f32>(this,0x80)*b->_3a4,0.f);
    PSMTXMultVec(b->mPlayerPosMtx,&local,&where);b->DoForce(&where,&force);
    b->_110[0][3]=_a4.x;b->_110[1][3]=_a4.y;b->_110[2][3]=_a4.z;
    b->mPlayerPosMtx[0][3]=_a4.x;b->mPlayerPosMtx[1][3]=_a4.y;b->mPlayerPosMtx[2][3]=_a4.z;
    b->mPos=_a4;
    const float offset=c->GetKartBodyOffset(k);
    for(int i=0;i<3;i++)b->mPlayerPosMtx[i][3]=__builtin_fmaf(b->mPlayerPosMtx[i][1],offset,b->mPlayerPosMtx[i][3]);
    b->_2d8.scale(.15f);b->_2cc.zero();
    if(b->mPlayerPosMtx[1][3]-b->mBodyGround.getHeight()<600.f && rescueField<u8>(this,0x77)>=5){
        if(actor)ddRescueJugemCut(actor);
        return true;
    }
    return false;
}

// PAL GM4P01 802BFB60, 802BF550. Single-player modes 0..6.
// Still gated on the underlying collision trigger and complete integration tests.
#include "Yamamoto/KartRescue.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/KartDamage.h"
#include "Yamamoto/KartDossin.h"
#include "Yamamoto/KartAnime.h"
#include "Yamamoto/KartCheck.h"
#include "Yamamoto/KartTarget.h"
#include "Yamamoto/KartGame.h"
#include "Yamamoto/kartCamera.h"
#include "Yamamoto/KartAnt.h"
#include "Yamamoto/KartSound.h"
#include "Sato/J3DEffectMgr.h"
#include "Sato/stEffectMgr.h"
#include "Sato/JPEffectPerformer.h"
#include "Sato/RivalKart.h"
#include "Sato/RivalBodyCtrl.h"
#include "Kaneshige/KartDrawer.h"
#include "Kaneshige/RaceMgr.h"
#include "Kameda/WipeManager.h"
#include "Osako/shadowModel.h"
extern "C" void ddDeleteKartTireSand(int);
extern "C" void ddDeleteKartWet(int); // actual wet emitter deletion bridge
namespace {
template<class T> static T& ddStageField(void* p,unsigned off){return *reinterpret_cast<T*>((u8*)p+off);}
static const float rescueHooks[21][2]={
 {81.87f,-19.48f},{104.61f,-37.11f},{81.87f,-19.48f},{66.54f,-25.09f},{81.87f,-19.48f},{101.54f,-25.09f},{124.61f,-37.11f},
 {104.61f,-37.11f},{81.87f,-19.48f},{101.54f,-25.09f},{81.87f,-19.48f},{66.54f,-25.09f},{81.87f,-19.48f},{101.54f,-25.09f},
 {96.87f,-19.48f},{81.54f,-25.09f},{51.54f,-31.09f},{51.54f,-31.09f},{144.61f,-37.11f},{144.61f,-37.11f},{94.61f,-57.11f}};
static bool rescueUnderWater(KartBody *b){float h=b->mBodyGround.getWaterHeight();return h>0.f&&b->mPlayerPosMtx[1][3]-h<0.f;}
static void rescueWipe(KartCtrl *c,int k,int t,int pre,int main,int tail){if(c->CheckCamera(k)&&GETWipeManager())GETWipeManager()->setWipe(k,t,pre,main,tail,JUTColor(0,0,0,255));}
static void clearRescueMove(KartBody *b){
 b->_2cc.zero();b->mVel.zero();b->mWg.zero();b->_4d8=b->_4d4=b->_4c4=b->_4c0=b->_3cc=b->mTireAngle=b->_394=b->mLiftframe=0.f;
 b->getDossin()->mVelocity.zero();b->_2b4.zero();b->_29c.zero();b->_284.zero();
}
}
__attribute__((noinline)) void KartRescue::DoCheckEnd(){
 auto b=ddStageField<KartBody*>(this,4);auto c=GetKartCtrl();if(!b||!c||b->mTouchNum<=2)return;
 int k=b->mMynum;auto actor=ddStageField<J3DEffectObj*>(this,0x6c);
 if(actor){actor->setTrigger();if(RCMGetManager())RCMGetManager()->getKartDrawer(k)->stopTevAnm();c->getKartSound(k)->DoKartsetSeSound(0x1004c);c->getKartAnime(k)->DoReStopAnime(k);if(GetStEfctMgr())GetStEfctMgr()->setExhaustStopFlg(k,false);}
 ddDeleteKartWet(k);
 b->mCarStatus&=0xffffffffffbfffffULL;b->_584=0;_75[1]=0;
 if(c->CheckCamera(k)){auto cam=c->getKartCam(c->GetCameraNum(k));if(cam&&cam->GetCameraMode()!=2)cam->ClrFlag(0x18);}
 b->getDamage()->SetDriverEndDamageAnime();
 c->getKartAnime(k)->mFlags|=0x40000ULL;mFlags=0;
 JGeometry::TVec3f v(0.f,0.f,5.f);
 auto game=b->getGame();
 auto &flags=ddStageField<u8>(game,8);
 if((flags&2)&&b->_3c8!=0.f&&b->_3c8<=.3f*b->_3d0){game->MakeCrashDash();v.set(0.f,-60.f,30.f);}
 flags&=~2;PSMTXMultVecSR(b->_110,&v,&b->mVel);
}
void KartRescue::DoRescueCrl(){
 auto b=ddStageField<KartBody*>(this,4);auto c=GetKartCtrl();if(!b||!c)return;
 int k=b->mMynum;u8 mode=_75[0];auto &state=_75[1],&tick=_75[2];auto &speed=ddStageField<float>(this,0x88);
 auto point=ddStageField<JugemPoint*>(this,0);auto checker=RCMGetManager()?RCMGetKartChecker(k):nullptr;
 for(int i=0;i<4;++i)c->SetTireDispRound(b,c->getKartSus(k*4+i),0.f);
 switch(state){
 case 0:{
   ddStageField<float>(this,0x80)=10.f;ddStageField<float>(this,0x84)=0.f;mFlags=0;SetPose(0);
   if(unsigned(b->mIdx)<21)_98.set(0.f,rescueHooks[b->mIdx][0],rescueHooks[b->mIdx][1]);
   PSMTXMultVec(b->mPlayerPosMtx,&_98,&_a4);
   if(point&&checker)checker->beginWarp(point);tick=0;
   if(mode==3||mode==4)state=1;
   else{state=2;if(mode==5)rescueWipe(c,k,16,0,30,70);else if(mode==1)rescueWipe(c,k,18,0,35,65);else rescueWipe(c,k,rescueUnderWater(b)?16:14,0,30,70);}
   break;}
 case 1:{
   if(mode==4){
     if(b->mShadowModel)b->mShadowModel->clrVisibleAll();
     speed=c->fcnvge(speed,10.f,1.f,1.f);if(speed>=30.f)speed=30.f;
     ++tick;
     if(tick==25){auto ant=ddStageField<TMapObjAntLion*>(this,0x70);if(ant)ant->eat();}
     if(tick==75){rescueWipe(c,k,10,0,30,70);state=2;tick=0;}
   }else{speed=c->fcnvge(speed,0.f,3.f,3.f);if(++tick==100){rescueWipe(c,k,12,0,30,70);state=2;tick=0;}}
   break;}
 case 2:{
   auto dec=[&](float step){speed=c->fcnvge(speed,0.f,step,step);};
   ++tick;
   switch(mode){case 0:dec(2.f);break;case 5:dec(10.f);break;case 3:dec(5.f);break;case 2:case 4:case 6:speed=0.f;break;}
   if(speed>100.f)dec(60.f);else if(speed>50.f)dec(30.f);
   if(tick!=100)break;
   const bool wet=rescueUnderWater(b);
   rescueWipe(c,k,mode==4?13:mode==3?11:mode==5?15:mode==1?17:wet?15:13,2,28,0);
   auto &effect=ddStageField<J3DEffectObj*>(this,0x6c);auto &splash=ddStageField<int>(this,0x7c);splash=0;effect=nullptr;
   if(b->getChecker()->CheckPlayer()&&RCMGetCourse()&&RCMGetCourse()->getCrsData()->isSnowEnabled()){
      if(GetJ3DEfctMgr())effect=GetJ3DEfctMgr()->setEffectKart(k,3,b->_110);
      if(RCMGetManager())RCMGetManager()->getKartDrawer(k)->playTevAnm(1);
      c->getKartAnime(k)->DoStopAnime(k);if(GetStEfctMgr())GetStEfctMgr()->setExhaustStopFlg(k,true);
   }else if(mode==5)splash=2;
   else if(mode==3)ddDeleteKartTireSand(k);
   else if(mode==4){if(b->mShadowModel)b->mShadowModel->setVisibleAll();}
   else if(wet)splash=b->mBodyGround.getSplashID();
   speed=100.f;
   if(point||(!c->IsMiniGame()&&mode==6&&RCMGetManager()&&RCMGetCourse())){auto cl=point?point->getCLPoint():RCMGetCourse()->getFirstCLPoint(0);c->getKartTarget(k)->DoSearchRescueTarget(cl);
      if(b->mGameStatus&8){auto rival=ddStageField<RivalKart*>(c,0x180+4*k);if(rival&&rival->getBodyCtrl())rival->getBodyCtrl()->comebackRescure(cl,false);}}
   b->mBodyGround.reset();DoTop();c->getKartTarget(k)->DoSearchTarget(k);
   state=3;if(point&&checker)checker->endWarp();tick=0;break;}
 case 3:{
   int shape=ddStageField<int>(this,0x7c);
   if(tick==0){if(shape==1||shape==2||shape==6)JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(14),k,b->mPos,0);
      else if(shape==3||shape==4)JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(14),k,b->mPos,1);
      else if(shape==5)JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(15),k,b->mPos,1);}
   if(tick<=60)++tick;
   if(tick<=10)clearRescueMove(b);
   else if(DoDrop()){state=4;tick=0;mFlags&=~0x60u;b->mCarStatus&=~0x80000000ULL;}
   break;}
 case 4:if(tick<=100)++tick;DoCheckEnd();break;
 }
}
