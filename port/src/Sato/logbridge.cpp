
// Original GM4P01 DK Mountain suspension bridge. Exact bounded native
// specialization of the physics and ExGeographyObj collision methods.
// Geometry/model drawing is in the independently verified bridge renderer.
#include <stdint.h>
#include <stdio.h>
#include "Sato/GeographyObj.h"
#include "Sato/ObjCollision.h"
#include "Sato/ObjUtility.h"
#include "Sato/stMath.h"
#include "Kaneshige/RaceMgr.h"
#include "JSystem/JMath/JMath.h"
void ddBridgeRenderLoad(GeographyObj*,J3DModelData*);
void ddBridgeRenderCreate(GeographyObj*,JKRSolidHeap*,u32);
void ddBridgeRenderShared(GeographyObj*);
void ddBridgeRenderLock(GeographyObj*);
void ddBridgeRenderUpdate(GeographyObj*);
void ddBridgeRenderDraw(GeographyObj*,u32);
void ddBridgeRenderDestroy(GeographyObj*);
namespace ddBridge {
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
static const float eps=0x1p-23f;
#define fma __builtin_fma
#define R(n) c->r[n]
struct BridgeNode{
 TVec3f vel,pos,previous;JSULink<BridgeNode> link;
 BridgeNode():link(this){vel.zero();pos.zero();previous.zero();}
};
struct Manager{
 JSUList<BridgeNode> list;BridgeNode *nodes=nullptr;TVec3f *centres=nullptr;u32 phase=0;float length=0.f;u32 locks=0;
 ~Manager(){while(auto n=list.getFirst())list.remove(n);delete[]nodes;delete[]centres;}
 void set(const TVec3f&start,const TVec3f&end,unsigned count){
   if(count<2||count>64)return;
   if(!nodes)nodes=new BridgeNode[count];if(!centres)centres=new TVec3f[count-1];if(!nodes||!centres)return;
   for(unsigned i=0;i<count;++i)list.append(&nodes[i].link);
   phase=0;TVec3f delta=end;delta.sub(start);
   if(PSVECMag(&delta)>0.f){delta.scale(1.f/float(count-1));TVec3f unit;PSVECNormalize(&delta,&unit);}
   length=PSVECMag(&delta);nodes[0].pos=start;
   for(unsigned i=1;i<count;++i){nodes[i].vel.zero();nodes[i].pos.add(nodes[i-1].pos,delta);nodes[i].previous=nodes[i].pos;}
 }
};
static_assert(sizeof(BridgeNode)==0x34 && sizeof(Manager)==0x20);
static void fn_801E7B38(CPU*c){p<Manager>(R(3))->set(*p<TVec3f>(R(4)),*p<TVec3f>(R(5)),R(6));}
static void fn_801F6C50(CPU*c){p<GeographyObj>(R(3))->getAssignedModelXYZdir(p<TVec3f>(R(4)),p<TVec3f>(R(5)),p<TVec3f>(R(6)));}
static void fn_80017CE4(CPU*c){R(3)=p32(p<JSUPtrList>(R(3))->getNthLink(R(4)));}
static void fn_800AA3F8(CPU*c){PSVECAdd(p<Vec>(R(3)),p<Vec>(R(4)),p<Vec>(R(5)));}
static void fn_800AA41C(CPU*c){PSVECSubtract(p<Vec>(R(3)),p<Vec>(R(4)),p<Vec>(R(5)));}
static void fn_800AA440(CPU*c){PSVECScale(p<Vec>(R(3)),p<Vec>(R(4)),c->f[1].d);}
static void fn_800AA45C(CPU*c){PSVECNormalize(p<Vec>(R(3)),p<Vec>(R(4)));}
static void fn_800AA4A0(CPU*c){c->f[1].d=PSVECMag(p<Vec>(R(3)));}
static void fn_800AA4E4(CPU*c){c->f[1].d=PSVECDotProduct(p<Vec>(R(3)),p<Vec>(R(4)));}
static void fn_800AA504(CPU*c){PSVECCrossProduct(p<Vec>(R(3)),p<Vec>(R(4)),p<Vec>(R(5)));}
static void fn_800FF554(CPU*c){double f=c->f[1].d;R(3)=f<=0.0?0u:f>=4294967295.0?0xffffffffu:uint32_t(f);}
static void fn_801ECB18(CPU*c){R(3)=stMakePlaneParam(*p<stPlaneParam>(R(3)),*p<TVec3f>(R(4)),*p<TVec3f>(R(5)));}
static void fn_801ECD64(CPU*c){R(3)=stSearchInSurface(*p<TVec3f>(R(3)),*p<TVec3f>(R(4)),*p<TVec3f>(R(5)));}
static void fn_801ECE0C(CPU*c){R(3)=stCollideSurfaceAndSphere(*p<TVec3f>(R(3)),c->f[1].d,*p<stPlaneParam>(R(4)),*p<float>(R(5)));}
static void fn_801ECE80(CPU*c){c->f[1].d=stCollideLineToPlaneIn(*p<TVec3f>(R(3)),*p<TVec3f>(R(4)),*p<stPlaneParam>(R(5)));}
static void fn_801ECFA8(CPU*c){c->f[1].d=stGetCollideDepthFromT(*p<TVec3f>(R(3)),*p<TVec3f>(R(4)),c->f[1].d);}
static void fn_801EBB10(CPU*c){R(3)=stVecNormalize(*p<TVec3f>(R(3)));}
static void fn_801EBED8(CPU*c){c->f[1].d=stLength2(c->f[1].d,c->f[2].d);}
static void fn_8017EA48(CPU*c){new(p<void>(R(3)))CrsGround(p<Course>(R(4)));}
static void fn_8017EB8C(CPU*c){p<CrsGround>(R(3))->search(p<GeographyObj>(R(4)),*p<TVec3f>(R(5)),*p<TVec3f>(R(6)));}
static void fn_80180370(CPU*c){c->f[1].d=p<CrsGround>(R(3))->getHeight();}
static void fn_80180378(CPU*c){p<CrsGround>(R(3))->getNormal(p<TVec3f>(R(4)));}
static void fn_801E80F4(CPU*);
static void fn_801E86B4(CPU*);
static void fn_801E8EFC(CPU*);
static void fn_801EA22C(CPU*);
static void fn_801EA310(CPU*);
static void fn_801EA55C(CPU*);
static void fn_801EA7FC(CPU*);
static void fn_801EA934(CPU*);
static void fn_801EABFC(CPU*);
static void fn_801EAC84(CPU*);
static void fn_801EAD54(CPU*);
static void fn_801EAE40(CPU*);
static void fn_801EB150(CPU*);
static void fn_801EB360(CPU*);
static void fn_801EB3B4(CPU*);
static void fn_801EB55C(CPU*);
static void fn_801EB598(CPU*);
static void fn_801EB6A0(CPU*);
static void fn_801E80F4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-352); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)356), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)336); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)344); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)320); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)328); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)304); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)288); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)296); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)272); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)256); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_store(c, ea, 26, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)240); ST64(ea, c->f[25].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_store(c, ea, 25, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)224); ST64(ea, c->f[24].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_store(c, ea, 24, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)208); ST64(ea, c->f[23].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_store(c, ea, 23, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)192); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[31] = c->r[3];
c->r[0] = 0x0u;
ST16((c->r[3] + (uint32_t)632), c->r[0]); 
c->r[4] = c->r[1] + (uint32_t)80;
c->r[5] = c->r[1] + (uint32_t)56;
c->r[6] = c->r[1] + (uint32_t)68;
ST16((c->r[3] + (uint32_t)634), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)128); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); STF32(ea, c->f[0].d); } 
c->lr = 0x801E817Cu; fn_801F6C50(c);
{ uint32_t ea = (c->r[31] + (uint32_t)72); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)128;
{ uint32_t ea = (c->r[31] + (uint32_t)64); psq_load(c, ea, 1, 0, 0); }
c->r[5] = c->r[1] + (uint32_t)116;
c->f[23].d=c->ps1[23]=0x1.9000000000000p+6;
c->r[3] = c->r[31] + (uint32_t)368;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[23].d), v1 = (double)(float)(c->ps1[1] * c->f[23].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 0, 0); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[23].d), v1 = (double)(float)(c->ps1[1] * c->f[23].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 1, 1, 0); } 
c->f[25].u = c->f[0].u ^ 0x8000000000000000ull;
c->f[31].d=c->ps1[31]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[25].d), v1 = (double)(float)(c->ps1[2] * c->f[25].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 5, 0, 0); }
c->f[24].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = c->r[4]; psq_load(c, ea, 6, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[25].d), v1 = (double)(float)(c->ps1[3] * c->f[25].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 8, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d * c->f[24].d), v1 = (double)(float)(c->ps1[4] * c->f[24].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 1, 1, 0); } 
{ double v0 = (double)(float)(c->f[5].d * c->f[24].d), v1 = (double)(float)(c->ps1[5] * c->f[24].d); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 2, 1, 0); } 
{ double v0 = (double)(float)(c->f[3].d * c->f[31].d), v1 = (double)(float)(c->ps1[3] * c->f[31].d); c->f[7].d = v0; c->ps1[7] = v1;  }
{ double v0 = (double)(float)(c->f[6].d - c->f[5].d), v1 = (double)(float)(c->ps1[6] - c->ps1[5]); c->f[9].d = v0; c->ps1[9] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 6, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[4].d); } 
{ double v0 = (double)(float)(c->f[9].d - c->f[7].d), v1 = (double)(float)(c->ps1[9] - c->ps1[7]); c->f[10].d = v0; c->ps1[10] = v1;  }
{ double v0 = (double)(float)(c->f[6].d * c->f[31].d), v1 = (double)(float)(c->ps1[6] * c->f[31].d); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 6, 1, 0); }
{ double v0 = (double)(float)(c->f[10].d + c->f[0].d), v1 = (double)(float)(c->ps1[10] + c->ps1[0]); c->f[12].d = v0; c->ps1[12] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 9, 0, 0); } 
{ double v0 = (double)(float)(c->f[6].d * c->f[31].d), v1 = (double)(float)(c->ps1[6] * c->f[31].d); c->f[6].d = v0; c->ps1[6] = v1;  }
{ double v0 = (double)(float)(c->f[8].d - c->f[4].d), v1 = (double)(float)(c->ps1[8] - c->ps1[4]); c->f[8].d = v0; c->ps1[8] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 0, 0, 0); } 
{ double v0 = (double)(float)(c->f[10].d + c->f[3].d), v1 = (double)(float)(c->ps1[10] + c->ps1[3]); c->f[11].d = v0; c->ps1[11] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 10, 0, 0); } 
{ double v0 = (double)(float)(c->f[12].d + c->f[3].d), v1 = (double)(float)(c->ps1[12] + c->ps1[3]); c->f[13].d = v0; c->ps1[13] = v1;  }
{ double v0 = (double)(float)(c->f[8].d - c->f[6].d), v1 = (double)(float)(c->ps1[8] - c->ps1[6]); c->f[9].d = v0; c->ps1[9] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 8, 1, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 9, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 10, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); STF32(ea, c->f[8].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); psq_load(c, ea, 9, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)124); STF32(ea, c->f[8].d); } 
{ double v0 = (double)(float)(c->f[9].d + c->f[1].d), v1 = (double)(float)(c->ps1[9] + c->ps1[1]); c->f[8].d = v0; c->ps1[8] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_store(c, ea, 12, 0, 0); } 
{ double v0 = (double)(float)(c->f[1].d + c->f[2].d), v1 = (double)(float)(c->ps1[1] + c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)112); psq_store(c, ea, 8, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); STF32(ea, c->f[8].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_load(c, ea, 8, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(c->f[8].d + c->f[2].d), v1 = (double)(float)(c->ps1[8] + c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = c->r[4]; psq_store(c, ea, 10, 0, 0); } 
{ uint32_t ea = c->r[5]; psq_store(c, ea, 11, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 12, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_store(c, ea, 13, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)100); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 5, 0, 0); } 
c->r[6] = LD32((c->r[31] + (uint32_t)640));
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 4, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 7, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 6, 1, 0); } 
c->lr = 0x801E82C0u; fn_801E7B38(c);
c->r[6] = LD32((c->r[31] + (uint32_t)640));
c->r[3] = c->r[31] + (uint32_t)400;
c->r[4] = c->r[1] + (uint32_t)104;
c->r[5] = c->r[1] + (uint32_t)92;
c->lr = 0x801E82D4u; fn_801E7B38(c);
{ uint32_t ea = (c->r[31] + (uint32_t)392); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = 0x0u;
{ uint32_t ea = (c->r[31] + (uint32_t)740); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[30].d=c->ps1[30]=-0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)396); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)424); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)740); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)428); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)128); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)488); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)496); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)116); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)124); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)500); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)508); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)92); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)100); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)512); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)520); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)524); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)532); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 6, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[30].d), v1 = (double)(float)(c->ps1[2] * c->f[30].d); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v0 = (double)(float)(c->f[6].d * c->f[30].d), v1 = (double)(float)(c->ps1[6] * c->f[30].d); c->f[8].d = v0; c->ps1[8] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)172); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); STF32(ea, c->f[5].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)172); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 7, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[30].d), v1 = (double)(float)(c->ps1[3] * c->f[30].d); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)164); psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(c->f[7].d * c->f[30].d), v1 = (double)(float)(c->ps1[7] * c->f[30].d); c->f[7].d = v0; c->ps1[7] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)176); psq_store(c, ea, 6, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)140); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)148); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)164); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)172); psq_store(c, ea, 3, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 6, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); STF32(ea, c->f[5].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)176); psq_store(c, ea, 8, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 7, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[0].d); } 
goto L_801E83C4;
L_801E83A0:
c->r[0] = c->r[4] & 0xFFu;
{ uint32_t ea = (c->r[31] + (uint32_t)612); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = (uint32_t)((int32_t)c->r[0] * 12);
c->r[0] = c->r[3] + (uint32_t)492;
{ uint32_t ea = (c->r[31] + c->r[0]); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(0))) { goto L_801E83C0; }
{ uint32_t ea = (c->r[31] + (uint32_t)612); STF32(ea, c->f[1].d); } 
L_801E83C0:
c->r[4] = c->r[4] + (uint32_t)1;
L_801E83C4:
c->r[0] = c->r[4] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x4u);
if ((CRB(0))) {  goto L_801E83A0; }
c->f[30].d=c->ps1[30]=0x0.0p+0;
c->r[30] = c->r[31] + (uint32_t)440;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[29] = c->r[1] + (uint32_t)140;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[30].d); } 
c->r[28] = 0x0u;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[30].d); } 
goto L_801E8450;
L_801E83F4:
c->r[4] = c->r[29];
c->r[5] = c->r[30];
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x801E8404u; fn_800AA504(c);
c->r[3] = c->r[30];
c->lr = 0x801E840Cu; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[30].d, c->f[1].d);
if ((!CRB(0))) { goto L_801E8420; }
c->r[3] = c->r[30];
c->r[4] = c->r[30];
c->lr = 0x801E8420u; fn_800AA45C(c);
L_801E8420:
c->r[0] = c->r[28] & 0xFFu;
c->r[3] = ROTL(c->r[28], 4) & 0xFF0u;
c->r[5] = (uint32_t)((int32_t)c->r[0] * 12);
c->r[4] = c->r[30];
c->r[3] = c->r[3] + (uint32_t)536;
c->r[5] = c->r[5] + (uint32_t)488;
{ uint32_t x = c->r[31], y = c->r[3], r = x + y; c->r[3] = r; }
{ uint32_t x = c->r[31], y = c->r[5], r = x + y; c->r[5] = r; }
c->lr = 0x801E8444u; fn_801ECB18(c);
c->r[28] = c->r[28] + (uint32_t)1;
c->r[30] = c->r[30] + (uint32_t)12;
c->r[29] = c->r[29] + (uint32_t)12;
L_801E8450:
c->r[0] = c->r[28] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x4u);
if ((CRB(0))) {  goto L_801E83F4; }
c->r[3] = c->r[1] + (uint32_t)80;
c->lr = 0x801E8464u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)436); STF32(ea, c->f[1].d); } 
;
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[31] + (uint32_t)436); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)432); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 3, 0, 0); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801E84BC; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)716); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)712); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)708); STF32(ea, c->f[0].d); } 
goto L_801E850C;
L_801E84BC:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801E84D4; }
c->f[29].u = c->f[4].u;
goto L_801E84F4;
L_801E84D4:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_801E84F4:
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)708); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)716); psq_store(c, ea, 0, 1, 0); } 
L_801E850C:
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)600); STF32(ea, c->f[0].d); } 
c->r[4] = LD8((c->r[31] + (uint32_t)644));
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((CRB(2))) { goto L_801E8538; }
c->r[3] = LD32((c->r[31] + (uint32_t)640));
c->r[0] = c->r[3] + (uint32_t)-2;
{ uint32_t x = c->r[0], y = c->r[4]; c->r[3] = y ? x / y : 0; }
c->r[0] = c->r[3] + (uint32_t)-1;
ST32((c->r[31] + (uint32_t)648), c->r[0]); 
goto L_801E8540;
L_801E8538:
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)648), c->r[0]); 
L_801E8540:
{ uint32_t ea = (c->r[31] + (uint32_t)392); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = 0x0u;
{ uint32_t ea = (c->r[31] + (uint32_t)780); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = 0x1u;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)720); STF32(ea, c->f[0].d); } 
goto L_801E857C;
L_801E855C:
c->r[0] = LD32((c->r[31] + (uint32_t)388));
c->r[4] = (c->r[5] & 0x20) ? 0 : (c->r[3] << (c->r[5] & 31));
c->r[5] = c->r[5] + (uint32_t)1;
c->r[0] = c->r[0] | c->r[4];
ST32((c->r[31] + (uint32_t)388), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)420));
c->r[0] = c->r[0] | c->r[4];
ST32((c->r[31] + (uint32_t)420), c->r[0]); 
L_801E857C:
c->r[0] = LD32((c->r[31] + (uint32_t)648));
c->cr[0] = CMPU(c->r[5], c->r[0]);
if ((CRB(0))) {  goto L_801E855C; }
c->r[7] = LD32((c->r[31] + (uint32_t)368));
c->r[5] = LD32((c->r[31] + (uint32_t)384));
c->r[6] = LD32((c->r[7] + (uint32_t)12));
goto L_801E85E8;
L_801E8598:
c->r[4] = LD32(c->r[6]);
c->r[3] = LD32(c->r[7]);
{ uint32_t ea = (c->r[4] + (uint32_t)12); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
c->f[27].d=c->ps1[27]=0x1.0000000000000p-1;
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[5]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = c->r[5] + (uint32_t)12;
c->r[7] = LD32((c->r[7] + (uint32_t)12));
c->r[6] = LD32((c->r[6] + (uint32_t)12));
L_801E85E8:
c->cr[0] = CMPU(c->r[6], 0x0u);
if ((!CRB(2))) {  goto L_801E8598; }
c->r[7] = LD32((c->r[31] + (uint32_t)400));
c->r[5] = LD32((c->r[31] + (uint32_t)416));
c->r[6] = LD32((c->r[7] + (uint32_t)12));
goto L_801E8650;
L_801E8600:
c->r[4] = LD32(c->r[6]);
c->r[3] = LD32(c->r[7]);
{ uint32_t ea = (c->r[4] + (uint32_t)12); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
c->f[26].d=c->ps1[26]=0x1.0000000000000p-1;
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[5]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[26].d), v1 = (double)(float)(c->ps1[1] * c->f[26].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[26].d), v1 = (double)(float)(c->ps1[0] * c->f[26].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = c->r[5] + (uint32_t)12;
c->r[7] = LD32((c->r[7] + (uint32_t)12));
c->r[6] = LD32((c->r[6] + (uint32_t)12));
L_801E8650:
c->cr[0] = CMPU(c->r[6], 0x0u);
if ((!CRB(2))) {  goto L_801E8600; }
{ uint32_t ea = (c->r[1] + (uint32_t)344); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)336); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)328); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)320); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)304); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)296); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)288); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)272); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)264); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)256); c->f[26].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)248); psq_load(c, ea, 25, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)240); c->f[25].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)232); psq_load(c, ea, 24, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)224); c->f[24].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)216); psq_load(c, ea, 23, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)208); c->f[23].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
c->r[0] = LD32((c->r[1] + (uint32_t)356));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)352;
RET();
}
static void fn_801E86B4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = 0x43300000u;
c->r[4] = 0x0u;
c->f[1].d=0x1.0000080000000p+52;
c->f[0].d=c->ps1[0]=0x1.f5c2900000000p-1;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
{ uint32_t ea = (c->r[3] + (uint32_t)724); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.cccccc0000000p-1;
ST32((c->r[1] + (uint32_t)16), c->r[0]); 
{ uint32_t ea = (c->r[3] + (uint32_t)740); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)728); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.8000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)780); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)732); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)736); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.cccccc0000000p-1;
{ uint32_t ea = (c->r[3] + (uint32_t)740); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=-0x1.3333340000000p-2;
{ uint32_t ea = (c->r[3] + (uint32_t)744); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.4000000000000p+3;
{ uint32_t ea = (c->r[3] + (uint32_t)752); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)756); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0.f;
{ uint32_t ea = (c->r[3] + (uint32_t)748); STF32(ea, c->f[0].d); } 
ST8((c->r[3] + (uint32_t)760), c->r[4]); 
ST8((c->r[3] + (uint32_t)761), c->r[4]); 
c->r[0]=2;
ST8((c->r[3] + (uint32_t)762), c->r[0]); 
c->r[0]=2;
ST8((c->r[3] + (uint32_t)762), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ uint32_t ea = (c->r[3] + (uint32_t)764); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ uint32_t ea = (c->r[3] + (uint32_t)768); STF32(ea, c->f[0].d); } 
c->r[0]=500;
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)12), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)772); STF32(ea, c->f[0].d); } 
c->r[0]=500;
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)776); STF32(ea, c->f[0].d); } 
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801E8EFC(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)104); ST32(ea + 0, c->r[22]); ST32(ea + 4, c->r[23]); ST32(ea + 8, c->r[24]); ST32(ea + 12, c->r[25]); ST32(ea + 16, c->r[26]); ST32(ea + 20, c->r[27]); ST32(ea + 24, c->r[28]); ST32(ea + 28, c->r[29]); ST32(ea + 32, c->r[30]); ST32(ea + 36, c->r[31]); } 
c->r[30] = c->r[3];
c->r[24] = 0x2u;
c->r[4] = LD32((c->r[3] + (uint32_t)640));
c->r[3] = LD32((c->r[3] + (uint32_t)376));
c->r[31] = c->r[4] + (uint32_t)-1;
c->r[23] = c->r[3] + (uint32_t)-2;
goto L_801E8F90;
L_801E8F60:
c->r[4] = c->r[24];
c->r[3] = c->r[30] + (uint32_t)368;
c->lr = 0x801E8F6Cu; fn_80017CE4(c);
c->r[29] = c->r[3];
c->r[4] = c->r[24];
c->r[3] = c->r[30] + (uint32_t)400;
c->lr = 0x801E8F7Cu; fn_80017CE4(c);
c->r[5] = LD32(c->r[3]);
c->r[3] = c->r[30];
c->r[4] = LD32(c->r[29]);
c->lr = 0x801E8F8Cu; fn_801EA22C(c);
c->r[24] = c->r[24] + (uint32_t)1;
L_801E8F90:
c->cr[0] = CMPU(c->r[24], c->r[23]);
if ((CRB(0))) {  goto L_801E8F60; }
c->r[23] = 0x0u;
goto L_801E9004;
L_801E8FA0:
c->r[0] = ROTL(c->r[23], 5) & 0x1FE0u;
{ uint32_t ea = (c->r[30] + (uint32_t)744); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[30] + (uint32_t)724); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
c->r[3] = LD32((c->r[4] + (uint32_t)376));
c->r[26] = c->r[4] + (uint32_t)368;
c->r[28] = 0x2u;
c->r[27] = c->r[3] + (uint32_t)-2;
goto L_801E8FF8;
L_801E8FC4:
c->r[3] = c->r[26];
c->r[4] = c->r[28];
c->lr = 0x801E8FD0u; fn_80017CE4(c);
c->r[29] = c->r[3];
c->r[3] = LD32(c->r[3]);
c->f[1].u = c->f[26].u;
c->r[4] = c->r[3];
c->lr = 0x801E8FE4u; fn_800AA440(c);
c->r[3] = LD32(c->r[29]);
c->r[28] = c->r[28] + (uint32_t)1;
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[25].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[0].d); } 
L_801E8FF8:
c->cr[0] = CMPU(c->r[28], c->r[27]);
if ((CRB(0))) {  goto L_801E8FC4; }
c->r[23] = c->r[23] + (uint32_t)1;
L_801E9004:
c->r[0] = c->r[23] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x2u);
if ((CRB(0))) {  goto L_801E8FA0; }
c->r[0] = LD8((c->r[30] + (uint32_t)644));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801E9098; }
c->r[22] = 0x0u;
goto L_801E908C;
L_801E9024:
c->r[26] = LD8((c->r[30] + (uint32_t)644));
c->r[0] = ROTL(c->r[22], 5) & 0x1FE0u;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[23] = r; }
{ uint32_t ea = (c->r[30] + (uint32_t)748); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
c->r[27] = c->r[26];
{ uint32_t x = ~c->r[26], y = c->r[31], r = y - c->r[26]; c->r[24] = r; }
c->r[25] = c->r[23] + (uint32_t)368;
c->r[28] = 0x0u;
c->r[29] = 0x1u;
goto L_801E9080;
L_801E904C:
c->r[3] = LD32((c->r[23] + (uint32_t)388));
c->r[0] = (c->r[28] & 0x20) ? 0 : (c->r[29] << (c->r[28] & 31));
c->r[0] = c->r[3] & c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801E9078; }
c->r[3] = c->r[25];
c->r[4] = c->r[27];
c->lr = 0x801E9068u; fn_80017CE4(c);
c->r[3] = LD32(c->r[3]);
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d + c->f[25].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[0].d); } 
L_801E9078:
{ uint32_t x = c->r[27], y = c->r[26], r = x + y; c->r[27] = r; }
c->r[28] = c->r[28] + (uint32_t)1;
L_801E9080:
c->cr[0] = CMPU(c->r[27], c->r[24]);
if ((CRB(0))) {  goto L_801E904C; }
c->r[22] = c->r[22] + (uint32_t)1;
L_801E908C:
c->r[0] = c->r[22] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x2u);
if ((CRB(0))) {  goto L_801E9024; }
L_801E9098:
c->r[31] = 0x0u;
goto L_801E9210;
L_801E90A0:
c->r[0] = ROTL(c->r[31], 5) & 0x1FE0u;
{ uint32_t ea = (c->r[30] + (uint32_t)740); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[23] = r; }
c->r[26] = 0x2u;
{ uint32_t ea = (c->r[23] + (uint32_t)392); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[24] = c->r[23] + (uint32_t)368;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[23] + (uint32_t)396); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[23] + (uint32_t)376));
{ uint32_t ea = (c->r[30] + (uint32_t)728); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
c->r[27] = c->r[3] + (uint32_t)-3;
goto L_801E9164;
L_801E90D0:
c->r[3] = c->r[24];
c->r[4] = c->r[26];
c->lr = 0x801E90DCu; fn_80017CE4(c);
c->r[29] = c->r[3];
c->r[3] = c->r[24];
c->r[4] = c->r[26] + (uint32_t)-1;
c->lr = 0x801E90ECu; fn_80017CE4(c);
c->r[28] = LD32(c->r[29]);
c->r[5] = c->r[1] + (uint32_t)44;
c->r[3] = LD32(c->r[3]);
c->r[4] = c->r[28] + (uint32_t)12;
c->r[3] = c->r[3] + (uint32_t)12;
c->lr = 0x801E9104u; fn_800AA41C(c);
c->r[3] = c->r[1] + (uint32_t)44;
c->lr = 0x801E910Cu; fn_800AA4A0(c);
c->f[26].u = c->f[1].u;
{ uint32_t ea = (c->r[23] + (uint32_t)396); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[26].d, c->f[0].d);
if ((!CRB(1))) { goto L_801E9160; }
c->r[3] = c->r[1] + (uint32_t)44;
c->r[4] = c->r[1] + (uint32_t)56;
c->lr = 0x801E9128u; fn_800AA45C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
c->r[4] = c->r[3];
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[23] + (uint32_t)396); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[26].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[25].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x801E9150u; fn_800AA440(c);
c->r[4] = c->r[28];
c->r[5] = c->r[28];
c->r[3] = c->r[1] + (uint32_t)68;
c->lr = 0x801E9160u; fn_800AA3F8(c);
L_801E9160:
c->r[26] = c->r[26] + (uint32_t)1;
L_801E9164:
c->cr[0] = CMPU(c->r[26], c->r[27]);
if ((!CRB(1))) {  goto L_801E90D0; }
goto L_801E9204;
L_801E9170:
c->r[3] = c->r[24];
c->r[4] = c->r[27];
c->lr = 0x801E917Cu; fn_80017CE4(c);
c->r[29] = c->r[3];
c->r[3] = c->r[24];
c->r[4] = c->r[27] + (uint32_t)1;
c->lr = 0x801E918Cu; fn_80017CE4(c);
c->r[26] = LD32(c->r[29]);
c->r[5] = c->r[1] + (uint32_t)8;
c->r[3] = LD32(c->r[3]);
c->r[4] = c->r[26] + (uint32_t)12;
c->r[3] = c->r[3] + (uint32_t)12;
c->lr = 0x801E91A4u; fn_800AA41C(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x801E91ACu; fn_800AA4A0(c);
c->f[26].u = c->f[1].u;
{ uint32_t ea = (c->r[23] + (uint32_t)396); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[26].d, c->f[0].d);
if ((!CRB(1))) { goto L_801E9200; }
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[1] + (uint32_t)20;
c->lr = 0x801E91C8u; fn_800AA45C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
c->r[4] = c->r[3];
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[23] + (uint32_t)396); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[26].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[25].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x801E91F0u; fn_800AA440(c);
c->r[4] = c->r[26];
c->r[5] = c->r[26];
c->r[3] = c->r[1] + (uint32_t)32;
c->lr = 0x801E9200u; fn_800AA3F8(c);
L_801E9200:
c->r[27] = c->r[27] + (uint32_t)-1;
L_801E9204:
c->cr[0] = CMPU(c->r[27], 0x2u);
if ((!CRB(0))) {  goto L_801E9170; }
c->r[31] = c->r[31] + (uint32_t)1;
L_801E9210:
c->r[0] = c->r[31] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x2u);
if ((CRB(0))) {  goto L_801E90A0; }
c->r[28] = c->r[1] + (uint32_t)80;
c->r[31] = 0x0u;
goto L_801E9384;
L_801E9228:
c->r[0] = ROTL(c->r[31], 5) & 0x1FE0u;
c->r[26] = 0x2u;
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[23] = r; }
c->r[3] = LD32((c->r[23] + (uint32_t)376));
c->r[24] = c->r[23] + (uint32_t)368;
c->r[27] = c->r[3] + (uint32_t)-2;
goto L_801E9264;
L_801E9244:
c->r[3] = c->r[24];
c->r[4] = c->r[26];
c->lr = 0x801E9250u; fn_80017CE4(c);
c->r[4] = LD32(c->r[3]);
c->r[3] = c->r[4] + (uint32_t)12;
c->r[5] = c->r[3];
c->lr = 0x801E9260u; fn_800AA3F8(c);
c->r[26] = c->r[26] + (uint32_t)1;
L_801E9264:
c->cr[0] = CMPU(c->r[26], c->r[27]);
if ((CRB(0))) {  goto L_801E9244; }
c->r[3] = LD32(c->r[24]);
{ uint32_t ea = (c->r[30] + (uint32_t)720); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
c->r[26] = LD32((c->r[3] + (uint32_t)12));
goto L_801E9374;
L_801E927C:
c->r[4] = LD32(c->r[26]);
c->r[3] = c->r[28];
{ uint32_t ea = (c->r[4] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)24); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[28]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)32); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[28] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x801E92A8u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[25].d);
if ((!CRB(1))) { goto L_801E9370; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[27].d, c->f[27].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[27], c->ps1[27], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801E9334; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801E92F8; }
c->f[31].u = c->f[4].u;
goto L_801E931C;
L_801E92F8:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_801E931C:
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 0, 1, 0); } 
L_801E9334:
c->f[30].u = c->f[25].u;
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 0, 1, 0); } 
c->r[3] = LD32(c->r[26]);
{ uint32_t ea = (c->r[3] + (uint32_t)24); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d + c->f[1].d), v1 = (double)(float)(c->ps1[0] + c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)12); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)32); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)20); psq_store(c, ea, 0, 1, 0); } 
L_801E9370:
c->r[26] = LD32((c->r[26] + (uint32_t)12));
L_801E9374:
c->r[0] = LD32((c->r[23] + (uint32_t)372));
c->cr[0] = CMPU(c->r[26], c->r[0]);
if ((!CRB(2))) {  goto L_801E927C; }
c->r[31] = c->r[31] + (uint32_t)1;
L_801E9384:
c->r[0] = c->r[31] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x2u);
if ((CRB(0))) {  goto L_801E9228; }
c->r[3] = c->r[30];
c->lr = 0x801E9398u; fn_801EA934(c);
c->r[7] = LD32((c->r[30] + (uint32_t)368));
c->r[5] = LD32((c->r[30] + (uint32_t)384));
c->r[6] = LD32((c->r[7] + (uint32_t)12));
goto L_801E93F8;
L_801E93A8:
c->r[4] = LD32(c->r[6]);
c->r[3] = LD32(c->r[7]);
{ uint32_t ea = (c->r[4] + (uint32_t)12); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
c->f[29].d=c->ps1[29]=0x1.0000000000000p-1;
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[5]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = c->r[5] + (uint32_t)12;
c->r[7] = LD32((c->r[7] + (uint32_t)12));
c->r[6] = LD32((c->r[6] + (uint32_t)12));
L_801E93F8:
c->cr[0] = CMPU(c->r[6], 0x0u);
if ((!CRB(2))) {  goto L_801E93A8; }
c->r[7] = LD32((c->r[30] + (uint32_t)400));
c->r[5] = LD32((c->r[30] + (uint32_t)416));
c->r[6] = LD32((c->r[7] + (uint32_t)12));
goto L_801E9460;
L_801E9410:
c->r[4] = LD32(c->r[6]);
c->r[3] = LD32(c->r[7]);
{ uint32_t ea = (c->r[4] + (uint32_t)12); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
c->f[28].d=c->ps1[28]=0x1.0000000000000p-1;
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[5]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->r[5] = c->r[5] + (uint32_t)12;
c->r[7] = LD32((c->r[7] + (uint32_t)12));
c->r[6] = LD32((c->r[6] + (uint32_t)12));
L_801E9460:
c->cr[0] = CMPU(c->r[6], 0x0u);
if ((!CRB(2))) {  goto L_801E9410; }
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
{ uint32_t ea = (c->r[1] + (uint32_t)104); c->r[22] = LD32(ea + 0); c->r[23] = LD32(ea + 4); c->r[24] = LD32(ea + 8); c->r[25] = LD32(ea + 12); c->r[26] = LD32(ea + 16); c->r[27] = LD32(ea + 20); c->r[28] = LD32(ea + 24); c->r[29] = LD32(ea + 28); c->r[30] = LD32(ea + 32); c->r[31] = LD32(ea + 36); }
c->r[0] = LD32((c->r[1] + (uint32_t)260));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)256;
RET();
}
static void fn_801EA22C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)100), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)84); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[31] = c->r[5];
c->r[30] = c->r[4];
c->r[29] = c->r[3];
c->r[5] = c->r[1] + (uint32_t)68;
c->r[4] = c->r[31] + (uint32_t)12;
c->r[3] = c->r[30] + (uint32_t)12;
c->lr = 0x801EA258u; fn_800AA3F8(c);
c->r[3] = c->r[1] + (uint32_t)68;
c->f[1].d=c->ps1[1]=0x1.0000000000000p-1;
c->r[4] = c->r[3];
c->lr = 0x801EA268u; fn_800AA440(c);
c->r[3] = c->r[1] + (uint32_t)68;
c->r[4] = c->r[30] + (uint32_t)12;
c->r[5] = c->r[1] + (uint32_t)56;
c->lr = 0x801EA278u; fn_800AA41C(c);
c->r[3] = c->r[1] + (uint32_t)56;
c->lr = 0x801EA280u; fn_800AA4A0(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((CRB(0))) { goto L_801EA2FC; }
c->r[3] = c->r[1] + (uint32_t)56;
c->r[4] = c->r[3];
c->lr = 0x801EA298u; fn_800AA45C(c);
{ uint32_t ea = (c->r[29] + (uint32_t)432); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)56;
c->r[4] = c->r[1] + (uint32_t)44;
c->f[1].u = c->f[0].u ^ 0x8000000000000000ull;
c->lr = 0x801EA2ACu; fn_800AA440(c);
{ uint32_t ea = (c->r[29] + (uint32_t)432); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[1] + (uint32_t)56;
c->r[4] = c->r[1] + (uint32_t)32;
c->lr = 0x801EA2BCu; fn_800AA440(c);
c->r[3] = c->r[1] + (uint32_t)68;
c->r[4] = c->r[1] + (uint32_t)44;
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x801EA2CCu; fn_800AA3F8(c);
c->r[3] = c->r[1] + (uint32_t)68;
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x801EA2DCu; fn_800AA3F8(c);
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)12); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); } 
L_801EA2FC:
{ uint32_t ea = (c->r[1] + (uint32_t)84); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)100));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)96;
RET();
}
static void fn_801EA310(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)92); ST32(ea + 0, c->r[23]); ST32(ea + 4, c->r[24]); ST32(ea + 8, c->r[25]); ST32(ea + 12, c->r[26]); ST32(ea + 16, c->r[27]); ST32(ea + 20, c->r[28]); ST32(ea + 24, c->r[29]); ST32(ea + 28, c->r[30]); ST32(ea + 32, c->r[31]); } 
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
c->r[28] = c->r[1] + (uint32_t)56;
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[27] = c->r[1] + (uint32_t)32;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
c->r[23] = c->r[3];
c->f[30].d=c->ps1[30]=0x1.0000000000000p-1;
c->r[30] = c->r[28];
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->r[29] = c->r[27];
c->f[31].d=0x1.0000000000000p+52;
c->r[24] = 0x0u;
c->r[4] = LD32((c->r[3] + (uint32_t)384));
c->r[31] = 0x43300000u;
c->r[3] = LD32((c->r[3] + (uint32_t)376));
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[26] = c->r[3] + (uint32_t)-2;
c->r[0] = (uint32_t)((int32_t)c->r[26] * 12);
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 1, 0, 0); } 
c->r[25] = c->r[26];
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
c->r[3] = LD32((c->r[23] + (uint32_t)416));
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t x = c->r[3], y = c->r[0], r = x + y; c->r[5] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[28]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[5]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[27]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
goto L_801EA4DC;
L_801EA3D8:
c->r[3] = c->r[23];
c->r[6] = c->r[30];
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[1] + (uint32_t)44;
c->lr = 0x801EA3ECu; fn_801EB360(c);
c->f[28].u = c->f[1].u;
c->r[3] = c->r[23];
c->r[6] = c->r[29];
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x801EA404u; fn_801EB360(c);
ST32((c->r[1] + (uint32_t)76), c->r[26]); 
c->f[29].u = c->f[1].u;
ST32((c->r[1] + (uint32_t)72), c->r[31]); 
{ uint32_t ea = (c->r[1] + (uint32_t)72); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[31].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x801EA420u; fn_800FF554(c);
c->cr[0] = CMPU(c->r[3], 0x0u);
c->r[26] = 0x1u;
if ((CRB(2))) { goto L_801EA430; }
c->r[26] = c->r[3];
L_801EA430:
c->cr[0] = FCMP(c->f[28].d, c->f[29].d);
if ((!CRB(0))) { goto L_801EA48C; }
{ uint32_t x = ~c->r[26], y = c->r[25], r = y - c->r[26]; c->r[25] = r; }
c->r[7] = 0x0u;
c->r[5] = (uint32_t)((int32_t)c->r[25] * 12);
goto L_801EA47C;
L_801EA448:
c->r[3] = ROTL(c->r[7], 5) & 0x1FE0u;
c->r[6] = c->r[7] & 0xFFu;
c->r[0] = c->r[3] + (uint32_t)384;
c->r[4] = c->r[1] + (uint32_t)20;
c->r[3] = LD32((c->r[23] + c->r[0]));
c->r[0] = (uint32_t)((int32_t)c->r[6] * 12);
c->r[7] = c->r[7] + (uint32_t)1;
{ uint32_t x = c->r[3], y = c->r[5], r = x + y; c->r[3] = r; }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_801EA47C:
c->r[0] = c->r[7] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x2u);
if ((CRB(0))) {  goto L_801EA448; }
goto L_801EA4DC;
L_801EA48C:
{ uint32_t x = c->r[24], y = c->r[26], r = x + y; c->r[24] = r; }
c->r[7] = 0x0u;
c->r[5] = (uint32_t)((int32_t)c->r[24] * 12);
goto L_801EA4D0;
L_801EA49C:
c->r[3] = ROTL(c->r[7], 5) & 0x1FE0u;
c->r[6] = c->r[7] & 0xFFu;
c->r[0] = c->r[3] + (uint32_t)384;
c->r[4] = c->r[1] + (uint32_t)44;
c->r[3] = LD32((c->r[23] + c->r[0]));
c->r[0] = (uint32_t)((int32_t)c->r[6] * 12);
c->r[7] = c->r[7] + (uint32_t)1;
{ uint32_t x = c->r[3], y = c->r[5], r = x + y; c->r[3] = r; }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t x = c->r[4], y = c->r[0], r = x + y; c->r[4] = r; }
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_801EA4D0:
c->r[0] = c->r[7] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x2u);
if ((CRB(0))) {  goto L_801EA49C; }
L_801EA4DC:
{ uint32_t x = ~c->r[24], y = c->r[25], r = y - c->r[24]; c->r[0] = r; }
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((CRB(1))) {  goto L_801EA3D8; }
c->r[3] = c->r[23];
c->r[6] = c->r[28];
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[1] + (uint32_t)44;
c->lr = 0x801EA4FCu; fn_801EB360(c);
c->f[31].u = c->f[1].u;
c->r[3] = c->r[23];
c->r[6] = c->r[27];
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x801EA514u; fn_801EB360(c);
c->cr[0] = FCMP(c->f[31].d, c->f[1].d);
if ((!CRB(0))) { goto L_801EA524; }
c->r[3] = c->r[24];
goto L_801EA528;
L_801EA524:
c->r[3] = c->r[25];
L_801EA528:
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)92); c->r[23] = LD32(ea + 0); c->r[24] = LD32(ea + 4); c->r[25] = LD32(ea + 8); c->r[26] = LD32(ea + 12); c->r[27] = LD32(ea + 16); c->r[28] = LD32(ea + 20); c->r[29] = LD32(ea + 24); c->r[30] = LD32(ea + 28); c->r[31] = LD32(ea + 32); }
c->r[0] = LD32((c->r[1] + (uint32_t)196));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)192;
RET();
}
static void fn_801EA55C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-144); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)148), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST32(ea + 0, c->r[24]); ST32(ea + 4, c->r[25]); ST32(ea + 8, c->r[26]); ST32(ea + 12, c->r[27]); ST32(ea + 16, c->r[28]); ST32(ea + 20, c->r[29]); ST32(ea + 24, c->r[30]); ST32(ea + 28, c->r[31]); } 
c->r[25] = c->r[5];
c->r[24] = c->r[4];
c->r[8] = (uint32_t)((int32_t)c->r[25] * 12);
c->r[4] = LD32((c->r[4] + (uint32_t)384));
c->r[0] = LD32((c->r[24] + (uint32_t)416));
c->r[31] = c->r[7];
c->r[30] = c->r[3];
{ uint32_t x = c->r[4], y = c->r[8], r = x + y; c->r[5] = r; }
{ uint32_t x = c->r[0], y = c->r[8], r = x + y; c->r[4] = r; }
{ uint32_t ea = c->r[5]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
c->r[26] = c->r[6];
c->r[3] = c->r[31];
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[31]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x801EA5DCu; fn_800AA4A0(c);
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(1))) { goto L_801EA668; }
{ uint32_t ea = c->r[31]; psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801EA668; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801EA62C; }
c->f[29].u = c->f[4].u;
goto L_801EA650;
L_801EA62C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_801EA650:
{ uint32_t ea = c->r[31]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[31]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_801EA668:
c->r[4] = c->r[25];
c->r[3] = c->r[24] + (uint32_t)368;
c->lr = 0x801EA674u; fn_80017CE4(c);
c->r[27] = c->r[3];
c->r[4] = c->r[25];
c->r[3] = c->r[24] + (uint32_t)400;
c->lr = 0x801EA684u; fn_80017CE4(c);
c->r[28] = c->r[3];
c->r[3] = c->r[24] + (uint32_t)368;
c->r[4] = c->r[25] + (uint32_t)1;
c->lr = 0x801EA694u; fn_80017CE4(c);
c->r[29] = c->r[3];
c->r[3] = c->r[24] + (uint32_t)400;
c->r[4] = c->r[25] + (uint32_t)1;
c->lr = 0x801EA6A4u; fn_80017CE4(c);
c->r[4] = LD32(c->r[3]);
c->r[3] = c->r[26];
c->r[7] = LD32(c->r[27]);
c->r[6] = LD32(c->r[29]);
c->r[5] = LD32(c->r[28]);
{ uint32_t ea = (c->r[6] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[7] + (uint32_t)12); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)12); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)12); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[6] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[3].d), v1 = (double)(float)(c->ps1[4] - c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[7] + (uint32_t)20); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)20); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[5] + (uint32_t)20); psq_load(c, ea, 3, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->f[5].d), v1 = (double)(float)(c->ps1[2] + c->ps1[5]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ double v0 = (double)(float)(c->f[4].d - c->f[3].d), v1 = (double)(float)(c->ps1[4] - c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = c->r[26]; psq_store(c, ea, 6, 0, 0); } 
{ double v0 = (double)(float)(c->f[0].d + c->f[1].d), v1 = (double)(float)(c->ps1[0] + c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 5, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[26] + (uint32_t)8); psq_store(c, ea, 2, 1, 0); } 
c->lr = 0x801EA70Cu; fn_800AA4A0(c);
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(1))) { goto L_801EA798; }
{ uint32_t ea = c->r[26]; psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[26] + (uint32_t)8); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801EA798; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801EA75C; }
c->f[31].u = c->f[4].u;
goto L_801EA780;
L_801EA75C:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_801EA780:
{ uint32_t ea = c->r[26]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[26] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[26]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[26] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_801EA798:
c->r[3] = c->r[31];
c->r[4] = c->r[26];
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x801EA7A8u; fn_800AA504(c);
c->r[4] = c->r[31];
c->r[5] = c->r[26];
c->r[3] = c->r[1] + (uint32_t)32;
c->lr = 0x801EA7B8u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[30]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->r[24] = LD32(ea + 0); c->r[25] = LD32(ea + 4); c->r[26] = LD32(ea + 8); c->r[27] = LD32(ea + 12); c->r[28] = LD32(ea + 16); c->r[29] = LD32(ea + 20); c->r[30] = LD32(ea + 24); c->r[31] = LD32(ea + 28); }
c->r[0] = LD32((c->r[1] + (uint32_t)148));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)144;
RET();
}
static void fn_801EA7FC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)100), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[6]=p32(RCMGetManager());
c->r[30] = c->r[3];
c->r[31] = c->r[5];
c->r[5] = LD32((c->r[6] + (uint32_t)56));
c->r[0] = LD32((c->r[5] + (uint32_t)8));
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_801EA910; }
c->lr = 0x801EA83Cu; fn_801EB6A0(c);
{ uint32_t ea = c->r[31]; psq_load(c, ea, 0, 0, 0); }
c->f[31].u = c->f[1].u;
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)756); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)c->f[3].d; c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[3].d); } 
{ double v = (double)(float)(c->f[2].d - c->f[31].d); c->f[30].d = v; c->ps1[30] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 4, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[3].d); } 
{ double v0 = (double)(float)(c->f[4].d * c->f[30].d), v1 = (double)(float)(c->ps1[4] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 4, 0, 0); } 
{ double v0 = (double)(float)(c->f[4].d * c->f[31].d), v1 = (double)(float)(c->ps1[4] * c->f[31].d); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 2, 1, 0); } 
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->r[3] = LD32((c->r[30] + (uint32_t)376));
c->cr[0] = CMPU(c->r[4], 0x2u);
if ((CRB(0))) { goto L_801EA8DC; }
c->r[0] = c->r[3] + (uint32_t)-3;
c->cr[0] = CMPU(c->r[4], c->r[0]);
if ((CRB(1))) { goto L_801EA8DC; }
c->r[3] = c->r[30] + (uint32_t)368;
c->lr = 0x801EA8CCu; fn_80017CE4(c);
c->r[3] = LD32(c->r[3]);
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[3];
c->lr = 0x801EA8DCu; fn_800AA3F8(c);
L_801EA8DC:
c->r[4] = LD32((c->r[30] + (uint32_t)616));
c->r[3] = LD32((c->r[30] + (uint32_t)408));
c->cr[0] = CMPU(c->r[4], 0x2u);
if ((CRB(0))) { goto L_801EA910; }
c->r[0] = c->r[3] + (uint32_t)-3;
c->cr[0] = CMPU(c->r[4], c->r[0]);
if ((CRB(1))) { goto L_801EA910; }
c->r[3] = c->r[30] + (uint32_t)400;
c->lr = 0x801EA900u; fn_80017CE4(c);
c->r[3] = LD32(c->r[3]);
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[3];
c->lr = 0x801EA910u; fn_800AA3F8(c);
L_801EA910:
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
static void fn_801EA934(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)100), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[0] = LD8((c->r[3] + (uint32_t)761));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801EAADC; }
c->r[5] = LDS16((c->r[31] + (uint32_t)634));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)32), c->r[0]); 
;
c->r[0] = c->r[5] ^ 0x80000000u;
c->f[3].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
c->r[4]=p32(&JMath::sincosTable_);
{ uint32_t ea = (c->r[31] + (uint32_t)776); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[2].u = LD64(ea); }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v = (double)(float)(c->f[2].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->f[1].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[1].d);
{ uint32_t ea = (c->r[1] + (uint32_t)40); ST64(ea, c->f[1].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)44));
ST16((c->r[31] + (uint32_t)634), c->r[0]); 
c->r[0] = LDS16((c->r[31] + (uint32_t)634));
{ uint32_t ea = (c->r[31] + (uint32_t)768); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
{ uint32_t ea = (c->r[4] + c->r[0]); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[2].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
c->r[0] = LD8((c->r[31] + (uint32_t)761));
c->cr[0] = CMPU(c->r[0], 0x1u);
if ((!CRB(2))) { goto L_801EAA68; }
c->r[4] = LD8((c->r[31] + (uint32_t)763));
c->lr = 0x801EA9DCu; fn_801EABFC(c);
c->r[30] = c->r[3];
c->r[4] = LD32((c->r[31] + (uint32_t)376));
c->cr[0] = CMPU(c->r[30], 0x2u);
if ((CRB(0))) { goto L_801EAA14; }
c->r[0] = c->r[4] + (uint32_t)-3;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((CRB(1))) { goto L_801EAA14; }
c->r[4] = c->r[30];
c->r[3] = c->r[31] + (uint32_t)368;
c->lr = 0x801EAA04u; fn_80017CE4(c);
c->r[3] = LD32(c->r[3]);
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[3];
c->lr = 0x801EAA14u; fn_800AA3F8(c);
L_801EAA14:
c->f[30].d=c->ps1[30]=-0x1.0000000000000p+0;
c->cr[0] = CMPU(c->r[30], 0x2u);
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
c->r[3] = LD32((c->r[31] + (uint32_t)408));
if ((CRB(0))) { goto L_801EAADC; }
c->r[0] = c->r[3] + (uint32_t)-3;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((CRB(1))) { goto L_801EAADC; }
c->r[4] = c->r[30];
c->r[3] = c->r[31] + (uint32_t)400;
c->lr = 0x801EAA54u; fn_80017CE4(c);
c->r[3] = LD32(c->r[3]);
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[3];
c->lr = 0x801EAA64u; fn_800AA3F8(c);
goto L_801EAADC;
L_801EAA68:
c->r[4] = LD8((c->r[31] + (uint32_t)763));
c->lr = 0x801EAA70u; fn_801EABFC(c);
c->r[30] = c->r[3];
c->r[4] = LD32((c->r[31] + (uint32_t)376));
c->cr[0] = CMPU(c->r[30], 0x2u);
if ((CRB(0))) { goto L_801EAAA8; }
c->r[0] = c->r[4] + (uint32_t)-3;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((CRB(1))) { goto L_801EAAA8; }
c->r[4] = c->r[30];
c->r[3] = c->r[31] + (uint32_t)368;
c->lr = 0x801EAA98u; fn_80017CE4(c);
c->r[3] = LD32(c->r[3]);
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[3];
c->lr = 0x801EAAA8u; fn_800AA3F8(c);
L_801EAAA8:
c->cr[0] = CMPU(c->r[30], 0x2u);
c->r[3] = LD32((c->r[31] + (uint32_t)408));
if ((CRB(0))) { goto L_801EAADC; }
c->r[0] = c->r[3] + (uint32_t)-3;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((CRB(1))) { goto L_801EAADC; }
c->r[4] = c->r[30];
c->r[3] = c->r[31] + (uint32_t)400;
c->lr = 0x801EAACCu; fn_80017CE4(c);
c->r[3] = LD32(c->r[3]);
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[3];
c->lr = 0x801EAADCu; fn_800AA3F8(c);
L_801EAADC:
c->r[0] = LD8((c->r[31] + (uint32_t)760));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_801EABD8; }
c->r[4] = LDS16((c->r[31] + (uint32_t)632));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)40), c->r[0]); 
;
c->r[0] = c->r[4] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)44), c->r[0]); 
c->r[4]=p32(&JMath::sincosTable_);
{ uint32_t ea = (c->r[31] + (uint32_t)772); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[0].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)36));
ST16((c->r[31] + (uint32_t)632), c->r[0]); 
c->r[0] = LDS16((c->r[31] + (uint32_t)632));
{ uint32_t ea = (c->r[31] + (uint32_t)764); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
{ uint32_t ea = (c->r[31] + (uint32_t)708); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)716); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[4] + c->r[0]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(c->f[3].d * c->f[31].d), v1 = (double)(float)(c->ps1[3] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
c->r[4] = LD8((c->r[31] + (uint32_t)762));
c->lr = 0x801EAB6Cu; fn_801EABFC(c);
c->r[30] = c->r[3];
c->r[4] = LD32((c->r[31] + (uint32_t)376));
c->cr[0] = CMPU(c->r[30], 0x2u);
if ((CRB(0))) { goto L_801EABA4; }
c->r[0] = c->r[4] + (uint32_t)-3;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((CRB(1))) { goto L_801EABA4; }
c->r[4] = c->r[30];
c->r[3] = c->r[31] + (uint32_t)368;
c->lr = 0x801EAB94u; fn_80017CE4(c);
c->r[3] = LD32(c->r[3]);
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[3];
c->lr = 0x801EABA4u; fn_800AA3F8(c);
L_801EABA4:
c->cr[0] = CMPU(c->r[30], 0x2u);
c->r[3] = LD32((c->r[31] + (uint32_t)408));
if ((CRB(0))) { goto L_801EABD8; }
c->r[0] = c->r[3] + (uint32_t)-3;
c->cr[0] = CMPU(c->r[30], c->r[0]);
if ((CRB(1))) { goto L_801EABD8; }
c->r[4] = c->r[30];
c->r[3] = c->r[31] + (uint32_t)400;
c->lr = 0x801EABC8u; fn_80017CE4(c);
c->r[3] = LD32(c->r[3]);
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[3];
c->lr = 0x801EABD8u; fn_800AA3F8(c);
L_801EABD8:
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
static void fn_801EABFC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->r[0] = c->r[4] & 0xFFu;
c->cr[0] = CMPS((int32_t)c->r[0], 1);
if ((CRB(2))) { goto L_801EAC38; }
if ((!CRB(0))) { goto L_801EAC24; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_801EAC30; }
goto L_801EAC70;
L_801EAC24:
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) { goto L_801EAC70; }
goto L_801EAC64;
L_801EAC30:
c->r[3] = 0x2u;
goto L_801EAC74;
L_801EAC38:
c->r[3] = LD32((c->r[3] + (uint32_t)640));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->f[1].d=0x1.0000000000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[3]); 
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x801EAC60u; fn_800FF554(c);
goto L_801EAC74;
L_801EAC64:
c->r[3] = LD32((c->r[3] + (uint32_t)640));
c->r[3] = c->r[3] + (uint32_t)-3;
goto L_801EAC74;
L_801EAC70:
c->r[3] = 0x0u;
L_801EAC74:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801EAC84(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[0].d=c->ps1[0]=0x0.0p+0;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)12); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); } 
c->r[27] = c->r[3];
c->r[28] = c->r[4];
c->r[31] = 0x0u;
c->r[30] = 0x0u;
{ uint32_t ea = (c->r[3] + (uint32_t)608); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((CRB(2))) { goto L_801EACD4; }
{ uint32_t ea = (c->r[27] + (uint32_t)492); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)604); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[28] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_801EACD4; }
c->r[3] = 0x0u;
goto L_801EAD40;
L_801EACD4:
{ uint32_t ea = (c->r[27] + (uint32_t)492); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)600); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[28] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_801EACF4; }
c->r[3] = 0x0u;
goto L_801EAD40;
L_801EACF4:
c->r[29] = 0x0u;
goto L_801EAD20;
L_801EACFC:
c->r[0] = c->r[29] & 0xFFu;
c->r[3] = c->r[28];
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
{ uint32_t x = c->r[27], y = c->r[0], r = x + y; c->r[5] = r; }
c->r[4] = c->r[5] + (uint32_t)440;
c->r[5] = c->r[5] + (uint32_t)488;
c->lr = 0x801EAD18u; fn_801ECD64(c);
{ uint32_t x = c->r[30], y = c->r[3], r = x + y; c->r[30] = r; }
c->r[29] = c->r[29] + (uint32_t)1;
L_801EAD20:
c->r[0] = c->r[29] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x4u);
if ((CRB(0))) {  goto L_801EACFC; }
c->r[0] = c->r[30] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x4u);
if ((!CRB(2))) { goto L_801EAD3C; }
c->r[31] = 0x1u;
L_801EAD3C:
c->r[3] = c->r[31] & 0xFFu;
L_801EAD40:
{ uint32_t ea = (c->r[1] + (uint32_t)12); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801EAD54(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); } 
c->r[27] = c->r[3];
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)608); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[31].u = c->f[1].u;
c->r[28] = c->r[4];
c->r[31] = 0x0u;
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
c->r[30] = 0x0u;
if ((CRB(2))) { goto L_801EADB0; }
{ uint32_t ea = (c->r[27] + (uint32_t)492); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)604); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[28] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_801EADB0; }
c->r[3] = 0x0u;
goto L_801EAE24;
L_801EADB0:
{ uint32_t ea = (c->r[27] + (uint32_t)492); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[27] + (uint32_t)600); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[28] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(0))) { goto L_801EADD0; }
c->r[3] = 0x0u;
goto L_801EAE24;
L_801EADD0:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[29] = 0x0u;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
goto L_801EAE04;
L_801EADE0:
c->r[3] = ROTL(c->r[29], 4) & 0xFF0u;
c->f[1].u = c->f[31].u;
c->r[4] = c->r[3] + (uint32_t)536;
c->r[5] = c->r[1] + (uint32_t)8;
c->r[3] = c->r[28];
{ uint32_t x = c->r[27], y = c->r[4], r = x + y; c->r[4] = r; }
c->lr = 0x801EADFCu; fn_801ECE0C(c);
{ uint32_t x = c->r[30], y = c->r[3], r = x + y; c->r[30] = r; }
c->r[29] = c->r[29] + (uint32_t)1;
L_801EAE04:
c->r[0] = c->r[29] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x4u);
if ((CRB(0))) {  goto L_801EADE0; }
c->r[0] = c->r[30] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x4u);
if ((!CRB(2))) { goto L_801EAE20; }
c->r[31] = 0x1u;
L_801EAE20:
c->r[3] = c->r[31] & 0xFFu;
L_801EAE24:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_801EAE40(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-320); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)324), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)304); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)280); ST32(ea + 0, c->r[26]); ST32(ea + 4, c->r[27]); ST32(ea + 8, c->r[28]); ST32(ea + 12, c->r[29]); ST32(ea + 16, c->r[30]); ST32(ea + 20, c->r[31]); } 
c->r[26] = c->r[5];
c->r[5] = c->r[1] + (uint32_t)172;
{ uint32_t ea = c->r[26]; psq_load(c, ea, 1, 0, 0); }
c->r[27] = c->r[4];
{ uint32_t ea = (c->r[26] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[30] = c->r[3];
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
c->r[4] = c->r[5];
{ uint32_t ea = (c->r[1] + (uint32_t)180); STF32(ea, c->f[0].d); } 
c->lr = 0x801EAE80u; fn_801EA310(c);
ST32((c->r[30] + (uint32_t)616), c->r[3]); 
c->r[4] = c->r[30];
{ uint32_t ea = c->r[26]; psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)84;
{ uint32_t ea = (c->r[26] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[6] = c->r[1] + (uint32_t)160;
{ uint32_t ea = (c->r[30] + (uint32_t)620); psq_store(c, ea, 1, 0, 0); } 
c->r[7] = c->r[1] + (uint32_t)148;
{ uint32_t ea = (c->r[30] + (uint32_t)628); STF32(ea, c->f[0].d); } 
c->r[5] = LD32((c->r[30] + (uint32_t)616));
c->lr = 0x801EAEACu; fn_801EA55C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)92); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)136;
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_load(c, ea, 1, 0, 0); }
c->r[5] = c->r[1] + (uint32_t)108;
{ uint32_t ea = (c->r[1] + (uint32_t)144); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)c->f[0].d; c->f[2].d = v; c->ps1[2] = v;  }
c->r[3] = c->r[1] + (uint32_t)120;
{ uint32_t ea = c->r[4]; psq_store(c, ea, 1, 0, 0); } 
c->r[31] = LD32((c->r[30] + (uint32_t)332));
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)132); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)140); STF32(ea, c->f[2].d); } 
c->r[0] = LD32((c->r[30] + (uint32_t)616));
c->r[6] = LD32((c->r[30] + (uint32_t)384));
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
{ uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[0].d); } 
{ uint32_t x = c->r[6], y = c->r[0], r = x + y; c->r[6] = r; }
{ uint32_t ea = c->r[6]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)116); STF32(ea, c->f[0].d); } 
c->lr = 0x801EAF04u; fn_801ECB18(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)60;
{ uint32_t ea = (c->r[1] + (uint32_t)160); psq_load(c, ea, 2, 0, 0); }
c->r[3] = c->r[30];
{ uint32_t ea = (c->r[1] + (uint32_t)168); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[7] = c->r[26];
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->r[4] = c->r[1] + (uint32_t)120;
c->r[8] = c->r[1] + (uint32_t)8;
{ uint32_t ea = c->r[5]; psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[1].d); } 
c->r[6] = LD32((c->r[30] + (uint32_t)616));
c->lr = 0x801EAF38u; fn_801EB598(c);
{ uint32_t ea = (c->r[31] + (uint32_t)180); STF32(ea, c->f[1].d); } 
c->r[3] = 0x1u;
{ uint32_t ea = (c->r[26] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = 0x5u;
ST32((c->r[31] + (uint32_t)188), c->r[3]); 
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
ST32((c->r[31] + (uint32_t)192), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.9000000000000p+6;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_801EAFE8; }
c->r[4]=p32(RCMGetManager());
c->r[3] = c->r[1] + (uint32_t)184;
c->r[4] = LD32((c->r[4] + (uint32_t)68));
c->lr = 0x801EAF70u; fn_8017EA48(c);
c->r[4] = c->r[30];
c->r[5] = c->r[26];
c->r[6] = c->r[27];
c->r[3] = c->r[1] + (uint32_t)184;
c->lr = 0x801EAF84u; fn_8017EB8C(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[3] = c->r[1] + (uint32_t)184;
c->r[4] = c->r[1] + (uint32_t)96;
{ uint32_t ea = (c->r[31] + (uint32_t)176); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)172); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)168); STF32(ea, c->f[0].d); } 
c->lr = 0x801EAFA0u; fn_80180378(c);
{ uint32_t ea = (c->r[1] + (uint32_t)96); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)184;
{ uint32_t ea = (c->r[1] + (uint32_t)104); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)132); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)140); STF32(ea, c->f[0].d); } 
c->lr = 0x801EAFC0u; fn_80180370(c);
{ uint32_t ea = (c->r[31] + (uint32_t)180); STF32(ea, c->f[1].d); } 
c->f[0].d=c->ps1[0]=-0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)200); STF32(ea, c->f[0].d); } 
c->r[0] = LD32((c->r[1] + (uint32_t)260));
ST32((c->r[31] + (uint32_t)188), c->r[0]); 
c->r[0] = LD32((c->r[1] + (uint32_t)268));
ST32((c->r[31] + (uint32_t)192), c->r[0]); 
c->r[0] = LD32((c->r[1] + (uint32_t)264));
ST32((c->r[31] + (uint32_t)208), c->r[0]); 
goto L_801EB134;
L_801EAFE8:
c->r[3] = c->r[27];
c->r[4] = c->r[26];
c->r[5] = c->r[1] + (uint32_t)120;
c->lr = 0x801EAFF8u; fn_801ECE80(c);
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
if ((!CRB(1))) { goto L_801EB020; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(0))) { goto L_801EB020; }
c->r[3] = c->r[27];
c->r[4] = c->r[26];
c->lr = 0x801EB01Cu; fn_801ECFA8(c);
c->f[2].u = c->f[1].u;
L_801EB020:
{ uint32_t ea = (c->r[30] + (uint32_t)688); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)736); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[1].d);
if ((!CRB(1))) { goto L_801EB038; }
goto L_801EB03C;
L_801EB038:
c->f[1].u = c->f[2].u;
L_801EB03C:
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[30] + (uint32_t)368;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)200); STF32(ea, c->f[0].d); } 
c->r[26] = LD32((c->r[30] + (uint32_t)616));
c->r[4] = c->r[26];
c->lr = 0x801EB058u; fn_80017CE4(c);
c->r[27] = c->r[3];
c->r[4] = c->r[26];
c->r[3] = c->r[30] + (uint32_t)400;
c->lr = 0x801EB068u; fn_80017CE4(c);
c->r[28] = c->r[3];
c->r[3] = c->r[30] + (uint32_t)368;
c->r[4] = c->r[26] + (uint32_t)1;
c->lr = 0x801EB078u; fn_80017CE4(c);
c->r[29] = c->r[3];
c->r[3] = c->r[30] + (uint32_t)400;
c->r[4] = c->r[26] + (uint32_t)1;
c->lr = 0x801EB088u; fn_80017CE4(c);
c->r[5] = LD32(c->r[28]);
c->r[4] = LD32(c->r[27]);
c->r[6] = LD32(c->r[3]);
c->r[3] = LD32(c->r[29]);
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
c->f[2].d=c->ps1[2]=0x0.0p+0;
{ uint32_t ea = c->r[5]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = c->r[6]; psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[4].d + c->f[3].d), v1 = (double)(float)(c->ps1[4] + c->ps1[3]); c->f[6].d = v0; c->ps1[6] = v1;  }
c->f[31].d=c->ps1[31]=0x1.0000000000000p-2;
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[0].d + c->f[6].d), v1 = (double)(float)(c->ps1[0] + c->ps1[6]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 5, 1, 0); }
{ uint32_t ea = (c->r[6] + (uint32_t)8); psq_load(c, ea, 4, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[31].d), v1 = (double)(float)(c->ps1[3] * c->f[31].d); c->f[7].d = v0; c->ps1[7] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->f[4].d), v1 = (double)(float)(c->ps1[5] + c->ps1[4]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 7, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v0 = (double)(float)(c->f[3].d + c->f[4].d), v1 = (double)(float)(c->ps1[3] + c->ps1[4]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 1, 0); } 
{ double v0 = (double)(float)(c->f[5].d * c->f[31].d), v1 = (double)(float)(c->ps1[5] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 5, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)168); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 6, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 4, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)176); STF32(ea, c->f[0].d); } 
L_801EB134:
{ uint32_t ea = (c->r[1] + (uint32_t)312); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)304); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)280); c->r[26] = LD32(ea + 0); c->r[27] = LD32(ea + 4); c->r[28] = LD32(ea + 8); c->r[29] = LD32(ea + 12); c->r[30] = LD32(ea + 16); c->r[31] = LD32(ea + 20); }
c->r[0] = LD32((c->r[1] + (uint32_t)324));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)320;
RET();
}
static void fn_801EB150(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-288); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)292), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)272); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)260); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[30] = c->r[4];
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d=c->ps1[0]=-0x1.0000000000000p+0;
c->r[4] = c->r[1] + (uint32_t)144;
{ uint32_t ea = c->r[30]; psq_load(c, ea, 3, 0, 0); }
c->f[31].u = c->f[1].u;
{ uint32_t ea = (c->r[1] + (uint32_t)152); STF32(ea, c->f[2].d); } 
c->r[29] = c->r[3];
{ uint32_t ea = c->r[4]; psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->lr = 0x801EB194u; fn_801EA310(c);
ST32((c->r[29] + (uint32_t)616), c->r[3]); 
c->r[4] = c->r[29];
c->r[3] = c->r[1] + (uint32_t)40;
c->r[6] = c->r[1] + (uint32_t)132;
c->r[5] = LD32((c->r[29] + (uint32_t)616));
c->r[7] = c->r[1] + (uint32_t)120;
c->lr = 0x801EB1B0u; fn_801EA55C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)108;
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 1, 0, 0); }
c->r[5] = c->r[1] + (uint32_t)80;
{ uint32_t ea = (c->r[1] + (uint32_t)116); STF32(ea, c->f[0].d); } 
c->r[3] = c->r[1] + (uint32_t)92;
{ uint32_t ea = c->r[4]; psq_store(c, ea, 1, 0, 0); } 
c->r[0] = LD32((c->r[29] + (uint32_t)616));
c->r[6] = LD32((c->r[29] + (uint32_t)384));
c->r[0] = (uint32_t)((int32_t)c->r[0] * 12);
{ uint32_t x = c->r[6], y = c->r[0], r = x + y; c->r[6] = r; }
{ uint32_t ea = c->r[6]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[0].d); } 
c->lr = 0x801EB1F0u; fn_801ECB18(c);
c->r[3] = c->r[29];
c->r[5] = c->r[30];
c->r[4] = c->r[1] + (uint32_t)92;
c->lr = 0x801EB200u; fn_801EB55C(c);
{ uint32_t ea = (c->r[30] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d=c->ps1[0]=0x1.f400000000000p+9;
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[31] = LD32((c->r[29] + (uint32_t)332));
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_801EB33C; }
c->f[0].d=c->ps1[0]=0x1.9000000000000p+6;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801EB33C; }
c->r[6] = LD32((c->r[29] + (uint32_t)616));
c->r[4] = c->r[29];
c->r[5] = c->r[30];
c->r[3] = c->r[1] + (uint32_t)24;
c->lr = 0x801EB240u; fn_801EB3B4(c);
c->r[5] = LD32((c->r[1] + (uint32_t)24));
c->f[1].u = c->f[31].u;
c->r[7] = LD32((c->r[1] + (uint32_t)28));
c->r[3] = c->r[30];
c->r[6] = LD32((c->r[1] + (uint32_t)32));
c->r[4] = c->r[1] + (uint32_t)64;
c->r[0] = LD32((c->r[1] + (uint32_t)36));
ST32((c->r[1] + (uint32_t)64), c->r[5]); 
c->r[5] = c->r[1] + (uint32_t)8;
ST32((c->r[1] + (uint32_t)68), c->r[7]); 
ST32((c->r[1] + (uint32_t)72), c->r[6]); 
ST32((c->r[1] + (uint32_t)76), c->r[0]); 
c->lr = 0x801EB274u; fn_801ECE0C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_801EB334; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+1;
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[31].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_801EB334; }
c->r[4]=p32(RCMGetManager());
c->r[3] = c->r[1] + (uint32_t)156;
c->r[4] = LD32((c->r[4] + (uint32_t)68));
c->lr = 0x801EB2A0u; fn_8017EA48(c);
c->r[4] = c->r[29];
c->r[5] = c->r[30];
c->r[6] = c->r[30];
c->r[3] = c->r[1] + (uint32_t)156;
c->lr = 0x801EB2B4u; fn_8017EB8C(c);
c->r[3] = c->r[1] + (uint32_t)156;
c->lr = 0x801EB2BCu; fn_80180370(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->f[31].u = c->f[1].u;
c->r[3] = c->r[1] + (uint32_t)52;
{ uint32_t ea = (c->r[31] + (uint32_t)176); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)172); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)168); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[0].d); } 
c->lr = 0x801EB2F0u; fn_801EBB10(c);
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 0, 0); }
c->r[3] = 0x2u;
{ uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = 0x5u;
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)144); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)152); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)180); STF32(ea, c->f[31].d); } 
ST32((c->r[31] + (uint32_t)188), c->r[3]); 
ST32((c->r[31] + (uint32_t)192), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d=c->ps1[2]=0x1.4000000000000p+2;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); } 
c->cr[0] = FCMP(c->f[0].d, c->f[2].d);
if ((!CRB(1))) { goto L_801EB33C; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
goto L_801EB33C;
L_801EB334:
c->f[0].d=c->ps1[0]=-0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
L_801EB33C:
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)200); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)280); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)272); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)260); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)292));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)288;
RET();
}
static void fn_801EB360(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[5].d=c->ps1[5]=0x1.0000000000000p-1;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[2].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[5].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[4].d - c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d - c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
c->lr = 0x801EB3A4u; fn_801EBED8(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_801EB3B4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-144); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)148), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)116); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[30] = c->r[4];
c->f[5].d=c->ps1[5]=0x1.0000000000000p-1;
c->r[7] = (uint32_t)((int32_t)c->r[6] * 12);
c->r[4] = LD32((c->r[4] + (uint32_t)416));
c->r[0] = LD32((c->r[30] + (uint32_t)384));
c->r[6] = c->r[1] + (uint32_t)84;
c->r[29] = c->r[3];
{ uint32_t x = c->r[4], y = c->r[7], r = x + y; c->r[4] = r; }
{ uint32_t x = c->r[0], y = c->r[7], r = x + y; c->r[3] = r; }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 4, 0, 0); }
c->r[31] = c->r[5];
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
c->r[3] = c->r[6];
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d + c->f[0].d), v1 = (double)(float)(c->ps1[4] + c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v0 = (double)(float)(c->f[0].d - c->f[4].d), v1 = (double)(float)(c->ps1[0] - c->ps1[4]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[1].d - c->f[2].d), v1 = (double)(float)(c->ps1[1] - c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)96); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(c->f[3].d * c->f[5].d), v1 = (double)(float)(c->ps1[3] * c->f[5].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[5].d), v1 = (double)(float)(c->ps1[0] * c->f[5].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = c->r[6]; psq_store(c, ea, 6, 0, 0); } 
{ uint32_t ea = (c->r[6] + (uint32_t)8); psq_store(c, ea, 4, 1, 0); } 
c->lr = 0x801EB43Cu; fn_801EBB10(c);
{ uint32_t ea = c->r[31]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[4].d), v1 = (double)(float)(c->ps1[1] - c->ps1[4]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 6, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d - c->f[2].d), v1 = (double)(float)(c->ps1[0] - c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 3, 0, 0); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[6].d), v1 = (double)(float)(c->ps1[1] * c->ps1[6]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(fma(c->f[3].d, c->f[5].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[5], c->ps1[1])); c->f[6].d = v0; c->ps1[6] = v1;  }
{ double v0 = (double)(float)(c->f[6].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_801EB4C8; }
{ uint32_t ea = (c->r[1] + (uint32_t)92); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)432); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); } 
{ double v0 = (double)(float)(c->f[5].d * c->f[31].d), v1 = (double)(float)(c->ps1[5] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_store(c, ea, 5, 0, 0); } 
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->f[1].d), v1 = (double)(float)(c->ps1[4] + c->ps1[1]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)464); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)472); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
goto L_801EB510;
L_801EB4C8:
{ uint32_t ea = (c->r[1] + (uint32_t)92); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)432); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
c->f[31].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 5, 0, 0); } 
{ double v0 = (double)(float)(c->f[5].d * c->f[31].d), v1 = (double)(float)(c->ps1[5] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->f[1].d), v1 = (double)(float)(c->ps1[4] + c->ps1[1]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)60); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)440); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)448); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[0].d); } 
L_801EB510:
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[1] + (uint32_t)48;
c->r[5] = c->r[1] + (uint32_t)60;
c->lr = 0x801EB520u; fn_801ECB18(c);
c->r[3] = LD32((c->r[1] + (uint32_t)8));
c->r[0] = LD32((c->r[1] + (uint32_t)12));
ST32(c->r[29], c->r[3]); 
ST32((c->r[29] + (uint32_t)4), c->r[0]); 
c->r[3] = LD32((c->r[1] + (uint32_t)16));
c->r[0] = LD32((c->r[1] + (uint32_t)20));
ST32((c->r[29] + (uint32_t)8), c->r[3]); 
ST32((c->r[29] + (uint32_t)12), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)116); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)148));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)144;
RET();
}
static void fn_801EB55C(CPU* c) {
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[5]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(fma(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)688); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)736); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[4].d + c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[3].u = c->f[3].u ^ 0x8000000000000000ull;
{ double v = (double)(float)(c->f[3].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(fma(c->f[2].d, c->f[0].d, c->f[1].d)); c->f[1].d = v; c->ps1[1] = v;  }
RET();
}
static void fn_801EB598(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[10] = (uint32_t)((int32_t)c->r[6] * 12);
c->f[4].d=c->ps1[4]=0x0.0p+0;
c->r[6] = LD32((c->r[3] + (uint32_t)416));
c->r[0] = LD32((c->r[3] + (uint32_t)384));
{ uint32_t x = c->r[6], y = c->r[10], r = x + y; c->r[9] = r; }
c->f[7].d=c->ps1[7]=0x1.0000000000000p-1;
{ uint32_t x = c->r[0], y = c->r[10], r = x + y; c->r[6] = r; }
{ uint32_t ea = c->r[9]; psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = c->r[6]; psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[6] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d + c->f[2].d), v1 = (double)(float)(c->ps1[3] + c->ps1[2]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[9] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = c->r[7]; psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[4].d); } 
{ double v0 = (double)(float)(c->f[6].d * c->f[7].d), v1 = (double)(float)(c->ps1[6] * c->f[7].d); c->f[8].d = v0; c->ps1[8] = v1;  }
{ uint32_t ea = (c->r[7] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[5].d * c->f[7].d), v1 = (double)(float)(c->ps1[5] * c->f[7].d); c->f[7].d = v0; c->ps1[7] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v0 = (double)(float)(c->f[8].d - c->f[3].d), v1 = (double)(float)(c->ps1[8] - c->ps1[3]); c->f[10].d = v0; c->ps1[10] = v1;  }
{ uint32_t ea = (c->r[7] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[4]; double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v0 = (double)(float)(c->f[7].d - c->f[2].d), v1 = (double)(float)(c->ps1[7] - c->ps1[2]); c->f[9].d = v0; c->ps1[9] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[7]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 10, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 9, 1, 0); } 
{ double v = (double)(float)(fma(c->f[3].d, c->f[2].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[5] + (uint32_t)4); psq_load(c, ea, 12, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)12); psq_load(c, ea, 11, 0, 0); }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = c->r[5]; psq_load(c, ea, 9, 0, 0); }
{ double v0 = (double)(float)(c->f[12].d * c->f[11].d), v1 = (double)(float)(c->ps1[12] * c->ps1[11]); c->f[12].d = v0; c->ps1[12] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)688); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)736); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[3].u = c->f[3].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 5, 1, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[9].d, c->f[10].d, c->f[12].d)), v1 = (double)(float)(fma(c->ps1[9], c->ps1[10], c->ps1[12])); c->f[11].d = v0; c->ps1[11] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[4].d); } 
{ double v = (double)(float)(c->f[3].d / c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 6, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 8, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 7, 1, 0); } 
{ double v0 = (double)(float)(c->f[11].d + c->ps1[12]), v1 = (double)(float)(c->ps1[12]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = c->r[8]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[8]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->cr[0] = FCMP(c->f[2].d, c->f[4].d);
if ((!CRB(0))) { goto L_801EB680; }
{ uint32_t ea = c->r[8]; STF32(ea, c->f[4].d); } 
goto L_801EB690;
L_801EB680:
if ((!CRB(1))) { goto L_801EB68C; }
{ double v = 1.0 / sqrt(c->f[2].d); c->f[0].d = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
L_801EB68C:
{ uint32_t ea = c->r[8]; STF32(ea, c->f[2].d); } 
L_801EB690:
{ uint32_t ea = c->r[8]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_801EB6A0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-128); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)132), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); } 
c->r[28] = c->r[3];
c->r[29] = c->r[4];
c->r[30] = LD32((c->r[3] + (uint32_t)616));
c->r[3] = c->r[28] + (uint32_t)368;
c->r[4] = c->r[30];
c->lr = 0x801EB6D8u; fn_80017CE4(c);
c->r[31] = c->r[3];
c->r[4] = c->r[30];
c->r[3] = c->r[28] + (uint32_t)400;
c->lr = 0x801EB6E8u; fn_80017CE4(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[5] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->r[3] = LD32(c->r[3]);
c->r[4] = LD32(c->r[31]);
c->r[3] = c->r[3] + (uint32_t)12;
c->r[4] = c->r[4] + (uint32_t)12;
c->lr = 0x801EB710u; fn_800AA41C(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x801EB718u; fn_800AA4A0(c);
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((CRB(2))) { goto L_801EB7A4; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_801EB7A4; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_801EB768; }
c->f[31].u = c->f[4].u;
goto L_801EB78C;
L_801EB768:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_801EB78C:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_801EB7A4:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
c->r[3] = c->r[28] + (uint32_t)368;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = c->r[29]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); } 
c->r[4] = LD32((c->r[28] + (uint32_t)616));
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[2].d); } 
c->lr = 0x801EB7D8u; fn_80017CE4(c);
c->r[6] = LD32(c->r[3]);
c->r[4] = c->r[1] + (uint32_t)32;
c->r[3] = c->r[1] + (uint32_t)44;
c->r[5] = c->r[1] + (uint32_t)56;
{ uint32_t ea = (c->r[6] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[6] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); } 
c->lr = 0x801EB7FCu; fn_800AA41C(c);
c->r[3] = c->r[1] + (uint32_t)68;
c->r[4] = c->r[1] + (uint32_t)56;
c->lr = 0x801EB808u; fn_800AA4E4(c);
{ uint32_t ea = (c->r[28] + (uint32_t)436); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
c->r[0] = LD32((c->r[1] + (uint32_t)132));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)128;
RET();
}
template<void(*Func)(CPU*)> static __attribute__((noinline)) unsigned step(void* self,const void*a=nullptr,const void*b=nullptr,float f=0.f){
 alignas(16) u8 stack[2048];CPU c={};c.r[1]=p32(stack+sizeof(stack)-32);c.r[3]=p32(self);c.r[4]=p32(a);c.r[5]=p32(b);c.f[1].d=f;Func(&c);return c.r[3];
}
// The original special bridge collider is populated by its parent Search
// methods, not by static BMD faces. Preserve ExObjColBase layout/attr.
class BridgeCol final:public ExObjColBase{
public:
 BridgeCol(J3DModelData *data,TVec3f scale):ExObjColBase(data,scale,CKind(5)){mAttr=1;mMaterial=0;mAttrIndex=0;mVelocity.zero();mColDepth=-1.f;mHeight=0.f;mNormal.set(0,1,0);mWallNormal.zero();}
 void makeParameter(J3DModelData *,Mtx)override{}
 void Search(TVec3f,TVec3f)override{}
 bool IsHitSphere(TVec3f,TVec3f,float)override{return false;}
 bool IsHitCylinder(TVec3f,TVec3f,const ObjColCylinder&)override{return false;}
};
class Bridge final:public ExGeographyObj {
public:
 Manager sides[2];alignas(4) u8 tail[0x310-0x1b0];
 template<typename T> T& field(unsigned off){return *reinterpret_cast<T*>((u8*)this+off);}
 explicit Bridge(const CrsData::SObject& row):ExGeographyObj(row),tail{}{
    mExBounds=nullptr;field<u32>(0x280)=row.mParam1<10?10:u16(row.mParam1);field<u8>(0x284)=u8(row.mParam2);
    if(row.mParam5){field<float>(0x260)=1.f;field<float>(0x25c)=100.f*row.mParam5;}
    // Original nonzero parameter selects a course .lbd, never substitute
    // a guessed profile. 2fb is original unused flag; preserve the layout.
    bool valid=false;
    if(row.mParam4){
        char path[64];snprintf(path,sizeof path,"/Bridge/Bridge_%04d.lbd",row.mParam4);
        if(auto raw=static_cast<const u8*>(ObjUtility::getPtrCourseArc(path))){
            for(unsigned i=0;i<9;++i)field<u32>(0x2d4+i*4)=(u32(raw[i*4])<<24)|(u32(raw[i*4+1])<<16)|(u32(raw[i*4+2])<<8)|raw[i*4+3];
            for(unsigned i=0;i<4;++i)field<u8>(0x2f8+i)=raw[0x24+i];
            for(unsigned i=0;i<5;++i)field<u32>(0x2fc+i*4)=(u32(raw[0x28+i*4])<<24)|(u32(raw[0x29+i*4])<<16)|(u32(raw[0x2a+i*4])<<8)|raw[0x2b+i*4];
            field<u8>(0x2f8)=0;valid=true;
        }
    }else{step<fn_801E86B4>(this);valid=true;}
    // If a provided asset is missing, retain silence/absence explicitly;
    // do not activate an approximate bridge. Nonzero reserved 2fc? use
    // new external implementation state outside the byte-verified 0x310.
    if(valid&&field<u32>(0x280)<=64){step<fn_801E80F4>(this);} // lists created only for valid original parameter data
    setObjFlagSimpleDraw();
 }
 ~Bridge()override{ddBridgeRenderDestroy(this);}
 bool hasNodes()const{return sides[0].nodes&&sides[1].nodes;}
 const char*getBmdFileName()override{return "/Objects/HBMaruta.bmd";}
 void createColModel(J3DModelData* data)override{if(!mExBounds&&data)mExBounds=new BridgeCol(data,mScale);}
 void loadmodel(J3DModelData* data)override{if(hasNodes())ddBridgeRenderLoad(this,data);}
 void createModel(JKRSolidHeap*h,u32 n)override{if(hasNodes())ddBridgeRenderCreate(this,h,n);}
 void makeSharedDL()override{if(hasNodes())ddBridgeRenderShared(this);}
 void lockDisplayList()override{if(hasNodes())ddBridgeRenderLock(this);}
 void reset()override{resetObject();_58=1;if(hasNodes())step<fn_801E80F4>(this);}
 void calc()override{if(hasNodes())step<fn_801E8EFC>(this);}
 void update()override{if(hasNodes())ddBridgeRenderUpdate(this);}
 void simpleDraw(u32 v)override{if(hasNodes())ddBridgeRenderDraw(this,v);}
 bool Search_Bound(const TVec3f& v)override{return hasNodes()&&mExBounds&&step<fn_801EAC84>(this,&v);}
 bool Search_BoundRadius(const TVec3f&v,float r)override{return hasNodes()&&mExBounds&&step<fn_801EAD54>(this,&v,nullptr,r);}
 void Search(const TVec3f& a,const TVec3f&b)override{if(hasNodes()&&mExBounds)step<fn_801EAE40>(this,&a,&b);}
 void AddVel(const TVec3f& a,const TVec3f&b)override{if(hasNodes())step<fn_801EA7FC>(this,&a,&b);}
 void Search_Wall(const TVec3f& a,float r)override{if(hasNodes()&&mExBounds)step<fn_801EB150>(this,&a,nullptr,r);}
};
static_assert(sizeof(ExGeographyObj)==0x170&&__builtin_offsetof(Bridge,sides)==0x170&&__builtin_offsetof(Bridge,tail)==0x1b0&&sizeof(Bridge)==0x310);
}
#undef R
#undef fma
#undef GCN_CLZ32
#undef CRB
#undef SET_CRB
#undef SET_CR0
#undef ROTL
#undef RET
GeographyObj *ddNewRetailBridge(const CrsData::SObject& row){return new ddBridge::Bridge(row);}

