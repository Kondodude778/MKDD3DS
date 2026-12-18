#pragma once
#include <stdbool.h>
#include "course_route.h"

/* Geometric checkpoint crossing only. Lap progression, shortcuts and reverse
 * driving rules still need the original game's sector logic. */
bool mkdd_checkpoint_crossing(const mkdd_checkpoint *checkpoint,
                              const mkdd_collision_vertex *from,
                              const mkdd_collision_vertex *to,
                              float max_vertical_distance,
                              float *movement_fraction);
