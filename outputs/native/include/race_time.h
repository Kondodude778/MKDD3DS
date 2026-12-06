#pragma once
#include <stdint.h>

/* Timing conversion follows RaceTime::setFrame/get in doldecomp/mkdd. */
#define MKDD_RACE_TIME_MAX_MS 5999999u
uint32_t mkdd_race_time_from_frames(uint32_t frames);
void mkdd_race_time_components(uint32_t milliseconds,uint32_t *minutes,uint32_t *seconds,uint32_t *millis);
