extern "C" { extern unsigned ddDynamic183,ddCupLive212; }

#include "Shiraiwa/SiUtil.h"
#include "Shiraiwa/Objects/MapObjAward.h"
#include "Kaneshige/SimpleDrawer.h"
#include "Kaneshige/LightMgr.h"
#include "Kaneshige/KartChecker.h"
#include "Sato/JPEffectMgr.h"
#include "Sato/RivalKart.h"
#include "Sato/RivalSpeedCtrl.h"
#include "Sato/stMath.h"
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
namespace podium_lift {
using HV=JGeometry::TVec3f;
struct HCtx { uint32_t r[32],lr,ctr;unsigned char cr[8],xer_ca;union {double d;uint64_t u;} f[32];double ps1[32];};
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


static inline uint64_t FCTIWZ(double);
static float height=0;static float velocity[]={0,84,0},up[]={0,0,1};
static void f80289984(HCtx*);
static void f80289d18(HCtx*);
static void f80289d58(HCtx*);
static void f80289e04(HCtx*);
static void f80289ea8(HCtx*);
static void f80289ec8(HCtx*);
static void f8028a108(HCtx*);
static void f8028a124(HCtx*);
static void f8028a1dc(HCtx*);
static void f8028a4d4(HCtx*);
static void f8028a5d4(HCtx*);
static void f8028a740(HCtx*);
static void f8028a780(HCtx*);
static void f8028a7d0(HCtx*);
static void f8028a7f4(HCtx*);
static void f8028a90c(HCtx*);
static void f8028a9fc(HCtx*);
static void f8028aa20(HCtx*);
static void f8028b184(HCtx*);
static void f80026a1c(HCtx*);
static void f800a9714(HCtx*);
static void f800a9774(HCtx*);
static void f800aa504(HCtx*);
static void f801ec1cc(HCtx*);
static void f801f6fe4(HCtx*);
static void f801f7e48(HCtx*);
static void f80235e40(HCtx*);
static void f80235e54(HCtx*);
static void f802674c0(HCtx*);
static void f80289984(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)84), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 30, 0, 0); }
 ST32((c->r[1] + (uint32_t)44), c->r[31]);
 c->r[31] = c->r[3];
 f801f6fe4(c);
 c->r[3] = c->r[31] + (uint32_t)332;
 f80235e40(c);
 c->r[4] = LD32((c->r[31] + (uint32_t)236));
 c->r[3] = 0x0u;
 c->r[5] = 0xFFFFFFFFu;
 c->r[0] = 0x2u;
 c->r[6] = c->r[4] & 0xFFFFFFDFu;
 c->r[4] = c->r[3];
 ST32((c->r[31] + (uint32_t)236), c->r[6]);
 c->r[6] = LD32((c->r[31] + (uint32_t)236));
 c->r[6] = c->r[6] & 0xFFFFFFFDu;
 ST32((c->r[31] + (uint32_t)236), c->r[6]);
 ST32((c->r[31] + (uint32_t)240), c->r[5]);
 c->ctr = c->r[0];
L_802899E4:
 c->r[0] = c->r[3] + (uint32_t)384;
 c->r[3] = c->r[3] + (uint32_t)4;
 ST32((c->r[31] + c->r[0]), c->r[4]);
 c->ctr--; if ((c->ctr != 0)) {  goto L_802899E4; }
 { uint32_t ea = (c->r[31] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 
 { uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)48); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 c->f[1].d=0x1.0000000000000p+5;c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
 c->f[0].d=0x1.0000000000000p-23;c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[3].d); }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(fma(c->f[3].d, c->f[3].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[3], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_80289A8C; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80289A50; }
 c->f[31].u = c->f[4].u;
 goto L_80289A74;
L_80289A50:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1;c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1;c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_80289A74:
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
L_80289A8C:
 c->r[5] = LD32((c->r[31] + (uint32_t)232));
 c->r[3] = 0x43300000u;
 c->r[0]=60;
 c->r[4] = c->r[31] + (uint32_t)16;
 c->r[5] = LDS16((c->r[5] + (uint32_t)50));
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)24), c->r[3]);
 c->r[5] = c->r[5] ^ 0x80000000u;
 c->f[2].d=0x1.0000080000000p+52;
 ST32((c->r[1] + (uint32_t)28), c->r[5]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 3, 1, 0); }
 ST32((c->r[1] + (uint32_t)32), c->r[3]);
 c->r[3] = LD32((c->r[31] + (uint32_t)392));
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[30].d = v; c->ps1[30] = v; }
 { double v0 = (double)(float)(c->f[4].d * c->f[30].d), v1 = (double)(float)(c->ps1[4] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[3].d * c->f[30].d), v1 = (double)(float)(c->ps1[3] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[3] + (uint32_t)552); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)560); psq_store(c, ea, 0, 1, 0); }
 c->r[3] = LD32((c->r[31] + (uint32_t)392));
 f8028a5d4(c);
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[30].u = LD64(ea); }
 c->r[0] = LD32((c->r[1] + (uint32_t)84));
 c->r[31] = LD32((c->r[1] + (uint32_t)44));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)80;
 return;
}
static void f80289d18(HCtx* c) {
 c->r[0] = 0xFFFFFFFFu;
 ST32((c->r[3] + (uint32_t)240), c->r[0]);
 c->r[0] = LD32((c->r[3] + (uint32_t)236));
 c->r[0] = c->r[0] & 0xFFFFFFDFu;
 ST32((c->r[3] + (uint32_t)236), c->r[0]);
 c->r[4] = LD32((c->r[3] + (uint32_t)280));
 c->cr[0] = CMPU(c->r[4], 0x0u);
 if ((CRB(2))) { goto L_80289D44; }
 c->r[0] = LD8((c->r[4] + (uint32_t)140));
 c->r[0] = c->r[0] | 0xFu;
 ST8((c->r[4] + (uint32_t)140), c->r[0]);
L_80289D44:
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)64); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)68); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)72); STF32(ea, c->f[0].d); }
 return;
}
static void f80289d58(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); }
 ST32((c->r[1] + (uint32_t)28), c->r[31]);
 c->r[31] = c->r[3];
 c->r[0]=5;
 c->r[4] = LD32((c->r[3] + (uint32_t)340));
 c->r[3] = 0x43300000u;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)8), c->r[3]);
 c->f[1].d=0x1.0000000000000p+52;
 ST32((c->r[1] + (uint32_t)12), c->r[4]);
 c->f[3].d=0x1.0000080000000p+52;
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->f[2].d=0x0.0p+0;c->ps1[2]=c->f[2].d;
 ST32((c->r[1] + (uint32_t)16), c->r[3]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[3].d = v; c->ps1[3] = v; }
 f802674c0(c);
 c->f[2].d=0x1.47ae140000000p-7;c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p+0;c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[31].d = v; c->ps1[31] = v; }
 c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_80289DDC; }
 c->f[31].u = c->f[0].u;
 c->r[3] = c->r[31] + (uint32_t)332;
 c->r[4] = 0x1u;
 f80235e54(c);
