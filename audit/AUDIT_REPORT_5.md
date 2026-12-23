# BeyondStats — Lead Code Audit 5

**Date:** 2026-12-23  
**Audited Commit:** `eccbfe9c3381254ed2ae9419e40a9e1ee329683c` (`main`, 80 total commits)  
**Prior Audit Report:** `audit/AUDIT_REPORT_4.md` (`65078f3`, commit 68, 2026-12-23)  
**Mode:** Strictly read-only on codebase; only `audit/` files created/updated. All 9 regression tripwires, shell syntax checks, and InkView `-Wall -Wextra -Werror` syntax checks were executed directly against `HEAD` (`eccbfe9`); all 10 ASan/UBSan `-Werror` host suites and ARM Qt/InkView CMake cross-compilation were verified at the identical commit `eccbfe9` with zero warnings or errors.

---

## Executive Summary

**Nearly shippable — fix 2 targeted HIGH bugs (`AUD-301`, `AUD-302`) and rebuild `to_install/live/` before releasing.** Audit 4's critical OTA blocker and all four high-severity defects are completely resolved: Wi-Fi OTA installation has been replaced by a clean check-only GitHub version notifier, BetterStats migration and legacy cleanup are hardened, Qt tabs are lazy-loaded, Streak/Completed N+1 queries are eliminated, sessions follow the unified `>= 60 s` / 5-minute break model, and Completed book details now display author and calendar `days_spent`. The two remaining pre-build risks are: (1) a daemon-restart edge case in `src/tracker.c` after a sleep break that can overwrite an earlier session's `end_time` across a later session (`AUD-301`), and (2) Qt's update-check worker thread calling InkView's `NetDisconnect()`/`NetConnectSilent()` off the main thread and risking an unjoined exit after 5 s (`AUD-302`). Resolve WP-01 and WP-02 in `RESOLUTION_PLAN_5.md`, then cut the fresh live bundle.

---

## Delta Since Last Audit (`AUDIT_REPORT_4.md` @ `65078f3` → `eccbfe9`)

