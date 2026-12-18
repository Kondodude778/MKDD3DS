#include <3ds.h>
#include <stdio.h>
extern "C" {
#include "gcn_runtime_audio_3ds.h"
#include "gcn_audio_3ds.h"
#include "gcn_jaudio_bridge.h"
#include "gcn_audio_clock.h"
#include "gcn_audio_mixer.h"
}
static MkddRuntime *owner;
static MkddAudio *output;
static MkddAudioClock audio_clock;
static MkddAudioMixer mixer;
static unsigned output_rate;
static bool ndsp_active;
extern "C" unsigned mkdd_profile_disable_mask;
static int profile_discard_pcm(void *,const uint8_t *,size_t frames) {
    return frames ? 1 : 0;
}
extern "C" bool mkdd_runtime_audio_start(MkddRuntime *runtime, uint32_t hash, unsigned rate) {
    if (!runtime || !runtime->initialized || owner || (rate!=32000 && rate!=48000)) return false;
    ndsp_active=R_SUCCEEDED(ndspInit());
    if (ndsp_active) output=mkdd_audio_open(rate);
    if (!output) {
        if (ndsp_active) ndspExit();
        ndsp_active=false;
        FILE *flag=fopen("sdmc:/3ds/mkdd/config/silent-benchmark.debug","rb");
        if (!flag) return false;
        fclose(flag);
    }
    bool attached=hash ? mkdd_jaudio_attach(&runtime->dsp,hash) : mkdd_jaudio_attach_boot(&runtime->dsp);
    if (!attached) {
        if (output) mkdd_audio_close(output);
        output=nullptr;
        if (ndsp_active) ndspExit();
        return false;
    }
    if (output) {
        mkdd_audio_mixer_init(&mixer,&runtime->ai,&runtime->dtk,mkdd_audio_dma_sink,output,rate);
        mkdd_dsp_set_audio_sink(&runtime->dsp,
            (mkdd_profile_disable_mask&32u) ? profile_discard_pcm : mkdd_audio_mixer_sink,
            (mkdd_profile_disable_mask&32u) ? nullptr : &mixer);
    }
    audio_clock={}; output_rate=rate; owner=runtime;runtime->audio_failed=false;runtime->audio_active=true;return true;
}
extern "C" int mkdd_runtime_audio_tick(MkddRuntime *runtime, uint64_t ticks, unsigned rate) {
    if (!runtime || runtime!=owner || !mkdd_ai_advance(&runtime->ai,ticks) || rate!=mkdd_ai_dma_rate(&runtime->ai)) return -1;
    if (rate!=output_rate && !audio_clock.running) {
        if (output && !mkdd_audio_set_rate(output,rate)) return 0;
        output_rate=rate;
        mixer.output_rate=rate; mixer.phase=0;
    }
    return mkdd_audio_clock_step(&audio_clock,&runtime->dsp,ticks,rate);
}
extern "C" bool mkdd_runtime_audio_pump(MkddRuntime *runtime) {
    return runtime && runtime==owner && mkdd_dsp_audio_pump(&runtime->dsp);
}
extern "C" void mkdd_runtime_audio_stop(MkddRuntime *runtime) {
    if (!runtime || runtime!=owner) return;
    runtime->audio_active=false;
    mkdd_dsp_set_audio_sink(&runtime->dsp,nullptr,nullptr);
    mkdd_jaudio_detach(&runtime->dsp);
    if (output) mkdd_audio_close(output);
    output=nullptr;
    owner=nullptr;
    if (ndsp_active) ndspExit();
}
