// PAL 8026b6b0..8026cb44. TestHimo1 is drawn by the GX pass, not J3D.
#include "teststring.h"
#include "Sato/StringObj.h"
#include "Sato/ObjUtility.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/Course/Course.h"
#include "JSystem/JKernel/JKRDisposer.h"
#include "Yamamoto/kartCamera.h"

using JGeometry::TVec3f;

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

namespace {
// Share a triangular cross section between adjacent links, closing the
// crevice without the separate GX pyramid. Pre-scale the repeating S axis.
void section(TVec3f (&ring)[3], const TVec3f &center, const TVec3f &axis, TVec3f &side) {
    TVec3f normal;
    normal.cross(axis, side);
    if (normal.dot(normal) < .0001f) {
        side.set(0, 0, 1);
        if (__builtin_fabsf(axis.z) > .99f) side.set(1, 0, 0);
        normal.cross(axis, side);
    }
    normal.normalize();
    side.cross(normal, axis);
    ring[0].scaleAdd(11.55f, normal, center);
    ring[1].scaleAdd(-5.775f, normal, center);
    ring[2].scaleAdd(-10.f, side, ring[1]);
    ring[1].scaleAdd(10.f, side);
}
void vertex(const TVec3f &p, float s, float t) {
    GXPosition3f32(p.x, p.y, p.z);
    GXTexCoord2f32(s, t);
}
}

void ddDrawTestString(TTestString *obj, u32 view) {
    if (!obj || obj->tstObjFlagHidding()) return;
    auto *camera = RCMGetCamera(view);
    if (!camera) return;
    GXLoadPosMtxImm(camera->GetMtx(), 0);
    const auto *nodes = obj->nodes._34;
    const unsigned count = obj->nodes.mStrNodeList.getNumLinks();
    TVec3f ring[2][3], side(1,0,0);
    int current = 0;
    bool started = false;
    for (unsigned i = 0; i+1 < count; ++i) {
        TVec3f axis;
        axis.sub(nodes[i+1].mPos, nodes[i].mPos);
        if (axis.dot(axis) < .0001f) continue;
        axis.normalize();
        if (!started) {
            section(ring[current], nodes[i].mPos, axis, side);
            started = true;
        }
        section(ring[current^1], nodes[i+1].mPos, axis, side);
        float repeats = nodes[i]._34 / 50.f;
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 8);
        for (int j = 0; j < 4; ++j) {
            vertex(ring[current][j%3], 0, j/3.f);
            vertex(ring[current^1][j%3], repeats, j/3.f);
        }
        GXEnd();
        current ^= 1;
    }
}
