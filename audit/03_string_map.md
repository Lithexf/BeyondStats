# Phase 1C — String & Contract Map

Updated in place at `5dfa106` + uncommitted working-tree changes (2027-01-02; replaces Audit 5 map at `eccbfe9`).

## 1. Environment Variables

| Variable | Read At | Default / Contract | Status / Notes |
|---|---|---|---|
| `BEYONDSTATS_DB` | `src/paths.c:7` | `STATS_DIR "/beyondstats.db"` | Consistent |
| `BEYONDSTATS_EXPLORER_DB` | `src/paths.c:13` | `/mnt/ext1/system/explorer-3/explorer-3.db` | Consistent |
| `BEYONDSTATS_INSTALL_ROOT` | `packaging/BeyondStats.app:4`, `src/autostart.c:139`, `src/updater.c:41`, `qt/src/installer.cpp:19`, `inkview/main.c`, `syslog/telemetry.c:26` | `/mnt/ext1` | **Partial mismatch (`AUD-BDP-06`):** `STATS_DIR` (`src/daemon.h:8`), `GLOBAL_CFG_PATH` & `SYSTEM_RESOURCES_DIR` (`src/lockscreen.c:31,34`), `AUTOSTART_DISABLED` (`src/autostart.c:34`), and `updates-disabled` (`src/updater.c:246`) remain compile-time `/mnt/ext1/...` |
| `BEYONDSTATS_PREPARED` | `qt/src/installer.cpp:41`, `inkview/main.c:3061`, `syslog/inkview_main.c:3100` (exported by `packaging/BeyondStats.app:146`) | unset (`"1"` skips duplicate `bs_icons_install()`) | Consistent |
| `BEYONDSTATS_OTA` | `src/updater.c:251`, `qt/src/stats_bridge.cpp:459`, `syslog/stats_bridge.cpp:500` | unset (`"off"` disables version checks) | Consistent |
| `BEYONDSTATS_POLL_SECONDS` | `src/daemon.c:75`, `syslog/daemon.c:76` | `30` (clamped `1..30`) | Consistent |
| `BEYONDSTATS_IDLE_SECONDS` | `src/daemon.c:89`, `syslog/daemon.c:90` | `PRESENCE_GAP_SECONDS` (`300`) | New test override hook; consistent |
| `BEYONDSTATS_READY_FILE` | `qt/src/main.cpp:102`, `packaging/BeyondStats.app:190` | temp file inside `mktemp -d` | Consistent |
| `BEYONDSTATS_ABI` / `BEYONDSTATS_LOADER_ROOT` / `BEYONDSTATS_NOW` | `packaging/BeyondStats.app:6,7,158` | `auto` / `/` / `date +%s` | Test & override hooks |
| `BEYONDSTATS_SYSLOG_DIR` | `syslog/telemetry.c:37,58` | `<install_root>/applications/beyondstats/logs` | Isolated to `syslog/` variant |
| `BEYONDSTATS_APP` / `BEYONDSTATS_USER_EXTENSIONS` / `BEYONDSTATS_SYSTEM_EXTENSIONS` / `BEYONDSTATS_APP_DIRS` / `BEYONDSTATS_FALLBACK_READER` | Generated handler in `src/autostart.c:41-45` | PocketBook paths | Tested in `test_autostart.c` |
| `QT_PLUGIN_PATH` / `QT_QPA_PLATFORM` | `qt/src/main.cpp:27-30` | `/ebrmain/plugins` / `pocketbook2` | Firmware Qt plugin selection |

*Removed since Audit 5:* `BEYONDSTATS_UPDATE_DIR` (updater now parses JSON in memory), `BEYONDSTATS_BASE` (`packaging/activate-release` deleted).

## 2. Build-Time Defines & Version Strings

| Symbol / Artifact | Value / Location | Status / Notes |
|---|---|---|
| `VERSION` file | `f198` (`VERSION:1`) | Validated by `test/test_updater.c`; matches `to_install/live/beyondstats/current` (`f198`); `to_install/to_syslog/` uses `f199` |
| Supported GitHub Release tags | `f<N>`, `beyondstats-f<N>`, `vM.m.p-fork.<N>`, `vM.m.p` (`src/updater.c`) | Numerically ordered |
| Release ZIP filename | `BeyondStats-$(PACKAGE_VERSION).zip` (`Makefile:198,216`) | Standardized hyphen format matching `to_install/live/BeyondStats-f198.zip` (Audit 5 `AUD-303` resolved) |
| `BEYONDSTATS_GITHUB_REPO` | `src/updater.c:29` default `Lithexf/BeyondStats` | Consistent |
| `BEYONDSTATS_SYSLOG` | `syslog/CMakeLists.txt:53,86` (`=1`) | Never defined in root `CMakeLists.txt` or `Makefile` |
| `BEYONDSTATS_FUZZ_HOOKS` | `Makefile:145`, `src/stats_model.h:143`, `src/lockscreen.h:75` | Exposes in-memory cover & lockscreen fuzz entry points only for `fuzz-smoke` |
| `BS_USE_WAL` | `src/tracker.c`, `src/stats_model.c` | Undefined by default (TRUNCATE) |

