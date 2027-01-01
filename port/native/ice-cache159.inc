#include "ice-types159.h"
#include "eye-slot-plan.inc"
typedef struct{const DDMesh*key,*retired;const void*tex;EyeStore157 s;C3D_BufInfo info;EP157 pts[15];} ICEObj159;
enum{ICE_POOL159=4};static ICEObj159 icePool159[ICE_POOL159];static LightLock iceLock159=1;static unsigned epoch159=1;
static void icePrepare159(const DDMesh*m,const void*t){
 if(!m||!t||m->vertexCount!=233||m->shapeCount!=1||m->groupCount!=1||m->indexCount!=292)return;
 const unsigned char*b=(const void*)m;const DDMeshGroup*g=(const void*)(b+m->groups);const DDMeshVertex*v=(const void*)(b+m->vertices);unsigned first=g->first;
 if(g->count!=291||first>1||g->used!=1)return;const unsigned short*ix=(const void*)(b+m->indices);ix+=first;
 LightLock_Lock(&iceLock159);int free=-1;for(int i=0;i<ICE_POOL159;i++){if(icePool159[i].key==m){LightLock_Unlock(&iceLock159);return;}if(free<0&&!icePool159[i].key&&!icePool159[i].retired)free=i;}
 unsigned sz=eyeBytes157();if(free<0||linearSpaceFree()<8u*1024u*1024u+sz){LightLock_Unlock(&iceLock159);return;}
 ICEObj159*x=&icePool159[free];void*page=linearAlloc(sz);if(!page){LightLock_Unlock(&iceLock159);return;}
 if(!eyePrepare157(&x->s,page,sz,v,ix,epoch159)){linearFree(page);LightLock_Unlock(&iceLock159);return;}
 BufInfo_Init(&x->info);if(BufInfo_Add(&x->info,page,sizeof(*v),6,0x543210u)!=0||R_FAILED(GSPGPU_FlushDataCache(page,sz))){linearFree(page);memset(x,0,sizeof*x);LightLock_Unlock(&iceLock159);return;}
 static const unsigned tr[5]={24,25,28,29,59};
 for(unsigned i=0;i<15;i++){const DDMeshVertex*z=v+ix[3*tr[i/3]+i%3];memcpy(x->pts[i].p,z->pos,12);x->pts[i].u=z->uv[0];x->pts[i].v=z->uv[1];}
 x->tex=t;x->key=m;LightLock_Unlock(&iceLock159);
}
const EP157*ddEyeGet159(const DDMesh*m,const void*raw){const EP157*r=NULL;LightLock_Lock(&iceLock159);for(int i=0;i<ICE_POOL159;i++)if(icePool159[i].key==m&&icePool159[i].tex==raw){r=icePool159[i].pts;break;}LightLock_Unlock(&iceLock159);return r;}
int ddEyeCommit159(const DDMesh*m,const void*raw,const EyeValues157 val[15],DDIceTaken159*out){
 int ok=0;LightLock_Lock(&iceLock159);for(int i=0;i<ICE_POOL159;i++){ICEObj159*x=icePool159+i;if(x->key!=m||x->tex!=raw)continue;EyeLease157 l;
 if(eyeTake157(&x->s,epoch159,val,&l)){uintptr_t lo=(uintptr_t)l.eyes&~(uintptr_t)31u,hi=((uintptr_t)(l.eyes+15)+31u)&~(uintptr_t)31u;
 if(R_SUCCEEDED(GSPGPU_FlushDataCache((void*)lo,hi-lo))){out->info=&x->info;out->index=l.index;ok=1;}}break;}LightLock_Unlock(&iceLock159);return ok;
}
void ddEyeNew159(void){LightLock_Lock(&iceLock159);if(!++epoch159)++epoch159;for(int i=0;i<ICE_POOL159;i++)eyeFreshEpoch157(&icePool159[i].s,epoch159);LightLock_Unlock(&iceLock159);}
void ddEyeDrop159(DDMesh*m){LightLock_Lock(&iceLock159);for(int i=0;i<ICE_POOL159;i++){ICEObj159*x=icePool159+i;if(x->key==m){eyeRetire157(&x->s);x->retired=m;x->key=NULL;break;}}LightLock_Unlock(&iceLock159);}
void ddEyeFreed159(DDMesh*m){LightLock_Lock(&iceLock159);for(int i=0;i<ICE_POOL159;i++){ICEObj159*x=icePool159+i;if(x->retired==m){void*p=eyeRelease157(&x->s,1);if(p)linearFree(p);memset(x,0,sizeof*x);break;}}LightLock_Unlock(&iceLock159);}
void ddEyeAll159(void){LightLock_Lock(&iceLock159);for(int i=0;i<ICE_POOL159;i++){ICEObj159*x=icePool159+i;if(x->s.live)eyeRetire157(&x->s);void*p=eyeRelease157(&x->s,1);if(p)linearFree(p);memset(x,0,sizeof*x);}LightLock_Unlock(&iceLock159);}
