#include "ui.h"
#include "race_time.h"
#include <stdio.h>

static C3D_RenderTarget *top,*top_right,*bottom;
static C2D_TextBuf textbuf;
static C2D_Image logo;
static bool logo_loaded,race_enabled,race_finished;
static unsigned screen,race_lap,race_total;
static unsigned race_milliseconds;
static const char *driver_name="mario",*error_detail="";
static C2D_Text heading,choice,instructions,detail,race_text,time_text;

void ui_init(void) {
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);C2D_Init(C2D_DEFAULT_MAX_OBJECTS);C2D_Prepare();
    top=C2D_CreateScreenTarget(GFX_TOP,GFX_LEFT);
    top_right=C2D_CreateScreenTarget(GFX_TOP,GFX_RIGHT);
    bottom=C2D_CreateScreenTarget(GFX_BOTTOM,GFX_LEFT);
    textbuf=C2D_TextBufNew(1024);
}
void ui_begin_frame(void) { C3D_FrameBegin(C3D_FRAME_SYNCDRAW); }
void ui_set_frontend(unsigned value,const char *driver,C2D_Image image,bool loaded) {
    screen=value;driver_name=driver;logo=image;logo_loaded=loaded;
}
void ui_set_error(const char *value) { screen=3;error_detail=value ? value : "Unknown error"; }
void ui_set_race_status(bool enabled,unsigned lap,unsigned total,bool finished,unsigned milliseconds) {
    race_enabled=enabled;race_lap=lap;race_total=total;race_finished=finished;race_milliseconds=milliseconds;
}
void ui_update_text(void) {
    C2D_TextBufClear(textbuf);char line[160];
    C2D_TextParse(&heading,textbuf,screen==3 ? "GAME DATA ERROR" : screen==1 ? "MARIO KART: DOUBLE DASH!!" : "CHOOSE A DRIVER");
    C2D_TextParse(&choice,textbuf,driver_name ? driver_name : "mario");
    C2D_TextParse(&instructions,textbuf,screen==3 ? "Copy data to /3ds/mkdd/assets/  START: exit" : screen==1 ? "Press A to continue" : "Left / Right: choose    A: confirm    B: back");
    snprintf(line,sizeof(line),"%s",error_detail);C2D_TextParse(&detail,textbuf,line);
    if (race_finished) snprintf(line,sizeof(line),"FINISHED");else snprintf(line,sizeof(line),"LAP %u / %u",race_lap,race_total);
    C2D_TextParse(&race_text,textbuf,line);
    uint32_t minutes,seconds,millis;mkdd_race_time_components(race_milliseconds,&minutes,&seconds,&millis);
    snprintf(line,sizeof(line),"%02lu:%02lu.%03lu",(unsigned long)minutes,(unsigned long)seconds,(unsigned long)millis);
    C2D_TextParse(&time_text,textbuf,line);
}
void ui_draw_race_overlay(C3D_RenderTarget *target,float offset) {
    C2D_SceneBegin(target);
    if (race_enabled) C2D_DrawText(&race_text,C2D_WithColor,285.0f+offset,14.0f,0,0.32f,0.32f,C2D_Color32(255,230,100,255));
    if (race_enabled) C2D_DrawText(&time_text,C2D_WithColor,14.0f+offset,14.0f,0,0.32f,0.32f,C2D_Color32(255,255,255,255));
}
static void draw_menu(C3D_RenderTarget *target,bool is_bottom) {
    C2D_TargetClear(target,C2D_Color32(14,24,46,255));C2D_SceneBegin(target);
    if (!is_bottom && screen==1 && logo_loaded) C2D_DrawImageAt(logo,72,20,0,NULL,1,1);
    else if (!is_bottom) {
        C2D_DrawText(&heading,C2D_WithColor,35,45,0,0.5f,0.5f,C2D_Color32(255,255,255,255));
        if (screen==2) C2D_DrawText(&choice,C2D_WithColor,115,110,0,0.65f,0.65f,C2D_Color32(255,216,90,255));
        if (screen==3) C2D_DrawText(&detail,C2D_WithColor,12,100,0,0.25f,0.25f,C2D_Color32(255,180,160,255));
    }
    C2D_DrawText(&instructions,C2D_WithColor,is_bottom?12:35,is_bottom?90:190,0,
                 is_bottom?0.25f:0.28f,is_bottom?0.25f:0.28f,C2D_Color32(220,230,255,255));
}
void ui_draw(void) {
    if (screen) { draw_menu(top,false);draw_menu(top_right,false);draw_menu(bottom,true); }
    else { C2D_TargetClear(bottom,C2D_Color32(0,0,0,255));C2D_SceneBegin(bottom); }
    C3D_FrameEnd(0);
}
void ui_exit(void) { C2D_TextBufDelete(textbuf);C2D_Fini();C3D_Fini(); }
