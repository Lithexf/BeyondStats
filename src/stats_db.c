#include "stats_db.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static double q_double(sqlite3 *db, const char *sql)
{
    sqlite3_stmt *st = NULL;
    double v = 0;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK &&
        sqlite3_step(st) == SQLITE_ROW)
        v = sqlite3_column_double(st, 0);
    sqlite3_finalize(st);
    return v;
}

static int is_leap(int year)
{
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

static int days_in_month(int year, int month)
{
    static const unsigned char days[] =
        {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12)
        return 0;
    return days[month - 1] + (month == 2 && is_leap(year));
}

static int parse_date(const char *text, struct tm *out)
{
    int i;
    if (!text || strlen(text) != 10 || text[4] != '-' || text[7] != '-')
        return 0;
    for (i = 0; i < 10; ++i)
        if (i != 4 && i != 7 && (text[i] < '0' || text[i] > '9'))
            return 0;
    int year = (text[0] - '0') * 1000 + (text[1] - '0') * 100
             + (text[2] - '0') * 10 + text[3] - '0';
    int mon = (text[5] - '0') * 10 + text[6] - '0';
    int mday = (text[8] - '0') * 10 + text[9] - '0';
    if (mon < 1 || mon > 12 || mday < 1 || mday > days_in_month(year, mon))
        return 0;
    memset(out, 0, sizeof(*out));
    out->tm_year = year - 1900;
    out->tm_mon = mon - 1;
    out->tm_mday = mday;
    return 1;
}

int stats_overall(sqlite3 *db, overall_stats *o)
{
    if (!o)
        return -1;
    memset(o, 0, sizeof(*o));
    if (!db)
        return -1;
    o->total_hours = q_double(db, "SELECT SUM(active_seconds)/3600.0 FROM sessions");
    /* recovered = 1 is a wall-clock estimate, not measured reading: it stays in
     * the totals but must not skew the derived metrics.
     * Re-merge rows that tracker.c split across local midnight (same book,
     * contiguous timestamps crossing a local date boundary), then count only
     * sessions strictly longer than MIN_SESSION_SECONDS (> 1 minute) so
     * accidental or brief book opens do not distort avg_session_min. */
    {
        sqlite3_stmt *sst = NULL;
        const char *session_sql =
            "WITH ordered AS ("
            "  SELECT book_id, start_time, end_time, active_seconds,"
            "    LAG(end_time) OVER ("
            "      PARTITION BY book_id ORDER BY start_time"
            "    ) AS prev_end"
            "  FROM sessions"
            "  WHERE recovered = 0"
            "),"
            "flagged AS ("
            "  SELECT book_id, start_time, active_seconds,"
            "    CASE WHEN prev_end + 1 = start_time"
            "      AND date(prev_end,'unixepoch','localtime')"
            "          != date(start_time,'unixepoch','localtime')"
            "    THEN 0 ELSE 1 END AS is_new"
            "  FROM ordered"
            "),"
            "grouped AS ("
            "  SELECT book_id, active_seconds,"
            "    SUM(is_new) OVER ("
            "      PARTITION BY book_id ORDER BY start_time"
            "      ROWS UNBOUNDED PRECEDING"
            "    ) AS grp"
            "  FROM flagged"
            "),"
            "logical_sessions AS ("
            "  SELECT book_id, SUM(active_seconds) AS active_seconds"
            "  FROM grouped"
            "  GROUP BY book_id, grp"
            ")"
            "SELECT COUNT(*), IFNULL(AVG(active_seconds)/60.0, 0.0)"
            " FROM logical_sessions"
            " WHERE active_seconds > ?1";
        if (sqlite3_prepare_v2(db, session_sql, -1, &sst, NULL) == SQLITE_OK) {
            sqlite3_bind_int(sst, 1, MIN_SESSION_SECONDS);
            if (sqlite3_step(sst) == SQLITE_ROW) {
                o->session_count = sqlite3_column_int(sst, 0);
                o->avg_session_min = sqlite3_column_double(sst, 1);
            }
        }
        sqlite3_finalize(sst);
    }
    double mins = q_double(db,
        "SELECT SUM(s.active_seconds)/60.0 FROM sessions s"
        " JOIN books b ON b.book_id=s.book_id"
        " WHERE s.pages_start IS NOT NULL AND s.pages_end IS NOT NULL"
        " AND b.npage > 0 AND s.active_seconds > 0 AND s.recovered = 0");
    double pages = q_double(db,
        "SELECT SUM(s.pages_end - s.pages_start) FROM sessions s"
        " JOIN books b ON b.book_id=s.book_id"
        " WHERE s.pages_start IS NOT NULL AND s.pages_end > s.pages_start"
        " AND b.npage > 0 AND s.active_seconds > 0 AND s.recovered = 0");
    if (mins > 0)
        o->pages_per_min = pages / mins;
    o->books_total = (int)q_double(db, "SELECT COUNT(*) FROM books");
    o->books_finished = (int)q_double(db,
        "SELECT COUNT(*) FROM books WHERE completed = 1");
    o->today_secs = (int)q_double(db,
        "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
        " WHERE date(end_time,'unixepoch','localtime') = date('now','localtime')");
    o->today_pages = (int)q_double(db,
        "SELECT IFNULL(SUM(pages_end - pages_start),0) FROM sessions"
        " WHERE pages_start IS NOT NULL AND pages_end > pages_start"
        " AND date(end_time,'unixepoch','localtime') = date('now','localtime')");
    o->week_secs = (int)q_double(db,
        "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
        " WHERE end_time >= strftime('%s','now','localtime','start of day','-6 days','utc')");
    o->week_pages = (int)q_double(db,
        "SELECT IFNULL(SUM(pages_end - pages_start),0) FROM sessions"
        " WHERE pages_start IS NOT NULL AND pages_end > pages_start"
        " AND end_time >= strftime('%s','now','localtime','start of day','-6 days','utc')");

    /* Streak: consecutive reading days up to today (or yesterday). */
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT date(end_time,'unixepoch','localtime') d FROM sessions"
        " WHERE date(end_time,'unixepoch','localtime') <= date('now','localtime')"
        " GROUP BY d HAVING SUM(active_seconds) >= 60 ORDER BY d DESC";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK) {
        /* Compare noon to noon: "now" would let a day-before-yesterday entry
         * still look like a 1.5-day gap shortly after midnight. */
        time_t now = time(NULL);
        struct tm tnow;
        if (localtime_r(&now, &tnow) != NULL) {
            tnow.tm_hour = 12;
            tnow.tm_min = 0;
            tnow.tm_sec = 0;
            tnow.tm_isdst = -1;
            int streak = 0;
            time_t expect = mktime(&tnow);
            while (expect != (time_t)-1 && sqlite3_step(st) == SQLITE_ROW) {
                const char *d = (const char *)sqlite3_column_text(st, 0);
                struct tm tm;
                if (!parse_date(d, &tm))
                    break;
                tm.tm_hour = 12;
                tm.tm_isdst = -1;
                time_t day = mktime(&tm);
                if (day == (time_t)-1)
                    break;
                double diff = difftime(expect, day) / 86400.0;
                if (streak == 0 && diff < -0.4)
                    continue; /* guard against clock skew into the future */
                if (streak == 0 && diff > 1.6)
                    break; /* read neither today nor yesterday -> streak 0 */
                if (streak > 0 && (diff < 0.4 || diff > 1.6))
                    break;
                streak++;
                expect = day;
            }
            o->streak_days = streak;
        }
    }
    sqlite3_finalize(st);
    return 0;
}

