#define _POSIX_C_SOURCE 200809L

#include "bs_time.h"

#include <time.h>

static int fixed_clock;
static int64_t fixed_wall;
static int64_t fixed_mono;

void bs_time_set_fixed_now(int64_t wall, int64_t mono)
{
    fixed_clock = wall >= 0;
    fixed_wall = wall;
    fixed_mono = mono;
}

int64_t bs_now_wall(void)
{
    return fixed_clock ? fixed_wall : (int64_t)time(NULL);
}

int64_t bs_now_mono(void)
{
    if (fixed_clock)
        return fixed_mono;
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0)
        return (int64_t)ts.tv_sec;
    return (int64_t)time(NULL);
}

int bs_local_day_start(int64_t timestamp, int64_t *out)
{
    if (!out)
        return -1;
    time_t input = (time_t)timestamp;
    struct tm local;
    if (localtime_r(&input, &local) == NULL)
        return -1;
    local.tm_hour = 0;
    local.tm_min = 0;
    local.tm_sec = 0;
    local.tm_isdst = -1;
    time_t start = mktime(&local);
    if (start == (time_t)-1)
        return -1;
    *out = (int64_t)start;
    return 0;
}
