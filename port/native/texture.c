#include <dolphin/gx.h>
#include "texture.h"

DDTextures ddTextures;
_Static_assert(sizeof(DDImage)<=sizeof(GXTexObj),"GX image storage");
_Static_assert(sizeof(DDPalette)<=sizeof(GXTlutObj),"GX palette storage");
static DDImage *image(GXTexObj *o){return (DDImage *)o;}
void GXInitTexObj(GXTexObj *o,const void *data,u16 w,u16 h,u32 fmt,GXTexWrapMode s,GXTexWrapMode t,GXBool mip){
    __builtin_memset(o,0,sizeof *o);
    *image(o)=(DDImage){.data=data,.w=w,.h=h,.fmt=fmt,.s=s,.t=t,.mip=mip,
        .min=mip?GX_LIN_MIP_LIN:GX_LINEAR,.mag=GX_LINEAR,.slot=255};
}
void GXInitTexObjCI(GXTexObj *o,const void *data,u16 w,u16 h,GXCITexFmt fmt,GXTexWrapMode s,GXTexWrapMode t,GXBool mip,u32 slot){
    GXInitTexObj(o,data,w,h,fmt,s,t,mip);
    image(o)->slot=slot<20?slot:255;
}
void GXInitTexObjData(GXTexObj *o,const void *data){image(o)->data=data;}
void GXInitTexObjWrapMode(GXTexObj *o,GXTexWrapMode s,GXTexWrapMode t){image(o)->s=s;image(o)->t=t;}
void GXInitTexObjLOD(GXTexObj *o,GXTexFilter min,GXTexFilter mag,float low,float high,float bias,GXBool clamp,GXBool edge,GXAnisotropy aniso){
    DDImage *i=image(o);
    i->min=min;i->mag=mag;i->low=low;i->high=high;i->bias=bias;
    i->clamp=clamp;i->edge=edge;i->aniso=aniso;
}
void GXLoadTexObj(GXTexObj *o,GXTexMapID id){
    if((unsigned)id<8)ddTextures.image[id]=*image(o);
}
void GXInitTlutObj(GXTlutObj *o,const void *data,GXTlutFmt fmt,u16 count){
    __builtin_memset(o,0,sizeof *o);
    *(DDPalette *)o=(DDPalette){data,count,fmt};
}
void GXLoadTlut(const GXTlutObj *o,u32 slot){
    if(slot<20){ddTextures.lut[slot]=*(const DDPalette *)o;ddTextures.epoch++;}
}
void GXInvalidateTexAll(void){ddTextures.epoch++;}
u32 GXGetTexBufferSize(u16 w,u16 h,u32 format,GXBool mip,u8 lod){
    if(!w||!h||w>1024||h>1024)return 0;
    unsigned fmt=format&15;
    if(format&32){
        if(fmt==7||fmt==8||fmt==9||fmt==10||fmt==12)fmt=1;
        if(fmt==11)fmt=3;
    }
    u32 bytes=0;
    for(unsigned level=0;;level++){
        bytes+=ddImageBytes(fmt,w,h);
        if(!mip||level>=lod||(w==1&&h==1))return bytes;
        if(w>1)w>>=1;
        if(h>1)h>>=1;
    }
}
void GXSetTevSwapMode(GXTevStageID stage,GXTevSwapSel ras,GXTevSwapSel tex){
    if((unsigned)stage<16&&(unsigned)ras<4&&(unsigned)tex<4)
        ddTextures.swapMode[stage]=ras|(tex<<2);
}
void GXSetTevSwapModeTable(GXTevSwapSel table,GXTevColorChan r,GXTevColorChan g,GXTevColorChan b,GXTevColorChan a){
    if((unsigned)table<4&&(unsigned)(r|g|b|a)<4)
        ddTextures.swapTable[table]=(r|(g<<2)|(b<<4)|(a<<6))^0xe4;
}
void GXSetNumTevStages(u8 n){ddTextures.count=n;}
void GXSetTevOrder(GXTevStageID id,GXTexCoordID coord,GXTexMapID map,GXChannelID chan){
    if((unsigned)id>=16)return;
    DDStage *s=&ddTextures.tev[id];
    extern unsigned char ddSelectChannel[16];ddSelectChannel[id]=(unsigned char)chan;s->map=(unsigned)map<8?map:255;s->coord=coord;
}
void GXSetTevColor(GXTevRegID id,GXColor c){
    if((unsigned)id>=4)return;
    extern short ddSelectReg[4][4];short *rr=ddSelectReg[id];rr[0]=c.r;rr[1]=c.g;rr[2]=c.b;rr[3]=c.a;__builtin_memset(ddTextures.negative[id],0,sizeof ddTextures.negative[id]);
    ddTextures.reg[id]=c.r|(unsigned)c.g<<8|(unsigned)c.b<<16|(unsigned)c.a<<24;
}
#define INPUT(name,type,field) \
void name(GXTevStageID id,type a,type b,type c,type d){ \
    if((unsigned)id>=16)return; \
    unsigned char *p=ddTextures.tev[id].field; \
    p[0]=a;p[1]=b;p[2]=c;p[3]=d; \
}
INPUT(GXSetTevColorIn,GXTevColorArg,rgb)
INPUT(GXSetTevAlphaIn,GXTevAlphaArg,alpha)
#define OP(name,field) \
void name(GXTevStageID id,GXTevOp op,GXTevBias bias,GXTevScale scale,GXBool clamp,GXTevRegID reg){ \
    if((unsigned)id<16)ddTextures.tev[id].field=op||bias||scale||!clamp||reg; \
}
unsigned char ddSelectSub[16],ddSelectChannel[16];short ddSelectReg[4][4];
void GXSetTevColorOp(GXTevStageID id,GXTevOp op,GXTevBias bias,GXTevScale scale,GXBool clamp,GXTevRegID reg){
 if((unsigned)id<16){ddSelectSub[id]=(op==1&&!bias&&!scale&&clamp&&!reg);ddTextures.tev[id].badRGB=op||bias||scale||!clamp||reg;}
}
// Retain the exact unsupported operation rather than folding every reason
// to 1: an unscaled ADD to PREV with clamp OFF can later be proven bounded.
void GXSetTevAlphaOp(GXTevStageID id,GXTevOp op,GXTevBias bias,GXTevScale scale,GXBool clamp,GXTevRegID reg){
 if((unsigned)id<16)ddTextures.tev[id].badAlpha=(op||bias||scale||reg)?1:(clamp?0:6);
}
void GXSetTevOp(GXTevStageID id,GXTevMode mode){
    if((unsigned)id>=16)return;
    DDStage *s=&ddTextures.tev[id];
    ddSelectSub[id]=0;s->badRGB=s->badAlpha=0;
    GXTevColorArg c=id?GX_CC_CPREV:GX_CC_RASC;
    GXTevAlphaArg a=id?GX_CA_APREV:GX_CA_RASA;
    if(mode==GX_MODULATE){
        GXSetTevColorIn(id,GX_CC_ZERO,GX_CC_TEXC,c,GX_CC_ZERO);
        GXSetTevAlphaIn(id,GX_CA_ZERO,GX_CA_TEXA,a,GX_CA_ZERO);
    }else if(mode==GX_REPLACE||mode==GX_PASSCLR){
        GXSetTevColorIn(id,mode==GX_REPLACE?GX_CC_TEXC:c,GX_CC_ZERO,GX_CC_ZERO,GX_CC_ZERO);
        GXSetTevAlphaIn(id,mode==GX_REPLACE?GX_CA_TEXA:a,GX_CA_ZERO,GX_CA_ZERO,GX_CA_ZERO);
    }else s->badRGB=1;
}
void GXSetTevKColor(GXTevKColorID id,GXColor c){
    if((unsigned)id<4)ddTextures.konst[id]=c.r|(unsigned)c.g<<8|(unsigned)c.b<<16|(unsigned)c.a<<24;
}
void GXSetTevKColorSel(GXTevStageID id,GXTevKColorSel sel){
    if((unsigned)id<16)ddTextures.kColor[id]=sel;
}
void GXSetTevKAlphaSel(GXTevStageID id,GXTevKAlphaSel sel){
    if((unsigned)id<16)ddTextures.kAlpha[id]=sel;
}
void GXSetNumIndStages(u8 n){ddTextures.indCount=n;ddTextures.waveMesh=NULL;}
void GXSetTevDirect(GXTevStageID id){
    if((unsigned)id<16)ddTextures.indirect[id]=0;
}
void GXSetNumTexGens(u8 n){ddTextures.gens=n;}
// GX texture matrices are registers. JPA uses both load-before-select
// and select-before-load, including changes between individual particles.
static float texRows[10][2][4];
static unsigned validRows;
static void bindUV(unsigned i,const float m[][4]){
    ddTextures.uvCross[i][0]=m[0][1];ddTextures.uvCross[i][1]=m[1][0];
    ddTextures.transformed[i]=1;
    ddTextures.uv[i][0]=m[0][0];ddTextures.uv[i][1]=m[1][1];
    ddTextures.uv[i][2]=m[0][3];ddTextures.uv[i][3]=m[1][3];
}
void GXSetTexCoordGen2(GXTexCoordID dst,GXTexGenType func,GXTexGenSrc src,u32 mtx,GXBool normalize,u32 post){
    if((unsigned)dst>=8)return;
    int supported=func==GX_TG_MTX2x4&&src==GX_TG_TEX0&&!normalize&&post==GX_PTIDENTITY;
    ddTextures.badGen[dst]=!supported||mtx!=GX_IDENTITY;
    if(dst==2){
        ddTextures.uiMatrix3=0;ddTextures.uiValid3=0;
        if(!supported||mtx<30||mtx>=60||(mtx-30)%3)return;
        unsigned index=(mtx-30)/3;ddTextures.uiMatrix3=mtx;
        if(validRows&(1u<<index)){__builtin_memcpy(ddTextures.uiRows3,texRows[index],32);ddTextures.uiValid3=1;ddTextures.badGen[2]=0;}
        return;
    }
    if(dst>=2)return;
    if(dst==ddEnvUnit(ddTextures.envEnabled))ddTextures.envEnabled=0;
    ddTextures.transformed[dst]=0;
    ddTextures.texMatrix[dst]=mtx;
    if(!supported||mtx<30||mtx>=60||(mtx-30)%3)return;
    unsigned index=(mtx-30)/3;
    // Value 2 identifies a supported generator awaiting its matrix.
    ddTextures.badGen[dst]=2;
    if(validRows&(1u<<index)){
        bindUV(dst,texRows[index]);
        ddTextures.badGen[dst]=0;
    }
}
void GXSetNumChans(u8 n){ddTextures.channels=n;}
void GXSetChanCtrl(GXChannelID chan,GXBool enable,GXColorSrc amb,GXColorSrc mat,u32 lights,GXDiffuseFn diffuse,GXAttnFn attn){
    if((unsigned)chan>GX_COLOR1A1)return;
    unsigned i=chan>=GX_COLOR0A0?chan-GX_COLOR0A0:(unsigned)chan;
    ddTextures.lightMask[i]=lights;ddTextures.diffuse[i]=diffuse;
    ddTextures.ambientVertex[i]=amb==GX_SRC_VTX;ddTextures.attenuation[i]=attn;
    ddTextures.lit[i]=enable;
    ddTextures.materialReg[i]=mat==GX_SRC_REG;
    if(chan>=GX_COLOR0A0){
        ddTextures.lightMask[i+2]=lights;ddTextures.diffuse[i+2]=diffuse;
        ddTextures.ambientVertex[i+2]=amb==GX_SRC_VTX;ddTextures.attenuation[i+2]=attn;
        ddTextures.lit[i+2]=enable;
        ddTextures.materialReg[i+2]=mat==GX_SRC_REG;
    }
}
static void setChannelColor(unsigned *dst,unsigned chan,GXColor color){
    if(chan>GX_COLOR1A1)return;
    unsigned mask=chan<2?0xffffff:chan<4?0xff000000:0xffffffff;
    unsigned value=color.r|color.g<<8|color.b<<16|(unsigned)color.a<<24;
    dst[chan&1]=(dst[chan&1]&~mask)|(value&mask);
}
void GXSetChanMatColor(GXChannelID chan,GXColor color){setChannelColor(ddTextures.material,chan,color);}
void GXSetChanAmbColor(GXChannelID chan,GXColor color){setChannelColor(ddTextures.ambient,chan,color);}

