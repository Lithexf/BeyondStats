#include "bs_time.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static void check_day(const char *zone, int64_t noon, int64_t expected_start,
                      int64_t expected_length)
{
    setenv("TZ", zone, 1);
    tzset();
    int64_t start = 0;
    assert(bs_local_day_start(noon, &start) == 0);
    assert(start == expected_start);
    int64_t next_start = 0;
    assert(bs_local_day_start(start + expected_length + 43200, &next_start) == 0);
    assert(next_start - start == expected_length);
}

int main(void)
{
    bs_time_set_fixed_now(1700000000, 12345);
    assert(bs_now_wall() == 1700000000);
    assert(bs_now_mono() == 12345);
    bs_time_set_fixed_now(-1, -1);
    assert(bs_now_wall() > 1700000000);
    assert(bs_local_day_start(1700000000, NULL) == -1);

    check_day("America/New_York", 1710086400, 1710046800, 23 * 3600);
    check_day("America/New_York", 1730653200, 1730606400, 25 * 3600);
    check_day("Europe/Berlin", 1711879200, 1711839600, 23 * 3600);
    check_day("Europe/Berlin", 1730026800, 1729980000, 25 * 3600);
    check_day("UTC", 1704110400, 1704067200, 24 * 3600);

    puts("all time tests ok");
    return 0;
}
