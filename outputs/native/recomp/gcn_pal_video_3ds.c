#include "gcn_pal_video_3ds.h"
#include <stdint.h>
static uint32_t load(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
static void store(uint8_t *p,uint32_t v) { p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v; }
bool mkdd_gcn_pal_video_boot_compat(mkdd_gcn_memory *memory) {
    /* The virtual boot ROM reports NTSC.  Keep the release DOL's native
       NTSC setup object intact: VIConfigure requires both values to agree. */
    uint8_t *setting=mkdd_gcn_memory_resolve(memory,0x803d334c,4);
    if (!setting || load(setting)!=0x803504d8u) return false;
    return true;
}
