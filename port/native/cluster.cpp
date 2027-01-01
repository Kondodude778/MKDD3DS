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
    using Blend5=void(*)(const Key*,const float*,const float*,const u16*,Vec*,unsigned);
    Blend5 work5;
    Key *keyRows() const{return (Key*)mClusterKeyPointer;}
    u16 *target;
    unsigned size;
    Vec *positions;
    Data():worker(this){}
};
struct FullMotion: J3DAnmClusterFull {unsigned tracks;};
struct Motion: J3DAnmClusterKey {unsigned tracks;};
}
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__)
static void ddBlend48Worker(const Key*,const float*,const float*,const u16*,Vec*,unsigned);
static void packed5W(const Key*,const float*,const float*,const u16*,Vec*,unsigned);
static_assert(sizeof(Data)==144 && sizeof(Key)==12 && sizeof(Data::Blend5)==4);
#endif
J3DDeformData::J3DDeformData():mClusterNum(0),mClusterKeyNum(0),mClusterVertexNum(0),
    mClusterPointer(nullptr),mClusterKeyPointer(nullptr),mClusterVertex(nullptr),
    mVtxPosNum(0),mVtxNrmNum(0),mVtxPos(nullptr),mVtxNrm(nullptr),
    mClusterName(nullptr),mClusterKeyName(nullptr){}
J3DDeformer::J3DDeformer(J3DDeformData *data):mDeformData(data),mAnmCluster(nullptr),_08(0),_0C(0),mFlags(3){}


#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__)
// Predecode immutable input indices once. Copy the sign bits only, without
// touching the FP environment. The output positions are a distinct buffer.
static __attribute__((noinline)) void ddPack63(unsigned *dst,const Key *rows,const float *src){
 for(unsigned j=0;j<144;j++)for(unsigned k=0;k<5;k++){
  unsigned i=rows[k].indices[j];
  const float *p=src+3*(i&8191);
  for(unsigned a=0;a<3;a++){
   unsigned bits;
   __builtin_memcpy(&bits,p+a,4);
   *dst++=bits^((i<<(16+a))&0x80000000u);
  }
 }
}
#endif

// The draw thread alone writes Data::positions. The worker has its own scratch.
// Retain only the immediately preceding two-track solution in the same buffer.
// The previous completed CPU output, if valid, is immutable through this
// J3DDrawBuffer::draw only. It belongs to this frame's non-rewinding arena.
static struct {
    bool active;
    Data *data;
    const void *positions,*rows,*target,*base;
    const DDMesh *src;
    const void *motion;
    unsigned frame,flags,bits[2],fpIn,fpOut;
    const DDMesh *mesh137;
    unsigned bytes137,copyFP137;
} ddSolve120;
extern "C" void ddScope120(bool active){
    ddSolve120.mesh137=nullptr;
    ddSolve120.active=active;
    __atomic_store_n(&ddSolve120.data,(Data*)nullptr,__ATOMIC_RELAXED);
}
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
    unsigned bytes63=sizeof(Data)+sizeof(Key)*keys+12*(np+nn+total)+
                  2*(n+(n+norm)*keys)+4+span+b.len;
    unsigned extra63=0;
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__)
    if(keys==6&&n==144)extra63=144*15*sizeof(unsigned);
#endif
    void *mem=::operator new(bytes63+extra63);
    if(!mem&&extra63){extra63=0;mem=::operator new(bytes63);}
    if(!mem)return nullptr;
    __atomic_store_n(&ddSolve120.data,(Data*)nullptr,__ATOMIC_RELAXED);
    auto d=new(mem) Data();
    d->mClusterNum=1;d->mClusterKeyNum=keys;d->mClusterVertexNum=verts;
    d->mClusterPointer=&d->cluster;
    d->mClusterKeyPointer=(J3DClusterKey*)(d+1);
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__)
    d->work5=extra63?packed5W:ddBlend48Worker;
#else
    d->work5=nullptr;
#endif
    d->mVtxPosNum=np;d->mVtxNrmNum=nn;
    d->mVtxPos=(float*)((u8*)(d->keyRows()+keys)+extra63);d->mVtxNrm=d->mVtxPos+3*np;
    for(unsigned i=0;i<3*np;i++)d->mVtxPos[i]=f(p+pos+4*i);
    for(unsigned i=0;i<3*nn;i++)d->mVtxNrm[i]=f(p+nrm+4*i);
    d->size=total;d->positions=(Vec*)(d->mVtxNrm+3*nn);
    d->target=(u16*)(d->positions+total);
    for(unsigned i=0;i<n;i++)d->target[i]=h(p+targets+2*i);
    auto cursor=d->target+n;
    for(unsigned i=0;i<keys;i++){
        Bytes row=p+ki+12*i;
        d->keyRows()[i]={u16(n),u16(norm),cursor,cursor+n};
        for(unsigned j=0;j<n;j++)*cursor++=h(p+w(row+4)+2*j);
        for(unsigned j=0;j<norm;j++)*cursor++=h(p+w(row+8)+2*j);
    }
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__)
    if(extra63)ddPack63((unsigned*)(d->keyRows()+keys),d->keyRows(),d->mVtxPos);
#endif
    auto names=(u8*)(((u32)cursor+3)&~3u);
    a.load(d->names,names);b.load(d->keys,names+span);
    d->mClusterName=&d->names;d->mClusterKeyName=&d->keys;
    auto &cl=d->cluster;
    cl._00=f(c);cl._04=f(c+4);cl._08=(int)d->keyRows();cl._0C=w(c+12);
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

// Scope: immutable model mesh -> private result, or result -> frame/worker arena.
// Copy only whole 32-byte groups; do not prefetch outside the requested range.
// The compiler protects callee-saved registers. All other cases use normal memcpy.
static inline void ddMeshCopyBytes(void *destination,const void *source,unsigned bytes) {
#if defined(__arm__) && !defined(__thumb__)
  if(bytes>=128 && !(((unsigned long)destination|(unsigned long)source)&3)){
    unsigned blocks=bytes>>7;auto d=(unsigned char*)destination;auto s=(const unsigned char*)source;
    // Four 32-byte transfers per branch. The tail still reads exactly
    // its own 0..3 whole groups and the original 0..31 trailing bytes.
    __asm__ volatile("1:\n .rept 4\n ldmia %[s]!, {r3,r4,r5,r6,r7,r8,r9,r10}\n"
                     "stmia %[d]!, {r3,r4,r5,r6,r7,r8,r9,r10}\n"
                     ".endr\n subs %[c], %[c], #1\n" "bne 1b"
                     : [d]"+&r"(d),[s]"+&r"(s),[c]"+&r"(blocks):
                     :"r3","r4","r5","r6","r7","r8","r9","r10","cc","memory");
    blocks=(bytes>>5)&3;
    if(blocks){
    __asm__ volatile("2: ldmia %[s]!, {r3,r4,r5,r6,r7,r8,r9,r10}\n"
                     "stmia %[d]!, {r3,r4,r5,r6,r7,r8,r9,r10}\n"
                     "subs %[c], %[c], #1\n" "bne 2b"
                     : [d]"+&r"(d),[s]"+&r"(s),[c]"+&r"(blocks):
                     :"r3","r4","r5","r6","r7","r8","r9","r10","cc","memory");
    }
    if(bytes&31u)__builtin_memcpy(d,s,bytes&31u);return;
  }
#endif
  __builtin_memcpy(destination,source,bytes);
}

