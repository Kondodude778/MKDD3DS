#include "gcn_context_3ds.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void put64(uint8_t *p,uint64_t v) { for (int i=7;i>=0;i--) { p[i]=(uint8_t)v;v>>=8; } }
int main(void) {
    mkdd_gcn_memory m;CPU a={0},b={0};assert(mkdd_gcn_memory_init(&m));
    uint32_t addr=0x80010000;uint8_t *p=m.ram+0x10000;
    for (int i=0;i<32;i++) { a.r[i]=0x100+i;put64(p+0x90+8*i,UINT64_C(0x3ff0000000000000));put64(p+0x1c8+8*i,UINT64_C(0x4000000000000000)); }
    for (int i=0;i<8;i++) { a.cr[i]=i;a.gqr[i]=i+42; }
    a.lr=0x81234560;a.ctr=42;a.xer_so=1;a.xer_ca=1;a.msr=0x8232;
    assert(mkdd_context_save_exception(&m,addr,&a,0x80001234));
    assert(p[0x1a3]&2);b.fprf_pending=1;
    assert(mkdd_context_restore(&m,addr,&b));assert(!(p[0x1a3]&2));
    assert(b.r[31]==a.r[31] && b.lr==a.lr && b.ctr==42 && b.cr[7]==7 && b.gqr[7]==49);
    assert(b.xer_so==1 && b.xer_ov==0 && b.xer_ca==1 && b.msr==a.msr);
    assert(b.f[31].d==1.0 && b.ps1[31]==2.0 && !b.fprf_pending);
    assert(!mkdd_context_restore(&m,0x817ffff0,&b));
    assert(!mkdd_context_save_exception(&m,addr+1,&a,0));
    mkdd_gcn_memory_free(&m);puts("Guest context serialization, restoration and bounds passed");return 0;
}
