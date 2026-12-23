# Phase 0 — Project Understanding

**Repository:** `https://github.com/Lithexf/BeyondStats` (fork of `nikljuel/better-stats` v1.4.5, baseline `91a2622`)  
**Audited commit:** `65078f3416783b51ed3b779dcff00c8c13f85e2b` (`main`, 68 total commits, 2026-12-23)  
**Audit:** 4 (2026-12-23). Prior: `AUDIT_REPORT.md`, `AUDIT_REPORT_2.md`, `AUDIT_REPORT_3.md`. Mode: strictly read-only on codebase; only `audit/` written.

## Overview

BeyondStats is a PocketBook e-reader reading statistics app (no account, cloud, or telemetry). It reads the firmware library database (`/mnt/ext1/system/explorer-3/explorer-3.db`) read-only, persists its own SQLite history in `/mnt/ext1/system/beyondstats/beyondstats.db` (TRUNCATE journal mode by default; WAL opt-in via `-DBS_USE_WAL`), and renders four tabs (**Overview**, **Streak**, **Calendar**, **Completed**) through either a soft-float Qt 6.8.2/QML frontend or a Qt-free InkView frontend (soft-float fallback and hard-float PB1030/RK3566).

A POSIX shell dispatcher (`packaging/BeyondStats.app`) migrates legacy `system/pbreadstats` data, rotates `app.log`, spawns the singleton background daemon (`--daemon`), runs `--prepare` (autostart + launcher icons), detects ABI via `/lib/ld-linux-armhf.so.3`, and runs Qt (with a 2-failure/5-minute crash-loop guard) or InkView. Optional autostart installs `system/bin/beyondstats-handler.app` before the stock `eink-reader*.app` for EPUB, FB2, and CBZ. OTA updates target GitHub Releases on `Lithexf/BeyondStats`.

## Version, Packaging & Git History

- **Current `VERSION`:** `f65` (commit-count naming: `BeyondStats_f65`; git tag `beyondstats-f66` sits on `1cd4f3d`, which shipped `to_install/live/BeyondStats_f65.zip` built from commit 65 `70886eb`).
- **Commits:** 68 total (65 `Lithexf`, 2 `OGBLYNZ`, 1 `Niklas Jülicher`). 14 commits since Audit 3 (`b6226f3` → `65078f3`), including Audit 3 remediation (`5aff4bf`), f59 release (`6019d4a`, `1081090`), CI workflow removal (`6a635dd`), ghost icon cleanup (`bb5e0e0`), `CLOCK_BOOTTIME` / 5-min gap fix (`50e179e`), Overview bottom-clearance fix (`4045219`), and f65 live bundle (`1cd4f3d`).
- **Churn hotspots:** `HANDOVER.md` (17), `to_install/README_FIRST.txt` (16), `docs/HANDOVER.md` (14), `README.md` (13), `Makefile` (12), `.gitignore` (12), `src/stats_model.c` (11), `inkview/main.c` (10), `VERSION` (9), `qt/src/stats_bridge.cpp` (9).
- **Source profile (excluding `vendor/`, `third_party/`, `to_install/`, `build*`, `audit/`):**
  - C: 27 files / 13,372 lines (core `src/`, `inkview/`, and `test/`)
  - Headers: 19 files / 2,534 lines (includes 1,755-line generated `src/app_icons_data.h`)
  - QML: 7 files / 2,444 lines
  - C++: 4 files / 927 lines
  - Shell / Scripts: 3 `.sh` + `BeyondStats.app` + `activate-release` + `make_icon.py` (~562 lines)
  - Vendored: `vendor/sqlite3.{c,h}` (SQLite 3.55.0, ~10.5 MB) and `vendor/miniz.{c,h}` (miniz 3.1.2 / `MZ_VERSION "11.3.2"`, ~427 KB)
  - Tracked prebuilt bundles: `to_install/live/` and `to_install/archive/` (~19 MiB total)

