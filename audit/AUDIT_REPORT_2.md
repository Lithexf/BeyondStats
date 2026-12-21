# Better Stats — Lead Code Audit 2

**Date:** 2026-12-21  
**Audited commit/branch:** `7c0b7229791a17829e2b467b321ac7d39dc35b8d` / `resolution/main` (mirrored at `main`)  
**Previous audit:** `audit/AUDIT_REPORT.md` (v1) and `audit/RESOLUTION_PLAN_v2.md`  
**Mode:** read-only source/config audit. Only files inside `audit/` were written.

## Executive Summary

Do not call this a clean, fully audited release yet. The build and packaging
pipeline is materially stronger than audit 1, and the previous audit's most
obvious blockers are fixed. However the newly added Completed/Overview feature
has a confirmed high-severity session-count inconsistency and a confirmed
per-book metric fallback that leaks other books' pace. The v2 remediation plan
is itself truncated after WP-09, and runtime/QML/device behavior has not been
exercised by an automated test. Ship-blocking risk: statistics that are
visibly wrong for midnight-crossing sessions and for books without measured
speed.

## Delta Since Last Audit

**Resolved / improved since audit 1 (verified in current source):**
- Launcher `packaging/BetterStats.app` exists, is tracked, has crash-loop guard
  and launcher tests; `.gitattributes` enforces LF; C11/CMake/vendored build
  are wired.
- OTA URLs point to the fork default, mandatory digest and checksums enforced,
  prior pointer and kill switch added; SHA parser/path validators hardened.
- Vendored SQLite upgraded to 3.55.0 and miniz to 3.1.2, moved to `vendor/`.
- Tracker default journal is TRUNCATE (WAL opt-in), backup before migration and
  5 s busy timeout; daemon uses `CLOCK_MONOTONIC`, self-pipe/flock/inotify/reader
  presence tests present.
- Dead currentBook/current-book/stats_book APIs removed from previous pass;
  Year tab removed and Completed grid/detail implemented in Qt and InkView.
- CI now includes ASan/UBSan, tripwires, fuzz-smoke and ShellCheck; upstream
  reference release is archived under `to_install/`.

**Still open / partial from v2 (carried forward):**
- WP-04 updater retention + deterministic restart handshake and WP-02
  cppcheck/QML-lint/coverage gates remain partial (`audit/resolution/LEDGER.md`).
- WP-07 real fuzzing and WP-08 benchmark are not present; fuzz-smoke only
  covers validators.
- WP-10–WP-17 are absent from the 461-line `RESOLUTION_PLAN_v2.md`.

**New findings introduced since last audit:** AUD-101–AUD-111 below (mainly
Completed/Overview scoping, signature no-op, stale release-note version,
foundation dead code and N+1 query pattern).

**Regressed:** no prior fix was observed to have been reverted in reviewed
code. QML/device runtime is unverified, so a visual regression cannot be ruled
out.

## Health Scorecard

| Area | Score | One-line justification |
|---|---:|---|
| Build & Reproducibility | 8/10 | Pinned Docker SDK/builder, vendored libs, green CI config; no local build rerun this read-only pass. |
| Security | 7/10 | OTA repo/digest/path validation hardened; no real signature verification and device-local trust assumptions remain. |
| Correctness | 6/10 | Core tracker/model tests broad, but new Completed session semantics and per-book pace fallback are demonstrably inconsistent. |
| Architecture & Maintainability | 5/10 | Two god files, duplicate session SQL, unused foundations, and incomplete plan/ledger. |
| Data & Persistence | 7/10 | TRUNCATE default, migration backup and busy timeout added; raw-row vs logical-session divergence remains. |
| Performance | 6/10 | Bounded queries/cover limits and indexes present; Completed list does per-book metadata/activity queries synchronously. |
| DevEx & Operations | 7/10 | CI, ASan, ShellCheck, runbook/ledger strong; no QML/CDB runtime gate, no benchmark or complete fuzzing. |

## Top 5 Systemic Root Causes

1. **God modules patched incrementally** (`inkview/main.c` ~2,637 lines,
   `stats_model.c` ~2,124) make duplicated definitions and regressions hard to
   see.
2. **No single definition of a logical session:** `stats_overall` merges
   midnight splits; new per-book code counts raw rows.
3. **Fallback values are presented as scoped facts** (global pages/min reused
   as "this book" pace; stats-table metadata assumed when firmware-only rows
   exist).
4. **Automation validates compilation and C host paths, not QML/device/state
   behavior:** no qmllint/runtime test, fuzz fails to reach extractors.
5. **Documentation/plan drift after rapid iteration:** truncated v2 plan,
   stale release-note constant, dead foundation modules and version/churn churn.

## Findings Summary

