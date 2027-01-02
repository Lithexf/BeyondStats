# Audit 6 Forensic Notes — Core C, Daemon, Persistence, Lock Screen, Syslog & Test Suite

**Auditor Scope:** `src/*`, `syslog/*`, `test/*` (read-only on codebase)  
**Baseline Commit:** `5dfa106` (`main`) + uncommitted working-tree changes in `src/daemon.c`, `syslog/daemon.c`, `src/stats_model.c`, `syslog/device_logs/README.md`, `test/test_daemon.c`, `test/test_stats_model.c`  
**Prior Baseline:** `audit/AUDIT_REPORT_5.md` (`eccbfe9`) & `audit/AUDIT_5_CLOSURE.md` (`d534efe`, `BeyondStats-f90`)  
**Read-Only Checks Executed:** `sh tools/check.sh` (all 9 regression tripwires + `tools/check_hardfp_symbols.sh`: PASS), `diff -u` parity check (`src/daemon.c` vs `syslog/daemon.c`), isolation & privacy `grep` across `src/`, `syslog/`, `test/`, `qt/`, `inkview/`, `Makefile`, `CMakeLists.txt`, `packaging/`, `tools/`.  
*(Host `make test` / `make test-asan` were NOT executed to preserve strict workspace read-only compliance — `build/` is inside the repo.)*

---

## Audit-5 Delta Summary (Core / Daemon / DB / Tests)

- **`AUD-301` (HIGH — `tracker.c` restart row adoption & rollback):** Fixed for `explorer-3.db`-flushed sessions in `63ad250`, **REGRESSED / INCOMPLETE under buffered `eink-reader` sessions** (`tracker_note_activity()` + `tracker_clear_active()`), tracked below as **`CORE-02`**.
- **`AUD-302` (HIGH — `updater.c` 40 s timeout / `NetDisconnect` off main thread):** **VERIFIED RESOLVED** (`src/updater.c` is check-only, 10 s timeout, single attempt, zero `NetDisconnect()`, zero OTA install/restart code).
- **`AUD-304` (MEDIUM — future-date & `recovered = 1` query consistency):** **VERIFIED RESOLVED** across `stats_db.c` and `stats_model.c`. New consistency divergences introduced post-f90 (`> 10 s` Read Today per-row filter and `lifetime_hours` vs `year_seconds`/`month_seconds`) are tracked as **`CORE-04`** and **`CORE-05`**.
- **`AUD-306` (MEDIUM — `daemon.c` upgrade handoff retry & test):** **VERIFIED RESOLVED** (`10 × 50 ms` `acquire_pidfile()` retry loop in `src/daemon.c:800-806` + `Test 3` in `test/test_daemon.c:304-334`).
- **`AUD-307` (LOW — residual dead OTA/validator code):** **VERIFIED RESOLVED** (`bs_validate.c` 4/4 functions wired in production; `updater.c` has no dead OTA/release-notes paths).
- **`AUD-106` (LOW — cover-parser fuzzing):** **VERIFIED RESOLVED** (`test/fuzz/fuzz_smoke.c` exercises validators, config patcher, EPUB/FB2/gzip/ZIP cover parsers, and lock-screen renderer).

---

## Findings Summary

| Severity | Count | IDs |
|---|---:|---|
| **CRITICAL** | 0 | — |
| **HIGH** | 3 | `CORE-01`, `CORE-02`, `CORE-03` |
| **MEDIUM** | 10 | `CORE-04`, `CORE-05`, `CORE-06`, `CORE-07`, `CORE-08`, `CORE-09`, `CORE-10`, `CORE-11`, `CORE-12`, `CORE-13` |
| **LOW** | 5 | `CORE-14`, `CORE-15`, `CORE-16`, `CORE-17`, `CORE-18` |
| **INFO** | 1 | `CORE-19` |
| **Total** | **19** | 3 high, 10 medium, 5 low, 1 info |

---

## Full Findings (CRITICAL → INFO)

### [ID: CORE-01] Closing BeyondStats UI leaves the daemon stuck in infinite `poll(-1)` sleep while resident `eink-reader` resumes buffered reading
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B, H — Correctness & Core Feature Failure
- **Audit-5 Delta:** NEW (introduced in `27b67e2`)
- **Location:** `src/daemon.c:874-877, 1099-1143`, `syslog/daemon.c:962-966, 1277-1340`, `test/test_daemon.c:640-660`
- **Evidence:**
```c
// src/daemon.c:874-877
const int reader_pid = beyondstats_ui_active()
    ? 0
    : reader_process_pid(&cached_reader_pid);
const int active = (reader_pid > 0);
```
```c
// src/daemon.c:1121-1143 (after active becomes 0 while UI is open)
was_active = 0;
...
has_reader_cpu = 0;
has_reader_vcsw = 0;
...
if (wfd < 0) {
    timeout_ms = poll_secs * 1000;
} else if (!was_active || (t.session_broken && !has_reader_proc)) {
    timeout_ms = -1;
}
```
Live PB619 confirmation in `syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl`:
```json
{"ts":"2027-01-02T13:19:50+0100","src":"qt","event":"ui_exit","data":{}}
{"ts":"2027-01-02T13:23:32+0100","src":"daemon","event":"wakeup","data":{"reason":"inotify_db","trigger_file":"explorer-3.db","timeout_ms":-1,"waited_boot_sec":235,"was_active":false}}
```
- **What's wrong:** When a user is reading in `eink-reader.app` and switches to BeyondStats UI, `bs_ui_set_active(1)` causes `beyondstats_ui_active()` to force `reader_pid = 0` (`active = 0`). The daemon flushes, clears `was_active = 0`, closes `pidfd`, resets `has_reader_cpu`/`has_reader_vcsw`, and enters `poll(..., -1)` watching only `sig_pipe[0]` and `wfd` (`explorer-3/`). When the user exits BeyondStats UI (`bs_ui_set_active(0)` unlinks `/tmp/beyondstats-ui.active`) and switches back to the already-resident `eink-reader.app`, **nothing wakes the daemon**. Because PocketBook's `eink-reader.app` buffers page turns in RAM until book close, `explorer-3.db` is untouched and the daemon sleeps indefinitely. Even when the book is eventually closed and `explorer-3.db` flushes, `was_active` was `0`, so `gap = 0` and either `eink-reader` has already exited during the 2 s debounce (skipping the DB read entirely!) or `0` seconds are credited for the entire post-UI sitting.
- **Impact:** Checking BeyondStats mid-book and returning to `eink-reader` silently blinds the daemon and drops all subsequent reading time (and potentially final page/completion sync) until another book is opened.
- **Root cause / vibe-code pattern:** `27b67e2` suppressed `reader_pid` when `beyondstats_ui_active()` returned 1 without adding a wakeup mechanism (e.g., polling every 1 s while `ui_active == 1` or monitoring the UI PID via `pidfd` / `SIGUSR1`) when `UI_ACTIVE_FILE` is removed. `test/test_daemon.c:654-656` removed `MOCK_READER_PID` immediately after `bs_ui_set_active(0)`, never testing post-UI resume.
- **Related findings:** `CORE-02`, `CORE-06`, `CORE-08`, `CORE-17`

