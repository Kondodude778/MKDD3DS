#include "kart_prototype.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

bool mkdd_collision_ground(const mkdd_collision_mesh *mesh,float x,float z,float min_y,float max_y,float *out_y,uint8_t *surface) {
    (void)mesh;(void)surface;
    if (fabsf(x)>100.0f || fabsf(z)>100.0f || min_y>10.0f || max_y<10.0f) return false;
    *out_y=10.0f;return true;
}

int main(void) {
    mkdd_start_point start={0};start.rotation[2]=10000;start.position.z=-250.0f;
    mkdd_course_route route={0};route.starts=&start;route.start_count=1;
    mkdd_collision_mesh ground={0};mkdd_kart_prototype kart={0};
    assert(mkdd_kart_reset(&kart,&route,&ground));
    assert(kart.position.y==10.0f && kart.on_ground && fabsf(kart.position.z)<0.001f);
    mkdd_kart_step(&kart,&ground,0,true,false,1.0f/30.0f);
    assert(kart.speed>0 && kart.position.z>0);
    mkdd_kart_step(&kart,&ground,1,true,false,1.0f/30.0f);
    assert(kart.heading>0 && kart.position.x>0);
    for (int i=0;i<300;i++) mkdd_kart_step(&kart,&ground,0,true,false,1.0f/30.0f);
    assert(kart.position.z<=100.0f && kart.position.x<=100.0f && kart.speed==0.0f);
    assert(mkdd_kart_reset(&kart,&route,&ground));
    mkdd_kart_step(&kart,&ground,0,false,true,1.0f/30.0f);
    assert(kart.speed<0 && kart.position.z<0);
    route.start_count=0;assert(!mkdd_kart_reset(&kart,&route,&ground));
    puts("kart movement: acceleration, steering, braking and ground boundary passed");
    return 0;
}
