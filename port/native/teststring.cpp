// PAL 8026b6b0..8026cb44. TestHimo1 is drawn by the GX pass, not J3D.
#include "teststring.h"
#include "Sato/StringObj.h"
#include "Sato/ObjUtility.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/Course/Course.h"
#include "JSystem/JKernel/JKRDisposer.h"
#include "Yamamoto/kartCamera.h"

using JGeometry::TVec3f;
#include "Sato/GeographyObjMgr.h"
extern "C" void ddBindDaisyBarrel(GeographyObj*,TTestString*);

void TTestStrSupervisor::reset() { up.set(0, 1, 0); }
void TTestStrSupervisor::calc() {
    if (auto *course = RCMGetCourse())
        course->calcGroundNormal(&up, TVec3f(0, 1, 0));
}
void TTestStrSupervisor::load() {
    char name[] = "/Objects/TestHimo1Tex.bti";
    auto *img = static_cast<ResTIMG *>(ObjUtility::getPtrCourseArc(name));
    if (!img) { texture = nullptr; return; }
    img->mWrapS = GX_REPEAT;
    if (!texture) texture = new JUTTexture;
    if (texture) texture->storeTIMG(img, u8(0));
}

class TTestString final : public GeographyObj, public JKRDisposer {
public:
    JSULink<TTestString> link;
    ExStringNodeManager nodes;

    explicit TTestString(const CrsData::SObject &data) :
        GeographyObj(data), link(this),
        nodes(u8(data.mParam1) < 2 ? 5 : u8(data.mParam1), 30, true, false, 0) {
        if (!ddTestStrSupervisor) ddTestStrSupervisor = new TTestStrSupervisor;
        if (ddTestStrSupervisor) ddTestStrSupervisor->strings.append(&link);
        // Retail 8026b974: one hanging life ring per placed Daisy tether.
        if(auto g=GetGeoObjMgr())ddBindDaisyBarrel(g->createSubObj(0x0e0d),this);
        reset();
    }
    ~TTestString() override {
        if (!ddTestStrSupervisor) return;
        auto &strings = ddTestStrSupervisor->strings;
        strings.remove(&link);
        if (!strings.getNumLinks()) ddTestStrSupervisor = nullptr;
    }
    GeoObjSupervisor *getSupervisor() override { return ddTestStrSupervisor; }
    void reset() override {
        resetObject();
        clrObjFlagCheckItemHitting();
        clrAllCheckKartHitFlag();
        setObjFlagSimpleDraw();
        PSMTXIdentity(mRotMtx.mMtx);
        nodes.resetNodeAll(&mPos);
        const int count = nodes.mStrNodeList.getNumLinks();
        float length = mObjData->mParam2 > 0 ? mObjData->mParam2 : 1000;
        bool uniform = mObjData->mParam3 != 0;
        if (uniform) length /= count;
        for (int i = 0; i < count; ++i) {
            auto &node = nodes._34[i];
            if (i < count - 1) {
                if (!uniform) length *= .5f;
                node._30 = false;
            }
            node._34 = length;
        }
        nodes._24 = .2f;
        nodes._20 = .999999f;
        nodes._1c = -.2f;
    }
    void calc() override {
        if (!ddTestStrSupervisor) return;
        const auto &up = ddTestStrSupervisor->up;
        nodes._28.x = up.x;
        nodes._28.y = up.y;
        nodes._28.z = up.z;
        nodes.calc();
        nodes.setNodePos(0, mObjData->position);
        TVec3f impulse;
        impulse.scale(-5, up);
        attack(impulse);
    }
    void attack(const TVec3f &impulse) {
        nodes.addNodeVel(nodes.mStrNodeList.getNumLinks()-1, impulse);
    }
    void attack(const TVec3f &position, const TVec3f &impulse) {
        nodes.setNodePos(nodes.mStrNodeList.getNumLinks()-1, position);
        attack(impulse);
    }
};

GeographyObj *ddNewTestString(const CrsData::SObject &data) { return new TTestString(data); }

extern "C" void ddSubmitDaisyTether(StringNodeManager*,unsigned,MtxPtr,unsigned);
void ddDrawTestString(TTestString *obj,u32 view){
 if(!obj||obj->tstObjFlagHidding())return;
 auto cam=RCMGetCamera(view);if(cam)ddSubmitDaisyTether(&obj->nodes,obj->nodes.mStrNodeList.getNumLinks(),cam->GetMtx(),view);
}

extern "C" StringNodeManager* ddDaisyStringNodes(TTestString* o){return o?&o->nodes:nullptr;}
extern "C" unsigned ddDaisyStringCount(TTestString* o){return o?o->nodes.mStrNodeList.getNumLinks():0;}
extern "C" void ddDaisyStringImpulse(TTestString* o,const TVec3f* pos,const TVec3f* impulse){if(!o||!impulse)return;if(pos)o->attack(*pos,*impulse);else o->attack(*impulse);}