#include "Kaneshige/SimpleDrawer.h"
#include "Kaneshige/TexLODControl.h"
#include "JSystem/J3D/J3DModelLoader.h"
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
namespace bdr {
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
static inline void h80017ce4(HCtx *c);
static inline void h800aa41c(HCtx *c);
static inline void h800aa440(HCtx *c);
static inline void h800aa45c(HCtx *c);
static inline void h800aa4a0(HCtx *c);
static inline void h800aa504(HCtx *c);
static inline void h80182194(HCtx *c);
static inline void h80182630(HCtx *c);
static inline void h801826c4(HCtx *c);
static inline void h80182aac(HCtx *c);
static inline void h80182b34(HCtx *c);
static inline void h80190190(HCtx *c);
static inline void h801901d0(HCtx *c);
static inline void h80190238(HCtx *c);
static void h801e9528(HCtx *c);
static void h801e9884(HCtx *c);
static void h801e9cc8(HCtx *c);
static void h801e9d00(HCtx *c);
static void h801e9e70(HCtx *c);
static void h801ea054(HCtx *c);
static void h801e9528(HCtx* c) {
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
 { uint32_t ea = (c->r[1] + (uint32_t)208); ST64(ea, c->f[27].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)216); psq_store(c, ea, 27, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)192); ST64(ea, c->f[26].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)200); psq_store(c, ea, 26, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)144); ST32(ea + 0, c->r[20]); ST32(ea + 4, c->r[21]); ST32(ea + 8, c->r[22]); ST32(ea + 12, c->r[23]); ST32(ea + 16, c->r[24]); ST32(ea + 20, c->r[25]); ST32(ea + 24, c->r[26]); ST32(ea + 28, c->r[27]); ST32(ea + 32, c->r[28]); ST32(ea + 36, c->r[29]); ST32(ea + 40, c->r[30]); ST32(ea + 44, c->r[31]); }
 c->r[28] = LD32((c->r[3] + (uint32_t)368));
 c->r[23] = c->r[3];
 c->r[26] = LD32((c->r[3] + (uint32_t)400));
 c->r[24] = c->r[4];
 c->r[29] = LD32((c->r[28] + (uint32_t)12));
 c->r[31] = c->r[1] + (uint32_t)72;
 c->r[27] = LD32((c->r[26] + (uint32_t)12));
 c->r[30] = c->r[1] + (uint32_t)32;
 c->r[25] = LD32((c->r[3] + (uint32_t)652));
 c->r[22] = 0x0u;
 { uint32_t ea = (c->r[3] + (uint32_t)732); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].d=0x0.0p+0; c->ps1[31]=c->f[31].d;
 { uint32_t ea = (c->r[3] + (uint32_t)696); STF32(ea, c->f[0].d); }
 c->f[26].d=0x1.99999a0000000p-1; c->ps1[26]=c->f[26].d;
 { uint32_t ea = (c->r[3] + (uint32_t)736); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)700); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[31].d); }
 goto L_801E97B4;
