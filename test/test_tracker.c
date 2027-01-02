/* Host test: session derivation from explorer-3-like snapshots. */
#include "../src/tracker.h"
#include "../src/stats_db.h"
#include "../src/db_util.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define EXP_DB "/tmp/bs_test_explorer.db"
#define ST_DB "/tmp/bs_test_stats.db"

static void ex(sqlite3 *db, const char *sql)
{
    char *err = NULL;
    if (sqlite3_exec(db, sql, NULL, NULL, &err) != SQLITE_OK) {
        fprintf(stderr, "FAIL sql: %s\n%s\n", err ? err : "?", sql);
        exit(1);
    }
}

static sqlite3 *make_explorer(void)
{
    unlink(EXP_DB);
    sqlite3 *db;
    assert(sqlite3_open(EXP_DB, &db) == SQLITE_OK);
    ex(db, "CREATE TABLE books_impl (id INTEGER PRIMARY KEY, title TEXT, author TEXT);"
           "CREATE TABLE files (book_id INTEGER, storageid INTEGER, fast_hash BLOB);"
           "CREATE TABLE books_settings (bookid INTEGER, profileid INTEGER,"
           " position TEXT, position_ts INTEGER, cpage INTEGER, npage INTEGER,"
           " opentime INTEGER, completed INTEGER, completed_ts INTEGER);");
    ex(db, "INSERT INTO books_impl VALUES (7,'Testbuch','Autorin');"
           "INSERT INTO files VALUES (7,1,x'aabb');"
           "INSERT INTO books_settings VALUES (7,1,'p',1000,10,300,1000,0,0);");
    return db;
}

static void set_state(sqlite3 *db, long open, long pos, int cpage)
{
    char sql[256];
    snprintf(sql, sizeof(sql),
             "UPDATE books_settings SET opentime=%ld, position_ts=%ld, cpage=%d"
             " WHERE bookid=7", open, pos, cpage);
    ex(db, sql);
}

static long q1(sqlite3 *db, const char *sql)
{
    sqlite3_stmt *st;
    long v = -999;
    assert(sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK);
    if (sqlite3_step(st) == SQLITE_ROW)
        v = (long)sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    return v;
}

static int64_t mk_local(int y, int m, int d, int hh, int mm, int ss)
{
    struct tm tm;
    memset(&tm, 0, sizeof(tm));
    tm.tm_year = y - 1900;
    tm.tm_mon = m - 1;
    tm.tm_mday = d;
    tm.tm_hour = hh;
    tm.tm_min = mm;
    tm.tm_sec = ss;
    tm.tm_isdst = -1;
    time_t res = mktime(&tm);
    assert(res != (time_t)-1);
    return (int64_t)res;
}

