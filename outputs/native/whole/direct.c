#include <dolphin/mtx.h>
#include <dolphin/gx.h>
#include "direct.h"

#include "raster.h"
static DDState state={.lineWidth=6,.pointSize=6,.colorWrite=1,.alphaWrite=1,.alphaTest=0x700};
void GXSetLineWidth(u8 width,GXTexOffset offset){state.lineWidth=width;state.lineOffset=offset;}
void GXSetPointSize(u8 size,GXTexOffset offset){state.pointSize=size;state.pointOffset=offset;}
void GXEnableTexOffsets(GXTexCoordID coord,GXBool line,GXBool point){
    if((unsigned)coord>=8)return;
    unsigned bit=1u<<coord;
    state.lineTex=(state.lineTex&~bit)|(line?bit:0);
    state.pointTex=(state.pointTex&~bit)|(point?bit:0);
}
void GXSetColorUpdate(GXBool enabled){state.colorWrite=enabled;}
void GXSetAlphaUpdate(GXBool enabled){state.alphaWrite=enabled;}
void GXSetDstAlpha(GXBool enable,u8 alpha){state.dstEnabled=enable;state.dstAlpha=alpha;}
void GXSetPixelFmt(GXPixelFmt fmt,GXZFmt16 z){state.pixelFmt=fmt;}
void GXSetAlphaCompare(GXCompare f,u8 a,GXAlphaOp op,GXCompare g,u8 b){
    state.alphaTest=ddAlpha(f,a,op,g,b);
}
static Mtx matrices[10];
static unsigned current, capacity, count, target, mask, filled, format;
const float (*ddSimpleView(void))[3][4]{return &matrices[0];}
static DDVertex *vertices;
static DDSink consume;
const DDState *ddCurrentState(void){return consume&&!target?&state:NULL;}
static u8 desc[GX_VA_MAX_ATTR];
static struct { float scale; u8 count,type; } vat[8][GX_VA_MAX_ATTR];
unsigned ddRejected;
static void reject(void){++ddRejected;target=0;}
void ddBind(DDSink sink, DDVertex *buffer,unsigned size){
    if(target)reject();
    consume=sink;vertices=buffer;capacity=size;
}
void GXSetVtxDesc(GXAttr a,GXAttrType t){if((unsigned)a<GX_VA_MAX_ATTR)desc[a]=t;}
void GXSetVtxDescv(GXVtxDescList *list){
    for(;list->attr!=GX_VA_NULL;list++)GXSetVtxDesc(list->attr,list->type);
}
void GXClearVtxDesc(void){__builtin_memset(desc,0,sizeof desc);}
void GXSetVtxAttrFmt(GXVtxFmt f,GXAttr a,GXCompCnt n,GXCompType t,u8 frac){
    if((unsigned)f>=8||(unsigned)a>=GX_VA_MAX_ATTR)return;
    vat[f][a].count=n;vat[f][a].type=t;
    vat[f][a].scale=t==GX_F32?1.f:1.f/(1u<<(frac&31));
}
void GXSetBlendMode(GXBlendMode b,GXBlendFactor s,GXBlendFactor d,GXLogicOp op){
    state.blend[0]=b;state.blend[1]=s;state.blend[2]=d;state.blend[3]=op;
}
void GXSetZCompLoc(GXBool before){state.earlyZ=before;}
void GXSetZMode(GXBool e,GXCompare f,GXBool w){state.depth[0]=e;state.depth[1]=f;state.depth[2]=w;}
void GXSetCullMode(GXCullMode mode){state.cull=mode;}
void GXSetCurrentMtx(u32 id){if(id%3==0&&id<30)current=id/3;else reject();}
void GXLoadPosMtxImm(Mtx m,u32 id){
    if(id%3==0&&id<30)__builtin_memcpy(matrices[id/3],m,sizeof(Mtx));
    else reject();
}
void GXSetProjection(Mtx44 m,GXProjectionType type){
    __builtin_memcpy(state.projection,m,sizeof(Mtx44));state.projectionType=type;
}
void GXSetViewport(float x,float y,float w,float h,float n,float f){
    state.viewportSet=1;
    float v[]={x,y,w,h,n,f};__builtin_memcpy(state.viewport,v,sizeof v);
}
void GXSetScissor(u32 x,u32 y,u32 w,u32 h){
    state.clipped=1;
    u32 v[]={x,y,w,h};__builtin_memcpy(state.scissor,v,sizeof v);
}
void GXGetScissor(u32 *x,u32 *y,u32 *w,u32 *h){
    *x=state.scissor[0];*y=state.scissor[1];*w=state.scissor[2];*h=state.scissor[3];
}
// GXDraw helpers supply complete floating-point vertices directly. Keep
// the caller's vertex descriptors and fractional VAT settings intact.
void ddPrimitive(unsigned primitive,unsigned n,DDPrimitiveWriter write,const void *context){
    if(target)reject();
    if(!n||!consume||!vertices||n>capacity){reject();return;}
    state.primitive=primitive;
    __builtin_memcpy(state.pos,matrices[current],sizeof(Mtx));
    write(vertices,n,desc[GX_VA_TEX0]!=GX_NONE,context);
    consume(&state,vertices,n);
}
void GXBegin(GXPrimitive p,GXVtxFmt f,u16 n){
    if(target)reject();
    if(!n)return;
    if(!consume||!vertices||n>capacity||(unsigned)f>=8||desc[GX_VA_POS]!=GX_DIRECT){reject();return;}
    mask=0;
    for(unsigned a=0;a<GX_VA_MAX_ATTR;a++)if(desc[a]){
        if(desc[a]!=GX_DIRECT||(a!=GX_VA_POS&&a!=GX_VA_CLR0&&a!=GX_VA_TEX0&&a!=GX_VA_NRM)){reject();return;}
        mask|=1u<<a;
    }
    format=f;count=filled=0;target=n;state.primitive=p;
    __builtin_memcpy(state.pos,matrices[current],sizeof(Mtx));
}
static float scale(unsigned a){float s=vat[format][a].scale;return s?s:1.f;}
static void finish(unsigned attr){
    unsigned bit=1u<<attr;
    if(!(mask&bit)||(filled&bit)){reject();return;}
    filled|=bit;
    if(filled!=mask)return;
    filled=0;
    if(++count==target){
        target=0;
        consume(&state,vertices,count);
    }
}
void ddPosition(float x,float y,float z){
    if(!target)return;
    if(filled){reject();return;}
    float k=scale(GX_VA_POS);
    vertices[count]=(DDVertex){{x*k,y*k,z*k},{255,255,255,255},{0,0},{0,0,1}};
    finish(GX_VA_POS);
}
void ddColor(u32 c){
    if(!target)return;
    u8 *d=vertices[count].rgba;d[0]=c>>24;d[1]=c>>16;d[2]=c>>8;d[3]=c;
    finish(GX_VA_CLR0);
}
void ddTex(float s,float t){
    if(!target)return;
    float k=scale(GX_VA_TEX0);
    vertices[count].uv[0]=s*k;vertices[count].uv[1]=t*k;
    finish(GX_VA_TEX0);
}
void ddNormal(float x,float y,float z){
    if(!target)return;
    float *d=vertices[count].normal;d[0]=x;d[1]=y;d[2]=z;
    finish(GX_VA_NRM);
}
void ddEnd(void){if(target)reject();}

