
// Native Snow course objects; source of parameters/branches is the owner's PAL retail DOL.
// Keep separate from warehouse/model bridge and the central factory table.
#include "Sato/GeographyObj.h"
#include "Sato/ObjUtility.h"
#include "Sato/ObjCollision.h"
#include "Sato/ItemObj.h"
#include "Sato/JPEffectMgr.h"
#include "Sato/J3DAnmObject.h"
#include "Sato/StateObserver.h"
#include "Shiraiwa/SiUtil.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/Course/CrsGround.h"
#include "Yamamoto/kartCtrl.h"
#include "Inagaki/GameSoundMgr.h"
namespace {
using SnowVec=JGeometry::TVec3f;
// Original assets may be shared; the native bridge keeps a writable mesh cache/clip frame, so allocate one pair per instance.
static void *snowmanBlsSrc,*snowmanBlkSrc;
class RetailSnowMan final: public GeographyObj {
    J3DAnmObjCluster cluster;
public:
    explicit RetailSnowMan(const CrsData::SObject &e):GeographyObj(e){}
    const char *getBmdFileName() override{return "/Objects/Snowman1.bmd";}
    void loadAnimation() override {
        snowmanBlsSrc=ObjUtility::getPtrCourseArc((char*)"/Objects/Snowman1.bls");
        snowmanBlkSrc=ObjUtility::getPtrCourseArc((char*)"/Objects/Snowman1.blk");
    }
    void createModel(JKRSolidHeap *h,u32 f) override {
        mModel.createModel(h,f,0);
        J3DDeformData *snowmanDeform=nullptr;J3DAnmCluster *snowmanBLK=nullptr;
        if(snowmanBlsSrc&&snowmanBlkSrc){
            J3DAnmObjCluster::loadClusterData(&snowmanDeform,snowmanBlsSrc);
            J3DAnmObjCluster::loadClusterAnmData(&snowmanBLK,snowmanBlkSrc);
        }
        if(snowmanDeform&&snowmanBLK){J3DAnmObjCluster::setDeformData(&mModel,snowmanDeform,false);
            cluster.setExModel(&mModel,snowmanDeform);cluster.attach(snowmanBLK);cluster.mFrameCtrl.mAttr=2;}
    }
    void reset() override{resetObject();clrObjFlagHidding();clrObjFlagCheckItemHitting();clrAllCheckKartHitFlag();cluster.resetFrame();}
    void update() override{cluster.update();GeographyObj::update();}
    void calc() override{}
};
static float snowDot(const SnowVec&a,const SnowVec&b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static void normalizeSnow(SnowVec &v,float mag=1.f){
    float q=snowDot(v,v);if(q>32.f*1.1920928955078125e-7f)v.scale(mag/__builtin_sqrtf(q));
}
static void snowImpulse(SnowVec &v,const SnowVec&pos,const SnowVec&origin,float depth){
    SnowVec d;d.sub(pos,origin);normalizeSnow(d);d.scale(70.f*SiUtil::getNormalRange(depth,0.f,30.f));v.add(d);
}
class RetailSnowRock;
class RetailSnowRockSupervisor final:public GeoObjSupervisor {
public:
    JSUList<RetailSnowRock> rocks;
    RetailSnowRockSupervisor(){rocks.initiate();}
    ~RetailSnowRockSupervisor() override;
    void reset() override{}
    void calc() override;
};
static RetailSnowRockSupervisor *snowRockSupervisor;
class RetailSnowRock final:public GeographyObj,public StateObserver {
    JSULink<RetailSnowRock> link;
    CrsGround ground;
    float drag;
    void breakFX(){
        const char *names[]={"mk_icerockCrash_a","mk_icerockCrash_b","mk_icerockCrash_c"};
        if(auto fx=GetJPAMgr())for(auto n:names)if(auto e=fx->createEmt(n,mPos))e->setGlobalScale(mScale);
    }
    void attack(const SnowVec&p,float depth){if(!RCMGetManager()->isRaceModeTA())snowImpulse(mVel,mPos,p,depth);}
    void checkItems(){
        auto i=getColItemObj();if(!tstItemHitting()||!i)return;
        switch(i->getKind()){
        case 7:if(getAllBoundsNum()&&getBounds(0))attack(i->getPos(),getBounds(0)->getBoundDepth());break;
        case 1:{const auto &v=i->getVel();attack(i->getPos(),__builtin_sqrtf(snowDot(v,v)));break;}
        case 8:setState(1);break;
        default:break;}
    }
public:
    explicit RetailSnowRock(const CrsData::SObject&e):GeographyObj(e),link(this),ground(RCMGetManager()->getCourse()){
        setObjFlagSimpleDraw();createSoundMgr();reset();
        if(!snowRockSupervisor)snowRockSupervisor=new RetailSnowRockSupervisor;
        if(snowRockSupervisor)snowRockSupervisor->rocks.append(&link);
    }
    const char *getBmdFileName() override{return "/Objects/SnowRock1.bmd";}
    GeoObjSupervisor *getSupervisor() override{return snowRockSupervisor;}
    void reset() override {
        resetObject();setObjFlagCheckItemHitting();mCheckKartHitFlags=~0u;mReaction.setFlg(8,0);mReaction.setFlg(7,0);_58=19;
        drag=(short)mObjData->mParam1*.001f;if(!drag)drag=.99f;ResetState();
    }
    void createColModel(J3DModelData *m) override {
        float xz=mScale.x>mScale.z?mScale.x:mScale.z,mx=xz>mScale.y?xz:mScale.y;
        if(mx>0)createBoundsCylinder(m,500.f*(xz/mx),950.f*(mScale.y/mx));}
    void doKartColCallBack(int k) override{
        if(mSoundMgr)mSoundMgr->setSe(0x1005b);
        auto ctrl=GetKartCtrl();if(!ctrl)return;
        if(ctrl->GetKartStatus(k)&0x40000){setState(1);return;}
        SnowVec kart,v;ObjUtility::getKartPos(k,&kart);
        if(getAllBoundsNum()&&getBounds(0))attack(kart,getBounds(0)->getBoundDepth());
        ctrl->GetBodyVel(k,&v);normalizeSnow(v);const float q=snowDot(v,mVel);if(q<=.8f)return;
        SnowVec side,along=v;along.scale(-q);side.add(mVel,along);
        if(snowDot(side,side)<=32.f*1.1920928955078125e-7f){SnowVec up(0,1,0);side.cross(v,up);normalizeSnow(side);}
        side.y=0;normalizeSnow(side,30.f);mVel.add(side);
    }
    void rockContact(RetailSnowRock *o) {
        if(!o||!getAllBoundsNum()||!o->getAllBoundsNum())return;
        auto a=getBounds(0);auto b=static_cast<ObjColCylinder*>(o->getBounds(0));
        if(a&&b&&a->IsHitCylinder(mPos,o->mPos,*b))snowImpulse(mVel,mPos,o->mPos,a->getBoundDepth());
    }
    void calc() override{ExecuteState();}
    void InitExec() override {
        switch(getState()){
        case 0:mVel.zero();break;
        case 1:clrAllCheckKartHitFlag();clrObjFlagCheckItemHitting();breakFX();if(mSoundMgr)mSoundMgr->setSe(0x40030);_58=0;break;
        case 2:setObjFlagHidding();break;}
    }
    void MoveExec() override{
        switch(getState()){
        case 0:{
            SnowVec old=mPos;mVel.scale(drag);mVel.y-=.01f;mPos.add(mVel);
            ground.search(mPos,old);float h=ground.getHeight();if(mPos.y<h){mPos.y=h;mVel.y=0;}
            if(int(ground.getAttribute())!=4)setState(1);checkItems();float q=snowDot(mVel,mVel);
            if(q>32.f*1.1920928955078125e-7f&&mSoundMgr)mSoundMgr->setSeWithVelocityV(0x40031,SiUtil::getNormalRange(__builtin_sqrtf(q),0,30),.3f);break;
        }
        case 1:setState(2);break;}
    }
};
RetailSnowRockSupervisor::~RetailSnowRockSupervisor(){snowRockSupervisor=nullptr;}
void RetailSnowRockSupervisor::calc(){
    for(auto a=rocks.getFirst();a;a=a->getNext())
        for(auto b=a->getNext();b;b=b->getNext())a->getObject()->rockContact(b->getObject());
}
}
GeographyObj *ddNewRetailSnowMan(const CrsData::SObject&e){return new RetailSnowMan(e);}
GeographyObj *ddNewRetailSnowRock(const CrsData::SObject&e){return new RetailSnowRock(e);}

#include <stdint.h>
#include <string.h>
#include <math.h>
#include "Shiraiwa/AnmPlayer.h"
#include "JSystem/JMath/JMath.h"
namespace {
namespace hh {
using HV=JGeometry::TVec3f;
static const signed char heyAnmNos[7]={};
static TAnmInfo heyParentAnm[]={{"/Objects/Heyho1.bca",0,0,2,0,0,-1,0}};
struct HCtx { uint32_t r[32],lr;unsigned char cr[8];union {double d;uint64_t u;} f[32];double ps1[32];};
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
static const unsigned char heyAbsentTrans[8]={};
// Static native lift from the supplied PAL function listing (gen_heyho_core.py).
static inline void h800155a8(HCtx *c);
static inline void h80026a1c(HCtx *c);
static inline void h80026ae0(HCtx *c);
static inline void h800a9714(HCtx *c);
static inline void h800a9774(HCtx *c);
static inline void h800a9988(HCtx *c);
static inline void h800aa0a0(HCtx *c);
static inline void h800aa4a0(HCtx *c);
static inline void h800aa504(HCtx *c);
static inline void h800aa594(HCtx *c);
static inline void h800aa5f0(HCtx *c);
static inline void h800aa60c(HCtx *c);
static inline void h800ff554(HCtx *c);
static inline void h8010b9ec(HCtx *c);
static inline void h8010bf54(HCtx *c);
static inline void h8017e848(HCtx *c);
static inline void h8017e874(HCtx *c);
static inline void h8017ea48(HCtx *c);
static inline void h8017eb2c(HCtx *c);
static inline void h8017eb5c(HCtx *c);
static inline void h80180370(HCtx *c);
static inline void h80180378(HCtx *c);
static inline void h801807d4(HCtx *c);
static inline void h801f6fe4(HCtx *c);
static inline void h801f7e6c(HCtx *c);
static inline void h8022581c(HCtx *c);
static inline void h802345b4(HCtx *c);
static inline void h80235de8(HCtx *c);
static inline void h80235e40(HCtx *c);
static inline void h80235e54(HCtx *c);
static inline void h80258b18(HCtx *c);
static inline void h80266f14(HCtx *c);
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
static void h80262a90(HCtx *c);
static void h80262ab4(HCtx *c);
static void h80262ccc(HCtx *c);
static void h80262d30(HCtx *c);
static void h80262e40(HCtx *c);
static void h80262e78(HCtx *c);
static void h80262eb8(HCtx *c);
static void h80262fdc(HCtx *c);
static void h80263268(HCtx *c);
static void h802633b4(HCtx *c);
static void h802634a8(HCtx *c);
static void h802634f0(HCtx *c);
static void h80270f8c(HCtx *c);
static void h80271168(HCtx *c);
static void h802711e8(HCtx *c);
static void h80271294(HCtx *c);
static void h80271388(HCtx *c);
static void h802716b4(HCtx *c);
static void h80271728(HCtx *c);
static void h802717d8(HCtx *c);
static void h80271804(HCtx *c);
static void h80271850(HCtx *c);
static void h8027197c(HCtx *c);
static void h80271ac4(HCtx *c);
static void h80271d14(HCtx *c);
static void h80271f4c(HCtx *c);
static void h80271f58(HCtx *c);
static void h802721b0(HCtx *c);
static void h802721f0(HCtx *c);
static void h80272320(HCtx *c);
static void h8027234c(HCtx *c);
static void h80272448(HCtx *c);
static void h80272494(HCtx *c);
static void h80272498(HCtx *c);
static void h80272704(HCtx *c);
static void h802727a0(HCtx *c);
static void h802728c0(HCtx *c);
static void h8027292c(HCtx *c);
static void h80272944(HCtx *c);
static void h802729a8(HCtx *c);
static void h80272bfc(HCtx *c);
static void h80272c48(HCtx *c);
static void h80272ca4(HCtx *c);
static void h80272cbc(HCtx *c);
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
static void h80262a90(HCtx* c) {
 c->r[4] = 0x1u;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 ST8((c->r[3] + (uint32_t)16), c->r[4]);
 c->r[0] = 0x0u;
 { uint32_t ea = (c->r[3] + (uint32_t)12); STF32(ea, c->f[0].d); }
 ST16((c->r[3] + (uint32_t)8), c->r[0]);
 ST8((c->r[3] + (uint32_t)10), c->r[4]);
 ST8((c->r[3] + (uint32_t)32), c->r[0]);
 return;
}
static void h80262ab4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[5] = 0x80360000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 c->r[0]=0;
 { uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[31] = c->r[4];
 ST32(c->r[3], c->r[0]);
 c->r[3] = 0x24u;
 h800155a8(c);
 c->cr[0] = CMPU(c->r[3], 0x0u);
 if ((CRB(2))) { goto L_80262B28; }
 c->r[5] = 0x80360000u;
 c->r[4] = 0x80360000u;
 c->r[0]=0;
 c->r[6] = 0x0u;
 ST32(c->r[3], c->r[0]);
 c->r[5] = 0x1u;
 c->r[0]=0;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 ST16((c->r[3] + (uint32_t)8), c->r[6]);
 ST8((c->r[3] + (uint32_t)10), c->r[5]);
 ST32((c->r[3] + (uint32_t)4), c->r[31]);
 ST32(c->r[3], c->r[0]);
 { uint32_t ea = (c->r[3] + (uint32_t)20); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)24); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)28); STF32(ea, c->f[0].d); }
 ST8((c->r[3] + (uint32_t)32), c->r[6]);
