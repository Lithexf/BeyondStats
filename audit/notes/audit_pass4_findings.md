# Audit Pass 4 — Forensic Working Notes

**Date:** 2026-12-23  
**Audited HEAD:** `65078f3416783b51ed3b779dcff00c8c13f85e2b` (68 commits; 14 commits since Audit 3 `b6226f3`)  
**Coverage:** Every project source file in `src/`, `qt/src/`, `qt/qml/`, `inkview/`, `packaging/`, `tools/`, `Makefile`, `CMakeLists.txt`, `VERSION`, `README.md`, `FORK_CHANGES.md`, `docs/`, and key `test/` files read directly.

## Direct Verification Executed (2026-12-23)

1. `sh tools/check.sh` -> PASS (all 7 tripwires + `check_hardfp_symbols.sh`).
2. `sh -n packaging/BeyondStats.app packaging/activate-release tools/check.sh tools/check_hardfp_symbols.sh test/test_launcher.sh` -> PASS.
3. `make test-asan` -> PASS across all 12 suites (`test_tracker`, `test_daemon`, `test_file_handler_config`, `test_autostart`, `test_validate`, `test_time`, `test_icons`, `test_consistency`, `test_stats_model`, `test_sha256`, `test_updater`, `test_launcher.sh`) with `-Wall -Wextra -Werror -fsanitize=address,undefined`; temp `build-asan` removed afterward, `git status --short` clean.
4. `fuzz_smoke` compiled to `/tmp` with `-Wall -Wextra -Werror` -> PASS.
5. `make test BUILD=/tmp/...` & `make fuzz-smoke BUILD=/tmp/...` -> FAIL due to `./$(BUILD)/...` prefix in `Makefile` (AUD-210).
6. `to_install/live/beyondstats/releases/f65/`: `SHA256SUMS` & `SCRIPTS.SHA256` verified OK; `packaging/` matches `to_install/live/`; `src/app_icons_data.h` matches `qt/qml/beyondstats*.bmp` & `to_install/live/icons/` byte-for-byte; 3 ARM EABI5 ELF binaries verified.

## Module-by-Module Findings Log

### 1. Updater & Release Pipeline (`src/updater.c`, `Makefile`, `CMakeLists.txt`, `VERSION`, `to_install/live/`)
- **AUD-201 (CRITICAL):** OTA is 100% broken for `f65` / `beyondstats-f66` / `v1.5.6-fork.59`:
  - `parse_version()` (`src/updater.c:212-216`) rejects any tag that is not strict `v?M.m.p` without suffix. Called by both `bs_update_parse_release()` (L492) and `bs_update_install()` (L1021).
  - `bs_update_version_compare()` (`src/updater.c:218-240`) ranks `v1.5.6-fork.59 > f65` (L226-227: parsed semver > unparsed) and `f99 > f100` (L228: `strcmp`).
  - `build_expected_asset_url()` (`src/updater.c:455-463`) + `bs_update_parse_release()` (L494-525) + `bs_update_install()` (L1145-1147, 1179) require `tag_name == VERSION == manifest == releases/<ver>` AND asset name `BeyondStats-<tag>.zip` (hyphen). Actual release ships `BeyondStats_f65.zip` (underscore) with `VERSION=f65` attached to tag `beyondstats-f66`, while `Makefile:177` builds `BeyondStats-f65.zip` (hyphen).
  - `test/test_updater.c` only tests `v1.2.3`/`v1.2.4` and never validates `VERSION` or fork tag naming.
