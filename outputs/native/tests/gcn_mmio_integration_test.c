#include "recomp.h"
#include "gcn_mmio_3ds.h"
#include "gcn_recomp_memory.h"
#include "gcn_dol_loader.h"
#include "gcn_runtime_3ds.h"
#include "gcn_guest_clock.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
FILE *mkdd_asset_open(const char *path) {
    char full[512];
    if (snprintf(full, sizeof(full), "outputs/sd-card/3ds/mkdd/assets/%s", path) >= (int)sizeof(full)) return NULL;
    return fopen(full, "rb");
}
static void irq(void *opaque, int asserted) { *(int *)opaque = asserted; }
int main(void) {
    MkddRuntime runtime, other; int pending = 0;
    assert(mkdd_runtime_init(&runtime, irq, &pending));
    assert(runtime.dol.sections_loaded == 11 && runtime.dol.entry != 0);
    assert(!memcmp(runtime.memory.ram,"GM4P01",6));
    assert(runtime.memory.ram[0xcc+3]==1); /* PAL video standard */
    uint8_t fst_sample[32], bi2_sample[32];
    assert(gcn_disc_read(runtime.disc,0x440,bi2_sample,sizeof(bi2_sample)));
    assert(!memcmp(runtime.memory.ram+0x17fe000,bi2_sample,sizeof(bi2_sample)));
    uint8_t boot_header[0x440]; assert(gcn_disc_read(runtime.disc,0,boot_header,sizeof(boot_header)));
    uint32_t fst_offset=(uint32_t)boot_header[0x424]<<24 | (uint32_t)boot_header[0x425]<<16 |
                        (uint32_t)boot_header[0x426]<<8 | boot_header[0x427];
    uint32_t fst_addr=(uint32_t)runtime.memory.ram[0x38]<<24 | (uint32_t)runtime.memory.ram[0x39]<<16 |
                      (uint32_t)runtime.memory.ram[0x3a]<<8 | runtime.memory.ram[0x3b];
    assert(gcn_disc_read(runtime.disc,fst_offset,fst_sample,sizeof(fst_sample)));
    assert(!memcmp(runtime.memory.ram+(fst_addr-0x80000000),fst_sample,sizeof(fst_sample)));
    assert(!mkdd_runtime_init(&other, NULL, NULL));
    ST32(0xcc003004,0x100);ST16(0xcc002030,0x1000);
    CPU video_cpu={0};g_vcount=405000;irq_poll(&video_cpu);
    assert(runtime.vi.retraces==1 && pending && (LD16(0xcc002030)&0x8000));
    ST16(0xcc002030,0x1000);assert(!pending);
    g_vcount=0;mkdd_guest_clock_reset(); /* Separate the following tests. */
    assert(mkdd_ai_dma_rate(&runtime.ai)==48000);
    ST32(0xcc006c00,0x40); assert(LD32(0xcc006c00)==0x40);
    assert(mkdd_ai_dma_rate(&runtime.ai)==32000);
    ST32(0xcc003004,0x20); ST32(0xcc006c0c,32000); ST32(0xcc006c00,0x45);
    assert(mkdd_ai_advance(&runtime.ai,40500000));
    assert(LD32(0xcc006c08)==32000 && pending);
    ST32(0xcc006c00,0x4d); assert(!pending);
    uint32_t ea=0x02001234, vsid=0x123, hash=vsid^((ea>>12)&0xffff);
    uint32_t pteg=0x10000 | ((hash&0x3ff)<<6);
    CPU cpu={0};
    mkdd_mmu_set_sdr1(&runtime.mmu,0x10000); hle_mtsr(&cpu,0,vsid);
    assert(hle_mfsr(&cpu,0)==vsid); hle_tlbie(&cpu,ea);
    ST32(0x80000000 | pteg,0x80000000 | (vsid<<7) | ((ea>>22)&63));
    ST32(0x80000000 | (pteg+4),0x4000 | 2);
    ST32(ea,0x1234abcd); assert(LD32(0x80004234)==0x1234abcd);
    const uint8_t gx_commands[32]={0x08,0x50,0x12,0x34,0x56,0x78,0x61,0x42,0xaa,0xbb,0xcc};
    for (unsigned i=0;i<sizeof(gx_commands);++i) ST8(0xcc008000,gx_commands[i]);
    assert(runtime.gx.cp[0x50]==0x12345678 && runtime.gx.bp[0x42]==0xaabbcc);
    const uint8_t short_cmd[]={0x08,0x51,0x89,0xab,0xcd,0xef};
    for (unsigned i=0;i<sizeof(short_cmd);i++) ST8(0xcc008000,short_cmd[i]);
    ST32(0xcc00300c,0x12345);ST32(0xcc003010,0x04000000);ST32(0xcc003014,0x34567);
    assert(runtime.gx.cp[0x51]==0x89abcdef && LD32(0xcc00300c)==0x12340);
    assert(LD32(0xcc003010)==0x04000000 && LD32(0xcc003014)==0x34560);
    ST32(0xcc003004, 4); ST32(0xcc006000, 8);
    ST32(0xcc006008, 0xa8400000); ST32(0xcc006014, 0x1000);
    ST32(0xcc006018, 32); ST32(0xcc00601c, 3);
    assert(LD32(0x80001000) == 0x474d3450); /* GM4P */
    assert(LD16(0xc0001004) == 0x3031); /* 01 */
    assert(pending && (LD32(0xcc003000) & 4));
    ST32(0xcc006000, 0x18); assert(!pending);
    for (unsigned i=0;i<32;++i) runtime.memory.ram[0x2000+i]=(uint8_t)(i+1);
    ST32(0xcc003004,0x40); ST16(0xcc00500a,0x40);
    ST16(0xcc005020,0); ST16(0xcc005022,0x2000);
    ST16(0xcc005024,0); ST16(0xcc005026,0x100);
    ST16(0xcc005028,0); ST16(0xcc00502a,32);
    assert(!memcmp(runtime.memory.ram+0x2000,runtime.memory.aram+0x100,32));
    assert(pending && (LD32(0xcc003000)&0x40));
    ST16(0xcc00500a,0x60); assert(!pending);
    memset(runtime.memory.ram+0x2000,0,32);
    ST16(0xcc005028,0x8000); ST16(0xcc00502a,32);
    assert(!memcmp(runtime.memory.ram+0x2000,runtime.memory.aram+0x100,32));
    ST16(0xcc00500a,0x60); assert(!pending);
    mkdd_runtime_destroy(&runtime);
    assert(mkdd_runtime_init(&runtime, irq, &pending)); mkdd_runtime_destroy(&runtime);
    puts("translated CPU access -> MMIO -> DI -> SD -> RAM and interrupt passed"); return 0;
}
