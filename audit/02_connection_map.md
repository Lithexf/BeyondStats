# Phase 1B — Connection Map

Updated in place at `65078f3` (2026-12-23; replaces Audit 3 map).

## End-to-End Runtime Topology

```mermaid
flowchart TD
    FW["PocketBook Firmware / Library"] -->|"Tap app icon"| LAUNCH["applications/BeyondStats.app"]
    FW -->|"Open EPUB/FB2/CBZ"| HANDLER["system/bin/beyondstats-handler.app"]
    FW <-->|"Read/Write"| EXPDB[("system/explorer-3/explorer-3.db")]

    LAUNCH -->|"1. Legacy migration (pbreadstats -> beyondstats)"| STATSDB[("system/beyondstats/beyondstats.db")]
    LAUNCH -->|"2. Spawn --daemon"| DAEMON["beyondstats-inkview-* --daemon"]
    LAUNCH -->|"3. Run --prepare"| PREP["beyondstats-inkview-* --prepare"]
    LAUNCH -->|"4a. softfp + crash-guard ok"| QT["beyondstats-qt-softfp"]
    LAUNCH -->|"4b. hardfp or Qt fallback"| IV["beyondstats-inkview-{softfp,hardfp}"]

    HANDLER -->|"Spawn --daemon"| LAUNCH
    HANDLER -->|"exec stock reader"| READER["eink-reader*.app"]

    PREP -->|"bs_icons_install()"| VIEWJSON["system/config/desktop/view.json + icons/*.bmp"]
    PREP -->|"bs_autostart_prepare()"| EXTCFG["system/config/extensions.cfg + handler"]

    DAEMON -->|"Read-only + inotify + /proc scan"| EXPDB
    DAEMON -->|"Write sessions & books (TRUNCATE)"| STATSDB

    QT -->|"ensureRegistered() [duplicate]"| VIEWJSON
    QT -->|"StatsBridge -> stats_model.c"| STATSDB
    QT -->|"StatsBridge -> stats_model.c (RO)"| EXPDB
    QT -->|"FunctionThread -> updater.c"| GH["GitHub Releases API (Lithexf/BeyondStats)"]

    IV -->|"bs_icons_install() [duplicate]"| VIEWJSON
    IV -->|"stats_model.c"| STATSDB
    IV -->|"stats_model.c (RO)"| EXPDB
    IV -->|"Synchronous -> updater.c"| GH

    GH -->|"BROKEN: tag/version/asset mismatch (AUD-201)"| ACT["applications/beyondstats/activate-release"]
    ACT -->|"Atomic rename"| CUR["applications/beyondstats/current"]
```

## Module Dependency & Layering Table

| Layer | Module | Depends On | Issues / Notes |
|---|---|---|---|
| Launcher | `packaging/BeyondStats.app` | `current`, `releases/<ver>/*`, `system/beyondstats` | Legacy recovery can copy orphaned `-wal`/`-shm` onto existing `beyondstats.db` (AUD-203); never reads `previous` pointer (AUD-104); runs `--prepare` then UI calls `bs_icons_install()` again (AUD-212) |
| Activator | `packaging/activate-release` | `releases/<ver>/{manifest, 3 ELFs}`, `current` | Atomic temp+sync+rename; clean |
| Core DB & Daemon | `src/daemon.c`, `src/tracker.c`, `src/stats_db.c`, `src/paths.c`, `src/db_util.h` | `vendor/sqlite3.c`, `/proc`, `inotify` | Clean separation; `CLOCK_BOOTTIME` restored (`50e179e`); `tracker_open_readonly()` unused in production |
| Core Model | `src/stats_model.c` | `stats_db.c`, `tracker.c`, `bs_validate.c`, `db_util.h`, `vendor/miniz.c`, `vendor/sqlite3.c` | **God module (2,305 L):** mixes SQL analytics, cover extraction (ZIP/XML/gzip/base64), and filesystem caching; severe N+1 + per-book `explorer-3.db` reopen on Streak/Completed (AUD-116) |
| Core OTA | `src/updater.c`, `src/sha256.c` | `daemon.h`, `vendor/miniz.c`, `vendor/sqlite3.c`, InkView `dlsym` Wi-Fi APIs, `activate-release` | **Broken version/tag/asset contract with `f65`/`beyondstats-f66` (AUD-201)**; `bs_update_verify_signature()` no-op (AUD-105); `sleep(2)` restart (AUD-104) |
| Core System Setup | `src/autostart.c`, `src/file_handler_config.c`, `src/app_icons.c` | `daemon.h`, `app_icons_data.h`, `vendor/sqlite3.c` | `app_icons.c` `clean_sql` breaks on missing/empty/malformed `view.groups` (AUD-202); legacy `betterstats-handler.app` triggers `BS_READER_OTHER` (AUD-112) |
| Unused Foundations | `src/bs_log.c`, `src/bs_time.c`, `src/bs_check.h` | `daemon.h` / `sqlite3.h` | Linked into all 3 binaries with zero production callers (AUD-108) |
| Qt Frontend | `qt/src/{main,stats_bridge,inkview_bridge,installer}.cpp`, `qt/qml/*.qml` | Core C libs, firmware Qt 6.8.2 & `com.pocketbook.controls`, `libinkview.so` | Eager 4-tab startup loads before `BEYONDSTATS_READY_FILE` (AUD-204); unjoined OTA `FunctionThread` on exit & `NetConnect2` from worker thread (AUD-208); `dayDialog` not refreshed on `dataChanged` |
| InkView Frontend | `inkview/main.c`, `inkview/hardfp_stubs.c` | Core C libs, `libinkview.so` | **God module (2,705 L):** Overview tap hit-test drifted 12 dp (AUD-205); Completed dialog index shifts on live reload (AUD-206); UTF-8 initial truncation (AUD-209) |