### Resolved (17 of 20 Audit 4 Findings)
- **`AUD-201` (CRITICAL — broken OTA for `fX`/`beyondstats-fXX`):** **RESOLVED** (`2f83425`) — Wi-Fi OTA install removed per owner D1/D4; check-only GitHub release parser supports `f<N>`, `beyondstats-f<N>`, `vM.m.p-fork.<N>`, and `vM.m.p` with numeric comparison and runtime `VERSION` test.
- **`AUD-202` (HIGH — `app_icons.c` `clean_sql` crash/corruption):** **RESOLVED** (`8330f5c`) — `ENOENT` guard, `json_type`/array length guards, integer group ordering, and edge-case tests in `test/test_icons.c`.
- **`AUD-203` (HIGH — launcher orphaned `-wal`/`-shm` sidecar recovery):** **RESOLVED** (`8330f5c`) — `-wal`/`-shm` moves strictly coupled to `betterstats.db` move; added `covers/` recovery and `test/test_launcher.sh` regressions.
- **`AUD-204` (HIGH — Qt eager 4-tab startup):** **RESOLVED** (`355ab28`) — all four tabs guard `Component.onCompleted: if (visible) refresh()`.
- **`AUD-116` (HIGH — Streak/Completed N+1 & `explorer-3.db` reopen storm):** **RESOLVED** (`355ab28`) — single grouped SQLite query + binary search + metadata carried directly in `finished_books()`, validated with a 200-finished-book scale test (`dc4c387`).
- **`AUD-205` (MEDIUM — InkView Overview 12 dp hit-test drift):** **RESOLVED** (`dc4c387`) — shared `overview_book_top()`.
- **`AUD-206` (MEDIUM — InkView Completed reload pagination/index shift):** **RESOLVED** (`dc4c387`) — `completed_page` preserved across live reloads; open `DIALOG_COMPLETED` re-resolved by `dialog_book_id`.
- **`AUD-207` (MEDIUM — metric inconsistencies & `INT64_MAX` UB):** **RESOLVED** (`dc4c387`) — `>= 60 s` unified for `session_count` and `avg_session_min`, `recovered = 0` on `today_secs`, saturating sums in Qt/InkView. *(Minor residual future-date/`recovered` asymmetry tracked as new `AUD-304`.)*
- **`AUD-209` (MEDIUM — InkView 1-byte UTF-8 cover initial):** **RESOLVED** (`dc4c387`) — full 1–4 byte UTF-8 codepoint decode.
- **`AUD-112` (MEDIUM — orphaned `betterstats-handler.app`):** **RESOLVED** (`8330f5c`) — conditional removal from `extensions.cfg` and disk when `BetterStats.app` is absent (`ENOENT`) and marker matches.
- **`AUD-104` & `AUD-105` (MEDIUM — OTA restart race / no-op signature hook):** **OBSOLETED / RESOLVED** (`2f83425`) — Wi-Fi ZIP installation and restart removed per owner D1/D4.
- **`AUD-210` (LOW — `Makefile` `BUILD=/tmp`, unused `BEYONDSTATS_VERSION`):** **RESOLVED** (`2f83425`, `77be5e6`) — `RUN_BUILD`, `ASAN_BUILD`, `VENDOR_BUILD`, `BEYONDSTATS_VERSION` removed.
- **`AUD-211` (LOW — brand leaks & stale docs):** **RESOLVED** (`77be5e6`, `f2b490f`, `e400ec5`, `678ac04`) — guarded by `tools/check.sh`.
- **`AUD-212` (LOW — Overview polish, duplicate `bs_icons_install`, WAL close):** **RESOLVED** (`dc4c387`).
- **`AUD-107` (LOW — `RESOLUTION_PLAN_v2.md` unmarked):** **RESOLVED** (`77be5e6`).

### Partially Resolved → Refined as New Finding
- **`AUD-208` → `AUD-302` (HIGH):** Manual `bs_update_connect_prompt()` moved to main thread and `updateWorker_` tracked (`2f83425`), **but** `~StatsBridge()` still waits only 5 s against a 40 s blocking check, and `src/updater.c` still invokes `NetDisconnect()`/`NetConnectSilent()` off the main thread on retry/automatic checks.

### Still Open (Carried Forward, Narrowed)
- **`AUD-106` (LOW, downgraded from MEDIUM):** Local `make check` gate added (`77be5e6`) and `file_handler_config.c` added to `fuzz_smoke.c`, but no EPUB/CBZ/FB2/gzip cover-extractor fuzz harness or QML static lint exists, and `shellcheck` is not installed on host.
- **`AUD-108` → `AUD-307` (LOW, narrowed):** Dead `bs_log`, `bs_time`, `bs_check`, `sha256` removed and `tracker_open_readonly` / `bs_valid_cache_key` / `bs_parse_date_strict` wired (`77be5e6`); remaining dead/unused items: `packaging/activate-release`, empty release-notes UI plumbing, `bs_load_year_books()`, `bs_valid_relative_filename()`.
- **`AUD-111` (INFO):** ~24 MiB of prebuilt bundles/archives tracked under `to_install/`.

