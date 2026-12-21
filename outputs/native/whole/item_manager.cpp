// PAL 8020a540. Keep the three collision passes ahead of item dispatch.
// Manager lists contain 16 physical kinds and 6 succession kinds.
#include "Sato/ItemObjMgr.h"
#include "Sato/ItemHeart.h"
#include "Kaneshige/RaceMgr.h"
#include "Yamamoto/kartCtrl.h"

using JGeometry::TVec3f;
using Cursor=JSUListIterator<ItemObj>;

static void resetContacts(ItemObj &obj){
    obj.mTransferFlags&=~9;
    __builtin_memset(obj._132+2,0,4);
    __builtin_memset(obj._1fd+7,0,12);
}
static void applyContacts(ItemObj &obj){
    if(!(obj.mTransferFlags&9))return;
    Vec offset;
    __builtin_memcpy(&offset,obj._1fd+7,sizeof offset);
    obj.mPos.x+=offset.x;obj.mPos.y+=offset.y;obj.mPos.z+=offset.z;
}

void ItemObjMgr::calc(){
    auto race=RCMGetManager();
    auto geo=GetGeoObjMgr();
    const int karts=race->getKartNumber();
    if(race->getRaceMode()==4){
        sTopBalloonNum=0;
        for(int i=0;i<karts;i++){
            int n=RCMGetKartChecker(i)->getBalloonNumber();
            if(n>sTopBalloonNum)sTopBalloonNum=n;
        }
    }
    clrKartItemEquipTriggerList();
    ItemShuffleMgr::setAllDynamicRate();
    checkItemByShuffle();
    for(int i=0;i<karts;i++)for(u8 d=0;d<2;d++){
        const auto &stock=mStockItem[i][d];
        if(stock.mKind!=16&&mShuffMgr[i][d]->isNotRolling()){
            equipItemToKart(stock.mKind,i,d,stock._4,stock.mColorID);
            delete_stockItemToKart(i,d);
        }
    }
    if(mThunderDisableTimer)--mThunderDisableTimer;
    for(int kind=0;kind<16;kind++)
        for(Cursor it(&_3e8[kind]);it.isAvailable();++it)resetContacts(*it.getObject());
    clrKartHittingList();
    for(int kart=0;kart<karts;kart++){
        if(!(GetKartCtrl()->GetGameStatus(kart)&0x2000))continue;
        for(int kind=0;kind<16;kind++)for(Cursor it(&_3e8[kind]);it.isAvailable();++it){
            auto obj=it.getObject();
            if(!geo->kartContactEnabled[kart]&&(!(obj->_12c&0x1000)||obj->mState==4))continue;
            if(!(obj->mEquipFlags&(1u<<kart)))continue;
            float radius=tstHaveItemHeart(kart)?150.f:geo->kartContactRadius[kart];
            if(!obj->IsHitKart(kart,geo->kartContactPosition[kart],radius))continue;
            if(!(obj->_12c&0x2000)&&tstHaveItemHeart(kart)){
                if(mHeartItem[kart]->setHitItem(*obj))obj->initHeartDisappear();
                else obj->setStateDisappear(true);
            }else{
                if((unsigned)obj->getKartReaction()<17)setKartHittingList(it,kart);
                if(obj->checkKartColDisappear(kart))obj->setStateDisappear(true);
                obj->callHitKartSound(kart);
            }
        }
    }
    for(int kind=0;kind<16;kind++)for(Cursor it(&_3e8[kind]);it.isAvailable();++it){
        if(!(it->_12c&2))continue;
        for(int bucket=0;bucket<=2;bucket+=2){
            for(JSUListIterator<GeographyObj> g(&geo->contactLists[bucket]);g.isAvailable();++g){
                if(!(g->mGeoObjFlag&2)||(g->mObjFlag&0x80)||!g->mBoundsNum)continue;
                auto collider=it->mBounds;
                if(it->mItemKind==8&&(g->mObjFlag&16))__builtin_memcpy(&collider,it->_114,sizeof collider);
                if(!it->IsHitObject(collider,g->mBoundsGlPos[0],g->mBounds[0]))continue;
                it->mTransferFlags|=8;
                it->doGeoObjectCol(g.getObject());
                g->mGeoObjFlag|=4;g->mColItemObj=it.getObject();
            }
        }
    }
    for(int kind=0;kind<16;kind++)for(Cursor it(&_3e8[kind]);it.isAvailable();++it){
        if(!(it->_12c&1))continue;
        for(Cursor other(it.mLink->getNext());other.isAvailable();++other)calcIsHitItem(it,other);
        for(int k=kind+1;k<16;k++)
            for(Cursor other(&_3e8[k]);other.isAvailable();++other)calcIsHitItem(it,other);
    }
    for(int kind=0;kind<16;kind++)
        for(Cursor it(&_3e8[kind]);it.isAvailable();++it)applyContacts(*it.getObject());
    for(auto &list:_3e8)for(Cursor it(&list);it.isAvailable();){
        it->calc();
        if(it->mState!=10){++it;continue;}
        int owner=it->mOwnerNum,d=it->mDriverNum;
        if(owner>=0&&owner<8&&d<2&&mEquipItem[owner][d]==it.getObject())mEquipItem[owner][d]=nullptr;
        removeItem(it); // advances before the link moves to the free list
    }
    if(_820)calcCharShadowModel();
    if(race->isLANMode())setLANDebugInfo();
}

ItemObjMgr::KartHitList *ItemObjMgr::getKartHitList(int kart){
    return &mHitList[kart];
}