// Lifetime is only the two front/back volume passes of one ShadowModel. The
// game single render thread changes GX color/culling between passes, not the
// immutable packed source, its privately-owned CLS data or its authored track.
static struct {
 bool active; J3DDeformData *data; const DDMesh *src,*dst;
 J3DAnmCluster *motion; unsigned framebits,flags,fp,bytes;
} ddPair;
unsigned ddShadowPairHits,ddShadowPairProtectedBytes;
extern "C" void ddShadowPairBegin(){ddPair.data=nullptr;ddPair.active=true;}
extern "C" void ddShadowPairEnd(){ddPair.active=false;ddPair.data=nullptr;ddPair.src=ddPair.dst=nullptr;ddPair.motion=nullptr;}


// Initialize the full private position array to the original all-ones
// sentinel. No arithmetic on the NaN bit pattern. Never pad the last store.
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__)
// Keep five ordered weights and all row cursors in registers. The original
// main and worker paths use opposite VMLA operand orders. Preserve each.
static __attribute__((noinline)) void ddBlend63Main(
    const unsigned *p,const float *weights,const u16 *target,Vec *out,unsigned count) {
    // The packed stream has exactly 15 words per vertex. One VFP load
    // per vertex, no lookahead. Retain positive zero, all 15 VMLAs in
    // their original order and one indexed store before the next load.
    if(count==144) {
        unsigned groups=36;
        __asm__ volatile(
            "vldmia %[wt],{s3-s7}\n"
            "mov ip,#0\n vmov s23,ip\n"
            "1: .rept 4\n"
            "vldmia %[p]!,{s8-s22}\n"
            "vmov.f32 s0,s23\n vmov.f32 s1,s23\n vmov.f32 s2,s23\n"
            "vmla.f32 s0,s3,s8\n vmla.f32 s1,s3,s9\n vmla.f32 s2,s3,s10\n"
            "vmla.f32 s0,s4,s11\n vmla.f32 s1,s4,s12\n vmla.f32 s2,s4,s13\n"
            "vmla.f32 s0,s5,s14\n vmla.f32 s1,s5,s15\n vmla.f32 s2,s5,s16\n"
            "vmla.f32 s0,s6,s17\n vmla.f32 s1,s6,s18\n vmla.f32 s2,s6,s19\n"
            "ldrh ip,[%[target]],#2\n mla ip,ip,%[stride],%[out]\n"
            "vmla.f32 s0,s7,s20\n vmla.f32 s1,s7,s21\n vmla.f32 s2,s7,s22\n"
            "vstmia ip,{s0-s2}\n"
            ".endr\n subs %[groups],%[groups],#1\n bne 1b\n"
            : [p]"+&r"(p), [target]"+&r"(target), [groups]"+&r"(groups)
            : [wt]"r"(weights), [out]"r"(out), [stride]"r"(sizeof(Vec))
            : "r12","d0","d1","d2","d3","d4","d5","d6","d7",
              "d8","d9","d10","d11","cc","memory");
        return;
    }
    if(!count)return;
    __asm__ volatile(
        "vldmia %[wt],{s3-s7}\n"
        "mov ip,#0\n vmov s14,ip\n"
        "1: vldmia %[p]!,{s8-s13}\n"
        "vmov.f32 s0,s14\n vmov.f32 s1,s14\n vmov.f32 s2,s14\n"
        "vmla.f32 s0,s3,s8\n vmla.f32 s1,s3,s9\n vmla.f32 s2,s3,s10\n"
        "vmla.f32 s0,s4,s11\n vmla.f32 s1,s4,s12\n vmla.f32 s2,s4,s13\n"
        "vldmia %[p]!,{s8-s13}\n"
        "vmla.f32 s0,s5,s8\n vmla.f32 s1,s5,s9\n vmla.f32 s2,s5,s10\n"
        "vmla.f32 s0,s6,s11\n vmla.f32 s1,s6,s12\n vmla.f32 s2,s6,s13\n"
        "vldmia %[p]!,{s8-s10}\n"
        "ldrh ip,[%[target]],#2\n"
        "mla ip,ip,%[stride],%[out]\n"
        "vmla.f32 s0,s7,s8\n vmla.f32 s1,s7,s9\n vmla.f32 s2,s7,s10\n"
        "subs %[count],%[count],#1\n"
        "vstmia ip,{s0-s2}\n bne 1b\n"
        : [p]"+&r"(p),[target]"+&r"(target),[count]"+&r"(count)
        : [wt]"r"(weights),[out]"r"(out),[stride]"r"(sizeof(Vec))
        : "r12","d0","d1","d2","d3","d4","d5","d6","d7","cc","memory");
}
// d->work5 publishes this function only if the original J63 load actually allocated AND filled its 2160-word immutable table. Preserve operand order of ddBlend48Worker, not of ddBlend63Main.
static __attribute__((noinline)) void packed5W(const Key*rows,const float*weights,const float*,const u16*target,Vec*out,unsigned){
    const unsigned *p=(const unsigned*)(rows+6);
        unsigned groups=36;
        __asm__ volatile(
            "vldmia %[wt],{s3-s7}\n"
            "mov ip,#0\n vmov s23,ip\n"
            "1: .rept 4\n"
            "vldmia %[p]!,{s8-s22}\n"
            "vmov.f32 s0,s23\n vmov.f32 s1,s23\n vmov.f32 s2,s23\n"
            "vmla.f32 s0,s8,s3\n vmla.f32 s1,s9,s3\n vmla.f32 s2,s10,s3\n"
            "vmla.f32 s0,s11,s4\n vmla.f32 s1,s12,s4\n vmla.f32 s2,s13,s4\n"
            "vmla.f32 s0,s14,s5\n vmla.f32 s1,s15,s5\n vmla.f32 s2,s16,s5\n"
            "vmla.f32 s0,s17,s6\n vmla.f32 s1,s18,s6\n vmla.f32 s2,s19,s6\n"
            "ldrh ip,[%[target]],#2\n mla ip,ip,%[stride],%[out]\n"
            "vmla.f32 s0,s20,s7\n vmla.f32 s1,s21,s7\n vmla.f32 s2,s22,s7\n"
            "vstmia ip,{s0-s2}\n"
            ".endr\n subs %[groups],%[groups],#1\n bne 1b\n"
            : [p]"+&r"(p), [target]"+&r"(target), [groups]"+&r"(groups)
            : [wt]"r"(weights), [out]"r"(out), [stride]"r"(sizeof(Vec))
            : "r12","d0","d1","d2","d3","d4","d5","d6","d7",
              "d8","d9","d10","d11","cc","memory");
}
static __attribute__((noinline)) void ddBlend48Main(
    const Key *rows,const float *weights,const float *base,const u16 *target,
    Vec *out,unsigned count) {
    static_assert(sizeof(Vec)==12 && alignof(Vec)>=4);
    if (!count) return;
    const u16 *a=rows[0].indices,*b=rows[1].indices,*c=rows[2].indices;
    const u16 *d=rows[3].indices,*e=rows[4].indices;
    // B58: scale each index by sizeof(Vec) and add its base in one MLA.
    // Decode signs or update the counter before the dependent VFP transfer.
    // VLDM/VSTM preserve the ARM flags. Keep every VMLA, even for +/-0.
    unsigned idx=(unsigned)weights;
    __asm__ volatile(
        "vldmia %[idx],{s3-s7}\n"
        "mov ip,#0\n vmov s11,ip\n"
        "1: vmov.f32 s0,s11\n vmov.f32 s1,s11\n vmov.f32 s2,s11\n"
        "ldrh %[idx],[%[r0]],#2\n"
        "bic ip,%[idx],#0xe000\n"
        "mla ip,ip,%[stride],%[base]\n"
        "movs %[idx],%[idx],lsl #17\n"
        "vldmia ip,{s8-s10}\n"
        "vnegcs.f32 s8,s8\n"
        "vnegmi.f32 s9,s9\n"
        "tst %[idx],#0x40000000\n"
        "vnegne.f32 s10,s10\n"
        "vmla.f32 s0,s3,s8\n"
        "vmla.f32 s1,s3,s9\n"
        "vmla.f32 s2,s3,s10\n"
        "ldrh %[idx],[%[r1]],#2\n"
        "bic ip,%[idx],#0xe000\n"
        "mla ip,ip,%[stride],%[base]\n"
        "movs %[idx],%[idx],lsl #17\n"
        "vldmia ip,{s8-s10}\n"
        "vnegcs.f32 s8,s8\n"
        "vnegmi.f32 s9,s9\n"
        "tst %[idx],#0x40000000\n"
        "vnegne.f32 s10,s10\n"
        "vmla.f32 s0,s4,s8\n"
        "vmla.f32 s1,s4,s9\n"
        "vmla.f32 s2,s4,s10\n"
        "ldrh %[idx],[%[r2]],#2\n"
        "bic ip,%[idx],#0xe000\n"
        "mla ip,ip,%[stride],%[base]\n"
        "movs %[idx],%[idx],lsl #17\n"
        "vldmia ip,{s8-s10}\n"
        "vnegcs.f32 s8,s8\n"
        "vnegmi.f32 s9,s9\n"
        "tst %[idx],#0x40000000\n"
        "vnegne.f32 s10,s10\n"
        "vmla.f32 s0,s5,s8\n"
        "vmla.f32 s1,s5,s9\n"
        "vmla.f32 s2,s5,s10\n"
        "ldrh %[idx],[%[r3]],#2\n"
        "bic ip,%[idx],#0xe000\n"
        "mla ip,ip,%[stride],%[base]\n"
        "movs %[idx],%[idx],lsl #17\n"
        "vldmia ip,{s8-s10}\n"
        "vnegcs.f32 s8,s8\n"
        "vnegmi.f32 s9,s9\n"
        "tst %[idx],#0x40000000\n"
        "vnegne.f32 s10,s10\n"
        "vmla.f32 s0,s6,s8\n"
        "vmla.f32 s1,s6,s9\n"
        "vmla.f32 s2,s6,s10\n"
        "ldrh %[idx],[%[r4]],#2\n"
        "bic ip,%[idx],#0xe000\n"
        "mla ip,ip,%[stride],%[base]\n"
        "movs %[idx],%[idx],lsl #17\n"
        "vldmia ip,{s8-s10}\n"
        "vnegcs.f32 s8,s8\n"
        "vnegmi.f32 s9,s9\n"
        "tst %[idx],#0x40000000\n"
        "vnegne.f32 s10,s10\n"
        "vmla.f32 s0,s7,s8\n"
        "vmla.f32 s1,s7,s9\n"
        "vmla.f32 s2,s7,s10\n"
        "ldrh ip,[%[target]],#2\n"
        "mla ip,ip,%[stride],%[out]\n"
        "subs %[count],%[count],#1\n"
        "vstmia ip,{s0-s2}\n bne 1b\n"
        : [idx]"+&r"(idx),[r0]"+&r"(a),[r1]"+&r"(b),[r2]"+&r"(c),
          [r3]"+&r"(d),[r4]"+&r"(e),[target]"+&r"(target),[count]"+&r"(count)
        : [base]"r"(base),[out]"r"(out),[stride]"r"(sizeof(Vec))
        : "r12","d0","d1","d2","d3","d4","d5","cc","memory");
}

