#include "checkpoint.h"
#include <math.h>

static float cross2(float ax,float az,float bx,float bz) { return ax*bz-az*bx; }

bool mkdd_checkpoint_crossing(const mkdd_checkpoint *checkpoint,
                              const mkdd_collision_vertex *from,
                              const mkdd_collision_vertex *to,
                              float max_vertical_distance,
                              float *movement_fraction) {
    if (!checkpoint || !from || !to || !isfinite(max_vertical_distance) || max_vertical_distance<0.0f)
        return false;
    const mkdd_collision_vertex *a=&checkpoint->start,*b=&checkpoint->end;
    if (!isfinite(a->x)||!isfinite(a->y)||!isfinite(a->z)||!isfinite(b->x)||!isfinite(b->y)||!isfinite(b->z)||
        !isfinite(from->x)||!isfinite(from->y)||!isfinite(from->z)||!isfinite(to->x)||!isfinite(to->y)||!isfinite(to->z))
        return false;
    float rx=to->x-from->x,rz=to->z-from->z,sx=b->x-a->x,sz=b->z-a->z;
    float determinant=cross2(rx,rz,sx,sz);
    if (fabsf(determinant)<1e-6f) return false;
    float qx=a->x-from->x,qz=a->z-from->z;
    float t=cross2(qx,qz,sx,sz)/determinant;
    float u=cross2(qx,qz,rx,rz)/determinant;
    /* Excluding the initial position prevents counting the same crossing
       again when one simulation step ends on a checkpoint. */
    if (t<=0.0f || t>1.0f || u<0.0f || u>1.0f) return false;
    float kart_y=from->y+t*(to->y-from->y);
    float gate_y=a->y+u*(b->y-a->y);
    if (fabsf(kart_y-gate_y)>max_vertical_distance) return false;
    if (movement_fraction) *movement_fraction=t;
    return true;
}
