#include "JSystem/J3D/J3DTexMtx.h"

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
namespace bird {
using HV=JGeometry::TVec3f;
struct HCtx { uint32_t r[32],lr,ctr;unsigned char cr[8];union {double d;uint64_t u;} f[32];double ps1[32];};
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

// Static native lift from the supplied PAL function listing (gen_heyho_core.py).
static inline void h80026a1c(HCtx *c);
static inline void h800a9714(HCtx *c);
static inline void h800aa4a0(HCtx *c);
static inline void h800aa504(HCtx *c);
static inline void h8017e848(HCtx *c);
static inline void h8017e874(HCtx *c);
static inline void h801f6fe4(HCtx *c);
static void h8026262c(HCtx *c);
static void h8026264c(HCtx *c);
static void h8028e84c(HCtx *c);
static void h8028e9f4(HCtx *c);
static void h8028ea2c(HCtx *c);
static void h8028eabc(HCtx *c);
static void h8028eb00(HCtx *c);
static void h8028eb5c(HCtx *c);
static void h8028f640(HCtx *c);
static void h8028f680(HCtx *c);
static void h8028f724(HCtx *c);
static void h8026262c(HCtx* c) {
 c->r[4] = 0x1u;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 ST8((c->r[3] + (uint32_t)16), c->r[4]);
 c->r[0] = 0x0u;
 { uint32_t ea = (c->r[3] + (uint32_t)12); STF32(ea, c->f[0].d); }
 ST16((c->r[3] + (uint32_t)8), c->r[0]);
 ST8((c->r[3] + (uint32_t)10), c->r[4]);
 return;
}
static void h8026264c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[31] = c->r[3];
 c->r[4]=hp(RCMGetManager());
 c->r[6] = LD16((c->r[31] + (uint32_t)8));
 c->r[0] = LD8((c->r[31] + (uint32_t)10));
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[6];
 c->r[5] = LD32((c->r[4] + (uint32_t)68));
 c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0];
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 { uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[30] = r; }
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e848(c);
 c->r[0] = LD16(c->r[3]);
 c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[30];
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((CRB(0))) { goto L_802626E0; }
 c->r[4]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 c->r[5] = LD32((c->r[4] + (uint32_t)68));
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e848(c);
 c->r[0] = LD16((c->r[3] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802626C8; }
 c->r[30] = 0x0u;
 goto L_802626FC;
L_802626C8:
 c->r[3] = LD16((c->r[31] + (uint32_t)8));
 c->r[0] = 0xFFFFFFFFu;
 c->r[3] = c->r[3] + (uint32_t)-1;
 ST8((c->r[31] + (uint32_t)10), c->r[0]);
 c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[3];
 goto L_802626FC;
L_802626E0:
 c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[30]; SET_CR0(c->r[0]);
 if ((!CRB(0))) { goto L_802626FC; }
 c->r[3] = LD16((c->r[31] + (uint32_t)8));
 c->r[0] = 0x1u;
 c->r[3] = c->r[3] + (uint32_t)1;
 ST8((c->r[31] + (uint32_t)10), c->r[0]);
 c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[3];
L_802626FC:
 c->r[3] = c->r[30] & 0xFFFFu;
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h8028e84c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)100), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[28] = c->r[3];
 h801f6fe4(c);
 c->r[3] = LD32((c->r[28] + (uint32_t)236));
 c->r[0] = 0x0u;
 c->r[4] = c->r[28] + (uint32_t)4;
 c->r[3] = c->r[3] & 0xFFFFFFFDu;
 ST32((c->r[28] + (uint32_t)236), c->r[3]);
 ST32((c->r[28] + (uint32_t)240), c->r[0]);
 c->r[3] = LD32((c->r[28] + (uint32_t)332));
 h8028f640(c);
 c->r[3] = LD32((c->r[28] + (uint32_t)340));
 
 
 
 hVirtual<0x8028e8a4>(c);
 { uint32_t ea = (c->r[28] + (uint32_t)56); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[28] + (uint32_t)40); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[28] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[3].d); }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[2].d); }
 { double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(fma(c->f[2].d, c->f[2].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[2], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028E940; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028E904; }
 c->f[30].u = c->f[4].u;
 goto L_8028E928;
L_8028E904:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[30].u = c->f[0].u;
L_8028E928:
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); }
L_8028E940:
 c->f[30].d=0x1.9000000000000p+7; c->ps1[30]=c->f[30].d;
 c->r[29] = 0x0u;
 c->f[31].d=0x1.0000000000000p+52;
 c->r[31] = 0x0u;
 c->r[30] = 0x43300000u;
 goto L_8028E9C4;
L_8028E958:
 { uint32_t ea = (c->r[28] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[4] = c->r[1] + (uint32_t)8;
 ST32((c->r[1] + (uint32_t)36), c->r[29]);
 c->r[5] = c->r[4];
 c->r[3] = c->r[1] + (uint32_t)20;
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 ST32((c->r[1] + (uint32_t)32), c->r[30]);
 { uint32_t ea = (c->r[28] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { double v = (double)(float)(c->f[0].d - c->f[31].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[28] + (uint32_t)12); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); }
 h80026a1c(c);
 c->r[3] = LD32((c->r[28] + (uint32_t)332));
 c->r[29] = c->r[29] + (uint32_t)1;
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = LD32((c->r[3] + (uint32_t)8));
 c->r[3] = LD32((c->r[3] + c->r[31]));
 c->r[31] = c->r[31] + (uint32_t)4;
 c->r[3] = LD32((c->r[3] + (uint32_t)16));
 { uint32_t ea = c->r[3]; STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[0].d); }
L_8028E9C4:
 c->r[0] = LDS16((c->r[28] + (uint32_t)344));
 c->cr[0] = CMPU(c->r[29], c->r[0]);
 if ((CRB(0))) {  goto L_8028E958; }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)100));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)96;
 return;
}
static void h8028e9f4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3] = LD32((c->r[3] + (uint32_t)332));
 h8028f680(c);
 c->r[3] = c->r[31];
 h8028ea2c(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static __attribute__((noinline,noclone)) void h8028ea2c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 ST32((c->r[1] + (uint32_t)28), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[31] + (uint32_t)340));
 c->r[6] = LD32((c->r[3] + (uint32_t)68));
 c->r[3] = LD32((c->r[4] + (uint32_t)4));
 c->r[5] = LD16((c->r[4] + (uint32_t)8));
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e874(c);
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[4] = c->r[1] + (uint32_t)8;
 c->f[1].d=0x1.4000000000000p+4; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)336));
 h8028eb5c(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8028EAA8; }
 c->r[31] = LD32((c->r[31] + (uint32_t)340));
 c->r[0] = 0x1u;
 ST8((c->r[31] + (uint32_t)16), c->r[0]);
 c->r[3] = c->r[31];
 h8026264c(c);
 ST16((c->r[31] + (uint32_t)8), c->r[3]);
L_8028EAA8:
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->r[31] = LD32((c->r[1] + (uint32_t)28));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h8028eabc(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 c->r[0] = LD8((c->r[3] + (uint32_t)332));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8028EAF0; }
 c->r[3] = LD32((c->r[3] + (uint32_t)324));
 c->r[4] = 0x40000u;
 c->r[4] = c->r[4] + (uint32_t)39;
 
 
 
 hVirtual<0x8028eaec>(c);
L_8028EAF0:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h8028eb00(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3] = c->r[31] + (uint32_t)16;
 h800a9714(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)236));
 c->r[0] = 0x0u;
 c->r[3] = c->r[3] & 0xFFFFFFFDu;
 ST32((c->r[31] + (uint32_t)236), c->r[3]);
 ST32((c->r[31] + (uint32_t)240), c->r[0]);
 c->r[0] = LD8((c->r[31] + (uint32_t)332));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8028EB48; }
 c->r[0] = LD32((c->r[31] + (uint32_t)236));
 c->r[0] = c->r[0] | 0x20u;
 ST32((c->r[31] + (uint32_t)236), c->r[0]);
L_8028EB48:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h8028eb5c(HCtx* c) {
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
 { uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[24].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 24, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[23].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 23, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[22].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 22, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)84); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); }
 c->r[29] = c->r[3];
 c->r[30] = c->r[4];
 { uint32_t ea = (c->r[30] + (uint32_t)8); psq_load(c, ea, 3, 1, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[29] + (uint32_t)12); psq_load(c, ea, 2, 1, 0); }
 c->f[22].u = c->f[1].u;
 { uint32_t ea = c->r[30]; psq_load(c, ea, 6, 0, 0); }
 { double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 { uint32_t ea = (c->r[29] + (uint32_t)4); psq_load(c, ea, 5, 0, 0); }
 c->f[3].d=0x1.0000000000000p+5; c->ps1[3]=c->f[3].d;
 { double v0 = (double)(float)(c->f[6].d - c->f[5].d), v1 = (double)(float)(c->ps1[6] - c->ps1[5]); c->f[5].d = v0; c->ps1[5] = v1; }
 c->f[2].d=0x1.0000000000000p-23; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 4, 1, 0); }
 { double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v0 = (double)(float)(c->f[5].d * c->f[5].d), v1 = (double)(float)(c->ps1[5] * c->ps1[5]); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 5, 0, 0); }
 { double v0 = (double)(float)(fma(c->f[8].d, c->f[8].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[8], c->ps1[8], c->ps1[3])); c->f[6].d = v0; c->ps1[6] = v1; }
 { double v0 = (double)(float)(c->f[6].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[6].d = v0; c->ps1[6] = v1; }
 c->cr[0] = FCMP(c->f[6].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028EC68; }
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 c->cr[0] = FCMP(c->f[6].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028EC2C; }
 c->f[7].u = c->f[6].u;
 goto L_8028EC50;
L_8028EC2C:
 { double v = 1.0 / sqrt(c->f[6].d); c->f[5].d = v; }
 c->f[4].d=0x1.0000000000000p-1; c->ps1[4]=c->f[4].d;
 c->f[2].d=0x1.8000000000000p+1; c->ps1[2]=c->f[2].d;
 { double v = (double)(float)c->f[5].d; c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[5].d * c->f[5].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[5].d); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(-fma(c->f[6].d, c->f[3].d, -c->f[2].d)); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 c->f[7].u = c->f[2].u;
L_8028EC50:
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d * c->f[7].d), v1 = (double)(float)(c->ps1[3] * c->f[7].d); c->f[3].d = v0; c->ps1[3] = v1; }
 { double v0 = (double)(float)(c->f[2].d * c->f[7].d), v1 = (double)(float)(c->ps1[2] * c->f[7].d); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 2, 1, 0); }
L_8028EC68:
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 5, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v0 = (double)(float)(c->f[5].d * c->f[5].d), v1 = (double)(float)(c->ps1[5] * c->ps1[5]); c->f[5].d = v0; c->ps1[5] = v1; }
 c->f[3].d=0x1.0000000000000p+5; c->ps1[3]=c->f[3].d;
 c->f[2].d=0x1.0000000000000p-23; c->ps1[2]=c->f[2].d;
 c->f[4].d=0x1.8000000000000p+0; c->ps1[4]=c->f[4].d;
 { double v0 = (double)(float)(fma(c->f[1].d, c->f[1].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[1], c->ps1[5])); c->f[6].d = v0; c->ps1[6] = v1; }
 { double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v0 = (double)(float)(c->f[6].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[6].d = v0; c->ps1[6] = v1; }
 c->cr[0] = FCMP(c->f[6].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028ECEC; }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->cr[0] = FCMP(c->f[6].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028ECB0; }
 goto L_8028ECD0;
L_8028ECB0:
 { double v = 1.0 / sqrt(c->f[6].d); c->f[5].d = v; }
 c->f[3].d=0x1.0000000000000p-1; c->ps1[3]=c->f[3].d;
 c->f[1].d=0x1.8000000000000p+1; c->ps1[1]=c->f[1].d;
 { double v = (double)(float)c->f[5].d; c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[5].d * c->f[5].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[5].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(-fma(c->f[6].d, c->f[2].d, -c->f[1].d)); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[6].d = v; c->ps1[6] = v; }
L_8028ECD0:
 { double v = (double)(float)(c->f[6].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[0].d), v1 = (double)(float)(c->ps1[1] * c->f[0].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->f[0].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); }
L_8028ECEC:
 c->r[3] = c->r[29] + (uint32_t)76;
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); }
 h800aa4a0(c);
 c->cr[0] = FCMP(c->f[1].d, c->f[22].d);
 if ((!CRB(1))) { goto L_8028ED9C; }
 { uint32_t ea = (c->r[29] + (uint32_t)76); psq_load(c, ea, 2, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[29] + (uint32_t)84); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[26].d, c->f[26].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[26], c->ps1[26], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028ED9C; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028ED60; }
 goto L_8028ED80;
L_8028ED60:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[4].d = v; c->ps1[4] = v; }
L_8028ED80:
 { double v = (double)(float)(c->f[4].d * c->f[22].d); c->f[31].d = v; c->ps1[31] = v; }
 { uint32_t ea = (c->r[29] + (uint32_t)76); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)84); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[29] + (uint32_t)76); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)84); psq_store(c, ea, 0, 1, 0); }
L_8028ED9C:
 { uint32_t ea = (c->r[29] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
 c->r[31] = 0x0u;
 { uint32_t ea = (c->r[29] + (uint32_t)76); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[30] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = c->r[30]; psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)4); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)12); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)84); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[29] + (uint32_t)12); psq_store(c, ea, 0, 1, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)12); psq_load(c, ea, 0, 1, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)4); psq_load(c, ea, 4, 0, 0); }
 { double v0 = (double)(float)(c->f[0].d - c->f[2].d), v1 = (double)(float)(c->ps1[0] - c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1; }
 c->f[0].d=0x1.e848000000000p+19; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(c->f[4].d - c->f[3].d), v1 = (double)(float)(c->ps1[4] - c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 2, 0, 0); }
 { double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[1].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_8028EE00; }
 c->r[31] = 0x1u;
L_8028EE00:
 { uint32_t ea = (c->r[29] + (uint32_t)76); psq_load(c, ea, 3, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[29] + (uint32_t)84); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
 { double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[25].d, c->f[25].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[25], c->ps1[25], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028EE7C; }
 { uint32_t ea = (c->r[29] + (uint32_t)56); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[29] + (uint32_t)40); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[29] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[3].d); }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 { double v0 = (double)(float)(fma(c->f[3].d, c->f[3].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[3], c->ps1[2])); c->f[0].d = v0; c->ps1[0] = v1; }
 { double v0 = (double)(float)(c->f[0].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1; }
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028EE94; }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); }
 goto L_8028EE94;
L_8028EE7C:
 { uint32_t ea = (c->r[29] + (uint32_t)76); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)80); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)84); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); }
L_8028EE94:
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[24].d = v; c->ps1[24] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[24].d, c->f[24].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[24], c->ps1[24], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028EF18; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028EEDC; }
 c->f[29].u = c->f[4].u;
 goto L_8028EF00;
