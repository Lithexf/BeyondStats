# Phase 0 — Project Understanding

**Repository:** `https://github.com/Lithexf/BeyondStats` (fork of `nikljuel/better-stats` v1.4.5, baseline `91a2622`)  
**Audited commit:** `5dfa1063115d9057223455af315267af8eb9a6c1` (`main`, 201 total commits, 2027-01-01) **+ uncommitted working-tree changes** (2027-01-02)  
**Audit:** 6 (2027-01-02). Prior: `AUDIT_REPORT.md` .. `AUDIT_REPORT_5.md` + `AUDIT_5_CLOSURE.md`. Mode: strictly read-only on codebase; only `audit/` written.

## Uncommitted Working-Tree State (2027-01-02)

Six tracked files are modified (`+250 / -16` lines) and one diagnostic log file is untracked:
- `src/daemon.c` (`+47/-2`) & `syslog/daemon.c` (`+42/-2`): adds `CLOCK_MONOTONIC` `awake_clock_seconds()` and an awake-CPU rate filter (`cpu_delta * 3 >= awake_dt || (susp_dt > 3 && awake_dt <= 12)`) to reject `eink-reader`'s idle awake heartbeat (`~1` jiffy every `7–9` awake s with `0` suspend, root-caused in Run 9).
- `src/stats_model.c` (`+12/-4`): adds a `< 3` tracked-page guard (`!completed && tracked_pages < 3 && fallback_pages_per_min > 0.0`) so newly started books use the all-books fallback pace for `left_seconds` / `prior_seconds` instead of exploding to 200+ hour estimates from 1 slow opening page.
- `test/test_daemon.c` (`+118/-2`) & `test/test_stats_model.c` (`+35/-0`): regression tests for the awake-CPU idle heartbeat filter and the `< 3`-page ETA fallback.
- `syslog/device_logs/README.md` (`+1/-1`) & untracked `syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl`: archives PB619 Run 9 metrics and raw 2,026-line JSONL log.

## Overview

BeyondStats is a PocketBook e-reader reading statistics app (English-only UI as of `f157`; no account, cloud, or telemetry in the main build). It reads the firmware library database (`/mnt/ext1/system/explorer-3/explorer-3.db`) read-only, persists its own SQLite history in `/mnt/ext1/system/beyondstats/beyondstats.db` (TRUNCATE journal mode by default; WAL opt-in via `-DBS_USE_WAL`), renders four tabs (**Overview**, **Streak**, **Calendar**, **Completed**) through either a soft-float Qt 6.8.2/QML frontend or a Qt-free InkView frontend (soft-float fallback and hard-float PB1030/RK3566), and optionally generates a portrait-only bottom-aligned transparent e-ink lock screen reading card (`src/lockscreen.c`, `#808040` chroma-key, `taskmgr_lock_background.bmp`).

A POSIX shell dispatcher (`packaging/BeyondStats.app`) migrates legacy `system/pbreadstats` data (coupled DB+WAL+SHM move + `covers/` recovery), rotates `app.log`, spawns the singleton background daemon (`--daemon`, with automatic upgrade handoff via `/proc/<pid>/exe`, `flock` PIDfile, `inotify` + `pidfd_open` + `/proc/<pid>/{stat,status}` buffered page-turn tracking, `/tmp/beyondstats-ui.active` foreground UI guard, and portrait lock-screen sync), runs `--prepare` (autostart + launcher icons, exporting `BEYONDSTATS_PREPARED=1`), detects ABI via `/lib/ld-linux-armhf.so.3`, and runs Qt (with a 2-failure/5-minute crash-loop guard) or InkView. Optional autostart installs `system/bin/beyondstats-handler.app` before the stock `eink-reader*.app` for EPUB, FB2, and CBZ, and cleans up legacy `betterstats-handler.app` once `BetterStats.app` is deleted. Network access is strictly a check-only in-memory HTTPS GET to GitHub Releases (`Lithexf/BeyondStats`, 10 s timeout, no Wi-Fi downloads/installs/release-notes). An isolated diagnostic telemetry variant lives under `syslog/` and `to_install/to_syslog/` (never compiled into the main build).

## Version, Packaging & Git History

