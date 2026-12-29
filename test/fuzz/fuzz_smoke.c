#include "bs_validate.h"
#include "file_handler_config.h"
#include "lockscreen.h"
#include "stats_model.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Deterministic smoke corpus for the fuzz-friendly validation, config, and
 * cover-parser entry points (EPUB OPF XML, FB2 XML/base64, RFC 1952 gzip, and
 * ZIP/CBZ archive validation). Exercises arbitrary and grammar-seeded bytes so
 * ASan/UBSan catches memory or parsing bugs on malformed inputs. */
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

    /* Cover parser mutation smoke (AUD-106): mix raw random bytes with XML,
     * FB2 coverpage/binary, RFC 1952 gzip, and ZIP magic prefixes. */
    static const char *const seeds[] = {
        "<package><metadata><meta name=\"cover\" content=\"c1\"/></metadata>"
        "<manifest><item id=\"c1\" href=\"cover.jpg\" media-type=\"image/jpeg\"/></manifest>",
        "<FictionBook><description><title-info><coverpage>"
        "<image l:href=\"#c.png\"/></coverpage></title-info></description>"
        "<binary id=\"c.png\" content-type=\"image/png\">iVBORw0KGgo=</binary></FictionBook>",
        "\x1f\x8b\x08\x00\x00\x00\x00\x00\x00\x03",
        "PK\x03\x04\x14\x00\x00\x00\x08\x00"
    };
    for (int iteration = 0; iteration < 5000; ++iteration) {
        size_t length = next_random() % sizeof(buffer);
        if ((iteration & 3) != 0) {
            const char *seed = seeds[iteration % 4];
            size_t seed_len = (iteration % 4 == 2 || iteration % 4 == 3)
                                  ? 10u
                                  : strlen(seed);
            if (seed_len > sizeof(buffer))
                seed_len = sizeof(buffer);
            memcpy(buffer, seed, seed_len);
            if (length < seed_len)
                length = seed_len;
            for (size_t i = seed_len; i < length; ++i)
                buffer[i] = (unsigned char)next_random();
            /* Mutate 1..4 bytes inside the seeded prefix too. */
            unsigned flips = 1u + (next_random() % 4u);
            for (unsigned f = 0; f < flips && length > 0; ++f) {
                size_t pos = next_random() % length;
                buffer[pos] ^= (unsigned char)(1u + (next_random() % 255u));
            }
        } else {
            for (size_t i = 0; i < length; ++i)
                buffer[i] = (unsigned char)next_random();
        }
        bs_fuzz_cover_parsers(buffer, length);
    }

    /* Lock-screen BMP renderer & stb_image cover-decode mutation smoke. */
    for (int iteration = 0; iteration < 32; ++iteration) {
        size_t length = 16u + (next_random() % (sizeof(buffer) - 16u));
        for (size_t i = 0; i < length; ++i)
            buffer[i] = (unsigned char)next_random();
        if ((iteration & 1) == 0 && length > 20) {
            /* Seed JPEG/PNG headers inside the cover payload slice. */
            buffer[0] = 6;
            buffer[1] = 6;
            if ((iteration & 2) == 0) {
                buffer[14] = 0xFF;
                buffer[15] = 0xD8;
                buffer[16] = 0xFF;
            } else {
                static const unsigned char png_sig[8] = {
                    0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A
                };
                memcpy(buffer + 14, png_sig, sizeof(png_sig));
            }
        }
        bs_fuzz_lockscreen_render(buffer, length);
    }

    puts("validation & cover-parser fuzz smoke ok");
    return 0;
}
