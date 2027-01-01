// RaceDrawer PAL 801a0620, 801a0728, 801a0734. The balloon body pass
// precedes the GX string pass. Both drawPrim and drawString are literal
// blr instructions in this release (801f54d0 and 8027e988).
#include "Sato/GeographyObjMgr.h"
#include "Kaneshige/LightMgr.h"
#include "Kaneshige/SimpleDrawer.h"

static_assert(__builtin_offsetof(TBalloonSupervisor,ddStrings)==0x28);
static_assert(__builtin_offsetof(TBalloonString,ddBalloons)==0x1bc);
static_assert(__builtin_offsetof(TBalloon,ddMotion)==0x14c);
static_assert(__builtin_offsetof(TBalloon,ddHidden)==0x17c);

TBalloonSupervisor *TBalloonString::sSupervisor;
#include "teststring.h"
TTestStrSupervisor *ddTestStrSupervisor;
// PAL 8026b504. Supply UVs directly to the PICA input stream instead of
// configuring GX indexed attributes. Geometry emission owns the UV table.
extern "C" void ddRopeOwner148(const void*);
void TTestStrSupervisor::drawAll(u32 view){
    if(!texture)return;
    GXSetTevColor(GX_TEVREG0,{255,255,255,255});
    GXSetTevOp(GX_TEVSTAGE0,GX_REPLACE);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXSetNumChans(1);
    GXSetTevOrder(GX_TEVSTAGE0,GX_TEXCOORD0,GX_TEXMAP0,GX_COLOR0A0);
    GXSetBlendMode(GX_BM_BLEND,GX_BL_SRCALPHA,GX_BL_INVSRCALPHA,GX_LO_SET);
    GXSetTexCoordGen2(GX_TEXCOORD0,GX_TG_MTX2x4,GX_TG_TEX0,GX_IDENTITY,GX_FALSE,GX_PTIDENTITY);
    GXSetChanCtrl(GX_COLOR0A0,GX_FALSE,GX_SRC_REG,GX_SRC_REG,0,GX_DF_NONE,GX_AF_NONE);
    GXSetCurrentMtx(0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE,GX_LEQUAL,GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_GREATER,0,GX_AOP_OR,GX_GREATER,0);
    texture->load(GX_TEXMAP0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS,GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_POS,GX_POS_XYZ,GX_F32,0);
    GXSetVtxDesc(GX_VA_TEX0,GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_TEX0,GX_TEX_ST,GX_F32,0);
    ddRopeOwner148(texture->mTexData);
    for(auto link=strings.getFirst();link;link=link->getNext())
        ddDrawTestString(link->getObject(),view);
    ddRopeOwner148(nullptr);
}

void GeographyObjManager::drawPrim(u32){}
void TBalloonSupervisor::drawString(u32){}
void GeographyObjManager::drawGXObj(u32 view){
    if(ddTestStrSupervisor)ddTestStrSupervisor->drawAll(view);
    if(auto s=TBalloonString::getStaticSupervisor())s->drawString(view);
}

// PAL 8027e98c snapshots at most 32 entries before the first draw call.
void TBalloonSupervisor::drawBalloon(u32 view){
    TBalloonString *batch[32];
    unsigned count=0;
    for(auto link=ddStrings.getFirst();link && count<32;link=link->getNext())
        batch[count++]=link->getObject();
    for(unsigned i=0;i<count;i++)if(batch[i])batch[i]->drawBalloon(view);
}

// PAL 8027f3e8. Each balloon temporarily publishes its own pose and
// material frame for simple drawing, then hides all its shape packets.
extern ExModel *ddBalloon247;
void TBalloonString::drawBalloon(u32 view){
    if(mGeoObjFlag&0x20)return;
    for(auto balloon:ddBalloons){
        if(!balloon)continue;
        auto &model=balloon->mModel;
        if(!balloon->ddHidden && model.isAvailable()){
            if(balloon->ddMotion.getAnmBase())balloon->ddMotion.anmFrameProc();
            auto light=LightMgr::getManager()->searchLight(0x424c4e30+view);
            auto effect=light?light->getEffectMtx():nullptr;
            model.setScale(balloon->mScale);
            model.clipAll(view,true);
            SimpleDrawer drawer;
            drawer.drawInit(model.getModelData());
            ddBalloon247=&model;
            while(drawer.loadPreDrawSetting())model.simpleDraw(view,effect,0);
            ddBalloon247=nullptr;
        }
        model.hide();
    }
}
