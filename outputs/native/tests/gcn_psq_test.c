#include "recomp.h"
#include "gcn_recomp_memory.h"
#include <assert.h>
#include <stdio.h>
uint8_t g_gp_buf[64]; uint32_t g_gp_len;
void gp_flush_line(void) { assert(0); }
uint32_t mmio_read32(uint32_t a) { (void)a;assert(0);return 0; }
uint16_t mmio_read16(uint32_t a) { (void)a;assert(0);return 0; }
uint8_t mmio_read8(uint32_t a) { (void)a;assert(0);return 0; }
void mmio_write32(uint32_t a,uint32_t v) { (void)a;(void)v;assert(0); }
void mmio_write16(uint32_t a,uint16_t v) { (void)a;(void)v;assert(0); }
void mmio_write8(uint32_t a,uint8_t v) { (void)a;(void)v;assert(0); }
int main(void) {
    CPU c={0}; mkdd_gcn_memory mem;assert(mkdd_gcn_memory_init(&mem));mkdd_recomp_bind_memory(&mem,NULL);
    c.gqr[0]=(7u<<16)|(2u<<24)|7u|(2u<<8);
    c.f[2].d=-12.5;c.ps1[2]=9.25;
    psq_store_quantised(&c,0x80000100,2,0,0);
    assert(LD16(0x100)==(uint16_t)-50 && LD16(0x102)==37);
    psq_load_quantised(&c,0x80000100,3,0,0);
    assert(c.f[3].d==-12.5 && c.ps1[3]==9.25);
    psq_load_quantised(&c,0x80000100,3,1,0);assert(c.ps1[3]==1.0);
    c.gqr[1]=4;c.f[2].d=1000;c.ps1[2]=-2;
    psq_store_quantised(&c,0x80000200,2,0,1);assert(LD8(0x200)==255 && LD8(0x201)==0);
    mkdd_recomp_bind_memory(NULL,NULL);mkdd_gcn_memory_free(&mem);
    puts("PSQ paired loads, stores, scale and clamping passed");return 0;
}
