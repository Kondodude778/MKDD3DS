#include "Osako/ResMgr.h"
extern "C" void ddRoadFleetFinish157();
#include <stdint.h>
#include <math.h>
#include "Kaneshige/Objects/GeoCar.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/Course/CrsGround.h"
extern "C" double fma(double,double,double);
namespace ddtraffic {
// For two values representable as float the binary64 product is exact, so VFP
// separate multiply+add is identical to libm fma (including its f64 rounding).
// Keep libm fallback when either operand is not exactly representable.
static inline double ddFastFma(double a,double b,double z){
    if(__builtin_expect(double(float(a))==a && double(float(b))==b,1))return a*b+z;
    return ::fma(a,b,z);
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

static void fn_8017E848(CPU*c){c->r[3]=p32(p<CrsData>(c->r[3])->getPathData(c->r[4]));}
static void fn_8017E874(CPU*c){c->r[3]=p32(p<CrsData>(c->r[3])->getPointData(c->r[4],c->r[5]));}
static void fn_8017EA48(CPU*c){new(p<void>(c->r[3])) CrsGround(p<Course>(c->r[4]));}
static void fn_8017EB2C(CPU*c){p<CrsGround>(c->r[3])->search(*p<JGeometry::TVec3f>(c->r[4]));}
static void fn_8017EB5C(CPU*c){p<CrsGround>(c->r[3])->search(*p<JGeometry::TVec3f>(c->r[4]),*p<JGeometry::TVec3f>(c->r[5]));}
static void fn_80180370(CPU*c){c->f[1].d=p<CrsGround>(c->r[3])->getHeight();}
static void fn_80180378(CPU*c){p<CrsGround>(c->r[3])->getNormal(p<JGeometry::TVec3f>(c->r[4]));}
static void fn_80026A1C(CPU*);
static void fn_800AA4A0(CPU*);
static void fn_800AA504(CPU*);
static void fn_80190ECC(CPU*);
static void fn_801911B8(CPU*);
static void fn_801911E8(CPU*);
static void fn_80191B2C(CPU*);
static void fn_80192374(CPU*);
static void fn_801924F0(CPU*);
static void fn_80026A1C(CPU* c) {
c->f[3].u = c->f[1].u;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(ddFastFma(c->f[0].d, c->f[3].d, c->f[1].d)), v1 = (double)(float)(ddFastFma(c->ps1[0], c->f[3].d, c->ps1[1])); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(ddFastFma(c->f[2].d, c->f[3].d, c->f[1].d)), v1 = (double)(float)(ddFastFma(c->ps1[2], c->f[3].d, c->ps1[1])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
RET();
}
static void fn_800AA4A0(CPU* c) {
c->f[4].d=c->ps1[4]=0x1.0000000000000p-1;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v0 = (double)(float)(ddFastFma(c->f[1].d, c->f[1].d, c->f[0].d)), v1 = (double)(float)(ddFastFma(c->ps1[1], c->ps1[1], c->ps1[0])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[0]), v1 = (double)(float)(c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((CRB(2))) { goto L_800AA4E0; }
{ double v = 1.0 / sqrt(c->f[1].d); c->f[0].d = v;  }
c->f[3].d=c->ps1[3]=0x1.8000000000000p+1;
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(-ddFastFma(c->f[2].d, c->f[1].d, -c->f[3].d)); c->f[2].d = v; c->ps1[2] = v;  }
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
{ double v0 = (double)(float)(ddFastFma(c->f[0].d, c->f[3].d, -c->f[4].d)), v1 = (double)(float)(ddFastFma(c->ps1[0], c->ps1[3], -c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(ddFastFma(c->f[0].d, c->f[6].d, -c->f[7].d)), v1 = (double)(float)(ddFastFma(c->ps1[0], c->ps1[6], -c->ps1[7])); c->f[8].d = v0; c->ps1[8] = v1;  }
{ double v0 = c->ps1[5], v1 = c->ps1[5]; c->f[9].d = v0; c->ps1[9] = v1; }
{ double v0 = c->f[5].d, v1 = c->ps1[8]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } 
{ double v0 = -c->f[10].d, v1 = -c->ps1[10]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 10, 0, 0); } 
RET();
}
static void fn_80190ECC(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)132); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[5]=p32(RCMGetManager());
c->r[31] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)232));
c->r[29] = c->r[4];
c->r[5] = LD32((c->r[5] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[30] = LD32((c->r[5] + (uint32_t)1244));
c->r[3] = c->r[30];
c->lr = 0x80190F28u; fn_8017E848(c);
c->r[4] = c->r[29] & 0xFFFFu;
c->r[5] = c->r[29];
c->cr[0] = CMPU(c->r[4], 0xFFFFu);
if ((!CRB(2))) { goto L_80190F40; }
c->r[5] = 0x0u;
goto L_80190F54;
L_80190F40:
c->r[3] = LD16(c->r[3]);
c->r[0] = c->r[3] + (uint32_t)-1;
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_80190F54; }
c->r[5] = c->r[29] + (uint32_t)-1;
L_80190F54:
c->r[0] = c->r[5] + (uint32_t)1;
c->r[3] = c->r[30];
ST16((c->r[31] + (uint32_t)560), c->r[0]); 
c->r[29] = c->r[0] & 0xFFFFu;
c->r[4] = LD32((c->r[31] + (uint32_t)232));
c->r[4] = LD16((c->r[4] + (uint32_t)38));
c->lr = 0x80190F70u; fn_8017E874(c);
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
c->r[5] = c->r[29];
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[30];
{ uint32_t ea = (c->r[31] + (uint32_t)380); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)388); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[31] + (uint32_t)232));
c->r[4] = LD16((c->r[4] + (uint32_t)38));
c->lr = 0x80190F94u; fn_8017E874(c);
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x80190FB0u; fn_8017EA48(c);
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = c->r[31] + (uint32_t)380;
c->lr = 0x80190FBCu; fn_8017EB2C(c);
c->r[3] = c->r[1] + (uint32_t)20;
c->lr = 0x80190FC4u; fn_80180370(c);
{ uint32_t ea = (c->r[31] + (uint32_t)384); STF32(ea, c->f[1].d); } 
c->r[3] = c->r[31];
c->r[4] = 0x0u;
;
;
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
;
{ uint32_t ea = (c->r[31] + (uint32_t)384); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[4].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 2, 1, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v = (double)(float)(c->f[0].d + c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)384); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)380); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[0].d), v1 = (double)(float)(c->ps1[3] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)396); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)388); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)404); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)396); psq_load(c, ea, 2, 0, 0); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)404); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(ddFastFma(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(ddFastFma(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80191098; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8019105C; }
c->f[30].u = c->f[4].u;
goto L_80191080;
L_8019105C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddFastFma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_80191080:
{ uint32_t ea = (c->r[31] + (uint32_t)396); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)404); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)396); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)404); psq_store(c, ea, 0, 1, 0); } 
L_80191098:
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = c->r[31] + (uint32_t)408;
c->lr = 0x801910A4u; fn_80180378(c);
c->r[3] = c->r[31] + (uint32_t)408;
c->r[4] = c->r[31] + (uint32_t)396;
c->r[5] = c->r[31] + (uint32_t)420;
c->lr = 0x801910B4u; fn_800AA504(c);
{ uint32_t ea = (c->r[31] + (uint32_t)420); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)428); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddFastFma(c->f[27].d, c->f[27].d, c->f[2].d)), v1 = (double)(float)(ddFastFma(c->ps1[27], c->ps1[27], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80191138; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801910FC; }
c->f[29].u = c->f[4].u;
goto L_80191120;
L_801910FC:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddFastFma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_80191120:
{ uint32_t ea = (c->r[31] + (uint32_t)420); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)428); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)420); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)428); psq_store(c, ea, 0, 1, 0); } 
L_80191138:
c->r[3] = c->r[31];
c->lr = 0x80191140u; fn_801911B8(c);
c->r[3] = c->r[31];
c->lr = 0x80191148u; fn_801911E8(c);
{ uint32_t ea = (c->r[31] + (uint32_t)396); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)432); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)400); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)436); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)404); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)440); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)352); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)432); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)440); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)432); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)440); psq_store(c, ea, 0, 1, 0); } 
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
{ uint32_t ea = (c->r[1] + (uint32_t)132); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)228));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)224;
RET();
}
static void fn_801911B8(CPU* c) {
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)396); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)512); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)400); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)516); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)404); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)520); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)520); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)516); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)512); STF32(ea, c->f[1].d); } 
RET();
}
static void fn_801911E8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[4] = c->r[31] + (uint32_t)380;
{ uint32_t ea = (c->r[3] + (uint32_t)356); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[31] + (uint32_t)420;
c->r[5] = c->r[31] + (uint32_t)484;
c->lr = 0x80191210u; fn_80026A1C(c);
c->r[4] = c->r[31] + (uint32_t)484;
{ uint32_t ea = (c->r[31] + (uint32_t)360); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[4];
c->r[3] = c->r[31] + (uint32_t)408;
c->lr = 0x80191224u; fn_80026A1C(c);
c->r[4] = c->r[31] + (uint32_t)484;
{ uint32_t ea = (c->r[31] + (uint32_t)364); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[4];
c->r[3] = c->r[31] + (uint32_t)396;
c->lr = 0x80191238u; fn_80026A1C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)368); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[31] + (uint32_t)420;
c->r[4] = c->r[31] + (uint32_t)380;
c->r[5] = c->r[31] + (uint32_t)496;
c->lr = 0x8019124Cu; fn_80026A1C(c);
c->r[4] = c->r[31] + (uint32_t)496;
{ uint32_t ea = (c->r[31] + (uint32_t)372); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[4];
c->r[3] = c->r[31] + (uint32_t)408;
c->lr = 0x80191260u; fn_80026A1C(c);
c->r[4] = c->r[31] + (uint32_t)496;
{ uint32_t ea = (c->r[31] + (uint32_t)376); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[4];
c->r[3] = c->r[31] + (uint32_t)396;
c->lr = 0x80191274u; fn_80026A1C(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_80191B2C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-384); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)388), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)368); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)376); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)352); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)360); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)336); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)344); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)320); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)328); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)304); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)288); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)296); psq_store(c, ea, 26, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)272); ST64(ea, c->f[25].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_store(c, ea, 25, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)256); ST64(ea, c->f[24].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_store(c, ea, 24, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)240); ST64(ea, c->f[23].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_store(c, ea, 23, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)224); ST64(ea, c->f[22].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_store(c, ea, 22, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)208); ST64(ea, c->f[21].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_store(c, ea, 21, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)192); ST64(ea, c->f[20].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_store(c, ea, 20, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[19].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 19, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[18].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 18, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)148); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[31] = c->r[3];
c->r[3] = LDS16((c->r[3] + (uint32_t)562));
c->r[0] = c->r[3] + (uint32_t)512;
ST16((c->r[31] + (uint32_t)562), c->r[0]); 
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32((c->r[31] + (uint32_t)232));
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[29] = LD32((c->r[5] + (uint32_t)1244));
c->r[5] = LD16((c->r[31] + (uint32_t)560));
c->r[3] = c->r[29];
c->lr = 0x80191BDCu; fn_8017E874(c);
c->r[30] = c->r[3];
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)128); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)136); STF32(ea, c->f[0].d); } 
c->r[3] = LD16((c->r[31] + (uint32_t)560));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80191D94; }
c->r[4] = LD32((c->r[31] + (uint32_t)232));
c->r[0] = c->r[3] + (uint32_t)-1;
c->r[3] = c->r[29];
c->r[4] = LD16((c->r[4] + (uint32_t)38));
c->r[5] = c->r[0] & 0xFFFFu;
c->lr = 0x80191C1Cu; fn_8017E874(c);
c->f[2].d=c->ps1[2]=0x0.0p+0;
;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[30]; psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)8); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[20].d = v; c->ps1[20] = v; }
{ double v0 = (double)(float)(ddFastFma(c->f[20].d, c->f[20].d, c->f[5].d)), v1 = (double)(float)(ddFastFma(c->ps1[20], c->ps1[20], c->ps1[5])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80191CCC; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80191C90; }
c->f[25].u = c->f[4].u;
goto L_80191CB4;
L_80191C90:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddFastFma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[25].u = c->f[0].u;
L_80191CB4:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[25].d), v1 = (double)(float)(c->ps1[1] * c->f[25].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[25].d), v1 = (double)(float)(c->ps1[0] * c->f[25].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_80191CCC:
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x80191CDCu; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[19].d = v; c->ps1[19] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddFastFma(c->f[19].d, c->f[19].d, c->f[2].d)), v1 = (double)(float)(ddFastFma(c->ps1[19], c->ps1[19], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80191D60; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80191D24; }
c->f[24].u = c->f[4].u;
goto L_80191D48;
L_80191D24:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddFastFma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[24].u = c->f[0].u;
L_80191D48:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[24].d), v1 = (double)(float)(c->ps1[1] * c->f[24].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[24].d), v1 = (double)(float)(c->ps1[0] * c->f[24].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); } 
L_80191D60:
c->r[0] = LDS16((c->r[31] + (uint32_t)562));
;
c->f[1].d=c->ps1[1]=GeoCar::sTargetAmp;
c->r[4] = c->r[1] + (uint32_t)128;
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
c->r[3]=p32(&JMath::sincosTable_);
c->r[5] = c->r[4];
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + c->r[0]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)32;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x80191D94u; fn_80026A1C(c);
L_80191D94:
{ uint32_t ea = (c->r[1] + (uint32_t)128); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)484); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)492); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)400); psq_load(c, ea, 7, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)424); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)116); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)396); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)124); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)420); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 6, 0, 0); }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v0 = c->f[6].d, v1 = c->ps1[6]; c->f[3].d = v0; c->ps1[3] = v1; }
{ double v0 = (double)(float)(c->f[7].d * c->f[6].d), v1 = (double)(float)(c->ps1[7] * c->ps1[6]); c->f[7].d = v0; c->ps1[7] = v1;  }
{ double v0 = (double)(float)(c->f[4].d * c->f[3].d), v1 = (double)(float)(c->ps1[4] * c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(ddFastFma(c->f[5].d, c->f[2].d, c->f[7].d)), v1 = (double)(float)(ddFastFma(c->ps1[5], c->ps1[2], c->ps1[7])); c->f[6].d = v0; c->ps1[6] = v1;  }
{ double v0 = (double)(float)(ddFastFma(c->f[1].d, c->f[2].d, c->f[4].d)), v1 = (double)(float)(ddFastFma(c->ps1[1], c->ps1[2], c->ps1[4])); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v0 = (double)(float)(c->f[6].d + c->ps1[7]), v1 = (double)(float)(c->ps1[7]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[3].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddFastFma(c->f[2].d, c->f[2].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_80191E00; }
{ double v = 1.0 / sqrt(c->f[1].d); c->f[0].d = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
L_80191E00:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((CRB(2))) { goto L_80191E18; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
L_80191E18:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[4] = c->r[31] + (uint32_t)512;
c->f[19].u = c->f[2].u & 0x7FFFFFFFFFFFFFFFull;
c->r[5] = c->r[4];
{ uint32_t ea = (c->r[31] + (uint32_t)520); STF32(ea, c->f[0].d); } 
c->r[3] = c->r[31] + (uint32_t)420;
{ uint32_t ea = (c->r[31] + (uint32_t)516); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)512); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)476); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x80191E44u; fn_80026A1C(c);
c->r[3] = c->r[31] + (uint32_t)432;
c->lr = 0x80191E4Cu; fn_800AA4A0(c);
c->f[0].d=c->ps1[0]=0x1.99999a0000000p-2;
c->f[18].d=c->ps1[18]=0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[19].d, c->f[0].d);
if ((!CRB(0))) { goto L_80191EA4; }
{ uint32_t ea = (c->r[31] + (uint32_t)352); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_80191E74; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)508); STF32(ea, c->f[0].d); } 
goto L_80191ED8;
L_80191E74:
c->r[0] = LD16((c->r[31] + (uint32_t)482));
c->r[3] = ROTL(c->r[0], 31) & 0x1u; SET_CR0(c->r[3]);
c->r[0] = c->r[0] & 0xFFFFFFFDu;
ST16((c->r[31] + (uint32_t)482), c->r[0]); 
if ((!CRB(2))) { goto L_80191E94; }
c->f[0].d=c->ps1[0]=GeoCar::sAccValue;
{ uint32_t ea = (c->r[31] + (uint32_t)508); STF32(ea, c->f[0].d); } 
goto L_80191ED8;
L_80191E94:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->f[18].d=c->ps1[18]=0x1.e666660000000p-1;
{ uint32_t ea = (c->r[31] + (uint32_t)508); STF32(ea, c->f[0].d); } 
goto L_80191ED8;
L_80191EA4:
c->r[0] = LD16((c->r[31] + (uint32_t)482));
c->r[3] = ROTL(c->r[0], 31) & 0x1u; SET_CR0(c->r[3]);
c->r[0] = c->r[0] & 0xFFFFFFFDu;
ST16((c->r[31] + (uint32_t)482), c->r[0]); 
if ((!CRB(2))) { goto L_80191ECC; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=GeoCar::sAccValue;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)508); STF32(ea, c->f[0].d); } 
goto L_80191ED8;
L_80191ECC:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->f[18].d=c->ps1[18]=0x1.e666660000000p-1;
{ uint32_t ea = (c->r[31] + (uint32_t)508); STF32(ea, c->f[0].d); } 
L_80191ED8:
c->r[4] = c->r[31] + (uint32_t)512;
{ uint32_t ea = (c->r[31] + (uint32_t)508); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[4];
c->r[3] = c->r[31] + (uint32_t)396;
c->lr = 0x80191EECu; fn_80026A1C(c);
c->r[3] = c->r[31] + (uint32_t)432;
c->f[31].d=c->ps1[31]=GeoCar::sAirResistance;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[18].d), v1 = (double)(float)(c->ps1[1] * c->f[18].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[18].d), v1 = (double)(float)(c->ps1[0] * c->f[18].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)512); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)520); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x80191F48u; fn_800AA4A0(c);
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(1))) { goto L_80191FFC; }
{ uint32_t ea = (c->r[31] + (uint32_t)352); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_80191FFC; }
{ uint32_t ea = (c->r[31] + (uint32_t)432); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)440); double v = LDF32(ea); c->f[23].d = v; c->ps1[23] = v; }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddFastFma(c->f[23].d, c->f[23].d, c->f[3].d)), v1 = (double)(float)(ddFastFma(c->ps1[23], c->ps1[23], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80191FE0; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80191FA4; }
c->f[29].u = c->f[4].u;
goto L_80191FC8;
L_80191FA4:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddFastFma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_80191FC8:
{ uint32_t ea = (c->r[31] + (uint32_t)432); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)440); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)432); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)440); psq_store(c, ea, 0, 1, 0); } 
L_80191FE0:
{ uint32_t ea = (c->r[31] + (uint32_t)352); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)432); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)440); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)432); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)440); psq_store(c, ea, 0, 1, 0); } 
L_80191FFC:
{ uint32_t ea = (c->r[31] + (uint32_t)484); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)432); psq_load(c, ea, 0, 0, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)492); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)440); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)112); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)496); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)504); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[2].d), v1 = (double)(float)(c->ps1[1] - c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); double v = LDF32(ea); c->f[22].d = v; c->ps1[22] = v; }
{ double v0 = (double)(float)(ddFastFma(c->f[22].d, c->f[22].d, c->f[3].d)), v1 = (double)(float)(ddFastFma(c->ps1[22], c->ps1[22], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801920B4; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80192078; }
c->f[28].u = c->f[4].u;
goto L_8019209C;
L_80192078:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddFastFma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[28].u = c->f[0].u;
L_8019209C:
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_store(c, ea, 0, 1, 0); } 
L_801920B4:
c->r[3] = c->r[31] + (uint32_t)408;
c->r[4] = c->r[1] + (uint32_t)92;
c->r[5] = c->r[1] + (uint32_t)80;
c->lr = 0x801920C4u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[21].d = v; c->ps1[21] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddFastFma(c->f[21].d, c->f[21].d, c->f[2].d)), v1 = (double)(float)(ddFastFma(c->ps1[21], c->ps1[21], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80192148; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8019210C; }
c->f[27].u = c->f[4].u;
goto L_80192130;
L_8019210C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddFastFma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[27].u = c->f[0].u;
L_80192130:
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 0, 1, 0); } 
L_80192148:
{ uint32_t ea = (c->r[31] + (uint32_t)364); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)80;
{ uint32_t ea = (c->r[31] + (uint32_t)356); psq_load(c, ea, 1, 0, 0); }
c->r[4] = c->r[1] + (uint32_t)104;
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[0].d); } 
c->r[5] = c->r[1] + (uint32_t)56;
c->f[26].d=c->ps1[26]=-0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[26].d), v1 = (double)(float)(c->ps1[1] * c->f[26].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[0].d * c->f[26].d), v1 = (double)(float)(c->ps1[0] * c->f[26].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->lr = 0x80192184u; fn_80026A1C(c);
c->r[4] = c->r[1] + (uint32_t)56;
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[4];
c->r[3] = c->r[31] + (uint32_t)408;
c->lr = 0x80192198u; fn_80026A1C(c);
c->r[4] = c->r[1] + (uint32_t)56;
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[4];
c->r[3] = c->r[1] + (uint32_t)92;
c->lr = 0x801921ACu; fn_80026A1C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)368); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[1] + (uint32_t)80;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)44;
c->lr = 0x801921C0u; fn_80026A1C(c);
c->r[4] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[31] + (uint32_t)372); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[4];
c->r[3] = c->r[31] + (uint32_t)408;
c->lr = 0x801921D4u; fn_80026A1C(c);
c->r[4] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[31] + (uint32_t)376); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[4];
c->r[3] = c->r[1] + (uint32_t)92;
c->lr = 0x801921E8u; fn_80026A1C(c);
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)92;
c->r[5] = c->r[31] + (uint32_t)408;
c->r[6] = c->r[1] + (uint32_t)80;
c->r[7] = c->r[1] + (uint32_t)56;
c->lr = 0x80192200u; fn_801924F0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)356); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[1] + (uint32_t)80;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)104;
c->lr = 0x80192214u; fn_80026A1C(c);
c->r[4] = c->r[1] + (uint32_t)104;
{ uint32_t ea = (c->r[31] + (uint32_t)360); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[4];
c->r[3] = c->r[31] + (uint32_t)408;
c->lr = 0x80192228u; fn_80026A1C(c);
c->r[4] = c->r[1] + (uint32_t)104;
{ uint32_t ea = (c->r[31] + (uint32_t)364); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[4];
c->r[3] = c->r[1] + (uint32_t)92;
c->lr = 0x8019223Cu; fn_80026A1C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)368); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[1] + (uint32_t)80;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)44;
c->lr = 0x80192250u; fn_80026A1C(c);
c->r[4] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[31] + (uint32_t)372); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[4];
c->r[3] = c->r[31] + (uint32_t)408;
c->lr = 0x80192264u; fn_80026A1C(c);
c->r[4] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[31] + (uint32_t)376); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[4];
c->r[3] = c->r[1] + (uint32_t)92;
c->lr = 0x80192278u; fn_80026A1C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)380); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)384); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)388); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)484); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)492); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)496); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)500); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)504); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)420); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)424); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)428); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)92); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)396); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)400); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)404); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)376); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)368); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)360); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)352); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)344); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)336); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)328); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)320); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)304); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)296); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)288); c->f[26].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_load(c, ea, 25, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)272); c->f[25].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_load(c, ea, 24, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)256); c->f[24].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_load(c, ea, 23, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)240); c->f[23].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_load(c, ea, 22, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)224); c->f[22].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_load(c, ea, 21, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)208); c->f[21].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_load(c, ea, 20, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[20].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 19, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[19].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 18, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[18].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)148); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)388));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)384;
RET();
}
static void fn_80192374(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)44); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); } 
c->r[31] = c->r[3];
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32((c->r[3] + (uint32_t)232));
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->r[5] = LD16((c->r[31] + (uint32_t)560));
c->lr = 0x801923A4u; fn_8017E874(c);
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[4];
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x801923E8u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)472); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801924DC; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32((c->r[31] + (uint32_t)232));
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x80192410u; fn_8017E848(c);
c->r[4] = LD16((c->r[31] + (uint32_t)560));
c->r[30] = LD16(c->r[3]);
c->r[0] = c->r[4] + (uint32_t)1;
ST16((c->r[31] + (uint32_t)560), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)560));
c->cr[0] = CMPU(c->r[0], c->r[30]);
if ((CRB(0))) { goto L_801924DC; }
c->r[0] = 0x0u;
ST16((c->r[31] + (uint32_t)560), c->r[0]); 
c->r[0] = LD16((c->r[3] + (uint32_t)6));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_801924DC; }
c->r[4]=p32(RCMGetManager());
c->r[0] = c->r[30] + (uint32_t)-1;
c->r[3] = LD32((c->r[31] + (uint32_t)232));
c->r[5] = c->r[0] & 0xFFFFu;
c->r[6] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[3] = LD32((c->r[6] + (uint32_t)1244));
c->lr = 0x80192460u; fn_8017E874(c);
c->r[29] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)12));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_801924D0; }
c->r[3] = 0x10000u;
c->r[30] = c->r[30] & 0xFFFFu;
c->r[28] = c->r[3] + (uint32_t)-1;
c->r[27] = 0x0u;
goto L_801924BC;
L_80192484:
c->r[4]=p32(RCMGetManager());
c->r[5] = c->r[27];
c->r[3] = LD32((c->r[31] + (uint32_t)232));
c->r[6] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[3] = LD32((c->r[6] + (uint32_t)1244));
c->lr = 0x801924A0u; fn_8017E874(c);
c->r[3] = LD32((c->r[3] + (uint32_t)12));
c->r[0] = LD32((c->r[29] + (uint32_t)12));
c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[3]);
if ((!CRB(2))) { goto L_801924B8; }
c->r[28] = c->r[27];
goto L_801924C8;
L_801924B8:
c->r[27] = c->r[27] + (uint32_t)1;
L_801924BC:
c->r[0] = c->r[27] & 0xFFFFu;
c->cr[0] = CMPU(c->r[0], c->r[30]);
if ((CRB(0))) {  goto L_80192484; }
L_801924C8:
ST16((c->r[31] + (uint32_t)560), c->r[28]); 
goto L_801924DC;
L_801924D0:
c->r[4] = LD16((c->r[31] + (uint32_t)560));
c->r[3] = c->r[31];
c->lr = 0x801924DCu; fn_80190ECC(c);
L_801924DC:
{ uint32_t ea = (c->r[1] + (uint32_t)44); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_801924F0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-592); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)596), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)576); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)584); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)560); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)568); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)544); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)552); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)528); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)536); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)512); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)520); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)496); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)504); psq_store(c, ea, 26, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)480); ST64(ea, c->f[25].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)488); psq_store(c, ea, 25, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)464); ST64(ea, c->f[24].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)472); psq_store(c, ea, 24, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)448); ST64(ea, c->f[23].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)456); psq_store(c, ea, 23, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)408); ST32(ea + 0, c->r[22]); ST32(ea + 4, c->r[23]); ST32(ea + 8, c->r[24]); ST32(ea + 12, c->r[25]); ST32(ea + 16, c->r[26]); ST32(ea + 20, c->r[27]); ST32(ea + 24, c->r[28]); ST32(ea + 28, c->r[29]); ST32(ea + 32, c->r[30]); ST32(ea + 36, c->r[31]); } 
c->r[27] = c->r[3];
c->r[28] = c->r[4];
c->r[29] = c->r[5];
c->r[30] = c->r[6];
c->r[31] = c->r[7];
c->r[23] = 0x0u;
c->r[25] = 0x0u;
L_80192564:
{ uint32_t x = c->r[27], y = c->r[25], r = x + y; c->r[26] = r; }
c->f[23].d=c->ps1[23]=GeoCar::sAirResistance;
{ uint32_t ea = (c->r[26] + (uint32_t)524); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[27];
{ uint32_t ea = (c->r[26] + (uint32_t)532); psq_load(c, ea, 0, 1, 0); }
c->r[4] = c->r[23];
{ double v0 = (double)(float)(c->f[1].d * c->f[23].d), v1 = (double)(float)(c->ps1[1] * c->f[23].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[23].d), v1 = (double)(float)(c->ps1[0] * c->f[23].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[26] + (uint32_t)524); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[26] + (uint32_t)532); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[26] + (uint32_t)528); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=GeoCar::sGravity;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[26] + (uint32_t)528); STF32(ea, c->f[0].d); } 
;
;
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
c->r[24] = c->r[1] + (uint32_t)80;
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t x = c->r[24], y = c->r[25], r = x + y; c->r[24] = r; }
c->r[3] = c->r[30];
c->r[4] = c->r[31];
c->r[5] = c->r[24];
c->lr = 0x801925C8u; fn_80026A1C(c);
c->r[3] = c->r[27];
c->r[4] = c->r[23];
;
;
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[29];
c->r[4] = c->r[24];
c->r[5] = c->r[24];
c->lr = 0x801925F4u; fn_80026A1C(c);
c->r[3] = c->r[27];
c->r[4] = c->r[23];
;
;
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[28];
c->r[4] = c->r[24];
c->r[5] = c->r[24];
c->lr = 0x80192620u; fn_80026A1C(c);
{ uint32_t ea = c->r[24]; psq_load(c, ea, 1, 0, 0); }
c->r[23] = c->r[23] + (uint32_t)1;
{ uint32_t ea = (c->r[26] + (uint32_t)524); psq_load(c, ea, 0, 0, 0); }
c->cr[0] = CMPS((int32_t)c->r[23], 3);
c->r[25] = c->r[25] + (uint32_t)12;
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[24]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[24] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[26] + (uint32_t)532); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[24] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
if ((CRB(0))) {  goto L_80192564; }
c->r[3] = c->r[1] + (uint32_t)116;
c->r[4] = 0x0u;
c->lr = 0x8019265Cu; fn_8017EA48(c);
c->r[3] = c->r[1] + (uint32_t)212;
c->r[4] = 0x0u;
c->lr = 0x80192668u; fn_8017EA48(c);
c->r[3] = c->r[1] + (uint32_t)308;
c->r[4] = 0x0u;
c->lr = 0x80192674u; fn_8017EA48(c);
c->f[23].d=c->ps1[23]=0x0.0p+0;
c->r[22] = 0x0u;
c->r[26] = 0x0u;
c->r[25] = 0x0u;
L_80192684:
c->r[24] = c->r[1] + (uint32_t)80;
c->r[23] = c->r[1] + (uint32_t)116;
{ uint32_t x = c->r[24], y = c->r[25], r = x + y; c->r[24] = r; }
{ uint32_t x = c->r[23], y = c->r[26], r = x + y; c->r[23] = r; }
c->r[3] = c->r[23];
c->r[4] = c->r[24];
c->r[5] = c->r[24];
c->lr = 0x801926A4u; fn_8017EB5C(c);
c->r[3] = c->r[23];
c->lr = 0x801926ACu; fn_80180370(c);
{ uint32_t ea = (c->r[24] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(0))) { goto L_801926CC; }
c->r[3] = c->r[23];
c->lr = 0x801926C0u; fn_80180370(c);
{ uint32_t ea = (c->r[24] + (uint32_t)4); STF32(ea, c->f[1].d); } 
c->r[0] = c->r[25] + (uint32_t)528;
{ uint32_t ea = (c->r[27] + c->r[0]); STF32(ea, c->f[23].d); } 
L_801926CC:
c->r[22] = c->r[22] + (uint32_t)1;
c->r[25] = c->r[25] + (uint32_t)12;
c->cr[0] = CMPS((int32_t)c->r[22], 3);
c->r[26] = c->r[26] + (uint32_t)96;
if ((CRB(0))) {  goto L_80192684; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_load(c, ea, 0, 0, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[30]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[30]; psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(ddFastFma(c->f[26].d, c->f[26].d, c->f[2].d)), v1 = (double)(float)(ddFastFma(c->ps1[26], c->ps1[26], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80192784; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80192748; }
c->f[31].u = c->f[4].u;
goto L_8019276C;
L_80192748:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddFastFma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_8019276C:
{ uint32_t ea = c->r[30]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[30]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_80192784:
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 0, 0, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[28]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[28] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[28]; psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[28] + (uint32_t)8); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(ddFastFma(c->f[25].d, c->f[25].d, c->f[2].d)), v1 = (double)(float)(ddFastFma(c->ps1[25], c->ps1[25], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80192828; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801927EC; }
c->f[30].u = c->f[4].u;
goto L_80192810;
L_801927EC:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddFastFma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_80192810:
{ uint32_t ea = c->r[28]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[28] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[28]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[28] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_80192828:
c->r[3] = c->r[28];
c->r[4] = c->r[30];
c->r[5] = c->r[29];
c->lr = 0x80192838u; fn_800AA504(c);
{ uint32_t ea = c->r[29]; psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[29] + (uint32_t)8); double v = LDF32(ea); c->f[24].d = v; c->ps1[24] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddFastFma(c->f[24].d, c->f[24].d, c->f[2].d)), v1 = (double)(float)(ddFastFma(c->ps1[24], c->ps1[24], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801928BC; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80192880; }
c->f[29].u = c->f[4].u;
goto L_801928A4;
L_80192880:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddFastFma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_801928A4:
{ uint32_t ea = c->r[29]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[29]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_801928BC:
c->r[3] = c->r[27];
c->r[4] = 0x0u;
;
;
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[27];
;
c->r[4] = 0x0u;
{ uint32_t ea = c->r[30]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
{ double v = (double)(float)(-ddFastFma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[24].d = v; c->ps1[24] = v;  }
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[27];
;
c->r[4] = 0x0u;
{ uint32_t ea = c->r[29]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
{ double v = (double)(float)(-ddFastFma(c->f[0].d, c->f[1].d, -c->f[24].d)); c->f[24].d = v; c->ps1[24] = v;  }
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[27];
{ uint32_t ea = c->r[28]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = 0x0u;
{ double v = (double)(float)(-ddFastFma(c->f[0].d, c->f[1].d, -c->f[24].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); } 
;
;
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[27];
;
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[30] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
{ double v = (double)(float)(-ddFastFma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[24].d = v; c->ps1[24] = v;  }
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[27];
;
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[29] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
{ double v = (double)(float)(-ddFastFma(c->f[0].d, c->f[1].d, -c->f[24].d)); c->f[24].d = v; c->ps1[24] = v;  }
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[27];
{ uint32_t ea = (c->r[28] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = 0x0u;
{ double v = (double)(float)(-ddFastFma(c->f[0].d, c->f[1].d, -c->f[24].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); } 
;
;
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[27];
;
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
{ double v = (double)(float)(-ddFastFma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[24].d = v; c->ps1[24] = v;  }
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[27];
;
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[29] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
{ double v = (double)(float)(-ddFastFma(c->f[0].d, c->f[1].d, -c->f[24].d)); c->f[24].d = v; c->ps1[24] = v;  }
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[27];
{ uint32_t ea = (c->r[28] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = 0x1u;
{ double v = (double)(float)(-ddFastFma(c->f[0].d, c->f[1].d, -c->f[24].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); } 
;
;
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[27];
;
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
;
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = 0x3u;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 4, 0, 0); }
c->r[3] = c->r[27];
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d + c->f[2].d), v1 = (double)(float)(c->ps1[4] + c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[28].d=c->ps1[28]=0x1.0000000000000p-1;
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
;
{ double v0 = (double)(float)(c->f[2].d * c->f[28].d), v1 = (double)(float)(c->ps1[2] * c->f[28].d); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 2, 0, 0); } 
;
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 1, 1, 0); } 
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
c->r[4] = 0x2u;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[27];
;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
;
c->r[3]=p32(&p<GeoCar>(c->r[3])->getTirePosOffset(c->r[4]));
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d + c->f[2].d), v1 = (double)(float)(c->ps1[3] + c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[27].d=c->ps1[27]=0x1.0000000000000p-1;
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d * c->f[27].d), v1 = (double)(float)(c->ps1[2] * c->f[27].d); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)584); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)576); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)568); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)560); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)552); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)544); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)536); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)528); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)520); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)512); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)504); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)496); c->f[26].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)488); psq_load(c, ea, 25, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)480); c->f[25].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)472); psq_load(c, ea, 24, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)464); c->f[24].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)456); psq_load(c, ea, 23, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)448); c->f[23].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)408); c->r[22] = LD32(ea + 0); c->r[23] = LD32(ea + 4); c->r[24] = LD32(ea + 8); c->r[25] = LD32(ea + 12); c->r[26] = LD32(ea + 16); c->r[27] = LD32(ea + 20); c->r[28] = LD32(ea + 24); c->r[29] = LD32(ea + 28); c->r[30] = LD32(ea + 32); c->r[31] = LD32(ea + 36); }
c->r[0] = LD32((c->r[1] + (uint32_t)596));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)592;
RET();
}
static bool active(GeoCar* car){
    switch(car->getKind()){case 0xfa1:case 0xfa2:case 0xfa3:case 0xfa5:case 0xfa6:case 0xfa8:case 0xfa9:break;default:return false;}
    auto r=RCMGetManager();return r&&r->mRaceInfo&&r->getConsoleNumber()==1&&(r->isRaceModeGp()||r->isRaceModeTA());}
