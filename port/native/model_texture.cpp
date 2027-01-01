#include "texture.h"
#include "JSystem/J3D/J3DTexture.h"
J3DTexture::~J3DTexture()=default;
void J3DTexture::loadGX(u16 index,GXTexMapID map)const{
    if(index>=mNum||!mRes||(unsigned)map>=8)return;
    const ResTIMG &r=mRes[index];
    const u8 *base=(const u8*)&r;
    const void *pixels=base+(u32)r.mImageDataOffset;
    unsigned slot=255;
    if(r.mTextureFormat>=8&&r.mTextureFormat<=10){
        GXTlutObj lut;
        slot=r.mTextureFormat==10?16+(map&3):map;
        GXInitTlutObj(&lut,base+(u32)r.mPaletteOffset,(GXTlutFmt)r.mLutFormat,r.mPaletteEntryCount);
        GXLoadTlut(&lut,slot);
    }
    // A143 Carry the bound BMD header through the J3D override, keeping
    // owner and validated levels only for an exact storage identity.
    // No cross-frame cache. Read all source words before changing the slot.
#if defined(__arm__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    static_assert(sizeof(DDImage)==32 && __builtin_offsetof(DDImage,fmt)==8 &&
                  __builtin_offsetof(DDImage,min)==12 && __builtin_offsetof(DDImage,clamp)==28);
    static_assert(__builtin_offsetof(ResTIMG,mWrapS)==6 && __builtin_offsetof(ResTIMG,mMinFilterType)==20 &&
                  __builtin_offsetof(ResTIMG,mIsBiasClamp)==18);
    DDImage &bound=ddTextures.image[map];
    const unsigned w=r.mSizeX,h=r.mSizeY;
    const unsigned dims=w|(h<<16);
    unsigned oldDims;__builtin_memcpy(&oldDims,&bound.w,4);
    const bool same=bound.data==pixels&&oldDims==dims&&bound.fmt==r.mTextureFormat;
    const unsigned mip=(same&&r.mIsMIPmapEnabled&&bound.mip)?bound.mip:r.mIsMIPmapEnabled;
    u16 wrap,filter,flags;
    __builtin_memcpy(&wrap,base+6,2);__builtin_memcpy(&filter,base+20,2);__builtin_memcpy(&flags,base+18,2);
    const unsigned modes=unsigned(r.mTextureFormat)|(unsigned(wrap)<<8)|(mip<<24);
    const unsigned filters=unsigned(filter)|(slot<<16)|(unsigned(r.mDoEdgeLOD)<<24);
    const unsigned extra=unsigned(flags)|(same?unsigned(bound.assetId)<<16:0);
    const float low=r.mMinLOD/8.f,high=r.mMaxLOD/8.f,bias=(s16)r.mLODBias/100.f;
    if(!same){
        bound.data=static_cast<const u8*>(pixels);
        __builtin_memcpy(&bound.w,&dims,4);
    }
    __builtin_memcpy(&bound.fmt,&modes,4);
    __builtin_memcpy(&bound.min,&filters,4);
    __builtin_memcpy(&bound.clamp,&extra,4);
    // DD_GX_EYE_LOD150: the exact parsed image identity must still be live.
    // No hundredth-unit BTI can independently equal the tagged binary fraction -49/32.
    const bool originalEye=(s16)r.mLODBias==-156&&same&&bound.assetId&&
        bound.fmt==2&&w==256&&h==1024&&mip==11&&bound.bias==-49.f/32.f;
    bound.low=low;bound.high=high;bound.bias=originalEye?-49.f/32.f:bias;
#else
    // texture.c copies these fields, including the LOD flags, unchanged.
    DDImage next{};
    next.data=static_cast<const u8*>(pixels);next.w=r.mSizeX;next.h=r.mSizeY;
    next.fmt=r.mTextureFormat;next.s=r.mWrapS;next.t=r.mWrapT;
    next.mip=r.mIsMIPmapEnabled;next.slot=slot;
    next.min=r.mMinFilterType;next.mag=r.mMagFilterType;
    next.low=r.mMinLOD/8.f;next.high=r.mMaxLOD/8.f;
    next.bias=(s16)r.mLODBias/100.f;
    next.clamp=r.mIsBiasClamp;next.edge=r.mDoEdgeLOD;next.aniso=r.mIsMaxAnisotropy;
    // ddBindState installs the BMD image before the optional J3D override.
    // Keep its identity only for unchanged pixel storage and dimensions.
    DDImage &prev=ddTextures.image[map];
    if(prev.data==pixels&&prev.w==next.w&&prev.h==next.h&&prev.fmt==next.fmt){
        next.assetId=prev.assetId;
        if((s16)r.mLODBias==-156&&next.assetId&&next.fmt==2&&next.w==256&&next.h==1024&&
           prev.mip==11&&r.mIsMIPmapEnabled&&prev.bias==-49.f/32.f)next.bias=-49.f/32.f;
        if(next.mip&&prev.mip)next.mip=prev.mip;
    }
    prev=next;
#endif
}