int main(void)
{
    /* Fixed zone: the day-boundary logic is local-time based. */
    setenv("TZ", "Europe/Berlin", 1);
    tzset();
    int parse_year = 0, parse_month = 0, parse_day = 0;
    assert(bs_parse_date("2024-02-29", &parse_year, &parse_month, &parse_day));
    assert(parse_year == 2024 && parse_month == 2 && parse_day == 29);
    assert(!bs_parse_date("2024-02-31", NULL, NULL, NULL));
    assert(!bs_parse_date("2023-02-29", NULL, NULL, NULL));
    assert(!bs_parse_date("2024-13-01", NULL, NULL, NULL));
    assert(!bs_parse_date("2024-1-01", NULL, NULL, NULL));
    assert(!bs_parse_date(NULL, NULL, NULL, NULL));

    sqlite3 *exp = make_explorer();
    unlink(ST_DB);
    unlink(ST_DB ".premigrate");

    /* Upgrade the pre-completed_ts schema in place, preserving its rows. */
    sqlite3 *legacy = NULL;
    assert(sqlite3_open(ST_DB, &legacy) == SQLITE_OK);
    ex(legacy, "CREATE TABLE books (book_id INTEGER PRIMARY KEY,title TEXT,"
               " author TEXT,cover TEXT,cpage INTEGER,npage INTEGER,"
               " completed INTEGER,last_seen INTEGER);"
               "INSERT INTO books VALUES(99,'Alt','A','',1,2,1,3)");
    sqlite3_close(legacy);

    tracker t;
    assert(tracker_init(&t, ST_DB, EXP_DB) == 0);
    assert(access(ST_DB ".premigrate", F_OK) == 0);
    assert(q1(t.stats, "SELECT completed_ts FROM books WHERE book_id=99") == 0);
    ex(t.stats, "DELETE FROM books WHERE book_id=99");

    /* read_state returns the book incl. metadata + cover hash */
    pb_state s;
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(s.bookid == 7 && s.opentime == 1000 && s.cpage == 10);
    assert(strcmp(s.title, "Testbuch") == 0);
    assert(strcmp(s.cover, "1aabb") == 0);
    assert(s.completed_ts == 0);

    /* New session observed: a row starts at zero, pages_start = cpage */
    assert(tracker_observe(&t, &s, 0) == 1);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions") == 1);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions") == 0);
    assert(q1(t.stats, "SELECT pages_start FROM sessions") == 10);

    /* Finishing or unfinishing does not require a page turn, but both changes
     * must still reach the durable book row. */
    ex(exp, "UPDATE books_settings SET completed=1,completed_ts=12345"
            " WHERE bookid=7");
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 0) == 0);
    assert(q1(t.stats, "SELECT completed_ts FROM books WHERE book_id=7") == 12345);
    ex(exp, "UPDATE books_settings SET completed=0,completed_ts=0 WHERE bookid=7");
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 0) == 0);
    assert(q1(t.stats, "SELECT completed FROM books WHERE book_id=7") == 0);
    assert(q1(t.stats, "SELECT completed_ts FROM books WHERE book_id=7") == 0);

    /* Page turn after 60s: active += 60 */
    set_state(exp, 1000, 1060, 12);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 60) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions") == 60);
    assert(q1(t.stats, "SELECT pages_end FROM sessions") == 12);

    /* The firmware only moves the session's end, so the row is recomputed from
     * its endpoints -- it stays one session, it does not accumulate. */
    set_state(exp, 1000, 1060 + 3600, 45); /* 35 pages: page ceiling not in play */
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 3660) == 2);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions") == 1);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=1000") == 3660);
    assert(q1(t.stats, "SELECT end_time FROM sessions WHERE start_time=1000") == 4660);
    assert(q1(t.stats, "SELECT pages_end FROM sessions WHERE start_time=1000") == 45);

    /* No new position_ts -> nothing happens */
    assert(tracker_observe(&t, &s, 0) == 0);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions") == 1);

    /* An observed session is NOT capped: its off-time was measured, so the
     * remainder is real reading however long it is. */
    set_state(exp, 1000, 1000 + 10 * 3600, 400); /* 390 pages */
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 10 * 3600) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=1000")
           == 10 * 3600);

    /* New opentime = new session; pages_start = pages_end of the old one */
    set_state(exp, 90000, 90005, 402);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 5) == 1);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions") == 2);
    assert(q1(t.stats, "SELECT pages_start FROM sessions WHERE start_time=90000") == 400);
    /* A row starts at zero: presence is only counted from the moment the daemon
     * saw the session, never backdated to the firmware's opentime. */
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=90000") == 0);

    /* Recovery: books are imported, but no sessions are created */
    tracker_close(&t);
    set_state(exp, 20000, 20000 + 1200, 40);
    ex(exp, "INSERT INTO books_impl VALUES(8,'Fertig','Autor');"
            "INSERT INTO books_settings VALUES(8,1,'p',0,0,0,0,1,23456)");
    assert(tracker_init(&t, ST_DB, EXP_DB) == 0);
    assert(tracker_recover(&t) >= 1);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions") == 2);
    assert(q1(t.stats, "SELECT completed_ts FROM books WHERE book_id=8") == 23456);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=8") == 0);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE start_time=20000") == 0);
    ex(t.stats, "DELETE FROM books WHERE book_id=8");
    ex(exp, "DELETE FROM books_settings WHERE bookid=8;"
            "DELETE FROM books_impl WHERE id=8");
    tracker_recover(&t); /* idempotent */
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions") == 2);

    /* Archive migration: recovered rows from a pre-fix DB are moved */
    ex(t.stats, "INSERT OR IGNORE INTO sessions (book_id,start_time,end_time,"
                "active_seconds,recovered) VALUES (80,2000000,2001200,1200,1)");
    tracker_close(&t);
    assert(tracker_init(&t, ST_DB, EXP_DB) == 0);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=80") == 0);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions_archived WHERE book_id=80") == 1);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions_archived"
                       " WHERE book_id=80") == 1200);
    ex(t.stats, "DELETE FROM sessions_archived WHERE book_id=80");

    /* Stale position_ts live: the daemon starts mid-session, then the first
     * page turn must count only the time since opentime -- not the whole bogus
     * gap back to the stale position_ts. */
    set_state(exp, 200000, 199000, 80);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(s.position_ts == 200000); /* clamped on read */
    assert(tracker_observe(&t, &s, 0) == 1);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=200000") == 0);
    set_state(exp, 200000, 200120, 82);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 120) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=200000") == 120);

    /* Short pauses between page turns count in full */
    set_state(exp, 400000, 400000, 90);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 0) == 1);
    set_state(exp, 400000, 400000 + 60, 95);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 60) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=400000") == 60);

    /* Sparse observation is the normal case, not an error: the firmware only
     * flushes when a session ends, so one late observation must still yield the
     * full session rather than a zero-length row. */
    set_state(exp, 400000, 400000 + 60 + 3600, 130); /* 40 pages: ceiling clear */
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 3660) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=400000") == 3660);
    assert(q1(t.stats, "SELECT end_time FROM sessions WHERE start_time=400000") == 403660);
    assert(q1(t.stats, "SELECT pages_end FROM sessions WHERE start_time=400000") == 130);

    /* An hour of wall clock, but the daemon was only present for ten minutes of
     * it -- the rest the device was locked. Only the presence counts. */
    set_state(exp, 500000, 500000, 200);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 1000) == 1);
    set_state(exp, 500000, 500000 + 3600, 210);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 1000 + 600) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=500000") == 600);

    /* The page ceiling bounds an awake device nobody was reading on: the page
     * being read plus two turns = 3 pages of budget, however long we sat. */
    set_state(exp, 600000, 600000, 300);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 5000) == 1);
    set_state(exp, 600000, 600000 + 7200, 302); /* 2 h present, 2 pages */
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 5000 + 7200) == 2);
    assert(q1(t.stats, "SELECT SUM(active_seconds) FROM sessions"
                       " WHERE start_time IN (600000,601200)")
           == 3 * SECONDS_PER_PAGE_CAP);

    /* Session across local midnight is split so both days get their time */
    set_state(exp, 82500, 82500, 20); /* 1970-01-01 23:55 CET */
    /* (the 400000 session is still current, so a new opentime starts this one) */
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 0) == 1);
    set_state(exp, 82500, 82900, 22); /* 1970-01-02 00:01:40 CET */
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 400) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=82500") == 300);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=82800") == 100);
    assert(q1(t.stats, "SELECT date(end_time,'unixepoch','localtime')='1970-01-01'"
                       " FROM sessions WHERE start_time=82500") == 1);
    assert(q1(t.stats, "SELECT date(end_time,'unixepoch','localtime')='1970-01-02'"
                       " FROM sessions WHERE start_time=82800") == 1);
    /* Day 1 keeps the pre-midnight page (20) and Day 2 receives its actual pages (20 -> 22). */
    assert(q1(t.stats, "SELECT pages_end FROM sessions WHERE start_time=82500") == 20);
    assert(q1(t.stats, "SELECT pages_start FROM sessions WHERE start_time=82800") == 20);
    assert(q1(t.stats, "SELECT pages_end FROM sessions WHERE start_time=82800") == 22);

    /* A deleted book loses its files row, so the firmware can no longer supply
     * a cover key -- but the image we cached under it is still on disk. The
     * upsert must therefore never trade a known key for an empty one. */
    ex(t.stats, "INSERT INTO books (book_id,title,cover) VALUES (99,'Weg','1deadbeef')"
                " ON CONFLICT(book_id) DO UPDATE SET cover='1deadbeef'");
    {
        pb_state gone;
        memset(&gone, 0, sizeof gone);
        gone.bookid = 99;
        gone.opentime = 700000;
        gone.position_ts = 700060;
        snprintf(gone.title, sizeof gone.title, "Weg");
        gone.cover[0] = '\0'; /* files row is gone */
        assert(tracker_observe(&t, &gone, 700060) == 1);
        assert(q1(t.stats, "SELECT cover='1deadbeef' FROM books WHERE book_id=99") == 1);
    }
    /* A real key still overwrites, otherwise a moved book would keep a stale one */
    {
        pb_state back;
        memset(&back, 0, sizeof back);
        back.bookid = 99;
        back.opentime = 700100;
        back.position_ts = 700160;
        snprintf(back.title, sizeof back.title, "Weg");
        snprintf(back.cover, sizeof back.cover, "2cafebabe");
        assert(tracker_observe(&t, &back, 700160) == 1);
        assert(q1(t.stats, "SELECT cover='2cafebabe' FROM books WHERE book_id=99") == 1);
    }
    ex(t.stats, "DELETE FROM books WHERE book_id=99;"
                "DELETE FROM sessions WHERE book_id=99");
    t.cur_book = 0; /* the probe book is gone; don't resume it */

    /* A daemon restart must not wipe the row it takes over. The presence
     * counter starts at zero again, so without adopting the persisted value the
     * first observation would set an open session back to nothing. */
    {
        pb_state r;
        memset(&r, 0, sizeof r);
        r.bookid = 55;
        r.opentime = 800000;
        snprintf(r.title, sizeof r.title, "Restart");
        r.position_ts = 800060; r.cpage = 10;
        assert(tracker_observe(&t, &r, 0) == 1);
        r.position_ts = 800300; r.cpage = 20;
        assert(tracker_observe(&t, &r, 240) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=800000") == 240);

        tracker_close(&t);
        assert(tracker_init(&t, ST_DB, EXP_DB) == 0);
        r.position_ts = 800600; r.cpage = 30;
        assert(tracker_observe(&t, &r, 0) == 1); /* fresh tracker, counter at 0 */
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=800000") == 240);
        r.position_ts = 800900; r.cpage = 40;
        assert(tracker_observe(&t, &r, 120) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=800000") == 360);
    }

    /* Reading backwards is reading. A session ending on an earlier page than it
     * started must not lose its time to a page budget of zero. */
    {
        pb_state b;
        memset(&b, 0, sizeof b);
        b.bookid = 56;
        b.opentime = 900000;
        snprintf(b.title, sizeof b.title, "Rueckwaerts");
        b.position_ts = 900060; b.cpage = 100;
        assert(tracker_observe(&t, &b, 0) == 1);
        b.position_ts = 900600; b.cpage = 120;
        assert(tracker_observe(&t, &b, 540) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=900000") == 540);
        b.position_ts = 900900; b.cpage = 90; /* back past the start page */
        assert(tracker_observe(&t, &b, 840) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=900000") == 840);
    }

    /* Recovery populates books; the daemon then tracks a fresh session. */
    set_state(exp, 950000, 950500, 300);
    tracker_close(&t);
    assert(tracker_init(&t, ST_DB, EXP_DB) == 0);
    assert(tracker_recover(&t) >= 1);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE start_time=950000") == 0);
    assert(q1(t.stats, "SELECT book_id FROM books WHERE book_id=7") == 7);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 0) == 1);
    assert(q1(t.stats, "SELECT recovered FROM sessions WHERE start_time=950000") == 0);

    ex(t.stats, "DELETE FROM books WHERE book_id IN (55,56);"
                "DELETE FROM sessions WHERE book_id IN (55,56)");
    t.cur_book = 0;

    /* Book switch flushes the old book's accumulated time. */
    {
        pb_state a, b;
        memset(&a, 0, sizeof a);
        a.bookid = 70; a.opentime = 1100000;
        snprintf(a.title, sizeof a.title, "FlushA");
        a.position_ts = 1100000; a.cpage = 10;
        assert(tracker_observe(&t, &a, 0) == 1);
        a.position_ts = 1100060; a.cpage = 12;
        assert(tracker_observe(&t, &a, 60) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=70 AND start_time=1100000") == 60);
        /* 200 more seconds pass with no page turn, then switch to book B. */
        memset(&b, 0, sizeof b);
        b.bookid = 71; b.opentime = 1100261;
        snprintf(b.title, sizeof b.title, "FlushB");
        b.position_ts = 1100320; b.cpage = 5;
        assert(tracker_observe(&t, &b, 260) == 1);
        /* Flush captured the full 260s (1 initial + 2 turns → cap 900 > 260). */
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=70 AND start_time=1100000") == 260);
        assert(q1(t.stats, "SELECT end_time FROM sessions"
                           " WHERE book_id=70 AND start_time=1100000") == 1100260);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id IN (70,71);"
                "DELETE FROM books WHERE book_id IN (70,71)");
    t.cur_book = 0;

    /* A book switch may arrive before the old book's final DB write was
     * observed. Flush reads that stable old row once and keeps its final page. */
    {
        pb_state a, b;
        ex(exp, "INSERT INTO books_impl VALUES(74,'FinalPage','Autor');"
                "INSERT INTO books_settings"
                " VALUES(74,1,'p',1400000,10,100,1400000,0,0)");
        assert(tracker_read_state(EXP_DB, &a) == 0);
        assert(a.bookid == 74 && a.cpage == 10);
        assert(tracker_observe(&t, &a, 0) == 1);
        ex(exp, "UPDATE books_settings SET position_ts=1400180,cpage=13"
                " WHERE bookid=74");

        memset(&b, 0, sizeof b);
        b.bookid = 75; b.opentime = 1400201; b.position_ts = 1400201;
        b.cpage = 4; b.npage = 100;
        snprintf(b.title, sizeof b.title, "NextBook");
        assert(tracker_observe(&t, &b, 200) == 1);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=74 AND start_time=1400000") == 13);
        assert(q1(t.stats, "SELECT cpage FROM books WHERE book_id=74") == 13);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=74 AND start_time=1400000") == 200);
        assert(q1(t.stats, "SELECT end_time FROM sessions"
                           " WHERE book_id=74 AND start_time=1400000") == 1400200);
    }
    ex(exp, "DELETE FROM books_settings WHERE bookid=74;"
            "DELETE FROM books_impl WHERE id=74");
    ex(t.stats, "DELETE FROM sessions WHERE book_id IN (74,75);"
                "DELETE FROM books WHERE book_id IN (74,75)");
    t.cur_book = 0;

    /* tracker_flush persists in-memory time (simulates daemon exit). */
    {
        pb_state f;
        memset(&f, 0, sizeof f);
        f.bookid = 72; f.opentime = 1200000;
        snprintf(f.title, sizeof f.title, "FlushMe");
        f.position_ts = 1200000; f.cpage = 15;
        assert(tracker_observe(&t, &f, 0) == 1);
        f.position_ts = 1200060; f.cpage = 17;
        assert(tracker_observe(&t, &f, 60) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE start_time=1200000") == 60);
        /* 120 more seconds, no page turn. Without flush this would be lost. */
        tracker_flush(&t, 180, 1200180);
        /* 1 initial + 2 turns → cap 900 > 180, so full 180s credited. */
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE start_time=1200000") == 180);
        assert(q1(t.stats, "SELECT end_time FROM sessions"
                           " WHERE start_time=1200000") == 1200180);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=72;"
                "DELETE FROM books WHERE book_id=72");
    t.cur_book = 0;

    /* Reading one page without turning: position_ts updates but cpage stays.
     * The initial page budget (1) caps at SECONDS_PER_PAGE_CAP. */
    {
        pb_state np;
        memset(&np, 0, sizeof np);
        np.bookid = 73; np.opentime = 1300000;
        snprintf(np.title, sizeof np.title, "NoPageTurn");
        np.position_ts = 1300000; np.cpage = 5;
        assert(tracker_observe(&t, &np, 0) == 1);
        np.position_ts = 1300060; /* position_ts moved, cpage didn't */
        assert(tracker_observe(&t, &np, 60) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE start_time=1300000") == 60);
        np.position_ts = 1300400;
        assert(tracker_observe(&t, &np, 400) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE start_time=1300000") == SECONDS_PER_PAGE_CAP);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=73;"
                "DELETE FROM books WHERE book_id=73");
    t.cur_book = 0;

    /* A no-turn exit across midnight is split without granting the one-page
     * ceiling once per day. Total credit remains one page = 300 seconds. */
    {
        pb_state m;
        memset(&m, 0, sizeof m);
        m.bookid = 76; m.opentime = 82500; m.position_ts = 82500;
        m.cpage = 20; m.npage = 100;
        snprintf(m.title, sizeof m.title, "MidnightFlush");
        assert(tracker_observe(&t, &m, 0) == 1);
        tracker_flush(&t, 400, 82900);
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=76") == 2);
        assert(q1(t.stats, "SELECT SUM(active_seconds) FROM sessions"
                           " WHERE book_id=76") == SECONDS_PER_PAGE_CAP);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=76 AND start_time=82500") == 225);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=76 AND start_time=82800") == 75);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=76;"
                "DELETE FROM books WHERE book_id=76");
    t.cur_book = 0;

    /* Pages/hour uses net forward progress over all measured reading time.
     * The unchanged page contributes time but no page to the numerator. */
    overall_stats o;
    int64_t book_secs = 0;
    double book_pages_per_min = 0;
    int book_tracked_pages = 0;
    ex(t.stats, "DELETE FROM sessions;"
                "UPDATE books SET completed=1,npage=300 WHERE book_id=7;"
                "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,pages_start,pages_end)"
                " VALUES (7,1,120,120,7,7),(7,121,300,180,9,10)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.pages_per_min > 0.199 && o.pages_per_min < 0.201);
    stats_book_progress(t.stats, 7, &book_secs, &book_pages_per_min,
                        &book_tracked_pages);
    assert(book_secs == 300);
    assert(book_tracked_pages == 1);
    assert(book_pages_per_min > 0.199 && book_pages_per_min < 0.201);

    /* Avg min/session & session count: books read for >= 1 minute (>= 60 s)
     * count as sessions; accidental opens (< 60 s) and recovered rows are
     * ignored, and midnight-split rows of the same book re-merge into one. */
    ex(t.stats, "DELETE FROM sessions;"
                "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,recovered) VALUES"
                " (7,1000,1000,0,0),"
                " (7,2000,2020,20,0),"
                " (7,3000,3059,59,0),"
                " (7,5000,6000,1000,1)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.session_count == 0);
    assert(o.avg_session_min == 0.0);

    ex(t.stats, "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,recovered) VALUES"
                " (7,4000,4060,60,0)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.session_count == 1);
    assert(o.avg_session_min > 0.999 && o.avg_session_min < 1.001);

    ex(t.stats, "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,recovered) VALUES"
                " (7,10000,10061,61,0),"
                " (7,20000,20599,599,0)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.session_count == 3);
    assert(o.avg_session_min > 3.999 && o.avg_session_min < 4.001);

    /* Midnight split (82799 = 1970-01-01 23:59:59 CET, 82800 = 1970-01-02 00:00:00 CET)
     * merges into one logical session (600 + 600 = 1200 s = 20 min). */
    ex(t.stats, "DELETE FROM sessions;"
                "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,recovered) VALUES"
                " (7,82200,82799,600,0),"
                " (7,82800,83400,600,0)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.session_count == 1);
    assert(o.avg_session_min > 19.999 && o.avg_session_min < 20.001);

    /* Midnight split of 40 s + 40 s = 80 s (>= 60 s) counts as one session. */
    ex(t.stats, "DELETE FROM sessions;"
                "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,recovered) VALUES"
                " (7,82760,82799,40,0),"
                " (7,82800,82840,40,0)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.session_count == 1);
    assert(o.avg_session_min > 1.332 && o.avg_session_min < 1.334);

    /* Brief interruption (<= 300 s, e.g. checking BeyondStats for 60 s) merges
     * into one logical session (40 min + 20 min = 60 min), while a later 20 min
     * session separated by > 300 s is distinct -> average = (60 + 20)/2 = 40 min.
     * Accidental opens (< 60 s) are excluded; zero-second rows do not bridge. */
    ex(t.stats, "DELETE FROM sessions;"
                "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,recovered) VALUES"
                " (7,10000,12400,2400,0),"
                " (7,12460,13660,1200,0),"
                " (7,15000,15030,30,0),"
                " (7,16000,16000,0,0),"
                " (7,20000,21200,1200,0)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.session_count == 2);
    assert(o.avg_session_min > 39.999 && o.avg_session_min < 40.001);
    {
        int bk_sessions = 0;
        double bk_avg = 0.0;
        assert(stats_book_activity(t.stats, 7, NULL, NULL,
                                   &bk_sessions, &bk_avg) == 0);
        assert(bk_sessions == 2);
        assert(bk_avg > 39.999 && bk_avg < 40.001);
    }

    /* Sleep/lock break (> PRESENCE_GAP_SECONDS) while eink-reader stays open
     * (same opentime): reading 1 h, locking overnight without closing the book,
     * and reading 20 min next morning must produce TWO distinct sessions
     * (60 min + 20 min -> 40 min avg) without corrupting Day 1's 3600 s row! */
    {
        ex(t.stats, "DELETE FROM sessions;");
        tracker_clear_active(&t);
        /* Day 1: 2024-06-10 21:00 local -> 22:00 local (1 hour, 40 pages). */
        int64_t d1_open = mk_local(2024, 6, 10, 21, 0, 0);
        pb_state br;
        memset(&br, 0, sizeof(br));
        br.bookid = 88;
        br.opentime = d1_open;
        br.position_ts = d1_open;
        br.cpage = 10;
        br.npage = 300;
        snprintf(br.title, sizeof(br.title), "SleepBreakBook");
        assert(tracker_observe(&t, &br, 0) == 1);
        for (int p = 1; p <= 40; ++p) {
            br.cpage = 10 + p;
            br.position_ts = d1_open + (int64_t)p * 90;
            assert(tracker_observe(&t, &br, (int64_t)p * 90) == 2);
        }
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=88") == 1);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE book_id=88")
               == 3600);

        /* Overnight sleep (> 5 min gap): daemon calls tracker_break_session. */
        tracker_break_session(&t, 3600);
        /* Brief unlock with no page turn must NOT create a row or mutate Day 1. */
        assert(tracker_observe(&t, &br, 3630) == 0);
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=88") == 1);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE book_id=88")
               == 3600);
        /* Another idle gap resets cur_last_present so abandoned wake isn't credited. */
        tracker_break_session(&t, 3630);
        /* Flushing while broken must be a no-op. */
        tracker_flush(&t, 3690, d1_open + 5000);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE book_id=88")
               == 3600);

        /* Day 2: 2024-06-11 09:00 local -> 09:20 local (20 min, 15 pages),
         * SAME opentime because eink-reader was never closed! */
        int64_t d2_start = mk_local(2024, 6, 11, 9, 0, 0);
        for (int p = 1; p <= 15; ++p) {
            br.cpage = 50 + p;
            br.position_ts = d2_start + (int64_t)p * 80;
            assert(tracker_observe(&t, &br, 3630 + (int64_t)p * 80) >= 1);
        }
        tracker_flush(&t, 3630 + 1200, d2_start + 1200);

        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=88") == 2);
        /* Day 1 row must still have its exact 3600 s untouched! */
        {
            char check_sql[256];
            snprintf(check_sql, sizeof(check_sql),
                     "SELECT active_seconds FROM sessions"
                     " WHERE book_id=88 AND start_time=%lld",
                     (long long)d1_open);
            assert(q1(t.stats, check_sql) == 3600);
        }
        assert(q1(t.stats, "SELECT SUM(active_seconds) FROM sessions WHERE book_id=88")
               == 4800);
        int bk_sessions = 0;
        double bk_avg = 0.0;
        assert(stats_book_activity(t.stats, 88, NULL, NULL,
                                   &bk_sessions, &bk_avg) == 0);
        assert(bk_sessions == 2);
        assert(bk_avg > 39.999 && bk_avg < 40.001);
        char first_d[11], last_d[11];
        assert(stats_book_span_dates(t.stats, 88, first_d, last_d) == 1);
        assert(strcmp(first_d, "2024-06-10") == 0);
        assert(strcmp(last_d, "2024-06-11") == 0);
        assert(stats_book_span_dates(t.stats, 9999, first_d, last_d) == 0);
        assert(first_d[0] == '\0' && last_d[0] == '\0');

        /* AUD-301 regression: daemon restart after a >5m gap while the book
         * stayed open across an earlier sleep break must start a third row
         * instead of overwriting Row 1's end_time across Row 2! */
        tracker_clear_active(&t);
        int64_t d2_later = d2_start + 3600; /* 1 hour later, same opentime */
        br.cpage = 66;
        br.position_ts = d2_later;
        assert(tracker_observe(&t, &br, 0) == 1);
        for (int p = 1; p <= 10; ++p) {
            br.cpage = 66 + p;
            br.position_ts = d2_later + (int64_t)p * 60;
            assert(tracker_observe(&t, &br, (int64_t)p * 60) == 2);
        }
        tracker_flush(&t, 600, d2_later + 600);
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=88") == 3);
        {
            char check_sql[256];
            snprintf(check_sql, sizeof(check_sql),
                     "SELECT end_time FROM sessions"
                     " WHERE book_id=88 AND start_time=%lld",
                     (long long)d1_open);
            assert(q1(t.stats, check_sql) == d1_open + 3600);
        }
        assert(stats_book_activity(t.stats, 88, NULL, NULL,
                                   &bk_sessions, &bk_avg) == 0);
        assert(bk_sessions == 3);
        /* (60 + 20 + 10) / 3 = 30.0 min */
        assert(bk_avg > 29.999 && bk_avg < 30.001);
        tracker_clear_active(&t);
    }

    /* Device-safe journal mode (WAL only under -DBS_USE_WAL), schema version,
     * indexes, and read-only open. */
    {
        sqlite3_stmt *jm = NULL;
        assert(sqlite3_prepare_v2(t.stats, "PRAGMA journal_mode", -1, &jm, NULL)
               == SQLITE_OK);
        assert(sqlite3_step(jm) == SQLITE_ROW);
        const char *mode = (const char *)sqlite3_column_text(jm, 0);
#ifdef BS_USE_WAL
        assert(mode && strcmp(mode, "wal") == 0);
#else
        assert(mode && strcmp(mode, "truncate") == 0);
#endif
        sqlite3_finalize(jm);
    }
    assert(q1(t.stats, "PRAGMA user_version") >= 1);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sqlite_master WHERE type='index'"
                       " AND name='idx_sessions_end_time'") == 1);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sqlite_master WHERE type='index'"
                       " AND name='idx_books_title'") == 1);
    {
        tracker ro;
        assert(tracker_open_readonly(&ro, ST_DB, EXP_DB) == 0);
        assert(q1(ro.stats, "PRAGMA user_version") >= 1);
        tracker_close(&ro);
    }

    /* Unchanged-tick zero-write check: repeated idle observations must not
     * rewrite the books row or touch flash. */
    {
        pb_state idle;
        memset(&idle, 0, sizeof idle);
        idle.bookid = 77; idle.opentime = 1500000; idle.position_ts = 1500000;
        idle.cpage = 12; idle.npage = 200;
        snprintf(idle.title, sizeof idle.title, "IdleBook");
        assert(tracker_observe(&t, &idle, 0) == 1);
        int changes_before = sqlite3_total_changes(t.stats);
        assert(tracker_observe(&t, &idle, 30) == 0);
        assert(tracker_observe(&t, &idle, 60) == 0);
        assert(sqlite3_total_changes(t.stats) == changes_before);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=77;"
                "DELETE FROM books WHERE book_id=77");
    tracker_clear_active(&t);

    /* Post-midnight daemon restart must preserve Day-2 active_seconds and
     * Day-1 pages_end instead of wiping Day 2 back to 0. */
    {
        pb_state pm;
        memset(&pm, 0, sizeof pm);
        pm.bookid = 78; pm.opentime = 82500; pm.position_ts = 82500;
        pm.cpage = 20; pm.npage = 300;
        snprintf(pm.title, sizeof pm.title, "PostMidnight");
        assert(tracker_observe(&t, &pm, 0) == 1);
        pm.position_ts = 83400; pm.cpage = 28; /* 1970-01-02 00:10 CET */
        assert(tracker_observe(&t, &pm, 900) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=78 AND start_time=82500") == 300);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=78 AND start_time=82500") == 20);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=78 AND start_time=82800") == 600);
        assert(q1(t.stats, "SELECT pages_start FROM sessions"
                           " WHERE book_id=78 AND start_time=82800") == 20);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=78 AND start_time=82800") == 28);

        /* Simulate daemon restart while book stays open on Day 2 */
        tracker_close(&t);
        assert(tracker_init(&t, ST_DB, EXP_DB) == 0);
        assert(tracker_observe(&t, &pm, 0) == 1);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=78 AND start_time=82500") == 300);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=78 AND start_time=82500") == 20);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=78 AND start_time=82800") == 600);
        pm.position_ts = 83520; pm.cpage = 30;
        assert(tracker_observe(&t, &pm, 120) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=78 AND start_time=82800") == 720);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=78 AND start_time=82800") == 30);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=78;"
                "DELETE FROM books WHERE book_id=78");
    tracker_clear_active(&t);

    /* Multi-day span: Day 1 must stay on Jan 1 (not Jan 3) and cap at Day 1's span. */
    {
        pb_state md;
        memset(&md, 0, sizeof md);
        md.bookid = 79; md.opentime = 82500; md.position_ts = 82500;
        md.cpage = 10; md.npage = 300;
        snprintf(md.title, sizeof md.title, "MultiDay");
        assert(tracker_observe(&t, &md, 0) == 1);
        /* Resume 3 days later: 1970-01-04 00:01:40 CET = 82800 + 2*86400 + 100 = 255700 */
        md.position_ts = 255700; md.cpage = 15;
        assert(tracker_observe(&t, &md, 400) == 2);
        assert(q1(t.stats, "SELECT date(end_time,'unixepoch','localtime')='1970-01-01'"
                           " FROM sessions WHERE book_id=79 AND start_time=82500") == 1);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=79 AND start_time=82500") == 300);
        assert(q1(t.stats, "SELECT date(end_time,'unixepoch','localtime')='1970-01-04'"
                           " FROM sessions WHERE book_id=79 AND start_time=255600") == 1);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=79 AND start_time=255600") == 100);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=79 AND start_time=82500") == 10);
        assert(q1(t.stats, "SELECT pages_start FROM sessions"
                           " WHERE book_id=79 AND start_time=255600") == 10);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=79 AND start_time=255600") == 15);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=79;"
                "DELETE FROM books WHERE book_id=79");
    tracker_clear_active(&t);

    /* TOC jump clamping: jumping 200 pages in one 30 s tick must not grant
     * 200 pages of budget; fresh session far from prev_pages_end starts at cpage. */
    {
        pb_state toc;
        memset(&toc, 0, sizeof toc);
        toc.bookid = 81; toc.opentime = 1600000; toc.position_ts = 1600000;
        toc.cpage = 10; toc.npage = 500;
        snprintf(toc.title, sizeof toc.title, "TocJump");
        assert(tracker_observe(&t, &toc, 0) == 1);
        toc.position_ts = 1600030; toc.cpage = 210; /* 200-page TOC jump in 30 s */
        assert(tracker_observe(&t, &toc, 30) == 2);
        /* Leave open 10 hours without turning another page */
        toc.position_ts = 1636030;
        assert(tracker_observe(&t, &toc, 36030) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=81 AND start_time=1600000")
               == (1 + MAX_PAGES_PER_TICK) * SECONDS_PER_PAGE_CAP);

        /* Next session starts back at page 10 (200 pages away from 210) */
        toc.opentime = 1700000; toc.position_ts = 1700000; toc.cpage = 10;
        assert(tracker_observe(&t, &toc, 36030) == 1);
        assert(q1(t.stats, "SELECT pages_start FROM sessions"
                           " WHERE book_id=81 AND start_time=1700000") == 10);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=81;"
                "DELETE FROM books WHERE book_id=81");
    tracker_clear_active(&t);

    /* Streak: anchored at local noon (DST/midnight safe), one day of gap ends it,
     * < 60 s/day never counts. */
    {
        time_t now = time(NULL);
        struct tm tm0, tm1, tm2;
        localtime_r(&now, &tm0);
        tm0.tm_hour = 12; tm0.tm_min = 0; tm0.tm_sec = 0; tm0.tm_isdst = -1;
        tm1 = tm0; tm1.tm_mday -= 1;
        tm2 = tm0; tm2.tm_mday -= 2;
        long d0 = (long)mktime(&tm0);
        long d1 = (long)mktime(&tm1);
        long d2 = (long)mktime(&tm2);
        char sql[512];

        ex(t.stats, "DELETE FROM sessions");
        snprintf(sql, sizeof sql,
                 "INSERT INTO sessions (book_id,start_time,end_time,active_seconds)"
                 " VALUES (7, %ld, %ld, 120)", d2, d2);
        ex(t.stats, sql);
        assert(stats_overall(t.stats, &o) == 0);
        assert(o.streak_days == 0);

        ex(t.stats, "DELETE FROM sessions");
        snprintf(sql, sizeof sql,
                 "INSERT INTO sessions (book_id,start_time,end_time,active_seconds)"
                 " VALUES (7, %ld, %ld, 120), (7, %ld, %ld, 120), (7, %ld, %ld, 30)",
                 d0, d0, d1, d1, d2, d2);
        ex(t.stats, sql);
        assert(stats_overall(t.stats, &o) == 0);
        assert(o.streak_days == 2);

        /* Future-dated sessions must not inflate logical_session_stats,
         * pages_per_min, reading_days, or span dates. */
        long fut = d0 + 5 * 86400;
        snprintf(sql, sizeof sql,
                 "INSERT INTO sessions"
                 " (book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
                 " VALUES (7, %ld, %ld, 600, 10, 40, 0)",
                 fut, fut + 600);
        ex(t.stats, sql);
        assert(stats_overall(t.stats, &o) == 0);
        assert(o.session_count == 2);
        assert(o.pages_per_min == 0.0);
        int b_days = 0, b_sess = 0;
        assert(stats_book_activity(t.stats, 7, NULL, &b_days, &b_sess, NULL) == 0);
        assert(b_days == 3); /* d0, d1, d2 only (fut excluded) */
        assert(b_sess == 2);
        char first_d[11], last_d[11];
        assert(stats_book_span_dates(t.stats, 7, first_d, last_d) == 1);
        char expect_last[11];
        strftime(expect_last, sizeof expect_last, "%Y-%m-%d", &tm0);
        assert(strcmp(last_d, expect_last) == 0);
    }

    /* Re-adopting an existing row when s->position_ts < lat_end must not
     * rewind end_time backwards. */
    {
        ex(t.stats, "DELETE FROM sessions WHERE book_id=91;"
                    "DELETE FROM books WHERE book_id=91");
        pb_state rew;
        memset(&rew, 0, sizeof rew);
        rew.bookid = 91; rew.opentime = 2000000; rew.position_ts = 2000000;
        rew.cpage = 5; rew.npage = 200;
        snprintf(rew.title, sizeof rew.title, "NoRewind");
        assert(tracker_observe(&t, &rew, 0) == 1);
        rew.position_ts = 2000300; rew.cpage = 8;
        assert(tracker_observe(&t, &rew, 300) == 2);
        assert(q1(t.stats, "SELECT end_time FROM sessions"
                           " WHERE book_id=91 AND start_time=2000000") == 2000300);

        tracker_clear_active(&t);
        /* Stale explorer snapshot with older position_ts (2000100 < 2000300). */
        rew.position_ts = 2000100; rew.cpage = 8;
        assert(tracker_observe(&t, &rew, 310) == 1);
        assert(q1(t.stats, "SELECT end_time FROM sessions"
                           " WHERE book_id=91 AND start_time=2000000") == 2000300);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=91 AND start_time=2000000") == 300);
    }

    /* Buffered reading (PB619 eink-reader): 35 min of active reading with ZERO
     * explorer-3.db writes until exit, followed by a buffered overnight lock
     * break and buffered Day-2 resume while eink-reader stays open. */
    {
        ex(t.stats, "DELETE FROM sessions WHERE book_id=92;"
                    "DELETE FROM books WHERE book_id=92");
        tracker_clear_active(&t);
        int64_t t0 = mk_local(2024, 7, 1, 17, 12, 0);
        pb_state bf;
        memset(&bf, 0, sizeof bf);
        bf.bookid = 92; bf.opentime = t0; bf.position_ts = t0;
        bf.cpage = 71; bf.npage = 300;
        snprintf(bf.title, sizeof bf.title, "BufferedBook");
        assert(tracker_observe(&t, &bf, 0) == 1);

        /* 35 min (2100 s) of active page turns in 21 x 100 s steps, ZERO DB flushes. */
        int64_t p = 0;
        for (int i = 1; i <= 21; ++i) {
            p += 100;
            assert(tracker_note_activity(&t, p, t0 + p) >= 1);
        }
        /* Exit book -> explorer-3.db flushes cpage 71 -> 76 (5 ADE pages). */
        bf.cpage = 76;
        bf.position_ts = t0 + 2100;
        assert(tracker_observe(&t, &bf, 2100) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=92 AND start_time=(SELECT MIN(start_time)"
                           " FROM sessions WHERE book_id=92)") == 2100);
        assert(q1(t.stats, "SELECT pages_start FROM sessions WHERE book_id=92") == 71);
        assert(q1(t.stats, "SELECT pages_end FROM sessions WHERE book_id=92") == 76);

        /* New open -> read 25 min buffered -> lock overnight (NO DB flush) ->
         * unlock next morning and read 20 min buffered -> exit (cpage=80). */
        ex(t.stats, "DELETE FROM sessions WHERE book_id=92");
        tracker_clear_active(&t);
        int64_t d1 = mk_local(2024, 7, 2, 21, 0, 0);
        bf.opentime = d1; bf.position_ts = d1; bf.cpage = 76;
        assert(tracker_observe(&t, &bf, 0) == 1);
        p = 0;
        for (int i = 1; i <= 15; ++i) {
            p += 100;
            assert(tracker_note_activity(&t, p, d1 + p) >= 1);
        }
        /* User turns one final page 40 s later (< 60 s checkpoint) and locks! */
        p += 40;
        assert(tracker_note_activity(&t, p, d1 + p) == 1);
        tracker_break_session(&t, p);
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=92") == 1);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE book_id=92") == 1540);
        assert(q1(t.stats, "SELECT end_time FROM sessions WHERE book_id=92") == d1 + 1540);

        /* Day 2 morning: resume reading WITHOUT closing book or flushing DB. */
        int64_t d2 = mk_local(2024, 7, 3, 9, 0, 0);
        p += 80;
        assert(tracker_note_activity(&t, p, d2 + 80) == 2);
        for (int i = 1; i <= 11; ++i) {
            p += 100;
            assert(tracker_note_activity(&t, p, d2 + 80 + (int64_t)i * 100) >= 1);
        }
        /* User exits book -> explorer-3.db flushes cpage=80 with slightly
         * earlier position_ts (d2 + 1179 < d2 + 1180) -> cpage must still land! */
        bf.cpage = 80;
        bf.position_ts = d2 + 1179;
        assert(tracker_observe(&t, &bf, p) == 2);
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=92") == 2);
        assert(q1(t.stats, "SELECT SUM(active_seconds) FROM sessions WHERE book_id=92")
               == 1540 + 1180);
        assert(q1(t.stats, "SELECT pages_end FROM sessions WHERE book_id=92"
                           " ORDER BY start_time DESC LIMIT 1") == 80);
        assert(q1(t.stats, "SELECT end_time FROM sessions WHERE book_id=92"
                           " ORDER BY start_time DESC LIMIT 1") == d2 + 1180);

        /* Stale daemon restart next morning while explorer-3.db still holds
         * yesterday's opentime/position_ts: buffered activity on Day 2 must
         * NOT stretch yesterday's closed row across midnight! */
        ex(t.stats, "DELETE FROM sessions WHERE book_id=92");
        tracker_clear_active(&t);
        int64_t y1 = mk_local(2024, 7, 4, 18, 44, 0);
        bf.opentime = y1; bf.position_ts = y1; bf.cpage = 96;
        assert(tracker_observe(&t, &bf, 0) == 1);
        bf.position_ts = y1 + 600; bf.cpage = 98;
        assert(tracker_observe(&t, &bf, 600) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE book_id=92") == 600);
        /* Simulate fresh daemon starting next morning at 09:57 while
         * explorer-3.db still reports yesterday's opentime/position_ts. */
        tracker_clear_active(&t);
        assert(tracker_observe(&t, &bf, 0) == 1);
        int64_t m2 = mk_local(2024, 7, 5, 9, 57, 50);
        assert(tracker_note_activity(&t, 9, m2 + 9) == 2);
        assert(tracker_note_activity(&t, 69, m2 + 69) == 2);
        /* Yesterday's row must stay intact (not stretched to 23:59:59!), and
         * Day 2 gets its own clean row starting at 09:57:50 (no 00:00:00 row). */
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=92") == 2);
        assert(q1(t.stats, "SELECT end_time FROM sessions WHERE book_id=92"
                           " ORDER BY start_time ASC LIMIT 1") == y1 + 600);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE book_id=92"
                           " ORDER BY start_time ASC LIMIT 1") == 600);
        assert(q1(t.stats, "SELECT start_time FROM sessions WHERE book_id=92"
                           " ORDER BY start_time DESC LIMIT 1") == m2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE book_id=92"
                           " ORDER BY start_time DESC LIMIT 1") == 69);

        /* AUD-603 regression A: buffered midnight-split row created while
         * explorer-3.db stays frozen at 23:50 must be adopted (NOT Day-1)
         * after tracker_clear_active() (UI switch or daemon restart). */
        ex(t.stats, "DELETE FROM sessions WHERE book_id=92");
        tracker_clear_active(&t);
        int64_t mid_open = mk_local(2024, 7, 6, 23, 50, 0);
        int64_t mid_day2 = mk_local(2024, 7, 7, 0, 0, 0);
        bf.opentime = mid_open; bf.position_ts = mid_open; bf.cpage = 100;
        assert(tracker_observe(&t, &bf, 0) == 1);
        /* Read 12 min (720 s) across midnight to 00:02 with frozen DB. */
        p = 0;
        for (int i = 1; i <= 12; ++i) {
            p += 60;
            assert(tracker_note_activity(&t, p, mid_open + p) == 2);
        }
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=92") == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=92 AND start_time=(SELECT MIN(start_time)"
                           " FROM sessions WHERE book_id=92)") == 600);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=92 AND start_time=(SELECT MAX(start_time)"
                           " FROM sessions WHERE book_id=92)") == 120);
        /* UI switch / daemon restart: explorer-3.db still frozen at 23:50. */
        tracker_clear_active(&t);
        assert(tracker_observe(&t, &bf, 0) == 1);
        assert(t.cur_row_start == mid_day2);
        assert(tracker_note_activity(&t, 120, mid_day2 + 240) == 2);
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=92") == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=92 AND start_time=(SELECT MIN(start_time)"
                           " FROM sessions WHERE book_id=92)") == 600);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=92 AND start_time=(SELECT MAX(start_time)"
                           " FROM sessions WHERE book_id=92)") == 240);

        /* AUD-603 regression B: buffered post-break row (start_time > frozen
         * position_ts) must be adopted cleanly after tracker_clear_active(). */
        ex(t.stats, "DELETE FROM sessions WHERE book_id=92");
        tracker_clear_active(&t);
        int64_t pb1 = mk_local(2024, 7, 8, 10, 0, 0);
        bf.opentime = pb1; bf.position_ts = pb1; bf.cpage = 110;
        assert(tracker_observe(&t, &bf, 0) == 1);
        assert(tracker_note_activity(&t, 120, pb1 + 120) == 2);
        tracker_break_session(&t, 120);
        /* Resume 20 min later (buffered Row 2 at 10:22..10:23, 60 s). */
        int64_t pb2 = pb1 + 1320;
        assert(tracker_note_activity(&t, 180, pb2 + 60) == 2);
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=92") == 2);
        /* UI switch while DB stays frozen at 10:00 -> must adopt Row 2! */
        tracker_clear_active(&t);
        assert(tracker_observe(&t, &bf, 0) == 1);
        assert(t.cur_row_start >= pb2);
        assert(tracker_note_activity(&t, 120, pb2 + 180) == 2);
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=92") == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=92 AND start_time=(SELECT MIN(start_time)"
                           " FROM sessions WHERE book_id=92)") == 120);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=92 AND start_time=(SELECT MAX(start_time)"
                           " FROM sessions WHERE book_id=92)") == 180);
    }

    tracker_close(&t);
    sqlite3_close(exp);
    unlink(ST_DB ".premigrate");
    printf("all tracker tests ok\n");
    return 0;
}
