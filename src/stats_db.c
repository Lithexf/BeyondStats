#include "stats_db.h"
#include "db_util.h"
#include <limits.h>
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

static int64_t q_int64(sqlite3 *db, const char *sql)
{
    sqlite3_stmt *st = NULL;
    int64_t v = 0;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK &&
        sqlite3_step(st) == SQLITE_ROW)
        v = sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    return v;
}

/* Shared logical-session rule used by overall and per-book aggregates.
 * bookid == 0 means all books. Consecutive positive rows for the same book
 * separated by <= SESSION_MERGE_GAP_SECONDS (covering midnight splits and
 * brief exits such as checking stats or Home) merge into one logical session;
 * recovered and zero-second rows are excluded. */
static int logical_session_stats(sqlite3 *db, int64_t bookid,
                                 int *positive_count, int *long_count,
                                 double *avg_long_minutes)
{
    if (positive_count)
        *positive_count = 0;
    if (long_count)
        *long_count = 0;
    if (avg_long_minutes)
        *avg_long_minutes = 0.0;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "WITH ordered AS ("
        "  SELECT book_id, start_time, end_time, active_seconds,"
        "    MAX(end_time) OVER ("
        "      PARTITION BY book_id ORDER BY start_time"
        "      ROWS BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING"
        "    ) AS prev_end"
        "  FROM sessions"
        "  WHERE recovered = 0 AND active_seconds > 0"
        "    AND date(end_time,'unixepoch','localtime') <= date('now','localtime')"
        "    AND (?1 = 0 OR book_id = ?1)"
        "),"
        "flagged AS ("
        "  SELECT book_id, start_time, active_seconds,"
        "    CASE WHEN prev_end IS NOT NULL"
        "      AND start_time <= prev_end + ?3"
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
        "SELECT"
        " IFNULL(SUM(CASE WHEN active_seconds > 0 THEN 1 ELSE 0 END),0),"
        " IFNULL(SUM(CASE WHEN active_seconds >= ?2 THEN 1 ELSE 0 END),0),"
        " IFNULL(AVG(CASE WHEN active_seconds >= ?2 THEN active_seconds END)/60.0,0.0)"
        " FROM logical_sessions";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK) {
        sqlite3_finalize(st);
        return -1;
    }
    sqlite3_bind_int64(st, 1, bookid);
    sqlite3_bind_int(st, 2, MIN_SESSION_SECONDS);
    sqlite3_bind_int(st, 3, SESSION_MERGE_GAP_SECONDS);
    int rc = -1;
    if (sqlite3_step(st) == SQLITE_ROW) {
        if (positive_count)
            *positive_count = sqlite3_column_int(st, 0);
        if (long_count)
            *long_count = sqlite3_column_int(st, 1);
        if (avg_long_minutes)
            *avg_long_minutes = sqlite3_column_double(st, 2);
        rc = 0;
    }
    sqlite3_finalize(st);
    return rc;
}

