#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { float x, y, z; } mkdd_collision_vertex;
typedef struct { uint32_t a, b, c; uint8_t surface, attribute; uint16_t reserved; } mkdd_collision_face;
typedef struct { float min_x,max_x,min_z,max_z; } mkdd_collision_bounds;
typedef struct {
    mkdd_collision_vertex *vertices;
    mkdd_collision_face *faces;
    mkdd_collision_bounds *bounds;
    uint32_t vertex_count, face_count;
} mkdd_collision_mesh;

bool mkdd_collision_load(mkdd_collision_mesh *mesh, const char *asset_path);
void mkdd_collision_free(mkdd_collision_mesh *mesh);
bool mkdd_collision_ground(const mkdd_collision_mesh *mesh, float x, float z,
                           float min_y, float max_y, float *out_y, uint8_t *out_surface);
