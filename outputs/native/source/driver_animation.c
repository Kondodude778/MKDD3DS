#include "driver_animation.h"
#include "config.h"
#include <3ds.h>
#include <citro3d.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void mkdd_driver_animation_free(mkdd_driver_animation *animation) {
    if (!animation) return;
    free(animation->frames); memset(animation,0,sizeof(*animation));
}

bool mkdd_driver_animation_load(mkdd_driver_animation *animation,const char *path,uint32_t vertices) {
    if (!animation || !path || !vertices) return false;
    memset(animation,0,sizeof(*animation));
    FILE *f=mkdd_asset_open(path);
    if (!f) return false;
    char magic[4]; uint32_t header[3];
    bool ok=fread(magic,1,4,f)==4 && !memcmp(magic,"MK3A",4) &&
        fread(header,sizeof(uint32_t),3,f)==3 && header[0]==1 && header[1]>0 && header[1]<=1000 && header[2]==vertices;
    size_t count=0;
    if (ok) {
        count=(size_t)header[1]*vertices;
        if (count>16*1024*1024/sizeof(mkdd_mesh_vertex)) ok=false;
    }
    if (ok) {
        animation->frames=malloc(count*sizeof(*animation->frames));
        ok=animation->frames && fread(animation->frames,sizeof(*animation->frames),count,f)==count && fgetc(f)==EOF && !ferror(f);
    }
    for (size_t i=0;ok && i<count;i++) {
        const mkdd_mesh_vertex *v=&animation->frames[i];
        if (!isfinite(v->x)||!isfinite(v->y)||!isfinite(v->z)||!isfinite(v->u)||!isfinite(v->v)) ok=false;
    }
    fclose(f);
    if (!ok) { mkdd_driver_animation_free(animation); return false; }
    animation->frame_count=header[1];animation->vertex_count=vertices;animation->current_frame=UINT32_MAX;
    return true;
}

void mkdd_driver_animation_update(mkdd_driver_animation *animation,mkdd_course_mesh *mesh,uint64_t elapsed_ms) {
    if (!animation || !animation->frames || !mesh || !mesh->vertices || mesh->vertex_count!=animation->vertex_count) return;
    /* This is a provisional 30 Hz animation sample rate, not a measured game frame rate. */
    uint32_t frame=(uint32_t)((elapsed_ms*30/1000)%animation->frame_count);
    if (frame==animation->current_frame) return;
    C3D_FrameSync();
    size_t bytes=(size_t)mesh->vertex_count*sizeof(*mesh->vertices);
    memcpy(mesh->vertices,animation->frames+(size_t)frame*mesh->vertex_count,bytes);
    GSPGPU_FlushDataCache(mesh->vertices,bytes);
    animation->current_frame=frame;
}
