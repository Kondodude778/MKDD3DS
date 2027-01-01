// DD_J311
extern "C" {extern int ddPilot,ddCinema,ddHideTop,ddBattle,ddWantAuto; extern unsigned ddEdges; void ddARMStart(int);}
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartBody.h"
#include "Sato/ItemObjMgr.h"
#include "Yamamoto/KartAnime.h"
extern "C" bool ddTryRetailPipe(class KartBody*);
extern "C" bool ddTryRetailCannon(class KartBody*);
extern "C" bool ddTryRetailRescue(KartBody*);
extern "C" bool ddTryRetailRescueObject(KartBody*);
#include "Yamamoto/KartItem.h"

#include "JSystem/JAudio/JASFakeMatch2.h"

// comments inside functions are inline functions being called in that function























bool KartItem::IsChanging() {}

void KartItem::DoTurtleReleaseDir(int, int) {}

void KartItem::DoBananaReleaseDir() {}

void KartItem::DoTurtleReleaseDynamicDir(unsigned long) {}

void KartItem::DoBananaReleaseDynamicDir() {}

void KartItem::TeamRobItm() {}

void KartItem::SuspendItem() {}

void KartItem::CheckOtherAnime(){
    KartBody *b;__builtin_memcpy(&b,_0,sizeof(b));if(!b)return;
    auto ctrl=GetKartCtrl();auto im=GetItemObjMgr();if(!ctrl||!im)return;
    int k=b->mMynum;auto an=ctrl->getKartAnime(k);if(!an)return;
    auto held=im->getKartEquipItem(k);__builtin_memcpy(an->_0,&held,sizeof(held)); // 802BBB2C
    if(!b->getChecker()->CheckCrash())return;
    // The second CheckCrash and repeated getters have no writes for valid k.
    if(!(an->mFlags&1)&&!(b->mCarStatus&0x80))an->mFlags&=~8ULL;
    b->_57c&=~9u;
}

void KartItem::DoOtherAnime() {}







