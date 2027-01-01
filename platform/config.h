#pragma once
#include <stdbool.h>
#include <stdio.h>

#ifndef MKDD_ASSET_ROOT
#define MKDD_ASSET_ROOT "sdmc:/3ds/mkdd/assets"
#endif
#define MKDD_SAVE_ROOT  "sdmc:/3ds/mkdd/saves"
#define MKDD_CONFIG_ROOT "sdmc:/3ds/mkdd/config"

/* The New 3DS has one PICA200. Rendering the full race twice for stereoscopic
   output can collapse the experimental port below one frame per second. Keep
   the playable mono path as the default; stereo can be re-enabled for a
   performance comparison once the race renderer is fast enough. */
#ifndef MKDD_ENABLE_STEREO
#define MKDD_ENABLE_STEREO 0
#endif

FILE *mkdd_asset_open(const char *relative_path);
/* Returns the first required SD-relative game file that cannot be opened. */
const char *mkdd_missing_game_asset(void);
