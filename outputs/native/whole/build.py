"""Build all recovered game and JSystem translation units directly for ARM11.
No recomp objects, extern replacements or unresolved-symbol suppression.
"""
import argparse, collections, concurrent.futures, os, re, shutil, subprocess
from pathlib import Path

root=Path(__file__).resolve().parents[3]
upstream=root/'work/upstream/mkdd-main'
out=Path(os.getenv('MKDD_WHOLE_BUILD',Path(__file__).resolve().parents[3]/'work/native-build'))
stage=out/'src-arm'
report=root/'work/reports'
args=argparse.ArgumentParser()
args.add_argument('--refresh',action='store_true')
args.add_argument('--jobs',type=int,default=5)
args.add_argument('--only',default='')
args.add_argument('--link',action='store_true')
args.add_argument('--race-trace',action='store_true',help='Record startup and race progress on SD')
opts=args.parse_args()
traceDecl='extern "C" void ddRaceTrace(const char*,int,int);\n'
def traced(s,method,params):
    mark=s.index('{',s.index(method))+1
    return traceDecl+s[:mark]+'\n    ddRaceTrace('+params+');'+s[mark:]

report.mkdir(exist_ok=True,parents=True)
if opts.refresh or not (out/'base').is_dir():
    if stage.exists():shutil.rmtree(stage)
    for part in ['include','src','libs/JSystem','libs/PowerPC_EABI_Support/include']:
        target=out/'base'/part
        if target.exists():shutil.rmtree(target)
        shutil.copytree(upstream/part,target,ignore=shutil.ignore_patterns('.*'))

def body(s,needle,replacement):
    start=s.index('{',s.index(needle))
    depth=1
    end=start+1
    while depth:
        depth+=(s[end]=='{')-(s[end]=='}')
        end+=1
    return s[:start]+'{ '+replacement+' }'+s[end:]

