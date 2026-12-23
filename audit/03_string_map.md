# Phase 1C — String & Contract Map

Updated in place at `eccbfe9` (2026-12-23; replaces Audit 4 map).

## 1. Environment Variables

| Variable | Read At | Default / Contract | Status / Notes |
|---|---|---|---|
| `BEYONDSTATS_DB` | `src/paths.c:7` | `STATS_DIR "/beyondstats.db"` | Consistent |
| `BEYONDSTATS_EXPLORER_DB` | `src/paths.c:13` | `/mnt/ext1/system/explorer-3/explorer-3.db` | Consistent |
| `BEYONDSTATS_INSTALL_ROOT` | `src/updater.c:51`, `src/autostart.c:139`, `qt/src/installer.cpp:19`, `inkview/main.c:2705,2715`, `packaging/BeyondStats.app:4` | `/mnt/ext1` | Consistent (`STATS_DIR` remains compile-time) |
| `BEYONDSTATS_PREPARED` | `qt/src/installer.cpp:41`, `inkview/main.c:2712` (exported by `packaging/BeyondStats.app:141`) | unset (`"1"` skips duplicate `bs_icons_install()`) | Consistent |
| `BEYONDSTATS_UPDATE_DIR` | `src/updater.c:57` | `STATS_DIR "/update"` | Consistent (stores temporary `latest.<pid>.json` only) |
| `BEYONDSTATS_OTA` | `src/updater.c:266` | unset (`"off"` disables version checks) | Verified in `test_updater.c` |
| `BEYONDSTATS_POLL_SECONDS` | `src/daemon.c:60` | `30` (clamped `1..30`) | Verified in `test_daemon.c` |
| `BEYONDSTATS_READY_FILE` | `qt/src/main.cpp:104`, `packaging/BeyondStats.app:185` | temp file inside `mktemp -d` | Consistent |
| `BEYONDSTATS_BASE` | `packaging/activate-release:4` | `/mnt/ext1/applications/beyondstats` | Script unused in runtime after OTA removal (AUD-307) |
| `BEYONDSTATS_ABI` / `BEYONDSTATS_LOADER_ROOT` / `BEYONDSTATS_NOW` | `packaging/BeyondStats.app:6,7,153` | `auto` / `/` / `date +%s` | Test & override hooks |
| `BEYONDSTATS_APP` / `BEYONDSTATS_USER_EXTENSIONS` / `BEYONDSTATS_SYSTEM_EXTENSIONS` / `BEYONDSTATS_APP_DIRS` / `BEYONDSTATS_FALLBACK_READER` | Generated handler in `src/autostart.c:39-45` | PocketBook paths | Tested in `test_autostart.c` |
| `QT_PLUGIN_PATH` / `QT_QPA_PLATFORM` | `qt/src/main.cpp:27-30` | `/ebrmain/plugins` / `pocketbook2` | Firmware Qt plugin selection |

## 2. Build-Time Defines & Version Strings

| Symbol / Artifact | Value / Location | Status / Notes |
|---|---|---|
| `VERSION` file | `f75` (`VERSION:1`) | Validated at runtime by `test/test_updater.c` |
| Supported GitHub Release tags | `f<N>`, `beyondstats-f<N>`, `vM.m.p-fork.<N>`, `vM.m.p` (`src/updater.c:188-219`) | Numerically ordered (`v1.5.6-fork.59 < f65 < beyondstats-f66 < f75 < f100`) |
| Release ZIP filename | `Makefile:191` builds `BeyondStats-$(PACKAGE_VERSION).zip` (hyphen); `to_install/live/` ships `BeyondStats_f75.zip` (underscore) | Minor naming inconsistency (AUD-303; no longer affects runtime since Wi-Fi downloads were removed) |
| `BEYONDSTATS_RELEASE_NOTES_VERSION` | `src/updater.c:36-47` defaults to `""` | Dead release-notes dialog UI remains in Qt & InkView (AUD-307) |
| `BEYONDSTATS_GITHUB_REPO` | `src/updater.c:30` default `Lithexf/BeyondStats` | Consistent |
| `BS_USE_WAL` | `src/tracker.c`, `src/stats_model.c:1587` | Undefined by default (TRUNCATE); WAL checkpoint on close now present in both |

## 3. Paths, Files & Markers

