#include "Sato/JPEffectPerformer.h"
// Release_eu 802d5a44..802d60ac and 802d72fc. Advance the race
// chapters from the signal animation, never from a fixed intro timeout.
#include "Kaneshige/RaceMgr.h"
#include "Yamamoto/kartCtrl.h"
#include "Yamamoto/kartBody.h"
#include "Yamamoto/KartScene.h"
#include "Yamamoto/KartAnime.h"
#include "Yamamoto/KartStrat.h"
#include "Osako/kartPad.h"
void KartGame::DoChapterOne(){
    auto ctrl=GetKartCtrl();
    int k=mBody->mMynum;
    if(!RaceMgr::getManager()->isJugemCountStart())return;
    mBody->getScene()->mChapter=2;
    mBody->_592=mBody->_594=0;
    ctrl->_228=0;
    if(auto pad=ctrl->GetDriveCont(k))ctrl->SetPadClear(pad);
    if(auto pad=ctrl->GetCoDriveCont(k))ctrl->SetPadClear(pad);
}
void KartGame::DoChapterTwo(){
    auto ctrl=GetKartCtrl();
    auto b=mBody;
    int k=b->mMynum;
    auto pad=ctrl->GetDriveCont(k);
    if(pad){
        b->getStrat()->DoStepAccel();
        b->getStrat()->DoStepSterr();
    }
    if(!(b->mGameStatus&8)){
        b->_592=pad&&pad->testButton(ctrl->getKartPad(k)->mAccelBtn)?b->_592+1:0;
        if(b->_592>=30)b->_590|=1;else b->_590&=~1;
    }
    if(!RaceMgr::getManager()->isAbleStart())return;
    mCountDownDuration=180;
    b->getScene()->mChapter=3;
    b->_3c8=0;b->_592=b->_594=0;
    b->mCarStatus|=0x2000000;
    if(b->mGameStatus&8){
        if(b->_5c2==1)b->_590|=2;
        if(b->_5c2==2)b->_590|=1;
    }
}
void KartGame::DoChapterThree(){
    auto b=mBody;
    auto ctrl=GetKartCtrl();
    int k=b->mMynum;
    if(b->mGameStatus&8){
        b->mCarStatus&=~0x2000000ULL;
        b->getScene()->mChapter=4;
        if(!(b->_590&2))b->mGameStatus|=4;
        return;
    }
    auto driver=ctrl->GetDriveCont(k);
    auto passenger=ctrl->GetCoDriveCont(k);
    auto button=ctrl->getKartPad(k)->mAccelBtn;
    if(driver)b->getStrat()->DoStepAccel();
    if(b->_592<60)++b->_592;
    if((b->mGameStatus&1)&&b->_592<9&&passenger&&passenger->testTrigger(button)&&!(b->_590&1)){
        b->_590|=0x20;
        b->mCarStatus&=~0x2000000ULL;
    }
    if(b->_592<10&&driver&&driver->testTrigger(button)&&!(b->_590&1)){
        b->mCarStatus&=~0x2000000ULL;
        b->_590|=(b->_590&0x20)?0x40:2;
        b->_590&=~0x20;
        b->getScene()->mChapter=4;
    }else if(b->_592>20||(b->_590&1)){
        b->mCarStatus&=~0x2000000ULL;
        b->getScene()->mChapter=4;
        b->mGameStatus|=4;
    }else if(driver&&driver->testButton(button)){
        b->mCarStatus|=0x2000000;
        ctrl->getKartAnime(k)->mFlags|=0x800;
        b->getScene()->mChapter=7;
        b->mGameStatus|=4;
    }
}
void KartGame::DoStartGoalCtl(){
    auto b=mBody;
    switch(b->getScene()->mChapter){
    case 1:DoChapterOne();break;
    case 2:DoChapterTwo();break;
    case 3:DoChapterThree();break;
    case 4:{
        auto &flags=GetKartCtrl()->getKartAnime(b->mMynum)->mFlags;
        if(b->_590&0x42){
            MakeStartDash();
            b->_590&=~0x42;flags|=0x8000;b->mGameStatus|=4;
        }else if(b->_590&1){
            b->mCarStatus&=~0x2000000ULL;
            MakeWheelSpin();
            b->_590&=~1;flags|=0x10000;
        }else{
            flags|=0x4000;b->mCarStatus&=~0x2000000ULL;
        }
        b->getScene()->mChapter=5;
        break;
    }
    case 5:if(mCountDownDuration)--mCountDownDuration;DoChapterFive();break;
    case 6:DoChapterSix();break;
    case 7:DoPushStart();break;
    }
}
void KartGame::DoPushStart(){
    auto b=mBody;
    b->_3c8=b->_3d0;
    if(++b->_594==30){
        b->mCarStatus&=~0x2000000ULL;
        b->getScene()->mChapter=4;
    }
    if(b->mCarStatus&0x100000)b->getScene()->mChapter=5;
}
#include "Yamamoto/KartSound.h"
void KartGame::MakeStartDash(){
    auto b=mBody;
    if(b->mCarStatus&0x10000){b->mBoostTimer=45;return;}
    auto sound=GetKartCtrl()->getKartSound(b->mMynum);
    sound->DoTandemVoice(0x21);
    b->mCarStatus|=0x18000;
    bool solo=(b->_590&2)!=0;
    if(solo)sound->DoMashDashSound();
    else sound->DoKartsetSeSound(0x100b3);
    JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(solo?24:25),b->mMynum,b->mPos,0);
    b->mBoostTimer=b->_598=solo?45:90;
    b->getStrat()->DoMotor(static_cast<MotorManager::MotorType>(solo?5:8));
    b->_52c=.4f;b->_474=.313f;
}
void KartGame::MakeWheelSpin(){
    auto b=mBody;
    b->_584=8;b->_588=b->_594=0;b->_3c8=0;
    auto strat=b->getStrat();
    strat->LiftClear();strat->PitchClear();strat->AllGravyClear();strat->DashClear();strat->OtherClear();
    auto sound=GetKartCtrl()->getKartSound(b->mMynum);
    b->mCarStatus|=0x800;
    for(int side=0;side<2;side++)
        JPEffectPerformer::setEffect(JPEffectPerformer::EffectType(32),b->mMynum,b->mPos,side);
    sound->DoWheelSpin();
}