L_80289DDC:
 { uint32_t ea = (c->r[31] + (uint32_t)64); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)72); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
 c->r[31] = LD32((c->r[1] + (uint32_t)28));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
static void f80289e04(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 { uint32_t ea = (c->r[3] + (uint32_t)432); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)436); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)48); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)420); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)424); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)428); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)52); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)408); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)412); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)416); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)40); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)396); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)400); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)404); STF32(ea, c->f[1].d); }
 f801f7e48(c);
 c->r[4] = 0x190000u;
 c->r[5] = LD32(c->r[3]);
 c->r[0] = c->r[4] + (uint32_t)26125;
 { int64_t p = (int64_t)(int32_t)c->r[5] * (int32_t)c->r[0]; c->r[4] = (uint32_t)p; }
 c->r[4] = c->r[4] + 0x3C6F0000u;
 c->r[0] = c->r[4] + (uint32_t)-3233;
 ST32(c->r[3], c->r[0]);
 c->r[0] = LD32(c->r[3]);
 ST16((c->r[31] + (uint32_t)440), c->r[0]);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void f80289ea8(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 f80289ec8(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void f80289ec8(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)84), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 30, 0, 0); }
 ST32((c->r[1] + (uint32_t)44), c->r[31]);
 c->r[0] = LDS16((c->r[3] + (uint32_t)440));
 c->r[31] = c->r[3];
 
 c->f[5].d=0x1.0624de0000000p-10;c->ps1[5]=c->f[5].d;
 c->r[4]=hp(&JMath::sincosTable_);
 c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
 { uint32_t ea = (c->r[31] + (uint32_t)432); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 
 { uint32_t ea = (c->r[4] + c->r[0]); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 c->f[3].d=0x1.0000000000000p+5;c->ps1[3]=c->f[3].d;
 { double v = (double)(float)(fma(c->f[5].d, c->f[4].d, c->f[2].d)); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)432); STF32(ea, c->f[2].d); }
 c->r[0] = LDS16((c->r[31] + (uint32_t)440));
 c->f[4].d=0x1.0624de0000000p-10;c->ps1[4]=c->f[4].d;
 c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
 { uint32_t ea = (c->r[31] + (uint32_t)436); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
 c->f[5].u = c->f[4].u ^ 0x8000000000000000ull;
 { uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)432); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
 { double v = (double)(float)(fma(c->f[5].d, c->f[4].d, c->f[2].d)); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)408); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)416); psq_load(c, ea, 5, 1, 0); }
 { double v0 = (double)(float)(c->f[4].d * c->f[6].d), v1 = (double)(float)(c->ps1[4] * c->f[6].d); c->f[4].d = v0; c->ps1[4] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)436); STF32(ea, c->f[2].d); }
 { double v0 = (double)(float)(c->f[5].d * c->f[6].d), v1 = (double)(float)(c->ps1[5] * c->f[6].d); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)436); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)420); psq_load(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)396); psq_load(c, ea, 8, 0, 0); }
 { double v0 = (double)(float)(c->f[5].d * c->f[7].d), v1 = (double)(float)(c->ps1[5] * c->f[7].d); c->f[6].d = v0; c->ps1[6] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)428); psq_load(c, ea, 5, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 4, 0, 0); }
 { double v0 = (double)(float)(c->f[5].d * c->f[7].d), v1 = (double)(float)(c->ps1[5] * c->f[7].d); c->f[5].d = v0; c->ps1[5] = v1; }
 { double v0 = (double)(float)(c->f[8].d + c->f[6].d), v1 = (double)(float)(c->ps1[8] + c->ps1[6]); c->f[7].d = v0; c->ps1[7] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 6, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 5, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)396); psq_store(c, ea, 7, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)404); psq_load(c, ea, 6, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[6].d + c->f[5].d), v1 = (double)(float)(c->ps1[6] + c->ps1[5]); c->f[5].d = v0; c->ps1[5] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)404); psq_store(c, ea, 5, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)396); psq_load(c, ea, 5, 0, 0); }
 { double v0 = (double)(float)(c->f[5].d + c->f[4].d), v1 = (double)(float)(c->ps1[5] + c->ps1[4]); c->f[4].d = v0; c->ps1[4] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)396); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)404); psq_load(c, ea, 4, 1, 0); }
 { double v0 = (double)(float)(c->f[4].d + c->f[2].d), v1 = (double)(float)(c->ps1[4] + c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)404); psq_store(c, ea, 2, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)396); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)404); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->f[2].d=0x1.0000000000000p-23;c->ps1[2]=c->f[2].d;
 { double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v0 = (double)(float)(fma(c->f[1].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1; }
 { double v0 = (double)(float)(c->f[5].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[5].d = v0; c->ps1[5] = v1; }
 c->cr[0] = FCMP(c->f[5].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028A020; }
 c->f[1].d=0x0.0p+0;c->ps1[1]=c->f[1].d;
 c->cr[0] = FCMP(c->f[5].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80289FE4; }
 c->f[0].u = c->f[5].u;
 goto L_8028A008;
L_80289FE4:
 { double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v; }
 c->f[3].d=0x1.0000000000000p-1;c->ps1[3]=c->f[3].d;
 c->f[1].d=0x1.8000000000000p+1;c->ps1[1]=c->f[1].d;
 { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(-fma(c->f[5].d, c->f[2].d, -c->f[1].d)); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].u = c->f[1].u;
L_8028A008:
 { uint32_t ea = (c->r[31] + (uint32_t)396); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)404); psq_load(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[0].d), v1 = (double)(float)(c->ps1[1] * c->f[0].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->f[0].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)396); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)404); psq_store(c, ea, 0, 1, 0); }
L_8028A020:
 c->r[3] = c->r[31] + (uint32_t)396;
 c->r[4] = c->r[31] + (uint32_t)420;
 c->r[5] = c->r[31] + (uint32_t)408;
 f800aa504(c);
 { uint32_t ea = (c->r[31] + (uint32_t)408); psq_load(c, ea, 2, 0, 0); }
 
 { uint32_t ea = (c->r[31] + (uint32_t)416); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5;c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23;c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028A0B4; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028A078; }
 c->f[31].u = c->f[4].u;
 goto L_8028A09C;
L_8028A078:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1;c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1;c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_8028A09C:
 { uint32_t ea = (c->r[31] + (uint32_t)408); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)416); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)408); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)416); psq_store(c, ea, 0, 1, 0); }
