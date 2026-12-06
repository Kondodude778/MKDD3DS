#include "gcn_context_3ds.h"
#include <string.h>
enum { CR=0x80, LR=0x84, CTR=0x88, XER=0x8c, CTX_FPR=0x90, FPSCR=0x194,
       SRR0=0x198, SRR1=0x19c, STATE=0x1a2, GQR=0x1a4, PSF=0x1c8, CONTEXT_SIZE=0x2c8 };
static uint32_t read32(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
static void write32(uint8_t *p,uint32_t v) { p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v; }
static uint64_t read64(const uint8_t *p) { return (uint64_t)read32(p)<<32|read32(p+4); }
bool mkdd_context_save_exception(mkdd_gcn_memory *m,uint32_t a,const CPU *c,uint32_t srr0) {
    uint8_t *p=mkdd_gcn_memory_resolve(m,a,CONTEXT_SIZE);
    if (!p || !c || (a&3)) return false;
    for (int i=0;i<32;i++) write32(p+4*i,c->r[i]);
    uint32_t cr=0;for (int i=0;i<8;i++) cr|=(uint32_t)(c->cr[i]&15)<<(28-4*i);
    write32(p+CR,cr);write32(p+LR,c->lr);write32(p+CTR,c->ctr);
    write32(p+XER,(uint32_t)c->xer_so<<31|(uint32_t)c->xer_ov<<30|(uint32_t)c->xer_ca<<29);
    write32(p+SRR0,srr0);write32(p+SRR1,c->msr);
    for (int i=0;i<8;i++) write32(p+GQR+4*i,c->gqr[i]);
    p[STATE+1]|=2;return true;
}
bool mkdd_context_restore(mkdd_gcn_memory *m,uint32_t a,CPU *c) {
    uint8_t *p=mkdd_gcn_memory_resolve(m,a,CONTEXT_SIZE);
    if (!p || !c || (a&3)) return false;
    for (int i=0;i<32;i++) c->r[i]=read32(p+4*i);
    uint32_t cr=read32(p+CR);for (int i=0;i<8;i++) c->cr[i]=(cr>>(28-4*i))&15;
    c->lr=read32(p+LR);c->ctr=read32(p+CTR);
    uint32_t xer=read32(p+XER);c->xer_so=xer>>31;c->xer_ov=(xer>>30)&1;c->xer_ca=(xer>>29)&1;
    for (int i=0;i<32;i++) { c->f[i].u=read64(p+CTX_FPR+8*i);uint64_t bits=read64(p+PSF+8*i);memcpy(&c->ps1[i],&bits,8); }
    c->fpscr=read32(p+FPSCR);c->fprf_pending=0;c->msr=read32(p+SRR1);
    for (int i=0;i<8;i++) c->gqr[i]=read32(p+GQR+4*i);
    p[STATE+1]&=(uint8_t)~2u;return true;
}
