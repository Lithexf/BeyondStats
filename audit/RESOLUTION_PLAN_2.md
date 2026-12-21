# Better Stats — Resolution Plan 2

**Audit basis:** `audit/AUDIT_REPORT_2.md` (2026-12-21, commit `7c0b722`)  
**Scope:** fix the confirmed audit-2 findings without regressing the v1/v2 fixes.
**Rule:** execute work packages sequentially; each WP gets its own commit and
verification run. Read the cited code before editing; if reality differs, stop
and report instead of improvising.

---

## Strategy / order of attack

1. **WP-01 — statistic semantics and scoping** (AUD-101/102/103/109). These are
   user-visible correctness defects in the main new feature; fix query/model
   first, then UI labels/tests.
2. **WP-02 — updater cleanup, signing claim and release-notes identity**
   (AUD-104/105/110). Operational/supply-chain hardening after correctness.
3. **WP-03 — real test gates** (AUD-106). Add QML lint/runtime gate and genuine
   fuzz coverage; only after deterministic tests prove the model fixes.
4. **WP-04 — dead foundations, N+1 follow-up, repository hygiene** (AUD-108/111
   and any residual). Remove or integrate; never leave both copies.
5. **WP-05 — close the missing-plan blocker** (AUD-107). This is a human input
   gate, not code to invent.

Risk order: WP-01 touches statistics SQL; run model/consistency tests after
every hunk. WP-02 changes OTA behavior; use mocks, never hit network in tests.
WP-03 modifies CI/Makefile; verify locally first then on Linux CI. WP-04 is
housekeeping and may be deferred only with explicit human approval.

---

## WP-01 — One logical session definition and strict per-book Overview scoping

**Resolves:** AUD-101, AUD-102, AUD-103, AUD-109  
**Effort:** L | **Risk:** High | **Files:** `src/stats_model.c`,
`src/stats_model.h`, `src/stats_db.c`, `src/stats_db.h`,
`qt/qml/OverviewTab.qml`, `inkview/main.c`, `test/test_stats_db.c` (new),
`test/test_consistency.c`, `test/test_stats_model.c`

**Steps**
1. In `src/stats_model.c`, stop computing per-book activity in
   `enrich_book_activity()` as raw row count/average. Reuse the same logical
   session rule as `stats_overall` (`src/stats_db.c:52-106`): partition by
   book, `LAG(end_time)`, merge only contiguous midnight-split rows, exclude
   `recovered=1`, require `active_seconds>60` for average; define a single
   shared helper/query used by both overall and per-book paths. Keep today
   seconds filtered by `book_id` and local `date(end_time,...)`; clamp
   negatives. Document whether `session_count` counts positive logical sessions
   (recommended: yes, `active_seconds>0` after merge) and update the handover.
2. Separate **measured book pace** from the **fallback estimate pace** in
   `enrich_book()`/`bs_current_book`. Keep `fallback_pages_per_min` available
   only for `prior_seconds` estimation math exactly as today; for displayed
   `pages_per_min`, return the book's own measured speed or `0` (and show a
   dash/zero explicitly). Do not label a global average as "This book".
   Preserve zero/negative/divide guards and existing extrapolation formula
   (`book_seconds + prior_seconds`, 5-page / 5% threshold).
3. In `bs_load_completed_books()` (`src/stats_model.c:1768-1824`), read
   `author/cpage/npage` from `explorer-3.db` (`books_impl`/`books_settings`
   first profile row, same rule as `finished_books`) when `betterstats.db`
   lacks a `books` row, or explicitly fall back to firmware metadata. Never
   silently set `npage=0` and drop `prior_seconds` when explorer has it.
   Prefer a grouped metadata/activity query to avoid per-book prepares; at
   minimum cache overall fallback once and add the per-book session index.
4. Update `test/test_consistency.c` to insert a midnight-crossing session for
   a book (40 s + 40 s), assert one logical session and correct average/today
   split, and assert a book with no measured speed does not display global
   pace. Add a test where `books` stats metadata is absent but explorer has
   `npage=100,cpage=100` and verify extrapolated `totalSecs` still matches
   existing formula. Keep zero-progress/missing timestamp/divide-by-zero tests.
5. Update Qt Overview labels to show `—` (or localized "no estimate") when
   `pagesPerMin <= 0`; update InkView metric drawing accordingly. Do not alter
   Streak/Calendar semantics or layout.

**Acceptance**
- A merged midnight-split session counts once in Overview average, per-book
  avg, and Completed `Sessions`; today's per-book seconds only include that
  book.