template<void(*fn)(CPU*)> static __attribute__((noinline)) void run(GeoCar*obj,unsigned target){alignas(16) u8 stack[1136];CPU x={};x.r[3]=p32(obj);x.r[4]=target;x.r[1]=p32(stack+sizeof(stack)-32);fn(&x);}
}
#undef GCN_CLZ32
#undef CRB
#undef SET_CRB
#undef SET_CR0
#undef ROTL
#undef RET

#include "Kaneshige/Objects/GeoCar.h"
#include "JSystem/JGeometry/Matrix.h"
#include "JSystem/JGeometry/Vec.h"
#include "JSystem/JMath/JMath.h"
#include "JSystem/JSupport/JSUList.h"
#include "JSystem/JUtility/JUTAssert.h"
#include "Kaneshige/Course/CrsArea.h"
#include "Kaneshige/Course/CrsData.h"
#include "Kaneshige/Course/CrsGround.h"
#include "Kaneshige/DarkAnmMgr.h"
#include "Kaneshige/Objects/GeoSignal.h"
#include "Kaneshige/RaceMgr.h"
#include "Sato/GeographyObj.h"
#include "Sato/ObjUtility.h"
#include "Sato/StateObserver.h"
#include "Yamamoto/kartCtrl.h"
#include "math.h"
#include "types.h"