L_8028A0B4:
 c->r[3] = c->r[31] + (uint32_t)408;
 c->r[4] = c->r[31] + (uint32_t)396;
 c->r[5] = c->r[31] + (uint32_t)420;
 f800aa504(c);
 c->r[6] = LDS16((c->r[31] + (uint32_t)440));
 c->r[3] = c->r[31] + (uint32_t)16;
 c->r[4] = c->r[31] + (uint32_t)420;
 c->r[5] = c->r[31] + (uint32_t)408;
 c->r[0] = c->r[6] + (uint32_t)256;
 c->r[6] = c->r[31] + (uint32_t)396;
 ST16((c->r[31] + (uint32_t)440), c->r[0]);
 f801ec1cc(c);
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[30].u = LD64(ea); }
 c->r[0] = LD32((c->r[1] + (uint32_t)84));
 c->r[31] = LD32((c->r[1] + (uint32_t)44));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)80;
 return;
}
static void f8028a108(HCtx* c) {
 c->f[0].d=0x1.0000000000000p+0;c->ps1[0]=c->f[0].d;
 c->r[0] = 0x0u;
 { uint32_t ea = (c->r[3] + (uint32_t)64); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)68); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)72); STF32(ea, c->f[0].d); }
 ST32((c->r[3] + (uint32_t)240), c->r[0]);
 return;
}
static void f8028a124(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); }
 ST32((c->r[1] + (uint32_t)28), c->r[31]);
 c->r[31] = c->r[3];
 c->r[0]=5;
 c->r[4] = LD32((c->r[3] + (uint32_t)340));
 c->r[3] = 0x43300000u;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)8), c->r[3]);
 c->f[1].d=0x1.0000000000000p+52;
 ST32((c->r[1] + (uint32_t)12), c->r[4]);
 c->f[3].d=0x1.0000080000000p+52;
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->f[2].d=0x0.0p+0;c->ps1[2]=c->f[2].d;
 ST32((c->r[1] + (uint32_t)16), c->r[3]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[3].d = v; c->ps1[3] = v; }
 f802674c0(c);
 c->f[2].d=0x1.0000000000000p+0;c->ps1[2]=c->f[2].d;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[31].d = v; c->ps1[31] = v; }
 c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028A1B4; }
 c->r[0] = LD32((c->r[31] + (uint32_t)236));
 c->f[31].u = c->f[2].u;
 c->r[3] = c->r[31] + (uint32_t)332;
 c->r[4] = 0x3u;
 c->r[0] = c->r[0] | 0x20u;
 ST32((c->r[31] + (uint32_t)236), c->r[0]);
 f80235e54(c);
L_8028A1B4:
 { uint32_t ea = (c->r[31] + (uint32_t)64); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)72); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
 c->r[31] = LD32((c->r[1] + (uint32_t)28));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
static void f8028a1dc(HCtx* c) {
 c->r[4] = LD32((c->r[3] + (uint32_t)280));
 c->cr[0] = CMPU(c->r[4], 0x0u);
 if ((CRB(2))) { goto L_8028A1F4; }
 c->r[0] = LD8((c->r[4] + (uint32_t)140));
 c->r[0] = c->r[0] & 0xF0u;
 ST8((c->r[4] + (uint32_t)140), c->r[0]);
L_8028A1F4:
 c->r[0] = LD32((c->r[3] + (uint32_t)236));
 c->r[0] = c->r[0] | 0x20u;
 ST32((c->r[3] + (uint32_t)236), c->r[0]);
 return;
}
static void f8028a4d4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 f801f6fe4(c);
 c->r[3] = 0x0u;
 c->r[0] = 0x1u;
 ST32((c->r[31] + (uint32_t)240), c->r[3]);
 c->r[3] = c->r[31] + (uint32_t)364;
 c->r[4] = LD32((c->r[31] + (uint32_t)236));
 c->r[4] = c->r[4] & 0xFFFFFFFDu;
 ST32((c->r[31] + (uint32_t)236), c->r[4]);
 c->r[4] = LD32((c->r[31] + (uint32_t)236));
 c->r[4] = c->r[4] | 0x20u;
 ST32((c->r[31] + (uint32_t)236), c->r[4]);
 ST8((c->r[31] + (uint32_t)564), c->r[0]);
 f80235e40(c);
 c->r[3] = c->r[31] + (uint32_t)488;
 f800a9714(c);
 c->r[0] = 0x0u;
 c->f[1].d=0x0.0p+0;c->ps1[1]=c->f[1].d;
 ST16((c->r[31] + (uint32_t)548), c->r[0]);
 { uint32_t ea = (c->r[31] + (uint32_t)560); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)556); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)552); STF32(ea, c->f[1].d); }
 c->f[0].d=height;c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(2))) { goto L_8028A554; }
 c->r[3] = c->r[31];
 f8028a740(c);
 height=c->f[1].d;
L_8028A554:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void f8028a5d4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)100), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); }
 ST32((c->r[1] + (uint32_t)60), c->r[31]);
 { uint32_t ea = (c->r[4] + (uint32_t)32); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 c->r[31] = c->r[3];
 { uint32_t ea = (c->r[4] + (uint32_t)16); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 c->r[3] = c->r[1] + (uint32_t)20;
 { uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->r[5] = c->r[1] + (uint32_t)32;
 { uint32_t ea = (c->r[4] + (uint32_t)36); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)20); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)40); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)24); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[4] = c->r[1] + (uint32_t)8;
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[6].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[5].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[8].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[7].d); }
 f800aa504(c);
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
 
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5;c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23;c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028A6D4; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028A698; }
 c->f[31].u = c->f[4].u;
 goto L_8028A6BC;
