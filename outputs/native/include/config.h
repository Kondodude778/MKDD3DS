#pragma once
#include <stdbool.h>
#include <stdio.h>

#ifndef MKDD_ASSET_ROOT
#define MKDD_ASSET_ROOT "sdmc:/3ds/mkdd/assets"
#endif
#define MKDD_SAVE_ROOT  "sdmc:/3ds/mkdd/saves"
#define MKDD_CONFIG_ROOT "sdmc:/3ds/mkdd/config"

FILE *mkdd_asset_open(const char *relative_path);
/* Returns the first required SD-relative game file that cannot be opened. */
const char *mkdd_missing_game_asset(void);