u16 GeoCar::sSupervisorCreateNum;
GeoCarSupervisor *GeoCar::sSupervisor;

f32 GeoCar::sHornDistance = 1200.0f;
f32 GeoCar::sHornDot = 0.5f;
f32 GeoCar::sAccValue = 3.0f;
f32 GeoCar::sGravity = 10.0f;
f32 GeoCar::sDamageGravity = 2.0f;
f32 GeoCar::sAirResistance = 0.95f; // 95% rule!!
f32 GeoCar::sHandlePower = 3.0f;
f32 GeoCar::sTargetRadius = 1000.0f;
f32 GeoCar::sTargetAmp = 1000.0f;
f32 GeoCar::sSafeDistance = 2000.0f;
f32 GeoCar::sDamageVel0 = 60.0f;
f32 GeoCar::sDamageShakeAmp = 0.07f;
s16 GeoCar::sDamageShakeVel = 3400;

StateObserver::StateFuncSet<GeoCar> GeoCar::sTable[6] = {
    {0, &GeoCar::initFuncParking, &GeoCar::doFuncParking},
    {1, &GeoCar::initFuncMove, &GeoCar::doFuncMove},
    {2, &GeoCar::initFuncDamage, &GeoCar::doFuncDamage},
    {3, &GeoCar::initFuncRecover, &GeoCar::doFuncRecover},
    {4, &GeoCar::initFuncDeath, &GeoCar::doFuncDeath},
    {5, &GeoCar::initFuncWait, &GeoCar::doFuncWait},
};

GeoCarSupervisor::GeoCarSupervisor() {
    mEntryId = 0;
    mList.initiate();
}