L_80262B28:
 ST32((c->r[30] + (uint32_t)136), c->r[3]);
 c->r[3] = 0x40u;
 h800155a8(c);
 c->r[0] = c->r[3]; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80262B44; }
 h8024b210(c);
 c->r[0] = c->r[3];
L_80262B44:
 ST32((c->r[30] + (uint32_t)4), c->r[0]);
 c->r[3] = 0x40u;
 h800155a8(c);
 c->r[0] = c->r[3]; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80262B60; }
 h8024b210(c);
 c->r[0] = c->r[3];
L_80262B60:
 ST32((c->r[30] + (uint32_t)8), c->r[0]);
 c->r[3] = 0x60u;
 h800155a8(c);
 c->r[0] = c->r[3]; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80262B84; }
 c->r[4]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[4] + (uint32_t)68));
 h8017ea48(c);
 c->r[0] = c->r[3];
L_80262B84:
 ST32((c->r[30] + (uint32_t)12), c->r[0]);
 c->r[3] = c->r[30];
 { uint32_t ea = c->r[31]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)124); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[30] + (uint32_t)128); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[30] + (uint32_t)132); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80262ccc(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 ST32((c->r[3] + (uint32_t)16), c->r[4]);
 c->r[3] = c->r[31] + (uint32_t)28;
 ST32((c->r[31] + (uint32_t)24), c->r[6]);
 ST32((c->r[31] + (uint32_t)20), c->r[5]);
 h800a9714(c);
 c->r[3] = c->r[31] + (uint32_t)76;
 h800a9714(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 c->r[4] = c->r[31] + (uint32_t)28;
 h8024b230(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)8));
 c->r[4] = c->r[31] + (uint32_t)76;
 h8024b230(c);
 c->r[3] = c->r[31];
 h80262d30(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80262d30(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 ST32((c->r[1] + (uint32_t)44), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3] = LD32((c->r[3] + (uint32_t)136));
 
 
 
 hVirtual<0x80262d54>(c);
 c->r[0] = 0x0u;
 c->r[3] = c->r[31] + (uint32_t)28;
 ST8((c->r[31] + (uint32_t)148), c->r[0]);
 h800a9714(c);
 c->r[3] = c->r[31] + (uint32_t)76;
 h800a9714(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)24));
 c->r[4] = c->r[1] + (uint32_t)8;
 c->f[1].d=0x1.0000000000000p+0; c->ps1[1]=c->f[1].d;
 c->r[5] = 0x79u;
 { uint32_t ea = (c->r[3] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)20); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 c->f[2].u = c->f[1].u;
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->f[3].u = c->f[1].u;
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[5].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)8));
 h8024b6d4(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)8));
 h8024b914(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)24));
 c->r[4] = c->r[1] + (uint32_t)8;
 c->f[1].d=0x1.0000000000000p+0; c->ps1[1]=c->f[1].d;
 c->r[5] = 0x7Au;
 { uint32_t ea = (c->r[3] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 c->f[2].u = c->f[1].u;
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->f[3].u = c->f[1].u;
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[5].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 h8024b6d4(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 h8024b914(c);
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)24), c->r[0]);
 c->f[1].d=0x1.0000080000000p+52;
 { uint32_t ea = (c->r[31] + (uint32_t)144); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)160); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)152); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)164); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)156); STF32(ea, c->f[0].d); }
 c->r[0]=300;
 c->r[0] = c->r[0] ^ 0x80000000u;
 ST32((c->r[1] + (uint32_t)28), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)140); STF32(ea, c->f[0].d); }
 c->r[31] = LD32((c->r[1] + (uint32_t)44));
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
static void h80262e40(HCtx* c) {
 { uint32_t ea = (c->r[3] + (uint32_t)144); STF32(ea, c->f[1].d); }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)152); STF32(ea, c->f[2].d); }
 c->cr[0] = FCMP(c->f[0].d, c->f[4].d);
 { uint32_t ea = (c->r[3] + (uint32_t)156); STF32(ea, c->f[3].d); }
 if ((!CRB(2))) { goto L_80262E5C; }
 { uint32_t ea = (c->r[3] + (uint32_t)152); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
L_80262E5C:
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)160); STF32(ea, c->f[4].d); }
 c->cr[0] = FCMP(c->f[0].d, c->f[5].d);
 if ((!CRB(2))) { goto L_80262E70; }
 { uint32_t ea = (c->r[3] + (uint32_t)156); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
L_80262E70:
 { uint32_t ea = (c->r[3] + (uint32_t)164); STF32(ea, c->f[5].d); }
 return;
}
static void h80262e78(HCtx* c) {
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80262EAC; }
 c->r[4]=300;
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)8), c->r[0]);
 c->r[0] = c->r[4] ^ 0x80000000u;
 c->f[1].d=0x1.0000080000000p+52;
 ST32((c->r[1] + (uint32_t)12), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
L_80262EAC:
 { uint32_t ea = (c->r[3] + (uint32_t)140); STF32(ea, c->f[1].d); }
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80262eb8(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)20); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); }
 c->r[29] = c->r[3];
 c->r[30] = 0xFFFFFFFFu;
 c->r[0] = LD8((c->r[3] + (uint32_t)148));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_80262FC4; }
 h80262fdc(c);
 c->r[3] = c->r[29];
 h80263268(c);
 c->r[3] = c->r[29];
 h802633b4(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80262FC4; }
 c->r[31] = LD32((c->r[29] + (uint32_t)136));
 c->r[0] = LD8((c->r[31] + (uint32_t)32));
 c->r[3] = LD16((c->r[31] + (uint32_t)8));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[3];
 if ((CRB(2))) { goto L_80262F1C; }
 c->r[0] = 0x0u;
 ST8((c->r[31] + (uint32_t)32), c->r[0]);
 goto L_80262FC4;
L_80262F1C:
 c->r[0] = 0x1u;
 ST8((c->r[31] + (uint32_t)16), c->r[0]);
 c->r[4]=hp(RCMGetManager());
 c->r[6] = LD16((c->r[31] + (uint32_t)8));
 c->r[0] = LD8((c->r[31] + (uint32_t)10));
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 c->r[29] = (uint32_t)(int32_t)(int16_t)c->r[6];
 c->r[5] = LD32((c->r[4] + (uint32_t)68));
 c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0];
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 { uint32_t x = c->r[29], y = c->r[0], r = x + y; c->r[29] = r; }
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e848(c);
 c->r[0] = LD16(c->r[3]);
 c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[29];
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((CRB(0))) { goto L_80262FA4; }
 c->r[4]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 c->r[5] = LD32((c->r[4] + (uint32_t)68));
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e848(c);
 c->r[0] = LD16((c->r[3] + (uint32_t)6));
 c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80262F8C; }
 c->r[29] = 0x0u;
 goto L_80262FC0;
L_80262F8C:
 c->r[3] = LD16((c->r[31] + (uint32_t)8));
 c->r[0] = 0xFFFFFFFFu;
 c->r[3] = c->r[3] + (uint32_t)-1;
 ST8((c->r[31] + (uint32_t)10), c->r[0]);
 c->r[29] = (uint32_t)(int32_t)(int16_t)c->r[3];
 goto L_80262FC0;
L_80262FA4:
 c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[29]; SET_CR0(c->r[0]);
 if ((!CRB(0))) { goto L_80262FC0; }
 c->r[3] = LD16((c->r[31] + (uint32_t)8));
 c->r[0] = 0x1u;
 c->r[3] = c->r[3] + (uint32_t)1;
 ST8((c->r[31] + (uint32_t)10), c->r[0]);
 c->r[29] = (uint32_t)(int32_t)(int16_t)c->r[3];
L_80262FC0:
 ST16((c->r[31] + (uint32_t)8), c->r[29]);
L_80262FC4:
 c->r[3] = c->r[30];
 { uint32_t ea = (c->r[1] + (uint32_t)20); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80262fdc(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-112); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)116), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[29].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[28].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 28, 0, 0); }
 ST32((c->r[1] + (uint32_t)44), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 h8024b914(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)8));
 h8024b914(c);
 c->r[5] = LD32((c->r[31] + (uint32_t)24));
 c->r[3] = c->r[31] + (uint32_t)76;
 c->r[4] = c->r[31] + (uint32_t)28;
 h800a9774(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 c->r[0] = LD8((c->r[3] + (uint32_t)40));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_80263168; }
 c->r[5] = LD32((c->r[31] + (uint32_t)136));
 c->r[0] = LD8((c->r[5] + (uint32_t)32));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_8026306C; }
 { uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[5] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); }
 goto L_802630A0;
L_8026306C:
 c->r[4]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[5] + (uint32_t)4));
 c->r[6] = LD32((c->r[4] + (uint32_t)68));
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 c->r[5] = LD16((c->r[5] + (uint32_t)8));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e874(c);
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); }
L_802630A0:
 c->r[4] = LD32((c->r[31] + (uint32_t)16));
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 3, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 4, 0, 0); }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
 { double v0 = (double)(float)(fma(c->f[29].d, c->f[29].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[29], c->ps1[29], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8026314C; }
 c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80263110; }
 c->f[31].u = c->f[4].u;
 goto L_80263134;
L_80263110:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_80263134:
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); }
L_8026314C:
 c->r[3] = LD32((c->r[31] + (uint32_t)4));
 c->r[4] = c->r[1] + (uint32_t)20;
 { uint32_t ea = (c->r[31] + (uint32_t)160); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[5] = 0x7Au;
 { uint32_t ea = (c->r[31] + (uint32_t)152); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[3].d=0x0.0p+0; c->ps1[3]=c->f[3].d;
 h8024b6d4(c);
L_80263168:
 c->r[3] = LD32((c->r[31] + (uint32_t)8));
 c->r[0] = LD8((c->r[3] + (uint32_t)40));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((!CRB(2))) { goto L_80263234; }
 c->r[3] = LD32((c->r[31] + (uint32_t)12));
 c->r[4] = LD32((c->r[31] + (uint32_t)16));
 h8017eb2c(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)12));
 c->r[4] = c->r[1] + (uint32_t)8;
 h80180378(c);
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_80263218; }
 c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_802631DC; }
 c->f[30].u = c->f[4].u;
 goto L_80263200;
