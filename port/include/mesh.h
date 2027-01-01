#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    float pos[4]; // W selects a row of the 10-matrix palette, not homogeneous W.
    uint8_t rgba[4];
    float uv[2],normal[3],uv1[2];
    uint8_t texRow,reserved[3];
} DDMeshVertex;
typedef struct {
    uint32_t first,count;
    uint16_t matrices[10],used;
    uint8_t kind,slots;
} DDMeshGroup;
typedef struct {
    uint32_t first;
    uint16_t count,attributes;
    float radius,min[3],max[3];
} DDMeshShape;
typedef struct DDMesh {
    uint32_t shapeCount,groupCount,vertexCount,indexCount;
    uint32_t shapes,groups,vertices,indices;
} DDMesh;
// The result has no pointers into the source. Query with a null destination.
// Offsets are relative to the returned block, including index padding.
uint32_t ddReadMesh(const void *source,uint32_t capacity,void *out,uint32_t available);
uint32_t ddPackMesh(const void *src,uint32_t capacity,void *(*allocate)(uint32_t),DDMesh **result);
DDMesh *ddCreateMesh(const void *source,unsigned capacity);
typedef struct {float lo[3],hi[3];} DDWaveBounds80;
const DDWaveBounds80 *ddStaticWaveBounds80(const DDMesh *wave,const DDMesh *owner);
void ddRetireMesh(DDMesh *mesh);
void ddNormalView(const float (*matrices)[3][3]);
int ddDrawSimple(const DDMesh *mesh,unsigned shape);
int ddDrawShape(const DDMesh *mesh,unsigned shape,const float (*view)[3][4],unsigned count);
#ifdef __cplusplus
}
#endif
