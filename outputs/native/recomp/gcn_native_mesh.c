#include "gcn_native_mesh.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

void mkdd_native_mesh_free(MkddNativeMesh *mesh,MkddNativeFree free_vertices) {
    if (!mesh) return;
    if (mesh->vertices && free_vertices) free_vertices(mesh->vertices);
    free(mesh->ranges);
    memset(mesh,0,sizeof(*mesh));
}

bool mkdd_native_mesh_read(FILE *stream,MkddNativeMesh *mesh,
                           MkddNativeAlloc alloc_vertices,MkddNativeFree free_vertices) {
    if (!stream || !mesh || !alloc_vertices || !free_vertices) return false;
    MkddNativeMesh read={0};
    char magic[4];uint32_t header[3];
    bool ok=fread(magic,1,4,stream)==4 && !memcmp(magic,"MK3M",4) &&
        fread(header,sizeof(uint32_t),3,stream)==3 && header[0]==1 &&
        header[1]>0 && header[1]<=4096 && header[2]>0 &&
        header[2]<=200000 && header[2]%3==0;
    if (ok) {
        read.range_count=header[1];read.vertex_count=header[2];
        read.ranges=malloc((size_t)read.range_count*sizeof(*read.ranges));
        read.vertices=alloc_vertices((size_t)read.vertex_count*sizeof(*read.vertices));
        ok=read.ranges && read.vertices &&
           fread(read.ranges,sizeof(*read.ranges),read.range_count,stream)==read.range_count &&
           fread(read.vertices,sizeof(*read.vertices),read.vertex_count,stream)==read.vertex_count &&
           fgetc(stream)==EOF && !ferror(stream);
    }
    uint32_t next=0;
    for (uint32_t i=0;ok && i<read.range_count;i++) {
        const MkddNativeRange *range=&read.ranges[i];
        if (range->first!=next || !range->count || range->count%3 ||
            range->count>read.vertex_count-next || range->texture>=64) ok=false;
        else next+=range->count;
    }
    if (ok && next!=read.vertex_count) ok=false;
    for (uint32_t i=0;ok && i<read.vertex_count;i++) {
        const MkddNativeVertex *v=&read.vertices[i];
        if (!isfinite(v->x)||!isfinite(v->y)||!isfinite(v->z)||
            !isfinite(v->u)||!isfinite(v->v)) ok=false;
    }
    if (!ok) { mkdd_native_mesh_free(&read,free_vertices);return false; }
    *mesh=read;
    return true;
}