GeoCarSupervisor::~GeoCarSupervisor() {
    ddRoadFleetFinish157();
    GeoCar::sSupervisor = nullptr;
}

void GeoCarSupervisor::reset() {}


extern const unsigned char ddExactTrafficCylinderVtable[] asm("_ZTV14ObjColCylinder");
static inline bool ddTrafficPairContact(GeoCar *outer,GeoCar *inner){
    ObjColBase *send=outer->getBounds(0);
    ObjColBase *recv=inner->getBounds(0);const void *vt=0;
    __builtin_memcpy(&vt,recv,sizeof(vt));
    // Match the actual exact concrete receiver, never assume all derived/varying traffic
    // shapes have identical miss semantics. A sphere miss may itself write a delta.
    if(__builtin_expect(vt==ddExactTrafficCylinderVtable+2*sizeof(void*) && send->getKind()==ObjColBase::CYLINDER,1)){
        const auto*a=static_cast<const ObjColCylinder*>(recv);
        const auto*b=static_cast<const ObjColCylinder*>(send);
        float r2,d2,dx,dz;
        if(!a->checkRadialCollisionXZ(b->getCylinderRadius()*b->getScale(),
                      inner->mPos,outer->mPos,r2,d2,dx,dz))return false;
    }
    return inner->IsHitObject(outer->mPos,send);
}
#include "Sato/stMath.h"
#include "Sato/GeographyObjMgr.h"
#include <stdint.h>
namespace roadfleet { static void prepare(JSUList<GeoCar>&);static bool take(GeoCar*); }
extern "C" void ddRoadFleetFinish157();
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
// Source-only until the complete original per-step actor/FP, callback and timing gates pass.
// Every admitted shape here is the concrete retail sphere/cylinder. Unknown owners use
// the entire untouched original supervisor. Never mutate an NPC transform or sound state.
extern const unsigned char ds159sphere[] asm("_ZTV12ObjColSphere");
extern const unsigned char ds159cyl[] asm("_ZTV14ObjColCylinder");
extern const unsigned char ds159path[] asm("_ZN6GeoCar9getPathIDEv");
extern const unsigned char ds159hana[] asm("_ZN11GeoHanaBody9getPathIDEv");
extern const unsigned char ds159blast[] asm("_ZN10GeoBombCar7isBlastEv");
extern const unsigned char ds159empty[] asm("_ZN6GeoCar7isBlastEv");
namespace ds159 {
using U=uint32_t;
struct Meta { GeoCar *o;ObjColBase *bound;uint16_t cells,path;U type; };
static inline U bits(const void*p){U v;__builtin_memcpy(&v,p,4);return v;}
static inline bool axis(U val,U&code){
 U x=val&0x7fffffffu; if(x&&(x<0x35800000u||x>0x48700000u))return false;
 int exp=int(x>>23)-127;U mag=exp<11?0u:((x&0x7fffffu)|0x800000u)>>(34-exp);
 code=val>>31?128u-mag:128u+mag;return true;
}
static inline U fp(){U x;asm volatile("vmrs %0,fpscr":"=r"(x)::"memory");return x;}
static inline bool mode(U x){return(x&0x07f79f10u)==0x10;}
static inline U distance(U a,U b){ U ds;asm("usad8 %0,%1,%2":"=r"(ds):"r"(a),"r"(b));return ds;}
static inline const void*method(const void*o,U off){const void**vt;__builtin_memcpy(&vt,o,4);return vt[off/4];}
static inline bool meta(GeoCar*o,Meta& m){
 if(!o||!o->mBoundsNum||!o->mBounds||!o->mBounds[0])return false;
 auto b=o->mBounds[0];const void*vt=*(const void*const*)b;bool cyl=vt==ds159cyl+8;
 if(!cyl&&vt!=ds159sphere+8)return false;
 if(U(b->getKind())!=U(cyl)||bits((char*)b+12)!=0x3f800000u)return false;
 U rad=bits((char*)b+(cyl?36:4));if(rad<0x35800000u||rad>0x447a0000u)return false;
 auto p=method(o,140);if(p!=ds159path){
  if(p!=ds159hana)return false;
  GeoCar*parent;__builtin_memcpy(&parent,(char*)o+0x264,4);if(!parent||method(parent,140)!=ds159path)return false;
 }
 auto blast=method(o,136);if(blast!=ds159empty&&blast!=ds159blast)return false;
 U x,y,z;if(!axis(bits(&o->mPos.x),x)||!axis(bits(&o->mPos.y),y)||!axis(bits(&o->mPos.z),z))return false;
 m={o,b,uint16_t(x|(z<<8)),0,U(cyl)|(U(uint16_t(o->getCarID()))<<1)};return true;
}
static inline void publish176(U f,U pending){
 if(pending){
  const U value=(f&0x0fffffffu)|pending;
  asm volatile("vmsr fpscr,%0"::"r"(value):"memory","cc");
 }
}
}
extern "C" __attribute__((noinline)) bool ddTrafficSupervisor159(JSUList<GeoCar>&list){
 using namespace ds159;unsigned count=list.getNumLinks();if(count<6||count>40||!mode(fp()))return false;
 auto race=RaceMgr::getManager();if(!race||!race->mRaceInfo||race->getConsoleNumber()!=1||!race->isRaceModeGp()||race->getKartNumber()<6)return false;
 auto*c=race->getCourse();if(!c||(c->getCourseID()!=MUSHROOM_CITY&&c->getCourseID()!=MUSHROOM_BRIDGE))return false;
 const U safe=bits(&GeoCar::sSafeDistance);if(safe<0x35800000u||safe>0x44fa0000u)return false;
 Meta a[40];unsigned n=0,links=0;bool anyPair=false;int first=0;
 // Inactive owners and a group with only one ID never have their geometry or
 // polymorphic parent looked up by the original. Do not speculate reads there.
 for(JSUListIterator<GeoCar>it(list.getFirst());it!=list.getEnd();it++){
  auto*o=it.getObject();if(++links>count||!o||o->getCarID()==-1)return false;
  if(!o->tstCarCollision())continue;int id=o->getCarID();
  if(!n)first=id;else anyPair|=(first!=id);a[n++].o=o;
 }
 if(links!=count)return false;if(!anyPair)return true;
 for(unsigned i=0;i<n;i++){auto*o=a[i].o;if(!meta(o,a[i]))return false;}
 // For these concrete callees the only owner write is mStateReq. The
 // active-ID/filter ordering therefore stays exactly the original ordering.
 // B176 far pairs. The admitted path getters are either GeoCar's
 // integer load or GeoHanaBody forwarding to that exact leaf, verified
 // by meta(). No other getter is elided. IDs and shape kinds are stable.
 // Between full tests the only data writes are sphere miss vectors.
 // Keep each of them in order. Their VFP subtracts cannot observe NZCV.
 // IXC already set, finite normal/zero positions in axis() keep the FP
 // mode valid. Commit the last flags before any call and on row exit.
 // All owners and any forwarding parents have now been verified.
 // Path data belongs to the course and cannot change inside this pass.
 // B182. Each hashed bucket accumulates a superset of targets.
 // Aliased buckets and bit indices only add work. Never reorder contacts.
 unsigned prior=0,sorted=1,cyl=0;
 for(unsigned i=0;i<n;++i){
  a[i].path=a[i].o->getPathID();
  cyl+=a[i].type&1;
  unsigned id=a[i].type>>1;sorted&=prior<=id;prior=id;
 }
 if(sorted && n>=23 && cyl*2>=n){
  U buckets[32]={},spheres=0;
  U occupied=0;
  for(unsigned i=0;i<n;++i){
   U x=a[i].cells&255u,z=a[i].cells>>8;
   U key=((x+z)>>1)&31u;
   U which=1u<<(i&31u);
   buckets[key]|=which;occupied|=1u<<key;
   if(!(a[i].type&1u))spheres|=which;
  }
 for(int j=0;j<4;j++){occupied&=occupied-1u;if(!occupied)goto dense182;}
 for(unsigned i=0;i+1<n;++i){
  const auto&out=a[i];auto*outer=out.o;
  U f=fp(),pending=0;bool ok=mode(f);
  const U id=out.type>>1,cell=out.cells;
  U x=cell&255u,z=cell>>8;
  // Manhattan distance <=2 implies abs(delta(x+z)) <=2. The three
  // adjacent two-cell buckets cover that interval including wraparound.
  U k=(x+z-2u)>>1;
  U mask=buckets[k&31u]|buckets[(k+1)&31u]|buckets[(k+2)&31u];
  // Sphere receivers may observe even a sphere miss. Always visit them.
  if(!(out.type&1u))mask|=spheres;
  unsigned j=i+1;
  while(j<n&&id==(a[j].type>>1))++j;
  for(;j<n;j++){
   if(ok){
    unsigned shift=j&31;
    U word=(mask>>shift)|(mask<<((-shift)&31));
    if(!(word&1u)){
     // At least one distinct-ID miss. Every skipped pair has the same
     // final FP flags and no contact/vector writes, so publish only once.
     pending=(out.type&1u)?0x80000000u:0x20000000u;
     if(!word)break;
     j+=__builtin_ctz(word);
     if(j>=n)break;
    }
   }
   const auto&in=a[j];
   if(ok && distance(in.cells,cell)>=3){
    if(!((in.type|out.type)&1u)){
  asm volatile("vldmia %0,{s0-s2}\n vldmia %1,{s3-s5}\n vsub.f32 s0,s3,s0\n vsub.f32 s1,s4,s1\n vsub.f32 s2,s5,s2\n vstmia %2,{s0-s2}"::"r"(&in.o->mPos),"r"(&out.o->mPos),"r"((char*)in.bound+20):"s0","s1","s2","s3","s4","s5","memory");
    }
    pending=(in.type&1u)&&!(out.type&1u)?0x20000000u:0x80000000u;
    continue;
   }
   publish176(f,pending);
   auto*inner=in.o;
   if(out.path==in.path){
    JGeometry::TVec3f dist;dist.sub(inner->mPos,outer->mPos);
    if(dist.squared() < GeoCar::sSafeDistance*GeoCar::sSafeDistance){
     dist.normalize();JGeometry::TVec3f forward;outer->getFrontDirection(&forward);if(forward.dot(dist)>=0.0f)outer->sendStateReqSlowdown();else inner->sendStateReqSlowdown();
    }
   }
   if(ddTrafficPairContact(outer,inner)){
    if(outer->isBlast())inner->sendStateReqExplosion();
    if(inner->isBlast())outer->sendStateReqExplosion();
   }
   pending=0;f=fp();ok=mode(f);
  }
  publish176(f,pending);
 }
 return true;
 }
 dense182:;
 for(unsigned i=0;i+1<n;++i){
  const auto&out=a[i];auto*outer=out.o;
  U f=fp(),pending=0;bool ok=mode(f);
  for(unsigned j=i+1;j<n;j++){
   const auto&in=a[j];
   if((in.type>>1)==(out.type>>1))continue;
   if(ok && distance(in.cells,out.cells)>=3){
    if(!((in.type|out.type)&1u)){
  asm volatile("vldmia %0,{s0-s2}\n vldmia %1,{s3-s5}\n vsub.f32 s0,s3,s0\n vsub.f32 s1,s4,s1\n vsub.f32 s2,s5,s2\n vstmia %2,{s0-s2}"::"r"(&in.o->mPos),"r"(&out.o->mPos),"r"((char*)in.bound+20):"s0","s1","s2","s3","s4","s5","memory");
    }
    pending=(in.type&1u)&&!(out.type&1u)?0x20000000u:0x80000000u;
    continue;
   }
   publish176(f,pending);
   auto*inner=in.o;
   if(out.path==in.path){
    JGeometry::TVec3f dist;dist.sub(inner->mPos,outer->mPos);
    if(dist.squared() < GeoCar::sSafeDistance*GeoCar::sSafeDistance){
     dist.normalize();JGeometry::TVec3f forward;outer->getFrontDirection(&forward);if(forward.dot(dist)>=0.0f)outer->sendStateReqSlowdown();else inner->sendStateReqSlowdown();
    }
   }
   if(ddTrafficPairContact(outer,inner)){
    if(outer->isBlast())inner->sendStateReqExplosion();
    if(inner->isBlast())outer->sendStateReqExplosion();
   }
   pending=0;f=fp();ok=mode(f);
  }
  publish176(f,pending);
 }
 return true;
}

#else
static inline bool ddTrafficSupervisor159(JSUList<GeoCar>&){return false;}
#endif

void GeoCarSupervisor::calc() {
    for (JSUListIterator<GeoCar> it(mList.getFirst()); it != mList.getEnd(); it++) {
        it->mStateReq = 0;
    }

    if(!ddTrafficSupervisor159(mList))
    for (JSUListIterator<GeoCar> it(mList.getFirst()); it != mList.getEnd(); it++) {
#line 454
        JUT_ASSERT_MSG(it->mCarID != -1, "NONSET CARID");
        if (it->tstCarCollision()) {
            JSUListIterator<GeoCar> it2(it);
            it2.goNext();
            for (; it2 != mList.getEnd(); it2++) {
                if (it->mCarID != it2->mCarID) {
                    if (it2->tstCarCollision()) {
                        if (it->getPathID() == it2->getPathID()) {
                            JGeometry::TVec3f dist;
                            dist.x = it2->mPos.x - it->mPos.x;
                            dist.y = it2->mPos.y - it->mPos.y;
                            dist.z = it2->mPos.z - it->mPos.z;
                            if (dist.squared() < (GeoCar::sSafeDistance * GeoCar::sSafeDistance)) {
                                dist.normalize();
                                if (it->mFrDir.dot(dist) >= 0.0f) {
                                    it->sendStateReqSlowdown();
                                }
                                else {
                                    it2->sendStateReqSlowdown();
                                }
                            }
                        }
                        if (ddTrafficPairContact(it.getObject(),it2.getObject())) {
                            if (it->isBlast()) {
                                it2->sendStateReqExplosion();
                            }
                            if (it2->isBlast()) {
                                it->sendStateReqExplosion();
                            }
                        }
                    }
                }
            }
        }
    }
    roadfleet::prepare(mList);
}

