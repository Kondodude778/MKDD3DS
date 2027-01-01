// PAL awards and ending layouts. Runtime data belongs to the race heap.
#include "Osako/Award2D.h"
#include "Osako/SystemFile.h"
#include "Inagaki/GameAudioMain.h"
extern "C" int ddDecodeMenuClip(void *,const void *,unsigned);
#include "Kawano/StaffRoll2D.h"
#include "Shiraiwa/Objects/MapObjAward.h"
#include "JSystem/J2D/J2DAnmLoader.h"
#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/J3D/J3DModelLoader.h"
#include "Osako/ResMgr.h"
#include "Osako/system.h"
#include "Osako/NameEntryHelper.h"
#include "Osako/Kart2DCommon.h"
#include "Kameda/SequenceInfo.h"
#include "Kameda/ReadPrintMessage.h"
#include "Kaneshige/RaceMgr.h"
#include "Kaneshige/SimpleDrawer.h"
#include "Sato/ObjUtility.h"
#include "Sato/JPEffectMgr.h"
#include <stdio.h>

namespace {
template <class T> T *state(const u8 *buf) {
    T *p;
    __builtin_memcpy(&p, buf, sizeof p);
    return p;
}
u64 tag(const char *s) {
    u64 t = 0;
    while (*s) t = t << 8 | u8(*s++);
    return t;
}

struct Layout {
    J2DScreen *screen;
    J2DAnmBase *tracks[3];
    void load(JKRHeap *heap, JKRArchive *arc, const char *base, void **clips) {
        if (!arc) return;
        char path[48];
        snprintf(path, sizeof path, "%s.blo", base);
        J2DScreen *s = new(heap, 0) J2DScreen;
        if (!s || !s->setPriority(path, 0x40000, arc)) return;
        screen = s;
        const char *ext[] = {"bck", "btk", "brk"};
        for (int i = 0; i < 3; ++i) {
            snprintf(path, sizeof path, "%s.%s", base, ext[i]);
            if (void *resource = JKRGetNameResource(path, arc)) {
                unsigned bytes=arc->getExpandedResSize(resource);
                void *copy=bytes>=64&&bytes<=0x1000000?heap->alloc(bytes,4):nullptr;
                if(copy&&ddDecodeMenuClip(copy,resource,bytes)){
                    clips[i]=copy;
                    tracks[i]=J2DAnmLoaderDataBase::load(copy);
                    if(tracks[i]){tracks[i]->searchUpdateMaterialID(screen);screen->setAnimation(tracks[i]);}
                }else if(copy)heap->free(copy);
            }
        }
    }
    J2DPane *find(const char *name) { return screen ? screen->search(tag(name)) : nullptr; }
    void draw() {
        if (screen) screen->draw(0, 0, System::getJ2DOrtho());
    }
};
// PAL mTag_textbox/mName_jpa (all present pane/effect IDs agree), mTag_exitbox.
static const char*const staffText[24][15]={
    {"T_010",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_020","T_021",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_030","T_031","T_032","T_033","T_034",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_040","T_041",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_050","T_051","T_052","T_053","T_054","T_055",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_060","T_061",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_070","T_071","T_072","T_073","T_074","T_075","T_076",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_080","T_081","T_082","T_083",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_090","T_091","T_092","T_093","T_094",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_100","T_101","T_102","T_103","T_104","T_105","T_106","T_107",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_110","T_111","T_112","T_113","T_114","T_115","T_116","T_117",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_120","T_121","T_122","T_123","T_124","T_125","T_126",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_130","T_131","T_132","T_133","T_134","T_135",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_14A0","T_14A1","T_14A2","T_14A3","T_14A4","T_14A5","T_14A6","T_14A7",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_15A0","T_15A1","T_15A2","T_15A3",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_16A0","T_16A1","T_16A2","T_16A3","T_16A4","T_16A5","T_16A6","T_16A7",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_17A0","T_17A1","T_17A2","T_17A3","T_17A4","T_17A5",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_14B00","T_14B01","T_14B02","T_14B03","T_14B04","T_14B05","T_14B06","T_14B07","T_14B08","T_14B09","T_14B10","T_14B11",nullptr,nullptr,nullptr},
    {"T_15B00","T_15B01","T_15B02","T_15B03","T_15B04","T_15B05","T_15B06","T_15B07","T_15B08","T_15B09","T_15B10","T_15B11","T_15B12","T_15B13",nullptr},
    {"T_16B0","T_16B1","T_16B2","T_16B3","T_16B4","T_16B5","T_16B6","T_16B7",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_17B0","T_17B1","T_17B2","T_17B3","T_17B4","T_17B5","T_17B6",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_16C0","T_16C1","T_16C2","T_16C3","T_16C4","T_16C5","T_16C6","T_16C7",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"T_17C00","T_17C01","T_17C02","T_17C03","T_17C04","T_17C05","T_17C06","T_17C07","T_17C08","T_17C09","T_17C10","T_17C11","T_17C12","T_17C13","T_17C14"},
    {"T_180",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr}};
static const char*const staffMasks[24][8]={
    {"m_010",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"m_030","m_031","m_032","m_033","m_034",nullptr,nullptr,nullptr},
    {"m_040","m_041",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"m_050","m_051","m_052","m_053","m_054","m_055",nullptr,nullptr},
    {"m_060","m_061",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"m_080","m_081","m_082","m_083",nullptr,nullptr,nullptr,nullptr},
    {"m_090","m_091","m_092","m_093","m_094",nullptr,nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {"m_110","m_111","m_112","m_113","m_114","m_115","m_116","m_117"},
    {"m_120","m_121","m_122","m_123","m_124","m_125","m_126",nullptr},
    {"m_130","m_131","m_132","m_133","m_134","m_135",nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr},
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr}};
static const char*const staffNames[]={"StaffRoll_01","StaffRoll_02","StaffRoll_03","StaffRoll_04","StaffRoll_05","StaffRoll_06","StaffRoll_07","StaffRoll_08","StaffRoll_09","StaffRoll_10","StaffRoll_11","StaffRoll_12","StaffRoll_13","StaffRoll_14A","StaffRoll_15A","StaffRoll_16A","StaffRoll_17A","StaffRoll_14B","StaffRoll_15B","StaffRoll_16B","StaffRoll_17B","StaffRoll_16C","StaffRoll_17C","StaffRoll_18"};
static int sceneId(int p,int v){static constexpr unsigned cross[3][4]={{13,14,15,16},{17,18,19,20},{17,18,21,22}};return p<13?p:p<17?cross[v>=0&&v<3?v:0][p-13]:23;}
struct StaffPage : Layout {
    struct Line {J2DTextBox *pane;J2DAnmBase *mat;float x,y;};
    Line lines[15];J2DPicture *masks[8];
    int index;
    void *decoded(JKRHeap *heap,JKRArchive *arc,const char *stem,const char *ext){
        char path[48];snprintf(path,sizeof path,"%s.%s",stem,ext);void*raw=JKRGetNameResource(path,arc);
        if(!raw)return nullptr;unsigned len=arc->getExpandedResSize(raw);
        if(len<64||len>0x1000000)return nullptr;auto copy=heap->alloc(len,4);
        if(!copy)return nullptr;if(ddDecodeMenuClip(copy,raw,len))return copy;heap->free(copy);return nullptr;
    }
    void prepare(JKRHeap *heap,JKRArchive *arc,const char*stem,int id,bool final,bool special){
        index=id;auto scr=new(heap,0) J2DScreen;if(!scr)return;char file[48];snprintf(file,sizeof file,"%s.blo",stem);
        if(!scr->setPriority(file,0x40000,arc))return;screen=scr;if(!final)screen->setScissor(true);
        if(auto dat=decoded(heap,arc,stem,"bck"))if(auto anim=J2DAnmLoaderDataBase::load(dat)){
            tracks[0]=anim;screen->setAnimation(static_cast<J2DAnmTransform*>(anim));}
        if(final){
            if(auto dat=decoded(heap,arc,stem,"bpk"))if(auto anim=J2DAnmLoaderDataBase::load(dat)){
                tracks[1]=anim;anim->searchUpdateMaterialID(screen);screen->setAnimation(static_cast<J2DAnmColor*>(anim));}
            if(special)if(auto dat=decoded(heap,arc,stem,"brk"))if(auto anim=J2DAnmLoaderDataBase::load(dat)){
                tracks[2]=anim;anim->searchUpdateMaterialID(screen);screen->setAnimation(static_cast<J2DAnmTevRegKey*>(anim));}
            return;
        }
        auto brk=decoded(heap,arc,stem,"brk");
        for(int i=0;i<15;++i)if(staffText[id][i]){
            auto &l=lines[i];l.pane=static_cast<J2DTextBox*>(find(staffText[id][i]));if(!l.pane)continue;
            if(brk)if(auto anim=J2DAnmLoaderDataBase::load(brk)){
                l.mat=anim;anim->searchUpdateMaterialID(screen);l.pane->setAnimation(static_cast<J2DAnmTevRegKey*>(anim));
                l.x=l.pane->getTranslateX();l.y=l.pane->getTranslateY();if(auto parent=l.pane->getParentPane()){l.x+=parent->getTranslateX();l.y+=parent->getTranslateY();}
            }
        }
    }
    void animate(int t){
        if(!screen)return;
        for(auto tr:tracks)if(tr)tr->setFrame(t);
        for(auto &l:lines)if(l.pane){l.pane->animationTransform();if(l.mat)l.mat->setFrame(t);}
        screen->animation();
    }
    void show(bool v){if(screen){if(v)screen->show();else screen->hide();}}

    int frame;
    ExitBoxInfo boxes[8];
    int count;
    void localize(void *bmg,void *bmc, const char *pane, int id) {
        J2DTextBox *text = static_cast<J2DTextBox *>(find(pane));
        if (!text || !bmg) return;
        char *message = ReadPrintMessage::getMessage(bmg, id);
        if (!message) return;
        J2DTextBox::TFontSize size;
        text->getFontSize(size);
        // PAL 801CB078, 801CB1D0, 801CB518: INF1 rate/spacing and color table
        // are per message. The 32-byte destination is also the original limit.
        const unsigned rate=ReadPrintMessage::getRate(bmg,id);
        text->setFontSize(size.x*rate/100.f,size.y*rate/100.f);text->getFontSize(size);
        // PAL: opening uses the INF1 setting, the two staff names use 1/0, and the closing message uses 0.
        text->setCharSpace(id==0?float(ReadPrintMessage::getCharSpace(bmg,id)):(id==1?1.f:0.f));
        char buf[32]={};ReadPrintMessage::tagCnv(message,bmc,size,sizeof buf,buf);
        // PAL reserves exactly 32 bytes, then copies the bounded tag-conversion output.
        // J2DTextBox::setString in this port copies its string (it does not expand printf varargs).
        text->setString((s16)sizeof buf,buf);
    }
};
struct Credits { StaffPage pages[19]; int terminalMode,frameCounter; };
}

void ExitBoxInfo::setBox(J2DPicture *p) {
    // Bounds are captured by calc() on the third draw/calc cycle, not guessed.
    mBox.set(0.f,0.f,0.f,0.f);
    mDir = p->mBasePosition % 3 != 0;
}

StaffRoll2D::StaffRoll2D(JKRHeap *heap, Language lang, VideoMode mode, int ending) {
    auto *c = new(heap, 0) Credits();
    __builtin_memcpy(_0, &c, sizeof c);
    if (!c) return;
    reset();
    auto *course = ResMgr::getArchive(ResMgr::mcArcCourse);
    void *data = course ? JKRGetNameResource("staffroll2d.arc", course) : nullptr;
    auto *arc = data ? JKRMountArchive(data, heap, JKRArchive::MOUNT_DIRECTION_HEAD) : nullptr;
    if (!arc) return;
    void *bmg = ResMgr::getArchive(ResMgr::mcArcSystem) ? ResMgr::getPtr(ResMgr::mcStaffRoll) : nullptr;
    void *bmc=ResMgr::getArchive(ResMgr::mcArcSystem)?ResMgr::getPtr(ResMgr::mcColor):nullptr;
    int version = mode == VideoMode_PAL ? 2 : lang == ENGLISH ? 1 : 0;
    for(int i=0;i<19;++i){
        StaffPage &p=c->pages[i];int id=i==18?0:sceneId(i,version);
        p.prepare(heap,arc,i==18?(ending?"StaffRoll_19":"StaffRoll_19N"):staffNames[id],id,i==18,ending!=0);
        if (!p.screen) continue;
        if(i==0&&lang==ITALIAN)p.localize(bmg,bmc, "T_010", 0);
        if (i == 16 && version == 2) {
            p.localize(bmg,bmc, "T_17C03", 1);
            p.localize(bmg,bmc, "T_17C05", 2);
        }
        if (i == 18) p.localize(bmg,bmc, ending ? "T_19" : "T_19N0", 3);
        if(i<18)for(int j=0;j<8;++j)if(auto key=staffMasks[id][j]){
            auto pic=static_cast<J2DPicture*>(p.find(key));if(!pic)continue;
            p.masks[j]=pic;p.boxes[j].setBox(pic);++p.count;pic->hide();
        }
    }
}
void StaffRoll2D::init() { reset(); }
void StaffRoll2D::reset(){
    if(auto c=state<Credits>(_0)){for(auto &p:c->pages)p.frame=-1;c->terminalMode=0;}
}
void StaffRoll2D::start(int i){
    auto c=state<Credits>(_0);if(!c)return;
    if(i==19||i==20){c->terminalMode=i-18;return;}
    if(i<0||i>=18)return;auto &p=c->pages[i];p.frame=0;
    if(i!=17)if(auto fx=GetJPAMgr())for(int j=0;j<15;++j)if(p.lines[j].pane){
        JGeometry::TVec3f pos;pos.set(p.lines[j].x,p.lines[j].y,0.f);
        fx->createEmt2D(staffText[p.index][j],pos);
    }
}
void StaffRoll2D::calc(){
    auto c=state<Credits>(_0);if(!c)return;auto &last=c->pages[18];
    if(c->terminalMode){
        for(int i=0;i<18;++i)c->pages[i].show(false);
        last.show(true);if(last.frame<100)++last.frame;last.animate(last.frame);
    }else{
        last.show(false);
        for(int i=0;i<18;++i){auto &p=c->pages[i];p.show(p.frame>=0);
            if(p.frame>=0){if(++p.frame>=700)p.frame=-1;p.animate(p.frame<0?0:p.frame);}
        }
    }
    if(c->frameCounter<4)++c->frameCounter;
    if(c->frameCounter==3)for(int i=0;i<18;++i)for(int j=0;j<8;++j)if(auto mask=c->pages[i].masks[j])
        c->pages[i].boxes[j].getBox()=mask->getGlobalBounds();
}
void StaffRoll2D::draw(){
    if(auto c=state<Credits>(_0)){
        // PAL 801CB75C..76C resets the projection once for all pages.
        if(auto ctx=System::getJ2DOrtho())ctx->setPort();
        for(auto &p:c->pages)p.draw();
    }
}
int StaffRoll2D::getExitBoxNum(int scene) {
    auto *c = state<Credits>(_0);
    return c && unsigned(scene) < 18 ? c->pages[scene].count : 0;
}
ExitBoxInfo *StaffRoll2D::getExitBoxInfoPtr(int scene, int i) {
    return i >= 0 && i < getExitBoxNum(scene) ? &state<Credits>(_0)->pages[scene].boxes[i] : nullptr;
}

namespace {
struct Award : Layout {
    ERaceGpCup cup;
    ERaceLevel level;
    GPRecord record;
    char name[4];
    JUTGamePad *pad;
    NameEntryHelper *edit;
    int frame, effect, reveal;
    ExModel *trophy, *box;
    J2DAnmBase *sparkle = nullptr, *ok[3]{};
    int okMode=0, okFrame=0, okLoop=0;

