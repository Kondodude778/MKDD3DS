#include "Yamamoto/KartTumble.h"

#include "JSystem/JAudio/JASFakeMatch2.h"

// comments inside functions are inline functions being called in that function

























// Three original retail reactions. Limited to hit-list slot 9 or the true
// opponent stored by contact resolution; bad pointers never invent a hit.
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
namespace ddrollhit {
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
static void fn_8022C340(CPU*c){JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(R(3)),R(4),*p<JGeometry::TVec3f>(R(5)),R(6));}
static void fn_802A8AAC(CPU*c){SELF(KartStrat)->DoMotor(MotorManager::MotorType(R(4)));}
static void fn_802AD274(CPU*c){SELF(KartGame)->MakeClear();}
static void fn_802AEBF0(CPU*c){SELF(KartGame)->ItemWatchMan(p<ItemObj>(R(4)));}
static void fn_802BB368(CPU*c){SELF(KartItem)->FallItem();}
static void fn_802BB880(CPU*c){SELF(KartItem)->ReleseWanWan();}
static void fn_802BD640(CPU*c){SELF(KartSound)->DoRollCrashStartSound();}
static void fn_802BE26C(CPU*c){SELF(KartSound)->DoRollCrashVoice();}
static void fn_802C5A14(CPU*c){R(3)=SELF(KartCheck)->CheckCrash();}
static void fn_802C6DB8(CPU*c){SELF(KartDamage)->SetBigDamageAnime();}
static void fn_802C8528(CPU*c){SELF(KartCrash)->SetMatchlessTimer();}
static void fn_802C866C(CPU*c){SELF(KartCrash)->SaveDir();}
static void fn_802C8920(CPU*c){SELF(KartCrash)->NonRescue();}
static void fn_802C38EC(CPU*);
static void fn_802C4104(CPU*);
static void fn_802C44B0(CPU*);
static void fn_802A2964(CPU*);
static void fn_80298B1C(CPU*);
static void fn_800AA4A0(CPU*);
static void fn_800AA504(CPU*);
static void fn_802C38EC(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[31] = LD32(c->r[3]);
c->r[30] = c->r[3];
c->r[0] = LD8((c->r[3] + (uint32_t)4));
c->r[28] = c->r[4];
c->r[3] = LD8((c->r[31] + (uint32_t)1459));
c->r[5]=p32(GetItemObjMgr());
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
c->r[3] = (uint32_t)((int32_t)c->r[3] * 68);
c->r[29] = c->r[3] + (uint32_t)44;
c->r[29]=p32(GetItemObjMgr()->getKartHitList(p<KartBody>(c->r[31])->mMynum)->mObjects);
if ((!CRB(2))) { goto L_802C3CB0; }
c->r[3] = LD32((c->r[31] + (uint32_t)200));
c->lr = 0x802C3968u; fn_802C5A14(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C3974; }
goto L_802C3CB0;
L_802C3974:
c->r[3] = 0x4u;
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)1412), c->r[3]); 
c->r[4] = c->r[28];
ST32((c->r[31] + (uint32_t)1416), c->r[0]); 
ST8((c->r[30] + (uint32_t)5), c->r[0]); 
c->r[5]=LD32(c->r[29]+36); if(!c->r[5])return;
c->r[3] = LD32((c->r[31] + (uint32_t)240));
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
c->lr = 0x802C39A8u; fn_802AEBF0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[31] + (uint32_t)572); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d - c->f[2].d), v1 = (double)(float)(c->ps1[0] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)580); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C39D8u; fn_800AA4A0(c);
c->r[3] = c->r[31] + (uint32_t)776;
c->r[4] = c->r[1] + (uint32_t)44;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x802C39E8u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x802C39F0u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)780); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[31] + (uint32_t)776); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x802C3A18u; fn_80026AE0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[5] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[30] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[6] = c->r[31] + (uint32_t)272;
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); } 
c->f[30].d = c->ps1[30] = -0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); } 
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[5]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C3A60u; fn_802A2964(c);
c->f[2].d = c->ps1[2] = 0x0.0p+0;
;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ uint32_t ea = (c->r[30] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)16); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[26].d, c->f[26].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[26], c->ps1[26], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C3AE8; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C3AAC; }
c->f[29].u = c->f[4].u;
goto L_802C3AD0;
L_802C3AAC:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_802C3AD0:
{ uint32_t ea = (c->r[30] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_802C3AE8:
c->r[0] = 0x0u;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
ST16((c->r[31] + (uint32_t)1428), c->r[0]); 
c->f[0].d = c->ps1[0] = 0x1.5c549c0000000p-1;
{ uint32_t ea = (c->r[31] + (uint32_t)1204); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1212); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)220));
c->lr = 0x802C3B08u; fn_802C8920(c);
c->r[3] = 0x100000u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)8192;
c->r[0] = c->r[4] | c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[3] = LD32((c->r[31] + (uint32_t)220));
c->lr = 0x802C3B24u; fn_802C866C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->lr = 0x802C3B2Cu; fn_802AD274(c);
c->r[3] = LD32((c->r[31] + (uint32_t)204));
c->lr = 0x802C3B34u; fn_802C6DB8(c);
c->r[3] = LD32((c->r[31] + (uint32_t)244));
c->lr = 0x802C3B3Cu; fn_802BB368(c);
c->f[2].d = c->ps1[2] = 0x0.0p+0;
;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)616); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)724); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)720); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)716); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)748); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 3, 0, 0); }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[25].d, c->f[25].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[25], c->ps1[25], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C3BE4; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C3BA8; }
c->f[28].u = c->f[4].u;
goto L_802C3BCC;
L_802C3BA8:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[28].u = c->f[0].u;
L_802C3BCC:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); } 
L_802C3BE4:
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = c->r[1] + (uint32_t)44;
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[31] + (uint32_t)572;
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[1].d); } 
c->f[27].d = c->ps1[27] = 0x1.4000000000000p+6;
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[5]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)932); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C3C44u; fn_80298B1C(c);
c->r[3] = LD8((c->r[30] + (uint32_t)4));
c->r[0] = 0x3Cu;
c->r[3] = c->r[3] | 0x1u;
ST8((c->r[30] + (uint32_t)4), c->r[3]); 
ST16((c->r[30] + (uint32_t)20), c->r[0]); 
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802C3C70u; fn_802BD640(c);
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802C3C88u; fn_802BE26C(c);
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[31] + (uint32_t)572;
c->r[3] = 0x0u;
c->r[6] = 0x1u;
c->lr = 0x802C3C9Cu; fn_8022C340(c);
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[4] = 0xBu;
c->lr = 0x802C3CA8u; fn_802A8AAC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)220));
c->lr = 0x802C3CB0u; fn_802C8528(c);
L_802C3CB0:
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
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
c->r[0] = LD32((c->r[1] + (uint32_t)196));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)192;
RET();
}
static void fn_802C4104(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[25].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 25, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[0] = LD8((c->r[3] + (uint32_t)4));
c->r[30] = c->r[3];
c->r[31] = LD32(c->r[3]);
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802C4464; }
c->r[3] = LD32((c->r[31] + (uint32_t)200));
c->lr = 0x802C4168u; fn_802C5A14(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802C4174; }
goto L_802C4464;
L_802C4174:
c->r[0] = 0x4u;
c->r[5] = c->r[1] + (uint32_t)20;
ST32((c->r[31] + (uint32_t)1412), c->r[0]); 
c->r[0] = 0x0u;
c->f[30].d = c->ps1[30] = -0x1.0000000000000p+0;
c->r[4] = c->r[30] + (uint32_t)8;
ST32((c->r[31] + (uint32_t)1416), c->r[0]); 
c->r[6] = c->r[31] + (uint32_t)272;
ST8((c->r[30] + (uint32_t)5), c->r[0]); 
c->r[3] = LD32((c->r[31] + (uint32_t)268)); if(!c->r[3])return;
{ uint32_t ea = (c->r[31] + (uint32_t)576); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)572); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)580); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)572); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
c->r[3]=p32(GetKartCtrl());
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ double v0 = (double)(float)(c->f[0].d - c->f[2].d), v1 = (double)(float)(c->ps1[0] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)580); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 2, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[5]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C4214u; fn_802A2964(c);
c->f[2].d = c->ps1[2] = 0x0.0p+0;
;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ uint32_t ea = (c->r[30] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)16); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[26].d, c->f[26].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[26], c->ps1[26], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C429C; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C4260; }
c->f[29].u = c->f[4].u;
goto L_802C4284;
L_802C4260:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_802C4284:
{ uint32_t ea = (c->r[30] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_802C429C:
c->r[0] = 0x0u;
c->f[1].d = c->ps1[1] = 0x0.0p+0;
ST16((c->r[31] + (uint32_t)1428), c->r[0]); 
c->f[0].d = c->ps1[0] = 0x1.5c549c0000000p-1;
{ uint32_t ea = (c->r[31] + (uint32_t)1204); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)1212); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)220));
c->lr = 0x802C42BCu; fn_802C8920(c);
c->r[3] = 0x100000u;
c->r[4] = LD32((c->r[31] + (uint32_t)1392));
c->r[0] = c->r[3] + (uint32_t)8192;
c->r[0] = c->r[4] | c->r[0];
ST32((c->r[31] + (uint32_t)1392), c->r[0]); 
c->r[3] = LD32((c->r[31] + (uint32_t)220));
c->lr = 0x802C42D8u; fn_802C866C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)240));
c->lr = 0x802C42E0u; fn_802AD274(c);
c->r[3] = LD32((c->r[31] + (uint32_t)204));
c->lr = 0x802C42E8u; fn_802C6DB8(c);
c->r[3] = LD32((c->r[31] + (uint32_t)244));
c->lr = 0x802C42F0u; fn_802BB880(c);
c->f[2].d = c->ps1[2] = 0x0.0p+0;
;
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)616); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)608); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)724); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)720); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)716); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)748); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)744); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)740); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[25].d, c->f[25].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[25], c->ps1[25], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C4398; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C435C; }
c->f[28].u = c->f[4].u;
goto L_802C4380;
L_802C435C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[28].u = c->f[0].u;
L_802C4380:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_802C4398:
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[31] + (uint32_t)572;
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
c->f[0].d = c->ps1[0] = 0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); } 
c->f[27].d = c->ps1[27] = 0x1.4000000000000p+6;
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[5]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)932); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C43F8u; fn_80298B1C(c);
c->r[3] = LD8((c->r[30] + (uint32_t)4));
c->r[0] = 0x3Cu;
c->r[3] = c->r[3] | 0x1u;
ST8((c->r[30] + (uint32_t)4), c->r[3]); 
ST16((c->r[30] + (uint32_t)20), c->r[0]); 
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802C4424u; fn_802BD640(c);
c->r[0] = LD8((c->r[31] + (uint32_t)1459));
c->r[3]=p32(GetKartCtrl());
c->r[0] = ROTL(c->r[0], 2) & 0xFFFFFFFCu;
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[3] = r; }
c->r[3] = LD32((c->r[3] + (uint32_t)416));
c->lr = 0x802C443Cu; fn_802BE26C(c);
c->r[4] = LD8((c->r[31] + (uint32_t)1459));
c->r[5] = c->r[31] + (uint32_t)572;
c->r[3] = 0x0u;
c->r[6] = 0x1u;
c->lr = 0x802C4450u; fn_8022C340(c);
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[4] = 0xBu;
c->lr = 0x802C445Cu; fn_802A8AAC(c);
c->r[3] = LD32((c->r[31] + (uint32_t)220));
c->lr = 0x802C4464u; fn_802C8528(c);
L_802C4464:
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
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 25, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[25].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)180));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)176;
RET();
}
static void fn_802C44B0(CPU* c) {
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
c->r[31] = LD32(c->r[3]);
c->r[4] = c->r[1] + (uint32_t)44;
c->r[3] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)8;
c->r[6] = LD32((c->r[31] + (uint32_t)268)); if(!c->r[6])return;
{ uint32_t ea = (c->r[31] + (uint32_t)584); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[6] + (uint32_t)584); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)588); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[6] + (uint32_t)592); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[1].d - c->f[2].d), v1 = (double)(float)(c->ps1[1] - c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)592); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)776); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[6] + (uint32_t)776); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)784); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[6] + (uint32_t)784); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C4550u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x802C4558u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x802C4580u; fn_80026AE0(c);
c->f[3].u = c->f[1].u & 0x7FFFFFFFFFFFFFFFull;
c->f[2].d = c->ps1[2] = 0x1.6800000000000p+7;
c->f[1].d = c->ps1[1] = 0x1.920c4a0000000p+1;
c->f[0].d = c->ps1[0] = 0x1.6800000000000p+6;
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(0))) { goto L_802C466C; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d = c->ps1[1] = 0x1.0000000000000p+5;
c->f[0].d = c->ps1[0] = 0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802C4624; }
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802C45E8; }
c->f[30].u = c->f[4].u;
goto L_802C460C;
L_802C45E8:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d = c->ps1[2] = 0x1.0000000000000p-1;
c->f[0].d = c->ps1[0] = 0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_802C460C:
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 0, 1, 0); } 
L_802C4624:
c->f[0].d = c->ps1[0] = 0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)44;
c->f[29].d = c->ps1[29] = 0x1.f400000000000p+8;
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
c->r[4] = c->r[31] + (uint32_t)572;
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = c->r[5]; psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)932); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802C466Cu; fn_80298B1C(c);
L_802C466C:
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
static KartBody*owner(KartTumble*t){return p<KartBody>(LD32(p32(t)));}
template<void(*F)(CPU*)> static __attribute__((noinline)) void step(KartTumble*t,ItemObj*i){
    alignas(16) u8 stack[1024];CPU v={};v.r[1]=p32(stack+sizeof(stack)-32);v.r[3]=p32(t);v.r[4]=p32(i);F(&v);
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
__attribute__((noinline)) void KartTumble::MakeWanWanTumble(ItemObj*i){
    auto b=ddrollhit::owner(this);if(!b||!i||!GetItemObjMgr()||unsigned(b->mMynum)>=8||!GetItemObjMgr()->getKartHitList(b->mMynum)->mObjects[9])return;
    ddrollhit::step<ddrollhit::fn_802C38EC>(this,i);
}
__attribute__((noinline)) void KartTumble::MakeStarTumble(){
    auto b=ddrollhit::owner(this);if(b&&b->mUnkSub10c)ddrollhit::step<ddrollhit::fn_802C4104>(this,nullptr);
}
__attribute__((noinline)) void KartTumble::MakeDashTumble(){
    auto b=ddrollhit::owner(this);if(b&&b->mUnkSub10c)ddrollhit::step<ddrollhit::fn_802C44B0>(this,nullptr);
}

// GM4P01 KartTumble Init 802c38b4, shell contact 802c3cfc, cooldown
// 802c5750, rollover continuation 802c5778. Entry is the existing
// ItemObjMgr hit reaction slot 11, not the visual shell model index.
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/KartGame.h"
#include "Yamamoto/KartStrat.h"
#include "Yamamoto/KartCrash.h"
#include "Yamamoto/KartDamage.h"
#include "Yamamoto/KartItem.h"
#include "Sato/ItemObjMgr.h"
#include "Sato/JPEffectPerformer.h"
namespace {
using TumbleV=JGeometry::TVec3f;
static KartBody *tumbleBody(const KartTumble*t){KartBody*b;__builtin_memcpy(&b,t->_0,4);return b;}
static TumbleV tumbleNormalize(TumbleV v){
    float sq=__builtin_fmaf(v.z,v.z,v.x*v.x)+v.y*v.y;
    if(sq>32.f*1.1920928955078125e-7f){
        float q=(float)(1.0/__builtin_sqrt((double)sq));
        q=(.5f*q)*(-__builtin_fmaf(sq,q*q,-3.f));
        v.x*=q;v.y*=q;v.z*=q;
    }
    return v;
}
static TumbleV tumbleLocal(const Mtx m,const TumbleV&v){
    auto col=[&](int i){return __builtin_fmaf(m[2][i],v.z,__builtin_fmaf(m[0][i],v.x,m[1][i]*v.y));};
    return TumbleV(col(0),col(1),col(2));
}
}
void KartTumble::Init(int k){
    auto b=GetKartCtrl()->getKartBody(k);__builtin_memcpy(_0,&b,4);_0[4]=_0[5]=0;
    u16 zero=0;__builtin_memcpy(_14,&zero,2);_8.zero();
}
void KartTumble::DoTumbleCrl(){
    u16 ticks;__builtin_memcpy(&ticks,_14,2);
    if(ticks){--ticks;__builtin_memcpy(_14,&ticks,2);}else _0[4]&=~1u;
}
void KartTumble::DoAfterTumbleCrl(){
    auto b=tumbleBody(this);
    if(!(b->mCarStatus&(8ULL<<32)))GetKartCtrl()->getKartSound(b->mMynum)->DoRollCrashSound();
    if(b->_588!=0)return;
    u16 tick=++b->_594;
    if(tick>=80||(tick>20&&b->mTouchNum>=3))b->_588=1;
    float &x=b->_4b4;x=__builtin_fmaf(.8f,b->_4bc-x,x);if(x<.001&&x>-.001)x=0.f;
    if(tick<=20){
        b->mWg.x=__builtin_fmaf(x,_8.z,b->mWg.x*.4f);
        b->mWg.y*=.4f;
        b->mWg.z=__builtin_fmaf(x,-_8.x,b->mWg.z*.4f);
    }
}
void KartTumble::MakeKameTumble(ItemObj* causing){
    auto b=tumbleBody(this);if((_0[4]&1)||b->getChecker()->CheckCrash())return;
    auto list=GetItemObjMgr()->getKartHitList(b->mMynum);
    if(!list||!list->mObjects[11])return; // not an active shell collision
    auto &pos=list->mObjects[11]->getPos();
    b->_584=4;b->_588=0;_0[5]=0;
    TumbleV impulse(-(pos.x-b->mPos.x),-(b->mPos.y-b->mPos.y),-(pos.z-b->mPos.z));
    _8=tumbleLocal(b->_110,impulse);_8.y=0;_8=tumbleNormalize(_8);
    b->_594=0;b->_4b4=0;b->_4bc=.6803330183029175f;b->mCarStatus|=0x102000;
    b->getCrash()->SaveDir();b->getGame()->MakeClear();b->getDamage()->SetBigDamageAnime();b->getItem()->FallItem();
    b->mVel.zero();b->_2cc.zero();b->mWg.zero();
    impulse=tumbleNormalize(impulse);impulse.y=0;
    impulse.x=(impulse.x*80.f)*b->_3a4;impulse.y=(impulse.y*80.f)*b->_3a4;impulse.z=(impulse.z*80.f)*b->_3a4;
    b->DoForce(&b->mPos,&impulse);
    _0[4]|=1;u16 ticks=60;__builtin_memcpy(_14,&ticks,2);
    auto sound=GetKartCtrl()->getKartSound(b->mMynum);sound->DoRollCrashStartSound();
    JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(0),b->mMynum,b->mPos,1);
    b->getStrat()->DoMotor(static_cast<MotorManager::MotorType>(11));
    b->getGame()->ItemWatchMan(causing);sound->DoRollCrashVoice();b->getCrash()->SetMatchlessTimer();
}

