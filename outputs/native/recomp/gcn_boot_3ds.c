#include "gcn_boot_3ds.h"
#include <stdint.h>
#include <string.h>
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0]<<24 | (uint32_t)p[1]<<16 | (uint32_t)p[2]<<8 | p[3]; }
static void store(uint8_t *p, uint32_t v) { p[0]=v>>24; p[1]=v>>16; p[2]=v>>8; p[3]=v; }
bool mkdd_gcn_prepare_boot(GcnDisc *disc, mkdd_gcn_memory *m) {
    uint8_t header[0x440];
    if (!disc || !m || !m->ram || !gcn_disc_read(disc,0,header,sizeof(header)) || memcmp(header,"GM4P01",6)) return false;
    uint32_t fst_offset=be32(header+0x424), fst_size=be32(header+0x428), fst_max=be32(header+0x42c);
    const uint32_t bi2_addr=0x817fe000u;
    if (!fst_size || fst_size>fst_max || fst_max>0x1000000u) return false;
    uint32_t fst_addr=(bi2_addr-fst_max)&~31u;
    uint8_t *bi2=mkdd_gcn_memory_resolve(m,bi2_addr,0x2000);
    uint8_t *fst=mkdd_gcn_memory_resolve(m,fst_addr,fst_size);
    if (!bi2 || !fst || fst_addr<0x80004000u ||
        !gcn_disc_read(disc,0x440,bi2,0x2000) || !gcn_disc_read(disc,fst_offset,fst,fst_size)) return false;
    memcpy(m->ram,header,0x20);
    store(m->ram+0x1c,0xc2339f3d); store(m->ram+0x20,0x0d15ea5e);
    store(m->ram+0x24,1); store(m->ram+0x28,MKDD_GCN_RAM_BYTES);
    /* The 3DS virtual boot environment is deliberately NTSC.  The translated
       SDK reads this word during VIConfigure; pairing it with the DOL's
       default NTSC render mode avoids the PAL/NTSC mode-change panic. */
    store(m->ram+0x2c,0x10000006); store(m->ram+0xcc,0); /* NTSC */
    store(m->ram+0xd0,MKDD_GCN_ARAM_BYTES); store(m->ram+0xf0,MKDD_GCN_RAM_BYTES);
    store(m->ram+0xf4,bi2_addr); store(m->ram+0xf8,162000000); store(m->ram+0xfc,486000000);
    store(m->ram+0x300,0x4c000064); store(m->ram+0x800,0x4c000064); store(m->ram+0xc00,0x4c000064);
    store(m->ram+0x34,fst_addr); store(m->ram+0x38,fst_addr); store(m->ram+0x3c,fst_max);
    return true;
}
