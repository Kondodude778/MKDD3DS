#include "kart_prototype.h"
#include <math.h>
#include <string.h>

static float clampf(float x,float lo,float hi) { return x<lo?lo:(x>hi?hi:x); }

bool mkdd_kart_reset(mkdd_kart_prototype *kart,const mkdd_course_route *route,const mkdd_collision_mesh *collision) {
    if (!kart || !route || !route->starts || !route->start_count || !collision) return false;
    const mkdd_start_point *start=&route->starts[0];
    mkdd_kart_prototype next={0}; next.position=start->position;
    float x=(float)start->rotation[0],z=(float)start->rotation[2];
    next.heading=(x*x+z*z<1.0f)?0.0f:atan2f(x,z);
    /* RaceMgr uses a 250-unit forward offset for its time-trial start. */
    next.position.x+=sinf(next.heading)*250.0f;
    next.position.z+=cosf(next.heading)*250.0f;
    float ground;
    if (!mkdd_collision_ground(collision,next.position.x,next.position.z,next.position.y-1000.0f,
                               next.position.y+1000.0f,&ground,NULL)) return false;
    next.position.y=ground;next.on_ground=true;*kart=next;return true;
}

void mkdd_kart_step(mkdd_kart_prototype *kart,const mkdd_collision_mesh *collision,
                    float steering,bool accelerate,bool brake,float seconds) {
    if (!kart || !collision || !kart->on_ground || !isfinite(steering) || !isfinite(seconds) || seconds<=0.0f || seconds>0.1f) return;
    steering=clampf(steering,-1.0f,1.0f);
    if (accelerate) kart->speed+=1100.0f*seconds;
    if (brake) kart->speed-=1800.0f*seconds;
    if (!accelerate && !brake) kart->speed*=fmaxf(0.0f,1.0f-1.2f*seconds);
    kart->speed=clampf(kart->speed,-350.0f,1800.0f);
    float direction=kart->speed<0.0f?-1.0f:1.0f;
    kart->heading+=steering*direction*fminf(fabsf(kart->speed)/400.0f,1.0f)*1.6f*seconds;
    float nx=kart->position.x+sinf(kart->heading)*kart->speed*seconds;
    float nz=kart->position.z+cosf(kart->heading)*kart->speed*seconds;
    float ground;
    if (mkdd_collision_ground(collision,nx,nz,kart->position.y-300.0f,kart->position.y+180.0f,&ground,NULL)) {
        kart->position.x=nx;kart->position.z=nz;kart->position.y=ground;
        kart->wheel_angle=fmodf(kart->wheel_angle+kart->speed*seconds/33.1f,6.283185307f);
    } else {
        /* Stop at unhandled edges rather than moving through missing ground. */
        kart->speed=0.0f;
    }
}