DDLight ddLights[8];
_Static_assert(sizeof(DDLight)<=sizeof(GXLightObj),"light storage");
void GXInitLightPos(GXLightObj *o,float x,float y,float z){
    DDLight *l=(DDLight*)o;
    l->pos[0]=x;l->pos[1]=y;l->pos[2]=z;
}
void GXInitLightAttn(GXLightObj *o,float a,float b,float c,float d,float e,float f){
    DDLight *l=(DDLight*)o;
    l->a[0]=a;l->a[1]=b;l->a[2]=c;l->k[0]=d;l->k[1]=e;l->k[2]=f;
}
void GXInitLightColor(GXLightObj *o,GXColor c){
    ((DDLight*)o)->rgba=c.r|c.g<<8|c.b<<16|(unsigned)c.a<<24;
}
void GXLoadLightObjImm(GXLightObj *o,GXLightID mask){
    for(unsigned i=0;i<8;i++)if(mask&(1u<<i))ddLights[i]=*(DDLight*)o;
}
static unsigned sat(int x){return x<0?0:x>255?255:x;}
void GXSetTevColorS10(GXTevRegID id,GXColorS10 c){
    if((unsigned)id>=4)return;
    short *rr=ddSelectReg[id];rr[0]=c.r;rr[1]=c.g;rr[2]=c.b;rr[3]=c.a;ddTextures.reg[id]=sat(c.r)|sat(c.g)<<8|sat(c.b)<<16|sat(c.a)<<24;
    int *n=ddTextures.negative[id];
    n[0]=sat(-c.r);n[1]=sat(-c.g);n[2]=sat(-c.b);
}
float ddSimpleNormal[3][3]={{1,0,0},{0,1,0},{0,0,1}};
const float (*ddNormals)[3][3];
void ddNormalView(const float (*matrices)[3][3]){ddNormals=matrices;}
void GXLoadNrmMtxImm(float m[3][4],u32 id){
    if(!id)for(int r=0;r<3;r++)__builtin_memcpy(ddSimpleNormal[r],m[r],12);
}

