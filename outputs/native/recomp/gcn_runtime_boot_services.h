#pragma once
#include "gcn_runtime_3ds.h"
/* Experimental startup for a caller that already initialized gfx/Citro3D.
   This is not a game executable and does not guarantee successful boot. */
bool mkdd_runtime_boot_services(MkddRuntime *,size_t vertex_capacity,size_t stack_bytes,int priority);
bool mkdd_runtime_shutdown_services(MkddRuntime *,uint64_t timeout_ns);
