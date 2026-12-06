#include "race_prototype.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

FILE *mkdd_asset_open(const char *path) { return fopen(path,"rb"); }

int main(void) {
    mkdd_course_route route={0};
    assert(mkdd_route_load(&route,"outputs/sd-card/3ds/mkdd/assets/courses/mario-circuit.mk3r"));
    assert(route.course_id==37 && route.centerline_count>=57);
    mkdd_race_prototype race;assert(mkdd_race_prototype_reset(&race,&route));
    const mkdd_start_point *s=&route.starts[0];
    float heading=atan2f((float)s->rotation[0],(float)s->rotation[2]);
    mkdd_collision_vertex from=s->position;from.x+=sinf(heading)*250;from.z+=cosf(heading)*250;
    /* The first 57 route points form Mario Circuit's main loop; later points
       belong to other path groups. Subdivide the path to approximate motion. */
    for (unsigned loop=0;loop<4 && !race.finished;loop++) for (unsigned i=0;i<57;i++) {
        mkdd_collision_vertex target=route.centerline[i],start=from;
        float dx=target.x-start.x,dz=target.z-start.z;
        int steps=(int)ceilf(sqrtf(dx*dx+dz*dz)/100.0f);if (steps<1) steps=1;
        for (int j=1;j<=steps;j++) {
            float t=(float)j/(float)steps;
            mkdd_collision_vertex to={start.x+dx*t,start.y,target.z+(start.z-target.z)*(1.0f-t)};
            mkdd_race_prototype_step(&race,&route,&from,&to);from=to;
        }
    }
    assert(race.finished && race.completed_laps==route.laps);
    mkdd_route_free(&route);puts("Mario Circuit: original route crosses ordered gates and finishes");return 0;
}
