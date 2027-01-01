// DD_J292
// LCD184
#define DD_NATIVE_CREW_ROSTER 1
#define DD_HAVE_CREW_RETURN_MARKER 1
// Part of scenes.cpp. Panels, animation tracks and race icons live for
// the lifetime of the sequence heap. No archive lookups in the draw path.
static unsigned voiceIndex(ECharID id){
    return id==PETEY?18:id==KING_BOO?19:unsigned(id)-1;
}
int horizontal(){
    if(gGamePad1P.testRepeat(JUTGamePad::MAINSTICK_LEFT|JUTGamePad::DPAD_LEFT))return -1;
    if(gGamePad1P.testRepeat(JUTGamePad::MAINSTICK_RIGHT|JUTGamePad::DPAD_RIGHT))return 1;
    return 0;
}
constexpr u64 paneTag(const char *s){
    u64 tag=0;
    for(;*s;s++)tag=(tag<<8)|u8(*s);
    return tag;
}
const ResTIMG *menuImage(JKRArchive *arc,const char *name){
    return arc?(const ResTIMG*)JKRFileLoader::getGlbResource(name,arc):nullptr;
}
struct Panel {
    J2DScreen screen;
    J2DAnmBase *motion=nullptr,*tex=nullptr,*color=nullptr;
    unsigned tick=0;
    void open(JKRArchive *archive,JKRHeap *heap,const char *name,bool whole=true,unsigned loadFlags=0x40000){
        char path[64];
        snprintf(path,sizeof path,"%s.blo",name);
        if(!screen.setPriority(path,loadFlags,archive))OSPanic(__FILE__,__LINE__,"menu %s",name);
        if(!whole)return;
        legacy(archive,heap,name);
    }
    void legacy(JKRArchive*archive,JKRHeap*heap,const char*name){char path[64];
        auto load=[&](const char *ext){
            snprintf(path,sizeof path,"%s.%s",name,ext);
            return bindClip(screen,&screen,clip(archive,heap,path));
        };
        motion=load("bck");tex=load("btk");color=load("brk");
    }
    void show(u64 tag,bool visible){
        if(auto p=screen.search(tag)){if(visible)p->show();else p->hide();}
    }
    void set(u64 tag,const ResTIMG *image){
        auto p=screen.search(tag);
        if(!p||p->getTypeID()!=J2DPaneType_Picture)return;
        if(!image){p->hide();return;}
        static_cast<J2DPicture*>(p)->changeTexture(image,0);
        p->show();
    }
    void advance(unsigned pose){
        if(motion)motion->setFrame(pose);
        J2DAnmBase *tracks[]={tex,color};for(auto a:tracks)if(a&&a->getFrameMax()>0)a->setFrame(tick%a->getFrameMax());
        ++tick;
        screen.animation();
    }
};
#include "solo_selection.inc"
struct Team {
    ECharID driver[2]{};
    EKartID kart=cKartIDNone;
};
struct Grid {
    Team team[8]{};
    int players=1;
    ERaceMode mode=GRAND_PRIX;
    ERaceLevel level=LVL_50CC;
    int cup=0,course=0;
    bool used(ECharID id,int slots)const{
        for(int i=0;i<slots;i++)if(team[i/2].driver[i%2]==id)return true;
        return false;
    }
    static bool available(ECharID id){
        if(id==TOAD||id==TOADETTE)return gSystemRecord.isGameUnlocked(SystemRecord::KinopioCombi);
        if(id==KING_BOO||id==PETEY)return gSystemRecord.isGameUnlocked(SystemRecord::BossCombi);
        return id>cCharIDNone&&id<cCharIDMax;
    }
    static bool fits(const Team &t,EKartID id){
        int w=KartInfo::getDriverWeight(t.driver[0]),v=KartInfo::getDriverWeight(t.driver[1]);
        return (id==PARADE_KART||int(KartInfo::getKartWeight(id))==(w>v?w:v))
            &&SystemRecord::tstSecretKart(id,gSystemRecord.mSecretKart);
    }
    // PAL 8016463C..80164920. Eight races never use the same driver twice;
    // low engine classes pair neighboring roster entries when possible.
    static int take(bool *free,int ordinal){
        for(int i=0;i<20;i++)if(free[i]&&ordinal--==0){free[i]=false;return i;}
        return -1;
    }
    static EKartID cpuKart(ECharID id){
        auto k=KartInfo::getDefaultKartID(id);
        if(SystemRecord::tstSecretKart(k,gSystemRecord.mSecretKart))return k;
        // PAL character init 80157658..B0 includes three stock exceptions.
        switch(int(id)){
            case 14:return EKartID(5);case 16:return EKartID(3);case 10:return EKartID(0);
            default:return KartInfo::getPartnerKartID(id);
        }
    }
    __attribute__((noinline)) void fillRivals(){
        bool free[20];int count=0;
        for(int i=0;i<20;i++){
            auto id=ECharID(SceneMenu::mCharIndex[i]);free[i]=available(id)&&!used(id,2*players);
            count+=free[i];
        }
        for(int i=players;i<8;i++){
            if(count<2)return;
            gSequenceInfo.setRandomSeed();
            int a=take(free,gSequenceInfo.getRandom()%count--);
            int other=gSequenceInfo.getRandom()%count;
            int b=-1;
            if(int(level)>=2)b=take(free,other);
            else if(free[a^1]){b=a^1;free[b]=false;}
            else{
                // A split partner should be filled with another unpaired entry.
                int singles[10],n=0;
                for(int j=0;j<20;j+=2)if(free[j]!=free[j+1])singles[n++]=free[j]?j:j+1;
                if(!n)return;
                b=singles[gSequenceInfo.getRandom()%n];free[b]=false;
            }
            --count;auto &t=team[i];
            t.driver[0]=ECharID(SceneMenu::mCharIndex[a]);t.driver[1]=ECharID(SceneMenu::mCharIndex[b]);
            ECharID larger=KartInfo::getDriverWeight(t.driver[0])>=KartInfo::getDriverWeight(t.driver[1])?t.driver[0]:t.driver[1];
            t.kart=cpuKart(larger);
        }
    }
    __attribute__((noinline)) void chooseRivals(){
        // PAL 8016B244..8016B428: wholesale random order, then selection
        // swaps giving class-specific weight priority. Equal weights keep the
        // shuffled order; do not silently fix rival indices to 1 and 2.
        static const int priority[4][3]={{0,0,0},{0,1,1},{0,1,2},{0,1,2}};
        int order[8],n=8-players;for(int i=0;i<n;i++)order[i]=i+players;
        for(int i=0;i<n;i++){int j=i+gSequenceInfo.getRandom()%(n-i),v=order[i];order[i]=order[j];order[j]=v;}
        for(int i=0;i<n-1;i++)for(int j=n-1;j>i;j--){
            auto w1=KartInfo::getKartWeight(team[order[i]].kart),w2=KartInfo::getKartWeight(team[order[j]].kart);
            if(priority[level][w1]<priority[level][w2]){int v=order[i];order[i]=order[j];order[j]=v;}
        }
        for(int i=0;i<2;i++)gRaceInfo.setRivalKartNo(i,order[i]);
    }
    void publish(){
        bool gp=mode==GRAND_PRIX,tt=mode==TIME_ATTACK;
        if(gp){
            // This is entry from the cup picker only. Subsequent legs bypass
            // Grid::publish, retaining the existing eight crews and cup scores.
            gSequenceInfo.init();
            fillRivals();
        }
        int n=gp?8:tt?4:players;
        gRaceInfo.setRace(mode,n,tt?4:players,players,players);
        gRaceInfo.setRaceLevel(level);
        gRaceInfo.setRandomSeed(OSGetTime());
        gRaceInfo.setItemSlotType(gSystemRecord.mItemSlotType);
        gRaceInfo.mVsLapNum=gSystemRecord.mVsLapNum;
        if(gp){
            gRaceInfo.setGpCup(ERaceGpCup(cup));
            gRaceInfo.mGpStageNo=0;
        }
        gSequenceInfo.mDecidePad=gpaGamePad[0];
        gSequenceInfo.mLevel=level;
        gSequenceInfo._350=players;gSequenceInfo._354=players;
        gSequenceInfo.mMapInfo.cup=cup;
        gSequenceInfo.mMapInfo.course=course;
        gSequenceInfo.mMapIndex=4*cup+course;
        SceneCourseSelect::mCup=cup;
        SceneCourseSelect::mCourse=course;
        for(int i=0;i<n;i++){
            const Team &t=team[tt?0:i];
            auto pad=i<players?gpaKartPad[i]:nullptr;
            if(pad)gRaceInfo.setConsoleTarget(i,i,false);
            gRaceInfo.setKart(i,t.kart,t.driver[0],pad,t.driver[1],nullptr);
            int start=gp?(players==2&&i<2?6+i:7-i):i;
            gRaceInfo.setStartPosIdx(i,start);
            gSequenceInfo.setStartNo(i,start);
            if(i<2&&i<players){
                gSequenceInfo.set_318_charId(i,0,t.driver[0]);
                gSequenceInfo.set_318_charId(i,1,t.driver[1]);
                gSequenceInfo.set_318_kartId(i,t.kart);
                gSequenceInfo.set_318_Pad(i,pad);
            }
        }
    }
};
static bool resumeTimeTrialCrew=false,resumeTimeTrialMode=false,resumeCrewFromCourse=false;

// PAL SceneMenu 80156ba0..80156cec takes these images from Kart2DCommon,
// replacing the window corners used as placeholders in the BLO.
static const ResTIMG *battleSymbol(int i){
    const int slot[]={0,2,1};
    auto common=Kart2DCommon::ptr();
    return common?common->mBattleIconTex[slot[i]]:nullptr;
}

struct BattleRules {
    Panel panel;
    J2DAnmBase *rows[3][4]{},*pulse[3]{},*snap{};
    const ResTIMG *photos[3]{};
    J2DTextBox *help264=nullptr;
    char lines264[3][512]{};
    float size264[3]{},space264[3]{};
    // One clock for the entire picker, independent of the rule's flip.
    static constexpr int interval272=180,fade272=18;
    int cycle264=0;
    void initHelp264(){
        auto tb=panel.screen.search(paneTag("TBtl"));
        if(!tb||tb->getTypeID()!=J2DPaneType_TextBox||!FontMgr::mspResFont)return;
        void *msg=ResMgr::getPtr(ResMgr::mcBattle),*bmc=ResMgr::getPtr(ResMgr::mcColor);
        if(!msg||!bmc)return;
        auto box=static_cast<J2DTextBox*>(tb);
        box->setFont(FontMgr::mspResFont);
        if(!box->getFont())return;
        J2DTextBox::TFontSize font;box->getFontSize(font);
        unsigned c=ReadPrintMessage::getColor(bmc,ReadPrintMessage::getDefaultColor(msg));
        box->setFontColor(JUtility::TColor(c),JUtility::TColor(c));
        // PAL text order is balloon, bomb, shine, unlike the menu.
        constexpr int order[]={0,2,1};
        const int saved=ReadPrintMessage::mNum[0];
        ReadPrintMessage::mNum[0]=KartChecker::getWinBombPointForMenu(4);
        for(int j=0;j<3;++j){
            int i=order[j];
            size264[j]=font.y*ReadPrintMessage::getRate(msg,i)*.01f;
            space264[j]=ReadPrintMessage::getCharSpace(msg,i);
            J2DTextBox::TFontSize f{size264[j],size264[j]};
            ReadPrintMessage::tagCnv(ReadPrintMessage::getMessage(msg,i),bmc,f,512,lines264[j]);
        }
        ReadPrintMessage::mNum[0]=saved;
        box->setString((s16)512,"");
        if(!box->getStringPtr())return;
        box->mFlags&=~15u;
        help264=box;
    }
    void applyHelp264(){
        if(!help264)return;
        constexpr int half=interval272,fade=fade272,hold=half-fade;
        int t=cycle264%half;
        float blend=t<hold?0.f:float(t-hold+1)/(fade+1);
        blend=blend*blend*(3.f-2.f*blend);
        if(cycle264>=half)blend=1.f-blend;
        int alpha=lines264[ruleIdx][0]?int(blend*255.f+.5f):0;
        auto bg=pic(paneTag("BtlPict"));
        bg->setAlpha(255-alpha);
        help264->setAlpha(alpha);
        help264->setOffset(304.f,257.f);
        help264->updateScale(1.73f);
    }
    int pose[3]{},age=0,preview=24,last=-1;
    J2DPicture *pic(u64 tag){return static_cast<J2DPicture*>(panel.screen.search(tag));}
    static constexpr u64 tags[4]={paneTag("Curs1"),paneTag("Bar1"),paneTag("Word1"),paneTag("BtlP1")};
    BattleRules(JKRArchive*a,JKRHeap*h){
        auto names=SceneFactory::ptr()->getArchive(11);
        panel.open(a,h,"selectbattle",false,0x01040000);
        auto bck=clip(a,h,"selectbattle.bck"),bpk=clip(a,h,"selectbattle.bpk");
        for(int i=0;i<3;i++){
            char key[40];
            snprintf(key,sizeof key,"Mozi_Battle%d.bti",i+1);
            panel.set(tags[2]+i,menuImage(names,key));
            panel.set(tags[3]+i,battleSymbol(i));
            photos[i]=menuImage(a,SceneMenu::mBattleName[i]);
            pulse[i]=bindClip(panel.screen,pic(tags[0]+i),bpk);
            for(int j=0;j<4;j++)
                rows[i][j]=bindClip(panel.screen,pic(tags[j]+i),bck);
        }
        initHelp264();
        auto np=panel.screen.search(paneTag("NPict"));
        snap=bindClip(panel.screen,np,bck);
        const char *hidden[]={"TBtl","WUnder","NRemove","CCBar1","CCBar2","CCWord1","CCWord2","CCBtlP1","CCBtlP2"};
        for(auto key:hidden)
            panel.show(paneTag(key),false);
    }
    void enter(){
        age=0;preview=24;last=-1;cycle264=0;
        for(int i=0;i<3;i++)pose[i]=ruleIdx==i?19:14;
    }
    void step(int y){
        ++age;
        if(y&&age>=10){
            ruleIdx=(ruleIdx+3+y)%3;menuCue(0x20000);preview=25;
        }else if(preview>24)preview=preview>=34?24:preview+1;
        if(age>10 && ++cycle264==2*interval272)cycle264=0;
        if(last!=ruleIdx){
            if(help264){
                __builtin_memcpy(help264->getStringPtr(),lines264[ruleIdx],512);
                help264->setFontSize(size264[ruleIdx],size264[ruleIdx]);
                help264->setCharSpace(space264[ruleIdx]);
            }
            // PAL 80156e18..80156ff0 samples both states from the offscreen
            // CC panes. The line, word and icon have separate TEV colors.
            for(int i=0;i<3;i++){
                int c=i==ruleIdx?0:1;
                auto bar=pic(paneTag("CCBar1")+c);
                pic(tags[1]+i)->setBlackWhite(bar->getBlack(),bar->getWhite());
                pic(tags[2]+i)->setWhite(pic(paneTag("CCWord1")+c)->getWhite());
                pic(tags[3]+i)->setWhite(pic(paneTag("CCBtlP1")+c)->getWhite());
            }
            if(last<0)panel.set(paneTag("BtlPict"),photos[ruleIdx]);
            last=ruleIdx;
        }
        if(preview==29)panel.set(paneTag("BtlPict"),photos[ruleIdx]);
        if(snap)snap->setFrame(preview);
        for(int i=0;i<3;i++){
            int target=i==ruleIdx?19:14;
            pose[i]+=(pose[i]<target)-(pose[i]>target);
            for(auto a:rows[i])if(a)a->setFrame(pose[i]);
            if(pulse[i]&&pulse[i]->getFrameMax()>0)pulse[i]->setFrame(age%pulse[i]->getFrameMax());
        }
        panel.screen.animation();
        // Keep the authored scale, including the word/icon overshoot at 17.
        auto np=panel.screen.search(paneTag("NPict"));
        np->setOffset(304.f,257.f);np->updateScale(1.82f*(snap?np->getScaleX():1.f));
        for(int i=0;i<3;i++){
            const float center=114.f+110.f*i;
            const float x[]={49,-3,305,123},y[]={-7,35,0,1};
            for(int j=0;j<4;j++)pic(tags[j]+i)->setOffset(x[j],center+y[j]);
        }
    }
    void draw(J2DOrthoGraph*g,MenuBackground*back,float x,bool overlay,int ztick){
        applyHelp264();
        if(help264&&help264->getAlpha())help264->show();
        panel.show(paneTag("NPict"),true);
        for(int i=0;i<3;i++)for(auto tag:tags)panel.show(tag+i,false);
        panel.screen.draw(x,0,g);
        if(help264)help264->hide();
        if(!ddSetLCD(1))return;
        g->setPort();if(!overlay&&back)back->draw(g);
        panel.show(paneTag("NPict"),false);
        for(int i=0;i<3;i++)for(auto tag:tags)panel.show(tag+i,true);
        {DDZScope248 z(ztick);panel.screen.draw(x,0,g);}ddSetLCD(0);g->setPort();
    }
};

// A confirmed solo course load is the commit point. Menu navigation,
// automatic demos and character/track re-selection never write these cursors.
static void remember291(bool battle){
    unsigned current=lastSolo291<0?0u:unsigned(lastSolo291);
    if(battle){
        if(unsigned(ruleIdx)>=3)return;
        current=(current&12u)|3u|(unsigned(ruleIdx)<<4);
    }else{
        const auto mode=gRaceInfo.getRaceMode();
        if(mode==TIME_ATTACK)current=(current&~3u)|1u;
        else if(mode==GRAND_PRIX||mode==VERSUS_RACE){
            unsigned level=unsigned(gRaceInfo.getRaceLevel());
            if(level>3)return;
            current=(current&48u)|(level<<2)|((ddSoloVS163||mode==VERSUS_RACE)?2u:0u);
        }else return;
    }
    if(int(current)!=lastSolo291&&ddMenuWrite291(current))lastSolo291=int(current);
}

