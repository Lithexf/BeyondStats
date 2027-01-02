# Phase 1A — Current File Map

Updated in place at `5dfa106` + uncommitted working-tree changes (2027-01-02; replaces Audit 5 map at `eccbfe9`).  
Churn shown as `total (+since Audit 5)`.

## Core C Engine (`src/`)

| File | Lines | Churn | Purpose & Notes |
|---|---:|---:|---|
| `src/stats_model.c` | 2,932 | 24 (+9) | **God module:** Overview/Streak/Calendar/Completed/`bs_load_daily_series()` loaders, lifetime rhythm & `total_pages_turned`, `lifetime_hours`, `< 3`-page ETA fallback (uncommitted), hardened EPUB/KCC/CBZ/FB2/gzip cover extraction (16 MiB cap, normalized-title fallback, magic-byte self-heal), `bs_fuzz_cover_parsers()` |
| `src/stats_model.h` | 151 | 10 (+4) | Shared model structs (`bs_overall` with `total_pages_turned`/`rhythm_pct`/`peak_hour_start`, `bs_year` with `lifetime_hours`, `bs_daily_series`, `bs_current_book`) and API |
| `src/lockscreen.c` | 1,758 | 6 (+6) | **New since Audit 5:** Portrait-only `#808040` chroma-key bottom-aligned e-ink lock screen card renderer (`stb_image` + `stb_truetype`), `taskmgr_lock_background.bmp` atomic write + `.beyondstats-orig` backup/restore, `flock` cross-process dedup (`lockscreen.lock`), `lockscreen.cfg` (`LOCKSCREEN_LAYOUT_REV = 6`), 15-min throttle, `iv2sh` `EVT_CONFIGCHANGED` notify, `bs_fuzz_lockscreen_render()`. Hardcodes `/mnt/ext1` paths at compile time |
| `src/lockscreen.h` | 83 | 4 (+4) | Lock screen card struct (`percent`, `today_seconds`, `total_seconds`, `left_seconds`) and public API |
| `src/app_icons_data.h` | 1,755 | 3 (+1) | Generated embedded 106×128 8-bit reading-owl BMP bytes (verified byte-identical to `qt/qml/beyondstats{,_f}.bmp`) |
| `src/daemon.c` | 1,190 | 16 (+10) | Event-driven singleton daemon (`flock` PIDfile, 10×50 ms `/proc/<pid>/exe` upgrade handoff, `inotify` ignoring `-shm`, `pidfd_open`, `CLOCK_BOOTTIME` presence, `CLOCK_MONOTONIC` awake-CPU rate filter [uncommitted], `/proc/<pid>/status` `vcsw` + suspend-thaw filter, `wake_anchor`, `/tmp/beyondstats-ui.active` guard, lockscreen sync) |
| `src/daemon.h` | 44 | 3 (+1) | Default path macros (`STATS_DIR`, `STATS_DB`, `EXPLORER_DB`, `PIDFILE`, `LEGACY_PIDFILE`, `UI_ACTIVE_FILE`, `COVER_DIR`, `COVER_CACHE_DIR`) and `bs_ui_set_active()` |
| `src/tracker.c` | 1,144 | 11 (+5) | Schema/migration/premigrate backup, TRUNCATE default (WAL opt-in), `tracker_open_readonly()`, `find_latest_session_row()`, `write_current()` rollback, `tracker_note_activity()` (60 s checkpoint + gap guard), `tracker_break_session()`, monotonic `end_time` |
| `src/tracker.h` | 90 | 5 (+1) | Tracker state (`cur_activity_ts`, `session_broken`, `last_book` cache), timing constants (`PRESENCE_GAP_SECONDS = 300`), and API |
| `src/autostart.c` | 593 | 4 (+0) | Generates `beyondstats-handler.app` (`# BeyondStats autostart v3`), patches `extensions.cfg` with KOReader coexistence, conditionally cleans legacy `betterstats-handler.app` (`ENOENT` guard) |
| `src/autostart.h` | 29 | 2 (+0) | Autostart API and `BS_READER_*` enum |
| `src/updater.c` | 479 | 8 (+2) | Check-only in-memory GitHub Releases version checker (10 s single-shot timeout, no `NetDisconnect`, no flash temp files, no release-notes code, supports `f<N>`/`beyondstats-f<N>`/`vM.m.p-fork.<N>`/`vM.m.p`) |
| `src/updater.h` | 46 | 4 (+1) | Check-only updater API, error enum, `bs_update_info` |
| `src/stats_db.c` / `.h` | 393 / 45 | 12 (+4) / 8 (+1) | Overall & per-book SQL aggregates, unified `recovered=0` + `<= today` + `>= 60 s` logical session CTE (`<= 300 s` merge), `> 10 s` `Read Today` filter, global `total_pages_turned` + 4-bucket `rhythm_pct` + 2 h `peak_hour_start`, `stats_book_span_dates()` |
| `src/app_icons.c` / `.h` | 368 / 18 | 5 (+1) / 2 (+0) | Shared BMP writer & SQLite-JSON `view.json` patcher + guarded `U_betterstats` cleanup |
| `src/file_handler_config.c` / `.h` | 252 / 35 | 2 (+0) / 1 (+0) | Pure parser/patcher for PocketBook `extensions.cfg` (fuzzed by `fuzz_smoke.c`) |
| `src/bs_validate.c` / `.h` | 93 / 12 | 2 (+1) / 2 (+1) | Shared input validators (unused `bs_valid_relative_filename()` removed in Audit 5 closure) |
| `src/db_util.h` | 48 | 3 (+0) | Shared inline `bs_is_leap_year`, `bs_days_in_month`, `bs_parse_date`, `bs_open_explorer` |
| `src/paths.c` | 15 | 3 (+0) | Env overrides for `BEYONDSTATS_DB` and `BEYONDSTATS_EXPLORER_DB` |

