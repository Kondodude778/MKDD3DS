/* Experimental direct game-runtime entry, not the CIA forwarder. */
#include <3ds.h>
#include <citro3d.h>
#include "gcn_runtime_boot_services.h"
#include "gcn_boot_log.h"
#include "gcn_runtime_input_3ds.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

extern uint32_t g_mkdd_last_guest_pc;
extern volatile uint32_t g_mkdd_pica_draw_calls;
extern volatile uint32_t g_mkdd_audio_us;
extern volatile uint32_t g_mkdd_list_us,g_mkdd_list_samples,mkdd_cross_hits,mkdd_cache_eligible;
extern volatile uint32_t g_mkdd_draw_samples,g_mkdd_vertex_sample_us,g_mkdd_submit_sample_us;
extern volatile uint32_t g_mkdd_readback_us, g_mkdd_readback_attempts;
extern volatile uint32_t g_mkdd_decode_us,g_mkdd_upload_us,g_mkdd_textured_calls;
extern volatile uint32_t g_mkdd_texture_timed;
extern volatile uint32_t g_mkdd_tex_cache_hits,g_mkdd_tex_cache_misses,g_mkdd_tex_source_changes;
extern volatile uint32_t g_mkdd_tex_misses_by_format[16];
extern volatile uint32_t g_mkdd_cmpr_miss_cause[3];
extern volatile uint32_t g_mkdd_pica_busy_frames;
extern volatile uint32_t g_mkdd_pica_submissions;
extern volatile uint32_t g_mkdd_profile_cpu_us,g_mkdd_profile_gpu_us,g_mkdd_profile_wait_us;
extern volatile uint32_t g_mkdd_display_copy_attempts;
extern volatile uint32_t g_mkdd_texture_copy_attempts;
extern volatile uint32_t g_mkdd_presented_frames;
extern volatile uint32_t g_mkdd_unsupported_copies;
extern volatile uint32_t g_mkdd_unsupported_draws;
extern volatile uint32_t g_mkdd_texture_fallbacks;
extern volatile uint32_t g_mkdd_gx_parse_errors;
extern volatile uint64_t g_mkdd_clock_sample;
extern volatile uint64_t g_mkdd_idle_edges;
extern unsigned mkdd_native_course_fast_calls,mkdd_clear_quad_depth_fixes,mkdd_kart_tree_culls;
extern unsigned mkdd_driver_program_binds,mkdd_driver_program_reuses,mkdd_driver_uniform_reuses;
extern unsigned mkdd_app_ticks[2],mkdd_app_calls[2];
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

int mkdd_debug_skip_opening=0;
extern void mkdd_set_input_screen(unsigned);
#define OPENING_MARKER "sdmc:/3ds/MKDD3DS/opening-seen.dat"
void mkdd_ui_mode(unsigned mode){
    static int marked;
    mkdd_set_input_screen(mode);
    if(mode==2 && !marked){
        marked=1;
        if(!mkdd_debug_skip_opening){
            FILE *f=fopen(OPENING_MARKER,"wb");
            if(f){ fputs("title reached",f); fclose(f); }
        }
        mkdd_debug_skip_opening=1;
    }
}
int mkdd_profile_display=0;
/* GX shadow compositing obscures the scene on PICA. Preserve physics and
   ordinary rendering while suppressing that pass pending a native replacement. */
unsigned mkdd_profile_disable_mask=4u; /* Skip incompatible shadow compositing. */
volatile unsigned mkdd_detailed_race_profiling=0;
unsigned mkdd_driver_trace_enabled=0;
unsigned mkdd_native_driver_draw_enabled=0;
unsigned mkdd_native_driver_replace_enabled=0;
volatile unsigned mkdd_profile_hook_calls[4];
extern volatile uint32_t mkdd_race_stage_calls[4], mkdd_first_stage_ticks[81];
extern volatile uint32_t mkdd_driver_draw_ticks[3], mkdd_driver_draw_calls[3];
static void performance_add(const char *line);
extern uint32_t mkdd_driver_packet_counts[3],mkdd_driver_packet_ticks[3];

