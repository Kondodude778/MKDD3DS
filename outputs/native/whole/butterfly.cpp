// PAL 80265bc0..80266cec. The manager owns the child list. Each insect
// keeps a live reference to the moving generator rather than a snapshot.
#include "Sato/GeographyObjMgr.h"
#include "Sato/ObjUtility.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/Course/Course.h"

namespace {
using V=JGeometry::TVec3f;
class TSMAButterfly final : public GeographyObj {
    V *origin=nullptr;
    V target;
    J3DAnmObjMatTexPattern pattern;
    inline static J3DAnmTransform *motion;
    inline static J3DMtxCalc *matrix;
    inline static J3DAnmTexPattern *colors;
    s16 angle(int span){
        return s16(int(182.044449f*(int(getGeoRnd()->getRandomMax(2*span))-span)));
    }
public:
    TSMAButterfly():GeographyObj(0x119b){pattern.mAnmBase=nullptr;NewAnmCtrl();}
    void setOrigin(V *p){origin=p;}
    const char *getBmdFileName() override{return "/Objects/butterfly1.bmd";}
    void loadAnimation() override{
        auto model=mModel.getModelData();
        motion=nullptr;matrix=nullptr;colors=nullptr;
        if(auto data=ObjUtility::getPtrCourseArc((char*)"/Objects/butterfly1.bca"))
            J3DAnmObjTrans::setupTransAnmData(&motion,&matrix,model,data);
        if(auto data=ObjUtility::getPtrCourseArc((char*)"/Objects/butterfly1.btp"))
            J3DAnmObjMaterial::setupTexPatternAnmData(&colors,model,data);
    }
    void createModel(JKRSolidHeap *heap,u32 flags) override{
        mModel.createDifferedModel(heap,flags,0x80000,false);
        if(motion && matrix && mAnmCtrl){
            auto ctrl=mAnmCtrl->mTrans=new AnmControlTrans();
            ctrl->initAnm(1,&mModel);
            ctrl->registration(0,motion,matrix);
            ctrl->getFrameCtrl(0)->setAttribute(2);
        }
        if(colors){
            pattern.mModel=&mModel;
            pattern.mAnmBase=colors;
            pattern.initFrameCtrl(colors);
        }
    }
    void reset() override{
        resetObject();
        clrObjFlagCheckGeoHitting();clrAllCheckKartHitFlag();clrObjFlagCheckItemHitting();
        if(origin)mPos=*origin;
        target=mPos;
        float rate=.75f+.5f*getGeoRnd()->get_ufloat_1();
        if(mAnmCtrl && mAnmCtrl->mTrans)mAnmCtrl->mTrans->getFrameCtrl(0)->setRate(rate);
        int end=pattern.getFrameCtrl()->getEnd();
        if(end>0)pattern.setFrame(getGeoRnd()->getRandomMax(end-1));
    }
    void calc() override{
        if(!origin)return;
        V z;z.sub(target,mPos);
        if(z.squared()<2500.f){
            s16 pitch=angle(60),yaw=angle(180);
            float radius=200.f*(.5f+getGeoRnd()->get_ufloat_1());
            target.set(origin->x+radius*JMACosShort(yaw),origin->y+radius*JMASinShort(pitch),
                       origin->z+radius*JMASinShort(yaw));
            z.sub(target,mPos);z.normalize();
            mVel.scale(2.5f,z);
            V x,y(0,1,0);
            if(z.y<-.4f){
                y.set(z.x,z.y,-z.z);
                z.set(mRotMtx.mMtx[0][2],z.y,mRotMtx.mMtx[2][2]);
            }
            x.cross(y,z);x.normalize();
            y.cross(z,x);y.normalize();
            mRotMtx.setXYZDir(x,y,z);
        }
        mPos.add(mVel);
    }
    void update() override{
        if(pattern.mAnmBase)pattern.anmFrameProc();
        setModelMatrixAndScale();
        mModel.update(0);
    }
};

class TSMAButterflyGen final : public GeographyObj {
    int node=0,step=1,rest=0;
    bool moving=false;
public:
    explicit TSMAButterflyGen(const CrsData::SObject &o):GeographyObj(o){
        clrObjFlagCheckGeoHitting();clrAllCheckKartHitFlag();clrObjFlagCheckItemHitting();
        auto mgr=GeographyObjManager::getGeographyObjManager();
        int count=o.mParam1>0?o.mParam1:1;
        for(int i=0;mgr && i<count;++i){
            auto child=static_cast<TSMAButterfly*>(mgr->createSubObj(0x119b));
            if(child)child->setOrigin(&mPos);
        }
    }
    void reset() override{
        resetObject();
        node=0;step=1;rest=0;moving=false;
    }
    void calc() override{
        if(!IsPathMove())return;
        auto course=RCMGetCourse()->getCrsData();
        u16 id=mObjData->pathID;
        auto path=course->getPathData(id);
        if(!path || path->pointCount<2)return;
        if(rest){--rest;return;}
        if(!moving){
            node+=step;
            if(node>=path->pointCount-1){
                if(path->isClosed())node=0;
                else step=-1;
            }else if(node==0)step=1;
            moving=true;
        }
        V delta;delta.sub(course->getPointData(id,node)->pos,mPos);
        delta.normalize();delta.scale(.5f);
        mVel.add(delta);
        if(mVel.squared()>6.25f){mVel.normalize();mVel.scale(2.5f);}
        mPos.add(mVel);
        delta.sub(course->getPointData(id,node)->pos,mPos);
        // Fly detects arrival next tick. Rest then runs counts 0 through 601.
        if(delta.squared()<1.5625f){moving=false;rest=603;}
    }
};
}
GeographyObj *ddNewButterflyChild(){return new TSMAButterfly();}
GeographyObj *ddNewButterfly(const CrsData::SObject &o){return new TSMAButterflyGen(o);}
