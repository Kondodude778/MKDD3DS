
// Baby Park's original bone-driven Ferris wheel: its game-tick calc is
// empty; the incremental rotation runs only at the actual root-joint callback.
#include "Shiraiwa/Objects/MapObjHioNode.h"
#include "JSystem/J3D/J3DSys.h"
#include "JSystem/JUtility/JUTNameTab.h"
#include <math.h>
namespace {
class DDFerris final:public TMapObjHioNode {
    Mtx accumulate,step,upright;
    static DDFerris *owner(J3DModel *m){if(!m||!m->getUserArea())return nullptr;
        return reinterpret_cast<DDFerris*>(reinterpret_cast<ExModel*>(m->getUserArea())->_14);}
    static bool center(J3DJoint *j,int pass){
        auto m=j3dSys._38;auto self=owner(m);if(!pass&&self){
            auto dst=m->getAnmMtx(j->mJointIdx);PSMTXConcat(self->step,self->accumulate,self->accumulate);
            PSMTXConcat(dst,self->accumulate,dst);
            if(m->mModelData->getJointNum())PSMTXCopy(dst,m->getAnmMtx(0));
            PSMTXCopy(dst,J3DSys::mCurrentMtx);
        }return true;
    }
    static bool gondola(J3DJoint *j,int pass){
        auto m=j3dSys._38;auto self=owner(m);if(!pass&&self){
            auto dst=m->getAnmMtx(j->mJointIdx);Mtx fixed;PSMTXCopy(self->upright,fixed);
            for(int i=0;i<3;i++)fixed[i][3]=dst[i][3];
            PSMTXCopy(fixed,dst);PSMTXCopy(dst,J3DSys::mCurrentMtx);
        }return true;
    }
public:
    DDFerris(const CrsData::SObject&row):TMapObjHioNode(row){PSMTXIdentity(accumulate);PSMTXIdentity(step);PSMTXIdentity(upright);}
    const char *getBmdFileName()override{return "/Objects/BabyKanran.bmd";}
    void reset()override{
        resetObject();mGeoObjFlag&=~0x22u;clrAllCheckKartHitFlag();
        PSMTXIdentity(accumulate);PSMTXIdentity(step);PSMTXIdentity(upright);
        float theta=-6.28318548f/9000.f,si=sinf(theta),co=cosf(theta);
        step[0][0]=co;step[1][0]=si;step[0][1]=-si;step[1][1]=co;
        if(!mObjData)return;
        const auto &a=mObjData->zNorm,&b=mObjData->yNorm;
        JGeometry::TVec3f y(float(a.x),float(a.y),float(a.z)),x(-float(b.x),-float(b.y),-float(b.z)),z;
        y.normalize();x.normalize();z.cross(y,x);z.normalize();
        upright[0][0]=x.x;upright[1][0]=x.y;upright[2][0]=x.z;
        upright[0][1]=y.x;upright[1][1]=y.y;upright[2][1]=y.z;
        upright[0][2]=z.x;upright[1][2]=z.y;upright[2][2]=z.z;
    }
    void calc()override{}
    void createModel(JKRSolidHeap *heap,u32 views)override{
        auto d=mModel.getModelData();if(!d||!mModel.createModel(heap,views,0)||!d->getJointName())return;
        auto bind=[&](const char*n,bool (*fn)(J3DJoint*,int)){
            const int i=d->getJointName()->getIndex(n);
            if(i>=0&&unsigned(i)<d->getJointNum())d->getJointNodePointer(i)->setCallBack(fn);
        };
        bind("kanran_skl_root",center);
        char arm[]="arm00";
        for(int i=1;i<=16;i++){arm[3]='0'+i/10;arm[4]='0'+i%10;bind(arm,gondola);}
        mModel._14=reinterpret_cast<u32*>(this);
    }
};
}
GeographyObj *ddNewRetailFerriswheel(const CrsData::SObject&row){return new DDFerris(row);}

// Baby Park's train is a single animated route in Babyjet.bck, not a
// procedural spline. The head allocates type 0xce7 through Geo's child factory.
#include "Sato/GeographyObjMgr.h"
#include "Sato/ObjUtility.h"
#include "Sato/AnmController.h"
#include "Inagaki/GameMapSoundMgr.h"
namespace {
struct DDCoasterClip{J3DModelData *forModel;J3DAnmTransform *clip;J3DMtxCalc *calc;};
DDCoasterClip coasters[2]{};
class DDCoaster:public TMapObjHioNode {
public:
    bool head=false,first=true,ready=false;int joint=-1;
    float start=0;
    JGeometry::TVec3f previous,location;
    DDCoaster **cars=nullptr;unsigned count=0;GameAudio::CoasterSoundMgr *audio=nullptr;
    DDCoaster(const CrsData::SObject&row):TMapObjHioNode(row),head(true){
        mAnmCtrl=new AnmController;location.zero();previous.zero();
        audio=new GameAudio::CoasterSoundMgr(&location,nullptr);
        start=row.mParam2>0?float(row.mParam2):0.f;
        count=u8(row.mParam1)?u8(row.mParam1):1;
        cars=new DDCoaster*[count]();auto g=GetGeoObjMgr();
        if(cars&&g)for(unsigned i=0;i<count;i++)cars[i]=static_cast<DDCoaster*>(g->createSubObj(0xce7));
    }
    DDCoaster():TMapObjHioNode(0xce7){mAnmCtrl=new AnmController;location.zero();previous.zero();}
    const char *getBmdFileName()override{return head?"/Objects/BabyJet_head.bmd":"/Objects/BabyJet_body.bmd";}
    void loadAnimation()override{
        auto &s=coasters[head];s={};s.forModel=mModel.getModelData();if(!s.forModel)return;
        if(auto p=ObjUtility::getPtrCourseArc((char*)"/Objects/Babyjet.bck"))
            J3DAnmObjTrans::setupTransAnmData(&s.clip,&s.calc,s.forModel,p);
    }
    void createModel(JKRSolidHeap*h,u32 views)override{
        auto d=mModel.getModelData();if(!d||!mModel.createModel(h,views,0))return;
        auto &s=coasters[head];if(s.forModel!=d||!s.clip||!s.calc||!mAnmCtrl)return;
        mAnmCtrl->InitRegistration(1,&mModel);mAnmCtrl->RegisterTrans(0,s.clip,s.calc);
        mAnmCtrl->getFrameCtrl(0)->setAttribute(2);
        joint=d->getJointName()?d->getJointName()->getIndex(head?"yoshi_jet_head1":"yoshi_jet_body1"):-1;
        ready=joint>=0&&unsigned(joint)<d->getJointNum();
    }
    void createColModel(J3DModelData*)override{createBoundsSphere(360.f,mScale.y);}
    void reset()override{
        resetObject();mPos.zero();location.zero();previous.zero();first=true;
        clrObjFlagHidding();setObjFlagCheckItemHitting();setAllCheckKartHitFlag();_58=4;
        if(!ready)return;
        mAnmCtrl->Reset();auto f=mAnmCtrl->getFrameCtrl(0);f->setRate(1);
        if(head){
            f->setFrame(start);const float end=float(f->getEnd());
            if(cars)for(unsigned j=0;j<count;j++)if(auto c=cars[j])if(c->ready){
                float frame=start-8.f*float(j+1);
                if(end>0){while(frame<0)frame+=end;while(frame>=end)frame-=end;}else frame=0.f;
                c->mAnmCtrl->getFrameCtrl(0)->setFrame(frame);
            }
        }
    }
    void calc()override{
        if(!ready)return;
        JGeometry::TVec3f p(0,0,0),up(0,1,0);
        if(!first){auto& m=mModel.getModel()->getAnmMtx(joint);p.set(m[0][3],m[1][3],m[2][3]);up.set(m[0][1],m[1][1],m[2][1]);up.normalize();}
        p.x+=200.f*up.x;p.y+=200.f*up.y;p.z+=200.f*up.z;
        setColObjPos(p,0);previous=location;location=p;first=false;
        if(head&&audio){
            float speed=0;if(!previous.isZero()&&!location.isZero())speed=PSVECDistance(&previous,&location);
            audio->frameWork(speed);
        }
    }
};
}
GeographyObj *ddNewRetailJetHead(const CrsData::SObject&row){return new DDCoaster(row);}
GeographyObj *ddNewRetailJetBody(){return new DDCoaster();}

// Baby Park's path-driven helicopter. Distinct from Yoshi Circuit's roaming
// helicopter. The end point of a closed path is a duplicate sentinel.
#include "Kaneshige/RaceMgr.h"
#include "JSystem/JMath/JMath.h"
namespace {
class DDPathHeli final:public GeographyObj {
 using V=JGeometry::TVec3f;
 const CrsData::PathData *path=nullptr;const CrsData::PointData *points=nullptr;
 unsigned node=0;int step=1;u16 phase=0;float speed=10,baseY=0,pathY=0;
 J3DAnmObjMaterial rotor;
 static J3DAnmTextureSRTKey *sharedClip;
 static constexpr float eps=32.f*1.1920928955078125e-7f;
 static void norm(V&v){if(v.squared()>eps)v.normalize();}
 unsigned peek(){unsigned i=u16(node+step);
    if(i>=path->pointCount-1){if(path->isClosed())i=0;else step=-1;}
    else if(!i)step=1;
    return i;}
 void advance(){auto i=peek();if(i<path->pointCount)node=i;else path=nullptr;}
 void aim(){
    V right,up,fwd;mRotMtx.getXDir(right);mRotMtx.getYDir(up);mRotMtx.getZDir(fwd);
    if(mVel.squared()>eps)fwd=mVel;
    fwd.y=0;norm(fwd);
    if(fwd.squared()<=eps){fwd.cross(right,up);norm(fwd);}
    up.set(0,1,0);right.cross(up,fwd);norm(right);
    mRotMtx.setXDir(right);mRotMtx.setYDir(up);mRotMtx.setZDir(fwd);
 }
public:
 DDPathHeli(const CrsData::SObject &o):GeographyObj(o){setObjFlagSimpleDraw();createSoundMgr();}
 ShadowModel::ShadowKind getShadowKind()const override{return ShadowModel::cShadowKind_SkyShip;}
 const char *getBmdFileName()override{return "/Objects/YoshiHeliB.bmd";}
 const char *getShadowBmdFileName()override{return nullptr;}
 void createColModel(J3DModelData*)override{}
 void loadAnimation()override{sharedClip=nullptr;auto d=mModel.getModelData();
    if(d)if(auto p=ObjUtility::getPtrCourseArc((char*)"/Objects/YoshiHeliB.btk"))
        J3DAnmObjMaterial::setupTexSRTAnmData(&sharedClip,d,p);
 }
 void createModel(JKRSolidHeap*,u32)override{rotor.setExModel(&mModel);if(sharedClip)rotor.attach(sharedClip);}
 void reset()override{
    resetObject();clrObjFlagCheckGeoHitting();clrObjFlagCheckItemHitting();clrAllCheckKartHitFlag();_58=0;
    path=nullptr;speed=mObjData->mParam1*.01f;if(speed==0)speed=10.f;
    if(IsPathMove()&&RCMGetManager()&&RCMGetCourse()){
        auto data=RCMGetCourse()->getCrsData();if(data)path=data->getPathData(mObjData->pathID);
        if(path&&path->pointCount>=2){
            points=data->getPointData(mObjData->pathID,0);if(points){
                mPos=points[0].pos;node=0;step=1;auto i=peek();if(i<path->pointCount){
                    V dir;dir.sub(points[i].pos,mPos);norm(dir);mRotMtx.setZDir(dir);advance();
                }else path=nullptr;
                mVel.zero();
            }else path=nullptr;
        }else path=nullptr;
    }
    baseY=pathY=mPos.y;phase=0;rotor.resetFrame();
 }
 void calc()override{
    if(path){
        mPos.y=pathY;V delta;delta.sub(points[node].pos,mPos);norm(delta);delta.scale(.01f*speed);
        mVel.add(delta);if(mVel.length()>speed){norm(mVel);mVel.scale(speed);}
        mPos.add(mVel);delta.sub(points[node].pos,mPos);
        if(delta.squared()<1000.f*1000.f){peek();advance();}
        aim();pathY=mPos.y;
    }
    mPos.y=baseY+5.f*JMASinShort(phase);phase+=7000;
    if(mShadowMdl&&!mShadowMdl->isInvisibleAll()&&mShadowMdl->getModel()){
        CrsGround ground(RCMGetCourse());ground.search(mPos);Mtx m;PSMTXCopy(mRotMtx,m);
        m[0][3]=mPos.x;m[1][3]=ground.getHeight();m[2][3]=mPos.z;
        mShadowMdl->setBaseTRMtx(m);mShadowMdl->getModel()->setBaseScale(mScale);
    }
    rotor.update();
 }
 void update()override{if(rotor.getAnmBase())rotor.anmFrameProc();GeographyObj::update();}
};
J3DAnmTextureSRTKey *DDPathHeli::sharedClip=nullptr;
}
GeographyObj *ddNewRetailPathYoshiHeli(const CrsData::SObject&r){return new DDPathHeli(r);}

// Yoshi Circuit's helicopter: authentic asynchronous Fly/Search/ForceBack,
// distinct from the simple path helicopter on Baby Park.
#include "Sato/StateObserver.h"
#include "Inagaki/GameSoundMgr.h"
#include "Kaneshige/RaceMgr.h"
#include "JSystem/JMath/JMath.h"
#include <stdint.h>
#include <math.h>
namespace ddRoamingHeli {
// Inputs of these eight PAL kernels are binary32 lanes. Their product is exact
// in binary64, so the addition is the only rounding, without a soft fma call.
static inline double fma(double a,double b,double c){return a*b+c;}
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
#define R(n) c->r[n]
static void fn_800AA4A0(CPU*c){c->f[1].d=PSVECMag(p<Vec>(R(3)));}
static void fn_800AA504(CPU*c){PSVECCrossProduct(p<Vec>(R(3)),p<Vec>(R(4)),p<Vec>(R(5)));}
static void fn_80026A1C(CPU*c){
 auto&a=*p<TVec3f>(R(3));auto&b=*p<TVec3f>(R(4));p<TVec3f>(R(5))->scaleAdd(float(c->f[1].d),a,b);
}
static void fn_8017E848(CPU*c){R(3)=p32(p<CrsData>(R(3))->getPathData(R(4)));}
static void fn_8017E874(CPU*c){R(3)=p32(p<CrsData>(R(3))->getPointData(R(4),R(5)));}
static void fn_8022581C(CPU*c){ObjUtility::getKartPos(int(R(3)),p<TVec3f>(R(4)));}
static void fn_80235E54(CPU*c){p<StateObserver>(R(3))->setState(R(4));}
static void fn_802933F0(CPU*);
static void fn_802934A8(CPU*);
static void fn_8029358C(CPU*);
static void fn_80293718(CPU*);
static void fn_80293878(CPU*);
static void fn_80293928(CPU*);
static void fn_80293C64(CPU*);
static void fn_8026264C(CPU*);
static void fn_802933F0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[4] = c->r[31] + (uint32_t)412;
c->lr = 0x8029340Cu; fn_80293928(c);
{ uint32_t ea = (c->r[31] + (uint32_t)424); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[31];
c->lr = 0x80293418u; fn_802934A8(c);
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[3];
c->cr[0] = CMPS((int32_t)c->r[0], -1);
if ((CRB(2))) { goto L_80293494; }
ST8((c->r[31] + (uint32_t)438), c->r[3]); 
c->r[7] = 0xFFFFFFFFu;
c->r[8] = 0x0u;
c->r[3] = 0x0u;
c->r[5]=p32(RCMGetManager());
goto L_8029345C;
L_8029343C:
c->r[0] = c->r[3] + (uint32_t)276;
c->r[4] = LD8((c->r[31] + (uint32_t)438));
c->r[0] = LDS16((c->r[6] + c->r[0]));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((!CRB(2))) { goto L_80293454; }
c->r[7] = (uint32_t)(int32_t)(int16_t)c->r[8];
L_80293454:
c->r[8] = c->r[8] + (uint32_t)1;
c->r[3] = c->r[3] + (uint32_t)2;
L_8029345C:
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[7];
c->cr[0] = CMPS((int32_t)c->r[0], -1);
if ((!CRB(2))) { goto L_80293478; }
c->r[6] = LD32((c->r[5] + (uint32_t)56));
c->r[0] = LDS16((c->r[6] + (uint32_t)32));
c->cr[0] = CMPU(c->r[8], c->r[0]);
if ((CRB(0))) {  goto L_8029343C; }
L_80293478:
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[7];
c->cr[0] = CMPS((int32_t)c->r[0], -1);
if ((CRB(2))) { goto L_80293494; }
ST8((c->r[31] + (uint32_t)439), c->r[7]); 
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x1u;
c->lr = 0x80293494u; fn_80235E54(c);
L_80293494:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802934A8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
c->r[29] = c->r[3];
c->r[31] = 0xFFFFFFFFu;
c->r[30] = 0x0u;
goto L_8029353C;
L_802934D4:
c->r[4] = (uint32_t)((int32_t)c->r[3] * 24);
c->r[0] = c->r[4] + (uint32_t)52;
c->r[0] = LD32((c->r[5] + c->r[0]));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_80293538; }
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x802934F0u; fn_8022581C(c);
c->r[3] = LD32((c->r[29] + (uint32_t)232));
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[31].d);
if ((!CRB(0))) { goto L_80293538; }
c->r[31] = c->r[30];
c->f[31].u = c->f[0].u;
L_80293538:
c->r[30] = c->r[30] + (uint32_t)1;
L_8029353C:
c->r[4]=p32(RCMGetManager());
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[30];
c->r[5] = LD32((c->r[4] + (uint32_t)56));
c->r[0] = LDS16((c->r[5] + (uint32_t)28));
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(0))) {  goto L_802934D4; }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)36); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_8029358C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)84), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[3]=p32(RCMGetManager());
c->r[4] = LD32((c->r[30] + (uint32_t)444));
c->r[6] = LD32((c->r[3] + (uint32_t)68));
c->r[3] = LD32((c->r[4] + (uint32_t)4));
c->r[5] = LD16((c->r[4] + (uint32_t)8));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[3] = LD32((c->r[6] + (uint32_t)1244));
c->lr = 0x802935D0u; fn_8017E874(c);
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)388); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[30] + (uint32_t)396); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[5])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[30].d = v0; c->ps1[30] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[30].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[30].d = v0; c->ps1[30] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80293694; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80293658; }
c->f[31].u = c->f[4].u;
goto L_8029367C;
L_80293658:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_8029367C:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_80293694:
c->r[3] = c->r[30];
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = 0x1u;
c->lr = 0x802936A4u; fn_80293878(c);
c->r[3] = c->r[30];
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x802936B0u; fn_80293928(c);
c->f[0].d=c->ps1[0]=0x1.12a8800000000p+23;
c->cr[0] = FCMP(c->f[30].d, c->f[0].d);
if ((!CRB(0))) { goto L_802936F0; }
c->r[31] = LD32((c->r[30] + (uint32_t)444));
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)16), c->r[0]); 
c->r[3] = c->r[31];
c->lr = 0x802936D0u; fn_8026264C(c);
ST16((c->r[31] + (uint32_t)8), c->r[3]); 
c->r[3] = LD32((c->r[30] + (uint32_t)444));
c->lr = 0x802936DCu; fn_8026264C(c);
c->r[0] = c->r[3] & 0xFFFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802936F0; }
c->r[3] = c->r[30] + (uint32_t)332;
c->r[4] = 0x2u;
c->lr = 0x802936F0u; fn_80235E54(c);
L_802936F0:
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
static void fn_80293718(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 30, 0, 0); } 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
;
c->r[4] = LD32((c->r[31] + (uint32_t)232));
{ uint32_t ea = (c->r[31] + (uint32_t)388); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 2, 0, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)396); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v0 = (double)(float)(fma(c->f[4].d, c->f[4].d, c->f[6].d)), v1 = (double)(float)(fma(c->ps1[4], c->ps1[4], c->ps1[6])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[6]), v1 = (double)(float)(c->ps1[6]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80293794; }
c->f[30].d=c->ps1[30]=0x0.0p+0;
goto L_802937EC;
L_80293794:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802937AC; }
c->f[3].u = c->f[5].u;
goto L_802937D0;
L_802937AC:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[3].u = c->f[0].u;
L_802937D0:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ double v = (double)(float)(c->f[3].d * c->f[5].d); c->f[30].d = v; c->ps1[30] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_802937EC:
c->r[4] = LD32((c->r[31] + (uint32_t)232));
c->r[3] = c->r[31];
c->r[5] = 0x1u;
c->lr = 0x802937FCu; fn_80293878(c);
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x80293808u; fn_80293928(c);
c->f[0].d=c->ps1[0]=0x1.7700000000000p+11;
c->cr[0] = FCMP(c->f[30].d, c->f[0].d);
if ((!CRB(0))) { goto L_80293854; }
c->r[3] = c->r[31] + (uint32_t)76;
c->f[31].d=c->ps1[31]=0x1.c7ae140000000p-1;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x80293838u; fn_800AA4A0(c);
c->f[0].d=c->ps1[0]=0x1.e000000000000p+3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80293854; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x0u;
c->lr = 0x80293854u; fn_80235E54(c);
L_80293854:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[30].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_80293878(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); } 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
c->f[1].d=c->ps1[1]=0x1.9000000000000p+6;
c->r[3] = c->r[31] + (uint32_t)412;
c->r[5] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[31] + (uint32_t)388;
c->lr = 0x802938A8u; fn_80026A1C(c);
c->r[3] = c->r[31] + (uint32_t)76;
c->f[31].d=c->ps1[31]=0x1.f5c2900000000p-1;
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x802938CCu; fn_800AA4A0(c);
c->f[0].d=c->ps1[0]=0x1.4000000000000p+3;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802938F8; }
{ uint32_t ea = (c->r[31] + (uint32_t)388); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)76); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)388); psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)396); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)84); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)396); psq_store(c, ea, 0, 1, 0); } 
L_802938F8:
c->r[4] = c->r[31] + (uint32_t)76;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+1;
c->r[5] = c->r[4];
c->r[3] = c->r[31] + (uint32_t)412;
c->lr = 0x8029390Cu; fn_80026A1C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_80293928(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
;
c->f[8].d=c->ps1[8]=0x1.0000000000000p+5;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[3] + (uint32_t)412); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[7].d); } 
c->f[7].d=c->ps1[7]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[3] + (uint32_t)416); double v = LDF32(ea); c->f[9].d = v; c->ps1[9] = v; }
{ double v = (double)(float)(c->f[8].d * c->f[7].d); c->f[7].d = v; c->ps1[7] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[9].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 9, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)420); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ double v0 = (double)(float)(c->f[9].d * c->f[9].d), v1 = (double)(float)(c->ps1[9] * c->ps1[9]); c->f[9].d = v0; c->ps1[9] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[8].d); } 
{ double v0 = (double)(float)(fma(c->f[8].d, c->f[8].d, c->f[9].d)), v1 = (double)(float)(fma(c->ps1[8], c->ps1[8], c->ps1[9])); c->f[12].d = v0; c->ps1[12] = v1;  }
{ double v0 = (double)(float)(c->f[12].d + c->ps1[9]), v1 = (double)(float)(c->ps1[9]); c->f[12].d = v0; c->ps1[12] = v1;  }
c->cr[0] = FCMP(c->f[12].d, c->f[7].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802939CC; }
c->f[7].d=c->ps1[7]=0x0.0p+0;
c->cr[0] = FCMP(c->f[12].d, c->f[7].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80293990; }
c->f[10].u = c->f[12].u;
goto L_802939B4;
L_80293990:
{ double v = 1.0 / sqrt(c->f[12].d); c->f[11].d = v;  }
c->f[9].d=c->ps1[9]=0x1.0000000000000p-1;
c->f[7].d=c->ps1[7]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[11].d; c->f[11].d = v; c->ps1[11] = v;  }
{ double v = (double)(float)(c->f[11].d * c->f[11].d); c->f[8].d = v; c->ps1[8] = v;  }
{ double v = (double)(float)(c->f[9].d * c->f[11].d); c->f[9].d = v; c->ps1[9] = v;  }
{ double v = (double)(float)(-fma(c->f[12].d, c->f[8].d, -c->f[7].d)); c->f[7].d = v; c->ps1[7] = v;  }
{ double v = (double)(float)(c->f[9].d * c->f[7].d); c->f[7].d = v; c->ps1[7] = v;  }
c->f[10].u = c->f[7].u;
L_802939B4:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 8, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 7, 1, 0); }
{ double v0 = (double)(float)(c->f[8].d * c->f[10].d), v1 = (double)(float)(c->ps1[8] * c->f[10].d); c->f[8].d = v0; c->ps1[8] = v1;  }
{ double v0 = (double)(float)(c->f[7].d * c->f[10].d), v1 = (double)(float)(c->ps1[7] * c->f[10].d); c->f[7].d = v0; c->ps1[7] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 8, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 7, 1, 0); } 
L_802939CC:
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 8, 1, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 7, 1, 0); }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 11, 0, 0); }
{ double v0 = (double)(float)(c->f[8].d - c->f[7].d), v1 = (double)(float)(c->ps1[8] - c->ps1[7]); c->f[9].d = v0; c->ps1[9] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 10, 0, 0); }
c->f[8].d=c->ps1[8]=0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[11].d - c->f[10].d), v1 = (double)(float)(c->ps1[11] - c->ps1[10]); c->f[10].d = v0; c->ps1[10] = v1;  }
c->f[7].d=c->ps1[7]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 9, 1, 0); } 
{ double v = (double)(float)(c->f[8].d * c->f[7].d); c->f[7].d = v; c->ps1[7] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[8].d = v; c->ps1[8] = v; }
{ double v0 = (double)(float)(c->f[10].d * c->f[10].d), v1 = (double)(float)(c->ps1[10] * c->ps1[10]); c->f[9].d = v0; c->ps1[9] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 10, 0, 0); } 
{ double v0 = (double)(float)(fma(c->f[8].d, c->f[8].d, c->f[9].d)), v1 = (double)(float)(fma(c->ps1[8], c->ps1[8], c->ps1[9])); c->f[11].d = v0; c->ps1[11] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 10, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[8].d); } 
{ double v0 = (double)(float)(c->f[11].d + c->ps1[9]), v1 = (double)(float)(c->ps1[9]); c->f[11].d = v0; c->ps1[11] = v1;  }
c->cr[0] = FCMP(c->f[11].d, c->f[7].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80293A28; }
c->f[7].d=c->ps1[7]=0x0.0p+0;
goto L_80293A80;
L_80293A28:
c->f[7].d=c->ps1[7]=0x0.0p+0;
c->cr[0] = FCMP(c->f[11].d, c->f[7].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80293A40; }
c->f[0].u = c->f[11].u;
goto L_80293A64;
L_80293A40:
{ double v = 1.0 / sqrt(c->f[11].d); c->f[10].d = v;  }
c->f[9].d=c->ps1[9]=0x1.0000000000000p-1;
c->f[7].d=c->ps1[7]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[10].d; c->f[10].d = v; c->ps1[10] = v;  }
{ double v = (double)(float)(c->f[10].d * c->f[10].d); c->f[8].d = v; c->ps1[8] = v;  }
{ double v = (double)(float)(c->f[9].d * c->f[10].d); c->f[9].d = v; c->ps1[9] = v;  }
{ double v = (double)(float)(-fma(c->f[11].d, c->f[8].d, -c->f[7].d)); c->f[7].d = v; c->ps1[7] = v;  }
{ double v = (double)(float)(c->f[9].d * c->f[7].d); c->f[7].d = v; c->ps1[7] = v;  }
c->f[0].u = c->f[7].u;
L_80293A64:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 8, 0, 0); }
{ double v = (double)(float)(c->f[0].d * c->f[11].d); c->f[7].d = v; c->ps1[7] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 9, 1, 0); }
{ double v0 = (double)(float)(c->f[8].d * c->f[0].d), v1 = (double)(float)(c->ps1[8] * c->f[0].d); c->f[8].d = v0; c->ps1[8] = v1;  }
{ double v0 = (double)(float)(c->f[9].d * c->f[0].d), v1 = (double)(float)(c->ps1[9] * c->f[0].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 8, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_80293A80:
c->f[9].d=c->ps1[9]=0x1.0000000000000p-1;
c->cr[0] = FCMP(c->f[7].d, c->f[9].d);
if ((!CRB(1))) { goto L_80293B10; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 8, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v0 = (double)(float)(c->f[8].d * c->f[8].d), v1 = (double)(float)(c->ps1[8] * c->ps1[8]); c->f[8].d = v0; c->ps1[8] = v1;  }
c->f[7].d=c->ps1[7]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[8].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[5], c->ps1[8])); c->f[10].d = v0; c->ps1[10] = v1;  }
{ double v = (double)(float)(c->f[7].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[10].d + c->ps1[8]), v1 = (double)(float)(c->ps1[8]); c->f[10].d = v0; c->ps1[10] = v1;  }
c->cr[0] = FCMP(c->f[10].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80293B2C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[10].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80293AD0; }
goto L_80293AF0;
L_80293AD0:
{ double v = 1.0 / sqrt(c->f[10].d); c->f[8].d = v;  }
c->f[7].d=c->ps1[7]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[8].d; c->f[8].d = v; c->ps1[8] = v;  }
{ double v = (double)(float)(c->f[8].d * c->f[8].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[7].d * c->f[8].d); c->f[7].d = v; c->ps1[7] = v;  }
{ double v = (double)(float)(-fma(c->f[10].d, c->f[5].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[7].d * c->f[0].d); c->f[10].d = v; c->ps1[10] = v;  }
L_80293AF0:
{ double v = (double)(float)(c->f[10].d * c->f[9].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[5].d * c->f[1].d), v1 = (double)(float)(c->ps1[5] * c->f[1].d); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[1].d), v1 = (double)(float)(c->ps1[0] * c->f[1].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 5, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
goto L_80293B2C;
L_80293B10:
c->f[0].d=c->ps1[0]=0x1.99999a0000000p-5;
c->cr[0] = FCMP(c->f[7].d, c->f[0].d);
if ((!CRB(0))) { goto L_80293B2C; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
L_80293B2C:
{ uint32_t ea = (c->r[4] + (uint32_t)4); psq_load(c, ea, 7, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[7].d * c->f[5].d), v1 = (double)(float)(c->ps1[7] * c->ps1[5]); c->f[7].d = v0; c->ps1[7] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 5, 0, 0); }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v0 = (double)(float)(fma(c->f[1].d, c->f[5].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[5], c->ps1[7])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[7]), v1 = (double)(float)(c->ps1[7]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_80293B70; }
c->f[2].d=c->ps1[2]=0x1.4000000000000p+3;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[2].d), v1 = (double)(float)(c->ps1[1] * c->f[2].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[2].d), v1 = (double)(float)(c->ps1[0] * c->f[2].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_80293B70:
c->f[3].d=c->ps1[3]=0x1.99999a0000000p-4;
;
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 7, 0, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[0].d + c->f[2].d), v1 = (double)(float)(c->ps1[0] + c->ps1[2]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[7].d + c->f[3].d), v1 = (double)(float)(c->ps1[7] + c->ps1[3]); c->f[7].d = v0; c->ps1[7] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 5, 1, 0); } 
{ double v0 = (double)(float)(c->f[7].d * c->f[7].d), v1 = (double)(float)(c->ps1[7] * c->ps1[7]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 2, 1, 0); } 
{ double v0 = (double)(float)(fma(c->f[6].d, c->f[6].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[6], c->ps1[6], c->ps1[1])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 7, 0, 0); } 
{ double v0 = (double)(float)(c->f[5].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80293C24; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80293BE8; }
c->f[4].u = c->f[5].u;
goto L_80293C0C;
L_80293BE8:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[4].u = c->f[0].u;
L_80293C0C:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[4].d), v1 = (double)(float)(c->ps1[1] * c->f[4].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[4].d), v1 = (double)(float)(c->ps1[0] * c->f[4].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); } 
L_80293C24:
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)32;
c->f[0].d=c->ps1[0]=0x1.47ae140000000p-7;
{ uint32_t ea = (c->r[3] + (uint32_t)412); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)416); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)420); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)416); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)416); STF32(ea, c->f[0].d); } 
c->lr = 0x80293C54u; fn_80293C64(c);
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_80293C64(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-208); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)212), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)192); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 26, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)96); ST64(ea, c->f[25].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_store(c, ea, 25, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[24].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 24, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[23].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 23, 0, 0); } 
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[31] = c->r[3];
;
{ uint32_t ea = (c->r[31] + (uint32_t)56); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)40); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[4].d); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(fma(c->f[2].d, c->f[2].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[2], c->ps1[1])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80293D58; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80293D1C; }
c->f[3].u = c->f[5].u;
goto L_80293D40;
L_80293D1C:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[3].u = c->f[0].u;
L_80293D40:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_80293D58:
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
c->lr = 0x80293D88u; fn_800AA4A0(c);
c->f[0].d=c->ps1[0]=0x1.47ae140000000p-6;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_80293DB0; }
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_80293DB0:
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 4, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[4].d + c->f[3].d), v1 = (double)(float)(c->ps1[4] + c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 2, 1, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(fma(c->f[26].d, c->f[26].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[26], c->ps1[26], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80293E50; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80293E14; }
c->f[30].u = c->f[4].u;
goto L_80293E38;
L_80293E14:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_80293E38:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_80293E50:
c->f[3].d=c->ps1[3]=0x0.0p+0;
;
c->f[2].d=c->ps1[2]=0x1.f400000000000p+8;
{ uint32_t ea = (c->r[1] + (uint32_t)40); STF32(ea, c->f[3].d); } 
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)76); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[4].d + c->f[1].d), v1 = (double)(float)(c->ps1[4] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)84); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[25].d = v; c->ps1[25] = v; }
{ double v0 = (double)(float)(fma(c->f[25].d, c->f[25].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[25], c->ps1[25], c->ps1[5])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80293F00; }
c->cr[0] = FCMP(c->f[4].d, c->f[3].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80293EC4; }
c->f[29].u = c->f[4].u;
goto L_80293EE8;
L_80293EC4:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_80293EE8:
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 0, 1, 0); } 
L_80293F00:
c->r[3] = c->r[1] + (uint32_t)32;
c->r[4] = c->r[1] + (uint32_t)20;
c->r[5] = c->r[1] + (uint32_t)44;
c->lr = 0x80293F10u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[24].d = v; c->ps1[24] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[24].d, c->f[24].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[24], c->ps1[24], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80293F94; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80293F58; }
c->f[28].u = c->f[4].u;
goto L_80293F7C;
L_80293F58:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[28].u = c->f[0].u;
L_80293F7C:
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[28].d), v1 = (double)(float)(c->ps1[1] * c->f[28].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[28].d), v1 = (double)(float)(c->ps1[0] * c->f[28].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 0, 1, 0); } 
L_80293F94:
c->r[3] = c->r[1] + (uint32_t)44;
c->r[4] = c->r[1] + (uint32_t)32;
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x80293FA4u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[23].d = v; c->ps1[23] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[23].d, c->f[23].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[23], c->ps1[23], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80294028; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80293FEC; }
c->f[27].u = c->f[4].u;
goto L_80294010;
L_80293FEC:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[27].u = c->f[0].u;
L_80294010:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[27].d), v1 = (double)(float)(c->ps1[1] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_80294028:
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)52); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[26].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 25, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[25].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 24, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[24].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 23, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[23].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)212));
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)208;
RET();
}
static void fn_8026264C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[4]=p32(RCMGetManager());
c->r[6] = LD16((c->r[31] + (uint32_t)8));
c->r[0] = LD8((c->r[31] + (uint32_t)10));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[6];
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0];
c->r[4] = LD16((c->r[3] + (uint32_t)38));
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[30] = r; }
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x8026268Cu; fn_8017E848(c);
c->r[0] = LD16(c->r[3]);
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[30];
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(0))) { goto L_802626E0; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802626B4u; fn_8017E848(c);
c->r[0] = LD16((c->r[3] + (uint32_t)6));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802626C8; }
c->r[30] = 0x0u;
goto L_802626FC;
L_802626C8:
c->r[3] = LD16((c->r[31] + (uint32_t)8));
c->r[0] = 0xFFFFFFFFu;
c->r[3] = c->r[3] + (uint32_t)-1;
ST8((c->r[31] + (uint32_t)10), c->r[0]); 
c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[3];
goto L_802626FC;
L_802626E0:
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[30]; SET_CR0(c->r[0]);
if ((!CRB(0))) { goto L_802626FC; }
c->r[3] = LD16((c->r[31] + (uint32_t)8));
c->r[0] = 0x1u;
c->r[3] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)10), c->r[0]); 
c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[3];
L_802626FC:
c->r[3] = c->r[30] & 0xFFFFu;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
struct Route{void*unused;const CrsData::SObject*row;u16 node;s8 step;u8 pad;float t;u8 changed;};
class Roaming final:public TMapObjHioNode,public StateObserver{
public:
 J3DAnmObjMaterial rotor;TVec3f home,center,acc,front;float radius,limit,angle;s16 phase;u8 kart,view;s16 count;
 Route *route;Route routeData;static J3DAnmTextureSRTKey *clip;
 explicit Roaming(const CrsData::SObject&r):TMapObjHioNode(r),route(&routeData),routeData{}{routeData.row=&r;createSoundMgr();}
 const char*getBmdFileName()override{return "/Objects/YoshiHeli.bmd";}
 void reset()override{
   resetObject();ResetState();clrObjFlagCheckItemHitting();clrAllCheckKartHitFlag();_58=0;rotor.resetFrame();
   radius=mObjData->mParam1;if(radius<=0)radius=10000;limit=20000;
   home=center=mPos;acc.zero();front.zero();angle=0;phase=0;
   route->node=0;route->step=1;route->t=0;route->changed=1;
 }
 bool routeReady()const{
   if(!mObjData||!IsPathMove()||!RCMGetCourse())return false;
   auto d=RCMGetCourse()->getCrsData();auto p=d?d->getPathData(mObjData->pathID):nullptr;
   return p&&p->pointCount>=2&&route->node<p->pointCount;
 }
 void loadAnimation()override{clip=nullptr;auto d=mModel.getModelData();if(d)if(auto p=ObjUtility::getPtrCourseArc((char*)"/Objects/YoshiHeli.btk"))J3DAnmObjMaterial::setupTexSRTAnmData(&clip,d,p);}
 void createModel(JKRSolidHeap*h,u32 n)override{if(!mModel.getModelData()||!mModel.createModel(h,n,0x200))return;rotor.setExModel(&mModel);if(clip)rotor.attach(clip);}
 void update()override{if(rotor.getAnmBase())rotor.anmFrameProc();GeographyObj::update();}
 void InitExec()override{switch(getState()){case 0:count=0;mVel.zero();break;case 1:angle=0;acc.zero();break;}}
 template<void(*Func)(CPU*)> __attribute__((noinline)) void step(){
    alignas(16) u8 stack[512];CPU c={};c.r[1]=p32(stack+sizeof(stack)-32);c.r[3]=p32(this);Func(&c);
 }
 void MoveExec()override{
   switch(getState()){
    case 0: if(RCMGetManager())step<fn_802933F0>();break;
    case 1: if(routeReady())step<fn_8029358C>();break;
    case 2: step<fn_80293718>();break;
   }
 }
 void calc()override{
   ExecuteState();mPos=center;mPos.y+=500.f*JMASinShort(phase);phase=u16(phase)+250;
   rotor.update();if(mSoundMgr)mSoundMgr->setSe(0x40062u);
 }
};
static_assert(__builtin_offsetof(Roaming,rotor)==0x158&&__builtin_offsetof(Roaming,center)==0x184&&__builtin_offsetof(Roaming,front)==0x19c&&__builtin_offsetof(Roaming,route)==0x1bc);
J3DAnmTextureSRTKey *Roaming::clip=nullptr;
#undef R
#undef RET
#undef ROTL
#undef SET_CR0
#undef SET_CRB
#undef CRB
#undef GCN_CLZ32
}
GeographyObj *ddNewRetailRoamingYoshiHeli(const CrsData::SObject&r){return new ddRoamingHeli::Roaming(r);}

