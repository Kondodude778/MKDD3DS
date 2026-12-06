#include "gcn_recomp_memory.h"
#include <stdlib.h>
extern void mkdd_guest_report_memory_fault(uint32_t,size_t,int) __attribute__((weak));
extern int mkdd_guest_handle_dsi(uint32_t,uint32_t) __attribute__((weak));
static mkdd_gcn_memory *bound_memory;
uint8_t *mkdd_recomp_mem1;
static MkddTranslateAddress translate_address;
void mkdd_recomp_bind_memory(mkdd_gcn_memory *memory, MkddTranslateAddress translate) {
    bound_memory = memory; translate_address = translate;
    mkdd_recomp_mem1 = memory ? memory->ram : NULL;
}
uint8_t *mkdd_recomp_host(uint32_t address, size_t size, int write) {
    uint8_t *p=NULL;
    for (unsigned attempt=0;attempt<16;attempt++) {
        p=mkdd_gcn_memory_resolve(bound_memory,address,size);
        if (p) return p;
        int status=0;uint32_t physical=0;
        if (address>=0x02000000u && address<0x80000000u && translate_address &&
            size<=0x1000u-(address&0xfffu)) {
            status=translate_address(address,write,&physical);
            if (status>0) {
                p=mkdd_gcn_memory_resolve(bound_memory,physical,size);
                if (p) return p;
            }
        }
        uint32_t dsisr=(status<0?0x08000000u:0x40000000u)|(write?0x02000000u:0);
        if (!mkdd_guest_handle_dsi || !mkdd_guest_handle_dsi(address,dsisr)) break;
    }
    if (!p) {
        if (mkdd_guest_report_memory_fault) mkdd_guest_report_memory_fault(address,size,write);
        abort();
    }
    return p;
}
