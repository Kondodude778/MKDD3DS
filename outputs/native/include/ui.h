#pragma once
#include <3ds.h>
#include <citro2d.h>

void ui_init(void);
void ui_begin_frame(void);
void ui_set_frontend(unsigned screen,const char *driver,C2D_Image logo,bool logo_loaded);
void ui_set_error(const char *detail);
void ui_set_race_status(bool enabled,unsigned lap,unsigned total,bool finished,unsigned milliseconds);
void ui_update_text(void);
void ui_draw_race_overlay(C3D_RenderTarget *target,float horizontal_offset);
void ui_draw(void);
void ui_exit(void);
