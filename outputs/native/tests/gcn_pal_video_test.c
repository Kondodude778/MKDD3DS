#include "gcn_pal_video_3ds.h"
#include "gcn_dol_loader.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    mkdd_gcn_memory m;mkdd_dol_info info;assert(mkdd_gcn_memory_init(&m));
    FILE *f=fopen("outputs/sd-card/3ds/mkdd/assets/disc-original/sys/main.dol","rb");assert(f);
    assert(mkdd_gcn_load_dol(f,&m,&info));fclose(f);
    uint8_t *p=mkdd_gcn_memory_resolve(&m,0x803d334c,4);assert(p && p[0]==0x80 && p[1]==0x35 && p[2]==0x04 && p[3]==0xd8);
    assert(mkdd_gcn_pal_video_boot_compat(&m));assert(p[0]==0x80 && p[1]==0x35 && p[2]==0x04 && p[3]==0xd8);
    assert(!mkdd_gcn_pal_video_boot_compat(&m));mkdd_gcn_memory_free(&m);
    puts("PAL DOL default video mode compatibility passed");return 0;
}