// GX environment matrices here operate on world normals. The PICA
// normal palette includes the camera rotation, so cancel that rotation
// once per material rather than in the vertex program.
// This is a draw-only state, never read by the background animation jobs.
// J132 driver reflection uses the J66 affine normal map on sampler 1.
// Keep the authored MAT3 offsets in W. No per-driver STQ substitution.
void ddEnvironmentView(const float view[3][4]){
    if(!ddWorldEnv(ddTextures.envEnabled))return;
    for(int r=0;r<2;r++){
        float *row=ddTextures.envRows[r];
        const float x=row[0],y=row[1],z=row[2];
        for(int j=0;j<3;j++)row[j]=x*view[j][0]+y*view[j][1]+z*view[j][2];
    }
}
extern unsigned ddBoxRaw6Joint86;
void GXLoadTexMtxImm(float m[][4],u32 id,GXTexMtxType type){
    if(ddBoxRaw6Joint86&&id==ddTextures.texMatrix[0])ddBoxRaw6Joint86=0;
    if(id<30||id>=60||(id-30)%3)return;
    unsigned index=(id-30)/3;
    int affine=!m[0][2]&&!m[1][2];
    if(affine){
        __builtin_memcpy(texRows[index],m,sizeof texRows[index]);
        validRows|=1u<<index;
    }else validRows&=~(1u<<index);
    if(ddTextures.uiMatrix3==id){
        ddTextures.uiValid3=affine;ddTextures.badGen[2]=!affine;
        if(affine)__builtin_memcpy(ddTextures.uiRows3,m,32);
    }
    for(unsigned i=0;i<2;i++){
        if(ddTextures.texMatrix[i]!=id)continue;
        if(ddTextures.envEnabled&&i==ddEnvUnit(ddTextures.envEnabled)){
            // The PICA normal palette already applies model/view for type 7.
            if(ddTextures.envEnabled==DD_ENV_POS_SECOND_PROJ){
                if(type!=GX_MTX3x4){ddTextures.badGen[i]=1;continue;}
                __builtin_memcpy(ddTextures.uv[1],m[2],16);
            }
            if(ddTextures.envEnabled!=DD_ENV_VIEW_SECOND_PROJ)
                __builtin_memcpy(ddTextures.envRows,m,sizeof ddTextures.envRows);
        }else if(ddTextures.badGen[i]!=1){
            ddTextures.badGen[i]=affine?0:2;
            if(affine)bindUV(i,m);
        }
    }
}