void GeoCarSupervisor::entryCar(GeoCar *car, bool p2) {
    mList.append(&car->mLink);
    if (p2) {
        car->mCarID = mEntryId;
        mEntryId++; 
    }
}

int GeoCarSupervisor::getCarNumber() {
    int num = 0;
    for (JSUListIterator<GeoCar> it(mList.getFirst()); it != mList.getEnd(); it++) {
        num++;
    }
    return num;
}

void GeoCarSupervisor::hideAllCar() {
    for (JSUListIterator<GeoCar> it(mList.getFirst()); it != mList.getEnd(); it++) {
        it->setObjFlagHidding();
    }
}

GeoCar::GeoCar(u32 objID, bool p2) : GeographyObj(objID), mLink(this) {
    init(p2);
}

GeoCar::GeoCar(const CrsData::SObject &obj) : GeographyObj(obj), mLink(this) {
    init(true);
}

void GeoCar::init(bool p1) {
    if (sSupervisorCreateNum == 0) {
        sSupervisor = new GeoCarSupervisor();
        sSupervisorCreateNum++;
    }

    switch (GeographyObj::getKind()) {
    case 0xfa1:
    case 0xfa5:
    case 0xfa6: {
        mNpcSoundMgr = new GameAudio::NpcCarSoundMgr(&mPos, 0, nullptr);
        break;
    }
    case 0xfa3: {
        mNpcSoundMgr = new GameAudio::NpcCarSoundMgr(&mPos, 1, nullptr);
        break;
    }
    case 0xfa2: {
        mNpcSoundMgr = new GameAudio::NpcCarSoundMgr(&mPos, 2, nullptr);
        break;
    }
    case 0xfa9: {
        mNpcSoundMgr = new GameAudio::NpcCarSoundMgr(&mPos, 3, nullptr);
        break;
    }
    default: {
        mNpcSoundMgr = nullptr;
        break;
    }
    }

    switch (GeographyObj::getKind()) {
    case 0xfa9:
    case 0xfaa: {
        GeographyObj::setItemColReaction(7, 2);
        break;
    }
    default: {
        GeographyObj::setItemColReaction(7, 0);
        break;
    }
    }
    GeographyObj::setItemColReaction(5, 0);

    _158 = 0.0f;
    mZigZagRate = 0.0f;
    if (mObjData) {
#line 641
        JUT_ASSERT_F(mObjData->mParam2 >= 0 && mObjData->mParam2 <= 100, "ZIGZAG RATE OVER(%d)", mObjData->mParam2)
        mZigZagRate = mObjData->mParam2 / 100.0f;
    }
    _160 = 0.0f;
    mFrScale.zero();
    mBcScale.zero();
    mCarID = -1;
    mAccValue = 0.0f;
    _1e0 = 0;
    mStateReq = 0;
    switch (GeographyObj::getKind()) {
    case 0xfaa:
        mShadowArea = nullptr;
        break;
    default: {
        mShadowArea = new CrsArea();
    }
    }
    mDarkAnm = new ObjDarkAnmPlayer(GeographyObj::getKind());


    sSupervisor->entryCar(this, p1);
}

static void calcOffsetPosition(JGeometry::TVec3f *out, JGeometry::TVec3f &basePos, JGeometry::TVec3f &scale, JGeometry::TVec3f &dirX, JGeometry::TVec3f &dirY, JGeometry::TVec3f &dirZ) {
    out->scaleAdd(scale.x, dirX, basePos);
    out->scaleAdd(scale.y, dirY, *out);
    out->scaleAdd(scale.z, dirZ, *out);
}

void GeoCar::calcFrPos() {
    calcOffsetPosition(&mFrPos, mBasePos, mFrScale, mLfDir, mUpDir, mFrDir);
}

void GeoCar::calcBcPos() {
    calcOffsetPosition(&mBcPos, mBasePos, mBcScale, mLfDir, mUpDir, mFrDir);
}

void GeoCar::reset() {
    ddRoadFleetFinish157();
    GeographyObj::resetObject();
    StateObserver::ResetState();
    _58 = 1;
    _1e0 |= 1;
    if (mObjData) {
        mFrDir.set(mObjData->zNorm);
        mFrDir.scale(0.0001f);
        mUpDir.set(mObjData->yNorm);
        mUpDir.scale(0.0001f);
    }
    else {
        mFrDir.set(0.0f, 0.0f, 1.0f);
        mUpDir.set(0.0f, 1.0f, 0.0f);
    }
    mLfDir.cross(mUpDir, mFrDir);
    _1b0.zero();
    mAccValue = sAccValue;

    if (mObjData && mObjData->mParam5 != 0) {
        mTargetRadius = mObjData->mParam5;
    }
    else {
        mTargetRadius = sTargetRadius;
    }

    if (mObjData && mObjData->mParam6 != 0) {
        mHandlePower = mObjData->mParam6;
        
    }
    else {
        mHandlePower = sHandlePower;
    }

    _1e0 = 0;
    mStateReq = 0;
    mBasePos.set(mPos);
    calcFrPos();
    calcBcPos();
    _188 = 0.0f;
    mMoveAccValue = 0.0f;
    _200.zero();
    for (int i = 0; i < 4; i++) {
        _20c[i].zero();
    }

    mPointIdx = 0;
    _232 = 0;
    mDamageShakeVel = 0;
    mDamageShakeAmp = 0.0f;
    _23c.set(mFrDir);
    mDamagePos.zero();
    _254 = 0;
    setAllObjectCollision(true);
    setCarCollision();
    if (mObjData && GeographyObj::IsPathMove()) {
#line 789
        StateObserver::setState(1);
        JUT_ASSERT_MSG(mObjData->pointIdx != 0xffff, "CAR UNLINK POINT");
        setTargetPoint(mObjData->pointIdx);
    }
    else {
        StateObserver::setState(0);
    }

    if (mShadowArea) {
        mShadowArea->reset();
    }
    mDarkAnm->reset();
}

// Typed hot-path translations of PAL paired-single reductions: 800AA4A0,
// 800AA504, 80026A1C and the normalization sequences in the GeoCar move state.
namespace ddroadmath {
using V=JGeometry::TVec3f;
static inline float ff(float a,float b,float c){return float(double(a)*double(b)+double(c));}
static inline void madd(V& o,float k,const V&a,const V&b){o.x=ff(a.x,k,b.x);o.y=ff(a.y,k,b.y);o.z=ff(a.z,k,b.z);}
static inline void offset(V&out,const V&base,const V&s,const V&l,const V&u,const V&f){madd(out,s.x,l,base);madd(out,s.y,u,out);madd(out,s.z,f,out);}
static inline float sq(const V&v){return ff(v.z,v.z,v.x*v.x)+v.y*v.y;}
static inline float dot(const V&a,const V&b){return ff(a.x,b.x,a.y*b.y)+a.z*b.z;}
static inline void norm(V&v){
    float n=sq(v);if(n<=32.f*1.1920928955078125e-7f)return;
    float n0=(float)(1./sqrt((double)n));float half=.5f*n0;float nr=half*(-ff(n,n0*n0,-3.f));
    v.x*=nr;v.y*=nr;v.z*=nr;
}
static inline float mag(const V&v){
    float n=sq(v);if(n==0.f)return 0.f;
    double r=1./sqrt((double)n);float half=float(r*.5);float mid=float(r*r);
    return n*(half*(-ff(mid,n,-3.f)));
}
static inline void cross(V&out,const V&a,const V&b){
    const float x=ff(a.y,b.z,-(b.y*a.z));const float y=-ff(a.x,b.z,-(b.x*a.z));const float z=-ff(a.y,b.x,-(b.y*a.x));out.set(x,y,z);
}
static inline float rawroot(float x){return x>0.f?float((1./sqrt((double)x))*double(x)):x;}
}

void GeoCar::setTargetPoint(u16 targetId) {
    if(ddtraffic::active(this)){ddtraffic::run<ddtraffic::fn_80190ECC>(this,targetId);return;}
    CrsData *crsData = RaceMgr::getManager()->getCourse()->getCrsData();
    u16 pointId = targetId; // probably fake
    CrsData::PathData *pathData = crsData->getPathData(mObjData->pathID);
   
    if (pointId == 0xffff) {
        pointId = 0; 
    }
    else if (pointId == pathData->getPointNumber() - 1) {
        pointId--;
    }

    u16 nextPointId = pointId + 1;
    mPointIdx = nextPointId;

    mBasePos = crsData->getPointData(mObjData->pathID, pointId)->pos;
    
    JGeometry::TVec3f v;
    v = crsData->getPointData(mObjData->pathID, nextPointId)->pos;

    CrsGround ground(nullptr);
    ground.search(mBasePos);
    mBasePos.y = ground.getHeight();
    f32 tirePosY = -getTirePosOffset(0).y;
    mBasePos.y += tirePosY;

    mFrDir.sub(v, mBasePos);
    mFrDir.normalize();
    ground.getNormal(&mUpDir);

    mLfDir.cross(mUpDir, mFrDir);
    mLfDir.normalize();
    resetDrivePower();
    calcFrontAndBackPosition();
    _1b0.set(mFrDir);
    _1b0.scale(_160);
}

void GeoCar::resetDrivePower() {
    mMoveAccValue = 0.0f;
    _200.set(mFrDir);
    _200.zero(); // code so big brain only Kaneshige understands
}

void GeoCar::calcFrontAndBackPosition() {
    calcFrPos();
    calcBcPos();
}

void GeoCar::createModel(JKRSolidHeap *slid, u32 p2) {
    mModel.createModel(slid, p2, 0);
}

bool GeoCar::isHorn() {
    bool honk = false;
    for (int i = 0; i < RaceMgr::getManager()->getKartNumber(); i++) {
        if (RaceMgr::getManager()->getKartInfo(i)->isRealPlayerKart()) {
            JGeometry::TVec3f kartPos;
            ObjUtility::getKartPos(i, &kartPos);
            JGeometry::TVec3f dist;
            dist.sub(kartPos, mPos);
            f32 sq = dist .squared();
            if (sq > 0.0f && sq < (sHornDistance * sHornDistance)) {
                dist.normalize();
                if (dist.dot(mFrDir) >= sHornDot) {
                    honk = true;
                    break;
                }
            }
        }
    }
    return honk;
}

void GeoCar::calc() {
    if (!isDeath()) {
        recvStateRequest();
        checkKartCollision();
        checkItemCollision();
    }

    StateObserver::ExecuteState();
    if (GeographyObj::IsPathMove()) {
        checkTargetPoint();
    }
    mPos.set(mBasePos);
    mPos.scaleAdd(_188, mUpDir, mPos);
    if (mShadowArea) {
        mShadowArea->searchShadow(mPos);
        mDarkAnm->calc(*mShadowArea);
    }

    setRMtx();
    if (mNpcSoundMgr) {
        f32 l = _1b0.length();
        bool honk = isHorn();
        mNpcSoundMgr->frameWork(l, honk);
        if (_254 > 0) {
            _254--;
        }
    }
}

void GeoCar::setRMtx() {
    mRotMtx.setXYZDir(mLfDir, mUpDir, mFrDir);
}

void GeoCar::setTevColor() {
    mDarkAnm->setTevColor(&mModel);
}

void GeoCar::recvStateRequest() {
    if (recvStateReqExplosion()) {
        hitItemBomb();
    }
}

void GeoCar::checkKartCollision() {
    for (int i = 0; i < RaceMgr::getManager()->getKartNumber(); i++) {
        if (GeographyObj::tstIsHitKartFlg(i)) {
            hitKart(i);
            if (isHitVibrationOn()) {
                getVibrationLimitSpeed();
                GetKartCtrl()->GetCarSpeed(i);
            } 
        }
    }
}

void GeoCar::hitKart(int kartId) {
    if (KartCtrl::getKartCtrl()->GetKartStatus(kartId) & 0x40000) {
        StateObserver::setState(2);
    }
    RaceMgr::getManager()->getKartInfo(kartId)->isPlayerKart();
}

u32 GeoCar::getSoundID() const { return 0x10017; }

void GeoCar::setCrushSE(u32 soundId) {
    if (mNpcSoundMgr && _254 <= 0) {
        mNpcSoundMgr->setSe(soundId);
        _254 = 10;
    }
}

void GeoCar::checkItemCollision() {
    if (GeographyObj::tstItemHitting()) {
        switch (GeographyObj::getColItemObj()->getKind()) {
        case 8: {
            if (GeographyObj::getColItemObj()->getKartReaction() == 8) {
                hitItemBomb();
            }
            break;
        }
        case 7: {
            hitItemWanWan();
            break;
        }
        case 1: {
            hitItemGTurtleBig();
            break;
        }
        case 0: {
            hitItemGTurtle();
            break;
        }
        case 2: {
            hitItemRTurtle();
            break;
        }
        case 9: {
            hitItemFireBall();
            break;
        }
        case 11: {
            hitItemYoshiEgg();
            break;
        }
        }
    }
}


