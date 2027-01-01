// DD_J311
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
namespace ddpedals {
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
static void fn_802B915C(CPU*c){SELF(KartAnime)->DoStartRunStartAnime(R(4));}
static void fn_802B9190(CPU*c){SELF(KartAnime)->DoStartRunEndAnime(R(4));}
static void fn_802B90DC(CPU*c){SELF(KartAnime)->DoDriveAnime(R(4));}
static void fn_802BD6E8(CPU*c){SELF(KartSound)->DoBrakeSound();}
static void fn_802C5A14(CPU*c){R(3)=SELF(KartCheck)->CheckCrash();}
static void fn_802B21C4(CPU*);
static void fn_802B23C8(CPU*);
static void fn_802B2534(CPU*);
static void fn_802B2A2C(CPU*);
static void fn_802A26D8(CPU*);
static void fn_802A26FC(CPU*);
static void fn_802A272C(CPU*);
static void fn_802A2964(CPU*);
static void fn_802A2CA0(CPU*);
static void fn_802B21C4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[30] = LD32(c->r[3]);
c->r[3]=p32(GetKartCtrl());
c->r[29] = LD8((c->r[30] + (uint32_t)1459));
c->r[31] = ROTL(c->r[29], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[31], r = x + y; c->r[4] = r; }
c->r[6] = LD32((c->r[4] + (uint32_t)160));
c->r[0] = LD32((c->r[6] + (uint32_t)1400));
c->r[7] = c->r[0] & 0x1u; SET_CR0(c->r[7]);
if ((!CRB(2))) { goto L_802B2210; }
c->r[0] = ROTL(c->r[29], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[5] = LD32((c->r[4] + (uint32_t)32));
goto L_802B2238;
L_802B2210:
c->r[0] = LD8((c->r[6] + (uint32_t)1458));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802B222C; }
c->r[0] = ROTL(c->r[29], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[5] = LD32((c->r[4] + (uint32_t)32));
goto L_802B2238;
L_802B222C:
c->r[0] = ROTL(c->r[29], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[5] = LD32((c->r[4] + (uint32_t)36));
L_802B2238:
c->cr[0] = CMPU(c->r[7], 0x0u);
if ((!CRB(2))) { goto L_802B2250; }
c->r[0] = ROTL(c->r[29], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[28] = LD32((c->r[4] + (uint32_t)32));
goto L_802B2278;
L_802B2250:
c->r[0] = LD8((c->r[6] + (uint32_t)1458));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802B226C; }
c->r[0] = ROTL(c->r[29], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[28] = LD32((c->r[4] + (uint32_t)36));
goto L_802B2278;
L_802B226C:
c->r[0] = ROTL(c->r[29], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[28] = LD32((c->r[4] + (uint32_t)32));
L_802B2278:
{ uint32_t x = c->r[3], y = c->r[31], r = x + y; c->r[4] = r; }
c->r[5] = LD32((c->r[5] + (uint32_t)24));
c->r[4] = LD32((c->r[4] + (uint32_t)96));
c->r[0] = LD32(c->r[4]);
c->r[0] = c->r[5] & c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B22AC; }
{ uint32_t ea = (c->r[30] + (uint32_t)980); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)968); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[4].u = c->f[3].u;
{ uint32_t ea = (c->r[30] + (uint32_t)976); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802B22A4u; fn_802A26FC(c);
{ uint32_t ea = (c->r[30] + (uint32_t)968); STF32(ea, c->f[1].d); } 
goto L_802B22BC;
L_802B22AC:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[4] = c->r[30] + (uint32_t)968;
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-1;
c->lr = 0x802B22BCu; fn_802A272C(c);
L_802B22BC:
c->r[0]=p32(GetKartCtrl());
c->r[3] = LD32((c->r[28] + (uint32_t)24));
{ uint32_t x = c->r[0], y = c->r[31], r = x + y; c->r[4] = r; }
c->r[5] = LD32((c->r[4] + (uint32_t)96));
c->r[0] = LD32(c->r[5]);
c->r[0] = c->r[3] & c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B22E8; }
c->r[3] = LD32((c->r[4] + (uint32_t)128));
c->r[4] = c->r[29];
c->lr = 0x802B22E4u; fn_802B915C(c);
goto L_802B22F4;
L_802B22E8:
c->r[3] = LD32((c->r[4] + (uint32_t)128));
c->r[4] = c->r[29];
c->lr = 0x802B22F4u; fn_802B9190(c);
L_802B22F4:
c->f[31].d = c->ps1[31] = 0x0.0p+0;
c->r[29] = 0x0u;
L_802B22FC:
{ uint32_t x = c->r[29], y = c->r[31], r = x + y; c->r[0] = r; }
c->r[4]=p32(GetKartCtrl());
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[30] + (uint32_t)968); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[3] + (uint32_t)192;
c->f[2].d = c->ps1[2] = 0x1.0000000000000p+0;
c->r[28] = LD32((c->r[4] + c->r[0]));
{ uint32_t ea = (c->r[28] + (uint32_t)632); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[28] + (uint32_t)632); STF32(ea, c->f[0].d); } 
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[28] + (uint32_t)632); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->lr = 0x802B2330u; fn_802A26D8(c);
{ uint32_t ea = (c->r[28] + (uint32_t)632); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[28] + (uint32_t)632); STF32(ea, c->f[0].d); } 
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[28] + (uint32_t)632); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)996); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802B234Cu; fn_802A26D8(c);
{ uint32_t ea = (c->r[28] + (uint32_t)632); STF32(ea, c->f[1].d); } 
c->r[29] = c->r[29] + (uint32_t)1;
c->cr[0] = CMPS((int32_t)c->r[29], 4);
{ uint32_t ea = (c->r[28] + (uint32_t)632); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[31].d + c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
if ((CRB(0))) {  goto L_802B22FC; }
{ uint32_t ea = (c->r[30] + (uint32_t)1100); STF32(ea, c->f[31].d); } 
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)1100); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B237C; }
{ uint32_t ea = (c->r[30] + (uint32_t)1100); STF32(ea, c->f[0].d); } 
L_802B237C:
{ uint32_t ea = (c->r[30] + (uint32_t)1100); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+5;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+1;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[0].d = c->ps1[0] = 0x1.2c00000000000p+8;
{ uint32_t ea = (c->r[30] + (uint32_t)1100); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1100); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1100); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)1100); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)1100); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_802B23C8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[26]); ST32(ea + 4, c->r[27]); ST32(ea + 8, c->r[28]); ST32(ea + 12, c->r[29]); ST32(ea + 16, c->r[30]); ST32(ea + 20, c->r[31]); } 
c->r[27] = LD32(c->r[3]);
c->r[3]=p32(GetKartCtrl());
c->r[26] = LD8((c->r[27] + (uint32_t)1459));
c->r[31]=p32(RCMGetManager());
c->r[28] = ROTL(c->r[26], 2) & 0xFFFFFFFCu;
c->r[0] = ROTL(c->r[26], 4) & 0xFFFFFFF0u;
{ uint32_t x = c->r[3], y = c->r[28], r = x + y; c->r[4] = r; }
c->r[5] = LD32((c->r[4] + (uint32_t)160));
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[30] = LD32((c->r[4] + (uint32_t)192));
c->r[0] = LD32((c->r[5] + (uint32_t)1400));
c->r[29] = LD32((c->r[4] + (uint32_t)196));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B2420; }
c->r[0] = ROTL(c->r[26], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[4] = LD32((c->r[4] + (uint32_t)32));
goto L_802B2448;
L_802B2420:
c->r[0] = LD8((c->r[5] + (uint32_t)1458));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802B243C; }
c->r[0] = ROTL(c->r[26], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[4] = LD32((c->r[4] + (uint32_t)32));
goto L_802B2448;
L_802B243C:
c->r[0] = ROTL(c->r[26], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[4] = LD32((c->r[4] + (uint32_t)36));
L_802B2448:
c->r[0] = LD32((c->r[27] + (uint32_t)1400));
c->f[1].d = c->ps1[1] = 0x1.4000000000000p+3;
{ uint32_t ea = (c->r[4] + (uint32_t)72); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[0] & 0x8u; SET_CR0(c->r[0]);
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
if ((CRB(2))) { goto L_802B247C; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B247C; }
c->f[0].d = c->ps1[0] = -0x1.0000000000000p+2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B247C; }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
L_802B247C:
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
c->cr[0] = CMPU(c->r[0], 0x0u);
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
if ((CRB(2))) { goto L_802B24A4; }
c->f[3].d = c->ps1[3] = 0x1.99999a0000000p-2;
{ uint32_t ea = (c->r[27] + (uint32_t)908); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[4].u = c->f[3].u;
c->lr = 0x802B249Cu; fn_802A26FC(c);
{ uint32_t ea = (c->r[27] + (uint32_t)908); STF32(ea, c->f[1].d); } 
goto L_802B24B8;
L_802B24A4:
c->f[3].d = c->ps1[3] = 0x1.cccccc0000000p+0;
{ uint32_t ea = (c->r[27] + (uint32_t)908); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[4].u = c->f[3].u;
c->lr = 0x802B24B4u; fn_802A26FC(c);
{ uint32_t ea = (c->r[27] + (uint32_t)908); STF32(ea, c->f[1].d); } 
L_802B24B8:
{ uint32_t ea = (c->r[27] + (uint32_t)908); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[30] + (uint32_t)392;
c->f[2].d = c->ps1[2] = 0x1.4000000000000p+3;
c->f[1].d = c->ps1[1] = 0x1.5c549c0000000p-1;
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[0].d / c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[27] + (uint32_t)904); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[27] + (uint32_t)904); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[5] = c->r[29] + (uint32_t)392;
c->lr = 0x802B24FCu; fn_802A2CA0(c);
c->r[3] = LD32((c->r[31] + (uint32_t)56));
c->r[0] = LD32((c->r[3] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 8);
if ((CRB(2))) { goto L_802B2520; }
c->r[0]=p32(GetKartCtrl());
c->r[4] = c->r[26];
{ uint32_t x = c->r[0], y = c->r[28], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)128));
c->lr = 0x802B2520u; fn_802B90DC(c);
L_802B2520:
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[26] = LD32(ea + 0); c->r[27] = LD32(ea + 4); c->r[28] = LD32(ea + 8); c->r[29] = LD32(ea + 12); c->r[30] = LD32(ea + 16); c->r[31] = LD32(ea + 20); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_802B2534(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[26]); ST32(ea + 4, c->r[27]); ST32(ea + 8, c->r[28]); ST32(ea + 12, c->r[29]); ST32(ea + 16, c->r[30]); ST32(ea + 20, c->r[31]); } 
c->r[26] = LD32(c->r[3]);
c->r[3]=p32(GetKartCtrl());
c->r[6] = LD8((c->r[26] + (uint32_t)1459));
c->r[30]=p32(RCMGetManager());
c->r[27] = ROTL(c->r[6], 2) & 0xFFFFFFFCu;
c->r[0] = ROTL(c->r[6], 4) & 0xFFFFFFF0u;
{ uint32_t x = c->r[3], y = c->r[27], r = x + y; c->r[4] = r; }
c->r[5] = LD32((c->r[4] + (uint32_t)160));
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[29] = LD32((c->r[4] + (uint32_t)192));
c->r[0] = LD32((c->r[5] + (uint32_t)1400));
c->r[28] = LD32((c->r[4] + (uint32_t)196));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B2594; }
c->r[0] = ROTL(c->r[6], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[31] = LD32((c->r[4] + (uint32_t)32));
goto L_802B25BC;
L_802B2594:
c->r[0] = LD8((c->r[5] + (uint32_t)1458));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802B25B0; }
c->r[0] = ROTL(c->r[6], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[31] = LD32((c->r[4] + (uint32_t)32));
goto L_802B25BC;
L_802B25B0:
c->r[0] = ROTL(c->r[6], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[31] = LD32((c->r[4] + (uint32_t)36));
L_802B25BC:
c->r[0] = LD32((c->r[26] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B2A10; }
c->r[4] = LD32((c->r[26] + (uint32_t)1396));
c->r[6] = 0x0u;
c->r[7] = LD32((c->r[26] + (uint32_t)1392));
c->r[0] = 0x2u;
c->r[5] = c->r[4] & c->r[6];
c->r[0] = c->r[7] & c->r[0];
c->r[4] = c->r[0] ^ c->r[6];
c->r[0] = c->r[5] ^ c->r[6];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B2698; }
c->f[3].d = c->ps1[3] = 0x1.cccccc0000000p+0;
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[1].u = c->f[3].u ^ 0x8000000000000000ull;
c->f[0].d = c->ps1[0] = -0x1.4ccccc0000000p-1;
{ uint32_t ea = (c->r[26] + (uint32_t)1188); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)72); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B2624; }
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-5;
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
goto L_802B2690;
L_802B2624:
c->f[0].d = c->ps1[0] = -0x1.6666660000000p+0;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B2640; }
c->f[0].d = c->ps1[0] = 0x1.59999a0000000p+0;
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
goto L_802B2690;
L_802B2640:
c->f[0].d = c->ps1[0] = -0x1.4ccccc0000000p+0;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B265C; }
c->f[0].d = c->ps1[0] = 0x1.4ccccc0000000p+0;
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
goto L_802B2690;
L_802B265C:
c->f[0].d = c->ps1[0] = -0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B2678; }
c->f[0].d = c->ps1[0] = 0x1.3333340000000p+0;
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
goto L_802B2690;
L_802B2678:
c->f[0].d = c->ps1[0] = -0x1.cccccc0000000p-1;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B2690; }
c->f[0].d = c->ps1[0] = 0x1.2666660000000p+0;
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
L_802B2690:
{ uint32_t ea = (c->r[26] + (uint32_t)1168); STF32(ea, c->f[31].d); } 
goto L_802B278C;
L_802B2698:
c->r[4] = 0x1u;
c->r[0] = c->r[5] ^ c->r[6];
c->r[4] = c->r[7] & c->r[4];
c->r[4] = c->r[4] ^ c->r[6];
c->r[0] = c->r[4] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B2750; }
c->f[3].d = c->ps1[3] = 0x1.cccccc0000000p+0;
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
{ uint32_t ea = (c->r[26] + (uint32_t)1188); STF32(ea, c->f[3].d); } 
c->f[0].d = c->ps1[0] = 0x1.4ccccc0000000p-1;
{ uint32_t ea = (c->r[31] + (uint32_t)72); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B26E0; }
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-5;
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
goto L_802B2748;
L_802B26E0:
c->f[0].d = c->ps1[0] = 0x1.6666660000000p+0;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802B26FC; }
c->f[0].d = c->ps1[0] = 0x1.59999a0000000p+0;
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
goto L_802B2748;
L_802B26FC:
c->f[0].d = c->ps1[0] = 0x1.4ccccc0000000p+0;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802B2714; }
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
goto L_802B2748;
L_802B2714:
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802B2730; }
c->f[0].d = c->ps1[0] = 0x1.3333340000000p+0;
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
goto L_802B2748;
L_802B2730:
c->f[0].d = c->ps1[0] = 0x1.cccccc0000000p-1;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802B2748; }
c->f[0].d = c->ps1[0] = 0x1.2666660000000p+0;
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
L_802B2748:
{ uint32_t ea = (c->r[26] + (uint32_t)1168); STF32(ea, c->f[31].d); } 
goto L_802B278C;
L_802B2750:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ uint32_t ea = (c->r[26] + (uint32_t)1188); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(2))) { goto L_802B2784; }
c->f[2].d = c->ps1[2] = 0x1.cccccc0000000p-2;
c->r[4] = c->r[26] + (uint32_t)1188;
c->lr = 0x802B276Cu; fn_802A272C(c);
{ uint32_t ea = (c->r[26] + (uint32_t)1188); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)72); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-1;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
goto L_802B2788;
L_802B2784:
{ uint32_t ea = (c->r[31] + (uint32_t)72); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
L_802B2788:
{ uint32_t ea = (c->r[26] + (uint32_t)1168); STF32(ea, c->f[31].d); } 
L_802B278C:
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B279C; }
c->f[31].u = c->f[0].u;
L_802B279C:
c->f[0].d = c->ps1[0] = -0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B27AC; }
c->f[31].u = c->f[0].u;
L_802B27AC:
{ uint32_t ea = (c->r[31] + (uint32_t)72); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->f[2].d = c->ps1[2] = 0x1.3333340000000p-2;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((CRB(2))) { goto L_802B27E4; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B27CC; }
c->f[1].u = c->f[1].u ^ 0x8000000000000000ull;
L_802B27CC:
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[0].d = c->ps1[0] = 0x1.47ae140000000p-7;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B27E4; }
c->f[2].u = c->f[0].u;
L_802B27E4:
c->f[4].d = c->ps1[4] = 0x1.1111120000000p-3;
{ uint32_t ea = (c->r[26] + (uint32_t)1092); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[1].d = c->ps1[1] = 0x1.4000000000000p+4;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ double v = (double)(float)(-fma(c->f[4].d, c->f[3].d, -c->f[1].d)); c->f[4].d = v; c->ps1[4] = v;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B2808; }
c->f[4].u = c->f[0].u;
L_802B2808:
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+4;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802B281C; }
c->f[4].u = c->f[0].u;
L_802B281C:
c->r[0] = LD32((c->r[26] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[26] + (uint32_t)1392));
c->r[3] = 0x3u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B2888; }
c->r[0]=p32(GetKartCtrl());
c->f[4].d = c->ps1[4] = 0x1.6000000000000p+3;
{ uint32_t x = c->r[0], y = c->r[27], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)160));
c->r[0] = LD32((c->r[3] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B2868; }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
goto L_802B2874;
L_802B2868:
c->f[1].d = c->ps1[1] = 0x1.147ae20000000p+1;
{ uint32_t ea = (c->r[3] + (uint32_t)1092); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_802B2874:
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+4;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B2888; }
c->f[4].d = c->ps1[4] = 0x1.c000000000000p+3;
L_802B2888:
c->f[1].u = c->f[31].u ^ 0x8000000000000000ull;
c->f[3].d = c->ps1[3] = 0x1.920c4a0000000p+1;
c->f[0].d = c->ps1[0] = 0x1.6800000000000p+7;
c->r[4] = c->r[26] + (uint32_t)1144;
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802B28ACu; fn_802A272C(c);
c->r[3] = LD32((c->r[30] + (uint32_t)56));
c->r[0] = LD32((c->r[3] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 8);
if ((CRB(2))) { goto L_802B28D0; }
c->r[3] = LD32((c->r[26] + (uint32_t)200));
c->lr = 0x802B28C4u; fn_802C5A14(c);
c->r[0] = c->r[3] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802B28D8; }
L_802B28D0:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[26] + (uint32_t)1144); STF32(ea, c->f[0].d); } 
L_802B28D8:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[29] + (uint32_t)296;
{ uint32_t ea = (c->r[26] + (uint32_t)1144); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[28] + (uint32_t)296;
c->lr = 0x802B28F8u; fn_802A2CA0(c);
c->r[0] = LD32((c->r[26] + (uint32_t)1400));
c->f[1].d = c->ps1[1] = 0x1.4000000000000p+3;
{ uint32_t ea = (c->r[31] + (uint32_t)72); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[0] & 0x8u; SET_CR0(c->r[0]);
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
if ((CRB(2))) { goto L_802B292C; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B292C; }
c->f[0].d = c->ps1[0] = -0x1.0000000000000p+2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B292C; }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
L_802B292C:
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
c->cr[0] = CMPU(c->r[0], 0x0u);
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
if ((CRB(2))) { goto L_802B2958; }
c->f[3].d = c->ps1[3] = 0x1.99999a0000000p-2;
c->r[3]=p32(GetKartCtrl());
c->f[4].u = c->f[3].u;
{ uint32_t ea = (c->r[26] + (uint32_t)908); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->lr = 0x802B2950u; fn_802A26FC(c);
{ uint32_t ea = (c->r[26] + (uint32_t)908); STF32(ea, c->f[1].d); } 
goto L_802B2970;
L_802B2958:
c->f[3].d = c->ps1[3] = 0x1.cccccc0000000p+0;
c->r[3]=p32(GetKartCtrl());
c->f[4].u = c->f[3].u;
{ uint32_t ea = (c->r[26] + (uint32_t)908); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->lr = 0x802B296Cu; fn_802A26FC(c);
{ uint32_t ea = (c->r[26] + (uint32_t)908); STF32(ea, c->f[1].d); } 
L_802B2970:
{ uint32_t ea = (c->r[26] + (uint32_t)908); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[29] + (uint32_t)392;
c->f[2].d = c->ps1[2] = 0x1.4000000000000p+3;
c->f[1].d = c->ps1[1] = 0x1.5c549c0000000p-1;
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[0].d / c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[26] + (uint32_t)904); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[26] + (uint32_t)904); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[5] = c->r[28] + (uint32_t)392;
c->lr = 0x802B29B4u; fn_802A2CA0(c);
c->r[3] = LD32((c->r[30] + (uint32_t)56));
c->r[0] = LD32((c->r[3] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 8);
if ((CRB(2))) { goto L_802B2A10; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[3]=p32(GetKartCtrl());
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
{ uint32_t ea = (c->r[26] + (uint32_t)900); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
if ((!CRB(0))) { goto L_802B29E4; }
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
{ double v = (double)(float)(-fma(c->f[0].d, c->f[31].d, -c->f[0].d)); c->f[2].d = v; c->ps1[2] = v;  }
goto L_802B29EC;
L_802B29E4:
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
{ double v = (double)(float)(-fma(c->f[0].d, c->f[31].d, -c->f[0].d)); c->f[2].d = v; c->ps1[2] = v;  }
L_802B29EC:
c->f[3].d = c->ps1[3] = 0x1.b333340000000p-1;
c->f[4].u = c->f[3].u;
c->lr = 0x802B29F8u; fn_802A26FC(c);
{ uint32_t ea = (c->r[26] + (uint32_t)900); STF32(ea, c->f[1].d); } 
c->f[1].d = c->ps1[1] = 0x1.4000000000000p+3;
{ uint32_t ea = (c->r[26] + (uint32_t)900); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[26] + (uint32_t)896); STF32(ea, c->f[0].d); } 
L_802B2A10:
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[26] = LD32(ea + 0); c->r[27] = LD32(ea + 4); c->r[28] = LD32(ea + 8); c->r[29] = LD32(ea + 12); c->r[30] = LD32(ea + 16); c->r[31] = LD32(ea + 20); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_802B2A2C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)84), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[29] = LD32(c->r[3]);
c->r[4]=p32(GetKartCtrl());
c->r[5] = LD8((c->r[29] + (uint32_t)1459));
c->r[30] = ROTL(c->r[5], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[4], y = c->r[30], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)160));
c->r[0] = LD32((c->r[3] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B2A80; }
c->r[0] = ROTL(c->r[5], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[31] = LD32((c->r[3] + (uint32_t)32));
goto L_802B2AA8;
L_802B2A80:
c->r[0] = LD8((c->r[3] + (uint32_t)1458));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802B2A9C; }
c->r[0] = ROTL(c->r[5], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[31] = LD32((c->r[3] + (uint32_t)32));
goto L_802B2AA8;
L_802B2A9C:
c->r[0] = ROTL(c->r[5], 3) & 0xFFFFFFF8u;
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[31] = LD32((c->r[3] + (uint32_t)36));
L_802B2AA8:
c->r[3] = LD8((c->r[29] + (uint32_t)1475));
c->r[0] = 0xFFFFFFFAu;
c->r[0] = c->r[3] & c->r[0];
ST8((c->r[29] + (uint32_t)1475), c->r[0]); 
c->r[0] = LD32((c->r[29] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B2F18; }
c->r[0]=p32(GetKartCtrl());
{ uint32_t x = c->r[0], y = c->r[30], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)160));
c->r[3] = LD32((c->r[3] + (uint32_t)200));
c->lr = 0x802B2AD8u; fn_802C5A14(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B2F18; }
c->r[3] = 0x8000000u;
c->r[5] = LD32((c->r[29] + (uint32_t)1396));
c->r[6] = LD32((c->r[29] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)32;
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[29] + (uint32_t)976); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[6] & c->r[0];
c->r[0] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B2B18; }
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-3;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
L_802B2B18:
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD32((c->r[31] + (uint32_t)24));
{ uint32_t x = c->r[3], y = c->r[30], r = x + y; c->r[5] = r; }
c->r[5] = LD32((c->r[5] + (uint32_t)96));
c->r[0] = LD32(c->r[5]);
c->r[0] = c->r[4] & c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B2B4C; }
{ uint32_t ea = (c->r[29] + (uint32_t)980); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)968); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[4].u = c->f[3].u;
c->lr = 0x802B2B44u; fn_802A26FC(c);
{ uint32_t ea = (c->r[29] + (uint32_t)968); STF32(ea, c->f[1].d); } 
goto L_802B2B74;
L_802B2B4C:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[4] = c->r[29] + (uint32_t)968;
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-4;
c->lr = 0x802B2B5Cu; fn_802A272C(c);
{ uint32_t ea = (c->r[29] + (uint32_t)968); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-1;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B2B74; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[29] + (uint32_t)968); STF32(ea, c->f[0].d); } 
L_802B2B74:
c->f[31].d = c->ps1[31] = 0x0.0p+0;
c->r[0] = 0x4u;
c->r[3]=p32(GetKartCtrl());
c->r[5] = 0x0u;
c->f[30].u = c->f[31].u;
c->ctr = c->r[0];
L_802B2B8C:
{ uint32_t x = c->r[5], y = c->r[30], r = x + y; c->r[0] = r; }
c->r[5] = c->r[5] + (uint32_t)1;
c->r[4] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[4] + (uint32_t)192;
c->r[4] = LD32((c->r[3] + c->r[0]));
{ uint32_t ea = (c->r[4] + (uint32_t)272); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[31].d + c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
c->ctr--; if ((c->ctr != 0)) {  goto L_802B2B8C; }
c->r[0] = LD32((c->r[29] + (uint32_t)120));
c->cr[0] = CMPS((int32_t)c->r[0], 6);
if ((CRB(2))) { goto L_802B2C18; }
c->r[0] = LD32((c->r[29] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802B2C18; }
{ uint32_t x = c->r[3], y = c->r[30], r = x + y; c->r[4] = r; }
c->r[5] = LD32((c->r[31] + (uint32_t)24));
c->r[4] = LD32((c->r[4] + (uint32_t)96));
c->r[0] = LD32((c->r[4] + (uint32_t)4));
c->r[0] = c->r[5] & c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B2C18; }
{ uint32_t ea = (c->r[29] + (uint32_t)984); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[29] + (uint32_t)972;
{ uint32_t ea = (c->r[29] + (uint32_t)988); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802B2BECu; fn_802A272C(c);
c->r[0] = LD8((c->r[29] + (uint32_t)1475));
c->r[0] = c->r[0] | 0x4u;
ST8((c->r[29] + (uint32_t)1475), c->r[0]); 
c->r[0] = LD8((c->r[29] + (uint32_t)1475));
c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B2C20; }
c->r[0]=p32(GetKartCtrl());
{ uint32_t x = c->r[0], y = c->r[30], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802B2C14u; fn_802BD6E8(c);
goto L_802B2C20;
L_802B2C18:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[29] + (uint32_t)972); STF32(ea, c->f[0].d); } 
L_802B2C20:
c->r[28] = 0x0u;
L_802B2C24:
{ uint32_t x = c->r[28], y = c->r[30], r = x + y; c->r[0] = r; }
c->r[4]=p32(GetKartCtrl());
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t ea = (c->r[29] + (uint32_t)968); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[3] + (uint32_t)192;
c->r[31] = LD32((c->r[4] + c->r[0]));
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)632); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)968); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)632); STF32(ea, c->f[0].d); } 
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)992); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802B2C68u; fn_802A26D8(c);
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[0].d); } 
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[31] + (uint32_t)632); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->lr = 0x802B2C84u; fn_802A26D8(c);
{ uint32_t ea = (c->r[31] + (uint32_t)632); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)632); STF32(ea, c->f[0].d); } 
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)996); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802B2CA0u; fn_802A26D8(c);
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[31] + (uint32_t)632); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)996); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802B2CB4u; fn_802A26D8(c);
{ uint32_t ea = (c->r[31] + (uint32_t)632); STF32(ea, c->f[1].d); } 
c->r[28] = c->r[28] + (uint32_t)1;
c->cr[0] = CMPS((int32_t)c->r[28], 4);
{ uint32_t ea = (c->r[31] + (uint32_t)272); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)972); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)632); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[30].d + c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
if ((CRB(0))) {  goto L_802B2C24; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[29] + (uint32_t)608;
c->r[6] = c->r[29] + (uint32_t)272;
c->lr = 0x802B2CF0u; fn_802A2964(c);
c->r[4]=p32(GetKartCtrl());
c->r[6] = LD8((c->r[29] + (uint32_t)1459));
c->r[7] = c->r[4] + (uint32_t)160;
c->r[5] = ROTL(c->r[6], 2) & 0xFFFFFFFCu;
c->r[3] = LD32((c->r[7] + c->r[5]));
c->r[0] = LD32((c->r[3] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B2D18; }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
goto L_802B2D2C;
L_802B2D18:
{ uint32_t x = c->r[4], y = c->r[5], r = x + y; c->r[3] = r; }
c->f[1].d = c->ps1[1] = 0x1.147ae20000000p+1;
c->r[3] = LD32((c->r[3] + (uint32_t)160));
{ uint32_t ea = (c->r[3] + (uint32_t)1092); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_802B2D2C:
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+5;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B2DA8; }
c->r[5] = ROTL(c->r[6], 2) & 0xFFFFFFFCu;
c->r[3] = LD32((c->r[7] + c->r[5]));
c->r[0] = LD32((c->r[3] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B2D58; }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
goto L_802B2D6C;
L_802B2D58:
{ uint32_t x = c->r[4], y = c->r[5], r = x + y; c->r[3] = r; }
c->f[1].d = c->ps1[1] = 0x1.147ae20000000p+1;
c->r[3] = LD32((c->r[3] + (uint32_t)160));
{ uint32_t ea = (c->r[3] + (uint32_t)1092); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_802B2D6C:
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B2DA8; }
{ uint32_t ea = (c->r[29] + (uint32_t)1296); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.389aaa0000000p+1;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B2DA8; }
c->r[3] = LD8((c->r[29] + (uint32_t)1475));
c->r[0] = 0xFFFFFFFAu;
c->r[0] = c->r[3] & c->r[0];
ST8((c->r[29] + (uint32_t)1475), c->r[0]); 
c->r[0] = LD8((c->r[29] + (uint32_t)1475));
c->r[0] = c->r[0] | 0x2u;
ST8((c->r[29] + (uint32_t)1475), c->r[0]); 
goto L_802B2DB4;
L_802B2DA8:
c->r[0] = LD8((c->r[29] + (uint32_t)1475));
c->r[0] = c->r[0] & 0xFFFFFFFDu;
ST8((c->r[29] + (uint32_t)1475), c->r[0]); 
L_802B2DB4:
c->r[0] = 0x4u;
c->f[6].d = c->ps1[6] = 0x1.47ae140000000p-6;
c->f[5].d = c->ps1[5] = 0x1.147ae20000000p+1;
c->r[5] = 0x0u;
c->f[3].d = c->ps1[3] = 0x1.0000000000000p+0;
c->f[2].d = c->ps1[2] = 0x0.0p+0;
c->f[1].d = 0x1.91eb851eb851fp+1;
c->ctr = c->r[0];
L_802B2DD4:
{ uint32_t x = c->r[5], y = c->r[30], r = x + y; c->r[0] = r; }
{ uint32_t ea = (c->r[29] + (uint32_t)1092); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[4]=p32(GetKartCtrl());
c->r[0] = c->r[3] + (uint32_t)192;
{ uint32_t ea = (c->r[29] + (uint32_t)1112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32((c->r[4] + c->r[0]));
{ double v = (double)(float)(c->f[5].d * c->f[4].d); c->f[4].d = v; c->ps1[4] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[3].d);
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)272); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[6].d * c->f[0].d); c->f[7].d = v; c->ps1[7] = v;  }
if ((!CRB(0))) { goto L_802B2E10; }
c->f[4].d = c->ps1[4] = 0x0.0p+0;
c->f[7].u = c->f[4].u;
L_802B2E10:
c->cr[0] = FCMP(c->f[8].d, c->f[2].d);
if ((!CRB(0))) { goto L_802B2E1C; }
c->f[4].u = c->f[4].u ^ 0x8000000000000000ull;
L_802B2E1C:
c->r[0] = LD32((c->r[29] + (uint32_t)1400));
{ double v = (double)(float)(fma(c->f[6].d, c->f[4].d, c->f[7].d)); c->f[7].d = v; c->ps1[7] = v;  }
c->r[0] = c->r[0] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B2E34; }
c->f[7].d = c->ps1[7] = 0x0.0p+0;
goto L_802B2E58;
L_802B2E34:
c->f[0].d = c->ps1[0] = 0x1.be93e20000000p-2;
c->cr[0] = FCMP(c->f[7].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B2E48; }
c->f[7].u = c->f[0].u;
goto L_802B2E58;
L_802B2E48:
c->f[0].d = c->ps1[0] = -0x1.be93e20000000p-2;
c->cr[0] = FCMP(c->f[7].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B2E58; }
c->f[7].u = c->f[0].u;
L_802B2E58:
{ uint32_t ea = (c->r[3] + (uint32_t)268); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[7].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)268); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)268); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
c->cr[0] = FCMP(c->f[4].d, c->f[1].d);
if ((CRB(1))) { goto L_802B2E7C; }
c->f[0].d = -0x1.91eb851eb851fp+1;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B2E84; }
L_802B2E7C:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)268); STF32(ea, c->f[0].d); } 
L_802B2E84:
c->r[5] = c->r[5] + (uint32_t)1;
c->ctr--; if ((c->ctr != 0)) {  goto L_802B2DD4; }
{ uint32_t ea = (c->r[29] + (uint32_t)1112); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d = c->ps1[1] = 0x1.e000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+1;
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B2EA8; }
c->f[3].u = c->f[0].u;
L_802B2EA8:
c->r[0] = LD32((c->r[29] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_802B2EC0; }
{ uint32_t ea = (c->r[29] + (uint32_t)1100); STF32(ea, c->f[30].d); } 
c->f[3].d = c->ps1[3] = 0x1.0000000000000p+1;
goto L_802B2EC4;
L_802B2EC0:
{ uint32_t ea = (c->r[29] + (uint32_t)1100); STF32(ea, c->f[31].d); } 
L_802B2EC4:
{ uint32_t ea = (c->r[29] + (uint32_t)1100); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B2ED8; }
{ uint32_t ea = (c->r[29] + (uint32_t)1100); STF32(ea, c->f[0].d); } 
L_802B2ED8:
{ uint32_t ea = (c->r[29] + (uint32_t)1100); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+5;
c->f[1].d = c->ps1[1] = 0x1.2c00000000000p+8;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[0].d = c->ps1[0] = 0x1.fd60000000000p+13;
{ uint32_t ea = (c->r[29] + (uint32_t)1100); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1100); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1100); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1100); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[29] + (uint32_t)1100); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)1100); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B2F18; }
{ uint32_t ea = (c->r[29] + (uint32_t)1100); STF32(ea, c->f[0].d); } 
L_802B2F18:
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
c->r[0] = LD32((c->r[1] + (uint32_t)84));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)80;
RET();
}
static void fn_802A26D8(CPU* c) {
c->f[0].u = c->f[2].u ^ 0x8000000000000000ull;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802A26EC; }
c->f[1].u = c->f[0].u;
RET();
L_802A26EC:
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(1))) RET();
c->f[1].u = c->f[2].u;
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
static void fn_802A272C(CPU* c) {
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[0].d = 0x1.0624dd2f1a9fcp-10;
{ double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[3].d)); c->f[1].d = v; c->ps1[1] = v;  }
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
// B187: these three callers supply a matched pair of steering matrices.
// The CPU is private to apply(), its scratch registers and stack are
// discarded, and neither output can overlap the source KartBody.
// Retain both double divides, all PAL float roundings and the table index.
static __attribute__((noinline)) void fn_802A2CA0(CPU* c) {
    const float degrees=float(180.0*c->f[1].d);
    double x=degrees;
    __asm__ volatile("vdiv.f64 %P0,%P0,%P1":"+w"(x):"w"(0x1.920c4a0000000p+1));
    x=float(x);
    __asm__ volatile("vmul.f64 %P0,%P0,%P1":"+w"(x):"w"(16384.));
    x=float(x);
    __asm__ volatile("vdiv.f64 %P0,%P0,%P1":"+w"(x):"w"(90.));
    const float converted=float(x);
    const uint32_t entry=p32(&JMath::sincosTable_)+((uint32_t(FCTIWZ(converted))>>2)&0x3ff8u);
    const float sine=LDF32(entry),cosine=LDF32(entry+4);
    auto emit=[&](uint32_t out) __attribute__((always_inline)) {
        STF32(out,cosine);STF32(out+16,0);STF32(out+32,-sine);
        STF32(out+4,0);STF32(out+20,1);STF32(out+36,0);
        STF32(out+8,sine);STF32(out+24,0);STF32(out+40,cosine);
    };
    emit(c->r[4]);
    emit(c->r[5]);
}

    static __attribute__((always_inline)) inline bool pedal133(KartStrat*self){
        // pedal133. Outer DoAccel retains all PAL admission checks.
        const uint32_t body=LD32(p32(self)),ctrl=p32(GetKartCtrl());
        const unsigned slot=LD8(body+1459),off=slot*4;
        const uint32_t kart=LD32(ctrl+160+off);
        const bool other=(LD32(kart+1400)&1)&&LD8(kart+1458);
        const uint32_t pad=LD32(ctrl+32+slot*8+(other?4:0));
        // B179 wheels. Shifting out the sign makes finite words < ff000000.
        // Combine the checks inside an already validated owner, never
        // dereference a later suspension before the previous one passed.
        auto finite4=[](uint32_t a, uint32_t b, uint32_t c, uint32_t d) __attribute__((always_inline)) {
            unsigned ok;
            __asm__("cmp %[limit],%[a],lsl #1\n"
                    "cmphi %[limit],%[b],lsl #1\n"
                    "cmphi %[limit],%[c],lsl #1\n"
                    "cmphi %[limit],%[d],lsl #1\n"
                    "movhi %[ok],#1\n"
                    "movls %[ok],#0"
                    : [ok]"=r"(ok) : [limit]"r"(0xff000000u),
                      [a]"r"(LD32(a)),[b]"r"(LD32(b)),[c]"r"(LD32(c)),[d]"r"(LD32(d)):"cc");
            return ok;
        };
        auto regular179=[&]() __attribute__((always_inline)) {
            if(!(LD32(body+1400)&4))return true;
            if(!finite4(body+968,body+972,body+976,body+980)||
               !finite4(body+984,body+988,body+992,body+996)||
               !finite4(body+1092,body+1112,body+1296,kart+1092))return false;
            #pragma GCC unroll 4
            for(unsigned i=0;i<4;i++){
                const uint32_t w=LD32(ctrl+192+slot*16+i*4);
                if(!w||!finite4(w+268,w+272,w+632,w+632))return false;
            }
            #pragma GCC unroll 3
            for(unsigned i=0;i<3;i++){
                const uint32_t m=body+272+4*i;
                if(!finite4(body+608+4*i,m,m+16,m+32))return false;
            }
            return true;
        };
        if(!regular179())return false;
        ST8(body+1475,LD8(body+1475)&0xfa);
        if(!(LD32(body+1400)&4))return true;
        if(uint8_t(p<KartCheck>(LD32(kart+200))->CheckCrash()))return true;
        auto get=[](uint32_t a)->double{return LDF32(a);};
        // Match J168c fma at 0x48d3bc including NaN operand order.
        auto muladd170=[](double x,double y,double acc){
            __asm__ volatile("vmla.f64 %P0, %P1, %P2" : "+w"(acc) : "w"(x),"w"(y));
            return acc;
        };
        auto ease=[&](uint32_t a,double goal,double rate){
            const double before=get(a),delta=float(goal-before);
            const double v=float(muladd170(rate,delta,before));
            STF32(a,v);
            if(v<0x1.0624dd2f1a9fcp-10&&v> -0x1.0624dd2f1a9fcp-10)STF32(a,0);
        };
        auto clamp=[](double x,double lim){return x< -lim?-lim:x>lim?lim:x;};
        double target=get(body+976);
        if(LD32(body+1392)&0x08000020)target=float(target*0x1.99999ap-3);
        const uint32_t ctl=p32(GetKartCtrl());
        if(LD32(pad+24)&LD32(LD32(ctl+96+off))){
            const double step=get(body+980),old=get(body+968);
            const bool up=old<target;
            const double v=float(up?old+step:old-step);
            STF32(body+968,(up?v>target:v<target)?target:v);
        }else{
            ease(body+968,0.,0x1.99999ap-4);
            if(get(body+968)<0.5)STF32(body+968,0);
        }
        auto wheel=[&](unsigned i){return LD32(p32(GetKartCtrl())+192+16*slot+4*i);};
        double prior=0.,total=0.;
        for(unsigned i=0;i<4;i++)prior=float(prior+get(wheel(i)+272));
        if(LD32(body+120)!=6 && LD32(body+1444) &&
           (LD32(pad+24)&LD32(LD32(p32(GetKartCtrl())+96+off)+4))){
            ease(body+972,get(body+984),get(body+988));
            ST8(body+1475,LD8(body+1475)|4);
            if(!(LD8(body+1475)&2))p<KartSound>(LD32(p32(GetKartCtrl())+416+off))->DoBrakeSound();
        }else STF32(body+972,0);
        // Read these once after the last controller/sound call.
        const float accel=LDF32(body+968),brake=LDF32(body+972);
        const float drag=LDF32(body+992);
        float cap=LDF32(body+996);
        // Keep the old F32 -> F64 -> F32 handling of a selected denormal cap.
        __asm__ volatile("vmul.f32 %0,%0,%1":"+t"(cap):"t"(1.f));
        auto clip179=[](float x,float l){return x< -l?-l:x>l?l:x;};
        for(unsigned i=0;i<4;i++){
            const uint32_t w=wheel(i);
            float x=LDF32(w+272)+accel,y=LDF32(w+632)+accel;
            x=x-clip179(x,drag);y=y-clip179(y,1.f);
            x=clip179(x,cap);y=clip179(y,cap);
            STF32(w+272,x-brake);
            STF32(w+632,y);
            total=float(total+y);
        }
        // All three columns retain intermediate rounding and accrued flags.
        volatile float coord[3];
        for(unsigned i=0;i<3;i++){
            const uint32_t m=body+272+4*i;
            const double a=float(get(m+16)*get(body+612));
            const double b=float(muladd170(get(m),get(body+608),a));
            coord[i]=float(muladd170(get(m+32),get(body+616),b));
        }
        const uint32_t current=LD32(p32(GetKartCtrl())+160+LD8(body+1459)*4);
        constexpr double scale=0x1.147ae2p+1;
        const double speed=(LD32(current+1400)&0x200)?0.:float(scale*get(current+1092));
        if(speed<=50.&&speed>10.&&get(body+1296)>0x1.389aaap+1){
            if(!regular179())return false;
        ST8(body+1475,LD8(body+1475)&0xfa);
            ST8(body+1475,LD8(body+1475)|2);
        }else ST8(body+1475,LD8(body+1475)&0xfd);
        constexpr double factor=0x1.47ae14p-6;
        const float raw=float(scale*get(body+1092));
        const bool stopped=get(body+1112)<1.;
        double vel=stopped?0.:raw;
        if(double(coord[2])<0.)vel=-vel;
        const bool hold=(LD32(body+1400)&0x200)!=0;
        for(unsigned i=0;i<4;i++){
            const uint32_t w=wheel(i);
            const float spin=float(factor*get(w+272));
            const double bias=stopped?0.:spin;
            volatile float angle=float(muladd170(factor,vel,bias));
            const double delta=hold?0.:clamp(angle,0x1.be93e2p-2);
            const double phase=float(get(w+268)+delta);
            STF32(w+268,phase>0x1.91eb851eb851fp+1||phase< -0x1.91eb851eb851fp+1?0:phase);
        }
        volatile float ratio=float(get(body+1112)/60.);
        double mult=ratio;
        if(mult>2.)mult=2.;
        if(!LD32(body+1444)){STF32(body+1100,total);mult=2.;}
        else STF32(body+1100,prior);
        if(get(body+1100)<0.)STF32(body+1100,0);
        STF32(body+1100,float(get(body+1100)*40.));
        STF32(body+1100,float(get(body+1100)*mult));
        STF32(body+1100,float(get(body+1100)+300.));
        if(get(body+1100)>0x1.fd6p+13)STF32(body+1100,0x1.fd6p+13);
        return true;
    }
