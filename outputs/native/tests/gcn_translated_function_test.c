#include "recomp.h"
#include "gcn_recomp_memory.h"
#include <assert.h>
#include <stdio.h>
uint8_t g_gp_buf[64]; uint32_t g_gp_len;
void gp_flush_line(void) { assert(0); }
uint8_t mmio_read8(uint32_t a) { (void)a; assert(0); return 0; }
void mmio_write8(uint32_t a, uint8_t v) { (void)a; (void)v; assert(0); }
void fn_80003140(CPU *cpu);
void fn_8000314C(CPU *cpu);
void fn_800032B0(CPU *cpu);
int main(void) {
    mkdd_gcn_memory memory; CPU cpu = {0};
    assert(mkdd_gcn_memory_init(&memory)); mkdd_recomp_bind_memory(&memory, NULL);
    cpu.r[13] = 0x80010000;
    fn_80003140(&cpu); fn_8000314C(&cpu);
    assert(cpu.r[3] == 1 && memory.ram[0x9fe8] == 1);
    fn_800032B0(&cpu);
    assert(cpu.r[1]==0x803ec138 && cpu.r[2]==0x803de3e0 && cpu.r[13]==0x803db240);
    assert(cpu.r[0]==0 && cpu.r[3]==0 && cpu.r[31]==0);
    mkdd_recomp_bind_memory(NULL, NULL); mkdd_gcn_memory_free(&memory);
    puts("Translated PAL initialization and memory functions passed on host"); return 0;
}
