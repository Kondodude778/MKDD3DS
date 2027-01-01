#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/Course/CrsGround.h"
#include "Sato/RivalBodyCtrl.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartCamera.h"
#include "Yamamoto/KartPipe.h"

#include "JSystem/JAudio/JASFakeMatch2.h"

void KartPipe::Init(int idx)
{
    mBody = GetKartCtrl()->getKartBody(idx);
    mFlags = 0;
    mState = 0;
}

void KartPipe::MakePipe() {
    KartBody *body = mBody;
    u8 kartNo = body->mMynum;

    body->getGame()->MakeClear();
    body->mCarStatus &= (0x40000 | 0x1000);
    body->_584 = 0x10;

    mState = 0;
    mTimer = 0;

    body->getItem()->ReleseWanWan();

    body->mCarStatus |= (0x100000000000ull);
    body->mCarStatus &= ~(0x80000000ull | 0xB00000ull | 0x2000ull);

    GetKartCtrl()->getKartAnime(body->mMynum)->mFlags &= ~(0x400000ull | 0x2000ull);
    body->mCarStatus &= ~(0x1000000000000ull | 0x800000000000ull | 0x2ull | 0x1ull);

    body->getDamage()->ClrAllDamage();

    if( GetKartCtrl()->getKartAnime(body->mMynum)->IsDamage(body->mMynum) == true) {
        GetKartCtrl()->getKartAnime(body->mMynum)->mFlags |= (0x40000ull);
    }

    body->getDamage()->SetDriverEndDamageAnime();
#ifndef REGION_EU // NOTE: got added in NTSC-U build?
    if (GetKartCtrl()->getKartAnime(body->mMynum)->IsBurnAnime(body->mMynum))
    {
        GetKartCtrl()->getKartAnime(body->mMynum)->mFlags |= (0x80000000ull);
    }
#endif

    mSpeed = GetKartCtrl()->GetCarSpeed(kartNo);
    RCMGetKartChecker(kartNo)->stillRabbitTimer();
}

void KartPipe::DoKeep()
{
    KartBody *body = mBody;

    body->mVel.zero();
    body->_2cc.zero();
    body->mWg.zero();
    body->_2c0.zero();
    body->_2d8.zero();

    body->_4d8 = 0.0f;
    body->_4d4 = 0.0f;
    body->_4c4 = 0.0f;
    body->_4c0 = 0.0f;
    body->_3c8 = 0.0f;
    body->_3cc = 0.0f;
    body->mTireAngle = 0.0f;
    body->_394 = 0.0f;
    body->mLiftframe = 0.0f;
}

void KartPipe::DoCatch()
{
    KartBody *body = mBody;
    mPoint = body->mBodyGround.getPipePoint();
    mCameraID = mPoint->getCameraID();
    RCMGetKartChecker(body->mMynum)->beginWarp(nullptr);
}



void KartPipe::DoShoot()
{
    KartBody *body = mBody;

    f32 scale = 800.0f * body->_3a4;

    body->_2cc.x = body->_308.x * scale;
    body->_2cc.y = body->_308.y * scale;
    body->_2cc.z = body->_308.z * scale;
    f32 yInc = 800.0f * body->_3a4;
    body->_2cc.y += (yInc);

    RCMGetKartChecker(body->mMynum)->endWarp();
}
void KartPipe::DoCheckOutView() 
{
    KartBody *body = mBody;
    RaceMgr::getManager()->getCourse()->getCrsData()->getCameraData(mCameraID);
     
    if(_c < 0xffff)
        _c++;

    if (_c == 15)
    {
        if (GetKartCtrl()->CheckCamera(body->mMynum))
        {
            int camNum = GetKartCtrl()->GetCameraNum(body->mMynum);

            if (GetKartCtrl()->getKartCam(camNum)->GetCameraMode() != 2)
            {
                GetKartCtrl()->getKartCam(camNum)->ClrFlag(0x400);
            }
        }
        this->mState = 5;
        this->mTimer = 0;
    }
}

