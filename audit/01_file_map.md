# Phase 1A — Current File Map

Updated in place at `65078f3` (2026-12-23; replaces Audit 3 map).

## Core C Engine (`src/`)

| File | Lines | Size | Last Mod | Churn | Purpose & Notes |
|---|---:|---:|---|---:|---|
| `src/stats_model.c` | 2,305 | 80,090 B | 2026-12-21 | 11 | **God module:** Overview/Streak/Calendar/Completed loaders, `estimate_prior_seconds()`, cover extraction (EPUB/CBZ/FB2/gzip), N+1 queries (AUD-116), dead `bs_load_year_books()` |
| `src/stats_model.h` | 123 | 3,052 B | 2026-12-21 | 5 | Public shared statistics model structs and API |
| `src/app_icons_data.h` | 1,755 | 174,535 B | 2026-12-21 | 2 | Generated embedded 106x128 8-bit BMP bytes (verified byte-identical to `qt/qml/beyondstats*.bmp`) |
| `src/updater.c` | 1,315 | 40,595 B | 2026-12-21 | 5 | GitHub Releases OTA client, JSON/asset validation, ZIP extraction, SHA-256 checks, atomic activation. **Broken for `fX`/`beyondstats-fXX` tags (AUD-201)**; dead `1.3.2` release notes; no-op signature hook (AUD-105); `sleep(2)` restart & no release pruning (AUD-104) |
| `src/updater.h` | 59 | 1,632 B | 2026-12-21 | 2 | Updater API, error enum, `bs_update_info` struct |
| `src/tracker.c` | 870 | 31,025 B | 2026-12-21 | 4 | Schema/migration/premigrate backup, TRUNCATE default (WAL opt-in), midnight-split sessions, page-budget cap, recovery. Contains unused `tracker_open_readonly()` |
| `src/tracker.h` | 78 | 4,005 B | 2026-12-22 | 3 | Tracker state & timing constants (`PRESENCE_GAP_SECONDS = SECONDS_PER_PAGE_CAP = 300`) |
| `src/autostart.c` | 545 | 16,924 B | 2026-12-21 | 3 | Generates `beyondstats-handler.app` (`# BeyondStats autostart v3`), patches `extensions.cfg` with KOReader coexistence |
| `src/autostart.h` | 29 | 496 B | 2026-12-21 | 2 | Autostart API and `BS_READER_*` enum |
| `src/daemon.c` | 522 | 14,838 B | 2026-12-22 | 5 | Singleton daemon (`flock` PIDfile), `CLOCK_BOOTTIME` presence timing, `/proc` `eink-reader` detection, `inotify` + `poll` + self-pipe SIGTERM |
| `src/daemon.h` | 40 | 922 B | 2026-12-21 | 2 | Default path macros (`STATS_DIR`, `STATS_DB`, `EXPLORER_DB`, `PIDFILE`, `COVER_DIR`, `COVER_CACHE_DIR`) |
| `src/app_icons.c` | 358 | 11,635 B | 2026-12-21 | 3 | Shared BMP writer & SQLite-JSON `view.json` patcher + conditional `U_betterstats` ghost-entry cleanup (**SQL bug on missing/malformed `groups`, AUD-202**) |
| `src/app_icons.h` | 18 | 483 B | 2026-12-21 | 2 | Shared `bs_icons_install()` declaration |
| `src/sha256.c` / `.h` | 357 / 48 | 10,265 B | 2026-12-21 | 2 | Self-contained SHA-256 + `SHA256SUMS`/`SCRIPTS.SHA256` verifiers (`bs_sha256_check()` test-only) |
| `src/stats_db.c` / `.h` | 253 / 32 | 9,710 B | 2026-12-21 | 5 | Overall & per-book SQL aggregates, shared `logical_session_stats()` CTE (session/recovered inconsistencies, AUD-207) |
| `src/file_handler_config.c` / `.h` | 252 / 35 | 9,163 B | 2026-12-21 | 2 | Pure parser/patcher for PocketBook `extensions.cfg` |
| `src/bs_validate.c` / `.h` | 107 / 13 | 3,402 B | 2026-12-21 | 1 | Shared input validators; only `bs_valid_zip_entry_name()` has production callers (other 4 duplicated locally, AUD-108) |
| `src/bs_log.c` / `.h` | 80 / 16 | 2,086 B | 2026-12-21 | 1 | **Orphan / dead:** compiled into all 3 binaries, 0 callers anywhere (AUD-108) |
| `src/db_util.h` | 62 | 1,739 B | 2026-12-21 | 2 | Shared inline `bs_is_leap_year`, `bs_days_in_month`, `bs_parse_date`, `bs_open_explorer` |
| `src/bs_time.c` / `.h` | 50 / 13 | 1,030 B | 2026-12-21 | 1 | **Dead in production:** compiled into all 3 binaries, only called by `test/test_time.c` (AUD-108) |
| `src/bs_check.h` | 27 | 659 B | 2026-12-21 | 1 | **Orphan / dead:** 0 callers anywhere, not even tests (AUD-108) |
| `src/paths.c` | 15 | 320 B | 2026-12-21 | 3 | Env overrides for `BEYONDSTATS_DB` and `BEYONDSTATS_EXPLORER_DB` |

