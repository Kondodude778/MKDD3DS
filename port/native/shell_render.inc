#include "dd_shell_mesh_field.inc"
#include "dd_shell_type11.inc"
#include "dd_shell_differed.inc"
const DDMesh*ddShellOwner;
unsigned ddShellShape,ddShellReady,ddShellClamp;float ddShellRaw[3][4];
#include "shell_shader.inc"
static shaderProgram_s *ddShellBaseProgram,ddShellProgram;
static DVLB_s*ddShellDVLB;static int ddShellInitialized;
static int getShellProgram(void){
 if(!ddShellBaseProgram||!ddShellBaseProgram->vertexShader)return 0;
 if(ddShellInitialized)return 1;
 ddShellDVLB=DVLB_ParseFile((u32*)shellShader,sizeof shellShader);if(!ddShellDVLB)return 0;
 if(R_FAILED(shaderProgramInit(&ddShellProgram))){DVLB_Free(ddShellDVLB);ddShellDVLB=0;return 0;}
 if(R_FAILED(shaderProgramSetVsh(&ddShellProgram,&ddShellDVLB->DVLE[0]))){shaderProgramFree(&ddShellProgram);DVLB_Free(ddShellDVLB);ddShellDVLB=0;return 0;}
 static const char *const used[]={"projection","modelView","palette","normals","pixelScale","uvScale","uvScale1","uvCross","projectSecond","useMesh","wide","pointSprite","heatClamp","shade","baseReflection","copyUV","regRGB","regAlpha","vertexMaterial","vertexAmbient","uiThird","uiRows","fogCoord","needNormal","lamp","diffuse","ambient","material","envS","envT","reflection"};
 for(unsigned j=0;j<sizeof used/sizeof *used;j++){int a=shaderInstanceGetUniformLocation(ddShellBaseProgram->vertexShader,used[j]);int b=shaderInstanceGetUniformLocation(ddShellProgram.vertexShader,used[j]);if(a<0||b!=a){shaderProgramFree(&ddShellProgram);DVLB_Free(ddShellDVLB);ddShellDVLB=0;return 0;}}
 ddShellInitialized=1;return 1;
}
const unsigned char *ddShellPackedSource;static unsigned shellEpoch=0x45000000u;
unsigned ddShellDraws,ddShellEmpty,ddShellPixels,ddShellFailures,ddShellLastBox[4];
typedef struct{DDImage warp,shine;uint16_t pair[64*128];uint8_t ref[4096],flat[64*128];ShellSparse sparse;} ShellBank;
static ShellBank *banks[2];static unsigned bankCursor;
static int renderShell(const DDMesh*m,unsigned shape,const float(*view)[3][4],unsigned count,const DDState*st,int simple){
 DDTextures *t=&ddTextures;const DDImage*u=t->image,*r=t->image+1,*b=t->image+2;
 if(!u->data||!r->data||!b->data||u->w!=64||u->h!=b->h||b->w!=64||(b->h!=64&&b->h!=128)||
   (b->fmt!=0&&b->fmt!=3)||r->fmt!=0||r->w!=64||r->h!=64||b->s!=2||b->t!=2||r->s||r->t||
   b->min!=1||b->mag!=1||r->min!=1||r->mag!=1||t->swapMode[0]||t->swapMode[1]||t->swapTable[0]||
   (t->reg[1]&0xffffffu)||t->negative[1][0]>=255||t->negative[1][1]>=255||t->negative[1][2]>=255||!(t->reg[1]>>24)||(t->reg[1]>>24)==255||t->transformed[0]||!view)return -1;
 unsigned l=0,rr=400,top=0,bot=240;if(st->viewportSet){
  unsigned x0,x1,y0,y1;
  if(!width||!height||!ddRange(st->viewport[0]+.5f,st->viewport[2]+.5f,width,400,&x0,&x1)||
     !ddRange(st->viewport[1]+.5f,st->viewport[3]+.5f,height,240,&y0,&y1))return -1;
  l=400-x1;rr=400-x0;top=240-y1;bot=240-y0;
 }
 ShellBank*k=0;for(int i=0;i<2;i++){
  ShellBank*v=banks[i];if(v&&b->assetId&&r->assetId&&v->warp.assetId==b->assetId&&v->shine.assetId==r->assetId&&
    v->warp.data==b->data&&v->shine.data==r->data&&v->warp.fmt==b->fmt&&v->warp.h==b->h){k=v;break;}
 }
 if(!k){unsigned ix=bankCursor++&1;k=banks[ix];if(!k){k=calloc(1,sizeof *k);if(!k)return -1;banks[ix]=k;}
  if(!ddShellPrepare(b->data,b->fmt,b->w,b->h,r->data,k->pair,k->ref,k->flat))return -1;ddShellSparseBegin(&k->sparse,k->ref);k->warp=*b;k->shine=*r;
 }
 if(k->sparse.prepared<64)ddShellSparseAdvance(&k->sparse,8);
 ShellPage pg;int ok=buildShellField(m,shape,*view,st->projection,ddShellRaw,l,top,rr-l,bot-top,b->h,k->pair,&k->sparse,k->flat,&pg);
 if(ok==2){ddShellEmpty++;return 1;}if(!ok){ddShellFailures++;return -1;}
 if(!getShellProgram())return -1;
 DDTextures old=*t;ddShellPackedSource=pg.bytes;
 t->image[1]=(DDImage){.data=pg.bytes,.w=pg.W,.h=pg.H,.fmt=1,.s=0,.t=0,.mag=0,.min=0,.slot=255};
 t->epoch=++shellEpoch;t->indCount=0;t->indirect[0]=t->indirect[1]=0;t->envEnabled=DD_ENV_VIEW_SECOND_PROJ;
 t->badGen[0]=t->badGen[1]=0;t->transformed[1]=0;t->tev[0].rgb[3]=15;
 t->tev[0].badRGB=t->tev[1].badRGB=t->tev[0].badAlpha=t->tev[1].badAlpha=0;
 if(t->negative[1][0]||t->negative[1][1]||t->negative[1][2])t->tev[0].badRGB=ddShellClamp?80:79;
 float X=.5f*(rr-l),Y=.5f*(bot-top);
 C3D_FVUnifSet(GPU_VERTEX_SHADER,pixelScale,X/pg.W,-Y/pg.H,(l+X-pg.left)/pg.W,(top+Y-pg.top)/pg.H);
 ddForgetTev70();C3D_BindProgram(&ddShellProgram);int res=drawMesh(m,shape,view,count,simple);
 ddForgetTev70();C3D_BindProgram(ddShellBaseProgram);*t=old;ddShellPackedSource=0;
 if(res){ddShellDraws++;ddShellPixels+=pg.fragments;ddShellLastBox[0]=pg.left;ddShellLastBox[1]=pg.top;ddShellLastBox[2]=pg.cropW;ddShellLastBox[3]=pg.cropH;}else ddShellFailures++;
 return res;
}

