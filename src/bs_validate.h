#ifndef BS_VALIDATE_H
#define BS_VALIDATE_H

#include <stddef.h>

int bs_valid_release_name(const char *value, size_t length);
int bs_valid_relative_filename(const char *value, size_t length);
int bs_valid_zip_entry_name(const char *value, size_t length);
int bs_valid_cache_key(const char *value, size_t length);
int bs_parse_date_strict(const char *value, size_t length,
                         int *year, int *month, int *day);

#endif
