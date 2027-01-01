#include "JSystem/J3D/J3DModel.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "mesh.h"

u8 *J3DShape::sOldVcdVatCmd;
u8 J3DShape::sEnvelopeFlag;
extern "C" unsigned ddShapeRejected;
unsigned ddShapeRejected;

// Use placement construction so shape and group metadata can be owned by
// the same JKR heap as the rest of the model. No per-frame heap traffic.
extern "C" unsigned ddAttachShapes(J3DShapeTable *table,const DDMesh *mesh,
                                   J3DDrawMtxData *draw,void *storage,unsigned capacity){
    if(!mesh||!mesh->shapeCount||mesh->shapeCount>65535)return 0;
    unsigned size=mesh->shapeCount*(sizeof(J3DShape*)+sizeof(J3DShape));
    if(!storage)return size;
    if(!table||!draw||capacity<size||((u32)storage&3))return 0;
    auto items=static_cast<J3DShape**>(storage);
    auto shapes=reinterpret_cast<J3DShape*>(items+mesh->shapeCount);
    auto ranges=reinterpret_cast<const DDMeshShape*>((const u8*)mesh+mesh->shapes);
    for(unsigned i=0;i<mesh->shapeCount;i++){
        auto *s=items[i]=new(shapes+i) J3DShape();
        const auto &r=ranges[i];
        s->mId=i;s->mMtxGroupNum=r.count;s->mDrawMtxData=draw;
        // DD99 original PNMTXIDX: 80050D48..0DC0 examines GX_VA_PNMTXIDX with nonzero format.
        // ddReadMesh already validated each field and stored this exact presence bit.
        s->_48=(r.attributes&1u)!=0;
        s->mRadius=r.radius;
        s->mMin={r.min[0],r.min[1],r.min[2]};
        s->mMax={r.max[0],r.max[1],r.max[2]};
        s->nativeMesh=mesh;
        // Native identity for the old descriptor-cache comparisons.
        s->mVcdVatCmd=(u8*)&r;
    }
    table->mCount=mesh->shapeCount;table->mItems=items;
    return size;
}
extern "C" void ddShapeView(J3DShape *shape,J3DMtxBuffer *buffer){
    shape->nativeBuffer=buffer;
}
void J3DShape::loadPreDrawSetting() const{
    sOldVcdVatCmd=mVcdVatCmd;
    // Original 80050ED0..0F6C only emits previous cache; it does not replace the last drawFast marker.
}
void J3DShape::simpleDrawCache()const{
    if(mFlags&IsHidden)return;
    if(sOldVcdVatCmd!=mVcdVatCmd)loadPreDrawSetting();
    if(!ddDrawSimple(nativeMesh,mId))ddShapeRejected++;
}
void J3DShape::simpleDraw()const{simpleDrawCache();}
void J3DShape::drawFast()const{
    if(mFlags&IsHidden)return;
    sEnvelopeFlag=_48; // original drawFast publishes this shape byte at 8005110C
    ddNormalView(nativeBuffer&&nativeBuffer->getNrmMtxPtrPtr()?nativeBuffer->getNrmMtxPtr():nullptr);
    if(!nativeBuffer||!mDrawMtxData||!nativeBuffer->getDrawMtxPtrPtr()||
       !ddDrawShape(nativeMesh,mId,nativeBuffer->getDrawMtxPtr(),mDrawMtxData->mCount))
        ddShapeRejected++;
}
void J3DShape::draw()const{loadPreDrawSetting();drawFast();}

#include "material.h"
// Model-local INF1 order is supplied by the caller. Animated instances can
// substitute their own table without writing the shared shape's view pointer.
extern "C" int ddDrawMaterial(const DDMaterials *materials,unsigned id,
                              J3DShapeTable *shapes,J3DMtxBuffer *view){
    if(!materials||id>=materials->count||!shapes||!view)return 0;
    const DDMaterial &m=materials->items[id];
    if(m.shape>=shapes->mCount||!shapes->mItems[m.shape])return 0;
    auto shape=shapes->mItems[m.shape];
    if(shape->mFlags&J3DShape::IsHidden)return 1;
    if(!shape->mDrawMtxData||!view->getDrawMtxPtrPtr()||!ddBindMaterial(materials,id))return 0;
    ddNormalView(view->getNrmMtxPtrPtr()?view->getNrmMtxPtr():nullptr);
    return ddDrawShape(shape->nativeMesh,m.shape,view->getDrawMtxPtr(),shape->mDrawMtxData->mCount);
}

#include "model_asset.h"
extern "C" unsigned ddPrepareModel(const void *src,unsigned size,DDModelAsset *out,unsigned available){
    unsigned materialBytes=ddReadMaterials(src,size,nullptr,0);
    unsigned rigBytes=ddReadSkeleton(nullptr,src,size,nullptr,0);
    if(!materialBytes||!rigBytes)return 0;
    rigBytes=(rigBytes+3)&~3u;
    unsigned base=sizeof(DDModelAsset)+sizeof(J3DJointTree)+sizeof(J3DShapeTable);
    // One shape per MAT3 entry is checked again after mesh packing.
    unsigned count=0;
    if(!out){
        // The mesh query computes packed geometry, so avoid repeating it
        // merely to obtain a count already present in the MAT3 header.
        count=ddMaterialCount(src,size);
        if(!count)return 0;
        return base+rigBytes+materialBytes+count*(sizeof(J3DShape*)+sizeof(J3DShape));
    }
    if(((u32)out&3)||available<base+rigBytes+materialBytes)return 0;
    auto tree=(J3DJointTree*)(out+1);
    auto shapes=(J3DShapeTable*)(tree+1);
    auto materials=(DDMaterials*)(shapes+1);
    auto rig=(u8*)materials+materialBytes;
    if(!ddReadMaterials(src,size,materials,materialBytes))return 0;
    unsigned used=base+rigBytes+materialBytes;
    count=materials->count;
    unsigned shapeBytes=count*(sizeof(J3DShape*)+sizeof(J3DShape));
    if(shapeBytes>available-used)return 0;
    new(tree) J3DJointTree();
    new(shapes) J3DShapeTable();
    if(!ddReadSkeleton(tree,src,size,rig,rigBytes))return 0;
    // Use the future pointer array as scratch to check ownership.
    auto seen=rig+rigBytes;
    __builtin_memset(seen,0,count);
    for(unsigned i=0;i<count;i++){
        const auto &m=materials->items[i];
        if(m.shape>=count||seen[m.shape]||m.joint>=tree->mJointCnt)return 0;
        seen[m.shape]=1;
    }
    auto mesh=ddCreateModelMesh(src,size,materials);
    if(!mesh)return 0;
    if(mesh->shapeCount!=count||
       !ddAttachShapes(shapes,mesh,&tree->mMtxData,seen,shapeBytes)){
        ddRetireMesh(mesh);return 0;
    }
    *out={mesh,materials,shapes,tree};
    return used+shapeBytes;
}
extern "C" void ddRetireModel(DDModelAsset *a){
    if(!a||!a->mesh)return;
    ddRetireMesh(a->mesh);
    a->shapes->~J3DShapeTable();
    a->tree->~J3DJointTree();
    *a={};
}
