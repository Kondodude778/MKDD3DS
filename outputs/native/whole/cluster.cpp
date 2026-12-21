// Native PAL CLS1/CLK1/CLF1. All kart shadows and Wanwan contain one cluster.
// The exporter leaves CLS1 sizes as 0xcdcdcdcd and pads CLK1 declarations
// beyond EOF. Bound each actual table by the supplied resource capacity.
#include "JSystem/J3D/J3DClusterLoader.h"
#include "JSystem/J3D/J3DSkinDeform.h"
#include "JSystem/J3D/J3DAnmCluster.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "mesh.h"

namespace {
using Bytes=const u8*;
unsigned h(Bytes p){return (p[0]<<8)|p[1];}
unsigned w(Bytes p){return h(p)<<16|h(p+2);}
float f(Bytes p){unsigned v=w(p);float x;__builtin_memcpy(&x,&v,4);return x;}
bool range(unsigned size,unsigned at,unsigned n){return at>=48&&at<=size&&n<=size-at;}
struct Names {
    Bytes p;
    unsigned len,count;
    bool scan(Bytes base,unsigned size,unsigned at,unsigned n){
        if(!range(size,at,4+4*n)||h(base+at)!=n)return false;
        p=base+at;count=n;len=4+4*n;
        for(unsigned i=0;i<n;i++){
            unsigned s=h(p+6+4*i);
            if(s<4+4*n||s>=size-at)return false;
            auto end=(Bytes)__builtin_memchr(p+s,0,size-at-s);
            if(!end)return false;
            if(unsigned(end-p)>=len)len=end-p+1;
        }
        return true;
    }
    void load(JUTNameTab &tab,u8 *dst)const{
        __builtin_memcpy(dst,p,len);
        for(unsigned i=0;i<4+4*count;i+=2){u16 v=h(p+i);__builtin_memcpy(dst+i,&v,2);}
        tab.setResource((ResNTAB*)dst);
    }
};
struct Key {u16 pos,nrm;u16 *indices,*normals;};
struct Data: J3DDeformData {
    J3DCluster cluster;
    J3DDeformer worker;
    JUTNameTab names,keys;
    Key *rows;
    u16 *target;
    unsigned size;
    Vec *positions;
    Data():worker(this){}
};
struct FullMotion: J3DAnmClusterFull {unsigned tracks;};
struct Motion: J3DAnmClusterKey {unsigned tracks;};
}
J3DDeformData::J3DDeformData():mClusterNum(0),mClusterKeyNum(0),mClusterVertexNum(0),
    mClusterPointer(nullptr),mClusterKeyPointer(nullptr),mClusterVertex(nullptr),
    mVtxPosNum(0),mVtxNrmNum(0),mVtxPos(nullptr),mVtxNrm(nullptr),
    mClusterName(nullptr),mClusterKeyName(nullptr){}
J3DDeformer::J3DDeformer(J3DDeformData *data):mDeformData(data),mAnmCluster(nullptr),_08(0),_0C(0),mFlags(3){}