void KartPipe::DoCheckEnd() 
{
    KartBody *body = mBody;
    mTimer++;

    if(mTimer != 10)
        return;

    RCMGetKartChecker(body->mMynum)->resumeRabbitTimer();
    mFlags &= ~0x20;

    body->mCarStatus &= ~0x100000000000;
    body->_584 = 0;

    mState = 6;
    mTimer = 0;
}

void KartPipe::DoPipeCrl()
{
    KartBody *body = mBody;
    switch (mState)
    {
    case 0:
        DoCatch();
        mState = 1;
        mTimer = 0;
        body->getStrat()->DoMotor(MotorManager::MotorType_22);
        GetKartCtrl()->getKartSound(body->mMynum)->DoKartsetSeSound(0x10055);
        break;
    case 1:
        mSpeed = GetKartCtrl()->fcnvge(mSpeed, 0.0f, 5.0f, 5.0f);
        if (mSpeed > 100.0f)
        {
            mSpeed = 100.0f;
        }
        mTimer++;
        body->mBodyGround.reset();
        mSpeed = 140.0f;
        
        SetPose();

        if(GetKartCtrl()->CheckCamera(body->mMynum)) {
            int camNum = GetKartCtrl()->GetCameraNum(body->mMynum);

            if (GetKartCtrl()->getKartCam(camNum)->GetCameraMode() == 2)
            {
                GetKartCtrl()->getKartCam(camNum)->GetDemoCam()->InitID();
            }
            else
            {
                GetKartCtrl()->getKartCam(camNum)->InitPipeView();
                GetKartCtrl()->getKartCam(camNum)->SetFlag(0x400);
            }
        }

        this->mState = 2;
        this->mTimer = 0;
        break;
    case 2:
    {
        mFlags |= 0x20;
        mTimer++;
        if (mTimer == 2)
        {
            mState = 3;
            mTimer = 0;
        }
        break;
    }
    case 3:
    {
        DoShoot();
        mState = 4;
        mTimer = 0;
        _c = 0;
        break;
    }
    case 4:
        DoCheckOutView();
        break;
        break;
    case 5:
        DoCheckEnd();
        break;
    }
}