L_8028EEDC:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[29].u = c->f[0].u;
L_8028EF00:
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); }
L_8028EF18:
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 c->r[3] = 0x803D0000u;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); }
 { double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1; }
 { double v0 = (double)(float)(fma(c->f[2].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[2], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028EFA8; }
 c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028EF6C; }
 c->f[28].u = c->f[4].u;
 goto L_8028EF90;
L_8028EF6C:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[28].u = c->f[0].u;
L_8028EF90:
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
L_8028EFA8:
 c->r[3] = c->r[1] + (uint32_t)8;
 c->r[4] = c->r[1] + (uint32_t)32;
 c->r[5] = c->r[1] + (uint32_t)20;
 h800aa504(c);
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[23].d = v; c->ps1[23] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[23].d, c->f[23].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[23], c->ps1[23], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028F03C; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028F000; }
 c->f[27].u = c->f[4].u;
 goto L_8028F024;
L_8028F000:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[27].u = c->f[0].u;
L_8028F024:
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); }
L_8028F03C:
 c->r[3] = c->r[31];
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
 { uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 24, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)128); c->f[24].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 23, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); c->f[23].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 22, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); c->f[22].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)84); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
 c->r[0] = LD32((c->r[1] + (uint32_t)260));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)256;
 return;
}
static void h8028f640(HCtx* c) {
 c->r[0] = LD32((c->r[3] + (uint32_t)12));
 c->ctr = c->r[0];
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(1))) { goto L_8028F654; }
L_8028F650:
 c->ctr--; if ((c->ctr != 0)) {  goto L_8028F650; }
L_8028F654:
 { uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)16); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)20); STF32(ea, c->f[0].d); }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)24); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)36); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)32); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)28); STF32(ea, c->f[0].d); }
 return;
}
// B176 native gull steering. Keep sequential nearest-neighbour reads,
 // including earlier followers whose positions have already advanced.
#define BF176 static inline __attribute__((always_inline))
static constexpr float small176=0x1p-18f;
BF176 Vec plus176(Vec p,Vec q){return {p.x+q.x,p.y+q.y,p.z+q.z};}
BF176 Vec minus176(Vec p,Vec q){return {p.x-q.x,p.y-q.y,p.z-q.z};}
BF176 Vec mul176(Vec p,float k){return {p.x*k,p.y*k,p.z*k};}
BF176 float square176(Vec p){
 // Paired-single x,z,y evaluation. Round x*x and y*y before the multiply-add.
 float xx=p.x*p.x,yy=p.y*p.y;
 float xz=float(double(p.z)*p.z+double(xx));return xz+yy;
}
BF176 Vec norm176(Vec p){
 float s=square176(p);
 if(s<=small176)return p;
 float r=float(1./sqrt(double(s))),rr=r*r;
 float adjust=float(-(double(s)*rr-3.));
 return mul176(p,(.5f*r)*adjust);
}
BF176 Vec pos176(uint32_t node){return hld<Vec>(LD32(node+16));}
BF176 uint32_t node176(uint32_t nodes,unsigned j){return LD32(nodes+4*j);}
static __attribute__((noinline,noclone)) void h8028f724(HCtx*c){
 uint32_t g=c->r[3],nodes=LD32(g+8),count=LD32(g+12);Vec center={};unsigned used=0;
 for(unsigned j=0;j<count;j++)if(uint32_t node=node176(nodes,j)){
  center=plus176(center,pos176(node));++used;
 }
 if(used)center=mul176(center,float(1./double(used)));
 hst<Vec>(g+16,center);
}
BF176 Vec steer176(uint32_t nodes,unsigned count,unsigned i,
                   uint32_t tune,Vec center,Vec heading,Vec p){
 Vec pull=minus176(center,p);
 float r=PSVECMag(&pull);
 pull=mul176(norm176(pull),LDF32(tune)*(r*r));
 uint32_t best=0;float distance=0;
 for(unsigned j=0;j<count;j++){
  if(j==i)continue;
  uint32_t other=node176(nodes,j);if(!other)continue;
  float s=square176(minus176(pos176(other),p));
  if(!best||distance>s){best=other;distance=s;}
 }
 Vec away=minus176(p,pos176(best));
 float gap=LDF32(tune+8)-PSVECMag(&away);
 if(gap<0)gap=0;
 float repel=LDF32(tune+4);
 away=mul176(norm176(away),gap*repel);
 if(square176(away)<=small176)away={repel,repel,repel};
 Vec out=plus176(mul176(heading,LDF32(tune+12)),plus176(pull,away));
 out.y=LDF32(tune+16)*out.y;
 return norm176(out);
}
BF176 void flight176(uint32_t node,Vec steering,float leaderHeight){
 uint32_t xyz=LD32(node+16),vel=LD32(node+20),m=LD32(node+24);
 Vec p=hld<Vec>(xyz),v=hld<Vec>(vel),dv=mul176(steering,LDF32(node+12));
 if(leaderHeight>p.y)dv.y+=2.f;
 v=plus176(v,dv);
 float speed=PSVECMag(&v),limit=LDF32(node+8);
 if(speed>limit)v=mul176(v,float(double(limit)/double(speed)));
 hst<Vec>(vel,v);hst<Vec>(xyz,plus176(p,v));
 Vec ahead=v;
 if(square176(ahead)<=small176){
  ahead={LDF32(m+8),LDF32(m+24),LDF32(m+40)};
  if(square176(ahead)<=small176)ahead={0,0,1};
 }
 ahead=norm176(ahead);
 Vec up={0,1,0},right;
 PSVECCrossProduct(&up,&ahead,&right);right=norm176(right);
 // Preserve translation. These are matrix columns at offsets 0,4,8.
 STF32(m,right.x);STF32(m+16,right.y);STF32(m+32,right.z);
 STF32(m+4,up.x);STF32(m+20,up.y);STF32(m+36,up.z);
 STF32(m+8,ahead.x);STF32(m+24,ahead.y);STF32(m+40,ahead.z);
}
BF176 void h8028f680(HCtx*c){
 uint32_t g=c->r[3],nodes=LD32(g+8),count=LD32(g+12),tune=LD32(g+4);
 h8028f724(c);
 Vec dir={};
 for(unsigned j=0;j<count;j++)if(uint32_t node=node176(nodes,j)){
  Vec v=hld<Vec>(LD32(node+20));
  // The shipped routine performs TWO separately rounded normalizations.
  dir=plus176(dir,norm176(norm176(v)));
 }
 dir=norm176(dir);hst<Vec>(g+28,dir);
 Vec center=hld<Vec>(g+16);float leaderHeight=pos176(node176(nodes,0)).y;
 for(unsigned i=1;i<count;i++)if(uint32_t node=node176(nodes,i))
  flight176(node,steer176(nodes,count,i,tune,center,dir,pos176(node)),leaderHeight);
}
#undef BF176
#define HR(n) c->r[n]
#define HF(n) c->f[n].d
#define HPT(n,t) ((t*)HR(n))
#define HME(t) HPT(3,t)
#define HW(addr,body) static inline void h##addr(HCtx*c){body;}
HW(80026a1c,auto a=HPT(3,HV);auto b=HPT(4,HV);HV o;o.scale(float(HF(1)),*a);o.add(*b);*HPT(5,HV)=o)
HW(800a9714,PSMTXIdentity((MtxPtr)HR(3)))
HW(800aa4a0,HF(1)=PSVECMag(HPT(3,Vec)))
HW(800aa504,PSVECCrossProduct(HPT(3,Vec),HPT(4,Vec),HPT(5,Vec)))
HW(8017e848,HR(3)=hp(HME(CrsData)->getPathData(HR(4))))
HW(8017e874,HR(3)=hp(HME(CrsData)->getPointData(HR(4),HR(5))))
HW(801f6fe4,HME(GeographyObj)->resetObject())
template<unsigned PC> static inline void hVirtual(HCtx*c){
 if(PC==0x8028e8a4){h8026262c(c);return;}
 if(PC==0x8028eaec&&HR(3))HME(GameAudio::ObjectSoundMgr)->setSe(HR(4));
}
using HFn=void(*)(HCtx*);static void run(HFn F,void*p){
 HCtx c{};alignas(8) unsigned char stk[1024]; c.r[1]=hp(stk+sizeof(stk)-32);c.r[2]=0x803de3e0;c.r[13]=0x803db240;c.r[3]=hp((char*)p);F(&c);}
}
}
#include "Sato/stMath.h"
namespace {
using BVec=JGeometry::TVec3f;
struct FlockPoint {u32 pad1;const CrsData::SObject *data;u16 node;s8 direction;u8 pad2;float travel;bool advanced;};
struct FlockNode {u32 pad;float localForce,terminal,acceleration;BVec *position,*velocity;JGeometry::TPos3f *matrix;};
struct FlockData {u32 pad; const float *tune; FlockNode **nodes;u32 count;BVec center,dir;};
static_assert(sizeof(FlockData)==0x28&&sizeof(FlockNode)==0x1c&&sizeof(FlockPoint)==0x14,"Original flock structure ABI");
static const float birdTune[][7]={
{.0001f,1,500,.8f,.5f,.6f,50},{.001f,1,500,.5f,.5f,.6f,30},{.001f,1,500,0,2,.2f,20}};
static J3DAnmTransform *gullBca;static J3DMtxCalc *gullMx;
class RetailGull final:public GeographyObj{
public: alignas(4) u8 leader;
 RetailGull():GeographyObj(0xd4c),leader(0){createSoundMgr();NewAnmCtrl();}
 const char *getBmdFileName()override{return "/Objects/kamome1.bmd";}
 void loadAnimation()override{auto data=ObjUtility::getPtrCourseArc((char*)"/Objects/kamome1.bca");
  gullBca=nullptr;gullMx=nullptr;if(data&&mModel.mModelData&&mModel.getModelData())J3DAnmObjTrans::setupTransAnmData(&gullBca,&gullMx,mModel.getModelData(),data);}
 void createModel(JKRSolidHeap*h,u32 f)override{mModel.createModel(h,f,0);if(gullBca&&gullMx){mAnmCtrl->InitRegistration(1,&mModel);mAnmCtrl->RegisterTrans(0,gullBca,gullMx);}}
 void calc()override{if(leader&&mSoundMgr)mSoundMgr->setSe(0x40027);}
 void reset()override{bird::run(bird::h8028eb00,this);if(mAnmCtrl&&mAnmCtrl->IsAvailableTrans()){
  auto fc=mAnmCtrl->getFrameCtrl(0);fc->setAttribute(2);if(auto rng=getGeoRnd())fc->setFrame((s16)rng->getRandomMax(fc->getEnd()));}}
};
class RetailGullGroup final:public GeographyObj{
public:FlockData* flock;RetailGull* leader;FlockPoint* path;s16 count;
 RetailGullGroup(const CrsData::SObject&e):GeographyObj(e),flock(nullptr),leader(nullptr),path(nullptr){
 int n=s16(int(e.mParam1)+1);count=n<1?1:n;int mode=(u8)e.mParam2;if(mode>=3)mode=0;
 flock=new FlockData{};flock->count=count;flock->tune=birdTune[mode];flock->nodes=new FlockNode*[count]();
 path=new FlockPoint{};path->data=&e;path->direction=1;
 for(int i=0;i<count;i++){auto node=new FlockNode{};flock->nodes[i]=node;node->acceleration=flock->tune[5];node->terminal=flock->tune[6];
  auto child=GetGeoObjMgr()?static_cast<RetailGull*>(GetGeoObjMgr()->createSubObj(0xd4c)):nullptr;
  if(!child){flock->count=i;count=i;break;}
  node->position=&child->mPos;node->velocity=&child->mVel;node->matrix=&child->mRotMtx;if(!i){leader=child;child->leader=1;}}
 }
 ~RetailGullGroup()override{if(flock){if(flock->nodes){for(u32 i=0;i<flock->count;i++)delete flock->nodes[i];delete[] flock->nodes;}delete flock;}delete path;}
 void reset()override{if(leader)bird::run(bird::h8028e84c,this);else{resetObject();clrObjFlagCheckItemHitting();clrAllCheckKartHitFlag();}}
 void calc()override{if(leader&&path&&IsPathMove()&&RCMGetManager()&&RCMGetCourse()&&RCMGetCourse()->getCrsData())bird::run(bird::h8028e9f4,this);}
};
static_assert(__builtin_offsetof(RetailGullGroup,count)==0x158&&__builtin_offsetof(RetailGull,leader)==0x14c,"Original actor fields");
}
GeographyObj *ddNewRetailBoidBirdManager(const CrsData::SObject&e){return new RetailGullGroup(e);}
GeographyObj *ddNewRetailKamome(){return new RetailGull;}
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

#include "Shiraiwa/SiUtil.h"
#include "Sato/stMath.h"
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
namespace dk {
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

static inline int32_t FCTIWZ(double v){return !(v>=-2147483648.)?INT32_MIN:v>2147483647.?INT32_MAX:(int32_t)v;}
// Static native lift from the supplied PAL function listing (gen_heyho_core.py).
static inline void h800155a8(HCtx *c);
static inline void h800156a8(HCtx *c);
static inline void h80026ae0(HCtx *c);
static inline void h800a9714(HCtx *c);
static inline void h800a9740(HCtx *c);
static inline void h800a9774(HCtx *c);
static inline void h800aa0a0(HCtx *c);
static inline void h800aa4a0(HCtx *c);
static inline void h800aa504(HCtx *c);
static inline void h800aa540(HCtx *c);
static inline void h800aa594(HCtx *c);
static inline void h800aa5f0(HCtx *c);
static inline void h800aa60c(HCtx *c);
static inline void h800ff21c(HCtx *c);
static inline void h800ff554(HCtx *c);
static inline void h8010b9ec(HCtx *c);
static inline void h8010bf54(HCtx *c);
static inline void h8017e848(HCtx *c);
static inline void h8017e874(HCtx *c);
static inline void h801f7e48(HCtx *c);
static inline void h80267730(HCtx *c);
static void h8024b210(HCtx *c);
static void h8024b230(HCtx *c);
static void h8024b290(HCtx *c);
static void h8024b544(HCtx *c);
static void h8024b6d4(HCtx *c);
static void h8024b818(HCtx *c);
static void h8024b914(HCtx *c);
static void h8024b974(HCtx *c);
static void h8024bb58(HCtx *c);
static void h8024bb9c(HCtx *c);
static void h8024be6c(HCtx *c);
static void h8024bea0(HCtx *c);
static void h80262608(HCtx *c);
static void h8026262c(HCtx *c);
static void h8026264c(HCtx *c);
static void h80262714(HCtx *c);
static void h8026291c(HCtx *c);
static void h80263558(HCtx *c);
static void h80263630(HCtx *c);
static void h80263678(HCtx *c);
static void h80263684(HCtx *c);
static void h80263694(HCtx *c);
static void h802636f4(HCtx *c);
static void h80263828(HCtx *c);
static void h80263a60(HCtx *c);
static void h80267908(HCtx *c);
static void h80267958(HCtx *c);
static void h80267a24(HCtx *c);
static void h80267a90(HCtx *c);
static void h80267c88(HCtx *c);
static void h80267ce8(HCtx *c);
static void h80267e5c(HCtx *c);
static void h80268068(HCtx *c);
static void h802684d0(HCtx *c);
static void h8026853c(HCtx *c);
static void h80268694(HCtx *c);
static void h80268824(HCtx *c);
static void h8024b210(HCtx* c) {
 c->r[4] = 0x80360000u;
 c->r[0] = 0x0u;
 c->r[4]=0;
 ST32(c->r[3], c->r[4]);
 ST32((c->r[3] + (uint32_t)4), c->r[0]);
 ST8((c->r[3] + (uint32_t)40), c->r[0]);
 ST8((c->r[3] + (uint32_t)60), c->r[0]);
 return;
}
static void h8024b230(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 c->r[0] = 0x0u;
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 ST32((c->r[3] + (uint32_t)4), c->r[4]);
 c->r[4] = c->r[31] + (uint32_t)24;
 ST8((c->r[3] + (uint32_t)40), c->r[0]);
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 h8024b290(c);
 { uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); }
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h8024b290(HCtx* c) {
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)40); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[5].d + c->f[4].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 { double v = (double)(float)(c->f[3].d + c->f[0].d); c->f[2].d = v; c->ps1[2] = v; }
 c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8024B340; }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[7].d = v; c->ps1[7] = v; }
 c->cr[0] = FCMP(c->f[7].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024B2CC; }
 goto L_8024B2F0;