template<void(*F)(CPU*)> static __attribute__((noinline)) void apply(KartStrat* self){
    alignas(16) u8 stack[768];CPU c={};c.r[1]=p32(stack+sizeof(stack)-32);c.r[3]=p32(self);F(&c);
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

#include "Inagaki/GameSoundMgr.h"
#include "Kaneshige/Course/CrsGround.h"
#include "Kaneshige/RaceMgr.h"
#include "Kawano/driver.h"
#include "Osako/kartPad.h"
#include "Sato/ItemObjMgr.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/kartCtrl.h"

#include "Jsystem/JAudio/JASFakeMatch2.h"
#include "Yamamoto/kartParams.h"
#include "kartEnums.h"

void KartCtrl::SetPadClear(KartGamePad *kartGamePad) {
    kartGamePad->mButtons.mButton = 0;
    kartGamePad->mButtons.mTrigger = 0;
    kartGamePad->mButtons.mRelease = 0;
    kartGamePad->mMainStick.mX = 0.0f;
    kartGamePad->mMainStick.mY = 0.0f;
    kartGamePad->mSubStick.mX = 0.0f;
    kartGamePad->mSubStick.mY = 0.0f;
}

void KartCtrl::SetWanWanPadClear(KartGamePad *kartGamePad) {
    kartGamePad->mButtons.mButton = 0;
    kartGamePad->mButtons.mTrigger = 0;
    kartGamePad->mButtons.mRelease = 0;
    kartGamePad->mMainStick.mY = 0.0f;
    kartGamePad->mSubStick.mX = 0.0f;
    kartGamePad->mSubStick.mY = 0.0f;
}

void KartCtrl::SetGhostPadClear(KartGamePad *kartGamePad) {
    kartGamePad->mButtons.clear();
    kartGamePad->mMainStick.clear();
    kartGamePad->mSubStick.clear();
}

void KartCtrl::PadAllClear(int gamePadIndex) {
    KartBody *kartBody = getKartBody(gamePadIndex);
    // Clear First Kart Player (Driver) Game Pad.
    SetPadClear(getPad(gamePadIndex));
    if ((kartBody->mGameStatus & 1) != 0) {
        // Clear Second Kart Player (Passenger) Game Pad.
        SetPadClear(getCoPad(gamePadIndex));
    }
}

void KartCtrl::DoContCtl(int index) {    
    KartBody *kartBody = getKartBody(index);
    if (RaceMgr::getCurrentManager()->isMirror() != 0) {
        KartGamePad *kartGamePad = GetDriveCont(index);
        kartGamePad->mMainStick.mX = -(kartGamePad->mMainStick.mX);
        if ((kartBody->mGameStatus & 1) != 0) {
            kartGamePad = GetCoDriveCont(index);
            kartGamePad->mMainStick.mX = -(kartGamePad->mMainStick.mX);
        }
    }
    DoContCopy(index);

    if (kartBody->getChecker()->CheckAllClearKey()) {
        KartGamePad *driverCont = GetDriveCont(index);
        SetPadClear(driverCont);
        KartGamePad *coDriverCont = GetCoDriveCont(index);
        SetPadClear(coDriverCont);
        getKartEnemy(index)->ContempLate();
    }

    
    if ((kartBody->mCarStatus & 0x1000) != 0) {
        KartGamePad *driverCont = GetDriveCont(index);
        SetWanWanPadClear(driverCont);
        KartGamePad *coDriverCont = GetCoDriveCont(index);
        SetWanWanPadClear(coDriverCont);
    }
    else if (kartBody->getChecker()->CheckAllClearKeyT()) {
        KartGamePad *driverCont = GetDriveCont(index);
        SetPadClear(driverCont);
        KartGamePad *coDriverCont = GetCoDriveCont(index);
        SetPadClear(coDriverCont);
    }
}

void KartCtrl::DoContCopy(int index) {
    getKartPad(index)->mDriverButton = GetDriveCont(index)->mButtons.mButton;
    getKartPad(index)->mCoDriverButton = GetCoDriveCont(index)->mButtons.mButton;

    getKartPad(index)->mDriverTrigger = GetDriveCont(index)->mButtons.mTrigger;
    getKartPad(index)->mCoDriverTrigger = GetCoDriveCont(index)->mButtons.mTrigger;

    getKartPad(index)->mDriverRelease = GetDriveCont(index)->mButtons.mRelease;
    getKartPad(index)->mCoDriverRelease = GetCoDriveCont(index)->mButtons.mRelease;
}

void KartCtrl::DoContPaste(int index) {
    GetDriveCont(index)->mButtons.mButton = getKartPad(index)->mDriverButton;
    GetCoDriveCont(index)->mButtons.mButton = getKartPad(index)->mCoDriverButton;

    GetDriveCont(index)->mButtons.mTrigger = getKartPad(index)->mDriverTrigger;
    GetCoDriveCont(index)->mButtons.mTrigger = getKartPad(index)->mCoDriverTrigger;

    GetDriveCont(index)->mButtons.mRelease = getKartPad(index)->mDriverRelease;
    GetCoDriveCont(index)->mButtons.mRelease = getKartPad(index)->mCoDriverRelease;
}

f32 KartCtrl::GetItemStickY(int kartPadIndex) {
    return getKartPad(kartPadIndex)->mItemStickY;
}

f32 KartCtrl::GetItemStickX(int kartIndex) {
    if ((getKartBody(kartIndex)->mGameStatus & 0x1) != 0) {
        return 0.0f;
    }
    return 0.0f;
}

u32 KartCtrl::GetItemButton(int kartIndex) {
    return (getKartBody(kartIndex)->mGameStatus & 1) != 0
        ? getKartPad(kartIndex)->mFaceBtnsMask
        : getKartPad(kartIndex)->mItemMask;
}

extern bool ddIntermediateStep;
extern "C" int ddM1Pass;
extern "C" int ddScoreWideUI();
extern unsigned ddOutside191;
void KartCtrl::DoLod() {
    // Culling masks and view-specific LOD are consumed at the next draw.
    // This single-console GP has no victory-screen viewport override.
    if(ddIntermediateStep){
        auto r=RaceMgr::getCurrentManager();
        if(r->isRaceModeGp() && r->getConsoleNumber()==1 && r->getRacePhase()==PHASE_RUNNING)return;
    }
    int kartNumber = GetKartCtrl()->GetKartNumber();
    RaceMgr *raceMgr = RaceMgr::getCurrentManager();
    JGeometry::TVec3f kartDistToCamera;

    ddOutside191=0;
    const bool broad191=raceMgr->getCameraNumber()==1 && raceMgr->getConsoleNumber()==1 &&
        raceMgr->isRaceModeGp() && raceMgr->getRacePhase()==PHASE_RUNNING && raceMgr->isAbleStart();
    for (u16 j = 0; j < raceMgr->getCameraNumber(); j++) {
        KartCam *kartCam = getKartCam(j);
        if(!ddM1Pass)kartCam->SetVictoryScreenPort(j);
        auto *kartClip311=kartCam->GetClipper();
        J3DUClipper extended311;
        if(!j&&!ddM1Pass&&raceMgr->getConsoleNumber()==1&&!raceMgr->isWaitDemoMode()&&
           (raceMgr->isCrsDemoMode()||ddScoreWideUI())){
            extended311=*kartClip311;
            Vec *planes[]={&extended311.mTopPlane,&extended311.mBottomPlane,&extended311.mLeftPlane,&extended311.mRightPlane};
            for(auto plane:planes)if(plane->y!=0.f){
                plane->z*=plane->y>0.f?168.f/120.f:440.f/120.f;
                PSVECNormalize(plane,plane);
            }
            extended311.setNear(8.f);
            kartClip311=&extended311;
        }
        for (int i = 0; i < kartNumber; i++) {
            KartBody *kartBody = getKartBody(i);
            KartDrawer *kartDrawer = RaceMgr::getManager()->getKartDrawer(i);
            raceMgr->getKartInfo(i)->getKartID();

            if (getKartBody(i)->getChecker()->CheckIndication() != 0) {
                // One generous whole-vehicle bound before per-joint and wheel clipping.
                // Discard only remote CPUs. The next display step rebuilds the mask.
                if(broad191 && i>0 && i<8 && raceMgr->getKartInfo(i)->isComKart() && !CheckCamera(i)){
                    const auto &pos=kartBody->mPos;
                    const auto &player=getKartBody(0)->mPos;
                    float dx=pos.x-player.x,dy=pos.y-player.y,dz=pos.z-player.z;
                    Vec center={pos.x,pos.y,pos.z};
                    if(dx*dx+dy*dy+dz*dz>1600.f*1600.f && kartClip311->clip(kartCam->GetMtx(),center,900.f)){
                        ddOutside191 |= 1u<<i;
                        continue;
                    }
                }
                f32 clipperScale = kartCam->GetLodLen();
                if (kartCam->GetCameraMode() == 2) {
                    clipperScale = 18000.0f;
                }

                kartDistToCamera.sub(kartBody->mPos, *kartCam->GetCameraPos());
                if (kartDistToCamera.x > clipperScale || kartDistToCamera.x < -clipperScale) {
                    kartDrawer->setLODLevel(j, 1);
                } else if (kartDistToCamera.y > clipperScale || kartDistToCamera.y < -clipperScale) {
                    kartDrawer->setLODLevel(j, 1);
                } else if (kartDistToCamera.z > clipperScale || kartDistToCamera.z < -clipperScale) {
                    kartDrawer->setLODLevel(j, 1);
                } else {
                    kartDrawer->setLODLevel(j, 0);
                }

                clipperScale = kartCam->GetClipperScale();
                kartBody->mBodyModel->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);

                clipperScale = 0.85f * kartCam->GetClipperScale();
                kartBody->mExModels[0]->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);
                kartBody->mExModels[1]->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);

                getKartSus(i * 4 + 0)->mWheel->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);
                getKartSus(i * 4 + 1)->mWheel->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);
                getKartSus(i * 4 + 2)->mWheel->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);
                getKartSus(i * 4 + 3)->mWheel->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);

                if ((kartBody->mGameStatus & 0x1000) != 0) {
                    getKartSus(i * 4 + 0)->mShock->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);
                    getKartSus(i * 4 + 1)->mShock->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);
                    getKartSus(i * 4 + 2)->mShock->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);
                    getKartSus(i * 4 + 3)->mShock->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);

                    getKartSus(i * 4 + 0)->mArm->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);
                    getKartSus(i * 4 + 1)->mArm->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);
                    getKartSus(i * 4 + 2)->mArm->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);
                    getKartSus(i * 4 + 3)->mArm->clipBySphere(j, kartClip311, kartCam->GetMtx(), clipperScale);
                }
            }
        }
    }
    return;
}