### Newly Discovered in Audit 5
- **`AUD-301` (HIGH):** Daemon restart after a sleep-break session can overwrite Row 1's `end_time` across Row 2, corrupting and merging distinct sessions; `tracker_observe()` mutates in-memory state before `write_current()` commits.
- **`AUD-302` (HIGH):** Qt `~StatsBridge()` 5 s wait vs 40 s blocking `bs_update_check()`, plus off-main-thread `NetDisconnect()`/`NetConnectSilent()` calls in `src/updater.c`.
- **`AUD-303` (MEDIUM):** `to_install/live/` (`BeyondStats_f75` at `7fe6641`) lags `HEAD` (`eccbfe9`) by 4 commits, and `Makefile` hyphen ZIP name disagrees with underscore convention in `to_install/live/`.
- **`AUD-304` (MEDIUM):** Future-date and `recovered = 1` filters remain inconsistent between Streak hours, Streak heatmap/streaks, Calendar, and Overview.
- **`AUD-305` (MEDIUM):** Completed book detail dialog duplicates the title in both UIs and sits tight against the bottom border on compact InkView screens.
- **`AUD-306` (MEDIUM):** `daemon.c` upgraded-daemon handoff has a PID-unlink race before `tracker_close()` and lacks unit tests in `test/test_daemon.c`.
- **`AUD-307` (LOW):** Residual dead/test-only code after OTA removal (`packaging/activate-release`, permanently empty release-notes dialog UI, `bs_load_year_books()`, `bs_valid_relative_filename()`).

---

## Health Scorecard

| Area | Score | Justification |
|---|---:|---|
| **Build & Reproducibility** | **8/10** | Pinned SDK/Docker/`bwrap` ARM builds, zero-warning clang/gcc cross-builds, and fast cached `make check` gate; only `Makefile` hyphen vs underscore ZIP naming (`AUD-303`) and stale `to_install/live/` remain. |
| **Security** | **9/10** | Zero secrets, zero Wi-Fi package execution surface (check-only JSON tag read `<= 1 MiB`), strict path/ZIP/SQLite-JSON1 hardening, `O_EXCL`/`O_NOFOLLOW` writes; only off-main-thread Wi-Fi reconnect (`AUD-302`) is a minor stability/network concern. |
| **Correctness** | **7/10** | Core tracking, `>= 60 s` sessions, `days_spent`, migration, and UI fixes are solid; two real concurrency/state edge cases (`AUD-301` daemon restart after sleep break, `AUD-302` Qt worker exit/reconnect) need fixing before release. |
| **Architecture & Maintainability** | **7/10** | Dead `bs_log`/`bs_time`/`bs_check`/`sha256` removed and validators/read-only DB wired; `stats_model.c` (2,369 L) and `inkview/main.c` (2,722 L) remain large single-file modules with minor dead release-notes/activator leftovers (`AUD-307`). |
| **Data & Persistence** | **8/10** | TRUNCATE journal, 5 s busy timeout, read-only UI DB open, coupled legacy DB+WAL+SHM migration, and premigrate backups; `AUD-301` restart row-adoption bug and `AUD-304` future/`recovered` filter inconsistency are bounded and easy to close. |
| **Performance** | **9/10** | Lazy-loaded Qt tabs, single-query Streak/Completed allocation (200-book scale tested), read-only DB access in UI, and LRU cover cache. |
| **DevEx & Operations** | **8/10** | Local `make check` covers tripwires, `sh -n`, normal + ASan/UBSan `-Werror` suites, and 60k-mutation fuzz smoke; docs & README are current; cover-extractor fuzzing and `daemon` upgrade-handoff tests are the remaining gaps (`AUD-106`, `AUD-306`). |

---

## Top 5 Systemic Root Causes

1. **Multi-row session adoption invariants after introducing `tracker_break_session()` (`AUD-301`):** Adding post-break session rows broke the old single-row-per-`opentime` assumption in `tracker_observe(fresh)` when a daemon restarts after an idle gap.
2. **Blocking synchronous InkView network calls wrapped in a non-cancellable Qt thread (`AUD-302`):** Firmware `QuickDownloadExt3` has no cancel hook, while `download_to()` performs retry + `NetDisconnect()`/`NetConnectSilent()` inside a worker thread that `~StatsBridge()` can only wait 5 s for.
3. **Partial filter propagation across independent SQL queries (`AUD-304`):** `bs_load_year()`, `stats_overall()`, and `bs_load_month()` each define their own `sessions` filters instead of sharing a single `recovered` / `<= today` contract.
4. **Leftover scaffolding after product scope simplification (`AUD-307`, `AUD-303`):** Removing Wi-Fi OTA installation left `packaging/activate-release` in `Makefile` and permanently empty release-notes dialogs in both UIs; hand-packaged `BeyondStats_f75.zip` kept an underscore while `Makefile` kept a hyphen.
5. **Untested concurrency/process-handoff paths (`AUD-306`, `AUD-106`):** `daemon.c`'s new `/proc/<pid>/exe` upgrade handoff and `gap > 300` break trigger, plus cover extractors, lack dedicated automated tests.