void stats_book_progress(sqlite3 *db, int64_t bookid, int64_t *secs,
                         double *pages_per_min, int *tracked_pages)
{
    if (secs)
        *secs = 0;
    if (pages_per_min)
        *pages_per_min = 0;
    if (tracked_pages)
        *tracked_pages = 0;
    if (!db)
        return;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT IFNULL(SUM(s.active_seconds),0),"
        " IFNULL(SUM(CASE WHEN s.pages_start IS NOT NULL"
        "   AND s.pages_end > s.pages_start AND s.active_seconds > 0"
        "   AND s.recovered = 0 AND b.npage > 0"
        "   THEN s.pages_end - s.pages_start END),0),"
        " IFNULL(SUM(CASE WHEN s.pages_start IS NOT NULL"
        "   AND s.pages_end IS NOT NULL AND s.recovered = 0 AND b.npage > 0"
        "   THEN s.active_seconds END),0)"
        " FROM sessions s LEFT JOIN books b ON b.book_id=s.book_id"
        " WHERE s.book_id = ?1";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK) {
        sqlite3_bind_int64(st, 1, bookid);
        if (sqlite3_step(st) == SQLITE_ROW) {
            if (secs)
                *secs = sqlite3_column_int64(st, 0);
            double pages = sqlite3_column_double(st, 1);
            double s = sqlite3_column_double(st, 2);
            if (tracked_pages)
                *tracked_pages = (int)pages;
            if (s > 0 && pages_per_min)
                *pages_per_min = pages / (s / 60.0);
        }
    }
    sqlite3_finalize(st);
}

void stats_book(sqlite3 *db, int64_t bookid, int64_t *secs, double *pages_per_min)
{
    stats_book_progress(db, bookid, secs, pages_per_min, NULL);
}
