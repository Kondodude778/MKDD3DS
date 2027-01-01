// DD_J275
extern "C" {extern int ddPilot,ddCinema,ddHideTop,ddBattle,ddWantAuto; extern unsigned ddEdges; void ddARMStart(int);}
// J212 instrumentation
extern "C" unsigned ddWheelQuery135;
extern "C" { unsigned qaGndMode=2; }
extern "C" int ddGndCorner(void);
#include <math.h>
// Original single-player map-actor, roof and chassis-vertex contact.
#include <stdint.h>
#include <math.h>
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartSus.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/kartParams.h"
#include "Kaneshige/RaceMgr.h"
#include "Sato/GeographyObj.h"
extern "C" double fma(double,double,double);
extern float *ddSusSettings[21];
#include "Kaneshige/Course/CrsArea.h"
#include "Sato/GeographyObjMgr.h"
#include "Sato/JPEffectPerformer.h"
namespace ddscenecontact {
extern "C" double ddCameraGekkoSeedForView(double);

// Shipped I67 ARM11 libm fma is VMLA.F64 D2,D0,D1. Inline that instruction, not
// a broad-phase approximation. Preserve even the original unsuccessful sphere delta store.
static inline __attribute__((always_inline)) double ddGeoMAdd(double a,double b,double z) {
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__ARM_FEATURE_FMA)
    __asm__ ("vmla.f64 %P0,%P1,%P2" : "+&w"(z) : "w"(a), "w"(b));return z;
#else
    return ::fma(a,b,z);
#endif
}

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

static int32_t FCTIWZ(double d){if(d!=d||d<=-2147483648.)return INT32_MIN;if(d>=2147483647.)return INT32_MAX;return(int32_t)d;}
#define R(i) c->r[i]
#define SELF(T) p<T>(R(3))
static void fn_80026AE0(CPU*c){c->f[1].d=JMAAtan2Radian(c->f[1].d,c->f[2].d);}
static void fn_801F7F78(CPU*c){c->f[1].d=SELF(GeographyObj)->getColScaleRadius();}
static void fn_8022C340(CPU*c){JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(R(3)),R(4),*p<JGeometry::TVec3f>(R(5)),u8(R(6)));}
static void fn_802A8AAC(CPU*c){SELF(KartStrat)->DoMotor(MotorManager::MotorType(R(4)));}
static void fn_802A8B14(CPU*c){SELF(KartStrat)->DoPowerMotor(c->f[1].d,u8(R(4)),u8(R(5)));}
static void fn_802BDACC(CPU*c){SELF(KartSound)->DoWallObjectSound(R(4));}
static void fn_802B1430(CPU*c){c->f[1].d=SELF(KartCtrl)->GetCarSpeed(R(4));}
static void fn_802B1E60(CPU*c){R(3)=SELF(KartCtrl)->IsWallReact(R(4));}
static void fn_802BD9F0(CPU*c){SELF(KartSound)->DoKartsetSeSound(R(4));}
static void fn_802C2CC4(CPU*c){R(3)=SELF(KartDossin)->DoDossin();}
static void fn_802C46A0(CPU*c){SELF(KartTumble)->DoTumble();}
static void fn_802C4AAC(CPU*c){SELF(KartTumble)->DoPakunTumble();}
static void fn_802C4E08(CPU*c){SELF(KartTumble)->DoHanaTumble();}
static void fn_802C5228(CPU*c){SELF(KartTumble)->MakePoiHanaTumble();}
static void fn_802C8C04(CPU*c){SELF(KartCrash)->MakeBombCrash(p<ItemObj>(R(4)));}
static void fn_802C96D4(CPU*c){SELF(KartCrash)->MakeSpin(p<ItemObj>(R(4)));}
static void fn_802C99F8(CPU*c){SELF(KartCrash)->MakeHalfSpin(p<ItemObj>(R(4)));}
static void fn_802C9D48(CPU*c){SELF(KartCrash)->MakeBurn(p<ItemObj>(R(4)));}
static void fn_802C9E34(CPU*c){SELF(KartCrash)->MakeFreezeCrash();}
static void fn_802C5CE8(CPU*c){R(3)=SELF(KartCheck)->CheckSpecialDyn();}
static void fn_802C5D80(CPU*c){R(3)=SELF(KartCheck)->CheckSpecialDyn2();}
static void fn_802C6504(CPU*c){R(3)=SELF(KartCheck)->CheckPlayer();}
static void fn_80189DB8(CPU*c){SELF(CrsArea)->search(u8(R(4)),*p<JGeometry::TVec3f>(R(5)));}
static void fn_80189F0C(CPU*c){SELF(CrsArea)->getRoofPosition(p<JGeometry::TVec3f>(R(4)));}
static void fn_8017EA48(CPU*c){new(p<void>(R(3))) CrsGround(p<Course>(R(4)));}
static void fn_8017EB5C(CPU*c){if(ddGndCorner())SELF(CrsGround)->searchPrepared98(nullptr,*p<JGeometry::TVec3f>(R(4)),*p<JGeometry::TVec3f>(R(5)),3);else SELF(CrsGround)->search(*p<JGeometry::TVec3f>(R(4)),*p<JGeometry::TVec3f>(R(5)));}
static void fn_8017F1FC(CPU*c){SELF(CrsGround)->search(*p<JGeometry::TVec3f>(R(4)),*p<JGeometry::TVec3f>(R(5)),c->f[1].d,bool(R(6)));}
static void fn_80180370(CPU*c){c->f[1].d=SELF(CrsGround)->getHeight();}
static void fn_80180378(CPU*c){SELF(CrsGround)->getNormal(p<JGeometry::TVec3f>(R(4)));}
static void fn_801807D4(CPU*c){c->f[1].d=SELF(CrsGround)->getWallNormal(p<JGeometry::TVec3f>(R(4)),p<JGeometry::TVec3f>(R(5)));}
static void fn_802BD454(CPU*c){SELF(KartSound)->DoWallHitSound(c->f[1].d,CrsGround::EMat(R(4)));}
static void fn_801EBB10(CPU*);
static void fn_801F8BC4(CPU*);
static void fn_801F8D6C(CPU*);
static void fn_800AA04C(CPU*);
static void fn_800AA4A0(CPU*);
static void fn_800AA504(CPU*);
static void fn_8029938C(CPU*);
static void fn_80299570(CPU*);
static void fn_8029AB44(CPU*);
static void fn_8029B1DC(CPU*);
static void fn_8029BBF0(CPU*);
static void fn_8029BCBC(CPU*);
static void fn_8029BE8C(CPU*);
static void fn_802A20CC(CPU*);
static void fn_802A20DC(CPU*);
static void fn_802A212C(CPU*);
static void fn_802A2190(CPU*);
static void fn_802A2270(CPU*);
static void fn_802A2424(CPU*);
static void fn_802A25CC(CPU*);
static void fn_802A2900(CPU*);
static void fn_802A2964(CPU*);
static void fn_802A2A2C(CPU*);
static void fn_802A3AF4(CPU*);
static inline __attribute__((always_inline)) void fn_801EBB10(CPU* c) {
{ uint32_t ea = c->r[3]; psq_load(c, ea, 5, 0, 0); }
;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
c->r[0] = 0x0u;
{ double v0 = (double)(float)(c->f[5].d * c->f[5].d), v1 = (double)(float)(c->ps1[5] * c->ps1[5]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddGeoMAdd(c->f[4].d, c->f[4].d, c->f[5].d)), v1 = (double)(float)(ddGeoMAdd(c->ps1[4], c->ps1[4], c->ps1[5])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801EBBB8; }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(ddGeoMAdd(c->f[4].d, c->f[4].d, c->f[1].d)), v1 = (double)(float)(ddGeoMAdd(c->ps1[4], c->ps1[4], c->ps1[1])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801EBBB4; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801EBB78; }
c->f[3].u = c->f[5].u;
goto L_801EBB9C;
L_801EBB78:
{ double v = ddCameraGekkoSeedForView(c->f[5].d); c->f[4].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddGeoMAdd(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[3].u = c->f[0].u;
L_801EBB9C:
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_801EBBB4:
c->r[0] = 0x1u;
L_801EBBB8:
c->r[3] = c->r[0];
RET();
}
static inline __attribute__((always_inline)) void fn_801F8BC4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
{ uint32_t ea = c->r[5]; psq_load(c, ea, 2, 0, 0); }
c->r[6] = c->r[3];
{ uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
c->r[3] = 0x0u;
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 3, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[6] + (uint32_t)20); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[6] + (uint32_t)28); psq_store(c, ea, 2, 1, 0); } 
{ uint32_t ea = (c->r[6] + (uint32_t)20); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)12); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[6] + (uint32_t)28); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v = (double)(float)(ddGeoMAdd(c->f[3].d, c->f[2].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v0 = (double)(float)(ddGeoMAdd(c->f[5].d, c->f[5].d, c->f[4].d)), v1 = (double)(float)(ddGeoMAdd(c->ps1[5], c->ps1[5], c->ps1[4])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_801F8C6C; }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(1))) { goto L_801F8C40; }
{ double v = ddCameraGekkoSeedForView(c->f[3].d); c->f[0].d = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
goto L_801F8C44;
L_801F8C40:
c->f[1].u = c->f[3].u;
L_801F8C44:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_801F8C58; }
{ double v = ddCameraGekkoSeedForView(c->f[2].d); c->f[0].d = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
L_801F8C58:
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[3] = c->r[6] + (uint32_t)20;
{ uint32_t ea = (c->r[6] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x801F8C68u; fn_801EBB10(c);
c->r[3] = 0x1u;
L_801F8C6C:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static inline __attribute__((always_inline)) void fn_801F8D6C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[6] = c->r[3];
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[3] = 0x0u;
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(c->f[2].d - c->f[0].d); c->f[7].d = v; c->ps1[7] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)12); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(ddGeoMAdd(c->f[4].d, c->f[5].d, c->f[1].d)); c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[7].d * c->f[7].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(ddGeoMAdd(c->f[6].d, c->f[6].d, c->f[0].d)); c->f[8].d = v; c->ps1[8] = v;  }
c->cr[0] = FCMP(c->f[8].d, c->f[4].d);
if ((!CRB(0))) { goto L_801F8E3C; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[3].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
if ((!CRB(1))) { goto L_801F8E3C; }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddGeoMAdd(c->f[0].d, c->f[5].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_801F8E3C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
if ((!CRB(1))) { goto L_801F8DF8; }
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[0].d = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
goto L_801F8DFC;
L_801F8DF8:
c->f[1].u = c->f[4].u;
L_801F8DFC:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[8].d, c->f[0].d);
if ((!CRB(1))) { goto L_801F8E14; }
{ double v = ddCameraGekkoSeedForView(c->f[8].d); c->f[0].d = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[8].d); c->f[0].d = v; c->ps1[0] = v;  }
goto L_801F8E18;
L_801F8E14:
c->f[0].u = c->f[8].u;
L_801F8E18:
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[3] = c->r[6] + (uint32_t)20;
{ uint32_t ea = (c->r[6] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)20); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)28); STF32(ea, c->f[7].d); } 
c->lr = 0x801F8E38u; fn_801EBB10(c);
c->r[3] = 0x1u;
L_801F8E3C:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
// B127 corner matrix
static inline __attribute__((always_inline)) double ddCorner127(double a,double b,double z) {
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__ARM_FEATURE_FMA)
    __asm__ volatile ("vmla.f64 %P0,%P1,%P2" : "+&w"(z) : "w"(a), "w"(b));return z;
#else
    return ::fma(a,b,z);
#endif
}

