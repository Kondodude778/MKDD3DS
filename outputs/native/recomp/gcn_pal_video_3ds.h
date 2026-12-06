#pragma once
#include "gcn_memory_3ds.h"
#include <stdbool.h>
/* PAL GM4P01 only: align JFramework's initial video mode with PAL boot. */
bool mkdd_gcn_pal_video_boot_compat(mkdd_gcn_memory *);
