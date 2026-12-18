#include "gcn_native_animation.h"
#include <limits.h>
#include <math.h>
#include <string.h>

bool mkdd_native_animation_open(FILE *stream,uint32_t expected_vertices,MkddNativeAnimation *animation) {
    if (!stream || !animation || !expected_vertices) return false;
    char magic[4];uint32_t header[3];
    if (fseek(stream,0,SEEK_SET) || fread(magic,1,4,stream)!=4 || memcmp(magic,"MK3A",4) ||
        fread(header,sizeof(uint32_t),3,stream)!=3 || header[0]!=1 || !header[1] ||
        header[2]!=expected_vertices || header[2]>200000) return false;
    uint64_t bytes=16u+(uint64_t)header[1]*header[2]*sizeof(MkddNativeVertex);
    if (bytes>LONG_MAX || fseek(stream,0,SEEK_END)) return false;
    long actual=ftell(stream);
    if (actual<0 || (uint64_t)actual!=bytes) return false;
    animation->stream=stream;animation->frame_count=header[1];animation->vertex_count=header[2];
    return true;
}

bool mkdd_native_animation_frame(const MkddNativeAnimation *animation,uint32_t frame,
                                 MkddNativeVertex *vertices,size_t capacity) {
    if (!animation || !animation->stream || !vertices || frame>=animation->frame_count ||
        capacity<animation->vertex_count) return false;
    uint64_t offset=16u+(uint64_t)frame*animation->vertex_count*sizeof(*vertices);
    if (offset>LONG_MAX || fseek(animation->stream,(long)offset,SEEK_SET) ||
        fread(vertices,sizeof(*vertices),animation->vertex_count,animation->stream)!=animation->vertex_count)
        return false;
    for (uint32_t i=0;i<animation->vertex_count;i++) {
        const MkddNativeVertex *v=&vertices[i];
        if (!isfinite(v->x)||!isfinite(v->y)||!isfinite(v->z)||!isfinite(v->u)||!isfinite(v->v)) return false;
    }
    return true;
}
