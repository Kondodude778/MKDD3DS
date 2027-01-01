
// GM4P01 Rainbow meteor actor. Original finite state bodies are compiled at
// build time from the byte-verified supplied PAL DOL. It is a particle actor,
// not a replacement model; route, spawn random and mushroom use original inputs.
#include <stdint.h>

#include "Sato/GeographyObj.h"
#include "Sato/ItemObjMgr.h"
#include "Sato/JPEffectMgr.h"
#include "Sato/StateObserver.h"
#include "Sato/stMath.h"
#include "Shiraiwa/SiUtil.h"
#include "Kaneshige/RaceMgr.h"
#include "JSystem/JMath/JMath.h"
#include "JSystem/JParticle/JPAEmitter.h"
namespace ddMeteor {
using JGeometry::TVec3f;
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

static int32_t FCTIWZ(double f){if(f>=2147483647.0)return 2147483647;if(!(f>-2147483648.0))return -2147483647-1;return int32_t(f);}
#define fma __builtin_fma
static const float eps=0x1p-23f;
static TVec3f itemVelocity(0.f,50.f,0.f);
#define R(n) c->r[n]
static void fn_80026A1C(CPU*c){
    auto a=p<TVec3f>(R(3)),b=p<TVec3f>(R(4)),o=p<TVec3f>(R(5));const float f=c->f[1].d;
    o->set(__builtin_fmaf(a->x,f,b->x),__builtin_fmaf(a->y,f,b->y),__builtin_fmaf(a->z,f,b->z));
}
static void fn_800A9714(CPU*c){PSMTXIdentity(p<float[4]>(R(3)));}
static void fn_800A9774(CPU*c){PSMTXConcat(p<float[4]>(R(3)),p<float[4]>(R(4)),p<float[4]>(R(5)));}
static void fn_800AA504(CPU*c){PSVECCrossProduct(p<Vec>(R(3)),p<Vec>(R(4)),p<Vec>(R(5)));}
static void fn_801F6FE4(CPU*c){p<GeographyObj>(R(3))->resetObject();}
static void fn_80235E40(CPU*c){p<StateObserver>(R(3))->ResetState();}
static void fn_80235E54(CPU*c){p<StateObserver>(R(3))->setState(R(4));}
static void fn_801F7E48(CPU*c){R(3)=p32(p<GeographyObj>(R(3))->getGeoRnd());}
static void fn_801FD688(CPU*c){auto mgr=p<JPEffectMgr>(R(3));R(3)=mgr?p32(mgr->createEmt(p<char>(R(4)),*p<TVec3f>(R(5)))):0;}
static void fn_801FD900(CPU*c){if(R(3)&&R(4))p<JPEffectMgr>(R(3))->deleteEmt(p<JPABaseEmitter>(R(4)));}
static void fn_802674C0(CPU*c){c->f[1].d=SiUtil::getNormalRange(c->f[1].d,c->f[2].d,c->f[3].d);}
static void fn_8010BF54(CPU*c){c->f[1].d=__builtin_sin(c->f[1].d);}
static void fn_8010B9EC(CPU*c){c->f[1].d=__builtin_cos(c->f[1].d);}
static void fn_8017EA48(CPU*c){new(p<void>(R(3)))CrsGround(p<Course>(R(4)));}
static void fn_8017EB2C(CPU*c){p<CrsGround>(R(3))->search(*p<TVec3f>(R(4)));}
static void fn_80180370(CPU*c){c->f[1].d=p<CrsGround>(R(3))->getHeight();}
static void fn_8020926C(CPU*c){auto mgr=p<ItemObjMgr>(R(3));R(3)=mgr?p32(mgr->occurItem(R(4),*p<TVec3f>(R(5)),*p<TVec3f>(R(6)))):0;}
static __attribute__((noinline)) void ddMeteorPlaySe(GameAudio::ObjectSoundMgr *s,u32 cue){s->setSe(cue);}
static void fn_80287CCC(CPU*);
static void fn_8028824C(CPU*);
static void fn_8028825C(CPU*);
static void fn_80288298(CPU*);
static void fn_802883E0(CPU*);
static void fn_80288480(CPU*);
static void fn_80288530(CPU*);
static void fn_802885F0(CPU*);
static void fn_80288738(CPU*);
static void fn_80288798(CPU*);
static void fn_80288850(CPU*);
static void fn_802888F8(CPU*);
static void fn_80287CCC(CPU* c) {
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
ST32((c->r[1] + (uint32_t)92), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x80287D2Cu; fn_801F6FE4(c);
c->r[5] = LD32((c->r[31] + (uint32_t)232));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)56), c->r[0]); 
;
c->r[4] = LDS16((c->r[5] + (uint32_t)30));
c->f[2].d=0x1.0000080000000p+52;
c->r[4] = c->r[4] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)64), c->r[0]); 
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
ST32((c->r[1] + (uint32_t)60), c->r[4]); 
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)72), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)356); STF32(ea, c->f[0].d); } 
c->r[0] = LDS16((c->r[5] + (uint32_t)32));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)360); STF32(ea, c->f[0].d); } 
c->r[0] = LDS16((c->r[5] + (uint32_t)34));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)76), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)364); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)356); psq_load(c, ea, 2, 0, 0); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)364); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[25].d, c->f[25].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[25], c->ps1[25], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80287E10; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80287DD4; }
c->f[28].u = c->f[4].u;
goto L_80287DF8;
L_80287DD4:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[28].u = c->f[0].u;
L_80287DF8:
{ uint32_t ea = (c->r[31] + (uint32_t)356); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)364); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)356); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)364); psq_store(c, ea, 0, 1, 0); } 
L_80287E10:
c->r[5] = LD32((c->r[31] + (uint32_t)232));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)72), c->r[0]); 
;
c->r[4] = LDS16((c->r[5] + (uint32_t)24));
c->f[2].d=0x1.0000080000000p+52;
c->r[4] = c->r[4] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)64), c->r[0]); 
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
ST32((c->r[1] + (uint32_t)76), c->r[4]); 
{ uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)56), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)368); STF32(ea, c->f[0].d); } 
c->r[0] = LDS16((c->r[5] + (uint32_t)26));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)372); STF32(ea, c->f[0].d); } 
c->r[0] = LDS16((c->r[5] + (uint32_t)28));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)60), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)56); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)376); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)368); psq_load(c, ea, 2, 0, 0); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)376); double v = LDF32(ea); c->f[24].d = v; c->ps1[24] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[24].d, c->f[24].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[24], c->ps1[24], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80287EF4; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80287EB8; }
c->f[27].u = c->f[4].u;
goto L_80287EDC;
L_80287EB8:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[27].u = c->f[0].u;
L_80287EDC:
{ uint32_t ea = (c->r[31] + (uint32_t)368); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)376); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)368); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)376); psq_store(c, ea, 0, 1, 0); } 
L_80287EF4:
c->r[3] = c->r[31] + (uint32_t)356;
c->r[4] = c->r[31] + (uint32_t)368;
c->r[5] = c->r[31] + (uint32_t)344;
c->lr = 0x80287F04u; fn_800AA504(c);
{ uint32_t ea = (c->r[31] + (uint32_t)344); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)352); double v = LDF32(ea); c->f[23].d = v; c->ps1[23] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[23].d, c->f[23].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[23], c->ps1[23], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80287F88; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80287F4C; }
c->f[26].u = c->f[4].u;
goto L_80287F70;
L_80287F4C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[26].u = c->f[0].u;
L_80287F70:
{ uint32_t ea = (c->r[31] + (uint32_t)344); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)352); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[26].d), v1 = (double)(float)(c->ps1[1] * c->f[26].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[26].d), v1 = (double)(float)(c->ps1[0] * c->f[26].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)344); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)352); psq_store(c, ea, 0, 1, 0); } 
L_80287F88:
{ uint32_t ea = (c->r[31] + (uint32_t)356); psq_load(c, ea, 0, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)44;
c->f[4].d=c->ps1[4]=0x1.0000000000000p-1;
c->r[5] = c->r[31] + (uint32_t)380;
{ double v0 = -c->f[0].d, v1 = -c->ps1[0]; c->f[0].d = v0; c->ps1[0] = v1; }
c->f[1].d=c->ps1[1]=-0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)356); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)364); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[31] + (uint32_t)364); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[31] + (uint32_t)232));
c->f[0].d=c->ps1[0]=0x1.9000000000000p+6;
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)344); psq_load(c, ea, 3, 0, 0); }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)352); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[31].d), v1 = (double)(float)(c->ps1[3] * c->f[31].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)344); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)352); psq_store(c, ea, 0, 1, 0); } 
c->r[4] = LD32((c->r[31] + (uint32_t)232));
c->f[0].d=c->ps1[0]=0x1.9000000000000p+6;
{ uint32_t ea = (c->r[4] + (uint32_t)16); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)356); psq_load(c, ea, 3, 0, 0); }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)364); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[30].d), v1 = (double)(float)(c->ps1[3] * c->f[30].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)356); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)364); psq_store(c, ea, 0, 1, 0); } 
c->r[4] = LD32((c->r[31] + (uint32_t)232));
c->f[0].d=c->ps1[0]=0x1.9000000000000p+6;
{ uint32_t ea = (c->r[4] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)368); psq_load(c, ea, 3, 0, 0); }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)376); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[29].d), v1 = (double)(float)(c->ps1[3] * c->f[29].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)368); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)376); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)344); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)368); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(fma(c->f[4].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)360); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)372); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(fma(c->f[4].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)352); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)364); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)376); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(fma(c->f[4].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[4].d, c->f[3].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
c->r[4] = LD32((c->r[31] + (uint32_t)232));
c->lr = 0x80288078u; fn_80026A1C(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[3] = c->r[31] + (uint32_t)16;
{ uint32_t ea = (c->r[31] + (uint32_t)64); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)72); STF32(ea, c->f[0].d); } 
c->lr = 0x80288090u; fn_800A9714(c);
c->r[5] = LD32((c->r[31] + (uint32_t)236));
c->r[0] = 0x43300000u;
c->r[4] = 0x0u;
c->r[3] = 0xDu;
c->r[5] = c->r[5] & 0xFFFFFFDFu;
ST32((c->r[1] + (uint32_t)72), c->r[0]); 
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[31] + (uint32_t)236), c->r[5]); 
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[0] = LD32((c->r[31] + (uint32_t)236));
c->r[0] = c->r[0] & 0xFFFFFFFDu;
ST32((c->r[31] + (uint32_t)236), c->r[0]); 
ST32((c->r[31] + (uint32_t)240), c->r[4]); 
ST32((c->r[31] + (uint32_t)88), c->r[3]); 
c->r[3] = LD32((c->r[31] + (uint32_t)232));
c->r[0] = LDS16((c->r[3] + (uint32_t)50));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)76), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)72); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802880F0; }
c->f[1].d=c->ps1[1]=0x1.9000000000000p+6;
L_802880F0:
{ uint32_t ea = (c->r[31] + (uint32_t)392); STF32(ea, c->f[1].d); } 
c->r[0] = 0x43300000u;
c->f[3].d=c->ps1[3]=0x0.0p+0;
;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[7]=p32(&JMath::sincosTable_);
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[3].d); } 
c->r[3] = c->r[1] + (uint32_t)20;
c->f[1].d=0x1.0000080000000p+52;
c->r[4] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
c->r[5] = c->r[1] + (uint32_t)32;
c->f[2].d=c->ps1[2]=0x1.6c16c20000000p+7;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[3].d); } 
c->r[6] = LD32((c->r[31] + (uint32_t)232));
ST32((c->r[1] + (uint32_t)64), c->r[0]); 
c->r[0] = LDS16((c->r[6] + (uint32_t)54));
c->r[0] = c->r[0] ^ 0x80000000u;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[3].d); } 
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST64(ea, c->f[0].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)60));
c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
{ uint32_t x = c->r[7], y = c->r[0], r = x + y; c->r[6] = r; }
{ uint32_t ea = (c->r[7] + c->r[0]); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->lr = 0x80288174u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = 0x0u;
c->r[3] = c->r[31] + (uint32_t)332;
{ uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)56); STF32(ea, c->f[0].d); } 
ST32((c->r[31] + (uint32_t)396), c->r[0]); 
c->lr = 0x802881CCu; fn_80235E40(c);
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
c->r[0] = LD32((c->r[1] + (uint32_t)244));
c->r[31] = LD32((c->r[1] + (uint32_t)92));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)240;
RET();
}
static void fn_8028824C(CPU* c) {
c->r[0] = LD32((c->r[3] + (uint32_t)236));
c->r[0] = c->r[0] | 0x20u;
ST32((c->r[3] + (uint32_t)236), c->r[0]); 
RET();
}
static void fn_8028825C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[4] = LD32((c->r[3] + (uint32_t)232));
c->r[5] = LD32((c->r[3] + (uint32_t)340));
c->r[0] = LDS16((c->r[4] + (uint32_t)52));
c->cr[0] = CMPU(c->r[5], c->r[0]);
if ((!CRB(1))) { goto L_80288288; }
c->r[3] = c->r[3] + (uint32_t)332;
c->r[4] = 0x1u;
c->lr = 0x80288288u; fn_80235E54(c);
L_80288288:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_80288298(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); } 
ST32((c->r[1] + (uint32_t)44), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x802882B8u; fn_801F7E48(c);
c->r[4] = 0x190000u;
c->r[5] = LD32(c->r[3]);
c->r[0] = c->r[4] + (uint32_t)26125;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ int64_t p = (int64_t)(int32_t)c->r[5] * (int32_t)c->r[0]; c->r[4] = (uint32_t)p; }
c->r[4] = c->r[4] + 0x3C6F0000u;
c->r[0] = c->r[4] + (uint32_t)-3233;
ST32(c->r[3], c->r[0]); 
c->r[0] = LD32(c->r[3]);
c->r[3] = c->r[31];
c->r[0] = ROTL(c->r[0], 23) & 0x7FFFFFu;
c->r[0] = c->r[0] | 0x3F800000u;
ST32((c->r[1] + (uint32_t)12), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
c->lr = 0x802882F8u; fn_801F7E48(c);
c->r[4] = 0x190000u;
c->r[5] = LD32(c->r[3]);
c->r[0] = c->r[4] + (uint32_t)26125;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
{ int64_t p = (int64_t)(int32_t)c->r[5] * (int32_t)c->r[0]; c->r[6] = (uint32_t)p; }
c->r[4] = c->r[1] + (uint32_t)16;
c->r[5] = c->r[4];
c->r[6] = c->r[6] + 0x3C6F0000u;
c->r[0] = c->r[6] + (uint32_t)-3233;
ST32(c->r[3], c->r[0]); 
c->r[0] = LD32(c->r[3]);
c->r[3] = c->r[31] + (uint32_t)368;
{ uint32_t ea = (c->r[31] + (uint32_t)344); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = ROTL(c->r[0], 23) & 0x7FFFFFu;
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->r[0] = c->r[0] | 0x3F800000u;
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)352); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 3, 0, 0); }
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[3].d * c->f[31].d), v1 = (double)(float)(c->ps1[3] * c->f[31].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x80288370u; fn_80026A1C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)380); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 1, 0, 0); }
c->r[5] = c->r[31] + (uint32_t)4;
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[4]=p32("mk_rbStarKira_a");
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)388); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)64); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)72); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)236));
c->r[0] = c->r[0] & 0xFFFFFFDFu;
ST32((c->r[31] + (uint32_t)236), c->r[0]); 
c->r[3]=p32(JPEffectMgr::getEffectMgr());
c->lr = 0x802883C0u; fn_801FD688(c);
ST32((c->r[31] + (uint32_t)396), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)44));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_802883E0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[1].d=0x1.0000000000000p+52;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
c->f[3].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->r[4] = LD32((c->r[3] + (uint32_t)340));
c->r[3] = 0x43300000u;
c->r[0]=5;
ST32((c->r[1] + (uint32_t)8), c->r[3]); 
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)12), c->r[4]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[1] + (uint32_t)16), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
c->lr = 0x80288434u; fn_802674C0(c);
c->f[0].d=c->ps1[0]=0x1.a36e2e0000000p-14;
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)64); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)72); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)340));
c->r[0]=5;
c->cr[0] = CMPU(c->r[3], c->r[0]);
if ((!CRB(1))) { goto L_80288464; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x2u;
c->lr = 0x80288464u; fn_80235E54(c);
L_80288464:
c->r[3] = c->r[31];
c->lr = 0x8028846Cu; fn_802885F0(c);
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_80288480(CPU* c) {
{ uint32_t ea = (c->r[3] + (uint32_t)356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ uint32_t ea = (c->r[3] + (uint32_t)76); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)360); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)80); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)364); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)84); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)76); psq_load(c, ea, 4, 0, 0); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)84); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)392); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v0 = (double)(float)(fma(c->f[2].d, c->f[2].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[2], c->ps1[4])); c->f[6].d = v0; c->ps1[6] = v1;  }
{ double v0 = (double)(float)(c->f[6].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[6].d = v0; c->ps1[6] = v1;  }
c->cr[0] = FCMP(c->f[6].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8028851C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[6].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802884E0; }
goto L_80288500;
L_802884E0:
{ double v = 1.0 / sqrt(c->f[6].d); c->f[4].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[6].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[6].d = v; c->ps1[6] = v;  }
L_80288500:
{ double v = (double)(float)(c->f[6].d * c->f[3].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)76); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)84); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[5].d), v1 = (double)(float)(c->ps1[1] * c->f[5].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[5].d), v1 = (double)(float)(c->ps1[0] * c->f[5].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)76); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)84); psq_store(c, ea, 0, 1, 0); } 
L_8028851C:
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)64); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)68); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)72); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_80288530(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
ST32((c->r[1] + (uint32_t)44), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x80288548u; fn_802885F0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)380); psq_load(c, ea, 3, 0, 0); }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[31] + (uint32_t)356); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)388); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)364); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d + c->f[2].d), v1 = (double)(float)(c->ps1[3] + c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[3].d), v1 = (double)(float)(c->ps1[2] - c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(c->f[0].d - c->f[1].d), v1 = (double)(float)(c->ps1[0] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 1, 1, 0); } 
c->lr = 0x80288588u; fn_80288850(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802885A8; }
c->r[3] = c->r[31];
c->lr = 0x80288598u; fn_802888F8(c);
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x3u;
c->lr = 0x802885A4u; fn_80235E54(c);
goto L_802885DC;
L_802885A8:
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)360); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)356); psq_load(c, ea, 2, 0, 0); }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v0 = (double)(float)(fma(c->f[1].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802885DC; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x3u;
c->lr = 0x802885DCu; fn_80235E54(c);
L_802885DC:
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->r[31] = LD32((c->r[1] + (uint32_t)44));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_802885F0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)100), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); } 
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)76); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)4); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)84); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)12); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x8028863Cu; fn_800A9714(c);
c->f[30].d=c->ps1[30]=0x1.99999a0000000p-4;
c->f[1].u = c->f[30].u;
c->lr = 0x80288648u; fn_8010BF54(c);
{ double v = (double)(float)c->f[1].d; c->f[31].d = v; c->ps1[31] = v;  }
c->f[1].u = c->f[30].u;
c->lr = 0x80288654u; fn_8010B9EC(c);
{ double v = (double)(float)c->f[1].d; c->f[3].d = v; c->ps1[3] = v;  }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->f[2].u = c->f[31].u ^ 0x8000000000000000ull;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[3] = c->r[31] + (uint32_t)16;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[31].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[3].d); } 
c->r[5] = c->r[3];
c->r[4] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->lr = 0x80288698u; fn_800A9774(c);
c->r[3] = LD32((c->r[31] + (uint32_t)232));
c->r[0] = LDS16((c->r[3] + (uint32_t)48));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(2))) { goto L_802886C4; }
c->r[3] = LD32((c->r[31] + (uint32_t)324));
c->r[4] = 0x40000u;
c->r[4] = c->r[4] + (uint32_t)80;
;
;
;
if(R(3))ddMeteorPlaySe(p<GameAudio::ObjectSoundMgr>(R(3)),R(4));
L_802886C4:
c->r[3] = LD32((c->r[31] + (uint32_t)396));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80288714; }
{ uint32_t ea = (c->r[31] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)152); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)68); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)156); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)72); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)160); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)68); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)176); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)180); STF32(ea, c->f[1].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)396));
{ uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)164); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)168); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)172); STF32(ea, c->f[0].d); } 
L_80288714:
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[30].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)100));
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)96;
RET();
}
static void fn_80288738(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[4]=p32("mk_rbStarBreak_a");
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[5] = c->r[31] + (uint32_t)4;
c->r[3]=p32(JPEffectMgr::getEffectMgr());
c->lr = 0x80288760u; fn_801FD688(c);
c->r[4] = LD32((c->r[31] + (uint32_t)396));
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_80288774; }
c->r[3]=p32(JPEffectMgr::getEffectMgr());
c->lr = 0x80288774u; fn_801FD900(c);
L_80288774:
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)64); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)72); STF32(ea, c->f[0].d); } 
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_80288798(CPU* c) {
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
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[2].d=c->ps1[2]=0x0.0p+0;
ST32((c->r[1] + (uint32_t)16), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
c->lr = 0x802887F4u; fn_802674C0(c);
c->f[2].d=c->ps1[2]=0x1.0000000000000p+0;
c->f[0].d=c->ps1[0]=0x1.a36e2e0000000p-14;
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
c->cr[0] = FCMP(c->f[31].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80288828; }
c->r[0] = LD32((c->r[31] + (uint32_t)236));
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x0u;
c->r[0] = c->r[0] | 0x20u;
ST32((c->r[31] + (uint32_t)236), c->r[0]); 
c->lr = 0x80288828u; fn_80235E54(c);
L_80288828:
{ uint32_t ea = (c->r[31] + (uint32_t)64); STF32(ea, c->f[31].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[31].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)72); STF32(ea, c->f[31].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_80288850(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-112); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)116), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)104); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)232));
c->r[0] = LDS16((c->r[3] + (uint32_t)48));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_8028887C; }
c->r[3] = 0x0u;
goto L_802888E4;
L_8028887C:
c->r[4]=p32(RCMGetManager());
c->r[3] = c->r[1] + (uint32_t)8;
c->r[31] = 0x0u;
c->r[4] = LD32((c->r[4] + (uint32_t)68));
c->lr = 0x80288890u; fn_8017EA48(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[30] + (uint32_t)4;
c->lr = 0x8028889Cu; fn_8017EB2C(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x802888A4u; fn_80180370(c);
c->r[0] = LD32((c->r[1] + (uint32_t)84));
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((CRB(2))) { goto L_802888E0; }
if ((!CRB(0))) { goto L_802888C0; }
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_802888E0; }
goto L_802888C8;
L_802888C0:
c->cr[0] = CMPS((int32_t)c->r[0], 10);
if ((CRB(2))) { goto L_802888E0; }
L_802888C8:
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d=c->ps1[0]=0x1.2c00000000000p+8;
{ double v = (double)(float)(c->f[2].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(0))) { goto L_802888E0; }
c->r[31] = 0x1u;
L_802888E0:
c->r[3] = c->r[31];
L_802888E4:
{ uint32_t ea = (c->r[1] + (uint32_t)104); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)116));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)112;
RET();
}
static void fn_802888F8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
c->r[4]=p32(RCMGetManager());
c->r[4] = LD32((c->r[4] + (uint32_t)56));
c->r[0] = LD32((c->r[4] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_802889B4; }
c->lr = 0x80288924u; fn_801F7E48(c);
c->r[4] = 0x190000u;
c->r[5] = LD32(c->r[3]);
c->r[0] = c->r[4] + (uint32_t)26125;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
{ int64_t p = (int64_t)(int32_t)c->r[5] * (int32_t)c->r[0]; c->r[4] = (uint32_t)p; }
c->f[0].d=c->ps1[0]=0x1.3333340000000p-2;
c->r[4] = c->r[4] + 0x3C6F0000u;
c->r[0] = c->r[4] + (uint32_t)-3233;
ST32(c->r[3], c->r[0]); 
c->r[0] = LD32(c->r[3]);
c->r[0] = ROTL(c->r[0], 23) & 0x7FFFFFu;
c->r[0] = c->r[0] | 0x3F800000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802889B4; }
;
c->r[3]=p32(GetItemObjMgr());
c->r[6]=p32(&itemVelocity);
c->r[5] = c->r[31] + (uint32_t)4;
c->r[4] = 0x6u;
c->lr = 0x80288984u; fn_8020926C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)324));
c->r[4] = 0x40000u;
c->r[4] = c->r[4] + (uint32_t)81;
;
;
;
if(R(3))ddMeteorPlaySe(p<GameAudio::ObjectSoundMgr>(R(3)),R(4));
;
c->r[3]=p32(JPEffectMgr::getEffectMgr());
c->r[4]=p32("mk_rbStarBreak_b");
c->r[5] = c->r[31] + (uint32_t)4;
c->lr = 0x802889B4u; fn_801FD688(c);
L_802889B4:
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
template<void(*Func)(CPU*)> static __attribute__((noinline)) void step(void* self){
    alignas(16) u8 stack[1536];CPU c={};c.r[1]=p32(stack+sizeof(stack)-32);c.r[3]=p32(self);Func(&c);
}
class Meteor final : public GeographyObj, public StateObserver {
public:
    TVec3f lateral,trajectory,vertical,origin;
    float moveSpeed;
    JPABaseEmitter* emitter;
    explicit Meteor(const CrsData::SObject &row):GeographyObj(row),moveSpeed(0),emitter(nullptr){createSoundMgr();}
    void createColModel(J3DModelData*) override{createBoundsSphere(300.f,1.f);}
    void reset() override{step<fn_80287CCC>(this);}
    void calc() override{ExecuteState();}
    void InitExec() override{
        switch(getState()){case 0:step<fn_8028824C>(this);break;case 1:step<fn_80288298>(this);break;case 2:step<fn_80288480>(this);break;case 3:step<fn_80288738>(this);break;}
    }
    void MoveExec() override{
        switch(getState()){case 0:step<fn_8028825C>(this);break;case 1:step<fn_802883E0>(this);break;case 2:step<fn_80288530>(this);break;case 3:step<fn_80288798>(this);break;}
    }
};
static_assert(__builtin_offsetof(Meteor,lateral)==0x158 && __builtin_offsetof(Meteor,trajectory)==0x164);
static_assert(__builtin_offsetof(Meteor,origin)==0x17c && __builtin_offsetof(Meteor,emitter)==0x18c);
}
#undef fma
#undef R
#undef GCN_CLZ32
#undef CRB
#undef SET_CRB
#undef SET_CR0
#undef ROTL
#undef RET
GeographyObj *ddNewRetailMeteor(const CrsData::SObject& row){return new ddMeteor::Meteor(row);}