---

### [ID: CORE-02] `tracker_observe(fresh)` caps `find_latest_session_row()` at `max_ts = s->position_ts`, missing buffered midnight-split and post-break rows after daemon restart or UI switch
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B, E — Correctness & Data Integrity
- **Audit-5 Delta:** REGRESSED / INCOMPLETE (`AUD-301` invariant broken by buffered `tracker_note_activity()` rows)
- **Location:** `src/tracker.c:560-592, 702-750, 995-1024`
- **Evidence:**
```c
// src/tracker.c:569-579
"SELECT start_time, end_time, active_seconds"
" FROM sessions"
" WHERE book_id=?1 AND start_time>=?2"
"   AND start_time<=?3"
" ORDER BY start_time DESC LIMIT 1"
// src/tracker.c:995-1009
int lat_rc = find_latest_session_row(t, s->bookid, s->opentime,
                                     s->position_ts, &lat_start,
                                     &lat_end, &lat_active);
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
```
- **What's wrong:** During buffered `eink-reader` reading (`tracker_note_activity()`), `explorer-3.db` is NOT written until book close, so `s->opentime` and `s->position_ts` stay frozen at the open timestamp (e.g., `23:50` = `85800`), while `beyondstats.db` receives newer rows created at `wall_now` or local midnight (`00:00` = `86400`, or post-break rows at `start_time > s->position_ts`). If `tracker_clear_active()` runs (on every BeyondStats UI launch or daemon restart), the next `tracker_observe(fresh)` queries `start_time <= s->position_ts (85800)`:
  1. It **misses** the Day-2 row (`start_time = 86400`) and any post-break buffered rows (`start_time > s->position_ts`).
  2. It finds Day-1 (`85800..86399`), sees `s->position_ts (85800) <= lat_end (86399) + 300`, and **re-adopts Day-1**!
  3. On the next buffered activity within 5 minutes of midnight (e.g. `00:03`), `wall_now - prev_end <= 300` does NOT break the session; `write_current()` sees `row_start (85800) < end_midnight (86400)` and **re-splits Day-1 across midnight**, computing `before = gained * day1_span / active_span` (`~77%` of new Day-2 reading). Either `day1_active` clamps at `day1_span` (permanently **dropping ~77% of new Day-2 reading seconds**) or Day-1 had spare span (falsely **moving Day-2 reading back into Yesterday**).
  4. The fallback `adopt_row(pos_midnight)` at `src/tracker.c:1012` never fires because `lat_rc == 1` and `s->position_ts == s->opentime`.
- **Impact:** Opening BeyondStats UI or restarting the daemon during a buffered late-night or post-break reading sitting silently loses or misattributes reading time across calendar days and fragments sessions.
- **Root cause / vibe-code pattern:** `AUD-301` (`63ad250`) bound `max_ts = s->position_ts` assuming `explorer-3.db`'s `position_ts` always advances with persisted rows; buffered `tracker_note_activity()` (`3a0ad40`) broke that assumption without updating `find_latest_session_row()`'s upper bound (which should use `max(s->position_ts, time(NULL))` or omit `<= s->position_ts` when no newer `opentime` exists).
- **Related findings:** `CORE-01`, `CORE-15`, `CORE-17`

---

### [ID: CORE-03] Lock-screen 15-minute throttle uses `CLOCK_MONOTONIC` (which freezes during PocketBook CPU suspend), suppressing periodic updates for hours or days
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B, F — Correctness & Hardware Clock Handling
- **Audit-5 Delta:** NEW (introduced in `67bbeca`)
- **Location:** `src/lockscreen.c:88-94, 1561-1564`
- **Evidence:**
```c
// src/lockscreen.c:88-94
static int64_t mono_seconds(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0)
        return (int64_t)ts.tv_sec;
    return (int64_t)time(NULL);
}
// src/lockscreen.c:1561-1564
int64_t now_mono = mono_seconds();
if (!force && has_last_sig && last_sync_mono > 0
    && (now_mono - last_sync_mono) < LOCKSCREEN_MIN_THROTTLE_SEC)
    return 0;
```
- **What's wrong:** As documented in `src/daemon.c:41-47`, PocketBook hardware suspends the CPU between page turns (~95% suspended while reading, 99.96% overnight), during which **`CLOCK_MONOTONIC` stops ticking**. `LOCKSCREEN_MIN_THROTTLE_SEC` is `900` (intended as 15 real minutes). Because 15 real minutes of reading accrues only ~30–75 seconds of `CLOCK_MONOTONIC`, 900 seconds of `CLOCK_MONOTONIC` takes **3–5+ hours of active reading** (and overnight sleep advances it by ~0 seconds!). Every `bs_lockscreen_sync(..., force=0, ...)` call from `daemon.c:977, 999, 1050, 1091` is suppressed for hours.
- **Impact:** A reader who leaves their current book open across reading sittings or overnight locks sees stale lock-screen progress, `Read today`, `Time read`, and `Time left` from hours (or yesterday) ago until they explicitly close or switch books.
- **Root cause / vibe-code pattern:** Copy-pasted `CLOCK_MONOTONIC` helper into `lockscreen.c` instead of using `CLOCK_BOOTTIME` (the exact bug previously fixed in `daemon.c` and guarded by `tools/check.sh:29`, which only greps `src/daemon.c`).
- **Related findings:** `CORE-08`, `CORE-10`