// Original GP/TT Pakkun, its independent head hit volume, and thunder list.
// Arms for stands, target switching, attack, return and damage are specialised
// at build time from the eight known PAL control/math sections.
#include "Shiraiwa/SiUtil.h"
#include "Sato/ItemThunder.h"
#include "Sato/StateObserver.h"
#include "JSystem/JKernel/JKRDisposer.h"
#include "Yamamoto/kartCtrl.h"
GeographyObj *ddGeoCreateSub(unsigned);
namespace ddPakkun {
static bool invertPlacement(const Mtx m,Mtx out){
    float a=m[0][0],b=m[0][1],c=m[0][2],d=m[1][0],e=m[1][1],f=m[1][2],g=m[2][0],h=m[2][1],i=m[2][2];
    float C[3][3]={{e*i-f*h,c*h-b*i,b*f-c*e},{f*g-d*i,a*i-c*g,c*d-a*f},{d*h-e*g,b*g-a*h,a*e-b*d}};
    const float det=a*C[0][0]+b*C[1][0]+c*C[2][0];if(!det)return false;
    for(int j=0;j<3;j++){for(int k=0;k<3;k++)out[j][k]=C[j][k]/det;
        out[j][3]=-(out[j][0]*m[0][3]+out[j][1]*m[1][3]+out[j][2]*m[2][3]);}
    return true;
}
using namespace ddRoamingHeli;
using JGeometry::TVec3f;
static unsigned char anmMap[6]={0,0,1,0,2,0};
static float worldUp[3]={0,1,0};
static void fn_800A9774(CPU*c){PSMTXConcat(p<float[4]>(c->r[3]),p<float[4]>(c->r[4]),p<float[4]>(c->r[5]));}
static void fn_80233BE0(CPU*c){p<AnmControlTrans>(c->r[3])->changeBlendAnm(c->r[4],c->r[5],c->r[6]);}
static void fn_80258EC4(CPU*c){c->r[3]=p<TAnmPlayer>(c->r[3])->isCurAnmReachEnd();}
static void fn_80267650(CPU*c){c->r[3]=SiUtil::searchNearKartCircle(*p<TVec3f>(c->r[3]),float(c->f[1].d));}
#define CRB(n) ((c->cr[(n)>>2]>>(3-((n)&3)))&1)
#define SET_CRB(n,v) do{int bit=3-((n)&3);c->cr[(n)>>2]=(c->cr[(n)>>2]&~(1<<bit))|((v)<<bit);}while(0)
#define SET_CR0(v) (c->cr[0]=CMPS((int32_t)(v),0))
#define ROTL(x,n) (((uint32_t)(x)<<(n))|((uint32_t)(x)>>((32-(n))&31)))
#define RET() return
static void fn_8028D0F8(CPU*);
static void fn_8028D21C(CPU*);
static void fn_8028D31C(CPU*);
static void fn_8028D3C4(CPU*);
static void fn_8028D584(CPU*);
static void fn_8028DBF4(CPU*);
static void fn_8028DCE4(CPU*);
static void fn_8028D0F8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x8028D110u; fn_8028DBF4(c);
c->r[4] = LD32((c->r[31] + (uint32_t)580));
c->r[0] = 0x0u;
c->r[3] = LD8((c->r[4] + (uint32_t)332));
c->cr[0] = CMPU(c->r[3], 0x0u);
ST8((c->r[4] + (uint32_t)332), c->r[0]); 
if ((CRB(2))) { goto L_8028D170; }
ST16((c->r[31] + (uint32_t)410), c->r[0]); 
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x4u;
c->lr = 0x8028D138u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)388));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_8028D170; }
ST8((c->r[31] + (uint32_t)401), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)400), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)398));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)398), c->r[0]); 
L_8028D170:
{ uint32_t ea = (c->r[31] + (uint32_t)412); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[3] = c->r[31] + (uint32_t)4;
c->lr = 0x8028D17Cu; fn_80267650(c);
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[3];
c->cr[0] = CMPS((int32_t)c->r[0], -1);
if ((CRB(2))) { goto L_8028D1D0; }
ST16((c->r[31] + (uint32_t)420), c->r[3]); 
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x1u;
c->lr = 0x8028D198u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)388));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)1));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_8028D1D0; }
ST8((c->r[31] + (uint32_t)401), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)400), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)398));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)398), c->r[0]); 
L_8028D1D0:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_8028D21C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x8028D234u; fn_8028DBF4(c);
c->r[4] = LD32((c->r[31] + (uint32_t)580));
c->r[0] = 0x0u;
c->r[3] = LD8((c->r[4] + (uint32_t)332));
c->cr[0] = CMPU(c->r[3], 0x0u);
ST8((c->r[4] + (uint32_t)332), c->r[0]); 
if ((CRB(2))) { goto L_8028D294; }
ST16((c->r[31] + (uint32_t)410), c->r[0]); 
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x4u;
c->lr = 0x8028D25Cu; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)388));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_8028D294; }
ST8((c->r[31] + (uint32_t)401), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)400), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)398));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)398), c->r[0]); 
L_8028D294:
c->r[3] = LDS16((c->r[31] + (uint32_t)420));
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x8028D2A0u; fn_8022581C(c);
c->f[1].d=c->ps1[1]=0x1.0000000000000p+1;
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x8028D2B0u; fn_8028D584(c);
c->r[3] = c->r[31] + (uint32_t)384;
c->lr = 0x8028D2B8u; fn_80258EC4(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8028D304; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x3u;
c->lr = 0x8028D2CCu; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)388));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)3));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_8028D304; }
ST8((c->r[31] + (uint32_t)401), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)400), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)398));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)398), c->r[0]); 
L_8028D304:
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_8028D31C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x8028D334u; fn_8028DBF4(c);
c->r[3] = LDS16((c->r[31] + (uint32_t)420));
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x8028D340u; fn_8022581C(c);
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x8028D350u; fn_8028D584(c);
c->r[3] = LD32((c->r[31] + (uint32_t)340));
c->r[0]=60;
c->cr[0] = CMPU(c->r[3], c->r[0]);
if ((!CRB(1))) { goto L_8028D3A4; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x1u;
c->lr = 0x8028D36Cu; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)388));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)1));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_8028D3A4; }
ST8((c->r[31] + (uint32_t)401), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)400), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)398));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)398), c->r[0]); 
L_8028D3A4:
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_8028D3C4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
ST32((c->r[1] + (uint32_t)44), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = LDS16((c->r[3] + (uint32_t)422));
c->r[0] = c->r[3] + (uint32_t)1;
ST16((c->r[31] + (uint32_t)422), c->r[0]); 
c->r[3] = LDS16((c->r[31] + (uint32_t)422));
c->r[0]=30;
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(1))) { goto L_8028D45C; }
c->r[0] = 0x0u;
c->r[3] = c->r[31] + (uint32_t)4;
ST16((c->r[31] + (uint32_t)422), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)412); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->lr = 0x8028D408u; fn_80267650(c);
ST16((c->r[31] + (uint32_t)420), c->r[3]); 
c->r[0] = LDS16((c->r[31] + (uint32_t)420));
c->cr[0] = CMPS((int32_t)c->r[0], -1);
if ((!CRB(2))) { goto L_8028D45C; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x0u;
c->lr = 0x8028D424u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)388));
c->r[5]=0;
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_8028D570; }
ST8((c->r[31] + (uint32_t)401), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)400), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)398));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)398), c->r[0]); 
goto L_8028D570;
L_8028D45C:
c->r[3] = c->r[31];
c->lr = 0x8028D464u; fn_8028DBF4(c);
c->r[3] = LDS16((c->r[31] + (uint32_t)420));
c->r[4] = c->r[1] + (uint32_t)20;
c->lr = 0x8028D470u; fn_8022581C(c);
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)20;
c->lr = 0x8028D480u; fn_8028D584(c);
{ uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->r[3]=p32(RCMGetManager());
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 2, 0, 0); } 
c->r[3] = LD32((c->r[3] + (uint32_t)56));
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = LD32((c->r[3] + (uint32_t)8));
{ double v = (double)(float)(c->f[1].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = CMPS((int32_t)c->r[0], 1);
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
if ((CRB(2))) { goto L_8028D520; }
{ uint32_t ea = (c->r[31] + (uint32_t)416); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_8028D520; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x2u;
c->lr = 0x8028D4E4u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)388));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)2));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_8028D570; }
ST8((c->r[31] + (uint32_t)401), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)400), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)398));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)398), c->r[0]); 
goto L_8028D570;
L_8028D520:
{ uint32_t ea = (c->r[31] + (uint32_t)412); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8028D570; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x0u;
c->lr = 0x8028D53Cu; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)388));
c->r[5]=0;
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_8028D570; }
ST8((c->r[31] + (uint32_t)401), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)400), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)398));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)398), c->r[0]); 
L_8028D570:
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->r[31] = LD32((c->r[1] + (uint32_t)44));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_8028D584(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-208); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)212), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)192); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)176); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[28].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 28, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)128); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)112); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_store(c, ea, 26, 0, 0); } 
ST32((c->r[1] + (uint32_t)108), c->r[31]); 
c->r[31] = c->r[3];
;
{ uint32_t ea = (c->r[31] + (uint32_t)424); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 4, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)428); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[31] + (uint32_t)432); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 2, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 3, 0, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[2].d), v1 = (double)(float)(c->ps1[4] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[5].d - c->f[3].d), v1 = (double)(float)(c->ps1[5] - c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 2, 1, 0); } 
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); double v = LDF32(ea); c->f[7].d = v; c->ps1[7] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(fma(c->f[7].d, c->f[7].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[7], c->ps1[7], c->ps1[2])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8028D680; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8028D644; }
c->f[6].u = c->f[5].u;
goto L_8028D668;
L_8028D644:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[6].u = c->f[0].u;
L_8028D668:
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[6].d), v1 = (double)(float)(c->ps1[2] * c->f[6].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[6].d), v1 = (double)(float)(c->ps1[0] * c->f[6].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 0, 1, 0); } 
L_8028D680:
{ uint32_t ea = (c->r[1] + (uint32_t)84); psq_load(c, ea, 7, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 6, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[7].d * c->f[6].d), v1 = (double)(float)(c->ps1[7] * c->ps1[6]); c->f[7].d = v0; c->ps1[7] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 2, 1, 0); }
{ double v0 = (double)(float)(c->f[5].d - c->f[0].d), v1 = (double)(float)(c->ps1[5] - c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(fma(c->f[5].d, c->f[0].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[0], c->ps1[7])); c->f[6].d = v0; c->ps1[6] = v1;  }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 4, 0, 0); } 
{ double v0 = (double)(float)(c->f[6].d + c->ps1[7]), v1 = (double)(float)(c->ps1[7]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 2, 1, 0); } 
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
if ((!CRB(1))) { goto L_8028D6C8; }
c->f[26].d=c->ps1[26]=0x1.47ae140000000p-6;
goto L_8028D6CC;
L_8028D6C8:
c->f[26].d=c->ps1[26]=0x1.99999a0000000p-4;
L_8028D6CC:
{ double v = (double)(float)(c->f[26].d * c->f[1].d); c->f[26].d = v; c->ps1[26] = v;  }
c->r[3] = c->r[1] + (uint32_t)56;
c->lr = 0x8028D6D8u; fn_800AA4A0(c);
c->cr[0] = FCMP(c->f[1].d, c->f[26].d);
if ((!CRB(1))) { goto L_8028D760; }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)64); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[29].d, c->f[29].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[29], c->ps1[29], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8028D760; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8028D724; }
goto L_8028D744;
L_8028D724:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[4].d = v; c->ps1[4] = v;  }
L_8028D744:
{ double v = (double)(float)(c->f[4].d * c->f[26].d); c->f[31].d = v; c->ps1[31] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 0, 1, 0); } 
L_8028D760:
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 1, 1, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 4, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 3, 0, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ double v0 = (double)(float)(c->f[4].d + c->f[3].d), v1 = (double)(float)(c->ps1[4] + c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_store(c, ea, 2, 1, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_store(c, ea, 3, 0, 0); } 
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8028D804; }
c->r[0]=1;
c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8028D7D8; }
c->f[1].d=c->ps1[1]=0x0.0p+0;
;
c->r[0] = 0x1u;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[3]=p32(worldUp);STF32(c->r[3],0.f);
{ uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[1].d); } 
;
L_8028D7D8:
;
c->r[4] = c->r[1] + (uint32_t)68;
c->r[3]=p32(worldUp);
c->r[5] = c->r[1] + (uint32_t)32;
c->lr = 0x8028D7ECu; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)68;
c->f[1].d=c->ps1[1]=0x1.47ae140000000p-7;
c->r[5] = c->r[3];
c->r[4] = c->r[1] + (uint32_t)32;
c->lr = 0x8028D800u; fn_80026A1C(c);
goto L_8028D81C;
L_8028D804:
{ uint32_t ea = (c->r[1] + (uint32_t)44); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)48); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)68); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); STF32(ea, c->f[0].d); } 
L_8028D81C:
c->f[2].d=c->ps1[2]=0x0.0p+0;
;
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)72); STF32(ea, c->f[2].d); } 
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 3, 0, 0); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[27].d, c->f[27].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[27], c->ps1[27], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8028D8A4; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8028D868; }
c->f[30].u = c->f[4].u;
goto L_8028D88C;
L_8028D868:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_8028D88C:
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
L_8028D8A4:
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = c->r[1] + (uint32_t)8;
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->r[4] = c->r[1] + (uint32_t)68;
{ uint32_t ea = (c->r[31] + (uint32_t)424); STF32(ea, c->f[0].d); } 
c->r[5] = c->r[1] + (uint32_t)20;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)428); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)432); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
c->lr = 0x8028D8E0u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[31] + (uint32_t)436;
c->r[5] = c->r[4];
c->r[3] = c->r[31] + (uint32_t)484;
{ uint32_t ea = (c->r[31] + (uint32_t)436); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)452); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)468); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)440); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)456); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)472); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)444); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)460); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)476); STF32(ea, c->f[0].d); } 
c->lr = 0x8028D938u; fn_800A9774(c);
{ uint32_t ea = (c->r[1] + (uint32_t)200); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)192); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)184); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)176); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[26].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)212));
c->r[31] = LD32((c->r[1] + (uint32_t)108));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)208;
RET();
}
static void fn_8028DBF4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[0] = LD32((c->r[3] + (uint32_t)236));
c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8028DC84; }
c->r[3] = LD32((c->r[31] + (uint32_t)276));
c->r[0] = LD32((c->r[3] + (uint32_t)124));
c->cr[0] = CMPS((int32_t)c->r[0], 10);
if ((CRB(2))) { goto L_8028DC84; }
if ((!CRB(0))) { goto L_8028DC48; }
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) { goto L_8028DC3C; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_8028DC50; }
goto L_8028DC84;
L_8028DC3C:
c->cr[0] = CMPS((int32_t)c->r[0], 7);
if ((!CRB(0))) { goto L_8028DC50; }
goto L_8028DC84;
L_8028DC48:
c->cr[0] = CMPS((int32_t)c->r[0], 12);
if ((!CRB(0))) { goto L_8028DC84; }
L_8028DC50:
c->r[0] = 0x0u;
ST16((c->r[31] + (uint32_t)410), c->r[0]); 
c->r[3] = LD32((c->r[31] + (uint32_t)288));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_8028DC78; }
c->r[4] = 0x2u;
c->r[5] = 0x1u;
c->r[6] = 0x1u;
c->lr = 0x8028DC78u; fn_80233BE0(c);
L_8028DC78:
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x4u;
c->lr = 0x8028DC84u; fn_80235E54(c);
L_8028DC84:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_8028DCE4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)340));
c->r[0] = LD16((c->r[31] + (uint32_t)408));
c->cr[0] = CMPU(c->r[3], c->r[0]);
if ((!CRB(1))) { goto L_8028DD48; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x0u;
c->lr = 0x8028DD14u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)388));
c->r[5]=0;
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_8028DD48; }
ST8((c->r[31] + (uint32_t)401), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)400), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)398));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)398), c->r[0]); 
L_8028DD48:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
#undef RET
#undef ROTL
#undef SET_CR0
#undef SET_CRB
#undef CRB
struct Plant;
class Supervisor final:public GeoObjSupervisor {
public:
 static Supervisor* cur;JSUList<Plant> plants;
 Supervisor(){plants.initiate();ItemThunder::entrySuperVisor(this);}
 ~Supervisor()override{if(cur==this)cur=nullptr;}
 void reset()override{}void calc()override{}void thunderDownAll()override;
};
Supervisor *Supervisor::cur=nullptr;
struct Jaw final:TMapObjHioNode {
 alignas(4) bool hit=false;Plant *owner=nullptr;
 Jaw():TMapObjHioNode(0xe81){}
 const char *getShadowBmdFileName()override{return "/Objects/PakkunShadow.bmd";}
 void reset()override{resetObject();hit=false;
    if(!RCMGetManager()->isRaceModeTA()){setObjFlagCheckItemHitting();setAllCheckKartHitFlag();_58=0x12;}
    else{clrObjFlagCheckItemHitting();clrAllCheckKartHitFlag();_58=0;}
 }
 void doKartColCallBack(int k)override{if(auto b=GetKartCtrl()->getKartBody(k))if(b->mCarStatus&0x40000)hit=true;}
 void calc()override{
    if(tstItemHitting()&&mColItemObj){
        int k=mColItemObj->getKind();if((k>=0&&k<=2)||(k>=7&&k<=9)||k==11)hit=true;
    }
    if(mShadowMdl)moveShadowModel();
 }
 void createColModel(J3DModelData*)override{createBoundsSphere(85.f,mScale.y);}
 void getKartThrowDirPow(TVec3f *out,float*,int)override;
};
struct Plant final:TMapObjHioNode,StateObserver,JKRDisposer {
 JSULink<Plant> link;TAnmPlayer player;
 u16 duration,delay;float range,bite;s16 target,scan;TVec3f facing;
 Mtx steer,baseInv,scaledInv;Jaw *jaw;bool ready=false;
 static TAnmInfo clips[3];
 Plant(const CrsData::SObject&o):TMapObjHioNode(o),link(this),jaw(nullptr){
    if(!mAnmCtrl)mAnmCtrl=new AnmController;createSoundMgr();TAnmPlayer::resetAnimations(clips,3);
    if(!Supervisor::cur)Supervisor::cur=new Supervisor;
    if(Supervisor::cur)Supervisor::cur->plants.append(&link);
    // 8028CAC4 -> 801F1A00: generated-contact list, not normal draw list.
    auto g=GetGeoObjMgr();jaw=g?static_cast<Jaw*>(ddGeoCreateSub(0xe81)):nullptr;
    if(jaw){g->contactLists[2].append(&jaw->mObjLink);jaw->createColModel(nullptr);}
    if(jaw)jaw->owner=this;PSMTXIdentity(steer);
 }
 const char*getBmdFileName()override{return "/Objects/Pakkun.bmd";}
 u32 getSoundID()const override{return 0x10056;}
 GeoObjSupervisor*getSupervisor()override{return Supervisor::cur;}
 void loadAnimation()override{auto d=mModel.getModelData();if(!d)return;
    for(auto &c:clips)if(!ObjUtility::getPtrCourseArc((char*)c.mBckName))return;
    TAnmPlayer::loadAnimations(clips,3,d,ResMgr::mcArcCourse);
 }
 static Plant* active(J3DModel *m){return m&&m->getUserArea()?reinterpret_cast<Plant*>(reinterpret_cast<ExModel*>(m->getUserArea())->_14):nullptr;}
 static bool stalk(J3DJoint *j,int pass){auto m=j3dSys._38;auto o=active(m);
    if(!pass&&o){Mtx a;auto dst=m->getAnmMtx(j->mJointIdx);PSMTXCopy(dst,a);
        a[0][3]=a[1][3]=a[2][3]=0;PSMTXConcat(o->steer,a,a);
        for(int i=0;i<3;i++)a[i][3]=dst[i][3];
        auto primary=o->mModel.getModel();if(primary)PSMTXCopy(a,primary->getAnmMtx(j->mJointIdx));
        PSMTXCopy(a,dst);PSMTXCopy(a,J3DSys::mCurrentMtx);
    }return true;
 }
 static bool head(J3DJoint *j,int pass){auto m=j3dSys._38;auto o=active(m);
    if(!pass&&o&&o->jaw){auto dst=m->getAnmMtx(j->mJointIdx);TVec3f local(73,0,-6),world;
        PSMTXMultVec(dst,&local,&world);o->jaw->mVel.sub(world,o->jaw->mPos);o->jaw->mPos=world;
    }return true;
 }
 void createModel(JKRSolidHeap*h,u32 n)override{
    auto d=mModel.getModelData();if(!d||!mModel.createModel(h,n,0))return;
    mModel._14=reinterpret_cast<u32*>(this);auto names=d->getJointName();
    if(names){auto bind=[&](const char*s,auto cb){auto i=names->getIndex(s);if(i>=0&&unsigned(i)<d->getJointNum())d->getJointNodePointer(i)->setCallBack(cb);};
        bind("skil_root",stalk);if(!RCMGetManager()->isRaceModeTA())bind("kuki_4",head);
    }
    for(auto &c:clips)if(!c.mTransAnm||!c.mCalcAnm)return;
    if(mAnmCtrl){TAnmPlayer::registAnimations(mAnmCtrl,&mModel,clips,3);ready=true;}
 }
 void createColModel(J3DModelData*)override{createBoundsCylinder(90.f,200.f,mScale.x);}
 void reset()override{
    resetObject();ResetState();setObjFlagCheckItemHitting();setAllCheckKartHitFlag();_58=1;
    if(ready){mAnmCtrl->Reset();player.init(mAnmCtrl,clips,3);if(auto r=getGeoRnd())SiUtil::setRandomStartFrame(mAnmCtrl->getFrameCtrl(0),r);}
    duration=u16(mObjData->mParam1);if(!duration)duration=300;
    range=mObjData->mParam2>0?float(mObjData->mParam2):2500.f;bite=mObjData->mParam3>0?float(mObjData->mParam3):1500.f;
    mRotMtx.getZDir(facing);PSMTXCopy(mRotMtx,steer);PSMTXIdentity(baseInv);invertPlacement(mRotMtx,baseInv);PSMTXConcat(baseInv,steer,steer);
    target=-1;scan=delay=0;invertPlacement(mRotMtx,scaledInv);if(mScale.x&&mScale.y&&mScale.z){Mtx invScale;PSMTXScale(invScale,1/mScale.x,1/mScale.y,1/mScale.z);PSMTXConcat(scaledInv,invScale,scaledInv);}
    if(jaw){jaw->mScale=mScale;if(jaw->mBounds&&jaw->mBounds[0])jaw->mBounds[0]->setScale(mScale);}
 }
 void doKartColCallBack(int k)override{if(auto b=GetKartCtrl()->getKartBody(k))if(b->mCarStatus&0x40000){
    delay=0;if(mAnmCtrl&&mAnmCtrl->mTrans)mAnmCtrl->mTrans->changeBlendAnm(2,1,1);setState(4);}
 }
 template<void(*F)(CPU*)> __attribute__((noinline)) void run(){alignas(16) u8 stk[640];CPU c={};c.r[1]=p32(stk+sizeof(stk)-32);c.r[3]=p32(this);F(&c);}
 void calc()override{if(!ready||!jaw)return;ExecuteState();player.update();}
 void InitExec()override{
    switch(getState()){
     case 0:mGeoObjFlag&=~0x20u;target=-1;break;
     case 1:if(mSoundMgr)mSoundMgr->setSe(0x40058);break;
     case 3:scan=0;break;
     case 4:duration=u16(mObjData->mParam1+delay);if(mSoundMgr)mSoundMgr->setSe(0x4007e);break;
    }
 }
 void MoveExec()override{if(!ready||!jaw)return;
    switch(getState()){case 0:run<fn_8028D0F8>();break;case 1:run<fn_8028D21C>();break;case 2:run<fn_8028D31C>();break;case 3:run<fn_8028D3C4>();break;case 4:run<fn_8028DCE4>();break;}
 }
};
TAnmInfo Plant::clips[3]={
 {"/Objects/Pakkun_wait.bca",nullptr,nullptr,2,10,0,1,0},
 {"/Objects/Pakkun_attack.bca",nullptr,nullptr,0,10,0,0,0},
 {"/Objects/Pakkun_damage.bca",nullptr,nullptr,2,30,0,0,0}
};
static_assert(__builtin_offsetof(Plant,player)==0x180&&__builtin_offsetof(Plant,steer)==0x1b4&&__builtin_offsetof(Plant,jaw)==0x244&&__builtin_offsetof(Jaw,hit)==0x14c);
void Jaw::getKartThrowDirPow(TVec3f *out,float*,int){
 if(!out||!owner)return;out->sub(mPos,owner->mPos);out->y=0;
 if(out->squared()<=32*0x1p-23f){*out=mVel;out->y=0;if(out->squared()<=32*0x1p-23f)out->set(1,0,0);}
 out->normalize();
}
void Supervisor::thunderDownAll(){
 for(JSUListIterator<Plant> it(plants.getFirst());it.isAvailable();++it){
    Plant &plant=*it.getObject();auto r=plant.getGeoRnd();if(!r)continue;u32 bits=(r->getRandom()>>9)|0x3f800000;float uniform;__builtin_memcpy(&uniform,&bits,4);
    plant.delay=u16((uniform-1.f)*30.f);plant.setState(4);
    if(plant.ready&&plant.player.getCurAnmNumber()!=2){plant.player._11=2;plant.player._10=1;plant.player._e|=1;}
 }
}
}
GeographyObj*ddNewRetailPakkun(const CrsData::SObject&r){return new ddPakkun::Plant(r);}
GeographyObj*ddNewRetailPakkunHead(){return new ddPakkun::Jaw;}

