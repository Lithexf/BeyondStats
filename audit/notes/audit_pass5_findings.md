# Audit Pass 5 Working Notes (`eccbfe9`, 2026-12-23)

## Scope & Method
- Strictly read-only audit of `eccbfe9` (commit 80, 12 commits after Audit 4 `65078f3`).
- Direct read-only checks executed:
  - `sh tools/check.sh` -> PASS (9/9 tripwires + hardfp stub check)
  - `sh -n packaging/BeyondStats.app packaging/activate-release test/test_launcher.sh tools/check.sh tools/check_hardfp_symbols.sh` -> PASS
  - `cc -fsyntax-only -Wall -Wextra -Werror -std=gnu11 -DPLATFORM_FC ... inkview/main.c` -> PASS
  - Earlier verification on identical commit `eccbfe9`: `make test-asan` (all 10 suites, zero warnings/sanitizer errors) + ARM Qt/InkView CMake cross-compile via `bwrap` (zero warnings).

## Module-by-Module Findings Log

### 1. `src/tracker.c` & `src/daemon.c`
- **CONFIRMED HIGH (`AUD-301`):** `src/tracker.c:878-925` (`fresh` path on daemon restart).
  - Scenario: Book open across >5m sleep break (`opentime = 1000`, Row 1 `1000..4600`, Row 2 `11800..13000`). Daemon restarts after another >5m gap when user turns page at `13600`.
  - `adopt_recent_row(t, book, 1000, 13600, 13300, ...)` requires `end_time >= 13300` -> returns `0` (`13000 < 13300`).
  - `pos_midnight` check skips if same day.
  - Falls back to `insert_session(..., 1000, ...)` (`INSERT OR IGNORE`) + `adopt_row(..., 1000, ...)` + `write_current(..., end_time=13600)` -> **overwrites Row 1's `end_time` from `4600` to `13600`**, enveloping Row 2 (`11800..13000`) and causing `logical_session_stats()` (`MAX(end_time) OVER`) to merge Row 1 + Row 2!
  - Secondary bug in `src/tracker.c:911-924` and `966-978`: mutates `t->cur_*` and `t->session_broken = 0` BEFORE `write_current()`, so a `SQLITE_BUSY` failure leaves in-memory state out of sync with DB.
- **CONFIRMED MEDIUM (`AUD-306`):** `src/daemon.c:171-187, 446-455, 548-549`.
  - Old daemon unlinks `PIDFILE` before closing `pid_fd` and `tracker_close()`. New daemon's `stop_daemon()` polls `active_daemon_pid() != pid` and can return right after `unlink(PIDFILE)` before old daemon finishes `tracker_close()`. Also `daemon_exe_matches_self()` and `daemon.c` `gap > PRESENCE_GAP_SECONDS` path have no dedicated tests in `test/test_daemon.c`.

### 2. `src/updater.c` & `qt/src/stats_bridge.cpp`
- **CONFIRMED HIGH (`AUD-302`):**
  - `qt/src/stats_bridge.cpp:145-149`: `~StatsBridge()` calls `updateWorker_->wait(5000)` (5 s), while `src/updater.c:659` calls `download_to(..., timeout=20, retry=1)` (up to 40 s blocking I/O). Exiting during a slow network check can outlive `~StatsBridge()` / `QGuiApplication` exit.
  - `src/updater.c:430-432`: On attempt 0 failure, `download_to()` calls `reconnect_network()` -> `NetDisconnect()` + `NetConnectSilent(NULL)` from inside the Qt worker thread (even when `connect_mode == BS_UPDATE_CONNECT_NONE`), risking InkView thread-safety issues and dropping the user's Wi-Fi on transient GitHub HTTP/TLS errors.
  - `qt/src/stats_bridge.cpp:434`: Automatic check passes `BS_UPDATE_CONNECT_SILENT`, calling `NetConnectSilent(NULL)` from worker thread instead of checking `bs_update_network_connected()` or connecting on main thread.

### 3. `src/stats_model.c` & `src/stats_db.c`
- `bs_load_year()` N+1 resolved; `tracker_open_readonly()` wired; `days_spent` via `stats_book_span_dates()` + `days_from_civil()` verified clean and DST-safe.
- **CONFIRMED MEDIUM (`AUD-304`):**
  - `src/stats_model.c:2168-2169` (`year_secs_sql`), `2180-2182` (`month_secs_sql`), and `1929-1946` (`add_finished_book_hour_allocation`) lack the `date(end_time,'unixepoch','localtime') <= date('now','localtime')` guard present at `2081`, so future clock-skewed sessions leak into Streak hour totals while excluded from heatmap/streaks.
  - `recovered = 1` rows are included in `bs_load_year()` (`2080`), `stats_overall()` streak (`123`), and `bs_load_month()` (`2258`), but excluded in `stats_overall.today_secs` (`117`), `stats_book_activity()` (`226, 229`), and `stats_book_span_dates()` (`273`).

### 4. `qt/qml/main.qml` & `inkview/main.c`
- **CONFIRMED MEDIUM (`AUD-305`):**
  - `qt/qml/main.qml:208, 706`: `completedBookDialog` duplicates `book.title` (once in `PanelDialog.title` header and again as `Heading4` right beside the cover).
  - `inkview/main.c:1338-1341, 1381-1409`: On compact screens where `completed_detail_layout()` clamps `h` to `dp(240)`, the 5 text lines (title + author + 3 stat lines) extend to `layout.y + dp(228)`, leaving only `12 dp` (virtually touching the bottom border); and `book->title` is also duplicated in header (`1366`) and body (`1383`).

### 5. Packaging, Build & Dead Code
- **CONFIRMED MEDIUM (`AUD-303`):**
  - `to_install/live/` (`BeyondStats_f75`, commit `7fe6641`) is 4 commits behind `HEAD` (`eccbfe9`, missing Completed dialog author + `days_spent`).
  - `Makefile:170, 191` builds `BeyondStats-$(PACKAGE_VERSION).zip` (hyphen) while `to_install/live/` ships `BeyondStats_f75.zip` (underscore).
- **CONFIRMED LOW (`AUD-307`):**
  - Unused `packaging/activate-release` still packaged & hashed in `Makefile` after Wi-Fi OTA removal.
  - Permanently empty `release_notes_version`/`release_notes_de`/`release_notes_en` in `src/updater.c:36-47, 574-637` plus ~150 L of unreachable release-notes dialog code in `qt/qml/main.qml:257-295` and `inkview/main.c:1590-1644`.
  - Test-only `bs_load_year_books()` (`src/stats_model.c:2335`) and `bs_valid_relative_filename()` (`src/bs_validate.c:26`).
- **CARRIED LOW (`AUD-106`):** No real EPUB/CBZ/FB2/gzip cover-extractor fuzz harness or QML lint; `shellcheck` not installed on host.
- **CARRIED INFO (`AUD-111`):** ~24 MiB of prebuilt bundles/archives tracked under `to_install/`.
