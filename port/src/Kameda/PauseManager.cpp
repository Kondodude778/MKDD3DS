extern "C" { extern const unsigned char *ddAssets307[61];
}
extern "C" int ddSetLCD(int);
#include "Kameda/PauseManager.h"
#include "JSystem/JSupport/JSUStream.h"
extern bool ddModern163;
// Single-console pause. PAL layouts 80127560/801279B0, input and clocks 80126828/801280E0.
#include "Kameda/J2DManager.h"
#include "Kameda/ReadPrintMessage.h"
#include "Kameda/PrintMemoryCard.h"
#include "Kameda/SequenceInfo.h"
#include "Kameda/Result2D.h"
#include "Kameda/Pause2D.h"
#include "Kameda/WipeManager.h"
#include "Osako/ResMgr.h"
#include "Osako/system.h"
#include "Osako/FontMgr.h"
#include "Osako/GhostFile.h"
#include "Osako/SystemRecord.h"
#include "Osako/RaceApp.h"
#include "Kaneshige/RaceMgr.h"
#include "Inagaki/GameAudioMain.h"
#include "JSystem/J2D/J2DAnmLoader.h"
#include "JSystem/J2D/J2DScreen.h"
#include "JSystem/JMath/JMath.h"
namespace {
static bool arena247(){auto m=RCMGetManager();return m&&m->isRaceModeMiniGame()&&m->getConsoleNumber()==1&&m->getKartNumber()==4&&!m->isReplayMode();}
static bool ddPauseMode(){auto m=RCMGetManager();return m&&m->getConsoleNumber()==1&&(m->isRaceModeGp()||m->isRaceModeTA()||arena247());}
static void ddPSe(int id){if(auto a=GetGameAudioMain())a->startSystemSe(id);}
static void ddPAudio(int status){if(auto a=GetGameAudioMain())a->setPause(GameAudio::Main::PAUSE_STATUS(status));}
static void ddPFade(){if(auto a=GetGameAudioMain())a->fadeOutAll(40);}
static J2DPicture *ddPic(J2DScreen *s,u64 tag){auto p=s?s->search(tag):nullptr;return p&&p->getTypeID()==J2DPaneType_Picture?static_cast<J2DPicture*>(p):nullptr;}
static float ddPPulse(int f){return 1.f+.3f*(.5f-.5f*JMACosShort(s16(f*65535/50+32767)));}
static J2DScreen *ddPScreen(JKRHeap *h,JKRArchive *arc,const char *name){
    if(!h||!arc)return nullptr;auto p=new(h,0) J2DScreen();return p&&p->set(name,0x40000,arc)?p:nullptr;
}
// PAL_PAUSE_MATH_BEGIN
struct DDPauseClock {
    int state,frame,wait;
    void open(){state=1;frame=-1;wait=0;}
    void step(){switch(state){
        case 1: if(++frame==9)state=2;break;
        case 2: if(++wait>=30)state=3;else frame=9;break;
        case 3:frame=9;break;
        case 4:if(++frame>=20)state=0;break;
    }}
};
// PAL_PAUSE_MATH_END

#include "pause_help.inc"
#line 1411


// Same pause2 J2D materials, texture references, kr animation and menu.
// Only the solo guide subtree is different. Keep the duo/replay paths intact.
static J2DScreen* ddPauseHelp289(JKRHeap* h) {
    if(!ddAssets307[43])return nullptr;
    if(!h)return nullptr;
    auto screen=new(h,0) J2DScreen();
    const unsigned char* data=ddModern163?ddSoloModern289:ddSoloClassic289;
    JSUMemoryInputStream input(data,ddModern163?sizeof ddSoloModern289:sizeof ddSoloClassic289);
    if(!screen || !screen->set(&input,0x40000))return nullptr;
    auto ddShowSolo290=screen->search(0x004e53696e676c65ULL); // NSingle
    if(!ddShowSolo290)return nullptr;
    ddShowSolo290->show();
    auto pad=ddPic(screen,0x504943545f303337ULL);
    if(!pad || !pad->getTexture(0))return nullptr;
    auto lines291=ddPic(screen,0x4c494e4553323931ULL);
    if(!lines291||!lines291->getTexture(0))return nullptr;
    lines291->changeTexture(reinterpret_cast<const ResTIMG*>(ddModern163?ddAssets307[44]:ddAssets307[45]),0);
    pad->changeTexture(reinterpret_cast<const ResTIMG*>(ddAssets307[43]),0);
    return screen;
}
struct DDSoloPause {
    JKRHeap *heap;J2DScreen *screen;J2DAnmTransform *bck,*line[5];J2DAnmColor *bpk;
    J2DPane *kr,*stars[2],*labels[5];struct XY{float x,y;} at[5][2],from[2],target[2],now[2];
    PrintMemoryCard *quit;int dialog,row,count,move,hold[5],clock,fade,pending,wipeTick,wipeDuration;DDPauseClock anim;bool startClosed;
    J2DScreen *over,*word[6];J2DPicture *back,*icons[6],*cursor[6][6],*arrow[2];bool replayOpen,replayTransition;int replayGate,replayAge,replayClosing,replayDelay,replayCmd,replayRow,replayMotion,replayGlow,replaySlots[6],replayBack;float replayFrom,replayY;
    void bind(JKRHeap *h){
        *this={};heap=h;if(!ddPauseMode())return;
        auto mgr=RCMGetManager();bool gp=mgr->isRaceModeGp()||arena247();count=gp?2:5;
        auto arc=ResMgr::getArchive(ResMgr::mcArcMRAMLoc);
        if(gp&&!mgr->isReplayMode()&&!mgr->getKartInfo(0)->getPad(1))
            screen=ddPauseHelp289(h);
        bool soloHelp289=screen!=nullptr;
        if(!screen)screen=ddPScreen(h,arc,gp?"pause2.blo":"pause5.blo");
        if(screen){
            auto raw=JKRFileLoader::getGlbResource(gp?"pause2.bck":"pause5.bck",arc);
            if(raw){bck=static_cast<J2DAnmTransform*>(J2DAnmLoaderDataBase::load(raw));if(bck)screen->setAnimation(bck);}
            if(auto col=JKRFileLoader::getGlbResource(gp?"pause2.bpk":"pause5.bpk",arc)){
                bpk=static_cast<J2DAnmColor*>(J2DAnmLoaderDataBase::load(col));if(bpk)screen->setAnimation(bpk);}
            for(int i=0;i<count;i++){
                labels[i]=screen->search(0x504d31ULL+i);
                if(gp)if(auto p=ddPic(screen,0x504d31ULL+i))p->changeTexture(i?"Mozi_Quit.bti":"Mozi_Continue.bti",0);
                if(auto p=screen->search(0x4c696e6531ULL+i))if(raw){
                    line[i]=static_cast<J2DAnmTransform*>(J2DAnmLoaderDataBase::load(raw));if(line[i])p->setAnimation(line[i]);}
                for(int t=0;t<2;++t)if(auto q=screen->search(0x6b725f61ULL+2*i+t)){
                    at[i][t]={q->getTranslateX(),q->getTranslateY()};q->hide();}
            }
            kr=screen->search(0x6b72ULL);for(int i=0;i<2;++i)stars[i]=screen->search(0x7374617231ULL+i);
            if(gp&&!soloHelp289)padHelp();
        }
        // Replay pause uses Result2D's OverScreen and SetWordLine, not Pause2D's regular list.
        if(mgr->isReplayMode())bindReplay();
    }
    void padHelp(){
        if(!screen)return;auto c=ResMgr::getPtr(ResMgr::mcColor),b=ResMgr::getPtr(ResMgr::mcRace);
        const u64 tags[]={0x544d473031ULL,0x544d473032ULL,0x544d4757ULL,0x544d475731ULL,0x544d475732ULL};
        const int ids[]={0,0,4,1,2};
        for(int i=0;b&&c&&i<5;++i)if(auto p=screen->search(tags[i]))if(p->getTypeID()==J2DPaneType_TextBox){
            auto t=static_cast<J2DTextBox*>(p);auto msg=ReadPrintMessage::getMessage(b,ids[i]);if(!msg)continue;
            if(FontMgr::mspResFont)t->setFont(FontMgr::mspResFont);
            J2DTextBox::TFontSize font;t->getFontSize(font);float f=ReadPrintMessage::getRate(b,ids[i])*.01f;
            t->setFontSize(font.x*f,font.y*f);t->getFontSize(font);
            auto col=ReadPrintMessage::getColor(c,ReadPrintMessage::getDefaultColor(b));t->setFontColor(JUtility::TColor(col),JUtility::TColor(col));
            t->setCharSpace(ReadPrintMessage::getCharSpace(b,ids[i]));char buf[64]={};
            ReadPrintMessage::tagCnv(msg,c,font,sizeof(buf),buf);buf[63]=0;
            // Native J2DTextBox::setString(length, text) copies the second
            // argument literally, unlike retail's printf-style interface.
            // Pass the complete converted PAL message, not the literal "%s".
            t->setString(64,buf);
        }
        bool duo=RCMGetManager()->getKartInfo(0)->getPad(1)!=nullptr;
        if(auto p=screen->search(0x4e53696e676c65ULL)){if(duo)p->hide();else p->show();}
        if(auto p=screen->search(0x4e546167ULL)){if(duo)p->show();else p->hide();}
    }
    int cmd()const{static const int tt[]={0,1,2,4,8};return count==2?(row?8:0):tt[row];}
    void open(){
        anim.open();dialog=fade=move=row=clock=0;pending=13;startClosed=false;
        for(auto &a:hold)a=0;
        for(int j=0;j<2;j++)now[j]=from[j]=target[j]=at[0][j];
        if(bck)bck->setFrame(0);if(bpk)bpk->setFrame(0);for(auto p:line)if(p)p->setFrame(0);
        if(screen)screen->animation();
        ddPSe(0x20008);ddPAudio(1);
    }
    void wipeOut(int duration){
        wipeTick=1;wipeDuration=duration;auto w=WipeManager::getManager();if(w&&w->getResultWipe())w->getResultWipe()->reset();
    }
    void drawWipe(){
        auto w=WipeManager::getManager();if(!w)return;
        int star=fade;
        if(replayOpen&&(replayCmd==1||replayCmd==7)&&replayClosing>=12)star=replayClosing-11;
        if(star&&w->getPreRaceMask())w->getPreRaceMask()->draw(star<39?(star+1)/40.f:1.f,JUTColor(0,0,0,255));
        if(wipeTick>0&&wipeDuration>0&&w->getResultWipe()){
            float rate=float(wipeTick)/wipeDuration;if(rate>1)rate=1;
            int k=J2DManager::getStatus2Kart(0);if(k<0||k>=RCMGetManager()->getKartNumber())return;
            auto circle=w->getResultWipe();JUTColor c(0,0,0,255);circle->calc(0,rate,c);circle->draw(0,rate,c);if(ddSetLCD(1)){circle->draw(0,rate,c);ddSetLCD(0);}
        }
    }
    void reset(){wipeTick=wipeDuration=0;anim={0,-1,0};dialog=fade=0;pending=13;replayOpen=replayTransition=false;replayGate=replayDelay=0;}
    bool pickDialog(){
        if(!quit)quit=new(heap,0) PrintMemoryCard(heap);if(!quit)return false;
        quit->init(PrintMemoryCard::MessageID(39));quit->calc();dialog=1;return true;
    }
    void update(KartGamePad *pad){
        unsigned trigger=pad?pad->getTrigger():0,rep=pad?pad->getRepeat():0;
        if(dialog){quit->calc();int pick=quit->get_14Thing();if(pick==0){dialog=0;anim.state=4;}
            else if(pick==1){dialog=0;quit->init(PrintMemoryCard::MessageID(40));quit->setStuff(0,0,0);}return;}
        if(fade){if(++fade>40){pending=1;fade=0;GETJ2DManager()->startPreRace();}return;}
        if(anim.state!=4&&!move&&count){
            int prev=row;if(rep&0x08000000)row=(row+count-1)%count;else if(rep&0x04000000)row=(row+1)%count;
            if(row!=prev){move=1;clock=0;ddPSe(0x20000);for(int j=0;j<2;++j){from[j]=at[prev][j];target[j]=at[row][j];}}
        }
        anim.step();clock=(clock+1)%50;
        if(bck)bck->setFrame(anim.frame);if(bpk)bpk->setFrame(anim.frame);if(screen)screen->animation();
        float pulse=ddPPulse(clock);
        for(int i=0;i<count;i++){if(i==row){if(hold[i]<7)++hold[i];}else if(hold[i])--hold[i];
            if(line[i])line[i]->setFrame(hold[i]);if(i==row&&labels[i])labels[i]->updateScale(pulse);}
        for(int i=0;i<2;i++){auto &a=now[i],b=target[i],f=from[i];
            if(move>0&&move<8){a.x=f.x+(b.x-f.x)*.125f*move;a.y=f.y+(b.y-f.y)*.125f*move;}
            else a=b;
            if(kr&&stars[i]){stars[i]->setOffset(kr->getTranslateX()+a.x,kr->getTranslateY()+a.y);stars[i]->updateScale(pulse);}}
        if(move&&++move>8)move=0;
        if(anim.state!=3)return;
        if(trigger&KartGamePad::A){int c=cmd();if(c==1){ddPSe(0x20023);ddPFade();ddPAudio(2);fade=1;return;}
            if(c==8&&(RCMGetManager()->isRaceModeGp()||arena247())){pickDialog();return;}
            startClosed=false;anim.state=4;ddPSe(c?0x20023:0x20009);
        }else if(trigger&KartGamePad::START){startClosed=true;anim.state=4;ddPSe(0x20009);ddPAudio(0);}
    }
    void draw(){
        if(screen&&anim.state){auto o=System::getJ2DOrtho();o->setPort();screen->draw(0,0,o);}
        if(dialog&&quit)quit->draw();
    }
    void bindReplay(){
        auto arc=GETJ2DManager()?GETJ2DManager()->getArchive():nullptr;if(!arc)return;
        over=ddPScreen(heap,arc,"OverScreen.blo");back=ddPic(over,Result2D::mOverBackTag);
        for(int i=0;i<6;i++){word[i]=ddPScreen(heap,arc,"SetWordLine.blo");if(!word[i])continue;
            icons[i]=ddPic(word[i],Result2D::mSetWordLineTag[6]);
            for(int j=0;j<6;j++)cursor[i][j]=ddPic(word[i],Result2D::mSetWordLineTag[j]);
            for(int j=0;j<2;j++){auto a=ddPic(word[i],Result2D::mSetWordLineTag[7+j]);if(!i)arrow[j]=a;else if(a)a->hide();}}
    }
    int replayCount(){if(arena247())return 5;return RCMGetManager()->isRaceModeGp()?(gSequenceInfo.isEndGP()?2:3):(gGhostFile.mGhostType==3&&!(gSystemRecord.mOptions&8)?6:5);}
    int replayChoice(){
        if(arena247()){static const int cmd[]={1,3,4,6,8};return cmd[replayRow];}
        int n=replayCount();
        if(RCMGetManager()->isRaceModeGp())return replayRow==0?(gSequenceInfo.isEndGP()?(gSequenceInfo.isGameClr()?11:12):5):replayRow==1?7:8;
        static const int tt[]={1,2,4,7,10,8};return n==5&&replayRow==4?8:tt[replayRow];
    }
    void openReplay(){
        if(!over)bindReplay();replayOpen=true;replayTransition=false;replayAge=replayClosing=replayRow=replayMotion=replayGlow=replayBack=0;replayDelay=11;replayCmd=13;replayFrom=replayY=0;
        for(auto &i:replaySlots)i=0;
        if(arena247()){
            static const char *label[]={"Mozi_One_More_Race.bti","Mozi_Change_Map.bti","Mozi_Change_Character.bti","Mozi_Change_Minigame.bti","Mozi_Quit.bti"};
            auto arc=ResMgr::getArchive(ResMgr::mcArcMRAMLoc);
            for(int i=0;i<5;i++)if(icons[i]){
                if(auto tex=(const ResTIMG*)JKRFileLoader::getGlbResource(label[i],arc))
                    icons[i]->changeTexture(tex,0);
            }
            replayDelay=0;ddPSe(0x20008);return;
        }
        bool gp=RCMGetManager()->isRaceModeGp();int n=replayCount();
        static const char *tt[]={"Mozi_One_More_Race.bti","Mozi_Change_Course.bti","Mozi_Change_Character.bti","Mozi_First.bti","Mozi_SaveGhost.bti","Mozi_Quit.bti"};
        for(int i=0;i<n;i++)if(icons[i])icons[i]->changeTexture(gp?(i==0?(n==2?"Mozi_Next_Com.bti":"Mozi_Next.bti"):i==1?"Mozi_First.bti":"Mozi_Quit.bti"):tt[n==5&&i==4?5:i],0);
        ddPSe(0x20008);ddPAudio(1);
    }
    void replayTick(KartGamePad *pad){
        if(replayDelay){--replayDelay;return;}
        if(dialog&&quit){quit->calc();int pick=quit->get_14Thing();if(pick==0){dialog=0;replayClosing=1;}
            else if(pick==1){dialog=0;quit->init(PrintMemoryCard::MessageID(40));quit->setStuff(0,0,0);}return;}
        int n=replayCount();unsigned b=pad?pad->getTrigger():0;
        if(!replayClosing&&replayAge>=10&&!replayMotion&&pad){int r=replayRow;
            if(pad->getRepeat()&0x08000000)r=(r+n-1)%n;else if(pad->getRepeat()&0x04000000)r=(r+1)%n;
            if(replayRow!=r){replayFrom=replayRow*32.f;replayRow=r;replayMotion=1;replayGlow=0;ddPSe(0x20000);}}
        if(replayMotion){replayY=replayFrom+(replayRow*32.f-replayFrom)*replayMotion*.125f;if(++replayMotion>8)replayMotion=0;}else replayY=replayRow*32.f;
        for(int i=0;i<n;i++){if(i==replayRow){if(replaySlots[i]<8)++replaySlots[i];}else if(replaySlots[i])--replaySlots[i];}
        if(replayClosing){
            ++replayClosing;if(replayClosing==12&&(replayCmd==1||replayCmd==7))ddPFade();
            if(replayClosing==((replayCmd==7||replayCmd==1)?52:12)){
                if(replayCmd==7||replayCmd==1)GETJ2DManager()->startPreRace();
                pending=replayCmd;replayOpen=false;replayTransition=replayCmd!=13;}
        }else if(!arena247()&&((b&KartGamePad::B)||((b&KartGamePad::START)&&replayAge>=39))){replayClosing=1;replayCmd=13;ddPSe(0x20009);ddPAudio(0);}
        else if(replayAge>=39&&(b&KartGamePad::A)){
            replayCmd=replayChoice();
            if(replayCmd==8&&(RCMGetManager()->isRaceModeGp()||arena247())){
                if(!pickDialog()&&arena247())replayClosing=1;
            }
            else{replayClosing=1;ddPSe(replayCmd==8?0x20023:0x20002);if(replayCmd!=8&&!arena247())ddPAudio(2);
                if(replayCmd==1||replayCmd==7)ddPFade();}
        }
        if(replayAge<0x7ffffff0)++replayAge;if(++replayGlow==50)replayGlow=0;
        replayBack+=10;if(replayBack>128)replayBack=128;
        if(replayClosing){replayBack-=10*(replayClosing-1);if(replayBack<0)replayBack=0;}
    }
    void drawReplay(){
        if(!replayOpen||replayDelay)return;auto ctx=System::getJ2DOrtho();ctx->setPort();
        if(back)back->setAlpha(replayBack);if(over){over->draw(0,0,ctx);if(ddSetLCD(1)){over->draw(0,0,ctx);ddSetLCD(0);}}
        float x=replayAge<11?(840.f-84.f*(replayAge-1)):0.f;
        if(replayClosing)x=-84.f*(replayClosing>11?10:replayClosing-1);
        int n=replayCount();
        for(int i=0;i<n;i++)if(word[i]){
            float wave=ddPPulse(replayGlow);if(icons[i])icons[i]->updateScale(i==replayRow?wave:1.f);
            for(auto p:cursor[i])if(p)p->updateScale(replaySlots[i]*.125f,1.f);
            if(!i)for(auto p:arrow)if(p){p->setOffset(p->getTranslateX(),replayY);p->updateScale(wave);}
            word[i]->draw(x,(n==2?208.f:n==3?192.f:n==6?144.f:160.f)+32.f*i,ctx);}
        if(dialog&&quit)quit->draw();
    }
};
DDSoloPause ddPause;
static bool ddRunPause(bool &paused,int &command,KartGamePad *&owner,u32 &gate,bool exec,bool end,bool result,bool special){
    if(!ddPauseMode())return false;if(!exec)return true;
    if((int)gate>=0&&gate<0x7ffffffe)++gate;
    if(ddPause.wipeTick>0&&ddPause.wipeDuration>0){
        if(ddPause.wipeTick==ddPause.wipeDuration&&System::getDisplay()&&SYSTEM_GetFader())SYSTEM_GetFader()->startFadeOut(1);
        if(ddPause.wipeTick<0x7ffffffe)++ddPause.wipeTick;
    }
    if((int)gate<120)return !result;
    auto m=RCMGetManager();auto p=gSequenceInfo.getDecidePad();
    if(m->isReplayMode()){
        if(ddPause.replayTransition)return true;
        auto app=RaceApp::ptr();auto rec=app?app->getPadRecorder():nullptr;
        if(!ddPause.replayClosing && rec && rec->getFrame()>=MAX_INPUT_FRAME_COUNT){
            // PAL 80126B38..80126B88: at the recording limit automatically
            // schedule the same replay restart as selector 7; no new record.
            if(!ddPause.replayOpen){ddPause.replayOpen=true;ddPause.replayDelay=0;ddPause.replayAge=0;ddPause.replayRow=0;}
            paused=true;owner=p;command=13;ddPause.replayCmd=7;ddPause.replayClosing=1;ddPFade();return true;
        }
        if(ddPause.replayOpen){
            ddPause.replayTick(p);paused=ddPause.replayOpen||ddPause.replayTransition;if(!ddPause.replayOpen){command=ddPause.pending;ddPause.pending=13;owner=nullptr;}return true;}
        if(p&&p->testTrigger(KartGamePad::START|KartGamePad::A)){ddPause.openReplay();paused=true;owner=p;command=13;}
        return true;
    }
    if(result)return false;
    if(end&&!special)return true;
    if(!paused){
        auto pad=(special||arena247())?&gGamePad1P:gpaGamePad[0];if(pad&&pad->testTrigger(KartGamePad::START)){owner=pad;paused=true;command=13;ddPause.open();}return true;}
    ddPause.update(owner);
    if(ddPause.pending!=13){command=ddPause.pending;ddPause.pending=13;owner=nullptr;}
    else if(!ddPause.anim.state){command=ddPause.startClosed?0:ddPause.cmd();
        if(!command)paused=false;
        if(!ddPause.startClosed&&!command)ddPAudio(0);
        owner=nullptr;
        if(!ddPause.startClosed)ddPAudio(2);}
    return true;
}
}

