#include <stdint.h>
#include <math.h>
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/Course/CrsArea.h"
#include "Kaneshige/Course/CrsGround.h"
#include "Yamamoto/kartCamera.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/kartCtrl.h"
#include "JSystem/JMath/JMath.h"
extern "C" double fma(double,double,double);
#include "Kameda/J2DManager.h"
#include "Kaneshige/RaceDirector.h"
#include "Sato/GeographyObjMgr.h"
#include "Shiraiwa/JugemMain.h"
namespace ddracecam {
static inline double ddExactFMA(double a,double b,double c){if(double(float(a))==a&&double(float(b))==b)return a*b+c;return ::fma(a,b,c);}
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

static int32_t FCTIWZ(double d){if(d!=d||d<=-2147483648.)return INT32_MIN;if(d>=2147483647.)return INT32_MAX;return (int32_t)d;}
static void fn_8029E080(CPU*){} // PAL blr (debug text)
static void fn_802B3508(CPU*c){p<KartCam>(c->r[3])->SetFovyData();}
static void fn_802B7490(CPU*c){p<KartCam>(c->r[3])->InitRaceBackView();}
static void fn_8010C0C4(CPU*c){c->f[1].d=atan2(c->f[1].d,c->f[2].d);}
static void fn_802B1430(CPU*c){c->f[1].d=p<KartCtrl>(c->r[3])->GetCarSpeed(c->r[4]);}
static void fn_80189DB8(CPU*c){p<CrsArea>(c->r[3])->search(c->r[4],*p<JGeometry::TVec3f>(c->r[5]));}
static void fn_80189F0C(CPU*c){p<CrsArea>(c->r[3])->getRoofPosition(p<JGeometry::TVec3f>(c->r[4]));}
static void fn_8017EA48(CPU*c){new(p<void>(c->r[3])) CrsGround(p<Course>(c->r[4]));}
static void fn_8017EB5C(CPU*c){p<CrsGround>(c->r[3])->search(*p<JGeometry::TVec3f>(c->r[4]),*p<JGeometry::TVec3f>(c->r[5]));}
static void fn_80180370(CPU*c){c->f[1].d=p<CrsGround>(c->r[3])->getHeight();}
static void fn_80180378(CPU*c){p<CrsGround>(c->r[3])->getNormal(p<JGeometry::TVec3f>(c->r[4]));}
static void fn_80180394(CPU*c){c->r[3]=p<CrsGround>(c->r[3])->getCameraCode();}
static void fn_8018048C(CPU*c){c->f[1].d=p<CrsGround>(c->r[3])->getSplashHeight();}
static void fn_80180748(CPU*c){c->f[1].d=p<CrsGround>(c->r[3])->getWaterHeight();}
static void fn_801246C0(CPU*c){auto j=p<J2DManager>(c->r[3]);if(j)j->startPreRace();}
static void fn_801246F0(CPU*c){c->r[3]=p<J2DManager>(c->r[3])->getPreRaceWipeType();}
static void fn_8017E790(CPU*c){c->r[3]=p32(p<CrsData>(c->r[3])->getCameraData(int(c->r[4])));}
static void fn_8017E7C4(CPU*c){p<CrsData::Camera>(c->r[3])->getFrontDirection(p<JGeometry::TVec3f>(c->r[4]));}
static void fn_8017E848(CPU*c){c->r[3]=p32(p<CrsData>(c->r[3])->getPathData(c->r[4]));}
static void fn_8017E874(CPU*c){c->r[3]=p32(p<CrsData>(c->r[3])->getPointData(c->r[4],c->r[5]));}
static void fn_801F572C(CPU*c){c->r[3]=p32(p<GeographyObjManager>(c->r[3])->getJugem(c->r[4]));}
static void fn_802CFE58(CPU*c){p<KartDemoCam>(c->r[3])->VsLastCam();}
static void fn_802D16A4(CPU*c){p<KartDemoCam>(c->r[3])->SetMapNextID();}
static void fn_802D1F00(CPU*c){p<KartDemoCam>(c->r[3])->SetStaffNextID();}
static void fn_8017E720(CPU*c){c->r[3]=p<CrsData>(c->r[3])->searchCameraID(c->r[4]);}
static void fn_80189EE4(CPU*c){c->r[3]=p<CrsArea>(c->r[3])->getCameraID();}
static void fn_8019F7E4(CPU*c){c->r[3]=p<RaceDirector>(c->r[3])->requestDemoCameraID();}
static void fn_801807D4(CPU*c){c->f[1].d=p<CrsGround>(c->r[3])->getWallNormal(p<JGeometry::TVec3f>(c->r[4]),p<JGeometry::TVec3f>(c->r[5]));}
static void fn_80124620(CPU*c){p<J2DManager>(c->r[3])->setStatus2Kart(c->r[4],c->r[5]);}
static void fn_802B3134(CPU*c){p<KartCam>(c->r[3])->SetTargetNum(c->r[4]);}
static void fn_802CE51C(CPU*);
static void fn_802CE140(CPU*);
static void fn_802CDE58(CPU*);
static void fn_802CD55C(CPU*);
static void fn_802CCA14(CPU*);
static void fn_802CA5BC(CPU*);
static void fn_802CAA94(CPU*);
static void fn_802CAE20(CPU*);
static void fn_802CB0F4(CPU*);
static void fn_802CB4C4(CPU*);
static void fn_802CB6F4(CPU*);
static void fn_802CBDAC(CPU*);
static void fn_802CC218(CPU*);
static void fn_802B7580(CPU*);
static void fn_802CA204(CPU*);
static void fn_802CA338(CPU*);
static void fn_802CA870(CPU*);
static void fn_802CBA30(CPU*);
static void fn_802CC5BC(CPU*);
static void fn_802A27D0(CPU*);
static void fn_802A2C14(CPU*);
static void fn_802A2D20(CPU*);
static void fn_800A9740(CPU*);
static void fn_800A9774(CPU*);
static void fn_802CE8E8(CPU*);
static void fn_802CEC2C(CPU*);
static void fn_802CF098(CPU*);
static void fn_802CF3C4(CPU*);
static void fn_802D0044(CPU*);
static void fn_802D0404(CPU*);
static void fn_802D0AA4(CPU*);
static void fn_802D0EA4(CPU*);
static void fn_802D0F98(CPU*);
static void fn_802D0FF4(CPU*);
static void fn_802D1170(CPU*);
static void fn_802D11A8(CPU*);
static void fn_802A2764(CPU*);
static void fn_802B075C(CPU*);
static void fn_802B6B98(CPU*);
static void fn_802B60A0(CPU*);
static void fn_802B6240(CPU*);
static void fn_802B6324(CPU*);
static void fn_802B6874(CPU*);
static void fn_802B5348(CPU*);
static void fn_802B5628(CPU*);
static void fn_802B5B68(CPU*);
static void fn_802A2270(CPU*);
static void fn_802A229C(CPU*);
static void fn_802A2384(CPU*);
static void fn_802A272C(CPU*);
static void fn_800A9D6C(CPU*);
static void fn_800AA45C(CPU*);
static void fn_800AA504(CPU*);
static void fn_800AA4A0(CPU*);
static void introMagnitude(CPU*);
static void fn_802CE51C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[3] = LD16((c->r[3] + (uint32_t)56));
c->r[0] = c->r[3] & 0x80u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CE560; }
c->r[5]=p32(RCMGetManager());
c->r[3] = 0x6D690000u;
c->r[4] = c->r[3] + (uint32_t)28265;
c->r[3] = LD32((c->r[5] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)1244));
c->lr = 0x802CE554u; fn_8017E720(c);
c->r[4] = LD32(c->r[31]);
ST32((c->r[4] + (uint32_t)276), c->r[3]); 
goto L_802CE7D8;
L_802CE560:
c->r[0] = c->r[3] & 0x40u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CE5A8; }
c->r[3]=p32(RCMGetManager());
c->r[3] = LD32((c->r[3] + (uint32_t)24));
c->lr = 0x802CE574u; fn_8019F7E4(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((CRB(0))) { goto L_802CE5A8; }
c->r[3]=p32(RCMGetManager());
c->r[3] = LD32((c->r[3] + (uint32_t)24));
c->lr = 0x802CE588u; fn_8019F7E4(c);
c->r[4] = LD32(c->r[31]);
ST32((c->r[4] + (uint32_t)276), c->r[3]); 
c->r[3] = c->r[31];
c->r[0] = LD16((c->r[31] + (uint32_t)56));
c->r[0] = c->r[0] | 0x40u;
ST16((c->r[31] + (uint32_t)56), c->r[0]); 
c->lr = 0x802CE5A4u; fn_802CDE58(c);
goto L_802CE8D4;
L_802CE5A8:
c->r[4] = LD32(c->r[31]);
c->r[0] = LD16((c->r[4] + (uint32_t)232));
c->r[0] = c->r[0] & 0x100u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CE5D4; }
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[0] = LD32((c->r[3] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x40u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CE5D4; }
c->r[3] = c->r[31];
c->lr = 0x802CE5D0u; fn_802CCA14(c);
goto L_802CE8D4;
L_802CE5D4:
c->r[0] = LD16((c->r[31] + (uint32_t)56));
c->r[0] = c->r[0] & 0x40u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CE79C; }
c->r[5] = LD32((c->r[31] + (uint32_t)4));
c->r[3] = c->r[4] + (uint32_t)108;
c->r[4] = 0x1u;
c->r[5] = c->r[5] + (uint32_t)572;
c->lr = 0x802CE5F4u; fn_80189DB8(c);
c->r[7] = LD32(c->r[31]);
c->r[0] = LD16((c->r[7] + (uint32_t)232));
c->r[0] = c->r[0] & 0x100u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CE768; }
c->r[4]=p32(GetKartCtrl());
c->r[30] = 0x0u;
c->r[3] = c->r[30];
c->r[6]=p32(RCMGetManager());
c->r[5] = LD32((c->r[4] + (uint32_t)556));
c->ctr = c->r[5];
c->cr[0] = CMPS((int32_t)c->r[5], 0);
if ((!CRB(1))) { goto L_802CE644; }
L_802CE624:
c->r[0] = c->r[3] + (uint32_t)72;
c->r[4] = LD32((c->r[6] + c->r[0]));
c->r[0] = LD32((c->r[4] + (uint32_t)136));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_802CE644; }
c->r[30] = c->r[30] + (uint32_t)1;
c->r[3] = c->r[3] + (uint32_t)4;
c->ctr--; if ((c->ctr != 0)) {  goto L_802CE624; }
L_802CE644:
c->cr[0] = CMPS((int32_t)c->r[30], (int32_t)c->r[5]);
if ((!CRB(0))) { goto L_802CE768; }
c->r[0] = LD8((c->r[7] + (uint32_t)224));
c->cr[0] = CMPS((int32_t)c->r[30], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_802CE768; }
c->r[3]=p32(GETJ2DManager());
c->r[5] = c->r[30];
c->r[4] = LD8((c->r[7] + (uint32_t)227));
c->lr = 0x802CE668u; fn_80124620(c);
c->r[3] = LD32(c->r[31]);
c->r[4] = c->r[30] & 0xFFu;
c->lr = 0x802CE674u; fn_802B3134(c);
c->r[5] = LD32(c->r[31]);
;
c->r[3]=p32(viewdata);
c->f[1].d=c->ps1[1]=0x1.f400000000000p+8;
c->r[0] = LD8((c->r[5] + (uint32_t)224));
c->r[4] = LD32((c->r[5] + (uint32_t)4));
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->f[2].d=c->ps1[2]=0x1.6542e60000000p-2;
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
c->f[3].d=c->ps1[3]=0x0.0p+0;
c->r[0] = LD32((c->r[4] + (uint32_t)160));
ST32(c->r[5], c->r[0]); 
c->r[4] = LD32(c->r[31]);
c->r[0] = LD32(c->r[4]);
ST32((c->r[31] + (uint32_t)4), c->r[0]); 
c->r[4] = LD32(c->r[31]);
c->r[0] = LD8((c->r[4] + (uint32_t)228));
c->r[0] = (uint32_t)((int32_t)c->r[0] * 40);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[31] + (uint32_t)4));
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)348); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)364); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)848); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); } 
{ double v0 = (double)(float)(c->f[5].d - c->f[0].d), v1 = (double)(float)(c->ps1[5] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)500); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)856); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[0].d), v1 = (double)(float)(c->ps1[4] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)508); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = LD32(c->r[31]);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[5] + (uint32_t)500;
c->r[5] = c->r[5] + (uint32_t)488;
c->lr = 0x802CE71Cu; fn_802A2384(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)20;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
c->r[6] = LD32(c->r[31]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CE748u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x33u;
c->lr = 0x802CE75Cu; fn_8029E080(c);
c->r[0] = LD16((c->r[31] + (uint32_t)56));
c->r[0] = c->r[0] | 0x20u;
ST16((c->r[31] + (uint32_t)56), c->r[0]); 
L_802CE768:
c->r[3] = LD32(c->r[31]);
c->r[3] = c->r[3] + (uint32_t)108;
c->lr = 0x802CE774u; fn_80189EE4(c);
c->r[4] = LD32(c->r[31]);
c->r[0] = LD32((c->r[4] + (uint32_t)276));
c->cr[0] = CMPS((int32_t)c->r[0], (int32_t)c->r[3]);
if ((CRB(2))) { goto L_802CE79C; }
c->r[0] = LD16((c->r[31] + (uint32_t)56));
c->r[3] = c->r[31];
c->r[0] = c->r[0] & 0xFFFFFFEFu;
ST16((c->r[31] + (uint32_t)56), c->r[0]); 
c->lr = 0x802CE798u; fn_802CDE58(c);
goto L_802CE8D4;
L_802CE79C:
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32((c->r[4] + (uint32_t)56));
c->r[0] = LD32((c->r[3] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 8);
if ((!CRB(2))) { goto L_802CE7D8; }
c->r[0] = LDS16((c->r[3] + (uint32_t)288));
c->cr[0] = CMPS((int32_t)c->r[0], -1);
if ((!CRB(2))) { goto L_802CE7D8; }
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[3] = 0x6E650000u;
c->r[4] = c->r[3] + (uint32_t)30836;
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CE7D0u; fn_8017E720(c);
c->r[4] = LD32(c->r[31]);
ST32((c->r[4] + (uint32_t)276), c->r[3]); 
L_802CE7D8:
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[31]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CE7F0u; fn_8017E790(c);
c->r[4] = LD32(c->r[31]);
c->r[0] = LD32((c->r[4] + (uint32_t)276));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(0))) { goto L_802CE80C; }
c->r[0] = LD16((c->r[31] + (uint32_t)56));
c->r[0] = c->r[0] & 0x30u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CE8CC; }
L_802CE80C:
c->r[0] = LD8((c->r[4] + (uint32_t)228));
;
c->r[3]=p32(viewdata);
c->f[1].d=c->ps1[1]=0x1.f400000000000p+8;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 40);
c->f[2].d=c->ps1[2]=0x1.6542e60000000p-2;
c->f[3].d=c->ps1[3]=0x0.0p+0;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[31] + (uint32_t)4));
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)348); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)364); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)848); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[4].d); } 
{ double v0 = (double)(float)(c->f[5].d - c->f[0].d), v1 = (double)(float)(c->ps1[5] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)500); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)856); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[0].d), v1 = (double)(float)(c->ps1[4] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)508); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = LD32(c->r[31]);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[5] + (uint32_t)500;
c->r[5] = c->r[5] + (uint32_t)488;
c->lr = 0x802CE888u; fn_802A2384(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)44;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[1].d); } 
c->r[6] = LD32(c->r[31]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CE8B4u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x34u;
c->lr = 0x802CE8C8u; fn_8029E080(c);
goto L_802CE8D4;
L_802CE8CC:
c->r[3] = c->r[31];
c->lr = 0x802CE8D4u; fn_802CE140(c);
L_802CE8D4:
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_802CE140(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-128); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[4]=p32(RCMGetManager());
c->r[31] = c->r[3];
c->r[3] = LD32(c->r[3]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CE184u; fn_8017E790(c);
c->r[0] = LD16((c->r[3] + (uint32_t)48));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802CE25C; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[31]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CE1A8u; fn_8017E790(c);
c->r[5] = LD32(c->r[31]);
c->r[4] = 0x43300000u;
ST32((c->r[1] + (uint32_t)64), c->r[4]); 
{ uint32_t ea = (c->r[5] + (uint32_t)328); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[0] = LD16((c->r[3] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CE1FC; }
c->r[0] = LD16((c->r[3] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)64), c->r[4]); 
c->r[3] = LD32(c->r[31]);
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CE218;
L_802CE1FC:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)12;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CE20Cu; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CE218:
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)52;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); } 
c->r[6] = LD32(c->r[31]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CE244u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x20u;
c->lr = 0x802CE258u; fn_8029E080(c);
goto L_802CE4F0;
L_802CE25C:
c->cr[0] = CMPU(c->r[0], 0x100u);
if ((!CRB(2))) { goto L_802CE448; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[31]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CE27Cu; fn_8017E790(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)28;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[30] = c->r[3];
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
c->r[3] = c->r[5];
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
c->r[6] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[6] + (uint32_t)348); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)364); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802CE2E0u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
c->f[30].u = c->f[1].u;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[29].d, c->f[29].d, c->f[3].d)), v1 = (double)(float)(ddExactFMA(c->ps1[29], c->ps1[29], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CE368; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CE32C; }
c->f[31].u = c->f[4].u;
goto L_802CE350;
L_802CE32C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802CE350:
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_store(c, ea, 0, 1, 0); } 
L_802CE368:
c->f[0].d=c->ps1[0]=0x1.3333340000000p-2;
c->r[3] = 0x43300000u;
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 3, 0, 0); }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 1, 1, 0); }
ST32((c->r[1] + (uint32_t)64), c->r[3]); 
c->f[2].d=0x1.0000000000000p+52;
{ double v0 = (double)(float)(c->f[3].d * c->f[30].d), v1 = (double)(float)(c->ps1[3] * c->f[30].d); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[3].d), v1 = (double)(float)(c->ps1[1] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[0] = LD16((c->r[30] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CE3FC; }
c->r[0] = LD16((c->r[30] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)64), c->r[3]); 
c->r[3] = LD32(c->r[31]);
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CE418;
L_802CE3FC:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CE40Cu; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CE418:
c->r[6] = LD32(c->r[31]);
c->r[5] = c->r[1] + (uint32_t)16;
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CE430u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x22u;
c->lr = 0x802CE444u; fn_8029E080(c);
goto L_802CE4F0;
L_802CE448:
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802CE45C; }
c->r[3] = c->r[31];
c->lr = 0x802CE458u; fn_802CAE20(c);
goto L_802CE4F0;
L_802CE45C:
c->cr[0] = CMPU(c->r[0], 0x101u);
if ((!CRB(2))) { goto L_802CE470; }
c->r[3] = c->r[31];
c->lr = 0x802CE46Cu; fn_802CB0F4(c);
goto L_802CE4F0;
L_802CE470:
c->cr[0] = CMPU(c->r[0], 0x2u);
if ((!CRB(2))) { goto L_802CE484; }
c->r[3] = c->r[31];
c->lr = 0x802CE480u; fn_802CA5BC(c);
goto L_802CE4F0;
L_802CE484:
c->cr[0] = CMPU(c->r[0], 0x102u);
if ((!CRB(2))) { goto L_802CE498; }
c->r[3] = c->r[31];
c->lr = 0x802CE494u; fn_802CAA94(c);
goto L_802CE4F0;
L_802CE498:
c->cr[0] = CMPU(c->r[0], 0x7u);
if ((!CRB(2))) { goto L_802CE4AC; }
c->r[3] = c->r[31];
c->lr = 0x802CE4A8u; fn_802CBDAC(c);
goto L_802CE4F0;
L_802CE4AC:
c->cr[0] = CMPU(c->r[0], 0x3u);
if ((!CRB(2))) { goto L_802CE4C0; }
c->r[3] = c->r[31];
c->lr = 0x802CE4BCu; fn_802CB4C4(c);
goto L_802CE4F0;
L_802CE4C0:
c->cr[0] = CMPU(c->r[0], 0x103u);
if ((!CRB(2))) { goto L_802CE4D4; }
c->r[3] = c->r[31];
c->lr = 0x802CE4D0u; fn_802CB6F4(c);
goto L_802CE4F0;
L_802CE4D4:
c->cr[0] = CMPU(c->r[0], 0x5u);
if ((!CRB(2))) { goto L_802CE4E8; }
c->r[3] = c->r[31];
c->lr = 0x802CE4E4u; fn_802CC218(c);
goto L_802CE4F0;
L_802CE4E8:
c->r[3] = LD32(c->r[31]);
c->lr = 0x802CE4F0u; fn_802B7580(c);
L_802CE4F0:
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)132));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)128;
RET();
}
static void fn_802CDE58(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[31] = c->r[3];
c->r[4] = LD32(c->r[3]);
c->r[0] = LD16((c->r[4] + (uint32_t)232));
c->r[0] = c->r[0] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CDEAC; }
c->r[5]=p32(RCMGetManager());
c->r[3] = 0x6D690000u;
c->r[4] = c->r[3] + (uint32_t)28265;
c->r[3] = LD32((c->r[5] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)1244));
c->lr = 0x802CDE94u; fn_8017E720(c);
c->r[4] = LD32(c->r[31]);
ST32((c->r[4] + (uint32_t)276), c->r[3]); 
c->r[0] = LD16((c->r[31] + (uint32_t)56));
c->r[0] = c->r[0] | 0x80u;
ST16((c->r[31] + (uint32_t)56), c->r[0]); 
goto L_802CDED8;
L_802CDEAC:
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[0] = LD32((c->r[3] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x40u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CDED8; }
c->r[0] = LD16((c->r[31] + (uint32_t)56));
c->r[0] = c->r[0] & 0x40u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CDED8; }
c->r[3] = c->r[4] + (uint32_t)108;
c->lr = 0x802CDED0u; fn_80189EE4(c);
c->r[4] = LD32(c->r[31]);
ST32((c->r[4] + (uint32_t)276), c->r[3]); 
L_802CDED8:
c->r[6] = LD32(c->r[31]);
c->r[0] = LD16((c->r[6] + (uint32_t)232));
c->r[0] = c->r[0] & 0x100u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CDFB4; }
c->r[0] = LD8((c->r[6] + (uint32_t)228));
;
c->r[3]=p32(viewdata);
c->f[1].d=c->ps1[1]=0x1.f400000000000p+8;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 40);
c->f[2].d=c->ps1[2]=0x1.6542e60000000p-2;
c->f[3].d=c->ps1[3]=0x0.0p+0;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[31] + (uint32_t)4));
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)348); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)364); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)848); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[4].d); } 
{ double v0 = (double)(float)(c->f[5].d - c->f[0].d), v1 = (double)(float)(c->ps1[5] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)500); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)856); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[0].d), v1 = (double)(float)(c->ps1[4] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)508); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = LD32(c->r[31]);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[5] + (uint32_t)500;
c->r[5] = c->r[5] + (uint32_t)488;
c->lr = 0x802CDF64u; fn_802A2384(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)44;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[1].d); } 
c->r[6] = LD32(c->r[31]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CDF90u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x33u;
c->lr = 0x802CDFA4u; fn_8029E080(c);
c->r[0] = LD16((c->r[31] + (uint32_t)56));
c->r[0] = c->r[0] | 0x20u;
ST16((c->r[31] + (uint32_t)56), c->r[0]); 
goto L_802CE12C;
L_802CDFB4:
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[0] = LD32((c->r[3] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x40u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CDFD0; }
c->r[3] = c->r[31];
c->lr = 0x802CDFCCu; fn_802CC5BC(c);
goto L_802CE12C;
L_802CDFD0:
c->r[0] = LD32((c->r[6] + (uint32_t)276));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(0))) { goto L_802CE004; }
c->r[0] = LD32((c->r[3] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[3] + (uint32_t)1392));
c->r[3] = 0x400000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CE0D0; }
L_802CE004:
c->r[0] = LD8((c->r[6] + (uint32_t)228));
;
c->r[3]=p32(viewdata);
c->f[1].d=c->ps1[1]=0x1.f400000000000p+8;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 40);
c->f[2].d=c->ps1[2]=0x1.6542e60000000p-2;
c->f[3].d=c->ps1[3]=0x0.0p+0;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[31] + (uint32_t)4));
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)348); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)364); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)848); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); } 
{ double v0 = (double)(float)(c->f[5].d - c->f[0].d), v1 = (double)(float)(c->ps1[5] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)500); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)856); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[0].d), v1 = (double)(float)(c->ps1[4] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)508); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = LD32(c->r[31]);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[5] + (uint32_t)500;
c->r[5] = c->r[5] + (uint32_t)488;
c->lr = 0x802CE080u; fn_802A2384(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)20;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
c->r[6] = LD32(c->r[31]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CE0ACu; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x33u;
c->lr = 0x802CE0C0u; fn_8029E080(c);
c->r[0] = LD16((c->r[31] + (uint32_t)56));
c->r[0] = c->r[0] | 0x10u;
ST16((c->r[31] + (uint32_t)56), c->r[0]); 
goto L_802CE12C;
L_802CE0D0:
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32((c->r[4] + (uint32_t)56));
c->r[0] = LD32((c->r[3] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 8);
if ((!CRB(2))) { goto L_802CE10C; }
c->r[0] = LDS16((c->r[3] + (uint32_t)288));
c->cr[0] = CMPS((int32_t)c->r[0], -1);
if ((!CRB(2))) { goto L_802CE10C; }
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[3] = 0x6E650000u;
c->r[4] = c->r[3] + (uint32_t)30836;
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CE104u; fn_8017E720(c);
c->r[4] = LD32(c->r[31]);
ST32((c->r[4] + (uint32_t)276), c->r[3]); 
L_802CE10C:
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[31]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CE124u; fn_8017E790(c);
c->r[3] = c->r[31];
c->lr = 0x802CE12Cu; fn_802CD55C(c);
L_802CE12C:
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_802CD55C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-160); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
;
ST32((c->r[1] + (uint32_t)164), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)136); ST32(ea + 0, c->r[26]); ST32(ea + 4, c->r[27]); ST32(ea + 8, c->r[28]); ST32(ea + 12, c->r[29]); ST32(ea + 16, c->r[30]); ST32(ea + 20, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31]=0;
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[3]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CD590u; fn_8017E790(c);
c->r[0] = LD16((c->r[3] + (uint32_t)48));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802CD69C; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[30]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CD5B4u; fn_8017E790(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[28] = c->r[3];
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[4] = c->r[1] + (uint32_t)116;
{ uint32_t ea = (c->r[1] + (uint32_t)104); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)108); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[1].d); } 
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
c->lr = 0x802CD60Cu; fn_8017E7C4(c);
c->r[3] = LD32(c->r[30]);
c->r[0] = 0x43300000u;
c->f[3].d=c->ps1[3]=0x1.9000000000000p+6;
c->r[5] = c->r[1] + (uint32_t)104;
{ uint32_t ea = (c->r[1] + (uint32_t)116); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)500); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
ST32((c->r[1] + (uint32_t)128), c->r[0]); 
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->f[1].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)120); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)504); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)124); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)508); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->r[0] = LD16((c->r[28] + (uint32_t)50));
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[30]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CD688u; fn_800A9D6C(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)16;
c->r[5] = 0x1Fu;
c->lr = 0x802CD698u; fn_8029E080(c);
goto L_802CDE44;
L_802CD69C:
c->cr[0] = CMPU(c->r[0], 0x100u);
if ((!CRB(2))) { goto L_802CD75C; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[30]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CD6BCu; fn_8017E790(c);
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->r[0] = 0x43300000u;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[5] = c->r[1] + (uint32_t)92;
{ uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[2].d); } 
c->f[1].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)96); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
ST32((c->r[1] + (uint32_t)128), c->r[0]); 
{ uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)492); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)496); STF32(ea, c->f[3].d); } 
c->r[6] = LD32((c->r[30] + (uint32_t)4));
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[6] + (uint32_t)364); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)348); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)500); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); STF32(ea, c->f[3].d); } 
c->r[0] = LD16((c->r[3] + (uint32_t)50));
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[30]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CD748u; fn_800A9D6C(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)40;
c->r[5] = 0x21u;
c->lr = 0x802CD758u; fn_8029E080(c);
goto L_802CDE44;
L_802CD75C:
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802CD874; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[30]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[27] = LD32((c->r[5] + (uint32_t)1244));
c->r[3] = c->r[27];
c->lr = 0x802CD780u; fn_8017E790(c);
c->r[0] = LDS16((c->r[3] + (uint32_t)60));
c->r[28] = c->r[3];
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_802CD79C; }
c->r[3] = LD32(c->r[30]);
c->lr = 0x802CD798u; fn_802B60A0(c);
goto L_802CDE44;
L_802CD79C:
c->r[3] = c->r[27];
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CD7A8u; fn_8017E848(c);
c->r[0] = LDS16((c->r[28] + (uint32_t)60));
c->r[3] = c->r[27];
c->r[5] = 0x0u;
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CD7BCu; fn_8017E874(c);
c->r[5] = LD32(c->r[30]);
c->r[4] = c->r[1] + (uint32_t)80;
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ uint32_t ea = (c->r[5] + (uint32_t)488); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)492); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[28];
{ uint32_t ea = (c->r[5] + (uint32_t)496); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[1].d); } 
c->lr = 0x802CD7F8u; fn_8017E7C4(c);
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802CD804u; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[3].d = v; c->ps1[3] = v;  }
c->r[5] = LD32(c->r[30]);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[5] + (uint32_t)488;
c->f[1].d=c->ps1[1]=0x1.9000000000000p+5;
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->r[5] = c->r[5] + (uint32_t)500;
c->lr = 0x802CD824u; fn_802A2384(c);
c->r[3] = LD16((c->r[28] + (uint32_t)50));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)128), c->r[0]); 
c->r[5] = c->r[1] + (uint32_t)68;
c->f[1].d=0x1.0000000000000p+52;
ST32((c->r[1] + (uint32_t)132), c->r[3]); 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[30]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CD860u; fn_800A9D6C(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)136;
c->r[5] = 0x27u;
c->lr = 0x802CD870u; fn_8029E080(c);
goto L_802CDE44;
L_802CD874:
c->cr[0] = CMPU(c->r[0], 0x101u);
if ((!CRB(2))) { goto L_802CD97C; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[30]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[27] = LD32((c->r[5] + (uint32_t)1244));
c->r[3] = c->r[27];
c->lr = 0x802CD898u; fn_8017E790(c);
c->r[28] = c->r[3];
c->r[0] = LDS16((c->r[3] + (uint32_t)60));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_802CD8B4; }
c->r[3] = LD32(c->r[30]);
c->lr = 0x802CD8B0u; fn_802B60A0(c);
goto L_802CDE44;
L_802CD8B4:
c->r[3] = c->r[27];
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CD8C0u; fn_8017E848(c);
c->r[0] = LDS16((c->r[28] + (uint32_t)60));
c->r[3] = c->r[27];
c->r[5] = 0x0u;
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CD8D4u; fn_8017E874(c);
c->r[4] = LD32(c->r[30]);
c->r[0] = 0x43300000u;
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = c->r[1] + (uint32_t)56;
c->f[2].d=c->ps1[2]=0x0.0p+0;
{ uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[3].d=c->ps1[3]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[4] + (uint32_t)492); STF32(ea, c->f[1].d); } 
c->f[1].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
ST32((c->r[1] + (uint32_t)128), c->r[0]); 
{ uint32_t ea = (c->r[4] + (uint32_t)496); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[2].d); } 
c->r[4] = LD32((c->r[30] + (uint32_t)4));
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)348); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)364); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[4].d); } 
c->r[0] = LD16((c->r[28] + (uint32_t)50));
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[30]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CD968u; fn_800A9D6C(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)168;
c->r[5] = 0x29u;
c->lr = 0x802CD978u; fn_8029E080(c);
goto L_802CDE44;
L_802CD97C:
c->cr[0] = CMPU(c->r[0], 0x2u);
if ((!CRB(2))) { goto L_802CD990; }
c->r[3] = c->r[30];
c->lr = 0x802CD98Cu; fn_802CA338(c);
goto L_802CDE44;
L_802CD990:
c->cr[0] = CMPU(c->r[0], 0x102u);
if ((!CRB(2))) { goto L_802CD9A4; }
c->r[3] = c->r[30];
c->lr = 0x802CD9A0u; fn_802CA870(c);
goto L_802CDE44;
L_802CD9A4:
c->cr[0] = CMPU(c->r[0], 0x7u);
if ((!CRB(2))) { goto L_802CD9B8; }
c->r[3] = c->r[30];
c->lr = 0x802CD9B4u; fn_802CBA30(c);
goto L_802CDE44;
L_802CD9B8:
c->cr[0] = CMPU(c->r[0], 0x3u);
if ((!CRB(2))) { goto L_802CDB84; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[30]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[26] = LD32((c->r[5] + (uint32_t)1244));
c->r[3] = c->r[26];
c->lr = 0x802CD9DCu; fn_8017E790(c);
c->r[0] = LDS16((c->r[3] + (uint32_t)60));
c->r[27] = c->r[3];
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_802CD9F8; }
c->r[3] = LD32(c->r[30]);
c->lr = 0x802CD9F4u; fn_802B60A0(c);
goto L_802CDE44;
L_802CD9F8:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[0] = 0x1u;
c->r[3] = c->r[26];
{ uint32_t ea = (c->r[30] + (uint32_t)112); STF32(ea, c->f[0].d); } 
ST16((c->r[30] + (uint32_t)62), c->r[0]); 
c->r[0] = LDS16((c->r[27] + (uint32_t)60));
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CDA18u; fn_8017E848(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[28] = 0x0u;
c->r[3] = LD32(c->r[30]);
c->r[29] = c->r[28];
{ uint32_t ea = (c->r[3] + (uint32_t)432); STF32(ea, c->f[0].d); } 
L_802CDA2C:
c->r[0] = LDS16((c->r[27] + (uint32_t)60));
c->r[3] = c->r[26];
c->r[5] = c->r[28] & 0xFFFFu;
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CDA40u; fn_8017E874(c);
c->r[0] = LD32(c->r[30]);
c->r[4] = c->r[29] + (uint32_t)548;
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[28] = c->r[28] + (uint32_t)1;
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[4] = r; }
c->r[29] = c->r[29] + (uint32_t)12;
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
c->cr[0] = CMPS((int32_t)c->r[28], 4);
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
if ((CRB(0))) {  goto L_802CDA2C; }
c->r[5] = LD32(c->r[30]);
c->r[0] = 0x4u;
c->r[4] = 0x0u;
c->r[3] = 0x0u;
c->r[6] = c->r[5] + (uint32_t)548;
c->r[5] = LD32((c->r[5] + (uint32_t)100));
c->ctr = c->r[0];
L_802CDA90:
c->cr[0] = CMPS((int32_t)c->r[4], 0);
{ uint32_t x = c->r[6], y = c->r[3], r = x + y; c->r[7] = r; }
if ((CRB(0))) { goto L_802CDAB8; }
c->cr[0] = CMPS((int32_t)c->r[4], 4);
if ((!CRB(0))) { goto L_802CDAB8; }
{ uint32_t ea = c->r[7]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t x = c->r[5], y = c->r[3], r = x + y; c->r[8] = r; }
{ uint32_t ea = (c->r[7] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[8]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[8] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_802CDAB8:
c->r[4] = c->r[4] + (uint32_t)1;
c->r[3] = c->r[3] + (uint32_t)12;
c->ctr--; if ((c->ctr != 0)) {  goto L_802CDA90; }
c->r[5] = LD32(c->r[30]);
c->r[3] = c->r[27];
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[4] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[5] + (uint32_t)548); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[5] + (uint32_t)488); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)552); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)492); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)556); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)496); STF32(ea, c->f[2].d); } 
c->r[5] = LD32(c->r[30]);
{ uint32_t ea = (c->r[5] + (uint32_t)432); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
c->lr = 0x802CDB08u; fn_8017E7C4(c);
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802CDB14u; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[3].d = v; c->ps1[3] = v;  }
c->r[5] = LD32(c->r[30]);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[5] + (uint32_t)488;
c->f[1].d=c->ps1[1]=0x1.9000000000000p+5;
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->r[5] = c->r[5] + (uint32_t)500;
c->lr = 0x802CDB34u; fn_802A2384(c);
c->r[3] = LD16((c->r[27] + (uint32_t)50));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)128), c->r[0]); 
c->r[5] = c->r[1] + (uint32_t)32;
c->f[1].d=0x1.0000000000000p+52;
ST32((c->r[1] + (uint32_t)132), c->r[3]); 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[30]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CDB70u; fn_800A9D6C(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)204;
c->r[5] = 0x2Bu;
c->lr = 0x802CDB80u; fn_8029E080(c);
goto L_802CDE44;
L_802CDB84:
c->cr[0] = CMPU(c->r[0], 0x103u);
if ((!CRB(2))) { goto L_802CDD4C; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[30]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[26] = LD32((c->r[5] + (uint32_t)1244));
c->r[3] = c->r[26];
c->lr = 0x802CDBA8u; fn_8017E790(c);
c->r[28] = c->r[3];
c->r[0] = LDS16((c->r[3] + (uint32_t)60));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_802CDBC4; }
c->r[3] = LD32(c->r[30]);
c->lr = 0x802CDBC0u; fn_802B60A0(c);
goto L_802CDE44;
L_802CDBC4:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[0] = 0x1u;
c->r[3] = c->r[26];
{ uint32_t ea = (c->r[30] + (uint32_t)112); STF32(ea, c->f[0].d); } 
ST16((c->r[30] + (uint32_t)62), c->r[0]); 
c->r[0] = LDS16((c->r[28] + (uint32_t)60));
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CDBE4u; fn_8017E848(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[27] = 0x0u;
c->r[3] = LD32(c->r[30]);
c->r[29] = 0x0u;
{ uint32_t ea = (c->r[3] + (uint32_t)432); STF32(ea, c->f[0].d); } 
L_802CDBF8:
c->r[0] = LDS16((c->r[28] + (uint32_t)60));
c->r[3] = c->r[26];
c->r[5] = c->r[27] & 0xFFFFu;
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CDC0Cu; fn_8017E874(c);
c->r[0] = LD32(c->r[30]);
c->r[4] = c->r[29] + (uint32_t)548;
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[27] = c->r[27] + (uint32_t)1;
{ uint32_t x = c->r[0], y = c->r[4], r = x + y; c->r[4] = r; }
c->r[29] = c->r[29] + (uint32_t)12;
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
c->cr[0] = CMPS((int32_t)c->r[27], 4);
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
if ((CRB(0))) {  goto L_802CDBF8; }
c->r[5] = LD32(c->r[30]);
c->r[0] = 0x4u;
c->r[4] = 0x0u;
c->r[3] = 0x0u;
c->r[6] = c->r[5] + (uint32_t)548;
c->r[5] = LD32((c->r[5] + (uint32_t)100));
c->ctr = c->r[0];
L_802CDC5C:
c->cr[0] = CMPS((int32_t)c->r[4], 0);
{ uint32_t x = c->r[6], y = c->r[3], r = x + y; c->r[7] = r; }
if ((CRB(0))) { goto L_802CDC84; }
c->cr[0] = CMPS((int32_t)c->r[4], 4);
if ((!CRB(0))) { goto L_802CDC84; }
{ uint32_t ea = c->r[7]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t x = c->r[5], y = c->r[3], r = x + y; c->r[8] = r; }
{ uint32_t ea = (c->r[7] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[8]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[8] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_802CDC84:
c->r[4] = c->r[4] + (uint32_t)1;
c->r[3] = c->r[3] + (uint32_t)12;
c->ctr--; if ((c->ctr != 0)) {  goto L_802CDC5C; }
c->r[3] = LD32(c->r[30]);
c->r[0] = 0x43300000u;
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[3] + (uint32_t)548); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[1] + (uint32_t)20;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)488); STF32(ea, c->f[1].d); } 
c->f[3].d=c->ps1[3]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[3] + (uint32_t)552); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
ST32((c->r[1] + (uint32_t)128), c->r[0]); 
c->f[1].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)556); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)496); STF32(ea, c->f[4].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)432); STF32(ea, c->f[2].d); } 
c->r[3] = LD32(c->r[30]);
ST8((c->r[3] + (uint32_t)229), c->r[4]); 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[2].d); } 
c->r[4] = LD32((c->r[30] + (uint32_t)4));
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)348); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)364); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[4].d); } 
c->r[0] = LD16((c->r[28] + (uint32_t)50));
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[30]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CDD38u; fn_800A9D6C(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)232;
c->r[5] = 0x2Du;
c->lr = 0x802CDD48u; fn_8029E080(c);
goto L_802CDE44;
L_802CDD4C:
c->cr[0] = CMPU(c->r[0], 0x5u);
if ((!CRB(2))) { goto L_802CDE3C; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[30]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[26] = LD32((c->r[5] + (uint32_t)1244));
c->r[3] = c->r[26];
c->lr = 0x802CDD70u; fn_8017E790(c);
c->r[0] = 0x0u;
c->r[29] = c->r[3];
ST16((c->r[30] + (uint32_t)60), c->r[0]); 
c->r[3] = c->r[26];
c->r[0] = LDS16((c->r[29] + (uint32_t)60));
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CDD8Cu; fn_8017E848(c);
c->r[0] = LDS16((c->r[29] + (uint32_t)60));
c->r[3] = c->r[26];
c->r[5] = 0x0u;
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CDDA0u; fn_8017E874(c);
c->r[4] = LD32(c->r[30]);
c->r[0] = 0x43300000u;
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x0.0p+0;
{ uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
ST32((c->r[1] + (uint32_t)128), c->r[0]); 
c->f[1].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[4] + (uint32_t)492); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)496); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
c->r[0] = LD16((c->r[29] + (uint32_t)50));
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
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
c->lr = 0x802CDE28u; fn_800A9D6C(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)296;
c->r[5] = 0x31u;
c->lr = 0x802CDE38u; fn_8029E080(c);
goto L_802CDE44;
L_802CDE3C:
c->r[3] = LD32(c->r[30]);
c->lr = 0x802CDE44u; fn_802B60A0(c);
L_802CDE44:
{ uint32_t ea = (c->r[1] + (uint32_t)136); c->r[26] = LD32(ea + 0); c->r[27] = LD32(ea + 4); c->r[28] = LD32(ea + 8); c->r[29] = LD32(ea + 12); c->r[30] = LD32(ea + 16); c->r[31] = LD32(ea + 20); }
c->r[0] = LD32((c->r[1] + (uint32_t)164));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)160;
RET();
}
static void fn_802CCA14(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-240); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)244), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)224); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)208); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[5]=p32(RCMGetManager());
c->r[4] = 0x70610000u;
c->r[31] = c->r[3];
c->r[3] = LD32((c->r[5] + (uint32_t)68));
c->r[4] = c->r[4] + (uint32_t)29281;
c->r[30] = LD32((c->r[3] + (uint32_t)1244));
c->r[3] = c->r[30];
c->lr = 0x802CCA54u; fn_8017E720(c);
c->cr[0] = CMPS((int32_t)c->r[3], -1);
if ((!CRB(2))) { goto L_802CCB20; }
c->r[4] = LD32(c->r[31]);
;
c->r[3]=p32(viewdata);
c->f[1].d=c->ps1[1]=0x1.f400000000000p+8;
c->r[0] = LD8((c->r[4] + (uint32_t)228));
c->f[2].d=c->ps1[2]=0x1.6542e60000000p-2;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 40);
c->f[3].d=c->ps1[3]=0x0.0p+0;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[31] + (uint32_t)4));
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)348); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)364); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)848); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[4].d); } 
{ double v0 = (double)(float)(c->f[5].d - c->f[0].d), v1 = (double)(float)(c->ps1[5] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)500); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)856); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[0].d), v1 = (double)(float)(c->ps1[4] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)508); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = LD32(c->r[31]);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[5] + (uint32_t)500;
c->r[5] = c->r[5] + (uint32_t)488;
c->lr = 0x802CCADCu; fn_802A2384(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)24;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
c->r[6] = LD32(c->r[31]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CCB08u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x34u;
c->lr = 0x802CCB1Cu; fn_8029E080(c);
goto L_802CCE58;
L_802CCB20:
c->r[5] = LD32(c->r[31]);
c->r[3] = 0x100000u;
c->r[4] = 0x0u;
c->r[5] = LD32(c->r[5]);
c->r[0] = LD32((c->r[5] + (uint32_t)1396));
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CCB60; }
c->r[3] = c->r[31] + (uint32_t)8;
c->r[4] = c->r[1] + (uint32_t)144;
c->lr = 0x802CCB5Cu; fn_800A9740(c);
goto L_802CCB80;
L_802CCB60:
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = c->r[31] + (uint32_t)8;
c->r[3] = c->r[3] + (uint32_t)272;
c->lr = 0x802CCB70u; fn_800A9740(c);
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = c->r[1] + (uint32_t)144;
c->r[3] = c->r[3] + (uint32_t)272;
c->lr = 0x802CCB80u; fn_800A9740(c);
L_802CCB80:
c->r[5]=p32(RCMGetManager());
c->r[4] = 0x70610000u;
c->r[3] = c->r[30];
c->r[5] = LD32((c->r[5] + (uint32_t)68));
c->r[4] = c->r[4] + (uint32_t)29281;
c->r[30] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CCB9Cu; fn_8017E720(c);
c->r[4] = c->r[3];
c->r[3] = c->r[30];
c->lr = 0x802CCBA8u; fn_8017E790(c);
c->r[5] = LD32(c->r[31]);
c->r[4] = 0x43300000u;
c->r[30] = c->r[3];
ST32((c->r[1] + (uint32_t)192), c->r[4]); 
{ uint32_t ea = (c->r[5] + (uint32_t)328); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[0] = LD16((c->r[3] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)196), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CCC00; }
c->r[0] = LD16((c->r[30] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)192), c->r[4]); 
c->r[3] = LD32(c->r[31]);
ST32((c->r[1] + (uint32_t)196), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CCC1C;
L_802CCC00:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CCC10u; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CCC1C:
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[2].d); } 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[2].d); } 
c->r[4] = LD32((c->r[31] + (uint32_t)4));
{ uint32_t ea = (c->r[30] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)40); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)44); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)572); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)580); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); } 
c->r[5] = LD32(c->r[31]);
c->r[4] = LD32(c->r[5]);
c->r[3] = LD32((c->r[4] + (uint32_t)216));
c->r[0] = LD8((c->r[3] + (uint32_t)4));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CCCF8; }
c->r[0] = LD32((c->r[4] + (uint32_t)1448));
c->cr[0] = CMPS((int32_t)c->r[0], 16);
if ((!CRB(2))) { goto L_802CCCA8; }
{ uint32_t ea = (c->r[5] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.e000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)504); STF32(ea, c->f[0].d); } 
goto L_802CCCF8;
L_802CCCA8:
c->cr[0] = CMPS((int32_t)c->r[0], 17);
if ((!CRB(2))) { goto L_802CCCC4; }
{ uint32_t ea = (c->r[5] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.e000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)504); STF32(ea, c->f[0].d); } 
goto L_802CCCF8;
L_802CCCC4:
c->cr[0] = CMPS((int32_t)c->r[0], 13);
if ((!CRB(2))) { goto L_802CCCE0; }
{ uint32_t ea = (c->r[5] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)504); STF32(ea, c->f[0].d); } 
goto L_802CCCF8;
L_802CCCE0:
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((!CRB(2))) { goto L_802CCCF8; }
{ uint32_t ea = (c->r[5] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)504); STF32(ea, c->f[0].d); } 
L_802CCCF8:
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
c->r[4] = c->r[1] + (uint32_t)96;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CCD14u; fn_802A2C14(c);
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
c->r[4] = c->r[1] + (uint32_t)48;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CCD30u; fn_802A2D20(c);
c->r[3] = c->r[1] + (uint32_t)96;
c->r[4] = c->r[1] + (uint32_t)48;
c->r[5] = c->r[3];
c->lr = 0x802CCD40u; fn_800A9774(c);
c->r[4] = c->r[1] + (uint32_t)96;
c->r[3] = c->r[1] + (uint32_t)144;
c->r[5] = c->r[4];
c->lr = 0x802CCD50u; fn_800A9774(c);
c->r[3] = LD32(c->r[31]);
c->r[4] = c->r[1] + (uint32_t)96;
{ uint32_t ea = (c->r[1] + (uint32_t)104); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)500); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d=c->ps1[2]=0x1.920c4a0000000p+1;
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[30].d, c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ uint32_t ea = (c->r[3] + (uint32_t)488); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)120); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[30].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)136); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)508); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[30].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)496); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)28); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CCDB0u; fn_802A2C14(c);
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
c->r[4] = c->r[1] + (uint32_t)48;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d * c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CCDCCu; fn_802A2D20(c);
c->r[3] = c->r[1] + (uint32_t)96;
c->r[4] = c->r[1] + (uint32_t)48;
c->r[5] = c->r[3];
c->lr = 0x802CCDDCu; fn_800A9774(c);
c->r[4] = c->r[1] + (uint32_t)96;
c->r[3] = c->r[1] + (uint32_t)144;
c->r[5] = c->r[4];
c->lr = 0x802CCDECu; fn_800A9774(c);
c->r[3] = LD32(c->r[31]);
c->r[5] = c->r[1] + (uint32_t)36;
{ uint32_t ea = (c->r[1] + (uint32_t)104); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d=c->ps1[2]=0x1.9000000000000p+6;
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)120); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)136); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[31]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CCE44u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x36u;
c->lr = 0x802CCE58u; fn_8029E080(c);
L_802CCE58:
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)224); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)208); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)200); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)244));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)240;
RET();
}
static void fn_802CA5BC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-160); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)164), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)152); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[3]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CA5E8u; fn_8017E790(c);
c->r[5] = LD32(c->r[31]);
c->r[4] = 0x43300000u;
ST32((c->r[1] + (uint32_t)144), c->r[4]); 
c->r[30] = c->r[3];
{ uint32_t ea = (c->r[5] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[0] = LD16((c->r[3] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)148), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CA640; }
c->r[0] = LD16((c->r[30] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)144), c->r[4]); 
c->r[3] = LD32(c->r[31]);
ST32((c->r[1] + (uint32_t)148), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CA65C;
L_802CA640:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CA650u; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CA65C:
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[3] = c->r[30];
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[4] = c->r[1] + (uint32_t)24;
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); } 
c->r[5] = LD32((c->r[31] + (uint32_t)4));
{ uint32_t ea = (c->r[31] + (uint32_t)152); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)348); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)364); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[5] = LD32(c->r[31]);
{ uint32_t ea = (c->r[5] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)156); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = LD32(c->r[31]);
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[0].d, c->f[3].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)492); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)160); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = LD32(c->r[31]);
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)496); STF32(ea, c->f[0].d); } 
c->r[5] = LD32(c->r[31]);
{ uint32_t ea = (c->r[5] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)500); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)504); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->lr = 0x802CA6E4u; fn_8017E7C4(c);
c->r[5] = LD32(c->r[31]);
c->r[3] = c->r[1] + (uint32_t)48;
c->f[2].d=c->ps1[2]=0x1.9000000000000p+6;
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)500); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)500); STF32(ea, c->f[0].d); } 
c->r[5] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)504); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)504); STF32(ea, c->f[0].d); } 
c->r[5] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)508); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->lr = 0x802CA730u; fn_8017EA48(c);
c->r[4] = LD32(c->r[31]);
c->r[3] = c->r[1] + (uint32_t)48;
c->r[5] = c->r[31] + (uint32_t)128;
c->r[4] = c->r[4] + (uint32_t)488;
c->lr = 0x802CA744u; fn_8017EB5C(c);
c->r[5] = LD32((c->r[31] + (uint32_t)4));
c->r[3] = 0x400000u;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[5] + (uint32_t)1396));
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CA814; }
c->r[0] = LD32((c->r[1] + (uint32_t)124));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_802CA784; }
c->cr[0] = CMPS((int32_t)c->r[0], 18);
if ((!CRB(2))) { goto L_802CA7E4; }
L_802CA784:
c->r[3] = c->r[1] + (uint32_t)48;
c->r[4] = c->r[1] + (uint32_t)12;
c->r[5] = 0x0u;
c->lr = 0x802CA794u; fn_801807D4(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+1;
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)496); STF32(ea, c->f[0].d); } 
goto L_802CA814;
L_802CA7E4:
c->r[3] = c->r[1] + (uint32_t)48;
c->lr = 0x802CA7ECu; fn_80180370(c);
c->r[3] = LD32(c->r[31]);
c->f[2].d=c->ps1[2]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802CA814; }
{ double v = (double)(float)(c->f[3].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[0].d); } 
L_802CA814:
c->r[3] = LD32(c->r[31]);
c->r[5] = c->r[1] + (uint32_t)36;
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)128); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)136); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[31]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CA848u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x24u;
c->lr = 0x802CA85Cu; fn_8029E080(c);
{ uint32_t ea = (c->r[1] + (uint32_t)152); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)164));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)160;
RET();
}
static void fn_802CAA94(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-224); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)228), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)208); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)192); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 29, 0, 0); } 
ST32((c->r[1] + (uint32_t)172), c->r[31]); 
c->r[4]=p32(RCMGetManager());
c->r[31] = c->r[3];
c->r[3] = LD32(c->r[3]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CAAD8u; fn_8017E790(c);
c->r[5] = LD32(c->r[31]);
c->r[4] = 0x43300000u;
ST32((c->r[1] + (uint32_t)160), c->r[4]); 
{ uint32_t ea = (c->r[5] + (uint32_t)328); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[0] = LD16((c->r[3] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)164), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CAB2C; }
c->r[0] = LD16((c->r[3] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)160), c->r[4]); 
c->r[3] = LD32(c->r[31]);
ST32((c->r[1] + (uint32_t)164), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CAB48;
L_802CAB2C:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CAB3Cu; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CAB48:
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[3] = c->r[1] + (uint32_t)36;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
c->f[2].d=c->ps1[2]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[1].d); } 
c->r[5] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[5] + (uint32_t)348); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)364); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802CABACu; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
c->f[29].u = c->f[1].u;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(ddExactFMA(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CAC34; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CABF8; }
c->f[31].u = c->f[4].u;
goto L_802CAC1C;
L_802CABF8:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802CAC1C:
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 0, 1, 0); } 
L_802CAC34:
c->f[0].d=c->ps1[0]=0x1.3333340000000p-1;
c->r[3] = c->r[1] + (uint32_t)60;
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 1, 0, 0); }
c->r[4] = 0x0u;
{ double v = (double)(float)(c->f[29].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = LD32(c->r[31]);
{ uint32_t ea = (c->r[5] + (uint32_t)500); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d + c->f[1].d), v1 = (double)(float)(c->ps1[0] + c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)500); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)508); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = LD32(c->r[31]);
{ uint32_t ea = (c->r[31] + (uint32_t)152); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)500); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)488); STF32(ea, c->f[0].d); } 
c->r[5] = LD32(c->r[31]);
{ uint32_t ea = (c->r[31] + (uint32_t)156); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)504); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)492); STF32(ea, c->f[0].d); } 
c->r[5] = LD32(c->r[31]);
{ uint32_t ea = (c->r[31] + (uint32_t)160); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)508); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)496); STF32(ea, c->f[0].d); } 
c->lr = 0x802CACC8u; fn_8017EA48(c);
c->r[4] = LD32(c->r[31]);
c->r[3] = c->r[1] + (uint32_t)60;
c->r[5] = c->r[31] + (uint32_t)128;
c->r[4] = c->r[4] + (uint32_t)488;
c->lr = 0x802CACDCu; fn_8017EB5C(c);
c->r[5] = LD32((c->r[31] + (uint32_t)4));
c->r[3] = 0x400000u;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[5] + (uint32_t)1396));
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CADAC; }
c->r[0] = LD32((c->r[1] + (uint32_t)136));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_802CAD1C; }
c->cr[0] = CMPS((int32_t)c->r[0], 18);
if ((!CRB(2))) { goto L_802CAD7C; }
L_802CAD1C:
c->r[3] = c->r[1] + (uint32_t)60;
c->r[4] = c->r[1] + (uint32_t)12;
c->r[5] = 0x0u;
c->lr = 0x802CAD2Cu; fn_801807D4(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+1;
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)496); STF32(ea, c->f[0].d); } 
goto L_802CADAC;
L_802CAD7C:
c->r[3] = c->r[1] + (uint32_t)60;
c->lr = 0x802CAD84u; fn_80180370(c);
c->r[3] = LD32(c->r[31]);
c->f[2].d=c->ps1[2]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802CADAC; }
{ double v = (double)(float)(c->f[3].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[0].d); } 
L_802CADAC:
c->r[3] = LD32(c->r[31]);
c->r[5] = c->r[1] + (uint32_t)48;
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)128); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)136); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[31]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CADE0u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x26u;
c->lr = 0x802CADF4u; fn_8029E080(c);
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)208); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[29].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)228));
c->r[31] = LD32((c->r[1] + (uint32_t)172));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)224;
RET();
}
static void fn_802CAE20(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-144); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)148), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[4]=p32(RCMGetManager());
c->r[31] = c->r[3];
c->r[3] = LD32(c->r[3]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[30] = LD32((c->r[5] + (uint32_t)1244));
c->r[3] = c->r[30];
c->lr = 0x802CAE68u; fn_8017E790(c);
c->r[0] = c->r[3];
c->r[3] = c->r[30];
c->r[30] = c->r[0];
c->r[5] = 0x1u;
c->r[0] = LDS16((c->r[30] + (uint32_t)60));
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CAE84u; fn_8017E874(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[1].d); } 
c->r[0] = LDS16((c->r[30] + (uint32_t)60));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_802CAEB0; }
c->r[3] = LD32(c->r[31]);
c->lr = 0x802CAEACu; fn_802B6B98(c);
goto L_802CB0C8;
L_802CAEB0:
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 0, 1, 0); } 
c->r[29] = LDS16((c->r[30] + (uint32_t)62));
c->cr[0] = CMPS((int32_t)c->r[29], 0);
if ((!CRB(2))) { goto L_802CAEFC; }
c->r[29] = 0x1u;
L_802CAEFC:
c->cr[0] = CMPS((int32_t)c->r[29], 100);
if ((!CRB(1))) { goto L_802CAF08; }
c->r[29] = 0x64u;
L_802CAF08:
c->r[3] = c->r[1] + (uint32_t)24;
c->lr = 0x802CAF10u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 6, 0, 0); }
c->r[4] = c->r[29] ^ 0x80000000u;
c->r[0] = 0x43300000u;
;
ST32((c->r[1] + (uint32_t)68), c->r[4]); 
{ double v0 = (double)(float)(c->f[6].d * c->f[6].d), v1 = (double)(float)(c->ps1[6] * c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
ST32((c->r[1] + (uint32_t)64), c->r[0]); 
{ double v0 = (double)(float)(ddExactFMA(c->f[29].d, c->f[29].d, c->f[6].d)), v1 = (double)(float)(ddExactFMA(c->ps1[29], c->ps1[29], c->ps1[6])); c->f[5].d = v0; c->ps1[5] = v1;  }
c->f[4].d=0x1.0000080000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[3].u = LD64(ea); }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[3].d - c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[4].d=c->ps1[4]=0x1.0624de0000000p-11;
{ double v0 = (double)(float)(c->f[5].d + c->ps1[6]), v1 = (double)(float)(c->ps1[6]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[30].d = v; c->ps1[30] = v;  }
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CAFBC; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CAF80; }
c->f[31].u = c->f[5].u;
goto L_802CAFA4;
L_802CAF80:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802CAFA4:
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 0, 1, 0); } 
L_802CAFBC:
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
c->r[3] = 0x43300000u;
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[3].d = v0; c->ps1[3] = v1;  }
ST32((c->r[1] + (uint32_t)64), c->r[3]); 
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
c->f[2].d=0x1.0000000000000p+52;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[3].d), v1 = (double)(float)(c->ps1[1] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[0] = LD16((c->r[30] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CB048; }
c->r[0] = LD16((c->r[30] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)64), c->r[3]); 
c->r[3] = LD32(c->r[31]);
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CB064;
L_802CB048:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CB058u; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CB064:
c->r[3] = c->r[30];
c->r[4] = c->r[1] + (uint32_t)12;
c->lr = 0x802CB070u; fn_8017E7C4(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802CB07Cu; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[3].d = v; c->ps1[3] = v;  }
c->r[5] = LD32(c->r[31]);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[5] + (uint32_t)488;
c->f[1].d=c->ps1[1]=0x1.9000000000000p+5;
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->r[5] = c->r[5] + (uint32_t)500;
c->lr = 0x802CB09Cu; fn_802A2384(c);
c->r[6] = LD32(c->r[31]);
c->r[5] = c->r[1] + (uint32_t)48;
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CB0B4u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x28u;
c->lr = 0x802CB0C8u; fn_8029E080(c);
L_802CB0C8:
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)84); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)148));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)144;
RET();
}
static void fn_802CB0F4(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)84); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[30] = c->r[3];
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); } 
c->r[3]=p32(RCMGetManager());
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[1].d); } 
c->r[4] = LD32((c->r[3] + (uint32_t)68));
c->r[3] = LD32(c->r[30]);
c->r[29] = LD32((c->r[4] + (uint32_t)1244));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = c->r[29];
c->lr = 0x802CB160u; fn_8017E790(c);
c->r[31] = c->r[3];
c->r[3] = c->r[29];
c->r[0] = LDS16((c->r[31] + (uint32_t)60));
c->r[5] = 0x1u;
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CB178u; fn_8017E874(c);
c->r[0] = LDS16((c->r[31] + (uint32_t)60));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_802CB190; }
c->r[3] = LD32(c->r[30]);
c->lr = 0x802CB18Cu; fn_802B6B98(c);
goto L_802CB488;
L_802CB190:
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
c->r[29] = LDS16((c->r[31] + (uint32_t)62));
c->cr[0] = CMPS((int32_t)c->r[29], 0);
if ((!CRB(2))) { goto L_802CB1DC; }
c->r[29] = 0x1u;
L_802CB1DC:
c->cr[0] = CMPS((int32_t)c->r[29], 100);
if ((!CRB(1))) { goto L_802CB1E8; }
c->r[29] = 0x64u;
L_802CB1E8:
c->r[3] = c->r[1] + (uint32_t)12;
c->lr = 0x802CB1F0u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 6, 0, 0); }
c->r[4] = c->r[29] ^ 0x80000000u;
c->r[0] = 0x43300000u;
;
ST32((c->r[1] + (uint32_t)76), c->r[4]); 
{ double v0 = (double)(float)(c->f[6].d * c->f[6].d), v1 = (double)(float)(c->ps1[6] * c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
ST32((c->r[1] + (uint32_t)72), c->r[0]); 
{ double v0 = (double)(float)(ddExactFMA(c->f[27].d, c->f[27].d, c->f[6].d)), v1 = (double)(float)(ddExactFMA(c->ps1[27], c->ps1[27], c->ps1[6])); c->f[5].d = v0; c->ps1[5] = v1;  }
c->f[4].d=0x1.0000080000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)72); c->f[3].u = LD64(ea); }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[3].d - c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[4].d=c->ps1[4]=0x1.0624de0000000p-11;
{ double v0 = (double)(float)(c->f[5].d + c->ps1[6]), v1 = (double)(float)(c->ps1[6]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[28].d = v; c->ps1[28] = v;  }
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CB29C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CB260; }
c->f[31].u = c->f[5].u;
goto L_802CB284;
L_802CB260:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802CB284:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
L_802CB29C:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)36;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
c->f[2].d=c->ps1[2]=0x1.e000000000000p+4;
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d + c->f[1].d), v1 = (double)(float)(c->ps1[0] + c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = LD32((c->r[30] + (uint32_t)4));
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[5] + (uint32_t)348); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)364); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802CB324u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
c->f[28].u = c->f[1].u;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[29].d, c->f[29].d, c->f[3].d)), v1 = (double)(float)(ddExactFMA(c->ps1[29], c->ps1[29], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CB3AC; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CB370; }
c->f[30].u = c->f[4].u;
goto L_802CB394;
L_802CB370:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802CB394:
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 0, 1, 0); } 
L_802CB3AC:
c->f[0].d=c->ps1[0]=0x1.3333340000000p-1;
c->r[3] = 0x43300000u;
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 3, 0, 0); }
{ double v = (double)(float)(c->f[28].d * c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 1, 0); }
ST32((c->r[1] + (uint32_t)72), c->r[3]); 
c->f[2].d=0x1.0000000000000p+52;
{ double v0 = (double)(float)(c->f[3].d * c->f[28].d), v1 = (double)(float)(c->ps1[3] * c->f[28].d); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[3].d), v1 = (double)(float)(c->ps1[1] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[0] = LD16((c->r[31] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)76), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)72); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CB440; }
c->r[0] = LD16((c->r[31] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)72), c->r[3]); 
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)76), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CB45C;
L_802CB440:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CB450u; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CB45C:
c->r[6] = LD32(c->r[30]);
c->r[5] = c->r[1] + (uint32_t)60;
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CB474u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[30]);
c->r[4]=0;
c->r[5] = 0x2Au;
c->lr = 0x802CB488u; fn_8029E080(c);
L_802CB488:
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
{ uint32_t ea = (c->r[1] + (uint32_t)84); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)180));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)176;
RET();
}
static void fn_802CB4C4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[3]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[31] = LD32((c->r[5] + (uint32_t)1244));
c->r[3] = c->r[31];
c->lr = 0x802CB4F4u; fn_8017E790(c);
c->r[0] = c->r[3];
c->r[3] = c->r[31];
c->r[31] = c->r[0];
c->r[5] = 0x1u;
c->r[0] = LDS16((c->r[31] + (uint32_t)60));
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CB510u; fn_8017E874(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); } 
c->r[0] = LDS16((c->r[31] + (uint32_t)60));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_802CB53C; }
c->r[3] = LD32(c->r[30]);
c->lr = 0x802CB538u; fn_802B6B98(c);
goto L_802CB6E0;
L_802CB53C:
c->r[5] = LD32(c->r[30]);
c->r[4] = 0x0u;
c->r[0] = 0x4u;
c->r[3] = c->r[4];
c->r[6] = c->r[5] + (uint32_t)548;
c->r[5] = LD32((c->r[5] + (uint32_t)100));
c->ctr = c->r[0];
L_802CB558:
c->cr[0] = CMPS((int32_t)c->r[4], 0);
{ uint32_t x = c->r[6], y = c->r[3], r = x + y; c->r[7] = r; }
if ((CRB(0))) { goto L_802CB580; }
c->cr[0] = CMPS((int32_t)c->r[4], 4);
if ((!CRB(0))) { goto L_802CB580; }
{ uint32_t ea = c->r[7]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t x = c->r[5], y = c->r[3], r = x + y; c->r[8] = r; }
{ uint32_t ea = (c->r[7] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[8]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[8] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_802CB580:
c->r[4] = c->r[4] + (uint32_t)1;
c->r[3] = c->r[3] + (uint32_t)12;
c->ctr--; if ((c->ctr != 0)) {  goto L_802CB558; }
c->r[5] = LD32(c->r[30]);
c->r[4] = c->r[1] + (uint32_t)24;
c->r[3] = LD32((c->r[5] + (uint32_t)100));
{ uint32_t ea = (c->r[5] + (uint32_t)432); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->lr = 0x802CB5A0u; fn_802B075C(c);
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)496); STF32(ea, c->f[0].d); } 
c->r[0] = LDS16((c->r[31] + (uint32_t)62));
c->r[3] = c->r[0] & 0xFFFFu; SET_CR0(c->r[3]);
if ((!CRB(2))) { goto L_802CB5CC; }
c->r[3] = 0x1u;
L_802CB5CC:
c->r[0] = c->r[3] & 0xFFFFu;
c->cr[0] = CMPU(c->r[0], 0x64u);
if ((!CRB(1))) { goto L_802CB5DC; }
c->r[3] = 0x64u;
L_802CB5DC:
c->r[0] = c->r[3] & 0xFFFFu;
c->r[3] = 0x64u;
{ int32_t x = (int32_t)c->r[3], y = (int32_t)c->r[0]; int bad = (y == 0) || (x == INT32_MIN && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
c->r[3]=p32(GetKartCtrl());
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[4] = c->r[30] + (uint32_t)112;
c->r[5] = c->r[30] + (uint32_t)62;
c->r[6] = c->r[0] & 0xFFFFu;
c->lr = 0x802CB600u; fn_802A27D0(c);
{ uint32_t ea = (c->r[30] + (uint32_t)112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = 0x43300000u;
c->r[4] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)48), c->r[3]); 
c->f[2].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[4] + (uint32_t)432); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[0] = LD16((c->r[31] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CB660; }
c->r[0] = LD16((c->r[31] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)48), c->r[3]); 
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CB67C;
L_802CB660:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CB670u; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CB67C:
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)12;
c->lr = 0x802CB688u; fn_8017E7C4(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802CB694u; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[3].d = v; c->ps1[3] = v;  }
c->r[5] = LD32(c->r[30]);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[5] + (uint32_t)488;
c->f[1].d=c->ps1[1]=0x1.9000000000000p+5;
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->r[5] = c->r[5] + (uint32_t)500;
c->lr = 0x802CB6B4u; fn_802A2384(c);
c->r[6] = LD32(c->r[30]);
c->r[5] = c->r[1] + (uint32_t)36;
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CB6CCu; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[30]);
c->r[4]=0;
c->r[5] = 0x2Cu;
c->lr = 0x802CB6E0u; fn_8029E080(c);
L_802CB6E0:
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_802CB6F4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-144); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)148), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[30] = c->r[3];
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
c->r[3]=p32(RCMGetManager());
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[1].d); } 
c->r[4] = LD32((c->r[3] + (uint32_t)68));
c->r[3] = LD32(c->r[30]);
c->r[29] = LD32((c->r[4] + (uint32_t)1244));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = c->r[29];
c->lr = 0x802CB750u; fn_8017E790(c);
c->r[31] = c->r[3];
c->r[3] = c->r[29];
c->r[0] = LDS16((c->r[31] + (uint32_t)60));
c->r[5] = 0x1u;
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CB768u; fn_8017E874(c);
c->r[0] = LDS16((c->r[31] + (uint32_t)60));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_802CB780; }
c->r[3] = LD32(c->r[30]);
c->lr = 0x802CB77Cu; fn_802B6B98(c);
goto L_802CBA04;
L_802CB780:
c->r[5] = LD32(c->r[30]);
c->r[4] = 0x0u;
c->r[0] = 0x4u;
c->r[3] = c->r[4];
c->r[6] = c->r[5] + (uint32_t)548;
c->r[5] = LD32((c->r[5] + (uint32_t)100));
c->ctr = c->r[0];
L_802CB79C:
c->cr[0] = CMPS((int32_t)c->r[4], 0);
{ uint32_t x = c->r[6], y = c->r[3], r = x + y; c->r[7] = r; }
if ((CRB(0))) { goto L_802CB7C4; }
c->cr[0] = CMPS((int32_t)c->r[4], 4);
if ((!CRB(0))) { goto L_802CB7C4; }
{ uint32_t ea = c->r[7]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t x = c->r[5], y = c->r[3], r = x + y; c->r[8] = r; }
{ uint32_t ea = (c->r[7] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[8]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[8] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_802CB7C4:
c->r[4] = c->r[4] + (uint32_t)1;
c->r[3] = c->r[3] + (uint32_t)12;
c->ctr--; if ((c->ctr != 0)) {  goto L_802CB79C; }
c->r[5] = LD32(c->r[30]);
c->r[4] = c->r[1] + (uint32_t)12;
c->r[3] = LD32((c->r[5] + (uint32_t)100));
{ uint32_t ea = (c->r[5] + (uint32_t)432); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->lr = 0x802CB7E4u; fn_802B075C(c);
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)496); STF32(ea, c->f[0].d); } 
c->r[0] = LDS16((c->r[31] + (uint32_t)62));
c->r[3] = c->r[0] & 0xFFFFu; SET_CR0(c->r[3]);
if ((!CRB(2))) { goto L_802CB810; }
c->r[3] = 0x1u;
L_802CB810:
c->r[0] = c->r[3] & 0xFFFFu;
c->cr[0] = CMPU(c->r[0], 0x64u);
if ((!CRB(1))) { goto L_802CB820; }
c->r[3] = 0x64u;
L_802CB820:
c->r[0] = c->r[3] & 0xFFFFu;
c->r[3] = 0x64u;
{ int32_t x = (int32_t)c->r[3], y = (int32_t)c->r[0]; int bad = (y == 0) || (x == INT32_MIN && y == -1); c->r[0] = bad ? (x < 0 ? 0xFFFFFFFFu : 0) : (uint32_t)(x / y); }
c->r[3]=p32(GetKartCtrl());
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[4] = c->r[30] + (uint32_t)112;
c->r[5] = c->r[30] + (uint32_t)62;
c->r[6] = c->r[0] & 0xFFFFu;
c->lr = 0x802CB844u; fn_802A27D0(c);
{ uint32_t ea = (c->r[30] + (uint32_t)112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)36;
c->r[4] = LD32(c->r[30]);
c->f[2].d=c->ps1[2]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[4] + (uint32_t)432); STF32(ea, c->f[0].d); } 
c->r[5] = LD32((c->r[30] + (uint32_t)4));
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[5] + (uint32_t)348); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)364); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802CB8A0u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
c->f[29].u = c->f[1].u;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(ddExactFMA(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CB928; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CB8EC; }
c->f[31].u = c->f[4].u;
goto L_802CB910;
L_802CB8EC:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802CB910:
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 0, 1, 0); } 
L_802CB928:
c->f[0].d=c->ps1[0]=0x1.3333340000000p-1;
c->r[3] = 0x43300000u;
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 3, 0, 0); }
{ double v = (double)(float)(c->f[29].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 1, 0); }
ST32((c->r[1] + (uint32_t)64), c->r[3]); 
c->f[2].d=0x1.0000000000000p+52;
{ double v0 = (double)(float)(c->f[3].d * c->f[29].d), v1 = (double)(float)(c->ps1[3] * c->f[29].d); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[3].d), v1 = (double)(float)(c->ps1[1] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[0] = LD16((c->r[31] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CB9BC; }
c->r[0] = LD16((c->r[31] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)64), c->r[3]); 
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CB9D8;
L_802CB9BC:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CB9CCu; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CB9D8:
c->r[6] = LD32(c->r[30]);
c->r[5] = c->r[1] + (uint32_t)48;
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CB9F0u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[30]);
c->r[4]=0;
c->r[5] = 0x2Eu;
c->lr = 0x802CBA04u; fn_8029E080(c);
L_802CBA04:
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)84); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)148));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)144;
RET();
}
static void fn_802CBDAC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-336); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)340), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)320); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)328); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)304); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)296); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[3] = 0x100000u;
c->r[5] = LD32(c->r[31]);
c->r[4] = 0x0u;
c->r[5] = LD32(c->r[5]);
c->r[0] = LD32((c->r[5] + (uint32_t)1396));
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CBE10; }
c->r[3] = c->r[31] + (uint32_t)8;
c->r[4] = c->r[1] + (uint32_t)132;
c->lr = 0x802CBE0Cu; fn_800A9740(c);
goto L_802CBE30;
L_802CBE10:
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = c->r[31] + (uint32_t)8;
c->r[3] = c->r[3] + (uint32_t)272;
c->lr = 0x802CBE20u; fn_800A9740(c);
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = c->r[1] + (uint32_t)132;
c->r[3] = c->r[3] + (uint32_t)272;
c->lr = 0x802CBE30u; fn_800A9740(c);
L_802CBE30:
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32(c->r[31]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CBE48u; fn_8017E790(c);
c->r[5] = LD32(c->r[31]);
c->r[4] = 0x43300000u;
c->r[30] = c->r[3];
ST32((c->r[1] + (uint32_t)280), c->r[4]); 
{ uint32_t ea = (c->r[5] + (uint32_t)328); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[0] = LD16((c->r[3] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)284), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)280); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CBEA0; }
c->r[0] = LD16((c->r[30] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)280), c->r[4]); 
c->r[3] = LD32(c->r[31]);
ST32((c->r[1] + (uint32_t)284), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)280); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CBEBC;
L_802CBEA0:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CBEB0u; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CBEBC:
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); } 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); } 
c->r[4] = LD32((c->r[31] + (uint32_t)4));
{ uint32_t ea = (c->r[30] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)40); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)44); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)572); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)580); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); } 
c->r[4] = LD32(c->r[31]);
c->r[3] = LD32(c->r[4]);
c->r[0] = LD32((c->r[3] + (uint32_t)1448));
c->cr[0] = CMPS((int32_t)c->r[0], 16);
if ((!CRB(2))) { goto L_802CBF38; }
{ uint32_t ea = (c->r[4] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[0].d); } 
goto L_802CBF88;
L_802CBF38:
c->cr[0] = CMPS((int32_t)c->r[0], 17);
if ((!CRB(2))) { goto L_802CBF54; }
{ uint32_t ea = (c->r[4] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[0].d); } 
goto L_802CBF88;
L_802CBF54:
c->cr[0] = CMPS((int32_t)c->r[0], 13);
if ((!CRB(2))) { goto L_802CBF70; }
{ uint32_t ea = (c->r[4] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[0].d); } 
goto L_802CBF88;
L_802CBF70:
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((!CRB(2))) { goto L_802CBF88; }
{ uint32_t ea = (c->r[4] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[0].d); } 
L_802CBF88:
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
c->r[4] = c->r[1] + (uint32_t)84;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CBFA4u; fn_802A2C14(c);
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
c->r[4] = c->r[1] + (uint32_t)36;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CBFC0u; fn_802A2D20(c);
c->r[3] = c->r[1] + (uint32_t)84;
c->r[4] = c->r[1] + (uint32_t)36;
c->r[5] = c->r[3];
c->lr = 0x802CBFD0u; fn_800A9774(c);
c->r[4] = c->r[1] + (uint32_t)84;
c->r[3] = c->r[1] + (uint32_t)132;
c->r[5] = c->r[4];
c->lr = 0x802CBFE0u; fn_800A9774(c);
c->r[3] = LD32(c->r[31]);
c->r[4] = c->r[1] + (uint32_t)84;
{ uint32_t ea = (c->r[1] + (uint32_t)92); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)500); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d=c->ps1[2]=0x1.920c4a0000000p+1;
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[30].d, c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ uint32_t ea = (c->r[3] + (uint32_t)488); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)108); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[30].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)124); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)508); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[30].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)496); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)28); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CC040u; fn_802A2C14(c);
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
c->r[4] = c->r[1] + (uint32_t)36;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d * c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CC05Cu; fn_802A2D20(c);
c->r[3] = c->r[1] + (uint32_t)84;
c->r[4] = c->r[1] + (uint32_t)36;
c->r[5] = c->r[3];
c->lr = 0x802CC06Cu; fn_800A9774(c);
c->r[4] = c->r[1] + (uint32_t)84;
c->r[3] = c->r[1] + (uint32_t)132;
c->r[5] = c->r[4];
c->lr = 0x802CC07Cu; fn_800A9774(c);
c->r[5] = LD32(c->r[31]);
c->r[3] = c->r[1] + (uint32_t)180;
{ uint32_t ea = (c->r[1] + (uint32_t)92); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = 0x0u;
c->f[2].d=c->ps1[2]=0x1.9000000000000p+6;
{ uint32_t ea = (c->r[5] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)500); STF32(ea, c->f[0].d); } 
c->r[5] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)108); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)504); STF32(ea, c->f[0].d); } 
c->r[5] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)124); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->lr = 0x802CC0C8u; fn_8017EA48(c);
c->r[4] = LD32(c->r[31]);
c->r[3] = c->r[1] + (uint32_t)180;
c->r[5] = c->r[31] + (uint32_t)128;
c->r[4] = c->r[4] + (uint32_t)488;
c->lr = 0x802CC0DCu; fn_8017EB5C(c);
c->r[5] = LD32((c->r[31] + (uint32_t)4));
c->r[3] = 0x400000u;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[5] + (uint32_t)1396));
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CC1AC; }
c->r[0] = LD32((c->r[1] + (uint32_t)256));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_802CC11C; }
c->cr[0] = CMPS((int32_t)c->r[0], 18);
if ((!CRB(2))) { goto L_802CC17C; }
L_802CC11C:
c->r[3] = c->r[1] + (uint32_t)180;
c->r[4] = c->r[1] + (uint32_t)12;
c->r[5] = 0x0u;
c->lr = 0x802CC12Cu; fn_801807D4(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+1;
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)496); STF32(ea, c->f[0].d); } 
goto L_802CC1AC;
L_802CC17C:
c->r[3] = c->r[1] + (uint32_t)180;
c->lr = 0x802CC184u; fn_80180370(c);
c->r[3] = LD32(c->r[31]);
c->f[2].d=c->ps1[2]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802CC1AC; }
{ double v = (double)(float)(c->f[3].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[0].d); } 
L_802CC1AC:
c->r[3] = LD32(c->r[31]);
c->r[5] = c->r[1] + (uint32_t)24;
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)128); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)136); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[31]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CC1E0u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x30u;
c->lr = 0x802CC1F4u; fn_8029E080(c);
{ uint32_t ea = (c->r[1] + (uint32_t)328); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)320); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)304); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)296); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)340));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)336;
RET();
}
static void fn_802CC218(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 26, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[4]=p32(RCMGetManager());
c->r[30] = c->r[3];
c->r[3] = LD32(c->r[3]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[29] = LD32((c->r[5] + (uint32_t)1244));
c->r[3] = c->r[29];
c->lr = 0x802CC278u; fn_8017E790(c);
c->r[31] = c->r[3];
c->r[3] = c->r[29];
c->r[0] = LDS16((c->r[31] + (uint32_t)60));
c->r[5] = 0x1u;
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CC290u; fn_8017E874(c);
c->f[3].d=c->ps1[3]=0x0.0p+0;
c->r[0] = 0x43300000u;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[5] = c->r[1] + (uint32_t)12;
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[3].d); } 
c->f[1].d=0x1.0000080000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->f[2].d=c->ps1[2]=0x1.0624de0000000p-11;
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[3].d); } 
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[5];
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[4].d), v1 = (double)(float)(c->ps1[3] - c->ps1[4]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 3, 1, 0); }
ST32((c->r[1] + (uint32_t)48), c->r[0]); 
{ uint32_t ea = c->r[5]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[0].d), v1 = (double)(float)(c->ps1[3] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->r[0] = LDS16((c->r[31] + (uint32_t)62));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[26].d = v; c->ps1[26] = v;  }
c->lr = 0x802CC314u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ double v = (double)(float)(c->f[26].d * c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[29].d, c->f[29].d, c->f[3].d)), v1 = (double)(float)(ddExactFMA(c->ps1[29], c->ps1[29], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CC39C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CC360; }
c->f[31].u = c->f[4].u;
goto L_802CC384;
L_802CC360:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802CC384:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
L_802CC39C:
c->r[3] = c->r[1] + (uint32_t)12;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d + c->f[1].d), v1 = (double)(float)(c->ps1[0] + c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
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
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802CC418u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 3, 0, 0); }
;
c->f[0].d=c->ps1[0]=0x1.47ae140000000p-7;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[28].d, c->f[28].d, c->f[3].d)), v1 = (double)(float)(ddExactFMA(c->ps1[28], c->ps1[28], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CC4A4; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CC468; }
c->f[30].u = c->f[4].u;
goto L_802CC48C;
L_802CC468:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802CC48C:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
L_802CC4A4:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
c->r[3] = 0x43300000u;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[3].d = v0; c->ps1[3] = v1;  }
ST32((c->r[1] + (uint32_t)48), c->r[3]); 
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
c->f[2].d=0x1.0000000000000p+52;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[3].d), v1 = (double)(float)(c->ps1[1] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[0] = LD16((c->r[31] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CC530; }
c->r[0] = LD16((c->r[31] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)48), c->r[3]); 
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CC54C;
L_802CC530:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CC540u; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CC54C:
c->r[6] = LD32(c->r[30]);
c->r[5] = c->r[1] + (uint32_t)36;
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CC564u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[30]);
c->r[4]=0;
c->r[5] = 0x32u;
c->lr = 0x802CC578u; fn_8029E080(c);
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
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[26].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)68); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)180));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)176;
RET();
}
static void fn_802B7580(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)84), c->r[0]); 
c->r[5] = c->r[1] + (uint32_t)32;
ST32((c->r[1] + (uint32_t)76), c->r[31]); 
c->r[31] = c->r[3];
c->r[4] = c->r[31] + (uint32_t)500;
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[31] + (uint32_t)380); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)852); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)856); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)848); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)1256); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)384); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)364); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)348); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)332); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 4, 0, 0); }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[3].d=c->ps1[3]=0x1.6800000000000p+7;
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[6].d); } 
{ double v = (double)(float)(c->f[0].d / c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[5].d); } 
{ uint32_t ea = c->r[5]; psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[7].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[5].d - c->f[4].d), v1 = (double)(float)(c->ps1[5] - c->ps1[4]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 4, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[0].d), v1 = (double)(float)(c->ps1[4] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)344); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[6] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[6] + (uint32_t)1252); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
c->lr = 0x802B7630u; fn_802A2384(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[3] = c->r[1] + (uint32_t)44;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)500); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[2].d), v1 = (double)(float)(c->ps1[1] - c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802B766Cu; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[31] + (uint32_t)500); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)1252); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[3].d); } 
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[2].d * c->f[5].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ double v = (double)(float)(c->f[3].d * c->f[5].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[5].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ double v0 = (double)(float)(c->f[4].d - c->f[0].d), v1 = (double)(float)(c->ps1[4] - c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)488); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)496); psq_store(c, ea, 0, 1, 0); } 
c->r[3] = LD32((c->r[31] + (uint32_t)104));
c->lr = 0x802B76D8u; fn_802CA204(c);
c->r[3] = c->r[31] + (uint32_t)128;
c->r[4] = c->r[31] + (uint32_t)488;
c->r[5] = c->r[1] + (uint32_t)56;
c->r[6] = c->r[31] + (uint32_t)500;
c->lr = 0x802B76ECu; fn_800A9D6C(c);
;
c->r[3] = c->r[31];
c->r[4]=0;
c->r[5] = 0x2u;
c->lr = 0x802B7700u; fn_8029E080(c);
c->r[0] = LD32((c->r[1] + (uint32_t)84));
c->r[31] = LD32((c->r[1] + (uint32_t)76));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)80;
RET();
}
static void fn_802CA204(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-128); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->r[4] = 0x0u;
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
ST32((c->r[1] + (uint32_t)124), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = c->r[1] + (uint32_t)20;
c->lr = 0x802CA224u; fn_8017EA48(c);
c->r[4] = LD32(c->r[31]);
c->r[3] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[31] + (uint32_t)128;
c->r[4] = c->r[4] + (uint32_t)488;
c->lr = 0x802CA238u; fn_8017EB5C(c);
c->r[5] = LD32((c->r[31] + (uint32_t)4));
c->r[3] = 0x400000u;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[5] + (uint32_t)1396));
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CA308; }
c->r[0] = LD32((c->r[1] + (uint32_t)96));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_802CA278; }
c->cr[0] = CMPS((int32_t)c->r[0], 18);
if ((!CRB(2))) { goto L_802CA2D8; }
L_802CA278:
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = 0x0u;
c->lr = 0x802CA288u; fn_801807D4(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+1;
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)496); STF32(ea, c->f[0].d); } 
goto L_802CA308;
L_802CA2D8:
c->r[3] = c->r[1] + (uint32_t)20;
c->lr = 0x802CA2E0u; fn_80180370(c);
c->r[3] = LD32(c->r[31]);
c->f[2].d=c->ps1[2]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802CA308; }
{ double v = (double)(float)(c->f[3].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[0].d); } 
L_802CA308:
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)128); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)136); STF32(ea, c->f[0].d); } 
c->r[31] = LD32((c->r[1] + (uint32_t)124));
c->r[0] = LD32((c->r[1] + (uint32_t)132));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)128;
RET();
}
static void fn_802CA338(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)100), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[4]=p32(RCMGetManager());
c->r[31] = c->r[3];
c->r[3] = LD32(c->r[3]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CA374u; fn_8017E790(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[30] = c->r[3];
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[5] = c->r[31] + (uint32_t)152;
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
c->r[3] = c->r[5];
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = c->r[30]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)492); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)496); STF32(ea, c->f[0].d); } 
c->r[6] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[6] + (uint32_t)348); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)364); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[0].d), v1 = (double)(float)(c->ps1[3] - c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802CA3F4u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)112); STF32(ea, c->f[1].d); } 
;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)152); psq_load(c, ea, 2, 0, 0); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)160); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(ddExactFMA(c->f[30].d, c->f[30].d, c->f[2].d)), v1 = (double)(float)(ddExactFMA(c->ps1[30], c->ps1[30], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CA47C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CA440; }
c->f[31].u = c->f[4].u;
goto L_802CA464;
L_802CA440:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802CA464:
{ uint32_t ea = (c->r[31] + (uint32_t)152); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)160); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)152); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)160); psq_store(c, ea, 0, 1, 0); } 
L_802CA47C:
{ uint32_t ea = (c->r[31] + (uint32_t)152); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[30];
{ uint32_t ea = (c->r[31] + (uint32_t)112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = LD32(c->r[31]);
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)488); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)156); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)112); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[5] = LD32(c->r[31]);
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)492); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)160); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = LD32(c->r[31]);
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)496); STF32(ea, c->f[0].d); } 
c->r[5] = LD32(c->r[31]);
{ uint32_t ea = (c->r[5] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)500); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)504); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->lr = 0x802CA4ECu; fn_8017E7C4(c);
c->r[3] = LD32(c->r[31]);
c->r[0] = 0x43300000u;
c->f[3].d=c->ps1[3]=0x1.9000000000000p+6;
c->r[5] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)500); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
ST32((c->r[1] + (uint32_t)48), c->r[0]); 
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->f[1].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)504); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)508); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->r[0] = LD16((c->r[30] + (uint32_t)50));
c->r[3] = LD32(c->r[31]);
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)128); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)136); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[31]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CA584u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x23u;
c->lr = 0x802CA598u; fn_8029E080(c);
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)100));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)96;
RET();
}
static void fn_802CA870(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)84), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[4]=p32(RCMGetManager());
c->r[31] = c->r[3];
c->r[3] = LD32(c->r[3]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CA8ACu; fn_8017E790(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[30] = c->r[3];
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[3] = c->r[31] + (uint32_t)152;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->f[2].d=c->ps1[2]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
c->r[5] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[5] + (uint32_t)348); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)364); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)500); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); STF32(ea, c->f[3].d); } 
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = c->r[30]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)492); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)496); STF32(ea, c->f[0].d); } 
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802CA934u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)112); STF32(ea, c->f[1].d); } 
;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)152); psq_load(c, ea, 2, 0, 0); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)160); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(ddExactFMA(c->f[30].d, c->f[30].d, c->f[2].d)), v1 = (double)(float)(ddExactFMA(c->ps1[30], c->ps1[30], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CA9BC; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CA980; }
c->f[31].u = c->f[4].u;
goto L_802CA9A4;
L_802CA980:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802CA9A4:
{ uint32_t ea = (c->r[31] + (uint32_t)152); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)160); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)152); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)160); psq_store(c, ea, 0, 1, 0); } 
L_802CA9BC:
c->r[3] = LD32(c->r[31]);
c->r[0] = 0x43300000u;
{ uint32_t ea = (c->r[31] + (uint32_t)152); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[5] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[31] + (uint32_t)112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)500); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
ST32((c->r[1] + (uint32_t)24), c->r[0]); 
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->f[1].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[3] + (uint32_t)488); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[31] + (uint32_t)156); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)112); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)504); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[31] + (uint32_t)160); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)112); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)508); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)496); STF32(ea, c->f[0].d); } 
c->r[0] = LD16((c->r[30] + (uint32_t)50));
c->r[3] = LD32(c->r[31]);
ST32((c->r[1] + (uint32_t)28), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)128); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)136); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[31]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CAA5Cu; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x25u;
c->lr = 0x802CAA70u; fn_8029E080(c);
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)84));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)80;
RET();
}
static void fn_802CBA30(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-176); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)180), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[4]=p32(RCMGetManager());
c->r[30] = c->r[3];
c->r[3] = LD32(c->r[3]);
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[3] + (uint32_t)276));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CBA6Cu; fn_8017E790(c);
c->r[6] = LD32(c->r[30]);
c->r[31] = c->r[3];
c->r[5] = 0x100000u;
c->r[4] = 0x0u;
c->r[6] = LD32(c->r[6]);
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[3] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[3] & c->r[5];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CBB00; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)48); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[30]);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)284); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)20); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[30]);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)300); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)36); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[30]);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)316); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)52); STF32(ea, c->f[0].d); } 
goto L_802CBB0C;
L_802CBB00:
c->r[3] = c->r[6] + (uint32_t)272;
c->r[4] = c->r[30] + (uint32_t)8;
c->lr = 0x802CBB0Cu; fn_800A9740(c);
L_802CBB0C:
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = 0x43300000u;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->f[2].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
c->r[4] = LD16((c->r[31] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)120), c->r[0]); 
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)124), c->r[4]); 
{ uint32_t ea = (c->r[1] + (uint32_t)120); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[1].d); } 
c->r[4] = LD32((c->r[30] + (uint32_t)4));
{ uint32_t ea = (c->r[31] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)40); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)44); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)572); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)580); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); } 
c->r[4] = LD32(c->r[30]);
c->r[3] = LD32(c->r[4]);
c->r[0] = LD32((c->r[3] + (uint32_t)1448));
c->cr[0] = CMPS((int32_t)c->r[0], 16);
if ((!CRB(2))) { goto L_802CBBAC; }
{ uint32_t ea = (c->r[4] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[0].d); } 
goto L_802CBBFC;
L_802CBBAC:
c->cr[0] = CMPS((int32_t)c->r[0], 17);
if ((!CRB(2))) { goto L_802CBBC8; }
{ uint32_t ea = (c->r[4] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[0].d); } 
goto L_802CBBFC;
L_802CBBC8:
c->cr[0] = CMPS((int32_t)c->r[0], 13);
if ((!CRB(2))) { goto L_802CBBE4; }
{ uint32_t ea = (c->r[4] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[0].d); } 
goto L_802CBBFC;
L_802CBBE4:
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((!CRB(2))) { goto L_802CBBFC; }
{ uint32_t ea = (c->r[4] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[0].d); } 
L_802CBBFC:
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
c->r[4] = c->r[1] + (uint32_t)68;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CBC18u; fn_802A2C14(c);
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
c->r[4] = c->r[1] + (uint32_t)20;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CBC34u; fn_802A2D20(c);
c->r[3] = c->r[1] + (uint32_t)68;
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[3];
c->lr = 0x802CBC44u; fn_800A9774(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[1] + (uint32_t)68;
c->r[5] = c->r[4];
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)272;
c->lr = 0x802CBC5Cu; fn_800A9774(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)500); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d=c->ps1[2]=0x1.920c4a0000000p+1;
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[30].d, c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ uint32_t ea = (c->r[3] + (uint32_t)488); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)92); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[30].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)108); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)508); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[30].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)496); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)28); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CBCBCu; fn_802A2C14(c);
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
c->r[4] = c->r[1] + (uint32_t)20;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d * c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CBCD8u; fn_802A2D20(c);
c->r[3] = c->r[1] + (uint32_t)68;
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[3];
c->lr = 0x802CBCE8u; fn_800A9774(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[1] + (uint32_t)68;
c->r[5] = c->r[4];
c->r[3] = LD32(c->r[3]);
c->r[3] = c->r[3] + (uint32_t)272;
c->lr = 0x802CBD00u; fn_800A9774(c);
c->r[3] = LD32(c->r[30]);
c->r[5] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d=c->ps1[2]=0x1.9000000000000p+6;
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)92); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)108); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)128); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)136); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[30]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CBD74u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[30]);
c->r[4]=0;
c->r[5] = 0x2Fu;
c->lr = 0x802CBD88u; fn_8029E080(c);
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)180));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)176;
RET();
}
static void fn_802CC5BC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-192); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)196), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[5]=p32(RCMGetManager());
c->r[4] = 0x70610000u;
c->r[30] = c->r[3];
c->r[3] = LD32((c->r[5] + (uint32_t)68));
c->r[4] = c->r[4] + (uint32_t)29281;
c->r[31] = LD32((c->r[3] + (uint32_t)1244));
c->r[3] = c->r[31];
c->lr = 0x802CC5FCu; fn_8017E720(c);
c->cr[0] = CMPS((int32_t)c->r[3], -1);
if ((!CRB(2))) { goto L_802CC6C8; }
c->r[4] = LD32(c->r[30]);
;
c->r[3]=p32(viewdata);
c->f[1].d=c->ps1[1]=0x1.f400000000000p+8;
c->r[0] = LD8((c->r[4] + (uint32_t)228));
c->f[2].d=c->ps1[2]=0x1.6542e60000000p-2;
c->r[0] = (uint32_t)((int32_t)c->r[0] * 40);
c->f[3].d=c->ps1[3]=0x0.0p+0;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[30] + (uint32_t)4));
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)348); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)364); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)848); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); } 
{ double v0 = (double)(float)(c->f[5].d - c->f[0].d), v1 = (double)(float)(c->ps1[5] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)500); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)856); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[0].d), v1 = (double)(float)(c->ps1[4] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)508); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = LD32(c->r[30]);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[5] + (uint32_t)500;
c->r[5] = c->r[5] + (uint32_t)488;
c->lr = 0x802CC684u; fn_802A2384(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)20;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
c->r[6] = LD32(c->r[30]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CC6B0u; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[30]);
c->r[4]=0;
c->r[5] = 0x33u;
c->lr = 0x802CC6C4u; fn_8029E080(c);
goto L_802CC9F0;
L_802CC6C8:
c->r[5]=p32(RCMGetManager());
c->r[4] = 0x70610000u;
c->r[3] = c->r[31];
c->r[5] = LD32((c->r[5] + (uint32_t)68));
c->r[4] = c->r[4] + (uint32_t)29281;
c->r[31] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802CC6E4u; fn_8017E720(c);
c->r[4] = c->r[3];
c->r[3] = c->r[31];
c->lr = 0x802CC6F0u; fn_8017E790(c);
c->r[6] = LD32(c->r[30]);
c->r[31] = c->r[3];
c->r[5] = 0x100000u;
c->r[4] = 0x0u;
c->r[6] = LD32(c->r[6]);
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[3] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[3] & c->r[5];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CC784; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)48); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[30]);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)284); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)20); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[30]);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)300); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)36); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[30]);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)316); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)52); STF32(ea, c->f[0].d); } 
goto L_802CC790;
L_802CC784:
c->r[3] = c->r[6] + (uint32_t)272;
c->r[4] = c->r[30] + (uint32_t)8;
c->lr = 0x802CC790u; fn_800A9740(c);
L_802CC790:
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = 0x43300000u;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
c->f[2].d=0x1.0000000000000p+52;
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
c->r[4] = LD16((c->r[31] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)144), c->r[0]); 
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)148), c->r[4]); 
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[1].d); } 
c->r[4] = LD32((c->r[30] + (uint32_t)4));
{ uint32_t ea = (c->r[31] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)40); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)44); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)572); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)580); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); } 
c->r[5] = LD32(c->r[30]);
c->r[4] = LD32(c->r[5]);
c->r[3] = LD32((c->r[4] + (uint32_t)216));
c->r[0] = LD8((c->r[3] + (uint32_t)4));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CC890; }
c->r[0] = LD32((c->r[4] + (uint32_t)1448));
c->cr[0] = CMPS((int32_t)c->r[0], 16);
if ((!CRB(2))) { goto L_802CC840; }
{ uint32_t ea = (c->r[5] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.e000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)504); STF32(ea, c->f[0].d); } 
goto L_802CC890;
L_802CC840:
c->cr[0] = CMPS((int32_t)c->r[0], 17);
if ((!CRB(2))) { goto L_802CC85C; }
{ uint32_t ea = (c->r[5] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.e000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)504); STF32(ea, c->f[0].d); } 
goto L_802CC890;
L_802CC85C:
c->cr[0] = CMPS((int32_t)c->r[0], 13);
if ((!CRB(2))) { goto L_802CC878; }
{ uint32_t ea = (c->r[5] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)504); STF32(ea, c->f[0].d); } 
goto L_802CC890;
L_802CC878:
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((!CRB(2))) { goto L_802CC890; }
{ uint32_t ea = (c->r[5] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)504); STF32(ea, c->f[0].d); } 
L_802CC890:
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
c->r[4] = c->r[1] + (uint32_t)92;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CC8ACu; fn_802A2C14(c);
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
c->r[4] = c->r[1] + (uint32_t)44;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CC8C8u; fn_802A2D20(c);
c->r[3] = c->r[1] + (uint32_t)92;
c->r[4] = c->r[1] + (uint32_t)44;
c->r[5] = c->r[3];
c->lr = 0x802CC8D8u; fn_800A9774(c);
c->r[4] = c->r[1] + (uint32_t)92;
c->r[3] = c->r[30] + (uint32_t)8;
c->r[5] = c->r[4];
c->lr = 0x802CC8E8u; fn_800A9774(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[1] + (uint32_t)92;
{ uint32_t ea = (c->r[1] + (uint32_t)100); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)500); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d=c->ps1[2]=0x1.920c4a0000000p+1;
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[30].d, c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ uint32_t ea = (c->r[3] + (uint32_t)488); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)116); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)504); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[30].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)132); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)508); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[30].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)496); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)28); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CC948u; fn_802A2C14(c);
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
c->r[4] = c->r[1] + (uint32_t)44;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d * c->f[30].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802CC964u; fn_802A2D20(c);
c->r[3] = c->r[1] + (uint32_t)92;
c->r[4] = c->r[1] + (uint32_t)44;
c->r[5] = c->r[3];
c->lr = 0x802CC974u; fn_800A9774(c);
c->r[4] = c->r[1] + (uint32_t)92;
c->r[3] = c->r[30] + (uint32_t)8;
c->r[5] = c->r[4];
c->lr = 0x802CC984u; fn_800A9774(c);
c->r[3] = LD32(c->r[30]);
c->r[5] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[1] + (uint32_t)100); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d=c->ps1[2]=0x1.9000000000000p+6;
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)116); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)132); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[30]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CC9DCu; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[30]);
c->r[4]=0;
c->r[5] = 0x35u;
c->lr = 0x802CC9F0u; fn_8029E080(c);
L_802CC9F0:
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)196));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)192;
RET();
}
static void fn_802A27D0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = 0x43300000u;
c->r[7] = c->r[6] & 0xFFFFu;
c->f[4].d=0x1.0000000000000p+52;
c->r[3] = LD16(c->r[5]);
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)20), c->r[7]); 
{ double v = (double)(float)(c->f[1].d - c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
ST32((c->r[1] + (uint32_t)16), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
c->r[3] = LD16(c->r[5]);
c->r[0] = c->r[3] + (uint32_t)1;
ST16(c->r[5], c->r[0]); 
c->r[0] = LD16(c->r[5]);
c->cr[0] = CMPU(c->r[0], c->r[7]);
if ((CRB(0))) { goto L_802A283C; }
ST16(c->r[5], c->r[6]); 
L_802A283C:
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_802A2C14(CPU* c) {
c->f[2].d=c->ps1[2]=0x1.6800000000000p+7;
;
c->f[0].d=c->ps1[0]=0x1.920c4a0000000p+1;
c->r[5]=p32(&JMath::sincosTable_);
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[4].d=c->ps1[4]=0x1.0000000000000p+14;
c->f[1].d=c->ps1[1]=0x1.6800000000000p+6;
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
{ double v = (double)(float)(c->f[3].d / c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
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
{ uint32_t ea = (c->r[4] + (uint32_t)16); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)36); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)24); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)40); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)28); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)44); STF32(ea, c->f[2].d); } 
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802A2D20(CPU* c) {
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
;
c->f[3].d=c->ps1[3]=0x1.920c4a0000000p+1;
c->r[5]=p32(&JMath::sincosTable_);
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[4].d=c->ps1[4]=0x1.0000000000000p+14;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+6;
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
{ double v = (double)(float)(c->f[1].d / c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+0;
c->f[1].d=c->ps1[1]=0x0.0p+0;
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
static void fn_800A9774(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST64(ea, c->f[14].u); } 
{ uint32_t ea = c->r[4]; psq_load(c, ea, 6, 0, 0); }
;
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 7, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[15].u); } 
{static const float q[2]={0x0.0p+0,0x1.0000000000000p+0};c->r[6]=p32(q);}
{ uint32_t ea = (c->r[1] + (uint32_t)40); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[4] + (uint32_t)16); psq_load(c, ea, 8, 0, 0); }
{ double v0 = (double)(float)(c->f[6].d * c->f[0].d), v1 = (double)(float)(c->ps1[6] * c->f[0].d); c->f[12].d = v0; c->ps1[12] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[7].d * c->f[0].d), v1 = (double)(float)(c->ps1[7] * c->f[0].d); c->f[13].d = v0; c->ps1[13] = v1;  }
{ uint32_t ea = c->r[6]; psq_load(c, ea, 31, 0, 0); }
{ double v0 = (double)(float)(c->f[6].d * c->f[2].d), v1 = (double)(float)(c->ps1[6] * c->f[2].d); c->f[14].d = v0; c->ps1[14] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)24); psq_load(c, ea, 9, 0, 0); }
{ double v0 = (double)(float)(c->f[7].d * c->f[2].d), v1 = (double)(float)(c->ps1[7] * c->f[2].d); c->f[15].d = v0; c->ps1[15] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(ddExactFMA(c->f[8].d, c->ps1[0], c->f[12].d)), v1 = (double)(float)(ddExactFMA(c->ps1[8], c->ps1[0], c->ps1[12])); c->f[12].d = v0; c->ps1[12] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(ddExactFMA(c->f[8].d, c->ps1[2], c->f[14].d)), v1 = (double)(float)(ddExactFMA(c->ps1[8], c->ps1[2], c->ps1[14])); c->f[14].d = v0; c->ps1[14] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)32); psq_load(c, ea, 10, 0, 0); }
{ double v0 = (double)(float)(ddExactFMA(c->f[9].d, c->ps1[0], c->f[13].d)), v1 = (double)(float)(ddExactFMA(c->ps1[9], c->ps1[0], c->ps1[13])); c->f[13].d = v0; c->ps1[13] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)40); psq_load(c, ea, 11, 0, 0); }
{ double v0 = (double)(float)(ddExactFMA(c->f[9].d, c->ps1[2], c->f[15].d)), v1 = (double)(float)(ddExactFMA(c->ps1[9], c->ps1[2], c->ps1[15])); c->f[15].d = v0; c->ps1[15] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 5, 0, 0); }
{ double v0 = (double)(float)(ddExactFMA(c->f[10].d, c->f[1].d, c->f[12].d)), v1 = (double)(float)(ddExactFMA(c->ps1[10], c->f[1].d, c->ps1[12])); c->f[12].d = v0; c->ps1[12] = v1;  }
{ double v0 = (double)(float)(ddExactFMA(c->f[11].d, c->f[1].d, c->f[13].d)), v1 = (double)(float)(ddExactFMA(c->ps1[11], c->f[1].d, c->ps1[13])); c->f[13].d = v0; c->ps1[13] = v1;  }
{ double v0 = (double)(float)(ddExactFMA(c->f[10].d, c->f[3].d, c->f[14].d)), v1 = (double)(float)(ddExactFMA(c->ps1[10], c->f[3].d, c->ps1[14])); c->f[14].d = v0; c->ps1[14] = v1;  }
{ double v0 = (double)(float)(ddExactFMA(c->f[11].d, c->f[3].d, c->f[15].d)), v1 = (double)(float)(ddExactFMA(c->ps1[11], c->f[3].d, c->ps1[15])); c->f[15].d = v0; c->ps1[15] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 12, 0, 0); } 
{ double v0 = (double)(float)(c->f[6].d * c->f[4].d), v1 = (double)(float)(c->ps1[6] * c->f[4].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(ddExactFMA(c->f[31].d, c->ps1[1], c->f[13].d)), v1 = (double)(float)(ddExactFMA(c->ps1[31], c->ps1[1], c->ps1[13])); c->f[13].d = v0; c->ps1[13] = v1;  }
{ double v0 = (double)(float)(c->f[7].d * c->f[4].d), v1 = (double)(float)(c->ps1[7] * c->f[4].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)16); psq_store(c, ea, 14, 0, 0); } 
{ double v0 = (double)(float)(ddExactFMA(c->f[31].d, c->ps1[3], c->f[15].d)), v1 = (double)(float)(ddExactFMA(c->ps1[31], c->ps1[3], c->ps1[15])); c->f[15].d = v0; c->ps1[15] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 13, 0, 0); } 
{ double v0 = (double)(float)(ddExactFMA(c->f[8].d, c->ps1[4], c->f[2].d)), v1 = (double)(float)(ddExactFMA(c->ps1[8], c->ps1[4], c->ps1[2])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(ddExactFMA(c->f[9].d, c->ps1[4], c->f[0].d)), v1 = (double)(float)(ddExactFMA(c->ps1[9], c->ps1[4], c->ps1[0])); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(ddExactFMA(c->f[10].d, c->f[5].d, c->f[2].d)), v1 = (double)(float)(ddExactFMA(c->ps1[10], c->f[5].d, c->ps1[2])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[14].u = LD64(ea); }
{ uint32_t ea = (c->r[5] + (uint32_t)24); psq_store(c, ea, 15, 0, 0); } 
{ double v0 = (double)(float)(ddExactFMA(c->f[11].d, c->f[5].d, c->f[0].d)), v1 = (double)(float)(ddExactFMA(c->ps1[11], c->f[5].d, c->ps1[0])); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)32); psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(ddExactFMA(c->f[31].d, c->ps1[5], c->f[0].d)), v1 = (double)(float)(ddExactFMA(c->ps1[31], c->ps1[5], c->ps1[0])); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[15].u = LD64(ea); }
{ uint32_t ea = (c->r[5] + (uint32_t)40); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->f[31].u = LD64(ea); }
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_802CE8E8(CPU* c) {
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
c->r[5]=p32(RCMGetManager());
c->r[30] = c->r[3];
c->r[4] = LD32((c->r[3] + (uint32_t)68));
c->r[3] = LD32((c->r[5] + (uint32_t)68));
c->r[29] = LD32((c->r[3] + (uint32_t)1244));
c->r[3] = c->r[29];
c->lr = 0x802CE92Cu; fn_8017E790(c);
c->r[31] = c->r[3];
c->r[3] = c->r[29];
c->r[0] = LDS16((c->r[31] + (uint32_t)60));
c->r[5] = 0x1u;
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CE944u; fn_8017E874(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
c->r[4]=p32(RCMGetManager());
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
{ double v0 = (double)(float)(c->f[1].d - c->f[2].d), v1 = (double)(float)(c->ps1[1] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)496); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
c->r[3] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[30] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)1244));
c->lr = 0x802CE9A8u; fn_8017E790(c);
c->r[29] = c->r[3];
c->r[3] = c->r[1] + (uint32_t)12;
c->r[28] = LDS16((c->r[29] + (uint32_t)62));
c->lr = 0x802CE9B8u; introMagnitude(c);
c->r[3] = c->r[28] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)52), c->r[3]); 
c->r[3] = LDS16((c->r[29] + (uint32_t)52));
ST32((c->r[1] + (uint32_t)48), c->r[0]); 
c->f[2].d=0x1.0000080000000p+52;
c->cr[0] = CMPS((int32_t)c->r[3], 0);
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
c->f[3].d=c->ps1[3]=0x1.0624de0000000p-11;
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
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
c->lr = 0x802CEA24u; fn_802D16A4(c);
goto L_802CEA50;
L_802CEA28:
c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CEA48; }
c->r[3] = c->r[30];
c->lr = 0x802CEA38u; fn_802D1F00(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CEA50; }
c->r[0] = 0x0u;
goto L_802CEAB4;
L_802CEA48:
c->r[3] = c->r[30];
c->lr = 0x802CEA50u; fn_802D0FF4(c);
L_802CEA50:
c->r[0] = 0x1u;
goto L_802CEAB4;
L_802CEA58:
c->f[0].d=c->ps1[0]=0x1.4000000000000p+2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802CEAAC; }
c->r[3] = LD16((c->r[30] + (uint32_t)56));
c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CEA7C; }
c->r[3] = c->r[30];
c->lr = 0x802CEA78u; fn_802D16A4(c);
goto L_802CEAA4;
L_802CEA7C:
c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CEA9C; }
c->r[3] = c->r[30];
c->lr = 0x802CEA8Cu; fn_802D1F00(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CEAA4; }
c->r[0] = 0x0u;
goto L_802CEAB4;
L_802CEA9C:
c->r[3] = c->r[30];
c->lr = 0x802CEAA4u; fn_802D0FF4(c);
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
;
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[30].d, c->f[30].d, c->f[2].d)), v1 = (double)(float)(ddExactFMA(c->ps1[30], c->ps1[30], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CEB40; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CEB04; }
c->f[31].u = c->f[4].u;
goto L_802CEB28;
L_802CEB04:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802CEB28:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
L_802CEB40:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
c->r[3] = 0x43300000u;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[3].d = v0; c->ps1[3] = v1;  }
ST32((c->r[1] + (uint32_t)48), c->r[3]); 
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
c->f[2].d=0x1.0000000000000p+52;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[3].d), v1 = (double)(float)(c->ps1[1] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[0] = LD16((c->r[31] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CEBCC; }
c->r[0] = LD16((c->r[31] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)48), c->r[3]); 
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CEBE8;
L_802CEBCC:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CEBDCu; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CEBE8:
c->r[6] = LD32(c->r[30]);
c->r[5] = c->r[1] + (uint32_t)36;
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CEC00u; fn_800A9D6C(c);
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
RET();
}
static void fn_802CEC2C(CPU* c) {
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
c->r[5]=p32(RCMGetManager());
c->r[30] = c->r[3];
c->r[4] = LD32((c->r[3] + (uint32_t)68));
c->r[3] = LD32((c->r[5] + (uint32_t)68));
c->r[29] = LD32((c->r[3] + (uint32_t)1244));
c->r[3] = c->r[29];
c->lr = 0x802CEC80u; fn_8017E790(c);
c->r[31] = c->r[3];
c->r[3] = c->r[29];
c->r[0] = LDS16((c->r[31] + (uint32_t)60));
c->r[5] = 0x1u;
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CEC98u; fn_8017E874(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
c->r[4]=p32(RCMGetManager());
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
{ double v0 = (double)(float)(c->f[1].d - c->f[2].d), v1 = (double)(float)(c->ps1[1] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)496); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
c->r[3] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[30] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)1244));
c->lr = 0x802CECFCu; fn_8017E790(c);
c->r[29] = c->r[3];
c->r[3] = c->r[1] + (uint32_t)12;
c->r[28] = LDS16((c->r[29] + (uint32_t)62));
c->lr = 0x802CED0Cu; introMagnitude(c);
c->r[3] = c->r[28] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)52), c->r[3]); 
c->r[3] = LDS16((c->r[29] + (uint32_t)52));
ST32((c->r[1] + (uint32_t)48), c->r[0]); 
c->f[2].d=0x1.0000080000000p+52;
c->cr[0] = CMPS((int32_t)c->r[3], 0);
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
c->f[3].d=c->ps1[3]=0x1.0624de0000000p-11;
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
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
c->lr = 0x802CED78u; fn_802D16A4(c);
goto L_802CEDA4;
L_802CED7C:
c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CED9C; }
c->r[3] = c->r[30];
c->lr = 0x802CED8Cu; fn_802D1F00(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CEDA4; }
c->r[0] = 0x0u;
goto L_802CEE08;
L_802CED9C:
c->r[3] = c->r[30];
c->lr = 0x802CEDA4u; fn_802D0FF4(c);
L_802CEDA4:
c->r[0] = 0x1u;
goto L_802CEE08;
L_802CEDAC:
c->f[0].d=c->ps1[0]=0x1.4000000000000p+2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802CEE00; }
c->r[3] = LD16((c->r[30] + (uint32_t)56));
c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CEDD0; }
c->r[3] = c->r[30];
c->lr = 0x802CEDCCu; fn_802D16A4(c);
goto L_802CEDF8;
L_802CEDD0:
c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CEDF0; }
c->r[3] = c->r[30];
c->lr = 0x802CEDE0u; fn_802D1F00(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CEDF8; }
c->r[0] = 0x0u;
goto L_802CEE08;
L_802CEDF0:
c->r[3] = c->r[30];
c->lr = 0x802CEDF8u; fn_802D0FF4(c);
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
;
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[29].d, c->f[29].d, c->f[2].d)), v1 = (double)(float)(ddExactFMA(c->ps1[29], c->ps1[29], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CEE94; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CEE58; }
c->f[31].u = c->f[4].u;
goto L_802CEE7C;
L_802CEE58:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802CEE7C:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
L_802CEE94:
c->r[3] = c->r[1] + (uint32_t)12;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d + c->f[1].d), v1 = (double)(float)(c->ps1[0] + c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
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
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802CEF10u; introMagnitude(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 3, 0, 0); }
;
c->f[0].d=c->ps1[0]=0x1.47ae140000000p-7;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[28].d, c->f[28].d, c->f[3].d)), v1 = (double)(float)(ddExactFMA(c->ps1[28], c->ps1[28], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CEF9C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CEF60; }
c->f[30].u = c->f[4].u;
goto L_802CEF84;
L_802CEF60:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802CEF84:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
L_802CEF9C:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
c->r[3] = 0x43300000u;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[3].d = v0; c->ps1[3] = v1;  }
ST32((c->r[1] + (uint32_t)48), c->r[3]); 
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
c->f[2].d=0x1.0000000000000p+52;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[3].d), v1 = (double)(float)(c->ps1[1] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[0] = LD16((c->r[31] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CF028; }
c->r[0] = LD16((c->r[31] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)48), c->r[3]); 
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CF044;
L_802CF028:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CF038u; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CF044:
c->r[6] = LD32(c->r[30]);
c->r[5] = c->r[1] + (uint32_t)36;
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CF05Cu; fn_800A9D6C(c);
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
RET();
}
static void fn_802CF098(CPU* c) {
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
c->r[5]=p32(RCMGetManager());
c->r[30] = c->r[3];
c->r[4] = LD32((c->r[3] + (uint32_t)68));
c->r[3] = LD32((c->r[5] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)1244));
c->lr = 0x802CF0D8u; fn_8017E790(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[31] = c->r[3];
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
c->r[3]=p32(RCMGetManager());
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
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
c->r[3] = LD32((c->r[3] + (uint32_t)68));
c->r[4] = LD32((c->r[30] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)1244));
c->lr = 0x802CF140u; fn_8017E790(c);
c->r[29] = c->r[3];
c->r[3] = c->r[1] + (uint32_t)12;
c->r[28] = LDS16((c->r[29] + (uint32_t)62));
c->lr = 0x802CF150u; introMagnitude(c);
c->r[3] = c->r[28] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)44), c->r[3]); 
c->r[3] = LDS16((c->r[29] + (uint32_t)52));
ST32((c->r[1] + (uint32_t)40), c->r[0]); 
c->f[2].d=0x1.0000080000000p+52;
c->cr[0] = CMPS((int32_t)c->r[3], 0);
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
c->f[3].d=c->ps1[3]=0x1.0624de0000000p-11;
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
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
c->lr = 0x802CF1BCu; fn_802D16A4(c);
goto L_802CF1E8;
L_802CF1C0:
c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CF1E0; }
c->r[3] = c->r[30];
c->lr = 0x802CF1D0u; fn_802D1F00(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CF1E8; }
c->r[0] = 0x0u;
goto L_802CF24C;
L_802CF1E0:
c->r[3] = c->r[30];
c->lr = 0x802CF1E8u; fn_802D0FF4(c);
L_802CF1E8:
c->r[0] = 0x1u;
goto L_802CF24C;
L_802CF1F0:
c->f[0].d=c->ps1[0]=0x1.4000000000000p+2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802CF244; }
c->r[3] = LD16((c->r[30] + (uint32_t)56));
c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CF214; }
c->r[3] = c->r[30];
c->lr = 0x802CF210u; fn_802D16A4(c);
goto L_802CF23C;
L_802CF214:
c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CF234; }
c->r[3] = c->r[30];
c->lr = 0x802CF224u; fn_802D1F00(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CF23C; }
c->r[0] = 0x0u;
goto L_802CF24C;
L_802CF234:
c->r[3] = c->r[30];
c->lr = 0x802CF23Cu; fn_802D0FF4(c);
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
;
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[30].d, c->f[30].d, c->f[2].d)), v1 = (double)(float)(ddExactFMA(c->ps1[30], c->ps1[30], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CF2D8; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CF29C; }
c->f[31].u = c->f[4].u;
goto L_802CF2C0;
L_802CF29C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802CF2C0:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
L_802CF2D8:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
c->r[3] = 0x43300000u;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[3].d = v0; c->ps1[3] = v1;  }
ST32((c->r[1] + (uint32_t)40), c->r[3]); 
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
c->f[2].d=0x1.0000000000000p+52;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[3].d), v1 = (double)(float)(c->ps1[1] + c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_store(c, ea, 1, 1, 0); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[0] = LD16((c->r[31] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)44), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CF364; }
c->r[0] = LD16((c->r[31] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)40), c->r[3]); 
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)44), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CF380;
L_802CF364:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CF374u; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CF380:
c->r[6] = LD32(c->r[30]);
c->r[5] = c->r[1] + (uint32_t)24;
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CF398u; fn_800A9D6C(c);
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
RET();
}
static void fn_802CF3C4(CPU* c) {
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
c->r[5]=p32(RCMGetManager());
c->r[30] = c->r[3];
c->r[4] = LD32((c->r[3] + (uint32_t)68));
c->r[3] = LD32((c->r[5] + (uint32_t)68));
c->r[29] = LD32((c->r[3] + (uint32_t)1244));
c->r[3] = c->r[29];
c->lr = 0x802CF408u; fn_8017E790(c);
c->r[0] = c->r[3];
c->r[3] = c->r[29];
c->r[31] = c->r[0];
c->r[5] = 0x1u;
c->r[0] = LDS16((c->r[31] + (uint32_t)60));
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802CF424u; fn_8017E874(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
c->r[4]=p32(RCMGetManager());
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
{ double v0 = (double)(float)(c->f[1].d - c->f[2].d), v1 = (double)(float)(c->ps1[1] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)496); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 0, 1, 0); } 
c->r[3] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD32((c->r[30] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)1244));
c->lr = 0x802CF488u; fn_8017E790(c);
c->r[29] = c->r[3];
c->r[3] = c->r[1] + (uint32_t)24;
c->r[28] = LDS16((c->r[29] + (uint32_t)62));
c->lr = 0x802CF498u; introMagnitude(c);
c->r[3] = c->r[28] ^ 0x80000000u;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)68), c->r[3]); 
c->r[3] = LDS16((c->r[29] + (uint32_t)52));
ST32((c->r[1] + (uint32_t)64), c->r[0]); 
c->f[2].d=0x1.0000080000000p+52;
c->cr[0] = CMPS((int32_t)c->r[3], 0);
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
c->f[3].d=c->ps1[3]=0x1.0624de0000000p-11;
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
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
c->lr = 0x802CF504u; fn_802D16A4(c);
goto L_802CF530;
L_802CF508:
c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CF528; }
c->r[3] = c->r[30];
c->lr = 0x802CF518u; fn_802D1F00(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CF530; }
c->r[0] = 0x0u;
goto L_802CF594;
L_802CF528:
c->r[3] = c->r[30];
c->lr = 0x802CF530u; fn_802D0FF4(c);
L_802CF530:
c->r[0] = 0x1u;
goto L_802CF594;
L_802CF538:
c->f[0].d=c->ps1[0]=0x1.4000000000000p+2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802CF58C; }
c->r[3] = LD16((c->r[30] + (uint32_t)56));
c->r[0] = c->r[3] & 0x100u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CF55C; }
c->r[3] = c->r[30];
c->lr = 0x802CF558u; fn_802D16A4(c);
goto L_802CF584;
L_802CF55C:
c->r[0] = c->r[3] & 0x200u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802CF57C; }
c->r[3] = c->r[30];
c->lr = 0x802CF56Cu; fn_802D1F00(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802CF584; }
c->r[0] = 0x0u;
goto L_802CF594;
L_802CF57C:
c->r[3] = c->r[30];
c->lr = 0x802CF584u; fn_802D0FF4(c);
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
;
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[30].d, c->f[30].d, c->f[2].d)), v1 = (double)(float)(ddExactFMA(c->ps1[30], c->ps1[30], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802CF620; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802CF5E4; }
c->f[31].u = c->f[4].u;
goto L_802CF608;
L_802CF5E4:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802CF608:
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 0, 1, 0); } 
L_802CF620:
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 1, 0); }
c->r[4] = c->r[1] + (uint32_t)12;
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = LD32(c->r[30]);
{ uint32_t ea = (c->r[5] + (uint32_t)488); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d + c->f[1].d), v1 = (double)(float)(c->ps1[0] + c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)488); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)496); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)496); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802CF664u; fn_8017E7C4(c);
c->r[4] = LD32(c->r[30]);
c->r[3] = 0x43300000u;
c->f[4].d=c->ps1[4]=0x1.4000000000000p+3;
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
ST32((c->r[1] + (uint32_t)64), c->r[3]); 
{ double v = (double)(float)(ddExactFMA(c->f[4].d, c->f[1].d, c->f[0].d)); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d=0x1.0000000000000p+52;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[4] + (uint32_t)500); STF32(ea, c->f[1].d); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)492); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[4].d, c->f[3].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[1].d); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)496); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[4].d, c->f[3].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)508); STF32(ea, c->f[1].d); } 
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = (c->r[4] + (uint32_t)328); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
c->r[0] = LD16((c->r[31] + (uint32_t)64));
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(2))) { goto L_802CF6F8; }
c->r[0] = LD16((c->r[31] + (uint32_t)50));
ST32((c->r[1] + (uint32_t)64), c->r[3]); 
c->r[3] = LD32(c->r[30]);
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
goto L_802CF714;
L_802CF6F8:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802CF708u; fn_802A272C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[3] + (uint32_t)328); STF32(ea, c->f[0].d); } 
L_802CF714:
c->r[6] = LD32(c->r[30]);
c->r[5] = c->r[1] + (uint32_t)48;
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802CF72Cu; fn_800A9D6C(c);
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
RET();
}
static void fn_802D0044(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)40); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32((c->r[4] + (uint32_t)56));
c->r[0] = LDS16((c->r[3] + (uint32_t)32));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_802D0124; }
c->r[0] = 0x0u;
c->f[1].d=c->ps1[1]=0x0.0p+0;
ST16((c->r[31] + (uint32_t)60), c->r[0]); 
c->r[0] = 0x1u;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)108); STF32(ea, c->f[1].d); } 
ST16((c->r[31] + (uint32_t)64), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)112); STF32(ea, c->f[1].d); } 
ST16((c->r[31] + (uint32_t)62), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[31]);
c->lr = 0x802D00A4u; fn_802B60A0(c);
c->r[3] = LD32(c->r[31]);
c->f[0].d=c->ps1[0]=0x1.c000000000000p+1;
{ uint32_t ea = (c->r[3] + (uint32_t)396); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)396); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)776); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)784); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802D00CCu; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[1].d = v; c->ps1[1] = v;  }
c->r[6] = LD32(c->r[31]);
c->f[0].d=c->ps1[0]=0x1.91eb860000000p+1;
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[6] + (uint32_t)500;
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)396); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[6] + (uint32_t)488;
{ uint32_t ea = (c->r[6] + (uint32_t)428); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802D00F4u; fn_802A2384(c);
c->r[6] = LD32(c->r[31]);
c->r[5] = c->r[1] + (uint32_t)8;
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802D010Cu; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x1Eu;
c->lr = 0x802D0120u; fn_8029E080(c);
goto L_802D03F0;
L_802D0124:
c->r[0] = 0x0u;
c->f[1].d=c->ps1[1]=0x0.0p+0;
ST16((c->r[31] + (uint32_t)60), c->r[0]); 
c->r[0] = 0x1u;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)108); STF32(ea, c->f[1].d); } 
ST16((c->r[31] + (uint32_t)64), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)112); STF32(ea, c->f[1].d); } 
ST16((c->r[31] + (uint32_t)62), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[31]);
c->lr = 0x802D015Cu; fn_802B60A0(c);
c->r[4] = LD32(c->r[31]);
c->r[3]=p32(GetGeoObjMgr());
c->r[4] = LD8((c->r[4] + (uint32_t)227));
c->lr = 0x802D016Cu; fn_801F572C(c);
c->r[4] = LD32(c->r[31]);
c->r[30] = c->r[3];
c->f[1].d=c->ps1[1]=0x1.e666660000000p-1;
{ uint32_t ea = (c->r[4] + (uint32_t)396); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d=c->ps1[0]=0x1.3333340000000p-3;
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)396); STF32(ea, c->f[1].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)428); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)428); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)776); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)784); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802D01ACu; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[1].d = v; c->ps1[1] = v;  }
c->r[6] = LD32(c->r[31]);
c->f[0].d=c->ps1[0]=0x1.91eb860000000p+1;
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[6] + (uint32_t)500;
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)396); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[6] + (uint32_t)488;
{ uint32_t ea = (c->r[6] + (uint32_t)428); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802D01D4u; fn_802A2384(c);
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)152); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)156); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)160); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)500); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)164); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)504); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)168); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)508); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)172); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[30] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)776); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)784); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802D023Cu; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x1.91eb860000000p+1;
c->r[4] = LD32(c->r[31]);
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->r[4] = c->r[4] + (uint32_t)500;
c->f[1].d=c->ps1[1]=0x1.4000000000000p+6;
c->r[5] = c->r[4];
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->lr = 0x802D0264u; fn_802A2384(c);
c->r[3] = LD32(c->r[31]);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)776); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)784); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802D0278u; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[1].d = v; c->ps1[1] = v;  }
c->r[5] = LD32(c->r[31]);
c->f[0].d=c->ps1[0]=0x1.0bf23c0000000p+1;
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[5] + (uint32_t)500;
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[1].d=c->ps1[1]=0x1.9000000000000p+7;
c->r[5] = c->r[5] + (uint32_t)488;
c->f[2].d=c->ps1[2]=-0x1.0bf24e0000000p-1;
c->lr = 0x802D02A0u; fn_802A2384(c);
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)548); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)552); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)556); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)776); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)784); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802D02D0u; fn_8010C0C4(c);
c->r[5] = LD32(c->r[31]);
{ double v = (double)(float)c->f[1].d; c->f[3].d = v; c->ps1[3] = v;  }
c->f[0].d=c->ps1[0]=0x1.0bf24e0000000p+0;
c->r[4] = c->r[31] + (uint32_t)164;
c->r[3] = LD32(c->r[5]);
c->r[5] = c->r[5] + (uint32_t)560;
c->f[2].d=c->ps1[2]=0x1.4ccccc0000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)1252); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->lr = 0x802D0304u; fn_802A2384(c);
c->r[3] = LD32(c->r[31]);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)776); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)784); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802D0318u; fn_8010C0C4(c);
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)c->f[1].d; c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x1.eb3bb80000000p+0;
c->r[4] = c->r[31] + (uint32_t)164;
c->r[6] = LD32(c->r[3]);
c->r[5] = c->r[3] + (uint32_t)572;
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[6] + (uint32_t)1252); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->lr = 0x802D0344u; fn_802A2384(c);
c->r[4] = LD32(c->r[31]);
c->r[5] = 0x0u;
{ uint32_t ea = (c->r[31] + (uint32_t)152); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = 0x4u;
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[3] = c->r[5];
{ uint32_t ea = (c->r[4] + (uint32_t)584); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)156); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)588); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)160); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)592); STF32(ea, c->f[1].d); } 
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)432); STF32(ea, c->f[0].d); } 
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[4] + (uint32_t)436); STF32(ea, c->f[0].d); } 
c->r[4] = LD32(c->r[31]);
c->r[6] = c->r[4] + (uint32_t)548;
c->r[4] = LD32((c->r[4] + (uint32_t)100));
c->ctr = c->r[0];
L_802D0390:
c->cr[0] = CMPS((int32_t)c->r[5], 0);
{ uint32_t x = c->r[6], y = c->r[3], r = x + y; c->r[7] = r; }
if ((CRB(0))) { goto L_802D03B8; }
c->cr[0] = CMPS((int32_t)c->r[5], 4);
if ((!CRB(0))) { goto L_802D03B8; }
{ uint32_t ea = c->r[7]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t x = c->r[4], y = c->r[3], r = x + y; c->r[8] = r; }
{ uint32_t ea = (c->r[7] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[8]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[8] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_802D03B8:
c->r[5] = c->r[5] + (uint32_t)1;
c->r[3] = c->r[3] + (uint32_t)12;
c->ctr--; if ((c->ctr != 0)) {  goto L_802D0390; }
c->r[6] = LD32(c->r[31]);
c->r[5] = c->r[1] + (uint32_t)20;
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802D03DCu; fn_800A9D6C(c);
;
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x1Cu;
c->lr = 0x802D03F0u; fn_8029E080(c);
L_802D03F0:
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
extern "C" double ddCameraGekkoSeedForView(double);
static void fn_802D0404(CPU* c) {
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
c->r[4]=p32(RCMGetManager());
c->r[31] = c->r[3];
c->r[4] = LD32((c->r[4] + (uint32_t)56));
c->r[0] = LDS16((c->r[4] + (uint32_t)32));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_802D0464; }
c->lr = 0x802D0460u; fn_802CFE58(c);
goto L_802D0A60;
L_802D0464:
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
c->r[0] = LD8((c->r[31] + (uint32_t)58));
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((CRB(2))) { goto L_802D0A38; }
if ((!CRB(0))) { goto L_802D0498; }
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_802D04A8; }
if ((!CRB(0))) { goto L_802D04F4; }
goto L_802D0A38;
L_802D0498:
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((CRB(2))) { goto L_802D0730; }
if ((!CRB(0))) { goto L_802D0A38; }
goto L_802D0534;
L_802D04A8:
c->r[3] = LD16((c->r[31] + (uint32_t)60));
c->r[0] = c->r[3] + (uint32_t)1;
ST16((c->r[31] + (uint32_t)60), c->r[0]); 
c->r[3]=p32(GETJ2DManager());
c->lr = 0x802D04BCu; fn_801246F0(c);
c->cr[0] = CMPS((int32_t)c->r[3], 0);
if ((!CRB(2))) { goto L_802D04DC; }
c->r[0] = LD16((c->r[31] + (uint32_t)60));
c->cr[0] = CMPU(c->r[0], 0xAu);
if ((CRB(0))) { goto L_802D0A38; }
c->r[0] = 0x2u;
ST8((c->r[31] + (uint32_t)58), c->r[0]); 
goto L_802D0A38;
L_802D04DC:
c->r[0] = LD16((c->r[31] + (uint32_t)60));
c->cr[0] = CMPU(c->r[0], 0x3u);
if ((CRB(0))) { goto L_802D0A38; }
c->r[0] = 0x2u;
ST8((c->r[31] + (uint32_t)58), c->r[0]); 
goto L_802D0A38;
L_802D04F4:
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)548); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)552); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)556); STF32(ea, c->f[0].d); } 
c->r[3] = LD16((c->r[31] + (uint32_t)60));
c->r[0] = c->r[3] + (uint32_t)1;
ST16((c->r[31] + (uint32_t)60), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)60));
c->cr[0] = CMPU(c->r[0], 0x5u);
if ((CRB(0))) { goto L_802D0A38; }
c->r[0] = 0x4u;
ST8((c->r[31] + (uint32_t)58), c->r[0]); 
goto L_802D0A38;
L_802D0534:
c->r[4] = LD32(c->r[31]);
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[31] + (uint32_t)164); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)172); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802D0560u; fn_800AA4A0(c);
c->f[26].u = c->f[1].u;
c->r[3]=p32(GetKartCtrl());
c->f[1].d=c->ps1[1]=0x1.47ae140000000p-4;
c->r[4] = c->r[31] + (uint32_t)108;
c->r[5] = c->r[31] + (uint32_t)64;
c->r[6] = 0xC80u;
c->lr = 0x802D057Cu; fn_802A2764(c);
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)108); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v = (double)(float)(c->f[26].d * c->f[0].d); c->f[27].d = v; c->ps1[27] = v;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(ddExactFMA(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802D0608; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802D05CC; }
c->f[31].u = c->f[4].u;
goto L_802D05F0;
L_802D05CC:
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802D05F0:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802D0608:
c->r[4] = LD32(c->r[31]);
c->r[5] = 0x0u;
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = 0x4u;
{ uint32_t ea = (c->r[4] + (uint32_t)500); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[5];
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[27].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)500); STF32(ea, c->f[0].d); } 
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)504); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[27].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)504); STF32(ea, c->f[0].d); } 
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)508); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[27].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->r[4] = LD32(c->r[31]);
c->r[6] = c->r[4] + (uint32_t)548;
c->r[4] = LD32((c->r[4] + (uint32_t)100));
c->ctr = c->r[0];
L_802D0660:
c->cr[0] = CMPS((int32_t)c->r[5], 0);
{ uint32_t x = c->r[6], y = c->r[3], r = x + y; c->r[7] = r; }
if ((CRB(0))) { goto L_802D0688; }
c->cr[0] = CMPS((int32_t)c->r[5], 4);
if ((!CRB(0))) { goto L_802D0688; }
{ uint32_t ea = c->r[7]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t x = c->r[4], y = c->r[3], r = x + y; c->r[8] = r; }
{ uint32_t ea = (c->r[7] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[8]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[8] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_802D0688:
c->r[5] = c->r[5] + (uint32_t)1;
c->r[3] = c->r[3] + (uint32_t)12;
c->ctr--; if ((c->ctr != 0)) {  goto L_802D0660; }
c->r[5] = LD32(c->r[31]);
c->r[4] = c->r[1] + (uint32_t)8;
c->r[3] = LD32((c->r[5] + (uint32_t)100));
{ uint32_t ea = (c->r[5] + (uint32_t)432); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->lr = 0x802D06A8u; fn_802B075C(c);
c->r[3] = LD32(c->r[31]);
c->r[4] = c->r[31] + (uint32_t)112;
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = c->r[31] + (uint32_t)62;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[6] = 0x7D0u;
{ uint32_t ea = (c->r[3] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)492); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)496); STF32(ea, c->f[0].d); } 
c->r[3]=p32(GetKartCtrl());
c->lr = 0x802D06DCu; fn_802A2764(c);
{ uint32_t ea = (c->r[31] + (uint32_t)112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)432); STF32(ea, c->f[0].d); } 
c->r[4] = LD32(c->r[31]);
c->r[3] = LD32(c->r[4]);
c->r[0] = LD32((c->r[3] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802D0A38; }
{ uint32_t ea = (c->r[4] + (uint32_t)432); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.fff2e40000000p-1;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802D0A38; }
c->f[0].d=c->ps1[0]=0x1.47ae140000000p-7;
c->cr[0] = FCMP(c->f[27].d, c->f[0].d);
if ((!CRB(0))) { goto L_802D0A38; }
c->r[3] = 0x5u;
c->r[0] = 0x0u;
ST8((c->r[31] + (uint32_t)58), c->r[3]); 
ST16((c->r[31] + (uint32_t)60), c->r[0]); 
goto L_802D0A38;
L_802D0730:
c->r[3] = LD32(c->r[31]);
c->lr = 0x802D0738u; fn_802B6240(c);
c->r[5] = LD32(c->r[31]);
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->f[2].d=c->ps1[2]=0x1.920c4a0000000p+1;
c->r[4] = c->r[5] + (uint32_t)428;
{ uint32_t ea = (c->r[3] + (uint32_t)1256); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)384); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[1].d=c->ps1[1]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[3]=p32(GetKartCtrl());
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-5;
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[26].d = v; c->ps1[26] = v;  }
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[26].d + c->f[0].d); c->f[26].d = v; c->ps1[26] = v;  }
c->f[1].u = c->f[26].u;
c->lr = 0x802D0778u; fn_802A272C(c);
c->r[4] = LD32((c->r[31] + (uint32_t)4));
c->r[5] = LD32(c->r[31]);
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[4] + (uint32_t)1252); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[5] + (uint32_t)396;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-6;
c->lr = 0x802D0794u; fn_802A272C(c);
c->r[3] = LD32(c->r[31]);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)776); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)784); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802D07A8u; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[1].d = v; c->ps1[1] = v;  }
c->r[6] = LD32(c->r[31]);
c->f[0].d=c->ps1[0]=0x1.91eb860000000p+1;
c->r[5] = c->r[31] + (uint32_t)116;
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[6] + (uint32_t)500;
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)396); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)428); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802D07D0u; fn_802A2384(c);
c->r[4] = LD32(c->r[31]);
c->r[3] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[31] + (uint32_t)116); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)124); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802D07FCu; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[28].d, c->f[28].d, c->f[3].d)), v1 = (double)(float)(ddExactFMA(c->ps1[28], c->ps1[28], c->ps1[3])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802D0880; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802D0844; }
c->f[30].u = c->f[5].u;
goto L_802D0868;
L_802D0844:
{ double v = ddCameraGekkoSeedForView(c->f[5].d); c->f[4].d = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[5].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802D0868:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[30].d), v1 = (double)(float)(c->ps1[2] * c->f[30].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802D0880:
c->r[4] = LD32(c->r[31]);
;
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[0].d); } 
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)492); STF32(ea, c->f[0].d); } 
c->r[4] = LD32(c->r[31]);
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)496); STF32(ea, c->f[0].d); } 
c->r[4] = LD32(c->r[31]);
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[4] + (uint32_t)500); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)488); psq_load(c, ea, 1, 0, 0); }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)508); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)496); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ double v0 = (double)(float)(ddExactFMA(c->f[27].d, c->f[27].d, c->f[3].d)), v1 = (double)(float)(ddExactFMA(c->ps1[27], c->ps1[27], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802D0960; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802D0924; }
c->f[29].u = c->f[4].u;
goto L_802D0948;
L_802D0924:
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_802D0948:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802D0960:
c->r[5] = LD32(c->r[31]);
c->r[3] = 0x10000u;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[3] + (uint32_t)-32768;
{ uint32_t ea = (c->r[5] + (uint32_t)396); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)500); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d - c->f[1].d), v1 = (double)(float)(c->ps1[0] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)488); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)496); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = LD32(c->r[31]);
{ uint32_t ea = (c->r[5] + (uint32_t)496); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)492); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)512); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)516); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)520); STF32(ea, c->f[2].d); } 
c->r[6] = LD32((c->r[31] + (uint32_t)4));
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802D0A20; }
c->f[0].d=c->ps1[0]=0x1.47ae140000000p-7;
c->r[3] = LD32(c->r[31]);
{ double v = (double)(float)(c->f[26].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)428); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((CRB(2))) { goto L_802D0A20; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[6] + (uint32_t)1459));
c->lr = 0x802D0A10u; fn_802B1430(c);
c->f[0].d=c->ps1[0]=0x1.4000000000000p+2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802D0A38; }
L_802D0A20:
c->r[0] = 0x0u;
ST16((c->r[31] + (uint32_t)56), c->r[0]); 
c->r[3] = LD32(c->r[31]);
ST8((c->r[3] + (uint32_t)225), c->r[0]); 
c->r[3] = LD32(c->r[31]);
c->lr = 0x802D0A38u; fn_802B6B98(c);
L_802D0A38:
c->r[6] = LD32(c->r[31]);
c->r[5] = c->r[1] + (uint32_t)32;
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802D0A50u; fn_800A9D6C(c);
c->r[3] = LD32(c->r[31]);
c->r[4]=0;
c->r[5] = 0x1Bu;
c->lr = 0x802D0A60u; fn_8029E080(c);
L_802D0A60:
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
static void fn_802D0AA4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
;
ST32((c->r[1] + (uint32_t)100), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31]=0;
c->r[5]=p32(RCMGetManager());
c->r[4] = LD32((c->r[3] + (uint32_t)68));
c->r[3] = LD32((c->r[5] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)1244));
c->lr = 0x802D0AD4u; fn_8017E790(c);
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
c->r[3]=p32(RCMGetManager());
c->r[4] = LD32((c->r[30] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)68));
c->r[28] = LD32((c->r[3] + (uint32_t)1244));
c->r[3] = c->r[28];
c->lr = 0x802D0B18u; fn_8017E790(c);
c->r[29] = c->r[3];
c->r[3] = c->r[28];
c->r[0] = LDS16((c->r[29] + (uint32_t)60));
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802D0B2Cu; fn_8017E848(c);
c->r[0] = LDS16((c->r[29] + (uint32_t)60));
c->r[3] = c->r[28];
c->r[5] = 0x0u;
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802D0B40u; fn_8017E874(c);
c->r[6] = LD32(c->r[30]);
c->r[4] = 0x43300000u;
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = 0x0u;
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)56;
{ uint32_t ea = (c->r[6] + (uint32_t)488); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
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
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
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
c->lr = 0x802D0BD0u; fn_800A9D6C(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)484;
c->r[5] = 0x13u;
c->lr = 0x802D0BE0u; fn_8029E080(c);
goto L_802D0E90;
L_802D0BE4:
c->r[3]=p32(RCMGetManager());
c->r[4] = LD32((c->r[30] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)68));
c->r[28] = LD32((c->r[3] + (uint32_t)1244));
c->r[3] = c->r[28];
c->lr = 0x802D0BFCu; fn_8017E790(c);
c->r[0] = 0x0u;
c->r[29] = c->r[3];
ST16((c->r[30] + (uint32_t)60), c->r[0]); 
c->r[3] = c->r[28];
c->r[0] = LDS16((c->r[29] + (uint32_t)60));
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802D0C18u; fn_8017E848(c);
c->r[0] = LDS16((c->r[29] + (uint32_t)60));
c->r[3] = c->r[28];
c->r[5] = 0x0u;
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802D0C2Cu; fn_8017E874(c);
c->r[4] = LD32(c->r[30]);
c->r[0] = 0x43300000u;
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = c->r[1] + (uint32_t)44;
c->f[2].d=c->ps1[2]=0x0.0p+0;
{ uint32_t ea = (c->r[4] + (uint32_t)488); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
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
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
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
c->lr = 0x802D0CB4u; fn_800A9D6C(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)504;
c->r[5] = 0x14u;
c->lr = 0x802D0CC4u; fn_8029E080(c);
goto L_802D0E90;
L_802D0CC8:
c->r[3]=p32(RCMGetManager());
c->r[4] = LD32((c->r[30] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)1244));
c->lr = 0x802D0CDCu; fn_8017E790(c);
c->r[4] = 0x0u;
c->r[0] = 0x43300000u;
ST16((c->r[30] + (uint32_t)60), c->r[4]); 
c->r[5] = c->r[1] + (uint32_t)32;
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->r[4] = LD32(c->r[30]);
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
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
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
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
c->lr = 0x802D0D6Cu; fn_800A9D6C(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)524;
c->r[5] = 0x15u;
c->lr = 0x802D0D7Cu; fn_8029E080(c);
goto L_802D0E90;
L_802D0D80:
c->r[3]=p32(RCMGetManager());
c->r[4] = LD32((c->r[30] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)68));
c->r[28] = LD32((c->r[3] + (uint32_t)1244));
c->r[3] = c->r[28];
c->lr = 0x802D0D98u; fn_8017E790(c);
c->r[0] = 0x0u;
c->r[29] = c->r[3];
ST16((c->r[30] + (uint32_t)60), c->r[0]); 
c->r[3] = c->r[28];
c->r[0] = LDS16((c->r[29] + (uint32_t)60));
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802D0DB4u; fn_8017E848(c);
c->r[0] = LDS16((c->r[29] + (uint32_t)60));
c->r[3] = c->r[28];
c->r[5] = 0x0u;
c->r[4] = c->r[0] & 0xFFFFu;
c->lr = 0x802D0DC8u; fn_8017E874(c);
c->r[5] = LD32(c->r[30]);
c->r[0] = 0x43300000u;
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)20;
c->f[2].d=c->ps1[2]=0x0.0p+0;
{ uint32_t ea = (c->r[5] + (uint32_t)488); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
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
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)328); STF32(ea, c->f[0].d); } 
c->lr = 0x802D0E28u; fn_8017E7C4(c);
c->r[3] = LD32(c->r[30]);
c->r[5] = c->r[1] + (uint32_t)8;
c->f[2].d=c->ps1[2]=0x1.4000000000000p+3;
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)488); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)500); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)492); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)504); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[30]);
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)496); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[30]);
c->r[3] = c->r[6] + (uint32_t)128;
c->r[4] = c->r[6] + (uint32_t)488;
c->r[6] = c->r[6] + (uint32_t)500;
c->lr = 0x802D0E80u; fn_800A9D6C(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)548;
c->r[5] = 0x16u;
c->lr = 0x802D0E90u; fn_8029E080(c);
L_802D0E90:
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
c->r[0] = LD32((c->r[1] + (uint32_t)100));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)96;
RET();
}
static void fn_802D0EA4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31]=0;
c->r[5]=p32(RCMGetManager());
c->r[4] = LD32((c->r[3] + (uint32_t)68));
c->r[3] = LD32((c->r[5] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)1244));
c->lr = 0x802D0ED4u; fn_8017E790(c);
c->r[0] = LD16((c->r[30] + (uint32_t)56));
c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802D0EEC; }
c->r[3] = c->r[30];
c->lr = 0x802D0EE8u; fn_802D0404(c);
goto L_802D0F84;
L_802D0EEC:
c->r[0] = LD16((c->r[3] + (uint32_t)48));
c->cr[0] = CMPS((int32_t)c->r[0], 4);
if ((CRB(2))) { goto L_802D0F18; }
if ((!CRB(0))) { goto L_802D0F08; }
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_802D0F6C; }
goto L_802D0F84;
L_802D0F08:
c->cr[0] = CMPS((int32_t)c->r[0], 6);
if ((CRB(2))) { goto L_802D0F50; }
if ((!CRB(0))) { goto L_802D0F84; }
goto L_802D0F34;
L_802D0F18:
c->r[3] = c->r[30];
c->lr = 0x802D0F20u; fn_802CE8E8(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)572;
c->r[5] = 0x17u;
c->lr = 0x802D0F30u; fn_8029E080(c);
goto L_802D0F84;
L_802D0F34:
c->r[3] = c->r[30];
c->lr = 0x802D0F3Cu; fn_802CEC2C(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)592;
c->r[5] = 0x18u;
c->lr = 0x802D0F4Cu; fn_8029E080(c);
goto L_802D0F84;
L_802D0F50:
c->r[3] = c->r[30];
c->lr = 0x802D0F58u; fn_802CF098(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)608;
c->r[5] = 0x19u;
c->lr = 0x802D0F68u; fn_8029E080(c);
goto L_802D0F84;
L_802D0F6C:
c->r[3] = c->r[30];
c->lr = 0x802D0F74u; fn_802CF3C4(c);
c->r[3] = LD32(c->r[30]);
c->r[4] = c->r[31] + (uint32_t)628;
c->r[5] = 0x1Au;
c->lr = 0x802D0F84u; fn_8029E080(c);
L_802D0F84:
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802D0F98(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->r[4] = 0x0u;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[0] = 0x1u;
c->r[5] = LD16((c->r[3] + (uint32_t)56));
c->r[5] = c->r[5] | 0x4u;
ST16((c->r[3] + (uint32_t)56), c->r[5]); 
ST16((c->r[3] + (uint32_t)60), c->r[4]); 
ST8((c->r[3] + (uint32_t)58), c->r[0]); 
c->r[4] = LD32(c->r[3]);
c->r[0] = LD8((c->r[4] + (uint32_t)227));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802D0FE0; }
c->r[4] = LD32((c->r[4] + (uint32_t)4));
c->r[0] = LD32((c->r[4] + (uint32_t)548));
c->r[0] = c->r[0] | 0x2u;
ST32((c->r[4] + (uint32_t)548), c->r[0]); 
L_802D0FE0:
c->lr = 0x802D0FE4u; fn_802D0044(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802D0FF4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[5]=p32(RCMGetManager());
c->r[4] = LD32((c->r[3] + (uint32_t)68));
c->r[3] = LD32((c->r[5] + (uint32_t)68));
c->r[3] = LD32((c->r[3] + (uint32_t)1244));
c->lr = 0x802D101Cu; fn_8017E790(c);
c->r[0] = LDS16((c->r[3] + (uint32_t)66));
ST32((c->r[31] + (uint32_t)68), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)68));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(0))) { goto L_802D103C; }
c->r[3] = c->r[31];
c->lr = 0x802D1038u; fn_802D0AA4(c);
goto L_802D1064;
L_802D103C:
c->r[0] = LD16((c->r[31] + (uint32_t)56));
c->r[0] = c->r[0] & 0xCu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802D1050; }
c->r[3]=p32(GETJ2DManager());
c->lr = 0x802D1050u; fn_801246C0(c);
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
RET();
}
static void fn_802D1170(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[0] = c->r[4] & 0xFFu; SET_CR0(c->r[0]);
c->r[4] = 0x1u;
ST16((c->r[3] + (uint32_t)56), c->r[4]); 
if ((CRB(2))) { goto L_802D1194; }
c->lr = 0x802D1190u; fn_802D0F98(c);
goto L_802D1198;
L_802D1194:
c->lr = 0x802D1198u; fn_802D0AA4(c);
L_802D1198:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802D11A8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->lr = 0x802D11B8u; fn_802D0EA4(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802A2764(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = 0x43300000u;
c->r[7] = c->r[6] & 0xFFFFu;
c->f[4].d=0x1.0000000000000p+52;
c->r[3] = LD16(c->r[5]);
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[1].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)20), c->r[7]); 
{ double v = (double)(float)(c->f[1].d - c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
ST32((c->r[1] + (uint32_t)16), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
c->r[3] = LD16(c->r[5]);
c->r[0] = c->r[3] + (uint32_t)1;
ST16(c->r[5], c->r[0]); 
c->r[0] = LD16(c->r[5]);
c->cr[0] = CMPU(c->r[0], c->r[7]);
if ((CRB(0))) { goto L_802A27C8; }
ST16(c->r[5], c->r[6]); 
L_802A27C8:
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_802B075C(CPU* c) {
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = 0x4u;
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[2].d=c->ps1[2]=0x1.8000000000000p+1;
{ double v = (double)(float)(c->f[5].d * c->f[1].d); c->f[7].d = v; c->ps1[7] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[5].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[7] = c->r[1] + (uint32_t)8;
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->r[5] = 0x0u;
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[3].d); c->f[5].d = v; c->ps1[5] = v;  }
c->r[6] = 0x0u;
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[4].d = v; c->ps1[4] = v;  }
c->ctr = c->r[0];
L_802B07A0:
{ uint32_t x = c->r[3], y = c->r[6], r = x + y; c->r[0] = r; }
c->r[6] = c->r[6] + (uint32_t)12;
ST32((c->r[7] + c->r[5]), c->r[0]); 
c->r[5] = c->r[5] + (uint32_t)4;
c->ctr--; if ((c->ctr != 0)) {  goto L_802B07A0; }
c->r[5] = LD32((c->r[1] + (uint32_t)12));
c->r[3] = LD32((c->r[1] + (uint32_t)8));
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[6] = LD32((c->r[1] + (uint32_t)16));
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[7] = LD32((c->r[1] + (uint32_t)20));
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[5].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[7]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[6].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[7].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[7] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[5].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[6].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[7].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[7] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[5].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[6].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[7].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_802B6B98(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-288); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)292), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)272); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)256); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_store(c, ea, 30, 0, 0); } 
ST32((c->r[1] + (uint32_t)252), c->r[31]); 
c->r[31] = c->r[3];
c->r[4] = 0x2u;
c->r[3] = c->r[31] + (uint32_t)108;
c->r[5] = c->r[31] + (uint32_t)488;
c->lr = 0x802B6BCCu; fn_80189DB8(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)128); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); STF32(ea, c->f[1].d); } 
c->r[0] = LD8((c->r[31] + (uint32_t)228));
c->cr[0] = CMPU(c->r[0], 0x7u);
if ((CRB(2))) { goto L_802B6D44; }
c->r[5] = LD32(c->r[31]);
c->r[4] = 0x0u;
c->r[0] = 0x1u;
c->r[6] = LD32((c->r[5] + (uint32_t)1396));
c->r[7] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[6] & c->r[0];
c->r[3] = c->r[7] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B6C6C; }
c->r[3] = LD32((c->r[5] + (uint32_t)184));
c->r[0] = LD16((c->r[3] + (uint32_t)12));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_802B6C6C; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)227));
c->lr = 0x802B6C34u; fn_802B1430(c);
c->f[0].d=c->ps1[0]=0x1.4000000000000p+2;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802B6C60; }
c->f[1].d=c->ps1[1]=0x1.4ccccc0000000p+0;
c->r[4] = c->r[31] + (uint32_t)328;
{ uint32_t ea = (c->r[31] + (uint32_t)444); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d=c->ps1[2]=0x1.3333340000000p-2;
c->lr = 0x802B6C60u; fn_802A272C(c);
L_802B6C60:
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)332); STF32(ea, c->f[0].d); } 
goto L_802B6D44;
L_802B6C6C:
c->r[3] = 0x210A0000u;
c->r[0] = 0x400u;
c->r[3] = c->r[3] + (uint32_t)16384;
c->r[4] = 0x0u;
c->r[3] = c->r[7] & c->r[3];
c->r[0] = c->r[6] & c->r[0];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B6CBC; }
c->f[1].d=c->ps1[1]=0x1.3333340000000p+0;
c->r[4] = c->r[31] + (uint32_t)328;
{ uint32_t ea = (c->r[31] + (uint32_t)444); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d=c->ps1[2]=0x1.51eb860000000p-2;
c->lr = 0x802B6CB0u; fn_802A272C(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)332); STF32(ea, c->f[0].d); } 
goto L_802B6D44;
L_802B6CBC:
c->r[3] = 0x10000u;
c->r[0] = c->r[6] & c->r[4];
c->r[3] = c->r[7] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B6D1C; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)227));
c->lr = 0x802B6CE4u; fn_802B1430(c);
c->f[0].d=c->ps1[0]=0x1.4000000000000p+3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802B6D10; }
c->f[1].d=c->ps1[1]=0x1.4ccccc0000000p+0;
c->r[4] = c->r[31] + (uint32_t)328;
{ uint32_t ea = (c->r[31] + (uint32_t)444); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-2;
c->lr = 0x802B6D10u; fn_802A272C(c);
L_802B6D10:
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)332); STF32(ea, c->f[0].d); } 
goto L_802B6D44;
L_802B6D1C:
c->f[1].d=c->ps1[1]=0x1.99999a0000000p-5;
c->r[4] = c->r[31] + (uint32_t)332;
c->r[3]=p32(GetKartCtrl());
c->f[2].u = c->f[1].u;
c->lr = 0x802B6D30u; fn_802A272C(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)328;
{ uint32_t ea = (c->r[31] + (uint32_t)444); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)332); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802B6D44u; fn_802A272C(c);
L_802B6D44:
c->r[5] = LD32(c->r[31]);
{ uint32_t ea = (c->r[31] + (uint32_t)380); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)852); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)856); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)848); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)364); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)348); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[3].d); } 
c->r[3] = LD32((c->r[5] + (uint32_t)180));
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[5].d); } 
c->r[0] = LD8((c->r[3] + (uint32_t)117));
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 3, 1, 0); }
c->cr[0] = CMPU(c->r[0], 0x4u);
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 0, 0, 0); } 
if ((!CRB(2))) { goto L_802B6DDC; }
c->r[0] = LD32((c->r[5] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[3] = 0x400000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B6DDC; }
goto L_802B6DF0;
L_802B6DDC:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)504;
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d=c->ps1[2]=0x1.c7ae140000000p-1;
c->lr = 0x802B6DF0u; fn_802A272C(c);
L_802B6DF0:
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)500); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->r[6] = LD32(c->r[31]);
c->r[3] = LD32((c->r[6] + (uint32_t)180));
c->r[0] = LD8((c->r[3] + (uint32_t)117));
c->cr[0] = CMPU(c->r[0], 0x4u);
if ((!CRB(2))) { goto L_802B6E3C; }
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[3] = 0x400000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B6FA4; }
L_802B6E3C:
c->r[5] = LD32((c->r[6] + (uint32_t)1396));
c->r[0] = 0x8u;
c->r[7] = LD32((c->r[6] + (uint32_t)1392));
c->r[3] = 0x800000u;
c->r[0] = c->r[5] & c->r[0];
c->r[4] = 0x0u;
c->r[3] = c->r[7] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B6EE0; }
c->r[3] = LD32((c->r[6] + (uint32_t)188));
c->r[0] = LD8((c->r[3] + (uint32_t)20));
c->r[0] = c->r[0] & 0x3u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B6EE0; }
c->r[0] = 0x800u;
c->r[3] = c->r[7] & c->r[4];
c->r[0] = c->r[5] & c->r[0];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B6EC0; }
{ uint32_t ea = (c->r[6] + (uint32_t)776); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)784); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802B6EA0u; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)440); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)348); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)464); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)348); STF32(ea, c->f[0].d); } 
L_802B6EC0:
c->r[0] = 0x0u;
ST8((c->r[31] + (uint32_t)230), c->r[0]); 
c->r[0] = LD8((c->r[31] + (uint32_t)230));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802B6EE8; }
c->r[0] = 0x2u;
ST8((c->r[31] + (uint32_t)230), c->r[0]); 
goto L_802B6EE8;
L_802B6EE0:
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)230), c->r[0]); 
L_802B6EE8:
c->r[0] = LD8((c->r[31] + (uint32_t)230));
c->cr[0] = CMPU(c->r[0], 0x2u);
if ((!CRB(2))) { goto L_802B6FA4; }
{ uint32_t ea = (c->r[31] + (uint32_t)500); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)512); psq_load(c, ea, 0, 0, 0); }
c->r[3]=p32(GetKartCtrl());
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)520); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802B6F34u; fn_802A2270(c);
c->f[2].u = c->f[30].u;
c->lr = 0x802B6F3Cu; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[2].d = v; c->ps1[2] = v;  }
c->f[1].d=c->ps1[1]=0x1.920c4a0000000p+1;
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
c->r[3] = c->r[1] + (uint32_t)44;
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)452); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)428); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)388); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)420); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)452); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)452); STF32(ea, c->f[0].d); } 
c->lr = 0x802B6F7Cu; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)456); STF32(ea, c->f[1].d); } 
c->r[0] = 0x0u;
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[31] + (uint32_t)448); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)1252); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)456); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)456); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)230), c->r[0]); 
L_802B6FA4:
c->r[3] = c->r[31];
c->lr = 0x802B6FACu; fn_802B6324(c);
c->r[6] = LD32(c->r[31]);
c->f[30].u = c->f[1].u;
{ uint32_t ea = (c->r[31] + (uint32_t)448); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)1252); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = LD32((c->r[6] + (uint32_t)188));
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)456); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = LD8((c->r[3] + (uint32_t)20));
c->r[0] = c->r[0] & 0x3u; SET_CR0(c->r[0]);
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
if ((CRB(2))) { goto L_802B6FF4; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+1;
c->r[4] = c->r[31] + (uint32_t)396;
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d=c->ps1[2]=0x1.cccccc0000000p-2;
c->lr = 0x802B6FF0u; fn_802A272C(c);
goto L_802B70EC;
L_802B6FF4:
c->r[7] = LD32((c->r[6] + (uint32_t)180));
c->r[0] = LD8((c->r[7] + (uint32_t)117));
c->cr[0] = CMPU(c->r[0], 0x4u);
if ((!CRB(2))) { goto L_802B7048; }
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[3] = 0x400000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B7048; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+1;
c->r[4] = c->r[31] + (uint32_t)396;
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-4;
c->lr = 0x802B7044u; fn_802A272C(c);
goto L_802B70EC;
L_802B7048:
c->r[0] = LD8((c->r[7] + (uint32_t)117));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802B7098; }
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[3] = 0x400000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B7098; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+1;
c->r[4] = c->r[31] + (uint32_t)396;
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d=c->ps1[2]=0x1.0624de0000000p-7;
c->lr = 0x802B7094u; fn_802A272C(c);
goto L_802B70EC;
L_802B7098:
c->r[3] = LD32((c->r[6] + (uint32_t)1396));
c->r[0] = 0x800u;
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[4] = 0x0u;
c->r[0] = c->r[3] & c->r[0];
c->r[3] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B70DC; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+1;
c->r[4] = c->r[31] + (uint32_t)396;
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d=c->ps1[2]=0x1.cccccc0000000p-2;
c->lr = 0x802B70D8u; fn_802A272C(c);
goto L_802B70EC;
L_802B70DC:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)396;
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-4;
c->lr = 0x802B70ECu; fn_802A272C(c);
L_802B70EC:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)456;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-5;
c->lr = 0x802B7100u; fn_802A272C(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->f[1].u = c->f[30].u;
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)104;
{ uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)108); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); STF32(ea, c->f[0].d); } 
c->lr = 0x802B7120u; fn_802B6874(c);
c->r[0] = LD16((c->r[31] + (uint32_t)232));
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); STF32(ea, c->f[0].d); } 
if ((CRB(2))) { goto L_802B7218; }
{ uint32_t ea = (c->r[31] + (uint32_t)400); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.0bf24e0000000p+0;
c->f[0].d=c->ps1[0]=0x1.9000000000000p+6;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)400); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)400); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802B7168; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)400); STF32(ea, c->f[0].d); } 
L_802B7168:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)404;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-5;
c->lr = 0x802B717Cu; fn_802A272C(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)404); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(2))) { goto L_802B7198; }
c->r[0] = LD16((c->r[31] + (uint32_t)232));
c->r[0] = c->r[0] & 0xFFFEu;
ST16((c->r[31] + (uint32_t)232), c->r[0]); 
L_802B7198:
c->f[2].d=c->ps1[2]=0x1.6800000000000p+7;
;
{ uint32_t ea = (c->r[31] + (uint32_t)400); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3]=p32(&JMath::sincosTable_);
c->f[0].d=c->ps1[0]=0x1.920c4a0000000p+1;
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[6].d=c->ps1[6]=0x1.0000000000000p+14;
c->f[4].d=c->ps1[4]=0x1.6800000000000p+6;
{ uint32_t ea = (c->r[31] + (uint32_t)404); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)504); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)92); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)100); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[3].d=c->ps1[3]=0x1.3333340000000p-2;
{ double v = (double)(float)(c->f[6].d * c->f[5].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[5].d / c->f[4].d); c->f[4].d = v; c->ps1[4] = v;  }
c->f[4].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[4].d);
{ uint32_t ea = (c->r[1] + (uint32_t)240); ST64(ea, c->f[4].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)244));
c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
{ uint32_t ea = (c->r[3] + c->r[0]); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(c->f[7].d * c->f[4].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[5].d); c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)504); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)500); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)500); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)508); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)508); STF32(ea, c->f[0].d); } 
L_802B7218:
{ uint32_t ea = (c->r[31] + (uint32_t)524); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)140;
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[1] + (uint32_t)116); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)528); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)120); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)532); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)124); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)512); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)524); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)516); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)528); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)520); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)532); STF32(ea, c->f[0].d); } 
c->lr = 0x802B7254u; fn_8017EA48(c);
c->r[3] = LD32(c->r[31]);
c->r[3] = c->r[3] + (uint32_t)44;
c->r[0] = LD32((c->r[3] + (uint32_t)76));
c->cr[0] = CMPS((int32_t)c->r[0], 15);
if ((!CRB(2))) { goto L_802B729C; }
c->lr = 0x802B726Cu; fn_8018048C(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B729C; }
c->r[3] = LD32(c->r[31]);
c->r[3] = c->r[3] + (uint32_t)44;
c->lr = 0x802B7284u; fn_8018048C(c);
c->r[3] = LD32(c->r[31]);
c->f[0].d=c->ps1[0]=-0x1.4a00000000000p+7;
{ uint32_t ea = (c->r[3] + (uint32_t)348); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(0))) { goto L_802B7448; }
L_802B729C:
c->r[5] = LD32(c->r[31]);
c->r[3] = 0x400000u;
c->r[4] = 0x0u;
c->r[6] = LD32((c->r[5] + (uint32_t)1396));
c->r[7] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[6] & c->r[4];
c->r[3] = c->r[7] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B72D8; }
c->r[3] = LD32((c->r[5] + (uint32_t)180));
c->r[0] = LD8((c->r[3] + (uint32_t)117));
c->cr[0] = CMPU(c->r[0], 0x5u);
if ((CRB(2))) { goto L_802B7448; }
L_802B72D8:
c->r[4] = 0x0u;
c->r[0] = 0x81u;
c->r[3] = c->r[7] & c->r[4];
c->r[0] = c->r[6] & c->r[0];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B73BC; }
{ uint32_t ea = (c->r[31] + (uint32_t)512); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)140;
c->r[4] = c->r[31] + (uint32_t)512;
c->r[5] = c->r[1] + (uint32_t)116;
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)516); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)520); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->r[0] = LD16((c->r[31] + (uint32_t)232));
c->r[0] = c->r[0] & 0xFFFFFFFBu;
ST16((c->r[31] + (uint32_t)232), c->r[0]); 
c->lr = 0x802B732Cu; fn_8017EB5C(c);
c->r[0] = LD32((c->r[1] + (uint32_t)216));
c->cr[0] = CMPS((int32_t)c->r[0], 10);
if ((CRB(2))) { goto L_802B7448; }
c->r[3] = c->r[1] + (uint32_t)140;
c->lr = 0x802B7340u; fn_80180394(c);
c->r[0] = c->r[3] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x4u);
if ((!CRB(2))) { goto L_802B7370; }
c->r[0] = LD16((c->r[31] + (uint32_t)232));
c->r[4] = c->r[31] + (uint32_t)420;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = c->r[0] & 0xFFFFFFFDu;
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-4;
ST16((c->r[31] + (uint32_t)232), c->r[0]); 
c->r[3]=p32(GetKartCtrl());
c->lr = 0x802B736Cu; fn_802A272C(c);
goto L_802B7448;
L_802B7370:
c->r[3] = LD32((c->r[1] + (uint32_t)216));
c->cr[0] = CMPS((int32_t)c->r[3], 2);
if ((CRB(2))) { goto L_802B73BC; }
c->r[0] = LD32((c->r[1] + (uint32_t)176));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802B73BC; }
c->cr[0] = CMPS((int32_t)c->r[3], 18);
if ((CRB(2))) { goto L_802B73BC; }
c->cr[0] = CMPS((int32_t)c->r[3], 17);
if ((!CRB(2))) { goto L_802B73AC; }
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)140;
c->lr = 0x802B73A8u; fn_802B5628(c);
goto L_802B73BC;
L_802B73AC:
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)140;
c->lr = 0x802B73BCu; fn_802B5B68(c);
L_802B73BC:
c->r[0] = LD32((c->r[31] + (uint32_t)120));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_802B7448; }
c->r[3] = c->r[31] + (uint32_t)108;
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x802B73D4u; fn_80189F0C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ uint32_t ea = (c->r[31] + (uint32_t)516); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[2].d=c->ps1[2]=0x0.0p+0;
{ double v = (double)(float)(c->f[3].d - c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
c->cr[0] = FCMP(c->f[31].d, c->f[2].d);
if ((!CRB(1))) { goto L_802B7448; }
c->f[0].d=c->ps1[0]=-0x1.0000000000000p+0;
c->f[1].d=c->ps1[1]=0x1.3333340000000p-2;
c->r[0] = LD16((c->r[31] + (uint32_t)232));
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d * c->f[31].d); c->f[31].d = v; c->ps1[31] = v;  }
c->r[0] = c->r[0] | 0x4u;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
ST16((c->r[31] + (uint32_t)232), c->r[0]); 
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)512); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 0, 0); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)512); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)520); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)520); psq_store(c, ea, 0, 1, 0); } 
L_802B7448:
c->r[3] = c->r[31] + (uint32_t)128;
c->r[4] = c->r[31] + (uint32_t)488;
c->r[5] = c->r[1] + (uint32_t)128;
c->r[6] = c->r[31] + (uint32_t)500;
c->lr = 0x802B745Cu; fn_800A9D6C(c);
c->r[3] = c->r[31];
c->r[4]=0;
c->r[5] = 0x0u;
c->lr = 0x802B746Cu; fn_8029E080(c);
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)272); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)256); c->f[30].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)292));
c->r[31] = LD32((c->r[1] + (uint32_t)252));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)288;
RET();
}
static void fn_802B60A0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[1].d=c->ps1[1]=0x0.0p+0;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.91eb860000000p+1;
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[31] = c->r[3];
{ uint32_t ea = (c->r[3] + (uint32_t)388); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)420); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)356); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)440); STF32(ea, c->f[0].d); } 
c->lr = 0x802B60D0u; fn_802B3508(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[0] = 0x0u;
c->f[3].d=c->ps1[3]=0x1.920c4a0000000p+1;
{ uint32_t ea = (c->r[31] + (uint32_t)448); STF32(ea, c->f[0].d); } 
c->f[2].d=c->ps1[2]=0x1.6800000000000p+7;
ST8((c->r[31] + (uint32_t)230), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)452); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)456); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)416); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[31] + (uint32_t)380); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)852); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)848); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d + c->f[0].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)348); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)856); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)364); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[5].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[7].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[4].d - c->f[1].d), v1 = (double)(float)(c->ps1[4] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[5].d), v1 = (double)(float)(c->ps1[1] - c->ps1[5]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)500); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)508); psq_store(c, ea, 0, 1, 0); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)1256); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[0].d / c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)428); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)384); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)428); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[0].d / c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)428); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)1252); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)396); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)776); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)784); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802B6198u; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)440); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[6] = LD32(c->r[31]);
c->r[4] = c->r[31] + (uint32_t)500;
c->r[3]=p32(GetKartCtrl());
c->r[5] = c->r[31] + (uint32_t)512;
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[6] + (uint32_t)1252); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)428); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802B61C0u; fn_802A2384(c);
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[3] = c->r[31] + (uint32_t)128;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[4] = c->r[31] + (uint32_t)488;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); } 
c->r[5] = c->r[1] + (uint32_t)20;
c->r[6] = c->r[31] + (uint32_t)500;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)512); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)516); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)492); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)520); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)496); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)512); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)524); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)516); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)528); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)520); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)532); STF32(ea, c->f[0].d); } 
c->lr = 0x802B6218u; fn_800A9D6C(c);
c->r[3] = c->r[31];
c->lr = 0x802B6220u; fn_802B7490(c);
c->r[0] = LD16((c->r[31] + (uint32_t)232));
c->r[0] = c->r[0] & 0xFFFFFFDFu;
ST16((c->r[31] + (uint32_t)232), c->r[0]); 
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_802B6240(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[31] = c->r[3];
c->r[5] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)380); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)852); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)856); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)364); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)848); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)348); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)332); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[3].d); } 
c->r[3] = LD32((c->r[5] + (uint32_t)180));
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[5].d); } 
c->r[0] = LD8((c->r[3] + (uint32_t)117));
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 3, 1, 0); }
c->cr[0] = CMPU(c->r[0], 0x4u);
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 0, 0); } 
if ((!CRB(2))) { goto L_802B62EC; }
c->r[0] = LD32((c->r[5] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[3] = 0x400000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B62EC; }
goto L_802B6300;
L_802B62EC:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)504;
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d=c->ps1[2]=0x1.c7ae140000000p-1;
c->lr = 0x802B6300u; fn_802A272C(c);
L_802B6300:
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)500); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)508); STF32(ea, c->f[0].d); } 
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_802B6324(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[2].d=c->ps1[2]=0x1.920c4a0000000p+1;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[6] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)384); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)1256); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[3] = LD32((c->r[6] + (uint32_t)180));
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[1].d=c->ps1[1]=0x1.6800000000000p+7;
c->r[0] = LD8((c->r[3] + (uint32_t)117));
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = CMPU(c->r[0], 0x4u);
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
if ((!CRB(2))) { goto L_802B63B0; }
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[4] = 0x0u;
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[3] = 0x400000u;
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B63B0; }
{ uint32_t ea = (c->r[31] + (uint32_t)428); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)388); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)452); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
goto L_802B6860;
L_802B63B0:
c->r[3] = LD32((c->r[6] + (uint32_t)1396));
c->r[0] = 0x81u;
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[4] = 0x0u;
c->r[0] = c->r[3] & c->r[0];
c->r[3] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B641C; }
c->r[3] = c->r[6] + (uint32_t)44;
c->lr = 0x802B63E0u; fn_80180394(c);
c->r[0] = c->r[3] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x3u);
if ((!CRB(2))) { goto L_802B6404; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)428;
c->f[1].d=c->ps1[1]=-0x1.0bf24e0000000p+0;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-6;
c->lr = 0x802B6400u; fn_802A272C(c);
goto L_802B642C;
L_802B6404:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)428;
c->f[1].d=c->ps1[1]=-0x1.acb6e20000000p-4;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-6;
c->lr = 0x802B6418u; fn_802A272C(c);
goto L_802B642C;
L_802B641C:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)428;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802B642Cu; fn_802A272C(c);
L_802B642C:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)452;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-5;
c->lr = 0x802B6440u; fn_802A272C(c);
c->r[5] = LD32(c->r[31]);
c->r[3] = 0x400000u;
c->r[4] = 0x0u;
c->r[6] = LD32((c->r[5] + (uint32_t)1396));
c->r[7] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[6] & c->r[4];
c->r[3] = c->r[7] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B6478; }
c->r[0] = LD32((c->r[5] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802B64B4; }
L_802B6478:
c->r[0] = 0x40u;
c->r[4] = 0x0u;
c->r[3] = c->r[7] & c->r[0];
c->r[0] = c->r[6] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B64E4; }
c->r[0] = 0x1u;
c->r[3] = c->r[7] & c->r[4];
c->r[0] = c->r[6] & c->r[0];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B64E4; }
L_802B64B4:
c->f[1].d=c->ps1[1]=0x1.6542e60000000p-2;
c->r[4] = c->r[31] + (uint32_t)388;
{ uint32_t ea = (c->r[31] + (uint32_t)420); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d=c->ps1[2]=0x1.eb851e0000000p-6;
c->lr = 0x802B64D0u; fn_802A272C(c);
c->f[1].d=c->ps1[1]=0x1.99999a0000000p-3;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)416); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)424); STF32(ea, c->f[0].d); } 
goto L_802B67E8;
L_802B64E4:
c->r[0] = 0x100000u;
c->r[4] = 0x1u;
c->r[3] = c->r[7] & c->r[0];
c->r[0] = 0x0u;
c->r[4] = c->r[6] & c->r[4];
c->r[3] = c->r[3] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B6540; }
c->r[3] = c->r[5] + (uint32_t)44;
c->lr = 0x802B6510u; fn_80180394(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B6540; }
c->r[3] = LD32(c->r[31]);
c->f[0].d=c->ps1[0]=0x1.fae1480000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)816); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(1))) { goto L_802B6540; }
c->r[3] = c->r[3] + (uint32_t)44;
c->lr = 0x802B6534u; fn_80180394(c);
c->r[0] = c->r[3] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x4u);
if ((!CRB(2))) { goto L_802B65B8; }
L_802B6540:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)416;
c->f[1].d=c->ps1[1]=0x1.99999a0000000p-3;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802B6554u; fn_802A272C(c);
c->r[5] = LD32(c->r[31]);
c->r[4] = 0x0u;
c->r[0] = 0x1u;
c->r[3] = LD32((c->r[5] + (uint32_t)1396));
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[3] & c->r[0];
c->r[3] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B6598; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)388;
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)416); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802B6594u; fn_802A272C(c);
goto L_802B65AC;
L_802B6598:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)388;
{ uint32_t ea = (c->r[31] + (uint32_t)420); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)416); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->lr = 0x802B65ACu; fn_802A272C(c);
L_802B65AC:
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)424); STF32(ea, c->f[0].d); } 
goto L_802B67E8;
L_802B65B8:
c->r[3] = LD32(c->r[31]);
c->r[3] = c->r[3] + (uint32_t)44;
c->lr = 0x802B65C4u; fn_80180394(c);
c->r[0] = c->r[3] & 0xFFu;
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_802B6668; }
if ((!CRB(0))) { goto L_802B65E0; }
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((!CRB(0))) { goto L_802B65EC; }
goto L_802B6770;
L_802B65E0:
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((CRB(2))) { goto L_802B66E4; }
goto L_802B6770;
L_802B65EC:
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)416); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)1124); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[3].u = c->f[2].u;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B660C; }
c->f[3].u = c->f[2].u ^ 0x8000000000000000ull;
L_802B660C:
c->f[1].d=c->ps1[1]=0x1.6542e60000000p-3;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B6624; }
c->f[3].u = c->f[0].u;
L_802B6624:
c->f[0].d=c->ps1[0]=0x1.99999a0000000p-4;
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B6634; }
c->f[3].d=c->ps1[3]=0x0.0p+0;
L_802B6634:
c->f[1].d=c->ps1[1]=0x1.6666660000000p-1;
c->f[0].u = c->f[2].u ^ 0x8000000000000000ull;
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-6;
c->r[4] = c->r[31] + (uint32_t)388;
{ double v = (double)(float)(c->f[1].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)424); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)424); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)420); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802B6664u; fn_802A272C(c);
goto L_802B67E8;
L_802B6668:
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)416); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)1124); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[3].u = c->f[2].u;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B6688; }
c->f[3].u = c->f[2].u ^ 0x8000000000000000ull;
L_802B6688:
c->f[1].d=c->ps1[1]=0x1.65431c0000000p-4;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B66A0; }
c->f[3].u = c->f[0].u;
L_802B66A0:
c->f[0].d=c->ps1[0]=0x1.99999a0000000p-4;
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B66B0; }
c->f[3].d=c->ps1[3]=0x0.0p+0;
L_802B66B0:
c->f[0].u = c->f[2].u ^ 0x8000000000000000ull;
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-5;
c->r[4] = c->r[31] + (uint32_t)388;
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)424); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)424); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)420); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)428); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802B66E0u; fn_802A272C(c);
goto L_802B67E8;
L_802B66E4:
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)416); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)1124); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B6708; }
c->f[0].d=c->ps1[0]=0x1.5c549c0000000p-1;
{ uint32_t ea = (c->r[31] + (uint32_t)424); STF32(ea, c->f[0].d); } 
goto L_802B6750;
L_802B6708:
c->f[3].u = c->f[2].u;
if ((!CRB(0))) { goto L_802B6714; }
c->f[3].u = c->f[2].u ^ 0x8000000000000000ull;
L_802B6714:
c->f[1].d=c->ps1[1]=0x1.6542e60000000p-3;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B672C; }
c->f[3].u = c->f[0].u;
L_802B672C:
c->f[0].d=c->ps1[0]=0x1.99999a0000000p-4;
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B673C; }
c->f[3].d=c->ps1[3]=0x0.0p+0;
L_802B673C:
c->f[1].d=c->ps1[1]=0x1.6666660000000p-1;
c->f[0].u = c->f[2].u ^ 0x8000000000000000ull;
{ double v = (double)(float)(c->f[1].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)424); STF32(ea, c->f[0].d); } 
L_802B6750:
{ uint32_t ea = (c->r[31] + (uint32_t)424); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[31] + (uint32_t)388;
{ uint32_t ea = (c->r[31] + (uint32_t)420); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-6;
c->lr = 0x802B676Cu; fn_802A272C(c);
goto L_802B67E8;
L_802B6770:
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)416); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[31]);
{ uint32_t ea = (c->r[3] + (uint32_t)1124); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[3].u = c->f[2].u;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B6790; }
c->f[3].u = c->f[2].u ^ 0x8000000000000000ull;
L_802B6790:
c->f[1].d=c->ps1[1]=0x1.6542e60000000p-3;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B67A8; }
c->f[3].u = c->f[0].u;
L_802B67A8:
c->f[0].d=c->ps1[0]=0x1.99999a0000000p-4;
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B67B8; }
c->f[3].d=c->ps1[3]=0x0.0p+0;
L_802B67B8:
c->f[1].d=c->ps1[1]=0x1.6666660000000p-1;
c->f[0].u = c->f[2].u ^ 0x8000000000000000ull;
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-4;
c->r[4] = c->r[31] + (uint32_t)388;
{ double v = (double)(float)(c->f[1].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)424); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)424); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)420); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3]=p32(GetKartCtrl());
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802B67E8u; fn_802A272C(c);
L_802B67E8:
{ uint32_t ea = (c->r[31] + (uint32_t)428); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)388); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)452); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x1.8d94b00000000p+0;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802B6810; }
c->f[1].u = c->f[0].u;
L_802B6810:
c->r[5] = LD32(c->r[31]);
c->r[4] = 0x0u;
c->r[0] = 0x81u;
c->r[3] = LD32((c->r[5] + (uint32_t)1396));
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[3] & c->r[0];
c->r[3] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B6850; }
c->f[0].d=c->ps1[0]=-0x1.6543180000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B6860; }
c->f[1].u = c->f[0].u;
goto L_802B6860;
L_802B6850:
c->f[0].d=c->ps1[0]=-0x1.6542e60000000p-3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B6860; }
c->f[1].u = c->f[0].u;
L_802B6860:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
extern "C" double ddCameraGekkoSeedForView(double);
static void fn_802B6874(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-112); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)116), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->f[29].u = c->f[1].u;
c->r[3] = LD32(c->r[3]);
c->r[31] = c->r[4];
c->r[3] = c->r[3] + (uint32_t)44;
c->r[0] = LD32((c->r[3] + (uint32_t)76));
c->cr[0] = CMPS((int32_t)c->r[0], 15);
if ((!CRB(2))) { goto L_802B68F0; }
c->lr = 0x802B68C0u; fn_8018048C(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B68F0; }
c->r[3] = LD32(c->r[30]);
c->r[3] = c->r[3] + (uint32_t)44;
c->lr = 0x802B68D8u; fn_8018048C(c);
c->r[3] = LD32(c->r[30]);
c->f[0].d=c->ps1[0]=-0x1.4a00000000000p+7;
{ uint32_t ea = (c->r[3] + (uint32_t)348); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(0))) { goto L_802B6B6C; }
L_802B68F0:
c->r[6] = LD32(c->r[30]);
c->r[3] = 0x400000u;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B692C; }
c->r[3] = LD32((c->r[6] + (uint32_t)180));
c->r[0] = LD8((c->r[3] + (uint32_t)117));
c->cr[0] = CMPU(c->r[0], 0x5u);
if ((CRB(2))) { goto L_802B6B6C; }
L_802B692C:
c->f[2].u = c->f[29].u;
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[30] + (uint32_t)396); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[30] + (uint32_t)500;
{ uint32_t ea = (c->r[30] + (uint32_t)348); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x802B6948u; fn_802A2384(c);
c->r[6] = LD32(c->r[30]);
c->r[5] = 0x800000u;
c->r[3] = 0x808u;
c->r[0] = 0x0u;
c->r[7] = LD32((c->r[6] + (uint32_t)1396));
c->r[8] = LD32((c->r[6] + (uint32_t)1392));
c->r[4] = c->r[7] & c->r[3];
c->r[3] = c->r[8] & c->r[5];
c->r[3] = c->r[3] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B6988; }
c->r[3] = LD32((c->r[6] + (uint32_t)188));
c->r[0] = LD8((c->r[3] + (uint32_t)20));
c->r[0] = c->r[0] & 0x3u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B69CC; }
L_802B6988:
c->r[0] = 0x800000u;
c->r[4] = 0x8u;
c->r[3] = c->r[8] & c->r[0];
c->r[0] = 0x0u;
c->r[4] = c->r[7] & c->r[4];
c->r[3] = c->r[3] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B69C0; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)480;
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-6;
c->lr = 0x802B69C0u; fn_802A272C(c);
L_802B69C0:
{ uint32_t ea = (c->r[30] + (uint32_t)480); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
goto L_802B69EC;
L_802B69CC:
{ uint32_t ea = (c->r[30] + (uint32_t)512); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)476); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)516); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)480); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)520); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)484); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)516); STF32(ea, c->f[0].d); } 
L_802B69EC:
c->r[3] = c->r[30];
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[30] + (uint32_t)512;
c->lr = 0x802B69FCu; fn_802B5348(c);
{ uint32_t ea = (c->r[30] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
;
{ uint32_t ea = (c->r[30] + (uint32_t)520); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)500); psq_load(c, ea, 4, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)512); psq_load(c, ea, 3, 0, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[4].d - c->f[3].d), v1 = (double)(float)(c->ps1[4] - c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 2, 1, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(ddExactFMA(c->f[30].d, c->f[30].d, c->f[1].d)), v1 = (double)(float)(ddExactFMA(c->ps1[30], c->ps1[30], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802B6A9C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B6A60; }
c->f[31].u = c->f[4].u;
goto L_802B6A84;
L_802B6A60:
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802B6A84:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802B6A9C:
{ uint32_t ea = (c->r[30] + (uint32_t)396); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
c->r[5] = 0x800000u;
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = 0x808u;
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = 0x0u;
{ double v = (double)(float)(c->f[1].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)500); psq_load(c, ea, 3, 0, 0); }
{ double v = (double)(float)(c->f[1].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[0].d), v1 = (double)(float)(c->ps1[3] - c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)512); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)520); psq_store(c, ea, 0, 1, 0); } 
c->r[7] = LD32(c->r[30]);
c->r[4] = LD32((c->r[7] + (uint32_t)1396));
c->r[6] = LD32((c->r[7] + (uint32_t)1392));
c->r[4] = c->r[4] & c->r[3];
c->r[3] = c->r[6] & c->r[5];
c->r[3] = c->r[3] ^ c->r[0];
c->r[0] = c->r[4] ^ c->r[0];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B6B24; }
c->r[3] = LD32((c->r[7] + (uint32_t)188));
c->r[0] = LD8((c->r[3] + (uint32_t)20));
c->r[0] = c->r[0] & 0x3u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B6B3C; }
L_802B6B24:
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)512); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)516); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)520); STF32(ea, c->f[0].d); } 
L_802B6B3C:
{ uint32_t ea = (c->r[30] + (uint32_t)520); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)516); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)512); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)492); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)496); STF32(ea, c->f[4].d); } 
{ uint32_t ea = c->r[31]; STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_802B6B6C:
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)116));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)112;
RET();
}
static void fn_802B5348(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)100), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[5];
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = c->r[31]; psq_load(c, ea, 0, 0, 0); }
c->r[5] = c->r[1] + (uint32_t)8;
c->r[30] = c->r[3];
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
c->r[3] = c->r[5];
{ uint32_t ea = c->r[5]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802B53ACu; fn_800AA4A0(c);
c->r[7] = LD32(c->r[30]);
c->r[3] = 0x500000u;
c->r[0] = c->r[3] + (uint32_t)2048;
c->r[5] = 0x0u;
c->r[3] = LD32((c->r[7] + (uint32_t)1396));
c->f[28].u = c->f[1].u;
c->r[6] = LD32((c->r[7] + (uint32_t)1392));
c->r[4] = c->r[3] & c->r[5];
c->f[29].d=c->ps1[29]=0x0.0p+0;
c->r[0] = c->r[6] & c->r[0];
c->r[3] = c->r[0] ^ c->r[5];
c->r[0] = c->r[4] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B53EC; }
{ uint32_t ea = (c->r[30] + (uint32_t)356); STF32(ea, c->f[29].d); } 
goto L_802B5534;
L_802B53EC:
c->r[0] = LD8((c->r[30] + (uint32_t)228));
c->cr[0] = CMPU(c->r[0], 0x7u);
if ((!CRB(2))) { goto L_802B5418; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)356;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->f[2].d=c->ps1[2]=0x1.3333340000000p-1;
c->lr = 0x802B540Cu; fn_802A272C(c);
{ uint32_t ea = (c->r[30] + (uint32_t)356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[28].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_802B5534;
L_802B5418:
c->r[3] = 0x3u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B5478; }
{ uint32_t ea = (c->r[7] + (uint32_t)1160); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.1dcf1e0000000p-6;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B5458; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)356;
c->f[1].d=c->ps1[1]=0x1.3333340000000p-3;
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-5;
c->lr = 0x802B5454u; fn_802A272C(c);
goto L_802B546C;
L_802B5458:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)356;
c->f[1].d=c->ps1[1]=0x1.3333340000000p-2;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-6;
c->lr = 0x802B546Cu; fn_802A272C(c);
L_802B546C:
{ uint32_t ea = (c->r[30] + (uint32_t)356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[28].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_802B5534;
L_802B5478:
c->r[3] = 0x4u;
c->r[0] = c->r[4] ^ c->r[5];
c->r[3] = c->r[6] & c->r[3];
c->r[3] = c->r[3] ^ c->r[5];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B54B0; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)356;
c->f[1].d=c->ps1[1]=0x1.4ccccc0000000p-1;
c->f[2].d=c->ps1[2]=0x1.3333340000000p-2;
c->lr = 0x802B54A4u; fn_802A272C(c);
{ uint32_t ea = (c->r[30] + (uint32_t)356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[28].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_802B5534;
L_802B54B0:
c->cr[0] = FCMP(c->f[28].d, c->f[29].d);
if ((CRB(2))) { goto L_802B5534; }
{ uint32_t ea = (c->r[7] + (uint32_t)1112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.e000000000000p+4;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B54EC; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)356;
c->f[1].d=c->ps1[1]=0x1.99999a0000000p-4;
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-5;
c->lr = 0x802B54E0u; fn_802A272C(c);
{ uint32_t ea = (c->r[30] + (uint32_t)356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[28].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_802B5534;
L_802B54EC:
c->f[0].d=c->ps1[0]=0x1.0400000000000p+7;
c->cr[0] = FCMP(c->f[28].d, c->f[0].d);
if ((!CRB(1))) { goto L_802B5518; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)356;
{ uint32_t ea = (c->r[7] + (uint32_t)1260); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d=c->ps1[2]=0x1.54c9860000000p-8;
c->lr = 0x802B550Cu; fn_802A272C(c);
{ uint32_t ea = (c->r[30] + (uint32_t)356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[28].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
goto L_802B5534;
L_802B5518:
{ double v0 = c->f[29].d, v1 = c->ps1[29]; c->f[1].d = v0; c->ps1[1] = v1; }
c->r[3]=p32(GetKartCtrl());
c->f[2].d=c->ps1[2]=0x1.54c9860000000p-8;
c->r[4] = c->r[30] + (uint32_t)356;
c->lr = 0x802B552Cu; fn_802A272C(c);
{ uint32_t ea = (c->r[30] + (uint32_t)356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[28].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
L_802B5534:
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->cr[0] = FCMP(c->f[29].d, c->f[2].d);
if ((CRB(2))) { goto L_802B55F4; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(ddExactFMA(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(ddExactFMA(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802B55C0; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B5584; }
c->f[31].u = c->f[4].u;
goto L_802B55A8;
L_802B5584:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802B55A8:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_802B55C0:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[31]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d + c->f[1].d), v1 = (double)(float)(c->ps1[0] + c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[31]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_802B55F4:
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)100));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)96;
RET();
}
static void fn_802B5628(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)152); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[30] = c->r[3];
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[31] = c->r[4];
{ uint32_t ea = (c->r[1] + (uint32_t)128); STF32(ea, c->f[1].d); } 
c->r[3] = c->r[5];
{ uint32_t ea = (c->r[1] + (uint32_t)132); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); STF32(ea, c->f[1].d); } 
c->lr = 0x802B567Cu; fn_80180748(c);
c->f[31].u = c->f[1].u;
c->f[0].d=c->ps1[0]=0x1.2c00000000000p+8;
{ uint32_t ea = c->r[31]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[1] + (uint32_t)104;
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[31].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)116); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)500); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ uint32_t ea = (c->r[1] + (uint32_t)116); psq_load(c, ea, 4, 0, 0); }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)124); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[4].d - c->f[3].d), v1 = (double)(float)(c->ps1[4] - c->ps1[3]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)124); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)508); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802B56D0u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d=c->ps1[0]=0x1.9000000000000p+7;
{ uint32_t ea = (c->r[30] + (uint32_t)396); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[2].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[31].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802B56FC; }
c->r[0] = LD16((c->r[30] + (uint32_t)232));
c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B5734; }
L_802B56FC:
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
if ((!CRB(0))) { goto L_802B571C; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)448;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802B5718u; fn_802A272C(c);
goto L_802B5748;
L_802B571C:
c->f[1].u = c->f[2].u;
c->r[3]=p32(GetKartCtrl());
c->f[2].d=c->ps1[2]=0x1.3333340000000p-2;
c->r[4] = c->r[30] + (uint32_t)448;
c->lr = 0x802B5730u; fn_802A272C(c);
goto L_802B5748;
L_802B5734:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)448;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802B5748u; fn_802A272C(c);
L_802B5748:
c->cr[0] = FCMP(c->f[28].d, c->f[31].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B5968; }
c->f[0].u = c->f[28].u ^ 0x8000000000000000ull;
c->f[1].d=c->ps1[1]=0x1.8000000000000p+1;
{ uint32_t ea = (c->r[1] + (uint32_t)128); psq_load(c, ea, 3, 0, 0); }
c->r[5] = c->r[1] + (uint32_t)92;
{ uint32_t ea = c->r[31]; psq_load(c, ea, 4, 0, 0); }
c->r[4] = c->r[30] + (uint32_t)500;
{ double v = (double)(float)(c->f[0].d + c->f[31].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 2, 1, 0); }
c->r[3]=p32(GetKartCtrl());
c->r[6] = c->r[1] + (uint32_t)16;
c->r[7] = c->r[1] + (uint32_t)8;
c->r[8] = c->r[1] + (uint32_t)12;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[28].d = v; c->ps1[28] = v;  }
{ double v0 = (double)(float)(c->f[3].d * c->f[28].d), v1 = (double)(float)(c->ps1[3] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[2].d * c->f[28].d), v1 = (double)(float)(c->ps1[2] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[4].d - c->f[1].d), v1 = (double)(float)(c->ps1[4] - c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)128); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[5]; psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802B57B0u; fn_802A229C(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)420;
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->lr = 0x802B57C4u; fn_802A272C(c);
{ uint32_t ea = (c->r[30] + (uint32_t)420); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B57D8; }
{ uint32_t ea = (c->r[30] + (uint32_t)420); STF32(ea, c->f[0].d); } 
L_802B57D8:
c->r[0] = LD16((c->r[30] + (uint32_t)232));
c->f[0].d=c->ps1[0]=0x1.8d94b00000000p+0;
c->r[0] = c->r[0] | 0x2u;
ST16((c->r[30] + (uint32_t)232), c->r[0]); 
{ uint32_t ea = (c->r[30] + (uint32_t)428); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)388); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)420); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)452); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[3].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802B5814; }
c->f[2].u = c->f[0].u;
L_802B5814:
c->f[0].d=0x0.0p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B5824; }
c->f[2].d=c->ps1[2]=0x0.0p+0;
L_802B5824:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)500;
{ uint32_t ea = (c->r[30] + (uint32_t)396); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[30] + (uint32_t)348); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->lr = 0x802B583Cu; fn_802A2384(c);
c->r[3] = c->r[30];
c->r[4] = c->r[1] + (uint32_t)68;
c->r[5] = c->r[30] + (uint32_t)524;
c->lr = 0x802B584Cu; fn_802B5348(c);
{ uint32_t ea = (c->r[30] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
;
{ uint32_t ea = (c->r[30] + (uint32_t)532); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)500); psq_load(c, ea, 4, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)524); psq_load(c, ea, 3, 0, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[4].d - c->f[3].d), v1 = (double)(float)(c->ps1[4] - c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 2, 1, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(ddExactFMA(c->f[29].d, c->f[29].d, c->f[1].d)), v1 = (double)(float)(ddExactFMA(c->ps1[29], c->ps1[29], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802B58EC; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B58B0; }
c->f[30].u = c->f[4].u;
goto L_802B58D4;
L_802B58B0:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802B58D4:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
L_802B58EC:
{ uint32_t ea = (c->r[30] + (uint32_t)396); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)500); psq_load(c, ea, 3, 0, 0); }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[0].d), v1 = (double)(float)(c->ps1[3] - c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)524); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)532); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)524); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)512); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)528); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)516); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)532); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)520); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)520); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)516); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)512); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)492); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)496); STF32(ea, c->f[2].d); } 
goto L_802B5B34;
L_802B5968:
c->r[3] = LD16((c->r[30] + (uint32_t)232));
c->r[0] = c->r[3] & 0x2u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B5B18; }
{ uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[31].d);
if ((!CRB(1))) { goto L_802B5994; }
c->r[0] = c->r[3] & 0xFFFFFFFDu;
ST16((c->r[30] + (uint32_t)232), c->r[0]); 
goto L_802B5B34;
L_802B5994:
{ uint32_t ea = (c->r[30] + (uint32_t)428); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)388); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)420); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)452); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[0].d=c->ps1[0]=0x1.8d94b00000000p+0;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d + c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802B59C4; }
c->f[2].u = c->f[0].u;
L_802B59C4:
c->f[0].d=0x0.0p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B59D4; }
c->f[2].d=c->ps1[2]=0x0.0p+0;
L_802B59D4:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)500;
{ uint32_t ea = (c->r[30] + (uint32_t)396); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[30] + (uint32_t)348); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->lr = 0x802B59ECu; fn_802A2384(c);
c->r[3] = c->r[30];
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[30] + (uint32_t)524;
c->lr = 0x802B59FCu; fn_802B5348(c);
{ uint32_t ea = (c->r[30] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
;
{ uint32_t ea = (c->r[30] + (uint32_t)532); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)500); psq_load(c, ea, 4, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)524); psq_load(c, ea, 3, 0, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[4].d - c->f[3].d), v1 = (double)(float)(c->ps1[4] - c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 2, 1, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(ddExactFMA(c->f[29].d, c->f[29].d, c->f[1].d)), v1 = (double)(float)(ddExactFMA(c->ps1[29], c->ps1[29], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802B5A9C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B5A60; }
c->f[30].u = c->f[4].u;
goto L_802B5A84;
L_802B5A60:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802B5A84:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802B5A9C:
{ uint32_t ea = (c->r[30] + (uint32_t)396); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)500); psq_load(c, ea, 3, 0, 0); }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[0].d), v1 = (double)(float)(c->ps1[3] - c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)524); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)532); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)524); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)512); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)528); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)516); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)532); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)520); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)520); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)516); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)512); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)492); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)496); STF32(ea, c->f[2].d); } 
goto L_802B5B34;
L_802B5B18:
c->r[0] = c->r[3] & 0xFFFFFFFDu;
c->f[1].d=c->ps1[1]=0x0.0p+0;
ST16((c->r[30] + (uint32_t)232), c->r[0]); 
c->r[4] = c->r[30] + (uint32_t)420;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-7;
c->r[3]=p32(GetKartCtrl());
c->lr = 0x802B5B34u; fn_802A272C(c);
L_802B5B34:
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)208); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)228));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)224;
RET();
}
static void fn_802B5B68(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-192); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)196), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)132); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[31] = c->r[3];
c->r[30] = c->r[5];
c->r[29] = c->r[4];
{ uint32_t ea = (c->r[3] + (uint32_t)448); STF32(ea, c->f[0].d); } 
c->r[3] = c->r[30];
c->r[4] = c->r[1] + (uint32_t)104;
c->lr = 0x802B5BB0u; fn_80180378(c);
c->r[3] = c->r[30];
c->lr = 0x802B5BB8u; fn_80180370(c);
{ uint32_t ea = (c->r[29] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+6;
{ double v = (double)(float)(c->f[2].d - c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
c->cr[0] = FCMP(c->f[29].d, c->f[1].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B5E7C; }
c->r[5] = LD32(c->r[31]);
c->r[4] = 0x0u;
c->r[0] = 0x800u;
c->r[3] = LD32((c->r[5] + (uint32_t)1396));
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[3] & c->r[0];
c->r[3] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B5C68; }
c->f[0].u = c->f[29].u ^ 0x8000000000000000ull;
c->f[2].d=c->ps1[2]=0x1.2000000000000p+3;
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); psq_load(c, ea, 3, 1, 0); }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v0 = (double)(float)(c->f[4].d * c->f[29].d), v1 = (double)(float)(c->ps1[4] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[3].d * c->f[29].d), v1 = (double)(float)(c->ps1[3] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = c->r[29]; psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)516); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)516); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)480); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)512); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)516); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)492); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)520); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)496); STF32(ea, c->f[0].d); } 
goto L_802B6074;
L_802B5C68:
c->f[0].u = c->f[29].u ^ 0x8000000000000000ull;
c->f[2].d=c->ps1[2]=0x1.2000000000000p+3;
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 4, 0, 0); }
c->r[5] = c->r[1] + (uint32_t)92;
{ uint32_t ea = (c->r[1] + (uint32_t)112); psq_load(c, ea, 3, 1, 0); }
c->r[4] = c->r[31] + (uint32_t)500;
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[3]=p32(GetKartCtrl());
c->r[6] = c->r[1] + (uint32_t)16;
c->r[7] = c->r[1] + (uint32_t)8;
c->r[8] = c->r[1] + (uint32_t)12;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v0 = (double)(float)(c->f[4].d * c->f[29].d), v1 = (double)(float)(c->ps1[4] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[3].d * c->f[29].d), v1 = (double)(float)(c->ps1[3] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[29]; psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802B5CC4u; fn_802A229C(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)420;
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d=c->ps1[2]=0x1.99999a0000000p-4;
c->lr = 0x802B5CD8u; fn_802A272C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)420); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B5CEC; }
{ uint32_t ea = (c->r[31] + (uint32_t)420); STF32(ea, c->f[0].d); } 
L_802B5CEC:
c->r[0] = LD16((c->r[31] + (uint32_t)232));
c->f[0].d=c->ps1[0]=0x1.8d94b00000000p+0;
c->r[0] = c->r[0] | 0x2u;
ST16((c->r[31] + (uint32_t)232), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)428); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)388); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)420); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)452); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[3].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802B5D28; }
c->f[2].u = c->f[0].u;
L_802B5D28:
c->f[0].d=0x0.0p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B5D38; }
c->f[2].d=c->ps1[2]=0x0.0p+0;
L_802B5D38:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)500;
{ uint32_t ea = (c->r[31] + (uint32_t)396); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->lr = 0x802B5D50u; fn_802A2384(c);
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)68;
c->r[5] = c->r[31] + (uint32_t)524;
c->lr = 0x802B5D60u; fn_802B5348(c);
{ uint32_t ea = (c->r[31] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)532); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)500); psq_load(c, ea, 4, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)524); psq_load(c, ea, 3, 0, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[4].d - c->f[3].d), v1 = (double)(float)(c->ps1[4] - c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 2, 1, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(ddExactFMA(c->f[30].d, c->f[30].d, c->f[1].d)), v1 = (double)(float)(ddExactFMA(c->ps1[30], c->ps1[30], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802B5E00; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B5DC4; }
c->f[31].u = c->f[4].u;
goto L_802B5DE8;
L_802B5DC4:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802B5DE8:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
L_802B5E00:
{ uint32_t ea = (c->r[31] + (uint32_t)396); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)500); psq_load(c, ea, 3, 0, 0); }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[0].d), v1 = (double)(float)(c->ps1[3] - c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)524); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)532); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)524); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)512); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)528); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)516); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)532); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)520); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)520); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)516); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)512); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)492); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)496); STF32(ea, c->f[2].d); } 
goto L_802B6074;
L_802B5E7C:
c->r[6] = LD16((c->r[31] + (uint32_t)232));
c->r[0] = c->r[6] & 0x2u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802B6054; }
c->r[5] = LD32(c->r[31]);
c->r[4] = 0x0u;
c->r[0] = 0x800u;
c->r[3] = LD32((c->r[5] + (uint32_t)1396));
c->r[5] = LD32((c->r[5] + (uint32_t)1392));
c->r[0] = c->r[3] & c->r[0];
c->r[3] = c->r[5] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802B6054; }
c->f[0].d=c->ps1[0]=0x1.cc00000000000p+7;
{ double v = (double)(float)(c->f[2].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(1))) { goto L_802B5ED0; }
c->r[0] = c->r[6] & 0xFFFFFFFDu;
ST16((c->r[31] + (uint32_t)232), c->r[0]); 
goto L_802B6074;
L_802B5ED0:
{ uint32_t ea = (c->r[31] + (uint32_t)428); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)388); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)420); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)452); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[0].d=c->ps1[0]=0x1.8d94b00000000p+0;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d + c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802B5F00; }
c->f[2].u = c->f[0].u;
L_802B5F00:
c->f[0].d=0x0.0p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_802B5F10; }
c->f[2].d=c->ps1[2]=0x0.0p+0;
L_802B5F10:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[31] + (uint32_t)500;
{ uint32_t ea = (c->r[31] + (uint32_t)396); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->lr = 0x802B5F28u; fn_802A2384(c);
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[31] + (uint32_t)524;
c->lr = 0x802B5F38u; fn_802B5348(c);
{ uint32_t ea = (c->r[31] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)532); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)500); psq_load(c, ea, 4, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)524); psq_load(c, ea, 3, 0, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[4].d - c->f[3].d), v1 = (double)(float)(c->ps1[4] - c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 2, 1, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(ddExactFMA(c->f[30].d, c->f[30].d, c->f[1].d)), v1 = (double)(float)(ddExactFMA(c->ps1[30], c->ps1[30], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802B5FD8; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802B5F9C; }
c->f[31].u = c->f[4].u;
goto L_802B5FC0;
L_802B5F9C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802B5FC0:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802B5FD8:
{ uint32_t ea = (c->r[31] + (uint32_t)396); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)500); psq_load(c, ea, 3, 0, 0); }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[0].d), v1 = (double)(float)(c->ps1[3] - c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)524); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)508); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)532); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)524); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)512); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)528); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)516); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)532); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)520); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)520); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)516); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)512); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)488); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)492); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)496); STF32(ea, c->f[2].d); } 
goto L_802B6074;
L_802B6054:
c->r[0] = LD16((c->r[31] + (uint32_t)232));
c->r[4] = c->r[31] + (uint32_t)420;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[0] = c->r[0] & 0xFFFFFFFDu;
c->f[2].d=c->ps1[2]=0x1.47ae140000000p-4;
ST16((c->r[31] + (uint32_t)232), c->r[0]); 
c->r[3]=p32(GetKartCtrl());
c->lr = 0x802B6074u; fn_802A272C(c);
L_802B6074:
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)132); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)196));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)192;
RET();
}
static void fn_802A2270(CPU* c) {
c->f[0].d=c->ps1[0]=0x0.0p+0;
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
static void fn_802A229C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[30] = c->r[7];
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[31] = c->r[8];
{ uint32_t ea = (c->r[5] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[31].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[2].d, c->f[5].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[30].d * c->f[30].d); c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d + c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A2318; }
{ double v = 1.0 / sqrt(c->f[3].d); c->f[0].d = v;  }
{ double v = c->f[3].d * c->f[0].d; c->f[0].d = v;  }
{ double v = (double)(float)c->f[0].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
L_802A2318:
{ double v = (double)(float)(c->f[5].d + c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = c->r[6]; STF32(ea, c->f[3].d); } 
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802A2340; }
{ double v = 1.0 / sqrt(c->f[1].d); c->f[0].d = v;  }
{ double v = c->f[1].d * c->f[0].d; c->f[0].d = v;  }
{ double v = (double)(float)c->f[0].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
L_802A2340:
c->lr = 0x802A2344u; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v;  }
c->f[1].u = c->f[30].u;
c->f[2].u = c->f[31].u;
{ uint32_t ea = c->r[30]; STF32(ea, c->f[0].d); } 
c->lr = 0x802A2358u; fn_8010C0C4(c);
{ double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_802A2384(CPU* c) {
c->f[0].d=c->ps1[0]=0x1.6800000000000p+7;
;
c->r[3]=p32(&JMath::sincosTable_);
c->f[5].d=c->ps1[5]=0x1.920c4a0000000p+1;
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[6].d = v; c->ps1[6] = v;  }
c->f[7].d=c->ps1[7]=0x1.0000000000000p+14;
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->f[4].d=c->ps1[4]=0x1.6800000000000p+6;
c->r[6] = c->r[3] + (uint32_t)4;
{ double v = (double)(float)(c->f[6].d / c->f[5].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[5].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[7].d * c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[7].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d / c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[2].d / c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[3].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[3].d);
c->f[2].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[2].d);
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST64(ea, c->f[3].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)12));
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[2].u); } 
c->r[7] = ROTL(c->r[0], 30) & 0x3FF8u;
c->r[0] = LD32((c->r[1] + (uint32_t)20));
{ uint32_t ea = (c->r[6] + c->r[7]); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
{ uint32_t ea = (c->r[3] + c->r[7]); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[3] + c->r[0]); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[6] + c->r[0]); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[5].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[5]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[1].d, c->f[4].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(ddExactFMA(c->f[3].d, c->f[5].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_802A272C(CPU* c) {
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->f[0].d=0x1.0624dd2f1a9fcp-10;
{ double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(ddExactFMA(c->f[2].d, c->f[1].d, c->f[3].d)); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[1].d); } 
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) RET();
c->f[0].d=-0x1.0624dd2f1a9fcp-10;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) RET();
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
RET();
}
static void fn_800A9D6C(CPU* c) {
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)4), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; } 
ST32((c->r[1] + (uint32_t)76), c->r[31]); 
ST32((c->r[1] + (uint32_t)72), c->r[30]); 
ST32((c->r[1] + (uint32_t)68), c->r[29]); 
c->r[29] = c->r[3];
c->r[30] = c->r[4];
c->r[31] = c->r[5];
{ uint32_t ea = c->r[30]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[1] + (uint32_t)48;
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[3];
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
c->lr = 0x800A9DCCu; fn_800AA45C(c);
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)48;
c->r[5] = c->r[1] + (uint32_t)36;
c->lr = 0x800A9DDCu; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)36;
c->r[4] = c->r[3];
c->lr = 0x800A9DE8u; fn_800AA45C(c);
c->r[3] = c->r[1] + (uint32_t)48;
c->r[4] = c->r[1] + (uint32_t)36;
c->r[5] = c->r[1] + (uint32_t)24;
c->lr = 0x800A9DF8u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[29]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[30]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[29] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[30]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[29] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[30]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[29] + (uint32_t)44); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[1] + (uint32_t)84));
c->r[31] = LD32((c->r[1] + (uint32_t)76));
c->r[30] = LD32((c->r[1] + (uint32_t)72));
c->r[29] = LD32((c->r[1] + (uint32_t)68));
c->r[1] = c->r[1] + (uint32_t)80;
c->lr = c->r[0];
RET();
}
extern "C" double ddCameraGekkoSeedForView(double);
extern "C" double ddCamGekkoSeedSquare(double);
static void fn_800AA45C(CPU* c) {
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
c->f[1].d=c->ps1[1]=0x1.8000000000000p+1;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 3, 1, 0); }
{ double v0 = (double)(float)(ddExactFMA(c->f[3].d, c->f[3].d, c->f[5].d)), v1 = (double)(float)(ddExactFMA(c->ps1[3], c->ps1[3], c->ps1[5])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[5]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = ddCameraGekkoSeedForView(c->f[4].d); c->f[5].d = v;  }
{ double v = (double)(float)(ddCamGekkoSeedSquare(c->f[5].d)); c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[6].d, c->f[4].d, -c->f[1].d)); c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(c->f[6].d * c->f[0].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v0 = (double)(float)(c->f[2].d * c->f[5].d), v1 = (double)(float)(c->ps1[2] * c->f[5].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(c->f[3].d * c->f[5].d), v1 = (double)(float)(c->ps1[3] * c->f[5].d); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 3, 1, 0); } 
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
{ double v0 = (double)(float)(ddExactFMA(c->f[0].d, c->f[3].d, -c->f[4].d)), v1 = (double)(float)(ddExactFMA(c->ps1[0], c->ps1[3], -c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(ddExactFMA(c->f[0].d, c->f[6].d, -c->f[7].d)), v1 = (double)(float)(ddExactFMA(c->ps1[0], c->ps1[6], -c->ps1[7])); c->f[8].d = v0; c->ps1[8] = v1;  }
{ double v0 = c->ps1[5], v1 = c->ps1[5]; c->f[9].d = v0; c->ps1[9] = v1; }
{ double v0 = c->f[5].d, v1 = c->ps1[8]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } 
{ double v0 = -c->f[10].d, v1 = -c->ps1[10]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 10, 0, 0); } 
RET();
}
static void fn_800AA4A0(CPU* c) {
c->f[4].d=c->ps1[4]=0x1.0000000000000p-1;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v0 = (double)(float)(ddExactFMA(c->f[1].d, c->f[1].d, c->f[0].d)), v1 = (double)(float)(ddExactFMA(c->ps1[1], c->ps1[1], c->ps1[0])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[0]), v1 = (double)(float)(c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((CRB(2))) { goto L_800AA4E0; }
{ double v = 1.0 / sqrt(c->f[1].d); c->f[0].d = v;  }
c->f[3].d=c->ps1[3]=0x1.8000000000000p+1;
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[2].d, c->f[1].d, -c->f[3].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_800AA4E0:
RET();
}
static void introMagnitude(CPU* c) {
c->f[4].d=c->ps1[4]=0x1.0000000000000p-1;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[4].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v0 = (double)(float)(ddExactFMA(c->f[1].d, c->f[1].d, c->f[0].d)), v1 = (double)(float)(ddExactFMA(c->ps1[1], c->ps1[1], c->ps1[0])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[0]), v1 = (double)(float)(c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((CRB(2))) { goto L_800AA4E0; }
{ double v = ddCameraGekkoSeedForView(c->f[1].d); c->f[0].d = v;  }
c->f[3].d=c->ps1[3]=0x1.8000000000000p+1;
{ double v = (double)(float)ddCamGekkoSeedSquare(c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(-ddExactFMA(c->f[2].d, c->f[1].d, -c->f[3].d)); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_800AA4E0:
RET();
}
static bool active(){auto r=RCMGetManager();return r&&r->mRaceInfo&&r->getConsoleNumber()==1&&(r->isRaceModeGp()||r->isRaceModeTA());}
template<void(*fn)(CPU*)> static __attribute__((noinline)) void run(KartCam*cam){alignas(16) u8 stack[1536];CPU c={};c.r[3]=p32(cam);c.r[1]=p32(stack+sizeof(stack)-32);fn(&c);}
template<void(*fn)(CPU*)> static __attribute__((noinline)) void runDemo(KartDemoCam*d,unsigned a){alignas(16) u8 stack[1664];CPU c={};c.r[3]=p32(d);c.r[4]=a;c.r[1]=p32(stack+sizeof(stack)-32);fn(&c);}
}
extern "C" bool ddActualIntroDispatch(KartDemoCam*d,unsigned op,unsigned a){
    using namespace ddracecam;
    // AwardDemoTimeKeeper dispatches the original firs/park/endd/next cuts
    // by mCurCamIdx. Use the PAL demo-view path, including its requested cut.
    // Keep unrelated chase, start and course cameras on their existing path.
    if(!active()){
        auto m=RCMGetManager();
        if(op!=4u || !m || !m->mRaceInfo || m->getConsoleNumber()!=1 || !m->isAwardDemoMode())return false;
    }
    switch(op){case 0:runDemo<fn_802D1170>(d,a);break;case 1:runDemo<fn_802D11A8>(d,a);break;case 2:runDemo<fn_802D0F98>(d,a);break;case 3:runDemo<fn_802D0FF4>(d,a);break;case 4:runDemo<fn_802CE51C>(d,a);break;case 5:runDemo<fn_802CDE58>(d,a);break;default:return false;}return true;
}
#undef GCN_CLZ32
#undef CRB
#undef SET_CRB
#undef SET_CR0
#undef ROTL
#undef RET

#include "Yamamoto/kartCamera.h"

#include "JSystem/JAudio/JASFakeMatch2.h"

// Unused function calls set from TVec3f
// comments inside functions are inline functions being called in that function



// Release_eu 802B3260..802B3380. The viewport and scissor are independent.
// Each pass restores its perspective after the previous J2D orthographic pass.
#include "Kaneshige/KartMtx.h"
#include "Kaneshige/RaceMgr.h"
#include <dolphin/gx.h>
GrafPort::GrafPort(int x,int y,int w,int h,float fov,float nearZ,float farZ)
    : J2DPerspGraph(x,y,w,h,fov,nearZ,farZ),
      mCamAspect(1),mCamNear(0),mCamFar(0) {}
void GrafPort::SetParam(float aspect,float nearZ,float farZ){
    mCamAspect=aspect;
    mCamNear=nearZ;
    mCamFar=farZ;
}
void GrafPort::setPort(){
    J2DGrafContext::setPort();
    KartMtxPerspective(mMtx44,mFovY,mCamAspect,mCamNear,mCamFar,
                       RaceMgr::getCurrentManager()->isMirror());
    GXSetProjection(mMtx44,GX_PERSPECTIVE);
}


void KartCam::DoShaker(JGeometry::TVec3<float> *, JGeometry::TVec3<float>) {}



JGeometry::TVec3f *KartCam::GetCameraPos() { return &mCameraPos; }

JGeometry::TVec3f *KartCam::GetCameraLookPos() { return &mCameraLookPos; }



void KartCam::First4ScreenPort(unsigned char) {}

void KartCam::Second4ScreenPort(unsigned char) {}

void KartCam::Third4ScreenPort(unsigned char) {}

void KartCam::Fourth4ScreenPort(unsigned char) {}

void KartCam::First2ScreenPort(unsigned char) {}

void KartCam::Second2ScreenPort(unsigned char) {}

void KartCam::SetVictoryScreenPort(unsigned char) {
    // void RaceMgr::getZoomWinConsoleNo() const {}
    // void RaceDirector::getZoomWinConsoleNo() const {}
    // void RaceMgr::isZoomWinConsole() const {}
}



void KartCam::DoRoof(JGeometry::TVec3<float> *, CrsArea *) {}

void KartCam::DoColCamera() {}

void KartCam::DoSea(JGeometry::TVec3<float> *, CrsGround *) {}

void KartCam::DoGround(JGeometry::TVec3<float> *, CrsGround *) {}

void KartCam::GroundCheck(JGeometry::TVec3<float> *, JGeometry::TVec3<float> *, CrsArea *) {}

void KartCam::OutViewCalc() {}



void KartCam::DoChangFovy() {}



void KartCam::DoYRotation() {}

void KartCam::DoXRotation() {}

void KartCam::DoDist() {}

void KartCam::DoCamPos(float, JGeometry::TVec3<float> *) {}





void KartCam::ParallelView() {}



















// Release_eu KartCam 802b3154, 802b60a0, 802b6240 and KartDemoCam
// 802d0044..802d0aa4. Keep the original short-angle table quantization.
#include "Kaneshige/RaceMgr.h"
#include "Shiraiwa/JugemMain.h"
#include "Sato/GeographyObjMgr.h"
#include "Kameda/J2DManager.h"
#include "JSystem/JMath/JMath.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/kartCtrl.h"
#include "dolphin/mtx.h"

namespace {
using Point=JGeometry::TVec3f;
float yawOf(const KartBody *b){return __builtin_atan2f(b->_308.x,b->_308.z);}
s16 angleKey(float r){return (s16)(int)((180.f*r/3.141f)*16384.f/90.f);}
Point orbit(const Point &p,float distance,float pitch,float yaw){
    auto a=angleKey(pitch),b=angleKey(yaw);
    float horizontal=distance*JMACosShort(a);
    Point q;
    q.set(p.x+horizontal*JMASinShort(b),p.y+distance*JMASinShort(a),p.z+horizontal*JMACosShort(b));
    return q;
}
void updateView(KartCam *c){
    auto &p=c->mCameraPos;
    auto &q=c->mCameraLookPos;
    Vec eye={p.x,p.y,p.z},up={0,1,0},target={q.x,q.y,q.z};
    C_MTXLookAt(c->mMtx,&eye,&up,&target);
}
Point focus(KartCam *c){
    auto b=c->mTargetBody;
    Point p;
    p.set(b->mPlayerPosMtx[0][3]-b->_350.x,b->mPlayerPosMtx[1][3]-(b->_350.y+c->_17c),
          b->mPlayerPosMtx[2][3]-b->_350.z);
    return p;
}
float pitchOf(KartCam *c){return 3.141f*c->mTargetBody->_4e8/180.f+3.141f*c->_180/180.f;}
float converge(float value,float goal,u16 &timer,u16 duration){
    value+=(goal-value)*(float(timer)/duration);
    if(timer<duration)++timer;
    return value;
}
}
// Retail PAL 802b3134. Select both the numbered target and its live body.
void KartCam::SetTargetNum(u8 number){
    mTargetIdx=number;
    mTargetBody=mCtrl->getKartBody(number);
}
// PAL 802b3380: weaker impacts do not reset a stronger one already in flight.
void KartCam::MakeShaker(float force){
    if(force==0.f)return;
    float amplitude=25.f*force;
    if(_194>=amplitude)return;
    mFlags|=1;
    _190+=1.0466660261154175f;
    _194=amplitude;
}
// PAL 802b7138..802b7218. A shared entry allows a numeric oracle independent
// of unrelated scene and collision helpers. Passing the normalized direction
// matches the vector returned by the original position helper (look minus position).
extern "C" __attribute__((noinline)) void ddCameraShakeTick(KartCam* c,const Point* axis){
    if(!(c->mFlags&1))return;
    c->_190+=1.0466660261154175f;
    if(c->_190>=100.f)c->_190=0.f;
    const float delta=0.f-c->_194;
    c->_194=float(double(.04f)*double(delta)+double(c->_194));
    if(c->_194<.001 && c->_194>-.001)c->_194=0.f;
    if(c->_194==0.f)c->mFlags&=~1;
    float s=c->_194*JMASinShort(angleKey(c->_190));
    c->mCameraLookPos.y+=s;
    float x=s*axis->x,z=s*axis->z;
    c->mCameraLookPos.x=float(double(.3f)*x+double(c->mCameraLookPos.x));
    c->mCameraLookPos.z=float(double(.3f)*z+double(c->mCameraLookPos.z));
}
void KartCam::InitBackView(){
    _184=_1a4=_164=_1b8=0.f;
    SetFovyData();_1c0=_1c4=_1c8=_1a0=0.f;_e6=0;
    mCameraLookPos=focus(this);
    _1ac=pitchOf(this);_18c=mTargetBody->_4e4;
    mCameraPos=_200=_20c=orbit(mCameraLookPos,_18c,_1ac,yawOf(mTargetBody)+_1b8);
    updateView(this);
}
void KartCam::BackView(){
    _1b8=0.f;
    OutView();
}
void KartCam::SetClipper(){
    mClipper.setAspect(mAspect);mClipper.setNear(100.f);
    mClipper.setFar(mFar);mClipper.setFovy(mFovY);
    mClipper.calcViewFrustum();
    _16c=mAspect;_170=100.f;_174=mFar;_178=mFovY;
}
void KartCam::CheckClipper(){
    if(_16c!=mAspect||_174!=mFar||_178!=mFovY)SetClipper();
}
void KartCam::SetFovyData(){
    auto race=RaceMgr::getManager();
    int n=race->getCameraNumber(),i=n==2?1:n==3||n==4?2:0;
    mFovY=viewdata[i==2?3:i].fovY;
    int mode=race->getRaceMode();
    if(mode<4||mode>7){_1bc=mFovY;_14c=0;return;}
    auto kart=race->getKartInfo(mCamNo);
    bool plant=kart->getDriverCharID(0)==0x14||kart->getDriverCharID(1)==0x14;
    auto data=mode==4?balloonMinidata:mode==5?turtleMinidata:mode==6?bombMinidata:devilMinidata;
    if(plant)data=mode<=5?balloonPakkunMinidata:mode==6?bombPakkunMinidata:devilPakkunMinidata;
    mFovY=data[i].fovY;_1bc=mFovY;_14c=0;
}
void KartCam::InitOutView(){
    if(ddracecam::active()){ddracecam::run<ddracecam::fn_802B60A0>(this);return;}
    _184=_1a4=_164=0;_1b8=3.14f;
    SetFovyData();
    _1c0=_1c4=_1c8=_1a0=0;_e6=0;
    mCameraLookPos=focus(this);
    _1ac=pitchOf(this);_18c=mTargetBody->_4e4;
    mCameraPos=_200=_20c=orbit(mCameraLookPos,_18c,_1ac,yawOf(mTargetBody)+_1b8);
    updateView(this);
    InitRaceBackView();
    mFlags&=~0x20;
}
void KartCam::DoLookChase(){
    if(ddracecam::active()){ddracecam::run<ddracecam::fn_802B6240>(this);return;}
    Point p=focus(this);
    mCameraLookPos.x=p.x;mCameraLookPos.z=p.z;
    mCameraLookPos.y+=.89f*(p.y-mCameraLookPos.y);
}
void KartDemoCam::InitLastCam(){
    if(ddracecam::active()){ddracecam::runDemo<ddracecam::fn_802D0044>(this,0);return;}
    auto c=mCam;
    mShotTick=mPathTick=mLookTick=0;
    mLookRate=mCamKartDiffLength=0;
    c->InitOutView();
    float yaw=yawOf(mBody);
    if(RaceMgr::getManager()->getCameraNumber()!=1){
        c->_18c*=3.5f;
        c->mCameraPos=orbit(c->mCameraLookPos,c->_18c,c->_1ac,yaw+3.14f);
        updateView(c);
        return;
    }
    auto signal=GetGeoObjMgr()->getJugem(c->mCamNo);
    c->_18c*=.95f;c->_1ac*=.15f;
    _a4=c->mCameraLookPos;
    mCamKartDiff=orbit(_a4,c->_18c,c->_1ac,yaw+3.14f);
    c->mCameraLookPos=orbit(signal->getPosition(),80,0,yaw+3.14f);
    auto curve=c->mPathData;
    curve[0]=c->mCameraPos=orbit(c->mCameraLookPos,200,-.523333f,yaw+2.09333f);
    curve[1]=orbit(_a4,1.3f*mBody->_4e4,0,yaw+1.046666f);
    curve[2]=orbit(_a4,mBody->_4e4,0,yaw+1.91888f);
    curve[3]=mCamKartDiff;
    c->_1b0=c->_1b4=0;
    c->mPathSpline->setAll(curve);
    updateView(c);
}
void KartDemoCam::LastCam(){
    if(ddracecam::active()){ddracecam::runDemo<ddracecam::fn_802D0404>(this,0);return;}
    if(RaceMgr::getManager()->getCameraNumber()!=1){VsLastCam();return;}
    auto c=mCam;
    auto &eye=c->mCameraPos;
    auto &look=c->mCameraLookPos;
    switch(mLastPhase){
    case 1:
        if(++mShotTick>=(GETJ2DManager()->getPreRaceWipeType()?3:10))mLastPhase=2;
        break;
    case 2:
        c->mPathData[0]=eye;
        if(++mShotTick>=5)mLastPhase=4;
        break;
    case 4:{
        Point d;d.sub(_a4,look);
        mLookRate=converge(mLookRate,.08f,mLookTick,3200);
        float step=__builtin_sqrtf(d.x*d.x+d.y*d.y+d.z*d.z)*mLookRate;
        look.x+=d.x*mLookRate;look.y+=d.y*mLookRate;look.z+=d.z*mLookRate;
        c->mPathSpline->setAll(c->mPathData);
        c->mPathSpline->getBezierPoint(&eye,c->_1b0);
        c->_1b0=mCamKartDiffLength=converge(mCamKartDiffLength,1,mPathTick,2000);
        if((mBody->mGameStatus&4)&&c->_1b0>=.9999f&&step<.01f){
            mLastPhase=5;mShotTick=0;
        }
        break;
    }
    case 5:{
        c->DoLookChase();
        float pitch=pitchOf(c);
        c->_1ac+=(pitch-c->_1ac)*.04f;
        c->_18c+=(mBody->_4e4-c->_18c)*.02f;
        eye=c->_200=orbit(look,c->_18c,c->_1ac,yawOf(mBody)+3.14f);
        if((mBody->mCarStatus&0x8000)||c->_1ac>=pitch-.01f||c->mCtrl->GetCarSpeed(mBody->mMynum)>=5.f){
            _38=0;c->SetCameraMode(0);c->OutView();
        }
        break;
    }
    }
    updateView(c);
}
void KartCam::SetPtr(){
    auto r=RaceMgr::getManager();
    int views=r->getCameraNumber();
    if(r->isCrsDemoMode()||r->getRaceMode()==8)mPtr=0;
    else if(views==2)mPtr=1+mCamNo;
    else if(views==3||views==4)mPtr=3+mCamNo;
    else mPtr=0;
}
void KartCam::DoMoveCamera(Point *goal,Point *pos){
    const auto b=mTargetBody;
    if(b->mCarStatus&0x500800){_164=0;return;}
    Point d;d.sub(*goal,*pos);
    float target=0,rate=.0052f;
    if(mPtr==7){target=1;rate=.6f;}
    else if(b->mCarStatus&3){
        bool sliding=__builtin_fabsf(b->mSterrNorm)>.017444f;
        target=sliding?.15f:.3f;rate=sliding?.05f:.02f;
    }else if(b->mCarStatus&4){target=.65f;rate=.3f;}
    else if(d.x==0&&d.y==0&&d.z==0)return;
    else if(b->_458<=30){target=.1f;rate=.05f;}
    else if(b->_458>130)target=b->_4ec;
    _164+=(target-_164)*rate;
    pos->x+=d.x*_164;pos->y+=d.y*_164;pos->z+=d.z*_164;
}
// Ordinary driving. Rescue, water, ceilings and special collision
// responses still need their individual PAL camera branches.
void KartCam::OutView(){
    if(ddracecam::active()){ddracecam::run<ddracecam::fn_802B6B98>(this);return;}
    auto b=mTargetBody;
    DoLookChase();
    float slope=__builtin_fabsf(b->_464)/.174444f;
    if(slope>1)slope=1;
    if(slope<.1f)slope=0;
    _1a8=-b->_464*(.7f*slope);
    _184+=(_1a8+_1a4-_184)*.1f;
    float pitch=_1ac+_184+_1c4;
    float floor=(b->mCarStatus&0x8100000000ULL)?-1.395555f:-.174444f;
    if(pitch<floor)pitch=floor;
    if(pitch>1.55305f)pitch=1.55305f;
    _18c+=(b->_4e4+_1c0+_1c8-_18c)*.1f;
    _1c8*=.95f;
    auto goal=orbit(mCameraLookPos,_18c,pitch,yawOf(b)+_1b8+_1d0);
    _1dc=_200;
    _200.y=goal.y;
    DoMoveCamera(&goal,&_200);
    Point d;d.sub(_200,mCameraLookPos);
    float len2=d.x*d.x+d.y*d.y+d.z*d.z;
    if(len2>1.e-6f){
        float factor=_18c/__builtin_sqrtf(len2);
        _200.set(mCameraLookPos.x+d.x*factor,mCameraLookPos.y+d.y*factor,mCameraLookPos.z+d.z*factor);
    }else _200=goal;
    mCameraPos=_20c=_200;
    if(mFlags&1){
        // Direction returned by the retail position helper, before forcing
        // camera distance. Never add math to inactive/ordinary driving.
        Point face;face.set(-d.x,-d.y,-d.z);
        const float q=float(double(face.z)*face.z+double(face.x*face.x))+face.y*face.y;
        if(q>0x1p-18f){
            const float r=float(1.0/__builtin_sqrt(double(q)));
            const float corr=float(3.0-double(q)*double(r*r));
            face.scale((.5f*r)*corr);
        }
        ddCameraShakeTick(this,&face);
    }
    updateView(this);
}

// Original GM4P01 single-console special views; 802B78C4..802B851C.
// All angles are game radians, NOT degrees. The game's PolarToCross keeps
// its short-angle lookup and its ordered Cartesian products.
#include "Yamamoto/kartCamera.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/KartRescue.h"
#include "dolphin/mtx.h"
namespace dd_rescue_cam {
using V=JGeometry::TVec3f;
static V focus(KartCam&c,bool offset){
    auto b=c.mTargetBody;return V(b->mPlayerPosMtx[0][3]-b->_350.x,b->mPlayerPosMtx[1][3]-(offset?(b->_350.y+c._17c):b->_350.y),b->mPlayerPosMtx[2][3]-b->_350.z);
}
static float mag(const V&d){return PSVECMag((const Vec*)&d);}
static void chaseAim(KartCam&c,bool offset,float rate){
    V delta=focus(c,offset);delta-=c.mCameraLookPos;float distance=mag(delta);
    float q=delta.x*delta.x+delta.y*delta.y+delta.z*delta.z;
    if(q>32.f*1.1920928955078125e-7f)delta*=1.f/__builtin_sqrtf(q);
    float step=distance*rate;
    c.mCameraLookPos.x=float(double(delta.x)*step+c.mCameraLookPos.x);
    c.mCameraLookPos.y=float(double(delta.y)*step+c.mCameraLookPos.y);
    c.mCameraLookPos.z=float(double(delta.z)*step+c.mCameraLookPos.z);
}
static void view(KartCam&c){Vec up={0,1,0};C_MTXLookAt(c.mMtx,(const Vec*)&c.mCameraPos,&up,(const Vec*)&c.mCameraLookPos);}
static V rescueAxis(KartRescue&r){
    // _d4 is the original rescue rotation matrix, independently populated by
    // KartRescue::SetPose/DoMove/DoTop. Access only its positive Z column.
    float a[12];__builtin_memcpy(a,r._d4,sizeof a);return V(a[2],a[6],a[10]);
}
static V anchor(KartRescue&r,const V&d){
    V v;v.x=float(double(d.x)*20.f+r._a4.x);v.y=float(double(d.y)*20.f+r._a4.y)+100.f;v.z=float(double(d.z)*20.f+r._a4.z);return v;
}
static void polar(V&base,V&out,float dist,float elev,float yaw){GetKartCtrl()->PolarToCross((Vec*)&base,(Vec*)&out,dist,elev,yaw);}
static void pipe(KartCam&c){
    auto b=c.mTargetBody;c.mCameraLookPos=focus(c,true);c._1ac=3.141f*c._180/180.f;c._18c=b->_4e4;
    polar(c.mCameraLookPos,c._200,b->_4e4,c._1ac,c._1b8+float(__builtin_atan2(double(b->_308.x),double(b->_308.z))));
    c.mCameraPos=c._200;c._20c=c._200;view(c);
}
}
void KartCam::HangRescueView(){
    if(!mTargetBody||!GetKartCtrl())return;
    dd_rescue_cam::chaseAim(*this,false,.93f);
    GetKartCtrl()->ChaseFnumber(&_18c,1.5f*_218.z,.01f);
    float yaw;__builtin_memcpy(&yaw,_15c,sizeof yaw);
    dd_rescue_cam::polar(_200,mCameraPos,_18c,_1ac,yaw);dd_rescue_cam::view(*this);
}
void KartCam::InitDropRescueView(){
    if(!mTargetBody||!mTargetBody->getRescue()||!GetKartCtrl())return;
    _184=_1a4=_164=_1c0=0.f;_e6=0;SetFovyData();
    auto r=mTargetBody->getRescue();auto z=dd_rescue_cam::rescueAxis(*r);
    mCameraLookPos=dd_rescue_cam::anchor(*r,z);_218.y=-1.744439959526062f;_218.x=.17444400489330292f;_218.z=380.f;
    dd_rescue_cam::polar(mCameraLookPos,_200,_218.z,_218.x,_218.y+float(__builtin_atan2(double(z.x),double(z.z))));
    _200.y-=700.f;mCameraPos.y=_200.y;dd_rescue_cam::view(*this);
}
void KartCam::DropRescueView(){
    if(!mTargetBody||!mTargetBody->getRescue()||!GetKartCtrl())return;
    using namespace dd_rescue_cam;auto r=mTargetBody->getRescue();V z=rescueAxis(*r);const float step=.013955519534647465f;
    if(r->_75[1]==4){
        auto f=focus(*this,true);mCameraLookPos.y+=f.y-mCameraLookPos.y;
        _218.y=GetKartCtrl()->fcnvge(_218.y,0.f,step,step);
        GetKartCtrl()->ChaseFnumber(&_218.z,mTargetBody->_4e4,.7f);GetKartCtrl()->ChaseFnumber(&_218.x,_1ac,.5f);
        polar(mCameraLookPos,mCameraPos,_218.z,_218.x,_218.y+float(__builtin_atan2(double(z.x),double(z.z))));
        _200.y=float(double(.2f)*(mCameraPos.y-_200.y)+_200.y);mCameraPos.y=_200.y;_200.x=mCameraPos.x;_200.z=mCameraPos.z;
        auto d=mCameraLookPos;d-=_200;_18c=mag(d);_164=0;
    }else{
        mCameraLookPos=anchor(*r,z);_218.y=GetKartCtrl()->fcnvge(_218.y,0.f,step,step);
        polar(mCameraLookPos,mCameraPos,_218.z,_218.x,_218.y+float(__builtin_atan2(double(z.x),double(z.z))));
        mCameraPos.y=_200.y;
    }
    view(*this);
}
void KartCam::LaunchView(){if(!mTargetBody)return;dd_rescue_cam::chaseAim(*this,true,.8f);dd_rescue_cam::view(*this);}
void KartCam::LandView(){if(!mTargetBody)return;dd_rescue_cam::chaseAim(*this,true,.8f);dd_rescue_cam::view(*this);}
void KartCam::InitPipeView(){
    if(!mTargetBody||!GetKartCtrl())return;
    _184=_1a4=_164=0.f;_1b8=3.14f;SetFovyData();_1c0=_1c4=_1c8=_1a0=0.f;_e6=0;dd_rescue_cam::pipe(*this);
}
void KartCam::PipeView(){if(mTargetBody&&GetKartCtrl())dd_rescue_cam::pipe(*this);}
// KartCam::InitOutView ends by initializing this secondary rear-view orbit.
// Two fields can be shared by several karts, but all 21 table entries are
// addressed by the original kart ID (8036DAFC), including Parade Kart.
void KartCam::InitRaceBackView(){
    auto b=mTargetBody;if(!b||!GetKartCtrl()||unsigned(b->mIdx)>=21)return;
    static const short values[8][2]={{-140,200},{-140,230},{-120,210},{-120,190},{-130,190},{-130,170},{-130,260},{-120,220}};
    static const u8 index[21]={0,1,2,3,4,5,6,7,0,5,2,3,4,5,0,5,3,3,0,0,0};
    const short* set=values[index[b->mIdx]];_1cc=.34888800978660583f;
    _260.set(b->mPlayerPosMtx[0][3],b->mPlayerPosMtx[1][3]-(_17c+set[0]),b->mPlayerPosMtx[2][3]);
    dd_rescue_cam::polar(_260,_254,float(set[1]),_1cc,float(__builtin_atan2(double(b->_308.x),double(b->_308.z))));
}

#if defined(__arm__) && defined(__VFP_FP__)
__asm__(".set memset,ddLocalSpanFill");
#endif
