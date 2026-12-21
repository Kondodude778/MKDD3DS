#include "texture.h"
#include "JSystem/J3D/J3DTexture.h"
J3DTexture::~J3DTexture()=default;
void J3DTexture::loadGX(u16 index,GXTexMapID map)const{
    if(index>=mNum||!mRes||(unsigned)map>=8)return;
    const ResTIMG &r=mRes[index];
    const u8 *base=(const u8*)&r;
    const void *pixels=base+(u32)r.mImageDataOffset;
    GXTexObj obj;
    if(r.mTextureFormat>=8&&r.mTextureFormat<=10){
        GXTlutObj lut;
        unsigned slot=r.mTextureFormat==10?16+(map&3):map;
        GXInitTlutObj(&lut,base+(u32)r.mPaletteOffset,(GXTlutFmt)r.mLutFormat,r.mPaletteEntryCount);
        GXLoadTlut(&lut,slot);
        GXInitTexObjCI(&obj,pixels,r.mSizeX,r.mSizeY,(GXCITexFmt)r.mTextureFormat,
                       (GXTexWrapMode)r.mWrapS,(GXTexWrapMode)r.mWrapT,r.mIsMIPmapEnabled,slot);
    }else GXInitTexObj(&obj,pixels,r.mSizeX,r.mSizeY,r.mTextureFormat,
                       (GXTexWrapMode)r.mWrapS,(GXTexWrapMode)r.mWrapT,r.mIsMIPmapEnabled);
    GXInitTexObjLOD(&obj,(GXTexFilter)r.mMinFilterType,(GXTexFilter)r.mMagFilterType,
                    r.mMinLOD/8.f,r.mMaxLOD/8.f,(s16)r.mLODBias/100.f,
                    r.mIsBiasClamp,r.mDoEdgeLOD,(GXAnisotropy)r.mIsMaxAnisotropy);
    // ddBindState installs the BMD image before the optional J3D override.
    // Keep its identity only for unchanged pixel storage and dimensions.
    DDImage original=ddTextures.image[map];
    GXLoadTexObj(&obj,map);
    DDImage &bound=ddTextures.image[map];
    if(original.data==pixels&&original.w==bound.w&&original.h==bound.h&&original.fmt==bound.fmt)
        bound.assetId=original.assetId;
}
