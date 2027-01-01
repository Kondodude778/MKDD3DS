extern "C" void ddPhysicalSpeedCache(class KartStrat*);
extern "C" void ddPhysicalDisplacement(class KartStrat*);
#include "Kaneshige/RaceMgr.h"
extern "C" void ddPhysicalSpeedTick(class KartStrat*);
extern "C" void ddPhysicalAirCrl(class KartStrat*);
extern "C" int ddKartStateCrl(class KartStrat*);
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
#include "Sato/RivalKart.h"
#include "Sato/J3DEffectMgr.h"
#include "Kaneshige/RaceMgr.h"
#include "Sato/GeographyObj.h"
#include "Osako/shadowModel.h"
namespace ddroadframe {
extern "C" double ddCameraGekkoSeedForView(double);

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

static int32_t FCTIWZ(double d){if(d!=d||d<=-2147483648.)return INT32_MIN;if(d>=2147483647.)return INT32_MAX;return(int32_t)d;}
#define R(i) c->r[i]
#define SELF(T) p<T>(R(3))
static void fn_80026AE0(CPU*c){c->f[1].d=JMAAtan2Radian(c->f[1].d,c->f[2].d);}
static void fn_8017EB5C(CPU*c){SELF(CrsGround)->search(*p<JGeometry::TVec3f>(R(4)),*p<JGeometry::TVec3f>(R(5)));}
static void fn_80180378(CPU*c){SELF(CrsGround)->getNormal(p<JGeometry::TVec3f>(R(4)));}
static void fn_802A3368(CPU*);
static void fn_802A3538(CPU*);
static void fn_802A38EC(CPU*);
static void fn_8010B668(CPU*);
static void fn_802A2270(CPU*);
static void fn_800AA4A0(CPU*);
static void fn_800AA504(CPU*);
static const uint32_t atanCoeffs[38]={0x3fddac67u,0x561bb4fu,0x3fe921fbu,0x54442d18u,0x3fef730bu,0xd281f69bu,0x3ff921fbu,0x54442d18u,0x3c7a2b7fu,0x222f65e2u,0x3c81a626u,0x33145c07u,0x3c700788u,0x7af0cbbdu,0x3c91a626u,0x33145c07u,0x3fd55555u,0x5555550du,0xbfc99999u,0x9998ebc4u,0x3fc24924u,0x920083ffu,0xbfbc71c6u,0xfe231671u,0x3fb745cdu,0xc54c206eu,0xbfb3b0f2u,0xaf749a6du,0x3fb10d66u,0xa0d03d51u,0xbfadde2du,0x52defd9au,0x3fa97b4bu,0x24760debu,0xbfa2b444u,0x2c6a6c2fu,0x3f90ad3au,0xe322da11u};
static void fn_802A3368(CPU* c) {
// B181: top-level only, scratch r1 already points at the live locals.
c->r[31] = LD32(c->r[3]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[31] + (uint32_t)752); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)760); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A33A0u; fn_802A2270(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802A33B4; }
{ uint32_t ea = (c->r[31] + (uint32_t)1120); STF32(ea, c->f[0].d); } 
goto L_802A33C8;
L_802A33B4:
{ uint32_t ea = (c->r[31] + (uint32_t)756); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A33C0u; fn_8010B668(c);
{ double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1120); STF32(ea, c->f[0].d); } 
L_802A33C8:
{ uint32_t ea = (c->r[31] + (uint32_t)776); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)784); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A33E4u; fn_802A2270(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802A33F8; }
{ uint32_t ea = (c->r[31] + (uint32_t)1124); STF32(ea, c->f[0].d); } 
goto L_802A340C;
L_802A33F8:
{ uint32_t ea = (c->r[31] + (uint32_t)780); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A3404u; fn_8010B668(c);
{ double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1124); STF32(ea, c->f[0].d); } 
L_802A340C:
{ uint32_t ea = (c->r[31] + (uint32_t)1120); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
c->r[4] = LD32((c->r[31] + (uint32_t)40));
c->f[3].d = c->ps1[3] = 0x0.0p+0;
if(auto shadow=p<KartBody>(c->r[31])->mShadowModel)shadow->setRoll(c->f[0].d);
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)676); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)672); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)668); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)652); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)648); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)644); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)664); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)660); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)656); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)608); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)616); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ double v0 = (double)(float)(ddRaceMAdd(c->f[1].d, c->f[1].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[1], c->ps1[1], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A34D4; }
c->cr[0] = FCMP(c->f[4].d, c->f[3].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A3498; }
c->f[31].u = c->f[4].u;
goto L_802A34BC;
L_802A3498:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802A34BC:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802A34D4:
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = c->r[31] + (uint32_t)776;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x802A34E4u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x802A34ECu; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)780); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)776); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x802A3514u; fn_80026AE0(c);
c->f[0].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
{ uint32_t ea = (c->r[31] + (uint32_t)1296); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802A3538(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 26, 0, 0); } 
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[31] = LD32(c->r[3]);
c->r[4] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[31] + (uint32_t)460); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[31] + (uint32_t)44;
{ uint32_t ea = (c->r[31] + (uint32_t)444); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[31] + (uint32_t)596;
{ uint32_t ea = (c->r[31] + (uint32_t)428); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[2].d); } 
c->lr = 0x802A35A4u; fn_8017EB5C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)80));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802A35BC; }
c->r[0]=p<GeographyObj>(c->r[3])->getKind();
ST32((c->r[31] + (uint32_t)1420), c->r[0]); 
goto L_802A35C4;
L_802A35BC:
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)1420), c->r[0]); 
L_802A35C4:
c->r[0] = LD32((c->r[31] + (uint32_t)120));
c->cr[0] = CMPS((int32_t)c->r[0], 10);
if ((CRB(2))) { goto L_802A35D8; }
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_802A35F0; }
L_802A35D8:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)812); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)816); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)820); STF32(ea, c->f[1].d); } 
goto L_802A35FC;
L_802A35F0:
c->r[3] = c->r[31] + (uint32_t)44;
c->r[4] = c->r[31] + (uint32_t)812;
c->lr = 0x802A35FCu; fn_80180378(c);
L_802A35FC:
c->r[3] = c->r[31] + (uint32_t)812;
c->r[4] = c->r[31] + (uint32_t)776;
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x802A360Cu; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[26].d, c->f[26].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[26], c->ps1[26], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A3690; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A3654; }
c->f[31].u = c->f[4].u;
goto L_802A3678;
L_802A3654:
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802A3678:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); } 
L_802A3690:
c->r[3] = c->r[1] + (uint32_t)32;
c->r[4] = c->r[31] + (uint32_t)812;
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x802A36A0u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A3724; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A36E8; }
c->f[30].u = c->f[4].u;
goto L_802A370C;
L_802A36E8:
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802A370C:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802A3724:
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x802A3734u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[27].d, c->f[27].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[27], c->ps1[27], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A37B8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A377C; }
c->f[29].u = c->f[4].u;
goto L_802A37A0;
L_802A377C:
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_802A37A0:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_802A37B8:
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)368); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)384); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)400); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)372); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)388); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)404); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)376); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)392); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)408); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A381Cu; fn_802A2270(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802A3834; }
{ uint32_t ea = (c->r[31] + (uint32_t)1120); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1128); STF32(ea, c->f[0].d); } 
goto L_802A3858;
L_802A3834:
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A3840u; fn_8010B668(c);
{ double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1128); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1120); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1128); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1128); STF32(ea, c->f[0].d); } 
L_802A3858:
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A3874u; fn_802A2270(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802A3884; }
goto L_802A38A8;
L_802A3884:
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A3890u; fn_8010B668(c);
{ double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1124); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1132); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1132); STF32(ea, c->f[0].d); } 
L_802A38A8:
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
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[26].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)164));
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)160;
RET();
}
static void fn_802A38EC(CPU* c) {
// B181: top-level only, scratch r1 already points at the live locals.
c->r[31] = LD32(c->r[3]);
c->r[4] = c->r[1] + (uint32_t)8;
c->r[3] = c->r[1] + (uint32_t)20;
c->r[7] = LD32((c->r[31] + (uint32_t)8));
c->r[5] = c->r[31] + (uint32_t)872;
c->r[6] = LD32((c->r[31] + (uint32_t)4));
{ uint32_t ea = (c->r[7] + (uint32_t)644); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[6] + (uint32_t)644); psq_load(c, ea, 0, 0, 0); }
c->r[8] = LD32((c->r[31] + (uint32_t)12));
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[7] + (uint32_t)652); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[6] + (uint32_t)652); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[8] + (uint32_t)644); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d - c->f[2].d), v1 = (double)(float)(c->ps1[0] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[8] + (uint32_t)652); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[0].d - c->f[1].d), v1 = (double)(float)(c->ps1[0] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802A397Cu; fn_800AA504(c);
{ uint32_t ea = (c->r[31] + (uint32_t)872); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)880); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[27].d, c->f[27].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[27], c->ps1[27], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A3A00; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A39C4; }
c->f[30].u = c->f[4].u;
goto L_802A39E8;
L_802A39C4:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802A39E8:
{ uint32_t ea = (c->r[31] + (uint32_t)872); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)880); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)872); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)880); psq_store(c, ea, 0, 1, 0); } 
L_802A3A00:
c->f[28].d = c->ps1[28] = -0x1.0000000000000p+0;
;
{ uint32_t ea = (c->r[31] + (uint32_t)872); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)880); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)872); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)880); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)872); psq_load(c, ea, 2, 0, 0); }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)880); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[29].d, c->f[29].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[29], c->ps1[29], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A3AA0; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A3A64; }
c->f[31].u = c->f[4].u;
goto L_802A3A88;
L_802A3A64:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802A3A88:
{ uint32_t ea = (c->r[31] + (uint32_t)872); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)880); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)872); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)880); psq_store(c, ea, 0, 1, 0); } 
L_802A3AA0:
{ uint32_t ea = (c->r[31] + (uint32_t)876); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A3AB8; }
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[31] + (uint32_t)876); STF32(ea, c->f[0].d); } 
L_802A3AB8:
RET();
}

