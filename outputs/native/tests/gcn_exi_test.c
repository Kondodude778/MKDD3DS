#include "gcn_exi_3ds.h"
#include <assert.h>
#include <stdio.h>
static void irq(void *p,int asserted) { *(int *)p=asserted; }
int main(void) {
    MkddExi e;mkdd_gcn_memory m;int pending=0;uint32_t v;
    assert(mkdd_gcn_memory_init(&m));mkdd_exi_init(&e,&m,irq,&pending);
    assert(mkdd_exi_read(&e,0,&v) && !(v&0x1000)); /* no emulated card */
    assert(mkdd_exi_write(&e,0,0x104)); /* IPL selected, completion IRQ enabled */
    assert(mkdd_exi_write(&e,16,0x20000100));assert(mkdd_exi_write(&e,12,0x35));
    assert(pending && mkdd_exi_read(&e,0,&v) && (v&8));
    assert(mkdd_exi_write(&e,0,0x10c));assert(!pending);
    assert(mkdd_exi_write(&e,12,0x31));assert(mkdd_exi_read(&e,16,&v));
    uint32_t expected=(uint32_t)e.sram[0]<<24|(uint32_t)e.sram[1]<<16|(uint32_t)e.sram[2]<<8|e.sram[3];assert(v==expected);
    assert(!mkdd_exi_read(&e,0x3c,&v));mkdd_gcn_memory_free(&m);
    puts("EXI IPL SRAM, absent card and interrupt test passed");return 0;
}
