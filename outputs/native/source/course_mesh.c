#include "course_mesh.h"
#include "config.h"
#include <3ds.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(mkdd_mesh_vertex)==20,"mesh vertex layout mismatch");
_Static_assert(sizeof(mkdd_mesh_range)==20,"mesh range layout mismatch");
void mkdd_mesh_free(mkdd_course_mesh *mesh) {
    if (!mesh) return;
    if (mesh->vertices) linearFree(mesh->vertices);
    free(mesh->ranges);
    memset(mesh,0,sizeof(*mesh));
}
bool mkdd_mesh_load(mkdd_course_mesh *mesh,const char *path) {
    if (!mesh || !path) return false;
    memset(mesh,0,sizeof(*mesh));
    FILE *f=mkdd_asset_open(path);
    if (!f) return false;
    char magic[4]; uint32_t h[3];
    bool ok=fread(magic,1,4,f)==4 && memcmp(magic,"MK3M",4)==0 &&
        fread(h,sizeof(uint32_t),3,f)==3 && h[0]==1 && h[1]>0 && h[1]<=4096 &&
        h[2]>0 && h[2]<=200000 && h[2]%3==0;
    if (ok) {
        mesh->range_count=h[1]; mesh->vertex_count=h[2];
        mesh->ranges=malloc((size_t)h[1]*sizeof(*mesh->ranges));
        mesh->vertices=linearAlloc((size_t)h[2]*sizeof(*mesh->vertices));
        ok=mesh->ranges && mesh->vertices &&
           fread(mesh->ranges,sizeof(*mesh->ranges),h[1],f)==h[1] &&
           fread(mesh->vertices,sizeof(*mesh->vertices),h[2],f)==h[2] &&
           fgetc(f)==EOF && !ferror(f);
    }
    if (ok) {
        uint32_t next=0;
        for (uint32_t i=0;i<mesh->range_count;i++) {
            const mkdd_mesh_range *r=&mesh->ranges[i];
            if (r->first!=next || r->count==0 || r->count%3 || r->count>mesh->vertex_count-next) { ok=false; break; }
            next+=r->count;
        }
        if (next!=mesh->vertex_count) ok=false;
        for (uint32_t i=0;ok && i<mesh->vertex_count;i++) {
            const mkdd_mesh_vertex *v=&mesh->vertices[i];
            if (!isfinite(v->x)||!isfinite(v->y)||!isfinite(v->z)||!isfinite(v->u)||!isfinite(v->v)) ok=false;
        }
    }
    fclose(f);
    if (!ok) mkdd_mesh_free(mesh);
    else GSPGPU_FlushDataCache(mesh->vertices,(size_t)mesh->vertex_count*sizeof(*mesh->vertices));
    return ok;
}