void GeoCar::hitItemBomb() {
    StateObserver::setState(2);
}

void GeoCar::hitItemFireBall() {}

void GeoCar::hitItemWanWan() {
    StateObserver::setState(2);
}

void GeoCar::hitItemGTurtleBig() {
    StateObserver::setState(2);
}

void GeoCar::InitExec() { Observer_FindAndInit(GeoCar, 6); }

void GeoCar::MoveExec() { Observer_FindAndExec(GeoCar, 6); }

void GeoCar::getTargetPosition(JGeometry::TVec3f *out) {
    if(ddtraffic::active(this)){
    CrsData *crsData = RaceMgr::getManager()->getCourse()->getCrsData();
    CrsData::PointData *point = crsData->getPointData(mObjData->pathID, mPointIdx);
    out->set(point->pos);
    if (mPointIdx != 0) {
        CrsData::PointData *prevPoint = crsData->getPointData(mObjData->pathID, mPointIdx - 1);
        JGeometry::TVec3f up(0.0f, 1.0f, 0.0f);
        JGeometry::TVec3f dist;
        dist.sub(point->pos, prevPoint->pos);
        ddroadmath::norm(dist);

        JGeometry::TVec3f lateralDir;
        ddroadmath::cross(lateralDir,up,dist);
        ddroadmath::norm(lateralDir);
        ddroadmath::madd(*out,sTargetAmp * mZigZagRate * JMASSin(_232), lateralDir, *out);
    }
        return;
    }
    CrsData *crsData = RaceMgr::getManager()->getCourse()->getCrsData();
    CrsData::PointData *point = crsData->getPointData(mObjData->pathID, mPointIdx);
    out->set(point->pos);
    if (mPointIdx != 0) {
        CrsData::PointData *prevPoint = crsData->getPointData(mObjData->pathID, mPointIdx - 1);
        JGeometry::TVec3f up(0.0f, 1.0f, 0.0f);
        JGeometry::TVec3f dist;
        dist.sub(point->pos, prevPoint->pos);
        dist.normalize();

        JGeometry::TVec3f lateralDir;
        lateralDir.cross(up, dist);
        lateralDir.normalize();
        out->scaleAdd(sTargetAmp * mZigZagRate * JMASSin(_232), lateralDir, *out);
    }
}

void GeoCar::getPointLinkSignal() {
    GeoSignal::getStaticSupervisor();
}

void GeoCar::setAllObjectCollision(bool doSet) {
    if (doSet) {
        GeographyObj::setObjFlagCheckItemHitting();
        GeographyObj::setAllCheckKartHitFlag();
    }
    else {
        GeographyObj::clrObjFlagCheckItemHitting();
        GeographyObj::clrAllCheckKartHitFlag();
    }
}

u16 GeoCar::getPathID() {
    u16 ret = 0xffff;
    if (mObjData)
        ret = mObjData->pathID;
    return ret;
}

f32 GeoCar::getTireAnmRate() {
    return getTireAnmRate(_1b0.length());
}

f32 GeoCar::getTireAnmRate(f32 length) {
    return (length / 60.0f) * 2.0f;
}

void GeoCar::initFuncParking() {}

void GeoCar::doFuncParking() {}

void GeoCar::initFuncMove() {
    resetDrivePower();
    calcFrontAndBackPosition();
}

void GeoCar::doFuncMove() {
    if(ddtraffic::active(this)){
    if(roadfleet::take(this))return;

    _232 += 0x200;
    JGeometry::TVec3f targetPos;
    getTargetPosition(&targetPos);

    JGeometry::TVec3f targetDiff;
    targetDiff.sub(targetPos, mFrPos);

    f32 zLen = ddroadmath::dot(mLfDir,targetDiff);
    f32 xLen = ddroadmath::dot(mFrDir,targetDiff);
    f32 xzVel = ddroadmath::rawroot(ddroadmath::ff(zLen,zLen,xLen*xLen));

    if (xzVel != 0.0f) {
        zLen *= (1.0f/xzVel);
    }
    f32 absZLen = JMAAbs(zLen);
    _200.zero();
    ddroadmath::madd(_200,zLen * mHandlePower,mLfDir,_200);

    f32 len = ddroadmath::mag(_1b0);
    f32 someScale = 1.0f;

    if (absZLen < 0.4f) {
        if (len > _160) {
            mMoveAccValue = 0.0f;
        }
        else if (!recvStateReqSlowdown()) {
            mMoveAccValue = sAccValue;
        }
        else {
            someScale = 0.95f; // 95% rule
            mMoveAccValue = 0.0f;
        }
    }
    else if (!recvStateReqSlowdown()) {
        mMoveAccValue = sAccValue * 0.5f;
    }
    else {
        someScale = 0.95f; // 95% rule
        mMoveAccValue = 0.0f;
    }

    ddroadmath::madd(_200,mMoveAccValue,mFrDir,_200);
    _1b0.scale(sAirResistance);
    _1b0.scale(someScale);
    _1b0.add(_200);

    f32 len2 = ddroadmath::mag(_1b0);
    if (len2 > 0.0f && len2 > _160) {
        ddroadmath::norm(_1b0);
        _1b0.scale(_160);
    }

    JGeometry::TVec3f frPos;
    frPos.add(mFrPos, _1b0);

    JGeometry::TVec3f frDir;
    frDir.sub(frPos, mBcPos);
    ddroadmath::norm(frDir);
    
    JGeometry::TVec3f lfDir;
    ddroadmath::cross(lfDir,mUpDir,frDir);
    ddroadmath::norm(lfDir);

    JGeometry::TVec3f frScale(mFrScale);
    frScale.scale(-1.0f);

    JGeometry::TVec3f basePos;
    ddroadmath::offset(basePos, frPos, frScale, lfDir, mUpDir, frDir);

    JGeometry::TVec3f bcPos;
    ddroadmath::offset(bcPos, basePos, mBcScale, lfDir, mUpDir, frDir);
    calcNewPose(&frDir, &mUpDir, &lfDir, &basePos);
    ddroadmath::offset(frPos, basePos, mFrScale, lfDir, mUpDir, frDir);
    ddroadmath::offset(bcPos, basePos, mBcScale, lfDir, mUpDir, frDir);

    mBasePos.set(basePos);
    mFrPos.set(frPos);
    mBcPos.set(bcPos);
    mLfDir.set(lfDir);
    mFrDir.set(frDir);
        return;
    }

    _232 += 0x200;
    JGeometry::TVec3f targetPos;
    getTargetPosition(&targetPos);

    JGeometry::TVec3f targetDiff;
    targetDiff.sub(targetPos, mFrPos);

    f32 zLen = mLfDir.dot(targetDiff);
    f32 xLen = mFrDir.dot(targetDiff);
    f32 xzVel = JMAFastSqrt((zLen*zLen)+(xLen*xLen));

    if (xzVel != 0.0f) {
        zLen *= (1.0f/xzVel);
    }
    f32 absZLen = JMAAbs(zLen);
    _200.zero();
    _200.scaleAdd(zLen * mHandlePower, mLfDir, _200);

    f32 len = _1b0.length();
    f32 someScale = 1.0f;

    if (absZLen < 0.4f) {
        if (len > _160) {
            mMoveAccValue = 0.0f;
        }
        else if (!recvStateReqSlowdown()) {
            mMoveAccValue = sAccValue;
        }
        else {
            someScale = 0.95f; // 95% rule
            mMoveAccValue = 0.0f;
        }
    }
    else if (!recvStateReqSlowdown()) {
        mMoveAccValue = sAccValue * 0.5f;
    }
    else {
        someScale = 0.95f; // 95% rule
        mMoveAccValue = 0.0f;
    }

    _200.scaleAdd(mMoveAccValue, mFrDir, _200);
    _1b0.scale(sAirResistance);
    _1b0.scale(someScale);
    _1b0.add(_200);

    f32 len2 = _1b0.length();
    if (len2 > 0.0f && len2 > _160) {
        _1b0.normalize();
        _1b0.scale(_160);
    }

    JGeometry::TVec3f frPos;
    frPos.add(mFrPos, _1b0);

    JGeometry::TVec3f frDir;
    frDir.sub(frPos, mBcPos);
    frDir.normalize();
    
    JGeometry::TVec3f lfDir;
    lfDir.cross(mUpDir, frDir);
    lfDir.normalize();

    JGeometry::TVec3f frScale(mFrScale);
    frScale.scale(-1.0f);

    JGeometry::TVec3f basePos;
    calcOffsetPosition(&basePos, frPos, frScale, lfDir, mUpDir, frDir);

    JGeometry::TVec3f bcPos;
    calcOffsetPosition(&bcPos, basePos, mBcScale, lfDir, mUpDir, frDir);
    calcNewPose(&frDir, &mUpDir, &lfDir, &basePos);
    calcOffsetPosition(&frPos, basePos, mFrScale, lfDir, mUpDir, frDir);
    calcOffsetPosition(&bcPos, basePos, mBcScale, lfDir, mUpDir, frDir);

    mBasePos.set(basePos);
    mFrPos.set(frPos);
    mBcPos.set(bcPos);
    mLfDir.set(lfDir);
    mFrDir.set(frDir);
}

void GeoCar::checkTargetPoint() {
    if(ddtraffic::active(this)){ddtraffic::run<ddtraffic::fn_80192374>(this,0);return;}
    CrsData *crsData = RaceMgr::getManager()->getCourse()->getCrsData();

    JGeometry::TVec3f pointPos;
    pointPos.set(crsData->getPointData(mObjData->pathID, mPointIdx)->pos);

    JGeometry::TVec3f dist;
    dist.sub(pointPos, mPos);
    if (dist.length() <= mTargetRadius) {
        CrsData::PathData *path = RCMGetCourse()->getCrsData()->getPathData(mObjData->pathID);
        u16 pointCount = path->pointCount;
        mPointIdx++;
        if (mPointIdx < pointCount)
            return;

        mPointIdx = 0;
    
        if (path->isClosed())
            return;
    
        CrsData::PointData *lastPoint = RCMGetCourse()->getCrsData()->getPointData(mObjData->pathID, pointCount - 1);
        
        if (lastPoint->linkPoint) {
            u16 linkPointId = 0xffff;            
            for (u16 i = 0; i < (u16)pointCount; i++) {
                //CrsData::PointData *point = RCMGetCourse()->getCrsData()->getPointData(mObjData->pathID, i);
                if (RCMGetCourse()->getCrsData()->getPointData(mObjData->pathID, i)->linkPoint == lastPoint->linkPoint) {
                    linkPointId = i;
                    break;
                }                
            }
#line 1609
            JUT_ASSERT_F(linkPointId != 0xffff, "GEOCAR:CANNOT FIND LINKPOINT:%d", lastPoint->linkPoint);
            mPointIdx = linkPointId;
        }
        else {
            setTargetPoint(mPointIdx);
        }
    }
}


void GeoCar::calcNewPose(JGeometry::TVec3f *pFrDir, JGeometry::TVec3f *pUpDir, JGeometry::TVec3f *pLfDir, JGeometry::TVec3f *pPos) {
    if(ddtraffic::active(this)){
    JGeometry::TVec3f positions[3];
    // Apply forces
    for (int i = 0, offset = 0; i < 3; i++, offset += 12) {
        _20c[i].scale(sAirResistance);
        _20c[i].y -= sGravity;
        
        const Vec& ddTire=getTirePosOffset(i);
        ddroadmath::madd(positions[i],ddTire.x, *pLfDir, *pPos);
        ddroadmath::madd(positions[i],ddTire.y, *pUpDir, positions[i]);
        ddroadmath::madd(positions[i],ddTire.z, *pFrDir, positions[i]);
        positions[i].add(_20c[i]);
    }
    
    CrsGround grounds[3];
    // Ground collision handling
    for (int i = 0; i < 3; i++) {
        grounds[i].search(positions[i], positions[i]);
        if (positions[i].y < grounds[i].getHeight()) {
            positions[i].y = grounds[i].getHeight();
            _20c[i].y = 0.0f;
        }
    }
    
    // Compute new direction vectors
    pLfDir->sub(positions[0], positions[1]);
    ddroadmath::norm(*pLfDir);
    pFrDir->sub(positions[0], positions[2]);
    ddroadmath::norm(*pFrDir);
    ddroadmath::cross(*pUpDir,*pFrDir,*pLfDir);
    ddroadmath::norm(*pUpDir);
    
    const Vec& ddFront=getTirePosOffset(0);
    // Compute new position
    pPos->x = -ddroadmath::ff(pFrDir->x,ddFront.z,ddroadmath::ff(pUpDir->x,ddFront.y,ddroadmath::ff(pLfDir->x,ddFront.x,-positions[0].x)));
    pPos->y = -ddroadmath::ff(pFrDir->y,ddFront.z,ddroadmath::ff(pUpDir->y,ddFront.y,ddroadmath::ff(pLfDir->y,ddFront.x,-positions[0].y)));
    pPos->z = -ddroadmath::ff(pFrDir->z,ddFront.z,ddroadmath::ff(pUpDir->z,ddFront.y,ddroadmath::ff(pLfDir->z,ddFront.x,-positions[0].z)));


        return;
    }
    JGeometry::TVec3f positions[3];
    // Apply forces
    for (int i = 0, offset = 0; i < 3; i++, offset += 12) {
        _20c[i].scale(sAirResistance);
        _20c[i].y -= sGravity;
        
        positions[i].scaleAdd(getTirePosOffset(i).x, *pLfDir, *pPos);
        positions[i].scaleAdd(getTirePosOffset(i).y, *pUpDir, positions[i]);
        positions[i].scaleAdd(getTirePosOffset(i).z, *pFrDir, positions[i]);
        positions[i].add(_20c[i]);
    }
    
    CrsGround grounds[3];
    // Ground collision handling
    for (int i = 0; i < 3; i++) {
        grounds[i].search(positions[i], positions[i]);
        if (positions[i].y < grounds[i].getHeight()) {
            positions[i].y = grounds[i].getHeight();
            _20c[i].y = 0.0f;
        }
    }
    
    // Compute new direction vectors
    pLfDir->sub(positions[0], positions[1]);
    pLfDir->normalize();
    pFrDir->sub(positions[0], positions[2]);
    pFrDir->normalize();
    pUpDir->cross(*pFrDir, *pLfDir);
    pUpDir->normalize();
    
    // Compute new position
    pPos->x = (positions[0].x - (pLfDir->x * getTirePosOffset(0).x) - pUpDir->x * getTirePosOffset(0).y - pFrDir->x * getTirePosOffset(0).z);
    pPos->y = (positions[0].y - (pLfDir->y * getTirePosOffset(0).x) - pUpDir->y * getTirePosOffset(0).y - pFrDir->y * getTirePosOffset(0).z);
    pPos->z = (positions[0].z - (pLfDir->z * getTirePosOffset(0).x) - pUpDir->z * getTirePosOffset(0).y - pFrDir->z * getTirePosOffset(0).z);

    // Compute front and back midpoints
    JGeometry::TVec3f front;
    front.add(getTirePosOffset(0), getTirePosOffset(1));
    front.scale(0.5f);

    JGeometry::TVec3f back;
    back.add(getTirePosOffset(2), getTirePosOffset(3));
    back.scale(0.5f);
}

