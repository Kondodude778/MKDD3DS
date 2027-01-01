// PAL 801f0894, 801f0a48, 801f0bec, 801f4a48 and 801f4d08.
#include "Sato/GeographyObjMgr.h"
#include "Sato/Objects/GeoItemBox.h"
#include "Kaneshige/RaceMgr.h"
#include "Osako/shadowModel.h"

void ddGeoPopulate(GeographyObjManager &, const CrsData &);

void GeographyObjManager::checkMiniGameMode(){
    for(auto &balloon:balloons)balloon=nullptr;
    auto mode=RCMGetManager()->getRaceMode();
    mIsBalloonBattle=mode==4;
    mIsBombBattle=mode==6;
    mIsRobberyBattle=mode==5;
    mIsEscapeBattle=mode==7;
}

void GeographyObjManager::setKartHitItemBoxTrigger(int kart){
    mKartHitItemBox[kart]=true;
}

void GeographyObjManager::clrKartHittingList(){
    __builtin_memset(mKartHittingList,0,sizeof mKartHittingList);
    for(int k=0;k<8;++k){
        mKartHitRefVec[k].zero();
        mKartHitDepth[k]=0;
        mKartHitItemBox[k]=false;
    }
}

void ddGeoResetObjects(GeographyObjManager &geo){
    for(auto link=geo.supervisors.getFirst();link;link=link->getNext())
        link->getObject()->reset();
    JSUList<GeographyObj> *order[]={
        &geo.contactLists[2], &geo.contactLists[0], &geo.viewLists[1],
        &geo.contactLists[1], &geo.viewLists[0], &geo.viewLists[2], &geo.viewLists[3]
    };
    for(auto list:order)
        for(auto link=list->getFirst();link;link=link->getNext())
            link->getObject()->reset();
}

void ddGeoBoxRemove(GeographyObjManager &geo,GeographyObj *obj,unsigned pool){
    geo.viewLists[1].remove(&obj->mObjLink);
    geo.subLists[pool].append(&obj->mObjLink);
    if(obj->mShadowMdl)obj->mShadowMdl->clrVisibleAll();
}

void GeographyObjManager::reset(const CrsData &course){
    extern void ddClearPlants209();ddClearPlants209();
    GeoItemBox::setInactiveTime();
    for(auto link=viewLists[1].getFirst();link;){
        auto obj=link->getObject();
        link=link->getNext();
        if(obj->mKind==1 || obj->mKind==12)
            ddGeoBoxRemove(*this,obj,obj->mKind==12);
    }
    clrKartHittingList();
    // First load creates scene objects. A restart redistributes pooled
    // boxes and resets the existing lists at the end of the same pass.
    ddGeoPopulate(*this,course);
    auto race=RCMGetManager();
    limitContacts=race->getKartNumber()>race->mRaceInfo->getPlayerKartNumber();
    for(auto &enabled:kartContactEnabled)enabled=1;
}

// PAL 801f0ae0, 801f0ea4 and 801f1f74. Preserve the consumption order
// of random stream 1, including the draw before the empty-pool fallback.
GeographyObj *ddGeoCreate(unsigned,const CrsData::SObject &);
GeographyObj *ddGeoCreateSub(unsigned);

namespace {
using Geo=GeographyObjManager;
void activateBox(Geo &geo,GeographyObj *obj){
    geo.viewLists[1].append(&obj->mObjLink);
    obj->mModel.show();
}
GeographyObj *firstBox(Geo &geo,unsigned pool){
    auto link=geo.subLists[pool].getFirst();
    return link?link->getObject():nullptr;
}
GeographyObj *randomBox(Geo &geo){
    // PAL 8035d9b0. getRandomMax(9) includes both endpoints.
    if(auto box=firstBox(geo,stGetRnd(1)->getRandomMax(9)>=6))return box;
    for(unsigned pool=0;pool<3;++pool)
        if(auto box=firstBox(geo,pool))return box;
    return nullptr;
}
void invalidateScene(){
    RCMGetManager()->mRaceDrawer->getGeoDrawBuffer()->unlock();
}
}

void GeographyObjManager::setNewItemBoxObj(GeographyObj *obj){
    ddGeoBoxRemove(*this,obj,obj->mKind==12);
    auto replacement=randomBox(*this);
    if(!replacement)return;
    invalidateScene();
    activateBox(*this,replacement);
    replacement->setObjData(*obj->mObjData,true);
    // DD_J288: only the normal and double pickup pools are GeoItemBox.
    if (replacement->mKind==1 || replacement->mKind==12)
        static_cast<GeoItemBox*>(replacement)->markRespawn();
    replacement->mScale.zero();
}

void ddGeoPlaceBoxes(GeographyObjManager &geo,const CrsData &course){
    auto race=RCMGetManager();
    if(!geo._490 && race->isItemBoxValid()){
        // PAL creates N regular and floor(0.6*N) double boxes.
        for(unsigned pool=0;pool<2;++pool){
            unsigned count=pool?unsigned(geo.randomBoxCount*.6f):geo.randomBoxCount;
            for(unsigned i=0;i<count;++i){
                auto box=ddGeoCreateSub(pool?12:1);
                if(!box)continue;
                activateBox(geo,box);
                ddGeoBoxRemove(geo,box,pool);
            }
        }
    }
    if(geo._490)invalidateScene();
    else if(!geo.boxCount)return;
    // On reload the fixed slots take their original kinds before random
    // slots can consume the remaining boxes. First load follows course order.
    auto objects=course.ddObjects();
    for(int pass=0;pass<(geo._490?2:1);++pass){
        for(int i=0;i<course.ddObjectCount();++i){
            auto &data=objects[i];
            if(!data.isAvailableObject()||data.objID!=1||!race->isItemBoxValid())continue;
            GeographyObj *box=nullptr;
            if(geo._490){
                if(pass==0){
                    if(data.mParam2==1 || data.mParam2==3)box=firstBox(geo,data.mParam2==3);
                }else if(!data.mParam2)box=randomBox(geo);
            }else if(!data.mParam2){
                stSetRndPermission(1,true);
                box=randomBox(geo);
                stSetRndPermission(1,false);
            }else{
                box=ddGeoCreate(data.mParam2==3?12:1,data);
                if(box&&!geo.representatives[box->_110])geo.representatives[box->_110]=box;
            }
            if(!box)continue;
            activateBox(geo,box);
            box->setObjData(data,false);
        }
    }
}
