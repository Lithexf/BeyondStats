# Resolution Plan v2 — Execution Ledger

**Branch:** `resolution/main`  
**Plan:** `audit/RESOLUTION_PLAN_v2.md` (available definitions end at WP-09)

Status meanings: `DONE` = implemented and exercised in this pass;
`PARTIAL` = the core fix is present but an explicitly listed secondary gate is
not automated; `NOT DEFINED` = referenced by the plan but no work-package text
exists in the supplied file.

## WP-00 — Preflight, baseline, ledger — DONE (adapted)
- Baseline taken from `a96192f` rather than rewinding to `d7a94f8`.
- Toolchain and baseline recorded in `audit/resolution/BASELINE.md`.
- Work performed on `resolution/main`; existing history was not rewritten.

## WP-01 — Launcher and portable build — DONE
- Added the five-minute/two-failure Qt crash-loop guard to
  `packaging/BetterStats.app`, with successful-ready reset.
- Added launcher regression coverage for failure counting, skip, and recovery.
- Set CMake C standard to 11 and changed host builds to C11 with `-Werror` in
  the sanitizer target.
- `make package` now checks that both shipped scripts exist and are executable.
- Kept `zlib1g-dev` in the hardfp image: `inkview.h` includes `zlib.h`; this is
  an intentional correction to the plan's "remove unused zlib" assumption.

## WP-02 — Quality gates — PARTIAL
- Added `make test-asan`; it passes on the Linux CI runner, including the
  previously leaking tracker test cleanup.
- Added `tools/check.sh` with regression tripwires, including a positive
  scratch check proving the `processEvents` tripwire fails when reintroduced.
- Added `tools/check_hardfp_symbols.sh`; wired it into `make hardfp`.
- CI now runs `make test`, `make test-asan`, `tools/check.sh`, and ShellCheck.
- Not added: cppcheck/QML lint CI jobs, coverage reporting, and the optional
  hardened warning matrix.

## WP-03 — Shared foundations — DONE (callers intentionally not migrated yet)
- Added `src/bs_check.h`, `src/bs_log.{h,c}`, `src/bs_validate.{h,c}`,
  `src/bs_time.{h,c}`, `VERSION`, `test/test_validate.c`, `test/test_time.c`.
- Validation covers release names, relative filenames, ZIP entry names, cache
  keys, and strict calendar dates.
- Time tests cover UTC and DST 23-hour/25-hour days in New York and Berlin.
- `VERSION` is consumed by the Makefile, CMake targets, test build, and hardfp
  release-notes define.

## WP-04 — Updater and release integrity — PARTIAL
- Added runtime `BETTERSTATS_OTA=off` kill switch to auto-update, check, and
  install, with a test proving no download occurs.
- Successful activation writes a `previous` version pointer atomically.
- Added the D5 mode-(a) no-op `bs_update_verify_signature()` hook at the
  post-digest verification point; mode (b) Ed25519 remains a future choice.
- Existing mandatory digest, full-purpose `SHA256SUMS`/`SCRIPTS.SHA256`
  validation, `O_EXCL` staging, chmod, rollback, and version tests remain green.
- Deviation: scripts stay covered by `SCRIPTS.SHA256` with destination-target
  hashes rather than being folded into the release-relative `SHA256SUMS`, which
  keeps the existing atomic path validation intact.
- Not added in this pass: pruning old release directories and replacement of
  the restart delay with a PID handshake.

## WP-05 — Tracker data integrity — DONE for core data paths
- Default journal mode is now TRUNCATE with `synchronous=NORMAL`; WAL is opt-in
  through `-DBS_USE_WAL` and checkpoints on close when enabled.
- Busy timeouts raised to 5000 ms on stats/explorer connections.
- Existing databases are backed up to `betterstats.db.premigrate` before a
  schema migration, with a test assertion.
- Existing post-midnight, multi-day, transaction, idle-write, and TOC tests pass.
- DST unit coverage lives in `test/test_time`; no dedicated tracker DST fixture
  was added in this pass.

## WP-06 — Daemon — DONE for v2 deltas
- Loop/poll timing now uses monotonic time only, excluding suspend.
- Inherited file descriptors are closed after stdio redirection.
- Existing singleton, self-pipe, inotify re-arm, reader-close, and fast-stop
  tests pass.

## WP-07 — Covers and untrusted archives — PARTIAL
- Cover memory ceiling reduced from 20 MiB to 8 MiB.
- Archive entry names are checked through `bs_valid_zip_entry_name` in the
  central ZIP lookup and CBZ/FB2 candidate paths; existing `.fb2.gz` trailer
  verification and junk-entry tests remain green.
- Added explicit ZIP compression-ratio rejection (200x plus 64 KiB slack) in
  central archives and CBZ/FB2 scans.
- Added deterministic `make fuzz-smoke` mutation smoke for all validator
  entry points. Full libFuzzer/AFL coverage of extractors and parsers remains
  unimplemented.

## WP-08 — Model correctness and performance — PARTIAL
- Existing exact-title, reading-day threshold, future-date streak, unread
  desync, clamps, dedupe, and `bs_load_year` degradation tests remain green.
- Added `test/test_consistency.c`: two 40 s books make one 80 s day in Overview,
  Streak and Calendar, and finished-book totals agree across Overview, Streak
  and Year.
- Not added in this pass: the documented performance benchmark baseline.

## WP-09 — Autostart handler and parser — DONE
- Existing generated-handler execution, uppercase FB2, partial override,
  engine-preserving, and 64/65-handler tests pass.
- ShellCheck is clean on launcher, activator, launcher tests, and tool scripts.

## WP-10 through WP-17 — NOT DEFINED
The local `audit/RESOLUTION_PLAN_v2.md` ends after WP-09 (461 lines) although
the introduction and strategy mention WP-10 through WP-17. Those packages have
no work-package definitions here and are not claimed as executed. The v1
remediation of InkView/Qt/UI/docs remains in the earlier commits.

## Latest Verification

- Local (MSYS2): `make test` → all host suites pass, no project warnings.
- Local: `sh tools/check.sh` → passes; deliberate `processEvents(` probe failed
  as expected and was reverted.
- Local: ShellCheck on all shipped/tooling shell scripts → clean.
- GitHub Actions run `50830141589` on `3c9a177`: `Host tests` success and
  `Build and package release` success after adding the consistency test,
  compression-ratio cap, previous-release pointer, and signature hook.