L_802631DC:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[30].u = c->f[0].u;
L_80263200:
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
L_80263218:
 c->r[3] = LD32((c->r[31] + (uint32_t)8));
 c->r[4] = c->r[1] + (uint32_t)8;
 { uint32_t ea = (c->r[31] + (uint32_t)164); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[5] = 0x79u;
 { uint32_t ea = (c->r[31] + (uint32_t)156); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[3].d=0x0.0p+0; c->ps1[3]=c->f[3].d;
 h8024b6d4(c);
L_80263234:
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[29].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 28, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); c->f[28].u = LD64(ea); }
 c->r[0] = LD32((c->r[1] + (uint32_t)116));
 c->r[31] = LD32((c->r[1] + (uint32_t)44));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)112;
 return;
}
static void h80263268(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 ST32((c->r[1] + (uint32_t)44), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3] = 0x803D0000u;
 c->r[4] = LD32((c->r[31] + (uint32_t)24));
 { uint32_t ea = (c->r[4] + (uint32_t)24); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)40); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[5].d); }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 { double v0 = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[5], c->ps1[2])); c->f[6].d = v0; c->ps1[6] = v1; }
 { double v0 = (double)(float)(c->f[6].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[6].d = v0; c->ps1[6] = v1; }
 c->cr[0] = FCMP(c->f[6].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_80263318; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[6].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_802632DC; }
 c->f[4].u = c->f[6].u;
 goto L_80263300;
L_802632DC:
 { double v = 1.0 / sqrt(c->f[6].d); c->f[5].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[5].d; c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[5].d * c->f[5].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[5].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[6].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[4].u = c->f[0].u;
L_80263300:
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[4].d), v1 = (double)(float)(c->ps1[1] * c->f[4].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[4].d), v1 = (double)(float)(c->ps1[0] * c->f[4].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); }
L_80263318:
 { uint32_t ea = (c->r[31] + (uint32_t)144); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1; }
 c->r[3] = LD32((c->r[31] + (uint32_t)20));
 { double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = c->r[3]; STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)16));
 c->r[4] = LD32((c->r[31] + (uint32_t)20));
 { uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); }
 c->r[3] = LD32((c->r[31] + (uint32_t)12));
 c->r[4] = LD32((c->r[31] + (uint32_t)16));
 h8017eb2c(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)12));
 c->r[4] = c->r[1] + (uint32_t)8;
 h80180378(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)12));
 h80180370(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)16));
 { uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[1].d); }
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
 c->r[31] = LD32((c->r[1] + (uint32_t)44));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
static void h802633b4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[31] = 0x0u;
 c->r[5] = LD32((c->r[3] + (uint32_t)136));
 c->r[0] = LD8((c->r[5] + (uint32_t)32));
 c->cr[0] = CMPU(c->r[0], 0x0u);
 if ((CRB(2))) { goto L_80263400; }
 { uint32_t ea = (c->r[5] + (uint32_t)20); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[5] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); }
 goto L_80263434;
L_80263400:
 c->r[4]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[5] + (uint32_t)4));
 c->r[6] = LD32((c->r[4] + (uint32_t)68));
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 c->r[5] = LD16((c->r[5] + (uint32_t)8));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e874(c);
 { uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); }
L_80263434:
 c->r[3] = LD32((c->r[30] + (uint32_t)16));
 { uint32_t ea = (c->r[30] + (uint32_t)140); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
 { double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 3, 1, 0); }
 { double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 { double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
 { double v0 = (double)(float)(fma(c->f[31].d, c->f[31].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[31], c->ps1[31], c->ps1[3])); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[1].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_80263488; }
 c->r[31] = 0x1u;
L_80263488:
 c->r[3] = c->r[31];
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
static void h802634a8(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->f[1].d=0x1.0000000000000p+0; c->ps1[1]=c->f[1].d;
 c->r[5] = 0x7Au;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 c->f[2].u = c->f[1].u;
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->f[3].u = c->f[1].u;
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 h8024b6d4(c);
 c->r[3] = c->r[31];
 h80262fdc(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h802634f0(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->f[1].d=0x1.0000000000000p+0; c->ps1[1]=c->f[1].d;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 c->f[2].u = c->f[1].u;
 { uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[31] = c->r[5];
 c->f[3].u = c->f[1].u;
 c->r[5] = 0x79u;
 c->r[3] = LD32((c->r[3] + (uint32_t)8));
 h8024b6d4(c);
 c->f[1].d=0x1.0000000000000p+0; c->ps1[1]=c->f[1].d;
 c->r[4] = c->r[31];
 c->r[3] = LD32((c->r[30] + (uint32_t)4));
 c->r[5] = 0x7Au;
 c->f[2].u = c->f[1].u;
 c->f[3].u = c->f[1].u;
 h8024b6d4(c);
 c->r[3] = c->r[30];
 h80262fdc(c);
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80270f8c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 ST32((c->r[1] + (uint32_t)44), c->r[31]);
 c->r[31] = c->r[3];
 h801f6fe4(c);
 c->r[3] = c->r[31] + (uint32_t)332;
 h80235e40(c);
 c->r[0] = LD32((c->r[31] + (uint32_t)236));
 c->r[3] = 0x80360000u;
 c->r[5]=hp(heyParentAnm);
 c->r[4] = 0xFFFFFFFFu;
 c->r[3] = c->r[0] | 0x2u;
 c->r[0] = 0x4u;
 ST32((c->r[31] + (uint32_t)236), c->r[3]);
 c->r[3] = c->r[31] + (uint32_t)416;
 c->r[6] = 0x1u;
 ST32((c->r[31] + (uint32_t)240), c->r[4]);
 ST32((c->r[31] + (uint32_t)88), c->r[0]);
 c->r[4] = LD32((c->r[31] + (uint32_t)288));
 h80258b18(c);
 c->r[3] = LDS16((c->r[31] + (uint32_t)398));
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)8), c->r[0]);
 c->r[0] = 0x0u;
 c->r[3] = c->r[3] ^ 0x80000000u;
 c->f[3].d=0x1.0000080000000p+52;
 ST32((c->r[1] + (uint32_t)12), c->r[3]);
 c->r[3] = c->r[31] + (uint32_t)520;
 c->f[1].d=0x1.0000000000000p+0; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[2].u = LD64(ea); }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)408); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)404); STF32(ea, c->f[1].d); }
 ST8((c->r[31] + (uint32_t)397), c->r[0]);
 { uint32_t ea = (c->r[31] + (uint32_t)576); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)568); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)572); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)588); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)592); STF32(ea, c->f[0].d); }
 h800a9714(c);
 { uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[6] = c->r[31] + (uint32_t)472;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->r[4] = c->r[31] + (uint32_t)448;
 { uint32_t ea = (c->r[31] + (uint32_t)448); STF32(ea, c->f[1].d); }
 c->r[5] = c->r[31] + (uint32_t)76;
 { uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)452); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)456); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)16); psq_load(c, ea, 6, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)24); psq_load(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)32); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)40); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)48); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = c->r[6]; psq_store(c, ea, 6, 0, 0); }
 { uint32_t ea = (c->r[6] + (uint32_t)8); psq_store(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[6] + (uint32_t)16); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[6] + (uint32_t)24); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[6] + (uint32_t)32); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[6] + (uint32_t)40); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)468); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)464); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)460); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)584); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)440));
 h80262ccc(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)440));
 h80262d30(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)232));
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)16), c->r[0]);
 c->r[0] = LDS16((c->r[3] + (uint32_t)48));
 c->f[2].d=0x1.0000080000000p+52;
 c->r[0] = c->r[0] ^ 0x80000000u;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[1].u = LD64(ea); }
 { double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 if ((!CRB(2))) { goto L_802710E0; }
 c->f[1].d=0x1.8000000000000p+3; c->ps1[1]=c->f[1].d;
L_802710E0:
 { uint32_t ea = (c->r[31] + (uint32_t)580); STF32(ea, c->f[1].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)232));
 c->r[0] = LDS16((c->r[3] + (uint32_t)52));
 c->r[0] = c->r[0] & 0xFFFFu;
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((CRB(0))) { goto L_802710FC; }
 c->r[0] = 0x0u;
L_802710FC:
 c->r[3] = c->r[0] & 0xFFFFu;
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)28), c->r[3]);
 c->f[2].d=0x1.0000000000000p+52;
 ST32((c->r[1] + (uint32_t)24), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)408); STF32(ea, c->f[0].d); }
 c->r[4] = LD32((c->r[31] + (uint32_t)444));
 c->cr[0] = CMPU(c->r[4], 0x0u);
 if ((CRB(2))) { goto L_8027113C; }
 ST32((c->r[1] + (uint32_t)28), c->r[3]);
 ST32((c->r[1] + (uint32_t)24), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)24); c->f[0].u = LD64(ea); }
 { double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[4] + (uint32_t)368); STF32(ea, c->f[0].d); }
L_8027113C:
 c->r[3] = LD32((c->r[31] + (uint32_t)440));
 c->f[2].d=0x1.99999a0000000p-3; c->ps1[2]=c->f[2].d;
 c->f[3].d=0x1.eb851e0000000p-5; c->ps1[3]=c->f[3].d;
 c->f[4].d=0x1.0624de0000000p-10; c->ps1[4]=c->f[4].d;
 c->f[5].d=0x1.47ae140000000p-7; c->ps1[5]=c->f[5].d;
 h80262e40(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
 c->r[31] = LD32((c->r[1] + (uint32_t)44));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
static void h80271168(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3] = LD32((c->r[3] + (uint32_t)440));
 h80262eb8(c);
 c->r[4] = c->r[3];
 c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[4];
 c->cr[0] = CMPS((int32_t)c->r[0], -1);
 if ((CRB(2))) { goto L_802711A0; }
 c->r[3] = c->r[31];
 c->r[4] = c->r[4] & 0xFFFFu;
 h80271388(c);
L_802711A0:
 c->r[3] = c->r[31];
 h80271294(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802711BC; }
 c->r[3] = c->r[31];
 c->r[4] = 0x2u;
 h802716b4(c);
L_802711BC:
 c->r[3] = c->r[31] + (uint32_t)332;
 h80235de8(c);
 c->r[3] = c->r[31];
 h801f7e6c(c);
 c->r[3] = c->r[31];
 h802711e8(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h802711e8(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->f[1].d=0x1.0400000000000p+6; c->ps1[1]=c->f[1].d;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[3] = LD32((c->r[3] + (uint32_t)420));
 c->r[4] = LD32((c->r[3] + (uint32_t)4)); if(!c->r[4]) return;
 c->r[3] = LD8((c->r[4] + (uint32_t)6));
 c->r[0] = LD32((c->r[4] + (uint32_t)24));
 c->r[3] = (uint32_t)((int32_t)c->r[3] * 44);
 c->r[31] = c->r[3] + (uint32_t)8;
 { uint32_t x = c->r[0], y = c->r[31], r = x + y; c->r[31] = r; }
 { uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 h80266f14(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8027124C; }
 c->r[3] = LD32((c->r[30] + (uint32_t)324));
 c->r[4] = 0x40000u;
 c->r[4] = c->r[4] + (uint32_t)75;
 
 
 
 hVirtual<0x80271248>(c);
L_8027124C:
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 h80266f14(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80271280; }
 c->r[3] = LD32((c->r[30] + (uint32_t)324));
 c->r[4] = 0x40000u;
 c->r[4] = c->r[4] + (uint32_t)74;
 
 
 
 hVirtual<0x8027127c>(c);
L_80271280:
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80271294(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = 0x0u;
 c->r[0] = LD32((c->r[3] + (uint32_t)236));
 c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_8027134C; }
 c->r[4] = LD32((c->r[3] + (uint32_t)276));
 c->r[0] = LD32((c->r[4] + (uint32_t)124));
 c->cr[0] = CMPS((int32_t)c->r[0], 2);
 if ((CRB(2))) { goto L_80271320; }
 if ((!CRB(0))) { goto L_802712D8; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_80271320; }
 if ((!CRB(0))) { goto L_802712F0; }
 goto L_8027134C;
L_802712D8:
 c->cr[0] = CMPS((int32_t)c->r[0], 9);
 if ((CRB(2))) { goto L_80271320; }
 if ((!CRB(0))) { goto L_8027134C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 7);
 if ((!CRB(0))) { goto L_802712F0; }
 goto L_8027134C;
L_802712F0:
 c->f[0].d=0x1.4000000000000p+5; c->ps1[0]=c->f[0].d;
 c->r[31] = 0x1u;
 { uint32_t ea = (c->r[3] + (uint32_t)588); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.1800000000000p+6; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)592); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)460); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)464); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)468); STF32(ea, c->f[0].d); }
 goto L_8027134C;
L_80271320:
 c->f[0].d=0x1.9000000000000p+6; c->ps1[0]=c->f[0].d;
 c->r[31] = 0x1u;
 { uint32_t ea = (c->r[3] + (uint32_t)588); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.e000000000000p+4; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)592); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)460); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)464); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)468); STF32(ea, c->f[0].d); }
L_8027134C:
 c->r[0] = c->r[31] & 0xFFu; SET_CR0(c->r[0]);
 if ((!CRB(2))) { goto L_80271370; }
 c->r[3] = LD32((c->r[3] + (uint32_t)444));
 c->cr[0] = CMPU(c->r[3], 0x0u);
 if ((CRB(2))) { goto L_80271370; }
 h802727a0(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80271370; }
 c->r[31] = 0x1u;