#include "course39.inc"
class DriverCount final:public Scene {
    enum Stage {Count,Mode,Engine,Front,Rear,Kart,Cup,Track,Loading};
    Stage stage=Count;
    Grid grid;
    BattleRules *battleRules=nullptr;
    bool restore291=false;
    void restoreMenu291(){
        restore291=false;
        if(lastSolo291<0||retailSelect.at<int>(0x20f4)!=0)return;
        int mode=lastSolo291&3,engine=(lastSolo291>>2)&3;
        if(engine==3&&!gSystemRecord.isGameUnlocked(SystemRecord::Mirror))engine=2;
        retailSelect.at<int>(0x2100)=mode==1?2:0;
        retailSelect.at<int>(0x2104)=engine;
        ddSoloVS163=mode==2;
        arenaSelected=mode==3;
        ruleIdx=lastSolo291>>4;
    }
    bool pickingRule=false;
    ddselect::State retailSelect;bool drivingSelect=false;
    bool returnCourse=false;
    bool resumeBattleRules263=false;int ttReturn264=0;
    JKRHeap *heap;
    MenuBackground *background=nullptr;
    MenuTitleLine *heading=nullptr;
    Panel count,mode,characters,plus,anchors,pairs[10],under,cup[5],cupCursor;
    const ResTIMG *label[21]{},*power[4]{},*powerName[4]{},*badge[8]{};
    const ResTIMG *cupNames[5]{},*map[16]{},*names[16]{};
    int lastCursor=-1,lastWho=-1,lastStage=-1;
    int boundCup=-1,boundMap=-1,boundLevel=-1;
    int cursor=0,who=0,option=0;
    unsigned timer=0;
    CharacterSelect3D *preview=nullptr;
    J2DPane *previewAnchor=nullptr;
    NameEntryHelper *ttName=nullptr;
    char name[4]{};
    int ttNameStep=0,ttNameTicks=0;
    void beginTimeTrial(){
        grid.mode=TIME_ATTACK;grid.level=LVL_150CC;
        if(!ttName){
            J2DPane *slot[3];
            for(int i=0;i<3;i++)slot[i]=mode.screen.search(paneTag("NNM1")+i);
            if(slot[0]&&slot[1]&&slot[2]&&ddselect::haveDrums()){
                __builtin_memcpy(name,gSystemRecord.mDefaultName,4);name[3]=0;
                ttName=new(heap,0) NameEntryHelper(slot,name,heap,&gGamePad1P,true);
            }
        }
        if(!ttName){who=cursor=0;go(Front);chooseDriver(0);return;}
        __builtin_memcpy(name,gSystemRecord.mDefaultName,4);name[3]=0;
        ttName->init(name);ttNameStep=1;ttNameTicks=0;
    }
    void timeTrialName(bool a,bool b){
        // PAL 8015D778..8015DF88: slide to name, edit the three original
        // reels, then a separate confirmation. B on the first reel goes back.
        if(ttNameStep==1&&++ttNameTicks>15){ttName->startEdit();ttNameStep=2;}
        else if(ttNameStep==2){
            if(ttName->mAction==3){ttNameStep=3;ttNameTicks=0;}
            else if(ttName->mAction==4){ttNameStep=0;}
        }else if(ttNameStep==3&&++ttNameTicks>10){
            if(b){ttName->startEdit();ttNameStep=2;menuCue(0x20004);}
            else if(a){
                if(__builtin_memcmp(name,gSystemRecord.mDefaultName,4)&&CardAgent::getPrintMemoryCard()){
                    gSystemRecord.setDefaultName(name);CardAgent::ask(CardAgent::mcCommand3,0);ttNameStep=4;
                }else ttNameStep=5;
            }
        }else if(ttNameStep==4&&!CardAgent::getState())ttNameStep=5;
        ttName->calc();
        mode.show(paneTag("MtaName"),ttNameStep!=0);
        for(int i=0;i<3;i++)mode.show(paneTag("NNM1")+i,ttNameStep!=0);
        const char *ready[]={"OK_wb11","OKm11","OK_w11"};
        for(auto n:ready)mode.show(paneTag(n),ttNameStep==3||ttNameStep==4);
        if(ttNameStep==5){
            if(!(gSystemRecord.mOptions&8)){
                gSequenceInfo.setGhostFlag(3);
                if(SequenceApp::ptr()->ready(SCENE_GHOST_LOAD_SAVE)){ttNameStep=0;SequenceApp::ptr()->setNextScene(SCENE_GHOST_LOAD_SAVE);}
            }else{ttNameStep=0;who=cursor=0;go(Front);chooseDriver(0);}
        }
    }
    bool chooseComplete=false;
    int exitCharacter=-1;
    unsigned picked=0;
    J2DPane *namePane[4]{};
    int nameFrames[3]{};
    bool pendingRear=false;int pendingPick=-1;
    void updateNames(){
        if(grid.players!=1)return;
        auto &team=grid.team[0];
        bool f=(picked&1)&&!chooseComplete,b=(picked&2)&&!chooseComplete;
        bool shown[4]={f,f,b,stage==Kart&&!chooseComplete};
        for(int i=0;i<4;i++)if(auto pane=namePane[i]){
            if(shown[i])pane->show();else pane->hide();
            if(i<3){
                int frame=shown[i]?(nameFrames[i]<9?nameFrames[i]+1:9):0;
                if(frame!=nameFrames[i]&&plus.motion){
                    plus.motion->setFrame(frame);
                    pane->animationTransform(static_cast<J2DAnmTransform*>(plus.motion));
                }
                nameFrames[i]=frame;
            }
        }
        bool kart=stage==Kart&&!chooseComplete;
        const char *ready[]={"N_P1","OK_w11","OK_wb11","OKm11","ArL11","ArR11","Ksb11","Ksm11"};
        for(auto key:ready)characters.show(paneTag(key),kart);
    }
    void clearPreview(){
        picked=0;chooseComplete=false;exitCharacter=-1;pendingPick=-1;pendingRear=false;
        for(auto &f:nameFrames)f=-1;
        if(preview)preview->init();
    }
    void updatePreview(){
        if(!preview||grid.players!=1)return;
        // Retail single-console SceneMenu 80162FC0..80163124. Argument order:
        // seat, character ID, translation, Euler angles, author scale.
        auto &team=grid.team[0];
        JGeometry::TVec3f pos[2],rot[2];
        pos[0].set(170.f,110.f,380.f);pos[1].set(-385.f,-150.f,-380.f);
        rot[0].set(352.f,346.f,4.f);rot[1].set(353.f,13.6f,356.f);
        for(int j=0;j<2;j++){
            if(picked&(1u<<j)){
                preview->setCharacter(0,j,team.driver[j],pos[j],rot[j],j?1.85f:.95f);
                preview->setCharacterStatus(0,j,CharacterSelect3D::CHARACTER_STATUS(chooseComplete?2:1));
            }else preview->setCharacterStatus(0,j,CharacterSelect3D::STATUS_0);
        }
        if(stage==Kart&&unsigned(team.kart)<cKartIDMax){
            JGeometry::TVec3f kp,kr;kp.set(0.f,5.f,0.f);kr.set(0.f,320.f,0.f);
            preview->setKart(0,team.kart,kp,kr,1.2f);
        }
        preview->calc();
    }
    float previewShiftLCD() const {
        const float y=previewAnchor?previewAnchor->getTranslateY():325.f;
        if(y<=325.f)return -69.f;
        if(y>=590.f)return 0.f;
        return -69.f*(590.f-y)/265.f;
    }
    void drawPreview(){
        if(!preview||!previewAnchor||grid.players!=1)return;
        // SceneMenu ctor 8015700C..3C, draw 801585C0..617. The viewport
        // tracks N_HC1 during its slide, not a hand-picked 3DS crop.
        float w=System::get2DVpW(),halfH=.5f*System::get2DVpH(),h=halfH+124.f;
        if(w<=0||h<=0)return;
        J2DOrthoGraph view(0,halfH-124.f,w,h,-1.f,1.f);
        view.scissor(0,0,w,halfH*2);
        view.place(0,halfH-124.f+previewAnchor->getTranslateY()-325.f+previewShiftLCD(),w,h);
        view.setPort();preview->draw(0,w/h);mOrtho->setPort();
    }
    J2DPane *seatPane[20]{};
    int seatFrame[20]{},lastSeatPose[20]{};
    // Solo GP uses two A edges: select a cup, then confirm the race.
    // Other modes keep their existing course-flow state machine.
    enum CupStep { Browse, ToConfirm, Confirm, ToBrowse, ExitBack, ExitRace };
    CupStep cupStep=Browse;
    unsigned cupAge=0,cupFrame=0;bool defer192=false;
    bool ttOK=false;int ttOKFrame=0;
    J2DPicture *ttDigits[2][7]{};
    const ResTIMG *trophies[5][3]{};
    float cupMix=0.f; // 0 = row layout, 1 = selected cup centred.
    J2DPane *cupPreview=nullptr,*cupList=nullptr,*cupOK=nullptr,*cupBest=nullptr;
    J2DAnmBase *galleryFade=nullptr;
    int galleryTick=0,backMap=-1;
    int cupCount()const{
        int visible=gSystemRecord.isGameUnlocked(SystemRecord::SpecialCup)?4:3;
        return visible==4&&soloGP()&&gSystemRecord.isGameUnlocked(SystemRecord::AllCupTour)?5:visible;
    }
    bool soloTT()const{return grid.mode==TIME_ATTACK&&grid.players==1;}
    bool soloGP()const{return grid.mode==GRAND_PRIX&&grid.players==1;}
    bool cupExiting()const{return cupStep==ExitBack||cupStep==ExitRace;}
    void setCupPanePose(J2DPane *p,float f){
        if(!under.motion||!p)return;
        under.motion->setFrame(f);
        p->animationTransform(static_cast<J2DAnmTransform*>(under.motion));
    }
    void cupPose(){
        // PAL calcAnm 8016A8D8..8016AA38: slide selected to (301,140);
        // the other cups shrink about their own screen origins.
        for(int i=0;i<cupCount();i++)cup[i].screen.updateScale(i==grid.cup?1.f:1.f-cupMix);
        // Each BCK subtree owns a different frame in the original. Never
        // drive the entire lower BLO with one clock.
        float listFrame=cupExiting()&&cupFrame>6?float(15-cupFrame):
            float(cupAge>9?9:cupAge);
        setCupPanePose(cupList,listFrame);
        setCupPanePose(cupPreview,10.f);
        float confirmFrame=cupMix*9.f;
        // course_end decrements these two tracks once per tick from tick 7.
        if(cupExiting()&&cupFrame>6){
            float end=float(15-cupFrame);
            if(confirmFrame>end)confirmFrame=end;
        }
        setCupPanePose(cupOK,soloTT()?float(ttOKFrame):confirmFrame);
        setCupPanePose(cupBest,soloTT()?float(9*cupMix):confirmFrame);
    }
    void soloCup(bool accept,bool back,int x,int y=0){
        if(cupExiting()){
            if(cupFrame<15)++cupFrame;
            cupXShift=-600.f*cupFrame/15.f;
            cupPose();
            if(cupFrame==15&&cupStep==ExitBack){go(Kart);}
            return;
        }
        if(cupAge<16)return; // course_init(frame=15) still owns this tick.
        if(cupStep==ToConfirm||cupStep==ToBrowse){
            if(cupFrame<15){
                ++cupFrame;
                cupMix=cupStep==ToConfirm?cupFrame/15.f:1.f-cupFrame/15.f;
                cupPose();
            }else{
                // calcAnm changes state only on its first frame > 15.
                // The input poll for that tick has already been skipped.
                cupStep=cupStep==ToConfirm?Confirm:Browse;
                if(soloTT())go(cupStep==Confirm?Track:Cup);
            }
            return;
        }
        if(accept){
            if(cupStep==Confirm){
                if(soloTT()){
                    if(!ttOK){ttOK=true;menuCue(0x20003);return;}
                    if(ttOKFrame!=9)return;
                }
                ddARMStart((ddEdges&4)?1:0);menuCue(0x20002);course39::ddBeginConfirm192();cupStep=ExitRace;cupFrame=0;defer192=true;go(Loading);
            }else{
                menuCue(0x20003);cupStep=ToConfirm;cupFrame=1;cupMix=1.f/15.f;
                cupPose();
            }
        }else if(back){
            menuCue(0x20005);cupFrame=0;
            if(cupStep==Confirm){
                if(soloTT()&&ttOK){ttOK=false;return;}
                cupStep=ToBrowse;cupFrame=1;cupMix=1.f-1.f/15.f;cupPose();
            }else cupStep=ExitBack;
        }else if(soloTT()&&cupStep==Confirm&&!ttOK&&y){
            grid.course=(grid.course+4+y)%4;menuCue(0x20000);
        }else if(y&&cupStep==Browse&&cupCount()==5){
            static int home=2;
            if(grid.cup==4)grid.cup=home;else{home=grid.cup;grid.cup=4;}
            grid.course=0;galleryTick=0;backMap=-1;menuCue(0x20000);
        }else if(x&&cupStep==Browse){
            int n=cupCount();
            grid.cup=(grid.cup+n+x)%n;grid.course=0;galleryTick=0;backMap=-1;menuCue(0x20000);
        }
    }
    float cupXShift=0;
    // One cached transform object per pair is enough: evaluate the two
    // separate Cha1/Cha2 subtrees immediately at their own clip times.
    void stepSeatClips(){
        for(int i=0;i<20;i++){
            auto &p=pairs[i/2];auto pane=seatPane[i];
            int frame=seatFrame[i];
            if(frame<18 || (frame>=19 && frame<27))++frame;
            if(p.motion&&pane&&frame!=lastSeatPose[i]){
                p.motion->setFrame(frame);
                pane->animationTransform(static_cast<J2DAnmTransform*>(p.motion));
                lastSeatPose[i]=frame;
            }
            seatFrame[i]=frame;
        }
    }
    bool prepared=false;
    void prepareCourses(){
        if(prepared)return;
        auto a=SceneFactory::ptr()->getArchive(SCENE_COURSE);
        if(!a)return;
        under.open(a,heap,"courseselect_under");
        cupCursor.open(a,heap,"cupcursor");
        cupList=under.screen.search(paneTag("NWCourse"));
        cupPreview=under.screen.search(paneTag("NCo_Pict"));
        cupOK=under.screen.search(paneTag("N_OK"));
        cupBest=under.screen.search(paneTag("NBest1"));
        const char *panels[]={"kinokocup","flowercup","starcup","specialcup","ReverseCup2"};
        for(int i=0;i<5;i++){
            cup[i].open(a,heap,panels[i]);
            cupNames[i]=menuImage(a,SceneCourseSelect::mCupName[i]);
        }
        for(int i=0;i<16;i++){
            auto &d=SceneCourseSelect::mCourseData[i];
            map[i]=menuImage(a,d.copName);
            names[i]=menuImage(a,d.coName);
        }
        if(auto cups=SceneFactory::ptr()->getArchive(12)){
            char name[24];
            for(int i=0;i<5;i++)for(int j=0;j<3;j++){
                snprintf(name,sizeof name,"Cup%c%d.bti",'A'+i,j+1);
                trophies[i][j]=menuImage(cups,name);
            }
        }
        for(int line=0;line<2;line++)for(int j=0;j<7;j++){
            auto pane=under.screen.search(paneTag(line?"BestL0":"BestT0")+j);
            if(pane&&pane->getTypeID()==J2DPaneType_Picture)ttDigits[line][j]=static_cast<J2DPicture*>(pane);
        }
        const char *keys0[]={"N_Remove","NRandom","NBest1","N_OK","Co_Pict2","CupTro"};
        for(auto key:keys0)
            under.show(paneTag(key),false);
        if(soloGP()){
            under.show(paneTag("N_OK"),true);
        }
        galleryFade=bindClip(under.screen,under.screen.search(paneTag("Co_Pict2")),
            clip(a,heap,"courseselect_under.bpk"));
        prepared=true;
    }
    void showCourseTimes(ECourseID id){
        auto common=Kart2DCommon::ptr();if(!common)return;
        // PAL 8016AEAC..8016B230: BestT0/L0 are milliseconds units,
        // through BestT6/L6 (tens of minutes). The seven marker glyphs
        // indicate an invalid record; zero is a legitimate recorded time.
        for(int line=0;line<2;line++){
            auto &digits=ttDigits[line];bool present=true;for(auto p:digits)if(!p)present=false;
            if(!present)continue;
            auto rec=line?gSystemRecord.getBestLap(id):gSystemRecord.getTARecord(id,0);
            bool dash=!rec||!rec->isValid()||!rec->getRaceTime().isAvailable();
            int min=0,sec=0,ms=0;if(!dash)rec->getRaceTime().get(&min,&sec,&ms);
            common->changeNumberTexture(min,digits+5,2,dash,dash);
            common->changeNumberTexture(sec,digits+3,2,true,dash);
            common->changeNumberTexture(ms,digits,3,true,dash);
        }
    }
    void bindCourses(){
        // PAL 801697AC..80169A00: the brochure changes every 90 frames,
        // or every 360 to the next constituent cup in All-Cup. The brochure
        // has no bearing on the actual GP grid or its shuffled course order.
        bool gp=soloGP();
        int within=gp?galleryTick/90%4:grid.course;
        int selected=(grid.cup==4?galleryTick/360%4:grid.cup)*4+within;
        if(boundCup!=grid.cup){
            boundCup=grid.cup;
            if(gp){
                auto &result=gSystemRecord.getGPRecord(SceneCourseSelect::mRaceGpCup[grid.cup],grid.level);
                under.set(paneTag("CupTro"),result.isValid()&&result.mRank<3?trophies[grid.cup][result.mRank]:nullptr);
            }else under.show(paneTag("CupTro"),false);
            under.set(paneTag("CupName"),cupNames[grid.cup]);
            for(int i=0;i<4;i++)under.set(paneTag("Course01")+i,grid.cup==4?cupNames[i]:names[grid.cup*4+i]);
        }
        if(boundMap!=selected){
            boundMap=selected;
            if(soloTT())showCourseTimes(SceneCourseSelect::mCourseData[selected].courseID);
            under.set(paneTag("Co_Pict"),map[selected]);
        }
        int fadeFrame=galleryTick%90;
        if(!gp || backMap<0 || fadeFrame>=21){
            if(backMap!=selected){
                backMap=selected;under.set(paneTag("Co_Pict2"),map[selected]);
            }
        }
        if(!galleryFade||!gp)under.show(paneTag("Co_Pict2"),!gp);
        else{
            galleryFade->setFrame(fadeFrame<21?fadeFrame:0);
            if(auto p=under.screen.search(paneTag("Co_Pict2")))
                if(auto mat=static_cast<J2DPicture*>(p)->getMaterial())mat->animation();
        }
        if(gp)galleryTick=(galleryTick+1)%1440;
        auto mark=under.screen.search(paneTag("NCoCurs1"));
        auto row=under.screen.search(paneTag("Course01")+grid.course);
        if(mark&&row)mark->setOffset(mark->getTranslateX(),row->getTranslateY());
        under.show(paneTag("NCoCurs1"),stage==Track);
        if(soloTT()){
            if(ttOK&&ttOKFrame<9)++ttOKFrame;else if(!ttOK&&ttOKFrame>0)--ttOKFrame;
            under.show(paneTag("N_OK"),ttOKFrame>0);
            under.show(paneTag("NBest1"),true);
            setCupPanePose(cupOK,ttOKFrame);
            setCupPanePose(cupBest,cupMix*9.f);
        }
        cupCursor.advance(cupCursor.tick%79);
    }
    unsigned char crewIntroTicks=0;
    // PAL calc/draw owns the menu emitter group, not the race particle pass.
    void menuParticles(bool draw){
        auto fx=JPEffectMgr::getEffectMgr();if(!fx)return;
        if(draw){j3dSys.reinitGX();fx->draw_for2D();mOrtho->setPort();}else fx->calc_forMenu();
    }
    void legacyCrew(){
        if(!characters.motion)characters.legacy(mArchive,heap,"select_character1");
        if(!plus.motion)plus.legacy(mArchive,heap,"select_character_plus1");
        for(auto&p:pairs)if(!p.motion){p.legacy(mArchive,heap,"select_character_cc");p.advance(18);}
    }
    void drawPairs(){
        if(!ddSetLCD(1))return;
        if(background)background->draw(mOrtho);
        ddGroupUI=8;
        for(int band=0;band<2;band++){
            int ids[5],count=0;
            for(int j=band*5;j<band*5+5;j++)
                if(Grid::available(ECharID(SceneMenu::mCharIndex[2*j])))ids[count++]=j;
            for(int col=0;col<count;col++){
                float x=304.f+112.1f*(col-(count-1)*.5f);
                // Both pairs share the first row's upward-facing cursor.
                {
                    auto tab=static_cast<J2DPicture*>(pairs[ids[col]].screen.search(paneTag("CC2")));
                    if(tab&&tab->isVisible()&&tab->getTexture(0)){
                        auto image=tab->getTIMG(0);
                        for(int p=0;p<4;++p)if(image==badge[p+4]&&badge[p]){
                            tab->changeTexture(badge[p],0);
                            break;
                        }
                    }
                }
                // Centre four rows on the lower LCD. RANDOM has its own upper-screen pane.
                constexpr float rowPitch = 100.8f;
                pairs[ids[col]].screen.draw(x,224.f + (2*band-1.5f)*rowPitch,mOrtho);
            }
        }
        ddGroupUI=0;
        if(!ddSetLCD(0))return;
        // The hint follows its own animation, independent of the panel slide.
        ddGroupUI=6;characters.screen.draw(0,11,mOrtho);ddGroupUI=0;
    }
    // PAL select_character_cc.bpk has independent colour keys for each
    // badge, portrait and window. A shared playback clock would select
    // both members of a pair and darken both when only one was taken.
    J2DAnmColor *pairColors=nullptr;
    void pairColor(Panel &panel,unsigned track,int frame){
        if(!pairColors||track>=pairColors->getUpdateMaterialNum())return;
        auto mat=panel.screen.getMaterial(pairColors->getUpdateMaterialID(track));
        if(!mat)return;
        GXColor color;
        pairColors->setFrame(frame);
        pairColors->getColor(track,&color);
        mat->getColorBlock()->setMatColor(0,color);
    }
    void bindDrivers(){
        if(lastCursor==cursor&&lastWho==who&&lastStage==int(stage))return;
        lastCursor=cursor;lastWho=who;lastStage=int(stage);
        auto &t=grid.team[who];
        for(int j=0;j<20;j++){
            int id=SceneMenu::mCharIndex[j],owner=-1;
            for(int slot=0;slot<who*2+(stage==Rear?1:stage==Kart?2:0);slot++)
                if(grid.team[slot/2].driver[slot%2]==id)owner=slot/2;
            bool active=stage!=Kart&&cursor==j;
            auto &p=pairs[j/2];
            int player=active?who:owner;
            pairColor(p,j%2,player+1);
            pairColor(p,2+j%2,owner<0?1:0);
            pairColor(p,4+j%2,player+1);
            p.show(paneTag("CWC1")+j%2,active);
            p.set(paneTag("CC1")+j%2,player>=0?badge[player]:nullptr);
        }
        characters.show(paneTag("Wait11"),false);
        const char *keys1[]={"ArR11","ArL11","Ksb11","Ksm11"};
        for(auto key:keys1)characters.show(paneTag(key),stage==Kart);
        const char *keys2[]={"OK_wb11","OKm11","OK_w11"};
        for(auto key:keys2)characters.show(paneTag(key),false);
        if(who==0&&grid.players==1){
            if(picked&1)plus.set(paneTag("N11F"),label[t.driver[0]]);
            if(picked&2)plus.set(paneTag("N11B"),label[t.driver[1]]);
        }
        if(stage==Kart&&who==0&&unsigned(t.kart)<cKartIDMax){
            const u64 tags[]={paneTag("MP11S1"),paneTag("MP11A1"),paneTag("MP11W1")};
            for(int i=0;i<3;i++)for(int k=0;k<5;k++)
                plus.show(tags[i]+k,k<SceneMenu::mKartPerf[3*int(t.kart)+i]);
        }
    }
    void go(Stage s){
        if(s==Front&&(stage==Engine||stage==Mode)){
            if(grid.players==1)crewIntroTicks=25;
            for(int i=0;i<20;i++){seatFrame[i]=0;lastSeatPose[i]=-1;}
        }
        if(s==Cup&&stage==Kart){
            boundCup=boundMap=-1;ttOK=false;ttOKFrame=0;galleryTick=0;backMap=-1;cupStep=Browse;cupFrame=cupAge=0;cupMix=0.f;cupXShift=600.f;row223.reset(grid.cup);
            if(prepared){
                for(auto &c:cup)c.screen.updateScale(1.f);
                under.show(paneTag("N_OK"),soloGP());
            }
        }
        if(s==Front&&(stage==Engine||stage==Mode))clearPreview();
        if(s==Kart&&(stage==Cup||stage==Track)&&retailSelect.crewReady()&&nativeCrewRoster){
            if(preview)preview->init();retailSelect.crewReturn(3);drivingSelect=true;stage=Kart;timer=0;return;
        }
        if(retailSelect.valid&&!returnCourse&&(s==Count||((s==Mode||s==Engine)&&grid.players==1))){
            retailSelect.reset(s==Count?0:6,option==1?2:0,grid.level==LVL_MIRROR?3:int(grid.level));drivingSelect=true;
        }else drivingSelect=false;
        stage=s;timer=0;lastStage=-1;zCount248=zMode248=0;
        if(!heading||s==Loading||drivingSelect)return;
        auto title=s==Count?MenuTitleLine::mcHowManyPlayers:
            s<=Engine?MenuTitleLine::mcSelectMode:
            s<=Kart?MenuTitleLine::mcCharacterSelect:
            s==Cup&&grid.mode==GRAND_PRIX?MenuTitleLine::mcCupSelect:MenuTitleLine::mcCourseSelect;
        heading->drop(title);
    }
    void chooseDriver(int delta){
        for(int i=0;i<20;i++){
            cursor=(cursor+20+delta)%20;
            auto id=ECharID(SceneMenu::mCharIndex[cursor]);
            if(Grid::available(id)&&!grid.used(id,2*who+int(stage==Rear)))return;
            if(!delta)delta=1;
            if(i==9&&(delta==2||delta==-2))delta=delta/2;
        }
    }
    void chooseKart(int delta){
        auto &t=grid.team[who];
        for(int i=0;i<cKartIDMax;i++){
            cursor=(cursor+cKartIDMax+delta)%cKartIDMax;
            auto id=EKartID(SceneMenu::mKartIndex[cursor]);
            if(::ddKarts163 || Grid::fits(t,id)){t.kart=id;return;}
            if(!delta)delta=1;
        }
    }
    bool nativeCrewRoster=false; int engineSlide=0; int zCount248=0,zMode248=0;
    bool returningTitleLCD=false;
    void beginTitleLCD(){
        returningTitleLCD=true;
        if(auto display=System::getDisplay())if(auto f=display->getFader()){
            f->setColor(JUtility::TColor(0,0,0,255));
            f->startFadeOut(15);
        }
    }
    void completeTitleLCD(){
        if(auto display=System::getDisplay())if(auto f=display->getFader())
            if(f->getStatus()!=JUTFader::Status_Out)return;
        if(auto app=SequenceApp::ptr())if(app->ready(SCENE_TITLE))app->setNextScene(SCENE_TITLE);
    }
    // Borrow the third bar and VS panes for one draw only. Preserve the BCK playback.
    void drawPlayerCountLCD(){
        lcdRow=grid.players;
        ddGroupUI=9;count.screen.draw(0,0,mOrtho);ddGroupUI=0;
        if(ddSetLCD(1)){
            if(background)background->draw(mOrtho);
            {DDZScope248 z(zCount248);ddGroupUI=10;count.screen.draw(0,-38,mOrtho);ddGroupUI=0;}
            ddSetLCD(0);
        }
    }
    void drawLowerBackground(){
        if(background&&ddSetLCD(1)){
            background->draw(mOrtho);
            ddSetLCD(0);
        }
    }
    void drawSoloModes163(){
        auto &s=mode.screen;
        if(retailSelect.at<int>(0x20f4)!=0){DDZScope248 z(zMode248);drawLowerBackground();s.draw(0,0,mOrtho);if(retailSelect.edit)retailSelect.edit->draw(mOrtho);return;}
        const bool timeTrial=retailSelect.at<int>(0x2100)==2;
        struct Pose{J2DPane *p;float x,y,sx,sy;bool shown;};
        Pose pos[42];int n=0;
        auto get=[&](const char*name){
            auto p=s.search(paneTag(name));
            if(p)pos[n++]={p,p->getTranslateX(),p->getTranslateY(),p->getScaleX(),p->getScaleY(),p->isVisible()};
            return p;
        };
        auto shift=[&](const char*name,float y){if(auto p=get(name))p->setOffset(p->getTranslateX(),p->getTranslateY()+y);};
        auto borrow=[&](const char*dest,const char*ref,float y){
            auto q=s.search(paneTag(ref));auto p=get(dest);
            if(q&&p){p->show();p->setOffset(q->getTranslateX(),q->getTranslateY()+y);p->updateScale(q->getScaleX(),q->getScaleY());}
        };

        // Restore the PAL Battle panes alongside the solo VS ones. Both extra
        // cursors keep their own authored horizontal animation.
        borrow("N_Mode2","N_Mode1",0);
        if(const char* keys[]={"M4crsr1","M4bar1","MNgpP21","MNvsP21","MNminP21","Mgpm1N","MvsN","MminiN"};true)for(auto key:keys)
            if(auto p=get(key))p->hide();
        borrow("N_Mode12","N_Mode11",0);
        borrow("M4bar3","M4bar4",128);
        borrow("M4bar2","M4bar4",228);
        auto cursor=[&](const char* key,float dy){
            if(auto q=s.search(paneTag("M4crsr4")))if(auto p=get(key)){
                p->show();p->setOffset(q->getTranslateX(),q->getTranslateY()+dy);
            }
        };
        cursor("M4crsr3",128);
        cursor("M4crsr2",228);
        shift("MvsN1",128);
        shift("MminiN1",87);
        borrow("MNVspc1","MNgpP11",128);
        borrow("MMinPN11","MNgpP11",228);
        if(auto p=s.search(paneTag("MNgpP11"));p&&!p->isVisible()&&(ddSoloVS163||arenaSelected)){
            if(auto v=s.search(paneTag(ddSoloVS163?"MNVspc1":"MMinPN11")))v->hide();
            get("MNgpP11")->show();
        }
        if(const char* keys[]={"M4bar4","M4crsr4","MNgpP11","MgpmN2"};true)for(auto key:keys)shift(key,-72);
        if(const char* keys[]={"M4bar5","M4crsr5","MNtaP11","MtamN"};true)for(auto key:keys)shift(key,-113);

        lcdRow=arenaSelected?3:ddSoloVS163?2:retailSelect.at<int>(0x2100)==2?1:0;
        const float t=engineSlide/9.f;
        engineMixLCD=t*t*(3.f-2.f*t);
        modeTravelLCD=0.f;
        const int st264=retailSelect.at<int>(0x20e0);
        clockSlide264=timeTrial&&(ttReturn264>0||(engineSlide&&retailSelect.edit&&retailSelect.edit->mAction==4)||st264==6||st264==8);
        if((engineSlide&&st264==8)||(timeTrial&&(st264==6||st264==8))){
            // M4bar4 has a resting left edge of -10 in the original layout.
            if(auto bar=s.search(paneTag("M4bar4"))){
                modeTravelLCD=10.f;
                for(auto node=bar;node&&node!=&s;node=node->getParentPane())
                    modeTravelLCD+=node->getTranslateX();
            }
        }
        if(!timeTrial&&engineSlide>0&&engineSlide<9){
            if(auto p=get("N_Pw_gp1"))p->show();
            if(auto p=get(arenaSelected?"MMinPN11":ddSoloVS163?"MNVspc1":"MNgpP11"))p->show();
        }
        // TT219. Exclude the stock ribbon even on the cancellation tick.
        // Its native pass has no letters and would appear under the clock.
        auto entry=get("MtaName");
        if(entry)entry->hide();
        if(timeTrial&&engineSlide<9)
            if(auto icon=get("MNtaP11")){
                icon->show();
                // The ribbon transition collapses the whole TT group. Restore
                // the group for this draw only and keep MNtaPic's local BCK
                // shared by the case, both eyes and the hand.
                if(clockSlide264)icon->updateScale(1.f,1.f);
            }
        ddGroupUI=1;s.draw(0,0,mOrtho);ddGroupUI=0;
        if(timeTrial&&engineSlide&&entry&&retailSelect.edit){
            auto &edit=*retailSelect.edit;
            J2DOrthoGraph zoom=*mOrtho;
            const auto &b=mOrtho->getOrtho();
            constexpr float scale=1.30f,ax=304.f,ay=260.f;
            // Both the letters (scissored) and frames use this projection.
            // Divide the shared GP displacement by the ribbon's zoom once.
            const float dx=modeTravelLCD+610.f*(1.f-engineMixLCD);
            entry->setOffset(ax+dx/scale,ay);
            zoom.mOrtho.set(ax+(b.i.x-ax)/scale,ay+(b.i.y-ay)/scale,
                            ax+(b.f.x-ax)/scale,ay+(b.f.y-ay)/scale);
            float savedY[3]{};
            J2DPane *slot[3]{};
            for(int i=0;i<3;++i){
                auto p=edit.mDrums[i]->mNamePict->getParentPane();
                if(p&&p->lcdTag()==lcdName("NSlot")){
                    // NameEntry.bck raises the focused slot from 28 to 15.
                    // Only flatten this lift, leaving the reel and arrows animated.
                    slot[i]=p;savedY[i]=p->getTranslateY();
                    p->setOffset(p->getTranslateX(),28.f);
                }
            }
            zoom.setPort();
            entry->show();
            entry->draw(0,0,&zoom,false,true);
            for(auto drum:edit.mDrums)drum->draw(&zoom);
            entry->hide();
            mOrtho->setPort();
            for(int i=0;i<3;++i)if(auto p=slot[i])p->setOffset(p->getTranslateX(),savedY[i]);
        }
        if(ddSetLCD(1)){
            if(background)background->draw(mOrtho);
            {DDZScope248 z(pickingRule?-1:zMode248);
             ddGroupUI=2;s.draw(arenaSelected?-610.f*engineMixLCD:0.f,-52,mOrtho);ddGroupUI=0;}
            ddSetLCD(0);
        }
        while(n){auto &p=pos[--n];p.p->setOffset(p.x,p.y);p.p->updateScale(p.sx,p.sy);if(p.shown)p.p->show();else p.p->hide();}
    }
    void cacheRetailTeams(){
        for(int k=0;k<gRaceInfo.mKartNum;k++){
            auto info=gRaceInfo.getKartInfo(k);grid.team[k].driver[0]=info->getDriverCharID(0);grid.team[k].driver[1]=info->getDriverCharID(1);grid.team[k].kart=info->getKartID();
        }
        nativeCrewRoster=true;
    }
    void begin(){
        if(nativeCrewRoster){
            // setRaceData already set the original crews/weight/class/random seed. Only
            // publish the selections that the subsequent Course scene is responsible for.
            gSequenceInfo.mMapInfo.cup=grid.cup;gSequenceInfo.mMapInfo.course=grid.course;gSequenceInfo.mMapIndex=4*grid.cup+grid.course;
            SceneCourseSelect::mCup=grid.cup;SceneCourseSelect::mCourse=grid.course;
            if(soloGP()){gRaceInfo.setGpCup(ERaceGpCup(grid.cup));gRaceInfo.mGpStageNo=0;}
        }else grid.publish();
        int idx=grid.cup==4?gSequenceInfo._3cc[0]:grid.cup*4+grid.course;
        auto id=SceneCourseSelect::mCourseData[idx].courseID;
        if(grid.players==1)remember291(false);
        ResMgr::loadCourseData(id,grid.players>1?ResMgr::mcOrder_1:ResMgr::mcOrder_2);
        SYSTEM_StartFadeOut(30);
        go(Loading);
    }
public:
    DriverCount(JKRArchive *a,JKRHeap *h,bool course=false):Scene(a,h),returnCourse(course),heap(h){
        auto factory=SceneFactory::ptr();
        if(auto arc=factory->getArchive(9))background=MenuBackground::ptr()?MenuBackground::ptr():new(h,4) MenuBackground(arc);
        if(auto arc=factory->getArchive(8))heading=MenuTitleLine::create(arc,h);
        count.open(a,h,"howmanydrivers",false,0x01040000);
        mode.open(a,h,"selectmode",false,0x01040000);
        for(int i=0;i<3;i++){
            mode.set(paneTag("MMinP13")-i,battleSymbol(i));
            mode.set(paneTag("MMinP23")-i,battleSymbol(i));
        }
        const auto *bar190=menuImage(a,"bar2.bti"),*light190=menuImage(a,"light2.bti");
        if(bar190&&light190&&a->getResSize(bar190)>=32800&&a->getResSize(light190)>=544)
            ddLoadArt190(bar190,light190);
        if(!course)retailSelect.init(a,h,mode,count,heading);
        if(!retailSelect.valid){count.legacy(a,h,"howmanydrivers");mode.legacy(a,h,"selectmode");}
        bool deferCrew=!course&&retailSelect.valid;
        characters.open(a,h,"select_character1",!deferCrew,0x01040000);
        plus.open(a,h,"select_character_plus1",!deferCrew,0x01040000);
        const char *part[]={"N11F","N11H","N11B","N_MP11"};
        for(int i=0;i<4;i++)namePane[i]=plus.screen.search(paneTag(part[i]));
        // PAL 80155744..5754: layout-only anchor archive has no BCK, BTK or BRK.
        anchors.open(a,h,"select_character_cc_layout",false,0x01040000);
        previewAnchor=characters.screen.search(paneTag("N_HC1"));
        if(factory->getArchive(13)){
            bool fresh=!CharacterSelect3D::ptr();
            auto m=CharacterSelect3D::create(h);
            if(ddSelect3DReady(m))preview=m;
            else if(m&&fresh)delete m;
        }
        auto common=Kart2DCommon::ptr();
        for(int i=0;i<10;i++){
            pairs[i].open(a,h,"select_character_cc",!deferCrew,0x01040000);
            if(!deferCrew)pairs[i].advance(18);
            {
                auto &sc=pairs[i].screen;
                auto first=static_cast<J2DPicture*>(sc.search(paneTag("CWC1")));
                auto second=static_cast<J2DPicture*>(sc.search(paneTag("CWC2")));
                if(first&&second&&first->getTexture(0)){
                    second->changeTexture(first->getTIMG(0),0);
                    second->setTexCoord(first->getTexCoord(0));
                }
            }
            // 80155FD8..80156050 binds the transform to the two parent
            // panes, not a single playback cursor for the whole pair.
            for(int k=0;k<2;k++){
                seatPane[2*i+k]=pairs[i].screen.search(paneTag("Cha1")+k);
                seatFrame[2*i+k]=lastSeatPose[2*i+k]=18;
            }
            for(int k=0;k<2;k++){
                int id=SceneMenu::mCharIndex[i*2+k];
                pairs[i].set(paneTag("CP1")+k,common->mCharIconTex[id-1]);
                label[id]=menuImage(a,SceneMenu::mCharName[i*2+k]);
            }
        }
        if(retailSelect.valid&&preview)retailSelect.crewBind(a,h,pairs,characters,plus,anchors,preview);
        if(deferCrew&&!retailSelect.crewReady())legacyCrew();
        if(!retailSelect.crewReady())if(auto data=clip(a,h,"select_character_cc.bpk")){
            pairColors=static_cast<J2DAnmColor*>(J2DAnmLoaderDataBase::load(data));
            if(pairColors)pairColors->searchUpdateMaterialID(&pairs[0].screen);
        }
        for(int i=0;i<8;i++)badge[i]=menuImage(a,SceneMenu::mCharCCName[i]);
        for(int i=0;i<4;i++){
            char name[32];
            snprintf(name,sizeof name,"entry_engine%d.bti",i+1);
            power[i]=menuImage(a,name);
            snprintf(name,sizeof name,"power_mozi.%d.bti",i+1);
            powerName[i]=menuImage(a,name);
        }
    }
    ~DriverCount() override{} // SequenceApp owns shared background / heading
    void init() override{
        // PAL 80157C1C..80157C50, including a return from a fully faded course/ghost screen.
        if(!returnCourse){auto display=System::getDisplay();
            if(display&&display->getFader())display->getFader()->startFadeIn(15);
            if(preview)preview->init();j3dSys.reinitGX();
        }
        ddRetailMenuSequence(DDMusicMain);
        // Solo178. Includes Change Character from the race pause menu.
        pickingRule=false;if(!arenaReturn263&&!resumeCrewFromCourse&&!returnCourse){ddWantAuto=0;arenaSelected=false;ddResetVS178();ddSoloVS163=false;}
        restore291=false;
        returningTitleLCD=false;engineSlide=0;zCount248=zMode248=0;ttNameStep=0;grid=Grid{};cursor=who=option=0;
        if(!returnCourse&&arenaReturn263){
            int dest=arenaReturn263;arenaReturn263=0;resumeCrewFromCourse=false;
            arenaSelected=true;ddSoloVS163=false;nativeCrewRoster=false;
            grid.mode=gRaceInfo.getRaceMode();grid.level=gRaceInfo.getRaceLevel();
            if(dest==4&&retailSelect.crewReady()){
                retailSelect.reset(12,0,0);retailSelect.at<u8>(0x2108)=0;
                drivingSelect=true;stage=Front;return;
            }
            resumeBattleRules263=dest==6;go(Mode);return;
        }
        if(!returnCourse&&resumeCrewFromCourse){
            resumeCrewFromCourse=false;
            if(retailSelect.crewReady()){
                grid.mode=gRaceInfo.getRaceMode();grid.level=gRaceInfo.getRaceLevel();
                grid.cup=gSequenceInfo.mMapInfo.cup;grid.course=gSequenceInfo.mMapInfo.course;cacheRetailTeams();
                retailSelect.crewReturn(3);
                // PAL restores multiplayer choice 3 from RaceInfo after a race.
                // The solo selector uses choice 0 plus arenaSelected for all
                // three rules. Its back/confirm targets must remain 6 and 3.
                if(arenaSelected){
                    retailSelect.at<int>(0x2100)=0;
                    retailSelect.at<u8>(0x2108)=0;
                }
                drivingSelect=true;stage=Kart;return;
            }
            if(gRaceInfo.getKartInfo(0)->getKartID()!=cKartIDNone){
                grid.mode=gRaceInfo.getRaceMode();grid.level=gRaceInfo.getRaceLevel();
                grid.cup=gSequenceInfo.mMapInfo.cup;grid.course=gSequenceInfo.mMapInfo.course;cacheRetailTeams();picked=3;stage=Rear;go(Kart);
                for(int i=0;i<cKartIDMax;i++)if(SceneMenu::mKartIndex[i]==grid.team[0].kart)cursor=i;
                return;
            }
        }
        nativeCrewRoster=false;
        if(!returnCourse&&gSequenceInfo._28&&gRaceInfo.getRaceMode()==TIME_ATTACK){
            // Retail SceneMenu::init (80157C60) consumes this return marker
            // before jumping directly to character selection, not player count.
            gSequenceInfo._28=0;grid.mode=TIME_ATTACK;grid.level=LVL_150CC;
            if(retailSelect.crewReady()){
                retailSelect.crewReturn(12);gSequenceInfo._28=0;drivingSelect=true;stage=Front;return;
            }
            grid.cup=gSequenceInfo.mMapInfo.cup;grid.course=gSequenceInfo.mMapInfo.course;
            auto previous=gRaceInfo.getKartInfo(0)->getDriverCharID(0);
            for(int i=0;i<20;i++)if(ECharID(SceneMenu::mCharIndex[i])==previous)cursor=i;
            stage=Mode;go(Front);chooseDriver(0);return;
        }
        if(!returnCourse&&resumeTimeTrialMode){resumeTimeTrialMode=false;grid.mode=TIME_ATTACK;option=1;go(Mode);return;}
        if(!returnCourse&&resumeTimeTrialCrew){
            resumeTimeTrialCrew=false;grid.mode=TIME_ATTACK;grid.level=LVL_150CC;
            if(retailSelect.crewReady()){
                retailSelect.reset(12,2,0);drivingSelect=true;stage=Front;return;
            }
            stage=Mode;go(Front);chooseDriver(0);return;
        }
        if(returnCourse&&gRaceInfo.getRaceMode()==TIME_ATTACK){
            grid.mode=TIME_ATTACK;grid.level=LVL_150CC;grid.cup=gSequenceInfo.mMapInfo.cup;
            grid.course=gSequenceInfo.mMapInfo.course;
            if(unsigned(grid.cup)>=4)grid.cup=0;if(unsigned(grid.course)>=4)grid.course=0;
            auto crew=gRaceInfo.getKartInfo(0);grid.team[0].kart=crew->getKartID();
            for(int i=0;i<2;i++)grid.team[0].driver[i]=crew->getDriverCharID(i);
            picked=3;stage=Kart;go(Cup);return;
        }
        restore291=!returnCourse&&lastSolo291>=0;
        if(skipPlayerCount){grid.players=1;go(Mode);}else go(Count);
    }
    void draw() override{
        mOrtho->setPort();
        if(background)background->draw(mOrtho);
        if(drivingSelect&&retailSelect.crewReady()&&retailSelect.at<int>(0x20e0)>=12&&retailSelect.at<int>(0x20e0)<=14){
            drawPairs();
            ddGroupUI=5;characters.screen.draw(0,previewShiftLCD(),mOrtho);ddGroupUI=0;retailSelect.stock.draw(0,0,mOrtho);
            if(heading)heading->draw(mOrtho);drawPreview();menuParticles(true);
            if(retailSelect.at<int>(0x20e0)==13)plus.screen.draw(0,previewShiftLCD(),mOrtho);
            return;
        }
        if(drivingSelect){
            int st=retailSelect.at<int>(0x20e0);
            if(st>=0&&st<=2)drawPlayerCountLCD();
            else if(arenaSelected&&battleRules&&(pickingRule||(st==7&&engineSlide))){
                const bool sliding=engineSlide<9;
                if(sliding)drawSoloModes163();
                float t=engineSlide/9.f;
                float offset=610.f*(1.f-t*t*(3.f-2.f*t));
                if(st==8){
                    if(auto bar=mode.screen.search(paneTag("M4bar4"))){
                        offset+=10.f;
                        for(auto p=bar;p&&p!=&mode.screen;p=p->getParentPane())offset+=p->getTranslateX();
                    }
                }
                // The old four labels leave first. Their replacement symbols and
                // names retain the PAL slide. Do not translate the Z head.
                int ink=battleRules->age>7?battleRules->age-7:0;
                if(!pickingRule&&ink>engineSlide*2)ink=engineSlide*2;
                battleRules->draw(mOrtho,background,offset,sliding,st==8?-1:ink);
            }
            else if(st>=6&&st<=8){drawSoloModes163();}else drawLowerBackground();
            retailSelect.stock.draw(0,0,mOrtho);
            if(heading)heading->draw(mOrtho);menuParticles(true);return;
        }
        bool crewSolo=grid.players==1&&(stage==Front||stage==Rear||stage==Kart);
        if(!crewSolo&&heading)heading->draw(mOrtho);
        if(stage==Count){drawPlayerCountLCD();return;}
        if(stage==Mode||stage==Engine){
            drawLowerBackground();{DDZScope248 z((int)timer);mode.screen.draw(0,0,mOrtho);}
            if(ttName&&ttNameStep)ttName->draw(mOrtho);
            return;
        }
        if(stage>=Cup){
            if(!prepared){drawLowerBackground();return;}
            ddGroupUI=11;under.screen.draw(0,-64,mOrtho);ddGroupUI=0;if(!ddSetLCD(1))return;if(background)background->draw(mOrtho);
            // PAL 80168ddc and 80169250. Draw the selected cup last.
            int n=cupCount();
            for(int i=0;i<=n;i++){
                int j=i==n?grid.cup:i;
                if(i<n&&j==grid.cup)continue;
                if(i==n)row223.draw(cupCursor.screen,mOrtho,j,n,cupXShift,1.f-cupMix,true);
                row223.draw(cup[j].screen,mOrtho,j,n,cupXShift,1.f-cupMix,false);
            }
            ddSetLCD(0);return;
        }
        drawPairs();
        ddGroupUI=5;characters.screen.draw(0,previewShiftLCD(),mOrtho);ddGroupUI=0;
        if(!crewSolo&&who==0&&stage==Kart)plus.screen.draw(0,previewShiftLCD(),mOrtho);
        if(crewSolo&&retailSelect.valid)retailSelect.stock.draw(0,0,mOrtho);
        if(crewSolo&&heading)heading->draw(mOrtho);
        drawPreview();
        if(crewSolo){menuParticles(true);
            if(!crewIntroTicks&&exitCharacter<0)plus.screen.draw(0,previewShiftLCD(),mOrtho);}

    }
    void calc() override{
        if(returningTitleLCD&&(!drivingSelect||retailSelect.at<int>(0x20e0)==15)){
            completeTitleLCD();return;
        }
        int y=direction(),x=horizontal(),step=x?x:y;
        bool accept=confirm(),back=gGamePad1P.testTrigger(JUTGamePad::B);
        if(drivingSelect){
            if(retailSelect.at<int>(0x20e0)==7&&retailSelect.at<int>(0x2100)==2&&!retailSelect.edit&&confirm()){
                drivingSelect=false;beginTimeTrial();return;
            }
            int prior=retailSelect.at<int>(0x20e0);
            if(restore291&&prior==6)restoreMenu291();
            bool crewPhase=retailSelect.crewReady()&&prior>=12&&prior<=14;
            // Battle uses the rule panel in the mode sub-selection slot.
            // Suppress engine input and retain the native crew hand-off.
            bool browsing=pickingRule&&prior==7&&!accept&&!back&&(x||y)&&battleRules->age>=10;
            int st=browsing?prior:crewPhase?retailSelect.crewTick():retailSelect.tick();
            if(resumeBattleRules263&&st==7){
                resumeBattleRules263=false;retailSelect.at<u8>(0x2108)=1;retailSelect.at<int>(0x210c)=1;
            }
            bool showRules=arenaSelected&&((st==7&&retailSelect.at<u8>(0x2108))||
                            (st==8&&retailSelect.at<int>(0x20e8)==12));
            if(showRules){
                if(!battleRules)battleRules=new(heap,4)BattleRules(mArchive,heap);
                if(!pickingRule){
                    battleRules->enter();
                    if(heading)heading->drop(MenuTitleLine::mcBattleSelect);
                }
                battleRules->step(browsing?y:0);
            }else if(pickingRule&&st==7&&heading)heading->drop(MenuTitleLine::mcSelectMode);
            pickingRule=showRules;
            if(skipPlayerCount&&prior==7&&st==8&&retailSelect.at<int>(0x20e8)==0)
                beginTitleLCD();
            if(skipPlayerCount&&prior>=6&&prior<=8&&st<=2){
                retailSelect.at<int>(0x20f0)=0;
                retailSelect.at<int>(0x20e0)=st=15;
                if(!returningTitleLCD)beginTitleLCD();
            }
            // PAL 8015899c. State 15 requests the next scene on its own tick.
            if(st==15&&crewPhase&&retailSelect.at<int>(0x20f0)==3)cacheRetailTeams();
            if(prior==15){
                const int next=retailSelect.at<int>(0x20f0);
                auto dest=next==3?SCENE_COURSE:next==0?SCENE_TITLE:SCENE_GHOST_LOAD_SAVE;
                if(SequenceApp::ptr()->ready(dest))SequenceApp::ptr()->setNextScene(dest);
            }
            // PAL 801589a0..80159970. Do not defer the first 3D update to
            // the next tick or animate hidden teams on the way out.
            if(background)background->calc();if(heading)heading->calc();
            retailSelect.animate();
            if(st==6||(st==7&&engineSlide&&retailSelect.at<int>(0x2100)==2&&!retailSelect.at<u8>(0x2108)))ttReturn264=28;
            else if(st!=7||retailSelect.at<int>(0x2100)!=2)ttReturn264=0;
            else if(ttReturn264)--ttReturn264;
            if(st<6||st>8)engineSlide=0;
            else if((arenaSelected&&pickingRule)||retailSelect.at<u8>(0x2108)){
                if(engineSlide<9)++engineSlide;
            }else if(engineSlide>0)--engineSlide;
            if(st==0||st==1)ddAdvanceZ248(zCount248);
            else zCount248=st==2?20:0;
            if(st==6||st==7){
                if(!arenaSelected||!engineSlide)ddAdvanceZ248(zMode248);
                else zMode248=0;
            }else zMode248=st==8?20:0;
            if(retailSelect.crewReady()){
                retailSelect.crewAnimate();
                if(st>=12&&st<=14)retailSelect.at<CharacterSelect3D*>(0x2014)->calc();
            }
            if(auto edit=retailSelect.edit){
                const bool ribbon=engineSlide&&retailSelect.at<int>(0x2100)==2;
                if(ribbon&&edit->mAction==0&&engineSlide==1){
                    auto drum=edit->mDrums[edit->mDrumIdx];
                    drum->selectIn();drum->_4c=10;drum->_24=2;
                }
                const bool editing=ribbon&&edit->mAction==2;
                edit->calc();
                // The name helper reports cancellation one tick before
                // State::tick clears the panel flag. Match GP on that B press.
                if(editing&&edit->mAction==4&&retailSelect.at<u8>(0x2108))--engineSlide;
                // B on letter one and A on letter three start selectOut.
                // Keep the arrow pair open through the last visible sample.
                // Do not change edit state, accept/cancel timing or text.
                if(ribbon&&(edit->mAction==4||edit->mAction==3)){
                    auto drum=edit->mDrums[edit->mDrumIdx];
                    if(drum->_24==3){drum->_4c=10;drum->_24=2;}
                }
            }
            menuParticles(false);
            ++retailSelect.at<int>(0x20ec);
            grid.players=1+retailSelect.at<int>(0x20f4);option=retailSelect.at<int>(0x2100)==2;
            grid.mode=option?TIME_ATTACK:GRAND_PRIX;
            grid.level=option?LVL_150CC:SceneMenu::mLevelID[retailSelect.at<int>(0x2104)&3];
            if(st>=0&&st<=2){arenaSelected=false;ddSoloVS163=false;stage=Count;return;}
            if(st>=6&&st<=8){stage=Mode;return;}
            if(retailSelect.crewReady()&&st>=12&&st<=14){
                int pick=retailSelect.at<int>(0x2144);stage=pick!=0?Kart:retailSelect.at<int>(0x2138)>=0?Rear:Front;return;
            }
            if(st==15)return;
            if(st==3){drivingSelect=false;legacyCrew();mode.legacy(mArchive,heap,"selectmode");option=0;go(Mode);return;}
            if(st==12){who=cursor=0;stage=Mode;go(Front);chooseDriver(0);return;}
            return;
        }
        if(stage==Count)ddAdvanceZ248(zCount248);
        bool pickLock=pendingPick>=0;
        bool crewIntro=crewIntroTicks&&grid.players==1&&(stage==Front||stage==Rear||stage==Kart);
        if(crewIntro){--crewIntroTicks;accept=false;back=false;x=y=step=0;}
        if(pickLock){accept=false;back=false;x=y=step=0;}
        if(stage!=Loading && !ttNameStep && !chooseComplete && !((stage==Cup||stage==Track)&&(soloGP()||soloTT()))){
            if(back)menuCue(0x20004);
            else if(accept)menuCue(0x20002);
            else if(step)menuCue(0x20000);
        }
        if(background)background->calc();
        if(heading)heading->calc();
        ++timer;
        switch(stage){
        case Count:
            grid.players=1+(grid.players-1+4+y)%4;
            for(int i=1;i<=4;i++)count.show(0x456372737230ULL+i,i==grid.players);
            count.advance(timer<20?timer:20);
            if(back)SequenceApp::ptr()->setNextScene(SCENE_TITLE);
            else if(accept){option=0;go(Mode);}
            break;
        case Mode:case Engine:{
            if(ttNameStep){timeTrialName(gGamePad1P.testTrigger(JUTGamePad::A),back);break;}
            bool single=grid.players==1;
            int options=grid.players==2?3:2;
            if(stage==Mode)option=(option+options+y)%options;
            mode.show(0x4e5f4d6f646531ULL,single||grid.players>2);
            mode.show(0x4e5f4d6f646532ULL,grid.players==2);
            mode.show(0x4e5f4d6f64653131ULL,single);
            mode.show(0x4e5f4d6f64653132ULL,grid.players>2);
            for(int i=0;i<5;i++)mode.show(0x4d346372737231ULL+i,i==option+(options==2?3:0));
            // Power selectors are siblings of the mode groups in selectmode.blo.
            bool engine=stage==Engine;
            mode.show(paneTag("N_Pw_gp1"),engine&&single);
            mode.show(paneTag("N_Pw_gp2"),engine&&!single&&grid.mode==GRAND_PRIX);
            mode.show(paneTag("N_Pw_vs"),engine&&grid.mode==VERSUS_RACE);
            mode.show(paneTag("MNgpP11"),!engine);
            mode.show(paneTag("NRemove"),false);
            mode.show(paneTag("MtaName"),false);
            mode.advance(engine||timer>=19?19:timer);
            if(stage==Engine){
                int n=gSystemRecord.isGameUnlocked(SystemRecord::Mirror)?4:3;
                grid.level=ERaceLevel((int(grid.level)+n+step)%n);
                if(back)go(Mode);
                else if(accept){who=cursor=0;go(Front);chooseDriver(0);}
            }else if(back){if(skipPlayerCount)beginTitleLCD();else go(Count);}
            else if(accept){
                if(!option&&grid.players<=2){grid.mode=GRAND_PRIX;go(Engine);}
                else if(single)beginTimeTrial();
                else if(option==int(grid.players==2)){grid.mode=VERSUS_RACE;go(Engine);}
            }
            break;}
        case Front:case Rear:
            characters.advance(stage==Front&&timer<20?timer:20);
            if(pickLock)break;
            if(x||y){
                int col=(cursor/2)%5,row=2*(cursor/10)+(cursor&1);
                for(int j=0;j<5;j++){
                    col=(col+x+5)%5;row=(row+(x?0:y)+4)%4;
                    int other=10*(row/2)+2*col+(row&1);
                    auto id=ECharID(SceneMenu::mCharIndex[other]);
                    if(Grid::available(id)&&!grid.used(id,2*who+int(stage==Rear))){cursor=other;break;}
                }
            }
            if(back){
                if(stage==Rear){picked&=~1u;go(Front);}
                else if(who){--who;cursor=0;go(Kart);chooseKart(0);break;}
                else{go(grid.mode==TIME_ATTACK?Mode:Engine);break;}
                chooseDriver(0);
            }else if(accept){
                auto &t=grid.team[who];
                t.driver[stage==Rear]=ECharID(SceneMenu::mCharIndex[cursor]);
                // 80161A6C/80161ADC starts this seat at 19; calc advances
                // before drawing and caps the confirmation pulse at 27.
                seatFrame[cursor]=19;picked|=1u<<(stage==Rear);
                menuCue(0x2000e + voiceIndex(t.driver[stage==Rear]));
                if(grid.players==1){
                    pendingPick=cursor;pendingRear=stage==Rear;lastStage=-1;
                }else if(stage==Front){go(Rear);chooseDriver(1);}
                else{
                    cursor=0;
                    for(int j=0;j<21;j++)if(SceneMenu::mKartIndex[j]==KartInfo::getDefaultKartID(t.driver[0]))cursor=j;
                    go(Kart);chooseKart(0);
                    SequenceApp::ptr()->ready(SCENE_COURSE);
                }
            }
            break;
        case Kart:
            characters.advance(chooseComplete&&exitCharacter>=4&&exitCharacter<24?
                23-exitCharacter:20);
            if(grid.players!=1)plus.advance(20);
            if(chooseComplete){
                if(exitCharacter<0){
                    if(preview->isNext(0))exitCharacter=0;
                }else if(++exitCharacter>=25){
                    grid.course=0;go(Cup);chooseComplete=false;
                }else if(exitCharacter>=5){
                    for(int i=0;i<20;i++){
                        auto &p=pairs[i/2];auto pane=seatPane[i];
                        if(p.motion&&pane){p.motion->setFrame(24-exitCharacter);pane->animationTransform(static_cast<J2DAnmTransform*>(p.motion));}
                    }
                }
                break;
            }
            if(step)chooseKart(step);
            if(back){picked&=~2u;go(Rear);cursor=0;chooseDriver(0);}
            else if(accept){
                menuCue(0x20048 + voiceIndex(grid.team[who].driver[0]));
                if(who+1<grid.players){++who;cursor=0;go(Front);chooseDriver(0);}
                else if(preview&&grid.players==1){chooseComplete=true;exitCharacter=-1;}
                else{grid.course=0;go(Cup);}
            }
            break;
        case Cup:case Track:{
            if(!SequenceApp::ptr()->ready(SCENE_COURSE))break;
            if((soloGP()||soloTT())&&!returnCourse){
#if DD_NATIVE_CREW_ROSTER
                if(!nativeCrewRoster)grid.publish();
#else
                grid.publish();
#endif
                courseHandoff=grid;
                SequenceApp::ptr()->setNextScene(SCENE_COURSE);break;
            }
            prepareCourses();
            if(!prepared)break;
            if(soloGP()||soloTT()){
                soloCup(gGamePad1P.testTrigger(JUTGamePad::A)||(ddEdges&4),back,x,y);
                break;
            }
            int n=cupCount();
            if(stage==Cup)grid.cup=(grid.cup+n+step)%n;
            else grid.course=(grid.course+4+step)%4;
            if(back)go(stage==Cup?Kart:Cup);
            else if(accept){
                if(stage==Cup&&grid.mode!=GRAND_PRIX)go(Track);
                else begin();
            }
            break;}
        case Loading:
            if((soloGP()||soloTT())&&cupStep==ExitRace&&cupFrame<15){
                soloCup(false,false,0);
                if(cupFrame<15)break;
            }
            if(defer192){
                if(course39::ddConfirmPending192())break;
                defer192=false;begin();break;
            }
            if((SYSTEM_IsFadingOut())&&ResMgr::isFinishLoadingArc(ResMgr::mcArcCourse)
               &&ResMgr::mspaLoader[ResMgr::mcArcCourse]&&SequenceApp::ptr()->checkFinishAllLoading()){
                if(soloTT()&&!(gSystemRecord.mOptions&8)){
                    gSequenceInfo.setGhostFlag(1);
                    if(SequenceApp::ptr()->ready(SCENE_GHOST_LOAD_SAVE))
                        SequenceApp::ptr()->setNextScene(SCENE_GHOST_LOAD_SAVE);
                }else{
                    if(soloGP()){gSequenceInfo.setRandomSeed();grid.chooseRivals();}
                    AppMgr::deleteCurrentApp();RaceApp::call();
                }
            }
            break;
        }
        if(stage==Front||stage==Rear||stage==Kart){
            if(!chooseComplete)stepSeatClips();
            if(pendingPick>=0&&seatFrame[pendingPick]>=26){
                pendingPick=-1;
                if(!pendingRear){go(Rear);chooseDriver(1);}
                else{
                    auto &t=grid.team[who];
                    cursor=0;
                    for(int j=0;j<21;j++)if(SceneMenu::mKartIndex[j]==KartInfo::getDefaultKartID(t.driver[0]))cursor=j;
                    go(Kart);chooseKart(0);SequenceApp::ptr()->ready(SCENE_COURSE);
                }
            }
            bindDrivers();updateNames();updatePreview();
            if(grid.players==1)menuParticles(false);
        }
        if((stage==Cup||stage==Track)&&prepared){
            row223.tick(grid.cup);
            // PAL course_init (80169A6C) advances +600 to zero in 15 ticks.
            // Start on the first actual course-screen tick, not while the
            // scene archive is still loading.
            if((!(soloGP()||soloTT())||!cupExiting())&&cupAge<=15){
                cupXShift=600.f-(600.f*cupAge)/15.f;
                if((soloGP()||soloTT())&&cupAge<=15&&cupStep==Browse)cupPose();
                if(cupAge<16)++cupAge;
            }
            bindCourses();
        }
        if((stage==Mode||stage==Engine)&&boundLevel!=int(grid.level)){
            boundLevel=int(grid.level);
            mode.set(paneTag("Mpow4"),power[boundLevel]);
            mode.set(paneTag("Mpow1m1"),powerName[boundLevel]);
            mode.set(paneTag("Mpow1"),power[boundLevel]);
            mode.set(paneTag("Mpow1m"),powerName[boundLevel]);
        }
    }
    CupRow223 row223;
};

