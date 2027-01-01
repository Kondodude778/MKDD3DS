/* Native-independent, caller owns linear allocation and real GPU fences. No locks/thread scheduling are introduced here. Mirrors 233-vertex authenticated stock mesh. */
enum { EyeVert157=233, EyeTri157=97, EyeN157=291, EyeD157=15, EyeSlots157=16 };
typedef struct{
    unsigned char *data;unsigned cursor,cold_epoch,live,retiring,last_retired_epoch;
} EyeStore157;
/* EyeValues157 is shared with the math/renderer through ice-types159.h. */
typedef struct{DDMeshVertex*body,*eyes;const unsigned short*index;unsigned slot;} EyeLease157;
static unsigned eyeIBase157(void){return ((EyeVert157+EyeD157*EyeSlots157)*sizeof(DDMeshVertex)+31u)&~31u;}
static unsigned eyeIStride157(void){return ((EyeN157*2u)+31u)&~31u;}
static unsigned eyeBytes157(void){return eyeIBase157()+eyeIStride157()*EyeSlots157;}
static int eyePrepare157(EyeStore157*h,void*dst,unsigned capacity,const DDMeshVertex*v,const unsigned short*ix,unsigned currentEpoch){
 if(!h||!dst||!v||!ix||h->live||h->retiring||capacity<eyeBytes157()||((uintptr_t)dst&31))return 0;
 for(unsigned j=0;j<EyeVert157;j++){unsigned w;memcpy(&w,v[j].pos+3,4);if(w||v[j].rgba[3]!=255)return 0;}
 for(unsigned j=0;j<EyeN157;j++)if(ix[j]>=EyeVert157)return 0;
 DDMeshVertex*vertices=dst;
 for(unsigned j=0;j<EyeVert157;j++){vertices[j]=v[j];vertices[j].rgba[3]=0;}
 static const unsigned tri[5]={24,25,28,29,59};
 for(unsigned k=0;k<EyeSlots157;k++){unsigned short*idx=(void*)((unsigned char*)dst+eyeIBase157()+k*eyeIStride157());memcpy(idx,ix,EyeN157*2u);
  for(unsigned j=0;j<5;j++)for(unsigned c=0;c<3;c++){unsigned at=3*tri[j]+c,vi=EyeVert157+EyeD157*k+3*j+c;idx[at]=vi;vertices[vi]=v[ix[at]];vertices[vi].rgba[3]=255;}}
 h->data=dst;h->cold_epoch=currentEpoch;h->cursor=0;h->live=1;return 1;
}
/* Invoke only once per successfully acquired, RETIRED previous GPU queue; not every ddStartFrame invocation. */
static void eyeFreshEpoch157(EyeStore157*h,unsigned next){if(h&&h->live&&h->cold_epoch!=next){h->cold_epoch=next;h->cursor=0;}}
static int eyeTake157(EyeStore157*h,unsigned epoch,const EyeValues157 vv[EyeD157],EyeLease157*out){
 if(!h||!h->live||h->retiring||!out||!vv||epoch!=h->cold_epoch||h->cursor>=EyeSlots157)return 0;
 for(unsigned i=0;i<EyeD157;i++){const EyeValues157*v=vv+i;if(!(v->u>=-32&&v->u<=32&&v->v>=-32&&v->v<=32&&v->relativeW>-.25f&&v->relativeW<.25f))return 0;}
 unsigned k=h->cursor++;DDMeshVertex*base=(void*)h->data,*x=base+EyeVert157+EyeD157*k;
 for(unsigned j=0;j<EyeD157;j++){x[j].pos[3]=vv[j].relativeW;x[j].uv[0]=x[j].uv1[0]=vv[j].u;x[j].uv[1]=x[j].uv1[1]=vv[j].v;}
 out->body=base;out->eyes=x;out->index=(const void*)(h->data+eyeIBase157()+k*eyeIStride157());out->slot=k;return 1;
}
static void eyeRetire157(EyeStore157*h){if(h&&h->live){h->live=0;h->retiring=1;h->last_retired_epoch=h->cold_epoch;}}
/* Caller MUST supply the genuine mesh-free callback or post-queue cleanup, not an elapsed clock. */
static unsigned char*eyeRelease157(EyeStore157*h,int safe){if(!h||!h->retiring||!safe)return NULL;unsigned char*p=h->data;memset(h,0,sizeof*h);return p;}
