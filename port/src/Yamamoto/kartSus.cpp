// All 21 chassis: initialization, history filtering, wheel-normal and tire
// impulse are continuous native state; do not approximate with pre-baked
// friction constants. Four real control points per wheel, like PAL NormalInit.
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
extern "C" double ddCameraGekkoSeedForView(double);
extern "C" double ddCamGekkoSeedSquare(double);
#include "Sato/GeographyObjMgr.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartCamera.h"
extern "C" unsigned ddSampleCount30,ddReuseCount30,ddFar135[8];
inline __attribute__((always_inline)) bool CrsGround::floor190(const JGeometry::TVec3f &p) const{
    auto g=mGround;
    if(!g || !(mNormal.y>.98f) || mAttribute!=Attr_1 || mGeoObj || mCourse->isShaking())return false;
    auto mgr=GetGeoObjMgr();
    if(!mgr || mgr->viewLists[3].getFirst() || mgr->viewLists[2].getFirst())return false;
    auto vertices=mCourse->getCrsData()->getVertexTable();
    for(unsigned j=0;j<3;j++){
        const auto &a=vertices[g->pointIndices[j]],&b=vertices[g->pointIndices[(j+1)%3]];
        float x=b.x-a.x,z=b.z-a.z;
        if(!(z*(p.x-a.x)-x*(p.z-a.z)>112.f*(__builtin_fabsf(x)+__builtin_fabsf(z))))return false;
    }
    return true;
}
namespace ddwheel {
// The pinned ARM11 libm fma is exactly VMLA.F64 (+ a register move and return).
// Keep that very same instruction, source-operand order, rounding & flags; avoid
// call ABI spills inside the wheel path. Do not substitute a float multiplication,
// hardware VFMA, or an algebraically reassociated expression.
static inline __attribute__((always_inline)) double ddWheelMAdd(double a,double b,double z){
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
static void fn_8017EA84(CPU*c){SELF(CrsGround)->reset();}
static void fn_8017EB5C(CPU*c){SELF(CrsGround)->search(*p<JGeometry::TVec3f>(R(4)),*p<JGeometry::TVec3f>(R(5)));}
static void fn_80180370(CPU*c){c->f[1].d=SELF(CrsGround)->getHeight();}
static void fn_80180378(CPU*c){SELF(CrsGround)->getNormal(p<JGeometry::TVec3f>(R(4)));}
static void fn_8018045C(CPU*c){R(3)=SELF(CrsGround)->getSplashCode();}
static void fn_802A10F0(CPU*);
static void fn_802A0A60(CPU*);
static void fn_800AA04C(CPU*);
static void fn_802A0CF4(CPU*);
static void fn_802A2880(CPU*);
static void fn_802A2DAC(CPU*);
static void fn_802A197C(CPU*);
static void fn_80298B1C(CPU*);
static void fn_800AA504(CPU*);
static void fn_800AA4A0(CPU*);
static void fn_802A21D0(CPU*);
static void fn_802A272C(CPU*);
static void fn_802A2AA8(CPU*);
static void fn_80299570(CPU*);
static void fn_802A2900(CPU*);
static void fn_802A3AF4(CPU*);
static void fn_802A20DC(CPU*);
static void fn_802A2190(CPU*);
static void fn_8029938C(CPU*);
static void fn_802A2270(CPU*);
static void fn_802A212C(CPU*);
static void fn_802A25CC(CPU*);
static void fn_802A2424(CPU*);
static void fn_802A20CC(CPU*);
static void fn_802A2964(CPU*);
static void fn_802A2A2C(CPU*);
static const uint32_t table_8036b140[18]={0x802a1e64u,0x802a1e5cu,0x802a1e74u,0x802a1e64u,0x802a1e6cu,0x802a1e74u,0x802a1e74u,0x802a1e74u,0x802a1e74u,0x802a1e74u,0x802a1e74u,0x802a1e64u,0x802a1e64u,0x802a1e74u,0x802a1e74u,0x802a1e74u,0x802a1e74u,0x802a1e64u};
static const uint32_t wheel_80345d38[12]={0x3f800000u,0x0u,0x0u,0x0u,0x0u,0x3f800000u,0x0u,0x0u,0x0u,0x0u,0x3f800000u,0x0u};
static const uint32_t wheel_80345d68[12]={0x3f800000u,0x0u,0x0u,0x0u,0x0u,0x3f800000u,0x0u,0x0u,0x0u,0x0u,0x3f800000u,0x0u};
static const uint32_t wheel_80345d98[12]={0x3f800000u,0x0u,0x0u,0x0u,0x0u,0x3f800000u,0x0u,0x0u,0x0u,0x0u,0x3f800000u,0x0u};
static const uint32_t wheel_80345dc8[12]={0x3f800000u,0x0u,0x0u,0x0u,0x0u,0x3f800000u,0x0u,0x0u,0x0u,0x0u,0x3f800000u,0x0u};
static const uint32_t wheel_8036ba34[21]={0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u,0x40600000u};
static void fn_802A10F0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
c->r[0] = 0x6u;
c->r[5]=p32(wheel_80345d98);
c->r[6] = c->r[1] + (uint32_t)4;
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[4];
c->r[30] = c->r[3];
c->r[4] = c->r[5] + (uint32_t)-4;
c->ctr = c->r[0];
L_802A1120:
c->r[3] = LD32((c->r[4] + (uint32_t)4));
{ uint32_t ea = (c->r[4] + (uint32_t)8); c->r[0] = LD32(ea); c->r[4] = ea; }
ST32((c->r[6] + (uint32_t)4), c->r[3]); 
{ uint32_t ea = (c->r[6] + (uint32_t)8); ST32(ea, c->r[0]); c->r[6] = ea; } 
c->ctr--; if ((c->ctr != 0)) {  goto L_802A1120; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[3] = 0x0u;
c->r[0] = 0xFFu;
c->r[4] = c->r[30] + (uint32_t)296;
{ uint32_t ea = (c->r[30] + (uint32_t)168); STF32(ea, c->f[0].d); } 
c->r[5] = c->r[1] + (uint32_t)8;
c->r[6] = c->r[30] + (uint32_t)192;
{ uint32_t ea = (c->r[30] + (uint32_t)172); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)176); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)180); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)188); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)252); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)256); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)260); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)264); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)268); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)276); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)632); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)636); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)640); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)280); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)284); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)656); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)660); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)664); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)668); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)288); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)680); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)684); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)688); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)696); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)692); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)708); STF32(ea, c->f[0].d); } 
ST32((c->r[30] + (uint32_t)292), c->r[3]); 
{ uint32_t ea = (c->r[30] + (uint32_t)704); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)700); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)652); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)648); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)644); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)200); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)196); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)192); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)212); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)208); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)204); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)224); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)220); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)216); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)236); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)232); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)228); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)248); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)244); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)240); STF32(ea, c->f[0].d); } 
ST8((c->r[30] + (uint32_t)676), c->r[0]); 
c->r[3]=p32(GetKartCtrl());
c->lr = 0x802A121Cu; fn_802A2880(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)344;
c->r[5] = c->r[1] + (uint32_t)8;
c->r[6] = c->r[30] + (uint32_t)192;
c->lr = 0x802A1230u; fn_802A2880(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)392;
c->r[5] = c->r[1] + (uint32_t)8;
c->r[6] = c->r[30] + (uint32_t)192;
c->lr = 0x802A1244u; fn_802A2880(c);
c->r[3] = c->r[30];
c->r[4] = c->r[31];
c->lr = 0x802A1250u; fn_802A0CF4(c);
c->r[3] = c->r[30];
c->r[4] = c->r[31];
c->lr = 0x802A125Cu; fn_802A0A60(c);
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_802A0A60(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[30] = c->r[4];
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[31] + (uint32_t)192;
{ uint32_t ea = (c->r[3] + (uint32_t)324); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)252); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)176); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)308); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)260); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)340); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[3] + (uint32_t)12));
c->r[3] = c->r[3] + (uint32_t)272;
c->lr = 0x802A0ABCu; fn_800AA04C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)192); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31] + (uint32_t)20;
{ uint32_t ea = (c->r[31] + (uint32_t)204); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)196); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)208); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)200); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)212); STF32(ea, c->f[0].d); } 
c->lr = 0x802A0ADCu; fn_8017EA84(c);
c->r[4] = c->r[31] + (uint32_t)192;
c->r[3] = c->r[31] + (uint32_t)20;
c->r[5] = c->r[4];
c->lr = 0x802A0AECu; fn_8017EB5C(c);
c->r[3] = c->r[31] + (uint32_t)20;
c->lr = 0x802A0AF4u; fn_80180370(c);
{ uint32_t ea = (c->r[31] + (uint32_t)288); STF32(ea, c->f[1].d); } 
c->r[3] = c->r[31] + (uint32_t)20;
c->r[4] = c->r[31] + (uint32_t)228;
c->lr = 0x802A0B04u; fn_80180378(c);
c->r[3] = LD32((c->r[31] + (uint32_t)56));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802A0B1C; }
c->r[0] = LD32((c->r[3] + (uint32_t)268));
ST32((c->r[31] + (uint32_t)712), c->r[0]); 
goto L_802A0B24;
L_802A0B1C:
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)712), c->r[0]); 
L_802A0B24:
{ uint32_t ea = (c->r[31] + (uint32_t)308); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[31] + (uint32_t)260); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = c->r[31] + (uint32_t)192;
{ uint32_t ea = (c->r[31] + (uint32_t)340); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)12));
c->r[3] = c->r[3] + (uint32_t)272;
c->lr = 0x802A0B58u; fn_800AA04C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)288); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = CMPS((int32_t)c->r[30], 1);
{ uint32_t ea = (c->r[31] + (uint32_t)196); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)12));
c->r[0] = LD32((c->r[3] + (uint32_t)1448));
if ((CRB(2))) { goto L_802A0B78; }
c->cr[0] = CMPS((int32_t)c->r[30], 0);
if ((!CRB(2))) { goto L_802A0BF4; }
L_802A0B78:
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[4]=p32(BodyOpData);
{ uint32_t ea = (c->r[31] + (uint32_t)176); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = LD32((c->r[4] + c->r[0]));
{ uint32_t ea = (c->r[31] + (uint32_t)252); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)228); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(-ddWheelMAdd(c->f[2].d, c->f[1].d, -c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)192); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)192); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[4] + c->r[0]));
{ uint32_t ea = (c->r[31] + (uint32_t)176); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)252); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)232); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(-ddWheelMAdd(c->f[2].d, c->f[1].d, -c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)196); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)196); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[4] + c->r[0]));
{ uint32_t ea = (c->r[31] + (uint32_t)176); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)252); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)236); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(-ddWheelMAdd(c->f[2].d, c->f[1].d, -c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)200); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)200); STF32(ea, c->f[0].d); } 
goto L_802A0C6C;
L_802A0BF4:
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[4]=p32(BodyOpData);
{ uint32_t ea = (c->r[31] + (uint32_t)176); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = LD32((c->r[4] + c->r[0]));
{ uint32_t ea = (c->r[31] + (uint32_t)252); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)228); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(-ddWheelMAdd(c->f[2].d, c->f[1].d, -c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)192); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)192); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[4] + c->r[0]));
{ uint32_t ea = (c->r[31] + (uint32_t)176); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)252); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)232); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(-ddWheelMAdd(c->f[2].d, c->f[1].d, -c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)196); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)196); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[4] + c->r[0]));
{ uint32_t ea = (c->r[31] + (uint32_t)176); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)252); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)236); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(-ddWheelMAdd(c->f[2].d, c->f[1].d, -c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)200); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)200); STF32(ea, c->f[0].d); } 
L_802A0C6C:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)644); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)648); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)652); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)192); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)120); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)196); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)124); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)200); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)128); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)192); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)196); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)136); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)200); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)140); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)192); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)144); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)196); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)148); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)200); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)152); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)192); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)156); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)196); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)160); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)200); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)164); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static __attribute__((noinline)) void fn_800AA04C(CPU* c) {
{ uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(ddWheelMAdd(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 8, 0, 0); }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 9, 0, 0); }
{ double v0 = (double)(float)(c->f[8].d * c->f[0].d), v1 = (double)(float)(c->ps1[8] * c->ps1[0]); c->f[10].d = v0; c->ps1[10] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 6, 1, 0); } 
{ double v0 = (double)(float)(ddWheelMAdd(c->f[9].d, c->f[1].d, c->f[10].d)), v1 = (double)(float)(ddWheelMAdd(c->ps1[9], c->ps1[1], c->ps1[10])); c->f[11].d = v0; c->ps1[11] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[11].d + c->ps1[11]), v1 = (double)(float)(c->ps1[12]); c->f[12].d = v0; c->ps1[12] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 12, 1, 0); } 
{ double v0 = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(ddWheelMAdd(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 6, 1, 0); } 
RET();
}
static inline __attribute__((always_inline)) void wheelTransform129(CPU* c) {
{ uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(ddWheelMAdd(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 8, 0, 0); }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 9, 0, 0); }
{ double v0 = (double)(float)(c->f[8].d * c->f[0].d), v1 = (double)(float)(c->ps1[8] * c->ps1[0]); c->f[10].d = v0; c->ps1[10] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 6, 1, 0); } 
{ double v0 = (double)(float)(ddWheelMAdd(c->f[9].d, c->f[1].d, c->f[10].d)), v1 = (double)(float)(ddWheelMAdd(c->ps1[9], c->ps1[1], c->ps1[10])); c->f[11].d = v0; c->ps1[11] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[11].d + c->ps1[11]), v1 = (double)(float)(c->ps1[12]); c->f[12].d = v0; c->ps1[12] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 12, 1, 0); } 
{ double v0 = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(ddWheelMAdd(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 6, 1, 0); } 
RET();
}
static void fn_802A0CF4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-144); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
;
ST32((c->r[1] + (uint32_t)148), c->r[0]); 
c->r[0] = 0x6u;
c->r[5]=p32(wheel_80345d38);
c->r[6] = c->r[1] + (uint32_t)64;
{ uint32_t ea = (c->r[1] + (uint32_t)124); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); } 
c->r[28] = c->r[4];
c->r[27] = c->r[3];
c->r[4] = c->r[5] + (uint32_t)-4;
c->ctr = c->r[0];
L_802A0D24:
c->r[3] = LD32((c->r[4] + (uint32_t)4));
{ uint32_t ea = (c->r[4] + (uint32_t)8); c->r[0] = LD32(ea); c->r[4] = ea; }
ST32((c->r[6] + (uint32_t)4), c->r[3]); 
{ uint32_t ea = (c->r[6] + (uint32_t)8); ST32(ea, c->r[0]); c->r[6] = ea; } 
c->ctr--; if ((c->ctr != 0)) {  goto L_802A0D24; }
c->r[3] = LD32((c->r[27] + (uint32_t)12));
c->r[7] = (uint32_t)((int32_t)c->r[28] * 140);
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[5] = 0x0u;
c->r[0] = LD32((c->r[3] + (uint32_t)1448));
c->cr[0] = CMPS((int32_t)c->r[28], 0);
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = (c->r[27] + (uint32_t)264); STF32(ea, c->f[1].d); } 
c->r[6] = c->r[7] + (uint32_t)164;
c->r[4] = c->r[7] + (uint32_t)1004;
c->r[3] = c->r[7] + (uint32_t)1844;
{ uint32_t ea = (c->r[27] + (uint32_t)268); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[27] + (uint32_t)272); STF32(ea, c->f[1].d); } 
ST32((c->r[27] + (uint32_t)292), c->r[5]); 
{ uint32_t ea = (c->r[27] + (uint32_t)640); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[27] + (uint32_t)672); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[27] + (uint32_t)632); STF32(ea, c->f[1].d); } 
c->r[5] = LD32((c->r[27] + (uint32_t)16));
c->r[6]=p32(p<KartSus>(c->r[27])->mLoader->getExModelWheel(c->r[28]));
ST32(c->r[27], c->r[6]); 
c->r[5] = LD32((c->r[27] + (uint32_t)16));
c->r[4]=p32(p<KartSus>(c->r[27])->mLoader->getExModelArm(c->r[28]));
ST32((c->r[27] + (uint32_t)4), c->r[4]); 
c->r[4] = LD32((c->r[27] + (uint32_t)16));
c->r[3]=p32(p<KartSus>(c->r[27])->mLoader->getExModelShock(c->r[28]));
ST32((c->r[27] + (uint32_t)8), c->r[3]); 
if ((CRB(2))) { goto L_802A0DAC; }
c->cr[0] = CMPS((int32_t)c->r[28], 1);
if ((!CRB(2))) { goto L_802A0DF0; }
L_802A0DAC:
c->f[0].d = c->ps1[0] = 0x1.a000000000000p+4;
;
c->r[4]=p32(ddSusSettings);
{ uint32_t ea = (c->r[27] + (uint32_t)660); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[27] + (uint32_t)12));
c->r[3] = LD32((c->r[3] + (uint32_t)1448));
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[3] = LD32((c->r[4] + c->r[3]));
{ uint32_t ea = (c->r[3] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)176); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[27] + (uint32_t)12));
c->r[3] = LD32((c->r[3] + (uint32_t)1448));
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[3] = LD32((c->r[4] + c->r[3]));
{ uint32_t ea = (c->r[3] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)704); STF32(ea, c->f[0].d); } 
goto L_802A0E30;
L_802A0DF0:
c->f[0].d = c->ps1[0] = 0x1.a000000000000p+4;
;
c->r[4]=p32(ddSusSettings);
{ uint32_t ea = (c->r[27] + (uint32_t)660); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[27] + (uint32_t)12));
c->r[3] = LD32((c->r[3] + (uint32_t)1448));
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[3] = LD32((c->r[4] + c->r[3]));
{ uint32_t ea = (c->r[3] + (uint32_t)56); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)176); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[27] + (uint32_t)12));
c->r[3] = LD32((c->r[3] + (uint32_t)1448));
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[3] = LD32((c->r[4] + c->r[3]));
{ uint32_t ea = (c->r[3] + (uint32_t)60); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)700); STF32(ea, c->f[0].d); } 
L_802A0E30:
c->f[0].d = c->ps1[0] = 0x1.f0a3d80000000p-1;
c->cr[0] = CMPS((int32_t)c->r[28], 0);
{ uint32_t ea = (c->r[27] + (uint32_t)276); STF32(ea, c->f[0].d); } 
if ((CRB(2))) { goto L_802A0E48; }
c->cr[0] = CMPS((int32_t)c->r[28], 1);
if ((!CRB(2))) { goto L_802A0E9C; }
L_802A0E48:
;
;
c->r[6] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[5]=p32(ddSusSettings);
c->r[3]=p32(TireOpData);
c->r[4] = LD32((c->r[5] + c->r[6]));
c->r[7] = (uint32_t)((int32_t)c->r[28] * 52);
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)168); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[5] + c->r[6]));
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)172); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[3] + c->r[6]));
{ uint32_t ea = (c->r[27] + (uint32_t)704); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t x = c->r[3], y = c->r[7], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
goto L_802A0EEC;
L_802A0E9C:
;
;
c->r[6] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[5]=p32(ddSusSettings);
c->r[3]=p32(TireOpData);
c->r[4] = LD32((c->r[5] + c->r[6]));
c->r[7] = (uint32_t)((int32_t)c->r[28] * 52);
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)168); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[5] + c->r[6]));
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)172); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[3] + c->r[6]));
{ uint32_t ea = (c->r[27] + (uint32_t)700); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t x = c->r[3], y = c->r[7], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
L_802A0EEC:
;
;
c->r[29] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
;
c->r[30]=p32(TireParamsData);
;
c->r[7] = LD32((c->r[30] + c->r[29]));
c->r[3]=p32(wheel_80345d68);
c->r[6]=p32(TireOpData);
c->f[1].d = c->ps1[1] = 0x1.3333340000000p+0;
{ uint32_t ea = (c->r[7] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[7] = (uint32_t)((int32_t)c->r[28] * 52);
c->r[31]=p32(ddSusSettings);
{ uint32_t ea = (c->r[27] + (uint32_t)664); STF32(ea, c->f[0].d); } 
c->r[0] = 0x6u;
c->r[5] = c->r[1] + (uint32_t)16;
c->r[4] = c->r[3] + (uint32_t)-4;
c->r[3] = LD32((c->r[30] + c->r[29]));
{ uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)668); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[6] + c->r[29]));
{ uint32_t x = c->r[3], y = c->r[7], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)252); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[6] + c->r[29]));
{ uint32_t x = c->r[3], y = c->r[7], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)260); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[6] + c->r[29]));
{ uint32_t ea = (c->r[3] + (uint32_t)112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[27] + (uint32_t)256); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[27] + (uint32_t)176); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)180); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[27] + (uint32_t)180); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)184); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + c->r[29]));
{ uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)280); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + c->r[29]));
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)284); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + c->r[29]));
{ uint32_t ea = (c->r[3] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)680); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + c->r[29]));
{ uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)684); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + c->r[29]));
{ uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)688); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + c->r[29]));
{ uint32_t ea = (c->r[3] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)696); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + c->r[29]));
{ uint32_t ea = (c->r[3] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)692); STF32(ea, c->f[0].d); } 
c->ctr = c->r[0];
L_802A0FD4:
c->r[3] = LD32((c->r[4] + (uint32_t)4));
{ uint32_t ea = (c->r[4] + (uint32_t)8); c->r[0] = LD32(ea); c->r[4] = ea; }
ST32((c->r[5] + (uint32_t)4), c->r[3]); 
{ uint32_t ea = (c->r[5] + (uint32_t)8); ST32(ea, c->r[0]); c->r[5] = ea; } 
c->ctr--; if ((c->ctr != 0)) {  goto L_802A0FD4; }
c->cr[0] = CMPS((int32_t)c->r[28], 1);
if ((CRB(2))) { goto L_802A0FF8; }
c->cr[0] = CMPS((int32_t)c->r[28], 3);
if ((!CRB(2))) { goto L_802A100C; }
L_802A0FF8:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)20;
c->f[1].d = c->ps1[1] = 0x1.6542e60000000p-3;
c->lr = 0x802A1008u; fn_802A2DAC(c);
goto L_802A101C;
L_802A100C:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)20;
c->f[1].d = c->ps1[1] = -0x1.6542e60000000p-3;
c->lr = 0x802A101Cu; fn_802A2DAC(c);
L_802A101C:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[27] + (uint32_t)296;
c->r[5] = c->r[1] + (uint32_t)20;
c->r[6] = c->r[1] + (uint32_t)8;
c->lr = 0x802A1030u; fn_802A2880(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[27] + (uint32_t)392;
c->r[5] = c->r[1] + (uint32_t)68;
c->r[6] = c->r[1] + (uint32_t)8;
c->lr = 0x802A1044u; fn_802A2880(c);
c->r[4] = LD32((c->r[30] + c->r[29]));
;
c->r[3]=p32(ArmOpData);
c->r[0] = ROTL(c->r[28], 4) & 0xFFFFFFF0u;
{ uint32_t ea = (c->r[4] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[27] + (uint32_t)440;
c->r[5] = c->r[1] + (uint32_t)68;
c->r[6] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[27] + (uint32_t)636); STF32(ea, c->f[0].d); } 
c->r[7] = LD32((c->r[31] + c->r[29]));
{ uint32_t ea = (c->r[7] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)656); STF32(ea, c->f[0].d); } 
c->r[8] = LD32((c->r[3] + c->r[29]));
c->r[3]=p32(GetKartCtrl());
{ uint32_t x = c->r[8], y = c->r[0], r = x + y; c->r[7] = r; }
{ uint32_t ea = (c->r[8] + c->r[0]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[7] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[7] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
c->lr = 0x802A109Cu; fn_802A2880(c);
;
c->r[3]=p32(GetKartCtrl());
c->r[5]=p32(DumpOpData);
c->r[4] = c->r[27] + (uint32_t)536;
c->r[0] = (uint32_t)((int32_t)c->r[28] * 20);
c->r[8] = LD32((c->r[5] + c->r[29]));
c->r[5] = c->r[1] + (uint32_t)68;
c->r[6] = c->r[1] + (uint32_t)8;
{ uint32_t x = c->r[8], y = c->r[0], r = x + y; c->r[7] = r; }
{ uint32_t ea = (c->r[8] + c->r[0]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[7] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[7] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
c->lr = 0x802A10DCu; fn_802A2880(c);
{ uint32_t ea = (c->r[1] + (uint32_t)124); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
c->r[0] = LD32((c->r[1] + (uint32_t)148));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)144;
RET();
}
static void fn_802A2880(CPU* c) {
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)44); STF32(ea, c->f[0].d); } 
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
static void fn_802A197C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-288); ST32(ea, c->r[1]); c->r[1] = ea; } 
// B129. Private top-level register file, no caller reads its save area.
c->r[31] = c->r[3];
__builtin_memcpy(p<void>(c->r[1]+80),wheel_80345dc8,sizeof wheel_80345dc8);
c->r[3]=wheel_80345dc8[10];c->r[4]=p32(wheel_80345dc8)+44;c->r[5]=c->r[1]+124;c->ctr=0;
c->r[0] = LD32((c->r[31] + (uint32_t)96));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_802A1F64; }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)188); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(2))) { goto L_802A1F64; }
c->r[6] = LD32((c->r[31] + (uint32_t)12));
c->r[3] = 0x200000u;
c->r[3] = c->r[3] + (uint32_t)8192;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A1A70; }
{ uint32_t ea = (c->r[6] + (uint32_t)1072); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[6];
{ uint32_t ea = (c->r[6] + (uint32_t)1068); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[4] = c->r[31] + (uint32_t)216;
c->f[3].d = c->ps1[3] = 0x1.0000000000000p-1;
c->r[5] = c->r[31] + (uint32_t)228;
c->lr = 0x802A1A6Cu; fn_80299570(c);
goto L_802A1F64;
L_802A1A70:
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[1].d); } 
c->r[4] = c->r[1] + (uint32_t)80;
c->r[3]=p32(GetKartCtrl());
c->r[5] = c->r[31] + (uint32_t)296;
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[1].d); } 
c->r[6] = c->r[6] + (uint32_t)272;
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[1].d); } 
c->lr = 0x802A1A90u; fn_802A2AA8(c);
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)96); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[31] + (uint32_t)228;
{ uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = c->r[1] + (uint32_t)56;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
c->lr = 0x802A1AB8u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[23].d = v; c->ps1[23] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddWheelMAdd(c->f[23].d, c->f[23].d, c->f[2].d)), v1 = (double)(float)(ddWheelMAdd(c->ps1[23], c->ps1[23], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A1B3C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A1B00; }
c->f[27].u = c->f[4].u;
goto L_802A1B24;
L_802A1B00:
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddWheelMAdd(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[27].u = c->f[0].u;
L_802A1B24:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
L_802A1B3C:
c->r[3] = LD32((c->r[31] + (uint32_t)12));
{ uint32_t ea = (c->r[31] + (uint32_t)224); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)220); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)576); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)216); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)572); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[3].d = c->ps1[3] = -0x1.9000000000000p+7;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[5].d); } 
c->f[1].d = c->ps1[1] = 0x1.4000000000000p+2;
{ double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 5, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[4].d); } 
c->f[3].d = c->ps1[3] = 0x1.8000000000000p+1;
{ uint32_t ea = (c->r[31] + (uint32_t)636); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 6, 0, 0); }
{ double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[7].d = v; c->ps1[7] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[7].d); c->f[4].d = v; c->ps1[4] = v;  }
{ double v0 = (double)(float)(c->f[6].d * c->f[31].d), v1 = (double)(float)(c->ps1[6] * c->f[31].d); c->f[6].d = v0; c->ps1[6] = v1;  }
{ double v0 = (double)(float)(c->f[5].d * c->f[31].d), v1 = (double)(float)(c->ps1[5] * c->f[31].d); c->f[5].d = v0; c->ps1[5] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+4;
{ double v = (double)(float)(c->f[2].d * c->f[7].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[4].d); } 
{ double v = (double)(float)(c->f[1].d * c->f[7].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 6, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 5, 1, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[3].d); } 
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[2].d); } 
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A1C3C; }
c->r[0] = LD32((c->r[3] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[3] + (uint32_t)1392));
c->r[3] = 0x3u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802A1C3C; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)640;
c->f[1].d = c->ps1[1] = 0x1.99999a0000000p-2;
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-3;
c->lr = 0x802A1C1Cu; fn_802A272C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)640); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
goto L_802A1C44;
L_802A1C3C:
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)640); STF32(ea, c->f[0].d); } 
L_802A1C44:
c->r[4] = LD32((c->r[31] + (uint32_t)12));
{ uint32_t ea = (c->r[4] + (uint32_t)704); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[4] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)708); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)712); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x802A1C68u; fn_8018045C(c);
c->r[0] = c->r[3] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802A1C94; }
c->f[26].d = c->ps1[26] = 0x1.c49ba60000000p-3;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[26].d), v1 = (double)(float)(c->ps1[1] * c->f[26].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[26].d), v1 = (double)(float)(c->ps1[0] * c->f[26].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
goto L_802A1CB0;
L_802A1C94:
c->f[26].d = c->ps1[26] = 0x1.3333340000000p-3;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[26].d), v1 = (double)(float)(c->ps1[1] * c->f[26].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[26].d), v1 = (double)(float)(c->ps1[0] * c->f[26].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_802A1CB0:
c->r[4] = c->r[1] + (uint32_t)20;
c->r[3] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[4];
c->lr = 0x802A1CC0u; fn_800AA504(c);
c->r[7] = LD32((c->r[31] + (uint32_t)12));
c->r[4] = c->r[1] + (uint32_t)20;
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
c->r[5] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[7] + (uint32_t)608); psq_load(c, ea, 2, 0, 0); }
c->r[6] = c->r[31] + (uint32_t)228;
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 2, 1, 0); }
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[1].d + c->f[3].d), v1 = (double)(float)(c->ps1[1] + c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[7] + (uint32_t)616); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(c->f[0].d + c->f[2].d), v1 = (double)(float)(c->ps1[0] + c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
c->lr = 0x802A1D10u; fn_802A21D0(c);
c->r[3] = LD32((c->r[31] + (uint32_t)12));
c->r[3] = c->r[3] + (uint32_t)44;
c->lr = 0x802A1D1Cu; fn_8018045C(c);
c->r[0] = c->r[3] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802A1D48; }
c->f[25].d = c->ps1[25] = 0x1.2666660000000p+1;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[25].d), v1 = (double)(float)(c->ps1[1] * c->f[25].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[25].d), v1 = (double)(float)(c->ps1[0] * c->f[25].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
goto L_802A1D64;
L_802A1D48:
c->f[25].d = c->ps1[25] = 0x1.1333340000000p+1;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[25].d), v1 = (double)(float)(c->ps1[1] * c->f[25].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[25].d), v1 = (double)(float)(c->ps1[0] * c->f[25].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802A1D64:
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 3, 0, 0); }
c->r[3] = 0x3u;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = LD32((c->r[31] + (uint32_t)12));
c->r[0] = LD32((c->r[5] + (uint32_t)1396));
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A1DB8; }
c->f[25].d = c->ps1[25] = 0x1.f400000000000p+7;
goto L_802A1DBC;
L_802A1DB8:
c->f[25].d = c->ps1[25] = 0x1.1800000000000p+8;
L_802A1DBC:
c->r[3] = c->r[1] + (uint32_t)44;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x802A1DCCu; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[3];
c->lr = 0x802A1DDCu; fn_800AA504(c);
{ uint32_t ea = (c->r[31] + (uint32_t)188); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ double v = (double)(float)(c->f[0].d * c->f[25].d); c->f[24].d = v; c->ps1[24] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 2, 1, 0); }
c->f[29].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 4, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[24].d), v1 = (double)(float)(c->ps1[1] * c->f[24].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v0 = (double)(float)(c->f[2].d * c->f[24].d), v1 = (double)(float)(c->ps1[2] * c->f[24].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[4].d * c->f[29].d), v1 = (double)(float)(c->ps1[4] * c->f[29].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 2, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
c->r[3] = LD32((c->r[31] + (uint32_t)12));
c->r[0] = LD32((c->r[3] + (uint32_t)120));
ST8((c->r[31] + (uint32_t)676), c->r[0]); 
c->r[7] = LD32((c->r[31] + (uint32_t)12));
c->r[0] = LD32((c->r[7] + (uint32_t)120));
c->cr[0] = CMPU(c->r[0], 0x11u);
if ((CRB(1))) { goto L_802A1E74; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(table_8036b140);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x802A1E5Cu: goto L_802A1E5C; case 0x802A1E64u: goto L_802A1E64; case 0x802A1E6Cu: goto L_802A1E6C; case 0x802A1E74u: goto L_802A1E74; default:return; }
L_802A1E5C:
{ uint32_t ea = (c->r[7] + (uint32_t)1328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
goto L_802A1E78;
L_802A1E64:
{ uint32_t ea = (c->r[7] + (uint32_t)1332); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
goto L_802A1E78;
L_802A1E6C:
{ uint32_t ea = (c->r[7] + (uint32_t)1336); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
goto L_802A1E78;
L_802A1E74:
{ uint32_t ea = (c->r[7] + (uint32_t)1328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
L_802A1E78:
c->r[0] = LD8((c->r[31] + (uint32_t)676));
c->cr[0] = CMPU(c->r[0], 0x6u);
if ((CRB(2))) { goto L_802A1E90; }
c->r[0] = LD32((c->r[7] + (uint32_t)1420));
c->cr[0] = CMPU(c->r[0], 0x3u);
if ((!CRB(2))) { goto L_802A1E98; }
L_802A1E90:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
goto L_802A1ECC;
L_802A1E98:
c->r[3] = 0x20070000u;
c->r[5] = LD32((c->r[7] + (uint32_t)1396));
c->r[4] = 0x400u;
c->r[6] = LD32((c->r[7] + (uint32_t)1392));
c->r[3] = c->r[3] + (uint32_t)16384;
c->r[0] = 0x0u;
c->r[3] = c->r[6] & c->r[3];
c->r[4] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A1ECC; }
{ uint32_t ea = (c->r[7] + (uint32_t)1328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
L_802A1ECC:
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A1EDC; }
{ uint32_t ea = (c->r[7] + (uint32_t)1328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
L_802A1EDC:
{ uint32_t ea = (c->r[31] + (uint32_t)188); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)68;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[24].d = v; c->ps1[24] = v;  }
c->lr = 0x802A1EECu; fn_800AA4A0(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((CRB(2))) { goto L_802A1F1C; }
c->cr[0] = FCMP(c->f[1].d, c->f[24].d);
if ((!CRB(1))) { goto L_802A1F1C; }
{ double v = (double)(float)(c->f[24].d / c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
L_802A1F1C:
c->r[3] = LD32((c->r[31] + (uint32_t)12));
c->r[4] = c->r[31] + (uint32_t)216;
c->r[5] = c->r[1] + (uint32_t)68;
c->lr = 0x802A1F2Cu; fn_80298B1C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)60); psq_load(c, ea, 3, 0, 0); }
c->r[3] = LD32((c->r[31] + (uint32_t)12));
{ double v0 = (double)(float)(c->f[4].d * c->f[3].d), v1 = (double)(float)(c->ps1[4] * c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)932); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v0 = (double)(float)(ddWheelMAdd(c->f[0].d, c->f[2].d, c->f[4].d)), v1 = (double)(float)(ddWheelMAdd(c->ps1[0], c->ps1[2], c->ps1[4])); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p+2;
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v0 = (double)(float)(c->f[3].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(-ddWheelMAdd(c->f[2].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[0].d); } 
L_802A1F64:
RET();
}
static inline __attribute__((always_inline)) void fn_80298B1C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)40); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = c->r[5];
c->r[3] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)576); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[31];
{ uint32_t ea = (c->r[30] + (uint32_t)572); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->lr = 0x80298B74u; fn_800AA504(c);
{ uint32_t ea = (c->r[30] + (uint32_t)716); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = c->r[31]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)716); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)724); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)724); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)728); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)728); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)736); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)736); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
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
{ double v0 = (double)(float)(ddWheelMAdd(c->f[0].d, c->f[3].d, -c->f[4].d)), v1 = (double)(float)(ddWheelMAdd(c->ps1[0], c->ps1[3], -c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(ddWheelMAdd(c->f[0].d, c->f[6].d, -c->f[7].d)), v1 = (double)(float)(ddWheelMAdd(c->ps1[0], c->ps1[6], -c->ps1[7])); c->f[8].d = v0; c->ps1[8] = v1;  }
{ double v0 = c->ps1[5], v1 = c->ps1[5]; c->f[9].d = v0; c->ps1[9] = v1; }
{ double v0 = c->f[5].d, v1 = c->ps1[8]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } 
{ double v0 = -c->f[10].d, v1 = -c->ps1[10]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 10, 0, 0); } 
RET();
}
static inline __attribute__((always_inline)) void fn_800AA4A0(CPU* c) {
c->f[4].d = c->ps1[4] = 0x1.0000000000000p-1;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v0 = (double)(float)(ddWheelMAdd(c->f[1].d, c->f[1].d, c->f[0].d)), v1 = (double)(float)(ddWheelMAdd(c->ps1[1], c->ps1[1], c->ps1[0])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[0]), v1 = (double)(float)(c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((CRB(2))) { goto L_800AA4E0; }
{ double v = ddCameraGekkoSeedForView(c->f[1].d); c->f[0].d = v;  }
c->f[3].d = c->ps1[3] = 0x1.8000000000000p+1;
{ double v = (double)(float)(ddCamGekkoSeedSquare(c->f[0].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(-ddWheelMAdd(c->f[2].d, c->f[1].d, -c->f[3].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_800AA4E0:
RET();
}
static void fn_802A21D0(CPU* c) {
{ uint32_t ea = c->r[5]; psq_load(c, ea, 6, 0, 0); }
;
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[9].d = v; c->ps1[9] = v; }
{ double v0 = (double)(float)(c->f[6].d * c->f[6].d), v1 = (double)(float)(c->ps1[6] * c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ double v = (double)(float)(c->f[9].d * c->f[9].d); c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[8].d * c->f[8].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ double v0 = (double)(float)(ddWheelMAdd(c->f[9].d, c->f[9].d, c->f[6].d)), v1 = (double)(float)(ddWheelMAdd(c->ps1[9], c->ps1[9], c->ps1[6])); c->f[5].d = v0; c->ps1[5] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[7].d * c->f[7].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[6]), v1 = (double)(float)(c->ps1[6]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
{ double v = (double)(float)(c->f[4].d + c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A225C; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[7].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[1].d, c->f[8].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[2].d, c->f[9].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[0].d / c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
RET();
L_802A225C:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802A272C(CPU* c) {
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[0].d = 0x1.0624dd2f1a9fcp-10;
{ double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[2].d, c->f[1].d, c->f[3].d)); c->f[1].d = v; c->ps1[1] = v;  }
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
static void fn_802A2AA8(CPU* c) {
{ uint32_t ea = (c->r[5] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)40); STF32(ea, c->f[0].d); } 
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
{ double v0 = (double)(float)(ddWheelMAdd(c->f[1].d, c->f[2].d, c->f[4].d)), v1 = (double)(float)(ddWheelMAdd(c->ps1[1], c->ps1[2], c->ps1[4])); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v0 = (double)(float)(c->f[3].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[31].d = v0; c->ps1[31] = v1;  }
{ double v = (double)(float)(c->f[27].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[28].d, c->f[26].d, -c->f[1].d)); c->f[27].d = v; c->ps1[27] = v;  }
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
{ double v = (double)(float)(-ddWheelMAdd(c->f[31].d, c->f[1].d, -c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(-ddWheelMAdd(c->f[31].d, c->f[4].d, -c->f[2].d)); c->f[2].d = v; c->ps1[2] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(-ddWheelMAdd(c->f[31].d, c->f[3].d, -c->f[0].d)); c->f[3].d = v; c->ps1[3] = v;  }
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
{ double v = (double)(float)(ddWheelMAdd(c->f[1].d, c->f[7].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[5].d, c->f[7].d, c->f[4].d)); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)24); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[1].d, c->f[8].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[7].d, c->f[2].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[6].d, c->f[8].d, c->f[5].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(ddWheelMAdd(c->f[4].d, c->f[8].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v;  }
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
static void fn_802A2190(CPU* c) {
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[5].d * c->f[7].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[4].d, c->f[2].d, -c->f[0].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[6].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[5].d, c->f[6].d, -c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[7].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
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
{ double v = (double)(float)(ddWheelMAdd(c->f[28].d, c->f[6].d, c->f[5].d)); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[11].d); } 
{ double v = (double)(float)(c->f[10].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[29].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[13].d); } 
{ double v = (double)(float)(ddWheelMAdd(c->f[29].d, c->f[4].d, c->f[3].d)); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[7].d + c->f[5].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[12].d); } 
{ double v = (double)(float)(ddWheelMAdd(c->f[0].d, c->f[2].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v;  }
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
{ double v = (double)(float)(-ddWheelMAdd(c->f[3].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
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
static void fn_802A20CC(CPU* c) {
{ uint32_t ea = c->r[4]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[3].d); } 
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
{ double v = (double)(float)(ddWheelMAdd(c->f[1].d, c->f[7].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[5].d, c->f[7].d, c->f[4].d)); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[1].d, c->f[8].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[7].d, c->f[2].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[6].d, c->f[8].d, c->f[5].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(ddWheelMAdd(c->f[4].d, c->f[8].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v;  }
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
{ double v = (double)(float)(ddWheelMAdd(c->f[1].d, c->f[8].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[9].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[7].d - c->f[6].d); c->f[7].d = v; c->ps1[7] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[5].d, c->f[8].d, c->f[4].d)); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)36); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[1].d, c->f[7].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(ddWheelMAdd(c->f[3].d, c->f[8].d, c->f[2].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddWheelMAdd(c->f[6].d, c->f[7].d, c->f[5].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(ddWheelMAdd(c->f[4].d, c->f[7].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
RET();
}
extern "C" unsigned ddWheelQuery135;
// Each wheel owns a separate curves[kart][index] buffer. Snapshot all four
// samples before advancing the three overlapping points, preserving bit patterns.
static inline __attribute__((always_inline)) void ddHistory142(unsigned w,unsigned curve) {
#if defined(__arm__) && defined(__VFP_FP__)
    __asm__ volatile("vldmia %0, {s0-s11}\n\t"
                     "vstmia %1, {s0-s11}\n\t"
                     "vstmia %0, {s3-s11}"
                     :: "r"(w+120), "r"(curve)
                     : "memory", "s0","s1","s2","s3","s4","s5",
                       "s6","s7","s8","s9","s10","s11");
#else
    __builtin_memcpy(p<void>(curve),p<void>(w+120),48);
    __builtin_memmove(p<void>(w+120),p<void>(w+132),36);
#endif
}

extern "C" __attribute__((noinline)) void ddSus134(KartSus* self){
 auto load163=[](unsigned address) __attribute__((always_inline)){
    float value;__builtin_memcpy(&value,__builtin_assume_aligned(p<void>(address),4),4);return value;
 };
 auto store163=[](unsigned address,float value) __attribute__((always_inline)){
    __builtin_memcpy(__builtin_assume_aligned(p<void>(address),4),&value,4);
 };
 const unsigned w=p32(self),body=LD32(w+12);
 JGeometry::TVec3f samplePoint;
 const unsigned q=p32(&samplePoint);
 // paired suspension samples B132. The anchor and contact share local X/Z.
 const unsigned m=body+272;
 auto add=[](float a,float b) __attribute__((always_inline)){
    float r;__asm__("vadd.f32 %0,%1,%2":"=t"(r):"t"(a),"t"(b));return r;
 };
 auto mul=[](float a,float b) __attribute__((always_inline)){
    float r;__asm__("vmul.f32 %0,%1,%2":"=t"(r):"t"(a),"t"(b));return r;
 };
 const unsigned th=LD32(body+216);
 float x=add(load163(w+260),load163(w+308)),y=load163(w+324),z=load163(w+340);
 float x2=x;
 if(LD8(th+4)&1){
    const float scale=load163(th+8);
    z=mul(scale,z);x2=mul(x,scale);x=mul(scale,x);
 }
 const float radius=load163(w+252),sampleY=(y-radius)-load163(w+180);

#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
 // B171 wheel translation. Keep unit multiply to quiet sNaN before the two additions.
 // B163 packed wheel matrix. Retain both lightning products and VFP rounding.
 __asm__ volatile(
    "vldmia %[m],{s0-s11}\n"
    "vmov r2,%[x]\n"
    "vmov r3,%[x2]\n"
    "cmp r2,r3\n"
    "bne 7f\n"
    "vmul.f32 s12,%[x],s0\n"
    "vcvt.f64.f32 d7,s2\n"
    "vcvt.f64.f32 d6,s12\n"
    "vmla.f64 d6,d7,%P[z]\n"
    "vcvt.f32.f64 s2,d6\n"
    "vmul.f32 s3,s3,%[one]\n"
    "vmul.f32 s12,%[y],s1\n"
    "vmul.f32 s1,%[sy],s1\n"
    "vadd.f32 s1,s1,s3\n"
    "vadd.f32 s3,s12,s3\n"
    "vadd.f32 s12,s2,s1\n"
    "vadd.f32 s0,s2,s3\n"
    "vstr s12,[%[q],#0]\n"
    "vmul.f32 s12,%[x],s4\n"
    "vcvt.f64.f32 d7,s6\n"
    "vcvt.f64.f32 d6,s12\n"
    "vmla.f64 d6,d7,%P[z]\n"
    "vcvt.f32.f64 s6,d6\n"
    "vmul.f32 s7,s7,%[one]\n"
    "vmul.f32 s12,%[y],s5\n"
    "vmul.f32 s5,%[sy],s5\n"
    "vadd.f32 s5,s5,s7\n"
    "vadd.f32 s7,s12,s7\n"
    "vadd.f32 s1,s6,s7\n"
    "vadd.f32 s12,s6,s5\n"
    "vstr s12,[%[q],#4]\n"
    "vmul.f32 s12,%[x],s8\n"
    "vcvt.f64.f32 d7,s10\n"
    "vcvt.f64.f32 d6,s12\n"
    "vmla.f64 d6,d7,%P[z]\n"
    "vcvt.f32.f64 s10,d6\n"
    "vmul.f32 s11,s11,%[one]\n"
    "vmul.f32 s12,%[y],s9\n"
    "vmul.f32 s9,%[sy],s9\n"
    "vadd.f32 s9,s9,s11\n"
    "vadd.f32 s11,s12,s11\n"
    "vadd.f32 s2,s10,s11\n"
    "vadd.f32 s12,s10,s9\n"
    "vstr s12,[%[q],#8]\n"
    "b 8f\n"
    "7:\n"
    "vmul.f32 s12,%[x],s0\n"
    "vcvt.f64.f32 d7,s2\n"
    "vcvt.f64.f32 d6,s12\n"
    "vmla.f64 d6,d7,%P[z]\n"
    "vcvt.f32.f64 s2,d6\n"
    "vmulne.f32 s12,%[x2],s0\n"
    "vcvtne.f64.f32 d6,s12\n"
    "vmlane.f64 d6,d7,%P[z]\n"
    "vcvtne.f32.f64 s0,d6\n"
    "vmoveq.f32 s0,s2\n"
    "vmul.f32 s3,s3,%[one]\n"
    "vmul.f32 s12,%[y],s1\n"
    "vmul.f32 s1,%[sy],s1\n"
    "vadd.f32 s1,s1,s3\n"
    "vadd.f32 s3,s12,s3\n"
    "vadd.f32 s12,s0,s1\n"
    "vadd.f32 s0,s2,s3\n"
    "vstr s12,[%[q],#0]\n"
    "vmul.f32 s12,%[x],s4\n"
    "vcvt.f64.f32 d7,s6\n"
    "vcvt.f64.f32 d6,s12\n"
    "vmla.f64 d6,d7,%P[z]\n"
    "vcvt.f32.f64 s6,d6\n"
    "vmulne.f32 s12,%[x2],s4\n"
    "vcvtne.f64.f32 d6,s12\n"
    "vmlane.f64 d6,d7,%P[z]\n"
    "vcvtne.f32.f64 s4,d6\n"
    "vmoveq.f32 s4,s6\n"
    "vmul.f32 s7,s7,%[one]\n"
    "vmul.f32 s12,%[y],s5\n"
    "vmul.f32 s5,%[sy],s5\n"
    "vadd.f32 s5,s5,s7\n"
    "vadd.f32 s7,s12,s7\n"
    "vadd.f32 s1,s6,s7\n"
    "vadd.f32 s12,s4,s5\n"
    "vstr s12,[%[q],#4]\n"
    "vmul.f32 s12,%[x],s8\n"
    "vcvt.f64.f32 d7,s10\n"
    "vcvt.f64.f32 d6,s12\n"
    "vmla.f64 d6,d7,%P[z]\n"
    "vcvt.f32.f64 s10,d6\n"
    "vmulne.f32 s12,%[x2],s8\n"
    "vcvtne.f64.f32 d6,s12\n"
    "vmlane.f64 d6,d7,%P[z]\n"
    "vcvtne.f32.f64 s8,d6\n"
    "vmoveq.f32 s8,s10\n"
    "vmul.f32 s11,s11,%[one]\n"
    "vmul.f32 s12,%[y],s9\n"
    "vmul.f32 s9,%[sy],s9\n"
    "vadd.f32 s9,s9,s11\n"
    "vadd.f32 s11,s12,s11\n"
    "vadd.f32 s2,s10,s11\n"
    "vadd.f32 s12,s8,s9\n"
    "vstr s12,[%[q],#8]\n"
    "8:\n"
    "vstmia %[center],{s0-s2}\n"
    : : [m]"r"(m),[center]"r"(w+192),[q]"r"(q),[x]"t"(x),[x2]"t"(x2),
        [z]"w"(double(z)),[one]"t"(1.f),[y]"t"(y),[sy]"t"(sampleY)
    : "memory","cc","r2","r3","d0","d1","d2","d3","d4","d5","d6","d7");
#else
 auto row=[&](unsigned k) __attribute__((always_inline)){
    const unsigned r=m+k*16;
    const float horiz=float(ddWheelMAdd(load163(r+8),z,mul(x,load163(r))));
    float alt=horiz;
    if(__builtin_memcmp(&x,&x2,4))alt=float(ddWheelMAdd(load163(r+8),z,mul(x2,load163(r))));
    const float up=load163(r+4);
    const double shift=load163(r+12);
    const float center=float(ddWheelMAdd(shift,1.,mul(y,up)));
    const float sample=float(ddWheelMAdd(shift,1.,mul(sampleY,up)));
    store163(w+192+4*k,add(horiz,center));
    store163(q+4*k,add(alt,sample));
 };
  row(0);row(1);row(2);
#endif
 store163(w+188,0.f);ST32(w+292,LD32(w+292)&~4u);

 CrsGround *ground=p<CrsGround>(w+20);
 ground->searchBase(nullptr,*p<JGeometry::TVec3f>(q),*p<JGeometry::TVec3f>(w+204),
                    ddWheelQuery135?0x1350u+ddWheelQuery135:3u);
 const unsigned attr=LD32(w+96);
 if(attr!=2 && attr!=18){
    store163(w+288,ground->getHeight());
    ground->getNormal(p<JGeometry::TVec3f>(w+228));
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
    // Feed the filter from the same register snapshot as the private curve.
    // The three input axes receive identical rounding stages, only Y escapes.
    constexpr float t=0x1.e66666p-1f, r=1.f-t, t2=t*t, r2=r*r;
    float height;
    __asm__ volatile(
      "vldmia %[q],{s9-s11}\n"
      "vstmia %[previous],{s9-s11}\n"
      "vldr s10,[%[w],#288]\n"
      "vstmia %[current],{s9-s11}\n"
      "vldmia %[history],{s0-s8}\n"
      "vstmia %[curve],{s0-s11}\n"
      "vstmia %[history],{s3-s11}\n"
      "vmul.f32 s12,s3,%[b]\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s0\n"
      "vmla.f64 d6,d7,%P[a]\n"
      "vcvt.f32.f64 s12,d6\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s6\n"
      "vmla.f64 d6,d7,%P[c]\n"
      "vcvt.f32.f64 s12,d6\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s9\n"
      "vmla.f64 d6,d7,%P[d]\n"
      "vmul.f32 s12,s4,%[b]\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s1\n"
      "vmla.f64 d6,d7,%P[a]\n"
      "vcvt.f32.f64 s12,d6\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s7\n"
      "vmla.f64 d6,d7,%P[c]\n"
      "vcvt.f32.f64 s12,d6\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s10\n"
      "vmla.f64 d6,d7,%P[d]\n"
      "vcvt.f32.f64 %[h],d6\n"
      "vmul.f32 s12,s5,%[b]\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s2\n"
      "vmla.f64 d6,d7,%P[a]\n"
      "vcvt.f32.f64 s12,d6\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s8\n"
      "vmla.f64 d6,d7,%P[c]\n"
      "vcvt.f32.f64 s12,d6\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s11\n"
      "vmla.f64 d6,d7,%P[d]\n"
      :[h]"=&t"(height)
      :[w]"r"(w),[q]"r"(q),[previous]"r"(w+204),[current]"r"(w+156),
       [curve]"r"(LD32(w+116)),[history]"r"(w+120),
       [a]"w"(double(r2*r)),[b]"t"((3.f*t)*r2),[c]"w"(double((3.f*t2)*r)),[d]"w"(double(t2*t))
      :"memory","s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s13","s14","s15");
#else
    __builtin_memcpy(p<void>(w+204),p<void>(q),12);
    ST32(w+156,LD32(q));ST32(w+160,LD32(w+288));ST32(w+164,LD32(q+8));
    const unsigned curve=LD32(w+116);
    ddHistory142(w,curve);
    // Fixed t. Preserve all three axes and both rounded steps of each weight.
    constexpr float t=0x1.e66666p-1f, r=1.f-t, t2=t*t, r2=r*r;
    auto filtered=[&](unsigned a) __attribute__((always_inline)){
       const float h1=load163(a+12)*((3.f*t)*r2);
       const float h2=float(ddWheelMAdd(load163(a),r2*r,h1));
       const float h3=float(ddWheelMAdd(load163(a+24),(3.f*t2)*r,h2));
       return float(ddWheelMAdd(load163(a+36),t2*t,h3));
    };
    (void)filtered(curve);const float height=filtered(curve+4);(void)filtered(curve+8);
#endif
    store163(w+288,height);
    if(height>load163(w+196))store163(w+196,height);
 }
 ST32(w+644,LD32(q));ST32(w+648,LD32(w+288));ST32(w+652,LD32(q+8));
 if(attr==2 || attr==18) {
 __builtin_memcpy(p<void>(w+120),p<void>(w+132),12);
 __builtin_memcpy(p<void>(w+132),p<void>(w+144),12);
 __builtin_memcpy(p<void>(w+144),p<void>(w+156),12);
 }
 const unsigned obj=LD32(w+56);ST32(w+712,obj?LD32(obj+268):0);
 const unsigned b=LD32(w+12);
 if(attr==2||attr==18||attr==10||load163(b+768)<0.f||
    (load163(b+768)<.1f&&!(LD32(b+1392)&0x100000u))||
    (LD8(LD32(b+180)+116)&0x20)||(LD8(LD32(b+184)+8)&0x20)){
    ST32(w+180,LD32(w+176));ST32(w+292,LD32(w+292)&~1u);return;
 }

 auto product=mul;
 // Preserve the original VFP compare direction and final condition flags.
 auto cap=[](float upper,float value) __attribute__((always_inline)){
    unsigned flags;
    __asm__ volatile("vcmpe.f32 %1,%2\n\tvmrs %0,fpscr":"=r"(flags):"t"(upper),"t"(value));
    return flags;
 };
 // B184. The six accumulators are contiguous and independent.
 auto accumulate184=[&](float fx,float fy,float fz,float mx,float my,float mz) __attribute__((always_inline)){
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    __asm__ volatile(
      "vldmia %[ptr],{s0-s5}\n"
      "vadd.f32 s0,s0,%[x]\n"
      "vadd.f32 s1,s1,%[y]\n"
      "vadd.f32 s2,s2,%[z]\n"
      "vadd.f32 s3,s3,%[tx]\n"
      "vadd.f32 s4,s4,%[ty]\n"
      "vadd.f32 s5,s5,%[tz]\n"
      "vstmia %[ptr],{s0-s5}\n"
      ::[ptr]"r"(b+716),[x]"t"(fx),[y]"t"(fy),[z]"t"(fz),[tx]"t"(mx),[ty]"t"(my),[tz]"t"(mz)
      :"memory","s0","s1","s2","s3","s4","s5");
#else
    store163(b+716,add(load163(b+716),fx));
    store163(b+720,add(load163(b+720),fy));
    store163(b+724,add(load163(b+724),fz));
    store163(b+728,add(load163(b+728),mx));
    store163(b+732,add(load163(b+732),my));
    store163(b+736,add(load163(b+736),mz));
#endif
 };
 auto apply=[&](unsigned point,float fx,float fy,float fz) __attribute__((always_inline)){
    float ax=load163(point)-load163(b+572),ay=load163(point+4)-load163(b+576),az=load163(point+8)-load163(b+580);
    float ty=float(ddWheelMAdd(ax,fz,-double(mul(fx,az))));
    float tx=float(ddWheelMAdd(ay,fz,-double(mul(fy,az))));
    (void)ddWheelMAdd(ax,fy,-double(mul(ax,fx)));
    float tz=float(ddWheelMAdd(ay,fx,-double(mul(ax,fy))));
    accumulate184(fx,fy,fz,tx,-ty,-tz);
 };
 const float dx=load163(q)-load163(w+192),dy=load163(w+288)-load163(w+196),dz=load163(q+8)-load163(w+200);
 const float xx=dx*dx,yy=dy*dy;
 float distance=add(float(ddWheelMAdd(dz,dz,xx)),yy);
 (void)ddWheelMAdd(dz,dz,yy);
 if(distance!=0){
    double seed=ddCameraGekkoSeedForView(distance);
    float sq=float(ddCamGekkoSeedSquare(seed)), correction=float(ddWheelMAdd(sq,distance,-3.));
    float inv;
    __asm__("vnmul.f32 %0,%1,%2":"=t"(inv):"t"(correction),"t"(float(.5*seed)));
    distance=mul(inv,distance);
 }
 double length64;
 __asm__("vsub.f64 %P0,%P1,%P2":"=w"(length64):"w"(double(distance)),"w"(double(radius)));
 float length=float(length64);
 const float rest=load163(w+176),prior=load163(w+180);
 if(length>rest){
    length=float(ddWheelMAdd(.35f,rest-prior,prior));
    if(length<.001&&length>-.001)length=0.f;
    if(cap(rest,length)&0x80000000u)length=rest;
    ST32(w+292,LD32(w+292)&~1u);
 }else{
    ST32(w+292,LD32(w+292)|1u);
    if(length<0)length=0;
    float damping=0;
    if(length!=rest){
       float delta=length-prior;
       bool expanding=delta>=0;
       float slope;
       if(expanding)slope=delta/load163(w+696);
       else{
          double ratio;
          __asm__("vdiv.f64 %P0,%P1,%P2":"=w"(ratio):"w"(double(delta)),"w"(-double(load163(w+696))));
          slope=float(ratio);
       }
       float factor=1.f-slope;
       if(factor<=.1f)factor=.1f;
       damping=mul(product(load163(w+(expanding?284:280)),factor),delta);
    }
    float gain=1.f-(length/(rest*load163(w+680))-1.f);
    if(gain>1.f)gain*=0x1.f5c290p-1f;
    if(gain>load163(w+684))gain=load163(w+684);
    if(gain<load163(w+688))gain=load163(w+688);
    const float mass=load163(b+932);
    const float spring=product(length-rest,-product(gain,mul(1.f,load163(w+168))));
    const float drag=mul(product(load163(w+172),damping),mul(mass,0x1.a36e2ep-16f));
    const float ratio=mul(load163(p32(wheel_8036ba34)+4*LD32(b+1448)),load163(w+660));
    float load=mul(ratio,float(ddWheelMAdd(spring,mul(mass,0x1.4f8b58p-16f),-double(drag))));
    const float maximum=95.f*mass;
    if(cap(maximum,load)&0xc0000000u)load=maximum;
    if(!(LD32(b+1400)&4))load=mass;
    float lateral=(LD32(b+1392)&3)?.2f:0x1.75c29p-1f;
    float ax=load163(b+764),ay=load163(b+768),az=load163(b+772);
    const float operand171=mul(1.f,load);
    float fx=mul(product(ax,operand171),lateral),fy=product(ay,operand171),fz=mul(product(az,operand171),lateral);
    store163(w+216,-float(ddWheelMAdd(distance,ax,-double(load163(w+192)))));
    store163(w+220,-float(ddWheelMAdd(distance,ay,-double(load163(w+196)))));
    store163(w+224,-float(ddWheelMAdd(distance,az,-double(load163(w+200)))));
    apply(w+216,fx,fy,fz);store163(w+188,load);
 }
 store163(w+180,length);
 // Gravity contributes only on Y. All products added to the rounded
 // terms are signed zeros for finite lever arms. Use the original
 // product directions, including the +/-0 cases and IEEE flags.
 {
    const float fy=mul(load163(w+656),load163(b+940));
    float ax=load163(w+192)-load163(b+572),ay=load163(w+196)-load163(b+576),az=load163(w+200)-load163(b+580);
    auto plusZero=[](float a,float r) __attribute__((always_inline)){
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__ARM_FEATURE_FMA)
       __asm__ volatile("vmla.f32 %0,%1,%2":"+&t"(r):"t"(a),"t"(0.f));return r;
#else
       return float(ddWheelMAdd(a,0.f,r));
#endif
    };
    const float ty=plusZero(ax,-mul(0.f,az));
    const float tx=plusZero(ay,-mul(fy,az));
    const float tz=plusZero(ay,-mul(ax,fy));
    accumulate184(0.f,fy,0.f,tx,-ty,-tz);
 }
 ST8(w+676,255);
}
static __attribute__((noinline)) void ddNearSus155(KartSus* self){
 auto load163=[](unsigned address) __attribute__((always_inline)){
    float value;__builtin_memcpy(&value,__builtin_assume_aligned(p<void>(address),4),4);return value;
 };
 auto store163=[](unsigned address,float value) __attribute__((always_inline)){
    __builtin_memcpy(__builtin_assume_aligned(p<void>(address),4),&value,4);
 };
 const unsigned w=p32(self),body=LD32(w+12);
 JGeometry::TVec3f samplePoint;
 const unsigned q=p32(&samplePoint);
 // paired suspension samples B132. The anchor and contact share local X/Z.
 const unsigned m=body+272;
 auto add=[](float a,float b) __attribute__((always_inline)){
    float r;__asm__("vadd.f32 %0,%1,%2":"=t"(r):"t"(a),"t"(b));return r;
 };
 auto mul=[](float a,float b) __attribute__((always_inline)){
    float r;__asm__("vmul.f32 %0,%1,%2":"=t"(r):"t"(a),"t"(b));return r;
 };
 const unsigned th=LD32(body+216);
 float x=add(load163(w+260),load163(w+308)),y=load163(w+324),z=load163(w+340);
 float x2=x;
 if(LD8(th+4)&1){
    const float scale=load163(th+8);
    z=mul(scale,z);x2=mul(x,scale);x=mul(scale,x);
 }
 const float radius=load163(w+252),sampleY=(y-radius)-load163(w+180);

#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
 // B171 wheel translation. Keep unit multiply to quiet sNaN before the two additions.
 // B163 packed wheel matrix. Retain both lightning products and VFP rounding.
 __asm__ volatile(
    "vldmia %[m],{s0-s11}\n"
    "vmov r2,%[x]\n"
    "vmov r3,%[x2]\n"
    "cmp r2,r3\n"
    "bne 7f\n"
    "vmul.f32 s12,%[x],s0\n"
    "vcvt.f64.f32 d7,s2\n"
    "vcvt.f64.f32 d6,s12\n"
    "vmla.f64 d6,d7,%P[z]\n"
    "vcvt.f32.f64 s2,d6\n"
    "vmul.f32 s3,s3,%[one]\n"
    "vmul.f32 s12,%[y],s1\n"
    "vmul.f32 s1,%[sy],s1\n"
    "vadd.f32 s1,s1,s3\n"
    "vadd.f32 s3,s12,s3\n"
    "vadd.f32 s12,s2,s1\n"
    "vadd.f32 s0,s2,s3\n"
    "vstr s12,[%[q],#0]\n"
    "vmul.f32 s12,%[x],s4\n"
    "vcvt.f64.f32 d7,s6\n"
    "vcvt.f64.f32 d6,s12\n"
    "vmla.f64 d6,d7,%P[z]\n"
    "vcvt.f32.f64 s6,d6\n"
    "vmul.f32 s7,s7,%[one]\n"
    "vmul.f32 s12,%[y],s5\n"
    "vmul.f32 s5,%[sy],s5\n"
    "vadd.f32 s5,s5,s7\n"
    "vadd.f32 s7,s12,s7\n"
    "vadd.f32 s1,s6,s7\n"
    "vadd.f32 s12,s6,s5\n"
    "vstr s12,[%[q],#4]\n"
    "vmul.f32 s12,%[x],s8\n"
    "vcvt.f64.f32 d7,s10\n"
    "vcvt.f64.f32 d6,s12\n"
    "vmla.f64 d6,d7,%P[z]\n"
    "vcvt.f32.f64 s10,d6\n"
    "vmul.f32 s11,s11,%[one]\n"
    "vmul.f32 s12,%[y],s9\n"
    "vmul.f32 s9,%[sy],s9\n"
    "vadd.f32 s9,s9,s11\n"
    "vadd.f32 s11,s12,s11\n"
    "vadd.f32 s2,s10,s11\n"
    "vadd.f32 s12,s10,s9\n"
    "vstr s12,[%[q],#8]\n"
    "b 8f\n"
    "7:\n"
    "vmul.f32 s12,%[x],s0\n"
    "vcvt.f64.f32 d7,s2\n"
    "vcvt.f64.f32 d6,s12\n"
    "vmla.f64 d6,d7,%P[z]\n"
    "vcvt.f32.f64 s2,d6\n"
    "vmulne.f32 s12,%[x2],s0\n"
    "vcvtne.f64.f32 d6,s12\n"
    "vmlane.f64 d6,d7,%P[z]\n"
    "vcvtne.f32.f64 s0,d6\n"
    "vmoveq.f32 s0,s2\n"
    "vmul.f32 s3,s3,%[one]\n"
    "vmul.f32 s12,%[y],s1\n"
    "vmul.f32 s1,%[sy],s1\n"
    "vadd.f32 s1,s1,s3\n"
    "vadd.f32 s3,s12,s3\n"
    "vadd.f32 s12,s0,s1\n"
    "vadd.f32 s0,s2,s3\n"
    "vstr s12,[%[q],#0]\n"
    "vmul.f32 s12,%[x],s4\n"
    "vcvt.f64.f32 d7,s6\n"
    "vcvt.f64.f32 d6,s12\n"
    "vmla.f64 d6,d7,%P[z]\n"
    "vcvt.f32.f64 s6,d6\n"
    "vmulne.f32 s12,%[x2],s4\n"
    "vcvtne.f64.f32 d6,s12\n"
    "vmlane.f64 d6,d7,%P[z]\n"
    "vcvtne.f32.f64 s4,d6\n"
    "vmoveq.f32 s4,s6\n"
    "vmul.f32 s7,s7,%[one]\n"
    "vmul.f32 s12,%[y],s5\n"
    "vmul.f32 s5,%[sy],s5\n"
    "vadd.f32 s5,s5,s7\n"
    "vadd.f32 s7,s12,s7\n"
    "vadd.f32 s1,s6,s7\n"
    "vadd.f32 s12,s4,s5\n"
    "vstr s12,[%[q],#4]\n"
    "vmul.f32 s12,%[x],s8\n"
    "vcvt.f64.f32 d7,s10\n"
    "vcvt.f64.f32 d6,s12\n"
    "vmla.f64 d6,d7,%P[z]\n"
    "vcvt.f32.f64 s10,d6\n"
    "vmulne.f32 s12,%[x2],s8\n"
    "vcvtne.f64.f32 d6,s12\n"
    "vmlane.f64 d6,d7,%P[z]\n"
    "vcvtne.f32.f64 s8,d6\n"
    "vmoveq.f32 s8,s10\n"
    "vmul.f32 s11,s11,%[one]\n"
    "vmul.f32 s12,%[y],s9\n"
    "vmul.f32 s9,%[sy],s9\n"
    "vadd.f32 s9,s9,s11\n"
    "vadd.f32 s11,s12,s11\n"
    "vadd.f32 s2,s10,s11\n"
    "vadd.f32 s12,s8,s9\n"
    "vstr s12,[%[q],#8]\n"
    "8:\n"
    "vstmia %[center],{s0-s2}\n"
    : : [m]"r"(m),[center]"r"(w+192),[q]"r"(q),[x]"t"(x),[x2]"t"(x2),
        [z]"w"(double(z)),[one]"t"(1.f),[y]"t"(y),[sy]"t"(sampleY)
    : "memory","cc","r2","r3","d0","d1","d2","d3","d4","d5","d6","d7");
#else
 auto row=[&](unsigned k) __attribute__((always_inline)){
    const unsigned r=m+k*16;
    const float horiz=float(ddWheelMAdd(load163(r+8),z,mul(x,load163(r))));
    float alt=horiz;
    if(__builtin_memcmp(&x,&x2,4))alt=float(ddWheelMAdd(load163(r+8),z,mul(x2,load163(r))));
    const float up=load163(r+4);
    const double shift=load163(r+12);
    const float center=float(ddWheelMAdd(shift,1.,mul(y,up)));
    const float sample=float(ddWheelMAdd(shift,1.,mul(sampleY,up)));
    store163(w+192+4*k,add(horiz,center));
    store163(q+4*k,add(alt,sample));
 };
  row(0);row(1);row(2);
#endif
 store163(w+188,0.f);ST32(w+292,LD32(w+292)&~4u);

 CrsGround *ground=p<CrsGround>(w+20);
 ground->searchBase(nullptr,*p<JGeometry::TVec3f>(q),*p<JGeometry::TVec3f>(w+204),
                    3u);
 const unsigned attr=LD32(w+96);
 if(attr!=2 && attr!=18){
    store163(w+288,ground->getHeight());
    ground->getNormal(p<JGeometry::TVec3f>(w+228));
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
    // Feed the filter from the same register snapshot as the private curve.
    // The three input axes receive identical rounding stages, only Y escapes.
    constexpr float t=0x1.e66666p-1f, r=1.f-t, t2=t*t, r2=r*r;
    float height;
    __asm__ volatile(
      "vldmia %[q],{s9-s11}\n"
      "vstmia %[previous],{s9-s11}\n"
      "vldr s10,[%[w],#288]\n"
      "vstmia %[current],{s9-s11}\n"
      "vldmia %[history],{s0-s8}\n"
      "vstmia %[curve],{s0-s11}\n"
      "vstmia %[history],{s3-s11}\n"
      "vmul.f32 s12,s3,%[b]\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s0\n"
      "vmla.f64 d6,d7,%P[a]\n"
      "vcvt.f32.f64 s12,d6\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s6\n"
      "vmla.f64 d6,d7,%P[c]\n"
      "vcvt.f32.f64 s12,d6\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s9\n"
      "vmla.f64 d6,d7,%P[d]\n"
      "vmul.f32 s12,s4,%[b]\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s1\n"
      "vmla.f64 d6,d7,%P[a]\n"
      "vcvt.f32.f64 s12,d6\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s7\n"
      "vmla.f64 d6,d7,%P[c]\n"
      "vcvt.f32.f64 s12,d6\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s10\n"
      "vmla.f64 d6,d7,%P[d]\n"
      "vcvt.f32.f64 %[h],d6\n"
      "vmul.f32 s12,s5,%[b]\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s2\n"
      "vmla.f64 d6,d7,%P[a]\n"
      "vcvt.f32.f64 s12,d6\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s8\n"
      "vmla.f64 d6,d7,%P[c]\n"
      "vcvt.f32.f64 s12,d6\n"
      "vcvt.f64.f32 d6,s12\n"
      "vcvt.f64.f32 d7,s11\n"
      "vmla.f64 d6,d7,%P[d]\n"
      :[h]"=&t"(height)
      :[w]"r"(w),[q]"r"(q),[previous]"r"(w+204),[current]"r"(w+156),
       [curve]"r"(LD32(w+116)),[history]"r"(w+120),
       [a]"w"(double(r2*r)),[b]"t"((3.f*t)*r2),[c]"w"(double((3.f*t2)*r)),[d]"w"(double(t2*t))
      :"memory","s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s13","s14","s15");
#else
    __builtin_memcpy(p<void>(w+204),p<void>(q),12);
    ST32(w+156,LD32(q));ST32(w+160,LD32(w+288));ST32(w+164,LD32(q+8));
    const unsigned curve=LD32(w+116);
    ddHistory142(w,curve);
    // Fixed t. Preserve all three axes and both rounded steps of each weight.
    constexpr float t=0x1.e66666p-1f, r=1.f-t, t2=t*t, r2=r*r;
    auto filtered=[&](unsigned a) __attribute__((always_inline)){
       const float h1=load163(a+12)*((3.f*t)*r2);
       const float h2=float(ddWheelMAdd(load163(a),r2*r,h1));
       const float h3=float(ddWheelMAdd(load163(a+24),(3.f*t2)*r,h2));
       return float(ddWheelMAdd(load163(a+36),t2*t,h3));
    };
    (void)filtered(curve);const float height=filtered(curve+4);(void)filtered(curve+8);
#endif
    store163(w+288,height);
    if(height>load163(w+196))store163(w+196,height);
 }
 ST32(w+644,LD32(q));ST32(w+648,LD32(w+288));ST32(w+652,LD32(q+8));
 if(attr==2 || attr==18) {
 __builtin_memcpy(p<void>(w+120),p<void>(w+132),12);
 __builtin_memcpy(p<void>(w+132),p<void>(w+144),12);
 __builtin_memcpy(p<void>(w+144),p<void>(w+156),12);
 }
 const unsigned obj=LD32(w+56);ST32(w+712,obj?LD32(obj+268):0);
 const unsigned b=LD32(w+12);
 if(attr==2||attr==18||attr==10||load163(b+768)<0.f||
    (load163(b+768)<.1f&&!(LD32(b+1392)&0x100000u))||
    (LD8(LD32(b+180)+116)&0x20)||(LD8(LD32(b+184)+8)&0x20)){
    ST32(w+180,LD32(w+176));ST32(w+292,LD32(w+292)&~1u);return;
 }

 auto product=mul;
 // Preserve the original VFP compare direction and final condition flags.
 auto cap=[](float upper,float value) __attribute__((always_inline)){
    unsigned flags;
    __asm__ volatile("vcmpe.f32 %1,%2\n\tvmrs %0,fpscr":"=r"(flags):"t"(upper),"t"(value));
    return flags;
 };
 // B184. The six accumulators are contiguous and independent.
 auto accumulate184=[&](float fx,float fy,float fz,float mx,float my,float mz) __attribute__((always_inline)){
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    __asm__ volatile(
      "vldmia %[ptr],{s0-s5}\n"
      "vadd.f32 s0,s0,%[x]\n"
      "vadd.f32 s1,s1,%[y]\n"
      "vadd.f32 s2,s2,%[z]\n"
      "vadd.f32 s3,s3,%[tx]\n"
      "vadd.f32 s4,s4,%[ty]\n"
      "vadd.f32 s5,s5,%[tz]\n"
      "vstmia %[ptr],{s0-s5}\n"
      ::[ptr]"r"(b+716),[x]"t"(fx),[y]"t"(fy),[z]"t"(fz),[tx]"t"(mx),[ty]"t"(my),[tz]"t"(mz)
      :"memory","s0","s1","s2","s3","s4","s5");
#else
    store163(b+716,add(load163(b+716),fx));
    store163(b+720,add(load163(b+720),fy));
    store163(b+724,add(load163(b+724),fz));
    store163(b+728,add(load163(b+728),mx));
    store163(b+732,add(load163(b+732),my));
    store163(b+736,add(load163(b+736),mz));
#endif
 };
 auto apply=[&](unsigned point,float fx,float fy,float fz) __attribute__((always_inline)){
    float ax=load163(point)-load163(b+572),ay=load163(point+4)-load163(b+576),az=load163(point+8)-load163(b+580);
    float ty=float(ddWheelMAdd(ax,fz,-double(mul(fx,az))));
    float tx=float(ddWheelMAdd(ay,fz,-double(mul(fy,az))));
    (void)ddWheelMAdd(ax,fy,-double(mul(ax,fx)));
    float tz=float(ddWheelMAdd(ay,fx,-double(mul(ax,fy))));
    accumulate184(fx,fy,fz,tx,-ty,-tz);
 };
 const float dx=load163(q)-load163(w+192),dy=load163(w+288)-load163(w+196),dz=load163(q+8)-load163(w+200);
 const float xx=dx*dx,yy=dy*dy;
 float distance=add(float(ddWheelMAdd(dz,dz,xx)),yy);
 (void)ddWheelMAdd(dz,dz,yy);
 if(distance!=0){
    double seed=ddCameraGekkoSeedForView(distance);
    float sq=float(ddCamGekkoSeedSquare(seed)), correction=float(ddWheelMAdd(sq,distance,-3.));
    float inv;
    __asm__("vnmul.f32 %0,%1,%2":"=t"(inv):"t"(correction),"t"(float(.5*seed)));
    distance=mul(inv,distance);
 }
 double length64;
 __asm__("vsub.f64 %P0,%P1,%P2":"=w"(length64):"w"(double(distance)),"w"(double(radius)));
 float length=float(length64);
 const float rest=load163(w+176),prior=load163(w+180);
 if(length>rest){
    length=float(ddWheelMAdd(.35f,rest-prior,prior));
    if(length<.001&&length>-.001)length=0.f;
    if(cap(rest,length)&0x80000000u)length=rest;
    ST32(w+292,LD32(w+292)&~1u);
 }else{
    ST32(w+292,LD32(w+292)|1u);
    if(length<0)length=0;
    float damping=0;
    if(length!=rest){
       float delta=length-prior;
       bool expanding=delta>=0;
       float slope;
       if(expanding)slope=delta/load163(w+696);
       else{
          double ratio;
          __asm__("vdiv.f64 %P0,%P1,%P2":"=w"(ratio):"w"(double(delta)),"w"(-double(load163(w+696))));
          slope=float(ratio);
       }
       float factor=1.f-slope;
       if(factor<=.1f)factor=.1f;
       damping=mul(product(load163(w+(expanding?284:280)),factor),delta);
    }
    float gain=1.f-(length/(rest*load163(w+680))-1.f);
    if(gain>1.f)gain*=0x1.f5c290p-1f;
    if(gain>load163(w+684))gain=load163(w+684);
    if(gain<load163(w+688))gain=load163(w+688);
    const float mass=load163(b+932);
    const float spring=product(length-rest,-product(gain,mul(1.f,load163(w+168))));
    const float drag=mul(product(load163(w+172),damping),mul(mass,0x1.a36e2ep-16f));
    const float ratio=mul(load163(p32(wheel_8036ba34)+4*LD32(b+1448)),load163(w+660));
    float load=mul(ratio,float(ddWheelMAdd(spring,mul(mass,0x1.4f8b58p-16f),-double(drag))));
    const float maximum=95.f*mass;
    if(cap(maximum,load)&0xc0000000u)load=maximum;
    if(!(LD32(b+1400)&4))load=mass;
    float lateral=(LD32(b+1392)&3)?.2f:0x1.75c29p-1f;
    float ax=load163(b+764),ay=load163(b+768),az=load163(b+772);
    const float operand171=mul(1.f,load);
    float fx=mul(product(ax,operand171),lateral),fy=product(ay,operand171),fz=mul(product(az,operand171),lateral);
    store163(w+216,-float(ddWheelMAdd(distance,ax,-double(load163(w+192)))));
    store163(w+220,-float(ddWheelMAdd(distance,ay,-double(load163(w+196)))));
    store163(w+224,-float(ddWheelMAdd(distance,az,-double(load163(w+200)))));
    apply(w+216,fx,fy,fz);store163(w+188,load);
 }
 store163(w+180,length);
 // Gravity contributes only on Y. All products added to the rounded
 // terms are signed zeros for finite lever arms. Use the original
 // product directions, including the +/-0 cases and IEEE flags.
 {
    const float fy=mul(load163(w+656),load163(b+940));
    float ax=load163(w+192)-load163(b+572),ay=load163(w+196)-load163(b+576),az=load163(w+200)-load163(b+580);
    auto plusZero=[](float a,float r) __attribute__((always_inline)){
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__ARM_FEATURE_FMA)
       __asm__ volatile("vmla.f32 %0,%1,%2":"+&t"(r):"t"(a),"t"(0.f));return r;
#else
       return float(ddWheelMAdd(a,0.f,r));
#endif
    };
    const float ty=plusZero(ax,-mul(0.f,az));
    const float tx=plusZero(ay,-mul(fy,az));
    const float tz=plusZero(ay,-mul(ax,fy));
    accumulate184(0.f,fy,0.f,tx,-ty,-tz);
 }
 ST8(w+676,255);
}
static float curves[8][4][12];
static bool race(KartSus*s){
    auto r=RCMGetManager();auto b=s?s->mBody:nullptr;
    return b&&r&&r->mRaceInfo&&r->getConsoleNumber()==1&&(r->isRaceModeGp()||r->isRaceModeTA())&&
           unsigned(b->mIdx)<21&&unsigned(b->mMynum)<8;
}
template<void(*F)(CPU*)> static __attribute__((noinline)) void run(KartSus*s,unsigned wheel){
    alignas(16) u8 stk[1792];CPU v={};v.r[1]=p32(stk+sizeof(stk)-32);v.r[3]=p32(s);v.r[4]=wheel;
    F(&v);
}

static inline __attribute__((always_inline)) float loadTire163(unsigned address){
 float value;__builtin_memcpy(&value,__builtin_assume_aligned(p<void>(address),4),4);return value;
}
static inline __attribute__((always_inline)) void storeTire163(unsigned address,float value){
 __builtin_memcpy(__builtin_assume_aligned(p<void>(address),4),&value,4);
}
extern "C" __attribute__((noinline)) void ddTire133(KartSus*self){
 // B187. Same Gekko hardware coefficients as native/camera.c,
 // GEKKO-SEED-NOTICE.txt. One packed row contains base + 11-bit step.
 auto seed187=[](float value) __attribute__((always_inline))->double {
   unsigned u;__builtin_memcpy(&u,&value,4);
   const unsigned ex=u>>23; // sums of squares, negative zero bypasses seed
   if(__builtin_expect(ex-1u>=254u,0))return ddCameraGekkoSeedForView(value);
   // B225. Original Gekko coefficients, split at build time. ARM11
   // loads a complete pair, then computes base + step * residual.
   static const int pair225[32][2]={
    {27781120,-1384},
    {24950784,-1267},
    {22358016,-1165},
    {19972096,-1077},
    {17768448,-999},
    {15724544,-930},
    {13819904,-869},
    {12042240,-814},
    {10375168,-764},
    {8810496,-720},
    {7335936,-680},
    {5945344,-643},
    {4628480,-609},
    {3381248,-579},
    {2197504,-550},
    {1071104,-523},
    {67084288,-1956},
    {63082496,-1792},
    {59416576,-1648},
    {56041472,-1522},
    {52924416,-1412},
    {50032640,-1316},
    {47341568,-1228},
    {44826624,-1150},
    {42471424,-1082},
    {40259584,-1018},
    {38174720,-962},
    {36204544,-910},
    {34344960,-862},
    {32579584,-818},
    {30904320,-778},
    {29310976,-742},
   };
   const unsigned bin=(uint16_t)(u>>8);
   const int *pair=pair225[bin>>11];
   const unsigned mant=pair[0]+pair[1]*(bin&2047u);
   const unsigned biased=1086u-((ex+1u)>>1);
   uint64_t bits=((uint64_t)biased<<52)|((uint64_t)mant<<26);
   double result;__builtin_memcpy(&result,&bits,8);return result;
 };
 auto square187=[](double seed) __attribute__((always_inline)){
   uint64_t raw;__builtin_memcpy(&raw,&seed,8);
   uint64_t rounded=(raw&0xfffffffff8000000ull)+(raw&0x08000000ull);
   double c;__builtin_memcpy(&c,&rounded,8);
   return seed*c;
 };
 // Tire contact B133. The translated implementation remains intact.
 unsigned saved;
 __asm__ volatile("vmrs %0,fpscr":"=r"(saved)::"memory");
 const unsigned s=p32(self);
 auto exceptional=[](unsigned a) __attribute__((always_inline)){
    const unsigned bits=LD32(a)&0x7fffffffu;
    return bits && (bits-0x00800000u)>=0x7f000000u;
 };
 // 802A197C exits before reading the body in these cases.
 if(LD32(s+96)==2)return;
 const unsigned mag=LD32(s+188)&0x7fffffffu;
 if(!mag){
    __asm__ volatile("vcmp.f32 %0,#0.0"::"t"(loadTire163(s+188)):"memory");
    return;
 }
 if(saved&0x00f79f00u || (mag-0x00800000u)>=0x7f000000u)
     return run<fn_802A197C>(self,0);
 const unsigned b=LD32(s+12);
 if((LD32(b+1392)&0x202000u)|| exceptional(b+1328)||exceptional(b+1332)||exceptional(b+1336))
     return run<fn_802A197C>(self,0);
 struct V{float x,y,z;};
 auto read=[](unsigned addr) __attribute__((always_inline)){return V{loadTire163(addr),loadTire163(addr+4),loadTire163(addr+8)};};
 auto scale=[](V a,float t) __attribute__((always_inline)){return V{a.x*t,a.y*t,a.z*t};};
 auto add=[](V a,V d) __attribute__((always_inline)){return V{a.x+d.x,a.y+d.y,a.z+d.z};};
 auto sub=[](V a,V d) __attribute__((always_inline)){return V{a.x-d.x,a.y-d.y,a.z-d.z};};
 auto cross=[](V a,V q) __attribute__((always_inline)){
   float y=float(ddWheelMAdd(a.x,q.z,-(q.x*a.z)));
   float x=float(ddWheelMAdd(a.y,q.z,-(q.y*a.z)));
   (void)ddWheelMAdd(a.x,q.y,-(q.x*a.x));
   float z=float(ddWheelMAdd(a.y,q.x,-(q.y*a.x)));
   return V{x,-y,-z};
 };
 auto len2=[](V a) __attribute__((always_inline)){
   float v=float(ddWheelMAdd(a.z,a.z,a.x*a.x));
   (void)ddWheelMAdd(a.z,a.z,a.y*a.y);
   return v+a.y*a.y;
 };
 auto axis=[&](unsigned col) __attribute__((always_inline)){
   auto row=[&](unsigned rowOffset) __attribute__((always_inline)){
     unsigned r=b+272+rowOffset,m=s+296+col;
     float t=float(ddWheelMAdd(loadTire163(m),loadTire163(r),loadTire163(m+16)*loadTire163(r+4)));
     return float(ddWheelMAdd(loadTire163(m+32),loadTire163(r+8),t));
   };
   return V{row(0),row(16),row(32)};
 };
 V axle=axis(0);
 const V n=read(s+228);
 V tangent=cross(axle,n);
 float length=len2(tangent);
 // B183. All body matrix components have already been used by axle.
 // If any was nonfinite, tangent and length cannot be finite. Only
 // optimize exact basis columns for which discarded products are exact.
 // Accumulated status is retained before comparisons and seed calls.
 unsigned bits183;__builtin_memcpy(&bits183,&length,4);
 if(__builtin_expect(((bits183&0x7f800000u)==0x7f800000u) ||
    (((LD32(s+316)^0x3f800000u)|LD32(s+300)|LD32(s+332))<<1),0)){
    (void)axis(4);(void)axis(8);
 }else if(__builtin_expect(((LD32(s+336)^0x3f800000u)|LD32(s+304)|LD32(s+320))<<1,0)){
    (void)axis(8);
 }
 if(!(length<=0x1p-18f)){
   float seed=float(seed187(length));
   tangent=scale(tangent,(.5f*seed)*float(-ddWheelMAdd(length,seed*seed,-3.)));
 }
 const V arm=sub(read(s+216),read(b+572));
 V relative=scale(arm,5.f*loadTire163(s+636));
 V spin=scale(tangent,3.f*(-200.f*loadTire163(s+272)));
 float pending=1.f;
 if(loadTire163(b+1112)<=30.f&&!(LD32(b+1392)&3)){
   float old=loadTire163(s+640);
   float gain=float(ddWheelMAdd(.2f,.4f-old,old));
   if(gain<.001&&gain>-.001)gain=0;
   pending=gain;
   relative=scale(relative,gain);
 }
 const V angular=read(b+704);
 // J134 CrsGround::getSplashCode at 0x182e3c. Both sites read
 // the same ground before any state is committed.
 const unsigned surface=LD32(b+80)?0:LD32(b+76);
 const bool splash135=surface && LD8(surface+35)==1;
 V swing=cross(scale(angular,splash135?0x1.c49ba6p-3f:0x1.333334p-3f),relative);
 V velocity=add(add(read(b+608),swing),spin);
 V projected{};
 if(!(len2(velocity)<=0x1p-18f)){
   float dot=float(ddWheelMAdd(n.x,velocity.x,n.y*velocity.y));
   dot=float(ddWheelMAdd(n.z,velocity.z,dot));
   float d=velocity.z*velocity.z+(velocity.x*velocity.x+velocity.y*velocity.y);
   projected=scale(n,dot/d);
 }
 velocity=sub(velocity,scale(projected,splash135?0x1.266666p+1f:0x1.133334p+1f));
 const float load=loadTire163(s+188);
 V lateral=cross(cross(velocity,tangent),tangent);
 V force=add(scale(velocity,-load),scale(lateral,load*((LD32(b+1392)&3)?250.f:280.f)));
 const unsigned attr=LD32(b+120);

 const bool medium=attr<18&&((0x21809u>>attr)&1);
 float mu=loadTire163(b+(medium?1332:attr==4?1336:1328));
 if((attr&255)==6||LD32(b+1420)==3)mu=0;
 else if((LD32(b+1392)&0x20074000)||(LD32(b+1396)&0x400))mu=loadTire163(b+1328);
 if(mu>1.f)mu=loadTire163(b+1328);
 const float limit=mu*load;
 float size=len2(force);
 if(size!=0){
   double seed=seed187(size);
   float square=float(square187(seed));
   float f=float(-ddWheelMAdd(square,size,-3.));
   size=size*(f*float(.5*seed));
 }
 if(size!=0&&size>limit){double ratio;__asm__("vdiv.f64 %P0,%P1,%P2":"=w"(ratio):"w"(double(limit)),"w"(double(size)));force=scale(force,float(ratio));}
 const V torque=cross(arm,force);
 const V net=add(read(b+716),force),moment=add(read(b+728),torque);
 float dot=float(ddWheelMAdd(force.x,tangent.x,force.y*tangent.y));
 (void)ddWheelMAdd(force.y,tangent.y,force.z*tangent.z);
 dot+=force.z*tangent.z;
 const float reaction=float(-ddWheelMAdd(4.,dot/loadTire163(b+932),-loadTire163(s+272)));
 auto bad=[](float v) __attribute__((always_inline)){
    unsigned u;__builtin_memcpy(&u,&v,4);return (u&0x7f800000u)==0x7f800000u;
 };
 if(bad(reaction)||bad(pending)||bad(net.x)||bad(net.y)||bad(net.z)||
    bad(moment.x)||bad(moment.y)||bad(moment.z)||bad(size)||bad(limit)){
    __asm__ volatile("vmsr fpscr,%0"::"r"(saved):"memory");
    return run<fn_802A197C>(self,0);
 }
 storeTire163(s+640,pending);ST8(s+676,attr);
 storeTire163(b+716,net.x);storeTire163(b+720,net.y);storeTire163(b+724,net.z);
 storeTire163(b+728,moment.x);storeTire163(b+732,moment.y);storeTire163(b+736,moment.z);storeTire163(s+272,reaction);
}
extern "C" __attribute__((noinline)) void ddLightTire135(KartSus*self){
 // All loads below are 4-byte aligned floats in KartSus or KartBody.
 auto road136=[](unsigned a) __attribute__((always_inline)){return *p<const float>(a);};
 // Low detail: VFP scalar math, no simulation of paired register flags.
 auto fma135=[](float a,float b,float z) __attribute__((always_inline)){return a*b+z;};
 auto sqrt135=[](float x) __attribute__((always_inline)){float d;__asm__("vsqrt.f32 %0,%1":"=t"(d):"t"(x));return d;};
 unsigned saved;
 __asm__ volatile("vmrs %0,fpscr":"=r"(saved)::"memory");
 const unsigned s=p32(self);
 auto exceptional=[](unsigned a) __attribute__((always_inline)){
    const unsigned bits=LD32(a)&0x7fffffffu;
    return bits && (bits-0x00800000u)>=0x7f000000u;
 };
 // 802A197C exits before reading the body in these cases.
 if(LD32(s+96)==2)return;
 const unsigned mag=LD32(s+188)&0x7fffffffu;
 if(!mag){
    __asm__ volatile("vcmp.f32 %0,#0.0"::"t"(road136(s+188)):"memory");
    return;
 }
 if(saved&0x00f79f00u || (mag-0x00800000u)>=0x7f000000u)
     return ddTire133(self);
 const unsigned b=LD32(s+12);
 if((LD32(b+1392)&0x202000u)|| exceptional(b+1328)||exceptional(b+1332)||exceptional(b+1336))
     return ddTire133(self);
 struct V{float x,y,z;};
 auto read=[&](unsigned addr) __attribute__((always_inline)){return V{road136(addr),road136(addr+4),road136(addr+8)};};
 auto scale=[](V a,float t) __attribute__((always_inline)){return V{a.x*t,a.y*t,a.z*t};};
 auto add=[](V a,V d) __attribute__((always_inline)){return V{a.x+d.x,a.y+d.y,a.z+d.z};};
 auto sub=[](V a,V d) __attribute__((always_inline)){return V{a.x-d.x,a.y-d.y,a.z-d.z};};
 auto cross=[&](V a,V q) __attribute__((always_inline)){
   float y=float(fma135(a.x,q.z,-(q.x*a.z)));
   float x=float(fma135(a.y,q.z,-(q.y*a.z)));
   (void)fma135(a.x,q.y,-(q.x*a.x));
   float z=float(fma135(a.y,q.x,-(q.y*a.x)));
   return V{x,-y,-z};
 };
 auto len2=[&](V a) __attribute__((always_inline)){
   float v=float(fma135(a.z,a.z,a.x*a.x));
   (void)fma135(a.z,a.z,a.y*a.y);
   return v+a.y*a.y;
 };
 auto axis=[&](unsigned col) __attribute__((always_inline)){
   auto row=[&](unsigned rowOffset) __attribute__((always_inline)){
     unsigned r=b+272+rowOffset,m=s+296+col;
     float t=float(fma135(road136(m),road136(r),road136(m+16)*road136(r+4)));
     return float(fma135(road136(m+32),road136(r+8),t));
   };
   return V{row(0),row(16),row(32)};
 };
 V axle=axis(0);
 const V n=read(s+228);
 V tangent=cross(axle,n);
 float length=len2(tangent);
 if(!(length<=0x1p-18f)){
   tangent=scale(tangent,1.f/sqrt135(length));
 }else return ddTire133(self);
 const V arm=sub(read(s+216),read(b+572));
 V relative=scale(arm,5.f*road136(s+636));
 V spin=scale(tangent,3.f*(-200.f*road136(s+272)));
 float pending=1.f;
 if(road136(b+1112)<=30.f&&!(LD32(b+1392)&3)){
   float old=road136(s+640);
   float gain=float(fma135(.2f,.4f-old,old));
   if(gain<.001&&gain>-.001)gain=0;
   pending=gain;
   relative=scale(relative,gain);
 }
 const V angular=read(b+704);
 // J134 CrsGround::getSplashCode at 0x182e3c. Both sites read
 // the same ground before any state is committed.
 const unsigned surface=LD32(b+80)?0:LD32(b+76);
 const bool splash135=surface && LD8(surface+35)==1;
 V swing=cross(scale(angular,splash135?0x1.c49ba6p-3f:0x1.333334p-3f),relative);
 V velocity=add(add(read(b+608),swing),spin);
 V projected{};
 const float d=len2(velocity);
 if(!(d<=0x1p-18f)){
   float dot=float(fma135(n.x,velocity.x,n.y*velocity.y));
   dot=float(fma135(n.z,velocity.z,dot));
   projected=scale(n,dot/d);
 }
 velocity=sub(velocity,scale(projected,splash135?0x1.266666p+1f:0x1.133334p+1f));
 const float load=road136(s+188);
 V lateral=cross(cross(velocity,tangent),tangent);
 V force=add(scale(velocity,-load),scale(lateral,load*((LD32(b+1392)&3)?250.f:280.f)));
 const unsigned attr=LD32(b+120);

 const bool medium=attr<18&&((0x21809u>>attr)&1);
 float mu=road136(b+(medium?1332:attr==4?1336:1328));
 if((attr&255)==6||LD32(b+1420)==3)mu=0;
 else if((LD32(b+1392)&0x20074000)||(LD32(b+1396)&0x400))mu=road136(b+1328);
 if(mu>1.f)mu=road136(b+1328);
 const float limit=mu*load;
 float size=len2(force);
 if(size>limit*limit)force=scale(force,limit/sqrt135(size));
 const V torque=cross(arm,force);
 const V net=add(read(b+716),force),moment=add(read(b+728),torque);
 float dot=float(fma135(force.x,tangent.x,force.y*tangent.y));
 (void)fma135(force.y,tangent.y,force.z*tangent.z);
 dot+=force.z*tangent.z;
 const float reaction=float(-fma135(4.,dot/road136(b+932),-road136(s+272)));
 auto bad=[](float v) __attribute__((always_inline)){
    unsigned u;__builtin_memcpy(&u,&v,4);return (u<<1)>=0xff000000u;
 };
 // Any nonfinite term propagates to the reduction. Overflow takes
 // the full solve before any write. Do not use with fast-math.
 const float check136=((reaction+pending)+(net.x+net.y))+((net.z+moment.x)+(moment.y+moment.z))+(size+limit);
 if(bad(check136)){
    __asm__ volatile("vmsr fpscr,%0"::"r"(saved):"memory");
    return ddTire133(self);
 }
 STF32(s+640,pending);ST8(s+676,attr);
 STF32(b+716,net.x);STF32(b+720,net.y);STF32(b+724,net.z);
 STF32(b+728,moment.x);STF32(b+732,moment.y);STF32(b+736,moment.z);STF32(s+272,reaction);
}
static void curve(KartSus*s,unsigned i){auto b=s->mBody;ST32(p32(s)+0x74,p32(curves[b->mMynum][i&3]));}
extern "C" __attribute__((noinline)) void ddSus136(KartSus* self){
 const unsigned w=p32(self),body=LD32(w+12);
 JGeometry::TVec3f samplePoint;
 const unsigned q=p32(&samplePoint);
 // paired suspension samples B132. The anchor and contact share local X/Z.
 const unsigned m=body+272;
 // Far GP only. No transformed offsets for lightning, guarded by the controller.
 auto add=[](float a,float b){return a+b;};
 auto mul=[](float a,float b){return a*b;};
 auto madd=[](float a,float b,float c){return a*b+c;};
 auto read136=[](unsigned a){return *p<const float>(a);};
 const float x=read136(w+260)+read136(w+308),y=read136(w+324),z=read136(w+340);
 const float radius=read136(w+252),sampleY=(y-radius)-read136(w+180);

#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__) && !defined(__ARM_FEATURE_FMA)
 // B164. Same per-row ARM11 operand order as J163s, including the
 // second row starting with the Z product. Wheel and body are distinct.
 __asm__ volatile(
    "vldmia %[mat],{s0-s11}\n"
    "vmul.f32 s0,%[x],s0\n"
    "vmul.f32 s6,%[z],s6\n"
    "vmul.f32 s8,%[x],s8\n"
    "vmla.f32 s0,%[z],s2\n"
    "vmla.f32 s6,%[x],s4\n"
    "vmla.f32 s8,%[z],s10\n"
    "vmov.f32 s2,s3\n"
    "vmov.f32 s4,s7\n"
    "vmov.f32 s10,s11\n"
    "vmla.f32 s2,s1,%[y]\n"
    "vmla.f32 s3,%[sy],s1\n"
    "vmla.f32 s4,s5,%[y]\n"
    "vmla.f32 s7,%[sy],s5\n"
    "vmla.f32 s10,s9,%[y]\n"
    "vmla.f32 s11,%[sy],s9\n"
    "vadd.f32 s3,s3,s0\n"
    "vadd.f32 s0,s2,s0\n"
    "vadd.f32 s1,s4,s6\n"
    "vadd.f32 s4,s7,s6\n"
    "vadd.f32 s2,s10,s8\n"
    "vadd.f32 s5,s11,s8\n"
    "vstmia %[out],{s0-s2}\n"
    "vstmia %[q],{s3-s5}\n"
    : : [mat]"r"(m), [out]"r"(w+192), [q]"r"(q),
        [x]"t"(x), [y]"t"(y), [z]"t"(z), [sy]"t"(sampleY)
    : "d0","d1","d2","d3","d4","d5","memory");
#else
 auto row=[&](unsigned k) __attribute__((always_inline)){
    const unsigned r=m+k*16;
    const float horiz=float(madd(read136(r+8),z,mul(x,read136(r))));
    float alt=horiz;
    const float up=read136(r+4);
    const float shift=read136(r+12);
    const float center=float(madd(shift,1.,mul(y,up)));
    const float sample=float(madd(shift,1.,mul(sampleY,up)));
    STF32(w+192+4*k,add(horiz,center));
    STF32(q+4*k,add(alt,sample));
 };
  row(0);row(1);row(2);
#endif
 auto store164=[](unsigned addr,float x) __attribute__((always_inline)){
    __builtin_memcpy(__builtin_assume_aligned(p<void>(addr),4),&x,4);
 };
 store164(w+188,0.f);ST32(w+292,LD32(w+292)&~4u);

 CrsGround *ground=p<CrsGround>(w+20);
 ground->searchBase(nullptr,*p<JGeometry::TVec3f>(q),*p<JGeometry::TVec3f>(w+204),
                    0x1350u+ddWheelQuery135);
 const unsigned attr=LD32(w+96);
 if(attr!=2 && attr!=18){
    store164(w+288,ground->getHeight());
    ground->getNormal(p<JGeometry::TVec3f>(w+228));
    __builtin_memcpy(p<void>(w+204),p<void>(q),12);
    ST32(w+156,LD32(q));ST32(w+160,LD32(w+288));ST32(w+164,LD32(q+8));
    const unsigned curve=LD32(w+116);
    ddHistory142(w,curve);
    // Fixed t. Preserve all three axes and both rounded steps of each weight.
    constexpr float t=0x1.e66666p-1f, r=1.f-t, t2=t*t, r2=r*r;
    auto filtered=[&](unsigned a) __attribute__((always_inline)){
       const float h1=read136(a+12)*((3.f*t)*r2);
       const float h2=float(madd(read136(a),r2*r,h1));
       const float h3=float(madd(read136(a+24),(3.f*t2)*r,h2));
       return float(madd(read136(a+36),t2*t,h3));
    };
    (void)filtered(curve);const float height=filtered(curve+4);(void)filtered(curve+8);
    store164(w+288,height);
    if(height>read136(w+196))store164(w+196,height);
 }
 ST32(w+644,LD32(q));ST32(w+648,LD32(w+288));ST32(w+652,LD32(q+8));
 if(attr==2 || attr==18) {
 __builtin_memcpy(p<void>(w+120),p<void>(w+132),12);
 __builtin_memcpy(p<void>(w+132),p<void>(w+144),12);
 __builtin_memcpy(p<void>(w+144),p<void>(w+156),12);
 }
 const unsigned obj=LD32(w+56);ST32(w+712,obj?LD32(obj+268):0);
 const unsigned b=body;
 if(attr==2||attr==18||attr==10||read136(b+768)<0.f||
    (read136(b+768)<.1f&&!(LD32(b+1392)&0x100000u))||
    (LD8(LD32(b+180)+116)&0x20)||(LD8(LD32(b+184)+8)&0x20)){
    ST32(w+180,LD32(w+176));ST32(w+292,LD32(w+292)&~1u);return;
 }

 auto product=mul;
 auto apply=[&](unsigned point,float fx,float fy,float fz) __attribute__((always_inline)){
    float ax=read136(point)-read136(b+572),ay=read136(point+4)-read136(b+576),az=read136(point+8)-read136(b+580);
    float ty=float(madd(ax,fz,-float(mul(fx,az))));
    float tx=float(madd(ay,fz,-float(mul(fy,az))));
    float tz=float(madd(ay,fx,-float(mul(ax,fy))));
    store164(b+716,add(read136(b+716),fx));
    store164(b+720,add(read136(b+720),fy));
    store164(b+724,add(read136(b+724),fz));
    store164(b+728,add(read136(b+728),tx));
    store164(b+732,add(read136(b+732),-ty));
    store164(b+736,add(read136(b+736),-tz));
 };
 const float dx=read136(q)-read136(w+192),dy=read136(w+288)-read136(w+196),dz=read136(q+8)-read136(w+200);
 const float xx=dx*dx,yy=dy*dy;
 float distance=add(float(madd(dz,dz,xx)),yy);
 distance=__builtin_sqrtf(distance);
 float length=distance-radius;
 const float rest=read136(w+176),prior=read136(w+180);
 if(length>rest){
    length=float(madd(.35f,rest-prior,prior));
    if(length<.001&&length>-.001)length=0.f;
    if(length>rest)length=rest;
    ST32(w+292,LD32(w+292)&~1u);
 }else{
    ST32(w+292,LD32(w+292)|1u);
    if(length<0)length=0;
    float damping=0;
    if(length!=rest){
       float delta=length-prior;
       bool expanding=delta>=0;
       float slope=delta/(expanding?read136(w+696):-read136(w+696));
       float factor=1.f-slope;
       if(factor<=.1f)factor=.1f;
       damping=mul(product(read136(w+(expanding?284:280)),factor),delta);
    }
    float gain=1.f-(length/(rest*read136(w+680))-1.f);
    if(gain>1.f)gain*=0x1.f5c290p-1f;
    if(gain>read136(w+684))gain=read136(w+684);
    if(gain<read136(w+688))gain=read136(w+688);
    const float mass=read136(b+932);
    const float spring=product(length-rest,-float(product(gain,read136(w+168))));
    const float drag=mul(product(read136(w+172),damping),mul(mass,0x1.a36e2ep-16f));
    const float ratio=mul(read136(p32(wheel_8036ba34)+4*LD32(b+1448)),read136(w+660));
    float load=mul(ratio,float(madd(spring,mul(mass,0x1.4f8b58p-16f),-float(drag))));
    const float maximum=95.f*mass;
    if(load>=maximum)load=maximum;
    if(!(LD32(b+1400)&4))load=mass;
    float lateral=(LD32(b+1392)&3)?.2f:0x1.75c29p-1f;
    float ax=read136(b+764),ay=read136(b+768),az=read136(b+772);
    float fx=mul(product(ax,load),lateral),fy=product(ay,load),fz=mul(product(az,load),lateral);
    store164(w+216,-float(madd(distance,ax,-float(read136(w+192)))));
    store164(w+220,-float(madd(distance,ay,-float(read136(w+196)))));
    store164(w+224,-float(madd(distance,az,-float(read136(w+200)))));
    apply(w+216,fx,fy,fz);store164(w+188,load);
 }
 store164(w+180,length);
 apply(w+192,0.f,mul(read136(w+656),read136(b+940)),0.f);
 ST8(w+676,255);
}

// Four unique wheel & curve owners of exactly this one kart. The near path has no read of ddWheelQuery135.
extern "C" __attribute__((noinline)) void ddNearFleet155(KartSus**w){
 for(unsigned j=0;j<4;j++){curve(w[j],j);ddNearSus155(w[j]);}
 for(unsigned j=0;j<4;j++)ddTire133(w[j]);
}
extern "C" __attribute__((noinline)) void ddFourTires156(KartSus**w){for(unsigned j=0;j<4;++j)ddTire133(w[j]);}
extern "C" __attribute__((noinline)) void ddFarPack136(KartSus **wheels,KartBody *b){
    // C190: only the single-player remote, grounded controller can enter this function.
    // One supporting plane. No spring solve, damper, or wheel ground probes.
    auto sled=[&]() __attribute__((always_inline)){
        const unsigned body=p32(b);
        auto f=[](unsigned a) __attribute__((always_inline))->float&{return *p<float>(a);};
        auto a=p32(wheels[0]);
        unsigned face=LD32(a+52);
        if(!face || b->mMynum!=ddWheelQuery135 || !ddWheelQuery135 || ddWheelQuery135>=8 || !(b->_2fc.y>.99f) ||
           (LD32(body+1392)&0x202003u) || !(f(body+1136)>.05f && f(body+932)>0.f))return false;
        for(unsigned i=0;i<4;i++){
            auto s=p32(wheels[i]);
            if(LD32(s+52)!=face || LD32(s+96)!=1 || ! (f(s+188)>0.f && (LD32(s+292)&1)))return false;
        }
        auto ctrl=GetKartCtrl();auto camera=RCMGetManager()->getCamera(0);
        auto eye=camera?camera->GetCameraPos():nullptr;
        auto player=ctrl?ctrl->getKartBody(0):nullptr;
        auto far=[&](const auto &pos) __attribute__((always_inline)){
            float x=pos.x-b->mPos.x,z=pos.z-b->mPos.z;
            return x*x+z*z>1600.f*1600.f;
        };
        if(!eye || !player || !far(*eye) || !far(player->mPos) || !(f(a+64)>.995f))return false;
        if(!wheels[0]->mCrsGnd.floor190(b->mPos))return false;
        const float nx=f(a+60),ny=f(a+64),nz=f(a+68),hx=-nx/ny,hz=-nz/ny;
        const float dy=(hx*b->mVel.x+hz*b->mVel.z)-b->mVel.y;
        const float mass=f(body+932), target=mass*(dy/f(body+1136)),support=target-f(body+720);
        if(!(support>mass*4.f && support<mass*20.f))return false;
        const float quarter=support*.25f;
        const float h=f(a+108),x0=f(a+24),z0=f(a+32);
        // Single contact at the centre. Keep four mount records for handoff.
        // No elastic energy. Fixed gaps survive only until ordinary suspension resumes.
        for(unsigned i=0;i<4;i++){
            auto s=p32(wheels[i]);
            const float x=f(s+260)+f(s+308),y=f(s+324),z=f(s+340);
            auto axis=[&](unsigned r) __attribute__((always_inline)){return (x*f(r)+z*f(r+8))+(f(r+12)+f(r+4)*y);};
            float px=axis(body+272),py=axis(body+288),pz=axis(body+304);
            float dist=f(s+252)+f(s+180);
            float qx=px-dist*b->_2fc.x,qz=pz-dist*b->_2fc.z;
            float qy=h+hx*(qx-x0)+hz*(qz-z0);
            curve(wheels[i],i);
            f(s+192)=px;f(s+196)=py;f(s+200)=pz;
            __builtin_memcpy(p<void>(s+36),p<void>(s+204),12);
            f(s+204)=qx;f(s+208)=py-dist*b->_2fc.y;f(s+212)=qz;
            __builtin_memcpy(p<void>(s+24),p<void>(s+204),12);
            f(s+216)=f(s+156)=f(s+644)=qx;
            f(s+220)=f(s+160)=f(s+648)=f(s+108)=f(s+288)=qy;
            f(s+224)=f(s+164)=f(s+652)=qz;
            ddHistory142(s,LD32(s+116));
            f(s+188)=quarter;
        }
        // Two virtual axle centres, one normal reaction. Steering and drive remain live.
        // Symmetric paired wheel contacts have no yaw from left/right offsets.
        for(unsigned i=0;i<4;i+=2){
            auto l=p32(wheels[i]),r=p32(wheels[i+1]);
            float x=f(l+216),y=f(l+220),z=f(l+224);
            f(l+216)=.5f*(x+f(r+216)); f(l+220)=.5f*(y+f(r+220)); f(l+224)=.5f*(z+f(r+224));
            const float spin=.5f*(f(l+272)+f(r+272));
            f(l+272)=spin; f(l+188)=support*.5f;
            ddLightTire135(wheels[i]);
            f(l+216)=x;f(l+220)=y;f(l+224)=z;
            f(l+188)=quarter;
            f(l+272)=f(r+272)=.5f*(spin+f(l+272));
            f(r+640)=f(l+640);ST8(r+676,LD8(l+676));
        }
        f(body+720)=target;
        f(body+728)=f(body+736)=0.f;
        f(body+740)=f(body+748)=0.f;
        ddReuseCount30+=4;ddSampleCount30-=4;ddFar135[ddWheelQuery135]+=4;
        return true;
    };
    if(sled())return;
    // Re-evaluate all four current ground probes before deciding which tire law applies.
    for(unsigned j=0;j<4;++j){
        KartSus *w=wheels[j];curve(w,j);ddSus136(w);
    }
    bool grounded=b->getTouchNum()==4;
    for(unsigned j=0;j<4;++j){
        KartSus *w=wheels[j];
        if(grounded && w->mCrsGnd.getAttribute()==CrsGround::Attr_1 &&
           w->_e4.y>.98f && w->mLoad>0.f)ddLightTire135(w);
        else ddTire133(w);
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

#include "Yamamoto/kartSus.h"

#include "JSystem/JAudio/JASFakeMatch2.h"

// Called in Unused Function
// void KartSus::getKartBody() {}

// comments inside functions are inline functions being called in that function

// PAL 802a0a60..802a12f4. The start-grid body pose consumes all four
// wheel contacts immediately after NormalInit, before the first tick.
#include "Yamamoto/kartBody.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartParams.h"
#include <string.h>
extern float *ddSusSettings[21];

void KartSus::InitSettingParam(int wheel){
    int id=mBody->mIdx;
    const float *tune=ddSusSettings[id];
    const TireOp &t=TireOpData[id][wheel];
    const ArmOp &a=ArmOpData[id][wheel];
    const DumpOp &d=DumpOpData[id][wheel];
    mWheel=mLoader->getExModelWheel(wheel);
    mArm=mLoader->getExModelArm(wheel);
    mShock=mLoader->getExModelShock(wheel);
    _b0=_b4=_b8=tune[wheel<2?12:14];
    mTireRadius=t._8;
    PSMTXRotRad(_128,'z',(wheel&1)?0.174444f:-0.174444f);
    _128[0][3]=t._10;
    _128[1][3]=tune[wheel<2?13:15];
    _128[2][3]=t._14;
    PSMTXIdentity(_158);
    PSMTXIdentity(_188);
    for(int i=0;i<3;i++)_188[i][3]=_128[i][3];
    PSMTXIdentity(_1b8);
    _1b8[0][3]=a._0;_1b8[1][3]=a._4;_1b8[2][3]=a._8;
    PSMTXIdentity(_218);
    _218[0][3]=d._0;_218[1][3]=d._4;_218[2][3]=d._8;
}

void KartSus::InitTirePose(int wheel){
    const int id=mBody->mIdx;
    const TireOp &t=TireOpData[id][wheel];
    JGeometry::TVec3f local(_128[0][3]+t._c,_128[1][3]-mTireRadius-_b0,_128[2][3]);
    PSMTXMultVec(mBody->_110,&local,&_cc);
    mCrsGnd.reset();
    mCrsGnd.search(_cc,_cc);
    mCrsGnd.getNormal(&_e4);
    local.y=0;
    PSMTXMultVec(mBody->_110,&local,&_c0);
    _c0.y=mGroundHeight=mCrsGnd.getHeight();
    const BodyOp &body=*BodyOpData[id];
    float offset=mTireRadius-_b0*(wheel<2?body._8:body._c);
    _c0.x+=_e4.x*offset;
    _c0.y+=_e4.y*offset;
    _c0.z+=_e4.z*offset;
    _284.set(0,1,0);
    for(auto &point:_78)point=_c0;
}
void KartSus::Init(int wheel){
    if(ddwheel::race(this)&&mLoader&&unsigned(wheel)<4){ddwheel::curve(this,wheel);ddwheel::run<ddwheel::fn_802A10F0>(this,wheel);return;}
    _10c=_110=_278=0;
    mContactArmScale=TireParamsData[mBody->mIdx]->_18;
    mLowSpeedScale=0;
    _124=0;
    _d8.zero();_f0.zero();
    InitSettingParam(wheel);
    InitTirePose(wheel);
}
void KartSus::NormalInit(int wheel){Init(wheel);}
void KartSus::ResetInit(int wheel){Init(wheel);}

// Release_eu 802a12f4. Keep ground history in world coordinates. Apply
// suspension forces at the contact patch so pitch and roll use real torque.
#include "Yamamoto/kartThunder.h"
#include "Yamamoto/kartRescue.h"
#include "Yamamoto/kartCannon.h"
#include <math.h>
using DDVec=JGeometry::TVec3f;
void KartSus::DoSusAction(int index){
    if(ddwheel::race(this)){ddwheel::curve(this,index);ddwheel::ddSus134(this);return;}
    auto b=mBody;
    int wheel=index&3,id=b->mIdx,axle=wheel<2?0:2;
    if(!wheel)b->mTouchNum=0;
    auto tune=ddSusSettings[id];
    const TireOp &t=TireOpData[id][wheel];
    DDVec anchor(_128[0][3]+t._c,_128[1][3],_128[2][3]),sample;
    if(b->getThunder()->mFlags&1){
        float scale=b->getThunder()->getScale();
        anchor.x*=scale;anchor.z*=scale;
    }
    PSMTXMultVec(b->_110,&anchor,&_c0);
    anchor.y-=mTireRadius+_b4;
    PSMTXMultVec(b->_110,&anchor,&sample);
    mCrsGnd.search(sample,_cc);
    int attr=mCrsGnd.getAttribute();
    mLoad=0;_124&=~5;
    if(attr!=2&&attr!=18){
        mCrsGnd.getNormal(&_e4);
        _cc=sample;
        _78[3].set(sample.x,mCrsGnd.getHeight(),sample.z);
        mGroundHeight=.000125f*_78[0].y+.007125f*_78[1].y+.135375f*_78[2].y+.857375f*_78[3].y;
        _c0.y=__builtin_fmaxf(_c0.y,mGroundHeight);
    }
    _284.set(sample.x,mGroundHeight,sample.z);
    for(int i=0;i<3;i++)_78[i]=_78[i+1];
    auto &up=b->_2fc;
    if(attr==2||attr==18||attr==10||up.y<0||(up.y<.1f&&!(b->mCarStatus&0x100000))||
       ((b->getRescue()->mFlags|b->getCannon()->mFlags)&0x20)){
        _b4=_b0;return;
    }
    DDVec arm;
    arm.sub(_c0,_284);
    float dist=arm.length(),len=dist-mTireRadius;
    if(len>_b0){
        _b4=__builtin_fminf(_b0,_b4+.35f*(_b0-_b4));
    }else{
        _124|=1;++b->mTouchNum;
        len=__builtin_fmaxf(0,len);
        float delta=len-_b4;
        float damping=len==_b0?0:delta*tune[delta>=0?5:4]*__builtin_fmaxf(.1f,1-__builtin_fabsf(delta)/tune[11]);
        float gain=2-len/(_b0*tune[7]);
        if(gain>1)gain*=.98f;
        gain=__builtin_fminf(tune[8],__builtin_fmaxf(tune[9],gain));
        mLoad=b->_3a4*__builtin_fminf(95.f,91.f*(tune[axle]*gain*(_b0-len)*.00002f-tune[axle+1]*damping*.000025f));
        if(!(b->mGameStatus&4))mLoad=b->_3a4;
        float side=(b->mCarStatus&3)?.2f:.73f;
        DDVec force(up.x*mLoad*side,up.y*mLoad,up.z*mLoad*side);
        _d8.set(_c0.x-up.x*dist,_c0.y-up.y*dist,_c0.z-up.z*dist);
        b->DoForce(&_d8,&force);
        _b4=len;
    }
    DDVec weight(0.f,tune[6]*b->_3ac,0.f);
    b->DoForce(&_c0,&weight);
}

// Normal driving branch. Resolve slip in the road tangent plane and
// limit the combined traction vector by the available wheel load.
void KartSus::DoTireAction(){
    if(ddwheel::race(this)){
        if(ddwheel::ddWheelQuery135 && mBody->getTouchNum()==4 &&
           mCrsGnd.getAttribute()==CrsGround::Attr_1 && _e4.y>.98f && mLoad>0.f){
            ddwheel::ddLightTire135(this);return;
        }
        ddwheel::ddTire133(this);return;
    }
    auto b=mBody;
    if(!(b->mGameStatus&4)||mLoad<=0)return;
    DDVec axis,forward,arm,velocity,lateral,force;
    DDVec local(_128[0][0],_128[1][0],_128[2][0]);
    PSMTXMultVecSR(b->_110,&local,&axis);
    forward.cross(axis,_e4);
    float mag=forward.length();
    if(mag<.0001f)return;
    forward.scale(1.f/mag);
    arm.sub(_d8,b->mPos);
    // GM4P01 DoTireAction 802a1b3c..802a1d88. The angular part
    // uses a scaled arm. The force itself acts at the real contact.
    if(b->_458<=30.f&&!(b->mCarStatus&3))
        GetKartCtrl()->ChaseFnumber(&mLowSpeedScale,.4f,.2f);
    else mLowSpeedScale=1.f;
    arm.scale(5.f*mContactArmScale*mLowSpeedScale);
    bool spiral=b->mBodyGround.getSpiralCode()==1;
    velocity.cross(b->_2c0,arm);
    velocity.scale(spiral?.221f:.15f);
    velocity.add(b->mVel);
    velocity.x-=600.f*_110*forward.x;
    velocity.y-=600.f*_110*forward.y;
    velocity.z-=600.f*_110*forward.z;
    DDVec normal;
    GetKartCtrl()->VectorElement(&normal,&velocity,&_e4);
    normal.scale(spiral?2.3f:2.15f);
    velocity.sub(normal);
    lateral.cross(_e4,forward);
    float slip=velocity.dot(lateral);
    float longitudinal=-velocity.dot(forward)*mLoad;
    float corner=-((b->mCarStatus&3)?250.f:280.f)*slip*mLoad;
    force.scale(longitudinal,forward);
    lateral.scale(corner);
    force.add(lateral);
    int attr=mCrsGnd.getAttribute();
    float grip=attr==6?0:attr==3?b->_534:b->_530;
    mag=force.length();
    if(mag>0&&mag>grip*mLoad)force.scale(__builtin_fmaxf(0,grip*mLoad)/mag);
    b->DoForce(&_d8,&force);
    float reaction=4.f*force.dot(forward)/b->_3a4;
    _110-=reaction;
}
void KartSus::CircleFriction(JGeometry::TVec3<float> *, float) {}

f32 KartSus::GetCornerForce() {}

f32 KartSus::GetCircleFric() {}


#if defined(__arm__) && defined(__VFP_FP__)
__asm__(".set memset,ddLocalSpanFill");
#endif
