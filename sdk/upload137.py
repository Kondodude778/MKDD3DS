"""A137. Private link specialization after sdk_scan_stage.prepare. No change to installed SDK files."""
from pathlib import Path
import os,subprocess as sp,hashlib,tempfile,json
def install(stage):return []
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
pins={'guard.o':'e88ced3cd5c26842be397b934809d65893ebd94f5cff8b5827cfefffd70f71bc',
      'uniforms-scan97.o':'63cb9e37fd172ef9eb5a589ab7fed772deb28bf9082b6f8685ff8622580d1449',
      'cmd-fast89.o':'bfcd5a555c4bbf64f22c6bb7d8de0ed0d60741db60f83a3394917fc57df2b025'}
libs={'lib/libctru.a':'5e72cd24512b57908545e928cf0a1c1affbb8535f97773d7007be8f10f0e02bc',
      'lib/libcitro3d.a':'3f34eff859c1f1e60ebe597b6df9cf5e5e74563d9e64ca01a7b3292fde63016a',
      'include/3ds/gpu/gpu.h':'b757e4d1f71f36ec1878f5b559dd13b321782793d515dc333abc3912bcbfa7c6',
      'include/3ds/os.h':'4c73326e94120e21a6376991f4a5ac4ea7cd547f09c1002586e8828da4b50244'}
def prepare(out,sdk):
 orig=list(sdk);args=orig.copy();out=Path(out)
 try:
  t=Path(os.environ['DEVKITPRO'])/'libctru'
  if any(sha(t/k)!=v for k,v in libs.items()):raise ValueError('SDK headers or libraries')
  if sp.check_output(['arm-none-eabi-gcc','-dumpfullversion'],text=True).strip()!='15.2.0':raise ValueError('toolchain')
  for key in ('GPUCMD_Add','C3D_UpdateUniforms'):
   if args.count('-Wl,--wrap='+key)!=1:raise ValueError('expected linker guard '+key)
  ix={}
  for k,v in pins.items():
   i,=[i for i,x in enumerate(args) if Path(x).name==k]
   if sha(args[i])!=v:raise ValueError('unexpected input '+k)
   ix[k]=i
  d=Path(tempfile.mkdtemp(prefix='upload137-',dir=out))
  for k,rename in [('guard.o',['--redefine-sym','__wrap_C3D_UpdateUniforms=ddOldUniform137']),
                   ('uniforms-scan97.o',['--globalize-symbol','C3Di_FVUnifEverDirty'])]:
   i=ix[k];dest=d/k
   sp.run(['arm-none-eabi-objcopy',*rename,args[i],dest],check=True)
   args[i]=dest
  src=d/'submit.c';src.write_text(SOURCE)
  obj=d/'submit.o'
  sp.run(['arm-none-eabi-gcc','-std=gnu11','-mcpu=mpcore','-mfloat-abi=hard','-mtp=soft','-ffunction-sections','-fdata-sections','-fno-strict-aliasing','-O3','-fno-tree-loop-distribute-patterns','-D__3DS__','-I'+str(t/'include'),'-c',src,'-o',obj],check=True)
  if sha(obj)!='a42924106733be6452910453c939ba8852bfd1c195544be91fa9f74b00178f28':raise ValueError('unreviewed upload object')
  args.append(obj)
  receipt=dict(active=True,source=sha(src),object=sha(obj),sdk=pins)
  (d/'receipt.json').write_text(json.dumps(receipt,sort_keys=True))
  print('A137 private uniform upload',sha(obj))
  return args
 except (OSError,sp.SubprocessError,KeyError,ValueError) as exc:
  print('A137 retained previous SDK path',str(exc))
  return orig

