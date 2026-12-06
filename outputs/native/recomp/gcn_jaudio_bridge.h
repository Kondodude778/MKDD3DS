#pragma once
#include "gcn_dsp_3ds.h"
#include <stdint.h>
/* Experimental single-threaded bridge; initialize checked guest memory first. */
int mkdd_jaudio_attach(MkddDsp *dsp, uint32_t ucode_hash);
int mkdd_jaudio_attach_boot(MkddDsp *dsp);
void mkdd_jaudio_detach(MkddDsp *dsp);
