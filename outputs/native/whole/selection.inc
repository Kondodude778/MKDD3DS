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
    void open(JKRArchive *archive,JKRHeap *heap,const char *name){
        char path[64];
        snprintf(path,sizeof path,"%s.blo",name);
        if(!screen.setPriority(path,0x40000,archive))OSPanic(__FILE__,__LINE__,"menu %s",name);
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
    // Prefer a character's own kart and their partner. When the chosen
    // pair split two default teams, fill the remaining seats without reuse.
    void fillRivals(){
        for(int i=players;i<8;i++){
            auto &t=team[i];
            for(int j=0;j<20;j++){
                auto id=ECharID(SceneMenu::mCharIndex[j]);
                if(available(id)&&!used(id,i*2)){t.driver[0]=id;break;}
            }
            auto mate=KartInfo::getDefaultPartner(t.driver[0]);
            if(!available(mate)||used(mate,2*i+1)){
                for(int j=0;j<20;j++){
                    auto id=ECharID(SceneMenu::mCharIndex[j]);
                    if(available(id)&&!used(id,2*i+1)){mate=id;break;}
                }
            }
            t.driver[1]=mate;
            t.kart=KartInfo::getDefaultKartID(t.driver[0]);
            if(!fits(t,t.kart))for(int j=0;j<cKartIDMax;j++)
                if(fits(t,EKartID(j))){t.kart=EKartID(j);break;}
        }
    }
    void publish(){
        bool gp=mode==GRAND_PRIX,tt=mode==TIME_ATTACK;
        if(gp)fillRivals();
        int n=gp?8:tt?4:players;
        gRaceInfo.setRace(mode,n,tt?4:players,players,players);
        gRaceInfo.setRaceLevel(level);
        gRaceInfo.setRandomSeed(OSGetTime());
        gRaceInfo.setItemSlotType(gSystemRecord.mItemSlotType);
        if(gp){
            gRaceInfo.setGpCup(ERaceGpCup(cup));
            for(int i=0;i<2;i++)gRaceInfo.setRivalKartNo(i,players+i);
        }
        gSequenceInfo.mDecidePad=gpaGamePad[0];
        gSequenceInfo.mLevel=level;
        gSequenceInfo._350=players;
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
            int start=gp?(i<players?8-players+i:i-players):i;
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
class DriverCount final:public Scene {
    enum Stage {Count,Mode,Engine,Front,Rear,Kart,Cup,Track,Loading};
    Stage stage=Count;
    Grid grid;
    JKRHeap *heap;
    MenuBackground *background=nullptr;
    MenuTitleLine *heading=nullptr;
    Panel count,mode,characters,plus,anchors,pairs[10],under,cup[4],cupCursor;
    const ResTIMG *label[21]{},*power[4]{},*powerName[4]{},*badge[8]{};
    const ResTIMG *cupNames[4]{},*map[16]{},*names[16]{};
    int lastCursor=-1,lastWho=-1,lastStage=-1;
    int boundCup=-1,boundMap=-1,boundLevel=-1;
    int cursor=0,who=0,option=0;
    unsigned timer=0;
    bool prepared=false;
    void prepareCourses(){
        if(prepared)return;
        auto a=SceneFactory::ptr()->getArchive(SCENE_COURSE);
        if(!a)return;
        under.open(a,heap,"courseselect_under");
        cupCursor.open(a,heap,"cupcursor");
        const char *panels[]={"kinokocup","flowercup","starcup","specialcup"};
        for(int i=0;i<4;i++){
            cup[i].open(a,heap,panels[i]);
            cupNames[i]=menuImage(a,SceneCourseSelect::mCupName[i]);
        }
        for(int i=0;i<16;i++){
            auto &d=SceneCourseSelect::mCourseData[i];
            map[i]=menuImage(a,d.copName);
            names[i]=menuImage(a,d.coName);
        }
        const char *keys0[]={"N_Remove","NRandom","NBest1","N_OK","Co_Pict2","CupTro"};
        for(auto key:keys0)
            under.show(paneTag(key),false);
        prepared=true;
    }
    void bindCourses(){
        int selected=grid.cup*4+grid.course;
        if(boundCup!=grid.cup){
            boundCup=grid.cup;
            under.set(paneTag("CupName"),cupNames[grid.cup]);
            for(int i=0;i<4;i++)under.set(paneTag("Course01")+i,names[grid.cup*4+i]);
        }
        if(boundMap!=selected){
            boundMap=selected;
            under.set(paneTag("Co_Pict"),map[selected]);
        }
        auto mark=under.screen.search(paneTag("NCoCurs1"));
        auto row=under.screen.search(paneTag("Course01")+grid.course);
        if(mark&&row)mark->setOffset(mark->getTranslateX(),row->getTranslateY());
        under.show(paneTag("NCoCurs1"),stage==Track);
        cupCursor.advance(cupCursor.tick%79);
    }
    void drawPairs(){
        // PAL 80157428..80157590. The anchors are supplied by the language
        // archive. A locked pair consumes no space in the row.
        auto left=anchors.screen.search(paneTag("SetCha1"));
        auto right=anchors.screen.search(paneTag("SetCha2"));
        if(!left||!right)return;
        int n=0;
        for(int i=0;i<10;i++)if(Grid::available(ECharID(SceneMenu::mCharIndex[i*2])))++n;
        int column=0;
        for(int i=0;i<10;i++){
            if(!Grid::available(ECharID(SceneMenu::mCharIndex[i*2])))continue;
            float t=(2*column+1)/(2.f*n);
            ++column;
            pairs[i].screen.draw(left->getTranslateX()+(right->getTranslateX()-left->getTranslateX())*t,
                left->getTranslateY()+(right->getTranslateY()-left->getTranslateY())*t,mOrtho);
        }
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
            p.set(paneTag("CC1")+j%2,active?badge[who]:owner>=0?badge[owner+4]:nullptr);
        }
        characters.show(paneTag("Wait11"),false);
        const char *keys1[]={"ArR11","ArL11","Ksb11","Ksm11"};
        for(auto key:keys1)characters.show(paneTag(key),stage==Kart);
        const char *keys2[]={"OK_wb11","OKm11","OK_w11"};
        for(auto key:keys2)characters.show(paneTag(key),false);
        if(stage==Kart&&who==0&&unsigned(t.kart)<cKartIDMax){
            plus.set(paneTag("N11F"),label[t.driver[0]]);
            plus.set(paneTag("N11B"),label[t.driver[1]]);
            const u64 tags[]={paneTag("MP11S1"),paneTag("MP11A1"),paneTag("MP11W1")};
            for(int i=0;i<3;i++)for(int k=0;k<5;k++)
                plus.show(tags[i]+k,k<SceneMenu::mKartPerf[3*int(t.kart)+i]);
        }
    }
    void go(Stage s){
        stage=s;timer=0;lastStage=-1;
        if(!heading||s==Loading)return;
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
            if(Grid::fits(t,id)){t.kart=id;return;}
            if(!delta)delta=1;
        }
    }
    void begin(){
        grid.publish();
        auto id=SceneCourseSelect::mCourseData[grid.cup*4+grid.course].courseID;
        ResMgr::loadCourseData(id,grid.players>1?ResMgr::mcOrder_1:ResMgr::mcOrder_2);
        SYSTEM_StartFadeOut(30);
        go(Loading);
    }
public:
    DriverCount(JKRArchive *a,JKRHeap *h):Scene(a,h),heap(h){
        auto factory=SceneFactory::ptr();
        if(auto arc=factory->getArchive(9))background=new(h,4) MenuBackground(arc);
        if(auto arc=factory->getArchive(8))heading=new(h,4) MenuTitleLine(arc);
        count.open(a,h,"howmanydrivers");
        mode.open(a,h,"selectmode");
        characters.open(a,h,"select_character1");
        plus.open(a,h,"select_character_plus1");
        anchors.open(a,h,"select_character_cc_layout");
        auto common=Kart2DCommon::ptr();
        for(int i=0;i<10;i++){
            pairs[i].open(a,h,"select_character_cc");
            pairs[i].advance(18);
            for(int k=0;k<2;k++){
                int id=SceneMenu::mCharIndex[i*2+k];
                pairs[i].set(paneTag("CP1")+k,common->mCharIconTex[id-1]);
                label[id]=menuImage(a,SceneMenu::mCharName[i*2+k]);
            }
        }
        if(auto data=clip(a,h,"select_character_cc.bpk")){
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
    ~DriverCount() override{delete heading;delete background;}
    void init() override{grid=Grid{};cursor=who=option=0;go(Count);}
    void draw() override{
        mOrtho->setPort();
        if(background)background->draw(mOrtho);
        if(heading)heading->draw(mOrtho);
        if(stage==Count){count.screen.draw(0,0,mOrtho);return;}
        if(stage==Mode||stage==Engine){
            mode.screen.draw(0,0,mOrtho);
            return;
        }
        if(stage>=Cup){
            if(!prepared)return;
            under.screen.draw(0,0,mOrtho);
            // PAL 80168ddc and 80169250. Draw the selected cup last.
            int n=gSystemRecord.isGameUnlocked(SystemRecord::SpecialCup)?4:3;
            for(int i=0;i<=n;i++){
                int j=i==n?grid.cup:i;
                if(i<n&&j==grid.cup)continue;
                float x=85.f+432.f*(2*j+1)/(2*n);
                if(i==n)cupCursor.screen.draw(x,140.f,mOrtho);
                cup[j].screen.draw(x,140.f,mOrtho);
            }
            return;
        }
        drawPairs();
        characters.screen.draw(0,0,mOrtho);
        if(stage==Kart&&who==0)plus.screen.draw(0,0,mOrtho);
    }
    void calc() override{
        int y=direction(),x=horizontal(),step=x?x:y;
        bool accept=confirm(),back=gGamePad1P.testTrigger(JUTGamePad::B);
        if(stage!=Loading){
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
            }else if(back)go(Count);
            else if(accept){
                if(!option&&grid.players<=2){grid.mode=GRAND_PRIX;go(Engine);}
                else if(single){grid.mode=TIME_ATTACK;grid.level=LVL_150CC;who=cursor=0;go(Front);chooseDriver(0);}
                else if(option==int(grid.players==2)){grid.mode=VERSUS_RACE;go(Engine);}
            }
            break;}
        case Front:case Rear:
            characters.advance(stage==Front&&timer<20?timer:20);
            if(x)chooseDriver(2*x);
            else if(y){
                int other=cursor^1;
                auto id=ECharID(SceneMenu::mCharIndex[other]);
                if(Grid::available(id)&&!grid.used(id,2*who+int(stage==Rear)))cursor=other;
            }
            if(back){
                if(stage==Rear)go(Front);
                else if(who){--who;cursor=0;go(Kart);chooseKart(0);break;}
                else{go(grid.mode==TIME_ATTACK?Mode:Engine);break;}
                chooseDriver(0);
            }else if(accept){
                auto &t=grid.team[who];
                t.driver[stage==Rear]=ECharID(SceneMenu::mCharIndex[cursor]);
                menuCue(0x2000e + voiceIndex(t.driver[stage==Rear]));
                if(stage==Front){go(Rear);chooseDriver(1);}
                else{
                    cursor=0;
                    for(int j=0;j<21;j++)if(SceneMenu::mKartIndex[j]==KartInfo::getDefaultKartID(t.driver[0]))cursor=j;
                    go(Kart);chooseKart(0);
                    SequenceApp::ptr()->ready(SCENE_COURSE);
                }
            }
            break;
        case Kart:
            characters.advance(20);
            plus.advance(20);
            if(step)chooseKart(step);
            if(back){go(Rear);cursor=0;chooseDriver(0);}
            else if(accept){
                menuCue(0x20048 + voiceIndex(grid.team[who].driver[0]));
                if(who+1<grid.players){++who;cursor=0;go(Front);chooseDriver(0);}
                else{grid.course=0;go(Cup);}
            }
            break;
        case Cup:case Track:{
            if(!SequenceApp::ptr()->ready(SCENE_COURSE))break;
            prepareCourses();
            if(!prepared)break;
            int n=gSystemRecord.isGameUnlocked(SystemRecord::SpecialCup)?4:3;
            if(stage==Cup)grid.cup=(grid.cup+n+step)%n;
            else grid.course=(grid.course+4+step)%4;
            if(back)go(stage==Cup?Kart:Cup);
            else if(accept){
                if(stage==Cup&&grid.mode!=GRAND_PRIX)go(Track);
                else begin();
            }
            break;}
        case Loading:
            if((SYSTEM_IsFadingOut())&&ResMgr::isFinishLoadingArc(ResMgr::mcArcCourse)
               &&ResMgr::mspaLoader[ResMgr::mcArcCourse]&&SequenceApp::ptr()->checkFinishAllLoading()){
                AppMgr::deleteCurrentApp();RaceApp::call();
            }
            break;
        }
        if(stage==Front||stage==Rear||stage==Kart)bindDrivers();
        if((stage==Cup||stage==Track)&&prepared)bindCourses();
        if((stage==Mode||stage==Engine)&&boundLevel!=int(grid.level)){
            boundLevel=int(grid.level);
            mode.set(paneTag("Mpow4"),power[boundLevel]);
            mode.set(paneTag("Mpow1m1"),powerName[boundLevel]);
            mode.set(paneTag("Mpow1"),power[boundLevel]);
            mode.set(paneTag("Mpow1m"),powerName[boundLevel]);
        }
    }
};
