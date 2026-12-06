#include "recomp.h"
#include "gcn_recomp_memory.h"
#include <assert.h>
#include <stdio.h>
uint8_t g_gp_buf[64]; uint32_t g_gp_len;
void gp_flush_line(void) { assert(0); }
uint32_t mmio_read32(uint32_t a) { (void)a; return 0; }
uint16_t mmio_read16(uint32_t a) { (void)a; return 0; }
uint8_t mmio_read8(uint32_t a) { (void)a; return 0; }
void mmio_write32(uint32_t a, uint32_t v) { (void)a; (void)v; }
void mmio_write16(uint32_t a, uint16_t v) { (void)a; (void)v; }
void mmio_write8(uint32_t a, uint8_t v) { (void)a; (void)v; }
static int translate(uint32_t address, int write, uint32_t *physical) {
    (void)write; if (address != 0x2000100) return 0; *physical = 0x100; return 1;
}
int main(void) {
    mkdd_gcn_memory m; assert(mkdd_gcn_memory_init(&m)); mkdd_recomp_bind_memory(&m, translate);
    ST32(0x80000100, 0x12345678); assert(LD32(0xc0000100) == 0x12345678);
    assert(m.ram[0x100] == 0x12 && m.ram[0x103] == 0x78);
    ST16(0xe0000000, 0xabcd); assert(LD16(0xe0000000) == 0xabcd);
    assert(LD32(0x02000100) == 0x12345678);
    ST64(0x80000108, UINT64_C(0x0123456789abcdef)); assert(LD64(0x108) == UINT64_C(0x0123456789abcdef));
    mkdd_recomp_bind_memory(NULL, NULL); mkdd_gcn_memory_free(&m);
    puts("translated-code loads/stores, endian, aliases, cache and virtual mapping passed"); return 0;
}