import pal_menu,thp_stage,dsp_stage,drivers,particle_stage
def adapt(path,s):
    if path=='src/Osako/RaceApp.cpp':
        s='extern "C" void ddStopRaceSound(); extern "C" void ddMusicStop();\n'+s.replace('RaceApp::~RaceApp()\n{','RaceApp::~RaceApp()\n{\n    ddStopRaceSound();ddMusicStop();')
        # Use the game's destination-alpha GPU path for all view counts.
        a=s.index('    if (gRaceInfo.getStatusNumber() > 2)',s.index('SYSDBG_SetHeapGroup("Shadow Mgr"'))
        b=s.index('    if (!gRaceInfo.isWaitDemo()',a)
        s=s[:a]+'    ShadowManager::ptr()->setDepthMode(0);\n\n'+s[b:]
    if path=='src/Kaneshige/RaceDrawer.cpp' and not opts.race_trace:
        # The snapshot still shows a second image on the top display.
        s=s.replace('GeoShimmer::getSupervisor()->drawScreen();','(void)0;')
    if opts.race_trace:
        if path=='src/Osako/RaceApp.cpp':
            s='extern "C" void ddMark(int);\n'+s
            s=s.replace('mRaceMgr->drawRace();','{ddMark(0);mRaceMgr->drawRace();ddMark(1);}')
            s=s.replace('mRaceMgr->calcRace();','ddMark(2);mRaceMgr->calcRace();').replace('mRaceMgr->updateRace();','mRaceMgr->updateRace();ddMark(3);')
        if path=='src/Kaneshige/RaceDrawer.cpp':
            s='extern "C" int ddNoHeat;\n'+s.replace('if (GeoShimmer::getSupervisor())','if (!ddNoHeat && GeoShimmer::getSupervisor())')
            s='extern "C" void ddMark(int);\n'+s
            for i in (0,1,2,3,5,7,8,10,13):
                for kind,k in (('begin',0),('end',1)):
                    line=f'rcm->{kind}ProcTime({i});'
                    s=s.replace(line,line+f'ddMark({8+i*2+k});')
        if path=='src/Osako/LogoApp.cpp':
            s=traced(s,'void LogoApp::calc()', '"logo",mState,mLoadingState')
        if path=='src/Kaneshige/Movie/MovieApp.cpp':
            s=traced(s,'void MovieApp::calc()', '"movie",mState*10+mRunningState,MoviePlayer::getPlayer()?MoviePlayer::getPlayer()->getDrawFrame():-1')
        if path=='src/Kaneshige/RaceMgr.cpp':
            s='#include "Sato/ItemObjMgr.h"\nextern "C" void ddTraceRace(int,int,int,int,const float*,const float*,const int*);\n#include "Osako/system.h"\n#include "Yamamoto/kartCtrl.h"\n'+s
            s='extern "C" void ddMark(int);\n'+s
            for i,fn in enumerate(('drawPreScene','drawMidScene','drawPostScene','drawSceneFirstStage','drawSceneSecondStage')):
                line='mRaceDrawer->'+fn+('(i);' if i>=3 else '();')
                s=s.replace(line,'{ddMark(%d);%sddMark(%d);}'%(36+2*i,line,37+2*i))
            s='#include "Kameda/Result2D.h"\n#include "Kameda/SequenceInfo.h"\n'+s
            s=s.replace('void RaceMgr::calcRace()',Path(__file__).with_name('gp_replay.inc').read_text()+'\nvoid RaceMgr::calcRace()')
            s=s.replace('void RaceMgr::calcRace()\n{',"""void RaceMgr::calcRace()
{
    auto traceBody=KartCtrl::getKartCtrl()->getKartBody(0);
    auto b=traceBody;
    auto wheel=KartCtrl::getKartCtrl()->getKartSus(0);
    float drive[]={b->mSpeed,b->mTireAngle,b->_3c8,b->mVel.y,b->_308.x,b->_308.z,
                   (float)b->mTouchNum,wheel->mLoad/b->_3a4,wheel->_110,b->_530,b->_3f0,b->_3a4/1000000.f,b->_3a0,
                   (float)b->mGameStatus,b->_3d0,b->_3d4,b->_3e0,b->_3e4,b->_2fc.y,b->mWg.y};
    int grid[134]={getKartNumber()};
    grid[132]=b->mBodyGround.getAttribute();
    grid[133]=b->mBoostTimer;
    if(auto items=GetItemObjMgr()){
        grid[129]=ItemObjMgr::getNowTandemDriverNum(0);
        for(int seat=0;seat<2;seat++){
            auto obj=items->getKartEquipItem(0,seat);
            grid[130+seat]=obj?int(obj->getKind()):items->IsRollingSlot(0,u8(seat))?-2:-1;
        }
    }
    auto c=getKartChecker(0);
    grid[110]=wheel->mCrsGnd.getAttribute();
    grid[111]=int(wheel->mGroundHeight);grid[112]=int(wheel->_c0.y);
    grid[113]=int(wheel->_b0);grid[114]=int(wheel->_b4);
    grid[115]=int(wheel->mTireRadius);grid[116]=b->getRescue()->mFlags;
    grid[117]=b->getCannon()->mFlags;grid[118]=int(wheel->_cc.y);
    grid[119]=b->mIdx;grid[120]=int(wheel->mCrsGnd.getHeight());
    grid[97]=c->getLap();grid[98]=getTotalLapNumberForDisplay();
    grid[99]=int(c->getTotalUnitDist()*10000);grid[100]=c->getRank();
    grid[101]=c->isGoal();grid[102]=Result2D::mDrawFlag;
    grid[103]=c->getTotalTime().get();grid[104]=gSequenceInfo.mRankPoint[0];
    grid[105]=getGoalKartNumber();
    if(isAbleStart()&&!grid[101])grid[106]=guidePad(b);
    for(int lap=0;lap<3&&lap<c->getLap()&&lap<grid[98];lap++)grid[107+lap]=c->getLapTime(lap).get();
    for(int i=0;i<grid[0]&&i<8;i++){
        auto k=KartCtrl::getKartCtrl()->getKartBody(i);
        grid[121+i]=int(getKartChecker(i)->getTotalUnitDist()*10000);
        grid[1+i*5]=getKartInfo(i)->getDriverCharID(0);
        grid[2+i*5]=getKartInfo(i)->getDriverCharID(1);
        grid[3+i*5]=(int)k->mPos.x;
        grid[4+i*5]=(int)k->mPos.z;
        grid[5+i*5]=(int)(k->mSpeed*100.f);
        int *ai=grid+41+i*7;
        ai[0]=k->mGameStatus;ai[1]=k->getScene()->mChapter;
        ai[2]=(int)(k->_3c8*100);ai[3]=(int)(k->_3d0*100);
        ai[4]=(int)(k->getSus(0)->_110*100);ai[5]=k->mTouchNum;
        ai[6]=(int)(k->mTireAngle*1000);
    }
    ddTraceRace(mRaceDirector->getRacePhase(),mFrame,SYSTEM_GetFaderStatus(),
                traceBody->getScene()->mChapter,&traceBody->mPos.x,drive,grid);""")

    s=dsp_stage.adapt(path,thp_stage.adapt(path,s))
    s=drivers.adapt(path,s)
    if path in ('src/Yamamoto/kartBodyStrat.cpp','src/Yamamoto/kartCtrlStrat.cpp'):
        s='#include "Yamamoto/kartCtrl.h"\n'+s
        for owner in ('KartStrat','KartGame'):
            s=s.replace('void '+owner+'::Init(int) {}', 'void '+owner+'::Init(int idx) { mBody=GetKartCtrl()->getKartBody(idx); }')
    if path=='include/Kameda/PreRace2D.h':
        s=s.replace('PLACEHOLDER_BYTES(0, 0x24);','u8 _0[8]; float mRootFrame; u8 _c[8]; float mPictureFrame; u8 _18[12];')
        s=s.replace('PLACEHOLDER_BYTES(0x28, 0x2c);','int mFrame;')
    if path=='src/Kameda/Race2D.cpp':
        s=s[:s.index('Race2D::Race2D(')]+Path(__file__).with_name('race_hud.inc').read_text()+s[s.index('void Race2D::drawPlayerMark()'):]
        s=s.replace('void Race2D::draw() {}','').replace('void Race2D::calc() {}','')
    if path=='src/Kameda/PreRace2D.cpp':
        start=s.index('PreRace2D::PreRace2D(')
        end=s.index('void PreRace2D::draw()',start)
        s=s[:start]+Path(__file__).with_name('pre_race.inc').read_text()+s[end:]
        s=s.replace('void PreRace2D::calc() {}','').replace('void PreRace2D::start() {}','')
    if path=='src/Yamamoto/kartCtrlStrat.cpp':
        s=body(s,'void KartGame::Init(int idx)', '''mBody=GetKartCtrl()->getKartBody(idx);
            __builtin_memset(_4,0,sizeof _4); mCountDownDuration=0;
            __builtin_memset(_14,0,sizeof _14); _34.zero();
            RCMGetManager()->getStartPoint(&_20,&_2C,idx); _20.y+=300.f;''')
        for name in ('DoPushStart','MakeStartDash','MakeWheelSpin','DoAirCheck','DoStopItm','RankWatchMan','MakeMashDash','MakeGoldenMashDash','MakeClear','DoItmCancel','DoChange'):
            s=s.replace(f'void KartGame::{name}() {{}}','')
        # PAL 802ae984: the pad-clear predicate must return false outside balloon battle.
        s='#include "Kaneshige/RaceMgr.h"\n#include "Yamamoto/kartThunder.h"\n#include "Yamamoto/KartDamage.h"\n'+s
        s=body(s,'bool KartGame::CheckBalloon()', '''return RaceMgr::getCurrentManager()->getRaceMode()==4 &&
            GetKartCtrl()->HaveBalloon(mBody->mMynum) &&
            !(mBody->mCarStatus&0x100000) && !(mBody->getThunder()->mFlags&1);''')
        s=body(s,'void KartGame::DoActionMgr()', '').replace('void KartGame::DoActionMgr() {  }','')
        s=s.replace('void KartGame::DoRollAnim() {}','')
        s=body(s,'void KartGame::DoStatus()', '''
            DoStartGoalCtl();
            // PAL 802afe90. Consume AI buttons before the stage-two
            // restore. Otherwise the synthesized Z and X pulses vanish.
            auto ctrl=GetKartCtrl();
            int k=mBody->mMynum;
            if(ctrl->getKartEnemy(k))ctrl->DoContCtl(k);
            else ctrl->DoContCopy(k);
            DoRollAnim();
            DoAirCheck();
            if((mBody->mGameStatus&0x24)==4){
                DoChange();
                mBody->getItem()->DoItem();
            }
            ctrl->getKartAnime(k)->DoAnime(k);
            if((mBody->mGameStatus&0x24)==4)DoActionMgr();
            if(mBody->mCarStatus&0x40000)mBody->mKartStar->DoStarCrl();
            if(mBody->getThunder()->mFlags&1)mBody->getThunder()->DoThunderCrl();
            // PAL 802b0554: retire damage after thunder, even off camera.
            if(mBody->getDamage()->mFlags&0x170)mBody->getDamage()->DoDamageCrl();''')
    if path=='src/Yamamoto/kartChapter.cpp':
        s=body(s,'void KartGame::DoChapterSix()', '').replace('void KartGame::DoChapterSix() {  }','')
        for method in ('DoChapterOne','DoChapterTwo','DoChapterThree','DoChapterFive','DoStartGoalCtl'):
            s=s.replace(f'void KartGame::{method}() {{}}','')
        s+='\n'+Path(__file__).with_name('start_grid.inc').read_text()
    if path=='src/Yamamoto/kartBody.cpp':
        # Shared MRAM remains in disc byte order, including after a race reset.
        s=s.replace('f32 *unknownSettings = (f32 *)mSettingPtrs[mDriver];',
            """struct Settings {
                const u8 *data;
                float operator[](unsigned i) const {
                    unsigned bits; float value;
                    __builtin_memcpy(&bits,data+4*i,4);
                    bits=__builtin_bswap32(bits);
                    __builtin_memcpy(&value,&bits,4);
                    return value;
                }
            } unknownSettings={mSettingPtrs[mDriver]};""")
    if path=='src/Yamamoto/kartCamStrat.cpp':
        s=s[:s.index('void KartCam::SetClipper(')]+Path(__file__).with_name('race_port.inc').read_text()+s[s.index('void KartCam::MakeShaker('):]
        for method in ('SetFovyData','InitOutView','DoLookChase','SetPtr','OutView'):
            s=s.replace(f'void KartCam::{method}() {{}}','')
        s=s.replace('void KartCam::DoMoveCamera(JGeometry::TVec3<float> *, JGeometry::TVec3<float> *) {}','')
        s=body(s,'KartCam::GetCameraPos()', 'return &mCameraPos;')
        s=body(s,'KartCam::GetCameraLookPos()', 'return &mCameraLookPos;')
        s+='\n'+Path(__file__).with_name('grid_camera.inc').read_text()
    if path=='include/Yamamoto/KartDemoCam.h':
        s=s.replace('u8 _3a[0x44 - 0x3a];','u8 mLastPhase, _3b; u16 mShotTick, mPathTick, mLookTick, _42;')
        s=s.replace('u8 _48[0x70 - 0x48];','u8 _48[4]; f32 _4c, _50, _54, _58; u8 _5c[0x10]; f32 mLookRate;')
    if path=='src/Yamamoto/KartDemoCam.cpp':
        s=s.replace('void KartDemoCam::Init(KartCam *) {}','')
        s=s[:s.index('void KartDemoCam::DemoView(')]+s[s.index('void KartDemoCam::DoPathEnd('):]
        start=s.index('void KartDemoCam::InitLastCam(')
        end=s.index('void KartDemoCam::InitStartMapCam(',start)
        s=s[:start]+Path(__file__).with_name('start_camera.inc').read_text()+Path(__file__).with_name('finish_camera.inc').read_text()+s[end:]
    if path=='include/Yamamoto/kartSus.h':
        s=s.replace('u8 _27c[0x284 - 0x27c];','f32 mContactArmScale, mLowSpeedScale;')
        s=s.replace('u8 _bc[4];','f32 mLoad;').replace('u8 _114[0x124 - 0x114];','u8 _114[12]; f32 mGroundHeight;')
    if path=='include/Yamamoto/KartDamage.h':
        s=s.replace('    u16 mFlags;', '    bool burnActive() const { return (mFlags&0x100)&&mDamageState==1; }\n    u16 mFlags;')
    # These are reused race-heap blocks. Stale bit 5 inhibits every wheel.
    if path in ('src/Yamamoto/KartRescue.cpp','src/Yamamoto/KartCannon.cpp'):
        s=body(s,'void '+Path(path).stem+'::Init(int)', 'mFlags=0;')
    if path=='src/Yamamoto/KartItemStrat.cpp':
        for name in ('Init(int)','DoItem()','DoTandemItemAnime()','DoTandemItemRelease()','FallItem()','FallAllItem()','CheckHitItem()','FallStealItem(int, int)'):
            s=s.replace('void KartItem::'+name+' {}','')
        s+='\n'+Path(__file__).with_name('kart_items.inc').read_text()
    if path=='src/Yamamoto/KartTumble.cpp':
        s=body(s,'void KartTumble::Init(int)', '__builtin_memset(_0,0,sizeof _0); _8.zero(); __builtin_memset(_14,0,sizeof _14);')
    if path=='src/Yamamoto/KartAnime.cpp':
        s=s.replace('void KartAnime::Init() {}','').replace('void KartAnime::DoAnime(int) {}','')
        s=s.replace('void KartAnime::MakeThrowAnime(int, int, int) {}','')
        for fn in ('IsBack','IsBurnAnime','IsDamage','IsDamageL','IsDamageS','IsJump','IsRun','IsRide','IsNormalStart','IsRocket','IsFloatAnime','IsDrive','IsAttack','IsDangerPlusAnime','IsDrift','IsDriftStart','IsDriftLeft','IsDriftRight','IsDangerAnime','IsGaol','IsThrow','IsChange'):
            s=s.replace('bool KartAnime::'+fn+'(int) {}','')
    if path=='src/Yamamoto/kartBodyStrat.cpp':
        s=s[:s.index('void KartStrat::GetBodyRoll()')]+s[s.index('void KartStrat::GetBodyNorm()'):]
        # PAL 8036bd74. The recovered switch used ordinal numbers
        # inconsistent with the actual crash producers in this same tree.
        release_states={
            'DoSpinCrashCrl':(1,), 'DoFreezeCrashCrl':(18,), 'DoHalfSpinCrashCrl':(7,),
            'DotornadeCrashCrl':(15,), 'DoRollCrashCrl':(2,3), 'DoPitchCrashCrl':(5,),
            'DoAfterTumbleCrl':(4,), 'DoBombCrashCrl':(6,), 'DoShootCrashCrl':(13,),
            'DoWheelSpinCrl':(8,), 'DoAfterRescueCrl':(9,), 'DoAfterCannonCrl':(12,),
            'DoAfterPipeCrl':(16,), 'DoAfterAntCrl':(17,), 'DoAfterDossinCrl':(14,)
        }
        start=s.index('switch(kartBody->_584)')
        end=s.index('default:',start)
        part=s[start:end]
        for handler,states in release_states.items():
            pattern=r'(?m)^(?:        case [0-9a-fx]+:[ \t]*\n)+(?=            [^\n]*?\b'+handler+r'\()'
            labels=''.join(f'        case {v}:\n' for v in states)
            part,n=re.subn(pattern,labels,part)
            if n!=1:raise ValueError('Unexpected kart status dispatch for '+handler)
        s=s[:start]+part+s[end:]
        for fn in ('DoAdjustment()', 'DoDash()', 'DoLiftYawCrl()'):
            signature='void KartStrat::'+fn
            s=body(s,signature,'').replace(signature+' {  }','')
        for fn in ('MovingSpinClear()','MovingHalfSpinClear()','MovingTornadeClear()','FreezeClear()',
                   'DoLiftCrl()','DoWallCrl()','DoAirCrl()','DashSpeedCtrl(float)','DoPoseCrl()','RollCrashClear()','ShakeGround()','LiftClear()','PitchClear()','GravyClear()','AllGravyClear()','DashClear()','OtherClear()',
                   'DoWheelSpinCrl()','DoRollLim(float, float)','DoRollCrash()','GetBodyNorm()','DoTestPitchCrl()','DoPitchLim()','GetBodySpeed()', 'DoVelCrl(float)', 'DoCutSlide()', 'DoYawCrl()', 'DoSignalCrl()', 'DoSpeedCrl()', 'DoCalcSpeed()', 'DoWgCrl(float)'):
            s=s.replace('void KartStrat::'+fn+' {}','')
        s+='\n'+Path(__file__).with_name('drive.inc').read_text()
    if path=='src/Yamamoto/kartSus.cpp':
        s=s[:s.index('void KartSus::DoSusAction(')]
        start=s.index('void KartSus::InitTirePose(')
        end=s.index('void KartSus::CircleFriction(',start)
        s=s[:start]+Path(__file__).with_name('suspension.inc').read_text()+s[end:]
    if path=='src/Yamamoto/kartCtrlInfo.cpp':
        # The handheld SI backend reports a pad, never an LG force-feedback wheel.
        s=s.replace('kartBody->getHandle()->WatchFrontalCollisionForce();','')
    if path=='src/Yamamoto/kartCtrl.cpp':
        # Each strut was allocated separately, not as one contiguous array.
        for wheel in range(4):
            s=s.replace(f'&sus[0][{wheel}]',f'sus[{wheel}]')
    if path=='src/Osako/shadowModel.cpp':
        # Initialize before registration. The first LOD update can precede
        # suspension contact and therefore the first published roll.
        i=s.index('    ShadowManager::ptr()->regist(this);',s.index('bool KartShadowModel::createModel('))
        s=s[:i]+'    mRoll=mPosY=0.0f;\n'+s[i:]
        start=s.index('    for (; roll > 3.0f;')
        end=s.index('    if (roll > 1.0f)',start)
        s=s[:start]+'''    if(!__builtin_isfinite(roll))roll=0.0f;
    else if(__builtin_fabsf(roll)>3.0f){
        float rem=__builtin_fmodf(__builtin_fabsf(roll)-1.0f,2.0f);
        roll=__builtin_copysignf(rem==0.0f?3.0f:1.0f+rem,roll);
    }
''' +s[end:]
    if path=='include/Kaneshige/SysDebug.h':
        # These two wrappers never return a value. GCC otherwise emits
        # a call with no epilogue and falls through to the next function.
        s=s.replace('static inline SysDebug *checkNaN','static inline void checkNaN')
    if path=='include/Kameda/Goal2D.h':
        s=s.replace('mAnmFrame[status*4]', 'mAnmFrame[status]')
    if path=='src/Kameda/Goal2D.cpp':
        s=s[:s.index('Goal2D::Goal2D(')]+'#define DD_GOAL_PANEL 1\n'+Path(__file__).with_name('gp_finish.inc').read_text()+s[s.index('void Goal2D::drawRetire()'):]
        s=s.replace('void Goal2D::calc() {}','')
    if path=='src/Kameda/Result2D.cpp':
        s=s[:s.index('Result2D::Result2D(')]+Path(__file__).with_name('gp_finish.inc').read_text()+s[s.index('void Result2D::drawGP()'):]
        s=s.replace('void Result2D::calc(KartGamePad *) {}','')
    if path=='src/Kameda/SequenceInfo.cpp':
        s=s.replace('mRankPoint[rank + 7] = i;', '_2b8[rank - 1] = i;')
    if path=='src/Kameda/PauseManager.cpp':
        s='#include "Kameda/Result2D.h"\nstatic Result2D *gpResults;\n'+s
        s=s.replace('PauseManager::PauseManager(JKRHeap *)','PauseManager::PauseManager(JKRHeap *heap)')
        s=body(s,'void PauseManager::draw()', 'if(mResultStart&&gpResults)gpResults->draw();')
        s=body(s,'void PauseManager::exec()', 'if(mResultStart&&gpResults)gpResults->calc(mPausePad);')
    if path=='src/Kameda/PauseManager.cpp':
        # PAL 8012652c. Choice 13 means no pending command.
        s=body(s,'PauseManager::PauseManager(', 'mThis=this; gpResults=new(heap,0) Result2D(heap); reset();')
        s=body(s,'void PauseManager::reset()', '''
    mIsPause=false;
    mPauseSelector=0;
    mPauseChoice=mPauseNextChoice=13;
    mPausePad=nullptr;
    _0[12]=_0[13]=0;
    if(gpResults)gpResults->init();
    mResultStart=_f=mGameOver=mPauseEnd=false;
    _11[1]=1;
    mExec=true;
    _14=~0u;
''')
        s=body(s,'int PauseManager::getPauseChoice()', 'return mPauseChoice;')
    if path=='src/Sato/GeographyObj.cpp':
        s=s.replace('u8 flgByte = flgId >> 1;', 'if(flgId>=2*sizeof(mFlags))return;\n    u8 flgByte = flgId >> 1;')
        s=s.replace('u32 flgByte = flgId >> 1;', 'if(flgId>=2*sizeof(mFlags))return 0;\n    u32 flgByte = flgId >> 1;')
    if path=='src/Shiraiwa/SiUtil.cpp':
        s='#include "Osako/ResMgr.h"\n'+body(s,'void SiUtil::setItemReaction(','''
    // PAL GeoHitTable.dat stores big-endian lengths and object IDs,
    // followed by two packed reactions per byte (high nibble first).
    auto archive=ResMgr::getArchive(ResMgr::mcArcMRAM);
    if(!head||!archive||!geoObj)return;
    long bytes=archive->getResSize(head);
    if(bytes<8)return;
    const u8 *p=static_cast<const u8*>(head);
    auto be16=[](const u8 *q)->u32{return (u32(q[0])<<8)|q[1];};
    u32 size=(be16(p)<<16)|be16(p+2),cols=be16(p+4),rows=be16(p+6);
    u32 stride=2+(cols+1)/2;
    if(size<8||size>u32(bytes)||cols>32||rows>(size-8)/stride)return;
    p+=8;
    for(u32 i=0;i<rows;i++,p+=stride){
        if(be16(p)!=geoObj->getKind())continue;
        for(u32 j=0;j<cols;j++)
            geoObj->getItemReaction().setFlg(j,(p[2+j/2]>>(j&1?0:4))&15);
        break;
    }
''')
    s=particle_stage.adapt(path,s)
    if path in ('include/Kameda/SequenceInfo.h','include/Kameda/SceneMenu.h','include/Osako/Kart2DCommon.h'): s=s.replace('private:', 'public:')
    if path in ('include/Sato/ItemBanana.h','include/Sato/ItemBomb.h','include/Sato/ItemThunder.h','include/Sato/ItemWanWan.h'):
        s=s.replace(' : public ItemObj\n{',' : public ItemObj\n{\npublic: void *ddMotion=nullptr;\n')
    if path=='include/Osako/LANSelectMode.h':
        s='class LANPlayInfo;\n'+s
        s=s.replace('private:', 'private: friend class ::LANPlayInfo;').replace('protected:', 'protected: friend class ::LANPlayInfo;')
    if path in ('include/Osako/LANEntry.h','include/Osako/LANTitle.h'):
        s=s.replace('u8 _0[', 'alignas(4) u8 _0[')
    if path=='src/Yamamoto/kartCtrlInfo.cpp':
        # PAL CheckChange uses offsets 0x20 and 0x24, the unswapped models.
        for i in range(2):
            s=s.replace(f'kartBody->mDriverModels[{i+2}]->IsChange()',f'static_cast<DriverModel*>(kartBody->mExModels[{i}])->IsChange()')
    if path=='libs/JSystem/JUtility/JUTException.cpp':
        # No privileged PPC control or protection registers on ARM. Keep
        # the thread message path, taking the VFP snapshot before delivery.
        s=s.replace('PPCMtmsr(PPCMfmsr() & ~0x0900);','__asm__ volatile("vmrs r0, fpscr; bic r0, r0, #0x1f00; vmsr fpscr, r0" ::: "r0");')
        s=s.replace('msr = PPCMfmsr();','__asm__ volatile("mrs %0, cpsr" : "=r"(msr));')
        s=s.replace('fpscr = context->fpscr;\n    OSFillFPUContext(context);','OSFillFPUContext(context);\n    fpscr = context->fpscr;')
        s=s.replace('OSEnableScheduler();','')
        s=re.sub(r'if \(error == OS_ERROR_PROTECTION\)\s*\{[^}]*OSProtectRange[^}]*\}', '', s)
    if path=='libs/JSystem/J2DGraph/J2DPrint.cpp':
        s=pal_menu.text_batch(s)
    if path=='include/JSystem/JUtility/JUTFont.h':
        s=pal_menu.font_header(s)
    if path=='libs/JSystem/JUtility/JUTResFont.cpp':
        s=pal_menu.font_source(s)
    if path=='src/Kameda/SceneFactory.cpp':
        s='// Implemented in native/scenes.cpp'
    if path=='include/Osako/MenuBackground.h':
        s=s.replace('    void calc();', '    void draw(const J2DGrafContext *graf){mScreen.draw(0.f,0.f,graf); }\n    void calc();')
    if path=='src/Osako/SequenceApp.cpp':
        s=s.replace('mNextScene = createScene(msNextScene);','auto next = createScene(msNextScene);\n                if (!next) return;\n                mNextScene = next;')
        s=s.replace('            SYSTEM_RequestTask(loadTask, (void *)scene, nullptr);\n            mLoadedScenes |= 1 << scene;', '''            // A worker can finish before request() returns.
            BOOL old=OSDisableInterrupts();
            mLoadedScenes |= 1 << scene;
            if(!SYSTEM_RequestTask(loadTask,(void *)scene,nullptr))mLoadedScenes &= ~(1 << scene);
            OSRestoreInterrupts(old);''')
    if path=='src/Kameda/PrintWindow.cpp':s=pal_menu.window(s)
    if path=='libs/JSystem/J2DGraph/J2DAnmLoader.cpp':
        s=pal_menu.clips(s)
    if path=='libs/JSystem/J2DGraph/J2DPictureEx.cpp':
        # GX FIFO writes the 0x8000 bit pattern, interpreted by U16.15 VAT.
        # The native float bridge would sign-extend s16 to -1.0 instead.
        s=s.replace('GXTexCoord2s16(p5 ?', 'GXTexCoord2u16(p5 ?')
    if path in ('libs/JSystem/J2DGraph/J2DPictureEx.cpp','libs/JSystem/J2DGraph/J2DTextBoxEx.cpp'):
        s=s.replace('    J2DPane::animationPane(', '    return J2DPane::animationPane(')
        s=s.replace('    setBlackWhite(black, currWhite);','    return setBlackWhite(black, currWhite);')
        s=s.replace('    setBlackWhite(currBlack, white);','    return setBlackWhite(currBlack, white);')
    if path=='libs/JSystem/J2DGraph/J2DScreen.cpp':
        s=pal_menu.screen(s)
    if path=='include/JSystem/J2D/J2DScreen.h':
        s=s.replace('    bool private_set(', '    bool ddSetDecoded(JSURandomInputStream*,u32,JKRArchive*);\n    bool private_set(')
    if path in ('include/Kawano/PrintPal.h','src/Kawano/PrintPal.cpp'):
        s=pal_menu.dialog(out/'base',path.endswith('.h'))
    if path=='include/Shiraiwa/ZCaptureMgr.h':
        s=s.replace('class ZCaptureNode {','class ZCaptureNode { friend class ZCaptureScreen;')
        s=s.replace('    bool captureAll();','    bool ddQueue(u32 view);\n    bool captureAll();',1)
    if path=='src/Shiraiwa/ZCaptureMgr.cpp':
        s='extern "C" int ddDepthQueue(unsigned,const short*,unsigned);\nextern "C" unsigned ddDepthRead(unsigned,unsigned);\nextern "C" void ddDepthReset();\n'+s
        s=s.replace('mNumViews = numViews;', 'mNumViews = numViews; ddDepthReset();')
        s=s.replace('void ZCaptureMgr::reset() {','void ZCaptureMgr::reset() { ddDepthReset();')
        s=s.replace('if (mScreens[viewNo]->captureAll())','if (viewNo<mNumViews && mScreens[viewNo]->ddQueue(viewNo))')
        s=s.replace('return mScreens[viewNo]->getZValue(id);','return viewNo<mNumViews ? ddDepthRead(viewNo,id) : 0xffffff;')
        s=s.replace('delete mTex;', 'delete[] mTex;')
        s=s.replace('        delete mNodes[i];\n    }','        delete mNodes[i];\n    }\n    delete[] mNodes;')
        s+="""
bool ZCaptureScreen::ddQueue(u32 view) {
    short xy[22]={};
    unsigned active=0;
    for(unsigned i=0;i<11;i++)if(mNodes[i]->mActive){
        xy[2*i]=mNodes[i]->mPosX;xy[2*i+1]=mNodes[i]->mPosY;
        active|=1u<<i;
    }
    return ddDepthQueue(view,xy,active);
}
"""

    if path=='include/Kaneshige/RaceDrawer.h':
        s=s.replace('ZCaptureMgr *mCaptureMgr;', 'ZCaptureMgr *mCaptureMgr; public: ZCaptureMgr *ddCaptureMgr() const {return mCaptureMgr;} private:')
    if path=='libs/PowerPC_EABI_Support/include/float.h':
        s=s.replace('(*(float*)__float_max)','__FLT_MAX__')
    if path=='include/Shiraiwa/Balloon.h':
        s=s.replace('~TBalloonSupervisor();','~TBalloonSupervisor(); void reset() override; void calc() override;')
        s=s.replace('void init(u8, char, u8);','void init(u8, char, u8); TBalloonString *ddRack=nullptr; u8 ddSteal=0;')
        s=s.replace('void init();','JSULink<TBalloonString> ddLink; void init();',1)
        s='#include "Sato/J3DAnmObject.h"\n'+s
        s=s.replace('~TBalloonSupervisor();','~TBalloonSupervisor(); u32 ddReserved; JSUList<class TBalloonString> ddStrings;').replace('TBalloonString();','TBalloonString(); u8 ddState[0x58]; TBalloon *ddBalloons[8];',1).replace('TBalloon();','TBalloon(); J3DAnmObjMaterial ddMotion; u8 ddState[0x10]; bool ddHidden;',1)
    if path=='include/Shiraiwa/LensFlare.h':
        s=s.replace('class TLensFlare;', '#include "Shiraiwa/Objects/MapObjHioNode.h"\nstruct DDFlareView; class TLensFlare;')
        s=s.replace('static const char *fileName[4];','static const char *fileName[4]; JSUList<TLensFlare> entries; struct JUTTexture *images[4]{};')
        s=s.replace('virtual ~TLensFlare() {}','virtual ~TLensFlare(); JSULink<TLensFlare> link; DDFlareView *views; u32 viewCount;')

    if path=='include/Shiraiwa/Objects/MapObjHanabi.h':
        s=s.replace('JSULink<TMapObjHanabi> mEntryLink;', 'JSUList<TMapObjHanabi> mEntries;')
        s=s.replace('static THanabiSupervisor *sSupervisor;', '~TMapObjHanabi(); static THanabiSupervisor *sSupervisor; JSULink<TMapObjHanabi> mEntryLink; bool mFire;')
    if path=='include/JSystem/J3D/J3DMaterial.h':
        s=s.replace('void entryTexMtxAnimator(', 'J3DErrType entryTexMtxAnimator(')
    if path=='src/Sato/ItemObjMgr.cpp':
        # PAL 8020c204 uses the normal table at 8035f5a4, special at +36.
        s=s.replace('return sRndSpecialSlotIndex[randomNum];','return sRndNormalSlotIndex[randomNum];')
        s=body(s,'void ItemObjMgr::checkItemByShuffle()', '''
            // PAL 8020af88. Complete both seats independently. A heart
            // capture wins over a running roulette on the same seat.
            if(!RCMGetManager()->isRaceModeGp())return;
            for(int k=0;k<RCMGetManager()->getKartNumber();++k){
                for(u8 seat=0;seat<2;++seat){
                    auto roll=mShuffMgr[k][seat];
                    if(mStockItem[k][seat]._4){roll->reset();continue;}
                    if(!roll->doShuffle())continue;
                    int kind=roll->SlotItem(k,seat);
                    if(kind==17&&RCMGetKartChecker(k)->getRank()!=1&&
                       ObjUtility::isPlayerDriver(k)&&stGetRnd(0)->get_ufloat_1()>.4f)kind=19;
                    stockItemToKart(kind,k,seat,false,0);
                    ItemShuffleMgr::setAllDynamicRate();
                }
            }''')
        # PAL 8020baa0. The kart-specific light pass includes just this
        # owner's held items. The shared pass processes flying objects.
        for owner in ('id','owner'):
            s=s.replace(f'if (it->IsState1or5AndSameOwner({owner}))',
                f'if (it->getOwnerNum()!={owner} || (it->getState()!=1 && it->getState()!=5))')
        start=s.index('void ItemObjMgr::calc()')
        s=s[:start]+s[s.index('void ItemObjMgr::calcIsHitItem(',start):]
        s=s.replace('return hitList->mObjects[obj->getKartReaction()] != nullptr;', 'return (unsigned)obj->getKartReaction()<17 && hitList->mObjects[obj->getKartReaction()] != nullptr;')
    if path=='include/Kaneshige/DrawBuffer.h':
        s=s.replace('void lock() { mLockFlag', 'void unlock() { mLockFlag &= ~1; } void lock() { mLockFlag')
    if path=='include/Kaneshige/Course/CrsData.h':
        s=s.replace('bool isAvailableObj() const;', '''bool isAvailableObj() const;
    SObject *ddObjects() const {return mObjectData?(SObject*)((u8*)mObjectData+mObjectData->objectsOffset):nullptr;}
    int ddObjectCount() const {return mObjectData?mObjectData->objEntries:0;}''')
    if path=='include/Kaneshige/Objects/GeoStartLine.h':
        s=s.replace('    GeoStartLine();','public: GeoStartLine();')
    if path=='include/Sato/Objects/GeoRFlower.h':
        s=s.replace('    GeoMarioFlower1(const','public: GeoMarioFlower1(const')
    if path=='include/Sato/J3DAnmObject.h':
        s=s.replace('        mDeformData->setAnm(', '        if(!mDeformData||!mAnmBase)return;\n        mDeformData->setAnm(')
    if path=='src/Sato/J3DAnmObject.cpp':
        s=s.replace('loadClusterData(J3DDeformData **, void *) {}','loadClusterData(J3DDeformData **out, void *raw) { *out=static_cast<J3DDeformData*>(J3DClusterLoaderDataBase::load(raw)); }')
        s=s.replace('loadClusterAnmData(J3DAnmCluster **anmCluster, void *) {}','''loadClusterAnmData(J3DAnmCluster **anmCluster, void *raw) {
    auto clip=J3DAnmLoaderDataBase::load(raw,J3DLOADER_UNK_FLAG0);
    *anmCluster=clip&&(clip->getKind()==J3DAnmKind_ClusterKey||clip->getKind()==J3DAnmKind_ClusterFull)?static_cast<J3DAnmCluster*>(clip):nullptr;
}''')
        s=s.replace('bool param_3) {}','bool param_3) { if(param_1&&param_1->getModel())param_1->getModel()->setDeformData(param_2,param_3?0:4); }')
        s=s.replace('mAnmBase = anmCluster;', 'mAnmBase = anmCluster; if(!anmCluster)return;')
        s=s.replace("*mtxCalc = J3DNewMtxCalcAnm(", "if(!*anmTransform){*mtxCalc=nullptr;return;} *mtxCalc = J3DNewMtxCalcAnm(")
        s=re.sub(r'void J3DAnmObjMaterial::setup\w+AnmData\([^)]*\)\s*\{\s*\}', '', s)
    if path=='include/Sato/GeographyObj.h':
        s=s.replace('    JSULink<GeoObjSupervisor> mLink;', 'public: JSULink<GeoObjSupervisor> mLink;')
    if path=='include/Sato/Objects/GeoItemBox.h':
        s=s.replace('void setInactiveTime();','static void setInactiveTime();')
    if path=='include/Sato/GeographyObjMgr.h':
        s=s.replace('void calc();','void calc(); void checkMiniGameMode(); void clrKartHittingList();')
        s=s.replace('u8 _18[0x10];','J3DModelData **sceneModels; u8 *simpleEnabled; u8 _20[4]; J3DModelData **shadowModels;')
        s=s.replace('u8 _328[0x348 - 0x328];','TBalloonManager *balloons[8];')
        s=s.replace('TJugem *mJugem[4];','TJugem **mJugem; u8 _400[4]; u16 boxCount, groundEntries, generatedEntries, blockEntries, specialEntries, randomBoxCount;')
        s=s.replace('u8 _350[0xAC];', 'JSUList<GeographyObj> contactLists[3]; JSUList<GeographyObj> viewLists[4]; JSUList<GeoObjSupervisor> supervisors; JSUList<GeographyObj> subLists[3]; GeographyObj **representatives; u16 normalCount, groundCount; u16 generatedCount, blockCount, specialCount, modelCount; u8 limitContacts; u8 kartContactEnabled[8]; u8 _3ed[11]; struct DDGeoAnimations **animations;')
        s=s.replace('u8 _40C[0x491 - 0x40C];', 'JGeometry::TVec3f kartContactPosition[8]; f32 kartContactRadius[8]; u8 _490;')
    if path=='src/Sato/ObjUtility.cpp':
        s=body(s,'void ObjUtility::getKartPos(', 'const auto &m=getKartBodyMtx(kart_index);kartPos->set(m[0][3],m[1][3],m[2][3]);')
    if path=='include/Sato/ItemObj.h':
        s=s.replace('void disappearAllChild(bool)', 'bool disappearAllChild(bool)')
    if path in ('include/Sato/ItemObj.h','include/Sato/ItemBanana.h','include/Sato/ItemSuccession.h'):
        s=s.replace('void getItemBoundRatio()', 'f32 getItemBoundRatio()').replace('void IsJuggleItem()', 'bool IsJuggleItem()')
        s=s.replace('void selectSucChild()', 'JSUListIterator<ItemObj> selectSucChild()')
    if path=='include/JSystem/J3D/J3DDrawBuffer.h':
        s=s.replace('J3DPacket *mCallBackPacket;', 'J3DPacket *mCallBackPacket;\n    unsigned generation;')

    if path=='include/JSystem/J3D/J3DModel.h':
        s=s.replace('virtual ~J3DModel() {}','virtual ~J3DModel();')
    if path=='include/JSystem/J3D/J3DPacket.h':
        s=s.replace('J3DMaterialAnm* mMaterialAnm;', 'J3DMaterialAnm* mMaterialAnm;\n    struct DDQueuedState *queued;')

    if path.startswith('include/JSystem/J3D/'):
        for name in ('J3DColorBlock','J3DTevBlock','J3DTexGenBlock','J3DPEBlock'):
            if path.endswith('/'+('J3DPE' if name=='J3DPEBlock' else name)+'.h'):
                code=Path(__file__).with_name('blocks.inc').read_text()
                anchor='struct '+name+' {'
                start=code.index(anchor)
                return s[:s.index(anchor)]+code[start:code.index('\n};',start)+3]+'\n#endif\n'
    if path=='include/JSystem/J3D/J3DMaterial.h':
        s=s.replace('J3DDisplayListObj *mSharedDLObj;', 'J3DDisplayListObj *mSharedDLObj;\n    struct DDNativeMaterial *native = nullptr;')

    if path=='include/JSystem/J3D/J3DShape.h':
        # Append native references without moving the recovered fields.
        anchor='int mBumpMtxOffset;'
        assert s.count(anchor)==1
        s=s.replace(anchor,anchor+'\n    const struct DDMesh *nativeMesh = nullptr;\n    struct J3DMtxBuffer *nativeBuffer = nullptr;\n')
    if path=='libs/JSystem/J2DGraph/J2DPicture.cpp':
        # These FIFO writes carry signed UVs immediately after position and colour.
        assert s.count('GXPosition2u16(coords[')==4
        s=s.replace('GXPosition2u16(coords[','GXTexCoord2s16(coords[')
    if path=='include/JSystem/ResTIMG.h':
        s=s.replace('struct ResTIMG\n',Path(__file__).with_name('endian.inc').read_text()+'struct ResTIMG\n')
        s=re.sub(r'^(    )(s16|u16|u32) (m\w+);',r'\1DDBig<\2> \3;',s,flags=re.M)
        s=s.replace('struct ResTIMGPair','static_assert(sizeof(ResTIMG)==32);\nstruct ResTIMGPair')
    if path=='include/dolphin/gx/GXVert.h':
        def emit(m):
            name=m[2]
            if name.startswith('Position'):call='ddPosition(x,y,'+('z' if name.startswith('Position3') else '0')+')'
            elif name.startswith('TexCoord'):call='ddTex(s,t)' if 'u8' in name else 'ddTex(u,v)'
            elif name.startswith('Normal'):call='ddNormal(x,y,z)'
            elif name=='Color1u32':call='ddColor(c)'
            elif name=='Color4u8':call='ddColor(((u32)r<<24)|((u32)g<<16)|((u32)b<<8)|a)'
            elif name=='End':call='ddEnd()'
            else:raise ValueError(name)
            return m[1]+'{ '+call+'; }'
        s=s.replace('#define GXFIFO_ADDR','#include "direct.h"\n#define GXFIFO_ADDR')
        s=re.sub(r'(static inline void GX(\w+)\([^)]*\)\s*)\{[^}]*\}',emit,s)
        assert 'GXWGFifo.' not in s
    if path=='include/JSystem/JUtility/TColor.h':
        s=s.replace('return *(u32 *)&r;', 'return ((u32)r<<24)|((u32)g<<16)|((u32)b<<8)|a;')
        s=s.replace('*(u32 *)&r = u32Color;', 'set(u32Color>>24,u32Color>>16,u32Color>>8,u32Color);')
    if path=='include/JSystem/JMath/Inline.h':
        for fn,expr in [('PSVECAdd','vec1->@ + vec2->@'),('PSVECSubtract','vec1->@ - vec2->@'),('PSVECScale','src->@ * scalar')]:
            s=body(s,fn+'(', ' '.join('dst->'+axis+' = '+expr.replace('@',axis)+';' for axis in 'xyz'))
        s=body(s,'PSVECDotProduct(', 'return (vec1->x*vec2->x + vec1->y*vec2->y) + vec1->z*vec2->z;')
        s=body(s,'PSVECSquareMag(', 'return (src->z*src->z + src->x*src->x) + src->y*src->y;')
    if path=='include/dolphin/os/OSFastCast.h':
        for suffix,lo,hi in [('s16',-32768,32767),('u8',0,255)]:
            s=body(s,'__OSf32to'+suffix+'(',f'return !(inF > {lo}) ? {lo} : inF >= {hi} ? {hi} : ({suffix})inF;')
    if path=='include/JSystem/JMath/JMath.h':
        # A 45-degree slope indexes the endpoint at 1024. Keep the original
        # contiguous storage size without indexing past the first array.
        s=s.replace('mTable2[0] = TAngleConstant_', 'mTable[1024] = TAngleConstant_',1)
        s=s.replace('f32 mTable[1024];','f32 mTable[1025];',1).replace('f32 mTable2[8];','f32 mTable2[7];',1)
        s=body(s,'gekko_ps_copy12(', '__builtin_memmove(pDest,pSrc,48);')
        s=body(s,'inline f32 JMAHermiteInterpolation(','''
            const f32 delta=p1-p2, t=delta/(p5-p2), t2=t*t, q=t2-t;
            const f32 value=((t+t)*q-t2)*(p3-p6)+p3;
            return value-delta*(t*p4-(p7*q+(p4*q+p4)));''')
        s=body(s,'inline f32 JMAFastSqrt(', 'return x>0 ? __builtin_sqrtf(x) : x;')
    if path=='include/JSystem/J2D/J2DAnimation.h':
        s=body(s,'inline f32 J2DHermiteInterpolation<s16>(', 'return JMAHermiteInterpolation(pp1,*pp2,*pp3,*pp4,*pp5,*pp6,*pp7);')
    if path=='libs/PowerPC_EABI_Support/include/math.h':
        # The editor shims in the snapshot are identity functions.
        s=s.replace('#define __frsqrte(x) (x)', '#define __frsqrte(x) (1.0/__builtin_sqrt((double)(x)))')
        s=s.replace('#define __fabs(x)    (x)', '#define __fabs(x) __builtin_fabs(x)')
        s=s.replace('#define __fabsf(x)   (x)', '#define __fabsf(x) __builtin_fabsf(x)')
    if path=='include/JSystem/JGeometry/Util.h':
        s=body(s,'static f32 sqrt(f32 x)', 'return x>0 ? __builtin_sqrtf(x) : x;')
        s=body(s,'static f32 inv_sqrt(f32 x)', 'return x>0 ? 1.f/__builtin_sqrtf(x) : x;')
    if path=='include/JSystem/JGeometry/Vec.h':
        for method,expr in [('setTVec3f','src[i]'),('negateInternal','-src[i]'),('mulInternal','vec1[i]*vec2[i]')]:
            s=body(s,'inline void '+method+'(', 'for(int i=0;i<3;i++)dst[i]='+expr+';')
        s=re.sub(r'    template <> template <> inline .*TVec3f::.*','',s)
    s=re.sub(r'#ifdef __MWERKS__\s*\n(\s*static [^\n]*\*getSupervisor\(\)[^\n]*)\n\s*#endif',r'\1',s)
    s=re.sub(r'(static \w+Supervisor\s*\*)getSupervisor\(',r'\1getStaticSupervisor(',s)
    s=re.sub(r'\b(GeoRabbitMark|GeoSplash|GeoPuller|GeoCannon|GeoWater|GeoShimmer|GeoSignal|TBalloonString|TLensFlare|TMapObjHanabi|TMapObjPool)::getSupervisor\(',r'\1::getStaticSupervisor(',s)
    if path=='include/JSystem/JSupport/JSUList.h':
        i=s.index('class JSUTree :')
        j=s.index('};',i)
        s=s[:i]+re.sub(r'\b(append|prepend|insert|remove|getFirstLink|getLastLink|mNext|mPrev|mLinkCount|mData|mPtrList)\b',r'this->\1',s[i:j])+s[j:]
    if path=='include/JSystem/JGeometry/Quat.h':
        s=s.replace('TQuat4() {}','using TVec4<T>::x; using TVec4<T>::y; using TVec4<T>::z; using TVec4<T>::w; TQuat4() {}')
    if path=='include/dolphin/os.h':
        s=s.replace('#define AT_ADDRESS\n','#define AT_ADDRESS(xyz)\n')
        s=re.sub(r'^(volatile int __OSTVMode|u32 __OS(?:Bus|Core)Clock) AT_ADDRESS.*?;',r'extern \1;',s,flags=re.M)
    if path=='include/JSystem/JAudio/System/JASHeapCtrl.h':
        s=s.replace('JASThreadingModel::SingleThreaded<JASMemPoolT>::Lock(*this);','typename JASThreadingModel::SingleThreaded<JASMemPoolT>::Lock lock(*this);')
    if path=='include/JSystem/J3D/J3DTransform.h':
        s=body(s,'inline void J3DPSMtx33Copy','__builtin_memmove(dst,src,36);')
    if path=='src/Osako/main.cpp':
        s='extern "C" int ddStartGraphics();\nextern "C" void ddStopGraphics();\n'+s
        s=s.replace('void main(', 'int main(').replace('System::init();','if (!ddStartGraphics()) return 1;\n    System::init();')
        s=s.replace('System::run();','System::run();\n    ddStopGraphics();\n    return 0;')
    # Reserve room for native J2D tables within the original app arena.
    if path=='libs/JSystem/JAudio/System/JASDSPInterface.cpp':
        s+='\nextern "C" const u8 *ddJasCoefficients(){return JASDsp::DSPADPCM_FILTER;}\n'
    if path=='include/Inagaki/GameAudioMgr.h':
        s=s.replace('class CustomMgr : public JAUSoundMgr {', 'class CustomMgr : public JAUSoundMgr { public:')
    if path=='include/Kaneshige/KartInfo.h':
        s=s.replace('return (mKartCharacters) != 0;', 'return !mKartCharacters[1].isComPlayer();')
    if path=='src/Inagaki/GameAudioMain.cpp':
        s=s.replace('Main::Main() {','Main::Main() { _9c=1.f;')
        s=s.replace('void Main::setBgmVolume(f32) {}','void Main::setBgmVolume(f32 v) { _9c=v; }')
        s=s.replace('void Main::startRaceSystemSe(u32) {}','void Main::startRaceSystemSe(u32 id) { startSystemSe(id); }')
        s=s.replace('void Main::startKartSystemSe(u8, u32) {}','void Main::startKartSystemSe(u8, u32 id) { startSystemSe(id); }')
        s='extern "C" { void ddMusicPrepare(unsigned); void ddMusicStart(unsigned,float); float ddStreamGain(unsigned); void ddMusicStop(); unsigned ddMusicID(); }\n'+s
        for fn,call in [('prepareStreamBgm','ddMusicPrepare(id)'),('startStreamBgm','ddMusicStart(id,ddStreamGain(id))'),('stopStreamBgm','ddMusicStop()'),('resetAudio','ddMusicStop()')]:
            stub='void Main::'+fn+'(u32) {}'
            assert stub in s
            s=s.replace(stub,'void Main::'+fn+'(u32 id) { '+call+'; }')
        s=s.replace('u32 Main::getPlayingStreamID() {}','u32 Main::getPlayingStreamID() { return ddMusicID(); }')
        s=s.replace('u32 Main::getPlayingSequenceID() {}','u32 Main::getPlayingSequenceID() { return getSoundHandle6c()->isSoundAttached() ? (*getSoundHandle6c())->getID().mId.mFullId : 0; }')
        s=s.replace('void Main::init(JKRSolidHeap *, u32, void *, void *, u32) {}','')
        s=s.replace('void Main::startSystemSe(u32) {}','')
        s=s[:s.index('bool Main::isWaveLoaded(')]+s[s.index('void Main::checkCourceOnRace('):]
        s=s.replace('Main *Main::msBasic;', 'Main Main::sJAudio; Main *Main::msBasic=&Main::sJAudio;')
    if path=='src/Osako/ErrorViewApp.cpp':
        s=s.replace('GameApp(0x10000, "Err View"', 'GameApp(0x14000, "Err View"')
    if path=='src/Osako/LogoApp.cpp':
        s=s.replace('GameApp(0x4800, "Logo"', 'GameApp(0x6000, "Logo"')
    if path=='src/Osako/system.cpp':
        s='#include "Kameda/PauseManager.h"\nextern "C" void ddMusicPump();\nextern "C" void ddMusicPause(int);\n'+s.replace('        mspDisplay->beginRender();','        ddMusicPause(PauseManager::tstPause());\n        ddMusicPump();\n        mspDisplay->beginRender();')
        s=s.replace('u8 *audioFile =','u32 baaBytes=0;\n        u8 *audioFile =')
        s=s.replace('JKRDvdRipper::ALLOC_DIR_BOTTOM, 0, nullptr, nullptr);','JKRDvdRipper::ALLOC_DIR_BOTTOM, 0, nullptr, &baaBytes);')
        s=s.replace('audioFile, 0, 0);','audioFile, 0, baaBytes);')
        # ARM workers can run immediately. startAudioTask dereferences
        # SequenceApp::ptr()->getHeap(), so publish the app first.
        request='        mspLoTask->request(startAudioTask, nullptr, nullptr);'
        assert s.count(request)==1 and s.count('SequenceApp::create();')==1
        s=s.replace(request,'').replace('SequenceApp::create();','SequenceApp::create();\n'+request)
        s='''extern "C" int ddAppLoop();
extern "C" unsigned ddStepsDue(unsigned);
extern "C" void ddResetClock();
unsigned ddDisplayTicks=1;
bool ddIntermediateStep;
'''+s
        steps=Path(__file__).with_name('system_steps.inc').read_text()
        start=s.index('    void beginFrame()')
        end=s.index('    void endRender()',start)
        run=s.index('    void run()',end)
        s=s[:start]+s[end:run]+steps+s[s.index('    f32 get2DVpX()',run):]
    if path=='include/Osako/AppMgr.h':
        s=s.replace('    static void draw();','''    static unsigned clockScene(){
        if(!mspGameApp||msNextGameApp!=mcKartApp0||msRequest||msCalcStallFrame||msChangeStallFrame)return 0;
        return msGameApp==mcRace||msGameApp==mcSequence?unsigned(msGameApp):0;
    }
    static void draw();''')
    if path=='src/Kaneshige/RaceMgr.cpp':
        i=s.index('void RaceMgr::updateRace()')
        j=s.index('    SYSDBG_BeginUserTime(6);',i)
        s='extern bool ddIntermediateStep;\n'+s[:j]+'    if(ddIntermediateStep)return;\n'+s[j:]
    if path=='libs/JSystem/JUtility/JUTFader.cpp':
        s='extern unsigned ddDisplayTicks;\n'+s
        i=s.index('    if (0 <= mEStatus')
        j=s.index('    draw();',i)
        s=s[:i]+'    for(unsigned step=0;step<ddDisplayTicks;++step){\n'+s[i:j]+'    }\n    if(mStatus==Status_In)return;\n'+s[j:]
    if path=='include/dolphin/vi.h':
        s=s.replace('void VIConfigure(', 'struct _GXRenderModeObj;\nvoid VIConfigure(')
    if path=='libs/JSystem/JUtility/JUTVideo.cpp':
        # A VBlank can arrive during construction. Publish the fully initialized
        # manager and queue before installing either callback.
        for kind in ['Pre','Post']:
            line=f'mPrevious{kind}RetraceCallback = VISet{kind}RetraceCallback({kind.lower()}RetraceProc);'
            assert line in s
            s=s.replace(line,f'mPrevious{kind}RetraceCallback = nullptr;')
            s=s.replace('sManager = new JUTVideo(renderModeObj);','sManager = new JUTVideo(renderModeObj);\n        sManager->'+line)
        s=s.replace('sManager = new JUTVideo(renderModeObj);', 'sManager = new JUTVideo(renderModeObj);\n        int enabled = OSDisableInterrupts();')
        s=s.replace('VISetPreRetraceCallback(preRetraceProc);','VISetPreRetraceCallback(preRetraceProc);\n        OSRestoreInterrupts(enabled);')
        s=s.replace('delete sManager;', 'int enabled = OSDisableInterrupts();\n        delete sManager;\n        OSRestoreInterrupts(enabled);')
    s=re.sub(r'^(#line\s+)0x([0-9A-Fa-f]+)',lambda m:m[1]+str(int(m[2],16)),s,flags=re.M)
    s=re.sub(r'^#include [<"].*',lambda m:m[0].replace('\\','/'),s,flags=re.M)
    s=s.replace('__declspec(weak)','__attribute__((weak))')
    if path.endswith('JMath.cpp'):
        s=s[:s.index('__asm // compute dot')]+'''dp=(p->z*q->z+p->x*q->x)+(p->w*q->w+p->y*q->y);
        '''+s[s.index('if (dp <'): ]
        s=body(s,'void JMAFastVECNormalize(','''float k=1.f/__builtin_sqrtf((src->x*src->x+src->z*src->z)+src->y*src->y);
            dst->x=src->x*k; dst->y=src->y*k; dst->z=src->z*k;''')
        for func,expr in [('JMAVECScaleAdd','vec1->@*scale+vec2->@'),('JMAVECLerp','(vec2->@-vec1->@)*t+vec1->@')]:
            s=body(s,'void '+func+'(', ' '.join('dst->'+axis+' = '+expr.replace('@',axis)+';' for axis in 'xyz'))
        s=body(s,'void JMAMTXApplyScale(register', '''for(int i=0;i<3;i++){
            dst[i][0]=src[i][0]*xScale;dst[i][1]=src[i][1]*yScale;
            dst[i][2]=src[i][2]*zScale;dst[i][3]=src[i][3];}''')
    if path.endswith('stMath.cpp'):
        s=s.replace('__asm { frsqrte recip, x }','recip=1.0f/__builtin_sqrtf(x);')
    if path.endswith('JASHeapCtrl.h'):
        s='class JKRHeap; namespace JASKernel { JKRHeap *getSystemHeap(); }\n'+s
        s=s.replace('operator delete(void *mem, u32 n)','operator delete(void *mem, __SIZE_TYPE__ n)').replace('operator new(u32 n)','operator new(__SIZE_TYPE__ n)')
    if path.endswith('JASTrack.h'):
        s=s.replace('union {\n        struct {','union MoveStorage { MoveStorage():array{}{} \n        struct {')
    if path.endswith(('JAIAudience.cpp','JAIStream.cpp')):
        s=re.sub(r'^DECL_WEAK (.*JASGlobalInstance<.*>::sInstance;)',r'template <> DECL_WEAK \1',s,flags=re.M)
    if path.endswith('JUTAssert.h'):
        s=s.replace('#define JUT_WARNING_F2(...) //','#define JUT_WARNING_F1(...) JUT_WARNING_F2(__VA_ARGS__)\n#define JUT_WARNING_F3(...) JUT_WARNING_F2(__VA_ARGS__)\n#define JUT_WARNING_F2(...) //')
    if path.endswith('JASCalc.cpp'):
        s=re.sub(r'\*\(\([su]\d+ \*\)(s1|s2|usrc)\)\+\+',r'*\1++',s)
    if path.endswith('JASHeapCtrl.cpp'):s=s.replace('JUT_REPORT_MSG("Not enough Memory")','JUT_REPORT_MSG("Not enough Memory");')
    if path.endswith('JAISe.h'):s=s.replace('class JAISe : JASPool','class JAISe : public JASPool')
    if path.endswith('JUTDbPrint.cpp'):s=s.replace('va_end();','va_end(vl);')
    if path.endswith('GameAudioAudience.h'):s=re.sub(r'(?<!->)\bsetting_\.', 'this->setting_.',s)
    if path.endswith('GeoSplash.h'):s=s.replace('GeoSplashSupervisor : GeoObjSupervisor','GeoSplashSupervisor : public GeoObjSupervisor')
    if path.endswith('SequenceApp.cpp'):s=s.replace('(Scene::SceneType)arg','(Scene::SceneType)(u32)arg')
    if path.endswith('JKRSolidHeap.cpp'):s=s.replace('mSolidHead - mStartAddress','mSolidHead - (u8*)mStartAddress')
    if path.endswith('JGeometry/Vec.h'):s=s.replace('(JGeometry::TVec3f&)*this','(JGeometry::TVec3<T>&)*this')
    if path.endswith('JGeometry/Quat.h'):s=s.replace('TQuat4f q','TQuat4<f32> q')
    if path.endswith('JGeometry/Matrix.h'):s=s.replace('std::cosf','::cosf').replace('std::sinf','::sinf')
    # Scope locals within each switch arm, preserving fall-through.
    cases={'JKRAramArchive.cpp':[(297,310)],'JKRMemArchive.cpp':[(232,241)],'JUTResFont.cpp':[(158,166)],
           'ReadPrintMessage.cpp':[(150,156),(156,162)],'KartSoundMgr.cpp':[(689,701)],
           'KartCrash.cpp':[(373,401),(473,498),(545,571)]}
    if Path(path).name in cases:
        lines=s.splitlines(keepends=True)
        for a,b in reversed(cases[Path(path).name]):
            assert 'case ' in lines[a-1] and re.search('case |default:',lines[b-1]),(path,a,b)
            lines[a-1]=lines[a-1].rstrip()+' {\n'
            lines[b-1]='}\n'+lines[b-1]
        s=''.join(lines)
    if path=='src/Kameda/ReadPrintMessage.cpp':
        s=pal_menu.messages(s)
    if path=='include/Inagaki/GameSoundTable.h':
        s=s.replace('        virtual u32 getSoundType', '        CustomSoundTable():JAISoundInfo(true),JAUSoundInfo(true) {}\n        virtual u32 getSoundType')
    if path=='include/JSystem/JAudio/JAUSoundTable.h':
        s=s.replace('return mTypeIds[index * 4];','return mTypeIds[index * 4+3];')
    if path=='src/Yamamoto/kartCtrl.cpp':
        s=s.replace('getKartSound(i)->DoFinishSound(i);',
            'getKartSound(i)->DoInfo(i);if(!i)getKartSound(i)->DoSlipSound(i);\n            getKartSound(i)->DoFinishSound(i);')
        s='extern "C" void ddListener(float,float,float,float,float,float);extern "C" void ddRivalMix(unsigned,float,float,float,float);\n'+s
        s=s.replace('    HaveRabbit();',"""    HaveRabbit();
    if(rcm->getCameraNumber() && kartCount){
        auto &origin=getKartBody(0)->mPos;
        auto view=getKartCam(0)->GetMtx();
        ddListener(origin.x,origin.y,origin.z,view[0][0],view[0][1],view[0][2]);
        for(int k=1;k<kartCount;++k){
            auto &p=getKartBody(k)->mPos;
            ddRivalMix(k,p.x-origin.x,p.y-origin.y,p.z-origin.z,
                (p.x-origin.x)*view[0][0]+(p.y-origin.y)*view[0][1]+(p.z-origin.z)*view[0][2]);
        }
    }
    ddRivalMix(0,0,0,0,0);""")
    if path=='src/Yamamoto/KartSound.cpp':
        s=s.replace('coPad->testButton(', 'coPad && coPad->testButton(')
    if path=='src/Inagaki/ObjectSoundMgr.cpp':
        s='extern "C" bool ddObjectCue(unsigned,float,float,float,unsigned);\n'+s
        s=s.replace('    JAISoundHandle *handle = startSoundCustom(Common::changeRandomId(seID, 0), 0);',
            """    if(mSoundPos && ddObjectCue(seID,mSoundPos->x,mSoundPos->y,mSoundPos->z,unsigned(this)))return;
    JAISoundHandle *handle = startSoundCustom(Common::changeRandomId(seID, 0), 0);""")
    if path=='src/Inagaki/CharacterSoundMgr.cpp':
        s='extern "C" void ddSpeech(unsigned,unsigned,float);\n'+s
        s=s.replace('    starter->startSound(_6c, handle, nullptr);',
            '    if(!kartSound->mKartType)ddSpeech(_6c,charIdx,Parameters::getChibiFlag(_64)?Parameters::getChibiPitch(_6c):1.f);\n    return;')
    if path=='src/Inagaki/KartSoundMgr.cpp':
        s='extern "C" {void ddMotor(unsigned,float,float,unsigned);void ddRivalMotor(unsigned,unsigned,float,float,unsigned);bool ddImpact(unsigned,float);bool ddMotionSe(unsigned);void ddRoad(unsigned,unsigned,float,float);}\n'+s
        s=s.replace('void KartSoundMgr::changeDriver(bool) {}','void KartSoundMgr::changeDriver(bool) { if(!mKartType)setSe(0x1002a); }')
        s=s.replace('    startSoundFromID(engineType + 8);','    if(mKartType)ddRivalMotor(mKartIndex,engineType+28,pitch,volume,0);else ddMotor(engineType+8,pitch,volume,0);return;')
        s=s.replace('        startSoundFromID(soundOffset + (u8)engineType);',
            """        {
            float skip=0;
            if(engineType<4){
                if(soundOffset==0)skip=mSpeed*(UpEngineLoopStart[engineType]/150.f)-10000.f;
                if(soundOffset==4)skip=DownEngineLoopStart[engineType]*(1.f-mSpeed/150.f)-5000.f;
            }
            if(mChibiFlag){pitch*=Parameters::getChibiPitch(soundOffset+engineType);volume*=cEnemyVolumeScale;}
            if(mKartType)ddRivalMotor(mKartIndex,20+soundOffset+engineType,pitch,volume,skip>0?unsigned(skip):0);
            else ddMotor(soundOffset+engineType,pitch,volume,skip>0?unsigned(skip):0);
            return;
        }
        startSoundFromID(soundOffset+engineType);""")
        a=s.index('    const Main *main = Main::getAudio();',s.index('void KartSoundMgr::setCrushSe(u32'))
        b=s.index('    const u8 crushRand',a)
        s=s[:a]+'    if(!ddImpact(soundID,degree))return;\n    mCrushDegree=degree+.6f;\n'+s[b:]
        a=s.index('    mConductStatus = conductStatus;',s.index('void KartSoundMgr::setConductStatus'))
        b=s.index('    u8 characterType',a)
        s=s[:b]+"""    if(mKartType<=1){
        if(!conductStatus)setConductSignal();
        else if(conductStatus==2)setConductOutOfCourse(conductStatus);
        else if(conductStatus==4)setConductTrouble(rpm,conductStatus);
        else if(conductStatus==3)setConductAfterGoal(isBrake);
        else setConductRace(isBrake);
        mPrevConductStatus=conductStatus;
        mPrevSpeed=mSpeed;
        return;
    }
"""+s[b:]
        s='extern "C" bool ddKartCue(unsigned);\n'+s
        a=s.index('void KartSoundMgr::slipParamSet()')
        b=s.index('void KartSoundMgr::checkEcho()',a)
        slip=s[a:b].replace('    const u8 cHandleSlip = 2;', '    u32 roadId=0;')
        i=slip.index('        return;',slip.index('if (mSlipFlags[0]'))
        slip=slip[:i]+'        ddRoad(23,0,0,0);\n'+slip[i:]
        slip=re.sub(r'startSoundHandleNumber\(cHandleSlip, (.*?), 0\);',r'roadId=\1;',slip)
        slip=slip[:slip.index('    JAISoundHandle &handle = (*this)[cHandleSlip];')]+"""
    if(mChibiFlag&&roadId)pitch*=Parameters::getChibiPitch(roadId);
    ddRoad(23,roadId,pitch,volume*mCameraVolume);
}
"""
        s=s[:a]+slip+s[b:]
        s=s.replace('    startSoundHandleNumber(cHandleBrake, soundID, 0);',"""    if(!mKartType){
        float p=.003f*mSpeed+.6f;
        if(mChibiFlag)p*=Parameters::getChibiPitch(soundID);
        ddRoad(24,soundID,p,.8f*(.008f*mSpeed+.25f));return;
    }""")
        s=s.replace('    startSoundHandleNumber(cHandleBound, BoundSe[mGroundSeIndex], 0);',
            '    if(!mKartType){ddRoad(25,BoundSe[mGroundSeIndex],.5f*degree+.5f,degree*mCameraVolume);return;}')
        a=s.index('    JAISoundStarter *soundStarter',s.index('void KartSoundMgr::startSoundHandleNumber'))
        s=s[:a]+'    if(!mKartType&&(soundID>>16)==1&&(handleIndex==1||handleIndex==4)){ddRoad(25,soundID,1.f,1.f);return;}\n'+s[a:]
        start=s.index('void KartSoundMgr::setSe(u32 soundID)')
        at=s.index('    u32 scene = 0;',start)
        s=s[:at]+'    if(mKartType==0 && (ddKartCue(soundID)||ddMotionSe(soundID)))return;\n'+s[at:]
    if path.endswith('JAISound.h'):
        # Keep packed numeric sound IDs unchanged on little-endian ARM.
        s=re.sub(r'u8 mSectionId;\s+u8 mGroupId;\s+u8 b2;\s+u8 b3;', 'u8 b3,b2,mGroupId,mSectionId;',s)
        s=re.sub(r'u16 mSoundType;\s+u16 mShortId;', 'u16 mShortId,mSoundType;',s)
        s=s.replace('class JAISoundChild : JASPool','class JAISoundChild : public JASPool')
    if path in ('libs/JSystem/JKernel/JKRAram.cpp','libs/JSystem/JKernel/JKRAramStream.cpp','libs/JSystem/JKernel/JKRDecomp.cpp'):
        # A consumer may not have run yet when the first producer sends.
        line=re.search(r'    OSInitMessageQueue\(&(?:JKRAramStream::)?sMessageQueue,[^;]+;',s)
        assert line
        init=line[0]
        s=s.replace(init,'',1)
        anchor={'JKRAram.cpp':'    ARQInit();','JKRAramStream.cpp':'    OSResumeThread(mThreadRecord);','JKRDecomp.cpp':'    resume();'}[Path(path).name]
        if path.endswith('/JKRAram.cpp'):init+='\n    OSInitMutex(&JKRAramPiece::mMutex);'
        assert anchor in s
        s=s.replace(anchor,init+'\n'+anchor,1)
    if path=='libs/JSystem/JKernel/JKRAramStream.cpp':
        # JSU can return a short last read. Do not publish stale buffer bytes.
        s=s.replace('if (readLength == 0)','if (readLength <= 0)').replace('writtenLength = 0;\n                break;', 'break;')
        s=s.replace('*command->mReturnSize += length;\n            }','*command->mReturnSize += length;\n            }\n            if (length < bufferSize) break;')
        s=s.replace('JKRAramPcs(0, (u32)buffer, destination, length, nullptr);',
                    '''length = (u32)readLength;
            JKRAramPcs(0, (u32)buffer, destination, length, nullptr);''')
    if path=='libs/JSystem/JKernel/JKRAramPiece.cpp':
        # A completion callback may delete its command as soon as we publish.
        send='    OSSendMessage(&JKRAram::sMessageQueue, message, OS_MESSAGE_BLOCK);'
        assert s.count(send)==1
        s=s.replace(send,'').replace('    unlock();\n    return command;',send+'\n    unlock();\n    return command;',1)
        assert s.count(send)==1
    if path=='libs/JSystem/JKernel/JKRDecomp.cpp':
        s='extern "C" void ddExpand(const unsigned char*,unsigned char*,unsigned long,unsigned long);\n'+s
        s=body(s,'void JKRDecomp::decodeSZP(', 'ddExpand(src,dst,srcLength,dstLength);')
        s=body(s,'void JKRDecomp::decodeSZS(', 'ddExpand(src_buffer,dst_buffer,srcSize,dstSize);')
        s=s.replace('OSSendMessage(&sMessageQueue, decompCmd, 0)', 'OSSendMessage(&sMessageQueue, decompCmd, OS_MESSAGE_BLOCK)')
    if path=='src/Kaneshige/ShimmerScreen.cpp':
        # One GPU snapshot and two live depth tests replace the two
        # synchronous CPU captures and GR16 comparisons in this pass.
        s='extern "C" void ddShimmer(const int*,const unsigned char*,int);\n'+s
        assert s.count('    capture();')==1
        s=s.replace('    capture();','    GXSetAlphaUpdate(GX_FALSE);\n    GXSetColorUpdate(GX_TRUE);')
        a=s.index('    GXBegin(',s.index('void ShimmerScreen::levelDraw'))
        b=s.index('    GXEnd();',a)+len('    GXEnd();')
        s=s[:a]+'    if(level==1)ddShimmer((const int*)mOffsetZ,mBlendRate,isIndActive());'+s[b:]
        s=s.replace('    drawEnd();','    drawEnd();\n    GXSetTevDirect(GX_TEVSTAGE2);\n    GXSetNumIndStages(0);')
    if path=='libs/JSystem/JFramework/JFWDisplay.cpp':
        s='extern "C" void ddSleepTicks(long long);\n'+s
        s=body(s,'void JFWDisplay::threadSleep(', 'ddSleepTicks(time);')
        s='extern "C" void ddBeginDisplay();\nextern "C" void ddEndDisplay();\n'+s
        assert s.count('        clearEfb();\n        preGX();')==1
        s=s.replace('        clearEfb();\n        preGX();','        ddBeginDisplay();\n        clearEfb();\n        preGX();')
        # PAL uses one uniform 4x4 Z24X8 texture solely to clear to far Z.
        tile=s.split('static u8 clear_z_TX[]',1)[1].split('};',1)[0]
        assert bytes(int(v,16) for v in re.findall(r'0x[0-9a-fA-F]+',tile))==bytes([0,255])*16+bytes([255])*32
        assert s.count('GXSetZTexture(')==2
        s=s.replace('        ddBeginDisplay();','        ddBeginDisplayColor(mClearColor);')
        s=s.replace('void JFWDisplay::beginRender(', 'extern "C" void ddBeginDisplayColor(GXColor);\nvoid JFWDisplay::beginRender(')
        s='extern "C" int ddClearFull(unsigned,unsigned);\n'+s
        s=s.replace('    GXSetZTexture(GX_ZT_REPLACE, GX_TF_Z24X8, 0);','')
        start=s.index('    GXBegin(',s.index('void JFWDisplay::clearEfb(int'))
        end=s.index('    GXSetZTexture(GX_ZT_DISABLE',start)
        s=s[:start]+"""    const unsigned packed=(unsigned(color.r)<<24)|(unsigned(color.g)<<16)|(unsigned(color.b)<<8)|color.a;
    if (param_0 || param_1 || param_2!=width || param_3!=height ||
        !ddClearFull(packed,(unsigned(width)<<16)|height)) {
        GXSetViewport(0,0,width,height,1,1);
""" + s[start:end] + """        GXSetViewport(0,0,width,height,0,1);
    }
""" + s[s.index('    GXSetZCompLoc',end):]
        s=s.replace('    calcCombinationRatio();' ,'    ddEndDisplay();\n    calcCombinationRatio();',1)
    if path=='libs/JSystem/JKernel/JKRThread.cpp':
        s=s.replace('    setCommon_heapSpecified(heap, stack_size,', '    if (!setCommon_heapSpecified(heap, stack_size,')
        s=s.replace('param_3);\n    setCommon_mesgQueue', 'param_3)) OSPanic(__FILE__,__LINE__,"Thread creation failed");\n    setCommon_mesgQueue')
        s=s.replace('param_4);\n    setCommon_mesgQueue', 'param_4)) OSPanic(__FILE__,__LINE__,"Thread creation failed");\n    setCommon_mesgQueue')
        # Reserve a request slot across concurrent producers. The worker
        # releases it only after it is done reading all three fields.
        s=s.replace('req->mCb = nullptr;', '__atomic_store_n(&req->mCb, nullptr, __ATOMIC_RELEASE);')
        s=s.replace('if (mRequest[i].mCb == nullptr)', 'if (__atomic_load_n(&mRequest[i].mCb, __ATOMIC_ACQUIRE) == nullptr)')
        s=s.replace('Request *req = searchBlank();','''struct ProducerGuard {
        BOOL enabled = OSDisableInterrupts();
        ~ProducerGuard() { OSRestoreInterrupts(enabled); }
    } guard;
    Request *req = searchBlank();''')
        s=s.replace('req->mCb = callback;', '__atomic_store_n(&req->mCb, callback, __ATOMIC_RELEASE);')
    if path=='libs/JSystem/JKernel/JKRHeap.cpp':
        s=s.replace('u8 *start = (u8 *)OSPhysicalToCached(0);','u8 *start = (u8 *)OSGetArenaLo();')
        s=s.replace('mMemorySize = *(u32 *)((start + 0x28));','mMemorySize = OSGetConsoleSimulatedMemSize();')
        s=s.replace('void *arenaStart = OSInitAlloc(arenaLo, arenaHi, numHeaps);',
                    'void *arenaStart = OSInitAlloc(arenaLo, arenaHi, numHeaps); if (!arenaStart) return false;')
    if path=='libs/JSystem/JKernel/JKRExpHeap.cpp':
        s=s.replace('initArena((char **)&memory, &memorySize, maxHeaps);',
                    'if (!initArena((char **)&memory, &memorySize, maxHeaps)) return nullptr;')
        s=s.replace('heap->_6E = true;', 'if (heap) heap->_6E = true;')
    if path in ('libs/JSystem/JKernel/JKRHeap.cpp','libs/JSystem/JKernel/JKRExpHeap.cpp','libs/JSystem/JKernel/JKRAramStream.cpp','libs/JSystem/JKernel/JKRAramPiece.cpp','libs/JSystem/JKernel/JKRDvdFile.cpp'):
        # Neither the console nor the JUT exception manager exists at firstInit.
        s=s.replace('JUT_PANIC(', 'OSPanic(__FILE__,__LINE__,')
    if path=='src/Osako/ResMgr.cpp':
        s='extern "C" int ddCourseData(void *,unsigned long,int);\n'+s
        s=s.replace('return mspaLoader[mcArcCourse]->getResource(path);','''void *data=mspaLoader[mcArcCourse]->getResource(path);
        if(data && (crsDataId==mcCourseBol || crsDataId==mcCourseBco)){
            long size=mspaLoader[mcArcCourse]->getResSize(data);
            if(size<=0 || !ddCourseData(data,size,crsDataId==mcCourseBol))return nullptr;
        }
        return data;''')
        s='extern "C" void *ddSystemArchive();\nextern "C" void *ddAramArchive();\n'+s
        s=s.replace('JKRMountArchive(_pSystemArc,','JKRMountArchive(ddSystemArchive(),')
        s=s.replace('JKRMountArchive("/ARAM.arc", JKRArchive::MOUNT_ARAM,','JKRMountArchive(ddAramArchive(),')
    if path=='libs/JSystem/JKernel/JKRArchivePub.cpp':
        s=s.replace('JKRArchive *archive = check_mount_already((long)p1, heap);',
                    'if (!p1) return nullptr;\n    JKRArchive *archive = check_mount_already((long)p1, heap);')
        s=s.replace('return new (heap, (mountDirection == MOUNT_DIRECTION_HEAD) ? 4 : -4) JKRMemArchive(p1, 0xFFFF, MBF_0);',
            '''archive = new (heap, (mountDirection == MOUNT_DIRECTION_HEAD) ? 4 : -4) JKRMemArchive(p1, 0xFFFF, MBF_0);
    if (archive && !archive->isMounted()) { delete archive; return nullptr; }
    return archive;''')
    if path=='libs/JSystem/JKernel/JKRMemArchive.cpp':
        s='extern "C" unsigned long ddResidentBytes(const void*);\n'+s
        s='extern "C" int ddMountArchive(void*, unsigned long);\n'+s
        assert s.count('DCInvalidateRange(mArcHeader, loadedSize);')==2
        s=s.replace('u32 loadedSize;', 'u32 loadedSize=0;')
        s=s.replace('DCInvalidateRange(mArcHeader, loadedSize);',
                    """if (!ddMountArchive(mArcHeader, loadedSize)) {
                JKRFreeToHeap(mHeap, mArcHeader);
                mArcHeader=nullptr;
            }""")
        # mount(void*) uses 0xffff as the unknown-length marker.
        s=s.replace('mArcHeader = (SArcHeader *)buffer;',"""if (bufferSize==0xffff) {
        bufferSize=ddResidentBytes(buffer);
        if (!bufferSize) {
            JKRHeap *owner=JKRHeap::findFromRoot(buffer);
            if (!owner || (u32)owner->getEndAddr() <= (u32)buffer) return false;
            bufferSize=(u32)owner->getEndAddr()-(u32)buffer;
        }
    }
    if (!ddMountArchive(buffer, bufferSize)) return false;
    mArcHeader = (SArcHeader *)buffer;""")
    # CodeWarrior accepts J2D tags of up to eight bytes. GCC silently
    # retains only the final four, e.g. NGDcw1 becomes Dcw1.
    if path.startswith("src/") and path.endswith(".cpp"):
        s=re.sub(r"'([a-zA-Z0-9_ ]{5,8})'",lambda m:"0x"+m[1].encode("ascii").hex()+"ULL",s)
    return s

