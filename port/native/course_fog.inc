// GX material fog represented in view-space using the otherwise unused
// texture coordinate/sampler 2. A 1D per-mode original fog curve avoids
// the PICA depth-LUT bottleneck at z≈1 (near 10 / far 200000 on courses).
// Texture values are calculated from the GX fog equation, not replacement art.
#include "material.h"
static C3D_Tex fogCurve[8];
unsigned ddFogDraws,ddFogUnmapped;
static unsigned fogMorton(unsigned x,unsigned y){
    return (x&1u)+2*(y&1u)+2*(x&2u)+4*(y&2u)+4*(x&4u)+8*(y&4u);
}
static unsigned fogAmount(unsigned mode,float f){
    if(f<0)f=0;else if(f>1)f=1;
    float a=f;
    switch(mode){
    case 4:a=1.f-exp2f(-8.f*f);break;
    case 5:a=1.f-exp2f(-8.f*f*f);break;
    case 6:a=exp2f(-8.f*(1.f-f));break;
    case 7:a=exp2f(-8.f*(1.f-f)*(1.f-f));break;
    }
    // GX rounds to 8 fractional bits (0..256); PICA alpha is UNORM8.
    int k=(int)(a*256.f+.5f);
    if(k<0)k=0;if(k>256)k=256;
    return (k*255+128)/256;
}
static int prepareFog(unsigned mode){
    C3D_Tex *tex=fogCurve+mode;
    if(tex->data)return 1;
    if(!C3D_TexInit(tex,1024,8,GPU_A8))return 0;
    for(unsigned x=0;x<1024;x++){
        unsigned char a=fogAmount(mode,x/1023.f);
        for(unsigned y=0;y<8;y++)((unsigned char*)tex->data)[64*(x/8)+fogMorton(x,y)]=a;
    }
    C3D_TexSetFilter(tex,GPU_NEAREST,GPU_NEAREST);
    C3D_TexSetWrap(tex,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
    C3D_TexFlush(tex);
    return 1;
}
void ddFogExit(void){
    for(unsigned i=0;i<8;i++)if(fogCurve[i].data){C3D_TexDelete(fogCurve+i);fogCurve[i]=(C3D_Tex){0};}
}
static void ddApplyCourseFog(const DDFog *f){
    if(!f->type)return;
    unsigned mode=f->type&7,stage=ddStagesUsed?ddStagesUsed:1;
    if((mode!=2&&mode<4)||f->range||stage>=6||!isfinite(f->start)||!isfinite(f->end)||!(f->end>f->start)||!prepareFog(mode)){
        // Never turn unsupported fog into a missing polygon.
        ++ddFogUnmapped;return;
    }
    float scale=1023.f/(1024.f*(f->end-f->start));
    C3D_FVUnifSet(GPU_VERTEX_SHADER,fogCoord,-scale,.5f/1024.f-scale*f->start,.5f/8.f,0);
    C3D_TexBind(2,fogCurve+mode);
    C3D_TexEnv env;C3D_TexEnvInit(&env);
    C3D_TexEnvSrc(&env,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_TEXTURE2);
    C3D_TexEnvOpRgb(&env,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_ALPHA);
    C3D_TexEnvFunc(&env,C3D_RGB,GPU_INTERPOLATE);
    C3D_TexEnvSrc(&env,C3D_Alpha,GPU_PREVIOUS,0,0);
    C3D_TexEnvColor(&env,f->rgba);
    C3D_SetTexEnv(stage,&env);
    ddStagesUsed=stage+1;if(stage==5)ddFinalStage=env;
    ++ddFogDraws;
}
