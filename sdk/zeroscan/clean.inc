// No uniform data or presumed hardware state is cached. Every accepted return
// is based on all SDK dirty bytes for the current shader, plus a one-shot
// barrier for pending shader constants (which are private SDK state).
#include <3ds.h>
#include <citro3d.h>
#include <string.h>
#include <stdint.h>
_Static_assert(sizeof(C3D_FVUnifDirty[0])==96&&sizeof(C3D_IVUnifDirty[0])==4,"unverified SDK ABI");
extern void __real_C3D_UpdateUniforms(GPU_SHADER_TYPE);
#if defined(DD_DOCUMENTED_UNIFORM_LAYOUT) && DD_DOCUMENTED_UNIFORM_LAYOUT==0x6201
// Symbol visibility only on a private copy of verified SDK uniforms.o.
// ABI: two 12-byte records; byte 0 is the real SDK shader-constant pending
// flag. Do not infer this value from public setters or a thread-local cache.
extern const volatile unsigned char ddSdkConstantRecords[24] __asm__("C3Di_ShaderFVecData");
#else
#error "Use a pinned layout certificate or keep the original SDK."
#endif
static inline int ddNoF(const bool*p){
 if((uintptr_t)p&3u)return 0; // never speculate on unaligned alternate layout
 unsigned acc=0;
#if defined(__arm__) && !defined(__thumb__)
 __asm__ volatile(
 " .rept 6\n ldmia %[p]!,{r4-r7}\n orr r4,r4,r5\n orr r6,r6,r7\n orr %[a],%[a],r4\n orr %[a],%[a],r6\n .endr\n"
 :[p]"+&r"(p),[a]"+&r"(acc)::"r4","r5","r6","r7","memory");
#else
 for(unsigned k=0;k<96;k+=4){unsigned w;__builtin_memcpy(&w,(const unsigned char*)p+k,4);acc|=w;}
#endif
 return !acc;
}
void __wrap_C3D_UpdateUniforms(GPU_SHADER_TYPE t){
 if((unsigned)t<2){
  if(!ddSdkConstantRecords[(unsigned)t*12]&&!C3D_BoolUnifsDirty[t]){
   unsigned i;__builtin_memcpy(&i,C3D_IVUnifDirty[t],4);
   if(!i&&ddNoF(C3D_FVUnifDirty[t]))return;
  }

 }
 __real_C3D_UpdateUniforms(t);
}