void GeoCar::initFuncDamage() {
    setAllObjectCollision(false);
    mDamagePos.set(0.0f, sDamageVel0, 0.0f);
    mDamageShakeVel = GeographyObj::getGeoRnd()->getRandom();

    if (mDamageShakeVel & 1) {
        mDamageShakeAmp = sDamageShakeAmp;
    }
    else {
        mDamageShakeAmp = -sDamageShakeAmp;
    }
    _23c.set(mFrDir);
}

void GeoCar::doFuncDamage() {
    f32 yScale = mDamageShakeAmp * JMASSin(mDamageShakeVel);
    f32 zScale = mDamageShakeAmp * JMASCos(mDamageShakeVel);

    mDamageShakeVel += sDamageShakeVel;

    mFrDir.scaleAdd(yScale, mUpDir, mFrDir);
    mFrDir.scaleAdd(zScale, mLfDir, mFrDir);
    mFrDir.normalize();
    mUpDir.cross(mFrDir, mLfDir);
    mUpDir.normalize();
    mLfDir.cross(mUpDir, mFrDir);
    //mLfDir.normalize();

    mDamagePos.y -= sDamageGravity;
    JGeometry::TVec3f newBasePos;
    newBasePos.add(mBasePos, mDamagePos);

    CrsArea area;
    area.searchRoof(newBasePos);
    if (area.isInside()) {
        JGeometry::TVec3f roofPos;
        area.getRoofPosition(&roofPos);
        if (newBasePos.y + _158 > roofPos.y) {
            mDamagePos.y = 0.0f;
            newBasePos.y = roofPos.y - _158;
        }
    }

    CrsGround ground(nullptr);
    ground.exceptValley(true);
    ground.search(newBasePos, mBasePos);
    if (newBasePos.y <= ground.getHeight()) {
        newBasePos.y = ground.getHeight() + 50.0f;
        mFrDir.set(_23c);
        ground.getNormal(&mUpDir);
        mLfDir.cross(mUpDir, mFrDir);
        mLfDir.normalize();
        mFrDir.cross(mLfDir, mUpDir);
        mFrDir.normalize();
        StateObserver::setState(3);
    }
    mBasePos.set(newBasePos);
}

void GeoCar::initFuncRecover() {
    calcFrontAndBackPosition();
}

void GeoCar::doFuncRecover() {
    if (GeographyObj::IsPathMove()) {
        StateObserver::setState(1);
        setAllObjectCollision(true);
    }
    else {
        GeographyObj::setObjFlagCheckItemHitting();
        StateObserver::setState(0);
    }
}

void GeoCar::initFuncDeath() {
    initCallBackDeath();
}

void GeoCar::doFuncDeath() {
    doCallBackDeath();
}

void GeoCar::initFuncWait() {}

void GeoCar::doFuncWait() {
    if (mVel.length() > 5.0f) {
        mMoveAccValue = -0.1f;
    }
    else {
        mMoveAccValue = 0.0f;
    }
}

#include "JSystem/JAudio/JASFakeMatch2.h"