// The retail SCENE_GP_NEXT dispatcher is a black transition, not a course
// selector or a replacement race. Keep all current teams and pads intact.
// PAL SceneMap::map 80135E5C, nextRace 8013609C, nextAward 8013619C.
class GPNext final: public Scene {
    enum Step { Dispatch, SceneWait, LegWait, AwardWait, EndingWait, TrueEndingWait, Done };
    Step step=Dispatch;
    SceneType next=SCENE_TITLE;
    static bool readyToLaunch(){
        return ResMgr::isFinishLoadingArc(ResMgr::mcArcCourse)
            && ResMgr::mspaLoader[ResMgr::mcArcCourse]
            && SequenceApp::ptr()->checkFinishAllLoading();
    }
    void dispatch(){
        auto &seq=gSequenceInfo;
        if(seq._364==1 || seq._364==2){
            if(seq._364==1&&seq._360)gSystemFile._6024=1;
            if(seq._364==1 && (seq._35e||seq._35f)){
                step=seq._35e?EndingWait:TrueEndingWait;
                ResMgr::loadCourseData(ENDING,ResMgr::mcOrder_2);return;
            }
            next=seq._35d?SCENE_SECRET:SCENE_TITLE;
            seq._364=0;step=SceneWait;return;
        }
        if(seq._364!=0)return;
        if(seq.isEndGP()){
            step=AwardWait;
            ResMgr::loadCourseData(AWARD,ResMgr::mcOrder_2);return;
        }
        int cup=seq.mMapInfo.cup,leg=seq.mMapInfo.course;
        if(cup==ALL_CUP_TOUR && unsigned(leg)<16){
            int id=seq._3cc[leg];cup=id/4;leg=id%4;
        }
        if(unsigned(cup)>=4||unsigned(leg)>=4)return;
        step=LegWait;
        ResMgr::loadCourseData(SceneCourseSelect::mCourseData[cup*4+leg].courseID,
            gRaceInfo.getStatusNumber()<2?ResMgr::mcOrder_2:ResMgr::mcOrder_1);
    }
    void startNextLeg(){
        auto &seq=gSequenceInfo;
        for(int i=0;i<gRaceInfo.getKartNumber();i++){
            gRaceInfo.setStartPosIdx(i,seq.mStartNo[i]);
            gRaceInfo.mPointTable[i]=seq.mRankPoint[i];
        }
        if(gRaceInfo.getRaceMode()==GRAND_PRIX)gRaceInfo.mGpStageNo=seq.mMapInfo.course;
        gRaceInfo.setItemSlotType(gSystemRecord.mItemSlotType);
        gRaceInfo.mVsLapNum=gSystemRecord.mVsLapNum;
        gRaceInfo.setGpCup(SceneCourseSelect::mRaceGpCup[seq.mMapInfo.cup]);
        AppMgr::deleteCurrentApp();RaceApp::call();step=Done;
    }
    void startAward(){
        ECharID faces[8][2];
        EKartID karts[8];
        for(int i=0;i<8;i++){
            auto info=gRaceInfo.getKartInfo(i);
            faces[i][0]=info->getDriverCharID(0);faces[i][1]=info->getDriverCharID(1);
            karts[i]=info->getKartID();
        }
        auto &seq=gSequenceInfo;
        unsigned seen=0;
        for(int i=0;i<8;i++){
            unsigned ix=seq._2d8[i];if(ix>=8||(seen&(1u<<ix)))return;seen|=1u<<ix;
        }
        if(unsigned(seq.mMapInfo.cup)>=5)return;
        int rank=seq.getPlayerRankGP();
        auto cup=SceneCourseSelect::mRaceGpCup[seq.mMapInfo.cup];
        auto level=gRaceInfo.getRaceLevel();
        seq.setSecretFlag();
        if(cup==SPECIAL_CUP||cup==ALL_CUP_TOUR){
            if(rank==0&&gSystemRecord.isGameUnlocked(SystemRecord::SpecialEnding))seq._35f=1;
            else if(unsigned(rank)<3)seq._35e=1;
        }
        AppMgr::deleteCurrentApp();
        gRaceInfo.setRace(AWARD_DEMO,3,0,1,1);
        gRaceInfo.mDemoNextPhase=PHASE_11;seq._364=1;gRaceInfo.setGpCup(cup);
        gRaceInfo.setRaceLevel(level);
        if(unsigned(rank)<3)gRaceInfo.setAwardKartNo(rank);
        for(int i=0;i<3;i++){
            int k=seq._2d8[i];
            gRaceInfo.setKart(i,i?karts[k]:PARADE_KART,faces[k][0],nullptr,faces[k][1],nullptr);
        }
        AwardApp::call();step=Done;
    }
public:
    GPNext(JKRArchive *arc,JKRHeap *heap):Scene(arc,heap){}
    void init() override {step=Dispatch;next=SCENE_TITLE;}
    void draw() override {} // The PAL method is just blr.
    void calc() override {
        switch(step){
        case Dispatch:dispatch();break;
        case SceneWait:
            if(SequenceApp::ptr()->ready(next)){
                SequenceApp::ptr()->setNextScene(next);step=Done;
            }
            break;
        case LegWait:if(readyToLaunch())startNextLeg();break;
        case AwardWait:if(readyToLaunch())startAward();break;
        case EndingWait:case TrueEndingWait:
            if(readyToLaunch()){
                bool alternate=step==TrueEndingWait;
                AppMgr::deleteCurrentApp();
                gRaceInfo.settingForStaffRoll(alternate);gRaceInfo.mDemoNextPhase=PHASE_11;
                gSequenceInfo._364=2;RaceApp::call();step=Done;
            }break;
        case Done:break;
        }
    }
};

