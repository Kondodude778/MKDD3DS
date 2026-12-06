#pragma once
#include "gcn_runtime_3ds.h"
#include <stdbool.h>
#include <stdint.h>
/* Experimental output path. Pass zero to process the DSP boot-mail protocol,
   or a verified JAudio hash for direct attachment. Caller must pump at the
   guest audio clock and stop before destroying the runtime. */
bool mkdd_runtime_audio_start(MkddRuntime *runtime, uint32_t ucode_hash, unsigned rate);
bool mkdd_runtime_audio_pump(MkddRuntime *runtime);
int mkdd_runtime_audio_tick(MkddRuntime *runtime, uint64_t guest_ticks, unsigned rate);
void mkdd_runtime_audio_stop(MkddRuntime *runtime);
