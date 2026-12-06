#include "gcn_mmu_3ds.h"
#include <assert.h>
#include <stdio.h>
static void put(uint8_t *p, uint32_t v) { p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v; }
static uint32_t get(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
int main(void) {
    mkdd_gcn_memory memory; MkddMmu m; uint32_t phys=0;
    assert(mkdd_gcn_memory_init(&memory)); mkdd_mmu_init(&m,&memory);
    uint32_t ea=0x02001234, vsid=0x123, hash=vsid^((ea>>12)&0xffff);
    uint32_t primary=0x10000 | ((hash&0x3ff)<<6);
    mkdd_mmu_set_sdr1(&m,0x10000); mkdd_mmu_set_segment(&m,0,vsid);
    put(memory.ram+primary,0x80000000 | (vsid<<7) | ((ea>>22)&63));
    put(memory.ram+primary+4,0x4000 | 2);
    assert(mkdd_mmu_translate(&m,ea,0,&phys) && phys==0x4234);
    assert((get(memory.ram+primary+4)&0x180)==0x100);
    assert(mkdd_mmu_translate(&m,ea,1,&phys) && (get(memory.ram+primary+4)&0x180)==0x180);
    mkdd_mmu_set_segment(&m,0,vsid|0x40000000);
    put(memory.ram+primary+4,0x4000 | 3);
    assert(mkdd_mmu_translate(&m,ea,0,&phys) && !mkdd_mmu_translate(&m,ea,1,&phys));
    put(memory.ram+primary,0);
    uint32_t secondary=0x10000 | (((~hash)&0x3ff)<<6);
    put(memory.ram+secondary,0x80000000 | (vsid<<7) | 0x40 | ((ea>>22)&63));
    put(memory.ram+secondary+4,0x5000 | 2);
    assert(mkdd_mmu_translate(&m,ea,1,&phys) && phys==0x5234);
    mkdd_mmu_set_segment(&m,0,0x80000000 | vsid);
    assert(!mkdd_mmu_translate(&m,ea,0,&phys));
    mkdd_gcn_memory_free(&memory); puts("MMU primary, secondary, protection, reference and changed bits passed"); return 0;
}