units=[]
empty=[]
for source in sorted((out/'base').rglob('*')):
    if not source.is_file() or source.name.startswith('.'):continue
    rel=source.relative_to(out/'base').as_posix()
    data=source.read_bytes()
    if source.suffix in ('.h','.cpp','.c'):
        data=adapt(rel,data.decode('latin1')).encode('latin1')
    dest=stage/rel
    dest.parent.mkdir(parents=True,exist_ok=True)
    if not dest.exists() or dest.read_bytes()!=data:dest.write_bytes(data)
    if rel.startswith(('src/','libs/JSystem/')) and source.suffix in ('.cpp','.c') and opts.only in rel:
        units.append(rel)
        if not data:empty.append(rel)

# Keep the original portable camera/projection functions. The rest of
# mtx.c contains PPC assembly or bodies compiled out by the preprocessor.
mtx=upstream/'libs/dolphin/mtx'
camera=(mtx/'mtx.c').read_text()
native={'camera.c':'#include "dolphin/mtx.h"\n#include "PowerPC_EABI_Support/MSL_C/PPC_EABI/math_ppc.h"\n'+camera[camera.index('void C_MTXLookAt('):],
        'projection.c':(mtx/'mtx44.c').read_text()}
(stage/'include/raster.h').write_text(Path(__file__).with_name('raster.h').read_text())
(stage/'include/direct.h').write_text(Path(__file__).with_name('direct.h').read_text())
# Share the existing pure format decoder without guest state or the recomp cache.
recomp=Path(__file__).resolve().parent
native['thp.c']=thp_stage.decoder(recomp)
native['drivers.cpp']=drivers.generate(root)
native['lower.c']='unsigned char __lower_map[256]={'+','.join(str(i+32 if 65<=i<=90 else i) for i in range(256))+'};'
decoder=(recomp/'decoder.inc').read_text()
assert decoder.count('index>=0x4000')==1
decoder=decoder.replace('unsigned tlut_fmt) {','unsigned tlut_fmt,unsigned paletteCount) {').replace('index>=0x4000','index>=paletteCount')
(stage/'include/decoder.inc').write_text(decoder)
shutil.copyfile(recomp/'mkdd_texture_tiles.h',stage/'include/mkdd_texture_tiles.h')
shutil.copyfile(Path(__file__).with_name('pal_ast.h'),stage/'include/pal_ast.h')
shutil.copyfile(Path(__file__).with_name('skeleton.h'),stage/'include/skeleton.h')
shutil.copyfile(Path(__file__).with_name('texture.h'),stage/'include/texture.h')
shutil.copyfile(Path(__file__).with_name('mesh.h'),stage/'include/mesh.h')
shutil.copyfile(Path(__file__).with_name('model_asset.h'),stage/'include/model_asset.h')
shutil.copyfile(Path(__file__).with_name('material.h'),stage/'include/material.h')
shutil.copyfile(Path(__file__).with_name('flare_state.h'),stage/'include/flare_state.h')
shutil.copyfile(Path(__file__).with_name('teststring.h'),stage/'include/teststring.h')
shutil.copyfile(Path(__file__).with_name('copy_format.h'),stage/'include/copy_format.h')
for name in ('blo.c','audio_storage.cpp','capture.c','copy_format.c','copy.c','j3d_state.cpp','primitives.c','geo_draw.cpp','flare.cpp','flare_calc.cpp','flare_layout.cpp','butterfly.cpp','skyship.cpp','hanabi.cpp','sun.cpp','anim_load.cpp','anim_table.cpp','anim_track.cpp','anim_calc.cpp','course_data.c','geo_scene.cpp','geo_material.cpp','geo_reset.cpp','geo_models.cpp','geo_contacts.cpp','geo_views.cpp','dsp.cpp','dsp_ai.c','dsp_output.c','race_items.cpp','battle.cpp','scenes.cpp','waves.cpp','pool.cpp','teststring.cpp','award.cpp','particle.cpp','particle_data.c','effects.cpp','lan.cpp','cluster.cpp','rivals.cpp','succession.cpp','item_response.cpp','item_manager.cpp','item.cpp','item_collision.cpp','item_data.cpp','item_motion.cpp','object_pose.cpp','points.cpp','instance.cpp','model.cpp','model_texture.cpp','material.c','shape.cpp','mesh.c','mesh3ds.c','skeleton.cpp','animation.cpp','texture.c','tex3ds.c','geometry.c','draw_buffer.cpp','direct.c','pica.c','archive.c','card.c','dvd.c','disc_io.c','sync.c','context.c','timer.c','resident.c','arena.c','platform.c','alarm.c','aram.c','aram_mount.cpp','decompress.c','video.c','controller.c','wheels.cpp','frame3ds.c','input3ds.c'):
    native[name]=Path(__file__).with_name(name).read_text()