int KartCtrl::GetPortPtr(int portNumber) {
    u8 offset;
    switch (RaceMgr::getCurrentManager()->getCameraNumber()) {
        case 1:
            offset = 0;
            break;

        case 2:
            if (RaceMgr::getCurrentManager()->isSubScrExist()) {
                switch (portNumber) {
                    case 0: offset = 0; break;
                    case 1: offset = 7; break;
                    default: break;
                }
            } else {
                switch (portNumber) {
                    case 0: offset = 1; break;
                    case 1: offset = 2; break;
                    default: break;
                }
            }
            break;

        case 3:
        case 4:
            switch (portNumber) {
                case 0: offset = 3; break;
                case 1: offset = 4; break;
                case 2: offset = 5; break;
                case 3: offset = 6; break;
                default: break;
            }
            break;

        default:
            offset = 0;
            break;
    }

    // FIX: This return type is probably incorrect.
    return (int)&viewdata[offset];
}

void KartCtrl::GetCamFovy(int camIndex) {
    getKartCam(camIndex)->GetFovy();
}

void KartCtrl::GetCamAspect(int camIndex) {
    getKartCam(camIndex)->GetAspect();
}

CrsGround *KartCtrl::GetBodyGround(int kartIndex) {
    return &getKartBody(kartIndex)->mBodyGround;
}

