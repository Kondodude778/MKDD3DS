#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float position[3],scale[3];
    int16_t forward[3],up[3];
    uint16_t id,path_id,unknown,point_index;
    uint8_t filter,presence,collision_flag,reserved;
    int16_t parameters[8];
} mkdd_course_actor;
typedef struct { mkdd_course_actor *actors;uint32_t count; } mkdd_course_actors;
bool mkdd_course_actors_load(mkdd_course_actors *actors,const char *path);
void mkdd_course_actors_free(mkdd_course_actors *actors);