from race_bank import metadata
(stage/'native').mkdir(parents=True,exist_ok=True)
(stage/'native/race_samples.inc').write_text(metadata(root))
from pal_cues import generate as generate_cues
(stage/'native/cue_notes.inc').write_text(generate_cues(root))
(stage/'native/system_cues.inc').write_text(Path(__file__).with_name('system_cues.inc').read_text())
from kart_data import generate
native['kart_data.cpp']=generate(root)
native['debug_font.c']=pal_menu.debug_font(root)
from geo_factory import generate as generate_geo
native['geo_factory.cpp']=generate_geo(root)
native['padclamp.c']=(upstream/'libs/dolphin/pad/Padclamp.c').read_text()
subprocess.run(['picasso','-o',out/'direct.shbin',Path(__file__).with_name('direct.v.pica')],check=True)
shader=','.join(str(x) for x in (out/'direct.shbin').read_bytes())
(stage/'native/direct_shader.h').write_text('static unsigned char directShader[] __attribute__((aligned(4)))={'+shader+'};\n')
selection=Path(__file__).with_name('selection.inc').read_text()
if opts.race_trace:
    native['drivers.cpp']+="""
extern "C" int ddReadDriverPose(int *pose){
    auto b=GetKartCtrl()->getKartBody(0);
    if(!b||!b->mDriverModels[0]||!b->mDriverModels[1])return 0;
    for(int i=0;i<2;++i){
        auto d=b->mDriverModels[i];
        auto &r=rig(d);
        pose[4*i]=r.seat;
        pose[4*i+1]=driverState(d);
        pose[4*i+2]=r.currentClip;
        pose[4*i+3]=int(100*r.phase);
    }
    return 1;
}
"""
    native['frame3ds.c']=native['frame3ds.c'].replace('    ddCaptureEnd();','    extern void ddTracePresent(int); if(active)ddTracePresent(hide);\n    ddCaptureEnd();')
    native['frame3ds.c']='extern void ddMark(int);\n'+native['frame3ds.c'].replace('active=C3D_FrameBegin(0);','ddMark(4);active=C3D_FrameBegin(0);ddMark(5);').replace('C3D_FrameEnd(0);','ddMark(6);C3D_FrameEnd(0);ddMark(7);')
    native['tex3ds.c']='extern void ddMark(int);\n'+native['tex3ds.c'].replace('Entry *e=lookup(&ddTextures.image[map[i]],layout[i]);','ddMark(46);Entry *e=lookup(&ddTextures.image[map[i]],layout[i]);ddMark(47);')
    native['tex3ds.c']='unsigned ddCacheFull,ddNoCopy,ddPageFail,ddLookupFail;\n'+native['tex3ds.c'].replace('if(!e)return NULL;', 'if(!e){ddCacheFull++;return NULL;}').replace('if(!copy)return NULL;', 'if(!copy){ddNoCopy++;return NULL;}').replace('release(slot);return NULL;', 'release(slot);ddPageFail++;return NULL;').replace('ddMark(47);','ddMark(47);if(!e)ddLookupFail++;')
    native['input3ds.c']=native['input3ds.c'].replace('    return keys;', '    extern unsigned ddReplay(short *); return keys|ddReplay(axes);')
    native['platform.c']+='\n'+Path(__file__).with_name('race_trace.inc').read_text()
    native['scenes.cpp']=traced(native['scenes.cpp'],'void calc() override','"title",opened,selected')
    selection=selection.replace('void calc() override{','void calc() override{\n        ddRaceTrace("selection",stage,timer);')
