#include "mesh.h"
#include <stddef.h>
#define memcpy __builtin_memcpy
#define memcmp __builtin_memcmp
#define memset __builtin_memset

_Static_assert(sizeof(DDMeshVertex)==52 && sizeof(DDMeshGroup)==32,"mesh layout");
typedef uint8_t Byte;
typedef uint32_t Word;
typedef struct {const Byte *p;Word size;} Block;
static inline Word be16(const Byte *p){
    uint16_t v;memcpy(&v,p,2);return __builtin_bswap16(v);
}
static inline Word be32(const Byte *p){
    Word v;memcpy(&v,p,4);return __builtin_bswap32(v);
}
static inline float real(const Byte *p){
    Word v=be32(p);float f;memcpy(&f,&v,4);return f;
}
static const Byte *at(Block b,Word offset,Word n){
    return offset<=b.size&&n<=b.size-offset?b.p+offset:NULL;
}
typedef struct {const Byte *data;Word size,stride,type;float scale;} Array;
typedef struct {Block shape;Array arrays[15];Word shapes,draws,base[8];} Model;
static int openModel(Model *m,const Byte *src,Word capacity){
    if(!src||capacity<32||memcmp(src,"J3D2bmd3",8))return 0;
    Word size=be32(src+8),n=be32(src+12),pos=32;
    if(size<32||size>capacity||n>(size-32)/8)return 0;
    Block v={0},s={0};
    for(Word i=0;i<n;i++){
        if(size-pos<8)return 0;
        Block b={src+pos,be32(src+pos+4)};
        if(b.size<8||b.size>size-pos)return 0;
        switch(be32(b.p)){
        case 0x56545831:v=b;break;
        case 0x53485031:s=b;break;
        case 0x44525731:if(b.size>=20)m->draws=be16(b.p+8);break;
        }
        pos+=b.size;
    }
    if(v.size<64||s.size<44||!m->draws)return 0;
    m->shape=s;m->shapes=be16(s.p+8);
    for(unsigned i=0;i<8;i++){
        Word offset=be32(s.p+12+4*i);
        if(i!=2&&(offset<44||offset>s.size))return 0;
        m->base[i]=offset;
    }
    if(!m->shapes||!at(s,m->base[0],40*m->shapes)||!at(s,m->base[1],2*m->shapes))return 0;
    Word fmt=be32(v.p+8);
    if(fmt<64)return 0;
    for(unsigned i=0;i<=13;i++,fmt+=16){
        const Byte *f=at(v,fmt,16);
        if(!f)return 0;
        Word id=be32(f),components=be32(f+4),type=be32(f+8);
        if(id==255)return m->arrays[9].data!=NULL;
        if(id!=9&&id!=10&&id!=11&&id!=13&&id!=14)return 0;
        if(m->arrays[id].data||components!=(id!=10)||f[12]>31)return 0;
        if(id==11?type!=5:(type!=3&&type!=4))return 0;
        Word off=be32(v.p+12+4*(id<=10?id-9:id-8)),end=v.size;
        if(off<64||off>=end)return 0;
        for(unsigned j=0;j<13;j++){
            Word next=be32(v.p+12+4*j);
            if(next>off&&next<end)end=next;
        }
        Word stride=id==11?4:(id<11?3:2)*(type==3?2:4);
        // GX signed short normals always use 14 fractional bits.
        m->arrays[id]=(Array){v.p+off,(end-off)/stride,stride,type,1.f/(1u<<(id==10?14:f[12]))};
    }
    return 0;
}
typedef struct {Byte id[7],offset[7],n,stride;uint16_t mask;} Layout;
static int layout(const Model *m,Word delta,Layout *l){
    Word start=m->base[3];
    if(delta>m->shape.size-start)return 0;
    start+=delta;
    for(unsigned i=0;i<8;i++){
        const Byte *field=at(m->shape,start,8);
        if(!field)return 0;
        Word id=be32(field),type=be32(field+4);
        if(id==255)return !!(l->mask&(1u<<9));
        if(i==7||id>=15||(l->mask&(1u<<id)))return 0;
        if(id==0||id==2){if(type!=1)return 0;}
        else if(!m->arrays[id].data||(type!=2&&type!=3))return 0;
        l->mask|=1u<<id;l->id[i]=id;l->offset[i]=l->stride;l->n++;
        l->stride+=type==3?2:1;start+=8;
    }
    return 0;
}
static int decode(const Model *m,const Layout *l,const Byte *p,DDMeshGroup *group,DDMeshVertex *v){
    unsigned row=0;
    if(v)*v=(DDMeshVertex){.rgba={255,255,255,255},.normal={0,0,1},.texRow=60};
    for(unsigned i=0;i<l->n;i++){
        unsigned id=l->id[i],o=l->offset[i];
        if(!id){row=p[o];continue;}
        if(id==2){if(v)v->texRow=p[o];continue;}
        unsigned next=i+1<l->n?l->offset[i+1]:l->stride;
        Word index=next-o==2?be16(p+o):p[o];
        const Array *a=m->arrays+id;
        if(index>=a->size)return 0;
        if(!v)continue;
        // Preserve the original position index for per-instance CLS1 animation.
        if(id==9){v->reserved[0]=(Byte)index;v->reserved[1]=(Byte)(index>>8);}
        const Byte *q=a->data+index*a->stride;
        if(id==11){memcpy(v->rgba,q,4);continue;}
        float *dst=id==9?v->pos:id==10?v->normal:id==13?v->uv:v->uv1;
        for(unsigned j=0;j<(id<=10?3:2);j++)
            dst[j]=a->type==4?real(q+4*j):(int16_t)be16(q+2*j)*a->scale;
    }
    if(row%3||row>=30||group->matrices[row/3]>=m->draws)return 0;
    group->used|=1u<<(row/3);
    if(v)v->pos[3]=(float)row;
    return 1;
}
typedef struct {Word offset;uint16_t index;} Recent;
typedef struct {
    DDMeshVertex *v;
    uint16_t *indices;
    DDMeshGroup *groups;
    DDMeshShape *shapes;
    Word nv,ni,ng;
} Output;
static int triangles(const Model *m,Output *out,const Layout *l,DDMeshGroup *group,const Byte *p,Word size){
    // Reuse identical GX records only within one matrix group. Collisions
    // merely lose reuse, since the complete tuple must match.
    Recent cache[256]={0};
    const Byte *end=p+size;
    while(p<end){
        unsigned op=*p++;
        if(!op)continue;
        if((op!=0x98&&op!=0xa0&&op!=0x90)||end-p<2)return 0;
        unsigned n=be16(p);p+=2;
        if(n<3||(op==0x90&&n%3)||n*l->stride>(Word)(end-p))return 0;
        uint16_t a=0,b=0;
        for(unsigned i=0;i<n;i++,p+=l->stride){
            Word hash=0;
            for(unsigned j=0;j<l->stride;j++)hash=hash*31+p[j];
            Recent *hit=&cache[(hash^(hash>>8))&255];
            if(!hit->offset||memcmp(m->shape.p+hit->offset,p,l->stride)){
                if(out->nv>=65535||!decode(m,l,p,group,out->v?out->v+out->nv:NULL))return 0;
                hit->offset=p-m->shape.p;hit->index=out->nv++;
            }
            uint16_t c=hit->index;
            if(i>=2&&(op!=0x90||i%3==2)){
                if(out->ni>0xffffff-3)return 0;
                if(out->indices){
                    uint16_t *dest=out->indices+out->ni;
                    int odd=op==0x98&&(i&1);
                    dest[0]=odd?b:a;dest[1]=odd?a:b;dest[2]=c;
                }
                out->ni+=3;
            }
            if(op!=0xa0||i==1)a=b;
            b=c;
        }
    }
    return 1;
}
static int process(const Model *m,Output *out){
    Block s=m->shape;
    for(Word i=0;i<m->shapes;i++){
        Word id=be16(s.p+m->base[1]+2*i);
        if(id>=m->shapes)return 0;
        const Byte *shape=s.p+m->base[0]+40*id;
        unsigned n=be16(shape+2),mat=be16(shape+6),packet=be16(shape+8);
        Layout l={0};
        if(!n||*shape>3||!layout(m,be16(shape+4),&l)||out->ng+n>65535)return 0;
        if(out->shapes){
            DDMeshShape *range=out->shapes+i;
            *range=(DDMeshShape){out->ng,n,l.mask,real(shape+12)};
            for(unsigned axis=0;axis<3;axis++){
                range->min[axis]=real(shape+16+axis*4);
                range->max[axis]=real(shape+28+axis*4);
            }
        }
        DDMeshGroup g={.kind=*shape};
        memset(g.matrices,0xff,sizeof g.matrices);
        if(mat+n>(s.size-m->base[6])/8||packet+n>(s.size-m->base[7])/8)return 0;
        for(unsigned j=0;j<n;j++){
            const Byte *info=s.p+m->base[6]+8*(mat+j),*cmd=s.p+m->base[7]+8*(packet+j);
            Word k=be32(info+4),slots=be16(info+2),start=be32(cmd+4),len=be32(cmd);
            Word limit=(s.size-m->base[4])/2;
            if(!slots||slots>10||k>limit||slots>limit-k||start>s.size-m->base[5]||len>s.size-m->base[5]-start)return 0;
            for(Word r=0;r<slots;r++){
                Word index=be16(s.p+m->base[4]+2*(k+r));
                if(index==65535)continue;
                if(index>=m->draws)return 0;
                g.matrices[r]=index;
            }
            g.slots=slots;g.used=0;g.first=out->ni;
            if(!triangles(m,out,&l,&g,s.p+m->base[5]+start,len))return 0;
            g.count=out->ni-g.first;
            if(!g.count)return 0;
            if(out->groups)out->groups[out->ng]=g;
            out->ng++;
            if(out->ni&1){if(out->indices)out->indices[out->ni]=0;out->ni++;}
        }
    }
    return 1;
}
static Word pack(const void *src,Word capacity,void *memory,Word available,
                 void *(*allocate)(Word),DDMesh **result){
    Model m={0};Output out={0};
    if(!openModel(&m,src,capacity)||!process(&m,&out))return 0;
    DDMesh h={m.shapes,out.ng,out.nv,out.ni};
    h.shapes=sizeof h;
    h.groups=h.shapes+h.shapeCount*sizeof(DDMeshShape);
    h.vertices=h.groups+h.groupCount*sizeof(DDMeshGroup);
    h.indices=h.vertices+h.vertexCount*sizeof(DDMeshVertex);
    Word bytes=h.indices+2*h.indexCount;
    if(allocate){
        *result=memory=allocate(bytes);
        if(!memory)return 0;
        available=bytes;
    }
    if(!memory)return bytes;
    if(available<bytes||((uintptr_t)memory&3))return 0;
    Byte *b=memory;
    out=(Output){.shapes=(DDMeshShape*)(b+h.shapes),.groups=(DDMeshGroup*)(b+h.groups),
        .v=(DDMeshVertex*)(b+h.vertices),.indices=(uint16_t*)(b+h.indices)};
    if(!process(&m,&out))return 0;
    memcpy(b,&h,sizeof h);
    return bytes;
}

uint32_t ddReadMesh(const void *src,Word capacity,void *memory,Word available){
    return pack(src,capacity,memory,available,NULL,NULL);
}
uint32_t ddPackMesh(const void *src,Word capacity,void *(*allocate)(Word),DDMesh **result){
    *result=NULL;
    return pack(src,capacity,NULL,0,allocate,result);
}
