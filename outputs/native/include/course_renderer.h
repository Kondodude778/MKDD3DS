#pragma once
#include <stdbool.h>
#include <3ds.h>
#include <citro3d.h>
#include "course_mesh.h"
#include "course_route.h"
#include "kart_prototype.h"

/* The caller initializes Citro3D first and starts the frame. */
bool course_renderer_init(void);
void course_renderer_set_texture_dir(const char *directory);
void course_renderer_set_driver_texture_dir(const char *directory);
bool course_renderer_draw(const mkdd_course_mesh *mesh,const mkdd_course_route *route,
                          const mkdd_course_mesh *kart,const mkdd_course_mesh *tire_l,
                          const mkdd_course_mesh *tire_r,const mkdd_course_mesh *driver,
                          const mkdd_kart_prototype *state,float orbit,float height,bool rear_view,
                          bool right_eye,float eye_separation);
C3D_RenderTarget *course_renderer_target(bool right_eye);
void course_renderer_exit(void);