(stage/'native/selection.inc').write_text(selection)
(stage/'native/worker.inc').write_text(Path(__file__).with_name('worker.inc').read_text())
(stage/'native/shimmer.inc').write_text(Path(__file__).with_name('shimmer.inc').read_text())
for name,code in native.items():
    rel='native/'+name
    (stage/rel).write_text(code)
    if opts.only in rel:units.append(rel)

def compile_unit(rel):
    cpp=rel.endswith('.cpp') or rel.endswith('THPPlayer.c')
    obj=out/'obj'/(rel+'.o')
    obj.parent.mkdir(exist_ok=True,parents=True)
    log=obj.with_suffix('.log')
    flags=['-x','c++','-std=gnu++17','-fpermissive','-fno-rtti','-fno-exceptions','-fcheck-new','-fno-sized-deallocation'] if cpp else ['-std=gnu11']
    cmd=['arm-none-eabi-g++' if cpp else 'arm-none-eabi-gcc',*flags,'-mcpu=mpcore','-mfloat-abi=hard','-mtp=soft',
         '-O2','-ffunction-sections','-fdata-sections','-fno-strict-aliasing','-fno-math-errno',
         '-Iinclude','-Ilibs/PowerPC_EABI_Support/include','-DVERSION_Release_eu','-DBUILD_VERSION=1','-DVIDEO_PAL=1',
         '-DREGION_EU=1','-D__memcpy=__builtin_memcpy','-fmax-errors=12','-fdiagnostics-color=never','-c',rel,'-o',str(obj)]
    if rel=='native/dsp_output.c':cmd.append('-I'+str(root/'outputs/native/include'))
    if rel=='native/disc_io.c':
        cmd[cmd.index('-Iinclude'):cmd.index('-DVERSION_Release_eu')]=['-I'+str(root/'outputs/native/include')]
    if rel=='native/card.c':
        cmd.remove('-Ilibs/PowerPC_EABI_Support/include')
    if rel in ('native/blo.c','native/capture.c','native/copy_format.c','native/mesh3ds.c','native/tex3ds.c','native/pica.c','native/sync.c','native/timer.c','native/platform.c','native/dsp_output.c','native/frame3ds.c','native/input3ds.c'):
        cmd[cmd.index('-Iinclude'):cmd.index('-DVERSION_Release_eu')]=['-D__3DS__','-I'+os.environ['DEVKITPRO']+'/libctru/include','-Iinclude']
    elif rel!='native/disc_io.c':
        # CodeWarrior layouts use int-sized enums. Keep libctru-facing units
        # on devkitARM's small-enum ABI, with scalar-only bridge signatures.
        cmd.insert(1,'-fno-short-enums')
    with log.open('wb') as f:
        r=subprocess.run(cmd,cwd=stage,stdout=f,stderr=subprocess.STDOUT)
    if r.returncode:
        obj.unlink(missing_ok=True)
        messages=log.read_text(errors='replace').splitlines()
        return next((m for m in messages if 'error:' in m),messages[-1] if messages else 'compiler failed')
    return ''