---

### [ID: CORE-04] Streak `year_seconds` and `month_seconds` include estimated `prior_seconds` while `lifetime_hours` excludes them, displaying monthly/yearly hours greater than lifetime hours
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, H — Correctness & Product Integrity
- **Audit-5 Delta:** NEW (introduced in `8a6a8ec`)
- **Location:** `src/stats_model.c:2638-2652` (rendered side-by-side in `qt/qml/StreakTab.qml:343, 351, 359`, `inkview/main.c:1276, 1280, 1285`; visible in `test/test_stats_model.c:442-444`)
- **Evidence:**
```c
// src/stats_model.c:2638-2651
overall_stats overall;
stats_overall(context->stats, &overall);
out->lifetime_hours = overall.total_hours;
int64_t month_seconds =
    (year == now_year) ? out->month_seconds : 0;
int alloc_rc = add_finished_book_hour_allocation(
    context, &finished, &overall, year, now_year,
    (year == now_year) ? now_month : 0,
    &out->year_seconds, &month_seconds, error);
```
```c
// test/test_stats_model.c:442-444
assert(year.year_seconds == 6600);                                   /* 1.83 h */
assert(year.books_finished == 2);
assert(year.lifetime_hours > 0.199 && year.lifetime_hours < 0.201);  /* 0.20 h! */
```
- **What's wrong:** `bs_load_year()` sets `out->lifetime_hours = overall.total_hours` (purely measured `sessions` seconds), then adds `add_finished_book_hour_allocation()` (`prior_seconds` extrapolated for pre-tracking pages of completed books) to `out->year_seconds` and `out->month_seconds`. Both Qt and InkView Streak tabs render `This Month`, `This Year`, and `Lifetime` hours in the same KPI block. Whenever any finished book has `prior_seconds > 0`, `yearHours` (and `monthHours`) can mathematically exceed `lifetimeHours` (in `test_stats_model.c:442-444`, `year_seconds` is 9× larger than `lifetime_hours`).
- **Impact:** Contradictory numbers on the Streak screen (e.g., `This year: 18.4h`, `Lifetime: 6.2h`), eroding user trust in reading statistics.
- **Root cause / vibe-code pattern:** `8a6a8ec` added `lifetime_hours = overall.total_hours` directly to `bs_year` without aligning it with `year_seconds`/`month_seconds` (either all three should be strictly measured, or `lifetime_hours` should also include finished-book `prior_seconds`).
- **Related findings:** `CORE-05`, `CORE-12`

---

### [ID: CORE-05] Per-row `active_seconds > 10` filter on Read Today creates cross-view contradictions and drops short/split segments of real sessions
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, E — Correctness & Query Consistency
- **Audit-5 Delta:** NEW (introduced in `27b67e2`)
- **Location:** `src/stats_db.c:100-103, 132-135, 140-143, 277-279, 324-326`, `src/stats_model.c:2517-2520, 2606-2633, 2701-2718, 2834-2844`
- **Evidence:**
```c
// src/stats_db.c:132-135 (and same per-row > 10 filter at 324-326)
o->today_secs = (int)q_double(db,
    "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
    " WHERE recovered = 0 AND active_seconds > 10"
    " AND date(end_time,'unixepoch','localtime') = date('now','localtime')");
```
- **What's wrong:** `stats_overall().today_secs` and `stats_book_activity().today_seconds` filter **raw individual rows** by `active_seconds > 10`, whereas:
  1. `total_hours` (`stats_db.c:100`), `stats_book_progress().secs` (`277`), `year_seconds`/`month_seconds` (`stats_model.c:2606, 2620`) include ALL positive rows (`>= 1 s`).
  2. `streak_days`, `bs_load_year()` heatmap, `bs_load_month()` Calendar, and `bs_load_daily_series()` filter per day `HAVING SUM(active_seconds) >= 60` (summing all rows including `<= 10 s`).
  3. Because the `> 10` filter is per raw row instead of per logical session (`<= 300 s` merge) or per day `HAVING SUM(active_seconds) > 10`, a post-midnight tail of `8 s` or brief split rows (`8 s + 8 s` separated by `< 300 s`, or 7 opens of `9 s` = `63 s`) can make Calendar, Streak, and Daily Chart show `1m` and a streak day while Overview `Read Today` and Lock Screen `Read today` show `0m`.
- **Impact:** Subtle day-total discrepancies between Overview/Lock Screen vs Calendar/Streak/Daily Chart whenever short or midnight-split rows exist today.
- **Root cause / vibe-code pattern:** `27b67e2` patched `active_seconds > 10` inline into only two SQL queries instead of using a shared logical-session / daily-sum threshold contract.
- **Related findings:** `CORE-04`, `CORE-10`

---

### [ID: CORE-06] `bs_ui_set_active(1)` vs `beyondstats_ui_active()` has a truncation-unlink race and unverified PID-reuse hazard
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B — Concurrency & Process Validation
- **Audit-5 Delta:** NEW (introduced in `27b67e2`)
- **Location:** `src/daemon.c:169-204`, `syslog/daemon.c:170-205`
- **Evidence:**
```c
// src/daemon.c:175-184
int fd = open(UI_ACTIVE_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);
if (fd < 0)
    return;
char buf[32];
int n = snprintf(buf, sizeof(buf), "%ld\n", (long)getpid());
if (n > 0 && (size_t)n < sizeof(buf)) {
    ssize_t wr = write(fd, buf, (size_t)n);
...
// src/daemon.c:189-203
FILE *f = fopen(UI_ACTIVE_FILE, "r");
if (!f)
    return 0;
long pid = 0;
int ok = (fscanf(f, "%ld", &pid) == 1);
fclose(f);
if (!ok || pid <= 0 || pid > 2147483647L) {
    unlink(UI_ACTIVE_FILE);
    return 0;
}
if (kill((pid_t)pid, 0) == 0 || errno == EPERM)
    return 1;
```
- **What's wrong:**
  1. `bs_ui_set_active(1)` truncates `UI_ACTIVE_FILE` in place (`O_TRUNC`) before calling `write()`. If the daemon runs `beyondstats_ui_active()` in the window between `open()` and `write()`, `fscanf()` reads EOF (`ok == 0`) and **immediately unlinks `UI_ACTIVE_FILE`**, silently disabling the UI-foreground guard for the entire UI session. Writing to a temp file and atomically calling `rename()` eliminates this race.
  2. Unlike `daemon_pid_matches()` (`src/daemon.c:124-155`), `beyondstats_ui_active()` trusts `kill(pid, 0)` without checking `/proc/<pid>/cmdline`. If the UI is OOM-killed/`SIGKILL`'d and its PID is reused by any long-lived daemon (or firmware process), `beyondstats_ui_active()` permanently returns `1` and disables all reading tracking until reboot.
