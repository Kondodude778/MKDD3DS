#include "gcn_runtime_boot_services.h"
#include "gcn_runtime_audio_3ds.h"
#include "gcn_runtime_graphics_3ds.h"
#include "gcn_boot_log.h"
#include "gcn_runtime_input_3ds.h"
#include "gcn_pica_frames.h"
#include <3ds.h>
#include <stdio.h>
extern volatile uint32_t g_mkdd_pica_draw_calls;

static bool check_triangle(size_t vertices) {
    MkddPicaFrames *probe=mkdd_pica_frames_create(vertices);
    if (!probe) return false;
    const MkddClipVertex triangle[] = {
        {-.5f,-.5f,-.5f,1,1,1,1,1,0,0},
        { .5f,-.5f,-.5f,1,1,1,1,1,0,0},
        {  0,   .5f,-.5f,1,1,1,1,1,0,0},
    };
    const float white[]={1,1,1,1};
    if (!mkdd_pica_frame_begin(probe,0) ||
        !mkdd_pica_draw_clip(probe,0x90,triangle,3,white)) {
        mkdd_pica_frames_destroy(probe);
        return false;
    }
    mkdd_pica_frame_end(probe);
    for (unsigned attempt=0;attempt<200;attempt++) {
        if (mkdd_pica_frame_begin(probe,0)) {
            mkdd_pica_frames_destroy(probe);
            __atomic_store_n(&g_mkdd_pica_draw_calls,0,__ATOMIC_RELAXED);
            mkdd_boot_log("GPU triangle probe completed");
            return true;
        }
        svcSleepThread(10000000);
    }
    mkdd_boot_log("GPU triangle probe stalled with fixed vertices and default draw state");
    svcExitProcess();
    return false;
}

bool mkdd_runtime_boot_services(MkddRuntime *r,size_t vertices,size_t stack,int priority) {
    /* The triangle probe is diagnostic-only.  It creates and tears down a
       second Citro3D frame before the real renderer exists, and some New 3DS
       firmware versions abort during that extra lifecycle.  Do not gate game
       startup on it; initialize the actual renderer directly. */
    mkdd_boot_log("GPU triangle probe skipped; starting real renderer");
    if (!r || r->initialized || !mkdd_runtime_init(r,NULL,NULL)) { mkdd_boot_log("Runtime initialization failed: check original disc files and memory");return false; }
    mkdd_boot_log("Game memory, disc and runtime initialized");
    if (!mkdd_runtime_graphics_attach(r,vertices)) { mkdd_boot_log("Graphics attach failed");mkdd_runtime_destroy(r);return false; }
    mkdd_boot_log("Graphics attached");
    if (!mkdd_runtime_graphics_begin(r,0)) {
        mkdd_boot_log("First frame initialization failed");mkdd_runtime_graphics_detach(r);mkdd_runtime_destroy(r);return false;
    }
    if (!mkdd_runtime_audio_start(r,0,48000)) {
        FILE *silent=fopen("sdmc:/3ds/mkdd/config/silent-benchmark.debug","rb");
        if (!silent) {
            mkdd_boot_log("DSP/audio initialization failed");
            mkdd_runtime_graphics_detach(r);mkdd_runtime_destroy(r);return false;
        }
        fclose(silent);
        mkdd_boot_log("Silent benchmark: DSP output unavailable");
    }
    else mkdd_boot_log("DSP/audio initialized");
    /* Finish SD logging before the guest starts using the disc reader. */
    mkdd_boot_log("Starting guest worker");
    mkdd_runtime_input_start();
    if (!mkdd_runtime_start_guest(r,stack,priority)) {
        mkdd_runtime_input_stop();
        mkdd_boot_log("Guest worker failed to start");mkdd_runtime_audio_stop(r);mkdd_runtime_graphics_detach(r);mkdd_runtime_destroy(r);return false;
    }
    return true;
}
bool mkdd_runtime_shutdown_services(MkddRuntime *r,uint64_t timeout) {
    if (!r || !r->initialized || !r->guest_state) return false;
    if (!mkdd_runtime_finish_guest(r,timeout)) return false;
    mkdd_runtime_input_stop();
    mkdd_runtime_audio_stop(r);
    if (!mkdd_runtime_graphics_detach(r)) return false;
    mkdd_runtime_destroy(r);return true;
}
