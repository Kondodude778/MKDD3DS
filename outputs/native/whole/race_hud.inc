// Race2D.arc belongs to the keep heap. All mutable pane references are
// replaced when J2DManager constructs the next race on the race heap.
#include "Kameda/J2DManager.h"
#include "Inagaki/GameSoundMgr.h"
#include "JSystem/J2D/J2DAnmLoader.h"
extern "C" void ddStopSlot(unsigned);
extern "C" int ddDecodeMenuClip(void *,const void *,unsigned);
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/KartChecker.h"
#include "Osako/system.h"
#include "kartLocale.h"
#include "Yamamoto/kartBody.h"
#include "Osako/ResMgr.h"
#include "Osako/Kart2DCommon.h"
#include "JSystem/J2D/J2DPicture.h"
#include "JSystem/J2D/J2DScreen.h"
#include "JSystem/JKernel/JKRFileLoader.h"
#include "Yamamoto/kartCtrl.h"
#include "Sato/ItemObjMgr.h"
#include "Sato/stMath.h"
namespace {
struct RaceDigit {
    J2DPicture *picture;
    const ResTIMG *last;
    void update(const ResTIMG *image){
        if(!picture)return;
        if(!image){picture->hide();return;}
        if(image!=last){picture->changeTexture(image,0);last=image;}
        picture->show();
    }
};
struct RaceLayout {
    J2DScreen *screen;
    J2DPane *rank[8];
    RaceDigit items[2];
    const ResTIMG *icons[31];
    RaceDigit speed[3],lap[2],clock[7];
    const ResTIMG *degrees[10];
    struct Standing {
        J2DScreen *line;
        J2DPane *anchor;
        RaceDigit face[2];
        int kart;
    } top[4];
    J2DPicture *map;
    // PAL 8014fca8. Keep roulette state with the character across swaps.
    struct Roulette {
        unsigned frame,kind,previous,interval,phase;
        float offset;
        bool active,decided;
        void settle(unsigned next){
            decided=next!=16&&(!active||frame);
            if(decided){previous=frame?kind:16;phase=0;interval=15;}
            else if(phase<interval)++phase;
            if(!active&&next!=16)phase=interval;
            frame=0;kind=next;active=next!=16;
            offset=0;
        }
        unsigned preview(int kart,u8 seat) {
            unsigned t=frame++;
            active=true;decided=false;
            interval=t<80?5:t<120?10:15;
            phase=t%interval;
            offset=t<15?-90.f+6.f*t:0.f;
            if(t%interval==0){
                unsigned avoid=t?previous:16;
                previous=t?kind:16;
                auto rnd=stGetRnd(4);
                for(int attempt=0;attempt<32;++attempt){
                    unsigned next=ItemShuffleMgr::getRndItemKindPossibilityGetting(rnd,kart,seat);
                    if(next!=avoid){kind=next;break;}
                }
            }
            return kind;
        }
    } roulette[2];

