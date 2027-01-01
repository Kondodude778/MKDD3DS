// Exact short-packet encoding, only within the active SDK's ordinary mapped linear command buffer.
// All unknown mapping/shape/capacity conditions and long/alignment-sensitive payloads use the unmodified linker target.
// No draw/state is removed, no GPU/stencil/FV/dirty fields are touched. Not a frame rate control.
#include <3ds.h>
#include <stdint.h>
extern void __real_GPUCMD_Add(u32,const u32*,u32);
#ifndef DD_CMD89_MORE
#define DD_CMD89_MORE 1
#endif
__attribute__((noinline,used)) static void ddShortMulti89(u32 header,const u32 *param,u32 length){
#if defined(__arm__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    if(DD_CMD89_MORE && length>=2 && length<=5){
        u32 *base=gpuCmdBuf;unsigned off=gpuCmdBufOffset,cap=gpuCmdBufSize;
        uintptr_t addr=(uintptr_t)base,q=(uintptr_t)param;
        // Valid Citro3D queues are wholly in old/new CPU linear FCRAM, disjoint from SDK scalars/metadata.
        unsigned lim=(addr-OS_FCRAM_VADDR < OS_FCRAM_SIZE)?OS_FCRAM_VADDR+OS_FCRAM_SIZE:
                     ((addr-OS_OLD_FCRAM_VADDR<OS_OLD_FCRAM_SIZE)?OS_OLD_FCRAM_VADDR+OS_OLD_FCRAM_SIZE:0);
        unsigned words=(length+2u)&~1u;
        if(lim&& !((addr|q)&3u) && cap<=(lim-addr)/4u && off<=cap && cap-off>=words){
            u32 *dst=base+off;
            // Reuse original longer/null/overlapping cases; never assume a writable source is immutable.
            uintptr_t begin=(uintptr_t)dst;
            // Multiword reads are only ordinary process/stack/static memory or linear FCRAM (not volatile device/shared apertures).
            uintptr_t srcLimit=q<OS_MAP_AREA_BEGIN?OS_MAP_AREA_BEGIN:
                (q-OS_FCRAM_VADDR<OS_FCRAM_SIZE?OS_FCRAM_VADDR+OS_FCRAM_SIZE:
                 (q-OS_OLD_FCRAM_VADDR<OS_OLD_FCRAM_SIZE?OS_OLD_FCRAM_VADDR+OS_OLD_FCRAM_SIZE:0));
            if(DD_CMD89_MORE && param && srcLimit && length*4u<=srcLimit-q && (q+length*4u<=begin || q>=begin+4u*words)){
                dst[0]=param[0];dst[1]=header|((length-1)<<20);dst[2]=param[1];
                if(length>2)dst[3]=param[2];
                if(length>3)dst[4]=param[3];
                if(length==5)dst[5]=param[4];
                // Like the stock encoder publish unpadded offset first; for even payload lengths then publish aligned offset and write its zero pad.
                __asm__ volatile("":::"memory");
                volatile u32 *published=&gpuCmdBufOffset;*published=off+length+1;
                if(!(length&1)){*published=off+words;__asm__ volatile("":::"memory");dst[length+1]=0;}
                return;
            }
        }
    }
#endif
    __real_GPUCMD_Add(header,param,length);
}

#if defined(__arm__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
__attribute__((naked,noinline)) void __wrap_GPUCMD_Add(u32 h,const u32*p,u32 n){__asm__ volatile(
 "cmp r2,#1\n"
 "bne ddShortMulti89\n"
 "ldr r3,=gpuCmdBuf\n"
 "ldr r3,[r3]\n"
 "cmp r3,#0\n"
 "beq __real_GPUCMD_Add\n"
 "push {r4,lr}\n"
 "ldr r4,=gpuCmdBufOffset\n"
 "ldr ip,=gpuCmdBufSize\n"
 "ldr r2,[r4]\n"
 "ldr ip,[ip]\n"
 "subs ip,ip,#2\n"
 "cmpcs ip,r2\n"
 "bcc 2f\n"
 "orr ip,r1,r3\n"
 "tst ip,#3\n"
 "bne 2f\n"
 "cmp r1,#0\n"
 "ldrne r1,[r1]\n"
 "str r1,[r3,r2,lsl #2]\n"
 // Preserve even the stock encoder's exact two offset reload points. Uses only public libctru globals.
 "ldr ip,[r4]\n"
 "add ip,ip,#1\n"
 "str r0,[r3,ip,lsl #2]\n"
 "ldr ip,[r4]\n"
 "add ip,ip,#2\n"
 "str ip,[r4]\n"
 "pop {r4,pc}\n"
 "2: mov r2,#1\n"
 "pop {r4,lr}\n"
 "b __real_GPUCMD_Add\n");}
#else
void __wrap_GPUCMD_Add(u32 h,const u32*p,u32 n){__real_GPUCMD_Add(h,p,n);}
#endif