L_801E95C4:
 c->r[3] = LD32(c->r[29]);
 c->r[5] = c->r[1] + (uint32_t)72;
 c->r[4] = LD32(c->r[28]);
 c->r[21] = LD32(c->r[26]);
 c->r[3] = c->r[3] + (uint32_t)12;
 c->r[20] = LD32(c->r[27]);
 c->r[4] = c->r[4] + (uint32_t)12;
 h800aa41c(c);
 c->r[3] = c->r[20] + (uint32_t)12;
 c->r[4] = c->r[21] + (uint32_t)12;
 c->r[5] = c->r[1] + (uint32_t)60;
 h800aa41c(c);
 { uint32_t ea = c->r[31]; psq_load(c, ea, 3, 0, 0); }
 c->r[3] = c->r[31];
 { uint32_t ea = (c->r[1] + (uint32_t)60); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d + c->f[2].d), v1 = (double)(float)(c->ps1[3] + c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = c->r[31]; psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); }
 h800aa4a0(c);
 c->cr[0] = FCMP(c->f[1].d, c->f[31].d);
 if ((!CRB(1))) { goto L_801E96A4; }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 2, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_801E96A4; }
 c->cr[0] = FCMP(c->f[4].d, c->f[31].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_801E9668; }
 c->f[30].u = c->f[4].u;
 goto L_801E968C;
