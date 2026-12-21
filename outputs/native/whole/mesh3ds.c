#include <3ds.h>
#include "mesh.h"
// The allocation prefix doubles as a retirement-list node. No heap calls
// during submission or release requests. Only the frame owner drains it.
typedef struct Allocation {
    struct Allocation *next;
    uint8_t pad[28];
    DDMesh mesh;
} Allocation;
static LightLock lock=1;
static Allocation *pending;
static void *allocateMesh(uint32_t bytes){
    Allocation *item=linearAlloc(bytes+offsetof(Allocation,mesh));
    return item?&item->mesh:NULL;
}
DDMesh *ddCreateMesh(const void *src,unsigned capacity){
    DDMesh *mesh;
    unsigned bytes=ddPackMesh(src,capacity,allocateMesh,&mesh);
    if(!mesh)return NULL;
    if(!bytes||R_FAILED(GSPGPU_FlushDataCache(mesh,bytes))){
        linearFree((uint8_t*)mesh-offsetof(Allocation,mesh));return NULL;
    }
    return mesh;
}
void ddRetireMesh(DDMesh *mesh){
    if(!mesh)return;
    Allocation *item=(Allocation*)((uint8_t*)mesh-offsetof(Allocation,mesh));
    LightLock_Lock(&lock);
    item->next=pending;pending=item;
    LightLock_Unlock(&lock);
}
void ddReleaseMeshes(void){
    LightLock_Lock(&lock);
    Allocation *list=pending;pending=NULL;
    LightLock_Unlock(&lock);
    while(list){Allocation *next=list->next;linearFree(list);list=next;}
}

#include "material.h"
// PICA has no dependent texture fetch. Approximate this one static indirect
// transform by sampling its I8 offsets on a subdivided surface at load time.
enum { steps=16, triangles=18, waveV=triangles*(steps+1)*(steps+2)/2,
       waveI=3*triangles*steps*steps };
typedef struct {
    DDMesh header;
    DDMeshShape shape;
    DDMeshGroup group;
    DDMeshVertex vertices[waveV];
    uint16_t indices[waveI];
} Wave;
static float intensity(const uint8_t *map,unsigned x,unsigned y){
    x&=63;y&=63;
    return map[((y/4)*8+x/8)*32+(y%4)*8+x%8];
}
static int bake(Wave *out,const DDMesh *src,const DDMaterial *m,const DDImage *warp){
    const uint8_t *base=(const uint8_t*)src;
    if(m->shape>=src->shapeCount)return 0;
    out->shape=((const DDMeshShape*)(base+src->shapes))[m->shape];
    if(out->shape.count!=1)return 0;
    out->group=((const DDMeshGroup*)(base+src->groups))[out->shape.first];
    if(out->group.count!=3*triangles||out->group.used!=1)return 0;
    const uint16_t *idx=(const uint16_t*)(base+src->indices)+out->group.first;
    const DDMeshVertex *v=(const DDMeshVertex*)(base+src->vertices);
    out->shape.first=out->group.first=0;
    out->group.count=waveI;
    out->header=(DDMesh){1,1,waveV,waveI,offsetof(Wave,shape),offsetof(Wave,group),
        offsetof(Wave,vertices),offsetof(Wave,indices)};
    uint16_t *dst=out->indices;
    unsigned n=0;
    for(unsigned t=0;t<triangles;t++,idx+=3){
        const DDMeshVertex *a=v+idx[0],*b=v+idx[1],*c=v+idx[2];
        for(unsigned i=0;i<=steps;i++){
            unsigned row=n,next=row+steps+1-i;
            for(unsigned j=0;j<=steps-i;j++){
                DDMeshVertex *p=out->vertices+n++;
                *p=*a;
                float u=(float)i/steps,w=(float)j/steps,r=1-u-w;
#define MIX(f) (a->f*r+b->f*u+c->f*w)
                for(unsigned k=0;k<3;k++){
                    p->pos[k]=MIX(pos[k]);p->normal[k]=MIX(normal[k]);
                }
                for(unsigned k=0;k<4;k++)p->rgba[k]=(uint8_t)(MIX(rgba[k])+.5f);
                float s=MIX(uv[0]),h=MIX(uv[1]);
#undef MIX
                float x=(s+m->uv[1][2])*64-.5f,y=(h+m->uv[1][3])*64-.5f;
                if(!(x>=-65536&&x<=65536&&y>=-65536&&y<=65536))return 0;
                int l=(int)x,d=(int)y;
                l-=l>x;d-=d>y;x-=l;y-=d;
                float top=intensity(warp->data,l,d)*(1-x)+intensity(warp->data,l+1,d)*x;
                float bot=intensity(warp->data,l,d+1)*(1-x)+intensity(warp->data,l+1,d+1)*x;
                float offset=(top*(1-y)+bot*y-128)*(.1f/(256*8));
                p->uv[0]=s+offset;p->uv[1]=h+offset;
                if(j+i<steps){
                    *dst++=row+j;*dst++=next+j;*dst++=row+j+1;
                    if(j+i+1<steps){*dst++=row+j+1;*dst++=next+j;*dst++=next+j+1;}
                }
            }
        }
    }
    return n==waveV&&dst==out->indices+waveI;
}
DDMesh *ddCreateModelMesh(const void *src,unsigned capacity,DDMaterials *table){
    for(unsigned i=0;i<table->count;i++){
        const DDMaterial *m=table->items+i;
        if(!m->wave||m->count!=1||m->gens!=2||m->tex[0]>=table->textures||
           m->tex[1]>=table->textures||m->order[0][0]||m->order[0][1]||
           m->gen[0][1]!=4||m->gen[1][1]!=4||!m->transformed[0]||!m->transformed[1]||
           m->uv[0][0]!=8||m->uv[0][1]!=8||m->uv[1][0]!=1||m->uv[1][1]!=1)continue;
        const DDImage *im=table->images+m->tex[0],*warp=table->images+m->tex[1];
        if(im->w!=256||im->h!=256||im->fmt!=14||warp->w!=64||warp->h!=64||
           warp->fmt!=1||warp->s!=1||warp->t!=1)continue;
        unsigned bytes=ddReadMesh(src,capacity,NULL,0);
        if(!bytes||bytes>UINT32_MAX-sizeof(Wave)-64)return NULL;
        unsigned off=(bytes+31)&~31u,total=off+sizeof(Wave);
        DDMesh *mesh=allocateMesh(total);
        if(!mesh)return NULL;
        Wave *wave=(Wave*)((uint8_t*)mesh+off);
        if(ddReadMesh(src,capacity,mesh,bytes)!=bytes||
           !bake(wave,mesh,m,warp)||R_FAILED(GSPGPU_FlushDataCache(mesh,total))){
            linearFree((uint8_t*)mesh-offsetof(Allocation,mesh));return NULL;
        }
        table->waveMaterial=i;table->sourceMesh=mesh;table->waveMesh=&wave->header;
        return mesh;
    }
    return ddCreateMesh(src,capacity);
}
