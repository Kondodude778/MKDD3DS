// PAL 80278b90..80278e9c. Each instance has its own clock. The
// representative binds a single course-owned clip to the shared model.
#include "Shiraiwa/Objects/MapObjHioNode.h"
#include "Sato/J3DAnmObject.h"
#include "Sato/ObjUtility.h"

namespace {
J3DAnmTextureSRTKey *sunClip;
class TMapObjSun final : public TMapObjHioNode {
    J3DAnmObjMaterial motion;
public:
    explicit TMapObjSun(const CrsData::SObject &object):TMapObjHioNode(object){}
    const char *getBmdFileName() override {return "/Objects/sun.bmd";}
    void reset() override {
        resetObject();
        mGeoObjFlag&=~0x22u;
        mCheckKartHitFlags=0;
        motion.resetFrame();
    }
    void loadAnimation() override {
        char path[]="/Objects/sun.btk";
        sunClip=nullptr;
        auto model=mModel.getModelData();
        if(model)if(auto raw=ObjUtility::getPtrCourseArc(path))
            J3DAnmObjMaterial::setupTexSRTAnmData(&sunClip,model,raw);
    }
    void createModel(JKRSolidHeap *heap,u32 flags) override {
        mModel.createDifferedModel(heap,flags,0x200,false);
        motion.setExModel(&mModel);
        if(sunClip)motion.attach(sunClip);
        else motion.setAnmBase(nullptr);
    }
    void calc() override { if(motion.getAnmBase())motion.frameProc(); }
    void update() override {
        if(motion.getAnmBase())motion.anmFrameProc();
        GeographyObj::update();
    }
};
}
GeographyObj *ddNewSun(const CrsData::SObject &object){return new TMapObjSun(object);}
