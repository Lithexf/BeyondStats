# Audit pass 2 — working notes (read-only)

Date: 2026-12-21. HEAD `7c0b722` on `resolution/main` (same as `main`). Prior
reports: `AUDIT_REPORT.md` (audit 1), `RESOLUTION_PLAN_v2.md` (truncated at
WP-09). Current source profile: 25 C files/11,550 lines, 7 QML/2,129,
4 C++/920, 35 commits.

## Confirmed observations checked directly in source

1. `enrich_book_activity` SQL (`stats_model.c:1609-1639`) counts raw positive
   session rows as sessions and averages raw rows >60 s. It does not use the
   midnight-split merge CTE in `stats_overall` (`stats_db.c`). Midnight-split
   reading therefore increments Completed/Overview session count twice and
   can drop the session from per-book average.
2. `enrich_book` copies fallback all-books `pages_per_minute` into
   `out->pages_per_min` (`stats_model.c:1675-1677`). `OverviewTab.qml:285-287`
   labels it "This book pages per hour"; a book with no measured speed shows
   the global pace.
3. `bs_load_completed_books` only reads `author,cpage,npage,cover` from stats
   DB `books` (`stats_model.c:1794-1810`), defaulting them to 0 when absent;
   `enrich_book(..., NULL, ...)` gets no cover and `npage=0` skips prior-time
   extrapolation. `tracker_recover()` is called only in daemon startup
   (`daemon.c:445`), so firmware-only completions can be under-estimated until
   daemon has run.
4. Updater still has fixed `sleep(2)` in restart (`updater.c:1312`), only
   removes stage/final/stale files at known paths; no retention of last two
   release dirs, no PID handshake. Ledger already marks WP-04 partial
   (`audit/resolution/LEDGER.md:45-56`).
5. Signature gate `bs_update_verify_signature` returns 1 unconditionally
   (`updater.c:242-246`) and is invoked after digest (`:1087`). This is a hook,
   not signature verification; error message suggests otherwise.
6. fuzz-smoke (`test/fuzz/fuzz_smoke.c:22-33`) runs validators only; no
   extractor/release parser targets or seed corpus, no real libFuzzer/AFL.
   CI (`.github/workflows/ci.yml:27-45`) has no qmllint/cppcheck/coverage.
7. `bs_log.c` has no production callers; `bs_check.h` no includes; `bs_time.c`
   only tests call; `bs_valid_relative_filename/bs_valid_cache_key` only
   tests/fuzz. Dead foundation cost and maintenance risk.
8. Completed loader loops each finished book and runs metadata + activity
   queries per item (`stats_model.c:1780-1813`), plus `resolve_cover` per item;
   N+1 pattern and synchronous bridge call on every dataChanged.
9. `BETTERSTATS_RELEASE_NOTES_VERSION="v1.3.2"` is hardcoded in Makefile/CMake
   while VERSION is `v1.5.0-fork.31`; release notes will not be shown for the
   fork build and the constant can drift again.
10. `audit/RESOLUTION_PLAN_v2.md` ends at WP-09 (461 lines) but references
    WP-10–17; `audit/resolution/LEDGER.md:99-103` records them NOT DEFINED.

## Commands run (read-only)

`git ls-files`, `git log`, `git rev-list --count`, `git status`, file reads,
`Select-String`/grep, directory listings. No tests run in this read-only pass
to avoid writing `build/`; no source files touched. Only `audit/` files were
written.