*Removed since Audit 5:* `BEYONDSTATS_RELEASE_NOTES_VERSION` and release-notes UI strings (`5e759e9`).

## 3. Paths, Files & Markers

- **Stats dir (`STATS_DIR` = `/mnt/ext1/system/beyondstats`):** `beyondstats.db`, `beyondstats.db.premigrate`, `covers/` (`COVER_CACHE_DIR`), `app.log` / `app.log.old` (rotated at 256 KiB), `updates-disabled`, `autostart-disabled`, `cbz-cover-fix`, `qt-not-ready`, `lockscreen.cfg` (enabled flag, saved screen W×H, persisted `last_sig`), `lockscreen.lock` (`flock` cross-process lock). *Removed:* `release-notes-seen`, `update/` temp directory.
- **Runtime RAM markers (`/tmp`):** `/tmp/beyondstats.pid` (`PIDFILE`), `/tmp/beyondstats-ui.active` (`UI_ACTIVE_FILE` — foreground UI guard PID file, liveness-checked with `kill(pid, 0)`). Legacy `STATS_DIR/beyondstats.pid` (`LEGACY_PIDFILE`) unlinked on daemon start.
- **Lock screen output (`src/lockscreen.c:336-339`):** `/mnt/ext1/system/resources/<theme>/taskmgr_lock_background.bmp` (portrait-only as of `LOCKSCREEN_LAYOUT_REV = 6`, chroma-key `#808040` / RGB `128,128,64`, backup `.beyondstats-orig`; leftover `taskmgr_lock_background_landscape.bmp` cleaned on upgrade/unload).
- **Legacy migration paths:** `system/pbreadstats/{betterstats.db{,-wal,-shm},covers}` → `system/beyondstats/{beyondstats.db{,-wal,-shm},covers}` (`packaging/BeyondStats.app:13-73`).
- **Launcher, icons & autostart:** `applications/BeyondStats.app`, `applications/beyondstats/{current,releases/<ver>/}`, `applications/icons/beyondstats{,_f}.bmp`, desktop ID `U_beyondstats` (guarded cleanup of `U_betterstats` when `BetterStats.app` `ENOENT`), `system/bin/beyondstats-handler.app` (`# BeyondStats autostart v3`, backup `extensions.cfg.beyondstats-backup`, guarded cleanup of `betterstats-handler.app`).
- **Firmware paths (RO):** `/mnt/ext1/system/explorer-3/explorer-3.db`, `/mnt/ext1/system/cover_chache/hashed`, `/mnt/ext1/system/config/global.cfg`, `/ebrmain/config/extensions.cfg`, `/ebrmain/bin/iv2sh`, `/ebrmain/fonts/Roboto-{Bold,Regular}.ttf`, `/mnt/ext1/system/fonts/Roboto-{Bold,Regular}.ttf`, `/dev/fb0`, `/lib/ld-linux-armhf.so.3`.
- **Syslog output (`syslog/` only):** `<install_root>/applications/beyondstats/logs/syslog.jsonl` (rotates to `syslog.jsonl.old` at 2 MiB).

## 4. Database Schema & SQL Contracts

- **`beyondstats.db` (`src/tracker.c:9-37`):**
  - `sessions(book_id, start_time, end_time, active_seconds, pages_start, pages_end, recovered)` PK `(book_id, start_time)`, index `idx_sessions_end_time`
  - `books(book_id PK, title, author, cover, cpage, npage, completed, completed_ts, last_seen)`, index `idx_books_title`
  - `sessions_archived(...)`, `PRAGMA user_version = 1`
