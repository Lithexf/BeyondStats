# Phase 1A — Complete File Map

Audited at commit `d7a94f8` (66 tracked files total: 62 non-vendored + 4 vendored in `qt/third_party/`).

---

## 1. Source & Project Files

### Core C Engine (`src/`)
| File | Size | Lines | Commits | Purpose |
|---|---:|---:|---:|---|
| `src/autostart.h` | 403 B | 23 | 1 | Public API & `bs_autostart_status` struct for EPUB/FB2/CBZ handler setup |
| `src/autostart.c` | 13,414 B | 425 | 1 | Installs/removes `betterstats-handler.app` shell script & patches `extensions.cfg` with backup |
| `src/daemon.h` | 962 B | 41 | 1 | Default on-device path macros (`EXPLORER_DB`, `STATS_DIR`, `PIDFILE`, `COVER_DIR`) & daemon API |
| `src/daemon.c` | 6,381 B | 210 | 1 | Singleton background daemon (`setsid`, `/proc` PID verify, `inotify` + 30 s `select` presence loop) |
| `src/file_handler_config.h` | 787 B | 36 | 1 | Pure `extensions.cfg` line-patching result struct & API |
| `src/file_handler_config.c` | 7,684 B | 202 | 1 | Parses/patches colon-delimited `extensions.cfg` entries; detects KOReader & third-party readers |
| `src/paths.c` | 313 B | 16 | 1 | Env-var overrides (`BETTERSTATS_DB`, `BETTERSTATS_EXPLORER_DB`) for DB paths |
| `src/sha256.h` | 610 B | 24 | 1 | SHA-256 context, file-hashing, and `SHA256SUMS` verification API |
| `src/sha256.c` | 5,618 B | 171 | 1 | Pure-C FIPS 180-4 SHA-256 + `SHA256SUMS` directory checker |
| `src/stats_db.h` | 1,017 B | 30 | 2 | `MIN_SESSION_SECONDS`, `overall_stats` struct, `stats_overall`, `stats_book`, `stats_book_progress` |
| `src/stats_db.c` | 8,264 B | 195 | 2 | SQL aggregations on `betterstats.db` (totals, midnight-merged session avg, pace, current streak, book stats) |
| `src/stats_model.h` | 2,951 B | 121 | 3 | Shared view-model structs (`bs_overall`, `bs_current_book`, `bs_year`, `bs_month`, `bs_year_books`) & API |
| `src/stats_model.c` | 55,112 B | 1,562 | 3 | **God module (1,562 L):** combines DB queries, date math, deduplication, and EPUB/FB2/CBZ cover extraction + cache |
| `src/tracker.h` | 3,428 B | 69 | 1 | `pb_state`, `tracker` structs, poll/presence/cap constants, tracker lifecycle API |
| `src/tracker.c` | 17,997 B | 474 | 1 | Schema DDL/migration, `explorer-3.db` read-only sampling, presence session tracking, page cap, midnight split |
| `src/updater.h` | 1,490 B | 57 | 1 | OTA update error codes, connect modes, `bs_update_info`, update & release-notes API |
| `src/updater.c` | 24,212 B | 728 | 1 | GitHub Releases OTA updater via `dlopen`/`dlsym` InkView Wi-Fi & download APIs, SQLite JSON parsing, ZIP staging |