L_8024B2CC:
 { double v = 1.0 / sqrt(c->f[7].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[7].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[7].d * c->f[0].d); c->f[7].d = v; c->ps1[7] = v; }
L_8024B2F0:
 c->f[6].d=0x1.0000000000000p-1; c->ps1[6]=c->f[6].d;
 { uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[6].d / c->f[7].d); c->f[8].d = v; c->ps1[8] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[5].d - c->f[4].d); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[6].d * c->f[7].d); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[8].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)12); STF32(ea, c->f[5].d); }
 { double v = (double)(float)(c->f[8].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[8].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = c->r[4]; STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); }
 return;
L_8024B340:
 c->cr[0] = FCMP(c->f[5].d, c->f[4].d);
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8024B354; }
 c->f[0].u = c->f[5].u;
 goto L_8024B358;
L_8024B354:
 c->f[0].u = c->f[4].u;
L_8024B358:
 c->cr[0] = FCMP(c->f[0].d, c->f[3].d);
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8024B368; }
 goto L_8024B36C;
L_8024B368:
 c->f[0].u = c->f[3].u;
L_8024B36C:
 c->cr[0] = FCMP(c->f[0].d, c->f[5].d);
 if ((!CRB(2))) { goto L_8024B40C; }
 { double v = (double)(float)(c->f[4].d + c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 c->f[2].d=0x1.0000000000000p+0; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[5].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[7].d = v; c->ps1[7] = v; }
 c->cr[0] = FCMP(c->f[7].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024B398; }
 goto L_8024B3BC;
L_8024B398:
 { double v = 1.0 / sqrt(c->f[7].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[7].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[7].d * c->f[0].d); c->f[7].d = v; c->ps1[7] = v; }
L_8024B3BC:
 c->f[6].d=0x1.0000000000000p-1; c->ps1[6]=c->f[6].d;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[6].d / c->f[7].d); c->f[8].d = v; c->ps1[8] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[5].d + c->f[4].d); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[6].d * c->f[7].d); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[8].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = c->r[4]; STF32(ea, c->f[5].d); }
 { double v = (double)(float)(c->f[8].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[8].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)12); STF32(ea, c->f[0].d); }
 return;
L_8024B40C:
 c->cr[0] = FCMP(c->f[0].d, c->f[4].d);
 if ((!CRB(2))) { goto L_8024B4AC; }
 { double v = (double)(float)(c->f[3].d + c->f[5].d); c->f[1].d = v; c->ps1[1] = v; }
 c->f[2].d=0x1.0000000000000p+0; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[4].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[7].d = v; c->ps1[7] = v; }
 c->cr[0] = FCMP(c->f[7].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024B438; }
 goto L_8024B45C;
L_8024B438:
 { double v = 1.0 / sqrt(c->f[7].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[7].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[7].d * c->f[0].d); c->f[7].d = v; c->ps1[7] = v; }
L_8024B45C:
 c->f[6].d=0x1.0000000000000p-1; c->ps1[6]=c->f[6].d;
 { uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[6].d / c->f[7].d); c->f[8].d = v; c->ps1[8] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[5].d + c->f[4].d); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[6].d * c->f[7].d); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[8].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[5].d); }
 { double v = (double)(float)(c->f[8].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[8].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[3].d); }
 { uint32_t ea = c->r[4]; STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)12); STF32(ea, c->f[0].d); }
 return;
L_8024B4AC:
 { double v = (double)(float)(c->f[5].d + c->f[4].d); c->f[1].d = v; c->ps1[1] = v; }
 c->f[2].d=0x1.0000000000000p+0; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[3].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[7].d = v; c->ps1[7] = v; }
 c->cr[0] = FCMP(c->f[7].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024B4D0; }
 goto L_8024B4F4;
L_8024B4D0:
 { double v = 1.0 / sqrt(c->f[7].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[7].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[7].d * c->f[0].d); c->f[7].d = v; c->ps1[7] = v; }
L_8024B4F4:
 c->f[6].d=0x1.0000000000000p-1; c->ps1[6]=c->f[6].d;
 { uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[6].d / c->f[7].d); c->f[8].d = v; c->ps1[8] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[5].d + c->f[4].d); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[6].d * c->f[7].d); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[8].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[5].d); }
 { double v = (double)(float)(c->f[8].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[8].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = c->r[4]; STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)12); STF32(ea, c->f[0].d); }
 return;
}
static void h8024b544(HCtx* c) {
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
 { uint32_t ea = (c->r[1] + (uint32_t)52); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); }
 c->r[29] = c->r[3];
 c->f[29].u = c->f[1].u;
 c->f[30].u = c->f[2].u;
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 c->r[30] = c->r[4];
 c->f[31].u = c->f[3].u;
 c->r[31] = c->r[5];
 c->r[4] = c->r[29] + (uint32_t)24;
 h8024b290(c);
 c->r[3] = c->r[30];
 c->r[4] = c->r[31];
 c->r[5] = c->r[1] + (uint32_t)8;
 h800aa504(c);
 c->r[3] = c->r[1] + (uint32_t)8;
 h800aa4a0(c);
 c->r[3] = 0x803D0000u;
 c->f[2].d=0x1.0000000000000p+5; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 c->f[28].u = c->f[1].u;
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[28].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024B5FC; }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); }
 goto L_8024B664;
L_8024B5FC:
 { uint32_t ea = (c->r[30] + (uint32_t)4); psq_load(c, ea, 3, 0, 0); }
 c->r[3] = 0x803B0000u;
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 2, 0, 0); }
 c->r[3]=hp(&JMath::atanTable_);
 { uint32_t ea = c->r[30]; psq_load(c, ea, 0, 0, 0); }
 { double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = c->r[31]; psq_load(c, ea, 2, 0, 0); }
 { double v0 = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1; }
 { double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1; }
 h80026ae0(c);
 c->f[0].d=0x1.0000000000000p-1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[27].d = v; c->ps1[27] = v; }
 c->f[1].u = c->f[27].u;
 h8010bf54(c);
 { double v = (double)(float)c->f[1].d; c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 c->f[1].u = c->f[27].u;
 { double v = (double)(float)(c->f[3].d / c->f[28].d); c->f[26].d = v; c->ps1[26] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[26].d), v1 = (double)(float)(c->ps1[2] * c->f[26].d); c->f[2].d = v0; c->ps1[2] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[26].d), v1 = (double)(float)(c->ps1[0] * c->f[26].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); }
 h8010b9ec(c);
 { double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); }
L_8024B664:
 c->r[3] = c->r[1] + (uint32_t)20;
 c->r[4] = c->r[29] + (uint32_t)24;
 c->r[5] = c->r[29] + (uint32_t)8;
 h800aa594(c);
 { uint32_t ea = (c->r[29] + (uint32_t)44); STF32(ea, c->f[29].d); }
 c->r[0] = 0x1u;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[29] + (uint32_t)52); STF32(ea, c->f[30].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)48); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)56); STF32(ea, c->f[31].d); }
 ST8((c->r[29] + (uint32_t)40), c->r[0]);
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
 { uint32_t ea = (c->r[1] + (uint32_t)52); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
 c->r[0] = LD32((c->r[1] + (uint32_t)164));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)160;
 return;
}
static void h8024b6d4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 c->r[0] = c->r[5] & 0xFFu;
 c->cr[0] = CMPS((int32_t)c->r[0], 120);
 if ((CRB(2))) { goto L_8024B71C; }
 if ((!CRB(0))) { goto L_8024B70C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 89);
 if ((CRB(2))) { goto L_8024B73C; }
 if ((!CRB(0))) { goto L_8024B75C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 88);
 if ((!CRB(0))) { goto L_8024B71C; }
 goto L_8024B75C;
 goto L_8024B75C;
L_8024B70C:
 c->cr[0] = CMPS((int32_t)c->r[0], 122);
 if ((CRB(2))) { goto L_8024B75C; }
 if ((!CRB(0))) { goto L_8024B75C; }
 goto L_8024B73C;
L_8024B71C:
 c->r[5] = LD32((c->r[3] + (uint32_t)4));
 { uint32_t ea = (c->r[5] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)16); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
 { uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[7].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); }
 goto L_8024B778;
L_8024B73C:
 c->r[5] = LD32((c->r[3] + (uint32_t)4));
 { uint32_t ea = (c->r[5] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[7].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); }
 goto L_8024B778;
L_8024B75C:
 c->r[5] = LD32((c->r[3] + (uint32_t)4));
 { uint32_t ea = (c->r[5] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[7].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); }
L_8024B778:
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 7, 0, 0); }
 c->r[5] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { double v0 = (double)(float)(c->f[7].d * c->f[7].d), v1 = (double)(float)(c->ps1[7] * c->ps1[7]); c->f[7].d = v0; c->ps1[7] = v1; }
 c->f[4].d=0x1.0000000000000p+5; c->ps1[4]=c->f[4].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[5], c->ps1[7])); c->f[8].d = v0; c->ps1[8] = v1; }
 { double v = (double)(float)(c->f[4].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[8].d + c->ps1[7]), v1 = (double)(float)(c->ps1[7]); c->f[8].d = v0; c->ps1[8] = v1; }
 c->cr[0] = FCMP(c->f[8].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8024B7FC; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[8].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024B7C0; }
 c->f[6].u = c->f[8].u;
 goto L_8024B7E4;
L_8024B7C0:
 { double v = 1.0 / sqrt(c->f[8].d); c->f[7].d = v; }
 c->f[5].d=0x1.0000000000000p-1; c->ps1[5]=c->f[5].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[7].d; c->f[7].d = v; c->ps1[7] = v; }
 { double v = (double)(float)(c->f[7].d * c->f[7].d); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[5].d * c->f[7].d); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(-fma(c->f[8].d, c->f[4].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[5].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[6].u = c->f[0].u;
L_8024B7E4:
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[4].d * c->f[6].d), v1 = (double)(float)(c->ps1[4] * c->f[6].d); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[6].d), v1 = (double)(float)(c->ps1[0] * c->f[6].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
L_8024B7FC:
 c->r[5] = c->r[4];
 c->r[4] = c->r[1] + (uint32_t)8;
 h8024b544(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h8024b818(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[29].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[30] = c->r[3];
 c->f[29].u = c->f[1].u;
 c->f[30].u = c->f[2].u;
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 c->r[31] = c->r[4];
 c->f[31].u = c->f[3].u;
 c->r[4] = c->r[30] + (uint32_t)24;
 h8024b290(c);
 { uint32_t ea = (c->r[30] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[0] = 0x0u;
 { uint32_t ea = c->r[31]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
 if ((!CRB(2))) { goto L_8024B8A8; }
 { uint32_t ea = (c->r[30] + (uint32_t)28); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(2))) { goto L_8024B8A8; }
 { uint32_t ea = (c->r[30] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(2))) { goto L_8024B8A8; }
 { uint32_t ea = (c->r[30] + (uint32_t)36); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(2))) { goto L_8024B8A8; }
 c->r[0] = 0x1u;
L_8024B8A8:
 c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_8024B8E8; }
 { uint32_t ea = (c->r[30] + (uint32_t)8); STF32(ea, c->f[2].d); }
 c->r[0] = 0x1u;
 { uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)16); STF32(ea, c->f[0].d); }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[30] + (uint32_t)20); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)44); STF32(ea, c->f[29].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)52); STF32(ea, c->f[30].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)48); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)56); STF32(ea, c->f[31].d); }
 ST8((c->r[30] + (uint32_t)40), c->r[0]);
L_8024B8E8:
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[29].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)68));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)64;
 return;
}
static void h8024b914(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[0] = LD8((c->r[3] + (uint32_t)40));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8024B95C; }
 h8024bea0(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8024B94C; }
 c->r[0] = 0x0u;
 ST8((c->r[31] + (uint32_t)40), c->r[0]);
 goto L_8024B95C;
L_8024B94C:
 c->r[3] = c->r[31];
 h8024b974(c);
 c->r[3] = c->r[31];
 h8024be6c(c);
L_8024B95C:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[3] = LD8((c->r[31] + (uint32_t)40));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h8024b974(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); }
 ST32((c->r[1] + (uint32_t)28), c->r[31]);
 c->r[0] = LD8((c->r[3] + (uint32_t)60));
 c->r[31] = c->r[3];
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8024B9B4; }
 { uint32_t ea = (c->r[31] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[3] = c->r[1] + (uint32_t)8;
 c->r[4] = c->r[31] + (uint32_t)24;
 c->r[5] = c->r[31] + (uint32_t)8;
 h8024bb58(c);
 goto L_8024BA08;
L_8024B9B4:
 { uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)28); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)32); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); }
L_8024BA08:
 c->r[3] = c->r[1] + (uint32_t)8;
 c->r[4] = c->r[3];
 h800aa60c(c);
 c->r[3] = 0x803D0000u;
 c->f[2].d=0x1.0000000000000p+5; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024BA4C; }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); }
 goto L_8024BA8C;
L_8024BA4C:
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024BA60; }
 goto L_8024BA80;
L_8024BA60:
 { double v = 1.0 / sqrt(c->f[1].d); c->f[4].d = v; }
 c->f[3].d=0x1.0000000000000p-1; c->ps1[3]=c->f[3].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
L_8024BA80:
 c->r[3] = c->r[1] + (uint32_t)8;
 c->r[4] = c->r[3];
 h800aa5f0(c);
L_8024BA8C:
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
 c->f[3].d=0x1.0000000000000p+1; c->ps1[3]=c->f[3].d;
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[10].d = v; c->ps1[10] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[6].d); c->f[12].d = v; c->ps1[12] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[11].d = v; c->ps1[11] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[10].d); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[11].d); c->f[7].d = v; c->ps1[7] = v; }
 c->f[1].d=0x1.0000000000000p+0; c->ps1[1]=c->f[1].d;
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[13].d = v; c->ps1[13] = v; }
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 { double v = (double)(float)(c->f[12].d * c->f[6].d); c->f[9].d = v; c->ps1[9] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[10].d); c->f[8].d = v; c->ps1[8] = v; }
 { double v = (double)(float)(c->f[7].d * c->f[6].d); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[13].d * c->f[10].d); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[9].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[7].d * c->f[11].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[7].d * c->f[10].d); c->f[7].d = v; c->ps1[7] = v; }
 { double v = (double)(float)(c->f[13].d * c->f[6].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[31].d = v; c->ps1[31] = v; }
 { double v = (double)(float)(c->f[0].d - c->f[8].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[5].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[7].d + c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = c->r[3]; STF32(ea, c->f[0].d); }
 { double v = (double)(float)(c->f[5].d + c->f[4].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[12].d * c->f[10].d); c->f[6].d = v; c->ps1[6] = v; }
 { double v = (double)(float)(c->f[13].d * c->f[11].d); c->f[5].d = v; c->ps1[5] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[2].d); }
 { double v = (double)(float)(c->f[31].d - c->f[8].d); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[1].d); }
 { double v = (double)(float)(c->f[7].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[6].d - c->f[5].d); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)16); STF32(ea, c->f[0].d); }
 { double v = (double)(float)(c->f[6].d + c->f[5].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[31].d - c->f[9].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)20); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)24); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)32); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)36); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)40); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)56); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
 c->r[31] = LD32((c->r[1] + (uint32_t)28));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