    // The panel, nine Ef panes and prompt share decoded clip data, but
    // have separate J2D controllers (PAL 801DF214..801DF354, 801DF914).
    void bindAwardClips(void **clips) {
        if (!screen) return;
        if (clips[0]) sparkle=J2DAnmLoaderDataBase::load(clips[0]);
        if (sparkle) for (int i=0;i<9;i++) {
            char id[]="Ef0"; id[2]+=i;
            if (auto p=find(id)) p->setAnimation(static_cast<J2DAnmTransform*>(sparkle));
        }
        if (auto p=find("OK_wb11")) {
            for (int i=0;i<3;i++) if (clips[i]) {
                ok[i]=J2DAnmLoaderDataBase::load(clips[i]);
                if (i && ok[i]) ok[i]->searchUpdateMaterialID(screen);
            }
            if (ok[0]) p->setAnimation(static_cast<J2DAnmTransform*>(ok[0]));
            if (ok[1]) p->setAnimation(static_cast<J2DAnmTextureSRTKey*>(ok[1]));
            if (ok[2]) p->setAnimation(static_cast<J2DAnmTevRegKey*>(ok[2]));
        }
    }
    void okIn() { okFrame=180; okLoop=0; okMode=1; }
    void okOut() { okFrame=194; okMode=3; }
    void stepPrompt() {
        if (!okMode) return;
        if (ok[0]) ok[0]->setFrame(okFrame);
        if (ok[1]) ok[1]->setFrame(okLoop);
        if (ok[2]) ok[2]->setFrame(okLoop);
        if (++okLoop>=120) okLoop=0;
        if (okMode==1 && ++okFrame>=195) okMode=2;
        else if (okMode==3 && --okFrame<180) okMode=0;
    }