| Severity | Count |
|---|---:|
| CRITICAL | 0 |
| HIGH | 1 |
| MEDIUM | 6 |
| LOW | 3 |
| INFO | 1 |
| **Total** | **11** |

By category: A=0 B=4 C=1 D=3 E=0 F=1 G=2 H=0 (primary category per finding).

## Full Findings (severity order)

### [ID: AUD-101] Midnight-split sessions are double-counted and misaveraged per book
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B — Correctness & runtime failures
- **Location:** `src/stats_model.c:1609-1639` (`enrich_book_activity`), compare `src/stats_db.c:52-106` (`stats_overall`)
- **Evidence:** `SUM(CASE WHEN active_seconds>0 AND recovered=0 THEN 1 ELSE 0 END)` and `AVG(CASE WHEN active_seconds>60 ... END)` run directly on `sessions WHERE book_id=?1`; no `LAG(end_time)`/midnight merge.
- **What's wrong:** `tracker.c` intentionally stores one read session as two rows when it crosses local midnight. `stats_overall` reconstructs logical sessions; new per-book Overview and Completed counters count both raw rows. A 40 s + 40 s split (80 s logical) is counted as 2 sessions and excluded from per-book average (`each <= 60`), while Overview's overall average sees 1.
- **Impact:** Completed detail shows inflated `Sessions`; Overview shows contradictory per-book averages for any reader who reads past midnight. User-visible core statistics are wrong.
- **Root cause / vibe-code pattern:** New feature query written ad hoc against raw `sessions` instead of reusing the established logical-session CTE.
- **Related findings:** AUD-102, AUD-106.

### [ID: AUD-102] "This book pages per hour" falls back to all-books average
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B — Correctness & runtime failures
- **Location:** `src/stats_model.c:1675-1677`, `qt/qml/OverviewTab.qml:281-287`, `inkview/main.c` Overview metric drawing
- **Evidence:** `if (pages_per_minute <= 0) pages_per_minute = fallback_pages_per_min; out->pages_per_min = pages_per_minute;` then UI `((tab.book.pagesPerMin || 0) * 60).toFixed(0)` labelled "Dieses Buch Seiten pro Stunde / This book pages per hour".
- **What's wrong:** For a displayed book with no measured page speed, the value shown is the all-books overall `pages_per_min` computed in `bs_load_reading_books`/`bs_load_completed_books`, not data filtered to that book ID. Only the extrapolation `prior_seconds` estimate has a documented reason to use the global fallback.
- **Impact:** Overview violates the new requirement that displayed-book stats never borrow other books' data; a newly started book can show a confident but unrelated reading pace.
- **Root cause / vibe-code pattern:** One local variable serves both an intentional cold-start estimation fallback and a supposedly book-scoped display metric; the display path was not separated.
- **Related findings:** AUD-101.

### [ID: AUD-103] Completed extrapolation is skipped for firmware-only completions
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED (code path; frequency depends on daemon timing)
- **Category:** E — Data & persistence
- **Location:** `src/stats_model.c:1794-1813` (`bs_load_completed_books`), `src/daemon.c:445` (`tracker_recover`), `src/stats_model.c:1768-1824`
- **Evidence:** metadata query `SELECT IFNULL(author,''),IFNULL(cpage,0),IFNULL(npage,0), IFNULL(cover,'') FROM books WHERE book_id=?1` on `context->stats`; callers leave `cpage=0,npage=0` if absent, then `enrich_book(..., NULL, ..., 0, 0, 1, ...)`. `tracker_recover()` is called only from `run_daemon()`, not `bs_context_open()`.
- **What's wrong:** `finished_books()` includes firmware completions directly from `explorer-3.db`, but Completed enrichment depends on a pre-existing `books` row in `betterstats.db` for `cpage/npage` and page ratio. If the daemon has not yet recovered that metadata (first launch, daemon stopped, imported history), `npage==0` disables `prior_seconds` and the UI shows only raw partial time or zero.
- **Impact:** Violates the requirement that completed-book hours preserve/extrapolate total time; history appears undercounted until a daemon recovery happens.
- **Root cause / vibe-code pattern:** Partial metadata join with silent zeros across two databases; recovery lifecycle assumed rather than guaranteed in loader.
- **Related findings:** AUD-101, AUD-109.

### [ID: AUD-104] OTA retention and deterministic restart handshake remain unimplemented
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** G — DevEx, build & operations
- **Location:** `src/updater.c:1269-1312`, `audit/resolution/LEDGER.md:45-56`
- **Evidence:** successful install only writes current `previous` pointer; no release-directory cleanup appears adjacent to activation, and restart path still uses `sleep(2); execl("/bin/sh", ...)`. Ledger WP-04 explicitly says "Not added: pruning old release directories and replacement of restart delay with a PID handshake."
- **What's wrong:** Every update leaves all old `releases/<version>/` directories, growing device storage; restart relies on a hard-coded sleep rather than waiting for launcher/daemon handshake, so slow firmware can race or reboot before readiness.
- **Impact:** Long-term storage bloat on constrained e-readers and occasional failed/manual restarts after OTA.
- **Root cause / vibe-code pattern:** Sequential patch plan partially completed; operational edge tasks deferred without a tracked issue.
- **Related findings:** AUD-107.