namespace roadfleet {
using V=JGeometry::TVec3f;
// The request/result ranges are live, aligned and non-overlapping. These VFP
// multi-loads/stores transfer bits only, never touch floating point status.
template<unsigned N> static inline __attribute__((always_inline)) void cp157(void*dd,const void*ss){
 static_assert(!(N%4));auto*d=(unsigned char*)dd;auto*s=(const unsigned char*)ss;
 if constexpr(N>=64){asm volatile("vldmia %0!,{s0-s15}\n vstmia %1!,{s0-s15}":"+&r"(s),"+&r"(d)::"d0","d1","d2","d3","d4","d5","d6","d7","memory");cp157<N-64>(d,s);}
 else if constexpr(N>=32){asm volatile("vldmia %0!,{s0-s7}\n vstmia %1!,{s0-s7}":"+&r"(s),"+&r"(d)::"d0","d1","d2","d3","memory");cp157<N-32>(d,s);}
 else if constexpr(N>=16){asm volatile("vldmia %0!,{s0-s3}\n vstmia %1!,{s0-s3}":"+&r"(s),"+&r"(d)::"d0","d1","memory");cp157<N-16>(d,s);}
 else if constexpr(N){__builtin_memcpy(d,s,N);}
}
static inline bool blockEq157(const void*ll,const void*rr,unsigned words){
 auto*a=(const unsigned*)ll,*b=(const unsigned*)rr;unsigned n=words/4,ok;
 if(n){
 asm volatile("1: ldmia %[a]!,{r3-r6}\n ldmia %[b]!,{r7-r10}\n cmp r3,r7\n cmpeq r4,r8\n cmpeq r5,r9\n cmpeq r6,r10\n bne 2f\n subs %[n],%[n],#1\n bne 1b\n mov %[ok],#1\n b 3f\n 2: mov %[ok],#0\n 3:"
 :[a]"+&r"(a),[b]"+&r"(b),[n]"+&r"(n),[ok]"=&r"(ok)::"r3","r4","r5","r6","r7","r8","r9","r10","cc","memory");if(!ok)return false;
 }
 for(unsigned i=0;i<(words&3u);i++){unsigned x,y;__builtin_memcpy(&x,a+i,4);__builtin_memcpy(&y,b+i,4);if(x!=y)return false;}return true;
}
static inline bool one157(const void*a,const void*b){unsigned x,y;__builtin_memcpy(&x,a,4);__builtin_memcpy(&y,b,4);return x==y;}
static inline bool domain157(const unsigned char*p){
 for(unsigned i=0;i<65;i++){if(i==25||i==45)continue;unsigned x;__builtin_memcpy(&x,p+i*4,4);if((x&0x7fffffffu)>0x49800000u)return false;}return true;
}

extern "C" void*ddGndStatic(void*,const void*,const void*,void*);
// Only on already accepted immutable normal world: no Ex/Sp, shaking,
// puller geometry, unusual FP mode, or mutable material callback.
extern "C" __attribute__((noinline)) float ddTrafficHeight157(unsigned, const JGeometry::TVec3f*p,unsigned*bad){
  auto course=RaceMgr::getManager()->getCourse();stPlaneParam pl;pl.x=0;pl.y=1;pl.z=0;pl.d=0;
  if(auto*face=static_cast<CrsData::Ground*>(ddGndStatic(course,p,p,&pl))){
   if(face->attribute==CrsGround::Attr_Puller){*bad=1;return 0.f;}
   unsigned yp;__builtin_memcpy(&yp,&pl.y,4);if(!(yp&0x7fffffffu)||(yp&0x7f800000u)==0x7f800000u){*bad=1;return 0.f;}
   float z=pl.z*p->z;
   float xz=float(double(pl.x)*double(p->x)+double(z));
   return -(pl.d+xz)/pl.y;
  }
  // The production route will admit only the actual traffic GP courses;
  // no hidden assumption about the append callback if the surface is absent.
  return course->searchAppendGround(*p)?course->getAppendGroundHeight():0.f;
}

struct TrafficIn {JGeometry::TVec3f prior[4],force[3];Vec tires[3];float air,gravity;};
struct TrafficOut {JGeometry::TVec3f post[4],force[3];};
extern "C" void ddTrafficPose157(const TrafficIn*input, TrafficOut*output,unsigned*bad) {
 JGeometry::TVec3f *pFrDir=&output->post[0],*pUpDir=&output->post[1],*pLfDir=&output->post[2],*pPos=&output->post[3];
 __builtin_memcpy(output->post,input->prior,48);__builtin_memcpy(output->force,input->force,36);
 auto&_20c=output->force;auto&tires=input->tires;
 float sAirResistance=input->air,sGravity=input->gravity;
    JGeometry::TVec3f positions[3];
    // Apply forces
    for (int i = 0, offset = 0; i < 3; i++, offset += 12) {
        _20c[i].scale(sAirResistance);
        _20c[i].y -= sGravity;
        
        const Vec& ddTire=tires[i];
        ddroadmath::madd(positions[i],ddTire.x, *pLfDir, *pPos);
        ddroadmath::madd(positions[i],ddTire.y, *pUpDir, positions[i]);
        ddroadmath::madd(positions[i],ddTire.z, *pFrDir, positions[i]);
        positions[i].add(_20c[i]);
    }
    

    // Ground collision handling
    for (int i = 0; i < 3; i++) {
        const float h=ddTrafficHeight157(i,&positions[i],bad);
        if (positions[i].y < h) {
            positions[i].y = h;
            _20c[i].y = 0.0f;
        }
    }
    
    // Compute new direction vectors
    pLfDir->sub(positions[0], positions[1]);
    ddroadmath::norm(*pLfDir);
    pFrDir->sub(positions[0], positions[2]);
    ddroadmath::norm(*pFrDir);
    ddroadmath::cross(*pUpDir,*pFrDir,*pLfDir);
    ddroadmath::norm(*pUpDir);
    
    const Vec& ddFront=tires[0];
    // Compute new position
    pPos->x = -ddroadmath::ff(pFrDir->x,ddFront.z,ddroadmath::ff(pUpDir->x,ddFront.y,ddroadmath::ff(pLfDir->x,ddFront.x,-positions[0].x)));
    pPos->y = -ddroadmath::ff(pFrDir->y,ddFront.z,ddroadmath::ff(pUpDir->y,ddFront.y,ddroadmath::ff(pLfDir->y,ddFront.x,-positions[0].y)));
    pPos->z = -ddroadmath::ff(pFrDir->z,ddFront.z,ddroadmath::ff(pUpDir->z,ddFront.y,ddroadmath::ff(pLfDir->z,ddFront.x,-positions[0].z)));



}

struct Movement {float zig,top;V frScale,bcScale,base;float suspension;V fr,up,left,vel;float handle;u16 req,pad;V frPos,bcPos;float accel;V drive,force[3];u16 point;s16 clock;V target,previous;Vec tires[3];float air,gravity,acc,targetAmp;};
static_assert(__builtin_offsetof(Movement,handle)==96 && __builtin_offsetof(Movement,frPos)==104 && __builtin_offsetof(Movement,target)==184 && sizeof(Movement)==260);
static void ddTargetFrozen(const Movement&m,V&out){
    out.set(m.target);
    if (m.point != 0) {

        JGeometry::TVec3f up(0.0f, 1.0f, 0.0f);
        JGeometry::TVec3f dist;
        dist.sub(m.target,m.previous);
        ddroadmath::norm(dist);

        JGeometry::TVec3f lateralDir;
        ddroadmath::cross(lateralDir,up,dist);
        ddroadmath::norm(lateralDir);
        ddroadmath::madd(out,m.targetAmp * m.zig * m.suspension, lateralDir, out);
    }

}
extern "C" void ddTrafficWhole157(Movement*m0,unsigned*bad){
 auto&m=*m0;auto&_232=m.clock;auto&mFrPos=m.frPos;auto&mBcPos=m.bcPos;auto&mFrDir=m.fr;auto&mUpDir=m.up;auto&mLfDir=m.left;auto&mBasePos=m.base;
 auto&mMoveAccValue=m.accel;auto&_1b0=m.vel;auto&_200=m.drive;float sAirResistance=m.air,sAccValue=m.acc,mHandlePower=m.handle,_160=m.top,air=m.air,grav=m.gravity;
 auto&mFrScale=m.frScale;auto&mBcScale=m.bcScale;
 auto slow=[&](){bool hit=m.req&2;m.req&=~2u;return hit;};
    _232 += 0x200;
    JGeometry::TVec3f targetPos;
    ddTargetFrozen(m, targetPos);

    JGeometry::TVec3f targetDiff;
    targetDiff.sub(targetPos, mFrPos);

    f32 zLen = ddroadmath::dot(mLfDir,targetDiff);
    f32 xLen = ddroadmath::dot(mFrDir,targetDiff);
    f32 xzVel = ddroadmath::rawroot(ddroadmath::ff(zLen,zLen,xLen*xLen));

    if (xzVel != 0.0f) {
        zLen *= (1.0f/xzVel);
    }
    f32 absZLen = JMAAbs(zLen);
    _200.zero();
    ddroadmath::madd(_200,zLen * mHandlePower,mLfDir,_200);

    f32 len = ddroadmath::mag(_1b0);
    f32 someScale = 1.0f;

    if (absZLen < 0.4f) {
        if (len > _160) {
            mMoveAccValue = 0.0f;
        }
        else if (!slow()) {
            mMoveAccValue = sAccValue;
        }
        else {
            someScale = 0.95f; // 95% rule
            mMoveAccValue = 0.0f;
        }
    }
    else if (!slow()) {
        mMoveAccValue = sAccValue * 0.5f;
    }
    else {
        someScale = 0.95f; // 95% rule
        mMoveAccValue = 0.0f;
    }

    ddroadmath::madd(_200,mMoveAccValue,mFrDir,_200);
    _1b0.scale(sAirResistance);
    _1b0.scale(someScale);
    _1b0.add(_200);

    f32 len2 = ddroadmath::mag(_1b0);
    if (len2 > 0.0f && len2 > _160) {
        ddroadmath::norm(_1b0);
        _1b0.scale(_160);
    }

    JGeometry::TVec3f frPos;
    frPos.add(mFrPos, _1b0);

    JGeometry::TVec3f frDir;
    frDir.sub(frPos, mBcPos);
    ddroadmath::norm(frDir);
    
    JGeometry::TVec3f lfDir;
    ddroadmath::cross(lfDir,mUpDir,frDir);
    ddroadmath::norm(lfDir);

    JGeometry::TVec3f frScale(mFrScale);
    frScale.scale(-1.0f);

    JGeometry::TVec3f basePos;
    ddroadmath::offset(basePos, frPos, frScale, lfDir, mUpDir, frDir);

    JGeometry::TVec3f bcPos;
    ddroadmath::offset(bcPos, basePos, mBcScale, lfDir, mUpDir, frDir);

    TrafficIn pre={{frDir,mUpDir,lfDir,basePos},{},{},air,grav};TrafficOut post;
    __builtin_memcpy(pre.force,m.force,sizeof(pre.force));__builtin_memcpy(pre.tires,m.tires,sizeof(pre.tires));
    ddTrafficPose157(&pre,&post,bad);
    frDir=post.post[0];mUpDir=post.post[1];lfDir=post.post[2];basePos=post.post[3];__builtin_memcpy(m.force,post.force,sizeof m.force);
    ddroadmath::offset(frPos, basePos, mFrScale, lfDir, mUpDir, frDir);
    ddroadmath::offset(bcPos, basePos, mBcScale, lfDir, mUpDir, frDir);

    mBasePos.set(basePos);
    mFrPos.set(frPos);
    mBcPos.set(bcPos);
    mLfDir.set(lfDir);
    mFrDir.set(frDir);

}

struct Row157 { alignas(4) uint8_t request[260], result[260]; unsigned seed, returned,ready;};
struct Batch157 {unsigned count,stop; Row157 row[32];};
static inline unsigned readfp(){unsigned z;asm volatile("vmrs %0,fpscr":"=r"(z)::"memory");return z;}
static inline void writefp(unsigned z){asm volatile("vmsr fpscr,%0"::"r"(z):"cc","memory");}
// Independent snapshot processor; no published kart, driver, or audio owner is
// modified. Worker clears optional speculative flags before the original
// synchronization primitive can merge an unadopted or canceled result.
extern "C" void ddTrafficFleetJob157(void* arg,unsigned begin,unsigned end){
 auto &g=*static_cast<Batch157*>(arg);unsigned incoming=readfp();
 if(g.count<=32 && end<=g.count)for(unsigned i=begin;i<end;++i){
   if(__atomic_load_n(&g.stop,__ATOMIC_ACQUIRE))break;
   auto&r=g.row[i];cp157<260>(r.result,r.request);
   unsigned bad=0;writefp(r.seed);if(domain157(r.request))ddTrafficWhole157(reinterpret_cast<Movement*>(r.result),&bad);else bad=1;r.returned=readfp()|(bad?0x40u:0u);__atomic_store_n(&r.ready,1u,__ATOMIC_RELEASE);
 }
 writefp(incoming&~0x9fu);
}

}
extern "C" int ddGndBandAdmission98(void);
extern "C" int ddPlainWorld155(Course*);
extern "C" int ddRasterBandStart(void(*)(void*,unsigned,unsigned),void*,unsigned,unsigned);
extern "C" void ddRasterBandWait();
extern "C" {unsigned ddRoadOpened157,ddRoadJobs157,ddRoadTaken157,ddRoadLate157,ddRoadDirty157,ddRoadDeclined157;}
namespace roadfleet {
using Method=const void*;
#define TIRE157(txt,n) extern const unsigned char txt[] asm(n);
TIRE157(bomb,"_ZN10GeoBombCar16getTirePosOffsetEi") TIRE157(bus,"_ZN6GeoBus16getTirePosOffsetEi")
TIRE157(hbody,"_ZN11GeoHanaBody16getTirePosOffsetEi") TIRE157(hana,"_ZN10GeoHanaCar16getTirePosOffsetEi")
TIRE157(item,"_ZN10GeoItemCar16getTirePosOffsetEi") TIRE157(kino,"_ZN10GeoKinoCar16getTirePosOffsetEi")
TIRE157(kuri,"_ZN10GeoKuriCar16getTirePosOffsetEi") TIRE157(norm,"_ZN10GeoNormCar16getTirePosOffsetEi") TIRE157(truck,"_ZN8GeoTruck16getTirePosOffsetEi")
#undef TIRE157
struct Meta {GeoCar*owner; const void* data,*point,*prev,*method;unsigned kind,epoch;};
static Batch157 batch;static Meta own[32];static unsigned active,epoch;static Course*level;
static inline bool modeOK(unsigned z){return (z&0x07f79f10u)==0x10u;}
static inline unsigned seq(){auto*r=RaceMgr::getManager();return r?*reinterpret_cast<unsigned*>((unsigned char*)r+36):~0u;}
static bool snapshot(GeoCar*o,Movement&m,Meta&ref){
 if(!o||!o->mObjData||!ddtraffic::active(o))return false;
 void **table;__builtin_memcpy(&table,o,4);void*method=table[0x84/4];
 if(method!=bomb&&method!=bus&&method!=hbody&&method!=hana&&method!=item&&method!=kino&&method!=kuri&&method!=norm&&method!=truck)return false;
 auto*r=RaceMgr::getManager();auto*c=r->getCourse();auto*d=c->getCrsData();unsigned pi=o->mObjData->pathID;auto*q=(unsigned char*)o;
 cp157<96>(&m.zig,q+0x15c);__builtin_memcpy(&m.handle,q+0x1dc,4);__builtin_memcpy(&m.req,q+0x1e2,2);m.pad=0;cp157<80>(&m.frPos,q+0x1e4);
 if(pi>=d->getPathNumber())return false;auto*path=d->getPathData(pi);if(!path||m.point>=path->pointCount)return false;
 auto*pt=d->getPointData(pi,m.point);auto*prev=m.point?d->getPointData(pi,m.point-1):pt;
 __builtin_memcpy(&m.target,&pt->pos,12);__builtin_memcpy(&m.previous,&prev->pos,12);
 cp157<36>(m.tires,&o->getTirePosOffset(0));
 // Offset +0x188 is an independent NPC bob in GeoCar::calc(), not an input
 // or output of doFuncMove. Store the actual next sin-table word in this
 // snapshot-only field instead; m.point==0 does not even read that table.
 m.suspension=m.point?JMASSin((s16)(m.clock+0x200)):0.f;
 m.air=GeoCar::sAirResistance;m.gravity=GeoCar::sGravity;m.acc=GeoCar::sAccValue;m.targetAmp=GeoCar::sTargetAmp;
 ref={o,o->mObjData,pt,prev,method,unsigned(o->getKind()),seq()};return true;
}
static void finish(){
 if(!active)return;
 __atomic_store_n(&batch.stop,1u,__ATOMIC_RELEASE);ddRasterBandWait();active=0;level=nullptr;
}
static __attribute__((noinline)) void prepare(JSUList<GeoCar>&list){
 finish();if(list.getNumLinks()<6||list.getNumLinks()>64||!ddGndBandAdmission98())return;
 auto*r=RaceMgr::getManager();if(!r||!r->mRaceInfo||r->getConsoleNumber()!=1||!r->isRaceModeGp()||r->getKartNumber()<6)return;
 auto*c=r->getCourse();if(!ResMgr::isFinishLoadingArc(ResMgr::mcArcCourse)||ResMgr::isLoadingArc(ResMgr::mcArcCourse))return;
 if(!c||(c->getCourseID()!=MUSHROOM_CITY&&c->getCourseID()!=MUSHROOM_BRIDGE)||!ddPlainWorld155(c))return;
 unsigned old=readfp();if(!modeOK(old))return;unsigned n=0,seen=0;
 for(JSUListIterator<GeoCar>it(list.getFirst());it!=list.getEnd()&&n<32;++it){
  if(++seen==1u)continue; // permit one original owner head start; the rest are actual ready-or-original
  auto&row=batch.row[n];if(!snapshot(it.getObject(),*reinterpret_cast<Movement*>(row.request),own[n]))continue;
  row.ready=0;row.seed=0x10u;++n;
 }
 writefp(old);if(n<2)return;batch.count=n;batch.stop=0;epoch=seq();level=c;
 active=ddRasterBandStart(ddTrafficFleetJob157,&batch,0,n);
 if(active){++ddRoadOpened157;ddRoadJobs157+=n;}else {level=nullptr;++ddRoadDeclined157;}
}
static inline bool valid157(GeoCar*o,const Movement&m,const Meta&meta){
 if(o!=meta.owner||o->mObjData!=meta.data||unsigned(o->getKind())!=meta.kind||seq()!=meta.epoch)return false;
 auto*q=(const unsigned char*)o;void**vt;__builtin_memcpy(&vt,o,4);if(vt[33]!=meta.method)return false;
 unsigned short req,pi,clock;__builtin_memcpy(&req,q+0x1e2,2);__builtin_memcpy(&pi,q+0x230,2);__builtin_memcpy(&clock,q+0x232,2);
 if(req!=m.req||pi!=m.point||clock!=u16(m.clock)||!one157(q+0x1dc,&m.handle))return false;
 // Exactly the pre-movement fields actually consumed. The current base pos,
 // visual bob +188, previous acceleration and drive vector are overwritten
 // or never read inside doFuncMove; do not compare or restore visual bob.
 if(!blockEq157(q+0x15c,&m.zig,8)||!blockEq157(q+0x18c,&m.fr,12)||
    !blockEq157(q+0x1e4,&m.frPos,6)||!blockEq157(q+0x20c,&m.force,9))return false;
 auto*d=level->getCrsData();unsigned pathId=o->mObjData->pathID;
 if(pathId>=d->getPathNumber())return false;auto*path=d->getPathData(pathId);
 if(!path||pi>=path->pointCount)return false;
 auto*pt=d->getPointData(pathId,pi);auto*prev=pi?d->getPointData(pathId,pi-1):pt;
 if(pt!=meta.point||prev!=meta.prev||!blockEq157(&pt->pos,&m.target,3)||
    (pi&&!blockEq157(&prev->pos,&m.previous,3)))return false;
 const Vec*tire=&o->getTirePosOffset(0);
 if(!blockEq157(tire,m.tires,9)||!one157(&GeoCar::sAirResistance,&m.air)||!one157(&GeoCar::sGravity,&m.gravity)||
    !one157(&GeoCar::sAccValue,&m.acc)||!one157(&GeoCar::sTargetAmp,&m.targetAmp))return false;
 if(pi){float sample=JMASSin((s16)(m.clock+0x200));if(!one157(&sample,&m.suspension))return false;}
 return true;
}

static bool take(GeoCar*o){
 if(!active)return false;unsigned i=0;while(i<batch.count&&own[i].owner!=o)++i;if(i>=batch.count)return false;
 auto&r=batch.row[i];if(__atomic_load_n(&r.ready,__ATOMIC_ACQUIRE)!=1u){++ddRoadLate157;return false;}
 unsigned f=readfp();if(!modeOK(f)||epoch!=seq()||RaceMgr::getManager()->getCourse()!=level||!ddPlainWorld155(level)){++ddRoadDirty157;return false;}
 bool ok=!(r.returned&0xcfu)&&valid157(o,*reinterpret_cast<const Movement*>(r.request),own[i]);writefp(f);
 if(!ok){++ddRoadDirty157;return false;}
 // Commit only fields GeoCar::doFuncMove actually writes. Never touch neighbors,
 // current map-object position, bounds, sound handle, reaction, or target point.
 const auto&m=*reinterpret_cast<const Movement*>(r.result);auto*q=(unsigned char*)o;
 cp157<12>(q+0x17c,&m.base);cp157<48>(q+0x18c,&m.fr);__builtin_memcpy(q+0x1e2,&m.req,2);cp157<76>(q+0x1e4,&m.frPos);__builtin_memcpy(q+0x232,&m.clock,2);++ddRoadTaken157;
 __atomic_store_n(&r.ready,2u,__ATOMIC_RELEASE);writefp((f&~0xf0000000u)|(r.returned&0xf000009fu));return true;
}
}
extern "C" void ddRoadFleetFinish157(){roadfleet::finish();}