L_801E9668:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[30].u = c->f[0].u;
L_801E968C:
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 0, 1, 0); }
L_801E96A4:
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 1, 0, 0); }
 c->r[3] = c->r[23];
 { uint32_t ea = (c->r[1] + (uint32_t)80); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[5] = c->r[30];
 { uint32_t ea = c->r[30]; psq_store(c, ea, 1, 0, 0); }
 c->r[4] = c->r[1] + (uint32_t)84;
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[0].d); }
 
 c->r[6] = LD32((c->r[23] + (uint32_t)384));
 c->r[0] = LD32((c->r[23] + (uint32_t)416));
 
 { uint32_t x = c->r[6], y = c->r[22], r = x + y; c->r[6] = r; }
 { uint32_t x = c->r[0], y = c->r[22], r = x + y; c->r[7] = r; }
 
 hVirtual<0x801e96dc>(c);
 c->r[3] = c->r[25];
 c->r[4] = c->r[1] + (uint32_t)84;
 h80182aac(c);
 c->r[3] = c->r[25];
 c->r[4] = c->r[23] + (uint32_t)696;
 h80182b34(c);
 { uint32_t ea = (c->r[23] + (uint32_t)684); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[25] = c->r[25] + (uint32_t)140;
 { uint32_t ea = (c->r[23] + (uint32_t)704); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)92); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)124); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)108); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); }
 { double v = (double)(float)(c->f[26].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)128); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)96); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)112); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[3].d); }
 { double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1; }
 c->f[27].d=-0x1.0000000000000p+0; c->ps1[27]=c->f[27].d;
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); }
 c->r[0] = LD32((c->r[23] + (uint32_t)672));
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[7].d = v0; c->ps1[7] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 6, 1, 0); }
 { uint32_t x = c->r[0], y = c->r[22], r = x + y; c->r[3] = r; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[5].d); }
 { double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d + c->f[6].d), v1 = (double)(float)(c->ps1[0] + c->ps1[6]); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[4].d); }
 { double v0 = (double)(float)(c->f[7].d + c->f[6].d), v1 = (double)(float)(c->ps1[7] + c->ps1[6]); c->f[5].d = v0; c->ps1[5] = v1; }
 { double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[4].d = v0; c->ps1[4] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[2].d), v1 = (double)(float)(c->ps1[1] + c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[4].d + c->f[2].d), v1 = (double)(float)(c->ps1[4] + c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 3, 1, 0); }
 c->r[0] = LD32((c->r[23] + (uint32_t)676));
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 7, 1, 0); }
 { uint32_t x = c->r[0], y = c->r[22], r = x + y; c->r[3] = r; }
 c->r[22] = c->r[22] + (uint32_t)12;
 { uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 5, 1, 0); }
 c->r[28] = LD32((c->r[28] + (uint32_t)12));
 c->r[26] = LD32((c->r[26] + (uint32_t)12));
 c->r[29] = LD32((c->r[29] + (uint32_t)12));
 c->r[27] = LD32((c->r[27] + (uint32_t)12));