---

## Findings Summary Table

| Severity | Count | Categories Covered | Finding IDs |
|---|---:|---|---|
| **CRITICAL** | 0 | — | — |
| **HIGH** | 2 | B, E, F | `AUD-301`, `AUD-302` |
| **MEDIUM** | 4 | B, E, G, H | `AUD-303`, `AUD-304`, `AUD-305`, `AUD-306` |
| **LOW** | 2 | D, G | `AUD-307`, `AUD-106` |
| **INFO** | 1 | G | `AUD-111` |
| **Total** | **9** | **B, D, E, F, G, H** | 7 new/refined, 2 carried |

---

## Full Findings List (CRITICAL → INFO)

### [ID: AUD-301] Daemon restart after a sleep-break session can overwrite Row 1's `end_time` across Row 2, corrupting and merging distinct sessions
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B, E — Correctness & Data Integrity
- **Location:** `src/tracker.c:876-925`, `src/tracker.c:966-979`
- **Evidence:**
```c
// src/tracker.c:878-888 (inside fresh branch of tracker_observe)
int recent_rc = adopt_recent_row(t, s->bookid, s->opentime,
                                 s->position_ts,
                                 s->position_ts - PRESENCE_GAP_SECONDS,
                                 &recent_start, &recent_base);
if (recent_rc < 0)
    return -1;
if (recent_rc == 1 && recent_start > s->opentime) {
    start_row = recent_start;
    row_base = recent_base;
    adopted_existing = 1;
}
...
if (!adopted_existing) {
    if (insert_session(t, s->bookid, s->opentime, s->position_ts,
                       s->cpage, 1) != 0)
        return -1;
    if (adopt_row(t, s->bookid, s->opentime, &row_base) < 0)
        return -1;
}
```
```c
// src/tracker.c:911-925 (and same pattern at 966-979)
t->cur_book = s->bookid;
...
t->cur_pos_ts = s->position_ts;
t->session_broken = 0;

if (write_current(t, present, s->position_ts, s->cpage, s->cpage, 1) != 0)
    return -1;
```
- **What's wrong:**
  1. Suppose a book stayed open (`opentime = 1000`) across a sleep break, creating Row 1 (`1000..4600`, 60 min) and Row 2 (`11800..13000`, 20 min). If the daemon restarts (e.g., USB upgrade handoff or crash) and the user turns a page >5 min later (`position_ts = 13600`), `adopt_recent_row()` requires `end_time >= 13600 - 300 (13300)`, returns `0` (`13000 < 13300`), skips the midnight check on the same day, and falls back to `s->opentime = 1000`. `write_current()` then updates Row 1's `end_time` from `4600` to `13600` — **enveloping Row 2 (`11800..13000`)**. Because `logical_session_stats()` computes `MAX(end_time) OVER (...)`, `prev_end` for Row 2 becomes `13600 >= 11800`, permanently merging Row 1 and Row 2 into one corrupted 80-minute session.
  2. Even without Row 2, if `Row 1` ended at `4600` and the daemon restarts after a >5 min pause when `position_ts = 11800` (same `opentime = 1000`), falling back to `s->opentime = 1000` overwrites Row 1's `end_time` to `11800` and glues the new sitting onto Row 1 instead of starting a fresh row at `11800`.
  3. In both `fresh` (`911-924`) and `session_broken` (`966-978`), `t->cur_*` and `t->cur_pos_ts` are mutated *before* `write_current()` succeeds; if SQLite returns `SQLITE_BUSY`, the next tick sees `s->position_ts <= t->cur_pos_ts` and silently drops the update.
