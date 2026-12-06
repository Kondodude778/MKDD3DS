#include "gcn_runtime_boot_services.h"
#include <assert.h>
#include <stdio.h>
static int fail,stops,detaches,destroys;
void mkdd_boot_log(const char *message) { (void)message; }
void mkdd_runtime_input_start(void) {}
void mkdd_runtime_input_stop(void) {}
bool mkdd_runtime_init(MkddRuntime *r,void (*irq)(void *,int),void *p) { (void)irq;(void)p;r->initialized=true;return true; }
void mkdd_runtime_destroy(MkddRuntime *r) { destroys++;r->initialized=false; }
bool mkdd_runtime_graphics_attach(MkddRuntime *r,size_t n) { (void)r;(void)n;return fail!=1; }
bool mkdd_runtime_graphics_begin(MkddRuntime *r,uint32_t c) { (void)r;(void)c;return fail!=2; }
bool mkdd_runtime_graphics_detach(MkddRuntime *r) { (void)r;detaches++;return true; }
bool mkdd_runtime_audio_start(MkddRuntime *r,uint32_t h,unsigned rate) { (void)r;(void)h;(void)rate;return fail!=3; }
void mkdd_runtime_audio_stop(MkddRuntime *r) { (void)r;stops++; }
bool mkdd_runtime_start_guest(MkddRuntime *r,size_t n,int p) { (void)n;(void)p;if (fail==4) return false;r->guest_state=1;return true; }
bool mkdd_runtime_finish_guest(MkddRuntime *r,uint64_t t) { (void)t;if (fail==5) return false;r->guest_state=0;return true; }
int main(void) {
    MkddRuntime r={0};fail=3;assert(!mkdd_runtime_boot_services(&r,10,10,0));assert(detaches==1 && destroys==1 && stops==0);
    fail=4;assert(!mkdd_runtime_boot_services(&r,10,10,0));assert(detaches==2 && destroys==2 && stops==1);
    fail=0;assert(mkdd_runtime_boot_services(&r,10,10,0));fail=5;
    assert(!mkdd_runtime_shutdown_services(&r,0));assert(r.initialized && r.guest_state);
    fail=0;assert(mkdd_runtime_shutdown_services(&r,0));assert(!r.initialized && stops==2 && detaches==3 && destroys==3);
    puts("Experimental boot-service ordering and rollback passed");return 0;
}