    void show(const char *id, bool on) {
        if (auto *pane = find(id)) {
            if (on) pane->show();
            else pane->hide();
        }
    }
    void image(const char *id, ResTIMG *img) {
        auto *pic = static_cast<J2DPicture *>(find(id));
        if (pic && img) pic->changeTexture(img, 0);
    }
    void digits(const char *prefix, int first, int count, int value, bool zero, bool minus) {
        J2DPicture *panes[7];
        for (int i = 0; i < count; ++i) {
            char id[12];
            snprintf(id, sizeof id, "%s%d", prefix, i+first);
            panes[i] = static_cast<J2DPicture *>(find(id));
            if (!panes[i]) return;
        }
        Kart2DCommon::ptr()->changeNumberTexture(value, panes, count, zero, minus);
    }
    void configure(JKRHeap *heap, JKRArchive *arc) {
        auto &s = gSequenceInfo;
        unsigned player = s._354 == 1 || s._318[0]._14 < s._318[1]._14 ? 0 : 1;
        auto &info = s._318[player];
        cup = ERaceGpCup(s.mMapInfo.cup);
        level = s.mLevel;
        pad = info._18 ? info._18 : gpaGamePad[0];
        __builtin_memcpy(name, gSystemRecord.mDefaultName, 3);
        int rank = info._14;
        int points = s.mRankPoint[player];
        record.set(info._0[0], info._0[1], info._8, level, rank, points, info._C[0], name, info.mTime);
        bool valid = unsigned(cup) < CUP_MAX && unsigned(level) < LVL_MAX;
        bool improved = false;
        if (valid && unsigned(rank) < 3 && record.isValid()) {
            const GPRecord &old = gSystemRecord.getGPRecord(cup, level);
            improved = !old.isValid() || rank < old.mRank ||
                (rank == old.mRank && (points > old.mPoints ||
                 (points == old.mPoints && info.mTime.get() < old.mTotalTime.get())));
        }
        if (!screen) return;
        show("NRemove", false);
        if (rank >= 3) image("CongM", static_cast<ResTIMG *>(JKRGetNameResource("GoTrophy.bti", arc)));
        if (auto *race = ResMgr::getArchive(ResMgr::mcArcRace2D))
            image("OK_wb11", static_cast<ResTIMG *>(race->getResource("timg/white.bti")));
        if (auto *loc = ResMgr::getArchive(ResMgr::mcArcMRAMLoc)) {
            image("timet1", static_cast<ResTIMG *>(loc->getResource("timg/MarioFontColon2.bti")));
            image("timet2", static_cast<ResTIMG *>(loc->getResource("timg/MarioFontColon1.bti")));
        }
        for (int i = 0; i < 8; ++i) {
            char id[] = "pos1";
            id[3] += i;
            show(id, rank == i);
        }
        if (auto *k = Kart2DCommon::ptr()) {
            // PAL 801df914..801dfa2c: overwrite the layout placeholder images.
            // These original Race2D textures are already resident in Kart2DCommon.
            for (unsigned i=0;i<9;i++) { char n[]="Ef0";n[2]+=i;image(n,k->mPartName[2]); }
            for (unsigned i=0;i<2;i++) { char n[]="NEUnder1";n[7]+=i;image(n,k->mPartName[3]); }
            for (unsigned i=0;i<3;i++) { char n[]="ChaW0";n[4]+=i;image(n,k->mPartName[1]); }
            image("PointM", k->mPartsLocName[0]);
            if (unsigned(rank) < 8) {
                char position[] = "pos1";
                position[3] += rank;
                image(position, k->mPosImg[rank]);
            }
            if (valid) {
                image("CupPict", k->getCupIconTexture(cup));
                image("CupName", k->getCupNameTexture(cup));
                char power[] = "power_mozi.1.bti";
                power[11] += level;
                image("Pow", static_cast<ResTIMG *>(JKRGetNameResource(power, arc)));
            }
            if (record.isValid()) {
                image("Cha0", k->mKartIconTex[info._8]);
                image("Cha1", k->mCharIconTex[info._0[1]-1]);
                image("Cha2", k->mCharIconTex[info._0[0]-1]);
            }
            int ms = info.mTime.get();
            bool invalid = ms < 0 || ms >= 5999999;
            if (invalid) ms = 0;
            digits("timeN", 0, 3, ms % 1000, true, invalid);
            digits("timeN", 3, 2, ms / 1000 % 60, true, invalid);
            digits("timeN", 5, 2, ms / 60000, false, invalid);
            digits("Point", 1, 3, points, false, false);
        }
        J2DPane *slots[] = {find("NSlot1"), find("NSlot2"), find("NSlot3")};
        if (improved && pad && slots[0] && slots[1] && slots[2] && Kart2DCommon::ptr() &&
            ResMgr::getArchive(ResMgr::mcArcRace2D))
            edit = new(heap, 0) NameEntryHelper(slots, name, heap, pad, false);
        show("NNEUnder", edit != nullptr);
    }
};
}

TAwardCupSupervisor *TMapObjAwardCup::sSupervisor;
TAwardItemBoxSupervisor *TMapObjAwardItemBox::sSupervisor;
void ddEnsurePodiumSupervisors();

Award2D::Award2D(JKRHeap *heap) {
    still();
    ddEnsurePodiumSupervisors();
    auto *a = new(heap, 0) Award();
    __builtin_memcpy(_00, &a, sizeof a);
    if (!a) return;
    auto *arc = ResMgr::getArchive(ResMgr::mcArcAward2D);
    void *clips[3]{};
    a->load(heap, arc, "award2d", clips);
    a->bindAwardClips(clips);
    a->configure(heap, arc);

}

void Award2D::calc() {
    auto *a = state<Award>(_00);
    if (!a) { if (_10) _10 = 6; return; }
    if (!_10) return;
    bool accept = a->pad && a->pad->testTrigger(JUTGamePad::A);
    switch (_10) {
    case 1:
        if(auto audio=GetGameAudioMain())audio->startSystemSe(0x2005c);
        a->frame = a->effect = 0;
        if (a->edit) a->edit->init(a->name);
        _10 = 2;
        // Original PAL 801DFB4C falls straight into status 2 (no idle tick).
        [[fallthrough]];
    case 2:
        if(gSequenceInfo._35c)gSystemFile._6024=1;
        if (!a->edit && a->frame >= 120) _10 = 3;
        else if (a->frame >= 163) { a->edit->startEdit(); _10 = 4; }
        // 801DFBB4 samples before increment and holds the last shown frame.
        for (auto *track : a->tracks) if(track) track->setFrame(a->frame);
        ++a->frame;break;
    case 3:
        if (accept || !a->pad) _10 = 6;
        break;
    case 4:
        if (a->edit->mAction == 3) { _10 = 5; a->okIn(); }
        break;
    case 5:
        if (accept) {
            if(auto audio=GetGameAudioMain())audio->startSystemSe(0x20002);
            a->record.setName(a->name);
            gSystemRecord.setGPRecord(a->cup, a->level, a->record);
            gSystemRecord.setDefaultName(a->name);
            // Retail 801DFCCC..801DFD2C defers the coherent save across a
            // credits transition, otherwise immediately marks the record dirty.
            if(gSequenceInfo._35e||gSequenceInfo._35f){gSequenceInfo._360=1;gSystemFile._6024=0;}
            else gSystemFile._6024=1;
            _10 = 6; a->okOut();
        } else if (a->pad->testTrigger(JUTGamePad::B)) {
            if(auto audio=GetGameAudioMain())audio->startSystemSe(0x20005);
            a->edit->startEdit(); a->okOut();
            _10 = 4;
        }
        break;
    }
    if (a->sparkle) a->sparkle->setFrame(a->effect);
    if (++a->effect>=300) a->effect=110;
    if (a->edit) a->edit->calc();
    a->stepPrompt();
    if (a->screen) a->screen->animation();
}
void Award2D::draw() {
    auto *a = state<Award>(_00);
    if (!a || !_10) return;
    // PAL 801DFE0C..20 restores the ortho port before the award and name entry.
    if(auto ctx=System::getJ2DOrtho())ctx->setPort();
    a->draw();
    if (a->edit) a->edit->draw(System::getJ2DOrtho());
}
