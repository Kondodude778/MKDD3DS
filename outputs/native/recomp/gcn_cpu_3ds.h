#pragma once

/* Clear host-side GameCube hardware SPR state before a fresh guest boot. */
void mkdd_cpu_reset(void);
