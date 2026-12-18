#include "gcn_dispatch_3ds.h"
#include <stdlib.h>

uint32_t g_mkdd_last_guest_pc;

/* Construct once on the startup thread before publishing workers.
   1-based indices reserve zero for empty buckets. */
enum { DISPATCH_SIZE=32768 };
static uint16_t slots[DISPATCH_SIZE];
static int ready;
#include <string.h>
static inline unsigned bucket(uint32_t addr,unsigned mask) {
    uint32_t x=(addr>>2)*2654435769u;
    return (x^(x>>16))&mask;
}
int mkdd_recomp_dispatch_init(void) {
    if (__atomic_load_n(&ready,__ATOMIC_ACQUIRE)) return 1;
    if (!g_recomp_func_count || g_recomp_func_count>DISPATCH_SIZE*3/4) return 0;
    memset(slots,0,sizeof slots);
    for (unsigned i=0;i<g_recomp_func_count;i++) {
        uint32_t addr=g_recomp_funcs[i].addr;
        unsigned k=bucket(addr,DISPATCH_SIZE-1);
        while(slots[k]) {
            if(g_recomp_funcs[slots[k]-1].addr==addr)return 0;
            k=(k+1)&(DISPATCH_SIZE-1);
        }
        slots[k]=(uint16_t)(i+1);
    }
    __atomic_store_n(&ready,1,__ATOMIC_RELEASE);
    return 1;
}
void mkdd_recomp_dispatch_shutdown(void) {
    __atomic_store_n(&ready,0,__ATOMIC_RELEASE);
}
RecompFn mkdd_recomp_find(uint32_t address) {
    if(address&3)return NULL;
    if(!__atomic_load_n(&ready,__ATOMIC_ACQUIRE) && !mkdd_recomp_dispatch_init())return NULL;
    unsigned k=bucket(address,DISPATCH_SIZE-1);
    while(slots[k]) {
        const RecompFunc *f=&g_recomp_funcs[slots[k]-1];
        if(f->addr==address)return f->fn;
        k=(k+1)&(DISPATCH_SIZE-1);
    }
    return NULL;
}
void call_indirect(CPU *cpu,uint32_t address) {
    RecompFn fn=mkdd_recomp_find(address);
    if (!fn) abort();
    /* The main thread writes this into boot.log after startup. Keep the most
       recently entered guest function so hardware failures can be tied back
       to the recompiled GameCube code instead of only a native return PC. */
    __atomic_store_n(&g_mkdd_last_guest_pc,address,__ATOMIC_RELAXED);
    fn(cpu);
}