- **Unified SQL filter contracts (`src/stats_db.c`, `src/stats_model.c`):**
  - `recovered = 0` and `<= date('now','localtime')` applied consistently across `stats_overall()`, `stats_book_progress()`, `stats_book_activity()`, `bs_load_year()`, `bs_load_month()`, and `bs_load_daily_series()`.
  - Qualifying logical sessions: `>= 60 s` (`MIN_SESSION_SECONDS`), merging rows separated by `<= 300 s` (`SESSION_MERGE_GAP_SECONDS`).
  - `Read Today` (`today_secs` & per-book `today_seconds`): `recovered = 0 AND active_seconds > 10` (`src/stats_db.c:134, 324`).
- **Firmware `explorer-3.db` tables queried (RO):** `books_impl(id, title, author)`, `books_settings(bookid, profileid, position, position_ts, cpage, npage, opentime, completed, completed_ts)`, `files(book_id, storageid, fast_hash, folder_id, filename, modification_time)`, `folders(id, name)`.

## 5. Magic Constants & Hardcoded Thresholds

- **Tracker & Daemon:** `POLL_SECONDS = 30`, `SECONDS_PER_PAGE_CAP = PRESENCE_GAP_SECONDS = 300`, `MAX_PAGES_PER_TICK = 20`, `DEBOUNCE_SECONDS = 2` (`src/tracker.h:7-28`); `ACTIVITY_FLUSH_SECONDS = 60` (`src/tracker.c:793`); `ACTIVE_SAMPLE_SECONDS = 1`, `READER_ACTIVITY_JIFFIES = 1`, `READER_ACTIVITY_VCSW = 4`, `READER_RESUME_VCSW = 8`, `READER_WAKE_VCSW = 24` (`src/daemon.c:281-285`); awake-CPU rate filter `cpu_delta * 3 >= awake_dt || (susp_dt > 3 && awake_dt <= 12)` (uncommitted `src/daemon.c:925-926`).
- **Stats & Covers:** `MIN_SESSION_SECONDS = 60`, `SESSION_MERGE_GAP_SECONDS = 300` (`src/stats_db.h:9,13`); `Read Today` threshold `> 10 s` (`src/stats_db.c:134,324`); `< 3` tracked-page ETA fallback (`tracked_pages < 3`, uncommitted `src/stats_model.c:2171`); `BS_COVER_LIMIT = 16 MiB` (`src/stats_model.c:22`, matching `MAX_COVER_FILE_BYTES = 16 MiB` in `src/lockscreen.c:56`); ZIP ratio cap `200x + 65536` (`src/stats_model.c:595,987,1450`); `BS_DAILY_SERIES_MAX = 31` (`src/stats_model.h:94`).
- **Lock Screen:** `LOCKSCREEN_LAYOUT_REV = 6u` (`src/lockscreen.c:1520`), `LOCKSCREEN_MIN_THROTTLE_SEC = 900` (15 min, `src/lockscreen.c:60`), `MAX_FONT_FILE_BYTES = 4 MiB` (`src/lockscreen.c:57`), `DEFAULT_SCREEN_W/H = 758×1024`, `MIN/MAX_SCREEN_DIM = 200..4096`, `PB_TRANSPARENT = 0x80, 0x80, 0x40` (`src/lockscreen.c:52-66`).
- **Updater & Launcher:** `CHECK_TIMEOUT_SECS = 10`, `MAX_JSON_BYTES = 1 MiB`, `MAX_LOG_BYTES = 256 KiB` (`src/updater.c:35-37`); Qt `~StatsBridge()` join timeout `12000 ms` (`qt/src/stats_bridge.cpp:183` — safely exceeds 10 s check); Qt crash-loop guard `2` failures within `300 s` (`packaging/BeyondStats.app:171-173`).

## 6. UI, Branding, Documentation & Privacy String Consistency

- **English-only UI:** All German strings and language-switching logic were removed in `f157` (`9827281`); verified zero German strings in `to_install/live/` ARM binaries.
- **Documentation contract drifts (`AUD-BDP-04`):** `docs/BUILDING.md:168` still describes `Tr` as DE/EN; `syslog/README.md:5` still points to `BeyondStats-f116-syslog.zip`; `README.md:126,153-154` & `FORK_CHANGES.md:19` omit `stb_image`/`stb_truetype` from `vendor/` & Credits; `docs/BUILDING.md:38,142` vs `README.md:127` disagree on `third_party/` vs `sdk/`.
- **Privacy / local path scan:** Zero personal usernames or host filesystem paths found across all tracked source, docs, `repomix-output.xml`, `syslog/device_logs/` (including untracked `run-09`), and `to_install/` text files.