void KartPipe::DoAfterPipeCrl()
{
    switch (mState)
    {
    case 2:
        DoKeep();
        break;
    }
}
// Original PAL pipe arrival basis: native normalized cross products follow retail rounding.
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
namespace ddpipepose {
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
static void fn_802BE898(CPU*c){SELF(KartTarget)->DoSearchRescueTarget(p<CLPoint>(R(4)));}
static void fn_802B2128(CPU*c){R(3)=p32(SELF(KartCtrl)->getKartEnemy(R(4)));}
static void fn_80245548(CPU*c){SELF(RivalBodyCtrl)->comebackRescure(p<CLPoint>(R(4)),bool(R(5)));}
static void fn_802B1AE8(CPU*c){c->f[1].d=SELF(KartCtrl)->GetKartBodyOffset(R(4));}
static void fn_802BE4DC(CPU*c){SELF(KartTarget)->DoSearchTarget(R(4));}
static void fn_802D4894(CPU*);
static void fn_800A9740(CPU*);
static void fn_800AA504(CPU*);
static void fn_802D4894(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[23].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 23, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)84); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[29] = c->r[3];
c->r[31] = LD32((c->r[3] + (uint32_t)4));
{ uint32_t ea = (c->r[31] + (uint32_t)776); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)780); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)784); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
c->r[4] = LD32(c->r[3]);
{ uint32_t ea = (c->r[31] + (uint32_t)572); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
c->cr[0] = CMPU(c->r[4], 0x0u);
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[24].d = v; c->ps1[24] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)580); double v = LDF32(ea); c->f[23].d = v; c->ps1[23] = v; }
if ((CRB(2))) { goto L_802D4C28; }
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
c->r[30] = LD32((c->r[4] + (uint32_t)4));
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)448));
c->r[4] = c->r[30];
c->lr = 0x802D4944u; fn_802BE898(c);
c->r[0] = LD32((c->r[31] + (uint32_t)1400));
c->r[0] = c->r[0] & 0x8u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802D496C; }
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802D495Cu; fn_802B2128(c);
c->r[3]=p32(p<RivalKart>(c->r[3])->getBodyCtrl());
c->r[4] = c->r[30];
c->r[5] = 0x0u;
c->lr = 0x802D496Cu; fn_80245548(c);
L_802D496C:
c->r[4] = LD32(c->r[29]);
c->r[3] = LD32(c->r[4]);
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802D498C; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[24].d = v; c->ps1[24] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[23].d = v; c->ps1[23] = v; }
goto L_802D4998;
L_802D498C:
c->f[23].d = c->ps1[23] = 0x0.0p+0;
c->f[24].u = c->f[23].u;
c->f[25].u = c->f[23].u;
L_802D4998:
c->r[4] = LD32(c->r[4]);
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_802D4A10; }
c->r[3] = LDS16((c->r[4] + (uint32_t)12));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)56), c->r[0]); 
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[1].d = 0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)60), c->r[3]); 
c->f[2].d = c->ps1[2] = 0x1.a36e2e0000000p-14;
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)64), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
ST32((c->r[1] + (uint32_t)72), c->r[0]); 
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
c->r[0] = LDS16((c->r[4] + (uint32_t)14));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
c->r[0] = LDS16((c->r[4] + (uint32_t)16));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)76), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
L_802D4A10:
c->f[1].d = c->ps1[1] = 0x0.0p+0;
c->r[3] = c->r[1] + (uint32_t)32;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p+0;
c->r[4] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
c->r[5] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
c->lr = 0x802D4A34u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802D4AB8; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802D4A7C; }
c->f[31].u = c->f[4].u;
goto L_802D4AA0;
L_802D4A7C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802D4AA0:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802D4AB8:
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x802D4AC8u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[27].d, c->f[27].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[27], c->ps1[27], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802D4B4C; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802D4B10; }
c->f[30].u = c->f[4].u;
goto L_802D4B34;
L_802D4B10:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802D4B34:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_802D4B4C:
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x802D4B5Cu; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[26].d, c->f[26].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[26], c->ps1[26], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802D4BE0; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802D4BA4; }
c->f[29].u = c->f[4].u;
goto L_802D4BC8;
L_802D4BA4:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_802D4BC8:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); } 
L_802D4BE0:
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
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
L_802D4C28:
{ uint32_t ea = (c->r[31] + (uint32_t)284); STF32(ea, c->f[25].d); } 
c->r[3] = c->r[31] + (uint32_t)272;
c->r[4] = c->r[31] + (uint32_t)320;
{ uint32_t ea = (c->r[31] + (uint32_t)300); STF32(ea, c->f[24].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)316); STF32(ea, c->f[23].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)572); STF32(ea, c->f[25].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)576); STF32(ea, c->f[24].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)580); STF32(ea, c->f[23].d); } 
c->lr = 0x802D4C4Cu; fn_800A9740(c);
c->r[3]=p32(GetKartCtrl());
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->lr = 0x802D4C58u; fn_802B1AE8(c);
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
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)448));
c->lr = 0x802D4CE8u; fn_802BE4DC(c);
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
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 23, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[23].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)84); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)244));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)240;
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
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[3].d, -c->f[4].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[3], -c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[6].d, -c->f[7].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[6], -c->ps1[7])); c->f[8].d = v0; c->ps1[8] = v1;  }
{ double v0 = c->ps1[5], v1 = c->ps1[5]; c->f[9].d = v0; c->ps1[9] = v1; }
{ double v0 = c->f[5].d, v1 = c->ps1[8]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 9, 1, 0); } 
{ double v0 = -c->f[10].d, v1 = -c->ps1[10]; c->f[10].d = v0; c->ps1[10] = v1; }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_store(c, ea, 10, 0, 0); } 
RET();
}
static __attribute__((noinline)) void apply(KartPipe*self){
    alignas(16) u8 stk[1024];CPU c={};c.r[1]=p32(stk+sizeof(stk)-32);c.r[3]=p32(self);fn_802D4894(&c);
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
__attribute__((noinline)) void KartPipe::SetPose(){ddpipepose::apply(this);}
