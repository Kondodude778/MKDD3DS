#include "gcn_dol_loader.h"
#include <limits.h>
#include <string.h>

enum { DOL_HEADER_BYTES=0x100,DOL_SECTIONS=18,DOL_TEXT_SECTIONS=7 };
typedef struct { uint32_t file_offset,address,size;uint8_t *destination; } section;
static uint32_t be32(const uint8_t *p) {
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];
}

bool mkdd_gcn_load_dol(FILE *file,mkdd_gcn_memory *memory,mkdd_dol_info *info) {
    if (!file || !memory || !info) return false;
    uint8_t header[DOL_HEADER_BYTES];section sections[DOL_SECTIONS]={{0}};
    if (fseek(file,0,SEEK_END)!=0) return false;
    long length=ftell(file);
    if (length<DOL_HEADER_BYTES || fseek(file,0,SEEK_SET)!=0 ||
        fread(header,1,sizeof(header),file)!=sizeof(header)) return false;
    uint32_t bss_address=be32(header+0xd8),bss_size=be32(header+0xdc),entry=be32(header+0xe0);
    uint8_t *bss=NULL;
    if (bss_size && !(bss=mkdd_gcn_memory_resolve(memory,bss_address,bss_size))) return false;
    bool entry_in_text=false;uint32_t count=0;
    for (unsigned i=0;i<DOL_SECTIONS;i++) {
        section *s=&sections[i];
        s->file_offset=be32(header+i*4);s->address=be32(header+0x48+i*4);s->size=be32(header+0x90+i*4);
        if (!s->size) continue;
        if (s->file_offset<DOL_HEADER_BYTES || s->file_offset>(uint32_t)length ||
            s->size>(uint32_t)length-s->file_offset || s->file_offset>LONG_MAX ||
            !(s->destination=mkdd_gcn_memory_resolve(memory,s->address,s->size))) return false;
        /* Sections should not overwrite each other, including through aliases. */
        for (unsigned j=0;j<i;j++) if (sections[j].size) {
            uintptr_t a=(uintptr_t)s->destination,b=(uintptr_t)sections[j].destination;
            if ((a<=b && b-a<s->size) || (b<a && a-b<sections[j].size)) return false;
        }
        if (i<DOL_TEXT_SECTIONS && entry>=s->address && entry-s->address<s->size) entry_in_text=true;
        count++;
    }
    if (!entry_in_text) return false;
    /* PAL DOL BSS overlaps small initialized data sections. Clear it first,
     * then copy the sections so initialized bytes are retained. */
    if (bss) memset(bss,0,bss_size);
    for (unsigned i=0;i<DOL_SECTIONS;i++) if (sections[i].size) {
        if (fseek(file,(long)sections[i].file_offset,SEEK_SET)!=0 ||
            fread(sections[i].destination,1,sections[i].size,file)!=sections[i].size) return false;
    }
    *info=(mkdd_dol_info){entry,bss_address,bss_size,count};return true;
}
