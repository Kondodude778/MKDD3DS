// PAL 802308cc..80231074. Resolve each track against this model before
// attaching any animator. A material may be shared by several tracks.
#include "JSystem/J3D/J3DAnmLoader.h"
#include "JSystem/J3D/J3DModelLoader.h"
#include "Sato/J3DAnmObject.h"

namespace {
bool prepare(J3DModelData *model,const JUTNameTab &names,u16 *ids,u16 count){
    if(!count)return true;
    const auto *table=model->getMaterialName();
    if(!ids||!table||!table->getResNameTable()||!names.getResNameTable()||names.mNameNum<count)return false;
    for(u16 i=0;i<count;++i){
        const int index=table->getIndex(names.getName(i));
        if(index<0||index>=model->getMaterialNum())return false;
        ids[i]=index;
        auto *mat=model->getMaterialNodePointer(index);
        if(!mat)return false;
        if(!mat->getMaterialAnm()){
            auto *state=new J3DMaterialAnm;
            if(!state)return false;
            mat->change();
            mat->setMaterialAnm(state);
        }
    }
    return true;
}
template<class T>
T *load(T **out,J3DModelData *model,void *data,J3DAnmKind expected){
    if(!out)return nullptr;
    *out=nullptr;
    if(!model||!data)return nullptr;
    auto *a=J3DAnmLoaderDataBase::load(data,J3DLOADER_UNK_FLAG0);
    if(!a)return nullptr;
    const auto kind=a->getKind();
    if(kind!=expected && !(expected==J3DAnmKind_Color && (kind==J3DAnmKind_ColorKey||kind==J3DAnmKind_ColorFull)))return nullptr;
    return static_cast<T*>(a);
}
}
void J3DAnmObjMaterial::setupColorAnmData(J3DAnmColor **out,J3DModelData *model,void *data){
    auto *a=load(out,model,data,J3DAnmKind_Color);
    if(!a||!prepare(model,a->mNameTab,a->mUpdateMaterialID,a->getUpdateMaterialNum()))return;
    model->getMaterialTable().entryMatColorAnimator(*out=a);
}
void J3DAnmObjMaterial::setupTexSRTAnmData(J3DAnmTextureSRTKey **out,J3DModelData *model,void *data){
    auto *a=load(out,model,data,J3DAnmKind_TextureSRTKey);
    if(!a||!prepare(model,a->_30,a->mUpdateMaterialID,a->getUpdateMaterialNum()))return;
    auto &table=model->getMaterialTable();
    auto status=table.entryTexMtxAnimator(a);
    if(status==JET_OutOfMemory)status=table.entryTexMtxAnimator(a);
    if(status==JET_Success)*out=a;
}
void J3DAnmObjMaterial::setupTexPatternAnmData(J3DAnmTexPattern **out,J3DModelData *model,void *data){
    auto *a=load(out,model,data,J3DAnmKind_TexPattern);
    if(!a||!prepare(model,a->mNameTab,a->mUpdateMaterialID,a->mUpdateMaterialNum))return;
    model->getMaterialTable().entryTexNoAnimator(*out=a);
}
void J3DAnmObjMaterial::setupTevRegAnmData(J3DAnmTevRegKey **out,J3DModelData *model,void *data){
    auto *a=load(out,model,data,J3DAnmKind_TevRegKey);
    if(!a||!prepare(model,a->mCRegNameTable,a->mCRegUpdateMaterialID,a->getCRegUpdateMaterialNum())
         ||!prepare(model,a->mKRegNameTable,a->mKRegUpdateMaterialID,a->getKRegUpdateMaterialNum()))return;
    model->getMaterialTable().entryTevRegAnimator(*out=a);
}

// PAL 8022160c updates the cluster animation before the deform pass.
void J3DAnmObjCluster::anmFrameProc(){
    mAnmBase->setFrame(mFrameCtrl.getFrame());
}
