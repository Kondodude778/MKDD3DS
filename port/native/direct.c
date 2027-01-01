extern const unsigned char *ddAssets307[61];
#include <dolphin/mtx.h>
#include <dolphin/gx.h>
#include "direct.h"

#include "raster.h"

// PICA encoding of a single GX test, including canonical one-point edges.
// The other side is GX_ALWAYS and GX_AOP_AND. Leave all compound tests to
// the original interval reducer. This handles both immediate and MAT3 state.
static inline unsigned ddSingleAlpha(unsigned f,unsigned a){
    switch(f){
    case 0:return 0;
    case 1:return a?0x100u+a:0;
    case 2:return !a?0x101u:a==255?0x6ffu:0x200u+a;
    case 3:return a==255?0x700u:0x101u+a;
    case 4:return a==255?0:0x601u+a;
    case 5:return !a?0x601u:a==255?0x1ffu:0x500u+a;
    case 6:return a?0x600u+a:0x700u;
    default:return 0x700u;
    }
}
static unsigned ddBoundAlpha(unsigned f,unsigned a,unsigned op,unsigned g,unsigned b){
    // GX_ALWAYS on either side of GX_OR absorbs the other test.
    if(op==1u && (g==7u || f==7u))return 0x700u;
    if(!op && (g==7u || (g==3u && b==255u)))return ddSingleAlpha(f,a);
    if(!op && (f==7u || (f==3u && a==255u)))return ddSingleAlpha(g,b);
    return ddAlpha(f,a,op,g,b);
}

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
    state.alphaTest=ddBoundAlpha(f,a,op,g,b);
}
static Mtx matrices[10];
static unsigned current, capacity, count, target, mask, filled, format;
const float (*ddSimpleView(void))[3][4]{return &matrices[0];}
static DDVertex *vertices;
static DDSink consume;
// ddPackedShadow186 leaves software capture sinks on the expanded writer.
int ddSinkIs186(DDSink sink){return consume==sink&&!target&&vertices;}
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
// The hinge is invisible. Keep the optical axis at the centre of the top LCD.
static Mtx44 lcdOriginal;
static int lcdIntro;
// DD_J310: both LCDs share the same fixed principal point in cinematics.
static int wide310;
void ddWide310(int active){wide310=active;}
extern unsigned ddCourse234 __asm__("_ZN6ResMgr10msCourseIDE");
static int lcdCourse310(const Mtx44 p){
    if(p[3][0]!=0.f||p[3][1]!=0.f||p[3][2]!=-1.f||p[3][3]!=0.f||
       p[2][0]!=0.f||p[2][1]!=0.f)return 0;
    // Standard course depth before and after the J234 top-LCD adjustment.
    return (__builtin_fabsf(p[2][2]+40.f/199960.f)<1.e-8f&&
            __builtin_fabsf(p[2][3]+8000000.f/199960.f)<.0001f)||
           (__builtin_fabsf(p[2][2]+10.f/199990.f)<1.e-8f&&
            __builtin_fabsf(p[2][3]+2000000.f/199990.f)<.0001f);
}
void ddLCDProjection(int mode){
    if(lcdIntro)__builtin_memcpy(state.projection,lcdOriginal,sizeof lcdOriginal);
    lcdIntro=mode==2;
    if(!lcdIntro)return;
    __builtin_memcpy(lcdOriginal,state.projection,sizeof lcdOriginal);
    if(state.projectionType!=0)return;
    float (*m)[4]=state.projection;
    // Same pixel scale as the upper LCD. Its center ray is now at
    // row 168. The lower LCD begins after a virtual hinge of 64 px.
    for(int i=0;i<4;i++){
        m[0][i]*=400.f/320.f;
        m[1][i]+=2.f*(240.f+64.f)/240.f*m[3][i];
    }
    if(lcdCourse310(m)){
        // This target has its own depth buffer. Preserve the far plane
        // but include road closer than the usual 40-unit near clip.
        m[2][2]=-8.f/199992.f;
        m[2][3]=-1600000.f/199992.f;
        // Snow's banks extend above two camera origins. Fixed camera-up
        // clearance for the entire lower pass, independent of shot and pose.
        if(ddCourse234==0x33)m[1][3]-=m[1][1]*44.f;
    }
}
// J234: change only the copied perspective depth row, never the GX
// caller, XY, W, HUD or nonstandard lenses. All passes using this lens
// must share the new mapping, including direct particles and shadows.
__attribute__((noinline)) void ddProject234(Mtx44 p){
    unsigned id=ddCourse234;
    if(id<0x21||id>0x33||id==0x27||id==0x2e||id==0x30)return;
    if(p[3][0]!=0.f||p[3][1]!=0.f||p[3][2]!=-1.f||p[3][3]!=0.f||
       p[2][0]!=0.f||p[2][1]!=0.f||
       !(__builtin_fabsf(p[2][2]+10.f/199990.f)<1.e-9f&&
         __builtin_fabsf(p[2][3]+2000000.f/199990.f)<.00001f))return;
    p[2][2]=-40.f/199960.f;
    p[2][3]=-8000000.f/199960.f;
}
void GXSetProjection(Mtx44 m,GXProjectionType type){
    __builtin_memcpy(state.projection,m,sizeof(Mtx44));state.projectionType=type;
    if(type==0){
        ddProject234(state.projection);
        if(wide310 && lcdCourse310(state.projection))
            state.projection[1][2]+=48.f/120.f;
    }
    if(lcdIntro){lcdIntro=0;ddLCDProjection(2);}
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
#if defined(__arm__) && defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    // GXBegin64. POS is already direct. All other bytes must be zero
    // except bit zero of the optional direct NRM, CLR0 and TEX0 bytes.
    _Static_assert(sizeof desc==26 && GX_VA_POS==9 && GX_VA_NRM==10 &&
        GX_VA_CLR0==11 && GX_VA_TEX0==13 && GX_DIRECT==1, "GX descriptor layout");
    unsigned w[6]; u16 tail;
    __builtin_memcpy(w,desc,24);
    __builtin_memcpy(&tail,desc+24,2);
    if(!(w[0]|w[1]|(w[2]&~0x01010100u)|(w[3]&~0x00000100u)|w[4]|w[5]|tail)){
        mask=(1u<<9)|((w[2]>>6)&(1u<<10))|((w[2]>>13)&(1u<<11))|((w[3]<<5)&(1u<<13));
    }else
#endif
    {
        mask=0;
        for(unsigned a=0;a<GX_VA_MAX_ATTR;a++)if(desc[a]){
            if(desc[a]!=GX_DIRECT||(a!=GX_VA_POS&&a!=GX_VA_CLR0&&a!=GX_VA_TEX0&&a!=GX_VA_NRM)){reject();return;}
            mask|=1u<<a;
        }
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

// JPA emits four or eight complete indexed vertices after GXBegin. Only
// the POS+TEX0 layout has no intervening completion or rejection.
extern int ddLowerUI,ddM1Pass;
extern unsigned ddFire233,ddParticleActive;
// Exact quad coordinates after GXBegin. Exclude orthographic UI, both mirrors,
// cropped/offset views and all non-standard projections. The PICA quarter-turn
// does not change clip inclusion. Keep 12.5% side slack plus 16 world units.
__attribute__((noinline)) int ddCullParticle233(const DDState*s,const DDVertex*v,unsigned n){
    const float (*p)[4]=s->projection,(*m)[4]=s->pos;
    float z=-m[2][3],x=m[0][3]*p[0][0],y=m[1][3]*p[1][1];
    float limit=z*1.125f+16.f;
    // A center inside the slack region is kept without inspecting the corners.
    if(__builtin_fabsf(x)<=limit && __builtin_fabsf(y)<=limit && (!ddFire233 || z<=16000.f))return 0;
    if(!ddParticleActive||ddM1Pass||ddLowerUI||(n!=4&&n!=8)||!s->viewportSet)return 0;
    static const float view[4]={0,0,608,448}, row[4]={0,0,-1,0}, zero[3]={0};
    if(__builtin_memcmp(s->viewport,view,16) || __builtin_memcmp(p[3],row,16) ||
       __builtin_memcmp(p[0]+1,zero,12) || p[1][0]!=0 || p[1][2]!=0 || p[1][3]!=0 ||
       !(__builtin_fabsf(p[0][0])<8.f && __builtin_fabsf(p[1][1])<8.f))return 0;
    // The source xyz is always signed bytes times the POS scale. Bound even
    // the largest possible source quad with an extra 1/128 rounding margin.
    float radius=129.f*__builtin_fabsf(scale(GX_VA_POS))*(__builtin_fabsf(m[2][0])+__builtin_fabsf(m[2][1])+__builtin_fabsf(m[2][2]));
    if(z+radius< -16.f || (ddFire233 && z-radius>16000.f))return 1;
    unsigned mask=(z< -16.f)|((x>limit)<<1)|((-x>limit)<<2)|((y>limit)<<3)|((-y>limit)<<4);
    if(ddFire233 && z>16000.f)mask|=32u;
    for(unsigned i=0;mask && i<n;++i){
        float a=v[i].xyz[0],b=v[i].xyz[1],c=v[i].xyz[2];
        float w=-(a*m[2][0]+b*m[2][1]+c*m[2][2]+m[2][3]);
        float u=(a*m[0][0]+b*m[0][1]+c*m[0][2]+m[0][3])*p[0][0];
        float t=(a*m[1][0]+b*m[1][1]+c*m[1][2]+m[1][3])*p[1][1];
        if(!(__builtin_fabsf(u)<1e6f && __builtin_fabsf(t)<1e6f && __builtin_fabsf(w)<1e6f))return 0;
        float k=w*1.125f+16.f;
        mask&=(w< -16.f)|((u>k)<<1)|((-u>k)<<2)|((t>k)<<3)|((-t>k)<<4)|((w>16000.f)<<5);
    }
    return mask!=0;
}
int ddPackedParticle61(const u8 *dl,const u8 *pos,const u8 *tex,unsigned n){
    if(target!=n||count||filled||mask!=((1u<<GX_VA_POS)|(1u<<GX_VA_TEX0)))return 0;
    const float kp=scale(GX_VA_POS),kt=scale(GX_VA_TEX0);
    DDVertex *const dst=vertices;
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    // J164. The centered unit-UV quad repeats across emitters. Compare values,
    // never addresses. Only read attributes after proving the index pattern.
    unsigned pk164,tk164;
    __builtin_memcpy(&pk164,&kp,4);__builtin_memcpy(&tk164,&kt,4);
    if(n==8 && pk164==0x3f800000 && tk164==0x3f800000 &&
       !(((unsigned)dl|(unsigned)pos|(unsigned)tex)&3)){
        const unsigned *ii=__builtin_assume_aligned(dl,4);
        const unsigned *px=__builtin_assume_aligned(pos,4);
        const unsigned *tx=__builtin_assume_aligned(tex,4);
        if(ii[0]==0x00080080u&&ii[1]==0x02010100u&&ii[2]==0x48030302u&&ii[3]==0x4a014900u&&dl[16]==2&&dl[17]==75&&dl[18]==3){
            if(tx[0]==0x00010000u && tx[1]==0x01000101u){
              const DDVertex *fixed8=0;
              if(px[0]==0x190032e7u && px[1]==0x00190032u && px[2]==0x0000e700u && px[54]==0x00e73200u && px[55]==0x00001932u && px[56]==0xe7000019u){
                static const DDVertex q[8] __attribute__((aligned(8)))={{{-25,50,0},{255,255,255,255},{0,0},{0,0,1}},{{25,50,0},{255,255,255,255},{1,0},{0,0,1}},{{25,0,0},{255,255,255,255},{1,1},{0,0,1}},{{-25,0,0},{255,255,255,255},{0,1},{0,0,1}},{{0,50,-25},{255,255,255,255},{0,0},{0,0,1}},{{0,50,25},{255,255,255,255},{1,0},{0,0,1}},{{0,0,25},{255,255,255,255},{1,1},{0,0,1}},{{0,0,-25},{255,255,255,255},{0,1},{0,0,1}}};fixed8=q;
              }
              else if(px[0]==0x190019e7u && px[1]==0xe7190019u && px[2]==0x00e7e700u && px[54]==0x00e71900u && px[55]==0xe7001919u && px[56]==0xe7e70019u){
                static const DDVertex q[8] __attribute__((aligned(8)))={{{-25,25,0},{255,255,255,255},{0,0},{0,0,1}},{{25,25,0},{255,255,255,255},{1,0},{0,0,1}},{{25,-25,0},{255,255,255,255},{1,1},{0,0,1}},{{-25,-25,0},{255,255,255,255},{0,1},{0,0,1}},{{0,25,-25},{255,255,255,255},{0,0},{0,0,1}},{{0,25,25},{255,255,255,255},{1,0},{0,0,1}},{{0,-25,25},{255,255,255,255},{1,1},{0,0,1}},{{0,-25,-25},{255,255,255,255},{0,1},{0,0,1}}};fixed8=q;
              }
              if(fixed8 && (((unsigned long)dst+288u<=(unsigned long)dl)||((unsigned long)dl+19u<=(unsigned long)dst)) &&
                 (((unsigned long)dst+288u<=(unsigned long)pos)||((unsigned long)pos+228u<=(unsigned long)dst)) &&
                 (((unsigned long)dst+288u<=(unsigned long)tex)||((unsigned long)tex+8u<=(unsigned long)dst))){
                DDVertex*out8=dst;
                __asm__ volatile(".rept 4\n\tvldmia %0!,{s0-s15}\n\tvstmia %1!,{s0-s15}\n\t.endr\n\tvldmia %0,{s0-s7}\n\tvstmia %1,{s0-s7}"
                :"+&r"(fixed8),"+&r"(out8)::"s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s13","s14","s15","memory");goto complete164;}
            }
        }
    }
    if(n==4 && pk164==0x3f800000 && tk164==0x3f800000 &&
       !(((unsigned)dl|(unsigned)pos|(unsigned)tex)&3)){
        const unsigned *ix=__builtin_assume_aligned(dl,4);
        const unsigned *px=__builtin_assume_aligned(pos,4);
        const unsigned *tx=__builtin_assume_aligned(tex,4);
        if(ix[0]==0x00040080 && ix[1]==0x02010100 &&
           dl[8]==2 && dl[9]==3 && dl[10]==3 &&
           px[0]==0x190019e7 && px[1]==0xe7190019 && px[2]==0x00e7e700 &&
           tx[0]==0x00010000 && tx[1]==0x01000101){
            static const DDVertex quad164[4] __attribute__((aligned(8)))={
                {{-25, 25,0},{255,255,255,255},{0,0},{0,0,1}},
                {{ 25, 25,0},{255,255,255,255},{1,0},{0,0,1}},
                {{ 25,-25,0},{255,255,255,255},{1,1},{0,0,1}},
                {{-25,-25,0},{255,255,255,255},{0,1},{0,0,1}}
            };
            _Static_assert(sizeof(quad164)==144,"JPA quad size");
            const DDVertex *src164=quad164;
            DDVertex *out164=dst;
            __asm__ volatile(
                "vldmia %0!,{s0-s15}\n"
                "vstmia %1!,{s0-s15}\n"
                "vldmia %0!,{s0-s15}\n"
                "vstmia %1!,{s0-s15}\n"
                "vldmia %0,{s0-s3}\n"
                "vstmia %1,{s0-s3}\n"
                :"+&r"(src164),"+&r"(out164)::
                "s0","s1","s2","s3","s4","s5","s6","s7",
                "s8","s9","s10","s11","s12","s13","s14","s15","memory");
            goto complete164;
        }
    }
#endif
    for(unsigned i=0;i<n;i++){
        const s8 *p=(const s8*)pos+3u*dl[3+2*i];
        const u8 *q=tex+2u*dl[4+2*i];
        dst[i]=(DDVertex){{p[0]*kp,p[1]*kp,p[2]*kp},{255,255,255,255},
                         {q[0]*kt,q[1]*kt},{0,0,1}};
    }
#if defined(__arm__) && defined(__ARM_ARCH_6K__) && defined(__VFP_FP__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
complete164:
#endif
    count=n;target=0;
    if(ddCullParticle233(&state,dst,n)){extern unsigned ddBlend233[2][5];++ddBlend233[0][3];return 1;}
    consume(&state,dst,n);
    return 1;
}


#include "material.h"
DDFog ddFogCurrent;
unsigned ddBoxRaw6Joint86;
static unsigned packedColor(const unsigned char *c){
    return c[0]|c[1]<<8|c[2]<<16|(unsigned)c[3]<<24;
}
extern const struct DDMesh *ddShellOwner;
extern unsigned ddShellShape,ddShellReady,ddShellClamp;
// Only the four authenticated MAT3 programs enter this cold validator.
static __attribute__((noinline)) void ddCheckShell(const DDMaterials *table,const DDMaterial *shared,const DDMaterialState *m){
#if defined(__arm__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    if(m->cull!=2||m->count!=2||m->gens!=2||m->environment!=DD_ENV_WORLD_SECOND)return;
    unsigned w[10],gen[2],order[2];
    __builtin_memcpy(w,shared->stage,sizeof w);
    __builtin_memcpy(gen,m->gen,sizeof gen);
    __builtin_memcpy(order,shared->order,sizeof order);
    // Omit only the two reserved bytes in each 20-byte stage. The
    // two variable clamps of stage 0 must still each be exactly 0 or 1.
    if((gen[0]&0xffffffu)==0x3c0401u && (gen[1]&0xffffffu)==0x210100u &&
       (w[0]>>8)==0x080a0fu && w[1]==2 && (w[2]&~1u)==0x07070000u &&
       w[3]==0x0707u && !(w[4]&0x00fffeffu) &&
       (w[5]>>8)==0x08030fu && !w[6] && w[7]==0x07070001u &&
       w[8]==0x0707u && (w[9]&0xffffffu)==0x100u &&
       (order[0]&0xffffffu)==0x040000u && (order[1]&0xffffffu)==0xff0101u){
        ddShellClamp=shared->stage[0][8];ddShellOwner=table->sourceMesh;ddShellShape=m->shape;
    }
#else
    if(m->cull==2&&m->count==2&&m->gens==2&&m->environment==DD_ENV_WORLD_SECOND&&
       !__builtin_memcmp(m->gen[0],(unsigned char[]){1,4,60},3)&&!__builtin_memcmp(m->gen[1],(unsigned char[]){0,1,33},3)&&
       !__builtin_memcmp(shared->stage[0]+1,(unsigned char[]){15,10,8,2,0,0,0},7)&&shared->stage[0][8]<=1&&!shared->stage[0][9]&&
       !__builtin_memcmp(shared->stage[0]+10,(unsigned char[]){7,7,7,7,0,0,0},7)&&shared->stage[0][17]<=1&&!shared->stage[0][18]&&
       !__builtin_memcmp(shared->stage[1]+1,(unsigned char[]){15,3,8,0,0,0,0,1,0},9)&&
       !__builtin_memcmp(shared->stage[1]+10,(unsigned char[]){7,7,7,7,0,0,0,1,0},9)&&
       !__builtin_memcmp(shared->order[0],(unsigned char[]){0,0,4},3)&&!__builtin_memcmp(shared->order[1],(unsigned char[]){1,1,255},3)){
        ddShellClamp=shared->stage[0][8];ddShellOwner=table->sourceMesh;ddShellShape=m->shape;
    }
#endif
}
// Only two independent BTK transforms of UV0 and two intensity maps.
static __attribute__((noinline)) void ddCheckPlume64(const DDMaterial *shared,const DDMaterialState *m,DDTextures *t){
    if(m->indirect||m->environment||t->badGen[0]||t->badGen[1]||
       !m->transformed[0]||!m->transformed[1]||m->tex[0]==65535||m->tex[1]==65535||
       t->tev[0].coord||t->tev[0].map||t->tev[1].coord!=1||t->tev[1].map!=1||
       t->swapMode[0]||t->swapMode[1]||t->swapTable[0])return;
    // Desert tornado: clamped ADD to PREV, with x2 on both final channels.
    if(t->image[0].fmt==0&&t->image[0].w==256&&t->image[0].h==256&&
       t->image[0].data&&m->tex[0]==m->tex[1]&&!t->indirect[0]&&!t->indirect[1]&&
       !__builtin_memcmp(shared->stage[0]+1,(u8[]){4,2,8,15,0,0,0,1,0,7,1,4,7,0,0,0,1,0},18)&&
       !__builtin_memcmp(shared->stage[1]+5,(u8[]){0,0,1,1,0,7,0,4,7,0,0,1,1,0},14)&&
       !__builtin_memcmp(shared->order,(u8[]){0,0,4,255,1,1,4,255},8)){
        for(unsigned j=0;j<2;j++)for(unsigned k=0;k<4;k++)
            if((unsigned)m->reg[j][k]>255)return;
        const u8 *rgb=shared->stage[1]+1;
        if(!__builtin_memcmp(rgb,(u8[]){4,2,0,15},4))t->tev[0].badRGB=124;
        if(!__builtin_memcmp(rgb,(u8[]){0,15,15,15},4))t->tev[0].badRGB=125;
        if(!__builtin_memcmp(rgb,(u8[]){4,10,0,15},4)&&t->lit[0]&&t->channels)t->tev[0].badRGB=126;
        return;
    }
    for(unsigned j=0;j<2;j++){
        if(t->image[j].w!=64||t->image[j].h!=64||t->image[j].fmt>1)return;
        for(unsigned k=0;k<4;k++)if((unsigned)m->reg[j][k]>255)return;
    }
    static const u8 programs[][36]={
        {15,15,15,15,0,0,0,1,0,7,1,4,7,0,0,0,1,0,14,4,8,15,0,0,0,1,0,7,2,4,0,1,0,1,1,0},
        {15,15,15,15,0,0,0,1,0,7,1,4,7,0,0,0,1,0,2,4,8,15,0,0,0,1,0,7,2,4,0,1,0,1,1,0},
        {4,15,15,15,0,0,0,1,0,7,1,4,7,0,0,0,1,0,12,4,8,0,0,0,0,1,0,7,2,4,0,1,0,1,1,0},
        {15,15,15,15,0,0,0,1,0,7,1,4,7,0,0,0,1,0,2,15,15,15,0,0,0,1,0,7,2,4,0,1,0,1,1,0},
        {15,15,15,15,0,0,0,1,0,7,1,4,7,0,0,1,1,0,4,15,15,15,0,0,3,1,0,7,2,4,0,1,0,0,1,0},
        {15,15,15,15,0,0,0,1,0,7,1,4,7,0,0,1,1,0,2,15,15,15,0,0,0,1,0,7,2,4,0,1,0,0,1,0},
        {15,2,8,15,0,0,0,1,0,7,1,4,7,0,2,0,1,0,15,15,15,0,0,0,0,0,0,7,1,4,0,0,0,1,1,0},
        {4,2,8,15,0,0,0,1,0,7,1,4,7,0,2,0,1,0,15,15,15,0,0,0,0,0,0,7,1,4,0,0,0,1,1,0}
    };
    for(unsigned j=0;j<sizeof(programs)/36;j++){
        if(__builtin_memcmp(shared->stage[0]+1,programs[j],18)||
           __builtin_memcmp(shared->stage[1]+1,programs[j]+18,18))continue;
        unsigned tag=DD_PLUME_FOAM+j;
        unsigned fmt=tag<DD_PLUME_RING;
        if(t->image[0].fmt!=fmt||t->image[1].fmt!=fmt)return;
        if(tag==DD_PLUME_FOAM&&t->kColor[1]!=6)return; // GX_KCOLORSEL_2_8
        if(tag==DD_PLUME_WHITE&&(t->reg[2]&0xffffff)!=0xffffff)return;
        t->tev[0].badRGB=tag;t->channels=0; // Neither stage reads RAS.
        return;
    }
}

int ddBindMaterial(const DDMaterials *table,unsigned index){
    return ddBindState(table,index,0);
}
static int ddGXUnsigned(unsigned arg,int alpha,unsigned pRGB,unsigned pA){
    if(alpha)return (arg>=4&&arg<=7)||(!arg&&pA);
    return (arg>=8&&arg<=15)||(!arg&&pRGB)||(arg==1&&pA);
}
#if defined(__arm__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
// A142. Independent signed saturation for one TEV RGBA register.
static inline __attribute__((always_inline)) void ddReg142(DDTextures *t,const DDMaterialState *m,unsigned i){
    // MAT3 signed RG and BA pairs. For x in [0,255], sat8(x)-x is
    // zero. For x<0 it is -x, and for x>255 it is negative. Signed
    // saturating subtraction keeps -32768 representable before the
    // second clamp. Q is raised exactly when the first clamp clips.
    unsigned rg,ba,positiveRG,positiveBA,negativeRG,negativeBA;
    __builtin_memcpy(&rg,&m->reg[i][0],4);
    __builtin_memcpy(&ba,&m->reg[i][2],4);
    __asm__("usat16 %0,#8,%4\n"
            "usat16 %1,#8,%5\n"
            "qsub16 %2,%0,%4\n"
            "qsub16 %3,%1,%5\n"
            "usat16 %2,#8,%2\n"
            "usat16 %3,#8,%3"
            :"=&r"(positiveRG),"=&r"(positiveBA),"=&r"(negativeRG),"=&r"(negativeBA)
            :"r"(rg),"r"(ba):"cc");
    t->negative[(i+1)%4][0]=negativeRG&255;
    t->negative[(i+1)%4][1]=negativeRG>>16;
    t->negative[(i+1)%4][2]=negativeBA&255;
    t->reg[(i+1)%4]=(positiveRG&255)|(positiveRG>>8)|(positiveBA<<16)|((positiveBA&0xff0000u)<<8);
}
#endif
static inline __attribute__((always_inline)) unsigned ddWord171(const void *a, unsigned i){unsigned u;__builtin_memcpy(&u,(const unsigned char*)a+4*i,4);return u;}
// B171. Matrix coefficients are opaque bits, including signed zeros and NaNs.
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
static inline __attribute__((always_inline)) void ddBlock171(void *out,const void *in){
    __asm__ volatile("vldmia %0,{s0-s7}\nvstmia %1,{s0-s7}" :: "r"(in),"r"(out) : "d0","d1","d2","d3","memory");
}
#endif
int ddBindState(const DDMaterials *table,unsigned index,const DDMaterialState *saved){
    if(!table||index>=table->count||target)return 0;
    const DDMaterial *shared=table->items+index;
    const DDMaterialState *m=saved?saved:&shared->state;

    // DD63. Unused MAT3 texture slots often form a suffix of six.
    // Validate the complete saved state before changing any live state.
    unsigned v23,v45,v67;
    __builtin_memcpy(&v23,m->tex+2,4);
    __builtin_memcpy(&v45,m->tex+4,4);
    __builtin_memcpy(&v67,m->tex+6,4);
    const int empty63=(v23&v45&v67)==~0u;
    #pragma GCC unroll 8
    for(unsigned i=0;i<8;i++){
        if(i==2 && __builtin_expect(empty63,1))break;
        if(m->tex[i]!=65535&&m->tex[i]>=table->textures)return 0;
    }
    ddFogCurrent=m->fog;
    state.cull=m->cull;state.earlyZ=m->earlyZ;
    __builtin_memcpy(state.depth,m->depth,3);
    __builtin_memcpy(state.blend,m->blend,4);
    const u8 *a=m->alpha;
#if defined(__arm__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    unsigned alpha142;__builtin_memcpy(&alpha142,a,4);
    if(alpha142==0x07010007u)state.alphaTest=0x700u; // ALWAYS OR ALWAYS
    else if(alpha142==0x03008006u && a[4]==255)state.alphaTest=0x680u;
    else if(alpha142==0x07006406u)state.alphaTest=0x664u;
    else
#endif
    state.alphaTest=ddBoundAlpha(a[0],a[1],a[2],a[3],a[4]);
    DDTextures *t=&ddTextures;
    ddBoxRaw6Joint86=0;
    t->uiValid3=0;t->uiMatrix3=0; // Mesh/fog owns its third sampler.
    __builtin_memcpy(t->swapTable,shared->swapTable,4);
    __builtin_memset(t->swapMode,0,sizeof t->swapMode);
    t->waveMesh=m->wave&&(index==table->waveMaterial||(table->waveMaterial==~0u&&m->wave>=3))?table->waveMesh:NULL;
    t->sourceMesh=table->sourceMesh;t->waveShape=m->shape;
    if(!t->waveMesh&&table->count==17&&table->waveMaterial==0&&table->items[0].wave==4)t->sourceMesh=NULL;
    if(!t->waveMesh&&table->count==3&&table->waveMaterial==2&&table->items[2].wave==7)t->sourceMesh=NULL;
    if(__builtin_expect(ddShellOwner!=0,0)){ddShellReady=0;ddShellOwner=0;}
    if(__builtin_expect(m->padding[0]!=0,0))ddCheckShell(table,shared,m);

    t->copyUV=m->gens>1&&m->gen[1][1]==4;
    t->channels=m->channels;t->gens=m->gens;t->count=m->count;t->indCount=m->indirect;
    #pragma GCC unroll 8
    for(unsigned i=0;i<8;i++){
        if(i==2 && __builtin_expect(empty63 &&
            !(m->gen[2][0]|m->gen[3][0]|m->gen[4][0]|m->gen[5][0]|m->gen[6][0]|m->gen[7][0]),1)){
            // g[0] is zero in every remaining slot, so badGen is 1. For unbound
            // samplers only clear data, preserving all descriptor metadata.
            __builtin_memset(t->badGen+2,1,6);
            for(unsigned j=2;j<8;j++)t->image[j].data=NULL;
            break;
        }
        const u8 *g=m->gen[i];
        t->badGen[i]=g[0]!=1||(g[1]!=4+i&&!(i==1&&t->copyUV))||(g[2]!=60&&(i>=2||!m->transformed[i]));
        if(i<2){
            t->texMatrix[i]=g[2];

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
    __builtin_memcpy(t->transformed,m->transformed,2);
    __builtin_memcpy(t->uvCross,m->uvCross,sizeof t->uvCross);
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    ddBlock171(t->uv,m->uv);
    __builtin_memcpy(t->ambient,m->ambient,8);
    __builtin_memcpy(t->material,m->color,8);
#else
    __builtin_memcpy(t->uv,m->uv,sizeof t->uv);
    for(unsigned i=0;i<2;i++){
        t->material[i]=packedColor(m->color[i]);
        t->ambient[i]=packedColor(m->ambient[i]);
    }
#endif
#if defined(__arm__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    // Four channel controls ordered as color0,alpha0,color1,alpha1.
    // Keep both source selectors, the first enable and light mask live.
    unsigned a64,b64,c64,d64;
    u16 e64,f64,g64,h64;
    __builtin_memcpy(&a64,m->control[0],4);
    __builtin_memcpy(&b64,m->control[1],4);
    __builtin_memcpy(&c64,m->control[2],4);
    __builtin_memcpy(&d64,m->control[3],4);
    __builtin_memcpy(&e64,m->control[0]+4,2);
    __builtin_memcpy(&f64,m->control[1]+4,2);
    __builtin_memcpy(&g64,m->control[2]+4,2);
    __builtin_memcpy(&h64,m->control[3]+4,2);
    if(__builtin_expect(!((c64^0x01000001u)|g64|d64|(h64^2u)) &&
            (a64>>24)==2 && e64==1 && (b64&~0xff00u)==0x02000000u && f64==1,1)){
        const unsigned regs64=0x01000100u|(!(a64&0xff00u))|((!(b64&0xff00u))<<16);
        const unsigned lit64=(a64&255u)|0x100u,mask64=(a64>>16)&255u;
        __builtin_memcpy(t->materialReg,&regs64,4);
        __builtin_memcpy(t->lit,&lit64,4);
        __builtin_memcpy(t->lightMask,&mask64,4);
        __builtin_memcpy(t->diffuse,(u8[]){2,1,2,0},4);
        __builtin_memset(t->ambientVertex,0,4);
        __builtin_memcpy(t->attenuation,(u8[]){1,0,1,2},4);
        __builtin_memcpy(t->konst,m->konst,16);
    }else
#endif
    #pragma GCC unroll 4
    for(unsigned i=0;i<4;i++){
        // MAT3 interleaves color and alpha while GX indexes color first.
        const u8 *ctrl=m->control[(i%2)*2+i/2];
        t->lightMask[i]=ctrl[2];t->diffuse[i]=ctrl[3];t->attenuation[i]=ctrl[4];
        t->ambientVertex[i]=ctrl[5]==1;
        t->lit[i]=ctrl[0];t->materialReg[i]=ctrl[1]==0;
        t->konst[i]=packedColor(m->konst[i]);
    }
#if defined(__arm__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    // Most packets carry white C2 and zero PREV even when C0 or C1
    // is animated. These values cannot saturate or change APSR.Q. Validate
    // each complete raw register before skipping any signed arithmetic.
    if(__builtin_expect(ddWord171(m->reg,4)==0x00ff00ffu && ddWord171(m->reg,5)==0x00ff00ffu &&
                         !(ddWord171(m->reg,6)|ddWord171(m->reg,7)),1)){
        t->reg[0]=0;t->reg[3]=~0u;
        t->negative[0][0]=t->negative[0][1]=t->negative[0][2]=0;
        t->negative[3][0]=t->negative[3][1]=t->negative[3][2]=0;
        #pragma GCC unroll 2
        for(unsigned i=0;i<2;i++){
            if(ddWord171(m->reg,2*i)==0x00ff00ffu && ddWord171(m->reg,2*i+1)==0x00ff00ffu){
                t->reg[i+1]=~0u;
                t->negative[i+1][0]=t->negative[i+1][1]=t->negative[i+1][2]=0;
            }else ddReg142(t,m,i);
        }
    }else
#endif
    {
        #pragma GCC unroll 4
        for(unsigned i=0;i<4;i++){

#if defined(__arm__) && !defined(__thumb__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            ddReg142(t,m,i);
#else
            unsigned value=0;
            #pragma GCC unroll 4
            for(unsigned j=0;j<4;j++){
                int x=m->reg[i][j];
                if(j<3)t->negative[(i+1)%4][j]=x<0?(-x>255?255:-x):0;
                value|=(unsigned)(x<0?0:x>255?255:x)<<(8*j);
            }
            t->reg[(i+1)%4]=value;
#endif
        }
    }
    unsigned prevRGB=0,prevAlpha=0;
    unsigned outer118=0,inner142=0;
#if defined(__arm__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    // B64: Recognize only complete two-stage programs. Preserve all order,
    // swap, selector and stage inputs; only their lowering tags are constant.
    unsigned tag64=255,firstBad142=0;
    if(ddShellOwner){
        // ddCheckShell has already validated both complete stages, cleared
        // the previous owner and published this binding's live clamp.
        // The signed C0 term is not bounded when its clamp is off.
        firstBad142=!ddShellClamp;
        tag64=0;
    }else if(m->count==2 && !shared->stage[0][7]){
        if(ddWord171(shared->stage,1)==15 && (ddWord171(shared->stage,4)&0xffffffu)==0x100u &&
           (ddWord171(shared->stage,0)>>8)==0x080c0eu && ddWord171(shared->stage,2)==0x07060001u && ddWord171(shared->stage,3)==0x0407u &&
           (ddWord171(shared->stage,5)>>8)==0x0e080fu && ddWord171(shared->stage,6)==0x03000000u && ddWord171(shared->stage,7)==0x04070001u &&
           ddWord171(shared->stage,8)==0x02000400u && (ddWord171(shared->stage,9)&0xffffffu)==0x100u && !shared->ksel[1])
            tag64=7,outer118=1;
        else if(ddWord171(shared->stage,1)==15 && !(ddWord171(shared->stage,4)&0xffffffu) &&
           (ddWord171(shared->stage,0)>>8)==0x080a02u && ddWord171(shared->stage,2)==0x07070001u && ddWord171(shared->stage,3)==0x0707u &&
           (ddWord171(shared->stage,5)>>8)==0x00080fu && ddWord171(shared->stage,6)==15 && ddWord171(shared->stage,7)==0x07070001u &&
           ddWord171(shared->stage,8)==0x0707u && !(ddWord171(shared->stage,9)&0xffffffu))
            tag64=0;
        // A clamped C0 base followed by a clamped blend with A0.
        // The alpha stage 7,7,7,7 is bounded even without clamping.
        // The TEX*A0 order has a separate live A0==0 reflection rule.
        else if((ddWord171(shared->stage,0)>>8)==0x0a080fu && ddWord171(shared->stage,1)==2 &&
            ddWord171(shared->stage,2)==0x07070001u && ddWord171(shared->stage,3)==0x0707u && (ddWord171(shared->stage,4)&0xffffffu)==0x100u &&
            !ddWord171(shared->stage,6) && ddWord171(shared->stage,7)==0x07070001u && ddWord171(shared->stage,8)==0x0707u &&
            (((ddWord171(shared->stage,5)>>8)==0x08030fu && !(ddWord171(shared->stage,9)&0xffffffu)) ||
             ((ddWord171(shared->stage,5)>>8)==0x03080fu && (ddWord171(shared->stage,9)&0xffffffu)==0x100u && m->reg[0][3])))
            tag64=0;
        // J182b. This two-stage program is shared by items in both seats.
        // GXSetTevColorS10 writes C0 again AFTER material load. Preserve
        // its input here and select the zero-offset case at actual draw.
        else if(m->environment==DD_ENV_WORLD_SECOND &&
           (ddWord171(shared->stage,0)>>8)==0x0a080fu && ddWord171(shared->stage,1)==2 && ddWord171(shared->stage,2)==0x07070000u &&
           ddWord171(shared->stage,3)==0x0707u && (ddWord171(shared->stage,4)&0xffffffu)==0x100u &&
           (ddWord171(shared->stage,5)>>8)==0x03080fu && !ddWord171(shared->stage,6) && ddWord171(shared->stage,7)==0x07070001u &&
           ddWord171(shared->stage,8)==0x0707u && !(ddWord171(shared->stage,9)&0xffffffu)){
            int a142=m->reg[0][3];
            int x=m->reg[0][0],y=m->reg[0][1],z=m->reg[0][2];
            if(a142>0 && a142<=255 && (unsigned)(x+255)<=510 &&
               (unsigned)(y+255)<=510 && (unsigned)(z+255)<=510){
                firstBad142=73;
                tag64=0;
            }
        }
    }
    if(tag64!=255){
        #pragma GCC unroll 2
        for(unsigned i=0;i<2;i++){
            DDStage *s=t->tev+i;
            const u8 *v=shared->stage[i];
            t->kColor[i]=shared->ksel[i];t->kAlpha[i]=shared->asel[i];t->indirect[i]=0;
            t->swapMode[i]=shared->swap[i][0]|shared->swap[i][1]<<2;
            s->coord=shared->order[i][0];s->map=shared->order[i][1];
            __builtin_memcpy(s->rgb,v+1,4);__builtin_memcpy(s->alpha,v+10,4);
            s->badRGB=s->badAlpha=i?tag64:0;
        }
        t->tev[0].badRGB=firstBad142;
        // C0 is still live here.
        // All recognized two-stage programs set badAlpha[1] to 0 or
        // 7, never 1 (plume). No other fixup matches world-second.
        if(m->environment==DD_ENV_WORLD_SECOND)return 1;
    }else
#endif
    for(unsigned i=0;i<m->count;i++){
        DDStage *s=t->tev+i;
        const u8 *v=shared->stage[i];
        t->kColor[i]=shared->ksel[i];t->kAlpha[i]=shared->asel[i];t->indirect[i]=0;
        t->swapMode[i]=shared->swap[i][0]|shared->swap[i][1]<<2;
        s->coord=shared->order[i][0];s->map=shared->order[i][1];
        __builtin_memcpy(s->rgb,v+1,4);__builtin_memcpy(s->alpha,v+10,4);
#if defined(__arm__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        // B56. First stage, both channels ADD, clamped to PREV with
        // zero bias and default alpha scale. The four RGB programs
        // below leave inputs intact and establish both PREV bounds.
        // Alpha operands remain live, including animated K selection.
        if(i==0){
            unsigned a56,b56,c56,d56,e56;
            __builtin_memcpy(&a56,v,4);__builtin_memcpy(&b56,v+4,4);
            __builtin_memcpy(&c56,v+8,4);__builtin_memcpy(&d56,v+12,4);
            __builtin_memcpy(&e56,v+16,4);
            if((c56&65535u)==1u && !(d56>>16) && (e56&0xffffffu)==0x100u){
                unsigned rgb56=a56>>8,op56=255;
                // Bytes are A,B,C in rgb56, D,op,bias,scale in b56.
                if(rgb56==0x0a080fu && (b56==15 || b56==2))op56=DD_RGB_DEFAULT;
                else if(rgb56==0x080204u && b56==0x0100000fu)op56=DD_RGB_RAMP_X2;
                else if(rgb56==0x080a0fu && b56==0x03000008u)op56=DD_RGB_HALF_LIT;
                if(rgb56==0x080406u && b56==2)op56=DD_RGB_DEFAULT;
                if(op56!=255){
                    s->badRGB=op56;s->badAlpha=0;
                    // B56 checked every RGB operation and the alpha op.
                    // Remember the exact inner-wall alpha tuple as well.
                    if(op56==DD_RGB_HALF_LIT && c56==0x04070001u && d56==0x0705u)inner142=1;
                    // None of the remaining single-stage rewrites has
                    // this RGB program. Keep projections and indirect
                    // texture tests (including floating comparisons) live.
                    if(m->count==1&&!m->environment&&!m->indirect)return 1;
                    prevRGB=prevAlpha=1;
                    continue;
                }
            }
        }
#endif
        // GX: D+lerp(A,B,C). With D=0 this is bounded when A,B,C
        // are unsigned, inclusive of the 255 -> 256/256 endpoint. With
        // A=B=0 the result is D alone. No Signed-10 assumptions on C0..2.
        // Preserve authored clamped ramp lowerings, including Wanwan chain/body.
        // First stage only: an authored C0 RGB that is *currently*
        // exactly 0 is identical to GX_CC_ZERO. No earlier TEV has had
        // a chance to write C0. Mario Circuit uses this unclamped form
        // for 19 primary materials; a nonzero/negative animated C0 is
        // not safe to reinterpret as zero or truncate to unsigned.
        if(!i&&v[1]==15&&v[2]==8&&v[3]==10&&v[4]==2&&
           !v[5]&&!v[6]&&!v[7]&&!v[8]&&!v[9]&&
           m->reg[0][0]==0&&m->reg[0][1]==0&&m->reg[0][2]==0)
            s->rgb[3]=15;
        int boundedRGB=!v[5]&&!v[6]&&!v[7]&&
            ((s->rgb[3]==15&&ddGXUnsigned(v[1],0,prevRGB,prevAlpha)&&ddGXUnsigned(v[2],0,prevRGB,prevAlpha)&&ddGXUnsigned(v[3],0,prevRGB,prevAlpha))||
             (v[1]==15&&v[2]==15&&ddGXUnsigned(v[4],0,prevRGB,prevAlpha)));
        int boundedA=!v[14]&&!v[15]&&!v[16]&&
            ((v[13]==7&&ddGXUnsigned(v[10],1,prevRGB,prevAlpha)&&ddGXUnsigned(v[11],1,prevRGB,prevAlpha)&&ddGXUnsigned(v[12],1,prevRGB,prevAlpha))||
             (v[10]==7&&v[11]==7&&ddGXUnsigned(v[13],1,prevRGB,prevAlpha)));

        // D=PREVA + lerp(TEXA,0,K). Only K exactly 255 annihilates
        // the term, including the GX 255→256 endpoint. Re-evaluate live
        // K color every bind so animated nonunit values do not sneak through.
        unsigned sel=shared->asel[i];
        int fullK=sel==0||(sel>=16&&sel<32&&m->konst[sel&3][(sel-16)/4]==255);
        if(!v[14]&&!v[15]&&!v[16]&&!v[18]&&v[10]==4&&v[11]==7&&v[12]==6&&v[13]==0&&fullK&&prevAlpha){
            s->alpha[0]=s->alpha[1]=s->alpha[2]=7;s->alpha[3]=0;boundedA=1;
        }
        // C0 pass-through may be unclamped; preserve its signed range
        // guard rather than truncating a real signed ten-bit cycle.
        if(!v[5]&&!v[6]&&!v[7]&&!v[9]&&v[1]==2&&v[2]==15&&v[3]==15&&v[4]==15&&
            (unsigned)m->reg[0][0]<=255&&(unsigned)m->reg[0][1]<=255&&(unsigned)m->reg[0][2]<=255)
            boundedRGB=1;
        // Rainbow city lights use unclamped RGB=C0*(1-APREV)+CPREV*APREV.
        // Prove range from live C0 and prior clamped/bounded outputs, never
        // assume an unclamped signed register is a byte or change its value.
        if(i==1&&m->count==2&&!v[5]&&!v[6]&&!v[7]&&!v[8]&&!v[9]&&
           !__builtin_memcmp(v+1,(unsigned char[]){2,0,1,15},4)&&prevRGB&&prevAlpha&&
           !shared->stage[0][9]&&!shared->stage[0][18]&&
           (unsigned)m->reg[0][0]<=255&&(unsigned)m->reg[0][1]<=255&&(unsigned)m->reg[0][2]<=255)
             boundedRGB=1;
        unsigned inputA=prevAlpha;
        int unsignedScale=ddGXUnsigned(v[1],0,prevRGB,prevAlpha)&&ddGXUnsigned(v[2],0,prevRGB,prevAlpha)&&
                          ddGXUnsigned(v[3],0,prevRGB,prevAlpha)&&ddGXUnsigned(v[4],0,prevRGB,prevAlpha);
        // Real item bomb dark shell and fake-box '?' use a clamped 2x
        // product which involves a live S10 C0. Never wrap/truncate C0.
        if(!i&&!v[5]&&!v[6]&&v[7]==1&&v[8]&&!v[9]&&
           ((!__builtin_memcmp(v+1,(unsigned char[]){15,8,10,2},4))||
            (!__builtin_memcmp(v+1,(unsigned char[]){15,2,8,15},4)))&&
           (unsigned)m->reg[0][0]<=255&&(unsigned)m->reg[0][1]<=255&&
           (unsigned)m->reg[0][2]<=255)
            unsignedScale=1;
        if(!v[9])prevRGB=v[8]||boundedRGB;
        if(!v[18])prevAlpha=v[17]||boundedA;
        s->badRGB=v[5]||v[6]||v[7]||(!v[8]&&!boundedRGB)||v[9];
        // KoopaL indoor walls and floor. Unlike HALF_LIT the D operand
        // is zero. Preserve the original alpha test and alpha product.
        enum { DD_HALF_PRODUCT239=93 };
        if(!i && m->count==1 && m->gens==1 && !m->environment && !m->indirect &&
           !__builtin_memcmp(v+1,(const unsigned char[]){15,8,10,15,0,0,3,1,0,7,4,5,7,0,0,0,1,0},18))
            s->badRGB=DD_HALF_PRODUCT239;
        // GX half * texture * 2, and texture + K - half.
        if(!v[5]&&v[8]&&!v[9]){
            if(!v[6]&&v[7]==1&&v[1]==15&&v[2]==13&&v[3]==8&&v[4]==15){
                s->rgb[2]=15;s->rgb[3]=8;s->badRGB=0;
            }
            if(v[6]==2&&!v[7]&&v[1]==8&&v[2]==15&&v[3]==15&&v[4]==14)s->badRGB=DD_RGB_SIGNED_ADD;
            if(!v[6]&&(v[7]==1||v[7]==2)&&v[1]==4&&v[2]==2&&v[3]==8&&v[4]==15)
                s->badRGB=v[7]==1?DD_RGB_RAMP_X2:DD_RGB_RAMP_X4;
            if(!v[6]&&v[7]==3&&v[1]==15&&((v[2]==10&&v[3]==8)||(v[2]==8&&v[3]==10))&&v[4]==8)
                s->badRGB=DD_RGB_HALF_LIT;
            // Both unsigned, clamped x2/x4 cases have the same saturated
            // arithmetic ordering as PICA; unclamped wraps stay rejected.
            if(s->badRGB==DD_RGB_UNSUPPORTED&&!v[6]&&(v[7]==1||v[7]==2)&&unsignedScale)
                s->badRGB=v[7]==1?DD_RGB_SCALE_X2:DD_RGB_SCALE_X4;
        }
        // CPREV + lerp(live positive C0, K1, TEXC), all authored RGB clamped.
        // Rainbow's two reflection panels use this path. Do not turn arbitrary
        // signed ten-bit or unclamped stages into unsigned additions.
        if(i==1&&m->count==2&&!v[5]&&!v[6]&&!v[7]&&v[8]&&!v[9]&&
           !__builtin_memcmp(v+1,(unsigned char[]){2,14,8,0},4)&&shared->ksel[i]>=12&&shared->ksel[i]<16&&
           !__builtin_memcmp(shared->stage[0]+1,(unsigned char[]){15,8,14,15},4)&&
           !shared->stage[0][5]&&!shared->stage[0][6]&&!shared->stage[0][7]&&shared->stage[0][8]&&!shared->stage[0][9]&&
           (unsigned)m->reg[0][0]<=255&&(unsigned)m->reg[0][1]<=255&&(unsigned)m->reg[0][2]<=255)
            s->badRGB=DD_RGB_PREV_RAMP;
        // An unclamped pass-through of raster alpha or zero is already
        // in [0,255]. Jugem uses RASA on the final reflection stage.
        // Live exact zero A0 annihilates TEX1*A0, including when that
        // sampler would otherwise need its own coordinate transform.
        // Stage zero is checked to write PREV, never A0; do not silence
        // a nonzero authored reflection or a later stage that overwrote A0.
        if(i==1&&!shared->stage[0][18]&&!v[5]&&!v[6]&&!v[7]&&v[8]&&!v[9]&&
            v[1]==15&&v[2]==8&&v[3]==3&&!v[4]&&m->reg[0][3]==0){
            s->rgb[0]=s->rgb[1]=s->rgb[2]=15;s->rgb[3]=0;
        }
        int bounded=(v[10]==7||v[10]==5)&&v[11]==7&&v[12]==7&&v[13]==7;
        s->badAlpha=v[14]||v[15]||v[16]||(!v[17]&&!bounded&&!boundedA)||v[18];
        // Refuse to rewrite arbitrary unbounded signed arithmetic. TAG
        // 1 remains the historical unsupported value, 2/3 are the two
        // input-normalized multiplier cases verified through the PICA port.
        if(v[10]==7&&v[11]==4&&v[12]==5&&v[13]==7&&!v[14]&&!v[15]&&
           (v[16]==1||v[16]==2)&&v[17]&&!v[18])s->badAlpha=1+v[16];
        if(i==1&&m->count==2&&!v[5]&&!v[6]&&v[7]==3&&v[8]&&!v[9]&&
           !v[14]&&v[15]==2&&!v[16]&&v[17]&&!v[18]&&
           !__builtin_memcmp(v+1,(unsigned char[]){15,8,14,0},4)&&
           !__builtin_memcmp(v+10,(unsigned char[]){7,4,0,4},4)&&shared->ksel[1]==0){
            s->badRGB=7;s->badAlpha=7;
        }

        // Signed-D lowering is available only after we have checked the
        // original *live* clamp, destination and unsigned lerp coefficient.
        if(m->count==1&&!i&&!v[5]&&!v[6]&&!v[7]&&v[8]&&!v[9]&&
           !s->badAlpha&&
           ((!__builtin_memcmp(v+1,(unsigned char[]){10,8,3,2},4)&&
             !__builtin_memcmp(v+10,(unsigned char[]){4,7,7,4},4)&&
             (unsigned)m->reg[0][3]<=255)||
            (!__builtin_memcmp(v+1,(unsigned char[]){14,10,8,2},4)&&
             !__builtin_memcmp(v+10,(unsigned char[]){7,7,7,7},4))))
            s->badRGB=72; // DD item clamped lerp plus signed C0
        if(!i&&m->count==2&&!v[5]&&!v[6]&&!v[7]&&!v[8]&&!v[9]&&
           !__builtin_memcmp(v+1,(unsigned char[]){15,8,10,2},4)&&
           !__builtin_memcmp(v+10,(unsigned char[]){7,7,7,7,0,0,0,1,0},9)&&
           !__builtin_memcmp(shared->stage[1]+1,(unsigned char[]){15,8,3,0,0,0,0,1,0},9)&&
           !__builtin_memcmp(shared->stage[1]+10,(unsigned char[]){7,7,7,7,0,0,0,0,0},9)){
            const int A=m->reg[0][3];int ok=(unsigned)A<=255;
            for(int k=0;k<3;k++)if((unsigned)(255+m->reg[0][k])>510)ok=0;
            if(ok)s->badRGB=73; // J232. Check bias bounds at draw time.
        }
        if(m->count==1&&!i&&!s->badRGB&&
           !__builtin_memcmp(v+1,(unsigned char[]){15,2,8,15,0,0,0,1,0},9)&&
           !__builtin_memcmp(v+10,(unsigned char[]){7,4,6,7,0,0,3,1,0},9)&&
           shared->asel[i]==28&&m->konst[0][3]==255&&
           (unsigned)m->reg[0][0]<=255&&(unsigned)m->reg[0][1]<=255&&(unsigned)m->reg[0][2]<=255)
            s->badAlpha=74; // full-K stage, original integer divide by two
        if(!i&&m->count==2&&!__builtin_memcmp(v+1,(unsigned char[]){15,8,10,6,0,0,0,0,0},9)&&
           !__builtin_memcmp(v+10,(unsigned char[]){7,7,7,7,0,0,0,1,0},9)&&
           !__builtin_memcmp(shared->stage[1]+1,(unsigned char[]){4,5,8,0,0,0,0,1,0},9)&&
           !__builtin_memcmp(shared->stage[1]+10,(unsigned char[]){7,7,7,7,0,0,0,0,0},9)&&
           !m->reg[2][0]&&!m->reg[2][1]&&!m->reg[2][2]&&
           (unsigned)m->reg[1][0]<=255&&(unsigned)m->reg[1][1]<=255&&
           (unsigned)m->reg[1][2]<=255&&(unsigned)m->reg[1][3]<=255)s->badRGB=75;
        if(!i&&m->count==2&&!__builtin_memcmp(v+1,(unsigned char[]){14,8,10,2,0,0,1,0,0},9)&&
           !__builtin_memcmp(v+10,(unsigned char[]){7,7,7,7,0,0,0,1,0},9)&&
           !__builtin_memcmp(shared->stage[1]+1,(unsigned char[]){15,3,8,0,0,0,3,1,0},9)&&
           !__builtin_memcmp(shared->stage[1]+10,(unsigned char[]){7,7,7,7,0,0,0,0,0},9)&&
           !m->reg[0][0]&&!m->reg[0][1]&&!m->reg[0][2]&&
           (unsigned)m->reg[0][3]<=255&&!(m->reg[0][3]&1))
            s->badRGB=76;
        if(!i&&m->count==2&&m->tex[0]!=65535&&table->images[m->tex[0]].fmt==1&&
           !__builtin_memcmp(v+1,(unsigned char[]){6,4,8,15,0,0,0,1,0},9)&&
           !__builtin_memcmp(v+10,(unsigned char[]){7,4,6,7,0,0,3,1,0},9)&&
           !__builtin_memcmp(shared->stage[1]+1,(unsigned char[]){15,8,12,0,0,0,0,1,0},9)&&
           !__builtin_memcmp(shared->stage[1]+10,(unsigned char[]){7,4,0,0,0,0,0,1,0},9)&&
           shared->asel[0]==28&&m->konst[0][3]==125&&
           m->reg[1][0]==255&&m->reg[1][1]==255&&m->reg[1][2]==255&&
           (unsigned)m->reg[2][0]<=255&&(unsigned)m->reg[2][1]<=255&&(unsigned)m->reg[2][2]<=255)
            s->badAlpha=77;
        if(!i&&m->count==2&&
           !__builtin_memcmp(v+1,(unsigned char[]){15,13,10,8,1,0,3,0,0},9)&&
           !__builtin_memcmp(v+10,(unsigned char[]){7,7,7,7,0,0,0,1,0},9)&&
           !__builtin_memcmp(shared->stage[1]+1,(unsigned char[]){15,8,13,0,0,0,1,1,0},9)&&
           !__builtin_memcmp(shared->stage[1]+10,(unsigned char[]){5,7,7,7,0,0,0,0,0},9))
            s->badRGB=78;
        // DD_SHINE263. Same signed first stage but K0.a controls the environment.
        if(!i&&m->count==2&&shared->ksel[1]==28&&m->konst[0][3]<=127&&
           !__builtin_memcmp(v+1,(unsigned char[]){15,13,10,8,1,0,3,0,0},9)&&
           !__builtin_memcmp(v+10,(unsigned char[]){7,7,7,7,0,0,0,1,0},9)&&
           !__builtin_memcmp(shared->stage[1]+1,(unsigned char[]){15,8,14,0,0,0,1,1,0},9)&&
           !__builtin_memcmp(shared->stage[1]+10,(unsigned char[]){5,7,7,7,0,0,0,0,0},9))
            s->badRGB=163;

        // Both cases require an unsigned alpha from the previous GX
        // stage. RGB cannot depend on that previous value: we temporarily
        // use the RGB lanes to carry its alpha as an independent operand.
        if(inputA&&!v[14]&&v[15]==2&&v[17]&&!v[18]&&v[11]==5&&v[12]==4&&v[13]==0&&
           !v[5]&&!v[6]&&!v[7]&&!v[9]&&v[2]==15&&v[3]==15&&v[4]==15){
            if(v[10]==0&&v[16]==3&&v[1]==14)s->badAlpha=4;
            if(v[10]==7&&v[16]==1&&v[1]==2)s->badAlpha=5;
        }
    }
    if(__builtin_expect(m->count==2&&m->gens==2&&t->copyUV&&t->tev[1].badAlpha==1,0))
        ddCheckPlume64(shared,m,t);
    // Geyser1. I4 water, with an optional second scrolling I8 layer.
    if(__builtin_expect(t->tev[0].badAlpha==1 && (m->count==1||m->count==2) &&
        m->gens==m->count&&!m->indirect&&!m->environment&&!t->badGen[0]&&
        !t->swapMode[0]&&!t->swapTable[0]&&!t->tev[0].coord&&!t->tev[0].map&&
        t->image[0].fmt==0&&t->image[0].w==64&&t->image[0].h==64,0)&&
        !__builtin_memcmp(shared->stage[0]+1,(u8[]){4,2,8,15,0,0,0,1,0,7,1,4,7,1,0,0,0,0},18)&&
        t->reg[2]==0xffffffffu&&
        ((m->count==1&&t->reg[1]==0xfaff6400u)||
         (m->count==2&&t->reg[1]==0xeeff6400u&&!t->badGen[1]&&!t->swapMode[1]&&
          t->image[1].fmt==1&&t->image[1].w==8&&t->image[1].h==64&&
          t->tev[1].coord==1&&t->tev[1].map==1&&t->kColor[1]==28&&
          !__builtin_memcmp(shared->stage[1]+1,(u8[]){15,14,8,0,1,0,0,1,0,7,7,7,0,0,0,0,0,0},18))))
        t->tev[0].badAlpha=131;
    // Koopa and KoopaL flame shells. Only their displacement uses
    // indirect sampling. The remaining color and alpha TEV is standard.
    if(__builtin_expect(shared->padding[4]&&m->count==1&&m->indirect==1&&m->gens==2&&
       t->copyUV&&!t->envEnabled&&!t->badGen[0]&&!t->badGen[1]&&!t->swapMode[0]&&
       !t->swapTable[0]&&!t->tev[0].map&&!t->tev[0].coord&&
       t->kColor[0]==12&&t->kAlpha[0]==28&&
       t->image[0].data&&t->image[0].fmt==5&&t->image[0].w==16&&t->image[0].h==64&&
       t->image[0].s==1&&!t->image[0].t&&t->image[1].data&&t->image[1].fmt==3&&
       t->image[1].w==32&&t->image[1].h==32&&t->image[1].s==1&&t->image[1].t==1,0)){
        const u8 *op=shared->stage[0]+1;
        if(!__builtin_memcmp(op,(u8[]){15,2,8,15,0,0,0,1,0,7,6,4,7,0,0,0,1,0},18)||
           !__builtin_memcmp(op,(u8[]){15,15,15,8,0,0,0,1,0,7,6,4,7,0,0,0,1,0},18)){
            t->indCount=0;t->channels=0;t->tev[0].badRGB=94;
        }
    }
    // FireBar1Fire: preserve both authored BTK rotations. Set a tag only
    // for the exact one-stage color and alpha operations of the flame.
    if(__builtin_expect(m->count==1&&m->indirect==1&&m->gens==2&&t->copyUV&&
       t->image[0].fmt==5&&t->image[1].fmt==1&&t->kColor[0]==12&&t->kAlpha[0]==28&&
       !__builtin_memcmp(shared->stage[0]+1,(u8[]){15,2,8,14,0,0,1,1,0,7,6,4,7,0,0,0,1,0},18),0))
        t->tev[0].badRGB=130;
    // PAL fire core: TEXA + (0 - TEXA)*0 is TEXA, not opacity 1.
    // Reuse the supported register-ramp + texture-alpha lowering. Keep
    // unsupported signed endpoints, alternate opcodes and samplers closed.
    if(__builtin_expect(m->count==1&&m->gens==1&&!m->indirect&&
       !t->tev[0].map&&!t->tev[0].coord&&!t->badGen[0]&&!t->envEnabled&&
       !t->swapMode[0]&&!t->swapTable[0]&&!t->tev[0].badRGB&&!t->tev[0].badAlpha&&
       t->tev[0].alpha[0]==4&&t->tev[0].rgb[0]==2,0)&&
       !__builtin_memcmp(shared->stage[0]+1,(u8[]){2,4,8,15,0,0,0,1,0,4,7,7,7,0,0,0,1,0},18)&&
       (unsigned)m->reg[0][0]<=255&&(unsigned)m->reg[0][1]<=255&&(unsigned)m->reg[0][2]<=255&&
       (unsigned)m->reg[1][0]<=255&&(unsigned)m->reg[1][1]<=255&&(unsigned)m->reg[1][2]<=255){
        __builtin_memcpy(t->tev[0].alpha,(u8[]){7,7,7,4},4);
    }
    // J264: two-sided battle blast. Unlike the racing blast this uses
    // C0 twice in RGB, with K0.a added after the opacity product.
    if(__builtin_expect(index<2&&table->count==3&&m->count==1&&
       m->indirect==1&&m->gens==2&&t->copyUV&&!t->badGen[0]&&!t->badGen[1]&&
       !t->tev[0].coord&&!t->tev[0].map&&!t->swapMode[0]&&!t->swapTable[0]&&
       !t->envEnabled&&t->kAlpha[0]==28&&t->kColor[0]==12&&
       t->image[0].data&&t->image[0].fmt==3&&t->image[0].w==64&&t->image[0].h==64&&
       t->image[1].data&&t->image[1].fmt==1&&t->image[1].w==64&&t->image[1].h==64&&
       t->image[1].s==1&&t->image[1].t==1&&
       !__builtin_memcmp(shared->stage[0]+1,(u8[]){15,2,8,2,0,2,1,1,0,7,1,4,6,0,0,0,1,0},18),0)){
        t->channels=0;t->indCount=0;t->tev[0].badRGB=164;
    }
    // Both original BRKs supply animated K0, byte-valued C0 and
    // no raster input. Match full GX operations, including signed bias.
    if(m->count==1&&!t->tev[0].coord&&!t->tev[0].map&&!t->swapMode[0]&&
       !t->swapTable[0]&&t->kColor[0]==12&&t->kAlpha[0]==28&&
       !t->badGen[0]&&!t->envEnabled&&m->tex[0]!=65535&&
       (unsigned)m->reg[0][0]<=255&&(unsigned)m->reg[0][1]<=255&&(unsigned)m->reg[0][2]<=255){
        const u8 *ops=shared->stage[0]+1;
        if(m->padding[1]&&m->indirect==1&&m->gens==2&&t->copyUV&&
           !t->badGen[1]&&m->tex[1]!=65535&&m->transformed[0]&&m->transformed[1]&&
           !m->uvCross[0][0]&&!m->uvCross[0][1]&&m->uv[0][0]&&m->uv[0][1]&&
           !__builtin_memcmp(ops,(u8[]){14,2,8,14,0,2,1,1,0,6,7,4,6,0,2,1,1,0},18)){
            const DDImage *im=t->image,*warp=im+1;
            if(im->fmt==3&&im->w==64&&im->h==64&&warp->data&&
               warp->w==64&&warp->h==64&&warp->fmt==1&&warp->s==1&&warp->t==1&&
               warp->min==1&&warp->mag==1){
                // drawMesh supplies the indirect offset from the original I8.
                // Neither TEV channel samples RAS. Avoid rejecting an unused light.
                t->channels=0;t->indCount=0;t->tev[0].badRGB=DD_RGB_INDIRECT_K0_C0;
            }
        }else if(!m->indirect&&m->gens==1&&
            !__builtin_memcmp(ops,(u8[]){2,14,8,15,0,0,0,1,0,7,6,4,7,0,0,1,1,0},18)){
            t->channels=0;t->tev[0].badRGB=DD_RGB_C0_K0;
        }
    }
    // J64: single-texture reverse arrow and driver feeling marks.
    if (__builtin_expect(m->count==1 && m->gens==1 && !m->environment &&
            !m->indirect && !t->badGen[0] && !t->swapMode[0] && !t->swapTable[0] &&
            !t->tev[0].coord && !t->tev[0].map && m->tex[0]!=65535 &&
            t->image[0].w==64 && t->image[0].h==64,0)) {
        const u8 *stage64=shared->stage[0]+1;
        if (index==1 && table->count==2 && table->textures==2 &&
            t->image[0].fmt==14 && m->mode==1 && m->tex[0]==0 &&
            !__builtin_memcmp(stage64,(u8[]){15,4,8,2,0,0,0,1,0,4,7,7,7,0,0,0,1,0},18) &&
            m->reg[0][0]==0 && m->reg[0][1]==40 && m->reg[0][2]==0 &&
            (unsigned)(m->reg[1][0]-256)<=255 && (unsigned)(m->reg[1][1]-256)<=255 &&
            m->reg[1][2]==256) {
            // BoardReverse / yajirushi: C1 is a GX multiplier (low eight
            // bits), C0 is the signed addend. Keep C0 and the texture alpha.
            t->reg[2]=(t->reg[2]&0xff000000u) | (m->reg[1][0]&255u) |
                      ((m->reg[1][1]&255u)<<8);
            t->tev[0]=(DDStage){{15,15,15,4},{7,7,7,7},0,0,255,255};
            t->tev[1]=(DDStage){{15,0,8,2},{4,7,7,7},0,0,0,0};
            t->swapMode[1]=t->indirect[1]=t->kColor[1]=t->kAlpha[1]=0;
            t->count=2;
        } else if (!index && table->count==1 && m->mode==4 && t->image[0].fmt==1 &&
                   !__builtin_memcmp(m->blend,(u8[]){1,4,5,3},4) &&
                   (unsigned)m->reg[1][0]<=255 && (unsigned)m->reg[1][1]<=255 &&
                   (unsigned)m->reg[1][2]<=255 && (unsigned)m->reg[2][0]<=255 &&
                   (unsigned)m->reg[2][1]<=255 && (unsigned)m->reg[2][2]<=255) {
            const int shock64=table->textures==1 &&
                !__builtin_memcmp(stage64,(u8[]){6,4,8,15,0,2,1,1,0,7,7,7,4,0,0,1,1,0},18);
            const int mark64=table->textures==3 &&
                !__builtin_memcmp(stage64,(u8[]){6,4,8,15,0,0,0,1,0,7,7,7,4,0,0,1,1,0},18);
            if (shock64 || mark64) {
                // First carry C2, then mix(C2,C1,TEX) and double texture alpha.
                t->tev[0]=(DDStage){{15,15,15,6},{7,7,7,7},0,0,255,255};
                t->tev[1]=(DDStage){{0,4,8,15},{7,7,7,4},0,2,0,0};
                t->count=2;
                if (shock64) {
                    // Clamp after subtracting 1/2, then double. Saturating
                    // the negative half first leaves the final result intact.
                    t->reg[1]=0;
                    t->tev[2]=(DDStage){{0,15,15,2},{0,7,7,7},DD_RGB_SIGNED_ADD,0,255,255};
                    t->tev[3]=(DDStage){{0,15,15,0},{0,7,7,7},0,0,255,255};
                    t->count=4;
                }
                for(unsigned j=1;j<t->count;j++)
                    t->swapMode[j]=t->indirect[j]=t->kColor[j]=t->kAlpha[j]=0;
            }
        }
    }
    // J59: BoardFinalLap / moji uses two different RGB registers in one
    // GX stage. C1 is animated by BoardFinalLap.brk. PICA can only bind
    // one constant per stage. Carry C1 in PREVIOUS without quantizing
    // the product, then do PREVIOUS * TEX0 + C0 and retain TEX0 alpha.
    if(__builtin_expect(index==1 && m->shape==0 && m->count==1 &&
        table->count==2 && table->textures==2 && m->tex[0]==0,0) &&
        m->gens==1 && !m->environment && !m->indirect &&
        !t->badGen[0] && !t->tev[0].coord && !t->tev[0].map &&
        t->image[0].fmt==14 && t->image[0].w==128 && t->image[0].h==64 &&
        !__builtin_memcmp(shared->stage[0]+1,(const unsigned char[]){
            15,4,8,2,0,0,0,1,0, 4,7,7,7,0,0,0,1,0},18) &&
        (unsigned)m->reg[0][0]<=255 && (unsigned)m->reg[0][1]<=255 &&
        (unsigned)m->reg[0][2]<=255 && (unsigned)m->reg[1][0]<=255 &&
        (unsigned)m->reg[1][1]<=255 && (unsigned)m->reg[1][2]<=255){
        t->tev[1]=t->tev[0];
        t->tev[1].rgb[1]=0; // GX_CC_CPREV
        t->swapMode[1]=t->swapMode[0];
        t->indirect[1]=0;
        t->kColor[1]=t->kAlpha[1]=0;
        t->tev[0]=(DDStage){{15,15,15,4},{7,7,7,7},0,0,255,255};
        t->swapMode[0]=0;
        t->count=2;
    }
    // Patapata scenic sign: two ordinary RGB565/IA4 filtered, mipmapped
    // coordinates, no fog or indirect fetch. Stage 0 doubles an unclamped
    // filtered color. Stage 1 reads its LOW BYTE and lerps over the IA4
    // intensity. Zero-alpha final target and both original filters retained.
    if(__builtin_expect(m->count==2&&m->gens==2&&!m->environment&&!m->indirect&&!m->fog.type&&
       t->copyUV&&!t->badGen[0]&&!t->badGen[1]&&!t->swapMode[0]&&!t->swapMode[1]&&!t->swapTable[0]&&
       t->tev[0].coord==0&&t->tev[0].map==0&&t->tev[1].coord==1&&t->tev[1].map==1&&
       t->image[0].data&&t->image[1].data&&t->image[0].fmt==4&&t->image[1].fmt==2&&
       t->image[0].w==128&&t->image[1].w==128&&t->image[0].h==128&&t->image[1].h==128,0)&&
       !__builtin_memcmp(shared->stage[0]+1,(unsigned char[]){8,15,15,15,0,0,1,0,0,4,7,7,7,0,0,0,1,0},18)&&
       !__builtin_memcmp(shared->stage[1]+1,(unsigned char[]){8,0,9,15,0,0,0,1,0,7,7,7,7,0,0,0,0,0},18))
        t->tev[0].badRGB=DD_RGB_SIGN_WRAP81;
    // Original pillar/wall/brick emissive copy in Koopa. Do not admit the
    // unrelated two-sampler molten surface or alter the plain primary mesh.
    if(__builtin_expect(m->count==2&&m->gens==1&&!m->environment&&!m->indirect&&
       !t->badGen[0]&&!t->swapMode[0]&&!t->swapMode[1]&&!t->swapTable[0]&&
       t->image[0].data&&t->image[0].fmt==14&&t->image[0].w==128&&
       (t->image[0].h==512||t->image[0].h==128)&&t->tev[0].coord==0&&t->tev[0].map==0&&
       t->tev[1].coord==0&&t->tev[1].map==0&&t->kAlpha[0]==0&&
       !t->lit[2]&&!t->materialReg[2]&&m->reg[0][0]>=0&&m->reg[0][0]<=255&&
       !m->reg[0][1]&&!m->reg[0][2],0)&&
       !__builtin_memcmp(shared->stage[0]+1,(unsigned char[]){15,8,10,15,0,0,0,1,0,5,7,7,6,1,0,3,1,0},18)&&
       !__builtin_memcmp(shared->stage[1]+1,(unsigned char[]){15,2,1,0,0,0,3,1,0,0,7,7,7,0,0,0,1,0},18))
        t->tev[0].badAlpha=DD_ALPHA_KOOPA_GLOW79;
    // Only the two original box-wall programs, not the question mark or
    // unrelated type-6 users. Inputs are both authored resident maps and the
    // SRT stays live. Raw reflection is a TEXGEN change, never a light change.
    if(shared->padding[3]&&m->environment==DD_ENV_VIEW_BASE && !m->indirect && m->joint==0 && table->textures==4 &&
       ((table->count==3&&index<2&&m->shape==index)||(table->count==4&&index<2&&m->shape==1-index))&&
       t->image[0].data&&!t->badGen[0]&&!t->swapMode[0]&&!t->swapTable[0]&&
       t->tev[0].coord==0&&t->tev[0].map==0&&m->gen[0][0]==1&&m->gen[0][1]==1&&m->gen[0][2]==30){
        int inner=(index==0&&m->tex[0]==2&&m->count==1&&m->gens==1&&m->mode==1&&m->cull==1&&t->image[0].fmt==4&&
           t->image[0].w==8&&t->image[0].h==16&&(inner142||!__builtin_memcmp(shared->stage[0]+1,(unsigned char[]){15,10,8,8,0,0,3,1,0,7,4,5,7,0,0,0,1,0},18)));
        int outer=(index==1&&m->tex[0]==0&&m->tex[1]==1&&m->count==2&&m->gens==2&&m->mode==4&&m->cull==2&&t->image[0].fmt==3&&
           t->image[0].w==64&&t->image[0].h==64&&t->image[1].data&&t->image[1].fmt==1&&
           t->image[1].w==32&&t->image[1].h==32&&!t->badGen[1]&&!t->swapMode[1]&&
           t->tev[1].coord==1&&t->tev[1].map==1&&(outer118||(!__builtin_memcmp(shared->stage[0]+1,(unsigned char[]){14,12,8,15,0,0,0,1,0,6,7,7,4,0,0,0,1,0},18)&&
           !__builtin_memcmp(shared->stage[1]+1,(unsigned char[]){15,8,14,0,0,0,3,1,0,7,4,0,4,0,2,0,1,0},18))));
        if(inner||outer)ddBoxRaw6Joint86=1u+m->joint;
    }
    if(m->environment==DD_ENV_POS_SECOND_PROJ){
        if(t->count!=2||t->gens!=2||m->indirect||t->transformed[1]||t->badGen[0]||t->badGen[1]||
           t->swapMode[0]||t->swapMode[1]||t->swapTable[0]||t->tev[0].coord||t->tev[0].map||
           t->tev[1].coord!=1||t->tev[1].map!=1||t->kAlpha[0]!=31||t->kAlpha[1]!=31)return 0;
        // Original A = T0.a*K3.a + T1.a*(1-K3.a). Byte-valued convex sum:
        // 256-expand(k) == expand(255-k). C2 alpha is never read/written
        // by this two-stage program; use it for the live complementary weight.
        t->reg[3]=(t->reg[3]&0xffffffu)|((255u-(t->konst[3]>>24))<<24);
        __builtin_memcpy(t->tev[1].alpha,(unsigned char[]){7,4,3,0},4);t->tev[1].badAlpha=0;
    }
    // Only the collectible in Shine Thief. Bake its entire finish, including
    // the original eyes. Disable the projected normal generator and sampler.
    if(ddAssets307[19] && t->tev[0].badRGB==163 && table->count==1 && t->count==2 && t->gens==2 &&
       t->image[0].fmt==14 && t->image[0].w==32 && t->image[0].h==32 &&
       t->envEnabled==DD_ENV_VIEW_SECOND_PROJ && t->image[0].data &&
       !__builtin_memcmp(t->image[0].data,(unsigned char[]){254,64,0,0,0,0,0,0,254,64},10)){
        t->count=t->gens=1;t->envEnabled=DD_ENV_NONE;t->copyUV=0;
        t->transformed[0]=t->transformed[1]=0;t->texMatrix[0]=60;
        t->badGen[0]=t->channels=0;
        t->image[0]=(DDImage){.data=ddAssets307[19],.fmt=6,.w=256,.h=128,.mag=1,.min=1,.assetId=303,.slot=255};
        t->image[1]=(DDImage){0};
    }
    if(m->environment==DD_ENV_THUNDER_BASE_PROJ){
        if(t->gens!=1||t->count!=1||t->tev[0].coord||t->tev[0].map)return 0;
        // Use already-supported projected NORMAL_SLOT1 path. GX map0 and
        // its image remain original; the existing hardware unit swap makes
        // projected PICA texture0 sample that exact resource and correct Q.
        t->envEnabled=DD_ENV_VIEW_SECOND_PROJ;t->gens=2;t->copyUV=0;
        t->badGen[0]=1;t->badGen[1]=0;t->tev[0].coord=1;
        t->texMatrix[1]=t->texMatrix[0];t->texMatrix[0]=60;
        t->transformed[0]=t->transformed[1]=0;
        t->uvCross[0][0]=t->uvCross[0][1]=t->uvCross[1][0]=t->uvCross[1][1]=0;
    }
    return 1;
}

#include "texture.h"

typedef struct {
 const unsigned char *img;
 float x,y,w,h,c,s;
 unsigned char rgba[4][4],dim,fmt;
} RankQuad187;
// GX rank atlas for the race HUD. Include after texture.h (DDImage).
// The caller owns width*height*4 bytes, distinct from all source pages.
// Build once when the source set changes. Sample as GX_RGBA8, clamp,
// linear, no mipmaps. Map (u,v) to ((x+u*w)/width,(y+v*h)/height).
typedef struct RankSlot186 {unsigned short x,y,w,h;} RankSlot186;

static inline void rankStore186(unsigned char *dst,unsigned width,unsigned x,unsigned y,
                                unsigned r,unsigned g,unsigned b,unsigned a){
    unsigned char *p=dst+((y>>2)*(width>>2)+(x>>2))*64u+((y&3)*4u+(x&3))*2u;
    p[0]=(unsigned char)a;p[1]=(unsigned char)r;
    p[32]=(unsigned char)g;p[33]=(unsigned char)b;
}
static void rankCopy186(unsigned char *dst,unsigned width,const RankSlot186 *s,const DDImage *im){
    unsigned w=s->w,h=s->h;
    if(im->fmt==2){
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            unsigned u=im->data[((y>>2)*(w>>3)+(x>>3))*32u+(y&3)*8u+(x&7)];
            unsigned i=(u&15)*17u;
            rankStore186(dst,width,s->x+x,s->y+y,i,i,i,(u>>4)*17u);
        }
    }else{
        // GX CMPR uses 5:3, not DXT thirds. Keep RGB under transparent texels.
        const unsigned char *b=im->data;
        for(unsigned y=0;y<h;y+=8)for(unsigned x=0;x<w;x+=8)
        for(unsigned q=0;q<4;q++,b+=8){
            unsigned e[2]={((unsigned)b[0]<<8)|b[1],((unsigned)b[2]<<8)|b[3]};
            unsigned c[4][4];
            for(unsigned j=0;j<2;j++){
                unsigned r=e[j]>>11,g=(e[j]>>5)&63u,v=e[j]&31u;
                c[j][0]=(r<<3)|(r>>2);c[j][1]=(g<<2)|(g>>4);c[j][2]=(v<<3)|(v>>2);c[j][3]=255;
            }
            for(unsigned k=0;k<3;k++){
                unsigned a=c[0][k],d=c[1][k];
                c[2][k]=e[0]>e[1]?((5*a+3*d)>>3):((a+d)>>1);
                c[3][k]=e[0]>e[1]?((3*a+5*d)>>3):c[2][k];
            }
            c[2][3]=255;c[3][3]=e[0]>e[1]?255:0;
            for(unsigned j=0;j<4;j++)for(unsigned i=0;i<4;i++){
                const unsigned *v=c[(b[4+j]>>(6-i*2))&3];
                rankStore186(dst,width,s->x+x+(q&1)*4+i,s->y+y+(q>>1)*4+j,v[0],v[1],v[2],v[3]);
            }
        }
    }
    // Copy edges and the four corners exactly once, in the destination's GX layout.
    for(unsigned j=0;j<h+2;j++)for(unsigned i=0;i<w+2;i+=(j&&j<=h)?w+1:1){
        unsigned x=s->x+(i==0?0:(i>w?w-1:i-1)),y=s->y+(j==0?0:(j>h?h-1:j-1));
        const unsigned char *p=dst+((y>>2)*(width>>2)+(x>>2))*64u+((y&3)*4u+(x&3))*2u;
        rankStore186(dst,width,s->x+i-1,s->y+j-1,p[1],p[32],p[33],p[0]);
    }
}
static int rankAtlas186(unsigned char *dst,unsigned width,unsigned height,
                        const DDImage *src,unsigned count,RankSlot186 *out){
    if(!src||!out||!dst||count==0||count>40||width<64||width>512||height<64||height>512||
       (width&(width-1))||(height&(height-1)))return 0;
    unsigned char unique[40];
    unsigned big=0,small=0;
    for(unsigned i=0;i<count;i++){
        const DDImage *a=src+i;
        if(!a->data||a->w!=a->h||(a->w!=32&&a->w!=64)||(a->fmt!=2&&a->fmt!=14))return 0;
        unsigned j=0;
        while(j<i&&(src[j].data!=a->data||src[j].w!=a->w||src[j].fmt!=a->fmt))j++;
        unique[i]=(unsigned char)j;
        if(j==i){if(a->w==64)big++;else small++;}
    }
    // Big rows on the left. Smaller numbers fill spare columns, then lower rows.
    unsigned cols=width/66;
    if(cols>big)cols=big;
    unsigned rows=cols?(big+cols-1)/cols:0;
    if(rows*66>height||(!cols&&big))return 0;
    unsigned side=(width-cols*66)/34,sideCount=side*((rows*66)/34);
    if(small>sideCount+(width/34)*((height-rows*66)/34))return 0;
    __builtin_memset(dst,0,width*height*4u);
    unsigned b=0,n=0;
    for(unsigned i=0;i<count;i++){
        if(unique[i]!=i){out[i]=out[unique[i]];continue;}
        const DDImage *a=src+i;
        unsigned x,y;
        if(a->w==64){
            x=(b%cols)*66;y=(b/cols)*66;b++;
        }else{
            if(n<sideCount){x=cols*66+(n%side)*34;y=(n/side)*34;}
            else{x=((n-sideCount)%(width/34))*34;y=rows*66+((n-sideCount)/(width/34))*34;}
            n++;
        }
        out[i].x=(unsigned short)(x+1);out[i].y=(unsigned short)(y+1);
        out[i].w=a->w;out[i].h=a->h;
        rankCopy186(dst,width,out+i,a);
    }
    return 1;
}

// One immutable page per race. Pointer identity alone cannot survive a heap reset.
int ddRank187;
static unsigned char page187[256*512*4] __attribute__((aligned(32)));
static DDImage images187[40];
static RankSlot186 slots187[40];
static unsigned valid187;
static unsigned short gen187;
void ddResetRank187(void){valid187=0;}
int ddDrawRank187(const RankQuad187 *q,unsigned n){
 if(!consume||!vertices||target||!n||n>40||capacity<6*n)return 0;
 unsigned char ix[40];
 unsigned i=0;
 for(;i<n;++i){
    unsigned j=0;
    while(j<valid187 && images187[j].data!=q[i].img)++j;
    if(j==valid187||images187[j].fmt!=q[i].fmt||images187[j].w!=q[i].dim)break;
    ix[i]=j;
 }
 if(i!=n){
    valid187=0;
    for(i=0;i<n;++i){
       images187[i]=(DDImage){.data=q[i].img,.fmt=q[i].fmt,.w=q[i].dim,.h=q[i].dim};
       ix[i]=i;
    }
    if(!rankAtlas186(page187,256,512,images187,n,slots187))return 0;
    valid187=n;if(!++gen187)++gen187;
 }
 DDVertex *v=vertices;
 for(i=0;i<n;++i){
    const RankQuad187 *z=q+i;const RankSlot186 *slot=slots187+ix[i];
    for(unsigned k=0;k<4;++k){
       unsigned right=(k==1||k==2),bot=k>=2;
       float x=right?z->w:0,y=bot?z->h:0;
       if(z->s!=0.f||z->c!=1.f){
          float dx=x-.5f*z->w,dy=y-.5f*z->h;
          x=.5f*z->w+z->c*dx-z->s*dy;y=.5f*z->h+z->s*dx+z->c*dy;
       }
       DDVertex *pt=v+(k==3?5:k);
       *pt=(DDVertex){.xyz={z->x+x,z->y+y,0},
        .uv={(slot->x+right*slot->w)*(1.f/256),(slot->y+bot*slot->h)*(1.f/512)}};
       __builtin_memcpy(pt->rgba,z->rgba[k],4);
    }
    v[3]=v[0];v[4]=v[2];v+=6;
 }
 DDState st=state;
 __builtin_memset(st.pos,0,sizeof st.pos);st.pos[0][0]=st.pos[1][1]=st.pos[2][2]=1;
 st.blend[0]=1;st.blend[1]=4;st.blend[2]=5;st.blend[3]=3;
 st.depth[0]=0;st.depth[1]=3;st.depth[2]=0;st.cull=0;st.primitive=0x90;
 st.alphaTest=0x700;st.colorWrite=1;st.alphaWrite=0;
 DDTextures save=ddTextures;
 __builtin_memset(&ddTextures,0,sizeof ddTextures);
 ddTextures.epoch=save.epoch;
 ddTextures.image[0]=(DDImage){.data=page187,.w=256,.h=512,.fmt=6,.min=1,.mag=1,.slot=255,.assetId=gen187};
 ddTextures.count=ddTextures.gens=ddTextures.channels=1;
 ddRank187=1;
 consume(&st,vertices,n*6);
 ddRank187=0;ddTextures=save;
 return 1;
}


typedef struct {
 float x,y,xx,xy,yx,yy;
 unsigned char colors[4][4];
 unsigned short l,t,r,b;
} TopQuad188;

// Keep order and the fan diagonal, including four-color numeric gradients.
// Only one immutable image and one GX TEX*RAS stage per upper HUD batch.
int ddUpper188(const TopQuad188 *q,unsigned n,const unsigned char *atlas,unsigned generation){
    if(!n)return 1;
    if(!consume||!vertices||target||n>32||capacity<6*n)return 0;
    DDVertex *v=vertices;
    for(unsigned i=0;i<n;i++,q++,v+=6){
        for(unsigned k=0;k<4;k++){
            int right=k==1||k==2, bottom=k>=2;
            DDVertex *p=v+(k==3?5:k);
            *p=(DDVertex){.xyz={q->x+(right?q->xx:0)+(bottom?q->yx:0),
                                   q->y+(right?q->xy:0)+(bottom?q->yy:0),0},
                       .uv={(right?q->r:q->l)*(1.f/512),(bottom?q->b:q->t)*(1.f/512)}};
            __builtin_memcpy(p->rgba,q->colors[k],4);
        }
        v[3]=v[0];v[4]=v[2];
    }
    DDState st=state;
    __builtin_memset(st.pos,0,sizeof st.pos);st.pos[0][0]=st.pos[1][1]=st.pos[2][2]=1;
    st.blend[0]=1;st.blend[1]=4;st.blend[2]=5;st.blend[3]=3;
    st.depth[0]=0;st.depth[1]=3;st.depth[2]=0;st.cull=0;st.primitive=0x90;
    st.alphaTest=0x700;st.colorWrite=1;st.alphaWrite=0;
    DDTextures save=ddTextures;
    __builtin_memset(&ddTextures,0,sizeof ddTextures);
    ddTextures.epoch=save.epoch;
    ddTextures.image[0]=(DDImage){.data=atlas,.w=512,.h=512,.fmt=2,.min=1,.mag=1,.slot=255,.assetId=generation};
    ddTextures.count=ddTextures.gens=ddTextures.channels=1;
    ddTextures.tev[0]=(DDStage){{15,8,10,15},{7,4,5,7},0,0,0,0};
    consume(&st,vertices,n*6);
    ddTextures=save;
    return 1;
}


// Local SNP writer: same immediate primitive, original state, capacity and consume boundary.
void ddSnpFullVertex(float x,float y,float z,u32 c,float s,float t){
 if(1 && target && !filled && mask==((1u<<GX_VA_POS)|(1u<<GX_VA_CLR0)|(1u<<GX_VA_TEX0))){
   DDVertex *v=vertices+count;
   float kp=scale(GX_VA_POS),kt=scale(GX_VA_TEX0);
   v->xyz[0]=x*kp;v->xyz[1]=y*kp;v->xyz[2]=z*kp;
   v->rgba[0]=c>>24;v->rgba[1]=c>>16;v->rgba[2]=c>>8;v->rgba[3]=c;
   v->uv[0]=s*kt;v->uv[1]=t*kt;v->normal[0]=v->normal[1]=0;v->normal[2]=1;
   if(++count==target){target=0;consume(&state,vertices,count);}return;
 }
 ddPosition(x,y,z);ddColor(c);ddTex(s,t);
}
