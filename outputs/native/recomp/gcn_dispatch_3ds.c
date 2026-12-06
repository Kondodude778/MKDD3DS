#include "gcn_dispatch_3ds.h"
#include <stdlib.h>

uint32_t g_mkdd_last_guest_pc;

/* The generated table is not necessarily sorted. This builds a compact index
   once; dynamic modules and interrupt/context switching are not implemented. */
static const RecompFunc **index_table;
static int compare(const void *a,const void *b) {
    const RecompFunc *x=*(const RecompFunc *const *)a,*y=*(const RecompFunc *const *)b;
    return x->addr<y->addr?-1:x->addr>y->addr?1:0;
}
int mkdd_recomp_dispatch_init(void) {
    if (index_table) return 1;
    if (!g_recomp_func_count || g_recomp_func_count>100000) return 0;
    const RecompFunc **table=malloc((size_t)g_recomp_func_count*sizeof(*table));
    if (!table) return 0;
    for (uint32_t i=0;i<g_recomp_func_count;i++) table[i]=&g_recomp_funcs[i];
    qsort(table,g_recomp_func_count,sizeof(*table),compare);
    for (uint32_t i=1;i<g_recomp_func_count;i++) {
        if (table[i-1]->addr==table[i]->addr) { free(table);return 0; }
    }
    index_table=table;return 1;
}
void mkdd_recomp_dispatch_shutdown(void) { free(index_table);index_table=NULL; }
RecompFn mkdd_recomp_find(uint32_t address) {
    if ((address&3) || !mkdd_recomp_dispatch_init()) return NULL;
    uint32_t lo=0,hi=g_recomp_func_count;
    while (lo<hi) {
        uint32_t mid=lo+(hi-lo)/2;
        if (index_table[mid]->addr<address) lo=mid+1; else hi=mid;
    }
    return lo<g_recomp_func_count && index_table[lo]->addr==address ? index_table[lo]->fn : NULL;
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