### Qt 6 / QML Frontend (`qt/`)
| File | Size | Lines | Commits | Purpose |
|---|---:|---:|---:|---|
| `qt/src/main.cpp` | 3,149 B | 96 | 1 | Qt entrypoint: `pocketbook2` platform, software renderer, InkView init, `InvertedCoverProvider`, `BETTERSTATS_READY_FILE` |
| `qt/src/inkview_bridge.h` | 464 B | 19 | 1 | Qt-isolated wrapper declarations for `libinkview.so` |
| `qt/src/inkview_bridge.cpp` | 1,567 B | 64 | 1 | `InitInkview`, screen metrics, font, language, reboot IPC, screen-inversion detection/capability |
| `qt/src/installer.h` | 718 B | 21 | 1 | Icon registration & Qt-typed autostart status wrappers |
| `qt/src/installer.cpp` | 4,499 B | 130 | 1 | Writes embedded BMPs to `applications/icons/` & patches `system/config/desktop/view.json` |
| `qt/src/stats_bridge.h` | 2,476 B | 74 | 2 | `QObject` QML bridge declarations + `QFileSystemWatcher` / timer fields |
| `qt/src/stats_bridge.cpp` | 13,933 B | 437 | 3 | Converts C view models to `QVariantMap`/`QVariantList`, handles OTA state machine, watches DB changes |
| `qt/qml/main.qml` | 20,940 B | 560 | 1 | Main window, header, 4-tab bar, Back/Home keys, Release Notes / Update / Restart / Settings dialogs |
| `qt/qml/OverviewTab.qml` | 15,302 B | 368 | 2 | Multi-book carousel with progress/prior/left estimates, 3 KPI tiles, finished-books donut |
| `qt/qml/StreakTab.qml` | 20,629 B | 549 | 2 | 6-metric responsive grid, streak insight, single-row horizontally scrollable heatmap + hover/tap tooltip |
| `qt/qml/CalendarTab.qml` | 10,831 B | 307 | 1 | Monthly cover grid + day detail dialog |
| `qt/qml/YearTab.qml` | 10,476 B | 295 | 1 | Yearly finished-book bar chart with mini covers + month detail dialog |
| `qt/qml/PanelDialog.qml` | 3,853 B | 127 | 1 | Reusable PocketBook-styled modal dialog |
| `qt/qml/Tr.qml` | 1,537 B | 41 | 1 | Bilingual DE/EN singleton (`t()`, month/weekday arrays, `fmtHM()`) |
| `qt/qml/qmldir` | 25 B | 2 | 1 | Registers `Tr` as QML singleton |
| `qt/qml/betterstats.qrc` | 412 B | 15 | 1 | Qt resource bundle embedding QML files + BMP icons |
| `qt/qml/betterstats.bmp` | 13,942 B | 0 | 1 | Generated 8-bit launcher icon (normal) |
| `qt/qml/betterstats_f.bmp` | 13,942 B | 0 | 1 | Generated 8-bit launcher icon (focused disc) |

### InkView Fallback & Daemon Frontend (`inkview/`)
| File | Size | Lines | Commits | Purpose |
|---|---:|---:|---:|---|
| `inkview/main.c` | 77,663 B | 2,133 | 3 | **God file (2,133 L):** entire InkView 2D software UI, all 4 tabs, 4 dialogs, event loop, DB poller, `--daemon`/`--prepare` CLI |
| `inkview/hardfp_stubs.c` | 921 B | 44 | 1 | Dummy exported functions compiled into fake `libinkview.so` for hard-float linking |

### Packaging, Build, Tools, Docs & Tests
| File | Size | Lines | Commits | Purpose |
|---|---:|---:|---:|---|
| `CMakeLists.txt` | 1,765 B | 63 | 1 | Builds `betterstats-qt-softfp` and `betterstats-inkview-softfp` |
| `Makefile` | 6,704 B | 132 | 1 | SDK fetch, host tests, Docker builds (`qt`/`hardfp`), ZIP packaging, USB deploy, icon gen |
| `packaging/activate-release` | 702 B | 22 | 1 | Validates staged release manifest & 3 ELFs, atomically swaps `current` |
| `packaging/INSTALL.txt` | 664 B | 16 | 1 | End-user ZIP installation instructions |
| `tools/Dockerfile.hardfp` | 207 B | 7 | 1 | Debian Bookworm image with `gcc-arm-linux-gnueabihf` + `zlib1g-dev` |
| `tools/make_icon.py` | 2,583 B | 74 | 1 | Pillow script generating `betterstats.bmp` and `betterstats_f.bmp` |
| `test/include/sys/inotify.h` | 544 B | 28 | 1 | Pipe-backed stub header for macOS/non-Linux host `test_daemon` compilation |
| `test/test_tracker.c` | 27,823 B | 546 | 2 | Tests tracker sessions, midnight split, flush, recovery, `stats_overall`, `stats_book_progress` |
| `test/test_daemon.c` | 2,718 B | 87 | 1 | Tests daemon fork, PID file creation, SIGTERM stop_daemon |
| `test/test_file_handler_config.c` | 6,223 B | 139 | 1 | Tests `extensions.cfg` parser/patcher for EPUB/FB2/CBZ + KOReader/Plato |
| `test/test_autostart.c` | 7,422 B | 204 | 1 | Tests autostart enable/disable/prepare, backups, partial overrides, malformed configs |
| `test/test_stats_model.c` | 17,462 B | 369 | 3 | Tests cover extraction (EPUB/FB2/CBZ), overall/current/year/month/year_books queries |
| `test/test_sha256.c` | 2,752 B | 88 | 1 | NIST SHA-256 vectors + `bs_sha256_file` + `bs_sha256_check` |
| `test/test_updater.c` | 7,708 B | 225 | 1 | Tests version compare, JSON release parser, mocked download retry, release notes |
| `test/test_launcher.sh` | 3,053 B | 96 | 1 | Tests `activate-release` & `packaging/BetterStats.app` (**currently fails: dispatcher missing**) |
| `README.md` | 10,182 B | 180 | 1 | User documentation (drifted from `daemon.c`/`tracker.c` implementation) |
| `BUILDING.md` | 5,385 B | 152 | 1 | Cross-compilation, packaging, and architecture guide |
| `KOREADER.md` | 3,319 B | 67 | 1 | KOReader coexistence notes & unimplemented future roadmap |
| `LICENSE` | 1,094 B | 22 | 1 | MIT License (2026 Niklas Jülicher) |
| `.gitignore` / `.dockerignore` | 365 B | 25 | 1 | Git and Docker ignore rules |
| `docs/{overview,streak,calendar,year}.png` | 137,641 B | 0 | 1 | README screenshots (now outdated for `Overview` and `Streak` UI changes) |

