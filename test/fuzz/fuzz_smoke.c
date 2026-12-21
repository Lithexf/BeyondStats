#include "bs_validate.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Deterministic smoke corpus for the fuzz-friendly validation entry points.
 * It exercises arbitrary bytes and lengths; libFuzzer/AFL can call the same
 * functions later without changing their signatures. */
static uint32_t state = 0x9e3779b9u;
static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

int main(void)
{
    unsigned char buffer[520];
    for (int iteration = 0; iteration < 50000; ++iteration) {
        size_t length = next_random() % sizeof(buffer);
        for (size_t i = 0; i < sizeof(buffer); ++i)
            buffer[i] = (unsigned char)next_random();
        const char *text = (const char *)buffer;
        int year = 0, month = 0, day = 0;
        volatile int sink = 0;
        sink += bs_valid_release_name(text, length);
        sink += bs_valid_relative_filename(text, length);
        sink += bs_valid_zip_entry_name(text, length);
        sink += bs_valid_cache_key(text, length);
        sink += bs_parse_date_strict(text, length, &year, &month, &day);
        (void)sink;
    }
    puts("validation fuzz smoke ok");
    return 0;
}