static void performance_cpu_breakdown(void) {
    static uint32_t previous[81], driver_ticks[3], driver_calls[3];
    uint32_t elapsed[81];
    char line[160];
    snprintf(line, sizeof line, "Frame begin wait: interval_us=%lu",
        (unsigned long)__atomic_exchange_n(&g_mkdd_profile_wait_us, 0, __ATOMIC_RELAXED));
    performance_add(line);
    extern uint32_t mkdd_movie_stats[3];
    unsigned movie[3];
    for(int k=0;k<3;k++)movie[k]=__atomic_exchange_n(&mkdd_movie_stats[k],0,__ATOMIC_RELAXED);
    if(movie[0]||movie[1]){
        snprintf(line,sizeof line,"THP native=%u fallback=%u native_elapsed_us=%u",movie[0],movie[1],movie[2]);
        performance_add(line);
    }
    extern uint32_t mkdd_xf_uploads[3];
    unsigned transfers[3];
    for(unsigned i=0;i<3;i++)transfers[i]=__atomic_exchange_n(&mkdd_xf_uploads[i],0,__ATOMIC_RELAXED);
    snprintf(line,sizeof line,"Direct XF: changed=%u identical=%u partial FIFO fallbacks=%u",
             transfers[0],transfers[1],transfers[2]);
    performance_add(line);
    extern uint32_t mkdd_packet_stats[5];
    unsigned batch[5];
    for(unsigned i=0;i<5;i++)batch[i]=__atomic_exchange_n(&mkdd_packet_stats[i],0,__ATOMIC_RELAXED);
    snprintf(line,sizeof line,"Native lists: builds=%u cached=%u vertices_reused=%u culled=%u lod=%u",
        batch[0],batch[1],batch[2],batch[3],batch[4]);
    performance_add(line);
    extern uint32_t mkdd_run_stats[5];
    unsigned run[5];
    for(unsigned i=0;i<5;i++)run[i]=__atomic_exchange_n(&mkdd_run_stats[i],0,__ATOMIC_RELAXED);
    snprintf(line,sizeof line,"Geometry cache: hits=%u decoded_vertices_avoided=%u misses=%u stored=%u resident_draws=%u",
        run[0],run[1],run[2],run[3],run[4]);
    performance_add(line);
    extern uint32_t mkdd_xf_stats[4];
    unsigned xf[4];
    for(unsigned i=0;i<4;i++)xf[i]=__atomic_exchange_n(&mkdd_xf_stats[i],0,__ATOMIC_RELAXED);
    snprintf(line,sizeof line,"GX bridge pre-stereo: XF draws=%u vertices=%u rows=%u clip draws=%u",
             xf[0],xf[1],xf[2],xf[3]);
    performance_add(line);
    extern volatile uint32_t native_part_packets;
    snprintf(line,sizeof line,"v44032 native parts=%lu",
             (unsigned long)__atomic_exchange_n(&native_part_packets,0,__ATOMIC_RELAXED));
    performance_add(line);
    extern volatile uint32_t mkdd_native_bodies,mkdd_driver_lists,mkdd_culled_ranges;
    snprintf(line,sizeof line,"v44032 kart packets=%lu model lists inspected=%lu hidden course ranges=%lu",
        (unsigned long)__atomic_exchange_n(&mkdd_native_bodies,0,__ATOMIC_RELAXED),
        (unsigned long)__atomic_exchange_n(&mkdd_driver_lists,0,__ATOMIC_RELAXED),
        (unsigned long)__atomic_exchange_n(&mkdd_culled_ranges,0,__ATOMIC_RELAXED));
    performance_add(line);
    static const char *const packet_modes[]={"gx","native","native_rejected"};
    for (unsigned i=0;i<3;++i) {
        uint32_t count=__atomic_exchange_n(&mkdd_driver_packet_counts[i],0,__ATOMIC_RELAXED);
        uint32_t ticks=__atomic_exchange_n(&mkdd_driver_packet_ticks[i],0,__ATOMIC_RELAXED);
        if (!count) continue;
        snprintf(line,sizeof line,"Model packet path=%s calls=%lu elapsed_ms=%.3f",
            packet_modes[i],(unsigned long)count,ticks*1000.0/SYSCLOCK_ARM11);
        performance_add(line);
    }
    if (!mkdd_detailed_race_profiling) return;
    for (unsigned i = 0; i < 81; ++i) {
        uint32_t total = __atomic_load_n(&mkdd_first_stage_ticks[i], __ATOMIC_RELAXED);
        elapsed[i] = total - previous[i];
        previous[i] = total;
    }
    /* These are elapsed times for individual call sites, not exclusive CPU time. */
    for (unsigned rank = 0; rank < 8; ++rank) {
        unsigned largest = 0;
        for (unsigned i = 1; i < 81; ++i)
            if (elapsed[i] > elapsed[largest]) largest = i;
        if (!elapsed[largest]) break;
        snprintf(line, sizeof line, "Race draw rank=%u call_site=%u elapsed_ms=%.3f",
            rank + 1, largest, elapsed[largest] * 1000.0 / SYSCLOCK_ARM11);
        performance_add(line);
        elapsed[largest] = 0;
    }
    for (unsigned i = 0; i < 3; ++i) {
        uint32_t ticks = __atomic_load_n(&mkdd_driver_draw_ticks[i], __ATOMIC_RELAXED);
        uint32_t calls = __atomic_load_n(&mkdd_driver_draw_calls[i], __ATOMIC_RELAXED);
        if (calls != driver_calls[i]) {
            snprintf(line, sizeof line, "Driver model pass=%u calls=%lu elapsed_ms=%.3f",
                i, (unsigned long)(calls - driver_calls[i]),
                (uint32_t)(ticks - driver_ticks[i]) * 1000.0 / SYSCLOCK_ARM11);
            performance_add(line);
        }
        driver_ticks[i] = ticks;
        driver_calls[i] = calls;
    }
}
extern uint32_t mkdd_frame_stats_us[5];
static const char performance_path[] = "sdmc:/3ds/MKDD3DS/performance.log";
static char performance_buffer[8192];
static size_t performance_used;