// PAL 802acbf4, 802bb880, 802bb960, 802bba0c, 802bbaa0.
// Required geometry arrives from the actual item chain; never invent a node.
#include <stdint.h>
#include <math.h>
extern "C" double fma(double,double,double);
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/KartGame.h"
#include "Yamamoto/KartItem.h"
#include "Yamamoto/KartStrat.h"
#include "Yamamoto/KartSound.h"
#include "Yamamoto/KartAnime.h"
#include "Sato/ItemObjMgr.h"
#include "Sato/ItemWanWan.h"
extern "C" void ddWanwanDelta(ItemObj*,JGeometry::TVec3f*);
extern "C" void ddWanwanMotion(ItemObj*,JGeometry::TVec3f*);
extern "C" unsigned ddWanwanPullPhaseByte(ItemObj*);
extern "C" bool ddWanwanReverseThrow(ItemObj*);
extern "C" void ddWanwanSeparate(ItemObj*);
extern "C" bool ddWanwanFirstNode(const ItemWanWanObj*,JGeometry::TVec3f*);
extern "C" float ddWanwanChainLength(const ItemWanWanObj*);
namespace ddtow {
static int32_t FCTIWZ(double d){if(d!=d||d<=-2147483648.)return INT32_MIN;if(d>=2147483647.)return INT32_MAX;return(int32_t)d;}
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
struct CPU{uint32_t r[32];union{uint64_t u;double d;} f[32];double ps1[32];uint32_t lr,ctr;uint8_t cr[8]; JGeometry::TVec3f motion,delta;bool hasNode;};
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
static void fn_80209A00(CPU*c){R(3)=p32(SELF(ItemObjMgr)->getKartEquipItem(R(4)));}
static void fn_8020B2E4(CPU*c){R(3)=p32(ItemObjMgr::getItemWanWanObj(SELF(ItemObj)));}
static void fn_80222BD8(CPU*c){c->f[1].d=ddWanwanChainLength(SELF(ItemWanWanObj));}
static void fn_80222C3C(CPU*c){c->hasNode=ddWanwanFirstNode(SELF(ItemWanWanObj),p<JGeometry::TVec3f>(R(4)));}
static void fn_802A8AAC(CPU*c){SELF(KartStrat)->DoMotor(MotorManager::MotorType(R(4)));}
static void fn_802A8B14(CPU*c){SELF(KartStrat)->DoPowerMotor(c->f[1].d,R(4),R(5));}
static void fn_802B14A0(CPU*c){R(3)=p32(SELF(KartCtrl)->GetDriveCont(R(4)));}
static void fn_802BB880(CPU*c){SELF(KartItem)->ReleseWanWan();}
static void fn_802BBAA0(CPU*c){R(3)=SELF(KartItem)->IsMyItem();}
static void fn_802BD7C4(CPU*c){SELF(KartSound)->DoWanWanStopSound();}
static void fn_802BD9F0(CPU*c){SELF(KartSound)->DoKartsetSeSound(R(4));}
static void fn_802ACBF4(CPU*);
static void fn_802A3BFC(CPU*);
static void fn_802A4F8C(CPU*);
static void fn_802A29C8(CPU*);
static void fn_80298B1C(CPU*);
static void fn_802B1AE8(CPU*);
static void fn_800A9740(CPU*);
static void fn_800AA04C(CPU*);
static void fn_800AA4A0(CPU*);
static void fn_800AA504(CPU*);
static void fn_802ACBF4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-240); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)244), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)224); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)208); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)192); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 26, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[25].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 25, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[24].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 24, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)92); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); } 
c->r[31] = LD32(c->r[3]);
c->r[28] = c->r[3];
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[3] = 0x1000u;
c->r[30] = LD8((c->r[31] + (uint32_t)1459));
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[31] + (uint32_t)700); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)696); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)692); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802AD1C8; }
c->r[3] = LD32((c->r[31] + (uint32_t)244));
c->lr = 0x802ACC90u; fn_802BBAA0(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802ACD18; }
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = 0xFFFFEFFFu;
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[3] = 0xFFFFFFFFu;
c->r[0] = c->r[5] & c->r[0];
c->r[6] = ROTL(c->r[30], 2) & 0xFFFFFFFCu;
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[3] = c->r[4] & c->r[3];
c->r[0] = 0x1000000u;
ST32((c->r[31] + (uint32_t)1396), c->r[3]); 
c->r[3]=p32(GetKartCtrl());
{ uint32_t x = c->r[3], y = c->r[6], r = x + y; c->r[3] = r; }
c->r[5] = LD32((c->r[3] + (uint32_t)128));
c->r[4] = LD32((c->r[5] + (uint32_t)16));
c->r[0] = c->r[4] | c->r[0];
ST32((c->r[5] + (uint32_t)16), c->r[0]); 
c->r[0]=p32(GetKartCtrl());
{ uint32_t x = c->r[0], y = c->r[6], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802ACCE8u; fn_802BD7C4(c);
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[4] = 0x4u;
c->lr = 0x802ACCF4u; fn_802A8AAC(c);
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3] = 0x10000u;
c->r[5]=p32(GetKartCtrl());
c->r[4] = c->r[3] + (uint32_t)124;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802ACD14u; fn_802BD9F0(c);
goto L_802AD1C8;
L_802ACD18:
c->r[3]=p32(GetItemObjMgr());
c->r[4] = c->r[30];
c->lr = 0x802ACD24u; fn_80209A00(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802AD1C8; }
c->r[0]=p<ItemObj>(c->r[3])->getKind();
c->cr[0] = CMPU(c->r[0], 0x7u);
if ((!CRB(2))) { goto L_802AD1C8; }
c->lr = 0x802ACD3Cu; fn_8020B2E4(c);
c->r[0] = c->r[3];
c->r[3]=p32(GetKartCtrl());
c->r[29] = c->r[0];
c->r[4] = c->r[30];
c->lr = 0x802ACD50u; fn_802B14A0(c);
c->r[30] = c->r[3];
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->lr = 0x802ACD5Cu; fn_802A4F8C(c);
ddWanwanMotion(p<ItemObj>(c->r[29]),&c->motion);c->f[1].d=c->motion.x;c->ps1[1]=c->motion.y;
c->r[3] = c->r[1] + (uint32_t)32;
c->f[0].d=c->ps1[0]=c->motion.z;
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->lr = 0x802ACD74u; fn_800AA4A0(c);
c->f[29].u = c->f[1].u;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[29].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802AD1C8; }
c->r[3] = c->r[29];
c->r[4] = c->r[1] + (uint32_t)68;
c->lr = 0x802ACD94u; fn_80222C3C(c); if(!c->hasNode)return;
{ uint32_t ea = (c->r[31] + (uint32_t)460); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[31] + (uint32_t)444); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)428); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ double v0 = (double)(float)(c->f[4].d - c->f[1].d), v1 = (double)(float)(c->ps1[4] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
c->lr = 0x802ACDD4u; fn_800AA4A0(c);
c->f[30].u = c->f[1].u;
c->r[3] = c->r[29];
c->lr = 0x802ACDE0u; fn_80222BD8(c);
c->f[31].u = c->f[1].u;
c->r[27] = 0x0u;
c->cr[0] = FCMP(c->f[30].d, c->f[31].d);
if ((!CRB(1))) { goto L_802ACF44; }
{ double v = (double)(float)(c->f[30].d - c->f[31].d); c->f[24].d = v; c->ps1[24] = v;  }
c->f[0].d = c->ps1[0] = 0x1.2c00000000000p+7;
c->cr[0] = FCMP(c->f[24].d, c->f[0].d);
if ((!CRB(1))) { goto L_802ACE1C; }
c->r[3] = LD32((c->r[31] + (uint32_t)244));
c->lr = 0x802ACE08u; fn_802BB880(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)700); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)696); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)692); STF32(ea, c->f[0].d); } 
goto L_802AD1C8;
L_802ACE1C:
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
c->cr[0] = FCMP(c->f[24].d, c->f[0].d);
if ((!CRB(1))) { goto L_802ACE90; }
c->f[0].d = c->ps1[0] = 0x1.b000000000000p+4;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+3;
{ double v = (double)(float)(c->f[24].d / c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
if ((!CRB(1))) { goto L_802ACE4C; }
c->f[2].u = c->f[1].u;
L_802ACE4C:
c->r[0] = LD8((c->r[28] + (uint32_t)9));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802ACE7C; }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[2].d);
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+0;
c->r[5] = 0x0u;
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[0].u); } 
c->r[4] = LD32((c->r[1] + (uint32_t)84));
c->lr = 0x802ACE74u; fn_802A8B14(c);
c->r[0] = 0x10u;
ST8((c->r[28] + (uint32_t)9), c->r[0]); 
L_802ACE7C:
c->r[3] = LD8((c->r[28] + (uint32_t)9));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802ACE90; }
c->r[0] = c->r[3] + (uint32_t)-1;
ST8((c->r[28] + (uint32_t)9), c->r[0]); 
L_802ACE90:
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)692); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)696); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)700); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)692); psq_load(c, ea, 2, 0, 0); }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)700); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[26].d, c->f[26].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[26], c->ps1[26], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802ACF2C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802ACEF0; }
c->f[28].u = c->f[4].u;
goto L_802ACF14;
L_802ACEF0:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[28].u = c->f[0].u;
L_802ACF14:
{ uint32_t ea = (c->r[31] + (uint32_t)692); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)700); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)692); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)700); psq_store(c, ea, 0, 1, 0); } 
L_802ACF2C:
{ uint32_t ea = (c->r[31] + (uint32_t)692); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)700); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[24].d), v1 = (double)(float)(c->ps1[1] * c->f[24].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[24].d), v1 = (double)(float)(c->ps1[0] * c->f[24].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)692); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)700); psq_store(c, ea, 0, 1, 0); } 
L_802ACF44:
c->cr[0] = FCMP(c->f[30].d, c->f[31].d);
if ((!CRB(1))) { goto L_802ACF50; }
c->r[27] = 0x1u;
L_802ACF50:
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[25].d, c->f[25].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[25], c->ps1[25], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802ACFD4; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802ACF98; }
c->f[27].u = c->f[4].u;
goto L_802ACFBC;
L_802ACF98:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[27].u = c->f[0].u;
L_802ACFBC:
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 0, 1, 0); } 
L_802ACFD4:
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[4] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 1, 0, 0); } 
c->f[1].d = c->ps1[1] = 0x1.99999a0000000p-1;
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x802ACFF4u; fn_802A3BFC(c);
c->f[0].d = c->ps1[0] = 0x1.147ae20000000p+1;
c->r[3] = c->r[31] + (uint32_t)272;
c->f[1].d = c->ps1[1] = 0x1.9000000000000p+7;
c->r[4] = c->r[1] + (uint32_t)56;
{ double v = (double)(float)(c->f[0].d * c->f[29].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1004); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
c->lr = 0x802AD028u; fn_800AA04C(c);
c->r[0] = c->r[27] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802AD0B4; }
{ uint32_t ea = (c->r[31] + (uint32_t)932); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[31] + (uint32_t)776); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)68;
{ double v = (double)(float)(c->f[29].d * c->f[1].d); c->f[24].d = v; c->ps1[24] = v;  }
c->r[5] = c->r[1] + (uint32_t)32;
{ double v = (double)(float)(c->f[0].d * c->f[24].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)780); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[24].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)784); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[24].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->lr = 0x802AD070u; fn_80298B1C(c);
c->f[0].d = c->ps1[0] = 0x1.99999a0000000p-4;
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[31] + (uint32_t)764); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)68;
{ double v = (double)(float)(c->f[0].d * c->f[24].d); c->f[0].d = v; c->ps1[0] = v;  }
c->r[5] = c->r[1] + (uint32_t)32;
c->f[2].u = c->f[0].u ^ 0x8000000000000000ull;
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)768); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)772); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->lr = 0x802AD0B0u; fn_80298B1C(c);
goto L_802AD0F4;
L_802AD0B4:
{ uint32_t ea = (c->r[31] + (uint32_t)932); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[31] + (uint32_t)776); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)68;
c->f[1].u = c->f[1].u ^ 0x8000000000000000ull;
c->r[5] = c->r[1] + (uint32_t)32;
{ double v = (double)(float)(c->f[29].d * c->f[1].d); c->f[24].d = v; c->ps1[24] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[24].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)780); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[24].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)784); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[24].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->lr = 0x802AD0F4u; fn_80298B1C(c);
L_802AD0F4:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[3] = c->r[31] + (uint32_t)272;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
c->r[4] = c->r[1] + (uint32_t)56;
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[1].d); } 
c->r[5] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
c->lr = 0x802AD118u; fn_800AA04C(c);
c->f[1].d=c->ps1[1]=c->r[30]?p<KartGamePad>(c->r[30])->getMainStickX():0.0f;
c->r[4] = c->r[1] + (uint32_t)44;
ddWanwanDelta(p<ItemObj>(c->r[29]),&c->delta);c->f[0].d=c->ps1[0]=c->delta.x;
c->r[5] = c->r[1] + (uint32_t)20;
c->f[2].d = c->ps1[2] = 0x1.4000000000000p+3;
c->r[6] = c->r[31] + (uint32_t)272;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3]=p32(GetKartCtrl());
c->f[0].d=c->ps1[0]=c->delta.y;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
c->f[24].u = c->f[1].u ^ 0x8000000000000000ull;
c->f[0].d=c->ps1[0]=c->delta.z;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
c->lr = 0x802AD154u; fn_802A29C8(c);
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d = c->ps1[2] = 0x1.4000000000000p+6;
c->f[1].u = c->f[0].u ^ 0x8000000000000000ull;
c->f[0].d = c->ps1[0] = 0x1.e000000000000p+4;
{ double v = (double)(float)(fma(c->f[2].d, c->f[1].d, c->f[24].d)); c->f[24].d = v; c->ps1[24] = v;  }
c->cr[0] = FCMP(c->f[24].d, c->f[0].d);
if ((!CRB(1))) { goto L_802AD174; }
c->f[24].u = c->f[0].u;
L_802AD174:
c->f[0].d = c->ps1[0] = -0x1.e000000000000p+4;
c->cr[0] = FCMP(c->f[24].d, c->f[0].d);
if ((!CRB(0))) { goto L_802AD184; }
c->f[24].u = c->f[0].u;
L_802AD184:
{ uint32_t ea = (c->r[31] + (uint32_t)932); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[31] + (uint32_t)752); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)68;
{ double v = (double)(float)(c->f[24].d * c->f[1].d); c->f[24].d = v; c->ps1[24] = v;  }
c->r[5] = c->r[1] + (uint32_t)32;
{ double v = (double)(float)(c->f[0].d * c->f[24].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)756); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[24].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)760); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[24].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->lr = 0x802AD1C0u; fn_80298B1C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)976); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)968); STF32(ea, c->f[0].d); } 
L_802AD1C8:
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)224); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)208); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[26].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 25, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[25].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 24, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[24].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)92); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
c->r[0] = LD32((c->r[1] + (uint32_t)244));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)240;
RET();
}
static void fn_802A3BFC(CPU* c) {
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
ST32((c->r[1] + (uint32_t)108), c->r[31]); 
c->r[31] = LD32(c->r[3]);
;
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[10].d = v; c->ps1[10] = v; }
c->f[5].u = c->f[1].u;
{ uint32_t ea = (c->r[31] + (uint32_t)308); double v = LDF32(ea); c->f[11].d = v; c->ps1[11] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)276); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[9].d = v; c->ps1[9] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[6].d); } 
c->f[6].d = c->ps1[6] = 0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[7].d); } 
c->f[7].d = c->ps1[7] = 0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[11].d); } 
{ double v = (double)(float)(c->f[7].d * c->f[6].d); c->f[6].d = v; c->ps1[6] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)312); double v = LDF32(ea); c->f[12].d = v; c->ps1[12] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); double v = LDF32(ea); c->f[11].d = v; c->ps1[11] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)280); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[10].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[9].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 9, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[7].d); } 
{ double v0 = (double)(float)(c->f[9].d * c->f[9].d), v1 = (double)(float)(c->ps1[9] * c->ps1[9]); c->f[9].d = v0; c->ps1[9] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[11].d); } 
{ double v0 = (double)(float)(fma(c->f[8].d, c->f[8].d, c->f[9].d)), v1 = (double)(float)(fma(c->ps1[8], c->ps1[8], c->ps1[9])); c->f[10].d = v0; c->ps1[10] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[12].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[8].d); } 
{ double v0 = (double)(float)(c->f[10].d + c->ps1[9]), v1 = (double)(float)(c->ps1[9]); c->f[10].d = v0; c->ps1[10] = v1;  }
c->cr[0] = FCMP(c->f[10].d, c->f[6].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A3CFC; }
c->f[6].d = c->ps1[6] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[10].d, c->f[6].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A3CC0; }
c->f[13].u = c->f[10].u;
goto L_802A3CE4;
L_802A3CC0:
{ double v = 1.0 / sqrt(c->f[10].d); c->f[9].d = v;  }
c->f[8].d = c->ps1[8] = 0x1.0000000000000p-1;
c->f[6].d = c->ps1[6] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[9].d; c->f[9].d = v; c->ps1[9] = v;  }
{ double v = (double)(float)(c->f[9].d * c->f[9].d); c->f[7].d = v; c->ps1[7] = v;  }
{ double v = (double)(float)(c->f[8].d * c->f[9].d); c->f[8].d = v; c->ps1[8] = v;  }
{ double v = (double)(float)(-fma(c->f[10].d, c->f[7].d, -c->f[6].d)); c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(c->f[8].d * c->f[6].d); c->f[6].d = v; c->ps1[6] = v;  }
c->f[13].u = c->f[6].u;
L_802A3CE4:
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 7, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 6, 1, 0); }
{ double v0 = (double)(float)(c->f[7].d * c->f[13].d), v1 = (double)(float)(c->ps1[7] * c->f[13].d); c->f[7].d = v0; c->ps1[7] = v1;  }
{ double v0 = (double)(float)(c->f[6].d * c->f[13].d), v1 = (double)(float)(c->ps1[6] * c->f[13].d); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 7, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 6, 1, 0); } 
L_802A3CFC:
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
;
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 7, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[6].d); } 
{ double v0 = (double)(float)(c->f[7].d * c->f[5].d), v1 = (double)(float)(c->ps1[7] * c->f[5].d); c->f[10].d = v0; c->ps1[10] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 6, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 7, 0, 0); } 
{ double v0 = (double)(float)(c->f[6].d * c->f[5].d), v1 = (double)(float)(c->ps1[6] * c->f[5].d); c->f[8].d = v0; c->ps1[8] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 5, 0, 0); }
{ double v0 = (double)(float)(c->f[10].d * c->f[0].d), v1 = (double)(float)(c->ps1[10] * c->f[0].d); c->f[12].d = v0; c->ps1[12] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 10, 0, 0); } 
c->f[6].d = c->ps1[6] = 0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 8, 1, 0); } 
{ double v0 = (double)(float)(c->f[5].d + c->f[12].d), v1 = (double)(float)(c->ps1[5] + c->ps1[12]); c->f[8].d = v0; c->ps1[8] = v1;  }
c->f[5].d = c->ps1[5] = 0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[11].d = v; c->ps1[11] = v; }
{ double v = (double)(float)(c->f[6].d * c->f[5].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 7, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[11].d); } 
{ double v0 = (double)(float)(c->f[8].d * c->f[8].d), v1 = (double)(float)(c->ps1[8] * c->ps1[8]); c->f[9].d = v0; c->ps1[9] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 6, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 10, 0, 0); } 
{ double v0 = (double)(float)(c->f[6].d * c->f[0].d), v1 = (double)(float)(c->ps1[6] * c->f[0].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 10, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[11].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 12, 0, 0); } 
{ double v0 = (double)(float)(c->f[7].d + c->f[0].d), v1 = (double)(float)(c->ps1[7] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 12, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 8, 0, 0); } 
{ double v0 = (double)(float)(fma(c->f[3].d, c->f[3].d, c->f[9].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[3], c->ps1[9])); c->f[7].d = v0; c->ps1[7] = v1;  }
{ double v0 = (double)(float)(c->f[7].d + c->ps1[9]), v1 = (double)(float)(c->ps1[9]); c->f[7].d = v0; c->ps1[7] = v1;  }
c->cr[0] = FCMP(c->f[7].d, c->f[5].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A3DF4; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[7].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A3DB8; }
c->f[1].u = c->f[7].u;
goto L_802A3DDC;
L_802A3DB8:
{ double v = 1.0 / sqrt(c->f[7].d); c->f[6].d = v;  }
c->f[5].d = c->ps1[5] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[6].d; c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(c->f[6].d * c->f[6].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[6].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(-fma(c->f[7].d, c->f[3].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[1].u = c->f[0].u;
L_802A3DDC:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[1].d), v1 = (double)(float)(c->ps1[3] * c->f[1].d); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[1].d), v1 = (double)(float)(c->ps1[0] * c->f[1].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
L_802A3DF4:
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)280); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)312); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 3, 0, 0); }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[3])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A3E90; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A3E54; }
c->f[2].u = c->f[5].u;
goto L_802A3E78;
L_802A3E54:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v;  }
c->f[3].d = c->ps1[3] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[2].u = c->f[0].u;
L_802A3E78:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[2].d), v1 = (double)(float)(c->ps1[1] * c->f[2].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[2].d), v1 = (double)(float)(c->ps1[0] * c->f[2].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
L_802A3E90:
c->r[3] = c->r[1] + (uint32_t)68;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)80;
c->lr = 0x802A3EA0u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[29].d, c->f[29].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[29], c->ps1[29], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A3F24; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A3EE8; }
c->f[31].u = c->f[4].u;
goto L_802A3F0C;
L_802A3EE8:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802A3F0C:
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 0, 1, 0); } 
L_802A3F24:
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)56;
c->r[4] = c->r[1] + (uint32_t)80;
c->r[5] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)304); STF32(ea, c->f[0].d); } 
c->lr = 0x802A3F4Cu; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802A3FD0; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802A3F94; }
c->f[30].u = c->f[4].u;
goto L_802A3FB8;
L_802A3F94:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802A3FB8:
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
L_802A3FD0:
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31] + (uint32_t)272;
c->r[4] = c->r[31] + (uint32_t)320;
{ uint32_t ea = (c->r[31] + (uint32_t)276); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)308); STF32(ea, c->f[0].d); } 
c->lr = 0x802A3FF4u; fn_800A9740(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802A4000u; fn_802B1AE8(c);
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
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[28].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)180));
c->r[31] = LD32((c->r[1] + (uint32_t)108));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)176;
RET();
}
static void fn_802A4F8C(CPU* c) {
c->r[6] = LD32(c->r[3]);
c->r[3] = 0x10000u;
c->r[4] = 0x0u;
c->r[0] = LD32((c->r[6] + (uint32_t)1396));
c->r[5] = LD32((c->r[6] + (uint32_t)1392));
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802A4FC0; }
c->r[0] = 0xFu;
ST8((c->r[6] + (uint32_t)1461), c->r[0]); 
L_802A4FC0:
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
RET();
}
static void fn_802A29C8(CPU* c) {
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
static void fn_80298B1C(CPU* c) {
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
static void fn_802B1AE8(CPU* c) {
c->f[1].d = c->ps1[1] = 0x1.e000000000000p+5;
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
static void fn_800AA04C(CPU* c) {
{ uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)16); psq_load(c, ea, 8, 0, 0); }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 9, 0, 0); }
{ double v0 = (double)(float)(c->f[8].d * c->f[0].d), v1 = (double)(float)(c->ps1[8] * c->ps1[0]); c->f[10].d = v0; c->ps1[10] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 6, 1, 0); } 
{ double v0 = (double)(float)(fma(c->f[9].d, c->f[1].d, c->f[10].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[1], c->ps1[10])); c->f[11].d = v0; c->ps1[11] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[11].d + c->ps1[11]), v1 = (double)(float)(c->ps1[12]); c->f[12].d = v0; c->ps1[12] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)40); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[0].d), v1 = (double)(float)(c->ps1[2] * c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 12, 1, 0); } 
{ double v0 = (double)(float)(fma(c->f[3].d, c->f[1].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[1], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[5]), v1 = (double)(float)(c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 6, 1, 0); } 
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
{ double v = 1.0 / sqrt(c->f[1].d); c->f[0].d = v;  }
c->f[3].d = c->ps1[3] = 0x1.8000000000000p+1;
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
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
static __attribute__((noinline)) void run(KartGame*g){
    alignas(16) uint8_t stk[1200];CPU c={};c.r[1]=p32(stk+sizeof(stk)-32);c.r[3]=p32(g);fn_802ACBF4(&c);
}
static KartBody* owner(KartItem* i){KartBody*b;__builtin_memcpy(&b,i,sizeof b);return b;}
static void clear(KartBody*b){
    b->mCarStatus&=~0x1000ULL;
    GetKartCtrl()->getKartAnime(b->mMynum)->mFlags|=0x1000000ULL;
    GetKartCtrl()->getKartSound(b->mMynum)->DoWanWanStopSound();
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
__attribute__((noinline)) void KartGame::DoWanWan(){
    // Original clears this accumulator every tick, including all non-baby karts.
    if(!(mBody->mCarStatus&0x1000)){mBody->_2b4.zero();return;}
    ddtow::run(this);
}
__attribute__((noinline)) bool KartItem::IsMyItem(){
    auto b=ddtow::owner(this);auto obj=GetItemObjMgr()->getKartEquipItem(b->mMynum);
    auto w=obj?ItemObjMgr::getItemWanWanObj(obj):nullptr;
    return w&&ddWanwanPullPhaseByte(w)!=1;
}
__attribute__((noinline)) void KartItem::ReleseWanWan(){
    auto b=ddtow::owner(this);auto mgr=GetItemObjMgr();
    auto obj=mgr->getKartEquipItem(b->mMynum,mgr->getNowTandemDriverNum(b->mMynum));
    if(!(b->mCarStatus&0x1000)||!obj||obj->getKind()!=7)return;
    ddWanwanSeparate(obj);ddtow::clear(b);
}
__attribute__((noinline)) bool KartItem::CompulsionReleseWanWan(){
    auto b=ddtow::owner(this);auto mgr=GetItemObjMgr();
    auto obj=mgr->getKartEquipItem(b->mMynum,mgr->getNowTandemDriverNum(b->mMynum));
    return (b->mCarStatus&0x1000)&&obj&&obj->getKind()==7&&ddWanwanReverseThrow(obj);
}
__attribute__((noinline)) void KartItem::KillWanWan(){auto b=ddtow::owner(this);if(b->mCarStatus&0x1000)ddtow::clear(b);}

// Single GP. PAL 802badc4, 802bc378, 802bc998, 802bcd2c.
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/KartGame.h"
#include "Yamamoto/KartCheck.h"
#include "Yamamoto/KartAnime.h"
#include "Yamamoto/KartStrat.h"
#include "Yamamoto/KartSound.h"
#include "Osako/kartPad.h"
#include "Sato/ItemObjMgr.h"
#include "Sato/GeographyObj.h"
#include "Sato/JPEffectPerformer.h"

static KartBody *itemOwner(KartItem *item){
    KartBody *b;
    __builtin_memcpy(&b,item->_0,sizeof b);
    return b;
}
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/KartChecker.h"
// PAL 802BADF0. Item byte 8 is also read by KartCtrl::HaveRabbit.
void KartItem::DoRabbit(){
    auto b=itemOwner(this);
    auto race=RaceMgr::getManager();
    if(!b||!race||race->getRaceMode()!=ESCAPE_BATTLE)return;
    auto checker=race->getKartChecker(b->mMynum);
    bool have=checker&&checker->isRabbit();
    if(have&&!_0[8]){
        auto sound=GetKartCtrl()->getKartSound(b->mMynum);
        if(sound&&b->mDriverModels[1])sound->DoDriverVoice(8);
    }
    _0[8]=have?1:0;
}
void KartItem::Init(int k){
    auto b=GetKartCtrl()->getKartBody(k);
    __builtin_memset(_0,0,sizeof _0);
    __builtin_memcpy(_0,&b,sizeof b);
}
// PAL 802BBD04..802BC2B4, including type switch at 8036BEC8.
static inline bool ddBackKind126(unsigned kind){
    const unsigned backKinds=(1u<<3)|(1u<<4)|(1u<<5)|(1u<<6)|(1u<<10)|(1u<<12)|(1u<<14)|(1u<<15)|(1u<<18);
    return kind<32&&((backKinds>>kind)&1);
}
extern "C" bool ddHeldBack126(ItemObj* o){
    if(!o||!ddBackKind126(o->getKind()))return false;
    int st=o->getState();return st!=5&&st!=7&&st!=9;
}
extern "C" bool ddMirrorM1(int);
extern "C" { DriverModel *requestedM1=nullptr; }
extern "C" __attribute__((noinline)) bool ddUpdateItemFacing(KartBody*b,ItemObj*o){
    auto ctrl=GetKartCtrl();int k=b->mMynum;auto a=ctrl->getKartAnime(k);auto pad=ctrl->getKartPad(k);
    auto back=b->mDriverModels[0];if(!back||!a||!pad)return true;
    u64 &q=a->mFlags;
    if((q&1)||(b->mCarStatus&0x80)){b->_57c&=~9u;return false;}
    int st=o?o->getState():7;unsigned kind=o?o->getKind():0;
    bool turns=ddBackKind126(kind);
    const bool special=(st==9||st==5);
    // Use the ordinary facing queue. No fabricated item, seat change or throw.
    if(!k&&((b->mCarStatus&(0x81ULL<<32))||(q&0x01800000u))&&
       requestedM1==back&&!ddHeldBack126(o))return true;
    if(!k&&(q&(u64(2)<<32))&&requestedM1==back&&!ddHeldBack126(o)){
        q&=~u64(0xc);
        return true;
    }
    const bool askM1=k==0&&ddMirrorM1(0);
    const bool releaseM1=k==0&&requestedM1==back&&!askM1;
    if(!k&&requestedM1!=back)requestedM1=nullptr;
    if(!askM1&&!releaseM1&&o&&st!=7&&!turns&&!special)return true;
    if(!o||st==7||special)pad->_51=0;
    auto field=[&](unsigned off){int n;__builtin_memcpy(&n,(const u8*)back+off,4);return n;};
    const int state=field(0xa8),prior=field(0x4fc);
    // Original IsDamage(801BF2C8) is not synonymous with a clip ever having played.
    bool damage=field(0xdc)||(state>=0x25&&state<0x31)||state==0x6a||state==0x6b||
                state==0x6e||state==0x75||(state==0x6f&&prior==0x75);
    bool floating=state>=0x45&&state<=0x4c,thrown=state>=9&&state<=20;
    auto dm=b->getDamage();unsigned d=dm?dm->mFlags:0;
    if(askM1){
        if(!damage&&!thrown&&!a->IsMove(k)&&!a->IsSit(k)&&
           (!(q&~u64(0x1800010c))||
             ((a->IsDrift(k)||a->IsDriftStart(k))&&!(q&~u64(0x1840218c))))&&!a->IsBackAnime(k)){
            q=(q|8)&~u64(0x104);requestedM1=back;
        }
        return true;
    }
    if(releaseM1&&!damage&&!floating&&!thrown&&!(d&0x48))requestedM1=nullptr;
    if(o&&st!=7&&turns){
        if(special){b->_57c&=~15u;return true;}
        if((d&0x40)||a->IsSit(k)||floating||a->IsMove(k)||damage)return true;
        if(!a->IsBackAnime(k))q=(q|8)&~u64(0x104);
        q&=~u64(4);
    }else{
        // A non-turning item in an ordinary equipped state returned above.
        // Special/non-turning items do not test Float at this site.
        bool other=o&&st!=7&&!turns&&special;
        if(!(damage||(d&0x48)||thrown||(!other&&floating))){
            if(a->IsBackAnime(k))q=(q|4)&~u64(0x108);
            q&=~u64(8);
        }
        if(other)b->_57c&=~15u;
    }
    return true;
}
void KartItem::DoItem(){
    auto b=itemOwner(this);
    if(!b||b->getChecker()->CheckCrash())return;
    auto pad=GetKartCtrl()->getKartPad(b->mMynum);
    if(ddUpdateItemFacing(b,GetItemObjMgr()->getKartEquipItem(b->mMynum))){
    if(pad->_51)--pad->_51;
    if(pad->_52)--pad->_52;
    if(pad->_50&1){
        if(pad->_4C)--pad->_4C;
        else{
            pad->_50&=~1u;
            b->_57c&=~9u;
            auto gold=reinterpret_cast<ItemObj*>(pad->_54);
            pad->_54=0;
            for(int seat=0;seat<2;++seat)
                if(gold&&gold==GetItemObjMgr()->getKartEquipItem(b->mMynum,seat)&&gold->getKind()==12)
                    gold->setStateDisappear(true);
        }
    }
    }
    // PAL 802BCD5C..802BCE58. The front controller's item edge
    // passes its item to an empty passenger slot only in tag mode.
    if((b->mGameStatus&1)&&pad){
        int k=b->mMynum;
        auto ctrl=GetKartCtrl();
        auto drive=ctrl->GetDriveCont(k);
        if(drive&&drive->testTrigger(pad->mItemMask)){
            auto mgr=GetItemObjMgr();
            u8 rear=mgr->getNowTandemDriverNum(k);
            if(mgr->getKartEquipItem(k,u8(rear^1))&&!mgr->getKartEquipItem(k,rear)){
                auto sound=ctrl->getKartSound(k);
                if(sound&&b->mDriverModels[1])sound->DoDriverVoice(0x22);
                mgr->transferPartnerOfItem(k,true);
            }
        }
    }
    DoTandemItemAnime();
    DoTandemItemRelease();
}
extern "C" s16 ddThrowY237;
extern "C" class KartCam *ddClassic236;
extern bool ddClassicInput236,ddRear163,ddM1Visible,ddModern163;
// Return direction at the throw command. The release clock later consumes
// the latched bits, including every child of a single fireball fan.
extern "C" __attribute__((noinline,noipa)) bool ddThrowForward237(
    int k,KartGamePad *cont,unsigned kind,bool back,float padY){
    const bool original=back?padY>.1f:padY>=-.1f;
    if(k!=0||!cont||cont!=gpaKartPad[0]||cont->getPadType()!=KartGamePad::NORMAL)
        return original;
    switch(kind){
    case 0:case 1:case 2:case 3:case 4:case 8:case 9:case 11:
    case 15:case 17:case 19:case 20:case 21:break;
    default:return original; // activation items and the auto-targeting blue shell
    }
    auto race=RaceMgr::getManager();
    if(!race||!race->mRaceInfo||race->getConsoleNumber()!=1||race->isReplayMode()||
       race->isWaitDemoMode()||race->getRacePhase()!=PHASE_RUNNING||
       !race->getKartInfo(0)->getPad(0)||race->getKartChecker(0)->isGoal())return original;
    if(ddModern163&&((ddRear163&&(ddM1Visible||ddMirrorM1(0)))||
                     (ddClassicInput236&&ddClassic236)))return false;
    // Base direction follows the held item, never a lingering rear pose.
    // Full travel is 156, so 109 falls short and 110 reaches the 70% gate.
    const int y10=int(ddThrowY237)*10;
    const bool drop=kind==3||kind==4||kind==15;
    return drop ? y10>=7*156 : y10> -7*156;
}
void KartItem::DoTandemItemAnime(){
    auto b=itemOwner(this);
    int k=b->mMynum;
    auto ctrl=GetKartCtrl();
    auto anime=ctrl->getKartAnime(k);
    auto obj=GetItemObjMgr()->getKartEquipItem(k);
    // PAL 802BC378..C53C and switch's 802BC6E4 branch. Bananas are
    // tossed in the rear stance, but an unfinished turn cannot throw.
    if(obj&&(obj->getKind()==3||obj->getKind()==4)){
        if(anime->IsChangeStart()||(b->mCarStatus&0x80)){b->_57c&=~9u;return;}
        if(b->getChecker()&&b->getChecker()->CheckCrash()){anime->mFlags&=~u64(8);b->_57c&=~9u;return;}
        if(anime->IsGetItemAnime(k)||(b->_57c&1)||obj->getState()==9||obj->getState()==5||anime->IsBackStart(k))return;
        auto cont=ctrl->GetCoDriveCont(k);if(!cont)return;
        if(cont->testTrigger(ctrl->GetItemButton(k)))b->_57c|=8;
        if(!(b->_57c&8))return;
        b->_57c=(b->_57c|1u)&~8u;
        auto pad=ctrl->getKartPad(k);pad->_51=5;
        pad->mItemStickY=cont->mMainStick.mY;pad->_44=cont->mMainStick.mX;
        const bool forward=ddThrowForward237(k,cont,obj->getKind(),true,pad->mItemStickY);
        anime->MakeThrowAnime(1,forward?0:1,0);
        // A prior shell may leave its direction bit set across the transfer.
        if(!k&&cont==gpaKartPad[0])b->_57c&=~6u;
        b->_57c|=forward?2u:4u;
        return;
    }
    if(!obj||anime->IsChangeStart()||(b->mCarStatus&0x80)){
        b->_57c&=~9u;
        return;
    }
    if((b->_57c&1)||obj->getState()==9||obj->getState()==5)return;
    auto cont=ctrl->GetCoDriveCont(k);
    if(!cont||!cont->testTrigger(ctrl->GetItemButton(k)))return;
    auto pad=ctrl->getKartPad(k);
    unsigned kind=obj->getKind();
    if(kind==16||kind>21)return;
    // The active chain deliberately remains equipped during towing.
    if(kind==7&&((b->mCarStatus&0x1000ULL)||obj->getState()==2))return;
    pad->mItemStickY=cont->mMainStick.mY;
    pad->_44=cont->mMainStick.mX;
    if(kind==12&&!(pad->_50&1)){
        pad->_50|=1;
        pad->_4C=300;
        pad->_54=reinterpret_cast<u32>(obj);
    }
    pad->_51=kind==12?3:5;
    b->_57c=(b->_57c&~15u)|1;
    bool drop=kind==3||kind==4||kind==14||kind==15;
    // PAL 802bc550, dispatch table 8036bf08. A rear-facing passenger
    // reverses the default aim. Bananas always use the rear stance.
    bool back=drop||anime->IsBack(k);
    bool forward=ddThrowForward237(k,cont,kind,back,pad->mItemStickY);
    b->_57c|=forward?2:4;
    switch(kind){
    case 12:break; // Golden mushroom uses a separate repeated boost command.
    case 5:case 18:case 6:case 10:anime->MakeThrowAnime(back,1,0);break;
    case 7:anime->MakeThrowAnime(back,0,0);break;
    default:anime->MakeThrowAnime(back,!forward,kind>16);break;
    }
}

// State 2/3 of 802147e4. Removing a child must not free the seat
// until the final item in that group has left the hand.
static void useHeld(ItemObj *obj,bool alternate){
    if(!obj->IsSuccessionItem()){
        if(alternate)obj->setStateSpRelease(true);
        else obj->setStateRelease(true);
        return;
    }
    unsigned count=(obj->_12c&0x40)?obj->getSuccessionItemNum():1;
    for(unsigned i=0;i<count;++i){
        auto child=obj->selectSucChild();
        if(!child.isAvailable())break;
        // PAL 80214c98 / 80214d60: before init and BEFORE unlink. The remaining
        // linked count gives each of the five ordinary fireballs its own ordinal.
        if(obj->getKind()==21){
            if(alternate)obj->doSucSpReleaseFunc(child.getObject());
            else obj->doSucReleaseFunc(child.getObject());
        }
        if(alternate)child->setStateSpRelease(true);
        else child->setStateRelease(true);
        obj->_1a4.remove(&child->mSuccessionItemLink);
    }
    if(!obj->getSuccessionItemNum()){
        GetItemObjMgr()->releaseItemByKartEquipItemList(obj);
        obj->mState=10;
        obj->initEnd();
    }
}
void KartItem::DoTandemItemRelease(){
    auto b=itemOwner(this);
    int k=b->mMynum;
    auto ctrl=GetKartCtrl();
    if(!(b->_57c&1)||ctrl->getKartPad(k)->_51)return;
    auto obj=GetItemObjMgr()->getKartEquipItem(k);
    if(!obj||obj->getState()==9||obj->getState()==5)return;
    b->_57c&=~1u;
    auto sound=ctrl->getKartSound(k);
    // PAL 802BCA84. One request per throw of the group, never per child.
    if(obj->getKind()==21 && sound && sound->mSoundMgr)sound->DoFireBall();
    switch(obj->getKind()){
    case 5:case 18:
        b->getGame()->MakeMashDash();
        useHeld(obj,false);
        break;
    case 12:
        b->getGame()->MakeGoldenMashDash();
        obj->setStateRelease(true);
        break;
    case 14:
        obj->setStateRelease(true);
        sound->DoTandemVoice(0);
        break;
    case 3:case 4:case 15:{
        const bool banana=obj->getKind()==3||obj->getKind()==4;
        useHeld(obj,b->_57c&2);
        if(b->_57c&2)sound->DoThrowVoice();else sound->DoPutVoice();
        if(banana)b->_57c&=~7u;
        break;
    }
    case 6:
        sound->DoTandemVoice(8);
        b->mKartStar->MakeStar();
        obj->setStateRelease(true);
        break;
    case 10:
        sound->DoTandemVoice(14);
        b->getThunder()->MakeThunder();
        obj->setStateRelease(true);
        break;
    case 7:{
        // AUDIO48 802BCCB0..802BCD14. Exactly one pair per live chain.
        b->_57c&=~7u;
        if((b->mCarStatus&0x1000ULL)||obj->getState()==2)break;
        obj->setStateRelease(true);
        ctrl->getKartAnime(k)->mFlags|=0x800000ULL;
        b->mCarStatus|=0x1000ULL;
        if(sound&&sound->mSoundMgr){
            if(b->mDriverModels[0])sound->DoWanwanVoice();
            sound->DoWanWanStartSound();
        }
        b->getGame()->_4[5]=0;
        break;
    }
    default:
        useHeld(obj,b->_57c&4);
        if(b->_57c&4)sound->DoPutVoice();else sound->DoThrowVoice();
        break;
    }
}

// PAL 802ad2cc and 802ad454. Reuse during boost refreshes its timer.
#include "Sato/stEffectMgr.h"
static void mushroom(KartBody *b,bool gold){
    if(b->mCarStatus&0x1000)return;
    // PAL 802AD314/802AD49C (also reached from object contact via MakeMashDash).
    if(auto fx=GetStEfctMgr())fx->createKinokoDashEmt(b->mMynum);
    auto sound=GetKartCtrl()->getKartSound(b->mMynum);
    sound->DoMashDashSound();
    if(!gold)sound->DoDashVoice();
    if(b->mCarStatus&0x40020020000ULL)return;
    b->mCarStatus&=~0x40020030000ULL;
    b->getStrat()->DoMotor(static_cast<MotorManager::MotorType>(5));
    if(gold)sound->DoGoldenDashVoice();
    b->mBoostTimer=80;
    if(b->mCarStatus&0x4000)return;
    b->mCarStatus|=0xc000;
    b->_52c=.4f;
    b->_474=.313f;
}
void KartGame::MakeMashDash(){mushroom(mBody,false);}
void KartGame::MakeGoldenMashDash(){mushroom(mBody,true);}

// PAL DoActionMgr 802af478..802af72c and 802afb4c..802afc9c.
// The panel refreshes the timer while in contact. Do not restart its
// emitter or reset the speed scale for an already active dash.
#include "Yamamoto/kartCamera.h"
#include "Kaneshige/JugemPoint.h"
extern "C" void ddCannonSpeedLines(int,int,int,int);
// PAL 802af7a4 and 802af978. The two ramp types share bit 42,
// not the type 7 dash flag. Refresh contact without restarting the one-shot.
// One edge per physical passage, independently of the 20/60 tick boost.
static unsigned onPad191[8];
extern "C" void ddResetPad191(unsigned k){if(k<8)onPad191[k]=0;}
static __attribute__((noinline,noipa)) void jump191(KartBody*b){
    const u64 strong=0x40000000000ULL;
    bool start=!(b->mCarStatus&strong);
    int k=b->mMynum;
    auto ctrl=GetKartCtrl();
    b->mCarStatus&=~0x20034000ULL;
    b->getStrat()->DoMotor(static_cast<MotorManager::MotorType>(7));
    b->mBoostTimer=20;
    if(!start)return;
    b->mCarStatus|=strong|0x8000ULL;
    b->_52c=.4f;b->_474=.313f;
    JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(23),k,b->mPos,2);
    if(ctrl->CheckCamera(k)){
        int view=ctrl->GetCameraNum(k);
        auto cam=unsigned(view)<4?ctrl->getKartCam(view):nullptr;
        if(cam&&cam->GetCameraMode()==0)ddCannonSpeedLines(35,k,view,0);
    }
    auto game=b->getGame();if(!game)return;
    // Preserve the original jump point and fallback forward vector.
    static_assert(__builtin_offsetof(KartGame,_34)==0x38,"KartGame target");
    auto point=b->mBodyGround.getJugemPoint();
    __builtin_memcpy(game->_4,&point,sizeof point);
    if(point)point->getPosition(&game->_34);
    else{
        __builtin_memset((u8*)game+0x18,0,8);
        __builtin_memcpy(&game->_34,(u8*)b+0x23c,12);
    }
}
static __attribute__((noinline,noipa)) void groundDash(KartBody *b){
    unsigned k=b->mMynum;
    if(k>=8)return;
    auto &last=onPad191[k];
    if(!b->mTouchNum||(b->mCarStatus&0x1000)){last=0;return;}
    auto &g=b->mBodyGround;
    auto obj=g.getObject();
    int attr=g.getAttribute();
    bool big=attr==CrsGround::Attr_55||attr==CrsGround::Attr_71;
    if(obj?obj->getKind()!=0x3fd:(!big&&attr!=7&&attr!=8)){last=0;return;}
    unsigned now=obj?0x3fdu:unsigned(attr);
    if(last!=now)GetKartCtrl()->getKartSound(k)->DoDashSound();
    last=now;
    if(!obj&&big){jump191(b);return;}
    bool board=obj||attr==8;
    auto flag=board?0x20000u:0x20000000u;

    b->mCarStatus&=~(board?0x40020004000ULL:0x40000034000ULL);
    b->getStrat()->DoMotor(static_cast<MotorManager::MotorType>(7));
    b->mBoostTimer=board?60:20;
    if(b->mCarStatus&flag)return;
    b->mCarStatus|=flag|0x8000;
    b->_52c=.4f;
    b->_474=.313f;
    JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(23),b->mMynum,b->mPos,2);
}