static void h8024bb58(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 { uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = c->r[3]; STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[4] = c->r[5];
 { uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)12); STF32(ea, c->f[0].d); }
 h8024bb9c(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h8024bb9c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)100), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[29].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->f[30].u = c->f[1].u;
 c->r[30] = c->r[3];
 c->r[31] = c->r[4];
 c->r[4] = c->r[30];
 h800aa60c(c);
 c->r[3] = 0x803D0000u;
 c->f[2].d=0x1.0000000000000p+5; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024BC10; }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); }
 goto L_8024BC50;
L_8024BC10:
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024BC24; }
 goto L_8024BC44;
L_8024BC24:
 { double v = 1.0 / sqrt(c->f[1].d); c->f[4].d = v; }
 c->f[3].d=0x1.0000000000000p-1; c->ps1[3]=c->f[3].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
L_8024BC44:
 c->r[3] = c->r[30];
 c->r[4] = c->r[1] + (uint32_t)24;
 h800aa5f0(c);
L_8024BC50:
 c->r[3] = c->r[31];
 c->r[4] = c->r[31];
 h800aa60c(c);
 c->r[3] = 0x803D0000u;
 c->f[2].d=0x1.0000000000000p+5; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024BC94; }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); }
 goto L_8024BCD4;
L_8024BC94:
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024BCA8; }
 goto L_8024BCC8;
L_8024BCA8:
 { double v = 1.0 / sqrt(c->f[1].d); c->f[4].d = v; }
 c->f[3].d=0x1.0000000000000p-1; c->ps1[3]=c->f[3].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
L_8024BCC8:
 c->r[3] = c->r[31];
 c->r[4] = c->r[1] + (uint32_t)8;
 h800aa5f0(c);
L_8024BCD4:
 c->r[3] = c->r[1] + (uint32_t)24;
 c->r[4] = c->r[1] + (uint32_t)8;
 h800aa60c(c);
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_8024BCF8; }
 c->f[1].u = c->f[1].u ^ 0x8000000000000000ull;
 c->r[31] = 0x1u;
 goto L_8024BCFC;
L_8024BCF8:
 c->r[31] = 0x0u;
L_8024BCFC:
 c->r[3] = 0x803D0000u;
 c->f[4].d=0x1.0000000000000p+0; c->ps1[4]=c->f[4].d;
 c->f[2].d=0x1.0000000000000p+5; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[4].d - c->f[1].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024BD28; }
 { double v = (double)(float)(c->f[4].d - c->f[30].d); c->f[31].d = v; c->ps1[31] = v; }
 goto L_8024BDE4;
L_8024BD28:
 c->cr[0] = FCMP(c->f[1].d, c->f[4].d);
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_8024BD3C; }
 c->f[31].d=0x0.0p+0; c->ps1[31]=c->f[31].d;
 goto L_8024BDB0;
L_8024BD3C:
 c->f[0].d=-0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8024BD54; }
 c->f[31].d=0x1.921fb60000000p+1; c->ps1[31]=c->f[31].d;
 goto L_8024BDB0;
L_8024BD54:
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_8024BD8C; }
 c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
 c->f[1].d=0x1.ffc0000000000p+9; c->ps1[1]=c->f[1].d;
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
 h800ff554(c);
 c->r[4] = 0x803B0000u;
 c->r[0] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
 c->r[3]=hp(&JMath::asinAcosTable_);
 c->f[0].d=0x1.921fb60000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + c->r[0]); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[31].d = v; c->ps1[31] = v; }
 goto L_8024BDB0;
L_8024BD8C:
 c->f[0].d=0x1.ffc0000000000p+9; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 h800ff554(c);
 c->r[4] = 0x803B0000u;
 c->r[0] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
 c->r[3]=hp(&JMath::asinAcosTable_);
 c->f[0].d=0x1.921fb60000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + c->r[0]); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[31].d = v; c->ps1[31] = v; }
L_8024BDB0:
 c->f[1].u = c->f[31].u;
 h8010bf54(c);
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[1].d; c->f[29].d = v; c->ps1[29] = v; }
 { double v = (double)(float)(c->f[0].d - c->f[30].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[0].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v; }
 h8010bf54(c);
 { double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[30].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[0].d / c->f[29].d); c->f[31].d = v; c->ps1[31] = v; }
 h8010bf54(c);
 { double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[0].d / c->f[29].d); c->f[30].d = v; c->ps1[30] = v; }
L_8024BDE4:
 c->r[0] = c->r[31] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8024BDF0; }
 c->f[30].u = c->f[30].u ^ 0x8000000000000000ull;
L_8024BDF0:
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[30].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(fma(c->f[31].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[30].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(fma(c->f[31].d, c->f[3].d, c->f[2].d)); c->f[6].d = v; c->ps1[6] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[30].d * c->f[5].d); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = c->r[30]; STF32(ea, c->f[0].d); }
 { double v = (double)(float)(fma(c->f[31].d, c->f[4].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)4); STF32(ea, c->f[6].d); }
 { double v = (double)(float)(fma(c->f[31].d, c->f[3].d, c->f[2].d)); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[29].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)100));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)96;
 return;
}
static void h8024be6c(HCtx* c) {
 { uint32_t ea = (c->r[3] + (uint32_t)48); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) return;
 { uint32_t ea = (c->r[3] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)48); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)52); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 if ((!CRB(1))) return;
 { uint32_t ea = (c->r[3] + (uint32_t)48); STF32(ea, c->f[1].d); }
 return;
}
static void h8024bea0(HCtx* c) {
 { uint32_t ea = (c->r[3] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 c->r[0] = GET_CR();
 c->r[3] = ROTL(c->r[0], 2) & 0x1u;
 return;
}
static void h80262608(HCtx* c) {
 c->r[6] = 0x80360000u;
 c->r[5] = 0x0u;
 c->r[6]=0;
 c->r[0] = 0x1u;
 ST32(c->r[3], c->r[6]);
 ST16((c->r[3] + (uint32_t)8), c->r[5]);
 ST8((c->r[3] + (uint32_t)10), c->r[0]);
 ST32((c->r[3] + (uint32_t)4), c->r[4]);
 return;
}
static void h8026262c(HCtx* c) {
 c->r[4] = 0x1u;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 ST8((c->r[3] + (uint32_t)16), c->r[4]);
 c->r[0] = 0x0u;
 { uint32_t ea = (c->r[3] + (uint32_t)12); STF32(ea, c->f[0].d); }
 ST16((c->r[3] + (uint32_t)8), c->r[0]);
 ST8((c->r[3] + (uint32_t)10), c->r[4]);
 return;
}
static void h8026264c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[31] = c->r[3];
 c->r[4]=hp(RCMGetManager());
 c->r[6] = LD16((c->r[31] + (uint32_t)8));
 c->r[0] = LD8((c->r[31] + (uint32_t)10));
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[6];
 c->r[5] = LD32((c->r[4] + (uint32_t)68));
 c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0];
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 { uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[30] = r; }
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e848(c);
 c->r[0] = LD16(c->r[3]);
 c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[30];
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((CRB(0))) { goto L_802626E0; }
 c->r[4]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 c->r[5] = LD32((c->r[4] + (uint32_t)68));
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e848(c);
 c->r[0] = LD16((c->r[3] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802626C8; }
 c->r[30] = 0x0u;
 goto L_802626FC;
L_802626C8:
 c->r[3] = LD16((c->r[31] + (uint32_t)8));
 c->r[0] = 0xFFFFFFFFu;
 c->r[3] = c->r[3] + (uint32_t)-1;
 ST8((c->r[31] + (uint32_t)10), c->r[0]);
 c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[3];
 goto L_802626FC;
L_802626E0:
 c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[30]; SET_CR0(c->r[0]);
 if ((!CRB(0))) { goto L_802626FC; }
 c->r[3] = LD16((c->r[31] + (uint32_t)8));
 c->r[0] = 0x1u;
 c->r[3] = c->r[3] + (uint32_t)1;
 ST8((c->r[31] + (uint32_t)10), c->r[0]);
 c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[3];
L_802626FC:
 c->r[3] = c->r[30] & 0xFFFFu;
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80262714(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)100), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); }
 c->r[5]=hp(RCMGetManager());
 c->r[30] = c->r[3];
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 c->r[31] = c->r[4];
 c->r[6] = LD32((c->r[5] + (uint32_t)68));
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 c->r[5] = LD16((c->r[30] + (uint32_t)8));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e874(c);
 c->r[5]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[30] + (uint32_t)4));
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[6] = LD16((c->r[30] + (uint32_t)8));
 c->r[0] = LD8((c->r[30] + (uint32_t)10));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[29] = (uint32_t)(int32_t)(int16_t)c->r[6];
 c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0];
 c->r[4] = LD16((c->r[4] + (uint32_t)38));
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); }
 { uint32_t x = c->r[29], y = c->r[0], r = x + y; c->r[29] = r; }
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); }
 h8017e848(c);
 c->r[0] = LD16(c->r[3]);
 c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[29];
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((CRB(0))) { goto L_802627F0; }
 c->r[4]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[30] + (uint32_t)4));
 c->r[5] = LD32((c->r[4] + (uint32_t)68));
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e848(c);
 c->r[0] = LD16((c->r[3] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802627D8; }
 c->r[29] = 0x0u;
 goto L_8026280C;
L_802627D8:
 c->r[3] = LD16((c->r[30] + (uint32_t)8));
 c->r[0] = 0xFFFFFFFFu;
 c->r[3] = c->r[3] + (uint32_t)-1;
 ST8((c->r[30] + (uint32_t)10), c->r[0]);
 c->r[29] = (uint32_t)(int32_t)(int16_t)c->r[3];
 goto L_8026280C;
L_802627F0:
 c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[29]; SET_CR0(c->r[0]);
 if ((!CRB(0))) { goto L_8026280C; }
 c->r[3] = LD16((c->r[30] + (uint32_t)8));
 c->r[0] = 0x1u;
 c->r[3] = c->r[3] + (uint32_t)1;
 ST8((c->r[30] + (uint32_t)10), c->r[0]);
 c->r[29] = (uint32_t)(int32_t)(int16_t)c->r[3];
L_8026280C:
 c->r[4]=hp(RCMGetManager());
 c->r[5] = c->r[29] & 0xFFFFu;
 c->r[3] = LD32((c->r[30] + (uint32_t)4));
 c->r[6] = LD32((c->r[4] + (uint32_t)68));
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e874(c);
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[4] = 0x803D0000u;
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 3, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); }
 { double v0 = (double)(float)(c->f[3].d - c->f[0].d), v1 = (double)(float)(c->ps1[3] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 2, 0, 0); }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802628E0; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_802628A4; }
 c->f[31].u = c->f[4].u;
 goto L_802628C8;
L_802628A4:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_802628C8:
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
L_802628E0:
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
 c->r[0] = LD32((c->r[1] + (uint32_t)100));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)96;
 return;
}
static void h8026291c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)56); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[31] = c->r[3];
 c->r[0] = LD8((c->r[3] + (uint32_t)16));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_80262A78; }
 c->r[4]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 c->r[6] = LD32((c->r[4] + (uint32_t)68));
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 c->r[5] = LD16((c->r[31] + (uint32_t)8));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e874(c);
 c->r[5]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[31] + (uint32_t)4));
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[6] = LD16((c->r[31] + (uint32_t)8));
 c->r[0] = LD8((c->r[31] + (uint32_t)10));
 c->r[3] = LD32((c->r[5] + (uint32_t)68));
 c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[6];
 c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0];
 c->r[4] = LD16((c->r[4] + (uint32_t)38));
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); }
 { uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[30] = r; }
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); }
 h8017e848(c);
 c->r[0] = LD16(c->r[3]);
 c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[30];
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((CRB(0))) { goto L_802629F0; }
 c->r[4]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 c->r[5] = LD32((c->r[4] + (uint32_t)68));
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e848(c);
 c->r[0] = LD16((c->r[3] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802629D8; }
 c->r[30] = 0x0u;
 goto L_80262A0C;
L_802629D8:
 c->r[3] = LD16((c->r[31] + (uint32_t)8));
 c->r[0] = 0xFFFFFFFFu;
 c->r[3] = c->r[3] + (uint32_t)-1;
 ST8((c->r[31] + (uint32_t)10), c->r[0]);
 c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[3];
 goto L_80262A0C;
L_802629F0:
 c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[30]; SET_CR0(c->r[0]);
 if ((!CRB(0))) { goto L_80262A0C; }
 c->r[3] = LD16((c->r[31] + (uint32_t)8));
 c->r[0] = 0x1u;
 c->r[3] = c->r[3] + (uint32_t)1;
 ST8((c->r[31] + (uint32_t)10), c->r[0]);
 c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[3];
L_80262A0C:
 c->r[4]=hp(RCMGetManager());
 c->r[5] = c->r[30] & 0xFFFFu;
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 c->r[6] = LD32((c->r[4] + (uint32_t)68));
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e874(c);
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->r[4] = c->r[1] + (uint32_t)8;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = c->r[4];
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 { double v0 = (double)(float)(c->f[0].d - c->f[1].d), v1 = (double)(float)(c->ps1[0] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = c->r[4]; psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); }
 h800aa4a0(c);
 { uint32_t ea = (c->r[31] + (uint32_t)12); STF32(ea, c->f[1].d); }
 c->r[0] = 0x0u;
 ST8((c->r[31] + (uint32_t)16), c->r[0]);
L_80262A78:
 { uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)56); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)68));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)64;
 return;
}
static void h80263558(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[4] = 0x80360000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 c->r[0] = 0x0u;
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3]=0;
 ST32(c->r[31], c->r[3]);
 c->r[3] = 0x40u;
 ST32((c->r[31] + (uint32_t)4), c->r[0]);
 ST32((c->r[31] + (uint32_t)8), c->r[0]);
 ST32((c->r[31] + (uint32_t)12), c->r[0]);
 ST32((c->r[31] + (uint32_t)16), c->r[0]);
 h800155a8(c);
 c->r[0] = c->r[3]; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802635A4; }
 h8024b210(c);
 c->r[0] = c->r[3];