SOURCE=r"""
#include <3ds.h>
#include <citro3d.h>
#include <stdint.h>
#include <string.h>
extern void ddOldUniform137(GPU_SHADER_TYPE);
extern const volatile unsigned char pending137[24] __asm__("C3Di_ShaderFVecData");
extern unsigned char ever137[192] __asm__("C3Di_FVUnifEverDirty");
_Static_assert(sizeof(C3D_FVUnif[0])==1536 && sizeof(C3D_FVUnifDirty[0])==96 &&
 sizeof(C3D_IVUnifDirty[0])==4 && sizeof(C3D_BoolUnifs[0])==2, "J136 SDK ABI");
static inline unsigned word137(const void *p){
 unsigned x; __builtin_memcpy(&x,p,4);return x;
}
// Validate the entire worst-case packet sequence before writing a single word.
// All source arrays are pinned process globals outside the linear queue.
static inline int queue137(unsigned base,unsigned at,unsigned cap,unsigned words){
 unsigned lim=base-OS_FCRAM_VADDR<OS_FCRAM_SIZE?OS_FCRAM_VADDR+OS_FCRAM_SIZE:
    (base-OS_OLD_FCRAM_VADDR<OS_OLD_FCRAM_SIZE?OS_OLD_FCRAM_VADDR+OS_OLD_FCRAM_SIZE:0);
 return lim&&!(base&3)&&cap<=(lim-base)/4u&&at<=cap&&words<=cap-at;
}
// Keep the SDK offset publication order, including the last zero word of
// every even-length data packet. No VFP arithmetic or persistent cache.
static inline __attribute__((always_inline))
unsigned emit137(u32 *base,unsigned at,unsigned first,unsigned rows){
 unsigned n=4*rows;
 const u32 *src=(const u32*)(C3D_FVUnif[0]+first);
 u32 *to=base+at;volatile u32 *published=&gpuCmdBufOffset;
 to[0]=0x80000000u|first;to[1]=0x000f02c0u;
 __asm__ volatile("":::"memory");*published=at+2;
 to[2]=src[0];to[3]=0x000f02c1u|((n-1)<<20);
 #pragma GCC unroll 24
 for(unsigned i=1;i<n;i++)to[i+3]=src[i];
 __asm__ volatile("":::"memory");*published=at+n+3;*published=at+n+4;
 __asm__ volatile("":::"memory");to[n+3]=0;
 __asm__ volatile("":::"memory");
 // Flag spans can start on odd addresses. Avoid unaligned halfword/word stores.
 volatile unsigned char *dirty=(volatile unsigned char*)C3D_FVUnifDirty[0]+first;
 volatile unsigned char *ever=ever137+first;
 #pragma GCC unroll 6
 for(unsigned i=0;i<rows;i++)dirty[i]=0;
 __asm__ volatile("":::"memory");
 #pragma GCC unroll 6
 for(unsigned i=0;i<rows;i++)ever[i]=1;
 return at+n+4;
}
void __wrap_C3D_UpdateUniforms(GPU_SHADER_TYPE type){
 if(type!=GPU_VERTEX_SHADER||!C3D_BoolUnifsDirty[0]||pending137[0]||word137(C3D_IVUnifDirty[0]))goto other;
 const unsigned char *d=(const unsigned char*)C3D_FVUnifDirty[0];
 // Every byte of the 96-row bank is checked. Unusual inputs and large
 // palette uploads are handled by the unmodified J136 path.
 unsigned u=word137(d+8),v=word137(d+40),p=word137(d+68),q=word137(d+72),r=word137(d+76);
 if((u!=0x01010000&&u!=0x01010001&&u!=0x01010101)||word137(d+12)!=0x101)goto other;
 if(v&&v!=0x01010100)goto other;
 if((p&&p!=0x01000000)||r>1||(q!=((p?0x00010101:0)|(r?0x01010000:0))&&(p||r||q!=0x10000)))goto other;
 unsigned extra=word137(d)|word137(d+4);
 #pragma GCC unroll 6
 for(unsigned i=16;i<40;i+=4)extra|=word137(d+i);
 #pragma GCC unroll 6
 for(unsigned i=44;i<68;i+=4)extra|=word137(d+i);
 #pragma GCC unroll 4
 for(unsigned i=80;i<96;i+=4)extra|=word137(d+i);
 if(extra)goto other;
 u32 *base=gpuCmdBuf;
 unsigned at=gpuCmdBufOffset;
 // max: 28 words for UV+position, 16 normal, 28 light, 2 bool
 if(!queue137((uintptr_t)base,at,gpuCmdBufSize,74))goto other;
 if(u==0x01010101)at=emit137(base,at,8,6);
 else{
   if(u==0x01010001)at=emit137(base,at,8,1);
   at=emit137(base,at,10,4);
 }
 if(v)at=emit137(base,at,41,3);
 if(p){if(r)at=emit137(base,at,71,6);else at=emit137(base,at,71,4);}
 else if(r)at=emit137(base,at,74,3);
 else if(q)at=emit137(base,at,74,1);
 base[at]=0x7fff0000u|C3D_BoolUnifs[0];base[at+1]=0x000f02b0u;
 __asm__ volatile("":::"memory");gpuCmdBufOffset=at+2;
 __asm__ volatile("":::"memory");C3D_BoolUnifsDirty[0]=0;
 return;
other:ddOldUniform137(type);
}
"""
# A142 batch-load libctru globals. An implicit linker script asserts their actual layout.
# No SDK files are modified. An unfamiliar SDK keeps the previous implementation.
_prev142=prepare
def prepare(out,sdk):
 args=_prev142(out,sdk)
 if args==list(sdk):return args
 try:
  i,=[i for i,x in enumerate(args) if Path(x).name=='cmd-fast89.o']
  if sha(args[i])!=pins['cmd-fast89.o']:raise ValueError('unexpected SDK encoder')
  d=Path(tempfile.mkdtemp(prefix='cmd142-',dir=out))
  old=d/'stock.o';src=d/'emit.s';obj=d/'emit.o';layout=d/'verify.ld'
  sp.run(['arm-none-eabi-objcopy','--redefine-sym','__wrap_GPUCMD_Add=ddStockCommand142',args[i],old],check=True)
  src.write_text(EMIT142)
  sp.run(['arm-none-eabi-gcc','-mcpu=mpcore','-mfloat-abi=hard','-mtp=soft','-c',src,'-o',obj],check=True)
  layout.write_text('ASSERT(gpuCmdBufSize == gpuCmdBufOffset + 4 && gpuCmdBuf == gpuCmdBufOffset + 8, "A142 SDK layout changed")\n')
  receipt=dict(encoder=sha(obj),stock=sha(old),source=sha(src),guard=sha(layout))
  if receipt!={'encoder': '4ea2cd8d0dc9c02a5b1d932cd14cf5e5d40480b7486c1a3b6bc11514f5fcf4cf', 'guard': '7718b019875874c81a8ee9d1c4c9c0f43ae820c9e25b55936cd3f26761464937', 'source': '3ad2c4365cfda5ccf894f862b5118032ab7ffd343eb4699515b0340dd969f512', 'stock': 'd48f6ca518f8a46d81f5b4cd349aa9566169f6b22ca9a0f858341b27d99ddffe'}:raise ValueError('unreviewed encoder')
  (d/'cmd.json').write_text(json.dumps(receipt,sort_keys=True))
  print('A142 encoder',receipt)
  return args[:i]+[obj,old,layout]+args[i+1:]
 except (OSError,sp.SubprocessError,KeyError,ValueError) as exc:
  print('A142 retained original encoder',str(exc))
  return args
