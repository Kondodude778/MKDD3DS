#include "course_actors.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

FILE *mkdd_asset_open(const char *path) { return fopen(path,"rb"); }

int main(void) {
    const char *source="outputs/sd-card/3ds/mkdd/assets/courses/converted/Mario/actors.mk3o";
    mkdd_course_actors actors={0};
    assert(mkdd_course_actors_load(&actors,source));
    assert(actors.count==58 && actors.actors);
    mkdd_course_actors_free(&actors);assert(!actors.actors && actors.count==0);
    const char *bad="work/truncated-actors.mk3o";
    FILE *f=fopen(bad,"wb");assert(f);assert(fwrite("MK3O\1\0\0\0\1\0\0\0",1,12,f)==12);fclose(f);
    assert(!mkdd_course_actors_load(&actors,bad));assert(!actors.actors && actors.count==0);
    remove(bad);
    puts("actor loader: original records load and truncated records reject");
    return 0;
}