CrsGround *KartCtrl::GetRRTireGround(int kartIndex) {
    return &getKartBody(kartIndex)->mKartSus[2]->mCrsGnd; // Rear Right Tire Ground
}

CrsGround *KartCtrl::GetRLTireGround(int kartIndex) {
    return &getKartBody(kartIndex)->mKartSus[3]->mCrsGnd; // Rear Left Tire Ground
}

void KartCtrl::GetBodyPos(int kartIndex, JGeometry::TVec3f *vecBodyPos) {
    KartBody *kartBody = getKartBody(kartIndex);
    vecBodyPos->x = kartBody->mPos.x;
    vecBodyPos->y = kartBody->mPos.y;
    vecBodyPos->z = kartBody->mPos.z;
}

void KartCtrl::GetBodyVel(int kartIndex, JGeometry::TVec3f *vecBodyVel) {
    KartBody *kartBody = getKartBody(kartIndex);
    vecBodyVel->x = kartBody->mVel.x * kartBody->mSpeedScale;
    vecBodyVel->y = kartBody->mVel.y * kartBody->mSpeedScale;
    vecBodyVel->z = kartBody->mVel.z * kartBody->mSpeedScale;
}

// FIX: Add return statements for the following two functions:
bool KartCtrl::GetLeftFTirePos(int kartIndex, Vec *vec) {
    getKartBody(kartIndex);
    GetTirePos(kartIndex, 1, vec);
}

