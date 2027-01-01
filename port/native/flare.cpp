// PAL 8026e930..8026fe10. Texture objects are shared across views and
// instances. Each view retains independent positions and fade clocks.
#include "Shiraiwa/LensFlare.h"
#include "Shiraiwa/SiUtil.h"
#include "Sato/ObjUtility.h"
#include "Kaneshige/RaceMgr.h"
#include "Yamamoto/kartCamera.h"
#include "JSystem/JUtility/JUTTexture.h"
#include "JSystem/J2D/J2DGrafContext.h"
#include "flare_state.h"

TLensFlareSupervisor *TLensFlare::sSupervisor;
const char *TLensFlareSupervisor::fileName[4]={
    "/Objects/mk_LensFX01.bti","/Objects/mk_LensFX02.bti",
    "/Objects/mk_LensFX03.bti","/Objects/mk_LensFX04.bti"
};
TLensFlareSupervisor::~TLensFlareSupervisor(){
    for(auto image:images)delete image;
}
void TLensFlareSupervisor::entry(TLensFlare *o){entries.append(&o->link);}
void TLensFlareSupervisor::load(){
    for(int i=0;i<4;++i){
        auto raw=(ResTIMG*)ObjUtility::getPtrCourseArc(const_cast<char*>(fileName[i]));
        if(raw){
            if(!images[i])images[i]=new JUTTexture();
            images[i]->storeTIMG(raw,u8(0));
        }else{delete images[i];images[i]=nullptr;}
    }
}
TLensFlare::TLensFlare(const CrsData::SObject &o):TMapObjHioNode(o),link(this){
    if(!sSupervisor)sSupervisor=new TLensFlareSupervisor;
    sSupervisor->entry(this);
    viewCount=RCMGetManager()->getConsoleNumber();
    views=new DDFlareView[viewCount]{};
}
// A140 Z. Never retain a dead/reinitialized view.
extern "C" void ddFlareDrop140(DDFlareView *);
extern "C" void ddFlareBarrier140();
TLensFlare::~TLensFlare(){
    for(u32 i=0;i<viewCount;i++)ddFlareDrop140(views+i);
    delete[] views;
    if(sSupervisor){
        sSupervisor->entries.remove(&link);
        if(!sSupervisor->entries.getFirst())sSupervisor=nullptr;
    }
}
GeographyObj *ddNewLensFlare(const CrsData::SObject &o){return new TLensFlare(o);}
void TLensFlare::reset(){
    resetObject();
    auto param=[](u8 x,int fallback){return x?int(x):fallback;};
    for(u32 i=0;i<viewCount;i++){
        auto &v=views[i];
        ddFlareDrop140(&v);
        v={};v.view=i;v.x=v.y=-1;
        v.maxAlpha=param(mObjData->mParam1,40);
        v.red=param(mObjData->mParam2,192);
        v.green=param(mObjData->mParam3,192);
        v.blue=param(mObjData->mParam4,192);
        v.screenMax=v.screenMin=param(mObjData->mParam5,100);
        JGeometry::TBox2f box;
        SiUtil::getViewport(&box,i,viewCount);
        v.left=box.i.x;v.top=box.i.y;v.right=box.f.x;v.bottom=box.f.y;
        ddFlareInitLayout(v);
    }
}
void TLensFlare::calc(){
    for(u32 i=0;i<viewCount;i++)ddFlareCalc(views[i],mPos);
}

void TLensFlareSupervisor::setupGX(){
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_FALSE,GX_ALWAYS,GX_FALSE);
    GXSetAlphaCompare(GX_ALWAYS,0,GX_AOP_AND,GX_ALWAYS,0);
    GXSetBlendMode(GX_BM_BLEND,GX_BL_SRCALPHA,GX_BL_ONE,GX_LO_NOOP);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS,GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0,GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0,GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_POS,GX_POS_XY,GX_F32,0);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_CLR0,GX_CLR_RGBA,GX_RGBA8,0);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_TEX0,GX_TEX_ST,GX_S8,0); // PAL: normalized 0..2, both axes mirror the original BTI
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0,GX_FALSE,GX_SRC_REG,GX_SRC_VTX,0,GX_DF_NONE,GX_AF_NONE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0,GX_TG_MTX2x4,GX_TG_TEX0,GX_IDENTITY,GX_FALSE,GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevOrder(GX_TEVSTAGE0,GX_TEXCOORD0,GX_TEXMAP0,GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0,GX_MODULATE);
}
namespace {
void quad(float x,float y,float w,float h,u32 color,bool textured){
    GXBegin(GX_QUADS,GX_VTXFMT0,4);
    for(int i=0;i<4;i++){
        bool right=i==1||i==2,bottom=i>=2;
        GXPosition2f32(right?x+w:x,bottom?y+h:y);
        GXColor1u32(color);
        if(textured)GXTexCoord2s8(right?2:0,bottom?2:0);
    }
    GXEnd();
}
}
extern "C" void ddFlareSubmit(const DDFlareView &v,JUTTexture **images,float left,float top){
    Mtx matrix;
    if(v.alpha>0){
        PSMTXRotRad(matrix,'z',v.angle);
        matrix[0][3]=v.x-left;
        matrix[1][3]=v.y-top;
        GXLoadPosMtxImm(matrix,0);GXSetCurrentMtx(0);
        for(const auto &sprite:v.sprites){
            if(sprite.texture<0)continue;
            auto image=images[sprite.texture];
            if(!image)continue;
            image->load(GX_TEXMAP0);
            float w=.6f*image->getWidth()*sprite.scaleX;
            float h=.6f*image->getHeight()*sprite.scaleY;
            GXSetTevColorIn(GX_TEVSTAGE0,GX_CC_ZERO,GX_CC_ZERO,GX_CC_ZERO,
                            sprite.tinted?GX_CC_RASC:GX_CC_TEXC);
            quad(sprite.x-.5f*w,sprite.y-.5f*h,w,h,sprite.rgba|v.alpha,true);
        }
    }
    if(v.screenAlpha>0){
        PSMTXIdentity(matrix);GXLoadPosMtxImm(matrix,0);GXSetCurrentMtx(0);
        GXSetVtxDesc(GX_VA_TEX0,GX_NONE);
        GXSetNumTexGens(0);
        GXSetTevOrder(GX_TEVSTAGE0,GX_TEXCOORD_NULL,GX_TEXMAP_NULL,GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0,GX_PASSCLR);
        quad(0,0,v.right-v.left,v.bottom-v.top,(u32(v.red)<<24)|(u32(v.green)<<16)|(u32(v.blue)<<8)|v.screenAlpha,false);
    }
}
void TLensFlare::draw(u32 i){
    ddFlareBarrier140();
    if(i>=viewCount)return;
    auto cam=RCMGetCamera(i);
    ddFlareSubmit(views[i],sSupervisor->images,cam->GetVpPosv(),cam->GetVpPosh());
}
void TLensFlareSupervisor::draw(u32 i){
    ddFlareBarrier140();
    for(auto l=entries.getFirst();l;l=l->getNext()){
        auto o=l->getObject();
        if(i>=o->viewCount)continue;
        auto &v=o->views[i];
        if(!v.alpha&&!v.screenAlpha)continue;
        auto cam=RCMGetCamera(i);
        J2DOrthoGraph graph(cam->GetPosv(),cam->GetPosh(),cam->GetWidth(),cam->GetHeight(),-1,1);
        graph.setPort();
        setupGX();
        o->draw(i);
        break; // PAL line succeeds if either the sprite chain or full-view wash drew
    }
}
