# Phase 1B — Connection Map

Updated in place at `5dfa106` + uncommitted working-tree changes (2027-01-02; replaces Audit 5 map at `eccbfe9`).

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

    DAEMON -->|"Read-only + inotify (no -shm) + pidfd + /proc stat/status"| EXPDB
    DAEMON -->|"Check foreground guard"| UIACT["/tmp/beyondstats-ui.active"]
    DAEMON -->|"Write sessions & books (TRUNCATE, sleep-break + 60s ckpt)"| STATSDB
    DAEMON -->|"bs_lockscreen_sync() (portrait, 15m throttle, flock)"| LOCKER["system/resources/<theme>/taskmgr_lock_background.bmp"]
    LOCKER -.->|"iv2sh EVT_CONFIGCHANGED (154) while awake"| TASKMGR["taskmgr.app"]

    QT -->|"bs_ui_set_active(1/0)"| UIACT
    QT -->|"StatsBridge -> stats_model.c (RO preferred)"| STATSDB
    QT -->|"StatsBridge -> stats_model.c (RO)"| EXPDB
    QT -->|"Settings toggle / startup sync"| LOCKER
    QT -->|"Main-thread net check + 12s QThread -> updater.c (10s in-mem)"| GH["GitHub Releases API (Lithexf/BeyondStats)"]

    IV -->|"bs_ui_set_active(1/0)"| UIACT
    IV -->|"stats_model.c (RO preferred)"| STATSDB
    IV -->|"stats_model.c (RO)"| EXPDB
    IV -->|"Settings toggle / startup sync"| LOCKER
    IV -->|"Synchronous -> updater.c (10s in-mem)"| GH