bool KartCtrl::GetRightFTirePos(int kartIndex, Vec *vec) {
    getKartBody(kartIndex);
    GetTirePos(kartIndex, 0, vec);
}

void KartCtrl::GetLeftTirePos(int kartIndex, Vec *vec) {
    getKartBody(kartIndex);
    RaceMgr::getCurrentManager();
    GetTirePos(kartIndex, 3, vec);
}

void KartCtrl::GetRightTirePos(int kartIndex, Vec *vec) {
    getKartBody(kartIndex);
    RaceMgr::getCurrentManager();
    GetTirePos(kartIndex, 2, vec);
}

int KartCtrl::GetTirePos(int kartIndex, int kartTireIndex, Vec *kartTireVect) {
    KartBody* kartBody = getKartBody(kartIndex);
    RaceMgr::getCurrentManager();
    
    u32 idx = kartBody->mIdx;
    u32 kartOffset = kartTireIndex;
    
    kartTireVect->x = (kartBody->mKartSus[kartOffset]->mWheel->getBaseTRMtx()[0][3] - kartBody->_2fc.x * kartBody->mKartSus[kartOffset]->mTireRadius);
    kartTireVect->y = (kartBody->mKartSus[kartOffset]->mWheel->getBaseTRMtx()[1][3] - kartBody->_2fc.y * kartBody->mKartSus[kartOffset]->mTireRadius) 
        + tireOffsetPos[idx];
    kartTireVect->z = (kartBody->mKartSus[kartOffset]->mWheel->getBaseTRMtx()[2][3] - kartBody->_2fc.z * kartBody->mKartSus[kartOffset]->mTireRadius);
    
    return (u8)(kartBody->mKartSus[kartOffset]->_124 & 1);
}

