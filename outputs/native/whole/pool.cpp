// PAL 802806ec..802811ac. Splash code 0xff samples the moving water plane.
#include "Shiraiwa/Objects/MapObjHioNode.h"
#include "Shiraiwa/Objects/MapObjPool.h"
#include "Sato/ObjUtility.h"
#include "Sato/GeographyObjMgr.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/Course/Course.h"

TPoolSupervisor *TMapObjPool::sSupervisor;
J3DAnmTextureSRTKey *TMapObjPool::sPoolBtkAnm;
void *TMapObjPool::sUseBtk;

namespace {
using V=JGeometry::TVec3f;
// The recovered class declarations omit the list and frame controller.
// Keep them in the race heap with the same lifetime as their owners.
struct PoolEntry {
    TMapObjPool *pool;
    PoolEntry *next;
    J3DAnmObjMatTexSRT tex;
    float response;
    explicit PoolEntry(TMapObjPool *obj):pool(obj),next(nullptr),response(1){tex.mAnmBase=nullptr;}
};
PoolEntry *head;
V courseUp;
PoolEntry *lookup(TMapObjPool *pool){
    for(auto p=head;p;p=p->next)if(p->pool==pool)return p;
    return nullptr;
}
}
TPoolSupervisor::TPoolSupervisor(){
    head=nullptr;
    courseUp.set(0,1,0);
}
TPoolSupervisor::~TPoolSupervisor(){
    if(TMapObjPool::sSupervisor==this){
        TMapObjPool::sSupervisor=nullptr;
        head=nullptr;
    }
}
void TPoolSupervisor::entry(TMapObjPool *pool){
    auto p=&head;
    while(*p)p=&(*p)->next;
    *p=new PoolEntry(pool);
}
void TPoolSupervisor::calc(){
    // Sample once for all pools. Course returns the shaken Y axis for world up.
    RCMGetCourse()->calcGroundNormal(&courseUp,V(0,1,0));
}
float TPoolSupervisor::getHeight(float x,float z){
    float height=-1;
    for(auto p=head;p;p=p->next){
        height=p->pool->getHeight(x,z);
        if(height>-1)break;
    }
    return height;
}
TMapObjPool::TMapObjPool(const CrsData::SObject &obj):TMapObjHioNode(obj){
    if(!sSupervisor)sSupervisor=new TPoolSupervisor;
    sSupervisor->entry(this);
    setObjFlagSimpleDraw();
}
TMapObjPool::~TMapObjPool(){
    auto p=&head;
    while(*p&&(*p)->pool!=this)p=&(*p)->next;
    if(*p){
        auto dead=*p;
        *p=dead->next;
        delete dead;
    }
    if(!head){sSupervisor=nullptr;sPoolBtkAnm=nullptr;sUseBtk=nullptr;}
}
const char *TMapObjPool::getBmdFileName(){return "/Objects/Pool.bmd";}
void TMapObjPool::loadAnimation(){
    sPoolBtkAnm=nullptr;
    sUseBtk=ObjUtility::getPtrCourseArc((char*)"/Objects/Pool.btk");
    if(sUseBtk)J3DAnmObjMaterial::setupTexSRTAnmData(&sPoolBtkAnm,mModel.getModelData(),sUseBtk);
}
void TMapObjPool::createModel(JKRSolidHeap *,u32){
    // Simple-draw objects use the shared BMD directly, without a J3DModel.
    auto entry=lookup(this);
    if(!entry||!sPoolBtkAnm)return;
    entry->tex.mModel=&mModel;
    entry->tex.mAnmBase=sPoolBtkAnm;
    entry->tex.initFrameCtrl(sPoolBtkAnm);
}
void TMapObjPool::reset(){
    resetObject();
    clrObjFlagCheckGeoHitting();clrObjFlagCheckItemHitting();clrAllCheckKartHitFlag();
    auto entry=lookup(this);
    if(!entry)return;
    entry->response=mObjData->mParam1?mObjData->mParam1*.1f:1.f;
    if(entry->tex.mAnmBase){
        auto ctrl=entry->tex.getFrameCtrl();
        ctrl->setRate(1);
        int end=ctrl->getEnd();
        if(end>0)ctrl->setFrame(getGeoRnd()->getRandomMax(end-1));
    }
}
void TMapObjPool::getUpDir(V *v){
    auto &m=mRotMtx.mMtx;
    v->set(m[0][1],m[1][1],m[2][1]);
}
float TMapObjPool::getHeight(float x,float z){
    V up;getUpDir(&up);
    if(__builtin_fabsf(up.y)<1.e-6f)return -1;
    return mPos.y-(up.x*(x-mPos.x)+up.z*(z-mPos.z))/up.y;
}
void TMapObjPool::calc(){
    auto entry=lookup(this);
    if(!entry)return;
    V y,delta;
    getUpDir(&y);
    V target=courseUp;
    target.y-=1;
    target.scale(entry->response);
    target.y+=1;
    delta.sub(target,y);
    if(delta.squared()>.0006f*.0006f){delta.normalize();delta.scale(.0006f);}
    y.add(delta);
    if(y.squared()>1.e-8f)y.normalize();
    else y.set(0,1,0);
    auto &m=mRotMtx.mMtx;
    V x,z(m[0][2],m[1][2],m[2][2]);
    x.cross(y,z);
    if(x.squared()>1.e-8f){
        x.normalize();z.cross(x,y);z.normalize();
        mRotMtx.setXYZDir(x,y,z);
    }
    if(entry->tex.mAnmBase)entry->tex.frameProc();
}
void TMapObjPool::update(){
    auto entry=lookup(this);
    if(entry&&entry->tex.mAnmBase)entry->tex.anmFrameProc();
    GeographyObj::update();
}
GeographyObj *ddNewPool(const CrsData::SObject &obj){return new TMapObjPool(obj);}