L_80271370:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[3] = c->r[31];
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80271388(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[5]=hp(RCMGetManager());
 c->r[3] = LD32((c->r[3] + (uint32_t)232));
 c->r[6] = LD32((c->r[5] + (uint32_t)68));
 c->r[5] = c->r[4];
 c->r[4] = LD16((c->r[3] + (uint32_t)38));
 c->r[3]=hp(RCMGetManager()->getCourse()->getCrsData());
 h8017e874(c);
 c->r[0] = LD32((c->r[3] + (uint32_t)12));
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((CRB(2))) { goto L_802713D0; }
 c->r[3] = c->r[31] + (uint32_t)332;
 c->r[4] = 0x1u;
 h80235e54(c);
L_802713D0:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h802716b4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); }
 c->r[30] = c->r[3];
 c->r[31] = c->r[4];
 c->r[4] = c->r[4] & 0xFFFFu;
 c->r[3] = c->r[30] + (uint32_t)332;
 h80235e54(c);
 c->r[3] = LD32((c->r[30] + (uint32_t)420));
 c->r[0] = c->r[31] & 0xFFFFu;
 c->r[4]=hp(heyAnmNos);
 c->r[3] = LD32((c->r[3] + (uint32_t)4)); if(!c->r[3]) c->r[3]=hp(heyAbsentTrans);
 c->r[4] = LD8((c->r[4] + c->r[0]));
 c->r[0] = LD8((c->r[3] + (uint32_t)6));
 c->r[3] = (uint32_t)(int32_t)(int8_t)c->r[4];
 c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
 if ((CRB(2))) { goto L_80271714; }
 ST8((c->r[30] + (uint32_t)433), c->r[4]);
 c->r[0] = 0x1u;
 ST8((c->r[30] + (uint32_t)432), c->r[0]);
 c->r[0] = LD16((c->r[30] + (uint32_t)430));
 c->r[0] = c->r[0] | 0x1u;
 ST16((c->r[30] + (uint32_t)430), c->r[0]);
L_80271714:
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80271728(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[6] = 0x40000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 c->r[0] = ROTL(c->r[4], 2) & 0xFFFFFFFCu;
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[5]=hp(GetKartCtrl());
 { uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[7] = r; }
 c->r[5] = 0x0u;
 c->r[7] = LD32((c->r[7] + (uint32_t)160));
 c->r[0] = LD32((c->r[7] + (uint32_t)1396));
 c->r[3] = LD32((c->r[7] + (uint32_t)1392));
 c->r[0] = c->r[0] & c->r[5];
 c->r[3] = c->r[3] & c->r[6];
 c->r[3] = c->r[3] ^ c->r[5];
 c->r[0] = c->r[0] ^ c->r[5];
 c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802717C4; }
 c->r[3] = c->r[4];
 c->r[4] = c->r[31] + (uint32_t)460;
 h8022581c(c);
 c->r[3] = c->r[31] + (uint32_t)332;
 c->r[4] = 0x2u;
 h80235e54(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)420));
 c->r[4]=hp(heyAnmNos);
 c->r[5] = LD8((c->r[4] + (uint32_t)2));
 c->r[3] = LD32((c->r[3] + (uint32_t)4)); if(!c->r[3]) c->r[3]=hp(heyAbsentTrans);
 c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
 c->r[0] = LD8((c->r[3] + (uint32_t)6));
 c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
 if ((CRB(2))) { goto L_802717C4; }
 ST8((c->r[31] + (uint32_t)433), c->r[5]);
 c->r[0] = 0x1u;
 ST8((c->r[31] + (uint32_t)432), c->r[0]);
 c->r[0] = LD16((c->r[31] + (uint32_t)430));
 c->r[0] = c->r[0] | 0x1u;
 ST16((c->r[31] + (uint32_t)430), c->r[0]);
L_802717C4:
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h802717d8(HCtx* c) {
 c->r[4] = LD32((c->r[3] + (uint32_t)440));
 c->r[0] = 0x1u;
 ST8((c->r[4] + (uint32_t)148), c->r[0]);
 c->r[3] = LD32((c->r[3] + (uint32_t)288));
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 c->cr[0] = CMPU(c->r[3], 0x0u);
 if ((CRB(2))) return;
 c->r[0] = LD8((c->r[3] + (uint32_t)4));
 c->r[0] = c->r[0] & 0xFEu;
 ST8((c->r[3] + (uint32_t)4), c->r[0]);
 return;
}
static void h80271804(HCtx* c) {
 { uint32_t ea = (c->r[3] + (uint32_t)448); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)452); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)456); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)472); psq_load(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)480); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)488); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)496); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)504); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)512); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)16); psq_store(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)24); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)32); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)40); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)48); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)56); psq_store(c, ea, 0, 0, 0); }
 return;
}
static void h80271850(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)52), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 30, 0, 0); }
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->r[31] = c->r[3];
 c->r[3] = c->r[31] + (uint32_t)520;
 { uint32_t ea = (c->r[31] + (uint32_t)568); STF32(ea, c->f[0].d); }
 c->f[0].d=0x1.e000000000000p+4; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[31] + (uint32_t)572); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)472); psq_load(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)480); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)488); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)496); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)504); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)512); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)16); psq_store(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)24); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)32); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)40); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)48); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)56); psq_store(c, ea, 0, 0, 0); }
 h800a9714(c);
 c->f[30].d=0x1.6666660000000p-1; c->ps1[30]=c->f[30].d;
 c->f[1].u = c->f[30].u;
 h8010bf54(c);
 { double v = (double)(float)c->f[1].d; c->f[31].d = v; c->ps1[31] = v; }
 c->f[1].u = c->f[30].u;
 h8010b9ec(c);
 c->f[2].d=0x1.0000000000000p+0; c->ps1[2]=c->f[2].d;
 { double v = (double)(float)c->f[1].d; c->f[3].d = v; c->ps1[3] = v; }
 c->f[1].u = c->f[31].u ^ 0x8000000000000000ull;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[31] + (uint32_t)540); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)520); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)528); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)552); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)560); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)556); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)544); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)536); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)524); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)288));
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 c->cr[0] = CMPU(c->r[3], 0x0u);
 if ((CRB(2))) { goto L_80271924; }
 c->r[0] = LD8((c->r[3] + (uint32_t)4));
 c->r[0] = c->r[0] | 0x1u;
 ST8((c->r[3] + (uint32_t)4), c->r[0]);
L_80271924:
 c->r[3] = LD32((c->r[31] + (uint32_t)444));
 c->cr[0] = CMPU(c->r[3], 0x0u);
 if ((CRB(2))) { goto L_8027193C; }
 c->r[3] = c->r[3] + (uint32_t)332;
 c->r[4] = 0x1u;
 h80235e54(c);
L_8027193C:
 c->r[3] = LD32((c->r[31] + (uint32_t)324));
 c->r[4] = 0x40000u;
 c->r[4] = c->r[4] + (uint32_t)76;
 
 
 
 hVirtual<0x80271954>(c);
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[30].u = LD64(ea); }
 c->r[0] = LD32((c->r[1] + (uint32_t)52));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)48;
 return;
}
static void h8027197c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->f[1].d=0x1.0000000000000p+0; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[3] + (uint32_t)572); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)572); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)568); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)572); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)568); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)568); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(0))) { goto L_80271A80; }
 { uint32_t ea = (c->r[31] + (uint32_t)568); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)16); psq_load(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)24); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)32); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)40); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)48); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)56); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)472); psq_store(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)480); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)488); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)496); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)504); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)512); psq_store(c, ea, 0, 0, 0); }
 c->r[3] = LD32((c->r[31] + (uint32_t)288));
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 c->cr[0] = CMPU(c->r[3], 0x0u);
 if ((CRB(2))) { goto L_80271A10; }
 c->r[0] = LD8((c->r[3] + (uint32_t)4));
 c->r[0] = c->r[0] & 0xFEu;
 ST8((c->r[3] + (uint32_t)4), c->r[0]);
L_80271A10:
 c->f[1].d=0x1.0000000000000p-1; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[31] + (uint32_t)580); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->r[3] = LD32((c->r[31] + (uint32_t)440));
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)144); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)444));
 c->cr[0] = CMPU(c->r[3], 0x0u);
 if ((CRB(2))) { goto L_80271A3C; }
 c->r[3] = c->r[3] + (uint32_t)332;
 c->r[4] = 0x2u;
 h80235e54(c);
L_80271A3C:
 c->r[3] = c->r[31] + (uint32_t)332;
 c->r[4] = 0x4u;
 h80235e54(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)420));
 c->r[4]=hp(heyAnmNos);
 c->r[5] = LD8((c->r[4] + (uint32_t)4));
 c->r[3] = LD32((c->r[3] + (uint32_t)4)); if(!c->r[3]) c->r[3]=hp(heyAbsentTrans);
 c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
 c->r[0] = LD8((c->r[3] + (uint32_t)6));
 c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
 if ((CRB(2))) { goto L_80271A80; }
 ST8((c->r[31] + (uint32_t)433), c->r[5]);
 c->r[0] = 0x1u;
 ST8((c->r[31] + (uint32_t)432), c->r[0]);
 c->r[0] = LD16((c->r[31] + (uint32_t)430));
 c->r[0] = c->r[0] | 0x1u;
 ST16((c->r[31] + (uint32_t)430), c->r[0]);
L_80271A80:
 { uint32_t ea = (c->r[31] + (uint32_t)452); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->r[3] = c->r[31] + (uint32_t)16;
 { uint32_t ea = (c->r[31] + (uint32_t)568); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[5] = c->r[3];
 { uint32_t ea = (c->r[31] + (uint32_t)456); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 c->r[4] = c->r[31] + (uint32_t)520;
 { uint32_t ea = (c->r[31] + (uint32_t)448); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)12); STF32(ea, c->f[3].d); }
 h800a9774(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h80271ac4(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)68), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 30, 0, 0); }
 ST32((c->r[1] + (uint32_t)28), c->r[31]);
 c->r[31] = c->r[3];
 c->r[0] = 0x0u;
 c->r[4] = LD32((c->r[31] + (uint32_t)440));
 c->r[3] = 0x803D0000u;
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 ST8((c->r[4] + (uint32_t)148), c->r[0]);
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 2, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)468); psq_load(c, ea, 0, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 4, 0, 0); }
 { double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)460); psq_load(c, ea, 3, 0, 0); }
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(c->f[4].d - c->f[3].d), v1 = (double)(float)(c->ps1[4] - c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 2, 1, 0); }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 3, 0, 0); }
 { double v0 = (double)(float)(fma(c->f[7].d, c->f[7].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[7], c->ps1[7], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_80271B94; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80271B58; }
 c->f[5].u = c->f[4].u;
 goto L_80271B7C;
L_80271B58:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[5].u = c->f[0].u;
L_80271B7C:
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[5].d), v1 = (double)(float)(c->ps1[1] * c->f[5].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[5].d), v1 = (double)(float)(c->ps1[0] * c->f[5].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
L_80271B94:
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 4, 0, 0); }
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[4].d = v0; c->ps1[4] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)588); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(fma(c->f[8].d, c->f[8].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[8], c->ps1[8], c->ps1[4])); c->f[5].d = v0; c->ps1[5] = v1; }
 { double v0 = (double)(float)(c->f[5].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[5].d = v0; c->ps1[5] = v1; }
 c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_80271C1C; }
 c->cr[0] = FCMP(c->f[5].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80271BE0; }
 goto L_80271C00;
L_80271BE0:
 { double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[5].d = v; c->ps1[5] = v; }
L_80271C00:
 { double v = (double)(float)(c->f[5].d * c->f[3].d); c->f[6].d = v; c->ps1[6] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[6].d), v1 = (double)(float)(c->ps1[1] * c->f[6].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[6].d), v1 = (double)(float)(c->ps1[0] * c->f[6].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
L_80271C1C:
 { uint32_t ea = (c->r[31] + (uint32_t)592); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->r[3] = c->r[31] + (uint32_t)520;
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)76); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)80); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)84); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)472); psq_load(c, ea, 6, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)480); psq_load(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)488); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)496); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)504); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)512); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)16); psq_store(c, ea, 6, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)24); psq_store(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)32); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)40); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)48); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)56); psq_store(c, ea, 0, 0, 0); }
 h800a9714(c);
 c->f[30].d=0x1.3333340000000p-2; c->ps1[30]=c->f[30].d;
 c->f[1].u = c->f[30].u;
 h8010bf54(c);
 { double v = (double)(float)c->f[1].d; c->f[31].d = v; c->ps1[31] = v; }
 c->f[1].u = c->f[30].u;
 h8010b9ec(c);
 c->f[2].d=0x1.0000000000000p+0; c->ps1[2]=c->f[2].d;
 { double v = (double)(float)c->f[1].d; c->f[3].d = v; c->ps1[3] = v; }
 c->f[1].u = c->f[31].u ^ 0x8000000000000000ull;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[31] + (uint32_t)540); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)520); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)528); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)552); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)560); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)556); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)544); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)536); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)524); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[31] + (uint32_t)288));
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 c->cr[0] = CMPU(c->r[3], 0x0u);
 if ((CRB(2))) { goto L_80271CD8; }
 c->r[0] = LD8((c->r[3] + (uint32_t)4));
 c->r[0] = c->r[0] | 0x1u;
 ST8((c->r[3] + (uint32_t)4), c->r[0]);