f32 KartCtrl::GeTireG(int kartIndex) {
    return getKartBody(kartIndex)->mTireG.x;
}

f32 KartCtrl::GetCarSpeed(int kartIndex) {
    return (getKartBody(kartIndex)->mGameStatus & 0x200) != 0
        ? 0.0f
        : 2.16f * getKartBody(kartIndex)->mSpeed;
}

f32 KartCtrl::GetCarRpm(int kartIndex) {
    f32 carRpm = getKartBody(kartIndex)->mCarRPM / 5000.0f;
    if (carRpm > 1.0f) {
        carRpm = 1.0f;
    }
    return carRpm;
}


f32 KartCtrl::GetKartRpm(int kartIndex) {
    return getKartBody(kartIndex)->mKartRPM;
}

// MJB - The following two functions are the same, just with
//       the pads for the driver/co-driver inverted.
KartGamePad *KartCtrl::GetDriveCont(int index) {
    if ((getKartBody(index)->mGameStatus & 1) == 0) {
        return getPad(index);
    }
    
    return (GetKartCtrl()->WhichDriver(index) == 0)
        ? getPad(index)     // Driver
        : getCoPad(index);  // Passenger
}

KartGamePad *KartCtrl::GetCoDriveCont(int index) {
    if ((getKartBody(index)->mGameStatus & 1) == 0) {
        return getPad(index);
    }
    
    return (GetKartCtrl()->WhichDriver(index) == 0)
        ? getCoPad(index)   // Passenger
        : getPad(index);    // Driver
}

u64 KartCtrl::GetCarStatus(int idx) {
    return getKartBody(idx)->mCarStatus;
}

u32 KartCtrl::GetGameStatus(int idx) {
    return getKartBody(idx)->mGameStatus;
}

void KartCtrl::SetTireDispRound(KartBody *kartBody, KartSus *kartSus, f32 reverse) {
    f32 tireDisp = 0.02f * kartSus->_110;
    f32 speed = 2.16f * kartBody->mSpeed;

    if (kartBody->_458 < 1.0f) {
        speed = 0.0f;
        tireDisp = 0.0f;
    }

    if (reverse < 0.0f) {
        speed = -speed;
    }

    tireDisp += 0.02f * speed;

    if (kartBody->mGameStatus & 0x200) {
        tireDisp = 0.0f;
    } else if (tireDisp > 0.436111f) {
        tireDisp = 0.436111f;
    } else if (tireDisp < -0.436111f) {
        tireDisp = -0.436111f;
    }

    kartSus->_10c += tireDisp;
    if (kartSus->_10c > 3.14 || kartSus->_10c < -3.14) {
        kartSus->_10c = 0.0f;
    }
    return;
}

void KartCtrl::SetKartRpm(KartBody *kartBody, f32 unknownRPM1, f32 unknownRPM2) {
    f32 unknownMultiplier = kartBody->_458 / 60.0f;

    if (unknownMultiplier > 2.0f) {
        unknownMultiplier = 2.0f;
    }

    // Presumably this checks if there was a collision...?
    if (kartBody->getTouchNum() == 0) {
        kartBody->mCarRPM = unknownRPM1;
        unknownMultiplier = 2.0f;
    }
    else {
        kartBody->mCarRPM = unknownRPM2;
    }

    // Ensure car RPM can't be negative.
    if (kartBody->mCarRPM < 0) {
        kartBody->mCarRPM = 0;
    }

    kartBody->mCarRPM *= 40.0f;
    kartBody->mCarRPM *= unknownMultiplier;
    kartBody->mCarRPM += 300.0f;

    // Set upper bounds for car RPM.
    if (kartBody->mCarRPM > 16300.0f) {
        kartBody->mCarRPM = 16300.0f;
    }
}

bool KartCtrl::WhichDriver(int kartIndex) {
    return getKartBody(kartIndex)->mDriver != 0;
}

u8 KartCtrl::WhichNowDriver(int kartIndex) {
    return getKartBody(kartIndex)->mDriver;
}

bool KartCtrl::CheckCamera(int kartIndex) {
    KartBody *kartBody = getKartBody(kartIndex);
    return 100 - kartBody->mCameraNum != 0;
}

int KartCtrl::GetCameraNum(int kartIndex) {
    return getKartBody(kartIndex)->mCameraNum;
}

bool KartCtrl::CheckItem(const int kartIndex) {
    return u8((getKartBody(kartIndex)->mCarStatus & 0x80000000) != 0);
}

f32 KartCtrl::GetMaxSpeed(int kartIndex) {
    f32 maxSpeed;
    KartBody *kartBody = getKartBody(kartIndex);

    switch (kartBody->mBodyGround.getAttribute()) {
        case CrsGround::Attr_1:
        case CrsGround::Attr_4:
        case CrsGround::Attr_11:
            maxSpeed = kartBody->_3f0;
            if (kartBody->mBodyGround.getSplashHeight() > 0.0f && (kartBody->mPlayerPosMtx[1][3] - kartBody->mBodyGround.getSplashHeight() < 0.0f)) {
                maxSpeed *= 0.7f;
            }
            break;
        case CrsGround::Attr_12:
            maxSpeed = kartBody->_3f4;
            if (kartBody->mBodyGround.getSplashHeight() > 0.0f && (kartBody->mPlayerPosMtx[1][3] - kartBody->mBodyGround.getSplashHeight() < 0.0f)) {
                maxSpeed *= 0.7f;
            }
            break;
        case CrsGround::Attr_19:
            maxSpeed = kartBody->_3fc;
            if (kartBody->mBodyGround.getSplashHeight() > 0.0f && (kartBody->mPlayerPosMtx[1][3] - kartBody->mBodyGround.getSplashHeight() < 0.0f)) {              
                maxSpeed *= 0.7f;
            }
            break;
        case CrsGround::Attr_0:
        case CrsGround::Attr_3:
            maxSpeed = kartBody->_3f8;
            if (kartBody->mBodyGround.getSplashHeight() > 0 && (kartBody->mPlayerPosMtx[1][3] - kartBody->mBodyGround.getSplashHeight() < 0.0f)) {
                maxSpeed *= 0.7f;     
            }
            break;
        case CrsGround::Attr_Water:
            // Presumably, slow down when in water, e.g. Peach Beach...?
            maxSpeed = kartBody->_3f0;
            if ((kartBody->_1a0[1][3] - kartBody->mBodyGround.getWaterHeight()) < -50.0f) {
                maxSpeed *= 0.3f;
            }
            else if ((kartBody->_1a0[1][3] - kartBody->mBodyGround.getWaterHeight()) < 0.0f) {
                maxSpeed *= 0.7f;
            }
            break;
        default:
            maxSpeed = kartBody->_3f0;
            if (kartBody->mBodyGround.getSplashHeight() > 0.0f && (kartBody->mPlayerPosMtx[1][3] - kartBody->mBodyGround.getSplashHeight() < 0.0f)) {
                maxSpeed *= 0.7f;
            }
            break;
    }
    return maxSpeed;
}

f32 KartCtrl::GetDownSlopeAcc(int kartIndex) {
    KartBody *kartBody = getKartBody(kartIndex);
    f32 slopeNumerator = kartBody->_464;

    if (slopeNumerator < 0.0f && kartBody->_32c.y != 1.0f) {
        slopeNumerator = -slopeNumerator;
        if (slopeNumerator <= 0.0872222f) {
            return 1.0f;
        } else if (slopeNumerator >= 0.785f) {
            slopeNumerator = 0.785f;
        }

        slopeNumerator /= 0.785f;
        return 0.2f * slopeNumerator + 1.0f;
    }

    return 1.0f;
}

f32 KartCtrl::GetDownSlopeSpeed(int kartIndex) {
    KartBody *kartBody = getKartBody(kartIndex);
    f32 slopeNumerator;

    if (kartBody->_464 < 0.0f && kartBody->_32c.y != 1.0f) {
        slopeNumerator = -kartBody->_464;
        if (slopeNumerator <= 0.0523333f) {
            return 0.0f;
        } else if (slopeNumerator >= 0.174444f) {
            slopeNumerator = 0.174444f;
        }
        slopeNumerator /= 0.174444f;
        return 3.0f * slopeNumerator;
    }
    return 0.0f;
}

f32 KartCtrl::GetTireAngle(int kartIndex) {
    return getKartBody(kartIndex)->mTireAngle;
}

bool KartCtrl::GetTandemDir(int index) {
    return !!getKartAnime(index)->IsBack(index);
}

f32 KartCtrl::GetWaterHeight(int kartIndex) {
    KartBody *kartBody = getKartBody(kartIndex);

    
    if (kartBody->mBodyGround.getAttribute() == 0x11) {
        return kartBody->_1a0[1][3] - kartBody->mBodyGround.getWaterHeight();
    }
    else {
        return (kartBody->mBodyGround.getSplashHeight() > 0.0f) ? 
            kartBody->_1a0[1][3] - kartBody->mBodyGround.getSplashHeight() : 0.0f;
    }
}

bool KartCtrl::CheckJugemuSignal() { return mBitfield & 2; }

GameAudio::KartSoundMgr *KartCtrl::GetKartSoundMgr(int kartIndex) {
    KartSound *kartSound = getKartSound(kartIndex);
    return kartSound->mSoundMgr;
}

GameAudio::CharacterSoundMgr *KartCtrl::GetCharacterSoundMgr(int kartIndex) {
    // void DriverModel::getGameAudioCharacterSoundMgr() {}
    // Unusure, requires something with DriverModel
    return mKartLoaders[kartIndex]->mDriverModels[0]->getGameAudioCharacterSoundMgr();
}

f32 KartCtrl::GetKartBodyOffset(int kartIndex) {
    getKartBody(kartIndex);     // MJB - should this be used...?
    return 60.0f;
}

