# BeyondStats — Audit 5 Verification & Closure Summary

**Verdict:** **SHIPPABLE — ALL AUDIT 5 FINDINGS RESOLVED & VERIFIED**  
**Date:** 2026-12-23  
**Release Verified:** `BeyondStats-f90` (built at commit `cdb8751`, shipped in `d534efe`)  
**Paired Baseline:** [AUDIT_REPORT_5.md](AUDIT_REPORT_5.md) (`eccbfe9`) & [RESOLUTION_PLAN_5.md](RESOLUTION_PLAN_5.md)

---

## Executive Scorecard

| Severity | Open at Audit 5 (`eccbfe9`) | Open at Closure (`d534efe`) | Status |
|---|---:|---:|---|
| **CRITICAL** | 0 | **0** | PASS |
| **HIGH** | 2 (`AUD-301`, `AUD-302`) | **0** | PASS |
| **MEDIUM** | 4 (`AUD-303`..`AUD-306`) | **0** | PASS |
| **LOW** | 2 (`AUD-307`, `AUD-106`) | **0** | PASS |
| **INFO** | 1 (`AUD-111`, intentional tracked bundles) | 1 (accepted) | ACCEPTED |

Every actionable defect identified in Audit 5 has been fixed, covered by automated regression tests or fuzzing, cross-compiled across all three PocketBook ARM targets, and verified end-to-end under AddressSanitizer & UndefinedBehaviorSanitizer with `-Wall -Wextra -Werror`.

---

## Finding-by-Finding Closure Table

| ID | Severity | Finding | Resolution | Commit(s) |
|---|---|---|---|---|
| `AUD-301` | HIGH | Daemon restart after sleep break could overwrite Row 1 `end_time` across Row 2; state mutated before `write_current()` | Replaced `adopt_recent_row()` with `find_latest_session_row()`, added `write_current()` rollback on failure in `src/tracker.c`, and added a 3-session sleep-break + restart regression test in `test/test_tracker.c` | `63ad250` |
| `AUD-302` | HIGH | Qt update worker could outlive `~StatsBridge()` (5 s wait vs 40 s fetch) and called `NetDisconnect()`/`NetConnectSilent()` off the main thread | Removed `NetDisconnect()` / `reconnect_network()`, set single 10 s check timeout in `src/updater.c`, checked `bs_update_network_connected()` on the Qt main thread, passed `BS_UPDATE_CONNECT_NONE` to the worker, and raised `~StatsBridge()` join wait to 12 s in `qt/src/stats_bridge.cpp` | `5e759e9` |
| `AUD-303` | MEDIUM | Stale `to_install/live/` bundle and hyphen vs underscore naming mismatch | Standardized release and archive naming everywhere to `BeyondStats-fXY` (hyphen), archived prior releases cleanly under `to_install/archive/`, and shipped fresh `BeyondStats-f90` in `to_install/live/` | `02dc854`, `cdb8751`, `d534efe` |
| `AUD-304` | MEDIUM | Future-date and `recovered = 1` filters inconsistent across Overview, Streak, and Calendar | Unified `recovered = 0` and `<= date('now','localtime')` filters across `stats_overall()`, `stats_book_progress()`, `bs_load_year()`, `add_finished_book_hour_allocation()`, and `bs_load_month()` with regression assertions in `test/test_stats_model.c` | `1b66016`, `408c478` |
| `AUD-305` | MEDIUM | Completed detail dialog duplicated the title and sat tight against the bottom border on compact InkView screens | Added compact 3-word cover-width titles on the Completed cover shelf; updated `"Book details"` / `"Buchdetails"` popup in Qt and InkView to show full title, full author, Days spent, Time spent reading (`h m`), and Sessions spent reading with dynamic InkView height and padding | `1b66016` |
| `AUD-306` | MEDIUM | Upgraded-daemon handoff PID-lock race and missing unit test | Added 10×50 ms `acquire_pidfile()` retry loop after `stop_daemon()` in `src/daemon.c` and a live `/proc/<pid>/exe` upgraded-daemon handoff test in `test/test_daemon.c` | `63ad250`, `5b426e4` |
| `AUD-307` | LOW | Residual dead/test-only code after Wi-Fi OTA removal | Deleted `packaging/activate-release`, all dormant release-notes / "What's new" code & dialogs, `bs_load_year_books()`, and `bs_valid_relative_filename()` while preserving 100% of test coverage via `bs_load_completed_books()` | `5e759e9`, `635f26c` |
| `AUD-106` | LOW | Cover extractors unfuzzed in local quality gate | Refactored RFC 1952 gzip and FB2 XML cover extraction into pure in-memory helpers, added 5,000-iteration grammar-seeded mutation fuzzing over EPUB OPF, FB2 XML/base64, gzip, and ZIP/CBZ parsers in `test/fuzz/fuzz_smoke.c`, and added ASan/UBSan `fuzz-smoke` to `make check` | `635f26c` |