L_80271CD8:
 c->r[3] = LD32((c->r[31] + (uint32_t)444));
 c->cr[0] = CMPU(c->r[3], 0x0u);
 if ((CRB(2))) { goto L_80271CF0; }
 c->r[3] = c->r[3] + (uint32_t)332;
 c->r[4] = 0x1u;
 h80235e54(c);
L_80271CF0:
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
static void h80271d14(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-160); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)164), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 31, 0, 0); }
 ST32((c->r[1] + (uint32_t)140), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3] = c->r[31] + (uint32_t)16;
 c->r[5] = c->r[3];
 c->r[4] = c->r[31] + (uint32_t)520;
 h800a9774(c);
 c->f[31].d=0x1.ff7cee0000000p-1; c->ps1[31]=c->f[31].d;
 c->r[3] = c->r[1] + (uint32_t)32;
 { uint32_t ea = (c->r[31] + (uint32_t)76); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)84); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)76); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)84); psq_store(c, ea, 0, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)80); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[0].d=0x1.0000000000000p+2; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)80); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)76); psq_load(c, ea, 0, 0, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)84); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_store(c, ea, 0, 1, 0); }
 c->r[4]=hp(RCMGetManager());
 c->r[4] = LD32((c->r[4] + (uint32_t)68));
 h8017ea48(c);
 c->r[3] = c->r[1] + (uint32_t)32;
 c->r[4] = c->r[31] + (uint32_t)4;
 c->r[5] = c->r[1] + (uint32_t)20;
 h8017eb5c(c);
 c->r[3] = c->r[1] + (uint32_t)32;
 c->r[4] = c->r[1] + (uint32_t)8;
 c->r[5] = 0x0u;
 h801807d4(c);
 c->f[0].d=-0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(1))) { goto L_80271DE4; }
 c->r[4] = c->r[31] + (uint32_t)4;
 c->r[3] = c->r[1] + (uint32_t)8;
 c->r[5] = c->r[4];
 h80026a1c(c);
L_80271DE4:
 c->r[3] = c->r[1] + (uint32_t)32;
 h80180370(c);
 c->f[31].u = c->f[1].u;
 { uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[31].d);
 if ((!CRB(0))) { goto L_80271F30; }
 c->r[3] = c->r[1] + (uint32_t)32;
 c->r[4] = c->r[1] + (uint32_t)20;
 h8017eb2c(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)108));
 c->cr[0] = CMPS((int32_t)c->r[0], 14);
 if ((!CRB(0))) { goto L_80271E2C; }
 c->cr[0] = CMPS((int32_t)c->r[0], 10);
 if ((CRB(2))) { goto L_80271E40; }
 if ((!CRB(0))) { goto L_80271E88; }
 c->cr[0] = CMPS((int32_t)c->r[0], 5);
 if ((CRB(2))) { goto L_80271E40; }
 goto L_80271E88;
L_80271E2C:
 c->cr[0] = CMPS((int32_t)c->r[0], 255);
 if ((CRB(2))) { goto L_80271E40; }
 if ((!CRB(0))) { goto L_80271E88; }
 c->cr[0] = CMPS((int32_t)c->r[0], 16);
 if ((!CRB(0))) { goto L_80271E88; }
L_80271E40:
 c->r[3] = c->r[31] + (uint32_t)332;
 c->r[4] = 0x6u;
 h80235e54(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)420));
 c->r[4]=hp(heyAnmNos);
 c->r[5] = LD8((c->r[4] + (uint32_t)6));
 c->r[3] = LD32((c->r[3] + (uint32_t)4)); if(!c->r[3]) c->r[3]=hp(heyAbsentTrans);
 c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
 c->r[0] = LD8((c->r[3] + (uint32_t)6));
 c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
 if ((CRB(2))) { goto L_80271F30; }
 ST8((c->r[31] + (uint32_t)433), c->r[5]);
 c->r[0] = 0x1u;
 ST8((c->r[31] + (uint32_t)432), c->r[0]);
 c->r[0] = LD16((c->r[31] + (uint32_t)430));
 c->r[0] = c->r[0] | 0x1u;
 ST16((c->r[31] + (uint32_t)430), c->r[0]);
 goto L_80271F30;
L_80271E88:
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[31].d); }
 c->r[3] = c->r[31] + (uint32_t)332;
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->r[4] = 0x3u;
 { uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)448); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)452); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)456); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)16); psq_load(c, ea, 6, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)24); psq_load(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)32); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)40); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)48); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)472); psq_store(c, ea, 6, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)480); psq_store(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)488); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)496); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)504); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)512); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)84); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)80); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)76); STF32(ea, c->f[0].d); }
 c->r[5] = LD32((c->r[31] + (uint32_t)440));
 { uint32_t ea = (c->r[5] + (uint32_t)144); STF32(ea, c->f[0].d); }
 h80235e54(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)420));
 c->r[4]=hp(heyAnmNos);
 c->r[5] = LD8((c->r[4] + (uint32_t)3));
 c->r[3] = LD32((c->r[3] + (uint32_t)4)); if(!c->r[3]) c->r[3]=hp(heyAbsentTrans);
 c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
 c->r[0] = LD8((c->r[3] + (uint32_t)6));
 c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
 if ((CRB(2))) { goto L_80271F30; }
 ST8((c->r[31] + (uint32_t)433), c->r[5]);
 c->r[0] = 0x1u;
 ST8((c->r[31] + (uint32_t)432), c->r[0]);
 c->r[0] = LD16((c->r[31] + (uint32_t)430));
 c->r[0] = c->r[0] | 0x1u;
 ST16((c->r[31] + (uint32_t)430), c->r[0]);
L_80271F30:
 { uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 31, 0, 0); }
 c->r[0] = LD32((c->r[1] + (uint32_t)164));
 { uint32_t ea = (c->r[1] + (uint32_t)144); c->f[31].u = LD64(ea); }
 c->r[31] = LD32((c->r[1] + (uint32_t)140));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)160;
 return;
}
static void h80271f4c(HCtx* c) {
 c->f[0].d=0x1.3333340000000p-2; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)584); STF32(ea, c->f[0].d); }
 return;
}
static void h80271f58(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->f[3].d=0x0.0p+0; c->ps1[3]=c->f[3].d;
 ST32((c->r[1] + (uint32_t)100), c->r[0]);
 ST32((c->r[1] + (uint32_t)92), c->r[31]);
 c->r[31] = c->r[3];
 c->f[0].d=0x1.47ae140000000p-8; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)584); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)584); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)584); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[0].d, c->f[3].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80272174; }
 { uint32_t ea = (c->r[31] + (uint32_t)584); STF32(ea, c->f[3].d); }
 c->r[3] = 0x803D0000u;
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[31] + (uint32_t)56); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)40); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[7].d); }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[6].d); }
 { double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(fma(c->f[6].d, c->f[6].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[6], c->ps1[6], c->ps1[1])); c->f[6].d = v0; c->ps1[6] = v1; }
 { double v0 = (double)(float)(c->f[6].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[6].d = v0; c->ps1[6] = v1; }
 c->cr[0] = FCMP(c->f[6].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_8027202C; }
 c->cr[0] = FCMP(c->f[6].d, c->f[3].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80271FF0; }
 c->f[4].u = c->f[6].u;
 goto L_80272014;
L_80271FF0:
 { double v = 1.0 / sqrt(c->f[6].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[6].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[4].u = c->f[0].u;
L_80272014:
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[4].d), v1 = (double)(float)(c->ps1[1] * c->f[4].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[4].d), v1 = (double)(float)(c->ps1[0] * c->f[4].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); }
L_8027202C:
 { uint32_t ea = (c->r[31] + (uint32_t)52); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[31] + (uint32_t)36); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 c->f[2].d=0x0.0p+0; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[4].d); }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[3].d); }
 { double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(fma(c->f[3].d, c->f[3].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[3], c->ps1[3], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802720C8; }
 c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_8027208C; }
 c->f[5].u = c->f[4].u;
 goto L_802720B0;
L_8027208C:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[5].u = c->f[0].u;
L_802720B0:
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[5].d), v1 = (double)(float)(c->ps1[1] * c->f[5].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[5].d), v1 = (double)(float)(c->ps1[0] * c->f[5].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
L_802720C8:
 { uint32_t ea = (c->r[31] + (uint32_t)16); psq_load(c, ea, 5, 0, 0); }
 c->r[0] = 0x1u;
 { uint32_t ea = (c->r[31] + (uint32_t)24); psq_load(c, ea, 4, 0, 0); }
 c->r[4] = c->r[1] + (uint32_t)8;
 { uint32_t ea = (c->r[31] + (uint32_t)32); psq_load(c, ea, 3, 0, 0); }
 c->r[5] = c->r[1] + (uint32_t)20;
 { uint32_t ea = (c->r[31] + (uint32_t)40); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)48); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)56); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)472); psq_store(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)480); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)488); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)496); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)504); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)512); psq_store(c, ea, 0, 0, 0); }
 c->r[3] = LD32((c->r[31] + (uint32_t)440));
 ST8((c->r[3] + (uint32_t)148), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)440));
 h802634f0(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)444));
 c->cr[0] = CMPU(c->r[3], 0x0u);
 if ((CRB(2))) { goto L_8027212C; }
 c->r[3] = c->r[3] + (uint32_t)332;
 c->r[4] = 0x2u;
 h80235e54(c);
L_8027212C:
 c->r[3] = c->r[31] + (uint32_t)332;
 c->r[4] = 0x5u;
 h80235e54(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)420));
 c->r[4]=hp(heyAnmNos);
 c->r[5] = LD8((c->r[4] + (uint32_t)5));
 c->r[3] = LD32((c->r[3] + (uint32_t)4)); if(!c->r[3]) c->r[3]=hp(heyAbsentTrans);
 c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
 c->r[0] = LD8((c->r[3] + (uint32_t)6));
 c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
 if ((CRB(2))) { goto L_8027219C; }
 ST8((c->r[31] + (uint32_t)433), c->r[5]);
 c->r[0] = 0x1u;
 ST8((c->r[31] + (uint32_t)432), c->r[0]);
 c->r[0] = LD16((c->r[31] + (uint32_t)430));
 c->r[0] = c->r[0] | 0x1u;
 ST16((c->r[31] + (uint32_t)430), c->r[0]);
 goto L_8027219C;
L_80272174:
 c->r[3] = c->r[1] + (uint32_t)32;
 h800a9714(c);
 { uint32_t ea = (c->r[31] + (uint32_t)584); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[3] = c->r[1] + (uint32_t)32;
 c->r[4] = 0x79u;
 h800a9988(c);
 c->r[3] = c->r[31] + (uint32_t)16;
 c->r[4] = c->r[1] + (uint32_t)32;
 c->r[5] = c->r[3];
 h800a9774(c);
L_8027219C:
 c->r[0] = LD32((c->r[1] + (uint32_t)100));
 c->r[31] = LD32((c->r[1] + (uint32_t)92));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)96;
 return;
}
static void h802721b0(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->r[4] = 0x40000u;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 c->r[4] = c->r[4] + (uint32_t)90;
 c->f[0].d=-0x1.99999a0000000p-5; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)576); STF32(ea, c->f[0].d); }
 c->r[3] = LD32((c->r[3] + (uint32_t)324));
 
 
 
 hVirtual<0x802721dc>(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h802721f0(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 31, 0, 0); }
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->f[1].d=0x1.47ae140000000p-7; c->ps1[1]=c->f[1].d;
 { uint32_t ea = (c->r[3] + (uint32_t)576); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)576); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)68); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)576); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)68); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)68); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 if ((!CRB(1))) { goto L_80272240; }
 { uint32_t ea = (c->r[31] + (uint32_t)68); STF32(ea, c->f[0].d); }