DDIndirect ddIndirect;
// DD_STUDIO300. The previous scene's mesh pointers and indirect state
// are not valid GX inputs for a new 2D scene. Retire those registers
// once per race teardown, never while submitting a material.
void ddResetMenuGX300(void){
    unsigned next=ddTextures.epoch+1;
    __builtin_memset(&ddTextures,0,sizeof ddTextures);
    ddTextures.epoch=next;
    __builtin_memset(&ddIndirect,0,sizeof ddIndirect);
    __builtin_memset(ddSelectSub,0,sizeof ddSelectSub);
    __builtin_memset(ddSelectChannel,0,sizeof ddSelectChannel);
    __builtin_memset(ddSelectReg,0,sizeof ddSelectReg);
    validRows=0;
    ddNormals=NULL;
}
void GXSetIndTexOrder(GXIndTexStageID id,GXTexCoordID coord,GXTexMapID map){
    if((unsigned)id>=4)return;
    ddIndirect.coord[id]=(unsigned)coord<8?coord:255;
    ddIndirect.map[id]=(unsigned)map<8?map:255;
}
void GXSetIndTexCoordScale(GXIndTexStageID id,GXIndTexScale s,GXIndTexScale t){
    if((unsigned)id>=4)return;
    ddIndirect.scaleS[id]=(unsigned)s<=GX_ITS_256?s:255;
    ddIndirect.scaleT[id]=(unsigned)t<=GX_ITS_256?t:255;
}
void GXSetIndTexMtx(GXIndTexMtxID sel,const f32 m[2][3],s8 exponent){
    unsigned id=((unsigned)sel&3)-1;
    if(!m||id>=3||(unsigned)sel>GX_ITM_T2)return;
    __builtin_memcpy(ddIndirect.matrix[id],m,sizeof ddIndirect.matrix[id]);
    ddIndirect.exponent[id]=exponent;
}
void GXSetTevIndirect(GXTevStageID stage,GXIndTexStageID source,GXIndTexFormat format,
    GXIndTexBiasSel bias,GXIndTexMtxID matrix,GXIndTexWrap s,GXIndTexWrap t,
    GXBool add,GXBool lod,GXIndTexAlphaSel alpha){
    if((unsigned)stage>=16)return;
    ddIndirect.op[stage]=(DDIndirectOp){source,format,bias,matrix,s,t,add,lod,alpha};
    ddTextures.indirect[stage]=matrix||s||t||add||alpha;
}
void GXSetTevIndWarp(GXTevStageID stage,GXIndTexStageID source,GXBool sign,GXBool replace,GXIndTexMtxID matrix){
    GXIndTexWrap wrap=replace?GX_ITW_0:GX_ITW_OFF;
    GXSetTevIndirect(stage,source,GX_ITF_8,sign?GX_ITB_STU:GX_ITB_NONE,matrix,
                     wrap,wrap,GX_FALSE,GX_FALSE,GX_ITBA_OFF);
}

