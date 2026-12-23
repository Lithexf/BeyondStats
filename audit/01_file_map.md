# Phase 1A — Current File Map

Updated in place at `eccbfe9` (2026-12-23; replaces Audit 4 map).

## Core C Engine (`src/`)

| File | Lines | Churn | Purpose & Notes |
|---|---:|---:|---|
| `src/stats_model.c` | 2,369 | 15 | **God module:** Overview/Streak/Calendar/Completed loaders, single-query finished-book hour allocation, `days_spent` calendar span, cover extraction (EPUB/CBZ/FB2/gzip), `tracker_open_readonly()` with `tracker_init()` fallback, dead `bs_load_year_books()` |
| `src/stats_model.h` | 124 | 6 | Shared statistics model structs (`bs_current_book` now includes `days_spent`) and API |
| `src/app_icons_data.h` | 1,755 | 2 | Generated embedded 106x128 8-bit BMP bytes (byte-identical to `qt/qml/beyondstats*.bmp`) |
| `src/tracker.c` | 997 | 7 | Schema/migration/premigrate backup, TRUNCATE default (WAL opt-in), `tracker_open_readonly()` (`user_version >= 1`), `tracker_break_session()` on >5 m sleep pauses, midnight-split sessions, page-budget cap. **Daemon-restart fallback bug after sleep break (AUD-301)** |
| `src/tracker.h` | 82 | 5 | Tracker state (`session_broken`), timing constants (`PRESENCE_GAP_SECONDS = SECONDS_PER_PAGE_CAP = 300`), and API |
| `src/updater.c` | 676 | 7 | Check-only GitHub Releases version checker (`f<N>`, `beyondstats-f<N>`, `vM.m.p-fork.<N>`, `vM.m.p`), `bs_update_connect_prompt()`. All Wi-Fi ZIP install/restart/signature code removed. **Worker-thread `reconnect_network()` / 40 s blocking I/O hazard (AUD-302); dead empty release-notes helpers (AUD-307)** |
| `src/updater.h` | 50 | 4 | Check-only updater API, error enum, `bs_update_info` struct |
| `src/autostart.c` | 593 | 4 | Generates `beyondstats-handler.app` (`# BeyondStats autostart v3`), patches `extensions.cfg` with KOReader coexistence, conditionally cleans legacy `betterstats-handler.app` when `BetterStats.app` is absent (`ENOENT`) |
| `src/autostart.h` | 29 | 2 | Autostart API and `BS_READER_*` enum |
| `src/daemon.c` | 551 | 7 | Singleton daemon (`flock` PIDfile), upgraded-daemon `/proc/<pid>/exe` handoff (`AUD-306`), `CLOCK_BOOTTIME` presence timing, `tracker_break_session()` on `gap > 300`, `/proc` `eink-reader` detection, `inotify` + `poll` + self-pipe SIGTERM |
| `src/daemon.h` | 40 | 2 | Default path macros (`STATS_DIR`, `STATS_DB`, `EXPLORER_DB`, `PIDFILE`, `COVER_DIR`, `COVER_CACHE_DIR`) |
| `src/app_icons.c` | 365 | 4 | Shared BMP writer & hardened SQLite-JSON `view.json` patcher + guarded `U_betterstats` ghost-entry cleanup |
| `src/app_icons.h` | 18 | 2 | Shared `bs_icons_install()` declaration |
| `src/stats_db.c` / `.h` | 296 / 41 | 8 / 4 | Overall & per-book SQL aggregates, unified `>= 60 s` logical session CTE merging `<= 300 s` gaps (`SESSION_MERGE_GAP_SECONDS`), `stats_book_span_dates()` |
| `src/file_handler_config.c` / `.h` | 252 / 35 | 2 / 2 | Pure parser/patcher for PocketBook `extensions.cfg` (now fuzzed by `fuzz_smoke.c`) |
| `src/bs_validate.c` / `.h` | 107 / 13 | 1 / 1 | Shared input validators; 4/5 wired in production (`bs_valid_relative_filename()` test-only, AUD-307) |
| `src/db_util.h` | 48 | 3 | Shared inline `bs_is_leap_year`, `bs_days_in_month`, `bs_parse_date` (delegating to `bs_parse_date_strict`), `bs_open_explorer` |
| `src/paths.c` | 15 | 3 | Env overrides for `BEYONDSTATS_DB` and `BEYONDSTATS_EXPLORER_DB` |

*Removed since Audit 4 (`77be5e6`):* `src/bs_log.{c,h}`, `src/bs_time.{c,h}`, `src/bs_check.h`, `src/sha256.{c,h}`, `test/test_time.c`, `test/test_sha256.c`.

## Qt 6 / QML Frontend (`qt/`)

