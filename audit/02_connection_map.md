# Phase 1B — Connection Map

Updated in place at `eccbfe9` (2026-12-23; replaces Audit 4 map).

## End-to-End Runtime Topology

```mermaid
flowchart TD
    FW["PocketBook Firmware / Library"] -->|"Tap app icon"| LAUNCH["applications/BeyondStats.app"]
    FW -->|"Open EPUB/FB2/CBZ"| HANDLER["system/bin/beyondstats-handler.app"]
    FW <-->|"Read/Write"| EXPDB[("system/explorer-3/explorer-3.db")]

    LAUNCH -->|"1. Coupled legacy migration (pbreadstats -> beyondstats)"| STATSDB[("system/beyondstats/beyondstats.db")]
    LAUNCH -->|"2. Spawn --daemon"| DAEMON["beyondstats-inkview-* --daemon"]
    LAUNCH -->|"3. Run --prepare (exports BEYONDSTATS_PREPARED=1)"| PREP["beyondstats-inkview-* --prepare"]
    LAUNCH -->|"4a. softfp + crash-guard ok"| QT["beyondstats-qt-softfp"]
    LAUNCH -->|"4b. hardfp or Qt fallback"| IV["beyondstats-inkview-{softfp,hardfp}"]

    HANDLER -->|"Spawn --daemon"| LAUNCH
    HANDLER -->|"exec stock reader"| READER["eink-reader*.app"]

    PREP -->|"bs_icons_install()"| VIEWJSON["system/config/desktop/view.json + icons/*.bmp"]
    PREP -->|"bs_autostart_prepare()"| EXTCFG["system/config/extensions.cfg + handler"]

    DAEMON -->|"Read-only + inotify + /proc scan + exe handoff"| EXPDB
    DAEMON -->|"Write sessions & books (TRUNCATE, sleep-break split)"| STATSDB

    QT -->|"StatsBridge -> stats_model.c (RO preferred)"| STATSDB
    QT -->|"StatsBridge -> stats_model.c (RO)"| EXPDB
    QT -->|"Main-thread prompt + FunctionThread -> updater.c (check-only)"| GH["GitHub Releases API (Lithexf/BeyondStats)"]

    IV -->|"stats_model.c (RO preferred)"| STATSDB
    IV -->|"stats_model.c (RO)"| EXPDB
    IV -->|"Synchronous -> updater.c (check-only)"| GH
```

## Module Dependency & Layering Table

