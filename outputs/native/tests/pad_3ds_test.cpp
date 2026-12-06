#include "pad_3ds.h"
#include "gcn_runtime_input_3ds.h"
#include <cassert>
#include <cstdio>
static u32 held;
int irrstInit(void) { return 0; }
void irrstExit(void) {}
void irrstScanInput(void) {}
void irrstCstickRead(circlePosition *p) { *p={-156,156}; }
void hidScanInput(void) {}
void hidCircleRead(circlePosition *p) { *p={156,-156}; }
u32 hidKeysHeld(void) { return held; }

int main() {
    auto neutral=mkdd_pad_from_3ds(0,{0,0},{0,0});
    assert(neutral.pad.connected && neutral.pad.buttons==0 && !neutral.rear_view);
    assert(neutral.pad.stick_x==128 && neutral.pad.stick_y==128 && neutral.pad.cstick_x==128);
    auto moved=mkdd_pad_from_3ds(KEY_A|KEY_R|KEY_ZL|KEY_X,{156,-156},{-300,300});
    assert((moved.pad.buttons&(PAD_A|PAD_R|PAD_X))==(PAD_A|PAD_R|PAD_X));
    assert(!(moved.pad.buttons&PAD_Z) && moved.rear_view);
    assert(moved.pad.trig_r==255 && moved.pad.trig_l==0);
    assert(moved.pad.stick_x==208 && moved.pad.stick_y==48);
    assert(moved.pad.cstick_x==48 && moved.pad.cstick_y==208);
    auto shoulders=mkdd_pad_from_3ds(KEY_L|KEY_ZR|KEY_DLEFT,{0,0},{0,0});
    assert((shoulders.pad.buttons&(PAD_L|PAD_Z|PAD_LEFT))==(PAD_L|PAD_Z|PAD_LEFT));
    assert(!(shoulders.pad.buttons&PAD_R));
    assert(shoulders.pad.trig_l==255 && shoulders.pad.trig_r==0);
    auto camera=mkdd_pad_from_3ds(KEY_X,{0,0},{0,0});
    assert(camera.rear_view && !(camera.pad.buttons&(PAD_X|PAD_Z)));
    MkddSi si{};held=KEY_ZL|KEY_ZR|KEY_X;mkdd_runtime_input_start();mkdd_runtime_input_sample(&si);
    assert(si.connected && (si.buttons&(PAD_X|PAD_Z))==(PAD_X|PAD_Z));
    assert(si.stick_x==208 && si.stick_y==48 && si.c_x==48 && si.c_y==208);
    mkdd_runtime_input_stop();
    std::puts("3DS pad bridge: buttons, triggers, sticks and reserved X passed");
}