// Peach Beach Cataquack (0xd4a), its collision responses and TPathWalk
// rotation/ground/path logic. Not instantiated if the game filters it in TT.
#include "Shiraiwa/Coord3D.h"
namespace ddPoihana {
using namespace ddRoamingHeli;
using JGeometry::TVec3f;
static float zeroVec[3]={0,1,0};static const float eps=0x1p-23f;
static const u8 anmMap[8]={0,1,1,1,2,0,0,0};
static TAnmInfo clips[3]={
 {"/Objects/Poihana1_wait.bck",nullptr,nullptr,2,0,0,-1,0},
 {"/Objects/Poihana1_damage.bck",nullptr,nullptr,2,0,0,-1,0},
 {"/Objects/Poihana1_throw.bck",nullptr,nullptr,2,0,1,-1,0}
};
#define R(n) c->r[n]
#define V(n) p<TVec3f>(R(n))
#define F(n) float(c->f[n].d)
#define CRB(n) ((c->cr[(n)>>2]>>(3-((n)&3)))&1)
#define SET_CRB(n,v) do{int bit=3-((n)&3);c->cr[(n)>>2]=(c->cr[(n)>>2]&~(1<<bit))|((v)<<bit);}while(0)
#define SET_CR0(v) (c->cr[0]=CMPS((int32_t)(v),0))
#define ROTL(x,n) (((uint32_t)(x)<<(n))|((uint32_t)(x)>>((32-(n))&31)))
#define RET() return
#define GET_CR() ((uint32_t(c->cr[0])<<28)|(uint32_t(c->cr[1])<<24)|(uint32_t(c->cr[2])<<20)|(uint32_t(c->cr[3])<<16)|(uint32_t(c->cr[4])<<12)|(uint32_t(c->cr[5])<<8)|(uint32_t(c->cr[6])<<4)|c->cr[7])
static int FCTIWZ(double x){if(x>=2147483647.0)return 2147483647;if(!(x>=-2147483648.0))return (-2147483647-1);return int(x);}
static void playSe(CPU*c){if(R(3))p<GameAudio::ObjectSoundMgr>(R(3))->setSe(R(4));}
static void fn_80026AE0(CPU*c){c->f[1].d=JMAAtan2Radian(F(1),F(2));}
static void fn_800A9714(CPU*c){PSMTXIdentity(p<float[4]>(R(3)));}
static void fn_800A9774(CPU*c){PSMTXConcat(p<float[4]>(R(3)),p<float[4]>(R(4)),p<float[4]>(R(5)));}
static void fn_800AA594(CPU*c){PSQUATMultiply(p<Quaternion>(R(3)),p<Quaternion>(R(4)),p<Quaternion>(R(5)));}
static void fn_800AA5F0(CPU*c){PSQUATScale(p<Quaternion>(R(3)),p<Quaternion>(R(4)),F(1));}
static void fn_800AA60C(CPU*c){c->f[1].d=PSQUATDotProduct(p<Quaternion>(R(3)),p<Quaternion>(R(4)));}
static void fn_800FF554(CPU*c){R(3)=c->f[1].d>0?(c->f[1].d>=4294967295.?0xffffffffu:uint32_t(c->f[1].d)):0;}
static void fn_8010B9EC(CPU*c){c->f[1].d=__builtin_cos(c->f[1].d);}
static void fn_8010BF54(CPU*c){c->f[1].d=__builtin_sin(c->f[1].d);}
static void fn_8017EA48(CPU*c){new(p<void>(R(3))) CrsGround(p<Course>(R(4)));}
static void fn_8017EB2C(CPU*c){p<CrsGround>(R(3))->search(*V(4));}
static void fn_8017EB5C(CPU*c){p<CrsGround>(R(3))->search(*V(4),*V(5));}
static void fn_80180370(CPU*c){c->f[1].d=p<CrsGround>(R(3))->getHeight();}
static void fn_80180378(CPU*c){p<CrsGround>(R(3))->getNormal(V(4));}
static void fn_80180748(CPU*c){c->f[1].d=p<CrsGround>(R(3))->getWaterHeight();}
static void fn_801807D4(CPU*c){c->f[1].d=p<CrsGround>(R(3))->getWallNormal(V(4),V(5));}
static void fn_801F6FE4(CPU*c){p<GeographyObj>(R(3))->resetObject();}
static void fn_801F7D54(CPU*c){p<GeographyObj>(R(3))->setColObjPos(*V(4),R(5));}
static void fn_801F8228(CPU*c){p<ItemColReaction>(R(3))->setFlg(R(4),R(5));}
static void fn_80200894(CPU*c){p<JGeometry::TRot3f>(R(3))->setRotate(*V(4),F(1));}
static void fn_8022592C(CPU*c){GetKartCtrl()->GetBodyVel(R(3),V(4));}
static void fn_80235E40(CPU*c){p<StateObserver>(R(3))->ResetState();}
static void fn_8024B230(CPU*c){p<TFreeRotate>(R(3))->init(p<JGeometry::TPos3f>(R(4)));}
static void fn_8024B290(CPU*c){p<JGeometry::TRot3f>(R(3))->getQuat(*p<JGeometry::TQuat4f>(R(4)));}
static void fn_80258B18(CPU*c){p<TAnmPlayer>(R(3))->init(p<AnmController>(R(4)),p<TAnmInfo>(R(5)),R(6));}
static void fn_80266F14(CPU*c){R(3)=SiUtil::checkPassFrame(F(1),F(2),F(3));}
static void fn_802674C0(CPU*c){c->f[1].d=SiUtil::getNormalRange(F(1),F(2),F(3));}
static void fn_8025FEE0(CPU*);
static void fn_802601C4(CPU*);
static void fn_8026042C(CPU*);
static void fn_80260440(CPU*);
static void fn_80260450(CPU*);
static void fn_80260474(CPU*);
static void fn_802604DC(CPU*);
static void fn_802606A8(CPU*);
static void fn_8026079C(CPU*);
static void fn_8026088C(CPU*);
static void fn_802609B4(CPU*);
static void fn_80260A30(CPU*);
static void fn_80260D64(CPU*);
static void fn_80260E88(CPU*);
static void fn_80260FA8(CPU*);
static void fn_80261078(CPU*);
static void fn_802610F4(CPU*);
static void fn_8026110C(CPU*);
static void fn_802612F4(CPU*);
static void fn_80261304(CPU*);
static void fn_80261378(CPU*);
static void fn_80261450(CPU*);
static void fn_8026190C(CPU*);
static void fn_80261A10(CPU*);
static void fn_80261B8C(CPU*);
static void fn_80261EF8(CPU*);
static void fn_802620D8(CPU*);
static void fn_8026264C(CPU*);
static void fn_8026262C(CPU*);
static void fn_80262A90(CPU*);
static void fn_80262CCC(CPU*);
static void fn_80262D30(CPU*);
static void fn_80262E40(CPU*);
static void fn_80262E78(CPU*);
static void fn_80262EB8(CPU*);
static void fn_80262FDC(CPU*);
static void fn_80263268(CPU*);
static void fn_802633B4(CPU*);
static void fn_802634A8(CPU*);
static void fn_802634F0(CPU*);
static void fn_8024B544(CPU*);
static void fn_8024B6D4(CPU*);
static void fn_8024B914(CPU*);
static void fn_8024B974(CPU*);
static void fn_8024BB58(CPU*);
static void fn_8024BB9C(CPU*);
static void fn_8024BE6C(CPU*);
static void fn_8024BEA0(CPU*);
static void fn_8025FEE0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
ST32((c->r[1] + (uint32_t)60), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x8025FEF8u; fn_801F6FE4(c);
c->r[3] = 0xEu;
c->r[0] = 0xFFFFFFFFu;
ST32((c->r[31] + (uint32_t)88), c->r[3]); 
c->r[3] = c->r[31] + (uint32_t)332;
ST32((c->r[31] + (uint32_t)240), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)236));
c->r[0] = c->r[0] | 0x2u;
ST32((c->r[31] + (uint32_t)236), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)236));
c->r[0] = c->r[0] & 0xFFFFFFFEu;
ST32((c->r[31] + (uint32_t)236), c->r[0]); 
c->lr = 0x8025FF28u; fn_80235E40(c);
;
c->r[4] = LD32((c->r[31] + (uint32_t)288));
c->r[5]=p32(clips);
c->r[6] = 0x3u;
c->r[3] = c->r[31] + (uint32_t)416;
c->lr = 0x8025FF40u; fn_80258B18(c);
c->r[3] = LDS16((c->r[31] + (uint32_t)398));
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)24), c->r[0]); 
c->r[0] = 0x0u;
c->r[3] = c->r[3] ^ 0x80000000u;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)28), c->r[3]); 
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)408); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)404); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)397), c->r[0]); 
c->r[3] = LD32((c->r[31] + (uint32_t)232));
c->r[0] = LDS16((c->r[3] + (uint32_t)48));
c->r[0] = c->r[0] & 0xFFFFu;
c->cr[0] = CMPU(c->r[0], 0x4u);
if ((CRB(0))) { goto L_8025FF8C; }
c->r[0] = 0x0u;
L_8025FF8C:
c->r[3] = c->r[0] & 0xFFFFu;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)36), c->r[3]); 
c->f[1].d=0x1.0000000000000p+52;
ST32((c->r[1] + (uint32_t)32), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)408); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)232));
c->r[0] = LDS16((c->r[3] + (uint32_t)50));
ST32((c->r[31] + (uint32_t)592), c->r[0]); 
c->r[0] = LD32((c->r[31] + (uint32_t)592));
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_8025FFCC; }
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)592), c->r[0]); 
L_8025FFCC:
c->r[3] = LD32((c->r[31] + (uint32_t)232));
c->r[0] = LDS16((c->r[3] + (uint32_t)52));
c->r[0] = c->r[0] & 0xFFu;
c->cr[0] = CMPU(c->r[0], 0x5Au);
if ((!CRB(1))) { goto L_8025FFE4; }
c->r[0] = 0x5Au;
L_8025FFE4:
c->r[0] = c->r[0] & 0xFFu;
c->r[3] = 0x43300000u;
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)32), c->r[3]); 
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
c->f[1].d=c->ps1[1]=0x1.6c16c20000000p+7;
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
ST32((c->r[1] + (uint32_t)40), c->r[3]); 
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[0].u = 0xFFF8000000000000ull | (uint32_t)FCTIWZ(c->f[0].d);
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST64(ea, c->f[0].u); } 
c->r[0] = LD32((c->r[1] + (uint32_t)28));
ST16((c->r[31] + (uint32_t)606), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.7700000000000p+12;
{ uint32_t ea = (c->r[31] + (uint32_t)588); STF32(ea, c->f[0].d); } 
c->r[0] = LDS16((c->r[31] + (uint32_t)608));
{ uint32_t ea = (c->r[31] + (uint32_t)588); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)44), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_8026005C; }
ST32((c->r[1] + (uint32_t)44), c->r[0]); 
ST32((c->r[1] + (uint32_t)40), c->r[3]); 
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)588); STF32(ea, c->f[0].d); } 
L_8026005C:
c->r[3] = c->r[31];
c->lr = 0x80260064u; fn_80260450(c);
c->r[3] = 0xFFFFFFFFu;
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)612), c->r[3]); 
c->r[3] = c->r[31] + (uint32_t)492;
c->f[0].d=c->ps1[0]=0x0.0p+0;
ST16((c->r[31] + (uint32_t)610), c->r[0]); 
c->f[1].d=c->ps1[1]=0x1.cc00000000000p+7;
{ uint32_t ea = (c->r[31] + (uint32_t)600); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)604), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)68); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)596); STF32(ea, c->f[0].d); } 
c->lr = 0x80260098u; fn_800A9714(c);
c->r[3] = c->r[31] + (uint32_t)540;
c->lr = 0x802600A0u; fn_800A9714(c);
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[31] + (uint32_t)440;
{ uint32_t ea = (c->r[31] + (uint32_t)596); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[5] = c->r[31] + (uint32_t)76;
c->r[6] = c->r[31] + (uint32_t)16;
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->f[1].d=c->ps1[1]=0x1.2000000000000p+3;
{ uint32_t ea = (c->r[31] + (uint32_t)72); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)480); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)476));
c->lr = 0x802600D4u; fn_80262CCC(c);
c->f[4].d=c->ps1[4]=0x0.0p+0;
c->r[3] = LD32((c->r[31] + (uint32_t)476));
c->f[5].u = c->f[4].u;
{ uint32_t ea = (c->r[31] + (uint32_t)480); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)484); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)488); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->lr = 0x802600F0u; fn_80262E40(c);
c->r[3] = LD32((c->r[31] + (uint32_t)476));
c->lr = 0x802600F8u; fn_80262D30(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[3] = c->r[31] + (uint32_t)16;
{ uint32_t ea = (c->r[31] + (uint32_t)460); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)456); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)452); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)472); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)468); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)464); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)448); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)444); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)440); STF32(ea, c->f[0].d); } 
c->lr = 0x80260128u; fn_800A9714(c);
c->r[3] = c->r[31] + (uint32_t)292;
c->r[4] = 0x3u;
c->r[5] = 0x2u;
c->lr = 0x80260138u; fn_801F8228(c);
{ uint32_t ea = (c->r[31] + (uint32_t)596); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[31] + (uint32_t)68); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[1] + (uint32_t)8;
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[5] = 0x0u;
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
c->lr = 0x80260168u; fn_801F7D54(c);
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->r[31] = LD32((c->r[1] + (uint32_t)60));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_802601C4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[30] = c->r[4];
c->r[0] = LD16((c->r[3] + (uint32_t)338));
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_80260400; }
if ((!CRB(0))) { goto L_8026020C; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_80260220; }
if ((!CRB(0))) { goto L_802603F4; }
goto L_80260400;
L_8026020C:
c->cr[0] = CMPS((int32_t)c->r[0], 7);
if ((!CRB(0))) { goto L_80260400; }
c->cr[0] = CMPS((int32_t)c->r[0], 4);
if ((!CRB(0))) { goto L_80260220; }
goto L_802603F4;
L_80260220:
c->r[3] = 0xEu;
c->r[0] = ROTL(c->r[30], 2) & 0xFFFFFFFCu;
ST32((c->r[31] + (uint32_t)88), c->r[3]); 
c->r[3] = 0x40000u;
c->r[4] = 0x0u;
c->r[5]=p32(GetKartCtrl());
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[5] = r; }
c->r[5] = LD32((c->r[5] + (uint32_t)160));
c->r[0]=LD32(c->r[5]+0x574);
c->r[5]=LD32(c->r[5]+0x570);
c->r[0] = c->r[0] & c->r[4];
c->r[3] = c->r[5] & c->r[3];
c->r[3] = c->r[3] ^ c->r[4];
c->r[0] = c->r[0] ^ c->r[4];
c->r[0] = c->r[3] | c->r[0]; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802602BC; }
c->r[3] = c->r[30];
c->r[4] = c->r[31] + (uint32_t)452;
c->lr = 0x8026026Cu; fn_8022581C(c);
c->f[0].d=c->ps1[0]=0x1.e000000000000p+5;
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[31] + (uint32_t)600); STF32(ea, c->f[0].d); } 
c->lr = 0x80260280u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)1));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_80260408; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
goto L_80260408;
L_802602BC:
c->r[3] = c->r[31];
c->r[4] = c->r[30];
c->lr = 0x802602C8u; fn_8026042C(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80260408; }
c->r[3] = c->r[30];
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x802602DCu; fn_8022581C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 3, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
c->f[2].d=c->ps1[2]=0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 4, 0, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 1, 1, 0); } 
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80260384; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80260348; }
c->f[31].u = c->f[4].u;
goto L_8026036C;
L_80260348:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_8026036C:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_80260384:
c->r[3] = LD32((c->r[31] + (uint32_t)476));
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x80260390u; fn_802634A8(c);
c->r[3] = c->r[31];
c->r[4] = c->r[30];
c->lr = 0x8026039Cu; fn_80260440(c);
c->r[5] = LD32((c->r[31] + (uint32_t)476));
c->r[0] = 0x0u;
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x4u;
c->r[5] = LD32((c->r[5] + (uint32_t)136));
ST8((c->r[5] + (uint32_t)32), c->r[0]); 
c->lr = 0x802603B8u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)4));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_80260408; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
goto L_80260408;
L_802603F4:
c->r[0] = 0x0u;
ST32((c->r[31] + (uint32_t)88), c->r[0]); 
goto L_80260408;
L_80260400:
c->r[0] = 0x1u;
ST32((c->r[31] + (uint32_t)88), c->r[0]); 
L_80260408:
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
static void fn_8026042C(CPU* c) {
{ uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[3] = r; }
c->r[3] = LD8((c->r[3] + (uint32_t)616));
{ uint64_t t = (uint64_t)c->r[3] + (uint32_t)-1; c->r[0] = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }
{ uint32_t x = (uint32_t)~c->r[0], y = c->r[3]; uint64_t t = (uint64_t)x + y + c->xer_ca; uint32_t r = (uint32_t)t; c->r[3] = r; c->xer_ca = (uint8_t)(t >> 32); }
RET();
}
static void fn_80260440(CPU* c) {
c->r[0]=240;
{ uint32_t x = c->r[3], y = c->r[4], r = x + y; c->r[3] = r; }
ST8((c->r[3] + (uint32_t)616), c->r[0]); 
RET();
}
static void fn_80260450(CPU* c) {
c->r[0] = 0x8u;
c->r[5] = 0x0u;
c->r[4] = 0x0u;
c->ctr = c->r[0];
L_80260460:
c->r[0] = c->r[5] + (uint32_t)616;
c->r[5] = c->r[5] + (uint32_t)1;
ST8((c->r[3] + c->r[0]), c->r[4]); 
c->ctr--; if ((c->ctr != 0)) {  goto L_80260460; }
RET();
}
static void fn_80260474(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->f[2].u = c->f[1].u;
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x80260494u; fn_802609B4(c);
c->r[3] = LD32((c->r[31] + (uint32_t)476));
c->r[4] = 0x1u;
c->r[0] = 0x0u;
ST8((c->r[3] + (uint32_t)148), c->r[4]); 
ST8((c->r[31] + (uint32_t)604), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)596); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)440); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)444); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)448); STF32(ea, c->f[3].d); } 
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802604DC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x802604F4u; fn_802606A8(c);
c->r[0] = LD32((c->r[31] + (uint32_t)236));
c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80260600; }
c->r[4] = LD32((c->r[31] + (uint32_t)276));
c->r[0] = LD32((c->r[4] + (uint32_t)124));
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((!CRB(0))) { goto L_80260524; }
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) { goto L_80260598; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_80260538; }
goto L_80260600;
L_80260524:
c->cr[0] = CMPS((int32_t)c->r[0], 10);
if ((!CRB(0))) { goto L_80260600; }
c->cr[0] = CMPS((int32_t)c->r[0], 7);
if ((!CRB(0))) { goto L_80260538; }
goto L_80260600;
L_80260538:
{ uint32_t ea = (c->r[4] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[31] + (uint32_t)332;
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[31] + (uint32_t)452); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)460); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)600); STF32(ea, c->f[0].d); } 
c->lr = 0x8026055Cu; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)1));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_80260600; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
goto L_80260600;
L_80260598:
c->r[0] = LD16((c->r[4] + (uint32_t)304));
c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80260600; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[31] + (uint32_t)332;
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[31] + (uint32_t)452); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)460); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)600); STF32(ea, c->f[0].d); } 
c->lr = 0x802605C8u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)1));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_80260600; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
L_80260600:
c->r[0] = 0x8u;
c->r[4] = 0x0u;
c->ctr = c->r[0];
L_8026060C:
c->r[5] = c->r[4] + (uint32_t)616;
c->r[3] = LD8((c->r[31] + c->r[5]));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_80260624; }
c->r[0] = c->r[3] + (uint32_t)-1;
ST8((c->r[31] + c->r[5]), c->r[0]); 
L_80260624:
c->r[4] = c->r[4] + (uint32_t)1;
c->ctr--; if ((c->ctr != 0)) {  goto L_8026060C; }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[3] = c->r[31];
c->f[2].u = c->f[1].u;
c->lr = 0x8026063Cu; fn_8026079C(c);
c->r[3] = c->r[31];
c->lr = 0x80260644u; fn_8026088C(c);
c->cr[0] = CMPS((int32_t)c->r[3], -1);
if ((CRB(2))) { goto L_80260694; }
ST32((c->r[31] + (uint32_t)612), c->r[3]); 
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x5u;
c->lr = 0x8026065Cu; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)5));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_80260694; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
L_80260694:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802606A8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)44), c->r[31]); 
c->r[31] = c->r[3];
c->r[4] = LD32((c->r[3] + (uint32_t)232));
c->r[3] = LDS16((c->r[3] + (uint32_t)608));
{ uint32_t ea = (c->r[31] + (uint32_t)448); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
c->r[3] = c->r[3] ^ 0x80000000u;
{ uint32_t ea = (c->r[31] + (uint32_t)440); psq_load(c, ea, 4, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 2, 0, 0); }
ST32((c->r[1] + (uint32_t)28), c->r[3]); 
{ double v0 = (double)(float)(c->f[4].d - c->f[2].d), v1 = (double)(float)(c->ps1[4] - c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)24), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.f400000000000p+8;
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[1].u = LD64(ea); }
{ double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 3, 1, 0); } 
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 4, 0, 0); } 
{ double v0 = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[6].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[5], c->ps1[6])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[6]), v1 = (double)(float)(c->ps1[6]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_80260768; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x6u;
c->lr = 0x80260730u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)6));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_80260768; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
L_80260768:
{ uint32_t ea = (c->r[31] + (uint32_t)444); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)596); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)448); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)440); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)12); STF32(ea, c->f[3].d); } 
c->r[31] = LD32((c->r[1] + (uint32_t)44));
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_8026079C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 30, 0, 0); } 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
c->f[30].u = c->f[1].u;
c->f[31].u = c->f[2].u;
c->r[3] = LD32((c->r[3] + (uint32_t)624));
c->r[4] = c->r[31] + (uint32_t)4;
c->lr = 0x802607D4u; fn_8017EB2C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)624));
c->lr = 0x802607DCu; fn_80180748(c);
{ uint32_t ea = (c->r[31] + (uint32_t)444); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d=c->ps1[2]=0x0.0p+0;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[2].d);
if ((!CRB(0))) { goto L_80260818; }
c->r[0] = LD8((c->r[31] + (uint32_t)604));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_80260868; }
c->f[1].u = c->f[30].u;
c->r[3] = c->r[31];
c->f[2].u = c->f[31].u;
c->lr = 0x8026080Cu; fn_802609B4(c);
c->r[0] = 0x0u;
ST8((c->r[31] + (uint32_t)604), c->r[0]); 
goto L_80260868;
L_80260818:
c->r[3]=200;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->r[0] = c->r[3] ^ 0x80000000u;
c->f[3].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
c->lr = 0x8026083Cu; fn_802674C0(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[3] = c->r[31];
c->f[2].d=c->ps1[2]=0x1.3333340000000p-1;
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[0].d, c->f[1].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
c->lr = 0x80260860u; fn_802609B4(c);
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)604), c->r[0]); 
L_80260868:
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[30].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_8026088C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-80); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)84), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[0] = 0x8u;
c->r[29] = c->r[3];
c->r[31] = 0xFFFFFFFFu;
c->r[4] = 0x0u;
c->ctr = c->r[0];
L_802608C0:
c->r[5] = c->r[4] + (uint32_t)616;
c->r[3] = LD8((c->r[29] + c->r[5]));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_802608D8; }
c->r[0] = c->r[3] + (uint32_t)-1;
ST8((c->r[29] + c->r[5]), c->r[0]); 
L_802608D8:
c->r[4] = c->r[4] + (uint32_t)1;
c->ctr--; if ((c->ctr != 0)) {  goto L_802608C0; }
c->r[3] = LDS16((c->r[29] + (uint32_t)610));
c->r[0]=30;
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((!CRB(0))) { goto L_80260900; }
c->r[0] = c->r[3] + (uint32_t)1;
c->r[3] = 0xFFFFFFFFu;
ST16((c->r[29] + (uint32_t)610), c->r[0]); 
goto L_80260990;
L_80260900:
c->r[0] = 0x0u;
c->r[30] = 0x0u;
ST16((c->r[29] + (uint32_t)610), c->r[0]); 
{ uint32_t ea = (c->r[29] + (uint32_t)588); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[30].d = v; c->ps1[30] = v;  }
goto L_80260978;
L_80260918:
c->r[0] = c->r[30] + (uint32_t)616;
c->r[0] = LD8((c->r[29] + c->r[0]));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_80260974; }
c->r[3] = c->r[30];
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x80260934u; fn_8022581C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[29] + (uint32_t)4); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[0].d), v1 = (double)(float)(c->ps1[2] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 0, 0, 0); } 
{ double v0 = (double)(float)(c->f[0].d * c->f[0].d), v1 = (double)(float)(c->ps1[0] * c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)12); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ double v0 = (double)(float)(fma(c->f[31].d, c->f[31].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[31], c->ps1[31], c->ps1[2])); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[0].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[0].d = v0; c->ps1[0] = v1;  }
c->cr[0] = FCMP(c->f[0].d, c->f[30].d);
if ((!CRB(0))) { goto L_80260974; }
c->f[30].u = c->f[0].u;
c->r[31] = c->r[30];
L_80260974:
c->r[30] = c->r[30] + (uint32_t)1;
L_80260978:
c->r[3]=p32(RCMGetManager());
c->r[3] = LD32((c->r[3] + (uint32_t)56));
c->r[0] = LDS16((c->r[3] + (uint32_t)28));
c->cr[0] = CMPS((int32_t)c->r[30], (int32_t)c->r[0]);
if ((CRB(0))) {  goto L_80260918; }
c->r[3] = c->r[31];
L_80260990:
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)36); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)84));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)80;
RET();
}
static void fn_802609B4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 31, 0, 0); } 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->f[31].u = c->f[1].u;
{ uint32_t ea = (c->r[3] + (uint32_t)480); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)484); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[31] = c->r[3];
c->f[4].d=c->ps1[4]=0x0.0p+0;
{ double v = (double)(float)(c->f[1].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
c->r[3] = LD32((c->r[3] + (uint32_t)476));
c->f[5].u = c->f[4].u;
{ uint32_t ea = (c->r[31] + (uint32_t)488); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->lr = 0x802609F8u; fn_80262E40(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->r[4] = LD32((c->r[3] + (uint32_t)24));
c->r[3] = (uint32_t)((int32_t)c->r[0] * 44);
c->r[0] = c->r[3] + (uint32_t)20;
{ uint32_t ea = (c->r[4] + c->r[0]); STF32(ea, c->f[31].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_80260A30(CPU* c) {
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
c->r[31] = c->r[3];
c->r[0] = 0x0u;
ST32((c->r[3] + (uint32_t)240), c->r[0]); 
c->r[0] = LD32((c->r[3] + (uint32_t)236));
c->r[0] = c->r[0] & 0xFFFFFFFDu;
ST32((c->r[3] + (uint32_t)236), c->r[0]); 
c->r[0]=1;
c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_80260AA4; }
c->f[1].d=c->ps1[1]=0x0.0p+0;
;
c->r[0] = 0x1u;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[3]=p32(zeroVec);
{ uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[1].d); } 
;
L_80260AA4:
{ uint32_t ea = (c->r[31] + (uint32_t)452); psq_load(c, ea, 1, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 0, 0, 0); }
c->f[2].d=c->ps1[2]=0x0.0p+0;
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 3, 0, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)460); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 1, 1, 0); } 
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v0 = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[5], c->ps1[3])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80260B4C; }
c->cr[0] = FCMP(c->f[5].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80260B10; }
c->f[4].u = c->f[5].u;
goto L_80260B34;
L_80260B10:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[4].u = c->f[0].u;
L_80260B34:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[4].d), v1 = (double)(float)(c->ps1[1] * c->f[4].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[4].d), v1 = (double)(float)(c->ps1[0] * c->f[4].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_80260B4C:
;
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4]=p32(zeroVec);
c->r[5] = c->r[1] + (uint32_t)20;
c->lr = 0x80260B60u; fn_800AA504(c);
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80260BE4; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80260BA8; }
c->f[30].u = c->f[4].u;
goto L_80260BCC;
L_80260BA8:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_80260BCC:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_80260BE4:
c->r[4]=30;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)32), c->r[0]); 
c->r[3] = c->r[31] + (uint32_t)492;
c->r[0] = c->r[4] ^ 0x80000000u;
c->f[1].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
c->r[4] = c->r[1] + (uint32_t)20;
c->f[2].d=c->ps1[2]=0x1.921fb60000000p+1;
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x80260C18u; fn_80200894(c);
c->r[4]=30;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)40), c->r[0]); 
c->r[3] = c->r[31] + (uint32_t)540;
c->r[0] = c->r[4] ^ 0x80000000u;
c->f[1].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)44), c->r[0]); 
c->r[4] = c->r[1] + (uint32_t)20;
c->f[2].d=c->ps1[2]=-0x1.921fb60000000p+1;
{ uint32_t ea = (c->r[1] + (uint32_t)40); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d / c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x80260C4Cu; fn_80200894(c);
c->r[4] = LD32((c->r[31] + (uint32_t)476));
c->r[0] = 0x0u;
c->f[2].d=c->ps1[2]=0x1.0000000000000p+0;
;
ST8((c->r[4] + (uint32_t)148), c->r[0]); 
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v0 = -c->f[4].d, v1 = -c->ps1[4]; c->f[4].d = v0; c->ps1[4] = v1; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
c->f[3].u = c->f[3].u ^ 0x8000000000000000ull;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 4, 0, 0); } 
{ double v = (double)(float)c->f[3].d; c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[3].d); } 
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(fma(c->f[1].d, c->f[1].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[1], c->ps1[1], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80260CFC; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80260CC0; }
c->f[29].u = c->f[4].u;
goto L_80260CE4;
L_80260CC0:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_80260CE4:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_80260CFC:
{ uint32_t ea = (c->r[31] + (uint32_t)600); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)76); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)80); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)84); STF32(ea, c->f[0].d); } 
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
static void fn_80260D64(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = 0x1u;
c->r[0]=30;
c->r[3] = LD32((c->r[3] + (uint32_t)340));
c->cr[0] = CMPU(c->r[3], c->r[0]);
if ((!CRB(0))) { goto L_80260DA0; }
c->r[4] = c->r[30] + (uint32_t)16;
c->r[3] = c->r[30] + (uint32_t)492;
c->r[5] = c->r[4];
c->r[31] = 0x0u;
c->lr = 0x80260DA0u; fn_800A9774(c);
L_80260DA0:
c->r[4] = c->r[30] + (uint32_t)4;
{ uint32_t ea = (c->r[30] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
c->r[5] = c->r[1] + (uint32_t)8;
c->r[3] = c->r[30];
{ uint32_t ea = c->r[5]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[30] + (uint32_t)76); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)84); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)80); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+2;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)80); STF32(ea, c->f[0].d); } 
c->lr = 0x80260DECu; fn_80260E88(c);
c->r[3] = LD32((c->r[30] + (uint32_t)624));
c->r[4] = c->r[30] + (uint32_t)4;
c->lr = 0x80260DF8u; fn_8017EB2C(c);
c->r[3] = LD32((c->r[30] + (uint32_t)624));
c->lr = 0x80260E00u; fn_80180370(c);
c->f[2].d=c->ps1[2]=0.f;
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(0))) { goto L_80260E74; }
c->r[3] = LD32((c->r[30] + (uint32_t)624));
c->lr = 0x80260E1Cu; fn_80180370(c);
c->f[0].d=c->ps1[0]=0.f;
c->r[0] = c->r[31] & 0xFFu; SET_CR0(c->r[0]);
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)8); STF32(ea, c->f[0].d); } 
if ((CRB(2))) { goto L_80260E74; }
c->r[3] = c->r[30] + (uint32_t)332;
c->r[4] = 0x2u;
c->lr = 0x80260E3Cu; fn_80235E54(c);
c->r[3] = LD32((c->r[30] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)2));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_80260E74; }
ST8((c->r[30] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[30] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[30] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[30] + (uint32_t)430), c->r[0]); 
L_80260E74:
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_80260E88(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-176); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)180), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)160); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)144); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)132); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[6]=p32(RCMGetManager());
c->r[30] = c->r[4];
c->r[29] = c->r[3];
c->r[31] = c->r[5];
c->r[4] = LD32((c->r[6] + (uint32_t)68));
c->r[3] = c->r[1] + (uint32_t)20;
c->lr = 0x80260EC4u; fn_8017EA48(c);
c->r[4] = c->r[30];
c->r[5] = c->r[31];
c->r[3] = c->r[1] + (uint32_t)20;
c->lr = 0x80260ED4u; fn_8017EB5C(c);
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = 0x0u;
c->lr = 0x80260EE4u; fn_801807D4(c);
c->f[0].d=c->ps1[0]=-0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_80260F84; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80260F74; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80260F38; }
c->f[31].u = c->f[5].u;
goto L_80260F5C;
L_80260F38:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_80260F5C:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[31].d), v1 = (double)(float)(c->ps1[2] * c->f[31].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_80260F74:
c->r[4] = c->r[30];
c->r[3] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[29] + (uint32_t)4;
c->lr = 0x80260F84u; fn_80026A1C(c);
L_80260F84:
{ uint32_t ea = (c->r[1] + (uint32_t)168); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)160); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)132); c->r[29] = LD32(ea + 0); c->r[30] = LD32(ea + 4); c->r[31] = LD32(ea + 8); }
c->r[0] = LD32((c->r[1] + (uint32_t)180));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)176;
RET();
}
static void fn_80260FA8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->r[4] = 0x8u;
c->r[5] = 0x2u;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
c->r[0] = 0xFFFFFFFFu;
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
ST32((c->r[3] + (uint32_t)240), c->r[0]); 
c->r[3] = c->r[31] + (uint32_t)292;
c->r[0] = LD32((c->r[31] + (uint32_t)236));
c->r[0] = c->r[0] | 0x2u;
ST32((c->r[31] + (uint32_t)236), c->r[0]); 
c->lr = 0x80260FE0u; fn_801F8228(c);
c->r[3] = c->r[31] + (uint32_t)292;
c->r[4] = 0x9u;
c->r[5] = 0x2u;
c->lr = 0x80260FF0u; fn_801F8228(c);
c->r[3] = c->r[31] + (uint32_t)292;
c->r[4] = 0x7u;
c->r[5] = 0x0u;
c->lr = 0x80261000u; fn_801F8228(c);
c->r[3] = c->r[31] + (uint32_t)292;
c->r[4] = 0x2u;
c->r[5] = 0x2u;
c->lr = 0x80261010u; fn_801F8228(c);
c->r[3] = c->r[31] + (uint32_t)292;
c->r[4] = 0x0u;
c->r[5] = 0x1u;
c->lr = 0x80261020u; fn_801F8228(c);
c->r[3] = c->r[31] + (uint32_t)292;
c->r[4] = 0x1u;
c->r[5] = 0x1u;
c->lr = 0x80261030u; fn_801F8228(c);
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->r[3] = c->r[31];
{ uint32_t ea = (c->r[31] + (uint32_t)596); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[31] + (uint32_t)68); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = 0x0u;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
c->lr = 0x80261064u; fn_801F7D54(c);
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_80261078(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[0]=200;
c->r[3] = LD32((c->r[3] + (uint32_t)340));
c->cr[0] = CMPU(c->r[3], c->r[0]);
if ((!CRB(1))) { goto L_802610E0; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x3u;
c->lr = 0x802610A8u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)3));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_802610E0; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
L_802610E0:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802610F4(CPU* c) {
c->f[1].d=c->ps1[1]=0x1.1800000000000p+6;
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)76); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)80); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)84); STF32(ea, c->f[0].d); } 
RET();
}
static void fn_8026110C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[0]=30;
c->r[3] = LD32((c->r[3] + (uint32_t)340));
c->r[31] = 0x1u;
c->cr[0] = CMPU(c->r[3], c->r[0]);
if ((!CRB(0))) { goto L_80261158; }
c->r[4] = c->r[30] + (uint32_t)16;
c->r[3] = c->r[30] + (uint32_t)540;
c->r[5] = c->r[4];
c->r[31] = 0x0u;
c->lr = 0x80261158u; fn_800A9774(c);
L_80261158:
c->r[4] = c->r[30] + (uint32_t)4;
{ uint32_t ea = (c->r[30] + (uint32_t)76); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)84); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[30] + (uint32_t)80); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+2;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)80); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[30] + (uint32_t)624));
c->lr = 0x80261194u; fn_8017EB2C(c);
c->r[3] = LD32((c->r[30] + (uint32_t)624));
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = 0x0u;
c->lr = 0x802611A4u; fn_801807D4(c);
c->f[0].d=c->ps1[0]=-0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_80261244; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80261234; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802611F8; }
c->f[31].u = c->f[5].u;
goto L_8026121C;
L_802611F8:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_8026121C:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[31].d), v1 = (double)(float)(c->ps1[2] * c->f[31].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_80261234:
c->r[4] = c->r[30] + (uint32_t)4;
c->r[3] = c->r[1] + (uint32_t)8;
c->r[5] = c->r[4];
c->lr = 0x80261244u; fn_80026A1C(c);
L_80261244:
{ uint32_t ea = (c->r[30] + (uint32_t)80); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_802612D0; }
c->r[3] = LD32((c->r[30] + (uint32_t)624));
c->lr = 0x8026125Cu; fn_80180370(c);
{ uint32_t ea = (c->r[30] + (uint32_t)596); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[30] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(0))) { goto L_802612D0; }
c->r[3] = LD32((c->r[30] + (uint32_t)624));
c->lr = 0x80261278u; fn_80180370(c);
{ uint32_t ea = (c->r[30] + (uint32_t)596); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = c->r[31] & 0xFFu; SET_CR0(c->r[0]);
{ double v = (double)(float)(c->f[0].d + c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)8); STF32(ea, c->f[0].d); } 
if ((CRB(2))) { goto L_802612D0; }
c->r[3] = c->r[30] + (uint32_t)332;
c->r[4] = 0x6u;
c->lr = 0x80261298u; fn_80235E54(c);
c->r[3] = LD32((c->r[30] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)6));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_802612D0; }
ST8((c->r[30] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[30] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[30] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[30] + (uint32_t)430), c->r[0]); 
L_802612D0:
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
static void fn_802612F4(CPU* c) {
c->r[3] = LD32((c->r[3] + (uint32_t)476));
c->r[0] = 0x0u;
ST8((c->r[3] + (uint32_t)148), c->r[0]); 
RET();
}
static void fn_80261304(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[0] = LD8((c->r[3] + (uint32_t)432));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_80261364; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x0u;
c->lr = 0x80261330u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[5]=0;
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_80261364; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
L_80261364:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_80261378(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); } 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
c->r[0] = 0x0u;
ST8((c->r[3] + (uint32_t)604), c->r[0]); 
c->f[4].d=c->ps1[4]=0x0.0p+0;
c->f[31].d=c->ps1[31]=0x1.0000000000000p+1;
{ uint32_t ea = (c->r[3] + (uint32_t)480); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[5].u = c->f[4].u;
{ uint32_t ea = (c->r[3] + (uint32_t)484); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+2;
{ double v = (double)(float)(c->f[1].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3] = LD32((c->r[3] + (uint32_t)476));
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)488); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->lr = 0x802613C8u; fn_80262E40(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4] = c->r[1] + (uint32_t)8;
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->r[5] = LD32((c->r[3] + (uint32_t)24));
c->r[3] = (uint32_t)((int32_t)c->r[0] * 44);
c->r[0] = c->r[3] + (uint32_t)20;
{ uint32_t ea = (c->r[5] + c->r[0]); STF32(ea, c->f[31].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)612));
c->lr = 0x802613F0u; fn_8022581C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)476));
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = 0x0u;
c->r[3] = LD32((c->r[3] + (uint32_t)136));
{ uint32_t ea = (c->r[3] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)28); STF32(ea, c->f[0].d); } 
c->r[5] = LD32((c->r[31] + (uint32_t)476));
c->r[3] = LD32((c->r[5] + (uint32_t)136));
ST8((c->r[3] + (uint32_t)32), c->r[4]); 
c->r[3] = LD32((c->r[5] + (uint32_t)4));
ST8((c->r[3] + (uint32_t)40), c->r[0]); 
c->r[3] = LD32((c->r[5] + (uint32_t)8));
ST8((c->r[3] + (uint32_t)40), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_80261450(CPU* c) {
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
ST32((c->r[1] + (uint32_t)92), c->r[31]); 
c->r[31] = c->r[3];
c->r[4] = c->r[1] + (uint32_t)44;
c->r[3] = LD32((c->r[3] + (uint32_t)612));
c->lr = 0x80261490u; fn_8022581C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)612));
c->r[4] = c->r[1] + (uint32_t)56;
c->lr = 0x8026149Cu; fn_8022592C(c);
c->f[29].d=c->ps1[29]=0x1.e000000000000p+4;
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 4, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 3, 1, 0); }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ double v0 = (double)(float)(c->f[4].d + c->f[2].d), v1 = (double)(float)(c->ps1[4] + c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[3].d + c->f[1].d), v1 = (double)(float)(c->ps1[3] + c->ps1[1]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 6, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)12); psq_load(c, ea, 5, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d - c->f[6].d), v1 = (double)(float)(c->ps1[4] - c->ps1[6]); c->f[6].d = v0; c->ps1[6] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)60); psq_load(c, ea, 7, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[5].d), v1 = (double)(float)(c->ps1[3] - c->ps1[5]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); psq_store(c, ea, 6, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 5, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 3, 1, 0); } 
{ double v0 = (double)(float)(c->f[5].d * c->f[7].d), v1 = (double)(float)(c->ps1[5] * c->ps1[7]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(fma(c->f[6].d, c->f[2].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[6], c->ps1[2], c->ps1[5])); c->f[7].d = v0; c->ps1[7] = v1;  }
{ double v0 = (double)(float)(c->f[7].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
if ((!CRB(1))) { goto L_80261518; }
{ double v0 = (double)(float)(c->f[4].d - c->f[2].d), v1 = (double)(float)(c->ps1[4] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)68); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); psq_store(c, ea, 0, 1, 0); } 
L_80261518:
c->r[3] = LD32((c->r[31] + (uint32_t)476));
c->r[4] = c->r[31] + (uint32_t)4;
{ uint32_t ea = (c->r[1] + (uint32_t)68); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[3] = LD32((c->r[3] + (uint32_t)136));
{ uint32_t ea = (c->r[1] + (uint32_t)72); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)76); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)28); STF32(ea, c->f[0].d); } 
c->f[28].d=c->ps1[28]=0x1.0000000000000p+2;
c->f[29].d=c->ps1[29]=0x1.0000000000000p+1;
c->r[3] = LD32((c->r[31] + (uint32_t)624));
c->lr = 0x8026154Cu; fn_8017EB2C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)624));
c->lr = 0x80261554u; fn_80180748(c);
{ uint32_t ea = (c->r[31] + (uint32_t)444); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[4].d=c->ps1[4]=0x0.0p+0;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[4].d);
if ((!CRB(0))) { goto L_802615BC; }
c->r[0] = LD8((c->r[31] + (uint32_t)604));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_80261648; }
{ uint32_t ea = (c->r[31] + (uint32_t)480); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[5].u = c->f[4].u;
{ uint32_t ea = (c->r[31] + (uint32_t)484); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[29].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3] = LD32((c->r[31] + (uint32_t)476));
{ double v = (double)(float)(c->f[0].d * c->f[28].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)488); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->lr = 0x80261594u; fn_80262E40(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[0] = 0x0u;
c->r[4] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD8((c->r[4] + (uint32_t)6));
c->r[4] = LD32((c->r[4] + (uint32_t)24));
c->r[3] = (uint32_t)((int32_t)c->r[3] * 44);
c->r[3] = c->r[3] + (uint32_t)20;
{ uint32_t ea = (c->r[4] + c->r[3]); STF32(ea, c->f[29].d); } 
ST8((c->r[31] + (uint32_t)604), c->r[0]); 
goto L_80261648;
L_802615BC:
c->r[3]=200;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)80), c->r[0]); 
c->f[2].u = c->f[4].u;
c->r[0] = c->r[3] ^ 0x80000000u;
c->f[3].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)84), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
c->lr = 0x802615E4u; fn_802674C0(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->f[6].d=c->ps1[6]=0x1.3333340000000p-1;
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[4].d=c->ps1[4]=0x0.0p+0;
{ double v = (double)(float)(c->f[0].d - c->f[6].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)480); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)484); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[5].u = c->f[4].u;
{ double v = (double)(float)(fma(c->f[0].d, c->f[3].d, c->f[6].d)); c->f[0].d = v; c->ps1[0] = v;  }
c->r[3] = LD32((c->r[31] + (uint32_t)476));
{ uint32_t ea = (c->r[31] + (uint32_t)488); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[29].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[28].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[29].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[2].d = v; c->ps1[2] = v;  }
c->lr = 0x80261624u; fn_80262E40(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[0] = 0x1u;
c->r[4] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD8((c->r[4] + (uint32_t)6));
c->r[4] = LD32((c->r[4] + (uint32_t)24));
c->r[3] = (uint32_t)((int32_t)c->r[3] * 44);
c->r[3] = c->r[3] + (uint32_t)20;
{ uint32_t ea = (c->r[4] + c->r[3]); STF32(ea, c->f[29].d); } 
ST8((c->r[31] + (uint32_t)604), c->r[0]); 
L_80261648:
c->r[0] = 0x8u;
c->r[4] = 0x0u;
c->ctr = c->r[0];
L_80261654:
c->r[5] = c->r[4] + (uint32_t)616;
c->r[3] = LD8((c->r[31] + c->r[5]));
c->cr[0] = CMPU(c->r[3], 0x0u);
if ((CRB(2))) { goto L_8026166C; }
c->r[0] = c->r[3] + (uint32_t)-1;
ST8((c->r[31] + c->r[5]), c->r[0]); 
L_8026166C:
c->r[4] = c->r[4] + (uint32_t)1;
c->ctr--; if ((c->ctr != 0)) {  goto L_80261654; }
c->r[4] = LD32((c->r[31] + (uint32_t)232));
c->r[0] = 0x43300000u;
c->r[3] = LDS16((c->r[31] + (uint32_t)608));
{ uint32_t ea = (c->r[31] + (uint32_t)448); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
c->r[3] = c->r[3] ^ 0x80000000u;
{ uint32_t ea = (c->r[31] + (uint32_t)440); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[3].d = v0; c->ps1[3] = v1;  }
ST32((c->r[1] + (uint32_t)84), c->r[3]); 
{ double v0 = (double)(float)(c->f[4].d - c->f[2].d), v1 = (double)(float)(c->ps1[4] - c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)80), c->r[0]); 
c->f[0].d=c->ps1[0]=0x1.f400000000000p+8;
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[1].u = LD64(ea); }
{ double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[5].d = v0; c->ps1[5] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 3, 1, 0); } 
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 4, 0, 0); } 
{ double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[5].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[5])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[5]), v1 = (double)(float)(c->ps1[5]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[2].d, c->f[0].d);
if ((!CRB(1))) { goto L_80261720; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x6u;
c->lr = 0x802616E8u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)6));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_80261720; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
L_80261720:
{ uint32_t ea = (c->r[31] + (uint32_t)444); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)596); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)448); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)440); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)12); STF32(ea, c->f[3].d); } 
c->r[0] = LD32((c->r[31] + (uint32_t)236));
c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8026184C; }
c->r[4] = LD32((c->r[31] + (uint32_t)276));
c->r[0] = LD32((c->r[4] + (uint32_t)124));
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((!CRB(0))) { goto L_80261770; }
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) { goto L_802617E4; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_80261784; }
goto L_8026184C;
L_80261770:
c->cr[0] = CMPS((int32_t)c->r[0], 10);
if ((!CRB(0))) { goto L_8026184C; }
c->cr[0] = CMPS((int32_t)c->r[0], 7);
if ((!CRB(0))) { goto L_80261784; }
goto L_8026184C;
L_80261784:
{ uint32_t ea = (c->r[4] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[31] + (uint32_t)332;
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[31] + (uint32_t)452); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)460); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)600); STF32(ea, c->f[0].d); } 
c->lr = 0x802617A8u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)1));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_8026184C; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
goto L_8026184C;
L_802617E4:
c->r[0] = LD16((c->r[4] + (uint32_t)304));
c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8026184C; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[31] + (uint32_t)332;
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[31] + (uint32_t)452); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)460); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)600); STF32(ea, c->f[0].d); } 
c->lr = 0x80261814u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)1));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_8026184C; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
L_8026184C:
{ uint32_t ea = (c->r[31] + (uint32_t)448); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)52); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)440); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)44); psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)588); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(fma(c->f[31].d, c->f[31].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[31], c->ps1[31], c->ps1[2])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_802618D0; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x6u;
c->lr = 0x80261898u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)6));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_802618D0; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
L_802618D0:
c->r[3] = c->r[31];
c->lr = 0x802618D8u; fn_8026190C(c);
{ uint32_t ea = (c->r[1] + (uint32_t)152); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)144); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[28].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)164));
c->r[31] = LD32((c->r[1] + (uint32_t)92));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)160;
RET();
}
static void fn_8026190C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+4;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)420));
c->r[4] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD8((c->r[4] + (uint32_t)6));
c->r[0] = LD32((c->r[4] + (uint32_t)24));
c->r[3] = (uint32_t)((int32_t)c->r[3] * 44);
c->r[31] = c->r[3] + (uint32_t)8;
{ uint32_t x = c->r[0], y = c->r[31], r = x + y; c->r[31] = r; }
{ uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->lr = 0x8026194Cu; fn_80266F14(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8026199C; }
c->r[0] = LD8((c->r[30] + (uint32_t)604));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_80261980; }
c->r[3] = LD32((c->r[30] + (uint32_t)324));
c->r[4] = 0x40000u;
c->r[4] = c->r[4] + (uint32_t)61;
;
;
;
playSe(c);
goto L_8026199C;
L_80261980:
c->r[3] = LD32((c->r[30] + (uint32_t)324));
c->r[4] = 0x40000u;
c->r[4] = c->r[4] + (uint32_t)57;
;
;
;
playSe(c);
L_8026199C:
c->f[1].d=c->ps1[1]=0x1.7000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->lr = 0x802619ACu; fn_80266F14(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802619FC; }
c->r[0] = LD8((c->r[30] + (uint32_t)604));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_802619E0; }
c->r[3] = LD32((c->r[30] + (uint32_t)324));
c->r[4] = 0x40000u;
c->r[4] = c->r[4] + (uint32_t)62;
;
;
;
playSe(c);
goto L_802619FC;
L_802619E0:
c->r[3] = LD32((c->r[30] + (uint32_t)324));
c->r[4] = 0x40000u;
c->r[4] = c->r[4] + (uint32_t)58;
;
;
;
playSe(c);
L_802619FC:
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_80261A10(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[4].d=c->ps1[4]=0x0.0p+0;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
c->f[2].d=c->ps1[2]=0x1.0000000000000p+0;
c->f[5].u = c->f[4].u;
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
{ uint32_t ea = (c->r[3] + (uint32_t)480); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)484); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3] = LD32((c->r[3] + (uint32_t)476));
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)488); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->lr = 0x80261A4Cu; fn_80262E40(c);
c->r[5] = LD32((c->r[31] + (uint32_t)420));
c->r[3] = c->r[31] + (uint32_t)292;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[4] = 0x8u;
c->r[6] = LD32((c->r[5] + (uint32_t)4));
c->r[5] = 0x2u;
c->r[0] = LD8((c->r[6] + (uint32_t)6));
c->r[7] = LD32((c->r[6] + (uint32_t)24));
c->r[6] = (uint32_t)((int32_t)c->r[0] * 44);
c->r[0] = c->r[6] + (uint32_t)20;
{ uint32_t ea = (c->r[7] + c->r[0]); STF32(ea, c->f[0].d); } 
c->lr = 0x80261A7Cu; fn_801F8228(c);
c->r[3] = c->r[31] + (uint32_t)292;
c->r[4] = 0x9u;
c->r[5] = 0x0u;
c->lr = 0x80261A8Cu; fn_801F8228(c);
c->r[3] = c->r[31] + (uint32_t)292;
c->r[4] = 0x7u;
c->r[5] = 0x0u;
c->lr = 0x80261A9Cu; fn_801F8228(c);
c->r[3] = c->r[31] + (uint32_t)292;
c->r[4] = 0x2u;
c->r[5] = 0x2u;
c->lr = 0x80261AACu; fn_801F8228(c);
c->r[3] = c->r[31] + (uint32_t)292;
c->r[4] = 0x0u;
c->r[5] = 0x2u;
c->lr = 0x80261ABCu; fn_801F8228(c);
c->r[3] = c->r[31] + (uint32_t)292;
c->r[4] = 0x1u;
c->r[5] = 0x0u;
c->lr = 0x80261ACCu; fn_801F8228(c);
c->r[3] = LD32((c->r[31] + (uint32_t)476));
c->r[8] = 0x1u;
c->r[7] = 0x0u;
c->r[0] = 0xFFFFFFFFu;
ST8((c->r[3] + (uint32_t)148), c->r[8]); 
c->r[3] = c->r[31];
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[4] = c->r[1] + (uint32_t)8;
c->r[9] = LD32((c->r[31] + (uint32_t)232));
c->r[5] = 0x0u;
c->r[6] = LD32((c->r[31] + (uint32_t)476));
{ uint32_t ea = c->r[9]; double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[6] = LD32((c->r[6] + (uint32_t)136));
{ uint32_t ea = (c->r[6] + (uint32_t)20); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[9] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[9] + (uint32_t)8); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[6] + (uint32_t)28); STF32(ea, c->f[1].d); } 
c->r[9] = LD32((c->r[31] + (uint32_t)476));
c->r[6] = LD32((c->r[9] + (uint32_t)136));
ST8((c->r[6] + (uint32_t)32), c->r[8]); 
c->r[6] = LD32((c->r[9] + (uint32_t)4));
ST8((c->r[6] + (uint32_t)40), c->r[7]); 
c->r[6] = LD32((c->r[9] + (uint32_t)8));
ST8((c->r[6] + (uint32_t)40), c->r[7]); 
ST8((c->r[31] + (uint32_t)604), c->r[7]); 
ST32((c->r[31] + (uint32_t)612), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)596); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[3].d - c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)440); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)444); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)448); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)596); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)68); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[2].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
c->lr = 0x80261B78u; fn_801F7D54(c);
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_80261B8C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); } 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
{ uint32_t ea = (c->r[3] + (uint32_t)444); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[31] = c->r[3];
{ uint32_t ea = (c->r[3] + (uint32_t)596); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)448); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)440); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)12); STF32(ea, c->f[3].d); } 
c->r[0] = LD32((c->r[3] + (uint32_t)236));
c->r[0] = c->r[0] & 0x4u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80261CD4; }
c->r[4] = LD32((c->r[31] + (uint32_t)276));
c->r[0] = LD32((c->r[4] + (uint32_t)124));
c->cr[0] = CMPS((int32_t)c->r[0], 5);
if ((!CRB(0))) { goto L_80261BF8; }
c->cr[0] = CMPS((int32_t)c->r[0], 3);
if ((!CRB(0))) { goto L_80261C6C; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((!CRB(0))) { goto L_80261C0C; }
goto L_80261CD4;
L_80261BF8:
c->cr[0] = CMPS((int32_t)c->r[0], 10);
if ((!CRB(0))) { goto L_80261CD4; }
c->cr[0] = CMPS((int32_t)c->r[0], 7);
if ((!CRB(0))) { goto L_80261C0C; }
goto L_80261CD4;
L_80261C0C:
{ uint32_t ea = (c->r[4] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[31] + (uint32_t)332;
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[31] + (uint32_t)452); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)460); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)600); STF32(ea, c->f[0].d); } 
c->lr = 0x80261C30u; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)1));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_80261CD4; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
goto L_80261CD4;
L_80261C6C:
c->r[0] = LD16((c->r[4] + (uint32_t)304));
c->r[0] = c->r[0] & 0x2u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_80261CD4; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); psq_load(c, ea, 1, 0, 0); }
c->r[3] = c->r[31] + (uint32_t)332;
{ uint32_t ea = (c->r[4] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[31] + (uint32_t)452); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)460); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.4000000000000p+5;
{ uint32_t ea = (c->r[31] + (uint32_t)600); STF32(ea, c->f[0].d); } 
c->lr = 0x80261C9Cu; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[4]=p32(anmMap);
c->r[5] = LD8((c->r[4] + (uint32_t)1));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_80261CD4; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
L_80261CD4:
c->r[3] = LD32((c->r[31] + (uint32_t)624));
c->r[4] = c->r[31] + (uint32_t)4;
c->lr = 0x80261CE0u; fn_8017EB2C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)624));
c->lr = 0x80261CE8u; fn_80180748(c);
{ uint32_t ea = (c->r[31] + (uint32_t)444); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[4].d=c->ps1[4]=0x0.0p+0;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[4].d);
if ((!CRB(0))) { goto L_80261D58; }
c->r[0] = LD8((c->r[31] + (uint32_t)604));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_80261DE0; }
{ uint32_t ea = (c->r[31] + (uint32_t)480); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[5].u = c->f[4].u;
c->f[2].d=c->ps1[2]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)484); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
c->r[3] = LD32((c->r[31] + (uint32_t)476));
{ double v = (double)(float)(c->f[0].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)488); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
c->lr = 0x80261D2Cu; fn_80262E40(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[0] = 0x0u;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->r[4] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD8((c->r[4] + (uint32_t)6));
c->r[4] = LD32((c->r[4] + (uint32_t)24));
c->r[3] = (uint32_t)((int32_t)c->r[3] * 44);
c->r[3] = c->r[3] + (uint32_t)20;
{ uint32_t ea = (c->r[4] + c->r[3]); STF32(ea, c->f[0].d); } 
ST8((c->r[31] + (uint32_t)604), c->r[0]); 
goto L_80261DE0;
L_80261D58:
c->r[3]=200;
c->r[0] = 0x43300000u;
ST32((c->r[1] + (uint32_t)8), c->r[0]); 
c->f[2].u = c->f[4].u;
c->r[0] = c->r[3] ^ 0x80000000u;
c->f[3].d=0x1.0000080000000p+52;
ST32((c->r[1] + (uint32_t)12), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->f[0].u = LD64(ea); }
{ double v = (double)(float)(c->f[0].d - c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
c->lr = 0x80261D80u; fn_802674C0(c);
c->f[6].d=c->ps1[6]=0x1.0000000000000p+0;
c->f[7].d=c->ps1[7]=0x1.3333340000000p-1;
{ double v = (double)(float)(c->f[6].d - c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
c->f[4].d=c->ps1[4]=0x0.0p+0;
{ double v = (double)(float)(c->f[6].d - c->f[7].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)480); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)484); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[5].u = c->f[4].u;
{ double v = (double)(float)(fma(c->f[2].d, c->f[3].d, c->f[7].d)); c->f[2].d = v; c->ps1[2] = v;  }
c->r[3] = LD32((c->r[31] + (uint32_t)476));
{ uint32_t ea = (c->r[31] + (uint32_t)488); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[6].d * c->f[2].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[1].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[31].d); c->f[2].d = v; c->ps1[2] = v;  }
c->lr = 0x80261DBCu; fn_80262E40(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[0] = 0x1u;
c->r[4] = LD32((c->r[3] + (uint32_t)4));
c->r[3] = LD8((c->r[4] + (uint32_t)6));
c->r[4] = LD32((c->r[4] + (uint32_t)24));
c->r[3] = (uint32_t)((int32_t)c->r[3] * 44);
c->r[3] = c->r[3] + (uint32_t)20;
{ uint32_t ea = (c->r[4] + c->r[3]); STF32(ea, c->f[31].d); } 
ST8((c->r[31] + (uint32_t)604), c->r[0]); 
L_80261DE0:
c->r[3] = LD32((c->r[31] + (uint32_t)340));
c->r[0]=240;
c->cr[0] = CMPU(c->r[3], c->r[0]);
if ((!CRB(1))) { goto L_80261E50; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x0u;
c->lr = 0x80261DFCu; fn_80235E54(c);
c->r[3] = LD32((c->r[31] + (uint32_t)420));
c->r[5]=0;
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[4] = (uint32_t)(int32_t)(int8_t)c->r[5];
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_80261E30; }
ST8((c->r[31] + (uint32_t)433), c->r[5]); 
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[31] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[31] + (uint32_t)430), c->r[0]); 
L_80261E30:
c->r[4] = 0x0u;
c->r[0] = 0x8u;
c->r[3] = c->r[4];
c->ctr = c->r[0];
L_80261E40:
c->r[0] = c->r[4] + (uint32_t)616;
c->r[4] = c->r[4] + (uint32_t)1;
ST8((c->r[31] + c->r[0]), c->r[3]); 
c->ctr--; if ((c->ctr != 0)) {  goto L_80261E40; }
L_80261E50:
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_80261EF8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
;
c->f[2].d=c->ps1[2]=0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)40); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)56); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 4, 0, 0); }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[5].d); } 
{ double v0 = (double)(float)(c->f[4].d * c->f[4].d), v1 = (double)(float)(c->ps1[4] * c->ps1[4]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[4].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[5], c->ps1[4])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[4]), v1 = (double)(float)(c->ps1[4]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80261F5C; }
c->f[0].d=c->ps1[0]=-0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
goto L_80262014;
L_80261F5C:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[5], c->ps1[1])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80261FC8; }
c->cr[0] = FCMP(c->f[5].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80261F8C; }
c->f[3].u = c->f[5].u;
goto L_80261FB0;
L_80261F8C:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[3].u = c->f[0].u;
L_80261FB0:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_80261FC8:
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
c->r[0] = LDS16((c->r[3] + (uint32_t)606));
c->r[5]=p32(&JMath::sincosTable_);
c->f[0].u = c->f[0].u ^ 0x8000000000000000ull;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
c->r[0] = ROTL(c->r[0], 30) & 0x3FF8u;
{ double v0 = -c->f[1].d, v1 = -c->ps1[1]; c->f[1].d = v0; c->ps1[1] = v1; }
{ uint32_t x = c->r[5], y = c->r[0], r = x + y; c->r[3] = r; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[6].d), v1 = (double)(float)(c->ps1[1] * c->f[6].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(c->f[0].d * c->f[6].d), v1 = (double)(float)(c->ps1[0] * c->f[6].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[5] + c->r[0]); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 1, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
L_80262014:
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = c->r[4]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)4); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_802620D8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)100), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 29, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); ST32(ea + 0, c->r[27]); ST32(ea + 4, c->r[28]); ST32(ea + 8, c->r[29]); ST32(ea + 12, c->r[30]); ST32(ea + 16, c->r[31]); } 
c->r[5]=p32(anmMap);
;
c->r[27] = LD8((c->r[5] + (uint32_t)1));
c->r[30]=p32(&eps);
c->r[28] = LD32((c->r[3] + (uint32_t)36));
c->f[30].d=c->ps1[30]=0x0.0p+0;
c->r[31] = (uint32_t)(int32_t)(int8_t)c->r[27];
c->f[31].d=c->ps1[31]=0x1.0000000000000p+5;
goto L_80262224;
L_80262124:
c->r[29] = LD32(c->r[28]);
c->r[0] = 0xFFFFFFFFu;
ST32((c->r[29] + (uint32_t)612), c->r[0]); 
{ uint32_t ea = (c->r[29] + (uint32_t)40); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[29] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[29] + (uint32_t)56); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = c->r[30]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[30].d); } 
{ double v = (double)(float)(c->f[31].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(fma(c->f[2].d, c->f[2].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[2], c->ps1[2], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802621C0; }
c->cr[0] = FCMP(c->f[4].d, c->f[30].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80262184; }
c->f[29].u = c->f[4].u;
goto L_802621A8;
L_80262184:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_802621A8:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_802621C0:
{ uint32_t ea = (c->r[29] + (uint32_t)4); psq_load(c, ea, 2, 0, 0); }
c->r[3] = c->r[29] + (uint32_t)332;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
c->r[4] = 0x1u;
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)452); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[29] + (uint32_t)12); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[29] + (uint32_t)460); psq_store(c, ea, 0, 1, 0); } 
c->f[0].d=c->ps1[0]=0x1.e000000000000p+5;
{ uint32_t ea = (c->r[29] + (uint32_t)600); STF32(ea, c->f[0].d); } 
c->lr = 0x802621F4u; fn_80235E54(c);
c->r[3] = LD32((c->r[29] + (uint32_t)420));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[0] = LD8((c->r[3] + (uint32_t)6));
c->cr[0] = CMPS((int32_t)c->r[31], (int32_t)c->r[0]);
if ((CRB(2))) { goto L_80262220; }
ST8((c->r[29] + (uint32_t)433), c->r[27]); 
c->r[0] = 0x1u;
ST8((c->r[29] + (uint32_t)432), c->r[0]); 
c->r[0] = LD16((c->r[29] + (uint32_t)430));
c->r[0] = c->r[0] | 0x1u;
ST16((c->r[29] + (uint32_t)430), c->r[0]); 
L_80262220:
c->r[28] = LD32((c->r[28] + (uint32_t)12));
L_80262224:
c->cr[0] = CMPU(c->r[28], 0x0u);
if ((!CRB(2))) {  goto L_80262124; }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); c->r[27] = LD32(ea + 0); c->r[28] = LD32(ea + 4); c->r[29] = LD32(ea + 8); c->r[30] = LD32(ea + 12); c->r[31] = LD32(ea + 16); }
c->r[0] = LD32((c->r[1] + (uint32_t)100));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)96;
RET();
}
static void fn_8026264C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[4]=p32(RCMGetManager());
c->r[6] = LD16((c->r[31] + (uint32_t)8));
c->r[0] = LD8((c->r[31] + (uint32_t)10));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[6];
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0];
c->r[4] = LD16((c->r[3] + (uint32_t)38));
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[30] = r; }
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x8026268Cu; fn_8017E848(c);
c->r[0] = LD16(c->r[3]);
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[30];
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(0))) { goto L_802626E0; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x802626B4u; fn_8017E848(c);
c->r[0] = LD16((c->r[3] + (uint32_t)6));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_802626C8; }
c->r[30] = 0x0u;
goto L_802626FC;
L_802626C8:
c->r[3] = LD16((c->r[31] + (uint32_t)8));
c->r[0] = 0xFFFFFFFFu;
c->r[3] = c->r[3] + (uint32_t)-1;
ST8((c->r[31] + (uint32_t)10), c->r[0]); 
c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[3];
goto L_802626FC;
L_802626E0:
c->r[0] = (uint32_t)(int32_t)(int16_t)c->r[30]; SET_CR0(c->r[0]);
if ((!CRB(0))) { goto L_802626FC; }
c->r[3] = LD16((c->r[31] + (uint32_t)8));
c->r[0] = 0x1u;
c->r[3] = c->r[3] + (uint32_t)1;
ST8((c->r[31] + (uint32_t)10), c->r[0]); 
c->r[30] = (uint32_t)(int32_t)(int16_t)c->r[3];
L_802626FC:
c->r[3] = c->r[30] & 0xFFFFu;
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_8026262C(CPU* c) {
c->r[4] = 0x1u;
c->f[0].d=c->ps1[0]=0x0.0p+0;
ST8((c->r[3] + (uint32_t)16), c->r[4]); 
c->r[0] = 0x0u;
{ uint32_t ea = (c->r[3] + (uint32_t)12); STF32(ea, c->f[0].d); } 
ST16((c->r[3] + (uint32_t)8), c->r[0]); 
ST8((c->r[3] + (uint32_t)10), c->r[4]); 
RET();
}
static void fn_80262A90(CPU* c) {
c->r[4] = 0x1u;
c->f[0].d=c->ps1[0]=0x0.0p+0;
ST8((c->r[3] + (uint32_t)16), c->r[4]); 
c->r[0] = 0x0u;
{ uint32_t ea = (c->r[3] + (uint32_t)12); STF32(ea, c->f[0].d); } 
ST16((c->r[3] + (uint32_t)8), c->r[0]); 
ST8((c->r[3] + (uint32_t)10), c->r[4]); 
ST8((c->r[3] + (uint32_t)32), c->r[0]); 
RET();
}
static void fn_80262CCC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
ST32((c->r[3] + (uint32_t)16), c->r[4]); 
c->r[3] = c->r[31] + (uint32_t)28;
ST32((c->r[31] + (uint32_t)24), c->r[6]); 
ST32((c->r[31] + (uint32_t)20), c->r[5]); 
c->lr = 0x80262CF4u; fn_800A9714(c);
c->r[3] = c->r[31] + (uint32_t)76;
c->lr = 0x80262CFCu; fn_800A9714(c);
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = c->r[31] + (uint32_t)28;
c->lr = 0x80262D08u; fn_8024B230(c);
c->r[3] = LD32((c->r[31] + (uint32_t)8));
c->r[4] = c->r[31] + (uint32_t)76;
c->lr = 0x80262D14u; fn_8024B230(c);
c->r[3] = c->r[31];
c->lr = 0x80262D1Cu; fn_80262D30(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_80262D30(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
ST32((c->r[1] + (uint32_t)44), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)136));
;
;
;
fn_80262A90(c);
c->r[0] = 0x0u;
c->r[3] = c->r[31] + (uint32_t)28;
ST8((c->r[31] + (uint32_t)148), c->r[0]); 
c->lr = 0x80262D68u; fn_800A9714(c);
c->r[3] = c->r[31] + (uint32_t)76;
c->lr = 0x80262D70u; fn_800A9714(c);
c->r[3] = LD32((c->r[31] + (uint32_t)24));
c->r[4] = c->r[1] + (uint32_t)8;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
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
c->lr = 0x80262DA8u; fn_8024B6D4(c);
c->r[3] = LD32((c->r[31] + (uint32_t)8));
c->lr = 0x80262DB0u; fn_8024B914(c);
c->r[3] = LD32((c->r[31] + (uint32_t)24));
c->r[4] = c->r[1] + (uint32_t)8;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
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
c->lr = 0x80262DE8u; fn_8024B6D4(c);
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->lr = 0x80262DF0u; fn_8024B914(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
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
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)140); STF32(ea, c->f[0].d); } 
c->r[31] = LD32((c->r[1] + (uint32_t)44));
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_80262E40(CPU* c) {
{ uint32_t ea = (c->r[3] + (uint32_t)144); STF32(ea, c->f[1].d); } 
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)152); STF32(ea, c->f[2].d); } 
c->cr[0] = FCMP(c->f[0].d, c->f[4].d);
{ uint32_t ea = (c->r[3] + (uint32_t)156); STF32(ea, c->f[3].d); } 
if ((!CRB(2))) { goto L_80262E5C; }
{ uint32_t ea = (c->r[3] + (uint32_t)152); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
L_80262E5C:
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[3] + (uint32_t)160); STF32(ea, c->f[4].d); } 
c->cr[0] = FCMP(c->f[0].d, c->f[5].d);
if ((!CRB(2))) { goto L_80262E70; }
{ uint32_t ea = (c->r[3] + (uint32_t)156); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
L_80262E70:
{ uint32_t ea = (c->r[3] + (uint32_t)164); STF32(ea, c->f[5].d); } 
RET();
}
static void fn_80262E78(CPU* c) {
c->f[0].d=c->ps1[0]=0x0.0p+0;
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
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
L_80262EAC:
{ uint32_t ea = (c->r[3] + (uint32_t)140); STF32(ea, c->f[1].d); } 
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_80262EB8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)20); ST32(ea + 0, c->r[29]); ST32(ea + 4, c->r[30]); ST32(ea + 8, c->r[31]); } 
c->r[29] = c->r[3];
c->r[30] = 0xFFFFFFFFu;
c->r[0] = LD8((c->r[3] + (uint32_t)148));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_80262FC4; }
c->lr = 0x80262EE0u; fn_80262FDC(c);
c->r[3] = c->r[29];
c->lr = 0x80262EE8u; fn_80263268(c);
c->r[3] = c->r[29];
c->lr = 0x80262EF0u; fn_802633B4(c);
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
c->r[4]=p32(RCMGetManager());
c->r[6] = LD16((c->r[31] + (uint32_t)8));
c->r[0] = LD8((c->r[31] + (uint32_t)10));
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[29] = (uint32_t)(int32_t)(int16_t)c->r[6];
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0];
c->r[4] = LD16((c->r[3] + (uint32_t)38));
{ uint32_t x = c->r[29], y = c->r[0], r = x + y; c->r[29] = r; }
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x80262F50u; fn_8017E848(c);
c->r[0] = LD16(c->r[3]);
c->r[3] = (uint32_t)(int32_t)(int16_t)c->r[29];
c->cr[0] = CMPS((int32_t)c->r[3], (int32_t)c->r[0]);
if ((CRB(0))) { goto L_80262FA4; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x80262F78u; fn_8017E848(c);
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
RET();
}
static void fn_80262FDC(CPU* c) {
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
c->lr = 0x80263018u; fn_8024B914(c);
c->r[3] = LD32((c->r[31] + (uint32_t)8));
c->lr = 0x80263020u; fn_8024B914(c);
c->r[5] = LD32((c->r[31] + (uint32_t)24));
c->r[3] = c->r[31] + (uint32_t)76;
c->r[4] = c->r[31] + (uint32_t)28;
c->lr = 0x80263030u; fn_800A9774(c);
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
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32((c->r[5] + (uint32_t)4));
c->r[6] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[5] = LD16((c->r[5] + (uint32_t)8));
c->r[3] = LD32((c->r[6] + (uint32_t)1244));
c->lr = 0x80263088u; fn_8017E874(c);
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
L_802630A0:
c->r[4] = LD32((c->r[31] + (uint32_t)16));
;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 3, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
c->f[2].d=c->ps1[2]=0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 4, 0, 0); } 
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[3].d - c->f[1].d), v1 = (double)(float)(c->ps1[3] - c->ps1[1]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 1, 1, 0); } 
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[29].d = v; c->ps1[29] = v; }
{ double v0 = (double)(float)(fma(c->f[29].d, c->f[29].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[29], c->ps1[29], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8026314C; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80263110; }
c->f[31].u = c->f[4].u;
goto L_80263134;
L_80263110:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_80263134:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_8026314C:
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[4] = c->r[1] + (uint32_t)20;
{ uint32_t ea = (c->r[31] + (uint32_t)160); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = 0x7Au;
{ uint32_t ea = (c->r[31] + (uint32_t)152); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[3].d=c->ps1[3]=0x0.0p+0;
c->lr = 0x80263168u; fn_8024B6D4(c);
L_80263168:
c->r[3] = LD32((c->r[31] + (uint32_t)8));
c->r[0] = LD8((c->r[3] + (uint32_t)40));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((!CRB(2))) { goto L_80263234; }
c->r[3] = LD32((c->r[31] + (uint32_t)12));
c->r[4] = LD32((c->r[31] + (uint32_t)16));
c->lr = 0x80263184u; fn_8017EB2C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)12));
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x80263190u; fn_80180378(c);
c->f[2].d=c->ps1[2]=0x0.0p+0;
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[3])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80263218; }
c->cr[0] = FCMP(c->f[4].d, c->f[2].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802631DC; }
c->f[30].u = c->f[4].u;
goto L_80263200;
L_802631DC:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_80263200:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_80263218:
c->r[3] = LD32((c->r[31] + (uint32_t)8));
c->r[4] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[31] + (uint32_t)164); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[5] = 0x79u;
{ uint32_t ea = (c->r[31] + (uint32_t)156); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[3].d=c->ps1[3]=0x0.0p+0;
c->lr = 0x80263234u; fn_8024B6D4(c);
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
RET();
}
static void fn_80263268(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
ST32((c->r[1] + (uint32_t)44), c->r[31]); 
c->r[31] = c->r[3];
;
c->r[4] = LD32((c->r[31] + (uint32_t)24));
{ uint32_t ea = (c->r[4] + (uint32_t)24); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)40); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 2, 0, 0); }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[5].d); } 
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[5], c->ps1[2])); c->f[6].d = v0; c->ps1[6] = v1;  }
{ double v0 = (double)(float)(c->f[6].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[6].d = v0; c->ps1[6] = v1;  }
c->cr[0] = FCMP(c->f[6].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80263318; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[6].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_802632DC; }
c->f[4].u = c->f[6].u;
goto L_80263300;
L_802632DC:
{ double v = 1.0 / sqrt(c->f[6].d); c->f[5].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[5].d; c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[5].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[5].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[6].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[4].u = c->f[0].u;
L_80263300:
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[4].d), v1 = (double)(float)(c->ps1[1] * c->f[4].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[4].d), v1 = (double)(float)(c->ps1[0] * c->f[4].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
L_80263318:
{ uint32_t ea = (c->r[31] + (uint32_t)144); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[3].d), v1 = (double)(float)(c->ps1[0] * c->f[3].d); c->f[0].d = v0; c->ps1[0] = v1;  }
c->r[3] = LD32((c->r[31] + (uint32_t)20));
{ double v0 = (double)(float)(c->f[1].d * c->f[3].d), v1 = (double)(float)(c->ps1[1] * c->f[3].d); c->f[1].d = v0; c->ps1[1] = v1;  }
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
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->r[3] = LD32((c->r[31] + (uint32_t)12));
c->r[4] = LD32((c->r[31] + (uint32_t)16));
c->lr = 0x80263384u; fn_8017EB2C(c);
c->r[3] = LD32((c->r[31] + (uint32_t)12));
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x80263390u; fn_80180378(c);
c->r[3] = LD32((c->r[31] + (uint32_t)12));
c->lr = 0x80263398u; fn_80180370(c);
c->r[3] = LD32((c->r[31] + (uint32_t)16));
{ uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[1].d); } 
c->r[0] = LD32((c->r[1] + (uint32_t)52));
c->r[31] = LD32((c->r[1] + (uint32_t)44));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_802633B4(CPU* c) {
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
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32((c->r[5] + (uint32_t)4));
c->r[6] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[5] = LD16((c->r[5] + (uint32_t)8));
c->r[3] = LD32((c->r[6] + (uint32_t)1244));
c->lr = 0x8026341Cu; fn_8017E874(c);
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
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 3, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d - c->f[1].d), v1 = (double)(float)(c->ps1[2] - c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 2, 1, 0); }
c->f[1].d=c->ps1[1]=0x0.0p+0;
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 2, 1, 0); } 
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ double v0 = (double)(float)(fma(c->f[31].d, c->f[31].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[31], c->ps1[31], c->ps1[3])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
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
RET();
}
static void fn_802634A8(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[5] = 0x7Au;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->f[2].u = c->f[1].u;
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->f[3].u = c->f[1].u;
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->lr = 0x802634D4u; fn_8024B6D4(c);
c->r[3] = c->r[31];
c->lr = 0x802634DCu; fn_80262FDC(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802634F0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
c->f[2].u = c->f[1].u;
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = c->r[5];
c->f[3].u = c->f[1].u;
c->r[5] = 0x79u;
c->r[3] = LD32((c->r[3] + (uint32_t)8));
c->lr = 0x80263520u; fn_8024B6D4(c);
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[4] = c->r[31];
c->r[3] = LD32((c->r[30] + (uint32_t)4));
c->r[5] = 0x7Au;
c->f[2].u = c->f[1].u;
c->f[3].u = c->f[1].u;
c->lr = 0x8026353Cu; fn_8024B6D4(c);
c->r[3] = c->r[30];
c->lr = 0x80263544u; fn_80262FDC(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_8024B544(CPU* c) {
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
c->lr = 0x8024B5A8u; fn_8024B290(c);
c->r[3] = c->r[30];
c->r[4] = c->r[31];
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x8024B5B8u; fn_800AA504(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x8024B5C0u; fn_800AA4A0(c);
;
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
c->f[28].u = c->f[1].u;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[28].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024B5FC; }
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
goto L_8024B664;
L_8024B5FC:
{ uint32_t ea = (c->r[30] + (uint32_t)4); psq_load(c, ea, 3, 0, 0); }
;
{ uint32_t ea = (c->r[31] + (uint32_t)4); psq_load(c, ea, 2, 0, 0); }
c->r[3]=p32(&JMath::atanTable_);
{ uint32_t ea = c->r[30]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[3].d * c->f[2].d), v1 = (double)(float)(c->ps1[3] * c->ps1[2]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ uint32_t ea = c->r[31]; psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(fma(c->f[0].d, c->f[2].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[0], c->ps1[2], c->ps1[3])); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->lr = 0x8024B624u; fn_80026AE0(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[27].d = v; c->ps1[27] = v;  }
c->f[1].u = c->f[27].u;
c->lr = 0x8024B634u; fn_8010BF54(c);
{ double v = (double)(float)c->f[1].d; c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
c->f[1].u = c->f[27].u;
{ double v = (double)(float)(c->f[3].d / c->f[28].d); c->f[26].d = v; c->ps1[26] = v;  }
{ double v0 = (double)(float)(c->f[2].d * c->f[26].d), v1 = (double)(float)(c->ps1[2] * c->f[26].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[26].d), v1 = (double)(float)(c->ps1[0] * c->f[26].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_store(c, ea, 0, 1, 0); } 
c->lr = 0x8024B65Cu; fn_8010B9EC(c);
{ double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[0].d); } 
L_8024B664:
c->r[3] = c->r[1] + (uint32_t)20;
c->r[4] = c->r[29] + (uint32_t)24;
c->r[5] = c->r[29] + (uint32_t)8;
c->lr = 0x8024B674u; fn_800AA594(c);
{ uint32_t ea = (c->r[29] + (uint32_t)44); STF32(ea, c->f[29].d); } 
c->r[0] = 0x1u;
c->f[0].d=c->ps1[0]=0x0.0p+0;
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
RET();
}
static void fn_8024B6D4(CPU* c) {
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
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v0 = (double)(float)(c->f[7].d * c->f[7].d), v1 = (double)(float)(c->ps1[7] * c->ps1[7]); c->f[7].d = v0; c->ps1[7] = v1;  }
c->f[4].d=c->ps1[4]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[5].d, c->f[5].d, c->f[7].d)), v1 = (double)(float)(fma(c->ps1[5], c->ps1[5], c->ps1[7])); c->f[8].d = v0; c->ps1[8] = v1;  }
{ double v = (double)(float)(c->f[4].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[8].d + c->ps1[7]), v1 = (double)(float)(c->ps1[7]); c->f[8].d = v0; c->ps1[8] = v1;  }
c->cr[0] = FCMP(c->f[8].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8024B7FC; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[8].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024B7C0; }
c->f[6].u = c->f[8].u;
goto L_8024B7E4;
L_8024B7C0:
{ double v = 1.0 / sqrt(c->f[8].d); c->f[7].d = v;  }
c->f[5].d=c->ps1[5]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[7].d; c->f[7].d = v; c->ps1[7] = v;  }
{ double v = (double)(float)(c->f[7].d * c->f[7].d); c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[7].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(-fma(c->f[8].d, c->f[4].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[5].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[6].u = c->f[0].u;
L_8024B7E4:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[4].d * c->f[6].d), v1 = (double)(float)(c->ps1[4] * c->f[6].d); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[6].d), v1 = (double)(float)(c->ps1[0] * c->f[6].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_8024B7FC:
c->r[5] = c->r[4];
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x8024B808u; fn_8024B544(c);
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_8024B914(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[0] = LD8((c->r[3] + (uint32_t)40));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_8024B95C; }
c->lr = 0x8024B938u; fn_8024BEA0(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8024B94C; }
c->r[0] = 0x0u;
ST8((c->r[31] + (uint32_t)40), c->r[0]); 
goto L_8024B95C;
L_8024B94C:
c->r[3] = c->r[31];
c->lr = 0x8024B954u; fn_8024B974(c);
c->r[3] = c->r[31];
c->lr = 0x8024B95Cu; fn_8024BE6C(c);
L_8024B95C:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[3] = LD8((c->r[31] + (uint32_t)40));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_8024B974(CPU* c) {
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
c->lr = 0x8024B9B0u; fn_8024BB58(c);
goto L_8024BA08;
L_8024B9B4:
{ uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)28); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)32); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)36); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
L_8024BA08:
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[3];
c->lr = 0x8024BA14u; fn_800AA60C(c);
;
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024BA4C; }
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
goto L_8024BA8C;
L_8024BA4C:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024BA60; }
goto L_8024BA80;
L_8024BA60:
{ double v = 1.0 / sqrt(c->f[1].d); c->f[4].d = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_8024BA80:
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[3];
c->lr = 0x8024BA8Cu; fn_800AA5F0(c);
L_8024BA8C:
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+1;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[10].d = v; c->ps1[10] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[6].d); c->f[12].d = v; c->ps1[12] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[11].d = v; c->ps1[11] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[10].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[11].d); c->f[7].d = v; c->ps1[7] = v;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[13].d = v; c->ps1[13] = v;  }
c->r[3] = LD32((c->r[31] + (uint32_t)4));
{ double v = (double)(float)(c->f[12].d * c->f[6].d); c->f[9].d = v; c->ps1[9] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[10].d); c->f[8].d = v; c->ps1[8] = v;  }
{ double v = (double)(float)(c->f[7].d * c->f[6].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[13].d * c->f[10].d); c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[9].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[7].d * c->f[11].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[7].d * c->f[10].d); c->f[7].d = v; c->ps1[7] = v;  }
{ double v = (double)(float)(c->f[13].d * c->f[6].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[8].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[5].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[7].d + c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = c->r[3]; STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[5].d + c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[12].d * c->f[10].d); c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(c->f[13].d * c->f[11].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)4); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[31].d - c->f[8].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ double v = (double)(float)(c->f[7].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[6].d - c->f[5].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[6].d + c->f[5].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d - c->f[9].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)20); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)24); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)32); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)36); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
static void fn_8024BB58(CPU* c) {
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
c->lr = 0x8024BB8Cu; fn_8024BB9C(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_8024BB9C(CPU* c) {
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
c->lr = 0x8024BBD8u; fn_800AA60C(c);
;
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024BC10; }
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)36); STF32(ea, c->f[0].d); } 
goto L_8024BC50;
L_8024BC10:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024BC24; }
goto L_8024BC44;
L_8024BC24:
{ double v = 1.0 / sqrt(c->f[1].d); c->f[4].d = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_8024BC44:
c->r[3] = c->r[30];
c->r[4] = c->r[1] + (uint32_t)24;
c->lr = 0x8024BC50u; fn_800AA5F0(c);
L_8024BC50:
c->r[3] = c->r[31];
c->r[4] = c->r[31];
c->lr = 0x8024BC5Cu; fn_800AA60C(c);
;
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024BC94; }
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
goto L_8024BCD4;
L_8024BC94:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024BCA8; }
goto L_8024BCC8;
L_8024BCA8:
{ double v = 1.0 / sqrt(c->f[1].d); c->f[4].d = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_8024BCC8:
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x8024BCD4u; fn_800AA5F0(c);
L_8024BCD4:
c->r[3] = c->r[1] + (uint32_t)24;
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x8024BCE0u; fn_800AA60C(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_8024BCF8; }
c->f[1].u = c->f[1].u ^ 0x8000000000000000ull;
c->r[31] = 0x1u;
goto L_8024BCFC;
L_8024BCF8:
c->r[31] = 0x0u;
L_8024BCFC:
;
c->f[4].d=c->ps1[4]=0x1.0000000000000p+0;
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[4].d - c->f[1].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[3].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024BD28; }
{ double v = (double)(float)(c->f[4].d - c->f[30].d); c->f[31].d = v; c->ps1[31] = v;  }
goto L_8024BDE4;
L_8024BD28:
c->cr[0] = FCMP(c->f[1].d, c->f[4].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_8024BD3C; }
c->f[31].d=c->ps1[31]=0x0.0p+0;
goto L_8024BDB0;
L_8024BD3C:
c->f[0].d=c->ps1[0]=-0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024BD54; }
c->f[31].d=c->ps1[31]=0x1.921fb60000000p+1;
goto L_8024BDB0;
L_8024BD54:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_8024BD8C; }
c->f[0].u = c->f[1].u ^ 0x8000000000000000ull;
c->f[1].d=c->ps1[1]=0x1.ffc0000000000p+9;
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x8024BD70u; fn_800FF554(c);
;
c->r[0] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[3]=p32(&JMath::asinAcosTable_);
c->f[0].d=c->ps1[0]=0x1.921fb60000000p+0;
{ uint32_t ea = (c->r[3] + c->r[0]); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[31].d = v; c->ps1[31] = v;  }
goto L_8024BDB0;
L_8024BD8C:
c->f[0].d=c->ps1[0]=0x1.ffc0000000000p+9;
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x8024BD98u; fn_800FF554(c);
;
c->r[0] = ROTL(c->r[3], 2) & 0xFFFFFFFCu;
c->r[3]=p32(&JMath::asinAcosTable_);
c->f[0].d=c->ps1[0]=0x1.921fb60000000p+0;
{ uint32_t ea = (c->r[3] + c->r[0]); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[1].d); c->f[31].d = v; c->ps1[31] = v;  }
L_8024BDB0:
c->f[1].u = c->f[31].u;
c->lr = 0x8024BDB8u; fn_8010BF54(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ double v = (double)(float)c->f[1].d; c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[30].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[0].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
c->lr = 0x8024BDCCu; fn_8010BF54(c);
{ double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[30].d * c->f[31].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[0].d / c->f[29].d); c->f[31].d = v; c->ps1[31] = v;  }
c->lr = 0x8024BDDCu; fn_8010BF54(c);
{ double v = (double)(float)c->f[1].d; c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[0].d / c->f[29].d); c->f[30].d = v; c->ps1[30] = v;  }
L_8024BDE4:
c->r[0] = c->r[31] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8024BDF0; }
c->f[30].u = c->f[30].u ^ 0x8000000000000000ull;
L_8024BDF0:
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ double v = (double)(float)(c->f[30].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)24); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(c->f[30].d * c->f[2].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)28); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(fma(c->f[31].d, c->f[1].d, c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); double v = LDF32(ea); c->f[5].d = v; c->ps1[5] = v; }
{ double v = (double)(float)(c->f[30].d * c->f[4].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)32); double v = LDF32(ea); c->f[4].d = v; c->ps1[4] = v; }
{ double v = (double)(float)(fma(c->f[31].d, c->f[3].d, c->f[2].d)); c->f[6].d = v; c->ps1[6] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)36); double v = LDF32(ea); c->f[3].d = v; c->ps1[3] = v; }
{ double v = (double)(float)(c->f[30].d * c->f[5].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = c->r[30]; STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(fma(c->f[31].d, c->f[4].d, c->f[1].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[30] + (uint32_t)4); STF32(ea, c->f[6].d); } 
{ double v = (double)(float)(fma(c->f[31].d, c->f[3].d, c->f[2].d)); c->f[1].d = v; c->ps1[1] = v;  }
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
RET();
}
static void fn_8024BE6C(CPU* c) {
{ uint32_t ea = (c->r[3] + (uint32_t)48); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)52); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) RET();
{ uint32_t ea = (c->r[3] + (uint32_t)44); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d + c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)48); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)48); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)52); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[0].d, c->f[1].d);
if ((!CRB(1))) RET();
{ uint32_t ea = (c->r[3] + (uint32_t)48); STF32(ea, c->f[1].d); } 
RET();
}
static void fn_8024BEA0(CPU* c) {
{ uint32_t ea = (c->r[3] + (uint32_t)56); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
c->r[0] = GET_CR();
c->r[3] = ROTL(c->r[0], 2) & 0x1u;
RET();
}
template<void (*f)(CPU*)> static void run(void *self,u32 a=0,u32 b=0,u32 d=0){
 alignas(16) u8 stack[2048];CPU c={};c.r[1]=p32(stack+sizeof(stack)-48);
 c.r[3]=p32(self);c.r[4]=a;c.r[5]=b;c.r[6]=d;f(&c);
}
struct Actor;
struct Supervisor final:GeoObjSupervisor{
 static Supervisor*cur;JSUList<Actor> items;
 Supervisor(){items.initiate();ItemThunder::entrySuperVisor(this);}
 ~Supervisor()override{if(cur==this)cur=nullptr;}
 void calc()override{}void reset()override{}
 void thunderDownAll()override{if(RCMGetManager()&&GetKartCtrl())run<fn_802620D8>(this);}
};
Supervisor*Supervisor::cur=nullptr;
struct Interrupt{u32 reserved;const CrsData::SObject *row;u16 node;s8 dir;u8 pad;float at;u8 changed;u8 reserved2[3];TVec3f pos;u8 flag;};
struct Walk{
 void*unused;TFreeRotate*rotZ,*rotY;CrsGround*ground;
 u8 r10[0x78];Interrupt*route;u8 r8c[0x1c];
 TFreeRotate z,y;CrsGround localGround;Interrupt path;
 explicit Walk(const CrsData::SObject&r):unused(nullptr),rotZ(&z),rotY(&y),ground(&localGround),r10{},route(&path),r8c{},localGround(RCMGetCourse()),path{}{
    path.row=&r;path.node=0;path.dir=1;wr<TVec3f>(p32(this)+0x7c,r.position);
 }
};
struct Actor final:TMapObjHioNode,StateObserver,JKRDisposer {
 JSULink<Actor> link;J3DAnmObjMaterial skin;TAnmPlayer player;alignas(4) u8 actorData[0xbc]{};
 bool ready=false;Walk localWalk;CrsGround ground;static J3DAnmTexPattern*pattern;
 Actor(const CrsData::SObject&r):TMapObjHioNode(r),link(this),localWalk(r),ground(RCMGetCourse()){
    wr<float>(p32(this)+0x1e4,.015f);wr<float>(p32(this)+0x1e8,.3f);wr<u32>(p32(this)+0x250,50);
    wr<u16>(p32(this)+0x260,r.mParam4>0?r.mParam4:4000);wr<u32>(p32(this)+0x1dc,p32(&localWalk));wr<u32>(p32(this)+0x270,p32(&ground));
    if(!mAnmCtrl)mAnmCtrl=new AnmController;createSoundMgr();TAnmPlayer::resetAnimations(clips,3);
    if(!Supervisor::cur)Supervisor::cur=new Supervisor;if(Supervisor::cur)Supervisor::cur->items.append(&link);
 }
 const char*getBmdFileName()override{return "/Objects/Poihana1.bmd";}
 const char*getShadowBmdFileName()override{return "/Objects/Poihana1Shadow.bmd";}
 GeoObjSupervisor*getSupervisor()override{return Supervisor::cur;}
 void loadAnimation()override{
    auto d=mModel.getModelData();pattern=nullptr;if(!d)return;
    for(auto &c:clips)if(!ObjUtility::getPtrCourseArc((char*)c.mBckName))return;
    TAnmPlayer::loadAnimations(clips,3,d,ResMgr::mcArcCourse);
    if(auto p=ObjUtility::getPtrCourseArc((char*)"/Objects/Poihana1.btp"))J3DAnmObjMaterial::setupTexPatternAnmData(&pattern,d,p);
 }
 void createModel(JKRSolidHeap*h,u32 n)override{
    if(!mModel.getModelData()||!mModel.createModel(h,n,0x80000))return;
    for(auto &c:clips)if(!c.mTransAnm||!c.mCalcAnm)return;
    if(!mAnmCtrl)return;TAnmPlayer::registAnimations(mAnmCtrl,&mModel,clips,3);
    skin.setExModel(&mModel);if(pattern)skin.attach(pattern);ready=true;
 }
 void createColModel(J3DModelData*d)override{
    if(!d)return;static bool init=false;static float ch;
    if(!init&&mScale.x!=0){ch=270.f*mScale.y/mScale.x;init=true;}
    createBoundsCylinder(d,200.f,ch);if(mBounds)setColObjPos(TVec3f(0,-230,0),0);
 }
 bool pathValid()const{if(!RCMGetManager()||!RCMGetCourse()||!RCMGetCourse()->getCrsData()||!IsPathMove())return false;
    auto p=RCMGetCourse()->getCrsData()->getPathData(mObjData->pathID);return p&&p->pointCount>=2;}
 void reset()override{if(ready&&mBounds&&pathValid())run<fn_8025FEE0>(this);else{resetObject();ResetState();}}
 void update()override{if(skin.getAnmBase())skin.anmFrameProc();GeographyObj::update();}
 void doKartColCallBack(int k)override{if(ready&&GetKartCtrl()&&unsigned(k)<8&&GetKartCtrl()->getKartBody(k))run<fn_802601C4>(this,k);}
 void getKartThrowDirPow(TVec3f*v,float*w,int k)override{if(v)run<fn_80261EF8>(this,p32(v),k);if(w)*w=float(rd<int>(p32(this)+0x250));}
 void calc()override{if(!ready||!pathValid())return;
    run<fn_80262EB8>(&localWalk);ExecuteState();player.update();if(mShadowMdl)moveShadowModel();}
 void InitExec()override{
    switch(getState()){case 0:run<fn_80260474>(this);break;case 1:run<fn_80260A30>(this);break;
        case 2:run<fn_80260FA8>(this);break;case 3:run<fn_802610F4>(this);break;
        case 4:run<fn_802612F4>(this);break;case 5:run<fn_80261378>(this);break;case 6:run<fn_80261A10>(this);break;}
 }
 void MoveExec()override{
    switch(getState()){case 0:run<fn_802604DC>(this);break;case 1:run<fn_80260D64>(this);break;
        case 2:run<fn_80261078>(this);break;case 3:run<fn_8026110C>(this);break;
        case 4:run<fn_80261304>(this);break;case 5:run<fn_80261450>(this);break;case 6:run<fn_80261B8C>(this);break;}
 }
};
J3DAnmTexPattern *Actor::pattern=nullptr;
static_assert(__builtin_offsetof(Actor,player)==0x1a0&&__builtin_offsetof(Actor,actorData)==0x1b8&&__builtin_offsetof(Actor,ready)==0x274);
static_assert(__builtin_offsetof(Walk,route)==0x88&&sizeof(Interrupt)==0x24);
#undef R
#undef V
#undef F
#undef CRB
#undef GET_CR
#undef SET_CRB
#undef SET_CR0
#undef ROTL
#undef RET
}
GeographyObj*ddNewRetailPoihana(const CrsData::SObject&r){return new ddPoihana::Actor(r);}

