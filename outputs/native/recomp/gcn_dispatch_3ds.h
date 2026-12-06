#pragma once
#include "recomp.h"
int mkdd_recomp_dispatch_init(void);
void mkdd_recomp_dispatch_shutdown(void);
RecompFn mkdd_recomp_find(uint32_t address);