static void fn_800AA04C(CPU* c) {
{ uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(ddCorner127(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(ddCorner127(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 8, 0, 0); }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 9, 0, 0); }
{ double v0 = (double)(float)(c->f[8].d * c->f[0].d), v1 = (double)(float)(c->ps1[8] * c->ps1[0]); c->f[10].d = v0; c->ps1[10] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 6, 1, 0); } 
{ double v0 = (double)(float)(ddCorner127(c->f[9].d, c->f[1].d, c->f[10].d)), v1 = (double)(float)(ddCorner127(c->ps1[9], c->ps1[1], c->ps1[10])); c->f[11].d = v0; c->ps1[11] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[11].d + c->ps1[11]), v1 = (double)(float)(c->ps1[12]); c->f[12].d = v0; c->ps1[12] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 12, 1, 0); } 
{ double v0 = (double)(float)(ddCorner127(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(ddCorner127(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 6, 1, 0); } 
RET();
}
static inline __attribute__((always_inline)) void fn_800AA4A0(CPU* c) {
c->f[4].d = c->ps1[4] = 0x1.0000000000000p-1;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v0 = (double)(float)(ddGeoMAdd(c->f[1].d, c->f[1].d, c->f[0].d)), v1 = (double)(float)(ddGeoMAdd(c->ps1[1], c->ps1[1], c->ps1[0])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[0]), v1 = (double)(float)(c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((CRB(2))) { goto L_800AA4E0; }
{ double v = 1.0 / sqrt(c->f[1].d); c->f[0].d = v;  }
c->f[3].d = c->ps1[3] = 0x1.8000000000000p+1;
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(-ddGeoMAdd(c->f[2].d, c->f[1].d, -c->f[3].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_800AA4E0:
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
static void fn_8029938C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-144); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)148), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 28, 0, 0); } 
ST32((c->r[1] + (uint32_t)76), c->r[31]); 
c->f[4].d = c->ps1[4] = 0x1.0000000000000p+0;
c->r[31] = c->r[4];
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[30].u = c->f[2].u;
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[4].d / c->f[1].d); c->f[7].d = v; c->ps1[7] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
c->r[5] = c->r[1] + (uint32_t)20;
{ double v = (double)(float)(c->f[4].d / c->f[1].d); c->f[8].d = v; c->ps1[8] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
c->r[3]=p32(GetKartCtrl());
c->r[6] = c->r[1] + (uint32_t)8;
{ double v = (double)(float)(c->f[4].d / c->f[3].d); c->f[10].d = v; c->ps1[10] = v;  }
{ double v = (double)(float)(c->f[4].d / c->f[2].d); c->f[9].d = v; c->ps1[9] = v;  }
{ double v = (double)(float)(c->f[8].d * c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[10].d * c->f[28].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[9].d * c->f[29].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[6].u = c->f[8].u ^ 0x8000000000000000ull;
c->f[5].u = c->f[9].u ^ 0x8000000000000000ull;
c->f[4].u = c->f[10].u ^ 0x8000000000000000ull;
{ double v = (double)(float)(c->f[6].d * c->f[29].d); c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[29].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[0].d); c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[6].d); c->f[11].d = v; c->ps1[11] = v;  }
{ double v = (double)(float)(c->f[28].d * c->f[5].d); c->f[12].d = v; c->ps1[12] = v;  }
{ double v = (double)(float)(c->f[28].d * c->f[4].d); c->f[13].d = v; c->ps1[13] = v;  }
{ double v = (double)(float)(c->f[9].d * c->f[28].d); c->f[6].d = v; c->ps1[6] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[11].d); } 
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[8].d * c->f[29].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[12].d); } 
{ double v = (double)(float)(c->f[28].d * c->f[2].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(fma(c->f[28].d, c->f[6].d, c->f[5].d)); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[11].d); } 
{ double v = (double)(float)(c->f[10].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[29].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[13].d); } 
{ double v = (double)(float)(fma(c->f[29].d, c->f[4].d, c->f[3].d)); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[7].d + c->f[5].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[12].d); } 
{ double v = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[7].d + c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[13].d); } 
{ double v = (double)(float)(c->f[7].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[7]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[7] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[7] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
c->lr = 0x802994ACu; fn_802A25CC(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802994C8; }
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); } 
goto L_8029953C;
L_802994C8:
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[4] = c->r[31];
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[2].d); } 
c->r[3]=p32(GetKartCtrl());
c->lr = 0x802994ECu; fn_802A212C(c);
{ double v = (double)(float)(c->f[30].d * c->f[30].d); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(1))) { goto L_8029953C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_80299530; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
c->lr = 0x80299510u; fn_802A2270(c);
c->f[31].u = c->f[1].u;
{ uint32_t ea = c->r[31]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[31]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
goto L_8029953C;
L_80299530:
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); } 
L_8029953C:
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[28].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)148));
c->r[31] = LD32((c->r[1] + (uint32_t)76));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)144;
RET();
}
static void fn_80299570(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-256); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)260), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)240); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)224); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)208); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)192); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 26, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[25].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 25, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->f[4].d = c->ps1[4] = 0x1.0000000000000p+0;
c->r[30] = c->r[3];
c->r[31] = c->r[4];
{ uint32_t ea = (c->r[3] + (uint32_t)1064); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[4].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)932); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)1060); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
c->f[25].u = c->f[2].u;
c->f[26].u = c->f[3].u;
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[4] = c->r[1] + (uint32_t)80;
{ double v = (double)(float)(c->f[4].d * c->f[5].d); c->f[28].d = v; c->ps1[28] = v;  }
c->r[6] = c->r[30] + (uint32_t)320;
{ double v = (double)(float)(c->f[5].d * c->f[0].d); c->f[27].d = v; c->ps1[27] = v;  }
c->lr = 0x802995F8u; fn_802A2964(c);
c->r[3]=p32(GetKartCtrl());
c->r[5] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)44;
c->r[6] = c->r[30] + (uint32_t)320;
c->lr = 0x8029960Cu; fn_802A2A2C(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)104;
c->r[5] = c->r[30] + (uint32_t)608;
c->r[6] = c->r[30] + (uint32_t)320;
c->lr = 0x80299620u; fn_802A2964(c);
c->r[3] = c->r[30] + (uint32_t)740;
c->r[4] = c->r[1] + (uint32_t)44;
c->r[5] = c->r[1] + (uint32_t)92;
c->lr = 0x80299630u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)108); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)96); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)100); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)104); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)92); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[3].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ double v0 = (double)(float)(c->f[4].d * c->f[3].d), v1 = (double)(float)(c->ps1[4] * c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[1].d, c->f[2].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[2], c->ps1[4])); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v0 = (double)(float)(c->f[3].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[31].d = v0; c->ps1[31] = v1;  }
{ double v = (double)(float)(c->f[27].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[28].d, c->f[26].d, -c->f[1].d)); c->f[27].d = v; c->ps1[27] = v;  }
c->cr[0] = FCMP(c->f[27].d, c->f[0].d);
if ((CRB(0))) { goto L_802998D0; }
{ uint32_t ea = (c->r[30] + (uint32_t)932); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = 0x100000u;
c->r[3] = LD32((c->r[30] + (uint32_t)1392));
c->r[4] = 0x0u;
{ double v = (double)(float)(c->f[27].d / c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->r[5] = LD32((c->r[30] + (uint32_t)1396));
c->r[3] = c->r[3] & c->r[0];
c->r[0] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802996D0; }
c->f[0].d = c->ps1[0] = 0x1.0400000000000p+6;
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(1))) { goto L_802996D0; }
c->f[3].u = c->f[0].u;
L_802996D0:
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)116;
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[27].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d * c->f[27].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)104); STF32(ea, c->f[2].d); } 
c->r[5] = c->r[1] + (uint32_t)104;
c->r[6] = c->r[30] + (uint32_t)320;
{ uint32_t ea = (c->r[1] + (uint32_t)108); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[0].d); } 
c->lr = 0x8029970Cu; fn_802A2900(c);
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[30] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)116;
{ uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[5] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[30] + (uint32_t)576); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = c->r[31]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)572); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
c->lr = 0x8029974Cu; fn_800AA504(c);
{ uint32_t ea = (c->r[30] + (uint32_t)716); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)116); psq_load(c, ea, 1, 0, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[25].d, c->f[0].d);
{ uint32_t ea = (c->r[30] + (uint32_t)716); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)724); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)124); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)724); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)728); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)728); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)736); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)736); psq_store(c, ea, 0, 1, 0); } 
if ((!CRB(1))) { goto L_802998BC; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(-fma(c->f[31].d, c->f[1].d, -c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(-fma(c->f[31].d, c->f[4].d, -c->f[2].d)); c->f[2].d = v; c->ps1[2] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(-fma(c->f[31].d, c->f[3].d, -c->f[0].d)); c->f[3].d = v; c->ps1[3] = v;  }
c->lr = 0x802997C8u; fn_802A20CC(c);
{ double v = (double)(float)(c->f[25].d * c->f[27].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)932); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[30];
c->r[4] = c->r[1] + (uint32_t)116;
c->r[5] = c->r[30] + (uint32_t)560;
c->r[6] = c->r[1] + (uint32_t)44;
c->r[7] = c->r[1] + (uint32_t)68;
c->lr = 0x802997E8u; fn_8029938C(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)44;
c->r[6] = c->r[1] + (uint32_t)116;
c->lr = 0x802997FCu; fn_802A2190(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)104;
c->r[5] = c->r[1] + (uint32_t)116;
c->r[6] = c->r[30] + (uint32_t)320;
c->lr = 0x80299810u; fn_802A2900(c);
{ uint32_t ea = (c->r[30] + (uint32_t)932); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[4] = c->r[30] + (uint32_t)608;
{ uint32_t ea = (c->r[1] + (uint32_t)104); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)108); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[2].d / c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d / c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
c->lr = 0x80299838u; fn_802A20DC(c);
c->f[30].d = c->ps1[30] = 0x1.028f5c0000000p+0;
c->r[4] = c->r[30] + (uint32_t)740;
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)560); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)564); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)568); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[4].d / c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d / c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
c->lr = 0x80299884u; fn_802A20DC(c);
c->f[29].d = c->ps1[29] = 0x1.028f5c0000000p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)740); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)748); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.147ae20000000p+1;
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)740); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)748); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1008); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3] = LD32((c->r[30] + (uint32_t)236));
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802998BCu; fn_802A3AF4(c);
L_802998BC:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)704;
c->r[5] = c->r[30] + (uint32_t)740;
c->r[6] = c->r[30] + (uint32_t)320;
c->lr = 0x802998D0u; fn_802A2900(c);
L_802998D0:
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)240); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)224); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)208); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[26].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 25, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[25].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)260));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)256;
RET();
}
static void fn_8029AB44(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-256); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)260), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)240); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)224); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)208); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)192); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 26, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[25].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 25, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[30] = c->r[4];
c->r[29] = c->r[3];
{ uint32_t ea = (c->r[30] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[30];
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)116); psq_store(c, ea, 1, 0, 0); } 
c->r[31] = LD8((c->r[29] + (uint32_t)1459));
{ uint32_t ea = (c->r[1] + (uint32_t)124); STF32(ea, c->f[0].d); } 
c->lr = 0x8029ABB0u; fn_801F7F78(c);
c->r[4] = (uint32_t)((int32_t)c->r[31] * 12);
c->r[6]=p32(GetGeoObjMgr());
c->r[0] = ROTL(c->r[31], 2) & 0xFFFFFFFCu;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
;
{ uint32_t ea = (c->r[1] + (uint32_t)124); psq_load(c, ea, 3, 1, 0); }
c->r[5] = c->r[4] + (uint32_t)712;
{ uint32_t x = c->r[6], y = c->r[0], r = x + y; c->r[4] = r; }
{ uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
{ uint32_t ea = (c->r[4] + (uint32_t)680); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)104); STF32(ea, c->f[0].d); } 
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)108); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)572); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)116); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[2].d), v1 = (double)(float)(c->ps1[1] - c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)580); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ double v0 = (double)(float)(fma(c->f[27].d, c->f[27].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[27], c->ps1[27], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8029AC8C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8029AC50; }
c->f[30].u = c->f[4].u;
goto L_8029AC74;
L_8029AC50:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_8029AC74:
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_store(c, ea, 0, 1, 0); } 
L_8029AC8C:
c->r[3] = c->r[29] + (uint32_t)776;
c->r[4] = c->r[1] + (uint32_t)92;
c->r[5] = c->r[1] + (uint32_t)68;
c->lr = 0x8029AC9Cu; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)68;
c->lr = 0x8029ACA4u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[29] + (uint32_t)780); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)96); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[29] + (uint32_t)776); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x8029ACCCu; fn_80026AE0(c);
c->f[1].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->f[0].d = c->ps1[0] = 0x1.0bf24e0000000p-1;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8029ACF4; }
c->r[4] = LD32((c->r[29] + (uint32_t)1392));
c->r[0] = 0x8000000u;
c->r[0] = c->r[4] | c->r[0];
ST32((c->r[29] + (uint32_t)1392), c->r[0]); 
goto L_8029AD18;
L_8029ACF4:
c->r[3] = 0xF8000000u;
c->r[5] = LD32((c->r[29] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)-1;
c->r[4] = LD32((c->r[29] + (uint32_t)1396));
c->r[0] = c->r[5] & c->r[0];
c->r[3] = 0xFFFFFFFFu;
ST32((c->r[29] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[4] & c->r[3];
ST32((c->r[29] + (uint32_t)1396), c->r[0]); 
L_8029AD18:
{ uint32_t ea = (c->r[1] + (uint32_t)104); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = 0x100000u;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[3] = 0x2u;
{ uint32_t ea = (c->r[29] + (uint32_t)668); STF32(ea, c->f[1].d); } 
c->r[0] = 0x0u;
{ uint32_t ea = (c->r[1] + (uint32_t)108); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)672); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)672); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)676); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[29] + (uint32_t)1396));
c->r[6] = LD32((c->r[29] + (uint32_t)1392));
c->r[4] = c->r[4] & c->r[3];
c->r[3] = c->r[6] & c->r[5];
c->r[3] = c->r[3] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029AEF8; }
c->r[3] = c->r[1] + (uint32_t)104;
c->lr = 0x8029AD6Cu; fn_800AA4A0(c);
c->f[27].u = c->f[1].u;
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+4;
c->cr[0] = FCMP(c->f[27].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029ADFC; }
c->r[4] = LD8((c->r[29] + (uint32_t)1459));
c->r[5] = c->r[29] + (uint32_t)572;
c->r[3] = 0x6u;
c->r[6] = 0x0u;
c->lr = 0x8029AD90u; fn_8022C340(c);
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+5;
c->cr[0] = FCMP(c->f[27].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029ADB4; }
c->r[3] = LD32((c->r[29] + (uint32_t)236));
c->r[4] = 0xAu;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
c->lr = 0x8029ADB0u; fn_802A8B14(c);
goto L_8029AE20;
L_8029ADB4:
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+4;
c->cr[0] = FCMP(c->f[27].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029ADD8; }
c->r[3] = LD32((c->r[29] + (uint32_t)236));
c->r[4] = 0x8u;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
c->lr = 0x8029ADD4u; fn_802A8B14(c);
goto L_8029AE20;
L_8029ADD8:
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+4;
c->cr[0] = FCMP(c->f[27].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029AE20; }
c->r[3] = LD32((c->r[29] + (uint32_t)236));
c->r[4] = 0x5u;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
c->lr = 0x8029ADF8u; fn_802A8B14(c);
goto L_8029AE20;
L_8029ADFC:
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
c->cr[0] = FCMP(c->f[27].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_8029AE20; }
c->r[3] = LD32((c->r[29] + (uint32_t)236));
c->r[4] = 0x3u;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
c->lr = 0x8029AE20u; fn_802A8B14(c);
L_8029AE20:
{ uint32_t ea = (c->r[1] + (uint32_t)104); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)56;
{ uint32_t ea = (c->r[1] + (uint32_t)108); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[5] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
c->f[26].d = c->ps1[26] = 0x1.0000000000000p+1;
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[3].d / c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); } 
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[26].d), v1 = (double)(float)(c->ps1[1] * c->f[26].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[0].d * c->f[26].d), v1 = (double)(float)(c->ps1[0] * c->f[26].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)572); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d - c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
c->lr = 0x8029AEB8u; fn_800AA504(c);
{ uint32_t ea = (c->r[29] + (uint32_t)716); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)716); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)724); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)724); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)728); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)728); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)736); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)736); psq_store(c, ea, 0, 1, 0); } 
L_8029AEF8:
{ uint32_t ea = (c->r[1] + (uint32_t)104); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = 0x4000000u;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[5] = 0x100000u;
{ uint32_t ea = (c->r[29] + (uint32_t)668); STF32(ea, c->f[1].d); } 
c->r[3] = 0x2u;
c->r[0] = 0x0u;
{ uint32_t ea = (c->r[29] + (uint32_t)672); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)676); STF32(ea, c->f[0].d); } 
c->r[7] = LD32((c->r[29] + (uint32_t)1392));
c->r[4] = c->r[7] | c->r[4];
ST32((c->r[29] + (uint32_t)1392), c->r[4]); 
c->r[4] = LD32((c->r[29] + (uint32_t)1396));
c->r[6] = LD32((c->r[29] + (uint32_t)1392));
c->r[4] = c->r[4] & c->r[3];
c->r[3] = c->r[6] & c->r[5];
c->r[3] = c->r[3] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029B0B4; }
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
c->cr[0] = FCMP(c->f[25].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029AFC4; }
c->r[0]=p32(GetKartCtrl());
c->r[28] = ROTL(c->r[31], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[0], y = c->r[28], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->r[0] = LD8((c->r[3] + (uint32_t)8));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_8029AFC4; }
c->r[3] = c->r[30];
c->r[31] = LD32((c->r[29] + (uint32_t)236));
;
;
;
c->r[3]=p<GeographyObj>(c->r[3])->getMotorType();
c->r[4] = c->r[3];
c->r[3] = c->r[31];
c->lr = 0x8029AF98u; fn_802A8AAC(c);
c->r[3] = c->r[30];
c->r[0]=p32(GetKartCtrl());
;
{ uint32_t x = c->r[0], y = c->r[28], r = x + y; c->r[4] = r; }
;
c->r[30] = LD32((c->r[4] + (uint32_t)416));
;
c->r[3]=p<GeographyObj>(c->r[3])->getSoundID();
c->r[4] = c->r[3];
c->r[3] = c->r[30];
c->lr = 0x8029AFC4u; fn_802BDACC(c);
L_8029AFC4:
c->r[3] = c->r[1] + (uint32_t)104;
c->lr = 0x8029AFCCu; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)104); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)80;
{ uint32_t ea = (c->r[1] + (uint32_t)108); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[5] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[0].d); } 
c->f[28].d = c->ps1[28] = 0x1.0000000000000p+1;
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[3].d / c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[1].d); } 
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)572); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d - c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
c->lr = 0x8029B064u; fn_800AA504(c);
{ uint32_t ea = (c->r[29] + (uint32_t)716); psq_load(c, ea, 1, 0, 0); }
c->r[0] = 0x4000000u;
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)716); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)724); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)724); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)728); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)728); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)736); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)736); psq_store(c, ea, 0, 1, 0); } 
c->r[4] = LD32((c->r[29] + (uint32_t)1392));
c->r[0] = c->r[4] | c->r[0];
ST32((c->r[29] + (uint32_t)1392), c->r[0]); 
L_8029B0B4:
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)240); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)224); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)208); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[26].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 25, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[25].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
c->r[0] = LD32((c->r[1] + (uint32_t)260));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)256;
RET();
}
static void fn_8029B1DC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[26]); ST32(ea + 4, c->r[27]); ST32(ea + 8, c->r[28]); ST32(ea + 12, c->r[29]); ST32(ea + 16, c->r[30]); ST32(ea + 20, c->r[31]); } 
c->r[31] = c->r[3];
c->r[3] = 0xF4000000u;
c->r[0] = c->r[3] + (uint32_t)-1;
c->r[3] = 0xFFFFFFFFu;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[28] = LD8((c->r[31] + (uint32_t)1459));
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = c->r[5] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[4] & c->r[3];
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[3] = LD32((c->r[31] + (uint32_t)200));
c->lr = 0x8029B220u; fn_802C5CE8(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029BBDC; }
c->r[3] = (uint32_t)((int32_t)c->r[28] * 80);
c->r[0]=p32(GetGeoObjMgr());
c->r[29] = c->r[3] + (uint32_t)40;
{auto gm=GetGeoObjMgr();if(!gm)return;c->r[29]=p32(gm->getKartReactHitObjectList(c->r[28]));}
c->r[30] = LD32((c->r[29] + (uint32_t)40));
c->cr[0] = CMPU(c->r[30], 0x0u);
if ((CRB(2))) { goto L_8029B250; }
c->r[3] = LD32((c->r[31] + (uint32_t)188));
c->lr = 0x8029B24Cu; fn_802C2CC4(c);
goto L_8029BB88;
L_8029B250:
c->r[30] = LD32((c->r[29] + (uint32_t)36));
c->cr[0] = CMPU(c->r[30], 0x0u);
if ((CRB(2))) { goto L_8029B324; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40000u;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029B288; }
goto L_8029B30C;
L_8029B288:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[26] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)416));
c->r[0] = LD8((c->r[4] + (uint32_t)8));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_8029B2B0; }
c->r[5] = 0x1u;
goto L_8029B30C;
L_8029B2B0:
c->r[0] = 0x1u;
c->r[3] = c->r[30];
ST8((c->r[4] + (uint32_t)8), c->r[0]); 
;
c->r[27] = LD32((c->r[31] + (uint32_t)236));
;
;
c->r[3]=p<GeographyObj>(c->r[3])->getMotorType();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029B2DCu; fn_802A8AAC(c);
c->r[0]=p32(GetKartCtrl());
c->r[3] = 0x10000u;
c->r[4] = c->r[3] + (uint32_t)90;
{ uint32_t x = c->r[0], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029B2F4u; fn_802BD9F0(c);
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[31] + (uint32_t)572;
c->r[3] = 0x12u;
c->r[6] = 0x0u;
c->lr = 0x8029B308u; fn_8022C340(c);
c->r[5] = 0x1u;
L_8029B30C:
c->r[0] = c->r[5] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029BB88; }
c->r[3] = LD32((c->r[31] + (uint32_t)220));
c->r[4] = 0x0u;
c->lr = 0x8029B320u; fn_802C8C04(c);
goto L_8029BB88;
L_8029B324:
c->r[30] = LD32((c->r[29] + (uint32_t)56));
c->cr[0] = CMPU(c->r[30], 0x0u);
if ((CRB(2))) { goto L_8029B3F4; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40000u;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029B35C; }
goto L_8029B3E0;
L_8029B35C:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[26] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)416));
c->r[0] = LD8((c->r[4] + (uint32_t)8));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_8029B384; }
c->r[5] = 0x1u;
goto L_8029B3E0;
L_8029B384:
c->r[0] = 0x1u;
c->r[3] = c->r[30];
ST8((c->r[4] + (uint32_t)8), c->r[0]); 
;
c->r[27] = LD32((c->r[31] + (uint32_t)236));
;
;
c->r[3]=p<GeographyObj>(c->r[3])->getMotorType();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029B3B0u; fn_802A8AAC(c);
c->r[0]=p32(GetKartCtrl());
c->r[3] = 0x10000u;
c->r[4] = c->r[3] + (uint32_t)90;
{ uint32_t x = c->r[0], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029B3C8u; fn_802BD9F0(c);
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[31] + (uint32_t)572;
c->r[3] = 0x12u;
c->r[6] = 0x0u;
c->lr = 0x8029B3DCu; fn_8022C340(c);
c->r[5] = 0x1u;
L_8029B3E0:
c->r[0] = c->r[5] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029BB88; }
c->r[3] = LD32((c->r[31] + (uint32_t)192));
c->lr = 0x8029B3F0u; fn_802C5228(c);
goto L_8029BB88;
L_8029B3F4:
c->r[30] = LD32((c->r[29] + (uint32_t)76));
c->cr[0] = CMPU(c->r[30], 0x0u);
if ((CRB(2))) { goto L_8029B4C4; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40000u;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029B42C; }
goto L_8029B4B0;
L_8029B42C:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[26] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)416));
c->r[0] = LD8((c->r[4] + (uint32_t)8));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_8029B454; }
c->r[5] = 0x1u;
goto L_8029B4B0;
L_8029B454:
c->r[0] = 0x1u;
c->r[3] = c->r[30];
ST8((c->r[4] + (uint32_t)8), c->r[0]); 
;
c->r[27] = LD32((c->r[31] + (uint32_t)236));
;
;
c->r[3]=p<GeographyObj>(c->r[3])->getMotorType();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029B480u; fn_802A8AAC(c);
c->r[0]=p32(GetKartCtrl());
c->r[3] = 0x10000u;
c->r[4] = c->r[3] + (uint32_t)90;
{ uint32_t x = c->r[0], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029B498u; fn_802BD9F0(c);
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[31] + (uint32_t)572;
c->r[3] = 0x12u;
c->r[6] = 0x0u;
c->lr = 0x8029B4ACu; fn_8022C340(c);
c->r[5] = 0x1u;
L_8029B4B0:
c->r[0] = c->r[5] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029BB88; }
c->r[3] = LD32((c->r[31] + (uint32_t)220));
c->lr = 0x8029B4C0u; fn_802C9E34(c);
goto L_8029BB88;
L_8029B4C4:
c->r[30] = LD32((c->r[29] + (uint32_t)44));
c->cr[0] = CMPU(c->r[30], 0x0u);
if ((CRB(2))) { goto L_8029B5E8; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40000u;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029B4FC; }
goto L_8029B580;
L_8029B4FC:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[26] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)416));
c->r[0] = LD8((c->r[4] + (uint32_t)8));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_8029B524; }
c->r[5] = 0x1u;
goto L_8029B580;
L_8029B524:
c->r[0] = 0x1u;
c->r[3] = c->r[30];
ST8((c->r[4] + (uint32_t)8), c->r[0]); 
;
c->r[27] = LD32((c->r[31] + (uint32_t)236));
;
;
c->r[3]=p<GeographyObj>(c->r[3])->getMotorType();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029B550u; fn_802A8AAC(c);
c->r[0]=p32(GetKartCtrl());
c->r[3] = 0x10000u;
c->r[4] = c->r[3] + (uint32_t)90;
{ uint32_t x = c->r[0], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029B568u; fn_802BD9F0(c);
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[31] + (uint32_t)572;
c->r[3] = 0x12u;
c->r[6] = 0x0u;
c->lr = 0x8029B57Cu; fn_8022C340(c);
c->r[5] = 0x1u;
L_8029B580:
c->r[0] = c->r[5] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029BB88; }
c->r[3] = c->r[30];
c->r[4]=p32(GetKartCtrl());
;
c->r[0] = ROTL(c->r[28], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
;
c->r[27] = LD32((c->r[4] + (uint32_t)416));
;
c->r[3]=p<GeographyObj>(c->r[3])->getSoundID();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029B5B8u; fn_802BDACC(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[28];
c->lr = 0x8029B5C4u; fn_802B1E60(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029B5DC; }
c->r[3] = c->r[31];
c->r[4] = c->r[30];
c->lr = 0x8029B5D8u; fn_8029AB44(c);
goto L_8029BB88;
L_8029B5DC:
c->r[3] = LD32((c->r[31] + (uint32_t)192));
c->lr = 0x8029B5E4u; fn_802C46A0(c);
goto L_8029BB88;
L_8029B5E8:
c->r[30] = LD32((c->r[29] + (uint32_t)72));
c->cr[0] = CMPU(c->r[30], 0x0u);
if ((CRB(2))) { goto L_8029B70C; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40000u;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029B620; }
goto L_8029B6A4;
L_8029B620:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[26] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)416));
c->r[0] = LD8((c->r[4] + (uint32_t)8));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_8029B648; }
c->r[5] = 0x1u;
goto L_8029B6A4;
L_8029B648:
c->r[0] = 0x1u;
c->r[3] = c->r[30];
ST8((c->r[4] + (uint32_t)8), c->r[0]); 
;
c->r[27] = LD32((c->r[31] + (uint32_t)236));
;
;
c->r[3]=p<GeographyObj>(c->r[3])->getMotorType();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029B674u; fn_802A8AAC(c);
c->r[0]=p32(GetKartCtrl());
c->r[3] = 0x10000u;
c->r[4] = c->r[3] + (uint32_t)90;
{ uint32_t x = c->r[0], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029B68Cu; fn_802BD9F0(c);
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[31] + (uint32_t)572;
c->r[3] = 0x12u;
c->r[6] = 0x0u;
c->lr = 0x8029B6A0u; fn_8022C340(c);
c->r[5] = 0x1u;
L_8029B6A4:
c->r[0] = c->r[5] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029BB88; }
c->r[3] = c->r[30];
c->r[4]=p32(GetKartCtrl());
;
c->r[0] = ROTL(c->r[28], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
;
c->r[27] = LD32((c->r[4] + (uint32_t)416));
;
c->r[3]=p<GeographyObj>(c->r[3])->getSoundID();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029B6DCu; fn_802BDACC(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[28];
c->lr = 0x8029B6E8u; fn_802B1E60(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029B700; }
c->r[3] = c->r[31];
c->r[4] = c->r[30];
c->lr = 0x8029B6FCu; fn_8029AB44(c);
goto L_8029BB88;
L_8029B700:
c->r[3] = LD32((c->r[31] + (uint32_t)192));
c->lr = 0x8029B708u; fn_802C4AAC(c);
goto L_8029BB88;
L_8029B70C:
c->r[30] = LD32((c->r[29] + (uint32_t)60));
c->cr[0] = CMPU(c->r[30], 0x0u);
if ((CRB(2))) { goto L_8029B830; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40000u;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029B744; }
goto L_8029B7C8;
L_8029B744:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[26] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)416));
c->r[0] = LD8((c->r[4] + (uint32_t)8));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_8029B76C; }
c->r[5] = 0x1u;
goto L_8029B7C8;
L_8029B76C:
c->r[0] = 0x1u;
c->r[3] = c->r[30];
ST8((c->r[4] + (uint32_t)8), c->r[0]); 
;
c->r[27] = LD32((c->r[31] + (uint32_t)236));
;
;
c->r[3]=p<GeographyObj>(c->r[3])->getMotorType();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029B798u; fn_802A8AAC(c);
c->r[0]=p32(GetKartCtrl());
c->r[3] = 0x10000u;
c->r[4] = c->r[3] + (uint32_t)90;
{ uint32_t x = c->r[0], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029B7B0u; fn_802BD9F0(c);
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[31] + (uint32_t)572;
c->r[3] = 0x12u;
c->r[6] = 0x0u;
c->lr = 0x8029B7C4u; fn_8022C340(c);
c->r[5] = 0x1u;
L_8029B7C8:
c->r[0] = c->r[5] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029BB88; }
c->r[3] = c->r[30];
c->r[4]=p32(GetKartCtrl());
;
c->r[0] = ROTL(c->r[28], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
;
c->r[27] = LD32((c->r[4] + (uint32_t)416));
;
c->r[3]=p<GeographyObj>(c->r[3])->getSoundID();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029B800u; fn_802BDACC(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[28];
c->lr = 0x8029B80Cu; fn_802B1E60(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029B824; }
c->r[3] = c->r[31];
c->r[4] = c->r[30];
c->lr = 0x8029B820u; fn_8029AB44(c);
goto L_8029BB88;
L_8029B824:
c->r[3] = LD32((c->r[31] + (uint32_t)192));
c->lr = 0x8029B82Cu; fn_802C4E08(c);
goto L_8029BB88;
L_8029B830:
c->r[30] = LD32((c->r[29] + (uint32_t)52));
c->cr[0] = CMPU(c->r[30], 0x0u);
if ((CRB(2))) { goto L_8029B904; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40000u;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029B868; }
goto L_8029B8EC;
L_8029B868:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[26] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)416));
c->r[0] = LD8((c->r[4] + (uint32_t)8));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_8029B890; }
c->r[5] = 0x1u;
goto L_8029B8EC;
L_8029B890:
c->r[0] = 0x1u;
c->r[3] = c->r[30];
ST8((c->r[4] + (uint32_t)8), c->r[0]); 
;
c->r[27] = LD32((c->r[31] + (uint32_t)236));
;
;
c->r[3]=p<GeographyObj>(c->r[3])->getMotorType();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029B8BCu; fn_802A8AAC(c);
c->r[0]=p32(GetKartCtrl());
c->r[3] = 0x10000u;
c->r[4] = c->r[3] + (uint32_t)90;
{ uint32_t x = c->r[0], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029B8D4u; fn_802BD9F0(c);
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[31] + (uint32_t)572;
c->r[3] = 0x12u;
c->r[6] = 0x0u;
c->lr = 0x8029B8E8u; fn_8022C340(c);
c->r[5] = 0x1u;
L_8029B8EC:
c->r[0] = c->r[5] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029BB88; }
c->r[3] = LD32((c->r[31] + (uint32_t)220));
c->r[4] = 0x0u;
c->lr = 0x8029B900u; fn_802C9D48(c);
goto L_8029BB88;
L_8029B904:
c->r[30] = LD32((c->r[29] + (uint32_t)16));
c->cr[0] = CMPU(c->r[30], 0x0u);
if ((CRB(2))) { goto L_8029BA48; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40000u;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029B93C; }
goto L_8029B9C0;
L_8029B93C:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[26] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)416));
c->r[0] = LD8((c->r[4] + (uint32_t)8));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_8029B964; }
c->r[5] = 0x1u;
goto L_8029B9C0;
L_8029B964:
c->r[0] = 0x1u;
c->r[3] = c->r[30];
ST8((c->r[4] + (uint32_t)8), c->r[0]); 
;
c->r[27] = LD32((c->r[31] + (uint32_t)236));
;
;
c->r[3]=p<GeographyObj>(c->r[3])->getMotorType();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029B990u; fn_802A8AAC(c);
c->r[0]=p32(GetKartCtrl());
c->r[3] = 0x10000u;
c->r[4] = c->r[3] + (uint32_t)90;
{ uint32_t x = c->r[0], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029B9A8u; fn_802BD9F0(c);
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[31] + (uint32_t)572;
c->r[3] = 0x12u;
c->r[6] = 0x0u;
c->lr = 0x8029B9BCu; fn_8022C340(c);
c->r[5] = 0x1u;
L_8029B9C0:
c->r[0] = c->r[5] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029BB88; }
c->r[3] = c->r[30];
c->r[4]=p32(GetKartCtrl());
;
c->r[0] = ROTL(c->r[28], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
;
c->r[27] = LD32((c->r[4] + (uint32_t)416));
;
c->r[3]=p<GeographyObj>(c->r[3])->getSoundID();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029B9F8u; fn_802BDACC(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[28];
c->lr = 0x8029BA04u; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+6;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8029BA28; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[28];
c->lr = 0x8029BA20u; fn_802B1E60(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029BA38; }
L_8029BA28:
c->r[3] = c->r[31];
c->r[4] = c->r[30];
c->lr = 0x8029BA34u; fn_8029AB44(c);
goto L_8029BB88;
L_8029BA38:
c->r[3] = LD32((c->r[31] + (uint32_t)220));
c->r[4] = 0x0u;
c->lr = 0x8029BA44u; fn_802C96D4(c);
goto L_8029BB88;
L_8029BA48:
c->r[30] = LD32((c->r[29] + (uint32_t)12));
c->cr[0] = CMPU(c->r[30], 0x0u);
if ((CRB(2))) { goto L_8029BB88; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40000u;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029BA80; }
goto L_8029BB04;
L_8029BA80:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[26] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)416));
c->r[0] = LD8((c->r[4] + (uint32_t)8));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_8029BAA8; }
c->r[5] = 0x1u;
goto L_8029BB04;
L_8029BAA8:
c->r[0] = 0x1u;
c->r[3] = c->r[30];
ST8((c->r[4] + (uint32_t)8), c->r[0]); 
;
c->r[27] = LD32((c->r[31] + (uint32_t)236));
;
;
c->r[3]=p<GeographyObj>(c->r[3])->getMotorType();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029BAD4u; fn_802A8AAC(c);
c->r[0]=p32(GetKartCtrl());
c->r[3] = 0x10000u;
c->r[4] = c->r[3] + (uint32_t)90;
{ uint32_t x = c->r[0], y = c->r[26], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029BAECu; fn_802BD9F0(c);
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[31] + (uint32_t)572;
c->r[3] = 0x12u;
c->r[6] = 0x0u;
c->lr = 0x8029BB00u; fn_8022C340(c);
c->r[5] = 0x1u;
L_8029BB04:
c->r[0] = c->r[5] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029BB88; }
c->r[3] = c->r[30];
c->r[4]=p32(GetKartCtrl());
;
c->r[0] = ROTL(c->r[28], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
;
c->r[27] = LD32((c->r[4] + (uint32_t)416));
;
c->r[3]=p<GeographyObj>(c->r[3])->getSoundID();
c->r[4] = c->r[3];
c->r[3] = c->r[27];
c->lr = 0x8029BB3Cu; fn_802BDACC(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[28];
c->lr = 0x8029BB48u; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+6;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8029BB6C; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[28];
c->lr = 0x8029BB64u; fn_802B1E60(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029BB7C; }
L_8029BB6C:
c->r[3] = c->r[31];
c->r[4] = c->r[30];
c->lr = 0x8029BB78u; fn_8029AB44(c);
goto L_8029BB88;
L_8029BB7C:
c->r[3] = LD32((c->r[31] + (uint32_t)220));
c->r[4] = 0x0u;
c->lr = 0x8029BB88u; fn_802C99F8(c);
L_8029BB88:
c->r[4] = LD32((c->r[29] + (uint32_t)60));
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((!CRB(2))) { goto L_8029BBC4; }
c->r[0] = LD32((c->r[29] + (uint32_t)4));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_8029BBC4; }
c->cr[0] = CMPU(c->r[30], 0x0u);
if ((!CRB(2))) { goto L_8029BBDC; }
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[28], 2) & 0xFFFFFFFCu;
c->r[4] = 0x0u;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
ST8((c->r[3] + (uint32_t)8), c->r[4]); 
goto L_8029BBDC;
L_8029BBC4:
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_8029BBD0; }
goto L_8029BBD4;
L_8029BBD0:
c->r[4] = LD32((c->r[29] + (uint32_t)4));
L_8029BBD4:
c->r[3] = c->r[31];
c->lr = 0x8029BBDCu; fn_8029AB44(c);
L_8029BBDC:
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[26] = LD32(ea + 0); c->r[27] = LD32(ea + 4); c->r[28] = LD32(ea + 8); c->r[29] = LD32(ea + 12); c->r[30] = LD32(ea + 16); c->r[31] = LD32(ea + 20); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_8029BBF0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->r[4] = 0x2u;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
c->r[5] = c->r[1] + (uint32_t)20;
ST32((c->r[1] + (uint32_t)44), c->r[31]); 
c->r[31] = c->r[3];
{ uint32_t ea = (c->r[3] + (uint32_t)364); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[31] + (uint32_t)160;
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[2].d); } 
c->lr = 0x8029BC2Cu; fn_80189DB8(c);
c->r[0] = LD32((c->r[31] + (uint32_t)172));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_8029BCA8; }
c->r[3] = LD32((c->r[31] + (uint32_t)200));
c->lr = 0x8029BC40u; fn_802C5CE8(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029BC4C; }
goto L_8029BCA8;
L_8029BC4C:
c->r[3] = c->r[31] + (uint32_t)160;
c->r[4] = c->r[1] + (uint32_t)20;
c->lr = 0x8029BC58u; fn_80189F0C(c);
c->r[3] = c->r[31] + (uint32_t)160;
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x8029BC64u; fn_80189F0C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.6800000000000p+7;
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ double v = (double)(float)(c->f[2].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8029BCA8; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((CRB(0))) { goto L_8029BCA8; }
c->f[0].d = c->ps1[0] = -0x1.8000000000000p+1;
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)724); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)720); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)716); STF32(ea, c->f[1].d); } 
L_8029BCA8:
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->r[31] = LD32((c->r[1] + (uint32_t)44));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_8029BCBC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-144); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)148), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 29, 0, 0); } 
ST32((c->r[1] + (uint32_t)92), c->r[31]); 
c->f[31].u = c->f[3].u;
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->r[5] = c->r[4];
c->r[31] = c->r[3];
c->r[4] = c->r[1] + (uint32_t)44;
{ double v = (double)(float)(c->f[2].d * c->f[31].d); c->f[2].d = v; c->ps1[2] = v;  }
c->r[6] = c->r[31] + (uint32_t)320;
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[31].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[31].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)680); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)684); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)688); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1028); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)932); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)1024); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->lr = 0x8029BD58u; fn_802A2964(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[31] + (uint32_t)608;
c->r[6] = c->r[31] + (uint32_t)320;
c->lr = 0x8029BD6Cu; fn_802A2964(c);
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(fma(c->f[1].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v = (double)(float)(c->f[29].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[30].d, c->f[31].d, -c->f[1].d)); c->f[3].d = v; c->ps1[3] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((CRB(0))) { goto L_8029BE60; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[4] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[1] + (uint32_t)56;
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[6] = c->r[31] + (uint32_t)320;
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
c->lr = 0x8029BDECu; fn_802A2900(c);
{ uint32_t ea = (c->r[31] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[31] + (uint32_t)572); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[5] = c->r[1] + (uint32_t)8;
{ double v = (double)(float)(c->f[3].d - c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
c->lr = 0x8029BE20u; fn_800AA504(c);
{ uint32_t ea = (c->r[31] + (uint32_t)716); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)716); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)724); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)724); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)728); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)728); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)736); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)736); psq_store(c, ea, 0, 1, 0); } 
L_8029BE60:
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[29].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)148));
c->r[31] = LD32((c->r[1] + (uint32_t)92));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)144;
RET();
}
static void fn_8029BE8C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-416); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)420), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)400); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)408); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)368); ST32(ea + 0, c->r[24]); ST32(ea + 4, c->r[25]); ST32(ea + 8, c->r[26]); ST32(ea + 12, c->r[27]); ST32(ea + 16, c->r[28]); ST32(ea + 20, c->r[29]); ST32(ea + 24, c->r[30]); ST32(ea + 28, c->r[31]); } 
c->r[26] = c->r[3];
c->r[3] = c->r[1] + (uint32_t)260;
c->r[4] = 0x0u;
c->lr = 0x8029BEB4u; fn_8017EA48(c);
c->r[30] = 0x0u;
c->r[29] = 0x0u;
c->r[28] = 0x0u;
c->r[27] = 0x0u;
c->r[25] = 0x0u;
c->r[24] = 0x0u;
L_8029BECC:
c->cr[0] = CMPS((int32_t)c->r[27], 4);
if ((CRB(0))) { goto L_8029BF20; }
c->r[5] = LD32((c->r[26] + (uint32_t)1448));
;
;
c->r[0] = c->r[25] + (uint32_t)4;
c->r[5] = ROTL(c->r[5], 2) & 0xFFFFFFFCu;
c->r[4]=p32(TireOpData);
c->r[4] = LD32((c->r[4] + c->r[5]));
c->r[3]=p32(CubeParamsData);
c->r[3] = LD32((c->r[3] + c->r[5]));
{ uint32_t x = c->r[4], y = c->r[24], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[4] + (uint32_t)-192); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)-196); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)-188); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[3] + c->r[0]); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[3].d); } 
goto L_8029BF68;
L_8029BF20:
c->r[5] = LD32((c->r[26] + (uint32_t)1448));
;
;
c->r[0] = c->r[25] + (uint32_t)4;
c->r[5] = ROTL(c->r[5], 2) & 0xFFFFFFFCu;
c->r[4]=p32(TireOpData);
c->r[4] = LD32((c->r[4] + c->r[5]));
c->r[3]=p32(CubeParamsData);
c->r[3] = LD32((c->r[3] + c->r[5]));
{ uint32_t x = c->r[4], y = c->r[24], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[4] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)20); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[3] + c->r[0]); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[3].d); } 
L_8029BF68:
c->r[3] = c->r[26] + (uint32_t)416;
c->r[4] = c->r[1] + (uint32_t)44;
c->r[5] = c->r[1] + (uint32_t)56;
c->lr = 0x8029BF78u; fn_800AA04C(c);
{ uint32_t x = c->r[26], y = c->r[25], r = x + y; c->r[31] = r; }
c->r[3] = c->r[1] + (uint32_t)260;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[31] + (uint32_t)464;
c->lr = 0x8029BF8Cu; fn_8017EB5C(c);
c->r[0] = LD32((c->r[1] + (uint32_t)336));
c->cr[0] = CMPS((int32_t)c->r[0], 18);
if ((CRB(2))) { goto L_8029C12C; }
if ((!CRB(0))) { goto L_8029BFA4; }
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_8029C12C; }
L_8029BFA4:
c->cr[0] = CMPS((int32_t)c->r[0], 10);
if ((CRB(2))) { goto L_8029C12C; }
{
 // B131 corner projection. J130 ARM keeps 13 scratch widenings,
 // forwards normal bits unchanged and widens height separately.
 const unsigned g=c->r[1]+260;
 auto widen=[](float x) __attribute__((always_inline)) {
    double wide;
    __asm__ volatile("vcvt.f64.f32 %P0,%1":"=w"(wide):"t"(x));
 };
 widen(LDF32(g+12));
 widen(LDF32(g+16));
 widen(LDF32(g+20));
 widen(LDF32(g+24));
 widen(LDF32(g+40));
 widen(LDF32(g+44));
 widen(LDF32(g+48));
 widen(LDF32(g+52));
 widen(LDF32(g+56));
 widen(LDF32(g+60));
 widen(LDF32(g+64));
 widen(LDF32(g+68));
 widen(LDF32(g+72));
 __builtin_memcpy(p<void>(c->r[1]+32),p<void>(g+40),12);
 c->f[31].d=LDF32(g+88);
}
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v = (double)(float)(c->f[31].d - c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_8029C114; }
c->r[3] = 0x10000u;
c->r[4] = LD32((c->r[26] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[6] = LD32((c->r[26] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)-32768;
c->r[0] = c->r[6] & c->r[0];
c->r[4] = c->r[4] & c->r[5];
c->r[3] = c->r[0] ^ c->r[5];
c->r[0] = c->r[4] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029C0C8; }
{ uint32_t ea = (c->r[26] + (uint32_t)1072); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[26];
c->f[2].d = c->ps1[2] = 0x1.47ae140000000p-7;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x8029C0C0u; fn_80299570(c);
c->r[28] = 0x1u;
goto L_8029C114;
L_8029C0C8:
c->r[3] = 0x100000u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029C0FC; }
{ uint32_t ea = (c->r[26] + (uint32_t)1072); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[26];
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-4;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x8029C0F8u; fn_80299570(c);
goto L_8029C114;
L_8029C0FC:
{ uint32_t ea = (c->r[26] + (uint32_t)1072); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[26];
{ uint32_t ea = (c->r[26] + (uint32_t)1068); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x8029C114u; fn_80299570(c);
L_8029C114:
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)464); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)468); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)472); STF32(ea, c->f[0].d); } 
L_8029C12C:
c->r[27] = c->r[27] + (uint32_t)1;
c->r[24] = c->r[24] + (uint32_t)52;
c->cr[0] = CMPS((int32_t)c->r[27], 8);
c->r[25] = c->r[25] + (uint32_t)12;
if ((CRB(0))) {  goto L_8029BECC; }
{ uint32_t ea = (c->r[26] + (uint32_t)460); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
;
{ uint32_t ea = (c->r[26] + (uint32_t)444); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[7]=p32(BodyOpData);
{ uint32_t ea = (c->r[26] + (uint32_t)428); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)260;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[26] + (uint32_t)596;
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
c->r[6] = 0x1u;
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[2].d); } 
c->r[0] = LD32((c->r[26] + (uint32_t)1448));
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[7] = LD32((c->r[7] + c->r[0]));
{ uint32_t ea = (c->r[7] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->lr = 0x8029C184u; fn_8017F1FC(c);
c->r[3] = LD32((c->r[26] + (uint32_t)200));
c->lr = 0x8029C18Cu; fn_802C5D80(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029C3E4; }
c->r[12] = LD32((c->r[1] + (uint32_t)260));
c->r[3] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_load(c, ea, 4, 0, 0); }
c->r[4] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)272); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[5] = 0x0u;
{ uint32_t ea = (c->r[1] + (uint32_t)276); psq_load(c, ea, 6, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)284); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
c->r[11] = LD8((c->r[1] + (uint32_t)288));
c->r[10] = LD8((c->r[1] + (uint32_t)289));
c->r[9] = LD32((c->r[1] + (uint32_t)292));
c->r[8] = LD32((c->r[1] + (uint32_t)296));
{ uint32_t ea = (c->r[1] + (uint32_t)300); psq_load(c, ea, 8, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)308); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_load(c, ea, 10, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)320); double v = LDF32(ea); c->f[9].d = v; c->ps1[9] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)324); psq_load(c, ea, 12, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)332); double v = LDF32(ea); c->f[11].d = v; c->ps1[11] = v; }
c->r[7] = LD32((c->r[1] + (uint32_t)336));
c->r[6] = LD32((c->r[1] + (uint32_t)340));
c->r[0] = LD32((c->r[1] + (uint32_t)344));
{ uint32_t ea = (c->r[1] + (uint32_t)348); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)352); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
ST32((c->r[1] + (uint32_t)68), c->r[12]); 
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_store(c, ea, 6, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[5].d); } 
ST8((c->r[1] + (uint32_t)96), c->r[11]); 
ST8((c->r[1] + (uint32_t)97), c->r[10]); 
ST32((c->r[1] + (uint32_t)100), c->r[9]); 
ST32((c->r[1] + (uint32_t)104), c->r[8]); 
{ uint32_t ea = (c->r[1] + (uint32_t)108); psq_store(c, ea, 8, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)116); STF32(ea, c->f[7].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 10, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)128); STF32(ea, c->f[9].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)132); psq_store(c, ea, 12, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)140); STF32(ea, c->f[11].d); } 
ST32((c->r[1] + (uint32_t)144), c->r[7]); 
ST32((c->r[1] + (uint32_t)148), c->r[6]); 
ST32((c->r[1] + (uint32_t)152), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)156); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[26] + (uint32_t)688); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[26] + (uint32_t)684); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[26] + (uint32_t)680); STF32(ea, c->f[0].d); } 
c->lr = 0x8029C254u; fn_801807D4(c);
c->f[31].u = c->f[1].u;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_8029C3E4; }
c->f[3].u = c->f[31].u;
{ uint32_t ea = (c->r[26] + (uint32_t)1036); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[26] + (uint32_t)1032); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[26];
c->r[4] = c->r[1] + (uint32_t)20;
c->r[29] = 0x1u;
c->lr = 0x8029C284u; fn_8029BCBC(c);
{ uint32_t ea = (c->r[26] + (uint32_t)1112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+4;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029C320; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+3;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029C320; }
c->r[0] = LD32((c->r[26] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x200u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029C320; }
c->r[0] = LD32((c->r[1] + (uint32_t)152));
c->cr[0] = CMPS((int32_t)c->r[0], 255);
if ((CRB(2))) { goto L_8029C2CC; }
c->r[4] = LD8((c->r[26] + (uint32_t)1459));
c->r[5] = c->r[1] + (uint32_t)56;
c->r[3] = 0x5u;
c->r[6] = 0x2u;
c->lr = 0x8029C2CCu; fn_8022C340(c);
L_8029C2CC:
c->r[0] = LD32((c->r[26] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029C320; }
c->f[1].d = c->ps1[1] = 0x1.e000000000000p+6;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[31].d / c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029C2F0; }
c->f[31].u = c->f[0].u;
L_8029C2F0:
c->r[3] = LD32((c->r[26] + (uint32_t)200));
c->lr = 0x8029C2F8u; fn_802C6504(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029C320; }
c->r[0] = LD8((c->r[26] + (uint32_t)1459));
c->f[1].u = c->f[31].u;
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[4] = LD32((c->r[1] + (uint32_t)152));
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029C320u; fn_802BD454(c);
L_8029C320:
c->r[3] = c->r[26] + (uint32_t)752;
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x8029C330u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x8029C338u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[26] + (uint32_t)756); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[26] + (uint32_t)752); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x8029C360u; fn_80026AE0(c);
c->r[0] = LD32((c->r[26] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[26] + (uint32_t)1392));
c->r[3] = 0x100000u;
c->r[0] = c->r[0] & c->r[4];
c->f[2].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029C3E4; }
c->r[0] = LD32((c->r[26] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_8029C3E4; }
{ uint32_t ea = (c->r[26] + (uint32_t)1112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+4;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029C3C8; }
c->f[0].d = c->ps1[0] = 0x1.0bf24e0000000p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029C3E4; }
c->f[0].d = c->ps1[0] = 0x1.0bf23c0000000p+1;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_8029C3E4; }
c->r[30] = 0x1u;
goto L_8029C3E4;
L_8029C3C8:
c->f[0].d = c->ps1[0] = 0x1.6542e60000000p-2;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029C3E4; }
c->f[0].d = c->ps1[0] = 0x1.6543180000000p+1;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_8029C3E4; }
c->r[30] = 0x1u;
L_8029C3E4:
c->r[0] = c->r[29] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_8029C400; }
c->r[0] = LD32((c->r[26] + (uint32_t)1392));
c->r[0] = c->r[0] | 0x400u;
ST32((c->r[26] + (uint32_t)1392), c->r[0]); 
goto L_8029C420;
L_8029C400:
c->r[5] = LD32((c->r[26] + (uint32_t)1392));
c->r[0] = 0xFFFFFBFFu;
c->r[4] = LD32((c->r[26] + (uint32_t)1396));
c->r[3] = 0xFFFFFFFFu;
c->r[0] = c->r[5] & c->r[0];
ST32((c->r[26] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[4] & c->r[3];
ST32((c->r[26] + (uint32_t)1396), c->r[0]); 
L_8029C420:
c->r[0] = c->r[30] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_8029C43C; }
c->r[0] = LD32((c->r[26] + (uint32_t)1392));
c->r[0] = c->r[0] | 0x20u;
ST32((c->r[26] + (uint32_t)1392), c->r[0]); 
goto L_8029C45C;
L_8029C43C:
c->r[5] = LD32((c->r[26] + (uint32_t)1392));
c->r[0] = 0xFFFFFFDFu;
c->r[4] = LD32((c->r[26] + (uint32_t)1396));
c->r[3] = 0xFFFFFFFFu;
c->r[0] = c->r[5] & c->r[0];
ST32((c->r[26] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[4] & c->r[3];
ST32((c->r[26] + (uint32_t)1396), c->r[0]); 
L_8029C45C:
c->r[0] = c->r[28] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_8029C47C; }
c->r[4] = LD32((c->r[26] + (uint32_t)1392));
c->r[0] = 0x10000000u;
c->r[0] = c->r[4] | c->r[0];
ST32((c->r[26] + (uint32_t)1392), c->r[0]); 
goto L_8029C4A0;
L_8029C47C:
c->r[3] = 0xF0000000u;
c->r[5] = LD32((c->r[26] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)-1;
c->r[4] = LD32((c->r[26] + (uint32_t)1396));
c->r[0] = c->r[5] & c->r[0];
c->r[3] = 0xFFFFFFFFu;
ST32((c->r[26] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[4] & c->r[3];
ST32((c->r[26] + (uint32_t)1396), c->r[0]); 
L_8029C4A0:
c->r[3] = LD32((c->r[26] + (uint32_t)200));
c->lr = 0x8029C4A8u; fn_802C5CE8(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029C50C; }
c->r[3] = LD32((c->r[26] + (uint32_t)1392));
c->r[0] = 0xFFFFFBFFu;
c->r[4] = LD32((c->r[26] + (uint32_t)1396));
c->r[6] = 0xFFFFFFFFu;
c->r[0] = c->r[3] & c->r[0];
c->r[3] = 0xF0000000u;
ST32((c->r[26] + (uint32_t)1392), c->r[0]); 
c->r[5] = c->r[4] & c->r[6];
c->r[4] = 0xFFFFFFDFu;
c->r[0] = c->r[3] + (uint32_t)-1;
ST32((c->r[26] + (uint32_t)1396), c->r[5]); 
c->r[3] = LD32((c->r[26] + (uint32_t)1392));
c->r[5] = LD32((c->r[26] + (uint32_t)1396));
c->r[3] = c->r[3] & c->r[4];
ST32((c->r[26] + (uint32_t)1392), c->r[3]); 
c->r[3] = c->r[5] & c->r[6];
ST32((c->r[26] + (uint32_t)1396), c->r[3]); 
c->r[4] = LD32((c->r[26] + (uint32_t)1392));
c->r[3] = LD32((c->r[26] + (uint32_t)1396));
c->r[0] = c->r[4] & c->r[0];
ST32((c->r[26] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[3] & c->r[6];
ST32((c->r[26] + (uint32_t)1396), c->r[0]); 
L_8029C50C:
{ uint32_t ea = (c->r[1] + (uint32_t)408); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)400); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)368); c->r[24] = LD32(ea + 0); c->r[25] = LD32(ea + 4); c->r[26] = LD32(ea + 8); c->r[27] = LD32(ea + 12); c->r[28] = LD32(ea + 16); c->r[29] = LD32(ea + 20); c->r[30] = LD32(ea + 24); c->r[31] = LD32(ea + 28); }
c->r[0] = LD32((c->r[1] + (uint32_t)420));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)416;
RET();
}
static void fn_802A20CC(CPU* c) {
{ uint32_t ea = c->r[4]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[3].d); } 
RET();
}
static void fn_802A20DC(CPU* c) {
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802A212C(CPU* c) {
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
RET();
}
static void fn_802A2190(CPU* c) {
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[5].d * c->f[7].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[4].d, c->f[2].d, -c->f[0].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[6].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[5].d, c->f[6].d, -c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(fma(c->f[3].d, c->f[7].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802A2270(CPU* c) {
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A2294; }
{ double v = ddCameraGekkoSeedForView(c->f[1].d); c->f[0].d = v;  }
{ double v = c->f[1].d * c->f[0].d; c->f[0].d = v;  }
{ double v = (double)(float)c->f[0].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
L_802A2294:
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802A2424(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[11] = 0x0u;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[6] = 0x0u;
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[9] = c->r[1] + (uint32_t)8;
c->f[2].d = c->ps1[2] = 0x1.0000000000000p+0;
c->r[7] = 0x0u;
L_802A2444:
c->r[0] = 0x3u;
ST32((c->r[5] + c->r[7]), c->r[11]); 
{ uint32_t x = c->r[4], y = c->r[6], r = x + y; c->r[10] = r; }
c->f[3].d = c->ps1[3] = 0x0.0p+0;
c->r[3] = 0x0u;
c->r[8] = 0x0u;
c->ctr = c->r[0];
L_802A2460:
{ uint32_t ea = (c->r[10] + c->r[8]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[0].u = c->f[0].u & 0x7FFFFFFFFFFFFFFFull;
{ double v = (double)(float)c->f[0].d; c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[3].d);
if ((!CRB(1))) { goto L_802A2478; }
c->f[3].u = c->f[0].u;
L_802A2478:
c->r[3] = c->r[3] + (uint32_t)1;
c->r[8] = c->r[8] + (uint32_t)4;
c->ctr--; if ((c->ctr != 0)) {  goto L_802A2460; }
c->cr[0] = FCMP(c->f[1].d, c->f[3].d);
if ((CRB(2))) { goto L_802A25C0; }
{ double v = (double)(float)(c->f[2].d / c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[11] = c->r[11] + (uint32_t)1;
c->cr[0] = CMPS((int32_t)c->r[11], 3);
c->r[6] = c->r[6] + (uint32_t)12;
{ uint32_t ea = (c->r[9] + c->r[7]); STF32(ea, c->f[0].d); } 
c->r[7] = c->r[7] + (uint32_t)4;
if ((CRB(0))) {  goto L_802A2444; }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[9] = c->r[1] + (uint32_t)8;
c->f[4].d = c->ps1[4] = 0x0.0p+0;
c->r[31] = 0x0u;
c->r[6] = 0x0u;
L_802A24BC:
{ uint64_t t = (uint64_t)(uint32_t)~c->r[31] + (uint32_t)3 + 1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
c->r[10] = c->r[31];
{ uint32_t x = c->r[4], y = c->r[6], r = x + y; c->r[11] = r; }
c->r[7] = ROTL(c->r[31], 2) & 0xFFFFFFFCu;
c->f[3].d = c->ps1[3] = -0x1.0000000000000p+0;
c->ctr = c->r[0];
c->cr[0] = CMPS((int32_t)c->r[31], 3);
if ((!CRB(0))) { goto L_802A2518; }
L_802A24DC:
c->r[0] = LD32((c->r[5] + c->r[7]));
c->r[8] = (uint32_t)((int32_t)c->r[0] * 12);
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[9] + c->r[0]); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[11] + c->r[8]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[0].u = c->f[0].u & 0x7FFFFFFFFFFFFFFFull;
{ double v = (double)(float)c->f[0].d; c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[3].d);
if ((!CRB(1))) { goto L_802A250C; }
c->f[3].u = c->f[0].u;
c->r[3] = c->r[10];
L_802A250C:
c->r[10] = c->r[10] + (uint32_t)1;
c->r[7] = c->r[7] + (uint32_t)4;
c->ctr--; if ((c->ctr != 0)) {  goto L_802A24DC; }
L_802A2518:
c->r[7] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[31]);
c->r[8] = LD32((c->r[5] + c->r[7]));
if ((CRB(2))) { goto L_802A2538; }
c->r[0] = LD32((c->r[5] + c->r[6]));
c->f[1].u = c->f[1].u ^ 0x8000000000000000ull;
ST32((c->r[5] + c->r[7]), c->r[0]); 
ST32((c->r[5] + c->r[6]), c->r[8]); 
L_802A2538:
c->r[0] = (uint32_t)((int32_t)c->r[8] * 12);
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[12] = r; }
{ uint32_t ea = (c->r[12] + c->r[6]); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
c->cr[0] = FCMP(c->f[4].d, c->f[5].d);
{ double v = (double)(float)(c->f[1].d * c->f[5].d); c->f[1].d = v; c->ps1[1] = v;  }
if ((CRB(2))) { goto L_802A25C0; }
c->r[30] = c->r[31];
c->r[7] = ROTL(c->r[31], 2) & 0xFFFFFFFCu;
goto L_802A25A0;
L_802A255C:
c->r[0] = LD32((c->r[5] + c->r[7]));
c->r[3] = c->r[31];
c->r[8] = ROTL(c->r[31], 2) & 0xFFFFFFFCu;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
{ uint32_t ea = (c->r[11] + c->r[0]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[10] = r; }
{ double v = (double)(float)(c->f[0].d / c->f[5].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[11] + c->r[0]); STF32(ea, c->f[3].d); } 
goto L_802A2590;
L_802A2580:
{ uint32_t ea = (c->r[12] + c->r[8]); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[10] + c->r[8]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(-fma(c->f[3].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[10] + c->r[8]); STF32(ea, c->f[0].d); } 
L_802A2590:
c->r[3] = c->r[3] + (uint32_t)1;
c->r[8] = c->r[8] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[3], 3);
if ((CRB(0))) {  goto L_802A2580; }
L_802A25A0:
c->r[30] = c->r[30] + (uint32_t)1;
c->r[7] = c->r[7] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[30], 3);
if ((CRB(0))) {  goto L_802A255C; }
c->r[31] = c->r[31] + (uint32_t)1;
c->r[6] = c->r[6] + (uint32_t)4;
c->cr[0] = CMPS((int32_t)c->r[31], 3);
if ((CRB(0))) {  goto L_802A24BC; }
L_802A25C0:
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_802A25CC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)36); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[29] = c->r[5];
c->r[30] = c->r[4];
c->r[31] = c->r[6];
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x802A25F0u; fn_802A2424(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((CRB(2))) { goto L_802A26C4; }
c->r[8] = 0x0u;
c->r[6] = c->r[1] + (uint32_t)8;
c->r[7] = c->r[8];
c->r[3] = 0x0u;
L_802A260C:
c->r[5] = LD32((c->r[6] + c->r[3]));
c->r[4] = c->r[7];
c->r[0] = (uint32_t)((int32_t)c->r[5] * 12);
c->r[5] = ROTL(c->r[5], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[29] + c->r[5]); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[5] = r; }
c->ctr = c->r[8];
c->cr[0] = CMPS((int32_t)c->r[8], 0);
if ((!CRB(1))) { goto L_802A2648; }
L_802A2630:
{ uint32_t ea = (c->r[31] + c->r[4]); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[5] + c->r[4]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[4] + (uint32_t)4;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d - c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
c->ctr--; if ((c->ctr != 0)) {  goto L_802A2630; }
L_802A2648:
c->r[8] = c->r[8] + (uint32_t)1;
{ uint32_t ea = (c->r[31] + c->r[3]); STF32(ea, c->f[3].d); } 
c->cr[0] = CMPS((int32_t)c->r[8], 3);
c->r[3] = c->r[3] + (uint32_t)4;
if ((CRB(0))) {  goto L_802A260C; }
c->r[5] = c->r[1] + (uint32_t)8;
c->r[7] = 0x3u;
goto L_802A26BC;
L_802A2668:
c->r[6] = ROTL(c->r[7], 2) & 0xFFFFFFFCu;
c->r[8] = c->r[7] + (uint32_t)1;
c->r[4] = LD32((c->r[5] + c->r[6]));
{ uint64_t t = (uint64_t)(uint32_t)~c->r[8] + (uint32_t)3 + 1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
c->r[3] = ROTL(c->r[8], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[31] + c->r[6]); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[4] = (uint32_t)((int32_t)c->r[4] * 12);
{ uint32_t x = c->r[30], y = c->r[4], r = x + y; c->r[4] = r; }
c->ctr = c->r[0];
c->cr[0] = CMPS((int32_t)c->r[8], 3);
if ((!CRB(0))) { goto L_802A26B0; }
L_802A2694:
{ uint32_t ea = (c->r[31] + c->r[3]); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[8] = c->r[8] + (uint32_t)1;
{ uint32_t ea = (c->r[4] + c->r[3]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[3] + (uint32_t)4;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d - c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
c->ctr--; if ((c->ctr != 0)) {  goto L_802A2694; }
L_802A26B0:
{ uint32_t ea = (c->r[4] + c->r[6]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + c->r[6]); STF32(ea, c->f[0].d); } 
L_802A26BC:
{ uint64_t t = (uint64_t)c->r[7] + (uint32_t)-1; c->r[7] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); } SET_CR0(c->r[7]);
if ((!CRB(0))) {  goto L_802A2668; }
L_802A26C4:
{ uint32_t ea = (c->r[1] + (uint32_t)36); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_802A2900(CPU* c) {
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)16); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v = (double)(float)(fma(c->f[1].d, c->f[7].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(fma(c->f[5].d, c->f[7].d, c->f[4].d)); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ double v = (double)(float)(fma(c->f[1].d, c->f[8].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(fma(c->f[3].d, c->f[7].d, c->f[2].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[6].d, c->f[8].d, c->f[5].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(fma(c->f[4].d, c->f[8].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802A2964(CPU* c) {
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v = (double)(float)(fma(c->f[1].d, c->f[7].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(fma(c->f[5].d, c->f[7].d, c->f[4].d)); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ double v = (double)(float)(fma(c->f[1].d, c->f[8].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(fma(c->f[3].d, c->f[7].d, c->f[2].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[6].d, c->f[8].d, c->f[5].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(fma(c->f[4].d, c->f[8].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802A2A2C(CPU* c) {
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)12); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[9].d = v; c->ps1[9] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[4].d - c->f[2].d); c->f[8].d = v; c->ps1[8] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[9].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[9].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)44); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ double v = (double)(float)(fma(c->f[1].d, c->f[8].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[9].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[7].d - c->f[6].d); c->f[7].d = v; c->ps1[7] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(fma(c->f[5].d, c->f[8].d, c->f[4].d)); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ double v = (double)(float)(fma(c->f[1].d, c->f[7].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(fma(c->f[3].d, c->f[8].d, c->f[2].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[6].d, c->f[7].d, c->f[5].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(fma(c->f[4].d, c->f[7].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802A3AF4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 30, 0, 0); } 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = LD32(c->r[3]);
c->f[30].u = c->f[1].u;
c->r[3] = c->r[31] + (uint32_t)608;
c->lr = 0x802A3B24u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[30].d);
if ((!CRB(1))) { goto L_802A3B54; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A3B54; }
{ double v = (double)(float)(c->f[30].d / c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A3B54:
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[30].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}

extern "C" unsigned ddClearCorners161(KartBody*,CrsGround*);
extern "C" void *ddGndStatic(void*,const void*,const void*,void*);
// B134 native eight-corner loop. Retain PAL response routines only on hit.
static inline __attribute__((always_inline)) void contact134(KartBody*k){
    using V=JGeometry::TVec3f;
    static_assert(sizeof(CrsGround)==96 && sizeof(V)==12);
    const unsigned body=p32(k);
    alignas(16) u8 stack[1024];
    const unsigned sp=p32(stack+sizeof(stack)-448);
    CPU regs;CPU *c=&regs;
    bool live=false;
    auto prepare=[&]() __attribute__((always_inline)){
        if(!live){__builtin_memset(c,0,sizeof(*c));live=true;c->r[1]=sp;c->r[26]=body;}
    };
    auto widen=[](float x) __attribute__((always_inline)) {
        double wide;
        __asm__ volatile("vcvt.f64.f32 %P0,%1":"=w"(wide):"t"(x));
    };
    auto &gr=*new(p<void>(sp+260)) CrsGround(nullptr);
    auto &pos=*new(p<void>(sp+56)) V;
    const unsigned g=p32(&gr);

    // B136 flat road interior. Never skip the centre wall sphere or a
    // possible moving surface. Ground comes from this step's GetRoadBodyRoll.
    const auto base=p32(&k->mBodyGround);
    const V *vertices=nullptr;
    const CrsData::Ground *flat=nullptr;
    float height=0.f;
    // Contact168. A stable four-wheel road sample can have other geometry
    // above it. Use the current ordered grid for every non-flat probe.
    Course *road168=nullptr;
    const unsigned far=ddWheelQuery135;
    if((far ? (far<8 && unsigned(k->mMynum)==far)
             : (unsigned(k->mMynum)-1u<7 && (k->mGameStatus&12)==12)) && k->getTouchNum()==4 &&
       !k->_584 && !k->_588 && !(LD32(body+1392)&0x10000420u) &&
       !LD32(base+36) && LD32(base+76)==1 && LD32(base)==LD32(g)){
        auto *manager=GetGeoObjMgr();
        auto *course=p<Course>(LD32(base));
        const auto *face=p<CrsData::Ground>(LD32(base+32));
        if(manager && !manager->viewLists[2].getFirst() && !manager->viewLists[3].getFirst() &&
           face && face->attribute==1 && course){
            auto *data=course->getCrsData();
            if(data && data->isAvailableCol() && data->isAvailableObj() && !data->isShaking()){
                if(far && face->normDir.y==10000 && !face->normDir.x && !face->normDir.z){
                    vertices=data->getVertexTable();flat=face;height=-face->dir;
                }else if(face->normDir.y>=9900 && face->normDir.y<=10000 && !face->getAddThickness()){
                    unsigned fp;__asm__ volatile("vmrs %0,fpscr":"=r"(fp));
                    if((fp&0x07f79f10u)==16u)road168=course;
                }
            }
        }
    }
    // B140 static triangle only. Cache just the edge terms reached by
    // the original short-circuit tests. Nothing survives this call.
    struct Edge140 {float x,z,dx,dz,pad;};
    Edge140 edges140[3];
    unsigned ready140=0;
    auto inside=[&](const V &now,const V &old) __attribute__((always_inline)){
        float dy=now.y-height,prevY=old.y-height;
        float x=now.x-old.x,z=now.z-old.z;
        if(!(dy>3.f && dy<170.f && prevY>3.f && prevY<170.f &&
             __builtin_fabsf(now.y-old.y)<12.f && x*x+z*z<6400.f))return false;
        #pragma GCC unroll 3
        for(unsigned j=0;j<3;++j){
            auto &e=edges140[j];
            if(j>=ready140){
                const auto &a=vertices[flat->pointIndices[j]],&b=vertices[flat->pointIndices[(j+1)%3]];
                e.x=a.x;e.z=a.z;e.dx=b.x-a.x;e.dz=b.z-a.z;
                e.pad=4.f*(__builtin_fabsf(e.dx)+__builtin_fabsf(e.dz));
                ready140=j+1;
            }
            if(!(e.dz*(now.x-e.x)-e.dx*(now.z-e.z)>e.pad &&
                 e.dz*(old.x-e.x)-e.dx*(old.z-e.z)>e.pad))return false;
        }
        return true;
    };
    unsigned bits=0;
    const unsigned start161=far&&!road168?0u:ddClearCorners161(k,&gr);
    for(unsigned i=start161;i<8;i++){
        auto &t=TireOpData[k->mIdx][i&3];
        float x=t._10+t._c,y=CubeParamsData[k->mIdx]->_0[i].y,z=t._14;
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
        // J141 mixed-precision transform with packed matrix and result I/O.
        __asm__ volatile(
            "vldmia %[m],{s0-s11}\n"
            "vmul.f32 s0,%[x],s0\n"
            "vmul.f32 s1,%[y],s1\n"
            "vcvt.f64.f32 d6,s2\n"
            "vcvt.f64.f32 d7,s3\n"
            "vcvt.f64.f32 d1,s0\n"
            "vcvt.f64.f32 d0,s1\n"
            "vmla.f64 d1,d6,%P[z]\n"
            "vmla.f64 d0,d7,%P[one]\n"
            "vcvt.f32.f64 s2,d1\n"
            "vcvt.f32.f64 s0,d0\n"
            "vadd.f32 s0,s2,s0\n"
            "vmul.f32 s4,%[x],s4\n"
            "vmul.f32 s5,%[y],s5\n"
            "vcvt.f64.f32 d6,s6\n"
            "vcvt.f64.f32 d7,s7\n"
            "vcvt.f64.f32 d3,s4\n"
            "vcvt.f64.f32 d2,s5\n"
            "vmla.f64 d3,d6,%P[z]\n"
            "vmla.f64 d2,d7,%P[one]\n"
            "vcvt.f32.f64 s6,d3\n"
            "vcvt.f32.f64 s4,d2\n"
            "vadd.f32 s1,s6,s4\n"
            "vmul.f32 s8,%[x],s8\n"
            "vmul.f32 s9,%[y],s9\n"
            "vcvt.f64.f32 d6,s10\n"
            "vcvt.f64.f32 d7,s11\n"
            "vcvt.f64.f32 d5,s8\n"
            "vcvt.f64.f32 d4,s9\n"
            "vmla.f64 d5,d6,%P[z]\n"
            "vmla.f64 d4,d7,%P[one]\n"
            "vcvt.f32.f64 s10,d5\n"
            "vcvt.f32.f64 s8,d4\n"
            "vadd.f32 s2,s10,s8\n"
            "vstmia %[out],{s0-s2}\n"
            : : [m]"r"(&k->_1a0[0][0]), [out]"r"(&pos), [x]"t"(x), [y]"t"(y), [z]"w"(double(z)), [one]"w"(1.)
            : "d0","d1","d2","d3","d4","d5","d6","d7","memory");
#else
        auto row=[&](const float *m) __attribute__((always_inline)){
            const float even=float(ddCorner127(m[2],z,float(m[0]*x)));
            const float odd=float(ddCorner127(m[3],1.,float(m[1]*y)));
            return even+odd;
        };
        pos.x=row(k->_1a0[0]);pos.y=row(k->_1a0[1]);pos.z=row(k->_1a0[2]);
#endif
        auto &prev=k->_1d0[i];
        const int prepared=ddGndCorner();
        if(flat && inside(pos,prev)){
            prev.set(pos);
            continue;
        }
        // Never bypass the last local object, repeated samples, or any
        // response. Keep the two fields read by the next search. Normal
        // attr 1 has no puller/material side effects, no velocity on dry
        // static courses. The unchanged center sphere follows corner 8.
        if(road168 && !prepared && i<7 &&
           (!LD32(g+32)||!pos.equals(*p<const V>(g+4)))){
            unsigned restore168;__asm__ volatile("vmrs %0,fpscr":"=r"(restore168)::"memory");
            stPlaneParam pl={0,1,0,0};
            auto *face=static_cast<CrsData::Ground*>(ddGndStatic(road168,&pos,&prev,&pl));
            if(face && face->attribute==1){
                const float zTerm=pl.z*pos.z;
                const float xz=float(double(pl.x)*double(pos.x)+double(zTerm));
                const float h=-(pl.d+xz)/pl.y;
                const float delta=h-pos.y;
                if(delta<-2.f && delta>-500.f){
                    // The original scratch conversions include old xyz,
                    // new z, the normal and height, plus zeros and one.
                    widen(pos.z);widen(prev.x);widen(prev.y);widen(prev.z);
                    widen(pl.x);widen(pl.y);widen(pl.z);widen(h);
                    ST32(g+32,p32(face));__builtin_memcpy(p<void>(g+4),&pos,12);
                    prev.set(pos);
                    continue;
                }
            }
            __asm__ volatile("vmsr fpscr,%0"::"r"(restore168):"memory");
            road168=nullptr;
        }
        if(prepared)gr.searchPrepared98(nullptr,pos,prev,3);
        else gr.search(pos,prev);
        const unsigned attr=LD32(g+76);
        if(attr==2||attr==10||attr==18)continue;
        // B131 scratch conversion side effects, including denormals.
        // B142 preserve the original conversions including denormal flags.
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
        __asm__ volatile(
            "vldmia %0,{s0-s3}\n"
            "vcvt.f64.f32 d5,s0\n"
            "vcvt.f64.f32 d6,s1\n"
            "vcvt.f64.f32 d7,s2\n"
            "vcvt.f64.f32 d5,s3\n"
            : : "r"(g+12) : "s0","s1","s2","s3","d5","d6","d7","memory");
        __asm__ volatile(
            "vldmia %0,{s0-s8}\n"
            "vcvt.f64.f32 d5,s0\n"
            "vcvt.f64.f32 d6,s1\n"
            "vcvt.f64.f32 d7,s2\n"
            "vcvt.f64.f32 d5,s3\n"
            "vcvt.f64.f32 d6,s4\n"
            "vcvt.f64.f32 d7,s5\n"
            "vcvt.f64.f32 d5,s6\n"
            "vcvt.f64.f32 d6,s7\n"
            "vcvt.f64.f32 d7,s8\n"
            : : "r"(g+40) : "s0","s1","s2","s3","s4","s5","s6","s7","s8","d5","d6","d7","memory");
#else
        widen(LDF32(g+12));
        widen(LDF32(g+16));
        widen(LDF32(g+20));
        widen(LDF32(g+24));
        widen(LDF32(g+40));
        widen(LDF32(g+44));
        widen(LDF32(g+48));
        widen(LDF32(g+52));
        widen(LDF32(g+56));
        widen(LDF32(g+60));
        widen(LDF32(g+64));
        widen(LDF32(g+68));
        widen(LDF32(g+72));
#endif
        const float h=LDF32(g+88);
        widen(h);
        const float distance=h-pos.y;
        if(distance>=0.f){
            prepare();
            __builtin_memcpy(p<void>(sp+32),p<void>(g+40),12);
            const unsigned mask=LD32(body+1392);
            const float bounce=(mask&0x8000)?0.01f:(mask&0x100000)?k->_42c:0.1f;
            if(mask&0x8000)bits|=0x10000000;
            c->r[3]=body;c->r[4]=sp+56;c->r[5]=sp+32;
            c->f[1].d=c->ps1[1]=k->_430;c->f[2].d=c->ps1[2]=bounce;
            c->f[3].d=c->ps1[3]=distance;c->f[31].d=h;
            if(mask&0x8000){c->lr=0x8029C0C0u;fn_80299570(c);}
            else if(mask&0x100000){c->lr=0x8029C114u;fn_80299570(c);}
            else {c->lr=0x8029C0F8u;fn_80299570(c);}
        }
        prev.set(pos);
    }
    pos.set(k->_1a0[0][3],k->_1a0[1][3],k->_1a0[2][3]);
    gr.search(pos,k->_254,BodyOpData[k->mIdx]->_4,true);
    if(!k->getChecker()->CheckSpecialDyn2()){
        // Preserve the copy passed to getWallNormal, including its padding gap.
        widen(LDF32(g+4));
        widen(LDF32(g+8));
        widen(LDF32(g+12));
        widen(LDF32(g+16));
        widen(LDF32(g+24));
        widen(LDF32(g+40));
        widen(LDF32(g+44));
        widen(LDF32(g+48));
        widen(LDF32(g+52));
        widen(LDF32(g+56));
        widen(LDF32(g+60));
        widen(LDF32(g+64));
        widen(LDF32(g+72));
        __builtin_memcpy(p<void>(sp+68),p<void>(g),30);
        __builtin_memcpy(p<void>(sp+100),p<void>(g+32),64);
        ST32(body+688,0);ST32(body+684,0);ST32(body+680,0);
        const float wall=p<CrsGround>(sp+68)->getWallNormal(p<V>(sp+20),nullptr);
        if(wall>=0.f){
            // J133 only widens these two original inputs after a wall hit.
            widen(LDF32(g+20));widen(LDF32(g+68));
            prepare();
            c->r[30]=0;c->f[31].d=wall;
            c->f[3].u = c->f[31].u;
{ uint32_t ea = (c->r[26] + (uint32_t)1036); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[26] + (uint32_t)1032); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[26];
c->r[4] = c->r[1] + (uint32_t)20;
c->r[29] = 0x1u;
c->lr = 0x8029C284u; fn_8029BCBC(c);
{ uint32_t ea = (c->r[26] + (uint32_t)1112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+4;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029C320; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+3;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029C320; }
c->r[0] = LD32((c->r[26] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x200u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029C320; }
c->r[0] = LD32((c->r[1] + (uint32_t)152));
c->cr[0] = CMPS((int32_t)c->r[0], 255);
if ((CRB(2))) { goto L_8029C2CC; }
c->r[4] = LD8((c->r[26] + (uint32_t)1459));
c->r[5] = c->r[1] + (uint32_t)56;
c->r[3] = 0x5u;
c->r[6] = 0x2u;
c->lr = 0x8029C2CCu; fn_8022C340(c);
L_8029C2CC:
c->r[0] = LD32((c->r[26] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029C320; }
c->f[1].d = c->ps1[1] = 0x1.e000000000000p+6;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[31].d / c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029C2F0; }
c->f[31].u = c->f[0].u;
L_8029C2F0:
c->r[3] = LD32((c->r[26] + (uint32_t)200));
c->lr = 0x8029C2F8u; fn_802C6504(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029C320; }
c->r[0] = LD8((c->r[26] + (uint32_t)1459));
c->f[1].u = c->f[31].u;
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[4] = LD32((c->r[1] + (uint32_t)152));
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029C320u; fn_802BD454(c);
L_8029C320:
c->r[3] = c->r[26] + (uint32_t)752;
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x8029C330u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x8029C338u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[26] + (uint32_t)756); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[26] + (uint32_t)752); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x8029C360u; fn_80026AE0(c);
c->r[0] = LD32((c->r[26] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[26] + (uint32_t)1392));
c->r[3] = 0x100000u;
c->r[0] = c->r[0] & c->r[4];
c->f[2].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029C3E4; }
c->r[0] = LD32((c->r[26] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_8029C3E4; }
{ uint32_t ea = (c->r[26] + (uint32_t)1112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+4;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029C3C8; }
c->f[0].d = c->ps1[0] = 0x1.0bf24e0000000p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029C3E4; }
c->f[0].d = c->ps1[0] = 0x1.0bf23c0000000p+1;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_8029C3E4; }
c->r[30] = 0x1u;
goto L_8029C3E4;
L_8029C3C8:
c->f[0].d = c->ps1[0] = 0x1.6542e60000000p-2;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029C3E4; }
c->f[0].d = c->ps1[0] = 0x1.6543180000000p+1;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_8029C3E4; }
c->r[30] = 0x1u;

            L_8029C3E4:
            bits|=0x400u|(c->r[30]?0x20u:0u);
        }
    }
    constexpr unsigned contact=0x10000420u;
    ST32(body+1392,(LD32(body+1392)&~contact)|bits);
    if(k->getChecker()->CheckSpecialDyn())ST32(body+1392,LD32(body+1392)&~contact);
}
template<void(*F)(CPU*)> static __attribute__((noinline)) void run(KartBody*k){
    if constexpr(F==fn_8029BE8C){contact134(k);return;}
    alignas(16) u8 stack[2304];CPU x={};x.r[1]=p32(stack+sizeof(stack)-32);x.r[3]=p32(k);F(&x);
}
}
#undef GCN_CLZ32
#undef CRB
#undef SET_CRB
#undef SET_CR0
#undef ROTL
#undef RET
#undef R
#undef SELF
// PAL contact publisher calls PSVECMag at 801f3c1c after publishing the
// overlap vector. Preserve retail paired reduction/refinement at this edge.
extern "C" __attribute__((noinline)) float ddSceneActorOverlapMagnitude(const JGeometry::TVec3f *v){
    ddscenecontact::CPU c={};c.r[3]=ddscenecontact::p32(v);ddscenecontact::fn_800AA4A0(&c);return float(c.f[1].d);
}

extern "C" bool ddSceneActorHitSphere(unsigned shape,void* self,const JGeometry::TVec3f* one,const JGeometry::TVec3f* two,float radius) {
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
    // Keep the exact J126 radial comparisons, including FPSCR. No X-only test.
    // Only definite misses return early. The original handles all radial hits.
    unsigned miss;
    __asm__ volatile(
        "vcvt.f64.f32 d7,%[radius]\n"
        "vldr s12,[%[obj],#12]\n"
        "cmp %[shape],#0\n"
        "vldreq s10,[%[obj],#4]\n"
        "vldrne s10,[%[obj],#36]\n"
        "vcvt.f64.f32 d6,s12\n"
        "vcvt.f64.f32 d5,s10\n"
        "vmla.f64 d7,d5,d6\n"
        "vcvt.f32.f64 s14,d7\n"
        "vldmia %[a],{s2-s4}\n"
        "vldmia %[b],{s5-s7}\n"
        "vmul.f32 s14,s14,s14\n"
        "vsub.f32 s2,s5,s2\n"
        "vsub.f32 s4,s7,s4\n"
        "mov %[out],#0\n"
        "bne 2f\n"
        "vsub.f32 s3,s6,s3\n"
        "vmul.f32 s8,s2,s2\n"
        "vcvt.f64.f32 d5,s4\n"
        "vcvt.f64.f32 d6,s8\n"
        "vmla.f64 d6,d5,d5\n"
        "vcvt.f32.f64 s8,d6\n"
        "vmla.f32 s8,s3,s3\n"
        "vsub.f32 s8,s14,s8\n"
        "vcmpe.f32 s8,#0.0\n"
        "vmrs APSR_nzcv,fpscr\n"
        "bgt 3f\n"
        "add %[out],%[obj],#20\n"
        "vstmia %[out],{s2-s4}\n"
        "mov %[out],#1\n"
        "b 3f\n"
        "2:\n"
        "vmul.f32 s8,s4,s4\n"
        "vcvt.f64.f32 d5,s2\n"
        "vcvt.f64.f32 d6,s8\n"
        "vmla.f64 d6,d5,d5\n"
        "vcvt.f32.f64 s8,d6\n"
        "vcmpe.f32 s8,s14\n"
        "vmrs APSR_nzcv,fpscr\n"
        "movpl %[out],#1\n"
        "3:\n"
        :[out]"=&r"(miss)
        :[shape]"r"(shape),[obj]"r"(self),[a]"r"(one),[b]"r"(two),[radius]"t"(radius)
        :"s2","s3","s4","s5","s6","s7","s8","s10","s11","s12","s13","s14","s15","cc","memory");
    if(miss)return false;
#endif
    using namespace ddscenecontact;
    alignas(16) u8 stack[192];CPU c={};c.r[1]=p32(stack+sizeof(stack)-16);
    c.r[3]=p32(self);c.r[4]=p32(one);c.r[5]=p32(two);c.f[1].d=radius;
    if(shape) fn_801F8D6C(&c);else fn_801F8BC4(&c);
    return c.r[3]!=0;
}

#include "Kaneshige/RaceMgr.h"
#include <stdint.h>
#include <math.h>
extern "C" double fma(double,double,double);
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/KartGame.h"
#include "Yamamoto/KartCrash.h"
#include "Yamamoto/KartDamage.h"
#include "Yamamoto/KartSound.h"
#include "Yamamoto/KartItem.h"
#include "Yamamoto/KartStrat.h"
#include "Yamamoto/KartCheck.h"
#include "Sato/ItemObjMgr.h"
#include "Sato/JPEffectPerformer.h"
extern "C" double ddCameraGekkoSeedForView(double);
extern "C" double ddCamGekkoSeedSquare(double);
namespace ddrigidpair {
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
struct CPU{uint32_t r[32];union{uint64_t u;double d;} f[32];double ps1[32];uint32_t lr,ctr;uint8_t cr[8];};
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

static int32_t FCTIWZ(double d){if(d!=d||d<=-2147483648.)return INT32_MIN;if(d>=2147483647.)return INT32_MAX;return(int32_t)d;}
#define R(i) c->r[i]
#define SELF(T) p<T>(R(3))
static void fn_80026AE0(CPU*c){c->f[1].d=JMAAtan2Radian(c->f[1].d,c->f[2].d);}
static void fn_8022C340(CPU*c){JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(R(3)),R(4),*p<JGeometry::TVec3f>(R(5)),u8(R(6)));}
static void fn_802A8AAC(CPU*c){SELF(KartStrat)->DoMotor(MotorManager::MotorType(R(4)));}
static void fn_802A8B14(CPU*c){SELF(KartStrat)->DoPowerMotor(c->f[1].d,u8(R(4)),u8(R(5)));}
static void fn_802C82FC(CPU*c){SELF(KartCrash)->DoRabbitMark();}
static void fn_802C44B0(CPU*c){SELF(KartTumble)->MakeDashTumble();}
static void fn_802BD9F0(CPU*c){SELF(KartSound)->DoKartsetSeSound(R(4));}
static void fn_802BD5BC(CPU*c){SELF(KartSound)->DoKartHitSound(c->f[1].d);}
static void fn_802B8B2C(CPU*c){R(3)=SELF(KartAnime)->IsDangerPlusAnime(R(4));}
static void fn_802B8CC8(CPU*c){R(3)=SELF(KartAnime)->IsAttack(R(4));}
static void fn_802BDC04(CPU*c){SELF(KartSound)->DoStrikeVoice();}
static void fn_802BDC34(CPU*c){SELF(KartSound)->DoStaggerVoice();}
static void fn_802C6368(CPU*c){R(3)=SELF(KartCheck)->CheckOnlyTandemPartsClearKey(R(4));}
static void fn_8029C528(CPU*);
static void fn_80299E18(CPU*);
static void fn_8029991C(CPU*);
static void fn_802C5E14(CPU*);
static void fn_802A212C(CPU*);
static void fn_800AA4A0(CPU*);
static void fn_800AA504(CPU*);
static void fn_802A2270(CPU*);
static void fn_8029C528(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)84); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[30] = c->r[4];
c->r[31] = c->r[5];
{ uint32_t ea = (c->r[4] + (uint32_t)584); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
c->r[29] = c->r[3];
{ uint32_t ea = (c->r[5] + (uint32_t)584); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)588); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)592); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v = (double)(float)(c->f[7].d - c->f[4].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)588); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)592); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)936); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)936); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[7].d); } 
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->r[3] = LD32((c->r[3] + (uint32_t)200));
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[6].d); } 
c->r[4] = LD8((c->r[4] + (uint32_t)1459));
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[5].d); } 
c->r[5] = LD8((c->r[5] + (uint32_t)1459));
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[2].d); } 
c->lr = 0x8029C5B4u; fn_802C5E14(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029C5C4; }
c->r[3] = 0x0u;
goto L_8029CA00;
L_8029C5C4:
c->cr[0] = FCMP(c->f[28].d, c->f[29].d);
if ((CRB(1))) { goto L_8029C5D8; }
c->f[2].u = c->f[29].u ^ 0x8000000000000000ull;
c->cr[0] = FCMP(c->f[28].d, c->f[2].d);
if ((!CRB(0))) { goto L_8029C5E0; }
L_8029C5D8:
c->r[3] = 0x0u;
goto L_8029CA00;
L_8029C5E0:
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[29].d);
if ((CRB(1))) { goto L_8029C5FC; }
c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
if ((!CRB(0))) { goto L_8029C604; }
L_8029C5FC:
c->r[3] = 0x0u;
goto L_8029CA00;
L_8029C604:
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[29].d);
if ((CRB(1))) { goto L_8029C620; }
c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
if ((!CRB(0))) { goto L_8029C628; }
L_8029C620:
c->r[3] = 0x0u;
goto L_8029CA00;
L_8029C628:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 3, 0, 0); }
c->r[4] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->r[3]=p32(GetKartCtrl());
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x8029C654u; fn_802A212C(c);
{ double v = (double)(float)(c->f[29].d * c->f[29].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8029C9FC; }
{ uint32_t ea = (c->r[30] + (uint32_t)572); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)576); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)572); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[3].d), v1 = (double)(float)(c->ps1[1] - c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d - c->f[2].d), v1 = (double)(float)(c->ps1[0] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x8029C6BCu; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v = (double)(float)(c->f[29].d - c->f[1].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8029C744; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8029C708; }
c->f[31].u = c->f[4].u;
goto L_8029C72C;
L_8029C708:
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_8029C72C:
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
L_8029C744:
{ uint32_t ea = (c->r[30] + (uint32_t)936); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+3;
{ double v = (double)(float)(fma(c->f[2].d, c->f[5].d, c->f[1].d)); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->cr[0] = FCMP(c->f[29].d, c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(fma(c->f[3].d, c->f[5].d, c->f[2].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[4].d); } 
{ double v = (double)(float)(fma(c->f[1].d, c->f[5].d, c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[1].d); } 
if ((!CRB(1))) { goto L_8029C8EC; }
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+4;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ double v = (double)(float)(c->f[29].d / c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)616); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)612); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->cr[0] = FCMP(c->f[28].d, c->f[0].d);
{ uint32_t ea = (c->r[30] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ double v0 = (double)(float)(c->f[4].d + c->f[3].d), v1 = (double)(float)(c->ps1[4] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 1, 1, 0); } 
{ double v0 = (double)(float)(c->f[5].d + c->f[2].d), v1 = (double)(float)(c->ps1[5] + c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
if ((!CRB(1))) { goto L_8029C7E0; }
c->f[28].u = c->f[0].u;
L_8029C7E0:
c->r[0] = LD32((c->r[30] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029C7F8; }
c->r[0] = LD32((c->r[31] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029C864; }
L_8029C7F8:
c->r[0] = LD32((c->r[30] + (uint32_t)1396));
c->r[6] = 0x10u;
c->r[3] = LD32((c->r[30] + (uint32_t)1392));
c->r[7] = 0x0u;
c->r[0] = c->r[0] & c->r[6];
c->r[3] = c->r[3] & c->r[7];
c->r[3] = c->r[3] ^ c->r[7];
c->r[0] = c->r[0] ^ c->r[7];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029C8CC; }
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[4] & c->r[6];
c->r[3] = c->r[5] & c->r[7];
c->r[3] = c->r[3] ^ c->r[7];
c->r[0] = c->r[0] ^ c->r[7];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029C8CC; }
ST32((c->r[31] + (uint32_t)1392), c->r[5]); 
c->r[0] = c->r[4] | 0x10u;
c->r[5] = c->r[1] + (uint32_t)20;
c->r[3] = 0x4u;
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[6] = 0x2u;
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x8029C860u; fn_8022C340(c);
goto L_8029C8CC;
L_8029C864:
c->r[0] = LD32((c->r[30] + (uint32_t)1396));
c->r[6] = 0x10u;
c->r[3] = LD32((c->r[30] + (uint32_t)1392));
c->r[7] = 0x0u;
c->r[0] = c->r[0] & c->r[6];
c->r[3] = c->r[3] & c->r[7];
c->r[3] = c->r[3] ^ c->r[7];
c->r[0] = c->r[0] ^ c->r[7];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029C8CC; }
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[4] & c->r[6];
c->r[3] = c->r[5] & c->r[7];
c->r[3] = c->r[3] ^ c->r[7];
c->r[0] = c->r[0] ^ c->r[7];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029C8CC; }
ST32((c->r[31] + (uint32_t)1392), c->r[5]); 
c->r[0] = c->r[4] | 0x10u;
c->r[5] = c->r[1] + (uint32_t)20;
c->r[3] = 0x4u;
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[6] = 0x2u;
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x8029C8CCu; fn_8022C340(c);
L_8029C8CC:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->f[1].u = c->f[28].u;
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029C8E8u; fn_802BD5BC(c);
goto L_8029C908;
L_8029C8EC:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[1].d = c->ps1[1] = 0x1.3333340000000p-2;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029C908u; fn_802BD5BC(c);
L_8029C908:
c->f[3].u = c->f[29].u;
{ uint32_t ea = (c->r[30] + (uint32_t)1052); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)1048); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[29];
c->r[4] = c->r[30];
c->r[5] = c->r[31];
c->r[6] = c->r[1] + (uint32_t)56;
c->r[7] = c->r[1] + (uint32_t)68;
c->lr = 0x8029C92Cu; fn_80299E18(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x4004u;
c->r[5] = 0x0u;
c->r[0] = c->r[0] | 0x10u;
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[6] = LD32((c->r[30] + (uint32_t)1396));
c->r[7] = LD32((c->r[30] + (uint32_t)1392));
c->r[0] = c->r[6] & c->r[5];
c->r[3] = c->r[7] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029C99C; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[3] = 0x60000u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = c->r[3] + (uint32_t)20480;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029C99C; }
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[4] = 0x1u;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
ST8((c->r[3] + (uint32_t)1464), c->r[4]); 
goto L_8029C9F4;
L_8029C99C:
c->r[0] = 0x40000u;
c->r[5] = 0x0u;
c->r[3] = c->r[7] & c->r[0];
c->r[0] = c->r[6] & c->r[5];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8029C9F4; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[3] = 0x60000u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = c->r[3] + (uint32_t)20480;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029C9F4; }
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[4] = 0x1u;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[3] = r; }
ST8((c->r[3] + (uint32_t)1464), c->r[4]); 
L_8029C9F4:
c->r[3] = 0x1u;
goto L_8029CA00;
L_8029C9FC:
c->r[3] = 0x0u;
L_8029CA00:
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)84); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)164));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)160;
RET();
}
static void fn_80299E18(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-368); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)372), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)352); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)360); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)336); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)344); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)320); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)328); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)304); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)288); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)296); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)272); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_store(c, ea, 26, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)256); ST64(ea, c->f[25].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_store(c, ea, 25, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)240); ST64(ea, c->f[24].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_store(c, ea, 24, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)220); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); } 
c->f[26].u = c->f[1].u;
c->r[30] = c->r[6];
c->f[25].u = c->f[3].u;
c->r[31] = c->r[7];
c->r[27] = c->r[3];
c->r[28] = c->r[4];
c->r[29] = c->r[5];
c->r[6] = c->r[1] + (uint32_t)12;
c->r[7] = c->r[1] + (uint32_t)8;
c->lr = 0x80299E90u; fn_8029991C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A8B4; }
{ uint32_t ea = (c->r[29] + (uint32_t)584); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)172); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)588); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)176); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)592); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)172); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)180); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[30]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)184); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)188); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)188); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)644); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)180); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)652); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)644); psq_load(c, ea, 2, 0, 0); }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)652); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[29].d, c->f[29].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[29], c->ps1[29], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80299F70; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80299F34; }
c->f[31].u = c->f[4].u;
goto L_80299F58;
L_80299F34:
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_80299F58:
{ uint32_t ea = (c->r[29] + (uint32_t)644); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)652); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)644); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)652); psq_store(c, ea, 0, 1, 0); } 
L_80299F70:
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-1;
c->r[3] = 0x400u;
{ uint32_t ea = (c->r[29] + (uint32_t)644); psq_load(c, ea, 1, 0, 0); }
c->r[4] = 0x0u;
{ double v = (double)(float)(c->f[25].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)652); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)644); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)652); psq_store(c, ea, 0, 1, 0); } 
c->r[0] = LD32((c->r[29] + (uint32_t)1396));
c->r[5] = LD32((c->r[29] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80299FC8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[29] + (uint32_t)652); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)648); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)644); STF32(ea, c->f[0].d); } 
L_80299FC8:
{ uint32_t ea = c->r[30]; psq_load(c, ea, 6, 0, 0); }
c->r[4] = c->r[1] + (uint32_t)160;
{ uint32_t ea = (c->r[29] + (uint32_t)584); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)124;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->r[5] = c->r[1] + (uint32_t)184;
{ double v0 = (double)(float)(c->f[6].d - c->f[1].d), v1 = (double)(float)(c->ps1[6] - c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[28] + (uint32_t)932); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[26].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[28] + (uint32_t)1044); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[28] + (uint32_t)1040); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[4].d + c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 5, 0, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v = (double)(float)(c->f[4].d * c->f[3].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)8); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)592); psq_load(c, ea, 3, 1, 0); }
{ double v = (double)(float)(c->f[2].d * c->f[5].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v0 = (double)(float)(c->f[4].d - c->f[3].d), v1 = (double)(float)(c->ps1[4] - c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v = (double)(float)(c->f[5].d * c->f[1].d); c->f[26].d = v; c->ps1[26] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 2, 1, 0); } 
{ uint32_t ea = (c->r[28] + (uint32_t)584); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[6].d - c->f[1].d), v1 = (double)(float)(c->ps1[6] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)148); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[28] + (uint32_t)592); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[1].d), v1 = (double)(float)(c->ps1[4] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)128); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)156); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)124); STF32(ea, c->f[0].d); } 
c->lr = 0x8029A050u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 2, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)124;
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 0, 0, 0); }
c->r[4] = c->r[1] + (uint32_t)148;
{ uint32_t ea = (c->r[1] + (uint32_t)192); psq_load(c, ea, 1, 1, 0); }
c->r[5] = c->r[1] + (uint32_t)172;
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)192); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x8029A080u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)172); psq_load(c, ea, 2, 0, 0); }
c->r[3] = c->r[29] + (uint32_t)776;
{ uint32_t ea = (c->r[28] + (uint32_t)608); psq_load(c, ea, 0, 0, 0); }
c->r[4] = c->r[1] + (uint32_t)160;
{ uint32_t ea = (c->r[1] + (uint32_t)180); psq_load(c, ea, 1, 1, 0); }
c->r[5] = c->r[1] + (uint32_t)112;
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)172); psq_store(c, ea, 0, 0, 0); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[0].d), v1 = (double)(float)(c->ps1[3] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[28] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)180); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)144); psq_store(c, ea, 1, 1, 0); } 
c->lr = 0x8029A0C8u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)112;
c->lr = 0x8029A0D0u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[29] + (uint32_t)780); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)164); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[29] + (uint32_t)776); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)160); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x8029A0F8u; fn_80026AE0(c);
c->f[2].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->f[1].d = c->ps1[1] = 0x1.6800000000000p+7;
c->f[0].d = c->ps1[0] = 0x1.920c4a0000000p+1;
c->r[5] = 0x100000u;
c->r[3] = LD32((c->r[28] + (uint32_t)1392));
c->r[4] = 0x0u;
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[0] = LD32((c->r[28] + (uint32_t)1396));
c->r[3] = c->r[3] & c->r[5];
c->r[0] = c->r[0] & c->r[4];
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[24].d = v; c->ps1[24] = v;  }
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A4A8; }
c->r[0] = LD32((c->r[29] + (uint32_t)1396));
c->r[3] = LD32((c->r[29] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[3] & c->r[5];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A4A8; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(0))) { goto L_8029A4A8; }
c->f[0].d = c->ps1[0] = 0x1.6800000000000p+5;
c->cr[0] = FCMP(c->f[24].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029A4A8; }
c->f[0].d = c->ps1[0] = 0x1.0e00000000000p+7;
c->cr[0] = FCMP(c->f[24].d, c->f[0].d);
if ((!CRB(0))) { goto L_8029A4A8; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d = c->ps1[2] = 0x1.0400000000000p+7;
c->f[0].d = c->ps1[0] = 0x1.2c00000000000p+8;
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029A198; }
c->f[2].u = c->f[0].u;
L_8029A198:
{ uint32_t ea = (c->r[27] + (uint32_t)932); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)100;
{ uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)196;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = c->r[31]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = c->r[1] + (uint32_t)88;
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-4;
{ double v = (double)(float)(c->f[1].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)204); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)196); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)576); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = c->r[30]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)572); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)108); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); STF32(ea, c->f[0].d); } 
c->lr = 0x8029A20Cu; fn_800AA504(c);
{ uint32_t ea = (c->r[29] + (uint32_t)716); psq_load(c, ea, 1, 0, 0); }
c->r[3] = 0x10u;
{ uint32_t ea = (c->r[1] + (uint32_t)196); psq_load(c, ea, 0, 0, 0); }
c->r[4] = 0x0u;
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)716); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)724); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)204); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)724); psq_store(c, ea, 0, 1, 0); } 
c->r[0] = LD32((c->r[29] + (uint32_t)1396));
c->r[5] = LD32((c->r[29] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A288; }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_8029A278; }
c->r[3] = LD32((c->r[29] + (uint32_t)236));
c->r[4] = 0x5u;
c->r[5] = 0x0u;
c->lr = 0x8029A274u; fn_802A8B14(c);
goto L_8029A288;
L_8029A278:
c->r[3] = LD32((c->r[29] + (uint32_t)236));
c->r[4] = 0xCu;
c->r[5] = 0x0u;
c->lr = 0x8029A288u; fn_802A8B14(c);
L_8029A288:
c->r[0] = LD32((c->r[27] + (uint32_t)1400));
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
if ((!CRB(2))) { goto L_8029A8B4; }
{ uint32_t ea = (c->r[28] + (uint32_t)572); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[29] + (uint32_t)572); psq_load(c, ea, 0, 0, 0); }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[28] + (uint32_t)580); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)580); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ double v0 = (double)(float)(fma(c->f[27].d, c->f[27].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[27], c->ps1[27], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8029A33C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8029A300; }
c->f[28].u = c->f[4].u;
goto L_8029A324;
L_8029A300:
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[28].u = c->f[0].u;
L_8029A324:
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_store(c, ea, 0, 1, 0); } 
L_8029A33C:
c->r[3] = c->r[29] + (uint32_t)776;
c->r[4] = c->r[1] + (uint32_t)76;
c->r[5] = c->r[1] + (uint32_t)64;
c->lr = 0x8029A34Cu; fn_800AA504(c);
c->r[3] = LD32((c->r[27] + (uint32_t)200));
c->r[4] = LD8((c->r[27] + (uint32_t)1459));
c->lr = 0x8029A358u; fn_802C6368(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A8B4; }
c->r[3] = LD32((c->r[27] + (uint32_t)240));
c->r[0] = LD16((c->r[3] + (uint32_t)18));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_8029A8B4; }
c->cr[0] = FCMP(c->f[25].d, c->f[26].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8029A410; }
c->r[4] = LD8((c->r[27] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)128));
c->lr = 0x8029A394u; fn_802B8CC8(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A8B4; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8029A3D4; }
c->r[0] = LD8((c->r[29] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)128));
c->r[0] = LD32((c->r[4] + (uint32_t)16));
c->r[0] = c->r[0] | 0x10u;
ST32((c->r[4] + (uint32_t)16), c->r[0]); 
goto L_8029A3F4;
L_8029A3D4:
c->r[0] = LD8((c->r[29] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)128));
c->r[0] = LD32((c->r[4] + (uint32_t)16));
c->r[0] = c->r[0] | 0x20u;
ST32((c->r[4] + (uint32_t)16), c->r[0]); 
L_8029A3F4:
c->r[0] = LD8((c->r[29] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029A40Cu; fn_802BDC04(c);
goto L_8029A8B4;
L_8029A410:
c->r[4] = LD8((c->r[27] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)128));
c->lr = 0x8029A428u; fn_802B8B2C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A8B4; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029A468; }
c->r[3] = LD8((c->r[29] + (uint32_t)1459));
c->r[0] = 0x4000000u;
c->r[4]=p32(GetKartCtrl());
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[4], y = c->r[3], r = x + y; c->r[3] = r; }
c->r[5] = LD32((c->r[3] + (uint32_t)128));
c->r[4] = LD32((c->r[5] + (uint32_t)16));
c->r[0] = c->r[4] | c->r[0];
ST32((c->r[5] + (uint32_t)16), c->r[0]); 
goto L_8029A48C;
L_8029A468:
c->r[3] = LD8((c->r[29] + (uint32_t)1459));
c->r[0] = 0x2000000u;
c->r[4]=p32(GetKartCtrl());
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[4], y = c->r[3], r = x + y; c->r[3] = r; }
c->r[5] = LD32((c->r[3] + (uint32_t)128));
c->r[4] = LD32((c->r[5] + (uint32_t)16));
c->r[0] = c->r[4] | c->r[0];
ST32((c->r[5] + (uint32_t)16), c->r[0]); 
L_8029A48C:
c->r[0] = LD8((c->r[29] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029A4A4u; fn_802BDC34(c);
goto L_8029A8B4;
L_8029A4A8:
c->r[0] = LD32((c->r[29] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[29] + (uint32_t)1392));
c->r[3] = 0x10u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A4E4; }
c->r[3] = LD32((c->r[29] + (uint32_t)236));
c->r[4] = 0x5u;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
c->lr = 0x8029A4E4u; fn_802A8B14(c);
L_8029A4E4:
c->r[0] = LD32((c->r[28] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[3] = LD32((c->r[28] + (uint32_t)1392));
c->r[5] = 0x100000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[3] & c->r[5];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A76C; }
c->r[0] = LD32((c->r[29] + (uint32_t)1396));
c->r[3] = LD32((c->r[29] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[3] & c->r[5];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A76C; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
c->cr[0] = FCMP(c->f[29].d, c->f[30].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_8029A76C; }
c->f[0].d = c->ps1[0] = 0x1.6800000000000p+5;
c->cr[0] = FCMP(c->f[24].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029A76C; }
c->f[0].d = c->ps1[0] = 0x1.0e00000000000p+7;
c->cr[0] = FCMP(c->f[24].d, c->f[0].d);
if ((!CRB(0))) { goto L_8029A76C; }
c->r[0] = LD32((c->r[27] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A76C; }
{ uint32_t ea = (c->r[28] + (uint32_t)572); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[29] + (uint32_t)572); psq_load(c, ea, 0, 0, 0); }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[28] + (uint32_t)580); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)580); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)60); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ double v0 = (double)(float)(fma(c->f[27].d, c->f[27].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[27], c->ps1[27], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8029A604; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8029A5C8; }
c->f[28].u = c->f[4].u;
goto L_8029A5EC;
L_8029A5C8:
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[28].u = c->f[0].u;
L_8029A5EC:
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)60); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); psq_store(c, ea, 0, 1, 0); } 
L_8029A604:
c->r[3] = c->r[29] + (uint32_t)776;
c->r[4] = c->r[1] + (uint32_t)52;
c->r[5] = c->r[1] + (uint32_t)40;
c->lr = 0x8029A614u; fn_800AA504(c);
c->r[3] = LD32((c->r[27] + (uint32_t)200));
c->r[4] = LD8((c->r[27] + (uint32_t)1459));
c->lr = 0x8029A620u; fn_802C6368(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A76C; }
c->r[3] = LD32((c->r[27] + (uint32_t)240));
c->r[0] = LD16((c->r[3] + (uint32_t)18));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_8029A76C; }
c->cr[0] = FCMP(c->f[30].d, c->f[29].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8029A6D8; }
c->r[4] = LD8((c->r[27] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)128));
c->lr = 0x8029A65Cu; fn_802B8CC8(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A76C; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8029A69C; }
c->r[0] = LD8((c->r[29] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)128));
c->r[0] = LD32((c->r[4] + (uint32_t)16));
c->r[0] = c->r[0] | 0x10u;
ST32((c->r[4] + (uint32_t)16), c->r[0]); 
goto L_8029A6BC;
L_8029A69C:
c->r[0] = LD8((c->r[29] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)128));
c->r[0] = LD32((c->r[4] + (uint32_t)16));
c->r[0] = c->r[0] | 0x20u;
ST32((c->r[4] + (uint32_t)16), c->r[0]); 
L_8029A6BC:
c->r[0] = LD8((c->r[29] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029A6D4u; fn_802BDC04(c);
goto L_8029A76C;
L_8029A6D8:
c->r[4] = LD8((c->r[27] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)128));
c->lr = 0x8029A6F0u; fn_802B8B2C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A76C; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8029A730; }
c->r[3] = LD8((c->r[29] + (uint32_t)1459));
c->r[0] = 0x4000000u;
c->r[4]=p32(GetKartCtrl());
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[4], y = c->r[3], r = x + y; c->r[3] = r; }
c->r[5] = LD32((c->r[3] + (uint32_t)128));
c->r[4] = LD32((c->r[5] + (uint32_t)16));
c->r[0] = c->r[4] | c->r[0];
ST32((c->r[5] + (uint32_t)16), c->r[0]); 
goto L_8029A754;
L_8029A730:
c->r[3] = LD8((c->r[29] + (uint32_t)1459));
c->r[0] = 0x2000000u;
c->r[4]=p32(GetKartCtrl());
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[4], y = c->r[3], r = x + y; c->r[3] = r; }
c->r[5] = LD32((c->r[3] + (uint32_t)128));
c->r[4] = LD32((c->r[5] + (uint32_t)16));
c->r[0] = c->r[4] | c->r[0];
ST32((c->r[5] + (uint32_t)16), c->r[0]); 
L_8029A754:
c->r[0] = LD8((c->r[29] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x8029A76Cu; fn_802BDC34(c);
L_8029A76C:
{ uint32_t ea = (c->r[1] + (uint32_t)140); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[4].d * c->f[3].d), v1 = (double)(float)(c->ps1[4] * c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = c->r[31]; psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[27] + (uint32_t)932); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(fma(c->f[2].d, c->f[3].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[3], c->ps1[4])); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v0 = (double)(float)(c->f[3].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v = (double)(float)(c->f[26].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(fma(c->f[31].d, c->f[25].d, -c->f[2].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[25].d = v; c->ps1[25] = v;  }
c->cr[0] = FCMP(c->f[25].d, c->f[0].d);
if ((CRB(0))) { goto L_8029A8B4; }
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
c->cr[0] = FCMP(c->f[25].d, c->f[0].d);
if ((!CRB(0))) { goto L_8029A7B4; }
c->f[25].u = c->f[0].u;
L_8029A7B4:
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
c->r[0] = 0xCu;
{ double v = (double)(float)(c->f[25].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)208); ST64(ea, c->f[0].u); } 
c->r[6] = LD32((c->r[1] + (uint32_t)212));
c->r[3] = c->r[6] & 0xFFFFu;
{ int32_t x = (int32_t)c->r[3], y = (int32_t)c->r[0]; int bad = (y == 0) || (x == INT32_MIN && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
c->r[6] = c->r[0] & 0xFFFFu;
c->cr[0] = CMPU(c->r[6], 0xCu);
if ((!CRB(1))) { goto L_8029A7E4; }
c->r[6] = 0xCu;
L_8029A7E4:
c->r[0] = LD32((c->r[29] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[29] + (uint32_t)1392));
c->r[3] = 0x10u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8029A820; }
c->r[3] = LD32((c->r[29] + (uint32_t)236));
c->r[4] = c->r[6] & 0xFFu;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
c->lr = 0x8029A820u; fn_802A8B14(c);
L_8029A820:
{ uint32_t ea = (c->r[27] + (uint32_t)932); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)28;
{ uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)196;
{ double v = (double)(float)(c->f[25].d * c->f[0].d); c->f[25].d = v; c->ps1[25] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = c->r[31]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = c->r[1] + (uint32_t)16;
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-4;
{ double v = (double)(float)(c->f[1].d * c->f[25].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[25].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[25].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)204); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)196); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)576); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = c->r[30]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)572); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
c->lr = 0x8029A894u; fn_800AA504(c);
{ uint32_t ea = (c->r[29] + (uint32_t)716); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)196); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)716); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)724); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)204); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)724); psq_store(c, ea, 0, 1, 0); } 
L_8029A8B4:
{ uint32_t ea = (c->r[1] + (uint32_t)360); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)352); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)344); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)336); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)328); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)320); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)304); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)296); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)288); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)272); c->f[26].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_load(c, ea, 25, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)256); c->f[25].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_load(c, ea, 24, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)240); c->f[24].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)220); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
c->r[0] = LD32((c->r[1] + (uint32_t)372));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)368;
RET();
}
static void fn_8029991C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->r[11] = 0x40000u;
c->r[10] = 0x0u;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[4];
c->r[4] = LD32((c->r[4] + (uint32_t)1392));
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[9] = c->r[4] & c->r[11];
c->r[8] = c->r[0] & c->r[10];
c->r[9] = c->r[9] ^ c->r[10];
c->r[8] = c->r[8] ^ c->r[10];
c->r[8] = c->r[9] | c->r[8]; SET_CR0(c->r[8]);
if ((!CRB(2))) { goto L_80299994; }
c->r[8] = LD32((c->r[5] + (uint32_t)1396));
c->r[9] = LD32((c->r[5] + (uint32_t)1392));
c->r[8] = c->r[8] & c->r[10];
c->r[9] = c->r[9] & c->r[11];
c->r[9] = c->r[9] ^ c->r[10];
c->r[8] = c->r[8] ^ c->r[10];
c->r[8] = c->r[9] | c->r[8]; SET_CR0(c->r[8]);
if ((CRB(2))) { goto L_80299994; }
c->r[3] = LD32((c->r[5] + (uint32_t)236));
c->r[4] = 0x5u;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
c->lr = 0x8029998Cu; fn_802A8B14(c);
c->r[3] = 0x1u;
goto L_80299E04;
L_80299994:
c->r[8] = 0x40000u;
c->r[11] = 0x0u;
c->r[8] = c->r[8] + (uint32_t)16388;
c->r[9] = c->r[4] & c->r[8];
c->r[8] = c->r[0] & c->r[11];
c->r[9] = c->r[9] ^ c->r[11];
c->r[8] = c->r[8] ^ c->r[11];
c->r[8] = c->r[9] | c->r[8]; SET_CR0(c->r[8]);
if ((!CRB(2))) { goto L_802999F8; }
c->r[8] = LD32((c->r[5] + (uint32_t)1396));
c->r[9] = 0x4004u;
c->r[10] = LD32((c->r[5] + (uint32_t)1392));
c->r[8] = c->r[8] & c->r[11];
c->r[9] = c->r[10] & c->r[9];
c->r[9] = c->r[9] ^ c->r[11];
c->r[8] = c->r[8] ^ c->r[11];
c->r[8] = c->r[9] | c->r[8]; SET_CR0(c->r[8]);
if ((CRB(2))) { goto L_802999F8; }
c->r[3] = LD32((c->r[5] + (uint32_t)236));
c->r[4] = 0x5u;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
c->lr = 0x802999F0u; fn_802A8B14(c);
c->r[3] = 0x1u;
goto L_80299E04;
L_802999F8:
c->r[8] = LD32((c->r[31] + (uint32_t)216));
c->r[8] = LD8((c->r[8] + (uint32_t)4));
c->r[8] = c->r[8] & 0x1u; SET_CR0(c->r[8]);
if ((CRB(2))) { goto L_80299A34; }
c->r[8] = LD32((c->r[5] + (uint32_t)216));
c->r[8] = LD8((c->r[8] + (uint32_t)4));
c->r[8] = c->r[8] & 0x1u; SET_CR0(c->r[8]);
if ((!CRB(2))) { goto L_80299A34; }
c->r[3] = LD32((c->r[5] + (uint32_t)236));
c->r[4] = 0x5u;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
c->lr = 0x80299A2Cu; fn_802A8B14(c);
c->r[3] = 0x1u;
goto L_80299E04;
L_80299A34:
c->r[8] = LD32((c->r[31] + (uint32_t)204));
c->r[8] = LD16((c->r[8] + (uint32_t)4));
c->r[8] = c->r[8] & 0x170u; SET_CR0(c->r[8]);
if ((CRB(2))) { goto L_80299A70; }
c->r[8] = LD32((c->r[5] + (uint32_t)204));
c->r[8] = LD16((c->r[8] + (uint32_t)4));
c->r[8] = c->r[8] & 0x170u; SET_CR0(c->r[8]);
if ((!CRB(2))) { goto L_80299A70; }
c->r[3] = LD32((c->r[5] + (uint32_t)236));
c->r[4] = 0x5u;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
c->lr = 0x80299A68u; fn_802A8B14(c);
c->r[3] = 0x1u;
goto L_80299E04;
L_80299A70:
c->r[9] = 0x100000u;
c->r[8] = 0x0u;
c->r[4] = c->r[4] & c->r[9];
c->r[0] = c->r[0] & c->r[8];
c->r[4] = c->r[4] ^ c->r[8];
c->r[0] = c->r[0] ^ c->r[8];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80299ACC; }
c->r[0] = LD32((c->r[5] + (uint32_t)1396));
c->r[4] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[8];
c->r[4] = c->r[4] & c->r[9];
c->r[4] = c->r[4] ^ c->r[8];
c->r[0] = c->r[0] ^ c->r[8];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80299ACC; }
c->r[3] = LD32((c->r[5] + (uint32_t)236));
c->r[4] = 0x5u;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
c->lr = 0x80299AC4u; fn_802A8B14(c);
c->r[3] = 0x1u;
goto L_80299E04;
L_80299ACC:
{ uint32_t ea = (c->r[31] + (uint32_t)1056); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)1056); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = c->r[6]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80299AF8; }
{ uint32_t ea = c->r[6]; STF32(ea, c->f[0].d); } 
goto L_80299B04;
L_80299AF8:
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+0;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[6]; STF32(ea, c->f[0].d); } 
L_80299B04:
{ uint32_t ea = (c->r[5] + (uint32_t)1056); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1056); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = c->r[7]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = c->r[7]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80299B30; }
{ uint32_t ea = c->r[7]; STF32(ea, c->f[0].d); } 
goto L_80299B3C;
L_80299B30:
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+0;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[7]; STF32(ea, c->f[0].d); } 
L_80299B3C:
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[10] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[11] = 0x40000u;
c->r[8] = c->r[0] & c->r[10];
c->r[9] = c->r[4] & c->r[11];
c->r[9] = c->r[9] ^ c->r[10];
c->r[8] = c->r[8] ^ c->r[10];
c->r[8] = c->r[9] | c->r[8]; SET_CR0(c->r[8]);
if ((CRB(2))) { goto L_80299C00; }
c->r[8] = LD32((c->r[5] + (uint32_t)1396));
c->r[9] = LD32((c->r[5] + (uint32_t)1392));
c->r[8] = c->r[8] & c->r[10];
c->r[9] = c->r[9] & c->r[11];
c->r[9] = c->r[9] ^ c->r[10];
c->r[8] = c->r[8] ^ c->r[10];
c->r[8] = c->r[9] | c->r[8]; SET_CR0(c->r[8]);
if ((!CRB(2))) { goto L_80299C00; }
c->f[1].d = c->ps1[1] = 0x1.8000000000000p+1;
c->r[4] = 0x2u;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = c->r[6]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = c->r[7]; STF32(ea, c->f[0].d); } 
c->r[0] = LD16((c->r[5] + (uint32_t)1424));
c->r[0] = c->r[0] | 0x10u;
ST16((c->r[5] + (uint32_t)1424), c->r[0]); 
ST32((c->r[5] + (uint32_t)268), c->r[31]); 
c->r[3] = LD32((c->r[3] + (uint32_t)236));
c->lr = 0x80299BB0u; fn_802A8AAC(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x10u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80299BF8; }
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3] = 0x10000u;
c->r[5]=p32(GetKartCtrl());
c->r[4] = c->r[3] + (uint32_t)90;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x80299BF8u; fn_802BD9F0(c);
L_80299BF8:
c->r[3] = 0x0u;
goto L_80299E04;
L_80299C00:
c->r[10] = 0x4000u;
c->r[9] = 0x0u;
c->r[8] = c->r[4] & c->r[10];
c->r[3] = c->r[0] & c->r[9];
c->r[8] = c->r[8] ^ c->r[9];
c->r[3] = c->r[3] ^ c->r[9];
c->r[3] = c->r[8] | c->r[3]; SET_CR0(c->r[3]);
if ((CRB(2))) { goto L_80299C74; }
c->r[3] = LD32((c->r[5] + (uint32_t)1396));
c->r[8] = LD32((c->r[5] + (uint32_t)1392));
c->r[3] = c->r[3] & c->r[9];
c->r[8] = c->r[8] & c->r[10];
c->r[8] = c->r[8] ^ c->r[9];
c->r[3] = c->r[3] ^ c->r[9];
c->r[3] = c->r[8] | c->r[3]; SET_CR0(c->r[3]);
if ((!CRB(2))) { goto L_80299C74; }
c->f[1].d = c->ps1[1] = 0x1.8000000000000p+1;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = c->r[6]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = c->r[7]; STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[5] + (uint32_t)204));
c->r[0] = LD16((c->r[3] + (uint32_t)4));
c->r[0] = c->r[0] | 0x2u;
ST16((c->r[3] + (uint32_t)4), c->r[0]); 
ST32((c->r[5] + (uint32_t)268), c->r[31]); 
c->r[3] = LD32((c->r[5] + (uint32_t)192));
c->lr = 0x80299C6Cu; fn_802C44B0(c);
c->r[3] = 0x0u;
goto L_80299E04;
L_80299C74:
c->r[3] = LD32((c->r[31] + (uint32_t)216));
c->r[3] = LD8((c->r[3] + (uint32_t)4));
c->r[3] = c->r[3] & 0x1u; SET_CR0(c->r[3]);
if ((!CRB(2))) { goto L_80299CB4; }
c->r[3] = LD32((c->r[5] + (uint32_t)216));
c->r[3] = LD8((c->r[3] + (uint32_t)4));
c->r[3] = c->r[3] & 0x1u; SET_CR0(c->r[3]);
if ((CRB(2))) { goto L_80299CB4; }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+2;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = c->r[6]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = c->r[7]; STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[5] + (uint32_t)220));
c->lr = 0x80299CACu; fn_802C82FC(c);
c->r[3] = 0x0u;
goto L_80299E04;
L_80299CB4:
c->r[10] = 0x4u;
c->r[9] = 0x0u;
c->r[8] = c->r[4] & c->r[10];
c->r[3] = c->r[0] & c->r[9];
c->r[8] = c->r[8] ^ c->r[9];
c->r[3] = c->r[3] ^ c->r[9];
c->r[3] = c->r[8] | c->r[3]; SET_CR0(c->r[3]);
if ((CRB(2))) { goto L_80299D1C; }
c->r[3] = LD32((c->r[5] + (uint32_t)1396));
c->r[8] = LD32((c->r[5] + (uint32_t)1392));
c->r[3] = c->r[3] & c->r[9];
c->r[8] = c->r[8] & c->r[10];
c->r[8] = c->r[8] ^ c->r[9];
c->r[3] = c->r[3] ^ c->r[9];
c->r[3] = c->r[8] | c->r[3]; SET_CR0(c->r[3]);
if ((!CRB(2))) { goto L_80299D1C; }
c->f[1].d = c->ps1[1] = 0x1.8000000000000p+1;
c->r[3] = 0x0u;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = c->r[6]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = c->r[7]; STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[5] + (uint32_t)204));
c->r[0] = LD16((c->r[4] + (uint32_t)4));
c->r[0] = c->r[0] | 0x4u;
ST16((c->r[4] + (uint32_t)4), c->r[0]); 
goto L_80299E04;
L_80299D1C:
c->r[10] = 0x4004u;
c->r[9] = 0x0u;
c->r[8] = c->r[4] & c->r[10];
c->r[3] = c->r[0] & c->r[9];
c->r[8] = c->r[8] ^ c->r[9];
c->r[3] = c->r[3] ^ c->r[9];
c->r[3] = c->r[8] | c->r[3]; SET_CR0(c->r[3]);
if ((CRB(2))) { goto L_80299D70; }
c->r[3] = LD32((c->r[5] + (uint32_t)1396));
c->r[8] = LD32((c->r[5] + (uint32_t)1392));
c->r[3] = c->r[3] & c->r[9];
c->r[8] = c->r[8] & c->r[10];
c->r[8] = c->r[8] ^ c->r[9];
c->r[3] = c->r[3] ^ c->r[9];
c->r[3] = c->r[8] | c->r[3]; SET_CR0(c->r[3]);
if ((CRB(2))) { goto L_80299D70; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+1;
c->r[3] = 0x0u;
{ uint32_t ea = c->r[6]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[7]; STF32(ea, c->f[0].d); } 
goto L_80299E04;
L_80299D70:
c->r[3] = LD32((c->r[31] + (uint32_t)204));
c->r[3] = LD16((c->r[3] + (uint32_t)4));
c->r[3] = c->r[3] & 0x170u; SET_CR0(c->r[3]);
if ((!CRB(2))) { goto L_80299DA8; }
c->r[3] = LD32((c->r[5] + (uint32_t)204));
c->r[3] = LD16((c->r[3] + (uint32_t)4));
c->r[3] = c->r[3] & 0x170u; SET_CR0(c->r[3]);
if ((CRB(2))) { goto L_80299DA8; }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+1;
c->r[3] = 0x0u;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = c->r[6]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = c->r[7]; STF32(ea, c->f[0].d); } 
goto L_80299E04;
L_80299DA8:
c->r[9] = 0x100000u;
c->r[8] = 0x0u;
c->r[3] = c->r[4] & c->r[9];
c->r[0] = c->r[0] & c->r[8];
c->r[3] = c->r[3] ^ c->r[8];
c->r[0] = c->r[0] ^ c->r[8];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80299E00; }
c->r[0] = LD32((c->r[5] + (uint32_t)1396));
c->r[3] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[8];
c->r[3] = c->r[3] & c->r[9];
c->r[3] = c->r[3] ^ c->r[8];
c->r[0] = c->r[0] ^ c->r[8];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80299E00; }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+1;
c->r[3] = 0x0u;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = c->r[6]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = c->r[7]; STF32(ea, c->f[0].d); } 
goto L_80299E04;
L_80299E00:
c->r[3] = 0x0u;
L_80299E04:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802C5E14(CPU* c) {
c->r[6]=p32(GetKartCtrl());
c->r[3] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[0] = ROTL(c->r[5], 2) & 0xFFFFFFFCu;
c->r[4] = c->r[6] + (uint32_t)160;
c->r[3] = LD32((c->r[4] + c->r[3]));
c->r[4] = LD32((c->r[4] + c->r[0]));
c->r[5] = LD32((c->r[3] + (uint32_t)188));
c->r[0] = LD8((c->r[5] + (uint32_t)20));
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5E44; }
c->r[3] = 0x1u;
RET();
L_802C5E44:
c->r[5] = LD32((c->r[4] + (uint32_t)188));
c->r[0] = LD8((c->r[5] + (uint32_t)20));
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5E5C; }
c->r[3] = 0x1u;
RET();
L_802C5E5C:
c->r[5] = LD32((c->r[3] + (uint32_t)228));
c->r[0] = LD8((c->r[5] + (uint32_t)8));
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5E74; }
c->r[3] = 0x1u;
RET();
L_802C5E74:
c->r[5] = LD32((c->r[4] + (uint32_t)228));
c->r[0] = LD8((c->r[5] + (uint32_t)8));
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5E8C; }
c->r[3] = 0x1u;
RET();
L_802C5E8C:
c->r[5] = LD32((c->r[3] + (uint32_t)232));
c->r[0] = LD8((c->r[5] + (uint32_t)12));
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5EA4; }
c->r[3] = 0x1u;
RET();
L_802C5EA4:
c->r[5] = LD32((c->r[4] + (uint32_t)232));
c->r[0] = LD8((c->r[5] + (uint32_t)12));
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5EBC; }
c->r[3] = 0x1u;
RET();
L_802C5EBC:
c->r[5] = LD32((c->r[3] + (uint32_t)1400));
c->r[0] = c->r[5] & 0x10u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5ED0; }
c->r[3] = 0x1u;
RET();
L_802C5ED0:
c->r[6] = LD32((c->r[4] + (uint32_t)1400));
c->r[0] = c->r[6] & 0x10u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5EE4; }
c->r[3] = 0x1u;
RET();
L_802C5EE4:
c->r[0] = c->r[5] & 0x8000u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5EF4; }
c->r[3] = 0x1u;
RET();
L_802C5EF4:
c->r[0] = c->r[6] & 0x8000u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5F04; }
c->r[3] = 0x1u;
RET();
L_802C5F04:
c->r[0] = c->r[5] & 0x2000u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802C5F14; }
c->r[3] = 0x1u;
RET();
L_802C5F14:
c->r[0] = c->r[6] & 0x2000u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802C5F24; }
c->r[3] = 0x1u;
RET();
L_802C5F24:
c->r[0] = c->r[5] & 0x400u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5F34; }
c->r[3] = 0x1u;
RET();
L_802C5F34:
c->r[0] = c->r[6] & 0x400u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5F44; }
c->r[3] = 0x1u;
RET();
L_802C5F44:
c->r[5] = LD32((c->r[3] + (uint32_t)200));
c->r[3] = 0x400000u;
c->r[0] = 0x1001u;
c->r[7] = 0x0u;
c->r[8] = LD32(c->r[5]);
c->r[5] = LD32((c->r[8] + (uint32_t)1396));
c->r[6] = LD32((c->r[8] + (uint32_t)1392));
c->r[0] = c->r[5] & c->r[0];
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[7];
c->r[0] = c->r[0] ^ c->r[7];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5F80; }
c->r[7] = 0x1u;
goto L_802C5FE4;
L_802C5F80:
c->r[3] = LD32((c->r[8] + (uint32_t)184));
c->r[0] = LD8((c->r[3] + (uint32_t)8));
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802C5FA0; }
c->r[3] = LD32((c->r[8] + (uint32_t)180));
c->r[0] = LD8((c->r[3] + (uint32_t)116));
c->r[5] = c->r[0] & 0x20u; SET_CR0(c->r[5]);
if ((CRB(2))) { goto L_802C5FA8; }
L_802C5FA0:
c->r[7] = 0x1u;
goto L_802C5FE4;
L_802C5FA8:
c->r[3] = LD32((c->r[8] + (uint32_t)228));
c->r[0] = LD8((c->r[3] + (uint32_t)8));
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5FC0; }
c->r[7] = 0x1u;
goto L_802C5FE4;
L_802C5FC0:
c->r[3] = LD32((c->r[8] + (uint32_t)232));
c->r[0] = LD8((c->r[3] + (uint32_t)12));
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C5FD8; }
c->r[7] = 0x1u;
goto L_802C5FE4;
L_802C5FD8:
c->cr[0] = CMPS((int32_t)c->r[5], 0);
if ((CRB(2))) { goto L_802C5FE4; }
c->r[7] = 0x1u;
L_802C5FE4:
c->r[0] = c->r[7] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802C6094; }
c->r[4] = LD32((c->r[4] + (uint32_t)200));
c->r[3] = 0x400000u;
c->r[0] = 0x1001u;
c->r[6] = 0x0u;
c->r[7] = LD32(c->r[4]);
c->r[4] = LD32((c->r[7] + (uint32_t)1396));
c->r[5] = LD32((c->r[7] + (uint32_t)1392));
c->r[0] = c->r[4] & c->r[0];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[6];
c->r[0] = c->r[0] ^ c->r[6];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C6028; }
c->r[6] = 0x1u;
goto L_802C608C;
L_802C6028:
c->r[3] = LD32((c->r[7] + (uint32_t)184));
c->r[0] = LD8((c->r[3] + (uint32_t)8));
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802C6048; }
c->r[3] = LD32((c->r[7] + (uint32_t)180));
c->r[0] = LD8((c->r[3] + (uint32_t)116));
c->r[4] = c->r[0] & 0x20u; SET_CR0(c->r[4]);
if ((CRB(2))) { goto L_802C6050; }
L_802C6048:
c->r[6] = 0x1u;
goto L_802C608C;
L_802C6050:
c->r[3] = LD32((c->r[7] + (uint32_t)228));
c->r[0] = LD8((c->r[3] + (uint32_t)8));
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C6068; }
c->r[6] = 0x1u;
goto L_802C608C;
L_802C6068:
c->r[3] = LD32((c->r[7] + (uint32_t)232));
c->r[0] = LD8((c->r[3] + (uint32_t)12));
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C6080; }
c->r[6] = 0x1u;
goto L_802C608C;
L_802C6080:
c->cr[0] = CMPS((int32_t)c->r[4], 0);
if ((CRB(2))) { goto L_802C608C; }
c->r[6] = 0x1u;
L_802C608C:
c->r[0] = c->r[6] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C609C; }
L_802C6094:
c->r[3] = 0x1u;
RET();
L_802C609C:
c->r[3] = 0x0u;
RET();
}
static void fn_802A212C(CPU* c) {
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
RET();
}
static void fn_800AA4A0(CPU* c) {
c->f[4].d = c->ps1[4] = 0x1.0000000000000p-1;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v0 = (double)(float)(fma(c->f[1].d, c->f[1].d, c->f[0].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[1], c->ps1[0])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[0]), v1 = (double)(float)(c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((CRB(2))) { goto L_800AA4E0; }
{ double v = ddCameraGekkoSeedForView(c->f[1].d); c->f[0].d = v;  }
c->f[3].d = c->ps1[3] = 0x1.8000000000000p+1;
{ double v = (double)(float)(ddCamGekkoSeedSquare(c->f[0].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(-fma(c->f[2].d, c->f[1].d, -c->f[3].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_800AA4E0:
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
static void fn_802A2270(CPU* c) {
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A2294; }
{ double v = ddCameraGekkoSeedForView(c->f[1].d); c->f[0].d = v;  }
{ double v = c->f[1].d * c->f[0].d; c->f[0].d = v;  }
{ double v = (double)(float)c->f[0].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
L_802A2294:
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
// GM4P01 8029C5C4..8029C627. 802C5E14 is a read-only veto.
// Reject only strictly separated pairs before building the lifted stack.
// At exact tangency, pass through to the complete directed collision path.
static_assert(__builtin_offsetof(KartBody,mPrevPos)==584 &&
              __builtin_offsetof(KartBody,_3a8)==936,"PAL pair offsets");
static inline bool separated123(const KartBody*a,const KartBody*b){
    const float r=a->_3a8+b->_3a8;
    const auto &p=a->mPrevPos,&q=b->mPrevPos;
    const float x=p.x-q.x;
    if(x>r||x< -r)return true;
    const float y=p.y-q.y;
    if(y>r||y< -r)return true;
    const float z=p.z-q.z;
    return z>r||z< -r;
}
static __attribute__((noinline)) bool apply(KartBody*self,KartBody*a,KartBody*b){
    alignas(16) u8 stk[1664];CPU v={};v.r[1]=p32(stk+sizeof(stk)-32);v.r[3]=p32(self);v.r[4]=p32(a);v.r[5]=p32(b);fn_8029C528(&v);return bool(v.r[3]);
}
}
#undef GCN_CLZ32
#undef CRB
#undef SET_CRB
#undef SET_CR0
#undef ROTL
#undef RET
#undef R
#undef SELF

// Complete native numeric path for both gameplay chassis momentum and world
// pose. The independent race-state controller and its effects keep their own
// exact/dispatched entry; no alternate vehicle model and no logic decimation.
#include <stdint.h>
#include <math.h>
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/KartStrat.h"
#include "Yamamoto/KartGame.h"
#include "Yamamoto/KartCheck.h"
#include "Kaneshige/RaceMgr.h"
#include "Sato/GeographyObj.h"
extern "C" double fma(double,double,double);
extern "C" double ddCameraGekkoSeedForView(double);
namespace ddinertia {
// I67 ARM11 libm fma: vmla.f64 d2,d0,d1; vmov.f64 d0,d2; bx lr.
// Use exactly that arithmetic with the same old addend and source order without
// crossing a soft call ABI boundary. No reassociation or float precision change.
static inline __attribute__((always_inline)) double ddRaceMAdd(double a,double b,double z){
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__ARM_FEATURE_FMA)
    __asm__ volatile ("vmla.f64 %P0,%P1,%P2" : "+&w"(z) : "w"(a), "w"(b));
    return z;
#else
    return ::fma(a,b,z);
#endif
}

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
struct CPU{uint32_t r[32];union{uint64_t u;double d;} f[32];double ps1[32];uint32_t lr,ctr;uint8_t cr[8];};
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

#define R(i) c->r[i]
#define SELF(T) p<T>(R(3))
static void fn_802A9D68(CPU*c){R(3)=SELF(KartStrat)->DoStatusCrl();}
static void fn_802AAE68(CPU*c){SELF(KartGame)->DoStopItm();}
static void fn_802A5430(CPU*c){SELF(KartStrat)->DoAdjustment();}
static void fn_802B1AE8(CPU*c){c->f[1].d=SELF(KartCtrl)->GetKartBodyOffset(R(4));}
static void fn_802A4E1C(CPU*c){SELF(KartStrat)->RollCrashClear();}
static void fn_80180370(CPU*c){c->f[1].d=SELF(CrsGround)->getHeight();}
static void fn_8018078C(CPU*c){R(3)=SELF(CrsGround)->isShaking();}
static void fn_802C5CE8(CPU*c){R(3)=SELF(KartCheck)->CheckSpecialDyn();}
static void fn_80298CE0(CPU*);
static void fn_80298F0C(CPU*);
static void fn_8029918C(CPU*);
static void fn_802A40AC(CPU*);
static void fn_802A3B78(CPU*);
static void fn_802A5118(CPU*);
static void fn_802A30A4(CPU*);
static void fn_802A2AA8(CPU*);
static void fn_802A2E38(CPU*);
static void fn_802A2ECC(CPU*);
static void fn_802A28E4(CPU*);
static void fn_802A2964(CPU*);
static void fn_800A9740(CPU*);
static void fn_800AA0A0(CPU*);
static void fn_800AA4A0(CPU*);
static void fn_800AA504(CPU*);
static const float kart_8036dc4c[21]={0x1.e000000000000p+4f,0x1.1800000000000p+5f,0x1.e000000000000p+4f,0x1.4000000000000p+4f,0x1.1800000000000p+6f,0x1.e000000000000p+5f,0x1.4000000000000p+5f,0x1.e000000000000p+5f,0x1.e000000000000p+4f,0x1.e000000000000p+4f,0x1.e000000000000p+4f,0x1.4000000000000p+4f,0x1.1800000000000p+6f,0x1.e000000000000p+5f,0x1.4000000000000p+4f,0x1.4000000000000p+4f,0x1.4000000000000p+4f,0x1.4000000000000p+4f,0x1.1800000000000p+6f,0x1.1800000000000p+6f,0x1.e000000000000p+4f};
static const float kart_8036dca0[21]={0x1.e000000000000p+4f,0x1.1800000000000p+5f,0x1.e000000000000p+4f,0x1.4000000000000p+4f,0x1.1800000000000p+6f,0x1.e000000000000p+5f,0x1.4000000000000p+5f,0x1.e000000000000p+5f,0x1.e000000000000p+4f,0x1.e000000000000p+4f,0x1.e000000000000p+4f,0x1.4000000000000p+4f,0x1.1800000000000p+6f,0x1.e000000000000p+5f,0x1.4000000000000p+4f,0x1.4000000000000p+4f,0x1.4000000000000p+4f,0x1.4000000000000p+4f,0x1.1800000000000p+6f,0x1.1800000000000p+6f,0x1.e000000000000p+4f};
static const float kart_8036dba4[21]={0x1.e000000000000p+5f,0x1.e000000000000p+5f,0x1.b800000000000p+5f,0x1.4000000000000p+5f,0x1.e000000000000p+5f,0x1.e000000000000p+5f,0x1.4000000000000p+5f,0x1.e000000000000p+5f,0x1.e000000000000p+5f,0x1.4000000000000p+5f,0x1.b800000000000p+5f,0x1.4000000000000p+5f,0x1.e000000000000p+5f,0x1.e000000000000p+5f,0x1.e000000000000p+5f,0x1.e000000000000p+5f,0x1.4000000000000p+4f,0x1.4000000000000p+4f,0x1.1800000000000p+6f,0x1.1800000000000p+6f,0x1.e000000000000p+4f};
static const float kart_8036dbf8[21]={0x1.e000000000000p+5f,0x1.e000000000000p+5f,0x1.b800000000000p+5f,0x1.4000000000000p+5f,0x1.e000000000000p+5f,0x1.e000000000000p+4f,0x1.4000000000000p+5f,0x1.e000000000000p+5f,0x1.e000000000000p+5f,0x1.4000000000000p+5f,0x1.b800000000000p+5f,0x1.4000000000000p+5f,0x1.e000000000000p+5f,0x1.e000000000000p+4f,0x1.e000000000000p+5f,0x1.e000000000000p+4f,0x1.4000000000000p+4f,0x1.4000000000000p+4f,0x1.e000000000000p+4f,0x1.e000000000000p+4f,0x1.e000000000000p+4f};
static void fn_80298CE0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->r[5] = 0x0u;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
c->r[0] = 0x100000u;
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[31] = c->r[3];
c->r[7] = LD32((c->r[3] + (uint32_t)1392));
c->r[6] = LD32((c->r[3] + (uint32_t)1396));
c->r[0] = c->r[7] & c->r[0];
c->r[4] = c->r[6] & c->r[5];
c->r[3] = c->r[0] ^ c->r[5];
c->r[0] = c->r[4] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80298D24; }
c->f[0].d = c->ps1[0] = -0x1.79999a0000000p+3;
goto L_80298D74;
L_80298D24:
c->r[3] = 0x3u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[7] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80298D44; }
c->f[0].d = c->ps1[0] = -0x1.2000000000000p+4;
goto L_80298D74;
L_80298D44:
c->r[3] = 0x10000u;
c->r[0] = 0x200u;
c->r[3] = c->r[3] + (uint32_t)-28672;
c->r[3] = c->r[7] & c->r[3];
c->r[0] = c->r[6] & c->r[0];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80298D70; }
c->f[0].d = c->ps1[0] = -0x1.b000000000000p+3;
goto L_80298D74;
L_80298D70:
{ uint32_t ea = (c->r[31] + (uint32_t)928); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
L_80298D74:
{ uint32_t ea = (c->r[31] + (uint32_t)932); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[4].d = c->ps1[4] = 0x0.0p+0;
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[5].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[4].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)120));
c->cr[0] = CMPS((int32_t)c->r[0], 6);
if ((CRB(2))) { goto L_80298E84; }
{ uint32_t ea = (c->r[31] + (uint32_t)1112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_80298E14; }
{ uint32_t ea = (c->r[31] + (uint32_t)816); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.68f5c20000000p-1;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_80298E14; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_80298E14; }
{ uint32_t ea = (c->r[31] + (uint32_t)928); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)764); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[3].d = c->ps1[3] = 0x1.3333340000000p-2;
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[3].d, c->f[0].d, c->f[4].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)768); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[3].d, c->f[0].d, c->f[5].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)772); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[3].d, c->f[0].d, c->f[4].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1240); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1236); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1220); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1216); STF32(ea, c->f[4].d); } 
goto L_80298E84;
L_80298E14:
c->r[3] = 0x10000u;
c->r[5] = LD32((c->r[31] + (uint32_t)1396));
c->r[6] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)-32768;
c->r[4] = 0x0u;
c->r[3] = c->r[6] & c->r[0];
c->r[0] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80298E84; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_80298E84; }
{ uint32_t ea = (c->r[31] + (uint32_t)928); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)932); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)764); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[4].d = c->ps1[4] = 0x1.3333340000000p-2;
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[2].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)772); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
L_80298E84:
{ uint32_t ea = (c->r[31] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[31] + (uint32_t)572); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[5] = c->r[1] + (uint32_t)8;
{ double v = (double)(float)(c->f[3].d - c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
c->lr = 0x80298EB8u; fn_800AA504(c);
{ uint32_t ea = (c->r[31] + (uint32_t)716); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)716); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)724); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)724); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)728); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)728); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)736); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)736); psq_store(c, ea, 0, 1, 0); } 
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_80298F0C(CPU* c) {
c->r[1] -= 128u; // J215 private call. Only r3 survives.
c->r[30] = c->r[3];
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)932); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[30] + (uint32_t)716); psq_load(c, ea, 4, 0, 0); }
c->r[5] = c->r[30] + (uint32_t)728;
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)724); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)1136); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[6] = c->r[30] + (uint32_t)272;
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[4].d * c->f[5].d), v1 = (double)(float)(c->ps1[4] * c->f[5].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[1].d * c->f[5].d), v1 = (double)(float)(c->ps1[1] * c->f[5].d); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[2].d), v1 = (double)(float)(c->ps1[0] * c->f[2].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 0, 0, 0); } 
{ double v0 = (double)(float)(c->f[4].d * c->f[2].d), v1 = (double)(float)(c->ps1[4] * c->f[2].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 4, 1, 0); } 
{ double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
c->r[3]=p32(GetKartCtrl());
c->lr = 0x80298FA4u; fn_802A2964(c);
c->r[3] = LD32((c->r[30] + (uint32_t)216));
{ uint32_t ea = (c->r[30] + (uint32_t)560); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[0] = LD8((c->r[3] + (uint32_t)4));
{ uint32_t ea = (c->r[30] + (uint32_t)564); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)568); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
if ((CRB(2))) { goto L_80298FE8; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); } 
L_80298FE8:
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[13].d = v; c->ps1[13] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)748); double v = LDF32(ea); c->f[11].d = v; c->ps1[11] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[13].d); c->f[29].d = v; c->ps1[29] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)740); double v = LDF32(ea); c->f[9].d = v; c->ps1[9] = v; }
{ double v = (double)(float)(c->f[13].d - c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)744); double v = LDF32(ea); c->f[10].d = v; c->ps1[10] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[11].d * c->f[29].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[9].d * c->f[28].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(c->f[10].d * c->f[31].d); c->f[7].d = v; c->ps1[7] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[9].d, c->f[5].d, c->f[3].d)); c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[10].d, c->f[2].d, c->f[4].d)); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[11].d, c->f[7].d, c->f[30].d)); c->f[8].d = v; c->ps1[8] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1136); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[6].d / c->f[1].d); c->f[6].d = v; c->ps1[6] = v;  }
c->f[7].d = c->ps1[7] = 0x1.0000000000000p-1;
{ uint32_t ea = (c->r[30] + (uint32_t)740); psq_load(c, ea, 12, 0, 0); }
{ double v = (double)(float)(c->f[5].d / c->f[0].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[6].d); } 
{ double v = (double)(float)(c->f[8].d / c->f[13].d); c->f[8].d = v; c->ps1[8] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[5].d); } 
{ double v = (double)(float)(c->f[2].d * c->f[6].d); c->f[6].d = v; c->ps1[6] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[8].d); } 
{ double v = (double)(float)(c->f[2].d * c->f[5].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[8].d); c->f[8].d = v; c->ps1[8] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[6].d, c->f[7].d, c->f[10].d)); c->f[10].d = v; c->ps1[10] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[5].d, c->f[7].d, c->f[11].d)); c->f[11].d = v; c->ps1[11] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[8].d, c->f[7].d, c->f[9].d)); c->f[8].d = v; c->ps1[8] = v;  }
{ double v = (double)(float)(c->f[10].d * c->f[31].d); c->f[7].d = v; c->ps1[7] = v;  }
{ double v = (double)(float)(c->f[11].d * c->f[29].d); c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(c->f[8].d * c->f[28].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[11].d, c->f[7].d, c->f[30].d)); c->f[7].d = v; c->ps1[7] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[8].d, c->f[6].d, c->f[3].d)); c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[10].d, c->f[5].d, c->f[4].d)); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[7].d / c->f[13].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[6].d / c->f[1].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[5].d); } 
{ double v = (double)(float)(c->f[3].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[4].d); } 
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ double v = (double)(float)(c->f[2].d * c->f[5].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ double v0 = (double)(float)(c->f[12].d + c->f[0].d), v1 = (double)(float)(c->ps1[12] + c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)740); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)748); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)748); psq_store(c, ea, 0, 1, 0); } 
c->r[3] = LD32((c->r[30] + (uint32_t)236));
c->lr = 0x802990D8u; fn_802A9D68(c);
c->r[0] = LD32((c->r[30] + (uint32_t)1400));
c->r[31] = c->r[3];
c->r[0] = c->r[0] & 0x20u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802990F0; }
c->r[3] = LD32((c->r[30] + (uint32_t)240));
c->lr = 0x802990F0u; fn_802AAE68(c);
L_802990F0:
c->r[4] = LD32((c->r[30] + (uint32_t)1396));
c->r[0] = 0x800u;
c->r[5] = LD32((c->r[30] + (uint32_t)1392));
c->r[3] = 0x1080000u;
c->r[4] = c->r[4] & c->r[0];
c->r[0] = 0x0u;
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80299128; }
c->r[3] = LD32((c->r[30] + (uint32_t)236));
c->f[1].d = c->ps1[1] = 0x1.0bf24e0000000p-1;
p<KartStrat>(c->r[3])->DoWgCrl(c->f[1].d);
L_80299128:
c->r[3] = c->r[30] + (uint32_t)272;
c->r[4] = c->r[30] + (uint32_t)740;
c->r[5] = c->r[30] + (uint32_t)704;
c->lr = 0x80299138u; fn_800AA0A0(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[30] + (uint32_t)724); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)720); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)716); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)736); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)732); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)728); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_8029918C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-144); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)148), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)136); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[3]=p<KartBody>(c->r[3])->DoCalcWgVel();
{ uint32_t ea = (c->r[30] + (uint32_t)460); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[31] = c->r[3];
{ uint32_t ea = (c->r[30] + (uint32_t)444); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = CMPS((int32_t)c->r[31], 2);
{ uint32_t ea = (c->r[30] + (uint32_t)428); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)596); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)600); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)604); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)572); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)584); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)576); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)588); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)592); STF32(ea, c->f[0].d); } 
if ((CRB(2))) { goto L_80299378; }
c->r[3] = LD32((c->r[30] + (uint32_t)236));
p<KartStrat>(c->r[3])->ShakeGround();
c->r[3] = LD32((c->r[30] + (uint32_t)236));
c->lr = 0x802991F0u; fn_802A5430(c);
c->cr[0] = CMPS((int32_t)c->r[31], 3);
if ((!CRB(2))) { goto L_8029921C; }
{ uint32_t ea = (c->r[30] + (uint32_t)576); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)624); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)580); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)572); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[3].d); } 
goto L_8029924C;
L_8029921C:
{ uint32_t ea = (c->r[30] + (uint32_t)580); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)628); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)576); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)624); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)572); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)620); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
L_8029924C:
{ uint32_t ea = (c->r[30] + (uint32_t)1136); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
c->r[4] = c->r[1] + (uint32_t)80;
{ uint32_t ea = (c->r[30] + (uint32_t)712); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[5] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[30] + (uint32_t)708); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)704); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[4].d * c->f[2].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[4].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
c->lr = 0x80299288u; fn_802A30A4(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[30] + (uint32_t)272;
c->r[6] = c->r[1] + (uint32_t)80;
c->lr = 0x8029929Cu; fn_802A2AA8(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)272;
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x802992ACu; fn_802A2E38(c);
c->r[3] = LD32((c->r[30] + (uint32_t)236));
p<KartStrat>(c->r[3])->DoPoseCrl();
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)272;
c->lr = 0x802992C0u; fn_802A2ECC(c);
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[4] = c->r[30] + (uint32_t)272;
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)572); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)576); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)580); STF32(ea, c->f[2].d); } 
c->r[3]=p32(GetKartCtrl());
c->lr = 0x802992E8u; fn_802A28E4(c);
c->r[3] = c->r[30] + (uint32_t)272;
c->r[4] = c->r[30] + (uint32_t)320;
c->lr = 0x802992F4u; fn_800A9740(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[30] + (uint32_t)1459));
c->lr = 0x80299300u; fn_802B1AE8(c);
{ uint32_t ea = (c->r[30] + (uint32_t)324); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)332); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)340); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)348); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)348); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)356); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)364); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)364); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)304); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)288); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)272); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)752); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)756); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)760); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)308); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)292); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)276); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)764); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)768); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)772); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)312); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)296); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)280); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)776); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)780); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)784); STF32(ea, c->f[2].d); } 
L_80299378:
{ uint32_t ea = (c->r[1] + (uint32_t)136); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)148));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)144;
RET();
}
static void fn_802A40AC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-432); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)436), c->r[0]); 
// B164 no virtual register restore.



































