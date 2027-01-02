#include "tracker.h"
#include "db_util.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#define TRACKER_SCHEMA_VERSION 1

static const char *SCHEMA =
    "CREATE TABLE IF NOT EXISTS sessions ("
    "  book_id INTEGER NOT NULL,"
    "  start_time INTEGER NOT NULL,"   /* = opentime aus explorer-3 */
    "  end_time INTEGER NOT NULL,"     /* = letztes position_ts */
    "  active_seconds INTEGER NOT NULL DEFAULT 0,"
    "  pages_start INTEGER,"           /* NULL = unbekannt */
    "  pages_end INTEGER,"
    "  recovered INTEGER NOT NULL DEFAULT 0,"
    "  PRIMARY KEY (book_id, start_time));"
    "CREATE TABLE IF NOT EXISTS books ("
    "  book_id INTEGER PRIMARY KEY,"
    "  title TEXT, author TEXT, cover TEXT,"
    "  cpage INTEGER, npage INTEGER, completed INTEGER,"
    "  completed_ts INTEGER NOT NULL DEFAULT 0,"
    "  last_seen INTEGER);"
    "CREATE TABLE IF NOT EXISTS sessions_archived ("
    "  book_id INTEGER NOT NULL,"
    "  start_time INTEGER NOT NULL,"
    "  end_time INTEGER NOT NULL,"
    "  active_seconds INTEGER NOT NULL DEFAULT 0,"
    "  pages_start INTEGER,"
    "  pages_end INTEGER,"
    "  recovered INTEGER NOT NULL DEFAULT 0,"
    "  PRIMARY KEY (book_id, start_time));"
    "CREATE INDEX IF NOT EXISTS idx_sessions_end_time ON sessions(end_time);"
    "CREATE INDEX IF NOT EXISTS idx_books_title ON books(lower(trim(title)));";

/* Moves estimated sessions into an archive so they no longer pollute stats.
 * Idempotent, runs when unarchived recovered rows exist. */
static const char *MIGRATE =
    "INSERT OR IGNORE INTO sessions_archived"
    " (book_id, start_time, end_time, active_seconds,"
    "  pages_start, pages_end, recovered)"
    " SELECT book_id, start_time, end_time, active_seconds,"
    "  pages_start, pages_end, recovered"
    " FROM sessions WHERE recovered = 1;"
    "DELETE FROM sessions WHERE recovered = 1;";

static int eq_ci(const char *a, const char *b)
{
    if (!a || !b)
        return 0;
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

static int exec1(sqlite3 *db, const char *sql)
{
    char *err = NULL;
    if (sqlite3_exec(db, sql, NULL, NULL, &err) != SQLITE_OK) {
        fprintf(stderr, "sql error: %s\n", err ? err : "?");
        sqlite3_free(err);
        return -1;
    }
    return 0;
}

static int query_int(sqlite3 *db, const char *sql, int *out)
{
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return -1;
    int rc = sqlite3_step(st);
    int ok = 0;
    if (rc == SQLITE_ROW) {
        *out = sqlite3_column_int(st, 0);
        ok = 1;
    } else if (rc == SQLITE_DONE) {
        ok = 0;
    } else {
        ok = -1;
    }
    sqlite3_finalize(st);
    return ok;
}

static int journal_mode_ok(sqlite3 *db)
{
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, "PRAGMA journal_mode", -1, &st, NULL) != SQLITE_OK)
        return 0;
    int ok = 0;
    if (sqlite3_step(st) == SQLITE_ROW) {
        const char *mode = (const char *)sqlite3_column_text(st, 0);
        ok = eq_ci(mode, "memory");
#ifdef BS_USE_WAL
        ok = ok || eq_ci(mode, "wal");
#else
        ok = ok || eq_ci(mode, "truncate");
#endif
    }
    sqlite3_finalize(st);
    return ok;
}

static int backup_before_migration(sqlite3 *source, const char *stats_path)
{
    char backup_path[1024];
    int n = snprintf(backup_path, sizeof(backup_path), "%s.premigrate",
                     stats_path ? stats_path : "");
    if (!stats_path || !*stats_path || n <= 0 || (size_t)n >= sizeof(backup_path))
        return -1;
    backup_path[n] = '\0';
    sqlite3 *destination = NULL;
    if (sqlite3_open(backup_path, &destination) != SQLITE_OK) {
        if (destination)
            sqlite3_close(destination);
        return -1;
    }
    sqlite3_backup *backup = sqlite3_backup_init(destination, "main",
                                                 source, "main");
    int ok = 0;
    if (backup) {
        int step = sqlite3_backup_step(backup, -1);
        int finish = sqlite3_backup_finish(backup);
        ok = step == SQLITE_DONE && finish == SQLITE_OK;
    }
    if (sqlite3_close(destination) != SQLITE_OK)
        ok = 0;
    return ok ? 0 : -1;
}

static int migrate_completed_ts(sqlite3 *db)
{
    sqlite3_stmt *st = NULL;
    int found = 0;
    if (sqlite3_prepare_v2(db, "PRAGMA table_info(books)", -1, &st, NULL)
        != SQLITE_OK)
        return -1;
    int step_rc;
    while ((step_rc = sqlite3_step(st)) == SQLITE_ROW) {
        const char *col = (const char *)sqlite3_column_text(st, 1);
        if (col && strcmp(col, "completed_ts") == 0)
            found = 1;
    }
    sqlite3_finalize(st);
    if (step_rc != SQLITE_DONE)
        return -1;
    return found ? 0 : exec1(db,
        "ALTER TABLE books ADD COLUMN completed_ts INTEGER NOT NULL DEFAULT 0");
}

