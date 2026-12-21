// Single GP. PAL 802badc4, 802bc378, 802bc998, 802bcd2c.
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/KartGame.h"
#include "Yamamoto/KartCheck.h"
#include "Yamamoto/KartAnime.h"
#include "Yamamoto/KartStrat.h"
#include "Yamamoto/KartSound.h"
#include "Osako/kartPad.h"
#include "Sato/ItemObjMgr.h"
#include "Sato/GeographyObj.h"
#include "Sato/JPEffectPerformer.h"

static KartBody *itemOwner(KartItem *item){
    KartBody *b;
    __builtin_memcpy(&b,item->_0,sizeof b);
    return b;
}
void KartItem::Init(int k){
    auto b=GetKartCtrl()->getKartBody(k);
    __builtin_memset(_0,0,sizeof _0);
    __builtin_memcpy(_0,&b,sizeof b);
}
void KartItem::DoItem(){
    auto b=itemOwner(this);
    if(!b||b->getChecker()->CheckCrash())return;
    auto pad=GetKartCtrl()->getKartPad(b->mMynum);
    if(pad->_51)--pad->_51;
    if(pad->_52)--pad->_52;
    if(pad->_50&1){
        if(pad->_4C)--pad->_4C;
        else{
            pad->_50&=~1u;
            b->_57c&=~9u;
            auto gold=reinterpret_cast<ItemObj*>(pad->_54);
            pad->_54=0;
            for(int seat=0;seat<2;++seat)
                if(gold&&gold==GetItemObjMgr()->getKartEquipItem(b->mMynum,seat)&&gold->getKind()==12)
                    gold->setStateDisappear(true);
        }
    }
    DoTandemItemAnime();
    DoTandemItemRelease();
}
void KartItem::DoTandemItemAnime(){
    auto b=itemOwner(this);
    int k=b->mMynum;
    auto ctrl=GetKartCtrl();
    auto anime=ctrl->getKartAnime(k);
    auto obj=GetItemObjMgr()->getKartEquipItem(k);
    if(!obj||anime->IsChangeStart()||(b->mCarStatus&0x80)){
        b->_57c&=~9u;
        return;
    }
    if((b->_57c&1)||obj->getState()==9||obj->getState()==5)return;
    auto cont=ctrl->GetCoDriveCont(k);
    if(!cont||!cont->testTrigger(ctrl->GetItemButton(k)))return;
    auto pad=ctrl->getKartPad(k);
    unsigned kind=obj->getKind();
    if(kind==16||kind>21)return;
    pad->mItemStickY=cont->mMainStick.mY;
    pad->_44=cont->mMainStick.mX;
    if(kind==12&&!(pad->_50&1)){
        pad->_50|=1;
        pad->_4C=300;
        pad->_54=reinterpret_cast<u32>(obj);
    }
    pad->_51=kind==12?3:5;
    b->_57c=(b->_57c&~15u)|1;
    bool drop=kind==3||kind==4||kind==14||kind==15;
    // PAL 802bc550, dispatch table 8036bf08. A rear-facing passenger
    // reverses the default aim. Bananas always use the rear stance.
    bool back=drop||anime->IsBack(k);
    bool forward=back?pad->mItemStickY>.1f:pad->mItemStickY>=-.1f;
    b->_57c|=forward?2:4;
    switch(kind){
    case 12:break; // Golden mushroom uses a separate repeated boost command.
    case 5:case 18:case 6:case 10:anime->MakeThrowAnime(back,1,0);break;
    case 7:anime->MakeThrowAnime(back,0,0);break;
    default:anime->MakeThrowAnime(back,!forward,kind>16);break;
    }
}

