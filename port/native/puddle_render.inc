/* Private P3 full-palette prototype. Actual stage is texture modulation with original primary color.
 * Only accepted source window/viewport/programs listed by ddPuddleRegister. Unqualified OOM,
 * edge and extreme-view cases are not replaced with an approximation. */
#include "puddle_owner.h"
#include "puddle_shader.inc"
extern void *ddClusterArena(unsigned);
extern void ddPuddlePageScopeReset(void),ddPuddleRetirePageSet(void);
extern int ddRasterBandStart(void(*)(void*,unsigned,unsigned),void*,unsigned,unsigned);extern void ddRasterBandWait(void);
static shaderProgram_s ddPuddleProgram;static DVLB_s *ddPuddleDVLB;static int ddPuddleProgramReady;
static int getPuddleProgram(void){
 if(!ddShellBaseProgram||!ddShellBaseProgram->vertexShader)return 0;if(ddPuddleProgramReady)return 1;
 ddPuddleDVLB=DVLB_ParseFile((u32*)ddPuddleShader,sizeof ddPuddleShader);if(!ddPuddleDVLB)return 0;
 if(R_FAILED(shaderProgramInit(&ddPuddleProgram)))goto bad;
 if(R_FAILED(shaderProgramSetVsh(&ddPuddleProgram,&ddPuddleDVLB->DVLE[0])))goto freeprog;
 static const char*const check[]={"projection","palette","modelView","uvScale","uvScale1","uvCross","pixelScale","projectSecond","useMesh","wide","pointSprite","heatClamp","shade","reflection","baseReflection","copyUV","regRGB","regAlpha","vertexMaterial","vertexAmbient","uiThird","uiRows","fogCoord","needNormal","normals"};
 for(unsigned j=0;j<sizeof(check)/sizeof(check[0]);j++){
  int a=shaderInstanceGetUniformLocation(ddShellBaseProgram->vertexShader,check[j]),b=shaderInstanceGetUniformLocation(ddPuddleProgram.vertexShader,check[j]);if(a<0||a!=b)goto freeprog;
 }
 ddPuddleProgramReady=1;return 1;
 freeprog:shaderProgramFree(&ddPuddleProgram);
 bad:DVLB_Free(ddPuddleDVLB);ddPuddleDVLB=NULL;return 0;
}
typedef struct{DDPuddleV vertices[222];DDPuddleRect rectangles[157];uint8_t*atlas;unsigned cap,epoch;uint16_t *codes;unsigned codeCap;DDPuddlePlan plan;} DDPuddleFrame;
static DDPuddleFrame *ddPuddleWork;
unsigned ddPuddleActiveBook;const void*ddPuddleActivePage;
unsigned ddPuddleDraws,ddPuddleFail,ddPuddleOutside,ddPuddleAtBytes,ddPuddleVScratch,ddPuddleEmitSites;
typedef struct{const DDPuddleV*v;const DDPuddleOrigShape*g;const float*srt;DDPuddleStream*src;unsigned cap;int workerCount;unsigned yBand;} DDPuddleJob;
static void ddPuddleWorker(void*opaque,unsigned first,unsigned end){
 DDPuddleJob*j=(DDPuddleJob*)opaque;j->workerCount=(j->yBand?ddPuddleStreamFillY:ddPuddleStreamFillRange)(j->v,j->g->nvertices,j->g->indices,j->g->triangles,j->srt,400,240,16,j->src,j->cap,first,end);
}
unsigned ddPuddleJobs,ddPuddleSyncRefused;
static int ddPuddleFillJoined(const DDPuddleV*v,const DDPuddleOrigShape*g,const float*srt,DDPuddleStream*src,unsigned capacity){
 if(capacity<src->page->bytes||g->triangles<2)return -1;
 /* Independent rectangles of distinct original faces; area is a load estimate only.
    No game state or draw order depends on which worker runs first. */
 unsigned work=0,acc=0,split=0,n=g->triangles,maxFace=0,limit=n,yBand=0;
 for(unsigned i=0;i<n;i++){const DDPuddleRect*r=src->rect+i;if(r->used){unsigned z=(1u+r->x1-r->x0)*(1u+r->y1-r->y0);work+=z;if(z>maxFace)maxFace=z;}}
 if(work>=4096u){for(unsigned i=0;i<n;i++){const DDPuddleRect*r=src->rect+i;if(r->used)acc+=(1u+r->x1-r->x0)*(1u+r->y1-r->y0);if(acc>=work/2){split=i+1;break;}}}
 if(work>=4096 && maxFace*3u>work){
  int byrow[241]={0};for(unsigned i=0;i<n;i++){const DDPuddleRect*r=src->rect+i;if(r->used){int width=1+r->x1-r->x0;
   byrow[r->y0]+=width;byrow[r->y1+1]-=width;}}
  int row=0;acc=0;for(unsigned y=0;y<240;y++){row+=byrow[y];acc+=(unsigned)row;if(acc>=work/2){split=y+1;break;}}limit=240;yBand=1;
 }
 if(!split||split>=limit)return ddPuddleStreamFill(v,g->nvertices,g->indices,n,srt,400,240,16,src,capacity);
 DDPuddleJob job={v,g,srt,src,capacity,-1,yBand};memset(src->out,0,src->page->bytes);
 /* Existing SDK-tested lease refuses Old3DS, unverified CPU, active owner, FP trap,
    or audio-reserved/shared worker. Always join before this local descriptor expires. */
 if(ddRasterBandStart(ddPuddleWorker,&job,split,limit)){
   int a=(yBand?ddPuddleStreamFillY:ddPuddleStreamFillRange)(v,g->nvertices,g->indices,n,srt,400,240,16,src,capacity,0,split);
   ddRasterBandWait();++ddPuddleJobs;if(a<0||job.workerCount<0)return -1;return a+job.workerCount;
 }
 ++ddPuddleSyncRefused;return ddPuddleStreamFillRange(v,g->nvertices,g->indices,n,srt,400,240,16,src,capacity,0,n);
}
#include "puddle_fog_exact.inc"
static int renderPuddleAtlas(const DDMesh*m,unsigned shape,const float(*view)[3][4],unsigned count,const DDState*st){
 if(!m||!(shape==19||shape==20)||!view||!count||!st||st->cull!=2||st->depth[2]!=(shape==20))return -1;
 const DDTextures*t=&ddTextures;const DDImage*A=t->image,*B=t->image+1;if(t->channels!=1||t->lit[0]||t->lit[2]||t->materialReg[0]||t->materialReg[2]||t->indCount!=1||t->count!=1||t->gens!=2||t->envEnabled||!t->copyUV||t->transformed[0]||!t->transformed[1]||
     t->tev[0].coord||t->tev[0].map||t->tev[0].badRGB||t->tev[0].badAlpha||t->swapMode[0]||t->swapTable[0]||memcmp(t->tev[0].rgb,(u8[]){15,8,10,15},4)||memcmp(t->tev[0].alpha,(u8[]){7,4,5,7},4))return -1;
 const DDPuddleOwner*o=ddPuddleFind(m);if(!o||A->data!=o->baseTex.data||B->data!=o->warpTex.data||!A->data||!B->data)return -1;
 /* The CPU fog oracle and atlas use the uncut 400x240 target and default depth transform.
    The generic native window() can offset/scale the original P row for an oversized or partly cropped
    viewport. Do not accidentally claim that case simply because integer samples span the whole target. */
 if(!st->viewportSet||st->projectionType!=0||!width||!height||st->viewport[0]!=0.f||st->viewport[1]!=0.f||
    st->viewport[2]!=(float)width||st->viewport[3]!=(float)height||st->viewport[4]!=0.f||st->viewport[5]!=1.f)return -1;
 if(st->viewportSet){
  unsigned x0,x1,y0,y1;if(!width||!height||!ddRange(st->viewport[0]+.5f,st->viewport[2]+.5f,width,400,&x0,&x1)||!ddRange(st->viewport[1]+.5f,st->viewport[3]+.5f,height,240,&y0,&y1)||x0||y0||x1!=400||y1!=240)return -1;
 }
 if(!ddPuddleWork){ddPuddleWork=calloc(1,sizeof(*ddPuddleWork));if(!ddPuddleWork)return -1;}
 const DDPuddleOrigShape*g=&o->shapes[shape==19];DDPuddleFrame*f=ddPuddleWork;const uint8_t*base=(const uint8_t*)m;
 const DDMeshVertex*original=(const DDMeshVertex*)(base+m->vertices);
 for(unsigned i=0;i<g->nvertices;i++){
  const DDMeshVertex*v=original+g->original[i];double eye[4]={0,0,0,1};
  /* The two matrices enter GX as floats, not a pre-rounded clip vector.
   * Round only at the actual S17.7 sample boundary. Three previously incorrect
   * samples in 39625 witnessed centers were due to an intermediate f32 eye/clip. */
  for(int k=0;k<3;k++){const float*e=(*view)[k];eye[k]=(((double)e[0]*v->pos[0]+(double)e[1]*v->pos[1])+(double)e[2]*v->pos[2])+e[3];}
  for(int k=0;k<4;k++){const float*e=st->projection[k];f->vertices[i].c[k]=(e[0]*eye[0]+e[1]*eye[1])+(e[2]*eye[2]+e[3]);}f->vertices[i].u=v->uv[0];f->vertices[i].v=v->uv[1];
 }
 const float srt[6]={t->uv[1][0],t->uv[1][1],t->uv[1][2],t->uv[1][3],t->uvCross[1][0],t->uvCross[1][1]};DDPuddleAtlas pg;
 if(!f->plan.items){f->plan.items=malloc(4096u*sizeof(DDPuddleSpan));f->plan.cap=f->plan.items?4096:0;}
 int has=ddPuddleStreamRectPlan(f->vertices,g->nvertices,g->indices,g->triangles,srt,400,240,16,f->rectangles,&pg,&f->plan);
 if(has==0){ddPuddleOutside++;return 1;}if(has<0||!pg.bytes||pg.bytes>1048576u){ddPuddleFail++;return -1;}
 if(pg.bytes>f->cap){void*ptr=realloc(f->atlas,pg.bytes);if(!ptr){ddPuddleFail++;return -1;}f->atlas=ptr;f->cap=pg.bytes;}
 DDPuddleStream source={.rect=f->rectangles,.page=&pg,.out=f->atlas,.base=o->basePairs,.warp=o->warpPairs,.coeff=(shape==19?3u:4u)};
 int samples=ddPuddleFillJoined(f->vertices,g,srt,&source,f->cap);if(samples<=0||!getPuddleProgram()){ddPuddleFail++;return -1;}
 DDFog originalFog=ddFogCurrent;int fogMode=ddPuddleFogCodes(f,g,&pg,shape);if(fogMode<0){ddPuddleFail++;return -1;}
 const DDMeshShape*sp=((const DDMeshShape*)(base+m->shapes))+shape;
 const DDMeshGroup*gp=((const DDMeshGroup*)(base+m->groups))+sp->first;unsigned n=3u*g->triangles;
 unsigned vertexOffset=(sizeof(DDMesh)+sizeof(DDMeshShape)+sizeof(DDMeshGroup)+31u)&~31u;
 unsigned indexOffset=vertexOffset+n*sizeof(DDMeshVertex),bytes=indexOffset+n*2;
 DDMesh*expanded=(DDMesh*)ddClusterArena(bytes);if(!expanded){ddPuddleFail++;return -1;}
 *expanded=(DDMesh){1,1,n,n,sizeof(DDMesh),sizeof(DDMesh)+sizeof(DDMeshShape),vertexOffset,indexOffset};
 uint8_t*data=(uint8_t*)expanded;DDMeshShape*sh=(DDMeshShape*)(data+expanded->shapes);DDMeshGroup*rg=(DDMeshGroup*)(data+expanded->groups);
 *sh=*sp;sh->first=0;sh->count=1;*rg=*gp;rg->first=0;rg->count=n;
 DDMeshVertex *vout=(DDMeshVertex*)(data+vertexOffset);uint16_t *ixout=(uint16_t*)(data+indexOffset);
 for(unsigned j=0;j<g->triangles;j++){
  const DDPuddleRect*r=f->rectangles+j;float du=r->used?((int)r->ax-(int)r->x0)/(float)pg.W:0.f;
  float dv=r->used?((int)r->ay-(int)r->y0)/(float)pg.H:0.f;
  for(unsigned k=0;k<3;k++){unsigned ii=3*j+k;vout[ii]=original[g->original[g->indices[ii]]];vout[ii].uv1[0]=du;vout[ii].uv1[1]=dv;ixout[ii]=(uint16_t)ii;}
 }
 DDTextures keep=ddTextures;DDTextures*edit=&ddTextures;
 edit->image[1]=(DDImage){.data=fogMode==2?(const uint8_t*)f->codes:f->atlas,.w=pg.W,.h=pg.H,.fmt=fogMode==2?4:1,.slot=255};
 edit->epoch=0x56000000+(++f->epoch);edit->indCount=0;edit->indirect[0]=0;edit->waveMesh=NULL;edit->sourceMesh=NULL;edit->waveShape=0;
 edit->badGen[0]=edit->badGen[1]=0;edit->transformed[1]=0;edit->envEnabled=DD_ENV_VIEW_SECOND_PROJ;
 edit->tev[0].coord=edit->tev[0].map=1;
 C3D_FVUnifSet(GPU_VERTEX_SHADER,pixelScale,200.f/pg.W,-120.f/pg.H,200.f/pg.W,120.f/pg.H);
 ddPuddlePageScopeReset();ddPuddleActiveBook=(shape==19?2:1)+(fogMode==2?2:0);ddPuddleActivePage=edit->image[1].data;if(fogMode)ddFogCurrent.type=0;ddForgetTev70();C3D_BindProgram(&ddPuddleProgram);int rc=drawMesh(expanded,0,view,count,1);
 ddPuddlePageScopeReset();ddFogCurrent=originalFog;ddPuddleActiveBook=0;ddPuddleActivePage=NULL;ddForgetTev70();C3D_BindProgram(ddShellBaseProgram);ddTextures=keep;
 if(rc){ddPuddleDraws++;ddPuddleAtBytes=pg.bytes;ddPuddleVScratch=bytes;ddPuddleEmitSites=samples;}return rc;
}
void ddPuddleReleaseWorkMemory(void){ddPuddleRetirePageSet();ddPuddleReleaseFogMap();if(ddPuddleWork){free(ddPuddleWork->plan.items);free(ddPuddleWork->codes);free(ddPuddleWork->atlas);free(ddPuddleWork);ddPuddleWork=NULL;}}
static void ddPuddleClearFrame(void){
 if(ddPuddleProgramReady)shaderProgramFree(&ddPuddleProgram);if(ddPuddleDVLB)DVLB_Free(ddPuddleDVLB);ddPuddleDVLB=NULL;ddPuddleProgramReady=0;
 ddPuddleReleaseWorkMemory();
}