| Layer | Module | Depends On | Issues / Notes |
|---|---|---|---|
| Launcher | `packaging/BeyondStats.app` | `current`, `releases/<ver>/*`, `system/beyondstats` | Coupled legacy DB+WAL+SHM & `covers/` migration; exports `BEYONDSTATS_PREPARED=1`; clean |
| Activator (Unused) | `packaging/activate-release` | `releases/<ver>/{manifest, 3 ELFs}`, `current` | No runtime caller after Wi-Fi OTA removal; still packaged by `Makefile` (AUD-307) |
| Core DB & Daemon | `src/daemon.c`, `src/tracker.c`, `src/stats_db.c`, `src/paths.c`, `src/db_util.h` | `vendor/sqlite3.c`, `bs_validate.c`, `/proc`, `inotify` | `CLOCK_BOOTTIME` + sleep-break sessions + `<= 300 s` logical merge + `>= 60 s` threshold + `stats_book_span_dates()`. **Daemon-restart fallback after sleep break can corrupt Row 1 `end_time` (AUD-301); upgrade handoff PID unlink race untested (AUD-306)** |
| Core Model | `src/stats_model.c` | `stats_db.c`, `tracker.c`, `bs_validate.c`, `db_util.h`, `vendor/miniz.c`, `vendor/sqlite3.c` | **God module (2,369 L):** N+1 fixed; `tracker_open_readonly()` wired; `days_spent` added. Future-date / `recovered` filter asymmetry across Streak/Calendar (AUD-304); dead `bs_load_year_books()` (AUD-307) |
| Core Update Check | `src/updater.c` | `daemon.h`, `bs_validate.c`, `vendor/sqlite3.c`, InkView `dlsym` Wi-Fi APIs | Check-only (no ZIP download/extract/install/restart); supports `f<N>`, `beyondstats-f<N>`, `vM.m.p-fork.<N>`, `vM.m.p`. **Worker-thread `reconnect_network()` on retry + 40 s blocking I/O vs 5 s Qt exit wait (AUD-302)** |
| Core System Setup | `src/autostart.c`, `src/file_handler_config.c`, `src/app_icons.c` | `daemon.h`, `app_icons_data.h`, `vendor/sqlite3.c` | Guarded `view.json` cleanup + conditional `betterstats-handler.app` removal; clean |
| Qt Frontend | `qt/src/{main,stats_bridge,inkview_bridge,installer}.cpp`, `qt/qml/*.qml` | Core C libs, firmware Qt 6.8.2 & `com.pocketbook.controls`, `libinkview.so` | Lazy-loaded tabs, closeable update popup, refreshed `dayDialog`, Completed detail with author + `daysSpent`. **5 s worker wait hazard (AUD-302); duplicated title in Completed detail (AUD-305); dead `releaseNotesDialog` (AUD-307)** |
| InkView Frontend | `inkview/main.c`, `inkview/hardfp_stubs.c` | Core C libs, `libinkview.so` | **God module (2,722 L):** Overview tap target, UTF-8 cover initials, Completed reload stability, and Completed detail with author + `days_spent` fixed. Tight bottom padding on small screens in Completed detail (AUD-305); dead `draw_release_dialog()` (AUD-307) |

## External Interfaces & Data Flows

| External / IPC Target | Call Sites | Failure / Timeout Handling |
|---|---|---|
| `explorer-3.db` (firmware library, RO) | `tracker.c`, `stats_model.c` (`bs_open_explorer`) | Read-only open, 5000 ms busy timeout; UI shows error state on failure |
| `beyondstats.db` (app history) | `tracker.c` (RW in daemon; RO preferred in `bs_context_open` with `user_version >= 1` check + RW fallback) | TRUNCATE journal, 5000 ms busy timeout, pre-migration backup (`*.premigrate`) |
| `https://api.github.com/repos/Lithexf/BeyondStats/releases/latest` | `src/updater.c:34, 659` via `QuickDownloadExt3`/`QuickDownload` | 20 s timeout, 1 retry (`reconnect_network()` off-main-thread hazard, AUD-302), 1 MiB cap; read-only JSON tag check only |
| `system/config/desktop/view.json` | `src/app_icons.c:168-327` | Backup before first write, atomic temp+fsync+rename, schema-guarded cleanup |
| `system/config/extensions.cfg` | `src/autostart.c`, `src/file_handler_config.c` | Backup before first write, atomic `O_EXCL`+fsync+rename, preserves KOReader/other readers |
| Reboot IPC (`iv_ipc_request(MSG_REBOOT, ...)`) | `qt/src/inkview_bridge.cpp:39`, `inkview/main.c:2136` | Triggered only after user confirms Restart dialog when disabling Autostart |

## Build / Local Quality Gate / Release Connections

- **Local quality gate:** `make check` → `sh tools/check.sh` (9 tripwires + hardfp stub check) → `sh -n` → optional `shellcheck` → `make test` → `make test-asan` → `make fuzz-smoke`.
- **Cross-build:** `make sdk` + `make qt` + `make hardfp` + `make package` (Docker in `Makefile`, or rootless `bwrap` against `~/.cache/beyondstats-toolchains/{qt6,bookworm}`).
- **CI:** Intentionally disabled (owner decision D5).
- **Packaging discrepancy (AUD-303):** `Makefile:191` produces `BeyondStats-$(PACKAGE_VERSION).zip` (hyphen), while `to_install/live/` uses `BeyondStats_f75.zip` (underscore) and currently lags `HEAD` by 4 commits (`7fe6641` vs `eccbfe9`).
