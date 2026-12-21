#ifndef BS_TIME_H
#define BS_TIME_H

#include <stdint.h>

int64_t bs_now_wall(void);
int64_t bs_now_mono(void);
int bs_local_day_start(int64_t timestamp, int64_t *out);

/* Test hook: pass -1 to restore real clocks. */
void bs_time_set_fixed_now(int64_t wall, int64_t mono);

#endif
