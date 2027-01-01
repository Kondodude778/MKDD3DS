#pragma once
#include <stdint.h>
#include "mesh.h"
#include <citro3d.h>
typedef struct{float p[3],u,v;} EP157;
typedef struct{float m[12],px,py;} EV157;
typedef struct{float u,v,relativeW;} EyeValues157;
typedef struct{const C3D_BufInfo*info;const unsigned short*index;} DDIceTaken159;
const EP157*ddEyeGet159(const DDMesh*m,const void*raw);
int ddEyeCommit159(const DDMesh*m,const void*raw,const EyeValues157 val[15],DDIceTaken159*out);
void ddEyeNew159(void);
void ddEyeDrop159(DDMesh*m);
void ddEyeFreed159(DDMesh*m);
void ddEyeAll159(void);
