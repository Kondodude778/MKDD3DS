// PAL awards and ending layouts. Runtime data belongs to the race heap.
#include "Osako/Award2D.h"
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
    void load(JKRHeap *heap, JKRArchive *arc, const char *base, bool final = false) {
        if (!arc) return;
        char path[48];
        snprintf(path, sizeof path, "%s.blo", base);
        J2DScreen *s = new(heap, 0) J2DScreen;
        if (!s || !s->setPriority(path, 0x40000, arc)) return;
        screen = s;
        const char *ext[] = {"bck", "brk", final ? "bpk" : "btk"};
        for (int i = 0; i < 3; ++i) {
            snprintf(path, sizeof path, "%s.%s", base, ext[i]);
            if (void *resource = JKRGetNameResource(path, arc)) {
                tracks[i] = J2DAnmLoaderDataBase::load(resource);
                if (tracks[i]) screen->setAnimation(tracks[i]);
            }
        }
    }
    J2DPane *find(const char *name) { return screen ? screen->search(tag(name)) : nullptr; }
    void play(int frame, int effect) {
        if (!screen) return;
        for (int i = 0; i < 3; ++i) if (tracks[i]) {
            int f = i ? effect : frame;
            int limit = tracks[i]->getFrameMax();
            tracks[i]->setFrame(f > limit ? limit : f);
        }
        screen->animation();
    }
    void draw() {
        if (screen) screen->draw(0, 0, System::getJ2DOrtho());
    }
};
struct StaffPage : Layout {
    int frame;
    ExitBoxInfo boxes[8];
    int count;
    void localize(void *bmg, const char *pane, int id) {
        J2DTextBox *text = static_cast<J2DTextBox *>(find(pane));
        if (!text || !bmg) return;
        char *message = ReadPrintMessage::getMessage(bmg, id);
        if (!message) return;
        J2DTextBox::TFontSize size;
        text->getFontSize(size);
        char buf[512] = {};
        ReadPrintMessage::tagCnv(message, nullptr, size, sizeof buf, buf);
        if (*buf) text->setString(buf);
    }
};
struct Credits { StaffPage pages[19]; };
}

void ExitBoxInfo::setBox(J2DPicture *p) {
    // J2D populates mGlobalBounds only on draw. DemoTimeKeeper needs the
    // masks before the first draw, so accumulate the same parent offsets.
    mBox = p->mBounds;
    for (J2DPane *it = p; it; it = it->getParentPane())
        mBox.addPos(it->getTranslateX(), it->getTranslateY());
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
    int version = mode == VideoMode_PAL ? 2 : lang == ENGLISH ? 1 : 0;
    const char *alternate[3][4] = {
        {"14a","15a","16a","17a"}, {"14b","15b","16b","17b"}, {"14b","15b","16c","17c"}
    };
    for (int i = 0; i < 19; ++i) {
        StaffPage &p = c->pages[i];
        char name[32];
        if (i == 18) snprintf(name, sizeof name, "staffroll_%s", ending ? "19" : "19n");
        else if (i >= 13 && i <= 16) snprintf(name, sizeof name, "staffroll_%s", alternate[version][i-13]);
        else snprintf(name, sizeof name, "staffroll_%02d", i+1);
        p.load(heap, arc, name, i == 18);
        if (!p.screen) continue;
        if (i == 0) p.localize(bmg, "T_010", 0);
        if (i == 16 && version == 2) {
            p.localize(bmg, "T_17C03", 1);
            p.localize(bmg, "T_17C05", 2);
        }
        if (i == 18) p.localize(bmg, ending ? "T_19" : "T_19N0", 3);
        p.play(3, 3);
        for (int j = 0; j < 8; ++j) {
            snprintf(name, sizeof name, "m_%02d%d", i+1, j);
            auto *pic = static_cast<J2DPicture *>(p.find(name));
            if (!pic) break;
            p.boxes[p.count++].setBox(pic);
            pic->hide();
        }
    }
}
void StaffRoll2D::init() { reset(); }
void StaffRoll2D::reset() {
    if (auto *c = state<Credits>(_0))
        for (auto &p : c->pages) p.frame = -1;
}
void StaffRoll2D::start(int i) {
    auto *c = state<Credits>(_0);
    if (!c || i < 0 || i > 20 || i == 18) return;
    if (i >= 19) { reset(); i = 18; }
    auto &p = c->pages[i];
    p.frame = 0;
    p.play(0, 0);
}
void StaffRoll2D::calc() {
    auto *c = state<Credits>(_0);
    if (!c) return;
    for (int i = 0; i < 19; ++i) {
        auto &p = c->pages[i];
        if (p.frame < 0) continue;
        if (i == 18 && p.frame == 100) continue;
        if (++p.frame >= 700) p.frame = -1;
        else p.play(p.frame, p.frame);
    }
}
void StaffRoll2D::draw() {
    if (auto *c = state<Credits>(_0))
        for (auto &p : c->pages) if (p.frame >= 0) p.draw();
}
int StaffRoll2D::getExitBoxNum(int scene) {
    auto *c = state<Credits>(_0);
    return c && unsigned(scene) < 18 ? c->pages[scene].count : 0;
}
ExitBoxInfo *StaffRoll2D::getExitBoxInfoPtr(int scene, int i) {
    return i >= 0 && i < getExitBoxNum(scene) ? &state<Credits>(_0)->pages[scene].boxes[i] : nullptr;
}

