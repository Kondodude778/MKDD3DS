#include "race_time.h"
#include <stddef.h>

uint32_t mkdd_race_time_from_frames(uint32_t frames) {
    uint64_t milliseconds=(uint64_t)frames*1000u/60u;
    return milliseconds>MKDD_RACE_TIME_MAX_MS ? MKDD_RACE_TIME_MAX_MS : (uint32_t)milliseconds;
}
void mkdd_race_time_components(uint32_t milliseconds,uint32_t *minutes,uint32_t *seconds,uint32_t *millis) {
    if (minutes) *minutes=milliseconds/60000u;
    if (seconds) *seconds=(milliseconds/1000u)%60u;
    if (millis) *millis=milliseconds%1000u;
}