L_802635A4:
 ST32((c->r[31] + (uint32_t)4), c->r[0]);
 c->r[3] = c->r[31];
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80263630(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 ST32((c->r[3] + (uint32_t)8), c->r[4]);
 c->r[3] = c->r[31] + (uint32_t)20;
 ST32((c->r[31] + (uint32_t)16), c->r[6]);
 ST32((c->r[31] + (uint32_t)12), c->r[5]);
 h800a9714(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 c->r[4] = c->r[31] + (uint32_t)20;
 h8024b230(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80263678(HCtx* c) {
 c->r[0] = 0x0u;
 ST8((c->r[3] + (uint32_t)84), c->r[0]);
 return;
}
static void h80263684(HCtx* c) {
 { uint32_t ea = (c->r[3] + (uint32_t)80); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)88); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)92); STF32(ea, c->f[3].d); }
 return;
}
static void h80263694(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[0] = LD8((c->r[3] + (uint32_t)84));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_802636DC; }
 h80263a60(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802636CC; }
 c->r[0] = 0x0u;
 ST8((c->r[31] + (uint32_t)84), c->r[0]);
 goto L_802636DC;
L_802636CC:
 c->r[3] = c->r[31];
 h802636f4(c);
 c->r[3] = c->r[31];
 h80263828(c);
L_802636DC:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[3] = LD8((c->r[31] + (uint32_t)84));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h802636f4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 30, 0, 0); }
 ST32((c->r[1] + (uint32_t)28), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 h8024b914(c);
 c->r[4] = LD32((c->r[31] + (uint32_t)16));
 c->r[3] = c->r[31] + (uint32_t)20;
 h800a9740(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 c->r[0] = LD8((c->r[3] + (uint32_t)40));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_80263804; }
 c->r[4] = LD32((c->r[31] + (uint32_t)8));
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[31] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 3, 0, 0); }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)76); psq_load(c, ea, 3, 1, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
 { double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802637E8; }
 c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_802637AC; }
 c->f[31].u = c->f[4].u;
 goto L_802637D0;
L_802637AC:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_802637D0:
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
L_802637E8:
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 c->r[4] = c->r[1] + (uint32_t)8;
 { uint32_t ea = (c->r[31] + (uint32_t)92); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[5] = 0x7Au;
 { uint32_t ea = (c->r[31] + (uint32_t)88); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[3].d=0x0.0p+0; c->ps1[3]=c->f[3].d;
 h8024b6d4(c);
L_80263804:
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[30].u = LD64(ea); }
 c->r[0] = LD32((c->r[1] + (uint32_t)68));
 c->r[31] = LD32((c->r[1] + (uint32_t)28));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)64;
 return;
}
static void h80263828(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[4] = 0x803D0000u;
 c->r[5] = LD32((c->r[3] + (uint32_t)8));
 { uint32_t ea = (c->r[3] + (uint32_t)76); psq_load(c, ea, 3, 1, 0); }
 { uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)68); psq_load(c, ea, 7, 0, 0); }
 { double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 { uint32_t ea = c->r[5]; psq_load(c, ea, 6, 0, 0); }
 c->f[3].d=0x1.0000000000000p+5; c->ps1[3]=c->f[3].d;
 { double v0 = (double)(float)(c->f[7].d - c->f[6].d), v1 = (double)(float)(c->ps1[7] - c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1; }
 c->f[2].d=0x1.0000000000000p-23; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 4, 1, 0); }
 { double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v0 = (double)(float)(c->f[6].d * c->f[6].d), v1 = (double)(float)(c->ps1[6] * c->ps1[6]); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[10].d = v; c->ps1[10] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 6, 0, 0); }
 { double v0 = (double)(float)(fma(c->f[10].d, c->f[10].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[10], c->ps1[10], c->ps1[3])); c->f[7].d = v0; c->ps1[7] = v1; }
 { double v0 = (double)(float)(c->f[7].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[7].d = v0; c->ps1[7] = v1; }
 c->cr[0] = FCMP(c->f[7].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802638D0; }
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 c->cr[0] = FCMP(c->f[7].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80263894; }
 c->f[8].u = c->f[7].u;
 goto L_802638B8;
L_80263894:
 { double v = 1.0 / sqrt(c->f[7].d); c->f[6].d = v; }
 c->f[4].d=0x1.0000000000000p-1; c->ps1[4]=c->f[4].d;
 c->f[2].d=0x1.8000000000000p+1; c->ps1[2]=c->f[2].d;
 { double v = (double)(float)c->f[6].d; c->f[6].d = v; c->ps1[6] = v; }
 { double v = (double)(float)(c->f[6].d * c->f[6].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[6].d); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(-fma(c->f[7].d, c->f[3].d, -c->f[2].d)); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 c->f[8].u = c->f[2].u;
L_802638B8:
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d * c->f[8].d), v1 = (double)(float)(c->ps1[3] * c->f[8].d); c->f[3].d = v0; c->ps1[3] = v1; }
 { double v0 = (double)(float)(c->f[2].d * c->f[8].d), v1 = (double)(float)(c->ps1[2] * c->f[8].d); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 2, 1, 0); }
L_802638D0:
 c->r[5] = LD32((c->r[3] + (uint32_t)16));
 c->r[4] = 0x803D0000u;
 c->f[3].d=0x1.0000000000000p+5; c->ps1[3]=c->f[3].d;
 { uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[5] + (uint32_t)40); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); }
 c->f[2].d=0x1.0000000000000p-23; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 4, 0, 0); }
 { double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[6].d); }
 { double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(fma(c->f[6].d, c->f[6].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[6], c->ps1[6], c->ps1[4])); c->f[7].d = v0; c->ps1[7] = v1; }
 { double v0 = (double)(float)(c->f[7].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[7].d = v0; c->ps1[7] = v1; }
 c->cr[0] = FCMP(c->f[7].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8026396C; }
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 c->cr[0] = FCMP(c->f[7].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80263930; }
 c->f[9].u = c->f[7].u;
 goto L_80263954;
L_80263930:
 { double v = 1.0 / sqrt(c->f[7].d); c->f[6].d = v; }
 c->f[4].d=0x1.0000000000000p-1; c->ps1[4]=c->f[4].d;
 c->f[2].d=0x1.8000000000000p+1; c->ps1[2]=c->f[2].d;
 { double v = (double)(float)c->f[6].d; c->f[6].d = v; c->ps1[6] = v; }
 { double v = (double)(float)(c->f[6].d * c->f[6].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[6].d); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(-fma(c->f[7].d, c->f[3].d, -c->f[2].d)); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 c->f[9].u = c->f[2].u;
L_80263954:
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d * c->f[9].d), v1 = (double)(float)(c->ps1[3] * c->f[9].d); c->f[3].d = v0; c->ps1[3] = v1; }
 { double v0 = (double)(float)(c->f[2].d * c->f[9].d), v1 = (double)(float)(c->ps1[2] * c->f[9].d); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 2, 1, 0); }
L_8026396C:
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->r[4] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); }
 c->f[3].d=0x1.0000000000000p+5; c->ps1[3]=c->f[3].d;
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 4, 0, 0); }
 c->f[2].d=0x1.0000000000000p-23; c->ps1[2]=c->f[2].d;
 { double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v0 = (double)(float)(fma(c->f[1].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[1], c->ps1[4])); c->f[6].d = v0; c->ps1[6] = v1; }
 { double v0 = (double)(float)(c->f[6].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[6].d = v0; c->ps1[6] = v1; }
 c->cr[0] = FCMP(c->f[6].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802639F8; }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->cr[0] = FCMP(c->f[6].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_802639BC; }
 c->f[0].u = c->f[6].u;
 goto L_802639E0;
L_802639BC:
 { double v = 1.0 / sqrt(c->f[6].d); c->f[4].d = v; }
 c->f[3].d=0x1.0000000000000p-1; c->ps1[3]=c->f[3].d;
 c->f[1].d=0x1.8000000000000p+1; c->ps1[1]=c->f[1].d;
 { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(-fma(c->f[6].d, c->f[2].d, -c->f[1].d)); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].u = c->f[1].u;
L_802639E0:
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[0].d), v1 = (double)(float)(c->ps1[1] * c->f[0].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->f[0].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); }
L_802639F8:
 { uint32_t ea = (c->r[3] + (uint32_t)80); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[0].d * c->f[5].d), v1 = (double)(float)(c->ps1[0] * c->f[5].d); c->f[0].d = v0; c->ps1[0] = v1; }
 c->r[4] = LD32((c->r[3] + (uint32_t)12));
 { double v0 = (double)(float)(c->f[1].d * c->f[5].d), v1 = (double)(float)(c->ps1[1] * c->f[5].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); }
 c->r[4] = LD32((c->r[3] + (uint32_t)8));
 c->r[3] = LD32((c->r[3] + (uint32_t)12));
 { uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); }
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80263a60(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = 0x43300000u;
 c->r[6] = 0x0u;
 c->r[5] = LD32((c->r[3] + (uint32_t)8));
 c->r[4]=500;
 { uint32_t ea = (c->r[3] + (uint32_t)76); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
 { int64_t p = (int64_t)(int32_t)c->r[4] * (int32_t)c->r[4]; c->r[4] = (uint32_t)p; }
 { uint32_t ea = (c->r[3] + (uint32_t)68); psq_load(c, ea, 3, 0, 0); }
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = c->r[5]; psq_load(c, ea, 2, 0, 0); }
 ST32((c->r[1] + (uint32_t)24), c->r[0]);
 { double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
 c->r[0] = c->r[4] ^ 0x80000000u;
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[5].d = v0; c->ps1[5] = v1; }
 c->f[1].d=0x1.0000080000000p+52;
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[5])); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 2, 0, 0); }
 { double v0 = (double)(float)(c->f[3].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[3].d = v0; c->ps1[3] = v1; }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
 if ((!CRB(0))) { goto L_80263ACC; }
 c->r[6] = 0x1u;
L_80263ACC:
 c->r[3] = c->r[6];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80267908(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 c->r[0] = 0x0u;
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 ST16((c->r[3] + (uint32_t)12), c->r[0]);
 ST16((c->r[3] + (uint32_t)4), c->r[0]);
 c->r[3] = LD32((c->r[3] + (uint32_t)16));
 
 
 
 hVirtual<0x80267938>(c);
 c->r[3] = c->r[31];
 h80267a90(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80267958(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[30] = c->r[5];
 c->r[28] = c->r[3];
 c->r[29] = c->r[4];
 c->r[5] = c->r[1] + (uint32_t)8;
 
 
 
 hVirtual<0x80267984>(c);
 c->r[4] = c->r[1] + (uint32_t)8;
 c->r[3] = c->r[28] + (uint32_t)20;
 c->r[5] = c->r[4];
 h800aa0a0(c);
 c->r[31] = LD32((c->r[28] + (uint32_t)16));
 c->r[3] = c->r[31];
 h8026264c(c);
 c->r[6]=hp(RCMGetManager());
 c->r[5] = c->r[3] & 0xFFFFu;
 c->r[4] = LD32((c->r[31] + (uint32_t)4));
 c->r[3] = LD32((c->r[6] + (uint32_t)68));
 c->r[4] = LD16((c->r[4] + (uint32_t)38));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e874(c);
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[29];
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[4] = 0x1u;
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); }
 c->r[0] = (c->r[0] & 0x20) ? 0 : (c->r[4] << (c->r[0] & 31));
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); }
 { double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = c->r[30]; psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[30] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); }
 c->r[3] = LD16((c->r[28] + (uint32_t)12));
 c->r[0] = c->r[3] | c->r[0];
 ST16((c->r[28] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
static void h80267a24(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[0] = LDS16((c->r[3] + (uint32_t)6));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_80267A7C; }
 c->r[3] = LD16((c->r[30] + (uint32_t)12));
 c->r[0] = LD16((c->r[30] + (uint32_t)10));
 c->cr[0] = CMPU(c->r[3], c->r[0]);
 if ((!CRB(2))) { goto L_80267A7C; }
 c->r[31] = LD32((c->r[30] + (uint32_t)16));
 c->r[0] = 0x1u;
 ST8((c->r[31] + (uint32_t)16), c->r[0]);
 c->r[3] = c->r[31];
 h8026264c(c);
 ST16((c->r[31] + (uint32_t)8), c->r[3]);
 c->r[3] = c->r[30];
 h80267a90(c);
 c->r[0] = 0x0u;
 ST16((c->r[30] + (uint32_t)12), c->r[0]);
L_80267A7C:
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80267a90(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-128); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)132), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[29].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[28].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 28, 0, 0); }
 ST32((c->r[1] + (uint32_t)60), c->r[31]);
 c->r[31] = c->r[3];
 c->r[4] = c->r[1] + (uint32_t)8;
 c->r[3] = LD32((c->r[3] + (uint32_t)16));
 h80262714(c);
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->r[3] = c->r[1] + (uint32_t)20;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 c->r[4] = c->r[1] + (uint32_t)8;
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); }
 c->r[5] = c->r[1] + (uint32_t)32;
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); }
 h800aa504(c);
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_80267B78; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80267B3C; }
 c->f[29].u = c->f[4].u;
 goto L_80267B60;
L_80267B3C:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[29].u = c->f[0].u;
L_80267B60:
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); }
L_80267B78:
 c->r[3] = c->r[1] + (uint32_t)8;
 c->r[4] = c->r[1] + (uint32_t)32;
 c->r[5] = c->r[1] + (uint32_t)20;
 h800aa504(c);
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_80267C0C; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80267BD0; }
 c->f[31].u = c->f[4].u;
 goto L_80267BF4;
L_80267BD0:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_80267BF4:
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); }
L_80267C0C:
 { uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)36); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)52); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)24); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)56); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)28); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)44); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)60); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[29].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 28, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[28].u = LD64(ea); }
 c->r[0] = LD32((c->r[1] + (uint32_t)132));
 c->r[31] = LD32((c->r[1] + (uint32_t)60));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)128;
 return;
}
static void h80267c88(HCtx* c) {
 c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[4];
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 c->r[4] = 0x43300000u;
 { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
 ST32((c->r[1] + (uint32_t)16), c->r[4]);
 c->r[0] = LDS16((c->r[3] + (uint32_t)68));
 c->r[3] = LDS16((c->r[3] + (uint32_t)70));
 c->r[0] = c->r[0] ^ 0x80000000u;
 c->f[3].d=0x1.0000080000000p+52;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 c->r[3] = c->r[3] ^ 0x80000000u;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[1].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 { double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 ST32((c->r[1] + (uint32_t)12), c->r[3]);
 { uint32_t ea = c->r[5]; STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[2].u = LD64(ea); }
 { uint32_t ea = (c->r[5] + (uint32_t)4); STF32(ea, c->f[0].d); }
 { double v = (double)(float)(c->f[2].d - c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)8); STF32(ea, c->f[1].d); }
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80267ce8(HCtx* c) {
 c->r[0] = 0x10u;
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->f[3].d=0x1.0000080000000p+52;
 c->r[9] = 0x0u;
 c->r[4] = 0x0u;
 c->r[6] = 0x43300000u;
 c->ctr = c->r[0];
L_80267D04:
 c->r[0] = c->r[9] + (uint32_t)1;
 c->cr[0] = CMPS((int32_t)c->r[9], 1);
 { int32_t x = (int32_t)c->r[0]; c->r[0] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 { uint32_t x = c->r[0], y = 0; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[8] = r; c->xer_ca = (uint8_t)(t >> 32); }
 if ((!CRB(0))) { goto L_80267D20; }
 c->r[0] = 0x0u;
 goto L_80267D40;
L_80267D20:
 c->r[5] = ROTL(c->r[9], 1) & 0x1u;
 c->r[0] = c->r[9] & 0x1u;
 c->r[0] = c->r[0] ^ c->r[5];
 c->r[7] = c->r[8];
 { uint32_t x = ~c->r[5], y = c->r[0], r = y - c->r[5]; c->r[0] = r; } SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80267D3C; }
 { uint32_t x = c->r[8]; c->r[7] = (uint32_t)(-(int64_t)(int32_t)x); }
L_80267D3C:
 c->r[0] = c->r[7];
L_80267D40:
 c->r[5] = (uint32_t)((int32_t)c->r[0] * 300);
 { uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[7] = r; }
 ST32((c->r[1] + (uint32_t)8), c->r[6]);
 c->r[9] = c->r[9] + (uint32_t)1;
 c->r[4] = c->r[4] + (uint32_t)4;
 c->r[0] = (uint32_t)((int32_t)c->r[8] * -480);
 c->r[5] = c->r[5] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)24), c->r[6]);
 ST32((c->r[1] + (uint32_t)12), c->r[5]);
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[2].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[2].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[2].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[2].d);
 c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
 { uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[2].u); }
 c->r[5] = LD32((c->r[1] + (uint32_t)20));
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[0].u); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 ST16((c->r[7] + (uint32_t)68), c->r[5]);
 ST16((c->r[7] + (uint32_t)70), c->r[0]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_80267D04; }
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
static void h80267e5c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)84), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)52); ST32(ea + 0, c->r[25]); ST32(ea + 4, c->r[26]); ST32(ea + 8, c->r[27]); ST32(ea + 12, c->r[28]); ST32(ea + 16, c->r[29]); ST32(ea + 20, c->r[30]); ST32(ea + 24, c->r[31]); }
 c->r[28] = c->r[3];
 c->r[25] = 0x0u;
 c->r[27] = 0x0u;
 c->r[29] = 0x1u;
 goto L_80267EA8;
