/* Experimental direct game-runtime entry, not the CIA forwarder. */
#include <3ds.h>
#include <citro3d.h>
#include "gcn_runtime_boot_services.h"
#include "gcn_boot_log.h"
#include "gcn_runtime_input_3ds.h"
#include <stdio.h>

extern uint32_t g_mkdd_last_guest_pc;
extern volatile uint32_t g_mkdd_pica_draw_calls;
extern volatile uint32_t g_mkdd_audio_us;
extern volatile uint32_t g_mkdd_list_us,g_mkdd_list_samples;
extern volatile uint32_t g_mkdd_draw_samples,g_mkdd_vertex_sample_us,g_mkdd_submit_sample_us;
extern volatile uint32_t g_mkdd_readback_us, g_mkdd_readback_attempts;
extern volatile uint32_t g_mkdd_decode_us,g_mkdd_upload_us,g_mkdd_textured_calls;
extern volatile uint32_t g_mkdd_texture_timed;
extern volatile uint32_t g_mkdd_pica_busy_frames;
extern volatile uint32_t g_mkdd_pica_submissions;
extern volatile uint32_t g_mkdd_display_copy_attempts;
extern volatile uint32_t g_mkdd_texture_copy_attempts;
extern volatile uint32_t g_mkdd_presented_frames;
extern volatile uint32_t g_mkdd_unsupported_copies;
extern volatile uint32_t g_mkdd_unsupported_draws;
extern volatile uint32_t g_mkdd_texture_fallbacks;
extern volatile uint32_t g_mkdd_gx_parse_errors;
extern volatile uint64_t g_mkdd_clock_sample;
extern volatile uint64_t g_mkdd_deadline_sample;
extern int mkdd_low_memory_launch;
static gxCmdQueue_s *bound_gpu_queue;
void __real_GX_BindQueue(gxCmdQueue_s *queue);
void __wrap_GX_BindQueue(gxCmdQueue_s *queue) {
    __real_GX_BindQueue(queue);
    __atomic_store_n(&bound_gpu_queue,queue,__ATOMIC_RELEASE);
}

static void log_gpu_queue(void) {
    gxCmdQueue_s *queue=__atomic_load_n(&bound_gpu_queue,__ATOMIC_ACQUIRE);
    if (!queue) return;
    unsigned completed=__atomic_load_n(&queue->lastEntry,__ATOMIC_RELAXED);
    unsigned submitted=__atomic_load_n(&queue->curEntry,__ATOMIC_RELAXED);
    unsigned total=__atomic_load_n(&queue->numEntries,__ATOMIC_RELAXED);
    char line[128];
    snprintf(line,sizeof line,"GPU queue: completed=%u submitted=%u total=%u pending_word=%08lX",
        completed,submitted,total,
        completed<total && completed<queue->maxEntries ?
            (unsigned long)__atomic_load_n(&queue->entries[completed].data[0],__ATOMIC_RELAXED) : 0ul);
    mkdd_boot_log(line);
}
extern s64 mkdd_available_launch_memory;
extern s64 mkdd_launch_memory_limit, mkdd_launch_memory_used;

int mkdd_debug_skip_opening=1;

