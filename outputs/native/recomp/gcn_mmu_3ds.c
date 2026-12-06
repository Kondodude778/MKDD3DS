#include "gcn_mmu_3ds.h"
#include <string.h>

static uint32_t read_be32(const uint8_t *p) {
    return (uint32_t)p[0]<<24 | (uint32_t)p[1]<<16 | (uint32_t)p[2]<<8 | p[3];
}
static void write_be32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)(v>>24); p[1]=(uint8_t)(v>>16); p[2]=(uint8_t)(v>>8); p[3]=(uint8_t)v;
}
void mkdd_mmu_init(MkddMmu *m, mkdd_gcn_memory *memory) { memset(m, 0, sizeof(*m)); m->memory=memory; }
void mkdd_mmu_set_sdr1(MkddMmu *m, uint32_t value) { m->sdr1=value; }
void mkdd_mmu_set_segment(MkddMmu *m, unsigned segment, uint32_t value) { if (segment<16) m->segment[segment]=value; }
int mkdd_mmu_translate(MkddMmu *m, uint32_t ea, int write, uint32_t *physical) {
    if (!m || !m->memory || !physical || !m->sdr1) return 0;
    uint32_t sr=m->segment[ea>>28];
    if (sr & 0x80000000u) return 0;
    uint32_t vsid=sr & 0xffffffu, api=(ea>>22)&63, index=(ea>>12)&0xffff;
    uint32_t hash=(vsid & 0x7ffffu)^index, origin=m->sdr1 & 0xffff0000u, mask=m->sdr1 & 0x1ffu;
    for (unsigned secondary=0; secondary<2; ++secondary) {
        uint32_t h=secondary ? ~hash : hash;
        uint32_t pteg=origin | (((h>>10)&mask)<<16) | ((h&0x3ff)<<6);
        uint8_t *entries=mkdd_gcn_memory_resolve(m->memory,pteg,64);
        if (!entries) return 0;
        for (unsigned i=0;i<8;++i) {
            uint8_t *pte=entries+i*8;
            uint32_t w0=read_be32(pte),w1=read_be32(pte+4);
            if (!(w0&0x80000000u) || ((w0>>7)&0xffffffu)!=vsid || ((w0>>6)&1)!=secondary || (w0&63)!=api) continue;
            unsigned pp=w1&3, key=(sr>>30)&1;
            if (write ? (key ? pp!=2 : pp==3) : (key && pp==0)) return -1;
            uint32_t base=w1&0xfffff000u;
            if (!mkdd_gcn_memory_resolve(m->memory,base,0x1000)) return 0;
            write_be32(pte+4,w1|0x100u|(write?0x80u:0));
            *physical=base | (ea&0xfffu); return 1;
        }
    }
    return 0;
}
