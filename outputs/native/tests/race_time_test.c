#include "race_time.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    uint32_t minutes,seconds,millis;
    assert(mkdd_race_time_from_frames(1)==16);
    assert(mkdd_race_time_from_frames(59)==983);
    assert(mkdd_race_time_from_frames(60)==1000);
    assert(mkdd_race_time_from_frames(UINT32_MAX)==MKDD_RACE_TIME_MAX_MS);
    mkdd_race_time_components(123456,&minutes,&seconds,&millis);
    assert(minutes==2 && seconds==3 && millis==456);
    puts("RaceTime: 60 Hz frame conversion, cap and display components passed");return 0;
}
