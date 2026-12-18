#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct { float x,y,z,u,v; } mkdd_mesh_vertex;
typedef struct { uint32_t shape,material,texture,first,count; } mkdd_mesh_range;
typedef struct {
    mkdd_mesh_vertex *vertices;
    mkdd_mesh_range *ranges;
    uint32_t vertex_count,range_count;
} mkdd_course_mesh;
bool mkdd_mesh_load(mkdd_course_mesh *mesh,const char *path);
void mkdd_mesh_free(mkdd_course_mesh *mesh);