## Build, Test & Verification (Direct Audit 4 Execution)

- **Build/test targets (`Makefile`, `CMakeLists.txt`):**
  - `sh tools/check.sh` — regression tripwires + `tools/check_hardfp_symbols.sh`
  - `make test` — 11 host C unit/integration suites + `sh test/test_launcher.sh`
  - `make test-asan` — full host suite compiled with `-Wall -Wextra -Werror -fsanitize=address,undefined`
  - `make fuzz-smoke` — 50,000-iteration deterministic mutation smoke over `src/bs_validate.c`
  - `make sdk` / `make qt` / `make hardfp` / `make package` — Docker cross-builds (ARM soft-float Qt/InkView + ARM hard-float InkView + `build-package/BeyondStats-$(PACKAGE_VERSION).zip`)
- **CI status:** `.github/workflows/ci.yml` was deleted in commit `6a635dd`. No automated CI runs on push/PR; `shellcheck` is not installed locally and not wired into `Makefile` or `tools/check.sh`.
- **Direct read-only verification executed at `65078f3` (2026-12-23):**
  - `sh tools/check.sh`: **PASS** (all 7 tripwires + hardfp weak-symbol stub completeness passed).
  - `sh -n packaging/BeyondStats.app packaging/activate-release tools/check.sh tools/check_hardfp_symbols.sh test/test_launcher.sh`: **PASS**.
  - `make test-asan` (GCC host, `-Wall -Wextra -Werror -fsanitize=address,undefined`): **PASS** — all 12 suites (`test_tracker`, `test_daemon`, `test_file_handler_config`, `test_autostart`, `test_validate`, `test_time`, `test_icons`, `test_consistency`, `test_stats_model`, `test_sha256`, `test_updater`, `test_launcher.sh`) passed with zero warnings and zero ASan/UBSan errors (temp `build-asan/` removed afterward).
  - `fuzz_smoke` compiled to `/tmp` with `-Wall -Wextra -Werror`: **PASS** (`validation fuzz smoke ok`).
  - `make test BUILD=/tmp/...` & `make fuzz-smoke BUILD=/tmp/...`: **FAIL** (`Makefile` prepends `./` to `$(BUILD)/...`, yielding `.//tmp/...`; logged as AUD-210).
  - `to_install/live/beyondstats/releases/f65/` SHA256SUMS, SCRIPTS.SHA256, `packaging/` parity, ARM EABI5 ELF headers, and `src/app_icons_data.h` byte parity with `qt/qml/beyondstats*.bmp`: **VERIFIED OK**.
  - **Not verified:** on-device PocketBook hardware runtime, Qt 6/QML live rendering, Docker ARM cross-builds (`docker` not installed on this host), live GitHub OTA network flow.

## Key Current Risk

**OTA updates are 100% broken for the new `fX` / `beyondstats-fXX` versioning scheme (AUD-201, CRITICAL).** `src/updater.c` still requires strict `v?MAJOR.MINOR.PATCH` tags, compares non-semver tags lexicographically (`f99 > f100` and `v1.5.6-fork.59 > f65`), and demands `tag_name == VERSION == manifest` and hyphenated `BeyondStats-<tag>.zip`, whereas Release 4 uses tag `beyondstats-f66`, `VERSION=f65`, and underscore asset `BeyondStats_f65.zip`. Secondary high risks: `src/app_icons.c` legacy cleanup SQL fails/corrupts `view.json` on missing/empty/malformed `groups` (AUD-202), `packaging/BeyondStats.app` recovery can pair orphaned legacy `-wal`/`-shm` sidecars onto an existing `beyondstats.db` (AUD-203), Qt eagerly loads all 4 tabs synchronously before writing `BEYONDSTATS_READY_FILE` (AUD-204), and Streak/Completed still execute an N+1 query and `explorer-3.db` reopen storm (AUD-116). See `AUDIT_REPORT_4.md`.
