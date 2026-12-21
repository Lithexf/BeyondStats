# Phase 0 — Project Understanding

**Repository:** `https://github.com/Lithexf/BeyondStats` (renamed from the BetterStats fork)
**Audited commit:** `b6226f34e478a0db7fa5224aaba124adfd93e5e8` (`main`, 54 commits)
**Audit:** 3, 2026-12-21. Prior: AUDIT_REPORT.md, AUDIT_REPORT_2.md. Read-only.

BeyondStats is a PocketBook e-reader stats app. It tracks reading from the
firmware `explorer-3.db` without modifying it, stores its own SQLite history in
`system/beyondstats/beyondstats.db`, and renders Overview, Streak, Calendar and
Completed in a Qt 6/QML frontend or a Qt-free InkView UI. A shell launcher picks
Qt or InkView by ABI/crash-loop state and starts a singleton daemon. Optional
autostart installs a file handler for EPUB/FB2/CBZ. Fork-owned GitHub Releases
provide OTA updates.

Current brand/version: **BeyondStats `v1.5.4-fork.54`**, where `.54` matches the
54th repository commit. Upstream baseline is BetterStats v1.4.5 (`91a2622`);
credit/reference archive keep the original BetterStats name. `to_install/`
contains `beyondstats-v1.5.4-fork.54/` and `original-upstream-v1.4.5/`, with
older RARs under `to_install/archive/`.

Source profile: 25 C files / ~12k lines (including tests), 7 QML files / ~2.1k
lines, 4 C++ files / ~0.9k, 17 headers; vendored SQLite 3.55.0 and miniz 3.1.2
under `vendor/`. Docs now live under `docs/` (BUILDING, HANDOVER, KOREADER,
images); audit artifacts under `audit/` and its `resolution/` subfolder.

Build: `make test` (host C + launcher scripts), `make test-asan` (ASan/UBSan),
`make fuzz-smoke` (validator smoke), `sh tools/check.sh` (tripwires/weak symbols),
`make sdk`, `make qt`, `make hardfp`, `make package` (Docker cross-builds).
CI `.github/workflows/ci.yml` runs host/ASan/tripwires/fuzz/ShellCheck and the
build/package job. Latest observed green run: 50876819954 on cf0003f; bundle
commit b6226f3 changed only to_install/docs. No tests were rerun in this
read-only audit. No QML runtime, extractor fuzzing, coverage or benchmark gate.

Key current risk: the rebrand was additive at runtime: old autostart handler,
old launcher entry/icon, old app directories and a non-atomic stats-directory
migration remain for upgraded readers (AUD-112..114). Fresh installs work in
code review. See `AUDIT_REPORT_3.md`.
