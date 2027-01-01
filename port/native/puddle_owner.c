#include <3ds.h>
#include <stdlib.h>
#include <string.h>
#include "puddle_owner.h"
static LightLock mut=1;
static DDPuddleOwner*owners;static unsigned activeOwners;
extern void ddPuddleReleaseWorkMemory(void);
static unsigned sig(const uint8_t*p,unsigned n){unsigned h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
void ddPuddleRegister(const void*src,unsigned cap,DDMesh*m,const DDMaterials*t){
 if(!src||!m||!t||cap<768288||t->count!=21||t->textures!=42||m->shapeCount!=21)return;
 const uint8_t*b=src;
 if(b[8]!=0||(((unsigned)b[9]<<16)|((unsigned)b[10]<<8)|b[11])!=768288||memcmp(b,"J3D2bmd3",8))return;
 for(unsigned j=0;j<2;j++){const DDMaterial *v=t->items+12+j;
  if(v->shape!=(j?19:20)||v->count!=1||v->gens!=2||v->indirect!=1||v->tex[0]!=28||v->tex[1]!=29||v->cull!=2||
     memcmp(v->gen[0],(uint8_t[]){1,4,60,255},4)||memcmp(v->gen[1],(uint8_t[]){1,4,33,255},4))return;
 }
 if(sig(src,768288)!=0xe8145277u)return;
 const DDImage*A=t->images+28,*B=t->images+29;
 if(!A->data||!B->data||A->fmt!=0||B->fmt!=1||A->w!=128||A->h!=128||B->w!=64||B->h!=64||A->s!=1||A->t!=1||B->s!=1||B->t!=1||
    A->min!=1||A->mag!=1||B->min!=1||B->mag!=1||A->mip||B->mip)return;
 DDPuddleOwner*owner=calloc(1,sizeof(*owner));if(!owner)return;
 const uint8_t*mem=(const uint8_t*)m;const DDMeshShape*shape=(const DDMeshShape*)(mem+m->shapes);const DDMeshGroup*gp=(const DDMeshGroup*)(mem+m->groups);const uint16_t*ix=(const uint16_t*)(mem+m->indices);
 for(unsigned k=0;k<2;k++){
  DDPuddleOrigShape*o=owner->shapes+k;o->shape=k?19:20;const DDMeshShape*s=shape+o->shape;
  if(s->count!=1||s->first>=m->groupCount)goto fail;
  const DDMeshGroup*g=gp+s->first;o->triangles=k?48:157;
  if(g->used!=1||g->count!=3u*o->triangles||g->first>m->indexCount||g->count>m->indexCount-g->first)goto fail;
  for(unsigned j=0;j<g->count;j++){unsigned id=ix[g->first+j],a=0;if(id>=m->vertexCount)goto fail;
   while(a<o->nvertices&&o->original[a]!=id)a++;
   if(a==o->nvertices){if(a>=222)goto fail;o->original[o->nvertices++]=id;}o->indices[j]=a;
  }
  if(o->nvertices!=(k?53:222))goto fail;
 }
 owner->mesh=m;owner->baseTex=*A;owner->warpTex=*B;ddPuddlePrepare(owner->basePairs,A->data,7,1);ddPuddlePrepare(owner->warpPairs,B->data,6,0);
 LightLock_Lock(&mut);owner->next=owners;owners=owner;__atomic_add_fetch(&activeOwners,1,__ATOMIC_RELEASE);LightLock_Unlock(&mut);return;
 fail:free(owner);
}
const DDPuddleOwner *ddPuddleFind(const DDMesh*m){
 /* GPU submissions and the original final linearFree/ReleaseMeshes occur on
  * the frame owner; loader can only append under lock. Never free on a loader. */
 if(!__atomic_load_n(&activeOwners,__ATOMIC_ACQUIRE))return NULL;
 LightLock_Lock(&mut);DDPuddleOwner*p=owners;while(p&&p->mesh!=m)p=p->next;LightLock_Unlock(&mut);return p;
}
void ddPuddleReleaseSource(const DDMesh*m){
 if(!__atomic_load_n(&activeOwners,__ATOMIC_ACQUIRE))return;
 LightLock_Lock(&mut);DDPuddleOwner**p=&owners,*old=0;while(*p&&(*p)->mesh!=m)p=&(*p)->next;
 unsigned remaining=1;if(*p){old=*p;*p=old->next;remaining=__atomic_sub_fetch(&activeOwners,1,__ATOMIC_RELEASE);}LightLock_Unlock(&mut);free(old);if(!remaining)ddPuddleReleaseWorkMemory();
}
