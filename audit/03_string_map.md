# Phase 1C — String & Contract Map

Updated in place at `65078f3` (2026-12-23; replaces Audit 3 map).

## 1. Environment Variables

| Variable | Read At | Default / Contract | Status / Notes |
|---|---|---|---|
| `BEYONDSTATS_DB` | `src/paths.c:7` | `STATS_DIR "/beyondstats.db"` | Consistent |
| `BEYONDSTATS_EXPLORER_DB` | `src/paths.c:13` | `/mnt/ext1/system/explorer-3/explorer-3.db` | Consistent |
| `BEYONDSTATS_INSTALL_ROOT` | `src/updater.c:81`, `qt/src/installer.cpp:17`, `inkview/main.c:2689,2698`, `packaging/BeyondStats.app:4` | `/mnt/ext1` | Consistent; note `STATS_DIR` is compile-time, not derived from `BEYONDSTATS_INSTALL_ROOT` |
| `BEYONDSTATS_UPDATE_DIR` | `src/updater.c:87` | `STATS_DIR "/update"` | Consistent |
| `BEYONDSTATS_OTA` | `src/updater.c:255` | unset (`"off"` disables OTA) | Verified in `test_updater.c` |
| `BEYONDSTATS_POLL_SECONDS` | `src/daemon.c:60` | `30` (clamped `1..30`) | Verified in `test_daemon.c` |
| `BEYONDSTATS_READY_FILE` | `qt/src/main.cpp:104`, `packaging/BeyondStats.app:157` | temp file inside `mktemp -d` | Consistent |
| `BEYONDSTATS_BASE` | `packaging/activate-release:4`, `src/updater.c:952` | `/mnt/ext1/applications/beyondstats` | Consistent |
| `BEYONDSTATS_ABI` / `BEYONDSTATS_LOADER_ROOT` / `BEYONDSTATS_NOW` | `packaging/BeyondStats.app:6,7,125` | `auto` / `/` / `date +%s` | Test & override hooks |
| `BEYONDSTATS_APP` / `BEYONDSTATS_USER_EXTENSIONS` / `BEYONDSTATS_SYSTEM_EXTENSIONS` / `BEYONDSTATS_APP_DIRS` / `BEYONDSTATS_FALLBACK_READER` | Generated handler in `src/autostart.c:39-43` | PocketBook paths | Tested in `test_autostart.c` |
| `QT_PLUGIN_PATH` / `QT_QPA_PLATFORM` | `qt/src/main.cpp:27-30` | `/ebrmain/plugins` / `pocketbook2` | Firmware Qt plugin selection |

## 2. Build-Time Defines & Version Strings (MISMATCHES FLAGGED)

| Symbol / Artifact | Value / Location | Mismatch / Defect |
|---|---|---|
| `VERSION` file | `f65` (`VERSION:1`) | Rejected by `src/updater.c:parse_version()` (AUD-201) |
| GitHub Release tag | `beyondstats-f66` (`git tag`, `docs/HANDOVER.md:16`) & `beyondstats-f59` | Does NOT match `VERSION` (`f65`) and rejected by `parse_version()` (AUD-201) |
| Release ZIP filename | `Makefile:177` builds `BeyondStats-$(PACKAGE_VERSION).zip` (`BeyondStats-f65.zip`); `to_install/live/` & Draft Release ship `BeyondStats_f65.zip` | **3-way mismatch:** underscore (`BeyondStats_f65.zip`) vs Makefile hyphen (`BeyondStats-f65.zip`) vs updater expectation (`BeyondStats-<tag>.zip` = `BeyondStats-beyondstats-f66.zip`) (AUD-201) |
| `BEYONDSTATS_VERSION` (CMake) | `CMakeLists.txt:4` reads `VERSION` | **Unused variable** — never passed via `target_compile_definitions` (AUD-210) |
| `BEYONDSTATS_RELEASE_NOTES_VERSION` | `src/updater.c:43-44` defaults to `""`; removed from `Makefile`/`CMakeLists.txt` | `src/updater.c:54-61` still embeds hardcoded `1.3.2` notes; `test/test_updater.c:548-582` is dead `#ifdef` code (AUD-106, AUD-211) |
| `BEYONDSTATS_GITHUB_REPO` | `src/updater.c:35` default `Lithexf/BeyondStats` | Consistent |
| `BS_USE_WAL` | `src/tracker.c:102,174,272` (undefined by default -> TRUNCATE) | `src/stats_model.c:1560` omits WAL checkpoint on close (AUD-212) |

## 3. Paths, Files & Markers