```

## Module Dependency & Layering Table

| Layer | Module | Depends On | Issues / Notes |
|---|---|---|---|
| Launcher | `packaging/BeyondStats.app` | `current`, `releases/<ver>/*`, `system/beyondstats` | Coupled legacy DB+WAL+SHM & `covers/` migration; `app.log` rotation; `BEYONDSTATS_PREPARED=1`; Qt 2-fail/5-min crash guard. `activate-release` deleted |
| Core DB & Daemon | `src/daemon.c`, `src/tracker.c`, `src/stats_db.c`, `src/paths.c`, `src/db_util.h` | `vendor/sqlite3.c`, `bs_validate.c`, `lockscreen.c`, `/proc`, `inotify`, `pidfd_open` | `CLOCK_BOOTTIME` presence + `CLOCK_MONOTONIC` awake-CPU rate filter (uncommitted) + `vcsw` + `wake_anchor` + `/tmp/beyondstats-ui.active` guard; `find_latest_session_row()` & rollback; unified `recovered=0`, `<= today`, `>= 60 s` sessions, `> 10 s` `Read Today`, global pages & 4-bucket rhythm |
| Core Model | `src/stats_model.c` | `stats_db.c`, `tracker.c`, `bs_validate.c`, `db_util.h`, `vendor/miniz.c`, `vendor/sqlite3.c` | **God module (2,932 L):** Adds `bs_load_daily_series()`, `lifetime_hours`, `< 3`-page ETA fallback (uncommitted), hardened KCC/EPUB/CBZ/FB2/gzip cover pipeline (16 MiB cap, normalized-title fallback), `bs_fuzz_cover_parsers()` |
| Core Lock Screen | `src/lockscreen.c` | `daemon.h`, `stats_model.h`, `vendor/stb_image.h`, `vendor/stb_truetype.h`, `vendor/stb_impl.c`, `/dev/fb0`, `iv2sh` | Portrait-only `#808040` chroma-key BMP renderer (`LOCKSCREEN_LAYOUT_REV = 6`), `flock` `lockscreen.lock`, 15-min throttle, `.beyondstats-orig` backup/restore. Hardcodes `/mnt/ext1` at compile time (`AUD-BDP-06`) |
| Core Update Check | `src/updater.c` | `daemon.h`, `bs_validate.c`, `vendor/sqlite3.c`, InkView `dlsym` Wi-Fi APIs | Check-only in-memory JSON fetch (`<= 1 MiB`, 10 s timeout, zero retries, no `NetDisconnect`, no flash temp files, no release-notes code) |
| Core System Setup | `src/autostart.c`, `src/file_handler_config.c`, `src/app_icons.c` | `daemon.h`, `app_icons_data.h`, `vendor/sqlite3.c` | Atomic `view.json` & `extensions.cfg` patchers, KOReader coexistence, guarded `U_betterstats` & `betterstats-handler.app` cleanup |
| Qt Frontend | `qt/src/{main,stats_bridge,inkview_bridge,installer}.cpp`, `qt/qml/*.qml` | Core C libs, firmware Qt 6.8.2 & `com.pocketbook.controls`, `libinkview.so` | English-only; lazy-loaded tabs; asymmetric bento Overview; dual-card Streak (1-month heatmap + 7-day bar graph + `Lifetime reading hours`); lockscreen toggle; `bs_ui_set_active()`; 12 s worker wait with main-thread Wi-Fi check |
| InkView Frontend | `inkview/main.c`, `inkview/hardfp_stubs.c` | Core C libs, `libinkview.so` | **God module (3,072 L):** English-only parity with Qt tabs, lockscreen toggle, `bs_ui_set_active()`, `--daemon`/`--prepare` |
| Isolated Telemetry (`syslog/`) | `syslog/{telemetry,daemon,inkview_main}.c`, `syslog/stats_bridge.cpp`, `syslog/CMakeLists.txt` | Clean `src/*` (except `daemon.c`), `qt/*` (except `stats_bridge.cpp`), `vendor/*` | Completely excluded from main build; **duplicated 3 large files** (`daemon.c`, `inkview_main.c`, `stats_bridge.cpp`); **missing from `Makefile`, `make check`, and `tools/check.sh`** (`AUD-BDP-02`) |

## External Interfaces & Data Flows

| External / IPC Target | Call Sites | Failure / Timeout Handling |
|---|---|---|
| `explorer-3.db` (firmware library, RO) | `tracker.c`, `stats_model.c` (`bs_open_explorer`) | Read-only open, 5000 ms busy timeout; UI displays error banner on failure |
| `beyondstats.db` (app history) | `tracker.c` (RW in daemon; RO preferred in `bs_context_open` with `user_version >= 1` + RW fallback) | TRUNCATE journal, 5000 ms busy timeout, pre-migration backup (`*.premigrate`) |
| `https://api.github.com/repos/Lithexf/BeyondStats/releases/latest` | `src/updater.c:32-33, 464` via `QuickDownloadExt3`/`QuickDownload` | Single-shot 10 s timeout, 1 MiB cap, in-memory parse via SQLite JSON1; zero flash temp files, zero `NetDisconnect` |
| `system/resources/<theme>/taskmgr_lock_background.bmp` | `src/lockscreen.c:336, 1554-1709` | Atomic tmp+rename, `flock` `lockscreen.lock`, FNV-1a signature cache (`lockscreen.cfg`), 15-min throttle, `.beyondstats-orig` backup/restore |
| `/ebrmain/bin/iv2sh` (`EVT_CONFIGCHANGED` = `154`) | `src/lockscreen.c:43, 420-480` | Double-fork non-blocking dispatch strictly while awake; skipped on idle break / suspend |
| `/dev/fb0` (`FBIOGET_VSCREENINFO`) & system/user TTF fonts | `src/lockscreen.c:49, 256, 623-642` | Falls back to UI-saved dimensions (`lockscreen.cfg`) or `758×1024`; falls back to monogram/bitmap if fonts absent; 4 MiB font cap |
| `/tmp/beyondstats-ui.active` | `src/daemon.c:172-202`, `qt/src/stats_bridge.cpp`, `inkview/main.c` | RAM-only (`tmpfs`) PID marker; daemon verifies liveness via `kill(pid, 0)` and unlinks stale markers |
| `system/config/desktop/view.json` & `extensions.cfg` | `src/app_icons.c`, `src/autostart.c`, `src/file_handler_config.c` | One-time backup, atomic write+fsync+rename, schema/marker guards |
| Reboot IPC (`iv_ipc_request(MSG_REBOOT, ...)`) | `qt/src/inkview_bridge.cpp`, `inkview/main.c` | Triggered only after user confirms Restart dialog when disabling Autostart |
| `applications/beyondstats/logs/syslog.jsonl` (`syslog/` only) | `syslog/telemetry.c` | 2 MiB rotation to `syslog.jsonl.old`; strictly absent from main binaries |

## Build / Local Quality Gate / Release Connections

```mermaid
flowchart LR
    MK["Makefile"] -->|"make check"| CHK["tools/check.sh + sh -n + (shellcheck)"]
    MK -->|"make test / test-asan"| TESTS["10 C host suites + test_launcher.sh"]
    MK -->|"make fuzz-smoke (normal + ASan)"| FUZZ["fuzz_smoke (validate, cfg, covers, lockscreen)"]
    MK -->|"make sdk"| TP["third_party/pocketbook-sdk-qt6 (gitignored)"]
    MK -->|"make qt (Docker QT_IMG)"| CM["CMakeLists.txt -> softfp Qt + InkView ELFs"]
    MK -->|"make hardfp (Dockerfile.hardfp)"| HFP["hardfp_stubs.c -> hardfp InkView ELF"]
    TP --> CM
    TP --> HFP
    CM --> PKG["make package -> BeyondStats-<ver>.zip"]
    HFP --> PKG
    SYS["syslog/CMakeLists.txt (unwired from Makefile)"] -->|"manual cmake"| TP
    SDK["sdk/ (committed, 45 files)"] -.->|"UNWIRED / ORPHANED"| MK
```

- **Build wiring gap (`AUD-BDP-01`, `AUD-BDP-02`):** Committed `sdk/` has zero build callers (`Makefile`, `CMakeLists.txt`, and `syslog/CMakeLists.txt` still point exclusively to gitignored `third_party/pocketbook-sdk-qt6`). `syslog/` (`test_telemetry.c`, softfp/hardfp builds, packaging) has zero `Makefile` targets and is skipped by `make check` and `tools/check.sh`.
- **Release naming & freshness (`AUD-BDP-03`):** `Makefile` and `to_install/live/` both use the standardized hyphen scheme (`BeyondStats-f198.zip`), resolving Audit 5's `AUD-303` naming mismatch. However, `to_install/live/` (`f198`) and `to_install/to_syslog/` (`f199-syslog`) predate the uncommitted Run 9 fixes.