EMIT142=r"""
.syntax unified
.arm
.section .text.__wrap_GPUCMD_Add,"ax",%progbits
.balign 4
.global __wrap_GPUCMD_Add
.type __wrap_GPUCMD_Add,%function
__wrap_GPUCMD_Add:
 cmp r2,#1
 bne .Lmany
 push {r4,lr}
 ldr r3,=gpuCmdBufOffset
 ldm r3,{r2,ip,lr}
 subs ip,ip,#2
 cmpcs ip,r2
 bcc .Lsinglefail
 @ Only ordinary linear addresses can take the paired store.
 add ip,lr,r2,lsl #2
 cmp lr,#0
 beq .Lsinglefail
 cmp ip,#0x14000000
 blo .Lsinglefail
 cmp ip,#0x40000000
 bhs .Lsinglefail
 orr r4,ip,r1
 tst r4,#3
 bne .Lsinglefail
 cmp r1,#0
 ldrne r1,[r1]
 mov r4,r0
 stm ip,{r1,r4}
 add ip,r2,#2
 str ip,[r3]
 pop {r4,pc}
.Lsinglefail:
 mov r2,#1
 pop {r4,lr}
 b ddStockCommand142
.Lmany:
 sub ip,r2,#2
 cmp ip,#254
 bhi ddStockCommand142
 @ Whitelist low, aligned, ordinary memory. Leave at least 1024 bytes before the map boundary.
 sub ip,r1,#0x100000
 cmp ip,#0xfe00000
 bhs ddStockCommand142
 push {r4-r8,lr}
 ldr r3,=gpuCmdBufOffset
 ldm r3,{r4,r5,r6}
 orr ip,r6,r1
 tst ip,#3
 bne .Lfail
 @ Require the entire capacity inside one linear mapping, disjoint from source.
 sub ip,r6,#0x14000000
 cmp ip,#0x8000000
 rsblo ip,r6,#0x1c000000
 blo .Llimit
 sub ip,r6,#0x30000000
 cmp ip,#0x10000000
 bhs .Lfail
 rsb ip,r6,#0x40000000
.Llimit:
 cmp r5,ip,lsr #2
 bhi .Lfail
 subs r5,r5,r4
 bcc .Lfail
 add ip,r2,#2
 bic ip,ip,#1
 cmp r5,ip
 blo .Lfail
 add r6,r6,r4,lsl #2
 sub ip,r2,#1
 orr lr,r0,ip,lsl #20
 cmp r2,#5
 bhi .Lbulk
 ldmia r1!,{r5,r7}
 str r5,[r6]
 str lr,[r6,#4]
 str r7,[r6,#8]
 cmp r2,#3
 ldrhs r5,[r1],#4
 strhs r5,[r6,#12]
 cmp r2,#4
 ldrhs r5,[r1],#4
 strhs r5,[r6,#16]
 ldrhi r5,[r1]
 strhi r5,[r6,#20]
.Lpublish:
 add r4,r4,r2
 add r4,r4,#1
 str r4,[r3]
 tst r2,#1
 popne {r4-r8,pc}
 add r4,r4,#1
 str r4,[r3]
 add r6,r6,r2,lsl #2
 mov ip,#0
 str ip,[r6,#4]
 pop {r4-r8,pc}
.Lbulk:
 @ 6..256 parameters, never cross the SDK's packet split. No tail over-read.
 ldr r5,[r1],#4
 str r5,[r6]
 str lr,[r6,#4]
 add lr,r6,#8
 cmp ip,#8
 blo .Ltail
.Lchunk:
 ldmia r1!,{r0,r5,r7,r8}
 stmia lr!,{r0,r5,r7,r8}
 ldmia r1!,{r0,r5,r7,r8}
 stmia lr!,{r0,r5,r7,r8}
 sub ip,ip,#8
 cmp ip,#8
 bhs .Lchunk
.Ltail:
 tst ip,#4
 ldmne r1!,{r0,r5,r7,r8}
 stmne lr!,{r0,r5,r7,r8}
 tst ip,#2
 ldmne r1!,{r0,r5}
 stmne lr!,{r0,r5}
 tst ip,#1
 ldrne r5,[r1]
 strne r5,[lr]
 b .Lpublish
.Lfail:
 pop {r4-r8,lr}
 b ddStockCommand142
.size __wrap_GPUCMD_Add,.-__wrap_GPUCMD_Add
.ltorg
"""
_prev143=prepare
def prepare(out,sdk):
 args=_prev143(out,sdk)
 if not any(Path(x).name=='emit.o' for x in args):return args
 try:
  d=Path(tempfile.mkdtemp(prefix='stream143-',dir=out));src=d/'stream.c';obj=d/'stream.o'
  src.write_text(STREAM143)
  t=Path(os.environ['DEVKITPRO'])/'libctru'
  sp.run(['arm-none-eabi-gcc','-std=gnu11','-mcpu=mpcore','-mfloat-abi=hard','-mtp=soft','-ffunction-sections','-fdata-sections','-fno-strict-aliasing','-O3','-D__3DS__','-I'+str(t/'include'),'-c',src,'-o',obj],check=True)
  if sha(obj)!='17faa7feacdf3326b043a1d4cfca990c2dbb65ee1fe004d916e26c8c6abd8b33':raise ValueError('unexpected context emitter')
  (d/'stream.json').write_text(json.dumps(dict(obj=sha(obj),source=sha(src))))
  return args+[obj]
 except (OSError,sp.SubprocessError,KeyError,ValueError) as exc:
  print('A143 retained prior SDK',str(exc))
  return args