// const in ItemObjMgr is more likely, however that caused issues in ItemObjMgr itself, leaving it here shouldn't cause issues
bool KartCtrl::MakeChangePossible(const int index) {
    KartBody *kartBody = getKartBody(index);
    ItemObjMgr *itemObjMgr = GetItemObjMgr();
    if ((kartBody->mGameStatus & 1) != 0) {
        return false;
    }
    u8 isRollingSlot = ItemObjMgr::getNowTandemDriverNum(index);
    if (isRollingSlot == 0) {
        if (((itemObjMgr->IsRollingSlot(index, 1)) ||
            (itemObjMgr->getKartEquipItem(index, 1) != nullptr)) &&
            (itemObjMgr->getKartEquipItem(index, 0) != nullptr))
        {
            kartBody->mCarStatus |= 0x4000000000ull;       // 0x570
        }
    }
    else {
        if ((itemObjMgr->IsRollingSlot(index, 0) ||
            (itemObjMgr->getKartEquipItem(index, 0) != nullptr)) &&
            (itemObjMgr->getKartEquipItem(index, 1) != nullptr))
        {
            kartBody->mCarStatus |= 0x4000000000ull;       // 0x570
        }
    }
    
    if ((kartBody->mCarStatus & 0x4000000000ull) == 0) {
        return false;
    }
    else if (isRollingSlot == 0) {
        if ((itemObjMgr->IsRollingSlot(index, 1) ||
            (itemObjMgr->getKartEquipItem(index, 1) != nullptr)) &&
            (itemObjMgr->getKartEquipItem(index, 0) == nullptr))
        {
            return true;
        }
    } else {
        if ((itemObjMgr->IsRollingSlot(index, 0) ||
            (itemObjMgr->getKartEquipItem(index, 0) != nullptr)) &&
            (itemObjMgr->getKartEquipItem(index, 1) == nullptr))
        {
            return true;
        }
    }
    return false;
}

bool KartCtrl::CheckTandemItmGet(int kartIndex) {
    getKartBody(kartIndex);
    ItemObjMgr *itemObjMgr = GetItemObjMgr();

    u8 tandemDriverNum = ItemObjMgr::getNowTandemDriverNum(kartIndex);
    if (tandemDriverNum == 0) {
        if (itemObjMgr->getKartEquipItem(kartIndex, 0) != nullptr) {
            return true;
        }
    }
    else {
        if (itemObjMgr->getKartEquipItem(kartIndex, 1) != nullptr) {
            return true;
        }
    }
    return false;
}

bool KartCtrl::CheckTandemItmRollingGet(int kartIndex) {
    getKartBody(kartIndex);
    ItemObjMgr *itemObjMgr = GetItemObjMgr();

    u8 tandemDriverNum = ItemObjMgr::getNowTandemDriverNum(kartIndex);
    if (tandemDriverNum == 0) {
        if (itemObjMgr->IsRollingSlot(kartIndex, 0)) {
            return true;
        }
    }
    else {
        if (itemObjMgr->IsRollingSlot(kartIndex, 1)) {
            return true;
        }
    }
    return false;
}

void KartCtrl::SetObjectPos(int camIndex, JGeometry::TVec3f vecObjectPos) {
    KartDemoCam *kartDemoCam = getKartCam(camIndex)->GetDemoCam();
    kartDemoCam->_8c.set(vecObjectPos);
}

bool KartCtrl::CheckThunderBolt(int kartIndex) {
    return getKartBody(kartIndex)->getThunder()->mFlags & 1;
}

double KartCtrl::GetTireRadius(int kartIndex) {
    return getKartBody(kartIndex)->mKartSus[2]->mTireRadius;
}

bool KartCtrl::IsBurn(int kartIndex) {
    KartDamage *kartDamage = getKartBody(kartIndex)->getDamage();
    return (u8)((kartDamage->mFlags & 0x180) != 0);
}

bool KartCtrl::IsWallReact(int kartIndex) {
    KartBody *kartBody = getKartBody(kartIndex);
    KartTumble *kartTumble = kartBody->getTumble();
    
    if ((kartTumble->_0[4] & 1) != 0) {
        return true;
    }
    else {
        return u8((kartBody->mCarStatus & 0x100000) != 0);
    }
}

u32 KartCtrl::HaveBalloon(int kartIndex) {
    getKartBody(kartIndex);
    return RCMGetKartChecker(kartIndex)->getBalloonNumber() == 0;
}

int KartCtrl::GetDriftCnt(int kartIndex) {
    KartBody *kartBody = getKartBody(kartIndex);
    
    if ((kartBody->mCarStatus & 3) != 0) {
        return (u8)(kartBody->mMTState + 1);
    }
    return 0;
}

bool KartCtrl::IsMiniGame() {
    RaceMgr *raceMgr = RaceMgr::getCurrentManager();
    if (raceMgr->getRaceMode() == BALLOON_BATTLE|| raceMgr->getRaceMode() == ROBBERY_BATTLE 
        || raceMgr->getRaceMode() == BOMB_BATTLE || raceMgr->getRaceMode() == ESCAPE_BATTLE) {
        return true;
    }
    return false;
}

bool KartCtrl::IsMiniGameEnd() {
    if (GetKartCtrl()->IsMiniGame()) {
        RaceMgr *raceMgr = RaceMgr::getCurrentManager();
        if (raceMgr->isRaceEnd() != 0) {
            return true;
        }
    }
    return false;
}

u8 KartCtrl::CheckWinner() {
    int kartNumber = GetKartCtrl()->GetKartNumber();
    
    for (int kartIndex = 0; kartIndex < kartNumber; kartIndex++) {
        KartBody *kartBody = GetKartCtrl()->getKartBody(kartIndex);
        KartChecker *kartChecker = RCMGetKartChecker(kartBody->mMynum);
        int rank = kartChecker->getRank();
        if (kartChecker->getRank() == 1) {
            return kartBody->mMynum;
        }
    }
    return 1;
}

void KartCtrl::GetKartEffctVel(int kartIndex, JGeometry::TVec3f *vecKartEffectVel) {
    KartBody *kartBody = getKartBody(kartIndex);

    if ((kartBody->mGameStatus & 0x2000) != 0) {
        vecKartEffectVel->set(kartBody->mEffctVel);
    }
    else {
        vecKartEffectVel->zero();
    }
}

bool KartCtrl::CheckChange(int kartIndex) {
    KartBody* kartBody = getKartBody(kartIndex);

    if (static_cast<DriverModel*>(kartBody->mExModels[0])->IsChange() != 0 || static_cast<DriverModel*>(kartBody->mExModels[1])->IsChange() != 0)
        return true;
    return false;
}

bool KartCtrl::CheckMatchless(int kartIndex) {
    KartBody* kartBody = getKartBody(kartIndex);
    return kartBody->getCrash()->CheckMatchlessTimer();
}

bool KartCtrl::CheckReverse(int kartIndex) {
    KartBody* kartBody = getKartBody(kartIndex);
    return kartBody->_5c3 & 2;
}

f32 KartCtrl::GetKartScale(int kartIndex) {
    KartBody *kartBody = getKartBody(kartIndex);
    return (kartBody->getThunder()->mFlags & 1) != 0
        ? kartBody->getThunder()->mScale    // You've been... THUNDERSTRUCK!
        : 1.0f;
}

RivalKart *KartCtrl::getKartEnemy(int kartIndex) {
    return mRivalKarts[kartIndex];
}

CLPoint *KartCtrl::GetKartCenterPtr(int kartIndex) {
    return getKartTarget(kartIndex)->mCenter;
}

void KartCtrl::EnemyInit(int kartIndex) {
    getKartEnemy(kartIndex)->Init();
}

void KartCtrl::EnemyResetInit(int kartIndex) {
    getKartEnemy(kartIndex)->ResetInit();
}

bool KartCtrl::CheckZoomWinConsole() { return mBitfield & 4; }

void KartCtrl::SetUpMiniTurbo(int kartIndex, unsigned char setupMiniTurbo) {
    getKartBody(kartIndex)->mMTState = setupMiniTurbo;
}

void KartStrat::DoStepAccel() {
    auto dr=RCMGetManager();auto dc=GetKartCtrl();
    if(dr&&dr->mRaceInfo&&dr->getConsoleNumber()==1&&(dr->isRaceModeGp()||dr->isRaceModeTA())&&mBody&&unsigned(mBody->mMynum)<8&&dc&&dc->GetDriveCont(mBody->mMynum)){ddpedals::apply<ddpedals::fn_802B21C4>(this);return;}
    KartBody *kartBody = mBody;
    int index = kartBody->mMynum;

    KartGamePad *kartGamePadDriver = GetKartCtrl()->GetDriveCont(index);
    KartGamePad *kartGamePadPassenger = GetKartCtrl()->GetCoDriveCont(index);

    if (kartGamePadDriver->testButton(GetKartCtrl()->getKartPad(index)->mAccelBtn)) {
        kartBody->_3c8 = GetKartCtrl()->fcnvge(kartBody->_3c8, kartBody->_3d0, kartBody->_3d4, kartBody->_3d4);
    } else {
        GetKartCtrl()->ChaseFnumber(&kartBody->_3c8, 0.0f, 0.8f);
    }

    if (kartGamePadPassenger->testButton(GetKartCtrl()->getKartPad(index)->mAccelBtn)) {
        GetKartCtrl()->getKartAnime(index)->DoStartRunStartAnime(index);
    } else {
        GetKartCtrl()->getKartAnime(index)->DoStartRunEndAnime(index);
    }

    f32 carRPM = 0.0f;
    for (int i = 0; i < 4; i++) {
        KartSus *kartSus = GetKartCtrl()->getKartSus(i + (index * 4));
        kartSus->_278 += kartBody->_3c8;
        kartSus->_278 -= GetKartCtrl()->LimmtNumber(kartSus->_278, 1.0f);
        kartSus->_278 = GetKartCtrl()->LimmtNumber(kartSus->_278, kartBody->_3e4);
        carRPM += kartSus->_278;
    }
    kartBody->mCarRPM = carRPM;
    if (kartBody->mCarRPM < 0.0f) {
        kartBody->mCarRPM = 0.0f;
    }
    kartBody->mCarRPM *= 40.0f;
    kartBody->mCarRPM *= 2.0f;
    kartBody->mCarRPM += 300.0f;
}

void KartStrat::DoStepSterr() {
    auto dr=RCMGetManager();auto dc=GetKartCtrl();
    if(dr&&dr->mRaceInfo&&dr->getConsoleNumber()==1&&(dr->isRaceModeGp()||dr->isRaceModeTA())&&mBody&&unsigned(mBody->mMynum)<8&&dc&&dc->GetDriveCont(mBody->mMynum)){ddpedals::apply<ddpedals::fn_802B23C8>(this);return;}    
    KartBody *kartBody = mBody;
    int index = kartBody->mMynum;
    RaceMgr *raceMgr = RaceMgr::getCurrentManager();

    KartSus *kartSus1 = GetKartCtrl()->getKartSus((index * 4) + 0);
    KartSus *kartSus2 = GetKartCtrl()->getKartSus((index * 4) + 1);
    GetKartCtrl()->getKartSus((index * 4) + 2);
    GetKartCtrl()->getKartSus((index * 4) + 3);

    f32 stepSterr = GetKartCtrl()->GetDriveCont(index)->getMainStickX();
    f32 stepSterrUnknown = 10.0f * stepSterr;

    if ((((kartBody->mGameStatus & 8)) && (stepSterrUnknown < 4.0f)) && (stepSterrUnknown > -4.0f)) {
        stepSterrUnknown = 0.0f;
    }

    stepSterr = 10.0f - stepSterrUnknown;

    if ((kartBody->mGameStatus & 8)) {
        kartBody->_38c = GetKartCtrl()->fcnvge(kartBody->_38c, stepSterr, 0.4f, 0.4f);
    } else {
        kartBody->_38c = GetKartCtrl()->fcnvge(kartBody->_38c, stepSterr, 1.8f, 1.8f);
    }

    kartBody->_388 = (kartBody->_38c - 10.0f) / 10.0f;
    GetKartCtrl()->RotYMatrix33(kartSus1->_188, 0.680333f * kartBody->_388);
    GetKartCtrl()->RotYMatrix33(kartSus2->_188, 0.680333f * kartBody->_388);

    if (raceMgr->getRaceMode() != 8) {
        GetKartCtrl()->getKartAnime(index)->DoDriveAnime(index);
    }
}

