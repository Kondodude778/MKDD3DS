#pragma once
#include <stdbool.h>

/* NDSP must already be initialized by the caller. */
bool mkdd_music_start(const char *asset_path);
void mkdd_music_update(void);
bool mkdd_music_is_active(void);
void mkdd_music_stop(void);
/* Call after ndspExit so the DSP can no longer reference the buffers. */
void mkdd_music_shutdown(void);
