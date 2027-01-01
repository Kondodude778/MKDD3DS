// Original single-view shadow volume alpha domain. Sample the live copied
// render-target alpha and apply clamp((A-(255-(depth&252)))*4).
// This replaces the CPU half-size alpha readback with native GPU sampling.
// The original half-resolution reconstruction filter is not yet matched.
typedef struct {
    HeatVertex v[4];
    uint16_t idx[6];
} ShadowQuad;
static ShadowQuad *shadowQuad;
static C3D_Tex shadowCapture;
unsigned ddShadowOverlayDraws,ddShadowOverlayRejected;
static void rearExit(void);
void ddShadowOverlayExit(void){
    rearExit();
    if(shadowQuad)linearFree(shadowQuad);
    if(shadowCapture.data)C3D_TexDelete(&shadowCapture);
    shadowQuad=NULL;shadowCapture=(C3D_Tex){0};
}
static int prepareQuad238(void){
    if(!shadowQuad){
        shadowQuad=linearAlloc(sizeof *shadowQuad);
        if(!shadowQuad)goto fail;
        for(unsigned y=0;y<2;y++)for(unsigned x=0;x<2;x++){
            shadowQuad->v[y*2+x]=(HeatVertex){{x,y,0},~0u,{x,y}};
        }
        static const uint16_t idx[]={0,1,2,2,1,3};
        memcpy(shadowQuad->idx,idx,sizeof idx);
        if(R_FAILED(GSPGPU_FlushDataCache(shadowQuad,sizeof *shadowQuad))){linearFree(shadowQuad);shadowQuad=NULL;goto fail;}
    }
    if(!shadowCapture.data){
        if(!C3D_TexInitVRAM(&shadowCapture,256,512,GPU_RGBA8))goto fail;
        C3D_TexSetFilter(&shadowCapture,GPU_LINEAR,GPU_LINEAR);
        C3D_TexSetWrap(&shadowCapture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
    }
    return 1;
fail:return 0;
}
int ddShadowOverlay(unsigned depth,unsigned rgb){ddAlphaInvalidate199();
    const DDState *s=ddCurrentState();
    if(!s||window(s,NULL)<=0||!width||!height)goto fail;
    if(!prepareQuad238())goto fail;
    C3D_BufInfo *buf=C3D_GetBufInfo();BufInfo_Init(buf);
    if(BufInfo_Add(buf,shadowQuad->v,sizeof(HeatVertex),3,0x210)<0||!ddSnapshot(shadowCapture.data))goto fail;
    _Static_assert(sizeof(HeatVertex)==24,"compact stride");
    setMode(DD_COMPACT_UV);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_RED|GPU_WRITE_GREEN|GPU_WRITE_BLUE);
    C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ZERO);
    endReplay();
    C3D_TexBind(0,&shadowCapture);
    C3D_Mtx m;Mtx_Identity(&m);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,model,&m);
    m.r[0]=FVec4_New(2,0,0,-1);m.r[1]=FVec4_New(0,-2,0,1);m.r[2]=FVec4_New(0,0,0,-.5f);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,projection,&m);
    // ddSnapshot physical row=x. Texture T samples from row 511.
    if(ddM1Pass&&ddLowerUI){
        float hh=(120*ddM1HalfH+28)/57,hw=(160*ddM1HalfW+38)/76;
        C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale,0,0,(120.f+hh)/256,(352.f+hw)/512);
        C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale+2,-2.f*hh/256,-2.f*hw/512,0,0);
    }else if(ddM1Pass){
        C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale,0,0,(200.f-ddM1Y+ddM1HalfH)/256,(440.f-ddM1X+ddM1HalfW+(ddM1X+ddM1HalfW>328?ddM1X+ddM1HalfW-328:0))/512);
        C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale+2,-2.f*ddM1HalfH/256,-2.f*ddM1HalfW/512,0,0);
    }else{
    C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale,0,0,sceneH238()/256.f,1.f);
    C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale+2,-(float)sceneH238()/256,-(float)sceneW238()/512,0,0);
    }
    C3D_FVUnifSet(GPU_VERTEX_SHADER,pixelScale,.5f/256,(512.5f-sceneW238())/512,(sceneH238()-.5f)/256,511.5f/512);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,heatClamp,true);
    C3D_TexEnv env;C3D_TexEnvInit(&env);
    C3D_TexEnvSrc(&env,C3D_RGB,GPU_CONSTANT,0,0);
    C3D_TexEnvSrc(&env,C3D_Alpha,GPU_TEXTURE0,GPU_CONSTANT,0);
    C3D_TexEnvFunc(&env,C3D_Alpha,GPU_SUBTRACT);
    C3D_TexEnvScale(&env,C3D_Alpha,GPU_TEVSCALE_4);
    unsigned baseline=255-(depth&252);
    C3D_TexEnvColor(&env,(rgb&0xffffff)|(baseline<<24));
    C3D_SetTexEnv(0,&env);
    C3D_TexEnvInit(&env);
    for(unsigned i=1;i<6;i++)C3D_SetTexEnv(i,&env);
    C3D_DrawElements(GPU_TRIANGLES,6,C3D_UNSIGNED_SHORT,shadowQuad->idx);
    ++ddPicaDrawSerial;
    // Destination alpha is fixed by the original GX state, *after* RGB
    // blending with computed shadow opacity. Replaying only alpha is exact.
    if(s->alphaWrite&&s->pixelFmt==1&&s->dstEnabled){
        C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_ALPHA);
        C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
        C3D_TexEnvSrc(&env,C3D_Alpha,GPU_CONSTANT,0,0);
        C3D_TexEnvColor(&env,(unsigned)s->dstAlpha<<24);
        C3D_SetTexEnv(0,&env);
        const u32 *q199=gpuCmdBuf;unsigned at199=gpuCmdBufOffset;
        C3D_DrawElements(GPU_TRIANGLES,6,C3D_UNSIGNED_SHORT,shadowQuad->idx);
        ++ddPicaDrawSerial;
        ddAlphaSeed199(s,q199,at199,shadowQuad->idx);
    }
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,heatClamp,false);
    endReplay();
    ++ddShadowOverlayDraws;return 1;