L_8028A698:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1;c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1;c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_8028A6BC:
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); }
L_8028A6D4:
 { uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)488); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)504); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)520); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)492); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)508); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)524); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)496); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)512); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)528); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[30].u = LD64(ea); }
 c->r[0] = LD32((c->r[1] + (uint32_t)100));
 c->r[31] = LD32((c->r[1] + (uint32_t)60));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)96;
 return;
}
static void f8028a740(HCtx* c) {
 c->r[3]=60;
 
 c->r[4]=hp(velocity);
 c->f[1].d=0x0.0p+0;c->ps1[1]=c->f[1].d;
 { uint64_t t = (uint64_t)c->r[3] + (uint32_t)1; c->r[3] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); } SET_CR0(c->r[3]);
 { uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 c->f[0].d=0x1.fff2e40000000p-1;c->ps1[0]=c->f[0].d;
 c->f[2].d=0x1.99999a0000000p-1;c->ps1[2]=c->f[2].d;
 c->r[0] = c->r[3] + (uint32_t)1;
 c->ctr = c->r[0];
 if ((CRB(0))) return;
L_8028A76C:
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[1].d + c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 c->ctr--; if ((c->ctr != 0)) {  goto L_8028A76C; }
 return;
}
static void f8028a780(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[31] = c->r[4];
 c->r[4] = 0x1u;
 c->r[3] = c->r[30] + (uint32_t)364;
 f80235e54(c);
 { uint32_t ea = c->r[31]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)4); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)8); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void f8028a7d0(HCtx* c) {
 c->r[4] = 0x0u;
 c->r[0] = 0x1u;
 ST32((c->r[3] + (uint32_t)240), c->r[4]);
 c->r[4] = LD32((c->r[3] + (uint32_t)236));
 c->r[4] = c->r[4] & 0xFFFFFFFDu;
 ST32((c->r[3] + (uint32_t)236), c->r[4]);
 ST8((c->r[3] + (uint32_t)564), c->r[0]);
 return;
}
static void f8028a7f4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 
 c->r[6] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 c->r[8]=hp(velocity);
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->r[5] = 0x10000u;
 c->r[4] = 0x20000u;
 c->r[7] = 0x0u;
 { uint32_t ea = (c->r[3] + (uint32_t)64); STF32(ea, c->f[0].d); }
 c->r[0] = c->r[5] + (uint32_t)-32768;
 c->f[2].d=0x1.0000080000000p+52;
 c->r[4] = c->r[4] + (uint32_t)68;
 { uint32_t ea = (c->r[3] + (uint32_t)68); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)72); STF32(ea, c->f[0].d); }
 { uint32_t ea = c->r[8]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)8), c->r[6]);
 { uint32_t ea = (c->r[3] + (uint32_t)76); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[8] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)80); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[8] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)84); STF32(ea, c->f[0].d); }
 ST8((c->r[3] + (uint32_t)564), c->r[7]);
 { uint32_t ea = (c->r[3] + (uint32_t)48); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)32); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)476); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)480); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)484); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)52); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)464); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)468); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)472); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)40); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)452); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)456); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)460); STF32(ea, c->f[1].d); }
 c->f[0].d=0x1.99999a0000000p-2;c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)536); STF32(ea, c->f[0].d); }
 c->r[5] = LD8((c->r[3] + (uint32_t)448));
 c->f[0].d=0x1.99999a0000000p-2;c->ps1[0]=c->f[0].d;
 c->r[5] = (uint32_t)(int32_t)(int8_t)c->r[5];
 c->r[5] = c->r[5] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)12), c->r[5]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)540); STF32(ea, c->f[0].d); }
 c->r[5] = LD8((c->r[3] + (uint32_t)448));
 c->r[6] = (uint32_t)(int32_t)(int8_t)c->r[5];
 { uint32_t x = c->r[6]; c->r[5] = (uint32_t)(-(int64_t)(int32_t)x); }
 c->r[5] = c->r[5] & ~c->r[6];
 { int32_t x = (int32_t)c->r[5]; c->r[5] = (uint32_t)(x >> 31); c->xer_ca = (x < 0) && ((uint32_t)x & 0x7FFFFFFFu) != 0; }
 c->r[0] = c->r[0] & ~c->r[5];
 ST16((c->r[3] + (uint32_t)544), c->r[0]);
 ST16((c->r[3] + (uint32_t)546), c->r[7]);
 c->r[3] = LD32((c->r[3] + (uint32_t)324));
 
 
 
 if(auto a=(GameAudio::ObjectSoundMgr*)c->r[3])a->setSe(c->r[4]);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void f8028a90c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->f[0].d=0x1.fff2e40000000p-1;c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[31] + (uint32_t)76); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)84); psq_load(c, ea, 3, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[0].d), v1 = (double)(float)(c->ps1[1] * c->f[0].d); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+0;c->ps1[1]=c->f[1].d;
 { double v0 = (double)(float)(c->f[3].d * c->f[0].d), v1 = (double)(float)(c->ps1[3] * c->f[0].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)76); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)84); psq_store(c, ea, 0, 1, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)80); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[0].d=0x1.99999a0000000p-1;c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)80); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)76); psq_load(c, ea, 0, 0, 0); }
 { double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 2, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)84); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_store(c, ea, 0, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)552); psq_load(c, ea, 0, 0, 0); }
 { double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 2, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)560); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_store(c, ea, 0, 1, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)68); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
 if ((!CRB(0))) { goto L_8028A9BC; }
 c->f[0].d=0x1.99999a0000000p-5;c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 if ((!CRB(1))) { goto L_8028A9B0; }
 c->f[0].u = c->f[1].u;
L_8028A9B0:
 { uint32_t ea = (c->r[31] + (uint32_t)64); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)72); STF32(ea, c->f[0].d); }
L_8028A9BC:
 c->r[3] = c->r[31];
 c->r[4] = 0x0u;
 f8028aa20(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)372));
 c->r[0]=60;
 c->cr[0] = CMPU(c->r[3], c->r[0]);
 if ((!CRB(1))) { goto L_8028A9E4; }
 c->r[3] = c->r[31] + (uint32_t)364;
 c->r[4] = 0x2u;
 f80235e54(c);
L_8028A9E4:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void f8028a9fc(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[4] = 0x1u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 f8028aa20(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void f8028aa20(HCtx* c) {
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
 { uint32_t ea = (c->r[1] + (uint32_t)164); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); }
 c->r[0] = c->r[4] & 0xFFu; SET_CR0(c->r[0]);
 c->r[30] = c->r[4];
 c->r[29] = c->r[3];
 if ((CRB(2))) { goto L_8028AA78; }
 c->f[6].d=0x1.eb851e0000000p-6;c->ps1[6]=c->f[6].d;
 goto L_8028AA80;
L_8028AA78:
 { uint32_t ea = (c->r[29] + (uint32_t)540); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[6].u = c->f[2].u & 0x7FFFFFFFFFFFFFFFull;
L_8028AA80:
 c->r[0] = LDS16((c->r[29] + (uint32_t)544));
 
 c->f[2].d=0x1.0624de0000000p-9;c->ps1[2]=c->f[2].d;
 c->r[3]=hp(&JMath::sincosTable_);
 c->r[31] = c->r[3] + (uint32_t)4;
 c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
 c->f[2].u = c->f[2].u ^ 0x8000000000000000ull;
 { uint32_t ea = (c->r[31] + c->r[0]); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[29] + (uint32_t)540); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[29] + (uint32_t)540); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)540); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 c->f[2].u = c->f[3].u & 0x7FFFFFFFFFFFFFFFull;
 c->cr[0] = FCMP(c->f[2].d, c->f[6].d);
 if ((!CRB(1))) { goto L_8028AB18; }
 c->f[2].d=0x0.0p+0;c->ps1[2]=c->f[2].d;
 c->f[4].d=0x1.89374c0000000p-9;c->ps1[4]=c->f[4].d;
 c->cr[0] = FCMP(c->f[3].d, c->f[2].d);
 if ((!CRB(0))) { goto L_8028AAD8; }
 c->f[3].d=-0x1.0000000000000p+0;c->ps1[3]=c->f[3].d;
 goto L_8028AADC;
L_8028AAD8:
 c->f[3].d=0x1.0000000000000p+0;c->ps1[3]=c->f[3].d;
