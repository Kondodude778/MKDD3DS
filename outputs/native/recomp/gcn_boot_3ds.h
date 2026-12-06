#pragma once
#include "gcn_disc_3ds.h"
#include "gcn_memory_3ds.h"
#include <stdbool.h>
/* Prepare IPL/apploader low memory and the FST for the PAL disc. */
bool mkdd_gcn_prepare_boot(GcnDisc *disc, mkdd_gcn_memory *memory);