with concurrent.futures.ThreadPoolExecutor(opts.jobs) as pool:
    result=dict(zip(units,pool.map(compile_unit,units)))
good=[str(out/'obj'/(u+'.o')) for u,error in result.items() if not error]
print('Compiled',len(good),'of',len(units),'ARM objects')
for error,n in collections.Counter(e for e in result.values() if e).most_common(12):print(n,error[:150])
if not opts.only:
    (report/'empty.txt').write_text('\n'.join(empty)+'\n')
    print('Empty source files:',len(empty))
    (report/'units.tsv').write_text(''.join(f'{u}\t{e or "ok"}\n' for u,e in result.items()))
    if good and len(good)==len(units):
        obj=out/'whole.partial.o'
        subprocess.run(['arm-none-eabi-ld','-r','-o',obj,*good],check=True)
        with (report/'unresolved.txt').open('wb') as f:
            subprocess.run(['arm-none-eabi-nm','-Cu',obj],stdout=f,check=True)
        subprocess.run(['arm-none-eabi-size',obj],check=True)
        shutil.copyfile(obj,report/obj.name)
        warnings=set()
        for unit in units:
            for line in (out/'obj'/(unit+'.log')).read_text(errors='replace').splitlines():
                if re.search(r'warning: (no return statement|control reaches end)',line):warnings.add(line)
        (report/'return-warnings.txt').write_text(''.join(w+'\n' for w in sorted(warnings)))
