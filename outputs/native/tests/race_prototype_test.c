#include "race_prototype.h"
#include <assert.h>
#include <stdio.h>

static void cross(mkdd_race_prototype *race,const mkdd_course_route *route,float z,bool forward) {
    mkdd_collision_vertex a={0,0,z+(forward?-1:1)},b={0,0,z+(forward?1:-1)};
    mkdd_race_prototype_step(race,route,&a,&b);
}
int main(void) {
    mkdd_checkpoint gates[]={{{10,5000,0},{-10,5000,0}},{{10,5000,10},{-10,5000,10}}};
    mkdd_course_route route={0};route.checkpoints=gates;route.checkpoint_count=2;route.laps=2;
    mkdd_race_prototype race;assert(mkdd_race_prototype_reset(&race,&route));
    cross(&race,&route,0,false);assert(!race.started);
    cross(&race,&route,0,true);assert(race.started && race.next_checkpoint==1);
    cross(&race,&route,0,true);assert(race.completed_laps==0);
    cross(&race,&route,10,true);assert(race.next_checkpoint==0);
    cross(&race,&route,0,true);assert(race.completed_laps==1 && !race.finished);
    cross(&race,&route,10,true);cross(&race,&route,0,true);assert(race.finished && race.completed_laps==2);
    puts("race prototype: ordered forward gates, laps and finish passed");return 0;
}