// State 2/3 of 802147e4. Removing a child must not free the seat
// until the final item in that group has left the hand.
static void useHeld(ItemObj *obj,bool alternate){
    if(!obj->IsSuccessionItem()){
        if(alternate)obj->setStateSpRelease(true);
        else obj->setStateRelease(true);
        return;
    }
    unsigned count=(obj->_12c&0x40)?obj->getSuccessionItemNum():1;
    for(unsigned i=0;i<count;++i){
        auto child=obj->selectSucChild();
        if(!child.isAvailable())break;
        if(alternate)child->setStateSpRelease(true);
        else child->setStateRelease(true);
        obj->_1a4.remove(&child->mSuccessionItemLink);
    }
    if(!obj->getSuccessionItemNum()){
        GetItemObjMgr()->releaseItemByKartEquipItemList(obj);
        obj->mState=10;
        obj->initEnd();
    }
}
void KartItem::DoTandemItemRelease(){
    auto b=itemOwner(this);
    int k=b->mMynum;
    auto ctrl=GetKartCtrl();
    if(!(b->_57c&1)||ctrl->getKartPad(k)->_51)return;
    auto obj=GetItemObjMgr()->getKartEquipItem(k);
    if(!obj||obj->getState()==9||obj->getState()==5)return;
    b->_57c&=~1u;
    auto sound=ctrl->getKartSound(k);
    switch(obj->getKind()){
    case 5:case 18:
        b->getGame()->MakeMashDash();
        useHeld(obj,false);
        break;
    case 12:
        b->getGame()->MakeGoldenMashDash();
        obj->setStateRelease(true);
        break;
    case 14:
        obj->setStateRelease(true);
        sound->DoTandemVoice(0);
        break;
    case 3:case 4:case 15:
        useHeld(obj,b->_57c&2);
        if(b->_57c&2)sound->DoThrowVoice();else sound->DoPutVoice();
        break;
    case 6:
        sound->DoTandemVoice(8);
        b->mKartStar->MakeStar();
        obj->setStateRelease(true);
        break;
    case 10:
        sound->DoTandemVoice(14);
        b->getThunder()->MakeThunder();
        obj->setStateRelease(true);
        break;
    case 7:
        obj->setStateRelease(true);
        break;
    default:
        useHeld(obj,b->_57c&4);
        if(b->_57c&4)sound->DoPutVoice();else sound->DoThrowVoice();
        break;
    }
}

// PAL 802ad2cc and 802ad454. Reuse during boost refreshes its timer.
static void mushroom(KartBody *b,bool gold){
    if(b->mCarStatus&0x1000)return;
    auto sound=GetKartCtrl()->getKartSound(b->mMynum);
    sound->DoMashDashSound();
    if(!gold)sound->DoDashVoice();
    if(b->mCarStatus&0x40020020000ULL)return;
    b->mCarStatus&=~0x40020030000ULL;
    b->getStrat()->DoMotor(static_cast<MotorManager::MotorType>(5));
    if(gold)sound->DoGoldenDashVoice();
    b->mBoostTimer=80;
    if(b->mCarStatus&0x4000)return;
    b->mCarStatus|=0xc000;
    b->_52c=.4f;
    b->_474=.313f;
}
void KartGame::MakeMashDash(){mushroom(mBody,false);}
void KartGame::MakeGoldenMashDash(){mushroom(mBody,true);}

// PAL DoActionMgr 802af478..802af72c and 802afb4c..802afc9c.
// The panel refreshes the timer while in contact. Do not restart its
// emitter or reset the speed scale for an already active dash.
static void groundDash(KartBody *b){
    if(!b->mTouchNum||(b->mCarStatus&0x1000))return;
    auto &g=b->mBodyGround;
    auto obj=g.getObject();
    if(obj&&obj->getKind()!=0x3fd)return;
    int attr=g.getAttribute();
    if(!obj&&attr!=7&&attr!=8)return;
    bool board=obj||attr==8;
    auto flag=board?0x20000u:0x20000000u;
    if(!(b->mCarStatus&flag))GetKartCtrl()->getKartSound(b->mMynum)->DoDashSound();
    b->mCarStatus&=~(board?0x40020004000ULL:0x40000034000ULL);
    b->getStrat()->DoMotor(static_cast<MotorManager::MotorType>(7));
    b->mBoostTimer=board?60:20;
    if(b->mCarStatus&flag)return;
    b->mCarStatus|=flag|0x8000;
    b->_52c=.4f;
    b->_474=.313f;
    JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(23),b->mMynum,b->mPos,2);
}