{ uint32_t ea = (c->r[1] + (uint32_t)136); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = LD32(c->r[3]);
{ uint32_t ea = (c->r[31] + (uint32_t)304); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)308); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)276); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)312); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)280); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[4].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)1412));
c->cr[0] = CMPS((int32_t)c->r[0], 13);
if ((CRB(2))) { goto L_802A41C0; }
if ((!CRB(0))) { goto L_802A48C0; }
c->cr[0] = CMPS((int32_t)c->r[0], 7);
if ((!CRB(0))) { goto L_802A48C0; }
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(0))) { goto L_802A41C0; }
goto L_802A48C0;
L_802A41C0:
c->r[0] = LD32((c->r[31] + (uint32_t)1416));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_802A41D0; }
goto L_802A4BB4;
L_802A41D0:
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802A41D8u; fn_80180370(c);
{ uint32_t ea = (c->r[31] + (uint32_t)300); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x1.5e00000000000p+8;
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(1))) { goto L_802A4BB4; }
{ uint32_t ea = (c->r[31] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d = c->ps1[2] = 0x1.3333340000000p-2;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)616); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)616); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)812); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)104); STF32(ea, c->f[3].d); } 
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 6, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)816); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)108); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)820); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)108); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[6].d * c->f[0].d), v1 = (double)(float)(c->ps1[6] * c->ps1[0]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[5].d, c->f[6].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[4], c->ps1[5], c->ps1[6])); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[0].d + c->ps1[6]), v1 = (double)(float)(c->ps1[6]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)116); STF32(ea, c->f[0].d); } 
if ((!CRB(0))) { goto L_802A4260; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[1].d); } 
goto L_802A42D0;
L_802A4260:
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
c->f[14].d = c->ps1[14] = 0x1.3333340000000p-1;
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[5].d * c->f[14].d), v1 = (double)(float)(c->ps1[5] * c->f[14].d); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ double v0 = (double)(float)(c->f[0].d * c->f[14].d), v1 = (double)(float)(c->ps1[0] * c->f[14].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 5, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[31].d), v1 = (double)(float)(c->ps1[3] * c->f[31].d); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v0 = (double)(float)(c->f[4].d + c->f[6].d), v1 = (double)(float)(c->ps1[4] + c->ps1[6]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[5].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[5].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 6, 0, 0); } 
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 6, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
L_802A42D0:
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[22].d = v; c->ps1[22] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[22].d, c->f[22].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[22], c->ps1[22], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A4354; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A4318; }
c->f[30].u = c->f[4].u;
goto L_802A433C;
L_802A4318:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802A433C:
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
L_802A4354:
{ uint32_t ea = (c->r[31] + (uint32_t)824); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 5, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)828); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 6, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); STF32(ea, c->f[0].d); } 
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ uint32_t ea = (c->r[31] + (uint32_t)832); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)120); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)100); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)c->f[0].d; c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d * c->f[0].d), v1 = (double)(float)(c->ps1[4] * c->f[0].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)120); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v0 = (double)(float)(c->f[3].d * c->f[0].d), v1 = (double)(float)(c->ps1[3] * c->f[0].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[6].d + c->f[2].d), v1 = (double)(float)(c->ps1[6] + c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(c->f[5].d + c->f[0].d), v1 = (double)(float)(c->ps1[5] + c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_store(c, ea, 0, 1, 0); } 
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 2, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[21].d = v; c->ps1[21] = v; }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[21].d, c->f[21].d, c->f[0].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[21], c->ps1[21], c->ps1[0])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[0]), v1 = (double)(float)(c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[1].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A4430; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A43F4; }
c->f[29].u = c->f[4].u;
goto L_802A4418;
L_802A43F4:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_802A4418:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
L_802A4430:
c->r[3] = c->r[1] + (uint32_t)68;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)80;
c->lr = 0x802A4440u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[20].d = v; c->ps1[20] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[20].d, c->f[20].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[20], c->ps1[20], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A44C4; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A4488; }
c->f[28].u = c->f[4].u;
goto L_802A44AC;
L_802A4488:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[28].u = c->f[0].u;
L_802A44AC:
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 0, 1, 0); } 
L_802A44C4:
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)56;
c->r[4] = c->r[1] + (uint32_t)80;
c->r[5] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)304); STF32(ea, c->f[0].d); } 
c->lr = 0x802A44ECu; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[19].d = v; c->ps1[19] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[19].d, c->f[19].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[19], c->ps1[19], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A4570; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A4534; }
c->f[27].u = c->f[4].u;
goto L_802A4558;
L_802A4534:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[27].u = c->f[0].u;
L_802A4558:
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
L_802A4570:
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)80;
c->r[4] = c->r[1] + (uint32_t)68;
c->r[5] = c->r[1] + (uint32_t)56;
{ uint32_t ea = (c->r[31] + (uint32_t)276); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)308); STF32(ea, c->f[0].d); } 
c->lr = 0x802A4598u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[18].d = v; c->ps1[18] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[18].d, c->f[18].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[18], c->ps1[18], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A461C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A45E0; }
c->f[26].u = c->f[4].u;
goto L_802A4604;
L_802A45E0:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[26].u = c->f[0].u;
L_802A4604:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[26].d), v1 = (double)(float)(c->ps1[1] * c->f[26].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[26].d), v1 = (double)(float)(c->ps1[0] * c->f[26].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
L_802A461C:
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)104;
c->r[4] = c->r[1] + (uint32_t)92;
c->r[5] = c->r[1] + (uint32_t)80;
{ uint32_t ea = (c->r[31] + (uint32_t)280); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)312); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)824); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)828); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)96); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)832); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)100); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)812); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)104); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)816); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)108); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)820); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[0].d); } 
c->lr = 0x802A4674u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[17].d = v; c->ps1[17] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[17].d, c->f[17].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[17], c->ps1[17], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A46F8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A46BC; }
c->f[25].u = c->f[4].u;
goto L_802A46E0;
L_802A46BC:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[25].u = c->f[0].u;
L_802A46E0:
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[25].d), v1 = (double)(float)(c->ps1[1] * c->f[25].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[25].d), v1 = (double)(float)(c->ps1[0] * c->f[25].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 0, 1, 0); } 
L_802A46F8:
c->r[3] = c->r[1] + (uint32_t)92;
c->r[4] = c->r[1] + (uint32_t)80;
c->r[5] = c->r[1] + (uint32_t)68;
c->lr = 0x802A4708u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[16].d = v; c->ps1[16] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[16].d, c->f[16].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[16], c->ps1[16], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A478C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A4750; }
c->f[24].u = c->f[4].u;
goto L_802A4774;
L_802A4750:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[24].u = c->f[0].u;
L_802A4774:
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[24].d), v1 = (double)(float)(c->ps1[1] * c->f[24].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[24].d), v1 = (double)(float)(c->ps1[0] * c->f[24].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
L_802A478C:
c->r[3] = c->r[1] + (uint32_t)80;
c->r[4] = c->r[1] + (uint32_t)68;
c->r[5] = c->r[1] + (uint32_t)92;
c->lr = 0x802A479Cu; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)100); double v = LDF32(ea); c->f[15].d = v; c->ps1[15] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[15].d, c->f[15].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[15], c->ps1[15], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A4820; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A47E4; }
c->f[23].u = c->f[4].u;
goto L_802A4808;
L_802A47E4:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[23].u = c->f[0].u;
L_802A4808:
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[23].d), v1 = (double)(float)(c->ps1[1] * c->f[23].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[23].d), v1 = (double)(float)(c->ps1[0] * c->f[23].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_store(c, ea, 0, 1, 0); } 
L_802A4820:
{ uint32_t ea = (c->r[1] + (uint32_t)60); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); psq_load(c, ea, 0, 0, 0); }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
{ double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_load(c, ea, 1, 0, 0); }
c->cr[0] = CMPS((int32_t)c->r[0], 1);
{ double v0 = (double)(float)(ddRaceMAdd(c->f[0].d, c->f[1].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[0], c->ps1[1], c->ps1[2])); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[0].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
if ((CRB(0))) { goto L_802A4864; }
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-1;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A4864; }
c->r[3] = c->r[30];
c->lr = 0x802A4860u; fn_802A4E1C(c);
goto L_802A4BB4;
L_802A4864:
c->f[1].d = c->ps1[1] = 0x1.0000000000000p-1;
{ uint32_t ea = (c->r[1] + (uint32_t)116); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A4894; }
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-1;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A4894; }
c->r[3] = c->r[30];
c->lr = 0x802A4890u; fn_802A4E1C(c);
goto L_802A4BB4;
L_802A4894:
c->f[1].d = c->ps1[1] = 0x1.99999a0000000p-1;
{ uint32_t ea = (c->r[1] + (uint32_t)116); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A4BB4; }
c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A4BB4; }
c->r[3] = c->r[30];
c->lr = 0x802A48BCu; fn_802A4E1C(c);
goto L_802A4BB4;
L_802A48C0:
c->r[3] = LD32((c->r[31] + (uint32_t)180));
c->r[6] = 0x0u;
c->r[0] = LD8((c->r[3] + (uint32_t)116));
c->r[0] = c->r[0] & 0x40u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A4BB4; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_802A4970; }
{ uint32_t ea = (c->r[31] + (uint32_t)1216); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-4;
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
c->cr[0] = FCMP(c->f[3].d, c->f[2].d);
if ((CRB(1))) { goto L_802A4928; }
c->f[2].d = c->ps1[2] = -0x1.99999a0000000p-4;
c->cr[0] = FCMP(c->f[3].d, c->f[2].d);
if ((CRB(0))) { goto L_802A4928; }
c->r[3] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = 0x1u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[4] = 0x0u;
c->r[0] = c->r[3] & c->r[0];
c->r[3] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A4938; }
L_802A4928:
c->f[6].d = c->ps1[6] = 0x1.cccccc0000000p-1;
c->r[6] = 0x1u;
c->f[7].d = c->ps1[7] = 0x1.eb851e0000000p-6;
goto L_802A4940;
L_802A4938:
c->f[6].d = c->ps1[6] = 0x1.0000000000000p+0;
c->f[7].d = c->ps1[7] = 0x1.99999a0000000p-5;
L_802A4940:
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x1000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A49B8; }
c->f[7].d = c->ps1[7] = 0x1.51eb860000000p-2;
goto L_802A49B8;
L_802A4970:
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[2].d = c->ps1[2] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[3].d, c->f[2].d);
if ((!CRB(0))) { goto L_802A4990; }
c->f[4].u = c->f[3].u;
c->f[6].d = c->ps1[6] = 0x1.0000000000000p+0;
c->f[7].d = c->ps1[7] = 0x1.99999a0000000p-2;
goto L_802A49B8;
L_802A4990:
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 4, 0, 0); }
c->f[7].u = c->f[2].u;
{ uint32_t ea = (c->r[31] + (uint32_t)816); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[4].d * c->f[3].d), v1 = (double)(float)(c->ps1[4] * c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)812); psq_load(c, ea, 3, 0, 0); }
c->f[6].d = c->ps1[6] = 0x1.6542e60000000p-2;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[3].d, c->f[4].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[2], c->ps1[3], c->ps1[4])); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v0 = (double)(float)(c->f[3].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[4].u = c->f[2].u;
L_802A49B8:
c->cr[0] = FCMP(c->f[4].d, c->f[6].d);
if ((!CRB(0))) { goto L_802A4BB4; }
c->r[0] = c->r[6] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A49D4; }
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-4;
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
if ((!CRB(0))) { goto L_802A49EC; }
L_802A49D4:
c->f[3].d = c->ps1[3] = 0x0.0p+0;
c->f[2].d = c->ps1[2] = 0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)104); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)108); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[3].d); } 
goto L_802A4A04;
L_802A49EC:
{ uint32_t ea = (c->r[31] + (uint32_t)820); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)816); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)812); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)104); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)108); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[4].d); } 
L_802A4A04:
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
;
{ uint32_t ea = (c->r[1] + (uint32_t)112); psq_load(c, ea, 3, 1, 0); }
{ double v = (double)(float)(c->f[7].d * c->f[2].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 6, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 7, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[5].d), v1 = (double)(float)(c->ps1[3] * c->f[5].d); c->f[4].d = v0; c->ps1[4] = v1;  }
c->f[3].d = c->ps1[3] = 0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[2].d * c->f[5].d), v1 = (double)(float)(c->ps1[2] * c->f[5].d); c->f[5].d = v0; c->ps1[5] = v1;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[6].d + c->f[4].d), v1 = (double)(float)(c->ps1[6] + c->ps1[4]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)112); psq_store(c, ea, 4, 1, 0); } 
{ double v0 = (double)(float)(c->f[7].d + c->f[5].d), v1 = (double)(float)(c->ps1[7] + c->ps1[5]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 5, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 6, 1, 0); } 
{ double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 4, 0, 0); } 
{ double v0 = (double)(float)(ddRaceMAdd(c->f[1].d, c->f[1].d, c->f[3].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[1], c->ps1[1], c->ps1[3])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A4ABC; }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[1].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A4A80; }
c->f[0].u = c->f[5].u;
goto L_802A4AA4;
L_802A4A80:
{ double v = ddCameraGekkoSeedForView(c->f[5].d); c->f[4].d = v;  }
c->f[3].d = c->ps1[3] = 0x1.0000000000000p-1;
c->f[1].d = c->ps1[1] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[5].d, c->f[2].d, -c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].u = c->f[1].u;
L_802A4AA4:
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[0].d), v1 = (double)(float)(c->ps1[1] * c->f[0].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->f[0].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
L_802A4ABC:
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)56;
c->r[4] = c->r[1] + (uint32_t)68;
c->r[5] = c->r[1] + (uint32_t)104;
{ uint32_t ea = (c->r[31] + (uint32_t)276); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)308); STF32(ea, c->f[0].d); } 
c->lr = 0x802A4AE4u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[15].d = v; c->ps1[15] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[15].d, c->f[15].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[15], c->ps1[15], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A4B68; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A4B2C; }
c->f[23].u = c->f[4].u;
goto L_802A4B50;
L_802A4B2C:
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[23].u = c->f[0].u;
L_802A4B50:
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[23].d), v1 = (double)(float)(c->ps1[1] * c->f[23].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[23].d), v1 = (double)(float)(c->ps1[0] * c->f[23].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); psq_store(c, ea, 0, 1, 0); } 
L_802A4B68:
{ uint32_t ea = (c->r[1] + (uint32_t)104); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)68;
c->r[4] = c->r[1] + (uint32_t)104;
c->r[5] = c->r[1] + (uint32_t)56;
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)304); STF32(ea, c->f[0].d); } 
c->lr = 0x802A4B90u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)280); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)312); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)748); STF32(ea, c->f[0].d); } 
L_802A4BB4:
// B164 no virtual register restore.



