if not units or len(good)!=len(units):raise SystemExit(1)

if opts.link:
    if opts.only:raise SystemExit('Full link needs the full source set')
    elf=out/'whole.elf'
    elf.unlink(missing_ok=True)
    with (report/'link.log').open('w') as log:
        link=subprocess.run(['arm-none-eabi-g++','-mcpu=mpcore','-mfloat-abi=hard','-mtp=soft',
            '-specs=3dsx.specs',*(['-Wl,--wrap=svcBreak'] if opts.race_trace else []),'-Wl,--gc-sections,-u,tolower','-Wl,-Map='+str(out/'whole.map'),obj,
            '-L'+os.environ['DEVKITPRO']+'/libctru/lib','-lcitro3d','-lctru','-lm','-o',elf],stdout=log,stderr=subprocess.STDOUT)
    missing=sorted(set(re.findall(r"undefined reference to .([^']+)'",(report/'link.log').read_text())))
    (report/'required.txt').write_text(''.join(symbol+'\n' for symbol in missing))
    with (report/'required.txt').open('rb') as src, (report/'required.demangled.txt').open('wb') as dst:
        subprocess.run(['arm-none-eabi-c++filt'],stdin=src,stdout=dst,check=True)
    print('Missing at final link:',len(missing))
    if link.returncode:raise SystemExit(link.returncode)
    subprocess.run(['3dsxtool',elf,out/'whole.3dsx'],check=True)