---

## Verification Gate Results (`BeyondStats-f90`)

All checks executed directly on `HEAD` (`cdb8751` / `d534efe`):

1. **Regression Tripwires (`sh tools/check.sh`) — 9/9 PASS + Hardfp Stubs PASS**
   - No upstream OTA URLs
   - No `processEvents(` in Qt stats bridge
   - No truncating `QIODevice::Truncate` in Qt installer
   - `CLOCK_BOOTTIME` active in `src/daemon.c`
   - No content-height `SetClip` regression in `inkview/main.c`
   - No unguarded `[ -x ... ]` in scripts
   - No legacy `Better-Stats-Handler` branding in UI/core
   - No removed Wi-Fi OTA install / restart / `NetDisconnect` / `bs_update_release_notes` paths
   - LF-only line endings on all shipped scripts
   - Hardfp weak-symbol stubs complete (`tools/check_hardfp_symbols.sh`)
2. **POSIX Shell Syntax (`sh -n`) — PASS**
   - `packaging/BeyondStats.app`, `test/test_launcher.sh`, `tools/check.sh`, `tools/check_hardfp_symbols.sh`
3. **Host Unit & Integration Suites (`make test`) — 10/10 PASS**
   - `test_tracker`, `test_daemon`, `test_file_handler_config`, `test_autostart`, `test_validate`, `test_icons`, `test_consistency`, `test_stats_model`, `test_updater`, `test_launcher.sh`
4. **ASan + UBSan `-Wall -Wextra -Werror` Suites (`make test-asan`) — 10/10 PASS**
   - All 10 suites clean with zero memory leaks, zero UB, zero compiler warnings
5. **Mutation Fuzz Smoke (`make fuzz-smoke` — Normal & ASan/UBSan `-Werror`) — PASS**
   - 50,000 validator mutations (`bs_validate.c`)
   - 10,000 `extensions.cfg` patcher mutations (`file_handler_config.c`)
   - 5,000 grammar-seeded cover-parser mutations (EPUB OPF XML, FB2 XML/base64, RFC 1952 gzip, ZIP/CBZ archives)
6. **InkView Strict Syntax Check (`cc -fsyntax-only -Wall -Wextra -Werror`) — PASS**
7. **ARM Cross-Compilation (3/3 EABI5 Binaries) — PASS**
   - `beyondstats-qt-softfp` (Clang 19.1.7 / Qt 6.8.2 softfp — zero warnings)
   - `beyondstats-inkview-softfp` (Clang 19.1.7 softfp — zero warnings)
   - `beyondstats-inkview-hardfp` (`arm-linux-gnueabihf-gcc` — zero project warnings)
8. **Release Package Integrity (`to_install/live/BeyondStats-f90.zip`) — PASS**
   - `SHA256SUMS`: all 4 entries verified (`beyondstats-qt-softfp`, `beyondstats-inkview-softfp`, `beyondstats-inkview-hardfp`, `manifest`)
   - `SCRIPTS.SHA256`: `BeyondStats.app` verified
   - ZIP integrity (`zipfile.testzip()`): clean
   - Package ZIP SHA-256: `41c44ac708706b0d08688b5d1138ef2af84f76e434f31292ebacecb53aa6706c`
9. **Security Scan (`repomix` / Secretlint) — PASS**
   - 70 tracked source/doc files scanned (`docs/repomix-output.xml`): zero suspicious secrets detected

---

## Locked Owner Invariants Confirmed Intact

- **Check-only Wi-Fi notifier only:** No Wi-Fi downloads, package installs, `activate-release`, `NetDisconnect`, or "What's new" dialogs.
- **Zero-loss data migration:** Seamless migration from legacy BetterStats (`system/pbreadstats`) and across BeyondStats versions.
- **Unified session math:** `>= 60 s` qualifying sessions, `<= 300 s` brief-interruption/midnight merging, `> 300 s` sleep/lock session breaks.
- **Strict naming scheme:** `BeyondStats-fXY` hyphen format across live bundle, archives, `Makefile`, and documentation.
- **Local quality gate only:** No GitHub Actions CI; full verification via `make check`.

---

## Remaining Scope Note (Hardware-Only)

Host tests, sanitizers, fuzzing, and ARM cross-compilation cover everything verifiable offline. Live visual rendering (Qt 6.8.2 QML & InkView), real CPU-suspend `CLOCK_BOOTTIME` timing, and live Wi-Fi `QuickDownloadExt3` popup behavior require on-device PocketBook smoke testing (see the golden-path checklist in [RESOLUTION_PLAN_5.md](RESOLUTION_PLAN_5.md)).