{ uint32_t ea = (c->r[1] + (uint32_t)136); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)436));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)432;
RET();
}
static void fn_802A3B78(CPU* c) {
c->r[1] -= 48u; // B164 private entry; caller discards simulated registers.







c->r[31] = LD32(c->r[3]);
c->f[30].u = c->f[1].u;
c->r[3] = c->r[31] + (uint32_t)740;
c->lr = 0x802A3BA8u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[30].d);
if ((!CRB(1))) { goto L_802A3BD8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A3BD8; }
{ double v = (double)(float)(c->f[30].d / c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)740); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)748); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)740); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)748); psq_store(c, ea, 0, 1, 0); } 
L_802A3BD8:
// B164 no virtual register restore.







RET();
}
static void fn_802A5118(CPU* c) {
c->r[1] -= 64u; // B164 private entry; caller discards simulated registers.







c->r[30] = c->r[3];
;
c->r[31] = LD32(c->r[30]);
c->r[3]=p32(kart_8036dc4c);
c->r[5] = LD32((c->r[31] + (uint32_t)216));
c->r[4] = LD32((c->r[31] + (uint32_t)1448));
c->r[0] = LD8((c->r[5] + (uint32_t)4));
c->r[4] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[6] = c->r[0] & 0x1u; SET_CR0(c->r[6]);
{ uint32_t ea = (c->r[3] + c->r[4]); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
if ((CRB(2))) { goto L_802A5178; }
;
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(kart_8036dca0);
{ uint32_t ea = (c->r[3] + c->r[4]); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
L_802A5178:
c->r[3] = LD32((c->r[31] + (uint32_t)80));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802A529C; }
c->r[0]=p<GeographyObj>(c->r[3])->getKind();
c->cr[0] = CMPU(c->r[0], 0x7u);
if ((!CRB(2))) { goto L_802A529C; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A51D4; }
c->r[0] = LD32((c->r[31] + (uint32_t)120));
c->cr[0] = CMPS((int32_t)c->r[0], 16);
if ((!CRB(2))) { goto L_802A51D4; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_802A51D4:
{ uint32_t ea = (c->r[31] + (uint32_t)96); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)100); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)104); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)200));
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x802A51F4u; fn_802C5CE8(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A540C; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A540C; }
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802A5210u; fn_80180370(c);
{ uint32_t ea = (c->r[31] + (uint32_t)444); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v = (double)(float)(c->f[2].d - c->f[30].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A5230; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
goto L_802A5278;
L_802A5230:
c->r[3] = LD32((c->r[31] + (uint32_t)216));
c->r[0] = LD8((c->r[3] + (uint32_t)4));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A5270; }
c->r[3] = LD32(c->r[30]);
c->r[0] = LD32((c->r[3] + (uint32_t)1448));
c->cr[0] = CMPS((int32_t)c->r[0], 18);
if ((CRB(2))) { goto L_802A5268; }
c->cr[0] = CMPS((int32_t)c->r[0], 19);
if ((CRB(2))) { goto L_802A5268; }
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((CRB(2))) { goto L_802A5268; }
c->cr[0] = CMPS((int32_t)c->r[0], 13);
if ((!CRB(2))) { goto L_802A5270; }
L_802A5268:
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-4;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_802A5270:
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
L_802A5278:
{ uint32_t ea = (c->r[31] + (uint32_t)668); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)668); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)676); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)676); psq_store(c, ea, 0, 1, 0); } 
goto L_802A540C;
L_802A529C:
;
c->cr[0] = CMPS((int32_t)c->r[6], 0);
c->r[3]=p32(kart_8036dba4);
{ uint32_t ea = (c->r[3] + c->r[4]); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
if ((CRB(2))) { goto L_802A52C4; }
;
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(kart_8036dbf8);
{ uint32_t ea = (c->r[3] + c->r[4]); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
L_802A52C4:
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802A52CCu; fn_8018078C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A540C; }
c->r[0] = LD32((c->r[31] + (uint32_t)120));
{ uint32_t ea = (c->r[31] + (uint32_t)96); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)100); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = CMPS((int32_t)c->r[0], 16);
{ uint32_t ea = (c->r[31] + (uint32_t)104); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
if ((!CRB(2))) { goto L_802A5384; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A5330; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_802A5330:
c->r[3] = LD32((c->r[31] + (uint32_t)200));
c->lr = 0x802A5338u; fn_802C5CE8(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A540C; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A540C; }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)608); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)608); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)616); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
goto L_802A540C;
L_802A5384:
c->r[3] = LD32((c->r[31] + (uint32_t)200));
c->lr = 0x802A538Cu; fn_802C5CE8(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A540C; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A540C; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[31] + (uint32_t)44;
c->f[2].d = c->ps1[2] = 0x1.4ccccc0000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x802A53C4u; fn_80180370(c);
{ uint32_t ea = (c->r[31] + (uint32_t)444); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v = (double)(float)(c->f[2].d - c->f[30].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A53E4; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
goto L_802A53EC;
L_802A53E4:
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
L_802A53EC:
{ uint32_t ea = (c->r[31] + (uint32_t)668); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)668); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)676); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)676); psq_store(c, ea, 0, 1, 0); } 
L_802A540C:
// B164 no virtual register restore.







