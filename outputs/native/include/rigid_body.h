#pragma once
#include <stdbool.h>

typedef struct { float x,y,z; } mkdd_physics_vec3;
typedef struct {
    float mass;
    mkdd_physics_vec3 inertia;
    mkdd_physics_vec3 force;
    mkdd_physics_vec3 torque;
} mkdd_rigid_body_terms;

/* Primitive equations from the Double Dash decompilation. Dimensions are
 * half-extents; these functions are not a complete kart physics simulation. */
bool mkdd_rigid_mass(float density,float half_x,float half_y,float half_z,
                     mkdd_rigid_body_terms *out);
bool mkdd_rigid_apply_force(mkdd_rigid_body_terms *body,mkdd_physics_vec3 center,
                            mkdd_physics_vec3 point,mkdd_physics_vec3 force);
bool mkdd_rigid_angular_accel(mkdd_physics_vec3 angular_velocity,
                               mkdd_physics_vec3 local_torque,
                               mkdd_physics_vec3 inertia,
                               mkdd_physics_vec3 *out);
bool mkdd_rigid_integrate_angular(mkdd_physics_vec3 angular_velocity,
                                   mkdd_physics_vec3 local_torque,
                                   mkdd_physics_vec3 inertia,float step_scale,
                                   mkdd_physics_vec3 *out);