void KartStrat::DoSterr() {
    auto dr=RCMGetManager();auto dc=GetKartCtrl();
    if(dr&&dr->mRaceInfo&&dr->getConsoleNumber()==1&&(dr->isRaceModeGp()||dr->isRaceModeTA())&&mBody&&unsigned(mBody->mMynum)<8&&dc&&dc->GetDriveCont(mBody->mMynum)){ddpedals::apply<ddpedals::fn_802B2534>(this);return;}
    KartBody *kartBody = mBody;
    int myNum = kartBody->mMynum;
    RaceMgr *raceMgr = RaceMgr::getCurrentManager();
    // Based on the variables stored below, we only need to modify the front
    // tires as they indicate the direction the kart is being steered.
    KartSus *kartSus1 = GetKartCtrl()->getKartSus(myNum * 4);
    KartSus *kartSus2 = GetKartCtrl()->getKartSus(myNum * 4 + 1);
    GetKartCtrl()->getKartSus(myNum * 4 + 2);
    GetKartCtrl()->getKartSus(myNum * 4 + 3);

    KartGamePad *kartGamePad = GetKartCtrl()->GetDriveCont(myNum);
    f32 steeringInput = 1.8f;
    
    if ((kartBody->mGameStatus & 4) == 0) {
        return;
    }
    if ((kartBody->mCarStatus & 2) != 0) {
        kartBody->_4a4 = -steeringInput;
        steeringInput = (kartGamePad->getMainStickX() - steeringInput) * 0.5f;

        if (steeringInput > -0.65f) {
            steeringInput *= 0.05f;
        } else if (steeringInput <= -1.4f) {
            steeringInput *= 1.35f;
        } else if (steeringInput <= -1.3f) {
            steeringInput *= 1.3f;
        } else if (steeringInput <= -1.0f) {
            steeringInput *= 1.2f;
        } else if (steeringInput <= -0.9f) {
            steeringInput *= 1.15f;
        }
        kartBody->mSterrFrame = steeringInput;

    } else if ((kartBody->mCarStatus & 1) != 0) {
        kartBody->_4a4 = steeringInput;
        steeringInput = (kartGamePad->getMainStickX() + steeringInput) * 0.5f;
        
        if (steeringInput < 0.65f) {
            steeringInput *= 0.05f;
        } else if (steeringInput >= 1.4f) {
            steeringInput *= 1.35f;
        } else if (steeringInput >= 1.3f) {
            steeringInput *= 1.3f;
        } else if (steeringInput >= 1.0f) {
            steeringInput *= 1.2f;
        } else if (steeringInput >= 0.9f) {
            steeringInput *= 1.15f;
        }
        kartBody->mSterrFrame = steeringInput;

    } else {
        if (kartBody->_4a4 != 0.0f) {
            GetKartCtrl()->ChaseFnumber(&kartBody->_4a4, 0.0f, 0.45f);
            steeringInput = (kartBody->_4a4 + kartGamePad->getMainStickX()) / 2.0f;
        } else {
            steeringInput = kartGamePad->getMainStickX();
        }
        
        kartBody->mSterrFrame = steeringInput;
    }

    if (steeringInput > 1.0f) {
        steeringInput = 1.0f;
    }
    if (steeringInput < -1.0f) {
        steeringInput = -1.0f;
    }

    f32 inputStrength = 0.3f;
    f32 stickX = kartGamePad->getMainStickX();
    if (stickX != 0.0f) {
        if (stickX < 0.0f) {
            stickX = -stickX;
        }
        inputStrength *= stickX;
        if (inputStrength <= 0.01f) {
            inputStrength = 0.01f;
        }
    }

    f32 steeringSensitivity = 20.0f - (kartBody->mSpeed * 0.13333334f);
    if (steeringSensitivity <= 1.0f) {
        steeringSensitivity = 1.0f;
    }
    if (steeringSensitivity >= 20.0f) {
        steeringSensitivity = 20.0f;
    }

    if ((kartBody->mCarStatus & 3) == 0) {
        steeringSensitivity = 11.0f;
        if (GetKartCtrl()->GetCarSpeed(myNum) <= 30.0f) {
            steeringSensitivity = 14.0f;
        }
    }

    GetKartCtrl()->ChaseFnumber(&kartBody->mTireAngle, (3.141f * (-steeringInput * steeringSensitivity)) / 180.0f, inputStrength);
    if (raceMgr->getRaceMode() == 8 || kartBody->getChecker()->CheckCrash() == 1) {
        kartBody->mTireAngle = 0.0f;
    }

    GetKartCtrl()->RotYMatrix33(kartSus1->_128, kartBody->mTireAngle);
    GetKartCtrl()->RotYMatrix33(kartSus2->_128, kartBody->mTireAngle);

    f32 speedAdjustment = kartGamePad->getMainStickX() * 10.0f;
    if ((((kartBody->mGameStatus & 8) != 0) && (speedAdjustment < 4.0f)) && (speedAdjustment > -4.0f)) {
        speedAdjustment = 0.0f;
    }

    f32 adjustment = 10.0f - speedAdjustment;
    if ((kartBody->mGameStatus & 8) != 0) {
        kartBody->_38c = GetKartCtrl()->fcnvge(kartBody->_38c, adjustment, 0.4f, 0.4f);
    } else {
        kartBody->_38c = GetKartCtrl()->fcnvge(kartBody->_38c, adjustment, 1.8f, 1.8f);
    }

    kartBody->_388 = (kartBody->_38c - 10.0f) / 10.0f;
    GetKartCtrl()->RotYMatrix33(kartSus1->_188, kartBody->_388 * 0.680333f);
    GetKartCtrl()->RotYMatrix33(kartSus2->_188, kartBody->_388 * 0.680333f);

    if (raceMgr->getRaceMode() != 8) {
        // Wait... what? Why...? Why duplicate code??? Why, I say... WHY?!
        if (steeringInput < 0.0f) {
            steeringInput = 10.0f - (10.0f * steeringInput);
        } else {
            steeringInput = 10.0f - (10.0f * steeringInput);
        }

        kartBody->_384 = GetKartCtrl()->fcnvge(kartBody->_384, steeringInput, 0.85f, 0.85f);
        kartBody->mFrame = (kartBody->_384 - 10.0f) / 10.0f;
    }
    
    return;
}

void KartStrat::DoAccel() {
    auto dr=RCMGetManager();auto dc=GetKartCtrl();
    if(dr&&dr->mRaceInfo&&dr->getConsoleNumber()==1&&(dr->isRaceModeGp()||dr->isRaceModeTA())&&mBody&&unsigned(mBody->mMynum)<8&&dc&&dc->GetDriveCont(mBody->mMynum)){if(!ddpedals::pedal133(this))ddpedals::apply<ddpedals::fn_802B2A2C>(this);return;}    
    KartBody *kartBody = mBody;
    int index = kartBody->mMynum;
    KartGamePad *kartGamePad = GetKartCtrl()->GetDriveCont(index);
    kartBody->_5c3 &= ~5;

    if ((kartBody->mGameStatus & 4) == 0) {
        return;
    }

    if (GetKartCtrl()->getKartBody(index)->getChecker()->CheckCrash()) {
        return;
    }

    f32 unknownRPM2 = kartBody->_3d0;
    if ((kartBody->mCarStatus & 0x8000020) != 0) {
        unknownRPM2 *= 0.2f;
    }

    if (kartGamePad->testButton(GetKartCtrl()->getKartPad(index)->mAccelBtn)) {
        kartBody->_3c8 = GetKartCtrl()->fcnvge(
            kartBody->_3c8, unknownRPM2, kartBody->_3d4, kartBody->_3d4);
    } else {
        GetKartCtrl()->ChaseFnumber(&kartBody->_3c8, 0.0f, 0.1f);
        if (kartBody->_3c8 < 0.5f) {
            kartBody->_3c8 = 0.0f;
        }
    }

    f32 unknownRPM3 = 0.0f;
    f32 unknownRPM1 = 0.0f;

    for (int i = 0; i < 4; i++) {
        unknownRPM3 += GetKartCtrl()->getKartSus(i + (index * 4))->_110;
    }

    if ((kartBody->mBodyGround.getAttribute() != CrsGround::Attr_6) && (kartBody->getTouchNum() != 0) && kartGamePad->testButton(GetKartCtrl()->getKartPad(index)->mBtnB)) {
        GetKartCtrl()->ChaseFnumber(&kartBody->_3cc, kartBody->_3d8, kartBody->_3dc);
        kartBody->_5c3 |= 4;
        if ((kartBody->_5c3 & 2) == 0) {
            GetKartCtrl()->getKartSound(index)->DoBrakeSound();
        }
    } else {
        kartBody->_3cc = 0.0f;
    }
    
    for (int i = 0; i < 4; i++) {
        KartSus *kartSus = GetKartCtrl()->getKartSus(i + (index * 4));
        kartSus->_110 += kartBody->_3c8;
        kartSus->_278 += kartBody->_3c8;
        kartSus->_110 -= GetKartCtrl()->LimmtNumber(kartSus->_110, kartBody->_3e0);
        kartSus->_278 -= GetKartCtrl()->LimmtNumber(kartSus->_278, 1.0f);
        kartSus->_110 = GetKartCtrl()->LimmtNumber(kartSus->_110, kartBody->_3e4);
        kartSus->_278 = GetKartCtrl()->LimmtNumber(kartSus->_278, kartBody->_3e4);
        kartSus->_110 -= kartBody->_3cc;
        unknownRPM1 += kartSus->_278;
    }

    JGeometry::TVec3f vecVelocity;
    GetKartCtrl()->DevMatrixByVector(&vecVelocity, (Vec *)&kartBody->mVel.x, kartBody->_110);

    if (GetKartCtrl()->GetCarSpeed(kartBody->mMynum) <= 50.0f && ((GetKartCtrl()->GetCarSpeed(kartBody->mMynum) > 10.0f) && (kartBody->_510 > 2.44222f))) {
        kartBody->_5c3 &= ~5;
        kartBody->_5c3 |= 2;
    } else {
        kartBody->_5c3 &= ~0x2;
    }

    for (int i = 0; i < 4; i++) {
        KartSus *kartSus = GetKartCtrl()->getKartSus(i + (index * 4));
        GetKartCtrl()->SetTireDispRound(kartBody, kartSus, vecVelocity.z);
    }
    
    GetKartCtrl()->SetKartRpm(kartBody, unknownRPM1, unknownRPM3);
}

void KartCtrl::HaveRabbit() {
    RaceMgr *raceMgr = RaceMgr::getCurrentManager();
    int kartNumber = GetKartNumber();
    
    if (raceMgr->getRaceMode() != ESCAPE_BATTLE) 
        return;

    KartBody *kartBody;
    bool haveRabbit = false;
    for (int i = 0; i < kartNumber; i++) {
        kartBody = getKartBody(i);
        if (kartBody->getItem()->_0[8] != 0) {
            haveRabbit = true;
        }
    }

    // MJB - Shine thief's music controls, maybe...?
    //       Rabbit might refer to the person with the shine...
    if (haveRabbit && (kartBody->getItem()->_0[9] == 0)) {
        getKartSound(kartBody->mMynum)->DoShineStartBGM();
        kartBody->getItem()->_0[9] = 1;
    } else if (!haveRabbit && (kartBody->getItem()->_0[9] != 0)) {
        getKartSound(kartBody->mMynum)->DoShineStopBGM();
        kartBody->getItem()->_0[9] = 0;
    }
}

#if defined(__arm__) && defined(__VFP_FP__)
__asm__(".set memset,ddLocalSpanFill");
#endif