- **AUD-104 (MEDIUM, carried):** `bs_update_restart()` fixed `sleep(2)` (`src/updater.c:1312`); no pruning of old release dirs under `applications/beyondstats/releases/`; `previous` pointer (`src/updater.c:1279`) is never read by `BeyondStats.app`; InkView `install_update()` (`inkview/main.c:2057-2062`) leaves `UPDATE_AVAILABLE` when `bs_update_restart()` fails.
- **AUD-105 (MEDIUM, carried):** `bs_update_verify_signature()` (`src/updater.c:242-246`) unconditional `return 1`; `copy_digest()` (`src/updater.c:437-440`) accepts `digest: null` during check so UI offers Install only to fail at install time.
- **AUD-106 / AUD-211:** `test/test_updater.c:548-582` dead `#ifdef BEYONDSTATS_RELEASE_NOTES_VERSION`; `src/updater.c:54-61` dead `1.3.2` notes text; `CMakeLists.txt:4` unused `BEYONDSTATS_VERSION`.

### 2. Icon Installer (`src/app_icons.c`)
- **AUD-202 (HIGH):** Commit `bb5e0e0` added ghost-entry cleanup SQL (`src/app_icons.c:275-305`):
  - `clean_sql` runs `FROM json_each(?1,'$.view.groups') AS g` and `json_each(g.value,'$.apps')` without guarding missing/empty/non-array `$.view.groups` or groups lacking `$.apps`.
  - If `$.view.groups` is missing or empty, `json_group_array` overwrites it with `[]` (or returns NULL/error). If a group lacks `apps` or has non-array `apps`, it injects `"apps":[]` or fails the query and aborts `patch_view_json()` completely!
  - Also line 275 checks `access(legacy_app_path, F_OK) != 0` without checking `errno == ENOENT`.
  - Also `json_group_array(json(cleaned))` lacks `ORDER BY CAST(g.key AS INTEGER)`.

### 3. Launcher & Migration (`packaging/BeyondStats.app`, `packaging/activate-release`)
- **AUD-203 (HIGH):** `packaging/BeyondStats.app:19-42` recovery loop iterates `"" "-wal" "-shm"` independently. When `beyondstats.db` already exists (TRUNCATE mode, no `-wal`/`-shm`), the loop skips `betterstats.db` but STILL moves `betterstats.db-wal` / `betterstats.db-shm` onto `beyondstats.db-wal` / `beyondstats.db-shm`! Also swallows errors silently, skips `covers/` recovery, and line 171 writes `$stats_dir/qt-not-ready` without ensuring `$stats_dir` exists on a fresh install.

