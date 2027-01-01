extern unsigned char ddTailContext92[] __asm__("__C3D_Context");static shaderProgram_s*ddEntryOwner147;static shaderInstance_s*ddEntryVertex147;
#include "rainbow-gx149.h"
#include "rainbow-sampler149.h"
#include "rainbow-row149.h"
static unsigned rbOwnerEpoch;static float rbM[3][3][4];static RBDecoded*rbDecoded;static const uint8_t*rbImg[3];static float rbFixedDL[3][4];
static const DDMesh *rbScopeOwner;
static const DDMesh *rbSurveyOwner;

// Scratch aliases the software fallback only. Each GPU frame still owns its
// vertices and indices, so neither a course change nor an in-flight frame can
// observe another camera's geometry.
typedef struct {float lo[3],hi[3];} RBBox208;
typedef struct {
 DDMeshVertex v[3580];
 RBBox208 boxes[512];
 uint16_t cell[3421],used;
 uint8_t show[512];
} RBStatic208;
_Static_assert(sizeof(RBStatic208)<=sizeof(RBV)*3580,"reuse CPU fallback memory");
static int ready208;
typedef struct {union {RBV vs[3580];RBStatic208 cache208;};RBF faces[3421];uint16_t u[3580],ix[10263],order[3421];uint32_t*page;size_t capacity;unsigned dirty166;} RBWork;
static RBWork*rbWork;
typedef struct {
 unsigned bytes, modelSig, animSig, shapes, vertices, indices;
 unsigned road, roadVertices, roadIndices, faces;
} RBLayout186;
static const RBLayout186 rbFull186={1492704,0x4ea05a29u,0x8eeb09a1u,18,14729,37014,2,3536,10263,3421};
static const RBLayout186 rbLite186={1029280,0xd2e4d7a0u,0x9d4f2897u,12,10616,27510,5,3580,10260,3420};
static const RBLayout186 *rbLayout186;
static int rbMesh186(const DDMesh*m,const RBLayout186*l){
 return l && m->shapeCount==l->shapes && m->groupCount==l->shapes &&
        m->vertexCount==l->vertices && m->indexCount==l->indices;
}
static int rbOrdered(RBWork*f,const DDMesh*m,const uint16_t*ix){
 int lo=65535,hi=-1;for(int i=0;i<rbLayout186->roadIndices;i++){if(ix[i]<lo)lo=ix[i];if(ix[i]>hi)hi=ix[i];}
 if(hi>=m->vertexCount||hi-lo+1!=rbLayout186->roadVertices)return 0;
 for(int i=0;i<rbLayout186->roadVertices;i++)f->u[i]=i+lo;for(int i=0;i<rbLayout186->roadIndices;i++)f->ix[i]=ix[i]-lo;
 return 1;
}
static unsigned rbDim(unsigned n){unsigned k=8;while(k<n)k*=2;return k;}
static int rbPack(RBWork*f,unsigned *width,unsigned *height,int*faces){
 unsigned n=0;*width=*height=0;
 // Stable descending height order, same tie-break by source index.
 uint16_t bins[240]={0};
 for(int i=0;i<rbLayout186->faces;i++)if(f->faces[i].used){
  unsigned h=(unsigned)(f->faces[i].b-f->faces[i].t);
  if(h>=240)return 0;
  ++bins[h];
 }
 for(int i=239;i>=0;i--){unsigned m=bins[i];bins[i]=n;n+=m;}
 for(int i=0;i<rbLayout186->faces;i++)if(f->faces[i].used){
  int h=f->faces[i].b-f->faces[i].t;
  f->order[bins[h]++]=i;
 }
 *faces=n; if(!n)return 1;
 unsigned best=~0u;for(unsigned phase=0;phase<2;phase++){for(unsigned w=phase?*width:256;w<=(phase?*width:1024);w*=2){unsigned x=0,y=0,row=0;
 for(int j=0;j<n;j++){RBF*g=f->faces+f->order[j];unsigned ww=g->r-g->l+1,hh=g->b-g->t+1;if(ww>w){y=2048;break;}if(x+ww>w){y+=row;x=row=0;}if(phase){g->ax=x;g->ay=y;}x+=ww;if(hh>row)row=hh;}
 unsigned h=rbDim(y+row);if(h<=1024&&w*h<best){best=w*h;*width=w;*height=h;}if(phase)break;}if(!*width)return 0;}return 1;
}
static unsigned rbMort(unsigned x,unsigned y){return (x&1)|(y&1)<<1|(x&2)<<1|(y&2)<<2|(x&4)<<2|(y&4)<<3;}
static unsigned rbSig(const void *v,unsigned n){const uint8_t*p=v;unsigned h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
static void rbIdDrop149(void);void ddRBEnd149(void){ready208=0;rbIdDrop149();rbScopeOwner=rbSurveyOwner=NULL;rbLayout186=NULL;if(rbWork){free(rbWork->page);free(rbWork);rbWork=NULL;}free(rbDecoded);rbDecoded=NULL;memset(rbImg,0,sizeof rbImg);}
void ddRBLoad149(const DDMesh*m,const void*src,unsigned size,const void*btk,unsigned blen,const uint8_t*a,const uint8_t*b,const uint8_t*c,const float third[3][4]){
 ddRBEnd149();
 const RBLayout186*l=size==rbLite186.bytes?&rbLite186:&rbFull186;
 if(!m||size!=l->bytes||blen!=608u||!src||!btk||!a||!b||!c||!third||!rbMesh186(m,l)||
    rbSig(src,size)!=l->modelSig||rbSig(btk,blen)!=l->animSig)return;
 const uint8_t*begin=src;uintptr_t start=(uintptr_t)begin;const uint8_t*pages[]={a,b,c};static const unsigned sizes[]={65536u,16384u,32768u};for(unsigned k=0;k<3;k++)if((uintptr_t)pages[k]-start>size-sizes[k])return;
 const DDMeshShape*sh=(const DDMeshShape*)((const uint8_t*)m+m->shapes)+l->road;
 if(sh->first>=l->shapes||sh->count!=1)return;
 const DDMeshGroup*g=(const DDMeshGroup*)((const uint8_t*)m+m->groups)+sh->first;
 if(g->first>m->indexCount-l->roadIndices||g->count!=l->roadIndices||g->kind||g->used!=1)return;
 rbLayout186=l;
 rbWork=calloc(1,sizeof(*rbWork));if(!rbWork||!rbOrdered(rbWork,m,(const uint16_t*)((const uint8_t*)m+m->indices)+g->first)){ddRBEnd149();return;}
 const DDMeshVertex*v=(const DDMeshVertex*)((const uint8_t*)m+m->vertices);for(unsigned i=0;i<rbLayout186->roadVertices;i++){const DDMeshVertex*p=v+rbWork->u[i];if(p->uv1[0]!=0||p->uv1[1]!=0||p->pos[3]!=0){ddRBEnd149();return;}}
 rbDecoded=malloc(sizeof(*rbDecoded));if(!rbDecoded){ddRBEnd149();return;}RBT tex={1,a,b,c};rbDecode(rbDecoded,&tex);memcpy(rbImg,pages,sizeof pages);memcpy(rbFixedDL,third,48);rbSurveyOwner=m;
}
int ddRBOwner149(const DDMesh*m){return m&&m==rbSurveyOwner;}
void ddRBEnter149(const DDMesh*m,const float a[3][4],const float b[3][4]){if(m!=rbSurveyOwner||!m)return;memcpy(rbM[0],a,48);memcpy(rbM[1],b,48);memcpy(rbM[2],rbFixedDL,48);rbScopeOwner=m;}
void ddRBLeave149(void){rbScopeOwner=NULL;}
static unsigned rbW149,rbH149;static void rbFill149(void*arg,unsigned first,unsigned end){ RBWork*f=arg;RBT tex={1,rbImg[0],rbImg[1],rbImg[2]};unsigned w=rbW149,h=rbH149;
 for(unsigned j=first;j<end;j++){int i=f->order[j];RBF*g=f->faces+i;uint16_t*ii=f->ix+3*i;RBV*a=f->vs+ii[0];RBE e;rbEquations(&e,g,a,f->vs+ii[1],f->vs+ii[2]);RBPlane pl;rbPlanes(&pl,&e,g,rbM,1);
 double wa=a->c[3],xm=200*(wa+a->c[0]),ym=120*(wa-a->c[1]);double det=(g->eq[0][0]*xm+g->eq[0][1]*ym)+g->eq[0][2]*wa,sgn=det<0?-1.:1.;
 for(int y=g->t;y<=g->b;y++){int l=g->l,r=g->r;for(int z=0;z<3&&r>=l;z++){const double*q=g->eq[z];double ax=q[0]*sgn,by=(q[1]*(y+.5)+q[2])*sgn+2.*(fabs(q[0])+fabs(q[1]));if(ax*(l+.5)+by>=0&&ax*(r+.5)+by>=0)continue;if(ax*(l+.5)+by<0&&ax*(r+.5)+by<0){r=l-1;break;}double v=-by/ax-.5;if(ax>0)l=(int)ceil(v);else r=(int)floor(v);}
 int destY=(int)h-1-(g->ay+y-g->t);
 unsigned base=((destY>>3)*(w>>3))*64+rbMort(0,destY);
 unsigned line[400];int n=r-l+1;
 if(n>0&&n<=400){
  rbRow149(rbDecoded,&tex,&e,&pl,rbM,l,y,n,line);
  for(int x=l;x<=r;x++){unsigned dx=g->ax+x-g->l;f->page[base+(dx>>3)*64+rbMort(dx,0)]=line[x-l];}
 }else for(int x=l;x<=r;x++){unsigned dx=g->ax+x-g->l;f->page[base+(dx>>3)*64+rbMort(dx,0)]=rbPixelFast(rbDecoded,&tex,&e,&pl,rbM,x,y,pl.stable,NULL);}
 }
 }
}
extern int ddRBIdBegin149(void);extern uint32_t*ddRBIdEnd149(void (*)(void));extern int ddRBIdFree149(void);
static DDMesh*rbIdMesh149;static uint32_t*rbAt149;
typedef struct {uint32_t head[3421],num[3421],next[96000],inX[400],inY[240],outX[400],outY[240];uint8_t vp[3580];} RBGroup;
static RBGroup*rbGrp149;static unsigned rbHits149,rbViews149;
static int rbIdSetup149(const DDMesh*m){
 if(rbIdMesh149&&rbGrp149)return rbIdMesh149->indexCount==rbLayout186->roadIndices;if(!rbGrp149)rbGrp149=malloc(sizeof(*rbGrp149));if(!rbGrp149)return 0;
 for(unsigned x=0;x<400;x++){rbGrp149->inX[x]=(x>>3)*1920+rbMort(0,x);rbGrp149->outX[x]=(x>>3)*64+rbMort(x,0);}
 for(unsigned y=0;y<240;y++){unsigned p=239-y,dy=255-y;rbGrp149->inY[y]=(p>>3)*64+rbMort(p,0);rbGrp149->outY[y]=(dy>>3)*4096+rbMort(0,dy);}

 const uint8_t*base=(const uint8_t*)m;const DDMeshShape*ss=(const DDMeshShape*)(base+m->shapes)+rbLayout186->road;const DDMeshGroup*g=(const DDMeshGroup*)(base+m->groups)+ss->first;
 unsigned n=rbLayout186->roadIndices,off=128+n*sizeof(DDMeshVertex);DDMesh*q=linearAlloc(off+2*n);if(!q)return 0;*q=(DDMesh){1,1,n,n,32,68,128,off};uint8_t*data=(uint8_t*)q;
 DDMeshShape*sh=(DDMeshShape*)(data+32);*sh=*ss;sh->first=0;DDMeshGroup*group=(DDMeshGroup*)(data+68);*group=*g;group->first=0;
 const DDMeshVertex*src=(const DDMeshVertex*)(base+m->vertices);const uint16_t*ix=(const uint16_t*)(base+m->indices)+g->first;DDMeshVertex*dst=(DDMeshVertex*)(data+128);uint16_t*oi=(uint16_t*)(data+off);
 for(unsigned i=0;i<n;i++){unsigned id=1+i/3;dst[i]=src[ix[i]];dst[i].rgba[0]=17*(id&15);dst[i].rgba[1]=17*((id>>4)&15);dst[i].rgba[2]=17*(id>>8);dst[i].rgba[3]=255;oi[i]=i;}
 GSPGPU_FlushDataCache(q,off+2*n);rbIdMesh149=q;return 1;
}
// B166. During GX readback clear the private CPU page, never the
// active texture or the ID readback target. The first ID page after a
// rectangle is cleared in full. ID writes cover only x<400, y<240.
extern void*ddLocalSpanFill(void*,int,size_t);
static void rbClear166(void){
 RBWork*f=rbWork;
 if(!f||!f->page||f->capacity<512u*256u)return;
 unsigned bits=f->dirty166;
 if(bits==~0u)ddLocalSpanFill(f->page,0,512u*256u*4u);
 else while(bits){
  unsigned tileY=__builtin_ctz(bits);
  ddLocalSpanFill(f->page+tileY*4096u,0,400u*8u*4u);
  bits&=bits-1;
 }
 f->dirty166=0;
}
static unsigned rbIdGroup149(RBWork*f,const uint32_t*ids){RBGroup*g=rbGrp149;memset(g->head,0,sizeof g->head);memset(g->num,0,sizeof g->num);unsigned total=0;
 unsigned dirty166=0;for(unsigned y=0;y<240;y++){unsigned before166=total;const uint32_t*col=ids+g->inY[y];unsigned l=0,c=col[g->inX[0]]>>8;for(unsigned x=0;x<=400;x++){
 // The 8 lanes of one native tile are at Morton offsets 0,2,8,10,32,34,40,42.
 // Advance whole tiles only when all 8 visible RGB IDs match the open run.
 unsigned skip164=0;
 if(!(x&7u)&&x<400){
  const uint32_t*p=col+g->inX[x];unsigned k=p[0];
  unsigned diff=(p[2]^k)|(p[8]^k)|(p[10]^k)|
                (p[32]^k)|(p[34]^k)|(p[40]^k)|(p[42]^k);
  if(!(diff>>8)){if((k>>8)==c){x+=7;continue;}skip164=7;}
 }
 unsigned next=x==400?~0u:col[g->inX[x]]>>8;if(next==c)continue;
 if(c){unsigned id=(((c>>16)+8)/17)+(((((c>>8)&255)+8)/17)<<4)+((((c&255)+8)/17)<<8);if(!id||id>rbLayout186->faces)return ~0u;--id;
 RBF*q=f->faces+id;if(!g->head[id]){q->l=l;q->r=x-1;q->t=y;}else{if((int)l<q->l)q->l=l;if((int)x-1>q->r)q->r=x-1;}q->b=y;
 unsigned at=y*400+l,n=x-l;g->next[at]=g->head[id]|(n<<17);g->head[id]=at+1;g->num[id]+=n;total+=n;}l=x;c=next;x+=skip164;}
 if(total!=before166)dirty166|=1u<<((255u-y)>>3);}
 f->dirty166=dirty166;return total;}
static void rbIdProject149(RBWork*f,const DDMeshVertex*v,const float V[3][4],const float P[4][4]){RBGroup*g=rbGrp149;memset(g->vp,0,sizeof g->vp);
 for(unsigned i=0;i<rbLayout186->faces;i++)if(g->head[i])for(unsigned j=0;j<3;j++){unsigned k=f->ix[3*i+j];if(!g->vp[k]){g->vp[k]=1;const DDMeshVertex*a=v+f->u[k];rbVertex(f->vs+k,a->pos,a->uv,V,P,rbM[0]);}}}
static void rbIdEquations(RBF*g,const RBV*a,const RBV*b,const RBV*c){const RBV*v[]={a,b,c};double sc[3][3];
 for(int j=0;j<3;j++){double w=v[j]->c[3];sc[j][0]=200*(w+v[j]->c[0]);sc[j][1]=120*(w-v[j]->c[1]);sc[j][2]=w;}
 for(int j=0;j<3;j++)for(int k=0;k<3;k++){int a=(j+1)%3,b=(j+2)%3,i=(k+1)%3,h=(k+2)%3;g->eq[j][k]=sc[a][i]*sc[b][h]-sc[a][h]*sc[b][i];}}
static void rbIdFill149(void*arg,unsigned start,unsigned end){RBWork*f=arg;RBGroup*g=rbGrp149;RBT tex={1,rbImg[0],rbImg[1],rbImg[2]};
 for(unsigned i=start;i<end;i++){if(!g->num[i])continue;RBF*r=f->faces+i;uint16_t*ii=f->ix+3*i;RBV*a=f->vs+ii[0],*b=f->vs+ii[1],*c=f->vs+ii[2];rbIdEquations(r,a,b,c);RBE e;rbEquations(&e,r,a,b,c);RBPlane pl;rbPlanes(&pl,&e,r,rbM,1);
 unsigned line[400];for(unsigned h=g->head[i];h;){unsigned at=h-1,packed=g->next[at],y=at/400,x=at-400*y,n=packed>>17;h=packed&0x1ffff;
 rbRow149(rbDecoded,&tex,&e,&pl,rbM,x,y,n,line);uint32_t*dst=f->page+g->outY[y];for(unsigned k=0;k<n;k++)dst[g->outX[x+k]]=line[k];}
 }}
static void rbIdDrop149(void){if(!ddRBIdFree149())return;if(rbIdMesh149){linearFree(rbIdMesh149);rbIdMesh149=NULL;}free(rbGrp149);rbGrp149=NULL;}

// Both Rainbow road layouts, single view only. Use the resident position projection
// to generate S,T,Q; v4 carries the animated offset multiplied by Q in the VS.
// Unlike the reference pixel evaluator the warp is sampled at mesh vertices.
static unsigned rbGpu175;

// Group triangles spatially for bounds only. Hash collisions merely enlarge
// a box; we never reorder faces, even on a loop or an overlapping track.
static void bounds208(RBWork *f){
 RBStatic208 *s=&f->cache208;
 uint16_t slots[512]={0};
 s->used=0;
 for(unsigned i=0;i<rbLayout186->faces;i++){
  const uint16_t*ix=f->ix+3*i;
  const float *a=s->v[ix[0]].pos,*b=s->v[ix[1]].pos,*c=s->v[ix[2]].pos;
  unsigned hash=0;
  for(int j=0;j<3;j++){
   float sum=a[j]+b[j]+c[j];
   if(!(sum>=-393216.f && sum<=393216.f)){s->used=0;return;}
   hash=hash*31u+(unsigned)((sum+393216.f)*(1.f/12288.f));
  }
  unsigned h=(hash*2654435761u)>>23;
  // J225. Resolve unrelated spatial keys sharing one slot. The validated
  // sum range above gives a maximum key of 64*(961+31+1), fitting u16.
  // order[] is unused in the direct path; software fallback clears ready208.
  unsigned probes=0;
  while(slots[h]&&f->order[h]!=hash){
   if(++probes>=512){s->used=0;return;}
   h=(h+1)&511;
  }
  int fresh=!slots[h];
  if(fresh){slots[h]=++s->used;f->order[h]=(uint16_t)hash;}
  unsigned k=s->cell[i]=slots[h]-1;
  RBBox208 *r=s->boxes+k;
  for(int j=0;j<3;j++){
   float lo=a[j],hi=a[j];
   if(b[j]<lo)lo=b[j];if(b[j]>hi)hi=b[j];
   if(c[j]<lo)lo=c[j];if(c[j]>hi)hi=c[j];
   if(fresh||r->lo[j]>lo)r->lo[j]=lo;
   if(fresh||r->hi[j]<hi)r->hi[j]=hi;
  }
 }
 // J227. All vertices are bounded by their cells. Validate the tighter
 // per-axis error envelope once before using it for culling. Fall back
 // to the full index stream on invalid coordinates.
 for(unsigned k=0;k<s->used;k++){
  const RBBox208 *box=s->boxes+k;
  for(unsigned j=0;j<3;j++){
   float limit=j==0?25600.f:(j==1?65536.f:40960.f);
   if(!(box->lo[j]>=-limit&&box->hi[j]<=limit)){s->used=0;return;}
  }
 }
 // Each run is at least one triangle; 3421 entries always suffice.
 // Nine low bits name its cell and the upper seven store its length.
 unsigned runs=0;
 for(unsigned start=0;start<rbLayout186->faces;){
  unsigned end=start+1;
  while(end<rbLayout186->faces&&end-start<127&&s->cell[end]==s->cell[start])++end;
  f->order[runs++]=(uint16_t)(s->cell[start]|((end-start)<<9));
  start=end;
 }
}
static unsigned visible208(RBWork *f,uint16_t *out,const float v[3][4],
                           const float p[4][4],const DDMeshGroup *g,unsigned count){
 RBStatic208 *s=&f->cache208;
 // Only the validated static road with palette slot zero and an ordinary
 // centred perspective. Unusual views pass through in full.
 if(!s->used||!count||g->matrices[0]||p[3][0]||p[3][1]||p[3][2]!=-1||p[3][3])return 0;
 for(unsigned i=0;i<3;i++){
  for(unsigned j=0;j<4;j++){
   float cap=j==3?262144.f:2.f;
   if(!(v[i][j]>=-cap&&v[i][j]<=cap))return 0;
  }
 }
 __builtin_memset(s->show,1,s->used);
 for(unsigned axis=0;axis<2;axis++){
  float scale=p[axis][axis];
  if(!(scale>=0.125f&&scale<=6.f)||p[axis][1-axis]||p[axis][2]||p[axis][3])return 0;
  float mag=0;
  for(unsigned j=0;j<4;j++)
   mag+=(__builtin_fabsf(v[2][j])+scale*__builtin_fabsf(v[axis][j]))*(j==3?1.f:(j==0?25600.f:(j==1?65536.f:40960.f)));
  // Outward padding covers the PICA input and dot product rounding.
  float margin=1024.f+0.002f*mag;
  for(int side=0;side<2;side++){
   float q[4];
   for(unsigned j=0;j<4;j++)q[j]=(side?-scale:scale)*v[axis][j]-v[2][j];
   // The extreme corner depends only on the plane, never the box.
   _Static_assert(sizeof(RBBox208)==6*sizeof(float),"box storage");
   unsigned off[3];
   for(unsigned j=0;j<3;j++)off[j]=sizeof(float)*(j+(q[j]<0?0:3));
   const unsigned used=s->used;
   for(unsigned i=0;i<used;i++){

    const RBBox208 *r=s->boxes+i;
    float high=q[3];
    for(unsigned j=0;j<3;j++){
      float x;__builtin_memcpy(&x,(const unsigned char*)r+off[j],4);
      high+=q[j]*x;
    }
    if(high < -margin)s->show[i]=0;
   }
  }
 }
 unsigned n=0;
 const uint16_t *run=f->order;
 for(unsigned i=0;i<rbLayout186->faces;){
  unsigned desc=*run++,cell=desc&511,end=i+(desc>>9);
  if(s->show[cell]){
   unsigned j=i;
   for(;j+1<end;j+=2){
    __builtin_memcpy(out+n,f->ix+3*j,12);n+=6;
   }
   if(j<end){__builtin_memcpy(out+n,f->ix+3*j,6);n+=3;}
  }
  i=end;
 }
 return n>=24?n:0;
}
int ddRainbowPlan175;
static int rbDirect175(const DDMesh*m,const DDMeshShape*rs,const DDMeshGroup*rg,
                       const DDMeshVertex*vv,const float(*view)[3][4],unsigned count){
 RBWork *f=rbWork;
 const unsigned vo=128,io=vo+rbLayout186->roadVertices*sizeof(DDMeshVertex);
 DDMesh*dst=ddClusterArena(io+rbLayout186->roadIndices*2);
 if(!dst)return -1;
 *dst=(DDMesh){1,1,rbLayout186->roadVertices,rbLayout186->roadIndices,32,68,vo,io};
 unsigned char *b=(unsigned char*)dst;
 DDMeshShape*sh=(DDMeshShape*)(b+32);*sh=*rs;sh->first=0;
 DDMeshGroup*g=(DDMeshGroup*)(b+68);*g=*rg;g->first=0;
 // Freeze only the indirect distortion at its first authored phase.
 // rbM[0] remains live, so the projected colour still tracks the camera.
 if(!ready208){
 DDMeshVertex*v=f->cache208.v;
 const float (*w)[4]=rbM[1],(*c)[4]=rbM[2];
 const RBDecoded*d=rbDecoded;
 for(unsigned i=0;i<rbLayout186->roadVertices;i++){
   const DDMeshVertex*src=vv+f->u[i];
   v[i]=*src;
   float u=src->uv[0],t=src->uv[1];
   int x=(int)((w[0][0]*u+w[0][1]*t+w[0][3])*16384.f);
   int y=(int)((w[1][0]*u+w[1][1]*t+w[1][3])*16384.f);
   unsigned a=rbLin(d->warp,x,y,7,127);
   float ds=d->offset164[a][0],dt=d->offset164[a][1];
   v[i].uv[0]=c[0][0]*u+c[0][1]*t+c[0][3]+ds*(1.f/16384.f);
   v[i].uv[1]=c[1][0]*u+c[1][1]*t+c[1][3]+dt*(1.f/16384.f);
   v[i].uv1[0]=ds*(1.f/65536.f);v[i].uv1[1]=dt*(1.f/32768.f);
 }
 bounds208(f);ready208=1;
 }
 memcpy(b+vo,f->cache208.v,io-vo);
 unsigned keep=visible208(f,(uint16_t*)(b+io),view[0],ddCurrentState()->projection,rg,count);
 if(keep){g->count=keep;dst->indexCount=keep;}
 else memcpy(b+io,f->ix,rbLayout186->roadIndices*2);
 DDTextures save=ddTextures;
 DDTextures *e=&ddTextures;
 memset(e,0,sizeof *e);
 e->count=2;e->gens=2;e->epoch=save.epoch;
 e->image[0]=save.image[2];e->image[1]=save.image[0];
 e->image[0].s=e->image[0].t=2;
 e->image[1].s=e->image[1].t=1;
 for(int k=0;k<2;k++)e->image[k].min=e->image[k].mag=1;
 e->envEnabled=DD_ENV_POS_SECOND_PROJ;
 memcpy(e->envRows,rbM[0],32);memcpy(e->uv[1],rbM[0][2],16);
 ddForgetTev70();ddRainbowPlan175=1;
 int ok=drawMesh(dst,0,view,count,1);
 ddRainbowPlan175=0;ddForgetTev70();ddTextures=save;
 if(!ok)return -1;
 rbGpu175++;return 1;
}
static int rbRender(const DDMesh*m,const float(*view)[3][4],unsigned count,const DDState*st){
 const DDTextures*t=&ddTextures;
 if(!rbScopeOwner||m!=rbScopeOwner||!rbMesh186(m,rbLayout186)||!count||t->count!=2||t->gens!=3||t->indCount!=1||t->image[0].fmt||t->image[0].w!=512||t->image[0].h!=256||t->image[1].fmt!=1||t->image[2].fmt!=4||t->image[1].w!=128||t->image[1].h!=128||t->image[2].w!=128||t->image[2].h!=128)return -1;
 if(t->image[0].data!=rbImg[0]||t->image[1].data!=rbImg[1]||t->image[2].data!=rbImg[2]||!rbDecoded||!rbWork||!st->viewportSet||st->projectionType||st->viewport[0]!=0||st->viewport[1]!=0||st->viewport[2]!=(float)width||st->viewport[3]!=(float)height||st->viewport[4]!=0||st->viewport[5]!=1)return -2;
 if(t->tev[0].map!=0||t->tev[0].coord!=0||t->tev[1].map!=2||t->tev[1].coord!=2||t->kColor[0]!=12||t->kColor[1]!=13||t->konst[0]!=0xff969696u||t->konst[1]!=0xffc8c8c8u||
 memcmp(t->tev[0].rgb,(uint8_t[]){15,8,14,15},4)||memcmp(t->tev[1].rgb,(uint8_t[]){2,14,8,0},4)||memcmp(t->tev[1].alpha,(uint8_t[]){5,7,7,7},4)||!getPuddleProgram())return -2;
 const uint8_t*base=(const uint8_t*)m;const DDMeshShape*rs=(const DDMeshShape*)(base+m->shapes)+rbLayout186->road;
 const DDMeshGroup*rg=(const DDMeshGroup*)(base+m->groups)+rs->first;
 if(rs->count!=1||rg->count!=rbLayout186->roadIndices||rg->used!=1||rg->kind)return -3;
 const uint16_t*ix=(const uint16_t*)(base+m->indices)+rg->first;
 const DDMeshVertex*vv=(const DDMeshVertex*)(base+m->vertices);
 RBWork*f=rbWork;
 shaderProgram_s*active;memcpy(&active,ddTailContext92+36,sizeof active);if(!active||active!=ddShellBaseProgram||active!=ddEntryOwner147||active->vertexShader!=ddEntryVertex147||active->geometryShader)return -9;
 if(st->depth[0]==1&&st->depth[1]==3&&st->depth[2]==1&&!st->blend[0]&&st->colorWrite&&
    rbDirect175(m,rs,rg,vv,view,count)>0)return 1;
 ready208=0; // Software fallback reclaims the aliased scratch.
 unsigned w=512,h=256,n=0;DDMesh*expanded=NULL;int originalID=0;
 if(st->depth[0]==1&&st->depth[1]==3&&st->depth[2]==1&&!st->blend[0]&&st->colorWrite&&rbIdSetup149(m)&&ddRBIdBegin149()){
 DDTextures backup=ddTextures;DDFog fg=ddFogCurrent;ddFogCurrent.type=0;memset(&ddTextures,0,sizeof ddTextures);ddTextures.channels=1;ddForgetTev70();
 int ok=drawMesh(rbIdMesh149,0,view,count,1);uint32_t*ids=ddRBIdEnd149(ok?rbClear166:NULL);ddTextures=backup;ddFogCurrent=fg;ddForgetTev70();
 if(ok&&ids){unsigned covered=rbIdGroup149(f,ids);if(covered!=0xffffffff){
 if(!covered)return 1;rbIdProject149(f,vv,view[0],st->projection);if(f->capacity<w*h){void*z=realloc(f->page,w*h*4u);if(!z)goto rectangles149;f->page=z;f->capacity=w*h;ddLocalSpanFill(f->page,0,w*h*4u);}
 unsigned acc=0,split=0;for(int j=0;j+1<rbLayout186->faces;j++){acc+=rbGrp149->num[j];if(acc>=covered/2){split=j+1;break;}}
 if(split&&covered>=16384&&ddRasterBandStart(rbIdFill149,f,split,rbLayout186->faces)){rbIdFill149(f,0,split);ddRasterBandWait();}else rbIdFill149(f,0,rbLayout186->faces);
 ++rbViews149;rbHits149=covered;expanded=(DDMesh*)m;originalID=1;goto prepared149;
 }}}
rectangles149:;
 ++rbRects165;
 for(int i=0;i<rbLayout186->roadVertices;i++){const DDMeshVertex*p=vv+f->u[i];rbVertex(f->vs+i,p->pos,p->uv,view[0],st->projection,rbM[0]);}

 for(int i=0;i<rbLayout186->faces;i++){uint16_t*ii=f->ix+3*i;rbFace(f->faces+i,f->vs+ii[0],f->vs+ii[1],f->vs+ii[2]);}
 int sized;if(!rbPack(f,&w,&h,&sized))return -6;n=sized;if(!n)return 1;
 if(f->capacity<w*h){void*q=realloc(f->page,4u*w*h);if(!q)return -7;f->page=q;f->capacity=w*h;}f->dirty166=~0u;ddLocalSpanFill(f->page,0,4u*w*h);
 rbW149=w;rbH149=h;
 unsigned total=0,cum=0,split=0;for(int j=0;j<n;j++){RBF*g=f->faces+f->order[j];total+=(unsigned)(g->r-g->l+1)*(g->b-g->t+1);}
 for(int j=0;j<n;j++){RBF*g=f->faces+f->order[j];cum+=(unsigned)(g->r-g->l+1)*(g->b-g->t+1);if(cum>=total/2){split=j+1;break;}}
 if(split&&split<(unsigned)n&&total>=16384&&ddRasterBandStart(rbFill149,f,split,n)){rbFill149(f,0,split);ddRasterBandWait();}
 else rbFill149(f,0,n);
 unsigned vertexOffset=128,vc=3*n,indexOffset=vertexOffset+vc*sizeof(DDMeshVertex),bytes=indexOffset+2*vc;
 expanded=ddClusterArena(bytes);if(!expanded)return -8;
 *expanded=(DDMesh){1,1,vc,vc,32,68,vertexOffset,indexOffset};
 // 32+36+32 header is 100 bytes; reserve 128 before vertex data.
 expanded->vertices=128;expanded->indices=128+vc*sizeof(DDMeshVertex);

 uint8_t*raw=(uint8_t*)expanded;DDMeshShape*ss=(DDMeshShape*)(raw+32);*ss=*rs;ss->first=0;
 DDMeshGroup*gg=(DDMeshGroup*)(raw+68);*gg=*rg;gg->first=0;gg->count=vc;DDMeshVertex*dst=(DDMeshVertex*)(raw+expanded->vertices);uint16_t*di=(uint16_t*)(raw+expanded->indices);
 for(int i=0,k=0;i<rbLayout186->faces;i++)if(f->faces[i].used){RBF*g=f->faces+i;for(int j=0;j<3;j++,k++){dst[k]=vv[ix[3*i+j]];dst[k].uv1[0]=(float)(g->ax-g->l)/w;dst[k].uv1[1]=(float)(g->ay-g->t)/h;di[k]=k;}}
prepared149:;
 DDTextures save=ddTextures,*e=&ddTextures;
 e->count=1;e->gens=2;e->image[1]=(DDImage){.data=(const uint8_t*)f->page,.w=w,.h=h,.fmt=6,.slot=255};e->epoch=0x79000000+(++rbOwnerEpoch);
 e->indCount=0;memset(e->indirect,0,sizeof e->indirect);e->waveMesh=e->sourceMesh=NULL;memset(e->badGen,0,sizeof e->badGen);e->envEnabled=DD_ENV_VIEW_SECOND_PROJ;e->transformed[0]=e->transformed[1]=0;e->copyUV=0;e->tev[0]=(DDStage){.coord=1,.map=1};
 C3D_FVUnifSet(GPU_VERTEX_SHADER,pixelScale,200.f/w,-120.f/h,200.f/w,120.f/h);
 ddPuddlePageScopeReset();ddPuddleActiveBook=5;ddPuddleActivePage=e->image[1].data;ddForgetTev70();C3D_BindProgram(&ddPuddleProgram);
 const DDMesh*own=rbScopeOwner;rbScopeOwner=NULL;int rc=drawMesh(expanded,originalID?rbLayout186->road:0,view,count,1);rbScopeOwner=own;ddPuddlePageScopeReset();ddPuddleActiveBook=0;ddPuddleActivePage=NULL;ddForgetTev70();C3D_BindProgram(ddShellBaseProgram);ddTextures=save;
 /* Numerical checks run in separate witness binary; never print or inspect clock here. */
 return rc;
}