// Keep five ordered weights and all row cursors in registers. The original
// main and worker paths use opposite VMLA operand orders. Preserve each.
static __attribute__((noinline)) void ddBlend48Worker(
    const Key *rows,const float *weights,const float *base,const u16 *target,
    Vec *out,unsigned count) {
    static_assert(sizeof(Vec)==12 && alignof(Vec)>=4);
    if (!count) return;
    const u16 *a=rows[0].indices,*b=rows[1].indices,*c=rows[2].indices;
    const u16 *d=rows[3].indices,*e=rows[4].indices;
    unsigned idx=(unsigned)weights;
    __asm__ volatile(
        "vldmia %[idx],{s3-s7}\n"
        "mov ip,#0\n vmov s11,ip\n"
        "1: vmov.f32 s0,s11\n vmov.f32 s1,s11\n vmov.f32 s2,s11\n"
        "ldrh %[idx],[%[r0]],#2\n"
        "bic ip,%[idx],#0xe000\n"
        "add ip,ip,ip,lsl #1\n"
        "add ip,%[base],ip,lsl #2\n"
        "vldmia ip,{s8-s10}\n"
        "movs %[idx],%[idx],lsl #17\n"
        "vnegcs.f32 s8,s8\n"
        "vnegmi.f32 s9,s9\n"
        "tst %[idx],#0x40000000\n"
        "vnegne.f32 s10,s10\n"
        "vmla.f32 s0,s8,s3\n"
        "vmla.f32 s1,s9,s3\n"
        "vmla.f32 s2,s10,s3\n"
        "ldrh %[idx],[%[r1]],#2\n"
        "bic ip,%[idx],#0xe000\n"
        "add ip,ip,ip,lsl #1\n"
        "add ip,%[base],ip,lsl #2\n"
        "vldmia ip,{s8-s10}\n"
        "movs %[idx],%[idx],lsl #17\n"
        "vnegcs.f32 s8,s8\n"
        "vnegmi.f32 s9,s9\n"
        "tst %[idx],#0x40000000\n"
        "vnegne.f32 s10,s10\n"
        "vmla.f32 s0,s8,s4\n"
        "vmla.f32 s1,s9,s4\n"
        "vmla.f32 s2,s10,s4\n"
        "ldrh %[idx],[%[r2]],#2\n"
        "bic ip,%[idx],#0xe000\n"
        "add ip,ip,ip,lsl #1\n"
        "add ip,%[base],ip,lsl #2\n"
        "vldmia ip,{s8-s10}\n"
        "movs %[idx],%[idx],lsl #17\n"
        "vnegcs.f32 s8,s8\n"
        "vnegmi.f32 s9,s9\n"
        "tst %[idx],#0x40000000\n"
        "vnegne.f32 s10,s10\n"
        "vmla.f32 s0,s8,s5\n"
        "vmla.f32 s1,s9,s5\n"
        "vmla.f32 s2,s10,s5\n"
        "ldrh %[idx],[%[r3]],#2\n"
        "bic ip,%[idx],#0xe000\n"
        "add ip,ip,ip,lsl #1\n"
        "add ip,%[base],ip,lsl #2\n"
        "vldmia ip,{s8-s10}\n"
        "movs %[idx],%[idx],lsl #17\n"
        "vnegcs.f32 s8,s8\n"
        "vnegmi.f32 s9,s9\n"
        "tst %[idx],#0x40000000\n"
        "vnegne.f32 s10,s10\n"
        "vmla.f32 s0,s8,s6\n"
        "vmla.f32 s1,s9,s6\n"
        "vmla.f32 s2,s10,s6\n"
        "ldrh %[idx],[%[r4]],#2\n"
        "bic ip,%[idx],#0xe000\n"
        "add ip,ip,ip,lsl #1\n"
        "add ip,%[base],ip,lsl #2\n"
        "vldmia ip,{s8-s10}\n"
        "movs %[idx],%[idx],lsl #17\n"
        "vnegcs.f32 s8,s8\n"
        "vnegmi.f32 s9,s9\n"
        "tst %[idx],#0x40000000\n"
        "vnegne.f32 s10,s10\n"
        "vmla.f32 s0,s8,s7\n"
        "vmla.f32 s1,s9,s7\n"
        "vmla.f32 s2,s10,s7\n"
        "ldrh ip,[%[target]],#2\n"
        "add ip,ip,ip,lsl #1\n"
        "add ip,%[out],ip,lsl #2\n"
        "vstmia ip,{s0-s2}\n"
        "subs %[count],%[count],#1\n bne 1b\n"
        : [idx]"+&r"(idx),[r0]"+&r"(a),[r1]"+&r"(b),[r2]"+&r"(c),
          [r3]"+&r"(d),[r4]"+&r"(e),[target]"+&r"(target),[count]"+&r"(count)
        : [base]"r"(base),[out]"r"(out)
        : "r12","d0","d1","d2","d3","d4","d5","cc","memory");
}
#endif
static inline void ddClearCluster47(Vec *p,unsigned n){
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    static_assert(sizeof(Vec)==12);
    if(n>=4 && !((unsigned long)p&3)){
        static const unsigned all[12] __attribute__((aligned(16)))={
            ~0u,~0u,~0u,~0u,~0u,~0u,~0u,~0u,~0u,~0u,~0u,~0u};
        unsigned bulk=n>>2;
        __asm__ volatile(
            "vldmia %[src],{s0-s11}\n"
            "1: vstmia %[dst]!,{s0-s11}\n"
            "subs %[n],%[n],#1\n bne 1b\n"
            : [dst]"+&r"(p),[n]"+&r"(bulk)
            : [src]"r"(all) : "d0","d1","d2","d3","d4","d5","cc","memory");
        n&=3;
    }
#endif
    if(n)__builtin_memset(p,0xff,n*sizeof(Vec));
}
// An immutable gather plan shared by identical packed 568-vertex shadow
// layouts. Only a newly packed mesh can be enrolled. The first published
// table is never rewritten, even during teardown. A different topology,
// rejected index, or a full registry takes the original general path.
namespace {
static const DDMesh *owners137[16];
static u16 gather137[568];
static unsigned ready137;
// A second plan for the registered 852-index shadow. Original DB, size,
// owner and destination-allocator semantics remain unchanged. Every merged
// row has identical 40 trailing bytes (including normal and morph index).
// In the admitted finite branch the corresponding three positions are
// gathered from the identical Vec. No shader-state assumptions.
static constexpr unsigned nShadow150=296, endShadow150=100+52*nShadow150, bytesShadow150=endShadow150+2*852;
static const DDMesh*owners150[16];
static u16 cls150[568],rep150[nShadow150],idx150[852];
static unsigned copyMap150[nShadow150],state150;
static void retire150(const DDMesh*s){
 for(auto &x:owners150){const DDMesh *old=s;__atomic_compare_exchange_n(&x,&old,(const DDMesh*)nullptr,false,__ATOMIC_RELEASE,__ATOMIC_RELAXED);}
}
static bool owner150(const DDMesh*s){for(auto &x:owners150)if(__atomic_load_n(&x,__ATOMIC_RELAXED)==s){__atomic_thread_fence(__ATOMIC_ACQUIRE);return true;}return false;}
static bool fill150(const DDMesh*s,bool init){
 const u8*p=(const u8*)s+s->vertices;const u16*ix=(const u16*)((const u8*)s+s->indices);
 if(s->shapes!=32||s->groups!=68)return false;
 const auto sh=(const DDMeshShape*)((const u8*)s+32);const auto g=(const DDMeshGroup*)((const u8*)s+68);
 if(sh->first||sh->count!=1||g->first||g->count!=852)return false;
 unsigned unique=0;
 for(unsigned i=0;i<568;i++){unsigned j;
  if(init){for(j=0;j<unique;j++)if(!__builtin_memcmp(p+i*52+12,p+rep150[j]*52+12,40))break;
   if(j==unique){if(unique==nShadow150)return false;rep150[unique]=i;copyMap150[unique]=(i*52+12)<<16|gather137[i];++unique;}cls150[i]=j;
  }else{j=cls150[i];if(j>=nShadow150||__builtin_memcmp(p+i*52+12,p+rep150[j]*52+12,40))return false;}
 }
 if(init&&unique!=nShadow150)return false;
 for(unsigned i=0;i<852;i++){if(ix[i]>=568)return false;unsigned q=cls150[ix[i]];
  if(init)idx150[i]=q;else if(q!=idx150[i])return false;}
 return true;
}
static void prepare150(const DDMesh*s){
 if(owner150(s))return;
 unsigned st=__atomic_load_n(&state150,__ATOMIC_ACQUIRE);
 if(!st){if(!__atomic_compare_exchange_n(&state150,&st,1u,false,__ATOMIC_ACQ_REL,__ATOMIC_RELAXED))return;
  bool ok=fill150(s,true);__atomic_store_n(&state150,ok?2u:0u,__ATOMIC_RELEASE);if(!ok)return;
 }else if(st!=2||!fill150(s,false))return;
 for(auto &x:owners150){const DDMesh*old=nullptr;if(__atomic_compare_exchange_n(&x,&old,s,false,__ATOMIC_RELEASE,__ATOMIC_RELAXED)||old==s)return;}
}

static bool shadowOwner137(const DDMesh *s){
    for(auto &x:owners137)if(__atomic_load_n(&x,__ATOMIC_RELAXED)==s){
        __atomic_thread_fence(__ATOMIC_ACQUIRE);return true;
    }
    return false;
}
}
extern "C" void ddRetireShadow137(const DDMesh *s){
    if(!s||s->vertexCount!=568)return;
    retire150(s);
    for(auto &x:owners137){
        const DDMesh *old=s;
        if(__atomic_compare_exchange_n(&x,&old,(const DDMesh*)nullptr,false,__ATOMIC_RELEASE,__ATOMIC_RELAXED))return;
    }
}
extern "C" void ddPrepareShadow137(const DDMesh *s,unsigned bytes){
    if(!s||bytes!=31340||s->shapeCount!=1||s->groupCount!=1||
       s->vertexCount!=568||s->indexCount!=852||s->vertices!=100||s->indices!=29636)return;
    const auto p=(const u8*)s+100;
    unsigned state=__atomic_load_n(&ready137,__ATOMIC_ACQUIRE);
    if(!state){
        if(!__atomic_compare_exchange_n(&ready137,&state,1u,false,__ATOMIC_ACQ_REL,__ATOMIC_RELAXED))return;
        for(unsigned i=0;i<568;++i){
            unsigned ix=p[i*52+49]|(p[i*52+50]<<8);
            if(ix>=144){__atomic_store_n(&ready137,0u,__ATOMIC_RELEASE);return;}
            gather137[i]=u16(ix*12);
        }
        __atomic_store_n(&ready137,2u,__ATOMIC_RELEASE);
    }else if(state==2){
        for(unsigned i=0;i<568;++i){
            unsigned ix=p[i*52+49]|(p[i*52+50]<<8);
            if(ix*12!=gather137[i])return;
        }
    }else return;
    for(auto &x:owners137){
        const DDMesh *old=nullptr;
        if(__atomic_compare_exchange_n(&x,&old,s,false,__ATOMIC_RELEASE,__ATOMIC_RELAXED)||old==s){prepare150(s);return;}
    }
}
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
static __attribute__((noinline)) void copy150(const u8*p,u8*q,const Vec*pos){
 const unsigned*plan=copyMap150;unsigned groups=nShadow150/8;
 __asm__ volatile(
 "vldr s15,[%[pos]]\n vcmp.f32 s15,%[limit]\n"
 "1:\n .rept 8\n ldr r3,[%[plan]],#4\n uxth r12,r3\n add r12,%[pos],r12\n add r3,%[p],r3,lsr #16\n"
 "vldmia r12,{s0-s2}\n vldmia r3,{s3-s12}\n vstmia %[q]!,{s0-s12}\n .endr\n"
 "subs %[groups],%[groups],#1\n bne 1b\n"
 :[plan]"+&r"(plan),[q]"+&r"(q),[groups]"+&r"(groups):[p]"r"(p),[pos]"r"(pos),[limit]"t"(__FLT_MAX__)
 :"r3","r12","s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s15","cc","memory");
}
static __attribute__((noinline)) void shadowCopy137(const u8 *p,u8 *q,const Vec *positions){
    unsigned groups=71;
    auto off=gather137;
    // The checked integer offsets are shared by both worker threads and
    // the main draw. Positions and the ten invariant words stay per mesh.
    __asm__ volatile(
       "vldr s15,[%[pos]]\n vcmp.f32 s15,%[limit]\n"
       "1:\n .rept 8\n"
       "ldrh r3,[%[off]],#2\n add r3,%[pos],r3\n"
       "vldmia r3,{s0-s2}\n add %[p],%[p],#12\n"
       "vldmia %[p]!,{s3-s12}\n vstmia %[q]!,{s0-s12}\n"
       ".endr\n subs %[groups],%[groups],#1\n bne 1b\n"
       :[p]"+&r"(p),[q]"+&r"(q),[groups]"+&r"(groups),[off]"+&r"(off)
       :[pos]"r"(positions),[limit]"t"(__FLT_MAX__)
       :"r3","s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s15","cc","memory");
}
#endif
static bool ddCopyClusterVertices(void *to,const DDMesh *src,unsigned bytes,
                                  const Vec *positions,unsigned size) {
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
  static_assert(sizeof(DDMeshVertex)==52 && __builtin_offsetof(DDMeshVertex,reserved)==49 &&
                __builtin_offsetof(DDMeshVertex,pos)==0 && sizeof(Vec)==12,"packed vertex layout");
  const unsigned begin=src->vertices, n=src->vertexCount;
  if(!n || (((unsigned long)src|(unsigned long)to|begin|(unsigned long)positions)&3)
     || begin<sizeof(DDMesh) || begin>bytes || n>(bytes-begin)/sizeof(DDMeshVertex))return false;
  auto in=(const u8*)src;auto out=(u8*)to;
  ddMeshCopyBytes(out,in,begin);
  auto p=in+begin;auto q=out+begin;
  // Same index test, finite test and FPSCR behavior as the J11 ARM build.
  // Move the invariant ten words before reading FPSCR, then store all 13.
  // Pending destination is still private. Never dereference a rejected index.
  // B58: alternate the vertex cursor between p and r3 in groups of four.
  // The ten-word load ends exactly at the next vertex. Keep the original
  // cursor for the conditional reload. Rejected indices skip all FP work.
  // On a 568-vertex shadow, the same 144 private positions are tested
  // several times. Require exponent bits 7 and 6 to differ for every X
  // (biased exponent 64..191). Otherwise keep the old per-index checks.
  // A valid first index guarantees at least one original comparison.
  // For this normal subset every comparison yields LT and no FP exceptions.
  float limit137;
  __asm__ volatile("vmov %0,%1":"=t"(limit137):"r"(0x7f7fffffu));
  bool fast114=false;
  if(n==568 && size==144 && p[49]<144 && !p[50]){
    unsigned mask=~0u;
    #pragma GCC unroll 4
    for(unsigned i=0;i<144;i++){
      unsigned x; __builtin_memcpy(&x,&positions[i].x,4);
      mask&=x^(x<<1);
    }
    fast114=mask&0x40000000u;
  }
  if(fast114 && begin==100 && bytes==31340 && shadowOwner137(src)){
    if(owner150(src)){
      auto compact=(DDMesh*)out;compact->vertexCount=nShadow150;compact->indices=endShadow150;
      copy150(p,q,positions);ddMeshCopyBytes(out+endShadow150,idx150,852*2);return true;
    }
    shadowCopy137(p,q,positions);
  }else if(fast114){
    unsigned groups=71;
    __asm__ volatile(
       "vldr s15,[%[pos]]\n vcmp.f32 s15,%[limit]\n"
       "1:\n .rept 8\n"
       "ldr r3,[%[p],#48]\n uxth r3,r3,ror #8\n cmp r3,#144\n"
       "mlalo r3,%[stride],r3,%[pos]\n vldmialo r3,{s0-s2}\n"
       "vldmiahs %[p],{s0-s2}\n add %[p],%[p],#12\n"
       "vldmia %[p]!,{s3-s12}\n vstmia %[q]!,{s0-s12}\n"
       ".endr\n subs %[groups],%[groups],#1\n bne 1b\n b 4f\n"
       "4:\n"
       :[p]"+&r"(p),[q]"+&r"(q),[groups]"+&r"(groups)
       :[pos]"r"(positions),[stride]"r"(12u),[limit]"t"(limit137)
       :"r3","s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s15","cc","memory");
  }else{
  unsigned left=n;
  __asm__ volatile(
    "subs %[left],%[left],#4\n blo 5f\n"
    "6:\n"
    "ldr r3,[%[p],#48]\n"
    "uxth r3,r3,ror #8\n"
    "cmp r3,%[size]\n"
    "bhs 10f\n"
    "mla r3,%[stride],r3,%[pos]\n"
    "vldmia r3,{s0-s2}\n"
    "vabs.f32 s15,s0\n"
    "vcmp.f32 s15,%[limit]\n"
    "add r3,%[p],#12\n"
    "vldmia r3!,{s3-s12}\n"
    "vmrs APSR_nzcv,fpscr\n"
    "vldmiahi %[p],{s0-s2}\n"
    "20: vstmia %[q]!,{s0-s12}\n"
    "ldr %[p],[r3,#48]\n"
    "uxth %[p],%[p],ror #8\n"
    "cmp %[p],%[size]\n"
    "bhs 11f\n"
    "mla %[p],%[stride],%[p],%[pos]\n"
    "vldmia %[p],{s0-s2}\n"
    "vabs.f32 s15,s0\n"
    "vcmp.f32 s15,%[limit]\n"
    "add %[p],r3,#12\n"
    "vldmia %[p]!,{s3-s12}\n"
    "vmrs APSR_nzcv,fpscr\n"
    "vldmiahi r3,{s0-s2}\n"
    "21: vstmia %[q]!,{s0-s12}\n"
    "ldr r3,[%[p],#48]\n"
    "uxth r3,r3,ror #8\n"
    "cmp r3,%[size]\n"
    "bhs 12f\n"
    "mla r3,%[stride],r3,%[pos]\n"
    "vldmia r3,{s0-s2}\n"
    "vabs.f32 s15,s0\n"
    "vcmp.f32 s15,%[limit]\n"
    "add r3,%[p],#12\n"
    "vldmia r3!,{s3-s12}\n"
    "vmrs APSR_nzcv,fpscr\n"
    "vldmiahi %[p],{s0-s2}\n"
    "22: vstmia %[q]!,{s0-s12}\n"
    "ldr %[p],[r3,#48]\n"
    "uxth %[p],%[p],ror #8\n"
    "cmp %[p],%[size]\n"
    "bhs 13f\n"
    "mla %[p],%[stride],%[p],%[pos]\n"
    "vldmia %[p],{s0-s2}\n"
    "vabs.f32 s15,s0\n"
    "vcmp.f32 s15,%[limit]\n"
    "add %[p],r3,#12\n"
    "vldmia %[p]!,{s3-s12}\n"
    "vmrs APSR_nzcv,fpscr\n"
    "vldmiahi r3,{s0-s2}\n"
    "23: vstmia %[q]!,{s0-s12}\n"
    "subs %[left],%[left],#4\n bhs 6b\n"
    "5: adds %[left],%[left],#4\n beq 4f\n"
    "1: ldr r3,[%[p],#48]\n"
    "uxth r3,r3,ror #8\n"
    "cmp r3,%[size]\n"
    "bhs 2f\n"
    "mla r3,%[stride],r3,%[pos]\n"
    "vldmia r3,{s0-s2}\n"
    "vabs.f32 s15,s0\n"
    "vcmp.f32 s15,%[limit]\n"
    "add r3,%[p],#12\n"
    "vldmia r3,{s3-s12}\n"
    "vmrs APSR_nzcv,fpscr\n"
    "vldmiahi %[p],{s0-s2}\n"
    "add %[p],%[p],#52\n"
    "3: vstmia %[q]!,{s0-s12}\n"
    "subs %[left],%[left],#1\n"
    "bne 1b\n"
    "b 4f\n"
    "2: vldmia %[p]!,{s0-s12}\n"
    "b 3b\n"
    "10: vldmia %[p],{s0-s12}\n add r3,%[p],#52\n b 20b\n"
    "11: vldmia r3,{s0-s12}\n add %[p],r3,#52\n b 21b\n"
    "12: vldmia %[p],{s0-s12}\n add r3,%[p],#52\n b 22b\n"
    "13: vldmia r3,{s0-s12}\n add %[p],r3,#52\n b 23b\n"
    "4:\n"
    :[p]"+&r"(p),[q]"+&r"(q),[left]"+&r"(left)
    :[pos]"r"(positions),[size]"r"(size),[stride]"r"(12u),[limit]"t"(limit137)
    :"r3","s0","s1","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","s12","s15","cc","memory");
  }
  const unsigned end=begin+n*sizeof(DDMeshVertex);
  if(end<bytes)ddMeshCopyBytes(out+end,in+end,bytes-end);
  return true;
#else
  return false;
#endif
}