extern "C" J3DDeformData *ddLoadCluster(const void *src,unsigned bytes){
    Bytes in=(Bytes)src;
    if(!in||bytes<80||__builtin_memcmp(in,"J3D1bls1",8)||w(in+12)!=1)return nullptr;
    Bytes p=in+32;
    unsigned size=bytes-32;
    if(w(p)!=0x434c5331||h(p+8)!=1)return nullptr;
    if(w(p+4)<size)size=w(p+4);
    unsigned keys=h(p+10),verts=h(p+12),np=h(p+14),nn=h(p+16);
    unsigned ci=w(p+20),ki=w(p+24),vi=w(p+28),pos=w(p+32),nrm=w(p+36);
    if(keys<2||keys>32||!np||!range(size,ci,36)||!range(size,ki,keys*12)||
       !range(size,vi,verts*12)||!range(size,pos,np*12)||!range(size,nrm,nn*12))return nullptr;
    Bytes c=p+ci;
    unsigned n=h(c+18),norm=h(c+20),targets=w(c+24);
    if(!n||n>4096||h(c+16)+1!=keys||!range(size,targets,2*n))return nullptr;
    unsigned total=0;
    for(unsigned i=0;i<n;i++){
        unsigned index=h(p+targets+2*i);
        if(index>=4096)return nullptr;
        if(index>=total)total=index+1;
    }
    for(unsigned i=0;i<keys;i++){
        Bytes row=p+ki+12*i;
        if(h(row)!=n||h(row+2)!=norm||!range(size,w(row+4),2*n)||
           !range(size,w(row+8),2*norm))return nullptr;
        for(unsigned j=0;j<n;j++)
            if((h(p+w(row+4)+2*j)&8191)>=np)return nullptr;
    }
    Names a,b;
    if(!a.scan(p,size,w(p+40),1)||!b.scan(p,size,w(p+44),keys))return nullptr;
    const unsigned span=(a.len+3)&~3u;
    void *mem=::operator new(sizeof(Data)+sizeof(Key)*keys+12*(np+nn+total)+
                  2*(n+(n+norm)*keys)+4+span+b.len);
    if(!mem)return nullptr;
    auto d=new(mem) Data();
    d->mClusterNum=1;d->mClusterKeyNum=keys;d->mClusterVertexNum=verts;
    d->mClusterPointer=&d->cluster;
    d->rows=(Key*)(d+1);d->mClusterKeyPointer=(J3DClusterKey*)d->rows;
    d->mVtxPosNum=np;d->mVtxNrmNum=nn;
    d->mVtxPos=(float*)(d->rows+keys);d->mVtxNrm=d->mVtxPos+3*np;
    for(unsigned i=0;i<3*np;i++)d->mVtxPos[i]=f(p+pos+4*i);
    for(unsigned i=0;i<3*nn;i++)d->mVtxNrm[i]=f(p+nrm+4*i);
    d->size=total;d->positions=(Vec*)(d->mVtxNrm+3*nn);
    d->target=(u16*)(d->positions+total);
    for(unsigned i=0;i<n;i++)d->target[i]=h(p+targets+2*i);
    auto cursor=d->target+n;
    for(unsigned i=0;i<keys;i++){
        Bytes row=p+ki+12*i;
        d->rows[i]={u16(n),u16(norm),cursor,cursor+n};
        for(unsigned j=0;j<n;j++)*cursor++=h(p+w(row+4)+2*j);
        for(unsigned j=0;j<norm;j++)*cursor++=h(p+w(row+8)+2*j);
    }
    auto names=(u8*)(((u32)cursor+3)&~3u);
    a.load(d->names,names);b.load(d->keys,names+span);
    d->mClusterName=&d->names;d->mClusterKeyName=&d->keys;
    auto &cl=d->cluster;
    cl._00=f(c);cl._04=f(c+4);cl._08=(int)d->rows;cl._0C=w(c+12);
    cl._10=keys-1;cl._12=n;cl._14=norm;cl._16=verts;
    __builtin_memcpy(cl._18,&d->target,4);cl._1C=0;cl.mDeformer=&d->worker;
    // PAL kart shadows turn normal deformation off. Wanwan has no normals.
    return d;
}
extern "C" u32 ddResidentBytes(const void*);
void *J3DClusterLoaderDataBase::load(const void *src){
    if(!src)return nullptr;
    unsigned size=ddResidentBytes(src);
    if(!size){
        auto heap=JKRHeap::findFromRoot((void*)src);
        if(!heap||(u32)heap->getEndAddr()<=(u32)src)return nullptr;
        size=(u32)heap->getEndAddr()-(u32)src;
    }
    return ddLoadCluster(src,size);
}
float J3DAnmClusterFull::getWeight(u16 i)const{
    auto row=mTables[i]._00;
    float frame=getFrame();
    unsigned index=!(frame>0)?0:frame>=row[0]-1?row[0]-1:unsigned(frame);
    return _0C[row[1]+index];
}
static J3DAnmBase *fullMotion(Bytes p,unsigned size){
    if(w(p)!=0x434c4631||h(p+12)!=1||w(p+4)>size)return nullptr;
    size=w(p+4);
    unsigned first=w(p+16),pool=w(p+20),count=h(p+14);
    if(first<24||first>pool||!count||!range(size,pool,count*4))return nullptr;
    // Wanwan stores the two tracks in reverse sample order.
    unsigned used=0,n=0;
    while(used<count){
        if(n>=32||first+4*(n+1)>pool)return nullptr;
        Bytes r=p+first+4*n++;
        unsigned len=h(r),offset=h(r+2);
        if(!len||offset+len>count)return nullptr;
        for(unsigned j=0;j+1<n;j++){
            Bytes q=p+first+4*j;
            if(offset<h(q+2)+h(q)&&h(q+2)<offset+len)return nullptr;
        }
        used+=len;
    }
    void *mem=::operator new(sizeof(FullMotion)+4*count+n*sizeof(J3DAnmClusterFullTable));
    if(!mem)return nullptr;
    auto m=new(mem) FullMotion();
    m->mAttribute=p[8];m->_05=p[9];m->mMaxFrame=h(p+10);m->tracks=n;
    m->_0C=(float*)(m+1);m->mTables=(J3DAnmClusterFullTable*)(m->_0C+count);
    for(unsigned i=0;i<count;i++)m->_0C[i]=f(p+pool+4*i);
    for(unsigned i=0;i<n;i++){
        m->mTables[i]._00[0]=h(p+first+4*i);
        m->mTables[i]._00[1]=h(p+first+4*i+2);
    }
    return m;
}
extern "C" J3DAnmBase *ddLoadClusterMotion(const void *src,unsigned bytes){
    Bytes in=(Bytes)src;
    if(in&&bytes>=56&&!__builtin_memcmp(in,"J3D1bla1",8)&&w(in+12)==1)
        return fullMotion(in+32,bytes-32);
    if(!in||bytes<56||__builtin_memcmp(in,"J3D1blk1",8)||w(in+12)!=1)return nullptr;
    Bytes p=in+32;
    unsigned size=bytes-32;
    if(w(p)!=0x434c4b31||h(p+12)!=1)return nullptr;
    if(w(p+4)<size)size=w(p+4);
    unsigned first=w(p+16),pool=w(p+20),count=h(p+14);
    if(first<24||first>pool||!count||!range(size,pool,count*4))return nullptr;
    unsigned used=0,n=0;
    while(used<count){
        if(n>=32||first+6*(n+1)>pool)return nullptr;
        Bytes r=p+first+6*n++;
        unsigned len=h(r),type=h(r+4);
        if(!len||type>1||h(r+2)!=used)return nullptr;
        used+=len==1?1:len*(3+type);
    }
    if(used!=count)return nullptr;
    void *mem=::operator new(sizeof(Motion)+4*count+n*sizeof(J3DAnmClusterKeyTable));
    if(!mem)return nullptr;
    auto m=new(mem) Motion();
    m->mAttribute=p[8];m->_05=p[9];m->mMaxFrame=h(p+10);m->tracks=n;
    m->_0C=(float*)(m+1);m->mTables=(J3DAnmClusterKeyTable*)(m->_0C+count);
    for(unsigned i=0;i<count;i++)m->_0C[i]=f(p+pool+4*i);
    for(unsigned i=0;i<n;i++){
        Bytes row=p+first+6*i;
        auto &t=m->mTables[i];
        t.mMaxFrame=h(row);t.mOffset=h(row+2);t.mType=h(row+4);
    }
    return m;
}
void J3DDeformData::offAllFlag(u32 mask){
    for(unsigned i=0;i<mClusterNum;i++)mClusterPointer[i].mDeformer->mFlags&=~mask;
}
void J3DDeformData::setAnm(J3DAnmCluster *anm){
    for(unsigned i=0;i<mClusterNum;i++)mClusterPointer[i].mDeformer->mAnmCluster=anm;
}
void J3DModel::setDeformData(J3DDeformData *d,u32 flags){
    mDeformData=d;
    if(d&&(flags&4))d->offAllFlag(1);
    // The packed mesh stays immutable. Instance-local copies are made
    // during submission in the frame arena, after setFrame updates.
}