### [ID: AUD-105] `bs_update_verify_signature()` is a no-op gate named as verification
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** C — Security
- **Location:** `src/updater.c:242-246` (definition), `src/updater.c:1087-1090` (call/message)
- **Evidence:** `int bs_update_verify_signature(const char *path) { (void)path; return 1; }`; install errors with `"Release signature verification failed"` if it returns false.
- **What's wrong:** No signature is checked; the function unconditionally succeeds. The actual integrity gate is HTTPS plus GitHub digest plus checksum files. Naming/call-site error message can mislead maintainers or reviewers into believing release signing exists.
- **Impact:** Supply-chain protection depends entirely on GitHub account/API TLS and digest; a compromised release asset with matching digest and checksums is accepted. At minimum this is a fake verification claim in code.
- **Root cause / vibe-code pattern:** Placeholder hook added to satisfy a plan checkbox; no explicit "not implemented" refusal or documentation in code.
- **Related findings:** AUD-104.

### [ID: AUD-106] Quality gates do not reach QML runtime or archive/parser fuzzing
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** G — DevEx, build & operations
- **Location:** `test/fuzz/fuzz_smoke.c:1-37`, `.github/workflows/ci.yml:24-46`, `Makefile:103-110`, `audit/resolution/LEDGER.md:26-40,75-92`
- **Evidence:** fuzz-smoke only calls `bs_valid_release_name`, `bs_valid_relative_filename`, `bs_valid_zip_entry_name`, `bs_valid_cache_key`, `bs_parse_date_strict`; CI has no qmllint/cppcheck/coverage command or QML launch. Ledger marks WP-02/WP-07 partial and WP-08 benchmark not added.
- **What's wrong:** The high-risk attack surface (EPUB/EPUB/OPF XML, CBZ/FB2/gzip extractors, releases ZIP/JSON/SUM parser) is not fuzzed; QML binding/runtime errors can compile fine yet fail on device. Tests added for Completed only cover one normal/mild fixture in `test_consistency.c`, not UI behavior.
- **Impact:** Regressions in the feature just delivered or archive parsers can reach release with a green CI run.
- **Root cause / vibe-code pattern:** "Smoke" placeholders treated as completed fuzz/lint gates; no device/UI test feedback in repo.
- **Related findings:** AUD-101, AUD-103.

### [ID: AUD-107] Resolution plan v2 is truncated while claiming WP-10 through WP-17
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** G — DevEx, build & operations
- **Location:** `audit/RESOLUTION_PLAN_v2.md:1-10,461`; `audit/resolution/LEDGER.md:99-103`
- **Evidence:** document ends at `### WP-09` verification line 461; intro/strategy references WP-10..17; ledger states "NOT DEFINED".
- **What's wrong:** An executing agent/auditor cannot validate or implement work packages absent from the artifact. The ledger cannot truthfully mark the full plan done; completion claims are limited to visible WP-00–09.
- **Impact:** Unknown/unreviewed requirements remain; stakeholders may think the repository was fully audited against an end-to-end plan when it was not.
- **Root cause / vibe-code pattern:** Long generated plan exported/truncated without validating completeness; scope tracking in prose only.
- **Related findings:** AUD-106.

### [ID: AUD-108] Foundation modules are dead code in production
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** D — Architecture & maintainability
- **Location:** `src/bs_log.h/.c`, `src/bs_time.h/.c`, `src/bs_check.h`, `src/bs_validate.c` (some functions)
- **Evidence:** read-only search over `src/`, `qt/src/`, `inkview/` finds `bs_log_*` definitions only, `bs_time_*` definitions/tests only, `bs_check.h` no include; `bs_valid_relative_filename`/`bs_valid_cache_key` only tests/fuzz.
- **What's wrong:** New shared-foundation code was added and compiled but production paths still use ad-hoc logging/time/validation helpers (`updater.c` own log writer, tracker local day helper, local path checks). Maintenance cost doubles if both diverge.
- **Impact:** No immediate user failure, but code size/confusion and future fixes may be applied to the unused copy.
- **Root cause / vibe-code pattern:** Plan-driven parallel abstraction added without completing migration; dead-code acceptance not enforced.
- **Related findings:** AUD-110.

