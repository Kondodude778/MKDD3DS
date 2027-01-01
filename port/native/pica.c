// DD_J309
extern const unsigned char *ddAssets307[61];
extern int ddLowerUI;
extern int ddCourseTraceEnabled; void ddCourseTraceFail(const char*,int); void ddCourseTraceStage(int); void ddCourseTraceBudget(unsigned,unsigned,unsigned,unsigned);
// Compile separately from Dolphin headers (different u32 typedef).
#include <citro3d.h>
extern void ddForgetTev70(void);extern unsigned ddMaterialMeshScope70;
#include "direct.h"
#include "texture.h"
#include "raster.h"
#include "mesh.h"
extern const DDState *ddCurrentState(void);
unsigned drW238,drH238;
static unsigned drWords238[8];
static inline unsigned sceneW238(void){return ddLowerUI?320:drW238?drW238:400;}
static inline unsigned sceneH238(void){return !ddLowerUI&&drH238?drH238:240;}
static inline unsigned origin238(void){return !ddLowerUI&&drW238?400-drW238:0;}
static unsigned width,height;
static unsigned delta153;unsigned ddSparseGate153;extern unsigned set153;
static int ddOk153(void);

void ddPicaSize(unsigned long size){width=size>>16;height=size&65535;}
static C3D_FVec row(const float *p);

// In a menu transition the viewport itself slides below the EFB. Translate
// the uncut projection into the remaining hardware viewport in clip space.
// The shader turns the screen after projection, hence the Y sign below.
static __attribute__((noinline)) int ddCrop56(const DDState *s,C3D_Mtx *matrix){
    const float *v=s->viewport;
    unsigned lo[2],hi[2];
    for(int i=0;i<2;i++){
        unsigned extent=i?height:width, pixels=i?sceneH238():sceneW238();
        float x=v[i], n=v[i+2], end=x+n;
        if(!extent||!(n>0.f)||!__builtin_isfinite(x)||!__builtin_isfinite(end))return -1;
        if(x>=extent || end<=0.f)return 0;
        float scale=(float)pixels/(float)extent;
        unsigned a=x<=0.f?0u:(unsigned)(x*scale+.5f);
        unsigned b=end>=extent?pixels:(unsigned)(end*scale+.5f);
        if(b<=a)return 0;
        lo[i]=pixels-b;hi[i]=pixels-a;
        float factor=(n*scale)/(float)(b-a);
        float delta=((2.f*x+n)*scale-(float)(a+b))/(float)(b-a);
        if(i)delta=-delta;
        for(int j=0;j<4;j++)
            matrix->r[i].c[3-j]=factor*s->projection[i][j]+delta*s->projection[3][j];
    }
    matrix->r[2]=row(s->projection[2]);matrix->r[3]=row(s->projection[3]);
    C3D_SetViewport(lo[1],lo[0]+origin238(),hi[1]-lo[1],hi[0]-lo[0]);
    return 2;
}
// ddPicaSize limits both extents to 16 bits. A clamped full interval
// rounds to the two endpoints exactly. Keep conversion at each call site.
static inline __attribute__((always_inline)) int ddWindowRange126(
    unsigned x,unsigned size,unsigned extent,unsigned pixels,unsigned *lo,unsigned *hi){
    if(!x&&extent&&size>=extent){
        *lo=0;*hi=pixels;
        return 1;
    }
    return ddRange(x,size,extent,pixels,lo,hi);
}
static const unsigned ddViewport128[6]={0x45e000u,0x38111112u,0x469000u,0x3747ae14u,0,0};
#line 40
// A136: J135 pinned SDK, same viewport, depth and scissor words and
// dirty flags. Reject even a one-bit difference in viewport parameters.
// Skip only previously submitted identical viewport/scissor words. Never
// clear dirty bits. Restore the complete block after a program or frame reset.
// Crops and menu transitions continue through the original path.
static inline int ddWhole136(const DDState *s){
    if(width!=608||height!=448||!s->clipped||!s->viewportSet)return 0;
    unsigned fp;
    __asm__ volatile("vmrs %0,fpscr":"=r"(fp));
    if((fp&0x00f79f10u)!=0x10u)return 0;
    // A164: integer comparisons against the same full-screen bit patterns.
    // Keep the six viewport words and four scissor words separate.
    _Static_assert(sizeof(s->viewport)==24 && sizeof(s->scissor)==16 &&
                   _Alignof(DDState)>=4,"ARM viewport words");
    static const unsigned v164[3]={0x44180000u,0x43e00000u,0x3f800000u};
    unsigned full164;
    __asm__ volatile(
        "ldmia %1,{r0-r5}\n"
        "ldmia %2,{r6-r8}\n"
        "orrs r0,r0,r1\n"
        "orreqs r0,r0,r4\n"
        "cmpeq r2,r6\n cmpeq r3,r7\n cmpeq r5,r8\n"
        "ldmeq %3,{r0-r3}\n"
        "orreqs r0,r0,r1\n"
        "cmpeq r2,#608\n cmpeq r3,#448\n"
        "moveq %0,#1\n movne %0,#0"
        :"=r"(full164):"r"(s->viewport),"r"(v164),"r"(s->scissor)
        :"r0","r1","r2","r3","r4","r5","r6","r7","r8","memory","cc");
    if(!full164)return 0;
    extern unsigned char ddViewContext128[] __asm__("__C3D_Context");
    // Reproduce the final VCMPE in the ordinary viewport bounds check.
    __asm__ volatile("vcmpe.f32 %0,%1"::"t"(s->viewport[3]),"t"(448.5f):"cc");
    unsigned flags;
    static const unsigned frame[8]={0x45e000u,0x38111112u,0x469000u,0x3747ae14u,
                                     0,GPU_SCISSOR_NORMAL,0,(399u<<16)|239u};
    const unsigned z[2]={0x3f0000u,0x3f0000u};
    __builtin_memcpy(&flags,ddViewContext128+32,4);
    extern unsigned ddProjectionSlot73;
    // Compare the actual live SDK context on every submission.
    // Reload all eight words if the viewport was invalidated or dirtied.
    unsigned char *live164=ddViewContext128+488;
    const unsigned *expect164=drW238?drWords238:frame;
    unsigned diff;
    __asm__ volatile(
        "ldmia %1!,{r0-r3}\n ldmia %2!,{r4-r7}\n"
        "cmp r0,r4\n cmpeq r1,r5\n cmpeq r2,r6\n cmpeq r3,r7\n"
        "ldmeq %1,{r0-r3}\n ldmeq %2,{r4-r7}\n"
        "cmpeq r0,r4\n cmpeq r1,r5\n cmpeq r2,r6\n cmpeq r3,r7\n"
        "moveq %0,#0\n movne %0,#1"
        :"=r"(diff),"+&r"(live164),"+&r"(expect164)::
         "r0","r1","r2","r3","r4","r5","r6","r7","memory","cc");
    if(diff||!ddProjectionSlot73||(flags&0xc0u)){
        __asm__ volatile("ldmia %1,{r0-r7}\n stmia %0,{r0-r7}"
            ::"r"(ddViewContext128+488),"r"(drW238?drWords238:frame)
            :"r0","r1","r2","r3","r4","r5","r6","r7","memory");
        flags|=0xc0u;
    }
    flags|=0x10u;
    __builtin_memcpy(ddViewContext128+32,&flags,4);
    __builtin_memcpy(ddViewContext128+224,z,4);
    __builtin_memcpy(ddViewContext128+228,z,4);
    ddViewContext128[233]=1;
    return 1;
}
int ddM1Pass,ddM1X=238,ddM1Y=58,ddM1HalfW=76,ddM1HalfH=57;
int ddM1Item;
static unsigned rearKinds;
// DD_RIM240. Half extent of the scene between the two gold caps.
int ddRearInner240=160;
static int rect235[4]={-42,-72,42,72};
static inline void full235(void);
unsigned outline235[2];
static inline void ddRearViewport(void){
    int cx=240-ddM1Y-40,cy=400-ddM1X-72;
    int hw=ddM1HalfW,hh=ddM1HalfH;
    int rx=(42*hh+28)/57,ry=(72*hw+38)/76;
    if(ddLowerUI){cx=120;cy=160;hw=ry=ddRearInner240;hh=rx=(120*hh+28)/57;}
    // PICA cannot accept a negative viewport origin. Keep the original
    // scale and move the projection inside a translated, full-size viewport.
    // M1-235: let the SDK write the first window viewport. On later
    // identical calls it dirties eight unchanged hardware words. Require
    // a live match, a clean context, and the same FP guard as ddWhole136.
    static unsigned prev[8];
    static int px,py;
    extern unsigned char ddViewContext128[] __asm__("__C3D_Context");
    unsigned flags,fp;
    const int steady=!ddLowerUI&&hw==76&&hh==57;
    if(steady){
        __asm__ volatile("vmrs %0,fpscr":"=r"(fp));
        if((fp&0x00f79f10u)==0x10u&&ddM1Pass!=1&&px==cx&&py==cy){
            extern unsigned ddProjectionSlot73;
            __builtin_memcpy(&flags,ddViewContext128+32,4);
            if(ddProjectionSlot73&&!(flags&0xc0u)&&
               !__builtin_memcmp(ddViewContext128+488,prev,32))return;
        }
    }
    C3D_SetViewport(cx-hh,cy<hw?0:cy-hw,2*hh,2*hw);
    C3D_SetScissor(GPU_SCISSOR_NORMAL,cx-rx,cy<ry?0:cy-ry,cx+rx,cy+ry);
    if(steady&&(fp&0x00f79f10u)==0x10u){
        __builtin_memcpy(prev,ddViewContext128+488,32);px=cx;py=cy;
    }else px=0;
}

static inline int ddDropGlossM1(void){
    return ddM1Pass==3&&(!ddM1Item||ddEnvUnit(ddTextures.envEnabled));
}
static int window(const DDState *s,C3D_Mtx *matrix){
    if(ddM1Pass){
        // 3DS top framebuffer is sideways. Clamp every draw including shadow composite.
        ddRearViewport();
        C3D_DepthMap(true,ddM1Pass==1?0.f:1.f,1.f);
        return 1;
    }
    if(!ddLowerUI&&ddWhole136(s))return 1;
    int visible=1;
    unsigned l=0,t=0,r=sceneH238(),b=sceneW238();
    float nearZ=0,farZ=1;
    if(s->viewportSet){
        const float *v=s->viewport;
        if(!(v[0]>=-0.5f&&v[1]>=-0.5f&&v[2]>0&&v[3]>0&&
             v[0]+v[2]<=width+.5f&&v[1]+v[3]<=height+.5f)){
            if(!matrix)return -1;
            visible=ddCrop56(s,matrix);
            if(visible<=0)return visible;
        }else if(!ddWindowRange126(v[0]+.5f,v[2]+.5f,width,sceneW238(),&t,&b)||
           !ddWindowRange126(v[1]+.5f,v[3]+.5f,height,sceneH238(),&l,&r))return 0;
        nearZ=v[4];farZ=v[5];
    }
    if(visible==1){
        // Pinned C3D_SetViewport(0,0,240,400): mark both viewport and
        // scissor dirty, set all viewport words and disable scissor.
        // Both SDK divides are inexact. Use precomputed values only with
        // nearest rounding, no enabled exceptions, scalar mode and IXC set.
        unsigned fp;
        __asm__ volatile("vmrs %0,fpscr":"=r"(fp));
        if(!(l|t)&&r==240&&b==400&&(fp&0x00f79f10u)==0x10u){
            extern unsigned char ddViewContext128[] __asm__("__C3D_Context");
            unsigned flags;
            __builtin_memcpy(&flags,ddViewContext128+32,4);
            flags|=0xc0;
            __builtin_memcpy(ddViewContext128+32,&flags,4);
            __builtin_memcpy(ddViewContext128+488,ddViewport128,sizeof ddViewport128);
        }else C3D_SetViewport(l,t+origin238(),r-l,b-t);
    }
#line 56
    // C_MTXPerspective projects the near plane to -w, far to 0.
    C3D_DepthMap(true,farZ-nearZ,farZ);
    if(s->clipped){
        const unsigned long *v=s->scissor;
        if(!ddWindowRange126(v[0],v[2],width,sceneW238(),&t,&b)||
           !ddWindowRange126(v[1],v[3],height,sceneH238(),&l,&r))return 0;
        C3D_SetScissor(GPU_SCISSOR_NORMAL,l,t+origin238(),r,b+origin238());
    }else C3D_SetScissor(GPU_SCISSOR_DISABLE,0,0,240,ddLowerUI?320:400);
    return visible;
}
_Static_assert(sizeof(DDVertex)==36,"direct vertex stride");
static unsigned remaining;
static shaderProgram_s *ddResidentProgram;
// D24S8. Bit 0 is owned by the single-use alpha replay, 1 by heat haze.
// Bit 2 marks only visible P1 kart samples, never the projected silhouette.
// 1: mark P1. 2: remove it where subsequent opponents pass. 3: read only.
static unsigned kartStencil168;
static void applyStencil168(unsigned mode){
    if(mode==1||mode==2){
        C3D_StencilTest(true,GPU_ALWAYS,mode==1?4:0,4,4);
        C3D_StencilOp(GPU_STENCIL_KEEP,GPU_STENCIL_KEEP,GPU_STENCIL_REPLACE);
    }else if(mode==4||mode==5){
        // Bit 3 is a visible course blocker. Update only when the fragment
        // survives the same depth + alpha tests as the rendered material.
        C3D_StencilTest(true,GPU_ALWAYS,mode==4?8:0,8,8);
        C3D_StencilOp(GPU_STENCIL_KEEP,GPU_STENCIL_KEEP,GPU_STENCIL_REPLACE);
    }else if(mode==6){
        C3D_StencilTest(true,GPU_EQUAL,0,8,0);
        C3D_StencilOp(GPU_STENCIL_KEEP,GPU_STENCIL_KEEP,GPU_STENCIL_KEEP);
    }else if(mode==3){
        C3D_StencilTest(true,GPU_EQUAL,4,4,0);
        C3D_StencilOp(GPU_STENCIL_KEEP,GPU_STENCIL_KEEP,GPU_STENCIL_KEEP);
    }else{
        C3D_StencilTest(false,GPU_ALWAYS,0,255,255);
        C3D_StencilOp(GPU_STENCIL_KEEP,GPU_STENCIL_KEEP,GPU_STENCIL_KEEP);
    }
}
void ddKartStencil168(unsigned mode){
    kartStencil168=mode;
    if(ddResidentProgram)applyStencil168(mode);
}
static int heatClamp,wide,pointSprite,pixelScale,fogCoord,vertexMaterial,vertexAmbient;
static int projectSecond,positionProjection77,envQ77,metalST259;
extern unsigned ddGold217; // DD_STUDIO300
unsigned ddBoxRaw6Scope86;
static int regAlpha,regRGB,baseReflection,copyUV,normals,shade,reflection,needNormal,lamp,diffuse,ambient,material,envS,envT;
static int projection,model,uvScale,useMesh,palette,meshMode;
unsigned ddPicaRejected,ddPicaDrawSerial;
// Per-display counts in the native renderer. No clock reads or readbacks.
unsigned ddGPU186[2][11],ddBlend233[2][5];
#define P186 (ddGPU186[ddLowerUI!=0])
static C3D_FVec row(const float *p){return FVec4_New(p[0],p[1],p[2],p[3]);}
// PICA fetch width must equal the buffer stride. Heat and shadow quads
// end after UV, while normal DDVertex also stores a float3 normal.
enum { DD_COMPACT_UV = -2 };
_Static_assert(sizeof(DDMeshVertex)==52,"mesh stride");
_Static_assert(__builtin_offsetof(DDVertex,normal)==24,"direct attribute 3");
_Static_assert(__builtin_offsetof(DDMeshVertex,texRow)==48,"mesh attribute 5");
static void setMode(int mode){
    if(meshMode==mode)return;
    meshMode=mode;
    int mesh=mode==1;
    if(!mesh)C3D_BoolUnifSet(GPU_VERTEX_SHADER,projectSecond,false);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,useMesh,mesh);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,wide,mode>=2);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,pointSprite,mode==3);
    C3D_AttrInfo *attrs=C3D_GetAttrInfo();
    // A163: the three constant results of AttrInfo_Init + AddLoader on
    // the pinned 3DS SDK. GetAttrInfo above still marks the live state dirty.
    // Copy all 24 bytes (including the zero padding) on every mode switch.
    _Static_assert(sizeof(C3D_AttrInfo)==24 &&
                   __builtin_offsetof(C3D_AttrInfo,flags)==0 &&
                   __builtin_offsetof(C3D_AttrInfo,permutation)==8 &&
                   __builtin_offsetof(C3D_AttrInfo,attrCount)==16 &&
                   GPU_FLOAT==3 && GPU_UNSIGNED_BYTE==1,"3DS attribute layout");
    static const u32 formats163[3][6]={
        {0x0000b7db,0x3ff00000,0x3210,0,4,0}, // direct
        {0x00d7b7df,0x5fc00000,0x543210,0,6,0}, // mesh
        {0x0000f7db,0x3ff00000,0x3210,0,4,0} // expanded lines/points
    };
    __builtin_memcpy(attrs,formats163[mesh?1:mode>=2?2:0],24);
}
extern C3D_TexEnv ddFinalStage;
extern unsigned ddStagesUsed;
static int replay;
// The only drawing back-end is pica.c and its included direct/heat/shadow/ice
// issuers. Mark closed only for the two audited producers (regular arrays and
// the native JPA queue); every other true draw invalidates before submission.
// Any clear, screen switch or capture target transition ends the certificate.
extern const C3D_FrameBuf *ddCourseClean149(void), *ddCurrentAlphaTarget199(void);
extern unsigned char ddAlphaCtx199[] __asm__("__C3D_Context");
static struct {unsigned b,clean,fault,allowed;C3D_FrameBuf fb;} known199={.b=0x100};
void ddAlphaInvalidate199(void){known199.b=256;known199.allowed=0;}
// Linked pinned source check: raw ddCmd120 only has cityCmd180, ddRopeFlush148
// and the JPA queue as callers. drawArrays is only called inside submitRegular.
// Every other C3D_DrawElements (including compact shadow/heat/ice) invalidates.
// Thus the common inactive path does not store a per-draw ownership flag.
static inline void ddUnowned199(void){if(__builtin_expect(known199.b<256,0))known199.b=256;}
// Only reached with a token produced for this submitRegular transaction.
 // This wrapper precedes the general fail-closed macro intentionally. Vertex,
 // index, primitive type, count and SDK draw order remain exactly the J201 ones.
 static inline void ddN8Owned202(const u16 *ix){
    C3D_DrawElements(GPU_TRIANGLES,12,C3D_UNSIGNED_SHORT,ix);
 }
#define C3D_DrawElements(...) (ddUnowned199(), C3D_DrawElements(__VA_ARGS__))
// 0: unknown draw, invalidate before raster. 1: original exact pair (or RGB
// only) leaves known A unchanged. 2: original transient stencil starts clean.
// 3: unconditional coverage: clear bit0 on raster exactly as the original second
// draw, including any old dirty marks, no clean-stencil assumption required.
static inline int ddSameFB199(void){
  const u32*a=(const u32*)(ddAlphaCtx199+472),*b=(const u32*)&known199.fb;
  return a[0]==b[0]&&a[1]==b[1]&&a[2]==b[2]&&a[3]==b[3];
}
static inline int ddAlphaClass199(const DDState*s,int canReplay){
 if(ddLowerUI||kartStencil168||s->blend[0]>1||
    !ddSameFB199())return 0;
 if(!s->alphaWrite||s->pixelFmt!=1)return 1;
 if(!s->dstEnabled||known199.b!=s->dstAlpha)return 0;
 if(!canReplay||(s->earlyZ&&s->depth[0]&&s->depth[2]&&s->alphaTest!=0x700))return 1;
 if(known199.clean&&known199.fault==ddPicaRejected)return 2;
 // Citro3D 1.7.1 C3D_EarlyDepthTest writes its enable byte to context+234.
 // Do not touch the depth function or buffer. On stencil-pass / Z-fail / Z-pass,
 // exactly the covered geometry clears bit0, as the original unconditional replay.
 return s->alphaTest==0x700&&(!s->depth[0]||(!s->depth[2]&&!ddAlphaCtx199[234]))?3:1;
}
static inline void ddAlphaEnter199(int k){
 if(!k){known199.b=256;return;}
 if(k==2)applyStencil168(0);
 else if(k==3){
  C3D_StencilTest(true,GPU_ALWAYS,0,1,1);
  C3D_StencilOp(GPU_STENCIL_ZERO,GPU_STENCIL_ZERO,GPU_STENCIL_ZERO);
 }
}
static __attribute__((noinline)) void ddAlphaSeed199(const DDState*s,const u32 *begin,unsigned start,const u16 *ix){
 const C3D_FrameBuf*fb=ddCurrentAlphaTarget199();const u32*q=gpuCmdBuf;unsigned at=gpuCmdBufOffset,cap=gpuCmdBufSize;
 if(ddLowerUI||kartStencil168||!fb||!fb->colorBuf||!fb->depthBuf||fb->width!=240||fb->height!=400||
    fb->colorFmt!=GPU_RB_RGBA8||fb->depthFmt!=GPU_RB_DEPTH24_STENCIL8||fb->colorMask!=15||fb->depthMask!=3||
    __builtin_memcmp(fb,ddAlphaCtx199+472,16))return;
 const u32 *vw=(const u32*)(ddAlphaCtx199+488);
 static const u32 dims[]={0x45e000,0x38111112,0x469000,0x3747ae14,0};
 if(drW238?__builtin_memcmp(vw,drWords238,32):__builtin_memcmp(vw,dims,sizeof dims)||(vw[5]!=GPU_SCISSOR_DISABLE&&!(vw[5]==GPU_SCISSOR_NORMAL&&vw[6]==0&&vw[7]==((399u<<16)|239u))))return;
 uintptr_t adr=(uintptr_t)q;u32 lim=adr-OS_FCRAM_VADDR<OS_FCRAM_SIZE?OS_FCRAM_VADDR+OS_FCRAM_SIZE:
   adr-OS_OLD_FCRAM_VADDR<OS_OLD_FCRAM_SIZE?OS_OLD_FCRAM_VADDR+OS_OLD_FCRAM_SIZE:0;
 if(!lim||(adr&3)||cap>(lim-adr)/4u||begin!=q||at>cap||at<start||at-start<30)return;
 const u32*p=q+at-30;u32 origin;__builtin_memcpy(&origin,ddAlphaCtx199+64,4);
 u32 phys=osConvertVirtToPhys(ix);
 if(phys<origin||p[4]!=((phys-origin)|0x80000000u)||p[5]!=0xf0227||p[6]!=6||p[7]!=0xf0228||
    p[16]!=1||p[17]!=0xf022f||p[24]!=1||p[25]!=0xf0231||p[29]!=0x8025e)return;
 known199.fb=*fb;known199.fault=ddPicaRejected;known199.clean=(fb==ddCourseClean149());
 known199.b=s->dstAlpha;
}

static void fixedAlpha(unsigned alpha){
    C3D_TexEnv env;
    C3D_TexEnvInit(&env);
    C3D_TexEnvSrc(&env,C3D_Alpha,GPU_CONSTANT,0,0);
    C3D_TexEnvColor(&env,alpha<<24);
    C3D_SetTexEnv(5,&env);
}
static const GPU_TESTFUNC test[]={GPU_NEVER,GPU_LESS,GPU_EQUAL,GPU_LEQUAL,
        GPU_GREATER,GPU_NOTEQUAL,GPU_GEQUAL,GPU_ALWAYS};
// With early GX depth writes an alpha-rejected fragment still updates Z.
// Repeat depth only for draws where the two test orders differ.
static int earlyWrite(const DDState *s){
    return (ddLowerUI||ddM1Pass!=3)&&s->earlyZ&&s->depth[0]&&s->depth[2]&&s->alphaTest!=0x700;
}
static void depthPass(const DDState *s){
    ++P186[6];
    C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_DepthTest(true,test[s->depth[1]&7],GPU_WRITE_DEPTH);
}
// Scoped by RaceDrawer::drawGhost only, cleared before leaving it.
static unsigned ghost125;
void ddGhostOpacity125(unsigned a){ghost125=a;}
// Opaque and cutout materials retain their original coverage tests. For
// transparent shadows multiply the authored per-texel alpha in a spare stage.
extern unsigned ddFadeOpacity,ddFadeStats[10];
__attribute__((noinline,noclone)) static void ddFadePixel264(const DDState *s,unsigned write,unsigned opacity){
    if(s->depth[0] && s->depth[2])write|=GPU_WRITE_DEPTH;
    C3D_DepthTest(s->depth[0],test[s->depth[1]&7],write);
    C3D_AlphaTest(s->alphaTest!=0x700,test[s->alphaTest>>8],s->alphaTest&255);
    if(s->blend[0]==1 && s->blend[1]==4 && (s->blend[2]==5 || s->blend[2]==1)
       && ddStagesUsed<6 && (s->alphaTest==0x700 || (s->alphaTest&255)==0)){
        C3D_TexEnv e;C3D_TexEnvInit(&e);
        C3D_TexEnvSrc(&e,C3D_Alpha,GPU_PREVIOUS,GPU_CONSTANT,0);
        C3D_TexEnvFunc(&e,C3D_Alpha,GPU_MODULATE);
        C3D_TexEnvColor(&e,opacity<<24);
        C3D_SetTexEnv(5,&e);
        C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,
            s->blend[2]==5?GPU_ONE_MINUS_SRC_ALPHA:GPU_ONE,GPU_ZERO,GPU_ONE);
        ++ddFadeStats[7];
    }else{
        C3D_BlendingColor(opacity<<24);
        C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_CONSTANT_ALPHA,GPU_ONE_MINUS_CONSTANT_ALPHA,GPU_ZERO,GPU_ONE);
        ++ddFadeStats[6];
    }
}
static void pixelState(const DDState *s,int single){
    unsigned write=s->colorWrite?GPU_WRITE_RED|GPU_WRITE_GREEN|GPU_WRITE_BLUE:0;
    if(__builtin_expect(ddFadeOpacity!=0 && !ghost125 && s->colorWrite && !ddLowerUI && !ddM1Pass,0)){
        ddFadePixel264(s,write,ddFadeOpacity);
        return;
    }
    if(__builtin_expect(ghost125!=0,0)){
        // Keep authored coverage tests and depth. Do not write scene alpha.
        if (s->depth[0] && s->depth[2]) write|=GPU_WRITE_DEPTH;
        C3D_DepthTest(s->depth[0],test[s->depth[1]&7],write);
        C3D_AlphaTest(s->alphaTest!=0x700,test[s->alphaTest>>8],s->alphaTest&255);
        C3D_BlendingColor(ghost125<<24);
        C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_CONSTANT_ALPHA,GPU_ONE_MINUS_CONSTANT_ALPHA,GPU_ZERO,GPU_ONE);
        return;
    }
    if(!replay&&s->alphaWrite&&s->pixelFmt==1)write|=GPU_WRITE_ALPHA;
    if(s->depth[0]&&s->depth[2])write|=GPU_WRITE_DEPTH;
    static const GPU_BLENDFACTOR src[]={GPU_ZERO,GPU_ONE,GPU_DST_COLOR,GPU_ONE_MINUS_DST_COLOR,
        GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_DST_ALPHA,GPU_ONE_MINUS_DST_ALPHA};
    static const GPU_BLENDFACTOR dst[]={GPU_ZERO,GPU_ONE,GPU_SRC_COLOR,GPU_ONE_MINUS_SRC_COLOR,
        GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_DST_ALPHA,GPU_ONE_MINUS_DST_ALPHA};
    // A144 compact ordinary pixel state. Same context words and dirty bit
    // as DepthTest + AlphaTest + AlphaBlend in the pinned SDK. Leave
    // ghost, logic, subtract, single-pass alpha and stencil alone.
    if(!single&&!replay&&s->blend[0]<=1){
        extern unsigned char ctx144[] __asm__("__C3D_Context");
        u32 f;
        __builtin_memcpy(&f,ctx144+32,4);
        f|=16;
        __builtin_memcpy(ctx144+32,&f,4);
        u32 z=!!s->depth[0]|((u32)test[s->depth[1]&7]<<4)|(write<<8);
        u32 a=(s->alphaTest!=0x700)|((u32)test[s->alphaTest>>8]<<4)|((s->alphaTest&255)<<8);
        u32 blend=0x01010000u;
        if(s->blend[0]){
            u32 pair=(u32)src[s->blend[1]&7]|((u32)dst[s->blend[2]&7]<<4);
            blend=(pair<<16)|(pair<<24);
        }
        _Static_assert(GPU_BLEND_ADD==0&&GPU_ONE==1&&GPU_ZERO==0,"blend packing");
        __builtin_memcpy(ctx144+252,&z,4);
        __builtin_memcpy(ctx144+240,&a,4);
        ctx144[217]=1;
        __builtin_memcpy(ctx144+260,&blend,4);
        return;
    }
    C3D_DepthTest(s->depth[0],test[s->depth[1]&7],write);
    C3D_AlphaTest(s->alphaTest!=0x700,test[s->alphaTest>>8],s->alphaTest&255);
    GPU_BLENDFACTOR a=s->blend[0]?src[s->blend[1]&7]:GPU_ONE;
    GPU_BLENDFACTOR b=s->blend[0]?dst[s->blend[2]&7]:GPU_ZERO;
    if(replay){
        unsigned bits168=(kartStencil168==1||kartStencil168==2)?5:
                         (kartStencil168==4||kartStencil168==5)?9:1;
        // Replay consumes only bit zero. Preserve the first pass's blocker.
        C3D_StencilTest(true,GPU_ALWAYS,kartStencil168==1?5:kartStencil168==4?9:1,1,bits168);
        C3D_StencilOp(GPU_STENCIL_KEEP,GPU_STENCIL_KEEP,GPU_STENCIL_REPLACE);
    }
    if(single){
        fixedAlpha(s->dstAlpha);
        int sub=s->blend[0]==3;
        C3D_AlphaBlend(sub?GPU_BLEND_REVERSE_SUBTRACT:GPU_BLEND_ADD,GPU_BLEND_ADD,
                       sub?GPU_ONE:a,sub?GPU_ONE:b,GPU_ONE,GPU_ZERO);
    }else if(s->blend[0]==2){
        static const GPU_LOGICOP logic[16]={
            GPU_LOGICOP_CLEAR,GPU_LOGICOP_AND,GPU_LOGICOP_AND_REVERSE,GPU_LOGICOP_COPY,
            GPU_LOGICOP_AND_INVERTED,GPU_LOGICOP_NOOP,GPU_LOGICOP_XOR,GPU_LOGICOP_OR,
            GPU_LOGICOP_NOR,GPU_LOGICOP_EQUIV,GPU_LOGICOP_INVERT,GPU_LOGICOP_OR_REVERSE,
            GPU_LOGICOP_COPY_INVERTED,GPU_LOGICOP_OR_INVERTED,GPU_LOGICOP_NAND,GPU_LOGICOP_SET
        };
        C3D_ColorLogicOp(logic[s->blend[3]&15]);
    }else if(s->blend[0]==3){
        C3D_AlphaBlend(GPU_BLEND_REVERSE_SUBTRACT,GPU_BLEND_REVERSE_SUBTRACT,GPU_ONE,GPU_ONE,GPU_ONE,GPU_ONE);
    }else C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,a,b,a,b);
}
// D24S8 starts with zero stencil. Consume each passing pixel once, even
// with overlapping triangles or depth writes. No CPU readback.
static void alphaPass(const DDState *s){
    ++P186[5];
    C3D_StencilTest(true,GPU_EQUAL,1,1,1);
    C3D_StencilOp(GPU_STENCIL_KEEP,GPU_STENCIL_KEEP,GPU_STENCIL_ZERO);
    C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_ALPHA);
    C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
    fixedAlpha(s->dstAlpha);
}
static void endReplay(void){
    applyStencil168(kartStencil168);
}
#include "shimmer.inc"
#include "course_fog.inc"
#include "shadow_overlay.inc"
// J238: PICA's target stays 240x400. The scene occupies the first physical
// tiles of each row. Only the primary 3D pass may inherit this viewport.
// The alpha overlay texture and quad are already allocated on race frames.
// Reuse them in GPU order, without a readback or a second scene allocation.
extern unsigned drLevel238,drUsed238,drFail238;
extern int ddMode238,ddLive61(void),ddCanScale238(void);
void ddLCDFlush(void);
static unsigned blocked238;
__attribute__((noinline)) void ddStartScale238(void){
    if(drW238||ddLowerUI||!ddMode238||!drLevel238||drLevel238>20||!ddLive61())return;
    if(blocked238){--blocked238;drFail238=1;return;}
    if(!ddCanScale238()||!prepareQuad238()){drFail238=1;return;}
    ddLCDFlush();
    drUsed238=(ddMode238==3&&drLevel238>10)?10:drLevel238;
    drW238=400-5*drUsed238;
    drH238=drW238*3/5;
    C3D_SetViewport(0,400-drW238,drH238,drW238);
    C3D_SetScissor(GPU_SCISSOR_NORMAL,0,400-drW238,drH238,400);
    extern unsigned char drCtx238[] __asm__("__C3D_Context");
    __builtin_memcpy(drWords238,drCtx238+488,32);
}
__attribute__((noinline)) void ddFinishScale238(void){
    if(!drW238)return;
    ddLCDFlush();
    const unsigned w=drW238,h=drH238;
    C3D_BufInfo *buf=C3D_GetBufInfo();BufInfo_Init(buf);
    int ok=BufInfo_Add(buf,shadowQuad->v,sizeof(HeatVertex),3,0x210)>=0&&ddSnapshot(shadowCapture.data);
    drW238=drH238=0;
    C3D_SetViewport(0,0,240,400);
    C3D_SetScissor(GPU_SCISSOR_DISABLE,0,0,240,400);
    if(!ok){drFail238=1;blocked238=120;ddForgetTev70();return;}
    setMode(DD_COMPACT_UV);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_DepthMap(true,1.f,1.f);
    C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);
    C3D_StencilTest(false,GPU_ALWAYS,0,255,0);
    C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
    C3D_TexBind(0,&shadowCapture);
    C3D_Mtx m;Mtx_Identity(&m);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,model,&m);
    m.r[0]=FVec4_New(2,0,0,-1);m.r[1]=FVec4_New(0,-2,0,1);
    m.r[2]=FVec4_New(0,0,0,-.5f);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,projection,&m);
    // Bilinear sampling: inset both ends just enough to avoid ever
    // interpolating with the unused row/column outside the scene.
    float x=(1.f-w/400.f)*.5f+.02f,y=(1.f-h/240.f)*.5f+.02f;
    C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale,0,0,(h-y)/256.f,1.f-x/512.f);
    C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale+2,(2*y-h)/256.f,(2*x-w)/512.f,0,0);
    C3D_FVUnifSet(GPU_VERTEX_SHADER,pixelScale,.5f/256,(512.5f-w)/512,(h-.5f)/256,511.5f/512);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,heatClamp,true);
    C3D_TexEnv env;C3D_TexEnvInit(&env);
    C3D_TexEnvSrc(&env,C3D_Both,GPU_TEXTURE0,0,0);
    C3D_SetTexEnv(0,&env);C3D_TexEnvInit(&env);
    for(unsigned i=1;i<6;i++)C3D_SetTexEnv(i,&env);
    C3D_DrawElements(GPU_TRIANGLES,6,C3D_UNSIGNED_SHORT,shadowQuad->idx);
    ++ddPicaDrawSerial;
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,heatClamp,false);
    endReplay();ddForgetTev70();ddAlphaInvalidate199();
}

static int uiThird=-1,uiRows=-1;
void ddUIThird(int enabled,const float row[2][4]){
    if(uiThird<0)return;
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,uiThird,enabled);
    if(enabled&&row){for(int i=0;i<2;i++)C3D_FVUnifSet(GPU_VERTEX_SHADER,uiRows+i,row[i][0],row[i][1],0,row[i][3]);}
}
// Only ordinary mesh projection slots are eligible. Integer compares preserve FP env,
// NaN payloads and signed zero; four rows are an indivisible SDK dirty run.
// Never clears or repairs SDK dirty flags. Direct/UI/nonstandard shader paths remain unchanged.
extern unsigned ddProjectionSlot73;
#if defined(__arm__) && !defined(__thumb__)
static __attribute__((naked,noinline)) unsigned ddProjEqual73(const C3D_FVec*a,const C3D_FVec*b){
 // A164: compare exactly four rows without the backward loop.
 __asm__ volatile("push {r4-r10,lr}\n"
 ".rept 3\n ldmia r0!,{r3-r6}\n ldmia r1!,{r7-r10}\n"
 "cmp r3,r7\n cmpeq r4,r8\n cmpeq r5,r9\n cmpeq r6,r10\n bne 1f\n .endr\n"
 "ldmia r0,{r3-r6}\n ldmia r1,{r7-r10}\n"
 "cmp r3,r7\n cmpeq r4,r8\n cmpeq r5,r9\n cmpeq r6,r10\n moveq r0,#1\n popeq {r4-r10,pc}\n"
 "1: mov r0,#0\n pop {r4-r10,pc}");
}
#else
static unsigned ddProjEqual73(const C3D_FVec*a,const C3D_FVec*b){return !__builtin_memcmp(a,b,sizeof(C3D_Mtx));}
#endif
__attribute__((noinline)) void ddProjectionCommit73(int id,const C3D_Mtx*m){
 _Static_assert(sizeof(C3D_Mtx)==64 && __builtin_offsetof(C3D_Mtx,r)==0 && sizeof(C3D_FVec)==16 && _Alignof(C3D_FVec)>=4,"SDK projection layout");
 // This shader is pinned: projection begins at 0. Unknown shader/id requests take
 // the original API, do not reuse a previous program's view.
 if(id!=0){ddProjectionSlot73=0;C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,id,m);return;}
 if(ddProjectionSlot73 && ddProjEqual73(C3D_FVUnif[GPU_VERTEX_SHADER],m->r))return;
 C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,id,m);ddProjectionSlot73=1;
}

// Compare the live SDK WZYX projection directly with the source XYZW.
// No float compares, no hash, no cached draw data or material owner.
#if defined(__arm__) && !defined(__thumb__)
static __attribute__((naked,noinline)) unsigned ddSourceEqual136(const C3D_FVec*a,const float (*b)[4]){
 // A164: compare exactly four rows without the backward loop.
 __asm__ volatile("push {r4-r10,lr}\n"
 ".rept 3\n ldmia r0!,{r3-r6}\n ldmia r1!,{r7-r10}\n"
 "cmp r3,r10\n cmpeq r4,r9\n cmpeq r5,r8\n cmpeq r6,r7\n bne 1f\n .endr\n"
 "ldmia r0,{r3-r6}\n ldmia r1,{r7-r10}\n"
 "cmp r3,r10\n cmpeq r4,r9\n cmpeq r5,r8\n cmpeq r6,r7\n moveq r0,#1\n popeq {r4-r10,pc}\n"
 "1: mov r0,#0\n pop {r4-r10,pc}");
}
#else
static unsigned ddSourceEqual136(const C3D_FVec*a,const float (*b)[4]){
 for(unsigned r=0;r<4;r++)for(unsigned j=0;j<4;j++)
  if(__builtin_memcmp(&a[r].c[3-j],&b[r][j],4))return 0;
 return 1;
}
#endif
extern const unsigned char*ddShellPackedSource;
unsigned ddLayer234;
static int setup(const DDState *s,int meshFog){
    delta153=meshFog&&ddOk153();set153=delta153;
    if(s->blend[0]>3||s->alphaTest>=0x800||s->cull>3){++ddPicaRejected;{if(ddCourseTraceEnabled)ddCourseTraceFail("pixel-state",__LINE__);return -1;}}
    if(s->cull==3)return 0;
    C3D_Mtx p;
    int visible=window(s,&p);
    if(visible==1&&!ddLowerUI&&ddM1Pass>=2&&s->projection[3][3]==0.f){
        for(int i=0;i<4;i++)p.r[i]=row(s->projection[i]);
        float fx=__builtin_fabsf(s->projection[1][1])*.75f;
        p.r[0].x=__builtin_copysignf(fx,s->projection[0][0]);
        visible=2;
    }
    if(!ddLowerUI&&ddM1Pass>=2){
        int shift232=ddM1X+ddM1HalfW-328;
        if(shift232>0){
            if(visible==1)for(int i=0;i<4;i++)p.r[i]=row(s->projection[i]);
            const float dx=(float)shift232/ddM1HalfW;
            for(int j=0;j<4;j++)p.r[0].c[j]+=dx*p.r[3].c[j];
            visible=2;
        }
    }
    if(visible<0){if(ddCourseTraceEnabled)ddCourseTraceFail("viewport",__LINE__);++ddPicaRejected;}
    if(visible<=0)return visible;
    // Slope only. Fixed offsets can pull far walls across foreground.
    // window() restores both depth words on the following draw.
    if(ddLayer234 && meshFog && !ddLowerUI && ddM1Pass!=1 &&
       s->projection[3][2]==-1.f && s->depth[0] && (s->depth[1]==3||s->depth[1]==1) &&
       (!s->viewportSet||(s->viewport[4]==0.f&&s->viewport[5]==1.f)))
        C3D_DepthMap(true,1.f+(float)ddLayer234/2048.f,1.f);
    // GX front faces are clockwise. The screen quarter-turn preserves winding.
    C3D_CullFace(s->cull==1?GPU_CULL_BACK_CCW:s->cull==2?GPU_CULL_FRONT_CCW:GPU_CULL_NONE);
    ddMaterialMeshScope70=(unsigned)(meshFog!=0);
    int ddTexReady70=ddTextureApply(uvScale);ddMaterialMeshScope70=0;
    if(!ddTexReady70){++ddPicaRejected;return -1;}
    if(meshFog)ddApplyCourseFog(&ddFogCurrent);
    if(visible==1&&meshFog&&!ddShellPackedSource&&projection==0&&ddProjectionSlot73){
        if(!ddSourceEqual136(C3D_FVUnif[GPU_VERTEX_SHADER],s->projection)){
            for(int i=0;i<4;i++)p.r[i]=row(s->projection[i]);
            C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,0,&p);
        }
    }else{
        if(visible==1)for(int i=0;i<4;i++)p.r[i]=row(s->projection[i]);
        if(meshFog&&!ddShellPackedSource)ddProjectionCommit73(projection,&p);else C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,projection,&p);
    }
    // Only overwrite fragment alpha when RGB and coverage are independent
    // of it and stage 5 is spare. Otherwise remember passing fragments.
    int force=(ddLowerUI||ddM1Pass!=3)&&!ghost125&&!(ddFadeOpacity&&s->colorWrite&&!ddLowerUI&&!ddM1Pass)&&s->dstEnabled&&s->alphaWrite&&s->pixelFmt==1;
    int source=s->blend[0]==1&&((s->blend[1]&6)==4||(s->blend[2]&6)==4);
    int single=force&&!source&&s->alphaTest==0x700&&s->blend[0]!=2&&ddStagesUsed<6;
    // Only rbDirect175. Stage 0 emits A=255 and stages 1/2 change RGB only.
    // Both 255 and the fixed destination value 235 satisfy GEQUAL 128.
    // Use the existing single-write route, retaining the course stencil bit.
    extern int ddRainbowPlan175;
    const int roadAlpha186=__builtin_expect(ddRainbowPlan175!=0,0)&&
        meshFog&&force&&s->alphaTest==0x680&&s->dstAlpha==235&&s->colorWrite&&
        !s->blend[0]&&!s->earlyZ&&s->depth[0]&&s->depth[1]==3&&s->depth[2]&&
        (kartStencil168==0||kartStencil168==4||kartStencil168==5)&&
        ddTextures.envEnabled==DD_ENV_POS_SECOND_PROJ&&ddStagesUsed==3;
    single|=roadAlpha186;
    replay=force&&!single;
    pixelState(s,single);
    if(ddM1Pass==1){
        rearKinds=0;rect235[0]=42;rect235[1]=72;rect235[2]=-42;rect235[3]=-72;
        if(!ddLowerUI){
        C3D_StencilTest(true,GPU_ALWAYS,0,0x30,0x30);
        C3D_StencilOp(GPU_STENCIL_KEEP,GPU_STENCIL_KEEP,GPU_STENCIL_REPLACE);
        }
        replay=0;C3D_DepthTest(true,GPU_ALWAYS,GPU_WRITE_ALL);
        C3D_AlphaTest(false,GPU_ALWAYS,0);
    }
    if(!ddLowerUI && ddM1Pass==3 && ddM1HalfH>=11 && s->colorWrite){
        unsigned kind=ddM1Item?32:16;
        rearKinds|=kind;if(!meshFog)full235();
        C3D_StencilTest(true,GPU_ALWAYS,kind,0x30,0x30);
        C3D_StencilOp(GPU_STENCIL_KEEP,GPU_STENCIL_KEEP,GPU_STENCIL_REPLACE);
    }else if(!ddLowerUI&&(ddM1Pass==2||ddM1Pass==3)){
        if(!replay)applyStencil168(kartStencil168);
    }
    if(ddDropGlossM1()&&ddTextures.envEnabled){
        // Diffuse only: omit the environment stage, keep texture alpha.
        C3D_TexEnv e;C3D_TexEnvInit(&e);
        if(ddEnvUnit(ddTextures.envEnabled)){
            C3D_TexEnvSrc(&e,C3D_Both,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);
            C3D_TexEnvFunc(&e,C3D_Both,GPU_MODULATE);
        }else C3D_TexEnvSrc(&e,C3D_Both,GPU_PRIMARY_COLOR,0,0);
        C3D_SetTexEnv(0,&e);C3D_TexEnvInit(&e);
        for(int i=1;i<6;i++)C3D_SetTexEnv(i,&e);
        ddForgetTev70();
    }
    return 1;
}
extern void ddFV153(int,C3D_FVec);
static inline void ddLightFV153(int id,float x,float y,float z,float w){ ddFV153(id,FVec4_New(x,y,z,w)); }
static unsigned rgbaReady153;static const unsigned rgba153[256]={0x00000000u,0x3b808081u,0x3c008081u,0x3c40c0c1u,0x3c808081u,0x3ca0a0a1u,0x3cc0c0c1u,0x3ce0e0e1u,0x3d008081u,0x3d109091u,0x3d20a0a1u,0x3d30b0b1u,0x3d40c0c1u,0x3d50d0d1u,0x3d60e0e1u,0x3d70f0f1u,0x3d808081u,0x3d888889u,0x3d909091u,0x3d989899u,0x3da0a0a1u,0x3da8a8a9u,0x3db0b0b1u,0x3db8b8b9u,0x3dc0c0c1u,0x3dc8c8c9u,0x3dd0d0d1u,0x3dd8d8d9u,0x3de0e0e1u,0x3de8e8e9u,0x3df0f0f1u,0x3df8f8f9u,0x3e008081u,0x3e048485u,0x3e088889u,0x3e0c8c8du,0x3e109091u,0x3e149495u,0x3e189899u,0x3e1c9c9du,0x3e20a0a1u,0x3e24a4a5u,0x3e28a8a9u,0x3e2cacadu,0x3e30b0b1u,0x3e34b4b5u,0x3e38b8b9u,0x3e3cbcbdu,0x3e40c0c1u,0x3e44c4c5u,0x3e48c8c9u,0x3e4ccccdu,0x3e50d0d1u,0x3e54d4d5u,0x3e58d8d9u,0x3e5cdcddu,0x3e60e0e1u,0x3e64e4e5u,0x3e68e8e9u,0x3e6cecedu,0x3e70f0f1u,0x3e74f4f5u,0x3e78f8f9u,0x3e7cfcfdu,0x3e808081u,0x3e828283u,0x3e848485u,0x3e868687u,0x3e888889u,0x3e8a8a8bu,0x3e8c8c8du,0x3e8e8e8fu,0x3e909091u,0x3e929293u,0x3e949495u,0x3e969697u,0x3e989899u,0x3e9a9a9bu,0x3e9c9c9du,0x3e9e9e9fu,0x3ea0a0a1u,0x3ea2a2a3u,0x3ea4a4a5u,0x3ea6a6a7u,0x3ea8a8a9u,0x3eaaaaabu,0x3eacacadu,0x3eaeaeafu,0x3eb0b0b1u,0x3eb2b2b3u,0x3eb4b4b5u,0x3eb6b6b7u,0x3eb8b8b9u,0x3ebababbu,0x3ebcbcbdu,0x3ebebebfu,0x3ec0c0c1u,0x3ec2c2c3u,0x3ec4c4c5u,0x3ec6c6c7u,0x3ec8c8c9u,0x3ecacacbu,0x3ecccccdu,0x3ecececfu,0x3ed0d0d1u,0x3ed2d2d3u,0x3ed4d4d5u,0x3ed6d6d7u,0x3ed8d8d9u,0x3edadadbu,0x3edcdcddu,0x3edededfu,0x3ee0e0e1u,0x3ee2e2e3u,0x3ee4e4e5u,0x3ee6e6e7u,0x3ee8e8e9u,0x3eeaeaebu,0x3eececedu,0x3eeeeeefu,0x3ef0f0f1u,0x3ef2f2f3u,0x3ef4f4f5u,0x3ef6f6f7u,0x3ef8f8f9u,0x3efafafbu,0x3efcfcfdu,0x3efefeffu,0x3f008081u,0x3f018182u,0x3f028283u,0x3f038384u,0x3f048485u,0x3f058586u,0x3f068687u,0x3f078788u,0x3f088889u,0x3f09898au,0x3f0a8a8bu,0x3f0b8b8cu,0x3f0c8c8du,0x3f0d8d8eu,0x3f0e8e8fu,0x3f0f8f90u,0x3f109091u,0x3f119192u,0x3f129293u,0x3f139394u,0x3f149495u,0x3f159596u,0x3f169697u,0x3f179798u,0x3f189899u,0x3f19999au,0x3f1a9a9bu,0x3f1b9b9cu,0x3f1c9c9du,0x3f1d9d9eu,0x3f1e9e9fu,0x3f1f9fa0u,0x3f20a0a1u,0x3f21a1a2u,0x3f22a2a3u,0x3f23a3a4u,0x3f24a4a5u,0x3f25a5a6u,0x3f26a6a7u,0x3f27a7a8u,0x3f28a8a9u,0x3f29a9aau,0x3f2aaaabu,0x3f2babacu,0x3f2cacadu,0x3f2dadaeu,0x3f2eaeafu,0x3f2fafb0u,0x3f30b0b1u,0x3f31b1b2u,0x3f32b2b3u,0x3f33b3b4u,0x3f34b4b5u,0x3f35b5b6u,0x3f36b6b7u,0x3f37b7b8u,0x3f38b8b9u,0x3f39b9bau,0x3f3ababbu,0x3f3bbbbcu,0x3f3cbcbdu,0x3f3dbdbeu,0x3f3ebebfu,0x3f3fbfc0u,0x3f40c0c1u,0x3f41c1c2u,0x3f42c2c3u,0x3f43c3c4u,0x3f44c4c5u,0x3f45c5c6u,0x3f46c6c7u,0x3f47c7c8u,0x3f48c8c9u,0x3f49c9cau,0x3f4acacbu,0x3f4bcbccu,0x3f4ccccdu,0x3f4dcdceu,0x3f4ececfu,0x3f4fcfd0u,0x3f50d0d1u,0x3f51d1d2u,0x3f52d2d3u,0x3f53d3d4u,0x3f54d4d5u,0x3f55d5d6u,0x3f56d6d7u,0x3f57d7d8u,0x3f58d8d9u,0x3f59d9dau,0x3f5adadbu,0x3f5bdbdcu,0x3f5cdcddu,0x3f5ddddeu,0x3f5ededfu,0x3f5fdfe0u,0x3f60e0e1u,0x3f61e1e2u,0x3f62e2e3u,0x3f63e3e4u,0x3f64e4e5u,0x3f65e5e6u,0x3f66e6e7u,0x3f67e7e8u,0x3f68e8e9u,0x3f69e9eau,0x3f6aeaebu,0x3f6bebecu,0x3f6cecedu,0x3f6dedeeu,0x3f6eeeefu,0x3f6feff0u,0x3f70f0f1u,0x3f71f1f2u,0x3f72f2f3u,0x3f73f3f4u,0x3f74f4f5u,0x3f75f5f6u,0x3f76f6f7u,0x3f77f7f8u,0x3f78f8f9u,0x3f79f9fau,0x3f7afafbu,0x3f7bfbfcu,0x3f7cfcfdu,0x3f7dfdfeu,0x3f7efeffu,0x3f800000u};
static __attribute__((noinline)) void rgba(int id,unsigned c){
    if(rgbaReady153&&set153&&(unsigned)id<96){
        // A163: identical table bits and first-write semantics to ddFV153.
        // Compare against live SDK words, never a previous material or draw.
        extern unsigned char seen153[96];
        _Static_assert(sizeof(C3D_FVec)==16,"four live float words");
        C3D_FVec *dst=&C3D_FVUnif[GPU_VERTEX_SHADER][id];
        u32 v[4]={rgba153[c>>24],rgba153[(c>>16)&255],rgba153[(c>>8)&255],rgba153[c&255]};
        if(seen153[id]){
            u32 live[4];__builtin_memcpy(live,dst,16);
            if(live[0]==v[0]&&live[1]==v[1]&&live[2]==v[2]&&live[3]==v[3])return;
        }else seen153[id]=1;
        __builtin_memcpy(dst,v,16);C3D_FVUnifDirty[GPU_VERTEX_SHADER][id]=true;return;
    }
    if(rgbaReady153){
        u32 v[4]={rgba153[c>>24],rgba153[(c>>16)&255],rgba153[(c>>8)&255],rgba153[c&255]};
        C3D_FVec fv;__builtin_memcpy(&fv,v,16);ddFV153(id,fv);return;
    }
    ddLightFV153(id,(c&255)/255.f,((c>>8)&255)/255.f,((c>>16)&255)/255.f,(c>>24)/255.f);
}
// Compact state census for the two riders on P1. These are the values
// submitted to Citro3D, not a readback or timing of the PICA hardware.
unsigned ddPlayerScope135,ddHighlight135[12];
static __attribute__((noinline)) void ddInspect135(int hasNormals) {
    const DDTextures *t=&ddTextures;
    if(t->count!=2||t->image[1].fmt!=1||t->image[1].w!=64||t->image[1].h!=64)return;
    const DDImage *im=t->image+1;
    unsigned *z=ddHighlight135;
    unsigned bits=C3D_BoolUnifs[GPU_VERTEX_SHADER];
    // All six locations are in [104,120) after ddPicaResident.
    #define DD_FLAG135(id) ((bits>>(((unsigned)(id)-104u) & 15u))&1u)
    z[0]++;
    z[1]+=t->envEnabled==DD_ENV_WORLD_SECOND;
    z[2]+=DD_FLAG135(reflection);
    z[3]+=DD_FLAG135(needNormal);
    z[4]+=DD_FLAG135(positionProjection77);
    z[5]+=DD_FLAG135(projectSecond);
    z[6]+=DD_FLAG135(shade);
    z[7]+=!!hasNormals;
    z[8]+=(im->min&1)&&im->mag;
    z[9]+=!im->s&&!im->t;
    z[10]+=t->transformed[1]!=0;
    z[11]+=!!DD_FLAG135(baseReflection);
    #undef DD_FLAG135
}
// The bound program can be replaced. Pin only the actual canonical
// boolean IDs, invalidating before any location changes, including errors.
static int ddCanon144;
static __attribute__((noinline)) int ddUniformIDs144(void){
    ddCanon144=projectSecond==104&&shade==106&&reflection==107&&needNormal==108&&baseReflection==109&&
      copyUV==110&&regAlpha==111&&regRGB==112&&vertexMaterial==116&&vertexAmbient==117&&positionProjection77==119?1:-1;
    return ddCanon144;
}
unsigned ddDynamic183;
static int lighting(const DDState *s,int baked183){set153=ddOk153();
 unsigned fps153;__asm__ volatile("vmrs %0,fpscr":"=r"(fps153));
 // Round to nearest, scalar VFP, all traps disabled and IXC already set. Every non-endpoint is positive normal and only IXC could be raised.
 rgbaReady153=set153&&((fps153&0x00f79f10u)==0x10u);
    const DDTextures *t=&ddTextures;
    // Shadow volumes update only alpha and can inherit unrelated RGB lights.
    int alpha=t->channels&&!t->lit[2]&&t->materialReg[2];
    int rgb=t->channels&&!t->lit[0]&&t->materialReg[0];
    int lit=t->channels&&t->lit[0]&&(s->colorWrite||!alpha),env=baked183?0:t->envEnabled;
    // The input ST rows of the three specular materials omit center * Q.
    // Add it in the shader with the same clamped divisor used by the sampler.
    // Other projected draws (including baked UVs) keep their signed Q.
    if(t->envEnabled==DD_ENV_VIEW_SECOND_PROJ || t->envEnabled==DD_ENV_POS_SECOND_PROJ){
        C3D_FVec spec=FVec4_New(0.f,0.f,-1.e16f,0.f);
        ddFV153(metalST259,spec);
    }
    unsigned copy183=!baked183&&t->copyUV;
    int canonical=(ddCanon144?ddCanon144:ddUniformIDs144())>0;
    if(canonical){
        C3D_BoolUnifsDirty[GPU_VERTEX_SHADER]=true;
        C3D_BoolUnifs[GPU_VERTEX_SHADER]=(C3D_BoolUnifs[GPU_VERTEX_SHADER]&~0x180u)|(alpha<<7)|(rgb<<8);
    }else{
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,regAlpha,alpha);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,regRGB,rgb);
    }
    if(alpha||rgb||lit)rgba(material,t->material[0]);
    if(lit){
        unsigned mask=t->lightMask[0];
        // GX permits the lit RGB material and ambient to come from the
        // vertex colour. Donkyrock1 uses the vertex material source.
        if(t->diffuse[0]!=2||(mask&(mask-1))||t->attenuation[0]==0)return -1;
        const DDLight *l=ddLights+(mask?__builtin_ctz(mask):0);
        if(mask&&t->attenuation[0]==1&&l->rgba&&
           (l->a[0]!=1||l->a[1]||l->a[2]||l->k[0]!=1||l->k[1]||l->k[2]))return -1;
        ddLightFV153(lamp,l->pos[0],l->pos[1],l->pos[2],1);
        rgba(diffuse,mask?l->rgba:0);
        rgba(ambient,t->ambient[0]);
    }
    // Preserve all setters and their order, including copyUV and the dirty bit.
    if(!env&&!lit){
        if(canonical){
            C3D_BoolUnifs[GPU_VERTEX_SHADER]=(C3D_BoolUnifs[GPU_VERTEX_SHADER]&~0xb07du)|(!!copy183<<6);
            return 0;
        }
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,positionProjection77,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,projectSecond,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,shade,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,vertexMaterial,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,vertexAmbient,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,reflection,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,baseReflection,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,copyUV,copy183);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,needNormal,false);
        return 0;
    }
#line 252
    if(env){
        ddFV153(envS,row(t->envRows[0]));
        ddFV153(envT,row(t->envRows[1]));
    }
    int posProj=env==DD_ENV_POS_SECOND_PROJ;
    if(posProj)*C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,envQ77,1)=row(t->uv[1]);
    if(env==DD_ENV_VIEW_SECOND_PROJ){
        extern const float *ddParadeQ127;
        static const float viewQ[4]={0,0,1,0};
        *C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,envQ77,1)=row(ddParadeQ127?ddParadeQ127:viewQ);
    }
    if(canonical){
        unsigned second=env==DD_ENV_VIEW_SECOND_PROJ||posProj;
        unsigned active=lit||(env&&!posProj);
        unsigned bits=second|(lit<<2)|((env&&ddEnvUnit(env)==1)<<3)|(active<<4)|
                      ((env&&ddEnvUnit(env)==0)<<5)|((!second&&copy183)<<6)|
                      ((lit&&!t->materialReg[0])<<12)|((lit&&t->ambientVertex[0])<<13)|(posProj<<15);
        C3D_BoolUnifs[GPU_VERTEX_SHADER]=(C3D_BoolUnifs[GPU_VERTEX_SHADER]&~0xb07du)|bits;
        return active;
    }
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,positionProjection77,posProj);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,projectSecond,env==DD_ENV_VIEW_SECOND_PROJ||posProj);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,shade,lit);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,vertexMaterial,lit&&!t->materialReg[0]);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,vertexAmbient,lit&&t->ambientVertex[0]);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,reflection,env&&ddEnvUnit(env)==1);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,baseReflection,env&&ddEnvUnit(env)==0);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,copyUV,(env==DD_ENV_VIEW_SECOND_PROJ||posProj)?false:copy183);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,needNormal,lit||(env&&!posProj));
    return lit||(env&&!posProj);
}
static int drawMesh(const DDMesh*,unsigned,const float(*)[3][4],unsigned,int);
// J232. Include the signed per-instance shell path.
#include "shell_render.inc"
#include "puddle_render.inc"
static unsigned rbRects165;
unsigned long long ddRoad165[8];
#include "rainbow-render149.inc"

extern void *ddClusterArena(unsigned);
static float shoreI8(const unsigned char *p,unsigned x,unsigned y){
    x&=63;y&=63;
    return p[((y>>2)*8+(x>>3))*32+(y&3)*8+(x&7)];
}
// Per-view approximation of GX indirect sampling at original mesh vertices.
// Use frame-owned storage, never mutate a mesh still visible to the GPU.
static const DDMesh *shore107(const DDMesh *,unsigned); static const DDMesh *shoreMesh(const DDMesh *src){
    const DDTextures *t=&ddTextures;
    const DDImage *im=t->image+1;
    if(!im->data||im->fmt!=1||im->w!=64||im->h!=64||im->s!=1||im->t!=1||
       t->gens!=2||!t->copyUV||!t->transformed[0]||!t->transformed[1]||
       t->image[0].fmt!=0||t->image[0].w!=256||t->image[0].h!=256||
       src->vertexCount!=97||src->indexCount!=384||src->indices!=5144||
       src->vertices!=100||src->shapeCount!=1||src->groupCount!=1)return NULL;
    float a=t->uv[0][0],b=t->uvCross[0][0],c=t->uvCross[0][1],d=t->uv[0][1];
    float det=a*d-b*c;
    if(!(det>0.0001f||det<-.0001f))return NULL;
    // GXSetIndTexMtx truncates to signed 10-bit fractional coefficients.
    float du=(d*25.f-b*19.f)/(16384.f*det),dv=(a*19.f-c*25.f)/(16384.f*det);
    unsigned bytes=src->indices+2*src->indexCount;
    DDMesh *dest=ddClusterArena(bytes);
    if(!dest)return src; // low frame memory retains the L variant's direct lookup
    __builtin_memcpy(dest,src,bytes);
    DDMeshVertex *v=(DDMeshVertex*)((unsigned char*)dest+dest->vertices);
    for(unsigned i=0;i<dest->vertexCount;i++){
        float s=v[i].uv[0],h=v[i].uv[1];
        float x=(t->uv[1][0]*s+t->uvCross[1][0]*h+t->uv[1][2])*64-.5f;
        float y=(t->uv[1][1]*h+t->uvCross[1][1]*s+t->uv[1][3])*64-.5f;
        if(!(x>=-65536&&x<=65536&&y>=-65536&&y<=65536))return NULL;
        int l=(int)x,r=(int)y;l-=l>x;r-=r>y;x-=l;y-=r;
        float top=shoreI8(im->data,l,r)*(1-x)+shoreI8(im->data,l+1,r)*x;
        float bot=shoreI8(im->data,l,r+1)*(1-x)+shoreI8(im->data,l+1,r+1)*x;
        float w=top*(1-y)+bot*y-128;
        v[i].uv[0]+=w*du;v[i].uv[1]+=w*dv;
    }
    return dest;
}

// PICA lacks dependent texture reads. Approximate GX displacement at
// original mesh vertices, using each packet's BTK, never mutating shared data.
extern void *ddClusterArena(unsigned);
static inline float ddI8Repeat59(const uint8_t *src,unsigned x,unsigned y){
    x&=63;y&=63;
    return src[((y>>2)*8+(x>>3))*32+(y&3)*8+(x&7)];
}
// PAL outer blast: clamp(2*(Ka+(Ka*(1-Ta))-128)) == 0 for Ka <64.
// Normal race may still write forced destination alpha through stencil: this is NEVER a draw skip.
extern unsigned char ddTailContext92[] __asm__("__C3D_Context");
// J120 libcitro3d 0x43f50c, GPU_TRIANGLES + C3D_UNSIGNED_SHORT only.
// Resolve physical index origin before the SDK state flush just as stock does.
// Buffer, capacity and offset must all be read AFTER the flush.
extern void C3Di_UpdateContext(void);
// Exact J144 libcitro3d C3D_BindProgram current-owner member: +36; no private camera/logic state.
extern const void *const ddDirectCode147;
static shaderProgram_s *ddEntryOwner147;
static shaderInstance_s *ddEntryVertex147;
static int ddOk153(void){shaderProgram_s*l;__builtin_memcpy(&l,ddTailContext92+36,4);return ddProjectionSlot73&&l&&l==ddEntryOwner147&&l->vertexShader==ddEntryVertex147&&!l->geometryShader;}
static inline unsigned ddEntry147(int count){
 static const unsigned short entries[] = {[2]=135,[50]=229,[66]=414,[130]=146,[150]=200,[154]=335,[158]=158,[194]=404,[386]=189,[434]=295,[450]=423,[498]=315};
 unsigned bits=C3D_BoolUnifs[GPU_VERTEX_SHADER],entry;shaderProgram_s *live;
 if(count<24)return 0;
 if(bits<sizeof(entries)/sizeof(entries[0]))entry=entries[bits];else switch(bits){case 4118:entry=356;break;case 32834:entry=414;break;case 32950:entry=249;break;case 33266:entry=281;break;default:return 0;}
 if(!entry)return 0;
 __builtin_memcpy(&live,ddTailContext92+36,4);
 return live&&live==ddEntryOwner147&&live->vertexShader==ddEntryVertex147&&!live->geometryShader?entry:0;
}
extern const C3D_BufInfo *ddInputFind155(const DDMesh*);
unsigned ddRacerInputScope155;static unsigned hits156,refs156;
static const C3D_BufInfo* selected156;static const void *original156;static u32 restoreOffset156;
typedef struct{const C3D_BufInfo*before;const void*prior;} Save156;
static void pop156(Save156*x){selected156=x->before;original156=x->prior;}
static int enter156(unsigned entry){
 if(!selected156||(entry!=158&&entry!=200)||!ddOk153())return 0;
#ifdef EXPERIMENT_WITNESS156
 extern unsigned qaMode153;if(!qaMode153)return 0;
#endif
 const u32*c=__builtin_assume_aligned(ddTailContext92,8);
 if(c[10]!=0xd7b7dfu||c[11]!=0x5fc00000u||c[12]!=0x543210||c[13]||c[14]!=6||c[16]!=0x18000000||c[17]!=1||c[19]!=0x543210||c[20]!=(6u<<28|52u<<16))return 0;
 const u32 phys=osConvertVirtToPhys(original156);if(phys<0x18000000||c[18]!=phys-0x18000000)return 0;
 restoreOffset156=c[18];return 1;
}
static __attribute__((always_inline)) inline void write156(u32*d,u32 fmt,u32 hi,u32 off,u32 perm,u32 stride){
 d[0]=fmt;d[1]=0x801f0201u;d[2]=hi;d[3]=0;
 d[4]=off;d[5]=0x802f0203u;d[6]=perm;d[7]=stride;
}

#include "core157.h"
extern unsigned cSerial157,budget157,cutStats157[16];extern void ddOpenCourse157(const DDMesh*),ddCloseCourse157(void);extern Bin157*ddCourseBin157(const DDMesh*,const DDMesh*,unsigned);
unsigned ddScope157;static Bin157*active157;static const void*source157;
typedef struct{Bin157*b;const void*p;} Save157;static void pop157(Save157*d){active157=d->b;source157=d->p;}
static void cutEmit157(unsigned,int*,const void**,u32,u32*);
static __attribute__((noinline,noclone)) void ddCmd120(int count,const void *idx){
    _Static_assert(GPU_TRIANGLES==0 && C3D_UNSIGNED_SHORT==1 && sizeof(u32)==4,"J120 draw ABI");
    u32 physical=osConvertVirtToPhys(idx),origin;
    __builtin_memcpy(&origin,ddTailContext92+64,4);
    if(physical<origin)return;
    extern void ddContext143(void) __attribute__((weak));
    ddSparseGate153=(set153!=0);if(ddContext143)ddContext143();else C3Di_UpdateContext();ddSparseGate153=0;
    u32 offset=(physical-origin)|0x80000000u;
    static const u32 packet[30]={
      0x300,0x2025e,1,0xf025f,0,0xf0227,0,0xf0228,0,0xf022a,
      0x100,0x20229,0x100,0x20253,0,0x10245,1,0xf022f,1,0x10245,
      0,0x20229,0,0x20253,1,0xf0231,0,0x8025e,0,0x8025e
    };
    u32 *dst=gpuCmdBuf,at=gpuCmdBufOffset,cap=gpuCmdBufSize;
    uintptr_t addr=(uintptr_t)dst;
    u32 lim=addr-OS_FCRAM_VADDR<OS_FCRAM_SIZE?OS_FCRAM_VADDR+OS_FCRAM_SIZE:
        (addr-OS_OLD_FCRAM_VADDR<OS_OLD_FCRAM_SIZE?OS_OLD_FCRAM_VADDR+OS_OLD_FCRAM_SIZE:0);
    if(lim && !(addr&3u) && cap<=(lim-addr)/4u && at<=cap && cap-at>=30u){
        _Static_assert(GPUREG_VSH_ENTRYPOINT==0x2ba,"pinned vertex entry register");
        // Bracket exactly this draw. State was flushed before the buffer was inspected.
        // If these four extra words do not fit, retain the ordinary 30-word draw.
        unsigned entry=cap-at>=34u?ddEntry147(count):0;if(active157)cutEmit157(entry,&count,&idx,origin,&offset);
 int pack=cap-at>=50u&&enter156(entry);if(pack){const u32*packed=(const u32*)selected156;
 write156(dst+at,0x000d5a6b,0x5fe00000,packed[2],packed[3],packed[4]);at+=8;entry=450;
 #ifdef EXPERIMENT_WITNESS156
 extern unsigned qaMode153;if(qaMode153==2)entry=158;
 #endif
 ++hits156;refs156+=count;}
        if(entry){dst[at]=0x7fff0000u|entry;dst[at+1]=0x000f02bau;at+=2;}
        const u32 *src=packet;u32 *out=dst+at;
        // Both pointers are word-aligned. Copy exactly 30 words, then patch
        // the two variable words before publishing the completed packet.
        __asm__ volatile(
            ".rept 5\n\t"
            "ldmia %0!,{r0-r3,r4,r5}\n\t"
            "stmia %1!,{r0-r3,r4,r5}\n\t"
            ".endr"
            : "+&r"(src),"+&r"(out) : : "r0","r1","r2","r3","r4","r5","memory");
        dst[at+4]=offset; dst[at+6]=(u32)count;
        __asm__ volatile("":::"memory");
        if(entry){dst[at+30]=0x7fff0000u;dst[at+31]=0x000f02bau;}
        __asm__ volatile("":::"memory");
        unsigned done=at+30+(entry?2:0);if(pack){write156(dst+done,0x00d7b7df,0x5fc00000,restoreOffset156,0x543210,6u<<28|52u<<16);done+=8;}gpuCmdBufOffset=done;
    }else{
        // Exactly the same stream through the ordinary single-write wrappers.
        for(unsigned i=0;i<30;i+=2){
            u32 x=i==4?offset:i==6?(u32)count:packet[i];
            GPUCMD_Add(packet[i+1],&x,1);
        }
    }
    u32 flags;
    __builtin_memcpy(&flags,ddTailContext92+32,4);
    flags|=2u;
    __builtin_memcpy(ddTailContext92+32,&flags,4);
    unsigned *t=P186;++t[1];t[2]+=(unsigned)count;
}
#line 322
static inline unsigned ddTailWord92(unsigned off){unsigned x;__builtin_memcpy(&x,ddTailContext92+off,4);return x;}
static inline int ddTailPass92(const C3D_TexEnv*e){return e->srcAlpha==GPU_TEVSOURCES(GPU_PREVIOUS,0,0)&&e->opAlpha==0&&e->funcAlpha==GPU_REPLACE&&e->scaleAlpha==GPU_TEVSCALE_1;}
static __attribute__((noinline)) int ddBlastSolidAlpha92(const DDMesh*m,unsigned sh,const DDTextures*t,const DDState*s){
    if(sh||t->waveShape||m->shapeCount!=2||m->groupCount!=2||m->vertexCount!=506||m->indexCount!=792||
       !s||!s->colorWrite||s->colorWrite!=1||s->alphaWrite>1||s->dstEnabled>1||s->pixelFmt>1||
       s->cull!=2||s->alphaTest!=0x700u||s->depth[0]!=1||s->depth[1]!=3||s->depth[2]||
       s->blend[0]!=1||s->blend[1]!=4||s->blend[2]!=5||s->blend[3]!=3||t->channels||t->count!=1||t->gens!=2||
       !t->copyUV||t->envEnabled||t->indCount||t->uiValid3||t->sourceMesh||t->waveMesh||ddFogCurrent.type||
       t->tev[0].badRGB!=DD_RGB_INDIRECT_K0_C0||t->tev[0].coord||t->tev[0].map||
       t->image[0].fmt!=3||t->image[0].w!=64||t->image[0].h!=64||!t->image[0].data||
       t->uv[0][0]!=2.f||t->uv[0][1]!=3.f||t->uv[1][0]!=2.f||t->uv[1][1]!=4.f||
       t->uvCross[0][0]||t->uvCross[0][1]||t->uvCross[1][0]||t->uvCross[1][1])return 0;
    const DDMeshShape*r=(const DDMeshShape*)((const unsigned char*)m+m->shapes);
    const DDMeshGroup*g=(const DDMeshGroup*)((const unsigned char*)m+m->groups);
    if(r->first||r->count!=1||g->first||g->count!=648||g->kind||g->used!=1||g->slots!=1||g->matrices[0])return 0;
    unsigned ka=t->konst[0]>>24;
    if(ka>=64)return 0;
    const C3D_TexEnv *e=(const C3D_TexEnv*)(ddTailContext92+0x124);
    _Static_assert(sizeof(C3D_TexEnv)==20,"Citro3D 1.7.1 environment stride");
    if(e[0].srcAlpha!=GPU_TEVSOURCES(GPU_CONSTANT,GPU_TEXTURE0,0)||e[0].funcAlpha!=GPU_MODULATE||
       e[0].opAlpha!=GPU_TEVOPERANDS(0,GPU_TEVOP_A_ONE_MINUS_SRC_ALPHA,0)||e[0].scaleAlpha!=GPU_TEVSCALE_1||
       (e[0].color>>24)!=ka||!ddTailPass92(e+1)||
       e[2].srcAlpha!=GPU_TEVSOURCES(GPU_PREVIOUS,GPU_CONSTANT,0)||e[2].funcAlpha!=GPU_ADD_SIGNED||
       e[2].opAlpha||e[2].scaleAlpha!=GPU_TEVSCALE_2||(e[2].color>>24)!=ka||
       !ddTailPass92(e+3)||!ddTailPass92(e+4)||!ddTailPass92(e+5))return 0;
    unsigned force=s->dstEnabled&&s->alphaWrite&&s->pixelFmt==1;
    unsigned mask=GPU_WRITE_RED|GPU_WRITE_GREEN|GPU_WRITE_BLUE;
    if(!force&&s->alphaWrite&&s->pixelFmt==1)mask|=GPU_WRITE_ALPHA;
    unsigned a=GPU_SRC_ALPHA,b=GPU_ONE_MINUS_SRC_ALPHA;
    if((unsigned)replay!=force||ddTailWord92(0xfc)!=(1u|((unsigned)GPU_LEQUAL<<4)|(mask<<8))||
       (ddTailWord92(0xd8)&0xff00)!=0x100||ddTailWord92(0x104)!=((a<<16)|(b<<20)|(a<<24)|(b<<28)))return 0;
    unsigned st=ddTailWord92(0xf4),op=ddTailWord92(0xf8);
    if(force){if(st!=(0x01010101u|((unsigned)GPU_ALWAYS<<4))||op!=((unsigned)GPU_STENCIL_REPLACE<<8))return 0;}
    else if((st&1)||op)return 0;
    return 1;
}
static __attribute__((noinline)) const void *ddBlastTailCopy92(const DDMesh*m,const void*src){
    const unsigned bytes=m->vertexCount*sizeof(DDMeshVertex);
    void*dst=ddClusterArena(bytes);if(!dst)return src;
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__)
    _Static_assert(sizeof(DDMeshVertex)==52,"pinned race blast vertex");
    if(bytes==26312&&!(((uintptr_t)src|(uintptr_t)dst)&3u)){
        const unsigned char *p=src;unsigned char *q=dst;unsigned n=411;
        // 411 x 64 + 8 == 506 x 52. Bit transport only, no FP arithmetic.
        __asm__ volatile("1: vldmia %0!,{s0-s15}\n vstmia %1!,{s0-s15}\n subs %2,%2,#1\n bne 1b"
          : "+&r"(p),"+&r"(q),"+&r"(n) :: "d0","d1","d2","d3","d4","d5","d6","d7","cc","memory");
        __builtin_memcpy(q,p,8);return dst;
    }
#endif
    __builtin_memcpy(dst,src,bytes);return dst;
}
static __attribute__((noinline)) const void *ddIndirectVertices59(const DDMesh *mesh,const void *vertices){
    const DDTextures *t=&ddTextures;
    const DDImage *warp=t->image+1;
    if(!warp->data||warp->w!=64||warp->h!=64||warp->fmt!=1||
       !mesh->vertexCount||mesh->vertexCount>65536)return vertices;
    const float *base=t->uv[0],*uv=t->uv[1],*cross=t->uvCross[1];
    if(!base[0]||!base[1])return vertices;
    DDMeshVertex *dst=ddClusterArena(mesh->vertexCount*sizeof(*dst));
    if(!dst)return vertices; // Frame arena exhausted: keep the two animated layers.
    // MAT3 .00701904296875 quantizes to 7/1024. Exponent 4,
    // GX indirect units 1/8 texel. Undo the base scale before the VS.
    const float ds=(7.f*16/(1024*8*64))/base[0],dt=(7.f*16/(1024*8*64))/base[1];
    for(unsigned i=0;i<mesh->vertexCount;i++){
        DDMeshVertex *v=dst+i;*v=((const DDMeshVertex*)vertices)[i];
        float s=v->uv[0],h=v->uv[1];
        float x=(s*uv[0]+h*cross[0]+uv[2])*64-.5f,y=(h*uv[1]+s*cross[1]+uv[3])*64-.5f;
        if(!(x>=-65536&&x<=65536&&y>=-65536&&y<=65536))continue;
        int a=(int)x,b=(int)y;a-=a>x;b-=b>y;x-=a;y-=b;
        const uint8_t *src=warp->data;
        float lo=ddI8Repeat59(src,a,b)*(1-x)+ddI8Repeat59(src,a+1,b)*x;
        float hi=ddI8Repeat59(src,a,b+1)*(1-x)+ddI8Repeat59(src,a+1,b+1)*x;
        float delta=lo*(1-y)+hi*y-128;
        v->uv[0]+=ds*delta;v->uv[1]+=dt*delta;
    }
    return dst;
}
// Ordinary one-stream vertex input descriptor only. Does not read, copy, flush or cache vertex bytes.
// Keep original upload, draw/index/cache-trigger order, including recycled dynamic pointers.
C3D_BufInfo *ddBufLive75;
static const void *ddBufVertex75;
static __attribute__((noinline)) int ddBufMatch75(const void *vertex,unsigned stride) {
 _Static_assert(sizeof(C3D_BufInfo)==152 && sizeof(C3D_BufCfg)==12 &&
  __builtin_offsetof(C3D_BufInfo,buffers)==8 && __builtin_offsetof(C3D_BufCfg,flags)==4,"pinned SDK layout");
 const C3D_BufInfo*b=ddBufLive75;
 if(!b||vertex!=ddBufVertex75)return 0;
 const u32 phys=osConvertVirtToPhys(vertex);
 if(phys<0x18000000u || b->base_paddr!=0x18000000u || b->bufCount!=1 || b->buffers[0].offset!=phys-0x18000000u ||
 b->buffers[0].flags[0]!=0x543210u || b->buffers[0].flags[1]!=(6u<<28 | stride<<16))return 0;
 // Hardware emits all 12 buffer rows, even when bufCount==1.
 // Never skip the original init if padding/inactive rows were changed by a foreign setter.
 unsigned live=0;
 #pragma GCC unroll 11
 for(unsigned i=1;i<12;i++)
  live|=b->buffers[i].offset|b->buffers[i].flags[0]|b->buffers[i].flags[1];
 return live==0;
}
static __attribute__((noinline)) int ddBufCommit75(C3D_BufInfo *buf,const void *vertex,unsigned stride,int ordinary) {
 int slot=BufInfo_Add(buf,vertex,stride,6,0x543210u);
 ddBufLive75=(ordinary&&slot==0)?buf:0;
 ddBufVertex75=vertex;return slot;
}

// Static Luigi course index ranges only. Does not reorder triangles, change data, shader, pass, or resource ownership.
#include <stdlib.h>
typedef struct {float lo[3],hi[3];} DdLBox;
typedef struct {const DDMesh *mesh;unsigned begin[65],counts[64];DdLBox b[];} DdLCourse;
static DdLCourse *ddLDb;
#include "wario_qual.inc"
unsigned ddLuigiScope78;
static unsigned ddLfp78(void){unsigned f;__asm__ volatile("vmrs %0,fpscr":"=r"(f));return f;}
static void ddLrestore78(unsigned f){__asm__ volatile("vmsr fpscr,%0"::"r"(f):"memory");}
static int ddLok78(float x,float lim){return __builtin_isfinite(x)&&x>=-lim&&x<=lim;}

// J209. Only the registered main course and immutable single-matrix packets.
// Keep source order, including depth/alpha replay. Cells enclose all vertices
// of their members. A hash collision merely expands the conservative bound.
typedef struct {
 // wcCells217. One course-owned block, with dense bounds in insertion order.
 DdLBox *boxes;
 unsigned valid, camera, wcCells217;
 unsigned short num,at[64],step[64],last[64];
 unsigned char *visible,*cellFlags227,light[64];
 float v[3][4],p[4][4];
 unsigned short *scratch, map[];
} Cells209;
static Cells209 *cells209;
// PC partitions only select which triangles share a bound. Every bound is
// reconstructed from the live vertices, including any modified courses.
typedef struct {unsigned first;unsigned short count,runs;unsigned light;} Shape229;
typedef struct {
 unsigned shapes,vertices,indices,cells,runs;
 const Shape229 *shape;
 const unsigned short *stream;
} Plan229;
#include "tables/course_cells.inc"
#line 4538

unsigned ddOffline229[5]; // loaded plan, cells, runs, camera passes, strips
// J230 static course optimization. Immutable tables contain only vertex references.
typedef struct{uint16_t run,n;}Patch230;
typedef struct{uint16_t shape,cull,n,at;}High230;
typedef struct{short x,y,z,X,Y,Z;uint16_t at;}Box230;
typedef struct{
 unsigned bytes,sig,bytes2,sig2,changes,high,wire;
 const Patch230*patch; const uint16_t*ix;const High230*overview;
 const Box230*box;const uint16_t*bin,*hide;
}Table230;
#include "tables/course_lod.inc"
#line 14250

_Static_assert(sizeof tables230/sizeof *tables230==sizeof plans229/sizeof *plans229,"course order");
static const Table230*scene230;
static float corners230[8][384][3] __attribute__((aligned(32)));
static uint16_t*overview230;
static uint16_t varied230[512];
static unsigned count230,cull230,high230,far230;
static unsigned alt230[4096];
static unsigned char sel230[1536];
unsigned ddStats230[7]; // plan, compatible views, PVS hits, cells hidden, LOD views, wire views, overview draws
// J232 spiral only. No runtime map or material passes added.
// J231. Static course only. Row 0 in ddZone231 means that the camera is not eligible.
unsigned ddStats231[7],ddZone231;
typedef struct {float g[8];unsigned count;const unsigned short*keep;} Row231;
#include "tables/checkpoint_visibility.inc"
#line 15947

static __attribute__((noinline)) const Row231* pick231(unsigned cells,const float v[3][4]){
 unsigned sector=ddZone231-1,id=ddStats230[0]-1;
 if(!ddScope157||ddM1Pass||id>=sizeof(index231)/sizeof(index231[0])||
    sector>=index231[id].count||cells!=index231[id].cells)return NULL;
 ddStats231[0]++;
 const Row231*r=index231[id].rows+sector;
 if(!r->count){ddStats231[4]++;return NULL;}
 const float*g=r->g;
 float angle=v[2][0]*g[4]+v[2][1]*g[5]+v[2][2]*g[6];
 if(!(angle>g[7])){ddStats231[5]++;return NULL;}
 float d2=0;
 for(unsigned i=0;i<3;i++){
  float d=v[0][i]*v[0][3]+v[1][i]*v[1][3]+v[2][i]*v[2][3]+g[i];
  if(i==1&&__builtin_fabsf(d)>=1650.f){ddStats231[6]++;return NULL;}
  d2+=d*d;
 }
 if(!(d2<g[3])){ddStats231[6]++;return NULL;}
 ddStats231[1]++;ddStats231[2]+=cells;ddStats231[3]+=cells-r->count;
 return r;
}
// Checkpoint filtering precedes PVS, wire and LOD selection. One ramp per
// physical cell, not per alias, shape or invocation of the course renderer.
unsigned ddEpoch268,ddCellStats268[9];
static struct {
 const Row231 *row;
 unsigned tick,live,active,partial;
 unsigned char target[384],weight[384];
} cp268;
enum { Steps268=8 };
static void clear268(void){
 __builtin_memset(&cp268,0,sizeof cp268);
 __builtin_memset(ddCellStats268,0,sizeof ddCellStats268);
}
static __attribute__((noinline)) int advance268(const Row231*r,unsigned n){
 if(!cp268.live){
  __builtin_memset(cp268.weight,Steps268,n);
  cp268.live=1;cp268.tick=ddEpoch268-1;
  cp268.row=NULL;cp268.active=0;
 }
 if(r!=cp268.row){
  cp268.row=r;cp268.active=1;
  __builtin_memset(cp268.target,r?0:Steps268,n);
  if(r)for(unsigned j=0;j<r->count;++j)cp268.target[r->keep[j]]=Steps268;
  ++ddCellStats268[0];
 }
 if(cp268.tick!=ddEpoch268&&cp268.active){
  cp268.tick=ddEpoch268;
  unsigned partial=0;
  for(unsigned i=0;i<n;i++){
   unsigned a=cp268.weight[i],b=cp268.target[i];
   a+=a<b;a-=a>b;
   cp268.weight[i]=a;partial+=a!=b;
  }
  cp268.active=partial!=0;
  ddCellStats268[1]+=cp268.active;
 }
 return cp268.active;
}

static void clear230(void){
 clear268();
 ddZone231=0;__builtin_memset(ddStats231,0,sizeof ddStats231);
 if(overview230){linearFree(overview230);overview230=NULL;}
 scene230=NULL;count230=high230=far230=0;
 __builtin_memset(ddStats230,0,sizeof ddStats230);
}
void ddBind230(const void*src,unsigned size){
 Cells209*d=cells209;
 if(!src||!d||d->num>384||!ddOffline229[0]||scene230)return;
 const Table230*t=tables230+ddOffline229[0]-1;
 if(!size||(size&3)||(size!=t->bytes&&size!=t->bytes2))return;
 unsigned h=2166136261u;
 for(unsigned k=0;k<size;k+=4){
  unsigned x;__builtin_memcpy(&x,(const char*)src+k,4);h=(h^x)*16777619u;
 }
 if(!((size==t->bytes&&h==t->sig)||(size==t->bytes2&&h==t->sig2)))return;
 // Only the registered immutable BMD, including MAT3, can activate the tables.
 // Expand the eight extreme vertices once per track, never per draw.
 for(unsigned c=0;c<8;c++)for(unsigned i=0;i<d->num;i++)for(unsigned j=0;j<3;j++)
  corners230[c][i][j]=(c&(1<<j))?d->boxes[i].hi[j]:d->boxes[i].lo[j];
 __builtin_memset(sel230,0,sizeof sel230);
 unsigned offset=0;
 for(unsigned i=0;i<t->changes;i++){
  unsigned k=t->patch[i].run,n=t->patch[i].n;
  unsigned id=d->map[2*k];
  if(n==65535){d->map[2*k]=1024+id;continue;}
  if(!sel230[id]){varied230[count230++]=id;sel230[id]=1;}
  d->map[2*k]=id+512;alt230[k]=(n<<16)|32768|offset;offset+=n;
 }
 if(t->high){
  const High230*last=t->overview+t->high-1;
  unsigned bytes=2*(last->at+last->n),cap=(bytes+127)&~127u;
  if(linearSpaceFree()>cap+512*1024)overview230=linearMemAlign(cap,128);
  if(overview230){
   __builtin_memcpy(overview230,t->ix,bytes);
   if(R_FAILED(GSPGPU_FlushDataCache(overview230,cap))){linearFree(overview230);overview230=NULL;}
  }
 }
 scene230=t;d->valid=0;d->visible=sel230;ddStats230[0]=ddOffline229[0];
}
static float dot230(const float*a,const float*b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
static const unsigned short *find230(const Table230*t,const float*e){
 if(!t->bin)return NULL;
 int x=(int)(e[0]*(1.f/8)),y=(int)(e[1]*(1.f/8)),z=(int)(e[2]*(1.f/8));
 unsigned b=((unsigned)x>>9)&63;
 for(unsigned i=t->bin[b];i<t->bin[b+1];i++){
  const Box230*q=t->box+t->bin[i];
  if(x>q->x&&x<q->X&&y>q->y&&y<q->Y&&z>q->z&&z<q->Z)return t->hide+q->at;
 }
 return NULL;
}
static __attribute__((noinline)) void select230(Cells209*d,const float p[4][4],const float v[3][4]){
 const Table230*t=scene230;
 high230=far230=0;
 float eye[3]={0},f=0;
 int wire=0;
 // Inverse of a right-handed rigid view. Includes the ship's rotation.
 // J235 lens. The new depth row preserves the original lateral lens.
 // Rear view has a separate camera. Never feed it main-view sectors.
 int rear235=ddM1Pass==2&&!ddLowerUI;
 int ok=ddScope157&&(!ddM1Pass||rear235)&&p[0][0]>.67f&&p[1][1]>.8f&&
   p[0][1]==0&&p[0][2]==0&&p[0][3]==0&&p[1][0]==0&&p[1][2]==0&&p[1][3]==0&&
   p[2][0]==0&&p[2][1]==0&&p[2][2]<=0&&p[2][2]>-.01f&&p[2][3]<0&&
   (p[2][3]>=-30||(__builtin_fabsf(p[2][3]+8000000.f/199960.f)<.001f&&
    __builtin_fabsf(p[2][2]+40.f/199960.f)<1.e-8f));
 for(int i=0;ok&&i<3;i++){
  ok=__builtin_fabsf(dot230(v[i],v[i])-1.f)<.00005f&&__builtin_fabsf(dot230(v[i],v[(i+1)%3]))<.00005f;
  eye[i]=-(v[0][i]*v[0][3]+v[1][i]*v[1][3]+v[2][i]*v[2][3]);
 }
 if(ok){
  const float cross[3]={v[0][1]*v[1][2]-v[0][2]*v[1][1],v[0][2]*v[1][0]-v[0][0]*v[1][2],v[0][0]*v[1][1]-v[0][1]*v[1][0]};
  ok=dot230(cross,v[2])>.9998f;
 }
 if(ok){
  if(!rear235)ddStats230[1]++;
  const unsigned short*mask=rear235?NULL:find230(t,eye);
  if(mask){
   ddStats230[2]++;
   for(unsigned k=1;k<=mask[0];k++){
    unsigned cell=mask[k];ddStats230[3]+=!!d->visible[cell];d->visible[cell]=0;
   }
  }
  f=p[0][0]*200.f;if(f<p[1][1]*120.f)f=p[1][1]*120.f;
  if(!rear235&&t->wire&&eye[1]>17000.f&&eye[1]<25800.f){
   float r=eye[0]*eye[0]+eye[2]*eye[2];
   wire=r>21800.f*21800.f&&r>(115.f*f)*(115.f*f);
   if(wire)ddStats230[5]++;
  }
  high230=!rear235&&t->high&&eye[0]>0&&eye[0]<16000&&eye[1]>29000&&eye[1]<46000&&eye[2]>27500&&eye[2]<31000&&
     __builtin_fabsf(p[0][0]-.96027f)<.0002f&&__builtin_fabsf(p[1][1]-1.30323f)<.0002f&&v[2][1]>.50f;
 }
 if(t->wire){
  if(wire)__builtin_memset(sel230+1024,0,d->num);
  else __builtin_memcpy(sel230+1024,sel230,d->num);
 }
 // Compare closest camera-space depth against focal length in 400x240 pixels.
 const float cutoff=-(f*94.f+800.f);
 for(unsigned i=0;i<count230;i++){
  unsigned id=varied230[i];unsigned char a=sel230[id];
  if(ok&&a){
   const DdLBox*b=d->boxes+id;
   float z=v[2][3];
   for(int k=0;k<3;k++)z+=v[2][k]*(v[2][k]>0?b->hi[k]:b->lo[k]);
   if(z<cutoff){a=4;far230=1;}
  }
  sel230[512+id]=a;
 }
 if(!rear235)ddStats230[4]+=far230;
}
// Each immutable run stores its selector then exclusive index end. Read only
// the selector until a transition. Merge all consecutive original intervals.
// Selector 4 emits the optional LOD range prepacked in alt230. All lengths
// are in indices. This loop is used only for verified J230 non-light groups.
static __attribute__((noinline)) unsigned walk230(const uint16_t*base,const uint16_t*run,const uint16_t*end,uint16_t**dst){
 unsigned acc=0,word,first=0,prev=0;
 uint16_t*out=*dst;
 const uint16_t*begin=run;
 __asm__ volatile(
 "1: ldrh %[w],[%[r]],#4\n"
 "ldrb %[w],[%[vis],%[w]]\n"
 "cmp %[w],%[prev]\n"
 "bne 3f\n"
 "2: cmp %[r],%[end]\n"
 "blo 1b\n"
 "cmp %[prev],#0\n"
 "beq 6f\n"
 "ldrh %[w],[%[r],#-2]\n"
 "sub %[w],%[w],%[first]\n"
 "add %[n],%[n],%[w]\n"
 "orr %[w],%[first],%[w],lsl #16\n"
 "str %[w],[%[out]],#4\n"
 "b 6f\n"
 "3: cmp %[prev],#0\n"
 "beq 4f\n"
 "ldrh %[prev],[%[r],#-6]\n"
 "sub %[prev],%[prev],%[first]\n"
 "add %[n],%[n],%[prev]\n"
 "orr %[prev],%[first],%[prev],lsl #16\n"
 "str %[prev],[%[out]],#4\n"
 "4: cmp %[w],#4\n"
 "beq 5f\n"
 "mov %[prev],%[w]\n"
 "sub %[w],%[r],#4\n"
 "cmp %[w],%[begin]\n"
 "beq 2b\n"
 "ldrh %[first],[%[r],#-6]\n"
 "b 2b\n"
 "5: sub %[w],%[r],%[base]\n"
 "sub %[w],%[w],#4\n"
 "ldr %[w],[%[alt],%[w]]\n"
 "mov %[prev],#0\n"
 "adds %[n],%[n],%[w],lsr #16\n"
 "cmp %[w],#65536\n"
 "strhs %[w],[%[out]],#4\n"
 "b 2b\n"
 "6:\n"
 :[w]"=&r"(word),[first]"+&r"(first),[prev]"+&r"(prev),[n]"+&r"(acc),[out]"+&r"(out),[r]"+&r"(run)
 :[base]"r"(base),[begin]"r"(begin),[end]"r"(end),[vis]"r"(sel230),[alt]"r"(alt230)
 :"memory","cc");
 *dst=out;return acc;
}

static int make229(const DDMesh*m,const DDMeshGroup*groups,const DDMeshShape*s,const DDMeshVertex*v,const uint16_t*ix){
 const Plan229 *p=NULL;
 for(unsigned i=0;i<sizeof(plans229)/sizeof(*plans229);i++){
  const Plan229*t=plans229+i;
  if(t->shapes==m->shapeCount&&t->vertices==m->vertexCount&&t->indices==m->indexCount){p=t;break;}
 }
 if(!p)return 0;
 unsigned largest=0;
 for(unsigned j=0;j<p->shapes;j++){
  const DDMeshGroup*g=groups+s[j].first;
  const Shape229*q=p->shape+j;
  if(g->first!=q->first||g->count!=q->count)return 0;
  if(!q->runs)continue;
  if(g->kind||g->used!=1||g->slots!=1||g->matrices[0]!=0)return 0;
  if(!q->light&&ddLDb->counts[j]!=q->count)return 0;
  if(g->count>largest)largest=g->count;
 }
 if(!largest||largest>=32768||p->runs>=4096)return 0;
 unsigned span=2*p->runs,cap=p->cells;
 Cells209*d=calloc(1,sizeof(*d)+2*(span+((largest+1u)&~1u))+cap*(sizeof(DdLBox)+2));
 if(!d)return 0;
 d->scratch=d->map+span;
 d->boxes=(void*)(d->scratch+((largest+1u)&~1u));
 d->visible=(void*)(d->boxes+cap);d->cellFlags227=d->visible+cap;
 d->num=cap;d->wcCells217=1;
 for(unsigned i=0;i<cap;i++)d->boxes[i]=(DdLBox){{131073,131073,131073},{-131073,-131073,-131073}};
 unsigned k=0;
 for(unsigned j=0;j<p->shapes;j++){
  const Shape229*q=p->shape+j;if(!q->runs)continue;
  d->light[j]=q->light;d->step[j]=12;d->at[j]=k*2;
  unsigned at=0;
  for(unsigned u=0;u<q->runs;u++,k++){
   unsigned code=p->stream[k],cell=code&511u,last=at+3*(code>>9);
   if(last>q->count||cell>=cap)goto bad;
   d->map[k*2]=cell;d->map[k*2+1]=last;
   d->cellFlags227[cell]|=q->light;
   DdLBox*box=d->boxes+cell;
   for(;at<last;at++){
    unsigned h=ix[q->first+at];
    if(h>=m->vertexCount||v[h].pos[3]!=0)goto bad;
    for(unsigned r=0;r<3;r++){
     float x=v[h].pos[r];if(!ddLok78(x,131072.f))goto bad;
     if(x<box->lo[r])box->lo[r]=x;
     if(x>box->hi[r])box->hi[r]=x;
    }
   }
  }
  if(at!=q->count)goto bad;
  d->last[j]=k*2;
 }
 ddOffline229[0]=1+(unsigned)(p-plans229);ddOffline229[1]=cap;ddOffline229[2]=k;
 cells209=d;return 1;
bad:
 free(d);return 0;
}
static void make209(const DDMesh*m,const DDMeshGroup*groups,const DDMeshShape*s,const DDMeshVertex*v,const uint16_t*ix){
 if(make229(m,groups,s,v,ix))return;
 unsigned size=0,largest=0;
 int full=m->vertexCount==18387&&m->indexCount==35308&&m->shapeCount==16;
 int lite=m->vertexCount==13940&&m->indexCount==26004&&m->shapeCount==13;
 for(unsigned j=0;j<m->shapeCount;j++){
  const DDMeshGroup*g=groups+s[j].first;
  if(g->count>65535)return;
  // Two halfwords per run. Shape 7 may use six indices per group.
  size+=2*((g->count+11)/12);
  if(j==7&&(full||lite))size+=2*((g->count+11)/12);
  if(g->count>largest)largest=g->count;
 }
 if(!largest||size>65535)return;
 // Use the larger table in both Colosseum variants. Mark every cell
 // containing a lamp or beam, including hash aliases, for the depth test.
 // The transient hash table is overlaid on the scratch area after registration.
 unsigned cap217=(full||lite)?1024:512, scratch217=largest>3*cap217?largest:3*cap217;
 unsigned start217=(size+1)&~1u;
 Cells209*d=calloc(1,sizeof(*d)+2*(start217+scratch217)+cap217*(sizeof(DdLBox)+2)+4);if(!d)return;
 d->wcCells217=full||lite;
 d->scratch=d->map+start217;unsigned k=0;
 unsigned *keys217=(void*)d->scratch;
 unsigned short *ids217=(void*)(keys217+cap217);
 d->boxes=(void*)(d->scratch+((scratch217+1)&~1u));
 d->visible=(void*)(d->boxes+cap217);d->cellFlags227=d->visible+cap217;
 for(unsigned j=0;j<m->shapeCount;j++){
  const DDMeshGroup*g=groups+s[j].first;
  if(g->kind||g->used!=1||g->slots!=1||g->matrices[0]!=0)continue;
  int beam=j==7&&((full&&g->first==21638&&g->count==792)||(lite&&g->first==17816&&g->count==300));
  int lamp=j==8&&full&&g->first==22430&&g->count==924;
  if(!g->count||(!beam&&ddLDb->counts[j]!=g->count))continue;
  d->light[j]=beam||lamp;
  unsigned step=beam?6:12;
  d->at[j]=k;d->step[j]=step;
  for(unsigned a=0;a<g->count;a+=step){
   unsigned n=g->count-a;if(n>step)n=step;
   if(beam){
    // One flare spans several UV quadrants. Join all connected triangles
    // once at load (including any interleaved quads). Preserve source order.
    const uint16_t *src=ix+g->first+a;
    for(unsigned i=0;i<n;i++)
     for(unsigned k=g->count-a;k>n;k--)if(src[i]==src[k-1]){
      n=((k+5)/6)*6;break;
     }
   }
   DdLBox box={{131073,131073,131073},{-131073,-131073,-131073}};
   for(unsigned i=0;i<n;i++){
    unsigned h=ix[g->first+a+i];
    if(h>=m->vertexCount||v[h].pos[3]!=0)goto invalid209;
    for(unsigned r=0;r<3;r++){
     float x=v[h].pos[r];if(!ddLok78(x,131072.f))goto invalid209;
     if(x<box.lo[r])box.lo[r]=x;
     if(x>box.hi[r])box.hi[r]=x;
    }
   }
   unsigned key=d->light[j]?2:1;
   for(unsigned r=0;r<3;r++)key=key*128+(unsigned)((box.lo[r]+box.hi[r])*(1.f/6144.f)+64.f);
   unsigned slot217=(key*2654435761u)>>((full||lite)?22:23);
   for(unsigned i=0;i<((full||lite)?24u:12u)&&keys217[slot217]&&keys217[slot217]!=key;i++)slot217=(slot217+1)&(cap217-1);
   unsigned b;
   if(!keys217[slot217]){keys217[slot217]=key;ids217[slot217]=b=d->num++;d->boxes[b]=box;}
   else {b=ids217[slot217];for(unsigned r=0;r<3;r++){
    if(box.lo[r]<d->boxes[b].lo[r])d->boxes[b].lo[r]=box.lo[r];
    if(box.hi[r]>d->boxes[b].hi[r])d->boxes[b].hi[r]=box.hi[r];
   }}
   d->cellFlags227[b]|=d->light[j];
   // Never merge across shape boundaries, even for the same cell.
   // Beam components are joined before building these spans.
   if(k==d->at[j]||d->map[k-2]!=b){d->map[k]=b;k+=2;}
   d->map[k-1]=a+n;
   if(beam)a+=n-step;
  }
  d->last[j]=k;
 }
 cells209=d;return;
 invalid209:free(d);
}

void ddLuigiCourseEnd78(void){clear230();__builtin_memset(ddOffline229,0,sizeof ddOffline229);free(cells209);cells209=NULL;wrCourseMesh195=NULL;wrSource195=NULL;ddCloseCourse157();free(ddLDb);ddLDb=0;ddLuigiScope78=0;}
// Rebase only verified static repeating islands before course registration.
// One *integer* translation per connected component, never fract per vertex.
static unsigned root178(unsigned short *p,unsigned k){
 while(p[k]!=k){p[k]=p[p[k]];k=p[k];}return k;
}
static int rebase178(const DDMesh *m,unsigned sh,unsigned first,unsigned n,unsigned low,unsigned len){
 unsigned char *base=(unsigned char*)m;
 const DDMeshShape *s=(const void*)(base+m->shapes);
 const DDMeshGroup *g=(const void*)(base+m->groups);
 DDMeshVertex *v=(void*)(base+m->vertices);
 const unsigned short *ix=(const void*)(base+m->indices);
 if(s[sh].first!=sh||s[sh].count!=1||g[sh].first!=first||g[sh].count!=n||
    first+n>m->indexCount||low+len>m->vertexCount)return 0;
 // Index padding after an odd triangle count is zero, not a reference to vertex 0.
 for(unsigned k=0;k<m->groupCount;k++){
    if(g[k].first>m->indexCount||g[k].count>m->indexCount-g[k].first)return 0;
    for(unsigned i=0;i<g[k].count;i++)
        if(((unsigned)(ix[g[k].first+i]-low)<len)!=(k==sh))return 0;
 }
 unsigned short *p=malloc(len*(sizeof(*p)+2*sizeof(float)));
 if(!p)return 0;
 for(unsigned i=0;i<len;i++)p[i]=i;
 for(unsigned i=first;i<first+n;i+=3){
    unsigned a=root178(p,ix[i]-low),b=root178(p,ix[i+1]-low),c=root178(p,ix[i+2]-low);
    p[b]=a;p[c]=a;
 }
 for(unsigned i=0;i<len;i++)p[i]=root178(p,i);
 // Center each island on a whole period. A span from -50 to 50
 // must stay centered, regardless of which corner starts its index list.
 float *lo=(float*)(p+len), *hi=lo+len;
 for(unsigned k=0;k<2;k++){
    for(unsigned i=0;i<len;i++){lo[i]=256.f;hi[i]=-256.f;}
    for(unsigned i=0;i<len;i++){
        float x=v[low+i].uv[k];unsigned r=p[i];
        if(!(x>-256.f&&x<256.f)){lo[r]=-256.f;hi[r]=256.f;continue;}
        if(x<lo[r])lo[r]=x;
        if(x>hi[r])hi[r]=x;
    }
    for(unsigned i=0;i<len;i++){
        unsigned r=p[i];float mid=.5f*(lo[r]+hi[r]);
        int shift=(int)(mid+(mid<0.f?-.49999f:.49999f));
        if(shift)v[low+i].uv[k]-=(float)shift;
    }
 }
 free(p);
 GSPGPU_FlushDataCache(v+low,len*sizeof(*v));
 return 1;
}
// The four Luigi scoreboards are recessed almost into the walls. Extend
// each box toward the road, keeping front/side/bottom corner duplicates welded.
// Only these private vertices change, once at course registration.
static void luigiSigns186(const DDMesh *m){
 unsigned first,off;
 if(m->shapeCount==11&&m->vertexCount==9404&&m->indexCount==25068){first=342;off=630;}
 else if(m->shapeCount==11&&m->vertexCount==9380&&m->indexCount==25074){first=341;off=630;}
 else if(m->shapeCount==12&&m->vertexCount==9036&&m->indexCount==23896){first=535;off=1026;}
 else if(m->shapeCount==12&&m->vertexCount==9050&&m->indexCount==23898){first=535;off=1026;}
 else return;
 unsigned char *base=(unsigned char*)m;
 DDMeshVertex *v=(void*)(base+m->vertices);
 const unsigned short *ix=(const void*)(base+m->indices);
 static const unsigned char pattern[]={0,1,2,2,1,3};
 for(unsigned i=0;i<m->indexCount;i++){
    unsigned j=i-off;
    if(j<96){if(ix[i]!=first+4*(j/6)+pattern[j%6])return;}
    else if((unsigned)ix[i]-first<64)return;
 }
 v+=first;
 uint32_t hash=2166136261u;
 for(unsigned i=0;i<64;i++)for(unsigned k=0;k<3;k++){
    uint32_t w;__builtin_memcpy(&w,&v[i].pos[k],4);
    hash=(hash^w)*16777619u;
 }
 if(hash!=0x55ac7a84u)return; // all four archives, unmodified positions only
 for(unsigned i=0;i<64;i++){
    if((0xfca5u>>(i&15))&1u){
       v[i].pos[0]-=61.5f;
       v[i].pos[2]+=17.625f;
    }
    // Same integer UV translation as rebase178, also on the L variants.
    if(v[i].uv[0]>3.f&&v[i].uv[0]<5.f){
       v[i].uv[0]-=(i&12)==8?3.f:4.f;
       v[i].uv[1]-=1.f;
    }
 }
 GSPGPU_FlushDataCache(v,64*sizeof(*v));
}
static void staticUV178(const DDMesh *m){
 luigiSigns186(m);
 if(m->shapeCount==11&&m->vertexCount==9404&&m->indexCount==25068)
    rebase178(m,0,0,4803,0,1884);
 if(m->shapeCount==12&&m->vertexCount==9036&&m->indexCount==23896)
    rebase178(m,1,954,4974,495,1936);
 if(m->shapeCount==18&&m->vertexCount==14729&&m->indexCount==37014){
    rebase178(m,16,34152,2682,13027,1582);
    rebase178(m,17,36834,180,14609,120);
 }
}
void ddLuigiCourseBegin78(const DDMesh *m){
 ddLuigiCourseEnd78();if(!m)return;
 // Registered only by the currently owned principal race-course ModelData. No sampling other models by pointer/cardinality.
 if(!m->shapeCount||m->shapeCount>64||m->groupCount!=m->shapeCount||!m->vertexCount||m->vertexCount>65535||!m->indexCount||m->indexCount>1048576u)return;
 if(m->shapes!=32||m->groups!=32+m->shapeCount*36||m->vertices!=m->groups+m->groupCount*32||m->indices!=m->vertices+m->vertexCount*52)return;
 staticUV178(m);
 const unsigned maxParts=(m->indexCount+191u)/192u+m->shapeCount;if(!maxParts||maxParts>512)return;
 unsigned fp=ddLfp78();if(fp&0x9f00)return;DdLCourse *db=calloc(1,sizeof *db+maxParts*sizeof(DdLBox));if(!db)return;
 const unsigned char*base=(const unsigned char*)m;const DDMeshShape*s=(const void*)(base+m->shapes);const DDMeshGroup*g=(const void*)(base+m->groups);
 const DDMeshVertex*v=(const void*)(base+m->vertices);const uint16_t*ix=(const void*)(base+m->indices);unsigned cursor=0;
 for(unsigned j=0;j<m->shapeCount;j++){
  if(s[j].count!=1||s[j].first>=m->groupCount)goto invalid;
  const DDMeshGroup*q=g+s[j].first;if(q->first>m->indexCount||q->count>m->indexCount-q->first||q->count%3)goto invalid;
  db->begin[j]=cursor;db->counts[j]=0;if(q->used!=1||q->count<576)continue;db->counts[j]=q->count;
  for(unsigned st=0;st<q->count;st+=192){
   if(cursor>=maxParts)goto invalid;DdLBox*b=db->b+cursor++;unsigned end=st+192;if(end>q->count)end=q->count;
   for(unsigned a=0;a<3;a++){b->lo[a]=131073.f;b->hi[a]=-131073.f;}
   for(unsigned u=st;u<end;u++){unsigned idx=ix[q->first+u];if(idx>=m->vertexCount)goto invalid;if(v[idx].pos[3]!=0)goto skipShape;
    for(unsigned a=0;a<3;a++){float x=v[idx].pos[a];if(!ddLok78(x,131072.f))goto skipShape;if(x<b->lo[a])b->lo[a]=x;if(x>b->hi[a])b->hi[a]=x;}
   }
  }
  continue;skipShape:cursor=db->begin[j];db->counts[j]=0;
 }db->begin[m->shapeCount]=cursor;db->mesh=m;ddLDb=db;ddOpenCourse157(m);make209(m,g,s,v,ix);ddLrestore78(fp);return;
 invalid:free(db);ddLrestore78(fp);
}
typedef struct {float c[4],margin;unsigned hi[3];} DdLPlane;
static int ddLPlanes78(DdLPlane dst[4],const float p[4][4],const float v[3][4]){
 float t[4][4],mag[4]={};
 for(unsigned j=0;j<3;j++)for(unsigned i=0;i<4;i++)if(!ddLok78(v[j][i],i<3?2.f:131072.f))return 0;
 for(unsigned j=0;j<4;j++)for(unsigned i=0;i<4;i++)if(!ddLok78(p[j][i],i<3?8.f:1024.f))return 0;
 if(p[3][0]!=0||p[3][1]!=0||p[3][2]!=-1.f||p[3][3]!=0)return 0;
 for(unsigned j=0;j<4;j++){
  for(unsigned i=0;i<4;i++)t[j][i]=p[j][0]*v[0][i]+p[j][1]*v[1][i]+p[j][2]*v[2][i]+(i==3?p[j][3]:0.f);
  for(unsigned k=0;k<3;k++)mag[j]+=__builtin_fabsf(p[j][k])*((__builtin_fabsf(v[k][0])+__builtin_fabsf(v[k][1])+__builtin_fabsf(v[k][2]))*131072.f+__builtin_fabsf(v[k][3]));
  mag[j]+=__builtin_fabsf(p[j][3]);
 }
 // Quarter-turn maps lateral planes to the same four halfspaces. Keep both Z planes unconditionally (conservative superset, independent of depth clamp).
 for(unsigned n=0;n<4;n++){unsigned k=n>>1;for(unsigned i=0;i<4;i++){float x=t[3][i]+((n&1)?-t[k][i]:t[k][i]);dst[n].c[i]=x;if(i<3)dst[n].hi[i]=4u*i+(x>=0?12u:0u);}
  dst[n].margin=1024.f+.002f*(mag[k]+mag[3]);
 }return 1;
}
// A143. Share only the four conservative planes. No model pointer, shape
// visibility or resource handle is retained. Bit-identical inputs required,
// including VFP control bits. Invalid matrices follow the original fallback.
static __attribute__((noinline)) const DdLPlane *ddCachedPlanes143(unsigned fp,const float p[4][4],const float v[3][4]){
    static struct {unsigned key;float p[4][4],v[3][4];DdLPlane result[4];} prev;
    unsigned key=(fp&0xffff0000u)|1u;
    if(prev.key==key&&!__builtin_memcmp(prev.v,v,sizeof prev.v)&&!__builtin_memcmp(prev.p,p,sizeof prev.p))return prev.result;
    prev.key=0;
    if(!ddLPlanes78(prev.result,p,v))return NULL;
    __builtin_memcpy(prev.p,p,sizeof prev.p);__builtin_memcpy(prev.v,v,sizeof prev.v);
    prev.key=key;
    return prev.result;
}

static inline unsigned vertex230(const DdLPlane*q){
 return (q->hi[0]>8)+2*(q->hi[1]>8)+4*(q->hi[2]>8);
}
static inline float eval230(const DdLPlane*q,const float*pt){
 float x=q->c[3];
 x+=pt[0]*q->c[0];x+=pt[1]*q->c[1];x+=pt[2]*q->c[2];
 return x;
}
static __attribute__((noinline)) void clip230(Cells209*d,const DdLPlane*q,const float*edge,const float v[3][4],const float p[4][4]){
 const float (*a)[3]=corners230[vertex230(q)],(*b)[3]=corners230[vertex230(q+1)];
 const float (*c)[3]=corners230[vertex230(q+2)],(*e)[3]=corners230[vertex230(q+3)];
 unsigned num=d->num;
 const Row231*r=ddZone231&&p[0][0]>.65f&&p[1][1]>.88f&&p[0][2]==0.f&&p[1][2]==0.f&&p[3][2]==-1.f?pick231(num,v):NULL;
 cp268.partial=0;
 if(!ddM1Pass&&!ddLowerUI&&ddScope157){
  if(!ddZone231)cp268.live=0;
  else cp268.partial=advance268(r,num);
 }
 if(cp268.partial){
  for(unsigned i=0;i<num;i++){
   sel230[i]=cp268.weight[i]&&!(eval230(q,a[i])<edge[0]||eval230(q+1,b[i])<edge[1]||
      eval230(q+2,c[i])<edge[2]||eval230(q+3,e[i])<edge[3]);
  }
 }else if(r){
  __builtin_memset(sel230,0,num);
  const unsigned short*it=r->keep,*end=it+r->count;
  do{
   unsigned i=*it++;
  sel230[i]=!(eval230(q,a[i])<edge[0]||eval230(q+1,b[i])<edge[1]||
      eval230(q+2,c[i])<edge[2]||eval230(q+3,e[i])<edge[3]);
  }while(it!=end);
 }else for(unsigned i=0;i<num;i++){
  sel230[i]=!(eval230(q,a[i])<edge[0]||eval230(q+1,b[i])<edge[1]||
      eval230(q+2,c[i])<edge[2]||eval230(q+3,e[i])<edge[3]);
 }
 if(scene230->wire){
  for(unsigned i=0;i<num;i++)if(d->cellFlags227[i]&&sel230[i]){
   float z=v[2][3];const DdLBox*box=d->boxes+i;
   for(unsigned r=0;r<3;r++)z+=v[2][r]*(v[2][r]>0?box->hi[r]:box->lo[r]);
   if(z < -16500.f)sel230[i]=2;
  }
 }
}

// Build disjoint slices only for groups touched by a transition. No mesh,
// material or shared vertex mutations. Preserve prepacked LOD index sources.
struct Slices268 {unsigned count[Steps268+1];unsigned total;};
static inline unsigned band268(unsigned id,unsigned mask){
 unsigned flag=sel230[id];
 return ((flag&mask)||flag==4)?cp268.weight[id&511]:0;
}
static __attribute__((noinline)) unsigned split268(const Cells209*d,const unsigned short*run,
 const unsigned short*end,unsigned mask,const uint16_t**out,struct Slices268*b){
 unsigned sizes[Steps268+1]={0},offset=0,partial=0;
 for(const unsigned short*p=run;p<end;p+=2){
  unsigned id=p[0],a=band268(id,mask);
  if(a){
   unsigned len=sel230[id]==4?alt230[(p-d->map)/2]>>16:p[1]-offset;
   sizes[a]+=len;
   if(a!=Steps268)partial+=len;
  }
  offset=p[1];
 }
 if(!partial)return 0;
 unsigned n=sizes[Steps268]+partial;
 uint16_t*buf=ddClusterArena(n*2);
 if(!buf){++ddCellStats268[5];return 0;}
 unsigned cur[Steps268+1];offset=0;
 for(unsigned k=Steps268;k;--k){cur[k]=offset;offset+=sizes[k];b->count[k]=sizes[k];}
 offset=0;
 for(const unsigned short*p=run;p<end;p+=2){
  unsigned id=p[0],a=band268(id,mask);
  if(a){
   const uint16_t*src=*out+offset;
   unsigned len=p[1]-offset;
   if(sel230[id]==4){
    unsigned w=alt230[(p-d->map)/2];len=w>>16;src=scene230->ix+(w&32767);
   }
   if(len)__builtin_memcpy(buf+cur[a],src,len*2);
   cur[a]+=len;
  }
  offset=p[1];
 }
 b->total=n;*out=buf;++ddCellStats268[2];ddCellStats268[3]+=partial;
 return n;
}

static __attribute__((noinline,noclone)) unsigned strip209(const DDMesh*m,unsigned j,const DDMeshGroup*g,const float v[3][4],const C3D_FVec*pr,const uint16_t**out,struct Slices268 *bands){
 Cells209*d=cells209;
 if(!d||!ddLDb||ddLDb->mesh!=m||j>=m->shapeCount||!d->step[j]||remaining<16384)return 0;
 unsigned fp=ddLfp78();if(fp&0x00f79f00u)return 0;
 // NZCV and sticky QC are not input to the four planes.
 unsigned mode217=((fp>>16)&0x7ffu)|((!ddScope157||ddM1Pass)?0x800:0);
 if(scene230)mode217|=ddZone231<<12;
 // M1-235: clipped course, full lower and transition windows cannot
 // reuse each other's cells even if the camera is completely stationary.
 if(ddM1Pass==2&&!ddLowerUI)
  mode217|=(ddM1HalfW==76&&ddM1HalfH==57)?0x80000000u:0x40000000u;
 if((scene230&&ddZone231&&!ddM1Pass&&cp268.active&&cp268.tick!=ddEpoch268)||!d->valid||d->camera!=mode217||__builtin_memcmp(d->v,v,48)||__builtin_memcmp(d->p,pr,64)){
  float p[4][4];
  for(unsigned r=0;r<4;r++){p[r][0]=pr[r].x;p[r][1]=pr[r].y;p[r][2]=pr[r].z;p[r][3]=pr[r].w;}
  const float (*projection235)[4]=p;
  float cut235[4][4];
  if((mode217&0x80000000u)&&p[0][1]==0.f&&p[1][0]==0.f&&
     p[0][3]==0.f&&p[1][3]==0.f&&p[1][2]==0.f&&
     p[3][0]==0.f&&p[3][1]==0.f&&p[3][2]==-1.f&&p[3][3]==0.f){
    // The shader maps pos.xy=(clip.y,-clip.x); only the central
    // 144x84 pixels of the 152x114 viewport survive the scissor.
    // Two guard pixels per side plus the existing cell padding.
    // With a translated viewport the uniform already includes shift232.
    // Keep the complete lateral field there; no second shift or crop.
    __builtin_memcpy(cut235,p,sizeof cut235);
    cut235[1][1]*=57.f/44.f;
    if(p[0][2]==0.f)cut235[0][0]*=76.f/74.f;
    projection235=cut235;
  }
  const DdLPlane*planes=ddCachedPlanes143(fp,projection235,v);
  if(!planes){ddLrestore78(fp);return 0;}
  ddOffline229[3]++;
  // Test immutable course packets against their actual clip planes.
  // Keep 1/4 of the old guard for matrix/vertex rounding. Lamps stay
  // grouped by connectivity and retain their original depth threshold.
  float edge227[4];
  for(unsigned u=0;u<4;u++)edge227[u]=-planes[u].margin*.25f;
  if(scene230)clip230(d,planes,edge227,v,p);
  else   for(unsigned i=0;i<d->num;i++){
   unsigned b=i;const DdLBox*box=d->boxes+b;unsigned keep=1;
   for(unsigned u=0;u<4;u++){
    const DdLPlane*q=planes+u;float dist=q->c[3];
    #pragma GCC unroll 3
    for(unsigned r=0;r<3;r++){
     float x;__builtin_memcpy(&x,(const char*)box+q->hi[r],4);dist+=x*q->c[r];
    }
    if(dist < edge227[u]){keep=0;break;}
   }
   // Only the two verified light groups may use the far-depth bit.
   if(keep&&d->cellFlags227[b]){
    float z=v[2][3];
    for(unsigned r=0;r<3;r++)z+=v[2][r]*(v[2][r]>0?box->hi[r]:box->lo[r]);
    if(z < -16500.f)keep=2;
   }
   d->visible[b]=keep;
  }
  if(scene230)select230(d,p,v);
  __builtin_memcpy(d->v,v,48);__builtin_memcpy(d->p,pr,64);d->camera=mode217;d->valid=1;
  ddLrestore78(fp);
 }
 const uint16_t*src=*out;
 ddOffline229[4]++;
 unsigned n=0,mask=d->light[j]?1:3;
 // Delimit visible intervals in source order. Scratch can hold one pair
 // per interval (every run has at least one triangle).
 unsigned short *spans228=d->scratch;
 const unsigned short *run=d->map+d->at[j],*end=d->map+d->last[j];
 // Little-endian ARM: low half = cell, high half = exclusive end.
 unsigned offset=0;
 if(scene230&&cp268.partial&&!ddM1Pass&&ddZone231&&bands){
  unsigned moved=split268(d,run,end,mask,out,bands);
  if(moved)return moved;
 }
 if(scene230&&!d->light[j])n=walk230(d->map,run,end,&spans228);
 else while(run<end){
  unsigned word;
  __builtin_memcpy(&word,run,4);run+=2;
  if(!(d->visible[word&65535]&mask)){offset=word>>16;continue;}
  unsigned first=offset;
  offset=word>>16;
  while(run<end){
   __builtin_memcpy(&word,run,4);
   if(!(d->visible[word&65535]&mask))break;
   offset=word>>16;run+=2;
  }
  *spans228++=first;*spans228++=offset-first;n+=offset-first;
 }
 // Zero surviving triangles used to select the original unculled packet.
 // Distinguish a proven empty set from all allocation/camera fallbacks.
 if(!n){*out=NULL;return 0;}
 if((n+48>g->count||n*10>9*g->count)&&
    !(scene230&&bands&&ddZone231&&!ddM1Pass&&cp268.row&&n<g->count)){
  if(high230&&overview230){
   for(unsigned h=0;h<scene230->high;h++){
    const High230*q=scene230->overview+h;
    if(q->shape!=j||q->cull!=cull230||q->n>=n)continue;
    *out=overview230+q->at;ddStats230[6]++;return q->n;
   }
  }
  return 0;
 }
 uint16_t*dst=ddClusterArena(2*n);if(!dst)return 0;
 *out=dst;
 for(const unsigned short *it=d->scratch;it<spans228;it+=2){
  unsigned count=it[1];const uint16_t *in=(scene230&&(it[0]&32768))?scene230->ix+(it[0]&32767):src+it[0];
  // Never assume a triangle list starts at a word boundary.
  if(!(((uintptr_t)dst|(uintptr_t)in)&3)){
   while(count>=24){
    __builtin_memcpy(__builtin_assume_aligned(dst,4),__builtin_assume_aligned(in,4),48);
    dst+=24;in+=24;count-=24;
   }
  }
  while(count>=12){
   __builtin_memcpy(dst,in,24);dst+=12;in+=12;count-=12;
  }
  if(count){__builtin_memcpy(dst,in,count*2);dst+=count;}
 }
 return n;
}

static unsigned ddLRunMask78(const DdLPlane p[4],const DdLBox*b,unsigned chunks,unsigned *runs,unsigned *dropped){
 unsigned keep=0,last=0;*runs=0;*dropped=0;if(chunks>31)return ~0u;
 for(unsigned i=0;i<chunks;i++){unsigned yes=1;
  for(unsigned n=0;n<4;n++){const DdLPlane*q=p+n;float val=q->c[3];
   // B171 Lateral support offsets are immutable for this plane.
   _Static_assert(sizeof(DdLBox)==24 && __builtin_offsetof(DdLBox,hi)==12,"box layout");
   #pragma GCC unroll 3
   for(unsigned k=0;k<3;k++){
    float v;__builtin_memcpy(&v,(const unsigned char*)(b+i)+q->hi[k],4);
    val+=q->c[k]*v;
   }
   if(val < -q->margin){yes=0;break;}
  }
  if(yes){keep|=1u<<i;*runs+=!last;}else ++*dropped;last=yes;
 }return keep;
}
// Assemble front-facing walls per view. This only touches transient indices.
// A vertically aligned box shows at most two side walls. Keep all roofs,
// including the eight separate wedges on each landmark tower.
static __attribute__((noinline,noclone)) unsigned cityView251(const float v[3][4],const DDMeshVertex *points,const uint16_t **io){
    float x=0,z=0,xx=0,zz=0,xz=0;
    for(int i=0;i<3;++i){
        xx+=v[i][0]*v[i][0];zz+=v[i][2]*v[i][2];xz+=v[i][0]*v[i][2];
        x-=v[i][0]*v[i][3];z-=v[i][2]*v[i][3];
    }
    // Fallback to all half-height walls on non-rigid transforms or arena pressure.
    if(!(xx>.999f&&xx<1.001f&&zz>.999f&&zz<1.001f&&xz>-.001f&&xz<.001f&&
        x>-1000000.f&&x<1000000.f&&z>-1000000.f&&z<1000000.f))return 0;
    const uint16_t *src=*io;
    uint16_t *start=ddClusterArena(352*6);
    if(!start)return 0;
    uint16_t *to=start;
    for(unsigned k=0;k<4;++k,src+=72){
        float dx=x-points[src[0]].pos[0],dz=z-points[src[0]].pos[2];
        const float dot[]={-dx*.41421356f-dz,-dx-dz*.41421356f,-dx+dz*.41421356f,-dx*.41421356f+dz};
        // src[0] is the apex. Opposite faces have opposite outward normals.
        __builtin_memcpy(to,src,48);to+=24;
        for(unsigned i=0;i<4;++i){
            __builtin_memcpy(to,src+24+6*i+(dot[i]<0?24:0),12);to+=6;
        }
    }
    for(unsigned i=0;i<48;++i,src+=30){
        __builtin_memcpy(to,src,12);to+=6;
        float left=points[src[6]].pos[0],right=points[src[12]].pos[0];
        float back=points[src[18]].pos[2],front=points[src[24]].pos[2];
        if(x<left+4.f||x>right-4.f){
            __builtin_memcpy(to,src+(x<left+4.f?6:12),12);to+=6;
        }
        if(z<back+4.f||z>front-4.f){
            __builtin_memcpy(to,src+(z<back+4.f?18:24),12);to+=6;
        }
    }
    *io=start;
    return to-start;
}

static inline void cityCmd180(unsigned n,const uint16_t *indices){ddUnowned199();
    extern unsigned ddCity178;
    if(__builtin_expect(ddCity178==2 && n>=6 && ddLDb!=0,0)){
        extern const void *ddCityMesh245;
        const DDMesh *m=ddCityMesh245?ddCityMesh245:ddLDb->mesh;
        if(m && m->shapeCount==18 && m->vertexCount==14729 && m->indexCount==37014){
            const uint16_t *quad=(const uint16_t *)((const u8*)m+m->indices)+35184;
            uintptr_t gap=(uintptr_t)quad-(uintptr_t)indices;
            if(gap<=2*(n-6) && !(gap%6) && quad[0]==13550 && quad[1]==13551 &&
               quad[2]==13552 && quad[3]==13552 && quad[4]==13551 && quad[5]==13553){
                const DDState *st=ddCurrentState();
                if(st&&st->depth[0]&&st->depth[1]==3&&st->depth[2]&&
                   (!st->viewportSet||(st->viewport[4]==0.f&&st->viewport[5]==1.f))){
                    unsigned before=gap/2;
                    Bin157 *old=active157; active157=NULL;
                    if(before)ddCmd120(before,indices);
                    // GX near maps to -1, far to 0. Compress only this opaque
                    // black backdrop towards the far plane. No change to XY.
                    C3D_DepthMap(true,.5f,1.f);
                    ddCmd120(6,quad);
                    C3D_DepthMap(true,1.f,1.f);
                    if(n>before+6)ddCmd120(n-before-6,quad+6);
                    active157=old;return;
                }
            }
        }
    }
    ddCmd120(n,indices);
}
static int ddLSubmit78(const DDMesh*m,unsigned shape,unsigned n,const uint16_t*idx,const float v[3][4],const C3D_FVec *pr){
 const DdLCourse*db=ddLDb;if(!ddLuigiScope78||!db||db->mesh!=m||shape>=m->shapeCount||n<576||(n<768&&ddLuigiScope78!=2)||db->counts[shape]!=n)return 0;
 unsigned cnt=db->begin[shape+1]-db->begin[shape];if(!cnt||cnt>31)return 0;
 unsigned fp=ddLfp78();if(fp&0x9f00)return 0;
 float p[4][4];for(unsigned j=0;j<4;j++){p[j][0]=pr[j].x;p[j][1]=pr[j].y;p[j][2]=pr[j].z;p[j][3]=pr[j].w;}
 const DdLPlane *plane=ddCachedPlanes143(fp,p,v);if(!plane){ddLrestore78(fp);return 0;}unsigned runs=0,drop=0;unsigned mask=ddLRunMask78(plane,db->b+db->begin[shape],cnt,&runs,&drop);ddLrestore78(fp);
 // B167 single-span: keep a normal draw even if every box is outside.
 if(ddLuigiScope78==2&&!active157&&!mask){cityCmd180(24,idx);return 1;}
 if(n<768)return 0;
 // Leave low-benefit fragmentation to stock draw (8 indices are not a useful reason to submit another API call).
 unsigned saved=drop*192u;
 if(!(mask&(1u<<(cnt-1))))saved-=cnt*192u-n;
 unsigned keptIndices=n-saved;
 if(ddLuigiScope78==2&&runs==1&&saved>=192&&keptIndices>=24&&!active157){
  unsigned first=(unsigned)__builtin_ctz(mask)*192u;
  cityCmd180(keptIndices,idx+first);return 1;
 }
 // Pure camera-driven cost gate. No course name, boost pad, geography, or assumed fixed camera.
 if(ddLuigiScope78==1){ if(!mask||!drop||drop<runs||runs>6)return 0; }
 else if(!mask||!drop||!runs||runs>6||saved<576u||saved*4u<n||saved<(runs-1)*192u)return 0;
 for(unsigned i=0;i<cnt;){if(!(mask&(1u<<i))){i++;continue;}unsigned first=i++;while(i<cnt&&(mask&(1u<<i)))i++;unsigned end=i*192;if(end>n)end=n;cityCmd180(end-first*192,idx+first*192);}
 return 1;
}

static inline __attribute__((always_inline)) int eqWords157(const void*a,const void*b,unsigned n){
 typedef u32 mayAlias157 __attribute__((may_alias));const mayAlias157*x=__builtin_assume_aligned(a,4),*y=__builtin_assume_aligned(b,4);
 unsigned diff=0;
 #pragma GCC unroll 16
 for(unsigned i=0;i<n;i++)diff|=x[i]^y[i];return !diff;
}
static int specializedPlanes157(DdLPlane out[4],const float p[4][4],const float v[3][4]){
 if(!(p[0][0]>0&&p[0][0]<=8&&p[1][1]>0&&p[1][1]<=8&&p[2][2]>=-8&&p[2][2]<=8&&p[2][3]>=-1024&&p[2][3]<=1024)||p[0][1]!=0||p[0][2]!=0||p[0][3]!=0||p[1][0]!=0||p[1][2]!=0||p[1][3]!=0||p[2][0]!=0||p[2][1]!=0||p[3][0]!=0||p[3][1]!=0||p[3][2]!=-1||p[3][3]!=0)return 0;
 float mag[3];for(int a=0;a<3;a++){float sum=0;for(int k=0;k<3;k++){float x=__builtin_fabsf(v[a][k]);if(!(x<=2))return 0;sum+=x;}float d=__builtin_fabsf(v[a][3]);if(!(d<=131072))return 0;mag[a]=sum*131072.f+d;}
 for(int h=0;h<4;h++){unsigned a=h>>1;float scale=(h&1)?-p[a][a]:p[a][a];
 for(int k=0;k<4;k++)out[h].c[k]=scale*v[a][k]-v[2][k];
 // Deliberately no tighter than the inherited generic f24 certificate. Axis reduction acts on CPU bounds only, not the vertex shader.
 out[h].margin=1056.f+0.0021f*(mag[2]+p[a][a]*mag[a]);}
 return 1;
}
static inline unsigned thirds157(unsigned x){return (unsigned)(((unsigned long long)x*0xaaaaaaabULL)>>33);}
static uint32_t cView157,gView157;static unsigned char cp157[64] __attribute__((aligned(8))),cm157[48] __attribute__((aligned(8)));static Half157 cqView157[4];static unsigned ctrl157;static int planes157;
static inline __attribute__((always_inline)) int ckPlan157(const C3D_FVec *p,const C3D_FVec *m,unsigned fp){
 unsigned key=fp&0xffff0000u;
 if(cView157&&ctrl157==key&&eqWords157(cp157,p,16)&&eqWords157(cm157,m,12))return planes157;
 ctrl157=key;memcpy(cp157,p,64);memcpy(cm157,m,48);if(cView157==0xffffffffu){planes157=0;return 0;}++cView157;float pm[4][4],vm[3][4];for(int i=0;i<4;i++){pm[i][0]=p[i].x;pm[i][1]=p[i].y;pm[i][2]=p[i].z;pm[i][3]=p[i].w;}for(int i=0;i<3;i++){vm[i][0]=m[i].x;vm[i][1]=m[i].y;vm[i][2]=m[i].z;vm[i][3]=m[i].w;}
 DdLPlane pl[4];planes157=specializedPlanes157(pl,pm,vm);if(planes157)for(int i=0;i<4;i++)rHalf157(cqView157+i,pl[i].c,pl[i].margin);return planes157;
}

// B168. Store a second independently certified cut in the upper bits.
// Never reuse the intersection unless BOTH original certificates still hold.
static int valid168(const Bin157*b,int key){
 for(int j=0;j<4;j++){const Half157*q=cqView157+j;int dir=key>>5;if(q->dir!=dir)continue;
 float t=q->threshold;for(unsigned a=0;a<3;a++)t-=q->d[a]*(q->d[a]>=0?b->hi[a]:b->lo[a]);
 if(q->lambda*(float)(b->lower[dir]+(key&31)*b->step[dir])<t)return 1;}
 return 0;
}
static int paired168(const Bin157*b,int key){
 if(key<0||b->nt<1280||b->hist[key>>5][key&31]*5u<2*b->nt)return key;
 // Prefer a second, nonparallel, lateral half-space with a stable strict guard.
 int extra=-1;unsigned winner=0;
 for(unsigned j=0;j<2;j++){
  const Half157*q=cqView157+j;int k=q->dir;if(k<0)continue;
  unsigned dist=(k-(key>>5))&15u;if(dist<3||dist>13)continue;
  float u=q->threshold;for(int a=0;a<3;a++)u-=q->d[a]*(q->d[a]>=0?b->hi[a]:b->lo[a]);
  unsigned lev=0;
  for(unsigned adv=16;adv;adv>>=1){unsigned v=lev+adv;
   if(q->lambda*(float)(b->lower[k]+(int)v*b->step[k])<u)lev=v;}
  
  
  if(!(q->lambda*(float)(b->lower[k]+(int)lev*b->step[k])<u))continue;
  unsigned count=b->hist[k][lev];if(count>winner){winner=count;extra=(k<<5)|lev;}
 }
 return winner*64>=b->nt?key|((extra+1)<<9):key;
}
static __attribute__((noinline,noclone)) unsigned build168(Bin157*b,unsigned key,unsigned until,unsigned base,unsigned used){
 unsigned second=(key>>9)-1;key&=511;
 if(second>=512)return 0;
 const uint8_t*s=b->rank+(second>>5)*b->pitch;
 unsigned bias2=0x01010101u*(127-(second&31));
 if(key>=D157*L157||!b->page||!b->prefix)return 0;
 const uint8_t*r=b->rank+(key>>5)*b->pitch;
 unsigned cut=1+(key&31),bias=0x01010101u*(128-cut),nt=b->nt,cap=3*nt-base;uint16_t *page=b->page+base;
 for(unsigned st=b->bst;st<until;st+=64){
  unsigned end=st+64;if(end>nt)end=nt;
  if(used+3*(end-st)>cap){
   unsigned limit=used;
   for(unsigned j=st;j<end;++j)if(r[j]>=cut&&s[j]>(second&31))limit+=3;
   if(limit>cap)return ~0u;
  }
  unsigned run=st,i=st;
  // Advance across homogeneous spans with one decision per 16 ranks.
  while(i+16<=end){
   unsigned a,b1,c,d;
   memcpy(&a,r+i,4);memcpy(&b1,r+i+4,4);memcpy(&c,r+i+8,4);memcpy(&d,r+i+12,4);
   unsigned t[4];memcpy(t,s+i,16);
   a=(a+bias)&(t[0]+bias2);b1=(b1+bias)&(t[1]+bias2);
   c=(c+bias)&(t[2]+bias2);d=(d+bias)&(t[3]+bias2);
   if((~(a&b1&c&d)&0x80808080u)==0){i+=16;continue;}
   if((a|b1|c|d)&0x80808080u)break;
   if(i!=run){copyRefs157(page+used,b->src+3*run,3*(i-run));used+=3*(i-run);}
   i+=16;run=i;
  }
  while(i+4<=end){
   unsigned u;memcpy(&u,r+i,4);
   unsigned v;memcpy(&v,s+i,4);unsigned t=(u+bias)&(v+bias2);
   if((~t&0x80808080u)==0){i+=4;continue;}
   if((t&0x80808080u)==0){
    if(i!=run){copyRefs157(page+used,b->src+3*run,3*(i-run));used+=3*(i-run);}
    i+=4;run=i;continue;
   }
   // Mixed quad: each rank is one byte, low lane first on ARM11.
   for(unsigned j=0;j<4;j++,i++,t>>=8)if(!(t&128)){
    if(i==run+1){
     const uint16_t*s=b->src+3*run;uint16_t*d=page+used;
     d[0]=s[0];d[1]=s[1];d[2]=s[2];used+=3;
    }else if(i!=run){copyRefs157(page+used,b->src+3*run,3*(i-run));used+=3*(i-run);}
    run=i+1;
   }
  }
  while(i<end){
   if(r[i]<cut||s[i]<=(second&31)){
    if(i==run+1){
     const uint16_t*s=b->src+3*run;uint16_t*d=page+used;
     d[0]=s[0];d[1]=s[1];d[2]=s[2];used+=3;
    }else if(i!=run){copyRefs157(page+used,b->src+3*run,3*(i-run));used+=3*(i-run);}
    run=i+1;
   }
   ++i;
  }
  if(end!=run){copyRefs157(page+used,b->src+3*run,3*(end-run));used+=3*(end-run);}
 }
 return used;
}
// B174 rank prefix. The same strictly outside, live rank certificate as
// partBuild157. Emit one aligned slice of the original buffer. No new page,
// upload, commands or changes to page budget, state and in-flight lifetimes.
static __attribute__((noinline,noclone)) void trim174(Bin157*b,unsigned key,unsigned lo,unsigned hi,int*n,const void**idx,u32*off){
 if(b->nt<1985||lo||hi!=b->nt||key>=512||!ddLDb||ddLuigiScope78!=2)return;
 const DDMesh*m=ddLDb->mesh;
 if(!m||(m->indexCount!=43956&&m->indexCount!=36740)||(uintptr_t)b->src!=(uintptr_t)m+m->indices+2u*b->first)return;
 if(m->indexCount==36740){
  if(m->shapeCount!=15||m->vertexCount!=14797||((const DDMeshShape*)((const char*)m+m->shapes))[14].first!=14||((const DDMeshGroup*)((const char*)m+m->groups))[14].first!=26980||b->first!=26980||b->nt!=3253||ddLDb->counts[14]!=9759||ddLDb->begin[15]-ddLDb->begin[14]!=51)return;
  // AABB test on leading chunks only. Same four lateral planes as ckPlan157,
  // including its extra 32-unit threshold allowance. No bitmask truncation.
  const DdLBox*box=ddLDb->b+ddLDb->begin[14];
  unsigned fp=ddLfp78(),u=0;
  for(unsigned j=0;j<4;j++){
   const Half157*q=cqView157+((j+2)&3);if(q->dir<0)continue;
   unsigned axis=((j+2)&3)>>1;
   float pm,cf[3];__builtin_memcpy(&pm,cp157+16*axis+4*(3-axis),4);
   if(j&1)pm=-pm;
   for(unsigned k=0;k<3;k++){
    float r,t;__builtin_memcpy(&r,cm157+axis*16+4*(3-k),4);
    __builtin_memcpy(&t,cm157+32+4*(3-k),4);
    cf[k]=pm*r-t;
   }
   while(u<50){
    float high=0.f;
    for(unsigned k=0;k<3;k++)high+=cf[k]*(cf[k]>=0?box[u].hi[k]:box[u].lo[k]);
    if(!(high<q->threshold))break;
    u++;
   }
  }
  ddLrestore78(fp);
  if(u<2)return;
  *idx=b->src+192*u;*off+=384*u;*n-=192*u;
  return;
 }
 const uint8_t*r=b->rank+(key>>5)*b->pitch;
 const u32 add=0x01010101u*(127u-(key&31));
 unsigned first=0;
 // Ranks range from 0 to 32. No cross-byte carries. A high bit in
 // any lane means it might be visible, so preserve that entire block.
 for(;first+24<=hi;first+=16){
  u32 x,y,w,z;__builtin_memcpy(&x,r+first,4);__builtin_memcpy(&y,r+first+4,4);
  __builtin_memcpy(&w,r+first+8,4);__builtin_memcpy(&z,r+first+12,4);
  if(((x+add)|(y+add)|(w+add)|(z+add))&0x80808080u)break;
 }
 if(first<128)return;
 *idx=b->src+3*first;*off+=6*first;*n-=3*first;
}
// A stale direction may still separate the same rejected triangles.
// Check their existing integer support bound in the CURRENT frustum.
// Never rebuild, displace a scheduled build, or accept an incomplete page.
static __attribute__((noinline,noclone)) int ddRecheck181(const Bin157 *b,unsigned k){
 unsigned d=k>>5;
 const int limit=b->lower[d]+(int)(k&31)*b->step[d];
 float dx=compass157[d][0],dz=compass157[d][1];
 for(unsigned j=0;j<4;j++){
  const Half157 *q=cqView157+j;
  if(q->dir<0)continue;
  if((((unsigned)q->dir-d+1u) & 15u)>2)continue;
  float x=q->d[0]+q->lambda*compass157[q->dir][0];
  float z=q->d[2]+q->lambda*compass157[q->dir][1];
  // For a fixed direction, support is piecewise linear in lambda.
  // Try the two kinks as well as the projection onto the old direction.
  for(unsigned attempt=0;attempt<3;attempt++){
   float lam;
   if(!attempt)lam=(x*dx+z*dz)*(1.f/1048576.f);
   else if(attempt==1){if(dx==0.f)continue;lam=x/dx;}
   else {if(dz==0.f)continue;lam=z/dz;}
  if(!(lam>0.f && lam<=0.03125f))continue;
  float rx=x-lam*dx,rz=z-lam*dz;
  float top=lam*limit+rx*(rx>=0?b->hi[0]:b->lo[0]);
  top+=q->d[1]*(q->d[1]>=0?b->hi[1]:b->lo[1]);
  top+=rz*(rz>=0?b->hi[2]:b->lo[2]);
  if(top+128.f<q->threshold)return 1;
  }
 }
 return 0;
}
static __attribute__((noinline,noclone)) void cutEmit157(unsigned entry,int*n,const void**idx,u32 originalOrigin,u32*off){
 Bin157*b=active157;if(!b||(entry!=135&&entry!=423)||*n<216||projection!=0||palette!=11||!ddScope157)return;
 const unsigned char*state=ddTailContext92;const u32*c=(const u32*)state;
 if(c[10]!=0xd7b7dfu||c[11]!=0x5fc00000u||c[12]!=0x543210||c[13]||c[14]!=6||c[16]!=0x18000000||c[17]!=1||c[19]!=0x543210||c[20]!=(6u<<28|52u<<16)||!eqWords157(state+488,ddViewport128,5))return;
 const C3D_FrameBuf*fb=(const C3D_FrameBuf*)(state+472);if(!fb->colorBuf||!fb->depthBuf||fb->width!=240||fb->height!=400||fb->colorFmt!=GPU_RB_RGBA8||fb->depthFmt!=GPU_RB_DEPTH24_STENCIL8)return;
 u32 vp=osConvertVirtToPhys(source157);if(vp<originalOrigin||c[18]!=vp-originalOrigin)return;
 uintptr_t delta=(uintptr_t)*idx-(uintptr_t)b->src;unsigned lo=0;if(delta){if((delta&1)||delta>6*b->nt)return;lo=thirds157(delta>>1);if(6*lo!=delta)return;}
 unsigned nt=thirds157((unsigned)*n),hi=lo+nt;if(3*nt!=(unsigned)*n||hi>b->nt)return;
 unsigned fp=ddLfp78();if(fp&0x00f79f00u)return;
 int key=-1;
 if(ckPlan157(C3D_FVUnif[0]+projection,C3D_FVUnif[0]+palette,fp)){
  if(b->lastView!=cView157){b->lastView=cView157;int previous=b->key;int reuse=0;
 if(previous>=0&&cSerial157-b->renew<16){for(int j=0;j<4;j++){const Half157*q=cqView157+j;unsigned dir=previous>>5;if(q->dir!=(int)dir)continue;
 float t=q->threshold;for(unsigned a=0;a<3;a++)t-=q->d[a]*(q->d[a]>=0?b->hi[a]:b->lo[a]);
 if(q->lambda*(float)(b->lower[dir]+(previous&31)*b->step[dir])<t){reuse=1;break;}}}
 if(reuse)b->want=previous;else{
  b->want=rSelect157(b,cqView157);
  // A partially constructed page is a pure index subsequence. Continue
  // its original key only while this camera still certifies that plane.
  if(b->nt>=1792 && b->bst && b->want>=0 && (unsigned)(b->pend&511u)!=(unsigned)b->want &&
     2u*b->hist[(b->pend>>5)&15u][b->pend&31u] >= b->nt &&
     valid168(b,b->pend&511u))b->want=b->pend&511u;
  b->renew=cSerial157;
 }}key=b->want;}
 ddLrestore78(fp);if(key<0)return;
 if(b->key!=key){
  if(!budget157 && !lo && hi==b->nt && b->nt>=1792 &&
     (unsigned)b->key<512 && !b->bst && b->pc>=24 && b->pc*2u<=(unsigned)*n){
   unsigned saved=ddLfp78();
   int ok=ddRecheck181(b,(unsigned)b->key);
   ddLrestore78(saved);
   if(ok){
    // Keep the shorter original contiguous cut if it was already better.
    if(*n>5952&&ddLuigiScope78==2){
     int count=*n;const void *slice=*idx;u32 origin=*off;
     trim174(b,key,lo,hi,&count,&slice,&origin);
     if((unsigned)count<=b->pc){*n=count;*idx=slice;*off=origin;return;}
    }
    key=b->key;goto certified181;
   }
  }
  if(b->gen==cSerial157||!budget157){if(*n>5952&&ddLuigiScope78==2)trim174(b,key,lo,hi,n,idx,off);return;}
  // During a partial build, pend holds both keys and pc holds the secondary count.
  // When finished, pend is dead until the next reset. Reuse it for the tail descriptor.
  if(!b->bst||(b->pend&511)!=(unsigned)key){b->pend=(unsigned)key;
   if(!lo&&hi==b->nt){unsigned fp2=ddLfp78();b->pend=paired168(b,key);ddLrestore78(fp2);}
   b->bst=0;b->bused=0;b->pc=0;}
  // At most 16*64 source triangles rebuilt across the entire confirmed GPU epoch. No draw can read a partially constructed or previously in-flight page.
  b->key=-1;unsigned needed=(b->nt-b->bst+63)>>6,blocks=needed<budget157?needed:budget157;
  unsigned till=b->bst+64*blocks;if(till>b->nt)till=b->nt;budget157-=blocks;unsigned expected=3*(b->nt-b->hist[key>>5][key&31]);
  if(b->pend>=512){unsigned added=build168(b,b->pend,till,expected,b->pc);
   if(added==~0u){b->pend=key;b->pc=0;}else b->pc=added;}
  unsigned tail=b->pc;
  unsigned num=partBuild157(b,key,till);cutStats157[13]+=blocks;
  if(till!=b->nt){if(*n>5952&&ddLuigiScope78==2)trim174(b,key,lo,hi,n,idx,off);return;}b->bst=0;
  if(num!=expected)return;
  if(b->pend<512||tail<24||tail+192>num||tail+num>3*b->nt)tail=0;
  b->pend=tail?((b->pend>>9)<<16)|tail:0;
  if(num&&R_FAILED(GSPGPU_FlushDataCache(b->page,(2*(num+tail)+31u)&~31u)))return;b->key=key;++cutStats157[2];cutStats157[3]+=2*(num+tail);
 }
 certified181:;
 unsigned begin=rPos157(b,lo,key),end=rPos157(b,hi,key);if(end<begin)return;unsigned keep=end-begin;const u16*selected=b->page+begin;
 if(!keep){/* All original triangles certified strictly outside the same plane. Keep eight originals and the same VSH entry. */keep=24;selected=*idx;}
 if(keep<24||keep>=(unsigned)*n||*n-keep<192||(*n-keep)*12u<(unsigned)*n)return;
 if(!lo&&hi==b->nt&&b->pend){
  unsigned fp2=ddLfp78();int ok=valid168(b,(b->pend>>16)-1);ddLrestore78(fp2);
  if(ok){selected=b->page+b->pc;keep=b->pend&65535;}
 }
 u32 ip=osConvertVirtToPhys(selected);if(ip<originalOrigin)return;
 b->gen=cSerial157;cutStats157[1]+=*n-keep;cutStats157[0]++;*n=keep;*idx=selected;*off=(ip-originalOrigin)|0x80000000u;
}

#line 800
static int ddLStaticMode78(void){ unsigned short bits=C3D_BoolUnifs[GPU_VERTEX_SHADER]; if(useMesh<104||useMesh>=120||!(bits&(1u<<(useMesh-104))))return 0;
if(wide<104||wide>=120||(bits&(1u<<(wide-104))))return 0;
if(pointSprite<104||pointSprite>=120||(bits&(1u<<(pointSprite-104))))return 0;
if(reflection<104||reflection>=120||(bits&(1u<<(reflection-104))))return 0;
if(projectSecond<104||projectSecond>=120||(bits&(1u<<(projectSecond-104))))return 0;
if(baseReflection<104||baseReflection>=120||(bits&(1u<<(baseReflection-104))))return 0;
if(positionProjection77<104||positionProjection77>=120||(bits&(1u<<(positionProjection77-104))))return 0;
return 1;}
// 0xffffffff means original path. Zero is allowed for a wholly
// clipped wave; still run all original state transitions for each pass.
static unsigned ddWaveMask80(const DDMesh *mesh,unsigned shape,const DDMeshGroup *g,
                             const float v[3][4],const C3D_FVec *pr){
    if(shape||g->first||g->count!=13824||g->used!=1||!ddTextures.indCount||
       ddTextures.waveMesh!=mesh||projection!=0||ddShellPackedSource||
       ddTextures.envEnabled||!ddLStaticMode78())return ~0u;
    const DDWaveBounds80 *b=ddStaticWaveBounds80(mesh,ddTextures.sourceMesh);
    if(!b)return ~0u;unsigned fp=ddLfp78();if(fp&0x9f00)return ~0u;
    DdLBox box[18];__builtin_memcpy(box,b,sizeof box);
    float p[4][4];for(unsigned j=0;j<4;j++){p[j][0]=pr[j].x;p[j][1]=pr[j].y;p[j][2]=pr[j].z;p[j][3]=pr[j].w;}
    const DdLPlane *plane=ddCachedPlanes143(fp,p,v);if(!plane){ddLrestore78(fp);return ~0u;}
    unsigned runs=0,drop=0,mask=ddLRunMask78(plane,box,18,&runs,&drop);ddLrestore78(fp);
    if(!drop||drop<runs||runs>6)return ~0u;
    return mask;
}
// Coarsen dense rigid parts per matrix group. Retain original vertices,
 // UVs and materials. Degenerate triangles disappear on cell collapse.
static unsigned m1Reduce(const DDMeshVertex *v,const uint16_t *in,unsigned n,const uint16_t **out){
    if(n<96||n%3||n>12288)return n;
    float lo[3],hi[3];for(int a=0;a<3;a++)lo[a]=hi[a]=v[*in].pos[a];
    for(unsigned j=1;j<n;j++)for(int a=0;a<3;a++){
        float p=v[in[j]].pos[a];if(p<lo[a])lo[a]=p;if(p>hi[a])hi[a]=p;
    }
    float scale[3];for(int a=0;a<3;a++)scale[a]=hi[a]>lo[a]?5.99f/(hi[a]-lo[a]):0;
    uint16_t cells[216]={0};uint16_t *dst=ddClusterArena(n*2);if(!dst)return n;
    unsigned used=0;
    for(unsigned j=0;j<n;j+=3){
        uint16_t tri[3];
        for(int k=0;k<3;k++){
            unsigned id=in[j+k],slot=0;
            for(int a=0;a<3;a++){
                float c=(v[id].pos[a]-lo[a])*scale[a];
                slot=slot*6+(c>=0&&c<6?(unsigned)c:0);
            }
            if(!cells[slot])cells[slot]=id+1;
            tri[k]=cells[slot]?cells[slot]-1:id;
        }
        if(tri[0]!=tri[1]&&tri[1]!=tri[2]&&tri[0]!=tri[2])
            for(int k=0;k<3;k++)dst[used++]=tri[k];
    }
    if(used<12||used>=n){*out=in;return n;}
    *out=dst;return used;
}

// M1-232. Publish only fully packed linear meshes with immutable object-space
// positions and indices. Never cache per-frame transformed vertex buffers.
// A full registration bucket is a miss, never a reason to evict a live mesh.
static const DDMesh *owners232[2048];
static unsigned first232(const DDMesh *m){
    return (((uintptr_t)m >> 5)*2654435761u)>>21;
}
// M1 outline. Bound the visible stencil with immutable object extents and
// the actual position matrices. Only the final 28-tap color pass is cropped.
static float extent235[2048];
static inline void full235(void){rect235[0]=-42;rect235[1]=-72;rect235[2]=42;rect235[3]=72;}
static __attribute__((noinline)) float radius235(const DDMesh *m){
    unsigned h=first232(m);
    for(unsigned i=0;i<8;i++){
        unsigned ix=(h+i)&2047;
        if(__atomic_load_n(owners232+ix,__ATOMIC_ACQUIRE)!=m)continue;
        if(extent235[ix]>0.f)return extent235[ix];
        if(!m->vertexCount||m->vertexCount>8192)return 0.f;
        const DDMeshVertex*v=(const DDMeshVertex*)((const uint8_t*)m+m->vertices);
        float a=0;
        for(unsigned j=0;j<m->vertexCount;j++){
            for(unsigned k=0;k<3;k++){
                float x=__builtin_fabsf(v[j].pos[k]);
                if(!(x<=4096.f))return 0.f;
                if(x>a)a=x;
            }
        }
        return extent235[ix]=a+1.f;
    }
    return 0.f;
}
static __attribute__((noinline,noclone)) void bound235(const DDMesh*m,const DDMeshShape*r,
        const float (*view)[3][4],unsigned count,int simple,const float p[4][4]){
    if(rect235[2]-rect235[0]>=84 && rect235[3]-rect235[1]>=144)return;
    if(ddM1HalfW!=76||ddM1HalfH!=57||p[3][2]!=-1.f||p[3][0]||p[3][1]||p[3][3]||
       p[0][1]||p[0][2]||p[0][3]||p[1][0]||p[1][2]||p[1][3]||
       !(p[1][1]>.1f&&p[1][1]<6.f)||count>64||!count){full235();return;}
    float radius=radius235(m);
    if(!radius){full235();return;}
    const DDMeshGroup*g=(const DDMeshGroup*)((const uint8_t*)m+m->groups)+r->first;
    unsigned long long used=simple?1:0;
    if(!simple)for(unsigned j=0;j<r->count;j++){
        unsigned mask=g[j].used;
        while(mask){
            unsigned k=__builtin_ctz(mask);mask&=mask-1;
            if(k>=10||g[j].matrices[k]>=count){full235();return;}
            used|=1ull<<g[j].matrices[k];
        }
    }
    if(!used){full235();return;}
    // Bound all transformed vertices in a single view-space box. Its
    // projected rectangle also contains triangles spanning palette slots.
    float lo[3]={1.e9f,1.e9f,1.e9f},hi[3]={-1.e9f,-1.e9f,-1.e9f};
    while(used){
        unsigned ix=__builtin_ctzll(used);used&=used-1;
        for(unsigned i=0;i<3;i++){
            const float*t=view[ix][i];
            float d=radius*(__builtin_fabsf(t[0])+__builtin_fabsf(t[1])+__builtin_fabsf(t[2]))+2.f;
            if(!(d<65536.f&&__builtin_fabsf(t[3])<131072.f)){full235();return;}
            if(t[3]-d<lo[i])lo[i]=t[3]-d;
            if(t[3]+d>hi[i])hi[i]=t[3]+d;
        }
    }
    if(lo[2]>2.f)return;
    if(hi[2]>=-8.f){full235();return;}
    const float near=-57.f*p[1][1]/hi[2],far=-57.f*p[1][1]/lo[2];
    int b[4];
    for(unsigned i=0;i<2;i++){
        // pos.x = view Y, pos.y = -view X in portrait target coordinates.
        int neg=i&&p[0][0]>=0;
        float mn=neg?-hi[1-i]:lo[1-i],mx=neg?-lo[1-i]:hi[1-i];
        b[i]=(int)(mn*(mn<0?near:far))-7;
        b[i+2]=(int)(mx*(mx>0?near:far))+8;
    }
    // Keep the whole horizontal span when the animated window leaves the LCD.
    if(ddM1X>252){b[1]=-72;b[3]=72;}
    if(b[0]>=42||b[2]<=-42||b[1]>=72||b[3]<=-72)return;
    for(unsigned i=0;i<2;i++){
        if(rect235[i]>b[i])rect235[i]=b[i];
        if(rect235[i+2]<b[i+2])rect235[i+2]=b[i+2];
    }
}
void ddM1Admit232(const DDMesh *m){
    unsigned h=first232(m);
    for(unsigned i=0;i<8;i++){
        const DDMesh **slot=owners232+((h+i)&2047),*empty=NULL;
        if(__atomic_compare_exchange_n(slot,&empty,m,0,__ATOMIC_RELEASE,__ATOMIC_RELAXED)||empty==m)return;
    }
}
typedef struct{
    const DDMesh*mesh;
    const uint16_t *ix;
    unsigned n,mode,used,at;
} M1Entry232;
static M1Entry232 cache232[128];
static uint16_t saved232[16384];
static unsigned end232;
static void reset232(void){
    __builtin_memset(cache232,0,sizeof(cache232));end232=0;
}
void ddM1Freed232(const DDMesh*m){
    // On the frame owner, immediately before linearFree. A newly allocated
    // mesh can reuse this exact address, even within the same course.
    unsigned h=first232(m);
    for(unsigned i=0;i<8;i++){
        const DDMesh **slot=owners232+((h+i)&2047);
        if(__atomic_load_n(slot,__ATOMIC_ACQUIRE)==m){
            extent235[(h+i)&2047]=0.f;
            __atomic_store_n(slot,NULL,__ATOMIC_RELEASE);
            for(unsigned j=0;j<128;j++)if(cache232[j].mesh==m)cache232[j].mesh=NULL;
            return;
        }
    }
}
static __attribute__((noinline)) unsigned ddM1Reduce232(const DDMesh*m,const DDMeshVertex*v,
        const uint16_t*in,unsigned n,const uint16_t**out){
    if(n<96||n%3||n>12288)return n;
    if(v!=(const DDMeshVertex*)((const uint8_t*)m+m->vertices))return m1Reduce(v,in,n,out);
    const unsigned mode=ddLfp78()&0x07f79f00u;
    if(mode&0x9f00u)return m1Reduce(v,in,n,out);
    unsigned h=(((uintptr_t)in>>1)*2654435761u)>>25;
    M1Entry232 *empty=NULL;
    for(unsigned i=0;i<8;i++){
        M1Entry232 *e=cache232+((h+i)&127);
        if(!e->mesh){if(!empty)empty=e;continue;}
        if(e->mesh!=m||e->ix!=in||e->n!=n||e->mode!=mode)continue;
        // Allocate exactly as before, including rejected reductions. CPU
        // cache data is never submitted to PICA or held by in-flight frames.
        uint16_t*dst=ddClusterArena(2*n);
        if(!dst||e->used==n)return n;
        __builtin_memcpy(dst,saved232+e->at,2*e->used);*out=dst;return e->used;
    }
    unsigned own=first232(m),j=0;
    while(j<8&&__atomic_load_n(owners232+((own+j)&2047),__ATOMIC_ACQUIRE)!=m)++j;
    if(j==8)return m1Reduce(v,in,n,out);
    const uint16_t *resolved=NULL;
    unsigned used=m1Reduce(v,in,n,&resolved);
    // The old reducer may keep the original group by design. Only a null
    // return pointer signals that the arena allocation actually failed.
    if(!resolved)return n;
    *out=resolved;
    unsigned words=used==n?0:used;
    if(end232+words>16384){reset232();empty=NULL;}
    if(!empty)empty=cache232+h;
    if(words)__builtin_memcpy(saved232+end232,*out,2*words);
    *empty=(M1Entry232){m,in,n,mode,used,end232};end232+=words;
    return used;
}
extern unsigned ddWhirl272;
static void drawWhirlRanges272(unsigned mask,const uint16_t *idx);
static void ddWaveDraw80(unsigned mask,unsigned n,const uint16_t *idx){
    if(mask==~0u){cityCmd180(n,idx);return;}
    if(n==864){drawWhirlRanges272(mask,idx);return;}
    for(unsigned i=0;i<18;){
        if(!(mask&(1u<<i))){i++;continue;}
        unsigned first=i++;while(i<18&&(mask&(1u<<i)))i++;
        cityCmd180((i-first)*768,idx+first*768);
    }
}
// Narrow, framebuffer-proved GX GEQUAL coverage path. All original geometry and RGB blending retained.
// Citro3D 1.7.1 official SDK backing reads only: offsetof blendColor=0x100, env[5]=0x124+5*20.
// The setter calls, including restore after submission, always go through the public SDK; never clear dirty bits.
extern unsigned ddBoxRaw6Joint86,ddBoxRaw6Scope86; // J85 reflection owner: explicit double fail-closed.
extern unsigned char ddCovContext86[] __asm__("__C3D_Context");
extern const C3D_FrameBuf *ddCourseClean149(void);
extern unsigned ddParticleActive;
// B172. Course registry and live render state checked by the caller.
static int ddConfirmed172(const DDState*s,const DDMesh*m,const DDMeshGroup*g){
 static const unsigned char standard[12]={15,8,10,15,7,4,5,7,0,0,0,0};
 static const unsigned char texture[12]={8,15,15,15,4,7,7,7,0,0,0,0};
 if(kartStencil168||!ddScope157||ddTextures.count!=1||ddTextures.image[0].fmt!=14||
    ddTextures.copyUV||ddTextures.waveMesh||g->used!=1||g->kind||g->slots!=1)return 0;
 const unsigned char*mode=standard;
 // WarioL195. Lifecycle-certified J3D ownership and exact main archive (not shape-count admission).
 if(m->indexCount==26004){
  if(m!=wrCourseMesh195||!wrSource195||s->dstAlpha!=223||ddTextures.gens!=1||
     !s->viewportSet||s->viewport[0]!=0||s->viewport[1]!=0||
     s->viewport[2]!=(float)width||s->viewport[3]!=(float)height||s->viewport[4]!=0||s->viewport[5]!=1||
     s->projectionType||!(s->projection[0][0]>0&&s->projection[1][1]>0)||s->projection[3][2]!=-1.f)return 0;
  unsigned off,w,h,cull=0;
  switch(g->first){
   case 5434:if(g->count!=939)return 0;off=346976;w=256;h=256;cull=2;break;
   case 25040:if(g->count!=963)return 0;off=322400;w=128;h=128;break;
   case 14120:if(g->count!=3696)return 0;off=295104;w=256;h=128;break;
   case 10958:if(g->count!=2994)return 0;off=262336;w=512;h=128;break;
   case 6374:if(g->count!=4584)return 0;off=245952;w=128;h=256;break;
   default:return 0;
  }
  const DDImage*im=ddTextures.image;
  return s->cull==cull&&im->w==w&&im->h==h&&(uintptr_t)im->data==(uintptr_t)wrSource195+off&&
         !__builtin_memcmp(ddTextures.tev,standard,12);
 }

 // RB-L192. Reuse existing one-pass certificate; no new pixel state.
 // rbSurveyOwner was registered only after the J191 BMD, BTK and road shader signatures validated.
 // The original ordinary opaque course registry subsequently checks shader, S8 bit0 clean receipt,
 // real target, all RGBA and D24S8 write masks, alpha GEQUAL, disabled blend, LEQUAL and replay.
 if(m->indexCount==27510){
  if(m!=rbSurveyOwner || rbLayout186!=&rbLite186 || !rbImg[0] || s->dstAlpha!=235 ||
     m->shapeCount!=12 || m->groupCount!=12 || m->vertexCount!=10616 ||
     !s->viewportSet || s->viewport[0]!=0 || s->viewport[1]!=0 ||
     s->viewport[2]!=(float)width || s->viewport[3]!=(float)height ||
     s->viewport[4]!=0 || s->viewport[5]!=1 || s->projectionType ||
     !(s->projection[0][0]>0 && s->projection[1][1]>0) || s->projection[3][2]!=-1.f ||
     ddTextures.gens!=1)return 0;
  unsigned delta,w,h;
  if(g->first==22166 && g->count==2565){mode=texture;delta=180224;w=256;h=128;}
  else if(g->first==1894 && g->count==4452){delta=458752;w=256;h=512;}
  else if(g->first==480 && g->count==1128){delta=327680;w=256;h=512;}
  else if(g->first==16606 && g->count==4635){delta=114688;w=256;h=512;}
  else return 0;
  const DDImage*im=ddTextures.image;
  return im->w==w && im->h==h && (uintptr_t)im->data==(uintptr_t)rbImg[0]+delta &&
         !__builtin_memcmp(ddTextures.tev,mode,12);
 }
 // B173 regular main groups. Keep 172 TEV, program, depth and clear tests.
 if(m->indexCount!=35308 && m->indexCount!=37014){
  if(__builtin_memcmp(ddTextures.tev,standard,12))return 0;
  switch(m->indexCount){
  case 36740: // Peach
   if(m->shapeCount!=15||m->groupCount!=15||m->vertexCount!=14797||s->dstAlpha!=227)return 0;
   return (g->first==13908&&g->count==1257);
  case 43956: // Desert
   if(m->shapeCount!=17||m->groupCount!=17||m->vertexCount!=21226||s->dstAlpha!=223)return 0;
   return (g->first==42036&&g->count==1920)||(g->first==906&&g->count==678);
  case 39428: // Snow
   if(m->shapeCount!=18||m->groupCount!=18||m->vertexCount!=22766||s->dstAlpha!=235)return 0;
   return (g->first==19008&&g->count==1962)||(g->first==33998&&g->count==4992)||(g->first==20970&&g->count==2082);
  case 34878: // Waluigi
   if(m->shapeCount!=21||m->groupCount!=21||m->vertexCount!=14873||s->dstAlpha!=223)return 0;
   return (g->first==8538&&g->count==3171)||(g->first==21226&&g->count==3366)||(g->first==5808&&g->count==2730);
  case 32312: // Donkey
   if(m->shapeCount!=18||m->groupCount!=18||m->vertexCount!=12082||s->dstAlpha!=223)return 0;
   return (g->first==0&&g->count==552)||(g->first==552&&g->count==1296)||(g->first==1848&&g->count==3741);
  case 39580: // Diddy
   if(m->shapeCount!=17||m->groupCount!=17||m->vertexCount!=19937||s->dstAlpha!=223)return 0;
   return (g->first==11520&&g->count==1611)||(g->first==30394&&g->count==1608)||(g->first==9078&&g->count==2442);
  case 28114: // Koopa
   if(m->shapeCount!=18||m->groupCount!=18||m->vertexCount!=15323||s->dstAlpha!=227)return 0;
   return (g->first==5778&&g->count==918)||(g->first==0&&g->count==4464)||(g->first==13146&&g->count==6480)||(g->first==26270&&g->count==234);
  default:return 0;
  }
 }
 if(s->dstAlpha==223){
  if(m->shapeCount!=16||m->groupCount!=16||m->vertexCount!=18387||m->indexCount!=35308)return 0;
  if(!((g->first==7624&&g->count==1083)||(g->first==8708&&g->count==5148)||
       (g->first==13856&&g->count==2994)||(g->first==17018&&g->count==4620)||
       (g->first==23354&&g->count==324)||(g->first==34536&&g->count==771)))return 0;
 }else{
  if(s->dstAlpha!=235||m->shapeCount!=18||m->groupCount!=18||m->vertexCount!=14729||m->indexCount!=37014)return 0;
  if(g->first==31586&&g->count==2565)mode=texture;
  else if(!((g->first==20108&&g->count==2034)||(g->first==26340&&g->count==4647)||
            (g->first==18004&&g->count==1578)||(g->first==14722&&g->count==3282)))return 0;
 }
 return !__builtin_memcmp(ddTextures.tev,mode,12);
}
static __attribute__((noinline,noclone)) int ddCourseCoverage149(const DDState*s,const DDMesh*m,const DDMeshGroup*g){
 if((s->dstAlpha!=227&&s->dstAlpha!=235&&s->dstAlpha!=223)||s->alphaTest!=0x680||ddLuigiScope78!=2||!ddLDb||ddLDb->mesh!=m||ghost125||ddParticleActive||C3D_BoolUnifs[GPU_VERTEX_SHADER]!=2)return 0;
 // Fingerprints only further NARROW; ownership is already established by the live Course::loadModelData registry and opaque draw scope.
 if(s->dstAlpha==223||(s->dstAlpha==235&&m->indexCount!=38452)||(s->dstAlpha==227&&m->indexCount!=41208)){
  if(!ddConfirmed172(s,m,g))return 0;
 }else if(s->dstAlpha==227 ? m->shapeCount!=14||m->groupCount!=14||m->indexCount!=41208 :
                         m->shapeCount!=17||m->groupCount!=17||m->indexCount!=38452)return 0;
 shaderProgram_s*live;__builtin_memcpy(&live,ddCovContext86+36,4);
 if(!live||live!=ddEntryOwner147||live->vertexShader!=ddEntryVertex147||live->geometryShader)return 0;
 const C3D_FrameBuf*target=ddCourseClean149();if(!target||!target->colorBuf||!target->depthBuf||target->colorFmt!=GPU_RB_RGBA8||
    target->depthFmt!=GPU_RB_DEPTH24_STENCIL8||target->colorMask!=15||target->depthMask!=3||target->width!=240||target->height!=400)return 0;
 // Verified in linked Citro3D 1.7.1 GetFrameBuf/SetFrameBuf; public getter sets a dirty bit, not suitable for observation.
 _Static_assert(sizeof(C3D_FrameBuf)==16,"framebuffer ABI");return !__builtin_memcmp(ddCovContext86+472,target,sizeof *target);
}
static int ddCanCoverage86(const DDState *s,const DDMesh *mesh,const DDMeshShape *shape,const DDMeshGroup *group){
 if(!replay||ddBoxRaw6Joint86||ddBoxRaw6Scope86||!s->dstEnabled||!s->alphaWrite||!s->colorWrite||s->pixelFmt!=1||
    (s->alphaTest!=0x664&&s->alphaTest!=0x680)||s->blend[0]||s->depth[0]!=1||s->depth[1]!=3||
    s->depth[2]!=1||earlyWrite(s)||shape->count!=1||(group->kind!=0&&group->kind!=3)||
    ddShellPackedSource||ddTextures.envEnabled||ddTextures.indCount||ddTextures.uiValid3||
    ddStagesUsed>=6||(s->dstAlpha!=231&&!ddCourseCoverage149(s,mesh,group)))return 0;
 // Explicitly leave every original normal/double item-box shape on its reviewed pipeline, including their question marks.
 if((mesh->shapeCount==3&&mesh->groupCount==3&&mesh->vertexCount==196&&mesh->indexCount==270)||
    (mesh->shapeCount==4&&mesh->groupCount==4&&mesh->vertexCount==384&&mesh->indexCount==528))return 0;
 _Static_assert(sizeof(C3D_TexEnv)==20,"coverage SDK TEV layout");
 C3D_TexEnv blank;C3D_TexEnvInit(&blank);
 return !__builtin_memcmp(&ddFinalStage,&blank,sizeof blank)&&!__builtin_memcmp(ddCovContext86+0x124+5*sizeof blank,&blank,sizeof blank);
}
// Opaque/cutout geometry keeps authored alpha testing and depth. For an
// existing alpha blend, multiply coverage only if the last stage is free.
static __attribute__((noinline)) void drawSlices268(const DDState*s,const struct Slices268*b,const uint16_t*idx){
 unsigned color,blend;
 __builtin_memcpy(&color,ddCovContext86+0x100,4);
 __builtin_memcpy(&blend,ddCovContext86+0x104,4);
 C3D_TexEnv old;
 const int tex=s->blend[0]!=0;
 if(tex)__builtin_memcpy(&old,ddCovContext86+0x124+5*sizeof old,sizeof old);
 if(b->count[Steps268]){
  cityCmd180(b->count[Steps268],idx);idx+=b->count[Steps268];
 }
 static const unsigned char alpha[Steps268]={0,11,40,81,128,174,215,244};
 for(unsigned k=Steps268-1;k;k--){
  unsigned len=b->count[k];if(!len)continue;
  if(tex){
   C3D_TexEnv e;C3D_TexEnvInit(&e);
   C3D_TexEnvSrc(&e,C3D_Alpha,GPU_PREVIOUS,GPU_CONSTANT,0);
   C3D_TexEnvFunc(&e,C3D_Alpha,GPU_MODULATE);
   C3D_TexEnvColor(&e,(unsigned)alpha[k]<<24);
   C3D_SetTexEnv(5,&e);
  }else{
   C3D_BlendingColor((unsigned)alpha[k]<<24);
   C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_CONSTANT_ALPHA,GPU_ONE_MINUS_CONSTANT_ALPHA,GPU_ZERO,GPU_ONE);
  }
  cityCmd180(len,idx);idx+=len;++ddCellStats268[4];
 }
 if(tex)C3D_SetTexEnv(5,&old);
 else{
  C3D_BlendingColor(color);
  C3D_AlphaBlend(blend&255,(blend>>8)&255,(blend>>16)&15,(blend>>20)&15,(blend>>24)&15,blend>>28);
 }
}

// No new geometry buffers. Coalesce neighbouring ranges, preserve order,
// and multiply only the authored alpha for the transition band.
static __attribute__((noinline)) void drawWhirlRanges272(unsigned mask,const uint16_t *idx){
    const DDState *s=ddCurrentState();
    for(unsigned i=0;i<3;){
        unsigned start=i++,a=(mask>>(8*start))&255;
        while(i<3&&((mask>>(8*i))&255)==a)++i;
        if(!a)continue;
        unsigned count=(i-start)*288;
        const uint16_t *first=idx+start*288;
        if(a==255||!s||s->blend[0]!=1||s->blend[1]!=4||ddStagesUsed>=6){
            cityCmd180(count,first);continue;
        }
        C3D_TexEnv old,e;
        __builtin_memcpy(&old,ddCovContext86+0x124+5*sizeof old,sizeof old);
        C3D_TexEnvInit(&e);
        C3D_TexEnvSrc(&e,C3D_Alpha,GPU_PREVIOUS,GPU_CONSTANT,0);
        C3D_TexEnvFunc(&e,C3D_Alpha,GPU_MODULATE);
        C3D_TexEnvColor(&e,a<<24);
        C3D_SetTexEnv(5,&e);
        cityCmd180(count,first);
        C3D_SetTexEnv(5,&old);
    }
}
static unsigned ddBeginCoverage86(const DDState *s){
 unsigned old;__builtin_memcpy(&old,ddCovContext86+0x100,sizeof old);
 C3D_TexEnv add;C3D_TexEnvInit(&add);C3D_TexEnvSrc(&add,C3D_Alpha,GPU_PREVIOUS,GPU_CONSTANT,0);
 C3D_TexEnvFunc(&add,C3D_Alpha,GPU_ADD);C3D_TexEnvColor(&add,(255u-(s->alphaTest&255u))<<24);
 C3D_SetTexEnv(5,&add);endReplay();C3D_AlphaTest(true,GPU_EQUAL,255);
 C3D_DepthTest(true,GPU_LEQUAL,GPU_WRITE_COLOR|GPU_WRITE_DEPTH);C3D_BlendingColor((unsigned)s->dstAlpha<<24);
 C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_CONSTANT_ALPHA,GPU_ZERO);
 return old;
}

// The six AwardData cups share an IA4 displacement map on UV0.
 // Keep tex0 (animated medal), tex1 (reflection) and the two halves of
 // the signed C0 subtraction. No other indirect draw can take this route.
__attribute__((noinline)) int ddCup127(DDTextures*t){
    static const unsigned char sig[24]={15,8,10,2,7,7,7,4,1,0,0,0,15,8,14,0,7,7,7,0,0,0,1,1};
    const DDImage*a=t->image,*b=a+1,*d=b+1;
    if(t->count!=2||t->gens!=2||t->envEnabled!=DD_ENV_VIEW_SECOND_PROJ||t->indCount!=1||
       t->badGen[0]||t->badGen[1]||t->waveMesh||t->kColor[1]!=12||t->konst[0]!=0xffd2d2d2||
       t->swapMode[0]||t->swapMode[1]||t->swapTable[0]||
       t->negative[1][0]!=30||t->negative[1][1]!=50||t->negative[1][2]!=50||
       !a->data||!b->data||!d->data||a->fmt!=14||b->fmt!=14||b->w!=32||b->h!=32||
       d->fmt!=2||d->s!=2||d->t!=2||d->h!=128||(d->w!=128&&d->w!=256)||
       __builtin_memcmp(t->tev,sig,sizeof sig))return 0;
    t->indCount=0;t->tev[0].badRGB=127;
    return 1;
}
// DD_CUP259. Six PAL awards use mirrored IA4, with linear min/mag.
// Keep both nibbles in one word with room for 7-bit
// fractional weights. Expand before rounding the filtered result.
static inline unsigned cup259Tap(const DDImage *d,unsigned x,unsigned y){
    if(x&d->w)x=~x;
    if(y&d->h)y=~y;
    x&=d->w-1;y&=d->h-1;
    unsigned b=d->data[(y&~3u)*d->w+(x>>3)*32+(y&3)*8+(x&7)];
    return ((b>>4)<<16)|(b&15);
}
static inline unsigned cup259IA4(const DDImage*d,float s,float t){
    int i=(int)(s*128.f)-64,j=(int)(t*128.f)-64;
    unsigned x=i>>7,y=j>>7,fx=i&127,fy=j&127;
    unsigned a=cup259Tap(d,x,y)*(128-fx)+cup259Tap(d,x+1,y)*fx;
    unsigned b=cup259Tap(d,x,y+1)*(128-fx)+cup259Tap(d,x+1,y+1)*fx;
    unsigned alpha=(((a>>16)*(128-fy)+(b>>16)*fy)*17)>>14;
    unsigned intensity=(((a&65535)*(128-fy)+(b&65535)*fy)*17)>>14;
    return (alpha<<8)|intensity;
}
static __attribute__((noinline)) const void *ddCupVertices127(const DDMesh *mesh,const DDMeshVertex*src){
    const DDImage*d=ddTextures.image+2;
    if(!mesh->vertexCount||mesh->vertexCount>65536)return src;
    DDMeshVertex*out=ddClusterArena(sizeof(*out)*mesh->vertexCount);
    if(!out)return src;
    // MAT3 ITF_8, STU bias, M0, exponent +4. GX truncates 7.8125
    // and -4.6875 to integer coefficients. Its matrix dot is shifted
    // down three bits BEFORE the exponent. Offsets are in 1/128 texel.
    // PICA uses the original 32x32 reflection here. Interpolate offsets
    // from the mesh vertices, leaving the BTP medal coordinates intact.
    for(unsigned i=0;i<mesh->vertexCount;i++){
        DDMeshVertex*v=out+i;*v=src[i];v->uv1[0]=v->uv1[1]=0;
        float s=v->uv[0]*d->w,t=v->uv[1]*d->h;
        if(!(s>=-65536&&s<65536&&t>=-65536&&t<65536))continue;
        int ia=cup259IA4(d,s,t);
        v->uv1[0]=((7*((ia>>8)-128))>>3)*(2.f/(128*32));
        v->uv1[1]=((-4*((ia&255)-128))>>3)*(2.f/(128*32));
    }
    return out;
}
// Koopa fire shells have 193 or 195 vertices around an independently drawn core.
// Sample their MAT3 IA8 field at the vertices. Keep the original UV matrix
// in the GPU shader, so only the inverse-transformed offset is applied here.
typedef struct {
    const DDMesh *mesh;
    const unsigned char *field;
    float uv[2][4],cross[2][2];
    const DDMeshVertex *result;
} Fire239;
static Fire239 fire239[2];
static inline unsigned flameIA239(const unsigned char *f,unsigned x,unsigned y,unsigned j){
    x&=31;y&=31;
    return f[((y>>2)*8+(x>>2))*32+((y&3)*4+(x&3))*2+j];
}
static __attribute__((noinline)) const DDMeshVertex *flame239(const DDMesh *mesh,unsigned sh,const DDMeshVertex *v){
    const DDTextures *t=&ddTextures;
    const unsigned char *field=t->image[1].data;
    if(!field||!t->transformed[0]||!t->transformed[1]||
       !((sh==0&&mesh->shapeCount==2&&mesh->vertexCount==197&&mesh->indexCount==870)||
         (sh==2&&mesh->shapeCount==3&&mesh->vertexCount==290&&mesh->indexCount==1302)))return v;
    Fire239 *slot=fire239+(t->tev[0].rgb[1]==2);
    if(slot->mesh==mesh&&slot->field==field&&
       !memcmp(slot->uv,t->uv,sizeof slot->uv)&&!memcmp(slot->cross,t->uvCross,sizeof slot->cross))return slot->result;
    float a=t->uv[0][0],b=t->uvCross[0][0],c=t->uvCross[0][1],d=t->uv[0][1],det=a*d-b*c;
    if(!(det>.0001f||det<-.0001f))return v;
    // All instances with the same SRT can share this frame's copy.
    unsigned bytes=mesh->vertexCount*sizeof(*v);
    DDMeshVertex *u=ddClusterArena(bytes);
    if(!u)return v; // Still draw the animated base under memory pressure.
    memcpy(u,v,bytes);
    // GX truncates 0.5 and 0.7 to 512 and 716. Exponent -3.
    const float ks=512.f/(1024.f*8*8*16*det),kt=716.f/(1024.f*8*8*64*det);
    for(unsigned i=sh?95:0;i<(sh?290:193);i++){
        float s=v[i].uv[0],h=v[i].uv[1];
        float x=(s*t->uv[1][0]+h*t->uvCross[1][0]+t->uv[1][2])*32-.5f;
        float y=(h*t->uv[1][1]+s*t->uvCross[1][1]+t->uv[1][3])*32-.5f;
        if(!(x>=-65536&&x<65536&&y>=-65536&&y<65536))continue;
        int l=(int)x,r=(int)y;l-=l>x;r-=r>y;x-=l;y-=r;
        float w[2];
        for(unsigned j=0;j<2;j++){
            float lo=flameIA239(field,l,r,j)*(1-x)+flameIA239(field,l+1,r,j)*x;
            float hi=flameIA239(field,l,r+1,j)*(1-x)+flameIA239(field,l+1,r+1,j)*x;
            w[j]=(lo*(1-y)+hi*y-128.f)*(j?kt:ks);
        }
        u[i].uv[0]+=d*w[0]-b*w[1];
        u[i].uv[1]+=a*w[1]-c*w[0];
    }
    slot->mesh=mesh;slot->field=field;slot->result=u;
    memcpy(slot->uv,t->uv,sizeof slot->uv);memcpy(slot->cross,t->uvCross,sizeof slot->cross);
    return u;
}
#include "ice-render159.inc"
// DD_SEA307. Only open-water packets. Match the owner before any
// frame-local indirect displacement, never by texture name alone.
enum { SeaBase307=1, SeaShine307, SeaCover307, SeaFoam307 };
static __attribute__((noinline)) unsigned seaKind307(const DDMesh *m,unsigned sh){
    switch(m->vertexCount){
#define OCEAN(v,n,s,k,t) case v: return m->indexCount==n && m->shapeCount==s && sh==k ? t:0
        OCEAN(97,384,1,0,SeaBase307);   // Peach and Award
        OCEAN(114,444,1,0,SeaShine307);
        OCEAN(108,444,1,0,SeaCover307);
        OCEAN(96,346,1,0,SeaCover307);
        OCEAN(87,324,1,0,SeaCover307);
        case 316: return m->indexCount==1074&&m->shapeCount==4?
            (sh==1?SeaBase307:sh==2?SeaShine307:sh==0?SeaFoam307:0):0; // Daisy sky
        OCEAN(157,600,2,0,SeaBase307);
        case 18791:return m->indexCount==45962&&m->shapeCount==19?
            (sh==15?SeaBase307:sh==14?SeaShine307:sh==18?SeaFoam307:0):0; // Yoshi
        case 17226:return m->indexCount==41736&&m->shapeCount==16?
            (sh==12?SeaBase307:sh==15?SeaFoam307:0):0;
        OCEAN(15256,38452,17,14,SeaBase307); // Mushroom Bridge
        OCEAN(11712,29446,13,8,SeaBase307);
#undef OCEAN
        default:return 0;
    }
}
#define SEA_BEGIN307 6500.f
#define SEA_END307 11000.f
typedef struct {
    DDMeshVertex *verts;
    uint16_t *nearIx,*farIx;
    unsigned nearCount,farCount;
} Sea307;
typedef struct {
    DDMeshVertex *v;
    float *z;
    unsigned used;
} SeaWork307;
// Edge order is canonical so adjacent triangles generate identical cuts.
// Compute each cut from the original edge, including UVs after displacement.
static unsigned seaEdge307(SeaWork307 *w,unsigned a,unsigned b,float plane){
    if(a>b){unsigned k=b;b=a;a=k;}
    if(w->z[a]==plane)return a;
    if(w->z[b]==plane)return b;
    float t=(plane-w->z[a])/(w->z[b]-w->z[a]);
    const DDMeshVertex *x=w->v+a,*y=w->v+b;
    unsigned k=w->used++;
    DDMeshVertex *r=w->v+k;
    *r=*x;w->z[k]=plane;
    for(unsigned j=0;j<3;j++)r->pos[j]=x->pos[j]+(y->pos[j]-x->pos[j])*t;
    for(unsigned j=0;j<2;j++){
        r->uv[j]=x->uv[j]+(y->uv[j]-x->uv[j])*t;
        r->uv1[j]=x->uv1[j]+(y->uv1[j]-x->uv1[j])*t;
    }
    for(unsigned j=0;j<4;j++)r->rgba[j]=(uint8_t)(x->rgba[j]+(y->rgba[j]-x->rgba[j])*t+.5f);
    return k;
}
static inline void seaFan307(uint16_t *out,unsigned *count,const uint16_t *p,unsigned n){
    for(unsigned i=2;i<n;i++){
        if(p[0]==p[i-1]||p[0]==p[i]||p[i-1]==p[i])continue;
        out[(*count)++]=p[0];out[(*count)++]=p[i-1];out[(*count)++]=p[i];
    }
}
// One shared scratch area on the render thread. The GPU only sees
// the frame-owned output. No retained pointers into a previous scene.
static __attribute__((noinline,noclone)) int seaSlice307(Sea307 *out,unsigned kind,
        const DDMeshVertex *src,unsigned nv,const uint16_t *ix,unsigned n,const float row[4]){
    enum { MaxV=512, MaxN=1290, MaxCuts=4*(MaxN/3) };
    static float z[MaxV+MaxCuts];
    if(!n||n>MaxN||n%3)return 0;
    unsigned lo=nv,hi=0;
    for(unsigned j=0;j<n;j++){unsigned u=ix[j];if(u<lo)lo=u;if(u>hi)hi=u;}
    if(hi>=nv||hi-lo>=MaxV)return 0;
    unsigned len=hi-lo+1;
    float last=-1.e9f,first=1.e9f;
    for(unsigned j=0;j<len;j++){
        const float *p=src[lo+j].pos;
        float d=-(row[0]*p[0]+row[1]*p[1]+row[2]*p[2]+row[3]);
        if(!(d>-1.e7f&&d<1.e7f))return 0;
        z[j]=d;if(d>last)last=d;if(d<first)first=d;
    }
    int base=kind==SeaBase307;
    int split=base||kind==SeaShine307;
    if(last<=(split?SEA_BEGIN307:SEA_END307))return 0;
    if(!base&&first>=SEA_END307){*out=(Sea307){0};return 1;}
    unsigned cuts=0;
    for(unsigned j=0;j<n;j+=3){
        float a=z[ix[j]-lo],b=z[ix[j+1]-lo],c=z[ix[j+2]-lo];
        float mn=a<b?a:b,mx=a>b?a:b;if(c<mn)mn=c;if(c>mx)mx=c;
        if(mn<SEA_END307&&mx>=SEA_END307)cuts+=2;
        if(split&&mn<SEA_BEGIN307&&mx>=SEA_BEGIN307)cuts+=2;
    }
    unsigned cap=len+cuts,words=(n+6*(cuts/2)+1)&~1u;
    unsigned bytes=cap*sizeof(DDMeshVertex)+2*words;
    // Base uses its own alpha stream for the plain blue band. A triangle
    // crossing both planes becomes at most four blue triangles.
    unsigned farWords=base?n+6*(cuts/2):0;
    DDMeshVertex *v=ddClusterArena(bytes+(base?cap*sizeof(*v)+2*farWords:0));
    if(!v)return 0;
    __builtin_memcpy(v,src+lo,len*sizeof(*v));
    uint16_t *nearIx=(uint16_t*)(v+cap*(base?2:1)),*farIx=nearIx+words;
    SeaWork307 w={v,z,len};
    unsigned nearN=0,farN=0;
    for(unsigned j=0;j<n;j+=3){
        uint16_t tri[3]={ix[j]-lo,ix[j+1]-lo,ix[j+2]-lo};
        unsigned bits=0,mid=0;
        for(unsigned i=0;i<3;i++){
            bits|=(z[tri[i]]>=SEA_END307)<<i;
            mid|=(z[tri[i]]>=SEA_BEGIN307)<<i;
        }
        if(!bits&&(!split||!mid)){seaFan307(nearIx,&nearN,tri,3);continue;}
        if(bits==7){
            if(base)seaFan307(farIx,&farN,tri,3);
            continue;
        }
        uint16_t near[5],band[6],far[5];unsigned ne=0,be=0,fe=0;
        for(unsigned i=0;i<3;i++){
            unsigned a=tri[i],b=tri[(i+1)%3];
            int high=z[a]>=SEA_END307,up=z[a]>=SEA_BEGIN307;
            if(split?!up:!high)near[ne++]=a;
            if(high)far[fe++]=a;else if(up)band[be++]=a;
            if(split&&!up&&z[b]>=SEA_BEGIN307)near[ne++]=band[be++]=seaEdge307(&w,a,b,SEA_BEGIN307);
            if(high!=(z[b]>=SEA_END307)){
                unsigned e=seaEdge307(&w,a,b,SEA_END307);
                if(!split){near[ne++]=e;}far[fe++]=e;band[be++]=e;
            }
            if(split&&up&&z[b]<SEA_BEGIN307)near[ne++]=band[be++]=seaEdge307(&w,a,b,SEA_BEGIN307);
        }
        seaFan307(nearIx,&nearN,near,ne);
        if(split)seaFan307(nearIx,&nearN,band,be);
        if(base){seaFan307(farIx,&farN,band,be);seaFan307(farIx,&farN,far,fe);}
    }
    if(kind==SeaShine307){
        for(unsigned j=0;j<w.used;j++)
            v[j].rgba[3]=z[j]<=SEA_BEGIN307?255:z[j]>=SEA_END307?0:
                (uint8_t)((SEA_END307-z[j])*(255.f/(SEA_END307-SEA_BEGIN307))+.5f);
    }
    if(base){
        for(unsigned j=0;j<w.used;j++){
            DDMeshVertex *r=v+cap+j;
            *r=v[j];
            r->rgba[3]=z[j]<=SEA_BEGIN307?0:z[j]>=SEA_END307?255:
                (uint8_t)((z[j]-SEA_BEGIN307)*(255.f/(SEA_END307-SEA_BEGIN307))+.5f);
        }
        for(unsigned j=0;j<farN;j++)farIx[j]+=cap;
    }
    *out=(Sea307){v,nearIx,farIx,nearN,farN};return 1;
}
// Preserve the two original specular coverage tests. Only the final RGB
// contribution fades. Vertex alpha was unused in this two-I4 material.
static void seaGlint307(void){
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,regAlpha,false);
    C3D_TexEnv e;C3D_TexEnvInit(&e);
    C3D_TexEnvSrc(&e,C3D_RGB,GPU_PREVIOUS,GPU_PRIMARY_COLOR,0);
    C3D_TexEnvOpRgb(&e,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_ALPHA,GPU_TEVOP_RGB_SRC_COLOR);
    C3D_TexEnvFunc(&e,C3D_RGB,GPU_MODULATE);
    C3D_SetTexEnv(4,&e);
}
// Atlas RGB already fades toward the horizon before this coverage cut.
 // Reject the empty ring before it writes depth, so the later sky can fill it.
static __attribute__((noinline,noclone)) void skyline309(const DDState *s){
    C3D_TexEnv e;C3D_TexEnvInit(&e);
    unsigned alpha=255;
    if(!replay && s->pixelFmt==1 && s->dstEnabled && s->alphaWrite){
        if(s->dstAlpha)alpha=s->dstAlpha;
        else C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ZERO,GPU_ZERO);
    }
    C3D_TexEnvSrc(&e,C3D_Alpha,GPU_TEXTURE0,GPU_CONSTANT,0);
    C3D_TexEnvFunc(&e,C3D_Alpha,GPU_MODULATE);
    C3D_TexEnvColor(&e,alpha<<24);
    C3D_SetTexEnv(5,&e);
    C3D_AlphaTest(true,GPU_GREATER,alpha/2);
}
static __attribute__((noinline)) void seaBlue307(const DDState *s,const Sea307 *p,unsigned blue){
    // The clipped band shares every triangle with the near pass. Leave the
    // original alpha/stencil channel alone (shadow and mirror receivers).
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,regAlpha,false);
    C3D_TexEnv e;C3D_TexEnvInit(&e);
    C3D_TexEnvSrc(&e,C3D_RGB,GPU_CONSTANT,0,0);
    C3D_TexEnvSrc(&e,C3D_Alpha,GPU_PRIMARY_COLOR,0,0);
    C3D_TexEnvColor(&e,blue);
    C3D_SetTexEnv(0,&e);C3D_TexEnvInit(&e);
    for(int j=1;j<6;j++)C3D_SetTexEnv(j,&e);
    // Constant RGB and primary alpha perform no texture fetch. Leave the
    // previous bindings live. Citro3D dereferences units 1 and 2 even on NULL.
    C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_DepthTest(s->depth[0],test[s->depth[1]&7],GPU_WRITE_RED|GPU_WRITE_GREEN|GPU_WRITE_BLUE|
                  ((s->depth[0]&&s->depth[2])?GPU_WRITE_DEPTH:0));
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ZERO,GPU_ONE);
    cityCmd180(p->farCount,p->farIx);
    ddForgetTev70();
}

static int drawMesh(const DDMesh *mesh,unsigned shape,const float (*view)[3][4],unsigned count,int simple){Save157 save157 __attribute__((cleanup(pop157)))={active157,source157};active157=NULL;Save156 guard __attribute__((cleanup(pop156)))={selected156,original156};selected156=NULL;original156=NULL;
    const DDState *s=ddCurrentState();
    if(!mesh||shape>=mesh->shapeCount||!view||!s){if(ddCourseTraceEnabled)ddCourseTraceFail("missing-mesh-view-state",__LINE__);return 0;}
    if(__builtin_expect(simple&&(shape==19||shape==20)&&ddTextures.indCount==1,0)){int pp=renderPuddleAtlas(mesh,shape,view,count,s);if(pp>=0)return pp;}
    if(simple&&rbScopeOwner==mesh&&shape==rbLayout186->road){
        unsigned rect=rbRects165,id=rbViews149,gpu175=rbGpu175;
        unsigned long long start=svcGetSystemTick();
        int ok=rbRender(mesh,view,count,s);
        unsigned slot=gpu175!=rbGpu175?6:rect!=rbRects165?2:(id!=rbViews149?0:4);
        ++ddRoad165[slot];ddRoad165[slot+1]+=svcGetSystemTick()-start;
        if(ok>=0)return ok;
    }
    const DDMesh *owner307=mesh;
    unsigned water307=0;
    if(__builtin_expect(ddAssets307[0]&&(mesh->vertexCount<=316||shape==12||shape==14||shape==15||shape==18||shape==8)
        && !ddLowerUI&&!ddM1Pass&&s->colorWrite&&s->projection[3][2]==-1.f&&!ghost125,0))
        water307=seaKind307(mesh,shape);
    if(simple&&ddTextures.indCount==1)ddCup127(&ddTextures);
    if(ddTextures.indCount){
        if(ddShellOwner==mesh&&ddShellShape==shape){
            // Both packet and simple shells use the precomputed UV1.
            return shellDirect182(mesh,shape,view,count,simple);
        }
        if(!ddTextures.waveMesh||ddTextures.sourceMesh!=mesh||ddTextures.waveShape!=shape){
            ddPicaRejected++;{if(ddCourseTraceEnabled)ddCourseTraceFail("indirect-wave-shape",__LINE__);return 0;}
        }
        if(ddTextures.waveMesh==mesh){
            if(!(mesh=mesh->shapeCount==1?(simple&&!shape?shoreMesh(mesh):NULL):shore107(mesh,shape)))return 0;
        }else mesh=ddTextures.waveMesh;
        shape=0;
    }
    const uint8_t *base=(const uint8_t*)mesh;
    const DDMeshShape *range=(const DDMeshShape*)(base+mesh->shapes)+shape;
    const DDMeshGroup *groups=(const DDMeshGroup*)(base+mesh->groups)+range->first;
    const uint16_t *indices=(const uint16_t*)(base+mesh->indices);
    for(unsigned j=0;j<range->count;j++){
        const DDMeshGroup *g=groups+j;
        if(simple){if(g->used!=1){if(ddCourseTraceEnabled)ddCourseTraceFail("simple-matrix-palette",__LINE__);return 0;}}
        else { _Pragma("GCC unroll 10") for(unsigned k=0;k<10;k++){if(k==1 && g->used<=1)break; if((g->used&(1u<<k))&&g->matrices[k]>=count){if(ddCourseTraceEnabled)ddCourseTraceFail("palette-out-of-range",__LINE__);return 0;}}}
    }
    // Four actual screen corners, with a one-eighth-frame prewarm margin.
    // Reject only if every corner is outside one plane. Never cull a game draw here.
    if(__builtin_expect(mesh->vertexCount==84&&shape==1&&mesh->indexCount==120&&
        ddTextures.image[0].w==200&&ddTextures.image[0].h==120,0)){
        extern void ddMonitorPlane218(unsigned);
        unsigned outside=0;
        if(count&&range->count==1&&groups->used==1&&groups->matrices[0]==0&&
           groups->first==114&&groups->count==6){
            const DDMeshVertex *vx=(const DDMeshVertex*)(base+mesh->vertices);
            outside=31;
            for(unsigned j=0;j<6&&outside;j++){
                unsigned k=indices[114+j];if(k>=84){outside=0;break;}
                const float *p=vx[k].pos;
                float v[3],q[4];
                for(unsigned i=0;i<3;i++)v[i]=view[0][i][0]*p[0]+view[0][i][1]*p[1]+view[0][i][2]*p[2]+view[0][i][3];
                for(unsigned i=0;i<4;i++)q[i]=s->projection[i][0]*v[0]+s->projection[i][1]*v[1]+s->projection[i][2]*v[2]+s->projection[i][3];
                float a=q[3]*1.25f;
                outside&=(q[0]<-a)|((q[0]>a)<<1)|((q[1]<-a)<<2)|((q[1]>a)<<3)|((q[3]<0.f)<<4);
            }
        }
        ddMonitorPlane218(!outside);
    }
    const float (*normalView)[3][3]=ddNormals;
    ddNormals=NULL;
    // Only the original normal generator may consume its immutable UVs.
    // Projected water, position projections and replacement pages stay live.
    unsigned e183=ddDropGlossM1()?0:ddTextures.envEnabled;
    int baked183=e183 && e183!=DD_ENV_POS_SECOND_PROJ && (!ddDynamic183||mesh==ddShellOwner) &&
        (range->attributes&(ddEnvUnit(e183)?0x8000u:0x0100u)) &&
        !ddShellPackedSource && !ddTextures.indCount && !ddPuddleActiveBook;
    extern const float *ddParadeQ127;
    if(baked183&&ddParadeQ127)baked183=0;
    // Zero-generator packets may inherit an effect row from a prior box.
    int lit=lighting(s,ddDropGlossM1()||baked183||(!ddTextures.gens && e183));
    if(baked183&&e183==DD_ENV_VIEW_SECOND_PROJ){
        // Keep the original physical-unit swap with Q=1. Position variant
        // supplies the homogeneous 1 without reading an unlit normal.
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,positionProjection77,true);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,projectSecond,true);
        *C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,envQ77,1)=FVec4_New(0.f,0.f,0.f,1.f);
    }
    if(__builtin_expect(ddRainbowPlan175!=0,0))C3D_BoolUnifSet(GPU_VERTEX_SHADER,copyUV,true);
    if(__builtin_expect(ddPlayerScope135!=0,0) && lit>=0)ddInspect135(normalView!=NULL);
    if(!baked183&&__builtin_expect(ddBoxRaw6Scope86!=0,0)&&!simple&&ddTextures.envEnabled==DD_ENV_VIEW_BASE&&
       range->count==1&&!groups->kind&&groups->used==1&&groups->slots==1&&groups->matrices[0]<count){
        // PAL J3DTexGenBlockPatched type 6 uses raw object normal passed
        // through the type6 SRT basis * view * JOINT (translation cleared).
        // Keep ordinary lit normalization in the vertex shader independently.
        const float(*m)[4]=view[groups->matrices[0]];float rw[2][4];
        for(unsigned r=0;r<2;r++){
           const float *v=ddTextures.envRows[r];for(unsigned c=0;c<3;c++){
               float t=v[0]*m[0][c];t=__builtin_fmaf(v[1],m[1][c],t);
               rw[r][c]=__builtin_fmaf(v[2],m[2][c],t);
           }rw[r][3]=v[3];
        }
        *C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,envS,1)=row(rw[0]);
        *C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,envT,1)=row(rw[1]);
        // Existing position projection normally has reflection on unit1 only.
        // Here baseReflection is on, unit1 stays ordinary, projectSecond is false.
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,positionProjection77,true);
    }
    if(lit<0){ddPicaRejected++;{if(ddCourseTraceEnabled)ddCourseTraceFail("lighting",__LINE__);return 0;}}
    int splitShore=s->alphaTest==0x800&&ddTextures.waveMesh==mesh&&(simple||mesh->shapeCount>1)&&
                  !ddTextures.indCount&&!s->depth[2]&&ddTextures.count==2;
    DDState shoreState;
    // One wave crest pass on Yoshi. The dual alpha range requires two draws
    // on PICA, but the high interval alone carries the bright crests.
    if(splitShore||(simple&&shape==14&&mesh->vertexCount==18791&&mesh->indexCount==45962&&
       s->alphaTest==0x800&&ddTextures.count==1&&ddTextures.gens==1)){
        shoreState=*s;shoreState.alphaTest=0x6a0;s=&shoreState;
    }
    int ready=setup(s,1);
    if(ready<=0)return ready==0;
    ++ddPicaDrawSerial;
    ++P186[3];
    if(ddRainbowPlan175)++P186[4];
    setMode(1);
    const void *meshVertices59=base+mesh->vertices;
    Sea307 sea307;
    if(__builtin_expect(water307!=0,0)){
        if(range->count!=1||groups->used!=1||!count||ddFadeOpacity||ddShellPackedSource||
           (ddTextures.count==1&&(ddTextures.tev[0].badRGB==164||ddTextures.tev[0].badRGB==DD_RGB_INDIRECT_K0_C0))||
           (water307==SeaShine307&&(ddStagesUsed>4||(!((ddTextures.gens==2&&ddTextures.count==2)||(owner307->vertexCount==18791&&ddTextures.count==1)))))||
           !seaSlice307(&sea307,water307,meshVertices59,mesh->vertexCount,indices+groups->first,
                        groups->count,view[simple?0:groups->matrices[0]][2]))water307=0;
        else if(!sea307.nearCount&&!sea307.farCount){if(replay)endReplay();return 1;}
        else meshVertices59=sea307.verts;
    }
    if(__builtin_expect(ddTextures.count==1&&ddTextures.tev[0].badRGB==94,0))
        meshVertices59=flame239(mesh,shape,meshVertices59);
    if(simple&&ddGold217!=2&&ddTextures.count==2&&ddTextures.tev[0].badRGB==127){
        const void*copy=ddCupVertices127(mesh,meshVertices59);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,copyUV,copy!=meshVertices59);
        meshVertices59=copy;
    }
    const int battleCore264=ddTextures.count==1&&ddTextures.tev[0].badRGB==164;
    const int ddOrdinary75=!ddShellPackedSource&&!battleCore264&&!(ddTextures.count==1&&ddTextures.tev[0].badRGB==DD_RGB_INDIRECT_K0_C0);
    if(!baked183&&ddRacerInputScope155&&ddOrdinary75&&meshVertices59==base+mesh->vertices&&meshMode==1){selected156=ddInputFind155(mesh);original156=meshVertices59;}
    const int ddReuse75=ddOrdinary75&&ddBufMatch75(meshVertices59,sizeof(DDMeshVertex));
    C3D_BufInfo *buf=0;
    int ddBound144=ddReuse75;
    if(!ddReuse75){
        buf=C3D_GetBufInfo();
        if(ddOrdinary75){
            const u32 phys=osConvertVirtToPhys(meshVertices59);
            if(phys>=0x18000000u){
                buf->base_paddr=0x18000000u;
                buf->bufCount=1;
                buf->buffers[0].offset=phys-0x18000000u;
                buf->buffers[0].flags[0]=0x543210u;
                buf->buffers[0].flags[1]=(6u<<28)|(sizeof(DDMeshVertex)<<16);
                // Write all 33 words of unused buffer rows. The command
                // encoder still serializes them even for one-stream meshes.
                _Static_assert(sizeof buf->buffers==144,"buffer rows");
#if defined(__arm__) && !defined(__thumb__)
                void *tail144=buf->buffers+1;
                __asm__ volatile(
                    "mov r0,#0\n mov r1,#0\n mov r2,#0\n"
                    "mov r3,#0\n mov r4,#0\n mov r5,#0\n"
                    ".rept 5\n stmia %0!,{r0-r5}\n .endr\n stmia %0,{r0-r2}\n"
                    :"+&r"(tail144)::"r0","r1","r2","r3","r4","r5","memory");
#else
                __builtin_memset(buf->buffers+1,0,132);
#endif
                ddBufLive75=buf;ddBufVertex75=meshVertices59;ddBound144=1;
            }
        }
        if(!ddBound144)BufInfo_Init(buf);
    }
    if(__builtin_expect(battleCore264,0))
        meshVertices59=ddIndirectVertices59(mesh,meshVertices59);
    else if(__builtin_expect(ddTextures.count==1&&ddTextures.tev[0].badRGB==DD_RGB_INDIRECT_K0_C0,0)){
        // Preserve the original hot/visible function unchanged. Hidden tails copy the same bytes to the same
        // scratch address, omitting only UV0 warping; force-dst-alpha / stencil geometry is still drawn.
        if(__builtin_expect((ddTextures.konst[0]>>24)<64u,0)&&ddBlastSolidAlpha92(mesh,shape,&ddTextures,s))
            meshVertices59=ddBlastTailCopy92(mesh,meshVertices59);
        else meshVertices59=ddIndirectVertices59(mesh,meshVertices59);
    }
    if(!ddBound144&&ddBufCommit75(buf,meshVertices59,sizeof(DDMeshVertex),ddOrdinary75)<0){if(replay)endReplay();{if(ddCourseTraceEnabled)ddCourseTraceFail("vertex-buffer",__LINE__);return 0;}}
    if(ddM1Pass==3&&!ddLowerUI&&ddM1HalfH>=11&&s->colorWrite){
        if(!ddOrdinary75||meshVertices59!=base+mesh->vertices||ddShellPackedSource)full235();
        else bound235(mesh,range,view,count,simple,s->projection);
    }
    const int ddCov86=ddCanCoverage86(s,mesh,range,groups);unsigned ddOldBlend86=0;
    if(ddCov86)ddOldBlend86=ddBeginCoverage86(s);
    for(unsigned j=0;j<range->count;j++){
        const DDMeshGroup *g=groups+j;
        unsigned mask=g->used;
        while(mask){
            unsigned k=__builtin_ctz(mask);
            const float (*m)[4]=view[simple?0:g->matrices[k]];
            C3D_FVec *dst=C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,palette+3*k,3);

#if defined(__ARM_ARCH_6K__) && defined(__ARM_PCS_VFP) && !defined(__thumb__)
            // One aligned source transfer, then exact WZYX component stores.
            __asm__ volatile("vldmia %0,{s0-s11}\n\tvstr s0,[%1,#12]\n\tvstr s1,[%1,#8]\n\tvstr s2,[%1,#4]\n\tvstr s3,[%1,#0]\n\tvstr s4,[%1,#28]\n\tvstr s5,[%1,#24]\n\tvstr s6,[%1,#20]\n\tvstr s7,[%1,#16]\n\tvstr s8,[%1,#44]\n\tvstr s9,[%1,#40]\n\tvstr s10,[%1,#36]\n\tvstr s11,[%1,#32]"
                ::"r"(m),"r"(dst):"s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","memory");
#else
            _Pragma("GCC unroll 3") for(unsigned r=0;r<3;r++)dst[r]=row(m[r]);
#endif
            if(lit){
                const float (*n)[3]=simple?ddSimpleNormal:normalView?normalView[g->matrices[k]]:NULL;
                C3D_FVec *rows=C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,normals+3*k,3);
                // Choose the stride once. Keep the three original WZYX stores.
                if(n){

#if defined(__ARM_ARCH_6K__) && defined(__ARM_PCS_VFP) && !defined(__thumb__)
            // One aligned source transfer, then exact WZYX component stores.
            __asm__ volatile("vldmia %0,{s0-s8}\n\tvstr s0,[%1,#12]\n\tvstr s1,[%1,#8]\n\tvstr s2,[%1,#4]\n\tstr %2,[%1,#0]\n\tvstr s3,[%1,#28]\n\tvstr s4,[%1,#24]\n\tvstr s5,[%1,#20]\n\tstr %2,[%1,#16]\n\tvstr s6,[%1,#44]\n\tvstr s7,[%1,#40]\n\tvstr s8,[%1,#36]\n\tstr %2,[%1,#32]"
                ::"r"(n),"r"(rows),"r"(0u):"s0","s1","s2","s3","s4","s5","s6","s7","s8","memory");
#else
                    #pragma GCC unroll 3
                    for(unsigned r=0;r<3;r++)rows[r]=FVec4_New(n[r][0],n[r][1],n[r][2],0);
#endif
                }else{
                    #pragma GCC unroll 3
                    for(unsigned r=0;r<3;r++)rows[r]=FVec4_New(m[r][0],m[r][1],m[r][2],0);
                }
#line 643
            }
            mask&=mask-1;
        }
        if(__builtin_expect(water307!=0,0)){
            active157=NULL;
            if(sea307.nearCount){
                if(water307==SeaShine307)seaGlint307();
                if(splitShore){
                    C3D_AlphaTest(true,GPU_LEQUAL,80);
                    cityCmd180(sea307.nearCount,sea307.nearIx);
                    C3D_AlphaTest(true,GPU_GEQUAL,160);
                }
                cityCmd180(sea307.nearCount,sea307.nearIx);
                if(replay){alphaPass(s);cityCmd180(sea307.nearCount,sea307.nearIx);endReplay();}
                if(earlyWrite(s)){depthPass(s);cityCmd180(sea307.nearCount,sea307.nearIx);}
                if(water307==SeaShine307)ddForgetTev70();
            }else if(replay)endReplay();
            if(sea307.farCount){
                unsigned color=owner307->vertexCount==97?0:
                    owner307->shapeCount==17||owner307->shapeCount==13?1:
                    owner307->shapeCount==19||owner307->shapeCount==16?2:3;
                unsigned blue;__builtin_memcpy(&blue,ddAssets307[60]+4*color,4);
                seaBlue307(s,&sea307,blue);
            }
            continue;
        }
        active157=NULL;if(ddScope157&&simple&&count==1&&g->used==1&&projection==0&&meshVertices59==base+mesh->vertices&&ddOrdinary75&&!ddShellPackedSource&&ddLDb&&(C3D_BoolUnifs[0]==2||C3D_BoolUnifs[0]==450)){
active157=ddCourseBin157(mesh,ddTextures.sourceMesh,shape);source157=meshVertices59;}
const unsigned waveMask80=__builtin_expect(!shape && g->count==864 && ddWhirl272!=~0u &&
            simple && count==1 && range->count==1 && mesh->shapeCount==17 && !g->first,0)?ddWhirl272:
            (simple&&count==1&&meshVertices59==base+mesh->vertices)?
            ddWaveMask80(mesh,shape,g,view[0],C3D_FVUnif[GPU_VERTEX_SHADER]):~0u;
        // The far opaque star shell intersects the translucent band.
        // Keep it behind the band and the city backdrop without disabling Z.
        const int sky186=__builtin_expect((shape==13||shape==7)&&
          simple&&count==1&&range->count==1&&ddLDb&&ddLDb->mesh==mesh&&
          ((shape==13&&mesh->shapeCount==18&&mesh->vertexCount==14729&&
            mesh->indexCount==37014&&g->first==31172&&g->count==330)||
           (shape==7&&mesh->shapeCount==12&&mesh->vertexCount==10616&&
            mesh->indexCount==27510&&g->first==21242&&g->count==540))&&
          s->depth[0]&&s->depth[1]==3&&s->depth[2]&&
          (!s->viewportSet||(s->viewport[4]==0.f&&s->viewport[5]==1.f)),0);
        if(sky186)C3D_DepthMap(true,shape==13?.75f:.25f,1.f);
        extern unsigned ddRound309,ddCity178;
        extern const void *ddCityMesh245;
        const int rim309=__builtin_expect(shape==17 && ddCity178==1 && ddRound309 &&
            mesh==ddCityMesh245 && mesh->groupCount==18 && mesh->vertexCount==14729 &&
            ((const DDMeshGroup*)(base+mesh->groups))[16].count==288 && g->first==36834 && g->count==180,0);
        if(rim309)skyline309(s);
        if(splitShore){
            C3D_AlphaTest(true,GPU_LEQUAL,80);
            ddWaveDraw80(waveMask80,g->count,indices+g->first);
            C3D_AlphaTest(true,GPU_GEQUAL,160);
        }
        if(__builtin_expect(g->count==291&&mesh->vertexCount==233,0)&&!shape&&mesh->shapeCount==1&&mesh->groupCount==1&&g->used==1&&
           !active157&&waveMask80==~0u&&!splitShore&&!ddCov86&&!earlyWrite(s)&&meshVertices59==base+mesh->vertices&&ddIceGroup159(mesh,s)){
            active157=NULL;continue; /* authentic mesh has exactly one group */
        }
        const uint16_t*idx209=indices+g->first;unsigned draw209=0;struct Slices268 bands268;bands268.total=0;
        extern unsigned ddCity178;
        if(ddLDb&&ddLDb->mesh==mesh&&simple&&count==1&&range->count==1&&g->used==1&&
           (ddLuigiScope78||ddScope157)&&meshVertices59==base+mesh->vertices&&projection==0&&
           !ddCity178&&!sky186&&!ddShellPackedSource&&!ddTextures.envEnabled&&!ddTextures.indCount&&
           !splitShore&&waveMask80==~0u&&ddLStaticMode78())
            {
             const int allow268=ddZone231&&!ddM1Pass&&!ddLowerUI&&s->colorWrite&&!ddFadeOpacity&&!ghost125&&
              !ddCov86&&!earlyWrite(s)&&(!s->blend[0]||(s->blend[0]==1&&s->blend[1]==4&&
               (s->blend[2]==1||s->blend[2]==5)&&ddStagesUsed<6&&(s->alphaTest==0x700||!(s->alphaTest&255))&&!s->dstEnabled));
             cull230=s->cull;draw209=strip209(mesh,shape,g,view[0],C3D_FVUnif[GPU_VERTEX_SHADER],&idx209,allow268?&bands268:NULL);
            }
        if(__builtin_expect(ddCity178==2 && shape==16 && g->count==1728 &&
           mesh->vertexCount==14729 && g->first==34152 && simple && count==1 &&
           meshVertices59==base+mesh->vertices && waveMask80==~0u && !splitShore &&
           !draw209 && idx209 && remaining>=16384,0)){
            extern const void *ddCityMesh245;
            if(ddCityMesh245==mesh)
                draw209=cityView251(view[0],(const DDMeshVertex*)meshVertices59,&idx209);
        }
        if(draw209||!idx209)active157=NULL;
        const uint16_t *m1ix=indices+g->first;unsigned m1n=g->count;
        if(idx209&&!draw209&&ddM1Pass==3&&g->used&&!(g->used&(g->used-1))&&waveMask80==~0u&&!splitShore)
            m1n=ddM1Reduce232(mesh,(const DDMeshVertex*)meshVertices59,m1ix,m1n,&m1ix);
        if(bands268.total)drawSlices268(s,&bands268,idx209);
        else if(idx209&&!(!draw209&&ddLuigiScope78&&simple&&count==1&&g->used==1&&meshVertices59==base+mesh->vertices&&projection==0&&
             !ddShellPackedSource&&!ddTextures.envEnabled&&!ddTextures.indCount&&!splitShore&&!replay&&!earlyWrite(s)&&s->blend[0]==0&&s->alphaTest==0x700&&s->colorWrite&&s->depth[0]&&s->depth[2]&&ddLStaticMode78()&&
             ddLSubmit78(mesh,shape,g->count,indices+g->first,view[0],C3D_FVUnif[GPU_VERTEX_SHADER])))
            ddWaveDraw80(waveMask80,draw209?draw209:m1n,draw209?idx209:m1ix);
        if(replay){
            alphaPass(s);
            if(!ddCov86){if(idx209)ddWaveDraw80(waveMask80,draw209?draw209:m1n,draw209?idx209:m1ix);}
            else C3D_BlendingColor(ddOldBlend86);
            endReplay();
        }
        if(earlyWrite(s)){
            depthPass(s);
            if(idx209)ddWaveDraw80(waveMask80,draw209?draw209:m1n,draw209?idx209:m1ix);
        }
        if(rim309)ddForgetTev70();
        if(sky186)C3D_DepthMap(true,1.f,1.f);
        active157=NULL;if((replay||earlyWrite(s))&&j+1<range->count){
            if(replay)C3D_SetTexEnv(5,&ddFinalStage);
            pixelState(s,0);
        }
    }
    return 1;
}
// Original mesh is a four-vertex billboard. A 3x3 grid lets the rotating
// I8 displacement move the center too. Preserve the base UV transform and
// perform color, alpha, depth, blending and projection on PICA as usual.
static inline float ddFireI8(const unsigned char *p,unsigned x,unsigned y){
    x&=127;y&=127;
    return p[(y>>2)*1024+(x>>3)*32+(y&3)*8+(x&7)];
}
static __attribute__((noinline)) int ddFire130(const DDMesh *mesh,const float (*view)[3][4],unsigned count){
    DDTextures*t=&ddTextures;
    const DDImage *im=t->image,*warp=im+1;
    if(!mesh||!view||!count||!ddCurrentState()||t->count!=1||t->gens!=2||!t->copyUV||
       !t->transformed[0]||!t->transformed[1]||t->envEnabled||t->badGen[0]||t->badGen[1]||
       t->swapMode[0]||t->swapTable[0]||t->tev[0].map||t->tev[0].coord||t->tev[0].badAlpha||
       !im->data||!warp->data||im->fmt!=5||im->w!=64||im->h!=64||im->s||im->t||
       warp->fmt!=1||warp->w!=128||warp->h!=128||warp->s!=1||warp->t!=1||
       mesh->shapeCount!=1||mesh->groupCount!=1||mesh->vertexCount!=4||mesh->indexCount!=6||
       mesh->shapes!=32||mesh->groups!=68||mesh->vertices!=100||mesh->indices!=308)return -1;
    const unsigned char *src=(const unsigned char*)mesh;
    const DDMeshVertex *q=(const DDMeshVertex*)(src+100);
    float a=t->uv[0][0],b=t->uvCross[0][0],c=t->uvCross[0][1],d=t->uv[0][1],det=a*d-b*c;
    if(!(det>0.0001f)||__builtin_memcmp(src+308,(unsigned short[]){0,1,2,2,1,3},12))return -1;
    for(unsigned j=0;j<4;j++)if(q[j].uv[0]!=1-(j&1)||q[j].uv[1]!=1-(j>>1))return -1;
    enum { N=3, IX=100+sizeof(DDMeshVertex)*N*N };
    DDMesh *dst=ddClusterArena(IX+48);
    if(dst){
        __builtin_memcpy(dst,mesh,100);
        dst->vertexCount=9;dst->indexCount=24;dst->indices=IX;
        ((DDMeshGroup*)((unsigned char*)dst+68))->count=24;
        DDMeshVertex *out=(DDMeshVertex*)((unsigned char*)dst+100);
        unsigned short *idx=(unsigned short*)((unsigned char*)dst+IX);
        // MAT3 matrix 0, exponent 0, T = (-20*G+122*B)/1024.
        // I8 replicates the biased intensity to both components.
        const float scale=(102.f/(1024*8*64))/det;
        for(int j=0;j<N*N;j++){
            int col=j%N,row=j/N;float s=1-col*.5f,h=1-row*.5f;
            DDMeshVertex *v=out+j;*v=*q;
            v->pos[0]=q[1].pos[0]+s*(q[0].pos[0]-q[1].pos[0]);
            v->pos[1]=q[2].pos[1]+h*(q[0].pos[1]-q[2].pos[1]);
            v->uv[0]=s;v->uv[1]=h;
            float x=(s*t->uv[1][0]+h*t->uvCross[1][0]+t->uv[1][2])*128-.5f;
            float y=(h*t->uv[1][1]+s*t->uvCross[1][1]+t->uv[1][3])*128-.5f;
            if(x>=-65536&&x<65536&&y>=-65536&&y<65536){
                int l=(int)x,r=(int)y;l-=l>x;r-=r>y;x-=l;y-=r;
                float lo=ddFireI8(warp->data,l,r)*(1-x)+ddFireI8(warp->data,l+1,r)*x;
                float hi=ddFireI8(warp->data,l,r+1)*(1-x)+ddFireI8(warp->data,l+1,r+1)*x;
                float offset=(lo*(1-y)+hi*y-128)*scale;
                v->uv[0]-=b*offset;v->uv[1]+=a*offset;
            }
            if(row<2&&col<2){
                *idx++=j;*idx++=j+1;*idx++=j+3;
                *idx++=j+3;*idx++=j+1;*idx++=j+4;
            }
        }
        mesh=dst;
    }
    unsigned ch=t->channels;t->channels=0;t->indCount=0;
    int ok=drawMesh(mesh,0,view,count,0);
    t->indCount=1;t->channels=ch;
    return ok;
}
extern unsigned ddTrack220,ddParts220[6];
static __attribute__((noinline)) int ddTimed220(const DDMesh *m,unsigned sh,
        const float (*view)[3][4],unsigned n,int simple,unsigned part){
    unsigned start=(unsigned)svcGetSystemTick();
    int result=drawMesh(m,sh,view,n,simple);
    ddParts220[part]+=(unsigned)svcGetSystemTick()-start;
    ++ddParts220[part+3];
    return result;
}
int ddDrawShape(const DDMesh *mesh,unsigned shape,const float (*view)[3][4],unsigned count){
    if(__builtin_expect(!shape&&ddTextures.indCount==1&&ddTextures.tev[0].badRGB==130,0)){
        int ok=ddFire130(mesh,view,count);if(ok>=0)return ok;
    }
    if(__builtin_expect(ddTrack220 && mesh && mesh->vertexCount==84 &&
       mesh->indexCount==120 && shape<2,0))
        return ddTimed220(mesh,shape,view,count,0,shape==1?0:1);
    return drawMesh(mesh,shape,view,count,0);
}
extern const float (*ddSimpleView(void))[3][4];

// B107. Use the existing per-frame arena. The original packed indices cover
// one contiguous span. Rebase only this span, never copy a complete course.
// GX IA8 is tiled in 4x4 texels. Its alpha supplies S and intensity
// supplies T. Wrap the four neighbours independently on the 32x32 map.
static inline float fountain178(const unsigned char *data,unsigned x,unsigned y,unsigned ch){
    x&=31;y&=31;
    return data[32*((y>>2)*8+(x>>2))+2*((y&3)*4+(x&3))+ch];
}
static const DDMesh *shore107(const DDMesh *src,unsigned shape){
    const DDTextures *t=&ddTextures;
    const DDImage *im=t->image+1;
    const unsigned char *raw=(const unsigned char*)src;
    const DDMeshShape *sh=(const DDMeshShape*)(raw+src->shapes)+shape;
    const int fountain=src->shapeCount==3&&src->groupCount==3&&!shape&&src->vertexCount==306&&src->indexCount==1296;
    if(sh->count!=1||sh->first>=src->groupCount||t->gens!=2||!t->copyUV||
       t->count!=1||!t->transformed[1]||!im->data||
       (fountain?(im->fmt!=3||im->w!=32||im->h!=32):(im->fmt!=1||im->w!=64||im->h!=64))||im->s!=1||im->t!=1||t->indCount!=1)return NULL;
    const DDMeshGroup *g=(const DDMeshGroup*)(raw+src->groups)+sh->first;
    unsigned lo,n,nix;int ys=0;
    switch(src->shapeCount){
        case 2:lo=0;n=25;nix=72;break;
        case 3:if(!fountain||g->first||!t->transformed[0])return NULL;lo=0;n=39;nix=144;ys=4;break;
        case 4:lo=109;n=44;nix=180;break;
        case 22:lo=16935;n=40;nix=156;break;
        case 17:
            if(shape!=2||g->first!=8766||!t->transformed[0])return NULL;
            lo=4925;n=70;nix=312;ys=3;break;
        case 18:if(shape!=11||t->transformed[0]||g->first!=24780)return NULL;lo=13546;n=19;nix=57;ys=2;break;
        case 19:lo=16681;n=214;nix=759;ys=1;break;
        default:return NULL;
    }
    if(lo+n>src->vertexCount||g->count!=nix||src->indexCount<nix||g->first>src->indexCount-nix||
       !t->image[0].data||t->image[0].fmt!=((ys==1||ys==3)?14:0)||t->image[0].w!=((ys==1||ys==2||ys==4)?128:256)||
       t->image[0].h!=t->image[0].w||(!ys&&!t->transformed[0]))return NULL;
    float a=1,b=0,c=0,d=1;
    if(t->transformed[0]){a=t->uv[0][0];b=t->uvCross[0][0];c=t->uvCross[0][1];d=t->uv[0][1];}
    float det=a*d-b*c;
    if(!(det>.0001f||det<-.0001f))return NULL;
    // GX signed fixed coefficients truncate to 17, 15 or 5. Both axes use
    // the same I8 intensity. Map the displacement back through base SRT.
    float k=(ys==2?15.f:ys==1?5.f:17.f)/(64.f*t->image[0].w*det);
    float du=(d-b)*k,dv=(a-c)*k;
    unsigned vo=sizeof(DDMesh)+sizeof(*sh)+sizeof(*g),io=vo+n*sizeof(DDMeshVertex);
    DDMesh *out=ddClusterArena(io+2*nix);
    if(!out)return NULL;
    *out=(DDMesh){1,1,n,nix,sizeof(DDMesh),sizeof(DDMesh)+sizeof(*sh),vo,io};
    unsigned char *dst=(unsigned char*)out;
    DDMeshShape *os=(DDMeshShape*)(dst+out->shapes);*os=*sh;os->first=0;
    DDMeshGroup *og=(DDMeshGroup*)(dst+out->groups);*og=*g;og->first=0;
    uint16_t *idx=(uint16_t*)(dst+io);
    const uint16_t *orig=(const uint16_t*)(raw+src->indices)+g->first;
    for(unsigned i=0;i<nix;i++){
        unsigned j=orig[i]-lo;if(j>=n)return NULL;idx[i]=j;
    }
    DDMeshVertex *v=(DDMeshVertex*)(dst+vo);
    __builtin_memcpy(v,(const DDMeshVertex*)(raw+src->vertices)+lo,n*sizeof(*v));
    if(fountain){
        const float scale=1.f/(64.f*128.f*det);
        for(unsigned i=0;i<n;++i){
            float s=v[i].uv[0],h=v[i].uv[1];
            float x=(t->uv[1][0]*s+t->uvCross[1][0]*h+t->uv[1][2])*32-.5f;
            float y=(t->uv[1][1]*h+t->uvCross[1][1]*s+t->uv[1][3])*32-.5f;
            if(!(x>=-65536&&x<=65536&&y>=-65536&&y<=65536))return NULL;
            int l=(int)x,r=(int)y;l-=l>x;r-=r>y;x-=l;y-=r;
            float w[2];
            for(unsigned j=0;j<2;j++){
                float top=fountain178(im->data,l,r,j)*(1-x)+fountain178(im->data,l+1,r,j)*x;
                float bot=fountain178(im->data,l,r+1,j)*(1-x)+fountain178(im->data,l+1,r+1,j)*x;
                w[j]=(top*(1-y)+bot*y-128.f)*(j?2.f:5.f);
            }
            v[i].uv[0]+=(d*w[0]-b*w[1])*scale;
            v[i].uv[1]+=(a*w[1]-c*w[0])*scale;
        }
        return out;
    }
    for(unsigned i=0;i<n;i++){
        float s=v[i].uv[0],h=v[i].uv[1];
        float x=(t->uv[1][0]*s+t->uvCross[1][0]*h+t->uv[1][2])*64-.5f;
        float y=(t->uv[1][1]*h+t->uvCross[1][1]*s+t->uv[1][3])*64-.5f;
        if(!(x>=-65536&&x<=65536&&y>=-65536&&y<=65536))return NULL;
        int l=(int)x,r=(int)y;l-=l>x;r-=r>y;x-=l;y-=r;
        float top=shoreI8(im->data,l,r)*(1-x)+shoreI8(im->data,l+1,r)*x;
        float bot=shoreI8(im->data,l,r+1)*(1-x)+shoreI8(im->data,l+1,r+1)*x;
        float w=top*(1-y)+bot*y-128;
        v[i].uv[0]+=w*du;v[i].uv[1]+=w*dv;
    }
    return out;
}
// Inputs verified against the two original course meshes. No changes to
// object seas, underwater transitions, or other tracks using shared materials.
static __attribute__((noinline)) int ddFlatWater220(const DDMesh *mesh,unsigned shape,int wet){
    DDTextures *t=&ddTextures;
    DDStage old=t->tev[0];
    unsigned count=t->count,gens=t->gens,ind=t->indCount,ind0=t->indirect[0];
    unsigned copy=t->copyUV,transform=t->transformed[1],bad=t->badGen[1];
    const DDMesh *wave=t->waveMesh;
    t->indCount=t->indirect[0]=t->copyUV=t->transformed[1]=t->badGen[1]=0;
    t->count=t->gens=1;t->waveMesh=NULL;
    // The I4 wave uses the authored first scroll and the white vertex colour.
    if(!wet&&shape==14)t->tev[0]=(DDStage){{15,8,10,15},{7,4,5,7},0,0,0,0};
    const float (*view)[3][4]=ddSimpleView();
    int result=wet&&ddTrack220?ddTimed220(mesh,shape,view,1,1,2):drawMesh(mesh,shape,view,1,1);
    t->count=count;t->gens=gens;t->indCount=ind;t->indirect[0]=ind0;
    t->copyUV=copy;t->transformed[1]=transform;t->badGen[1]=bad;
    t->waveMesh=wave;t->tev[0]=old;
    return result;
}
int ddDrawSimple(const DDMesh *mesh,unsigned shape){
    if(__builtin_expect(mesh&&shape>=14&&shape<=20,0)){
        const DDTextures *t=&ddTextures;
        const DDImage *im=t->image;
        if(mesh->vertexCount==14873&&mesh->indexCount==34878&&mesh->shapeCount==21&&
           (shape==19||shape==20)&&t->indCount==1&&t->count==1&&t->gens==2&&
           im->fmt==0&&im->w==128&&im->h==128&&im[1].fmt==1&&im[1].w==64&&im[1].h==64)
            return ddFlatWater220(mesh,shape,1);
        if(mesh->vertexCount==18791&&mesh->indexCount==45962&&mesh->shapeCount==19&&
           t->gens==2&&im->w==128){
            if(shape==15&&t->indCount==1&&t->count==1&&im->fmt==14&&im->h==128)
                return ddFlatWater220(mesh,shape,0);
            if(shape==14&&!t->indCount&&t->count==2&&im->fmt==0&&im->h==128)
                return ddFlatWater220(mesh,shape,0);
            if(shape==18&&im->fmt==0&&im->h==64&&t->count==2)return 1;
        }
    }
    return drawMesh(mesh,shape,ddSimpleView(),1,1);
}
// PICA has no GX line/point rasterizer. Emit one triangle list per GXBegin.
// Endpoint W signs reverse at the far end as the tangent reverses.
typedef struct {float xyz[3];u8 rgba[4];float uv[2],other[4];} WideVertex;
_Static_assert(sizeof(WideVertex)==40,"wide vertex stride");
static void expand(const DDState *s,const DDVertex *v,WideVertex *out,unsigned count,int points){
    static const unsigned char corners[6]={0,1,2,2,1,3};
    static const float offsets[]={0,1.f/16,1.f/8,1.f/4,1.f/2,1};
    unsigned id=points?s->pointOffset:s->lineOffset;
    float step=((points?s->pointTex:s->lineTex)&1)&&id<6?offsets[id]:0;
    for(unsigned i=0;i<count;i++){
        const DDVertex *pair=v+(s->primitive==0xa8?2*i:i);
        for(unsigned j=0;j<6;j++,out++){
            unsigned corner=corners[j],end=corner>>1,side=corner&1;
            const DDVertex *src=pair+(points?0:end);
            __builtin_memcpy(out,src,24);
            out->uv[0]+=step*side;
            if(points){
                out->uv[1]+=step*end;
                out->other[0]=side?1:-1;out->other[1]=end?-1:1;
                out->other[2]=out->other[3]=0;
            }else{
                __builtin_memcpy(out->other,pair[!end].xyz,12);
                out->other[3]=(side^end)?1:-1;
            }
        }
    }
}
static struct {unsigned verts,indices;} ddCast186;
// Optional six-index pattern for each of the two PAL JPA camera-facing quads.
 // This immutable 256-byte index page is allocated only during graphics startup, never on a race tick.
 // It is released only AFTER C3D_Fini has drained the queue. On any allocation/flush failure
 // preserve the two original SDK fans; the game never depends on this private page.
 static u16 *ddPair8Index;
 void ddPair8Page(int start){
  if(!start){if(ddPair8Index)linearFree(ddPair8Index);ddPair8Index=NULL;return;}
  if(ddPair8Index||linearSpaceFree()<0x40000)return;
  // J225. Prefix of 12 indices remains exactly the two original fans.
  // This page is immutable for the whole lifetime of all graphics queues.
  static const u16 fan[6]={0,1,2,0,2,3};
  u16* page=linearMemAlign(256,128);if(!page)return;
  for(unsigned q=0;q<20;++q)for(unsigned i=0;i<6;++i)page[q*6+i]=4*q+fan[i];
  __builtin_memset(page+120,0,16);
  if(R_FAILED(GSPGPU_FlushDataCache(page,256))){linearFree(page);return;}
  ddPair8Index=page;
 }
static void drawArrays(const DDState *s,unsigned n,const DDVertex *v,unsigned owner202){
    if(__builtin_expect(ddCast186.indices!=0,0)){
        unsigned *stats=P186;
        ++stats[7]; stats[8]+=ddCast186.verts; stats[9]+=ddCast186.indices;
        C3D_DrawElements(GPU_TRIANGLES,ddCast186.indices,C3D_UNSIGNED_SHORT,v+ddCast186.verts);
        return;
    }
    P186[10]+=s->primitive==0x80?(n+3)/4:1;
    if(s->primitive==0x80){
        if(n==8 && ddParticleActive && ddPair8Index){
            // Same 8 transformed vertices, same provoking vertices, winding, triangles, TEV,
            // depth/stencil ops. This function is called independently by color, alpha replay
            // and depth overrides; never move a primitive across a pass or packet boundary.
            // No token in an ordinary/unknown transaction: use the original
            // fail-closed indexed entry, exactly like all other indexed writers.
            if(owner202)ddN8Owned202(ddPair8Index);
            else C3D_DrawElements(GPU_TRIANGLES,12,C3D_UNSIGNED_SHORT,ddPair8Index);
            return;
        }
        for(unsigned i=0;i<n;i+=4)C3D_DrawArrays(GPU_TRIANGLE_FAN,i,4);
    }else{
        C3D_DrawArrays(s->primitive==0x90||s->primitive>=0xa8?GPU_TRIANGLES:
            s->primitive==0x98?GPU_TRIANGLE_STRIP:GPU_TRIANGLE_FAN,0,n);
    }
}
// A single JPA pass can draw hundreds of copies of the same quad. Keep
// the original order, with each quad selecting its own three palette rows.
// Vertices and indices stay in the linear frame arena through the fence.
extern void *ddClusterArena(unsigned);
static struct {
    DDState state;
    DDTextures textures;
    uint16_t *indices;
    DDMeshVertex *vertices;
    unsigned count;
} quads;
unsigned ddParticleActive,ddParticleQuads,ddParticleDraws;
extern unsigned ddParticleTint;
const void *ddJPAPage150;unsigned ddJPACrystal151;static unsigned queuedRecipe150;
static unsigned ddJPARamp150(const DDState*s){
 static const DDStage target={{4,2,8,15},{7,4,1,7},0,0,0,0};const DDTextures*t=&ddTextures;
 if(!ddParticleActive||s->primitive!=0x80||t->gens!=1||t->count!=1||t->indCount||t->indirect[0]||t->badGen[0]||t->swapMode[0]||t->swapTable[0]||t->envEnabled||t->uiValid3||t->waveMesh||t->sourceMesh||!ddJPAPage150||ddJPAPage150!=t->image[0].data||s->blend[0]>1||!t->image[0].data||(t->image[0].fmt!=3&&t->image[0].fmt!=0&&!(ddJPACrystal151==2&&t->image[0].fmt<=3)&&(t->image[0].fmt!=1||!ddJPACrystal151||t->image[0].w!=128||t->image[0].h!=128))||memcmp(t->tev,&target,sizeof target))return 0;
 return 2;
}
static int vertexTint(void){
    static const DDStage tint={{15,15,15,2},{7,4,1,7},0,0,0,0};
    return ddTextures.count==1&&ddTextures.gens&&!ddTextures.badGen[0]&&
        !ddTextures.indCount&&!ddTextures.indirect[0]&&!ddTextures.swapMode[0]&&
        !ddTextures.swapTable[0]&&!__builtin_memcmp(ddTextures.tev,&tint,sizeof tint);
}
void ddFlushParticles(void){
    unsigned n=quads.count;
    if(!n)return;
    quads.count=0;
    C3D_BufInfo *buf=C3D_GetBufInfo();
    BufInfo_Init(buf);
    if(BufInfo_Add(buf,quads.vertices,sizeof(DDMeshVertex),6,0x543210)<0){
        ++ddPicaRejected;
        if(replay)endReplay();
        return;
    }
    ++ddPicaDrawSerial;
    ++ddParticleDraws;ddBlend233[ddLowerUI!=0][0]+=n;++ddBlend233[ddLowerUI!=0][1];
    if(__builtin_expect(known199.b<256,0)){
        int k199=ddAlphaClass199(&quads.state,replay);ddAlphaEnter199(k199);
        if(k199>=2){ddCmd120(n*6,quads.indices);alphaPass(&quads.state);endReplay();return;}
    }
    ddCmd120(n*6,quads.indices);
    if(replay){++ddBlend233[ddLowerUI!=0][2];alphaPass(&quads.state);ddCmd120(n*6,quads.indices);endReplay();}
}
extern int ddParticleBytesEqual151(const void*,const void*,unsigned);
static int queueParticle(const DDState *s,const DDVertex *v,unsigned n){
    if(!ddParticleActive||s->primitive!=0x80||n!=4||earlyWrite(s)||
       (s->blend[0]&&(s->blend[1]>=6||s->blend[2]>=6))||ddTextures.envEnabled)return 0;
    int tint=vertexTint();if(!tint)tint=ddJPARamp150(s);
    if(quads.count&&queuedRecipe150!=(unsigned)tint)ddFlushParticles();
    if(tint)quads.textures.reg[1]=ddTextures.reg[1];
    if(quads.count&&(!ddParticleBytesEqual151(s->projection,quads.state.projection,sizeof(*s)-sizeof(s->pos))||
                    !ddParticleBytesEqual151(&quads.textures,&ddTextures,sizeof ddTextures)))
        ddFlushParticles();
    // Both pages live in linear memory. Do not use an index before the
    // current SDK attribute base. All other paths retain the local fan table.
    int shared225=quads.count?quads.indices==ddPair8Index:0;
    if(!quads.count&&ddPair8Index){
        unsigned origin;__builtin_memcpy(&origin,ddTailContext92+64,4);
        unsigned addr=osConvertVirtToPhys(ddPair8Index);
        shared225=addr&&addr>=origin;
    }
    unsigned bytes=4*sizeof(DDMeshVertex)+((quads.count||shared225)?0:60*sizeof(uint16_t));
    if(bytes>remaining*sizeof(DDVertex))return 0;
    DDVertex input[4];
    __builtin_memcpy(input,v,sizeof input);
    if(!quads.count){
        queuedRecipe150=tint;
        ddParticleTint=tint;
        int ready=setup(s,0);
        ddParticleTint=0;
        if(ready<=0)return 1;
        setMode(1);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,shade,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,regRGB,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,regAlpha,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,needNormal,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,reflection,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,baseReflection,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,copyUV,true);
        quads.state=*s;
        quads.textures=ddTextures;
        uint16_t *base225=ddClusterArena(bytes);
        quads.indices=shared225?ddPair8Index:base225;
        quads.vertices=(DDMeshVertex*)(shared225?base225:base225+60);
    }else ddClusterArena(bytes);
    unsigned k=quads.count++;
    C3D_FVec *rows=C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,palette+3*k,3);
    for(unsigned r=0;r<3;r++)rows[r]=row(s->pos[r]);
    for(unsigned i=0;i<4;i++){
        DDMeshVertex *dst=quads.vertices+4*k+i;
        __builtin_memcpy(dst->pos,input[i].xyz,12);
        dst->pos[3]=(float)(3*k);
        if(tint)__builtin_memcpy(dst->rgba,&ddTextures.reg[1],4);
        else __builtin_memcpy(dst->rgba,input[i].rgba,4);
        __builtin_memcpy(dst->uv,input[i].uv,8);
        __builtin_memset(dst->normal,0,12);
        __builtin_memcpy(dst->uv1,input[i].uv,8);
        dst->texRow=0;
    }
    static const unsigned char fan[6]={0,1,2,0,2,3};
    if(!shared225)for(unsigned i=0;i<6;i++)quads.indices[6*k+i]=4*k+fan[i];
    ++ddParticleQuads;
    // Direct four-vertex JPA only. needNormal is disabled for this pass.
    // The adjacent 30 registers can hold ten more transforms. Lit meshes
    // republish all referenced normal rows. Additive or source-over, same order, Z read-only.
    // Their RGB never reads destination alpha. Stencil coverage is a union.
    if(quads.count==20 || (quads.count==10 && (!shared225||!replay||kartStencil168||ddLowerUI||
       s->blend[0]!=1||s->blend[1]!=4||(s->blend[2]!=1&&s->blend[2]!=5)||s->depth[2]||
       s->alphaTest!=0x700||!s->alphaWrite||s->pixelFmt!=1||!s->colorWrite||
       palette!=11||normals!=palette+30||!s->dstEnabled||ddTextures.indCount)))
        ddFlushParticles();
    return 1;
}

// The WCourse window: 8-bit indirect sample from an I4 source, S/T/U bias,
// 2x3 signed fixed matrix, then a repeating I4 image.  Resolve the lookup
// at each covered landscape pixel centre; do not pretend an indirect map is
// another colour combiner or approximate the original ripple with a mesh.
static unsigned char uiWarpPixels[512*256],uiWarpBase[128*64],uiWarpField[32*32];
extern void *ddMenuAlloc300(void*,unsigned);
unsigned ddUIWarpDraws,ddUIWarpPixels; static unsigned uiWarpEpoch;
static void uiUnpack4(unsigned char *dst,const DDImage *im){
    unsigned width=im->w;
    for(unsigned y=0;y<im->h;y++)for(unsigned x=0;x<width;x++){
        unsigned off=((y/8)*(width/8)+x/8)*32+(y&7)*4+((x&7)/2);
        unsigned value=im->data[off];dst[y*width+x]=17*((x&1)?(value&15):(value>>4));
    }
}
static int uiWrap(int x,int mask,int repeat){return repeat?(x&mask):x<0?0:x>mask?mask:x;}
static inline __attribute__((always_inline)) int uiLinear(const unsigned char *p,int w,int h,int s,int t,int ws,int wt){
    s-=64;t-=64;int dx=s&127,dy=t&127;s>>=7;t>>=7;
    int l=uiWrap(s,w-1,ws),r=uiWrap(s+1,w-1,ws),top=w*uiWrap(t,h-1,wt),bot=w*uiWrap(t+1,h-1,wt);
    int a=p[top+l],b=p[bot+l];
    a=a*128+((int)p[top+r]-a)*dx;b=b*128+((int)p[bot+r]-b)*dx;
    return (a*128+(b-a)*dy)>>14;
}
static int uiPow2(int n){int x=8;while(x<n)x*=2;return x;}
extern int ddRasterBandStart(void(*)(void*,unsigned,unsigned),void*,unsigned,unsigned);extern void ddRasterBandWait(void);
unsigned ddUiBandJobs[3],ddUiBandPixels[3];unsigned long long ddUiBandWaitTicks[3];
typedef struct{int x0,x1,y0,W;float sy;const float*y;const DDVertex*v;const DDTextures*t;const float(*cols)[4];const int*lineX;int separable,canFlat;const unsigned char*flat;const short(*delta)[2];} DdBandCourse;
static void ddBandCourse(void*ptr,unsigned lo,unsigned hi){const DdBandCourse*q=ptr;int x0=q->x0,x1=q->x1,y0=q->y0,W=q->W;float sy=q->sy;const float*y=q->y;const DDVertex*v=q->v;const DDTextures*t=q->t;int separable=q->separable,canFlat=q->canFlat;const float(*cols)[4]=q->cols;const int*lineX=q->lineX;const unsigned char*flat=q->flat;const short(*delta)[2]=q->delta;
for(int Y=(int)lo;Y<(int)hi;Y++){
        float vv=v[0].uv[1]+(Y+.5f-y[0])*sy;
        float row[]={t->uvCross[0][0]*vv,t->uv[0][1]*vv,t->uvCross[1][0]*vv,t->uv[1][1]*vv};
        int scanY=(int)((row[1]+t->uv[0][3])*(64*128));
        for(int X=x0;X<x1;X++){
            const float *col=cols[X];
            int q0=separable?lineX[X]:(int)((col[0]+row[0]+t->uv[0][2])*(128*128));
            int q1=separable?scanY:(int)((col[1]+row[1]+t->uv[0][3])*(64*128));
            unsigned i=X-x0,j=Y-y0,k=((j>>2)*(W>>3)+(i>>3))*32+(j&3)*8+(i&7);
            if(canFlat){
                unsigned flatValue=flat[(((q1-64)>>7)&63)*128+(((q0-64)>>7)&127)];
                if(flatValue!=1){uiWarpPixels[k]=flatValue;continue;}
            }
            int q2=(int)((col[2]+row[2]+t->uv[1][2])*(32*128));
            int q3=(int)((col[3]+row[3]+t->uv[1][3])*(32*128));
            const short *d=delta[uiLinear(uiWarpField,32,32,q2,q3,0,1)];
            int pixel=uiLinear(uiWarpBase,128,64,q0+d[0],q1+d[1],1,1);
            uiWarpPixels[k]=pixel;
        }
    }
}
int ddCourseWarp(const DDState *st,const DDVertex *v,unsigned n,unsigned gw,unsigned gh){
    DDTextures *t=&ddTextures;DDStage *s=t->tev;const DDImage *b=t->image,*f=b+1;const DDIndirectOp *op=ddIndirect.op;
    if(n!=4||!gw||!gh||st->primitive!=0x80||st->projectionType!=1||
       t->indCount!=1||t->count!=1||t->gens!=2||t->envEnabled||!t->indirect[0]||t->badGen[0]||t->badGen[1]||
       t->swapMode[0]||t->swapTable[0]||s->badRGB||s->badAlpha||s->coord||s->map||memcmp(s->rgb,(unsigned char[]){2,4,8,15},4)||memcmp(s->alpha,(unsigned char[]){7,7,7,5},4)||
       op->source||op->format||op->bias!=7||op->matrix!=1||op->wrapS||op->wrapT||op->add||op->lod||op->alpha||
       ddIndirect.coord[0]!=1||ddIndirect.map[0]!=1||ddIndirect.scaleS[0]||ddIndirect.scaleT[0]||ddIndirect.exponent[0]!=-1||
       !b->data||!f->data||b->fmt||f->fmt||b->w!=128||b->h!=64||f->w!=32||f->h!=32||
       b->s!=1||b->t!=1||f->s||f->t!=1||b->min!=1||b->mag!=1||f->min!=1||f->mag!=1||
       !t->transformed[0]||!t->transformed[1]||!st->viewportSet)return 0;
    // Our affine derivation is exact only for the unskewed, orthographic
    // rectangle. Other geometry and sampler modes stay on the ordinary path.
    if(st->pos[0][1]||st->pos[1][0]||st->pos[0][2]||st->pos[1][2]||
       st->projection[0][1]||st->projection[0][2]||st->projection[1][0]||st->projection[1][2]||
       st->projection[3][0]||st->projection[3][1]||st->projection[3][2]||st->projection[3][3]!=1||
       v[0].xyz[0]!=v[3].xyz[0]||v[1].xyz[0]!=v[2].xyz[0]||v[0].xyz[1]!=v[1].xyz[1]||v[2].xyz[1]!=v[3].xyz[1]||
       v[0].uv[0]!=v[3].uv[0]||v[1].uv[0]!=v[2].uv[0]||v[0].uv[1]!=v[1].uv[1]||v[2].uv[1]!=v[3].uv[1])return 0;
    unsigned l,r,top,bot;
    if(!ddRange(st->viewport[0]+.5f,st->viewport[2]+.5f,gw,400,&l,&r)||!ddRange(st->viewport[1]+.5f,st->viewport[3]+.5f,gh,240,&top,&bot))return 0;
    float x[2],y[2];
    for(int j=0;j<2;j++){const DDVertex *p=j?v+2:v;
        float xx=st->pos[0][0]*p->xyz[0]+st->pos[0][3],yy=st->pos[1][1]*p->xyz[1]+st->pos[1][3];
        x[j]=400-r+(r-l)*.5f*(1+st->projection[0][0]*xx+st->projection[0][3]);
        y[j]=240-bot+(bot-top)*.5f*(1-st->projection[1][1]*yy-st->projection[1][3]);
    }
    float du=v[2].uv[0]-v[0].uv[0],dv=v[2].uv[1]-v[0].uv[1];
    if(!(x[0]>=-2000&&x[1]<=2000&&x[1]>x[0]&&y[0]>=-2000&&y[1]<=2000&&y[1]>y[0])||du==0||dv==0)return 0;
    int x0=(int)floorf(x[0]),x1=(int)ceilf(x[1]),y0=(int)floorf(y[0]),y1=(int)ceilf(y[1]);
    if(x0<0)x0=0;if(x1>400)x1=400;if(y0<0)y0=0;if(y1>240)y1=240;
    if(x0>=x1||y0>=y1)return 2; // No sample falls inside the viewport.
    int W=uiPow2(x1-x0),H=uiPow2(y1-y0),coeff[2]={0,0};
    for(int k=0;k<2;k++)for(int j=0;j<3;j++){
        float a=ddIndirect.matrix[0][k][j];if(!(a> -1.001f&&a<1.f))return 0;
        // Retail GXSetIndTexMtx: multiply by 1024, fctiwz, mask 11 bits.
        coeff[k]+=(int)(a*1024.f);
    }
    static unsigned char knownBase[4096],knownField[512],flat[128*64],horizontal[128*64];static int initialized;
    if(!initialized||memcmp(knownBase,b->data,sizeof knownBase)){uiUnpack4(uiWarpBase,b);memcpy(knownBase,b->data,sizeof knownBase);
        // A shifted bilinear lookup cannot change a uniform neighbourhood.
        // I4 expands to multiples of 17, so 1 is an unambiguous nonflat flag.
        for(int y=0;y<64;y++)for(int x=0;x<128;x++){
            int value=uiWarpBase[y*128+x];
            for(int j=-2;j<=3;j++)if(uiWarpBase[128*y+((x+j)&127)]!=value){value=1;break;}
            horizontal[y*128+x]=value;
        }
        for(int y=0;y<64;y++)for(int x=0;x<128;x++){
            int value=horizontal[y*128+x];
            for(int j=-2;value!=1&&j<=3;j++)if(horizontal[128*((y+j)&63)+x]!=value)value=1;
            flat[y*128+x]=value;
        }}
    if(!initialized||memcmp(knownField,f->data,sizeof knownField)){uiUnpack4(uiWarpField,f);memcpy(knownField,f->data,sizeof knownField);}
    initialized=1;
    short delta[256][2];for(int d=0;d<256;d++)for(int j=0;j<2;j++)delta[d][j]=(coeff[j]*(d-128))>>4;
    float sx=du/(x[1]-x[0]),sy=dv/(y[1]-y[0]);
    static float cols[400][4];static int lineX[400];
    int separable=t->uvCross[0][0]==0&&t->uvCross[0][1]==0;
    int canFlat=(coeff[0]>=-32&&coeff[0]<=32&&coeff[1]>=-32&&coeff[1]<=32);
    for(int X=x0;X<x1;X++){
        float uu=v[0].uv[0]+(X+.5f-x[0])*sx;
        cols[X][0]=t->uv[0][0]*uu;lineX[X]=(int)((cols[X][0]+t->uv[0][2])*(128*128));cols[X][1]=t->uvCross[0][1]*uu;
        cols[X][2]=t->uv[1][0]*uu;cols[X][3]=t->uvCross[1][1]*uu;
    }
    DdBandCourse band={x0,x1,y0,W,sy,y,v,t,cols,lineX,separable,canFlat,flat,delta};unsigned pixels=(unsigned)(x1-x0)*(y1-y0);
    unsigned split=y0+(((y1-y0)/2+3)&~3);int async=pixels>=2048u&&split>(unsigned)y0&&split<(unsigned)y1&&ddRasterBandStart(ddBandCourse,&band,split,(unsigned)y1);
    ddBandCourse(&band,(unsigned)y0,async?split:(unsigned)y1);
    if(async){unsigned long long ts=svcGetSystemTick();ddRasterBandWait();ddUiBandWaitTicks[0]+=svcGetSystemTick()-ts;++ddUiBandJobs[0];ddUiBandPixels[0]+=pixels;}
    float a=(x[1]-x[0])/du,bv=(y[1]-y[0])/dv;
    *t->image=(DDImage){.data=uiWarpPixels,.w=W,.h=H,.fmt=1,.s=0,.t=0,.min=0,.mag=0,.slot=255};
    t->indCount=0;t->indirect[0]=0;t->gens=1;t->uvCross[0][0]=t->uvCross[0][1]=0;
    t->uv[0][0]=a/W;t->uv[0][1]=bv/H;t->uv[0][2]=(x[0]-x0-a*v[0].uv[0])/W;t->uv[0][3]=(y[0]-y0-bv*v[0].uv[1])/H;
    // The mutable upload cache must recompare emitted texels if a split/duplicate
    // draw occurs inside a frame. Its in-flight page is never overwritten.
    t->epoch=++uiWarpEpoch;
    ++ddUIWarpDraws;ddUIWarpPixels+=(x1-x0)*(y1-y0);
    return 1;
}


#include <stdlib.h>
// Select Mode's grand prix pane has THREE texture looks, not a WCourse tint:
// entry_grandprix_checker1 (IA4, indirect), light2_repeat (I4, indirect),
// and light2_repeat (I4, DIRECT). Preserve each PREV saturation and SUB.
// Render only this axis-aligned authored J2D setup at physical pixel centres.
static unsigned char *uiSelectPixels;static unsigned uiSelectCapacity,uiSelectSerial;
unsigned ddSelectWarpDraws,ddSelectWarpPixels;
static int uiSelectSat(int value){return value<0?0:value>255?255:value;}
typedef struct{int x0,x1,y0,W;float sy;const float*y;const DDVertex*v;const DDTextures*t;float(*col)[6];int(*delta)[2];const unsigned char *field,*baseI,*baseA;unsigned char(*baseRGB)[3],(*addRGB)[3],(*subRGB)[3];} DdBandSelect;
static void ddBandSelect(void*ptr,unsigned lo,unsigned hi){const DdBandSelect*q=ptr;int x0=q->x0,x1=q->x1,y0=q->y0,W=q->W;float sy=q->sy;const float*y=q->y;const DDVertex*v=q->v;const DDTextures*t=q->t;float(*col)[6]=q->col;int(*delta)[2]=q->delta;const unsigned char*field=q->field,*baseI=q->baseI,*baseA=q->baseA;unsigned char(*baseRGB)[3]=q->baseRGB,(*addRGB)[3]=q->addRGB,(*subRGB)[3]=q->subRGB;
for(int Y=(int)lo;Y<(int)hi;Y++){
   float v0=v[0].uv[1]+(Y+.5f-y[0])*sy;
   float row[]={t->uvCross[0][0]*v0,t->uv[0][1]*v0,t->uvCross[1][0]*v0,t->uv[1][1]*v0,t->uiRows3[0][1]*v0,t->uiRows3[1][1]*v0};
   for(int X=x0;X<x1;X++){
      float *c=col[X];int s0=(int)((c[0]+row[0]+t->uv[0][2])*8192.f),t0=(int)((c[1]+row[1]+t->uv[0][3])*4096.f);
      int s1=(int)((c[2]+row[2]+t->uv[1][2])*4096.f),t1=(int)((c[3]+row[3]+t->uv[1][3])*4096.f);
      int s2=(int)((c[4]+row[4]+t->uiRows3[0][3])*4096.f),t2=(int)((c[5]+row[5]+t->uiRows3[1][3])*4096.f);
      int *offset=delta[uiLinear(field,32,32,s1,t1,0,1)];
      int i0=uiLinear(baseI,64,32,s0+offset[0],t0+offset[1],0,0);
      int a=uiLinear(baseA,64,32,s0+offset[0],t0+offset[1],0,0);
      int iw=uiLinear(field,32,32,s2+offset[0],t2+offset[1],0,1),id=uiLinear(field,32,32,s2,t2,0,1);
      // GX RGBA8 block: 4x4, AR plane then GB plane.
      unsigned xx=X-x0,yy=Y-y0,k=((yy/4)*(W/4)+xx/4)*64+((yy&3)*4+(xx&3))*2;
      unsigned char rgb[3];for(int j=0;j<3;j++)rgb[j]=uiSelectSat(uiSelectSat(baseRGB[i0][j]+addRGB[iw][j])-subRGB[id][j]);
      uiSelectPixels[k]=a;uiSelectPixels[k+1]=rgb[0];uiSelectPixels[k+32]=rgb[1];uiSelectPixels[k+33]=rgb[2];
   }
 }
}
int ddSelectWarp(const DDState *st,const DDVertex *v,unsigned n,unsigned gw,unsigned gh){
 extern unsigned char ddSelectSub[16],ddSelectChannel[16];extern short ddSelectReg[4][4];
 DDTextures *t=&ddTextures;const DDStage *s=t->tev;const DDImage *b=t->image,*f=b+1,*d=b+2;
 static const DDStage match[3]={{{3,12,8,2},{7,4,5,7},0,0,0,0},{{6,15,8,0},{0,7,7,7},0,0,2,2},{{15,14,8,0},{7,7,7,0},1,6,2,2}};
 static const DDIndirectOp indirect={0,0,7,1,0,0,0,0,0},direct={0};
 if(!ddSelectSub[2]||ddSelectSub[0]||ddSelectSub[1]||ddSelectChannel[0]!=4||n!=4||!gw||!gh||st->primitive!=0x80||st->projectionType!=1||!st->viewportSet||
    t->count!=3||t->gens!=3||t->indCount!=1||t->envEnabled||!t->indirect[0]||!t->indirect[1]||t->indirect[2]||
    t->swapMode[0]||t->swapMode[1]||t->swapMode[2]||t->swapTable[0]||memcmp(s,match,sizeof match)||
    t->badGen[0]||t->badGen[1]||t->badGen[2]||!t->transformed[0]||!t->transformed[1]||!t->uiValid3||
    memcmp(ddIndirect.op,&indirect,sizeof indirect)||memcmp(ddIndirect.op+1,&indirect,sizeof indirect)||memcmp(ddIndirect.op+2,&direct,sizeof direct)||
    ddIndirect.coord[0]!=1||ddIndirect.map[0]!=1||ddIndirect.scaleS[0]||ddIndirect.scaleT[0]||ddIndirect.exponent[0]!=-5||
    !b->data||!f->data||f->data!=d->data||b->fmt!=2||b->w!=64||b->h!=32||f->fmt||d->fmt||f->w!=32||f->h!=32||d->w!=32||d->h!=32||
    b->s||b->t||f->s||f->t!=1||d->s||d->t!=1||b->min!=1||b->mag!=1||f->min!=1||f->mag!=1||d->min!=1||d->mag!=1||t->kColor[2]<12||t->kColor[2]>15)return 0;

    // Our affine derivation is exact only for the unskewed, orthographic
    // rectangle. Other geometry and sampler modes stay on the ordinary path.
    if(st->pos[0][1]||st->pos[1][0]||st->pos[0][2]||st->pos[1][2]||
       st->projection[0][1]||st->projection[0][2]||st->projection[1][0]||st->projection[1][2]||
       st->projection[3][0]||st->projection[3][1]||st->projection[3][2]||st->projection[3][3]!=1||
       v[0].xyz[0]!=v[3].xyz[0]||v[1].xyz[0]!=v[2].xyz[0]||v[0].xyz[1]!=v[1].xyz[1]||v[2].xyz[1]!=v[3].xyz[1]||
       v[0].uv[0]!=v[3].uv[0]||v[1].uv[0]!=v[2].uv[0]||v[0].uv[1]!=v[1].uv[1]||v[2].uv[1]!=v[3].uv[1])return 0;
    unsigned l,r,top,bot;
    if(!ddRange(st->viewport[0]+.5f,st->viewport[2]+.5f,gw,400,&l,&r)||!ddRange(st->viewport[1]+.5f,st->viewport[3]+.5f,gh,240,&top,&bot))return 0;
    float x[2],y[2];
    for(int j=0;j<2;j++){const DDVertex *p=j?v+2:v;
        float xx=st->pos[0][0]*p->xyz[0]+st->pos[0][3],yy=st->pos[1][1]*p->xyz[1]+st->pos[1][3];
        x[j]=400-r+(r-l)*.5f*(1+st->projection[0][0]*xx+st->projection[0][3]);
        y[j]=240-bot+(bot-top)*.5f*(1-st->projection[1][1]*yy-st->projection[1][3]);
    }
    // Authored zero-scale J2D interpolation (not an arbitrary failed GX material).
    // Orthographic axis-aligned geometry, texture/TEV and the viewport have
    // all been validated above. Both triangles collapse to zero signed area.
    if(((st->pos[0][0]==0.f&&x[0]==x[1])||(st->pos[1][1]==0.f&&y[0]==y[1]))&&
       isfinite(x[0])&&isfinite(x[1])&&isfinite(y[0])&&isfinite(y[1]))return 2;
    float du=v[2].uv[0]-v[0].uv[0],dv=v[2].uv[1]-v[0].uv[1];
    if(!(x[0]>=-2000&&x[1]<=2000&&x[1]>x[0]&&y[0]>=-2000&&y[1]<=2000&&y[1]>y[0])||du==0||dv==0)return 0;
    int x0=(int)floorf(x[0]),x1=(int)ceilf(x[1]),y0=(int)floorf(y[0]),y1=(int)ceilf(y[1]);
    if(x0<0)x0=0;if(x1>400)x1=400;if(y0<0)y0=0;if(y1>240)y1=240;
    if(x0>=x1||y0>=y1)return 2; // No sample falls inside the viewport.

 int W=uiPow2(x1-x0),H=uiPow2(y1-y0);unsigned need=(unsigned)W*H*4;
 if(uiSelectCapacity<need){unsigned char *next=(unsigned char*)ddMenuAlloc300(uiSelectPixels,need);if(!next)return 0;uiSelectPixels=next;uiSelectCapacity=need;memset(next,0,need);}
 // Store only ras-independent RGBA. Original TEXA*RASA stays live on hardware.
 static unsigned char baseI[64*32],baseA[64*32],field[32*32],cmpB[2048],cmpF[512];static int have;
 if(!have||memcmp(cmpB,b->data,2048)){
    memcpy(cmpB,b->data,2048);
    for(int y=0;y<32;y++)for(int x=0;x<64;x++){
       int px=b->data[((y>>2)*8+(x>>3))*32+(y&3)*8+(x&7)];
       baseI[y*64+x]=17*(px&15);baseA[y*64+x]=17*(px>>4);
    }
 }
 if(!have||memcmp(cmpF,f->data,512)){memcpy(cmpF,f->data,512);uiUnpack4(field,f);}
 have=1;int coeff[2]={};
 for(int k=0;k<2;k++)for(int j=0;j<3;j++){float x=ddIndirect.matrix[0][k][j];if(!(x>=-1.f&&x<1.f))return 0;coeff[k]+=(int)(x*1024.f);}
 // Raw I4 has I==A==B==G. Bias S,T,U are -128. GX ITM_0 is 11
 // signed fractional coefficient bits; exponent=-5 yields 1/256 of
 // one 1/128 texel unit (as opposed to the WCourse exponent=-1).
 int delta[256][2];for(int i=0;i<256;i++)for(int k=0;k<2;k++)delta[i][k]=(coeff[k]*(i-128))>>8;
 float sx=du/(x[1]-x[0]),sy=dv/(y[1]-y[0]);
 int c0[3],c2[3],kon[3],a0=ddSelectReg[1][3]&255;
 for(int k=0;k<3;k++){c0[k]=ddSelectReg[1][k];c2[k]=ddSelectReg[3][k]&255;kon[k]=(t->konst[t->kColor[2]-12]>>(8*k))&255;}
 // Memoize the integer per-component combinations; same registers, no
 // colors sampled from a reference frame.
 unsigned char baseRGB[256][3],addRGB[256][3],subRGB[256][3];
 for(int z=0;z<256;z++){int w=z+(z>>7);for(int k=0;k<3;k++){
   baseRGB[z][k]=uiSelectSat(c0[k]+((a0*(256-w)+255*w+128)>>8));
   addRGB[z][k]=(c2[k]*(256-w)+128)>>8;
   subRGB[z][k]=(kon[k]*w+127)>>8;
 }}
 static float col[400][6];
 for(int X=x0;X<x1;X++){float u=v[0].uv[0]+(X+.5f-x[0])*sx;
   col[X][0]=t->uv[0][0]*u;col[X][1]=t->uvCross[0][1]*u;col[X][2]=t->uv[1][0]*u;col[X][3]=t->uvCross[1][1]*u;col[X][4]=t->uiRows3[0][0]*u;col[X][5]=t->uiRows3[1][0]*u;}
 DdBandSelect band={x0,x1,y0,W,sy,y,v,t,col,delta,field,baseI,baseA,baseRGB,addRGB,subRGB};unsigned pixels=(unsigned)(x1-x0)*(y1-y0);
    unsigned split=y0+(((y1-y0)/2+3)&~3);int async=pixels>=2048u&&split>(unsigned)y0&&split<(unsigned)y1&&ddRasterBandStart(ddBandSelect,&band,split,(unsigned)y1);
    ddBandSelect(&band,(unsigned)y0,async?split:(unsigned)y1);
    if(async){unsigned long long ts=svcGetSystemTick();ddRasterBandWait();ddUiBandWaitTicks[1]+=svcGetSystemTick()-ts;++ddUiBandJobs[1];ddUiBandPixels[1]+=pixels;}
 float aa=(x[1]-x[0])/du,bb=(y[1]-y[0])/dv;
 *t->image=(DDImage){.data=uiSelectPixels,.w=W,.h=H,.fmt=6,.s=0,.t=0,.min=0,.mag=0,.slot=255};
 t->tev[0]=(DDStage){{15,15,15,8},{7,4,5,7},0,0,0,0};t->count=t->gens=1;t->indCount=t->indirect[0]=t->indirect[1]=0;
 t->uvCross[0][0]=t->uvCross[0][1]=0;t->uv[0][0]=aa/W;t->uv[0][1]=bb/H;
 t->uv[0][2]=(x[0]-x0-aa*v[0].uv[0])/W;t->uv[0][3]=(y[0]-y0-bb*v[0].uv[1])/H;
 t->epoch=++uiSelectSerial;++ddSelectWarpDraws;ddSelectWarpPixels+=(x1-x0)*(y1-y0);
 return 1;
}


static unsigned char *uiTitlePixels;static unsigned uiTitleCapacity,uiTitleSerial;
unsigned ddTitleWarpDraws,ddTitleWarpPixels;
typedef struct{int x0,x1,y0,W;float sy;const float*y;const DDVertex*v;const DDTextures*t;float(*col)[6];int(*delta)[2];const unsigned char *checker,*field;const DDImage*f,*d;unsigned char(*baseRGB)[3];const int*shade;int weight;} DdBandTitle;
static void ddBandTitle(void*ptr,unsigned lo,unsigned hi){const DdBandTitle*q=ptr;int x0=q->x0,x1=q->x1,y0=q->y0,W=q->W;float sy=q->sy;const float*y=q->y;const DDVertex*v=q->v;const DDTextures*t=q->t;float(*col)[6]=q->col;int(*delta)[2]=q->delta;const unsigned char*checker=q->checker,*field=q->field;const DDImage*f=q->f,*d=q->d;unsigned char(*baseRGB)[3]=q->baseRGB;const int*shade=q->shade;int weight=q->weight;
for(int Y=(int)lo;Y<(int)hi;Y++){
   float vi=v[0].uv[1]+(Y+.5f-y[0])*sy;
   float row[]={t->uvCross[0][0]*vi,t->uv[0][1]*vi,t->uvCross[1][0]*vi,t->uv[1][1]*vi,t->uiRows3[0][1]*vi,t->uiRows3[1][1]*vi};
   for(int X=x0;X<x1;X++){
      float *c=col[X];int s0=(int)((c[0]+row[0]+t->uv[0][2])*8192.f),t0=(int)((c[1]+row[1]+t->uv[0][3])*8192.f);
      int s1=(int)((c[2]+row[2]+t->uv[1][2])*4096.f),t1=(int)((c[3]+row[3]+t->uv[1][3])*4096.f);
      int s2=(int)((c[4]+row[4]+t->uiRows3[0][3])*4096.f),t2=(int)((c[5]+row[5]+t->uiRows3[1][3])*4096.f);
      int *ofs=delta[uiLinear(field,32,32,s1,t1,f->s,1)];
      int base=uiLinear(checker,64,64,s0+ofs[0],t0+ofs[1],1,1),light=uiLinear(field,32,32,s2,t2,d->s,1);
      unsigned xx=X-x0,yy=Y-y0,k=((yy/4)*(W/4)+xx/4)*64+((yy&3)*4+(xx&3))*2;
      unsigned char rgb[3];for(int j=0;j<3;j++)rgb[j]=(baseRGB[base][j]*(256-weight)+shade[light]+128)>>8;
      uiTitlePixels[k]=255;uiTitlePixels[k+1]=rgb[0];uiTitlePixels[k+32]=rgb[1];uiTitlePixels[k+33]=rgb[2];
   }
 }
}

static inline unsigned ddTitleNoTrap(void){
#if defined(__arm__)
 unsigned f;__asm__ volatile("vmrs %0,fpscr":"=r"(f));return !(f&0x9f00u);
#else
 return 0;
#endif
}

static inline unsigned ddTitleWord(const unsigned char*p){unsigned q;__builtin_memcpy(&q,p,4);return q;}
static unsigned ddTitleCheckGX(const unsigned char*b){
 if((unsigned long)b&3ul)return 0; // no new unaligned word access.
 // A GX I4 8x8 microtile is 32 bytes. The 32x32 quadrant boundaries coincide with these microtiles.
 unsigned v[2]={(b[0]&15u)*0x11111111u,(b[128]&15u)*0x11111111u};
 for(unsigned y=0;y<8;y++)for(unsigned x=0;x<8;x++,b+=32){
  unsigned want=v[((x^y)>>2)&1u];
  for(unsigned k=0;k<32;k+=4)if(ddTitleWord(b+k)!=want)return 0;
 }return 1;
}
static unsigned ddTitleCheckLightGX(const unsigned char*b){
 if((unsigned long)b&3ul)return 0; // scalar fallback.
 // In each 8-row strip, all four horizontal GX microtiles must match; each 8-texel row in the first
 // microtile must itself be eight identical nibbles. This is a complete exact source proof (512 bytes).
 for(unsigned y=0;y<4;y++,b+=128){
  for(unsigned k=0;k<32;k+=4)if(ddTitleWord(b+k)!=(b[k]&15u)*0x11111111u)return 0;
  if(memcmp(b,b+32,32)||memcmp(b,b+64,32)||memcmp(b,b+96,32))return 0;
 }return 1;
}
static void ddTitleUndoPureChecker(unsigned char*out,const unsigned char*b){
 unsigned char pal[2]={(unsigned char)((b[0]&15u)*17u),(unsigned char)((b[128]&15u)*17u)};
 for(unsigned y=0;y<64;y++){unsigned i=y>>5;memset(out+64*y,pal[i],32);memset(out+64*y+32,pal[i^1],32);}
}
static void ddTitleLightTable(unsigned char*out,const unsigned char*field){
 for(unsigned y=0;y<32;y++){int l=field[32*y],r=field[32*((y+1)&31)];
  for(int t=0;t<128;t++)out[128*y+t]=(unsigned char)((l*128+(r-l)*t)>>7);
 }
}
static inline __attribute__((always_inline)) int ddTitleQuadrant(const unsigned char *colors,int s,int t){
 unsigned ux=(unsigned)s-64u,uy=(unsigned)t-64u;
 unsigned x=ux>>7,y=uy>>7,p=((x^y)>>5)&1,xe=(x&31)==31,ye=(y&31)==31;int a=colors[p];
 if(!(xe|ye))return a;
 int b=colors[p^1],dx=(int)(ux&127u),dy=(int)(uy&127u);
 if(!ye)return (a*128+(b-a)*dx)>>7;
 if(!xe)return (a*128+(b-a)*dy)>>7;
 int h=a*128+(b-a)*dx,k=b*128+(a-b)*dx;return (h*128+(k-h)*dy)>>14;
}
static void ddTitleBandAnalytic(void*ptr,unsigned lo,unsigned hi){const DdBandTitle*q=ptr;int x0=q->x0,x1=q->x1,y0=q->y0,W=q->W;float sy=q->sy;const float*y=q->y;const DDVertex*v=q->v;const DDTextures*t=q->t;float(*col)[6]=q->col;int(*delta)[2]=q->delta;const unsigned char*checker=q->checker,*field=q->field;const DDImage*f=q->f,*d=q->d;unsigned char(*baseRGB)[3]=q->baseRGB;const int*shade=q->shade;int weight=q->weight;
const unsigned char*gx=t->image->data;unsigned char quadrant[2]={(unsigned char)((gx[0]&15u)*17u),(unsigned char)((gx[128]&15u)*17u)};
for(int Y=(int)lo;Y<(int)hi;Y++){
   float vi=v[0].uv[1]+(Y+.5f-y[0])*sy;
   float row[]={t->uvCross[0][0]*vi,t->uv[0][1]*vi,t->uvCross[1][0]*vi,t->uv[1][1]*vi,t->uiRows3[0][1]*vi,t->uiRows3[1][1]*vi};
   for(int X=x0;X<x1;X++){
      float *c=col[X];int s0=(int)((c[0]+row[0]+t->uv[0][2])*8192.f),t0=(int)((c[1]+row[1]+t->uv[0][3])*8192.f);
      int s1=(int)((c[2]+row[2]+t->uv[1][2])*4096.f),t1=(int)((c[3]+row[3]+t->uv[1][3])*4096.f);
      int s2=(int)((c[4]+row[4]+t->uiRows3[0][3])*4096.f),t2=(int)((c[5]+row[5]+t->uiRows3[1][3])*4096.f);
      __asm__ volatile(""::"r"(s1),"r"(s2)); /* retain original FP conversions/sticky flags */
      int *ofs=delta[checker[((unsigned)t1-64u)&4095u]];
      int base=ddTitleQuadrant(quadrant,s0+ofs[0],t0+ofs[1]),light=checker[((unsigned)t2-64u)&4095u];
      unsigned xx=X-x0,yy=Y-y0,k=((yy/4)*(W/4)+xx/4)*64+((yy&3)*4+(xx&3))*2;
      unsigned char rgb[3];for(int j=0;j<3;j++)rgb[j]=(baseRGB[base][j]*(256-weight)+shade[light]+128)>>8;
      uiTitlePixels[k]=255;uiTitlePixels[k+1]=rgb[0];uiTitlePixels[k+32]=rgb[1];uiTitlePixels[k+33]=rgb[2];
   }
 }
}
int ddTitleWarp(const DDState *st,const DDVertex *v,unsigned n,unsigned gw,unsigned gh){
 extern unsigned char ddSelectSub[16],ddSelectChannel[16];extern short ddSelectReg[4][4];
 DDTextures *t=&ddTextures;const DDStage *s=t->tev;const DDImage *b=t->image,*f=b+1,*d=b+2;
 static const DDStage match[2]={{{4,2,8,12},{5,7,7,7},1,0,0,0},{{0,8,3,15},{5,7,7,7},1,6,2,2}};
 static const DDIndirectOp indirect={0,0,7,1,0,0,0,0,0},direct={0};
 if(!ddSelectSub[0]||ddSelectSub[1]||ddSelectChannel[0]!=4||ddSelectChannel[1]!=4||n!=4||!gw||!gh||st->primitive!=0x80||st->projectionType!=1||!st->viewportSet||
    t->count!=2||t->gens!=3||t->indCount!=1||t->envEnabled||!t->indirect[0]||t->indirect[1]||
    t->swapMode[0]||t->swapMode[1]||t->swapTable[0]||memcmp(s,match,sizeof match)||
    t->badGen[0]||t->badGen[1]||t->badGen[2]||!t->transformed[0]||!t->transformed[1]||!t->uiValid3||
    memcmp(ddIndirect.op,&indirect,sizeof indirect)||memcmp(ddIndirect.op+1,&direct,sizeof direct)||
    ddIndirect.coord[0]!=1||ddIndirect.map[0]!=1||ddIndirect.scaleS[0]||ddIndirect.scaleT[0]||ddIndirect.exponent[0]!=4||
    !b->data||!f->data||f->data!=d->data||b->fmt||f->fmt||d->fmt||b->w!=64||b->h!=64||f->w!=32||f->h!=32||d->w!=32||d->h!=32||
    b->s!=1||b->t!=1||f->s>1||f->t!=1||d->s>1||d->t!=1||b->min!=1||b->mag!=1||f->min!=1||f->mag!=1||d->min!=1||d->mag!=1)return 0;
 for(int i=1;i<=2;i++)for(int j=0;j<4;j++)if((unsigned)ddSelectReg[i][j]>255)return 0;
    // Our affine derivation is exact only for the unskewed, orthographic
    // rectangle. Other geometry and sampler modes stay on the ordinary path.
    if(st->pos[0][1]||st->pos[1][0]||st->pos[0][2]||st->pos[1][2]||
       st->projection[0][1]||st->projection[0][2]||st->projection[1][0]||st->projection[1][2]||
       st->projection[3][0]||st->projection[3][1]||st->projection[3][2]||st->projection[3][3]!=1||
       v[0].xyz[0]!=v[3].xyz[0]||v[1].xyz[0]!=v[2].xyz[0]||v[0].xyz[1]!=v[1].xyz[1]||v[2].xyz[1]!=v[3].xyz[1]||
       v[0].uv[0]!=v[3].uv[0]||v[1].uv[0]!=v[2].uv[0]||v[0].uv[1]!=v[1].uv[1]||v[2].uv[1]!=v[3].uv[1])return 0;
    unsigned l,r,top,bot;
    if(!ddRange(st->viewport[0]+.5f,st->viewport[2]+.5f,gw,400,&l,&r)||!ddRange(st->viewport[1]+.5f,st->viewport[3]+.5f,gh,240,&top,&bot))return 0;
    float x[2],y[2];
    for(int j=0;j<2;j++){const DDVertex *p=j?v+2:v;
        float xx=st->pos[0][0]*p->xyz[0]+st->pos[0][3],yy=st->pos[1][1]*p->xyz[1]+st->pos[1][3];
        x[j]=400-r+(r-l)*.5f*(1+st->projection[0][0]*xx+st->projection[0][3]);
        y[j]=240-bot+(bot-top)*.5f*(1-st->projection[1][1]*yy-st->projection[1][3]);
    }
    float du=v[2].uv[0]-v[0].uv[0],dv=v[2].uv[1]-v[0].uv[1];
    if(!(x[0]>=-2000&&x[1]<=2000&&x[1]>x[0]&&y[0]>=-2000&&y[1]<=2000&&y[1]>y[0])||du==0||dv==0)return 0;
    int x0=(int)floorf(x[0]),x1=(int)ceilf(x[1]),y0=(int)floorf(y[0]),y1=(int)ceilf(y[1]);
    if(x0<0)x0=0;if(x1>400)x1=400;if(y0<0)y0=0;if(y1>240)y1=240;
    if(x0>=x1||y0>=y1)return 2; // No sample falls inside the viewport.
    
 int W=uiPow2(x1-x0),H=uiPow2(y1-y0);unsigned need=(unsigned)W*H*4;
 if(uiTitleCapacity<need){unsigned char *next=(unsigned char*)ddMenuAlloc300(uiTitlePixels,need);if(!next)return 0;uiTitlePixels=next;uiTitleCapacity=need;memset(next,0,need);}
 static unsigned char checker[64*64],field[32*32],cmpB[2048],cmpF[512];static int have;

 int bchg=!have||memcmp(cmpB,b->data,2048),fchg=!have||memcmp(cmpF,f->data,512),oldFast=have&8;
 if(bchg){memcpy(cmpB,b->data,2048);have=(have&~2)|(ddTitleCheckGX(b->data)?2:0);}
 if(fchg){memcpy(cmpF,f->data,512);uiUnpack4(field,f);have=(have&~4)|(ddTitleCheckLightGX(f->data)?4:0);}
 int pure=((have&6)==6)&&ddTitleNoTrap();
 if(pure){if(!oldFast||fchg)ddTitleLightTable(checker,field);}
 else if(oldFast||bchg){if(have&2)ddTitleUndoPureChecker(checker,b->data);else uiUnpack4(checker,b);}
 have=(have&6)|1|(pure?8:0);
 void (*producer)(void*,unsigned,unsigned)=pure?ddTitleBandAnalytic:ddBandTitle;
 int coeff[2]={0,0};for(int k=0;k<2;k++)for(int j=0;j<3;j++){
    float x=ddIndirect.matrix[0][k][j];if(!(x>=-1.f&&x<1.f))return 0;coeff[k]+=(int)(x*1024.f);
 }
 int delta[256][2];for(int j=0;j<256;j++)for(int k=0;k<2;k++)delta[j][k]=((coeff[k]*(j-128))>>3)*16;
 int weight=ddSelectReg[1][3]+(ddSelectReg[1][3]>>7);
 unsigned char baseRGB[256][3];int shade[256];
 for(int i=0;i<256;i++){
    int c=i+(i>>7);shade[i]=i*weight;
    for(int j=0;j<3;j++)baseRGB[i][j]=uiSelectSat(255-((ddSelectReg[2][j]*(256-c)+ddSelectReg[1][j]*c+127)>>8));
 }
 float sx=du/(x[1]-x[0]),sy=dv/(y[1]-y[0]);
 static float col[400][6];
 for(int X=x0;X<x1;X++){
    float u=v[0].uv[0]+(X+.5f-x[0])*sx;col[X][0]=t->uv[0][0]*u;col[X][1]=t->uvCross[0][1]*u;col[X][2]=t->uv[1][0]*u;col[X][3]=t->uvCross[1][1]*u;col[X][4]=t->uiRows3[0][0]*u;col[X][5]=t->uiRows3[1][0]*u;
 }
 DdBandTitle band={x0,x1,y0,W,sy,y,v,t,col,delta,checker,field,f,d,baseRGB,shade,weight};unsigned pixels=(unsigned)(x1-x0)*(y1-y0);
    unsigned split=y0+(((y1-y0)/2+3)&~3);int async=pixels>=2048u&&split>(unsigned)y0&&split<(unsigned)y1&&ddRasterBandStart(producer,&band,split,(unsigned)y1);
    producer(&band,(unsigned)y0,async?split:(unsigned)y1);
    if(async){unsigned long long ts=svcGetSystemTick();ddRasterBandWait();ddUiBandWaitTicks[2]+=svcGetSystemTick()-ts;++ddUiBandJobs[2];ddUiBandPixels[2]+=pixels;}
 float aa=(x[1]-x[0])/du,bb=(y[1]-y[0])/dv;
 *t->image=(DDImage){.data=uiTitlePixels,.w=W,.h=H,.fmt=6,.s=0,.t=0,.min=0,.mag=0,.slot=255};
 t->tev[0]=(DDStage){{15,15,15,8},{5,7,7,7},0,0,0,0};t->count=t->gens=1;t->indCount=t->indirect[0]=0;
 t->uvCross[0][0]=t->uvCross[0][1]=0;t->uv[0][0]=aa/W;t->uv[0][1]=bb/H;
 t->uv[0][2]=(x[0]-x0-aa*v[0].uv[0])/W;t->uv[0][3]=(y[0]-y0-bb*v[0].uv[1])/H;
 t->epoch=++uiTitleSerial;++ddTitleWarpDraws;ddTitleWarpPixels+=(x1-x0)*(y1-y0);
 return 1;
}


static unsigned char *uiGearPixels;static unsigned uiGearCapacity,uiGearSerial;
unsigned ddGearWarpDraws,ddGearWarpPixels;
static inline int gearMirror(int x){unsigned v=(unsigned)x&255;return v<128?v:255-v;}
// IA4 nibble taps are packed as A<<12 | I. Horizontal integer weights
// sum to 128; 15*128 fits into 11 bits, so neither lane contaminates the
// other. Unpack *before* vertical blending, multiply each lane by 17,
// round once using the original >>14. No RGB/alpha substitution.
static inline __attribute__((always_inline)) unsigned ddGearPair(const unsigned short *p,int s,int t){
 s-=64;t-=64;int dx=s&127,dy=t&127;s>>=7;t>>=7;
 int l=gearMirror(s),r=gearMirror(s+1),top=128*gearMirror(t),bot=128*gearMirror(t+1);
 int a=p[top+l],b=p[bot+l];
 int ab=a*(128-dx)+p[top+r]*dx,bb=b*(128-dx)+p[bot+r]*dx;
 int i=(ab&4095)*(128-dy)+(bb&4095)*dy,aa=(ab>>12)*(128-dy)+(bb>>12)*dy;
 return ((unsigned)(i*17)>>14)|(((unsigned)(aa*17)>>14)<<8);
}
typedef struct {
 int x0,x1,y0,W;
 float baseV,originY,sy,m[8];
 const float (*cols)[4];const unsigned short *ia;const unsigned char *field;
 const int *offA,*offI;const unsigned *rgb;unsigned char *dst;
} DDGearBand;
// 147: real LPF reconstructs the same sample at every X iff every input row is uniform.
static unsigned short ddGearWeights147[4096];static unsigned char ddGearUniform147[128*128];
static int ddGearRows147;
static void ddBandGear(void *opaque,unsigned first,unsigned end){
 const DDGearBand *d=opaque;
 for(unsigned Y=first;Y<end;Y++){
   float vi=d->baseV+((int)Y+.5f-d->originY)*d->sy;
   float row[]={d->m[0]*vi,d->m[1]*vi,d->m[2]*vi,d->m[3]*vi};
   for(int X=d->x0;X<d->x1;X++){
     const float *c=d->cols[X];
     int s0=(int)((c[0]+row[0]+d->m[4])*16384.f), t0=(int)((c[1]+row[1]+d->m[5])*16384.f);
     int s1=(int)((c[2]+row[2]+d->m[6])*4096.f), t1=(int)((c[3]+row[3]+d->m[7])*4096.f);
     unsigned pair=ddGearPair(d->ia,s0,t0);int I=(int)(pair&255),A=(int)(pair>>8);
     int ref=uiLinear(d->field,32,32,s1+d->offA[A],t1+d->offI[I],1,1),w=256-ref-(ref>>7);
     unsigned xx=X-d->x0,yy=Y-d->y0,k=((yy/4)*(d->W/4)+xx/4)*64+((yy&3)*4+(xx&3))*2;
     unsigned rb=d->rgb[I],rbSum=rb+(((rb*(unsigned)w+0x00800080u)>>8)&0x00ff00ffu);
     d->dst[k]=(unsigned char)A;d->dst[k+1]=0;d->dst[k+32]=(unsigned char)(rbSum>>16);d->dst[k+33]=(unsigned char)rbSum;
   }
 }
}
static void ddBandGearRows147(void *opaque,unsigned first,unsigned end){
 const DDGearBand ddGearSpan147=*(const DDGearBand*)opaque;const DDGearBand *d=&ddGearSpan147;
 unsigned short *__restrict dst=(unsigned short*)d->dst;const unsigned width=((unsigned)d->W)>>2;
 for(unsigned Y=first;Y<end;Y++){
   float vi=d->baseV+((int)Y+.5f-d->originY)*d->sy;
   float row[]={d->m[0]*vi,d->m[1]*vi,d->m[2]*vi,d->m[3]*vi};
   unsigned yy=Y-(unsigned)d->y0,px=((yy>>2)*width)*32+(yy&3)*4u,xx=0;
   for(int X=d->x0;X<d->x1;X++){
     const float *c=d->cols[X];
     int s0=(int)((c[0]+row[0]+d->m[4])*16384.f), t0=(int)((c[1]+row[1]+d->m[5])*16384.f);
     int s1=(int)((c[2]+row[2]+d->m[6])*4096.f), t1=(int)((c[3]+row[3]+d->m[7])*4096.f);
     // Identical IA4 3x3 neighborhoods guarantee exact bilinear across either reflected direction.
     // 0x01 is the fallback sentinel; a uniform texel of value 1 also falls back exactly.
     int x=gearMirror((s0-64)>>7),y=gearMirror((t0-64)>>7);
     unsigned h=ddGearUniform147[128*y+x];int I,A;
     if(h!=1u){I=(h&15)*17;A=(h>>4)*17;}
     else{unsigned pair=ddGearPair(d->ia,s0,t0);I=(int)(pair&255);A=(int)(pair>>8);}
     // Preserve original FP conversions/sticky flags. The light has no X dependency.
     __asm__ volatile(""::"r"(s1));
     unsigned w=ddGearWeights147[((unsigned)t1+(unsigned)d->offI[I])&4095u];

     unsigned rb=d->rgb[I],rbSum=rb+(((rb*(unsigned)w+0x00800080u)>>8)&0x00ff00ffu);
     dst[px]=(unsigned short)A;dst[px+16]=(unsigned short)(((rbSum>>16)&255u)|((rbSum&255u)<<8));
     ++xx;px+=(xx&3u)?1u:29u;
   }
 }
}
int ddGearWarp(const DDState *st,const DDVertex *v,unsigned n,unsigned gw,unsigned gh){
 extern unsigned char ddSelectSub[16],ddSelectChannel[16];extern short ddSelectReg[4][4];
 DDTextures *t=&ddTextures;const DDStage *s=t->tev;const DDImage *b=t->image,*f=b+1,*d=b+2;
 static const DDStage match[2]={{{2,4,8,15},{1,2,4,7},0,0,0,0},{{0,15,8,0},{7,5,0,7},0,0,1,1}};
 static const DDIndirectOp direct={0},ind={0,0,7,1,0,0,0,0,0};
 if(ddSelectSub[0]||ddSelectSub[1]||ddSelectChannel[1]!=4||n!=4||!gw||!gh||
    st->primitive!=0x80||st->projectionType!=1||!st->viewportSet||t->sourceMesh||t->waveMesh||
    t->count!=2||t->gens!=3||t->indCount!=1||t->envEnabled||t->indirect[0]||!t->indirect[1]||
    t->swapMode[0]||t->swapMode[1]||t->swapTable[0]||memcmp(s,match,sizeof match)||
    t->badGen[0]||t->badGen[1]||t->badGen[2]||!t->transformed[0]||!t->transformed[1]||!t->uiValid3||
    memcmp(ddIndirect.op,&direct,sizeof direct)||memcmp(ddIndirect.op+1,&ind,sizeof ind)||
    ddIndirect.coord[0]!=2||ddIndirect.map[0]!=2||ddIndirect.scaleS[0]||ddIndirect.scaleT[0]||ddIndirect.exponent[0]!=4||
    !b->data||!f->data||b->data!=d->data||b->fmt!=2||f->fmt||d->fmt!=2||b->w!=128||b->h!=128||f->w!=32||f->h!=32||d->w!=128||d->h!=128||
    b->s!=2||b->t!=2||d->s!=2||d->t!=2||f->s!=1||f->t!=1||b->min!=1||b->mag!=1||d->min!=1||d->mag!=1||f->min!=1||f->mag!=1)return 0;
 // Same original rotating IA4 texture/coords drive stage0 and indirect stage.
 if(t->uiRows3[0][0]!=t->uv[0][0]||t->uiRows3[0][1]!=t->uvCross[0][0]||t->uiRows3[0][3]!=t->uv[0][2]||
    t->uiRows3[1][0]!=t->uvCross[0][1]||t->uiRows3[1][1]!=t->uv[0][1]||t->uiRows3[1][3]!=t->uv[0][3])return 0;
 for(int i=1;i<=2;i++)for(int j=0;j<4;j++)if((unsigned)ddSelectReg[i][j]>255)return 0;
    // Our affine derivation is exact only for the unskewed, orthographic
    // rectangle. Other geometry and sampler modes stay on the ordinary path.
    if(st->pos[0][1]||st->pos[1][0]||st->pos[0][2]||st->pos[1][2]||
       st->projection[0][1]||st->projection[0][2]||st->projection[1][0]||st->projection[1][2]||
       st->projection[3][0]||st->projection[3][1]||st->projection[3][2]||st->projection[3][3]!=1||
       v[0].xyz[0]!=v[3].xyz[0]||v[1].xyz[0]!=v[2].xyz[0]||v[0].xyz[1]!=v[1].xyz[1]||v[2].xyz[1]!=v[3].xyz[1]||
       v[0].uv[0]!=v[3].uv[0]||v[1].uv[0]!=v[2].uv[0]||v[0].uv[1]!=v[1].uv[1]||v[2].uv[1]!=v[3].uv[1])return 0;
    unsigned l,r,top,bot;
    if(!ddRange(st->viewport[0]+.5f,st->viewport[2]+.5f,gw,400,&l,&r)||!ddRange(st->viewport[1]+.5f,st->viewport[3]+.5f,gh,240,&top,&bot))return 0;
    float x[2],y[2];
    for(int j=0;j<2;j++){const DDVertex *p=j?v+2:v;
        float xx=st->pos[0][0]*p->xyz[0]+st->pos[0][3],yy=st->pos[1][1]*p->xyz[1]+st->pos[1][3];
        x[j]=400-r+(r-l)*.5f*(1+st->projection[0][0]*xx+st->projection[0][3]);
        y[j]=240-bot+(bot-top)*.5f*(1-st->projection[1][1]*yy-st->projection[1][3]);
    }
    float du=v[2].uv[0]-v[0].uv[0],dv=v[2].uv[1]-v[0].uv[1];
    if(!(x[0]>=-2000&&x[1]<=2000&&x[1]>x[0]&&y[0]>=-2000&&y[1]<=2000&&y[1]>y[0])||du==0||dv==0)return 0;
    int x0=(int)floorf(x[0]),x1=(int)ceilf(x[1]),y0=(int)floorf(y[0]),y1=(int)ceilf(y[1]);
    if(x0<0)x0=0;if(x1>400)x1=400;if(y0<0)y0=0;if(y1>240)y1=240;
    if(x0>=x1||y0>=y1)return 2; // No sample falls inside the viewport.
    

 int W=uiPow2(x1-x0),H=uiPow2(y1-y0);unsigned need=(unsigned)W*H*4;
 if(uiGearCapacity<need){unsigned char *next=(unsigned char*)ddMenuAlloc300(uiGearPixels,need);if(!next)return 0;uiGearPixels=next;uiGearCapacity=need;memset(next,0,need);}
 static unsigned short gearIA[128*128];static unsigned char field[32*32],cmpB[128*128],cmpF[512];static int have;
 if(!have||memcmp(cmpB,b->data,128*128)){
    memcpy(cmpB,b->data,128*128);
    for(int y=0;y<128;y++)for(int x=0;x<128;x++){
      int q=b->data[((y>>2)*16+(x>>3))*32+(y&3)*8+(x&7)];
      gearIA[y*128+x]=(unsigned short)((q&15)|((q&240)<<8));
    }
    // Two separable three-tap equalities compute the same conservative 3x3 mask.
    for(int y=0;y<128;y++)for(int x=0;x<128;x++){
      int a=gearIA[y*128+x];
      int same=gearIA[y*128+(x?x-1:0)]==a&&gearIA[y*128+(x<127?x+1:127)]==a;
      ddGearUniform147[y*128+x]=same?((a&15)|((a>>8)&240)):1;
    }
    unsigned char prev[128];memcpy(prev,ddGearUniform147,128);
    for(int y=0;y<128;y++){unsigned char *row=ddGearUniform147+y*128;const unsigned char *next=row+(y<127?128:0);
      for(int x=0;x<128;x++){unsigned a=row[x],lo=prev[x],hi=next[x];prev[x]=a;if(lo!=a||hi!=a)row[x]=1;}
    }
 }
 if(!have||memcmp(cmpF,f->data,512)){
   memcpy(cmpF,f->data,512);uiUnpack4(field,f);ddGearRows147=1;
   for(int y=0;y<32;y++)for(int x=1;x<32;x++)
      if(field[y*32+x]!=field[y*32])ddGearRows147=0;
   if(ddGearRows147)for(unsigned phase=0;phase<4096;phase++){
     unsigned q=(phase-64u)&4095u,y=q>>7,dy=q&127u;
     int a=field[y*32u],b=field[((y+1u)&31u)*32u];
     int ref=(a*128+(b-a)*(int)dy)>>7;ddGearWeights147[phase]=(unsigned short)(256-ref-(ref>>7));
   }
 }have=1;
 int coeff[2][3];for(int k=0;k<2;k++)for(int j=0;j<3;j++){
    float z=ddIndirect.matrix[0][k][j];if(!(z>=-1.f&&z<1.f))return 0;coeff[k][j]=(int)(z*1024.f);
 }
 // Fully general path below remains available for animated registers or crossed axes.
 int two=ddSelectReg[1][0]==0&&ddSelectReg[2][0]==0&&ddSelectReg[1][3]==0&&ddSelectReg[2][3]==255&&
    ddSelectReg[1][1]<=127&&ddSelectReg[2][1]<=127&&ddSelectReg[1][2]<=127&&ddSelectReg[2][2]<=127&&
    coeff[0][1]+coeff[0][2]==0&&coeff[1][0]==0;
 static int offA[256],offI[256];
 unsigned rgbRB[256];unsigned char rgbG[256],alpha[256];for(int c=0;c<256;c++){
    int w=c+(c>>7);
    unsigned r=(ddSelectReg[1][0]*(256-w)+ddSelectReg[2][0]*w+128)>>8;
    unsigned g=(ddSelectReg[1][1]*(256-w)+ddSelectReg[2][1]*w+128)>>8;
    unsigned blue=(ddSelectReg[1][2]*(256-w)+ddSelectReg[2][2]*w+128)>>8;
    rgbRB[c]=((two?g:r)<<16)|blue;rgbG[c]=g;
    if(two){offA[c]=((coeff[0][0]*(c-128))>>3)*16;offI[c]=(((coeff[1][1]+coeff[1][2])*(c-128))>>3)*16;}
    alpha[c]=(ddSelectReg[1][3]*(256-w)+ddSelectReg[2][3]*w+128)>>8;
 }
 float sx=du/(x[1]-x[0]),sy=dv/(y[1]-y[0]);static float col[400][4];
 for(int X=x0;X<x1;X++){
   float u=v[0].uv[0]+(X+.5f-x[0])*sx;col[X][0]=t->uv[0][0]*u;col[X][1]=t->uvCross[0][1]*u;
   col[X][2]=t->uv[1][0]*u;col[X][3]=t->uvCross[1][1]*u;
 }
 unsigned split=(unsigned)y0+(((unsigned)(y1-y0)/2+3u)&~3u);
 if(two){
   DDGearBand band={x0,x1,y0,W,v[0].uv[1],y[0],sy,
     {t->uvCross[0][0],t->uv[0][1],t->uvCross[1][0],t->uv[1][1],
      t->uv[0][2],t->uv[0][3],t->uv[1][2],t->uv[1][3]},col,gearIA,field,offA,offI,rgbRB,uiGearPixels};
   void (*gearRaster147)(void*,unsigned,unsigned)=ddGearRows147?ddBandGearRows147:ddBandGear;
   if((unsigned)(x1-x0)*(y1-y0)>=2048u&&split>(unsigned)y0&&split<(unsigned)y1&&ddRasterBandStart(gearRaster147,&band,split,(unsigned)y1)){
     gearRaster147(&band,(unsigned)y0,split);ddRasterBandWait();
   }else gearRaster147(&band,(unsigned)y0,(unsigned)y1);
   goto gearComplete;
 }
 for(int Y=y0;Y<y1;Y++){
   float vi=v[0].uv[1]+(Y+.5f-y[0])*sy;
   float row[]={t->uvCross[0][0]*vi,t->uv[0][1]*vi,t->uvCross[1][0]*vi,t->uv[1][1]*vi};
   for(int X=x0;X<x1;X++){
     float *c=col[X];int s0=(int)((c[0]+row[0]+t->uv[0][2])*16384.f),t0=(int)((c[1]+row[1]+t->uv[0][3])*16384.f);
     int s1=(int)((c[2]+row[2]+t->uv[1][2])*4096.f),t1=(int)((c[3]+row[3]+t->uv[1][3])*4096.f);
     unsigned pair=ddGearPair(gearIA,s0,t0);int I=(int)(pair&255),A=(int)(pair>>8);
     int delta[2];if(two){delta[0]=offA[A];delta[1]=offI[I];}else for(int k=0;k<2;k++)delta[k]=((coeff[k][0]*(A-128)+(coeff[k][1]+coeff[k][2])*(I-128))>>3)*16;
     int ref=uiLinear(field,32,32,s1+delta[0],t1+delta[1],1,1),w=256-ref-(ref>>7);
     unsigned xx=X-x0,yy=Y-y0,k=((yy/4)*(W/4)+xx/4)*64+((yy&3)*4+(xx&3))*2;
     // 255*256+128 fits in a 16-bit lane; division and saturation remain independent.
     unsigned rb=rgbRB[I];unsigned rbSum=rb+(((rb*(unsigned)w+0x00800080u)>>8)&0x00ff00ffu);
     if(two){
        // G/B endpoints <=127 means even at maximum doubled brightness both remain <=254.
        // GX lerp(0,255,A) is exactly A for all 256 original input integers.
        uiGearPixels[k]=(unsigned char)A;uiGearPixels[k+1]=0;
        uiGearPixels[k+32]=(unsigned char)(rbSum>>16);uiGearPixels[k+33]=(unsigned char)rbSum;continue;
     }
     unsigned green=rgbG[I];
#if defined(__ARM_FEATURE_DSP)
     unsigned rbClamped=(unsigned)__builtin_arm_usat16((int)rbSum,8);
#else
     unsigned rbClamped=((unsigned)uiSelectSat(rbSum>>16)<<16)|uiSelectSat(rbSum&65535u);
#endif
     uiGearPixels[k]=alpha[A];uiGearPixels[k+1]=rbClamped>>16;
     uiGearPixels[k+32]=uiSelectSat(green+((green*w+128)>>8));uiGearPixels[k+33]=(unsigned char)rbClamped;
   }
 }
gearComplete: ;
 float aa=(x[1]-x[0])/du,bb=(y[1]-y[0])/dv;
 *t->image=(DDImage){.data=uiGearPixels,.w=W,.h=H,.fmt=6,.s=0,.t=0,.min=0,.mag=0,.slot=255};
 t->tev[0]=(DDStage){{15,15,15,8},{7,5,4,7},0,0,0,0};t->count=t->gens=1;t->indCount=t->indirect[0]=0;
 t->uvCross[0][0]=t->uvCross[0][1]=0;t->uv[0][0]=aa/W;t->uv[0][1]=bb/H;
 t->uv[0][2]=(x[0]-x0-aa*v[0].uv[0])/W;t->uv[0][3]=(y[0]-y0-bb*v[0].uv[1])/H;
 t->epoch=++uiGearSerial;++ddGearWarpDraws;ddGearWarpPixels+=(x1-x0)*(y1-y0);return 1;
}

static void submitRegular(const DDState*,const DDVertex*,unsigned);
// J148 scope: ONLY the PAL TTestStrSupervisor::drawAll loop, once the supervisor's actual BTI is bound.
// A segment's original four calls are 5-strip,3-list,5-strip,5-strip. Keep the source DDVertices.
static void submit(const DDState*,const DDVertex*,unsigned);
static struct {
 const void *owner;const void *certAddr;const C3D_Tex *certPage;u16 *indices;unsigned failedAlloc;
 unsigned draws,vertices,ni;const DDVertex *first,*last;DDState state;DDTextures textures;
} ddRope148;
static void ddRopeFlush148(void){
 if(!ddRope148.draws)return;ddUnowned199();
 const DDState*s=&ddRope148.state;u16*ix=ddRope148.indices;unsigned n=ddRope148.ni;
 ddCmd120(n,ix);                         // original normal pass, with actual RGB blend, Z and stencil
 alphaPass(s);ddCmd120(n,ix);endReplay(); // original forced destination alpha, clear only replay bit 0
 // Subsequent raw/external submissions must see the original LAST VBO and depth-only raster state.
 C3D_BufInfo*buf=C3D_GetBufInfo();BufInfo_Init(buf);BufInfo_Add(buf,ddRope148.last,sizeof(DDVertex),4,0x3210);
 depthPass(s);extern void ddContext143(void) __attribute__((weak));if(ddContext143)ddContext143();else C3Di_UpdateContext();
 ddRope148.draws=0;                      // no draw: all alpha passed under LEQUAL and wrote Z already
}
void ddRopeOwner148(const void *tex){
 ddRopeFlush148();ddRope148.owner=tex;ddRope148.failedAlloc=0;ddRope148.certAddr=NULL;ddRope148.certPage=NULL;
}
static int ddRopeVertsFinite148(const DDVertex*v,unsigned n){
 for(unsigned i=0;i<n;++i){for(unsigned j=0;j<3;++j)if(!__builtin_isfinite(v[i].xyz[j]))return 0;
 for(unsigned j=0;j<2;++j)if(!__builtin_isfinite(v[i].uv[j]))return 0;}return 1;
}
static __attribute__((noinline,noclone)) int ddRopePage148(void){
 _Static_assert(sizeof(C3D_TexEnv)==20&&sizeof(C3D_Tex)==24,"pinned C3D texture ABI");
 C3D_Tex*t;__builtin_memcpy(&t,ddTailContext92+280,sizeof t);
 if(!t||!t->data||t->width!=32||t->height!=16||t->maxLevel>1||t->minLevel>t->maxLevel||
    (t->param&0x70000000u)||((t->param>>8)&3u)==GPU_CLAMP_TO_BORDER||((t->param>>12)&3u)==GPU_CLAMP_TO_BORDER)return 0;
 const C3D_TexEnv*e=(const C3D_TexEnv*)(ddTailContext92+0x124);
 for(unsigned j=0;j<6;j++){
  if(e[j].funcAlpha!=GPU_REPLACE||(e[j].opAlpha&7u)!=GPU_TEVOP_A_SRC_ALPHA||e[j].scaleAlpha!=GPU_TEVSCALE_1||
    (e[j].srcAlpha&15u)!=(unsigned)(j?GPU_PREVIOUS:GPU_TEXTURE0))return 0;
 }
 if(t->fmt==GPU_RGB8)return t->size==32*16*3;
 if(t->fmt!=GPU_RGBA8||t->size!=32*16*4)return 0;
 if(ddRope148.certPage==t&&ddRope148.certAddr==t->data)return 1;
 unsigned char*p=t->data;for(unsigned n=t->size+(t->maxLevel?t->size/4:0),i=0;i<n;i+=4)if(p[i]!=255)return 0;
 ddRope148.certPage=t;ddRope148.certAddr=t->data;return 1;
}
static int ddRopeStart148(const DDState*s,const DDVertex*v,unsigned n){
 if(s->primitive!=0x98||n!=5||!ddRope148.owner||!replay||!earlyWrite(s)||ghost125||ddParticleActive||
   s->depth[0]!=1||s->depth[1]!=3||s->depth[2]!=1||s->blend[0]!=1||s->blend[1]!=4||s->blend[2]!=5||
   !s->dstEnabled||s->pixelFmt!=1||!s->alphaWrite||s->cull!=0||
   s->alphaTest!=0x601||ddTextures.indCount||ddTextures.count!=1||
   ddTextures.image[0].data!=ddRope148.owner||ddTextures.image[0].w!=32||ddTextures.image[0].h!=16||ddTextures.image[0].fmt!=14)return 0;
 shaderProgram_s*live;__builtin_memcpy(&live,ddTailContext92+36,4);
 if(!ddRopeVertsFinite148(v,n))return 0;
 for(int i=0;i<3;i++)for(int j=0;j<4;j++)if(!__builtin_isfinite(s->pos[i][j]))return 0;
 for(int i=0;i<4;i++)for(int j=0;j<4;j++)if(!__builtin_isfinite(s->projection[i][j]))return 0;
 if(!live||live!=ddEntryOwner147||live->vertexShader!=ddEntryVertex147||live->geometryShader||!ddRopePage148())return 0;
 if(!ddRope148.indices){              // immutable maximum eight-segment table, retained for process lifetime
   if(ddRope148.failedAlloc)return 0;u16*ip=linearAlloc(8*30*sizeof(u16));if(!ip){ddRope148.failedAlloc=1;return 0;}
   static const u16 list[30]={0,1,2,2,1,3,2,3,4,5,6,7,8,9,10,10,9,11,10,11,12,13,14,15,15,14,16,15,16,17};
   for(unsigned g=0;g<8;g++)for(unsigned j=0;j<30;j++)ip[30*g+j]=list[j]+g*18;
   GSPGPU_FlushDataCache(ip,8*30*sizeof(u16));ddRope148.indices=ip;
 }
 u32 origin148,ip148=osConvertVirtToPhys(ddRope148.indices);__builtin_memcpy(&origin148,ddTailContext92+64,4);
 if(!ip148||ip148<origin148||(ip148-origin148)>0x7fffffffu)return 0;
 ddRope148.last=ddRope148.first=v;__builtin_memcpy(&ddRope148.state,s,sizeof(*s));__builtin_memcpy(&ddRope148.textures,&ddTextures,sizeof(ddTextures));
 ddRope148.draws=1;ddRope148.vertices=5;ddRope148.ni=9;return 1;
}
static int ddRopeCarry148(const DDState*s,const DDVertex*v,unsigned n){
 unsigned d=ddRope148.draws,tri=(d&3)==1;const DDState*o=&ddRope148.state;
 if(d>=32||v!=ddRope148.first+ddRope148.vertices||n!=(tri?3u:5u)||(unsigned)s->primitive!=(tri?0x90u:0x98u)||n>remaining||!ddRopeVertsFinite148(v,n))return 0;
 enum{off=__builtin_offsetof(DDState,primitive)};
 if(__builtin_memcmp(s,o,off)||__builtin_memcmp((const u8*)s+off+1,(const u8*)o+off+1,sizeof(*s)-off-1)||
   __builtin_memcmp(&ddTextures,&ddRope148.textures,sizeof(ddTextures)))return 0;
 ddRope148.last=v;ddRope148.draws=1+d;ddRope148.vertices+=n;ddRope148.ni+=tri?3:9;
 ++ddPicaDrawSerial;remaining-=n;ddBind(submit,(DDVertex*)v+n,remaining);return 1;
}

static void submit(const DDState *s,const DDVertex *v,unsigned n){delta153=set153=0;if(ddRope148.draws){if(ddRopeCarry148(s,v,n))return;ddRopeFlush148();}ddForgetTev70();
    if(ddTextures.indCount==1&&ddTextures.count==2&&!ddTextures.indirect[0]&&ddTextures.indirect[1]){
        DDTextures before=ddTextures;int r=ddGearWarp(s,v,n,width,height);
        if(r==2)return;
        if(r==1){submitRegular(s,v,n);ddTextures=before;return;}
    }
    if(ddTextures.indCount==1&&ddTextures.count==2&&ddTextures.indirect[0]&&!ddTextures.indirect[1]){
        DDTextures before=ddTextures;int r=ddTitleWarp(s,v,n,width,height);
        if(r==2)return;
        if(r==1){submitRegular(s,v,n);ddTextures=before;return;}
    }
    if(ddTextures.indCount==1&&ddTextures.count==3&&ddTextures.indirect[0]&&ddTextures.indirect[1]){
        DDTextures before=ddTextures;int r=ddSelectWarp(s,v,n,width,height);
        if(r==2)return;
        if(r==1){submitRegular(s,v,n);ddTextures=before;return;}
    }
    if(ddTextures.indCount==1&&ddTextures.count==1&&ddTextures.indirect[0]){
        DDTextures before=ddTextures;
        int r=ddCourseWarp(s,v,n,width,height);
        if(r==2)return;
        if(r==1){submitRegular(s,v,n);ddTextures=before;return;}
    }
    submitRegular(s,v,n);
}
// Camera-space translucent packets outside the same clip plane. Inspect
// actual vertices, not just emitter origins (wheel sparks can trail on screen).
// These are direct GX quads only, not skinned/world meshes or indexed JPA.
static __attribute__((noinline)) int ddOutside233(const DDState *s,const DDVertex *v,unsigned n){
    if(!n || (n&3u) || n>256 || ddLowerUI || ddM1Pass || !s->viewportSet ||
       ddTextures.indCount || ddTextures.envEnabled || ghost125 || kartStencil168)return 0;
    static const float ident[3][4]={{1,0,0,0},{0,1,0,0},{0,0,1,0}};
    static const float view[4]={0,0,608,448}, last[4]={0,0,-1,0};
    const float (*p)[4]=s->projection;
    if(__builtin_memcmp(s->viewport,view,16)||__builtin_memcmp(s->pos,ident,48)||
       __builtin_memcmp(p[3],last,16)||p[0][1]!=0||p[0][2]!=0||p[0][3]!=0||
       p[1][0]!=0||p[1][2]!=0||p[1][3]!=0||
       !(__builtin_fabsf(p[0][0])<8 && __builtin_fabsf(p[1][1])<8))return 0;
    unsigned mask=31;
    for(unsigned j=0;j<n;++j){
        float x=v[j].xyz[0]*p[0][0],y=v[j].xyz[1]*p[1][1],z=-v[j].xyz[2];
        float r=z*1.125f+16.f;
        if(__builtin_fabsf(x)<=r && __builtin_fabsf(y)<=r)return 0;
        if(!(__builtin_fabsf(x)<1.e6f&&__builtin_fabsf(y)<1.e6f&&__builtin_fabsf(z)<1.e6f))return 0;
        mask&=(z< -16.f)|((x>r)<<1)|((-x>r)<<2)|((y>r)<<3)|((-y>r)<<4);
        if(!mask)return 0;
    }
    return 1;
}
static void submitRegular(const DDState *s,const DDVertex *v,unsigned n){
    if(queueParticle(s,v,n))return;
    if(!ddParticleActive && s->primitive==0x80 && s->blend[0]==1 && s->projection[3][3]==0.f &&
       !s->depth[2] && ddOutside233(s,v,n)){++ddBlend233[0][4];return;}
    ddFlushParticles();
    unsigned used=n,groups=0;
    int points=s->primitive==0xb8;
    switch(s->primitive){
        case 0x80:if(n%4)goto reject;break;
        case 0x90:case 0x98:case 0xa0:break;
        case 0xa8:if(n%2)goto reject;groups=n/2;break;
        case 0xb0:if(n<2)goto reject;groups=n-1;break;
        case 0xb8:groups=n;break;
        default:goto reject;
    }
    if(groups){
        if(!(points?s->pointSize:s->lineWidth))return;
        used+=(groups*6*sizeof(WideVertex)+sizeof(*v)-1)/sizeof(*v);
        if(used>remaining)goto reject;
    }
    if(setup(s,0)<=0)return;
    setMode(groups?(points?3:2):0);
    C3D_BufInfo *buf=C3D_GetBufInfo();
    BufInfo_Init(buf);
    int slot;
    if(groups){
        WideVertex *dst=(WideVertex *)(v+n);
        float w=s->viewportSet?s->viewport[2]:width,h=s->viewportSet?s->viewport[3]:height;
        float size=(points?s->pointSize:s->lineWidth)/6.f;
        C3D_FVUnifSet(GPU_VERTEX_SHADER,pixelScale,w,h,size/w,size/h);
        C3D_CullFace(GPU_CULL_NONE);
        expand(s,v,dst,groups,points);
        slot=BufInfo_Add(buf,dst,sizeof(*dst),4,0x3210);
        n=6*groups;
    }else slot=BufInfo_Add(buf,v,sizeof(*v),4,0x3210);
    if(slot<0){if(replay)endReplay();goto reject;}
    ++ddPicaDrawSerial;
    C3D_Mtx m;
    for(int i=0;i<3;i++)m.r[i]=row(s->pos[i]);
    m.r[3]=FVec4_New(0,0,0,1);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,model,&m);
    if(ddRope148.owner&&ddRopeStart148(s,v,n))goto consumed148;
    unsigned owner202=0;
    if(__builtin_expect(known199.b<256,0)){
        int k199=ddAlphaClass199(s,replay);ddAlphaEnter199(k199);owner202=(unsigned)(k199!=0);
        if(k199>=2){drawArrays(s,n,v,owner202);alphaPass(s);endReplay();goto consumed148;}
    }
    drawArrays(s,n,v,owner202);
    if(replay){
        alphaPass(s);
        drawArrays(s,n,v,owner202);
        endReplay();
    }
    if(earlyWrite(s)){
        depthPass(s);
        drawArrays(s,n,v,owner202);
    }
    // Keep submitted vertices immutable until the frame fence.
consumed148:
    remaining-=used;
    ddBind(submit,(DDVertex *)(v+used),remaining);
    return;
reject:
    ++ddPicaRejected;
}

// Dynamic shadow geometry shares the frame-fenced arena with direct draws.
// Keep consumption in DDVertex units so the next wide primitive sees the
// correct available space. Both the mesh header and indices are word-aligned.
static DDVertex *frameEnd;
extern int ddSinkIs186(DDSink);
// Leave room for the main HUD and lower map even when the second view
// encounters a dense pack. The two limits move together: no cursor rewind.
static unsigned keepTail314(unsigned count){
    if(!frameEnd||!ddSinkIs186(submit))return 0;
    const unsigned reserve=remaining<count?remaining:count;
    frameEnd-=reserve;remaining-=reserve;
    ddBind(submit,frameEnd-remaining,remaining);
    return reserve;
}
void ddReturnHud226(unsigned reserve){
    if(!reserve)return;
    frameEnd+=reserve;remaining+=reserve;
    ddBind(submit,frameEnd-remaining,remaining);
}
unsigned ddKeepHud226(void){return keepTail314(2048);}
// DD_BATTLE314. World effects, skinned geometry and both LCDs share
// the same linear cursor. Carve out the UI tail before the first scene
// packet, including when the rear camera is off. Never rewind a draw.
static unsigned battleTail314;
void ddBattleHud314(int begin){
    if(begin){
        if(!battleTail314)battleTail314=keepTail314(3072);
    }else if(battleTail314){
        ddReturnHud226(battleTail314);
        battleTail314=0;
    }
}
int ddBattleFxFull314(void){
    // Apply back pressure only between world emitters. Keep commands
    // for overlays, LCD switches and transfers. Particle logic runs normally.
    if(!battleTail314)return 0;
    return remaining<64 || (gpuCmdBufSize && gpuCmdBufOffset>=gpuCmdBufSize-gpuCmdBufSize/8);
}
// ddPrimitive is synchronous. Only scope the index payload during this call.
// Keep the same state setup, culling, blend, alpha replay and frame fencing.
int ddPackedShadow186(unsigned verts,unsigned count,DDPrimitiveWriter write,const void *ctx){
    if(!verts||verts>1920||!count||count>11520||count%12||ddCast186.indices||
       ddTextures.indCount||ddParticleActive||ddRope148.owner||!ddSinkIs186(submit))return 0;
    const unsigned units=verts+(count*2+sizeof(DDVertex)-1)/sizeof(DDVertex);
    if(units>remaining)return 0;
    ddCast186.verts=verts;ddCast186.indices=count;
    ddPrimitive(0x90,units,write,ctx);
    ddCast186.indices=0;
    return 1;
}
void *ddClusterArena(unsigned bytes){
    if(!ddCurrentState()||!frameEnd||!bytes||bytes>remaining*sizeof(DDVertex))return NULL;
    unsigned used=(bytes+sizeof(DDVertex)-1)/sizeof(DDVertex);
    DDVertex *out=frameEnd-remaining;
    remaining-=used;
    ddBind(submit,out+used,remaining);
    return out;
}

// Caller owns a fresh linear arena for each in-flight frame and an active target.
// Only frame3ds registers its immutable program after attachment. Clear on
// uninstall (including failed boot) before freeing the instance. Other callers
// continue to validate every time; they also invalidate saved slot values.
// resident program declared before receiver scope
static const void *ddVerifiedShader;
void ddPicaResident(shaderProgram_s *p){ddForgetTev70();ddResidentProgram=p;ddVerifiedShader=NULL;ddEntryOwner147=NULL;ddEntryVertex147=NULL;
 if(p&&p->vertexShader&&!p->geometryShader){DVLE_s*e=p->vertexShader->dvle;
   if(e&&e->type==VERTEX_SHDR&&e->mainOffset==0&&e->dvlp&&e->dvlp->codeData==ddDirectCode147&&e->dvlp->codeSize==512){
     ddEntryOwner147=p;ddEntryVertex147=p->vertexShader;
   }
 }}
bool ddPicaBegin(shaderProgram_s *program,DDVertex *arena,unsigned count){ddAlphaInvalidate199();
    ddBind(NULL,NULL,0);
    if(!program||!program->vertexShader||!arena||!count)return false;
    if(program!=ddResidentProgram||ddVerifiedShader!=program->vertexShader){
        ddVerifiedShader=NULL;ddCanon144=0;
    projection=shaderInstanceGetUniformLocation(program->vertexShader,"projection");
    model=shaderInstanceGetUniformLocation(program->vertexShader,"modelView");
    uvScale=shaderInstanceGetUniformLocation(program->vertexShader,"uvScale");
    useMesh=shaderInstanceGetUniformLocation(program->vertexShader,"useMesh");
    palette=shaderInstanceGetUniformLocation(program->vertexShader,"palette");
    #define LOCATION(x) x=shaderInstanceGetUniformLocation(program->vertexShader,#x);if(x<0)return false
    LOCATION(heatClamp);LOCATION(wide);LOCATION(pointSprite);LOCATION(pixelScale);LOCATION(fogCoord);
    LOCATION(uiThird); LOCATION(uiRows); if(uiRows+1>=96||uiThird<104||uiThird>=120)return false;
    LOCATION(vertexMaterial);LOCATION(vertexAmbient);
    LOCATION(envQ77);LOCATION(positionProjection77);LOCATION(metalST259);
    if(metalST259>=96)return false;
    if(envQ77<0||envQ77>=96||positionProjection77<104)return false;
    LOCATION(projectSecond);LOCATION(regAlpha);LOCATION(regRGB);LOCATION(baseReflection);LOCATION(copyUV);LOCATION(normals);LOCATION(shade);LOCATION(reflection);LOCATION(needNormal);
    LOCATION(lamp);LOCATION(diffuse);LOCATION(ambient);LOCATION(material);LOCATION(envS);LOCATION(envT);
    #undef LOCATION
    if(heatClamp<104||wide<104||pointSprite<104||pixelScale>=96||regAlpha<104||regRGB<104||baseReflection<104||copyUV<104||normals+30>96||shade<104||reflection<104||needNormal<104)return false;
    if(shaderInstanceGetUniformLocation(program->vertexShader,"uvScale1")!=uvScale+1)return false;
    if(shaderInstanceGetUniformLocation(program->vertexShader,"uvCross")!=uvScale+2)return false;
    if(projection<0||model<0||uvScale<0||useMesh<0x68||useMesh>=0x78||palette<0||palette+30>96)return false;
        // The direct path writes UV0/1/2 even on the untextured first pass.
        // Set the initial state once, before any material overrides individual slots.
        C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale,1,1,0,0);
        C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale+1,1,1,0,0);
        C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale+2,0,0,0,0);
        C3D_FVUnifSet(GPU_VERTEX_SHADER,fogCoord,0,0,0,0);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,heatClamp,false);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER,uiThird,false);
        if(program==ddResidentProgram)ddVerifiedShader=program->vertexShader;
    }
    heatUsed=0;
    ddTextureBegin();
    C3D_BindProgram(program);ddShellBaseProgram=program;
    meshMode=-1;
    setMode(0);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);
    for(int i=0;i<6;i++)C3D_TexEnvInit(C3D_GetTexEnv(i));
    C3D_TexEnvSrc(C3D_GetTexEnv(0),C3D_Both,GPU_PRIMARY_COLOR,0,0);
    battleTail314=0;
    frameEnd=arena+count;
    fire239[0].mesh=fire239[1].mesh=NULL;
    remaining=count;
    ddBind(submit,arena,count);
    return true;
}

void ddLCDFlush(void){ddAlphaInvalidate199();ddRopeFlush148();ddFlushParticles();ddForgetTev70();}