int tracker_init(tracker *t, const char *stats_path, const char *explorer_path)
{
    memset(t, 0, sizeof(*t));
    t->explorer_path = explorer_path;
    struct stat before_open;
    int existed = stat(stats_path, &before_open) == 0 && before_open.st_size > 0;
    if (sqlite3_open(stats_path, &t->stats) != SQLITE_OK) {
        tracker_close(t);
        return -1;
    }
    sqlite3_busy_timeout(t->stats, 5000);

    /* The device exposes its internal storage over USB mass-storage mode.
     * TRUNCATE keeps the database self-contained; WAL sidecars could be lost
     * from a copied database. WAL remains opt-in with -DBS_USE_WAL. */
#ifdef BS_USE_WAL
    const char *journal = "PRAGMA journal_mode=WAL";
#else
    const char *journal = "PRAGMA journal_mode=TRUNCATE";
#endif

    /* Fast path: when schema version is already current and no unarchived
     * recovered rows remain, skip the BEGIN IMMEDIATE write transaction so UI
     * launches never contend with the daemon's writer. Non-WAL journal modes
     * revert to SQLite's DELETE default per connection, so restore the
     * connection mode before returning without touching the schema. */
    int user_version = 0;
    if (query_int(t->stats, "PRAGMA user_version", &user_version) == 1
        && user_version >= TRACKER_SCHEMA_VERSION) {
        int has_recovered = 0;
        int rec_rc = query_int(t->stats,
                               "SELECT 1 FROM sessions WHERE recovered = 1 LIMIT 1",
                               &has_recovered);
        if (rec_rc == 0) {
            if (!journal_mode_ok(t->stats) && exec1(t->stats, journal) != 0) {
                tracker_close(t);
                return -1;
            }
            if (exec1(t->stats, "PRAGMA synchronous=NORMAL") != 0) {
                tracker_close(t);
                return -1;
            }
            return 0;
        }
    }

    if (existed && user_version < TRACKER_SCHEMA_VERSION
        && backup_before_migration(t->stats, stats_path) != 0) {
        tracker_close(t);
        return -1;
    }
    if (exec1(t->stats, journal) != 0
        || exec1(t->stats, "PRAGMA synchronous=NORMAL") != 0) {
        tracker_close(t);
        return -1;
    }

    if (exec1(t->stats, "BEGIN IMMEDIATE") != 0
        || exec1(t->stats, SCHEMA) != 0
        || migrate_completed_ts(t->stats) != 0
        || exec1(t->stats, MIGRATE) != 0
        || (user_version < TRACKER_SCHEMA_VERSION
            && exec1(t->stats, "PRAGMA user_version = 1") != 0)
        || exec1(t->stats, "COMMIT") != 0) {
        sqlite3_exec(t->stats, "ROLLBACK", NULL, NULL, NULL);
        tracker_close(t);
        return -1;
    }
    return 0;
}

int tracker_open_readonly(tracker *t, const char *stats_path,
                          const char *explorer_path)
{
    memset(t, 0, sizeof(*t));
    t->explorer_path = explorer_path;
    if (sqlite3_open_v2(stats_path, &t->stats, SQLITE_OPEN_READONLY, NULL)
        != SQLITE_OK) {
        tracker_close(t);
        return -1;
    }
    sqlite3_busy_timeout(t->stats, 2000);
    sqlite3_stmt *st = NULL;
    int user_version = 0;
    if (sqlite3_prepare_v2(t->stats, "PRAGMA user_version", -1, &st, NULL)
            != SQLITE_OK
        || sqlite3_step(st) != SQLITE_ROW) {
        sqlite3_finalize(st);
        tracker_close(t);
        return -1;
    }
    user_version = sqlite3_column_int(st, 0);
    sqlite3_finalize(st);
    st = NULL;
    if (user_version < 1
        || sqlite3_prepare_v2(t->stats,
                              "SELECT recovered FROM sessions LIMIT 0", -1, &st,
                              NULL) != SQLITE_OK) {
        sqlite3_finalize(st);
        tracker_close(t);
        return -1;
    }
    sqlite3_finalize(st);
    return 0;
}

void tracker_clear_active(tracker *t)
{
    if (!t)
        return;
    t->cur_book = 0;
    t->cur_open = 0;
    t->cur_pos_ts = 0;
    t->cur_row_base = 0;
    t->cur_row_present = 0;
    t->cur_last_present = 0;
    t->cur_budget_used = 0;
    t->cur_row_moved = 0;
    t->cur_pages_last = 0;
    t->cur_row_start = 0;
    t->cur_activity_ts = 0;
    t->session_broken = 0;
    t->has_last_book = 0;
}

void tracker_close(tracker *t)
{
    if (t->stats) {
#ifdef BS_USE_WAL
        sqlite3_wal_checkpoint_v2(t->stats, NULL, SQLITE_CHECKPOINT_TRUNCATE,
                                  NULL, NULL);
#endif
        sqlite3_close(t->stats);
    }
    t->stats = NULL;
}

static const char *STATE_SQL =
    "SELECT s.bookid, s.opentime, s.position_ts,"
    "  IFNULL(s.cpage,0), IFNULL(s.npage,0), IFNULL(s.completed,0),"
    "  IFNULL(s.completed_ts,0),"
    "  IFNULL(b.title,''), IFNULL(b.author,''),"
    "  IFNULL((SELECT f.storageid || lower(hex(f.fast_hash)) FROM files f"
    "          WHERE f.book_id = s.bookid ORDER BY f.storageid LIMIT 1), '')"
    " FROM books_settings s JOIN books_impl b ON b.id = s.bookid"
    " WHERE s.opentime > 0 AND s.position_ts > 0"
    " ORDER BY s.opentime DESC LIMIT 1";

