#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* MK3M is the project's converted rigid-mesh format, stored on the SD card. */
typedef struct { float x,y,z,u,v; } MkddNativeVertex;
typedef struct { uint32_t shape,material,texture,first,count; } MkddNativeRange;
typedef struct {
    MkddNativeVertex *vertices;
    MkddNativeRange *ranges;
    uint32_t vertex_count,range_count;
} MkddNativeMesh;
typedef void *(*MkddNativeAlloc)(size_t);
typedef void (*MkddNativeFree)(void *);

/* Caller owns the stream. The vertex allocator may use GPU-visible memory;
   the matching release callback must be passed to mkdd_native_mesh_free. */
bool mkdd_native_mesh_read(FILE *stream,MkddNativeMesh *mesh,
                           MkddNativeAlloc alloc_vertices,MkddNativeFree free_vertices);
void mkdd_native_mesh_free(MkddNativeMesh *mesh,MkddNativeFree free_vertices);
