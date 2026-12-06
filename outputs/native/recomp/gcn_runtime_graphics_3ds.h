#pragma once
#include "gcn_runtime_3ds.h"

/* Experimental converted GX output. The caller owns gfx/Citro3D startup and
   shutdown, and must serialize all graphics operations with guest execution.
   Begin the initial frame before running the guest; GX display-copy commands
   present it, while supported color texture copies write back tiled RAM data. */
bool mkdd_runtime_graphics_attach(MkddRuntime *runtime,size_t vertex_capacity);
bool mkdd_runtime_graphics_begin(MkddRuntime *runtime,uint32_t clear_rgba);
bool mkdd_runtime_graphics_present(MkddRuntime *runtime);
bool mkdd_runtime_graphics_detach(MkddRuntime *runtime);
