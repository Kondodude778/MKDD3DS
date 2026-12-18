#pragma once
/* ARM11 lowering for generated guest memory ops. The hot alias is always
   big-endian cached MEM1. Other aliases, MMIO, DSI and page translations
   still go through the original checked helpers. No guest addresses escape. */
#include "recomp.h"
#define ARM_INLINE static inline __attribute__((always_inline))
#define ARM_SLOW static __attribute__((noinline,cold,unused))
#define ARM_ACCESS(T,N,SWAP) \
ARM_SLOW uint32_t slow_load##N(uint32_t a) { return LD##N(a); } \
ARM_SLOW void slow_store##N(uint32_t a,uint32_t v) { ST##N(a,v); } \
ARM_INLINE uint32_t arm_ld##N(uint32_t a) { \
    uint32_t off=a-0x80000000u; \
    if (UNLIKELY(off>MKDD_GCN_RAM_BYTES-sizeof(T) || !mkdd_recomp_mem1))return slow_load##N(a); \
    T val;memcpy(&val,mkdd_recomp_mem1+off,sizeof val);return SWAP(val); \
} \
ARM_INLINE void arm_st##N(uint32_t a,uint32_t v) { \
    uint32_t off=a-0x80000000u; \
    if(UNLIKELY(off>MKDD_GCN_RAM_BYTES-sizeof(T) || !mkdd_recomp_mem1)){slow_store##N(a,v);return;} \
    T val=SWAP((T)v);memcpy(mkdd_recomp_mem1+off,&val,sizeof val); \
}
#define ARM_BYTE(x) (x)
ARM_ACCESS(uint32_t,32,GCN_BSWAP32)
ARM_ACCESS(uint16_t,16,GCN_BSWAP16)
ARM_ACCESS(uint8_t,8,ARM_BYTE)
ARM_INLINE double arm_ldf32(uint32_t a) {
    uint32_t bits=arm_ld32(a); float f; memcpy(&f,&bits,4);return f;
}
ARM_INLINE void arm_stf32(uint32_t a,double d) {
    float f=(float)d;uint32_t bits;memcpy(&bits,&f,4);arm_st32(a,bits);
}
ARM_INLINE void arm_pair_load(CPU *c,uint32_t a,int fr,int w,int gqr) {
    if(UNLIKELY(((c->gqr[gqr]>>16)&7)>=4)) {psq_load_quantised(c,a,fr,w,gqr);return;}
    c->f[fr].d=arm_ldf32(a);c->ps1[fr]=w?1.0:arm_ldf32(a+4);
}
ARM_INLINE void arm_pair_store(CPU *c,uint32_t a,int fr,int w,int gqr) {
    if(UNLIKELY((c->gqr[gqr]&7)>=4)) {psq_store_quantised(c,a,fr,w,gqr);return;}
    arm_stf32(a,c->f[fr].d);if(!w)arm_stf32(a+4,c->ps1[fr]);
}
#define LD32 arm_ld32
#define LD16 arm_ld16
#define LD8 arm_ld8
#define ST32 arm_st32
#define ST16 arm_st16
#define ST8 arm_st8
#define LDS16(a) ((uint32_t)(int32_t)(int16_t)arm_ld16(a))
#define LDF32 arm_ldf32
#define STF32 arm_stf32
#define psq_load arm_pair_load
#define psq_store arm_pair_store
/* Linked devkitARM fma emits vmla.f64. Inline that operation to avoid a
   call and reloading the whole emulated FP register set for each lane. */
ARM_INLINE double arm_madd(double x,double y,double z) {
    __asm__("vmla.f64 %P0, %P1, %P2" : "+w"(z) : "w"(x), "w"(y));
    return z;
}
#define fma arm_madd
/* Full-width saves, and PPC lmw/stmw. One range check for contiguous
   MEM1 blocks. MMIO, locked cache and invalid spans retain guest semantics. */
ARM_SLOW uint64_t arm_slow64_load(uint32_t a) {return LD64(a);}
ARM_SLOW void arm_slow64_store(uint32_t a,uint64_t v) {ST64(a,v);}
ARM_INLINE uint64_t arm_load_pair(uint32_t a) {
    unsigned off=a-0x80000000u;
    if(UNLIKELY(off>MKDD_GCN_RAM_BYTES-8 || !mkdd_recomp_mem1))return arm_slow64_load(a);
    uint64_t x; memcpy(&x,mkdd_recomp_mem1+off,8);return GCN_BSWAP64(x);
}
ARM_INLINE void arm_store_pair(uint32_t a,uint64_t v) {
    unsigned off=a-0x80000000u;
    if(UNLIKELY(off>MKDD_GCN_RAM_BYTES-8 || !mkdd_recomp_mem1)) {arm_slow64_store(a,v);return;}
    v=GCN_BSWAP64(v);memcpy(mkdd_recomp_mem1+off,&v,8);
}
#define LD64 arm_load_pair
#define ST64 arm_store_pair
ARM_SLOW void arm_slow_bank(CPU *c,uint32_t a,unsigned first,int write) {
    for (unsigned j=first;j<32;j++,a+=4) {
        if(write) ST32(a,c->r[j]);
        else c->r[j]=LD32(a);
    }
}
ARM_INLINE void arm_mem_bank(CPU *c,uint32_t a,unsigned first,int write) {
    unsigned off=a-0x80000000u;
    if(UNLIKELY(off>MKDD_GCN_RAM_BYTES-4*(32-first) || !mkdd_recomp_mem1)){
        arm_slow_bank(c,a,first,write);return;
    }
    uint8_t *ptr=mkdd_recomp_mem1+off;
    for(unsigned j=first;j<32;j++,ptr+=4){
        uint32_t word;
        if(write){word=GCN_BSWAP32(c->r[j]);memcpy(ptr,&word,4);}
        else {memcpy(&word,ptr,4);c->r[j]=GCN_BSWAP32(word);}
    }
}
