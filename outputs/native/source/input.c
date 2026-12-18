#include "input.h"
#include <math.h>
#include <string.h>

static bool cstick_available;
bool mkdd_input_init(void) {
    cstick_available = R_SUCCEEDED(irrstInit());
    return cstick_available;
}
void mkdd_input_exit(void) {
    if (cstick_available) irrstExit();
    cstick_available = false;
}

void mkdd_input_read(mkdd_input_state *state) {
    memset(state, 0, sizeof(*state));
    hidScanInput();
    state->buttons_down = hidKeysDown();
    state->buttons_held = hidKeysHeld();
    circlePosition pad = {0};
    hidCircleRead(&pad);
    state->steer_x = pad.dx / 156.0f;
    state->steer_y = pad.dy / 156.0f;
    if (cstick_available) {
        circlePosition cstick = {0};
        irrstScanInput();
        irrstCstickRead(&cstick);
        state->camera_x = fmaxf(-1.0f, fminf(1.0f, cstick.dx / 156.0f));
        state->camera_y = fmaxf(-1.0f, fminf(1.0f, cstick.dy / 156.0f));
    }
    state->accelerate = (state->buttons_held & KEY_A) != 0;
    state->brake = (state->buttons_held & KEY_B) != 0;
    state->drift = (state->buttons_held & (KEY_R | KEY_ZR)) != 0;
    state->use_item = (state->buttons_down & (KEY_L | KEY_Y)) != 0;
    state->switch_character = (state->buttons_down & KEY_X) != 0;
    state->rear_view = (state->buttons_held & KEY_X) != 0;
    state->pause = (state->buttons_down & KEY_START) != 0;
    state->touch_down = (state->buttons_held & KEY_TOUCH) != 0;
    if (state->touch_down) hidTouchRead(&state->touch);
}
