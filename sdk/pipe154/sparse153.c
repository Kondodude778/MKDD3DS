#include <3ds.h>
#include <citro3d.h>
#include <stdint.h>
extern void ddLegacyUniform153(GPU_SHADER_TYPE);
extern unsigned ddSparseGate153;
extern const unsigned char pf153[24] __asm__("C3Di_ShaderFVecData");
extern unsigned char seenF153[192] __asm__("C3Di_FVUnifEverDirty");
static inline unsigned w153(const unsigned char*p){unsigned w;__builtin_memcpy(&w,p,4);return w;}
_Static_assert(sizeof(C3D_FVUnif[0])==96*16 && sizeof(C3D_FVUnifDirty[0])==96&&sizeof(C3D_IVUnifDirty[0])==4&&sizeof(C3D_BoolUnifs[0])==2,"pinned SDK ABI");
static inline __attribute__((always_inline)) unsigned fv153(u32*q,unsigned at,unsigned first,unsigned rows){
 const u32*s=(const u32*)(C3D_FVUnif[0]+first);u32*d=q+at;volatile u32*off=&gpuCmdBufOffset;unsigned n=rows*4;
 d[0]=0x80000000u|first;d[1]=0x000f02c0u;__asm__ volatile("":::"memory");*off=at+2;
 d[2]=s[0];d[3]=0xf02c1u|((n-1u)<<20);
 if(rows==3){__asm__ volatile("vldmia %0,{s0-s10}\n vstmia %1,{s0-s10}"::"r"(s+1),"r"(d+4):"s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","memory");}
 else if(rows==2){__asm__ volatile("vldmia %0,{s0-s6}\n vstmia %1,{s0-s6}"::"r"(s+1),"r"(d+4):"s0","s1","s2","s3","s4","s5","s6","memory");}
 else {__asm__ volatile("vldmia %0,{s0-s2}\n vstmia %1,{s0-s2}"::"r"(s+1),"r"(d+4):"s0","s1","s2","memory");}
 __asm__ volatile("":::"memory");*off=at+n+3;*off=at+n+4;__asm__ volatile("":::"memory");d[n+3]=0;
 __asm__ volatile("":::"memory");unsigned char*z=(unsigned char*)C3D_FVUnifDirty[0]+first,*e=seenF153+first;
 __builtin_memset(z,0,rows);__asm__ volatile("":::"memory");__builtin_memset(e,1,rows);return at+n+4;
}
void __wrap_C3D_UpdateUniforms(GPU_SHADER_TYPE type){
 if(type!=GPU_VERTEX_SHADER || ddSparseGate153!=1u || ((const unsigned char*)C3D_BoolUnifsDirty)[0]!=1u || pf153[0] || w153((const unsigned char*)C3D_IVUnifDirty[0]))goto legacy;
 const unsigned char*d=(const unsigned char*)C3D_FVUnifDirty[0];unsigned n=w153(d+40),e=w153(d+72),f=w153(d+76);
 if(w153(d+8)!=0x01000000||w153(d+12)!=0x101||(n&&n!=0x01010100)||
    (e&&e!=0x01000000)||(f&~0x00010001u)||((f&1)!=(e>>24)))goto legacy;
 unsigned other=w153(d)|w153(d+4);
 #pragma GCC unroll 6
 for(unsigned i=16;i<40;i+=4)other|=w153(d+i);
 #pragma GCC unroll 7
 for(unsigned i=44;i<72;i+=4)other|=w153(d+i);
 #pragma GCC unroll 4
 for(unsigned i=80;i<96;i+=4)other|=w153(d+i);
 if(other)goto legacy;
 u32*q=gpuCmdBuf;unsigned at=gpuCmdBufOffset,cap=gpuCmdBufSize;uintptr_t base=(uintptr_t)q;
 unsigned lim=base-OS_FCRAM_VADDR<OS_FCRAM_SIZE?OS_FCRAM_VADDR+OS_FCRAM_SIZE:(base-OS_OLD_FCRAM_VADDR<OS_OLD_FCRAM_SIZE?OS_OLD_FCRAM_VADDR+OS_OLD_FCRAM_SIZE:0);
 if(!lim||(base&3u)||cap>(lim-base)/4||at>cap||cap-at<54)goto legacy;
 at=fv153(q,at,11,3);
 if(n)at=fv153(q,at,41,3);
 if(e)at=fv153(q,at,75,2);
 if(f&0x10000)at=fv153(q,at,78,1);
 q[at]=0x7fff0000u|C3D_BoolUnifs[0];q[at+1]=0xf02b0u;__asm__ volatile("":::"memory");gpuCmdBufOffset=at+2;__asm__ volatile("":::"memory");C3D_BoolUnifsDirty[0]=false;return;
legacy:ddLegacyUniform153(type);
}
