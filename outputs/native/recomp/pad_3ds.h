#pragma once
#include <3ds.h>
#include "hw/pad.h"

/* Converts a New 3DS input snapshot to the gcn-recomp GameCube pad format.
 * X stays separate for the user-requested held rear camera; it is not sent
 * as the GameCube X button. ZL maps to the GameCube X item button; ZR maps
 * to Z for swapping. The caller owns input polling and pad_set_state. */
struct MkddPadSnapshot { PadState pad; bool rear_view; };
MkddPadSnapshot mkdd_pad_from_3ds(u32 held,circlePosition circle,circlePosition cstick);