// 802af160..802af310. Entries are indexed by reaction, not item ID.
// Preserve the original priority when multiple hit volumes overlap.
void KartGame::DoActionMgr(){
    auto b=mBody;
    if(ddTryRetailRescue(b)||ddTryRetailCannon(b)||ddTryRetailPipe(b))return;
    auto crash=b->getCrash();
    auto hit=GetItemObjMgr()->getKartHitList(b->mMynum)->mObjects;
    // PAL 802AF0DC..E4, once battle is over skip damage but keep pickups.
    if(!GetKartCtrl()->IsMiniGameEnd()&&!(b->mGameStatus&0x400)&&
       !(b->mCarStatus&0x40000)&&!crash->CheckMatchlessTimer()){
        if(ddTryRetailRescueObject(b)){}
        else if(hit[9])b->getTumble()->MakeWanWanTumble(hit[9]);
        else if(hit[4])crash->MakeKameCrash(hit[4]);
        else if(hit[3])crash->MakeKameCrash(hit[3]);
        else if(hit[8])crash->MakeBombCrash(hit[8]);
        else if(hit[2])crash->MakeSpin(hit[2]);
        else if(hit[0])crash->MakeHalfSpin(hit[0]);
        else if(hit[11])b->getTumble()->MakeKameTumble(hit[11]);
        else if(hit[10])crash->MakeBurn(hit[10]);
        else if(hit[12])b->getThunder()->MakeThunder();
        else if(b->_590&4)crash->MakeSpin(nullptr);
        else if(b->_590&8)crash->MakeHalfSpin(nullptr);
        if(b->mCarStatus&0x100000ull)return;
        if(b->_590&0x10)b->getTumble()->MakeStarTumble();
        else if(b->getDamage()->mFlags&4)crash->MakeHalfSpin(nullptr);
        else if(b->getDamage()->mFlags&2)b->getDamage()->MakeHalfDamage();
        else if(b->getChecker()->CheckCrash())return;
    }
    if(hit[7])b->mKartStar->MakeStar();
    else if(hit[6])MakeMashDash();
    else groundDash(b);
}