STREAM143=r"""
// J143: one checked reservation per indexed draw's common SDK state run.
// A private object linked only against the audited J142 libraries. Unusual
// flags, mappings, immediate attributes, lighting or capacity use stock code.
#include <citro3d.h>
#include <stdint.h>
extern unsigned char ctx143[] __asm__("__C3D_Context");
extern void C3Di_UpdateContext(void);
typedef const unsigned char *Bytes;
static inline u32 load(Bytes s){u32 t;__builtin_memcpy(&t,s,4);return t;}
static inline void put(unsigned off,u32 x){__builtin_memcpy(ctx143+off,&x,4);}
#define REG(H,X) do{*p++=(X);*p++=(H);}while(0)
static inline __attribute__((always_inline)) u32 *effects(u32 *p,Bytes e){
    REG(0xf006d,e[17]); REG(0xf0040,e[16]&3);
    REG(0x801f004d,load(e+8));*p++=load(e+12);*p++=0;
    REG(0x803f0104,load(e+24));*p++=load(e+28);*p++=load(e+32);
    const u32 depth=load(e+36);*p++=depth;*p++=0;
    REG(0x80126,((0xaf02u>>((depth>>3)&14))&3u)<<24);
    REG(0xf0103,load(e+40)); REG(0xf0101,load(e+44));
    REG(0xf0102,e[48]); REG(0x70100,load(e)); REG(0xf0130,load(e+4));
    REG(0x10062,e[18]);REG(0xf0118,e[18]);REG(0x10061,e[19]);REG(0x7006a,load(e+20));
    return p;
}
static inline __attribute__((always_inline)) u32 *texture(u32 *p,Bytes t,u32 base,u32 fmt){
    REG(base,load(t+16));*p++=load(t+8);*p++=load(t+12);*p++=load(t+20);
    *p++=osConvertVirtToPhys((const void*)load(t))>>3;
    REG(fmt,t[4]&15);
    return p;
}
static inline int eligible(Bytes t){
    if(!t)return 1;
    if(((uintptr_t)t&3)||((uintptr_t)t-0x100000u)>=0xfe00000u)return 0;
    unsigned mode=(load(t+12)>>28)&7;
    return mode!=1&&mode!=4;
}
void ddContext143(void){
    Bytes c=ctx143;
    u32 f=load(c+32);
    if((f&~0xff80021bu)||load(c+268)||(load(c+520)&65535))goto stock;
    u32 *q=gpuCmdBuf, cap=gpuCmdBufSize,at=gpuCmdBufOffset;
    uintptr_t a=(uintptr_t)q;
    u32 lim=a-OS_FCRAM_VADDR<OS_FCRAM_SIZE?OS_FCRAM_VADDR+OS_FCRAM_SIZE:
         a-OS_OLD_FCRAM_VADDR<OS_OLD_FCRAM_SIZE?OS_OLD_FCRAM_VADDR+OS_OLD_FCRAM_SIZE:0;
    // Buffer 40, effect 34, three textures 24, settings 6, fog 6, six TEVs 36.
    if(!lim||(a&3)||cap>(lim-a)/4||at>cap||cap-at<146)goto stock;
    Bytes t0=(Bytes)load(c+280),t1=(Bytes)load(c+284),t2=(Bytes)load(c+288);
    if(((f&0x800000)&&!eligible(t0))||((f&0x1000000)&&!eligible(t1))||
       ((f&0x2000000)&&!eligible(t2)))goto stock;
    u32 *p=q+at;
    if(f&8){
        REG(0xf0200,load(c+64)>>3);
        REG(0x823f0203,load(c+72));
        __builtin_memcpy(p,c+76,140);p+=35;*p++=0;
    }
    if(f&16)p=effects(p,c+216);
    if(f&0x3800000u){
        if(t0&&(f&0x800000))p=texture(p,t0,0x804f0081,0xf008e);
        if(t1&&(f&0x1000000))p=texture(p,t1,0x804f0091,0xf0096);
        if(t2&&(f&0x2000000))p=texture(p,t2,0x804f0099,0xf009e);
        u32 v=(load(c+272)&~0x10007u)|!!t0|((!!t1)<<1)|((!!t2)<<2);
        REG(0xb0080,v|0x10000);REG(0x40080,0x10000);REG(0xf008b,load(c+276));
        put(272,v);
    }
    if(f&512){
        REG(0x700e0,load(c+412));REG(0xf00fd,load(c+416));REG(0xf00e1,load(c+420));
    }
    for(unsigned bits=f>>26;bits;bits&=bits-1){
        unsigned j=__builtin_ctz(bits);Bytes t=c+292+20*j;
        REG(0x804f00c0u+8*(j+(j>3?2:0)),load(t));
        __builtin_memcpy(p,t+4,16);p+=4;
    }
    put(32,f&3);
    __asm__ volatile("":::"memory");
    gpuCmdBufOffset=(u32)(p-q);
    C3D_UpdateUniforms(GPU_VERTEX_SHADER);
    C3D_UpdateUniforms(GPU_GEOMETRY_SHADER);
    return;
stock:
    C3Di_UpdateContext();
}
"""
