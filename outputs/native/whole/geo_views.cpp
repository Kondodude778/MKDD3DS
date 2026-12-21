// PAL 801f4d74..801f5348. The foreground view pass alone walks backwards.
#include "Sato/GeographyObjMgr.h"
#include "Yamamoto/kartCamera.h"
#include "JSystem/J3D/J3DSys.h"

namespace {
using List = JSUList<GeographyObj>;
void updateNormal(List &list) {
    for (auto link=list.getFirst(); link; link=link->getNext())
        link->getObject()->update_norm();
}
void setView(List &list,u32 view) {
    for (auto link=list.getFirst(); link; link=link->getNext())
        link->getObject()->setCurrentViewNo(view);
}
template<bool reverse=false>
void clipView(List &list,u32 view,J3DUClipper *clipper) {
    for (auto link=reverse?list.getLast():list.getFirst(); link;
         link=reverse?link->getPrev():link->getNext()) {
        auto obj=link->getObject();
        if (obj->mGeoObjFlag & 0x20)
            obj->mModel.hide();
        else if (!(obj->mObjFlag & 0x200))
            obj->mModel.clipBySphere(view,clipper,j3dSys.getViewMtx(),obj->getAxisMaxScale());
        obj->viewCalc(view);
    }
}
}

void GeographyObjManager::update() {
    updateNormal(contactLists[0]);
    updateNormal(viewLists[1]);
}
void GeographyObjManager::update_foreground() {
    updateNormal(viewLists[0]);
}
void GeographyObjManager::update_groundObj() {
    List *ground[]={&contactLists[1],&viewLists[2],&viewLists[3]};
    for (auto list:ground)
        for (auto link=list->getFirst(); link; link=link->getNext())
            link->getObject()->update();
}

void GeographyObjManager::viewCalc(u32 view) {
    auto clipper=GetKartCtrl()->getKartCam(view)->GetClipper();
    clipView(contactLists[0],view,clipper);
    clipView(viewLists[1],view,clipper);
}
void GeographyObjManager::viewCalc_foreground(u32 view) {
    clipView<true>(viewLists[0],view,GetKartCtrl()->getKartCam(view)->GetClipper());
}
void GeographyObjManager::viewCalc_groundObj(u32 view) {
    auto clipper=GetKartCtrl()->getKartCam(view)->GetClipper();
    clipView(contactLists[1],view,clipper);
    clipView(viewLists[2],view,clipper);
    for (auto link=viewLists[3].getFirst(); link; link=link->getNext())
        link->getObject()->viewCalc(view);
}

void GeographyObjManager::setCurrentViewNo(u32 view) {
    setView(contactLists[0],view);
    setView(viewLists[1],view);
}
void GeographyObjManager::setCurrentViewNo_foreground(u32 view) {
    setView(viewLists[0],view);
}
void GeographyObjManager::setCurrentViewNo_groundObj(u32 view) {
    setView(contactLists[1],view);
    setView(viewLists[2],view);
    setView(viewLists[3],view);
}

// PAL 801f54d0..801f56dc. A drawer can request several passes per model.
// Keep the per-pass order across the normal and generated object lists.
#include "Kaneshige/SimpleDrawer.h"
namespace {
void drawGroup(List &list,unsigned id,u32 view){
    for(auto link=list.getFirst();link;link=link->getNext()){
        auto obj=link->getObject();
        if(obj->_110==id)obj->simpleDraw(view);
    }
}
}
void GeographyObjManager::drawSimpleModel(u32 view){
    SimpleDrawer drawer;
    for(unsigned i=0;i<normalCount;++i){
        if(!simpleEnabled[i]||!sceneModels[i])continue;
        drawer.drawInit(sceneModels[i]);
        while(drawer.loadPreDrawSetting()){
            drawGroup(contactLists[0],i,view);
            drawGroup(viewLists[1],i,view);
        }
    }
}
void GeographyObjManager::drawSimpleModel_groundObj(u32 view){
    SimpleDrawer drawer;
    for(unsigned i=normalCount;i<unsigned(normalCount)+groundCount;++i){
        if(!simpleEnabled[i]||!sceneModels[i])continue;
        drawer.drawInit(sceneModels[i]);
        while(drawer.loadPreDrawSetting())drawGroup(contactLists[1],i,view);
    }
    for(auto link=viewLists[3].getFirst();link;link=link->getNext())
        link->getObject()->simpleDraw(view);
}
TJugem *GeographyObjManager::getJugem(int view) const{
    return mJugem[view];
}
TBalloonManager *GeographyObjManager::getBalloonMgr(int kart) const{
    return balloons[kart];
}