- **Impact:** Live USB upgrades (which trigger daemon handoff) or daemon restarts while a book was left open across sleep breaks corrupt `end_time` and merge separate reading sessions, breaking `avg_session_min` and `session_count`.
- **Root cause / vibe-code pattern:** `tracker_break_session()` (`7fe6641`) introduced multiple rows per `opentime`, while `fresh` still defaulted to adopting `s->opentime` whenever `end_time` was older than `PRESENCE_GAP_SECONDS`.
- **Related findings:** `AUD-306`

---

### [ID: AUD-302] Qt update-check worker thread can outlive `~StatsBridge()` (5 s wait vs 40 s download) and calls InkView `NetDisconnect()`/`NetConnectSilent()` off the main thread
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B, F — Correctness & Concurrency / Lifecycle
- **Location:** `qt/src/stats_bridge.cpp:145-149, 434-447`, `src/updater.c:351-357, 418-436, 659`
- **Evidence:**
```cpp
// qt/src/stats_bridge.cpp:145-149
if (updateWorker_) {
    updateWorker_->disconnect(this);
    if (updateWorker_->isRunning())
        updateWorker_->wait(5000);
}
```
```c
// src/updater.c:418-433, 659
if (download_to(info, API_URL, json_path, 20, 1, MAX_JSON_BYTES) != 0)
    return info->error;
...
if (attempt < retry) {
    if (!reconnect_network(info)) // calls NetDisconnect() + NetConnectSilent(NULL)
        return info->error;
}
```
- **What's wrong:**
  1. `download_to(..., timeout=20, retry=1)` can block for up to **40 seconds** inside `QuickDownloadExt3`, while `~StatsBridge()` waits at most `5000 ms`. If the user exits BeyondStats while GitHub/Wi-Fi hangs >5 s, `~StatsBridge()` finishes while `FunctionThread` is still running — risking Qt teardown abort (`QThread: Destroyed while thread is still running`) or calling into torn-down `libinkview.so`.
  2. When attempt 0 fails, `download_to()` unconditionally calls `reconnect_network()`, which calls InkView's `NetDisconnect()` and `NetConnectSilent(NULL)` **from the Qt worker thread** (even when `connect_mode == BS_UPDATE_CONNECT_NONE`). That both calls InkView network APIs off the main thread and drops the user's active Wi-Fi on a transient GitHub HTTP/TLS error.
  3. On automatic startup checks (`qt/src/stats_bridge.cpp:434`), `BS_UPDATE_CONNECT_SILENT` also calls `NetConnectSilent(NULL)` from the worker thread rather than checking `bs_update_network_connected()` on the main thread first.
- **Impact:** Closing BeyondStats during a slow Wi-Fi check can abort or hang; a transient GitHub error unnecessarily disconnects the device's Wi-Fi from a background thread.
- **Root cause / vibe-code pattern:** WP-01 moved `bs_update_connect_prompt()` to the main thread but kept the old OTA `retry=1` + `reconnect_network()` loop and 20 s timeout inside `download_to()`.
- **Related findings:** (Refines Audit 4 `AUD-208`)

---