// PAL 802C46A0 (normal object), 802C4AAC (Pakkun), 802C4E08 (Hana),
// 802C5228 (Poihana), and 802C55C4 (flight continuation).
#include "Sato/GeographyObjMgr.h"
#include "Sato/GeographyObj.h"
namespace {
static void geoRollover(KartTumble *t, TumbleV &local, u8* cooldown, int kind) {
    auto b=tumbleBody(t);
    int kart=b->mMynum;
    auto mgr=GetGeoObjMgr();
    if(!mgr)return;
    auto obj=mgr->getKartReactHitObjectList(kart)[kind];
    if((t->_0[4]&1)||!obj||b->getChecker()->CheckCrash())return;
    b->_584=4;b->_588=0;t->_0[5]=0;
    if(kind!=11)JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(6),kart,b->mPos,0);
    TumbleV pos;obj->getPosition(&pos);
    (void)obj->getColScaleRadius();
    TumbleV impulse,normal;
    if(kind==18) {
        obj->getKartThrowDirPow(&impulse,nullptr,kart);
    } else {
        normal=*mgr->getKartHitRefVecNormalObj(kart);
        impulse.set(b->mPos.x-pos.x,0.f,b->mPos.z-pos.z);
    }
    local=tumbleLocal(b->_110,impulse);local.y=0;
    // PAL 4BC4..4C38 normalizes only its temporary stack copy of the
    // throw vector, not the local rotation direction stored on this. That
    // normalized temporary is dead after the computation.
    if(kind!=18)local=tumbleNormalize(local);
    b->_594=0;b->_4b4=0;b->_4bc=.6803330183029175f;b->mCarStatus|=0x102000;
    b->getCrash()->SaveDir();b->getGame()->MakeClear();b->getDamage()->SetBigDamageAnime();b->getItem()->FallItem();
    if(kind!=18)b->ObjectReflection(&normal);
    b->mVel.zero();b->_2cc.zero();b->mWg.zero();
    if(kind==18){impulse.y=0;impulse=tumbleNormalize(impulse);impulse.scale(b->_3a4);}
    else {impulse=tumbleNormalize(impulse);impulse.y=0;impulse.scale(80.f);impulse.scale(b->_3a4);}
    b->DoForce(&b->mPos,&impulse);
    t->_0[4]|=1;u16 ticks=kind==11?300:120;__builtin_memcpy(cooldown,&ticks,2);
    auto sound=GetKartCtrl()->getKartSound(kart);sound->DoRollCrashStartSound();sound->DoRollCrashVoice();
    JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(0),kart,b->mPos,1);
    b->getStrat()->DoMotor(static_cast<MotorManager::MotorType>(11));b->getCrash()->SetMatchlessTimer();
}
}
void KartTumble::DoTumble(){geoRollover(this,_8,_14,11);}
void KartTumble::DoPakunTumble(){geoRollover(this,_8,_14,18);}
void KartTumble::DoHanaTumble(){geoRollover(this,_8,_14,15);}
void KartTumble::MakePoiHanaTumble(){
    auto b=tumbleBody(this);const int k=b->mMynum;auto mgr=GetGeoObjMgr();if(!mgr)return;
    auto obj=mgr->getKartReactHitObjectList(k)[14];
    if((_0[4]&1)||!obj||b->getChecker()->CheckCrash())return;
    b->_584=13;b->_588=0;_0[5]=0;
    TumbleV pos;obj->getPosition(&pos);(void)obj->getColScaleRadius();
    TumbleV away(b->mPos.x-pos.x,0.f,b->mPos.z-pos.z);
    _8=tumbleLocal(b->_110,away);_8.y=0;_8=tumbleNormalize(_8);
    b->_594=0;b->_4b4=0;b->_4bc=.1918880045413971f;b->mCarStatus|=0x800100000ULL;
    b->getCrash()->SaveDir();b->getGame()->MakeClear();b->getDamage()->SetBigDamageAnime();b->getItem()->FallItem();
    b->mVel.zero();b->_2cc.zero();b->mWg.zero();
    TumbleV dir;float power=0;obj->getKartThrowDirPow(&dir,&power,k);
    // Native thrower adapters expose the original two virtuals as one request.
    float force=(power*5.f)*b->_3a4;
    b->_2cc.x=__builtin_fmaf(force,dir.x,b->_2cc.x);
    b->_2cc.y=__builtin_fmaf(force,dir.y,b->_2cc.y);
    b->_2cc.z=__builtin_fmaf(force,dir.z,b->_2cc.z);
    _0[4]|=1;u16 ticks=120;__builtin_memcpy(_14,&ticks,2);
    auto sound=GetKartCtrl()->getKartSound(k);
    if(obj->getKind()==0xd4a)sound->DoShootSound();
    sound->DoShootVoice();
    JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(0),k,b->mPos,1);
    b->getStrat()->DoMotor(static_cast<MotorManager::MotorType>(12));b->getCrash()->SetMatchlessTimer();
}
void KartTumble::DoShootCrashCrl(){
    auto b=tumbleBody(this);
    if(!(b->mCarStatus&(8ULL<<32)))GetKartCtrl()->getKartSound(b->mMynum)->DoRollCrashSound();
    if(b->_588!=0)return;
    u16 tick=++b->_594;
    if(tick>=80||(tick>20&&b->mTouchNum>=3))b->_588=1;
    GetKartCtrl()->ChaseFnumber(&b->_4b4,b->_4bc,.8f);
    // PAL tests bit 0x400 of an unsigned-byte field: the branch is never taken.
    if(tick<10)b->mVel.y+=10.f;
    if(tick<=20){
        b->mWg.x=__builtin_fmaf(b->_4b4,_8.z,b->mWg.x*.4f);
        b->mWg.y*=.4f;
        b->mWg.z=__builtin_fmaf(b->_4b4,-_8.x,b->mWg.z*.4f);
    }
}
