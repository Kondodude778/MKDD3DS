#pragma once
#include "gcn_native_mesh.h"

/* Streams the project's baked MK3A animation without keeping every frame in
   the limited 3DS heap. The stream stays owned by the caller. */
typedef struct {
    FILE *stream;
    uint32_t frame_count,vertex_count;
} MkddNativeAnimation;
bool mkdd_native_animation_open(FILE *stream,uint32_t expected_vertices,MkddNativeAnimation *animation);
bool mkdd_native_animation_frame(const MkddNativeAnimation *animation,uint32_t frame,
                                 MkddNativeVertex *vertices,size_t capacity);