// GPU source model and CLS key rows are immutable throughout the one draw scope.
// No read of a live animation, GX register, heap or JKR/3DS service on the worker.
// Queue at most eight immutable jobs (normal heap, NOT shared linear/VRAM). A late
// result is never required to draw, and never used without verifying its key.
extern "C" int ddMeshWorkAvailable(),ddMeshWorkStart();
extern "C" void ddMeshWorkWait();
extern "C" void *malloc(unsigned);extern "C" void free(void*);
extern "C" int atexit(void(*)());
enum { swMax=8,swCap=320*1024 };
struct SwJob{Data *d;const DDMesh *s;const Key *rows;const u16 *target;const float *pos;
 unsigned n,size,vertices,bytes,mode;float weights[32];u8 *dst; unsigned ready;};
static SwJob swJobs[swMax];static unsigned swN,swUsed,swActive,swCancel;static u8 *swBuf;
unsigned ddMeshWorkScheduled,ddMeshWorkHits,ddMeshWorkLate,ddMeshWorkCancelled,ddMeshWorkUsedBytes;
static unsigned swMode(){
 unsigned v=0;
#if defined(__arm__) && defined(__VFP_FP__)
 __asm__ volatile("vmrs %0,fpscr":"=r"(v));v&=0x07c00000u;
#endif
 return v;
}
extern "C" void ddShadowPrepEnd();
static unsigned swRetry;
static void swBufFree(){if(swActive)ddShadowPrepEnd();if(swBuf)free(swBuf);swBuf=nullptr;}
extern "C" bool ddShadowPrepBegin(){
 if(swActive||!ddMeshWorkAvailable())return false;
 if(!swBuf){if(swRetry){--swRetry;return false;}swBuf=(u8*)malloc(swCap+sizeof(Vec)*4096);if(!swBuf){swRetry=120;return false;}atexit(swBufFree);}
 swN=swUsed=0;__atomic_store_n(&swCancel,0u,__ATOMIC_RELEASE);swActive=1;return true;
}
extern "C" void ddShadowPrepAdd(J3DDeformData *base,const DDMesh *s){
 if(!swActive||swN>=swMax||!base||!s)return;auto d=static_cast<Data*>(base);auto m=d->worker.mAnmCluster;
 if(!m||!(d->worker.mFlags&2)||!d->size||d->size>4096)return;
 unsigned n=d->cluster._10;if(!n||n>32)return;
 if(m->getKind()==J3DAnmKind_ClusterFull){if(static_cast<FullMotion*>(m)->tracks!=n)return;}
 else if(m->getKind()!=J3DAnmKind_ClusterKey||static_cast<Motion*>(m)->tracks!=n)return;
 if(s->indices>swCap||s->indexCount>(swCap-s->indices)/2)return;
 unsigned bytes=s->indices+s->indexCount*2;unsigned cap=(bytes+31)&~31u;if(!bytes||cap>swCap-swUsed)return;
 for(unsigned j=0;j<swN;++j)if(swJobs[j].s==s&&swJobs[j].d==d)return;
 auto &j=swJobs[swN];float total=0;for(unsigned k=0;k<n;k++)total+=j.weights[k]=m->getWeight(k);
 if(!__builtin_isfinite(total)||!total)return;float inv=1.f/total;for(unsigned k=0;k<n;k++)j.weights[k]*=inv;
 j.d=d;j.s=s;j.rows=d->keyRows();j.target=d->target;j.pos=d->mVtxPos;j.n=n;j.size=d->size;j.vertices=d->cluster._12;
 j.mode=swMode();j.bytes=bytes;j.dst=swBuf+swUsed;__atomic_store_n(&j.ready,0u,__ATOMIC_RELAXED);swUsed+=cap;++swN;
}
// Only while drawing GP shadows, use a free verified second worker.
 // One owner per immutable job, separate scratch, both joined before reuse.