static void fill_state(sqlite3_stmt *st, pb_state *out)
{
    memset(out, 0, sizeof(*out));
    out->bookid = sqlite3_column_int64(st, 0);
    out->opentime = sqlite3_column_int64(st, 1);
    out->position_ts = sqlite3_column_int64(st, 2);
    /* The firmware stamps opentime when the book opens but only refreshes
     * position_ts on a page turn, so between the two position_ts still holds
     * the *previous* session's value. Reading it raw ends a session before it
     * started and makes the first page turn look like a huge gap. Clamp once
     * here, where both readers pass through. */
    if (out->position_ts < out->opentime)
        out->position_ts = out->opentime;
    out->cpage = sqlite3_column_int(st, 3);
    out->npage = sqlite3_column_int(st, 4);
    out->completed = sqlite3_column_int(st, 5);
    out->completed_ts = sqlite3_column_int64(st, 6);
    const char *title = (const char *)sqlite3_column_text(st, 7);
    const char *author = (const char *)sqlite3_column_text(st, 8);
    const char *cover = (const char *)sqlite3_column_text(st, 9);
    snprintf(out->title, sizeof(out->title), "%s", title ? title : "");
    snprintf(out->author, sizeof(out->author), "%s", author ? author : "");
    snprintf(out->cover, sizeof(out->cover), "%s", cover ? cover : "");
}

int tracker_read_state(const char *explorer_path, pb_state *out)
{
    sqlite3 *db = bs_open_explorer(explorer_path);
    if (!db)
        return -1;
    sqlite3_stmt *st = NULL;
    int rc = -1;
    if (sqlite3_prepare_v2(db, STATE_SQL, -1, &st, NULL) == SQLITE_OK) {
        int step_rc = sqlite3_step(st);
        if (step_rc == SQLITE_ROW) {
            fill_state(st, out);
            rc = 0;
        } else if (step_rc == SQLITE_DONE) {
            rc = 1;
        } else {
            rc = -1;
        }
    }
    sqlite3_finalize(st);
    sqlite3_close(db);
    return rc;
}

static int book_state_equal(const pb_state *a, const pb_state *b)
{
    return a->bookid == b->bookid
        && a->position_ts == b->position_ts
        && a->cpage == b->cpage
        && a->npage == b->npage
        && a->completed == b->completed
        && a->completed_ts == b->completed_ts
        && strcmp(a->title, b->title) == 0
        && strcmp(a->author, b->author) == 0
        && strcmp(a->cover, b->cover) == 0;
}

