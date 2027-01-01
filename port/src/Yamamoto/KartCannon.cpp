#include "Yamamoto/KartCannon.h"

#include "JSystem/JAudio/JASFakeMatch2.h"

// comments inside functions are inline functions being called in that function









void KartCannon::DoCatch() {}

void KartCannon::DoLaunch() {}

void KartCannon::DoFlight() {}

void KartCannon::DoTouchDown() {}

void KartCannon::DoLanding() {}

void KartCannon::DoCheckEnd() {}

void KartCannon::DoRainbowLaunch() {}

void KartCannon::DoRainbowFlight() {}

void KartCannon::DoRainbowTouchDown() {}

void KartCannon::DoRainbowLanding() {}

void KartCannon::DoRainbowCheckEnd() {}









// Compile-time native controller for the verified PAL cannon methods only.
// Memory is native object storage; no guest memory or interpreter runs on 3DS.
#include <stdint.h>
#include <math.h>
extern "C" double fma(double,double,double);
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartCamera.h"
#include "Yamamoto/KartSound.h"
#include "Yamamoto/KartCheck.h"
#include "Yamamoto/KartTarget.h"
#include "Yamamoto/KartStrat.h"
#include "Yamamoto/KartGame.h"
#include "Yamamoto/KartDamage.h"
#include "Yamamoto/KartAnime.h"
#include "Yamamoto/KartItem.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/Objects/GeoCannon.h"
#include "Sato/RivalKart.h"
#include "Sato/RivalBodyCtrl.h"
#include "Sato/JPEffectMgr.h"
extern "C" unsigned ddSceneEmitterTicket(const JPABaseEmitter*) __attribute__((weak));
extern "C" bool ddSceneEmitterLive(const JPABaseEmitter*,unsigned) __attribute__((weak));
namespace ddcannon {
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
// Capture callback applies original camera matrix, fade and resource to the scene pool.
struct Lines: JPAEmitterCallBack {
    JPABaseEmitter* owned[8]={}; unsigned ticket[8]={},fade=0;
    void execute(JPABaseEmitter* e) override {
        const unsigned work=e->mpUserWork,k=work>>8,cam=(work>>4)&15,v=work&15;
        if(k>=8||cam>=4)return;
        auto cc=GetKartCtrl()->getKartCam(cam);if(!cc)return;
        auto& a=cc->mMtx;auto pos=cc->GetCameraPos();if(!pos)return;
        Mtx m;float center[3]={pos->x,pos->y,pos->z};
        for(int i=0;i<3;i++){m[i][0]=-a[0][i];m[i][1]=a[1][i];m[i][2]=-a[2][i];m[i][3]=center[i]+float(-a[2][i]*2500.f);}
        e->setGlobalRTMatrix(m);
        auto st=GetKartCtrl()->getKartBody(k)->mCarStatus;
        if((v==0&&!(st&0x8000ULL))||(v==1&&!(st&(1ULL<<32)))){
            e->setGlobalAlpha((10-fade)*255/10);++fade;
        }
        if(fade>=10){JPEffectMgr::getEffectMgr()->deleteEmtCam(e,cam);if(owned[k]==e){owned[k]=nullptr;ticket[k]=0;}}
    }
};
static Lines lines[4];
extern "C" __attribute__((noinline)) void ddCannonSpeedLines(int type,int k,int cam,int variant){
    auto race=RCMGetManager();auto mgr=JPEffectMgr::getEffectMgr();
    if(type!=0x23||!mgr||!race||k<0||k>=8||cam<0||cam>=4||race->getConsoleNumber()>1||race->getKartInfo(k)->isGhostKart())return;
    auto &l=lines[cam];auto old=l.owned[k];if(old&&ddSceneEmitterLive&&ddSceneEmitterLive(old,l.ticket[k]))mgr->deleteEmtCam(old,cam);
    JGeometry::TVec3f origin;origin.zero();auto e=mgr->createEmtCam("mk_koukasen",origin,cam);
    l.owned[k]=e;l.ticket[k]=e&&ddSceneEmitterTicket?ddSceneEmitterTicket(e):0;
    if(e){l.fade=0;e->mpUserWork=(k<<8)|(cam<<4)|(variant&255);e->setEmitterCallBackPtr(&l);}
}
// Named typed ABI edges, not replacements for the numeric controller.
#define R(n) c->r[n]
#define SELF(T) p<T>(R(3))
static void fn_8017EA84(CPU*c){SELF(CrsGround)->reset();}
static void fn_80180370(CPU*c){c->f[1].d=SELF(CrsGround)->getHeight();}
static void fn_80180674(CPU*c){R(3)=p32(SELF(CrsGround)->getCannonPoint());}
static void fn_801806FC(CPU*c){R(3)=p32(SELF(CrsGround)->getGeoCannon());}
static void fn_80196520(CPU*c){SELF(GeoCannon)->shot();}
static void fn_8022C580(CPU*c){ddCannonSpeedLines(R(3),R(4),R(5),R(6));}
static void fn_80245548(CPU*c){if(R(3))SELF(RivalBodyCtrl)->comebackRescure(p<CLPoint>(R(4)),R(5));}
static void fn_802A8AAC(CPU*c){SELF(KartStrat)->DoMotor(MotorManager::MotorType(R(4)));}
static void fn_802AD274(CPU*c){SELF(KartGame)->MakeClear();}
static void fn_802B16B0(CPU*c){R(3)=SELF(KartCtrl)->CheckCamera(R(4));}
static void fn_802B16D0(CPU*c){R(3)=SELF(KartCtrl)->GetCameraNum(R(4));}
static void fn_802B2128(CPU*c){R(3)=p32(SELF(KartCtrl)->getKartEnemy(R(4)));}
static void fn_802B3380(CPU*c){SELF(KartCam)->MakeShaker(c->f[1].d);}
static void fn_802B86EC(CPU*c){R(3)=SELF(KartAnime)->IsDamage(R(4));}
static void fn_802BB880(CPU*c){SELF(KartItem)->ReleseWanWan();}
static void fn_802BD9F0(CPU*c){SELF(KartSound)->DoKartsetSeSound(R(4));}
static void fn_802BDC64(CPU*c){SELF(KartSound)->DoCannonVoice();}
static void fn_802BE2E4(CPU*c){SELF(KartSound)->DoTandemVoice(R(4));}
static void fn_802BE4DC(CPU*c){SELF(KartTarget)->DoSearchTarget(R(4));}
static void fn_802BE898(CPU*c){SELF(KartTarget)->DoSearchRescueTarget(p<CLPoint>(R(4)));}
static void fn_802C66F8(CPU*c){SELF(KartDamage)->ClrAllDamage();}
static void fn_802C6798(CPU*c){SELF(KartDamage)->SetDriverEndDamageAnime();}
static void fn_802C0C38(CPU*);
static void fn_802C0F88(CPU*);
static void fn_802C0FF0(CPU*);
static void fn_802C1690(CPU*);
static void fn_802C16C4(CPU*);
static void fn_802C2154(CPU*);
static void fn_80298B1C(CPU*);
static void fn_80298BC8(CPU*);
static void fn_80298C54(CPU*);
static void fn_802A272C(CPU*);
static void fn_802A2964(CPU*);
static void fn_802A3AF4(CPU*);
static void fn_802B1AE8(CPU*);
static void fn_800A9740(CPU*);
static void fn_800AA04C(CPU*);
static void fn_800AA0A0(CPU*);
static void fn_800AA4A0(CPU*);
static void fn_800AA504(CPU*);
static const uint32_t table_8036bfb8[7]={0x802c1774u,0x802c1888u,0x802c1a34u,0x802c1bccu,0x802c1dc0u,0x802c1f8cu,0x802c1ff8u};
static const uint32_t table_8036bfd4[7]={0x802c2204u,0x802c2318u,0x802c24c4u,0x802c265cu,0x802c2880u,0x802c2934u,0x802c29b4u};
static void fn_802C0C38(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)20); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->lr = 0x802C0C58u; fn_802AD274(c);
c->r[3] = 0x40000u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)4096;
c->r[3] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = c->r[4] & c->r[0];
c->r[5] = 0x0u;
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[4] = c->r[3] & c->r[5];
c->r[3] = 0xCu;
c->r[0] = 0x23u;
ST32((c->r[31] + (uint32_t)1396), c->r[4]); 
ST32((c->r[31] + (uint32_t)1412), c->r[3]); 
ST8((c->r[30] + (uint32_t)10), c->r[5]); 
ST8((c->r[30] + (uint32_t)11), c->r[5]); 
ST16((c->r[30] + (uint32_t)12), c->r[0]); 
c->r[3] = LD32((c->r[31] + (uint32_t)244));
c->lr = 0x802C0C9Cu; fn_802BB880(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = 0x7F500000u;
c->r[4] = 0xFFC00000u;
c->r[3] = 0xFFFE0000u;
c->r[0] = c->r[0] | 0x1u;
c->r[5] = c->r[5] + (uint32_t)-8193;
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[8] = 0xFFFFFFFFu;
c->r[4] = c->r[4] + (uint32_t)-8193;
c->r[0] = 0xFFFFFFFCu;
c->r[7] = LD32((c->r[31] + (uint32_t)1392));
c->r[3] = c->r[3] + (uint32_t)32767;
c->r[6] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = c->r[7] & c->r[5];
ST32((c->r[31] + (uint32_t)1392), c->r[5]); 
c->r[5] = c->r[6] & c->r[8];
ST32((c->r[31] + (uint32_t)1396), c->r[5]); 
c->r[5] = LD8((c->r[31] + (uint32_t)1459));
c->r[6]=p32(GetKartCtrl());
c->r[5] = ROTL(c->r[5], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
c->r[7] = LD32((c->r[5] + (uint32_t)128));
c->r[6] = LD32((c->r[7] + (uint32_t)16));
c->r[5] = LD32((c->r[7] + (uint32_t)20));
c->r[4] = c->r[6] & c->r[4];
ST32((c->r[7] + (uint32_t)16), c->r[4]); 
c->r[4] = c->r[5] & c->r[8];
ST32((c->r[7] + (uint32_t)20), c->r[4]); 
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = c->r[5] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[4] & c->r[3];
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[3] = LD32((c->r[31] + (uint32_t)204));
c->lr = 0x802C0D2Cu; fn_802C66F8(c);
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)128));
c->lr = 0x802C0D44u; fn_802B86EC(c);
c->r[0] = c->r[3] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802C0D74; }
c->r[3] = LD8((c->r[31] + (uint32_t)1459));
c->r[0] = 0x40000u;
c->r[4]=p32(GetKartCtrl());
c->r[3] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[4], y = c->r[3], r = x + y; c->r[3] = r; }
c->r[5] = LD32((c->r[3] + (uint32_t)128));
c->r[4] = LD32((c->r[5] + (uint32_t)16));
c->r[0] = c->r[4] | c->r[0];
ST32((c->r[5] + (uint32_t)16), c->r[0]); 
L_802C0D74:
c->r[3] = LD32((c->r[31] + (uint32_t)204));
c->lr = 0x802C0D7Cu; fn_802C6798(c);
c->r[3] = c->r[30];
c->lr = 0x802C0D84u; fn_802C0F88(c);
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+7;
{ uint32_t ea = (c->r[30] + (uint32_t)20); STF32(ea, c->f[0].d); } 
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802C0D98u; fn_802B16B0(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C0DE8; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802C0DACu; fn_802B16D0(c);
c->r[29] = c->r[3];
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[29], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)512));
c->r[0]=p<KartCam>(c->r[3])->mMode;
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_802C0DE8; }
c->f[1].d = c->ps1[1] = 0x1.99999a0000000p-2;
c->lr = 0x802C0DD4u; fn_802B3380(c);
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[29] & 0xFFu;
c->r[3] = 0x23u;
c->r[6] = 0x1u;
c->lr = 0x802C0DE8u; fn_8022C580(c);
L_802C0DE8:
c->r[0] = 0x0u;
c->r[3] = c->r[31] + (uint32_t)44;
ST8((c->r[30] + (uint32_t)9), c->r[0]); 
c->lr = 0x802C0DF8u; fn_801806FC(c);
c->r[0]=p<GeoCannon>(c->r[3])->ddSpec();
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_802C0E74; }
if ((!CRB(0))) { goto L_802C0E14; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_802C0E20; }
goto L_802C0F24;
L_802C0E14:
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) { goto L_802C0F24; }
goto L_802C0ECC;
L_802C0E20:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3] = 0x10000u;
c->r[5]=p32(GetKartCtrl());
c->r[4] = c->r[3] + (uint32_t)108;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802C0E40u; fn_802BD9F0(c);
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802C0E58u; fn_802BDC64(c);
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[4] = 0x12u;
c->lr = 0x802C0E64u; fn_802A8AAC(c);
c->r[0] = LD8((c->r[30] + (uint32_t)9));
c->r[0] = c->r[0] | 0x1u;
ST8((c->r[30] + (uint32_t)9), c->r[0]); 
goto L_802C0F74;
L_802C0E74:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3] = 0x10000u;
c->r[5]=p32(GetKartCtrl());
c->r[4] = c->r[3] + (uint32_t)106;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802C0E94u; fn_802BD9F0(c);
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[4] = 0x8u;
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802C0EB0u; fn_802BE2E4(c);
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[4] = 0x15u;
c->lr = 0x802C0EBCu; fn_802A8AAC(c);
c->r[0] = LD8((c->r[30] + (uint32_t)9));
c->r[0] = c->r[0] | 0x2u;
ST8((c->r[30] + (uint32_t)9), c->r[0]); 
goto L_802C0F74;
L_802C0ECC:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3] = 0x10000u;
c->r[5]=p32(GetKartCtrl());
c->r[4] = c->r[3] + (uint32_t)107;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802C0EECu; fn_802BD9F0(c);
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[4] = 0x8u;
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802C0F08u; fn_802BE2E4(c);
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[4] = 0x14u;
c->lr = 0x802C0F14u; fn_802A8AAC(c);
c->r[0] = LD8((c->r[30] + (uint32_t)9));
c->r[0] = c->r[0] | 0x4u;
ST8((c->r[30] + (uint32_t)9), c->r[0]); 
goto L_802C0F74;
L_802C0F24:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3] = 0x10000u;
c->r[5]=p32(GetKartCtrl());
c->r[4] = c->r[3] + (uint32_t)108;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802C0F44u; fn_802BD9F0(c);
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802C0F5Cu; fn_802BDC64(c);
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[4] = 0x12u;
c->lr = 0x802C0F68u; fn_802A8AAC(c);
c->r[0] = LD8((c->r[30] + (uint32_t)9));
c->r[0] = c->r[0] | 0x1u;
ST8((c->r[30] + (uint32_t)9), c->r[0]); 
L_802C0F74:
{ uint32_t ea = (c->r[1] + (uint32_t)20); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_802C0F88(CPU* c) {
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)616); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)612); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)608); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)724); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)720); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)716); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)748); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)744); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)740); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)712); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)708); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)704); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)736); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)732); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)728); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1240); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1236); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1220); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1216); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)972); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1144); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)916); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)912); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_802C0FF0(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)120); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = LD32((c->r[3] + (uint32_t)4));
{ uint32_t ea = (c->r[31] + (uint32_t)776); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)780); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)784); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)572); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[0].d); } 
c->lr = 0x802C1080u; fn_80180674(c);
ST32(c->r[30], c->r[3]); 
c->r[0] = LD32(c->r[30]);
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_802C157C; }
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802C1098u; fn_801806FC(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802C10D4; }
c->f[3].d=c->ps1[3]=p<GeoCannon>(c->r[3])->ddSource(0);
c->f[2].d=c->ps1[2]=p<GeoCannon>(c->r[3])->ddSource(1);
c->f[1].d=c->ps1[1]=p<GeoCannon>(c->r[3])->ddSource(2);
c->f[0].d=c->ps1[0]=p<GeoCannon>(c->r[3])->ddDir(0);
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=p<GeoCannon>(c->r[3])->ddDir(1);
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=p<GeoCannon>(c->r[3])->ddDir(2);
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[0].d); } 
c->lr = 0x802C10D4u; fn_80196520(c);
L_802C10D4:
c->r[3] = LD32(c->r[30]);
c->r[3] = LD32(c->r[3]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802C1100; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)48); STF32(ea, c->f[0].d); } 
goto L_802C1110;
L_802C1100:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[30] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)40); STF32(ea, c->f[0].d); } 
L_802C1110:
c->r[4] = LD32(c->r[30]);
c->r[3] = LD32(c->r[4]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802C1194; }
c->r[3] = LDS16((c->r[3] + (uint32_t)12));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)96), c->r[0]); 
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[1].d = 0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)100), c->r[3]); 
c->f[2].d = c->ps1[2] = 0x1.a36e2e0000000p-14;
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)104), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
ST32((c->r[1] + (uint32_t)112), c->r[0]); 
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)52); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[4]);
c->r[0] = LDS16((c->r[3] + (uint32_t)14));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)108), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)104); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)56); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[4]);
c->r[0] = LDS16((c->r[3] + (uint32_t)16));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)116), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)60); STF32(ea, c->f[0].d); } 
L_802C1194:
c->r[0] = LD8((c->r[30] + (uint32_t)9));
c->r[0] = c->r[0] & 0x5u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C11B4; }
{ uint32_t ea = (c->r[30] + (uint32_t)44); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+3;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)44); STF32(ea, c->f[0].d); } 
goto L_802C11C4;
L_802C11B4:
{ uint32_t ea = (c->r[30] + (uint32_t)44); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.9000000000000p+9;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)44); STF32(ea, c->f[0].d); } 
L_802C11C4:
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802C11EC; }
{ uint32_t ea = (c->r[30] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)44); STF32(ea, c->f[0].d); } 
L_802C11EC:
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[31] + (uint32_t)572); psq_load(c, ea, 2, 0, 0); }
c->r[4] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[0].d); } 
c->r[5] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 0, 0, 0); }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ double v0 = (double)(float)(c->f[0].d - c->f[2].d), v1 = (double)(float)(c->ps1[0] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)580); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 2, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
c->lr = 0x802C1238u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[27].d, c->f[27].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[27], c->ps1[27], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C12BC; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C1280; }
c->f[31].u = c->f[4].u;
goto L_802C12A4;
L_802C1280:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802C12A4:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802C12BC:
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x802C12CCu; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[26].d, c->f[26].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[26], c->ps1[26], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C1350; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C1314; }
c->f[30].u = c->f[4].u;
goto L_802C1338;
L_802C1314:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802C1338:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_802C1350:
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x802C1360u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[25].d, c->f[25].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[25], c->ps1[25], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C13E4; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C13A8; }
c->f[29].u = c->f[4].u;
goto L_802C13CC;
L_802C13A8:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_802C13CC:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); } 
L_802C13E4:
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)44;
c->r[6] = c->r[31] + (uint32_t)272;
{ uint32_t ea = (c->r[31] + (uint32_t)272); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)288); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)304); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)276); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)292); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)308); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)280); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)296); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)312); STF32(ea, c->f[0].d); } 
c->r[3]=p32(GetKartCtrl());
c->lr = 0x802C1440u; fn_802A2964(c);
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[24].d = v; c->ps1[24] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)56); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
{ double v0 = (double)(float)(fma(c->f[24].d, c->f[24].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[24], c->ps1[24], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C14C8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C148C; }
c->f[28].u = c->f[4].u;
goto L_802C14B0;
L_802C148C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[28].u = c->f[0].u;
L_802C14B0:
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 0, 1, 0); } 
L_802C14C8:
c->r[3] = c->r[1] + (uint32_t)44;
c->r[4] = c->r[1] + (uint32_t)68;
c->r[5] = c->r[1] + (uint32_t)56;
c->lr = 0x802C14D8u; fn_800AA504(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[25].d, c->f[0].d);
if ((!CRB(0))) { goto L_802C14EC; }
c->f[0].d = c->ps1[0] = -0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[25].d * c->f[0].d); c->f[25].d = v; c->ps1[25] = v;  }
L_802C14EC:
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_802C1534; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(fma(c->f[1].d, c->f[25].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(fma(c->f[1].d, c->f[25].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(fma(c->f[1].d, c->f[25].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)48); STF32(ea, c->f[0].d); } 
goto L_802C1564;
L_802C1534:
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(-fma(c->f[1].d, c->f[25].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(-fma(c->f[1].d, c->f[25].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(-fma(c->f[1].d, c->f[25].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)48); STF32(ea, c->f[0].d); } 
L_802C1564:
{ uint32_t ea = (c->r[31] + (uint32_t)572); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[0].d); } 
L_802C157C:
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[31] + (uint32_t)272;
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[31] + (uint32_t)320;
{ uint32_t ea = (c->r[31] + (uint32_t)284); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)300); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)316); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)572); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)576); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)580); STF32(ea, c->f[0].d); } 
c->lr = 0x802C15B8u; fn_800A9740(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802C15C4u; fn_802B1AE8(c);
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
{ uint32_t ea = (c->r[1] + (uint32_t)120); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)260));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)256;
RET();
}
static void fn_802C1690(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[0] = LD8((c->r[3] + (uint32_t)9));
c->r[0] = c->r[0] & 0x5u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C16B0; }
c->lr = 0x802C16ACu; fn_802C16C4(c);
goto L_802C16B4;
L_802C16B0:
c->lr = 0x802C16B4u; fn_802C2154(c);
L_802C16B4:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802C16C4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-288); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)292), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)272); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)256); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)240); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)224); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)212); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[30] = c->r[3];
c->r[0] = 0x4u;
c->r[31] = LD32((c->r[3] + (uint32_t)4));
c->r[5] = 0x0u;
c->f[1].d = c->ps1[1] = 0x1.1dcf460000000p-3;
c->ctr = c->r[0];
L_802C170C:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[4]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[0] = r; }
c->r[5] = c->r[5] + (uint32_t)1;
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[3] + (uint32_t)192;
c->r[3] = LD32((c->r[4] + c->r[0]));
{ uint32_t ea = (c->r[3] + (uint32_t)268); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)268); STF32(ea, c->f[0].d); } 
c->ctr--; if ((c->ctr != 0)) {  goto L_802C170C; }
c->r[3] = LD16((c->r[30] + (uint32_t)12));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802C1750; }
c->r[0] = c->r[3] + (uint32_t)-1;
ST16((c->r[30] + (uint32_t)12), c->r[0]); 
L_802C1750:
c->r[0] = LD8((c->r[30] + (uint32_t)10));
c->cr[0] = CMPU(c->r[0], 0x6u);
if ((CRB(1))) { goto L_802C2120; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(table_8036bfb8);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x802C1774u: goto L_802C1774; case 0x802C1888u: goto L_802C1888; case 0x802C1A34u: goto L_802C1A34; case 0x802C1BCCu: goto L_802C1BCC; case 0x802C1DC0u: goto L_802C1DC0; case 0x802C1F8Cu: goto L_802C1F8C; case 0x802C1FF8u: goto L_802C1FF8; default: return; }
L_802C1774:
c->r[4] = LD32((c->r[30] + (uint32_t)4));
c->r[3] = c->r[30];
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[4] + (uint32_t)616); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)612); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)608); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)724); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)720); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)716); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)748); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)744); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)740); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)712); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)708); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)704); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)736); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)732); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)728); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)1240); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)1236); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)1220); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)1216); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)972); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)1144); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)916); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)912); STF32(ea, c->f[0].d); } 
c->r[31] = LD32((c->r[30] + (uint32_t)4));
c->lr = 0x802C17E4u; fn_802C0FF0(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)616); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)724); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)720); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)716); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)748); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)712); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)708); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)704); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)736); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)732); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)728); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1240); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1236); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1220); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1216); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)972); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1144); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)916); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)912); STF32(ea, c->f[0].d); } 
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(RCMGetManager());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[4] = LD32(c->r[30]);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=p32(RCMGetKartChecker(c->r[0]>>2));
p<KartChecker>(c->r[3])->beginWarp(p<JugemPoint>(c->r[4])); c->r[0]=1;
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_802C1874; }
c->r[0] = 0x1u;
ST32((c->r[3] + (uint32_t)52), c->r[0]); 
ST32((c->r[3] + (uint32_t)116), c->r[4]); 
L_802C1874:
c->r[3] = 0x0u;
c->r[0] = 0x1u;
ST8((c->r[30] + (uint32_t)11), c->r[3]); 
ST8((c->r[30] + (uint32_t)10), c->r[0]); 
goto L_802C2120;
L_802C1888:
c->r[3] = LD8((c->r[30] + (uint32_t)11));
c->f[2].d = c->ps1[2] = 0x0.0p+0;
c->r[0] = c->r[3] + (uint32_t)1;
ST8((c->r[30] + (uint32_t)11), c->r[0]); 
c->r[3] = LD32((c->r[30] + (uint32_t)4));
{ uint32_t ea = (c->r[3] + (uint32_t)616); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)612); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)608); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)724); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)720); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)716); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)748); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)744); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)740); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)712); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)708); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)704); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)736); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)732); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)728); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1240); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1236); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1220); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1216); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)972); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1144); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)916); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)912); STF32(ea, c->f[2].d); } 
c->r[0] = LD8((c->r[30] + (uint32_t)11));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802C2120; }
c->r[29] = LD32((c->r[30] + (uint32_t)4));
;
{ uint32_t ea = (c->r[30] + (uint32_t)40); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)572); psq_load(c, ea, 0, 0, 0); }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[4].d - c->f[0].d), v1 = (double)(float)(c->ps1[4] - c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)188); psq_store(c, ea, 4, 0, 0); } 
{ double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[7].d = v0; c->ps1[7] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)48); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)580); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[1].d), v1 = (double)(float)(c->ps1[4] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)196); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)196); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ double v0 = (double)(float)(fma(c->f[6].d, c->f[6].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[6], c->ps1[6], c->ps1[7])); c->f[6].d = v0; c->ps1[6] = v1;  }
{ double v0 = (double)(float)(c->f[6].d + c->ps1[7]), v1 = (double)(float)(c->ps1[7]); c->f[6].d = v0; c->ps1[6] = v1;  }
c->cr[0] = FCMP(c->f[6].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C19A4; }
c->cr[0] = FCMP(c->f[6].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C1968; }
c->f[5].u = c->f[6].u;
goto L_802C198C;
L_802C1968:
{ double v = 1.0 / sqrt(c->f[6].d); c->f[4].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[6].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[5].u = c->f[0].u;
L_802C198C:
{ uint32_t ea = (c->r[1] + (uint32_t)188); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)196); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[5].d), v1 = (double)(float)(c->ps1[1] * c->f[5].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[5].d), v1 = (double)(float)(c->ps1[0] * c->f[5].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)188); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)196); psq_store(c, ea, 0, 1, 0); } 
L_802C19A4:
c->f[1].d = c->ps1[1] = 0x1.2c00000000000p+8;
c->r[5] = c->r[1] + (uint32_t)188;
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)176;
{ uint32_t ea = c->r[5]; psq_load(c, ea, 2, 0, 0); }
c->r[6] = c->r[29] + (uint32_t)272;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
c->r[3]=p32(GetKartCtrl());
{ double v0 = (double)(float)(c->f[2].d * c->f[3].d), v1 = (double)(float)(c->ps1[2] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C19DCu; fn_802A2964(c);
c->r[3] = c->r[29] + (uint32_t)320;
c->r[4] = c->r[1] + (uint32_t)176;
c->r[5] = c->r[1] + (uint32_t)188;
c->lr = 0x802C19ECu; fn_800AA0A0(c);
c->r[3] = c->r[29];
c->r[4] = c->r[29] + (uint32_t)572;
c->r[5] = c->r[1] + (uint32_t)188;
c->lr = 0x802C19FCu; fn_80298B1C(c);
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[4] = 0x800000u;
c->r[6]=p32(GetKartCtrl());
c->r[3] = 0x0u;
c->r[5] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[0] = 0x2u;
{ uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
c->r[7] = LD32((c->r[5] + (uint32_t)128));
c->r[6] = LD32((c->r[7] + (uint32_t)16));
c->r[4] = c->r[6] | c->r[4];
ST32((c->r[7] + (uint32_t)16), c->r[4]); 
ST8((c->r[30] + (uint32_t)11), c->r[3]); 
ST8((c->r[30] + (uint32_t)10), c->r[0]); 
goto L_802C2120;
L_802C1A34:
c->r[29] = LD32((c->r[30] + (uint32_t)4));
;
{ uint32_t ea = (c->r[30] + (uint32_t)40); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)572); psq_load(c, ea, 0, 0, 0); }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)164); psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[7].d = v0; c->ps1[7] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)48); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)580); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)172); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)172); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v0 = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[5], c->ps1[7])); c->f[6].d = v0; c->ps1[6] = v1;  }
{ double v0 = (double)(float)(c->f[6].d + c->ps1[7]), v1 = (double)(float)(c->ps1[7]); c->f[6].d = v0; c->ps1[6] = v1;  }
c->cr[0] = FCMP(c->f[6].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C1AD8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[6].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C1A9C; }
c->f[4].u = c->f[6].u;
goto L_802C1AC0;
L_802C1A9C:
{ double v = 1.0 / sqrt(c->f[6].d); c->f[5].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[5].d; c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[5].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[5].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[6].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[4].u = c->f[0].u;
L_802C1AC0:
{ uint32_t ea = (c->r[1] + (uint32_t)164); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)172); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[4].d), v1 = (double)(float)(c->ps1[1] * c->f[4].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[4].d), v1 = (double)(float)(c->ps1[0] * c->f[4].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)164); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)172); psq_store(c, ea, 0, 1, 0); } 
L_802C1AD8:
c->f[1].d = c->ps1[1] = 0x1.2c00000000000p+8;
c->r[5] = c->r[1] + (uint32_t)164;
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)152;
{ uint32_t ea = c->r[5]; psq_load(c, ea, 2, 0, 0); }
c->r[6] = c->r[29] + (uint32_t)272;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
c->r[3]=p32(GetKartCtrl());
{ double v0 = (double)(float)(c->f[2].d * c->f[3].d), v1 = (double)(float)(c->ps1[2] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C1B10u; fn_802A2964(c);
c->r[3] = c->r[29] + (uint32_t)320;
c->r[4] = c->r[1] + (uint32_t)152;
c->r[5] = c->r[1] + (uint32_t)164;
c->lr = 0x802C1B20u; fn_800AA0A0(c);
c->r[3] = c->r[29];
c->r[4] = c->r[29] + (uint32_t)572;
c->r[5] = c->r[1] + (uint32_t)164;
c->lr = 0x802C1B30u; fn_80298B1C(c);
c->r[0] = LD32((c->r[29] + (uint32_t)1444));
c->r[0] = c->r[0] ? (uint32_t)GCN_CLZ32(c->r[0]) : 32;
c->r[0] = ROTL(c->r[0], 27) & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802C2120; }
c->r[3] = 0x0u;
c->r[0] = 0x3u;
ST8((c->r[30] + (uint32_t)11), c->r[3]); 
ST8((c->r[30] + (uint32_t)10), c->r[0]); 
c->r[4] = LD32(c->r[30]);
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_802C1BA8; }
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[29] = LD32((c->r[4] + (uint32_t)4));
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)448));
c->r[4] = c->r[29];
c->lr = 0x802C1B80u; fn_802BE898(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x8u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C1BA8; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802C1B98u; fn_802B2128(c);
c->r[3]=p32(p<RivalKart>(c->r[3])->getBodyCtrl());
c->r[4] = c->r[29];
c->r[5] = 0x0u;
c->lr = 0x802C1BA8u; fn_80245548(c);
L_802C1BA8:
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)448));
c->lr = 0x802C1BC0u; fn_802BE4DC(c);
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802C1BC8u; fn_8017EA84(c);
goto L_802C2120;
L_802C1BCC:
c->r[0] = LD8((c->r[30] + (uint32_t)8));
c->r[3] = c->r[1] + (uint32_t)116;
c->r[29] = LD32((c->r[30] + (uint32_t)4));
c->r[0] = c->r[0] | 0x20u;
ST8((c->r[30] + (uint32_t)8), c->r[0]); 
{ uint32_t ea = (c->r[30] + (uint32_t)40); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)572); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)48); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)580); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C1C04u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)116); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)124); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
c->f[31].u = c->f[1].u;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C1C8C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C1C50; }
c->f[30].u = c->f[4].u;
goto L_802C1C74;
L_802C1C50:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802C1C74:
{ uint32_t ea = (c->r[1] + (uint32_t)116); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)124); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)116); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)124); psq_store(c, ea, 0, 1, 0); } 
L_802C1C8C:
c->f[1].d = c->ps1[1] = 0x1.2c00000000000p+8;
c->r[5] = c->r[1] + (uint32_t)116;
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)104;
{ uint32_t ea = c->r[5]; psq_load(c, ea, 2, 0, 0); }
c->r[6] = c->r[29] + (uint32_t)272;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
c->r[3]=p32(GetKartCtrl());
{ double v0 = (double)(float)(c->f[2].d * c->f[29].d), v1 = (double)(float)(c->ps1[2] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C1CC4u; fn_802A2964(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)20;
c->f[1].d = c->ps1[1] = 0x1.2c00000000000p+9;
c->f[2].d = c->ps1[2] = 0x1.eb851e0000000p-6;
c->lr = 0x802C1CD8u; fn_802A272C(c);
c->r[3] = c->r[29] + (uint32_t)320;
c->r[4] = c->r[1] + (uint32_t)104;
c->r[5] = c->r[1] + (uint32_t)116;
c->lr = 0x802C1CE8u; fn_800AA0A0(c);
c->r[3] = c->r[29];
c->r[4] = c->r[29] + (uint32_t)572;
c->r[5] = c->r[1] + (uint32_t)116;
c->lr = 0x802C1CF8u; fn_80298C54(c);
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[3] = c->r[29] + (uint32_t)320;
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+4;
c->r[4] = c->r[1] + (uint32_t)128;
{ uint32_t ea = (c->r[1] + (uint32_t)128); STF32(ea, c->f[1].d); } 
c->r[5] = c->r[1] + (uint32_t)140;
{ uint32_t ea = (c->r[1] + (uint32_t)132); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); STF32(ea, c->f[0].d); } 
c->lr = 0x802C1D1Cu; fn_800AA04C(c);
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-4;
c->r[3] = c->r[29] + (uint32_t)320;
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)128;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)116;
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)128); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)132); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); STF32(ea, c->f[0].d); } 
c->lr = 0x802C1D48u; fn_800AA0A0(c);
c->r[3] = c->r[29];
c->r[4] = c->r[1] + (uint32_t)140;
c->r[5] = c->r[1] + (uint32_t)116;
c->lr = 0x802C1D58u; fn_80298BC8(c);
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+1;
{ uint32_t ea = (c->r[29] + (uint32_t)936); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(0))) { goto L_802C1D9C; }
c->r[0] = LD8((c->r[29] + (uint32_t)1459));
c->r[3]=p32(RCMGetManager());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=p32(RCMGetKartChecker(c->r[0]>>2));
p<KartChecker>(c->r[3])->endWarp(); c->r[0]=0;
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_802C1D94; }
c->r[0] = 0x3u;
ST32((c->r[3] + (uint32_t)52), c->r[0]); 
L_802C1D94:
c->r[0] = 0x1u;
goto L_802C1DA0;
L_802C1D9C:
c->r[0] = 0x0u;
L_802C1DA0:
c->r[0] = c->r[0] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802C2120; }
c->r[3] = 0x4u;
c->r[0] = 0x0u;
ST8((c->r[30] + (uint32_t)10), c->r[3]); 
ST8((c->r[30] + (uint32_t)11), c->r[0]); 
goto L_802C2120;
L_802C1DC0:
c->r[29] = LD32((c->r[30] + (uint32_t)4));
c->r[4] = c->r[30] + (uint32_t)20;
c->r[3]=p32(GetKartCtrl());
c->f[1].d = c->ps1[1] = 0x1.1800000000000p+7;
c->f[2].d = c->ps1[2] = 0x1.c28f5c0000000p-4;
c->lr = 0x802C1DD8u; fn_802A272C(c);
{ uint32_t ea = (c->r[30] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d = c->ps1[1] = 0x1.147ae20000000p+1;
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3] = LD32((c->r[29] + (uint32_t)236));
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802C1DF4u; fn_802A3AF4(c);
{ uint32_t ea = (c->r[30] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.5600000000000p+7;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802C1E48; }
c->f[2].d = c->ps1[2] = -0x1.a000000000000p+5;
c->r[3] = c->r[29] + (uint32_t)320;
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)80;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)92;
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[0].d); } 
c->lr = 0x802C1E30u; fn_800AA0A0(c);
c->r[3] = c->r[29];
c->r[4] = c->r[29] + (uint32_t)572;
c->r[5] = c->r[1] + (uint32_t)92;
c->lr = 0x802C1E40u; fn_80298B1C(c);
c->r[0] = 0x0u;
goto L_802C1E4C;
L_802C1E48:
c->r[0] = 0x1u;
L_802C1E4C:
c->r[0] = c->r[0] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C2120; }
c->r[0] = 0x6u;
c->r[6] = 0x0u;
ST8((c->r[30] + (uint32_t)10), c->r[0]); 
c->r[0] = 0x80u;
ST8((c->r[30] + (uint32_t)11), c->r[6]); 
c->r[31] = LD32((c->r[30] + (uint32_t)4));
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[4] & c->r[0];
c->r[3] = c->r[5] & c->r[6];
c->r[3] = c->r[3] ^ c->r[6];
c->r[0] = c->r[0] ^ c->r[6];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C1F60; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_802C1EE8; }
c->f[1].d = c->ps1[1] = 0x1.4000000000000p+6;
c->r[3] = c->r[31] + (uint32_t)320;
{ uint32_t ea = (c->r[31] + (uint32_t)932); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[4] = c->r[1] + (uint32_t)56;
c->f[0].d = c->ps1[0] = -0x1.a000000000000p+5;
c->r[5] = c->r[1] + (uint32_t)68;
{ double v = (double)(float)(c->f[1].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[2].d); } 
c->lr = 0x802C1ECCu; fn_800AA0A0(c);
c->r[3] = c->r[31];
c->r[4] = c->r[31] + (uint32_t)572;
c->r[5] = c->r[1] + (uint32_t)68;
c->lr = 0x802C1EDCu; fn_80298B1C(c);
c->r[0] = LD8((c->r[30] + (uint32_t)8));
c->r[0] = c->r[0] & 0xFFFFFFDFu;
ST8((c->r[30] + (uint32_t)8), c->r[0]); 
L_802C1EE8:
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802C1EF0u; fn_80180370(c);
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x1.2c00000000000p+9;
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(1))) { goto L_802C2120; }
c->r[0] = 0x0u;
c->r[4] = 0x1000000u;
ST8((c->r[30] + (uint32_t)10), c->r[0]); 
c->r[0] = 0xFFFFFFFFu;
c->r[3] = 0xFFFFFF7Fu;
c->r[5] = LD8((c->r[31] + (uint32_t)1459));
c->r[6]=p32(GetKartCtrl());
c->r[5] = ROTL(c->r[5], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
c->r[7] = LD32((c->r[5] + (uint32_t)128));
c->r[6] = LD32((c->r[7] + (uint32_t)16));
c->r[4] = c->r[6] | c->r[4];
ST32((c->r[7] + (uint32_t)16), c->r[4]); 
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = c->r[5] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[4] & c->r[3];
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = c->r[0] | 0x4000u;
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
goto L_802C2120;
L_802C1F60:
c->r[0] = 0xFFFFFFFFu;
c->r[3] = 0xFFFFFFFEu;
c->r[0] = c->r[5] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[4] & c->r[3];
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = c->r[0] | 0x80u;
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
ST32((c->r[31] + (uint32_t)1412), c->r[6]); 
goto L_802C2120;
L_802C1F8C:
c->r[3] = LD8((c->r[30] + (uint32_t)11));
c->r[4] = c->r[1] + (uint32_t)32;
c->f[2].d = c->ps1[2] = 0x1.9000000000000p+5;
c->r[5] = c->r[1] + (uint32_t)44;
c->r[0] = c->r[3] + (uint32_t)1;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
ST8((c->r[30] + (uint32_t)11), c->r[0]); 
c->r[29] = LD32((c->r[30] + (uint32_t)4));
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[29] + (uint32_t)320;
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
c->lr = 0x802C1FC8u; fn_800AA0A0(c);
c->r[3] = c->r[29];
c->r[4] = c->r[29] + (uint32_t)572;
c->r[5] = c->r[1] + (uint32_t)44;
c->lr = 0x802C1FD8u; fn_80298B1C(c);
c->r[0] = LD8((c->r[30] + (uint32_t)11));
c->cr[0] = CMPU(c->r[0], 0x5u);
if ((!CRB(2))) { goto L_802C2120; }
c->r[3] = 0x6u;
c->r[0] = 0x0u;
ST8((c->r[30] + (uint32_t)10), c->r[3]); 
ST8((c->r[30] + (uint32_t)11), c->r[0]); 
goto L_802C2120;
L_802C1FF8:
c->r[31] = LD32((c->r[30] + (uint32_t)4));
c->r[4] = 0x0u;
c->r[0] = 0x80u;
c->r[5] = LD32((c->r[31] + (uint32_t)1396));
c->r[6] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[5] & c->r[0];
c->r[3] = c->r[6] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C20F8; }
c->r[0] = LD32((c->r[31] + (uint32_t)1444));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_802C2080; }
c->f[1].d = c->ps1[1] = 0x1.4000000000000p+6;
c->r[3] = c->r[31] + (uint32_t)320;
{ uint32_t ea = (c->r[31] + (uint32_t)932); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[4] = c->r[1] + (uint32_t)8;
c->f[0].d = c->ps1[0] = -0x1.a000000000000p+5;
c->r[5] = c->r[1] + (uint32_t)20;
{ double v = (double)(float)(c->f[1].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
c->lr = 0x802C2064u; fn_800AA0A0(c);
c->r[3] = c->r[31];
c->r[4] = c->r[31] + (uint32_t)572;
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x802C2074u; fn_80298B1C(c);
c->r[0] = LD8((c->r[30] + (uint32_t)8));
c->r[0] = c->r[0] & 0xFFFFFFDFu;
ST8((c->r[30] + (uint32_t)8), c->r[0]); 
L_802C2080:
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802C2088u; fn_80180370(c);
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x1.2c00000000000p+9;
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(1))) { goto L_802C2120; }
c->r[0] = 0x0u;
c->r[4] = 0x1000000u;
ST8((c->r[30] + (uint32_t)10), c->r[0]); 
c->r[0] = 0xFFFFFFFFu;
c->r[3] = 0xFFFFFF7Fu;
c->r[5] = LD8((c->r[31] + (uint32_t)1459));
c->r[6]=p32(GetKartCtrl());
c->r[5] = ROTL(c->r[5], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
c->r[7] = LD32((c->r[5] + (uint32_t)128));
c->r[6] = LD32((c->r[7] + (uint32_t)16));
c->r[4] = c->r[6] | c->r[4];
ST32((c->r[7] + (uint32_t)16), c->r[4]); 
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = c->r[5] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[4] & c->r[3];
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = c->r[0] | 0x4000u;
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
goto L_802C2120;
L_802C20F8:
c->r[0] = 0xFFFFFFFFu;
c->r[3] = 0xFFFFFFFEu;
c->r[0] = c->r[6] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[5] & c->r[3];
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = c->r[0] | 0x80u;
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
ST32((c->r[31] + (uint32_t)1412), c->r[4]); 
L_802C2120:
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)272); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)256); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)240); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)224); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)212); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)292));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)288;
RET();
}
static void fn_802C2154(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)164); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[30] = c->r[3];
c->r[0] = 0x4u;
c->r[31] = LD32((c->r[3] + (uint32_t)4));
c->r[5] = 0x0u;
c->f[1].d = c->ps1[1] = 0x1.1dcf460000000p-3;
c->ctr = c->r[0];
L_802C219C:
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[4]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[0] = r; }
c->r[5] = c->r[5] + (uint32_t)1;
c->r[3] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[0] = c->r[3] + (uint32_t)192;
c->r[3] = LD32((c->r[4] + c->r[0]));
{ uint32_t ea = (c->r[3] + (uint32_t)268); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)268); STF32(ea, c->f[0].d); } 
c->ctr--; if ((c->ctr != 0)) {  goto L_802C219C; }
c->r[3] = LD16((c->r[30] + (uint32_t)12));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802C21E0; }
c->r[0] = c->r[3] + (uint32_t)-1;
ST16((c->r[30] + (uint32_t)12), c->r[0]); 
L_802C21E0:
c->r[0] = LD8((c->r[30] + (uint32_t)10));
c->cr[0] = CMPU(c->r[0], 0x6u);
if ((CRB(1))) { goto L_802C2A74; }
;
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[3]=p32(table_8036bfd4);
c->r[0] = LD32((c->r[3] + c->r[0]));
c->ctr = c->r[0];
switch (c->ctr) { case 0x802C2204u: goto L_802C2204; case 0x802C2318u: goto L_802C2318; case 0x802C24C4u: goto L_802C24C4; case 0x802C265Cu: goto L_802C265C; case 0x802C2880u: goto L_802C2880; case 0x802C2934u: goto L_802C2934; case 0x802C29B4u: goto L_802C29B4; default: return; }
L_802C2204:
c->r[4] = LD32((c->r[30] + (uint32_t)4));
c->r[3] = c->r[30];
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[4] + (uint32_t)616); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)612); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)608); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)724); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)720); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)716); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)748); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)744); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)740); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)712); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)708); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)704); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)736); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)732); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)728); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)1240); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)1236); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)1220); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)1216); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)972); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)1144); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)916); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)912); STF32(ea, c->f[0].d); } 
c->r[31] = LD32((c->r[30] + (uint32_t)4));
c->lr = 0x802C2274u; fn_802C0FF0(c);
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)616); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)724); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)720); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)716); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)748); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)712); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)708); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)704); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)736); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)732); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)728); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1240); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1236); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1220); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1216); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)972); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1144); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)916); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)912); STF32(ea, c->f[0].d); } 
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(RCMGetManager());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[4] = LD32(c->r[30]);
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=p32(RCMGetKartChecker(c->r[0]>>2));
p<KartChecker>(c->r[3])->beginWarp(p<JugemPoint>(c->r[4])); c->r[0]=1;
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_802C2304; }
c->r[0] = 0x1u;
ST32((c->r[3] + (uint32_t)52), c->r[0]); 
ST32((c->r[3] + (uint32_t)116), c->r[4]); 
L_802C2304:
c->r[3] = 0x0u;
c->r[0] = 0x1u;
ST8((c->r[30] + (uint32_t)11), c->r[3]); 
ST8((c->r[30] + (uint32_t)10), c->r[0]); 
goto L_802C2A74;
L_802C2318:
c->r[3] = LD8((c->r[30] + (uint32_t)11));
c->f[2].d = c->ps1[2] = 0x0.0p+0;
c->r[0] = c->r[3] + (uint32_t)1;
ST8((c->r[30] + (uint32_t)11), c->r[0]); 
c->r[3] = LD32((c->r[30] + (uint32_t)4));
{ uint32_t ea = (c->r[3] + (uint32_t)616); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)612); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)608); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)724); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)720); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)716); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)748); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)744); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)740); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)712); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)708); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)704); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)736); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)732); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)728); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1240); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1236); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1220); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1216); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)972); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)1144); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)916); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)912); STF32(ea, c->f[2].d); } 
c->r[0] = LD8((c->r[30] + (uint32_t)11));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802C2A74; }
c->r[29] = LD32((c->r[30] + (uint32_t)4));
;
{ uint32_t ea = (c->r[30] + (uint32_t)40); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)572); psq_load(c, ea, 0, 0, 0); }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[4].d - c->f[0].d), v1 = (double)(float)(c->ps1[4] - c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)140); psq_store(c, ea, 4, 0, 0); } 
{ double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[7].d = v0; c->ps1[7] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)48); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)580); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[1].d), v1 = (double)(float)(c->ps1[4] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)148); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)148); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ double v0 = (double)(float)(fma(c->f[6].d, c->f[6].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[6], c->ps1[6], c->ps1[7])); c->f[6].d = v0; c->ps1[6] = v1;  }
{ double v0 = (double)(float)(c->f[6].d + c->ps1[7]), v1 = (double)(float)(c->ps1[7]); c->f[6].d = v0; c->ps1[6] = v1;  }
c->cr[0] = FCMP(c->f[6].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C2434; }
c->cr[0] = FCMP(c->f[6].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C23F8; }
c->f[5].u = c->f[6].u;
goto L_802C241C;
L_802C23F8:
{ double v = 1.0 / sqrt(c->f[6].d); c->f[4].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[6].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[5].u = c->f[0].u;
L_802C241C:
{ uint32_t ea = (c->r[1] + (uint32_t)140); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)148); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[5].d), v1 = (double)(float)(c->ps1[1] * c->f[5].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[5].d), v1 = (double)(float)(c->ps1[0] * c->f[5].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)140); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)148); psq_store(c, ea, 0, 1, 0); } 
L_802C2434:
c->f[1].d = c->ps1[1] = 0x1.2c00000000000p+8;
c->r[5] = c->r[1] + (uint32_t)140;
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)128;
{ uint32_t ea = c->r[5]; psq_load(c, ea, 2, 0, 0); }
c->r[6] = c->r[29] + (uint32_t)272;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
c->r[3]=p32(GetKartCtrl());
{ double v0 = (double)(float)(c->f[2].d * c->f[3].d), v1 = (double)(float)(c->ps1[2] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C246Cu; fn_802A2964(c);
c->r[3] = c->r[29] + (uint32_t)320;
c->r[4] = c->r[1] + (uint32_t)128;
c->r[5] = c->r[1] + (uint32_t)140;
c->lr = 0x802C247Cu; fn_800AA0A0(c);
c->r[3] = c->r[29];
c->r[4] = c->r[29] + (uint32_t)572;
c->r[5] = c->r[1] + (uint32_t)140;
c->lr = 0x802C248Cu; fn_80298B1C(c);
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[4] = 0x800000u;
c->r[6]=p32(GetKartCtrl());
c->r[3] = 0x0u;
c->r[5] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[0] = 0x2u;
{ uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
c->r[7] = LD32((c->r[5] + (uint32_t)128));
c->r[6] = LD32((c->r[7] + (uint32_t)16));
c->r[4] = c->r[6] | c->r[4];
ST32((c->r[7] + (uint32_t)16), c->r[4]); 
ST8((c->r[30] + (uint32_t)11), c->r[3]); 
ST8((c->r[30] + (uint32_t)10), c->r[0]); 
goto L_802C2A74;
L_802C24C4:
c->r[29] = LD32((c->r[30] + (uint32_t)4));
;
{ uint32_t ea = (c->r[30] + (uint32_t)40); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)572); psq_load(c, ea, 0, 0, 0); }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)116); psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[7].d = v0; c->ps1[7] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)48); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)580); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)124); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)124); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v0 = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[5], c->ps1[7])); c->f[6].d = v0; c->ps1[6] = v1;  }
{ double v0 = (double)(float)(c->f[6].d + c->ps1[7]), v1 = (double)(float)(c->ps1[7]); c->f[6].d = v0; c->ps1[6] = v1;  }
c->cr[0] = FCMP(c->f[6].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C2568; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[6].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C252C; }
c->f[4].u = c->f[6].u;
goto L_802C2550;
L_802C252C:
{ double v = 1.0 / sqrt(c->f[6].d); c->f[5].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[5].d; c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[5].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[5].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[6].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[4].u = c->f[0].u;
L_802C2550:
{ uint32_t ea = (c->r[1] + (uint32_t)116); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)124); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[4].d), v1 = (double)(float)(c->ps1[1] * c->f[4].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[4].d), v1 = (double)(float)(c->ps1[0] * c->f[4].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)116); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)124); psq_store(c, ea, 0, 1, 0); } 
L_802C2568:
c->f[1].d = c->ps1[1] = 0x1.2c00000000000p+8;
c->r[5] = c->r[1] + (uint32_t)116;
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)104;
{ uint32_t ea = c->r[5]; psq_load(c, ea, 2, 0, 0); }
c->r[6] = c->r[29] + (uint32_t)272;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
c->r[3]=p32(GetKartCtrl());
{ double v0 = (double)(float)(c->f[2].d * c->f[3].d), v1 = (double)(float)(c->ps1[2] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C25A0u; fn_802A2964(c);
c->r[3] = c->r[29] + (uint32_t)320;
c->r[4] = c->r[1] + (uint32_t)104;
c->r[5] = c->r[1] + (uint32_t)116;
c->lr = 0x802C25B0u; fn_800AA0A0(c);
c->r[3] = c->r[29];
c->r[4] = c->r[29] + (uint32_t)572;
c->r[5] = c->r[1] + (uint32_t)116;
c->lr = 0x802C25C0u; fn_80298B1C(c);
c->r[0] = LD32((c->r[29] + (uint32_t)1444));
c->r[0] = c->r[0] ? (uint32_t)GCN_CLZ32(c->r[0]) : 32;
c->r[0] = ROTL(c->r[0], 27) & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802C2A74; }
c->r[3] = 0x0u;
c->r[0] = 0x3u;
ST8((c->r[30] + (uint32_t)11), c->r[3]); 
ST8((c->r[30] + (uint32_t)10), c->r[0]); 
c->r[4] = LD32(c->r[30]);
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_802C2638; }
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[29] = LD32((c->r[4] + (uint32_t)4));
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)448));
c->r[4] = c->r[29];
c->lr = 0x802C2610u; fn_802BE898(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x8u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C2638; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802C2628u; fn_802B2128(c);
c->r[3]=p32(p<RivalKart>(c->r[3])->getBodyCtrl());
c->r[4] = c->r[29];
c->r[5] = 0x0u;
c->lr = 0x802C2638u; fn_80245548(c);
L_802C2638:
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)448));
c->lr = 0x802C2650u; fn_802BE4DC(c);
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802C2658u; fn_8017EA84(c);
goto L_802C2A74;
L_802C265C:
c->r[0] = LD8((c->r[30] + (uint32_t)8));
c->r[3] = c->r[1] + (uint32_t)68;
c->r[29] = LD32((c->r[30] + (uint32_t)4));
c->r[0] = c->r[0] | 0x20u;
ST8((c->r[30] + (uint32_t)8), c->r[0]); 
{ uint32_t ea = (c->r[30] + (uint32_t)40); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)572); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)48); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)580); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C2694u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
c->f[31].u = c->f[1].u;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C271C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C26E0; }
c->f[30].u = c->f[4].u;
goto L_802C2704;
L_802C26E0:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802C2704:
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
L_802C271C:
c->f[1].d = c->ps1[1] = 0x1.2c00000000000p+8;
c->r[5] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)56;
{ uint32_t ea = c->r[5]; psq_load(c, ea, 2, 0, 0); }
c->r[6] = c->r[29] + (uint32_t)272;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
c->r[3]=p32(GetKartCtrl());
{ double v0 = (double)(float)(c->f[2].d * c->f[29].d), v1 = (double)(float)(c->ps1[2] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C2754u; fn_802A2964(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)20;
c->f[1].d = c->ps1[1] = 0x1.2c00000000000p+9;
c->f[2].d = c->ps1[2] = 0x1.eb851e0000000p-6;
c->lr = 0x802C2768u; fn_802A272C(c);
c->r[3] = c->r[29] + (uint32_t)320;
c->r[4] = c->r[1] + (uint32_t)56;
c->r[5] = c->r[1] + (uint32_t)68;
c->lr = 0x802C2778u; fn_800AA0A0(c);
c->r[3] = c->r[29];
c->r[4] = c->r[29] + (uint32_t)572;
c->r[5] = c->r[1] + (uint32_t)68;
c->lr = 0x802C2788u; fn_80298C54(c);
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[3] = c->r[29] + (uint32_t)320;
c->f[0].d = c->ps1[0] = 0x1.4000000000000p+4;
c->r[4] = c->r[1] + (uint32_t)80;
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[1].d); } 
c->r[5] = c->r[1] + (uint32_t)92;
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[0].d); } 
c->lr = 0x802C27ACu; fn_800AA04C(c);
c->f[2].d = c->ps1[2] = 0x1.99999a0000000p-4;
c->r[3] = c->r[29] + (uint32_t)320;
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)80;
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)68;
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[0].d); } 
c->lr = 0x802C27D8u; fn_800AA0A0(c);
c->r[3] = c->r[29];
c->r[4] = c->r[1] + (uint32_t)92;
c->r[5] = c->r[1] + (uint32_t)68;
c->lr = 0x802C27E8u; fn_80298BC8(c);
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+1;
{ uint32_t ea = (c->r[29] + (uint32_t)936); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
if ((!CRB(0))) { goto L_802C285C; }
c->r[0] = LD8((c->r[29] + (uint32_t)1459));
c->r[3]=p32(RCMGetManager());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3]=p32(RCMGetKartChecker(c->r[0]>>2));
p<KartChecker>(c->r[3])->endWarp(); c->r[0]=0;
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((!CRB(2))) { goto L_802C2824; }
c->r[0] = 0x3u;
ST32((c->r[3] + (uint32_t)52), c->r[0]); 
L_802C2824:
c->r[3]=p32(GetKartCtrl());
c->r[4] = c->r[30] + (uint32_t)20;
c->f[1].d = c->ps1[1] = 0x1.1800000000000p+7;
c->f[2].d = c->ps1[2] = 0x1.eb851e0000000p-6;
c->lr = 0x802C2838u; fn_802A272C(c);
{ uint32_t ea = (c->r[30] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d = c->ps1[1] = 0x1.147ae20000000p+1;
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3] = LD32((c->r[29] + (uint32_t)236));
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802C2854u; fn_802A3AF4(c);
c->r[0] = 0x1u;
goto L_802C2860;
L_802C285C:
c->r[0] = 0x0u;
L_802C2860:
c->r[0] = c->r[0] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802C2A74; }
c->r[3] = 0x4u;
c->r[0] = 0x0u;
ST8((c->r[30] + (uint32_t)10), c->r[3]); 
ST8((c->r[30] + (uint32_t)11), c->r[0]); 
goto L_802C2A74;
L_802C2880:
c->r[29] = LD32((c->r[30] + (uint32_t)4));
c->r[4] = c->r[30] + (uint32_t)20;
c->r[3]=p32(GetKartCtrl());
c->f[1].d = c->ps1[1] = 0x1.1800000000000p+7;
c->f[2].d = c->ps1[2] = 0x1.3333340000000p-3;
c->lr = 0x802C2898u; fn_802A272C(c);
{ uint32_t ea = (c->r[30] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d = c->ps1[1] = 0x1.147ae20000000p+1;
{ uint32_t ea = (c->r[29] + (uint32_t)1136); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3] = LD32((c->r[29] + (uint32_t)236));
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x802C28B4u; fn_802A3AF4(c);
{ uint32_t ea = (c->r[30] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d = c->ps1[0] = 0x1.1a00000000000p+7;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802C2910; }
c->f[1].d = c->ps1[1] = 0x1.4000000000000p+5;
c->r[3] = c->r[29] + (uint32_t)320;
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[4] = c->r[1] + (uint32_t)32;
c->f[0].d = c->ps1[0] = -0x1.4000000000000p+5;
c->r[5] = c->r[1] + (uint32_t)44;
{ double v = (double)(float)(c->f[1].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[1].d = c->ps1[1] = 0x0.0p+0;
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[2].d); } 
c->lr = 0x802C28F8u; fn_800AA0A0(c);
c->r[3] = c->r[29];
c->r[4] = c->r[29] + (uint32_t)572;
c->r[5] = c->r[1] + (uint32_t)44;
c->lr = 0x802C2908u; fn_80298B1C(c);
c->r[0] = 0x0u;
goto L_802C2914;
L_802C2910:
c->r[0] = 0x1u;
L_802C2914:
c->r[0] = c->r[0] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_802C2A74; }
c->r[3] = 0x5u;
c->r[0] = 0x0u;
ST8((c->r[30] + (uint32_t)10), c->r[3]); 
ST8((c->r[30] + (uint32_t)11), c->r[0]); 
goto L_802C2A74;
L_802C2934:
c->r[3] = LD8((c->r[30] + (uint32_t)11));
c->r[4] = c->r[1] + (uint32_t)8;
c->f[2].d = c->ps1[2] = 0x1.9000000000000p+5;
c->r[5] = c->r[1] + (uint32_t)20;
c->r[0] = c->r[3] + (uint32_t)1;
c->f[0].d = c->ps1[0] = -0x1.e000000000000p+4;
ST8((c->r[30] + (uint32_t)11), c->r[0]); 
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[29] = LD32((c->r[30] + (uint32_t)4));
{ uint32_t ea = (c->r[29] + (uint32_t)932); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->r[3] = c->r[29] + (uint32_t)320;
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ double v = (double)(float)(c->f[0].d * c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
c->lr = 0x802C2978u; fn_800AA0A0(c);
c->r[3] = c->r[29];
c->r[4] = c->r[29] + (uint32_t)572;
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x802C2988u; fn_80298B1C(c);
c->r[0] = LD8((c->r[30] + (uint32_t)11));
c->cr[0] = CMPU(c->r[0], 0x5u);
if ((!CRB(2))) { goto L_802C2A74; }
c->r[3] = 0x6u;
c->r[0] = 0x0u;
ST8((c->r[30] + (uint32_t)10), c->r[3]); 
ST8((c->r[30] + (uint32_t)11), c->r[0]); 
c->r[0] = LD8((c->r[30] + (uint32_t)8));
c->r[0] = c->r[0] & 0xFFFFFFDFu;
ST8((c->r[30] + (uint32_t)8), c->r[0]); 
goto L_802C2A74;
L_802C29B4:
c->r[31] = LD32((c->r[30] + (uint32_t)4));
c->r[4] = 0x0u;
c->r[0] = 0x80u;
c->r[5] = LD32((c->r[31] + (uint32_t)1396));
c->r[6] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[5] & c->r[0];
c->r[3] = c->r[6] & c->r[4];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C2A4C; }
c->r[3] = c->r[31] + (uint32_t)44;
c->lr = 0x802C29E8u; fn_80180370(c);
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d = c->ps1[0] = 0x1.2c00000000000p+9;
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(1))) { goto L_802C2A74; }
c->r[0] = 0x0u;
c->r[4] = 0x1000000u;
ST8((c->r[30] + (uint32_t)10), c->r[0]); 
c->r[0] = 0xFFFFFFFFu;
c->r[3] = 0xFFFFFF7Fu;
c->r[5] = LD8((c->r[31] + (uint32_t)1459));
c->r[6]=p32(GetKartCtrl());
c->r[5] = ROTL(c->r[5], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[6], y = c->r[5], r = x + y; c->r[5] = r; }
c->r[7] = LD32((c->r[5] + (uint32_t)128));
c->r[6] = LD32((c->r[7] + (uint32_t)16));
c->r[4] = c->r[6] | c->r[4];
ST32((c->r[7] + (uint32_t)16), c->r[4]); 
c->r[5] = LD32((c->r[31] + (uint32_t)1392));
c->r[4] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = c->r[5] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[4] & c->r[3];
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
goto L_802C2A74;
L_802C2A4C:
c->r[0] = 0xFFFFFFFFu;
c->r[3] = 0xFFFFFFFEu;
c->r[0] = c->r[6] & c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[0] = c->r[5] & c->r[3];
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)1396));
c->r[0] = c->r[0] | 0x80u;
ST32((c->r[31] + (uint32_t)1396), c->r[0]); 
ST32((c->r[31] + (uint32_t)1412), c->r[4]); 
L_802C2A74:
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)224); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)208); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)164); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)244));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)240;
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
static void fn_80298BC8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
c->r[0] = c->r[5];
c->r[5] = c->r[1] + (uint32_t)20;
ST32((c->r[1] + (uint32_t)44), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[0];
{ uint32_t ea = (c->r[31] + (uint32_t)572); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->lr = 0x80298C20u; fn_800AA504(c);
{ uint32_t ea = (c->r[31] + (uint32_t)728); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)728); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)736); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)736); psq_store(c, ea, 0, 1, 0); } 
c->r[31] = LD32((c->r[1] + (uint32_t)44));
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_80298C54(CPU* c) {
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
c->lr = 0x80298CACu; fn_800AA504(c);
{ uint32_t ea = (c->r[30] + (uint32_t)716); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = c->r[31]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)716); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)724); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)724); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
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
template<void(*F)(CPU*)> static __attribute__((noinline)) void run(KartCannon* self){
    alignas(16) uint8_t stk[1280];CPU c={};c.r[1]=p32(stk+sizeof(stk)-32);c.r[3]=p32(self);F(&c);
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
__attribute__((noinline)) void KartCannon::MakeCannon(){ddcannon::run<ddcannon::fn_802C0C38>(this);}
void KartCannon::DoKeep(){ddcannon::run<ddcannon::fn_802C0F88>(this);}
void KartCannon::SetPose(){ddcannon::run<ddcannon::fn_802C0FF0>(this);}
void KartCannon::DoCannonCrl(){ddcannon::run<ddcannon::fn_802C1690>(this);}
void KartCannon::DoDonkyCannonCrl(){ddcannon::run<ddcannon::fn_802C16C4>(this);}
void KartCannon::DoRainbowCannonCrl(){ddcannon::run<ddcannon::fn_802C2154>(this);}
// Original KeepWatch checks all prior rescue types first. The ground lookup for
// Jugem and the 0xff unsupported-geometry branch are mutually exclusive with
// Attr_Cannon, so this specialization cannot preempt a rescue or a pipe.
extern "C" __attribute__((noinline)) bool ddTryRetailCannon(KartBody* b){
    if(!b)return false;
    auto c=b->getCannon();if(!c)return false;
    if((b->mCarStatus&(0x81ULL<<32))||(c->mFlags&0x20))return true;
    if(b->mBodyGround.getAttribute()!=CrsGround::Attr_Cannon)return false;
    if(b->getChecker()->CheckSpecialDyn())return true;
    if(!b->mBodyGround.getCannonPoint()||!b->mBodyGround.getGeoCannon())return false;
    c->MakeCannon();return true;
}

#define DD_RETAIL_CANNON 1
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

// Original effect remover 8022c138: immediately terminate the camera-local
// speed-line effect. Pool nodes can be recycled; only delete the same ticket.
extern "C" __attribute__((noinline)) void ddExpireRetailDashLine(int k,int view){
    if(unsigned(k)>=8 || unsigned(view)>=4)return;
    auto &owner=ddcannon::lines[view];auto e=owner.owned[k];
    if(!e)return;
    if(auto mgr=JPEffectMgr::getEffectMgr())
        if(ddSceneEmitterLive&&ddSceneEmitterLive(e,owner.ticket[k]))mgr->deleteEmtCam(e,view);
    owner.owned[k]=nullptr;owner.ticket[k]=0;
}