extern "C" int ddDspWorkBegin(void(*)(unsigned,unsigned),unsigned,unsigned);
extern "C" void ddDspWorkWait(void);
extern "C" int ddWorkerReportedCore(unsigned);
static unsigned next131,assist131,meshPending215;
extern "C" int ddCollectMesh215(),ddCollectAssist215();
extern "C" void ddCollectDraw215(){
    if(!swActive)return;
    if(meshPending215&&ddCollectMesh215())meshPending215=0;
    if(assist131&&ddCollectAssist215())assist131=0;
}
static Vec scratch131[256] __attribute__((aligned(32)));
extern "C" {unsigned ddAssistBatches131,ddAssistJobs131;}
static void shadowRun131(Vec*positions);
static void assistRun131(unsigned,unsigned){shadowRun131(scratch131);}
extern "C" void ddShadowPrepStart(){
    if(!swActive||!swN)return;
    __atomic_store_n(&next131,0u,__ATOMIC_RELAXED);
    assist131=0;
    if(!ddMeshWorkStart()){swN=0;return;}
    meshPending215=1;ddMeshWorkScheduled+=swN;
    if(swN<6||ddWorkerReportedCore(0)!=2||ddWorkerReportedCore(1)!=3)return;
    for(unsigned k=0;k<swN;k++)if(swJobs[k].size>256)return;
    assist131=ddDspWorkBegin(assistRun131,0,swN);
    ddAssistBatches131+=assist131;
}
extern "C" void ddShadowWorkBatch(){shadowRun131((Vec*)(swBuf+swCap));}
static void shadowRun131(Vec *positions){
 unsigned save=0;
#if defined(__arm__) && defined(__VFP_FP__)
 __asm__ volatile("vmrs %0,fpscr":"=r"(save));
#endif
 for(;;){
  unsigned id=__atomic_fetch_add(&next131,1u,__ATOMIC_RELAXED);
  if(id>=swN)break;
  if(__atomic_load_n(&swCancel,__ATOMIC_ACQUIRE))break;
  auto &q=swJobs[id];
#if defined(__arm__) && defined(__VFP_FP__)
  unsigned mod=(save&~0x07c00000u)|q.mode;__asm__ volatile("vmsr fpscr,%0"::"r"(mod):"memory");
#endif
  ddClearCluster47(positions,q.size);
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__)
  if(q.n==5)q.d->work5(q.rows,q.weights,q.pos,q.target,positions,q.vertices);
  else
#endif
  for(unsigned j=0;j<q.vertices;j++){Vec v={};for(unsigned k=0;k<q.n;k++){
   unsigned index=q.rows[k].indices[j];const float *p=q.pos+3*(index&8191);const float w=q.weights[k];
   v.x+=w*((index&0x8000)?-p[0]:p[0]);v.y+=w*((index&0x4000)?-p[1]:p[1]);v.z+=w*((index&0x2000)?-p[2]:p[2]);
  }positions[q.target[j]]=v;}
    if(!ddCopyClusterVertices(q.dst,q.s,q.bytes,positions,q.size)){
  ddMeshCopyBytes(q.dst,q.s,q.bytes);auto out=(DDMesh*)q.dst;auto v=(DDMeshVertex*)(q.dst+out->vertices);
  for(unsigned i=0;i<out->vertexCount;i++){unsigned ix=v[i].reserved[0]|(v[i].reserved[1]<<8);
   if(ix<q.size&&__builtin_isfinite(positions[ix].x))__builtin_memcpy(v[i].pos,positions+ix,sizeof(Vec));}
    }
  __atomic_store_n(&q.ready,1u,__ATOMIC_RELEASE);
  if(positions==scratch131)++ddAssistJobs131;
 }