### [ID: AUD-303] `to_install/live/` (`BeyondStats_f75`) lags `HEAD` (`eccbfe9`) and `Makefile` hyphen ZIP name disagrees with underscore convention
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** G, H — Release Packaging & Product Parity
- **Location:** `to_install/live/BUILD_INFO.txt:1-6`, `Makefile:170, 191`
- **Evidence:**
```text
# to_install/live/BUILD_INFO.txt
Release: BeyondStats_f75
Build commit: 7fe6641
Package ZIP: BeyondStats_f75.zip
```
```makefile
# Makefile:170, 191
rm -f "build-package/BeyondStats-$(PACKAGE_VERSION).zip"
...
cd "$(PACKAGE_ROOT)" && zip -qr "../BeyondStats-$(PACKAGE_VERSION).zip" INSTALL.txt applications
```
- **What's wrong:**
  1. `to_install/live/` was built at `7fe6641` and does not include `eccbfe9` (Completed book detail author + start-to-finish `days_spent`) or any fixes from this audit. (Expected since this audit was requested *before* rebuilding.)
  2. `Makefile` produces `BeyondStats-f75.zip` (hyphen) while `to_install/live/` and `BUILD_INFO.txt` use `BeyondStats_f75.zip` (underscore).
- **Impact:** Anyone running `make package` gets a different ZIP filename than `to_install/live/`; installing `to_install/live/` right now misses `eccbfe9`.
- **Root cause / vibe-code pattern:** Manual packaging scripts for `f65` and `f75` used underscores without updating `Makefile:170,191`.
- **Related findings:** `AUD-111`

---

### [ID: AUD-304] Future-dated and `recovered = 1` session filters remain inconsistent across Streak hours, Streak heatmap, Calendar, and Overview
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, E — Correctness & Query Consistency
- **Location:** `src/stats_model.c:1929-1946, 2079-2082, 2167-2191, 2252-2261`, `src/stats_db.c:115-125, 224-234, 268-274`
- **Evidence:**
```c
// src/stats_model.c:2079-2082 (guards <= today, includes recovered=1)
"SELECT date(end_time,'unixepoch','localtime') FROM sessions"
" WHERE date(end_time,'unixepoch','localtime') <= date('now','localtime')"
" GROUP BY 1 HAVING SUM(active_seconds)>=60";

// src/stats_model.c:2168-2169 (NO <= today guard!)
"SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
" WHERE strftime('%Y',end_time,'unixepoch','localtime')=printf('%04d',?1)";
```
- **What's wrong:**
  1. `bs_load_year()` guards reading days (`2081`) and finished books (`2117`) against future dates (`<= today`), but `year_secs_sql` (`2168`), `month_secs_sql` (`2180`), and `add_finished_book_hour_allocation()` (`1939-1943`) omit `<= date('now','localtime')`. A future-dated session from RTC clock skew adds hours to Streak while being excluded from heatmap and streaks.
  2. `recovered = 1` rows are excluded from `today_secs` (`stats_db.c:117`), `stats_book_activity()` (`226, 229`), and `stats_book_span_dates()` (`273`), but included in `bs_load_year()` (`2080`), `stats_overall()` streak (`123`), and `bs_load_month()` (`2258`).
- **Impact:** Under clock skew or legacy `recovered = 1` rows, Streak hours, heatmap days, Calendar days, and Overview today/reading_days can subtly disagree.
- **Root cause / vibe-code pattern:** WP-04 patched `2081` and `117` in isolation without unifying the companion `year_secs_sql` / `month_secs_sql` queries.
- **Related findings:** (Residual from Audit 4 `AUD-207`)

---