L_801E97B4:
 c->r[0] = LD32((c->r[23] + (uint32_t)372));
 c->cr[0] = CMPU(c->r[28], c->r[0]);
 if ((!CRB(2))) {  goto L_801E95C4; }
 c->r[3] = c->r[1] + (uint32_t)44;
 h80190190(c);
 c->r[4] = LD32((c->r[23] + (uint32_t)652));
 c->r[3] = c->r[1] + (uint32_t)44;
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
 c->r[4] = LD32(c->r[4]);
 h801901d0(c);
 c->r[3] = LD32((c->r[23] + (uint32_t)640));
 c->r[21] = c->r[3] + (uint32_t)-1;
 goto L_801E9818;
L_801E97E8:
 c->r[20] = LD32((c->r[23] + (uint32_t)652));
 c->r[22] = 0x0u;
 goto L_801E9810;
L_801E97F4:
 c->r[3] = c->r[20];
 c->r[4] = c->r[24];
 c->r[5] = 0x0u;
 c->r[6] = 0x1u;
 h80182194(c);
 c->r[20] = c->r[20] + (uint32_t)140;
 c->r[22] = c->r[22] + (uint32_t)1;
L_801E9810:
 c->cr[0] = CMPU(c->r[22], c->r[21]);
 if ((CRB(0))) {  goto L_801E97F4; }