- **Stats dir:** `/mnt/ext1/system/beyondstats` (`STATS_DIR`), DB `beyondstats.db`, backup `beyondstats.db.premigrate`, cover cache `system/beyondstats/covers/`, log `app.log` / `app.log.old` (rotated at 256 KiB), flags `updates-disabled`, `release-notes-seen`, `autostart-disabled`, `cbz-cover-fix`, `qt-not-ready`, temp check dir `system/beyondstats/update/`.
- **Legacy migration paths:** `system/pbreadstats/{betterstats.db{,-wal,-shm},covers}` → `system/beyondstats/{beyondstats.db{,-wal,-shm},covers}` (`packaging/BeyondStats.app:13-68`, coupled sidecar move).
- **PID files:** `/tmp/beyondstats.pid` (`PIDFILE`), legacy `STATS_DIR/beyondstats.pid` (`LEGACY_PIDFILE`, unlinked on daemon start).
- **Launcher & icons:** `applications/BeyondStats.app`, `applications/beyondstats/{current,activate-release,releases/<ver>/}`, `applications/icons/beyondstats{,_f}.bmp`, desktop ID `U_beyondstats`. Legacy `U_betterstats` cleaned in `src/app_icons.c:275-312` only when `applications/BetterStats.app` is absent (`ENOENT`).
- **Autostart handler:** `system/bin/beyondstats-handler.app`, marker `# BeyondStats autostart v3`, backup `system/config/extensions.cfg.beyondstats-backup`. Legacy `system/bin/betterstats-handler.app` cleaned from `extensions.cfg` and disk only when `BetterStats.app` is absent (`ENOENT`) and file has `# BetterStats`/`# Better Stats` marker (`src/autostart.c:353-364`).
- **Firmware paths (RO):** `/mnt/ext1/system/explorer-3/explorer-3.db`, `/mnt/ext1/system/cover_chache/hashed`, `/mnt/ext1/system/config/global.cfg`, `/ebrmain/config/extensions.cfg`, `/lib/ld-linux-armhf.so.3`.

## 4. Database Schema & SQL Contracts

- **`beyondstats.db` (`src/tracker.c:11-37`):**
  - `sessions(book_id, start_time, end_time, active_seconds, pages_start, pages_end, recovered)` PK `(book_id, start_time)`, index `idx_sessions_end_time`
  - `books(book_id PK, title, author, cover, cpage, npage, completed, completed_ts, last_seen)`, index `idx_books_title`
  - `sessions_archived(...)`, `PRAGMA user_version = 1`
- **Firmware `explorer-3.db` tables queried (RO):** `books_impl(id, title, author)`, `books_settings(bookid, profileid, position, position_ts, cpage, npage, opentime, completed, completed_ts)`, `files(book_id, storageid, fast_hash, folder_id, filename, modification_time)`, `folders(id, name)`.

## 5. Magic Constants & Hardcoded Thresholds

- `POLL_SECONDS = 30`, `SECONDS_PER_PAGE_CAP = 300`, `PRESENCE_GAP_SECONDS = 300`, `MAX_PAGES_PER_TICK = 20`, `DEBOUNCE_SECONDS = 2` (`src/tracker.h:7-28`)
- `MIN_SESSION_SECONDS = 60` (`>= 60 s`), `SESSION_MERGE_GAP_SECONDS = 300` (`<= 300 s`) (`src/stats_db.h:9-13`) — consistently enforced across `stats_overall` and `stats_book_activity`
- `BS_COVER_LIMIT = 8 MiB` (`src/stats_model.c:22`), ZIP compression ratio cap `200x + 65536` (`stats_model.c:586,814,1064`)
- `MAX_JSON_BYTES = 1 MiB`, `MAX_MANIFEST_BYTES = 4096`, `MAX_LOG_BYTES = 256 KiB` (`src/updater.c:40-42`)
- Qt crash-loop guard: `2` failures within `300` seconds (`packaging/BeyondStats.app:166-168`)
- Qt `~StatsBridge()` worker join timeout: `5000 ms` vs updater `20 s * 2` blocking download (`qt/src/stats_bridge.cpp:148`, `src/updater.c:659` — mismatch flagged in AUD-302)

## 6. Rebrand & UI String Consistency

- All Audit 4 German `Better-Stats-Handler` and `docs/KOREADER.md` `Better Stats` leaks are **resolved** and guarded by `tools/check.sh`.
- Completed book detail dialog labels match across Qt (`qt/qml/main.qml:718-738`) and InkView (`inkview/main.c:1389-1409`): `Benötigte Tage` / `Days spent`, `Lesezeit` / `Time spent reading`, `Lesesitzungen` / `Sessions spent reading`.