// 802ad274 and 802aae28. A spin cancels current boost and drift.
void KartGame::MakeClear(){
    auto strat=mBody->getStrat();
    mBody->_3c8=0;
    strat->LiftClear();
    strat->PitchClear();
    strat->AllGravyClear();
    strat->DashClear();
    strat->OtherClear();
}
void KartGame::DoItmCancel(){
    mBody->mCarStatus|=0x80000000ULL;
    GetItemObjMgr()->abortItemShuffle(mBody->mMynum);
}

#include "Yamamoto/KartDamage.h"
#include "Yamamoto/KartDossin.h"
// 802151d8, state 4 of doSucStateFunc. A single falling child leaves
// the rest of the group in its owner's hand.
void ItemObj::setChildStateFall(){
    if(mState==4)return;
    mWaitFrame=0;
    if(mItemKind==21){setStateFall(true);return;}
    unsigned count=(_12c&0x40)?getSuccessionItemNum():1;
    for(unsigned i=0;i<count;++i){
        auto child=selectSucChild();
        if(!child.isAvailable())break;
        child->setStateFall(true);
        _1a4.remove(&child->mSuccessionItemLink);
    }
    if(!_1a4.getNumLinks()){
        GetItemObjMgr()->releaseItemByKartEquipItemList(this);
        mState=10;
        initEnd();
    }
}
static void dropSeat(ItemObj *obj,bool all){
    if(!obj)return;
    if(obj->getKind()==21||!obj->IsSuccessionItem()){
        if(all)obj->setStateFall(true);
    }else{
        int count=obj->getSuccessionItemNum()-(all?0:1);
        for(int i=0;i<count;++i)obj->setChildStateFall();
    }
}
// PAL 802bb368. Light hits preserve one item per seat. Damage, flattening
// and lightning select the all-items branch even for the front seat.
void KartItem::FallItem(){
    auto b=itemOwner(this);
    int k=b->mMynum;
    auto mgr=GetItemObjMgr();
    if(GetGeoObjMgr()->isBombBattle())return;
    b->getCrash()->DoRabbitMark();
    u8 rear=mgr->getNowTandemDriverNum(k);
    bool all=(b->getDamage()->mFlags&8)||(b->mCarStatus&0x80000000000ULL)||
             (b->getDossin()->_14&1)||(b->getThunder()->mFlags&1);
    for(int i=1;i>=0;--i){ int seat=rear^i;
        auto obj=mgr->getKartEquipItem(k,seat);
        if(!obj)continue;
        if(seat==rear&&(b->mCarStatus&0x1000)){
            if(obj->getKind()==7){
                // PAL 802BB55C calls 80222CC8 (separate), not 80213EBC
                // (launch). Detach the equipment before stopping the cue.
                ddWanwanSeparate(obj);
                GetKartCtrl()->getKartSound(k)->DoWanWanStopSound();
                b->mCarStatus&=~0x1000ULL;
            }
            return;
        }
        dropSeat(obj,all);
        if(all)b->mCarStatus&=~0x4000000000ULL;
    }
}
// PAL 802bb6d4. Clean up captured items before dropping the two seats.
void KartItem::FallAllItem(){
    auto b=itemOwner(this);
    auto mgr=GetItemObjMgr();
    int k=b->mMynum;
    u8 rear=mgr->getNowTandemDriverNum(k);
    auto front=mgr->getKartEquipItem(k,rear^1);
    mgr->deleteHeartItem(k);
    if(GetGeoObjMgr()->isBombBattle()&&!(b->mCarStatus&0x400000))return;
    dropSeat(front,true);
    dropSeat(mgr->getKartEquipItem(k,rear),true);
    b->mCarStatus&=~0x4000000000ULL;
}