L_80267E80:
 c->r[3] = LD32((c->r[28] + (uint32_t)348));
 c->r[3] = LD32((c->r[3] + c->r[27]));
 h80267908(c);
 c->r[3] = LD32((c->r[28] + (uint32_t)348));
 c->r[3] = LD32((c->r[3] + c->r[27]));
 c->r[27] = c->r[27] + (uint32_t)4;
 c->r[3] = LD32((c->r[3] + (uint32_t)16));
 ST8((c->r[3] + (uint32_t)16), c->r[29]);
 ST16((c->r[3] + (uint32_t)8), c->r[25]);
 c->r[25] = c->r[25] + (uint32_t)1;
L_80267EA8:
 c->r[0] = LDS16((c->r[28] + (uint32_t)344));
 c->cr[0] = CMPS((int32_t)c->r[25], (int32_t)c->r[0]);
 if ((CRB(0))) {  goto L_80267E80; }
 c->r[31] = 0x0u;
 c->r[27] = 0x0u;
 goto L_80267FC0;
L_80267EC0:
 c->r[4] = LDS16((c->r[28] + (uint32_t)344));
 c->r[5] = c->r[1] + (uint32_t)20;
 c->r[3] = LD32((c->r[28] + (uint32_t)332));
 { int32_t x = (int32_t)c->r[31], y = (int32_t)c->r[4]; int bad = (y == 0) || (x == INT32_MIN && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 c->r[6] = LD32((c->r[28] + (uint32_t)348));
 c->r[29] = LD32((c->r[3] + c->r[27]));
 { int64_t p = (int64_t)(int32_t)c->r[0] * (int32_t)c->r[4]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[31], r = y - c->r[0]; c->r[0] = r; }
 c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 c->r[30] = LD32((c->r[6] + c->r[0]));
 ST32((c->r[29] + (uint32_t)344), c->r[30]);
 c->r[3] = c->r[30];
 c->r[0] = LDS16((c->r[30] + (uint32_t)4));
 ST8((c->r[29] + (uint32_t)336), c->r[0]);
 
 c->r[26] = LDS16((c->r[30] + (uint32_t)4));
 
 c->r[4] = c->r[26];
 
 hVirtual<0x80267f0c>(c);
 c->r[4] = c->r[1] + (uint32_t)20;
 c->r[3] = c->r[30] + (uint32_t)20;
 c->r[5] = c->r[4];
 h800aa0a0(c);
 c->r[25] = LD32((c->r[30] + (uint32_t)16));
 c->r[3] = c->r[25];
 h8026264c(c);
 c->r[6]=hp(RCMGetManager());
 c->r[5] = c->r[3] & 0xFFFFu;
 c->r[4] = LD32((c->r[25] + (uint32_t)4));
 c->r[3] = LD32((c->r[6] + (uint32_t)68));
 c->r[4] = LD16((c->r[4] + (uint32_t)38));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e874(c);
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[0] = 0x1u;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[0] = (c->r[26] & 0x20) ? 0 : (c->r[0] << (c->r[26] & 31));
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 c->r[31] = c->r[31] + (uint32_t)1;
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[27] = c->r[27] + (uint32_t)4;
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); }
 { double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->r[3] = LD16((c->r[30] + (uint32_t)12));
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
 c->r[0] = c->r[3] | c->r[0];
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 2, 0, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1; }
 ST16((c->r[30] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[29] + (uint32_t)348); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[29] + (uint32_t)352); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)356); STF32(ea, c->f[0].d); }
 c->r[3] = LDS16((c->r[30] + (uint32_t)4));
 c->r[0] = c->r[3] + (uint32_t)1;
 ST16((c->r[30] + (uint32_t)4), c->r[0]);
L_80267FC0:
 c->r[0] = LD16((c->r[28] + (uint32_t)336));
 c->cr[0] = CMPS((int32_t)c->r[31], (int32_t)c->r[0]);
 if ((CRB(0))) {  goto L_80267EC0; }
 { uint32_t ea = (c->r[1] + (uint32_t)52); c->r[25] = LD32(ea + 0); c->r[26] = LD32(ea + 4); c->r[27] = LD32(ea + 8); c->r[28] = LD32(ea + 12); c->r[29] = LD32(ea + 16); c->r[30] = LD32(ea + 20); c->r[31] = LD32(ea + 24); }
 c->r[0] = LD32((c->r[1] + (uint32_t)84));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)80;
 return;
}
static void h80268068(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)84), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST32(ea + 0, c->r[24]); ST32(ea + 4, c->r[25]); ST32(ea + 8, c->r[26]); ST32(ea + 12, c->r[27]); ST32(ea + 16, c->r[28]); ST32(ea + 20, c->r[29]); ST32(ea + 24, c->r[30]); ST32(ea + 28, c->r[31]); }
 c->r[27] = c->r[3];
 c->r[3] = LD32((c->r[3] + (uint32_t)232));
 c->r[0] = LDS16((c->r[3] + (uint32_t)50));
 ST16((c->r[27] + (uint32_t)344), c->r[0]);
 c->r[0] = LDS16((c->r[27] + (uint32_t)344));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(2))) { goto L_802680A4; }
 c->r[0] = 0x1u;
 ST16((c->r[27] + (uint32_t)344), c->r[0]);
L_802680A4:
 c->r[3] = LD32((c->r[27] + (uint32_t)232));
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)8), c->r[0]);
 c->r[0] = LDS16((c->r[3] + (uint32_t)52));
 c->f[2].d=0x1.0000080000000p+52;
 c->r[0] = c->r[0] ^ 0x80000000u;
 c->f[3].d=0x1.99999a0000000p-4; c->ps1[3]=c->f[3].d;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[31].d);
 if ((!CRB(2))) { goto L_802680E0; }
 c->f[31].d=0x1.0000000000000p+0; c->ps1[31]=c->f[31].d;
L_802680E0:
 c->r[3] = LDS16((c->r[3] + (uint32_t)54));
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 c->r[0] = c->r[3] ^ 0x80000000u;
 c->f[2].d=0x1.0000080000000p+52;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 c->f[3].d=0x1.99999a0000000p-4; c->ps1[3]=c->f[3].d;
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[1].u = LD64(ea); }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 if ((!CRB(2))) { goto L_80268118; }
 c->f[1].d=0x1.0000000000000p+0; c->ps1[1]=c->f[1].d;
L_80268118:
 c->r[5] = 0x0u;
 c->r[3] = 0x0u;
 goto L_80268138;
L_80268124:
 c->r[4] = LD32((c->r[27] + (uint32_t)332));
 c->r[5] = c->r[5] + (uint32_t)1;
 c->r[4] = LD32((c->r[4] + c->r[3]));
 c->r[3] = c->r[3] + (uint32_t)4;
 { uint32_t ea = (c->r[4] + (uint32_t)412); STF32(ea, c->f[1].d); }
L_80268138:
 c->r[0] = LD16((c->r[27] + (uint32_t)336));
 c->cr[0] = CMPS((int32_t)c->r[5], (int32_t)c->r[0]);
 if ((CRB(0))) {  goto L_80268124; }
 c->r[0] = LDS16((c->r[27] + (uint32_t)344));
 c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 h800156a8(c);
 ST32((c->r[27] + (uint32_t)348), c->r[3]);
 c->r[28] = 0x0u;
 c->r[26] = 0x0u;
 c->r[3] = LD16((c->r[27] + (uint32_t)336));
 c->r[0] = LDS16((c->r[27] + (uint32_t)344));
 { int32_t x = (int32_t)c->r[3], y = (int32_t)c->r[0]; int bad = (y == 0) || (x == INT32_MIN && y == -1); c->r[30] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
 { int64_t p = (int64_t)(int32_t)c->r[30] * (int32_t)c->r[0]; c->r[0] = (uint32_t)p; }
 { uint32_t x = ~c->r[0], y = c->r[3], r = y - c->r[0]; c->r[29] = r; }
 goto L_80268268;
L_80268174:
 c->r[0] = c->r[29] ^ c->r[28];
 c->r[3] = 0x84u;
 { int32_t x = (int32_t)c->r[0]; c->r[4] = (uint32_t)(x >> 1); c->xer_ca = (x < 0) && ((uint32_t)x & 0x1u) != 0; }
 c->r[0] = c->r[0] & c->r[29];
 { uint32_t x = ~c->r[0], y = c->r[4], r = y - c->r[0]; c->r[0] = r; }
 c->r[0] = ROTL(c->r[0], 1) & 0x1u;
 { uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[0] = r; }
 c->r[24] = c->r[0] & 0xFFu;
 h800155a8(c);
 c->r[31] = c->r[3]; SET_CR0(c->r[31]);
 if ((CRB(2))) { goto L_8026823C; }
 c->r[3] = 0x80360000u;
 c->r[25] = LD32((c->r[27] + (uint32_t)232));
 c->r[0]=0;
 c->r[5] = 0x0u;
 ST32(c->r[31], c->r[0]);
 c->r[0] = 0x0u;
 c->r[3] = 0x80030000u;
 c->r[6] = 0x4u;
 ST16((c->r[31] + (uint32_t)4), c->r[0]);
 c->r[4] = c->r[3] + (uint32_t)-21748;
 c->r[3] = c->r[31] + (uint32_t)68;
 c->r[7] = 0x10u;
 ST16((c->r[31] + (uint32_t)6), c->r[0]);
 h800ff21c(c);
 ST16((c->r[31] + (uint32_t)6), c->r[24]);
 c->r[3] = 0x14u;
 h800155a8(c);
 c->r[0] = c->r[3]; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802681F8; }
 c->r[4] = c->r[25];
 h80262608(c);
 c->r[0] = c->r[3];
L_802681F8:
 ST32((c->r[31] + (uint32_t)16), c->r[0]);
 c->r[0] = 0x0u;
 c->r[3] = c->r[31] + (uint32_t)20;
 ST16((c->r[31] + (uint32_t)12), c->r[0]);
 h800a9714(c);
 c->r[5] = 0x0u;
 c->r[3] = 0x1u;
 ST16((c->r[31] + (uint32_t)10), c->r[5]);
 goto L_80268230;
L_8026821C:
 c->r[4] = LD16((c->r[31] + (uint32_t)10));
 c->r[0] = (c->r[5] & 0x20) ? 0 : (c->r[3] << (c->r[5] & 31));
 c->r[5] = c->r[5] + (uint32_t)1;
 c->r[0] = c->r[4] | c->r[0];
 ST16((c->r[31] + (uint32_t)10), c->r[0]);
L_80268230:
 c->r[0] = LDS16((c->r[31] + (uint32_t)6));
 c->cr[0] = CMPS((int32_t)c->r[5], (int32_t)c->r[0]);
 if ((CRB(0))) {  goto L_8026821C; }
L_8026823C:
 c->r[3] = LD32((c->r[27] + (uint32_t)348));
 c->f[1].u = c->f[31].u;
 ST32((c->r[3] + c->r[26]), c->r[31]);
 c->r[3] = LD32((c->r[27] + (uint32_t)348));
 c->r[3] = LD32((c->r[3] + c->r[26]));
 
 
 
 hVirtual<0x8026825c>(c);
 c->r[28] = c->r[28] + (uint32_t)1;
 c->r[26] = c->r[26] + (uint32_t)4;
L_80268268:
 c->r[0] = LDS16((c->r[27] + (uint32_t)344));
 c->cr[0] = CMPS((int32_t)c->r[28], (int32_t)c->r[0]);
 if ((CRB(0))) {  goto L_80268174; }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->r[24] = LD32(ea + 0); c->r[25] = LD32(ea + 4); c->r[26] = LD32(ea + 8); c->r[27] = LD32(ea + 12); c->r[28] = LD32(ea + 16); c->r[29] = LD32(ea + 20); c->r[30] = LD32(ea + 24); c->r[31] = LD32(ea + 28); }
 c->r[0] = LD32((c->r[1] + (uint32_t)84));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)80;
 return;
}
static void h802684d0(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 c->r[0] = 0x0u;
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 ST16((c->r[3] + (uint32_t)360), c->r[0]);
 c->r[3] = c->r[31] + (uint32_t)364;
 ST16((c->r[31] + (uint32_t)362), c->r[0]);
 h800a9714(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)340));
 
 
 
 hVirtual<0x80268508>(c);
 c->f[2].d=0x1.47ae140000000p-6; c->ps1[2]=c->f[2].d;
 c->f[1].d=0x1.6000000000000p+3; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[31] + (uint32_t)412); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->f[3].u = c->f[2].u;
 c->r[3] = LD32((c->r[31] + (uint32_t)340));
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
 h80263684(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h8026853c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)100), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); }
 ST32((c->r[1] + (uint32_t)76), c->r[31]);
 c->r[31] = c->r[3];
 { uint32_t ea = (c->r[3] + (uint32_t)356); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
 h80268694(c);
 { uint32_t ea = (c->r[31] + (uint32_t)352); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)12); STF32(ea, c->f[31].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)340));
 h80263694(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_802685F8; }
 c->r[3] = LD32((c->r[31] + (uint32_t)344));
 c->r[5] = c->r[1] + (uint32_t)8;
 c->r[4] = LD8((c->r[31] + (uint32_t)336));
 h80267958(c);
 c->r[3] = c->r[1] + (uint32_t)8;
 c->r[4] = c->r[31] + (uint32_t)4;
 h800aa540(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)344));
 c->f[31].u = c->f[1].u;
 c->r[3] = LD32((c->r[3] + (uint32_t)16));
 h8026291c(c);
 c->f[0].d=0x1.8000000000000p+0; c->ps1[0]=c->f[0].d;
 c->r[0] = 0x1u;
 c->f[2].d=0x1.6000000000000p+3; c->ps1[2]=c->f[2].d;
 { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = LD32((c->r[31] + (uint32_t)340));
 { double v = (double)(float)(c->f[31].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)80); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)68); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)72); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)76); STF32(ea, c->f[0].d); }
 ST8((c->r[3] + (uint32_t)84), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)344));
 h80267a24(c);
