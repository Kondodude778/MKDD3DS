#pragma once
#include <stdbool.h>
#include "course_route.h"
#include "collision.h"

/* Temporary arcade movement, not the original Double Dash physics. */
typedef struct {
    mkdd_collision_vertex position;
    float heading, speed, wheel_angle;
    bool on_ground;
} mkdd_kart_prototype;

bool mkdd_kart_reset(mkdd_kart_prototype *kart,const mkdd_course_route *route,const mkdd_collision_mesh *collision);
void mkdd_kart_step(mkdd_kart_prototype *kart,const mkdd_collision_mesh *collision,
                    float steering,bool accelerate,bool brake,float seconds);