#if defined(__arm__) && defined(__VFP_FP__)
 __asm__ volatile("vmsr fpscr,%0"::"r"(save):"memory");
#endif
}
static const SwJob *swTake(Data *d,const DDMesh*s,const float *weights,unsigned n){
 if(!swActive)return nullptr;
 for(unsigned i=0;i<swN;i++){auto &j=swJobs[i];if(j.d!=d||j.s!=s)continue;
  if(!__atomic_load_n(&j.ready,__ATOMIC_ACQUIRE)){++ddMeshWorkLate;return nullptr;}
  if(j.n!=n||j.mode!=swMode()||__builtin_memcmp(j.weights,weights,n*sizeof(float)))return nullptr;
  return &j;
 }return nullptr;
}
extern "C" void ddShadowPrepEnd(){if(!swActive)return;__atomic_store_n(&swCancel,1u,__ATOMIC_RELEASE);
 if(meshPending215){ddMeshWorkWait();meshPending215=0;}
 if(assist131){ddDspWorkWait();assist131=0;}
 for(unsigned i=0;i<swN;i++){if(!__atomic_load_n(&swJobs[i].ready,__ATOMIC_ACQUIRE))++ddMeshWorkCancelled;
 swJobs[i].d=nullptr;swJobs[i].s=nullptr;swJobs[i].rows=nullptr;swJobs[i].target=nullptr;swJobs[i].pos=nullptr;}
 swN=swUsed=swActive=0;
}