L_80272240:
 c->r[3] = LD32((c->r[31] + (uint32_t)440));
 c->f[0].d=0x1.99999a0000000p-5; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)144); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)580); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[31].d + c->f[0].d); c->f[31].d = v; c->ps1[31] = v; }
 c->cr[0] = FCMP(c->f[31].d, c->f[2].d);
 if ((!CRB(1))) { goto L_802722B4; }
 { uint32_t ea = (c->r[31] + (uint32_t)68); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[31].u = c->f[2].u;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_802722B4; }
 c->r[3] = c->r[31] + (uint32_t)332;
 c->r[4] = 0x0u;
 h80235e54(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)420));
 c->r[5]=0;
 c->r[3] = LD32((c->r[3] + (uint32_t)4)); if(!c->r[3]) c->r[3]=hp(heyAbsentTrans);
 c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
 c->r[0] = LD8((c->r[3] + (uint32_t)6));
 c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
 if ((CRB(2))) { goto L_802722B4; }
 ST8((c->r[31] + (uint32_t)433), c->r[5]);
 c->r[0] = 0x1u;
 ST8((c->r[31] + (uint32_t)432), c->r[0]);
 c->r[0] = LD16((c->r[31] + (uint32_t)430));
 c->r[0] = c->r[0] | 0x1u;
 ST16((c->r[31] + (uint32_t)430), c->r[0]);
L_802722B4:
 c->r[3] = LD32((c->r[31] + (uint32_t)440));
 { uint32_t ea = (c->r[3] + (uint32_t)144); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)448); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)452); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)456); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)472); psq_load(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)480); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)488); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)496); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)504); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)512); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)16); psq_store(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)24); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)32); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)40); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)48); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)56); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 31, 0, 0); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[31].u = LD64(ea); }
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80272320(HCtx* c) {
 c->r[4] = LD32((c->r[3] + (uint32_t)440));
 c->r[0] = 0x1u;
 ST8((c->r[4] + (uint32_t)148), c->r[0]);
 c->r[3] = LD32((c->r[3] + (uint32_t)288));
 c->r[3] = LD32((c->r[3] + (uint32_t)4));
 c->cr[0] = CMPU(c->r[3], 0x0u);
 if ((CRB(2))) return;
 c->r[0] = LD8((c->r[3] + (uint32_t)4));
 c->r[0] = c->r[0] & 0xFEu;
 ST8((c->r[3] + (uint32_t)4), c->r[0]);
 return;
}
static void h8027234c(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 31, 0, 0); }
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->f[0].d=0x1.99999a0000000p-5; c->ps1[0]=c->f[0].d;
 c->r[3] = LD32((c->r[3] + (uint32_t)440));
 { uint32_t ea = (c->r[31] + (uint32_t)580); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)144); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
 { double v = (double)(float)(c->f[31].d + c->f[0].d); c->f[31].d = v; c->ps1[31] = v; }
 c->cr[0] = FCMP(c->f[31].d, c->f[2].d);
 if ((!CRB(1))) { goto L_802723DC; }
 { uint32_t ea = (c->r[31] + (uint32_t)68); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->f[31].u = c->f[2].u;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_802723DC; }
 c->r[3] = c->r[31] + (uint32_t)332;
 c->r[4] = 0x0u;
 h80235e54(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)420));
 c->r[5]=0;
 c->r[3] = LD32((c->r[3] + (uint32_t)4)); if(!c->r[3]) c->r[3]=hp(heyAbsentTrans);
 c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
 c->r[0] = LD8((c->r[3] + (uint32_t)6));
 c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
 if ((CRB(2))) { goto L_802723DC; }
 ST8((c->r[31] + (uint32_t)433), c->r[5]);
 c->r[0] = 0x1u;
 ST8((c->r[31] + (uint32_t)432), c->r[0]);
 c->r[0] = LD16((c->r[31] + (uint32_t)430));
 c->r[0] = c->r[0] | 0x1u;
 ST16((c->r[31] + (uint32_t)430), c->r[0]);
L_802723DC:
 c->r[3] = LD32((c->r[31] + (uint32_t)440));
 { uint32_t ea = (c->r[3] + (uint32_t)144); STF32(ea, c->f[31].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)448); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)452); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)456); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)472); psq_load(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)480); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)488); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)496); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)504); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)512); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)16); psq_store(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)24); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)32); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)40); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)48); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)56); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 31, 0, 0); }
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 { uint32_t ea = (c->r[1] + (uint32_t)16); c->f[31].u = LD64(ea); }
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80272448(HCtx* c) {
 c->r[4] = LD32((c->r[3] + (uint32_t)440));
 c->r[0] = 0x0u;
 ST8((c->r[4] + (uint32_t)148), c->r[0]);
 c->r[4] = LD32((c->r[3] + (uint32_t)288));
 c->r[4] = LD32((c->r[4] + (uint32_t)4));
 c->cr[0] = CMPU(c->r[4], 0x0u);
 if ((CRB(2))) { goto L_80272470; }
 c->r[0] = LD8((c->r[4] + (uint32_t)4));
 c->r[0] = c->r[0] | 0x1u;
 ST8((c->r[4] + (uint32_t)4), c->r[0]);
L_80272470:
 c->r[4] = LD32((c->r[3] + (uint32_t)236));
 c->r[0] = 0x0u;
 c->r[4] = c->r[4] & 0xFFFFFFFDu;
 ST32((c->r[3] + (uint32_t)236), c->r[4]);
 ST32((c->r[3] + (uint32_t)240), c->r[0]);
 c->r[0] = LD32((c->r[3] + (uint32_t)236));
 c->r[0] = c->r[0] | 0x20u;
 ST32((c->r[3] + (uint32_t)236), c->r[0]);
 return;
}
static void h80272494(HCtx* c) {
 return;
}
static void h80272498(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-112); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)116), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[29].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 29, 0, 0); }
 ST32((c->r[1] + (uint32_t)60), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3] = LD32((c->r[3] + (uint32_t)308));
 c->r[6] = c->r[4];
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[6] + (uint32_t)4); psq_load(c, ea, 3, 0, 0); }
 c->r[4] = c->r[1] + (uint32_t)20;
 { uint32_t ea = (c->r[6] + (uint32_t)12); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 c->r[5] = c->r[1] + (uint32_t)8;
 c->r[3] = LD32(c->r[3]);
 { uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = c->r[4]; psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); }
 { uint32_t ea = c->r[5]; psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); }
 
 c->r[6] = LD32((c->r[6] + (uint32_t)308));
 
 { uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[2].d); }
 c->r[6] = LD32(c->r[6]);
 
 hVirtual<0x80272514>(c);
 c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_80272614; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 1, 1, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 4, 0, 0); }
 { double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 3, 0, 0); }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 { double v0 = (double)(float)(c->f[4].d - c->f[3].d), v1 = (double)(float)(c->ps1[4] - c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1; }
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 2, 1, 0); }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 3, 0, 0); }
 { double v0 = (double)(float)(fma(c->f[29].d, c->f[29].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[29], c->ps1[29], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_802725C0; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80272584; }
 c->f[31].u = c->f[4].u;
 goto L_802725A8;
L_80272584:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_802725A8:
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); }
L_802725C0:
 c->r[3] = LD32((c->r[31] + (uint32_t)308));
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
 c->r[3] = LD32(c->r[3]);
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)16); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 1, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_store(c, ea, 0, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)448); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)452); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)456); STF32(ea, c->f[0].d); }
L_80272614:
 { uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)96); c->f[31].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 30, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)80); c->f[30].u = LD64(ea); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 29, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); c->f[29].u = LD64(ea); }
 c->r[0] = LD32((c->r[1] + (uint32_t)116));
 c->r[31] = LD32((c->r[1] + (uint32_t)60));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)112;
 return;
}
static void h80272704(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 c->r[0] = 0x4u;
 ST32((c->r[1] + (uint32_t)28), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3] = 0xFFFFFFFFu;
 c->r[4] = LD32((c->r[31] + (uint32_t)236));
 c->r[4] = c->r[4] | 0x2u;
 ST32((c->r[31] + (uint32_t)236), c->r[4]);
 ST32((c->r[31] + (uint32_t)240), c->r[3]);
 ST32((c->r[31] + (uint32_t)88), c->r[0]);
 c->r[3] = LD32((c->r[31] + (uint32_t)288));
 h802345b4(c);
 c->r[3] = LDS16((c->r[31] + (uint32_t)358));
 c->r[0] = 0x43300000u;
 ST32((c->r[1] + (uint32_t)8), c->r[0]);
 c->r[0] = 0x0u;
 c->r[3] = c->r[3] ^ 0x80000000u;
 c->f[3].d=0x1.0000080000000p+52;
 ST32((c->r[1] + (uint32_t)12), c->r[3]);
 c->r[3] = c->r[31] + (uint32_t)332;
 c->f[2].d=0x1.0000000000000p+0; c->ps1[2]=c->f[2].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
 c->f[1].d=0x1.f400000000000p+7; c->ps1[1]=c->f[1].d;
 { double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[3].d = v; c->ps1[3] = v; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[31] + (uint32_t)368); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)364); STF32(ea, c->f[2].d); }
 ST8((c->r[31] + (uint32_t)357), c->r[0]);
 { uint32_t ea = (c->r[31] + (uint32_t)392); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)396); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)400); STF32(ea, c->f[0].d); }
 h80235e40(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->r[31] = LD32((c->r[1] + (uint32_t)28));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h802727a0(HCtx* c) {
 c->r[0] = LD32((c->r[3] + (uint32_t)236));
 c->r[4] = 0x0u;
 c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
 if ((CRB(2))) { goto L_802727E0; }
 c->r[3] = LD32((c->r[3] + (uint32_t)276));
 c->r[0] = LD32((c->r[3] + (uint32_t)124));
 c->cr[0] = CMPS((int32_t)c->r[0], 7);
 if ((!CRB(0))) { goto L_802727D4; }
 c->cr[0] = CMPS((int32_t)c->r[0], 3);
 if ((!CRB(0))) { goto L_802727E0; }
 c->cr[0] = CMPS((int32_t)c->r[0], 0);
 if ((!CRB(0))) { goto L_802727DC; }
 goto L_802727E0;
L_802727D4:
 c->cr[0] = CMPS((int32_t)c->r[0], 10);
 if ((!CRB(0))) { goto L_802727E0; }
L_802727DC:
 c->r[4] = 0x1u;
L_802727E0:
 c->r[3] = c->r[4];
 return;
}
static void h802728c0(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)20), c->r[0]);
 ST32((c->r[1] + (uint32_t)12), c->r[31]);
 c->r[31] = c->r[3];
 c->r[4] = LD32((c->r[3] + (uint32_t)388));
 c->r[3] = c->r[31] + (uint32_t)332;
 { uint32_t ea = c->r[4]; psq_load(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)16); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)24); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)40); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)16); psq_store(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)24); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)32); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)40); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)48); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)56); psq_store(c, ea, 0, 0, 0); }
 h80235de8(c);
 c->r[3] = c->r[31];
 h801f7e6c(c);
 c->r[0] = LD32((c->r[1] + (uint32_t)20));
 c->r[31] = LD32((c->r[1] + (uint32_t)12));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)16;
 return;
}
static void h8027292c(HCtx* c) {
 c->r[0] = 0xFFFFFFFFu;
 ST32((c->r[3] + (uint32_t)240), c->r[0]);
 c->r[0] = LD32((c->r[3] + (uint32_t)236));
 c->r[0] = c->r[0] | 0x2u;
 ST32((c->r[3] + (uint32_t)236), c->r[0]);
 return;
}
static void h80272944(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)84), c->r[0]);
 c->r[4] = c->r[1] + (uint32_t)20;
 ST32((c->r[1] + (uint32_t)76), c->r[31]);
 c->r[31] = c->r[3];
 h802729a8(c);
 c->r[3] = c->r[1] + (uint32_t)20;
 c->r[4] = c->r[31] + (uint32_t)392;
 c->r[5] = c->r[1] + (uint32_t)8;
 h800aa0a0(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)376));
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_store(c, ea, 0, 1, 0); }
 c->r[31] = LD32((c->r[1] + (uint32_t)76));
 c->r[0] = LD32((c->r[1] + (uint32_t)84));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)80;
 return;
}
static void h802729a8(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)100), c->r[0]);
 { uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); }
 { uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); }
 ST32((c->r[1] + (uint32_t)60), c->r[31]);
 c->r[6] = LD32((c->r[3] + (uint32_t)380));
 c->r[5] = 0x803D0000u;
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->r[31] = c->r[4];
 { uint32_t ea = c->r[6]; psq_load(c, ea, 4, 0, 0); }
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[4].d = v0; c->ps1[4] = v1; }
 { uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v0 = (double)(float)(fma(c->f[2].d, c->f[2].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[2], c->ps1[4])); c->f[0].d = v0; c->ps1[0] = v1; }
 { double v0 = (double)(float)(c->f[0].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[0].d = v0; c->ps1[0] = v1; }
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80272A4C; }
 { uint32_t ea = (c->r[3] + (uint32_t)56); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)40); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[4].d); }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 { double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[2])); c->f[0].d = v0; c->ps1[0] = v1; }
 { double v0 = (double)(float)(c->f[0].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1; }
 c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80272A64; }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); }
 goto L_80272A64;
