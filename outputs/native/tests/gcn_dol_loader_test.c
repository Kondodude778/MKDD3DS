#include "gcn_dol_loader.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
int main(void) {
    const char *path="outputs/sd-card/3ds/mkdd/assets/disc-original/sys/main.dol";
    FILE *f=fopen(path,"rb");assert(f);
    mkdd_gcn_memory memory={0};assert(mkdd_gcn_memory_init(&memory));
    mkdd_dol_info info={0};assert(mkdd_gcn_load_dol(f,&memory,&info));
    assert(info.entry==0x80003154u && info.sections_loaded==11);
    uint8_t header[0x100];rewind(f);assert(fread(header,1,sizeof(header),f)==sizeof(header));
    for (unsigned i=0;i<18;i++) {
        uint32_t offset=be32(header+i*4),address=be32(header+0x48+i*4),size=be32(header+0x90+i*4);
        if (!size) continue;
        uint8_t *expected=malloc(size);assert(expected && fseek(f,(long)offset,SEEK_SET)==0);
        assert(fread(expected,1,size,f)==size);
        uint8_t *actual=mkdd_gcn_memory_resolve(&memory,address,size);
        assert(actual && !memcmp(actual,expected,size));free(expected);
    }
    /* BSS is initially zero; its overlapping initialized sections survived. */
    uint8_t *bss=mkdd_gcn_memory_resolve(&memory,info.bss_address,32);
    assert(bss);for (unsigned i=0;i<32;i++) assert(bss[i]==0);
    fclose(f);
    FILE *bad=tmpfile();assert(bad);assert(fwrite(header,1,40,bad)==40);rewind(bad);
    assert(!mkdd_gcn_load_dol(bad,&memory,&info));fclose(bad);
    f=fopen(path,"rb");assert(f && fseek(f,0,SEEK_END)==0);long length=ftell(f);assert(length>0);rewind(f);
    uint8_t *file_data=malloc((size_t)length);assert(file_data && fread(file_data,1,(size_t)length,f)==(size_t)length);fclose(f);
    uint8_t *entry=mkdd_gcn_memory_resolve(&memory,0x80003100,1);assert(entry);uint8_t before=*entry;
    /* Point the first section into MMIO. Validation must fail before mutation. */
    file_data[0x48]=0xcc;file_data[0x49]=0x00;file_data[0x4a]=0x80;file_data[0x4b]=0x00;
    bad=tmpfile();assert(bad && fwrite(file_data,1,(size_t)length,bad)==(size_t)length);rewind(bad);
    assert(!mkdd_gcn_load_dol(bad,&memory,&info) && *entry==before);fclose(bad);free(file_data);
    mkdd_gcn_memory_free(&memory);
    puts("PAL DOL: all 11 sections match, BSS is zero; truncated and MMIO sections reject");return 0;
}