- `pagesPerMin` shown for a book equals SQL filtered to its `book_id`; missing
  pace returns 0/no estimate, not world average.
- Firmware-only completed book with `npage/cpage` in explorer still gets
  `prior_seconds` extrapolation; zero metadata produces finite non-negative
  values (no NaN/Inf).
- `make test`, `make test-asan`, `make fuzz-smoke` pass; new regression tests
  fail on pre-fix commit and pass after.

**Verification:** `make test && make test-asan && make fuzz-smoke && sh tools/check.sh`

---

## WP-02 — Updater retention, restart handshake, signature semantics, version notes

**Resolves:** AUD-104, AUD-105, AUD-110  
**Effort:** M | **Risk:** Medium | **Files:** `src/updater.c`,
`src/updater.h`, `test/test_updater.c`, `Makefile`, `CMakeLists.txt`,
`VERSION`, `README.md`, `docs/HANDOVER.md`

**Steps**
1. After successful activation in `bs_update_install()` (after 1279), prune
   `base/releases/*` other than `info->latest_version` and `previous` pointer
   target, using strict safe release-name checks and never following symlinks;
   log failures without breaking activation. Add a rollback note: retention
   failure must leave current/previous untouched.
2. Replace `sleep(2)` in `bs_update_restart()` with bounded readiness handshake:
   after launcher child starts, poll daemon PID/ready marker (or bounded
   timeout) with short sleeps; if not ready, exit non-zero and leave previous
   release selectable. Test with mock launcher, not real reboot.
3. Resolve D5 explicitly. Prefer fail-closed real signature verification with a
   documented public key; if owner accepts digest-only mode, remove the
   misleading `bs_update_verify_signature` gate/error string (or return
   `UNSUPPORTED` and show "signature not configured"), document digest-only
   trust in README/security notes. Do not leave `return 1` pretending to verify.
4. Make release-note version follow the same source of truth as `VERSION` or
   deliberately set it to the fork release notes version; if notes text is
   only for v1.3.2, rename constant to historical and add no stale text.
   Test current version `v1.5.0-fork.31` produces expected note state.
5. Update tests for pruning keeps two releases, invalid names rejected, restart
   handshake timeout/cleanup, no-op-signature decision.

**Acceptance:** only current + previous release dirs remain after update; restart
has no fixed 2 s sleep; no function claims signature verification without
doing it (or plan explicitly approved digest-only behavior); release note
version matches shipped fork or is explicitly historical; all updater tests
and ASan pass.

**Verification:** `make test && make test-asan && sh tools/check.sh`

---

## WP-03 — Real test gates for QML and untrusted archives

**Resolves:** AUD-106 (plus AUD-101/103 regression confidence)  
**Effort:** L | **Risk:** Medium | **Files:** `Makefile`,
`.github/workflows/ci.yml`, `test/fuzz/*`, `test/fixtures/*` (new),
`test/test_launcher.sh`/`test/test_stats_model.c` as needed,
`audit/resolution/LEDGER.md`, `docs/HANDOVER.md`

**Steps**
1. Add a Linux CI `qmllint` job using the pinned Qt tooling (or a documented
   `qmlformat --check` equivalent), and a QML smoke launch on the Qt builder
   where possible. At minimum parse every QML file and the QRC; do not claim
   device rendering from a pure compile.
2. Promote fuzz-smoke to real libFuzzer (or AFL++) targets for
   `opf_cover_href`/`xml_attr`, EPUB/CBZ/FB2/gzip extractors, `SHA256SUMS`
   parser, `bs_valid_*`, and release JSON parser. Add seed corpus and
   `make fuzz-smoke` fixed-duration loop; fix any crash with a saved repro.
3. Add cppcheck (curated suppression list) and coverage artifact (optional
   lcov) to CI; keep existing ASan/tripwire/ShellCheck gates.
4. Add a small Completed QML/bridge regression test or at least static qml
   lint + model bridge checks for `completedBooks`, `bookId` refresh,
   `sessionCount`, `readingDays`, `totalSecs`.
5. Write a benchmark harness (10k sessions / 500 books) with wall time/RSS
   baseline in `test/bench/`, record numbers in handover; fail only on
   regression threshold, not hardware noise.

**Acceptance:** CI exposes qmllint/cppcheck/coverage/fuzz results; fuzz-smoke
or libFuzzer runs zero crashes for fixed time; QML resource loads in CI or
explicit UNVERIFIED documented; benchmark baseline recorded.