// PAL 802aaf34. Controller roles, not game mode, select the swap
// contract. Run MakeChangePossible for its two-occupied-seats latch.
extern "C" void ddObserve125(KartBody*,int,int,int);
void KartGame::DoChange(){
    auto b=mBody;auto ctrl=GetKartCtrl();int k=b->mMynum;
    auto driver=ctrl->GetDriveCont(k),passenger=ctrl->GetCoDriveCont(k);
    bool automatic=ctrl->MakeChangePossible(k);u8 &buffer=_4[7];
    const bool blocked125=b->getChecker()->CheckCheange(k);
    const bool pressed125=driver&&driver->testTrigger(ctrl->getKartPad(k)->mTrigZ);
    if(k==0)ddObserve125(b,pressed125,blocked125,automatic);
    if(blocked125){buffer=0;return;}
    if(buffer)--buffer;
    auto mask=ctrl->getKartPad(k)->mTrigZ;
    bool edge=pressed125;
    bool both=driver&&passenger&&driver->testButton(mask)&&passenger->testButton(mask);
    bool tandem=(b->mGameStatus&1)!=0;
    if(!tandem&&edge)buffer=20;
    if(b->mCarStatus&0x80){
        if(tandem&&both)buffer=20;
        if(!ctrl->CheckChange(k))b->mCarStatus&=~0x80ULL;
        return;
    }
    if(!(buffer||(tandem?both:edge||automatic)))return;
    buffer=0;b->mCarStatus=(b->mCarStatus&~0x4000000000ULL)|0x80;
    ctrl->getKartAnime(k)->mFlags|=1;
    ctrl->getKartSound(k)->DoChangeVoice();ctrl->getKartSound(k)->DoChangeStarSound();
}

