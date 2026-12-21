// PAL 802590d0..802597a4. Keep path and rotation state in the ship:
// upstream Coord3D has empty path and vector-target methods.
#include "Sato/GeographyObj.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/Course/CrsGround.h"
#include "JSystem/JMath/JMath.h"

class TMapObjSkyShip final : public GeographyObj {
    using Vec3=JGeometry::TVec3f;
    using Quat=JGeometry::TQuat4f;
    const CrsData::PathData *path=nullptr;
    const CrsData::PointData *points=nullptr;
    u16 phase=0,node=0;
    int step=1;
    float speed=10,baseY=0,pathY=0;
    Quat from,to;
    float blend=0,rate=0,increment=0;

    // TPathMove::getNextNode 8024ae30 skips the duplicate end of
    // closed paths. Open paths reverse at the final node.
    void next(bool first){
        node+=step;
        if(node>=path->pointCount-1){
            if(path->isClosed())node=0;
            else step=-1;
        }else if(!node)step=1;
        Vec3 dir,z,axis;
        dir.sub(points[node].pos,mPos);
        const float distance=dir.length();
        if(distance<=0.001f){blend=2;return;}
        dir.scale(1.f/distance);
        if(first)mRotMtx.setZDir(dir);
        mRotMtx.getZDir(z);
        mRotMtx.getQuat(from);
        axis.cross(z,dir);
        Quat delta;
        delta.set(axis.x,axis.y,axis.z,1.f+z.dot(dir));
        if(!delta.normalize())delta.set(0,0,0,1);
        PSQUATMultiply(&delta,&from,&to);
        rate=blend=0;
        increment=first?1.f:10.f/distance;
    }

    void move(){
        mPos.y=pathY;
        Vec3 dir;
        dir.sub(points[node].pos,mPos);
        dir.normalize();
        dir.scale(speed);
        mVel.add(dir);
        if(mVel.length()>speed)mVel.normalize(speed);
        mPos.add(mVel);
        dir.sub(points[node].pos,mPos);
        if(dir.squared()<0.25f*speed*speed)next(false);
        if(blend<=1.f){
            Quat q;
            q.set(from.x+(to.x-from.x)*blend,from.y+(to.y-from.y)*blend,
                  from.z+(to.z-from.z)*blend,from.w+(to.w-from.w)*blend);
            if(q.normalize())mRotMtx.setQuat(q);
            blend+=rate;
            rate=increment;
        }
        pathY=mPos.y;
    }
public:
    explicit TMapObjSkyShip(const CrsData::SObject &o):GeographyObj(o){setObjFlagSimpleDraw();}
    ShadowModel::ShadowKind getShadowKind() const override{return ShadowModel::cShadowKind_SkyShip;}
    void createColModel(J3DModelData *) override{} // PAL 8025a8c8 is blr.
    const char *getBmdFileName() override{return "/Objects/SkyShip1.bmd";}
    const char *getShadowBmdFileName() override{return "/Objects/SkyShip1Shadow.bmd";}
    void reset() override{
        resetObject();
        clrObjFlagCheckGeoHitting();
        clrObjFlagCheckItemHitting();
        clrAllCheckKartHitFlag();
        _58=0;
        speed=mObjData->mParam1*.01f;
        if(speed==0)speed=10;
        path=nullptr;
        if(IsPathMove()){
            auto data=RCMGetCourse()->getCrsData();
            path=data->getPathData(mObjData->pathID);
            if(path && path->pointCount>=2){
                points=data->getPointData(mObjData->pathID,0);
                mPos=points[0].pos;
                node=0;
                step=1;
                next(true);
                mVel.set(0,0,0);
            }else path=nullptr;
        }
        phase=0;
        baseY=pathY=mPos.y;
    }
    void calc() override{
        if(path)move();
        // PAL SDA 803d4430. Bob relative to the initial height,
        // retaining path elevation separately for the next step.
        mPos.y=baseY+300.f*JMASinShort(phase);
        phase+=100;
        if(!mShadowMdl||mShadowMdl->isInvisibleAll()||!mShadowMdl->getModel())return;
        CrsGround ground(RCMGetCourse());
        ground.search(mPos);
        Mtx m;
        PSMTXCopy(mRotMtx,m);
        m[0][3]=mPos.x;
        m[1][3]=ground.getHeight();
        m[2][3]=mPos.z;
        mShadowMdl->setBaseTRMtx(m);
        mShadowMdl->getModel()->setBaseScale(mScale);
    }
};

GeographyObj *ddNewSkyShip(const CrsData::SObject &object){
    return new TMapObjSkyShip(object);
}