---

## 2. Missing, Orphaned, Duplicated & Misplaced Files

### Missing Required File (CRITICAL)
- **`packaging/BetterStats.app`**: Referenced by `Makefile:89`, `test/test_launcher.sh:10`, `src/autostart.c:38`, `src/updater.c:663,721`, `qt/src/installer.cpp:15`, and `.gitignore:4` (`!packaging/BetterStats.app`), yet **completely absent** from the repository.

### Orphans / Dead Code Candidates
- `StatsBridge::currentBook()` (`qt/src/stats_bridge.cpp:225`) — exposed as `Q_INVOKABLE`, **never called by any QML file** (`OverviewTab.qml` calls `stats.readingBooks()` instead).
- `bs_load_current_book()` (`src/stats_model.c:1164`) — only called by the orphaned `StatsBridge::currentBook()` and `test/test_stats_model.c`; neither Qt QML nor `inkview/main.c` uses it (`inkview/main.c` calls `bs_load_reading_books()`).
- `stats_book()` (`src/stats_db.c:192`) — backward-compatibility wrapper around `stats_book_progress()`, now unused by production code (no callers left in `src/`, `qt/`, `inkview/`, or `test/`).
- `Dialog3` stub in `inkview/hardfp_stubs.c:10` — never called anywhere in `inkview/main.c`.

### Significant Duplication / Silent Divergence
1. **Entire UI duplicated across two frontends (`qt/qml/*.qml` vs `inkview/main.c`):** All 4 tabs, 4 dialogs, bilingual DE/EN strings, error-code-to-text mappings, formatting functions (`fmtHM` vs `format_time`, `fmtHours` vs `format_hours`), and update flows are written twice in QML/JS and C. Several places have already diverged (see `AUDIT_REPORT.md`).
2. **Database connection & `STATE_SQL` duplicated:** `open_explorer()` is copy-pasted identically in `src/tracker.c:83` and `src/stats_model.c:72`.
3. **Date parsing duplicated:** `parse_date()` is implemented twice independently in `src/stats_db.c:17` and `src/stats_model.c:174`.
4. **Update error message mapping duplicated:** Hardcoded integer switch (`-1..-7`) in `qt/qml/main.qml:350-367` vs enum `switch` in `inkview/main.c:1553-1575`.
5. **Autostart status message matching duplicated:** Exact English string comparisons (`"KOReader association detected"`, `"Another reader is registered"`) in `qt/qml/main.qml:403-432` and `inkview/main.c:1357-1359`.
6. **File reading helpers duplicated:** `read_file()` exists in 3 different incompatible signatures across `src/autostart.c:85`, `src/stats_model.c:663` (`read_plain_file`), and `src/updater.c:390`.

### Misplaced / Vendored / Large Committed Files
- **`qt/third_party/{sqlite3,miniz}.{c,h}`** (10.3 MB total, 278,290 lines) lives inside `qt/` even though it is compiled into the **Qt-free** `BetterStatsInkView` softfp and hardfp binaries (`CMakeLists.txt:54-55`, `Makefile:9`) and `test_stats_model`/`test_updater`. Belongs in top-level `third_party/` or `vendor/`.
- **`qt/src/installer.cpp`** mixes Qt icon/view.json patching with C `autostart.h` wrappers even though `inkview/main.c` calls `autostart.h` directly.
- **`docs/streak.png` and `docs/overview.png`** are stale screenshots from baseline `91a2622` that no longer match the redesigned Overview and Streak tabs.
