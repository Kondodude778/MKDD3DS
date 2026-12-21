// Single-console GP. Keep goal timing separate from the race director's
// post-finish wait. Both are required by J2DManager::isGoalAnmEnd.
#include "Kameda/J2DManager.h"
#include "Kameda/SequenceInfo.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/KartChecker.h"
#include "Osako/Kart2DCommon.h"
#include "Osako/system.h"
#include "Osako/ResMgr.h"
#include "JSystem/J2D/J2DScreen.h"
namespace {
J2DScreen *finishPanel(JKRHeap *heap,const char *name){
    auto arc=GETJ2DManager()->getArchive();
    if(!arc)return nullptr;
    auto s=new(heap,0) J2DScreen();
    return s&&s->set(name,0x40000,arc)?s:nullptr;
}
void finishImage(J2DScreen *s,u64 tag,const ResTIMG *img){
    if(!s)return;
    auto p=s->search(tag);
    if(!p||p->getTypeID()!=J2DPaneType_Picture)return;
    if(!img){p->hide();return;}
    static_cast<J2DPicture*>(p)->changeTexture(img,0);
    p->show();
}
bool singleGP(){
    auto mgr=RCMGetManager();
    return mgr->isRaceModeGp()&&mgr->getConsoleNumber()==1&&
        !mgr->isReplayMode()&&!mgr->mRaceInfo->isWaitDemo();
}
}
#ifdef DD_GOAL_PANEL
namespace { J2DScreen *goalPanel; }
Goal2D::Goal2D(JKRHeap *heap){
    goalPanel=singleGP()?finishPanel(heap,"goal.blo"):nullptr;
    init();
}
void Goal2D::init(){
    mDrawEndFlag=false;
    for(auto &frame:mAnmFrame)frame=0;
}
void Goal2D::calc(){
    if(!singleGP())return;
    auto mgr=RCMGetManager();
    int kart=mgr->getTargetKartNo(0);
    if(kart<0||kart>=mgr->getKartNumber()||!mgr->getKartChecker(kart)->isGoal())return;
    if(mAnmFrame[0]<128)++mAnmFrame[0];
    mDrawEndFlag=mAnmFrame[0]>=128;
}
void Goal2D::drawGoal(){
    if(!goalPanel||!mAnmFrame[0]||mDrawEndFlag)return;
    auto ctx=System::getJ2DOrtho();
    ctx->setPort();goalPanel->draw(0,0,ctx);
}
#else
namespace {
struct FinishTable {
    J2DScreen *layout,*line[8];
    float rowY[8];
    J2DScreen *points[8];
    bool committed;
};
FinishTable finishTable;
}
Result2D::Result2D(JKRHeap *heap){
    auto &t=finishTable;
    t=FinishTable{};
    init();
    if(!singleGP())return;
    t.layout=finishPanel(heap,"resultlayout.blo");
    if(t.layout)for(int i=0;i<8;i++){
        auto anchor=t.layout->search(0x43345f3031ULL+i);
        if(anchor)t.rowY[i]=anchor->getTranslateY();
    }
    for(auto &line:t.line)line=finishPanel(heap,"resultline.blo");
    for(auto &points:t.points)points=finishPanel(heap,"getpoint.blo");
}
void Result2D::init(){
    mDrawFlag=false;
    finishTable.committed=false;
}
void Result2D::calc(KartGamePad *){
    auto &t=finishTable;
    if(t.committed||!singleGP())return;
    auto mgr=RCMGetManager();
    auto common=Kart2DCommon::ptr();
    if(!mgr->isRaceEnd()||!common||mgr->getKartNumber()!=8)return;
    int order[8]={},mask=0;
    for(int i=0;i<8;i++){
        auto c=mgr->getKartChecker(i);
        int rank=c->getRank();
        if(!c->isGoal()||rank<1||rank>8||(mask&(1<<rank)))return;
        order[rank-1]=i;
        mask|=1<<rank;
    }
    mgr->setRaceResult();
    gSequenceInfo.setClrGPCourse();
    t.committed=true;
    auto digit=[&](int n){return common->getNumberTexture(Kart2DCommon::NumberTextureID(n%10));};
    auto cup=mgr->mRaceInfo->getGpCup();
    if(unsigned(cup)<CUP_MAX){
        finishImage(t.layout,mResultLayoutTag[2],common->getCupNameTexture(cup));
        finishImage(t.layout,mResultLayoutTag[3],common->getCupIconTexture(cup));
    }
    int level=mgr->getRaceLevel();
    int cc=level==LVL_50CC?50:level==LVL_100CC?100:150;
    for(int j=0;j<3;j++,cc/=10)finishImage(t.layout,mResultLayoutTag[6-j],cc?digit(cc):nullptr);
    if(level!=LVL_MIRROR)finishImage(t.layout,mResultLayoutTag[10],nullptr);
    finishImage(t.layout,mResultLayoutTag[1],(const ResTIMG*)ResMgr::getPtr(ResMgr::mcCourseNameBti));
    for(int i=0;i<8;i++){
        auto s=t.line[i];
        int kart=order[i];
        auto info=mgr->getKartInfo(kart);
        for(int j=0;j<3;j++)if(!info->isPlayerKart())finishImage(s,mResultLineTag[j],nullptr);
        for(int j=0;j<2;j++){
            int id=info->getDriverCharID(j);
            finishImage(s,mResultLineTag[6-2*j],id>0&&id<cCharIDMax?common->mCharIconTex[id-1]:nullptr);
        }
        finishImage(s,mResultLineTag[7],common->mPosImg[i]);
        auto &time=mgr->getKartChecker(kart)->getTotalTime();
        int ms=time.isAvailable()?time.get():0;
        int clock=ms/60000*100000+ms%60000;
        for(int j=0;j<7;j++,clock/=10)finishImage(s,mResultLineTag[8+j],time.isAvailable()?digit(clock):nullptr);
        int points=SequenceInfo::RANKPOINT[i];
        finishImage(s,mResultLineTag[17],common->mNumberTex[points]);
        int sum=gSequenceInfo.mRankPoint[kart];
        for(int j=1;j<=3;j++,sum/=10)
            finishImage(t.points[i],mGetPointTag[j],j==1||sum?digit(sum):nullptr);
        finishImage(s,mResultLineTag[19],nullptr);
    }
    mDrawFlag=true;
}
void Result2D::draw(){
    auto &t=finishTable;
    if(!mDrawFlag||!t.layout)return;
    auto ctx=System::getJ2DOrtho();
    ctx->setPort();t.layout->draw(0,0,ctx);
    for(int i=0;i<8;i++){
        if(t.line[i])t.line[i]->draw(0,t.rowY[i],ctx);
        if(t.points[i])t.points[i]->draw(535,t.rowY[i],ctx);
    }
}
#endif
