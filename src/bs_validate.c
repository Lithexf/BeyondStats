#include "bs_validate.h"

#include "db_util.h"

#include <string.h>

int bs_valid_release_name(const char *value, size_t length)
{
    if (!value || length < 1 || length > 128)
        return 0;
    unsigned char first = (unsigned char)value[0];
    if (!((first >= 'A' && first <= 'Z') || (first >= 'a' && first <= 'z')
          || (first >= '0' && first <= '9')))
        return 0;
    for (size_t i = 0; i < length; ++i) {
        unsigned char c = (unsigned char)value[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
              || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return 0;
        if (c == '.' && i + 1 < length && value[i + 1] == '.')
            return 0;
    }
    return 1;
}

int bs_valid_relative_filename(const char *value, size_t length)
{
    if (!value || length < 1 || length > 255 || value[0] == '.')
        return 0;
    for (size_t i = 0; i < length; ++i) {
        unsigned char c = (unsigned char)value[i];
        if (c < 0x20 || c == 0x7f || c == '/' || c == '\\')
            return 0;
        if (c == '.' && i + 1 < length && value[i + 1] == '.')
            return 0;
    }
    return 1;
}

int bs_valid_zip_entry_name(const char *value, size_t length)
{
    if (!value || length < 1 || length > 511 || value[0] == '/')
        return 0;
    if (length >= 2 && value[1] == ':')
        return 0;
    size_t component = 0;
    for (size_t i = 0; i <= length; ++i) {
        char c = i < length ? value[i] : '/';
        unsigned char u = (unsigned char)c;
        if (i < length && (u < 0x20 || u == 0x7f || c == '\\'))
            return 0;
        if (c == '/') {
            if (component == 0 || (component == 2 && value[i - 2] == '.'
                                   && value[i - 1] == '.')
                || (component == 1 && value[i - 1] == '.')
                || (component == 8
                    && memcmp(value + i - component, "__MACOSX", 8) == 0)
                || (component >= 2 && value[i - component] == '.'
                    && value[i - component + 1] == '_')) {
                return 0;
            }
            component = 0;
        } else {
            ++component;
        }
    }
    return 1;
}

int bs_valid_cache_key(const char *value, size_t length)
{
    if (!value || length < 1 || length > 128)
        return 0;
    for (size_t i = 0; i < length; ++i) {
        unsigned char c = (unsigned char)value[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
              || (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return 0;
    }
    return 1;
}

int bs_parse_date_strict(const char *value, size_t length,
                         int *year, int *month, int *day)
{
    if (!value || length != 10 || value[4] != '-' || value[7] != '-')
        return 0;
    for (size_t i = 0; i < length; ++i) {
        if (i == 4 || i == 7)
            continue;
        if (value[i] < '0' || value[i] > '9')
            return 0;
    }
    int y = (value[0] - '0') * 1000 + (value[1] - '0') * 100
          + (value[2] - '0') * 10 + value[3] - '0';
    int m = (value[5] - '0') * 10 + value[6] - '0';
    int d = (value[8] - '0') * 10 + value[9] - '0';
    if (m < 1 || m > 12 || d < 1 || d > bs_days_in_month(y, m))
        return 0;
    if (year)
        *year = y;
    if (month)
        *month = m;
    if (day)
        *day = d;
    return 1;
}