L_801E9818:
 c->r[3] = c->r[1] + (uint32_t)44;
 h80190238(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) {  goto L_801E97E8; }
 c->r[0] = LD8((c->r[23] + (uint32_t)638));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_801E9840; }
 c->r[3] = c->r[23];
 c->r[4] = c->r[24];
 h801e9884(c);
L_801E9840:
 { uint32_t ea = (c->r[1] + (uint32_t)280); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)272); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)264); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)256); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)248); psq_load(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)240); c->f[29].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)232); psq_load(c, ea, 28, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)224); c->f[28].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)216); psq_load(c, ea, 27, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)208); c->f[27].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)200); psq_load(c, ea, 26, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)192); c->f[26].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)144); c->r[20] = LD32(ea + 0); c->r[21] = LD32(ea + 4); c->r[22] = LD32(ea + 8); c->r[23] = LD32(ea + 12); c->r[24] = LD32(ea + 16); c->r[25] = LD32(ea + 20); c->r[26] = LD32(ea + 24); c->r[27] = LD32(ea + 28); c->r[28] = LD32(ea + 32); c->r[29] = LD32(ea + 36); c->r[30] = LD32(ea + 40); c->r[31] = LD32(ea + 44); }
 c->r[0] = LD32((c->r[1] + (uint32_t)292));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)288;
 return;
}
static void h801e9884(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-160); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)164), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)120); ST32(ea + 0, c->r[22]); ST32(ea + 4, c->r[23]); ST32(ea + 8, c->r[24]); ST32(ea + 12, c->r[25]); ST32(ea + 16, c->r[26]); ST32(ea + 20, c->r[27]); ST32(ea + 24, c->r[28]); ST32(ea + 28, c->r[29]); ST32(ea + 32, c->r[30]); ST32(ea + 36, c->r[31]); }
 c->r[26] = c->r[3];
 c->r[29] = c->r[1] + (uint32_t)36;
 c->r[30] = c->r[1] + (uint32_t)24;
 c->r[27] = c->r[4];
 c->r[22] = 0x0u;
 c->r[24] = LD32((c->r[3] + (uint32_t)656));
 c->r[25] = LD32((c->r[3] + (uint32_t)660));
 c->r[28] = LD32((c->r[3] + (uint32_t)640));
 c->r[31] = LD32((c->r[3] + (uint32_t)672));
 c->r[23] = LD32((c->r[3] + (uint32_t)676));
 goto L_801E9974;