fail:
    ++ddShadowOverlayRejected;return 0;
}

// One immutable, indexed screen batch. Twenty-eight samples form a radius-three
// disk around each covered pixel. The centre remains the original material.
typedef struct { HeatVertex v[29*4]; u16 ix[29*6]; } RearGrid;
static RearGrid *rearGrid;
static C3D_Tex rearMask;
extern int ddRearCopy(void*,unsigned,unsigned);
static void rearExit(void){
    if(rearGrid)linearFree(rearGrid);
    if(rearMask.data)C3D_TexDelete(&rearMask);
    rearGrid=NULL;rearMask=(C3D_Tex){0};
}
static void rearBuild(RearGrid *grid){
    // Process outside to inside so the nearest class wins a shared border.
    static const signed char delta[29][2]={
        {0,0},{-3,0},{3,0},{0,-3},{0,3},
        {-2,-2},{-2,2},{2,-2},{2,2},
        {-2,-1},{-2,1},{2,-1},{2,1},{-1,-2},{1,-2},{-1,2},{1,2},
        {-2,0},{2,0},{0,-2},{0,2},
        {-1,-1},{-1,1},{1,-1},{1,1},{0,-1},{0,1},{-1,0},{1,0}};
    static const u16 tri[]={0,1,2,2,1,3};
    for(int k=0;k<29;k++){
        for(int i=0;i<4;i++){
            float x=i&1,y=i>>1;
            grid->v[4*k+i]=(HeatVertex){{x,y,0},~0u,
                {x+delta[k][0]/144.f,y+delta[k][1]/84.f}};
        }
        for(int i=0;i<6;i++)grid->ix[k*6+i]=k*4+tri[i];
    }
}
static int rearInit(void){
    if(rearGrid)return 1;
    rearGrid=linearAlloc(sizeof *rearGrid);
    if(!rearGrid)return 0;
    rearBuild(rearGrid);
    if(R_FAILED(GSPGPU_FlushDataCache(rearGrid,sizeof *rearGrid))||
       !C3D_TexInitVRAM(&rearMask,128,256,GPU_RGBA8)){rearExit();return 0;}
    C3D_TexSetFilter(&rearMask,GPU_NEAREST,GPU_NEAREST);
    C3D_TexSetWrap(&rearMask,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
    return 1;
}
void ddRearResolve(void){
    unsigned kinds=rearKinds;rearKinds=0;
    if(!kinds)return;
    endReplay();
    if(ddM1Pass!=3||ddLowerUI||ddM1HalfH<11||!rearInit())return;
    ddAlphaInvalidate199();ddForgetTev70();
    int cx=200-ddM1Y,cy=328-ddM1X;
    // Viewport Y runs opposite to the physical tiled framebuffer row.
    // Match ddCopyOffset and the shadow snapshot at pixel centres.
    int rowCenter=ddM1X+72;
    // Copy a complete, aligned 152-row tile region. Shift only the sample
    // origin and clamp taps to the portion that is on the display.
    int clip232=cy<72?72-cy:0;
    int x=(cx-42)&~7,y=(rowCenter-72)&~7;
    if(y>248)y=248;
    int rx=(42*ddM1HalfH+28)/57;
    C3D_BufInfo *buf=C3D_GetBufInfo();BufInfo_Init(buf);
    if(BufInfo_Add(buf,rearGrid->v,sizeof(HeatVertex),3,0x210)<0)return;
    setMode(DD_COMPACT_UV);
    C3D_SetViewport(cx-42,cy-72+clip232,84,144);
    C3D_SetScissor(GPU_SCISSOR_NORMAL,cx-rx,cy-72+clip232,cx+rx,cy+72);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_Mtx m;Mtx_Identity(&m);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,model,&m);
    m.r[0]=FVec4_New(2,0,0,-1);m.r[1]=FVec4_New(0,-2,0,1);m.r[2]=FVec4_New(0,0,0,-.5f);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,projection,&m);
    C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale,0,0,(cx+42-x)/128.f,(256.f-rowCenter+72+y+clip232)/256.f);
    C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale+2,-84.f/128,-144.f/256,0,0);
    C3D_FVUnifSet(GPU_VERTEX_SHADER,pixelScale,(cx-rx-x+.5f)/128,
        (256.f-rowCenter-72+y+clip232+.5f)/256,(cx+rx-x-.5f)/128,(256.f-rowCenter+72+y-.5f)/256);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,heatClamp,true);
    C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_ALPHA);
    C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
    C3D_StencilOp(GPU_STENCIL_KEEP,GPU_STENCIL_KEEP,GPU_STENCIL_KEEP);
    C3D_TexEnv e;C3D_TexEnvInit(&e);
    for(int i=1;i<6;i++)C3D_SetTexEnv(i,&e);
    C3D_TexEnvSrc(&e,C3D_Both,GPU_CONSTANT,0,0);
    // Resolve only after the native volume shadow has consumed destination alpha.
    for(unsigned tag=0;tag<=32;tag+=16){
        if(tag&&!(kinds&tag))continue;
        C3D_StencilTest(true,GPU_EQUAL,tag,0x30,0);
        C3D_TexEnvColor(&e,tag==32?0xc0000000u:tag==16?0x80000000u:0);
        C3D_SetTexEnv(0,&e);
        C3D_DrawElements(GPU_TRIANGLES,6,C3D_UNSIGNED_SHORT,rearGrid->ix);
        ++ddPicaDrawSerial;
    }
    if(ddRearCopy(rearMask.data,x,y)){
        C3D_TexBind(0,&rearMask);
        C3D_StencilTest(true,GPU_EQUAL,0,0x30,0);
        C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_RED|GPU_WRITE_GREEN|GPU_WRITE_BLUE);
        // Alpha codes 128 and 192 give A*(1-A) of 64 and 47.
        // Both an empty sample and opaque framebuffer padding must fail.
        C3D_AlphaTest(true,GPU_GREATER,32);
        // A0=saturate((mask-128)*4), RGB0=red.
        C3D_TexEnvSrc(&e,C3D_Alpha,GPU_TEXTURE0,GPU_CONSTANT,0);
        C3D_TexEnvFunc(&e,C3D_Alpha,GPU_SUBTRACT);
        C3D_TexEnvScale(&e,C3D_Alpha,GPU_TEVSCALE_4);
        C3D_TexEnvColor(&e,0x802424ffu);C3D_SetTexEnv(0,&e);
        C3D_TexEnvInit(&e);
        C3D_TexEnvSrc(&e,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,GPU_PREVIOUS);
        C3D_TexEnvOpRgb(&e,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_ALPHA);
        C3D_TexEnvFunc(&e,C3D_RGB,GPU_INTERPOLATE);
        C3D_TexEnvSrc(&e,C3D_Alpha,GPU_TEXTURE0,GPU_TEXTURE0,0);
        C3D_TexEnvOpAlpha(&e,GPU_TEVOP_A_SRC_ALPHA,GPU_TEVOP_A_ONE_MINUS_SRC_ALPHA,0);
        C3D_TexEnvFunc(&e,C3D_Alpha,GPU_MODULATE);
        C3D_TexEnvColor(&e,0xff0090ffu);C3D_SetTexEnv(1,&e);
        int x0=cx-rx,x1=cx+rx,y0=cy-72+clip232,y1=cy+72;
        outline235[0]+=(x1-x0)*(y1-y0);
        if(x0<cx+rect235[0])x0=cx+rect235[0];
        if(y0<cy+rect235[1])y0=cy+rect235[1];
        if(x1>cx+rect235[2])x1=cx+rect235[2];
        if(y1>cy+rect235[3])y1=cy+rect235[3];
        if(x0<x1&&y0<y1){
            outline235[1]+=(x1-x0)*(y1-y0);
            C3D_SetScissor(GPU_SCISSOR_NORMAL,x0,y0,x1,y1);
            C3D_DrawElements(GPU_TRIANGLES,28*6,C3D_UNSIGNED_SHORT,rearGrid->ix+6);
            ++ddPicaDrawSerial;
            C3D_SetScissor(GPU_SCISSOR_NORMAL,cx-rx,cy-72+clip232,cx+rx,cy+72);
        }
    }
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,heatClamp,false);
    endReplay();ddForgetTev70();ddAlphaInvalidate199();
}
