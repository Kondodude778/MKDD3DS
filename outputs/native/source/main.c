#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "course_mesh.h"
#include "course_route.h"
#include "course_renderer.h"
#include "driver_animation.h"
#include "music_stream.h"
#include "course_actors.h"
#include "race_prototype.h"
#include "race_time.h"
#include "input.h"
#include "ui.h"

static bool audio_initialized;
static const char *driver_names[] = {
    "babyluigi", "babymario", "bosspakkun", "catherine", "daisy", "dk", "dkjr",
    "kingteresa", "kinopico", "kinopio", "koopa", "koopajr", "luigi", "mario",
    "nokonoko", "patapata", "peach", "waluigi", "wario", "yoshi"
};
#define DRIVER_COUNT (sizeof(driver_names)/sizeof(driver_names[0]))

static bool select_driver(unsigned index, mkdd_course_mesh *driver,mkdd_driver_animation *animation) {
    char mesh_path[128],textures[128];
    const char *name=driver_names[index];
    snprintf(mesh_path,sizeof(mesh_path),"characters/converted/%s/mesh.mk3m",name);
    snprintf(textures,sizeof(textures),"characters/converted/%s/textures-runtime",name);
    mkdd_course_mesh next={0};
    if (!mkdd_mesh_load(&next,mesh_path)) return false;
    C3D_FrameSync();
    mkdd_mesh_free(driver); *driver=next;
    mkdd_driver_animation_free(animation);
    char animation_path[128];
    snprintf(animation_path,sizeof(animation_path),"characters/converted/%s/drive-a.mk3a",name);
    mkdd_driver_animation_load(animation,animation_path,driver->vertex_count);
    course_renderer_set_driver_texture_dir(textures);
    return true;
}

static bool audio_init(void) {
    if (R_FAILED(ndspInit())) return false;
    audio_initialized=true;
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspSetMasterVol(0.35f);
    return true;
}

static void audio_exit(void) {
    if (!audio_initialized) return;
    mkdd_music_stop();
    ndspExit();
    audio_initialized=false;
    mkdd_music_shutdown();
}

static void show_error(const char *detail) {
    ui_set_error(detail);
    while (aptMainLoop()) {
        hidScanInput();if (hidKeysDown() & KEY_START) break;
        ui_update_text();ui_begin_frame();ui_draw();gspWaitForVBlank();
    }
}