L_8028AADC:
 { uint32_t ea = (c->r[29] + (uint32_t)540); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[3].d, -c->f[2].d)); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[29] + (uint32_t)540); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)540); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 c->f[2].u = c->f[3].u & 0x7FFFFFFFFFFFFFFFull;
 c->cr[0] = FCMP(c->f[2].d, c->f[6].d);
 if ((!CRB(0))) { goto L_8028AB18; }
 c->f[2].d=0x0.0p+0;c->ps1[2]=c->f[2].d;
 c->cr[0] = FCMP(c->f[3].d, c->f[2].d);
 if ((!CRB(0))) { goto L_8028AB0C; }
 c->f[2].d=-0x1.0000000000000p+0;c->ps1[2]=c->f[2].d;
 goto L_8028AB10;
L_8028AB0C:
 c->f[2].d=0x1.0000000000000p+0;c->ps1[2]=c->f[2].d;
L_8028AB10:
 { double v = (double)(float)(c->f[6].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[29] + (uint32_t)540); STF32(ea, c->f[2].d); }
L_8028AB18:
 { uint32_t ea = (c->r[29] + (uint32_t)540); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 
 { uint32_t ea = (c->r[29] + (uint32_t)476); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)484); psq_load(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d * c->f[5].d), v1 = (double)(float)(c->ps1[3] * c->f[5].d); c->f[4].d = v0; c->ps1[4] = v1; }
 { uint32_t ea = (c->r[29] + (uint32_t)452); psq_load(c, ea, 6, 0, 0); }
 { double v0 = (double)(float)(c->f[2].d * c->f[5].d), v1 = (double)(float)(c->ps1[2] * c->f[5].d); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[3].d=0x1.0000000000000p+5;c->ps1[3]=c->f[3].d;
 { double v0 = (double)(float)(c->f[6].d + c->f[4].d), v1 = (double)(float)(c->ps1[6] + c->ps1[4]); c->f[5].d = v0; c->ps1[5] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 2, 1, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)452); psq_store(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)460); psq_load(c, ea, 4, 1, 0); }
 { double v0 = (double)(float)(c->f[4].d + c->f[2].d), v1 = (double)(float)(c->ps1[4] + c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[29] + (uint32_t)460); psq_store(c, ea, 2, 1, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)452); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)460); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->f[2].d=0x1.0000000000000p-23;c->ps1[2]=c->f[2].d;
 { double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v0 = (double)(float)(fma(c->f[1].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1; }
 { double v0 = (double)(float)(c->f[5].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[5].d = v0; c->ps1[5] = v1; }
 c->cr[0] = FCMP(c->f[5].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028ABD0; }
 c->f[1].d=0x0.0p+0;c->ps1[1]=c->f[1].d;
 c->cr[0] = FCMP(c->f[5].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028AB94; }
 c->f[0].u = c->f[5].u;
 goto L_8028ABB8;
L_8028AB94:
 { double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v; }
 c->f[3].d=0x1.0000000000000p-1;c->ps1[3]=c->f[3].d;
 c->f[1].d=0x1.8000000000000p+1;c->ps1[1]=c->f[1].d;
 { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(-fma(c->f[5].d, c->f[2].d, -c->f[1].d)); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].u = c->f[1].u;
L_8028ABB8:
 { uint32_t ea = (c->r[29] + (uint32_t)452); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)460); psq_load(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[0].d), v1 = (double)(float)(c->ps1[1] * c->f[0].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->f[0].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[29] + (uint32_t)452); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)460); psq_store(c, ea, 0, 1, 0); }
L_8028ABD0:
 c->r[3] = c->r[29] + (uint32_t)452;
 c->r[4] = c->r[29] + (uint32_t)476;
 c->r[5] = c->r[29] + (uint32_t)464;
 f800aa504(c);
 { uint32_t ea = (c->r[29] + (uint32_t)464); psq_load(c, ea, 2, 0, 0); }
 
 { uint32_t ea = (c->r[29] + (uint32_t)472); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5;c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23;c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028AC64; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028AC28; }
 c->f[31].u = c->f[4].u;
 goto L_8028AC4C;
L_8028AC28:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1;c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1;c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_8028AC4C:
 { uint32_t ea = (c->r[29] + (uint32_t)464); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)472); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[29] + (uint32_t)464); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)472); psq_store(c, ea, 0, 1, 0); }
L_8028AC64:
 c->r[3] = c->r[29] + (uint32_t)464;
 c->r[4] = c->r[29] + (uint32_t)452;
 c->r[5] = c->r[29] + (uint32_t)476;
 f800aa504(c);
 { uint32_t ea = (c->r[29] + (uint32_t)476); psq_load(c, ea, 2, 0, 0); }
 
 { uint32_t ea = (c->r[29] + (uint32_t)484); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5;c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23;c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[27].d, c->f[27].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[27], c->ps1[27], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028ACF8; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028ACBC; }
 c->f[30].u = c->f[4].u;
 goto L_8028ACE0;
L_8028ACBC:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1;c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1;c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[30].u = c->f[0].u;
L_8028ACE0:
 { uint32_t ea = (c->r[29] + (uint32_t)476); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)484); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[29] + (uint32_t)476); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[29] + (uint32_t)484); psq_store(c, ea, 0, 1, 0); }
L_8028ACF8:
 c->r[3] = c->r[1] + (uint32_t)92;
 f800a9714(c);
 { uint32_t ea = (c->r[29] + (uint32_t)476); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = c->r[1] + (uint32_t)44;
 { uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)480); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)108); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)484); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)124); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)464); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)96); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)468); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)472); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)128); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)452); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)100); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)456); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)116); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)460); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)132); STF32(ea, c->f[0].d); }
 f800a9714(c);
 c->r[0]=1;
 c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0]; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_8028AD7C; }
 c->f[1].d=0x0.0p+0;c->ps1[1]=c->f[1].d;
 
 c->r[0] = 0x1u;
 c->f[0].d=0x1.0000000000000p+0;c->ps1[0]=c->f[0].d;
 c->r[3]=hp(up);
 { uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[0].d); }
 
L_8028AD7C:
 c->r[0] = c->r[30] & 0xFFu; SET_CR0(c->r[0]);
 c->r[4]=16384;
 if ((CRB(2))) { goto L_8028AD8C; }
 c->r[4]=3276;
L_8028AD8C:
 c->r[3] = LDS16((c->r[29] + (uint32_t)548));
 c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[4];
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((!CRB(1))) { goto L_8028ADA8; }
 c->r[0]=30;
 { uint32_t x = ~c->r[0], y = c->r[3], r = y - c->r[0]; c->r[0] = r; }
 ST16((c->r[29] + (uint32_t)548), c->r[0]);
L_8028ADA8:
 c->r[3] = LDS16((c->r[29] + (uint32_t)548));
 c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[4];
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((!CRB(0))) { goto L_8028ADBC; }
 ST16((c->r[29] + (uint32_t)548), c->r[4]);
