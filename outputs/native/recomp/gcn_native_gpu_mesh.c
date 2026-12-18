#include "gcn_native_gpu_mesh.h"
#include <3ds.h>
#include <tex3ds.h>
#include <stdio.h>
#include <string.h>

extern FILE *mkdd_asset_open(const char *path);
extern void mkdd_boot_log(const char *message);

static void report_load_failure(const char *stage,const char *path) {
    char message[256];
    snprintf(message,sizeof message,"Native GPU mesh: %s failed (%s)",stage,path);
    mkdd_boot_log(message);
}

void mkdd_native_gpu_mesh_free(MkddNativeGpuMesh *gpu) {
    if (!gpu) return;
    for (unsigned i=0;i<64;i++) if (gpu->loaded[i]) C3D_TexDelete(&gpu->textures[i]);
    mkdd_native_mesh_free(&gpu->mesh,linearFree);
    memset(gpu,0,sizeof(*gpu));
}

bool mkdd_native_gpu_mesh_load(MkddNativeGpuMesh *gpu,const char *mesh_path,const char *texture_dir) {
    if (!gpu || !mesh_path || !texture_dir) return false;
    MkddNativeGpuMesh tmp={0};
    FILE *file=mkdd_asset_open(mesh_path);
    if (!file) { report_load_failure("mesh open",mesh_path);return false; }
    bool ok=mkdd_native_mesh_read(file,&tmp.mesh,linearAlloc,linearFree);
    fclose(file);
    if (!ok) report_load_failure("mesh read or allocation",mesh_path);
    for (uint32_t i=0;ok && i<tmp.mesh.range_count;i++) {
        unsigned index=tmp.mesh.ranges[i].texture;
        if (tmp.loaded[index]) continue;
        char path[192];
        int n=snprintf(path,sizeof path,"%s/%03u.t3x",texture_dir,index);
        if (n<0 || (size_t)n>=sizeof path) { ok=false;break; }
        FILE *texture=mkdd_asset_open(path);
        if (!texture) { report_load_failure("texture open",path);ok=false;break; }
        Tex3DS_Texture imported=Tex3DS_TextureImportStdio(texture,&tmp.textures[index],NULL,false);
        fclose(texture);
        if (!imported) { report_load_failure("texture import",path);ok=false;break; }
        const Tex3DS_SubTexture *sub=Tex3DS_GetSubTexture(imported,0);
        if (!sub || Tex3DS_SubTextureRotated(sub)) {
            report_load_failure("texture coordinates",path);
            Tex3DS_TextureFree(imported);C3D_TexDelete(&tmp.textures[index]);ok=false;break;
        }
        float *uv=tmp.uv_rect[index];
        uv[0]=sub->left;uv[1]=sub->top;uv[2]=sub->right-sub->left;uv[3]=sub->bottom-sub->top;
        Tex3DS_TextureFree(imported);
        C3D_TexSetFilter(&tmp.textures[index],GPU_LINEAR,GPU_LINEAR);
        C3D_TexSetWrap(&tmp.textures[index],GPU_REPEAT,GPU_REPEAT);
        tmp.loaded[index]=true;
    }
    if (!ok) { mkdd_native_gpu_mesh_free(&tmp);return false; }
    GSPGPU_FlushDataCache(tmp.mesh.vertices,(u32)((size_t)tmp.mesh.vertex_count*sizeof(*tmp.mesh.vertices)));
    *gpu=tmp;
    return true;
}