extern "C" const DDMesh *ddClusterMesh(J3DDeformData *base,const DDMesh *src){
    Data *last120=__atomic_load_n(&ddSolve120.data,__ATOMIC_RELAXED);
    if(last120)__atomic_store_n(&ddSolve120.data,(Data*)nullptr,__ATOMIC_RELAXED);
    if(!base||!src)return src;
    auto d=static_cast<Data*>(base);
    if(!(d->worker.mFlags&2)||!d->worker.mAnmCluster)return src;
    auto motion=d->worker.mAnmCluster;
    unsigned framebits=0,fp=0;
    if(ddPair.active){
        float fr=motion->getFrame();__builtin_memcpy(&framebits,&fr,4);
#if defined(__arm__) && defined(__VFP_FP__)
        __asm__ volatile("vmrs %0,fpscr":"=r"(fp));fp&=0x07c00000u;
#endif
        if(ddPair.data==d&&ddPair.src==src&&ddPair.motion==motion&&ddPair.framebits==framebits&&ddPair.flags==d->worker.mFlags&&ddPair.fp==fp){
            // The first pass owns this immutable mesh through the frame fence.
            // The back face uses that exact pointer. Do not charge it twice.
            if(!ddPair.dst)return nullptr;
            ++ddShadowPairHits;ddShadowPairProtectedBytes+=ddPair.bytes;return ddPair.dst;
        }
    }
    unsigned n=d->cluster._10;
    if(motion->getKind()==J3DAnmKind_ClusterFull){
        if(static_cast<FullMotion*>(motion)->tracks!=n)return src;
    }else if(motion->getKind()!=J3DAnmKind_ClusterKey||static_cast<Motion*>(motion)->tracks!=n)return src;
    float weights[32],sum=0;
    for(unsigned i=0;i<n;i++)sum+=weights[i]=motion->getWeight(i);
    if(!__builtin_isfinite(sum)||!sum)return src;
    float inv=1.f/sum;
    for(unsigned i=0;i<n;i++)weights[i]*=inv;
    if(ddPair.active){if(const auto q=swTake(d,src,weights,n)){
        auto dst=(DDMesh*)ddClusterArena(q->bytes);if(!dst)return nullptr;
        unsigned used=q->bytes;const auto src150=(const DDMesh*)q->dst;
        if(used==31340 && src150->vertexCount==nShadow150 && src150->indices==endShadow150 && src150->indexCount==852)used=bytesShadow150;
        ddMeshCopyBytes(dst,q->dst,used);++ddMeshWorkHits;ddMeshWorkUsedBytes+=q->bytes;
        ddPair.data=d;ddPair.src=src;ddPair.dst=dst;ddPair.motion=motion;ddPair.framebits=framebits;ddPair.flags=d->worker.mFlags;ddPair.fp=fp;ddPair.bytes=q->bytes;
        return dst;
    }}
    bool record120=false, reuse120=false;
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    if(n==2 && ddSolve120.active && !ddPair.active && d->size==166 && d->cluster._12==107){
        unsigned bits[2],fpin;
        __builtin_memcpy(bits,weights,sizeof(bits));
        float frame=motion->getFrame();
        __builtin_memcpy(&framebits,&frame,4);
        __asm__ volatile("vmrs %0,fpscr":"=r"(fpin)::"memory");
        auto &r=ddSolve120;
        if(last120==d && r.positions==d->positions && r.rows==d->keyRows() &&
           r.target==d->target && r.base==d->mVtxPos && r.src==src && r.motion==motion && r.frame==framebits &&
           r.flags==d->worker.mFlags && r.fpIn==fpin &&
           r.bits[0]==bits[0] && r.bits[1]==bits[1]){
            __asm__ volatile("vmsr fpscr,%0"::"r"(r.fpOut):"memory");
            __atomic_store_n(&ddSolve120.data,d,__ATOMIC_RELAXED);
            reuse120=true;
        }else{

            r.positions=d->positions;r.rows=d->keyRows();r.target=d->target;r.base=d->mVtxPos;
            r.src=src;r.motion=motion;r.frame=framebits;r.flags=d->worker.mFlags;
            r.fpIn=fpin;r.bits[0]=bits[0];r.bits[1]=bits[1];
            record120=!(fpin & 0x9f00u);
        }
    }
#endif
    if(!reuse120){
    ddClearCluster47(d->positions,d->size);
    // The kart shadow files have five tracks. Keep the exact ordered
    // sign adjustments and accumulations, hoisting only immutable pointers.
    if(n==5){
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__)
        const auto packed63=(const unsigned*)(d->keyRows()+6);
        if(d->cluster._12==144&&(unsigned)d->mVtxPos==(unsigned)packed63+144*15*sizeof(unsigned))
            ddBlend63Main(packed63,weights,d->target,d->positions,144);
        else ddBlend48Main(d->keyRows(),weights,d->mVtxPos,d->target,d->positions,d->cluster._12);
#else
        const float *basePos=d->mVtxPos;
        Vec *__restrict output=d->positions;
        const u16 *dstIndex=d->target;
        const unsigned total=d->cluster._12;
        const u16 *indexRows[5];
        for(unsigned k=0;k<5;k++)indexRows[k]=d->keyRows()[k].indices;
        for(unsigned j=0;j<total;j++){
            Vec v={};
            #pragma GCC unroll 5
            for(unsigned k=0;k<5;k++){
                unsigned index=indexRows[k][j];
                auto p=basePos+3*(index&8191);
                float s=weights[k];
#if defined(__arm__) && !defined(__thumb__) && defined(__VFP_FP__)
                __asm__("vldmia %[p], {s0-s2}\n"
                        "movs r12,%[i],lsl #17\n vnegcs.f32 s0, s0\n"
                        "vnegmi.f32 s1, s1\n"
                        "tst %[i], #0x2000\n vnegne.f32 s2, s2\n"
                        "vmla.f32 %0, %3, s0\n"
                        "vmla.f32 %1, %3, s1\n"
                        "vmla.f32 %2, %3, s2\n"
                        : "+&t"(v.x),"+&t"(v.y),"+&t"(v.z)
                        : "t"(s),[i]"r"(index),[p]"r"(p),"m"(*(const float (*)[3])p)
                        : "r12","s0","s1","s2","cc");
#else
                v.x+=s*((index&0x8000)?-p[0]:p[0]);
                v.y+=s*((index&0x4000)?-p[1]:p[1]);
                v.z+=s*((index&0x2000)?-p[2]:p[2]);
#endif
            }
            output[dstIndex[j]]=v;
        }
#endif
    }else{
        for(unsigned j=0;j<d->cluster._12;j++){
            Vec v={};
            for(unsigned k=0;k<n;k++){
                unsigned index=d->keyRows()[k].indices[j];
                auto p=d->mVtxPos+3*(index&8191);
                float s=weights[k];
                v.x+=s*((index&0x8000)?-p[0]:p[0]);
                v.y+=s*((index&0x4000)?-p[1]:p[1]);
                v.z+=s*((index&0x2000)?-p[2]:p[2]);
            }
            d->positions[d->target[j]]=v;
        }
    }
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    if(record120){
        unsigned fpout;
        __asm__ volatile("vmrs %0,fpscr":"=r"(fpout)::"memory");
        ddSolve120.mesh137=nullptr;
        ddSolve120.fpOut=fpout;
        __atomic_store_n(&ddSolve120.data,d,__ATOMIC_RELAXED);
    }
#endif
    }
    unsigned bytes=src->indices+src->indexCount*2;
    auto dst=(DDMesh*)ddClusterArena(bytes);
    if(!dst)return nullptr;
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    // Keep the new reservation, including the exact failing-at-capacity path.
    // Reuse only the most recent completed copy of this exact two-track pose.
    // No later writer owns the old address. Never reuse worker scratch here.
    if(reuse120 && ddSolve120.mesh137 && bytes==ddSolve120.bytes137){
        __asm__ volatile("vmsr fpscr,%0"::"r"(ddSolve120.copyFP137):"memory");
        return ddSolve120.mesh137;
    }
