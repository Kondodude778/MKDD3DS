#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "collision.h"

typedef struct { mkdd_collision_vertex start, end; } mkdd_checkpoint;
typedef struct {
    mkdd_collision_vertex position;
    int16_t rotation[3];
    uint8_t orientation, player_id;
    int16_t respawn_offset_y;
    uint8_t reserved[2];
} mkdd_start_point;
typedef struct {
    uint32_t course_id, laps, centerline_count, checkpoint_count, start_count;
    mkdd_collision_vertex *centerline;
    mkdd_checkpoint *checkpoints;
    mkdd_start_point *starts;
} mkdd_course_route;
bool mkdd_route_load(mkdd_course_route *route, const char *asset_path);
void mkdd_route_free(mkdd_course_route *route);