extern "C" int ddBattleMenu263(){
    if(!ddPause.replayOpen&&!ddPause.replayTransition)ddPause.openReplay();
    if(ddPause.replayOpen)ddPause.replayTick(&gGamePad1P);
    return ddPause.replayTransition?ddPause.pending:13;
}
extern "C" int ddOutcomeAlpha263(){
    if(ddPause.replayTransition)return 0;
    if(!ddPause.replayOpen)return 255;
    return ddPause.replayAge>=10?0:255-25*ddPause.replayAge;
}
extern "C" int ddPullTAResultChoice();
#include "Kaneshige/RaceMgr.h"
#include "Kameda/Result2D.h"
#include "Kameda/SequenceInfo.h"
extern "C" int ddTakeGPResultChoice();
static Result2D *gpResults;
#include "Kameda/PauseManager.h"
#include "JSystem/JSupport/JSUStream.h"
extern bool ddModern163;
#include "mathHelper.h"

PauseManager *PauseManager::mThis;    // 0x80416298
bool PauseManager::mIsPause;
int PauseManager::mPauseSelector;
int PauseManager::mPauseChoice;
int PauseManager::mPauseNextChoice;
KartGamePad *PauseManager::mPausePad;

PauseManager::PauseManager(JKRHeap *heap) { mThis=this; gpResults=new(heap,0) Result2D(heap); ddPause.bind(heap); reset(); }

