#ifndef MKDD_PRIVATE_PUDDLE_OWNER
#define MKDD_PRIVATE_PUDDLE_OWNER
#include "mesh.h"
#include "material.h"
#include "puddle_api.h"
typedef struct{uint16_t shape,triangles,nvertices;uint16_t original[222],indices[471];} DDPuddleOrigShape;
typedef struct DDPuddleOwner{
 struct DDPuddleOwner*next;const DDMesh*mesh;DDImage baseTex,warpTex;
 uint32_t basePairs[128*128],warpPairs[64*64];DDPuddleOrigShape shapes[2];
} DDPuddleOwner;
void ddPuddleRegister(const void*,unsigned,DDMesh*,const DDMaterials*);
const DDPuddleOwner *ddPuddleFind(const DDMesh*);
void ddPuddleReleaseSource(const DDMesh*);
#endif