L_801E98C0:
 { uint32_t ea = c->r[31]; psq_load(c, ea, 1, 0, 0); }
 c->r[3] = c->r[26];
 { uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[6] = c->r[29];
 c->r[7] = c->r[30];
 c->r[4] = c->r[1] + (uint32_t)60;
 { uint32_t ea = c->r[29]; psq_store(c, ea, 1, 0, 0); }
 c->r[5] = c->r[1] + (uint32_t)48;
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = c->r[30]; psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); }
 h801e9e70(c);
 c->r[3] = c->r[24];
 c->r[4] = c->r[1] + (uint32_t)60;
 h80182aac(c);
 c->r[3] = c->r[24];
 c->r[4] = c->r[1] + (uint32_t)48;
 h80182b34(c);
 { uint32_t ea = c->r[23]; psq_load(c, ea, 1, 0, 0); }
 c->r[3] = c->r[26];
 { uint32_t ea = (c->r[23] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[6] = c->r[29];
 c->r[7] = c->r[30];
 c->r[4] = c->r[1] + (uint32_t)60;
 { uint32_t ea = c->r[29]; psq_store(c, ea, 1, 0, 0); }
 c->r[5] = c->r[1] + (uint32_t)48;
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[23] + (uint32_t)12); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[23] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = c->r[30]; psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); }
 h801e9e70(c);
 c->r[3] = c->r[25];
 c->r[4] = c->r[1] + (uint32_t)60;
 h80182aac(c);
 c->r[3] = c->r[25];
 c->r[4] = c->r[1] + (uint32_t)48;
 h80182b34(c);
 c->r[22] = c->r[22] + (uint32_t)1;
 c->r[24] = c->r[24] + (uint32_t)140;
 c->r[25] = c->r[25] + (uint32_t)140;
 c->r[31] = c->r[31] + (uint32_t)12;
 c->r[23] = c->r[23] + (uint32_t)12;
L_801E9974:
 c->r[0] = c->r[28] + (uint32_t)-2;
 c->cr[0] = CMPU(c->r[22], c->r[0]);
 if ((CRB(0))) {  goto L_801E98C0; }
 c->r[3] = c->r[1] + (uint32_t)8;
 h80190190(c);
 c->r[4] = LD32((c->r[26] + (uint32_t)656));
 c->r[3] = c->r[1] + (uint32_t)8;
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
 c->r[4] = LD32(c->r[4]);
 h801901d0(c);
 goto L_801E99F0;
L_801E99A0:
 c->r[24] = LD32((c->r[26] + (uint32_t)656));
 c->r[22] = 0x0u;
 c->r[25] = LD32((c->r[26] + (uint32_t)660));
 goto L_801E99E4;
L_801E99B0:
 c->r[3] = c->r[24];
 c->r[4] = c->r[27];
 c->r[5] = 0x0u;
 c->r[6] = 0x1u;
 h80182194(c);
 c->r[3] = c->r[25];
 c->r[4] = c->r[27];
 c->r[5] = 0x0u;
 c->r[6] = 0x1u;
 h80182194(c);
 c->r[24] = c->r[24] + (uint32_t)140;
 c->r[25] = c->r[25] + (uint32_t)140;
 c->r[22] = c->r[22] + (uint32_t)1;
L_801E99E4:
 c->r[0] = c->r[28] + (uint32_t)-2;
 c->cr[0] = CMPU(c->r[22], c->r[0]);
 if ((CRB(0))) {  goto L_801E99B0; }
L_801E99F0:
 c->r[3] = c->r[1] + (uint32_t)8;
 h80190238(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) {  goto L_801E99A0; }
 c->r[0] = LD8((c->r[26] + (uint32_t)644));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_801E9BBC; }
 c->r[31] = LD32((c->r[26] + (uint32_t)664));
 c->r[28] = c->r[0];
 c->r[30] = LD32((c->r[26] + (uint32_t)668));
 c->r[29] = 0x0u;
 goto L_801E9B1C;
L_801E9A20:
 c->r[0] = 0x1u;
 c->r[3] = LD32((c->r[26] + (uint32_t)388));
 c->r[24] = (c->r[29] & 0x20) ? 0 : (c->r[0] << (c->r[29] & 31));
 c->r[0] = c->r[3] & c->r[24]; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_801E9A40; }
 c->r[3] = c->r[31];
 h80182630(c);
 goto L_801E9A48;
L_801E9A40:
 c->r[3] = c->r[31];
 h801826c4(c);
L_801E9A48:
 c->r[3] = c->r[26] + (uint32_t)368;
 c->r[4] = c->r[28] + (uint32_t)1;
 h80017ce4(c);
 c->r[25] = LD32(c->r[3]);
 c->r[4] = c->r[28];
 c->r[3] = c->r[26] + (uint32_t)368;
 h80017ce4(c);
 c->r[4] = c->r[3];
 c->r[3] = c->r[26];
 c->r[6] = LD32(c->r[4]);
 c->r[7] = c->r[25];
 c->r[4] = c->r[1] + (uint32_t)60;
 c->r[5] = c->r[1] + (uint32_t)48;
 h801ea054(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[1] + (uint32_t)60;
 h80182aac(c);
 c->r[3] = c->r[31];
 c->r[4] = c->r[1] + (uint32_t)48;
 h80182b34(c);
 c->r[0] = LD32((c->r[26] + (uint32_t)388));
 c->r[0] = c->r[0] & c->r[24]; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_801E9AB0; }
 c->r[3] = c->r[31];
 h80182630(c);
 goto L_801E9AB8;
L_801E9AB0:
 c->r[3] = c->r[30];
 h801826c4(c);
L_801E9AB8:
 c->r[3] = c->r[26] + (uint32_t)400;
 c->r[4] = c->r[28] + (uint32_t)1;
 h80017ce4(c);
 c->r[25] = LD32(c->r[3]);
 c->r[4] = c->r[28];
 c->r[3] = c->r[26] + (uint32_t)400;
 h80017ce4(c);
 c->r[4] = c->r[3];
 c->r[3] = c->r[26];
 c->r[6] = LD32(c->r[4]);
 c->r[7] = c->r[25];
 c->r[4] = c->r[1] + (uint32_t)60;
 c->r[5] = c->r[1] + (uint32_t)48;
 h801ea054(c);
 c->r[3] = c->r[30];
 c->r[4] = c->r[1] + (uint32_t)60;
 h80182aac(c);
 c->r[3] = c->r[30];
 c->r[4] = c->r[1] + (uint32_t)48;
 h80182b34(c);
 c->r[0] = LD8((c->r[26] + (uint32_t)644));
 c->r[31] = c->r[31] + (uint32_t)140;
 c->r[30] = c->r[30] + (uint32_t)140;
 c->r[29] = c->r[29] + (uint32_t)1;
 { uint32_t x = c->r[28], y = c->r[0], r = x + y; c->r[28] = r; }
L_801E9B1C:
 c->r[3] = LD8((c->r[26] + (uint32_t)644));
 c->r[0] = LD32((c->r[26] + (uint32_t)640));
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[3] = r; }
 c->r[0] = c->r[3] + (uint32_t)-1;
 c->cr[0] = CMPU(c->r[28], c->r[0]);
 if ((CRB(0))) {  goto L_801E9A20; }
 c->r[4] = LD32((c->r[26] + (uint32_t)656));
 c->r[3] = c->r[1] + (uint32_t)8;
 c->r[4] = LD32((c->r[4] + (uint32_t)8));
 c->r[4] = LD32(c->r[4]);
 h801901d0(c);
 goto L_801E9BAC;
L_801E9B4C:
 c->r[24] = LD32((c->r[26] + (uint32_t)664));
 c->r[25] = LD32((c->r[26] + (uint32_t)668));
 c->r[22] = LD8((c->r[26] + (uint32_t)644));
 goto L_801E9B94;
L_801E9B5C:
 c->r[3] = c->r[24];
 c->r[4] = c->r[27];
 c->r[5] = 0x0u;
 c->r[6] = 0x1u;
 h80182194(c);
 c->r[3] = c->r[25];
 c->r[4] = c->r[27];
 c->r[5] = 0x0u;
 c->r[6] = 0x1u;
 h80182194(c);
 c->r[0] = LD8((c->r[26] + (uint32_t)644));
 c->r[24] = c->r[24] + (uint32_t)140;
 c->r[25] = c->r[25] + (uint32_t)140;
 { uint32_t x = c->r[22], y = c->r[0], r = x + y; c->r[22] = r; }
L_801E9B94:
 c->r[3] = LD8((c->r[26] + (uint32_t)644));
 c->r[0] = LD32((c->r[26] + (uint32_t)640));
 { uint32_t x = ~c->r[3], y = c->r[0], r = y - c->r[3]; c->r[3] = r; }
 c->r[0] = c->r[3] + (uint32_t)-1;
 c->cr[0] = CMPU(c->r[22], c->r[0]);
 if ((CRB(0))) {  goto L_801E9B5C; }
L_801E9BAC:
 c->r[3] = c->r[1] + (uint32_t)8;
 h80190238(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) {  goto L_801E9B4C; }
L_801E9BBC:
 { uint32_t ea = (c->r[1] + (uint32_t)120); c->r[22] = LD32(ea + 0); c->r[23] = LD32(ea + 4); c->r[24] = LD32(ea + 8); c->r[25] = LD32(ea + 12); c->r[26] = LD32(ea + 16); c->r[27] = LD32(ea + 20); c->r[28] = LD32(ea + 24); c->r[29] = LD32(ea + 28); c->r[30] = LD32(ea + 32); c->r[31] = LD32(ea + 36); }
 c->r[0] = LD32((c->r[1] + (uint32_t)164));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)160;
 return;
}
static void h801e9cc8(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 { uint32_t ea = (c->r[5] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 c->r[8] = c->r[1] + (uint32_t)8;
 { uint32_t ea = c->r[5]; psq_load(c, ea, 1, 0, 0); }
 c->r[5] = c->r[8];
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); }
 { uint32_t ea = c->r[8]; psq_store(c, ea, 1, 0, 0); }
 h801e9d00(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h801e9d00(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 c->r[3] = c->r[1] + (uint32_t)8;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)48); ST32(ea + 0, c->r[28]); ST32(ea + 4, c->r[29]); ST32(ea + 8, c->r[30]); ST32(ea + 12, c->r[31]); }
 c->r[30] = c->r[6];
 c->r[31] = c->r[7];
 { uint32_t ea = c->r[30]; psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = c->r[31]; psq_load(c, ea, 1, 0, 0); }
 c->r[28] = c->r[4];
 { uint32_t ea = (c->r[30] + (uint32_t)8); psq_load(c, ea, 3, 1, 0); }
 c->r[29] = c->r[5];
 { double v0 = (double)(float)(c->f[4].d + c->f[1].d), v1 = (double)(float)(c->ps1[4] + c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
 c->r[4] = c->r[3];
 { double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); }
 c->f[1].d=0x1.0000000000000p-1; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); }
 { uint32_t ea = c->r[3]; psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 3, 1, 0); }
 h800aa440(c);
 { uint32_t ea = c->r[31]; psq_load(c, ea, 3, 0, 0); }
 c->r[3] = c->r[1] + (uint32_t)20;
 { uint32_t ea = c->r[30]; psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[30] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = c->r[3]; psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); }
 h800aa4a0(c);
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 if ((!CRB(0))) { goto L_801E9DBC; }
 c->r[3] = c->r[1] + (uint32_t)20;
 c->r[4] = c->r[3];
 h800aa45c(c);
L_801E9DBC:
 c->r[4] = c->r[29];
 c->r[3] = c->r[1] + (uint32_t)20;
 c->r[5] = c->r[1] + (uint32_t)32;
 h800aa504(c);
 c->r[3] = c->r[1] + (uint32_t)32;
 h800aa4a0(c);
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 if ((!CRB(0))) { goto L_801E9DEC; }
 c->r[3] = c->r[1] + (uint32_t)32;
 c->r[4] = c->r[3];
 h800aa45c(c);
