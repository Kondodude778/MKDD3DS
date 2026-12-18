#include "mkdd_math34.h"
static inline void load34(float *a,uint32_t addr) {
    const uint8_t *p=mkdd_recomp_mem1+(addr&0x3fffffffu);
    for(unsigned i=0;i<12;i++){
        uint32_t v; memcpy(&v,p+i*4,4); v=GCN_BSWAP32(v); memcpy(a+i,&v,4);
    }
}
static inline void store34(uint32_t addr,const float *a) {
    uint8_t *p=mkdd_recomp_mem1+(addr&0x3fffffffu);
    for(unsigned i=0;i<12;i++){
        uint32_t v; memcpy(&v,a+i,4); v=GCN_BSWAP32(v); memcpy(p+i*4,&v,4);
    }
}
static inline int matrix34_ram(uint32_t a) {
    return (a>>30)!=1 && !(a&3u) && (a&0x3fffffffu)<=MKDD_GCN_RAM_BYTES-48;
}
