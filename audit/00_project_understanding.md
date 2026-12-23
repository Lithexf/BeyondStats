# Phase 0 — Project Understanding

**Repository:** `https://github.com/Lithexf/BeyondStats` (fork of `nikljuel/better-stats` v1.4.5, baseline `91a2622`)  
**Audited commit:** `eccbfe9c3381254ed2ae9419e40a9e1ee329683c` (`main`, 80 total commits, 2026-12-23)  
**Audit:** 5 (2026-12-23). Prior: `AUDIT_REPORT.md` .. `AUDIT_REPORT_4.md`. Mode: strictly read-only on codebase; only `audit/` written.

## Overview

BeyondStats is a PocketBook e-reader reading statistics app (no account, cloud, or telemetry). It reads the firmware library database (`/mnt/ext1/system/explorer-3/explorer-3.db`) read-only, persists its own SQLite history in `/mnt/ext1/system/beyondstats/beyondstats.db` (TRUNCATE journal mode by default; WAL opt-in via `-DBS_USE_WAL`), and renders four tabs (**Overview**, **Streak**, **Calendar**, **Completed**) through either a soft-float Qt 6.8.2/QML frontend or a Qt-free InkView frontend (soft-float fallback and hard-float PB1030/RK3566).

A POSIX shell dispatcher (`packaging/BeyondStats.app`) migrates legacy `system/pbreadstats` data (coupled DB+WAL+SHM move + `covers/` recovery), rotates `app.log`, spawns the singleton background daemon (`--daemon`, with automatic upgrade handoff via `/proc/<pid>/exe`), runs `--prepare` (autostart + launcher icons, exporting `BEYONDSTATS_PREPARED=1`), detects ABI via `/lib/ld-linux-armhf.so.3`, and runs Qt (with a 2-failure/5-minute crash-loop guard) or InkView. Optional autostart installs `system/bin/beyondstats-handler.app` before the stock `eink-reader*.app` for EPUB, FB2, and CBZ, and cleans up legacy `betterstats-handler.app` once `BetterStats.app` is deleted. Network access is strictly a read-only GitHub Releases version check (`Lithexf/BeyondStats`) showing a closeable popup when a newer version is available for manual USB update (no in-app Wi-Fi downloads or installs).

## Version, Packaging & Git History

- **Current `VERSION`:** `f75` (commit-count naming: `BeyondStats_f75`). `to_install/live/` currently holds `BeyondStats_f75` built at `7fe6641` (commit 75), 4 commits behind `HEAD` (`eccbfe9`, which added author + calendar `days_spent` to the Completed detail dialog).
- **Commits:** 80 total (77 `Lithexf`, 2 `OGBLYNZ`, 1 `Niklas Jülicher`). 12 commits since Audit 4 (`65078f3` → `eccbfe9`): Audit 4 docs (`2f0820f`), Resolution Plan 4 WP-01..WP-05 (`2f83425`, `8330f5c`, `355ab28`, `dc4c387`, `77be5e6`), session-boundary/daemon-handoff fixes (`7fe6641`), `BeyondStats_f75` live bundle (`bd5e46e`), docs & README rewrites (`f2b490f`, `e400ec5`, `678ac04`), and Completed book detail author + `days_spent` (`eccbfe9`).
- **Churn hotspots:** `to_install/README_FIRST.txt` (17), `HANDOVER.md` (17), `README.md` (16), `docs/HANDOVER.md` (16), `src/stats_model.c` (15), `Makefile` (14), `inkview/main.c` (14), `qt/src/stats_bridge.cpp` (12), `.gitignore` (12), `FORK_CHANGES.md` (11), `VERSION` (10), `test/test_tracker.c` (9), `qt/qml/main.qml` (9), `CMakeLists.txt` (9), `src/stats_db.c` (8).
- **Source profile (excluding `vendor/`, `third_party/`, `to_install/`, `build*`, `audit/`):**
  - 18,990 total lines across `src/`, `qt/`, `inkview/`, `packaging/`, `test/`, `tools/` (net reduction after removing OTA installer + dead `bs_log`/`bs_time`/`bs_check`/`sha256` files).
  - Vendored: `vendor/sqlite3.{c,h}` (SQLite 3.55.0) and `vendor/miniz.{c,h}` (miniz 3.1.2 / `MZ_VERSION "11.3.2"`).
  - Tracked prebuilt bundles: `to_install/live/` (`BeyondStats_f75`) and `to_install/archive/` (`beyondstats-f65/`, `beyondstats-v1.5.6-fork.59/`, `original-upstream-v1.4.5/`, legacy `.rar` archives).

## Build, Test & Verification (Direct Audit 5 Execution)

- **Build/test targets (`Makefile`, `CMakeLists.txt`):**
  - `make check` — full local quality gate: `sh tools/check.sh` (9 regression tripwires + hardfp stub check), `sh -n`, optional `shellcheck`, `make test` (9 C suites + `test_launcher.sh`), `make test-asan` (`-Wall -Wextra -Werror -fsanitize=address,undefined`), and `make fuzz-smoke` (60,000 mutations over `bs_validate.c` and `file_handler_config.c`).
  - `make sdk` / `make qt` / `make hardfp` / `make package` — Docker cross-builds (also runnable rootlessly via `bwrap` against `~/.cache/beyondstats-toolchains/{qt6,bookworm}`).
- **CI status:** Intentionally disabled per owner decision D5; quality gates are local-only (`make check`).
- **Direct read-only verification executed at `eccbfe9` (2026-12-23):**
  - `sh tools/check.sh`: **PASS** (all 9 tripwires + hardfp weak-symbol stub check).
  - `sh -n packaging/BeyondStats.app packaging/activate-release test/test_launcher.sh tools/check.sh tools/check_hardfp_symbols.sh`: **PASS**.
  - `cc -fsyntax-only -Wall -Wextra -Werror -std=gnu11 -DPLATFORM_FC ... inkview/main.c`: **PASS**.
  - Prior full run at `eccbfe9` (same commit, zero changes since): `make test-asan` (all 10 suites under ASan/UBSan `-Werror`) and ARM Qt/InkView CMake cross-compile (`beyondstats-qt-softfp`, `beyondstats-inkview-softfp`) **PASSED** with zero warnings.
  - **Not verified:** on-device PocketBook hardware runtime, Qt 6/QML live rendering, live GitHub Wi-Fi check popup, `shellcheck` (not installed on host).

## Key Current Risks

Audit 4's critical blocker (`AUD-201`) and all four high findings (`AUD-202`, `AUD-203`, `AUD-204`, `AUD-116`) are **resolved**. Two new **HIGH** findings warrant targeted fixes before cutting the next live release build:
1. **`AUD-301` (HIGH):** In `src/tracker.c:878-925`, a daemon restart after a >5-minute break while a book stayed open across an earlier sleep break can fall back to `s->opentime` and overwrite Row 1's `end_time` across Row 2, corrupting and merging two distinct sessions.
2. **`AUD-302` (HIGH):** In `qt/src/stats_bridge.cpp:145-149` and `src/updater.c:418-436`, `~StatsBridge()` waits only 5 s for an update-check thread that can block up to 40 s, and `download_to()` invokes InkView's `NetDisconnect()`/`NetConnectSilent()` off the main thread on retry.

Additionally, `to_install/live/` (`f75` at `7fe6641`) must be rebuilt after fixing `AUD-301`/`AUD-302` so it includes `eccbfe9` (Completed dialog author + `days_spent`) and these fixes. See `AUDIT_REPORT_5.md`.
