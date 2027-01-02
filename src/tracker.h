#ifndef TRACKER_H
#define TRACKER_H

#include <stdint.h>
#include <sqlite3.h>

#define POLL_SECONDS 30
/* Ceiling on what one page of reading may be worth, borrowed from the
 * winst0niuss fork. Presence alone cannot tell reading from a book lying open
 * on an awake device; the pages actually turned can. Loose on purpose: the
 * measured pace is 90-103 s a page, so this never bites during real reading and
 * only caps the pathological case. */
#define SECONDS_PER_PAGE_CAP 300
/* How long a gap between two daemon loops may be and still count as the daemon
 * having been continuously present. Reading time is the sum of such gaps. The
 * device suspends between page turns, so while a page is being read the loop
 * only comes round at the next page turn: the gap IS the time spent on that
 * page. It therefore matches the per-page ceiling -- any page read within
 * 5 minutes counts in full (the measured pace is 90-103 s a page; the former
 * 120 s limit dropped every slower page entirely). Longer gaps are treated as
 * the reader having walked away / locked the device and are not credited. */
#define PRESENCE_GAP_SECONDS SECONDS_PER_PAGE_CAP
/* Ceiling on single-tick page delta contribution to cur_row_moved so TOC jumps
 * do not inflate the page-time budget. */
#define MAX_PAGES_PER_TICK 20
/* Settle time after a library write before reading it back; also breaks the
 * self-trigger loop our own read would otherwise cause. */
#define DEBOUNCE_SECONDS 2

/* Latest reading state from the firmware DB (explorer-3.db). */
typedef struct {
    int64_t bookid;
    int64_t opentime;    /* session start (last open) */
    int64_t position_ts; /* last position update */
    int cpage, npage, completed;
    int64_t completed_ts;
    char title[256];
    char author[256];
    char cover[128];     /* "<storageid><hex-fast_hash>" or "" */
} pb_state;

typedef struct {
    sqlite3 *stats;
    const char *explorer_path;
    int64_t cur_book, cur_open, cur_pos_ts;
    int64_t cur_row_base;    /* active_seconds the row already had when adopted */
    int64_t cur_row_present; /* presence total when the row was adopted */
    int64_t cur_last_present;/* presence total at the last persisted endpoint */
    int64_t cur_budget_used; /* page-budget seconds assigned to earlier day rows */
    int cur_row_moved;       /* pages moved since, as distance -- back counts too */
    int cur_pages_last;      /* last cpage seen, to measure that distance */
    int64_t cur_row_start;   /* start_time of the row we currently write to */
    int64_t cur_activity_ts; /* latest wall-clock reading activity timestamp */
    int session_broken;      /* 1 after an idle/sleep break (> PRESENCE_GAP_SECONDS) */
    int has_last_book;
    pb_state last_book;      /* cached last upserted book metadata to avoid idle writes */
} tracker;

/* Opens/creates our own stats DB. 0 = ok. */
int tracker_init(tracker *t, const char *stats_path, const char *explorer_path);
/* Opens an already-initialized stats DB read-only without any write lock. 0 = ok. */
int tracker_open_readonly(tracker *t, const char *stats_path, const char *explorer_path);
/* Reads the most recently opened book state. 0 = ok, 1 = no book, <0 = error. */
int tracker_read_state(const char *explorer_path, pb_state *out);
/* Backfills sessions created while no daemon was running. */
int tracker_recover(tracker *t);
/* One poll tick. present is the daemon's own cumulative count of seconds it was
 * demonstrably running (see PRESENCE_GAP_SECONDS). The firmware's endpoints
 * span standby as well as reading and cannot tell them apart, so the session's
 * time comes from this counter rather than from the endpoints. */
int tracker_observe(tracker *t, const pb_state *s, int64_t present);
/* Writes the current session through end_time. Call before any code path that
 * would lose the in-memory presence counter (book switch, daemon exit). Safe
 * to call when no session is active. Returns 0 on success/no-op, -1 on error. */
int tracker_flush(tracker *t, int64_t present, int64_t end_time);
/* Records verified reader CPU page-turn activity while eink-reader buffers
 * explorer-3.db writes in RAM until book close. Keeps the page-time budget in
 * sync with active reading, checkpoints periodically (>= 60 s) with zero idle
 * writes, and starts a fresh session row if resuming after a >5 min break.
 * Returns 2 if persisted to DB, 1 if noted in memory, 0 if no active book,
 * or -1 on SQLite error. */
int tracker_note_activity(tracker *t, int64_t present, int64_t wall_now);
/* Flushes and ends the current session after a long idle/sleep gap while the
 * reader stayed open, so subsequent reading starts a new session row. */
void tracker_break_session(tracker *t, int64_t present);
/* Clears active in-memory session tracking (e.g. after reader closes). */
void tracker_clear_active(tracker *t);
void tracker_close(tracker *t);

#endif
