#ifndef DB_UTIL_H
#define DB_UTIL_H

#include "bs_validate.h"

#include <sqlite3.h>
#include <string.h>

/* Shared, internal helpers for the read-only firmware database and ISO dates. */

static inline int bs_is_leap_year(int year)
{
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

static inline int bs_days_in_month(int year, int month)
{
    static const unsigned char days[] =
        {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12)
        return 0;
    return days[month - 1] + (month == 2 && bs_is_leap_year(year));
}

/* Parse a strict, calendar-valid YYYY-MM-DD date. */
static inline int bs_parse_date(const char *text, int *year, int *month,
                                int *day)
{
    if (!text)
        return 0;
    return bs_parse_date_strict(text, strlen(text), year, month, day);
}

/* Always open the firmware library briefly and read-only. */
static inline sqlite3 *bs_open_explorer(const char *path)
{
    sqlite3 *db = NULL;
    if (!path || !*path
        || sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK) {
        if (db)
            sqlite3_close(db);
        return NULL;
    }
    sqlite3_busy_timeout(db, 5000);
    return db;
}

#endif
