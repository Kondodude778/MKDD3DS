// PAL GeoShimmer runs once per frame in single-view races. The grid stays
// immutable through the GPU fence. Only its phase changes every frame.
#include <string.h>
#include <math.h>
extern int ddSnapshot(void *);
enum { HeatSteps=8, HeatX=11*HeatSteps, HeatY=16*HeatSteps };
typedef struct {float xyz[3];u32 color;float uv[2];} HeatVertex;
typedef struct {
    HeatVertex v[(HeatX+1)*(HeatY+1)];
    u16 indices[6*HeatX*HeatY];
} HeatGrid;
static HeatGrid *heatGrid;
static C3D_Tex heatTex;
static struct HeatKey {
    u8 pixels[2048];
    float matrix[2][3];
    int exponent,bias,width,height,active;
} heatKey;
static int heatValid,heatUsed;
unsigned ddHeatBuilds,ddHeatRejected;
void ddShimmerExit(void){
    if(heatGrid)linearFree(heatGrid);
    if(heatTex.data)C3D_TexDelete(&heatTex);
    heatTex=(C3D_Tex){0};heatGrid=NULL;heatValid=heatUsed=0;
}
// IA8 is tiled in 4x4 blocks. GX indirect S,T,U take A,B,G.
static void heatSample(unsigned x,unsigned y,float *s,float *t){
    unsigned a=0,b=0;
    for(unsigned j=0;j<2;j++)for(unsigned i=0;i<2;i++){
        unsigned u=(x+i)&31,v=(y+j)&31;
        unsigned off=2*((v/4*8+u/4)*16+v%4*4+u%4);
        a+=heatKey.pixels[off];b+=heatKey.pixels[off+1];
    }
    *s=a*.25f;*t=b*.25f;
}
static int heatPrepare(int active){
    const DDIndirectOp *op=ddIndirect.op+2;
    const DDImage *src=ddTextures.image+1;
    if(active&&(!src->data||src->fmt!=3||src->w!=32||src->h!=32||src->s!=1||src->t!=1||
        ddTextures.indCount!=1||!ddTextures.indirect[2]||op->source||op->format||
        (op->bias!=0&&op->bias!=7)||op->matrix!=1||op->wrapS||op->wrapT||op->add||op->lod||op->alpha||
        ddIndirect.coord[0]!=1||ddIndirect.map[0]!=1||ddIndirect.scaleS[0]||ddIndirect.scaleT[0]||
        !ddTextures.transformed[1]||ddTextures.uv[1][0]!=10||ddTextures.uv[1][1]!=15||
        ddTextures.uvCross[1][0]||ddTextures.uvCross[1][1]))return 0;
    if(!heatGrid)heatGrid=linearAlloc(sizeof *heatGrid);
    if(!heatGrid)return 0;
    if(heatValid&&heatKey.active==active&&heatKey.width==(int)width&&heatKey.height==(int)height&&
        (!active||(heatKey.bias==op->bias&&heatKey.exponent==ddIndirect.exponent[0]&&
          !memcmp(heatKey.matrix,ddIndirect.matrix[0],sizeof heatKey.matrix)&&
          !memcmp(heatKey.pixels,src->data,sizeof heatKey.pixels))))return 1;
    heatValid=0;heatKey.active=active;heatKey.width=width;heatKey.height=height;
    heatKey.bias=op->bias;heatKey.exponent=ddIndirect.exponent[0];
    memcpy(heatKey.matrix,ddIndirect.matrix[0],sizeof heatKey.matrix);
    if(active)memcpy(heatKey.pixels,src->data,sizeof heatKey.pixels);
    unsigned nx=active?HeatX:1,ny=active?HeatY:1;
    float scale=ldexpf(2.f,heatKey.exponent);
    u16 *index=heatGrid->indices;
    for(unsigned y=0;y<=ny;y++)for(unsigned x=0;x<=nx;x++){
        unsigned n=y*(nx+1)+x;
        float u=active?x/(10.f*HeatSteps):x,v=active?y/(15.f*HeatSteps):y;
        HeatVertex *p=heatGrid->v+n;
        *p=(HeatVertex){{u,v,0},~0u,{u,v}};
        if(active){
            float a,b;
            heatSample(x*4+31,y*4+31,&a,&b);
            if(op->bias){a-=128;b-=128;}
            for(int k=0;k<2;k++){
                const float *m=heatKey.matrix[k];
                p->uv[k]+=scale*(m[0]*a+(m[1]+m[2])*b)/(k?height:width);
            }
        }
        if(x<nx&&y<ny){
            *index++=n;*index++=n+1;*index++=n+nx+1;
            *index++=n+nx+1;*index++=n+1;*index++=n+nx+2;
        }
    }
    if(R_FAILED(GSPGPU_FlushDataCache(heatGrid,sizeof *heatGrid)))return 0;
    heatValid=1;++ddHeatBuilds;return 1;
}
static void heatLevel(unsigned threshold,unsigned alpha,int far){
    C3D_TexEnv env;
    C3D_TexEnvInit(&env);
    C3D_TexEnvSrc(&env,C3D_RGB,GPU_TEXTURE0,0,0);
    C3D_TexEnvSrc(&env,C3D_Alpha,GPU_CONSTANT,0,0);
    C3D_TexEnvColor(&env,alpha<<24);
    C3D_SetTexEnv(0,&env);
    // Incoming Z <= stored Z. Clear the far-band mark on the nearer pass.
    C3D_DepthMap(true,0,((threshold|0xf000u)<<8)/16777215.f);
    C3D_StencilTest(true,far?GPU_ALWAYS:GPU_EQUAL,far?2:0,2,2);
    C3D_StencilOp(far?GPU_STENCIL_KEEP:GPU_STENCIL_ZERO,GPU_STENCIL_KEEP,
                  far?GPU_STENCIL_REPLACE:GPU_STENCIL_KEEP);
    C3D_DrawElements(GPU_TRIANGLES,heatKey.active?6*HeatX*HeatY:6,C3D_UNSIGNED_SHORT,heatGrid->indices);
    ++ddPicaDrawSerial;
}
void ddShimmer(const int *z,const u8 *alpha,int active){
    if(!width||!height||heatUsed||!heatPrepare(active))goto fail;
    if(!heatTex.data){
        if(!C3D_TexInitVRAM(&heatTex,256,512,GPU_RGBA8))goto fail;
        C3D_TexSetFilter(&heatTex,GPU_LINEAR,GPU_LINEAR);
        C3D_TexSetWrap(&heatTex,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
    }
    C3D_BufInfo *buf=C3D_GetBufInfo();
    BufInfo_Init(buf);
    if(BufInfo_Add(buf,heatGrid->v,sizeof(HeatVertex),3,0x210)<0||!ddSnapshot(heatTex.data))goto fail;
    heatUsed=1;
    _Static_assert(sizeof(HeatVertex)==24,"compact stride");
    setMode(DD_COMPACT_UV);
    C3D_SetViewport(0,origin238(),sceneH238(),sceneW238());
    C3D_SetScissor(GPU_SCISSOR_DISABLE,0,0,240,400);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_DepthTest(true,GPU_LEQUAL,GPU_WRITE_RED|GPU_WRITE_GREEN|GPU_WRITE_BLUE);
    C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ZERO);
    C3D_TexBind(0,&heatTex);
    C3D_TexEnv env;
    C3D_TexEnvInit(&env);
    for(int i=1;i<6;i++)C3D_SetTexEnv(i,&env);
    const float *uv=ddTextures.uv[1];
    float x=active?(uv[2]-floorf(uv[2]))/10:0,y=active?(uv[3]-floorf(uv[3]))/15:0;
    C3D_Mtx m;
    Mtx_Identity(&m);
    m.r[0].w=-x;m.r[1].w=-y;
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,model,&m);
    m.r[0]=FVec4_New(2,0,0,-1);m.r[1]=FVec4_New(0,-2,0,1);
    m.r[2]=FVec4_New(0,0,0,-.5f);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,projection,&m);
    // ddSnapshot copies the 240x400 rotated framebuffer into texture
    // physical rows 0..399. For screen x, physical texture row is x,
    // but PICA's sampling T is measured from the opposite end of 512 rows.
    // At pixel centres this is (511.5-x)/512, not (112.5+x)/512.
    // Shift the geometry and UV phases together, retaining indirect offsets.
    C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale,0,0,(1+y)*sceneH238()/256,(512.f+x*sceneW238())/512);
    C3D_FVUnifSet(GPU_VERTEX_SHADER,uvScale+2,-(float)sceneH238()/256,-(float)sceneW238()/512,0,0);
    C3D_FVUnifSet(GPU_VERTEX_SHADER,pixelScale,.5f/256,(512.5f-sceneW238())/512,(sceneH238()-.5f)/256,511.5f/512);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,heatClamp,true);
    heatLevel(z[1]&4095,alpha[1],1);
    heatLevel(z[0]&4095,alpha[0],0);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,heatClamp,false);
    endReplay();
    return;
fail:
    ++ddHeatRejected;
}