// Daisy Cruiser's fan is a simple model, rotated every logic tick via the
// original unit-quaternion kernels. Its speed also drives the original cue.
namespace ddVent {
using namespace ddPoihana;
static void fn_80235DE8(CPU*c){p<StateObserver>(c->r[3])->ExecuteState();}
static void fn_8011EDDC(CPU*c){if(c->r[3])p<GameAudio::ObjectSoundMgr>(c->r[3])->setSeWithVelocityP(c->r[4],float(c->f[1].d));}
#define RET() return
#define CRB(n) ((c->cr[(n)>>2]>>(3-((n)&3)))&1)
#define SET_CRB(n,v) do{int bit=3-((n)&3);c->cr[(n)>>2]=(c->cr[(n)>>2]&~(1<<bit))|((v)<<bit);}while(0)
static void fn_80292580(CPU*);
static void fn_80292734(CPU*);
static void fn_802927D4(CPU*);
static void fn_8029293C(CPU*);
static void fn_80292990(CPU*);
static void fn_80292AD0(CPU*);
static void fn_80292B24(CPU*);
static void fn_80292580(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 29, 0, 0); } 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x802925B0u; fn_801F6FE4(c);
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[0] = 0x0u;
c->f[6].d=c->ps1[6]=0x0.0p+0;
c->r[3] = c->r[3] & 0xFFFFFFDFu;
c->f[5].d=c->ps1[5]=0x1.0000000000000p+0;
ST32((c->r[31] + (uint32_t)236), c->r[3]); 
c->f[3].d=c->ps1[3]=0x1.0000000000000p+1;
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->f[1].d=0x1.99999a0000000p-5;
c->r[3] = c->r[3] & 0xFFFFFFFDu;
ST32((c->r[31] + (uint32_t)236), c->r[3]); 
ST32((c->r[31] + (uint32_t)240), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)344); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)348); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)352); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)356); STF32(ea, c->f[5].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)28); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)44); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)60); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[12].d = v; c->ps1[12] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)352); double v = LDF32(ea); c->f[13].d = v; c->ps1[13] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[12].d); c->f[30].d = v; c->ps1[30] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)344); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[13].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[31].d); c->f[9].d = v; c->ps1[9] = v;  }
{ double v = (double)(float)(c->f[30].d * c->f[12].d); c->f[11].d = v; c->ps1[11] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[29].d = v; c->ps1[29] = v;  }
{ double v = (double)(float)(c->f[9].d * c->f[31].d); c->f[8].d = v; c->ps1[8] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[13].d); c->f[10].d = v; c->ps1[10] = v;  }
{ double v = (double)(float)(c->f[5].d - c->f[11].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[9].d * c->f[12].d); c->f[7].d = v; c->ps1[7] = v;  }
{ double v = (double)(float)(c->f[29].d * c->f[13].d); c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[10].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[9].d * c->f[13].d); c->f[9].d = v; c->ps1[9] = v;  }
{ double v = (double)(float)(c->f[29].d * c->f[12].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[7].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[5].d - c->f[8].d); c->f[12].d = v; c->ps1[12] = v;  }
{ double v = (double)(float)(c->f[9].d + c->f[3].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[7].d + c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[30].d * c->f[13].d); c->f[8].d = v; c->ps1[8] = v;  }
{ double v = (double)(float)(c->f[29].d * c->f[31].d); c->f[7].d = v; c->ps1[7] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)24); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[12].d - c->f[10].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)32); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[9].d - c->f[3].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[8].d - c->f[7].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)36); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[8].d + c->f[7].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[12].d - c->f[11].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)48); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)52); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)360); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)364); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)368); STF32(ea, c->f[6].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)372); STF32(ea, c->f[5].d); } 
c->lr = 0x802926A4u; fn_8010BF54(c);
{ double v = (double)(float)c->f[1].d; c->f[31].d = v; c->ps1[31] = v;  }
c->f[1].d=0x1.99999a0000000p-5;
c->lr = 0x802926B0u; fn_8010B9EC(c);
{ uint32_t ea = (c->r[31] + (uint32_t)360); STF32(ea, c->f[31].d); } 
{ double v = (double)(float)c->f[1].d; c->f[3].d = v; c->ps1[3] = v;  }
c->f[2].d=c->ps1[2]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)364); STF32(ea, c->f[2].d); } 
c->f[1].d=0x1.eb851e0000000p-7;
{ uint32_t ea = (c->r[31] + (uint32_t)368); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)372); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)376); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)380); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)384); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)388); STF32(ea, c->f[0].d); } 
c->lr = 0x802926E4u; fn_8010BF54(c);
{ double v = (double)(float)c->f[1].d; c->f[31].d = v; c->ps1[31] = v;  }
c->f[1].d=0x1.eb851e0000000p-7;
c->lr = 0x802926F0u; fn_8010B9EC(c);
{ uint32_t ea = (c->r[31] + (uint32_t)376); STF32(ea, c->f[31].d); } 
{ double v = (double)(float)c->f[1].d; c->f[1].d = v; c->ps1[1] = v;  }
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)380); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)384); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)388); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[29].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_80292734(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = c->r[31] + (uint32_t)332;
c->lr = 0x80292750u; fn_80235DE8(c);
c->r[0] = LD16((c->r[31] + (uint32_t)338));
c->f[1].d=c->ps1[1]=0x1.3333340000000p-2;
c->cr[0] = CMPS((int32_t)c->r[0], 2);
if ((CRB(2))) { goto L_80292784; }
if ((!CRB(0))) { goto L_80292774; }
c->cr[0] = CMPS((int32_t)c->r[0], 0);
if ((CRB(2))) { goto L_802927B0; }
if ((!CRB(0))) { goto L_802927A4; }
goto L_802927B0;
L_80292774:
c->cr[0] = CMPS((int32_t)c->r[0], 4);
if ((!CRB(0))) { goto L_802927B0; }
goto L_8029278C;
goto L_802927B0;
L_80292784:
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
goto L_802927B0;
L_8029278C:
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)392); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->f[2].d=c->ps1[2]=0x1.6666660000000p-1;
{ double v = (double)(float)(c->f[1].d - c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
goto L_802927B0;
L_802927A4:
c->f[1].d=c->ps1[1]=0x1.6666660000000p-1;
{ uint32_t ea = (c->r[31] + (uint32_t)392); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_802927B0:
c->r[4] = 0x40000u;
c->r[3] = LD32((c->r[31] + (uint32_t)324));
c->r[4] = c->r[4] + (uint32_t)127;
c->lr = 0x802927C0u; fn_8011EDDC(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_802927D4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)16); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_store(c, ea, 31, 0, 0); } 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = c->r[31] + (uint32_t)344;
c->r[5] = c->r[3];
c->lr = 0x802927FCu; fn_800AA594(c);
c->r[3] = c->r[31] + (uint32_t)344;
c->r[4] = c->r[3];
c->lr = 0x80292808u; fn_800AA60C(c);
;
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80292840; }
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)344); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)348); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)352); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)356); STF32(ea, c->f[0].d); } 
goto L_80292880;
L_80292840:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80292854; }
goto L_80292874;
L_80292854:
{ double v = 1.0 / sqrt(c->f[1].d); c->f[4].d = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_80292874:
c->r[3] = c->r[31] + (uint32_t)344;
c->r[4] = c->r[3];
c->lr = 0x80292880u; fn_800AA5F0(c);
L_80292880:
{ uint32_t ea = (c->r[31] + (uint32_t)348); double v = LDF32(ea); c->f[6].d = v; c->ps1[6] = v; }
c->f[3].d=c->ps1[3]=0x1.0000000000000p+1;
{ uint32_t ea = (c->r[31] + (uint32_t)352); double v = LDF32(ea); c->f[10].d = v; c->ps1[10] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[6].d); c->f[12].d = v; c->ps1[12] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)344); double v = LDF32(ea); c->f[11].d = v; c->ps1[11] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[10].d); c->f[2].d = v; c->ps1[2] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)356); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[3].d * c->f[11].d); c->f[7].d = v; c->ps1[7] = v;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[13].d = v; c->ps1[13] = v;  }
{ double v = (double)(float)(c->f[12].d * c->f[6].d); c->f[9].d = v; c->ps1[9] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[10].d); c->f[8].d = v; c->ps1[8] = v;  }
{ double v = (double)(float)(c->f[7].d * c->f[6].d); c->f[5].d = v; c->ps1[5] = v;  }
{ double v = (double)(float)(c->f[13].d * c->f[10].d); c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[9].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[7].d * c->f[11].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[7].d * c->f[10].d); c->f[7].d = v; c->ps1[7] = v;  }
{ double v = (double)(float)(c->f[13].d * c->f[6].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[31].d = v; c->ps1[31] = v;  }
{ double v = (double)(float)(c->f[0].d - c->f[8].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[5].d - c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[7].d + c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[5].d + c->f[4].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[12].d * c->f[10].d); c->f[6].d = v; c->ps1[6] = v;  }
{ double v = (double)(float)(c->f[13].d * c->f[11].d); c->f[5].d = v; c->ps1[5] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ double v = (double)(float)(c->f[31].d - c->f[8].d); c->f[4].d = v; c->ps1[4] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ double v = (double)(float)(c->f[7].d - c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[6].d - c->f[5].d); c->f[3].d = v; c->ps1[3] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)32); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[6].d + c->f[5].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[31].d - c->f[9].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)36); STF32(ea, c->f[4].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[3].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)48); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)52); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)56); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
{ uint32_t ea = (c->r[1] + (uint32_t)16); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_8029293C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[4] = c->r[31] + (uint32_t)376;
c->lr = 0x80292958u; fn_802927D4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)340));
c->cr[0] = CMPU(c->r[0], 0x12Cu);
if ((!CRB(1))) { goto L_80292970; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x1u;
c->lr = 0x80292970u; fn_80235E54(c);
L_80292970:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_80292990(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[31] + (uint32_t)376); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[4] = c->r[3];
{ uint32_t ea = (c->r[31] + (uint32_t)360); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)392); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)380); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)364); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)384); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)368); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)388); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)372); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
c->lr = 0x80292A04u; fn_800AA60C(c);
;
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80292A3C; }
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
goto L_80292A7C;
L_80292A3C:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80292A50; }
goto L_80292A70;
L_80292A50:
{ double v = 1.0 / sqrt(c->f[1].d); c->f[4].d = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_80292A70:
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[3];
c->lr = 0x80292A7Cu; fn_800AA5F0(c);
L_80292A7C:
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x80292A88u; fn_802927D4(c);
{ uint32_t ea = (c->r[31] + (uint32_t)392); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.47ae140000000p-7;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)392); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)392); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_80292AB8; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x2u;
c->lr = 0x80292AB8u; fn_80235E54(c);
L_80292AB8:
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_80292AD0(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[4] = c->r[31] + (uint32_t)360;
c->lr = 0x80292AECu; fn_802927D4(c);
c->r[0] = LD32((c->r[31] + (uint32_t)340));
c->cr[0] = CMPU(c->r[0], 0x384u);
if ((!CRB(1))) { goto L_80292B04; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x3u;
c->lr = 0x80292B04u; fn_80235E54(c);
L_80292B04:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_80292B24(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = c->r[1] + (uint32_t)8;
{ uint32_t ea = (c->r[31] + (uint32_t)360); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[4] = c->r[3];
{ uint32_t ea = (c->r[31] + (uint32_t)376); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)392); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)364); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)380); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)368); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)384); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)372); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)388); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ double v = (double)(float)(c->f[0].d - c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(fma(c->f[1].d, c->f[0].d, c->f[2].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
c->lr = 0x80292B98u; fn_800AA60C(c);
;
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80292BD0; }
c->f[1].d=c->ps1[1]=0x0.0p+0;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[0].d); } 
goto L_80292C10;
L_80292BD0:
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80292BE4; }
goto L_80292C04;
L_80292BE4:
{ double v = 1.0 / sqrt(c->f[1].d); c->f[4].d = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-fma(c->f[1].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[1].d = v; c->ps1[1] = v;  }
L_80292C04:
c->r[3] = c->r[1] + (uint32_t)8;
c->r[4] = c->r[3];
c->lr = 0x80292C10u; fn_800AA5F0(c);
L_80292C10:
c->r[3] = c->r[31];
c->r[4] = c->r[1] + (uint32_t)8;
c->lr = 0x80292C1Cu; fn_802927D4(c);
{ uint32_t ea = (c->r[31] + (uint32_t)392); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->f[1].d=c->ps1[1]=0x1.47ae140000000p-7;
c->f[0].d=c->ps1[0]=0x1.0000000000000p+0;
{ double v = (double)(float)(c->f[2].d + c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[31] + (uint32_t)392); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)392); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
SET_CRB(2, CRB(1) | CRB(2));
if ((!CRB(2))) { goto L_80292C4C; }
c->r[3] = c->r[31] + (uint32_t)332;
c->r[4] = 0x0u;
c->lr = 0x80292C4Cu; fn_80235E54(c);
L_80292C4C:
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
struct Fan final:TMapObjHioNode,StateObserver{
 JGeometry::TQuat4f rotation,fast,slow;float ratio;
 explicit Fan(const CrsData::SObject&r):TMapObjHioNode(r){setObjFlagSimpleDraw();createSoundMgr();}
 const char*getBmdFileName()override{return "/Objects/Fan1.bmd";}
 void reset()override{run<fn_80292580>(this);}
 void calc()override{run<fn_80292734>(this);}
 void InitExec()override{if(getState()==1||getState()==3)ratio=0;}
 void MoveExec()override{
    switch(getState()){case 0:run<fn_8029293C>(this);break;case 1:run<fn_80292990>(this);break;
    case 2:run<fn_80292AD0>(this);break;case 3:run<fn_80292B24>(this);break;}
 }
};
static_assert(__builtin_offsetof(Fan,rotation)==0x158&&__builtin_offsetof(Fan,ratio)==0x188);
#undef RET
#undef CRB
#undef SET_CRB
}
GeographyObj*ddNewRetailVentilator(const CrsData::SObject&r){return new ddVent::Fan(r);}