// B135 PAL atan. Only f1 is live out of the four calls in the road frame.
static __attribute__((noinline)) void fn_8010B668(CPU* c){
    const double input=c->f[1].d;
    const unsigned top=unsigned(c->f[1].u>>32), mag=top&0x7fffffffu;
    auto coeff=[](unsigned n){
        uint64_t bits=uint64_t(atanCoeffs[2*n])<<32 | atanCoeffs[2*n+1];
        double d;__builtin_memcpy(&d,&bits,sizeof(d));return d;
    };
    if(mag>=0x44100000u){
        if(mag>0x7ff00000u || (mag==0x7ff00000u && unsigned(c->f[1].u))){
            c->f[1].d=input+input;return;
        }
        volatile double lo=coeff(7);
        c->f[1].d=int32_t(top)<0 ? -coeff(3)-lo : coeff(3)+lo;
        return;
    }
    double x=input;
    int n=-1;
    if(mag<0x3fdc0000u){
        if(mag<0x3e200000u){
            volatile double chk=0x1.7e43c8800759cp+996+input;
            if(chk>1.)return;
        }
    }else{
        const double a=__builtin_fabs(input);
        if(mag<0x3fe60000u){n=0;x=ddRaceMAdd(2.,a,-1.)/(2.+a);}
        else if(mag<0x3ff30000u){n=1;x=(a-1.)/(1.+a);}
        else if(mag<0x40038000u){n=2;x=(a-1.5)/ddRaceMAdd(1.5,a,1.);}
        else {n=3;x=-1./a;}
    }
    const double z=x*x,t=z*z;
    double even=ddRaceMAdd(t,coeff(18),coeff(16));
    double odd=ddRaceMAdd(t,coeff(17),coeff(15));
    even=ddRaceMAdd(t,even,coeff(14));odd=ddRaceMAdd(t,odd,coeff(13));
    even=ddRaceMAdd(t,even,coeff(12));odd=ddRaceMAdd(t,odd,coeff(11));
    even=ddRaceMAdd(t,even,coeff(10));odd=ddRaceMAdd(t,odd,coeff(9));
    even=ddRaceMAdd(t,even,coeff(8));
    const double sum=z*even+t*odd;
    if(n<0)c->f[1].d=-ddRaceMAdd(x,sum,-x);
    else {
        const double result=coeff(n)-(ddRaceMAdd(x,sum,-coeff(4+n))-x);
        c->f[1].d=int32_t(top)<0?-result:result;
    }
}
static __attribute__((noinline)) void fn_802A2270(CPU* c) {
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
static __attribute__((noinline)) void fn_800AA504(CPU* c) {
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

// B135 road basis, PAL 802A3538. Keep binary32 round points and
// the unused halves of paired multiply-adds that affect exception flags.
template<typename T> static inline __attribute__((always_inline)) void axes214(T*b){
    using V=JGeometry::TVec3f;
    auto mul=[](float a,float b){
#if defined(__arm__) && defined(__VFP_FP__)
        float out;__asm__("vmul.f32 %0,%1,%2":"=t"(out):"t"(a),"t"(b));return out;
#else
        return a*b;
#endif
    };
    auto cross=[&](V a,V d) __attribute__((always_inline)){
        const float ny=float(ddRaceMAdd(a.x,d.z,-double(mul(d.x,a.z))));
        const float x=float(ddRaceMAdd(a.y,d.z,-double(mul(d.y,a.z))));
        (void)ddRaceMAdd(a.x,d.y,-double(mul(d.x,a.x)));
        const float nz=float(ddRaceMAdd(a.y,d.x,-double(mul(d.y,a.x))));
        V v(x,-ny,-nz);
        const float xx=mul(x,x),yy=mul(v.y,v.y);
        const float xz=float(ddRaceMAdd(v.z,v.z,xx));
        (void)ddRaceMAdd(v.z,v.z,yy);
        const float q=xz+yy;
        if(!(q<=0x1p-18f)){
            const float t=float(ddCameraGekkoSeedForView(q));
            const float factor=mul(mul(.5f,t),float(-ddRaceMAdd(q,mul(t,t),-3.)));
            v.set(mul(x,factor),mul(v.y,factor),mul(v.z,factor));
        }
        return v;
    };
    V right=cross(b->_32c,b->_308),front=cross(right,b->_32c),up=cross(front,right);
    auto write=[&](int j,V v){
        b->_170[0][j]=v.x;b->_170[1][j]=v.y;b->_170[2][j]=v.z;
    };
    write(0,right);write(1,up);write(2,front);
    // PAL atan accesses only f1 and the 16-byte local scratch.
    CPU state;alignas(16) u8 local[16];state.r[1]=p32(local+16);
    auto angle=[&](V v,float body,float &dst,bool roll) __attribute__((always_inline)){
        float q=mul(v.x,v.x)+mul(v.z,v.z);
        if(q>0.f)q=float(double(q)*ddCameraGekkoSeedForView(q));
        if(q==0.f){if(roll)dst=body;return;}
        state.f[1].d=float(double(v.y)/double(q));
        fn_8010B668(&state);
        dst=body-float(state.f[1].d);
    };
    angle(right,b->_460,b->_468,true);
    angle(front,b->_464,b->_46c,false);
}
static inline __attribute__((always_inline)) KartBody* sample214(KartStrat*s){
    using V=JGeometry::TVec3f;
    auto b=rd<KartBody*>(p32(s)); auto &g=b->mBodyGround;
    V pos(b->_1a0[0][3],b->_1a0[1][3],b->_1a0[2][3]);
    // J134 keeps the original three translation conversions before search.
    auto widen=[](float x) {double w; __asm__ volatile("vcvt.f64.f32 %P0,%1":"=w"(w):"t"(x));};
    widen(pos.z);widen(pos.y);widen(pos.x);
    g.search(pos,b->_254);
    b->_58c=g.getObject()?g.getObject()->getKind():0;
    if(g.getAttribute()==10||g.getAttribute()==2)b->_32c.set(0.f,1.f,0.f);
    else g.getNormal(&b->_32c);
    return b;
}
static inline __attribute__((always_inline)) void road135(KartStrat*s){
    axes214(sample214(s));
}
struct alignas(32) Frame214 {
    JGeometry::TVec3f vel,right,_308,wheel[3],_32c,_368;
    float _460,_464,_468,_46c,_510,prev;
    Mtx _170;
    unsigned flags,roadFlags;
};
static __attribute__((noinline)) void batch802A3368(Frame214&out){
 alignas(16) u8 scratch[48]; CPU v; CPU*c=&v; c->r[1]=p32(scratch+16);

// B181: top-level only, scratch r1 already points at the live locals.


{ uint32_t ea = (p32(&out.right)+0); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (p32(&out.right)+8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A33A0u; fn_802A2270(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802A33B4; }
{ uint32_t ea = (p32(&out._460)+0); STF32(ea, c->f[0].d); } 
goto L_802A33C8;
L_802A33B4:
{ uint32_t ea = (p32(&out.right)+4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A33C0u; fn_8010B668(c);
{ double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (p32(&out._460)+0); STF32(ea, c->f[0].d); } 
L_802A33C8:
{ uint32_t ea = (p32(&out._308)+0); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (p32(&out._308)+8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }

{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A33E4u; fn_802A2270(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802A33F8; }
{ uint32_t ea = (p32(&out._464)+0); STF32(ea, c->f[0].d); } 
goto L_802A340C;
L_802A33F8:
{ uint32_t ea = (p32(&out._308)+4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A3404u; fn_8010B668(c);
{ double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (p32(&out._464)+0); STF32(ea, c->f[0].d); } 
L_802A340C:
{ uint32_t ea = (p32(&out._460)+0); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;

c->f[3].d = c->ps1[3] = 0x0.0p+0;

c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;









{ uint32_t ea = (p32(&out.vel)+0); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (p32(&out.vel)+4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (p32(&out.vel)+8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ double v0 = (double)(float)(ddRaceMAdd(c->f[1].d, c->f[1].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[1], c->ps1[1], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A34D4; }
c->cr[0] = FCMP(c->f[4].d, c->f[3].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A3498; }
c->f[31].u = c->f[4].u;
goto L_802A34BC;
L_802A3498:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802A34BC:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802A34D4:
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = p32(&out._308)+0;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x802A34E4u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x802A34ECu; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (p32(&out._308)+4); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (p32(&out._308)+0); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x802A3514u; fn_80026AE0(c);
c->f[0].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
{ uint32_t ea = (p32(&out._510)+0); STF32(ea, c->f[0].d); } 
RET();
}
static __attribute__((noinline)) void batch802A38EC(Frame214&out){
 alignas(16) u8 scratch[48]; CPU v; CPU*c=&v; c->r[1]=p32(scratch+16);

// B181: top-level only, scratch r1 already points at the live locals.

c->r[4] = c->r[1] + (uint32_t)8;
c->r[3] = c->r[1] + (uint32_t)20;

c->r[5] = p32(&out._368)+0;

{ uint32_t ea = (p32(&out.wheel[1])+0); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (p32(&out.wheel[0])+0); psq_load(c, ea, 0, 0, 0); }

{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (p32(&out.wheel[1])+8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (p32(&out.wheel[0])+8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (p32(&out.wheel[2])+0); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d - c->f[2].d), v1 = (double)(float)(c->ps1[0] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (p32(&out.wheel[2])+8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[0].d - c->f[1].d), v1 = (double)(float)(c->ps1[0] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802A397Cu; fn_800AA504(c);
{ uint32_t ea = (p32(&out._368)+0); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (p32(&out._368)+8); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[27].d, c->f[27].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[27], c->ps1[27], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A3A00; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A39C4; }
c->f[30].u = c->f[4].u;
goto L_802A39E8;
L_802A39C4:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802A39E8:
{ uint32_t ea = (p32(&out._368)+0); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (p32(&out._368)+8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (p32(&out._368)+0); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (p32(&out._368)+8); psq_store(c, ea, 0, 1, 0); } 
L_802A3A00:
c->f[28].d = c->ps1[28] = -0x1.0000000000000p+0;
;
{ uint32_t ea = (p32(&out._368)+0); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (p32(&out._368)+8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (p32(&out._368)+0); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (p32(&out._368)+8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (p32(&out._368)+0); psq_load(c, ea, 2, 0, 0); }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (p32(&out._368)+8); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[29].d, c->f[29].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[29], c->ps1[29], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A3AA0; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A3A64; }
c->f[31].u = c->f[4].u;
goto L_802A3A88;
L_802A3A64:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802A3A88:
{ uint32_t ea = (p32(&out._368)+0); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (p32(&out._368)+8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (p32(&out._368)+0); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (p32(&out._368)+8); psq_store(c, ea, 0, 1, 0); } 
L_802A3AA0:
{ uint32_t ea = (p32(&out._368)+4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A3AB8; }
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (p32(&out._368)+4); STF32(ea, c->f[0].d); } 
L_802A3AB8:
RET();
}
template<void(*F)(CPU*)> static __attribute__((noinline)) void apply(KartStrat*s){
    if constexpr(F==fn_802A3538){road135(s);return;}
    // B181. No caller owns this private translated CPU. Only the input
    // pointer and scratch base are live on entry to the two isolated roots.
    // 802A2270 uses [-16,0), cross and speed vectors occupy [8,32).
    if constexpr(F==fn_802A3368 || F==fn_802A38EC){
        alignas(16) u8 scratch[48]; CPU v;
        v.r[1]=p32(scratch+16);v.r[3]=p32(s);F(&v);
    }else{
        alignas(16) u8 stk[800];CPU v={};v.r[1]=p32(stk+sizeof(stk)-32);v.r[3]=p32(s);F(&v);
    }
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


extern "C" {
int ddDspWorkBegin(void(*)(unsigned,unsigned),unsigned,unsigned);
void ddDspWorkWait();
int ddWorkerReportedCore(unsigned);
unsigned ddCastStart212();
unsigned ddSetup214[8],ddNoSetup214;
}
namespace ddroadframe {
static Frame214 frames214[8];
static unsigned mode214,elapsed214;
static inline unsigned fps214(){unsigned f;asm volatile("vmrs %0,fpscr":"=r"(f)::"memory");return f;}
static inline void wr214(unsigned f){asm volatile("vmsr fpscr,%0"::"r"(f):"memory");}
static void work214(unsigned first,unsigned end){
    const unsigned restore=fps214(),mode=(restore&~0x07f79f9fu)|(mode214&0x03000000u);
    const unsigned start=ddCastStart212();
    for(unsigned i=first;i<end;i++){
        auto &x=frames214[i];
        wr214(mode);
        batch802A3368(x);
        batch802A38EC(x);
        x.flags=fps214()&0x9fu;
        wr214(mode);
        x._46c=x.prev;
        axes214(&x);
        x.roadFlags=fps214()&0x9fu;
    }
    wr214(restore);
    elapsed214=ddCastStart212()-start;
}
}
extern "C" unsigned ddFP216[21];
extern "C" unsigned ddStartSetup214(){
    using namespace ddroadframe;
    if(ddNoSetup214)return 0;
    const unsigned mode=fps214();ddFP216[1]=mode;
    if(ddWorkerReportedCore(0)!=2||ddWorkerReportedCore(1)!=3){++ddFP216[11];return 0;}
    if((mode&0x04f79f00u)!=0u){++ddFP216[12];return 0;}
    auto ctrl=GetKartCtrl();
    for(unsigned i=2;i<8;i++){
        auto b=ctrl->getKartBody(i);
        if(!b||b->mMynum!=i||!b->getStrat()||rd<KartBody*>(p32(b->getStrat()))!=b||
           !b->getChecker()->CheckIndication()){++ddFP216[13];return 0;}
        auto &x=frames214[i];
        x.vel=b->mVel;x.right=b->_2f0;x._308=b->_308;
        for(unsigned j=0;j<3;j++){
            auto z=b->getSus(j);if(!z||z->getKartBody()!=b){++ddFP216[14];return 0;}
            x.wheel[j]=z->_284;
        }
        x._32c=b->_32c;x.prev=b->_46c;
    }
    mode214=mode;
    ++ddSetup214[0];
    if(!ddDspWorkBegin(work214,2,8)){++ddFP216[15];return 0;}
    ++ddSetup214[1];return 1;
}
extern "C" void ddJoinSetup214(){
    const unsigned t=ddCastStart212();
    ddDspWorkWait();
    ddSetup214[6]+=ddroadframe::elapsed214;
    ddSetup214[7]+=ddCastStart212()-t;
}
extern "C" int ddUseSetup214(KartBody*b,unsigned i){
    using namespace ddroadframe;
    auto &x=frames214[i];
    auto bits=[](float a){unsigned u;__builtin_memcpy(&u,&a,4);return u;};
    auto eq=[&](const auto&a,const auto&b) __attribute__((always_inline)){
        return bits(a.x)==bits(b.x)&&bits(a.y)==bits(b.y)&&bits(a.z)==bits(b.z);
    };
    ++ddSetup214[2];
    if((fps214()&0x07f79f00u)!=(mode214&0x07f79f00u)||
       !eq(x.vel,b->mVel)||!eq(x.right,b->_2f0)||!eq(x._308,b->_308))return 0;
    #pragma GCC unroll 3
    for(unsigned j=0;j<3;j++)if(!eq(x.wheel[j],b->getSus(j)->_284))return 0;
    ++ddSetup214[3];
    wr214(fps214()|x.flags);
    b->_460=x._460;b->_464=x._464;
    if(auto shadow=b->mShadowModel)shadow->setRoll(b->_460);
    b->_29c.zero();b->_284.zero();b->_290.zero();b->_510=x._510;
    // Search for the current point in the original order. Never substitute
    // a stale plane, height, material, object or contact callback.
    sample214(b->getStrat());
    if(eq(x._32c,b->_32c)&&bits(x.prev)==bits(b->_46c)&&eq(x._308,b->_308)){
        for(int j=0;j<3;j++)__builtin_memcpy(b->_170[j],x._170[j],12);
        b->_468=x._468;b->_46c=x._46c;
        wr214(fps214()|x.roadFlags);++ddSetup214[4];
    }else{axes214(b);++ddSetup214[5];}
    b->_368=x._368;
    return 1;
}
extern "C" void ddInertiaShake(class KartStrat*);
extern "C" void ddInertiaOrient(class KartStrat*);
extern "C" void ddInertiaRate(class KartStrat*,float);
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/KartStrat.h"
#include "Yamamoto/kartBody.h"

#include "JSystem/JAudio/JASFakeMatch2.h"
#include "Yamamoto/kartCtrl.h"

// comments inside functions are inline functions being called in that function

void KartStrat::Init(int idx) { mBody=GetKartCtrl()->getKartBody(idx); }





void KartStrat::DoEnemyMaxmZCrl(float) {}

void KartStrat::DoMaxLevelZXVelCrl(float, float) {}





void KartStrat::DoRotPose(JGeometry::TVec3<float>, float) {
    // void JGeometry::TVec3<float>::operator* (float) const {}
    // void JGeometry::TVec3<float>::operator*= (float) {}
}

































void KartStrat::DoYawLimit() {}

void KartStrat::DoRollLimit() {}













void KartStrat::DoDashCrl(float) {}

void KartStrat::DoStarCrl(float) {}









void KartStrat::DoComSpeedCrl() {}





void KartStrat::DoMotor(MotorManager::MotorType) {
    // void KartBody::getHandle() {}
}

void KartStrat::DoPowerMotor(float, unsigned char, unsigned char) {}



void KartStrat::DashSpSpeedCtrl(float) {}

void KartStrat::CompulsionDash(JGeometry::TVec3<float> *) {}



int KartStrat::DoStatusCrl() {
    auto ddRace=RCMGetManager();
    if(mBody&&unsigned(mBody->mIdx)<21&&ddRace&&ddRace->mRaceInfo&&ddRace->getConsoleNumber()==1&&(ddRace->isRaceModeGp()||ddRace->isRaceModeTA()))return ddKartStateCrl(this);
    KartBody *kartBody = mBody;
    
    if ((kartBody->mGameStatus & 4) == 0) {
        DoSignalCrl();
        return 2;
    }

    kartBody->mGameStatus = kartBody->mGameStatus & 0xfffffdff;

    switch(kartBody->_584) {
        case 1:
            kartBody->getCrash()->DoSpinCrashCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            break;
        case 18:
            kartBody->getCrash()->DoFreezeCrashCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            break;
        case 7:
            kartBody->getCrash()->DoHalfSpinCrashCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            break;
        case 15:
            kartBody->getCrash()->DotornadeCrashCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            break;
        case 2:
        case 3:
            kartBody->getCrash()->DoRollCrashCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            break;
        case 5:
            kartBody->getCrash()->DoPitchCrashCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            break;
        case 4:
            kartBody->getTumble()->DoAfterTumbleCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            break;
        case 6:
            kartBody->getCrash()->DoBombCrashCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            break;
        case 13:
            kartBody->getTumble()->DoShootCrashCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            break;
        case 8:
            DoWheelSpinCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            if ((kartBody->mCarStatus & 0x10) == 0) {
                return 3;
            }
            break;
        case 9:
            kartBody->getRescue()->DoAfterRescueCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            return 0;
        case 12:
            kartBody->getCannon()->DoAfterCannonCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            return 0;
        case 16:
            kartBody->getPipe()->DoAfterPipeCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            return 0;
        case 17:
            kartBody->getAnt()->DoAfterAntCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            return 0;
        case 14:
            kartBody->getDossin()->DoAfterDossinCrl();
            DoAirCrl();
            DoSpeedCrl();
            DoCalcSpeed();
            return 0;
        default:
            DoWallCrl();
            kartBody->DegubBody(0x22);
            if (kartBody->getChecker()->CheckCrash() == 0) {
                DoLiftCrl();
                kartBody->DegubBody(0x23);      // MJB - are these constants part of an enum?
                DoRollCrash();
                kartBody->DegubBody(0x24);
                DoTestPitchCrl();
                DoPitchLim();
                kartBody->DegubBody(0x25);
            }
            DoSpeedCrl();
            kartBody->DegubBody(0x26);
            DoAirCrl();
            kartBody->DegubBody(0x27);
            DoCutSlide();
            kartBody->DegubBody(0x28);
            DoYawCrl();
            kartBody->DegubBody(0x29);
            DoCalcSpeed();
            kartBody->DegubBody(0x2a);
            if ((kartBody->mGameStatus & 0x400) != 0) {
                kartBody->mGameStatus |= 0x200;
                kartBody->mEffctVel.zero();
                return 2;
            }
            if ((kartBody->_29c.x != 0.0f) || (kartBody->_29c.y != 0.0f) || (kartBody->_29c.z != 0.0f)) {
                return 0;
            }
            if ((kartBody->_284.x != 0.0f) || (kartBody->_284.y != 0.0f) || (kartBody->_284.z != 0.0f)) {
                return 0;
            }

            if (((kartBody->getTouchNum() < 3) || (kartBody->_3c8 > 0.0f)) || ((kartBody->_4d4 != 0.0f || ((kartBody->mCarStatus & 0x2100010) != 0)))) {
                return 0;
            }

            if (kartBody->mWg.length() > 0.0872222f) {
                return 0;
            }
            if ((kartBody->mBodyGround.isShaking() != 0) || (kartBody->_58c == 7)) {
                return 0;
            }
            kartBody->DegubBody(0x2b);
            if (GetKartCtrl()->GetCarSpeed(kartBody->mMynum) < 0.052333299f) {
                if (kartBody->getChecker()->CheckCrash() == 0) {
                    if (kartBody->mWg.y < 0.052333299f && kartBody->mWg.y > -0.052333299f) {
                        kartBody->mWg.y = 0.0f;
                    }
                    if (kartBody->mVel.y > 1.0f) {
                        kartBody->mGameStatus = kartBody->mGameStatus | 0x200;
                        return 3;
                    }
                    kartBody->mGameStatus = kartBody->mGameStatus | 0x200;
                    kartBody->mEffctVel.zero();
                    return 2;
                }
            }
            break;
    }
    
    kartBody->DegubBody(0x2c);
    return 0;
}

// Free driving in the existing rigid-body solver. Signal hold must also
// clear accumulated velocity: the countdown can last hundreds of ticks.
#include <math.h>
void KartStrat::DoSignalCrl(){
    // 802a9da8: keep pitch and roll active as the springs settle.
    mBody->mWg.y=0;
    mBody->mVel.zero();
    mBody->_2cc.zero();
}
void KartStrat::DoCalcSpeed(){
    auto b=mBody;
    auto r=RCMGetManager();
    if(b && r&&r->mRaceInfo&&r->getConsoleNumber()==1 && (r->isRaceModeGp()||r->isRaceModeTA())){
        ddPhysicalSpeedCache(this);return;
    }
    b->mEffctVel.scale(b->mSpeedScale,b->mVel);
    const auto &v=b->mEffctVel;
    float x2=v.x*v.x,z2=v.z*v.z;
    b->mSpeed=GetKartCtrl()->SpeedySqrtf(x2+z2);
    b->_448=GetKartCtrl()->SpeedySqrtf((v.y*v.y+x2)+z2);
}
// 802a3330 runs at the start of DynamicsStage1, using the previous
// step's 3D speed. GetCarSpeed separately uses the horizontal speed.
void KartStrat::GetBodySpeed(){
    mBody->_454=2.16f*mBody->_448;
    mBody->_458=(mBody->mGameStatus&0x200)?0.f:mBody->_454;
}
void KartStrat::DoVelCrl(float limit){
    float n=mBody->mVel.length();
    if(n>limit&&n>0)mBody->mVel.scale(limit/n);
}
void KartStrat::DoWgCrl(float limit){
    auto ddr=RCMGetManager();if(ddr&&ddr->mRaceInfo&&ddr->getConsoleNumber()==1&&(ddr->isRaceModeGp()||ddr->isRaceModeTA())&&mBody&&unsigned(mBody->mIdx)<21){ddInertiaRate(this,limit);return;}
    float n=mBody->mWg.length();
    if(n>limit&&n>0)mBody->mWg.scale(limit/n);
}
// PAL 802aa8c8..802aa950: reduce the lateral component in kart space.
void KartStrat::DoCutSlide(){
    auto b=mBody;
    if(b->mCarStatus&0x100500007ULL)return;
    Vec local;
    GetKartCtrl()->DevMatrixByVector(&local,&b->mVel,b->_110);
    local.x*=1.f-((b->mGameStatus&8)?.01f:.9f*.0001f);
    PSMTXMultVecSR(b->_110,&local,&b->mVel);
}
// 802aa960..802aaa18 limits world yaw after the tire forces have
// generated torque. The relaxed bound applies only on the rear axle.
void KartStrat::DoYawCrl(){
    auto b=mBody;
    if(b->getChecker()->CheckCrash())return;
    bool rear=(b->getSus(2)->_124|b->getSus(3)->_124)&1;
    bool front=(b->getSus(0)->_124|b->getSus(1)->_124)&1;
    const float limit=rear&&!front?.226777f:.174444f;
    if(b->_2c0.y>limit)b->_2c0.y=limit;
    if(b->_2c0.y< -limit)b->_2c0.y=-limit;
}

#include "Osako/shadowModel.h"
#include "Sato/GeographyObj.h"
namespace {
using BodyVec=JGeometry::TVec3f;
float ddInclination(const BodyVec &axis){
    float len=GetKartCtrl()->SpeedySqrtf(axis.x*axis.x+axis.z*axis.z);
    return len?__builtin_atanf(axis.y/len):0.f;
}
bool ddRoadAxes(KartBody *b,BodyVec &right,BodyVec &up,BodyVec &forward){
    right.cross(b->_32c,b->_308);
    if(right.isZero())return false;
    right.normalize();
    forward.cross(right,b->_32c);
    if(forward.isZero())return false;
    forward.normalize();
    up.cross(forward,right);up.normalize();
    return true;
}
void ddPutAxes(Mtx m,const BodyVec &r,const BodyVec &u,const BodyVec &f){
    m[0][0]=r.x;m[1][0]=r.y;m[2][0]=r.z;
    m[0][1]=u.x;m[1][1]=u.y;m[2][1]=u.z;
    m[0][2]=f.x;m[1][2]=f.y;m[2][2]=f.z;
}
}
// GM4P01 802a3368, 802a3530. Contact angles must be renewed before
// integrating impulses. Collisions publish fresh displacements later.
void KartStrat::GetBodyRoll(){
    auto dr=RCMGetManager();
    if(dr&&dr->mRaceInfo&&dr->getConsoleNumber()==1&&(dr->isRaceModeGp()||dr->isRaceModeTA())&&mBody&&unsigned(mBody->mMynum)<8){ddroadframe::apply<ddroadframe::fn_802A3368>(this);return;}
    auto b=mBody;
    b->_460=ddInclination(b->_2f0);
    b->_464=ddInclination(b->_308);
    if(b->mShadowModel)b->mShadowModel->setRoll(b->_460);
    b->_29c.zero();b->_284.zero();b->_290.zero();
    BodyVec velocity=b->mVel,cross;
    if(!velocity.isZero())velocity.normalize();
    cross.cross(velocity,b->_308);
    b->_510=__builtin_fabsf(JMAAtan2Radian(cross.length(),velocity.dot(b->_308)));
}
void KartStrat::GetRoadBodyRoll(){
    auto dr=RCMGetManager();
    if(dr&&dr->mRaceInfo&&dr->getConsoleNumber()==1&&(dr->isRaceModeGp()||dr->isRaceModeTA())&&mBody&&unsigned(mBody->mMynum)<8){ddroadframe::apply<ddroadframe::fn_802A3538>(this);return;}
    auto b=mBody;
    BodyVec pos(b->_1a0[0][3],b->_1a0[1][3],b->_1a0[2][3]);
    auto &g=b->mBodyGround;
    g.search(pos,b->_254);
    b->_58c=g.getObject()?g.getObject()->getKind():0;
    if(g.getAttribute()==10||g.getAttribute()==2)b->_32c.set(0,1,0);
    else g.getNormal(&b->_32c);
    BodyVec r,u,f;
    if(!ddRoadAxes(b,r,u,f)){b->_468=b->_460;return;}
    ddPutAxes(b->_170,r,u,f);
    b->_468=b->_460-ddInclination(r);
    b->_46c=b->_464-ddInclination(f);
}
// PAL 802a5b0c, 802aa730. This acts on local angular velocity, not
// the post-integration world vector used by the tire contact calculation.
void KartStrat::DoTestPitchCrl(){
    auto b=mBody;
    auto flags=b->mCarStatus;
    float limit=.0785f;
    if(flags&8)limit=.226777f;
    else if(flags&2)limit=b->mFrame>=.4f?.174444f:.017444f;
    else if(flags&1)limit=b->mFrame<=-.4f?.174444f:.017444f;
    else if(__builtin_fabsf(b->mFrame)<.1f)limit=.000174444f;
    float &yaw=b->mWg.y;
    if(yaw>limit)yaw=limit;
    if(yaw< -limit)yaw=-limit;
    if(b->_458<=1.f)yaw=0;
    float &pitch=b->mWg.x;
    if(flags&0x300){
        pitch*=.6f;
        if(!b->mTouchNum){
            pitch=0;
            if((flags&0x200)?b->_464<=-.348888f:b->_464>=.261666f)return;
            pitch=3.141f*b->_4c0/180.f;
        }else b->_4c0=0;
    }else b->_4c0=0;
    if(!(flags&0x100000)){
        if(pitch>.174444f)pitch=.174444f;
        if(pitch<-.174444f)pitch=-.174444f;
    }
}
// PAL 802a675c: airborne pitch is absolute, grounded pitch is relative
// to the road. Preserve translation while correcting the orthogonal basis.
void KartStrat::DoPitchLim(){
    auto b=mBody;
    float pitch=b->mTouchNum?b->_46c:b->_464;
    constexpr float limit=.523333333f;
    if(pitch>-limit&&pitch<limit)return;
    BodyVec r,u,f;
    if(!ddRoadAxes(b,r,u,f))return;
    float angle=pitch<0?-limit:limit;
    BodyVec tilted,delta;
    tilted.scale(__builtin_cosf(angle),u);
    delta.scale(-__builtin_sinf(angle),f);
    tilted.add(delta);
    delta.sub(tilted,b->_2fc);
    delta.scale(.05f*b->mSpeedScale);
    u.add(b->_2fc,delta);
    if(u.isZero())return;
    u.normalize();
    r.cross(u,b->_308);
    if(r.isZero())return;
    r.normalize();f.cross(r,u);f.normalize();
    ddPutAxes(b->_110,r,u,f);
    b->_2f0=r;b->_2fc=u;b->_308=f;
    b->mWg.x=0;
}

// Release_eu 802a38ec. The two edges share wheel 1. Only the
// vertical component is folded upwards, even with reversed winding.
#include "Yamamoto/kartSus.h"
void KartStrat::GetBodyNorm(){
    auto dr=RCMGetManager();
    if(dr&&dr->mRaceInfo&&dr->getConsoleNumber()==1&&(dr->isRaceModeGp()||dr->isRaceModeTA())&&mBody&&unsigned(mBody->mMynum)<8){ddroadframe::apply<ddroadframe::fn_802A38EC>(this);return;}
    JGeometry::TVec3f a,b;
    auto &p=mBody->getSus(1)->_284;
    a.sub(mBody->getSus(2)->_284,p);
    b.sub(p,mBody->getSus(0)->_284);
    auto &n=mBody->_368;
    n.cross(a,b);
    n.normalize();
    n.scale(-1.f);
    n.normalize();
    n.y=__builtin_fabsf(n.y);
}

// PAL 802a6388, 802a6e00. Recover the local right axis first,
// then rebuild forward and up without displacing the center of mass.
void KartStrat::DoRollLim(float roll,float limit){
    auto b=mBody;
    Mtx z,delta;
    auto ctrl=GetKartCtrl();
    ctrl->RotZMatrix(z,roll<0?limit:-limit);
    ctrl->MulMatrix(delta,z,b->_170);
    ctrl->AddMatrix(b->_170,delta);
    auto &m=b->_110;
    BodyVec r(m[0][0],m[1][0],m[2][0]),u(m[0][1],m[1][1],m[2][1]),f;
    BodyVec correction(b->_170[0][0],b->_170[1][0],b->_170[2][0]);
    correction.scale(.05f*b->mSpeedScale);
    r.add(correction);
    if(r.isZero())return;
    r.normalize();
    f.cross(r,u);
    if(f.isZero())return;
    f.normalize();
    u.cross(f,r);u.normalize();
    ddPutAxes(m,r,u,f);
    b->_2f0=r;b->_2fc=u;b->_308=f;
    b->mWg.z=0;
}
void KartStrat::DoRollCrash(){
    auto b=mBody;
    float &rate=b->mWg.z;
    if(!(b->mCarStatus&3)&&b->_468*rate>0)rate*=.585f;
    constexpr float initial=3.14f*2/180,cap=3.14f*2.5f/180,limit=3.14f/6;
    if(rate>initial)rate=initial;
    if(rate< -initial)rate=-initial;
    if((b->mCarStatus&3)||b->_4d8!=0||b->mBodyGround.getAttribute()==2||b->mTouchNum<=2){
        float roll=b->mTouchNum?b->_468:b->_460;
        if(roll<=-limit||roll>=limit)DoRollLim(roll,limit);
        else rate+=b->_4d8*3.141f/180.f;
    }
    if(rate>cap)rate=cap;
    if(rate< -cap)rate=-cap;
}

// PAL 802a5978. The false-start timer advances even without throttle.
void KartStrat::DoWheelSpinCrl(){
    auto b=mBody;
    if(b->_588==0||b->_588==1){
        b->mVel.x=b->mVel.z=0;
        b->_3c8=5.f;
        b->mWg.zero();
        for(int i=0;i<4;i++)b->getSus(i)->_10c+=3.14f*2/180;
        if(++b->_594==(b->_588?40:60)){
            ++b->_588;
            b->_594=0;
        }
    }else if(b->_588==2){
        b->_3c8=0;
        for(int i=0;i<4;i++)b->getSus(i)->_10c=b->getSus(i)->_110=0;
        b->mCarStatus&=~0x800ULL;
        b->_584=b->_588=0;
    }
}

#include "Yamamoto/KartDossin.h"
#include "Yamamoto/KartDamage.h"
#include "Yamamoto/KartAnime.h"
#include "Yamamoto/KartGame.h"
// 802a4ee0..802a5114. The upper word of mCarStatus is stored first
// on Gekko. Apply the masks by value so they also work on ARM.
void KartStrat::LiftClear(){mBody->mCarStatus&=~0x1800000000003ULL;}
void KartStrat::PitchClear(){mBody->mCarStatus&=~0x300ULL;}
void KartStrat::GravyClear(){
    auto b=mBody;
    b->_4c0=b->_4c4=b->_4d4=b->_4d8=0;
    b->_35c.zero();
}
void KartStrat::AllGravyClear(){
    mBody->mLiftframe=mBody->_398=0;
    GravyClear();
}
// PAL 802a4c58..802a4e1b. The spin controller calls these on the
// final angular step. Leaving _584 set dispatches the crash forever.
// The extra 802c857c callback only acts in battle mode, outside GP.
static void endKartSpin(KartBody *body,u64 mask){
    body->mCarStatus&=~mask;
    body->_584=body->_588=0;
    body->getDamage()->SetDamager();
    body->getStrat()->AllGravyClear();
}
void KartStrat::MovingSpinClear(){endKartSpin(mBody,0x180000ULL);}
void KartStrat::MovingHalfSpinClear(){endKartSpin(mBody,0x1100000ULL);}
void KartStrat::MovingTornadeClear(){endKartSpin(mBody,0x80000100000ULL);}
void KartStrat::FreezeClear(){endKartSpin(mBody,0x2000080100000ULL);}
void KartStrat::DashClear(){
    auto b=mBody;
    if(b->mCarStatus&0x10000)b->_5b5=15;
    b->mCarStatus&=~0x4002003c000ULL;
    b->mBoostTimer=0;
    b->_52c=0;
    b->mSpeedScale=.313f;
}
void KartStrat::OtherClear(){
    auto b=mBody;
    b->mCarStatus&=~0x2828000080cULL;
    b->getDamage()->ClrAllDamage();
    GetKartCtrl()->getKartAnime(b->mMynum)->mFlags&=~0x201000ULL;
    b->getDossin()->_1c=1;
    b->getDossin()->_14=0;
    b->mDriftSterr=b->mMTState=b->mMTBoost=b->_5b6=b->_5b4=0;
    b->_4a4=b->_564=b->_518=0;
    b->_314.zero();
    b->getGame()->_4[7]=0;
}

#include "Yamamoto/KartRescue.h"
#include "Yamamoto/KartCrash.h"
#include "Yamamoto/KartThunder.h"
#include "Yamamoto/KartSound.h"
// Release_eu 802a4e1c. Leave the crash state only after the chassis
// and the saved direction have converged near the surface.
void KartStrat::RollCrashClear(){
    auto b=mBody;
    if(b->mCarStatus&0x800800000ULL)b->mVel.x=b->mVel.z=0;
    GetKartCtrl()->getKartSound(b->mMynum)->DoRollCrashEndSound();
    b->mCarStatus&=~0x200840b02000ULL;
    b->_584=b->_588=0;
    b->getDamage()->SetDamager();
    AllGravyClear();
    b->getCrash()->DoRabbitMark();
}

// 802a40ac. Read the integrated axes from the matrix. The cached axes
// still describe the previous step until KartBody::DoPose publishes them.
void KartStrat::DoPoseCrl(){
    auto ddr=RCMGetManager();if(ddr&&ddr->mRaceInfo&&ddr->getConsoleNumber()==1&&(ddr->isRaceModeGp()||ddr->isRaceModeTA())&&mBody&&unsigned(mBody->mIdx)<21){ddInertiaOrient(this);return;}
    auto b=mBody;
    auto &m=b->_110;
    BodyVec up(m[0][1],m[1][1],m[2][1]),forward(m[0][2],m[1][2],m[2][2]);
    BodyVec right,delta;
    const auto &road=b->_32c;
    if((b->_584>=2&&b->_584<=6)||b->_584==13){
        if(b->_588!=1||m[1][3]-b->mBodyGround.getHeight()>350.f)return;
        b->mVel.x*=.3f;b->mVel.z*=.3f;
        float upright=up.dot(road);
        if(up.y<0)up=road;
        else{
            delta.scale(.6f*b->mSpeedScale,road);
            up.add(delta);
        }
        up.normalize();
        delta.scale(b->mSpeedScale,b->_338);
        forward.add(delta);
        forward.normalize();
        right.cross(up,forward);
        if(right.isZero())return;
        right.normalize();
        up.cross(forward,right);up.normalize();
        forward.cross(right,up);forward.normalize();
        ddPutAxes(m,right,up,forward);
        BodyVec saved=b->_338;
        right.cross(road,saved);right.normalize();
        up.cross(saved,right);up.normalize();
        saved.cross(right,up);saved.normalize();
        if(forward.dot(saved)>=.8f&&(b->mTouchNum>=1||upright>=.5f))RollCrashClear();
        return;
    }
    if(b->getRescue()->mFlags&0x40)return;
    float alignment=up.y,threshold=1.f,rate;
    bool vertical=false;
    if(!b->mTouchNum){
        vertical=__builtin_fabsf(b->_4c0)>.1f||(b->mCarStatus&0x100000000ULL);
        if(vertical)threshold=.9f;
        rate=(b->mCarStatus&0x1000)?.33f:vertical?.03f:.05f;
    }else if(up.y<0)rate=.4f;
    else{
        alignment=up.dot(road);
        threshold=.348888f;
        rate=0;
    }
    if(alignment>=threshold)return;
    delta=road;
    if(vertical||alignment<.1f)delta.set(0,1,0);
    delta.scale(rate*b->mSpeedScale);
    up.add(delta);
    if(up.isZero())return;
    up.normalize();
    // NormalizeMatrix computes the right column again after this step.
    right.cross(forward,up);
    if(right.isZero())return;
    right.normalize();
    forward.cross(up,right);
    ddPutAxes(m,right,up,forward);
    b->mWg.x=b->mWg.z=0;
}

// 802a5118. A moving platform carries a grounded kart. Its collision
// offset depends on both the chassis and the thunder shrink state.
void KartStrat::ShakeGround(){
    auto ddr=RCMGetManager();if(ddr&&ddr->mRaceInfo&&ddr->getConsoleNumber()==1&&(ddr->isRaceModeGp()||ddr->isRaceModeTA())&&mBody&&unsigned(mBody->mIdx)<21){ddInertiaShake(this);return;}
    static constexpr u8 clearance[3][21]={
        {60,60,55,40,60,60,40,60,60,40,55,40,60,60,60,60,20,20,70,70,30},
        {60,60,55,40,60,30,40,60,60,40,55,40,60,30,60,30,20,20,30,30,30},
        {30,35,30,20,70,60,40,60,30,30,30,20,70,60,20,20,20,20,70,70,30}
    };
    auto b=mBody;
    if(!b->mTouchNum||unsigned(b->mIdx)>=21||b->getChecker()->CheckSpecialDyn())return;
    auto &ground=b->mBodyGround;
    bool platform=ground.getObject()&&ground.getObject()->getKind()==7;
    if(!platform&&!ground.isShaking())return;
    BodyVec movement;
    ground.getVelocity(&movement);
    if(!platform&&ground.getAttribute()==16){
        if(!(b->mCarStatus&0x40000)){
            movement.scale(b->mSpeedScale);
            b->mVel.add(movement);
        }
        return;
    }
    int k=b->mIdx;
    bool small=b->getThunder()->mFlags&1;
    float height=clearance[platform?2:int(small)][k];
    if(small)height*=b->getThunder()->getScale();
    if(!platform){movement.x*=1.3f;movement.z*=1.3f;}
    float gap=(b->_1a0[1][3]-height)-ground.getHeight();
    movement.y=gap>0?0:-gap;
    if(platform&&small&&(k==18||k==19||k==5||k==13))movement.y*=.1f;
    b->_29c.add(movement);
}

#include "Yamamoto/KartCannon.h"
#include "Yamamoto/KartPipe.h"
#include "Yamamoto/kartPad.h"
#include "Osako/kartPad.h"
#include "Sato/RivalKart.h"
namespace {
bool moving(const BodyVec &v){return v.x!=0||v.y!=0||v.z!=0;}
float separation(const BodyVec &a,const BodyVec &b){
    BodyVec cross;cross.cross(a,b);
    return __builtin_fabsf(JMAAtan2Radian(cross.length(),a.dot(b)));
}
void limitVector(BodyVec &v,float limit){
    float length=v.length();
    if(length>limit&&length>0)v.scale(limit/length);
}
// 8036bc90, 8036bcdc, 8036bd28. The flattened COM kart still uses
// normal speed control before the final displacement limit.
float specialLimit(KartBody *b,bool movement){
    float limit;
    switch(b->_584){
    case 1:case 2:case 3:case 4:case 5:case 6:case 18:return b->_3f0;
    case 7:return movement?-1.f:b->_3f0;
    case 8:return 60;
    case 9:__builtin_memcpy(&limit,b->getRescue()->_75+0x13,4);return limit;
    case 12:__builtin_memcpy(&limit,b->getCannon()->_9+11,4);return limit;
    case 13:case 15:return 200;
    case 14:return !movement&&(b->mGameStatus&8)?-1.f:b->getDossin()->_20;
    case 16:return b->getPipe()->mSpeed;
    case 17:return 190;
    default:return -1;
    }
}
// PAL 802a6fa0. The boost kinds have priority over the surface limit.
float driveLimit(KartBody *b,float target){
    auto flags=b->mCarStatus;
    if(b->mTouchNum&&b->_3d8!=0){
        float loss=.2f*target*(b->_3cc/b->_3d8);
        if(target>loss)target-=loss;
    }
    if((flags&0x40000)&&!(flags&0x8000))target=1.2f*b->_3f0;
    if(b->getThunder()->mFlags&1)target*=.7f;
    if(flags&8)return 20;
    if(!(flags&0x9000))return flags&0x20000000000ULL?1.3f*target:target;
    b->mMTBoost=0;b->mCarStatus&=~0x20000000000ULL;
    if(flags&0x1000)return 200;
    if(flags&0x20000000)return (b->mClass?1.45f:1.55f)*b->_3f0;
    if(flags&0x24000)return (b->mClass?1.3f:1.2f)*b->_3f0;
    if(flags&0x40000000000ULL)return 1.9f*b->_3f0;
    return flags&0x10000?b->_3f0:target;
}
void rivalSpeed(KartBody *b,float maxSpeed){
    auto ctrl=GetKartCtrl();
    auto enemy=ctrl->getKartEnemy(b->mMynum);
    if(enemy){
        maxSpeed+=enemy->getOffsetMaxSpeed();
        float desired=enemy->getMaxSpeed();
        if(b->mTouchNum&&maxSpeed>desired&&!(b->mCarStatus&0x400))maxSpeed=desired;
    }
    float target=driveLimit(b,maxSpeed);
    Vec local;
    ctrl->DevMatrixByVector(&local,&b->mVel,b->_110);
    if(target!=0&&local.z<0)target=40;
    auto flags=b->mCarStatus;
    if((flags&0x1000)||b->mBodyGround.getAttribute()==6)
        ctrl->ChaseFnumber(&b->_3ec,target,1);
    else if(!b->mTouchNum||(flags&0x40))
        ctrl->ChaseFnumber(&b->_3ec,135,.1f);
    else if((flags&0x48004)||moving(b->_284))
        ctrl->ChaseFnumber(&b->_3ec,target,.2f);
    else{
        ctrl->ChaseFnumber(&b->_3ec,target,.1f);
        if(b->_3ec>200)b->_3ec=200;
        if(local.z<0&&!(flags&3)){
            local.x=0;local.z=1;
            PSMTXMultVecSR(b->_110,&local,&b->mVel);
        }
        if(target==0){
            b->_3c8=b->mVel.x=b->mVel.z=0;
            if(b->mTouchNum==4)b->mVel.y=0;
        }else{
            BodyVec step=b->_308;
            step.scale(ctrl->GetCarSpeed(b->mMynum)<20?1.f+b->mSpeedScale*(.2f*b->mVel.length()):step.length());
            if(b->_3ec/(2.16f*b->mSpeedScale)>step.length()){
                b->mVel.x+=step.x;b->mVel.z+=step.z;
            }
        }
    }
}
void playerSpeed(KartBody *b,float maxSpeed){
    auto ctrl=GetKartCtrl();
    int k=b->mMynum;
    float target=driveLimit(b,maxSpeed),speed=ctrl->GetCarSpeed(k);
    if(speed>=40&&b->_510>2.44222f)target=40;
    bool hit=moving(b->_284)||moving(b->_29c);
    auto flags=b->mCarStatus;
    if(!(flags&0x8040)&&!hit&&!b->mBodyGround.isShaking()&&b->_3c8==0&&b->_3cc==0){
        auto pad=ctrl->getKartPad(k);
        auto driver=ctrl->GetDriveCont(k);
        bool shoulder=driver&&pad&&driver->testButton(pad->mTrigL|pad->mTrigR);
        if(speed<(shoulder?100:40))target=0;
    }
    auto &limit=b->_3ec;
    float hill=ctrl->GetDownSlopeSpeed(k);
    bool air=!b->mTouchNum||(flags&0x40);
    if((flags&0x1000)||b->mBodyGround.getAttribute()==6)ctrl->ChaseFnumber(&limit,target,1);
    else if(speed>=20&&air)ctrl->ChaseFnumber(&limit,135,.1f);
    else if(hit||(flags&0x20000048004ULL))ctrl->ChaseFnumber(&limit,target,.2f);
    else if(air)ctrl->ChaseFnumber(&limit,135,.26f);
    else if(target+hill<b->_454)ctrl->ChaseFnumber(&limit,target+hill,.07f);
    else{
        float acc=ctrl->GetDownSlopeAcc(k);
        if(b->_454<.5f*target){
            if(limit>b->_454&&!((flags&3)&&__builtin_fabsf(b->mFrame)>.2f))limit=b->_454+.1f;
            else ctrl->ChaseFnumber(&limit,.55f*target,b->_520*acc);
        }else if(flags&3)ctrl->ChaseFnumber(&limit,target+3,b->_524*acc);
        else if(limit>b->_454)limit=.1f+(b->_454+hill);
        else ctrl->ChaseFnumber(&limit,target+2+hill,b->_51c*acc);
    }
}
}
void KartStrat::DoSpeedCrl(){
    auto b=mBody;
    auto race=RCMGetManager();
    if(b && b->mSpeedScale>0.f && race && race->mRaceInfo && race->getConsoleNumber()==1 &&
       (race->isRaceModeGp()||race->isRaceModeTA()) &&
       (!(b->mGameStatus&8)||GetKartCtrl()->getKartEnemy(b->mMynum))){
        ddPhysicalSpeedTick(this);return;
    }
    if(!(b->mSpeedScale>0))return;
    DoDash();
    float special=specialLimit(b,false);
    if(special>=0){
        limitVector(b->mVel,special/2.16f/b->mSpeedScale);
        b->_3ec=b->_454;
        return;
    }
    float maxSpeed=GetKartCtrl()->GetMaxSpeed(b->mMynum);
    bool cpu=b->mGameStatus&8;
    if(cpu)rivalSpeed(b,maxSpeed);else playerSpeed(b,maxSpeed);
    if(b->_3ec>200)b->_3ec=200;
    limitVector(b->mVel,b->_3ec/2.16f/b->mSpeedScale);
    float rise=!b->mTouchNum?300.f:cpu&&!(b->mCarStatus&0x40020000000ULL)?90.f:200.f;
    if(b->mVel.y>rise)b->mVel.y=rise;
    if(b->mVel.y< -200)b->mVel.y=-200;
}

// 802a5430. Velocity is sampled again after ShakeGround. Object and
// chassis displacements are already in world units and last one step.
void KartStrat::DoAdjustment(){
    auto b=mBody;
    auto r=RCMGetManager();
    if(b && r&&r->mRaceInfo&&r->getConsoleNumber()==1 && (r->isRaceModeGp()||r->isRaceModeTA())){
        ddPhysicalDisplacement(this);return;
    }
    auto &v=b->mEffctVel;
    v.scale(b->mSpeedScale,b->mVel);
    auto &offset=b->_284;
    offset.add(b->getDossin()->mVelocity);
    offset.add(b->_29c);
    offset.add(b->_314);
    if(moving(b->_2a8)){
        offset.add(v);
        if(separation(b->_2a8,offset)>2.44222f)v=b->_2a8;
        else v.add(offset,b->_2a8);
    }else v.add(offset);
    float cap=specialLimit(b,true);
    if(cap<0){
        cap=b->_3ec;
        if(cap<b->_3f0&&(b->_58c==7||b->mBodyGround.isShaking()))cap=b->_3f0;
    }
    float rise=v.y;
    limitVector(v,cap/2.16f);
    if(moving(b->_2b4)){
        if(b->getItem()->CompulsionReleseWanWan()){
            b->getItem()->ReleseWanWan(); // PAL 802a5798
        }else if(b->mCarStatus&0x400){
            // Pull and incoming collision displacement point away from one
            // another: the original breaks only a sufficiently strong chain.
            if(separation(b->_2b4,b->_2a8)>1.744439959526062f && b->_2b4.length()>=50.f)
                b->getItem()->ReleseWanWan();
        }else{
            v.add(b->_2b4);v.y=0;
            limitVector(v,92.59259033203125f);v.y=rise;
        }
    }
    b->_29c.zero();b->_2a8.zero();offset.zero();b->_2b4.zero();
}

// 802a8bbc. Boost acceleration scales the existing velocity only when
// the horizontal speed has headroom. A descent keeps its vertical speed.
void KartStrat::DashSpeedCtrl(float target){
    auto b=mBody;
    auto &v=b->mVel;
    // Retail PSVECMag on (vx,0,vz): two paired products, then one
    // reciprocal-square-root refinement (both uploaded PPC references).
    float n=__builtin_fmaf(v.z,v.z,v.x*v.x);
    if(n!=0){
        double seed=1.0/__builtin_sqrt((double)n);
        float estimate2=float(seed*seed),half=float(.5*seed);
        n=n*((-__builtin_fmaf(estimate2,n,-3.f))*half);
    }
    float room=target/2.16f/b->mSpeedScale-n;
    if(room>0){
        BodyVec add;
        add.set(v.x/room,v.y/room,v.z/room);
        add.y*=b->mTouchNum?.999f:v.y>0?.98f:0.f;
        add.scale(room);v.add(add);
    }
    // Do not return early when at/above the speed cap: PAL 802a8de4
    // still applies this pitch correction with two or more contacts.
    if(b->mTouchNum>=2&&b->mWg.x>0.f)b->mWg.x-=.034888800233602524f;
}

// 802a9330. Both speed controllers run the boost clock before choosing
// the speed limit. The start launch is injected for the first ten ticks.
void KartStrat::DoDash(){
    auto b=mBody;
    auto ctrl=GetKartCtrl();
    auto flags=b->mCarStatus;
    float speed=ctrl->GetCarSpeed(b->mMynum);
    bool reverse=speed<=40&&b->_510>2.44222f;
    bool free=!moving(b->_284);
    auto launch=[&](float y){
        Vec impulse={0,y,10};
        PSMTXMultVecSR(b->_110,&impulse,&b->mVel);
    };
    if(flags&0x20000000000ULL){
        if(b->mMTBoost)--b->mMTBoost;
        if(speed>50&&free&&!(flags&0x14008400)&&b->mTouchNum)
            DashSpeedCtrl(1.3f*b->_3f0);
        if(!b->mMTBoost)b->mCarStatus&=~0x20000000000ULL;
    }
    if(b->_5b5)--b->_5b5;
    if((flags&0x400000000ULL)&&!b->_5b5){
        auto anime=ctrl->getKartAnime(b->mMynum);
        if(anime->IsFloatAnime(b->mMynum)){
            b->mCarStatus&=~0x400000000ULL;
            anime->mFlags|=0x1000000;
        }
    }
    if(!(flags&0x8000))return;
    bool start=flags&0x10000;
    bool ordinary=flags&0x24000;
    float target=b->_3f0*(ordinary?(b->mClass?1.3f:1.2f):(b->mClass?1.45f:1.55f));
    if(b->mBoostTimer)--b->mBoostTimer;
    if(b->_52c>0)b->mSpeedScale=b->_52c;
    b->_3c8=b->_3d0;
    if(start){
        if(free&&!(flags&0x4000400)&&b->mTouchNum&&b->mBoostTimer>=int(b->_598)-10){
            launch(1);
            DashSpeedCtrl(target);
        }
    }else if(free&&!(flags&0x14000400)&&b->mTouchNum){
        if(!(flags&0x4000)||(b->mBoostTimer>=70&&!(flags&0x20))){
            if(reverse)launch(0);
            DashSpeedCtrl(flags&0x40000000000ULL?200.f:target);
        }
    }
    if(!b->mBoostTimer){
        if(start)b->mCarStatus|=0x400000000ULL;
        DashClear();
    }
}

extern "C" void ddSplashAir(KartBody *);
// 802a7154. Surface-specific landing FX precede dry-track force feedback.
void KartStrat::DoAirCrl(){
    auto b=mBody;
    auto r=RCMGetManager();
    if(r&&r->mRaceInfo&&r->getConsoleNumber()==1&&(r->isRaceModeGp()||r->isRaceModeTA())&&b&&unsigned(b->mMynum)<8){ddPhysicalAirCrl(this);return;}
    auto ctrl=GetKartCtrl();
    if(b->mTouchNum)b->_560=.02f;
    if(!(b->mCarStatus&0x500000)&&(b->mCarStatus&0x40)&&b->mVel.y<0&&
       __builtin_fabsf(b->_464)>=.087222f){
        float ratio=b->_464/.348888f;
        if(ratio>1)ratio=1;
        if(ratio< -1)ratio=-1;
        b->_560=ctrl->fcnvge(b->_560,0,.001f,.001f);
        b->mVel.y*=1.f-ratio*b->_560;
    }
    auto &jump=b->getGame()->_4[4];
    if(b->mTouchNum&&(jump&1)){
        jump&=~1;
        auto anime=ctrl->getKartAnime(b->mMynum);
        if(anime->IsFloatAnime(b->mMynum))anime->mFlags|=0x4000000000ULL;
    }
    ddSplashAir(b);
    if(!b->mTouchNum)return;
    if(b->mTouchNum>=2&&(b->mCarStatus&0x400000000000ULL)){
        DoMotor(static_cast<MotorManager::MotorType>(19));
        b->mCarStatus&=~0x400000000000ULL;
    }
    if(!(b->mCarStatus&0x40))return;
    jump&=~1;
    b->mCarStatus&=~0x40ULL;
    float strength=b->mVel.y<0?1.f:b->mVel.y/150.f;
    float motor=5+strength*10;
    DoPowerMotor(1.f,u8(motor>10?10:motor),0);
    float volume=strength*3.8f;
    ctrl->getKartSound(b->mMynum)->DoLandingSound(volume>1?1:volume);
}

// PAL 802aa450. Wall steering is a player correction. The COM uses
// its own direction controller when a wall obstructs the racing line.
void KartStrat::DoWallCrl(){
    auto b=mBody;
    if(b->mGameStatus&8)return;
    auto flags=b->mCarStatus;
    if(flags&0x8000420){
        if(!b->mTireAngle||!b->mTouchNum||(!b->_3c8&&(b->mGameStatus&0x200)))return;
        b->mWg.y+=.06977778f*b->mFrame;
    }
    if((flags&0x20000000)&&!(flags&0x14000400)&&b->mTouchNum)b->mWg.y=0;
}

// 802aa594..802aa70c. Lateral lift follows a different pair of
// chassis parameters as the inside wheels lose contact.
void KartStrat::DoLiftCrl(){
    auto b=mBody;
    auto ctrl=GetKartCtrl();
    if(!(b->mCarStatus&3)&&b->_458<15)b->_4d8=0;
    if((b->mCarStatus&0x300)&&b->mTouchNum)
        ctrl->ChaseFnumber(&b->_4d8,0,.1f);
    else if(b->mCarStatus&3){
        bool loaded=b->mTouchNum>=3;
        ctrl->ChaseFnumber(&b->_4d8,b->_4c4*(loaded?b->_3bc:b->_3c4),loaded?b->_3b8:b->_3c0);
    }else ctrl->ChaseFnumber(&b->_4d8,b->_4d4,.75f);
    DoLiftYawCrl();
}

// Release_eu 802a5ca8. mSterrFrame is the pad direction. mFrame
// approaches its negative, and determines yaw sign when the kart backs up.
void KartStrat::DoLiftYawCrl(){
    auto b=mBody;
    auto ctrl=GetKartCtrl();
    auto flags=b->mCarStatus;
    auto &yaw=b->mWg.y;
    bool grounded=b->mTouchNum!=0;
    float speed=ctrl->GetCarSpeed(b->mMynum);
    float steer=b->mFrame;
    if(flags&3){
        if(grounded)yaw=.06977778f*b->mSterrFrame;
        if(flags&1)yaw=-yaw;
        if(grounded){
            yaw+=.00174444f*b->mLiftframe*b->mYawSterr;
            if(speed<=50)yaw*=1.2f;
        }
    }else if(speed>0){
        float step=flags&0x4000?.1f:float(.075*b->_484);
        float input=ctrl->fcnvge(b->mSterrFrameChase,-b->mSterrFrame,step,step);
        b->mSterrFrameChase=input;
        if(flags&8)yaw=.22677778f*input;
        else if(grounded){
            yaw=.08722222f*input;
            if(speed<=60)yaw+=.1f*input;
            else yaw+=.15f*(input*(flags&0x4000?.3488889f:.1918889f));
        }
        float a=__builtin_fabsf(steer);
        if(grounded)yaw*=a>=.9f?1.f:a>=.8f?.95f:a>=.6f?.9f:a>=.3f?.8f:a>=.2f?.35f:a>=.1f?.18f:.15f;
    }
    if(flags&3){
        b->mSterrNorm=ctrl->fcnvge(b->mSterrNorm,.00174444f,.00872222f,.00872222f);
        bool right=flags&2;
        yaw=__builtin_fabsf(yaw);
        if(grounded)yaw+=(speed<=60?3:1)*b->mSterrNorm;
        if(!right)yaw=-yaw;
        if(grounded){
            bool counter=right?steer<.2f:steer>=-.2f;
            yaw*=steer==0?.2695f:counter?b->mBtnMinusLiftSterr:.77f;
        }
    }else{
        b->mSterrNorm=0;
        bool reverse=b->_510>2.44222f||(b->_5c3&2);
        if(reverse?steer*yaw>0:steer*yaw<0)yaw=-yaw;
    }
    if(!grounded&&(flags&0x40020000000ULL))yaw=0;
}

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
#include "Sato/RivalKart.h"
extern "C" void ddExpireRetailDashLine(int,int);
namespace ddchassisstate {
extern "C" double ddCameraGekkoSeedForView(double);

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
static void fn_80298648(CPU*){} // original PAL and NTSC-U: blr
static void fn_8018078C(CPU*c){R(3)=SELF(CrsGround)->isShaking();}
static inline __attribute__((always_inline)) void fn_802B1430(CPU*c){c->f[1].d=SELF(KartCtrl)->GetCarSpeed(R(4));}
static void fn_802A7154(CPU*c){SELF(KartStrat)->DoAirCrl();}
static void fn_802A77D0(CPU*c){SELF(KartStrat)->DoSpeedCrl();}
static void fn_802C071C(CPU*c){SELF(KartRescue)->DoAfterRescueCrl();}
static void fn_802C2AA8(CPU*c){SELF(KartCannon)->DoAfterCannonCrl();}
static void fn_802C3624(CPU*c){SELF(KartDossin)->DoAfterDossinCrl();}
static void fn_802C55C4(CPU*c){SELF(KartTumble)->DoShootCrashCrl();}
static void fn_802C5778(CPU*c){SELF(KartTumble)->DoAfterTumbleCrl();}
static void fn_802C897C(CPU*c){SELF(KartCrash)->DoRollCrashCrl();}
static void fn_802C8AF0(CPU*c){SELF(KartCrash)->DoPitchCrashCrl();}
static void fn_802C8E00(CPU*c){SELF(KartCrash)->DoBombCrashCrl();}
static void fn_802C9200(CPU*c){SELF(KartCrash)->DotornadeCrashCrl();}
static void fn_802C98A0(CPU*c){SELF(KartCrash)->DoSpinCrashCrl();}
static void fn_802C9B84(CPU*c){SELF(KartCrash)->DoHalfSpinCrashCrl();}
static void fn_802C9F9C(CPU*c){SELF(KartCrash)->DoFreezeCrashCrl();}
static void fn_802D50C4(CPU*c){SELF(KartPipe)->DoAfterPipeCrl();}
static void fn_802D5828(CPU*c){SELF(KartAnt)->DoAfterAntCrl();}
static void fn_802C5A14(CPU*c){R(3)=SELF(KartCheck)->CheckCrash();}
static void fn_802A9D68(CPU*);
static void fn_802A5978(CPU*);
static void fn_802A5B0C(CPU*);
static void fn_802A5CA8(CPU*);
static void fn_802A675C(CPU*);
static void fn_802A6E00(CPU*);
static void fn_802A6388(CPU*);
static void fn_802A26FC(CPU*);
static void fn_802A2AA8(CPU*);
static void fn_802A2D20(CPU*);
static void fn_802A2DAC(CPU*);
static void fn_802A2E38(CPU*);
static void fn_800A9740(CPU*);
static void fn_800AA504(CPU*);
static void fn_802A2270(CPU*);
static void fn_802A272C(CPU*);
static void fn_802A2964(CPU*);
static void fn_800AA0A0(CPU*);
static void fn_800AA4A0(CPU*);
static const uint32_t table_8036bd74[19]={0x802aa450u,0x802a9dfcu,0x802a9f9cu,0x802a9f9cu,0x802aa06cu,0x802aa004u,0x802aa0d4u,0x802a9eccu,0x802aa1a4u,0x802aa234u,0x802aa450u,0x802aa450u,0x802aa2a0u,0x802aa13cu,0x802aa3e4u,0x802a9f34u,0x802aa30cu,0x802aa378u,0x802a9e64u};
static void fn_802A9D68(CPU* c) {
// Sole caller owns a zeroed register file and observes only the return
// code. Keep SP and the live vector at SP+8. No nested frame reaches the
// retired save area at SP+36..103, whose contents never escape.
c->r[1]-=96;
c->r[5] = LD32(c->r[3]);
c->r[29] = c->r[3];
c->r[4] = LD32((c->r[5] + (uint32_t)1400));
c->r[30] = c->r[5];
c->r[0] = c->r[4] & 0x4u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A9DD0; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[3] = 0x2u;
{ uint32_t ea = (c->r[5] + (uint32_t)744); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)608); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)612); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)616); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)716); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)720); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)724); STF32(ea, c->f[0].d); } 
goto L_802AAC50;
L_802A9DD0:
c->r[0] = c->r[4] & 0xFFFFFDFFu;
ST32((c->r[5] + (uint32_t)1400), c->r[0]); 
c->r[0] = LD32((c->r[5] + (uint32_t)1412));
// ddStateDispatch133: dispatch on the state id itself. Preserve live
// register inputs on all special-state branches, including CR0 and r4.
c->cr[0]=CMPU(c->r[0],18u);
if(c->r[0]>18u)goto L_802AA450;
c->r[4]=p32(table_8036bd74);
switch(c->r[0]){
case 0: c->r[0]=0x802aa450u; goto L_802AA450;
case 1: c->r[0]=0x802a9dfcu; goto L_802A9DFC;
case 2: c->r[0]=0x802a9f9cu; goto L_802A9F9C;
case 3: c->r[0]=0x802a9f9cu; goto L_802A9F9C;
case 4: c->r[0]=0x802aa06cu; goto L_802AA06C;
case 5: c->r[0]=0x802aa004u; goto L_802AA004;
case 6: c->r[0]=0x802aa0d4u; goto L_802AA0D4;
case 7: c->r[0]=0x802a9eccu; goto L_802A9ECC;
case 8: c->r[0]=0x802aa1a4u; goto L_802AA1A4;
case 9: c->r[0]=0x802aa234u; goto L_802AA234;
case 10: c->r[0]=0x802aa450u; goto L_802AA450;
case 11: c->r[0]=0x802aa450u; goto L_802AA450;
case 12: c->r[0]=0x802aa2a0u; goto L_802AA2A0;
case 13: c->r[0]=0x802aa13cu; goto L_802AA13C;
case 14: c->r[0]=0x802aa3e4u; goto L_802AA3E4;
case 15: c->r[0]=0x802a9f34u; goto L_802A9F34;
case 16: c->r[0]=0x802aa30cu; goto L_802AA30C;
case 17: c->r[0]=0x802aa378u; goto L_802AA378;
case 18: c->r[0]=0x802a9e64u; goto L_802A9E64;
default:goto L_802AA450;
}
L_802A9DFC:
c->r[3] = LD32((c->r[5] + (uint32_t)220));
c->lr = 0x802A9E04u; fn_802C98A0(c);
c->r[3] = c->r[29];
c->lr = 0x802A9E0Cu; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802A9E14u; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[30].d + c->f[29].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A9E48u; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[30].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[29].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A9E5Cu; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
goto L_802AAC40;
L_802A9E64:
c->r[3] = LD32((c->r[5] + (uint32_t)220));
c->lr = 0x802A9E6Cu; fn_802C9F9C(c);
c->r[3] = c->r[29];
c->lr = 0x802A9E74u; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802A9E7Cu; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A9EB0u; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A9EC4u; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
goto L_802AAC40;
L_802A9ECC:
c->r[3] = LD32((c->r[5] + (uint32_t)220));
c->lr = 0x802A9ED4u; fn_802C9B84(c);
c->r[3] = c->r[29];
c->lr = 0x802A9EDCu; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802A9EE4u; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A9F18u; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A9F2Cu; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
goto L_802AAC40;
L_802A9F34:
c->r[3] = LD32((c->r[5] + (uint32_t)220));
c->lr = 0x802A9F3Cu; fn_802C9200(c);
c->r[3] = c->r[29];
c->lr = 0x802A9F44u; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802A9F4Cu; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A9F80u; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A9F94u; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
goto L_802AAC40;
L_802A9F9C:
c->r[3] = LD32((c->r[30] + (uint32_t)220));
c->lr = 0x802A9FA4u; fn_802C897C(c);
c->r[3] = c->r[29];
c->lr = 0x802A9FACu; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802A9FB4u; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A9FE8u; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A9FFCu; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
goto L_802AAC40;
L_802AA004:
c->r[3] = LD32((c->r[5] + (uint32_t)220));
c->lr = 0x802AA00Cu; fn_802C8AF0(c);
c->r[3] = c->r[29];
c->lr = 0x802AA014u; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802AA01Cu; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA050u; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA064u; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
goto L_802AAC40;
L_802AA06C:
c->r[3] = LD32((c->r[5] + (uint32_t)192));
c->lr = 0x802AA074u; fn_802C5778(c);
c->r[3] = c->r[29];
c->lr = 0x802AA07Cu; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802AA084u; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA0B8u; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA0CCu; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
goto L_802AAC40;
L_802AA0D4:
c->r[3] = LD32((c->r[5] + (uint32_t)220));
c->lr = 0x802AA0DCu; fn_802C8E00(c);
c->r[3] = c->r[29];
c->lr = 0x802AA0E4u; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802AA0ECu; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA120u; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA134u; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
goto L_802AAC40;
L_802AA13C:
c->r[3] = LD32((c->r[5] + (uint32_t)192));
c->lr = 0x802AA144u; fn_802C55C4(c);
c->r[3] = c->r[29];
c->lr = 0x802AA14Cu; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802AA154u; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA188u; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA19Cu; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
goto L_802AAC40;
L_802AA1A4:
c->lr = 0x802AA1A8u; fn_802A5978(c);
c->r[3] = c->r[29];
c->lr = 0x802AA1B0u; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802AA1B8u; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA1ECu; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA200u; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
c->r[3] = 0x10u;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[30] + (uint32_t)1396));
c->r[5] = LD32((c->r[30] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802AAC40; }
c->r[3] = 0x3u;
goto L_802AAC50;
L_802AA234:
c->r[3] = LD32((c->r[5] + (uint32_t)180));
c->lr = 0x802AA23Cu; fn_802C071C(c);
c->r[3] = c->r[29];
c->lr = 0x802AA244u; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802AA24Cu; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA280u; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA294u; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
c->r[3] = 0x0u;
goto L_802AAC50;
L_802AA2A0:
c->r[3] = LD32((c->r[5] + (uint32_t)184));
c->lr = 0x802AA2A8u; fn_802C2AA8(c);
c->r[3] = c->r[29];
c->lr = 0x802AA2B0u; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802AA2B8u; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA2ECu; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA300u; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
c->r[3] = 0x0u;
goto L_802AAC50;
L_802AA30C:
c->r[3] = LD32((c->r[5] + (uint32_t)228));
c->lr = 0x802AA314u; fn_802D50C4(c);
c->r[3] = c->r[29];
c->lr = 0x802AA31Cu; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802AA324u; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA358u; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA36Cu; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
c->r[3] = 0x0u;
goto L_802AAC50;
L_802AA378:
c->r[3] = LD32((c->r[5] + (uint32_t)232));
c->lr = 0x802AA380u; fn_802D5828(c);
c->r[3] = c->r[29];
c->lr = 0x802AA388u; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802AA390u; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA3C4u; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA3D8u; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
c->r[3] = 0x0u;
goto L_802AAC50;
L_802AA3E4:
c->r[3] = LD32((c->r[5] + (uint32_t)188));
c->lr = 0x802AA3ECu; fn_802C3624(c);
c->r[3] = c->r[29];
c->lr = 0x802AA3F4u; fn_802A7154(c);
c->r[3] = c->r[29];
c->lr = 0x802AA3FCu; fn_802A77D0(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA430u; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AA444u; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
c->r[3] = 0x0u;
goto L_802AAC50;
L_802AA450:
c->r[3] = LD32(c->r[29]);
c->r[9] = LD32((c->r[3] + (uint32_t)1400));
c->r[0] = c->r[9] & 0x8u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802AA578; }
c->r[7] = LD32((c->r[3] + (uint32_t)1396));
c->r[6] = 0x0u;
c->r[8] = LD32((c->r[3] + (uint32_t)1392));
c->r[0] = 0x420u;
c->r[5] = c->r[7] & c->r[6];
c->r[0] = c->r[8] & c->r[0];
c->r[4] = c->r[0] ^ c->r[6];
c->r[0] = c->r[5] ^ c->r[6];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802AA4A0; }
c->r[4] = 0x8000000u;
c->r[0] = c->r[5] ^ c->r[6];
c->r[4] = c->r[8] & c->r[4];
c->r[4] = c->r[4] ^ c->r[6];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AA520; }
L_802AA4A0:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)1144); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(2))) { goto L_802AA578; }
c->r[0] = LD32((c->r[3] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802AA578; }
c->f[1].d = 0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)968); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802AA4D4; }
c->r[0] = c->r[9] & 0x200u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802AA578; }
L_802AA4D4:
c->r[0] = 0x3u;
c->r[5] = 0x0u;
c->r[4] = c->r[8] & c->r[0];
c->r[0] = c->r[7] & c->r[5];
c->r[4] = c->r[4] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AA50C; }
c->f[2].d = c->ps1[2] = 0x1.1dcf380000000p-4;
{ uint32_t ea = (c->r[3] + (uint32_t)896); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)744); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802AA520;
L_802AA50C:
c->f[2].d = c->ps1[2] = 0x1.1dcf380000000p-4;
{ uint32_t ea = (c->r[3] + (uint32_t)896); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)744); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)744); STF32(ea, c->f[0].d); } 
L_802AA520:
c->r[4] = LD32((c->r[3] + (uint32_t)1396));
c->r[6] = 0x0u;
c->r[7] = LD32((c->r[3] + (uint32_t)1392));
c->r[0] = 0x20000000u;
c->r[5] = c->r[4] & c->r[6];
c->r[0] = c->r[7] & c->r[0];
c->r[4] = c->r[0] ^ c->r[6];
c->r[0] = c->r[5] ^ c->r[6];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AA578; }
c->r[4] = 0x14000000u;
c->r[0] = c->r[5] ^ c->r[6];
c->r[4] = c->r[4] + (uint32_t)1024;
c->r[4] = c->r[7] & c->r[4];
c->r[4] = c->r[4] ^ c->r[6];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802AA578; }
c->r[0] = LD32((c->r[3] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(0))) { goto L_802AA578; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)744); STF32(ea, c->f[0].d); } 
L_802AA578:
c->r[3] = c->r[30];
c->r[4] = 0x22u;
c->lr = 0x802AA584u; fn_80298648(c);
c->r[3] = LD32((c->r[30] + (uint32_t)200));
c->lr = 0x802AA58Cu; fn_802C5A14(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802AA8A0; }
c->r[5] = LD32(c->r[29]);
c->r[3] = 0x3u;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[5] + (uint32_t)1396));
c->r[6] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802AA5D8; }
{ uint32_t ea = (c->r[5] + (uint32_t)1112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802AA5D8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[5] + (uint32_t)1240); STF32(ea, c->f[0].d); } 
L_802AA5D8:
c->r[7] = LD32((c->r[5] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[8] = LD32((c->r[5] + (uint32_t)1392));
c->r[3] = 0x300u;
c->r[0] = c->r[7] & c->r[4];
c->r[3] = c->r[8] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AA624; }
c->r[0] = LD32((c->r[5] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802AA624; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[5] + (uint32_t)1240;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-4;
c->lr = 0x802AA620u; fn_802A272C(c);
goto L_802AA708;
L_802AA624:
c->r[0] = 0x2u;
c->r[6] = 0x0u;
c->r[0] = c->r[8] & c->r[0];
c->r[4] = c->r[7] & c->r[6];
c->r[3] = c->r[0] ^ c->r[6];
c->r[0] = c->r[4] ^ c->r[6];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AA690; }
c->r[0] = LD32((c->r[5] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((CRB(0))) { goto L_802AA670; }
{ uint32_t ea = (c->r[5] + (uint32_t)1220); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[5] + (uint32_t)1240;
{ uint32_t ea = (c->r[5] + (uint32_t)956); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)952); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802AA66Cu; fn_802A272C(c);
goto L_802AA708;
L_802AA670:
{ uint32_t ea = (c->r[5] + (uint32_t)1220); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[5] + (uint32_t)1240;
{ uint32_t ea = (c->r[5] + (uint32_t)964); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)960); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802AA68Cu; fn_802A272C(c);
goto L_802AA708;
L_802AA690:
c->r[3] = 0x1u;
c->r[0] = c->r[4] ^ c->r[6];
c->r[3] = c->r[8] & c->r[3];
c->r[3] = c->r[3] ^ c->r[6];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AA6F4; }
c->r[0] = LD32((c->r[5] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((CRB(0))) { goto L_802AA6D4; }
{ uint32_t ea = (c->r[5] + (uint32_t)1220); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[5] + (uint32_t)1240;
{ uint32_t ea = (c->r[5] + (uint32_t)956); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)952); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802AA6D0u; fn_802A272C(c);
goto L_802AA708;
L_802AA6D4:
{ uint32_t ea = (c->r[5] + (uint32_t)1220); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[5] + (uint32_t)1240;
{ uint32_t ea = (c->r[5] + (uint32_t)964); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)960); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802AA6F0u; fn_802A272C(c);
goto L_802AA708;
L_802AA6F4:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[5] + (uint32_t)1240;
{ uint32_t ea = (c->r[5] + (uint32_t)1236); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d = c->ps1[2] = 0x1.8000000000000p-1;
c->lr = 0x802AA708u; fn_802A272C(c);
L_802AA708:
c->r[3] = c->r[29];
c->lr = 0x802AA710u; fn_802A5CA8(c);
c->r[3] = c->r[30];
c->r[4] = 0x23u;
c->lr = 0x802AA71Cu; fn_80298648(c);
c->r[3] = c->r[29];
c->lr = 0x802AA724u; fn_802A6E00(c);
c->r[3] = c->r[30];
c->r[4] = 0x24u;
c->lr = 0x802AA730u; fn_80298648(c);
c->r[31] = LD32(c->r[29]);
c->r[3] = c->r[29];
c->lr = 0x802AA73Cu; fn_802A5B0C(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x300u;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AA834; }
{ uint32_t ea = (c->r[31] + (uint32_t)740); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.3333340000000p-1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_802AA828; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[3] = 0x200u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AA7E8; }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->f[0].d = c->ps1[0] = 0x1.6542e60000000p-2;
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[1].d); } 
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[31] + (uint32_t)1124); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802AA88C; }
c->f[2].d = c->ps1[2] = 0x1.920c4a0000000p+1;
{ uint32_t ea = (c->r[31] + (uint32_t)1216); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)740); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[0].d); } 
goto L_802AA83C;
L_802AA7E8:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->f[0].d = c->ps1[0] = 0x1.0bf22c0000000p-2;
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1124); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((CRB(2))) { goto L_802AA88C; }
c->f[2].d = c->ps1[2] = 0x1.920c4a0000000p+1;
{ uint32_t ea = (c->r[31] + (uint32_t)1216); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)740); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[0].d); } 
goto L_802AA83C;
L_802AA828:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)1216); STF32(ea, c->f[0].d); } 
goto L_802AA83C;
L_802AA834:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)1216); STF32(ea, c->f[0].d); } 
L_802AA83C:
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x100000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802AA88C; }
{ uint32_t ea = (c->r[31] + (uint32_t)740); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.6542e60000000p-3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802AA87C; }
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[0].d); } 
goto L_802AA88C;
L_802AA87C:
c->f[0].d = c->ps1[0] = -0x1.6542e60000000p-3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802AA88C; }
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[0].d); } 
L_802AA88C:
c->r[3] = c->r[29];
c->lr = 0x802AA894u; fn_802A675C(c);
c->r[3] = c->r[30];
c->r[4] = 0x25u;
c->lr = 0x802AA8A0u; fn_80298648(c);
L_802AA8A0:
c->r[3] = c->r[29];
c->lr = 0x802AA8A8u; fn_802A77D0(c);
c->r[3] = c->r[30];
c->r[4] = 0x26u;
c->lr = 0x802AA8B4u; fn_80298648(c);
c->r[3] = c->r[29];
c->lr = 0x802AA8BCu; fn_802A7154(c);
c->r[3] = c->r[30];
c->r[4] = 0x27u;
c->lr = 0x802AA8C8u; fn_80298648(c);
c->r[31] = LD32(c->r[29]);
c->r[3] = 0x500000u;
c->r[5] = c->r[3] + (uint32_t)7;
c->r[0] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[3] = 0x1u;
c->r[6] = LD32((c->r[31] + (uint32_t)1392));
c->r[4] = c->r[4] & c->r[3];
c->r[3] = c->r[6] & c->r[5];
c->r[3] = c->r[3] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802AA954; }
c->r[0] = LD32((c->r[31] + (uint32_t)1400));
c->f[31].d = c->ps1[31] = 0x1.cccccc0000000p-1;
c->r[0] = c->r[0] & 0x8u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AA914; }
c->f[31].d = c->ps1[31] = 0x1.47ae140000000p-7;
goto L_802AA91C;
L_802AA914:
c->f[0].d = c->ps1[0] = 0x1.a36e2e0000000p-14;
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
L_802AA91C:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[31] + (uint32_t)608;
c->r[6] = c->r[31] + (uint32_t)272;
c->lr = 0x802AA930u; fn_802A2964(c);
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->r[3] = c->r[31] + (uint32_t)272;
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)8;
{ double v = (double)(float)(c->f[0].d - c->f[31].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[5] = c->r[31] + (uint32_t)608;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->lr = 0x802AA954u; fn_800AA0A0(c);
L_802AA954:
c->r[3] = c->r[30];
c->r[4] = 0x28u;
c->lr = 0x802AA960u; fn_80298648(c);
c->r[31] = LD32(c->r[29]);
c->r[3] = LD32((c->r[31] + (uint32_t)200));
c->lr = 0x802AA96Cu; fn_802C5A14(c);
c->r[0] = c->r[3] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((CRB(2))) { goto L_802AAA1C; }
c->r[3] = LD32((c->r[31] + (uint32_t)12));
c->r[4] = LD32((c->r[31] + (uint32_t)4));
c->r[0] = LD32((c->r[3] + (uint32_t)292));
c->r[3] = LD32((c->r[31] + (uint32_t)8));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
c->r[5] = LD32((c->r[31] + (uint32_t)16));
if ((!CRB(2))) { goto L_802AA9A0; }
c->r[0] = LD32((c->r[5] + (uint32_t)292));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AA9B8; }
L_802AA9A0:
c->r[0] = LD32((c->r[4] + (uint32_t)292));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802AA9B8; }
c->r[0] = LD32((c->r[3] + (uint32_t)292));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AA9EC; }
L_802AA9B8:
{ uint32_t ea = (c->r[31] + (uint32_t)708); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.6542e60000000p-3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802AA9D0; }
{ uint32_t ea = (c->r[31] + (uint32_t)708); STF32(ea, c->f[0].d); } 
L_802AA9D0:
{ uint32_t ea = (c->r[31] + (uint32_t)708); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = -0x1.6542e60000000p-3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802AAA1C; }
{ uint32_t ea = (c->r[31] + (uint32_t)708); STF32(ea, c->f[0].d); } 
goto L_802AAA1C;
L_802AA9EC:
{ uint32_t ea = (c->r[31] + (uint32_t)708); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.d070760000000p-3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802AAA04; }
{ uint32_t ea = (c->r[31] + (uint32_t)708); STF32(ea, c->f[0].d); } 
L_802AAA04:
{ uint32_t ea = (c->r[31] + (uint32_t)708); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = -0x1.d070760000000p-3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802AAA1C; }
{ uint32_t ea = (c->r[31] + (uint32_t)708); STF32(ea, c->f[0].d); } 
L_802AAA1C:
c->r[3] = c->r[30];
c->r[4] = 0x29u;
c->lr = 0x802AAA28u; fn_80298648(c);
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AAA5Cu; fn_802A2270(c);
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AAA70u; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
c->r[3] = c->r[30];
c->r[4] = 0x2Au;
c->lr = 0x802AAA80u; fn_80298648(c);
c->r[3] = LD32((c->r[30] + (uint32_t)1400));
c->r[0] = c->r[3] & 0x400u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AAAAC; }
c->r[0] = c->r[3] | 0x200u;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
ST32((c->r[30] + (uint32_t)1400), c->r[0]); 
c->r[3] = 0x2u;
{ uint32_t ea = (c->r[30] + (uint32_t)628); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)624); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)620); STF32(ea, c->f[0].d); } 
goto L_802AAC50;
L_802AAAAC:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)668); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802AAAD4; }
{ uint32_t ea = (c->r[30] + (uint32_t)672); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802AAAD4; }
{ uint32_t ea = (c->r[30] + (uint32_t)676); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(2))) { goto L_802AAADC; }
L_802AAAD4:
c->r[3] = 0x0u;
goto L_802AAC50;
L_802AAADC:
{ uint32_t ea = (c->r[30] + (uint32_t)644); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802AAB00; }
{ uint32_t ea = (c->r[30] + (uint32_t)648); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802AAB00; }
{ uint32_t ea = (c->r[30] + (uint32_t)652); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(2))) { goto L_802AAB08; }
L_802AAB00:
c->r[3] = 0x0u;
goto L_802AAC50;
L_802AAB08:
c->r[0] = LD32((c->r[30] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((CRB(0))) { goto L_802AAB58; }
{ uint32_t ea = (c->r[30] + (uint32_t)968); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((CRB(1))) { goto L_802AAB58; }
{ uint32_t ea = (c->r[30] + (uint32_t)1236); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802AAB58; }
c->r[3] = 0x2100000u;
c->r[5] = LD32((c->r[30] + (uint32_t)1396));
c->r[6] = LD32((c->r[30] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)16;
c->r[4] = 0x0u;
c->r[3] = c->r[6] & c->r[0];
c->r[0] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AAB60; }
L_802AAB58:
c->r[3] = 0x0u;
goto L_802AAC50;
L_802AAB60:
c->r[3] = c->r[30] + (uint32_t)740;
c->lr = 0x802AAB68u; fn_800AA4A0(c);
c->f[0].d = c->ps1[0] = 0x1.65431c0000000p-4;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802AAB7C; }
c->r[3] = 0x0u;
goto L_802AAC50;
L_802AAB7C:
c->r[3] = c->r[30] + (uint32_t)44;
c->lr = 0x802AAB84u; fn_8018078C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802AAB98; }
c->r[0] = LD32((c->r[30] + (uint32_t)1420));
c->cr[0] = CMPU(c->r[0], 0x7u);
if ((!CRB(2))) { goto L_802AABA0; }
L_802AAB98:
c->r[3] = 0x0u;
goto L_802AAC50;
L_802AABA0:
c->r[3] = c->r[30];
c->r[4] = 0x2Bu;
c->lr = 0x802AABACu; fn_80298648(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[30] + (uint32_t)1459));
c->lr = 0x802AABB8u; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.c000000000000p+2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802AAC40; }
c->r[3] = LD32((c->r[30] + (uint32_t)200));
c->lr = 0x802AABCCu; fn_802C5A14(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802AAC40; }
{ uint32_t ea = (c->r[30] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.acb6e20000000p-5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802AABF8; }
c->f[0].d = c->ps1[0] = -0x1.acb6e20000000p-5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802AABF8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)744); STF32(ea, c->f[0].d); } 
L_802AABF8:
{ uint32_t ea = (c->r[30] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802AAC1C; }
c->r[0] = LD32((c->r[30] + (uint32_t)1400));
c->r[3] = 0x3u;
c->r[0] = c->r[0] | 0x200u;
ST32((c->r[30] + (uint32_t)1400), c->r[0]); 
goto L_802AAC50;
L_802AAC1C:
c->r[0] = LD32((c->r[30] + (uint32_t)1400));
c->r[3] = 0x2u;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[0] = c->r[0] | 0x200u;
ST32((c->r[30] + (uint32_t)1400), c->r[0]); 
{ uint32_t ea = (c->r[30] + (uint32_t)628); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)624); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)620); STF32(ea, c->f[0].d); } 
goto L_802AAC50;
L_802AAC40:
c->r[3] = c->r[30];
c->r[4] = 0x2Cu;
c->lr = 0x802AAC4Cu; fn_80298648(c);
c->r[3] = 0x0u;
L_802AAC50:
RET();
}
static void fn_802A5978(CPU* c) {
c->r[9] = LD32(c->r[3]);
c->r[0] = LD32((c->r[9] + (uint32_t)1416));
c->r[5] = LD32((c->r[9] + (uint32_t)4));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
c->r[6] = LD32((c->r[9] + (uint32_t)8));
c->r[7] = LD32((c->r[9] + (uint32_t)12));
c->r[8] = LD32((c->r[9] + (uint32_t)16));
if ((CRB(2))) { goto L_802A5A34; }
if ((!CRB(0))) { goto L_802A59A8; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_802A59B4; }
RET();
L_802A59A8:
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) RET();
goto L_802A5AB4;
L_802A59B4:
c->f[2].d = c->ps1[2] = 0x0.0p+0;
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+2;
{ uint32_t ea = (c->r[9] + (uint32_t)608); STF32(ea, c->f[2].d); } 
c->f[1].d = c->ps1[1] = 0x1.1dcf1e0000000p-5;
{ uint32_t ea = (c->r[9] + (uint32_t)616); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[9] + (uint32_t)968); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[9] + (uint32_t)748); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[9] + (uint32_t)744); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[9] + (uint32_t)740); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)268); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)268); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)268); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)268); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[7] + (uint32_t)268); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[7] + (uint32_t)268); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[8] + (uint32_t)268); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[8] + (uint32_t)268); STF32(ea, c->f[0].d); } 
c->r[3] = LD16((c->r[9] + (uint32_t)1428));
c->r[0] = c->r[3] + (uint32_t)1;
ST16((c->r[9] + (uint32_t)1428), c->r[0]); 
c->r[0] = LD16((c->r[9] + (uint32_t)1428));
c->cr[0] = CMPU(c->r[0], 0x3Cu);
if ((!CRB(2))) RET();
c->r[3] = 0x1u;
c->r[0] = 0x0u;
ST32((c->r[9] + (uint32_t)1416), c->r[3]); 
ST16((c->r[9] + (uint32_t)1428), c->r[0]); 
RET();
L_802A5A34:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+2;
{ uint32_t ea = (c->r[9] + (uint32_t)608); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[9] + (uint32_t)616); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[9] + (uint32_t)968); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[9] + (uint32_t)748); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[9] + (uint32_t)744); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[9] + (uint32_t)740); STF32(ea, c->f[1].d); } 
c->r[3] = LD16((c->r[9] + (uint32_t)1428));
c->r[0] = c->r[3] + (uint32_t)1;
ST16((c->r[9] + (uint32_t)1428), c->r[0]); 
c->r[0] = LD16((c->r[9] + (uint32_t)1428));
c->cr[0] = CMPU(c->r[0], 0x28u);
if ((!CRB(2))) { goto L_802A5A7C; }
c->r[3] = 0x2u;
c->r[0] = 0x0u;
ST32((c->r[9] + (uint32_t)1416), c->r[3]); 
ST16((c->r[9] + (uint32_t)1428), c->r[0]); 
L_802A5A7C:
{ uint32_t ea = (c->r[5] + (uint32_t)268); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[1].d = c->ps1[1] = 0x1.1dcf1e0000000p-5;
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)268); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)268); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)268); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[7] + (uint32_t)268); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[7] + (uint32_t)268); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[8] + (uint32_t)268); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[8] + (uint32_t)268); STF32(ea, c->f[0].d); } 
RET();
L_802A5AB4:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[3] = 0xFFFFF7FFu;
c->r[4] = 0xFFFFFFFFu;
c->r[0] = 0x0u;
{ uint32_t ea = (c->r[9] + (uint32_t)968); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)268); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)268); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[7] + (uint32_t)268); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[8] + (uint32_t)268); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[7] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[8] + (uint32_t)272); STF32(ea, c->f[0].d); } 
c->r[6] = LD32((c->r[9] + (uint32_t)1392));
c->r[5] = LD32((c->r[9] + (uint32_t)1396));
c->r[3] = c->r[6] & c->r[3];
ST32((c->r[9] + (uint32_t)1392), c->r[3]); 
c->r[3] = c->r[5] & c->r[4];
ST32((c->r[9] + (uint32_t)1396), c->r[3]); 
ST32((c->r[9] + (uint32_t)1412), c->r[0]); 
ST32((c->r[9] + (uint32_t)1416), c->r[0]); 
RET();
}
static void fn_802A5B0C(CPU* c) {
c->r[3] = LD32(c->r[3]);
c->r[0] = 0x8u;
c->r[5] = 0x0u;
c->f[2].d = c->ps1[2] = 0x1.41891c0000000p-4;
c->r[7] = LD32((c->r[3] + (uint32_t)1396));
c->r[8] = LD32((c->r[3] + (uint32_t)1392));
c->r[6] = c->r[7] & c->r[5];
c->r[0] = c->r[8] & c->r[0];
c->r[4] = c->r[0] ^ c->r[5];
c->r[0] = c->r[6] ^ c->r[5];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A5B44; }
c->f[2].d = c->ps1[2] = 0x1.d070760000000p-3;
goto L_802A5C64;
L_802A5B44:
c->r[4] = 0x2u;
c->r[0] = c->r[6] ^ c->r[5];
c->r[9] = c->r[8] & c->r[4];
c->r[4] = c->r[9] ^ c->r[5];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A5B78; }
{ uint32_t ea = (c->r[3] + (uint32_t)896); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A5B78; }
c->f[2].d = c->ps1[2] = 0x1.6542e60000000p-3;
goto L_802A5C64;
L_802A5B78:
c->r[5] = 0x0u;
c->r[4] = c->r[9] ^ c->r[5];
c->r[0] = c->r[6] ^ c->r[5];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A5B94; }
c->f[2].d = c->ps1[2] = 0x1.1dcf1e0000000p-6;
goto L_802A5C64;
L_802A5B94:
c->r[0] = 0x1u;
c->r[6] = c->r[7] & c->r[5];
c->r[9] = c->r[8] & c->r[0];
c->r[4] = c->r[9] ^ c->r[5];
c->r[0] = c->r[6] ^ c->r[5];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A5BCC; }
{ uint32_t ea = (c->r[3] + (uint32_t)896); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = -0x1.99999a0000000p-2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A5BCC; }
c->f[2].d = c->ps1[2] = 0x1.6542e60000000p-3;
goto L_802A5C64;
L_802A5BCC:
c->r[5] = 0x0u;
c->r[4] = c->r[9] ^ c->r[5];
c->r[0] = c->r[6] ^ c->r[5];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A5BE8; }
c->f[2].d = c->ps1[2] = 0x1.1dcf1e0000000p-6;
goto L_802A5C64;
L_802A5BE8:
c->r[0] = 0x3u;
c->r[6] = c->r[7] & c->r[5];
c->r[7] = c->r[8] & c->r[0];
c->r[4] = c->r[7] ^ c->r[5];
c->r[0] = c->r[6] ^ c->r[5];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A5C2C; }
{ uint32_t ea = (c->r[3] + (uint32_t)896); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-4;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A5C2C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A5C2C; }
c->f[2].d = c->ps1[2] = 0x1.6dd5e80000000p-13;
goto L_802A5C64;
L_802A5C2C:
c->r[0] = 0x0u;
c->r[4] = c->r[7] ^ c->r[0];
c->r[0] = c->r[6] ^ c->r[0];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A5C64; }
{ uint32_t ea = (c->r[3] + (uint32_t)896); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = -0x1.99999a0000000p-4;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A5C64; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A5C64; }
c->f[2].d = c->ps1[2] = 0x1.6dd5e80000000p-13;
L_802A5C64:
{ uint32_t ea = (c->r[3] + (uint32_t)744); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
if ((!CRB(1))) { goto L_802A5C78; }
{ uint32_t ea = (c->r[3] + (uint32_t)744); STF32(ea, c->f[2].d); } 
goto L_802A5C88;
L_802A5C78:
c->f[1].u = c->f[2].u ^ 0x8000000000000000ull;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(0))) { goto L_802A5C88; }
{ uint32_t ea = (c->r[3] + (uint32_t)744); STF32(ea, c->f[1].d); } 
L_802A5C88:
{ uint32_t ea = (c->r[3] + (uint32_t)1112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) RET();
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)744); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802A5CA8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 31, 0, 0); } 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = LD32(c->r[3]);
c->r[3] = 0x3u;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A5DA0; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A5D08; }
c->f[1].d = c->ps1[1] = 0x1.1dcf380000000p-4;
{ uint32_t ea = (c->r[31] + (uint32_t)1168); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
L_802A5D08:
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x1u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A5D3C; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
L_802A5D3C:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A5D64; }
c->f[2].d = c->ps1[2] = 0x1.c94b620000000p-10;
{ uint32_t ea = (c->r[31] + (uint32_t)912); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1276); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
L_802A5D64:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A5FBC; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A5D7Cu; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A5FBC; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.3333340000000p+0;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A5FBC;
L_802A5DA0:
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A5DACu; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A5FBC; }
{ uint32_t ea = (c->r[31] + (uint32_t)1156); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[3] = 0x4000u;
c->f[0].d = 0x1.3333333333333p-4;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
{ double v = c->f[3].d * c->f[0].d; c->f[3].d = v;  }
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
if ((CRB(2))) { goto L_802A5E14; }
{ uint32_t ea = (c->r[31] + (uint32_t)1168); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[3].d = c->ps1[3] = 0x1.99999a0000000p-4;
c->f[2].u = c->f[0].u ^ 0x8000000000000000ull;
c->r[3]=p32(GetKartCtrl());
c->f[4].u = c->f[3].u;
{ uint32_t ea = (c->r[31] + (uint32_t)1172); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->lr = 0x802A5E0Cu; fn_802A26FC(c);
{ uint32_t ea = (c->r[31] + (uint32_t)1172); STF32(ea, c->f[1].d); } 
goto L_802A5E30;
L_802A5E14:
{ uint32_t ea = (c->r[31] + (uint32_t)1168); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[4].u = c->f[3].u;
c->r[3]=p32(GetKartCtrl());
c->f[2].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[31] + (uint32_t)1172); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->lr = 0x802A5E2Cu; fn_802A26FC(c);
{ uint32_t ea = (c->r[31] + (uint32_t)1172); STF32(ea, c->f[1].d); } 
L_802A5E30:
c->r[5] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[6] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x4000u;
c->r[0] = c->r[5] & c->r[4];
c->f[31].d = c->ps1[31] = 0x1.88fc940000000p-3;
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A5E60; }
c->f[31].d = c->ps1[31] = 0x1.6542e60000000p-2;
L_802A5E60:
c->r[0] = 0x8u;
c->r[4] = 0x0u;
c->r[3] = c->r[6] & c->r[0];
c->r[0] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A5E94; }
c->f[1].d = c->ps1[1] = 0x1.d070760000000p-3;
{ uint32_t ea = (c->r[31] + (uint32_t)1172); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A5EFC;
L_802A5E94:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A5EFC; }
c->f[1].d = c->ps1[1] = 0x1.65431c0000000p-4;
{ uint32_t ea = (c->r[31] + (uint32_t)1172); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A5EBCu; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A5EE4; }
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-4;
{ uint32_t ea = (c->r[31] + (uint32_t)1172); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A5EFC;
L_802A5EE4:
{ uint32_t ea = (c->r[31] + (uint32_t)1172); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d = c->ps1[2] = 0x1.3333340000000p-3;
{ double v = (double)(float)(c->f[0].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
L_802A5EFC:
{ uint32_t ea = (c->r[31] + (uint32_t)896); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A5F14; }
c->f[0].d = c->ps1[0] = -0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
L_802A5F14:
c->f[2].d = c->ps1[2] = 0x1.cccccc0000000p-1;
c->cr[0] = FCMP(c->f[3].d, c->f[2].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A5F2C; }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p+0;
goto L_802A5FA4;
L_802A5F2C:
c->f[1].d = c->ps1[1] = 0x1.99999a0000000p-1;
c->cr[0] = FCMP(c->f[3].d, c->f[1].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A5F44; }
c->f[2].d = c->ps1[2] = 0x1.e666660000000p-1;
goto L_802A5FA4;
L_802A5F44:
c->f[0].d = c->ps1[0] = 0x1.3333340000000p-1;
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A5F58; }
goto L_802A5FA4;
L_802A5F58:
c->f[0].d = c->ps1[0] = 0x1.3333340000000p-2;
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A5F70; }
c->f[2].u = c->f[1].u;
goto L_802A5FA4;
L_802A5F70:
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-3;
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A5F88; }
c->f[2].d = c->ps1[2] = 0x1.6666660000000p-2;
goto L_802A5FA4;
L_802A5F88:
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-4;
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A5FA0; }
c->f[2].d = c->ps1[2] = 0x1.70a3d80000000p-3;
goto L_802A5FA4;
L_802A5FA0:
c->f[2].d = c->ps1[2] = 0x1.3333340000000p-3;
L_802A5FA4:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A5FBC; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
L_802A5FBC:
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x3u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A6004; }
c->f[3].d = c->ps1[3] = 0x1.1dcf1e0000000p-7;
c->r[3]=p32(GetKartCtrl());
c->f[4].u = c->f[3].u;
{ uint32_t ea = (c->r[31] + (uint32_t)1160); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d = c->ps1[2] = 0x1.c94b620000000p-10;
c->lr = 0x802A5FFCu; fn_802A26FC(c);
{ uint32_t ea = (c->r[31] + (uint32_t)1160); STF32(ea, c->f[1].d); } 
goto L_802A600C;
L_802A6004:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)1160); STF32(ea, c->f[0].d); } 
L_802A600C:
c->r[7] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = 0x0u;
c->r[8] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x3u;
c->r[4] = c->r[7] & c->r[0];
c->r[6] = c->r[8] & c->r[3];
c->r[3] = c->r[6] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A609C; }
{ uint32_t ea = (c->r[31] + (uint32_t)1296); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.389aaa0000000p+1;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(1))) { goto L_802A6050; }
c->r[0] = LD8((c->r[31] + (uint32_t)1475));
c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A609C; }
L_802A6050:
{ uint32_t ea = (c->r[31] + (uint32_t)896); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A6078; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A6078; }
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A621C;
L_802A6078:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A621C; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A621C; }
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A621C;
L_802A609C:
c->r[5] = 0x0u;
c->r[3] = c->r[6] ^ c->r[5];
c->r[0] = c->r[4] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A60FC; }
{ uint32_t ea = (c->r[31] + (uint32_t)896); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A60D8; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A60D8; }
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A621C;
L_802A60D8:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A621C; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A621C; }
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A621C;
L_802A60FC:
c->r[0] = 0x2u;
c->r[4] = c->r[7] & c->r[5];
c->r[0] = c->r[8] & c->r[0];
c->r[3] = c->r[0] ^ c->r[5];
c->r[0] = c->r[4] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A6190; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A6130; }
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
L_802A6130:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A6170; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A6148u; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A6170; }
c->f[2].d = c->ps1[2] = 0x1.8000000000000p+1;
{ uint32_t ea = (c->r[31] + (uint32_t)1160); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A621C;
L_802A6170:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A621C; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1160); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A621C;
L_802A6190:
c->r[3] = 0x1u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[8] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A621C; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A61C0; }
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
L_802A61C0:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A6200; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A61D8u; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A6200; }
c->f[2].d = c->ps1[2] = 0x1.8000000000000p+1;
{ uint32_t ea = (c->r[31] + (uint32_t)1160); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(-ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A621C;
L_802A6200:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A621C; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1160); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
L_802A621C:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A632C; }
c->r[3] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[6] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = 0x3u;
c->r[4] = c->r[3] & c->r[5];
c->r[0] = c->r[6] & c->r[0];
c->r[3] = c->r[0] ^ c->r[5];
c->r[0] = c->r[4] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A632C; }
c->r[3] = 0x2u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[6] & c->r[3];
{ uint32_t ea = (c->r[31] + (uint32_t)896); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A62C0; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802A628C; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.13f7ce0000000p-2;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A632C;
L_802A628C:
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A62AC; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1280); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A632C;
L_802A62AC:
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.8a3d700000000p-1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A632C;
L_802A62C0:
c->r[3] = 0x1u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A632C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802A62F8; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.13f7ce0000000p-2;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A632C;
L_802A62F8:
c->f[0].d = c->ps1[0] = -0x1.99999a0000000p-3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A631C; }
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1280); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
goto L_802A632C;
L_802A631C:
{ uint32_t ea = (c->r[31] + (uint32_t)744); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.8a3d700000000p-1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
L_802A632C:
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = 0x400u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x20000000u;
c->r[4] = c->r[4] & c->r[0];
c->r[0] = 0x0u;
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A636C; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_802A636C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
L_802A636C:
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_802A675C(CPU* c) {
// B177 no-op, match both comparisons including unordered.
    const uint32_t base177=LD32(c->r[3]);
    const float a177=LDF32(base177+(LD32(base177+1444)?1132:1124));
    if(a177 > -0x1.0bf24ep-1f && a177 < 0x1.0bf24ep-1f){
        c->cr[0]=FCMP(double(a177),0x1.0bf24ep-1);
        SET_CRB(2, CRB(1) | CRB(2));
        c->r[0]=c->lr;
        return;
    }
{ uint32_t ea = (c->r[1] + (uint32_t)-416); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)420), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)400); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)408); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)384); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)392); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)368); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)376); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)352); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)360); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)336); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)344); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)320); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)328); psq_store(c, ea, 26, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)304); ST64(ea, c->f[25].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_store(c, ea, 25, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)288); ST64(ea, c->f[24].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)296); psq_store(c, ea, 24, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)272); ST64(ea, c->f[23].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_store(c, ea, 23, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)256); ST64(ea, c->f[22].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_store(c, ea, 22, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)240); ST64(ea, c->f[21].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_store(c, ea, 21, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)224); ST64(ea, c->f[20].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_store(c, ea, 20, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)208); ST64(ea, c->f[19].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_store(c, ea, 19, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)192); ST64(ea, c->f[18].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_store(c, ea, 18, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[17].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 17, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[16].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 16, 0, 0); } 
ST32((c->r[1] + (uint32_t)156), c->r[31]); 
c->r[31] = LD32(c->r[3]);
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_802A6808; }
c->f[17].d = c->ps1[17] = 0x1.0bf24e0000000p-1;
{ uint32_t ea = (c->r[31] + (uint32_t)1124); double v = LDF32(ea); c->f[18].d = v; c->ps1[18] = v; }
goto L_802A6810;
L_802A6808:
{ uint32_t ea = (c->r[31] + (uint32_t)1132); double v = LDF32(ea); c->f[18].d = v; c->ps1[18] = v; }
c->f[17].d = c->ps1[17] = 0x1.0bf24e0000000p-1;
L_802A6810:
c->f[19].u = c->f[17].u ^ 0x8000000000000000ull;
c->cr[0] = FCMP(c->f[18].d, c->f[19].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A682C; }
c->cr[0] = FCMP(c->f[18].d, c->f[17].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A6D6C; }
L_802A682C:
c->r[3] = c->r[31] + (uint32_t)812;
c->r[4] = c->r[31] + (uint32_t)776;
c->r[5] = c->r[1] + (uint32_t)80;
c->lr = 0x802A683Cu; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[16].d = v; c->ps1[16] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[16].d, c->f[16].d, c->f[2].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[16], c->ps1[16], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A68C0; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A6884; }
c->f[30].u = c->f[4].u;
goto L_802A68A8;
L_802A6884:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddroadframe::ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802A68A8:
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 0, 1, 0); } 
L_802A68C0:
c->r[3] = c->r[1] + (uint32_t)80;
c->r[4] = c->r[31] + (uint32_t)812;
c->r[5] = c->r[1] + (uint32_t)68;
c->lr = 0x802A68D0u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[24].d = v; c->ps1[24] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[24].d, c->f[24].d, c->f[2].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[24], c->ps1[24], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A6954; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A6918; }
c->f[29].u = c->f[4].u;
goto L_802A693C;
L_802A6918:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddroadframe::ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_802A693C:
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
L_802A6954:
c->r[3] = c->r[1] + (uint32_t)68;
c->r[4] = c->r[1] + (uint32_t)80;
c->r[5] = c->r[1] + (uint32_t)56;
c->lr = 0x802A6964u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[23].d = v; c->ps1[23] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[23].d, c->f[23].d, c->f[2].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[23], c->ps1[23], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A69E8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A69AC; }
c->f[28].u = c->f[4].u;
goto L_802A69D0;
L_802A69AC:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddroadframe::ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[28].u = c->f[0].u;
L_802A69D0:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
L_802A69E8:
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)368); STF32(ea, c->f[1].d); } 
c->cr[0] = FCMP(c->f[18].d, c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)384); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)400); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)372); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)388); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)404); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)376); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)392); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)408); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)304); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)308); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)276); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)312); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)280); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
if ((!CRB(0))) { goto L_802A6A98; }
c->f[1].u = c->f[19].u;
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)92;
c->lr = 0x802A6A94u; fn_802A2D20(c);
goto L_802A6AA8;
L_802A6A98:
c->f[1].u = c->f[17].u;
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)92;
c->lr = 0x802A6AA8u; fn_802A2D20(c);
L_802A6AA8:
c->r[4] = c->r[1] + (uint32_t)92;
c->r[3]=p32(GetKartCtrl());
c->r[5] = c->r[4];
c->r[6] = c->r[31] + (uint32_t)368;
c->lr = 0x802A6ABCu; fn_802A2AA8(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)368;
c->r[5] = c->r[1] + (uint32_t)92;
c->lr = 0x802A6ACCu; fn_802A2E38(c);
{ uint32_t ea = (c->r[31] + (uint32_t)404); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
{ uint32_t ea = (c->r[31] + (uint32_t)388); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)372); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d = c->ps1[1] = 0x1.99999a0000000p-5;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 4, 1, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 5, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[4].d + c->f[2].d), v1 = (double)(float)(c->ps1[4] + c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[5].d + c->f[3].d), v1 = (double)(float)(c->ps1[5] + c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 3, 0, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 4, 1, 0); } 
{ double v0 = (double)(float)(c->f[5].d * c->f[5].d), v1 = (double)(float)(c->ps1[5] * c->ps1[5]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[22].d = v; c->ps1[22] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 2, 1, 0); } 
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[22].d, c->f[22].d, c->f[1].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[22], c->ps1[22], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 5, 0, 0); } 
{ double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A6BA0; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A6B64; }
c->f[27].u = c->f[4].u;
goto L_802A6B88;
L_802A6B64:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddroadframe::ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[27].u = c->f[0].u;
L_802A6B88:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802A6BA0:
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x802A6BB0u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[21].d = v; c->ps1[21] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[21].d, c->f[21].d, c->f[2].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[21], c->ps1[21], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A6C34; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A6BF8; }
c->f[26].u = c->f[4].u;
goto L_802A6C1C;
L_802A6BF8:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddroadframe::ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[26].u = c->f[0].u;
L_802A6C1C:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[26].d), v1 = (double)(float)(c->ps1[1] * c->f[26].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[26].d), v1 = (double)(float)(c->ps1[0] * c->f[26].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); } 
L_802A6C34:
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x802A6C44u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[20].d = v; c->ps1[20] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[20].d, c->f[20].d, c->f[2].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[20], c->ps1[20], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A6CC8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A6C8C; }
c->f[25].u = c->f[4].u;
goto L_802A6CB0;
L_802A6C8C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddroadframe::ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[25].u = c->f[0].u;
L_802A6CB0:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[25].d), v1 = (double)(float)(c->ps1[1] * c->f[25].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[25].d), v1 = (double)(float)(c->ps1[0] * c->f[25].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_802A6CC8:
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31] + (uint32_t)272;
c->r[4] = c->r[31] + (uint32_t)320;
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)304); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)276); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)308); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)280); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)312); STF32(ea, c->f[0].d); } 
c->lr = 0x802A6D1Cu; fn_800A9740(c);
{ uint32_t ea = (c->r[31] + (uint32_t)304); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)752); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)756); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)760); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)308); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)276); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)764); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)768); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)772); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)312); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)280); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)776); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)780); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)784); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[0].d); } 
L_802A6D6C:
{ uint32_t ea = (c->r[1] + (uint32_t)408); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)400); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)392); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)384); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)376); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)368); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)360); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)352); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)344); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)336); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)328); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)320); c->f[26].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_load(c, ea, 25, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)304); c->f[25].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)296); psq_load(c, ea, 24, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)288); c->f[24].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_load(c, ea, 23, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)272); c->f[23].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_load(c, ea, 22, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)256); c->f[22].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_load(c, ea, 21, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)240); c->f[21].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_load(c, ea, 20, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)224); c->f[20].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_load(c, ea, 19, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)208); c->f[19].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_load(c, ea, 18, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[18].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 17, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[17].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 16, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[16].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)420));
c->r[31] = LD32((c->r[1] + (uint32_t)156));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)416;
RET();
}
static void fn_802A6E00(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->r[4] = 0x0u;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = 0x3u;
c->r[7] = LD32(c->r[31]);
c->r[0] = LD32((c->r[7] + (uint32_t)1396));
c->r[5] = LD32((c->r[7] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
{ uint32_t ea = (c->r[7] + (uint32_t)1240); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A6E88; }
{ uint32_t ea = (c->r[7] + (uint32_t)1128); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
if ((!CRB(0))) { goto L_802A6E60; }
{ uint32_t ea = (c->r[7] + (uint32_t)748); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((CRB(0))) { goto L_802A6E78; }
L_802A6E60:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
if ((!CRB(1))) { goto L_802A6E88; }
{ uint32_t ea = (c->r[7] + (uint32_t)748); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(1))) { goto L_802A6E88; }
L_802A6E78:
{ uint32_t ea = (c->r[7] + (uint32_t)748); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.2b851e0000000p-1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[7] + (uint32_t)748); STF32(ea, c->f[0].d); } 
L_802A6E88:
{ uint32_t ea = (c->r[7] + (uint32_t)748); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.1dcf1e0000000p-5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A6E9C; }
{ uint32_t ea = (c->r[7] + (uint32_t)748); STF32(ea, c->f[0].d); } 
L_802A6E9C:
{ uint32_t ea = (c->r[7] + (uint32_t)748); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = -0x1.1dcf1e0000000p-5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A6EB0; }
{ uint32_t ea = (c->r[7] + (uint32_t)748); STF32(ea, c->f[0].d); } 
L_802A6EB0:
c->r[6] = LD32((c->r[7] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[6], 0);
if ((!CRB(2))) { goto L_802A6EC8; }
c->f[2].d = c->ps1[2] = 0x1.0bf24e0000000p-1;
{ uint32_t ea = (c->r[7] + (uint32_t)1120); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
goto L_802A6ED0;
L_802A6EC8:
{ uint32_t ea = (c->r[7] + (uint32_t)1128); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d = c->ps1[2] = 0x1.0bf24e0000000p-1;
L_802A6ED0:
c->r[0] = LD32((c->r[7] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[7] + (uint32_t)1392));
c->r[3] = 0x3u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A6F1C; }
c->f[3].d = c->ps1[3] = 0x0.0p+0;
{ uint32_t ea = (c->r[7] + (uint32_t)1240); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(2))) { goto L_802A6F1C; }
c->r[0] = LD32((c->r[7] + (uint32_t)120));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_802A6F1C; }
c->cr[0] = CMPS((int32_t)c->r[6], 2);
if ((CRB(1))) { goto L_802A6F60; }
L_802A6F1C:
c->f[0].u = c->f[2].u ^ 0x8000000000000000ull;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A6F38; }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A6F44; }
L_802A6F38:
c->r[3] = c->r[31];
c->lr = 0x802A6F40u; fn_802A6388(c);
goto L_802A6F60;
L_802A6F44:
c->f[1].d = c->ps1[1] = 0x1.920c4a0000000p+1;
c->f[0].d = c->ps1[0] = 0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[7] + (uint32_t)748); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[7] + (uint32_t)748); STF32(ea, c->f[0].d); } 
L_802A6F60:
c->r[3] = LD32(c->r[31]);
c->f[0].d = c->ps1[0] = 0x1.6542e60000000p-5;
{ uint32_t ea = (c->r[3] + (uint32_t)748); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A6F7C; }
{ uint32_t ea = (c->r[3] + (uint32_t)748); STF32(ea, c->f[0].d); } 
goto L_802A6F8C;
L_802A6F7C:
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A6F8C; }
{ uint32_t ea = (c->r[3] + (uint32_t)748); STF32(ea, c->f[0].d); } 
L_802A6F8C:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802A6388(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-224); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)228), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)208); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)192); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 26, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[25].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 25, 0, 0); } 
ST32((c->r[1] + (uint32_t)108), c->r[31]); 
c->r[31] = LD32(c->r[3]);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)304); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[31] + (uint32_t)288); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)308); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)276); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)312); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)280); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[3].d); } 
if ((!CRB(0))) { goto L_802A643C; }
c->f[1].u = c->f[2].u;
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)56;
c->lr = 0x802A6438u; fn_802A2DAC(c);
goto L_802A644C;
L_802A643C:
c->f[1].u = c->f[2].u ^ 0x8000000000000000ull;
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)56;
c->lr = 0x802A644Cu; fn_802A2DAC(c);
L_802A644C:
c->r[4] = c->r[1] + (uint32_t)56;
c->r[3]=p32(GetKartCtrl());
c->r[5] = c->r[4];
c->r[6] = c->r[31] + (uint32_t)368;
c->lr = 0x802A6460u; fn_802A2AA8(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)368;
c->r[5] = c->r[1] + (uint32_t)56;
c->lr = 0x802A6470u; fn_802A2E38(c);
{ uint32_t ea = (c->r[31] + (uint32_t)400); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
{ uint32_t ea = (c->r[31] + (uint32_t)384); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)368); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d = c->ps1[1] = 0x1.99999a0000000p-5;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 4, 1, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 5, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[4].d + c->f[2].d), v1 = (double)(float)(c->ps1[4] + c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[5].d + c->f[3].d), v1 = (double)(float)(c->ps1[5] + c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 3, 0, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 4, 1, 0); } 
{ double v0 = (double)(float)(c->f[5].d * c->f[5].d), v1 = (double)(float)(c->ps1[5] * c->ps1[5]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 2, 1, 0); } 
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[27].d, c->f[27].d, c->f[1].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[27], c->ps1[27], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 5, 0, 0); } 
{ double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A6544; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A6508; }
c->f[30].u = c->f[4].u;
goto L_802A652C;
L_802A6508:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddroadframe::ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802A652C:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); } 
L_802A6544:
c->r[3] = c->r[1] + (uint32_t)32;
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x802A6554u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[26].d, c->f[26].d, c->f[2].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[26], c->ps1[26], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A65D8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A659C; }
c->f[29].u = c->f[4].u;
goto L_802A65C0;
L_802A659C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddroadframe::ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_802A65C0:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_802A65D8:
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x802A65E8u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[25].d, c->f[25].d, c->f[2].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[25], c->ps1[25], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A666C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A6630; }
c->f[28].u = c->f[4].u;
goto L_802A6654;
L_802A6630:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddroadframe::ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[28].u = c->f[0].u;
L_802A6654:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802A666C:
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31] + (uint32_t)272;
c->r[4] = c->r[31] + (uint32_t)320;
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)304); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)276); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)308); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)280); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)312); STF32(ea, c->f[0].d); } 
c->lr = 0x802A66C0u; fn_800A9740(c);
{ uint32_t ea = (c->r[31] + (uint32_t)304); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)752); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)756); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)760); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)308); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)276); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)764); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)768); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)772); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)312); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)280); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)776); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)780); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)784); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)748); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)208); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[26].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 25, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[25].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)228));
c->r[31] = LD32((c->r[1] + (uint32_t)108));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)224;
RET();
}
static void fn_802A26FC(CPU* c) {
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(0))) { goto L_802A2718; }
{ double v = (double)(float)(c->f[1].d + c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(1))) RET();
c->f[1].u = c->f[2].u;
RET();
L_802A2718:
{ double v = (double)(float)(c->f[1].d - c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(0))) RET();
c->f[1].u = c->f[2].u;
RET();
}
static __attribute__((noinline)) void fn_802A2AA8(CPU* c) {
{ uint32_t ea = (c->r[5] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)40); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802A2D20(CPU* c) {
c->f[0].d = c->ps1[0] = 0x1.6800000000000p+7;
;
c->f[3].d = c->ps1[3] = 0x1.920c4a0000000p+1;
c->r[5]=p32(&JMath::sincosTable_);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[4].d = c->ps1[4] = 0x1.0000000000000p+14;
c->f[0].d = c->ps1[0] = 0x1.6800000000000p+6;
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
{ double v = (double)(float)(c->f[1].d / c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p+0;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ double v = (double)(float)(c->f[4].d * c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST64(ea, c->f[0].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)12));
c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[5] + c->r[0]); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[0].u = c->f[4].u ^ 0x8000000000000000ull;
{ uint32_t ea = c->r[4]; STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)20); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)36); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)40); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)44); STF32(ea, c->f[1].d); } 
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802A2DAC(CPU* c) {
c->f[2].d = c->ps1[2] = 0x1.6800000000000p+7;
;
c->f[0].d = c->ps1[0] = 0x1.920c4a0000000p+1;
c->r[5]=p32(&JMath::sincosTable_);
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[4].d = c->ps1[4] = 0x1.0000000000000p+14;
c->f[1].d = c->ps1[1] = 0x1.6800000000000p+6;
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
{ double v = (double)(float)(c->f[3].d / c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[2].d = c->ps1[2] = 0x0.0p+0;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[4].d * c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[1].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[1].d);
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST64(ea, c->f[1].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)12));
c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[5] + c->r[0]); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[1].u = c->f[4].u ^ 0x8000000000000000ull;
{ uint32_t ea = c->r[4]; STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)16); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)32); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)20); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)36); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)24); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)28); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)44); STF32(ea, c->f[2].d); } 
c->r[1] = c->r[1] + (uint32_t)16;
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
static void fn_800AA504(CPU* c) {
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = c->ps1[1], v1 = c->f[1].d; c->f[6].d = v0; c->ps1[6] = v1; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v0 = (double)(float)(c->f[1].d * c->f[2].d), v1 = (double)(float)(c->ps1[1] * c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[1].d * c->f[0].d), v1 = (double)(float)(c->ps1[1] * c->f[0].d); c->f[7].d = v0; c->ps1[7] = v1;  }
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[0].d, c->f[3].d, -c->f[4].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[0], c->ps1[3], -c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[0].d, c->f[6].d, -c->f[7].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[0], c->ps1[6], -c->ps1[7])); c->f[8].d = v0; c->ps1[8] = v1;  }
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
static void fn_802A272C(CPU* c) {
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[0].d = 0x1.0624dd2f1a9fcp-10;
{ double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[3].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) RET();
c->f[0].d = -0x1.0624dd2f1a9fcp-10;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) RET();
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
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
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[1].d, c->f[7].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[5].d, c->f[7].d, c->f[4].d)); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[1].d, c->f[8].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[3].d, c->f[7].d, c->f[2].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[6].d, c->f[8].d, c->f[5].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(ddroadframe::ddRaceMAdd(c->f[4].d, c->f[8].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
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
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[1].d, c->f[7].d, c->f[8].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[1], c->ps1[7], c->ps1[8])); c->f[9].d = v0; c->ps1[9] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } 
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[3].d, c->f[7].d, c->f[10].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[3], c->ps1[7], c->ps1[10])); c->f[11].d = v0; c->ps1[11] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 11, 1, 0); } 
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[5].d, c->f[7].d, c->f[12].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[5], c->ps1[7], c->ps1[12])); c->f[13].d = v0; c->ps1[13] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 13, 1, 0); } 
RET();
}
static void fn_800AA4A0(CPU* c) {
c->f[4].d = c->ps1[4] = 0x1.0000000000000p-1;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v0 = (double)(float)(ddroadframe::ddRaceMAdd(c->f[1].d, c->f[1].d, c->f[0].d)), v1 = (double)(float)(ddroadframe::ddRaceMAdd(c->ps1[1], c->ps1[1], c->ps1[0])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[0]), v1 = (double)(float)(c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((CRB(2))) { goto L_800AA4E0; }
{ double v = 1.0 / sqrt(c->f[1].d); c->f[0].d = v;  }
c->f[3].d = c->ps1[3] = 0x1.8000000000000p+1;
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(-ddroadframe::ddRaceMAdd(c->f[2].d, c->f[1].d, -c->f[3].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_800AA4E0:
RET();
}
static __attribute__((noinline)) int apply(KartStrat*s){
    alignas(16) u8 stk[2304];CPU v={};v.r[1]=p32(stk+sizeof(stk)-32);v.r[3]=p32(s);fn_802A9D68(&v);return int(v.r[3]);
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
extern "C" __attribute__((noinline)) int ddKartStateCrl(KartStrat*s){return ddchassisstate::apply(s);}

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
#include "Sato/RivalKart.h"
#include "Sato/J3DEffectMgr.h"
#include "Kaneshige/RaceMgr.h"
extern "C" void ddAirMotor(KartStrat*,unsigned);extern "C" void ddAirPower(KartStrat*,float,u8,u8);
namespace ddterrainair {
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
static void fn_8018048C(CPU*c){c->f[1].d=SELF(CrsGround)->getSplashHeight();}
static void fn_8018052C(CPU*c){R(3)=SELF(CrsGround)->getSplashID();}
static void fn_80180748(CPU*c){c->f[1].d=SELF(CrsGround)->getWaterHeight();}
static void fn_802A8AAC(CPU*c){ddAirMotor(SELF(KartStrat),R(4));}
static void fn_802A8B14(CPU*c){ddAirPower(SELF(KartStrat),c->f[1].d,u8(R(4)),u8(R(5)));}
static void fn_802B8AAC(CPU*c){R(3)=SELF(KartAnime)->IsFloatAnime(R(4));}
static void fn_802BD98C(CPU*c){SELF(KartSound)->DoKartDiveSound();}
static void fn_802BD9F0(CPU*c){SELF(KartSound)->DoKartsetSeSound(R(4));}
static void fn_802BDA20(CPU*c){SELF(KartSound)->DoLandingSound(c->f[1].d);}
static void fn_8022C340(CPU*c){JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(R(3)),R(4),*p<JGeometry::TVec3f>(R(5)),u8(R(6)));}
// The original producer sets exactly three translation columns, not a basis.
// The native visual pool stores a complete matrix; carry the same position in
// its existing identity orientation rather than passing other stack content.
static void spawnMatrix(Mtx out,uint32_t raw){auto in=p<float[4]>(raw);PSMTXTrans(out,in[0][3],in[1][3],in[2][3]);}
static void fn_8021ED68(CPU*c){
    auto manager=SELF(J3DEffectMgr);if(!manager)return;
    Mtx m;spawnMatrix(m,R(6));manager->setEffectKart(R(4),R(5),m);
}
static void fn_8021EE0C(CPU*c){
    auto manager=SELF(J3DEffectMgr);if(!manager)return;
    Mtx m;spawnMatrix(m,R(6));manager->setEffectSplash(p<CrsGround>(R(4)),R(5),m);
}
static void fn_8022C410(CPU*c){
    auto g=SELF(CrsGround);int k=R(4);
    if(!g||!RCMGetManager()||unsigned(k)>=8||RCMGetManager()->getKartInfo(k)->isGhostKart())return;
    const int id=g->getSplashID();int t=id==1||id==2?7:id==3?8:id==4?9:id==5?11:id==6?10:0;
    auto pos=*p<JGeometry::TVec3f>(R(5));pos.y=g->getSplashHeight();
    if(t)JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(t),k,pos,0);
}
static void fn_802A7154(CPU*);
static void fn_802A26FC(CPU*);
static void fn_802A7154(CPU* c) {
c->r[1]-=160u; // J215 private frame, no exposed CPU register results
c->r[30] = c->r[3];
c->r[31] = LD32(c->r[3]);
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A7188; }
c->f[0].d = c->ps1[0] = 0x1.47ae140000000p-6;
{ uint32_t ea = (c->r[31] + (uint32_t)1376); STF32(ea, c->f[0].d); } 
L_802A7188:
c->r[3] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[6] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = 0x500000u;
c->r[4] = c->r[3] & c->r[5];
c->r[0] = c->r[6] & c->r[0];
c->r[3] = c->r[0] ^ c->r[5];
c->r[0] = c->r[4] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A7260; }
c->r[3] = 0x40u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A7260; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A7260; }
{ uint32_t ea = (c->r[31] + (uint32_t)1124); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x1.65431c0000000p-4;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((CRB(2))) { goto L_802A71FC; }
c->f[0].d = c->ps1[0] = -0x1.65431c0000000p-4;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A7260; }
L_802A71FC:
c->f[1].d = c->ps1[1] = 0x1.6542e60000000p-2;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A7214; }
c->f[31].u = c->f[0].u;
L_802A7214:
c->f[0].d = c->ps1[0] = -0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A7224; }
c->f[31].u = c->f[0].u;
L_802A7224:
c->f[3].d = c->ps1[3] = 0x1.0624de0000000p-10;
c->r[3]=p32(GetKartCtrl());
c->f[4].u = c->f[3].u;
{ uint32_t ea = (c->r[31] + (uint32_t)1376); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d = c->ps1[2] = 0x0.0p+0;
c->lr = 0x802A723Cu; fn_802A26FC(c);
{ uint32_t ea = (c->r[31] + (uint32_t)1376); STF32(ea, c->f[1].d); } 
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)1376); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].u = c->f[2].u ^ 0x8000000000000000ull;
{ double v = (double)(float)(c->f[31].d * c->f[2].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
L_802A7260:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A72C4; }
c->r[4] = LD32((c->r[31] + (uint32_t)240));
c->r[3] = LD8((c->r[4] + (uint32_t)8));
c->r[0] = c->r[3] & 0x1u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A72C4; }
c->r[0] = c->r[3] & 0xFEu;
ST8((c->r[4] + (uint32_t)8), c->r[0]); 
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)128));
c->lr = 0x802A729Cu; fn_802B8AAC(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A72C4; }
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[4] = LD32((c->r[3] + (uint32_t)128));
c->r[0] = LD32((c->r[4] + (uint32_t)20));
c->r[0] = c->r[0] | 0x40u;
ST32((c->r[4] + (uint32_t)20), c->r[0]); 
L_802A72C4:
{ uint32_t ea = (c->r[31] + (uint32_t)364); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = 0x40u;
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = 0x0u;
{ uint32_t ea = (c->r[31] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[4] = c->r[4] & c->r[0];
c->r[5] = c->r[5] & c->r[3];
c->r[3] = c->r[5] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A7474; }
c->r[0] = LD32((c->r[31] + (uint32_t)120));
c->cr[0] = CMPS((int32_t)c->r[0], 17);
if ((!CRB(2))) { goto L_802A7474; }
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802A7318u; fn_80180748(c);
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = -0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A73AC; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x400000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A73AC; }
{ uint32_t ea = (c->r[31] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[0].d); } 
c->lr = 0x802A7364u; fn_80180748(c);
{ uint32_t ea = (c->r[1] + (uint32_t)96); STF32(ea, c->f[1].d); } 
c->r[6] = c->r[1] + (uint32_t)68;
c->r[3]=p32(GetJ3DEfctMgr());
c->r[5] = 0x1u;
{ uint32_t ea = (c->r[31] + (uint32_t)364); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[0].d); } 
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A7384u; fn_8021ED68(c);
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802A739Cu; fn_802BD98C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[4] = 0xFu;
c->lr = 0x802A73A8u; fn_802A8AAC(c);
goto L_802A7420;
L_802A73AC:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(0))) { goto L_802A7420; }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+4;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A73F0; }
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[1] + (uint32_t)8;
c->r[3] = 0x3u;
c->r[6] = 0x2u;
c->lr = 0x802A73DCu; fn_8022C340(c);
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[0] = LD8((c->r[3] + (uint32_t)8));
c->r[0] = c->r[0] & 0xFEu;
ST8((c->r[3] + (uint32_t)8), c->r[0]); 
goto L_802A7420;
L_802A73F0:
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802A73F8u; fn_80180748(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
c->r[5] = c->r[1] + (uint32_t)8;
c->r[3] = 0x7u;
c->r[6] = 0x2u;
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A7410u; fn_8022C340(c);
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[0] = LD8((c->r[3] + (uint32_t)8));
c->r[0] = c->r[0] & 0xFEu;
ST8((c->r[3] + (uint32_t)8), c->r[0]); 
L_802A7420:
c->r[5] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[6] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x400000u;
c->r[0] = c->r[5] & c->r[4];
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A7614; }
c->r[0] = 0xFFFFFFF7u;
c->r[3] = 0xFFFFFFFFu;
c->r[0] = c->r[6] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[5] & c->r[3];
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[0] = LD8((c->r[3] + (uint32_t)8));
c->r[0] = c->r[0] & 0xFEu;
ST8((c->r[3] + (uint32_t)8), c->r[0]); 
goto L_802A7614;
L_802A7474:
c->r[0] = 0x0u;
c->r[3] = c->r[5] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A7614; }
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802A7490u; fn_8018048C(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A7614; }
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802A74A4u; fn_8018048C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31] + (uint32_t)44;
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
c->lr = 0x802A74B4u; fn_8018052C(c);
c->f[0].d = c->ps1[0] = -0x1.9000000000000p+6;
c->r[29] = c->r[3];
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A7584; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x400000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A7584; }
{ uint32_t ea = (c->r[31] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
c->lr = 0x802A74FCu; fn_8018048C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
c->cr[0] = CMPS((int32_t)c->r[29], 5);
{ uint32_t ea = (c->r[31] + (uint32_t)364); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
if ((CRB(2))) { goto L_802A7514; }
goto L_802A7548;
L_802A7514:
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[3] = c->r[31] + (uint32_t)44;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x802A7524u; fn_8022C410(c);
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3] = 0x10000u;
c->r[5]=p32(GetKartCtrl());
c->r[4] = c->r[3] + (uint32_t)94;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802A7544u; fn_802BD9F0(c);
goto L_802A7574;
L_802A7548:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802A7560u; fn_802BD98C(c);
c->r[3]=p32(GetJ3DEfctMgr());
c->r[4] = c->r[31] + (uint32_t)44;
c->r[5] = LD8((c->r[31] + (uint32_t)1459));
c->r[6] = c->r[1] + (uint32_t)20;
c->lr = 0x802A7574u; fn_8021EE0C(c);
L_802A7574:
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[4] = 0xFu;
c->lr = 0x802A7580u; fn_802A8AAC(c);
goto L_802A75A8;
L_802A7584:
c->cr[0] = CMPS((int32_t)c->r[29], 5);
if ((CRB(2))) { goto L_802A75A8; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(0))) { goto L_802A75A8; }
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[3] = c->r[31] + (uint32_t)44;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x802A75A8u; fn_8022C410(c);
L_802A75A8:
c->r[6] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[7] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x400000u;
c->r[0] = c->r[6] & c->r[4];
c->r[3] = c->r[7] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A7614; }
c->r[0] = 0xFFFFFFF7u;
c->r[5] = 0xFFFFFFFFu;
c->r[3] = c->r[7] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[3]); 
c->r[3] = c->r[6] & c->r[5];
c->r[0] = 0xFFFFFFBFu;
ST32((c->r[31] + (uint32_t)1396), c->r[3]); 
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = c->r[4] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[3] & c->r[5];
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[0] = LD8((c->r[3] + (uint32_t)8));
c->r[0] = c->r[0] & 0xFEu;
ST8((c->r[3] + (uint32_t)8), c->r[0]); 
L_802A7614:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(0))) { goto L_802A7674; }
c->r[3] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = 0x4000u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[4] = 0x0u;
c->r[0] = c->r[3] & c->r[0];
c->r[3] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A7674; }
c->r[3] = c->r[30];
c->r[4] = 0x13u;
c->lr = 0x802A7654u; fn_802A8AAC(c);
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = 0xFFFFFFFFu;
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[3] = 0xFFFFBFFFu;
c->r[0] = c->r[5] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[4] & c->r[3];
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
L_802A7674:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A77B4; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A77B4; }
c->r[8] = LD32((c->r[31] + (uint32_t)240));
c->r[0] = 0xFFFFFFBFu;
c->r[4] = 0xFFFFFFFFu;
c->r[5] = c->r[1] + (uint32_t)8;
c->r[7] = LD8((c->r[8] + (uint32_t)8));
c->r[3] = 0x3u;
c->r[6] = 0x2u;
c->r[7] = c->r[7] & 0xFEu;
ST8((c->r[8] + (uint32_t)8), c->r[7]); 
c->r[8] = LD32((c->r[31] + (uint32_t)1392));
c->r[7] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = c->r[8] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[7] & c->r[4];
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A76ECu; fn_8022C340(c);
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A7730; }
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[4] = 0xAu;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
c->lr = 0x802A7710u; fn_802A8B14(c);
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802A772Cu; fn_802BDA20(c);
goto L_802A77B4;
L_802A7730:
c->f[2].u = c->f[1].u;
if ((!CRB(0))) { goto L_802A773C; }
c->f[2].u = c->f[1].u ^ 0x8000000000000000ull;
L_802A773C:
c->f[0].d = c->ps1[0] = 0x1.2c00000000000p+7;
c->f[1].d = c->ps1[1] = 0x1.4000000000000p+3;
{ double v = (double)(float)(c->f[2].d / c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+2;
c->f[31].u = c->f[2].u;
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
if ((!CRB(1))) { goto L_802A7764; }
c->f[2].u = c->f[1].u;
L_802A7764:
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[2].d);
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
{ uint32_t ea = (c->r[1] + (uint32_t)120); ST64(ea, c->f[0].u); } 
c->r[4] = LD32((c->r[1] + (uint32_t)124));
c->lr = 0x802A7780u; fn_802A8B14(c);
c->f[1].d = c->ps1[1] = 0x1.e666660000000p+1;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[31].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A7798; }
c->f[31].u = c->f[0].u;
L_802A7798:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->f[1].u = c->f[31].u;
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802A77B4u; fn_802BDA20(c);
L_802A77B4:
RET();
}
static void fn_802A26FC(CPU* c) {
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(0))) { goto L_802A2718; }
{ double v = (double)(float)(c->f[1].d + c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(1))) RET();
c->f[1].u = c->f[2].u;
RET();
L_802A2718:
{ double v = (double)(float)(c->f[1].d - c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(0))) RET();
c->f[1].u = c->f[2].u;
RET();
}
static __attribute__((noinline)) void apply(KartStrat*self){
    alignas(16) u8 stk[896];CPU v={};v.r[1]=p32(stk+sizeof(stk)-32);v.r[3]=p32(self);fn_802A7154(&v);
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
extern "C" __attribute__((noinline)) void ddPhysicalAirCrl(KartStrat* self){ddterrainair::apply(self);}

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
#include "Sato/RivalKart.h"
extern "C" void ddExpireRetailDashLine(int,int);
extern "C" double ddCameraGekkoSeedForView(double);
namespace ddspeedforce {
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
static void fn_80026AE0(CPU*c){c->f[1].d=JMAAtan2Radian(c->f[1].d,c->f[2].d);}
static void fn_8018078C(CPU*c){R(3)=SELF(CrsGround)->isShaking();}
static void fn_8022C138(CPU*c){ddExpireRetailDashLine(R(3),R(4));}
static void fn_80235BB0(CPU*c){c->f[1].d=SELF(RivalKart)->getMaxSpeed();}
static void fn_80235BBC(CPU*c){c->f[1].d=SELF(RivalKart)->getOffsetMaxSpeed();}
static void fn_802B1430(CPU*c){c->f[1].d=SELF(KartCtrl)->GetCarSpeed(R(4));}
static void fn_802B14A0(CPU*c){R(3)=p32(SELF(KartCtrl)->GetDriveCont(R(4)));}
static void fn_802B1724(CPU*c){c->f[1].d=SELF(KartCtrl)->GetMaxSpeed(R(4));}
static void fn_802B16B0(CPU*c){R(3)=SELF(KartCtrl)->CheckCamera(R(4));}
static void fn_802B16D0(CPU*c){R(3)=SELF(KartCtrl)->GetCameraNum(R(4));}
static void fn_802B191C(CPU*c){c->f[1].d=SELF(KartCtrl)->GetDownSlopeAcc(R(4));}
static void fn_802B1990(CPU*c){c->f[1].d=SELF(KartCtrl)->GetDownSlopeSpeed(R(4));}
static void fn_802B2128(CPU*c){R(3)=p32(SELF(KartCtrl)->getKartEnemy(R(4)));}
static void fn_802B8AAC(CPU*c){R(3)=SELF(KartAnime)->IsFloatAnime(R(4));}
static void fn_802A77D0(CPU*);
static void fn_802A81D8(CPU*);
static void fn_802A9330(CPU*);
static void fn_802A8E30(CPU*);
static void fn_802A8B9C(CPU*);
static void fn_802A8BBC(CPU*);
static void fn_802A6FA0(CPU*);
static void fn_802A272C(CPU*);
static void fn_802A2964(CPU*);
static void fn_800AA4A0(CPU*);
static void fn_800AA504(CPU*);
static void fn_800AA0A0(CPU*);
static const uint32_t table_8036bcdc[19]={0x802a7c2cu,0x802a789cu,0x802a78f8u,0x802a78f8u,0x802a7954u,0x802a7954u,0x802a7954u,0x802a789cu,0x802a7ab8u,0x802a7b0cu,0x802a7c2cu,0x802a7c2cu,0x802a7b6cu,0x802a7a64u,0x802a7bccu,0x802a7a64u,0x802a79b0u,0x802a7a10u,0x802a789cu};
static const uint32_t table_8036bd28[19]={0x802a8594u,0x802a8270u,0x802a82ccu,0x802a82ccu,0x802a8328u,0x802a8328u,0x802a8328u,0x802a8270u,0x802a848cu,0x802a84e0u,0x802a8594u,0x802a8594u,0x802a8534u,0x802a8438u,0x802a8594u,0x802a8438u,0x802a8384u,0x802a83e4u,0x802a8270u};
static void fn_802A77D0(CPU* c) {
c->r[1]-=96u; // J215 private frame, no exposed CPU register results
c->r[31] = LD32(c->r[3]);
c->r[30] = c->r[3];
c->r[0] = LD32((c->r[31] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x8u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A781C; }
c->lr = 0x802A7818u; fn_802A81D8(c);
goto L_802A81A4;
L_802A781C:
c->lr = 0x802A7820u; fn_802A9330(c);
c->f[29].d = c->ps1[29] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)644); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[29].d, c->f[0].d);
if ((!CRB(2))) { goto L_802A7848; }
{ uint32_t ea = (c->r[31] + (uint32_t)648); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[29].d, c->f[0].d);
if ((!CRB(2))) { goto L_802A7848; }
{ uint32_t ea = (c->r[31] + (uint32_t)652); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[29].d, c->f[0].d);
if ((CRB(2))) { goto L_802A784C; }
L_802A7848:
c->f[29].d = c->ps1[29] = 0x1.0000000000000p+0;
L_802A784C:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)668); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802A7874; }
{ uint32_t ea = (c->r[31] + (uint32_t)672); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802A7874; }
{ uint32_t ea = (c->r[31] + (uint32_t)676); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(2))) { goto L_802A7878; }
L_802A7874:
c->f[29].d = c->ps1[29] = 0x1.0000000000000p+0;
L_802A7878:
c->r[0] = LD32((c->r[31] + (uint32_t)1412));
c->cr[0] = CMPU(c->r[0], 0x12u);
if ((CRB(1))) { goto L_802A7C2C; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(table_8036bcdc);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x802A789Cu: goto L_802A789C; case 0x802A78F8u: goto L_802A78F8; case 0x802A7954u: goto L_802A7954; case 0x802A79B0u: goto L_802A79B0; case 0x802A7A10u: goto L_802A7A10; case 0x802A7A64u: goto L_802A7A64; case 0x802A7AB8u: goto L_802A7AB8; case 0x802A7B0Cu: goto L_802A7B0C; case 0x802A7B6Cu: goto L_802A7B6C; case 0x802A7BCCu: goto L_802A7BCC; case 0x802A7C2Cu: goto L_802A7C2C; default:return; }
L_802A789C:
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
c->r[29] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[29] + (uint32_t)608;
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->lr = 0x802A78BCu; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[29].d);
if ((!CRB(1))) { goto L_802A78EC; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A78EC; }
{ double v = (double)(float)(c->f[29].d / c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A78EC:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A81A4;
L_802A78F8:
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
c->r[29] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[29] + (uint32_t)608;
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->lr = 0x802A7918u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[29].d);
if ((!CRB(1))) { goto L_802A7948; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A7948; }
{ double v = (double)(float)(c->f[29].d / c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A7948:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A81A4;
L_802A7954:
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
c->r[29] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[29] + (uint32_t)608;
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->lr = 0x802A7974u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[29].d);
if ((!CRB(1))) { goto L_802A79A4; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A79A4; }
{ double v = (double)(float)(c->f[29].d / c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A79A4:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A81A4;
L_802A79B0:
c->r[3] = LD32((c->r[31] + (uint32_t)228));
c->r[29] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d = c->ps1[1] = 0x1.147ae20000000p+1;
c->r[3] = c->r[29] + (uint32_t)608;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->lr = 0x802A79D4u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[29].d);
if ((!CRB(1))) { goto L_802A7A04; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A7A04; }
{ double v = (double)(float)(c->f[29].d / c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A7A04:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A81A4;
L_802A7A10:
c->f[1].d = c->ps1[1] = 0x1.5fda120000000p+6;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[29] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->r[3] = c->r[29] + (uint32_t)608;
c->lr = 0x802A7A28u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[29].d);
if ((!CRB(1))) { goto L_802A7A58; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A7A58; }
{ double v = (double)(float)(c->f[29].d / c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A7A58:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A81A4;
L_802A7A64:
c->f[1].d = c->ps1[1] = 0x1.725ed00000000p+6;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[29] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->r[3] = c->r[29] + (uint32_t)608;
c->lr = 0x802A7A7Cu; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[29].d);
if ((!CRB(1))) { goto L_802A7AAC; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A7AAC; }
{ double v = (double)(float)(c->f[29].d / c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A7AAC:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A81A4;
L_802A7AB8:
c->f[1].d = c->ps1[1] = 0x1.bc71c60000000p+4;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[29] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->r[3] = c->r[29] + (uint32_t)608;
c->lr = 0x802A7AD0u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[29].d);
if ((!CRB(1))) { goto L_802A7B00; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A7B00; }
{ double v = (double)(float)(c->f[29].d / c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A7B00:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A81A4;
L_802A7B0C:
c->r[3] = LD32((c->r[31] + (uint32_t)180));
c->r[29] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)136); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d = c->ps1[1] = 0x1.147ae20000000p+1;
c->r[3] = c->r[29] + (uint32_t)608;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->lr = 0x802A7B30u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[29].d);
if ((!CRB(1))) { goto L_802A7B60; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A7B60; }
{ double v = (double)(float)(c->f[29].d / c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A7B60:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A81A4;
L_802A7B6C:
c->r[3] = LD32((c->r[31] + (uint32_t)184));
c->r[29] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d = c->ps1[1] = 0x1.147ae20000000p+1;
c->r[3] = c->r[29] + (uint32_t)608;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->lr = 0x802A7B90u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[29].d);
if ((!CRB(1))) { goto L_802A7BC0; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A7BC0; }
{ double v = (double)(float)(c->f[29].d / c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A7BC0:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A81A4;
L_802A7BCC:
c->r[3] = LD32((c->r[31] + (uint32_t)188));
c->r[29] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d = c->ps1[1] = 0x1.147ae20000000p+1;
c->r[3] = c->r[29] + (uint32_t)608;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->lr = 0x802A7BF0u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[29].d);
if ((!CRB(1))) { goto L_802A7C20; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A7C20; }
{ double v = (double)(float)(c->f[29].d / c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A7C20:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A81A4;
L_802A7C2C:
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A7C38u; fn_802B1724(c);
{ uint32_t ea = (c->r[31] + (uint32_t)972); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)984); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[3].d = c->ps1[3] = 0x1.99999a0000000p-3;
{ double v = (double)(float)(c->f[2].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(1))) { goto L_802A7C68; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A7C68; }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
L_802A7C68:
c->r[6] = LD32(c->r[30]);
c->r[0] = 0x40000u;
c->r[5] = 0x0u;
c->r[3] = LD32((c->r[6] + (uint32_t)1396));
c->r[7] = LD32((c->r[6] + (uint32_t)1392));
c->r[4] = c->r[3] & c->r[5];
c->r[0] = c->r[7] & c->r[0];
c->r[3] = c->r[0] ^ c->r[5];
c->r[0] = c->r[4] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A7C98; }
goto L_802A7CC0;
L_802A7C98:
c->r[3] = 0x10000u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[3] + (uint32_t)-32768;
c->r[3] = c->r[7] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A7CC0; }
c->f[1].d = c->ps1[1] = 0x1.3333340000000p+0;
{ uint32_t ea = (c->r[6] + (uint32_t)1008); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_802A7CC0:
c->r[3] = c->r[30];
c->lr = 0x802A7CC8u; fn_802A6FA0(c);
c->f[30].u = c->f[1].u;
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A7CD8u; fn_802B1430(c);
c->f[2].d = c->ps1[2] = 0x1.4000000000000p+5;
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A7CFC; }
{ uint32_t ea = (c->r[31] + (uint32_t)1296); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.389aaa0000000p+1;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A7CFC; }
c->f[30].u = c->f[2].u;
L_802A7CFC:
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A7D08u; fn_802B14A0(c);
c->r[4] = 0x10000u;
c->r[6] = LD32((c->r[31] + (uint32_t)1396));
c->r[7] = LD32((c->r[31] + (uint32_t)1392));
c->r[5] = 0x0u;
c->r[0] = c->r[4] + (uint32_t)-32704;
c->r[29] = c->r[3];
c->r[3] = c->r[7] & c->r[0];
c->r[0] = c->r[6] & c->r[5];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A7DE4; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[29].d);
if ((!CRB(2))) { goto L_802A7DE4; }
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802A7D4Cu; fn_8018078C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A7DE4; }
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
c->r[6] = LD32((c->r[29] + (uint32_t)24));
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[5] = r; }
c->r[7] = LD32((c->r[5] + (uint32_t)96));
c->r[5] = LD32((c->r[7] + (uint32_t)28));
c->r[0] = LD32((c->r[7] + (uint32_t)32));
c->r[0] = c->r[5] | c->r[0];
c->r[0] = c->r[6] & c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A7DB4; }
c->lr = 0x802A7D84u; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+6;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A7DE4; }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)968); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802A7DE4; }
{ uint32_t ea = (c->r[31] + (uint32_t)972); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802A7DE4; }
c->f[30].u = c->f[1].u;
goto L_802A7DE4;
L_802A7DB4:
c->lr = 0x802A7DB8u; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A7DE4; }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)968); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802A7DE4; }
{ uint32_t ea = (c->r[31] + (uint32_t)972); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802A7DE4; }
c->f[30].u = c->f[1].u;
L_802A7DE4:
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A7DF0u; fn_802B1990(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x1000u;
c->r[0] = c->r[0] & c->r[4];
c->f[28].u = c->f[1].u;
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A7E28; }
c->r[0] = LD32((c->r[31] + (uint32_t)120));
c->cr[0] = CMPS((int32_t)c->r[0], 6);
if ((!CRB(2))) { goto L_802A7E40; }
L_802A7E28:
c->f[1].u = c->f[30].u;
c->r[3]=p32(GetKartCtrl());
c->f[2].d = c->ps1[2] = 0x1.0000000000000p+0;
c->r[4] = c->r[31] + (uint32_t)1004;
c->lr = 0x802A7E3Cu; fn_802A272C(c);
goto L_802A80E0;
L_802A7E40:
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A7E4Cu; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+4;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A7EA8; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A7E90; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A7EA8; }
L_802A7E90:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)1004;
c->f[1].d = c->ps1[1] = 0x1.0e00000000000p+7;
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-4;
c->lr = 0x802A7EA4u; fn_802A272C(c);
goto L_802A80E0;
L_802A7EA8:
c->r[3] = 0x50000u;
c->r[5] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = 0x200u;
c->r[6] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = c->r[3] + (uint32_t)-32764;
c->r[4] = 0x0u;
c->r[3] = c->r[6] & c->r[3];
c->r[0] = c->r[5] & c->r[0];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A7EE4; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[29].d);
if ((CRB(2))) { goto L_802A7EFC; }
L_802A7EE4:
c->f[1].u = c->f[30].u;
c->r[3]=p32(GetKartCtrl());
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-3;
c->r[4] = c->r[31] + (uint32_t)1004;
c->lr = 0x802A7EF8u; fn_802A272C(c);
goto L_802A80E0;
L_802A7EFC:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A7F24; }
c->r[3] = 0x40u;
c->r[0] = c->r[5] & c->r[4];
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A7F3C; }
L_802A7F24:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)1004;
c->f[1].d = c->ps1[1] = 0x1.0e00000000000p+7;
c->f[2].d = c->ps1[2] = 0x1.0a3d700000000p-2;
c->lr = 0x802A7F38u; fn_802A272C(c);
goto L_802A80E0;
L_802A7F3C:
c->cr[0] = FCMP(c->f[0].d, c->f[29].d);
if ((CRB(2))) { goto L_802A7F5C; }
c->f[1].u = c->f[30].u;
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[31] + (uint32_t)1316); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[4] = c->r[31] + (uint32_t)1004;
c->lr = 0x802A7F58u; fn_802A272C(c);
goto L_802A80E0;
L_802A7F5C:
{ double v = (double)(float)(c->f[30].d + c->f[28].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(0))) { goto L_802A7F80; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)1004;
c->f[2].d = c->ps1[2] = 0x1.1eb8520000000p-4;
c->lr = 0x802A7F7Cu; fn_802A272C(c);
goto L_802A80E0;
L_802A7F80:
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-1;
{ double v = (double)(float)(c->f[0].d * c->f[30].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A8044; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A7F9Cu; fn_802B191C(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x3u;
c->r[0] = c->r[0] & c->r[4];
c->f[2].u = c->f[1].u;
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A8004; }
{ uint32_t ea = (c->r[31] + (uint32_t)896); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(1))) { goto L_802A7FE4; }
c->f[0].d = c->ps1[0] = -0x1.99999a0000000p-3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A8004; }
L_802A7FE4:
c->f[1].d = c->ps1[1] = 0x1.19999a0000000p-1;
c->r[4] = c->r[31] + (uint32_t)1004;
{ uint32_t ea = (c->r[31] + (uint32_t)1312); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
c->lr = 0x802A8000u; fn_802A272C(c);
goto L_802A80E0;
L_802A8004:
{ uint32_t ea = (c->r[31] + (uint32_t)1004); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(1))) { goto L_802A8024; }
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-4;
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A80E0;
L_802A8024:
c->f[1].d = c->ps1[1] = 0x1.19999a0000000p-1;
c->r[4] = c->r[31] + (uint32_t)1004;
{ uint32_t ea = (c->r[31] + (uint32_t)1312); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
c->lr = 0x802A8040u; fn_802A272C(c);
goto L_802A80E0;
L_802A8044:
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A8050u; fn_802B191C(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x3u;
c->r[0] = c->r[0] & c->r[4];
c->f[2].u = c->f[1].u;
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A809C; }
c->f[1].d = c->ps1[1] = 0x1.8000000000000p+1;
c->r[4] = c->r[31] + (uint32_t)1004;
{ uint32_t ea = (c->r[31] + (uint32_t)1316); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
c->lr = 0x802A8098u; fn_802A272C(c);
goto L_802A80E0;
L_802A809C:
{ uint32_t ea = (c->r[31] + (uint32_t)1004); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(1))) { goto L_802A80C0; }
{ double v = (double)(float)(c->f[1].d + c->f[28].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[1].d = c->ps1[1] = 0x1.99999a0000000p-4;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A80E0;
L_802A80C0:
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+1;
c->r[4] = c->r[31] + (uint32_t)1004;
{ uint32_t ea = (c->r[31] + (uint32_t)1308); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[28].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802A80E0u; fn_802A272C(c);
L_802A80E0:
{ uint32_t ea = (c->r[31] + (uint32_t)1004); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+7;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A80F4; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
L_802A80F4:
{ uint32_t ea = (c->r[31] + (uint32_t)1004); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
c->r[29] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[29] + (uint32_t)608;
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
c->lr = 0x802A8114u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[28].d);
if ((!CRB(1))) { goto L_802A8144; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A8144; }
{ double v = (double)(float)(c->f[28].d / c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A8144:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_802A817C; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.2c00000000000p+8;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A8168; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
goto L_802A81A4;
L_802A8168:
c->f[0].d = c->ps1[0] = -0x1.9000000000000p+7;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A81A4; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
goto L_802A81A4;
L_802A817C:
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+7;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A8190; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
L_802A8190:
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = -0x1.9000000000000p+7;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A81A4; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
L_802A81A4:
RET();
}
static void fn_802A81D8(CPU* c) {
c->r[1]-=128u; // J215 private frame, no exposed CPU register results
c->r[30] = c->r[3];
c->f[28].d = c->ps1[28] = 0x0.0p+0;
c->r[31] = LD32(c->r[3]);
c->lr = 0x802A8220u; fn_802A9330(c);
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)644); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802A8248; }
{ uint32_t ea = (c->r[31] + (uint32_t)648); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802A8248; }
{ uint32_t ea = (c->r[31] + (uint32_t)652); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(2))) { goto L_802A824C; }
L_802A8248:
c->f[28].d = c->ps1[28] = 0x1.0000000000000p+0;
L_802A824C:
c->r[0] = LD32((c->r[31] + (uint32_t)1412));
c->cr[0] = CMPU(c->r[0], 0x12u);
if ((CRB(1))) { goto L_802A8594; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(table_8036bd28);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x802A8270u: goto L_802A8270; case 0x802A82CCu: goto L_802A82CC; case 0x802A8328u: goto L_802A8328; case 0x802A8384u: goto L_802A8384; case 0x802A83E4u: goto L_802A83E4; case 0x802A8438u: goto L_802A8438; case 0x802A848Cu: goto L_802A848C; case 0x802A84E0u: goto L_802A84E0; case 0x802A8534u: goto L_802A8534; case 0x802A8594u: goto L_802A8594; default:return; }
L_802A8270:
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
c->r[30] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[30] + (uint32_t)608;
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
c->lr = 0x802A8290u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[28].d);
if ((!CRB(1))) { goto L_802A82C0; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A82C0; }
{ double v = (double)(float)(c->f[28].d / c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A82C0:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A82CC:
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
c->r[30] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[30] + (uint32_t)608;
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
c->lr = 0x802A82ECu; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[28].d);
if ((!CRB(1))) { goto L_802A831C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A831C; }
{ double v = (double)(float)(c->f[28].d / c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A831C:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A8328:
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
c->r[30] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[30] + (uint32_t)608;
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
c->lr = 0x802A8348u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[28].d);
if ((!CRB(1))) { goto L_802A8378; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A8378; }
{ double v = (double)(float)(c->f[28].d / c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A8378:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A8384:
c->r[3] = LD32((c->r[31] + (uint32_t)228));
c->r[30] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d = c->ps1[1] = 0x1.147ae20000000p+1;
c->r[3] = c->r[30] + (uint32_t)608;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
c->lr = 0x802A83A8u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[28].d);
if ((!CRB(1))) { goto L_802A83D8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A83D8; }
{ double v = (double)(float)(c->f[28].d / c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A83D8:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A83E4:
c->f[1].d = c->ps1[1] = 0x1.5fda120000000p+6;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[30] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
c->r[3] = c->r[30] + (uint32_t)608;
c->lr = 0x802A83FCu; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[28].d);
if ((!CRB(1))) { goto L_802A842C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A842C; }
{ double v = (double)(float)(c->f[28].d / c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A842C:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A8438:
c->f[1].d = c->ps1[1] = 0x1.725ed00000000p+6;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[30] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
c->r[3] = c->r[30] + (uint32_t)608;
c->lr = 0x802A8450u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[28].d);
if ((!CRB(1))) { goto L_802A8480; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A8480; }
{ double v = (double)(float)(c->f[28].d / c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A8480:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A848C:
c->f[1].d = c->ps1[1] = 0x1.bc71c60000000p+4;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[30] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
c->r[3] = c->r[30] + (uint32_t)608;
c->lr = 0x802A84A4u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[28].d);
if ((!CRB(1))) { goto L_802A84D4; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A84D4; }
{ double v = (double)(float)(c->f[28].d / c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A84D4:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A84E0:
c->f[1].d = c->ps1[1] = 0x1.725ed00000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[30] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
c->r[3] = c->r[30] + (uint32_t)608;
c->lr = 0x802A84F8u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[28].d);
if ((!CRB(1))) { goto L_802A8528; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A8528; }
{ double v = (double)(float)(c->f[28].d / c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A8528:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A8534:
c->r[3] = LD32((c->r[31] + (uint32_t)184));
c->r[30] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d = c->ps1[1] = 0x1.147ae20000000p+1;
c->r[3] = c->r[30] + (uint32_t)608;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
c->lr = 0x802A8558u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[28].d);
if ((!CRB(1))) { goto L_802A8588; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A8588; }
{ double v = (double)(float)(c->f[28].d / c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A8588:
{ uint32_t ea = (c->r[31] + (uint32_t)1108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A8594:
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A85A0u; fn_802B1724(c);
c->f[27].u = c->f[1].u;
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A85B0u; fn_802B2128(c);
c->lr = 0x802A85B4u; fn_80235BBC(c);
{ double v = (double)(float)(c->f[27].d + c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A85C4u; fn_802B2128(c);
c->lr = 0x802A85C8u; fn_80235BB0(c);
c->r[6] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[6], 0);
if ((CRB(2))) { goto L_802A8608; }
c->cr[0] = FCMP(c->f[27].d, c->f[1].d);
if ((!CRB(1))) { goto L_802A8608; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x400u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A8608; }
c->f[27].u = c->f[1].u;
L_802A8608:
{ uint32_t ea = (c->r[31] + (uint32_t)972); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)984); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-3;
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[27].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[27].d, c->f[1].d);
if ((!CRB(1))) { goto L_802A8634; }
c->cr[0] = CMPS((int32_t)c->r[6], 0);
if ((CRB(2))) { goto L_802A8634; }
{ double v = (double)(float)(c->f[27].d - c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
L_802A8634:
c->r[6] = LD32(c->r[30]);
c->r[0] = 0x40000u;
c->r[5] = 0x0u;
c->f[1].u = c->f[27].u;
c->r[3] = LD32((c->r[6] + (uint32_t)1396));
c->r[7] = LD32((c->r[6] + (uint32_t)1392));
c->r[4] = c->r[3] & c->r[5];
c->r[0] = c->r[7] & c->r[0];
c->r[3] = c->r[0] ^ c->r[5];
c->r[0] = c->r[4] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A8668; }
goto L_802A8690;
L_802A8668:
c->r[3] = 0x10000u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[3] + (uint32_t)-32768;
c->r[3] = c->r[7] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A8690; }
c->f[1].d = c->ps1[1] = 0x1.3333340000000p+0;
{ uint32_t ea = (c->r[6] + (uint32_t)1008); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_802A8690:
c->r[3] = c->r[30];
c->lr = 0x802A8698u; fn_802A6FA0(c);
c->f[27].u = c->f[1].u;
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[31] + (uint32_t)608;
c->r[6] = c->r[31] + (uint32_t)272;
c->lr = 0x802A86B0u; fn_802A2964(c);
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[27].d);
if ((CRB(2))) { goto L_802A86CC; }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(0))) { goto L_802A86CC; }
c->f[27].d = c->ps1[27] = 0x1.4000000000000p+5;
L_802A86CC:
c->r[3] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[6] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = 0x1000u;
c->r[4] = c->r[3] & c->r[5];
c->r[0] = c->r[6] & c->r[0];
c->r[3] = c->r[0] ^ c->r[5];
c->r[0] = c->r[4] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A8700; }
c->r[0] = LD32((c->r[31] + (uint32_t)120));
c->cr[0] = CMPS((int32_t)c->r[0], 6);
if ((!CRB(2))) { goto L_802A8718; }
L_802A8700:
c->f[1].u = c->f[27].u;
c->r[3]=p32(GetKartCtrl());
c->f[2].d = c->ps1[2] = 0x1.0000000000000p+0;
c->r[4] = c->r[31] + (uint32_t)1004;
c->lr = 0x802A8714u; fn_802A272C(c);
goto L_802A8954;
L_802A8718:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A873C; }
c->r[3] = 0x40u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A8754; }
L_802A873C:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)1004;
c->f[1].d = c->ps1[1] = 0x1.0e00000000000p+7;
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-4;
c->lr = 0x802A8750u; fn_802A272C(c);
goto L_802A8954;
L_802A8754:
c->r[3] = 0x50000u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[3] + (uint32_t)-32764;
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A877C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[28].d);
if ((CRB(2))) { goto L_802A8794; }
L_802A877C:
c->f[1].u = c->f[27].u;
c->r[3]=p32(GetKartCtrl());
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-3;
c->r[4] = c->r[31] + (uint32_t)1004;
c->lr = 0x802A8790u; fn_802A272C(c);
goto L_802A8954;
L_802A8794:
c->f[1].u = c->f[27].u;
c->r[3]=p32(GetKartCtrl());
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-4;
c->r[4] = c->r[31] + (uint32_t)1004;
c->lr = 0x802A87A8u; fn_802A272C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)1004); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+7;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A87BC; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
L_802A87BC:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[31] + (uint32_t)608;
c->r[6] = c->r[31] + (uint32_t)272;
c->lr = 0x802A87D0u; fn_802A2964(c);
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(0))) { goto L_802A8824; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x3u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A8824; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->r[3] = c->r[31] + (uint32_t)272;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); } 
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[31] + (uint32_t)608;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
c->lr = 0x802A8824u; fn_800AA0A0(c);
L_802A8824:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[27].d);
if ((!CRB(2))) { goto L_802A8850; }
{ uint32_t ea = (c->r[31] + (uint32_t)968); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)616); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 4);
if ((!CRB(2))) { goto L_802A8954; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
goto L_802A8954;
L_802A8850:
{ uint32_t ea = (c->r[31] + (uint32_t)1004); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
c->r[29] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)776); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)780); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)784); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->r[4] = LD8((c->r[29] + (uint32_t)1459));
c->lr = 0x802A888Cu; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+4;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A88B8; }
c->r[3] = c->r[29] + (uint32_t)608;
c->lr = 0x802A88A0u; fn_800AA4A0(c);
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-3;
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[30].d = v; c->ps1[30] = v;  }
goto L_802A88C4;
L_802A88B8:
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x802A88C0u; fn_800AA4A0(c);
c->f[30].u = c->f[1].u;
L_802A88C4:
c->r[3] = c->r[1] + (uint32_t)8;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802A88E4u; fn_800AA4A0(c);
{ double v = (double)(float)(c->f[27].d - c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
c->f[3].d = c->ps1[3] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[31].d, c->f[3].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A8954; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[31].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[3].d); } 
{ double v = (double)(float)(c->f[0].d / c->f[31].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d + c->f[1].d), v1 = (double)(float)(c->ps1[0] + c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A8954:
{ uint32_t ea = (c->r[31] + (uint32_t)1004); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+7;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A8968; }
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[0].d); } 
L_802A8968:
{ uint32_t ea = (c->r[31] + (uint32_t)1004); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
c->r[29] = LD32(c->r[30]);
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[29] + (uint32_t)608;
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[27].d = v; c->ps1[27] = v;  }
c->lr = 0x802A8988u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[27].d);
if ((!CRB(1))) { goto L_802A89B8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A89B8; }
{ double v = (double)(float)(c->f[27].d / c->f[1].d); c->f[29].d = v; c->ps1[29] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)608); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A89B8:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802A8A48; }
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = 0x400u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x20000000u;
c->r[4] = c->r[4] & c->r[0];
c->r[0] = 0x0u;
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A8A1C; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+7;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A8A08; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A8A08:
c->f[0].d = c->ps1[0] = -0x1.9000000000000p+7;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A8A70; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A8A1C:
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.6800000000000p+6;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A8A34; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A8A34:
c->f[0].d = c->ps1[0] = -0x1.9000000000000p+7;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A8A70; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A8A48:
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.2c00000000000p+8;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A8A60; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
goto L_802A8A70;
L_802A8A60:
c->f[0].d = c->ps1[0] = -0x1.9000000000000p+7;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A8A70; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
L_802A8A70:
RET();
}
static void fn_802A9330(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)84), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); } 
c->r[28] = c->r[3];
c->r[31] = LD32(c->r[3]);
c->r[30] = LD8((c->r[31] + (uint32_t)1459));
c->r[3] = c->r[31] + (uint32_t)644;
c->lr = 0x802A9364u; fn_800AA4A0(c);
c->f[31].u = c->f[1].u;
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[29] = 0x0u;
c->lr = 0x802A9378u; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A939C; }
{ uint32_t ea = (c->r[31] + (uint32_t)1296); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.389aaa0000000p+1;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A939C; }
c->r[29] = 0x1u;
L_802A939C:
c->r[3] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = 0x200u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[4] = 0x0u;
c->r[0] = c->r[3] & c->r[0];
c->r[3] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A94B4; }
c->r[3] = LD16((c->r[31] + (uint32_t)1438));
c->r[4] = c->r[30];
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[3] + (uint32_t)-1;
c->f[1].d = c->ps1[1] = 0x1.4ccccc0000000p+0;
ST16((c->r[31] + (uint32_t)1438), c->r[0]); 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
c->r[3]=p32(GetKartCtrl());
c->lr = 0x802A93E8u; fn_802B1430(c);
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A9488; }
c->r[3] = 0x10000u;
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[6] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)-32768;
c->r[0] = c->r[6] & c->r[0];
c->r[4] = c->r[4] & c->r[5];
c->r[3] = c->r[0] ^ c->r[5];
c->r[0] = c->r[4] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A9488; }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[31].d);
if ((!CRB(2))) { goto L_802A9488; }
c->r[3] = 0x14000000u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[3] + (uint32_t)1024;
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A9488; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(0))) { goto L_802A9488; }
c->r[0] = c->r[29] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A947C; }
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
c->r[3] = c->r[31] + (uint32_t)272;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[31] + (uint32_t)608;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x802A947Cu; fn_800AA0A0(c);
L_802A947C:
c->f[1].u = c->f[30].u;
c->r[3] = c->r[28];
c->lr = 0x802A9488u; fn_802A8B9C(c);
L_802A9488:
c->r[0] = LD16((c->r[31] + (uint32_t)1438));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802A94B4; }
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = 0xFFFFFFFFu;
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[3] = 0xFFFFFDFFu;
c->r[0] = c->r[5] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[4] & c->r[3];
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
L_802A94B4:
c->r[3] = LD8((c->r[31] + (uint32_t)1461));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802A94C8; }
c->r[0] = c->r[3] + (uint32_t)-1;
ST8((c->r[31] + (uint32_t)1461), c->r[0]); 
L_802A94C8:
c->r[3] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = 0x4u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[4] = 0x0u;
c->r[0] = c->r[3] & c->r[0];
c->r[3] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A955C; }
c->r[0] = LD8((c->r[31] + (uint32_t)1461));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802A955C; }
c->r[0]=p32(GetKartCtrl());
c->r[27] = ROTL(c->r[30], 2) & 0xFFFFFFFCu;
c->r[4] = c->r[30];
{ uint32_t x = c->r[0], y = c->r[27], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)128));
c->lr = 0x802A9514u; fn_802B8AAC(c);
c->r[0] = c->r[3] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802A955C; }
c->r[3] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = 0xFFFFFFFFu;
c->r[5] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0xFFFFFFFBu;
c->r[3] = c->r[3] & c->r[0];
c->r[0] = 0x1000000u;
ST32((c->r[31] + (uint32_t)1392), c->r[3]); 
c->r[3] = c->r[5] & c->r[4];
ST32((c->r[31] + (uint32_t)1396), c->r[3]); 
c->r[3]=p32(GetKartCtrl());
{ uint32_t x = c->r[3], y = c->r[27], r = x + y; c->r[3] = r; }
c->r[5] = LD32((c->r[3] + (uint32_t)128));
c->r[4] = LD32((c->r[5] + (uint32_t)16));
c->r[0] = c->r[4] | c->r[0];
ST32((c->r[5] + (uint32_t)16), c->r[0]); 
L_802A955C:
c->r[3] = 0x10000u;
c->r[6] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[7] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)-32768;
c->r[0] = c->r[7] & c->r[0];
c->r[4] = c->r[6] & c->r[5];
c->r[3] = c->r[0] ^ c->r[5];
c->r[0] = c->r[4] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9D44; }
c->r[3] = 0x20000u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[3] + (uint32_t)16384;
c->r[3] = c->r[7] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A95D0; }
c->r[0] = LD8((c->r[31] + (uint32_t)1476));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802A95C0; }
c->f[1].d = c->ps1[1] = 0x1.3333340000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
goto L_802A95F8;
L_802A95C0:
c->f[1].d = c->ps1[1] = 0x1.4ccccc0000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
goto L_802A95F8;
L_802A95D0:
c->r[0] = LD8((c->r[31] + (uint32_t)1476));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802A95EC; }
c->f[1].d = c->ps1[1] = 0x1.8ccccc0000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
goto L_802A95F8;
L_802A95EC:
c->f[1].d = c->ps1[1] = 0x1.7333340000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
L_802A95F8:
c->r[0] = 0x10000u;
c->r[5] = 0x0u;
c->r[3] = c->r[7] & c->r[0];
c->r[0] = c->r[6] & c->r[5];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9754; }
c->r[3] = LD16((c->r[31] + (uint32_t)1430));
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[0] = c->r[3] + (uint32_t)-1;
ST16((c->r[31] + (uint32_t)1430), c->r[0]); 
c->cr[0] = FCMP(c->f[0].d, c->f[31].d);
{ uint32_t ea = (c->r[31] + (uint32_t)1324); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)976); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)968); STF32(ea, c->f[0].d); } 
if ((!CRB(2))) { goto L_802A96CC; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[3] = 0x4000000u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = c->r[3] + (uint32_t)1024;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A96CC; }
c->r[3] = LD16((c->r[31] + (uint32_t)1432));
c->r[4] = LD16((c->r[31] + (uint32_t)1430));
c->r[3] = c->r[3] + (uint32_t)-10;
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[3]);
if ((CRB(0))) { goto L_802A96CC; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(0))) { goto L_802A96CC; }
c->r[0] = c->r[29] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A9698; }
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[3]);
if ((CRB(0))) { goto L_802A96C0; }
L_802A9698:
c->f[2].d = c->ps1[2] = 0x0.0p+0;
c->r[3] = c->r[31] + (uint32_t)272;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[4] = c->r[1] + (uint32_t)8;
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
c->r[5] = c->r[31] + (uint32_t)608;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x802A96C0u; fn_800AA0A0(c);
L_802A96C0:
c->f[1].u = c->f[30].u;
c->r[3] = c->r[28];
c->lr = 0x802A96CCu; fn_802A8B9C(c);
L_802A96CC:
c->r[0] = LD16((c->r[31] + (uint32_t)1430));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802A9754; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[3] = 0x10000u;
c->r[4] = 0x0u;
c->r[0] = c->r[0] | 0x4u;
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[6] = LD32(c->r[28]);
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9718; }
c->r[0] = 0xFu;
ST8((c->r[6] + (uint32_t)1461), c->r[0]); 
L_802A9718:
c->r[3] = 0xDFFC0000u;
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)16383;
c->r[4] = LD32((c->r[6] + (uint32_t)1396));
c->r[0] = c->r[5] & c->r[0];
c->r[3] = 0xFFFFFBFFu;
ST32((c->r[6] + (uint32_t)1392), c->r[0]); 
c->r[3] = c->r[4] & c->r[3];
c->r[0] = 0x0u;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
ST32((c->r[6] + (uint32_t)1396), c->r[3]); 
c->f[0].d = c->ps1[0] = 0x1.4083120000000p-2;
ST16((c->r[6] + (uint32_t)1430), c->r[0]); 
{ uint32_t ea = (c->r[6] + (uint32_t)1324); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)1136); STF32(ea, c->f[0].d); } 
L_802A9754:
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x4000u;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A98AC; }
c->r[3] = LD16((c->r[31] + (uint32_t)1430));
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[0] = c->r[3] + (uint32_t)-1;
ST16((c->r[31] + (uint32_t)1430), c->r[0]); 
c->cr[0] = FCMP(c->f[1].d, c->f[31].d);
{ uint32_t ea = (c->r[31] + (uint32_t)1324); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)976); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)968); STF32(ea, c->f[0].d); } 
if ((!CRB(2))) { goto L_802A9830; }
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[3] = 0x14000000u;
c->r[6] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)1024;
c->r[4] = c->r[4] & c->r[5];
c->r[0] = c->r[6] & c->r[0];
c->r[3] = c->r[0] ^ c->r[5];
c->r[0] = c->r[4] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A9830; }
c->r[0] = LD16((c->r[31] + (uint32_t)1430));
c->cr[0] = CMPU(c->r[0], 0x46u);
if ((CRB(0))) { goto L_802A9830; }
c->r[3] = 0x20u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A9830; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(0))) { goto L_802A9830; }
c->r[0] = c->r[29] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9824; }
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
c->r[3] = c->r[31] + (uint32_t)272;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[31] + (uint32_t)608;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x802A9824u; fn_800AA0A0(c);
L_802A9824:
c->f[1].u = c->f[30].u;
c->r[3] = c->r[28];
c->lr = 0x802A9830u; fn_802A8B9C(c);
L_802A9830:
c->r[0] = LD16((c->r[31] + (uint32_t)1430));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802A98AC; }
c->r[6] = LD32(c->r[28]);
c->r[3] = 0x10000u;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9870; }
c->r[0] = 0xFu;
ST8((c->r[6] + (uint32_t)1461), c->r[0]); 
L_802A9870:
c->r[3] = 0xDFFC0000u;
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)16383;
c->r[4] = LD32((c->r[6] + (uint32_t)1396));
c->r[0] = c->r[5] & c->r[0];
c->r[3] = 0xFFFFFBFFu;
ST32((c->r[6] + (uint32_t)1392), c->r[0]); 
c->r[3] = c->r[4] & c->r[3];
c->r[0] = 0x0u;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
ST32((c->r[6] + (uint32_t)1396), c->r[3]); 
c->f[0].d = c->ps1[0] = 0x1.4083120000000p-2;
ST16((c->r[6] + (uint32_t)1430), c->r[0]); 
{ uint32_t ea = (c->r[6] + (uint32_t)1324); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)1136); STF32(ea, c->f[0].d); } 
L_802A98AC:
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x20000u;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A99E0; }
c->r[3] = LD16((c->r[31] + (uint32_t)1430));
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[0] = c->r[3] + (uint32_t)-1;
ST16((c->r[31] + (uint32_t)1430), c->r[0]); 
c->cr[0] = FCMP(c->f[1].d, c->f[31].d);
{ uint32_t ea = (c->r[31] + (uint32_t)1324); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)976); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)968); STF32(ea, c->f[0].d); } 
if ((!CRB(2))) { goto L_802A9964; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[3] = 0x14000000u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = c->r[3] + (uint32_t)1024;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A9964; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(0))) { goto L_802A9964; }
c->r[0] = c->r[29] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9958; }
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
c->r[3] = c->r[31] + (uint32_t)272;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[31] + (uint32_t)608;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x802A9958u; fn_800AA0A0(c);
L_802A9958:
c->f[1].u = c->f[30].u;
c->r[3] = c->r[28];
c->lr = 0x802A9964u; fn_802A8B9C(c);
L_802A9964:
c->r[0] = LD16((c->r[31] + (uint32_t)1430));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802A99E0; }
c->r[6] = LD32(c->r[28]);
c->r[3] = 0x10000u;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A99A4; }
c->r[0] = 0xFu;
ST8((c->r[6] + (uint32_t)1461), c->r[0]); 
L_802A99A4:
c->r[3] = 0xDFFC0000u;
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)16383;
c->r[4] = LD32((c->r[6] + (uint32_t)1396));
c->r[0] = c->r[5] & c->r[0];
c->r[3] = 0xFFFFFBFFu;
ST32((c->r[6] + (uint32_t)1392), c->r[0]); 
c->r[3] = c->r[4] & c->r[3];
c->r[0] = 0x0u;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
ST32((c->r[6] + (uint32_t)1396), c->r[3]); 
c->f[0].d = c->ps1[0] = 0x1.4083120000000p-2;
ST16((c->r[6] + (uint32_t)1430), c->r[0]); 
{ uint32_t ea = (c->r[6] + (uint32_t)1324); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)1136); STF32(ea, c->f[0].d); } 
L_802A99E0:
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x0u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x20000000u;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9B6C; }
c->r[3] = LD16((c->r[31] + (uint32_t)1430));
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[0] = c->r[3] + (uint32_t)-1;
ST16((c->r[31] + (uint32_t)1430), c->r[0]); 
c->cr[0] = FCMP(c->f[1].d, c->f[31].d);
{ uint32_t ea = (c->r[31] + (uint32_t)1324); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)976); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)968); STF32(ea, c->f[0].d); } 
if ((!CRB(2))) { goto L_802A9AF0; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[3] = 0x14000000u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = c->r[3] + (uint32_t)1024;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A9AF0; }
c->r[0] = c->r[29] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9A80; }
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
c->r[3] = c->r[31] + (uint32_t)272;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[31] + (uint32_t)608;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x802A9A80u; fn_800AA0A0(c);
L_802A9A80:
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9AE4; }
c->f[2].d = c->ps1[2] = 0x0.0p+0;
c->r[3] = c->r[28];
c->f[1].d = c->ps1[1] = 0x1.8800000000000p+5;
c->r[4] = c->r[1] + (uint32_t)8;
c->f[0].d = c->ps1[0] = 0x1.0400000000000p+6;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x802A9ACCu; fn_802A8E30(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9AF0; }
c->f[1].u = c->f[30].u;
c->r[3] = c->r[28];
c->lr = 0x802A9AE0u; fn_802A8B9C(c);
goto L_802A9AF0;
L_802A9AE4:
c->f[1].u = c->f[30].u;
c->r[3] = c->r[28];
c->lr = 0x802A9AF0u; fn_802A8B9C(c);
L_802A9AF0:
c->r[0] = LD16((c->r[31] + (uint32_t)1430));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802A9B6C; }
c->r[6] = LD32(c->r[28]);
c->r[3] = 0x10000u;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9B30; }
c->r[0] = 0xFu;
ST8((c->r[6] + (uint32_t)1461), c->r[0]); 
L_802A9B30:
c->r[3] = 0xDFFC0000u;
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)16383;
c->r[4] = LD32((c->r[6] + (uint32_t)1396));
c->r[0] = c->r[5] & c->r[0];
c->r[3] = 0xFFFFFBFFu;
ST32((c->r[6] + (uint32_t)1392), c->r[0]); 
c->r[3] = c->r[4] & c->r[3];
c->r[0] = 0x0u;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
ST32((c->r[6] + (uint32_t)1396), c->r[3]); 
c->f[0].d = c->ps1[0] = 0x1.4083120000000p-2;
ST16((c->r[6] + (uint32_t)1430), c->r[0]); 
{ uint32_t ea = (c->r[6] + (uint32_t)1324); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)1136); STF32(ea, c->f[0].d); } 
L_802A9B6C:
c->r[3] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = 0x400u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[5] = 0x0u;
c->r[0] = c->r[3] & c->r[0];
c->r[3] = c->r[4] & c->r[5];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9CF8; }
c->r[3] = LD16((c->r[31] + (uint32_t)1430));
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[0] = c->r[3] + (uint32_t)-1;
ST16((c->r[31] + (uint32_t)1430), c->r[0]); 
c->cr[0] = FCMP(c->f[1].d, c->f[31].d);
{ uint32_t ea = (c->r[31] + (uint32_t)1324); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)976); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)968); STF32(ea, c->f[0].d); } 
if ((!CRB(2))) { goto L_802A9C7C; }
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[3] = 0x4000000u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = c->r[3] + (uint32_t)1024;
c->r[0] = c->r[0] & c->r[5];
c->r[3] = c->r[4] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[0] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A9C7C; }
c->r[0] = c->r[29] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9C0C; }
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
c->r[3] = c->r[31] + (uint32_t)272;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[31] + (uint32_t)608;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x802A9C0Cu; fn_800AA0A0(c);
L_802A9C0C:
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x40u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9C70; }
c->f[2].d = c->ps1[2] = 0x0.0p+0;
c->r[3] = c->r[28];
c->f[1].d = c->ps1[1] = 0x1.b800000000000p+5;
c->r[4] = c->r[1] + (uint32_t)8;
c->f[0].d = c->ps1[0] = 0x1.1800000000000p+6;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x802A9C58u; fn_802A8E30(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9C7C; }
c->f[1].d = c->ps1[1] = 0x1.9000000000000p+7;
c->r[3] = c->r[28];
c->lr = 0x802A9C6Cu; fn_802A8B9C(c);
goto L_802A9C7C;
L_802A9C70:
c->f[1].d = c->ps1[1] = 0x1.9000000000000p+7;
c->r[3] = c->r[28];
c->lr = 0x802A9C7Cu; fn_802A8BBC(c);
L_802A9C7C:
c->r[0] = LD16((c->r[31] + (uint32_t)1430));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802A9CF8; }
c->r[6] = LD32(c->r[28]);
c->r[3] = 0x10000u;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9CBC; }
c->r[0] = 0xFu;
ST8((c->r[6] + (uint32_t)1461), c->r[0]); 
L_802A9CBC:
c->r[3] = 0xDFFC0000u;
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)16383;
c->r[4] = LD32((c->r[6] + (uint32_t)1396));
c->r[0] = c->r[5] & c->r[0];
c->r[3] = 0xFFFFFBFFu;
ST32((c->r[6] + (uint32_t)1392), c->r[0]); 
c->r[3] = c->r[4] & c->r[3];
c->r[0] = 0x0u;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
ST32((c->r[6] + (uint32_t)1396), c->r[3]); 
c->f[0].d = c->ps1[0] = 0x1.4083120000000p-2;
ST16((c->r[6] + (uint32_t)1430), c->r[0]); 
{ uint32_t ea = (c->r[6] + (uint32_t)1324); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)1136); STF32(ea, c->f[0].d); } 
L_802A9CF8:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30];
c->lr = 0x802A9D04u; fn_802B16B0(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A9D44; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30];
c->lr = 0x802A9D18u; fn_802B16D0(c);
c->r[4] = c->r[3];
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)512));
c->r[0] = LD8((c->r[3] + (uint32_t)225));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_802A9D44; }
c->r[3] = c->r[30];
c->r[4] = c->r[4] & 0xFFu;
c->lr = 0x802A9D44u; fn_8022C138(c);
L_802A9D44:
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
c->r[0] = LD32((c->r[1] + (uint32_t)84));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)80;
RET();
}
static void fn_802A8E30(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)152); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = LD32(c->r[3]);
c->r[30] = c->r[4];
c->r[4] = LD32((c->r[31] + (uint32_t)240));
c->r[0] = LD32((c->r[4] + (uint32_t)4));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_802A8F80; }
{ uint32_t ea = (c->r[4] + (uint32_t)56); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)572); psq_load(c, ea, 0, 0, 0); }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)64); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)580); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[4].d, c->f[4].d, c->f[6].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[4], c->ps1[4], c->ps1[6])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[6]), v1 = (double)(float)(c->ps1[6]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A8F28; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A8EEC; }
c->f[3].u = c->f[5].u;
goto L_802A8F10;
L_802A8EEC:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[3].u = c->f[0].u;
L_802A8F10:
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 0, 1, 0); } 
L_802A8F28:
c->r[3] = c->r[1] + (uint32_t)80;
c->r[4] = c->r[31] + (uint32_t)776;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x802A8F38u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x802A8F40u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)780); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)776); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x802A8F68u; fn_80026AE0(c);
c->f[1].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->f[0].d = c->ps1[0] = 0x1.91eb860000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A8F88; }
c->r[3] = 0x0u;
goto L_802A92EC;
L_802A8F80:
c->r[3] = 0x0u;
goto L_802A92EC;
L_802A8F88:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[3] = c->r[1] + (uint32_t)56;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->r[4] = c->r[31] + (uint32_t)776;
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[1].d); } 
c->r[5] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[1].d); } 
c->lr = 0x802A8FACu; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A9030; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A8FF4; }
c->f[31].u = c->f[4].u;
goto L_802A9018;
L_802A8FF4:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802A9018:
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 0, 1, 0); } 
L_802A9030:
c->r[3] = c->r[1] + (uint32_t)44;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x802A9040u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[27].d, c->f[27].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[27], c->ps1[27], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A90C4; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A9088; }
c->f[30].u = c->f[4].u;
goto L_802A90AC;
L_802A9088:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802A90AC:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); } 
L_802A90C4:
c->r[3] = c->r[1] + (uint32_t)32;
c->r[4] = c->r[1] + (uint32_t)44;
c->r[5] = c->r[1] + (uint32_t)56;
c->lr = 0x802A90D4u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddRaceMAdd(c->f[26].d, c->f[26].d, c->f[2].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[26], c->ps1[26], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A9158; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A911C; }
c->f[29].u = c->f[4].u;
goto L_802A9140;
L_802A911C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_802A9140:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
L_802A9158:
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[0].d); } 
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)108); STF32(ea, c->f[8].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)124); STF32(ea, c->f[7].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[5].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)128); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)116); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)132); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)572); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)104); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)120); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)580); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)136); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32(c->r[3]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802A9200; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
goto L_802A920C;
L_802A9200:
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
L_802A920C:
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)572); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)580); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[0].d - c->f[3].d), v1 = (double)(float)(c->ps1[0] - c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 1, 1, 0); } 
if ((!CRB(0))) { goto L_802A925C; }
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.19999a0000000p+0;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
goto L_802A92D8;
L_802A925C:
c->f[0].d = c->ps1[0] = 0x1.5e00000000000p+9;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A927C; }
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.6666660000000p-1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
goto L_802A92D8;
L_802A927C:
c->f[0].d = c->ps1[0] = 0x1.c200000000000p+9;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A929C; }
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
goto L_802A92D8;
L_802A929C:
c->f[0].d = c->ps1[0] = 0x1.2c00000000000p+10;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A92BC; }
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.e666660000000p-1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
goto L_802A92D8;
L_802A92BC:
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+10;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A92D8; }
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.cccccc0000000p-1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
L_802A92D8:
c->r[3] = c->r[1] + (uint32_t)92;
c->r[4] = c->r[1] + (uint32_t)68;
c->r[5] = c->r[31] + (uint32_t)608;
c->lr = 0x802A92E8u; fn_800AA0A0(c);
c->r[3] = 0x1u;
L_802A92EC:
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
{ uint32_t ea = (c->r[1] + (uint32_t)152); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)260));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)256;
RET();
}
static void fn_802A8B9C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->lr = 0x802A8BACu; fn_802A8BBC(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802A8BBC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-128); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 30, 0, 0); } 
ST32((c->r[1] + (uint32_t)92), c->r[31]); 
c->r[31] = LD32(c->r[3]);
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_802A8D40; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[3].d = c->ps1[3] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[3].d);
if ((!CRB(1))) { goto L_802A8CA0; }
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
c->r[3] = c->r[1] + (uint32_t)56;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)616); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)608); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[4].d); } 
{ double v = (double)(float)(c->f[1].d / c->f[2].d); c->f[30].d = v; c->ps1[30] = v;  }
c->lr = 0x802A8C28u; fn_800AA4A0(c);
{ double v = (double)(float)(c->f[30].d - c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A8DE4; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)608); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[31].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)616); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.f5c2900000000p-1;
{ uint32_t ea = (c->r[31] + (uint32_t)608); psq_load(c, ea, 4, 0, 0); }
{ double v = (double)(float)(c->f[3].d / c->f[31].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d / c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[3].d); } 
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
{ double v0 = (double)(float)(c->f[4].d + c->f[1].d), v1 = (double)(float)(c->ps1[4] + c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)608); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)616); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
goto L_802A8DE4;
L_802A8CA0:
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
c->r[3] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)616); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)608); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[4].d); } 
{ double v = (double)(float)(c->f[1].d / c->f[2].d); c->f[31].d = v; c->ps1[31] = v;  }
c->lr = 0x802A8CCCu; fn_800AA4A0(c);
{ double v = (double)(float)(c->f[31].d - c->f[1].d); c->f[30].d = v; c->ps1[30] = v;  }
c->f[4].d = c->ps1[4] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[30].d, c->f[4].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A8DE4; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[30].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)608); psq_load(c, ea, 5, 0, 0); }
{ double v = (double)(float)(c->f[1].d / c->f[30].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[0].d / c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[3].d); } 
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 0, 1, 0); } 
{ double v0 = (double)(float)(c->f[5].d + c->f[1].d), v1 = (double)(float)(c->ps1[5] + c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)608); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)616); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
goto L_802A8DE4;
L_802A8D40:
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
c->r[3] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)616); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[3].d / c->f[2].d); c->f[31].d = v; c->ps1[31] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); } 
c->lr = 0x802A8D70u; fn_800AA4A0(c);
{ double v = (double)(float)(c->f[31].d - c->f[1].d); c->f[30].d = v; c->ps1[30] = v;  }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[30].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A8DE4; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)608); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[30].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)616); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.ff7cee0000000p-1;
{ uint32_t ea = (c->r[31] + (uint32_t)608); psq_load(c, ea, 4, 0, 0); }
{ double v = (double)(float)(c->f[3].d / c->f[30].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d / c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[3].d); } 
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
{ double v0 = (double)(float)(c->f[4].d + c->f[1].d), v1 = (double)(float)(c->ps1[4] + c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)608); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)616); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)616); psq_store(c, ea, 0, 1, 0); } 
L_802A8DE4:
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(0))) { goto L_802A8E0C; }
{ uint32_t ea = (c->r[31] + (uint32_t)740); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A8E0C; }
c->f[0].d = c->ps1[0] = 0x1.1dcf1e0000000p-5;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[0].d); } 
L_802A8E0C:
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[30].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)132));
c->r[31] = LD32((c->r[1] + (uint32_t)92));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)128;
RET();
}
static void fn_802A6FA0(CPU* c) {
c->r[4] = LD32(c->r[3]);
c->r[3] = LD32((c->r[4] + (uint32_t)216));
c->r[0] = LD8((c->r[3] + (uint32_t)4));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A6FBC; }
c->f[0].d = c->ps1[0] = 0x1.6666660000000p-1;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_802A6FBC:
c->r[7] = LD32((c->r[4] + (uint32_t)1396));
c->r[0] = 0x0u;
c->r[8] = LD32((c->r[4] + (uint32_t)1392));
c->r[3] = 0x8u;
c->r[6] = c->r[7] & c->r[0];
c->r[3] = c->r[8] & c->r[3];
c->r[5] = c->r[3] ^ c->r[0];
c->r[3] = c->r[6] ^ c->r[0];
c->r[3] = c->r[5] | c->r[3]; SET_CR0(c->r[3]);
if ((CRB(2))) { goto L_802A6FEC; }
c->f[1].d = c->ps1[1] = 0x1.4000000000000p+4;
RET();
L_802A6FEC:
c->r[3] = 0x10000u;
c->r[5] = c->r[6] ^ c->r[0];
c->r[6] = c->r[3] + (uint32_t)-28672;
c->r[6] = c->r[8] & c->r[6];
c->r[6] = c->r[6] ^ c->r[0];
c->r[5] = c->r[6] | c->r[5]; SET_CR0(c->r[5]);
if ((!CRB(2))) { goto L_802A7030; }
c->r[4] = 0x200u;
c->r[3] = c->r[8] & c->r[0];
c->r[4] = c->r[7] & c->r[4];
c->r[3] = c->r[3] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) RET();
c->f[0].d = c->ps1[0] = 0x1.4ccccc0000000p+0;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
RET();
L_802A7030:
ST16((c->r[4] + (uint32_t)1438), c->r[0]); 
c->r[6] = 0xFFFFFFFFu;
c->r[7] = 0xFFFFFDFFu;
c->r[5] = 0x1000u;
c->r[9] = LD32((c->r[4] + (uint32_t)1392));
c->r[8] = LD32((c->r[4] + (uint32_t)1396));
c->r[6] = c->r[9] & c->r[6];
ST32((c->r[4] + (uint32_t)1392), c->r[6]); 
c->r[6] = c->r[8] & c->r[7];
ST32((c->r[4] + (uint32_t)1396), c->r[6]); 
c->r[8] = LD32((c->r[4] + (uint32_t)1396));
c->r[9] = LD32((c->r[4] + (uint32_t)1392));
c->r[7] = c->r[8] & c->r[0];
c->r[5] = c->r[9] & c->r[5];
c->r[6] = c->r[5] ^ c->r[0];
c->r[5] = c->r[7] ^ c->r[0];
c->r[5] = c->r[6] | c->r[5]; SET_CR0(c->r[5]);
if ((CRB(2))) { goto L_802A7080; }
c->f[1].d = c->ps1[1] = 0x1.9000000000000p+7;
RET();
L_802A7080:
c->r[6] = 0x20000000u;
c->r[5] = c->r[7] ^ c->r[0];
c->r[6] = c->r[9] & c->r[6];
c->r[6] = c->r[6] ^ c->r[0];
c->r[5] = c->r[6] | c->r[5]; SET_CR0(c->r[5]);
if ((CRB(2))) { goto L_802A70C4; }
c->r[0] = LD8((c->r[4] + (uint32_t)1476));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802A70B4; }
c->f[1].d = c->ps1[1] = 0x1.8ccccc0000000p+0;
{ uint32_t ea = (c->r[4] + (uint32_t)1008); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
RET();
L_802A70B4:
c->f[1].d = c->ps1[1] = 0x1.7333340000000p+0;
{ uint32_t ea = (c->r[4] + (uint32_t)1008); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
RET();
L_802A70C4:
c->r[6] = 0x20000u;
c->r[5] = c->r[7] ^ c->r[0];
c->r[6] = c->r[6] + (uint32_t)16384;
c->r[6] = c->r[9] & c->r[6];
c->r[6] = c->r[6] ^ c->r[0];
c->r[5] = c->r[6] | c->r[5]; SET_CR0(c->r[5]);
if ((CRB(2))) { goto L_802A710C; }
c->r[0] = LD8((c->r[4] + (uint32_t)1476));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802A70FC; }
c->f[1].d = c->ps1[1] = 0x1.3333340000000p+0;
{ uint32_t ea = (c->r[4] + (uint32_t)1008); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
RET();
L_802A70FC:
c->f[1].d = c->ps1[1] = 0x1.4ccccc0000000p+0;
{ uint32_t ea = (c->r[4] + (uint32_t)1008); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
RET();
L_802A710C:
c->r[5] = 0x400u;
c->r[6] = c->r[9] & c->r[0];
c->r[5] = c->r[8] & c->r[5];
c->r[6] = c->r[6] ^ c->r[0];
c->r[5] = c->r[5] ^ c->r[0];
c->r[5] = c->r[6] | c->r[5]; SET_CR0(c->r[5]);
if ((CRB(2))) { goto L_802A7138; }
c->f[1].d = c->ps1[1] = 0x1.e666660000000p+0;
{ uint32_t ea = (c->r[4] + (uint32_t)1008); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
RET();
L_802A7138:
c->r[5] = c->r[9] & c->r[3];
c->r[3] = c->r[7] ^ c->r[0];
c->r[0] = c->r[5] ^ c->r[0];
c->r[3] = c->r[0] | c->r[3]; SET_CR0(c->r[3]);
if ((CRB(2))) RET();
{ uint32_t ea = (c->r[4] + (uint32_t)1008); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
RET();
}
static void fn_802A272C(CPU* c) {
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[0].d = 0x1.0624dd2f1a9fcp-10;
{ double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddRaceMAdd(c->f[2].d, c->f[1].d, c->f[3].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) RET();
c->f[0].d = -0x1.0624dd2f1a9fcp-10;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) RET();
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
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
static inline double dd518mul25(double x){uint64_t v;__builtin_memcpy(&v,&x,8);v=(v&0xfffffffff8000000ULL)+(v&0x8000000ULL);__builtin_memcpy(&x,&v,8);return x;}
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
{ double v = ddCameraGekkoSeedForView(c->f[1].d); c->f[0].d = v;  }
c->f[3].d = c->ps1[3] = 0x1.8000000000000p+1;
{ double v = (double)(float)(c->f[0].d * dd518mul25(c->f[0].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(-ddRaceMAdd(c->f[2].d, c->f[1].d, -c->f[3].d)); c->f[2].d = v; c->ps1[2] = v;  }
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
{ double v0 = (double)(float)(ddRaceMAdd(c->f[0].d, c->f[3].d, -c->f[4].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[0], c->ps1[3], -c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[0].d, c->f[6].d, -c->f[7].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[0], c->ps1[6], -c->ps1[7])); c->f[8].d = v0; c->ps1[8] = v1;  }
{ double v0 = c->ps1[5], v1 = c->ps1[5]; c->f[9].d = v0; c->ps1[9] = v1; }
{ double v0 = c->f[5].d, v1 = c->ps1[8]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } 
{ double v0 = -c->f[10].d, v1 = -c->ps1[10]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 10, 0, 0); } 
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
{ double v0 = (double)(float)(ddRaceMAdd(c->f[1].d, c->f[7].d, c->f[8].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[1], c->ps1[7], c->ps1[8])); c->f[9].d = v0; c->ps1[9] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } 
{ double v0 = (double)(float)(ddRaceMAdd(c->f[3].d, c->f[7].d, c->f[10].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[3], c->ps1[7], c->ps1[10])); c->f[11].d = v0; c->ps1[11] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 11, 1, 0); } 
{ double v0 = (double)(float)(ddRaceMAdd(c->f[5].d, c->f[7].d, c->f[12].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[5], c->ps1[7], c->ps1[12])); c->f[13].d = v0; c->ps1[13] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 13, 1, 0); } 
RET();
}
static __attribute__((noinline)) void apply(KartStrat*self){
    alignas(16) u8 stk[1792];CPU v={};v.r[1]=p32(stk+sizeof(stk)-32);v.r[3]=p32(self);fn_802A77D0(&v);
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
extern "C" __attribute__((noinline)) void ddPhysicalSpeedTick(KartStrat* self){ddspeedforce::apply(self);}

// The race-state inlined calculator writes horizontal/3-D magnitudes *only*.
// Final movement receives separate course, suspension, and Chain Chomp inputs.
namespace ddspeedforce {
static void fn_802BB880(CPU*c){p<KartItem>(c->r[3])->ReleseWanWan();}
static void fn_802BB960(CPU*c){c->r[3]=p<KartItem>(c->r[3])->CompulsionReleseWanWan();}
static uint32_t packed(CPU*c){uint32_t x=0;for(unsigned j=0;j<8;j++)x=(x<<4)|(c->cr[j]&15);return x;}
#define GET_CR() packed(c)
#define SET_CR0(v) (c->cr[0]=CMPS((int32_t)(v),0))
#define CRB(n) ((c->cr[(n)>>2]>>(3-((n)&3)))&1)
#define SET_CRB(n,v) (c->cr[(n)>>2]=(c->cr[(n)>>2]&~(8>>((n)&3)))|(((v)&1)<<(3-((n)&3))))
#define RET() return
#define ROTL(x,n) (((uint32_t)(x)<<(n))|((uint32_t)(x)>>((32-(n))&31)))
static void fn_802A5430(CPU*);
static void fn_802A2270(CPU*);
static inline float ddPlus182(float x,float y){
     float r;
     __asm__("vadd.f32 %0,%1,%2":"=t"(r):"t"(x),"t"(y));
     return r;
 }
 static void fn_802A5430(CPU* c) {
// ddDispatch142: private SP+8 and SP+20 vectors only. finish discards registers.
// B182: finish provides two private vectors at +8 and +20.
 // The three mfcr results are each immediately narrowed to bit 29.
 // Only the just-written CR0 can contribute; do not read CR1..7.
c->r[31] = LD32(c->r[3]);
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[4] = c->r[31] + (uint32_t)644;
{ uint32_t ea = (c->r[31] + (uint32_t)628); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)624); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)620); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)608); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)620); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)624); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)628); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)620); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)628); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->f[2].d); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[2].d), v1 = (double)(float)(c->ps1[0] * c->f[2].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)620); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)628); psq_store(c, ea, 0, 1, 0); } 
c->r[3] = LD32((c->r[31] + (uint32_t)188));
{ uint32_t ea = c->r[4]; psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[4]; psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)668); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)676); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[4]; psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)788); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)796); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)688); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
c->r[0] = uint32_t(c->cr[0]) << 28;
{ uint32_t ea = (c->r[31] + (uint32_t)680); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = ROTL(c->r[0], 3) & 0x1u;
c->r[0] = c->r[0] ^ 0x1u;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
c->r[5] = c->r[0] & 0xFFu;
c->r[0] = uint32_t(c->cr[0]) << 28;
{ uint32_t ea = (c->r[31] + (uint32_t)684); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = ROTL(c->r[0], 3) & 0x1u;
c->r[0] = c->r[0] ^ 0x1u;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
c->r[3] = c->r[0] & 0xFFu;
c->r[0] = uint32_t(c->cr[0]) << 28;
c->r[0] = ROTL(c->r[0], 3) & 0x1u;
c->r[0] = c->r[0] ^ 0x1u;
c->r[0] = c->r[0] & 0xFFu;
c->r[0] = c->r[3] | c->r[0];
c->r[0] = c->r[5] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A5628; }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[31] + (uint32_t)680;
{ uint32_t ea = (c->r[31] + (uint32_t)620); psq_load(c, ea, 0, 0, 0); }
c->r[5] = c->r[1] + (uint32_t)20;
{ double v0 = (double)(float)ddPlus182(c->f[0].d, c->f[1].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)628); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802A5590u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)20;
c->lr = 0x802A5598u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)684); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)648); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[31] + (uint32_t)680); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)644); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x802A55C0u; fn_80026AE0(c);
c->f[1].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->f[0].d = c->ps1[0] = 0x1.389aaa0000000p+1;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A55EC; }
{ uint32_t ea = (c->r[31] + (uint32_t)680); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)620); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)684); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)624); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)688); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)628); STF32(ea, c->f[0].d); } 
goto L_802A5668;
L_802A55EC:
{ uint32_t ea = (c->r[31] + (uint32_t)644); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)620); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)648); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)624); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)652); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)628); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)620); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)680); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)ddPlus182(c->f[1].d, c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)620); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)628); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)688); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)628); psq_store(c, ea, 0, 1, 0); } 
goto L_802A5668;
L_802A5628:
{ uint32_t ea = (c->r[31] + (uint32_t)620); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)620); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)628); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)628); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)620); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)680); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)620); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)628); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)688); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)628); psq_store(c, ea, 0, 1, 0); } 
L_802A5668:
{ uint32_t ea = (c->r[31] + (uint32_t)1004); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[28].u = c->f[1].u;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A569C; }
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802A5684u; fn_8018078C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A5698; }
c->r[0] = LD32((c->r[31] + (uint32_t)1420));
c->cr[0] = CMPU(c->r[0], 0x7u);
if ((!CRB(2))) { goto L_802A569C; }
L_802A5698:
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
L_802A569C:
c->r[0] = LD32((c->r[31] + (uint32_t)1412));
switch(c->r[0]){
case 0: goto L_802A571C;
case 1: goto L_802A56C0;
case 2: goto L_802A56C8;
case 3: goto L_802A56C8;
case 4: goto L_802A56D0;
case 5: goto L_802A56D0;
case 6: goto L_802A56D0;
case 7: goto L_802A571C;
case 8: goto L_802A56F4;
case 9: goto L_802A56FC;
case 10: goto L_802A571C;
case 11: goto L_802A571C;
case 12: goto L_802A5708;
case 13: goto L_802A56EC;
case 14: goto L_802A5714;
case 15: goto L_802A56EC;
case 16: goto L_802A56D8;
case 17: goto L_802A56E4;
case 18: goto L_802A56C0;
default:goto L_802A571C;
}
L_802A56C0:
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_802A571C;
L_802A56C8:
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_802A571C;
L_802A56D0:
{ uint32_t ea = (c->r[31] + (uint32_t)1008); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_802A571C;
L_802A56D8:
c->r[3] = LD32((c->r[31] + (uint32_t)228));
{ uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_802A571C;
L_802A56E4:
c->f[28].d = c->ps1[28] = 0x1.7c00000000000p+7;
goto L_802A571C;
L_802A56EC:
c->f[28].d = c->ps1[28] = 0x1.9000000000000p+7;
goto L_802A571C;
L_802A56F4:
c->f[28].d = c->ps1[28] = 0x1.e000000000000p+5;
goto L_802A571C;
L_802A56FC:
c->r[3] = LD32((c->r[31] + (uint32_t)180));
{ uint32_t ea = (c->r[3] + (uint32_t)136); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_802A571C;
L_802A5708:
c->r[3] = LD32((c->r[31] + (uint32_t)184));
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
goto L_802A571C;
L_802A5714:
c->r[3] = LD32((c->r[31] + (uint32_t)188));
{ uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
L_802A571C:
{ uint32_t ea = (c->r[31] + (uint32_t)624); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
c->r[3] = c->r[31] + (uint32_t)620;
c->lr = 0x802A5728u; fn_800AA4A0(c);
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
{ double v = (double)(float)(c->f[28].d / c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(1))) { goto L_802A5760; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A5760; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[30].d = v; c->ps1[30] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)620); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)628); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)620); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)628); psq_store(c, ea, 0, 1, 0); } 
L_802A5760:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)692); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802A5788; }
{ uint32_t ea = (c->r[31] + (uint32_t)696); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802A5788; }
{ uint32_t ea = (c->r[31] + (uint32_t)700); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(2))) { goto L_802A5910; }
L_802A5788:
c->r[3] = LD32((c->r[31] + (uint32_t)244));
c->lr = 0x802A5790u; fn_802BB960(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A57D8; }
c->r[3] = LD32((c->r[31] + (uint32_t)244));
c->lr = 0x802A57A0u; fn_802BB880(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)676); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)672); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)668); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)688); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)684); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)680); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)652); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)648); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)644); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)700); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)696); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)692); STF32(ea, c->f[0].d); } 
goto L_802A5944;
L_802A57D8:
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = 0x400u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A58A8; }
c->r[3] = c->r[31] + (uint32_t)692;
c->r[4] = c->r[31] + (uint32_t)680;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x802A5810u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x802A5818u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)696); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)684); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[31] + (uint32_t)692); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)680); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(ddRaceMAdd(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(ddRaceMAdd(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x802A5840u; fn_80026AE0(c);
c->f[1].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->f[0].d = c->ps1[0] = 0x1.be939e0000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A5870; }
c->r[3] = c->r[31] + (uint32_t)692;
c->lr = 0x802A5858u; fn_800AA4A0(c);
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802A5870; }
c->r[3] = LD32((c->r[31] + (uint32_t)244));
c->lr = 0x802A5870u; fn_802BB880(c);
L_802A5870:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)676); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)672); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)668); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)688); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)684); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)680); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)652); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)648); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)644); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)700); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)696); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)692); STF32(ea, c->f[0].d); } 
goto L_802A5944;
L_802A58A8:
c->r[3] = c->r[31] + (uint32_t)620;
{ uint32_t ea = (c->r[31] + (uint32_t)692); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)700); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)624); STF32(ea, c->f[0].d); } 
c->lr = 0x802A58D8u; fn_800AA4A0(c);
c->f[2].d = c->ps1[2] = 0x1.725ed00000000p+6;
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(1))) { goto L_802A590C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A590C; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[29].d = v; c->ps1[29] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)620); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)628); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)620); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)628); psq_store(c, ea, 0, 1, 0); } 
L_802A590C:
{ uint32_t ea = (c->r[31] + (uint32_t)624); STF32(ea, c->f[31].d); } 
L_802A5910:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)676); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)672); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)668); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)688); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)684); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)680); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)652); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)648); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)644); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)700); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)696); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)692); STF32(ea, c->f[0].d); } 
L_802A5944:
RET();
}
static void fn_802A2270(CPU* c) {
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A2294; }
{ double v = 1.0 / sqrt(c->f[1].d); c->f[0].d = v;  }
{ double v = c->f[1].d * c->f[0].d; c->f[0].d = v;  }
{ double v = (double)(float)c->f[0].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
L_802A2294:
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_calc_inline(CPU* c) {
c->r[29] = LD32(c->r[29]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)616); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)612); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ double v = (double)(float)(c->f[29].d + c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AAA5Cu; fn_802A2270(c);
{ double v = (double)(float)(ddRaceMAdd(c->f[31].d, c->f[31].d, c->f[29].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802AAA70u; fn_802A2270(c);
{ uint32_t ea = (c->r[29] + (uint32_t)1096); STF32(ea, c->f[1].d); } 
}
template<void(*F)(CPU*)> static __attribute__((noinline)) void finish(KartStrat*s){
    if constexpr(F==fn_802A5430){
        alignas(16) u8 scratch[32]; CPU x;
        x.r[1]=p32(scratch);x.r[3]=p32(s);F(&x);
    }else{
        alignas(16) u8 stack[144];CPU x={};x.r[1]=p32(stack+sizeof(stack)-32);x.r[3]=p32(s);x.r[29]=p32(s);F(&x);
    }
}
}
#undef GET_CR
#undef SET_CR0
#undef CRB
#undef SET_CRB
#undef RET
#undef ROTL
extern "C" __attribute__((noinline)) void ddPhysicalDisplacement(KartStrat*s){ddspeedforce::finish<ddspeedforce::fn_802A5430>(s);}
extern "C" __attribute__((noinline)) void ddPhysicalSpeedCache(KartStrat*s){ddspeedforce::finish<ddspeedforce::fn_calc_inline>(s);}

#if defined(__arm__) && defined(__VFP_FP__)
__asm__(".set memset,ddLocalSpanFill");
#endif
