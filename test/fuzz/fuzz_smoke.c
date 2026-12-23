#include "bs_validate.h"
#include "file_handler_config.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Deterministic smoke corpus for the fuzz-friendly validation and parser entry
 * points. It exercises arbitrary bytes and lengths; libFuzzer/AFL can call the
 * same functions later without changing their signatures. */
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

    static const char *const formats[] = {"epub", "fb2", "cbz"};
    for (int iteration = 0; iteration < 10000; ++iteration) {
        size_t length = next_random() % sizeof(buffer);
        for (size_t i = 0; i < length; ++i) {
            unsigned r = next_random() % 40;
            if (r == 0)
                buffer[i] = '\n';
            else if (r == 1)
                buffer[i] = ':';
            else if (r == 2)
                buffer[i] = ',';
            else if (r == 3)
                buffer[i] = '#';
            else if (r == 4)
                buffer[i] = '\0';
            else
                buffer[i] = (unsigned char)(32 + (next_random() % 95));
        }
        handler_config_result res;
        memset(&res, 0, sizeof(res));
        patch_handler_config((const char *)buffer, length,
                             formats[iteration % 3], "beyondstats-handler.app",
                             iteration & 1, &res);
        free_handler_config(&res);
    }
    puts("validation fuzz smoke ok");
    return 0;
}