// GM4P01: SkyShip and Mario Circuit's mushroom balloon do share an actor
// tick. Their reset, speeds/radii, vertical amplitudes and assets differ.
namespace ddAirship {
using namespace ddPoihana;
struct Ship;
static void fn_802595F8(CPU*);static void fn_80259708(CPU*);
#define RET() return
#define CRB(n) ((c->cr[(n)>>2]>>(3-((n)&3)))&1)
#define SET_CRB(n,v) do{int bit=3-((n)&3);c->cr[(n)>>2]=(c->cr[(n)>>2]&~(1<<bit))|((v)<<bit);}while(0)
#define ROTL(x,n) (((uint32_t)(x)<<(n))|((uint32_t)(x)>>((32-(n))&31)))
#define SET_CR0(v) (c->cr[0]=CMPS((int32_t)(v),0))
static void fn_80259240(CPU*);
static void fn_80259F84(CPU*);
static void fn_8025949C(CPU*);
static void fn_802596AC(CPU*);
static void fn_8024ACCC(CPU*);
static void fn_8024AD38(CPU*);
static void fn_8024AD60(CPU*);
static void fn_8024AD7C(CPU*);
static void fn_8024ADBC(CPU*);
static void fn_8024ADD4(CPU*);
static void fn_8024AE2C(CPU*);
static void fn_8024AEDC(CPU*);
static void fn_8024B158(CPU*);
static void fn_80259240(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-96); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)100), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)80); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 30, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[29].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 29, 0, 0); } 
ST32((c->r[1] + (uint32_t)44), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x80259270u; fn_801F6FE4(c);
c->r[4] = LD32((c->r[31] + (uint32_t)236));
c->r[0] = 0x43300000u;
c->r[3] = 0x0u;
ST32((c->r[1] + (uint32_t)24), c->r[0]); 
c->r[0] = c->r[4] & 0xFFFFFFFEu;
c->f[2].d=0x1.0000080000000p+52;
ST32((c->r[31] + (uint32_t)236), c->r[0]); 
c->f[3].d=c->ps1[3]=0x1.47ae140000000p-7;
c->r[0] = LD32((c->r[31] + (uint32_t)236));
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->r[0] = c->r[0] & 0xFFFFFFFDu;
ST32((c->r[31] + (uint32_t)236), c->r[0]); 
ST32((c->r[31] + (uint32_t)240), c->r[3]); 
ST32((c->r[31] + (uint32_t)88), c->r[3]); 
c->r[3] = LD32((c->r[31] + (uint32_t)232));
c->r[0] = LDS16((c->r[3] + (uint32_t)48));
c->r[0] = c->r[0] ^ 0x80000000u;
ST32((c->r[1] + (uint32_t)28), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->f[1].u = LD64(ea); }
{ double v = (double)(float)(c->f[1].d - c->f[2].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[1].d); c->f[29].d = v; c->ps1[29] = v;  }
c->cr[0] = FCMP(c->f[0].d, c->f[29].d);
if ((!CRB(2))) { goto L_802592D0; }
c->f[29].d=c->ps1[29]=0x1.4000000000000p+3;
L_802592D0:
c->r[0] = LD16((c->r[3] + (uint32_t)38));
c->cr[0] = CMPU(c->r[0], 0xFFFFu);
if ((CRB(2))) { goto L_8025940C; }
c->r[3] = LD32((c->r[31] + (uint32_t)344));
c->r[4] = c->r[31] + (uint32_t)4;
c->r[5] = 0x0u;
c->lr = 0x802592ECu; fn_8024ADD4(c);
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
c->r[4] = c->r[31] + (uint32_t)4;
c->r[3] = LD32((c->r[31] + (uint32_t)344));
c->r[5] = c->r[31] + (uint32_t)76;
{ double v = (double)(float)(c->f[0].d * c->f[29].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)20); STF32(ea, c->f[29].d); } 
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)24); STF32(ea, c->f[29].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)32); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)344));
c->lr = 0x80259318u; fn_8024AD38(c);
c->r[3] = LD32((c->r[31] + (uint32_t)348));
c->r[4] = c->r[31] + (uint32_t)16;
c->lr = 0x80259324u; fn_8024B230(c);
c->r[3] = LD32((c->r[31] + (uint32_t)344));
c->lr = 0x8025932Cu; fn_8024AE2C(c);
c->r[4] = c->r[3];
c->r[3] = c->r[31];
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x8025933Cu; fn_802596AC(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_802593C0; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80259384; }
c->f[31].u = c->f[4].u;
goto L_802593A8;
L_80259384:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_802593A8:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_802593C0:
{ uint32_t ea = (c->r[1] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[4] = c->r[1] + (uint32_t)8;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+0;
c->r[5] = 0x7Au;
{ uint32_t ea = (c->r[31] + (uint32_t)24); STF32(ea, c->f[0].d); } 
c->f[2].u = c->f[1].u;
c->f[3].d=c->ps1[3]=0x0.0p+0;
{ uint32_t ea = (c->r[1] + (uint32_t)12); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)40); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)56); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)348));
c->lr = 0x802593F4u; fn_8024B6D4(c);
c->r[3] = LD32((c->r[31] + (uint32_t)344));
c->lr = 0x802593FCu; fn_8024AD7C(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)84); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)80); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)76); STF32(ea, c->f[0].d); } 
L_8025940C:
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = 0x0u;
{ uint32_t ea = (c->r[31] + (uint32_t)340); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)336); STF32(ea, c->f[0].d); } 
ST16((c->r[31] + (uint32_t)332), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[29].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)100));
c->r[31] = LD32((c->r[1] + (uint32_t)44));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)96;
RET();
}
static void fn_80259F84(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x80259F9Cu; fn_801F6FE4(c);
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[0] = 0x0u;
c->r[3] = c->r[3] & 0xFFFFFFFEu;
ST32((c->r[31] + (uint32_t)236), c->r[3]); 
c->r[3] = LD32((c->r[31] + (uint32_t)236));
c->r[3] = c->r[3] & 0xFFFFFFFDu;
ST32((c->r[31] + (uint32_t)236), c->r[3]); 
ST32((c->r[31] + (uint32_t)240), c->r[0]); 
ST32((c->r[31] + (uint32_t)88), c->r[0]); 
{ uint32_t ea = (c->r[31] + (uint32_t)16); psq_load(c, ea, 5, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)24); psq_load(c, ea, 4, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)32); psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)40); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)48); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)56); psq_load(c, ea, 0, 0, 0); }
{ uint32_t ea = (c->r[31] + (uint32_t)352); psq_store(c, ea, 5, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)360); psq_store(c, ea, 4, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)368); psq_store(c, ea, 3, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)376); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)384); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[31] + (uint32_t)392); psq_store(c, ea, 0, 0, 0); } 
c->r[0]=1;
c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8025A00C; }
c->f[0].d=c->ps1[0]=0x1.4000000000000p+3;
c->r[0] = 0x1u;
;
;
L_8025A00C:
c->r[0]=1;
c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8025A028; }
c->f[0].d=c->ps1[0]=0x1.eb851e0000000p-6;
c->r[0] = 0x1u;
;
;
L_8025A028:
c->r[0]=1;
c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0]; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8025A044; }
c->f[0].d=c->ps1[0]=0x1.f400000000000p+10;
c->r[0] = 0x1u;
;
;
L_8025A044:
c->r[3] = LD32((c->r[31] + (uint32_t)232));
c->r[0] = LD16((c->r[3] + (uint32_t)38));
c->cr[0] = CMPU(c->r[0], 0xFFFFu);
if ((CRB(2))) { goto L_8025A0CC; }
c->r[3] = LD32((c->r[31] + (uint32_t)344));
c->r[4] = c->r[31] + (uint32_t)4;
c->r[5] = 0x0u;
c->lr = 0x8025A064u; fn_8024ADD4(c);
c->f[1].d=c->ps1[1]=0x1.4000000000000p+3;
c->r[4] = c->r[31] + (uint32_t)4;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-1;
c->r[5] = c->r[31] + (uint32_t)76;
c->r[3] = LD32((c->r[31] + (uint32_t)344));
{ double v = (double)(float)(c->f[0].d * c->f[1].d); c->f[2].d = v; c->ps1[2] = v;  }
c->f[0].d=c->ps1[0]=0x1.eb851e0000000p-6;
{ uint32_t ea = (c->r[3] + (uint32_t)20); STF32(ea, c->f[0].d); } 
{ double v = (double)(float)(c->f[2].d * c->f[2].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)32); STF32(ea, c->f[0].d); } 
c->f[0].d=c->ps1[0]=0x1.f400000000000p+10;
c->r[3] = LD32((c->r[31] + (uint32_t)344));
{ double v = (double)(float)(c->f[0].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[3] + (uint32_t)32); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)344));
c->lr = 0x8025A0A8u; fn_8024AD38(c);
c->r[3] = LD32((c->r[31] + (uint32_t)348));
c->r[4] = c->r[31] + (uint32_t)352;
c->lr = 0x8025A0B4u; fn_8024B230(c);
c->r[3] = LD32((c->r[31] + (uint32_t)344));
c->lr = 0x8025A0BCu; fn_8024AD7C(c);
c->f[0].d=c->ps1[0]=0x0.0p+0;
{ uint32_t ea = (c->r[31] + (uint32_t)84); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)80); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)76); STF32(ea, c->f[0].d); } 
L_8025A0CC:
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->r[0] = 0x0u;
{ uint32_t ea = (c->r[31] + (uint32_t)340); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)336); STF32(ea, c->f[0].d); } 
ST16((c->r[31] + (uint32_t)332), c->r[0]); 
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_8025949C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-64); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)68), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 31, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[30].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 30, 0, 0); } 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[31] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)232));
c->r[0] = LD16((c->r[3] + (uint32_t)38));
c->cr[0] = CMPU(c->r[0], 0xFFFFu);
if ((CRB(2))) { goto L_802595C4; }
{ uint32_t ea = (c->r[31] + (uint32_t)340); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->r[3] = LD32((c->r[31] + (uint32_t)344));
c->lr = 0x802594E0u; fn_8024ACCC(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_802595B4; }
c->r[3] = LD32((c->r[31] + (uint32_t)344));
c->lr = 0x802594F0u; fn_8024AE2C(c);
c->r[4] = c->r[3];
c->r[3] = c->r[31];
c->r[5] = c->r[1] + (uint32_t)8;
c->lr = 0x80259500u; fn_802596AC(c);
c->r[3] = c->r[1] + (uint32_t)8;
c->lr = 0x80259508u; fn_800AA4A0(c);
c->f[0].d=c->ps1[0]=0x1.4000000000000p+3;
;
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 3, 0, 0); }
{ double v = (double)(float)(c->f[0].d / c->f[1].d); c->f[1].d = v; c->ps1[1] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[30].d = v; c->ps1[30] = v; }
c->f[2].d=c->ps1[2]=0x1.0000000000000p+5;
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[3].d * c->f[3].d), v1 = (double)(float)(c->ps1[3] * c->ps1[3]); c->f[3].d = v0; c->ps1[3] = v1;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[30].d, c->f[30].d, c->f[3].d)), v1 = (double)(float)(fma(c->ps1[30], c->ps1[30], c->ps1[3])); c->f[5].d = v0; c->ps1[5] = v1;  }
{ double v0 = (double)(float)(c->f[5].d + c->ps1[3]), v1 = (double)(float)(c->ps1[3]); c->f[5].d = v0; c->ps1[5] = v1;  }
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_80259594; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[5].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_80259558; }
c->f[31].u = c->f[5].u;
goto L_8025957C;
L_80259558:
{ double v = 1.0 / sqrt(c->f[5].d); c->f[4].d = v;  }
c->f[3].d=c->ps1[3]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[4].d; c->f[4].d = v; c->ps1[4] = v;  }
{ double v = (double)(float)(c->f[4].d * c->f[4].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[4].d); c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(-fma(c->f[5].d, c->f[2].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[31].u = c->f[0].u;
L_8025957C:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[2].d * c->f[31].d), v1 = (double)(float)(c->ps1[2] * c->f[31].d); c->f[2].d = v0; c->ps1[2] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_80259594:
c->f[2].u = c->f[1].u;
c->r[3] = LD32((c->r[31] + (uint32_t)348));
c->f[3].d=c->ps1[3]=0x0.0p+0;
c->r[4] = c->r[1] + (uint32_t)8;
c->r[5] = 0x7Au;
c->lr = 0x802595ACu; fn_8024B6D4(c);
c->r[3] = LD32((c->r[31] + (uint32_t)344));
c->lr = 0x802595B4u; fn_8024AD7C(c);
L_802595B4:
c->r[3] = LD32((c->r[31] + (uint32_t)348));
c->lr = 0x802595BCu; fn_8024B914(c);
{ uint32_t ea = (c->r[31] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)340); STF32(ea, c->f[0].d); } 
L_802595C4:
c->r[3] = c->r[31];
c->lr = 0x802595CCu; fn_80259708(c);
c->r[3] = c->r[31];
c->lr = 0x802595D4u; fn_802595F8(c);
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[30].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)68));
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)64;
RET();
}
static void fn_802596AC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-32); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)36), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)24); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[30] = c->r[3];
c->r[31] = c->r[5];
c->r[5] = c->r[4];
c->r[4] = c->r[1] + (uint32_t)8;
c->r[3] = LD32((c->r[3] + (uint32_t)344));
c->lr = 0x802596D4u; fn_8024ADD4(c);
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)4); psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[31]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[30] + (uint32_t)12); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d - c->f[0].d), v1 = (double)(float)(c->ps1[1] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[31] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)24); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)36));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)32;
RET();
}
static void fn_8024ACCC(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->r[0] = LD8((c->r[3] + (uint32_t)28));
c->cr[0] = CMPU(c->r[0], 0x0u);
if ((CRB(2))) { goto L_8024AD20; }
c->lr = 0x8024ACF0u; fn_8024AEDC(c);
c->r[3] = c->r[31];
c->lr = 0x8024ACF8u; fn_8024B158(c);
c->r[0] = c->r[3] & 0xFFu; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8024AD20; }
c->r[0] = LD8((c->r[31] + (uint32_t)29));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((CRB(2))) { goto L_8024AD18; }
c->r[3] = c->r[31];
c->lr = 0x8024AD14u; fn_8024AD7C(c);
goto L_8024AD20;
L_8024AD18:
c->r[0] = 0x0u;
ST8((c->r[31] + (uint32_t)28), c->r[0]); 
L_8024AD20:
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[3] = LD8((c->r[31] + (uint32_t)28));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_8024AD38(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[3] + (uint32_t)12), c->r[4]); 
ST32((c->r[3] + (uint32_t)16), c->r[5]); 
c->lr = 0x8024AD50u; fn_8024AD60(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_8024AD60(CPU* c) {
c->r[4] = 0x0u;
c->r[0] = 0x1u;
ST8((c->r[3] + (uint32_t)29), c->r[4]); 
ST8((c->r[3] + (uint32_t)28), c->r[4]); 
ST8((c->r[3] + (uint32_t)10), c->r[0]); 
ST16((c->r[3] + (uint32_t)8), c->r[4]); 
RET();
}
static void fn_8024AD7C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[3];
c->lr = 0x8024AD94u; fn_8024AE2C(c);
{ uint32_t ea = (c->r[31] + (uint32_t)20); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
c->r[4] = c->r[3];
{ uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[3] = c->r[31];
c->lr = 0x8024ADA8u; fn_8024ADBC(c);
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_8024ADBC(CPU* c) {
ST16((c->r[3] + (uint32_t)8), c->r[4]); 
c->r[0] = 0x1u;
{ uint32_t ea = (c->r[3] + (uint32_t)20); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)24); STF32(ea, c->f[2].d); } 
ST8((c->r[3] + (uint32_t)28), c->r[0]); 
RET();
}
static void fn_8024ADD4(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
ST32((c->r[1] + (uint32_t)12), c->r[31]); 
c->r[31] = c->r[4];
c->r[6]=p32(RCMGetManager());
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[6] = LD32((c->r[6] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[3] = LD32((c->r[6] + (uint32_t)1244));
c->lr = 0x8024AE00u; fn_8017E874(c);
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[31]; STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)4); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[31] + (uint32_t)8); STF32(ea, c->f[0].d); } 
c->r[31] = LD32((c->r[1] + (uint32_t)12));
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_8024AE2C(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-16); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)20), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)8); ST32(ea + 0, c->r[30]); ST32(ea + 4, c->r[31]); } 
c->r[31] = c->r[3];
c->r[4]=p32(RCMGetManager());
c->r[0] = LD8((c->r[31] + (uint32_t)10));
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[0] = (uint32_t)(int32_t)(int8_t)c->r[0];
c->r[30] = LD16((c->r[31] + (uint32_t)8));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
{ uint32_t x = c->r[30], y = c->r[0], r = x + y; c->r[30] = r; }
c->lr = 0x8024AE68u; fn_8017E848(c);
c->r[3] = LD16(c->r[3]);
c->r[4] = c->r[30] & 0xFFFFu;
c->r[0] = c->r[3] + (uint32_t)-1;
c->cr[0] = CMPS((int32_t)c->r[4], (int32_t)c->r[0]);
if ((CRB(0))) { goto L_8024AEB4; }
c->r[4]=p32(RCMGetManager());
c->r[3] = LD32((c->r[31] + (uint32_t)4));
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->lr = 0x8024AE94u; fn_8017E848(c);
c->r[0] = LD16((c->r[3] + (uint32_t)6));
c->r[0] = c->r[0] & 0x1u; SET_CR0(c->r[0]);
if ((!CRB(2))) { goto L_8024AEAC; }
c->r[0] = 0xFFFFFFFFu;
ST8((c->r[31] + (uint32_t)10), c->r[0]); 
goto L_8024AEC4;
L_8024AEAC:
c->r[30] = 0x0u;
goto L_8024AEC4;
L_8024AEB4:
c->cr[0] = CMPU(c->r[4], 0x0u);
if ((!CRB(2))) { goto L_8024AEC4; }
c->r[0] = 0x1u;
ST8((c->r[31] + (uint32_t)10), c->r[0]); 
L_8024AEC4:
c->r[3] = c->r[30];
{ uint32_t ea = (c->r[1] + (uint32_t)8); c->r[30] = LD32(ea + 0); c->r[31] = LD32(ea + 4); }
c->r[0] = LD32((c->r[1] + (uint32_t)20));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)16;
RET();
}
static void fn_8024AEDC(CPU* c) {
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
{ uint32_t ea = (c->r[1] + (uint32_t)64); ST64(ea, c->f[27].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_store(c, ea, 27, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)48); ST64(ea, c->f[26].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_store(c, ea, 26, 0, 0); } 
ST32((c->r[1] + (uint32_t)44), c->r[31]); 
c->r[4]=p32(RCMGetManager());
c->r[31] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->r[5] = LD16((c->r[31] + (uint32_t)8));
c->lr = 0x8024AF3Cu; fn_8017E874(c);
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
;
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)28); STF32(ea, c->f[0].d); } 
c->r[5] = LD32((c->r[31] + (uint32_t)12));
{ uint32_t ea = (c->r[1] + (uint32_t)20); STF32(ea, c->f[2].d); } 
{ uint32_t ea = (c->r[5] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)28); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)24); STF32(ea, c->f[1].d); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[0].d), v1 = (double)(float)(c->ps1[3] - c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[5]; psq_load(c, ea, 2, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)20); psq_load(c, ea, 3, 0, 0); }
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[2].d), v1 = (double)(float)(c->ps1[3] - c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[26].d = v; c->ps1[26] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 2, 0, 0); } 
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(fma(c->f[26].d, c->f[26].d, c->f[1].d)), v1 = (double)(float)(fma(c->ps1[26], c->ps1[26], c->ps1[1])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[1]), v1 = (double)(float)(c->ps1[1]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8024AFF8; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024AFBC; }
c->f[30].u = c->f[4].u;
goto L_8024AFE0;
L_8024AFBC:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[30].u = c->f[0].u;
L_8024AFE0:
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[30].d), v1 = (double)(float)(c->ps1[1] * c->f[30].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[30].d), v1 = (double)(float)(c->ps1[0] * c->f[30].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
L_8024AFF8:
{ uint32_t ea = (c->r[31] + (uint32_t)20); double v = LDF32(ea); c->f[27].d = v; c->ps1[27] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 0, 0, 0); }
c->r[3] = LD32((c->r[31] + (uint32_t)16));
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 2, 0, 0); }
{ double v0 = (double)(float)(c->f[0].d * c->f[27].d), v1 = (double)(float)(c->ps1[0] * c->f[27].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ double v0 = (double)(float)(c->f[2].d + c->f[1].d), v1 = (double)(float)(c->ps1[2] + c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = c->r[3]; psq_store(c, ea, 2, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
c->r[3] = LD32((c->r[31] + (uint32_t)16));
c->lr = 0x8024B038u; fn_800AA4A0(c);
{ uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(1))) { goto L_8024B0EC; }
c->r[4] = LD32((c->r[31] + (uint32_t)16));
;
c->f[1].d=c->ps1[1]=0x1.0000000000000p+5;
{ uint32_t ea = c->r[4]; psq_load(c, ea, 2, 0, 0); }
c->f[0].d=c->ps1[0]=0x1.0000000000000p-23;
{ double v0 = (double)(float)(c->f[2].d * c->f[2].d), v1 = (double)(float)(c->ps1[2] * c->ps1[2]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[4] + (uint32_t)8); double v = LDF32(ea); c->f[28].d = v; c->ps1[28] = v; }
{ double v = (double)(float)(c->f[1].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
{ double v0 = (double)(float)(fma(c->f[28].d, c->f[28].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[28], c->ps1[28], c->ps1[2])); c->f[4].d = v0; c->ps1[4] = v1;  }
{ double v0 = (double)(float)(c->f[4].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[4].d = v0; c->ps1[4] = v1;  }
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((CRB(2))) { goto L_8024B0CC; }
c->f[0].d=c->ps1[0]=0x0.0p+0;
c->cr[0] = FCMP(c->f[4].d, c->f[0].d);
SET_CRB(2, CRB(0) | CRB(2));
if ((!CRB(2))) { goto L_8024B090; }
c->f[29].u = c->f[4].u;
goto L_8024B0B4;
L_8024B090:
{ double v = 1.0 / sqrt(c->f[4].d); c->f[3].d = v;  }
c->f[2].d=c->ps1[2]=0x1.0000000000000p-1;
c->f[0].d=c->ps1[0]=0x1.8000000000000p+1;
{ double v = (double)(float)c->f[3].d; c->f[3].d = v; c->ps1[3] = v;  }
{ double v = (double)(float)(c->f[3].d * c->f[3].d); c->f[1].d = v; c->ps1[1] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[3].d); c->f[2].d = v; c->ps1[2] = v;  }
{ double v = (double)(float)(-fma(c->f[4].d, c->f[1].d, -c->f[0].d)); c->f[0].d = v; c->ps1[0] = v;  }
{ double v = (double)(float)(c->f[2].d * c->f[0].d); c->f[0].d = v; c->ps1[0] = v;  }
c->f[29].u = c->f[0].u;
L_8024B0B4:
{ uint32_t ea = c->r[4]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[29].d), v1 = (double)(float)(c->ps1[1] * c->f[29].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[29].d), v1 = (double)(float)(c->ps1[0] * c->f[29].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[4]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_8024B0CC:
c->r[3] = LD32((c->r[31] + (uint32_t)16));
{ uint32_t ea = (c->r[31] + (uint32_t)24); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d * c->f[31].d), v1 = (double)(float)(c->ps1[1] * c->f[31].d); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[0].d * c->f[31].d), v1 = (double)(float)(c->ps1[0] * c->f[31].d); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 1, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
L_8024B0EC:
c->r[3] = LD32((c->r[31] + (uint32_t)12));
c->r[4] = LD32((c->r[31] + (uint32_t)16));
{ uint32_t ea = c->r[3]; psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 0, 0, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = c->r[3]; psq_store(c, ea, 0, 0, 0); } 
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_load(c, ea, 1, 1, 0); }
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ double v0 = (double)(float)(c->f[1].d + c->f[0].d), v1 = (double)(float)(c->ps1[1] + c->ps1[0]); c->f[0].d = v0; c->ps1[0] = v1;  }
{ uint32_t ea = (c->r[3] + (uint32_t)8); psq_store(c, ea, 0, 1, 0); } 
{ uint32_t ea = (c->r[1] + (uint32_t)136); psq_load(c, ea, 31, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)128); c->f[31].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)120); psq_load(c, ea, 30, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)112); c->f[30].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)104); psq_load(c, ea, 29, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)96); c->f[29].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)88); psq_load(c, ea, 28, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)80); c->f[28].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)72); psq_load(c, ea, 27, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)64); c->f[27].u = LD64(ea); }
{ uint32_t ea = (c->r[1] + (uint32_t)56); psq_load(c, ea, 26, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)48); c->f[26].u = LD64(ea); }
c->r[0] = LD32((c->r[1] + (uint32_t)148));
c->r[31] = LD32((c->r[1] + (uint32_t)44));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)144;
RET();
}
static void fn_8024B158(CPU* c) {
{ uint32_t ea = (c->r[1] + (uint32_t)-48); ST32(ea, c->r[1]); c->r[1] = ea; } 
c->r[0] = c->lr;
ST32((c->r[1] + (uint32_t)52), c->r[0]); 
{ uint32_t ea = (c->r[1] + (uint32_t)32); ST64(ea, c->f[31].u); } 
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_store(c, ea, 31, 0, 0); } 
ST32((c->r[1] + (uint32_t)28), c->r[31]); 
c->r[4]=p32(RCMGetManager());
c->r[31] = c->r[3];
c->r[3] = LD32((c->r[3] + (uint32_t)4));
c->r[5] = LD32((c->r[4] + (uint32_t)68));
c->r[4] = LD16((c->r[3] + (uint32_t)38));
c->r[3] = LD32((c->r[5] + (uint32_t)1244));
c->r[5] = LD16((c->r[31] + (uint32_t)8));
c->lr = 0x8024B190u; fn_8017E874(c);
{ uint32_t ea = (c->r[3] + (uint32_t)8); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = c->r[3]; double v = LDF32(ea); c->f[2].d = v; c->ps1[2] = v; }
c->r[4] = LD32((c->r[31] + (uint32_t)12));
{ uint32_t ea = (c->r[3] + (uint32_t)4); double v = LDF32(ea); c->f[1].d = v; c->ps1[1] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)16); STF32(ea, c->f[0].d); } 
{ uint32_t ea = (c->r[4] + (uint32_t)8); psq_load(c, ea, 0, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_load(c, ea, 3, 1, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)8); STF32(ea, c->f[2].d); } 
{ double v0 = (double)(float)(c->f[3].d - c->f[0].d), v1 = (double)(float)(c->ps1[3] - c->ps1[0]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = c->r[4]; psq_load(c, ea, 3, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)12); STF32(ea, c->f[1].d); } 
{ uint32_t ea = (c->r[31] + (uint32_t)32); double v = LDF32(ea); c->f[0].d = v; c->ps1[0] = v; }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_load(c, ea, 1, 0, 0); }
{ uint32_t ea = (c->r[1] + (uint32_t)16); psq_store(c, ea, 2, 1, 0); } 
{ double v0 = (double)(float)(c->f[1].d - c->f[3].d), v1 = (double)(float)(c->ps1[1] - c->ps1[3]); c->f[1].d = v0; c->ps1[1] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)16); double v = LDF32(ea); c->f[31].d = v; c->ps1[31] = v; }
{ double v0 = (double)(float)(c->f[1].d * c->f[1].d), v1 = (double)(float)(c->ps1[1] * c->ps1[1]); c->f[2].d = v0; c->ps1[2] = v1;  }
{ uint32_t ea = (c->r[1] + (uint32_t)8); psq_store(c, ea, 1, 0, 0); } 
{ double v0 = (double)(float)(fma(c->f[31].d, c->f[31].d, c->f[2].d)), v1 = (double)(float)(fma(c->ps1[31], c->ps1[31], c->ps1[2])); c->f[1].d = v0; c->ps1[1] = v1;  }
{ double v0 = (double)(float)(c->f[1].d + c->ps1[2]), v1 = (double)(float)(c->ps1[2]); c->f[1].d = v0; c->ps1[1] = v1;  }
c->cr[0] = FCMP(c->f[1].d, c->f[0].d);
if ((!CRB(0))) { goto L_8024B1F0; }
c->r[3] = 0x1u;
goto L_8024B1F4;
L_8024B1F0:
c->r[3] = 0x0u;
L_8024B1F4:
{ uint32_t ea = (c->r[1] + (uint32_t)40); psq_load(c, ea, 31, 0, 0); }
c->r[0] = LD32((c->r[1] + (uint32_t)52));
{ uint32_t ea = (c->r[1] + (uint32_t)32); c->f[31].u = LD64(ea); }
c->r[31] = LD32((c->r[1] + (uint32_t)28));
c->lr = c->r[0];
c->r[1] = c->r[1] + (uint32_t)48;
RET();
}
struct Mover{void*unused;const CrsData::SObject*row;u16 node;s8 dir;u8 pad;
 TVec3f*pos,*vel;float accel,maxSpeed;u8 active,automatic,rest[2];float reach2;};