// 802af160..802af310. Entries are indexed by reaction, not item ID.
// Preserve the original priority when multiple hit volumes overlap.
void KartGame::DoActionMgr(){
    auto b=mBody;
    auto crash=b->getCrash();
    auto hit=GetItemObjMgr()->getKartHitList(b->mMynum)->mObjects;
    if(!(b->mGameStatus&0x400)&&!(b->mCarStatus&0x40000)&&!crash->CheckMatchlessTimer()){
        if(hit[9])b->getTumble()->MakeWanWanTumble(hit[9]);
        else if(hit[4])crash->MakeKameCrash(hit[4]);
        else if(hit[3])crash->MakeKameCrash(hit[3]);
        else if(hit[8])crash->MakeBombCrash(hit[8]);
        else if(hit[2])crash->MakeSpin(hit[2]);
        else if(hit[0])crash->MakeHalfSpin(hit[0]);
        else if(hit[11])b->getTumble()->MakeKameTumble(hit[11]);
        else if(hit[10])crash->MakeBurn(hit[10]);
        else if(hit[12])b->getThunder()->MakeThunder();
        if(b->getChecker()->CheckCrash())return;
    }
    if(hit[7])b->mKartStar->MakeStar();
    else if(hit[6])MakeMashDash();
    else groundDash(b);
}

// 802ad274 and 802aae28. A spin cancels current boost and drift.
void KartGame::MakeClear(){
    auto strat=mBody->getStrat();
    mBody->_3c8=0;
    strat->LiftClear();
    strat->PitchClear();
    strat->AllGravyClear();
    strat->DashClear();
    strat->OtherClear();
}
void KartGame::DoItmCancel(){
    mBody->mCarStatus|=0x80000000ULL;
    GetItemObjMgr()->abortItemShuffle(mBody->mMynum);
}

#include "Yamamoto/KartDamage.h"
#include "Yamamoto/KartDossin.h"
// 802151d8, state 4 of doSucStateFunc. A single falling child leaves
// the rest of the group in its owner's hand.
void ItemObj::setChildStateFall(){
    if(mState==4)return;
    mWaitFrame=0;
    if(mItemKind==21){setStateFall(true);return;}
    unsigned count=(_12c&0x40)?getSuccessionItemNum():1;
    for(unsigned i=0;i<count;++i){
        auto child=selectSucChild();
        if(!child.isAvailable())break;
        child->setStateFall(true);
        _1a4.remove(&child->mSuccessionItemLink);
    }
    if(!_1a4.getNumLinks()){
        GetItemObjMgr()->releaseItemByKartEquipItemList(this);
        mState=10;
        initEnd();
    }
}
static void dropSeat(ItemObj *obj,bool all){
    if(!obj)return;
    if(obj->getKind()==21||!obj->IsSuccessionItem()){
        if(all)obj->setStateFall(true);
    }else{
        int count=obj->getSuccessionItemNum()-(all?0:1);
        for(int i=0;i<count;++i)obj->setChildStateFall();
    }
}
// PAL 802bb368. Light hits preserve one item per seat. Damage, flattening
// and lightning select the all-items branch even for the front seat.
void KartItem::FallItem(){
    auto b=itemOwner(this);
    int k=b->mMynum;
    auto mgr=GetItemObjMgr();
    if(GetGeoObjMgr()->isBombBattle())return;
    b->getCrash()->DoRabbitMark();
    u8 rear=mgr->getNowTandemDriverNum(k);
    bool all=(b->getDamage()->mFlags&8)||(b->mCarStatus&0x80000000000ULL)||
             (b->getDossin()->_14&1)||(b->getThunder()->mFlags&1);
    for(int i=1;i>=0;--i){ int seat=rear^i;
        auto obj=mgr->getKartEquipItem(k,seat);
        if(!obj)continue;
        if(seat==rear&&(b->mCarStatus&0x1000)){
            if(obj->getKind()==7){
                obj->setStateRelease(true);
                GetKartCtrl()->getKartSound(k)->DoWanWanStopSound();
                b->mCarStatus&=~0x1000ULL;
            }
            return;
        }
        dropSeat(obj,all);
        if(all)b->mCarStatus&=~0x4000000000ULL;
    }
}
// PAL 802bb6d4. Clean up captured items before dropping the two seats.
void KartItem::FallAllItem(){
    auto b=itemOwner(this);
    auto mgr=GetItemObjMgr();
    int k=b->mMynum;
    u8 rear=mgr->getNowTandemDriverNum(k);
    auto front=mgr->getKartEquipItem(k,rear^1);
    mgr->deleteHeartItem(k);
    if(GetGeoObjMgr()->isBombBattle()&&!(b->mCarStatus&0x400000))return;
    dropSeat(front,true);
    dropSeat(mgr->getKartEquipItem(k,rear),true);
    b->mCarStatus&=~0x4000000000ULL;
}

