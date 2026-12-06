#include "gcn_mmio_3ds.h"
#include <assert.h>
#include <stdio.h>
uint32_t mmio_read32(uint32_t);uint16_t mmio_read16(uint32_t);
void mmio_write32(uint32_t,uint32_t);void mmio_write16(uint32_t,uint16_t);
uint32_t mkdd_di_read(const MkddDi *d,uint32_t r) { (void)d;(void)r;return 0; }
void mkdd_di_write(MkddDi *d,uint32_t r,uint32_t v) { (void)d;(void)r;(void)v; }
int mkdd_ai_read(const MkddAi *a,uint32_t r,uint32_t *v) { (void)a;(void)r;(void)v;return 0; }
int mkdd_ai_write(MkddAi *a,uint32_t r,uint32_t v) { (void)a;(void)r;(void)v;return 0; }
uint64_t mkdd_guest_clock_ticks(void) { return 0; }
uint16_t mkdd_vi_read16(MkddVi *v,uint32_t r,uint64_t n) { (void)v;(void)r;(void)n;return 0; }
void mkdd_vi_write16(MkddVi *v,uint32_t r,uint16_t n) { (void)v;(void)r;(void)n; }
int mkdd_gx_fifo_feed(MkddGxFifo *f,const uint8_t *p,size_t n) { (void)f;(void)p;(void)n;return 0; }
static int reset(void *opaque) { return mkdd_dsp_send_mail((MkddDsp *)opaque,0x8071feedu,0); }
int main(void) {
    MkddMmio m;mkdd_gcn_memory memory;MkddDsp dsp;assert(mkdd_gcn_memory_init(&memory));
    mkdd_dsp_init(&dsp,&memory,NULL,NULL);mkdd_dsp_set_mail_handler(&dsp,NULL,&dsp);
    mkdd_dsp_set_reset_handler(&dsp,reset);mkdd_mmio_bind(&m,NULL,NULL,NULL);m.dsp=&dsp;
    assert(mmio_read32(0xcc003024)==0);
    mmio_write16(0xcc00401c,0x1234);assert(mmio_read16(0xcc00401c)==0x1234);
    mmio_write32(0xcc0040fc,0xaabbccdd);assert(mmio_read16(0xcc0040fc)==0xaabb);
    assert(mmio_read16(0xcc0040fe)==0xccdd && mmio_read32(0xcc0040fc)==0xaabbccdd);
    /* Exercise the 32-bit DMA setup sequence from OS audio initialization. */
    mmio_write16(0xcc005012,0x43);mmio_write16(0xcc00500a,0x08ac);
    mmio_write16(0xcc00500a,mmio_read16(0xcc00500a)|1);
    assert(!(mmio_read16(0xcc00500a)&1));
    assert(mmio_read16(0xcc005004)==0x8071 && mmio_read16(0xcc005006)==0xfeed);
    memory.ram[0x1000000]=0x5a;
    mmio_write32(0xcc005020,0x01000000);mmio_write32(0xcc005024,0);
    mmio_write32(0xcc005028,32);assert(memory.aram[0]==0x5a);
    assert(mmio_read32(0xcc005020)==0x01000000 && (mmio_read16(0xcc00500a)&0x20));
    mmio_write16(0xcc00500a,mmio_read16(0xcc00500a));
    mmio_write32(0xcc005020,0x01000000);mmio_write32(0xcc005024,0);
    mmio_write32(0xcc005028,32);assert(mmio_read16(0xcc00500a)&0x20);
    mmio_write16(0xcc00500a,mmio_read16(0xcc00500a));
    mmio_write16(0xcc00500a,mmio_read16(0xcc00500a)&~0x800u);
    assert(!(mmio_read16(0xcc00500a)&0x400));
    assert(mmio_read16(0xcc005004)==0x8054 && mmio_read16(0xcc005006)==0x4348);
    mkdd_mmio_bind(NULL,NULL,NULL,NULL);mkdd_gcn_memory_free(&memory);
    puts("Memory-interface and 32-bit DSP DMA startup passed");return 0;
}