### [ID: AUD-305] Completed book detail dialog duplicates the title in both UIs and sits tight against the bottom border on compact InkView screens
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** H — UX / Layout Polish
- **Location:** `qt/qml/main.qml:208, 706-741`, `inkview/main.c:1338-1341, 1365-1409`
- **Evidence:**
```qml
// qt/qml/main.qml:208 & 706-711
completedBookDialog.title = book.title || "";
...
StyledText { // right below header title!
    styledFont: FontStyles.Heading4
    text: completedBookDialog.book.title || ""
}
```
```c
// inkview/main.c:1339-1341, 1366-1409
int h = imin(dp(360), available - dp(40));
if (h < dp(240))
    h = dp(240);
...
// Header at y+16 draws book->title; body at y+76 draws book->title AGAIN,
// then author (+30), days_spent (+30), time (+32), sessions (+32), height 28 -> y+228
```
- **What's wrong:**
  1. Both Qt and InkView print `book.title` in the dialog header AND immediately repeat it on line 1 beside the cover, wasting vertical space (especially on InkView where removing the duplicate line gives `30 dp` more breathing room and keeps the 5-line layout well inside even a compact `dp(240)` dialog).
  2. On compact InkView screens where `h` clamps to `dp(240)`, the bottom line (`Sessions spent reading`) reaches `layout.y + dp(228)`, leaving only `12 dp` above the bottom border.
- **Impact:** Minor visual redundancy and tight bottom padding on compact InkView screens.
- **Root cause / vibe-code pattern:** `eccbfe9` inserted the new author line into the existing 4-line layout without removing the redundant inner title line or dynamically sizing `completed_detail_layout()`.
- **Related findings:** None

---

### [ID: AUD-306] `daemon.c` upgraded-daemon handoff has a PID-unlink race before `tracker_close()` and lacks unit tests
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B — Concurrency & Test Coverage
- **Location:** `src/daemon.c:171-187, 446-455, 544-550`, `test/test_daemon.c`
- **Evidence:**
```c
// src/daemon.c:546-549 (dying old daemon)
tracker_close(&t);
close_signal_pipe();
unlink(PIDFILE);
close(pid_fd);
```
```c
// src/daemon.c:446-454 (new daemon)
int pid_fd = acquire_pidfile();
if (pid_fd == -1) {
    int existing = active_daemon_pid();
    if (existing > 0 && !daemon_exe_matches_self(existing)
        && stop_daemon() == 0)
        pid_fd = acquire_pidfile();
```
- **What's wrong:**
  1. Look closely at `stop_daemon()` (`226-241`): it waits until `active_daemon_pid() != pid`. While `tracker_close(&t)` runs *before* `unlink(PIDFILE)` (good!), between `unlink(PIDFILE)` (`548`) and `close(pid_fd)` (`549`) the old process is still alive; and if `acquire_pidfile()` races right before `unlink(PIDFILE)` completes (e.g., if `daemon_pid_matches()` transiently fails during exit), `acquire_pidfile()` could still hit `EWOULDBLOCK` once and silently exit `0` instead of retrying briefly!
  2. Neither `daemon_exe_matches_self()` nor `daemon.c`'s `gap > PRESENCE_GAP_SECONDS` → `tracker_break_session()` path has a test in `test/test_daemon.c`.
- **Impact:** Low-probability race where an upgraded daemon exits without taking over if `acquire_pidfile()` runs in the microsecond window between `active_daemon_pid() == 0` and old daemon's `close(pid_fd)`.
- **Root cause / vibe-code pattern:** `7fe6641` added the handoff with a single `acquire_pidfile()` retry and no test in `test_daemon.c`.
- **Related findings:** `AUD-301`

---

### [ID: AUD-307] Residual dead/test-only code after Wi-Fi OTA removal
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** D — Maintainability & Dead Code
- **Location:** `packaging/activate-release:1-34`, `Makefile:161-162, 179-180, 188, 205-206`, `src/updater.c:36-47, 574-637`, `qt/qml/main.qml:257-295`, `inkview/main.c:1590-1644`, `src/stats_model.c:2335`, `src/bs_validate.c:26`
- **Evidence:**
  - `grep -rn 'activate-release' src/ qt/ inkview/ packaging/` returns zero runtime callers; only `Makefile` and `test/test_launcher.sh` reference it.
  - `src/updater.c:45-47`: `release_notes_version = ""`, `release_notes_de = ""`, `release_notes_en = ""` permanently disable ~150 lines of release-notes dialog UI in Qt and InkView.
  - `bs_load_year_books()` (`src/stats_model.c:2335`) and `bs_valid_relative_filename()` (`src/bs_validate.c:26`) are called only by host tests.