#include "material.h"
static unsigned packedColor(const unsigned char *c){
    return c[0]|c[1]<<8|c[2]<<16|(unsigned)c[3]<<24;
}
int ddBindMaterial(const DDMaterials *table,unsigned index){
    return ddBindState(table,index,0);
}
int ddBindState(const DDMaterials *table,unsigned index,const DDMaterialState *saved){
    if(!table||index>=table->count||target)return 0;
    const DDMaterial *shared=table->items+index;
    const DDMaterialState *m=saved?saved:&shared->state;
    for(unsigned i=0;i<8;i++)if(m->tex[i]!=65535&&m->tex[i]>=table->textures)return 0;
    state.cull=m->cull;state.earlyZ=m->earlyZ;
    __builtin_memcpy(state.depth,m->depth,3);
    __builtin_memcpy(state.blend,m->blend,4);
    const u8 *a=m->alpha;
    state.alphaTest=ddAlpha(a[0],a[1],a[2],a[3],a[4]);
    DDTextures *t=&ddTextures;
    __builtin_memcpy(t->swapTable,shared->swapTable,4);
    __builtin_memset(t->swapMode,0,sizeof t->swapMode);
    t->waveMesh=m->wave&&index==table->waveMaterial?table->waveMesh:NULL;
    t->sourceMesh=table->sourceMesh;t->waveShape=m->shape;
    t->copyUV=m->gens>1&&m->gen[1][1]==4;
    t->channels=m->channels;t->gens=m->gens;t->count=m->count;t->indCount=m->indirect;
    for(unsigned i=0;i<8;i++){
        const u8 *g=m->gen[i];
        t->badGen[i]=g[0]!=1||(g[1]!=4+i&&!(i==1&&t->copyUV))||(g[2]!=60&&(i>=2||!m->transformed[i]));
        if(i<2){
            t->texMatrix[i]=g[2];
            t->transformed[i]=m->transformed[i];
            __builtin_memcpy(t->uvCross[i],m->uvCross[i],sizeof t->uvCross[i]);
            __builtin_memcpy(t->uv[i],m->uv[i],sizeof t->uv[i]);
            t->ambient[i]=packedColor(m->ambient[i]);
        }
        if(m->tex[i]==65535){t->image[i].data=NULL;continue;}
        t->image[i]=table->images[m->tex[i]];
        DDPalette pal=table->palettes[m->tex[i]];
        if(pal.data){t->image[i].slot=i;t->lut[i]=pal;t->epoch++;}
    }
    t->envEnabled=m->environment;
    if(t->envEnabled){
        t->badGen[ddEnvUnit(t->envEnabled)]=0;
        __builtin_memcpy(t->envRows,m->envRows,sizeof t->envRows);
    }
    for(unsigned i=0;i<2;i++)t->material[i]=packedColor(m->color[i]);
    for(unsigned i=0;i<4;i++){
        // MAT3 interleaves color and alpha while GX indexes color first.
        const u8 *ctrl=m->control[(i%2)*2+i/2];
        t->lightMask[i]=ctrl[2];t->diffuse[i]=ctrl[3];t->attenuation[i]=ctrl[4];
        t->ambientVertex[i]=ctrl[5]==1;
        t->lit[i]=ctrl[0];t->materialReg[i]=ctrl[1]==0;
        t->konst[i]=packedColor(m->konst[i]);
        unsigned value=0;
        for(unsigned j=0;j<4;j++){
            int x=m->reg[i][j];
            if(j<3)t->negative[(i+1)%4][j]=x<0?(-x>255?255:-x):0;
            value|=(unsigned)(x<0?0:x>255?255:x)<<(8*j);
        }
        t->reg[(i+1)%4]=value;
    }
    for(unsigned i=0;i<m->count;i++){
        DDStage *s=t->tev+i;
        const u8 *v=shared->stage[i];
        t->kColor[i]=shared->ksel[i];t->kAlpha[i]=shared->asel[i];t->indirect[i]=0;
        t->swapMode[i]=shared->swap[i][0]|shared->swap[i][1]<<2;
        s->coord=shared->order[i][0];s->map=shared->order[i][1];
        __builtin_memcpy(s->rgb,v+1,4);__builtin_memcpy(s->alpha,v+10,4);
        s->badRGB=v[5]||v[6]||v[7]||!v[8]||v[9];
        // GX half * texture * 2, and texture + K - half.
        if(!v[5]&&v[8]&&!v[9]){
            if(!v[6]&&v[7]==1&&v[1]==15&&v[2]==13&&v[3]==8&&v[4]==15){
                s->rgb[2]=15;s->rgb[3]=8;s->badRGB=0;
            }
            if(v[6]==2&&!v[7]&&v[1]==8&&v[2]==15&&v[3]==15&&v[4]==14)s->badRGB=DD_RGB_SIGNED_ADD;
            if(!v[6]&&(v[7]==1||v[7]==2)&&v[1]==4&&v[2]==2&&v[3]==8&&v[4]==15)
                s->badRGB=v[7]==1?DD_RGB_RAMP_X2:DD_RGB_RAMP_X4;
            if(!v[6]&&v[7]==3&&v[1]==15&&v[2]==10&&v[3]==8&&v[4]==8)
                s->badRGB=DD_RGB_HALF_LIT;
        }
        // An unclamped pass-through of raster alpha or zero is already
        // in [0,255]. Jugem uses RASA on the final reflection stage.
        int bounded=(v[10]==7||v[10]==5)&&v[11]==7&&v[12]==7&&v[13]==7;
        s->badAlpha=v[14]||v[15]||v[16]||(!v[17]&&!bounded)||v[18];
    }
    return 1;
}