static struct {unsigned n,i,w;const struct DDMesh*s,*m;} ddBeforeShadow;
void ddShadowRasterEnter(void){
 ddBeforeShadow.n=ddTextures.indCount;ddBeforeShadow.i=ddTextures.indirect[0];
 ddBeforeShadow.s=ddTextures.sourceMesh;ddBeforeShadow.m=ddTextures.waveMesh;ddBeforeShadow.w=ddTextures.waveShape;
 ddTextures.indCount=0;ddTextures.indirect[0]=0;ddTextures.sourceMesh=NULL;ddTextures.waveMesh=NULL;ddTextures.waveShape=0;
}
void ddShadowRasterLeave(void){
 ddTextures.indCount=ddBeforeShadow.n;ddTextures.indirect[0]=ddBeforeShadow.i;ddTextures.sourceMesh=ddBeforeShadow.s;
 ddTextures.waveMesh=ddBeforeShadow.m;ddTextures.waveShape=ddBeforeShadow.w;
}

// One immutable 32x32 GX IA8 mask. Tiled 4x4, alpha first.
// Store the same value in both channels so the RGB lanes are harmless.
void ddBoxTexture264(int start){
    static DDTextures backup;
    static unsigned char sub,channel;
    static unsigned char mask[2048] __attribute__((aligned(32)));
    static GXTexObj tex;
    static int ready;
    if(!start){ddTextures=backup;ddSelectSub[0]=sub;ddSelectChannel[0]=channel;return;}
    if(!ready){
        for(int y=0;y<32;y++)for(int x=0;x<32;x++){
            float a=(x-15.5f)/15.f,b=(y-15.5f)/15.f;
            float t=(1.f-a*a-b*b)*2.5f;
            t=t<0?0:t>1?1:t;
            int i=2*((y/4*8+x/4)*16+(y%4)*4+x%4);
            mask[i]=mask[i+1]=(unsigned char)(255.f*t*t*(3.f-2.f*t)+.5f);
        }
        GXInitTexObj(&tex,mask,32,32,GX_TF_IA8,GX_CLAMP,GX_CLAMP,GX_FALSE);
        ready=1;
    }
    backup=ddTextures;sub=ddSelectSub[0];channel=ddSelectChannel[0];
    __builtin_memset(&ddTextures,0,sizeof ddTextures);
    ddTextures.epoch=backup.epoch;
    GXLoadTexObj(&tex,GX_TEXMAP0);
}
