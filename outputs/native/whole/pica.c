// Compile separately from Dolphin headers (different u32 typedef).
#include <citro3d.h>
#include "direct.h"
#include "texture.h"
#include "raster.h"
#include "mesh.h"
extern const DDState *ddCurrentState(void);
static unsigned width,height;
void ddPicaSize(unsigned long size){width=size>>16;height=size&65535;}
static int window(const DDState *s){
    unsigned l=0,t=0,r=240,b=400;
    float nearZ=0,farZ=1;
    if(s->viewportSet){
        const float *v=s->viewport;
        if(!(v[0]>=-0.5f&&v[1]>=-0.5f&&v[2]>0&&v[3]>0&&
             v[0]+v[2]<=width+.5f&&v[1]+v[3]<=height+.5f))return -1;
        if(!ddRange(v[0]+.5f,v[2]+.5f,width,400,&t,&b)||
           !ddRange(v[1]+.5f,v[3]+.5f,height,240,&l,&r))return 0;
        nearZ=v[4];farZ=v[5];
    }
    C3D_SetViewport(l,t,r-l,b-t);
    // C_MTXPerspective projects the near plane to -w, far to 0.
    C3D_DepthMap(true,farZ-nearZ,farZ);
    if(s->clipped){
        const unsigned long *v=s->scissor;
        if(!ddRange(v[0],v[2],width,400,&t,&b)||
           !ddRange(v[1],v[3],height,240,&l,&r))return 0;
        C3D_SetScissor(GPU_SCISSOR_NORMAL,l,t,r,b);
    }else C3D_SetScissor(GPU_SCISSOR_DISABLE,0,0,240,400);
    return 1;
}
_Static_assert(sizeof(DDVertex)==36,"direct vertex stride");
static unsigned remaining;
static int heatClamp,wide,pointSprite,pixelScale;
static int regAlpha,regRGB,baseReflection,copyUV,normals,shade,reflection,needNormal,lamp,diffuse,ambient,material,envS,envT;
static int projection,model,uvScale,useMesh,palette,meshMode;
unsigned ddPicaRejected,ddPicaDrawSerial;
static C3D_FVec row(const float *p){return FVec4_New(p[0],p[1],p[2],p[3]);}
static void setMode(int mode){
    if(meshMode==mode)return;
    meshMode=mode;
    int mesh=mode==1;
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,useMesh,mesh);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,wide,mode>=2);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,pointSprite,mode==3);
    C3D_AttrInfo *attrs=C3D_GetAttrInfo();
    AttrInfo_Init(attrs);
    AttrInfo_AddLoader(attrs,0,GPU_FLOAT,mesh?4:3);
    AttrInfo_AddLoader(attrs,1,GPU_UNSIGNED_BYTE,4);
    AttrInfo_AddLoader(attrs,2,GPU_FLOAT,2);
    if(mode>=2)AttrInfo_AddLoader(attrs,3,GPU_FLOAT,4);
    if(mesh){
        AttrInfo_AddLoader(attrs,3,GPU_FLOAT,3);
        AttrInfo_AddLoader(attrs,4,GPU_FLOAT,2);
    }
}
extern C3D_TexEnv ddFinalStage;
extern unsigned ddStagesUsed;
static int replay;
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
    return s->earlyZ&&s->depth[0]&&s->depth[2]&&s->alphaTest!=0x700;
}
static void depthPass(const DDState *s){
    C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_DepthTest(true,test[s->depth[1]&7],GPU_WRITE_DEPTH);
}
static void pixelState(const DDState *s,int single){
    unsigned write=s->colorWrite?GPU_WRITE_RED|GPU_WRITE_GREEN|GPU_WRITE_BLUE:0;
    if(!replay&&s->alphaWrite&&s->pixelFmt==1)write|=GPU_WRITE_ALPHA;
    if(s->depth[0]&&s->depth[2])write|=GPU_WRITE_DEPTH;
    C3D_DepthTest(s->depth[0],test[s->depth[1]&7],write);
    C3D_AlphaTest(s->alphaTest!=0x700,test[s->alphaTest>>8],s->alphaTest&255);
    static const GPU_BLENDFACTOR src[]={GPU_ZERO,GPU_ONE,GPU_DST_COLOR,GPU_ONE_MINUS_DST_COLOR,
        GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_DST_ALPHA,GPU_ONE_MINUS_DST_ALPHA};
    static const GPU_BLENDFACTOR dst[]={GPU_ZERO,GPU_ONE,GPU_SRC_COLOR,GPU_ONE_MINUS_SRC_COLOR,
        GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_DST_ALPHA,GPU_ONE_MINUS_DST_ALPHA};
    GPU_BLENDFACTOR a=s->blend[0]?src[s->blend[1]&7]:GPU_ONE;
    GPU_BLENDFACTOR b=s->blend[0]?dst[s->blend[2]&7]:GPU_ZERO;
    if(replay){
        C3D_StencilTest(true,GPU_ALWAYS,1,1,1);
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
    C3D_StencilTest(true,GPU_EQUAL,1,1,1);
    C3D_StencilOp(GPU_STENCIL_KEEP,GPU_STENCIL_KEEP,GPU_STENCIL_ZERO);
    C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_ALPHA);
    C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
    fixedAlpha(s->dstAlpha);
}
static void endReplay(void){
    C3D_StencilTest(false,GPU_ALWAYS,0,255,255);
    C3D_StencilOp(GPU_STENCIL_KEEP,GPU_STENCIL_KEEP,GPU_STENCIL_KEEP);
}
#include "shimmer.inc"
static int setup(const DDState *s){
    if(s->blend[0]>3||s->alphaTest>=0x800||s->cull>3){++ddPicaRejected;return -1;}
    if(s->cull==3)return 0;
    int visible=window(s);
    if(visible<0)++ddPicaRejected;
    if(visible<=0)return visible;
    // GX front faces are clockwise. The screen quarter-turn preserves winding.
    C3D_CullFace(s->cull==1?GPU_CULL_BACK_CCW:s->cull==2?GPU_CULL_FRONT_CCW:GPU_CULL_NONE);
    if(!ddTextureApply(uvScale)){++ddPicaRejected;return -1;}
    C3D_Mtx p;
    for(int i=0;i<4;i++)p.r[i]=row(s->projection[i]);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,projection,&p);
    // Only overwrite fragment alpha when RGB and coverage are independent
    // of it and stage 5 is spare. Otherwise remember passing fragments.
    int force=s->dstEnabled&&s->alphaWrite&&s->pixelFmt==1;
    int source=s->blend[0]==1&&((s->blend[1]&6)==4||(s->blend[2]&6)==4);
    int single=force&&!source&&s->alphaTest==0x700&&s->blend[0]!=2&&ddStagesUsed<6;
    replay=force&&!single;
    pixelState(s,single);
    return 1;
}
static void rgba(int id,unsigned c){
    C3D_FVUnifSet(GPU_VERTEX_SHADER,id,(c&255)/255.f,((c>>8)&255)/255.f,((c>>16)&255)/255.f,(c>>24)/255.f);
}
static int lighting(const DDState *s){
    const DDTextures *t=&ddTextures;
    // Shadow volumes update only alpha and can inherit unrelated RGB lights.
    int alpha=t->channels&&!t->lit[2]&&t->materialReg[2];
    int rgb=t->channels&&!t->lit[0]&&t->materialReg[0];
    int lit=t->channels&&t->lit[0]&&(s->colorWrite||!alpha),env=t->envEnabled;
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,regAlpha,alpha);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,regRGB,rgb);
    if(alpha||rgb||lit)rgba(material,t->material[0]);
    if(lit){
        unsigned mask=t->lightMask[0];
        if(!t->materialReg[0]||t->ambientVertex[0]||t->diffuse[0]!=2||
           (mask&(mask-1))||t->attenuation[0]==0)return -1;
        const DDLight *l=ddLights+(mask?__builtin_ctz(mask):0);
        if(mask&&t->attenuation[0]==1&&l->rgba&&
           (l->a[0]!=1||l->a[1]||l->a[2]||l->k[0]!=1||l->k[1]||l->k[2]))return -1;
        C3D_FVUnifSet(GPU_VERTEX_SHADER,lamp,l->pos[0],l->pos[1],l->pos[2],1);
        rgba(diffuse,mask?l->rgba:0);
        rgba(ambient,t->ambient[0]);
    }
    if(env){
        *C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,envS,1)=row(t->envRows[0]);
        *C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,envT,1)=row(t->envRows[1]);
    }
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,shade,lit);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,reflection,env&&ddEnvUnit(env)==1);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,baseReflection,env&&ddEnvUnit(env)==0);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,copyUV,t->copyUV);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,needNormal,lit||env);
    return lit||env;
}
static int drawMesh(const DDMesh *mesh,unsigned shape,const float (*view)[3][4],unsigned count,int simple){
    const DDState *s=ddCurrentState();
    if(!mesh||shape>=mesh->shapeCount||!view||!s)return 0;
    if(ddTextures.indCount){
        if(!ddTextures.waveMesh||ddTextures.sourceMesh!=mesh||ddTextures.waveShape!=shape){
            ddPicaRejected++;return 0;
        }
        mesh=ddTextures.waveMesh;shape=0;
    }
    const uint8_t *base=(const uint8_t*)mesh;
    const DDMeshShape *range=(const DDMeshShape*)(base+mesh->shapes)+shape;
    const DDMeshGroup *groups=(const DDMeshGroup*)(base+mesh->groups)+range->first;
    const uint16_t *indices=(const uint16_t*)(base+mesh->indices);
    for(unsigned j=0;j<range->count;j++){
        const DDMeshGroup *g=groups+j;
        if(simple){if(g->used!=1)return 0;}
        else for(unsigned k=0;k<10;k++)if((g->used&(1u<<k))&&g->matrices[k]>=count)return 0;
    }
    const float (*normalView)[3][3]=ddNormals;
    ddNormals=NULL;
    int lit=lighting(s);
    if(lit<0){ddPicaRejected++;return 0;}
    int ready=setup(s);
    if(ready<=0)return ready==0;
    ++ddPicaDrawSerial;
    setMode(1);
    C3D_BufInfo *buf=C3D_GetBufInfo();
    BufInfo_Init(buf);
    if(BufInfo_Add(buf,base+mesh->vertices,sizeof(DDMeshVertex),5,0x43210)<0){if(replay)endReplay();return 0;}
    for(unsigned j=0;j<range->count;j++){
        const DDMeshGroup *g=groups+j;
        unsigned mask=g->used;
        while(mask){
            unsigned k=__builtin_ctz(mask);
            const float (*m)[4]=view[simple?0:g->matrices[k]];
            C3D_FVec *dst=C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,palette+3*k,3);
            for(unsigned r=0;r<3;r++)dst[r]=row(m[r]);
            if(lit){
                const float (*n)[3]=simple?ddSimpleNormal:normalView?normalView[g->matrices[k]]:NULL;
                C3D_FVec *rows=C3D_FVUnifWritePtr(GPU_VERTEX_SHADER,normals+3*k,3);
                for(unsigned r=0;r<3;r++){
                    const float *v=n?n[r]:m[r];
                    rows[r]=FVec4_New(v[0],v[1],v[2],0);
                }
            }
            mask&=mask-1;
        }
        C3D_DrawElements(GPU_TRIANGLES,g->count,C3D_UNSIGNED_SHORT,indices+g->first);
        if(replay){
            alphaPass(s);
            C3D_DrawElements(GPU_TRIANGLES,g->count,C3D_UNSIGNED_SHORT,indices+g->first);
            endReplay();
        }
        if(earlyWrite(s)){
            depthPass(s);
            C3D_DrawElements(GPU_TRIANGLES,g->count,C3D_UNSIGNED_SHORT,indices+g->first);
        }
        if((replay||earlyWrite(s))&&j+1<range->count){
            if(replay)C3D_SetTexEnv(5,&ddFinalStage);
            pixelState(s,0);
        }
    }
    return 1;
}
int ddDrawShape(const DDMesh *mesh,unsigned shape,const float (*view)[3][4],unsigned count){
    return drawMesh(mesh,shape,view,count,0);
}
extern const float (*ddSimpleView(void))[3][4];
int ddDrawSimple(const DDMesh *mesh,unsigned shape){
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
static void drawArrays(const DDState *s,unsigned n){
    if(s->primitive==0x80){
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
    if(BufInfo_Add(buf,quads.vertices,sizeof(DDMeshVertex),5,0x43210)<0){
        ++ddPicaRejected;
        if(replay)endReplay();
        return;
    }
    ++ddPicaDrawSerial;
    ++ddParticleDraws;
    C3D_DrawElements(GPU_TRIANGLES,n*6,C3D_UNSIGNED_SHORT,quads.indices);
    if(replay){
        alphaPass(&quads.state);
        C3D_DrawElements(GPU_TRIANGLES,n*6,C3D_UNSIGNED_SHORT,quads.indices);
        endReplay();
    }
}
static int queueParticle(const DDState *s,const DDVertex *v,unsigned n){
    if(!ddParticleActive||s->primitive!=0x80||n!=4||earlyWrite(s)||
       (s->blend[0]&&(s->blend[1]>=6||s->blend[2]>=6))||ddTextures.envEnabled)return 0;
    int tint=vertexTint();
    if(tint)quads.textures.reg[1]=ddTextures.reg[1];
    if(quads.count&&(__builtin_memcmp(s->projection,quads.state.projection,sizeof(*s)-sizeof(s->pos))||
                    __builtin_memcmp(&quads.textures,&ddTextures,sizeof ddTextures)))
        ddFlushParticles();
    unsigned bytes=4*sizeof(DDMeshVertex)+(quads.count?0:60*sizeof(uint16_t));
    if(bytes>remaining*sizeof(DDVertex))return 0;
    DDVertex input[4];
    __builtin_memcpy(input,v,sizeof input);
    if(!quads.count){
        ddParticleTint=tint;
        int ready=setup(s);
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
        quads.indices=ddClusterArena(bytes);
        quads.vertices=(DDMeshVertex*)(quads.indices+60);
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
    for(unsigned i=0;i<6;i++)quads.indices[6*k+i]=4*k+fan[i];
    ++ddParticleQuads;
    if(quads.count==10)ddFlushParticles();
    return 1;
}

static void submit(const DDState *s,const DDVertex *v,unsigned n){
    if(queueParticle(s,v,n))return;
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
    if(setup(s)<=0)return;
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
    }else slot=BufInfo_Add(buf,v,sizeof(*v),3,0x210);
    if(slot<0){if(replay)endReplay();goto reject;}
    ++ddPicaDrawSerial;
    C3D_Mtx m;
    for(int i=0;i<3;i++)m.r[i]=row(s->pos[i]);
    m.r[3]=FVec4_New(0,0,0,1);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,model,&m);
    drawArrays(s,n);
    if(replay){
        alphaPass(s);
        drawArrays(s,n);
        endReplay();
    }
    if(earlyWrite(s)){
        depthPass(s);
        drawArrays(s,n);
    }
    // Keep submitted vertices immutable until the frame fence.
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
void *ddClusterArena(unsigned bytes){
    if(!ddCurrentState()||!frameEnd||!bytes||bytes>remaining*sizeof(DDVertex))return NULL;
    unsigned used=(bytes+sizeof(DDVertex)-1)/sizeof(DDVertex);
    DDVertex *out=frameEnd-remaining;
    remaining-=used;
    ddBind(submit,out+used,remaining);
    return out;
}

// Caller owns a fresh linear arena for each in-flight frame and an active target.
bool ddPicaBegin(shaderProgram_s *program,DDVertex *arena,unsigned count){
    ddBind(NULL,NULL,0);
    if(!program||!program->vertexShader||!arena||!count)return false;
    projection=shaderInstanceGetUniformLocation(program->vertexShader,"projection");
    model=shaderInstanceGetUniformLocation(program->vertexShader,"modelView");
    uvScale=shaderInstanceGetUniformLocation(program->vertexShader,"uvScale");
    useMesh=shaderInstanceGetUniformLocation(program->vertexShader,"useMesh");
    palette=shaderInstanceGetUniformLocation(program->vertexShader,"palette");
    #define LOCATION(x) x=shaderInstanceGetUniformLocation(program->vertexShader,#x);if(x<0)return false
    LOCATION(heatClamp);LOCATION(wide);LOCATION(pointSprite);LOCATION(pixelScale);
    LOCATION(regAlpha);LOCATION(regRGB);LOCATION(baseReflection);LOCATION(copyUV);LOCATION(normals);LOCATION(shade);LOCATION(reflection);LOCATION(needNormal);
    LOCATION(lamp);LOCATION(diffuse);LOCATION(ambient);LOCATION(material);LOCATION(envS);LOCATION(envT);
    #undef LOCATION
    if(heatClamp<104||wide<104||pointSprite<104||pixelScale>=96||regAlpha<104||regRGB<104||baseReflection<104||copyUV<104||normals+30>96||shade<104||reflection<104||needNormal<104)return false;
    if(shaderInstanceGetUniformLocation(program->vertexShader,"uvScale1")!=uvScale+1)return false;
    if(shaderInstanceGetUniformLocation(program->vertexShader,"uvCross")!=uvScale+2)return false;
    if(projection<0||model<0||uvScale<0||useMesh<0x68||useMesh>=0x78||palette<0||palette+30>96)return false;
    heatUsed=0;
    ddTextureBegin();
    C3D_BindProgram(program);
    meshMode=-1;
    setMode(0);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);
    for(int i=0;i<6;i++)C3D_TexEnvInit(C3D_GetTexEnv(i));
    C3D_TexEnvSrc(C3D_GetTexEnv(0),C3D_Both,GPU_PRIMARY_COLOR,0,0);
    frameEnd=arena+count;
    remaining=count;
    ddBind(submit,arena,count);
    return true;
}
