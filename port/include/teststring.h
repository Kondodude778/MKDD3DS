#pragma once
#include "Sato/GeographyObj.h"
#include "JSystem/JUtility/JUTTexture.h"

class TTestString;
class TTestStrSupervisor final : public GeoObjSupervisor {
public:
    JSUList<TTestString> strings;
    JUTTexture *texture = nullptr;
    JGeometry::TVec3f up{0, 1, 0};
    void reset() override;
    void calc() override;
    void load() override;
    void drawAll(u32);
};
extern TTestStrSupervisor *ddTestStrSupervisor;
void ddDrawTestString(TTestString *, u32);
GeographyObj *ddNewTestString(const CrsData::SObject &);