- **Current `VERSION`:** `f198` (`BeyondStats-f198`, hyphen scheme). `to_install/live/` holds `BeyondStats-f198.zip` (built at `dc5cdb9`, verified zero telemetry & zero German strings); `to_install/to_syslog/` holds `BeyondStats-f199-syslog.zip` (built at `1fd27b9`). Neither bundle includes the uncommitted Run 9 working-tree changes yet.
- **Commits:** 201 total (197 `Lithexf`, 3 `OGBLYNZ`, 1 `Niklas Jülicher`). **121 commits since Audit 5** (`eccbfe9` → `5dfa106`, 2026-12-23 → 2027-01-01): 0 reverts, 0 WIP/temp commits, 196/201 conventional commits.
- **Distinct development eras since Audit 5 (`eccbfe9` → `5dfa106`):**
  1. **Audit 5 closure & `f90` release (2026-12-23, 19 commits):** Fixed `AUD-301`..`AUD-307` and `AUD-106` (`find_latest_session_row()`, 10 s single-shot in-memory updater, unified `recovered=0` + `<= today` filters, `BeyondStats-fXY` hyphen naming, removed `activate-release` and release-notes UI, added cover-parser fuzzing).
  2. **Battery / deep-sleep & isolated `syslog/` telemetry iterations (`f97`–`f130`, 2026-12-25 → 12-29, 30 commits):** Introduced isolated `syslog/` JSONL variant (`telemetry.{h,c}` + instrumented `daemon.c`/`inkview_main.c`/`stats_bridge.cpp`), event-driven `inotify` + `pidfd_open`, `/proc/<pid>/stat` 1-jiffy CPU-tick + `/proc/<pid>/status` `voluntary_ctxt_switches` buffered reading detection, `wake_anchor` overnight RTC blip filter, owl launcher icon (`make_icon.py`), and manga/KCC cover-harvesting hardening.
  3. **E-Ink Lock Screen Reading Card (`f134`–`f153`, 2026-12-29 → 12-30, ~25 commits):** Added `src/lockscreen.{h,c}` + vendored `vendor/stb_{image,truetype}.h` & `stb_impl.c`, `#808040` chroma-key bottom-aligned card, `Read today` row, and Overview-style pill progress bar.
  4. **English-only cleanup & UI redesign (`f157`–`f194`, 2026-12-30 → 2027-01-01, ~35 commits):** Removed all German localization (`f157`), redesigned Streak with compact 1-month heatmap + 7-day bar graph (`bs_load_daily_series()`) + `Lifetime reading hours` KPI, redesigned Overview into single-screen high-contrast asymmetric bento cards (`LIBRARY PROGRESS`, `Lifetime reading`, `Pages turned`, `WHEN YOU READ` Lifetime Rhythm), optimized lockscreen to portrait-only + `flock` dedup + 15-min throttle, and vendored `sdk/` (`fff3d35`).
  5. **Phantom `Read Today` & Run 9 hardening (`f198` + uncommitted, 2027-01-01 → 01-02):** Added `/tmp/beyondstats-ui.active` foreground UI guard, `> 2 s` suspend-thaw `vcsw` filter, `> 10 s` `Read Today` threshold, and (uncommitted) `CLOCK_MONOTONIC` awake-CPU rate filter + `< 3`-page ETA fallback.
