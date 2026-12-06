#include "recomp.h"
#include <assert.h>
#include <stdio.h>
int mkdd_recomp_dispatch_init(void);
void mkdd_recomp_dispatch_shutdown(void);
RecompFn mkdd_recomp_find(uint32_t address);
static void one(CPU *c) { c->r[3]=1; }
static void two(CPU *c) { c->r[3]=2; }
static void three(CPU *c) { c->r[3]=3; }
const RecompFunc g_recomp_funcs[]={ {0x80003008,three,"three"}, {0x80003000,one,"one"}, {0x80003004,two,"two"} };
const uint32_t g_recomp_func_count=3;
int main(void) {
    CPU c={0};assert(mkdd_recomp_dispatch_init());
    call_indirect(&c,0x80003004);assert(c.r[3]==2);
    call_indirect(&c,0x80003000);assert(c.r[3]==1);
    call_indirect(&c,0x80003008);assert(c.r[3]==3);
    assert(!mkdd_recomp_find(0x80003003) && !mkdd_recomp_find(0x8000300c));
    mkdd_recomp_dispatch_shutdown();puts("Unsorted indirect function dispatch passed");
}