#endif
    if(!ddCopyClusterVertices(dst,src,bytes,d->positions,d->size)){
    ddMeshCopyBytes(dst,src,bytes);
    auto v=(DDMeshVertex*)((u8*)dst+dst->vertices);
    for(unsigned i=0;i<dst->vertexCount;i++){
        unsigned index=v[i].reserved[0]|(v[i].reserved[1]<<8);
        if(index<d->size&&__builtin_isfinite(d->positions[index].x))
            __builtin_memcpy(v[i].pos,d->positions+index,sizeof(Vec));
    }
    }
#if defined(__arm__) && defined(__VFP_FP__) && !defined(__thumb__)
    if(record120){
        unsigned output;
        __asm__ volatile("vmrs %0,fpscr":"=r"(output)::"memory");
        ddSolve120.copyFP137=output;ddSolve120.mesh137=dst;ddSolve120.bytes137=bytes;
    }
#endif
    if(ddPair.active){ddPair.data=d;ddPair.src=src;ddPair.dst=dst;ddPair.motion=motion;ddPair.framebits=framebits;ddPair.flags=d->worker.mFlags;ddPair.fp=fp;ddPair.bytes=bytes;}
    return dst;
}

// GM4P01 80221340 / 80221434 / 80221570. The native draw buffer submits
// geometry later than ItemObj::update. A mutable cluster shared by two
// Chomps would render both at the last BCK frame. Keep archive input shared,
// but decode a private worker + clock per J3DModel at model creation.
#include "Osako/ResMgr.h"
#include "Kaneshige/ExModel.h"
namespace {
const void *wanwanShape=nullptr,*wanwanClip=nullptr;
unsigned wanwanShapeBytes=0,wanwanClipBytes=0;
J3DModelData *wanwanModel=nullptr;int wanwanAnchor=-1;
}
extern "C" void ddWanwanLoad(J3DModelData *model){
    wanwanShape=wanwanClip=nullptr;wanwanShapeBytes=wanwanClipBytes=0;
    wanwanModel=model;wanwanAnchor=-1;
    if(!model)return;
    if(auto names=model->getJointName())wanwanAnchor=names->getIndex("pos_chn");
    auto archive=ResMgr::getArchive(ResMgr::mcArcMRAM);if(!archive)return;
    void *d=ResMgr::getPtr(ResMgr::mcArcMRAM,"/Item/wanwan.bls");
    void *a=ResMgr::getPtr(ResMgr::mcArcMRAM,"/Item/wanwan.blk");
    if(!d||!a)return;
    unsigned db=ddResidentBytes(d),ab=ddResidentBytes(a);
    if(!db)db=archive->getExpandedResSize(d);
    if(!ab)ab=archive->getExpandedResSize(a);
    if(db<80||ab<56||db>0x400000||ab>0x400000)return;
    wanwanShape=d;wanwanClip=a;wanwanShapeBytes=db;wanwanClipBytes=ab;
}
extern "C" bool ddWanwanAttach(ExModel *ex){
    if(!ex||!ex->mModel||!ex->mModelData||!ex->getModel()||!wanwanShape||ex->getModelData()!=wanwanModel)return false;
    auto m=ex->getModel();if(m->mDeformData)return true;
    auto d=ddLoadCluster(wanwanShape,wanwanShapeBytes);if(!d)return false;
    auto a=static_cast<J3DAnmCluster*>(ddLoadClusterMotion(wanwanClip,wanwanClipBytes));
    if(!a){delete static_cast<Data*>(d);return false;}
    if(!d->mClusterPointer || a->getFrameMax()<=0 ||
       (a->getKind()==J3DAnmKind_ClusterKey?static_cast<Motion*>(a)->tracks:static_cast<FullMotion*>(a)->tracks)!=d->mClusterPointer[0]._10){
        if(a->getKind()==J3DAnmKind_ClusterKey)delete static_cast<Motion*>(a);else delete static_cast<FullMotion*>(a);
        delete static_cast<Data*>(d);return false;
    }
    m->setDeformData(d,4);d->setAnm(a);return true;
}
extern "C" void ddWanwanFrame(ExModel *ex,float boneFrame){
    if(!ex||!ex->mModel||!ex->getModel())return;
    auto d=ex->getModel()->mDeformData;if(!d||!d->mClusterNum)return;
    auto clip=d->mClusterPointer[0].mDeformer->mAnmCluster;if(clip)clip->setFrame(boneFrame);
}
extern "C" int ddWanwanAnchorJoint(){return wanwanAnchor;}
