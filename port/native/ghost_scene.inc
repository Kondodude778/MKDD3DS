// Scene 7: retail two-slot card walk. This class never writes card payloads;
// confirm/save/overwrite/read are handled by CardAgent and GhostFile.
// Retail GDIndexLayoutVC cursor, key locks, authored BCK clocks and cell transitions.
// Numerical state is independent of archive access; repaint binds only changed rows.
struct GhostIndexMotion {
    int phase=0,pose=-1,arrow=-1,color=-1,alpha=0,topAlpha=255,bottomAlpha=255,first=0,visible=0,limit=5;
    int hilite[6]{},anim[6]{},selected=0,active=0;bool upVisible=false,downVisible=false;
    void start(int total,bool saving){
        *this=GhostIndexMotion{};phase=1;limit=saving?4:5;visible=total<limit?total:limit;
        for(int i=0;i<6;++i)anim[i]=3;hilite[0]=-1;anim[0]=0;
        downVisible=total>visible;
    }
    void pair(int prev,int next){hilite[prev]=8;anim[prev]=2;hilite[next]=-1;anim[next]=0;}
    int enterEnd()const{return 7+4*visible;}
    __attribute__((noinline)) int input(int total,int dir,bool a,bool b,bool cardReady){
        if(phase!=2)return 0;if(!cardReady)return 2;int old=selected;
        if(dir<0&&selected>0){
            --selected;if(old==first){--first;for(int i=0;i<6;++i){anim[i]=3;hilite[i]=0;}
                pair(1,0);phase=3;pose=47;alpha=0;}
            else pair(old-first,selected-first);
        }else if(dir>0&&selected+1<total){
            ++selected;if(selected==first+visible){pair(limit-1,limit);phase=4;pose=39;alpha=0;}
            else pair(old-first,selected-first);
        }
        return a?1:b?2:0;
    }
    __attribute__((noinline)) void tick(int total){
        arrow=(arrow+1)%35;color=(color+1)%80;
        switch(phase){
        case 1:if(++pose>=enterEnd()){pose=enterEnd();phase=2;}break;
        case 5:if(--pose<0){pose=0;phase=0;}break;
        case 3:case 4:{
            bool down=phase==4;
            if(alpha<=224){topAlpha=down?255-alpha:alpha;bottomAlpha=down?alpha:255-alpha;alpha=alpha==224?255:alpha+32;}
            pose+=down?1:-1;
            if(down?pose>46:pose<40){
                phase=2;pose=39;topAlpha=255;
                if(down){++first;for(int i=0;i<6;++i){anim[i]=3;hilite[i]=0;}
                    anim[limit-1]=1;hilite[limit-1]=7;}
                upVisible=first>0;downVisible=selected<total-1;
            }break;}
        }
        for(int i=0;i<6;++i){if(anim[i]==0&&hilite[i]<7)++hilite[i];if(anim[i]==2&&hilite[i]>0)--hilite[i];}
    }
};
class NativeGhost final:public Scene {
    enum Step { Check, Slots, Data, WaitCard, Next, Prev, Done, ExitIndex };
    struct Entry {int file;u32 stamp;TARecord info;char name[33];};
    struct Slot {Entry entries[CARD_MAX_FILE];int count,free,phase;};
    Slot slots[2]{};
    MenuBackground *ownBack=nullptr;MenuTitleLine *ownTitle=nullptr;
    Panel slotPanel,indexPanel,line[6],saveLine;
    J2DAnmBase *arrowBck=nullptr;J2DPane *arrows[2]{},*saveAnchor=nullptr;
    GhostIndexMotion gm;int boundFirst=-999;bool boundExtra=false,inputArmed=false,cardChanged=false;TARecord current;u32 currentStamp=0;
    J2DPane *anchors[6]{};
    JKRArchive *names=nullptr;
    int kind=0,slot=0,row=0,scroll=0,age=0,painted=-1;
    int rowPose[6]{};
    bool quit=false;Step step=Check;
    static int courseIndex(ECourseID id){for(int i=0;i<16;i++)if(SceneCourseSelect::mCourseData[i].courseID==id)return i;return 16;}
    static bool before(const Entry &a,const Entry &b){
        int x=courseIndex(a.info.getCourseID()),y=courseIndex(b.info.getCourseID());
        if(x!=y)return x<y;
        if(a.info.getRaceTime().get()!=b.info.getRaceTime().get())return a.info.getRaceTime().get()<b.info.getRaceTime().get();
        return a.stamp<b.stamp; // PAL 8016B7C4: earlier card timestamp before later; stable on exact ties.
    }
    __attribute__((noinline)) void scan(int ch){
        auto &d=slots[ch];d.count=0;auto disk=DVDGetCurrentDiskID();if(!disk)return;
        auto &card=CardMgr::msaCardData[ch];
        int n=card.mByteNotUsed/0xa000;d.free=n<card.mFilesNotUsed?n:card.mFilesNotUsed;
        for(int f=0;f<CARD_MAX_FILE;f++){
            CARDStat st{};
            if(CARDGetStatus(ch,f,&st)!=CARD_RESULT_READY
               ||__builtin_memcmp(st.gameName,disk->gameName,4)||__builtin_memcmp(st.company,disk->company,2))continue;
            char fn[33]{};__builtin_memcpy(fn,st.fileName,32);
            TARecord blank;GIRecord gi(blank);
            if(!GhostFile::analysisFileName(&gi,fn)||!gi.getRecord().isValid()||courseIndex(gi.getRecord().getCourseID())>=16
               ||gi.getRecord().getRaceTime().get()<0||gi.getRecord().getRaceTime().get()>MAX_TIME)continue;
            if(kind==1&&gi.getRecord().getCourseID()!=ResMgr::getCourseID())continue;
            Entry e{f,st.time,gi.getRecord(),{}};__builtin_memcpy(e.name,fn,33);
            int ix=d.count++;while(ix>0&&before(e,d.entries[ix-1])){d.entries[ix]=d.entries[ix-1];--ix;}
            d.entries[ix]=e;
        }
    }
    void probe(int ch){
        auto &ss=slots[ch];if(ss.phase>=3)return;
        auto &card=CardMgr::msaCardData[ch];
        if(card.mProbeStatus!=CARD_RESULT_READY||card.mSectorSize!=CARD_SYSTEM_BLOCK_SIZE){ss.phase=3;return;}
        if(card.mTaskStatus==CardMgr::mcTaskRequested)return;
        if(card.mTaskStatus==CardMgr::mcTaskDone)CardMgr::resetTaskStatus(ch);
        if(!(card.mProcessFlag&CardMgr::mcMount)){if(ss.phase==1){ss.phase=3;return;}if(CardMgr::mount(ch))ss.phase=1;return;}
        if(card.mCardStatus!=CARD_RESULT_READY){ss.phase=3;return;}
        if(!(card.mProcessFlag&CardMgr::mcCheck)){if(ss.phase==2){ss.phase=3;return;}if(CardMgr::check(ch))ss.phase=2;return;}
        scan(ch);ss.phase=4;
    }
    bool usable(int ch)const{
        const auto &ss=slots[ch];return ss.phase==4&&(ss.count||(kind!=1&&ss.free>0));
    }
    int count()const{return slots[slot].count+int(kind==2&&slots[slot].free>0);}
    int fileRow(int index)const{return index-(kind==2&&slots[slot].free>0);}
    void resetScan(){for(auto &ss:slots){ss.count=ss.free=ss.phase=0;}step=Check;age=0;}
    void beginIndex(){
        row=scroll=0;painted=-1;boundFirst=-999;inputArmed=cardChanged=false;age=0;step=Data;
        gm.start(count(),kind==2);if(saveAnchor){if(kind==2)saveAnchor->show();else saveAnchor->hide();}
        if(kind==2)bindRow(-1,-1);
    }
    void chooseSlot(){
        bool a=usable(0),b=usable(1);
        if(kind==1&&!a&&!b){step=Next;return;}
        if(kind==3&&CardAgent::isGhostSavable()){step=Next;return;}
        if(kind==1&&a!=b){slot=a?0:1;beginIndex();}
        else {slot=a?0:b?1:0;quit=!a&&!b;step=Slots;}
        age=0;
    }
    void transition(Step s){step=s;age=0;SYSTEM_StartFadeOut(15);}
    void leave(bool forward){
        if(!SequenceApp::ptr()->checkFinishAllLoading())return;
        if(kind==1&&forward){
            if(!ResMgr::isFinishLoadingArc(ResMgr::mcArcCourse)||!ResMgr::mspaLoader[ResMgr::mcArcCourse])return;
            gSequenceInfo.setGhostFlag(0);AppMgr::deleteCurrentApp();RaceApp::call();
        }else{
            auto next=kind==3?SCENE_MENU:SCENE_COURSE;
            if(!SequenceApp::ptr()->ready(next))return;
            if(kind==3){gSequenceInfo._30=0;resumeTimeTrialCrew=forward;resumeTimeTrialMode=!forward;}
            gSequenceInfo.setGhostFlag(0);SequenceApp::ptr()->setNextScene(next);
        }
        step=Done;
    }
    void bindRow(int li,int index){
        bool preview=li<0;auto &l=preview?saveLine:line[li];bool valid=preview?current.isValid()&&courseIndex(current.getCourseID())<16:index>=0&&index<count();if(!valid){l.screen.hide();return;}
        l.screen.show();int which=fileRow(index);bool fresh=!preview&&which<0;
        l.show(paneTag("GDNew"),fresh);l.show(paneTag("NGDline"),!fresh);
        if(!fresh&&(preview||which<slots[slot].count)){
            auto &rec=preview?current:slots[slot].entries[which].info;
            char key[56];snprintf(key,sizeof key,"timg/%s_nameS.bti",ResMgr::getCrsArcName(rec.getCourseID()));
            l.set(paneTag("GDCoName"),names?(const ResTIMG*)names->getResource(key):nullptr);
            if(auto common=Kart2DCommon::ptr()){
                l.set(paneTag("GDKart"),common->mKartIconTex[rec.getKartID()]);
                l.set(paneTag("GDCha01"),common->mCharIconTex[rec.getCharID(1)-1]);
                l.set(paneTag("GDCha02"),common->mCharIconTex[rec.getCharID(0)-1]);
                bool visibleName=true;for(int j=0;j<3;j++){char c=rec.getName()[j];if(!c)visibleName=false;
                    l.set(paneTag("GDName03")-j,visibleName?common->getAsciiTexture(c):nullptr);}
                // PAL 8016DCA4..8016DD7C: three authored number groups
                // (one, two, three digits) centered independently in the line.
                int ordinal=which+1,places=ordinal<10?1:ordinal<100?2:3;
                for(int n=1;n<=3;n++){
                    int value=ordinal;
                    for(int d=0;d<n;d++){
                        u64 tag=paneTag("GDNum11")+((n-1)<<8)+d;
                        l.set(tag,!preview&&n==places?common->getNumberTexture(Kart2DCommon::NumberTextureID(value%10)):nullptr);
                        value/=10;
                    }
                }
                // CARD timestamps are seconds since Jan 1 2000. Use the
                // game's regional date formatter (DOL 8016DEB8..8016DFB0).
                OSCalendarTime dt{};
                OSTicksToCalendarTime(OSSecondsToTicks(s64(preview?currentStamp:slots[slot].entries[which].stamp)),&dt);
                int y=dt.year,mo=dt.mon+1,day=dt.mday;
                int gr[3];
                switch(int(KartLocale::getDatingMode())){
                    case 0:gr[0]=day;gr[1]=mo;gr[2]=y;break;
                    case 1:gr[0]=y;gr[1]=day;gr[2]=mo;break;
                    default:gr[0]=y;gr[1]=mo;gr[2]=day;break;
                }
                for(int i=0;i<3;i++){int v=gr[i];for(int j=0;j<2;j++,v/=10)
                    l.set(paneTag("GDtime01")+i*2+j,common->getNumberTexture(Kart2DCommon::NumberTextureID(v%10)));}
                int m,s,ms;rec.getRaceTime().get(&m,&s,&ms);
                int digits[7]={ms%10,ms/10%10,ms/100,s%10,s/10,m%10,m/10};
                for(int j=0;j<7;j++)l.set(paneTag("GDT00")+j,j==6&&m<10?nullptr:common->getNumberTexture(Kart2DCommon::NumberTextureID(digits[j])));
            }
        }
    }
    void paint(){
        if(step!=Data&&step!=WaitCard&&step!=ExitIndex)return;
        gm.tick(count());row=gm.selected;scroll=gm.first;
        const bool extra=gm.phase==3||gm.phase==4;
        if(boundFirst!=scroll||boundExtra!=extra||painted<0){
            for(int i=0;i<6;++i)bindRow(i,i<gm.visible||(extra&&i==gm.limit)?scroll+i:-1);
            boundFirst=scroll;boundExtra=extra;painted=row;
        }
        for(int i=0;i<6;++i){const bool visible=i<gm.visible||(extra&&i==gm.limit);
            if(anchors[i]){if(visible)anchors[i]->show();else anchors[i]->hide();anchors[i]->setAlpha(i==0?gm.topAlpha:i==gm.limit?gm.bottomAlpha:255);}
            if(visible)line[i].advance(gm.hilite[i]<0?0:gm.hilite[i]);
        }
        if(arrows[0]){if(gm.upVisible)arrows[0]->show();else arrows[0]->hide();}
        if(arrows[1]){if(gm.downVisible)arrows[1]->show();else arrows[1]->hide();}
        int off=kind==2?100:0;
        if(indexPanel.motion)indexPanel.motion->setFrame(off+gm.pose);
        if(arrowBck)arrowBck->setFrame(off+gm.arrow);
        if(indexPanel.color)indexPanel.color->setFrame(gm.color);
        indexPanel.screen.animation();
    }
    __attribute__((noinline)) void request(){
        if(slot<0||slot>1||row<0||row>=count()||!CardAgent::getPrintMemoryCard())return;
        int idx=fileRow(row),command=0;
        if(idx<0){
            if(kind!=2||!slots[slot].free||!gGhostFile.isValidGhostOnRace())return;
            gGhostFile.setup();command=5;
        }else{
            auto &e=slots[slot].entries[idx];CARDStat now{};
            // Reject a removed/replaced card or entry; never overwrite based
            // on a stale directory index or quietly fall back to creating.
            if(CARDGetStatus(slot,e.file,&now)!=0||now.time!=e.stamp||__builtin_memcmp(now.fileName,e.name,32)){resetScan();return;}
            if(kind==2&&!gGhostFile.isValidGhostOnRace())return;
            gGhostFile.mAccessWay=0;gGhostFile.mFileNo=e.file;
            if(kind==2){gGhostFile.setup();command=6;}else if(kind==1)command=4;
        }
        if(!command)return;
        CardAgent::ask(CardAgent::Command(command),slot);step=WaitCard;
    }
public:
    NativeGhost(JKRArchive *a,JKRHeap *h):Scene(a,h){
        auto fac=SceneFactory::ptr();names=fac->getArchive(10);
        if(!MenuBackground::ptr()&&fac->getArchive(9))ownBack=new(h,4) MenuBackground(fac->getArchive(9));
        if(!MenuTitleLine::ptr()&&fac->getArchive(8))ownTitle=MenuTitleLine::create(fac->getArchive(8),h);
        slotPanel.open(a,h,"SelectMemoryCard");indexPanel.open(a,h,"GDIndexLayout");
        for(int j=0;j<2;++j)arrows[j]=indexPanel.screen.search(paneTag("MArrow01")+j);
        if(arrows[0])arrowBck=bindClip(indexPanel.screen,arrows[0],clip(a,h,"GDIndexLayout.bck"));
        if(arrowBck&&arrows[1])arrows[1]->setAnimation(static_cast<J2DAnmTransform*>(arrowBck));
        saveLine.open(a,h,"GDIndexLine");saveAnchor=indexPanel.screen.search(paneTag("NSaveGD"));
        if(auto parent=indexPanel.screen.search(paneTag("NSaveG")))parent->appendChild(&saveLine.screen);
        for(int i=0;i<6;i++){
            line[i].open(a,h,"GDIndexLine");anchors[i]=indexPanel.screen.search(paneTag("Num00")+i);
            if(anchors[i])anchors[i]->appendChild(&line[i].screen);
        }
    }
    ~NativeGhost()override{} // SequenceApp deletes the shared pair after all scenes
    void init()override{
        current=static_cast<const TARecord&>(gGhostFile.mFileData.mPadRecord);
        currentStamp=u32(OSTicksToSeconds(OSGetTime()));
        kind=gSequenceInfo.mGhostFlags;ddRetailMenuSequence(DDMusicGhost,kind);slot=row=scroll=0;quit=false;painted=-1;resetScan();
        if(auto h=MenuTitleLine::ptr())h->drop(kind==1?MenuTitleLine::mcGhostLoad:kind==2?MenuTitleLine::mcGhostSave:MenuTitleLine::mcGhostCheck);
        SYSTEM_StartFadeIn(15);
    }
    void draw()override{
        mOrtho->setPort();
        if(auto bg=MenuBackground::ptr()){
            bg->draw(mOrtho);
            if(ddSetLCD(1)){bg->draw(mOrtho);ddSetLCD(0);}
        }
        if(auto title=MenuTitleLine::ptr())title->draw(mOrtho);
        if(step==Slots)slotPanel.screen.draw(0,0,mOrtho);
        else if(step==Data||step==WaitCard||step==ExitIndex)indexPanel.screen.draw(0,0,mOrtho);
    }
    void calc()override{
        bool a=gGamePad1P.testTrigger(JUTGamePad::A),b=gGamePad1P.testTrigger(JUTGamePad::B);
        int x=horizontal(),y=direction();++age;
        if(auto bg=MenuBackground::ptr())bg->calc();if(auto h=MenuTitleLine::ptr())h->calc();
        if(step==Check){
            if(age<3)return; // both rotating CARD probes must have run
            if(kind<1||kind>3){step=Prev;return;}
            probe(0);probe(1);if(slots[0].phase>=3&&slots[1].phase>=3)chooseSlot();
        }else if(step==Slots){
            if(x){if(usable(slot^1)){slot^=1;quit=false;menuCue(0x20000);}}
            if(y){quit=!quit;menuCue(0x20000);}
            if(b&&kind!=2){menuCue(0x20005);transition(Prev);}
            else if(a&&quit){
                if(kind==3&&!usable(0)&&!usable(1)&&CardAgent::getPrintMemoryCard()){
                    CardAgent::ask(CardAgent::mcCommand7,0);step=WaitCard;
                }else{menuCue(0x20002);transition(Next);}
            }
            else if(a&&usable(slot)){
                if(kind==3){transition(Next);return;}
                beginIndex();menuCue(0x20003);
            }
            slotPanel.advance(age<9?age:9);
            slotPanel.show(paneTag("NMmEf_A"),!quit&&slot==0);slotPanel.show(paneTag("NMmEf_B"),!quit&&slot==1);
            slotPanel.show(paneTag("NMmEf_M"),quit);
        }else if(step==Data){
            if(gm.phase==0){if(cardChanged)resetScan();else{step=Slots;quit=false;age=0;}return;}
            if(gm.phase==2&&!inputArmed)inputArmed=true;
            else if(gm.phase==2){
                // PAL 8016E54C: main-stick repeat; A takes precedence over B,
                // after an optional move (even at the beginning of a scroll).
                int d=gGamePad1P.testRepeat(JUTGamePad::MAINSTICK_UP)?-1:gGamePad1P.testRepeat(JUTGamePad::MAINSTICK_DOWN)?1:0;
                int prev=gm.selected;auto &card=CardMgr::msaCardData[slot];
                bool valid=card.mProbeStatus==CARD_RESULT_READY&&card.mSectorSize==CARD_SYSTEM_BLOCK_SIZE;int action=gm.input(count(),d,a,b,valid);
                row=gm.selected;if(row!=prev)menuCue(0x20000);
                if(action==1&&count()>0){
                    // During DOWN, selectData still reads the last visible cell, not the incoming extra cell.
                    if(gm.phase==4)row=gm.first+gm.limit-1;request();
                }else if(action==2){cardChanged=!valid;menuCue(0x20005);gm.phase=5;gm.pose=gm.enterEnd();}
            }
            paint();
        }else if(step==WaitCard){
            if(CardAgent::getState()!=0){paint();return;}
            // Kind 3 is the pre-race card check, independent of the index.
            if(kind!=1&&kind!=2){
                if(CardAgent::msResult==0)transition(Next);else{painted=-1;resetScan();}
                return;
            }
            if(auto msg=CardAgent::getPrintMemoryCard())msg->setStuff(0,0,0);
            if(CardAgent::msResult==0){
                if(kind==1){
                    SYSTEM_StartFadeOut(15);
                    if(auto snd=GetGameAudioMain())snd->fadeOutAll(15);
                }
                if(auto h=MenuTitleLine::ptr())h->lift();
                step=ExitIndex;age=0;gm.phase=5;gm.pose=gm.enterEnd();
            }else{
                step=Data;
                if(kind==2&&CardAgent::msResult==1){
                    menuCue(0x20005);cardChanged=true;gm.phase=5;gm.pose=gm.enterEnd();
                }
            }
            paint();
        }else if(step==ExitIndex){
            if(gm.phase!=0)paint();
            else if(kind!=1||age>=15)leave(true);
        }else if(step==Next||step==Prev){if(age>=15)leave(step==Next);}
    }
};
