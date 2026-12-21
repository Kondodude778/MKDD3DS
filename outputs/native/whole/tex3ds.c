#include <citro3d.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "texture.h"
#include "mkdd_texture_tiles.h"
#include "decoder.inc"

unsigned ddImageBytes(unsigned fmt,unsigned w,unsigned h){return mkdd_gx_texture_size(fmt,w,h);}
static unsigned extent(unsigned n){unsigned e=8;while(e<n)e*=2;return e;}
// Pad the last row and column for bilinear sampling. Upload reverses Y once.
// PICA addresses physical texture rows from the bottom, so GX T=0
// already samples the last physical row, also for padded pages.
static int upload(unsigned char *dst,const DDImage *im,const DDPalette *pal,unsigned layout){
    unsigned w=im->w,h=im->h,f=im->fmt;
    if(!w||!h||w>1024||h>1024||!dst||!im->data)return 0;
    unsigned size=ddImageBytes(f,w,h);
    if(!size)return 0;
    if(layout==0xe4&&dd_tile_bytes(f,w,h,size)){dd_pack_tiles(dst,im->data,w,h,f);return 1;}
    unsigned W=extent(w),H=extent(h);
    unsigned char *rgba=malloc(4*w*h);
    if(!rgba)return 0;
    int ok=texture_decode(f,w,h,im->data,size,rgba,4*w*h,pal->data,pal->fmt,pal->count);
    if(ok)for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
        unsigned v=H-1-y;
        unsigned index=(v/8*W+x/8*8)*8+(x&1)+2*(v&1)+2*(x&2)+4*(v&2)+4*(x&4)+8*(v&4);
        const unsigned char *p=rgba+4*((y<h?y:h-1)*w+(x<w?x:w-1));
        unsigned char *q=dst+4*index;
        q[0]=p[layout>>6];q[1]=p[layout>>4&3];q[2]=p[layout>>2&3];q[3]=p[layout&3];
    }
    free(rgba);
    return ok;
}
int ddUploadPixels(unsigned char *dst,const DDImage *im,const DDPalette *pal){
    return upload(dst,im,pal,0xe4);
}
typedef struct {
    unsigned layout;
    DDImage im;
    DDPalette pal;
    C3D_Tex tex;
    unsigned char *copy;
    unsigned frame,epoch,bytes;
} Entry;
// The race and all eight result lines share the same GPU submission.
// Keep in-flight textures pinned even when the overlay adds many small icons.
// Many tiny HUD images can exhaust descriptors independently of bytes.
// Keep the normal cache budget, allowing pinned draws to borrow headroom
// only when no completed page remains available for eviction.
enum { TextureSlots=640, CacheBytes=12*1024*1024, FrameBytes=16*1024*1024 };
static Entry pool[TextureSlots];
static unsigned highWater;
// Citro3D 1.7.1 inspects the type before binding unit 1, even for NULL.
static C3D_Tex idle;
static unsigned frame,used;
unsigned ddTextureHits,ddTextureUploads,ddTexturePressure,ddTextureStarved;
void ddTextureBegin(void){frame++;}
static void release(Entry *e){
    if(!e->copy)return;
    C3D_TexDelete(&e->tex);
    free(e->copy);
    used-=e->bytes;
    memset(e,0,sizeof *e);
}
void ddTextureExit(void){
    for(unsigned i=0;i<highWater;i++)release(&pool[i]);
    highWater=0;
    if(idle.data){C3D_TexDelete(&idle);idle=(C3D_Tex){0};}
}
static Entry *oldest(void){
    Entry *old=NULL;
    for(unsigned i=0;i<highWater;i++){
        Entry *e=pool+i;
        if(!e->copy||e->frame==frame)continue;
        if(!old||frame-e->frame>frame-old->frame)old=e;
    }
    return old;
}
// Mesh and audio buffers share the linear heap. A texture allocation
// can fail below the cache byte cap. Reclaim only completed frames.
static int initPage(C3D_Tex *tex,unsigned w,unsigned h,GPU_TEXCOLOR type){
    while(!C3D_TexInit(tex,w,h,type)){
        *tex=(C3D_Tex){0};
        Entry *victim=oldest();
        if(!victim){ddTextureStarved++;return 0;}
        release(victim);
        ddTexturePressure++;
    }
    return 1;
}
static Entry *lookup(const DDImage *im,unsigned layout){
    unsigned w=im->w,h=im->h,f=im->fmt;
    if(!im->data||!w||!h||w>1024||h>1024||im->s>2||im->t>2)return NULL;
    unsigned W=extent(w),H=extent(h),size=ddImageBytes(f,w,h);
    if(!size||(W!=w&&im->s)||(H!=h&&im->t))return NULL;
    DDPalette pal={0};
    if(f>=8&&f<=10){
        if(im->slot>=20)return NULL;
        pal=ddTextures.lut[im->slot];
        if(!pal.data||pal.fmt>2||!pal.count||pal.count>16384)return NULL;
    }
    unsigned lut=pal.count*2;
    Entry *slot=NULL;
    for(unsigned i=0;i<highWater;i++){
        Entry *e=pool+i;
        if(!e->copy){if(!slot)slot=e;continue;}
        if(e->layout!=layout||e->im.data!=im->data||e->im.w!=w||e->im.h!=h||e->im.fmt!=f||
           e->im.s!=im->s||e->im.t!=im->t||e->im.min!=im->min||e->im.mag!=im->mag||
           e->pal.fmt!=pal.fmt||e->pal.count!=pal.count||e->pal.data!=pal.data)continue;
        int refresh=e->frame!=frame||e->epoch!=ddTextures.epoch;
        if((e->im.assetId!=im->assetId||(!im->assetId&&refresh))&&memcmp(e->copy,im->data,size))continue;
        if(lut&&refresh&&memcmp(e->copy+size,pal.data,lut))continue;
        e->im.assetId=im->assetId;
        e->frame=frame;e->epoch=ddTextures.epoch;ddTextureHits++;
        return e;
    }
    unsigned bpp=layout==0xe4?dd_tile_bytes(f,w,h,size):0;
    GPU_TEXCOLOR type=!bpp||bpp==4?GPU_RGBA8:f==4?GPU_RGB565:bpp==1?GPU_LA4:GPU_LA8;
    unsigned bytes=size+lut+W*H*(bpp?bpp:4);
    if(!slot&&highWater<TextureSlots)slot=pool+highWater++;
    while(!slot||used+bytes>CacheBytes){
        Entry *e=oldest();
        if(!e&&slot&&used+bytes<=FrameBytes)break;
        if(!e)return NULL;
        release(e);slot=e;
    }
    unsigned char *copy=malloc(size+lut);
    if(!copy)return NULL;
    if(!initPage(&slot->tex,W,H,type)){free(copy);return NULL;}
    slot->copy=copy;slot->bytes=bytes;used+=bytes;
    memcpy(copy,im->data,size);
    if(lut)memcpy(copy+size,pal.data,lut);
    slot->layout=layout;
    if(!upload(slot->tex.data,im,&pal,layout)){release(slot);return NULL;}
    static const GPU_TEXTURE_WRAP_PARAM wrap[]={GPU_CLAMP_TO_EDGE,GPU_REPEAT,GPU_MIRRORED_REPEAT};
    C3D_TexSetWrap(&slot->tex,wrap[im->s],wrap[im->t]);
    C3D_TexSetFilter(&slot->tex,im->mag?GPU_LINEAR:GPU_NEAREST,im->min&1?GPU_LINEAR:GPU_NEAREST);
    C3D_TexFlush(&slot->tex);
    slot->frame=frame;slot->epoch=ddTextures.epoch;slot->im=*im;slot->pal=pal;
    ddTextureUploads++;
    return slot;
}
// GX ADD = D + mix(A,B,C). PICA interpolates src0*C + src1*(1-C).
// RGB and alpha share a constant word but may select its halves independently.
static unsigned swap(const DDStage *s,int tex){
    unsigned mode=ddTextures.swapMode[s-ddTextures.tev];
    return ddTextures.swapTable[tex?mode>>2:mode&3]^0xe4;
}
// PICA operands can replicate a component or consume RGB directly. More
// complex RGB permutations use a cached alternate upload per texture unit.
static int operand(unsigned table,unsigned layout,int alpha,int scalar){
    if(!scalar&&(table&63)==(layout&63))return 0;
    unsigned want=scalar?table>>6:table&3;
    if(!scalar&&(table&63)!=want*21)return -1;
    static const int ops[2][4]={
        {GPU_TEVOP_RGB_SRC_R,GPU_TEVOP_RGB_SRC_G,GPU_TEVOP_RGB_SRC_B,GPU_TEVOP_RGB_SRC_ALPHA},
        {GPU_TEVOP_A_SRC_R,GPU_TEVOP_A_SRC_G,GPU_TEVOP_A_SRC_B,GPU_TEVOP_A_SRC_ALPHA}
    };
    for(int i=0;i<4;i++)if((layout>>(2*i)&3)==want)return ops[alpha][i];
    return -1;
}
static int channel(C3D_TexEnv *env,const DDStage *s,int alpha,int map[2],unsigned layout[2],unsigned *constant){
    int op[3]={0};
    const unsigned char *v=alpha?s->alpha:s->rgb;
    static const unsigned char product[4]={15,10,8,15};
    if(!alpha&&s->badRGB==DD_RGB_HALF_LIT)v=product;
    int zero=alpha?7:15,tex=alpha?4:8,ras=alpha?5:10;
    GPU_TEVSRC src[3]={GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR};
    GPU_COMBINEFUNC func=GPU_REPLACE;
    int args[3],n=1;
    if(!alpha&&v[0]==zero&&v[2]==12){
        args[0]=v[1];args[1]=v[3];n=v[3]==zero?1:2;func=n==1?GPU_REPLACE:GPU_ADD;
    }else if(v[2]==zero){
        args[0]=v[0]==zero?v[3]:v[0];
        if(v[0]!=zero&&v[3]!=zero){args[1]=v[3];n=2;func=GPU_ADD;}
    }else if(v[0]==zero){
        args[0]=v[1];args[1]=v[2];args[2]=v[3];
        n=v[3]==zero?2:3;func=n==2?GPU_MODULATE:GPU_MULTIPLY_ADD;
    }else if(v[3]==zero){
        args[0]=v[1];args[1]=v[0];args[2]=v[2];n=3;func=GPU_INTERPOLATE;
    }else return 0;
    unsigned mask=alpha?0xff000000:0xffffff;
    int used=0;
    for(int k=0;k<n;k++){
        int a=args[k];
        unsigned c=0;
        if(a==tex||(!alpha&&a==9)){
            int unit=s->coord;
            if(unit>1||unit>=ddTextures.gens||ddTextures.badGen[unit]||s->map>=8||
               (map[unit]>=0&&map[unit]!=s->map))return 0;
            op[k]=operand(swap(s,1),layout[unit],alpha,alpha||a==9);
            if(op[k]<0)return 0;
            map[unit]=s->map;src[k]=unit?GPU_TEXTURE1:GPU_TEXTURE0;continue;
        }
        if(a==ras||(!alpha&&a==11)){
            unsigned table=swap(s,0);
            int scalar=alpha||a==11;
            int fromReg=-1;
            for(int i=0;i<(scalar?1:3);i++){
                unsigned index=table>>(scalar?6:2*i)&3, component=index==3?2:0;
                if(component==2&&ddTextures.lit[component])return 0;
                int reg=!ddTextures.lit[component]&&ddTextures.materialReg[component];
                if(fromReg>=0&&reg!=fromReg)return 0;
                fromReg=reg;
                unsigned value=ddTextures.material[0]>>(8*index)&255;
                if(scalar)c=value*0x01010101u;
                else c|=value<<(8*i);
            }
            if(!fromReg){
                op[k]=operand(table,0xe4,alpha,scalar);
                if(op[k]<0)return 0;
                src[k]=GPU_PRIMARY_COLOR;continue;
            }
        }else if(!a){src[k]=GPU_PREVIOUS;continue;}
        else if(a==zero)c=0;
        else if(!alpha&&a==12)c=0xffffffff;
        else if(a==(alpha?6:14)){
            unsigned index=s-ddTextures.tev;
            unsigned sel=alpha?ddTextures.kAlpha[index]:ddTextures.kColor[index];
            if(sel<8)c=(sel?256-32*sel:255)*0x01010101u;
            else if(!alpha&&sel>=12&&sel<16)c=ddTextures.konst[sel-12];
            else if(sel>=16&&sel<32)c=((ddTextures.konst[sel&3]>>((sel-16)/4*8))&255)*0x01010101u;
            else return 0;
        }
        else if(!alpha&&a==3)c=(ddTextures.reg[1]>>24)*0x01010101u;
        else if(alpha&&a<=3)c=ddTextures.reg[a];
        else if(!alpha&&a<=6&&!(a&1))c=ddTextures.reg[a/2];
        else return 0;
        if(used&&((*constant^c)&mask))return 0;
        *constant=(*constant&~mask)|(c&mask);used=1;src[k]=GPU_CONSTANT;
    }
    int mode=alpha?C3D_Alpha:C3D_RGB;
    if(alpha)C3D_TexEnvOpAlpha(env,op[0],op[1],op[2]);
    else C3D_TexEnvOpRgb(env,op[0],op[1],op[2]);
    C3D_TexEnvSrc(env,mode,src[0],src[1],src[2]);
    C3D_TexEnvFunc(env,mode,!alpha&&s->badRGB==DD_RGB_SIGNED_ADD?GPU_ADD_SIGNED:func);
    return 1;
}
C3D_TexEnv ddFinalStage;
unsigned ddStagesUsed;
// Only the PICA quad queue enables this. The standard TEV path still
// reads the register for ordinary shapes and immediate draws.
unsigned ddParticleTint;
int ddTextureApply(int scale){
    unsigned count=ddTextures.count;
    if(count>6||(ddTextures.indCount&&!ddTextures.waveMesh))return 0;
    int map[2]={-1,-1};
    unsigned layout[2]={0xe4,0xe4};
    // Choose layouts before emitting operands: another stage sharing this
    // sampler may read its alpha first. Keep native layout for scalar swaps.
    for(unsigned i=0;i<count;i++){
        DDStage *s=&ddTextures.tev[i];
        if(s->coord>1)continue;
        unsigned table=swap(s,1),rgb=table&63;
        if(rgb==0x24||rgb==(rgb&3)*21)continue;
        for(int k=0;k<4;k++)if(s->rgb[k]==8)layout[s->coord]=table;
    }
    C3D_TexEnv env[6];
    for(unsigned i=0;i<6;i++)C3D_TexEnvInit(&env[i]);
    unsigned out=0;
    for(unsigned i=0;i<count;i++){
        if(out==6)return 0;
        DDStage *s=&ddTextures.tev[i];
        unsigned constant=0;
        if(ddTextures.indirect[i]||s->badRGB==DD_RGB_UNSUPPORTED||s->badAlpha)return 0;
        if(ddParticleTint){
            // C0 RGB and TEXA*A0. C0/A0 are constant over each quad,
            // carried in vertex color so changing opacity needn't flush.
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PRIMARY_COLOR,0,0);
            C3D_TexEnvSrc(env+out,C3D_Alpha,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);
            C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_MODULATE);
            map[0]=0;
            out++;
            continue;
        }
        // J2D black/white mapping (Nintendo logo and PAL option panes).
        // Carry the first RGBA endpoint in PREVIOUS, then lerp RGB and
        // alpha independently. The following GX stage still sees the
        // combined result and can modulate it by the pane vertex color.
        // J2DWindow borders interpolate RGB while taking opacity from
        // the texture and pane vertex, independent of both endpoints.
        int paneAlpha=!memcmp(s->alpha,(unsigned char[]){7,4,5,7},4);
        if(!s->badRGB&&!memcmp(s->rgb,(unsigned char[]){2,4,8,15},4)&&
           (paneAlpha||!memcmp(s->alpha,(unsigned char[]){1,2,4,7},4)||
            !memcmp(s->alpha,(unsigned char[]){7,7,7,2},4))){
            unsigned unit=s->coord;
            if(unit>1||unit>=ddTextures.gens||ddTextures.badGen[unit]||s->map>=8||
               (map[unit]>=0&&map[unit]!=s->map)||out+2>6)return 0;
            int rgb=operand(swap(s,1),layout[unit],0,0);
            int alpha=operand(swap(s,1),layout[unit],1,1);
            if(rgb<0||(s->alpha[2]==4&&alpha<0))return 0;
            map[unit]=s->map;
            C3D_TexEnvSrc(env+out,C3D_Both,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env+out++,ddTextures.reg[1]);
            C3D_TexEnvSrc(env+out,C3D_Both,GPU_CONSTANT,GPU_PREVIOUS,unit?GPU_TEXTURE1:GPU_TEXTURE0);
            C3D_TexEnvOpRgb(env+out,0,0,rgb);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
            unsigned endpoint=ddTextures.reg[2];
            if(paneAlpha){
                if(!channel(env+out,s,1,map,layout,&endpoint))return 0;
            }else if(s->alpha[2]==4){
                C3D_TexEnvOpAlpha(env+out,0,0,alpha);
                C3D_TexEnvFunc(env+out,C3D_Alpha,GPU_INTERPOLATE);
            } // Otherwise REPLACE reads the second endpoint's alpha.
            C3D_TexEnvColor(env+out++,endpoint);
            continue;
        }
        // GX particle ramps interpolate two register colors. PICA has
        // one constant per stage, so carry A through PREVIOUS and use B
        // in the interpolation stage. Alpha still uses the original input.
        const unsigned char *v=s->rgb;
        int rampScale=s->badRGB==DD_RGB_RAMP_X2||s->badRGB==DD_RGB_RAMP_X4;
        if((!s->badRGB||rampScale)&&v[2]==8&&((v[0]==4&&v[1]==2&&v[3]==15)||
                                (v[0]==6&&v[1]==4&&v[3]==2))){
            unsigned unit=s->coord;
            if(unit>1||unit>=ddTextures.gens||ddTextures.badGen[unit]||s->map>=8||
               (map[unit]>=0&&map[unit]!=s->map)||out+2>6)return 0;
            int op=operand(swap(s,1),layout[unit],0,0);
            if(op<0)return 0;
            map[unit]=s->map;
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,0,0);
            C3D_TexEnvColor(env+out++,ddTextures.reg[v[0]/2]);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,unit?GPU_TEXTURE1:GPU_TEXTURE0);
            C3D_TexEnvOpRgb(env+out,0,0,op);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
            if(rampScale)C3D_TexEnvScale(env+out,C3D_RGB,
                s->badRGB==DD_RGB_RAMP_X2?GPU_TEVSCALE_2:GPU_TEVSCALE_4);
            constant=ddTextures.reg[v[1]/2];
            if(!channel(env+out,s,1,map,layout,&constant))return 0;
            C3D_TexEnvColor(env+out++,constant);
            if(v[3]==2){
                const int *neg=ddTextures.negative[1];
                unsigned sub=neg[0]|neg[1]<<8|neg[2]<<16;
                if(sub&&(ddTextures.reg[1]&0xffffff))return 0;
                if(sub||(ddTextures.reg[1]&0xffffff)){
                    if(out==6)return 0;
                    C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
                    C3D_TexEnvFunc(env+out,C3D_RGB,sub?GPU_SUBTRACT:GPU_ADD);
                    C3D_TexEnvColor(env+out++,sub?sub:ddTextures.reg[1]);
                }
            }
            continue;
        }
        // A negative S10 D term cannot be represented by the unsigned
        // PICA constant. Apply its negative components after the MAD.
        unsigned neg=0;
        if(s->rgb[3]==2&&s->rgb[0]==15){
            const int *v=ddTextures.negative[1];
            neg=v[0]|v[1]<<8|v[2]<<16;
        }
        if(!channel(env+out,s,0,map,layout,&constant)||!channel(env+out,s,1,map,layout,&constant))return 0;
        C3D_TexEnvColor(env+out++,constant);
        if(s->badRGB==DD_RGB_HALF_LIT){
            // (RAS*TEX + TEX)/2. Interpolate after the product to avoid
            // saturating the sum. Keep the alpha from the product stage.
            if(out==6)return 0;
            unsigned unit=s->coord; // validated by channel above
            int op=operand(swap(s,1),layout[unit],0,0);
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,unit?GPU_TEXTURE1:GPU_TEXTURE0,GPU_CONSTANT);
            C3D_TexEnvOpRgb(env+out,0,op,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_INTERPOLATE);
            C3D_TexEnvColor(env+out++,0x80808080);
        }
        if(neg){
            if(out==6)return 0;
            C3D_TexEnvSrc(env+out,C3D_RGB,GPU_PREVIOUS,GPU_CONSTANT,0);
            C3D_TexEnvFunc(env+out,C3D_RGB,GPU_SUBTRACT);
            C3D_TexEnvColor(env+out++,neg);
        }
    }
    if(!count)C3D_TexEnvSrc(env,C3D_Both,GPU_PRIMARY_COLOR,0,0);
    float cross[4]={0};
    for(int i=1;i>=0;i--){
        if(map[i]<0){
            if(i&&!idle.data){
                if(!initPage(&idle,8,8,GPU_RGBA8))return 0;
                memset(idle.data,255,256);C3D_TexFlush(&idle);
            }
            C3D_TexBind(i,i?&idle:NULL);continue;
        }
        Entry *e=lookup(&ddTextures.image[map[i]],layout[i]);
        if(!e)return 0;
        C3D_TexBind(i,&e->tex);
        float x=(float)e->im.w/e->tex.width,y=(float)e->im.h/e->tex.height;
        const float *uv=ddTextures.uv[i];
        if(ddTextures.transformed[i]){
            cross[i*2]=x*ddTextures.uvCross[i][0];
            cross[i*2+1]=y*ddTextures.uvCross[i][1];
            C3D_FVUnifSet(GPU_VERTEX_SHADER,scale+i,x*uv[0],y*uv[1],x*uv[2],y*uv[3]);
        }else C3D_FVUnifSet(GPU_VERTEX_SHADER,scale+i,x,y,0,0);
    }
    C3D_FVUnifSet(GPU_VERTEX_SHADER,scale+2,cross[0],cross[1],cross[2],cross[3]);
    ddFinalStage=env[5];ddStagesUsed=out;
    for(int i=0;i<6;i++)C3D_SetTexEnv(i,env+i);
    return 1;
}
