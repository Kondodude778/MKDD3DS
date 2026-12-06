#include "recomp.h"
#include "gcn_recomp_memory.h"
#include "gcn_mmu_3ds.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
uint8_t g_gp_buf[64];uint32_t g_gp_len;
void call_indirect(CPU *c,uint32_t a) { c->r[3]=a; }
void mkdd_cpu_reset(void);
int main(void) {
    CPU a={0},b={0};mkdd_gcn_memory memory;MkddMmu mmu;
    assert(mkdd_gcn_memory_init(&memory));mkdd_recomp_bind_memory(&memory,NULL);
    mkdd_mmu_init(&mmu,&memory);mkdd_mmu_bind_hooks(&mmu);mkdd_cpu_reset();
    hle_mtspr(&a,25,0x10000);assert(mmu.sdr1==0x10000 && hle_mfspr(&b,25)==0x10000);
    hle_mtspr(&a,272,42);assert(hle_mfspr(&a,272)==42 && hle_mfspr(&b,272)==0);
    hle_mtspr(&a,920,0x1f000000);assert(hle_mfspr(&b,920)==0x10000000);
    g_gp_len=7;hle_mtspr(&a,921,0x1000);assert(g_gp_len==0);
    for (int i=0;i<128;i++) memory.ram[0x200+i]=(uint8_t)i;
    hle_mtspr(&a,922,0x80000201);hle_mtspr(&a,923,0xe0000012);
    assert(!memcmp(memory.ram+0x200,memory.locked_cache,128));
    memset(memory.ram+0x200,0,128);
    hle_mtspr(&a,923,0xe0000002);
    assert(!memcmp(memory.ram+0x200,memory.locked_cache,128));
    assert(!(hle_mfspr(&a,923)&2));
    memset(memory.ram+0x100,0xff,32);hle_dcbz(&a,0x80000113);
    for (int i=0;i<32;i++) assert(memory.ram[0x100+i]==0);
    hle_mtmsr(&a,123);hle_set_fpscr(&a,456);assert(a.msr==123 && a.fpscr==456);
    a.spr[26]=0x1234;a.spr[27]=0x55;hle_rfi(&a,0);assert(a.msr==0x55 && a.r[3]==0x80001234);
    mkdd_mmu_bind_hooks(NULL);mkdd_recomp_bind_memory(NULL,NULL);mkdd_gcn_memory_free(&memory);
    puts("CPU state helpers, SDR1, cache zero and exception return passed");return 0;
}