// J182b. Only authenticated simple shells can enter here. Retain the
// original mesh and diffuse/shine maps if the screen-space bump pass is
// unavailable. The normal texture path already supplies the two env rows.
// Keep the shared material intact, including when a sampler fails.
unsigned ddShellDirect182;
static __attribute__((noinline)) int shellDirect182(const DDMesh*m,unsigned shape,
        const float(*view)[3][4],unsigned count,int simple){
    DDTextures *t=&ddTextures;
    if(t->indCount!=1||t->count!=2||t->gens!=2||t->envEnabled!=DD_ENV_WORLD_SECOND||
       t->sourceMesh!=m||t->waveMesh||!t->image[0].data||!t->image[1].data||
       t->swapTable[0]||t->swapMode[0]||t->swapMode[1])return 0;
    DDTextures saved=*t;
    t->indCount=0;t->indirect[0]=t->indirect[1]=0;
    t->badGen[0]=t->badGen[1]=0;
    t->tev[0].rgb[3]=15;
    t->tev[0].badRGB=t->tev[1].badRGB=t->tev[0].badAlpha=t->tev[1].badAlpha=0;
    // J232. Lights in Mushroom City can set a positive per-channel C0.
    // Signed components are split by GXSetTevColorS10, never both signs in one lane.
    if(t->negative[1][0]||t->negative[1][1]||t->negative[1][2])
        t->tev[0].badRGB=ddShellClamp?80:79;
    else if(t->reg[1]&0xffffffu)t->tev[0].badRGB=80;
    ddForgetTev70();
    int ok=drawMesh(m,shape,view,count,simple);
    ddForgetTev70();*t=saved;
    if(ok)++ddShellDirect182;
    return ok;
}

static void ddPuddleClearFrame(void);
void ddRetireShellScratch(void){
 ddPuddleClearFrame();
 if(ddShellInitialized)shaderProgramFree(&ddShellProgram);if(ddShellDVLB)DVLB_Free(ddShellDVLB);ddShellDVLB=0;ddShellInitialized=0;ddShellBaseProgram=0;
 for(unsigned i=0;i<2;i++){free(banks[i]);banks[i]=0;}bankCursor=0;
 free(scratch.input);free(scratch.pos);free(scratch.attr);free(scratch.ix);
 free(scratch.page);free(scratch.tri);free(scratch.row);memset(&scratch,0,sizeof scratch);
 ddShellReady=0;ddShellOwner=0;
}