// 802aaf34, one-pad GP. MakeChangePossible also latches that both
// seats had an item before the passenger used theirs.
void KartGame::DoChange(){
    auto b=mBody;
    auto ctrl=GetKartCtrl();
    int k=b->mMynum;
    if((b->mGameStatus&1)||!RCMGetManager()->isRaceModeGp())return;
    auto pad=ctrl->GetDriveCont(k);
    bool automatic=ctrl->MakeChangePossible(k);
    u8 &buffer=_4[7];
    if(b->getChecker()->CheckCheange(k)){buffer=0;return;}
    if(buffer)--buffer;
    if(pad&&pad->testTrigger(ctrl->getKartPad(k)->mTrigZ))buffer=20;
    if(b->mCarStatus&0x80){
        if(!ctrl->CheckChange(k))b->mCarStatus&=~0x80ULL;
        return;
    }
    if(!automatic&&!buffer)return;
    buffer=0;
    b->mCarStatus=(b->mCarStatus&~0x4000000000ULL)|0x80;
    ctrl->getKartAnime(k)->mFlags|=1;
    ctrl->getKartSound(k)->DoChangeVoice();
    ctrl->getKartSound(k)->DoChangeStarSound();
}

// 802baf94. Consume the previous body-contact pass before DoBodyHit
// clears the attacker's eight contact bytes.
void KartItem::CheckHitItem(){
    if(!RCMGetManager()->isRaceModeGp())return;
    auto b=itemOwner(this);
    for(int k=0;k<GetKartCtrl()->GetKartNumber();++k)
        if(b->_5b8[k]==1)FallStealItem(k,b->mMynum);
}
// GP branch of 802bb010. An empty passenger hand takes the opponent's
// rear item first. If occupied, knock the opponent's items loose.
void KartItem::FallStealItem(int victim,int attacker){
    auto mgr=GetItemObjMgr();
    auto target=GetKartCtrl()->getKartBody(victim);
    u8 rear=mgr->getNowTandemDriverNum(victim);
    auto passenger=mgr->getKartEquipItem(victim,rear);
    auto driver=mgr->getKartEquipItem(victim,rear^1);
    if(!passenger&&!driver)return;
    if(!mgr->getKartEquipItem(attacker)){
        mgr->robRivalOfItem(attacker,victim,passenger?rear:rear^1);
    }else{
        dropSeat(driver,true);
        dropSeat(passenger,true);
    }
    target->mCarStatus&=~0x4000000000ULL;
}