L_802685F8:
 c->r[6]=hp(RCMGetManager());
 c->r[4] = c->r[31] + (uint32_t)4;
 c->r[5] = c->r[4];
 c->r[3] = c->r[1] + (uint32_t)20;
 c->r[6] = LD32((c->r[6] + (uint32_t)68));
 { uint32_t ea = (c->r[6] + (uint32_t)580); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[6] + (uint32_t)584); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[6] + (uint32_t)564); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[6] + (uint32_t)568); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[6] + (uint32_t)572); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { uint32_t ea = (c->r[6] + (uint32_t)552); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
 { uint32_t ea = (c->r[6] + (uint32_t)556); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
 { uint32_t ea = (c->r[6] + (uint32_t)560); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
 { uint32_t ea = (c->r[6] + (uint32_t)576); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } ST32(c->r[1]+0x20,0);ST32(c->r[1]+0x30,0);ST32(c->r[1]+0x40,0);
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[5].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[6].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[7].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[8].d); }
 h800aa0a0(c);
 c->r[3] = c->r[1] + (uint32_t)20;
 c->r[4] = c->r[31] + (uint32_t)364;
 c->r[5] = c->r[31] + (uint32_t)16;
 h800a9774(c);
 c->r[3] = LDS16((c->r[31] + (uint32_t)360));
 c->r[0] = LDS16((c->r[31] + (uint32_t)362));
 { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[0] = r; }
 ST16((c->r[31] + (uint32_t)360), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
 c->r[0] = LD32((c->r[1] + (uint32_t)100));
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
 c->r[31] = LD32((c->r[1] + (uint32_t)76));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)96;
 return;
}
static void h80268694(HCtx* c) {
 c->r[4]=32768;
 c->r[0] = LDS16((c->r[3] + (uint32_t)360));
 c->cr[0] = CMPS((int32_t)c->r[4], 0);
 if ((CRB(1))) { goto L_802686B4; }
 c->r[0] = 0x0u;
 goto L_802686CC;
 goto L_802686B4;
L_802686B0:
 { uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[0] = r; }
L_802686B4:
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(0))) {  goto L_802686B0; }
 goto L_802686C4;
L_802686C0:
 { uint32_t x = ~c->r[4], y = c->r[0], r = y - c->r[4]; c->r[0] = r; }
L_802686C4:
 c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[4]);
 if ((!CRB(0))) {  goto L_802686C0; }
L_802686CC:
 ST16((c->r[3] + (uint32_t)360), c->r[0]);
 c->r[4] = 0x803B0000u;
 c->r[4]=hp(&JMath::sincosTable_);
 c->r[0] = LDS16((c->r[3] + (uint32_t)360));
 c->f[1].d=0x1.9000000000000p+7; c->ps1[1]=c->f[1].d;
 c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
 { uint32_t ea = (c->r[4] + c->r[0]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
 return;
}
static void h80268824(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)84), c->r[0]);
 c->r[0] = 0x0u;
 { uint32_t ea = (c->r[1] + (uint32_t)72); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[31] = c->r[3];
 ST16((c->r[3] + (uint32_t)360), c->r[0]);
 c->r[3] = c->r[31] + (uint32_t)364;
 ST16((c->r[31] + (uint32_t)362), c->r[0]);
 h800a9714(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)340));
 
 
 
 hVirtual<0x8026885c>(c);
 c->f[2].d=0x1.47ae140000000p-6; c->ps1[2]=c->f[2].d;
 c->f[1].d=0x1.6000000000000p+3; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[31] + (uint32_t)412); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->f[3].u = c->f[2].u;
 c->r[3] = LD32((c->r[31] + (uint32_t)340));
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
 h80263684(c);
 c->r[4] = LD32((c->r[31] + (uint32_t)288));
 c->r[0] = 0x2u;
 c->r[3] = c->r[31];
 c->r[4] = LD32((c->r[4] + (uint32_t)4)); if(!c->r[4]) return;
 c->r[4] = LD32((c->r[4] + (uint32_t)24));
 c->r[30] = c->r[4] + (uint32_t)8;
 ST8((c->r[4] + (uint32_t)12), c->r[0]);
 h801f7e48(c);
 c->r[4] = c->r[3];
 c->r[3] = c->r[30];
 h80267730(c);
 c->r[0] = LDS16((c->r[30] + (uint32_t)8));
 c->r[4] = 0x43300000u;
 c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[3];
 c->r[5]=32768;
 c->r[3] = c->r[3] ^ 0x80000000u;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[3]);
 c->r[3] = c->r[5] ^ 0x80000000u;
 c->f[2].d=0x1.0000080000000p+52;
 ST32((c->r[1] + (uint32_t)16), c->r[4]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 ST32((c->r[1] + (uint32_t)24), c->r[4]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)12), c->r[3]);
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)8), c->r[4]);
 { double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)40), c->r[4]);
 ST32((c->r[1] + (uint32_t)48), c->r[4]);
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[0].u); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 ST16((c->r[31] + (uint32_t)360), c->r[0]);
 c->r[3]=32768;
 c->r[0] = LDS16((c->r[30] + (uint32_t)8));
 c->r[3] = c->r[3] ^ 0x80000000u;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)44), c->r[3]);
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)40); c->f[1].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
 { uint32_t ea = (c->r[1] + (uint32_t)56); ST64(ea, c->f[0].u); }
 c->r[0] = LD32((c->r[1] + (uint32_t)60));
 ST16((c->r[31] + (uint32_t)362), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)84));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)80;
 return;
}
#define HR(n) c->r[n]
#define HF(n) c->f[n].d
#define HPT(n,t) ((t*)HR(n))
#define HME(t) HPT(3,t)
#define HW(addr,body) static inline void h##addr(HCtx*c){body;}
HW(800155a8,HR(3)=hp(::operator new(HR(3))))
HW(80026ae0,HF(1)=JMath::atanTable_.atan2Radian(float(HF(1)),float(HF(2))))
HW(800a9714,PSMTXIdentity((MtxPtr)HR(3)))
HW(800a9774,PSMTXConcat((MtxPtr)HR(3),(MtxPtr)HR(4),(MtxPtr)HR(5)))
HW(800aa0a0,PSMTXMultVecSR((MtxPtr)HR(3),HPT(4,Vec),HPT(5,Vec)))
HW(800aa4a0,HF(1)=PSVECMag(HPT(3,Vec)))
HW(800aa504,PSVECCrossProduct(HPT(3,Vec),HPT(4,Vec),HPT(5,Vec)))
HW(800aa594,PSQUATMultiply(HPT(3,Quaternion),HPT(4,Quaternion),HPT(5,Quaternion)))
HW(800aa5f0,PSQUATScale(HPT(3,Quaternion),HPT(4,Quaternion),float(HF(1))))
HW(800aa60c,HF(1)=PSQUATDotProduct(HPT(3,Quaternion),HPT(4,Quaternion)))
HW(800ff554,HR(3)=HF(1)<0?0u:HF(1)>=4294967295.?0xffffffffu:uint32_t(HF(1)))
HW(8010b9ec,HF(1)=cos(HF(1)))
HW(8010bf54,HF(1)=sin(HF(1)))
HW(8017e848,HR(3)=hp(HME(CrsData)->getPathData(HR(4))))
HW(8017e874,HR(3)=hp(HME(CrsData)->getPointData(HR(4),HR(5))))
HW(800156a8,HR(3)=hp(::operator new[](HR(3))))
HW(800a9740,PSMTXCopy((MtxPtr)HR(3),(MtxPtr)HR(4)))
HW(800aa540,HF(1)=PSVECDistance(HPT(3,Vec),HPT(4,Vec)))
HW(800ff21c,(void)c) // only call 802681d4: 16 x 4-byte trivial objects, PAL 8002ab0c is blr
HW(801f7e48,HR(3)=hp(HME(GeographyObj)->getGeoRnd()))
HW(80267730,HR(3)=SiUtil::setRandomStartFrame(HME(J3DFrameCtrl),HPT(4,stRandom)))
template<unsigned PC> static inline void hVirtual(HCtx*c){
 if(PC==0x80267938)h8026262c(c);
 if(PC==0x80267984||PC==0x80267f0c)h80267c88(c);
 if(PC==0x8026825c)h80267ce8(c);
 if(PC==0x80268508||PC==0x8026885c)h80263678(c);
}
using FN=void(*)(HCtx*);static void run(FN F,void*p,uint32_t b=0,uint32_t d=0,uint32_t e=0){
 HCtx c{};alignas(8) unsigned char stk[1024];c.r[1]=hp(stk+sizeof(stk)-32);c.r[2]=0x803de3e0;c.r[13]=0x803db240;
 c.r[3]=hp((char*)p);c.r[4]=b;c.r[5]=d;c.r[6]=e;F(&c);
}
}
}
namespace {
typedef JGeometry::TVec3f DKVec;
static J3DAnmTransform* dkBirdBca;static J3DMtxCalc* dkBirdMx;
class DKBird final:public GeographyObj{
public:DKVec* origin;u8 index;void* flight;void* group;DKVec fpos;short phase,step;JGeometry::TPos3f flyMatrix;float speedScale;
 DKBird():GeographyObj(0x119d),origin(nullptr),index(0),flight(nullptr),group(nullptr),speedScale(1.f){
 clrObjFlagCheckItemHitting();clrAllCheckKartHitFlag();
 flight=new unsigned char[0x60]{};dk::run(dk::h80263558,flight);dk::run(dk::h80263630,flight,dk::hp(&fpos),dk::hp(&mVel),dk::hp(&flyMatrix));NewAnmCtrl();}
 ~DKBird()override{if(flight){::operator delete(((void**)flight)[1]);delete[] (unsigned char*)flight;}}
 const char*getBmdFileName()override{return "/Objects/bird1.bmd";}
 void loadAnimation()override{auto data=ObjUtility::getPtrCourseArc((char*)"/Objects/bird1.bca");
  dkBirdBca=nullptr;dkBirdMx=nullptr;if(data&&mModel.mModelData&&mModel.getModelData())J3DAnmObjTrans::setupTransAnmData(&dkBirdBca,&dkBirdMx,mModel.getModelData(),data);}
 void createModel(JKRSolidHeap*h,u32 f)override{mModel.createModel(h,f,0);if(dkBirdBca&&dkBirdMx){mAnmCtrl->InitRegistration(1,&mModel);mAnmCtrl->RegisterTrans(0,dkBirdBca,dkBirdMx);}}
 void reset()override{if(flight)dk::run(dk::h80268824,this);}
 void calc()override{if(group&&flight&&RCMGetManager()&&RCMGetCourse())dk::run(dk::h8026853c,this);}
};
class DKBirdGen final:public GeographyObj{
public:DKBird** members;u16 count;u32 kind;s16 groups;void** boxes;
 DKBirdGen(const CrsData::SObject&e):GeographyObj(e),members(nullptr),count(e.mParam1?u16(e.mParam1):1),kind(0x119d),groups(0),boxes(nullptr){
  if(!IsPathMove()||!GetGeoObjMgr()||e.mParam1<0||e.mParam2<0){count=0;return;}
  members=new DKBird*[count]();for(int i=0;i<count;i++){auto b=static_cast<DKBird*>(GetGeoObjMgr()->createSubObj(kind));if(!b){count=i;break;}members[i]=b;b->origin=&mPos;b->mPos=mPos;}
  if(count)dk::run(dk::h80268068,this);}
 ~DKBirdGen() override{if(boxes){for(int i=0;i<groups;i++)if(boxes[i]){::operator delete(((void**)boxes[i])[4]);::operator delete(boxes[i]);}::operator delete[](boxes);}delete[] members;}
 void reset()override{if(count&&groups>0&&RCMGetManager()&&RCMGetCourse()&&RCMGetCourse()->getCrsData())dk::run(dk::h80267e5c,this);}
 void calc()override{} // PAL TSmallAnimalGen::calc is blr; individual birds advance the grouped path.
};
static_assert(__builtin_offsetof(DKBird,origin)==0x14c&&__builtin_offsetof(DKBird,phase)==0x168&&__builtin_offsetof(DKBird,speedScale)==0x19c,"DK bird offsets");
static_assert(__builtin_offsetof(DKBirdGen,members)==0x14c&&__builtin_offsetof(DKBirdGen,boxes)==0x15c,"DK group offsets");
}
GeographyObj *ddNewRetailDKBirdGen(const CrsData::SObject&e){return new DKBirdGen(e);}
GeographyObj *ddNewRetailDKBird(){return new DKBird;}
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
namespace monte {
using HV=JGeometry::TVec3f;
struct HCtx { uint32_t r[32],lr,ctr;unsigned char cr[8];union {double d;uint64_t u;} f[32];double ps1[32];};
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

// Static native lift from the supplied PAL function listing (gen_heyho_core.py).
static inline void h800aa4a0(HCtx *c);
static inline void h800aa504(HCtx *c);
static void h80289190(HCtx *c);
static void h80289190(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-192); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)196), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[29].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[28].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 28, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[27].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 27, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[26].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 26, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[25].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 25, 0, 0); }
 ST32((c->r[1] + (uint32_t)76), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[31] + (uint32_t)352); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)360); psq_load(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 1, 1, 0); }
 c->f[3].d=0x0.0p+0; c->ps1[3]=c->f[3].d;
 { double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->f[2].d=0x1.0000000000000p+5; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 5, 0, 0); }
 c->f[1].d=0x1.0000000000000p-23; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[3].d); }
 { double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 4, 1, 0); }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
 { double v0 = (double)(float)(fma(c->f[7].d, c->f[7].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[7], c->ps1[7], c->ps1[2])); c->f[5].d = v0; c->ps1[5] = v1; }
 { double v0 = (double)(float)(c->f[5].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[5].d = v0; c->ps1[5] = v1; }
 c->cr[0] = FCMP(c->f[5].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_80289284; }
 c->cr[0] = FCMP(c->f[5].d, c->f[3].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80289248; }
 c->f[6].u = c->f[5].u;
 goto L_8028926C;
L_80289248:
 { double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v; }
 c->f[3].d=0x1.0000000000000p-1; c->ps1[3]=c->f[3].d;
 c->f[1].d=0x1.8000000000000p+1; c->ps1[1]=c->f[1].d;
 { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(-fma(c->f[5].d, c->f[2].d, -c->f[1].d)); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->f[6].u = c->f[1].u;
L_8028926C:
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[2].d * c->f[6].d), v1 = (double)(float)(c->ps1[2] * c->f[6].d); c->f[2].d = v0; c->ps1[2] = v1; }
 { double v0 = (double)(float)(c->f[1].d * c->f[6].d), v1 = (double)(float)(c->ps1[1] * c->f[6].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 1, 1, 0); }
