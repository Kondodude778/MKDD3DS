#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "course_mesh.h"

typedef struct {
    mkdd_mesh_vertex *frames;
    uint32_t frame_count, vertex_count, current_frame;
} mkdd_driver_animation;

bool mkdd_driver_animation_load(mkdd_driver_animation *animation,const char *path,uint32_t vertices);
void mkdd_driver_animation_free(mkdd_driver_animation *animation);
void mkdd_driver_animation_update(mkdd_driver_animation *animation,mkdd_course_mesh *mesh,uint64_t elapsed_ms);
