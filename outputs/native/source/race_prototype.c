#include "race_prototype.h"
#include "checkpoint.h"
#include <float.h>
#include <string.h>

bool mkdd_race_prototype_reset(mkdd_race_prototype *race,const mkdd_course_route *route) {
    if (!race || !route || !route->checkpoints || route->checkpoint_count<2 || !route->laps) return false;
    memset(race,0,sizeof(*race));race->total_laps=route->laps;return true;
}

void mkdd_race_prototype_step(mkdd_race_prototype *race,const mkdd_course_route *route,
                              const mkdd_collision_vertex *from,const mkdd_collision_vertex *to) {
    if (!race || !route || !from || !to || race->finished || !route->checkpoints ||
        race->next_checkpoint>=route->checkpoint_count) return;
    if (race->started && race->elapsed_frames<2147483u) race->elapsed_frames++;
    const mkdd_checkpoint *gate=&route->checkpoints[race->next_checkpoint];
    float dx=to->x-from->x,dz=to->z-from->z;
    float gx=gate->end.x-gate->start.x,gz=gate->end.z-gate->start.z;
    /* Mario Circuit's forward checkpoint winding has positive cross product. */
    if (dx*gz-dz*gx<=0.0f || !mkdd_checkpoint_crossing(gate,from,to,FLT_MAX,NULL)) return;
    if (race->next_checkpoint==0) {
        if (race->started) {
            race->completed_laps++;
            if (race->completed_laps>=race->total_laps) { race->finished=true;return; }
        } else race->started=true;
    }
    race->next_checkpoint=(race->next_checkpoint+1)%route->checkpoint_count;
}
