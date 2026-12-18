#pragma once
#include "gcn_native_mesh.h"
#include <citro3d.h>

typedef struct {
    MkddNativeMesh mesh;
    C3D_Tex textures[64];
    float uv_rect[64][4];
    bool loaded[64];
} MkddNativeGpuMesh;

/* Paths are relative to the external game asset root. */
bool mkdd_native_gpu_mesh_load(MkddNativeGpuMesh *gpu,const char *mesh_path,const char *texture_dir);
void mkdd_native_gpu_mesh_free(MkddNativeGpuMesh *gpu);