int main(void) {
    mkdd_boot_log_reset();
    mkdd_boot_log("Opening movie bypass enabled");
    char memory_line[128];
    snprintf(memory_line,sizeof memory_line,"Startup memory: limit=%lld KiB, committed=%lld KiB, available=%lld KiB",
        (long long)(mkdd_launch_memory_limit / 1024),
        (long long)(mkdd_launch_memory_used / 1024),
        (long long)(mkdd_available_launch_memory / 1024));
    mkdd_boot_log(memory_line);
    if (mkdd_low_memory_launch) {
        char line[112];
        snprintf(line,sizeof line,"Insufficient application memory: %lld MiB available, need at least 49 MiB",
            (long long)(mkdd_available_launch_memory / (1024 * 1024)));
        mkdd_boot_log(line);
        gfxInitDefault();
        consoleInit(GFX_BOTTOM,NULL);
        puts(line);
        puts("Press START to exit.");
        while (aptMainLoop()) {
            gspWaitForVBlank();
            hidScanInput();
            if (hidKeysDown() & KEY_START) break;
        }
        gfxExit();
        return 5;
    }
    mkdd_boot_log("Build ID: v5131-reduced-textures");
    bool new3ds=false;
    if (R_FAILED(APT_CheckNew3DS(&new3ds)) || !new3ds) { mkdd_boot_log("New 3DS check failed");return 1; }
    osSetSpeedupEnable(true);
    mkdd_boot_log("New 3DS check passed; initializing graphics");
    gfxInitDefault();
    if (!C3D_Init(1024u*1024u)) { mkdd_boot_log("Citro3D initialization failed");gfxExit();return 3; }
    C3D_RenderTarget *probe=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    if (probe && C3D_FrameBegin(C3D_FRAME_NONBLOCK)) {
        C3D_RenderTargetClear(probe,C3D_CLEAR_ALL,0x000000ff,0);
        C3D_FrameEnd(0);
        unsigned attempts=0;
        while (attempts<200 && !C3D_FrameBegin(C3D_FRAME_NONBLOCK)) {
            svcSleepThread(10000000);
            ++attempts;
        }
        log_gpu_queue();
        if (attempts==200) {
            mkdd_boot_log("GPU clear-only probe timed out before any game draws");
            svcExitProcess();
        }
        C3D_FrameEnd(0);
        C3D_RenderTargetDelete(probe);
        mkdd_boot_log("GPU clear-only probe completed");
    } else {
        if (probe) C3D_RenderTargetDelete(probe);
        mkdd_boot_log("GPU clear-only probe could not start");
    }
    mkdd_boot_log("Citro3D initialized; starting guest services");
    __atomic_store_n(&g_mkdd_last_guest_pc,0,__ATOMIC_RELAXED);
    __atomic_store_n(&g_mkdd_pica_draw_calls,0,__ATOMIC_RELAXED);
    __atomic_store_n(&g_mkdd_display_copy_attempts,0,__ATOMIC_RELAXED);
    __atomic_store_n(&g_mkdd_presented_frames,0,__ATOMIC_RELAXED);
    __atomic_store_n(&g_mkdd_texture_copy_attempts,0,__ATOMIC_RELAXED);
    __atomic_store_n(&g_mkdd_unsupported_draws,0,__ATOMIC_RELAXED);
    __atomic_store_n(&g_mkdd_unsupported_copies,0,__ATOMIC_RELAXED);
    __atomic_store_n(&g_mkdd_gx_parse_errors,0,__ATOMIC_RELAXED);
    static MkddRuntime runtime;
    /* Keep guest workers below the libctru main thread. On hardware the game
       creates many continuously runnable guest workers; matching the main
       thread's priority can starve the monitor/presenter on a single core. */
    /* Course frames can exceed the menu-sized arena. Keep the smaller
       allocation when the launcher leaves limited linear memory. */
    size_t vertex_capacity=linearSpaceFree()>=12u*1024u*1024u?131072u:32768u;
    if (!mkdd_runtime_boot_services(&runtime,vertex_capacity,512*1024,0x38)) {
        mkdd_boot_log("Guest startup failed; releasing graphics");
        C3D_Fini();gfxExit();return 4;
    }
    char entry_line[96];
    snprintf(entry_line,sizeof entry_line,"Guest DOL entry started: pc=%08lX",
        (unsigned long)runtime.dol.entry);
    mkdd_boot_log(entry_line);
    mkdd_boot_log("Guest startup returned; entering monitor loop");
    unsigned trace_delay=0;
    unsigned trace_samples=0;
    u64 trace_start=osGetTime();
    while (aptMainLoop()) {
        mkdd_runtime_input_capture();
        if (mkdd_runtime_shutdown_services(&runtime,0)) {
            mkdd_boot_log("Guest worker returned");
            C3D_Fini();gfxExit();return 0;
        }
        if (++trace_delay>=(trace_samples<120?300u:1000u)) {
            trace_delay=0;
            ++trace_samples;
            char line[320];
            snprintf(line,sizeof line,"Guest trace %u: ms=%llu pc=%08lX clock=%llu next=%llu draws=%lu display_copies=%lu presents=%lu texcopies=%lu skipped_draws=%lu skipped_copies=%lu gx_errors=%lu gpu_busy=%lu",
                trace_samples,
                (unsigned long long)(osGetTime()-trace_start),
                (unsigned long)__atomic_load_n(&g_mkdd_last_guest_pc,__ATOMIC_RELAXED),
                (unsigned long long)__atomic_load_n(&g_mkdd_clock_sample,__ATOMIC_RELAXED),
                (unsigned long long)__atomic_load_n(&g_mkdd_deadline_sample,__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&g_mkdd_pica_draw_calls,__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&g_mkdd_display_copy_attempts,__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&g_mkdd_presented_frames,__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&g_mkdd_texture_copy_attempts,__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&g_mkdd_unsupported_draws,__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&g_mkdd_unsupported_copies,__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&g_mkdd_gx_parse_errors,__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&g_mkdd_pica_busy_frames,__ATOMIC_RELAXED));
            mkdd_boot_log(line);
            snprintf(line,sizeof line,"GPU draw submissions: %lu",
                (unsigned long)__atomic_load_n(&g_mkdd_pica_submissions,__ATOMIC_RELAXED));
            mkdd_boot_log(line);
            snprintf(line,sizeof line,"GX texture fallbacks: %lu",
                (unsigned long)__atomic_load_n(&g_mkdd_texture_fallbacks,__ATOMIC_RELAXED));
            mkdd_boot_log(line);
            log_gpu_queue();
            snprintf(line,sizeof line,"GX draw timing: samples=%lu feed_and_vertex_us=%lu material_and_submit_us=%lu",
                (unsigned long)__atomic_exchange_n(&g_mkdd_draw_samples,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_vertex_sample_us,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_submit_sample_us,0,__ATOMIC_RELAXED));
            mkdd_boot_log(line);
            snprintf(line,sizeof line,"GX display lists: samples=%lu sampled_us=%lu",
                (unsigned long)__atomic_exchange_n(&g_mkdd_list_samples,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_list_us,0,__ATOMIC_RELAXED));
            mkdd_boot_log(line);
            snprintf(line,sizeof line,"GX readback interval: calls=%lu us=%lu",
                (unsigned long)__atomic_exchange_n(&g_mkdd_readback_attempts,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_readback_us,0,__ATOMIC_RELAXED));
            mkdd_boot_log(line);
            snprintf(line,sizeof line,"Audio service: %lu us",
                (unsigned long)__atomic_exchange_n(&g_mkdd_audio_us,0,__ATOMIC_RELAXED));
            mkdd_boot_log(line);
            snprintf(line,sizeof line,"Texture profile: calls=%lu sampled=%lu sampled_decode_us=%lu sampled_upload_and_draw_us=%lu",
                (unsigned long)__atomic_exchange_n(&g_mkdd_textured_calls,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_texture_timed,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_decode_us,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_upload_us,0,__ATOMIC_RELAXED));
            mkdd_boot_log(line);
        }
        svcSleepThread(10000000);
    }
    /* Do not run libctru user-space teardown while the guest and GSP
       event threads can still access the linear and application heaps. */
    svcExitProcess();
    return 0;
}



