L_801E9DEC:
 c->r[5] = c->r[29];
 c->r[3] = c->r[1] + (uint32_t)32;
 c->r[4] = c->r[1] + (uint32_t)20;
 h800aa504(c);
 { uint32_t ea = c->r[29]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = c->r[28]; STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[28] + (uint32_t)16); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[29] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[28] + (uint32_t)32); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[28] + (uint32_t)4); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[28] + (uint32_t)20); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[28] + (uint32_t)36); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[28] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[28] + (uint32_t)24); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[28] + (uint32_t)40); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[28] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[28] + (uint32_t)28); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[28] + (uint32_t)44); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->r[28] = LD32(ea + 0); c->r[29] = LD32(ea + 4); c->r[30] = LD32(ea + 8); c->r[31] = LD32(ea + 12); }
 c->r[0] = LD32((c->r[1] + (uint32_t)68));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)64;
 return;
}
static void h801e9e70(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-112); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)116), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)68); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); }
 { uint32_t ea = c->r[6]; psq_load(c, ea, 4, 0, 0); }
 c->r[8] = c->r[1] + (uint32_t)32;
 { uint32_t ea = c->r[7]; psq_load(c, ea, 0, 0, 0); }
 c->r[29] = c->r[3];
 { uint32_t ea = (c->r[6] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
 c->r[30] = c->r[4];
 { uint32_t ea = (c->r[7] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[4].d + c->f[0].d), v1 = (double)(float)(c->ps1[4] + c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1; }
 c->f[5].d=0x1.0000000000000p-1; c->ps1[5]=c->f[5].d;
 { double v0 = (double)(float)(c->f[0].d - c->f[4].d), v1 = (double)(float)(c->ps1[0] - c->ps1[4]); c->f[6].d = v0; c->ps1[6] = v1; }
 { double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1; }
 c->r[31] = c->r[5];
 { double v0 = (double)(float)(c->f[1].d - c->f[2].d), v1 = (double)(float)(c->ps1[1] - c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(c->f[3].d * c->f[5].d), v1 = (double)(float)(c->ps1[3] * c->f[5].d); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 3, 0, 0); }
 { double v0 = (double)(float)(c->f[0].d * c->f[5].d), v1 = (double)(float)(c->ps1[0] * c->f[5].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 0, 1, 0); }
 c->r[3] = c->r[8];
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 1, 1, 0); }
 { uint32_t ea = c->r[8]; psq_store(c, ea, 6, 0, 0); }
 { uint32_t ea = (c->r[8] + (uint32_t)8); psq_store(c, ea, 4, 1, 0); }
 h800aa4a0(c);
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 3, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
 { double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1; }
 c->f[2].d=0x1.0000000000000p+5; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[5].d = v0; c->ps1[5] = v1; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[5].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1; }
 c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_801E9F70; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_801E9F34; }
 c->f[31].u = c->f[5].u;
 goto L_801E9F58;
L_801E9F34:
 { double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v; }
 c->f[3].d=0x1.0000000000000p-1; c->ps1[3]=c->f[3].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(-fma(c->f[5].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_801E9F58:
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[2].d * c->f[31].d), v1 = (double)(float)(c->ps1[2] * c->f[31].d); c->f[2].d = v0; c->ps1[2] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); }
L_801E9F70:
 c->f[0].d=0x1.0000000000000p-1; c->ps1[0]=c->f[0].d;
 c->r[3] = c->r[1] + (uint32_t)8;
 { uint32_t ea = (c->r[29] + (uint32_t)692); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->r[4] = c->r[1] + (uint32_t)32;
 { double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[3].d = v; c->ps1[3] = v; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->f[1].d=0x1.0000000000000p+0; c->ps1[1]=c->f[1].d;
 c->r[5] = c->r[1] + (uint32_t)20;
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); }
 { double v = (double)(float)(c->f[3].d / c->f[2].d); c->f[30].d = v; c->ps1[30] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); }
 h800aa504(c);
 c->r[3] = c->r[1] + (uint32_t)32;
 c->r[4] = c->r[1] + (uint32_t)20;
 c->r[5] = c->r[1] + (uint32_t)8;
 h800aa504(c);
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = c->r[30]; STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)16); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)32); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)4); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)20); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)36); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)8); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)24); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)40); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)12); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)28); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)44); STF32(ea, c->f[1].d); }
 { uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[30].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)68); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
 c->r[0] = LD32((c->r[1] + (uint32_t)116));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)112;
 return;
}
static void h801ea054(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)100), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 { uint32_t ea = (c->r[6] + (uint32_t)12); psq_load(c, ea, 2, 0, 0); }
 c->r[8] = 0x803D0000u;
 { uint32_t ea = (c->r[7] + (uint32_t)12); psq_load(c, ea, 0, 0, 0); }
 c->r[30] = c->r[4];
 { uint32_t ea = (c->r[6] + (uint32_t)20); psq_load(c, ea, 3, 1, 0); }
 c->r[31] = c->r[5];
 { double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1; }
 { uint32_t ea = (c->r[7] + (uint32_t)20); psq_load(c, ea, 1, 1, 0); }
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[2].d); }
 c->f[7].d=0x1.0000000000000p-1; c->ps1[7]=c->f[7].d;
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); }
 { double v0 = (double)(float)(c->f[4].d * c->f[7].d), v1 = (double)(float)(c->ps1[4] * c->f[7].d); c->f[3].d = v0; c->ps1[3] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 4, 0, 0); }
 { double v0 = (double)(float)(c->f[5].d * c->f[7].d), v1 = (double)(float)(c->ps1[5] * c->f[7].d); c->f[6].d = v0; c->ps1[6] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 10, 0, 0); }
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(c->f[10].d * c->f[10].d), v1 = (double)(float)(c->ps1[10] * c->ps1[10]); c->f[10].d = v0; c->ps1[10] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 5, 1, 0); }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[4].d=0x1.f400000000000p+10; c->ps1[4]=c->f[4].d;
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 3, 0, 0); }
 { double v0 = (double)(float)(fma(c->f[2].d, c->f[2].d, c->f[10].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[2], c->ps1[10])); c->f[9].d = v0; c->ps1[9] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 3, 0, 0); }
 c->f[1].d=0x1.f400000000000p+9; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { double v0 = (double)(float)(c->f[9].d + c->ps1[10]), v1 = (double)(float)(c->ps1[10]); c->f[9].d = v0; c->ps1[9] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)60); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[3].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 6, 1, 0); }
 { double v = (double)(float)(c->f[5].d + c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 c->cr[0] = FCMP(c->f[9].d, c->f[0].d);
 { uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[2].d); }
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_801EA160; }
 c->cr[0] = FCMP(c->f[9].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_801EA128; }
 c->f[8].u = c->f[9].u;
 goto L_801EA148;
L_801EA128:
 { double v = 1.0 / sqrt(c->f[9].d); c->f[2].d = v; }
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[2].d; c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[7].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[9].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[8].u = c->f[0].u;
L_801EA148:
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[8].d), v1 = (double)(float)(c->ps1[1] * c->f[8].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[8].d), v1 = (double)(float)(c->ps1[0] * c->f[8].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); }
L_801EA160:
 { uint32_t ea = (c->r[3] + (uint32_t)692); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[3] = c->r[1] + (uint32_t)32;
 c->f[2].d=0x1.f400000000000p+9; c->ps1[2]=c->f[2].d;
 c->r[4] = c->r[1] + (uint32_t)20;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->r[5] = c->r[1] + (uint32_t)8;
 { double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[31].d = v; c->ps1[31] = v; }
 c->f[1].d=0x1.0000000000000p+0; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); }
 h800aa504(c);
 c->r[3] = c->r[1] + (uint32_t)8;
 c->r[4] = c->r[1] + (uint32_t)32;
 c->r[5] = c->r[1] + (uint32_t)20;
 h800aa504(c);
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = c->r[30]; STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)16); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)32); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)4); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)20); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)36); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)8); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)24); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)40); STF32(ea, c->f[4].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)12); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)28); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)44); STF32(ea, c->f[1].d); }
 { uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)100));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)96;
 return;
}
#define HR(n) c->r[n]
#define HF(n) c->f[n].d
#define HPT(n,t) ((t*)HR(n))
#define HME(t) HPT(3,t)
#define HW(addr,body) static inline void h##addr(HCtx*c){body;}
HW(80017ce4,HR(3)=hp(HME(JSUPtrList)->getNthLink(HR(4))))
HW(800aa41c,PSVECSubtract(HPT(3,Vec),HPT(4,Vec),HPT(5,Vec)))
HW(800aa440,PSVECScale(HPT(3,Vec),HPT(4,Vec),HF(1)))
HW(800aa45c,PSVECNormalize(HPT(3,Vec),HPT(4,Vec)))
HW(800aa4a0,HF(1)=PSVECMag(HPT(3,Vec)))
HW(800aa504,PSVECCrossProduct(HPT(3,Vec),HPT(4,Vec),HPT(5,Vec)))
HW(80182194,HME(ExModel)->simpleDraw(HR(4),(MtxPtr)HR(5),HR(6)))
HW(80182630,HME(ExModel)->show())
HW(801826c4,HME(ExModel)->hide())
HW(80182aac,HME(ExModel)->setBaseTRMtx((MtxPtr)HR(4)))
HW(80182b34,HME(ExModel)->setBaseScale(*HPT(4,HV)))
HW(80190190,new ((void*)HR(3)) SimpleDrawer)
HW(801901d0,HME(SimpleDrawer)->drawInit(HPT(4,J3DModelData)))
HW(80190238,HR(3)=HME(SimpleDrawer)->loadPreDrawSetting())
template<unsigned PC> static inline void hVirtual(HCtx*c){static_assert(PC==0x801e96dc,"only confirmed bridge geometry method");h801e9cc8(c);}
static void render(GeographyObj*p,u32 v){HCtx c{};alignas(8) unsigned char stack[1024];c.r[1]=hp(stack+sizeof(stack)-32);c.r[3]=hp(p);c.r[4]=v;h801e9528(&c);}
}
}
// Called only by the original StringBridge geometry factory and its 0x310-byte actor.
namespace {
using BRVec=JGeometry::TVec3f;
template<class T>static inline T& bf(GeographyObj*o,unsigned a){return *reinterpret_cast<T*>((char*)o+a);}
static_assert(sizeof(ExModel)==0x8c,"PAL bridge ExModel instance stride");
static bool bridgeRenderValid(GeographyObj*o){return o&&bf<u32>(o,0x280)>=2&&bf<u32>(o,0x280)<=65535;}
static void bridgeAssign(ExModel *models,u32 n,J3DModelData*d){if(!models||!d)return;
 for(u32 i=0;i<n;i++){models[i].setModelData(d);if(RCMGetManager()&&RCMGetCourse())RCMGetCourse()->setFogInfo(d);if(TexLODControl::getManager())ExModel::setLODBias(d,TexLODControl::getGeographyLODBias());}}
// Common PAL order: deck[0..], side pair[0], side pair[1], ... vertical pair[0], ...
template<class FN>static void bridgeEach(GeographyObj*o,FN fn,bool rope,bool locking,u32 maxVertical){
 u32 n=bf<u32>(o,0x280);auto deck=bf<ExModel*>(o,0x28c);if(deck)for(u32 i=0;i<n-1;i++)fn(deck[i]);if(!rope)return;
 auto l=bf<ExModel*>(o,0x290),r=bf<ExModel*>(o,0x294);if(l&&r)for(u32 i=0;i<n-2;i++){fn(l[i]);fn(r[i]);}
 l=bf<ExModel*>(o,0x298);r=bf<ExModel*>(o,0x29c);if(!l||!r)return;
 for(u32 i=0;i<maxVertical;i++){const u32 bit=i<32?(1u<<i):0;
 if(!locking||(bf<u32>(o,0x184)&bit))fn(l[i]);if(!locking||(bf<u32>(o,0x1a4)&bit))fn(r[i]);}
}
}
void ddBridgeRenderLoad(GeographyObj*o,J3DModelData*d){
 if(!bridgeRenderValid(o)||!d||!d->getJointNum()||!d->getJointNodePointer(0))return;
 u32 n=bf<u32>(o,0x280),nV=bf<u32>(o,0x288);auto &deck=bf<ExModel*>(o,0x28c);if(!deck)deck=new ExModel[n-1];
 auto &port=bf<ExModel*>(o,0x290),&starboard=bf<ExModel*>(o,0x294),&lv=bf<ExModel*>(o,0x298),&rv=bf<ExModel*>(o,0x29c);
 if(!port&&!starboard){port=new ExModel[n-2];starboard=new ExModel[n-2];bf<BRVec*>(o,0x2a0)=new BRVec[n-1];bf<BRVec*>(o,0x2a4)=new BRVec[n-1];}
 if(bf<u8>(o,0x284)&&!lv&&!rv){lv=new ExModel[nV];rv=new ExModel[nV];}
 bridgeAssign(deck,n-1,d);auto max=d->getJointNodePointer(0)->getMax();bf<float>(o,0x2b0)=max->y;bf<float>(o,0x2ac)=max->z;
 o->createColModel(d);auto& scale=bf<BRVec>(o,0x2b8);scale.set(1.f,1.f,max->z?bf<float>(o,0x1b0)/max->z:1.f);
 auto source=ObjUtility::getPtrCourseArc((char*)"/Objects/HBMarutaLope.bmd");bf<u8>(o,0x27e)=0;
 if(!source)return;auto rope=J3DModelLoaderDataBase::load(source,0x18210010);
 if(!rope||!rope->getJointNum()||!rope->getJointNodePointer(0))return;
 ExModel::patchModelData(rope);if(auto mgr=GetGeoObjMgr())__builtin_memcpy(mgr->_20,&rope,sizeof(rope));bf<u8>(o,0x27e)=1;
 for(u32 i=0;i<n-2;i++){bridgeAssign(port?port+i:nullptr,1,rope);bridgeAssign(starboard?starboard+i:nullptr,1,rope);}for(u32 i=0;i<nV;i++){bridgeAssign(lv?lv+i:nullptr,1,rope);bridgeAssign(rv?rv+i:nullptr,1,rope);}bf<float>(o,0x2b4)=rope->getJointNodePointer(0)->getMax()->z;
}
void ddBridgeRenderCreate(GeographyObj*o,JKRSolidHeap*h,u32 flags){if(!bridgeRenderValid(o)||!h)return;
 bridgeEach(o,[h,flags](ExModel&m){if(m.mModelData&&m.getModelData())m.createModel(h,flags,0);},true,false,bf<u32>(o,0x288));}
void ddBridgeRenderShared(GeographyObj*o){if(!bridgeRenderValid(o))return;auto d=bf<ExModel*>(o,0x28c);if(d&&d->mModelData&&d->getModelData())d->makeSharedDL();
 if(bf<u8>(o,0x27e)&&bf<u32>(o,0x280)>2){auto m=bf<ExModel*>(o,0x290);auto r=m&&m->mModelData?m->getModelData():nullptr;if(r){Mtx mtx;PSMTXIdentity(mtx);r->newSharedDisplayList(0x40000);r->simpleCalcMaterial(0,mtx);r->makeSharedDL();}}}
void ddBridgeRenderLock(GeographyObj*o){if(!bridgeRenderValid(o))return;bridgeEach(o,[](ExModel&m){if(m.mModel&&m.getModel())m.getModel()->lock();},true,true,bf<u32>(o,0x288));}
void ddBridgeRenderUpdate(GeographyObj*o){if(!bridgeRenderValid(o)||!bf<ExModel*>(o,0x28c))return;u32 n=bf<u32>(o,0x280),g=bf<u8>(o,0x284),lim=bf<u32>(o,0x288),nv=0;if(g&&n>g+1)for(u32 i=g;i<n-g-1&&nv<lim;i+=g)++nv;bridgeEach(o,[](ExModel&m){if(m.mModelData&&m.getModelData())m.update(0);},bf<u8>(o,0x27e),false,nv);}
void ddBridgeRenderDraw(GeographyObj*o,u32 v){if(!bridgeRenderValid(o)||!bf<void*>(o,0x170)||!bf<void*>(o,0x190))return;
 auto d=bf<ExModel*>(o,0x28c);if(d&&d->mModelData&&d->getModelData()&&bf<BRVec*>(o,0x2a0)&&bf<BRVec*>(o,0x2a4))bdr::render(o,v);}
void ddBridgeRenderDestroy(GeographyObj*o){if(!o)return;for(unsigned i=0x28c;i<=0x29c;i+=4){auto&m=bf<ExModel*>(o,i);delete[] m;m=nullptr;}
 for(unsigned i=0x2a0;i<=0x2a4;i+=4){auto&p=bf<BRVec*>(o,i);delete[] p;p=nullptr;}}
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
