#include "mkdd_runs.h"
#include <stdio.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"check failed at %d: %s\n",__LINE__,#x);return 1;} }while(0)
static MkddRuns cache;
int main(void) {
    uint8_t ram[512]={0}, stream[18*4]={0};
    MkddRunKey key={.count=18,.stride=4,.coord=2,.textured=1};
    MkddSpan spans[3]={0};
    mkdd_span_add(spans,32,12);
    mkdd_span_add(&spans[1],80,4);
    mkdd_span_add(&spans[2],208,8);
    mkdd_span_add(&spans[0],0,12);
    CHECK(spans[0].first==0 && spans[0].end==44);
    const MkddRun *r=mkdd_run_save(&cache,&key,stream,ram,spans,0x201);
    CHECK(r && r->palette==0x201 && r->first_vertex==0);
    CHECK(mkdd_run_find(&cache,&key,stream,ram)==r);
    for(int i=0;i<3;i++) {
        ram[spans[i].first]++;
        CHECK(!mkdd_run_find(&cache,&key,stream,ram));
        ram[spans[i].first]--;
    }
    ram[370]=2;
    CHECK(mkdd_run_find(&cache,&key,stream,ram)==r);
    stream[30]=1;
    CHECK(!mkdd_run_find(&cache,&key,stream,ram));
    const MkddRun *other=mkdd_run_save(&cache,&key,stream,ram,spans,1);
    CHECK(other && other->first_vertex==18 && mkdd_run_find(&cache,&key,stream,ram)==other);
    stream[30]=0;
    CHECK(mkdd_run_find(&cache,&key,stream,ram)==r);
    for(unsigned i=0;i<sizeof key;i++){
        ((unsigned char *)&key)[i]^=1;
        if(key.count==18 && key.stride==4)CHECK(!mkdd_run_find(&cache,&key,stream,ram));
        ((unsigned char *)&key)[i]^=1;
    }
    cache.vertices=MKDD_RUN_VERTICES-17;
    CHECK(!mkdd_run_save(&cache,&key,stream,ram,spans,1));
    cache.vertices=36;
    cache.bytes=MKDD_RUN_BYTES-1;
    CHECK(!mkdd_run_save(&cache,&key,stream,ram,spans,1));
    cache.bytes=0; cache.count=MKDD_RUN_LIMIT;
    CHECK(!mkdd_run_save(&cache,&key,stream,ram,spans,1));
    puts("PASS: stream collisions, matrix and vertex state, source invalidation, unrelated RAM writes and capacity limits");
}
