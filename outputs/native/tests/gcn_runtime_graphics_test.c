#include "gcn_runtime_graphics_3ds.h"
#include "gcn_pica_frames.h"
#include <assert.h>
#include <stdio.h>

static unsigned created,destroyed,begun,ended;
MkddPicaFrames *mkdd_pica_frames_create(size_t capacity) {
    if (!capacity) return NULL; created++;return (MkddPicaFrames *)(uintptr_t)1;
}
bool mkdd_pica_frame_begin(MkddPicaFrames *r,uint32_t clear) { assert(r && (clear==42 || clear==0));begun++;return true; }
void mkdd_pica_frame_end(MkddPicaFrames *r) { assert(r);ended++; }
void mkdd_pica_frames_destroy(MkddPicaFrames *r) { assert(r);destroyed++; }
bool mkdd_pica_draw_clip(MkddPicaFrames *r,uint8_t p,const MkddClipVertex *v,size_t n,const float c[4]) {
    (void)r;(void)p;(void)v;(void)n;(void)c;return true;
}
bool mkdd_pica_draw_textured(MkddPicaFrames *r,uint8_t p,const MkddClipVertex *v,size_t n,const uint8_t *data,unsigned w,unsigned h) {
    (void)r;(void)p;(void)v;(void)n;(void)data;(void)w;(void)h;return true;
}
int main(void) {
    MkddRuntime r={0};assert(!mkdd_runtime_graphics_attach(&r,16));r.initialized=true;
    assert(!mkdd_runtime_graphics_attach(&r,0));assert(mkdd_runtime_graphics_attach(&r,16));
    assert(!mkdd_runtime_graphics_attach(&r,16));assert(mkdd_runtime_graphics_begin(&r,42));
    assert(!mkdd_runtime_graphics_begin(&r,42));r.gx.vertices_remaining=1;
    assert(!mkdd_runtime_graphics_present(&r));r.gx.vertices_remaining=0;
    const uint8_t copy[]={0x61,0x52,0x00,0x40,0x00};
    assert(mkdd_gx_fifo_feed(&r.gx,copy,sizeof copy));assert(begun==2 && ended==1);
    assert(mkdd_runtime_graphics_present(&r));assert(!mkdd_runtime_graphics_present(&r));
    r.guest_state=1;assert(!mkdd_runtime_graphics_detach(&r));r.guest_state=0;
    assert(mkdd_runtime_graphics_detach(&r));assert(!r.graphics && !r.gx.draw.begin);
    assert(created==1 && destroyed==1 && begun==2 && ended==2);
    puts("Runtime graphics lifecycle passed");return 0;
}
