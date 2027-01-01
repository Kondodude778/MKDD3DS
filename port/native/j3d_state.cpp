// PAL 8004da44..8004eb58. Apply the renderer defaults directly instead
// of emitting hundreds of per-stage GX commands on every scene change.
#include "JSystem/J3D/J3DSys.h"
#include "texture.h"

namespace {
constexpr DDStage pass={{10,15,15,15},{5,7,7,7},0,0,255,255};
void stages(bool draw){
    auto &t=ddTextures;
    for(auto &s:t.tev)s=pass;
    for(unsigned i=0;i<4;i++){
        if(i||draw){
            t.reg[i]=0xffffffff;
            __builtin_memset(t.negative[i],0,sizeof t.negative[i]);
        }
        t.konst[i]=0xffffffff;
    }
    if(!draw){
        __builtin_memset(t.kColor,6,sizeof t.kColor);
        __builtin_memset(t.kAlpha,0,sizeof t.kAlpha);
    }
    __builtin_memset(t.swapMode,0,sizeof t.swapMode);
    // RGBA, RRRA, GGGA, BBBA, encoded relative to identity.
    t.swapTable[0]=0;t.swapTable[1]=0xc0^0xe4;
    t.swapTable[2]=0xd5^0xe4;t.swapTable[3]=0xea^0xe4;
    GXSetAlphaCompare(GX_ALWAYS,0,GX_AOP_AND,GX_ALWAYS,0);
}
void channels(bool draw){
    auto &t=ddTextures;
    for(int i=0;i<2;++i){
        t.material[i]=0xffffffff;
        if(!draw)t.ambient[i]=0;
    }
    for(int i=0;i<4;++i){
        t.lit[i]=t.lightMask[i]=t.ambientVertex[i]=0;
        t.materialReg[i]=draw;t.diffuse[i]=draw?2:0;t.attenuation[i]=2;
    }
}
void pixels(bool draw){
    GXSetColorUpdate(GX_TRUE);
    if(!draw)GXSetAlphaUpdate(GX_TRUE);
    GXSetBlendMode(draw?GX_BM_BLEND:GX_BM_NONE,GX_BL_SRCALPHA,GX_BL_INVSRCALPHA,draw?GX_LO_NOOP:GX_LO_CLEAR);
    GXSetZMode(GX_TRUE,GX_LEQUAL,GX_TRUE);
}
}

void J3DSys::setTexCacheRegion(GXTexCacheSize size){
    // Preserve the PAL TMEM region descriptors. PICA's resident texture
    // cache owns physical storage and survives drawInit between frames.
    const unsigned counts[]={8,4,1,0};
    unsigned id=unsigned(size);
    if(id>3)return;
    _60=counts[id];
    for(unsigned i=0;i<_60;++i){
        unsigned even=i*(1024u<<(2*id)),odd=even+0x4000;
        if((_34&0x80000000)&&i%2){unsigned temp=even;even=odd;odd=temp;}
        const unsigned bits=((id+3)<<15)|((id+3)<<18);
        unsigned pair[]={even|bits,odd|bits};
        u8 *p=_64+16*i;
        __builtin_memcpy(p,pair,sizeof pair);
        p[12]=0;p[13]=1;
    }
}
void J3DSys::reinitGenMode(){
    auto &t=ddTextures;
    t.channels=0;t.gens=t.count=1;t.indCount=0;
    t.waveMesh=nullptr;
    GXSetCullMode(GX_CULL_BACK);
}
void J3DSys::reinitLighting(){channels(false);}
void J3DSys::reinitTransform(){
    GXSetCurrentMtx(0);
    auto &t=ddTextures;
    t.envEnabled=t.copyUV=0;
    t.transformed[0]=t.transformed[1]=0;
    t.texMatrix[0]=t.texMatrix[1]=GX_IDENTITY;
    __builtin_memset(t.uvCross,0,sizeof t.uvCross);
    // The direct stream supplies only TEX0. A material binding validates
    // its own extra coordinate sources when it activates them.
    t.badGen[0]=0;
    __builtin_memset(t.badGen+1,1,sizeof t.badGen-1);
}
void J3DSys::reinitTexture(){
    // PAL uses a 4x4 IA8 fallback. Keep a full tile available for upload.
    alignas(32) static const u8 blank[32]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0x3f,0x80};
    DDImage image={};
    image.data=blank;image.w=image.h=4;image.fmt=GX_TF_IA8;
    image.min=image.mag=GX_LINEAR;image.slot=255;
    for(auto &slot:ddTextures.image)slot=image;
}
void J3DSys::reinitTevStages(){stages(false);}
void J3DSys::reinitIndStages(){
    __builtin_memset(ddTextures.indirect,0,sizeof ddTextures.indirect);
}
void J3DSys::reinitPixelProc(){pixels(false);}
void J3DSys::reinitGX(){
    reinitGenMode();reinitLighting();reinitTransform();reinitTexture();
    reinitTevStages();reinitIndStages();reinitPixelProc();
}
void J3DSys::drawInit(){
    reinitGenMode();
    ddTextures.channels=1;
    reinitTransform();reinitTexture();reinitIndStages();
    channels(true);stages(true);pixels(true);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_POS,GX_POS_XYZ,GX_F32,0);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_NRM,GX_NRM_XYZ,GX_F32,0);
    for(int i=0;i<2;i++)GXSetVtxAttrFmt(GX_VTXFMT0,GXAttr(GX_VA_CLR0+i),GX_CLR_RGBA,GX_RGBA8,0);
    for(int i=0;i<8;i++)GXSetVtxAttrFmt(GX_VTXFMT0,GXAttr(GX_VA_TEX0+i),GX_TEX_ST,GX_S16,7);
    setTexCacheRegion(GX_TEXCACHE_32K);
}
