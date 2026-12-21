#ifndef DB_UTIL_H
#define DB_UTIL_H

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
    int i;
    if (!text || strlen(text) != 10 || text[4] != '-' || text[7] != '-')
        return 0;
    for (i = 0; i < 10; ++i)
        if (i != 4 && i != 7 && (text[i] < '0' || text[i] > '9'))
            return 0;
    int y = (text[0] - '0') * 1000 + (text[1] - '0') * 100
          + (text[2] - '0') * 10 + text[3] - '0';
    int m = (text[5] - '0') * 10 + text[6] - '0';
    int d = (text[8] - '0') * 10 + text[9] - '0';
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
    sqlite3_busy_timeout(db, 1000);
    return db;
}

#endif
