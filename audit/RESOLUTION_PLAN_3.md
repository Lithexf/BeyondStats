# BeyondStats — Resolution Plan 3

Basis: `audit/AUDIT_REPORT_3.md` at `b6226f3`. Execute in order; one WP per
commit, run host tests + ASan + tripwires after each. Do not rewrite published
history.

## WP-01 — Finish the upgrade migration (AUD-112, AUD-113, AUD-114)

**Files:** `packaging/BeyondStats.app`, `src/autostart.c`,
`src/app_icons.c`, `test/test_launcher.sh`, `test/test_icons.c`,
`test/test_autostart.c`.

1. Replace the forgiving `mv ... || :` migration with a verified operation:
   move old DB/WAL/SHM as a checked group (or use SQLite backup/recovery),
   set a migration marker, refuse/log visibly if a partial migration exists,
   and test success, destination-already-exists, and failed move paths.
2. Own and remove legacy `betterstats-handler.app` only when it carries the
   old owned marker; remove its `extensions.cfg` references with the existing
   safe patch parser; stop/replace old daemon before completing migration.
   Do not remove an unowned third-party handler.
3. On first launch remove old `U_betterstats` from `view.json` applications
   and from every group, delete owned old `applications/icons/betterstats*.bmp`
   only after new files validate, and remove/archive old BetterStats app
   folders only after new launch is confirmed. Test with old+new fixture.
4. Add an upgrade test (old layout → launch new launcher → one handler, one app
   entry, migrated DB and WAL, no old daemon path).

**Acceptance:** existing reader shows only BeyondStats, old sessions continue
updating same DB, no old handler starts after reboot, failed migration never
looks like empty stats.

## WP-02 — Rebrand release/update path (AUD-115)

**Files:** `README.md`, `FORK_CHANGES.md`, release notes, `src/updater.c` only if
an old-format compatibility or explicit refusal is needed.

1. Document manual USB upgrade/uninstall of BetterStats before BeyondStats in
   README/release notes; state old app's Check now cannot install new layout.
2. Decide a compatibility bootstrap (old asset name alias/bootstrap package) or
   fail clearly; add a test that old package shape is rejected with actionable
   message rather than silently attributed.
3. Publish release at final commit with title **BeyondStats-v1.5.4-fork.54** and
   correct ZIP asset name; update GitHub release/tag names for new release.

## WP-03 — Performance + correctness follow-up (AUD-116, AUD-103, AUD-104, AUD-105, AUD-117)

1. Extract a grouped completed-book hour query for Streak (recorded seconds
   per book, cpage/npage from explorer when stats row absent, one SQL statement
   per period), keep `estimate_prior_seconds()` as the single math helper.
   Add 500-book fixture and timing assertion/benchmark.
2. Load cpage/npage from explorer metadata when stats `books` row is absent;
   test firmware-only completed book gets `prior_seconds` without daemon run.
3. Implement updater retention (keep current+previous) and bounded restart
   handshake replacing `sleep(2)`.
4. Remove misleading `bs_update_verify_signature()` no-op or implement real
   signature verification as decided in D5; document trust model.
5. Replace stale `BEYONDSTATS_RELEASE_NOTES_VERSION v1.3.2` with VERSION-derived
   value or explicitly historical note; test v1.5.4-fork.54.

## WP-04 — Close quality/process gaps (AUD-106, AUD-107, AUD-108)

1. Add qmllint/QML smoke, cppcheck/coverage, real fuzz targets for XML/EPUB/
   CBZ/FB2/gzip/release parsers and seed corpus.
2. Remove/integrate `bs_log`, `bs_time`, `bs_check`; eliminate dead validator
   functions or call them from production.
3. Obtain missing WP-10–17 text for `RESOLUTION_PLAN_v2.md` or amend ledger to
   say it is intentionally limited to WP-00–09; never invent acceptance text.

## Guardrails / human decisions

- Do not delete legacy user data automatically without verified backup/rollback.
- Do not force old autostart to remain; a duplicate old daemon after migration
  is worse than a clear manual-uninstall requirement.
- Confirm D5 signature decision and compatibility bootstrap policy.
- Read-only audit did not rerun tests; executing agent must run `make test`,
  `make test-asan`, `sh tools/check.sh`, then CI cross-build/package.

## Quick wins

- Remove old `U_betterstats` JSON entry and legacy handler in migration (largest
  user-visible upgrade fix).
- Add README manual-upgrade warning immediately.
- Derive release-notes version from `VERSION`.
- Add grouped query/caching for Streak hour allocation.