## Qt 6 / QML Frontend (`qt/`)

| File | Lines | Churn | Purpose & Notes |
|---|---:|---:|---|
| `qt/src/stats_bridge.cpp` / `.h` | 719 / 94 | 20 (+8) / 10 (+4) | QML bridge, `QFileSystemWatcher` live refresh, `dailySeries()`, `lifetimeHours`, `rhythmPct`/`peakHourStart`/`totalPagesTurned`, `lockScreenCardEnabled`, `bs_ui_set_active()`, 12 s `updateWorker_` join wait with main-thread network check |
| `qt/src/main.cpp` | 110 | 4 (+1) | Qt entry point, `InvertedCoverProvider`, `ensureRegistered()`, `BEYONDSTATS_READY_FILE` writer (English-only; `deviceLang` removed) |
| `qt/src/inkview_bridge.cpp` / `.h` | 87 / 17 | 3 (+1) / 2 (+1) | Isolated `inkview.h` TU: screen metrics, reboot IPC, inversion detection (`inkViewLang()` removed) |
| `qt/src/installer.cpp` / `.h` | 61 / 21 | 6 (+0) / 3 (+0) | Thin C++ wrapper calling `bs_icons_install()` (skips if `BEYONDSTATS_PREPARED=1`) and `bs_autostart_*()` |
| `qt/qml/StreakTab.qml` | 967 | 12 (+8) | Lazy-loaded English-only Streak tab: 6-metric responsive grid (`Lifetime reading hours` in slot #5), dual equal-width rounded cards (1-month heatmap left + 7-day bar graph right with tap spotlight) |
| `qt/qml/OverviewTab.qml` | 779 | 15 (+7) | Lazy-loaded single-screen English-only Overview: book pager (`Read` / `Until end`), centered per-book rounded card (`Read Today`, `Avg. Min. / Session`, `Avg. Pages / Hour`), shared `ALL BOOKS` dual asymmetric bento cards (`LIBRARY PROGRESS` + `Lifetime reading` left; `Pages turned` + 4-bar `WHEN YOU READ` right) |
| `qt/qml/main.qml` | 705 | 14 (+5) | Main window, 4 tabs, Settings (Autostart, Lock screen card toggle, Automatic updates, Check now), closeable update popup, `dayDialog`, Completed `"Book details"` dialog (English-only; release-notes dialog removed) |
| `qt/qml/CalendarTab.qml` | 300 | 5 (+1) | Lazy-loaded English-only monthly calendar grid + day dialog trigger |
| `qt/qml/CompletedTab.qml` | 180 | 4 (+2) | Lazy-loaded responsive finished-book cover shelf with compact 2–3 word titles |
| `qt/qml/PanelDialog.qml` | 126 | 2 (+0) | Reusable scrollable modal panel |
| `qt/qml/Tr.qml` / `qmldir` / `beyondstats.qrc` | 29 / 1 / 14 | 2 (+1) / 1 / 1 | English-only date labels & `fmtHM()` helper singleton (no longer DE/EN); QML module dir; QRC manifest + 106×128 owl `beyondstats{,_f}.bmp` (13,942 B each) |

## InkView Frontend (`inkview/`)

| File | Lines | Churn | Purpose & Notes |
|---|---:|---:|---|
| `inkview/main.c` | 3,072 | 32 (+18) | **God module:** Full English-only InkView UI matching Qt's 4 tabs (asymmetric bento Overview, dual-card Streak with 7-day graph & `Lifetime reading hours`, Calendar, Completed shelf + `"Book details"` popup), Settings with Lock screen card toggle, `bs_ui_set_active()`, `--daemon`/`--prepare` |
| `inkview/hardfp_stubs.c` | 44 | 3 (+1) | Link-only stubs for `libinkview.so` on hard-float ARM (`currentLang` removed) |

## Isolated Diagnostic Variant (`syslog/`) — Not in Main Build

| File | Lines | Churn | Purpose & Notes |
|---|---:|---:|---|
| `syslog/inkview_main.c` | 3,111 | 15 (+15) | **Near-duplicate** of `inkview/main.c` (`+44/-5` diff) with `bs_telemetry_log()` hooks |
| `syslog/daemon.c` | 1,498 | 8 (+8) | **Near-duplicate** of `src/daemon.c` (`+366/-58` diff) with JSONL wakeup/suspend/battery/CPU/vcsw logging (also has uncommitted awake-CPU filter) |
| `syslog/stats_bridge.cpp` | 771 | 6 (+6) | **Near-duplicate** of `qt/src/stats_bridge.cpp` (`+58/-6` diff) with UI lifecycle telemetry |
| `syslog/telemetry.c` / `.h` | 443 / 83 | 1 (+1) / 1 (+1) | JSONL logger (`/sys/class/power_supply/*`, `/proc/meminfo`, `/proc/self/{stat,status}`, `/proc/loadavg`, 2 MiB rotation) |
| `syslog/CMakeLists.txt` | 92 | 2 (+2) | Standalone softfp Qt + InkView CMake build (`-DBEYONDSTATS_SYSLOG=1`); points at `third_party/pocketbook-sdk-qt6`; no hardfp or Makefile target |
| `syslog/test_telemetry.c` | 86 | 1 (+1) | Unit test for `telemetry.c` — **not run by `make test` or `make check`** |
| `syslog/README.md` | 40 | 6 (+6) | **Stale:** line 5 still cites `BeyondStats-f116-syslog.zip` instead of `f199-syslog` |
| `syslog/device_logs/` | 10 files | 15 (+15) | `README.md` (27 L) + archived PB619 logs `run-01`..`run-08` (tracked) and `run-09_2027-01-02_pb619_f199_syslog.jsonl` (untracked) |

## Packaging, Build, Tools, Tests, Docs, Vendored & Tracked Artifacts

- **Build & packaging:** `Makefile` (240 L, churn 19 [+5]), `CMakeLists.txt` (80 L, churn 10 [+1]), `VERSION` (`f198`, churn 35 [+25]), `packaging/BeyondStats.app` (210 L, churn 5 [+1]), `packaging/INSTALL.txt` (17 L), `.gitignore` (30 L — stale line 7), `.gitattributes` (29 L — stale `activate-release` rules on lines 5, 8), `.dockerignore` (2 L), `repomix.config.json` (48 L, churn 6 [+6]), `LICENSE` (33 L, churn 4 [+3] — non-standard AI attribution addendum). *Deleted since Audit 5:* `packaging/activate-release`.
- **Tools:** `tools/check.sh` (60 L, 9 tripwires — does not scan `syslog/`), `tools/check_hardfp_symbols.sh` (19 L — does not scan `syslog/inkview_main.c`), `tools/Dockerfile.hardfp` (6 L), `tools/make_icon.py` (123 L — owl icon generator).
- **Tests (`test/` — 5,162 L):** 10 C suites (`test_tracker.c`, `test_daemon.c`, `test_lockscreen.c` [new], `test_file_handler_config.c`, `test_autostart.c`, `test_validate.c`, `test_icons.c`, `test_consistency.c`, `test_stats_model.c`, `test_updater.c`), `test/test_launcher.sh` (153 L), `test/fuzz/fuzz_smoke.c` (129 L — now covers validators, `extensions.cfg`, cover parsers, and lockscreen rendering), `test/include/sys/inotify.h` (41 L).
- **Docs (`docs/` + root):** `README.md` (157 L, churn 43 [+27]), `FORK_CHANGES.md` (20 L, churn 36 [+25]), `docs/BUILDING.md` (173 L, churn 10 — stale DE/EN `Tr` & `third_party` claims), `docs/HANDOVER.md` (960 L, churn 43 [+27]), `docs/KOREADER.md` (68 L), `docs/README.md` (10 L), `docs/images/{overview,streak,calendar,completed}.png` (captured at `f146` — `overview.png`/`streak.png` outdated vs `f198` UI), `docs/archive/`, `docs/repomix-output.xml` (0.82 MiB, churn 26 [+26], stale vs uncommitted working tree).
- **Vendored C deps (`vendor/`, 10.88 MiB):** `sqlite3.{c,h}` (3.55.0), `miniz.{c,h}` (3.1.2), `stb_image.h` (2.30), `stb_truetype.h` (1.26), `stb_impl.c` (12 L).
- **Orphaned / unwired vendored SDK (`sdk/`, 45 files, 1.80 MiB):** Committed in `fff3d35` (`fstanis/pocketbook-sdk-qt6` + `SDK-B288` headers/stub libs), **zero references in `Makefile`, `CMakeLists.txt`, or `syslog/CMakeLists.txt`** (all still point to gitignored `third_party/pocketbook-sdk-qt6`), includes **2 broken symlinks** (`sysroot/lib32 -> lib`, `sysroot/usr/lib32 -> lib`), 17 `sdk/example/` files, `sdk/.github/workflows/builder-image.yml`, and `hglog`/`.gdbinit`.
- **Unwanted / bloated tracked artifacts (`to_install/`, 191.91 MiB — 91.9% of repo):** `to_install/live/` (`BeyondStats-f198`), `to_install/to_syslog/` (`BeyondStats-f199-syslog`), `to_install/README_FIRST.txt`, and `to_install/archive/` (**29 entries**: 26 `BeyondStats-f*` release dirs, 2 legacy `.rar` files, and `original-upstream-v1.4.5/`).
