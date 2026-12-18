#include "rigid_body.h"
#include <math.h>
#include <stddef.h>

/* Based on KartBody::MakeMassBody, DoForce, CalcMovement and the midpoint
 * angular update in DoCalcWgVel from doldecomp/mkdd, CC0-1.0. */
static bool valid(mkdd_physics_vec3 v) { return isfinite(v.x)&&isfinite(v.y)&&isfinite(v.z); }
static mkdd_physics_vec3 cross(mkdd_physics_vec3 a,mkdd_physics_vec3 b) {
    return (mkdd_physics_vec3){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
bool mkdd_rigid_mass(float density,float x,float y,float z,mkdd_rigid_body_terms *out) {
    if (!out || !isfinite(density) || !isfinite(x) || !isfinite(y) || !isfinite(z) ||
        density<=0.0f || x<=0.0f || y<=0.0f || z<=0.0f) return false;
    float mass=x*y*z*density*8.0f;
    float factor=(mass/12.0f)*4.0f;
    mkdd_rigid_body_terms result={mass,{factor*(y*y+z*z),factor*(z*z+x*x),factor*(x*x+y*y)}, {0,0,0},{0,0,0}};
    if (!isfinite(result.mass) || !valid(result.inertia) || result.inertia.x<=0.0f || result.inertia.y<=0.0f || result.inertia.z<=0.0f) return false;
    *out=result;return true;
}
bool mkdd_rigid_apply_force(mkdd_rigid_body_terms *body,mkdd_physics_vec3 center,
                            mkdd_physics_vec3 point,mkdd_physics_vec3 force) {
    if (!body || !valid(center) || !valid(point) || !valid(force) || !valid(body->force) || !valid(body->torque)) return false;
    mkdd_physics_vec3 arm={point.x-center.x,point.y-center.y,point.z-center.z};
    mkdd_physics_vec3 t=cross(arm,force);
    mkdd_physics_vec3 f={body->force.x+force.x,body->force.y+force.y,body->force.z+force.z};
    mkdd_physics_vec3 torque={body->torque.x+t.x,body->torque.y+t.y,body->torque.z+t.z};
    if (!valid(f) || !valid(torque)) return false;
    body->force=f;body->torque=torque;return true;
}
bool mkdd_rigid_angular_accel(mkdd_physics_vec3 w,mkdd_physics_vec3 t,
                               mkdd_physics_vec3 i,mkdd_physics_vec3 *out) {
    if (!out || !valid(w) || !valid(t) || !valid(i) || i.x<=0.0f || i.y<=0.0f || i.z<=0.0f) return false;
    mkdd_physics_vec3 result={
        (w.y*(i.y-i.z)*w.z+t.x)/i.x,
        (w.z*(i.z-i.x)*w.x+t.y)/i.y,
        (w.x*(i.x-i.y)*w.y+t.z)/i.z};
    if (!valid(result)) return false;
    *out=result;return true;
}
bool mkdd_rigid_integrate_angular(mkdd_physics_vec3 w,mkdd_physics_vec3 torque,
                                   mkdd_physics_vec3 inertia,float step_scale,mkdd_physics_vec3 *out) {
    mkdd_physics_vec3 a,mid,next;
    if (!out || !isfinite(step_scale) || step_scale<0.0f || !mkdd_rigid_angular_accel(w,torque,inertia,&a)) return false;
    mid=(mkdd_physics_vec3){w.x+step_scale*a.x/2.0f,w.y+step_scale*a.y/2.0f,w.z+step_scale*a.z/2.0f};
    if (!mkdd_rigid_angular_accel(mid,torque,inertia,&a)) return false;
    next=(mkdd_physics_vec3){w.x+step_scale*a.x,w.y+step_scale*a.y,w.z+step_scale*a.z};
    if (!valid(next)) return false;
    *out=next;return true;
}
