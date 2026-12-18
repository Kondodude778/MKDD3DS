#include "course_actors.h"
#include "config.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(mkdd_course_actor)==64,"actor record layout mismatch");
void mkdd_course_actors_free(mkdd_course_actors *actors) {
    if (!actors) return;
    free(actors->actors);memset(actors,0,sizeof(*actors));
}
bool mkdd_course_actors_load(mkdd_course_actors *actors,const char *path) {
    if (!actors || !path) return false;
    memset(actors,0,sizeof(*actors));
    FILE *f=mkdd_asset_open(path);if (!f) return false;
    char magic[4];uint32_t h[2];
    bool ok=fread(magic,1,4,f)==4 && !memcmp(magic,"MK3O",4) &&
        fread(h,sizeof(uint32_t),2,f)==2 && h[0]==1 && h[1]<=10000;
    if (ok && h[1]) {
        actors->actors=malloc((size_t)h[1]*sizeof(*actors->actors));
        ok=actors->actors && fread(actors->actors,sizeof(*actors->actors),h[1],f)==h[1];
    }
    if (ok) ok=fgetc(f)==EOF && !ferror(f);
    for (uint32_t i=0;ok && i<h[1];i++)
        for (unsigned j=0;j<3;j++)
            if (!isfinite(actors->actors[i].position[j]) || !isfinite(actors->actors[i].scale[j])) ok=false;
    fclose(f);
    if (!ok) { mkdd_course_actors_free(actors);return false; }
    actors->count=h[1];return true;
}
