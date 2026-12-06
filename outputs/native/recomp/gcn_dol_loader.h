#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "gcn_memory_3ds.h"

typedef struct { uint32_t entry,bss_address,bss_size,sections_loaded; } mkdd_dol_info;
/* Loads a validated DOL's sections into GameCube memory. This does not create
 * CPU state, run game code or implement the GameCube hardware services. */
bool mkdd_gcn_load_dol(FILE *file,mkdd_gcn_memory *memory,mkdd_dol_info *info);