RET();
}
static void fn_802A30A4(CPU* c) {
c->f[2].d = c->ps1[2] = 0x0.0p+0;
{ uint32_t ea = c->r[4]; STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[4] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[4] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)40); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)44); STF32(ea, c->f[2].d); } 
RET();
}
static void fn_802A2AA8(CPU* c) {
{ uint32_t ea = (c->r[5] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)40); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802A2E38(CPU* c) {
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)36); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)40); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)40); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802A2ECC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[31] = c->r[4];
{ uint32_t ea = (c->r[4] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)40); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[2].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[3].d, c->f[3].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802A2F14; }
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[0].d); } 
goto L_802A2F64;
L_802A2F14:
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A2F34; }
{ double v = ddCameraGekkoSeedForView(c->f[1].d); c->f[0].d = v;  }
{ double v = c->f[1].d * c->f[0].d; c->f[0].d = v;  }
{ double v = (double)(float)c->f[0].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
goto L_802A2F38;
L_802A2F34:
c->f[2].u = c->f[1].u;
L_802A2F38:
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[0].d); } 
L_802A2F64:
{ uint32_t ea = (c->r[31] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[1] + (uint32_t)28;
{ uint32_t ea = (c->r[31] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)16;
{ uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = c->r[1] + (uint32_t)40;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)40); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); } 
c->lr = 0x802A2FA4u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = c->r[31]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = c->r[31]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)32); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[2].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[3].d, c->f[3].d, c->f[1].d)); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
if ((!CRB(2))) { goto L_802A2FF0; }
{ uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)32); STF32(ea, c->f[0].d); } 
goto L_802A3038;
L_802A2FF0:
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A300C; }
{ double v = ddCameraGekkoSeedForView(c->f[2].d); c->f[0].d = v;  }
{ double v = c->f[2].d * c->f[0].d; c->f[0].d = v;  }
{ double v = (double)(float)c->f[0].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
L_802A300C:
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
{ uint32_t ea = c->r[31]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)32); STF32(ea, c->f[0].d); } 
L_802A3038:
{ uint32_t ea = (c->r[31] + (uint32_t)40); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[1] + (uint32_t)28;
{ uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)16;
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = c->r[1] + (uint32_t)40;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)32); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = c->r[31]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); } 
c->lr = 0x802A3078u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)36); STF32(ea, c->f[0].d); } 
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_802A28E4(CPU* c) {
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)44); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802A2964(CPU* c) {
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[1].d, c->f[7].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[5].d, c->f[7].d, c->f[4].d)); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[1].d, c->f[8].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(ddRaceMAdd(c->f[3].d, c->f[7].d, c->f[2].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[6].d, c->f[8].d, c->f[5].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[8].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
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
static inline __attribute__((always_inline)) void fn_800AA0A0(CPU* c) {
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
{ double v0 = (double)(float)(ddRaceMAdd(c->f[1].d, c->f[7].d, c->f[8].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[1], c->ps1[7], c->ps1[8])); c->f[9].d = v0; c->ps1[9] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } 
{ double v0 = (double)(float)(ddRaceMAdd(c->f[3].d, c->f[7].d, c->f[10].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[3], c->ps1[7], c->ps1[10])); c->f[11].d = v0; c->ps1[11] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 11, 1, 0); } 
{ double v0 = (double)(float)(ddRaceMAdd(c->f[5].d, c->f[7].d, c->f[12].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[5], c->ps1[7], c->ps1[12])); c->f[13].d = v0; c->ps1[13] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 13, 1, 0); } 
RET();
}
static inline __attribute__((always_inline)) void fn_800AA4A0(CPU* c) {
c->f[4].d = c->ps1[4] = 0x1.0000000000000p-1;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[1].d, c->f[1].d, c->f[0].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[1], c->ps1[1], c->ps1[0])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[0]), v1 = (double)(float)(c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((CRB(2))) { goto L_800AA4E0; }
{ double v = 1.0 / sqrt(c->f[1].d); c->f[0].d = v;  }
c->f[3].d = c->ps1[3] = 0x1.8000000000000p+1;
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[2].d, c->f[1].d, -c->f[3].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_800AA4E0:
RET();
}
static inline __attribute__((always_inline)) void fn_800AA504(CPU* c) {
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = c->ps1[1], v1 = c->f[1].d; c->f[6].d = v0; c->ps1[6] = v1; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v0 = (double)(float)(c->f[1].d * c->f[2].d), v1 = (double)(float)(c->ps1[1] * c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[1].d * c->f[0].d), v1 = (double)(float)(c->ps1[1] * c->f[0].d); c->f[7].d = v0; c->ps1[7] = v1;  }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[0].d, c->f[3].d, -c->f[4].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[0], c->ps1[3], -c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[0].d, c->f[6].d, -c->f[7].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[0], c->ps1[6], -c->ps1[7])); c->f[8].d = v0; c->ps1[8] = v1;  }
{ double v0 = c->ps1[5], v1 = c->ps1[5]; c->f[9].d = v0; c->ps1[9] = v1; }
{ double v0 = c->f[5].d, v1 = c->ps1[8]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } 
{ double v0 = -c->f[10].d, v1 = -c->ps1[10]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 10, 0, 0); } 
RET();
}