int main(void) {
    // This application targets the New 3DS family; request its faster clock/cache mode.
    osSetSpeedupEnable(true);
    gfxInitDefault();
    mkdd_input_init();
    romfsInit();
    ui_init();
    const char *missing=mkdd_missing_game_asset();
    if (missing) {
        show_error(missing);ui_exit();mkdd_input_exit();romfsExit();gfxExit();return 1;
    }
    mkdd_course_mesh mesh = {0};
    bool mesh_ok = mkdd_mesh_load(&mesh, "courses/mario-circuit.mk3m");
    mkdd_course_mesh kart_mesh = {0};
    bool kart_ok = mkdd_mesh_load(&kart_mesh, "karts/converted/mario/body.mk3m");
    mkdd_course_mesh tire_l={0},tire_r={0};
    bool tire_l_ok=mkdd_mesh_load(&tire_l,"karts/converted/mario/tire-l/mesh.mk3m");
    bool tire_r_ok=mkdd_mesh_load(&tire_r,"karts/converted/mario/tire-r/mesh.mk3m");
    mkdd_course_route route = {0};
    bool route_ok = mkdd_route_load(&route, "courses/mario-circuit.mk3r");
    mkdd_collision_mesh collision = {0};
    bool collision_ok=mkdd_collision_load(&collision,"collision/mario-circuit.mk3c");
    mkdd_kart_prototype kart={0};
    bool kart_ready=route_ok && collision_ok && mkdd_kart_reset(&kart,&route,&collision);
    mkdd_race_prototype race={0};
    bool race_ready=kart_ready && route.course_id==37 && mkdd_race_prototype_reset(&race,&route);
    mkdd_course_actors actors={0};
    bool actors_ok=mkdd_course_actors_load(&actors,"courses/converted/Mario/actors.mk3o");
    bool renderer_ok = course_renderer_init();
    mkdd_course_mesh driver_mesh = {0};
    mkdd_driver_animation driver_animation = {0};
    unsigned driver_index = 13;
    bool driver_ok=renderer_ok && select_driver(driver_index,&driver_mesh,&driver_animation);
    uint64_t animation_start=osGetTime();
    C2D_SpriteSheet title_sheet=NULL;
    C2D_Image title_image={0};
    FILE *title_file=mkdd_asset_open("ui/title-logo.t3x");
    if (title_file) {
        title_sheet=C2D_SpriteSheetLoadFromHandle(title_file);fclose(title_file);
        if (title_sheet && C2D_SpriteSheetCount(title_sheet)>0) title_image=C2D_SpriteSheetGetImage(title_sheet,0);
        else if (title_sheet) { C2D_SpriteSheetFree(title_sheet);title_sheet=NULL; }
    }
    audio_init();
    bool course_mode = false;
    unsigned frontend_screen=1;
    float camera_orbit = 0.0f, camera_height = 600.0f;
    uint64_t last_tick=osGetTime();
    float physics_accumulator=0.0f;
    if (!mesh_ok || !kart_ok || !tire_l_ok || !tire_r_ok || !route_ok || !collision_ok ||
        !kart_ready || !race_ready || !actors_ok || !renderer_ok || !driver_ok || !title_sheet) {
        show_error("Invalid or incomplete game data");
        goto cleanup;
    }
    while (aptMainLoop()) {
        mkdd_input_state input;
        mkdd_input_read(&input);
        if (input.pause) break;
        if (frontend_screen) {
            if (frontend_screen==1 && (input.buttons_down & KEY_A)) frontend_screen=2;
            else if (frontend_screen==2) {
                if (input.buttons_down & KEY_B) frontend_screen=1;
                else if (input.buttons_down & KEY_DLEFT) driver_index=(driver_index+DRIVER_COUNT-1)%DRIVER_COUNT;
                else if (input.buttons_down & KEY_DRIGHT) driver_index=(driver_index+1)%DRIVER_COUNT;
                else if ((input.buttons_down & KEY_A) && mesh_ok && route_ok && renderer_ok &&
                         select_driver(driver_index,&driver_mesh,&driver_animation)) {
                    frontend_screen=0;course_mode=true;animation_start=osGetTime();
                    gfxSet3D(true);
                    if (audio_initialized) mkdd_music_start("audio/music/circuit.mk3s");
                }
            }
            ui_set_frontend(frontend_screen,driver_names[driver_index],title_image,title_sheet!=NULL);
            if (frontend_screen) {
                ui_update_text();ui_begin_frame();ui_draw();
                gspWaitForVBlank();last_tick=osGetTime();continue;
            }
        }
        if (course_mode && (input.buttons_down & KEY_Y)) {
            kart_ready=mkdd_kart_reset(&kart,&route,&collision);
            race_ready=kart_ready && route.course_id==37 && mkdd_race_prototype_reset(&race,&route);
            physics_accumulator=0.0f;
        }
        if (course_mode) {
            if (fabsf(input.camera_x)>0.1f) camera_orbit += input.camera_x * 0.025f;
            if (fabsf(input.camera_y)>0.1f) camera_height += input.camera_y * 20.0f;
            if (camera_height < 100.0f) camera_height = 100.0f;
            if (camera_height > 3000.0f) camera_height = 3000.0f;
        }
        uint64_t now=osGetTime();
        uint64_t elapsed=now>=last_tick?now-last_tick:0;last_tick=now;
        if (course_mode && kart_ready) {
            physics_accumulator+=fminf((float)elapsed/1000.0f,0.1f);
            while (physics_accumulator>=1.0f/60.0f) {
                mkdd_collision_vertex previous=kart.position;
                mkdd_kart_step(&kart,&collision,input.steer_x,input.accelerate && !(race_ready && race.finished),input.brake,1.0f/60.0f);
                if (race_ready) mkdd_race_prototype_step(&race,&route,&previous,&kart.position);
                physics_accumulator-=1.0f/60.0f;
            }
        } else physics_accumulator=0.0f;
        if (course_mode) mkdd_driver_animation_update(&driver_animation,&driver_mesh,osGetTime()-animation_start);
        if (audio_initialized) mkdd_music_update();
        ui_set_race_status(race_ready,race.started ? race.completed_laps+1 : 1,race.total_laps,race.finished,
                           mkdd_race_time_from_frames(race.elapsed_frames));
        ui_update_text();
        ui_begin_frame();
        if (course_mode) {
            C2D_Flush();
            float slider=osGet3DSliderState();
            float eye_separation=MKDD_ENABLE_STEREO ? slider*18.0f : 0.0f;
            course_renderer_draw(&mesh, &route, kart_ok ? &kart_mesh : NULL, &tire_l,&tire_r,&driver_mesh,
                                 kart_ready ? &kart : NULL, camera_orbit, camera_height,
                                 course_mode && kart_ready && input.rear_view,false,eye_separation);
            C2D_Prepare();ui_draw_race_overlay(course_renderer_target(false),slider*3.0f);C2D_Flush();
            if (eye_separation>0.0f) {
                course_renderer_draw(&mesh, &route, kart_ok ? &kart_mesh : NULL, &tire_l,&tire_r,&driver_mesh,
                                     kart_ready ? &kart : NULL, camera_orbit, camera_height,
                                     course_mode && kart_ready && input.rear_view,true,eye_separation);
                C2D_Prepare();ui_draw_race_overlay(course_renderer_target(true),-slider*3.0f);C2D_Flush();
            }
            C2D_Prepare();
        }
        ui_draw();
        gspWaitForVBlank();
    }
cleanup:
    if (title_sheet) C2D_SpriteSheetFree(title_sheet);
    course_renderer_exit();
    mkdd_route_free(&route);
    mkdd_collision_free(&collision);
    mkdd_course_actors_free(&actors);
    mkdd_mesh_free(&mesh);
    mkdd_mesh_free(&kart_mesh);
    mkdd_mesh_free(&tire_l);mkdd_mesh_free(&tire_r);
    mkdd_mesh_free(&driver_mesh);
    mkdd_driver_animation_free(&driver_animation);
    ui_exit();
    mkdd_input_exit();
    audio_exit();
    romfsExit();
    gfxExit();
    return 0;
}