**Verification:** `make test && make test-asan && make fuzz-smoke && sh tools/check.sh`
plus CI green on a pushed branch.

---

## WP-04 — Remove or integrate dead foundations and artifact hygiene

**Resolves:** AUD-108, AUD-111 (secondary AUD-109 cleanup)  
**Effort:** M | **Risk:** Low | **Files:** `src/bs_log.*`, `src/bs_time.*`,
`src/bs_check.h`, `src/bs_validate.*`, `src/updater.c`, `src/tracker.c`,
`src/stats_model.c`, `to_install/`

**Steps**
1. Decide per foundation: integrate `bs_log_write` into updater/daemon log
   rotation, use `bs_time` in tracker/streak day boundary, use `bs_check.h`
   checked `sqlite3_step` paths and `bs_valid_relative_filename/cache_key` in
   production validators; or delete unused APIs and tests so there is one
   implementation. Do not leave compiled-but-uncalled modules.
2. Convert `to_install/` release artifacts to release assets or mark clearly as
   generated snapshots; add a checksum manifest/script to refresh them so they
   cannot silently lag `VERSION`/HEAD. Keep upstream reference ZIP legal and
   separate from fork install.
3. Update README/HANDOVER/ledger and line count/file map; no behavioral change
   in this WP.

**Acceptance:** no orphan foundation symbols outside tests; artifact paths and
version/checksum are reproducible from one script; docs reflect one source of
truth.

**Verification:** `grep -R` callsite audit, `make test`, `make test-asan`,
`sh tools/check.sh`, `git status` clean.

---

## WP-05 — Complete the supplied plan before claiming full closure

**Resolves:** AUD-107 (process blocker)  
**Effort:** S (human input) | **Risk:** Low

Obtain the missing WP-10 through WP-17 sections of `RESOLUTION_PLAN_v2.md`
from the owner (or confirm the file is intentionally limited to WP-00..09 and
update the plan/ledger wording accordingly). Until received, record them as
`NOT DEFINED`; do not invent findings or mark the overall audit closed.

---

## Guardrails for the executing agent

- Do not modify files outside the current WP's list; commit one WP at a time.
- Do not rewrite published history or force-push `main`/`resolution/main`.
- Run `make test` + ASan + `tools/check.sh` after each code WP; cross-build
  through CI on Linux because this host has no Docker/Qt runtime.
- Never weaken tests/gates to green; add a regression test that fails before a
  fix for every CONFIRMED bug.
- Preserve existing extrapolation math (`prior_seconds` formula and
  `book_seconds + prior_seconds`) when fixing scoping; change only what is
  displayed/which rows are counted.
- Report UNVERIFIED rather than assert device behavior from static code.

## Human decisions required before execution

- D5 signing: real Ed25519 verification vs digest-only mode wording.
- Session definition for `Sessions` (recommended logical merge).
- Missing-speed Overview display (recommended "no estimate", not global).
- Missing-plan WP-10..17 content; whether generated install binaries remain in
  tracked repo.
- Whether QML runtime smoke can be added to pinned SDK builder or needs a
  device test harness.

## Test Strategy & Golden-Path Smoke Test

1. `make test`, `make test-asan`, `make fuzz-smoke`, `sh tools/check.sh` on
   Linux CI; no warnings on project sources.
2. Model fixture: two books, one midnight split 40+40 s, one long session,
   completed book with partial tracked pages and `npage=100`; assert Overview
   per-book today=own only, logical sessions=1, Completed total=extrapolated
   `book_seconds+prior_seconds`, days distinct local dates, no NaN/Inf/neg.
3. Qt/InkView manual: install fork v1.5.0-fork.31 bundle, open Completed, tap
   completed book detail, finish a book and observe Overview carousel/stats
   scoped, cross midnight boundary in fixture/TZ, missing cover fallback, empty
   Completed state, live completion/session edit refresh.
4. Updater mock: keep current+previous dirs only, restart readiness timeout,
   digest/signature mode as decided, release notes matching fork version.

## Quick Wins

- Merge raw per-book session count with existing logical CTE (AUD-101).
- Stop copying global fallback speed into displayed `pagesPerMin` (AUD-102).
- Fix `BETTERSTATS_RELEASE_NOTES_VERSION` or remove stale constant (AUD-110).
- Delete or integrate `bs_log`/`bs_time`/`bs_check` stubs (AUD-108).
- Add qmllint/cppcheck step to CI; no app code risk (AUD-106).