L_8028ADBC:
 c->r[3] = LDS16((c->r[29] + (uint32_t)548));
 c->r[4] = 0x43300000u;
 c->r[0] = LDS16((c->r[29] + (uint32_t)546));
 
 c->r[3] = c->r[3] ^ 0x80000000u;
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 ST32((c->r[1] + (uint32_t)148), c->r[3]);
 c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
 c->r[6]=hp(&JMath::sincosTable_);
 c->f[3].d=0x1.0000080000000p+52;
 ST32((c->r[1] + (uint32_t)144), c->r[4]);
 
 c->r[4]=hp(up);
 { uint32_t ea = (c->r[31] + c->r[0]); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)144); c->f[2].u = LD64(ea); }
 c->r[3] = c->r[1] + (uint32_t)8;
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); }
 c->r[5] = c->r[1] + (uint32_t)20;
 { double v = (double)(float)(c->f[2].d - c->f[3].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
 { uint32_t ea = (c->r[1] + (uint32_t)152); ST64(ea, c->f[0].u); }
 c->r[0] = LD32((c->r[1] + (uint32_t)156));
 c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
 { uint32_t ea = (c->r[31] + c->r[0]); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[6] + c->r[0]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 f800aa504(c);
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
 
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5;c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23;c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[26].d, c->f[26].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[26], c->ps1[26], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8028AEB4; }
 c->f[0].d=0x0.0p+0;c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8028AE78; }
 c->f[29].u = c->f[4].u;
 goto L_8028AE9C;
L_8028AE78:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1;c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1;c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[29].u = c->f[0].u;
L_8028AE9C:
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); }
L_8028AEB4:
 
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
 c->r[6]=hp(up);
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
 c->r[3] = c->r[1] + (uint32_t)92;
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 c->r[5] = c->r[3];
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 c->r[4] = c->r[1] + (uint32_t)44;
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[8].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[7].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[6].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[5].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[0].d); }
 f800a9774(c);
 c->r[3] = c->r[29] + (uint32_t)488;
 c->r[4] = c->r[1] + (uint32_t)92;
 c->r[5] = c->r[29] + (uint32_t)16;
 f800a9774(c);
 c->r[4] = LDS16((c->r[29] + (uint32_t)544));
 c->r[0] = c->r[30] & 0xFFu; SET_CR0(c->r[0]);
 c->r[3]=15;
 { uint32_t x = c->r[4], y = c->r[3], r = x + y; c->r[0] = r; }
 ST16((c->r[29] + (uint32_t)544), c->r[0]);
 if ((CRB(2))) { goto L_8028AF50; }
 c->r[3] = LDS16((c->r[29] + (uint32_t)546));
 c->r[0]=15;
 { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[0] = r; }
 ST16((c->r[29] + (uint32_t)546), c->r[0]);
 goto L_8028AF64;
L_8028AF50:
 c->r[0]=15;
 c->r[3] = LDS16((c->r[29] + (uint32_t)546));
 c->r[0] = (uint32_t)((int32_t)c->r[0] * 15);
 { uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[0] = r; }
 ST16((c->r[29] + (uint32_t)546), c->r[0]);
L_8028AF64:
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
 { uint32_t ea = (c->r[1] + (uint32_t)164); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
 c->r[0] = LD32((c->r[1] + (uint32_t)276));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)272;
 return;
}
static void f8028b184(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)36); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); }
 c->r[29] = LD32((c->r[3] + (uint32_t)36));
 goto L_8028B2E8;
L_8028B19C:
 c->r[5]=hp(RCMGetManager());
 c->r[4] = 0xFFFFFFFFu;
 c->r[30] = LD32(c->r[29]);
 c->r[3] = LD32((c->r[5] + (uint32_t)56));
 c->r[0] = LDS16((c->r[3] + (uint32_t)288));
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((CRB(2))) { goto L_8028B1C8; }
 c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
 c->r[0] = c->r[3] + (uint32_t)72;
 c->r[3] = LD32((c->r[5] + c->r[0]));
 c->r[4] = LD32((c->r[3] + (uint32_t)136));
L_8028B1C8:
 c->r[3] = LD32((c->r[30] + (uint32_t)232));
 c->r[0] = LDS16((c->r[3] + (uint32_t)48));
 c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
 if ((!CRB(2))) { goto L_8028B2D8; }
 c->r[3]=60;
 c->r[0] = 0x43300000u;
 c->r[31] = LD32((c->r[30] + (uint32_t)392));
 c->r[4] = c->r[30] + (uint32_t)4;
 c->r[5] = c->r[3] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)8), c->r[0]);
 c->f[1].d=0x1.0000080000000p+52;
 c->r[3] = c->r[31] + (uint32_t)552;
 ST32((c->r[1] + (uint32_t)12), c->r[5]);
 c->r[5] = c->r[31] + (uint32_t)4;
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 f80026a1c(c);
 { uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[0] = 0x43300000u;
 c->f[0].d=height;c->ps1[0]=c->f[0].d;
 c->r[7] = 0x0u;
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 c->r[3] = 0x10000u;
 { double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->r[0] = c->r[3] + (uint32_t)-32768;
 c->f[2].d=0x1.0000080000000p+52;
 c->r[3] = c->r[31] + (uint32_t)364;
 c->r[4] = 0x2u;
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); }
 ST16((c->r[31] + (uint32_t)546), c->r[7]);
 c->f[0].d=0x1.eb851e0000000p-6;c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[31] + (uint32_t)536); STF32(ea, c->f[0].d); }
 c->r[5] = LD8((c->r[31] + (uint32_t)448));
 c->f[0].d=0x1.eb851e0000000p-6;c->ps1[0]=c->f[0].d;
 c->r[5] = (uint32_t)(int32_t)(int8_t)c->r[5];
 c->r[5] = c->r[5] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)20), c->r[5]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[1].u = LD64(ea); }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)540); STF32(ea, c->f[0].d); }
 c->r[5] = LD8((c->r[31] + (uint32_t)448));
 c->r[6] = (uint32_t)(int32_t)(int8_t)c->r[5];
 { uint32_t x = c->r[6]; c->r[5] = (uint32_t)(-(int64_t)(int32_t)x); }
 c->r[5] = c->r[5] & ~c->r[6];
 { int32_t x = (int32_t)c->r[5]; c->r[5] = (uint32_t)(x >> 31); c->xer_ca = (x < 0) && ((uint32_t)x & 0x7FFFFFFFu) != 0; }
 c->r[0] = c->r[0] & ~c->r[5];
 ST16((c->r[31] + (uint32_t)544), c->r[0]);
 { uint32_t ea = (c->r[31] + (uint32_t)48); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)32); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)476); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)480); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)484); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)52); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)464); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)468); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)472); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)40); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)452); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)456); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)460); STF32(ea, c->f[1].d); }
 ST8((c->r[31] + (uint32_t)564), c->r[7]);
 f80235e54(c);