L_80272A4C:
 { uint32_t ea = c->r[6]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[6] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[6] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); }
L_80272A64:
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
 c->r[3] = 0x803D0000u;
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[5], c->ps1[2])); c->f[5].d = v0; c->ps1[5] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[5].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[5].d = v0; c->ps1[5] = v1; }
 c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_80272AE8; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80272AAC; }
 c->f[3].u = c->f[5].u;
 goto L_80272AD0;
L_80272AAC:
 { double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[3].u = c->f[0].u;
L_80272AD0:
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); }
L_80272AE8:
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
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
 { double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[1].d=0x1.0000000000000p+5; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1; }
 { double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1; }
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((CRB(2))) { goto L_80272B90; }
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80272B54; }
 c->f[31].u = c->f[4].u;
 goto L_80272B78;
L_80272B54:
 { double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v; }
 c->f[2].d=0x1.0000000000000p-1; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->f[31].u = c->f[0].u;
L_80272B78:
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1; }
 { double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); }
L_80272B90:
 { uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)32); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)36); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)24); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[0].d); }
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
static void h80272bfc(HCtx* c) {
 c->r[4] = LD32((c->r[3] + (uint32_t)388));
 c->r[0] = 0x0u;
 { uint32_t ea = c->r[4]; psq_load(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)16); psq_load(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)24); psq_load(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[4] + (uint32_t)40); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)404); psq_store(c, ea, 5, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)412); psq_store(c, ea, 4, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)420); psq_store(c, ea, 3, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)428); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)436); psq_store(c, ea, 1, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)444); psq_store(c, ea, 0, 0, 0); }
 ST32((c->r[3] + (uint32_t)240), c->r[0]);
 c->r[0] = LD32((c->r[3] + (uint32_t)236));
 c->r[0] = c->r[0] & 0xFFFFFFFDu;
 ST32((c->r[3] + (uint32_t)236), c->r[0]);
 return;
}
static void h80272c48(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 ST32((c->r[1] + (uint32_t)36), c->r[0]);
 c->r[5] = c->r[1] + (uint32_t)8;
 ST32((c->r[1] + (uint32_t)28), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3] = c->r[31] + (uint32_t)404;
 c->r[4] = c->r[31] + (uint32_t)392;
 h800aa0a0(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)376));
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_store(c, ea, 0, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
 { double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_store(c, ea, 0, 1, 0); }
 c->r[31] = LD32((c->r[1] + (uint32_t)28));
 c->r[0] = LD32((c->r[1] + (uint32_t)36));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)32;
 return;
}
static void h80272ca4(HCtx* c) {
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[3] + (uint32_t)452); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)416); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)432); STF32(ea, c->f[0].d); }
 { uint32_t ea = (c->r[3] + (uint32_t)448); STF32(ea, c->f[0].d); }
 return;
}
static void h80272cbc(HCtx* c) {
 { uint32_t ea = (c->r[1] + (uint32_t)-112); ST32(ea, c->r[1]); c->r[1] = ea; }
 c->r[0] = c->lr;
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 ST32((c->r[1] + (uint32_t)116), c->r[0]);
 c->r[4] = c->r[1] + (uint32_t)36;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 ST32((c->r[1] + (uint32_t)108), c->r[31]);
 c->r[31] = c->r[3];
 c->r[3] = c->r[31] + (uint32_t)404;
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); }
 h8024b290(c);
 c->r[3] = c->r[1] + (uint32_t)36;
 c->r[4] = c->r[3];
 h800aa60c(c);
 c->r[3] = 0x803D0000u;
 c->f[2].d=0x1.0000000000000p+5; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80272D38; }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); }
 goto L_80272D78;
L_80272D38:
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80272D4C; }
 goto L_80272D6C;
L_80272D4C:
 { double v = 1.0 / sqrt(c->f[1].d); c->f[4].d = v; }
 c->f[3].d=0x1.0000000000000p-1; c->ps1[3]=c->f[3].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
L_80272D6C:
 c->r[3] = c->r[1] + (uint32_t)36;
 c->r[4] = c->r[3];
 h800aa5f0(c);
L_80272D78:
 c->r[3] = c->r[31];
 c->r[4] = c->r[1] + (uint32_t)52;
 h802729a8(c);
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->r[3] = c->r[1] + (uint32_t)52;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 c->r[4] = c->r[1] + (uint32_t)20;
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); }
 h8024b290(c);
 c->r[3] = c->r[1] + (uint32_t)20;
 c->r[4] = c->r[3];
 h800aa60c(c);
 c->r[3] = 0x803D0000u;
 c->f[2].d=0x1.0000000000000p+5; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80272DEC; }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); }
 goto L_80272E2C;
L_80272DEC:
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80272E00; }
 goto L_80272E20;
L_80272E00:
 { double v = 1.0 / sqrt(c->f[1].d); c->f[4].d = v; }
 c->f[3].d=0x1.0000000000000p-1; c->ps1[3]=c->f[3].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
L_80272E20:
 c->r[3] = c->r[1] + (uint32_t)20;
 c->r[4] = c->r[3];
 h800aa5f0(c);
L_80272E2C:
 { uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 c->r[3] = c->r[1] + (uint32_t)36;
 { uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->r[4] = c->r[3];
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[5].d); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)452); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[0].d - c->f[6].d); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(fma(c->f[4].d, c->f[3].d, c->f[5].d)); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[7].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[3].d); }
 { double v = (double)(float)(c->f[0].d - c->f[5].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(fma(c->f[4].d, c->f[2].d, c->f[6].d)); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(fma(c->f[4].d, c->f[1].d, c->f[7].d)); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(fma(c->f[4].d, c->f[0].d, c->f[5].d)); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); }
 h800aa60c(c);
 c->r[3] = 0x803D0000u;
 c->f[2].d=0x1.0000000000000p+5; c->ps1[2]=c->f[2].d;
 c->f[0].d=0x1.0000000000000p-23; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80272EC4; }
 c->f[1].d=0x0.0p+0; c->ps1[1]=c->f[1].d;
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)44); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)48); STF32(ea, c->f[0].d); }
 goto L_80272F04;
L_80272EC4:
 c->f[0].d=0x0.0p+0; c->ps1[0]=c->f[0].d;
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(0) | CRB(2));
 if ((!CRB(2))) { goto L_80272ED8; }
 goto L_80272EF8;
L_80272ED8:
 { double v = 1.0 / sqrt(c->f[1].d); c->f[4].d = v; }
 c->f[3].d=0x1.0000000000000p-1; c->ps1[3]=c->f[3].d;
 c->f[0].d=0x1.8000000000000p+1; c->ps1[0]=c->f[0].d;
 { double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v; }
L_80272EF8:
 c->r[3] = c->r[1] + (uint32_t)36;
 c->r[4] = c->r[3];
 h800aa5f0(c);