int stats_overall(sqlite3 *db, overall_stats *o)
{
    if (!o)
        return -1;
    memset(o, 0, sizeof(*o));
    o->peak_hour_start = -1;
    if (!db)
        return -1;
    o->total_hours = q_double(db,
        "SELECT SUM(active_seconds)/3600.0 FROM sessions"
        " WHERE recovered = 0"
        " AND date(end_time,'unixepoch','localtime') <= date('now','localtime')");
    o->total_pages_turned = q_int64(db,
        "SELECT IFNULL(SUM(pages_end - pages_start),0) FROM sessions"
        " WHERE recovered = 0 AND active_seconds > 0"
        " AND pages_start IS NOT NULL AND pages_end > pages_start"
        " AND date(end_time,'unixepoch','localtime') <= date('now','localtime')");
    if (o->total_pages_turned < 0)
        o->total_pages_turned = 0;
    /* recovered = 1 is a wall-clock estimate, not measured reading: exclude it
     * and future-dated rows from totals and derived metrics.
     * Re-merge rows within SESSION_MERGE_GAP_SECONDS (midnight splits and brief
     * interruptions), then count only sessions >= MIN_SESSION_SECONDS (>= 1 min)
     * so accidental or brief book opens do not distort session_count / avg. */
    logical_session_stats(db, 0, NULL, &o->session_count,
                          &o->avg_session_min);
    double mins = q_double(db,
        "SELECT SUM(s.active_seconds)/60.0 FROM sessions s"
        " JOIN books b ON b.book_id=s.book_id"
        " WHERE s.pages_start IS NOT NULL AND s.pages_end IS NOT NULL"
        " AND b.npage > 0 AND s.active_seconds > 0 AND s.recovered = 0"
        " AND date(s.end_time,'unixepoch','localtime') <= date('now','localtime')");
    double pages = q_double(db,
        "SELECT SUM(s.pages_end - s.pages_start) FROM sessions s"
        " JOIN books b ON b.book_id=s.book_id"
        " WHERE s.pages_start IS NOT NULL AND s.pages_end > s.pages_start"
        " AND b.npage > 0 AND s.active_seconds > 0 AND s.recovered = 0"
        " AND date(s.end_time,'unixepoch','localtime') <= date('now','localtime')");
    if (mins > 0)
        o->pages_per_min = pages / mins;
    int64_t today_raw = q_int64(db,
        "SELECT IFNULL(SUM(day_secs),0) FROM ("
        "  SELECT SUM(active_seconds) AS day_secs FROM sessions"
        "  WHERE recovered = 0 AND active_seconds > 0"
        "    AND date(end_time,'unixepoch','localtime') = date('now','localtime')"
        "  GROUP BY book_id HAVING SUM(active_seconds) > 10"
        ")");
    if (today_raw < 0)
        today_raw = 0;
    o->today_secs = today_raw > INT_MAX ? INT_MAX : (int)today_raw;

    /* Streak: consecutive reading days up to today (or yesterday). */
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT date(end_time,'unixepoch','localtime') d FROM sessions"
        " WHERE recovered = 0"
        " AND date(end_time,'unixepoch','localtime') <= date('now','localtime')"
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
                int year, month, mday;
                if (!bs_parse_date(d, &year, &month, &mday))
                    break;
                memset(&tm, 0, sizeof(tm));
                tm.tm_year = year - 1900;
                tm.tm_mon = month - 1;
                tm.tm_mday = mday;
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

    /* Lifetime time-of-day rhythm across all tracked sessions:
     * 4 buckets (Morning 06-12, Afternoon 12-18, Evening 18-22, Night 22-06)
     * plus peak rolling 2-hour window [h .. (h+2)%24]. */
    st = NULL;
    const char *rhythm_sql =
        "SELECT CAST(strftime('%H',"
        "   CASE WHEN start_time > 0 AND end_time >= start_time"
        "        THEN (start_time + end_time) / 2"
        "        ELSE end_time END,"
        "   'unixepoch','localtime') AS INTEGER) AS hr,"
        "   SUM(active_seconds)"
        " FROM sessions"
        " WHERE recovered = 0 AND active_seconds > 0"
        "   AND date(end_time,'unixepoch','localtime') <= date('now','localtime')"
        " GROUP BY hr";
    if (sqlite3_prepare_v2(db, rhythm_sql, -1, &st, NULL) == SQLITE_OK) {
        int64_t hrs[24];
        memset(hrs, 0, sizeof(hrs));
        while (sqlite3_step(st) == SQLITE_ROW) {
            if (sqlite3_column_type(st, 0) == SQLITE_NULL)
                continue;
            int hr = sqlite3_column_int(st, 0);
            int64_t secs = sqlite3_column_int64(st, 1);
            if (hr >= 0 && hr < 24 && secs > 0)
                hrs[hr] += secs;
        }
        int64_t buckets[4] = {0, 0, 0, 0};
        for (int h = 0; h < 24; ++h) {
            if (h >= 6 && h < 12)
                buckets[0] += hrs[h];
            else if (h >= 12 && h < 18)
                buckets[1] += hrs[h];
            else if (h >= 18 && h < 22)
                buckets[2] += hrs[h];
            else
                buckets[3] += hrs[h];
        }
        int64_t total_rhythm = buckets[0] + buckets[1] + buckets[2] + buckets[3];
        if (total_rhythm > 0) {
            o->has_rhythm = 1;
            int pct[4];
            double rem[4];
            int sum_pct = 0;
            for (int b = 0; b < 4; ++b) {
                double exact = (double)buckets[b] * 100.0 / (double)total_rhythm;
                pct[b] = (int)exact;
                rem[b] = exact - (double)pct[b];
                sum_pct += pct[b];
            }
            while (sum_pct < 100) {
                int best = 0;
                for (int b = 1; b < 4; ++b) {
                    if (rem[b] > rem[best])
                        best = b;
                }
                pct[best]++;
                rem[best] = -1.0;
                sum_pct++;
            }
            for (int b = 0; b < 4; ++b)
                o->rhythm_pct[b] = pct[b];

            int best_h = 0;
            int64_t best_pair = -1;
            for (int h = 0; h < 24; ++h) {
                int64_t pair = hrs[h] + hrs[(h + 1) % 24];
                if (pair > best_pair) {
                    best_pair = pair;
                    best_h = h;
                }
            }
            o->peak_hour_start = best_h;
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
        "SELECT IFNULL(SUM(CASE WHEN s.recovered = 0"
        "   AND date(s.end_time,'unixepoch','localtime') <= date('now','localtime')"
        "   THEN s.active_seconds ELSE 0 END),0),"
        " IFNULL(SUM(CASE WHEN s.pages_start IS NOT NULL"
        "   AND s.pages_end > s.pages_start AND s.active_seconds > 0"
        "   AND s.recovered = 0 AND b.npage > 0"
        "   AND date(s.end_time,'unixepoch','localtime') <= date('now','localtime')"
        "   THEN s.pages_end - s.pages_start END),0),"
        " IFNULL(SUM(CASE WHEN s.pages_start IS NOT NULL"
        "   AND s.pages_end IS NOT NULL AND s.recovered = 0 AND b.npage > 0"
        "   AND date(s.end_time,'unixepoch','localtime') <= date('now','localtime')"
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

int stats_book_activity(sqlite3 *db, int64_t bookid, int *today_seconds,
                        int *reading_days, int *session_count,
                        double *avg_session_min)
{
    if (today_seconds)
        *today_seconds = 0;
    if (reading_days)
        *reading_days = 0;
    if (session_count)
        *session_count = 0;
    if (avg_session_min)
        *avg_session_min = 0.0;
    if (!db || bookid <= 0)
        return -1;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT"
        " CASE WHEN IFNULL(SUM(CASE WHEN recovered=0 AND active_seconds>0"
        "   AND date(end_time,'unixepoch','localtime')"
        "       = date('now','localtime') THEN active_seconds ELSE 0 END),0) > 10"
        "  THEN IFNULL(SUM(CASE WHEN recovered=0 AND active_seconds>0"
        "   AND date(end_time,'unixepoch','localtime')"
        "       = date('now','localtime') THEN active_seconds ELSE 0 END),0)"
        "  ELSE 0 END,"
        " COUNT(DISTINCT CASE WHEN active_seconds>0 AND recovered=0"
        "   AND date(end_time,'unixepoch','localtime') <= date('now','localtime')"
        "   THEN date(end_time,'unixepoch','localtime') END)"
        " FROM sessions WHERE book_id=?1";
    int ok = 0;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK) {
        sqlite3_bind_int64(st, 1, bookid);
        if (sqlite3_step(st) == SQLITE_ROW) {
            int today = sqlite3_column_int(st, 0);
            if (today_seconds)
                *today_seconds = today > 0 ? today : 0;
            if (reading_days)
                *reading_days = sqlite3_column_int(st, 1);
            ok = 1;
        }
    }
    sqlite3_finalize(st);
    int qualifying = 0;
    double average = 0.0;
    if (logical_session_stats(db, bookid, NULL, &qualifying, &average) != 0)
        return -1;
    if (session_count)
        *session_count = qualifying;
    if (avg_session_min)
        *avg_session_min = average;
    return ok ? 0 : -1;
}

int stats_book_span_dates(sqlite3 *db, int64_t bookid,
                          char first_date[11], char last_date[11])
{
    if (first_date)
        first_date[0] = '\0';
    if (last_date)
        last_date[0] = '\0';
    if (!db || bookid <= 0)
        return -1;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT"
        " MIN(date(start_time,'unixepoch','localtime')),"
        " MAX(date(end_time,'unixepoch','localtime'))"
        " FROM sessions"
        " WHERE book_id=?1 AND active_seconds>0 AND recovered=0"
        "   AND date(end_time,'unixepoch','localtime') <= date('now','localtime')";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK) {
        sqlite3_finalize(st);
        return -1;
    }
    sqlite3_bind_int64(st, 1, bookid);
    int rc = 0;
    if (sqlite3_step(st) == SQLITE_ROW) {
        const char *first = (const char *)sqlite3_column_text(st, 0);
        const char *last = (const char *)sqlite3_column_text(st, 1);
        if (first && *first && last && *last) {
            if (first_date)
                snprintf(first_date, 11, "%s", first);
            if (last_date)
                snprintf(last_date, 11, "%s", last);
            rc = 1;
        }
    } else {
        rc = -1;
    }
    sqlite3_finalize(st);
    return rc;
}