## Qt 6 / QML Frontend (`qt/`)

| File | Lines | Size | Last Mod | Churn | Purpose & Notes |
|---|---:|---:|---|---:|---|
| `qt/src/stats_bridge.cpp` / `.h` | 666 / 89 | 20,525 B | 2026-12-21 | 9 | QML bridge, `QFileSystemWatcher` live refresh, `FunctionThread` OTA workers (unjoined on exit, AUD-208; `raw + prior` overflow hazard) |
| `qt/src/main.cpp` | 112 | 3,838 B | 2026-12-21 | 3 | Qt entry point, `InvertedCoverProvider`, `ensureRegistered()`, `BEYONDSTATS_READY_FILE` writer |
| `qt/src/inkview_bridge.cpp` / `.h` | 93 / 18 | 2,423 B | 2026-12-21 | 2 | Isolated `inkview.h` TU: screen metrics, language, reboot IPC, inversion detection |
| `qt/src/installer.cpp` / `.h` | 56 / 21 | 1,299 B | 2026-12-21 | 5 | Thin C++ wrapper calling `bs_icons_install()` and `bs_autostart_*()` |
| `qt/qml/main.qml` | 778 | 28,812 B | 2026-12-21 | 5 | Main window, tabs, all modal dialogs (German leak `Better-Stats-Handler` at L504; eager 4-tab instantiation, AUD-204) |
| `qt/qml/StreakTab.qml` | 598 | 22,435 B | 2026-12-21 | 3 | 6-metric grid, streak insight, horizontally scrollable 53-week heatmap |
| `qt/qml/OverviewTab.qml` | 427 | 17,302 B | 2026-12-22 | 6 | Clipped `Flickable` overview, book pager, per-book tiles, All Books donut (bottom clearance fixed in `4045219`) |
| `qt/qml/CalendarTab.qml` | 303 | 10,125 B | 2026-12-21 | 2 | Monthly reading calendar grid + day dialog trigger |
| `qt/qml/CompletedTab.qml` | 172 | 5,958 B | 2026-12-21 | 1 | Responsive finished-book cover grid |
| `qt/qml/PanelDialog.qml` | 126 | 3,749 B | 2026-12-21 | 2 | Reusable scrollable modal panel |
| `qt/qml/Tr.qml` / `qmldir` / `beyondstats.qrc` | 40 / 1 / 14 | 1,924 B | 2026-12-21 | 1 | DE/EN translation singleton, QML module dir, QRC manifest + `beyondstats{,_f}.bmp` |

## InkView Frontend (`inkview/`)

