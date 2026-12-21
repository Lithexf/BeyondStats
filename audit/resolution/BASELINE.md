# Resolution Plan v2 — Baseline

**Date:** 2026-12-21  
**Starting commit:** `a96192f0f713dea1d03efaed13a5aa305c485f43` on `main`  
**Working branch:** `resolution/main`  
**Plan:** `audit/RESOLUTION_PLAN_v2.md`

The v2 prompt describes the audited starting point as `d7a94f8`, but the
workspace already contains the v1 remediation commits and the first CI-built
install bundle. The v2 work therefore started from `a96192f` (a descendant of
the audited revision) instead of recreating the old baseline.

## Toolchain

- Windows host with MSYS2 GCC 16.2.0 and GNU Make 4.4.1 for host tests.
- Git and the GitHub credential helper for pushing and reading Actions logs.
- `shellcheck` 0.12.0 and `cppcheck` 2.23.0 installed locally.
- No local Docker/WSL; Linux cross-builds run through GitHub Actions' Ubuntu
  runners using the pinned builder images.
- ASan/UBSan is unavailable from the local MSYS2 GCC, so `make test-asan` is
  verified on the Linux GitHub Actions runner.

## Entry-Point Baseline

Before v2 edits, at `a96192f`:

- `make test` passed all eight v1 host suites locally on Windows/MSYS2.
- GitHub Actions run `50823991710` passed host tests and the full Linux
  Qt/InkView/hardfp/package build.
- `make test-asan`, `make fuzz-smoke`, `tools/check.sh`,
  `tools/check_hardfp_symbols.sh`, `VERSION`, and `src/bs_*` did not exist.
- SQLite default journal mode was WAL; v2 default D9 is TRUNCATE with WAL only
  under `-DBS_USE_WAL`.
- The launcher had no crash-loop guard.
- The plan file ends after WP-09. WP-10 through WP-17 are referenced by the
  introduction/strategy but their work-package definitions are absent, so they
  cannot be executed or verified from this file.