static void performance_flush(void) {
    if (!performance_used) return;
    FILE *file = fopen(performance_path, "a");
    if (!file) return;
    fwrite(performance_buffer, 1, performance_used, file);
    fclose(file);
    performance_used = 0;
}

static void performance_add(const char *line) {
    size_t size = strlen(line);
    if (size + 1 > sizeof(performance_buffer) - performance_used) return;
    memcpy(performance_buffer + performance_used, line, size);
    performance_used += size;
    performance_buffer[performance_used++] = '\n';
}

static bool profile_flag_exists(const char *path) {
    FILE *flag=fopen(path,"rb");
    if (!flag) return false;
    fclose(flag);
    return true;
}

int main(void) {
    mkdd_boot_log_reset();
    mkdir("sdmc:/3ds/MKDD3DS", 0777);
    FILE *performance_file = fopen(performance_path, "w");
    if (performance_file) {
        fputs("MKDD3DS performance diagnostic\nphase=initialization\n", performance_file);
        fclose(performance_file);
    }
    if (profile_flag_exists("sdmc:/3ds/mkdd/config/no-course.debug")) mkdd_profile_disable_mask|=1u;
    if (profile_flag_exists("sdmc:/3ds/mkdd/config/no-karts.debug")) mkdd_profile_disable_mask|=2u;
    if (profile_flag_exists("sdmc:/3ds/mkdd/config/no-shadows.debug")) mkdd_profile_disable_mask|=4u;
    if (profile_flag_exists("sdmc:/3ds/mkdd/config/no-particles.debug")) mkdd_profile_disable_mask|=8u;
    if (profile_flag_exists("sdmc:/3ds/mkdd/config/no-bottom.debug")) mkdd_profile_disable_mask|=16u;
    if (profile_flag_exists("sdmc:/3ds/mkdd/config/no-audio-output.debug")) mkdd_profile_disable_mask|=32u;
    if (profile_flag_exists("sdmc:/3ds/mkdd/config/no-primitives.debug")) mkdd_profile_disable_mask|=64u;
    if (profile_flag_exists("sdmc:/3ds/MKDD3DS/no-drivers.debug")) mkdd_profile_disable_mask|=128u;
    mkdd_detailed_race_profiling=profile_flag_exists("sdmc:/3ds/mkdd/config/detailed-race-profile.debug");
    mkdd_native_driver_replace_enabled=1;
    mkdd_native_driver_draw_enabled=mkdd_native_driver_replace_enabled || profile_flag_exists("sdmc:/3ds/mkdd/config/native-driver-draw.debug");
    mkdd_driver_trace_enabled=mkdd_native_driver_draw_enabled || profile_flag_exists("sdmc:/3ds/mkdd/config/native-driver-trace.debug");
    mkdd_debug_skip_opening=profile_flag_exists(OPENING_MARKER) || profile_flag_exists("sdmc:/3ds/mkdd/config/skip-movie.debug");
    mkdd_boot_log(mkdd_debug_skip_opening?"Opening skip active":"Original opening enabled");
    char memory_line[128];
    snprintf(memory_line,sizeof memory_line,"Startup memory: limit=%lld KiB, committed=%lld KiB, available=%lld KiB",
        (long long)(mkdd_launch_memory_limit / 1024),
        (long long)(mkdd_launch_memory_used / 1024),
        (long long)(mkdd_available_launch_memory / 1024));
    mkdd_boot_log(memory_line);
    if (mkdd_low_memory_launch) {
        char line[112];
        snprintf(line,sizeof line,"Insufficient application memory: %lld MiB available, need at least 45 MiB",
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
    mkdd_boot_log("Build ID: ARM-INPUT-17");
    bool new3ds=false;
    if (R_FAILED(APT_CheckNew3DS(&new3ds)) || !new3ds) { mkdd_boot_log("New 3DS check failed");return 1; }
    osSetSpeedupEnable(true);
    performance_add("new3ds_detected=1 enhanced_cpu_and_l2_requested=1 effective_state=unverified");
    performance_flush();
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
    u64 profile_time=trace_start,profile_clock=0;
    uint32_t profile_frames=0,profile_draws=0;
    unsigned previous_course_calls = 0;
    while (aptMainLoop()) {
        mkdd_runtime_input_capture();
        u64 now=osGetTime();
        if (now-profile_time>=10000) {
            uint32_t frames=__atomic_load_n(&g_mkdd_presented_frames,__ATOMIC_RELAXED);
            uint32_t draws=__atomic_load_n(&g_mkdd_pica_submissions,__ATOMIC_RELAXED);
            uint64_t clock=__atomic_load_n(&g_mkdd_clock_sample,__ATOMIC_RELAXED);
            double elapsed=(double)(now-profile_time)/1000.0;
            char profile_line[256];
            snprintf(profile_line,sizeof profile_line,
                "Profile: seconds=%.2f presentations=%lu submissions=%lu guest_ticks=%llu processing_ms=%.2f gpu_ms=%.2f intervals_ms_avg_p50_p95_p99=%.2f/%.2f/%.2f/%.2f",
                elapsed,(unsigned long)(frames-profile_frames),(unsigned long)(draws-profile_draws),
                (unsigned long long)(clock-profile_clock),
                __atomic_load_n(&g_mkdd_profile_cpu_us,__ATOMIC_RELAXED)/1000.0,
                __atomic_load_n(&g_mkdd_profile_gpu_us,__ATOMIC_RELAXED)/1000.0,
                __atomic_load_n(&mkdd_frame_stats_us[0],__ATOMIC_RELAXED)/1000.0,
                __atomic_load_n(&mkdd_frame_stats_us[1],__ATOMIC_RELAXED)/1000.0,
                __atomic_load_n(&mkdd_frame_stats_us[2],__ATOMIC_RELAXED)/1000.0,
                __atomic_load_n(&mkdd_frame_stats_us[3],__ATOMIC_RELAXED)/1000.0);
            mkdd_boot_log(profile_line);
            unsigned course_calls = __atomic_load_n(&mkdd_profile_hook_calls[0], __ATOMIC_RELAXED);
            const char *phase = course_calls != previous_course_calls ? "course-rendering" :
                (course_calls ? "post-course-or-loading" : "frontend-or-loading");
            previous_course_calls = course_calls;
            char sample[256];
            snprintf(sample, sizeof sample,
                "phase=%s wall_s=%.2f fps=%.2f gpu_draws_per_frame=%.2f min_interval_ms=%.2f max_interval_ms=%.2f app_free=%lu linear_free=%lu mask=%02X",
                phase, (double)(now-trace_start)/1000.0, (frames-profile_frames)/elapsed,
                frames != profile_frames ? (double)(draws-profile_draws)/(frames-profile_frames) : 0.0,
                __atomic_load_n(&mkdd_frame_stats_us[4],__ATOMIC_RELAXED)/1000.0,
                __atomic_load_n(&mkdd_frame_stats_us[3],__ATOMIC_RELAXED)/1000.0,
                (unsigned long)osGetMemRegionFree(MEMREGION_APPLICATION),
                (unsigned long)linearSpaceFree(), mkdd_profile_disable_mask);
            performance_add(sample);
            performance_add(profile_line);
            performance_cpu_breakdown();
            performance_flush();
            profile_time=now;profile_frames=frames;profile_draws=draws;profile_clock=clock;
        }
        if (mkdd_runtime_shutdown_services(&runtime,0)) {
            performance_flush();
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
            performance_add(line);
            snprintf(line,sizeof line,"CMPR misses: large-or-fallback=%lu metadata=%lu changed=%lu",
                (unsigned long)__atomic_exchange_n(&g_mkdd_cmpr_miss_cause[0],0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_cmpr_miss_cause[1],0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_cmpr_miss_cause[2],0,__ATOMIC_RELAXED));
            performance_add(line);
            snprintf(line,sizeof line,"Texture misses by format: I4=%lu I8=%lu IA4=%lu IA8=%lu RGB565=%lu RGB5A3=%lu RGBA8=%lu C4=%lu C8=%lu C14=%lu CMPR=%lu",
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_misses_by_format[0],0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_misses_by_format[1],0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_misses_by_format[2],0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_misses_by_format[3],0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_misses_by_format[4],0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_misses_by_format[5],0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_misses_by_format[6],0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_misses_by_format[8],0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_misses_by_format[9],0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_misses_by_format[10],0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_misses_by_format[14],0,__ATOMIC_RELAXED));
            performance_add(line);
            snprintf(line,sizeof line,"Profile hooks: mask=%02X course=%lu kart=%lu shadows=%lu particles=%lu",
                mkdd_profile_disable_mask,
                (unsigned long)__atomic_load_n(&mkdd_profile_hook_calls[0],__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&mkdd_profile_hook_calls[1],__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&mkdd_profile_hook_calls[2],__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&mkdd_profile_hook_calls[3],__ATOMIC_RELAXED));
            performance_add(line);
            snprintf(line,sizeof line,"Native course path=%u clear_quad_depth_fixes=%u whole_kart_culls=%u idle_edges=%llu",
                __atomic_load_n(&mkdd_native_course_fast_calls,__ATOMIC_RELAXED),
                __atomic_load_n(&mkdd_clear_quad_depth_fixes,__ATOMIC_RELAXED),
                __atomic_load_n(&mkdd_kart_tree_culls,__ATOMIC_RELAXED),
                (unsigned long long)__atomic_load_n(&g_mkdd_idle_edges,__ATOMIC_RELAXED));
            performance_add(line);
            snprintf(line,sizeof line,"Driver GPU state binds=%u reuses=%u uniform_reuses=%u",
                __atomic_load_n(&mkdd_driver_program_binds,__ATOMIC_RELAXED),
                __atomic_load_n(&mkdd_driver_program_reuses,__ATOMIC_RELAXED),
                __atomic_load_n(&mkdd_driver_uniform_reuses,__ATOMIC_RELAXED));
            performance_add(line);
            unsigned calc_ticks=__atomic_exchange_n(&mkdd_app_ticks[0],0,__ATOMIC_RELAXED);
            unsigned draw_ticks=__atomic_exchange_n(&mkdd_app_ticks[1],0,__ATOMIC_RELAXED);
            unsigned calc_calls=__atomic_exchange_n(&mkdd_app_calls[0],0,__ATOMIC_RELAXED);
            unsigned draw_calls=__atomic_exchange_n(&mkdd_app_calls[1],0,__ATOMIC_RELAXED);
            snprintf(line,sizeof line,"App work calc_calls=%u calc_ms=%.3f draw_calls=%u draw_ms=%.3f",
                calc_calls,calc_ticks*1000.0/SYSCLOCK_ARM11,draw_calls,draw_ticks*1000.0/SYSCLOCK_ARM11);
            performance_add(line);
            snprintf(line,sizeof line,"GPU draw submissions: %lu",
                (unsigned long)__atomic_load_n(&g_mkdd_pica_submissions,__ATOMIC_RELAXED));
            performance_add(line);
            snprintf(line,sizeof line,"GX texture fallbacks: %lu",
                (unsigned long)__atomic_load_n(&g_mkdd_texture_fallbacks,__ATOMIC_RELAXED));
            performance_add(line);
            log_gpu_queue();
            snprintf(line,sizeof line,"GX draw timing: samples=%lu feed_and_vertex_us=%lu material_and_submit_us=%lu",
                (unsigned long)__atomic_exchange_n(&g_mkdd_draw_samples,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_vertex_sample_us,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_submit_sample_us,0,__ATOMIC_RELAXED));
            performance_add(line);
            snprintf(line,sizeof line,"v44032 cross-primitive vertex reuse: hits=%lu eligible=%lu (4096-vertex batches)",
                (unsigned long)__atomic_exchange_n(&mkdd_cross_hits,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&mkdd_cache_eligible,0,__ATOMIC_RELAXED));
            performance_add(line);
            snprintf(line,sizeof line,"GX display lists: samples=%lu sampled_us=%lu",
                (unsigned long)__atomic_exchange_n(&g_mkdd_list_samples,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_list_us,0,__ATOMIC_RELAXED));
            performance_add(line);
            snprintf(line,sizeof line,"GX readback interval: calls=%lu us=%lu",
                (unsigned long)__atomic_exchange_n(&g_mkdd_readback_attempts,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_readback_us,0,__ATOMIC_RELAXED));
            performance_add(line);
            snprintf(line,sizeof line,"Audio service: %lu us",
                (unsigned long)__atomic_exchange_n(&g_mkdd_audio_us,0,__ATOMIC_RELAXED));
            performance_add(line);
            snprintf(line,sizeof line,"Texture profile: calls=%lu sampled=%lu sampled_decode_us=%lu sampled_upload_and_draw_us=%lu",
                (unsigned long)__atomic_exchange_n(&g_mkdd_textured_calls,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_texture_timed,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_decode_us,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_upload_us,0,__ATOMIC_RELAXED));
            performance_add(line);
            snprintf(line,sizeof line,"Texture cache: hits=%lu misses=%lu source_changed=%lu",
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_cache_hits,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_cache_misses,0,__ATOMIC_RELAXED),
                (unsigned long)__atomic_exchange_n(&g_mkdd_tex_source_changes,0,__ATOMIC_RELAXED));
            performance_add(line);
            snprintf(line,sizeof line,"Render path: draw_calls=%lu textured_draws=%lu unsupported=%lu texture_fallbacks=%lu cache_eligible=%lu cache_hits_cross=%lu",
                (unsigned long)__atomic_load_n(&g_mkdd_pica_draw_calls,__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&g_mkdd_textured_calls,__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&g_mkdd_unsupported_draws,__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&g_mkdd_texture_fallbacks,__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&mkdd_cache_eligible,__ATOMIC_RELAXED),
                (unsigned long)__atomic_load_n(&mkdd_cross_hits,__ATOMIC_RELAXED));
            performance_add(line);
            {
                unsigned dc=__atomic_load_n(&g_mkdd_decode_us,__ATOMIC_RELAXED);
                unsigned up=__atomic_load_n(&g_mkdd_upload_us,__ATOMIC_RELAXED);
                unsigned tc=__atomic_load_n(&g_mkdd_textured_calls,__ATOMIC_RELAXED);
                unsigned ts=__atomic_load_n(&g_mkdd_texture_timed,__ATOMIC_RELAXED);
                unsigned dl=__atomic_load_n(&g_mkdd_draw_samples,__ATOMIC_RELAXED);
                snprintf(line,sizeof line,"Render detail: decode_us=%u upload_us=%u textured_calls=%u timed=%u draw_samples=%u list_us=%lu list_samples=%lu",
                    dc,up,tc,ts,dl,
                    (unsigned long)__atomic_load_n(&g_mkdd_list_us,__ATOMIC_RELAXED),
                    (unsigned long)__atomic_load_n(&g_mkdd_list_samples,__ATOMIC_RELAXED));
                performance_add(line);
            }
            snprintf(line,sizeof line,"Memory: app_linear_free=%lu", (unsigned long)linearSpaceFree());
            performance_add(line);
        }
        svcSleepThread(10000000);
    }
    performance_flush();
    /* Do not run libctru user-space teardown while the guest and GSP
       event threads can still access the linear and application heaps. */
    svcExitProcess();
    return 0;
}



