struct Ship final:TMapObjHioNode{
 alignas(4) u16 phase;float startY,pathY;Mover*move;TFreeRotate*rot;
 Mtx originalPlacement; bool balloon;Mover mover;TFreeRotate rotation;
 Ship(const CrsData::SObject&r,bool balloon):TMapObjHioNode(r),move(&mover),rot(&rotation),balloon(balloon),mover{}{
    mover.row=&r;mover.dir=1;setObjFlagSimpleDraw();
 }
 const char*getBmdFileName()override{return balloon?"/Objects/mash_balloon.bmd":"/Objects/SkyShip1.bmd";}
 const char*getShadowBmdFileName()override{return balloon?"/Objects/mash_balloon_shadow.bmd":"/Objects/SkyShip1Shadow.bmd";}
 ShadowModel::ShadowKind getShadowKind()const override{return ShadowModel::cShadowKind_SkyShip;}
 void createColModel(J3DModelData*)override{}
 bool valid=true;
 void reset()override{
    valid=true;if(IsPathMove()){
        auto d=RCMGetManager()&&RCMGetCourse()?RCMGetCourse()->getCrsData():nullptr;auto p=d?d->getPathData(mObjData->pathID):nullptr;
        valid=p&&p->pointCount>=2;
    }
    if(!valid){resetObject();return;}
    if(balloon)run<fn_80259F84>(this);else run<fn_80259240>(this);
 }
 void calc()override{if(valid)run<fn_8025949C>(this);}
};
static_assert(__builtin_offsetof(Ship,phase)==0x14c&&__builtin_offsetof(Ship,rot)==0x15c&&__builtin_offsetof(Ship,originalPlacement)==0x160&&__builtin_offsetof(Ship,balloon)==0x190&&sizeof(Mover)==0x24);
static void fn_802595F8(CPU*c){
 auto o=p<Ship>(c->r[3]);auto shadow=o->mShadowMdl;if(!shadow||shadow->isInvisibleAll()||!shadow->getModel())return;
 CrsGround ground(RCMGetCourse());ground.search(o->mPos);Mtx m;PSMTXCopy(o->mRotMtx,m);
 m[0][3]=o->mPos.x;m[1][3]=ground.getHeight();m[2][3]=o->mPos.z;
 shadow->setBaseTRMtx(m);shadow->getModel()->setBaseScale(o->mScale);
}
static void fn_80259708(CPU*c){auto o=p<Ship>(c->r[3]);o->mPos.y=o->startY+(o->balloon?500.f:300.f)*JMASinShort(o->phase);o->phase+=100;}
#undef RET
#undef CRB
#undef SET_CRB
#undef ROTL
#undef SET_CR0
}
GeographyObj*ddNewRetailMashBalloon(const CrsData::SObject&r){return new ddAirship::Ship(r,true);}
GeographyObj*ddNewRetailSkyShip(const CrsData::SObject&r){return new ddAirship::Ship(r,false);}