    // Release_eu 801442f0: two item windows, 39 samples including endpoints.
    // Read the layout's own transform indices, independent of the icon panes.
    struct SlotPose { float x,y,scale; } poses[2][39];
    struct Slot {
        RaceDigit outgoing;
        J2DPicture *back,*rim;
        SlotPose pos;
        float fraction;
        bool visible;
    } slots[2];
    unsigned lastRear,swapAge;
    void initSlots(JKRArchive *arc,JKRHeap *heap){
        auto raw=JKRFileLoader::getGlbResource("p1_race.bck",arc);
        unsigned size=raw?arc->getExpandedResSize(raw):0;
        void *copy=size>=64&&size<=0x100000?heap->alloc(size,4):nullptr;
        auto motion=copy&&ddDecodeMenuClip(copy,raw,size)?
            static_cast<J2DAnmTransform*>(J2DAnmLoaderDataBase::load(copy)):nullptr;
        for(unsigned i=0;i<2;i++){
            auto &s=slots[i];
            s.back=picture(Race2D::mItemExDrawTag[6*i]);
            s.rim=picture(Race2D::mItemExDrawTag[6*i+3]);
            s.outgoing.picture=picture(Race2D::mItemExTag[i+2]);
            if(!s.rim)continue;
            for(int f=0;f<=38;f++){
                if(motion&&motion->getFrameMax()>=38){
                    motion->setFrame(f);
                    s.rim->updateTransform(motion);
                }
                poses[i][f]={s.rim->getTranslateX(),s.rim->getTranslateY(),s.rim->getScaleX()};
            }
        }
        lastRear=2;
    }
    void updateSlots(int kart,unsigned rear,bool goal){
        if(rear!=lastRear){swapAge=lastRear==2?38:0;lastRear=rear;}
        else if(swapAge<38)++swapAge;
        auto sound=GetKartCtrl()->GetKartSoundMgr(kart);
        for(unsigned i=0;i<2;i++){
            auto &s=slots[i];
            auto &r=roulette[rear^i];
            // i is a role, rear^i is the owner. The new rear always
            // moves from the small pane to the large one in either direction.
            unsigned path=1-i;
            s.pos=poses[path][swapAge];
            s.visible=!goal&&r.active;
            if(!s.visible||!r.frame)ddStopSlot(i);
            if(!s.visible)continue;
            s.pos.y+=r.offset;
            s.fraction=float(r.phase)/r.interval;
            if(r.previous==16)s.outgoing.last=nullptr;
            s.outgoing.update(r.previous<31&&r.previous!=16?icons[r.previous]:nullptr);
            if(s.outgoing.picture)s.outgoing.picture->hide();
            if(items[i].picture)items[i].picture->hide();
            // PAL 8014ac0c..8014adac. Rolling is a level sound. The
            // acquired cue is an edge and does not repeat on count changes.
            if(sound&&r.frame)sound->setSe(i?0x10010:0x1000f);
            if(sound&&r.decided){
                constexpr unsigned special=(1u<<1)|(1u<<4)|(1u<<7)|(1u<<8)|(1u<<11)|(1u<<12)|
                    (1u<<14)|(1u<<17)|(1u<<19)|(1u<<21)|(1u<<26)|(1u<<27);
                sound->setSe(r.kind<31&&(special>>r.kind&1)?0x100cd:i?0x10034:0x10033);
            }
        }
    }
    void drawSlots(){
        auto paint=[](J2DPicture *p,const SlotPose &pos,float dy){
            if(!p)return;
            float w=p->getWidth()*pos.scale,h=p->getHeight()*pos.scale;
            p->updateScale(1.f);
            GXSetVtxAttrFmt(GX_VTXFMT0,GX_VA_TEX0,GX_TEX_ST,GX_U16,15);
            p->show();
            p->draw(pos.x-w*.5f,pos.y-h*.5f+dy,w,h,false,false,false);
            p->hide();
        };
        for(int j=0;j<2;j++){
            int i=slots[0].pos.scale>slots[1].pos.scale?1-j:j;
            auto &s=slots[i];
            if(!s.visible||!s.back||!s.rim||!items[i].picture)continue;
            auto &p=s.pos;
            paint(s.back,p,0);
            float w=s.back->getWidth()*p.scale,h=s.back->getHeight()*p.scale;
            float l=p.x-w*.5f,t=p.y-h*.5f;
            float top=t>0?t:0;
            if(t+h<=top||l<0)continue;
            GXSetScissor(unsigned(l),unsigned(top),unsigned(w),unsigned(t+h-top));
            float dy=items[i].picture->getHeight()*p.scale*s.fraction;
            paint(items[i].picture,p,dy-items[i].picture->getHeight()*p.scale);
            if(s.fraction<1&&s.outgoing.last)paint(s.outgoing.picture,p,dy);
            GXSetScissor(System::get2DScisX(),System::get2DScisY(),System::get2DScisW(),System::get2DScisH());
        }
        for(int j=0;j<2;j++){
            auto &s=slots[slots[0].pos.scale>slots[1].pos.scale?1-j:j];
            if(s.visible)paint(s.rim,s.pos,0);
        }
    }
    J2DPicture *chips[7];
    JUtility::TColor chipColor[7];
    unsigned meterAge,sweepTick,sweep;
    // PAL 8014a360..8014a6d4. The gauge and numeric readout use
    // different units in English. Quantize before comparing the chips.
    int meter(int kart){
        auto ctrl=GetKartCtrl();
        float raw=ctrl->GetCarSpeed(kart);
        int metric=int(raw)/2;
        bool boost=ctrl->getKartBody(kart)->mCarStatus&0x100025000ULL;
        for(int i=0;i<7;i++)if(chips[i]){
            auto color=boost?chipColor[(i+7-sweep)%7]:
                meterAge<70||metric>i*150/6/2?chipColor[i]:JUtility::TColor(128,128,128,255);
            chips[i]->setWhite(color);
        }
        if(meterAge<70)++meterAge;
        if(boost&&!(sweepTick++&1))sweep=(sweep+1)%8;
        return KartLocale::getSpeedUnit()==SpeedUnit_Impractical?int((7.f*raw/10.f)*.5f):metric;
    }