namespace {
constexpr int revealFrames = 45;
struct Award : Layout {
    ERaceGpCup cup;
    ERaceLevel level;
    GPRecord record;
    char name[4];
    JUTGamePad *pad;
    NameEntryHelper *edit;
    int frame, effect, reveal;
    ExModel *trophy, *box;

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
Award *activeAward() {
    auto *race = RaceMgr::getManager();
    auto *a = race ? race->getAward2D() : nullptr;
    return a ? state<Award>(a->_00) : nullptr;
}
ExModel *model(JKRHeap *heap, JKRArchive *arc, const char *name) {
    const void *bmd = arc ? arc->getResource(name) : nullptr;
    auto *data = bmd ? J3DModelLoaderDataBase::load(bmd, 0x18220010) : nullptr;
    if (!data) return nullptr;
    auto *m = new(heap, 0) ExModel;
    if (m) m->setModelData(data);
    return m;
}
}

TAwardCupSupervisor *TMapObjAwardCup::sSupervisor;
TAwardItemBoxSupervisor *TMapObjAwardItemBox::sSupervisor;
TAwardItemBoxSupervisor::TAwardItemBoxSupervisor() = default;
void TAwardItemBoxSupervisor::skip() {
    if (auto *a = activeAward()) a->reveal = revealFrames;
}
bool TAwardItemBoxSupervisor::isRollState() {
    auto *a = activeAward();
    return !a || a->reveal >= revealFrames;
}
void TAwardCupSupervisor::draw(u32 view) {
    auto *a = activeAward();
    if (!a) return;
    auto *race = RaceMgr::getManager();
    int kart = race->getAwardKartNo();
    if (kart < 0 || kart >= race->getKartNumber()) return;
    ExModel *m = a->reveal < revealFrames && a->box ? a->box : a->trophy;
    if (!m) return;
    JGeometry::TVec3f pos;
    ObjUtility::getKartPos(kart, &pos);
    Mtx mtx;
    PSMTXRotRad(mtx, 'y', (a->effect + a->reveal) * (6.2831853f / 95.0f));
    mtx[0][3] = pos.x;
    mtx[1][3] = pos.y + 190.0f + a->reveal;
    mtx[2][3] = pos.z;
    m->setBaseTRMtx(mtx);
    SimpleDrawer drawer;
    drawer.drawInit(m);
    while (drawer.loadPreDrawSetting()) m->simpleDraw(view);
}

Award2D::Award2D(JKRHeap *heap) {
    still();
    TMapObjAwardCup::sSupervisor = new(heap, 0) TAwardCupSupervisor;
    TMapObjAwardItemBox::sSupervisor = new(heap, 0) TAwardItemBoxSupervisor;
    auto *a = new(heap, 0) Award();
    __builtin_memcpy(_00, &a, sizeof a);
    if (!a) return;
    auto *arc = ResMgr::getArchive(ResMgr::mcArcAward2D);
    a->load(heap, arc, "award2d");
    a->configure(heap, arc);
    const char *names[] = {"awardkinokocup.bmd","awardflowercup.bmd","awardstarcup.bmd",
                            "awardspecialcup.bmd","awardallcuptour.bmd"};
    if (unsigned(a->cup) < CUP_MAX)
        a->trophy = model(heap, ResMgr::getArchive(ResMgr::mcArcAward), names[a->cup]);
    a->box = model(heap, ResMgr::getArchive(ResMgr::mcArcMRAM), "/Item/itembox_normal.bmd");
}

void Award2D::calc() {
    auto *a = state<Award>(_00);
    if (!a) { if (_10) _10 = 6; return; }
    if (a->reveal < revealFrames) ++a->reveal;
    if (++a->effect >= 300) a->effect = 110;
    if (!_10 || _10 == 6) return;
    bool accept = a->pad && a->pad->testTrigger(JUTGamePad::A);
    switch (_10) {
    case 1:
        a->frame = a->effect = 0;
        if (a->edit) a->edit->init(a->name);
        _10 = 2;
        break;
    case 2:
        ++a->frame;
        if (!a->edit && a->frame >= 120) _10 = 3;
        else if (a->frame >= 163) { a->edit->startEdit(); _10 = 4; }
        break;
    case 3:
        if (accept || !a->pad) _10 = 6;
        break;
    case 4:
        if (a->edit->mAction == 3) _10 = 5;
        break;
    case 5:
        if (accept) {
            a->record.setName(a->name);
            gSystemRecord.setGPRecord(a->cup, a->level, a->record);
            gSystemRecord.setDefaultName(a->name);
            _10 = 6;
        } else if (a->pad->testTrigger(JUTGamePad::B)) {
            a->edit->startEdit();
            _10 = 4;
        }
        break;
    }
    if (a->edit) a->edit->calc();
    a->play(a->frame, a->effect);
    a->show("OK_wb11", _10 == 5);
    a->show("OKm11", _10 == 5);
    a->show("OK_w11", _10 == 5);
}
void Award2D::draw() {
    auto *a = state<Award>(_00);
    if (!a || !_10 || _10 == 6) return;
    a->draw();
    if (a->edit) a->edit->draw(System::getJ2DOrtho());
}