L_80272F04:
 { uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
 c->r[3] = c->r[1] + (uint32_t)52;
 c->f[3].d=0x1.0000000000000p+1; c->ps1[3]=c->f[3].d;
 c->r[4] = c->r[31] + (uint32_t)392;
 { uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[10].d = v; c->ps1[10] = v; }
 c->r[5] = c->r[1] + (uint32_t)8;
 { double v = (double)(float)(c->f[3].d * c->f[8].d); c->f[11].d = v; c->ps1[11] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[9].d = v; c->ps1[9] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[10].d); c->f[7].d = v; c->ps1[7] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[3].d * c->f[9].d); c->f[2].d = v; c->ps1[2] = v; }
 c->f[1].d=0x1.0000000000000p+0; c->ps1[1]=c->f[1].d;
 { double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[12].d = v; c->ps1[12] = v; }
 { double v = (double)(float)(c->f[11].d * c->f[8].d); c->f[6].d = v; c->ps1[6] = v; }
 { double v = (double)(float)(c->f[7].d * c->f[10].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[2].d * c->f[9].d); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[6].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[1].d - c->f[3].d); c->f[13].d = v; c->ps1[13] = v; }
 { double v = (double)(float)(c->f[7].d * c->f[8].d); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[12].d * c->f[9].d); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[0].d - c->f[5].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[13].d - c->f[5].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[4].d - c->f[2].d); c->f[3].d = v; c->ps1[3] = v; }
 { double v = (double)(float)(c->f[4].d + c->f[2].d); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)52); STF32(ea, c->f[0].d); }
 { double v = (double)(float)(c->f[13].d - c->f[6].d); c->f[0].d = v; c->ps1[0] = v; }
 { double v = (double)(float)(c->f[7].d * c->f[9].d); c->f[7].d = v; c->ps1[7] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)56); STF32(ea, c->f[3].d); }
 { double v = (double)(float)(c->f[12].d * c->f[8].d); c->f[4].d = v; c->ps1[4] = v; }
 { double v = (double)(float)(c->f[11].d * c->f[9].d); c->f[6].d = v; c->ps1[6] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[2].d); }
 { double v = (double)(float)(c->f[12].d * c->f[10].d); c->f[5].d = v; c->ps1[5] = v; }
 { double v = (double)(float)(c->f[7].d + c->f[4].d); c->f[3].d = v; c->ps1[3] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[1].d); }
 { double v = (double)(float)(c->f[7].d - c->f[4].d); c->f[1].d = v; c->ps1[1] = v; }
 { double v = (double)(float)(c->f[6].d - c->f[5].d); c->f[2].d = v; c->ps1[2] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)92); STF32(ea, c->f[0].d); }
 { double v = (double)(float)(c->f[6].d + c->f[5].d); c->f[0].d = v; c->ps1[0] = v; }
 { uint32_t ea = (c->r[1] + (uint32_t)60); STF32(ea, c->f[3].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[2].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)84); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[1] + (uint32_t)88); STF32(ea, c->f[0].d); }
 h800aa0a0(c);
 c->r[3] = LD32((c->r[31] + (uint32_t)376));
 { uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
 { uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
 c->f[1].d=0x1.47ae140000000p-7; c->ps1[1]=c->f[1].d;
 { double v0 = (double)(float)(c->f[2].d + c->f[0].d), v1 = (double)(float)(c->ps1[2] + c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1; }
 c->f[0].d=0x1.0000000000000p+0; c->ps1[0]=c->f[0].d;
 { uint32_t ea = (c->r[31] + (uint32_t)4); psq_store(c, ea, 2, 0, 0); }
 { uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 3, 1, 0); }
 { uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 2, 1, 0); }
 { double v0 = (double)(float)(c->f[3].d + c->f[2].d), v1 = (double)(float)(c->ps1[3] + c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1; }
 { uint32_t ea = (c->r[31] + (uint32_t)12); psq_store(c, ea, 2, 1, 0); }
 { uint32_t ea = (c->r[31] + (uint32_t)452); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
 { double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v; }
 { uint32_t ea = (c->r[31] + (uint32_t)452); STF32(ea, c->f[1].d); }
 { uint32_t ea = (c->r[31] + (uint32_t)452); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
 c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
 SET_CRB(2, CRB(1) | CRB(2));
 if ((!CRB(2))) { goto L_80273004; }
 c->r[3] = c->r[31] + (uint32_t)332;
 c->r[4] = 0x0u;
 h80235e54(c);
L_80273004:
 c->r[0] = LD32((c->r[1] + (uint32_t)116));
 c->r[31] = LD32((c->r[1] + (uint32_t)108));
 c->lr = c->r[0];
 c->r[1] = c->r[1] + (uint32_t)112;
 return;
}
#define HR(n) c->r[n]
#define HF(n) c->f[n].d
#define HPT(n,t) ((t*)HR(n))
#define HME(t) HPT(3,t)
#define HW(addr,body) static inline void h##addr(HCtx*c){body;}
HW(800155a8,HR(3)=hp(::operator new(HR(3))))
HW(80026a1c,auto a=HPT(3,HV);auto b=HPT(4,HV);HV o;o.scale(float(HF(1)),*a);o.add(*b);*HPT(5,HV)=o)
HW(80026ae0,HF(1)=JMath::atanTable_.atan2Radian(float(HF(1)),float(HF(2))))
HW(800a9714,PSMTXIdentity((MtxPtr)HR(3)))
HW(800a9774,PSMTXConcat((MtxPtr)HR(3),(MtxPtr)HR(4),(MtxPtr)HR(5)))
HW(800a9988,PSMTXRotRad((MtxPtr)HR(3),char(HR(4)),float(HF(1))))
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
HW(8017ea48,new ((void*)HR(3)) CrsGround(HPT(4,Course)))
HW(8017eb2c,HME(CrsGround)->search(*HPT(4,HV)))
HW(8017eb5c,HME(CrsGround)->search(*HPT(4,HV),*HPT(5,HV)))
HW(80180370,HF(1)=HME(CrsGround)->getHeight())
HW(80180378,HME(CrsGround)->getNormal(HPT(4,HV)))
HW(801807d4,HF(1)=HME(CrsGround)->getWallNormal(HPT(4,HV),HPT(5,HV)))
HW(801f6fe4,HME(GeographyObj)->resetObject())
HW(801f7e6c,HME(GeographyObj)->moveShadowModel())
HW(8022581c,ObjUtility::getKartPos(HR(3),HPT(4,HV)))
HW(802345b4,HME(AnmController)->Reset())
HW(80235de8,HME(StateObserver)->ExecuteState())
HW(80235e40,HME(StateObserver)->ResetState())
HW(80235e54,HME(StateObserver)->setState(HR(4)))
HW(80258b18,if(HPT(4,AnmController)->IsAvailableTrans())HME(TAnmPlayer)->init(HPT(4,AnmController),HPT(5,TAnmInfo),HR(6));else{HME(TAnmPlayer)->mController=HPT(4,AnmController);HME(TAnmPlayer)->mAnmInfo=nullptr;})
HW(80266f14,HR(3)=SiUtil::checkPassFrame(HF(1),HF(2),HF(3)))
template<unsigned PC> static inline void hVirtual(HCtx*c){
 if(PC==0x80262d54){h80262a90(c);return;}
 if(PC==0x80272514){HR(3)=HME(ObjColBase)->IsHitCylinder(*HPT(4,HV),*HPT(5,HV),*HPT(6,ObjColCylinder));return;}
 if(HR(3))HME(GameAudio::ObjectSoundMgr)->setSe(HR(4));
}
template<void (*F)(HCtx*)> static uint32_t hrun(uint32_t a,uint32_t b=0,uint32_t d=0,uint32_t e=0){
  HCtx c;alignas(8) unsigned char stack[1280]; c.r[1]=hp(stack+sizeof(stack)-32);c.r[2]=0x803de3e0;c.r[13]=0x803db240;c.r[3]=a;c.r[4]=b;c.r[5]=d;c.r[6]=e;F(&c);return c.r[3];}
}
}
#include "Sato/GeographyObjMgr.h"
#include "JSystem/JKernel/JKRDisposer.h"
namespace {
using namespace hh;
static TAnmInfo heyChildAnm[]={{"/Objects/Heyho1.bca",0,0,2,0,0,-1,0}};
static J3DAnmTexPattern *heyPattern[2];
static void heyLoad(GeographyObj *o,unsigned k){auto data=o->mModel.mModelData?o->mModel.getModelData():nullptr;if(!data)return;
 auto info=k?heyChildAnm:heyParentAnm;
 if(ObjUtility::getPtrCourseArc((char*)info->mBckName))TAnmPlayer::loadAnimations(info,1,data,ResMgr::mcArcCourse);
 auto btp=ObjUtility::getPtrCourseArc((char*)"/Objects/Heyho1.btp");
 if(btp)J3DAnmObjMaterial::setupTexPatternAnmData(&heyPattern[k],data,btp);
}
static void heyModel(GeographyObj *o,unsigned k,J3DAnmObjMatTexPattern&b,JKRSolidHeap*h,u32 f){
 o->mModel.createModel(h,f,0x20000);auto info=k?heyChildAnm:heyParentAnm;
 if(info->mTransAnm&&info->mCalcAnm)TAnmPlayer::registAnimations(o->mAnmCtrl,&o->mModel,info,1);
 b.setExModel(&o->mModel);b.mAnmBase=heyPattern[k];if(b.mAnmBase)b.initFrameCtrl(b.mAnmBase);
}
static void heyCol(GeographyObj*o,J3DModelData*m){
 float xz=o->mScale.x>o->mScale.z?o->mScale.x:o->mScale.z,mx=xz>o->mScale.y?xz:o->mScale.y;
 if(mx>0)o->createBoundsCylinder(m,140.f*(xz/mx),320.f*(o->mScale.y/mx));
}
static void heyUpdate(GeographyObj*o,J3DAnmObjMatTexPattern&b){if(b.mAnmBase)b.anmFrameProc();o->GeographyObj::update();}
using HFn=void(*)(HCtx*);
static void hry(HFn F,void*p,uint32_t b=0){
 HCtx c{};alignas(8) unsigned char stack[768];c.r[1]=hp(stack+sizeof(stack)-32);c.r[2]=0x803de3e0;c.r[13]=0x803db240;c.r[3]=hp((char*)p);c.r[4]=b;F(&c);
}
static const HFn parentInit[]={h802717d8,h80271850,h80271ac4,h80271f4c,h802721b0,h80272320,h80272448};
static const HFn parentTick[]={h80271804,h8027197c,h80271d14,h80271f58,h802721f0,h8027234c,h80272494};
static const HFn childInit[]={h8027292c,h80272bfc,h80272ca4};
static const HFn childTick[]={h80272944,h80272c48,h80272cbc};
class HeyChild final:public GeographyObj,public StateObserver{
public:
 J3DAnmObjMatTexPattern mat;SnowVec *pPos,*pVelocity;u32 pad;JGeometry::TPos3f *pMatrix;SnowVec offset;float other[18];
 HeyChild():GeographyObj(0x13ef),pPos(nullptr),pVelocity(nullptr),pMatrix(nullptr){NewAnmCtrl();heyPattern[1]=nullptr;TAnmPlayer::resetAnimations(heyChildAnm,1);}
 const char*getBmdFileName() override{return "/Objects/Heyho1.bmd";}const char*getShadowBmdFileName() override{return "/Objects/Heyho1Shadow.bmd";}
 void createColModel(J3DModelData*m) override{heyCol(this,m);}void createModel(JKRSolidHeap*h,u32 f)override{heyModel(this,1,mat,h,f);}
 void loadAnimation()override{heyLoad(this,1);}void update() override{heyUpdate(this,mat);}
 void reset()override{hry(h80272704,this);}void calc()override{if(pPos&&pVelocity&&pMatrix)hry(h802728c0,this);}
 void InitExec()override{if(getState()<3)hry(childInit[getState()],this);}void MoveExec()override{if(getState()<3)hry(childTick[getState()],this);}
};
class HeyParent;
class HeySupervisor final:public GeoObjSupervisor {
public:JSUList<HeyParent> list;~HeySupervisor()override;void calc()override;void reset()override{}
};
static HeySupervisor* heySup;
class HeyParent final:public GeographyObj,public StateObserver,public JKRDisposer {
public:
 JSULink<HeyParent> link;J3DAnmObjMatTexPattern mat;TAnmPlayer player;
 void*walker;HeyChild*child;unsigned char dynamics[0x254-0x1c0];
 HeyParent(const CrsData::SObject &o):GeographyObj(o),link(this),walker(nullptr),child(nullptr){
   NewAnmCtrl();createSoundMgr();
   if(o.mParam2==1&&GetGeoObjMgr()){child=static_cast<HeyChild*>(GetGeoObjMgr()->createSubObj(0x13ef));if(child){child->pPos=&mPos;child->pVelocity=&mVel;child->pMatrix=&mRotMtx;child->mScale=mScale;}}
   heyPattern[0]=nullptr;TAnmPlayer::resetAnimations(heyParentAnm,1);
   if(IsPathMove()&&RCMGetManager()&&RCMGetCourse()&&RCMGetCourse()->getCrsData()){walker=new unsigned char[0xa8]();if(walker)hry(h80262ab4,walker,hp(&o));}
   if(!heySup)heySup=new HeySupervisor;if(heySup)heySup->list.append(&link);
 }
 ~HeyParent() override {if(walker){auto raw=(uint32_t*)walker;::operator delete((void*)raw[0x88/4]);::operator delete((void*)raw[1]);::operator delete((void*)raw[2]);::operator delete((void*)raw[3]);delete[] (unsigned char*)walker;}}
 GeoObjSupervisor*getSupervisor()override{return heySup;}
 const char*getBmdFileName()override{return "/Objects/Heyho1.bmd";}const char*getShadowBmdFileName()override{return "/Objects/Heyho1Shadow.bmd";}
 void createColModel(J3DModelData*m)override{heyCol(this,m);}void createModel(JKRSolidHeap*h,u32 f)override{heyModel(this,0,mat,h,f);}
 void loadAnimation()override{heyLoad(this,0);}void update()override{heyUpdate(this,mat);}
 void reset()override{if(walker)hry(h80270f8c,this);else{resetObject();clrAllCheckKartHitFlag();clrObjFlagCheckItemHitting();setObjFlagHidding();}}
 void calc()override{if(walker)hry(h80271168,this);}void doKartColCallBack(int i)override{if(walker)hry(h80271728,this,i);}
 void InitExec()override{if(getState()<7)hry(parentInit[getState()],this);}void MoveExec()override{if(getState()<7)hry(parentTick[getState()],this);}
};
static_assert(__builtin_offsetof(HeyChild,pPos)==0x178&&__builtin_offsetof(HeyChild,pMatrix)==0x184,"Heyho child field ABI");
static_assert(__builtin_offsetof(HeyParent,walker)==0x1b8&&__builtin_offsetof(HeyParent,dynamics)==0x1c0,"Heyho actor field ABI");
HeySupervisor::~HeySupervisor(){heySup=nullptr;}
void HeySupervisor::calc(){for(auto a=list.getFirst();a;a=a->getNext())for(auto b=a->getNext();b;b=b->getNext()){
 auto aa=a->getObject(),bb=b->getObject();if(aa->getAllBoundsNum()&&bb->getAllBoundsNum()&&aa->getBounds(0)&&bb->getBounds(0))hry(h80272498,aa,hp(bb));
}}
}
GeographyObj *ddNewRetailHeyho(const CrsData::SObject &o){return new HeyParent(o);}
GeographyObj *ddNewRetailSubHeyho(){return new HeyChild;}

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

// This bridge is appended after the genuine TPathWalk translation in heyho_actors.inc.
// Shared algorithm and its contact/terrain queries, not a second track-specific approximation.
namespace {
template<void(*Fn)(hh::HCtx*)> void pillarPathCall(u32 p,u32 a=0,u32 b=0,u32 d=0){
    hh::HCtx c{};alignas(8) unsigned char stk[1280];
    c.r[1]=hh::hp(stk+sizeof(stk)-32);c.r[2]=0x803de3e0;c.r[13]=0x803db240;c.r[3]=p;c.r[4]=a;c.r[5]=b;c.r[6]=d;Fn(&c);
}
}
void ddRetailPathConstruct(void*w,const CrsData::SObject*e){pillarPathCall<hh::h80262ab4>(hh::hp((char*)w),hh::hp(e));}
void ddRetailPillarPathReset(void*w,JGeometry::TVec3f*p,JGeometry::TVec3f*v,JGeometry::TPos3f*b,float speed){
    pillarPathCall<hh::h80262ccc>(hh::hp((char*)w),hh::hp(p),hh::hp(v),hh::hp(b));
    hh::HCtx c{};alignas(8) unsigned char stk[1024];c.r[1]=hh::hp(stk+sizeof(stk)-32);c.r[2]=0x803de3e0;c.r[13]=0x803db240;
    c.r[3]=hh::hp((char*)w);c.f[1].d=speed;c.f[2].d=.2f;c.f[3].d=.2f;c.f[4].d=.001f;c.f[5].d=0.f;hh::h80262e40(&c);
    c.r[3]=hh::hp((char*)w);c.f[1].d=600.f;hh::h80262e78(&c);
}
void ddRetailPillarPathTick(void*w){pillarPathCall<hh::h80262eb8>(hh::hp((char*)w));}

// The race heap owns this storage. Never walk a previous course list.
void ddResetSnow227(){
    snowRockSupervisor=nullptr;
    heySup=nullptr;
}