// 802adc80..802adeac. Losing contact for a frame on a seam is not a
// jump. The animation and high-landing effect have separate thresholds.
void KartGame::DoAirCheck(){
    auto b=mBody;
    int k=b->mMynum;
    auto anime=GetKartCtrl()->getKartAnime(k);
    float clearance=b->mPlayerPosMtx[1][3]-b->mBodyGround.getHeight();
    if(!(_4[4]&1)&&!b->mTouchNum){
        float timer;
        __builtin_memcpy(&timer,anime->_0+8,4);
        if(timer<10){
            timer+=.5f;
            __builtin_memcpy(anime->_0+8,&timer,4);
        }
        if(clearance>150&&b->mVel.y>0){
            _4[4]|=1;
            if(!anime->IsJump(k)&&!anime->IsDangerAnime(k)&&!anime->IsFloatAnime(k)&&
               !anime->IsGaol(k)&&!anime->IsDrift(k)&&!b->getChecker()->CheckPartsClearKey(k)){
                float rate=(b->mCarStatus&0x8000)?.3f:.2f;
                __builtin_memcpy(anime->_0+4,&rate,4);
                anime->mFlags|=0x2000000000ULL;
            }
        }
    }
    if((!b->mTouchNum||(b->mCarStatus&0x40))&&clearance>300)b->mCarStatus|=0x40;
}

