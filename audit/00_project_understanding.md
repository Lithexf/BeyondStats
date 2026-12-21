# Phase 0 — Project Understanding & Build Orientation

**Repository:** `https://github.com/Lithexf/ereader--better-2-stats.git`  
**Audited commit:** `7c0b7229791a17829e2b467b321ac7d39dc35b8d` (`resolution/main`, also `main`)  
**Audit date:** 2026-12-21  
**Prior reports:** `audit/AUDIT_REPORT.md`, `audit/RESOLUTION_PLAN.md`, `audit/RESOLUTION_PLAN_v2.md`  
**Mode:** read-only; this pass only writes under `audit/`.

## What the application is

Better Stats is a reading-statistics app for stock PocketBook readers. It shells
into the firmware's stock reader, tracks sessions from a read-only
`explorer-3.db`, stores history in its own SQLite DB, and renders statistics in
two frontends: a Qt 6 / QML app for soft-float firmware and a Qt-free InkView C
UI used for soft-float fallback and hard-float devices.

The current UI has four tabs: **Overview**, **Streak**, **Calendar**, and
**Completed**. The earlier Year tab was removed and replaced by Completed in
`bf7ea53`. `VERSION` is `v1.5.0-fork.31`; the fork is described as 31 commits
ahead of upstream `nikljuel/better-stats` v1.4.5.

## Current size profile

Metrics computed from `git ls-files` at this commit, excluding `audit/`,
`vendor/`, `to_install/`, and fetched `third_party/`:

| Kind | Files | Lines |
|---|---:|---:|
| C (`*.c`, including tests) | 25 | 11,550 |
| QML | 7 | 2,129 |
| C++ | 4 | 920 |
| Headers | 17 | 641 |
| Markdown | 6 | 737 |
| Shell | 3 | 196 |
| YAML | 1 | 65 |
| Python | 1 | 58 |
| build/config/text misc. | 5 | 271 |
| **Tracked total at audit** | **119** | — |

Vendored source lives under `vendor/` now, not `qt/third_party/`:
`sqlite3.{c,h}` (SQLite 3.55.0, ~9.8 MB) and `miniz.{c,h}` (release 3.1.2,
`MZ_VERSION` 11.3.2, ~427 KB). `to_install/` additionally tracks release ZIPs
and binaries for the fork and the upstream reference archive.

## Build / test / ship

- `make test`: host C11 suite compiled against vendored SQLite/miniz; suites
  cover tracker, daemon, file-handler config, autostart, validation, time,
  cross-tab consistency, stats model, SHA-256, updater, and launcher scripts.
- `make test-asan`: recursive host suite with ASan/UBSan and `-Werror`.
- `make fuzz-smoke`: deterministic validator-only smoke program.
- `tools/check.sh`: regression tripwires plus `tools/check_hardfp_symbols.sh`.
- `make sdk`, `make qt`, `make hardfp`, `make package`: Docker-based Linux
  cross-compilation and release ZIP packaging. The Qt builder image and SDK
  commit are pinned; hardfp uses a pinned Debian slim digest.
- `.github/workflows/ci.yml`: runs host tests, ASan/UBSan, tripwires, fuzz-smoke,
  ShellCheck, Qt/InkView builds, hardfp build, package, and artifact upload.
- `to_install/`: tracked install bundles. Fork build is
  `to_install/fork-better-2-stats-v1.5.0-fork.31/`; upstream reference is
  `to_install/original-upstream-v1.4.5/` (official ZIP and metadata tracked;
  extracted upstream ELFs remain local/ignored).
- No QML runtime test or qmllint/qmlscene step exists. No coverage report,
  cppcheck gate, performance benchmark, or sustained libFuzzer/AFL harness
  exists.

## Git history at audit time

- 35 commits on current history; 34 authored by Lithexf and one baseline import
  by Niklas Jülicher. `baseline-original` is upstream v1.4.5 commit `91a2622`.
- History is a sequence of large remediation commits (`feat`, per-WP `fix`,
  docs/build/CI follow-ups) plus the latest Completed-subpage feature. Churn
  hotspots: `docs/HANDOVER.md`, `Makefile`, `src/stats_model.c`,
  `qt/src/stats_bridge.cpp`, `to_install/README_FIRST.txt`, `inkview/main.c`.
- `audit/RESOLUTION_PLAN_v2.md` is itself truncated at WP-09 (461 lines) even
  though it references WP-10 through WP-17. This prevents full v2 closure.

## Audit environment / limits

This pass used Windows PowerShell 5.1 and read-only git/text inspection. No
source files were modified. Host tests were not re-run during this read-only
pass because `make test` writes build outputs outside `audit/`; test claims
below are limited to what is present in code/config. Device/QML runtime behavior
was not verifiable on this host.
