#pragma once
#include "gcn_si_3ds.h"
#ifdef __cplusplus
extern "C" {
#endif
void mkdd_runtime_input_start(void);
void mkdd_runtime_input_sample(MkddSi *si);
void mkdd_runtime_input_capture(void);
void mkdd_runtime_input_stop(void);
#ifdef __cplusplus
}
#endif