// Reusable retail mover for other placed course actors, including Waluigi
// Stadium's gate. Memory is owner's 0x24-byte route, not a shared singleton.
namespace ddAirship {
template<void (*fn)(CPU*)> static u32 pathKernel(Mover*m,u32 a=0,u32 b=0,float e=0,float vmax=0){
    alignas(16) u8 stk[512];CPU c={};c.r[1]=p32(stk+sizeof(stk)-32);
    c.r[3]=p32(m);c.r[4]=a;c.r[5]=b;c.f[1].d=e;c.f[2].d=vmax;fn(&c);return c.r[3];
}
}
extern "C" void ddRetailPathInit(void*p,const CrsData::SObject*row,JGeometry::TVec3f*pos,JGeometry::TVec3f*vel,float accel,float vmax,float radius,bool automatic){
 auto m=(ddAirship::Mover*)p;if(!m||!row||!pos||!vel)return;
 m->row=row;m->accel=accel;m->maxSpeed=vmax;m->reach2=radius*radius;
 ddAirship::pathKernel<ddAirship::fn_8024AD38>(m,ddRoamingHeli::p32(pos),ddRoamingHeli::p32(vel));m->automatic=automatic;
}
extern "C" void ddRetailPathAdvance(void*p){if(p)ddAirship::pathKernel<ddAirship::fn_8024AD7C>((ddAirship::Mover*)p);}
extern "C" void ddRetailPathTarget(void*p,u16 node,float accel,float vmax){if(p)ddAirship::pathKernel<ddAirship::fn_8024ADBC>((ddAirship::Mover*)p,node,0,accel,vmax);}
extern "C" bool ddRetailPathStep(void*p){return p&&ddAirship::pathKernel<ddAirship::fn_8024ACCC>((ddAirship::Mover*)p)!=0;}
extern "C" u16 ddRetailPathNext(void*p){return p?u16(ddAirship::pathKernel<ddAirship::fn_8024AE2C>((ddAirship::Mover*)p)):0;}

// The race heap owns this storage. Never walk a previous course list.
void ddResetFlora227(){
    ddPakkun::Supervisor::cur=nullptr;
    ddPoihana::Supervisor::cur=nullptr;
}