## External Interfaces & Data Flows

| External / IPC Target | Call Sites | Failure / Timeout Handling |
|---|---|---|
| `explorer-3.db` (firmware library, RO) | `tracker.c`, `stats_model.c` (`bs_open_explorer`) | Read-only open, 5000 ms busy timeout; UI degrades or shows error on missing/corrupt DB |
| `beyondstats.db` (app history, RW) | `tracker.c` (daemon + `bs_context_open`) | TRUNCATE journal, 5000 ms busy timeout, pre-migration backup (`*.premigrate`); UI opens RW instead of RO |
| `https://api.github.com/repos/Lithexf/BeyondStats/releases/latest` | `src/updater.c:39,697` via `QuickDownloadExt3`/`QuickDownload` | 20 s timeout, 1 retry + Wi-Fi reconnect, 1 MiB cap; **rejects `f65`/`beyondstats-f66` tags (AUD-201)** |
| `https://github.com/Lithexf/BeyondStats/releases/download/<v>/BeyondStats-<v>.zip` | `src/updater.c:41,460,1057` | 60 s timeout, 1 retry, 64 MiB cap, size + GitHub SHA-256 + `SHA256SUMS` + `SCRIPTS.SHA256`; **fails against `BeyondStats_f65.zip` (AUD-201)** |
| `system/config/desktop/view.json` | `src/app_icons.c:168-320` | Backup before first write, atomic temp+fsync+rename; **SQL bug when `groups` missing/malformed (AUD-202)** |
| `system/config/extensions.cfg` | `src/autostart.c`, `src/file_handler_config.c` | Backup before first write, atomic `O_EXCL`+fsync+rename, preserves KOReader/other readers |
| Reboot IPC (`iv_ipc_request(MSG_REBOOT, ...)`) | `qt/src/inkview_bridge.cpp:39`, `inkview/main.c:2126` | Triggered only after user confirms Restart dialog when disabling Autostart |

## Build / CI / Release Pipeline Connections

- **Local build:** `Makefile` → `make sdk` (sparse clone pinned `pocketbook-sdk-qt6` commit `754e436`) → `make qt` (pinned `ghcr.io/fstanis/pocketbook-sdk-qt6-builder@sha256:...` → `CMakeLists.txt`) + `make hardfp` (`tools/check_hardfp_symbols.sh` + pinned `debian:bookworm-slim` armhf cross-gcc) → `make package` (produces `build-package/BeyondStats-$(PACKAGE_VERSION).zip`).
- **CI:** **NONE** — `.github/workflows/ci.yml` was removed in `6a635dd`.
- **Release pipeline drift:** `VERSION` (`f65`) → `Makefile` builds `BeyondStats-f65.zip` (hyphen) → manually renamed in `1cd4f3d` to `to_install/live/BeyondStats_f65.zip` (underscore) → attached to GitHub Draft Release tagged `beyondstats-f66` — incompatible with `src/updater.c` at every link (AUD-201).