// GM4P01 802bae94: Time Attack stocks a normal mushroom into each
// character's seat once, after 120 simulation ticks, never per render.
void KartItem::SetSucMashItem(){
    auto race=RCMGetManager();
    if(!race->isRaceModeTA())return;
    u16 frames;__builtin_memcpy(&frames,_0+6,2);
    if(frames<1000){++frames;__builtin_memcpy(_0+6,&frames,2);}
    if(frames<120)return;
    auto b=itemOwner(this);int k=b->mMynum;
    if(GetKartCtrl()->getKartAnime(k)->IsFloatAnime(k)||(b->mCarStatus&0x02010800ULL)||_0[4]==1)return;
    _0[4]=1;auto mgr=GetItemObjMgr();
    mgr->stockItemToKart(5,k,0,false,0);mgr->stockItemToKart(5,k,1,false,0);
}

// 802baf94. Consume the previous body-contact pass before DoBodyHit
// clears the attacker's eight contact bytes.
void KartItem::CheckHitItem(){
    if(ddBattle){
        auto r=RCMGetManager();
        auto body=itemOwner(this);
        if(!body||!r->isAbleStart()||r->isRaceEnd()||r->getRacePhase()!=PHASE_RUNNING)return;
        int attacker=body->mMynum;
        if(r->getKartChecker(attacker)->tstDead())return;
        for(int k=0;k<r->getKartNumber();++k){
            if(k==attacker||body->_5b8[k]!=1)continue;
            auto target=r->getKartChecker(k);
            auto crash=GetKartCtrl()->getKartBody(k)->getCrash();
            if(target->tstDead()||!crash||crash->CheckMatchlessTimer())continue;
            if(r->getRaceMode()==BALLOON_BATTLE){
                int before=target->getBalloonNumber();
                r->robRivalOfBalloon(attacker,k);
                if(target->getBalloonNumber()<before)crash->SetMatchlessTimer();
            }else if(r->getRaceMode()==ESCAPE_BATTLE)r->robRivalOfRabbitMark(attacker,k);
        }
        return;
    }
    if(!RCMGetManager()->isRaceModeGp())return;
    auto b=itemOwner(this);
    for(int k=0;k<GetKartCtrl()->GetKartNumber();++k)
        if(b->_5b8[k]==1)FallStealItem(k,b->mMynum);
}
// GP branch of 802bb010. An empty passenger hand takes the opponent's
// rear item first. If occupied, knock the opponent's items loose.
void KartItem::FallStealItem(int victim,int attacker){
    auto mgr=GetItemObjMgr();
    auto target=GetKartCtrl()->getKartBody(victim);
    u8 rear=mgr->getNowTandemDriverNum(victim);
    auto passenger=mgr->getKartEquipItem(victim,rear);
    auto driver=mgr->getKartEquipItem(victim,rear^1);
    if(!passenger&&!driver)return;
    if(!mgr->getKartEquipItem(attacker)){
        mgr->robRivalOfItem(attacker,victim,passenger?rear:rear^1);
    }else{
        dropSeat(driver,true);
        dropSeat(passenger,true);
    }
    target->mCarStatus&=~0x4000000000ULL;
}

