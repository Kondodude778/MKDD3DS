#pragma once
#include <stdint.h>
#include "texture.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { float start,end,nearZ,farZ; uint32_t rgba; uint8_t type,range; uint16_t center; } DDFog;
extern DDFog ddFogCurrent;
#define DD_STATE_FIELDS \
    uint16_t tex[8],shape,joint; \
    uint8_t mode,cull,channels,gens,count,indirect,wave,swapTable[4],earlyZ; \
    uint8_t depth[4],blend[4],alpha[8],control[4][8],gen[8][4]; \
    uint8_t color[2][4],ambient[2][4],konst[4][4]; \
    int16_t reg[4][4]; \
    float uv[2][4]; \
    uint8_t transformed[2],environment,padding[5]; \
    float envRows[2][4]; \
    float uvCross[2][2]; \
    DDFog fog;
typedef struct { DD_STATE_FIELDS } DDMaterialState;
typedef struct {
    union { DDMaterialState state; struct { DD_STATE_FIELDS }; };
#undef DD_STATE_FIELDS
    uint8_t stage[16][20],order[16][4],swap[16][4],ksel[16],asel[16];
} DDMaterial;
typedef struct {
    unsigned count,textures;
    DDMaterial *items;
    DDImage *images;
    DDPalette *palettes;
    const struct DDMesh *waveMesh,*sourceMesh;
    unsigned waveMaterial;
} DDMaterials;
struct DDMesh *ddCreateModelMesh(const void *,unsigned,DDMaterials *);
// Only image and palette bytes borrow the original asset.
unsigned ddMaterialCount(const void *src,unsigned size);
unsigned ddReadMaterials(const void *src,unsigned size,DDMaterials *out,unsigned available);
void ddEnvironmentView(const float view[3][4]);
int ddBindState(const DDMaterials *,unsigned,const DDMaterialState *);
int ddBindMaterial(const DDMaterials *table,unsigned index);
#ifdef __cplusplus
}
#endif
