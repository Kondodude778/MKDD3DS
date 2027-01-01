// Scene 5. PAL 80130fac..80135c50. Mounted retail UI and the existing
// in-memory SystemRecord only; no fallback artwork, scores, or save writes.
struct RecordsState { int phase,previous,row,cup,course,cups,courses,tick; };
extern "C" __attribute__((noinline,used)) unsigned ddRecordsStep(RecordsState *s,unsigned trig,unsigned repeat){
    if(s->phase==0){if(++s->tick>15){s->phase=1;s->previous=0;s->tick=0;}return 0;}
    if(s->phase==6){return ++s->tick>15?1:0;}
    if(s->phase==1){
        if(trig&0x100){s->previous=1;s->phase=s->row<2?2+s->row:6;return s->phase==6?0x20004:0x20003;}
        if(trig&0x200){s->previous=1;s->phase=6;return 0x20004;}
        if(trig&0x08000000){s->row=(s->row+2)%3;return 0x20000;}
        if(trig&0x04000000){s->row=(s->row+1)%3;return 0x20000;}
        if(s->row==2)return 0;
    }else if(s->phase==2||s->phase==3){
        if(trig&0x200){s->previous=s->phase;s->phase=1;return 0x20005;}
    }else return 0;
    int d=repeat&0x01000000?-1:repeat&0x02000000?1:0;
    if(!d)return 0;
    bool gp=s->phase==2||(s->phase==1&&s->row==0);
    int &v=gp?s->cup:s->course,n=gp?s->cups:s->courses;
    v+=d;if(v<0)v=n-1;else if(v>=n)v=0;return 0x2000c;
}
extern "C" __attribute__((noinline,used)) unsigned ddRecordsTimeDigits(int t,int *d){
    if(t<0||t==5999999){for(int i=0;i<7;++i)d[i]=-1;return 127;}
    int display=t%1000+1000*((t/1000)%60)+100000*(t/60000);
    for(int i=0;i<7;++i){d[i]=display%10;display/=10;}return d[6]?127:63;
}
struct RecordLineState { int step,shown,direction;float frame; };
extern "C" __attribute__((noinline,used)) void ddRecordsLine(RecordLineState *l,int sel,int active){
    if(!active){if(l->step>0)--l->step;l->frame=(float)l->step;return;}
    if(l->shown!=sel){
        l->step+=l->direction;
        if(l->step<0){l->step=8;l->shown=sel;}else if(l->step>8){l->step=0;l->shown=sel;}
        l->frame=(float)l->step;return;
    }
    if(l->step<4)++l->step;else if(l->step>4)--l->step;
    float f=l->frame,delta=f<4?4-f:f-4;
    delta*=0.5f;if(delta<0.2f)delta=0.2f;if(delta>1)delta=1;
    if(f<4){f+=delta;if(f>4)f=4;}else if(f>4){f-=delta;if(f<4)f=4;}l->frame=f;
}
class NativeRecords final:public Scene {
    int zRecord248=0;
    using T=SceneRecord;
    Panel back,menu,gp,ta,title,gl[4],tl[5]; RecordLineState lines[2]{}; J2DAnmBase *lb[2][5]{};
    JKRHeap *heap; RecordsState state{}; int seenCup=-1,seenCourse=-1;
    int opened[3]{},cursor[3]{},head=0;
    int subFrame[2]{20,20},subCycle[2]{40,40};
    J2DAnmBase *sub[2]{},*subArrows[4]{},*cursorPaint[3]{},*menuBrk[3]{},*barBrk[3]{},*barTex[3]{};
    J2DAnmBase *mc[3][2]{},*mainBck=nullptr,*gpBck[3]{},*taBck[3]{};
    // PAL mode-normal press state (80135790/80135874), six record subpanes sampled
    // by calcAnmRecordCursor (801331e8..80133280). 29 is resting state,
    // but the original clip samples frame 30 both at rest and after frame 38.
    J2DAnmBase *ddPressTrack[6]{};unsigned char ddPressState[6]{};
    J2DAnmBase *ddDetailBck[2][5]{};unsigned char ddDetailDrift[2]{},ddDetailPress[2][3]{};
    // PAL SceneRecord::calcMaterialAnm (801350c4/80135258): each main row and detail side owns its material clock.
    J2DAnmBase *ddCursorTev[4][2]{},*ddCursorTex[4]{};
    unsigned char ddCursorTc[4]{},ddCursorRc[4][2]{};
    static int ramp(int v,int d,int hi){v+=d;return v<0?0:(v>hi?hi:v);}
    static const ResTIMG *racePic(const char *name){return (const ResTIMG*)ResMgr::getPtr(ResMgr::mcArcRace2D,name);}
    const ResTIMG *pic(const char *name){return (const ResTIMG*)J2DScreen::getNameResource(name);}
    void times(Panel &p,const u64 *tags,int ms){
        int d[7];auto mask=ddRecordsTimeDigits(ms,d);auto k=Kart2DCommon::ptr();if(!k)return;
        for(int i=0;i<7;i++){p.set(tags[i],d[i]<0?k->getAsciiTexture('-'):k->getNumberTexture((Kart2DCommon::NumberTextureID)d[i]));if(!(mask&(1u<<i)))p.show(tags[i],false);}
    }
    void details(Panel &p,const u64 *quotes,const u64 *windows){
        p.set(quotes[0],(const ResTIMG*)ResMgr::getPtr(ResMgr::mcArcMRAMLoc,T::mBtiName_colon1));
        p.set(quotes[1],(const ResTIMG*)ResMgr::getPtr(ResMgr::mcArcMRAMLoc,T::mBtiName_colon2));
        for(int j=0;j<3;j++)p.set(windows[j],pic(T::mBtiName_characterwindow));
    }
    void names(Panel &p,const u64 *tags,const char *s){
        auto k=Kart2DCommon::ptr();if(!k)return;
        for(int i=0;i<3;i++)p.set(tags[i],k->getAsciiTexture(s?s[i]:'-'));
    }
    static void entrants(Panel &p,const u64 *tags,const u64 *windows,bool valid,int c1,int c2,int kart){
        auto k=Kart2DCommon::ptr();if(!k)return;
        const ResTIMG *image[3]={nullptr,nullptr,nullptr};
        if(valid){image[0]=k->mCharIconTex[c1-1];image[1]=k->mCharIconTex[c2-1];image[2]=k->mKartIconTex[kart];}
        for(int j=0;j<3;j++){p.set(tags[j],image[j]);p.show(windows[j],valid);}
    }
    void loadGP(){
        int c=lines[0].shown;auto k=Kart2DCommon::ptr(); if(!k)return;
        auto cn=pic(T::mBtiName_Cup[state.cup]);menu.set(paneTag("RecCo1"),cn);gp.set(paneTag("GDCoName"),cn);
        for(int i=0;i<4;i++){
            auto &r=gSystemRecord.getGPRecord((ERaceGpCup)c,(ERaceLevel)i);
            auto &p=gl[i];bool valid=r.isValid();
            details(p,T::mTagRecordGPLine_quotation,T::mTagRecordGPLine_charawindow);p.set(paneTag("PointM"),k->mPartsLocName[0]);
            p.set(paneTag("PowM"),pic(T::mBtiName_Level[i]));
            char name[24];snprintf(name,sizeof name,"Cup%c%d.bti",'A'+c,r.mRank+1);
            p.set(paneTag("Trophy"),valid&&r.mRank<3?menuImage(SceneFactory::ptr()->getArchive(12),name):nullptr);
            times(p,T::mTagRecordGPLine_time,valid?r.mTotalTime.get():5999999);
            names(p,T::mTagRecordGPLine_name,valid?r.mName:nullptr);
            for(int j=0,pts=r.mPoints;j<3;++j,pts/=10){
                auto id=T::mTagRecordGPLine_point[j];
                p.set(id,valid?k->getNumberTexture((Kart2DCommon::NumberTextureID)(pts%10)):k->getAsciiTexture('-'));
                if(valid&&j>0&&!pts)p.show(id,false);
            }
            const u64 e[]={paneTag("GPCha3"),paneTag("GPCha2"),paneTag("GPCha1")};
            entrants(p,e,T::mTagRecordGPLine_charawindow,valid,r.mCharIDs[0],r.mCharIDs[1],r.mKartID);
            p.show(paneTag("TagMark"),valid&&(r.mFlags&2));
        }
        seenCup=c;
    }
    void loadTA(){
        static_assert(sizeof(TARecord)==12,"Retail TA record name occupies bytes 4..7");
        auto id=SceneCourseSelect::mCourseData[state.course].courseID;
        char path[80];snprintf(path,sizeof path,"timg/%s_nameS.bti",ResMgr::getCrsArcName(id));
        // CourseName2D uses the archive path overload. Name lookup treats timg/ as part of the leaf.
        auto *courseArchive175=SceneFactory::ptr()->getArchive(10);
        auto n=courseArchive175?static_cast<const ResTIMG*>(courseArchive175->getResource(path)):nullptr;
        menu.set(paneTag("RecCo2"),n);ta.set(paneTag("TACoN"),n);
        for(int i=-1;i<5;++i){
            auto r=i<0?gSystemRecord.getBestLap(id):gSystemRecord.getTARecord(id,i);
            auto &p=i<0?ta:tl[i];bool valid=r&&r->isValid();
            details(p,i<0?T::mTagRecordTA_quotation:T::mTagRecordTALine_quotation,i<0?T::mTagRecordTA_characterwindow:T::mTagRecordTALine_characterwindow);
            if(i>=0){
                p.set(paneTag("TTRank"),pic(T::mBtiName_Rank[i]));
                auto source=ta.screen.search(T::mTagRecordTA_linecolor[i]),dest=p.screen.search(paneTag("TTRank"));
                if(source&&dest&&source->getTypeID()==J2DPaneType_Picture&&dest->getTypeID()==J2DPaneType_Picture){
                    J2DPicture::TCornerColor colors;static_cast<J2DPicture*>(source)->getCornerColor(colors);static_cast<J2DPicture*>(dest)->setCornerColor(colors);
                }
            }
            times(p,i<0?T::mTagRecordTA_bestlap:T::mTagRecordTALine_time,valid?r->getRaceTime().get():5999999);
            names(p,i<0?T::mTagRecordTA_name:T::mTagRecordTALine_name,valid?reinterpret_cast<const char*>(r)+4:nullptr);
            entrants(p,i<0?T::mTagRecordTA_character:T::mTagRecordTALine_character,
                       i<0?T::mTagRecordTA_characterwindow:T::mTagRecordTALine_characterwindow,
                       valid,valid?r->getCharID(0):0,valid?r->getCharID(1):0,valid?r->getKartID():0);
        }
        seenCourse=state.course;
    }
    void row(Panel &layout,Panel &line,u64 tag){
        auto p=layout.screen.search(tag);if(p)line.screen.draw(p->getTranslateX(),p->getTranslateY(),mOrtho);
    }
public:
    NativeRecords(JKRArchive *a,JKRHeap *h):Scene(a,h),heap(h){
        state.previous=(SYSTEM_GetFaderStatus()==JUTFader::Status_Out)?0:1;
        back.open(a,h,"RecordBack",true,0x1040000);menu.open(a,h,"SelectRecord");gp.open(a,h,"GPLayout");ta.open(a,h,"TALayout");
        for(auto &p:gl)p.open(a,h,"GPLine");
        for(auto &p:tl)p.open(a,h,"TALine");
        auto gb=clip(a,h,"GPLine.bck"),tb=clip(a,h,"TALine.bck");
        for(int j=0;j<4;j++)lb[0][j]=bindClip(gl[j].screen,gl[j].screen.search(paneTag("NLine")),gb);
        for(int j=0;j<5;j++)lb[1][j]=bindClip(tl[j].screen,tl[j].screen.search(paneTag("TTRank")),tb);
        // The original SceneTitleLine receives scene archive, not MenuTitleLine's general menu art.
        title.open(a,h,"record_title_line",true,0x1040000);
        auto m=clip(a,h,"SelectRecord.bck"),g=clip(a,h,"GPLayout.bck"),t=clip(a,h,"TALayout.bck");
        auto paint=clip(a,h,"SelectRecord.bpk"),brk=clip(a,h,"SelectRecord.brk"),tex=clip(a,h,"SelectRecord.btk");
        // Distinct authored detail screens: original PAL functions 801332c8 and 80133e40.
        // The outer arrows oscillate at 10..40; the selected side and title react at 50..58.
        for(unsigned side=0;side<2;side++){
            ddDetailBck[0][side]=bindClip(gp.screen,gp.screen.search(T::mTagRecordGP_cursor[side]),g);
            ddDetailBck[1][side]=bindClip(ta.screen,ta.screen.search(T::mTagRecordTA_cursor[side]),t);
            ddDetailBck[0][2+side]=bindClip(gp.screen,gp.screen.search(T::mTagRecordGP_cursor2[side]),g);
            ddDetailBck[1][2+side]=bindClip(ta.screen,ta.screen.search(T::mTagRecordTA_cursor2[side]),t);
        }
        ddDetailBck[0][4]=bindClip(gp.screen,gp.screen.search(paneTag("GDCoName")),g);
        ddDetailBck[1][4]=bindClip(ta.screen,ta.screen.search(paneTag("TACoN")),t);
        for(unsigned group=0;group<4;group++){
            Panel &p=group<2?menu:(group==2?gp:ta);
            auto color=group<2?brk:clip(a,h,group==2?"GPLayout.brk":"TALayout.brk");
            auto texture=group<2?tex:clip(a,h,group==2?"GPLayout.btk":"TALayout.btk");
            const u64 *colors=group<2?&T::mTagRecord_submenucursor3[group*2]:(group==2?T::mTagRecordGP_cursor3:T::mTagRecordTA_cursor3);
            const u64 *uv=group<2?&T::mTagRecord_submenucursor2[group*2]:(group==2?T::mTagRecordGP_cursorbtk:T::mTagRecordTA_cursorbtk);
            for(unsigned side=0;side<2;side++){
                ddCursorTev[group][side]=bindClip(p.screen,p.screen.search(colors[side]),color);
                if(auto pane=p.screen.search(uv[side])){
                    if(ddCursorTex[group])pane->setAnimation(ddCursorTex[group]);
                    else ddCursorTex[group]=bindClip(p.screen,pane,texture);
                }
            }
        }
        for(int j=0;j<6;j++)ddPressTrack[j]=bindClip(menu.screen,menu.screen.search(T::mTagRecord_submenu2[j]),m);
        for(int j=0;j<2;j++){
            sub[j]=bindClip(menu.screen,menu.screen.search(T::mTagRecord_submenu[j]),m);
            for(int k=2*j;k<2*j+2;k++)subArrows[k]=bindClip(menu.screen,menu.screen.search(T::mTagRecord_submenucursor[k]),m);
        }
        mainBck=bindClip(menu.screen,menu.screen.search(paneTag("NRecord")),m);
        for(int i=0;i<3;i++){
            cursorPaint[i]=bindClip(menu.screen,menu.screen.search(T::mTagRecord_cursor[i]),paint);
            menuBrk[i]=bindClip(menu.screen,menu.screen.search(T::mTagRecord_menu[i]),brk);
            barBrk[i]=bindClip(menu.screen,menu.screen.search(T::mTagRecord_menubar[i]),brk);
            barTex[i]=bindClip(menu.screen,menu.screen.search(T::mTagRecord_menubar[i]),tex);
            mc[i][0]=bindClip(menu.screen,menu.screen.search(T::mTagRecord_cursor[i]),m);
            mc[i][1]=bindClip(menu.screen,menu.screen.search(T::mTagRecord_menu[i]),m);
            gpBck[i]=bindClip(gp.screen,gp.screen.search(T::mTagRecordGP_all[i]),g);
            taBck[i]=bindClip(ta.screen,ta.screen.search(T::mTagRecordTA_all[i]),t);
        }
    }
    void init() override{
        zRecord248=0;state.phase=state.previous;
        if(SYSTEM_GetFaderStatus()==JUTFader::Status_Out){state.phase=state.previous=state.tick=0;SYSTEM_StartFadeIn(15);}
        state.cups=3;state.courses=12;
        if(gSystemRecord.isGameUnlocked(SystemRecord::SpecialCup)){state.cups=4;state.courses=16;}
        if(gSystemRecord.isGameUnlocked(SystemRecord::AllCupTour))state.cups=5;
        for(unsigned page=0;page<2;page++){
            ddDetailDrift[page]=10;for(auto &v:ddDetailPress[page])v=49;
        }
        for(unsigned i=0;i<4;i++){ddCursorTc[i]=0;ddCursorRc[i][0]=0;ddCursorRc[i][1]=0;}
        for(auto &v:ddPressState)v=29;
        seenCup=seenCourse=-1;head=0;for(auto &l:lines)l={-1,l.shown,0,-1.0f};menu.tick=0;for(int i=0;i<2;i++){subFrame[i]=20;subCycle[i]=40;}for(int i=0;i<3;i++){opened[i]=-1;cursor[i]=10;}
        Kart2DCommon::create(heap);
        title.show(paneTag("T_line"),true);title.show(paneTag("T_Mozi"),false);
        for(int i=1;i<=8;i++)title.show(paneTag("T_Mozi0")+i,i==6);
        if(auto a=GetGameAudioMain())a->startSequenceBgm(0x01000003);
        SequenceApp::ptr()->ready(SCENE_TITLE);
    }
    void draw() override{
        mOrtho->setPort();back.screen.draw(0,0,mOrtho);
        if(opened[0]>0){
            lcdRow=state.row;ddGroupUI=3;menu.screen.draw(0,0,mOrtho);ddGroupUI=0;
        }
        if(ddSetLCD(1)){
            back.screen.draw(0,0,mOrtho);
            if(opened[0]>0){
                DDZScope248 z(state.phase<=1?zRecord248:-1);ddGroupUI=4;menu.screen.draw(0,-38,mOrtho);ddGroupUI=0;
            }
            ddSetLCD(0);
        }
        if(opened[1]>0){
            gp.screen.draw(0,0,mOrtho);bool coop=false;
            for(int i=0;i<4;i++){auto &r=gSystemRecord.getGPRecord((ERaceGpCup)lines[0].shown,(ERaceLevel)i);coop|=r.isValid()&&(r.mFlags&2);}
            for(int i=0;i<(gSystemRecord.isGameUnlocked(SystemRecord::Mirror)?4:3);i++)row(gp,gl[i],coop?T::mTagRecordGP_linepostag[i]:T::mTagRecordGP_linepostag2[i]);
        }
        if(opened[2]>0){ta.screen.draw(0,0,mOrtho);for(int i=0;i<5;i++)row(ta,tl[i],T::mTagRecordTA_linepostag[i]);}
        title.screen.draw(0,0,mOrtho);
    }
    void calc() override{
        unsigned repeat=gGamePad1P.getRepeat();unsigned cue=ddRecordsStep(&state,gGamePad1P.getTrigger(),repeat);
        if(cue==0x2000c&&(state.phase==2||state.phase==3)){
            unsigned page=state.phase-2;ddDetailPress[page][(repeat&0x01000000)?0:1]=50;ddDetailPress[page][2]=50;
        }
        if(state.phase==1&&cue==0x2000c&&state.row>=0&&state.row<2){
            const unsigned j=3u*(unsigned)state.row;ddPressState[j]=30;
            ddPressState[j+((repeat&0x01000000)?1:2)]=30;
        }
        if(state.phase==1&&cue==0x2000c){if(state.row)lines[1].shown=state.course;else lines[0].shown=state.cup;}else if(cue==0x2000c)lines[state.phase-2].direction=(repeat&0x01000000)?-1:1;
        if(cue==1){if(SequenceApp::ptr()->ready(SCENE_TITLE)){if(auto a=GetGameAudioMain()){a->stopSequenceBgm(1);a->stopSystemSe(0x20045);}SequenceApp::ptr()->setNextScene(SCENE_TITLE);}return;}
        if(cue){menuCue(cue);if(cue==0x20004){SYSTEM_StartFadeOut(15);if(auto a=GetGameAudioMain())a->fadeOutAll(15);}}
        for(int i=0;i<3;i++){
            opened[i]=ramp(opened[i],(i==0?state.phase<=1:state.phase==i+1)?1:-1,7);
            cursor[i]=state.row==i?ramp(cursor[i],1,17):10;
            for(auto m:mc[i])if(m)m->setFrame(cursor[i]);
            if(cursorPaint[i])cursorPaint[i]->setFrame((menu.tick+1)%120);
            if(barTex[i])barTex[i]->setFrame((menu.tick+1)%120);
            if(menuBrk[i])menuBrk[i]->setFrame(state.row==i);
            if(barBrk[i])barBrk[i]->setFrame(state.row==i);
            if(i<2){
                subFrame[i]+=state.row==i?1:-1;if(subFrame[i]<20)subFrame[i]=20;if(subFrame[i]>23)subFrame[i]=23;
                if(sub[i])sub[i]->setFrame(subFrame[i]);
                if(state.row!=i||++subCycle[i]>69)subCycle[i]=40;
                for(int j=2*i;j<2*i+2;j++)if(subArrows[j])subArrows[j]->setFrame(subCycle[i]);
            }
            if(gpBck[i])gpBck[i]->setFrame(opened[1]);if(taBck[i])taBck[i]->setFrame(opened[2]);
        }
        for(unsigned page=0;page<2;page++){
            unsigned f=ddDetailDrift[page]+1;ddDetailDrift[page]=(unsigned char)(f>40?10:f);
            for(unsigned j=0;j<2;j++)if(ddDetailBck[page][j])ddDetailBck[page][j]->setFrame((float)ddDetailDrift[page]);
            for(unsigned j=0;j<3;j++){unsigned x=ddDetailPress[page][j];x=(x<50||x>=58)?49:x+1;ddDetailPress[page][j]=(unsigned char)x;
                if(ddDetailBck[page][2+j])ddDetailBck[page][2+j]->setFrame(x==49?50.f:(float)x);}
        }
        if(cue==0x2000c){
            unsigned side=(repeat&0x01000000)?0:1;
            if(state.phase==1&&state.row>=0&&state.row<2)ddCursorRc[state.row][side]=2;
            else if(state.phase==2||state.phase==3)ddCursorRc[state.phase][side]=1;
        }
        for(unsigned i=0;i<4;i++){
            bool active=i>=2||state.row==(int)i;
            unsigned t=ddCursorTc[i]+1;ddCursorTc[i]=(active&&t<120)?(unsigned char)t:0;
            if(ddCursorTex[i])ddCursorTex[i]->setFrame((float)ddCursorTc[i]);
            for(unsigned j=0;j<2;j++){
                unsigned y=ddCursorRc[i][j];
                if(i<2)y=!active?0:(y<=1||y>=19?1:y+1);
                else y=(y==0||y>=19)?0:y+1;
                ddCursorRc[i][j]=(unsigned char)y;
                if(ddCursorTev[i][j])ddCursorTev[i][j]->setFrame((float)y);
            }
        }
        for(unsigned j=0;j<6;j++){
            unsigned f=ddPressState[j];f=(f<30||f>=38)?29:f+1;ddPressState[j]=(unsigned char)f;
            if(ddPressTrack[j])ddPressTrack[j]->setFrame(f==29?30.f:(float)f);
        }
        if(state.phase<=1)ddAdvanceZ248(zRecord248);else zRecord248=0;
        if(mainBck)mainBck->setFrame(opened[0]);menu.advance(opened[0]);gp.advance(opened[1]);ta.advance(opened[2]);
        for(int i=0;i<2;i++)ddRecordsLine(&lines[i],i?state.course:state.cup,state.phase==i+2);
        if(seenCup!=lines[0].shown||cue==0x2000c)loadGP();if(seenCourse!=state.course)loadTA();
        for(int i=0;i<4;i++){if(lb[0][i])lb[0][i]->setFrame(lines[0].frame);if(gl[i].motion)gl[i].motion->setFrame(lines[0].frame);gl[i].screen.animation();}
        for(int i=0;i<5;i++){if(lb[1][i])lb[1][i]->setFrame(lines[1].frame);if(tl[i].motion)tl[i].motion->setFrame(lines[1].frame);tl[i].screen.animation();}
        head=ramp(head,state.phase==6?-1:1,14);title.advance(head);back.advance(0);
    }
};