// Single-player title options. Retail flag encoding is not the displayed index.
// PAL 8012F0F4 (decode), 80130068 (controls), 80130A64 (exit),
// 80130C20 (encode / original card command #3), 80130DE4 (discard).
// Options185
class NativeOptions final: public Scene {
    enum State { Opening, Edit, Saving, Leaving, Done, AwaitTitle };
    unsigned warm257=0;
    State state=Opening;
    unsigned draft=0;
    bool ioError=false;
    int lowerPose[6]{},perfPose=20;
    const ResTIMG *toggle[2]{};
    J2DPane *pin[6]{},*volumePart[4]{};
    // Use the individual MarioFont glyphs already resident in Race2D.
    // Cache a single IA4 strip per label, shared by both displays.
    static const ResTIMG *word164(int i){
        struct alignas(32) Tile {ResTIMG head;u8 image[256*32];};
        static_assert(sizeof(Tile)==8224);
        static Tile cache[34]; // DD_SHADOW271
        auto &dst=cache[i];
        if(dst.head.mTotalImageCount)return &dst.head;
        static const char *const text[]={"MODERN CONTROLS","ALL SPECIAL ITEMS","ALL KARTS","DYNAMIC SHADOWS","SKIP PLAYER COUNT","PERFORMANCE","REAR VIEW","WINDOWED","FULLSCREEN","CLASSIC","DYNAMIC RES.","LITE","ALL COURSES","NORMAL","SIMPLE","SD ERROR","SAVE AND RETURN","CPUS","ULTRA","PRO","HARD","RESTORE DEFAULTS","DEFAULT","CUSTOM","MID","EASY","SAVE CUSTOM","SAVED","EMPTY","LOADED","DRAW DISTANCE","FULL","OPTIMIZED","EXTENDED"};
        auto common=Kart2DCommon::ptr();
        if(!common)return nullptr;
        auto tile=[](int x,int y,int w){return (y/4)*(4*w)+(x/8)*32+8*(y&3)+(x&7);};
        struct Glyph {const u8* pixels;int left,width,x;};
        Glyph glyphs[18];
        int n=0,length=0;
        const ResTIMG *base=nullptr;
        for(const char *s=text[i];*s;++s){
            if(*s==' '){length+=13;continue;}
            const auto *t=common->getAsciiTexture(*s);
            if(!t||t->mTextureFormat!=2||t->getWidth()!=32||t->getHeight()!=32||
               unsigned(t->mImageDataOffset)!=32||n==18)return nullptr;
            base=t;
            const auto *p=reinterpret_cast<const u8*>(t+1);
            int l=32,r=-1;
            for(int y=0;y<32;y++)for(int x=0;x<32;x++)
                if(p[tile(x,y,32)]>>4){if(x<l)l=x;if(x>r)r=x;}
            if(l>r)return nullptr;
            glyphs[n++]={p,l,r-l+1,length};
            length+=r-l+1-3; // only overlap the outer border
        }
        if(!n)return nullptr;
        length+=3;
        for(int k=0;k<n;k++){
            const auto &g=glyphs[k];
            int begin=2+(g.x*252+length/2)/length;
            int end=2+((g.x+g.width)*252+length/2)/length;
            const int count=end-begin;
            for(int y=2;y<30;y++){
                int sy=((y-2)*32+16)/28;
                int shade=15-(y<16?16-y:y-16)/3;
                for(int x=0;x<count;x++){
                    // Average alpha-weighted IA4 samples across the output
                    // column so a thin letter stroke survives downscaling.
                    int alpha=0,ink=0;
                    for(int a=x*g.width,b=a+g.width;a<b;){
                        int u=a/count,stop=(u+1)*count;
                        if(stop>b)stop=b;
                        u8 c=g.pixels[tile(g.left+u,sy,32)];
                        int weight=(c>>4)*(stop-a);
                        alpha+=weight;ink+=weight*(c&15);a=stop;
                    }
                    int opacity=(alpha+g.width/2)/g.width;
                    if(!opacity)continue;
                    int tone=(ink*shade+alpha*7)/(alpha*15);
                    u8 &out=dst.image[tile(begin+x,y,256)];
                    if(opacity>int(out>>4)||(opacity==int(out>>4)&&tone>int(out&15)))
                        out=u8((opacity<<4)|tone);
                }
            }
        }
        dst.head=*base;dst.head.mSizeX=256;dst.head.mTotalImageCount=1;
        return &dst.head;
    }
    // The same material-backed panes are reused only after the top target flush.
    void tint184(J2DPane* p,bool on){
        if(!ddHaveValueBW||!p||p->getTypeID()!=J2DPaneType_Picture)return;
        auto &c=ddValueBW[on?0:1];
        static_cast<J2DPicture*>(p)->setBlackWhite(c[0],c[1]);
    }
    void original184(){
        for(int i=0;i<6;i++){
            tint184(rows[i],row==i);
            panel.show(SceneOption::mTag_cursor[i],row==i);
        }
        panel.show(SceneOption::mTag_cursor[6],false);
        if(rows[6])rows[6]->hide();
        panel.screen.draw(0,0,mOrtho);
    }
    void drawList(bool perf=false){
        // Reuse physical row 5 for upper performance and lower CPUs.
        // Each has its own logical cursor, clock and press history.
        const int base=perf?1:7;
        route185(base);
        if(panel.motion)panel.motion->setFrame(page185());
        panel.screen.animation();
        panepose(all,page185());
        panepose(rows[6],pose[6]);
        if(!perf&&row==13)panepose(panel.screen.search(SceneOption::mTag_cursor[6]),panel.tick%90);
        for(int i=0;i<6;i++){
            int pose224=perf?perfPose:lowerPose[i];
            panepose(rows[i],pose224);panepose(sub[i],pose224);
            panel.show(SceneOption::mTag_cursor[i],row==base+i);
            if(row==base+i)panepose(pin[i],panel.tick%90);
        }
        if(rows[6]&&!perf)rows[6]->show();
        tint184(rows[6],row==13);
        panel.show(SceneOption::mTag_cursor[6],!perf&&row==13);
        struct Move {J2DPane *p;float x,y;bool visible;};
        Move savedPanes[32];int used=0;
        auto place=[&](J2DPane *p,int dy,bool show){
            if(!p)return;
            savedPanes[used++]={p,p->getTranslateX(),p->getTranslateY(),p->isVisible()};
            if(!show)p->hide();
            else if(dy)p->addOffsetY(dy);
        };
        constexpr int center[]={101,148,216,263,310,358};
        bool visible[6]={};
        const ResTIMG *prior[6]={};
        float previousScale[6]={};
        JUtility::TColor oldBlack167[6],oldWhite167[6];
        auto extraY=[](int i){return 64+57*i;};
        for(int i=0;i<6;i++){
            if(perf&&i!=5)continue;
            // DD_POLISH241. Extend row 4 to 5 spacing, moving label, value and arrows together.
            int dy=(perf?406:extraY(i))-center[i];
            if(rows[i]&&rows[i]->getTypeID()==J2DPaneType_Picture){
                auto pic=static_cast<J2DPicture*>(rows[i]);
                if(auto img=word164(perf?5:i==5?17:i==4?6:i==3?4:i)){
                    if(auto tex=pic->getTexture(0))if(tex->getTexInfo()){
                        prior[i]=pic->changeTexture(img,0);
                        if(prior[i]){
                            const float width[]={246,256,165,256,151,95};
                            previousScale[i]=pic->getScaleX();
                            if(ddHaveValueBW){
                                oldBlack167[i]=pic->getBlack();oldWhite167[i]=pic->getWhite();
                                auto &c=ddValueBW[row==i+base?0:1];
                                pic->setBlackWhite(c[0],c[1]);
                            }
                            const float pulse=previousScale[i]>.9f?(previousScale[i]-.9f):0.f;
                            const float size=(perf?211.f:width[i])*(1.f+(pulse<.30f?pulse:.30f)*.285f);
                            pic->updateScale(size/pic->getWidth(),pic->getScaleY());
                        }
                    }
                }
            }
            place(rows[i],dy,prior[i]!=nullptr);
            // Same left pivot as VS Laps. Its V starts two authoring
            // pixels further in than the P on the generated page.
            if(perf&&prior[i])rows[i]->setOffset(rows[i]->getTranslateX()+2.f,rows[i]->getTranslateY());
            place(sub[i],dy,perf||i!=5);
            place(pin[i],dy,row==base+i);
            visible[i]=perf||i!=5;
            if(i!=1)place(ddValues[i?i-1:0],0,false);
            if(i==5)place(ddValues[5],0,false);
        }
        // The volume controls are not shared with the bottom ON/OFF row.
        for(int i=0;i<4;i++)place(volumePart[i],0,false);
        for(int i=6;i<9;i++)place(ddValues[i],0,false);
        pageOffset185=all?all->getTranslateX():0.f;ddGroupUI=perf?13:12;panel.screen.draw(0,0,mOrtho);ddGroupUI=0;
        for(int i=0;i<6;i++)if(prior[i]){
            auto pic=static_cast<J2DPicture*>(rows[i]);
            pic->changeTexture(prior[i],0);
            pic->updateScale(previousScale[i],pic->getScaleY());
            if(ddHaveValueBW)pic->setBlackWhite(oldBlack167[i],oldWhite167[i]);
        }
        while(used){
            auto &s=savedPanes[--used];
            if(s.p->getTranslateY()!=s.y)s.p->setOffset(s.x,s.y);
            if(s.visible)s.p->show();else s.p->hide();
        }
        
        if(!perf)art245(arr245,543+pageOffset185,extraY(5),25,25,row==12?4:3,true);
        if(perf){art245(arr245,543+pageOffset185,406,25,25,row==6?4:3,true);return;}
        using Color=JUtility::TColor;
        const Color gold(255,226,76,255),cyan(129,228,255,255),ink(0,20,44,235);
        // The regular options use the material-backed SbRm_M pane. Reuse its
        // real UVs, TEV and CSel palette rather than a plain standalone picture.
        // Draw through the same drawSelf overload as J2DPane::draw. The hidden
        // pane still has a current global transform after screen.draw.
        bool drewLite243=false;
        auto *pic164=ddValues[1]?ddValues[1]:ddValues[2];
        if(pic164 && (visible[0]||visible[1]||visible[2]||visible[3]||visible[4]||visible[5])){
            mOrtho->setPort();
            GXSetCurrentMtx(GX_PNMTX0);GXSetCullMode(GX_CULL_NONE);
            auto black=pic164->getBlack(),white=pic164->getWhite();
            auto oldAlpha=pic164->mColorAlpha;pic164->mColorAlpha=pic164->getAlpha();
            // Use the visible row's live BCK parent instead of
            // translating the rumble value with row 2's scale on every line.
            auto track=pic164->mTransform;
            float oldFrame=track?track->getFrame():0;
            Mtx saved167;PSMTXCopy(*pic164->getGlobalMtx(),saved167);
            auto valueTex=[&](int i){return perf&&(draft&768)?word164(10):!perf&&i==4?word164(7+((draft>>6)&3)):toggle[(draft>>(i==3?4:i))&1];};
            for(int i=0;i<6;i++)if(visible[i]&&valueTex(i)){
                auto before=pic164->changeTexture(valueTex(i),0);
                auto &c=ddValueBW[row==i+base?0:1];
                if(ddHaveValueBW)pic164->setBlackWhite(c[0],c[1]);
                Mtx shift;PSMTXIdentity(shift);
                if(track){
                    track->setFrame(ddPressFrame[i+base][2]);
                    pic164->updateTransform(track);
                }
                if(sub[i])PSMTXConcat(*sub[i]->getGlobalMtx(),*pic164->getMtx(),*pic164->getGlobalMtx());
                if(!perf&&i==4){
                    auto &m=*pic164->getGlobalMtx();
                    const float scale=(draft&128)?1.00f:(draft&64)?1.20f:1.13f;
                    m[0][3]+=(1.f-scale)*(pic164->lcdLeft184()+.5f*pic164->getWidth())*m[0][0];
                    m[0][0]*=scale;
                }
                pic164->drawSelf(0.f,0.f,&shift);
                // DD_LITE243. Reuse SbBGMw0 (the original volume hint)
                // with its 28-unit line spacing. Borrow its material only
                // during this draw, even if the volume is not at default.
                if(perf&&i==5&&(draft&512)&&sub[i]&&ddValues[6]){
                    auto *hint=ddValues[6];
                    auto tex=hint->getTexture(0);
                    auto lite=word164(11);
                    if(lite&&tex&&tex->getTexInfo()&&hint->getWidth()>0.f){
                        auto priorHint=hint->changeTexture(lite,0);
                        auto oldB=hint->getBlack(),oldW=hint->getWhite();
                        auto oldA=hint->mColorAlpha;
                        auto &g=*hint->getGlobalMtx();
                        Mtx save;PSMTXCopy(g,save);
                        const auto &main=*pic164->getGlobalMtx();
                        const auto &parent=*sub[i]->getGlobalMtx();
                        const float x=main[0][3]+main[0][0]*(pic164->lcdLeft184()+.5f*pic164->getWidth());
                        const float y=parent[1][3]+28.f;
                        // SbBGMw0 is 157x28 for 11 letters. Compress the
                        // four-letter word to the same approximate advance.
                        float scale=parent[1][1];
                        if(scale>.85f)scale=.85f;
                        PSMTXIdentity(g);
                        g[0][0]=scale*(57.f/hint->getWidth());
                        g[1][1]=scale;
                        g[0][3]=x-g[0][0]*(hint->lcdLeft184()+.5f*hint->getWidth());
                        g[1][3]=y-g[1][1]*(hint->mBounds.i.y+.5f*hint->getHeight());
                        hint->mColorAlpha=pic164->mColorAlpha;
                        if(ddHaveValueBW)hint->setBlackWhite(c[0],c[1]);
                        hint->drawSelf(0.f,0.f,&shift);
                        drewLite243=true;
                        if(ddHaveValueBW)hint->setBlackWhite(oldB,oldW);
                        hint->mColorAlpha=oldA;
                        PSMTXCopy(save,g);
                        if(priorHint)hint->changeTexture(priorHint,0);
                    }
                }
                if(before)pic164->changeTexture(before,0);
            }
            if(track){track->setFrame(oldFrame);pic164->updateTransform(track);}
            PSMTXCopy(saved167,*pic164->getGlobalMtx());
            pic164->mColorAlpha=oldAlpha;
            if(ddHaveValueBW)pic164->setBlackWhite(black,white);
        }
        auto f=FontMgr::mspDebugFont;
        if(!f||!f->isValid())return;
        mOrtho->setPort();
        Mtx id;PSMTXIdentity(id);GXLoadPosMtxImm(id,GX_PNMTX0);GXSetCurrentMtx(GX_PNMTX0);
        f->setGX();
        auto label=[&](int x,int y,int size,const char *text,bool on){
            f->setCharColor(ink);f->drawString_scale(x+2,y+2,size,size+5,text,false);
            f->setCharColor(on?gold:cyan);f->drawString_scale(x,y,size,size+5,text,false);
        };
        static const char*const names[]={"MODERN CONTROLS","ALL SPECIAL ITEMS","ALL KARTS","SKIP PLAYER COUNT","REAR VIEW","CPUS","PERFORMANCE","WINDOWED","FULLSCREEN","CLASSIC"};
        for(int i=0;i<6;i++)if(visible[i]||(!perf&&i==5)){
            bool sel=row==base+i;
            int y=(perf?406:extraY(i))+8;
            if(!prior[i])label(62+int(pageOffset185),y,15,names[perf?6:i],sel);
            if(!perf&&i==5)continue;
            int v=(draft>>(i==3?4:i))&1;
            if(perf&&(draft&768)){
                if(!pic164||!word164(10))label(382+int(pageOffset185),y,13,"DYNAMIC RES.",sel);
                if((draft&512)&&!drewLite243)label(432+int(pageOffset185),y+25,10,"LITE",sel);
            }
            else if(!perf&&i==4){int word=7+int((draft>>6)&3);if(!pic164||!word164(word))label(380+int(pageOffset185),y,15,names[word],sel);}
            else if(!pic164||!toggle[v])label(429+int(pageOffset185),y,16,v?"ON":"OFF",sel);
        }
        if(ioError&&!perf)label(373,422,12,"SD error. Retry OK",true);
    }
    // The subpage owns its edit buffer. B commits resolution, shadows and
    // course choices, leaving any other outer-page edits uncommitted.
    bool cpuPage246=false;
    unsigned colors246=0;
    int cursor246=0;
    const ResTIMG *digits246[7]{};
    // Illustrate the retail seeds in four buckets, leaving Ultra off. Zero never overrides AI.
    static unsigned palette246(){
        unsigned colors=0;
        for(unsigned i=0;i<7;i++)colors|=ddCPUDefault246(i+1)<<(3*i);
        return colors;
    }
    void editCPU246(){
        if(gGamePad1P.testTrigger(JUTGamePad::B|JUTGamePad::START)){
            if(colors246!=ddCPU246&&!ddWrite246(extra163(),ddTracks245,colors246)){
                ioError=true;menuCue(0x20004);return;
            }
            ddCPU246=colors246;cpuPage246=false;slide245=-9;ioError=false;menuCue(0x20002);return;
        }
        int x=horizontal(),y=direction();
        bool a=gGamePad1P.testTrigger(JUTGamePad::A);
        if(x){
            cursor246=(cursor246+x+8)%8;pulse245=0;menuCue(0x20000);
        }else if(cursor246==7){
            if(a){
                colors246=0;pulse245=9;ioError=false;menuCue(0x20002);
            }else if(y){cursor246=y>0?0:6;menuCue(0x20000);}
        }else if(y||a){
            unsigned bits=colors246?colors246:palette246();
            int shift=3*cursor246;
            unsigned c=((bits>>shift)&7);
            c=1+(c+(y<0?3:0))%5;
            colors246=(bits&~(7u<<shift))|(c<<shift);
            pulse245=9;ioError=false;menuCue(0x2000c);
        }
    }
    // Share the stock spinning gear. The caller selects its LCD.
    void gear246(float x,float y){
        if(!pin[5])return;
        panepose(pin[5],panel.tick%90);
        pin[5]->show();ddCursorX245=x;ddCursorY245=y;
        ddGroupUI=15;panel.screen.draw(0,0,mOrtho);ddGroupUI=0;pin[5]->hide();
        mOrtho->setPort();
    }
    void drawCPU246(){
        mOrtho->setPort();back.screen.draw(0,0,mOrtho);
        ddNarrow246=true;ddTitle245=word164(17);
        if(title)title->drawTitleLine(mOrtho);
        ddTitle245=nullptr;ddNarrow246=false;
        float dx=slide245&&all?all->getTranslateX():0.f;
        mOrtho->setPort();
        unsigned bits=colors246?colors246:palette246();
        for(int i=0;i<7;i++){
            float x=58.f+74*i+(i>=3?48.f:0.f)+dx;
            float size=cursor246==i?76.f+pulse245*.45f:61.f;
            art245(digits246[i],x,196,size,size,5+((bits>>(3*i))&7));
            if(cursor246==i){
                float dist=65+4*__builtin_sinf(float(panel.tick)*.14f);
                art245(arr245,x,196-dist,29,29,4,false,true);
                art245(arr245,x,196+dist,29,29,4,true,true);
            }
        }
        art245(word164(18),71+dx,377,105,35,6);
        art245(word164(19),193+dx,377,78,35,7);
        art245(word164(20),305+dx,377,89,35,8);
        art245(word164(24),420+dx,377,73,35,9);
        art245(word164(25),535+dx,377,89,35,10);
        if(!ddSetLCD(1))return;
        ddGroupUI=7;back.screen.draw(0,0,mOrtho);ddGroupUI=0;
        mOrtho->setPort();
        bool reset=cursor246==7;
        art245(word164(colors246?23:22),304+dx,105,148,36,2);
        art245(word164(21),304+dx,309,reset?350+pulse245:318,reset?46:41,reset);
        if(reset)gear246(103+dx,309);
        art245(key245,156+dx,414,33,33,5);
        art245(word164(ioError?15:16),326+dx,414,ioError?194:278,31,ioError?1:2);
        ddSetLCD(0);
    }
    bool detail245=false;
    int pick245=0,top245=0,slide245=0,pulse245=0;
    unsigned tracks245=0;
    float shown246=0,from246=0;
    int step246=0,duration246=0;
    void startScroll246(){
        from246=shown246;
        float gap=__builtin_fabsf(top245-shown246);
        step246=0;
        duration246=gap>2.f?15:7;
    }
    void scroll246(){
        if(step246>=duration246)return;
        float t=float(++step246)/duration246;
        shown246=from246+(top245-from246)*(t*t*(3.f-2.f*t));
        if(step246==duration246)shown246=top245;
    }
    J2DPicture *brush245=nullptr;
    const ResTIMG *names245[16]{}, *key245=nullptr,*arr245=nullptr,*plus245=nullptr;
    // Published together with the scene archive by SequenceApp::loadTask.
    // Only retain pointers during the lifetime of this SequenceApp heap.
    struct Prepared260 { JKRHeap *heap; const ResTIMG *names[16],*key; };
    static Prepared260 &prepared260(){static Prepared260 value{};return value;}
public:
    static void release260(){prepared260()={};}
    static void prepare260(JKRHeap *h){
        auto &p=prepared260();
        if(!h||p.heap==h)return;
        names257(h,p.names);
        p.key=static_cast<const ResTIMG*>(ddFile245(16,h));
        ddReadCustom260();
        for(int i=0;i<34;i++)word164(i);
        p.heap=h;
    }
private:
    void assets245(JKRHeap*h){
        brush245=new(h,0) J2DPicture(toggle[0]);
        arr245=menuImage(archive,"coomontriangle00.bti");
        char num[]="mariofont_number_1.bti";
        for(int i=0;i<7;++i){num[17]='1'+i;digits246[i]=menuImage(archive,num);}
        plus245=menuImage(archive,"mariofont_number_plus.bti");
        prepare260(h);
        const auto &p=prepared260();
        for(int i=0;i<16;++i)names245[i]=p.names[i];
        key245=p.key;
    }
    int notice260=0,ttl260=0;
    enum { Custom260=21, Save260=22, Distance268=23 };
    void edit245(){
        if(ttl260>0)--ttl260;
        int y=direction(),x=horizontal();
        bool a=gGamePad1P.testTrigger(JUTGamePad::A);
        if(gGamePad1P.testTrigger(JUTGamePad::B|JUTGamePad::START)){
            unsigned mask=(extra163()&~4904u)|(draft&4904u);
            if((mask!=extra163()||tracks245!=ddTracks245)&&!ddOptions163Write(mask,tracks245)){
                ioError=true;menuCue(0x20004);return;
            }
            ddTracks245=tracks245;apply163(mask);
            detail245=false;slide245=-9;ioError=false;menuCue(0x20002);return;
        }
        if(y&&!a){
            const int previous=top245;
            ttl260=0;
            if(pick245==Save260)pick245=y>0?0:19;
            else if(pick245==Custom260)pick245=y>0?4:3;
            else if(pick245==0&&y<0)pick245=Save260;
            else if(pick245==19&&y>0)pick245=Save260;
            else if((pick245==3&&y>0)||(pick245==4&&y<0))pick245=Custom260;
            else if(pick245==Distance268)pick245=y>0?1:20;
            else if(pick245==20)pick245=y>0?Distance268:0;
            else if(pick245==0&&y>0)pick245=20;
            else if(pick245==1&&y<0)pick245=Distance268;
            else pick245=(pick245+y+20)%20;
            if(pick245==Save260)top245=11;
            else if(pick245==Custom260)top245=0;
            else if(pick245>=4&&pick245<20){
                int n=pick245-4;
                if(n<top245)top245=n;
                if(n>=top245+6)top245=n-5;
            }else if(!pick245&&y>0)top245=0;
            if(top245!=previous)startScroll246();
            pulse245=0;menuCue(0x20000);
        }else if(a||x){
            // Snapshot is changed only by A on the explicit last list row.
            // It is independent of the live draft, B/START and CPU settings.
            if(pick245==Custom260||pick245==Save260){
                if(!a)return;
                const bool save=pick245==Save260;
                if(save){
                    ioError=!ddSaveCustom260(tracks245);
                    if(ioError){ttl260=0;menuCue(0x20004);return;}
                    notice260=27;
                }else{
                    if(ddCustom260==~0u){notice260=28;ttl260=75;menuCue(0x20004);return;}
                    tracks245=ddCustom260;notice260=29;
                }
                ioError=false;ttl260=75;pulse245=9;menuCue(0x20002);return;
            }
            if(pick245==Distance268)draft^=32u;
            else if(pick245==20){
                unsigned mode=(draft&4096u)?2u:unsigned(!!(draft&8u));
                mode=(mode+(x<0?2u:1u))%3u;
                draft=(draft&~4104u)|(mode==2?4104u:mode?8u:0u);
            }
            else if(!pick245){
                int v=(draft&512)?1:(draft&256)?2:0;
                v=(v+(x<0?2:1))%3;
                draft=(draft&~768u)|(v==1?512u:v==2?256u:0u);
            }else if(pick245<4){
                if(!a)return;
                tracks245=0x55555555u*(pick245-1);
            }else{
                int shift=2*(pick245-4);
                unsigned n=(((tracks245>>shift)&3)+(x<0?2:1))%3;
                tracks245=(tracks245&~(3u<<shift))|(n<<shift);
            }
            pulse245=9;ioError=false;menuCue(pick245>0&&pick245<4?0x20002:0x2000c);
        }
    }
    void art245(const ResTIMG*tex,float cx,float y,float w,float h,int style,bool flip=false,bool rotate=false){
        if(!tex||!brush245)return;
        using C=JUtility::TColor;
        C b(0,0,0,0),v(255,255,255,255);
        if(style<=1&&ddHaveValueBW){b=ddValueBW[1-style][0];v=ddValueBW[1-style][1];}
        else if(style==2){b=ddTitleBlack245;v=ddTitleWhite245;}
        else if(style==3||style==4){b=C(0,12,42,0);v=style==3?C(161,255,66,255):C(255,248,102,255);}
        else if(style==6){
            // Smooth six-sector hue sweep shared by Ultra digits and legend.
            int t=unsigned(panel.tick)%180,part=t/30,c=64+(t%30)*6;
            int high=244,low=64,fall=high+low-c;
            switch(part){
            case 0:v=C(high,c,low,255);break;
            case 1:v=C(fall,high,low,255);break;
            case 2:v=C(low,high,c,255);break;
            case 3:v=C(low,fall,high,255);break;
            case 4:v=C(c,low,high,255);break;
            default:v=C(high,low,fall,255);break;
            }
        }else if(style>=7){v=style==7?C(255,64,52,255):style==8?C(255,165,24,255):
                            style==9?C(65,166,255,255):C(95,242,86,255);}
        // Share the working Options value material. The standalone
        // picture's extra BW stage can lose alpha on this render path.
        auto *pane=ddValues[1]?ddValues[1]:ddValues[2];
        if(style==5||!pane||pane->getWidth()<=0||pane->getHeight()<=0){
            brush245->changeTexture(tex,0);brush245->setBlackWhite(b,v);
            brush245->draw(cx-w*.5f,y-h*.5f,w,h,flip,false,rotate);
            return;
        }
        auto *prev=pane->changeTexture(tex,0);
        if(!prev)return;
        auto oldB=pane->getBlack(),oldW=pane->getWhite();
        auto oldAlpha=pane->mColorAlpha;
        pane->setBlackWhite(b,v);pane->mColorAlpha=255;
        Mtx keep,identity;
        auto &g=*pane->getGlobalMtx();
        PSMTXCopy(g,keep);PSMTXIdentity(identity);PSMTXIdentity(g);
        float ox=pane->lcdLeft184()+pane->getWidth()*.5f;
        float oy=pane->mBounds.i.y+pane->getHeight()*.5f;
        float dir=flip?-1.f:1.f;
        if(rotate){
            g[0][0]=g[1][1]=0.f;
            g[0][1]=-w/pane->getHeight();
            g[1][0]=dir*h/pane->getWidth();
        }else{
            g[0][0]=dir*w/pane->getWidth();
            g[1][1]=h/pane->getHeight();
        }
        g[0][3]=cx-ox*g[0][0]-oy*g[0][1];
        g[1][3]=y-ox*g[1][0]-oy*g[1][1];
        GXSetCurrentMtx(GX_PNMTX0);GXSetCullMode(GX_CULL_NONE);
        pane->drawSelf(0.f,0.f,&identity);
        PSMTXCopy(keep,g);
        pane->mColorAlpha=oldAlpha;pane->setBlackWhite(oldB,oldW);
        pane->changeTexture(prev,0);
    }
    void arrows245(float x,float y,float d,bool focus){
        const float size=focus?28:22;
        if(focus)d+=2.f+3.f*__builtin_sinf(float(panel.tick)*.14f);
        art245(arr245,x-d,y,size,size,focus?4:3);
        art245(arr245,x+d,y,size,size,focus?4:3,true);
    }
    void choice245(int k,float x,float y,float w,float h,bool sel){
        if(sel){w*=1.1f;h*=1.12f;}
        art245(word164(k?14:13),x-(k==2?.11f*w:0.f),y,w,h,sel);
        if(k==2)art245(plus245,x+.49f*w,y,h*.85f,h*.85f,sel);
    }
    // Same BCK press as SbRm_M. Sample its value track without mutating
    // the parent page's playback clock or the shared material pane.
    float valueScale272()const{
        if(pulse245<=1 || pulse245>9)return 1.f;
        auto p=ddValues[1];
        auto t=static_cast<J2DAnmTransform*>(ddPressBck[2][2]);
        if(!p||!t||p->mAnimPaneIndex==0xffff)return 1.f;
        float prev=t->getFrame();
        t->setFrame(41-pulse245);
        J3DTransformInfo pose272;
        t->getTransform(p->mAnimPaneIndex,&pose272);
        t->setFrame(prev);
        return pose272.mScale.x;
    }
    void page245(){
        mOrtho->setPort();back.screen.draw(0,0,mOrtho);
        ddTitle245=word164(5);
        if(title)title->drawTitleLine(mOrtho);
        ddTitle245=nullptr;
        float dx=slide245&&all?all->getTranslateX():0.f;
        if(pick245<4||pick245==20||pick245==Distance268||pick245==Custom260)
            gear246(((pick245>0&&pick245<4)||pick245==Custom260?192.f:35.f)+dx,
                    pick245==20?141.f:pick245==Distance268?190.f:pick245==Custom260?409.f:pick245?286.f+41*(pick245-1):92.f);
        mOrtho->setPort();
        bool focus=!pick245;
        art245(word164(10),170+dx,92,focus?231:209,focus?39:35,focus);
        const float kick272=(pick245==0||pick245==20||pick245==Distance268)?valueScale272():1.f;
        auto value272=[&](const ResTIMG *tex,float y,float width,float height){
            const float scale=focus?kick272:1.f;
            const float pad=width*.5f*(scale-1.f);
            arrows245(456+dx,y,87.f+pad,focus);
            art245(tex,456+dx,y,width*scale,height*scale,focus);
        };
        value272(draft&512?word164(11):toggle[!!(draft&256)],92,
            (draft&512?70.f:97.f)*(focus?1.14f:1.f),focus?40:33);
        focus=pick245==20;
        art245(word164(3),185+dx,141,focus?260:237,focus?39:35,focus);
        if(draft&4096u)value272(word164(33),141,focus?131:119,focus?37:33);
        else value272(toggle[!!(draft&8)],141,focus?110:97,focus?40:33);
        focus=pick245==Distance268;
        art245(word164(30),177+dx,190,246.f*(focus?1.f:.91f),focus?39:35,focus);
        const bool opt=draft&32u;
        value272(word164(opt?32:31),190,(opt?121.f:69.f)*(focus?1.10f:1.f),focus?37:33);
        art245(word164(12),304+dx,241,180,33,2);
        for(int i=0;i<3;i++){
            bool on=pick245==i+1;float k=on?pulse245*.01f:0;
            choice245(i,304+dx,286+41*i,112*(1+k),32*(1+k),on);
        }
        bool custom=pick245==Custom260;
        art245(word164(custom&&ttl260?notice260:23),304+dx,409,custom?136+pulse245:122,custom?36:32,custom);
        if(!ddSetLCD(1))return;
        ddGroupUI=7;back.screen.draw(0,0,mOrtho);ddGroupUI=0;
        mOrtho->setPort();
        static constexpr unsigned short widths[16]={239,227,192,286,281,241,240,289,247,262,249,224,285,295,266,255};
        // Clip just the moving list. Keep the footer and scroll track fixed.
        const bool moving=step246<duration246;
        u32 sx,sy,sw,sh;
        if(moving){
            GXGetScissor(&sx,&sy,&sw,&sh);
            GXSetScissor(0,35,608,342);
        }
        int first=int(shown246);
        for(int i=first;i<17&&i<first+7;i++){
            float y=64.f+57.f*(i-shown246);
            if(y<14.f||y>398.f)continue;
            if(i==16){
                const bool on=pick245==Save260;
                const bool done=on&&ttl260&&notice260==27;
                art245(word164(done?27:26),293+dx,y,(done?130:237)*(on?1.1f:1.f),on?36:32,on);
                continue;
            }
            bool on=pick245==i+4;
            float w=widths[i]*(on?1.085f:1.f);if(w>302)w=302;
            art245(names245[i],46+dx+w*.5f,y,w,on?34:30,on);
            arrows245(465+dx,y,83,on);
            choice245((tracks245>>(2*i))&3,465+dx,y,94,30+(on?pulse245*.45f:0.f),on);
        }
        using C=JUtility::TColor;
        if(moving)GXSetScissor(sx,sy,sw,sh);
        // J2DFillBox expects the untextured J2D vertex layout and PASSCLR.
        // drawSelf leaves the Options label material and UV input active.
        mOrtho->setPort();
        float x=574+dx,thumb=35+(221.f/11.f)*shown246;
        J2DFillBox(x,35,11,342,C(0,23,19,205));
        J2DFillBox(x-2,thumb,15,121,C(122,73,8,255));
        J2DFillBox(x,thumb+2,11,117,C(255,199,41,255));
        J2DFillBox(x+1,thumb+4,3,113,C(255,251,151,255));
        for(int i=-1;i<=1;i++)J2DFillBox(x,thumb+60+i*6,11,2,C(156,93,6,255));
        mOrtho->setPort();
        art245(key245,156+dx,414,33,33,5);
        art245(word164(ioError?15:16),326+dx,414,ioError?194:278,31,ioError?1:2);
        ddSetLCD(0);
    }
    int value[6]{},saved[6]{},row=0,age=0,pose[7]{};
    Panel panel,back;
    SceneTitleLine *title=nullptr;
    JKRArchive *archive;
    J2DAnmBase *bar=nullptr;
    // PAL 8012eea0..8012ef7c: material black/white colors come from the
    // layout's CSel1 and CSel2 pictures, not constants or the text texture.
    J2DPicture *ddValues[9]{};
    JUtility::TColor ddValueBW[2][2];
    int ddColorRow=-1;
    bool ddHaveValueBW=false;
    void ddValuePalette(){
        if(!ddHaveValueBW)return;
        ddColorRow=row;
        // Owner order: sound, rumble, ghost, item, laps number/default, three volume panes.
        static constexpr unsigned char owners[9]={0,2,3,4,5,5,1,1,1};
        for(unsigned i=0;i<9;++i)if(auto p=ddValues[i]){
            auto &c=ddValueBW[owners[i]==row?0:1];p->setBlackWhite(c[0],c[1]);
        }
    }
    // PAL SceneOption::calcMatAnmCursor 8012fce0. Selection changes displayed
    // frames; the row's phase counters are retained while the row is inactive.
    J2DAnmBase *ddArrowReg[6][2]{},*ddArrowTex[6]{};
    unsigned char ddRegClock[13][2]{},ddTexClock[13]{};
    // PAL 8012f420. These BCK clocks are separate from the color/tex-scroll clocks.
    // Pane-owned decoded views let ordinary J2D traversal perform the existing updates.
    J2DAnmBase *ddBob[6]{},*ddPressBck[6][3]{};
    J2DAnmBase *ddVolumeKnob=nullptr;
    unsigned char ddBobFrame[13]{},ddPressFrame[13][3]{};
    void ddArrowPress(int i,int side){ddRegClock[i][side]=2;ddPressFrame[i][side]=ddPressFrame[i][2]=31;}
    void ddArrowTick(){
        // Original 8012fa2c: volume controls the knob at a fractional BCK frame;
        // the separately bound bar BTK intentionally uses an integer frame.
        if(ddVolumeKnob)ddVolumeKnob->setFrame(100.f+float(value[1]*99)/20.f);
        // Advance the selected logical row once. Screen switching only
        // selects the clock bank, and must never advance the simulation.
        for(int i=0;i<13;++i){
            bool sel=i==row;
            unsigned f=sel?ddBobFrame[i]+1:40;
            ddBobFrame[i]=(f<40||f>70)?40:f;
            for(auto &p:ddPressFrame[i])p=sel&&p>30&&p<39?p+1:30;
            if(sel){
                unsigned t=ddTexClock[i]+1;ddTexClock[i]=t>=120?0:t;
                for(auto &b:ddRegClock[i])b=(b>1&&b<19)?b+1:1;
            }
        }
    }
    // One shared panel. Restore all four channels before evaluating its
    // transform tree and material animations on each physical display.
    __attribute__((noinline)) void route185(int base){
        for(int i=0;i<6;i++){
            const int k=i+base;bool sel=k==row;
            if(ddBob[i])ddBob[i]->setFrame(sel?ddBobFrame[k]:40);
            for(int j=0;j<3;j++)if(ddPressBck[i][j])ddPressBck[i][j]->setFrame(sel?ddPressFrame[k][j]:30);
            if(ddArrowTex[i])ddArrowTex[i]->setFrame(sel?ddTexClock[k]:0);
            for(int j=0;j<2;j++)if(ddArrowReg[i][j])ddArrowReg[i][j]->setFrame(sel?ddRegClock[k][j]:0);
        }
    }
    J2DPane *rows[7]{},*sub[6]{},*all=nullptr;
    static int clamp(int x,int hi){return x<0?0:x>hi?hi:x;}
    void panepose(J2DPane *p,int frame){
        if(!p||!panel.motion)return;
        panel.motion->setFrame(frame);
        p->animationTransform(static_cast<J2DAnmTransform*>(panel.motion));
    }
    void read(){
        auto &r=gSystemRecord;int sound=r.mOptions&3;
        const int items[]={0,3,1,2};
        value[0]=sound==0?1:sound==1?0:2;
        value[1]=clamp(r.mVolume+10,20);value[2]=!(r.mOptions&4);value[3]=!(r.mOptions&8);
        value[4]=items[r.mItemSlotType<4?r.mItemSlotType:0];value[5]=clamp(r.mVsLapNum,9);
        for(int i=0;i<6;i++)saved[i]=value[i];
    }
    bool changed()const{for(int i=0;i<6;i++)if(value[i]!=saved[i])return true;return false;}
    void previewSound(int sound,int vol){
        if(auto a=GetGameAudioMain()){a->setOutputMode(sound);a->setMasterVolume(s8(vol-10));}
    }
    void store(){
        auto &r=gSystemRecord;
        static const int sound[]={1,0,2},items[]={0,2,3,1};
        r.mOptions=(r.mOptions&~15)|sound[value[0]]|(!value[2]?4:0)|(!value[3]?8:0);
        r.mVolume=s8(value[1]-10);r.mItemSlotType=items[value[4]];r.mVsLapNum=value[5];
        OSSetSoundMode(value[0]?1:0);
    }
    void labels(){
        auto common=Kart2DCommon::ptr();
        auto image=[&](int i,const char *s){panel.set(SceneOption::mTag_submenumoji[i],menuImage(archive,s));};
        image(0,SceneOption::mBtiName_sound[value[0]]);
        image(2,SceneOption::mBtiName_onOff[value[2]]);image(3,SceneOption::mBtiName_onOff[value[3]]);
        image(4,SceneOption::mBtiName_itemSlot[value[4]]);
        panel.show(paneTag("SbLp_M1"),!value[5]);
        if(common){
            panel.set(SceneOption::mTag_submenumoji[5],value[5]?common->getNumberTexture(Kart2DCommon::NumberTextureID(value[5])):nullptr);
            int n=value[1]-10;
            panel.show(SceneOption::mTag_submenu_bgms[0],!n);
            panel.set(SceneOption::mTag_submenu_bgms[1],n?common->getNumberTexture(Kart2DCommon::NumberTextureID(n<0?-n:n)):nullptr);
            panel.set(SceneOption::mTag_submenu_bgms[2],n?common->getAsciiTexture(n<0?'-':'+'):nullptr);
        }
    }
    int page185()const{
        // Match the full Options panel's exit and entry BCK tracks. All
        // added controls sample NOpAll even when the retail panel is hidden.
        if(slide245<0)return 89+slide245;
        if(slide245>0)return 9-slide245;
        if(state==Opening)return clamp(age-6,9);
        if(state==Leaving||state==Done)return 80+clamp(age,9);
        return 9;
    }
    void position(){
        // calcAnm: root 0..9; selected/unselected label and value 20..25;
        // cursors have their own repeating 90-frame BCK.
        ddArrowTick();route185(0);panel.advance(page185());ddValuePalette();panepose(all,page185());
        for(int i=0;i<7;i++){
            if(i<6)lowerPose[i]=20+clamp(lowerPose[i]-20+(row==i+7?1:-1),5);
            else perfPose=20+clamp(perfPose-20+(row==6?1:-1),5);
            bool active184=(i<6?row==i:row==13);
            int n=pose[i]+(active184?1:-1);pose[i]=n<20?20:n>25?25:n;
            panepose(rows[i],pose[i]);if(i<6)panepose(sub[i],pose[i]);
            panel.show(SceneOption::mTag_cursor[i],active184);
            if(active184)panepose(panel.screen.search(SceneOption::mTag_cursor[i]),panel.tick%90);
        }
        if(bar){bar->setFrame(value[1]*99/20);
            if(auto p=panel.screen.search(SceneOption::mTag_volume[0]))
                if(auto m=static_cast<J2DPicture*>(p)->getMaterial())m->animation();
        }
        back.advance(0);
        if(title){
            title->calcMatAnmTitleLine();
            const int step=slide245<0||state==Leaving||state==Done?-1:1;
            title->calcAnmTitleLine(step);
            if(slide245)title->calcAnmTitleLine(step);
        }
    }
    void leave(){
        auto seq=SequenceApp::ptr();
        if(seq&&(!seq->ready(SCENE_TITLE)||!seq->createScene(SCENE_TITLE))){
            state=AwaitTitle;return;
        }
        state=Leaving;age=0;
        if(auto f=SYSTEM_GetFader())f->setColor(JUtility::TColor(0,0,0,255));
        SYSTEM_StartFadeOut(15);
    }
public:
    NativeOptions(JKRArchive *a,JKRHeap *h):Scene(a,h),archive(a){
        title=new(h,4) SceneTitleLine(a,h,const_cast<char*>("option_title_line"));
        panel.open(a,h,"option");
        back.open(a,h,"OptionBack",true,0x1040000);
        all=panel.screen.search(paneTag("NOpAll"));
        for(int i=0;i<2;i++)toggle[i]=menuImage(a,SceneOption::mBtiName_onOff[i]);
        assets245(h);
        for(int i=0;i<6;i++)pin[i]=panel.screen.search(SceneOption::mTag_cursor[i]);
        const char *tags[]={"NSbBGM1","BGMBar1","BGMBar2","BGMKnob"};
        for(int i=0;i<4;i++)volumePart[i]=panel.screen.search(paneTag(tags[i]));
        for(int i=0;i<7;i++){
            rows[i]=panel.screen.search(SceneOption::mTag_menu[i]);
            if(i<6)sub[i]=panel.screen.search(SceneOption::mTag_submenu[i]);
        }
        bar=bindClip(panel.screen,panel.screen.search(SceneOption::mTag_volume[0]),clip(a,h,"option.btk"));
        auto pic=[&](u64 tag)->J2DPicture*{auto p=panel.screen.search(tag);return p&&p->getTypeID()==J2DPaneType_Picture?static_cast<J2DPicture*>(p):nullptr;};
        auto active=pic(SceneOption::mTag_color[0]),inactive=pic(SceneOption::mTag_color[1]);
        if(active&&inactive){ddValueBW[0][0]=active->getBlack();ddValueBW[0][1]=active->getWhite();ddValueBW[1][0]=inactive->getBlack();ddValueBW[1][1]=inactive->getWhite();ddHaveValueBW=true;}
        static constexpr int val[5]={0,2,3,4,5};
        for(int i=0;i<5;++i)ddValues[i]=pic(SceneOption::mTag_submenumoji[val[i]]);
        ddValues[5]=pic(paneTag("SbLp_M1"));
        for(int i=0;i<3;++i)ddValues[6+i]=pic(SceneOption::mTag_submenu_bgms[i]);
        auto bck=clip(a,h,"option.bck");
        auto motionAt=[&](J2DAnmBase *&o,J2DPane *p){if(p){if(o)p->setAnimation(o);else o=bindClip(panel.screen,p,bck);}};
        motionAt(ddVolumeKnob,panel.screen.search(SceneOption::mTag_knob[0]));
        for(int i=0;i<6;++i){
            motionAt(ddBob[i],panel.screen.search(SceneOption::mTag_cursorl1[i]));
            motionAt(ddBob[i],panel.screen.search(SceneOption::mTag_cursorr1[i]));
            motionAt(ddPressBck[i][0],panel.screen.search(SceneOption::mTag_cursorl2[i]));
            motionAt(ddPressBck[i][1],panel.screen.search(SceneOption::mTag_cursorr2[i]));
            if(i!=1)motionAt(ddPressBck[i][2],panel.screen.search(SceneOption::mTag_submenumoji[i]));
            if(i==5)motionAt(ddPressBck[i][2],ddValues[5]);
        }
        // Re-use immutable decoded tracks, allocating only private playback state.
        void *rg=clip(a,h,"option.brk"),*tx=clip(a,h,"option.btk");
        for(int i=0;i<6;++i)for(int j=0;j<2;++j){
            auto rp=panel.screen.search(j?SceneOption::mTag_cursorr3[i]:SceneOption::mTag_cursorl3[i]);
            auto tp=panel.screen.search(j?SceneOption::mTag_cursorr4[i]:SceneOption::mTag_cursorl4[i]);
            ddArrowReg[i][j]=bindClip(panel.screen,rp,rg);
            if(tp){if(ddArrowTex[i])tp->setAnimation(ddArrowTex[i]);else ddArrowTex[i]=bindClip(panel.screen,tp,tx);}
        }
    }
    void init() override{
        cpuPage246=detail245=false;slide245=pick245=top245=pulse245=0;ddRetailMenuSequence(DDMusicOptions);load163();draft=extra163();ioError=false;perfPose=20;for(auto &f:lowerPose)f=20;
        ddColorRow=-1;for(int i=0;i<13;++i){ddBobFrame[i]=40;for(auto &p:ddPressFrame[i])p=30;ddTexClock[i]=0;ddRegClock[i][0]=ddRegClock[i][1]=0;}
        read();if(title)title->init_titleline(8);state=Opening;row=0;age=0;for(auto &p:pose)p=20;
        for(auto tag:SceneOption::mTag_secret)panel.show(tag,false);
        labels();
        warm257=SYSTEM_GetFader()&&SYSTEM_IsFadingOut()?1:0;
        if(warm257)position();else SYSTEM_StartFadeIn(15);
    }
    bool moving257()const{
        return state!=Edit||slide245||(detail245&&step246<duration246);
    }
    void draw() override{
        // Flags identify the destination. Keep the outgoing contents until
        // the entire list and title have exited, including the bottom LCD.
        bool exiting=slide245<0;
        if(exiting?(!detail245&&!cpuPage246&&row==12):cpuPage246){drawCPU246();return;}
        if(exiting?(!detail245&&!cpuPage246&&row==6):detail245){page245();return;}
        mOrtho->setPort();back.screen.draw(0,0,mOrtho);original184();drawList(true);
        if(ddSetLCD(1)){
            ddGroupUI=7;back.screen.draw(0,0,mOrtho);ddGroupUI=0;drawList();ddSetLCD(0);
        }
        if(title)title->drawTitleLine(mOrtho);
        if(warm257==1)warm257=2;
    }
    ~NativeOptions()override{delete brush245;delete title;}
    void calc() override{
        // Draw pose zero under full black before starting the 15-tick fade.
        if(warm257==1&&state==Opening)return;
        if(warm257==2){warm257=0;SYSTEM_StartFadeIn(15);}
        ++age;
        if(slide245){
            if(slide245<0){if(++slide245==0)slide245=9;}
            else --slide245;
            position();
            return;
        }
        if(pulse245)--pulse245;
        if(state==Edit&&cpuPage246){editCPU246();position();return;}
        if(state==Edit&&detail245){edit245();scroll246();position();return;}
        if(state==Opening){if(age>=15&&SYSTEM_IsFadingIn())state=Edit;}
        else if(state==Saving){if(CardAgent::getState()==0)leave();}
        else if(state==AwaitTitle)leave();
        else if(state==Leaving){
            if(age>=15&&SYSTEM_IsFadingOut()&&SequenceApp::ptr()->ready(SCENE_TITLE)){
                SequenceApp::ptr()->setNextScene(SCENE_TITLE);state=Done;
            }
        }else if(state==Edit){
            // PAL 801300A0: preview the volume before vertical movement,
            // even on a diagonal repeat. Other rows yield to vertical input.
            // Keep 3DS D-pad aliases in the options editor.
            int x=horizontal(),y=direction();
            if(row==1){
                // 801300e0..8013016c: both independent volume-button edges animate,
                // including clamped endpoints and a simultaneous vertical repeat.
                if(gGamePad1P.testRepeat(JUTGamePad::MAINSTICK_LEFT|JUTGamePad::DPAD_LEFT))ddArrowPress(1,0);
                if(gGamePad1P.testRepeat(JUTGamePad::MAINSTICK_RIGHT|JUTGamePad::DPAD_RIGHT))ddArrowPress(1,1);
            }
            if(row==1&&x){
                int next=clamp(value[1]+x,20);
                if(next!=value[1]){
                    value[1]=next;
                    menuCue(0x20000);
                    if(auto audio=GetGameAudioMain())audio->setMasterVolume(s8(next-10));
                    labels();
                }
            }
            bool a=gGamePad1P.testTrigger(JUTGamePad::A),b=gGamePad1P.testTrigger(JUTGamePad::B);
            if(b&&!a){
                previewSound(saved[0],saved[1]);menuCue(0x20004);leave();
            }else if((a&&row==13)||gGamePad1P.testTrigger(JUTGamePad::START)){
                if(changed()&&!CardAgent::getPrintMemoryCard()){menuCue(0x20004);return;}
                ioError=draft!=extra163()&&!ddOptions163Write(draft,ddTracks245);
                if(ioError){menuCue(0x20004);return;}
                apply163(draft);
                if(changed()){
                    // Only the original CardAgent can commit durable data.
                    // No UI "saved" and no fabricated save if unavailable.
                    if(CardAgent::getPrintMemoryCard()){
                        store();CardAgent::ask(CardAgent::mcCommand3,0);state=Saving;
                    }
                }else{menuCue(0x20002);leave();}
            }else if(!a&&y){row=(row+y+14)%14;menuCue(0x20000);}
            else if(row>=6&&row<13&&(a||x)){
                if(row==6){
                    notice260=ttl260=0;shown246=from246=0;step246=duration246=0;detail245=true;tracks245=ddTracks245;pick245=top245=pulse245=0;slide245=-9;ioError=false;menuCue(0x2000c);
                }else if(row==12){
                    cpuPage246=true;colors246=0;
                    if(ddCPU246)for(unsigned i=0;i<7;i++)colors246|=ddCPUSlot246(i+1)<<(3*i);
                    cursor246=pulse245=0;slide245=-9;ioError=false;menuCue(0x2000c);
                }else if(row==11){
                    // DDO1 uses bits 6..7. Keep old Windowed=0 and Fullscreen=1.
                    const int delta=x<0?2:1;
                    draft=(draft&~192u)|((((draft>>6)&3)+delta)%3<<6);
                    ioError=false;
                    ddArrowPress(row,x>=0);menuCue(0x2000c);
                }else{
                int bit=row==10?4:row-7;
                draft^=1u<<bit;ioError=false;
                ddArrowPress(row,x?x>0:((draft>>bit)&1)!=0);menuCue(0x2000c);
                }
            }
            else if(!a&&x&&row<6&&row!=1){
                ddArrowPress(row,x>0);
                int old=value[row];static const int counts[]={3,21,2,2,4,10};
                value[row]=(old+counts[row]+x)%counts[row];
                if(old!=value[row]){
                    if(row==0){if(auto a=GetGameAudioMain())a->setOutputMode(value[0]);menuCue(0x20045);}
                    else menuCue(0x2000c);
                    labels();
                }
            }
        }
        position();
    }
};

#include "ghost_scene.inc"