- **Stats dir:** `/mnt/ext1/system/beyondstats` (`STATS_DIR`), DB `beyondstats.db`, backup `beyondstats.db.premigrate`, cover cache `system/beyondstats/covers/`, log `app.log` / `app.log.old` (rotated at 256 KiB), flags `updates-disabled`, `release-notes-seen`, `autostart-disabled`, `cbz-cover-fix`, `qt-not-ready`, OTA staging `system/beyondstats/update/`.
- **Legacy migration paths:** `system/pbreadstats/betterstats.db{,-wal,-shm}` → `system/beyondstats/beyondstats.db{,-wal,-shm}` (`packaging/BeyondStats.app:12-42`). **Bug:** recovery loop can move `-wal`/`-shm` when `beyondstats.db` already exists (AUD-203).
- **PID files:** `/tmp/beyondstats.pid` (`PIDFILE`), legacy `STATS_DIR/beyondstats.pid` (`LEGACY_PIDFILE`, unlinked on daemon start).
- **Launcher & icons:** `applications/BeyondStats.app`, `applications/beyondstats/{current,previous,activate-release,releases/<ver>/}`, `applications/icons/beyondstats{,_f}.bmp`, desktop ID `U_beyondstats`. Legacy `U_betterstats` cleaned in `src/app_icons.c:275-305` only when `applications/BetterStats.app` is absent (SQL bug on missing/malformed `groups`, AUD-202).
- **Autostart handler:** `system/bin/beyondstats-handler.app`, marker `# BeyondStats autostart v3`, backup `system/config/extensions.cfg.beyondstats-backup`. Legacy `betterstats-handler.app` is never cleaned and triggers `BS_READER_OTHER` (AUD-112).
- **Firmware paths (RO):** `/mnt/ext1/system/explorer-3/explorer-3.db`, `/mnt/ext1/system/cover_chache/hashed` (firmware's actual spelling `cover_chache`), `/mnt/ext1/system/config/global.cfg`, `/ebrmain/config/extensions.cfg`, `/lib/ld-linux-armhf.so.3`.

## 4. Database Schema & SQL Contracts

- **`beyondstats.db` (`src/tracker.c:11-37`):**
  - `sessions(book_id, start_time, end_time, active_seconds, pages_start, pages_end, recovered)` PK `(book_id, start_time)`, index `idx_sessions_end_time`
  - `books(book_id PK, title, author, cover, cpage, npage, completed, completed_ts, last_seen)`, index `idx_books_title`
  - `sessions_archived(...)` (same columns as `sessions`)
  - `PRAGMA user_version = 1`
- **Firmware `explorer-3.db` tables queried (RO):** `books_impl(id, title, author)`, `books_settings(bookid, profileid, position, position_ts, cpage, npage, opentime, completed, completed_ts)`, `files(book_id, storageid, fast_hash, folder_id, filename, modification_time)`, `folders(id, name)`.

## 5. Magic Constants & Hardcoded Thresholds

- `POLL_SECONDS = 30`, `SECONDS_PER_PAGE_CAP = 300`, `PRESENCE_GAP_SECONDS = 300`, `MAX_PAGES_PER_TICK = 20`, `DEBOUNCE_SECONDS = 2` (`src/tracker.h:7-28`)
- `MIN_SESSION_SECONDS = 60` (`src/stats_db.h:9`) — applied to `avg_session_min` and `stats_overall.session_count`, **NOT** to `stats_book_activity.session_count` (AUD-207)
- `BS_COVER_LIMIT = 8 MiB` (`src/stats_model.c:21`), ZIP compression ratio cap `200x + 65536` (`stats_model.c:585,813,1063`)
- `MAX_JSON_BYTES = 1 MiB`, `MAX_UPDATE_ZIP_BYTES = 64 MiB`, `MAX_LOG_BYTES = 256 KiB` (`src/updater.c:47-50`)
- Qt crash-loop guard: `2` failures within `300` seconds (`packaging/BeyondStats.app:138-140`)
- `DEVICE ?= /Volumes/PB710` (`Makefile:18`, macOS default; overridable)

## 6. Rebrand & UI String Inconsistencies Flagged

- `qt/qml/main.qml:504` & `inkview/main.c:1622`: German text still reads `"Der Better-Stats-Handler ist zusätzlich vor dem Stock-Reader installiert."` (should be `BeyondStats-Handler`, AUD-211).
- `docs/KOREADER.md:56`: still says `"the next Better Stats launch"` (AUD-211).
- `README.md:116`: layout tree still points to `beyondstats-v1.5.6-fork.59/` instead of `live/` (AUD-211).
- `docs/HANDOVER.md:4,189,404,476`: retains personal path `C:\Users\marti\Desktop\programming\ebook` and outdated `v1.5.6-fork.59` current-state section (AUD-211).