L_8028B2D8:
 c->r[3] = c->r[30] + (uint32_t)332;
 c->r[4] = 0x3u;
 f80235e54(c);
 c->r[29] = LD32((c->r[29] + (uint32_t)12));
L_8028B2E8:
 c->cr[0] = CMPU(c->r[29], 0x0u);
 if ((!CRB(2))) {  goto L_8028B19C; }
 { uint32_t ea = (c->r[1] + (uint32_t)36); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
#define AW(x) c->r[x]
#define AP(n,t) ((t*)AW(n))
static inline uint64_t FCTIWZ(double d){return (uint32_t)(d>2147483647.?2147483647:d<-2147483648.?-2147483647-1:int32_t(d));}
static void f80026a1c(HCtx*c){HV d;d.scale(float(c->f[1].d),*AP(3,HV));d+=*AP(4,HV);*AP(5,HV)=d;}
static void f800a9714(HCtx*c){PSMTXIdentity((MtxPtr)AW(3));}
static void f800a9774(HCtx*c){PSMTXConcat((MtxPtr)AW(3),(MtxPtr)AW(4),(MtxPtr)AW(5));}
static void f800aa504(HCtx*c){PSVECCrossProduct(AP(3,Vec),AP(4,Vec),AP(5,Vec));}
static void f801ec1cc(HCtx*c){stMakeRMtx((MtxPtr)AW(3),*AP(4,HV),*AP(5,HV),*AP(6,HV));}
static void f801f6fe4(HCtx*c){AP(3,GeographyObj)->resetObject();}
static void f801f7e48(HCtx*c){AW(3)=hp(AP(3,GeographyObj)->getGeoRnd());}
static void f80235e40(HCtx*c){AP(3,StateObserver)->ResetState();}
static void f80235e54(HCtx*c){AP(3,StateObserver)->setState(AW(4));}
static void f802674c0(HCtx*c){c->f[1].d=SiUtil::getNormalRange(c->f[1].d,c->f[2].d,c->f[3].d);}
template<void(*F)(HCtx*)>static void run(void*p,uint32_t arg=0){
    HCtx c{};alignas(8) u8 stack[960];c.r[1]=hp(stack+sizeof(stack)-32);c.r[3]=hp((u8*)p);c.r[4]=arg;F(&c);
}
}
}
#undef AW
#undef AP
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
namespace dd_podium {
using V=JGeometry::TVec3f;
namespace k=podium_lift;
class Box;class Cup;
struct RegEnd:public JKRDisposer{
    bool isCup;const void*instance;RegEnd(bool c,const void*p):isCup(c),instance(p){}
    ~RegEnd()override{
        if(isCup&&TMapObjAwardCup::sSupervisor==instance)TMapObjAwardCup::sSupervisor=nullptr;
        if(!isCup&&TMapObjAwardItemBox::sSupervisor==instance)TMapObjAwardItemBox::sSupervisor=nullptr;
    }
};
struct BoxSup final:TAwardItemBoxSupervisor{JSUList<Box> members;RegEnd lifetime{false,this};};
struct CupSup final:TAwardCupSupervisor{JSUList<Cup> members;RegEnd lifetime{true,this};};
static BoxSup*boxes(){return static_cast<BoxSup*>(TMapObjAwardItemBox::sSupervisor);}
static CupSup*cups(){return static_cast<CupSup*>(TMapObjAwardCup::sSupervisor);}
static const char*const bmd[]={"/AwardKinokoCup.bmd","/AwardFlowerCup.bmd","/AwardStarCup.bmd","/AwardSpecialCup.bmd","/AwardReverseCup.bmd","/AwardAllCupTour.bmd"};
static const char*const btp[]={"/AwardKinokoCup.btp","/AwardFlowerCup.btp","/AwardStarCup.btp","/AwardSpecialCup.btp","/AwardReverseCup.btp","/AwardAllCupTour.btp"};
static J3DAnmTexPattern*patterns[6]{};
class CupBase:public GeographyObj{
public:
    u8 demoFields[0x20]{};explicit CupBase(int id):GeographyObj(id){}
};
class Cup final:public CupBase,public StateObserver,public JKRDisposer{
public:
    JSULink<Cup> link;J3DAnmObjMatTexPattern pattern;
    s8 direction=1;u8 pad[3]{};V z,y,x;JGeometry::TPos3f basis;float damp=0,rot=0;s16 axis=0,spin=0,clock=0,padding=0;V drift;
    u8 hidden=1;
    explicit Cup(int id):CupBase(id),link(this){
        mObjFlag|=0x400;setObjFlagSimpleDraw();createSoundMgr();if(!cups())TMapObjAwardCup::sSupervisor=new CupSup;
        if(cups())cups()->members.append(&link);
    }
    ~Cup() override {if(cups()&&cups()->members.getNumLinks()==1)TMapObjAwardCup::sSupervisor=nullptr;}
    int id()const{return mKind-0xd67;}
    GeoObjSupervisor*getSupervisor()override{return cups();}
    const char*getBmdFileName()override{return bmd[id()];}
    u32 getJ3DModelDataTevStageNum()const override{return 0x20000;}
    void createModel(JKRSolidHeap*,u32)override{pattern.setExModel(&mModel);pattern.mAnmBase=patterns[id()];if(pattern.mAnmBase)pattern.initFrameCtrl(pattern.mAnmBase);}
    void loadAnimation()override{
        auto md=mModel.getModelData();auto arc=ResMgr::getArchive(ResMgr::mcArcAward);patterns[id()]=nullptr;
        if(md&&arc)if(auto raw=arc->getResource(btp[id()]))J3DAnmObjMaterial::setupTexPatternAnmData(patterns+id(),md,raw);
    }
    void reset()override{k::run<k::f8028a4d4>(this);}
    void calc()override{ExecuteState();}
    // Retail 8028908C: the derived demo class selects the view on the ExModel
    // and installs the SCN light effect matrix on texture matrix slot 1.
    void setCurrentViewNo(u32 view)override{
        mModel.setCurrentViewNo(view);
        if(auto mgr=LightMgr::getManager())if(auto light=mgr->searchLight(0x53434e30+view))
            if(auto m=light->getEffectMtx())mModel.setEffectMtx(m,1);
    }
    void tickPattern(){if(pattern.mAnmBase)pattern.anmFrameProc();}
    void update()override{tickPattern();setModelMatrixAndScale();mModel.update(0);}
    void InitExec()override{switch(getState()){case 0:k::run<k::f8028a7d0>(this);break;case 1:k::run<k::f8028a7f4>(this);break;}}
    void MoveExec()override{switch(getState()){case 1:k::run<k::f8028a90c>(this);break;case 2:k::run<k::f8028a9fc>(this);break;}}
    void draw(unsigned view){
        if(hidden){mModel.hide();return;}auto md=mModel.getModelData();if(!md)return;
        tickPattern();SimpleDrawer drawer;drawer.drawInit(md);
        while(drawer.loadPreDrawSetting()){
            MtxPtr env=nullptr;if(auto ml=LightMgr::getManager())if(auto l=ml->searchLight(0x53434e30+view))env=l->getEffectMtx();
            // Keep the cup body's type-7 projection and indirect warp live.
            unsigned oldDyn=ddDynamic183,oldCup=ddCupLive212;
            ddDynamic183=ddCupLive212=1;
            mModel.setBaseScale(mScale);mModel.clipAll(view,true);mModel.simpleDraw(view,env,1);
            ddCupLive212=oldCup;ddDynamic183=oldDyn;
        }
    }
};
class Box final:public GeographyObj,public StateObserver,public JKRDisposer{
public:
    JSULink<Box> link;JPABaseEmitter*emit[2]{};Cup*cup=nullptr;V z,y,x;float osc=0,roll=0;s16 phase=0;
    explicit Box(const CrsData::SObject&e):GeographyObj(e),link(this){
        int which=RCMGetManager()?int(RCMGetManager()->mRaceInfo->getGpCup()):-1,rank=e.mParam1;
        static const u8 map[]={0,1,2,3,5}; // The production GP switch does not select the unused Reverse row.
        if(which>=0&&which<5&&rank>=1&&rank<=3&&GetGeoObjMgr())cup=static_cast<Cup*>(GetGeoObjMgr()->createSubObj(0xd67+map[which]));
        if(cup){cup->pattern.setFrame(rank-1);cup->direction=rank==3?-1:1;}
        if(!boxes())TMapObjAwardItemBox::sSupervisor=new BoxSup;if(boxes())boxes()->members.append(&link);
    }
    ~Box()override{if(boxes()&&boxes()->members.getNumLinks()==1)TMapObjAwardItemBox::sSupervisor=nullptr;}
    GeoObjSupervisor*getSupervisor()override{return boxes();}
    const char*getBmdFileName()override{return GeoItemBox::getBmdName();}
    const char*getShadowBmdFileName()override{return GeoItemBox::getShadowBmdName();}
    void createColModel(J3DModelData*)override{createBoundsSphere(150.f,1.f);}
    void reset()override{
        if(cup)k::run<k::f80289984>(this);
        else{resetObject();clrAllCheckKartHitFlag();clrObjFlagCheckItemHitting();setObjFlagHidding();ResetState();setState(3);}
    }
    void calc()override{ExecuteState();}
    void InitExec()override{switch(getState()){case 0:k::run<k::f80289d18>(this);break;
        case 1:if(getGeoRnd())k::run<k::f80289e04>(this);break;case 2:k::run<k::f8028a108>(this);break;case 3:k::run<k::f8028a1dc>(this);break;}}
    void MoveExec()override{switch(getState()){case 0:k::run<k::f80289d58>(this);break;case 1:k::run<k::f80289ea8>(this);break;case 2:k::run<k::f8028a124>(this);break;}}
    void doKartColCallBack(int idx)override{
        auto r=RCMGetManager();if(!cup||!r||idx<0||idx>=r->getKartNumber()||!tstIsHitKartFlg(idx))return;
        auto ch=r->getKartChecker(idx);if(!ch||ch->getRank()!=mObjData->mParam1)return;
        if(idx==r->getAwardKartNo())k::run<k::f8028a780>(cup,k::hp(&mPos));
        V p;ObjUtility::getKartPos(idx,&p);if(auto em=GetJPAMgr()){
            emit[0]=em->createEmt("mk_itemget_normal_a",p);emit[1]=em->createEmt("mk_itemget_normal_b",p);
        }
        if(auto c=GetKartCtrl())if(auto enemy=c->getKartEnemy(idx))if(auto sp=enemy->getSpeedCtrl())sp->stop();setState(2);
    }
};
static_assert(__builtin_offsetof(Cup,link)==0x190&&__builtin_offsetof(Cup,pattern)==0x1a0&&__builtin_offsetof(Cup,direction)==0x1c0&&__builtin_offsetof(Cup,drift)==0x228&&__builtin_offsetof(Cup,hidden)==0x234,"PAL cup motion ABI");
static_assert(__builtin_offsetof(Box,link)==0x170&&__builtin_offsetof(Box,cup)==0x188&&__builtin_offsetof(Box,phase)==0x1b8,"PAL box motion ABI");
static_assert(__builtin_offsetof(BoxSup,members)==0x24&&__builtin_offsetof(CupSup,members)==0x24,"PAL supervisor list ABI");
}
TAwardItemBoxSupervisor::TAwardItemBoxSupervisor()=default;
void TAwardCupSupervisor::draw(u32 view){
    for(auto l=static_cast<dd_podium::CupSup*>(this)->members.getFirst();l;l=l->getNext())l->getObject()->draw(view);
}
void TAwardItemBoxSupervisor::skip(){
    if(!RCMGetManager())return;
    // An invalid placement without a real cup must not be dereferenced by
    // the retail routine. Stock Box positions/ranks all have a real cup.
    auto&s=static_cast<dd_podium::BoxSup*>(this)->members;
    for(auto l=s.getFirst();l;l=l->getNext())if(!l->getObject()->cup)return;
    if(RCMGetManager()->getAwardKartNo()>=0&&!RCMGetManager()->getKartChecker(RCMGetManager()->getAwardKartNo()))return;
    podium_lift::run<podium_lift::f8028b184>(this);
}
bool TAwardItemBoxSupervisor::isRollState(){
    for(auto l=static_cast<dd_podium::BoxSup*>(this)->members.getFirst();l;l=l->getNext()){
        auto c=l->getObject()->cup;if(c&&c->getState()==2)return true;
    }return false;
}
// Preserve a valid EMPTY typed registry for the 2D entry point until a BOL object arrives.
// Never fabricate a trophy or a timer and claim to have entered retail ROLL.
void ddEnsurePodiumSupervisors(){if(!dd_podium::boxes())TMapObjAwardItemBox::sSupervisor=new dd_podium::BoxSup;if(!dd_podium::cups())TMapObjAwardCup::sSupervisor=new dd_podium::CupSup;}
GeographyObj*ddNewPodiumBox(const CrsData::SObject&e){return new dd_podium::Box(e);}
#define AWNEW(name,id) GeographyObj*name(){return new dd_podium::Cup(id);}
AWNEW(ddNewPodiumMushroom,0xd67) AWNEW(ddNewPodiumFlower,0xd68) AWNEW(ddNewPodiumStar,0xd69)
AWNEW(ddNewPodiumSpecial,0xd6a) AWNEW(ddNewPodiumReverse,0xd6b) AWNEW(ddNewPodiumAllCup,0xd6c)
#undef AWNEW
