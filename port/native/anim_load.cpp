// Load PAL material tracks once. Store native tables and writable material
// indices with the animation in a single heap allocation. Leave RARC intact.
#include "JSystem/J3D/J3DMaterialAnm.h"
#include "JSystem/JKernel/JKRHeap.h"

namespace {
using Bytes=const u8*;
unsigned h(Bytes p){return unsigned(p[0])<<8|p[1];}
unsigned w(Bytes p){return h(p)<<16|h(p+2);}
struct Block {
    Bytes p;
    unsigned size,header;
    Bytes data(unsigned field,unsigned bytes)const{
        unsigned start=w(p+field);
        if(!bytes||start<header||start>size||bytes>size-start)return nullptr;
        return p+start;
    }
};
struct Part {
    Bytes p;
    unsigned bytes;
    bool read(Block b,unsigned field,unsigned n){
        p=b.data(field,n);bytes=n;
        return !n||p;
    }
    bool names(Block b,unsigned field,unsigned n){
        if(!n)return true;
        if(!read(b,field,4+n*4)||h(p)!=n)return false;
        unsigned limit=b.size-(p-b.p);
        for(unsigned i=0;i<n;i++){
            unsigned offset=h(p+6+i*4);
            if(offset<4+n*4||offset>=limit)return false;
            auto end=(Bytes)__builtin_memchr(p+offset,0,limit-offset);
            if(!end)return false;
            if(unsigned(end-p)>=bytes)bytes=end-p+1;
        }
        return true;
    }
    unsigned space()const{return (bytes+3)&~3u;}
    // Some tables end each row with four byte-sized fields.
    void *copy(u8 *&next,unsigned width,unsigned row=0,unsigned trailer=0)const{
        if(!bytes)return nullptr;
        auto dest=next;
        next+=space();
        if(!row)row=bytes;
        for(unsigned j=0;j<bytes;j+=row){
            for(unsigned i=j;i<j+row-trailer;i+=width){
                if(width==4){u32 v=w(p+i);__builtin_memcpy(dest+i,&v,4);}
                else if(width==2){u16 v=h(p+i);__builtin_memcpy(dest+i,&v,2);}
                else dest[i]=p[i];
            }
            if(trailer)__builtin_memcpy(dest+j+row-trailer,p+j+row-trailer,trailer);
        }
        return dest;
    }
    void install(u8 *&next,JUTNameTab &tab,unsigned count)const{
        if(bytes)tab.setResource((ResNTAB*)copy(next,2,bytes,bytes-4-count*4));
    }
};
bool validKey(Bytes row,unsigned count){
    unsigned len=h(row),start=h(row+2);
    if(!len)return true;
    if(len>1){
        unsigned type=h(row+4);
        if(type>1)return false;
        len*=3+type;
    }
    return start<=count&&len<=count-start;
}
struct Plan {
    Block b;
    Part table[2],ids[2],names[2],values[8],matrices,centers;
    unsigned count[2],pool[8];
    template<class T>T *make(u8 *&next){
        unsigned bytes=sizeof(T)+matrices.space()+centers.space();
        for(int j=0;j<2;j++)bytes+=table[j].space()+ids[j].space()+names[j].space();
        for(auto &v:values)bytes+=v.space();
        void *mem=::operator new(bytes);
        if(!mem)return nullptr;
        T *a=new(mem) T();
        next=(u8*)(a+1);
        a->mAttribute=b.p[8];a->mMaxFrame=h(b.p+(b.header==52?12:10));
        return a;
    }
    bool targets(unsigned j,unsigned t,unsigned id,unsigned name,unsigned row){
        return table[j].read(b,t,count[j]*row)&&ids[j].read(b,id,2*count[j])
            &&names[j].names(b,name,count[j]);
    }
    bool samples(unsigned i,unsigned field,unsigned off,unsigned width){
        pool[i]=h(b.p+field);
        return values[i].read(b,off,pool[i]*width);
    }
    J3DAnmBase *pattern(){
        unsigned n=count[0]=h(b.p+12);
        if(!n||!targets(0,16,24,28,8)||!samples(0,14,20,2))return nullptr;
        for(unsigned i=0;i<n;i++){
            auto row=table[0].p+i*8;
            if(!h(row)||h(row)+h(row+2)>pool[0]||row[4]>=8)return nullptr;
        }
        u8 *next;
        auto a=make<J3DAnmTexPattern>(next);
        if(!a)return nullptr;
        a->mUpdateMaterialNum=n;a->_14=pool[0];
        a->mAnmTable=(J3DAnmTexPatternFullTable*)table[0].copy(next,2,8,4);
        a->_0C=(u16*)values[0].copy(next,2);
        a->mUpdateMaterialID=(u16*)ids[0].copy(next,2);
        names[0].install(next,a->mNameTab,n);
        return a;
    }
    J3DAnmBase *texture(){
        unsigned tracks=h(b.p+12),n=count[0]=tracks/3;
        // None of the PAL course or character clips have post-transform tracks.
        if(!n||tracks%3||b.p[9]>15||h(b.p+52)||!targets(0,20,24,28,54)
           ||!matrices.read(b,32,n)||!centers.read(b,36,n*12))return nullptr;
        for(unsigned j=0;j<3;j++)if(!samples(j,14+j*2,40+j*4,j==1?2:4))return nullptr;
        for(unsigned i=0;i<n;i++)if(matrices.p[i]>=8)return nullptr;
        for(unsigned i=0;i<tracks*3;i++)
            if(!validKey(table[0].p+i*6,pool[i%3]))return nullptr;
        u8 *next;
        auto a=make<J3DAnmTextureSRTKey>(next);
        if(!a)return nullptr;
        a->_0C=b.p[9];a->mUpdateMaterialNum=tracks;
        a->_16=pool[0];a->_18=pool[1];a->_1A=pool[2];
        a->_10=(J3DAnmTransformKeyTable*)table[0].copy(next,2);
        a->mUpdateMaterialID=(u16*)ids[0].copy(next,2);
        names[0].install(next,a->_30,n);
        a->mUpdateTexMtxID=(u8*)matrices.copy(next,1);
        a->_40=(Vec*)centers.copy(next,4);
        a->_1C=(float*)values[0].copy(next,4);
        a->_20=(s16*)values[1].copy(next,2);
        a->_24=(float*)values[2].copy(next,4);
        a->_5C=nullptr;a->_60=nullptr;a->_74=nullptr;
        a->mTexMtxCalcType=w(b.p+92);
        return a;
    }
    J3DAnmBase *colors(){
        unsigned n=count[0]=h(b.p+14);
        if(!n||!targets(0,24,28,32,24))return nullptr;
        for(unsigned j=0;j<4;j++)if(!samples(j,16+2*j,36+4*j,2))return nullptr;
        for(unsigned i=0;i<4*n;i++)
            if(!validKey(table[0].p+i*6,pool[i%4]))return nullptr;
        u8 *next;
        auto a=make<J3DAnmColorKey>(next);
        if(!a)return nullptr;
        a->mUpdateMaterialNum=n;
        a->_0C=pool[0];a->_0E=pool[1];a->_10=pool[2];a->_12=pool[3];
        a->mTable=(J3DAnmColorKeyTable*)table[0].copy(next,2);
        a->mUpdateMaterialID=(u16*)ids[0].copy(next,2);
        names[0].install(next,a->mNameTab,n);
        a->_2C=(s16*)values[0].copy(next,2);a->_30=(s16*)values[1].copy(next,2);
        a->_34=(s16*)values[2].copy(next,2);a->_38=(s16*)values[3].copy(next,2);
        return a;
    }
    J3DAnmBase *registers(){
        for(unsigned i=0;i<8;i++)if(!samples(i,16+2*i,56+4*i,2))return nullptr;
        for(unsigned j=0;j<2;j++){
            count[j]=h(b.p+12+2*j);
            if(!targets(j,32+4*j,40+4*j,48+4*j,28))return nullptr;
            for(unsigned i=0;i<count[j];i++){
                auto row=table[j].p+28*i;
                if(row[24]>=4)return nullptr;
                for(unsigned c=0;c<4;c++)if(!validKey(row+c*6,pool[4*j+c]))return nullptr;
            }
        }
        if(!count[0]&&!count[1])return nullptr;
        u8 *next;
        auto a=make<J3DAnmTevRegKey>(next);
        if(!a)return nullptr;
        a->mCRegUpdateMaterialNum=count[0];a->mKRegUpdateMaterialNum=count[1];
        a->mCRegKeyTable=(J3DAnmCRegKeyTable*)table[0].copy(next,2,28,4);
        a->mKRegKeyTable=(J3DAnmKRegKeyTable*)table[1].copy(next,2,28,4);
        a->mCRegUpdateMaterialID=(u16*)ids[0].copy(next,2);
        a->mKRegUpdateMaterialID=(u16*)ids[1].copy(next,2);
        names[0].install(next,a->mCRegNameTable,count[0]);
        names[1].install(next,a->mKRegNameTable,count[1]);
        a->_10=pool[0];a->_12=pool[1];a->_14=pool[2];a->_16=pool[3];
        a->_18=pool[4];a->_1A=pool[5];a->_1C=pool[6];a->_1E=pool[7];
        a->mCRedVals=(s16*)values[0].copy(next,2);a->mCGreenVals=(s16*)values[1].copy(next,2);
        a->mCBlueVals=(s16*)values[2].copy(next,2);a->mCAlphaVals=(s16*)values[3].copy(next,2);
        a->mKRedVals=(s16*)values[4].copy(next,2);a->mKGreenVals=(s16*)values[5].copy(next,2);
        a->mKBlueVals=(s16*)values[6].copy(next,2);a->mKAlphaVals=(s16*)values[7].copy(next,2);
        return a;
    }
};
}
extern "C" J3DAnmBase *ddLoadMaterialMotion(const void *source,unsigned capacity){
    auto src=(Bytes)source;
    if(!src||capacity<64||w(src)!=0x4a334431||w(src+12)!=1)return nullptr;
    unsigned file=w(src+8),type=w(src+4);
    if(file<64||file>capacity)return nullptr;
    auto b=src+32;
    unsigned tag=w(b),size=w(b+4),header;
    if(type=='btp1'&&tag=='TPT1')header=32;
    else if(type=='btk1'&&tag=='TTK1')header=96;
    else if(type=='bpk1'&&tag=='PAK1')header=52;
    else if(type=='brk1'&&tag=='TRK1')header=88;
    else return nullptr;
    // PAL BTKs sometimes count a few final padding bytes past EOF.
    if(size>file-32){
        if(header!=96||size-(file-32)>=32)return nullptr;
        size=file-32;
    }
    if(size<header||h(b+(header==52?12:10))>32767)return nullptr;
    Plan plan{};
    plan.b={b,size,header};
    switch(header){
    case 32:return plan.pattern();
    case 96:return plan.texture();
    case 52:return plan.colors();
    default:return plan.registers();
    }
}