- **Churn hotspots since Audit 5 (top 15):** `README.md` (27), `docs/HANDOVER.md` (27), `docs/repomix-output.xml` (26), `FORK_CHANGES.md` (25), `to_install/README_FIRST.txt` (25), `VERSION` (25), `to_install/live/BUILD_INFO.txt` (24), `to_install/live/beyondstats/current` (24), `to_install/to_syslog/BUILD_INFO.txt` (21), `to_install/to_syslog/beyondstats/current` (21), `inkview/main.c` (18), `syslog/inkview_main.c` (15), `syslog/device_logs/README.md` (15), `src/daemon.c` (10), `src/stats_model.c` (9).
- **Source profile (excluding `.git/`, `build*/`, `vendor/`, `sdk/`, `third_party/`, `to_install/`, `audit/`, `docs/repomix-output.xml`, `syslog/device_logs/run-*`):**
  - **85 text/source files, 32,526 lines total:**
    - C (`.c`): 28 files, 22,439 lines
    - QML (`.qml`): 7 files, 3,086 lines
    - C/C++ headers (`.h`): 17 files, 2,612 lines
    - C++ (`.cpp`): 5 files, 1,748 lines
    - Markdown (`.md`): 10 files, 1,483 lines
    - Shell / packaging / build / Python / config (`Makefile`, `.sh`, `.app`, `.txt`, `.py`, `.json`, `LICENSE`, `.gitignore`, `.gitattributes`, `.qrc`, `.hardfp`, `.dockerignore`, `VERSION`, `qmldir`): 18 files, 1,158 lines
  - By directory: `src/` (11,573 L), `syslog/` (6,151 L), `test/` (5,162 L), `qt/` (4,210 L), `inkview/` (3,116 L), `docs/` (1,239 L), root (640 L), `packaging/` (227 L), `tools/` (208 L).
  - **Tracked repository size (540 tracked files, 208.80 MiB):** `to_install/` **191.91 MiB** (91.9% — `live/`, `to_syslog/`, and 29 archive entries), `vendor/` 10.88 MiB (SQLite 3.55.0, miniz 3.1.2, stb_image 2.30, stb_truetype 1.26), `sdk/` 1.80 MiB (45 files, unwired from build), `syslog/` 1.55 MiB (incl. archived device logs), `docs/` 1.23 MiB (incl. 0.82 MiB `repomix-output.xml`).

## Build, Test & Verification (Direct Audit 6 Read-Only Execution, 2027-01-02)

- **Build/test targets (`Makefile`, `CMakeLists.txt`, `syslog/CMakeLists.txt`):**
  - `make check` — full local quality gate: `sh tools/check.sh` (9 regression tripwires + hardfp stub check), `sh -n`, optional `shellcheck`, `make test` (10 C suites including `test_lockscreen` + `test_launcher.sh`), `make test-asan` (`-Wall -Wextra -Werror -fsanitize=address,undefined`), and `make fuzz-smoke` (normal + ASan/UBSan over `bs_validate.c`, `file_handler_config.c`, `stats_model.c` cover parsers, and `lockscreen.c`). *Gap:* `syslog/test_telemetry.c` and `syslog/` builds are not wired into `Makefile` or `make check`.
  - `make sdk` / `make qt` / `make hardfp` / `make package` — Docker cross-builds pointing at gitignored `third_party/pocketbook-sdk-qt6` (not the newly committed `sdk/`).
  - **CI status:** Intentionally disabled (owner decision D5); local-only gates.
- **Direct read-only checks executed on 2027-01-02 against current working tree (`5dfa106` + uncommitted changes):**
  - `sh tools/check.sh`: **PASS** (all 9 tripwires + hardfp weak-symbol stub check).
  - `sh -n packaging/BeyondStats.app test/test_launcher.sh tools/check.sh tools/check_hardfp_symbols.sh`: **PASS**.
  - `cc -fsyntax-only -Wall -Wextra -Werror -std=gnu11 -DPLATFORM_FC -Isdk/.../include -Isrc -Ivendor inkview/main.c`: **PASS**.
  - `cc -fsyntax-only -Wall -Wextra -Werror -std=gnu11 -DBEYONDSTATS_SYSLOG=1 -Isyslog -Isrc -Ivendor syslog/telemetry.c syslog/test_telemetry.c`: **PASS**.
  - `cc -fsyntax-only -Wall -Wextra -Werror -std=gnu11 -DPLATFORM_FC -DBEYONDSTATS_SYSLOG=1 -Isdk/.../include -Isyslog -Isrc -Ivendor syslog/inkview_main.c`: **PASS**.
  - `to_install/live/BeyondStats-f198.zip` & `to_install/to_syslog/BeyondStats-f199-syslog.zip`: all `SHA256SUMS`, `SCRIPTS.SHA256`, and ZIP integrity checks **PASS**; live binaries confirmed free of `syslog.jsonl` / `bs_telemetry` and German UI strings.
  - **Not verified in this read-only mapping pass:** `make test`, `make test-asan`, `make fuzz-smoke` (write compiled binaries under `build*`), ARM cross-builds, on-device hardware execution, `shellcheck` (not installed), `qmllint` (not installed).
