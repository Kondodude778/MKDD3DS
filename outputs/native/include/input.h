#pragma once
#include <3ds.h>

typedef struct {
    float steer_x;
    float steer_y;
    float camera_x;
    float camera_y;
    bool accelerate;
    bool brake;
    bool drift;
    bool use_item;
    bool switch_character;
    bool rear_view;
    bool pause;
    bool touch_down;
    touchPosition touch;
    u32 buttons_down;
    u32 buttons_held;
} mkdd_input_state;

void mkdd_input_read(mkdd_input_state *state);
bool mkdd_input_init(void);
void mkdd_input_exit(void);