// PAL 8005b564. Each key index stores three sign bits and a 13-bit
// absolute position index. The final (base) key is not a weight track.
extern "C" void *ddClusterArena(unsigned);
extern "C" const DDMesh *ddClusterMesh(J3DDeformData *base,const DDMesh *src){
    if(!base||!src)return src;
    auto d=static_cast<Data*>(base);
    if(!(d->worker.mFlags&2)||!d->worker.mAnmCluster)return src;
    auto motion=d->worker.mAnmCluster;
    unsigned n=d->cluster._10;
    if(motion->getKind()==J3DAnmKind_ClusterFull){
        if(static_cast<FullMotion*>(motion)->tracks!=n)return src;
    }else if(motion->getKind()!=J3DAnmKind_ClusterKey||static_cast<Motion*>(motion)->tracks!=n)return src;
    float weights[32],sum=0;
    for(unsigned i=0;i<n;i++)sum+=weights[i]=motion->getWeight(i);
    if(!__builtin_isfinite(sum)||!sum)return src;
    float inv=1.f/sum;
    for(unsigned i=0;i<n;i++)weights[i]*=inv;
    __builtin_memset(d->positions,0xff,d->size*sizeof(Vec));
    for(unsigned j=0;j<d->cluster._12;j++){
        Vec v={};
        for(unsigned k=0;k<n;k++){
            unsigned index=d->rows[k].indices[j];
            auto p=d->mVtxPos+3*(index&8191);
            float s=weights[k];
            v.x+=s*((index&0x8000)?-p[0]:p[0]);
            v.y+=s*((index&0x4000)?-p[1]:p[1]);
            v.z+=s*((index&0x2000)?-p[2]:p[2]);
        }
        d->positions[d->target[j]]=v;
    }
    unsigned bytes=src->indices+src->indexCount*2;
    auto dst=(DDMesh*)ddClusterArena(bytes);
    if(!dst)return nullptr;
    __builtin_memcpy(dst,src,bytes);
    auto v=(DDMeshVertex*)((u8*)dst+dst->vertices);
    for(unsigned i=0;i<dst->vertexCount;i++){
        unsigned index=v[i].reserved[0]|(v[i].reserved[1]<<8);
        if(index<d->size&&__builtin_isfinite(d->positions[index].x))
            __builtin_memcpy(v[i].pos,d->positions+index,sizeof(Vec));
    }
    return dst;
}