void PauseManager::reset() {ddPause.reset(); 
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
 }

void PauseManager::draw() {
    if(ddPause.replayOpen&&arena247()){ddPause.drawReplay();ddPause.drawWipe();return;}
    if(ddPauseMode()&&mIsPause){if(RCMGetManager()->isReplayMode())ddPause.drawReplay();else ddPause.draw();ddPause.drawWipe();return;}struct DDLastWipe{~DDLastWipe(){if(ddPauseMode())ddPause.drawWipe();}} lastWipe; if(mResultStart&&gpResults)gpResults->draw(); }

void PauseManager::exec() {if(ddRunPause(mIsPause,mPauseChoice,mPausePad,_14,mExec,mPauseEnd,mResultStart,_11[0]))return; if(mResultStart&&gpResults)gpResults->calc(gSequenceInfo.getDecidePad()); }

bool PauseManager::tstPause() {
    return mIsPause;
}

void PauseManager::wipeOut(int duration) { if(ddPauseMode())ddPause.wipeOut(duration); }

int PauseManager::getPauseChoice() {if(RCMGetManager()&&RCMGetManager()->isRaceModeTA()){int c=ddPullTAResultChoice();if(c!=13)return c;} int result=ddTakeGPResultChoice();if(result!=13)return result;
    int c=mPauseChoice;
    if(c==8)ddPAudio(2);
    if((c>=2&&c<=4)||c==6)gSequenceInfo._28=1;
    if(c==4||c==6)gSequenceInfo._2c=(c==6);
    return c; }

void PauseManager::setTA() { if(gpResults)gpResults->setTA(); }

#include "JSystem/JAudio/JASFakeMatch2.h"
