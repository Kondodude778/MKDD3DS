#include "collision.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

FILE *mkdd_asset_open(const char *path) { return fopen(path,"rb"); }

int main(void) {
    mkdd_collision_mesh indexed={0};
    assert(mkdd_collision_load(&indexed,"outputs/sd-card/3ds/mkdd/assets/collision/mario-circuit.mk3c"));
    assert(indexed.bounds);
    mkdd_collision_mesh reference=indexed;reference.bounds=NULL;
    unsigned hits=0;
    for (int x=-40000;x<=40000;x+=4000) for (int z=-40000;z<=40000;z+=4000) {
        float a=0,b=0;uint8_t sa=0,sb=0;
        bool left=mkdd_collision_ground(&indexed,(float)x,(float)z,-100000,100000,&a,&sa);
        bool right=mkdd_collision_ground(&reference,(float)x,(float)z,-100000,100000,&b,&sb);
        assert(left==right);
        if (left) { assert(fabsf(a-b)<0.001f && sa==sb);hits++; }
    }
    assert(hits>0);mkdd_collision_free(&indexed);
    printf("Collision broad phase agrees with original search on 441 points (%u hits)\n",hits);return 0;
}