- **Impact:** Either phantom reading sessions during UI use (truncation race) or permanently disabled tracking after an unclean UI crash + PID reuse.
- **Root cause / vibe-code pattern:** Quick non-atomic `/tmp` flag file added in `27b67e2` without reusing the atomic temp+rename and `/proc/<pid>/cmdline` validation patterns already established elsewhere in `src/daemon.c`.
- **Related findings:** `CORE-01`

---

### [ID: CORE-07] Uncommitted `susp_dt > 3 && awake_dt <= 12` CPU-activity bypass can falsely credit locked standby time on short firmware wakeups (and has signed overflow UB)
- **Severity:** MEDIUM
- **Confidence:** LIKELY (code path & UB confirmed; hardware false-credit frequency depends on firmware wakeup profile)
- **Category:** B — Correctness & Untested Edge Case
- **Audit-5 Delta:** NEW (uncommitted working-tree change in `src/daemon.c` & `syslog/daemon.c`)
- **Location:** `src/daemon.c:910-928, 1069-1078`, `syslog/daemon.c:1001-1015, 1252-1261`
- **Evidence:**
```c
// src/daemon.c:910-928
const int64_t awake_dt =
    (awake_now > last_cpu_awake) ? (awake_now - last_cpu_awake) : 1;
const int64_t boot_dt =
    (mono_now > last_cpu_boot) ? (mono_now - last_cpu_boot) : awake_dt;
const int64_t susp_dt =
    (boot_dt > awake_dt) ? (boot_dt - awake_dt) : 0;
if ((int64_t)cpu_delta * 3 >= awake_dt
    || (susp_dt > 3 && awake_dt <= 12)) {
    cpu_active = 1;
}
```
- **What's wrong:**
  1. When `!t.session_broken` (e.g., user just locked the device with `eink-reader` open and suspended for 60–240 s `< idle_secs`), ANY background RTC/Wi-Fi/battery wakeup that thaws the CPU (`susp_dt > 3`, `awake_dt <= 12`) and lets `eink-reader` tick a single `1` jiffy sets `cpu_active = 1`. Line `1045` then credits the entire suspended `gap` (up to 299 s) as active reading AND resets `last_activity_mono = mono_now`, deferring the 5-minute idle break.
  2. When `t.session_broken` is true, `wake_housekeeping` (`1069-1072`) only suppresses `1`-jiffy blips with `gap <= 2`; a locked overnight wakeup staying awake 3–12 s (e.g., battery/Wi-Fi probe) with `1` jiffy satisfies `susp_dt > 3 && awake_dt <= 12` and `wake_housekeeping == 0`, resuming a phantom session.
  3. `(int64_t)cpu_delta * 3` casts `uint64_t` to signed `int64_t` before multiplying (signed overflow UB if `cpu_delta > INT64_MAX / 3`; rewriting as `cpu_delta >= (uint64_t)(awake_dt + 2) / 3` is overflow-free).
  4. Because `test/test_daemon.c` cannot inject `CLOCK_BOOTTIME != CLOCK_MONOTONIC`, the `susp_dt > 3 && awake_dt <= 12` and `wake_housekeeping` branches have zero automated test coverage.
- **Impact:** Short firmware wakeups during locked standby can inflate reading time or create phantom sessions; arithmetic is non-UB-safe on extreme values.
- **Root cause / vibe-code pattern:** Heuristic added reactively from Run 9's awake-idle trace without modeling non-reading suspend/thaw wakeups or adding a clock seam to unit tests.
- **Related findings:** `CORE-17`

---

