#pragma once
#include "mesh.h"
#include "material.h"
#include "skeleton.h"
struct J3DShapeTable;
struct J3DMtxBuffer;
struct DDModelAsset {
    DDMesh *mesh;
    DDMaterials *materials;
    J3DShapeTable *shapes;
    J3DJointTree *tree;
};
// Query with null storage. Keep the source (texture bytes) and the aligned
// storage block alive until the last draw. Retire before recycling storage.
extern "C" unsigned ddPrepareModel(const void *src,unsigned size,DDModelAsset *storage,unsigned available);
extern "C" void ddRetireModel(DDModelAsset *asset);
extern "C" int ddDrawMaterial(const DDMaterials *,unsigned,J3DShapeTable *,J3DMtxBuffer *);
