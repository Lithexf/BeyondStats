#include "stats_model.h"
#include "tracker.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static void exec_sql(sqlite3 *db, const char *sql)
{
    char *error = NULL;
    if (sqlite3_exec(db, sql, NULL, NULL, &error) != SQLITE_OK) {
        fprintf(stderr, "%s\n%s\n", error ? error : "SQL failed", sql);
        exit(1);
    }
}

int main(void)
{
    setenv("TZ", "UTC", 1);
    tzset();
    const char *stats_path = "/tmp/bs_consistency_stats.db";
    const char *explorer_path = "/tmp/bs_consistency_explorer.db";
    unlink(stats_path);
    unlink(explorer_path);

    sqlite3 *explorer = NULL;
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    exec_sql(explorer,
        "CREATE TABLE books_impl(id INTEGER PRIMARY KEY,title TEXT,author TEXT);"
        "CREATE TABLE folders(id INTEGER PRIMARY KEY,name TEXT);"
        "CREATE TABLE files(book_id INTEGER,storageid INTEGER,fast_hash BLOB,"
        " folder_id INTEGER,filename TEXT,modification_time INTEGER);"
        "CREATE TABLE books_settings(bookid INTEGER,profileid INTEGER,position TEXT,"
        " position_ts INTEGER,cpage INTEGER,npage INTEGER,opentime INTEGER,"
        " completed INTEGER,completed_ts INTEGER);"
        "INSERT INTO folders VALUES(1,'/tmp');"
        "INSERT INTO books_impl VALUES(1,'Alpha','Ada'),(2,'Beta','Bea');"
        "INSERT INTO files VALUES(1,1,x'aa',1,'alpha.epub',1),"
        " (2,1,x'bb',1,'beta.epub',1);"
        "INSERT INTO books_settings VALUES"
        " (1,1,'p',strftime('%s','now'),10,100,strftime('%s','now','-5 minutes'),1,"
        " strftime('%s','now')),"
        " (2,1,'p',strftime('%s','now'),5,100,strftime('%s','now','-5 minutes'),0,0);");
    sqlite3_close(explorer);

    tracker setup;
    assert(tracker_init(&setup, stats_path, explorer_path) == 0);
    exec_sql(setup.stats,
        "INSERT INTO books(book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
        " VALUES(1,'Alpha','Ada','',10,100,1,strftime('%s','now'),strftime('%s','now')),"
        "        (2,'Beta','Bea','',5,100,0,0,strftime('%s','now'));"
        "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
        " VALUES"
        " (1,strftime('%s','now','-80 seconds'),strftime('%s','now','-40 seconds'),40,9,10,0),"
        " (2,strftime('%s','now','-40 seconds'),strftime('%s','now'),40,NULL,NULL,0);");
    tracker_close(&setup);

    bs_error error;
    bs_context *context = NULL;
    assert(bs_context_open(&context, stats_path, explorer_path, &error) == 0);

    time_t now = time(NULL);
    struct tm local;
    assert(localtime_r(&now, &local) != NULL);
    int year = local.tm_year + 1900;
    int month = local.tm_mon + 1;

    bs_overall overall;
    assert(bs_load_overall(context, &overall, &error) == 0);
    bs_year yr;
    assert(bs_load_year(context, year, &yr, &error) == 0);
    bs_month mon;
    assert(bs_load_month(context, year, month, &mon, &error) == 0);

    /* Two 40 s books make one >=60 s reading day in Overview, Streak, Calendar. */
    assert(overall.today_secs == 80);
    assert(overall.streak_days == 1);
    assert(yr.heat[local.tm_yday] != 0);
    assert(yr.days_read == 1);
    assert(yr.current_streak == 1);
    assert(mon.day[local.tm_mday - 1].seconds == 80);
    assert(mon.day[local.tm_mday - 1].book_count == 2);

    /* Streak hours share Completed's extrapolation: raw 80 s for the two
     * sessions plus Alpha's 3960 s prior estimate, allocated to its session
     * date (today, so both monthly and yearly totals see it). */
    assert(yr.month_seconds == 4040);
    assert(yr.year_seconds == 4040);

    /* Finished-book totals agree between Overview, Streak and Completed. */
    assert(overall.books_finished == 1);
    assert(yr.books_finished == 1);

    /* Completed shelf: detail fields and the existing extrapolation math are
     * shared with Overview. One tracked page of a 100-page book in 40 s
     * implies 1.5 pages/min and 99 prior pages -> 3960 + 40 = 4000 seconds.
     * Sessions under 60 s do not count toward session_count. */
    bs_reading_list done;
    assert(bs_load_completed_books(context, &done, &error) == 0);
    assert(done.count == 1);
    assert(done.books[0].ok && done.books[0].completed);
    assert(strcmp(done.books[0].title, "Alpha") == 0);
    assert(strcmp(done.books[0].author, "Ada") == 0);
    assert(done.books[0].reading_days == 1);
    assert(done.books[0].days_spent == 1);
    assert(done.books[0].session_count == 0);
    assert(done.books[0].book_seconds == 40);
    assert(done.books[0].prior_seconds == 3960);
    assert(done.books[0].today_seconds == 40);
    bs_reading_list_free(&done);

    /* Overview must scope its displayed-book cards to that book's ID. Alpha
     * is completed, so only Beta remains and Beta's today/session values must
     * be 40 s / 0 sessions (< 60 s), not the combined 80 s daily total. */
    bs_reading_list active;
    assert(bs_load_reading_books(context, &active, &error) == 0);
    assert(active.count == 1);
    assert(strcmp(active.books[0].title, "Beta") == 0);
    assert(active.books[0].today_seconds == 40);
    assert(active.books[0].session_count == 0);
    assert(active.books[0].book_seconds == 40);
    /* Beta has no tracked pages, so its measured pace must remain zero rather
     * than borrowing Alpha's/global pages-per-minute for display. */
    assert(active.books[0].pages_per_min == 0.0);
    bs_reading_list_free(&active);

    /* A contiguous midnight-split read is one logical session. These two raw
     * rows are 40 s each and merge to 80 s (>= 60 s), so both session_count
     * and avg_session_min count it (while today's 40 s open is excluded). */
    sqlite3 *raw = NULL;
    assert(sqlite3_open(stats_path, &raw) == SQLITE_OK);
    exec_sql(raw,
        "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
        " VALUES"
        " (2,strftime('%s','2020-01-01 23:59:19'),strftime('%s','2020-01-01 23:59:59'),40,NULL,NULL,0),"
        " (2,strftime('%s','2020-01-02 00:00:00'),strftime('%s','2020-01-02 00:00:40'),40,NULL,NULL,0);");
    sqlite3_close(raw);

    bs_reading_list merged;
    assert(bs_load_reading_books(context, &merged, &error) == 0);
    assert(merged.count == 1);
    assert(merged.books[0].today_seconds == 40);
    assert(merged.books[0].reading_days == 3);
    assert(merged.books[0].session_count == 1);
    assert(merged.books[0].avg_session_min > 1.33
           && merged.books[0].avg_session_min < 1.34);
    assert(merged.books[0].pages_per_min == 0.0);
    bs_reading_list_free(&merged);

    /* Exact 60-second boundary counts as a qualifying session. */
    raw = NULL;
    assert(sqlite3_open(stats_path, &raw) == SQLITE_OK);
    exec_sql(raw,
        "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
        " VALUES"
        " (2,strftime('%s','2020-01-03 10:00:00'),strftime('%s','2020-01-03 10:01:00'),60,NULL,NULL,0);");
    sqlite3_close(raw);
    assert(bs_load_reading_books(context, &merged, &error) == 0);
    assert(merged.count == 1);
    assert(merged.books[0].session_count == 2);
    assert(merged.books[0].avg_session_min > 1.16
           && merged.books[0].avg_session_min < 1.17);
    bs_reading_list_free(&merged);

    /* Completed book spanning two months of the current year: raw 2000 s
     * (1000 s in January, 1000 s this month), 90 tracked pages at 2.7 pages/min
     * -> 222 s prior. Allocation keeps raw time on its dates and scales prior
     * proportionally: year gets all 222 s; month gets 111 s unless this month
     * is January (then all 222 s). The Completed total is 2222 s. */
    sqlite3 *raw_explorer = NULL;
    assert(sqlite3_open(explorer_path, &raw_explorer) == SQLITE_OK);
    exec_sql(raw_explorer,
        "INSERT INTO books_impl VALUES(3,'Gamma','Gina');"
        "INSERT INTO files VALUES(3,1,x'cc',1,'gamma.epub',1);"
        "INSERT INTO books_settings VALUES"
        " (3,1,'p',strftime('%s','now'),100,100,strftime('%s','now'),1,"
        " strftime('%s','now'));");
    sqlite3_close(raw_explorer);
    raw = NULL;
    assert(sqlite3_open(stats_path, &raw) == SQLITE_OK);
    exec_sql(raw,
        local.tm_mon == 0
        ? "INSERT INTO books(book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
          " VALUES(3,'Gamma','Gina','',100,100,1,strftime('%s','now'),strftime('%s','now'));"
          "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
          " VALUES"
          " (3,strftime('%s','now','-2000 seconds'),"
          "     strftime('%s','now','-1000 seconds'),1000,10,50,0),"
          " (3,strftime('%s','now','-1000 seconds'),strftime('%s','now'),1000,50,100,0);"
        : "INSERT INTO books(book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
          " VALUES(3,'Gamma','Gina','',100,100,1,strftime('%s','now'),strftime('%s','now'));"
          "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
          " VALUES"
          " (3,strftime('%s','now','start of year','+10 days'),"
          "     strftime('%s','now','start of year','+10 days','+1000 seconds'),1000,10,50,0),"
          " (3,strftime('%s','now','-1000 seconds'),strftime('%s','now'),1000,50,100,0);");
    sqlite3_close(raw);

    bs_year allocated;
    assert(bs_load_year(context, year, &allocated, &error) == 0);
    bs_reading_list completed;
    assert(bs_load_completed_books(context, &completed, &error) == 0);
    assert(completed.count == 2);
    const bs_current_book *alpha_done = NULL;
    const bs_current_book *gamma = NULL;
    for (size_t i = 0; i < completed.count; ++i) {
        if (strcmp(completed.books[i].title, "Alpha") == 0)
            alpha_done = &completed.books[i];
        else if (strcmp(completed.books[i].title, "Gamma") == 0)
            gamma = &completed.books[i];
    }
    assert(alpha_done && gamma);
    /* AUD-608: Alpha has only 1 tracked page (< 3), so once Gamma adds 90
     * tracked pages, Alpha's prior estimate uses the all-books fallback pace
     * consistently across both Completed and Streak/Activity. */
    assert(alpha_done->prior_seconds > 2200 && alpha_done->prior_seconds < 2240);
    assert(allocated.year_seconds
           == 80 + alpha_done->prior_seconds + 2222);
    assert(allocated.month_seconds
           == 80 + alpha_done->prior_seconds
              + (local.tm_mon == 0 ? 2222 : 1111));
    assert(allocated.lifetime_hours * 3600.0 + 1.0
           >= (double)allocated.year_seconds);
    assert(strcmp(gamma->author, "Gina") == 0);
    assert(gamma->book_seconds == 2000);
    assert(gamma->prior_seconds == 222);
    assert(gamma->book_seconds + gamma->prior_seconds == 2222);
    assert(gamma->days_spent >= gamma->reading_days);
    bs_reading_list_free(&completed);

    /* Explicit calendar span test for Completed detail:
     * - Book 4 (Delta): read on 2025-05-01 and 2025-05-03 (2 active days),
     *   marked completed on 2025-05-10 -> days_spent == 10 (inclusive span
     *   from start to finish), reading_days == 2, session_count == 2.
     * - Book 5 (Epsilon): marked completed on 2025-05-12 with zero tracked
     *   sessions -> days_spent == 0 (unknown -> UI shows "—"). */
    raw_explorer = NULL;
    assert(sqlite3_open(explorer_path, &raw_explorer) == SQLITE_OK);
    exec_sql(raw_explorer,
        "INSERT INTO books_impl VALUES(4,'Delta','Dan'),(5,'Epsilon','Eva');"
        "INSERT INTO files VALUES(4,1,x'dd',1,'delta.epub',1),(5,1,x'ee',1,'epsilon.epub',1);"
        "INSERT INTO books_settings VALUES"
        " (4,1,'p',strftime('%s','2025-05-03 12:00:00','utc'),200,200,"
        "  strftime('%s','2025-05-03 11:00:00','utc'),1,"
        "  strftime('%s','2025-05-10 12:00:00','utc')),"
        " (5,1,'p',strftime('%s','2025-05-12 12:00:00','utc'),150,150,"
        "  strftime('%s','2025-05-12 12:00:00','utc'),1,"
        "  strftime('%s','2025-05-12 12:00:00','utc'));");
    sqlite3_close(raw_explorer);
    raw = NULL;
    assert(sqlite3_open(stats_path, &raw) == SQLITE_OK);
    exec_sql(raw,
        "INSERT INTO books(book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
        " VALUES"
        " (4,'Delta','Dan','',200,200,1,strftime('%s','2025-05-10 12:00:00','utc'),"
        "  strftime('%s','2025-05-03 12:00:00','utc')),"
        " (5,'Epsilon','Eva','',150,150,1,strftime('%s','2025-05-12 12:00:00','utc'),"
        "  strftime('%s','2025-05-12 12:00:00','utc'));"
        "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
        " VALUES"
        " (4,strftime('%s','2025-05-01 12:00:00','utc'),strftime('%s','2025-05-01 13:00:00','utc'),3600,1,60,0),"
        " (4,strftime('%s','2025-05-03 12:00:00','utc'),strftime('%s','2025-05-03 12:30:00','utc'),1800,60,90,0);");
    sqlite3_close(raw);

    bs_reading_list span_check;
    assert(bs_load_completed_books(context, &span_check, &error) == 0);
    const bs_current_book *delta = NULL;
    const bs_current_book *epsilon = NULL;
    for (size_t i = 0; i < span_check.count; ++i) {
        if (strcmp(span_check.books[i].title, "Delta") == 0)
            delta = &span_check.books[i];
        else if (strcmp(span_check.books[i].title, "Epsilon") == 0)
            epsilon = &span_check.books[i];
    }
    assert(delta && epsilon);
    assert(strcmp(delta->author, "Dan") == 0);
    assert(delta->reading_days == 2);
    assert(delta->days_spent == 10);
    assert(delta->session_count == 2);
    assert(strcmp(epsilon->author, "Eva") == 0);
    assert(epsilon->reading_days == 0);
    assert(epsilon->days_spent == 0);
    assert(epsilon->session_count == 0);
    bs_reading_list_free(&span_check);

    /* Scale test: 200 completed books verify single-query grouped allocation
     * and Completed shelf agree without N+1 slowdown. */
    raw_explorer = NULL;
    assert(sqlite3_open(explorer_path, &raw_explorer) == SQLITE_OK);
    exec_sql(raw_explorer, "BEGIN;");
    raw = NULL;
    assert(sqlite3_open(stats_path, &raw) == SQLITE_OK);
    exec_sql(raw, "BEGIN;");
    for (int id = 100; id < 300; ++id) {
        char sql[512];
        snprintf(sql, sizeof(sql),
                 "INSERT INTO books_impl VALUES(%d,'Scale %d','Author %d');"
                 "INSERT INTO files VALUES(%d,1,x'01',1,'scale%d.epub',1);"
                 "INSERT INTO books_settings VALUES(%d,1,'p',strftime('%%s','now'),"
                 "100,100,strftime('%%s','now'),1,strftime('%%s','now'));",
                 id, id, id, id, id, id);
        exec_sql(raw_explorer, sql);
        snprintf(sql, sizeof(sql),
                 "INSERT INTO books(book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
                 " VALUES(%d,'Scale %d','Author %d','',100,100,1,strftime('%%s','now'),strftime('%%s','now'));"
                 "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
                 " VALUES(%d,strftime('%%s','now','-600 seconds'),strftime('%%s','now'),600,50,100,0);",
                 id, id, id, id);
        exec_sql(raw, sql);
    }
    exec_sql(raw_explorer, "COMMIT;");
    exec_sql(raw, "COMMIT;");
    sqlite3_close(raw_explorer);
    sqlite3_close(raw);

    bs_year scaled_year;
    assert(bs_load_year(context, year, &scaled_year, &error) == 0);
    assert(scaled_year.books_finished == 202);
    bs_reading_list scaled_done;
    assert(bs_load_completed_books(context, &scaled_done, &error) == 0);
    assert(scaled_done.count == 204);
    int64_t alpha_scaled_prior = 0;
    for (size_t i = 0; i < scaled_done.count; ++i)
        if (strcmp(scaled_done.books[i].title, "Alpha") == 0)
            alpha_scaled_prior = scaled_done.books[i].prior_seconds;
    assert(alpha_scaled_prior > 0);
    /* Each of the 200 scale books has 600 s raw + 600 s prior = 1200 s. */
    assert(scaled_year.year_seconds == 80 + alpha_scaled_prior + 2222 + 200 * 1200);
    assert(scaled_year.month_seconds
           == 80 + alpha_scaled_prior + (local.tm_mon == 0 ? 2222 : 1111) + 200 * 1200);
    assert(scaled_year.lifetime_hours * 3600.0 + 1.0
           >= (double)scaled_year.year_seconds);
    bs_reading_list_free(&scaled_done);

    /* Daily reading series parity: must match Calendar bit-for-bit on raw
     * measured seconds (no prior-time extrapolation leak from the 200 scale
     * books or completed Alpha/Gamma) and respect 60s daily threshold. */
    {
        bs_month cur_mon;
        assert(bs_load_month(context, year, month, &cur_mon, &error) == 0);
        bs_daily_series series;
        assert(bs_load_daily_series(context, NULL, 7, &series, &error) == 0);
        assert(series.count == 7);
        assert(series.can_advance == 0);
        assert(series.can_retreat == 1);
        for (int i = 0; i < series.count; ++i) {
            if (series.days[i].year == year && series.days[i].month == month) {
                int d = series.days[i].day;
                assert(d >= 1 && d <= cur_mon.days);
                assert(series.days[i].seconds == cur_mon.day[d - 1].seconds);
            }
        }
        /* Today's raw measured seconds are strictly less than allocated month
         * seconds (which include prior-time estimates for completed books). */
        assert(series.days[series.count - 1].seconds < scaled_year.month_seconds);
        bs_month_free(&cur_mon);

        /* Midnight-split attribution & 60s threshold parity against Calendar.
         * First verify the pre-existing 2020-01-01 (40s), 2020-01-02 (40s),
         * 2020-01-03 (60s) rows, then add a fresh 2020-06 window. */
        bs_month jan2020;
        assert(bs_load_month(context, 2020, 1, &jan2020, &error) == 0);
        assert(bs_load_daily_series(context, "2020-01-07", 7, &series, &error) == 0);
        assert(series.count == 7);
        assert(series.days[0].seconds == 0 && jan2020.day[0].seconds == 0);
        assert(series.days[1].seconds == 0 && jan2020.day[1].seconds == 0);
        assert(series.days[2].seconds == 60 && jan2020.day[2].seconds == 60);
        assert(series.active_days == 1 && series.total_seconds == 60);
        bs_month_free(&jan2020);

        raw = NULL;
        assert(sqlite3_open(stats_path, &raw) == SQLITE_OK);
        exec_sql(raw,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
            " VALUES"
            " (1,strftime('%s','2020-06-01 23:59:19'),strftime('%s','2020-06-01 23:59:59'),40,1,2,0),"
            " (1,strftime('%s','2020-06-02 00:00:00'),strftime('%s','2020-06-02 00:00:40'),40,2,3,0),"
            " (1,strftime('%s','2020-06-03 12:00:00'),strftime('%s','2020-06-03 12:01:00'),60,3,4,0),"
            " (1,strftime('%s','2020-06-04 23:58:00'),strftime('%s','2020-06-04 23:59:59'),120,4,5,0),"
            " (1,strftime('%s','2020-06-05 00:00:00'),strftime('%s','2020-06-05 00:02:00'),120,5,6,0);");
        sqlite3_close(raw);

        bs_month jun2020;
        assert(bs_load_month(context, 2020, 6, &jun2020, &error) == 0);
        assert(bs_load_daily_series(context, "2020-06-07", 7, &series, &error) == 0);
        assert(series.count == 7);
        assert(series.days[0].seconds == 0 && jun2020.day[0].seconds == 0);
        assert(series.days[1].seconds == 0 && jun2020.day[1].seconds == 0);
        assert(series.days[2].seconds == 60 && jun2020.day[2].seconds == 60);
        assert(series.days[3].seconds == 120 && jun2020.day[3].seconds == 120);
        assert(series.days[4].seconds == 120 && jun2020.day[4].seconds == 120);
        assert(series.active_days == 3);
        assert(series.total_seconds == 300);
        assert(series.max_seconds == 120);
        bs_month_free(&jun2020);
    }

    bs_month_free(&mon);
    bs_context_close(context);
    unlink(explorer_path);
    unlink(stats_path);
    unlink("/tmp/bs_consistency_stats.db.premigrate");
    puts("all consistency tests ok");
    return 0;
}