static int upsert_book(tracker *t, const pb_state *s)
{
    sqlite3_stmt *st = NULL;
    const char *sql =
        "INSERT INTO books"
        " (book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
        " VALUES (?1,?2,?3,?4,?5,?6,?7,?8,?9)"
        " ON CONFLICT(book_id) DO UPDATE SET title=?2, author=?3,"
        /* Never trade a known cover key for an empty one: the key is derived
         * from the firmware's files row, which disappears when the book is
         * deleted, while the cached image itself stays. Overwriting here is
         * what made the picture of a finished-and-deleted book unreachable. */
        "  cover = CASE WHEN ?4 = '' THEN cover ELSE ?4 END,"
        "  cpage=?5, npage=?6, completed=?7, completed_ts=?8, last_seen=?9";
    if (sqlite3_prepare_v2(t->stats, sql, -1, &st, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(st, 1, s->bookid);
    sqlite3_bind_text(st, 2, s->title, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 3, s->author, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 4, s->cover, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(st, 5, s->cpage);
    sqlite3_bind_int(st, 6, s->npage);
    sqlite3_bind_int(st, 7, s->completed);
    sqlite3_bind_int64(st, 8, s->completed_ts);
    sqlite3_bind_int64(st, 9, s->position_ts);
    int rc = sqlite3_step(st) == SQLITE_DONE ? 0 : -1;
    sqlite3_finalize(st);
    return rc;
}

/* pages_end of this book's last earlier session: 1 if found, 0 if none, -1 on error. */
static int prev_pages_end(tracker *t, int64_t bookid, int64_t before, int *val_out)
{
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT pages_end FROM sessions WHERE book_id=?1 AND start_time<?2"
        " AND pages_end IS NOT NULL ORDER BY start_time DESC LIMIT 1";
    if (sqlite3_prepare_v2(t->stats, sql, -1, &st, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(st, 1, bookid);
    sqlite3_bind_int64(st, 2, before);
    int step_rc = sqlite3_step(st);
    int rc = -1;
    if (step_rc == SQLITE_ROW) {
        *val_out = sqlite3_column_int(st, 0);
        rc = 1;
    } else if (step_rc == SQLITE_DONE) {
        rc = 0;
    }
    sqlite3_finalize(st);
    return rc;
}

/* Local midnight (as epoch) of the day ts falls into. Returns -1 on error. */
static int64_t local_day_start(int64_t ts)
{
    time_t tt = (time_t)ts;
    struct tm tm;
    if (!localtime_r(&tt, &tm))
        return -1;
    tm.tm_hour = 0;
    tm.tm_min = 0;
    tm.tm_sec = 0;
    tm.tm_isdst = -1;
    time_t res = mktime(&tm);
    if (res == (time_t)-1)
        return -1;
    return (int64_t)res;
}

/* Local midnight (as epoch) of the calendar day following ts. Returns -1 on error. */
static int64_t next_local_day_start(int64_t ts)
{
    time_t tt = (time_t)ts;
    struct tm tm;
    if (!localtime_r(&tt, &tm))
        return -1;
    tm.tm_mday += 1;
    tm.tm_hour = 0;
    tm.tm_min = 0;
    tm.tm_sec = 0;
    tm.tm_isdst = -1;
    time_t res = mktime(&tm);
    if (res == (time_t)-1)
        return -1;
    return (int64_t)res;
}

static int insert_session_explicit(tracker *t, int64_t bookid, int64_t start_time,
                                   int64_t end_time, int has_ps, int pages_start,
                                   int pages_end)
{
    sqlite3_stmt *st = NULL;
    const char *sql =
        "INSERT OR IGNORE INTO sessions"
        " (book_id, start_time, end_time, pages_start, pages_end)"
        " VALUES (?1,?2,?3,?4,?5)";
    if (sqlite3_prepare_v2(t->stats, sql, -1, &st, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(st, 1, bookid);
    sqlite3_bind_int64(st, 2, start_time);
    sqlite3_bind_int64(st, 3, end_time);
    if (has_ps)
        sqlite3_bind_int(st, 4, pages_start);
    else
        sqlite3_bind_null(st, 4);
    sqlite3_bind_int(st, 5, pages_end);
    int rc = sqlite3_step(st) == SQLITE_DONE ? 0 : -1;
    sqlite3_finalize(st);
    return rc;
}

static int insert_session(tracker *t, int64_t bookid, int64_t start_time,
                          int64_t end_time, int cpage, int pages_start_known)
{
    int prev = -1;
    int prev_rc = prev_pages_end(t, bookid, start_time, &prev);
    if (prev_rc < 0)
        return -1;
    int has_ps = 0;
    int ps = cpage;
    if (prev_rc == 1 && prev >= 0) {
        int diff = cpage > prev ? cpage - prev : prev - cpage;
        if (!pages_start_known || diff <= MAX_PAGES_PER_TICK) {
            ps = prev;
            has_ps = 1;
        } else {
            /* Large jump from previous session (e.g. TOC jump or re-read):
             * start cleanly at the current page instead of distorting pace. */
            ps = cpage;
            has_ps = 1;
        }
    } else if (pages_start_known) {
        ps = cpage;
        has_ps = 1;
    }
    return insert_session_explicit(t, bookid, start_time, end_time,
                                   has_ps, ps, cpage);
}

/* Sets a session row's end and time. Deliberately SET, not +=: the firmware
 * only reports where a session began and when its last page turn was, so the
 * row is recomputed from those endpoints every time one of them moves. */
static int set_session(tracker *t, int64_t bookid, int64_t start_time,
                       int64_t end_time, int64_t active, int pages_end)
{
    sqlite3_stmt *st = NULL;
    const char *sql =
        "UPDATE sessions SET end_time=?1, active_seconds=?2,"
        " pages_end=?3 WHERE book_id=?4 AND start_time=?5";
    if (sqlite3_prepare_v2(t->stats, sql, -1, &st, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(st, 1, end_time);
    sqlite3_bind_int64(st, 2, active);
    sqlite3_bind_int(st, 3, pages_end);
    sqlite3_bind_int64(st, 4, bookid);
    sqlite3_bind_int64(st, 5, start_time);
    int rc = sqlite3_step(st) == SQLITE_DONE ? 0 : -1;
    sqlite3_finalize(st);
    return rc;
}

/* Take over a row that already exists after a daemon restart. Its persisted
 * time becomes the floor we build on instead of overwriting it with zero.
 * Returns 1 if row exists, 0 if no row, -1 on SQLite error. */
static int adopt_row(tracker *t, int64_t bookid, int64_t start_time,
                     int64_t *active_out)
{
    sqlite3_stmt *st = NULL;
    *active_out = 0;
    if (sqlite3_prepare_v2(t->stats,
                           "SELECT active_seconds FROM sessions"
                           " WHERE book_id=?1 AND start_time=?2",
                           -1, &st, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(st, 1, bookid);
    sqlite3_bind_int64(st, 2, start_time);
    int step_rc = sqlite3_step(st);
    int rc = -1;
    if (step_rc == SQLITE_ROW) {
        *active_out = sqlite3_column_int64(st, 0);
        rc = 1;
    } else if (step_rc == SQLITE_DONE) {
        rc = 0;
    }
    sqlite3_finalize(st);
    return rc;
}

/* Find the latest row for this open session (covering uninterrupted,
 * post-break, or post-midnight rows on daemon restart).
 * Returns 1 if found, 0 if none, -1 on SQLite error. */
static int find_latest_session_row(tracker *t, int64_t bookid,
                                   int64_t min_start, int64_t max_ts,
                                   int64_t *start_out, int64_t *end_out,
                                   int64_t *active_out)
{
    sqlite3_stmt *st = NULL;
    *start_out = 0;
    *end_out = 0;
    *active_out = 0;
    if (sqlite3_prepare_v2(t->stats,
                           "SELECT start_time, end_time, active_seconds"
                           " FROM sessions"
                           " WHERE book_id=?1 AND start_time>=?2"
                           "   AND start_time<=?3"
                           " ORDER BY start_time DESC LIMIT 1",
                           -1, &st, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(st, 1, bookid);
    sqlite3_bind_int64(st, 2, min_start);
    sqlite3_bind_int64(st, 3, max_ts);
    int step_rc = sqlite3_step(st);
    int rc = -1;
    if (step_rc == SQLITE_ROW) {
        *start_out = sqlite3_column_int64(st, 0);
        *end_out = sqlite3_column_int64(st, 1);
        *active_out = sqlite3_column_int64(st, 2);
        rc = 1;
    } else if (step_rc == SQLITE_DONE) {
        rc = 0;
    }
    sqlite3_finalize(st);
    return rc;
}

/* Clamp single-tick page jumps (e.g. TOC jumps) so they cannot inflate the
 * page-time ceiling, while still allowing multi-hour sparse firmware flushes. */
static int clamp_page_delta(int delta, int64_t dt_present)
{
    if (delta <= 0)
        return 0;
    int64_t max_delta = MAX_PAGES_PER_TICK;
    if (dt_present > POLL_SECONDS)
        max_delta += (dt_present - POLL_SECONDS) / 60;
    if (max_delta > 1000000)
        max_delta = 1000000;
    return delta > (int)max_delta ? (int)max_delta : delta;
}

/* What an observed row may claim: the time the daemon was demonstrably running
 * since the row began, but never more than the pages actually turned make
 * plausible. Presence alone would credit a book lying open on an awake device. */
static int64_t measured(int64_t present, int pages, int64_t used)
{
    if (present < 0)
        present = 0;
    if (pages < 0)
        pages = 0;
    int64_t by_pages = (int64_t)pages * SECONDS_PER_PAGE_CAP - used;
    if (by_pages < 0)
        by_pages = 0;
    return present < by_pages ? present : by_pages;
}

/* Pick up the final firmware endpoint when a book switch raced past our last
 * observation. Net page progress only needs the first and final cpage. */
static void refresh_current(tracker *t, int64_t present)
{
    sqlite3 *db = bs_open_explorer(t->explorer_path);
    if (!db)
        return;
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
                           "SELECT position_ts,IFNULL(cpage,0)"
                           " FROM books_settings WHERE bookid=?1 AND opentime=?2"
                           " ORDER BY profileid LIMIT 1",
                           -1, &st, NULL) == SQLITE_OK) {
        sqlite3_bind_int64(st, 1, t->cur_book);
        sqlite3_bind_int64(st, 2, t->cur_open);
        if (sqlite3_step(st) == SQLITE_ROW) {
            int64_t position_ts = sqlite3_column_int64(st, 0);
            if (position_ts < t->cur_open)
                position_ts = t->cur_open;
            const int cpage = sqlite3_column_int(st, 1);
            int delta = cpage > t->cur_pages_last
                ? cpage - t->cur_pages_last
                : t->cur_pages_last - cpage;
            t->cur_row_moved += clamp_page_delta(delta,
                                                 present - t->cur_last_present);
            t->cur_pages_last = cpage;
            sqlite3_stmt *update = NULL;
            if (sqlite3_prepare_v2(t->stats,
                                   "UPDATE books SET cpage=?1,last_seen=?2"
                                   " WHERE book_id=?3",
                                   -1, &update, NULL) == SQLITE_OK) {
                sqlite3_bind_int(update, 1, cpage);
                sqlite3_bind_int64(update, 2, position_ts);
                sqlite3_bind_int64(update, 3, t->cur_book);
                if (sqlite3_step(update) == SQLITE_DONE)
                    t->has_last_book = 0;
            }
            sqlite3_finalize(update);
        }
    }
    sqlite3_finalize(st);
    sqlite3_close(db);
}

static int64_t calc_row_active(int64_t row_base, int64_t row_start,
                               int64_t row_present, int row_moved,
                               int64_t budget_used, int64_t present,
                               int64_t end_time)
{
    int64_t active = row_base
        + measured(present - row_present, row_moved, budget_used);
    const int64_t span = end_time >= row_start
        ? end_time - row_start + 1 : 0;
    if (active > span && span >= row_base)
        active = span;
    return active;
}

/* Persist the current row at a real boundary, splitting it if that boundary
 * crossed local midnight without another firmware position update. Wrapped in
 * a single transaction so in-memory state is preserved on any SQLite failure. */
static int write_current(tracker *t, int64_t present, int64_t end_time,
                         int day1_pages_end, int new_pages_last,
                         int new_row_moved)
{
    if (end_time < t->cur_pos_ts)
        end_time = t->cur_pos_ts;
    if (end_time < t->cur_row_start)
        end_time = t->cur_row_start;

    int64_t row_start = t->cur_row_start;
    int64_t row_base = t->cur_row_base;
    int64_t row_present = t->cur_row_present;
    int64_t budget_used = t->cur_budget_used;
    const int row_moved = new_row_moved;

    if (exec1(t->stats, "BEGIN IMMEDIATE") != 0)
        return -1;

    const int64_t end_midnight = local_day_start(end_time);
    if (end_midnight >= 0 && row_start < end_midnight) {
        int64_t day1_next = next_local_day_start(row_start);
        if (day1_next < 0 || day1_next > end_midnight)
            day1_next = end_midnight;
        int64_t day1_end = day1_next - 1;
        if (day1_end < row_start)
            day1_end = row_start;

        int64_t gained = present - row_present;
        if (gained < 0)
            gained = 0;

        const int64_t day1_span = day1_next - row_start;
        const int64_t dayN_span = end_time - end_midnight;
        const int64_t active_span = day1_span + dayN_span;
        const int64_t before = active_span > 0
            ? gained * day1_span / active_span : 0;
        const int64_t credit = measured(gained, row_moved, budget_used);
        const int64_t before_credit = gained > 0
            ? credit * before / gained : 0;

        int64_t day1_active = row_base + before_credit;
        if (day1_active > day1_span && day1_span >= row_base)
            day1_active = day1_span;
        const int64_t used_day1 = day1_active > row_base
            ? day1_active - row_base : 0;

        int64_t existing_day2 = 0;
        const int day2_exists = adopt_row(t, t->cur_book, end_midnight,
                                          &existing_day2);
        if (day2_exists < 0)
            goto rollback;

        if (!(day2_exists > 0 && used_day1 == 0)) {
            if (set_session(t, t->cur_book, row_start, day1_end,
                            day1_active, day1_pages_end) != 0)
                goto rollback;
        }
        if (day2_exists == 0) {
            if (insert_session_explicit(t, t->cur_book, end_midnight, end_time,
                                        1, day1_pages_end, new_pages_last) != 0)
                goto rollback;
        }
        row_start = end_midnight;
        row_base = day2_exists > 0 ? existing_day2 : 0;
        row_present = present - (gained - before);
        budget_used += used_day1;
    }

    const int64_t active = calc_row_active(row_base, row_start, row_present,
                                           row_moved, budget_used,
                                           present, end_time);
    if (set_session(t, t->cur_book, row_start, end_time,
                    active, new_pages_last) != 0)
        goto rollback;

    if (exec1(t->stats, "COMMIT") != 0)
        goto rollback;

    t->cur_row_start = row_start;
    t->cur_row_base = row_base;
    t->cur_row_present = row_present;
    t->cur_budget_used = budget_used;
    t->cur_row_moved = row_moved;
    t->cur_pages_last = new_pages_last;
    t->cur_last_present = present;
    return 0;

rollback:
    sqlite3_exec(t->stats, "ROLLBACK", NULL, NULL, NULL);
    return -1;
}

int tracker_flush(tracker *t, int64_t present, int64_t end_time)
{
    if (!t || t->cur_book <= 0 || t->session_broken)
        return 0;
    const int64_t pending = present - t->cur_last_present;
    int64_t logical_end = t->cur_pos_ts;
    if (pending > 0 && end_time > logical_end) {
        logical_end += pending;
        if (logical_end > end_time)
            logical_end = end_time;
    }
    const int prev_pages = t->cur_pages_last;
    refresh_current(t, present);
    return write_current(t, present, logical_end, prev_pages,
                         t->cur_pages_last, t->cur_row_moved);
}

#define ACTIVITY_FLUSH_SECONDS 60

int tracker_note_activity(tracker *t, int64_t present, int64_t wall_now)
{
    if (!t || t->cur_book <= 0)
        return 0;

    const int64_t prev_end = t->cur_activity_ts > t->cur_pos_ts
        ? t->cur_activity_ts : t->cur_pos_ts;
    if (wall_now <= 0)
        wall_now = prev_end;

    /* If wall_now is more than PRESENCE_GAP_SECONDS past the adopted row's
     * latest endpoint (e.g., daemon restarted hours after explorer-3.db was
     * last flushed), never stretch yesterday's closed row across hours or
     * midnight: break cleanly and start a fresh session row at wall_now. */
    if (!t->session_broken && prev_end > 0
        && wall_now - prev_end > PRESENCE_GAP_SECONDS) {
        tracker_break_session(t, t->cur_last_present);
        if (!t->session_broken)
            return -1;
    }

    if (t->session_broken) {
        /* Reader stayed open across a > PRESENCE_GAP_SECONDS lock/idle break
         * and the user resumed turning pages while explorer-3.db is still
         * buffered in RAM. Start a fresh session row cleanly. */
        if (wall_now <= prev_end)
            wall_now = prev_end + 1;

        int64_t first_page = present - t->cur_last_present;
        if (first_page < 0)
            first_page = 0;
        if (first_page > SECONDS_PER_PAGE_CAP)
            first_page = SECONDS_PER_PAGE_CAP;

        int64_t min_start = prev_end + 1;
        if (wall_now - prev_end > PRESENCE_GAP_SECONDS)
            min_start = prev_end + PRESENCE_GAP_SECONDS + 1;
        const int64_t pos_midnight = local_day_start(wall_now);
        if (pos_midnight >= 0 && prev_end < pos_midnight
            && min_start < pos_midnight)
            min_start = pos_midnight;

        int64_t new_start = wall_now - first_page;
        if (new_start < min_start)
            new_start = min_start;
        if (new_start > wall_now)
            new_start = wall_now;
        if (first_page > wall_now - new_start)
            first_page = wall_now - new_start;

        int64_t row_base = 0;
        if (insert_session(t, t->cur_book, new_start, wall_now,
                           t->cur_pages_last, 1) != 0)
            return -1;
        if (adopt_row(t, t->cur_book, new_start, &row_base) < 0)
            return -1;

        tracker saved = *t;
        t->cur_row_start = new_start;
        t->cur_row_base = row_base;
        t->cur_row_present = present - first_page;
        t->cur_last_present = present - first_page;
        t->cur_budget_used = 0;
        t->cur_row_moved = 1;
        t->cur_pos_ts = wall_now;
        t->cur_activity_ts = wall_now;
        t->session_broken = 0;

        if (write_current(t, present, wall_now, t->cur_pages_last,
                          t->cur_pages_last, 1) != 0) {
            *t = saved;
            return -1;
        }
        return 2;
    }

    if (wall_now > t->cur_activity_ts)
        t->cur_activity_ts = wall_now;

    /* Keep the page-time budget aligned with verified active reading when
     * eink-reader buffers cpage updates in RAM until exit (or when one ADE
     * cpage spans several physical e-ink screen turns). */
    const int64_t needed =
        (present - t->cur_row_present) + t->cur_budget_used;
    const int64_t budget = (int64_t)t->cur_row_moved * SECONDS_PER_PAGE_CAP;
    if (needed > budget && needed / SECONDS_PER_PAGE_CAP < 1000000)
        t->cur_row_moved = (int)((needed + SECONDS_PER_PAGE_CAP - 1)
                                 / SECONDS_PER_PAGE_CAP);

    if (present - t->cur_last_present >= ACTIVITY_FLUSH_SECONDS) {
        const int64_t end_ts = wall_now > t->cur_pos_ts
            ? wall_now : t->cur_pos_ts;
        if (write_current(t, present, end_ts, t->cur_pages_last,
                          t->cur_pages_last, t->cur_row_moved) != 0)
            return -1;
        if (end_ts > t->cur_pos_ts)
            t->cur_pos_ts = end_ts;
        return 2;
    }
    return 1;
}

void tracker_break_session(tracker *t, int64_t present)
{
    if (!t || t->cur_book <= 0)
        return;
    if (!t->session_broken) {
        const int64_t end_ts = t->cur_activity_ts > t->cur_pos_ts
            ? t->cur_activity_ts : t->cur_pos_ts;
        if (tracker_flush(t, present, end_ts) == 0) {
            if (end_ts > t->cur_pos_ts)
                t->cur_pos_ts = end_ts;
            t->session_broken = 1;
            t->cur_last_present = present;
        }
    } else {
        t->cur_last_present = present;
    }
}

int tracker_recover(tracker *t)
{
    sqlite3 *db = bs_open_explorer(t->explorer_path);
    if (!db)
        return -1;
    const char *sql =
        "SELECT s.bookid, s.opentime, s.position_ts,"
        "  IFNULL(s.cpage,0), IFNULL(s.npage,0), IFNULL(s.completed,0),"
        "  IFNULL(s.completed_ts,0),"
        "  IFNULL(b.title,''), IFNULL(b.author,''),"
        "  IFNULL((SELECT f.storageid || lower(hex(f.fast_hash)) FROM files f"
        "          WHERE f.book_id = s.bookid ORDER BY f.storageid LIMIT 1), '')"
        " FROM books_settings s JOIN books_impl b ON b.id = s.bookid"
        " WHERE (s.opentime > 0 AND s.position_ts > 0)"
        "    OR (s.completed = 1 AND s.completed_ts > 0)";
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK) {
        sqlite3_close(db);
        return -1;
    }
    if (exec1(t->stats, "BEGIN IMMEDIATE") != 0) {
        sqlite3_finalize(st);
        sqlite3_close(db);
        return -1;
    }
    int n = 0;
    int step_rc;
    while ((step_rc = sqlite3_step(st)) == SQLITE_ROW) {
        pb_state s;
        fill_state(st, &s);
        if (upsert_book(t, &s) != 0) {
            sqlite3_exec(t->stats, "ROLLBACK", NULL, NULL, NULL);
            sqlite3_finalize(st);
            sqlite3_close(db);
            return -1;
        }
        n++;
    }
    sqlite3_finalize(st);
    sqlite3_close(db);
    if (step_rc != SQLITE_DONE || exec1(t->stats, "COMMIT") != 0) {
        sqlite3_exec(t->stats, "ROLLBACK", NULL, NULL, NULL);
        return -1;
    }
    t->has_last_book = 0;
    return n;
}

int tracker_observe(tracker *t, const pb_state *s, int64_t present)
{
    if (!s || s->bookid <= 0)
        return 0;

    /* Marking a book finished does not necessarily turn a page. Persist its
     * metadata before the position-based early return, but skip redundant
     * writes when nothing changed to avoid 30 s idle flash wear. */
    if (!t->has_last_book || !book_state_equal(&t->last_book, s)) {
        if (upsert_book(t, s) == 0) {
            t->last_book = *s;
            t->has_last_book = 1;
        }
    }

    const int fresh = (s->bookid != t->cur_book || s->opentime != t->cur_open);
    if (!fresh && s->position_ts <= t->cur_pos_ts
        && s->cpage == t->cur_pages_last)
        return 0;

    if (fresh) {
        tracker_flush(t, present, s->opentime - 1);

        int64_t start_row = s->opentime;
        int64_t row_base = 0;
        int64_t adopted_end = 0;
        int adopted_existing = 0;

        /* Inspect the latest existing row for this open session:
         * - Only widen the upper bound past s->position_ts (up to now_ts) when
         *   an anchor row at start_time == s->opentime already exists, so
         *   buffered midnight-split and post-break rows created while
         *   explorer-3.db stayed frozen in RAM are adopted after a UI switch
         *   or daemon restart, without matching unrelated future rows when a
         *   brand-new earlier opentime is observed.
         * - If within PRESENCE_GAP_SECONDS of position_ts (or ending past it),
         *   adopt it; otherwise start a fresh row at position_ts. */
        int64_t anchor_base = 0;
        int has_anchor = adopt_row(t, s->bookid, s->opentime, &anchor_base);
        if (has_anchor < 0)
            return -1;
        int64_t lat_start = 0;
        int64_t lat_end = 0;
        int64_t lat_active = 0;
        const int64_t now_ts = (int64_t)time(NULL);
        const int64_t lookup_max =
            (has_anchor == 1 && now_ts > s->position_ts)
                ? now_ts
                : s->position_ts;
        int lat_rc = find_latest_session_row(t, s->bookid, s->opentime,
                                             lookup_max, &lat_start,
                                             &lat_end, &lat_active);
        if (lat_rc < 0)
            return -1;
        if (lat_rc == 1) {
            if (s->position_ts <= lat_end + PRESENCE_GAP_SECONDS) {
                start_row = lat_start;
                row_base = lat_active;
                adopted_end = lat_end;
                adopted_existing = 1;
            } else {
                start_row = s->position_ts;
            }
        }

        const int64_t pos_midnight = local_day_start(s->position_ts);
        if (!adopted_existing && lat_rc == 0 && pos_midnight >= 0
            && s->opentime < pos_midnight) {
            int64_t day2_base = 0;
            int day2_rc = adopt_row(t, s->bookid, pos_midnight, &day2_base);
            if (day2_rc < 0)
                return -1;
            if (day2_rc == 1) {
                start_row = pos_midnight;
                row_base = day2_base;
                adopted_end = s->position_ts;
                adopted_existing = 1;
            }
        }

        if (!adopted_existing) {
            if (insert_session(t, s->bookid, start_row, s->position_ts,
                               s->cpage, 1) != 0)
                return -1;
            if (adopt_row(t, s->bookid, start_row, &row_base) < 0)
                return -1;
        }

        const int64_t effective_end =
            (adopted_existing && adopted_end > s->position_ts)
                ? adopted_end
                : s->position_ts;

        tracker saved = *t;
        t->cur_book = s->bookid;
        t->cur_open = s->opentime;
        t->cur_row_start = start_row;
        t->cur_row_base = row_base;
        t->cur_row_present = present;
        t->cur_last_present = present;
        t->cur_budget_used = 0;
        t->cur_row_moved = 1; /* the page being read counts */
        t->cur_pages_last = s->cpage;
        t->cur_pos_ts = effective_end;
        t->cur_activity_ts = effective_end;
        t->session_broken = 0;

        /* Avoid rewinding end_time or writing unnecessarily when re-adopting an
         * existing row that already ends at or past s->position_ts. */
        if (!adopted_existing || s->position_ts > adopted_end) {
            if (write_current(t, present, effective_end, s->cpage, s->cpage, 1) != 0) {
                *t = saved;
                return -1;
            }
        }
        return 1;
    }

    if (t->session_broken) {
        /* Reader stayed open across a > PRESENCE_GAP_SECONDS sleep/pause and
         * the user just turned a page to start a new reading session. */
        int64_t first_page = present - t->cur_last_present;
        if (first_page < 0)
            first_page = 0;
        if (first_page > SECONDS_PER_PAGE_CAP)
            first_page = SECONDS_PER_PAGE_CAP;

        const int64_t prev_end = t->cur_activity_ts > t->cur_pos_ts
            ? t->cur_activity_ts : t->cur_pos_ts;
        int64_t min_start = prev_end + 1;
        if (s->position_ts - prev_end > PRESENCE_GAP_SECONDS)
            min_start = prev_end + PRESENCE_GAP_SECONDS + 1;
        const int64_t pos_midnight = local_day_start(s->position_ts);
        if (pos_midnight >= 0 && prev_end < pos_midnight
            && min_start < pos_midnight)
            min_start = pos_midnight;

        int64_t new_start = s->position_ts - first_page;
        if (new_start < min_start)
            new_start = min_start;
        if (new_start > s->position_ts)
            new_start = s->position_ts;
        if (first_page > s->position_ts - new_start)
            first_page = s->position_ts - new_start;

        const int prev_pages = t->cur_pages_last;
        const int delta = s->cpage > prev_pages
            ? s->cpage - prev_pages
            : prev_pages - s->cpage;
        const int moved = 1 + clamp_page_delta(delta, first_page);

        int64_t row_base = 0;
        if (insert_session(t, s->bookid, new_start, s->position_ts,
                           s->cpage, 1) != 0)
            return -1;
        if (adopt_row(t, s->bookid, new_start, &row_base) < 0)
            return -1;

        tracker saved = *t;
        t->cur_row_start = new_start;
        t->cur_row_base = row_base;
        t->cur_row_present = present - first_page;
        t->cur_last_present = present - first_page;
        t->cur_budget_used = 0;
        t->cur_row_moved = moved;
        t->cur_pages_last = s->cpage;
        t->cur_pos_ts = s->position_ts;
        t->cur_activity_ts = s->position_ts;
        t->session_broken = 0;

        if (write_current(t, present, s->position_ts, prev_pages,
                          s->cpage, moved) != 0) {
            *t = saved;
            return -1;
        }
        return 1;
    }

    /* Distance, not difference: reading backwards to check something is still
     * reading, and a session that ends on an earlier page than it started must
     * not end up with a page budget of zero. Clamp single-tick TOC jumps. */
    const int delta = s->cpage > t->cur_pages_last
        ? s->cpage - t->cur_pages_last
        : t->cur_pages_last - s->cpage;
    const int new_row_moved = t->cur_row_moved
        + clamp_page_delta(delta, present - t->cur_last_present);
    const int day1_pages_end = t->cur_pages_last;

    const int64_t effective_end =
        s->position_ts > t->cur_activity_ts ? s->position_ts : t->cur_activity_ts;
    if (write_current(t, present, effective_end, day1_pages_end,
                      s->cpage, new_row_moved) != 0)
        return -1;
    if (effective_end > t->cur_pos_ts)
        t->cur_pos_ts = effective_end;
    if (effective_end > t->cur_activity_ts)
        t->cur_activity_ts = effective_end;
    return 2;
}
