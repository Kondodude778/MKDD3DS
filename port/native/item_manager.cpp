extern "C" unsigned ddFaceOnManagedItemHit(int,unsigned,unsigned,int);
// PAL 8020a540. Keep the three collision passes ahead of item dispatch.
// Manager lists contain 16 physical kinds and 6 succession kinds.
#include "Sato/ItemObjMgr.h"
#include "Sato/ItemHeart.h"
#include "Osako/shadowModel.h"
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
    for(int i=0;i<karts;i++){
        #pragma GCC unroll 2
        for(u8 d=0;d<2;d++){
        // Before any item-list iteration. Only retire the two equipped
        // roots (including their still-linked children), never a projectile
        // merely because its owner was eliminated.
        if(race->getRaceMode()==BALLOON_BATTLE && race->getKartChecker(i)->tstDead()){
            delete_stockItemToKart(i,d);
            if(mShuffMgr[i][d])mShuffMgr[i][d]->reset();
            auto held=mEquipItem[i][d];
            mEquipItem[i][d]=nullptr;
            if(held && held->getOwnerNum()==i && held->getDriverNum()==d &&
               (held->getState()==ItemObj::StateEquip||held->getState()==ItemObj::StateDivested)){
                auto finish=[](ItemObj *o){
                    if(o->mShadow)o->mShadow->clrVisibleAll();
                    o->mEquipFlags=0;o->_12c&=~3u;o->mState=10;o->initEnd();
                };
                while(auto link=held->_1a4.getFirst()){
                    auto child=link->getObject();
                    held->_1a4.remove(link);
                    finish(child);removeItem(child);
                }
                finish(held);removeItem(held);
            }
            continue;
        }
        const auto &stock=mStockItem[i][d];
        if(stock.mKind!=16&&mShuffMgr[i][d]->isNotRolling()){
            equipItemToKart(stock.mKind,i,d,stock._4,stock.mColorID);
            delete_stockItemToKart(i,d);
        }
    }
    }
    if(mThunderDisableTimer)--mThunderDisableTimer;
    // B177 physical candidates. The equip/shuffle callbacks have finished.
    // Determine live physical items as we reset them. No list mutation here.
    bool physical=false;
    unsigned eligible=0;
    for(int kind=0;kind<16;kind++)
        for(Cursor it(&_3e8[kind]);it.isAvailable();++it){
            physical=true;
            eligible|=it->mEquipFlags;
            resetContacts(*it.getObject());
        }
    // This clears kart hit slots and flags only, even on the empty path.
    clrKartHittingList();
    if(physical){
    for(int kart=0;kart<karts;kart++){
        if(!(eligible&(1u<<kart)))continue;
        if(!(GetKartCtrl()->GetGameStatus(kart)&0x2000))continue;
        for(int kind=0;kind<16;kind++)for(Cursor it(&_3e8[kind]);it.isAvailable();++it){
            auto obj=it.getObject();
            if(!geo->kartContactEnabled[kart]&&(!(obj->_12c&0x1000)||obj->mState==4))continue;
            if(!(obj->mEquipFlags&(1u<<kart)))continue;
            // An actual item callback may change later nodes and their masks.
            // Never carry the pre-callback observation across that boundary.
            eligible=~0u;
            float radius=tstHaveItemHeart(kart)?150.f:geo->kartContactRadius[kart];
            if(!obj->IsHitKart(kart,geo->kartContactPosition[kart],radius))continue;
            if(!(obj->_12c&0x2000)&&tstHaveItemHeart(kart)){
                if(mHeartItem[kart]->setHitItem(*obj))obj->initHeartDisappear();
                else obj->setStateDisappear(true);
            }else{
                if((unsigned)obj->getKartReaction()<17)setKartHittingList(it,kart);
                // PAL 8020AE90..8020AEA0: mark per-kart contact before
                // virtual checkKartColDisappear and the state tick. The mask
                // is distinct from the per-race reaction table.
                u32 mask;__builtin_memcpy(&mask,obj->_132+2,sizeof mask);
                mask|=1u<<kart;__builtin_memcpy(obj->_132+2,&mask,sizeof mask);
                ddFaceOnManagedItemHit(obj->mOwnerNum,obj->mDriverNum,obj->mItemKind,kart);
                if(obj->checkKartColDisappear(kart))obj->setStateDisappear(true);
                obj->callHitKartSound(kart);
            }
        }
    }
    // B177. During this geometry pass only, reuse the eligible *links*.
    // ItemObj::IsHitObject has no overriding implementation in this build.
    // Collider tests may write bound-local results, so always execute each
    // one in order. Their misses do not alter the lists or eligibility.
    using GLink=JSULink<GeographyObj>;
    using GCursor=JSUListIterator<GeographyObj>;
    constexpr int cap177=16;
    GLink *links177[2][cap177];
    int count177[2]={-1,-1};
    for(int kind=0;kind<16;kind++)for(Cursor it(&_3e8[kind]);it.isAvailable();++it){
        if(!(it->_12c&2))continue;
        auto impact=[&](GCursor g) __attribute__((always_inline)) {
            auto collider=it->mBounds;
            if(it->mItemKind==8&&(g->mObjFlag&16))__builtin_memcpy(&collider,it->_114,sizeof collider);
            if(!it->IsHitObject(collider,g->mBoundsGlPos[0],g->mBounds[0]))return false;
            it->mTransferFlags|=8;
            it->doGeoObjectCol(g.getObject());
            g->mGeoObjFlag|=4;g->mColItemObj=it.getObject();
            count177[0]=count177[1]=-1;
            return true;
        };
        for(int b=0;b<2;++b){
            GLink **cache=links177[b];
            int n=count177[b];
            GCursor g;
            if(n>=0){
                int j=0;
                for(;j<n;++j){
                    g=cache[j];
                    if(impact(g))break;
                }
                if(j==n)continue;
                ++g; // after callback, follow the live link as in PAL
                n=cap177+1; // partial traversal cannot populate a cache
            }else{
                g=geo->contactLists[b*2].getFirst();
                n=0;
            }
            for(;g.isAvailable();++g){
                if(!(g->mGeoObjFlag&2)||(g->mObjFlag&0x80)||!g->mBoundsNum)continue;
                if(n<cap177)cache[n]=g.mLink;
                ++n;
                if(impact(g))n=cap177+1;
            }
            count177[b]=n<=cap177?n:-1;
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
    }
    // Six succession kinds must still tick. In the active case, rescan all
    // buckets in original order, including any items inserted by callbacks.
    for(int k=physical?0:16;k<22;++k)for(Cursor it(&_3e8[k]);it.isAvailable();){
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