    // Do not display sample items, map markers or results from the
    // authoring layout before their respective controllers are bound.
    void selectPanes(J2DPane *parent){
        for(auto p=parent->getFirstChildPane();p;p=p->getNextChildPane()){
            if(p->getTypeID()==J2DPaneType_Picture){
                u64 tag=p->mTag;
                bool keep=false;
                for(int i=0;i<11;i++)keep|=tag==Race2D::mSpeedDrawTag[i];
                for(int i=0;i<4;i++)keep|=tag==Race2D::mLapTag[i];
                for(int i=0;i<10;i++)keep|=tag==Race2D::mTimeDrawTag[i];
                for(int i=0;i<8;i++)keep|=tag==Race2D::mRankTag[i];
                if(keep)p->show();else p->hide();
            }
            selectPanes(p);
        }
    }
    J2DPicture *picture(u64 tag){
        auto p=screen->search(tag);
        return p&&p->getTypeID()==J2DPaneType_Picture?static_cast<J2DPicture*>(p):nullptr;
    }
};
RaceLayout raceLayout;
}
Race2D::Race2D(JKRHeap *heap){
    mThis=this;init();
    auto &h=raceLayout;h=RaceLayout{};
    if(RCMGetManager()->getConsoleNumber()!=1||RCMGetManager()->isRaceModeMiniGame())return;
    auto arc=J2DManager::getManager()->getArchive();
    auto screen=new(heap,0) J2DScreen();
    if(!arc||!screen||!screen->set("p1_race.blo",0x40000,arc))return;
    h.screen=screen;h.selectPanes(screen);
    h.map=h.picture(0x636f75727365ULL);
    if(h.map){
        auto tex=(const ResTIMG*)ResMgr::getPtr(ResMgr::mcCourseMapBti);
        if(tex){h.map->changeTexture(tex,0);h.map->show();}
        else h.map=nullptr;
    }

    for(int i=0;i<4;i++){
        auto &row=h.top[i];row.kart=-1;
        row.anchor=screen->search(0x43495f3031ULL+i);
        auto line=new(heap,0) J2DScreen();
        if(!row.anchor||!line||!line->set("characterindication.blo",0x40000,arc))continue;
        row.line=line;
        for(int j=0;j<2;j++){
            auto p=line->search(0x633132ULL-j);
            if(p&&p->getTypeID()==J2DPaneType_Picture)row.face[j].picture=static_cast<J2DPicture*>(p);
        }
        auto num=line->search(0x706f736331ULL);
        if(num&&num->getTypeID()==J2DPaneType_Picture)
            static_cast<J2DPicture*>(num)->changeTexture(Kart2DCommon::ptr()->getNumberTexture(Kart2DCommon::NumberTextureID(i+1)),0);
    }
    for(int i=0;i<2;i++)h.items[i].picture=h.picture(mItemExTag[i]);
    h.initSlots(arc,heap);
    for(int i=0;i<31;i++)h.icons[i]=(const ResTIMG*)JKRFileLoader::getGlbResource(mItemName[i],arc);
    for(int i=0;i<8;i++)h.rank[i]=screen->search(mRankTag[i]);
    for(int i=0;i<10;i++)h.degrees[i]=(const ResTIMG*)JKRFileLoader::getGlbResource(mSpeedName[i],arc);
    for(int i=0;i<7;i++){
        h.chips[i]=h.picture(mSpeedChipTag[i]);
        if(h.chips[i])h.chipColor[i]=h.chips[i]->getWhite();
    }
    for(int i=0;i<3;i++)h.speed[i].picture=h.picture(mSpeedTag[2-i]);
    h.lap[0].picture=h.picture(mLapTag[1]);h.lap[1].picture=h.picture(mLapTag[3]);
    const int indices[]={9,8,7,5,4,2,1};
    for(int i=0;i<7;i++)h.clock[i].picture=h.picture(mTimeDrawTag[indices[i]]);
}
void Race2D::init(){
    ddStopSlot(0);ddStopSlot(1);
    for(auto &roll:raceLayout.roulette)roll={};
    raceLayout.lastRear=2;
    raceLayout.meterAge=raceLayout.sweepTick=raceLayout.sweep=0;
    mDrawFlag=true;mHideFrame=0;mIsEndBombDemo=false;
}
void Race2D::calc(){
    if(mHideFrame){ddStopSlot(0);ddStopSlot(1);if(mHideFrame<60)++mHideFrame;}
    auto &h=raceLayout;auto mgr=RCMGetManager();
    if(!h.screen||!(GETJ2DManager()->isStartGo321()||mgr->isAbleStart())||mHideFrame)return;
    int kart=mgr->getTargetKartNo(0);
    if(kart<0||kart>=mgr->getKartNumber())return;
    auto checker=mgr->getKartChecker(kart);
    auto common=Kart2DCommon::ptr();
    if(!checker||!common)return;
    auto digit=[&](int n){return common->getNumberTexture(Kart2DCommon::NumberTextureID(n%10));};
    if(auto items=GetItemObjMgr()){
        int rear=ItemObjMgr::getNowTandemDriverNum(kart)&1;
        for(int i=0;i<2;i++){
            auto item=items->getKartEquipItem(kart,rear^i);
            unsigned kind=item?item->getKind():16;
            auto &roll=h.roulette[rear^i];
            bool rolling=!item&&items->IsRollingSlot(kart,u8(rear^i));
            if(rolling){
                kind=roll.preview(kart,rear^i);
            }
            if(item&&kind>=17&&kind<=19){
                int count=item->getSuccessionItemNum();
                if(count==2)kind+=6;
                else if(count==1)kind+=11;
                else if(count<=0)kind=16;
            }else if(kind==21||kind==9||kind==11){
                auto id=mgr->getKartInfo(kart)->getDriverCharID(rear^i);
                if(kind==11&&id==BIRDO)kind=27;
                else if(kind!=11&&id==LUIGI)kind=26;
            }
            if(rolling)roll.kind=kind;
            else roll.settle(kind);
            h.items[i].update(kind<31&&kind!=16?h.icons[kind]:nullptr);
            if(h.items[i].picture)h.items[i].picture->hide();
        }
        h.updateSlots(kart,rear,checker->isGoal());
    }
    for(int i=0;i<4;i++){
        auto &row=h.top[i];
        if(!row.line)continue;
        int index=mgr->searchNRankKart(i+1);
        if(index<0||index>=mgr->getKartNumber()){row.kart=-1;continue;}
        row.kart=index;
        for(int j=0;j<2;j++){
            int id=mgr->getKartInfo(index)->getDriverCharID(j);
            row.face[j].update(id>0&&id<cCharIDMax?common->mCharIconTex[id-1]:nullptr);
        }
    }
    int rank=checker->getRank();
    for(int i=0;i<8;i++)if(h.rank[i]){
        if(rank==i+1)h.rank[i]->show();else h.rank[i]->hide();
    }
    int total=mgr->getTotalLapNumberForDisplay(),lap=checker->getLap()+1;
    if(lap<1)lap=1;
    if(lap>total)lap=total;
    h.lap[0].update(lap>0?digit(lap):nullptr);
    h.lap[1].update(total>0?digit(total):nullptr);
    int speed=h.meter(kart);
    if(speed<0)speed=0;
    for(int i=0;i<3;i++,speed/=10)h.speed[i].update(i&&!speed?nullptr:h.degrees[speed%10]);
    auto &time=checker->getTotalTime();
    int ms=time.isAvailable()?time.get():0;
    if(ms<0)ms=0;
    int clock=ms/60000*100000+ms%60000;
    for(int i=0;i<7;i++,clock/=10)h.clock[i].update(digit(clock));
}
void Race2D::draw(){
    auto mgr=RCMGetManager();
    if(!raceLayout.screen||!mDrawFlag||mHideFrame||!(GETJ2DManager()->isStartGo321()||mgr->isAbleStart())||
        mgr->isReplayMode()||mgr->mRaceInfo->isWaitDemo())return;
    auto ctx=System::getJ2DOrtho();
    ctx->setPort();raceLayout.screen->draw(0,0,ctx);
    raceLayout.drawSlots();
    for(auto &row:raceLayout.top)if(row.line&&row.kart>=0)
        row.line->draw(row.anchor->getTranslateX(),row.anchor->getTranslateY(),ctx);
}
