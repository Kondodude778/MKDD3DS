#pragma once
#include "types.h"
#include "JSystem/JGeometry/Vec.h"
struct DDFlareSprite {
    int texture;
    float x,y,scaleX,scaleY;
    u32 rgba;
    bool tinted;
};
struct DDFlareView {
    int view,alpha,maxAlpha,screenAlpha,screenAccumulator,screenMode,screenMax,screenMin;
    bool wasVisible,visible;
    float x,y,distance,angle,spacing,left,top,right,bottom;
    u8 red,green,blue;
    DDFlareSprite sprites[21];
};
void ddFlareCalc(DDFlareView &,const JGeometry::TVec3f &);
void ddFlareInitLayout(DDFlareView &);
void ddFlareLayout(DDFlareView &,float,float);