### 4. Core Model, DB & Daemon (`src/stats_model.c`, `src/stats_db.c`, `src/tracker.c`, `src/daemon.c`)
- **AUD-116 (HIGH, upgraded/merged with AUD-109):** `bs_load_year()` calls `finished_books()` twice (L2047, L2136), `stats_overall()` twice (L1941, L2161), and per finished book runs `load_finished_metadata()` (which re-opens/closes `explorer-3.db` and runs a full `ROW_NUMBER()` scan if `npage <= 0`!), `stats_book_progress()`, `stats_book_activity()` (2 queries including unused `logical_session_stats` CTE), and up to 2 `session_seconds_in_period()` queries. Same per-book `explorer-3.db` reopen hits `bs_load_completed_books()`.
- **AUD-207 (MEDIUM):** Cross-module metric inconsistencies:
  - `stats_db.c:101` (`stats_overall.session_count` uses `long_count` > 60 s) vs `stats_db.c:246` (`stats_book_activity.session_count` uses `positive_count` > 0 s, contradicting `stats_db.h:7-8`).
  - `stats_db.c:115-117` (`today_secs` includes `recovered=1`) vs `stats_db.c:225` (`today_seconds` excludes `recovered=1`).
  - `stats_model.c:2019-2067` (`bs_load_year` counts `finished_books` days in `days_read`/`best_streak`/`longest_streak` and doesn't filter future dates) vs `stats_db.c:122-124` (`current_streak` uses only `sessions >= 60s` and `<= today`).
  - Signed `int64_t` overflow UB if `estimate_prior_seconds()` returns `INT64_MAX`: `stats_bridge.cpp:83` (`raw + prior`), `inkview/main.c:679,1350` (`book_seconds + prior_seconds`).
- **Daemon (`src/daemon.c`):** `CLOCK_BOOTTIME` + 300 s `PRESENCE_GAP_SECONDS` (`50e179e`) looks solid and tripwire-guarded; `flock` PIDfile, self-pipe SIGTERM, `inotify` + debounce, `/proc` `eink-reader` check all clean under ASan/UBSan.

### 5. Qt Frontend (`qt/src/*`, `qt/qml/*`)
- **AUD-204 (HIGH):** `qt/qml/main.qml:180-208` instantiates all 4 tabs eagerly; each tab calls `Component.onCompleted: refresh()` synchronously inside `engine.load()` before `BEYONDSTATS_READY_FILE` is written (`qt/src/main.cpp:100-109`).
- **AUD-208 (MEDIUM):** `qt/src/stats_bridge.cpp:129-146, 434-509` spawns parentless `FunctionThread` workers never joined in `~StatsBridge()`; also `bs_update_check(..., BS_UPDATE_CONNECT_PROMPT)` invokes InkView `NetConnect2`/`NetConnect` UI dialogs from a background thread.
- **AUD-211 (LOW):** `qt/qml/main.qml:504` German text still says `Better-Stats-Handler`.
- **AUD-212 (LOW):** `OverviewTab.qml:280-316` shows "This book..." tiles even when `books.length === 0`; `OverviewTab.qml:395` omits hours unit; `main.qml:220-235` doesn't refresh open `dayDialog` on `onDataChanged`; `ensureRegistered()` ignores `bs_icons_install()` return value and duplicates `--prepare`.

### 6. InkView Frontend (`inkview/main.c`)
- **AUD-205 (MEDIUM):** `draw_overview()` moved `top` to `content_top() + dp(20)` (L625) in `4045219`, but `pointer_up()` (L2488) still uses `content_top() + dp(32)` — 12 dp hit-test drift.
- **AUD-206 (MEDIUM):** `poll_data_changes()` (L2199-2207) calls `free_loaded_tab()` (which resets `completed_page = 0` at L1920) while keeping raw `app.dialog_index` for `DIALOG_COMPLETED`, shifting an open detail dialog to the wrong book if list order changes.
- **AUD-209 (MEDIUM):** `draw_cover()` fallback initial (`inkview/main.c:564`) slices 1 byte (`*title`), corrupting multibyte UTF-8 characters (`Ä`, `Ö`, `Ü`, Cyrillic, etc.).
- **AUD-211 (LOW):** `inkview/main.c:1622` German text still says `Better-Stats-Handler`.

### 7. Autostart, Build, CI & Dead Code
- **AUD-112 (MEDIUM, scoped):** Legacy `betterstats-handler.app` left in `extensions.cfg` after user deletes `BetterStats.app` causes `BS_READER_OTHER` in Settings (`file_handler_config.c:160-168`) and intercepts opens ahead of `beyondstats-handler.app`.
- **AUD-106 (MEDIUM, carried/worsened):** `.github/workflows/ci.yml` deleted (`6a635dd`); no automated CI, no ShellCheck target, no QML lint, no real extractor fuzzing, no perf benchmark; docs still advertise CI/ShellCheck.
- **AUD-210 (LOW):** `Makefile` `./$(BUILD)/...` breaks absolute `BUILD=`; `test-asan` hardcodes `BUILD=build-asan`; `CMakeLists.txt:4` reads unused `BEYONDSTATS_VERSION`.
- **AUD-108 (LOW, carried):** `src/bs_log.{c,h}`, `src/bs_time.{c,h}`, `src/bs_check.h`, 4/5 `src/bs_validate.c` functions, `tracker_open_readonly`, `bs_load_year_books` remain dead/unwired in production.
- **AUD-107 (LOW, carried):** `audit/RESOLUTION_PLAN_v2.md` truncated after WP-09.
- **AUD-111 (INFO, carried):** ~19 MiB tracked binaries under `to_install/`.