- **Impact:** Dead code weight only; zero runtime defect.
- **Root cause / vibe-code pattern:** Kept across WP-01/WP-05 to avoid breaking existing launcher/model tests.
- **Related findings:** (Narrowed carryover from Audit 4 `AUD-108`)

---

### [ID: AUD-106] Local quality gates lack cover-extractor fuzzing, QML lint, and installed `shellcheck`
- **Severity:** LOW (downgraded from MEDIUM per owner D5)
- **Confidence:** CONFIRMED
- **Category:** G — DevEx & Verification
- **Location:** `Makefile:117-132`, `test/fuzz/fuzz_smoke.c:1-65`, `tools/check.sh:1-60`
- **Evidence:** `make check` runs tripwires, `sh -n`, normal + ASan/UBSan tests, and 60k-iteration `fuzz_smoke` (`bs_validate.c` + `file_handler_config.c`), and conditionally runs `shellcheck` if installed — but `shellcheck` is not installed locally, `qmllint` is absent, and `stats_model.c`'s EPUB/CBZ/FB2/gzip cover parsers remain unfuzzed.
- **Impact:** Malformed-book parser regressions rely on deterministic unit fixtures rather than mutation fuzzing.
- **Root cause / vibe-code pattern:** Incremental test hardening without adding an in-memory cover-parser fuzz target.
- **Related findings:** None

---

### [ID: AUD-111] ~24 MiB of prebuilt ARM binaries and archives tracked in git under `to_install/`
- **Severity:** INFO
- **Confidence:** CONFIRMED
- **Category:** G — Repository Size
- **Location:** `to_install/live/`, `to_install/archive/`
- **Evidence:** Archiving `beyondstats-f65/` alongside `beyondstats-v1.5.6-fork.59/`, `original-upstream-v1.4.5/`, and `.rar` files brings tracked binary bundles to ~24 MiB.
- **Impact:** Increases git clone size over time if every release is archived in git (intentional per owner workflow).
- **Root cause / vibe-code pattern:** Owner prefers ready-to-drag bundles checked directly into `to_install/`.
- **Related findings:** `AUD-303`

---

## Open Questions for the Human Owner

1. **Completed detail dialog title (`AUD-305`):** In the Completed book popup, would you like the title shown **only** in the top dialog header (giving cleaner spacing beside the cover, with Author + Days spent + Time spent reading + Sessions spent reading right next to the cover), or kept in both places?
2. **Dead release-notes dialog & `packaging/activate-release` (`AUD-307`):** Since Wi-Fi upgrades are permanently removed, should we delete `packaging/activate-release` and the empty "What's new" release-notes dialog plumbing, or keep them dormant?
3. **`Makefile` ZIP filename (`AUD-303`):** Standardize `Makefile` on underscore `BeyondStats_$(PACKAGE_VERSION).zip` (matching `to_install/live/BeyondStats_f75.zip`)?

---

## What Was NOT or Could NOT Be Verified

- **On-device PocketBook hardware execution:** Live Qt 6.8.2 QML rendering (`com.pocketbook.controls`), InkView drawing/touch/rotation on PB710/PB1030, CPU-suspend `CLOCK_BOOTTIME` timing across real sleep/lock breaks, and live Wi-Fi `QuickDownloadExt3` popup against GitHub Releases.
- **Hard-float ARM compile at `eccbfe9`:** Verified at `7fe6641` (only `stats_db.{h,c}`, `stats_model.{h,c}`, and `inkview/main.c` changed in `eccbfe9`, and `inkview/main.c` passed host `-fsyntax-only -Werror` + softfp ARM clang compile; hardfp ARM compile will run when building the next live bundle).
- **`shellcheck`:** Not installed on this host (`sh -n` passed on all 5 scripts).
