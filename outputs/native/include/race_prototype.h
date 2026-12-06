#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "course_route.h"

/* A single-path time-trial experiment; not the original race-state system. */
typedef struct {
    uint32_t next_checkpoint,completed_laps,total_laps;
    uint32_t elapsed_frames;
    bool started,finished;
} mkdd_race_prototype;
bool mkdd_race_prototype_reset(mkdd_race_prototype *race,const mkdd_course_route *route);
void mkdd_race_prototype_step(mkdd_race_prototype *race,const mkdd_course_route *route,
                              const mkdd_collision_vertex *from,const mkdd_collision_vertex *to);