| File | Lines | Churn | Purpose & Notes |
|---|---:|---:|---|
| `qt/src/stats_bridge.cpp` / `.h` | 623 / 92 | 12 / 4 | QML bridge, `QFileSystemWatcher` live refresh, `daysSpent` + saturating `totalSecs`, `QPointer<QThread> updateWorker_` (**5 s wait vs 40 s download, AUD-302**) |
| `qt/src/main.cpp` | 112 | 3 | Qt entry point, `InvertedCoverProvider`, `ensureRegistered()`, `BEYONDSTATS_READY_FILE` writer |
| `qt/src/inkview_bridge.cpp` / `.h` | 93 / 18 | 2 / 2 | Isolated `inkview.h` TU: screen metrics, language, reboot IPC, inversion detection |
| `qt/src/installer.cpp` / `.h` | 61 / 21 | 6 / 2 | Thin C++ wrapper calling `bs_icons_install()` (skips if `BEYONDSTATS_PREPARED=1`) and `bs_autostart_*()` |
| `qt/qml/main.qml` | 744 | 9 | Main window, tabs, modal dialogs: closeable GitHub update popup, refreshed `dayDialog`, Completed detail dialog (title, cover, author, days spent, time, sessions; duplicate title noted in AUD-305; dead `releaseNotesDialog`, AUD-307) |
| `qt/qml/StreakTab.qml` | 598 | 4 | Lazy-loaded 6-metric grid, streak insight, 53-week heatmap |
| `qt/qml/OverviewTab.qml` | 429 | 8 | Lazy-loaded clipped `Flickable` overview, book pager, empty-book row hiding, `h`/`Std` total unit |
| `qt/qml/CalendarTab.qml` | 303 | 4 | Lazy-loaded monthly calendar grid + day dialog trigger with `(year, month, day)` |
| `qt/qml/CompletedTab.qml` | 172 | 2 | Lazy-loaded responsive finished-book cover grid |
| `qt/qml/PanelDialog.qml` | 126 | 2 | Reusable scrollable modal panel |
| `qt/qml/Tr.qml` / `qmldir` / `beyondstats.qrc` | 40 / 1 / 14 | 1 | DE/EN translation singleton, QML module dir, QRC manifest + `beyondstats{,_f}.bmp` |

## InkView Frontend (`inkview/`)

| File | Lines | Churn | Purpose & Notes |
|---|---:|---:|---|
| `inkview/main.c` | 2,722 | 14 | **God module:** Full InkView UI (4 tabs + dialogs), check-only update popup, UTF-8 cover initials, stable Completed pagination/dialog reload, Completed detail with author + `days_spent`, `--daemon`/`--prepare` (skips duplicate `bs_icons_install()` if `BEYONDSTATS_PREPARED=1`). Tight bottom clearance on small screens in Completed detail (AUD-305); dead `draw_release_dialog()` (AUD-307) |
| `inkview/hardfp_stubs.c` | 45 | 2 | Link-only stubs for `libinkview.so` on hard-float ARM |

## Packaging, Build, Tools, Tests, Docs & Tracked Artifacts

- **Build & packaging:** `Makefile` (217 L, churn 14 — adds `make check`, `RUN_BUILD`, `VENDOR_BUILD`; ZIP name still uses hyphen `BeyondStats-$(PACKAGE_VERSION).zip`, AUD-303), `CMakeLists.txt` (76 L, churn 9), `VERSION` (`f75`, churn 10), `packaging/BeyondStats.app` (205 L), `packaging/activate-release` (34 L — unused after OTA removal, AUD-307), `packaging/INSTALL.txt` (17 L).
- **Tools:** `tools/check.sh` (60 L, 9 tripwires), `tools/check_hardfp_symbols.sh` (19 L), `tools/Dockerfile.hardfp` (6 L), `tools/make_icon.py` (108 L).
- **Tests (`test/`):** 9 C suites (`test_tracker.c`, `test_daemon.c`, `test_file_handler_config.c`, `test_autostart.c`, `test_validate.c`, `test_icons.c`, `test_consistency.c`, `test_stats_model.c`, `test_updater.c`), `test/test_launcher.sh`, `test/fuzz/fuzz_smoke.c` (65 L), `test/include/sys/inotify.h`.
- **Docs:** `README.md` (user-focused rewrite with project tree), `FORK_CHANGES.md`, `docs/BUILDING.md` (with Runtime data flow), `docs/HANDOVER.md`, `docs/KOREADER.md`, `docs/README.md`, `docs/images/*.png`, `docs/archive/`.
- **Tracked prebuilt artifacts (`to_install/`, ~24 MiB — AUD-111):** `to_install/live/` (`BeyondStats_f75` built at `7fe6641`, 4 commits behind `HEAD` `eccbfe9`, AUD-303) and `to_install/archive/` (`beyondstats-f65/`, `beyondstats-v1.5.6-fork.59/`, `original-upstream-v1.4.5/`, legacy `.rar` archives).
