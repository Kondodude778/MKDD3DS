#include "pad_3ds.h"
#include "gcn_runtime_input_3ds.h"
extern "C" {
#include "gcn_boot_log.h"
}
#include <stdio.h>

static bool cstick_ready;
static u32 menu_mode;
extern "C" void mkdd_set_input_screen(unsigned mode) {
    __atomic_store_n(&menu_mode,mode,__ATOMIC_RELAXED);
}
// Virtual menu pad: outer edges navigate, center accepts, lower left cancels.
static u32 menu_touch(unsigned mode) {
    touchPosition t={};hidTouchRead(&t);
    if(mode==2)return KEY_START;
    if(t.py>=192 && t.px<92)return KEY_B;
    if(t.px<72)return KEY_DLEFT;
    if(t.px>=248)return KEY_DRIGHT;
    if(t.py<68)return KEY_DUP;
    if(t.py>=172 && t.px<224)return KEY_DDOWN;
    return KEY_A;
}
static u32 held_keys, pending_keys, circle_axes;
extern "C" void mkdd_runtime_input_capture(void) {
    circlePosition circle{};
    hidScanInput();
    hidCircleRead(&circle);
    __atomic_store_n(&circle_axes,(u32)(u16)circle.dx|((u32)(u16)circle.dy<<16),__ATOMIC_RELAXED);
    unsigned mode=__atomic_load_n(&menu_mode,__ATOMIC_RELAXED);
    u32 held=hidKeysHeld();
    static u32 prior_touch;
    u32 touch=mode && (held&KEY_TOUCH)? menu_touch(mode):0;
    if(touch!=prior_touch && touch)__atomic_fetch_or(&pending_keys,touch,__ATOMIC_RELAXED);
    prior_touch=touch;
    __atomic_store_n(&held_keys,held|touch,__ATOMIC_RELAXED);
    __atomic_fetch_or(&pending_keys,hidKeysDown()&~KEY_X,__ATOMIC_RELAXED);
}
extern "C" volatile uint32_t g_mkdd_rear_view_held;
extern "C" uint32_t g_mkdd_rear_view_override_owner;
volatile uint32_t g_mkdd_rear_view_held;
uint32_t g_mkdd_rear_view_override_owner;
extern "C" void mkdd_runtime_input_start(void) {
    __atomic_store_n(&g_mkdd_rear_view_held,0,__ATOMIC_RELAXED);
    __atomic_store_n(&g_mkdd_rear_view_override_owner,0,__ATOMIC_RELAXED);
    cstick_ready=R_SUCCEEDED(irrstInit());
}
extern "C" void mkdd_runtime_input_stop(void) {
    __atomic_store_n(&g_mkdd_rear_view_held,0,__ATOMIC_RELAXED);
    __atomic_store_n(&g_mkdd_rear_view_override_owner,0,__ATOMIC_RELAXED);
    if (cstick_ready) irrstExit();cstick_ready=false;
}
extern "C" void mkdd_runtime_input_sample(MkddSi *si) {
    if (!si) return;
    u32 axes=__atomic_load_n(&circle_axes,__ATOMIC_RELAXED);
    circlePosition circle{(s16)axes,(s16)(axes>>16)},cstick{};
    if (cstick_ready) { irrstScanInput();irrstCstickRead(&cstick); }
    u32 keys=__atomic_load_n(&held_keys,__ATOMIC_RELAXED);
    keys|=__atomic_exchange_n(&pending_keys,0,__ATOMIC_RELAXED);
    if(__atomic_load_n(&menu_mode,__ATOMIC_RELAXED)){
        if(keys&(KEY_DLEFT|KEY_DRIGHT))circle.dx=156*(!!(keys&KEY_DRIGHT)-!!(keys&KEY_DLEFT));
        if(keys&(KEY_DUP|KEY_DDOWN))circle.dy=156*(!!(keys&KEY_DUP)-!!(keys&KEY_DDOWN));
        keys&=~KEY_X;
    }
    MkddPadSnapshot snapshot=mkdd_pad_from_3ds(keys,circle,cstick);
    static unsigned reported;
    if (snapshot.pad.buttons && reported<12) {
        ++reported;
        char line[96];
        snprintf(line,sizeof line,"Input poll: 3DS=%08lX GameCube=%04X",
                 (unsigned long)keys,(unsigned)snapshot.pad.buttons);
        mkdd_boot_log(line);
    }
    __atomic_store_n(&g_mkdd_rear_view_held,snapshot.rear_view?1u:0u,__ATOMIC_RELAXED);
    si->connected=snapshot.pad.connected;si->buttons=snapshot.pad.buttons;
    si->stick_x=snapshot.pad.stick_x;si->stick_y=snapshot.pad.stick_y;
    si->c_x=snapshot.pad.cstick_x;si->c_y=snapshot.pad.cstick_y;
    si->trig_l=snapshot.pad.trig_l;si->trig_r=snapshot.pad.trig_r;
}

static uint8_t axis(int raw) {
    if (raw>156) raw=156;
    if (raw< -156) raw= -156;
    /* GameCube PADClamp expects a centered unsigned SI value. */
    return static_cast<uint8_t>(128+(raw*80)/156);
}

MkddPadSnapshot mkdd_pad_from_3ds(u32 held,circlePosition circle,circlePosition cstick) {
    MkddPadSnapshot result{};
    PadState &pad=result.pad;pad.connected=true;
    if (held&KEY_A) pad.buttons|=PAD_A;
    if (held&KEY_B) pad.buttons|=PAD_B;
    if (held&KEY_Y) pad.buttons|=PAD_Y;
    // The original opening movie accepts GameCube START to skip.
    if (held&(KEY_START|KEY_SELECT)) pad.buttons|=PAD_START;
    if (held&KEY_DLEFT) pad.buttons|=PAD_LEFT;
    if (held&KEY_DRIGHT) pad.buttons|=PAD_RIGHT;
    if (held&KEY_DUP) pad.buttons|=PAD_UP;
    if (held&KEY_DDOWN) pad.buttons|=PAD_DOWN;
    if (held&KEY_L) { pad.buttons|=PAD_L;pad.trig_l=255; }
    if (held&KEY_R) { pad.buttons|=PAD_R;pad.trig_r=255; }
    if (held&KEY_ZL) pad.buttons|=PAD_X;
    if (held&KEY_ZR) pad.buttons|=PAD_Z;
    result.rear_view=(held&KEY_X)!=0;
    pad.stick_x=axis(circle.dx);pad.stick_y=axis(circle.dy);
    pad.cstick_x=axis(cstick.dx);pad.cstick_y=axis(cstick.dy);
    return result;
}