// B133 PAL 8029918C. Only simple sums/products of two binary32
// inputs use one ARM single op. Preserve every intervening rounding in
// the matrix products, cross products and Gekko length estimates.
// J215. PAL 802A40AC..802A49B8. Skip the register-frame setup only
// when the original routine cannot write. Crashes, ambiguous angles, and
// every correction continue through the original stateful implementation.
template<void(*F)(CPU*)> static __attribute__((noinline)) int run(void*b,float arg=0.f);
static inline __attribute__((always_inline)) bool poseAligned215(KartBody *b){
    const auto action=LD32(p32(b)+1412);
    if(action-2u<=4u || action==13u)return false;
    if(LD8(LD32(p32(b)+180)+116)&0x40u)return true;
    auto &m=b->_110;
    const float y=m[1][1];
    if(!LD32(p32(b)+1444)){
        if(y<0.9f)return false;
        const float drift=LDF32(p32(b)+1216);
        return y>=1.f || drift>0.1f || drift< -0.1f || (LD32(p32(b)+1396)&1u);
    }
    if(!(y>=0.f))return false;
    const float ny=LDF32(p32(b)+816),nz=LDF32(p32(b)+820);
    const float a=float(ddRaceMAdd(m[0][1],LDF32(p32(b)+812),float(y*ny)));
    (void)ddRaceMAdd(y,ny,float(m[2][1]*nz));
    return a+float(m[2][1]*nz)>=0x1.6542e6p-2f;
}
static inline __attribute__((always_inline)) void pose133(KartBody *b) {
    // KartBody::DoPose already tested the identical race and roster gate.
    const int status=run<fn_80298F0C>(b);
    auto &m=b->_110;
    b->_254.set(b->_1a0[0][3],b->_1a0[1][3],b->_1a0[2][3]);
    b->mPrevPos.set(b->mPos);
    if(status==2)return;
    b->getStrat()->ShakeGround();
    b->getStrat()->DoAdjustment();
    auto pos=b->mPos;
    pos.y+=b->mEffctVel.y;
    if(status!=3){pos.x+=b->mEffctVel.x;pos.z+=b->mEffctVel.z;}
    const float x=b->mSpeedScale*b->_2c0.x,y=b->mSpeedScale*b->_2c0.y,z=b->mSpeedScale*b->_2c0.z;
    // Preserve negate-before-multiply on zero times overflowed Z.
    const float negZ=-z;
    auto mul=[](float a,float b) {
#if defined(__arm__) && defined(__VFP_FP__)
        float v;
        __asm__("vmul.f32 %0,%1,%2":"=t"(v):"t"(a),"t"(b));
        return v;
#else
        return a*b;
#endif
    };
    auto mad=[](float a,float b,double c){return float(ddRaceMAdd(a,b,c));};
    // 802A30A4, 802A2AA8, 802A2E38. Each column is independent.
    // Keep all zero products, including the signs of zero.
    #pragma GCC unroll 3
    for(int j=0;j<3;j++){
        const float a=m[0][j],d=m[1][j],e=m[2][j];
        m[0][j]=a+mad(e,y,mad(a,0.f,mul(d,negZ)));
        m[1][j]=d+mad(e,-x,mad(a,z,d*0.f));
        m[2][j]=e+mad(e,0.f,mad(a,-y,d*x));
    }
    if(!poseAligned215(b))b->getStrat()->DoPoseCrl();
    auto normalize=[&](int j) __attribute__((always_inline)) {
        const float a=m[0][j],d=m[1][j],e=m[2][j];
        // mul(d,d) prevents folding square(-v) to square(v) for NaN inputs.
        const float q=mad(e,e,mad(a,a,mul(d,d)));
        if(q==0.f){m[0][j]=m[1][j]=m[2][j]=0.f;return;}
        const float length=q>0.f ? float(double(q)*ddCameraGekkoSeedForView(q)) : q;
        double inverse;
#if defined(__arm__) && defined(__VFP_FP__)
        __asm__("vdiv.f64 %P0,%P1,%P2":"=w"(inverse):"w"(1.0),"w"(double(length)));
#else
        inverse=1.0/double(length);
#endif
        const float scale=float(inverse);
        // The exact J132 operand order matters when both operands are NaN.
        m[0][j]=j ? mul(scale,a) : mul(a,scale);
        m[1][j]=mul(scale,d);
        m[2][j]=mul(scale,e);
    };
    auto negProduct=[&](float a,float b){return -double(mul(a,b));};
    auto cross=[&](int out,int a,int d) __attribute__((always_inline)) {
        m[0][out]= mad(m[1][a],m[2][d],negProduct(m[1][d],m[2][a]));
        m[1][out]=-mad(m[0][a],m[2][d],negProduct(m[0][d],m[2][a]));
        // Preserve discarded paired lane too. Its product can raise FPSCR.UFC.
        (void)ddRaceMAdd(m[0][a],m[1][d],-double(m[0][d]*m[0][a]));
        m[2][out]=-mad(m[1][a],m[0][d],negProduct(m[1][d],m[0][a]));
    };
    normalize(2);cross(0,1,2);normalize(0);cross(1,2,0);
    b->mPos.set(pos);
    m[0][3]=pos.x;m[1][3]=pos.y;m[2][3]=pos.z;
    auto &player=b->mPlayerPosMtx;
    __builtin_memcpy(player,m,sizeof(Mtx));
    const float offset=GetKartCtrl()->GetKartBodyOffset(b->mMynum);
    for(int j=0;j<3;j++)player[j][3]=mad(player[j][1],offset,player[j][3]);
    b->_2f0.set(m[0][0],m[1][0],m[2][0]);
    b->_2fc.set(m[0][1],m[1][1],m[2][1]);
    b->_308.set(m[0][2],m[1][2],m[2][2]);
}
template<void(*F)(CPU*)> static __attribute__((noinline)) int run(void*b,float arg){
    if constexpr(F==fn_8029918C){pose133(static_cast<KartBody*>(b));return 0;}
    alignas(16) u8 stk[2048];CPU v={};v.r[1]=p32(stk+sizeof(stk)-32);v.r[3]=p32(b);v.f[1].d=arg;F(&v);return int(v.r[3]);
}
}
#undef GCN_CLZ32
#undef CRB
#undef SET_CRB
#undef SET_CR0
#undef ROTL
#undef RET
#undef R
#undef SELF

// PAL 802A2AA8 operates only on its three matrix arguments (r4..r6).
extern "C" void ddPoseMultiply(void *dest,void *m,void *omega){
    using namespace ddinertia;
    CPU v={};v.r[4]=p32(dest);v.r[5]=p32(m);v.r[6]=p32(omega);
    fn_802A2AA8(&v);
}
// PAL 802A2ECC uses a 64-byte frame plus link register save and two cross products.
extern "C" void ddPoseNormalize(void *m){
    using namespace ddinertia;
    alignas(16) unsigned char local[128];
    CPU v={};v.r[1]=p32(local+96);v.r[4]=p32(m);
    fn_802A2ECC(&v);
}
extern "C" __attribute__((noinline)) void ddInertiaShake(KartStrat*s){ddinertia::run<ddinertia::fn_802A5118>(s);}
extern "C" __attribute__((noinline)) void ddInertiaOrient(KartStrat*s){ddinertia::run<ddinertia::fn_802A40AC>(s);}
extern "C" __attribute__((noinline)) void ddInertiaRate(KartStrat*s,float limit){ddinertia::run<ddinertia::fn_802A3B78>(s,limit);}

#include "Yamamoto/kartBody.h"
#include "JSystem/JAudio/JASFakeMatch2.h"
#include "JSystem/JGeometry/Vec.h"
#include "Kameda/MotorManager.h"
#include "Kaneshige/Course/CrsGround.h"
#include "Kaneshige/ExModel.h"
#include "Kaneshige/KartInfo.h"
#include "Kaneshige/KartLoader.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/SysDebug.h"
#include "Osako/ResMgr.h"
#include "Sato/GeographyObj.h"
#include "Sato/GeographyObjMgr.h"
#include "Sato/JPEffectPerformer.h"
#include "JSystem/JUtility/JUTAssert.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/KartSound.h"
#include "Yamamoto/kartParams.h"
#include "dolphin/mtx.h"
#include "dolphin/types.h"
#include "kartEnums.h"
#include "types.h"
#include <std/math.h>
#include "mathHelper.h"
// settingPtr2
// settingMiniPtr2

// body settings
static const char *marioBody[2] = {
    "/setting/i_mario_car.set",
    "/setting/i_mario_car.set"
};

static const char *babymarioBody[2] = {
    "/setting/a_babymario_car.set",
    "/setting/a_babymario_car.set"
};

static const char *nokonokoBody[2] = {
    "/setting/c_nokonoko_car.set",
    "/setting/c_nokonoko_car.set"
};

static const char *peachBody[2] = {
    "/setting/k_peach_car.set",
    "/setting/k_peach_car.set"
};

static const char *yossyBody[2] = {
    "/setting/m_yoshi_car.set",
    "/setting/m_yoshi_car.set"
};

static const char *warioBody[2] = {
    "/setting/p_wario_car.set",
    "/setting/p_wario_car.set"
};

static const char *donkyBody[2] = {
    "/setting/q_donkey_car.set",
    "/setting/q_donkey_car.set"
};

static const char *kuppaBody[2] = {
    "/setting/r_koopa_car.set",
    "/setting/r_koopa_car.set"
};

static const char *luigiBody[2] = {
    "/setting/j_luigi_car.set",
    "/setting/j_luigi_car.set"
};

static const char *babyluigiBody[2] = {
    "/setting/b_babyluigi_car.set",
    "/setting/b_babyluigi_car.set"
};

static const char *daisyBody[2] = {
    "/setting/l_daisy_car.set",
    "/setting/l_daisy_car.set"
};

static const char *catherineBody[2] = {
    "/setting/n_catherine_car.set",
    "/setting/n_catherine_car.set"
};

static const char *patapataBody[2] = {
    "/setting/d_patapata_car.set",
    "/setting/d_patapata_car.set"
};

static const char *diddykongBody[2] = {
    "/setting/e_diddykong_car.set",
    "/setting/e_diddykong_car.set"
};

static const char *waluigiBody[2] = {
    "/setting/o_waluigi_car.set",
    "/setting/o_waluigi_car.set"
};

static const char *koopajrBody[2] = {
    "/setting/f_koopajr_car.set",
    "/setting/f_koopajr_car.set"
};

static const char *kinopioBody[2] = {
    "/setting/g_kinopio_car.set",
    "/setting/g_kinopio_car.set"
};

static const char *kinopiogirlBody[2] = {
    "/setting/h_kinopiogirl_car.set",
    "/setting/h_kinopiogirl_car.set"
};

static const char *pakkunBody[2] = {
    "/setting/s_pakkun_car.set",
    "/setting/s_pakkun_car.set"
};

static const char *teresaBody[2] = {
    "/setting/t_teresa_car.set",
    "/setting/t_teresa_car.set"
};

static const char *extraBody[2] = {
    "/setting/u_extra_car.set",
    "/setting/u_extra_car.set"
};

static const char *marioBodyMini[2] = {
    "/setting/i_mario_car_mini.set",
    "/setting/i_mario_car_mini.set"
};

static const char *babymarioBodyMini[2] = {
    "/setting/a_babymario_car_mini.set",
    "/setting/a_babymario_car_mini.set"
};

static const char *nokonokoBodyMini[2] = {
    "/setting/c_nokonoko_car_mini.set",
    "/setting/c_nokonoko_car_mini.set"
};

static const char *peachBodyMini[2] = {
    "/setting/k_peach_car_mini.set",
    "/setting/k_peach_car_mini.set"
};

static const char *yossyBodyMini[2] = {
    "/setting/m_yoshi_car_mini.set",
    "/setting/m_yoshi_car_mini.set"
};

static const char *warioBodyMini[2] = {
    "/setting/p_wario_car_mini.set",
    "/setting/p_wario_car_mini.set"
};

static const char *donkyBodyMini[2] = {
    "/setting/q_donkey_car_mini.set",
    "/setting/q_donkey_car_mini.set"
};

static const char *kuppaBodyMini[2] = {
    "/setting/r_koopa_car_mini.set",
    "/setting/r_koopa_car_mini.set"
};

static const char *luigiBodyMini[2] = {
    "/setting/j_luigi_car_mini.set",
    "/setting/j_luigi_car_mini.set"
};

static const char *babyluigiBodyMini[2] = {
    "/setting/b_babyluigi_car_mini.set",
    "/setting/b_babyluigi_car_mini.set"
};

static const char *daisyBodyMini[2] = {
    "/setting/l_daisy_car_mini.set",
    "/setting/l_daisy_car_mini.set"
};

static const char *catherineBodyMini[2] = {
    "/setting/n_catherine_car_mini.set",
    "/setting/n_catherine_car_mini.set"
};

static const char *patapataBodyMini[2] = {
    "/setting/d_patapata_car_mini.set",
    "/setting/d_patapata_car_mini.set"
};

static const char *diddykongBodyMini[2] = {
    "/setting/e_diddykong_car_mini.set",
    "/setting/e_diddykong_car_mini.set"
};

static const char *waluigiBodyMini[2] = {
    "/setting/o_waluigi_car_mini.set",
    "/setting/o_waluigi_car_mini.set"
};

static const char *koopajrBodyMini[2] = {
    "/setting/f_koopajr_car_mini.set",
    "/setting/f_koopajr_car_mini.set"
};

static const char *kinopioBodyMini[2] = {
    "/setting/g_kinopio_car_mini.set",
    "/setting/g_kinopio_car_mini.set"
};

static const char *kinopiogirlBodyMini[2] = {
    "/setting/h_kinopiogirl_car_mini.set",
    "/setting/h_kinopiogirl_car_mini.set"
};

static const char *pakkunBodyMini[2] = {
    "/setting/s_pakkun_car_mini.set",
    "/setting/s_pakkun_car_mini.set"
};

static const char *teresaBodyMini[2] = {
    "/setting/t_teresa_car_mini.set",
    "/setting/t_teresa_car_mini.set"
};

static const char *extraBodyMini[2] = {
    "/setting/u_extra_car_mini.set",
    "/setting/u_extra_car_mini.set"
};

static const char **settingPtr2[21] = {
    marioBody, donkyBody, yossyBody, nokonokoBody,
    peachBody, babymarioBody, warioBody, kuppaBody,
    luigiBody, diddykongBody, catherineBody, patapataBody,
    daisyBody, babyluigiBody, waluigiBody, koopajrBody,
    kinopioBody, kinopiogirlBody, teresaBody, pakkunBody,
    extraBody
};

static const char **settingMiniPtr2[21] = {
    marioBodyMini, donkyBodyMini, yossyBodyMini, nokonokoBodyMini,
    peachBodyMini, babymarioBodyMini, warioBodyMini, kuppaBodyMini,
    luigiBodyMini, diddykongBodyMini, catherineBodyMini, patapataBodyMini,
    daisyBodyMini, babyluigiBodyMini, waluigiBodyMini, koopajrBodyMini,
    kinopioBodyMini, kinopiogirlBodyMini, teresaBodyMini, pakkunBodyMini,
    extraBodyMini
};

// comments inside functions are inline functions being called in that function

void KartBody::DegubBody(unsigned long unknown) {
    SysDebug::checkNaNMatrix(_110, unknown);
    SysDebug::checkNaNVector(&mVel, unknown);
    SysDebug::checkNaNVector(&mWg, unknown);
    SysDebug::checkNaNVector(&_2cc, unknown);
    SysDebug::checkNaNVector(&_2d8, unknown);
}

void KartBody::MakeMassBody(f32 f1, f32 f2, f32 f3, f32 f4) {
    f32 massBodyMultiplier = f2 * f3 * f4 * f1 * 8.0f;
    _3a4 = massBodyMultiplier;
    massBodyMultiplier = (massBodyMultiplier / 12.0f) * 4.0f;
    _230.set(
        massBodyMultiplier * (f3 * f3 + f4 * f4),
        massBodyMultiplier * (f4 * f4 + f2 * f2),
        massBodyMultiplier * (f2 * f2 + f3 * f3)
    );
    return;
}

void KartBody::MakeRigidVertexBody(f32 f1, f32 f2, f32 f3, f32 f4) {
    MakeMassBody(f1, f2, f3, f4);
}

void KartBody::SetUpRigidBodyPose(JGeometry::TVec3f *inVecOne, JGeometry::TVec3f *inVecTwo) {
    Mtx mtx;
    
    mPos.set(inVecOne->x, inVecOne->y, inVecOne->z);
    mPrevPos.set(inVecOne->x, inVecOne->y, inVecOne->z);
    mVel.zero();
    mWg.zero();
    _2cc.zero();
    _2d8.zero();
    _2c0.zero();
    mSpeed = 0.0f;
    _448 = 0.0f;
    mCarRPM = 0.0f;

    _338.set(inVecTwo->x, inVecTwo->y, inVecTwo->z);

    GetKartCtrl()->RotYMatrix(mtx, std::atan2f(inVecTwo->x,inVecTwo->z));
    GetKartCtrl()->SetPosePosMatrix(_110, mtx, &mPos);

    PSMTXCopy(_110, mPlayerPosMtx);
    PSMTXCopy(_110, _1a0);

    f32 kartBodyOffset = GetKartCtrl()->GetKartBodyOffset(mMynum);
    mPlayerPosMtx[0][3] += mPlayerPosMtx[0][1] * kartBodyOffset;
    mPlayerPosMtx[1][3] += mPlayerPosMtx[1][1] * kartBodyOffset;
    mPlayerPosMtx[2][3] += mPlayerPosMtx[2][1] * kartBodyOffset;

    _1a0[0][3] = mPlayerPosMtx[0][3];
    _1a0[1][3] = mPlayerPosMtx[1][3];
    _1a0[2][3] = mPlayerPosMtx[2][3];

    _2f0.set(_110[0][0], _110[1][0], _110[2][0]);
    _2fc.set(_110[0][1], _110[1][1], _110[2][1]);
    _308.set(_110[0][2], _110[1][2], _110[2][2]);
}

extern "C" double ddCameraGekkoSeedForView(double);
void KartBody::SetUpRigidBodyStartGridPose() {
    JGeometry::TVec3f vec1;
    JGeometry::TVec3f vec2;
    JGeometry::TVec3f vec3;

    auto madd=[](float x,float y,float z){return float(double(x)*double(y)+double(z));};
    const auto cross=[&](auto &v,const auto &a,const auto &b){
        v.set(madd(a.y,b.z,-(b.y*a.z)),-madd(a.x,b.z,-(b.x*a.z)),-madd(a.y,b.x,-(b.y*a.x)));
    };
    JGeometry::TVec3f a,b;
    a.sub(getSus(2)->_c0,getSus(1)->_c0); b.sub(getSus(1)->_c0,getSus(0)->_c0);
    cross(vec1,a,b);
    const float n=madd(vec1.z,vec1.z,vec1.x*vec1.x)+vec1.y*vec1.y;
    if(n>32.f*1.1920928955078125e-7f){
        const float v=(float)ddCameraGekkoSeedForView(n);
        vec1.scale((.5f*v)*(-madd(n,v*v,-3.f)));
    }

    vec1.scale(-1.0f);
    cross(vec2,vec1,_338);
    cross(vec3,vec2,vec1);

    _110[0][0] = vec2.x;
    _110[1][0] = vec2.y;
    _110[2][0] = vec2.z;

    _110[0][1] = vec1.x;
    _110[1][1] = vec1.y;
    _110[2][1] = vec1.z;

    _110[0][2] = vec3.x;
    _110[1][2] = vec3.y;
    _110[2][2] = vec3.z;

    mPos.x = (
        getSus(0)->_c0.x + 
        getSus(1)->_c0.x + 
        getSus(2)->_c0.x + 
        getSus(3)->_c0.x
    ) / 4.0f;

    mPos.y = (
        getSus(0)->_c0.y + 
        getSus(1)->_c0.y + 
        getSus(2)->_c0.y + 
        getSus(3)->_c0.y
    ) / 4.0f;
    
    mPos.z = (
        getSus(0)->_c0.z + 
        getSus(1)->_c0.z + 
        getSus(2)->_c0.z + 
        getSus(3)->_c0.z
    ) / 4.0f;

    _110[0][3] = mPos.x;
    _110[1][3] = mPos.y;
    _110[2][3] = mPos.z;

    PSMTXCopy(_110, mPlayerPosMtx);
    PSMTXCopy(_110, _1a0);

    f32 kartBodyOffset = GetKartCtrl()->GetKartBodyOffset(mMynum);

    mPlayerPosMtx[0][3] = madd(mPlayerPosMtx[0][1],kartBodyOffset,mPlayerPosMtx[0][3]);
    mPlayerPosMtx[1][3] = madd(mPlayerPosMtx[1][1],kartBodyOffset,mPlayerPosMtx[1][3]);
    mPlayerPosMtx[2][3] = madd(mPlayerPosMtx[2][1],kartBodyOffset,mPlayerPosMtx[2][3]);

    _1a0[0][3] = mPlayerPosMtx[0][3];
    _1a0[1][3] = mPlayerPosMtx[1][3];
    _1a0[2][3] = mPlayerPosMtx[2][3];

    _2f0.set(_110[0][0], _110[1][0], _110[2][0]);
    _2fc.set(_110[0][1], _110[1][1], _110[2][1]);
    _308.set(_110[0][2], _110[1][2], _110[2][2]);

    mKartLoader->getExModelBody()->setBaseTRMtx(mPlayerPosMtx);
}

void KartBody::DoForce(JGeometry::TVec3f *inVecOne, JGeometry::TVec3f *inVecTwo) {
    JGeometry::TVec3f vecOne;
    JGeometry::TVec3f vecTwo;
    
    vecTwo.set(inVecOne->x - mPos.x, inVecOne->y - mPos.y, inVecOne->z - mPos.z);
    vecOne.cross(vecTwo, *inVecTwo);
    _2cc.add(_2cc, *inVecTwo);
    _2d8.add(_2d8, vecOne);
}

void KartBody::DoTq(JGeometry::TVec3f *inVecOne, JGeometry::TVec3f *inVecTwo) {
    JGeometry::TVec3f vecOne;
    JGeometry::TVec3f vecTwo;
    
    vecTwo.set(inVecOne->x - mPos.x, inVecOne->y - mPos.y, inVecOne->z - mPos.z);
    vecOne.cross(vecTwo, *inVecTwo);
    _2d8.add(_2d8, vecOne);
}

void KartBody::DoForceOnly(KartBody *kartBody, JGeometry::TVec3f *inVecOne, JGeometry::TVec3f *inVecTwo) {
    JGeometry::TVec3f vecOne;
    JGeometry::TVec3f vecTwo;

    vecTwo.set(
        inVecOne->x - kartBody->mPos.x,
        inVecOne->y - kartBody->mPos.y,
        inVecOne->z - kartBody->mPos.z
    );
    vecOne.cross(vecTwo, *inVecTwo);
    kartBody->_2cc.add(kartBody->_2cc, *inVecTwo);
}

void KartBody::DoForceOnly(JGeometry::TVec3f *inVecOne, JGeometry::TVec3f *inVecTwo) {
    JGeometry::TVec3f vecOne;
    JGeometry::TVec3f vecTwo;
    
    vecTwo.set(inVecOne->x - mPos.x, inVecOne->y - mPos.y, inVecOne->z - mPos.z);
    vecOne.cross(vecTwo, *inVecTwo);
    _2cc.add(_2cc, *inVecTwo);
    return;
}

void KartBody::DoGForce() {
    auto ddRace=RCMGetManager();
    if(ddRace&&ddRace->mRaceInfo&&ddRace->getConsoleNumber()==1&&(ddRace->isRaceModeGp()||ddRace->isRaceModeTA())&&unsigned(mIdx)<21){ddinertia::run<ddinertia::fn_80298CE0>(this);return;}
    JGeometry::TVec3f vecGForce;
    f32 gravity;

    // Select gravity based on car status flags
    if ((mCarStatus & 0x100000) != 0) {
        gravity = -11.8f;
    } else if ((mCarStatus & 0x3) != 0) {
        gravity = -18.0f;
    } else if ((mCarStatus & 0x20000009000uLL) != 0) {
        gravity = -13.5f;
    } else {
        gravity = _3a0;
    }

    vecGForce.set(0.0f, gravity * _3a4, 0.0f);

    if (mBodyGround.getAttribute() != 6) {
        if (_458 > 60.0f && _32c.y < 0.705f && getTouchNum() != 0) {
            vecGForce.x += _3a0 * _3a4 * _2fc.x * 0.3f;
            vecGForce.y += _3a0 * _3a4 * _2fc.y * 0.3f;
            vecGForce.z += _3a0 * _3a4 * _2fc.z * 0.3f;

            _4d8 = 0.0f;
            _4d4 = 0.0f;
            _4c4 = 0.0f;
            _4c0 = 0.0f;

        } else if ((mCarStatus & 0x8000) != 0 && getTouchNum() != 0) {
            vecGForce.x += _3a0 * _3a4 * _2fc.x * 0.3f;
            vecGForce.z += _3a0 * _3a4 * _2fc.z * 0.3f;
        }
    }

    DoForce(&mPos, &vecGForce);
}

void KartBody::CalcMovement(JGeometry::TVec3f* out, JGeometry::TVec3f* a, JGeometry::TVec3f* b, JGeometry::TVec3f* c) {
    out->x = (a->y * (c->y - c->z) * a->z + b->x) / c->x;
    out->y = (a->z * (c->z - c->x) * a->x + b->y) / c->y;
    out->z = (a->x * (c->x - c->y) * a->y + b->z) / c->z;
}

int KartBody::DoCalcWgVel() {
    auto ddRace=RCMGetManager();
    if(ddRace&&ddRace->mRaceInfo&&ddRace->getConsoleNumber()==1&&(ddRace->isRaceModeGp()||ddRace->isRaceModeTA())&&unsigned(mIdx)<21){return ddinertia::run<ddinertia::fn_80298F0C>(this);}
    JGeometry::TVec3f vec1; // 0x44
    JGeometry::TVec3f vec2; // 0x38
    JGeometry::TVec3f vec3; // 0x2c
    JGeometry::TVec3f vec4; // 0x20
    JGeometry::TVec3f vec5; // 0x14
    JGeometry::TVec3f vec6; // 0x8, declared, but unused...?

    DegubBody(0x21);
    vec5.div(_3a4, _2cc);
    vec5.scale(mSpeedScale);
    mVel.add(vec5);

    DegubBody(0x22);
    GetKartCtrl()->DevMatrixByVector(&vec1, &_2d8, _110);

    DegubBody(0x23);
    vec2.set(_230);

    if ((getThunder()->mFlags & 1) != 0) {
        vec2.scale(getThunder()->getScale());
    }

    CalcMovement(&vec5, &mWg, &vec1, &vec2);
    vec3.set(
        mSpeedScale * vec5.x / 2.0f + mWg.x,
        mSpeedScale * vec5.y / 2.0f + mWg.y,
        mSpeedScale * vec5.z / 2.0f + mWg.z
    );

    CalcMovement(&vec5, &vec3, &vec1, &vec2);
    vec4.set(mSpeedScale * vec5.x, mSpeedScale * vec5.y, mSpeedScale * vec5.z);
    mWg.add(vec4);

    DegubBody(0x24);
    int statusCrl = getStrat()->DoStatusCrl();

    DegubBody(0x25);
    if ((mGameStatus & 0x20) != 0) {
        getGame()->DoStopItm();
    }
    if ((mCarStatus & 0x80001080000) == 0) {
        getStrat()->DoWgCrl(0.523333f);
    }

    DegubBody(0x26);
    PSMTXMultVecSR(_110, &mWg, &_2c0);

    _2cc.zero();
    _2d8.zero();
    DegubBody(0x27);

    return statusCrl;
}

void KartBody::DoPose() {
    auto ddRace=RCMGetManager();
    if(ddRace&&ddRace->mRaceInfo&&ddRace->getConsoleNumber()==1&&(ddRace->isRaceModeGp()||ddRace->isRaceModeTA())&&unsigned(mIdx)<21){ddinertia::run<ddinertia::fn_8029918C>(this);return;}
    Mtx mtxUnknown1;
    Mtx mtxUnknown2;
    JGeometry::TVec3f vecPos;
    JGeometry::TVec3f vecUnknown;

    int wgVel = DoCalcWgVel();

    _254.set(_1a0[0][3], _1a0[1][3], _1a0[2][3]);
    mPrevPos.set(mPos);

    if (wgVel != 2) {
        getStrat()->ShakeGround();
        getStrat()->DoAdjustment();

        if (wgVel == 3) {
            vecPos.set(mPos.x, mPos.y + mEffctVel.y, mPos.z);
        } else {
            vecPos.set(mPos.x + mEffctVel.x, mPos.y + mEffctVel.y, mPos.z + mEffctVel.z);
        }

        vecUnknown.set(mSpeedScale * _2c0.x, mSpeedScale * _2c0.y, mSpeedScale * _2c0.z);
        GetKartCtrl()->OmegaMatrix(mtxUnknown1, &vecUnknown, 0.0f);
        GetKartCtrl()->MulMatrix(mtxUnknown2, _110, mtxUnknown1);
        GetKartCtrl()->AddMatrix(_110, mtxUnknown2);

        getStrat()->DoPoseCrl();

        GetKartCtrl()->NormalizeMatrix(_110);
        mPos.set(vecPos.x, vecPos.y, vecPos.z);

        GetKartCtrl()->SetPosMatrix(_110, &vecPos);
        wgVel = mIdx;

#line 840
        JUT_MINMAX_ASSERT(0, mIdx, 22);
        
        PSMTXCopy(_110, mPlayerPosMtx);

        f32 kartBodyOffset = GetKartCtrl()->GetKartBodyOffset(mMynum);

        mPlayerPosMtx[0][3] = mPlayerPosMtx[0][1] * kartBodyOffset + mPlayerPosMtx[0][3];
        mPlayerPosMtx[1][3] = mPlayerPosMtx[1][1] * kartBodyOffset + mPlayerPosMtx[1][3];
        mPlayerPosMtx[2][3] = mPlayerPosMtx[2][1] * kartBodyOffset + mPlayerPosMtx[2][3];

        _2f0.set(_110[0][0], _110[1][0], _110[2][0]);
        _2fc.set(_110[0][1], _110[1][1], _110[2][1]);
        _308.set(_110[0][2], _110[1][2], _110[2][2]);
    }
}

void KartBody::DoCalcMassMatrix(Mtx massMatrix, f32 mass, JGeometry::TVec3f* invInertiaDiag, JGeometry::TVec3f* offset) {
    f32 invInertiaX = 1.0f / invInertiaDiag->x;
    f32 invInertiaY = 1.0f / invInertiaDiag->y;
    f32 invInertiaZ = 1.0f / invInertiaDiag->z;
    f32 invMass     = 1.0f / mass;

    massMatrix[0][0] = (invInertiaY * offset->z * offset->z) + (invInertiaZ * offset->y * offset->y) + invMass;
    massMatrix[1][0] = -invInertiaZ * offset->x * offset->y;
    massMatrix[2][0] = -invInertiaY * offset->x * offset->z;
    massMatrix[0][1] = massMatrix[1][0];
    massMatrix[1][1] = (invInertiaZ * offset->x * offset->x) + (invInertiaX * offset->z * offset->z) + invMass;
    massMatrix[2][1] = -invInertiaX * offset->y * offset->z;
    massMatrix[0][2] = massMatrix[2][0];
    massMatrix[1][2] = massMatrix[2][1];
    massMatrix[2][2] = (invInertiaX * offset->y * offset->y) + (invInertiaY * offset->x * offset->x) + invMass;
    return;
}

void KartBody::WallFriction(JGeometry::TVec3f *wallFriction, f32 mass, JGeometry::TVec3f *invInertiaDiag,
    JGeometry::TVec3f *offset, JGeometry::TVec3f *initialImpulse, f32 frictionValue)
{
    f32 invertedImpulse[3];
    f32 vecFriction[3];

    Mtx massMatrix;
    DoCalcMassMatrix(massMatrix, mass, invInertiaDiag, offset);
    
    Mtx33 newMassMatrix;
    newMassMatrix[0][0] = massMatrix[0][0];
    newMassMatrix[1][0] = massMatrix[1][0];
    newMassMatrix[2][0] = massMatrix[2][0];
    newMassMatrix[0][1] = massMatrix[0][1];
    newMassMatrix[1][1] = massMatrix[1][1];
    newMassMatrix[2][1] = massMatrix[2][1];
    newMassMatrix[0][2] = massMatrix[0][2];
    newMassMatrix[1][2] = massMatrix[1][2];
    newMassMatrix[2][2] = massMatrix[2][2];

    invertedImpulse[0] = -initialImpulse->x;
    invertedImpulse[1] = -initialImpulse->y;
    invertedImpulse[2] = -initialImpulse->z;

    if (GetKartCtrl()->Gauss(newMassMatrix, invertedImpulse, vecFriction) == 0.0f) {
        wallFriction->zero();
    } else {
        wallFriction->set(vecFriction[0], vecFriction[1], vecFriction[2]);

        f32 vecLength = GetKartCtrl()->VectorLength(wallFriction);
        f32 frictionLimit = frictionValue * frictionValue;

        if (vecLength > frictionLimit) {
            if (vecLength > 0.0f) {
                wallFriction->scale(GetKartCtrl()->SpeedySqrtf(frictionLimit / vecLength));
            } else {
                wallFriction->zero();
            }
        }
    }
}

void KartBody::GroundReflection(JGeometry::TVec3f *inVecOne, JGeometry::TVec3f *inVecTwo, f32 f1, f32 f2, f32 f3) { 
    JGeometry::TVec3f vec0x5c;   // 0x5C
    JGeometry::TVec3f vec0x50;   // 0x50
    JGeometry::TVec3f vec0x44;   // 0x44
    JGeometry::TVec3f vec0x38;   // 0x38
    JGeometry::TVec3f vec0x2c;   // 0x2c
    JGeometry::TVec3f vec0x20;   // 0x20
    JGeometry::TVec3f vec0x14;   // 0x14
    JGeometry::TVec3f vec0x08;   // 0x08

    // For some reason, moving `_424` and `_3a4` to separate variables corrects order...
    f32 fVar4 = _424;
    f32 fVar5 = _3a4;
    f32 fVar7 = fVar4 * fVar5;
    f32 fVar6 = ((1.0f - f1) * _428 * fVar5);

    GetKartCtrl()->DevMatrixByVector(&vec0x38, inVecTwo, mPlayerPosMtx);
    GetKartCtrl()->DevCrdMatrixByVector(&vec0x14, inVecOne, mPlayerPosMtx);
    GetKartCtrl()->DevMatrixByVector(&vec0x50, &mVel, mPlayerPosMtx);

    vec0x44.cross(mWg, vec0x14);
    vec0x08.set(vec0x50.x + vec0x44.x,
                vec0x50.y + vec0x44.y,
                vec0x50.z + vec0x44.z);
    f32 fVar3 = vec0x08.dot(vec0x38);
    f32 fVar1 = fVar7 * f3 - (fVar6 * fVar3);
    if (fVar1 < 0.0f) {
        return;
    }

    f32 yScale = fVar1 / _3a4;
    if (((mCarStatus & 0x100000) == 0) && (yScale > 65.0f)) {
        yScale = 65.0f;
    }
    yScale = (yScale * _3a4);
    vec0x50.set(vec0x38.x * fVar1, vec0x38.y * yScale, vec0x38.z * fVar1); 
    GetKartCtrl()->MulMatrixByVector(&vec0x5c, &vec0x50, mPlayerPosMtx);
    DoForce(inVecOne, &vec0x5c);
    if (f2 > 0.0f) {
        GetKartCtrl()->SetVector(&vec0x2c,
            vec0x08.x - fVar3 * vec0x38.x,
            vec0x08.y - fVar3 * vec0x38.y,
            vec0x08.z - fVar3 * vec0x38.z
        );
        WallFriction(&vec0x5c, _3a4, &_230, &vec0x14, &vec0x2c, f2 * fVar1);
        GetKartCtrl()->OuterCalc(&vec0x20, &vec0x14, &vec0x5c);
        GetKartCtrl()->MulMatrixByVector(&vec0x50, &vec0x5c, mPlayerPosMtx);

        GetKartCtrl()->AddVector(&mVel, vec0x50.x / _3a4, vec0x50.y / _3a4, vec0x50.z / _3a4);
        mVel.scale(1.01f);
        GetKartCtrl()->AddVector(&mWg, vec0x20.x / _230.x, vec0x20.y / _230.y, vec0x20.z / _230.z); 
        mWg.scale(1.01f);
        getStrat()->DoVelCrl((_3f0 / 2.16f) / mSpeedScale);
    }
    GetKartCtrl()->MulMatrixByVector(&_2c0, &mWg, mPlayerPosMtx);
}

void KartBody::WallFallReflection(JGeometry::TVec3f *v1, JGeometry::TVec3f *v2) {
    // UNUSED, but seems to be the candidate function that first made use of 15.0f
    // entirely fabricated, probably not close to the original at all
    JGeometry::TVec3f wallNormalVec;

    _2a8.zero();
    f32 angle = v1->dot(*v2);

    WallReflection(&wallNormalVec, _40c, _408, angle);
    if ((angle > 15.0f) && ((mGameStatus & 0x200) == 0)) {
        JPEffectPerformer::setEffect(JPEffectPerformer::Effect_Unknown5, mMynum, *v1, 2);
    }
}

