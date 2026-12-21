#include "bs_validate.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int release(const char *s)
{
    return bs_valid_release_name(s, strlen(s));
}

static int relative(const char *s)
{
    return bs_valid_relative_filename(s, strlen(s));
}

static int zip_entry(const char *s)
{
    return bs_valid_zip_entry_name(s, strlen(s));
}

static int cache_key(const char *s)
{
    return bs_valid_cache_key(s, strlen(s));
}

int main(void)
{
    assert(release("v1.3.2"));
    assert(release("3cace1e"));
    assert(release("A"));
    assert(!release(""));
    assert(!release("-v1"));
    assert(!release("_v1"));
    assert(!release(".hidden"));
    assert(!release("v1..2"));
    assert(!release("../escape"));
    assert(!release("a/b"));
    assert(!release("a b"));
    char long_name[160];
    memset(long_name, 'a', sizeof(long_name));
    long_name[129] = '\0';
    assert(!release(long_name));
    long_name[128] = '\0';
    assert(release(long_name));

    assert(relative("manifest"));
    assert(relative("cover-01.png"));
    assert(!relative(""));
    assert(!relative("."));
    assert(!relative(".."));
    assert(!relative("../escape"));
    assert(!relative("a/b"));
    assert(!relative("a\\b"));
    assert(!relative(".hidden"));
    assert(!relative("bad\nname"));
    assert(!bs_valid_relative_filename("abc\0def", 7));

    assert(zip_entry("OPS/content.opf"));
    assert(zip_entry("images/my cover.png"));
    assert(!zip_entry(""));
    assert(!zip_entry("/etc/passwd"));
    assert(!zip_entry("C:/windows"));
    assert(!zip_entry("../escape"));
    assert(!zip_entry("a//b"));
    assert(!zip_entry("a/./b"));
    assert(!zip_entry("a\\b"));
    assert(!zip_entry("__MACOSX/._cover.png"));
    assert(!zip_entry("comic/._001.jpg"));
    assert(!zip_entry("bad\x01name"));
    assert(!bs_valid_zip_entry_name("ab\0cd", 5));

    assert(cache_key("1aa"));
    assert(cache_key("dead_beef-01"));
    assert(!cache_key(""));
    assert(!cache_key("../escape"));
    assert(!cache_key("a/b"));
    assert(!cache_key("a b"));
    char long_key[140];
    memset(long_key, 'a', sizeof(long_key));
    long_key[129] = '\0';
    assert(!cache_key(long_key));
    long_key[128] = '\0';
    assert(cache_key(long_key));

    int y = 0, m = 0, d = 0;
    assert(bs_parse_date_strict("2024-02-29", 10, &y, &m, &d));
    assert(y == 2024 && m == 2 && d == 29);
    assert(!bs_parse_date_strict("2024-02-31", 10, NULL, NULL, NULL));
    assert(!bs_parse_date_strict("2023-02-29", 10, NULL, NULL, NULL));
    assert(!bs_parse_date_strict("2024-13-01", 10, NULL, NULL, NULL));
    assert(!bs_parse_date_strict("2024-1-01", 10, NULL, NULL, NULL));
    assert(!bs_parse_date_strict("2024-01-0a", 10, NULL, NULL, NULL));
    assert(!bs_parse_date_strict("2024-01-01x", 11, NULL, NULL, NULL));
    assert(!bs_parse_date_strict(NULL, 10, NULL, NULL, NULL));

    puts("all validation tests ok");
    return 0;
}