L_80289284:
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 4, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[31] + (uint32_t)48); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)32); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
 { double v0 = (double)(float)(fma(c->f[0].d, c->f[0].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[0], c->ps1[4])); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[2].d); }
 { double v0 = (double)(float)(c->f[3].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[3].d = v0; c->ps1[3] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[6].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[5].d); }
 c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
 { uint32_t ea = (c->r[31] + (uint32_t)52); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)40); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); }
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80289308; }
 { uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[1].d); }
L_80289308:
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
 c->r[3] = c->r[1] + (uint32_t)8;
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = c->r[3]; psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); }
 h800aa4a0(c);
 c->f[4].d=0x1.eb851e0000000p-6; c->ps1[4]=c->f[4].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[4].d);
 if ((!CRB(1))) { goto L_802893C4; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[27].d, c->f[27].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[27], c->ps1[27], c->ps1[2])); c->f[5].d = v0; c->ps1[5] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[5].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[5].d = v0; c->ps1[5] = v1; }
 c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802893C4; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80289388; }
 goto L_802893A8;
L_80289388:
 { double v = 1.0 / sqrt(c->f[5].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[5].d = v; c->ps1[5] = v; }
L_802893A8:
 { double v = (double)(float)(c->f[5].d * c->f[4].d); c->f[31].d = v; c->ps1[31] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
L_802893C4:
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)60); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 2, 0, 0); }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[1].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1; }
 { double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_80289408; }
 c->f[30].d=0x1.8000000000000p+1; c->ps1[30]=c->f[30].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
L_80289408:
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 4, 0, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 { double v0 = (double)(float)(c->f[4].d + c->f[3].d), v1 = (double)(float)(c->ps1[4] + c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1; }
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 2, 1, 0); }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); }
 { double v0 = (double)(float)(fma(c->f[26].d, c->f[26].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[26], c->ps1[26], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802894A8; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028946C; }
 c->f[29].u = c->f[4].u;
 goto L_80289490;
L_8028946C:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[29].u = c->f[0].u;
L_80289490:
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); }
L_802894A8:
 c->r[3] = c->r[1] + (uint32_t)32;
 c->r[4] = c->r[1] + (uint32_t)20;
 c->r[5] = c->r[1] + (uint32_t)44;
 h800aa504(c);
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[25].d, c->f[25].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[25], c->ps1[25], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028953C; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80289500; }
 c->f[28].u = c->f[4].u;
 goto L_80289524;
L_80289500:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[28].u = c->f[0].u;
L_80289524:
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 0, 1, 0); }
L_8028953C:
 { uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)32); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)48); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)36); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)52); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)24); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)56); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)176); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)160); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)144); c->f[29].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 28, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)128); c->f[28].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 27, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)112); c->f[27].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 26, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); c->f[26].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 25, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[25].u = LD64(ea); }
 c->r[0] = LD32((c->r[1] + (uint32_t)196));
 c->r[31] = LD32((c->r[1] + (uint32_t)76));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)192;
 return;
}
#define HR(n) c->r[n]
#define HF(n) c->f[n].d
#define HPT(n,t) ((t*)HR(n))
#define HME(t) HPT(3,t)
#define HW(addr,body) static inline void h##addr(HCtx*c){body;}
HW(800aa4a0,HF(1)=PSVECMag(HPT(3,Vec)))
HW(800aa504,PSVECCrossProduct(HPT(3,Vec),HPT(4,Vec),HPT(5,Vec)))
using HFn=void(*)(HCtx*);static void run(HFn F,void*p){
 HCtx c{};alignas(8) unsigned char stk[1024]; c.r[1]=hp(stk+sizeof(stk)-32);c.r[2]=0x803de3e0;c.r[13]=0x803db240;c.r[3]=hp((char*)p);F(&c);}
}
}
#include "Shiraiwa/AnmPlayer.h"
#include "Shiraiwa/SiUtil.h"
#include "Kaneshige/LightMgr.h"
#include "Kaneshige/RaceDirector.h"
#include "Sato/StateObserver.h"
namespace {
struct CrowdProximity:public GeographyObj {
 float facingRadiusSq,kartDistSq;u8 counter;u32 flags;s16 target;JGeometry::TVec3f kartPos;
 CrowdProximity(const CrsData::SObject&e):GeographyObj(e),flags(1){}
 bool visible()const{
  static const u32 tags[]={0x66697273,0x7061726b,0x66726f6e,0x646f776e,0x66617272,0x6d6f6e74,0x6d617265,0x6974656d,0x746f7070,0x656e6464,0x6e657874};
  auto mgr=RCMGetManager();if(!mgr||!mgr->mRaceDirector)return true;u32 which=mgr->mRaceDirector->getDemoCameraTagName();
  for(int i=0;i<11;i++)if(which==tags[i])return !(mObjData->mParam3&(1<<i));return true;
 }
 void crowdStep(){auto mgr=RCMGetManager();if(!mgr)return;
  if(target!=-1){ObjUtility::getKartPos(target,&kartPos);if(counter==0){float dx=kartPos.x-mPos.x,dz=kartPos.z-mPos.z;kartDistSq=dx*dx+dz*dz;}
   if(++counter>30)counter=0;
   if(kartDistSq<facingRadiusSq)monte::run(monte::h80289190,this);else target=-1;
  }else if(flags&1)target=mgr->searchNRankKart(1);
  if(visible()){clrObjFlagHidding();showShadow();}else{setObjFlagHidding();hideAllShadow();}if(mShadowMdl)moveShadowModel();
 }
 void makeCrowdModel(JKRSolidHeap*h,u32 f){mModel.createModel(h,f,0x1000200);
  // setCurrentViewNo installs the scene light on slot 1 for reflective materials.
  if(auto mdl=mModel.getModel()) {
   auto md=mdl->getModelData();
   for(u16 j=0;j<md->getShapeNum();++j){
    auto shape=mdl->getShapePacket(j)->getShape();
    if(!shape||!shape->getMaterial())continue;
    auto tex=shape->getMaterial()->getTexMtx(1);if(!tex)continue;
    auto type=tex->getTexMtxInfo().mInfo&0x3f;
    if(type==5||type==11){mdl->newDifferedTexMtx(TEXDIFF_Material);break;}
   }
  }
 }
 void resetCrowd(){resetObject();clrObjFlagHidding();clrObjFlagCheckItemHitting();clrAllCheckKartHitFlag();
  if((flags&1)&&RCMGetManager()){target=RCMGetManager()->searchNRankKart(1);float r=mObjData->mParam2;if(r<=0)r=1000;facingRadiusSq=r*r;}else{target=-1;facingRadiusSq=0;}
  kartDistSq=99999997952.f;counter=0;if(mAnmCtrl)mAnmCtrl->Reset();
 }
 void setCurrentViewNo(u32 v) override{mModel.setCurrentViewNo(v);auto lm=LightMgr::getManager();if(lm)if(auto l=lm->searchLight(0x53434e30+v))if(auto m=l->getEffectMtx())mModel.setEffectMtx(m,1);}
};
// PAL 8028691c, 80286bc4 and 802874b0 use one repeating track per family.
// 80287758 keeps its own two-track player and takes clip and phase from the BOL.
struct AwardTrack { const char *file; J3DAnmTransform *anim; J3DMtxCalc *matrix; };
static AwardTrack awardTracks[]={
 {"/Objects/uklele_monte.bck",nullptr,nullptr},
 {"/Objects/mareW_a_dance.bck",nullptr,nullptr},
 {"/Objects/mareM_a.bck",nullptr,nullptr}
};
static TAnmInfo danceClips[]={
 {"/Objects/monF_a_dance.bck",nullptr,nullptr,2,0,0,0,0},
 {"/Objects/monF_a_fladance.bck",nullptr,nullptr,2,0,0,1,0}
};
class AwardPerformer final:public CrowdProximity {
 TAnmPlayer player;
 bool dances()const{return mKind==0xd56||mKind==0xd57;}
 AwardTrack &track()const{return awardTracks[mKind==0xd55?0:mKind==0xd5d?2:1];}
public:
 explicit AwardPerformer(const CrsData::SObject&e):CrowdProximity(e){
  NewAnmCtrl();
  if(dances())TAnmPlayer::resetAnimations(danceClips,2);
 }
 const char*getBmdFileName()override{
  switch(mKind){
   case 0xd55:return "/Objects/uklele_monte.bmd";
   case 0xd56:return "/Objects/monF_a.bmd";
   case 0xd57:return "/Objects/monF_b.bmd";
   case 0xd5a:return "/Objects/mareW_a.bmd";
   case 0xd5b:return "/Objects/mareW_b.bmd";
   case 0xd5c:return "/Objects/mareW_c.bmd";
   case 0xd5d:return "/Objects/mareM_a.bmd";
   default:return nullptr;
  }
 }
 const char*getShadowBmdFileName()override{return mKind>=0xd5a?"/Objects/mareL_a_sh.bmd":"/Objects/monL_a_sh.bmd";}
 void loadAnimation()override{
  auto d=mModel.mModelData?mModel.getModelData():nullptr;if(!d)return;
  if(dances()){
   if(ObjUtility::getPtrCourseArc((char*)danceClips[0].mBckName)&&ObjUtility::getPtrCourseArc((char*)danceClips[1].mBckName))
    TAnmPlayer::loadAnimations(danceClips,2,d,ResMgr::mcArcCourse);
  }else{
   auto &t=track();t.anim=nullptr;t.matrix=nullptr;
   if(auto raw=ObjUtility::getPtrCourseArc((char*)t.file))
    J3DAnmObjTrans::setupTransAnmData(&t.anim,&t.matrix,d,raw);
  }
  for(u16 i=0;i<d->getShapeNum();i++)if(auto s=d->getShapeNodePointer(i))s->setTexMtxLoadType(0x2000);
 }
 void createModel(JKRSolidHeap*h,u32 f)override{
  makeCrowdModel(h,f);
  if(!mAnmCtrl)return;
  if(dances()){
   auto a=danceClips;
   if(a[0].mTransAnm&&a[1].mTransAnm&&a[0].mCalcAnm&&a[1].mCalcAnm)
    TAnmPlayer::registAnimations(mAnmCtrl,&mModel,a,2);
  }else{
   auto &t=track();if(!t.anim||!t.matrix)return;
   mAnmCtrl->InitRegistration(1,&mModel);
   mAnmCtrl->RegisterTrans(0,t.anim,t.matrix);
   mAnmCtrl->getFrameCtrl(0)->setAttribute(2);
  }
 }
 void reset()override{
  resetCrowd();
  player.mAnmInfo=nullptr;
  if(!mAnmCtrl||!mAnmCtrl->IsAvailableTrans())return;
  u8 clip=0;
  if(dances()){
   player.init(mAnmCtrl,danceClips,2);
   clip=mObjData->mParam5==1?1:0;
   player._11=clip;player._10=1;player._e|=1;
   if(!mObjData->mParam6)return;
  }
  if(auto rng=getGeoRnd())SiUtil::setRandomStartFrame(mAnmCtrl->getFrameCtrl(clip),rng);
 }
 void calc()override{crowdStep();if(player.mAnmInfo)player.update();}
};
static TAnmInfo crowdClip[2][2]={
 {{"/Objects/monL_a_bye1.bck",nullptr,nullptr,2,10,0,1,0},{"/Objects/monL_a_clap1.bck",nullptr,nullptr,2,10,0,0,0}},
 {{"/Objects/mareL_a_bye1.bck",nullptr,nullptr,2,10,0,1,0},{"/Objects/mareL_a_clap1.bck",nullptr,nullptr,2,10,0,0,0}}
};
template<u32 Code> class RetailSpectator final:public CrowdProximity,public StateObserver {
 static constexpr int group=Code==0xd4f?1:0;
 static constexpr bool mare=group!=0;
 TAnmPlayer player;float clipRadiusSq;
 void requestClip(u16 n){setState(n);if(!mAnmCtrl||!mAnmCtrl->IsAvailableTrans()||mAnmCtrl->getNowTransNo()==n)return;
  player._11=n;player._10=1;player._e|=1;}
public:
 RetailSpectator(const CrsData::SObject&e):CrowdProximity(e){NewAnmCtrl();TAnmPlayer::resetAnimations(crowdClip[group],2);}
 const char*getBmdFileName()override{
  // PAL shares gesture clips by family. The BOL id selects the body only.
  if(mare)return mKind==0xd50?"/Objects/mareL_b.bmd":mKind==0xd51?"/Objects/mareL_c.bmd":"/Objects/mareL_a.bmd";
  if(Code==0xd52)return mKind==0xd58?"/Objects/monL_d.bmd":mKind==0xd59?"/Objects/monL_e.bmd":"/Objects/monL_a.bmd";
  return Code==0xd53?"/Objects/monL_b.bmd":"/Objects/monL_c.bmd";
 }
 const char*getShadowBmdFileName()override{return mare?"/Objects/mareL_a_sh.bmd":"/Objects/monL_a_sh.bmd";}
 void loadAnimation()override{auto d=mModel.mModelData?mModel.getModelData():nullptr;if(!d)return;
  auto a=crowdClip[group];if(ObjUtility::getPtrCourseArc((char*)a[0].mBckName)&&ObjUtility::getPtrCourseArc((char*)a[1].mBckName))TAnmPlayer::loadAnimations(a,2,d,ResMgr::mcArcCourse);
  for(u16 i=0;i<d->getShapeNum();i++)if(auto s=d->getShapeNodePointer(i))s->setTexMtxLoadType(0x2000);
 }
 void createModel(JKRSolidHeap*h,u32 f)override{makeCrowdModel(h,f);
  auto a=crowdClip[group];if(a[0].mTransAnm&&a[1].mTransAnm&&a[0].mCalcAnm&&a[1].mCalcAnm)TAnmPlayer::registAnimations(mAnmCtrl,&mModel,a,2);}
 void reset()override{resetCrowd();
  bool clip=mAnmCtrl&&mAnmCtrl->IsAvailableTrans();if(clip)player.init(mAnmCtrl,crowdClip[group],2);else player.mAnmInfo=nullptr;
  float r=mObjData->mParam1;if(r<=0)r=700;clipRadiusSq=r*r;
  if(clip)if(auto rng=getGeoRnd())SiUtil::setRandomStartFrame(mAnmCtrl->getFrameCtrl(0),rng);
  ResetState();
 }
 void calc()override{crowdStep();if(player.mAnmInfo)player.update();ExecuteState();}
 void InitExec()override{}
 void MoveExec()override{if(getState()==1&&kartDistSq>clipRadiusSq)requestClip(0);if(getState()==0&&kartDistSq<clipRadiusSq)requestClip(1);}

};
static_assert(__builtin_offsetof(CrowdProximity,target)==0x15c&&sizeof(CrowdProximity)==0x16c,"retail crowd layout");
}
GeographyObj* ddNewAwardPerformer(const CrsData::SObject&e){return new AwardPerformer(e);}
GeographyObj* ddNewRetailMareA(const CrsData::SObject&e){return new RetailSpectator<0xd4f>(e);}
GeographyObj* ddNewRetailMonteA(const CrsData::SObject&e){return new RetailSpectator<0xd52>(e);}
GeographyObj* ddNewRetailMonteB(const CrsData::SObject&e){return new RetailSpectator<0xd53>(e);}
GeographyObj* ddNewRetailMonteC(const CrsData::SObject&e){return new RetailSpectator<0xd54>(e);}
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
