#ifndef STATS_DB_H
#define STATS_DB_H

#include <stdint.h>
#include <sqlite3.h>

/* A book must be actively read for at least one minute (>= 60 s)
 * to count as a reading session in session_count / avg_session_min. */
#define MIN_SESSION_SECONDS 60
/* Consecutive positive rows for the same book separated by at most this many
 * seconds (e.g. midnight splits or briefly leaving to check stats/Home) belong
 * to one logical reading session. Matches PRESENCE_GAP_SECONDS (5 minutes). */
#define SESSION_MERGE_GAP_SECONDS 300

typedef struct {
    double total_hours;
    int64_t total_pages_turned;
    int session_count;
    double avg_session_min;
    double pages_per_min;      /* only from sessions with known pages */
    int streak_days;
    int today_secs;
    int rhythm_pct[4];         /* 0=06-12, 1=12-18, 2=18-22, 3=22-06 (sum 100) */
    int has_rhythm;
    int peak_hour_start;       /* 0..23 start of peak 2h window, or -1 if none */
} overall_stats;

int stats_overall(sqlite3 *db, overall_stats *o);
/* Total time + speed for a book (speed <= 0 if unknown), plus net forward
 * tracked pages if non-NULL. */
void stats_book_progress(sqlite3 *db, int64_t bookid, int64_t *secs,
                         double *pages_per_min, int *tracked_pages);
/* Per-book activity. Sessions merge contiguous midnight-split rows using the
 * same logical-session rules as stats_overall(); reading days are distinct
 * local calendar dates with positive tracked activity. */
int stats_book_activity(sqlite3 *db, int64_t bookid, int *today_seconds,
                        int *reading_days, int *session_count,
                        double *avg_session_min);
/* Earliest and latest local calendar dates (YYYY-MM-DD) with positive
 * non-recovered reading sessions for a book. Returns 1 if found, 0 if none,
 * -1 on error. */
int stats_book_span_dates(sqlite3 *db, int64_t bookid,
                          char first_date[11], char last_date[11]);

#endif
