#include "course_route.h"
#include "config.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(mkdd_collision_vertex) == 12, "route vertex layout mismatch");
_Static_assert(sizeof(mkdd_checkpoint) == 24, "checkpoint layout mismatch");
_Static_assert(sizeof(mkdd_start_point) == 24, "start point layout mismatch");

static bool valid_point(const mkdd_collision_vertex *v) {
    return isfinite(v->x) && isfinite(v->y) && isfinite(v->z);
}
void mkdd_route_free(mkdd_course_route *route) {
    if (!route) return;
    free(route->centerline); free(route->checkpoints); free(route->starts);
    memset(route, 0, sizeof(*route));
}
bool mkdd_route_load(mkdd_course_route *route, const char *asset_path) {
    if (!route || !asset_path) return false;
    memset(route, 0, sizeof(*route));
    FILE *f = mkdd_asset_open(asset_path);
    if (!f) return false;
    char magic[4]; uint32_t h[6];
    bool ok = fread(magic,1,4,f)==4 && memcmp(magic,"MK3R",4)==0 &&
        fread(h,sizeof(uint32_t),6,f)==6 && h[0]==1 && h[2]>0 && h[2]<=100 &&
        h[3]>0 && h[3]<=10000 && h[4]>0 && h[4]<=10000 && h[5]>0 && h[5]<=1000;
    if (ok) {
        route->course_id=h[1]; route->laps=h[2]; route->centerline_count=h[3];
        route->checkpoint_count=h[4]; route->start_count=h[5];
        route->centerline=malloc((size_t)h[3]*sizeof(*route->centerline));
        route->checkpoints=malloc((size_t)h[4]*sizeof(*route->checkpoints));
        route->starts=malloc((size_t)h[5]*sizeof(*route->starts));
        ok=route->centerline && route->checkpoints && route->starts &&
            fread(route->centerline,sizeof(*route->centerline),h[3],f)==h[3] &&
            fread(route->checkpoints,sizeof(*route->checkpoints),h[4],f)==h[4] &&
            fread(route->starts,sizeof(*route->starts),h[5],f)==h[5] && fgetc(f)==EOF && !ferror(f);
    }
    if (ok) {
        for (uint32_t i=0;i<route->centerline_count;i++) if (!valid_point(&route->centerline[i])) { ok=false; break; }
        for (uint32_t i=0;ok && i<route->checkpoint_count;i++)
            if (!valid_point(&route->checkpoints[i].start) || !valid_point(&route->checkpoints[i].end)) ok=false;
        for (uint32_t i=0;ok && i<route->start_count;i++) if (!valid_point(&route->starts[i].position)) ok=false;
    }
    fclose(f);
    if (!ok) mkdd_route_free(route);
    return ok;
}