void KartBody::RigidReflectionAnime(KartBody *kartBodyOne, KartBody *kartBodyTwo, f32 f3, f32 f4) {
    JGeometry::TVec3f unknownCross;
    JGeometry::TVec3f kartsRelativePos;
    
    if ((mGameStatus & 0x20) != 0) {
        return;
    }
    kartsRelativePos.sub(kartBodyOne->mPos, kartBodyTwo->mPos);
    kartsRelativePos.normalize();

    unknownCross.cross(kartBodyTwo->_308, kartsRelativePos);
    if ((getChecker()->CheckOnlyTandemPartsClearKey(mMynum) == 0) && (getGame()->mCountDownDuration == 0)) {
        if (f3 <= f4) {
            if (GetKartCtrl()->getKartAnime(mMynum)->IsAttack(mMynum) == 0) {
                if (unknownCross.y <= 0.0f) {
                    GetKartCtrl()->getKartAnime(kartBodyTwo->mMynum)->mFlags |= 0x10;
                } else {
                    GetKartCtrl()->getKartAnime(kartBodyTwo->mMynum)->mFlags |= 0x20;
                }
                GetKartCtrl()->getKartSound(kartBodyTwo->mMynum)->DoStrikeVoice();
            }
        } else {
            if (GetKartCtrl()->getKartAnime(mMynum)->IsDangerPlusAnime(mMynum) == 0) {
                if (unknownCross.y > 0.0f) {
                    GetKartCtrl()->getKartAnime(kartBodyTwo->mMynum)->mFlags |= 0x4000000;
                } else {
                    GetKartCtrl()->getKartAnime(kartBodyTwo->mMynum)->mFlags |= 0x2000000;
                }
                GetKartCtrl()->getKartSound(kartBodyTwo->mMynum)->DoStaggerVoice();
            }
        }
    }
}

bool KartBody::RigidReflectionPower(KartBody *kartBodyOne, KartBody *kartBodyTwo, f32 *f3, f32 *f4) {
    if (((kartBodyOne->mCarStatus & 0x40000) == 0) && ((kartBodyTwo->mCarStatus & 0x40000) != 0)) {
        kartBodyTwo->getStrat()->DoPowerMotor(1.0f, 5, 0);
        return true;
    }
    else if (((kartBodyOne->mCarStatus & 0x44004) == 0) && ((kartBodyTwo->mCarStatus & 0x4004) != 0)) {
        kartBodyTwo->getStrat()->DoPowerMotor(1.0f, 5, 0);
        return true;
    }
    else if (((kartBodyOne->getThunder()->mFlags & 1) != 0) && ((kartBodyTwo->getThunder()->mFlags & 1) == 0)) {
        kartBodyTwo->getStrat()->DoPowerMotor(1.0f, 5, 0);
        return true;
    }
    else if (((kartBodyOne->getDamage()->mFlags & 0x170) != 0) && ((kartBodyTwo->getDamage()->mFlags & 0x170) == 0)) {
        kartBodyTwo->getStrat()->DoPowerMotor(1.0f, 5, 0);
        return true;
    }
    else if (((kartBodyOne->mCarStatus & 0x100000) != 0) && ((kartBodyTwo->mCarStatus & 0x100000) == 0)) {
        kartBodyTwo->getStrat()->DoPowerMotor(1.0f, 5, 0);
        return true;
    }
    
    *f3 = kartBodyOne->_420 / kartBodyTwo->_420;
    if (*f3 <= 1.0f) {
        *f3 = 1.0f;
    } else {
        *f3 *= 1.5f;
    }

    *f4 = kartBodyTwo->_420 / kartBodyOne->_420;
    if (*f4 <= 1.0f) {
        *f4 = 1.0f;
    } else {
        *f4 *= 1.5f;
    }

    if ((kartBodyOne->mCarStatus & 0x40000) != 0 && (kartBodyTwo->mCarStatus & 0x40000) == 0) {
        *f3 = 3.0f;
        *f4 = 1.0f;
        kartBodyTwo->_590 |= 0x10;
        kartBodyTwo->mUnkSub10c = kartBodyOne;  // Interesting...
        getStrat()->DoMotor(MotorManager::MotorType_2);
        if ((kartBodyOne->mCarStatus & 0x10) == 0) {
            GetKartCtrl()->getKartSound(kartBodyOne->mMynum)->DoKartsetSeSound(0x1005a);
        }
        return false;
    }

    if (((kartBodyOne->mCarStatus & 0x4000) != 0) && ((kartBodyTwo->mCarStatus & 0x4000) == 0)) {
        *f3 = 3.0f;
        *f4 = 1.0f;
        kartBodyTwo->getDamage()->mFlags |= 2;
        kartBodyTwo->mUnkSub10c = kartBodyOne;
        kartBodyTwo->getTumble()->MakeDashTumble();
        return false;
    }

    if (((kartBodyOne->getThunder()->mFlags & 1) == 0) &&
        ((kartBodyTwo->getThunder()->mFlags & 1) != 0)) {
        *f3 = 4.0f;
        *f4 = 1.0f;
        kartBodyTwo->getCrash()->DoRabbitMark();
        return false;
    }

    if (((kartBodyOne->mCarStatus & 4) != 0) && ((kartBodyTwo->mCarStatus & 4) == 0)) {
        *f3 = 3.0f;
        *f4 = 1.0f;
        kartBodyTwo->getDamage()->mFlags |= 4;
        return false;
    }

    if (((kartBodyOne->mCarStatus & 0x4004) != 0) && ((kartBodyTwo->mCarStatus & 0x4004) != 0)) {
        *f3 = 2.0f;
        *f4 = 2.0f;
        return false;
    }

    if (((kartBodyOne->getDamage()->mFlags & 0x170) == 0) &&
        ((kartBodyTwo->getDamage()->mFlags & 0x170) != 0)) {
        *f3 = 2.0f;
        *f4 = 1.0f;
        return false;
    }

    if (((kartBodyOne->mCarStatus & 0x100000) == 0) &&
        ((kartBodyTwo->mCarStatus & 0x100000) != 0)) {
        *f3 = 2.0f;
        *f4 = 1.0f;
        return false;
    }
    return false;
}

void KartBody::RigidReflection(KartBody *kartBodyOne, KartBody *kartBodyTwo, JGeometry::TVec3f *inVecOne,
          JGeometry::TVec3f *inVecTwo, f32 f1, f32 f2, f32 f3)
{
    JGeometry::TVec3f vec0x58;
    JGeometry::TVec3f vec0x4c;
    JGeometry::TVec3f vec0x40;
    JGeometry::TVec3f vec0x34;
    JGeometry::TVec3f vec0x28;
    JGeometry::TVec3f vec0x1c;
    JGeometry::TVec3f vec0x10;
    f32 fVar7;
    f32 fVar6;
    f32 fVar5;
    f32 fVar4;
    f32 fVar3 = f3;
    f32 fVar2 = f1;
    f32 fVar1;

    if (RigidReflectionPower(kartBodyOne, kartBodyTwo, &fVar7, &fVar6)) {
        return;
    }

    vec0x40.set(kartBodyTwo->mPrevPos);
    vec0x4c.set(*inVecOne);
    vec0x4c.y = vec0x40.y;

    kartBodyTwo->_284.sub(vec0x40, vec0x4c);
    kartBodyTwo->_284.normalize();
    kartBodyTwo->_284.scale(fVar3 / 2.0f);

    if ((kartBodyTwo->mCarStatus & 0x400) != 0) {
        kartBodyTwo->_284.zero();
    }

    fVar1 = fVar7 * (kartBodyOne->_3a4 + kartBodyTwo->_3a4);
    fVar5 = kartBodyOne->_410 * fVar1;
    fVar4 = (1.0f - fVar2) * kartBodyOne->_414 * fVar1;

    vec0x34.sub(*inVecOne, kartBodyTwo->mPrevPos);
    vec0x28.sub(*inVecOne, kartBodyOne->mPrevPos);
    vec0x10.zero();

    vec0x4c.cross(vec0x10, vec0x34);
    vec0x4c.add(kartBodyTwo->mVel);

    vec0x40.cross(vec0x10, vec0x28);
    vec0x40.add(kartBodyOne->mVel);

    vec0x1c.sub(vec0x4c, vec0x40);

    fVar2 = (kartBodyTwo->_308.angle(vec0x34) * 180.0f) / 3.141f;

    if (((kartBodyOne->mCarStatus & 0x100000) == 0) &&
        ((kartBodyTwo->mCarStatus & 0x100000) == 0) && fVar6 < fVar7 &&
        (fVar2 > 45.0f && fVar2 < 135.0f)) {

        fVar2 = (fVar7 / fVar6) * 130.0f;
        if (fVar2 > 300.0f) {
            fVar2 = 300.0f;
        }
        fVar1 = fVar2 * _3a4;
        vec0x58.set(inVecTwo->x * fVar1,inVecTwo->y * fVar1 * 0.1f, inVecTwo->z * fVar1);
        DoForceOnly(kartBodyTwo, inVecOne, &vec0x58);

        if ((kartBodyTwo->mCarStatus & 0x10) == 0) {
            if (fVar7 == 1.0f) {
                kartBodyTwo->getStrat()->DoPowerMotor(1.0f, 5, 0);
            } else {
                kartBodyTwo->getStrat()->DoPowerMotor(1.0f, 12, 0);
            }
        }
        RigidReflectionAnime(kartBodyOne, kartBodyTwo, fVar7, fVar6);
    } else {
        if ((kartBodyTwo->mCarStatus & 0x10) == 0) {
            kartBodyTwo->getStrat()->DoPowerMotor(1.0f, 5, 0);
        }
        if (((kartBodyOne->mCarStatus & 0x100000) == 0) &&
            ((kartBodyTwo->mCarStatus & 0x100000) == 0) &&
            fVar6 >= fVar7 && fVar2 > 45.0f && fVar2 < 135.0f) {
            RigidReflectionAnime(kartBodyOne, kartBodyTwo, fVar7, fVar6);
        }

        fVar2 = vec0x1c.dot(*inVecTwo);
        fVar2 = (fVar5 * fVar3 - (fVar4 * fVar2)) / _3a4;

        if (fVar2 < 0.0f) {
            return;
        }
        
        if (fVar2 < 3.0f) {
            fVar2 = 3.0f;
        }

        u16 uVar1 = (u16)(fVar2 / 3.0f);
        uVar1 /= 0xc;
        if (uVar1 > 0xc) {
            uVar1 = 0xc;
        }
        if ((kartBodyTwo->mCarStatus & 0x10) == 0) {
            kartBodyTwo->getStrat()->DoPowerMotor(1.0f, uVar1, 0);
        }
        fVar2 *= _3a4;
        vec0x58.set(inVecTwo->x * fVar2, inVecTwo->y * fVar2 * 0.1f, inVecTwo->z * fVar2);
        DoForceOnly(kartBodyTwo, inVecOne, &vec0x58);
    }
    return;
}

void KartBody::ObjectReflection(JGeometry::TVec3f *vecObj) {
    
    _29c.x = vecObj->x;
    _29c.y = vecObj->y;
    _29c.y = 0.0f;
    _29c.z = vecObj->z;
    
    if ((mCarStatus & 0x200100000) == 0) {
        f32 objLen = vecObj->length();
        if (objLen > 20.0f) {
            JPEffectPerformer::setEffect(JPEffectPerformer::Effect_Unknown6, mMynum, mPos, 0);
            if (objLen > 40.0f) {
                getStrat()->DoPowerMotor(1.0f, 10, 0);
            } else if (objLen > 30.0f) {
                getStrat()->DoPowerMotor(1.0f, 8, 0);
            } else if (objLen > 20.0f) {
                getStrat()->DoPowerMotor(1.0f, 5, 0);
            }
        } else if (objLen >= 10.0f) {
            getStrat()->DoPowerMotor(1.0f, 3, 0);
        }
        
        JGeometry::TVec3f objReflection;
        objReflection.set(*vecObj);
        objReflection.x = objReflection.x / mSpeedScale;
        objReflection.y = objReflection.y / mSpeedScale;
        objReflection.z = objReflection.z / mSpeedScale;
        objReflection.scale(2.0f);
        objReflection.scale(_3a4);
        DoForce(&mPos, &objReflection);
    }
}

void KartBody::ObjectWallReflection(GeographyObj* geoObj) {
    JGeometry::TVec3f geoPosition;
    JGeometry::TVec3f reflectionVector;
    JGeometry::TVec3f unusedVector;
    int myNum = mMynum;

    
    geoObj->getPosition(&geoPosition);
    geoObj->getColScaleRadius();

    f32 hitDepth = GetGeoObjMgr()->getKartHitDepthNormalObj(myNum);
    reflectionVector.set(*GetGeoObjMgr()->getKartHitRefVecNormalObj(myNum));
    
    JGeometry::TVec3f directionVector;
    geoPosition.y = mPos.y;
    directionVector.sub(geoPosition, mPos);
    directionVector.normalize();

    if (_308.angle(directionVector) <= 0.523333f) {
        mCarStatus |= 0x8000000;
    } else {
        mCarStatus &= 0xfffffffff7ffffff;
    }

    ObjectReflection(&reflectionVector);

    _29c.x = reflectionVector.x;
    _29c.y = 0.0f;
    _29c.z = reflectionVector.z;

    mCarStatus |= 0x4000000;

    if ((mCarStatus & 0x200100000) == 0) {
        if (hitDepth > 3.0f) {
            if (GetKartCtrl()->getKartSound(myNum)->mWallSoundActive == false) {
                getStrat()->DoMotor((MotorManager::MotorType)geoObj->getMotorType());
                GetKartCtrl()->getKartSound(myNum)->DoWallObjectSound(geoObj->getSoundID());
            }
        }
        reflectionVector.length();
        JGeometry::TVec3f scaledVec;

        scaledVec.set(reflectionVector);
        scaledVec.x /= mSpeedScale;
        scaledVec.y /= mSpeedScale;
        scaledVec.z /= mSpeedScale;

        scaledVec.scale(2.0f);
        scaledVec.scale(_3a4);
        DoForce(&mPos, &scaledVec);
        mCarStatus |= 0x4000000;
    }
}

bool KartBody::StarReact(GeographyObj *geoObj) {
    if ((mCarStatus & 0x40000) == 0) {
        return false;
    }

    u8 myNum = mMynum;
    
    KartCtrl *kartCtrl = GetKartCtrl();
    if (kartCtrl->getKartSound(myNum)->mWallSoundActive == true) {
        return true;
    }

    GetKartCtrl()->getKartSound(myNum)->mWallSoundActive = true;
    getStrat()->DoMotor((MotorManager::MotorType)geoObj->getMotorType());
    GetKartCtrl()->getKartSound(myNum)->DoKartsetSeSound(0x1005a);
    JPEffectPerformer::setEffect(JPEffectPerformer::Effect_Unknown12, mMynum, mPos, 0);
    return true;
}

void KartBody::CheckObjectReflection() {
    auto dr=RCMGetManager();if(dr&&dr->mRaceInfo&&dr->getConsoleNumber()==1&&(dr->isRaceModeGp()||dr->isRaceModeTA())&&unsigned(mIdx)<21&&unsigned(mMynum)<8){ddscenecontact::run<ddscenecontact::fn_8029B1DC>(this);return;}
    GeographyObj **geographyObjects;
    GeographyObj *geoObj;
    u8 myNum = mMynum;
    
    mCarStatus &= 0xfffffffff3ffffff;
    if (getChecker()->CheckSpecialDyn()) {
        return;
    }

    geographyObjects = GetGeoObjMgr()->getKartReactHitObjectList(myNum);

    // It's either variable assignments like this in if statements,
    // or nested if statements with too many braces... I hate nesting,
    // so I chose the "lesser evil" to make things more readable.
    if ((geoObj = geographyObjects[10]) != nullptr) {
        getDossin()->DoDossin();
    } else if ((geoObj = geographyObjects[9]) != nullptr) {
        if (!StarReact(geoObj)) {
            getCrash()->MakeBombCrash(nullptr);
        }
    } else if ((geoObj = geographyObjects[14]) != nullptr) {
        if (!StarReact(geoObj)) {
            getTumble()->MakePoiHanaTumble();
        }
    } else if ((geoObj = geographyObjects[19]) != nullptr) {
        if (!StarReact(geoObj)) {
            getCrash()->MakeFreezeCrash();
        }
    } else if ((geoObj = geographyObjects[11]) != nullptr) {
        if (!StarReact(geoObj)) {
            GetKartCtrl()->getKartSound(myNum)->DoWallObjectSound(geoObj->getSoundID());
            if (GetKartCtrl()->IsWallReact(myNum)) {
                ObjectWallReflection(geoObj);
            } else {
                getTumble()->DoTumble();
            }
        }
    } else if ((geoObj = geographyObjects[18]) != nullptr) {
        if (!StarReact(geoObj)) {
            GetKartCtrl()->getKartSound(myNum)->DoWallObjectSound(geoObj->getSoundID());
            if (GetKartCtrl()->IsWallReact(myNum)) {
                ObjectWallReflection(geoObj);
            } else {
                getTumble()->DoPakunTumble();
            }
        }
    } else if ((geoObj = geographyObjects[15]) != nullptr) {
        if (!StarReact(geoObj)) {
            GetKartCtrl()->getKartSound(myNum)->DoWallObjectSound(geoObj->getSoundID());
            if (GetKartCtrl()->IsWallReact(myNum)) {
                ObjectWallReflection(geoObj);
            } else {
                getTumble()->DoHanaTumble();
            }
        }
    } else if ((geoObj = geographyObjects[13]) != nullptr) {
        if (!StarReact(geoObj)) {
            getCrash()->MakeBurn(nullptr);
        }
    } else if ((geoObj = geographyObjects[4]) != nullptr) {
        if (!StarReact(geoObj)) {
            GetKartCtrl()->getKartSound(myNum)->DoWallObjectSound(geoObj->getSoundID());
            if (GetKartCtrl()->GetCarSpeed(myNum) <= 80.0f || GetKartCtrl()->IsWallReact(myNum)) {
                ObjectWallReflection(geoObj);
            } else {
                getCrash()->MakeSpin(nullptr);
            }
        }
    } else if ((geoObj = geographyObjects[3]) != nullptr) {
        if (!StarReact(geoObj)) {
            GetKartCtrl()->getKartSound(myNum)->DoWallObjectSound(geoObj->getSoundID());
            if (GetKartCtrl()->GetCarSpeed(myNum) <= 80.0f || GetKartCtrl()->IsWallReact(myNum)) {
                ObjectWallReflection(geoObj);
            } else {
                getCrash()->MakeHalfSpin(nullptr);
            }
        }
    }

    if (geographyObjects[15] == nullptr && geographyObjects[1] == nullptr) {
        if (geoObj == nullptr) {
            GetKartCtrl()->getKartSound(myNum)->mWallSoundActive = false;
        }
    } else {
        geoObj = (geographyObjects[15] != nullptr)
            ? geographyObjects[15] 
            : geographyObjects[1];
        ObjectWallReflection(geoObj);
    }
    return;
}

void KartBody::CheckRoofReflection() {
    auto dr=RCMGetManager();if(dr&&dr->mRaceInfo&&dr->getConsoleNumber()==1&&(dr->isRaceModeGp()||dr->isRaceModeTA())&&unsigned(mIdx)<21&&unsigned(mMynum)<8){ddscenecontact::run<ddscenecontact::fn_8029BBF0>(this);return;}
    JGeometry::TVec3f currentPlayerPos;
    JGeometry::TVec3f unknownVec;

    currentPlayerPos.set(
        mPlayerPosMtx[0][3], 
        mPlayerPosMtx[1][3], 
        mPlayerPosMtx[2][3]
    );

    mRoofArea.searchRoof(currentPlayerPos);
    if (!mRoofArea.isInside()) {
        return;
    }

    // Why use a case statement on a Boolean?!
    switch ((u8)getChecker()->CheckSpecialDyn()) {
        case 0:
            break;
        default:
            return;
    }

    mRoofArea.getRoofPosition(&currentPlayerPos);
    mRoofArea.getRoofPosition(&unknownVec);
    if (!(mPlayerPosMtx[1][3] - (currentPlayerPos.y - 180.0f) <= 0.0f)) {
        if (mVel.y < 0.0f) {
            return;
        }
        mVel.y = -3.0f;
        _2cc.zero();
    }
}

void KartBody::WallReflection(JGeometry::TVec3f *inVec, f32 f2, f32 f3, f32 f4) {
    JGeometry::TVec3f unknownVec;
    unknownVec.x = inVec->x * f4;
    unknownVec.y = inVec->y * f4;
    unknownVec.z = inVec->z * f4;
    _2a8.set(unknownVec);

    JGeometry::TVec3f vec0x50;  // 0x50
    JGeometry::TVec3f vec0x44;  // 0x44
    JGeometry::TVec3f vec0x38;  // 0x38
    JGeometry::TVec3f vec0x2c;  // 0x2c
    JGeometry::TVec3f vec0x20;  // 0x20
    JGeometry::TVec3f vec0x14;  // 0x14
    JGeometry::TVec3f vec0x08;  // 0x08

    f32 dVar3 = _3a4;
    f32 dVar4 = _400 * dVar3;
    f32 dVar5 = (1.0f - f2) * _404 * dVar3;

    GetKartCtrl()->DevMatrixByVector(&vec0x38, inVec, mPlayerPosMtx);
    GetKartCtrl()->DevMatrixByVector(&vec0x50, &mVel, mPlayerPosMtx);

    vec0x08.set(vec0x50.x, vec0x50.y, vec0x50.z);

    f32 fVar1 = (dVar4 * f4 - dVar5 * vec0x08.dot(vec0x38));
    if (fVar1 < 0.0f) {
        return;
    }

    vec0x50.set(vec0x38.x * fVar1, vec0x38.y * fVar1, vec0x38.z * fVar1);
    GetKartCtrl()->MulMatrixByVector(&unknownVec, &vec0x50, mPlayerPosMtx);
    DoForce(&mPos, &unknownVec);
}

void KartBody::GroundBoundReflection(CrsGround crsGround, JGeometry::TVec3f *wallVertex) {
    // UNUSED
}

void KartBody::GroundVertexReflection(int index, CrsGround crsGround, JGeometry::TVec3f *inVec, u8 *someFlag){
    JGeometry::TVec3f crsNormal;
    
    f32 crsHeight = crsGround.getHeight();
    crsGround.getNormal(&crsNormal);

    f32 relativeHeight = crsHeight - inVec->y;
    if (relativeHeight >= 0.0f) {
        if ((mCarStatus & 0x8000) != 0) {
            GroundReflection(inVec, &crsNormal, _430, 0.01f, relativeHeight);
            *someFlag = 1;
        } else if ((mCarStatus & 0x100000) == 0) {
            GroundReflection(inVec, &crsNormal, _430, 0.1f, relativeHeight);
        } else {
            GroundReflection(inVec, &crsNormal, _430, _42c, relativeHeight);
        }
    }
    _1d0[index].set(*inVec);
    return;
}

void KartBody::WallVertexReflection(CrsGround crsGround, JGeometry::TVec3f *wallVertex, u8 *unknownBool1, u8 *unknownBool2) {
    JGeometry::TVec3f wallNormalVec;

    _2a8.zero();

    f32 wallAngle = crsGround.getWallNormal(&wallNormalVec, nullptr);
    f32 angle = wallAngle;

    if (wallAngle >= 0.0f) {
        *unknownBool2 = 1;
        WallReflection(&wallNormalVec, _40c, _408, angle);
        if ((_458 > 30.0f && angle > 15.0f) && ((mGameStatus & 0x200) == 0)) {
            if (crsGround.getMaterial() != CrsGround::Mat_255) {
                JPEffectPerformer::setEffect(JPEffectPerformer::Effect_Unknown5, mMynum, *wallVertex, 2);
            }

            const bool listener275=ddPilot&&!mMynum&&!(mGameStatus&0x10)&&!RaceMgr::getManager()->isReplayMode();
            if (listener275||(mGameStatus & 2) != 0) {
                wallAngle = (angle / 120.0f);
                if (wallAngle > 1.0f) {
                    wallAngle = 1.0f;
                }
                
                if (listener275||getChecker()->CheckPlayer() != 0) {
                    GetKartCtrl()->getKartSound(mMynum)->DoWallHitSound(wallAngle, crsGround.getMaterial());
                }
            }
        }

        angle = _2f0.angle(wallNormalVec);
        if (((mCarStatus & 0x100000) == 0) && (getTouchNum() != 0)) {
            if (_458 > 30.0f) {
                if ((angle > 1.046666f) && (angle < 2.0933299f)) {
                    *unknownBool1 = 1;
                }
            }
            else if ((angle > 0.348888f) && (angle < 2.79111f)) {
                *unknownBool1 = 1;
            }
        }
    }
}

extern "C"{int ddRasterBandStart(void(*)(void*,unsigned,unsigned),void*,unsigned,unsigned);void ddRasterBandWait(void);int ddWorkerRequestedCore(unsigned);int ddGndBandAdmission98(void);
void*ddGndStatic(void*,const void*,const void*,void*);extern unsigned qaGndMode;
unsigned ddGScheduled,ddGReady,ddGLate,ddGUsed,ddGUnequal,ddGWrong,ddGFpMismatch;}
namespace ddGndWork {
struct Corn {Vec now,prev;stPlaneParam plane;void*ground;unsigned flags,ready;};
struct Kart {KartBody*own;Mtx tr;float x[4],off[4],z[4],y[8];Corn c[8];};
struct Clear161 {unsigned yes,flags;};static Clear161 pre161[8][8];
static inline bool magnitude161(float f){unsigned x;__builtin_memcpy(&x,&f,sizeof x);x&=0x7fffffffu;return !x||(x>=0x32800000u&&x<=0x49000000u);}
static inline bool triple161(const Vec &p){return magnitude161(p.x)&&magnitude161(p.y)&&magnitude161(p.z);}
static Kart batch[8];static bool going,seeded;static int readSlot=-1;static unsigned ordinal;
static Course*course;static CrsData*data;static const void*gridTag;static u32 mode,thickness;
static inline u32 fp(){u32 q;__asm__ volatile("vmrs %0,fpscr":"=r"(q));return q;}
static inline void wr(u32 q){__asm__ volatile("vmsr fpscr,%0"::"r"(q):"memory");}
static u32 bits(float n){u32 q;__builtin_memcpy(&q,&n,4);return q;}
// Batch-local proofs, generated on the ground worker. Replaced every dispatch;
 // the final corner's existing ready release publishes its predecessors too.
 struct Group215 {unsigned all,flags;};
 static Group215 proofs215[8];
 static inline __attribute__((always_inline)) bool same215(const void *a,const Vec &b){
    unsigned v[3];__builtin_memcpy(v,a,12);
    return v[0]==bits(b.x)&&v[1]==bits(b.y)&&v[2]==bits(b.z);
 }
 static bool good(const Vec&v){return (bits(v.x)&0x7f800000u)!=0x7f800000u&&(bits(v.y)&0x7f800000u)!=0x7f800000u&&(bits(v.z)&0x7f800000u)!=0x7f800000u;}
static void calc(void*,unsigned first,unsigned last){
 const unsigned start=fp();ddscenecontact::CPU q={};
 for(unsigned i=first;i<last;i++){auto&r=batch[i];if(!r.own)continue;
  unsigned accepted215=0,flags215=0;
  auto canonical215=[](float v){unsigned a=bits(v);return (a<<1)?a:0u;};
  for(unsigned j=0;j<8;j++){auto&p=r.c[j];unsigned w=j&3;wr(start);Vec local={r.x[w]+r.off[w],r.y[j],r.z[w]};
   q.r[3]=ddscenecontact::p32(r.tr);q.r[4]=ddscenecontact::p32(&local);q.r[5]=ddscenecontact::p32(&p.now);ddscenecontact::fn_800AA04C(&q);
   if(!good(p.now)||!good(p.prev))continue;
   wr(start&~0x9fu);p.plane.x=0;p.plane.y=1;p.plane.z=0;p.plane.d=0;p.ground=ddGndStatic(course,&p.now,&p.prev,&p.plane);
   p.flags=fp()&0xf000009fu;
   auto&cc=pre161[i][j];cc.yes=0;
   // A worker only derives a certificate from its already calculated real ground face/plane.
   // Reuse is forbidden until the ordinary corner ready flag is acquired by the owner.
   auto*g=static_cast<CrsData::Ground*>(p.ground);
   if(g&&g->attribute==1&&triple161(p.now)&&triple161(p.prev)&&
      magnitude161(p.plane.x)&&magnitude161(p.plane.y)&&magnitude161(p.plane.z)&&magnitude161(p.plane.d)&&
      ((bits(p.plane.y)&0x7fffffffu)!=0)){
    wr(start&~0x9fu);
    const float zprod=p.plane.z*p.now.z;
    const float xz=(float)((double)p.plane.x*(double)p.now.x+(double)zprod);
    const float height=-(p.plane.d+xz)/p.plane.y;
    const float dist=height-p.now.y;
    cc.flags=fp()&0x9f;
    cc.yes=magnitude161(height)&&dist<-2.f&&dist>-500.f;
   }
   if(cc.yes && accepted215==j){
    const auto &a=r.c[j?j-1:0].now;
    if(!j||canonical215(a.x)!=canonical215(p.now.x)||canonical215(a.y)!=canonical215(p.now.y)||canonical215(a.z)!=canonical215(p.now.z)){
      ++accepted215;
      if(j<7)flags215|=(p.flags&0x9f)|cc.flags;
    }
   }
   if(j==7){
     auto &proof=proofs215[i];
     bool ok=accepted215==8;
     if(ok){
       for(unsigned u=0;u<3;u++)for(unsigned t=0;t<4;t++)ok&=magnitude161(r.tr[u][t]);
       for(unsigned u=0;u<4;u++)ok&=magnitude161(r.x[u])&&magnitude161(r.off[u])&&magnitude161(r.z[u]);
       for(unsigned u=0;u<8;u++)ok&=magnitude161(r.y[u]);
     }
     proof.all=ok;proof.flags=flags215;
   }
   __atomic_store_n(&p.ready,1u,__ATOMIC_RELEASE);
  }
 }
 // All speculative FP exceptions, including input transforms, are private.
 // The publisher merges only the flags of the exact consumed search.
 wr(start&~0x9fu);
}
}
extern "C" int ddGroundPrepareBegin(){
 using namespace ddGndWork;seeded=false;if(!qaGndMode||going||!ddGndBandAdmission98())return 0;
 auto r=RCMGetManager();if(!r||!r->mRaceInfo||r->getConsoleNumber()!=1||!r->isRaceModeGp()||r->isLANMode()||r->isMirror())return 0;
 course=r->getCourse();if(!course||!(data=course->getCrsData())||!data->isAvailableCol()||!data->isAvailableObj()||course->isShaking())return 0;gridTag=data->getGridTable();
 mode=fp()&0x07f79f00u;if(mode&0x00379f00u)return 0;thickness=bits(course->getGroundThickness());
 for(auto&k:batch){k.own=nullptr;for(auto&c:k.c)c.ready=0;}seeded=true;return 1;
}
extern "C" void ddGroundCopy(KartBody*k,unsigned idx){
 using namespace ddGndWork;if(!seeded||idx>7||!k||unsigned(k->mIdx)>=21||unsigned(k->mMynum)!=idx||!TireOpData[k->mIdx]||!CubeParamsData[k->mIdx])return;
 auto&r=batch[idx];r.own=k;__builtin_memcpy(r.tr,k->_1a0,sizeof r.tr);
 for(unsigned j=0;j<4;j++){auto&t=TireOpData[k->mIdx][j];r.x[j]=t._10;r.off[j]=t._c;r.z[j]=t._14;}
 for(unsigned j=0;j<8;j++){r.y[j]=CubeParamsData[k->mIdx]->_0[j].y;__builtin_memcpy(&r.c[j].prev,&k->_1d0[j],12);}
}
extern "C" void ddGroundStart(){using namespace ddGndWork;if(!seeded)return;going=ddRasterBandStart(calc,nullptr,0,8);seeded=false;if(going)++ddGScheduled;}
#include "Yamamoto/KartDamage.h"
#include "Yamamoto/kartThunder.h"
extern "C" int ddHarvest155(void(*)(void*,unsigned,unsigned));
extern "C" void ddNearFleet155(KartSus**);
extern "C" void ddFourTires156(KartSus**);
extern "C" int ddPlainWorld155(Course*);
extern "C" unsigned ddFP216[21];
extern "C" unsigned ddWheel212[4];
// Only FZ and DN may vary. IXC is a sticky result, not a control bit.
// Both wheel executors inherit it and OR accumulated flags at the join.
static inline bool wheel216(unsigned f){return (f&0x04f79f00u)==0;}
namespace ddOne155 {
static unsigned nextPoll;static bool active,harvested,phaseChecked,phaseSafe,plainChecked,plain,tires;static KartSus*w[4];static unsigned oldMap[40];static bool oldSafe;
static bool owned(){
 using namespace ddGndWork;
 if(phaseChecked)return phaseSafe;phaseChecked=true;unsigned current[40],nn=0;
 for(unsigned i=0;i<8;i++){auto*b=batch[i].own;if(!b||b->mMynum!=i)return phaseSafe=false;current[nn++]=(unsigned)b;
   for(unsigned j=0;j<4;j++){auto*z=b->getSus(j);if(!z||z->getKartBody()!=b)return phaseSafe=false;current[nn++]=(unsigned)z;}}
 if(!__builtin_memcmp(current,oldMap,sizeof current))return phaseSafe=oldSafe;
 __builtin_memcpy(oldMap,current,sizeof current);oldSafe=true;
 for(unsigned i=0;i<40;i++)for(unsigned j=i+1;j<40;j++){unsigned a=current[i],b=current[j],na=i%5?sizeof(KartSus):sizeof(KartBody),nb=j%5?sizeof(KartSus):sizeof(KartBody);
  if((a-b)<nb||(b-a)<na)oldSafe=false;}
 return phaseSafe=oldSafe;
}
extern "C" {unsigned ddWholeNearLaunched155,ddOnlyTires156,ddWholeSpectator157,ddWholeGuard157,ddWholeNearBusy155,ddWholeNearUnsafe155,ddWholeNearSeen155;}
static void run(void*,unsigned,unsigned){if(tires)ddFourTires156(w);else ddNearFleet155(w);}
}
extern "C" {
int ddDspWorkBegin(void(*)(unsigned,unsigned),unsigned,unsigned);
void ddDspWorkWait();
int ddWorkerReportedCore(unsigned);
unsigned ddCastStart212();
unsigned ddFleetStats213[9],ddNoFleet213;
}
namespace fleet213 {
struct alignas(32) Batch {
    KartSus *w[3][4];
    unsigned mode;
    unsigned raised,elapsed;
};
static Batch slots;
static void calculate(unsigned first,unsigned last){
    using namespace ddGndWork;
    unsigned restore=fp();
    wr((restore&~0x07f79f9fu)|(slots.mode&0x0300009fu));
    const unsigned start=ddCastStart212();
    for(unsigned n=first;n<last;++n)ddNearFleet155(slots.w[n]);
    slots.elapsed=ddCastStart212()-start;
    slots.raised=fp()&0x9fu;
    wr(restore);
}
}
// Decide on the owner thread. The game thread never queues audio from within
// the wheel loop. A prior audio job retains its lease and wins unconditionally.
extern "C" int ddPlanFleet213(){
    using namespace ddGndWork;
    if(ddNoFleet213||!going)return 0;
    ++ddFleetStats213[0];
#if defined(DEBUG) || !defined(VERSION_Release_eu)
    return 0;
#else
    const unsigned f=fp();ddFP216[0]=f;
    if(!(f&16u))++ddFP216[19];
    if(ddWorkerReportedCore(0)!=2||ddWorkerReportedCore(1)!=3){++ddFP216[3];return 0;}
    if(!batch[7].own||!(batch[7].own->mGameStatus&0x2000u)){++ddFP216[4];return 0;}
    if(!ddPlainWorld155(course)){++ddFP216[5];return 0;}
    if(!wheel216(f)){++ddFP216[6];return 0;}
    ++ddFleetStats213[1];return 1;
#endif
}
// Called after LOD selection, before the player wheels. No mutable scene or
// collision lists on the worker. Only full-rate static-ground opponents.
extern "C" unsigned ddStartFleet213(KartSus*(*w)[4],unsigned nearMask){
    using namespace ddGndWork;
    using namespace fleet213;
    if(!going||!nearMask){++ddFP216[7];return 0;}
    if(!wheel216(fp())){++ddFP216[8];return 0;}
    if(!ddOne155::owned()){++ddFP216[9];return 0;}
    unsigned n=0,mask=0;
    for(unsigned i=1;i<7&&n<3;i++){
        if(!(nearMask&(1u<<i)))continue;
        KartBody*b=batch[i].own;
        if(!b||b->mMynum!=i||unsigned(b->mIdx)>=21||!(b->mGameStatus&0x2000u)||
           b->_584||b->_588||(b->mCarStatus&0x301100702003ULL)||!b->getDamage()||!b->getThunder()||
           (b->getDamage()->mFlags&0x1ff)||(b->getThunder()->mFlags&1))continue;
        bool ok=true;
        for(unsigned j=0;j<4;j++){
            auto z=w[i][j];
            if(!z||z!=b->getSus(j)||z->getKartBody()!=b||z->mCrsGnd.isObject()){ok=false;break;}
            Course* bound;__builtin_memcpy(&bound,&z->mCrsGnd,sizeof bound);
            if(bound!=course){ok=false;break;}
            slots.w[n][j]=z;
        }
        if(ok){++n;mask|=1u<<i;}
    }
    if(n<2){++ddFP216[10];return 0;}
    ++ddFleetStats213[2];slots.mode=fp();
    if(!ddDspWorkBegin(calculate,0,n)){++ddFleetStats213[3];return 0;}
    ++ddFleetStats213[4];ddFleetStats213[5]+=n;
    return mask;
}
extern "C" void ddJoinFleet213(){
    using namespace ddGndWork;
    const unsigned t=ddCastStart212();
    ddDspWorkWait();
    const unsigned spent=ddCastStart212()-t;
    wr(fp()|fleet213::slots.raised);
    ddFleetStats213[6]+=fleet213::slots.elapsed;
    ddFleetStats213[7]+=spent;
    if(spent>fleet213::slots.elapsed)++ddFleetStats213[8];
}
extern "C" int ddTryNear155(KartBody*b,KartSus**w,unsigned i,unsigned tiresOnly){
 using namespace ddGndWork;using namespace ddOne155;
 // Last physical slot remains on main for its exact final CPSR/FPSCR ordering.
 if(!going||i==0||i>=7||!b||!w||b!=batch[i].own||b->mMynum!=i||unsigned(b->mIdx)>=21)return 0;
 #if defined(DEBUG) || !defined(VERSION_Release_eu)
 return 0;
 #endif
 // Never export an unverified last active operation's floating-point compare condition codes.
 // Last physical kart must remain active, first and last physical karts always run on main.
 if(!batch[7].own||!(batch[7].own->mGameStatus&0x2000u)){++ddWholeSpectator157;return 0;}
 if(!plainChecked){plain=ddPlainWorld155(course);plainChecked=true;}
 // The full-job and tires-only attempts are exclusive. On complex-object tracks
 // every suspension/collision callback runs at its original main-thread site.
 if(plain==bool(tiresOnly))return 0;
 // Ground bounds/pullers stay on main everywhere except proven static, empty-bound phases.
 // Damaged/thundered/rescued/burning/active collisions and exceptional forces stay on main.
 if(b->_584||b->_588||(b->mCarStatus&0x301100702003ULL)||!b->getDamage()||!b->getThunder()||
   (b->getDamage()->mFlags&0x1ff)||(b->getThunder()->mFlags&1)){++ddWholeGuard157;return 0;}
 ++ddWholeNearSeen155;const unsigned f216=fp();ddFP216[2]=f216;if(!wheel216(f216)){++ddFP216[16];++ddWheel212[0];++ddWholeNearUnsafe155;return 0;}
 if(active){if(!ddHarvest155(run)){++ddWheel212[3];++ddWholeNearBusy155;return 0;}active=false;}
 if(!harvested){
   // If the earlier 64-corner job is late, only retry after another kart's serial work.
   if(i<nextPoll||!ddHarvest155(calc)){++ddFP216[17];if(i>=nextPoll)++ddWheel212[1];nextPoll=i<nextPoll?nextPoll:i+2;++ddWholeNearBusy155;return 0;}++ddWheel212[2];harvested=true;
 }
 // The expensive eight-body alias audit is done only when the real worker is ready.
 if(!owned()){++ddFP216[18];++ddWholeNearUnsafe155;return 0;}
 // Actor/physical wheel identity guarded in the original order. Its curve store
 // is indexed by the unique (mMynum,j). No movable bounds/puller are admitted.
 for(unsigned j=0;j<4;j++){
  if(!w[j]||w[j]!=b->getSus(j)||w[j]->getKartBody()!=b)return 0;
  for(unsigned k=0;k<j;k++)if(w[k]==w[j])return 0;
  if(!tiresOnly){Course* bound;static_assert(sizeof(bound)==4);__builtin_memcpy(&bound,&w[j]->mCrsGnd,sizeof bound);
    if(bound!=course || w[j]->mCrsGnd.isObject())return 0;}

  ddOne155::w[j]=w[j];
 }
 tires=tiresOnly;active=ddRasterBandStart(run,nullptr,0,1);if(active){++ddWholeNearLaunched155;if(tiresOnly)++ddOnlyTires156;return 1;}return 0;
}
extern "C" void ddEndNear155(){if(ddOne155::active){ddRasterBandWait();ddOne155::active=false;}}