| File | Lines | Size | Last Mod | Churn | Purpose & Notes |
|---|---:|---:|---|---:|---|
| `inkview/main.c` | 2,705 | 93,930 B | 2026-12-22 | 10 | **God module:** Full InkView UI (4 tabs + 4 dialogs), LRU cover cache, 2 s data-sig poll, `--daemon`/`--prepare`. Overview hit-test drift at L2488 (AUD-205), Completed dialog reload drift (AUD-206), UTF-8 initial bug at L564 (AUD-209), German brand leak at L1622 (AUD-211) |
| `inkview/hardfp_stubs.c` | 45 | 937 B | 2026-12-21 | 2 | Link-only stubs for `libinkview.so` on hard-float ARM |

## Packaging, Build, Tools, Tests, Docs & Tracked Artifacts

- **Build & packaging:** `Makefile` (203 L, churn 12), `CMakeLists.txt` (84 L, churn 7, unused `BEYONDSTATS_VERSION`), `VERSION` (`f65`, churn 9), `packaging/BeyondStats.app` (176 L, WAL/SHM recovery hazard AUD-203), `packaging/activate-release` (34 L), `packaging/INSTALL.txt` (16 L), `.gitattributes`, `.gitignore`, `.dockerignore`.
- **Tools:** `tools/check.sh` (56 L, tripwires), `tools/check_hardfp_symbols.sh` (19 L), `tools/Dockerfile.hardfp` (6 L), `tools/make_icon.py` (108 L).
- **Tests (`test/`):** 11 C suites (`test_tracker.c`, `test_daemon.c`, `test_file_handler_config.c`, `test_autostart.c`, `test_validate.c`, `test_time.c`, `test_icons.c`, `test_consistency.c`, `test_stats_model.c`, `test_sha256.c`, `test_updater.c`), `test/test_launcher.sh`, `test/fuzz/fuzz_smoke.c`, `test/include/sys/inotify.h`.
- **Docs:** `README.md` (stale `to_install` tree L116, claims ShellCheck target L30), `FORK_CHANGES.md` (claims CI packaging L18), `docs/BUILDING.md`, `docs/HANDOVER.md` (stale f59 sections & Windows path), `docs/KOREADER.md` (1 `Better Stats` leak L56), `docs/README.md`, `docs/images/*.png`, `docs/archive/RELEASE_NOTES_fork_update{2,3}.md`.
- **Tracked prebuilt artifacts (`to_install/`, ~19 MiB — AUD-111):** `to_install/live/` (`BeyondStats_f65.zip` + unpacked ARM binaries/icons/scripts) and `to_install/archive/` (`beyondstats-v1.5.6-fork.59/`, `original-upstream-v1.4.5/`, legacy `.rar` files).
- **Removed since Audit 3:** `.github/workflows/ci.yml` (deleted in `6a635dd`).

## Orphans, Duplicates & Unwanted Tracked Files Summary

- **Orphans / dead production code:** `src/bs_log.{c,h}`, `src/bs_check.h`, `src/bs_time.{c,h}` (test-only), `tracker_open_readonly` (test-only), `bs_load_year_books` (test-only), `bs_sha256_check` (test-only), `CMakeLists.txt:BEYONDSTATS_VERSION`, `#ifdef BEYONDSTATS_RELEASE_NOTES_VERSION` block in `test/test_updater.c:548-582`, hardcoded `1.3.2` release-notes strings in `src/updater.c:54-61`.
- **Duplicates:** `safe_name()` (`updater.c`) vs `bs_valid_release_name()` (`bs_validate.c`); `is_safe_checksum_name()` (`sha256.c`) vs `bs_valid_relative_filename()`; `safe_cache_key()` (`stats_model.c`) vs `bs_valid_cache_key()`; `bs_parse_date()` (`db_util.h`) vs `bs_parse_date_strict()`; `update_log()` (`updater.c`) vs `bs_log_write()` (`bs_log.c`); `local_day_start()` (`tracker.c`) vs `bs_local_day_start()` (`bs_time.c`).
- **Tracked binary artifacts:** ~19 MiB under `to_install/` (intentional per owner workflow, flagged INFO in AUD-111). No `.env`, credentials, or `.DS_Store` committed.