// Retail contact scheduler 802aec7c..802af038. A legitimate CL/Jugem point,
// wheel contact or held GeographyObj is the input, never elapsed time or a
// hard-coded Y floor. Does not synthesize a restore point when data is absent.
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartSus.h"
#include "Yamamoto/KartCheck.h"
#include "Yamamoto/KartRescue.h"
#include "Yamamoto/KartCrash.h"
#include "Yamamoto/KartAnime.h"
#include "Yamamoto/KartSound.h"
#include "Sato/GeographyObjMgr.h"
namespace {
template<class T> static T ddWatchField(const void* owner,unsigned off){T v;__builtin_memcpy(&v,(const u8*)owner+off,sizeof v);return v;}
}
extern "C" __attribute__((noinline)) bool ddTryRetailRescue(KartBody*b){
    if(!b||!b->getChecker()||!b->getRescue()||!b->getCannon()||!b->getPipe()||!b->getAnt())return false;
    if(b->getChecker()->CheckSpecialDyn())return true;
    auto ctrl=GetKartCtrl();if(!ctrl)return false;
    const unsigned k=b->mMynum;if(k>=8)return false;
    const unsigned center=b->mBodyGround.getAttribute();
    auto wheel=[&](unsigned attr){
        for(unsigned i=0;i<4;i++){
            auto s=ctrl->getKartSus(k*4+i);
            if(s&&(s->_124&1)&&unsigned(s->mCrsGnd.getAttribute())==attr)return true;
        }
        return false;
    };
    // Original 802aed44 returns before the later 0x40000000 mask.
    if(center==0xff){
        if(!wheel(0xff))return false;
        b->getRescue()->MakeRescue(nullptr,6);return true;
    }
    if(!b->mBodyGround.getJugemPoint())return false;
    int mode=-1;
    if(center==0x11){
        // PAL 8036db50 (size 0x54): original per-chassis water depths.
        static const float threshold[21]={170,170,165,170,155,160,180,150,170,160,165,170,155,160,160,160,180,180,140,140,180};
        unsigned kart=ddWatchField<unsigned>(b,0x5a8);
        if(kart<21 && ddWatchField<float>(b,0x1bc)-b->mBodyGround.getWaterHeight() < -threshold[kart])mode=5;
    }else if(center==0xa){
        if(ddWatchField<float>(b,0x15c)-b->mBodyGround.getHeight()<120.f){
            auto sound=ctrl->getKartSound(k);auto anime=ctrl->getKartAnime(k);
            if(sound)sound->DoFallVoice();
            if(anime&&!anime->IsDangerPlusAnime(k)&&!anime->IsDamage(k))
                anime->mFlags|=ddWatchField<float>(b,0x460)>=0.f ? 0x04000000ULL:0x02000000ULL;
            mode=1;
        }
    }else if(wheel(0x5))mode=0;
    else if(wheel(0xf))mode=2;
    else if(wheel(0xe))mode=3;
    else if(wheel(0xff))mode=6;
    if(mode<0||(b->mCarStatus&0x40000000ULL))return false;
    b->getRescue()->MakeRescue(nullptr,mode);return true;
}
// DoActionMgr 802af12c..802af15c; this runs inside the existing 1P damage
// eligibility/matchless gates, before the item's reaction slots.
extern "C" __attribute__((noinline)) bool ddTryRetailRescueObject(KartBody*b){
    auto geo=GetGeoObjMgr();if(!b||!geo||b->mMynum>=8)return false;
    auto slots=geo->getKartReactHitObjectList(b->mMynum);
    if(slots[16]){b->getCrash()->MakeTornado();return true;}
    if(slots[17]){b->getRescue()->MakeRescue(slots[17],4);return true;}
    return false;
}
// The older port suppresses its item handlers on gameStatus 0x20. Retail
// does not suppress KeepWatch here: preserve GP/TT contact priority without
// enabling the former port's unrelated, unverified item/race-mode tail.
extern "C" bool ddTryRetailCannon(KartBody*);
extern "C" __attribute__((noinline)) void ddWatchOnlyActionMgr(KartBody*b){
    if(ddTryRetailRescue(b)||ddTryRetailCannon(b)||ddTryRetailPipe(b))return;
    if(!(b->mGameStatus&0x400)&&!(b->mCarStatus&0x40000)&&!b->getCrash()->CheckMatchlessTimer())ddTryRetailRescueObject(b);
}

// PAL KeepWatch 802af058..70: consult the contacted triangle and use the
// course's actual Jugem point. Never start a warp by a position/distance guess.
extern "C" __attribute__((noinline)) bool ddTryRetailPipe(KartBody* b) {
    if(!b || !b->getPipe() || b->mBodyGround.getAttribute()!=CrsGround::Attr_Pipe)return false;
    if(!b->mBodyGround.getPipePoint())return false;
    b->getPipe()->MakePipe();
    return true;
}