### [ID: AUD-109] Completed list performs N+1 metadata/activity queries and synchronous UI loading
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** F — Performance
- **Location:** `src/stats_model.c:1776-1813`, `src/stats_model.c:1609-1639`, `qt/src/stats_bridge.cpp` `completedBooks()` call path, `qt/qml/CompletedTab.qml:20`
- **Evidence:** `for (size_t i = finished.count; i > 0; --i)` calls `finished_books()` cover resolution per item, then `sqlite3_prepare_v2(... FROM books WHERE book_id=?1)` and `enrich_book()`→`stats_book_progress()` + `enrich_book_activity()` per book; `CompletedTab.refresh()` calls this synchronously on visible/dataChanged.
- **What's wrong:** Work is O(books) SQLite statements and cover reads; a large library will block the Qt GUI thread during refresh. No index on `sessions(book_id,end_time)`? (`idx_sessions_end_time` only end_time; book_id PK is composite with start_time, so per-book activity scans still filtered but repeated).
- **Impact:** UI freeze/CPU/IO bursts on a low-power PocketBook with many finished books; battery/flash churn on every data change.
- **Root cause / vibe-code pattern:** Feature loop written per item instead of single grouped query; acceptable for tiny fixtures, risky for real library.
- **Related findings:** AUD-103.

### [ID: AUD-110] Release-notes version is stale relative to fork version
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** D — Architecture & maintainability
- **Location:** `Makefile:98,135`, `CMakeLists.txt:48,77`, `VERSION`, `src/updater.c:43-53`
- **Evidence:** `VERSION` is `v1.5.0-fork.31`, but all build definitions pass `BETTERSTATS_RELEASE_NOTES_VERSION='"v1.3.2"'`; updater compares current release with that constant.
- **What's wrong:** The new fork build version is not matched by the release-notes version/message, so notes for the shipped v1.5 fork are not shown and the old hardcoded version will drift again. This repeats a prior audit class of bug with a new constant.
- **Impact:** Upgrade communication disappears; if a future version happens to match v1.3.2 prefix, wrong upstream notes could be displayed.
- **Root cause / vibe-code pattern:** Version string duplicated across build configs and release-note source instead of single source of truth.
- **Related findings:** AUD-108.

### [ID: AUD-111] Release/reference binary artifacts are tracked in source tree
- **Severity:** INFO
- **Confidence:** CONFIRMED
- **Category:** D — Architecture & maintainability
- **Location:** `to_install/` (fork ZIP/ELF tree, upstream official ZIP/metadata)
- **Evidence:** git tracks `to_install/fork-better-2-stats-v1.5.0-fork.31/` (ZIP + binaries) and `to_install/original-upstream-v1.4.5/BetterStats-v1.4.5.zip` (~2 MB); upstream extracted ELFs are ignored locally due push-protection false positives.
- **What's wrong:** Build outputs are committed to source history (deliberate for test install convenience), increasing clone size and making stale artifacts look like source-of-truth releases; two bundle names are maintained manually.
- **Impact:** Repository bloat and risk of testing stale binary after code changes; not a runtime bug.
- **Root cause / vibe-code pattern:** Convenience artifact copying replaced release publishing process.
- **Related findings:** AUD-107.

## Open Questions for the Human Owner

1. Should a midnight-split logical read count as **one** session in Completed
   detail (recommended, matches `stats_overall`), or two raw recorded rows?
2. When a book has no measured page speed, should "This book pages/hour" show
   **no estimate/—** instead of the all-books fallback (recommended for strict
   scoping), while `prior_seconds` may still use the existing estimate?
3. Should completed books with no recovered page metadata show raw tracked time
   only, or should the UI explicitly label it "tracked time only (metadata
   unavailable)"?
4. Do you require cryptographic release signatures, or is fork GitHub digest +
   checksum integrity acceptable (D5)? If signatures required, supply key
   management/verification requirements; current function must not remain a
   silent no-op.
5. Where is the rest of `RESOLUTION_PLAN_v2.md` WP-10–WP-17? Until supplied,
   those items cannot be audited/closed.
6. Are generated install ZIPs meant to stay tracked in git long-term? If yes,
   add refresh/check automation; if no, publish as release assets.

## What Was NOT or Could NOT Be Verified

- No host tests were rerun in this pass because the audit is read-only and
  `make test` writes build outputs outside `audit/`; only earlier tracked code
  and config were inspected. `make qt`, `make hardfp`, `make package` and QML
  runtime were not run on this Windows host (no Docker/device).
- PocketBook device rendering, e-ink UI layout, actual reading DB behavior,
  network OTA against GitHub, and hard-float runtime on firmware remain
  unverified.
- No real EPUB/FB2/CBZ malformed corpus execution or sanitizer rerun in this
  pass; findings about fuzz coverage are static source facts.