### [ID: CORE-08] `bs_lockscreen_sync(..., force=1, ...)` bypasses signature deduplication, causing duplicate 2.33 MB BMP renders on UI launch / book close
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** F — Performance & Flash Wear
- **Audit-5 Delta:** NEW (introduced in `67bbeca` + `27b67e2`)
- **Location:** `src/daemon.c:1119-1120`, `src/lockscreen.c:1625-1635`
- **Evidence:**
```c
// src/daemon.c:1119-1120 (runs when eink-reader closes OR BeyondStats UI opens!)
(void)bs_lockscreen_sync(stats_db_path(), t.explorer_path,
                         1, 1, NULL);
// src/lockscreen.c:1625-1628
const int sig_matches_mem = (has_last_sig && sig == last_card_sig);
const int sig_matches_cfg = (cfg.has_sig && sig == cfg.last_sig);
if (!force && (sig_matches_mem || sig_matches_cfg)
    && access(port_path, F_OK) == 0) {
```
Live PB619 confirmation in `syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl`:
```json
{"ts":"2027-01-02T13:19:30+0100","src":"qt","event":"lockscreen_updated","data":{"trigger":"ui_launch","render_ms":582,"portrait_bytes":2330678}}
{"ts":"2027-01-02T13:19:32+0100","src":"daemon","event":"lockscreen_updated","data":{"trigger":"book_close","render_ms":1365,"portrait_bytes":2330678}}
```
- **What's wrong:** `force = 1` conflates two distinct policies: (a) bypassing the 15-minute time throttle (`1562`), and (b) bypassing the persisted content signature check `sig == cfg.last_sig` (`1627`). When the user opens BeyondStats UI while a book is open, Qt runs `bs_lockscreen_sync(force=0)` and writes the 2.33 MB BMP; 1–2 seconds later, the daemon sees `beyondstats_ui_active() == 1`, runs the `book_close` path with `force=1`, and **immediately re-renders and re-writes the exact same 2.33 MB BMP** (1,365 ms CPU + 2.33 MB extra flash write + second `iv2sh` event).
- **Impact:** Unnecessary ~2 s CPU spike and ~4.66 MB flash write whenever BeyondStats UI is opened from a book (or on any book close where the rounded displayed stats haven't changed).
- **Root cause / vibe-code pattern:** Single boolean `force` flag reused for both "skip time throttle" and "force redraw even when signature is identical".
- **Related findings:** `CORE-01`, `CORE-03`, `CORE-10`

---

### [ID: CORE-09] Unlocked concurrent read-modify-write of `lockscreen.cfg` with a shared non-PID `.tmp` path
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, E — Concurrency & Persistence
- **Audit-5 Delta:** NEW (introduced in `lockscreen.c`)
- **Location:** `src/lockscreen.c:188-254, 1567-1574, 1664-1674`
- **Evidence:**
```c
// src/lockscreen.c:193, 228-254
int n = snprintf(tmp, sizeof(tmp), "%s.tmp", LOCKSCREEN_CFG_PATH);
...
int bs_lockscreen_set_enabled(int enabled)
{
    lockscreen_cfg cfg;
    read_cfg(&cfg);
    cfg.enabled = enabled ? 1 : 0;
    ...
    return write_cfg(&cfg); /* NO acquire_lockscreen_lock()! */
}

void bs_lockscreen_save_screen_size(int width, int height)
{
    ...
    read_cfg(&cfg);
    ...
    (void)write_cfg(&cfg); /* NO acquire_lockscreen_lock()! */
}
```
- **What's wrong:** `bs_lockscreen_sync()` (`1567`) and `bs_lockscreen_unload()` (`1690`) serialize access via `acquire_lockscreen_lock()`, but `bs_lockscreen_set_enabled()` and `bs_lockscreen_save_screen_size()` (called from UI processes) read and overwrite `lockscreen.cfg` **without acquiring the lock**. Worse, `write_cfg()` uses a single shared temp filename (`lockscreen.cfg.tmp`, no PID suffix). If UI calls `bs_lockscreen_save_screen_size()` or `bs_lockscreen_set_enabled()` while the daemon is mid-`bs_lockscreen_sync()`:
  1. Both processes open/truncate `lockscreen.cfg.tmp` concurrently -> corrupted/partial config or `rename()` `ENOENT`.
  2. Lost update: daemon finishes rendering and writes its stale `cfg` (with old `enabled` or `screen_w`/`screen_h`), clobbering the UI's write.
- **Impact:** Config write failures, lost user toggle state, or corrupted `lockscreen.cfg` on concurrent UI launch + daemon sync.
- **Root cause / vibe-code pattern:** `acquire_lockscreen_lock()` was added later in `67bbeca` to `bs_lockscreen_sync()` and `bs_lockscreen_unload()`, missing the two other `write_cfg()` callers and leaving the non-PID `.tmp` path in place.
- **Related findings:** `CORE-08`, `CORE-17`

---

### [ID: CORE-10] `lockscreen.c` signature hash disagrees with `format_duration_hm()` for `1..59 s`, leaves stale BMP when last book is finished, and lacks `INT64_MAX` saturation
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, H — Correctness & UX Integrity
- **Audit-5 Delta:** NEW
- **Location:** `src/lockscreen.c:1099-1119, 1528-1536, 1600-1608`
- **Evidence:**
```c
// src/lockscreen.c:1101-1109 (display formatting)
if (secs <= 0) { snprintf(out, out_sz, "0m"); return; }
if (secs < 60) { snprintf(out, out_sz, "< 1m"); return; }
int64_t total_min = (secs + 30) / 60;

// src/lockscreen.c:1528-1530 (signature hashing)
int64_t today_min = card->today_seconds > 0 ? (card->today_seconds + 30) / 60 : 0;
int64_t read_min = card->total_seconds > 0 ? (card->total_seconds + 30) / 60 : 0;
int64_t left_min = card->left_seconds > 0 ? (card->left_seconds + 30) / 60 : -1;

// src/lockscreen.c:1600-1608
if (list.count == 0) {
    bs_reading_list_free(&list);
    release_lockscreen_lock(lock_fd);
    return 0;
}
...
int64_t total_secs = (top->book_seconds > 0 ? top->book_seconds : 0)
                   + (top->prior_seconds > 0 ? top->prior_seconds : 0);
```
- **What's wrong:**
  1. `format_duration_hm()` renders `0` as `"0m"`, `1..59` as `"< 1m"`, and `60..89` as `"1m"`. `compute_card_signature()` hashes `(secs + 30) / 60`, mapping BOTH `0` and `1..29` to `0`, and mapping BOTH `30..59` and `60..89` to `1`! Transitions `"0m" → "< 1m"` (`0 → 20 s`) and `"< 1m" → "1m"` (`45 → 75 s`) produce identical signatures and skip updating the BMP.
  2. When the user marks their last active book completed (`bs_load_reading_books()` returns `list.count == 0`), `bs_lockscreen_sync()` returns `0` without clearing/restoring the existing managed BMP, leaving the already-finished book frozen on the lock screen indefinitely.
  3. `top->book_seconds + top->prior_seconds` has no overflow guard even though `estimate_prior_seconds()` (`src/stats_model.c:2127`) can return `INT64_MAX`, risking signed integer overflow UB.
- **Impact:** Stale `"0m"` / `"< 1m"` values on lock screen; completed book stuck on lock screen when no other book is open; theoretical UB on extreme `prior_seconds`.
- **Root cause / vibe-code pattern:** Signature quantization duplicated `format_duration_hm()`'s rounding formula without its `secs < 60` branch; `list.count == 0` early-return omitted managed-BMP cleanup.
- **Related findings:** `CORE-03`, `CORE-08`, `CORE-17`

---

### [ID: CORE-11] `stbi_load_from_memory()` in `lockscreen.c` lacks pre-decode pixel dimension cap (decompression-bomb OOM risk)
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** C, F — Security & Memory Safety
- **Audit-5 Delta:** NEW
- **Location:** `src/lockscreen.c:644-661`
- **Evidence:**
```c
// src/lockscreen.c:646-653
unsigned char *raw =
    read_bounded_file(cover_path, MAX_COVER_FILE_BYTES, &fsize);
if (raw) {
    int iw = 0, ih = 0, comp = 0;
    unsigned char *img =
        stbi_load_from_memory(raw, (int)fsize, &iw, &ih, &comp, 1);
```
- **What's wrong:** `read_bounded_file()` bounds the *compressed* cover file size to 16 MiB, and `stb_image`'s default `STBI_MAX_DIMENSIONS` is `1 << 24`. A small compressed PNG (e.g., 50 KB on disk, 16,000 × 16,000 pixels) passes `read_bounded_file()` and causes `stbi_load_from_memory()` to allocate hundreds of megabytes of RAM on a 256–512 MB RAM PocketBook (no swap), OOM-killing the daemon or UI. Checking `stbi_info_from_memory()` first and rejecting `iw <= 0 || ih <= 0 || iw > 4096 || ih > 4096` (or `iw * ih > 16M` pixels) closes the vector with negligible cost.
- **Impact:** Crafted or oversized high-resolution cover images can crash/OOM-kill the daemon or UI on PocketBook hardware.
- **Root cause / vibe-code pattern:** Bounded file-read size without bounding decoded pixel dimensions before calling `stbi_load_from_memory()`.
- **Related findings:** `CORE-16`, `CORE-17`

---

### [ID: CORE-12] Uncommitted `< 3` tracked-page pace fallback omits completed books, and `left_seconds` lacks `isfinite()` / `INT64_MAX` guards
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B — Correctness & Numerical Safety
- **Audit-5 Delta:** NEW (uncommitted working-tree change in `src/stats_model.c`)
- **Location:** `src/stats_model.c:2170-2179, 2431-2439`
- **Evidence:**
```c
// src/stats_model.c:2170-2179
double estimate_ppm = pages_per_minute;
if (!completed && tracked_pages < 3 && fallback_pages_per_min > 0.0)
    estimate_ppm = fallback_pages_per_min;
out->prior_seconds = estimate_prior_seconds(completed, cpage, npage,
                                            tracked_pages,
                                            estimate_ppm);
if (estimate_ppm > 0 && npage > cpage && !completed)
    out->left_seconds =
        (int64_t)((npage - cpage) / estimate_ppm * 60.0);
```
- **What's wrong:**
  1. `left_seconds` casts `(double)` directly to `int64_t` without the `isfinite(seconds)` and `seconds >= (double)INT64_MAX` checks that `estimate_prior_seconds()` (`2124-2128`) carefully performs. On a tiny `estimate_ppm` (e.g., 1 page tracked over huge `book_seconds` when `fallback_pages_per_min == 0`), `(int64_t)` conversion invokes undefined behavior if the result overflows `INT64_MAX`.
  2. The `tracked_pages < 3` fallback is restricted to `!completed`. If a reader finishes a book that had only 1–2 tracked pages (e.g., started before installing BeyondStats, or 1 slow final page of 60 min), both `enrich_book()` (`2171`) and `add_finished_book_hour_allocation()` (`2433-2438`) extrapolate `prior_seconds` using that 1-page rate — inflating Completed book hours and Streak `year_seconds`/`month_seconds` by hundreds of hours.
- **Impact:** Wildly inflated `prior_seconds` on completed books with 1–2 slow tracked pages; theoretical float-to-int UB on `left_seconds`.
- **Root cause / vibe-code pattern:** Narrowly patched the Run 9 in-progress `left_seconds` symptom without harmonizing `completed == 1` in `enrich_book()` / `add_finished_book_hour_allocation()` or reusing `estimate_prior_seconds()`'s overflow guard.
- **Related findings:** `CORE-04`

---

### [ID: CORE-13] `resolve_cover()` runs O(N × M) full-library scans on coverless books; `bs_load_completed_books()` has N+1 queries; `bs_lockscreen_sync()` enriches all reading books just to take `books[0]`
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** F — Performance & I/O Efficiency
- **Audit-5 Delta:** NEW (partially introduced by `a516ed0` normalized-title fallback & `lockscreen.c`)
- **Location:** `src/stats_model.c:1663-1726, 1967-1972, 2241, 2276-2292, 2747`, `src/lockscreen.c:1591-1606`
- **Evidence:**
```c
// src/stats_model.c:1667-1677 (inside resolve_cover(), called inside loops!)
const char *nsql =
    "SELECT b.id, IFNULL(b.title,''),"
    " IFNULL(fo.name,'')||'/'||f.filename,"
    " lower(hex(f.fast_hash)),"
    " f.storageid||lower(hex(f.fast_hash))"
    " FROM books_impl b JOIN files f ON f.book_id=b.id"
    " LEFT JOIN folders fo ON fo.id=f.folder_id"
    " ORDER BY f.modification_time DESC,f.storageid ASC";
```
```c
// src/lockscreen.c:1591-1606
bs_reading_list list;
memset(&list, 0, sizeof(list));
int load_rc = bs_load_reading_books(ctx, &list, &err);
...
const bs_current_book *top = &list.books[0];
```
- **What's wrong:**
  1. For every book without an extractable/cached cover (PDFs, TXTs, deleted books), `resolve_cover()` falls through to a **full-table JOIN + ORDER BY scan of the entire `explorer-3.db` library** (`books_impl JOIN files LEFT JOIN folders`), calling `normalize_title()` on every row. Because `resolve_cover()` runs inside loops in `finished_books()` (`1970`), `bs_load_reading_books()` (`2241`), and `bs_load_month()` (`2747`), a 1,000-book library with 50 coverless completed books scans 50,000 rows per Completed-tab open.
  2. `bs_load_completed_books()` (`2276-2292`) calls `enrich_finished_book()` per book, issuing 4 separate SQLite queries (`stats_book_progress`, `stats_book_activity` ×2, `stats_book_span_dates`) per completed book (N+1; 800 queries for 200 finished books).
  3. Every daemon/UI `bs_lockscreen_sync()` calls `bs_load_reading_books()` (enriching and resolving covers for *every* unfinished book in `explorer-3.db`) only to use `list.books[0]` and discard the rest!
- **Impact:** Sluggish UI tab loads and unnecessarily long daemon wakeups / CPU spikes during lock-screen sync on large PocketBook libraries (ARM single/dual-core e-ink SoC).
- **Root cause / vibe-code pattern:** Reusing full-list loaders (`bs_load_reading_books`) and adding an unindexed linear-scan fallback inside a per-item helper (`resolve_cover`) without pre-indexing or `LIMIT 1`.
- **Related findings:** `CORE-08`

---

### [ID: CORE-14] `syslog/telemetry.c` has a 1-byte OOB read edge case, mid-JSON truncation at 4 KiB, unlocked rotation, stale README, and an unrun unit test
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** B, G — Diagnostic Tooling Correctness & Maintenance
- **Audit-5 Delta:** NEW
- **Location:** `syslog/telemetry.c:255-263, 309-315, 372-393`, `syslog/README.md:5`, `syslog/test_telemetry.c`, `Makefile:65-163`
- **Evidence:**
```c
// syslog/telemetry.c:255-263
char *rparen = strrchr(buf, ')');
if (rparen) {
    unsigned long utime = 0, stime = 0;
    if (sscanf(rparen + 2, ...)) // OOB if rparen[1] == '\0'!
```
```c
// syslog/telemetry.c:388-393
if (n > 0) {
    size_t len = (size_t)n < sizeof(line) ? (size_t)n : sizeof(line) - 1;
    if (line[len - 1] != '\n')
        line[len - 1] = '\n'; // Truncates mid-JSON -> invalid JSONL!
    append_line(line, len);
}
```
- **What's wrong:**
  1. If `')'` is the final byte of `/proc/self/stat`'s buffer (`rparen[1] == '\0'`), `rparen + 2` reads past the NUL terminator (unlike `src/daemon.c:348`, which safely uses `sscanf(rparen + 1, " %*c ...")`).
  2. If a formatted record exceeds `4096` bytes, `bs_telemetry_log()` truncates mid-JSON and appends `\n`, emitting malformed JSONL.
  3. `append_line()` checks `stat() >= 2 MiB` and calls `rename()` without a lock while both `daemon` and UI processes log concurrently; simultaneous rotation can overwrite `syslog.jsonl.old`.
  4. `syslog/test_telemetry.c` is not built or executed by `Makefile`'s `test` / `check` targets.
  5. `syslog/README.md:5` still cites `BeyondStats-f116-syslog.zip` instead of `BeyondStats-f199-syslog.zip`.
- **Impact:** Diagnostic-build-only (strictly isolated from main non-telemetry binaries); minor log corruption or stale docs risk.
- **Root cause / vibe-code pattern:** Standalone diagnostic module added outside `Makefile`'s `check` gate and not updated alongside `syslog/device_logs/README.md`.
- **Related findings:** `CORE-19`

---

### [ID: CORE-15] `tracker_flush()` ignores `write_current()` failure (`void`), allowing `tracker_break_session()` to silently drop pending buffered reading on `SQLITE_BUSY`
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** B, E — Error Handling & Persistence
- **Audit-5 Delta:** NEW
- **Location:** `src/tracker.c:776-791, 895-908`
- **Evidence:**
```c
// src/tracker.c:789-791
write_current(t, present, logical_end, prev_pages,
              t->cur_pages_last, t->cur_row_moved);
// src/tracker.c:902-907
tracker_flush(t, present, end_ts);
if (end_ts > t->cur_pos_ts)
    t->cur_pos_ts = end_ts;
t->session_broken = 1;
t->cur_last_present = present;
```
- **What's wrong:** `tracker_flush()` returns `void` and discards `write_current()`'s `-1` failure code. `tracker_break_session()` then unconditionally sets `t->session_broken = 1` and advances `t->cur_last_present = present`. If SQLite returns `SQLITE_BUSY` (exceeding the 5 s timeout), up to 59 s of buffered activity since the last 60 s checkpoint is silently dropped.
- **Impact:** Low-probability silent loss of up to 59 s of buffered reading time under rare DB lock contention.
- **Root cause / vibe-code pattern:** `AUD-301` added rollback inside `write_current()` and checked its return in `tracker_observe()` / `tracker_note_activity()`, but left `tracker_flush()` as `void`.
- **Related findings:** `CORE-02`

---

### [ID: CORE-16] Cover-parser hardening & hygiene gaps: ZIP64 ratio overflow, FB2 WebP caching, dead `ext_out`, and duplicated CBZ junk filter
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** B, C, D — Parser Robustness & Maintainability
- **Audit-5 Delta:** NEW
- **Location:** `src/stats_model.c:593-595, 875-902, 938-956, 985-987, 1399-1413, 1448-1450, 1478-1485`
- **Evidence:**
```c
// src/stats_model.c:593-595 (also 985-987, 1448-1450)
|| (stat.m_comp_size > 0
    && stat.m_uncomp_size
           > (mz_uint64)stat.m_comp_size * 200 + 65536)
```
```c
// src/stats_model.c:1478-1485
if (fb2_find_cover_in_xml(xml, xml_size, &image, &image_size, ext)) {
    const char *real_ext = detect_image_ext(image, image_size);
    if (real_ext) { /* no allow_webp check; ext is unused */
```
- **What's wrong:**
  1. `(mz_uint64)stat.m_comp_size * 200 + 65536` wraps modulo $2^{64}$ on crafted ZIP64 headers with `m_comp_size > UINT64_MAX / 200` (check `stat.m_uncomp_size > 65536 && (stat.m_uncomp_size - 65536) / 200 > stat.m_comp_size` instead).
  2. `extract_fb2_cover()` does not respect `allow_webp` (unlike EPUB/CBZ), so an FB2 with an embedded WebP cover caches a `.webp` file that `stb_image` (in `lockscreen.c` and InkView) cannot decode.
  3. `fb2_find_cover_in_xml()` computes `ext_out` (`1399-1413`), which is completely ignored by `extract_fb2_cover()`.
  4. `cbz_safe_entry_name()` (`875-902`) and `is_cbz_junk_entry()` (`938-956`) duplicate `__MACOSX` and `._` checks back-to-back.
- **Impact:** Minor parser hygiene; crafted ZIP64 ratio edge case; rare WebP FB2 covers fail to render in lock screen / InkView.
- **Root cause / vibe-code pattern:** Incremental cover-extraction patches across multiple sessions (`f127`, `f162`, `f177`) without consolidating shared helpers.
- **Related findings:** `CORE-11`

---

### [ID: CORE-17] Test suite coverage blind spots and wall-clock `usleep()` fragility
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** A, G — Test Coverage & Reliability
- **Audit-5 Delta:** NEW
- **Location:** `test/test_daemon.c:459-773`, `test/test_tracker.c:920-1021`, `test/test_lockscreen.c:273-365`, `src/lockscreen.c:1729-1756`
- **Evidence:**
  - `test/test_daemon.c:654-656`: calls `bs_ui_set_active(0)` then immediately removes `MOCK_READER_PID` and exits — never testing resume after UI exit (missed `CORE-01`).
  - `test/test_daemon.c`: has no clock-injection seam for `CLOCK_BOOTTIME` vs `CLOCK_MONOTONIC`, leaving `susp_dt > 3 && awake_dt <= 12` (`CORE-07`) and `wake_housekeeping` (`src/daemon.c:1069-1072`) completely untested; relies on ~35 s of real `usleep()` sleeps and tight bounds (`active_after_break >= 3 && active_after_break <= 6`, `active_idle >= 1 && active_idle <= 4`) that can flake under CPU contention or ASan.
  - `test/test_tracker.c`: never tests `tracker_clear_active()` / restart during a buffered `eink-reader` session that crossed midnight or had a post-break buffered row while `s->position_ts == s->opentime` (missed `CORE-02`).
  - `test/test_lockscreen.c`: never tests `list.count == 0` cleanup, `1..59 s` signature transitions (`CORE-10`), concurrent `bs_lockscreen_set_enabled()` / `bs_lockscreen_save_screen_size()` vs `bs_lockscreen_sync()` (`CORE-09`), or huge-dimension PNG cover inputs (`CORE-11`).
  - `src/lockscreen.c:1729, 1754`: `bs_fuzz_lockscreen_render()` writes to fixed `/tmp/bs_fuzz_lock.bmp` and `/tmp/bs_fuzz_lock_cov.bin` (non-PID-qualified).
- **Impact:** High-severity regressions (`CORE-01`, `CORE-02`, `CORE-03`) shipped past `make check`; `test_daemon` is slow and vulnerable to scheduler jitter.
- **Root cause / vibe-code pattern:** Tests added strictly for the immediately observed failure case rather than round-trip transitions and injected-clock state machines.
- **Related findings:** `CORE-01`, `CORE-02`, `CORE-07`, `CORE-09`, `CORE-10`, `CORE-11`, `CORE-14`

---

### [ID: CORE-18] Minor consistency & hygiene defects across `daemon.c`, `stats_db.c`, `lockscreen.h`, and `app_icons.c`
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** B, D — Code Consistency & Minor Hygiene
- **Audit-5 Delta:** NEW
- **Location:** `src/daemon.c:1103, 1126-1129, 1175`, `syslog/daemon.c:1280, 1304-1307, 1353`, `src/stats_db.c:104, 132`, `src/lockscreen.h:54`, `src/app_icons.c:124`
- **Evidence:**
  - `src/daemon.c:1103, 1175` (and `syslog/daemon.c`): exit/close credit checks `gap <= idle_secs`, whereas session-break checks `gap >= idle_secs` (`963, 1033`) — 1-second boundary inconsistency at `gap == idle_secs`.
  - `src/daemon.c:1126-1129` (and `syslog/daemon.c`): `!active` reset clears `has_reader_cpu` and `last_reader_cpu` but omits `last_cpu_awake = 0; last_cpu_boot = 0;` (benign because `has_reader_cpu == 0` re-initializes them on next active tick, but inconsistent with lines `885-888`).
  - `src/stats_db.c:104, 132`: `total_pages_turned` (`int64_t`) and `today_secs` (`int`) round-trip SQLite integer sums through `q_double()` and cast without range clamping.
  - `src/lockscreen.h:54`: doc comment still says `(portrait + landscape)` even though `67bbeca` switched to portrait-only and actively deletes the landscape BMP.
  - `src/app_icons.c:124`: `write_atomic()` uses `O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC` without `O_EXCL | O_NOFOLLOW` (unlike `src/autostart.c:212`).
- **Impact:** Negligible runtime impact; minor maintainability and static-hygiene debt.
- **Root cause / vibe-code pattern:** Incremental edits across multiple AI sessions leaving small boundary/comment inconsistencies.
- **Related findings:** None

---

### [ID: CORE-19] `syslog/` build isolation & device-log hygiene verified clean
- **Severity:** INFO
- **Confidence:** CONFIRMED
- **Category:** C, G — Security Isolation & Privacy
- **Audit-5 Delta:** NEW (post-f90 subsystem verified)
- **Location:** `syslog/*`, `syslog/device_logs/*`
- **Evidence:**
  - `grep -rn "BEYONDSTATS_SYSLOG\|telemetry\.h" src/ qt/ inkview/ Makefile CMakeLists.txt packaging/ tools/` returned **0 matches** — telemetry is strictly isolated to `syslog/CMakeLists.txt`.
  - Non-telemetry behavioral parity between `src/daemon.c` and `syslog/daemon.c` verified via stripped diff: core tracking state machine is identical (only logging wrappers and `is_quiet_timeout` check at `syslog/daemon.c:1417` differ).
  - Privacy/redaction scan of `src/`, `syslog/`, `test/` found **0** credentials, tokens, Wi-Fi keys, personal usernames, or local desktop paths. Archived PB619 logs in `syslog/device_logs/` intentionally contain book titles and `/tmp` directory entries for diagnostic reproduction.
- **What's wrong:** Nothing broken; observation logged for completeness.
- **Impact:** Zero telemetry leaks into shipped `to_install/live/` builds.
- **Root cause / vibe-code pattern:** Clean directory-level separation maintained since `f103-syslog`.
- **Related findings:** `CORE-14`
