// PAL 80074f44..80075848. Each channel remembers its index in its own
// track bank. Removal only drops the enable bit, preserving the binding.
#include "JSystem/J3D/J3DMaterial.h"
#include "JSystem/J3D/J3DMaterialAnm.h"
#include "JSystem/J3D/J3DTexMtx.h"

namespace {
template<class F>
J3DErrType visit(J3DMaterialTable &table,const u16 *ids,unsigned count,F apply){
    if(count&&!ids)return JET_InvalidData;
    auto result=JET_Success;
    for(unsigned i=0;i<count;++i){
        unsigned id=ids[i];
        if(id==0xffff)continue;
        auto mat=id<table.mMaterialNum&&table.mMaterials?table.mMaterials[id]:nullptr;
        auto state=mat?mat->getMaterialAnm():nullptr;
        if(!state){result=JET_NoMatAnm;continue;}
        auto error=apply(*mat,*state,i);
        if(error!=JET_Success)result=error;
    }
    return result;
}
template<class T,class A>
void bindTrack(T &channel,A *anim,u16 i,bool enable){
    if(enable){
        if constexpr(__is_same(T,J3DTexNoAnm))channel._04=i;
        else channel.mIndex=i;
        channel.mAnm=anim;
    }
    channel.setAnmFlag(enable);
}
J3DErrType colors(J3DMaterialTable &t,J3DAnmColor *a,bool enable){
    return visit(t,a->mUpdateMaterialID,a->getUpdateMaterialNum(),
        [&](auto &,auto &state,unsigned i){
            bindTrack(state.mMatColAnmList[0],a,i,enable);
            return JET_Success;
        });
}
J3DErrType patterns(J3DMaterialTable &t,J3DAnmTexPattern *a,bool enable){
    return visit(t,a->mUpdateMaterialID,a->mUpdateMaterialNum,
        [&](auto &,auto &state,unsigned i){
            if(!a->mAnmTable)return JET_InvalidData;
            // This selector is a byte, not an endian-swapped halfword.
            unsigned unit=*(const u8*)a->mAnmTable[i].mData[1];
            if(unit>=8)return JET_InvalidData;
            bindTrack(state.mTexNoAnmList[unit],a,i,enable);
            return JET_Success;
        });
}
J3DErrType registers(J3DMaterialTable &t,J3DAnmTevRegKey *a,bool enable){
    auto color=visit(t,a->mCRegUpdateMaterialID,a->mCRegUpdateMaterialNum,
        [&](auto &,auto &state,unsigned i){
            if(!a->mCRegKeyTable)return JET_InvalidData;
            unsigned reg=a->mCRegKeyTable[i]._18[0];
            if(reg>=4)return JET_InvalidData;
            bindTrack(state.mTevColAnmList[reg],a,i,enable);
            return JET_Success;
        });
    auto konst=visit(t,a->mKRegUpdateMaterialID,a->mKRegUpdateMaterialNum,
        [&](auto &,auto &state,unsigned i){
            if(!a->mKRegKeyTable)return JET_InvalidData;
            unsigned reg=a->mKRegKeyTable[i]._18[0];
            if(reg>=4)return JET_InvalidData;
            bindTrack(state.mTevKColAnmList[reg],a,i,enable);
            return JET_Success;
        });
    return konst==JET_Success?color:konst;
}
}

J3DErrType J3DMaterialTable::entryMatColorAnimator(J3DAnmColor *a){
    return isLocked()?JET_LockedModelData:colors(*this,a,true);
}
void J3DMaterialTable::removeMatColorAnimator(J3DAnmColor *a){colors(*this,a,false);}
J3DErrType J3DMaterialTable::entryTexNoAnimator(J3DAnmTexPattern *a){
    return isLocked()?JET_LockedModelData:patterns(*this,a,true);
}
void J3DMaterialTable::removeTexNoAnimator(J3DAnmTexPattern *a){patterns(*this,a,false);}
J3DErrType J3DMaterialTable::entryTevRegAnimator(J3DAnmTevRegKey *a){
    return isLocked()?JET_LockedModelData:registers(*this,a,true);
}
void J3DMaterialTable::removeTevRegAnimator(J3DAnmTevRegKey *a){registers(*this,a,false);}

J3DErrType J3DMaterialTable::entryTexMtxAnimator(J3DAnmTextureSRTKey *a){
    if(isLocked())return JET_LockedModelData;
    auto count=a->getUpdateMaterialNum();
    // The original preflight allocates absent matrices and signals a retry
    // before binding any track. Preserve that two-pass behavior.
    auto status=visit(*this,a->mUpdateMaterialID,count,
        [&](auto &mat,auto &,unsigned i){
            if(!a->mUpdateTexMtxID)return JET_InvalidData;
            unsigned unit=a->mUpdateTexMtxID[i];
            if(unit==0xff)return JET_Success;
            auto gen=mat.getTexGenBlock();
            if(unit>=8||!gen||!a->_40)return JET_InvalidData;
            if(gen->getTexMtx(unit))return JET_Success;
            J3DTexMtxInfo info{};
            info.mProjection=1;
            info.mSRT={1,1,0,0,0};
            for(int k=0;k<4;++k)info.mEffectMtx[k][k]=1;
            gen->matrices[unit]=new J3DTexMtx(info);
            return JET_OutOfMemory;
        });
    if(status!=JET_Success)return status;
    return visit(*this,a->mUpdateMaterialID,count,
        [&](auto &mat,auto &state,unsigned i){
            unsigned unit=a->mUpdateTexMtxID[i];
            if(unit==0xff)return JET_Success;
            auto gen=mat.getTexGenBlock();
            gen->getTexCoord(unit)->setTexGenMtx(30+unit*3);
            auto &info=gen->getTexMtx(unit)->getTexMtxInfo();
            info.mInfo=(info.mInfo&63)|(a->mTexMtxCalcType<<7);
            info.mCenter=a->_40[i];
            bindTrack(state.mTexMtxAnmList[unit],a,i,true);
            return JET_Success;
        });
}
void J3DMaterialTable::removeTexMtxAnimator(J3DAnmTextureSRTKey *a){
    visit(*this,a->mUpdateMaterialID,a->getUpdateMaterialNum(),
        [&](auto &,auto &state,unsigned i){
            if(a->mUpdateTexMtxID && a->mUpdateTexMtxID[i]<8)
                state.mTexMtxAnmList[a->mUpdateTexMtxID[i]].setAnmFlag(false);
            return JET_Success;
        });
}