extern "C" void ddGroundDone(){using namespace ddGndWork;if(going){ddRasterBandWait();going=false;}ddOne155::harvested=false;ddOne155::phaseChecked=false;ddOne155::plainChecked=false;ddOne155::nextPoll=0;readSlot=-1;}
struct DdGndBodyUse{int old;unsigned ord;DdGndBodyUse(KartBody*k){using namespace ddGndWork;old=readSlot;ord=ordinal;
 readSlot=going&&unsigned(k->mMynum)<8&&batch[k->mMynum].own==k?k->mMynum:-1;ordinal=0;}
 ~DdGndBodyUse(){ddGndWork::readSlot=old;ddGndWork::ordinal=ord;}};
extern "C" int ddGndCorner(){using namespace ddGndWork;if(readSlot<0)return 0;++ordinal;return ordinal<=8;}
extern "C" int ddGndTake(void*cr,const void*n,const void*prev,int valley,unsigned attr,void**ground,void*plane,unsigned*flags){
 using namespace ddGndWork;if(!going||readSlot<0||!ordinal||ordinal>8||cr!=course||valley||attr!=3)return 0;
 auto&v=batch[readSlot].c[ordinal-1];
 if(!__atomic_load_n(&v.ready,__ATOMIC_ACQUIRE)){++ddGLate;return 0;}++ddGReady;
 if((fp()&0x07f79f00u)!=mode){++ddGFpMismatch;return 0;}
 if(course->getCrsData()!=data||!data->isAvailableCol()||!data->isAvailableObj()||data->getGridTable()!=gridTag||course->isShaking()||bits(course->getGroundThickness())!=thickness||!same215(n,v.now)||!same215(prev,v.prev)){++ddGUnequal;return 0;}
 *ground=v.ground;__builtin_memcpy(plane,&v.plane,sizeof v.plane);*flags=v.flags;++ddGUsed;return 1;
}
extern "C" {unsigned ddGroupChecked161,ddGroupAdopt161;}
extern "C" unsigned ddClearCorners161(KartBody*k,CrsGround*gr){
 using namespace ddGndWork;
 if(!going||!k||!gr||readSlot<0||readSlot>7||ordinal||qaGndMode!=2)return 0;
 auto&r=batch[readSlot];if(r.own!=k||k->mMynum!=readSlot||unsigned(k->mIdx)>=21||!course||!data)return 0;
 if(!__atomic_load_n(&r.c[7].ready,__ATOMIC_ACQUIRE)||!pre161[readSlot][7].yes)return 0;
 unsigned start=fp();if(!(start&16u)||(start&0x07f79f00u)!=mode||mode)return 0;
 Course*own;__builtin_memcpy(&own,gr,sizeof own);
 if(own!=course||course->getCrsData()!=data||data->getGridTable()!=gridTag||course->isShaking()||
    !data->isAvailableCol()||!data->isAvailableObj()||bits(course->getGroundThickness())!=thickness)return 0;
 auto*m=GetGeoObjMgr();if(!m||m->viewLists[2].getFirst()||m->viewLists[3].getFirst())return 0;
 ++ddGroupChecked161;
 const auto &proof=proofs215[readSlot];
 if(!proof.all||__builtin_memcmp(k->_1a0,r.tr,48))return 0;
 auto *tires=TireOpData[k->mIdx];auto *cube=CubeParamsData[k->mIdx];
 if(!tires||!cube)return 0;
 for(unsigned j=0;j<4;j++){const auto&t=tires[j];
   if(bits(t._10)!=bits(r.x[j])||bits(t._c)!=bits(r.off[j])||bits(t._14)!=bits(r.z[j]))return 0;}
 for(unsigned i=0;i<8;i++){
   auto&p=r.c[i];
   if(static_cast<const CrsData::Ground*>(p.ground)->attribute!=1||
      bits(cube->_0[i].y)!=bits(r.y[i])||!same215(&k->_1d0[i],p.prev))return 0;
 }
 const unsigned flags=start|proof.flags;
 // Real flat/sloped local road for each prior corner; no terminal forces or callbacks are
 // skipped: each confirmed h-y < -2. The 8th original fully rebuilds the local CrsGround,
 // including material, prior pos, scale and actual status flags. The center wall sphere,
 // any resulting sound/effects, and all non-proved contacts stay on the original path.
 for(unsigned i=0;i<7;i++)__builtin_memcpy(&k->_1d0[i],&r.c[i].now,12);
 ddGReady+=7;ddGUsed+=7;ordinal=7;++ddGroupAdopt161;wr(flags);return 7;
}

extern "C" void ddGndCheck(void*a,const void*p,void*b,const void*q){if(a!=b||__builtin_memcmp(p,q,sizeof(stPlaneParam)))++ddGWrong;}

void KartBody::CheckVertexReflection() {DdGndBodyUse qUse(this);
    auto dr=RCMGetManager();if(dr&&dr->mRaceInfo&&dr->getConsoleNumber()==1&&(dr->isRaceModeGp()||dr->isRaceModeTA())&&unsigned(mIdx)<21&&unsigned(mMynum)<8){ddscenecontact::run<ddscenecontact::fn_8029BE8C>(this);return;}
    TireOp *tireOpData;

    JGeometry::TVec3f vec1;
    JGeometry::TVec3f vec2;
    
    CrsGround crsGround(nullptr);
    
    u8 local_156 = 0;
    u8 local_157 = 0;
    u8 local_158 = 0;
    
#line 1946
    JUT_MINMAX_ASSERT(0, mIdx, 22);
    for (int i = 0; i < 8; i++) {
        if (i >= 4) {
            vec2.set(
                TireOpData[mIdx][i - 4]._10 + TireOpData[mIdx][i - 4]._c,
                CubeParamsData[mIdx]->_0[i].y,
                TireOpData[mIdx][i - 4]._14);
        } else {
            vec2.set(TireOpData[mIdx][i]._10 + TireOpData[mIdx][i]._c,
                    CubeParamsData[mIdx]->_0[i].y,
                    TireOpData[mIdx][i]._14);
        }
        PSMTXMultVec(_1a0, &vec2, &vec1);
        crsGround.search(vec1, _1d0[i]);

        switch (crsGround.getAttribute()) {
            case CrsGround::Attr_2:
            case CrsGround::Attr_18:
                break;
            default:
                if (crsGround.getAttribute() != CrsGround::Attr_10) {
                    GroundVertexReflection(i, crsGround, &vec1, &local_158);
                }
                break;
        }
    }
    vec1.set(_1a0[0][3], _1a0[1][3], _1a0[2][3]);
    crsGround.search(vec1, _254, BodyOpData[mIdx]->_4, true);
    if (!getChecker()->CheckSpecialDyn2()) {
        WallVertexReflection(crsGround, &vec1, &local_156, &local_157);
    }

    if (local_157 == 1) {
        mCarStatus |= 0x400;
    } else {
        mCarStatus &= ~0x400;
    }

    if (local_156 == 1) {
        mCarStatus |= 0x20;
    } else {
        mCarStatus &= ~0x20;
    }

    if (local_158 == 1) {
        mCarStatus |= 0x10000000;
    } else {
        mCarStatus &= ~0x10000000;
    }

    if (getChecker()->CheckSpecialDyn() != 0) {
        mCarStatus &= ~0x400;
        mCarStatus &= ~0x20;
        mCarStatus &= ~0x10000000;
    }
    return;
}

bool ddRigid163(KartBody *self,KartBody *one,KartBody *enemy){
    return ddrigidpair::apply(self,one,enemy);
}
bool KartBody::CheckBodyHit(KartBody *kartOne, KartBody *enemy) {
    auto dr=RCMGetManager();
    if(kartOne&&enemy&&dr&&dr->mRaceInfo&&dr->getConsoleNumber()==1&&(dr->isRaceModeGp()||dr->isRaceModeTA())&&unsigned(kartOne->mMynum)<8&&unsigned(enemy->mMynum)<8){
        if(ddrigidpair::separated123(kartOne,enemy))return false;
        return ddrigidpair::apply(this,kartOne,enemy);
    }
    JGeometry::TVec3f collisionVec;     // 0x44
    JGeometry::TVec3f tvec5;            // 0x38
    JGeometry::TVec3f kartOnePrevPos;   // 0x2c
    JGeometry::TVec3f kartTwoPrevPos;   // 0x20
    JGeometry::TVec3f kartOnePos;       // 0x14
    JGeometry::TVec3f kartTwoPos;       // 0x08
    
    kartOnePrevPos.set(kartOne->mPrevPos);
    kartTwoPrevPos.set(enemy->mPrevPos);

    f32 unknownSum = kartOne->_3a8 + enemy->_3a8;  // MJB - is this the width of both karts?
    f32 kartOverlapPrevPosX = (kartOnePrevPos.x - kartTwoPrevPos.x);

    bool bodyWasHit;
    if (!getChecker()->CheckBodyHit(kartOne->mMynum, enemy->mMynum) == 0) {
        bodyWasHit = false;
    } else {
        if ((kartOverlapPrevPosX > unknownSum) || (kartOverlapPrevPosX < -unknownSum)) {
            bodyWasHit = false;
        } else if ((kartOnePrevPos.y - kartTwoPrevPos.y) > unknownSum || (kartOnePrevPos.y - kartTwoPrevPos.y) < -unknownSum) {
            bodyWasHit = false;
        } else if ((kartOnePrevPos.z - kartTwoPrevPos.z) > unknownSum || (kartOnePrevPos.z - kartTwoPrevPos.z) < -unknownSum) {
            bodyWasHit = false;
        } else {
            collisionVec.sub(kartTwoPrevPos, kartOnePrevPos);
            kartOverlapPrevPosX = GetKartCtrl()->VectorLength(&collisionVec);

            if (kartOverlapPrevPosX <= (unknownSum * unknownSum)) {
                kartOnePos.set(kartOne->mPos);
                kartTwoPos.set(enemy->mPos);

                collisionVec.sub(kartTwoPos, kartOnePos);
                unknownSum -= collisionVec.length();
                collisionVec.normalize();

                tvec5.set(collisionVec.x * kartOne->_3a8 + kartOnePrevPos.x,
                          collisionVec.y * kartOne->_3a8 + kartOnePrevPos.y,
                          collisionVec.z * kartOne->_3a8 + kartOnePrevPos.z);
                
                if (unknownSum > 15.0f) {
                    kartOnePos.set(tvec5);
                    kartTwoPos.set(kartOne->mVel.x, kartOne->mVel.y, kartOne->mVel.z);
                    kartOnePos.add(kartTwoPos);
                    kartOverlapPrevPosX = (unknownSum / 25.0f);
                    if (kartOverlapPrevPosX > 1.0f) {
                        kartOverlapPrevPosX = 1.0f;
                    }
                    
                    if ((kartOne->mGameStatus & 2) != 0 || (enemy->mGameStatus & 2) != 0) {
                        if ((kartOne->mCarStatus & 0x1000000000) == 0) {
                            if ((enemy->mCarStatus & 0x1000000000) == 0) {
                                enemy->mCarStatus |= 0x1000000000;
                                JPEffectPerformer::setEffect(JPEffectPerformer::Effect_Unknown4, enemy->mMynum, kartOnePos, 2);
                            }
                        }
                    } else {
                        if ((kartOne->mCarStatus & 0x1000000000) == 0) {
                            if ((enemy->mCarStatus & 0x1000000000) == 0) {
                                enemy->mCarStatus |= 0x1000000000;
                                JPEffectPerformer::setEffect(JPEffectPerformer::Effect_Unknown4, enemy->mMynum, kartOnePos, 2);
                            }
                        }
                    }
                    GetKartCtrl()->getKartSound(enemy->mMynum)->DoKartHitSound(kartOverlapPrevPosX);
                } else {
                    GetKartCtrl()->getKartSound(enemy->mMynum)->DoKartHitSound(0.3f);
                }

                RigidReflection(kartOne, enemy, &tvec5, &collisionVec, kartOne->_41c, kartOne->_418, unknownSum);
                enemy->mCarStatus |= 0x10;
#line 2105
                JUT_MINMAX_ASSERT(0, enemy->mMynum, 8);

                if ((kartOne->mCarStatus & 0x4004) != 0 && (enemy->mCarStatus & 0x65000) == 0) {
                    kartOne->_5b8[enemy->mMynum] = 1;
                } else if ((kartOne->mCarStatus & 0x40000) != 0 && (enemy->mCarStatus & 0x65000) == 0) {
                    kartOne->_5b8[enemy->mMynum] = 1;
                }
                bodyWasHit = true;
            } else {
                bodyWasHit = false;
            }
        }
    }
    return bodyWasHit;
}


void KartBody::InitBodySetting() {
    u8 kartDriver = mDriver;
#line 2137
    JUT_MINMAX_ASSERT(0, mDriver, 2);

    u8 kartClass = mClass;
    // TODO: Verify what gets stored in mSettingPtrs.
    struct Settings {
                const u8 *data;
                float operator[](unsigned i) const {
                    unsigned bits; float value;
                    __builtin_memcpy(&bits,data+4*i,4);
                    bits=__builtin_bswap32(bits);
                    __builtin_memcpy(&value,&bits,4);
                    return value;
                }
            } unknownSettings={mSettingPtrs[mDriver]};
#line 2143
    JUT_MINMAX_ASSERT(0, mClass, 3);
    
    _3d0 = unknownSettings[0x18];
    _3d8 = unknownSettings[0x1b];
    _3d4 = unknownSettings[0x19];
    _3dc = unknownSettings[0x1c];
    _3b0 = unknownSettings[0x29];
    _420 = unknownSettings[0x21];
    _47c = unknownSettings[0x2e];
    _480 = unknownSettings[0x2f];
    _484 = unknownSettings[0x2d];
    _3f0 = unknownSettings[0x14] * SetEngineClassData[kartClass];
    _3f4 = unknownSettings[0x15] * SetEngineClassData[kartClass];
    _3f8 = unknownSettings[0x16] * SetEngineClassData[kartClass];
    _3fc = unknownSettings[0x17] * SetEngineClassData[kartClass];
    _4f4 = unknownSettings[0x26];
    _4f8 = unknownSettings[0x28];
    _50c = unknownSettings[0x1a];
    _514 = unknownSettings[0x2b];
    _51c = unknownSettings[0x1d];
    _520 = unknownSettings[0x1e];
    _524 = unknownSettings[0x1f];
    _530 = unknownSettings[0x0c];
    _534 = unknownSettings[0x0d];
    _538 = unknownSettings[0x0e];
    _48c = unknownSettings[0x39];
    mMTBoostMax = 1.0f + unknownSettings[0x20];
    return;
}

void KartBody::GetMiniGameCamData(int index) {
    RaceMgr *raceMgr = RaceMgr::getCurrentManager();

    int driverId = raceMgr->getKartInfo(mMynum)->getDriverCharID(0);
    int passengerId = raceMgr->getKartInfo(mMynum)->getDriverCharID(1);

    if ((driverId == 0x14) || (passengerId == 0x14)) {
        GetPakkunMiniGameCamData(index);
        return;
    }

    if (index == 1) {
        index = 0;
    }
    if (index == 2) {
        index = 1;
    }
    if ((index == 3) || (index == 4)) {
        index = 2;
    }

    switch (raceMgr->getRaceMode()) {
        case 4:
            _4e4 = balloonMinidata[index]._0;
            _4e8 = balloonMinidata[index]._4;
            _350.y = balloonMinidata[index]._8;
            break;
        case 5:
            _4e4 = turtleMinidata[index]._0;
            _4e8 = turtleMinidata[index]._4;
            _350.y = turtleMinidata[index]._8;
            break;
        case 6:
            _4e4 = bombMinidata[index]._0;
            _4e8 = bombMinidata[index]._4;
            _350.y = bombMinidata[index]._8;
            break;
        case 7:
            _4e4 = devilMinidata[index]._0;
            _4e8 = devilMinidata[index]._4;
            _350.y = devilMinidata[index]._8;
            break;
        default:
            _4e4 = balloonMinidata[index]._0;
            _4e8 = balloonMinidata[index]._4;
            _350.y = balloonMinidata[index]._8;
            break;
    }

    return;
}

void KartBody::GetPakkunMiniGameCamData(int index) {
    RaceMgr *raceMgr = RaceMgr::getCurrentManager();

    if (index == 1) {
        index = 0;
    }
    if (index == 2) {
        index = 1;
    }
    if ((index == 3) || (index == 4)) {
        index = 2;
    }

    switch (raceMgr->getRaceMode()) {
        case 4:
            _4e4 = balloonPakkunMinidata[index]._0;
            _4e8 = balloonPakkunMinidata[index]._4;
            _350.y = balloonPakkunMinidata[index]._8;
            break;
        case 6:
            _4e4 = bombPakkunMinidata[index]._0;
            _4e8 = bombPakkunMinidata[index]._4;
            _350.y = bombPakkunMinidata[index]._8;
            break;
        case 7:
            _4e4 = devilPakkunMinidata[index]._0;
            _4e8 = devilPakkunMinidata[index]._4;
            _350.y = devilPakkunMinidata[index]._8;
            break;
        default:
            _4e4 = balloonPakkunMinidata[index]._0;
            _4e8 = balloonPakkunMinidata[index]._4;
            _350.y = balloonPakkunMinidata[index]._8;
            break;
    }
    return;
}

void KartBody::GetPakkunGameCamData(int index) {
    RaceMgr *raceMgr = RaceMgr::getCurrentManager();

    int driverCharId = raceMgr->getKartInfo(mMynum)->getDriverCharID(0);
    int passengerCharId = raceMgr->getKartInfo(mMynum)->getDriverCharID(1);

    f32 unknownFloat1 = 18.0f;
    f32 unknownFloat2 = 22.0f;

    if ((driverCharId == 0x14) || (passengerCharId == 0x14)) {
        if ((index == 1) || (index == 4)) {
            _4e4 = 500.0f;
            unknownFloat1 = -200.0f;
            _4e8 = unknownFloat2;
            _350.y = unknownFloat1;
        } else if (index == 2) {
            _4e4 = 580.0f;
            unknownFloat2 = -200.0f;
            _4e8 = unknownFloat1;
            _350.y = unknownFloat2;
        }
    }
}


void KartBody::InitCamSetting() {
    KartCtrl *kartCtrl = GetKartCtrl();

    // MJB - Not sure why the cast to `f32 *` is happening...
    //       more info around mSettingPtrs needed.
    // TODO: Verify what gets stored in mSettingPtrs.
    struct Settings {
                const u8 *data;
                float operator[](unsigned i) const {
                    unsigned bits; float value;
                    __builtin_memcpy(&bits,data+4*i,4);
                    bits=__builtin_bswap32(bits);
                    __builtin_memcpy(&value,&bits,4);
                    return value;
                }
            } unknownSettings={mSettingPtrs[mDriver]};
    
    bool isMiniGame = false;
    int cameraNumber = RaceMgr::getCurrentManager()->getCameraNumber();

    if (kartCtrl->IsMiniGame()) {
        isMiniGame = true;
    }

    if (RaceMgr::getCurrentManager()->isSubScrExist() != false) {
        _4e4 = unknownSettings[0];
        _4e8 = unknownSettings[1];
        _350.y = unknownSettings[2];
    } else {
        if (cameraNumber == 1) {
            _4e4 = unknownSettings[0];
            _4e8 = unknownSettings[1];
            _350.y = unknownSettings[2];
            if (isMiniGame) {
                GetMiniGameCamData(1);
            } else {
                GetPakkunGameCamData(1);
            }
        } else if (cameraNumber == 2) {
            _4e4 = unknownSettings[3];
            _4e8 = unknownSettings[4];
            _350.y = unknownSettings[5];
            if (isMiniGame) {
                GetMiniGameCamData(2);
            } else {
                GetPakkunGameCamData(2);
            }
        } else if ((cameraNumber == 3) || (cameraNumber == 4)) {
            _4e4 = unknownSettings[6];
            _4e8 = unknownSettings[7];
            _350.y = unknownSettings[8];
            if (isMiniGame) {
                GetMiniGameCamData(4);
            } else {
                GetPakkunGameCamData(4);
            }
        } else {
            _4e4 = unknownSettings[0];
            _4e8 = unknownSettings[1];
            _350.y = unknownSettings[2];
            if (isMiniGame) {
                GetMiniGameCamData(1);
            }
        }
    }
    _4ec = unknownSettings[9];
    _4f0 = unknownSettings[10];
}

void KartBody::InitBodyCamParam() {
    InitCamSetting();
}

void KartBody::InitBodyParam() {
    KartCtrl *kartCtrl = GetKartCtrl();
    RaceMgr *raceMgr = RaceMgr::getCurrentManager();
    mClass = 1;
    switch (raceMgr->getRaceLevel()) {
        case LVL_50CC:
            mClass = 0;
            break;
        case LVL_100CC:
            mClass = 1;
            break;
        case LVL_150CC:
            mClass = 2;
            break;
        case LVL_MIRROR:
            mClass = 2;
            break;
        default:
            break;
    }

    if (raceMgr->isAwardDemoMode() != 0) {
        mClass = 1;
    }

    CharIDs[0] = raceMgr->getKartInfo(mMynum)->getDriverCharID(0);
    CharIDs[1] = raceMgr->getKartInfo(mMynum)->getDriverCharID(1);

    raceMgr->getKartInfo(mMynum)->getDriverWeight(0);   // Driver.
    raceMgr->getKartInfo(mMynum)->getDriverWeight(1);   // Passenger.
    raceMgr->getKartInfo(mMynum)->getWeight();

    u8 index = mIdx;
    if (kartCtrl->IsMiniGame() != false) {
        index &= 0xff;
        mSettingPtrs[0] = (u8 *)ResMgr::getPtr(ResMgr::mcArcMRAM, settingMiniPtr2[index][0]);
        mSettingPtrs[1] = (u8 *)ResMgr::getPtr(ResMgr::mcArcMRAM, settingMiniPtr2[index][1]);
    } else {
        index &= 0xff;
        mSettingPtrs[0] = (u8 *)ResMgr::getPtr(ResMgr::mcArcMRAM, settingPtr2[index][0]);
        mSettingPtrs[1] = (u8 *)ResMgr::getPtr(ResMgr::mcArcMRAM, settingPtr2[index][1]);
    }

    _32c.set(0.0f, 1.0f, 0.0f);
    _368.set(0.0f, 1.0f, 0.0f);
    _54c = 0.02f * mMynum;
    _550 = 0.0174444f * mMynum;
    _384 = 10.0f;
    _38c = 10.0f;
    _5b0 = 0;
    _5b1 = 0;
    InitBodySetting();
    _3e0 = TireParamsData[mIdx]->_0;
    _3e4 = TireParamsData[mIdx]->_4;
    mSpeedScale = 0.313f;
    _474 = 0.313f;
    _320.set(BodyParamsData[mIdx]->_1c, BodyParamsData[mIdx]->_20, BodyParamsData[mIdx]->_24);
    MakeRigidVertexBody(BodyParamsData[mIdx]->_10, _320.x, _320.y, _320.z);
    _3a0 = -BodyParamsData[mIdx]->_18;
    _3b4 = BodyParamsData[mIdx]->_6c;
    _3b8 = BodyParamsData[mIdx]->_70;
    _3bc = BodyParamsData[mIdx]->_74;
    _3c0 = BodyParamsData[mIdx]->_78;
    _3c4 = BodyParamsData[mIdx]->_7c;
    _3ac = BodyParamsData[mIdx]->_10;
    _3a8 = BodyOpData[mIdx]->_0;
    _400 = BodyParamsData[mIdx]->_0;
    _404 = BodyParamsData[mIdx]->_4;
    _408 = BodyParamsData[mIdx]->_8;
    _40c = BodyParamsData[mIdx]->_c;
    _410 = BodyParamsData[mIdx]->_28;
    _414 = BodyParamsData[mIdx]->_2c;
    _418 = BodyParamsData[mIdx]->_30;
    _41c = BodyParamsData[mIdx]->_34;
    _424 = BodyParamsData[mIdx]->_38;
    _428 = BodyParamsData[mIdx]->_3c;
    _42c = BodyParamsData[mIdx]->_40;
    _430 = BodyParamsData[mIdx]->_44;
    _434 = BodyParamsData[mIdx]->_48;
    _438 = BodyParamsData[mIdx]->_4c;
    _43c = BodyParamsData[mIdx]->_50;
    _440 = BodyParamsData[mIdx]->_54;
    _498 = TireParamsData[mIdx]->_c;
    _49c = TireParamsData[mIdx]->_10;
    _4a0 = TireParamsData[mIdx]->_14; 
    _4dc = BodyParamsData[mIdx]->_58;
    _344.x = BodyParamsData[mIdx]->_5c;
    _344.y = BodyParamsData[mIdx]->_60;
    _344.z = BodyParamsData[mIdx]->_64;
    mYawSterr = BodyParamsData[mIdx]->_88;
    mBtnMinusLiftSterr = BodyParamsData[mIdx]->_8c;
    _508 = BodyParamsData[mIdx]->_98;
    _540 = BodyParamsData[mIdx]->_9c;

    for (int i = 0; i < 8; i++) {
        PSMTXMultVec(_110, &CubeParamsData[mIdx][0]._0[i], &_1d0[i]);
    }
}

void KartBody::Init(int index) {
    Mtx mtxPose = {
        { 1.0f, 0.0f, 0.0f, 0.0f },
        { 0.0f, 1.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 1.0f, 0.0f }
    };
    
    mFrame = 0.0f;
    _384 = 0.0f;
    _388 = 0.0f;
    _38c = 0.0f;
    mLiftframe = 0.0f;
    _394 = 0.0f;
    _398 = 0.0f;
    _39c = 0.0f;
    _3a0 = 0.0f;
    _3a4 = 0.0f;
    _3a8 = 0.0f;
    _3ac = 0.0f;
    _3b0 = 0.0f;
    _3b4 = 0.0f;
    _3b8 = 0.0f;
    _3bc = 0.0f;
    _3c0 = 0.0f;
    _3c4 = 0.0f;
    _3c8 = 0.0f;
    _3cc = 0.0f;
    _3d0 = 0.0f;
    _3d4 = 0.0f;
    _3d8 = 0.0f;
    _3dc = 0.0f;
    _3e0 = 0.0f;
    _3e4 = 0.0f;
    _3e8 = 0.0f;
    _3ec = 0.0f;
    _3f0 = 0.0f;
    _3f4 = 0.0f;
    _3f8 = 0.0f;
    _3fc = 0.0f;
    _400 = 0.0f;
    _404 = 0.0f;
    _408 = 0.0f;
    _40c = 0.0f;
    _410 = 0.0f;
    _414 = 0.0f;
    _418 = 0.0f;
    _41c = 0.0f;
    _420 = 0.0f;
    _424 = 0.0f;
    _428 = 0.0f;
    _42c = 0.0f;
    _430 = 0.0f;
    _434 = 0.0f;
    _438 = 0.0f;
    _43c = 0.0f;
    _440 = 0.0f;
    mSpeed = 0.0f;
    _448 = 0.0f;
    mCarRPM = 0.0f;
    mKartRPM = 0.0f;
    _454 = 0.0f;
    _458 = 0.0f;
    _45c = 0.0f;
    _460 = 0.0f;
    _464 = 0.0f;
    _468 = 0.0f;
    _46c = 0.0f;
    mSpeedScale = 0.0f;
    _474 = 0.0f;
    mTireAngle = 0.0f;
    _47c = 0.0f;
    _484 = 0.0f;
    _498 = 0.0f;
    _49c = 0.0f;
    _4a0 = 0.0f;
    _4a8 = 0.0f;
    _4ac = 0.0f;
    _4b0 = 0.0f;
    _4b4 = 0.0f;
    _4b8 = 0.0f;
    _4bc = 0.0f;
    _4c0 = 0.0f;
    _4c4 = 0.0f;
    _4c8 = 0.0f;
    _4cc = 0.0f;
    _4d4 = 0.0f;
    _4d8 = 0.0f;
    _4dc = 0.0f;
    _4e0 = 0.0f;
    _4e4 = 0.0f;
    _4e8 = 0.0f;
    _4ec = 0.0f;
    _4f0 = 0.0f;
    _52c = 0.0f;
    _4f4 = 0.0f;
    _4f8 = 0.0f;
    mBtnMinusLiftSterr = 0.0f;
    _504 = 0.0f;
    mYawSterr = 0.0f;
    _50c = 0.0f;
    _508 = 0.0f;
    _540 = 0.0f;
    _514 = 0.0f;
    _518 = 0.0f;
    _51c = 0.0f;
    _520 = 0.0f;
    _524 = 0.0f;
    _528 = 0.0f;
    _530 = 0.0f;
    _534 = 0.0f;
    _538 = 0.0f;
    _53c = 0.0f;
    _4a4 = 0.0f;
    _4d0 = 0.0f;
    _544 = 0.0f;
    _548 = 0.0f;
    _554 = 0.0f;
    _558 = 0.0f;
    _54c = 0.0f;
    _550 = 0.0f;
    mSterrNorm = 0.0f;
    _55c = 0.0f;
    _48c = 0.0f;
    _560 = 0.0f;
    _564 = 0.0f;
    _568 = 1.0f;
    mSterrFrame = 0.0f;
    mSterrFrameChase = 0.0f;
    _510 = 0.0f;
    _230.zero();
    for (int i = 0; i < 8; i++) {
        _1d0[i].zero();
    }
    mPos.zero();
    mPrevPos.zero();
    _254.zero();
    mVel.zero();
    _284.zero();
    _290.zero();
    _2b4.zero();
    _2c0.zero();
    _2cc.zero();
    _2d8.zero();
    mWg.zero();
    _2f0.zero();
    _2fc.zero();
    _308.zero();
    _320.zero();
    _32c.zero();
    _338.zero();
    _344.zero();
    _350.zero();
    _368.zero();
    mTireG.zero();
    _314.zero();
    _29c.zero();
    _2a8.zero();
    _35c.zero();
    _374.zero();
    mEffctVel.zero();
    mCarStatus = 0;
    _57c = 0;
    _580 = 0;
    mGameStatus = 0;
    _584 = 0;
    _588 = 0;
    _594 = 0;
    mBoostTimer = 0;
    mTouchNum = 0;
    mIdx = 0;
    _5b0 = 0;
    _5b1 = 0;
    mDriver = 0;
    _5b6 = 0;
    mMynum = 0;
    _5c5 = 0;
    _592 = 0;
    _59a = 0;
    _5b4 = 0;
    _5c2 = 0;
    mClass = 0;
    _5b5 = 0;
    _590 = 0;
    _5c3 = 0;
    _59c = 0;
    mMyRank = 0;
    mMTBoost = 0;
    mDriftSterr = 0;
    mMTState = 0;
    _598 = 0;
    mCameraNum = 100;
    for (int i = 0; i < 8; i++) {
        _5b8[i] = 0;
    }
    _5c1 = 0;
    GetKartCtrl()->SetPosePosMatrix(_110, mtxPose, &mPos);
    GetKartCtrl()->SetPosePosMatrix(mPlayerPosMtx, mtxPose, &mPos);
    GetKartCtrl()->SetPosePosMatrix(_170, mtxPose, &mPos);
    GetKartCtrl()->SetPosePosMatrix(_1a0, mtxPose, &mPos);

    JGeometry::TVec3f unknownVec001;
    JGeometry::TVec3f unknownVec002;
    RaceMgr *raceMgr = RaceMgr::getCurrentManager();
    raceMgr->getStartPoint(&unknownVec001, &unknownVec002, index);
    KartDrawer *kartDrawer = raceMgr->getKartDrawer(index);
    mBodyGround.reset();
    mBodyGround.search(unknownVec001, mPos);
    unknownVec001.y = 300.0f + mBodyGround.getHeight();
    if (mBodyGround.isObject() != 0) {
        _58c = mBodyGround.getObject()->getKind();
    } else {
        _58c = 0;
    }
    mIdx = raceMgr->getKartInfo(index)->getKartID();
    mBodyModel = mKartLoader->getExModelBody();
    mExModels[0] = mKartLoader->getExModelDriver(0);
    mExModels[1] = mKartLoader->getExModelDriver(1);
    mDriverModels[0] = (DriverModel *)mExModels[1];
    mDriverModels[1] = (DriverModel *)mExModels[0];
    mShadowModel = mKartLoader->getShadowModel();
    mShadowModel->setDetailFlg();
    mShadowModel->setScale(1.0f, 1.0f);
    mShadowModel->setVisibleAll();
    mCarStatus = 0;
    mMynum = index;
    _584 = 0;
    _588 = 0;

    int playerKind = RaceMgr::getManager()->getKartInfo(index)->getPlayerKind(0);
    mGameStatus |= 0x2000;

    if(ddPilot&&!ddBattle&&!index&&!raceMgr->isReplayMode())playerKind=2;
    switch (playerKind) {
        case 1:
            mGameStatus |= 0x102;
            if (RaceMgr::getCurrentManager()->isReplayMode() != false) {
                mGameStatus |= 0x80;
            }
            break;

        case 2:
            mGameStatus |= 8;
            break;

        case 4:
            if (RaceMgr::getCurrentManager()->getKartInfo(mMynum)->isAvailableKart() == false) {
                mGameStatus |= 0x112;
                mGameStatus &= 0xFFFFDFFF;
                mShadowModel->clrVisibleAll();
                kartDrawer->hide();
            } else {
                mGameStatus |= 0x2112;
                mShadowModel->setVisibleAll();
            }
            mShadowModel->clrVisibleAll();
            break;

        case 3:
            mGameStatus |= 0x802;
            break;
    }
        
    mGameStatus |= 0x200;
    if ((raceMgr->getKartInfo(index)->isTagMode() != 0) && ((mGameStatus & 8) == 0)) {
        mGameStatus |= 1;
    }

    InitBodyParam();
    SetUpRigidBodyPose(&unknownVec001, &unknownVec002);
    InitBodyCamParam();

    mExModels[0]->setBaseTRMtx(mPlayerPosMtx);
    mExModels[1]->setBaseTRMtx(mPlayerPosMtx);
    
    mKartStrat->Init(index);
    mKartGame->Init(index);
    mKartItem->Init(index);
    mKartRescue->Init(index);
    mKartCannon->Init(index);
    mKartDossin->Init(index);
    mKartTumble->Init(index);
    mKartCheck->Init(index);
    mKartDamage->Init(index);
    mKartStar->Init(index);
    mKartTire->Init(index);
    mKartThunder->Init(index);
    mKartCrash->Init(index);
    mKartHandle->Init(index);
    mKartPipe->Init(index);
    mKartAnt->Init(index);
    mKartPerCam->Init(index);
    mKartScene->mChapter = 1;
    return;
}

// Keep the title's notification boundary; the 3DS has no physical rumble motor.
extern "C" __attribute__((noinline)) void ddAirMotor(KartStrat*s,unsigned t){s->DoMotor(MotorManager::MotorType(t));}
extern "C" __attribute__((noinline)) void ddAirPower(KartStrat*s,float scale,u8 power,u8 time){s->DoPowerMotor(scale,power,time);}

#if defined(__arm__) && defined(__VFP_FP__)
__asm__(".set memset,ddLocalSpanFill");
#endif