// PAL 802d62d4..802d6664. RaceDirector may end a GP for the whole
// field before every kart crosses. Only an actual finish gets the cue.
#include "Sato/RivalKart.h"
#include "Sato/RivalBodyCtrl.h"
#include "Yamamoto/KartItem.h"
void KartGame::DoChapterFive(){
    auto race=RaceMgr::getManager();
    if(!race->isRaceModeGp())return;
    auto ctrl=GetKartCtrl();
    auto b=mBody;
    int k=b->mMynum;
    auto check=race->getKartChecker(k);
    auto sound=ctrl->getKartSound(k);
    if(check->isLapRenewal()&&!check->isGoal()&&check->isCurrentLapTimeRenewal())
        ctrl->getKartAnime(k)->mFlags|=0x400000000ULL;
    if((race->isRaceEnd()||check->isGoal())&&!(b->mGameStatus&0x20)){
        b->mGameStatus=(b->mGameStatus|0x28u)&~0x893u;
        auto rival=ctrl->getKartEnemy(k);
        if(rival)rival->getBodyCtrl()->comebackRescure(ctrl->GetKartCenterPtr(k),true);
        if(auto pad=ctrl->GetDriveCont(k))ctrl->SetPadClear(pad);
        if(auto pad=ctrl->GetCoDriveCont(k))ctrl->SetPadClear(pad);
        auto strat=b->getStrat();
        strat->LiftClear();
        strat->PitchClear();
        strat->AllGravyClear();
        if(rival&&rival->getMaxSpeed()<b->_454)rival->setMaxSpeed(b->_454);
        if(check->isGoal())sound->DoGoalSound();
        b->_59a=0;
        b->getItem()->ReleseWanWan();
        DoStopItm();
        b->getScene()->mChapter=6;
    }
    RankWatchMan();
    if(check->isLapRenewal()&&!check->isFinalLapRenewal()&&
       !(b->mGameStatus&0x20)&&!race->isRaceEnd())sound->DoLapSound();
}

// 802d6668..802d680c, normal GP karts. The finish clock is per kart.
void KartGame::DoChapterSix(){
    auto b=mBody;
    int k=b->mMynum;
    auto ctrl=GetKartCtrl();
    if(b->_59a<=6120)++b->_59a;
    if(b->_59a>=119&&b->_59a<=1920&&!b->getChecker()->CheckOnlyTandemPartsClearKey(k))
        ctrl->getKartAnime(k)->mFlags|=0x200000000ULL;
    if(!(b->mGameStatus&0x8000)){
        if(b->_59a==60)ctrl->getKartSound(k)->DoGoalVoice();
        if(b->_59a==240)ctrl->getKartSound(k)->DoDriverGoalVoice();
    }
}

// PAL 802aae68. This is also called by DoCalcWgVel after the handoff.
#include "Sato/ItemObjMgr.h"
void KartGame::DoStopItm(){
    auto b=mBody;
    b->mCarStatus|=0x80000000ULL;
    auto mgr=GetItemObjMgr();
    if(!mgr)return;
    int k=b->mMynum;
    mgr->abortItemShuffle(k);
    auto first=mgr->getKartEquipItem(k,0);
    mgr->deleteHeartItem(k);
    auto discard=[](ItemObj *item){
        if(!item)return;
        if(item->getKind()>16)item->setChildStateForceDisappear();
        else item->setStateForceDisappear();
    };
    discard(first);
    discard(mgr->getKartEquipItem(k,1));
}

// PAL 802aea4c. The overtaking call is delayed and suppressed if the
// kart loses the position before the timer reaches 90.
void KartGame::RankWatchMan(){
    if(mCountDownDuration||!RaceMgr::getManager()->isRaceModeGp())return;
    auto b=mBody;
    int k=b->mMynum;
    int rank=RCMGetKartChecker(k)->getRank();
    auto ctrl=GetKartCtrl();
    auto canSpeak=[&](){
        return ctrl->GetCarSpeed(k)>60&&!b->getChecker()->CheckOnlyTandemPartsClearKey(k);
    };
    if(b->mMyRank>rank){
        if(!b->_59c&&canSpeak())b->_59c=120;
        if(b->mCarStatus&0x8000)b->_59c=100;
    }else if(b->mMyRank<rank&&b->_59c>=90)b->_59c=89;
    if(b->_59c==90&&canSpeak())ctrl->getKartSound(k)->DoPathVoice();
    if(b->_59c)--b->_59c;
    b->mMyRank=rank;
    u16 delay;
    __builtin_memcpy(&delay,_4+10,2);
    if(delay){--delay;__builtin_memcpy(_4+10,&delay,2);}
}
