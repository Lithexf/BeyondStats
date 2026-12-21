# BeyondStats — Lead Code Audit 3

**Date:** 2026-12-21  
**Audited commit:** `b6226f34e478a0db7fa5224aaba124adfd93e5e8` (`main`, 54 total commits)  
**Prior outputs:** `AUDIT_REPORT.md`, `AUDIT_REPORT_2.md`, `RESOLUTION_PLAN_2.md`  
**Mode:** strictly read-only source/config inspection; only `audit/` files written.

## Executive Summary

**Not ready to call clean without caveats.** The product rebrand and the new
Streak/Completed hour unification are implemented and prior CI evidence says the
build passes. The rebrand itself left the old installation coexisting with the
new one: old autostart hook, old launcher registration, old app binaries and a
non-atomic data-directory migration. This is the dominant current risk for the
owner's existing reader, not a fresh install. Fresh installs are coherent.
Ship-blocking for upgrades until the legacy hook/icon cleanup and migration
failure handling are fixed or an explicit clean-uninstall step is mandated.

## Changes Since Audit 2

- **Implemented:** Completed↔Streak hours now share
  `estimate_prior_seconds()`/`enrich_finished_book()`; period allocation is
  proportional by recorded seconds on each local date. New tests cover current
  period, cross-month and cross-year allocation. AUD-101 and AUD-102 are fixed;
  AUD-103 firmware-only metadata fallback remains.
- **Implemented rebrand:** product strings, launcher/QML resources, install
  paths, executable names, environment variables and default OTA repository are
  now `BeyondStats`/`beyondstats`; version is `v1.5.4-fork.54` matching the
  54th commit; `to_install/beyondstats-v1.5.4-fork.54/` is complete and hash
  validated. Legacy stats directory migration was added to the launcher.
- **Implemented docs:** README tightened with fork highlights and ASCII layout;
  docs reorganized under `docs/`; resolution history under `audit/resolution/`.
- **Carried open:** AUD-103 (firmware-only completed metadata), AUD-104
  (updater retention/restart), AUD-105 (signature no-op), AUD-106 (QML/fuzz
  gates), AUD-107 (missing WP-10..17), AUD-108 (dead foundations), AUD-109
  (N+1), AUD-110 (release-notes version), AUD-111 (tracked binaries).
- **New:** AUD-112 through AUD-117 below, mostly rebrand upgrade/migration and
  the performance cost of the new hourly allocation.

## Health Scorecard

| Area | Score | Reason |
|---|---:|---|
| Build & Reproducibility | 8/10 | CI packaging evidence good; no audit-time rerun (read-only). |
| Security | 6/10 | OTA digest/path hardening retained; no real signature; old hook can keep running old code. |
| Correctness | 7/10 | Completed/Streak hours unified and tested; allocation adds per-book work; firmware-only metadata gap remains. |
| Upgrade / Migration Safety | 3/10 | Old autostart, icon/app entry and DB migration are only partially cleaned/non-atomic. |
| Architecture & Maintainability | 5/10 | God modules, duplicate compatibility literals, dead modules, truncated plan. |
| Performance | 5/10 | Streak now enriches every finished book synchronously on every reload. |
| DevEx & Operations | 7/10 | Strong CI; missing QML runtime/fuzz/extractor/benchmark gates. |

## Findings (ordered by severity)

### [ID: AUD-112] Rebrand leaves the old autostart hook and app active
- **Severity:** HIGH
- **Confidence:** CONFIRMED (code; affects upgraded installs)
- **Category:** B/E — correctness, migration/data
- **Location:** `src/autostart.c:22-43,404-487`, `packaging/BeyondStats.app` install/migration flow, old release package path
- **Evidence:** New code owns only handler `beyondstats-handler.app` and marker `# BeyondStats autostart v3`. `patch_handler_config()` only recognizes the passed new handler name; no code removes legacy `betterstats-handler.app` or its `extensions.cfg` references. The launcher migrates data but does not remove `applications/BetterStats.app` or `applications/betterstats`.
- **Impact:** On an upgraded reader, opening an EPUB/FB2/CBZ can still run the old handler and old BetterStats app/daemon. The old daemon recreates `system/pbreadstats`, writes a second history DB, and may keep old behavior; new app displays migrated data that no longer receives those sessions. Users can see duplicate apps and split/losing statistics.
- **Root cause:** Brand rename changed identifiers without a one-time migration for runtime registrations/artifacts.
- **Fix:** On first BeyondStats launch, atomically remove legacy handler when owned by old marker, remove old handler references via safe config patch, optionally archive old app folders, and remove old launcher entry. Test upgrade fixture end-to-end.

### [ID: AUD-113] Legacy launcher entry/icon is never removed
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B/G
- **Location:** `src/app_icons.c:205-258,` `src/autostart.c`, `views` logic
- **Evidence:** `bs_icons_install()` sets `$.applications.U_beyondstats` and appends that id. It never `json_remove`s `U_betterstats` or removes the old id from group arrays/files. Old `applications/icons/betterstats*.bmp` remain on disk after upgrade.
- **Impact:** Existing readers can show both old BetterStats and new BeyondStats icons/app entries; old icon may launch the stale legacy app (see AUD-112). The new logo can appear installed but user still sees an old BetterStats icon.
- **Root cause:** Additive registration only; no cleanup for the renamed identifier.
- **Fix:** In shared icon installer remove old entry from applications and every group's apps array via JSON functions, delete owned legacy BMPs after successful replacement, add reuse/upgrade test.

### [ID: AUD-114] Data-directory migration is non-atomic and silently falls back to empty stats
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** E/G
- **Location:** `packaging/BeyondStats.app:10-22`
- **Evidence:** `mv "$legacy_dir" "$stats_dir" 2>/dev/null || :` ignores failure. Then each of `betterstats.db`, `-wal`, `-shm` is moved separately, ignoring failure. Migration runs only if new dir does not exist; if it exists without DB, old dir is never merged. No marker/rollback.
- **Impact:** A full disk, interrupted move, existing empty new directory, or failure moving WAL/SHM can make history appear lost/corrupt. Silently swallowed errors make diagnosis impossible.
- **Root cause:** Shell filesystem migration without transaction/fallback logging.
- **Fix:** Fail visibly/log, refuse to run new daemon on partial migration, move WAL/SHM before/atomically as a database group and verify existence/size before deleting old; add tests for rollback/failed move and already-existing destination.

### [ID: AUD-115] OTA upgrade from the first fork releases is incompatible with the renamed package
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED from old/new code/package layout
- **Category:** G/B
- **Location:** prior `fork_update2` package vs current `src/updater.c:64-75,538,1146-1165`, `Makefile`; release titles currently still `fork-better-2-stats-*`
- **Evidence:** Old binaries validate `applications/betterstats/...`, `BetterStats.app` and `BetterStats-*.zip`/`betterstats-*` names; new release package uses `applications/beyondstats/...`, `BeyondStats.app`, `BeyondStats-v1.5.4-fork.54.zip` and `beyondstats-*`. No migration shim or in-app instruction is present. GitHub releases still show old release names for fork_update1/2.
- **Impact:** Existing users selecting Check now in old app cannot install this release; they need a manual USB install and cleanup. Release discoverability is inconsistent.
- **Root cause:** Rebrand changed package contract without an old→new release bridge.
- **Fix:** Document mandatory manual upgrade path in release body/README; ideally old-name compatibility shim or small bootstrap release; create new release title/asset `BeyondStats-v1.5.4-fork.54` after tagging correct commit.

### [ID: AUD-116] Streak hour allocation now enriches every finished book on every reload (N+1)
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** F — performance
- **Location:** `src/stats_model.c:1912-2040` (`add_finished_book_hour_allocation`), `enrich_finished_book()`/`enrich_book()`, `bs_load_year()`
- **Evidence:** For each finished entry, allocation calls `enrich_finished_book` → `enrich_book` (stats_book_progress + stats_book_activity + cover/metadata) and then up to two local-time period SUM queries. Streak reloads on every `dataChanged`; Qt refresh is synchronous.
- **Impact:** Large libraries (hundreds/thousands completed) make Streak refresh slower and cause GUI stalls/battery/io; audit-2 AUD-109 N+1 count is now on the hot Streak path too.
- **Root cause:** Reusing full Completed enrichment for hour-only calculation; per-book prepares instead of one grouped query.
- **Fix:** Add a grouped completed-book activity query returning recorded seconds and prior estimates per book for requested year/month; reuse same helper math; cache by DB signature.

### [ID: AUD-117] Release-notes version constant still stale; version identity remains duplicated
- **Severity:** LOW/MEDIUM
- **Confidence:** CONFIRMED
- **Category:** D/G; carried AUD-110
- **Location:** `Makefile:101,138`, `CMakeLists.txt:49,79`; `src/updater.c:43-53`; `VERSION`
- **Evidence:** `VERSION=v1.5.4-fork.54`, but both build files still define `BEYONDSTATS_RELEASE_NOTES_VERSION="v1.3.2"`.
- **Impact:** What's-new notes for v1.5.4 fork never show; hardcoded constant can drift again. Product version numbering convention changed to commit count, making stale constant easier to miss.
- **Root cause:** Version strings duplicated instead of derived from VERSION/release metadata.
- **Fix:** Remove stale constant or derive release-note version from VERSION/single generated header; update tests.

### Carried-forward findings still open

- **AUD-103 (MEDIUM):** completed extrapolation still reads `cpage/npage` only from stats DB `books`; firmware-only completions under-estimated until daemon recovery. `tracker_recover` only daemon startup.
- **AUD-104 (MEDIUM):** updater still fixed `sleep(2)` restart and no pruning of old release dirs (ledger WP-04 partial).
- **AUD-105 (MEDIUM):** `bs_update_verify_signature()` remains unconditional `return 1`; no cryptographic verification.
- **AUD-106 (MEDIUM):** CI has no QML runtime/lint or real extractor fuzz; fuzz smokes validators only.
- **AUD-107 (MEDIUM):** `audit/RESOLUTION_PLAN_v2.md` still ends at WP-09 while naming WP-10..17.
- **AUD-108 (LOW):** `bs_log.c`, `bs_time.c`, `bs_check.h` still no production callers (some validators only tests/fuzz).
- **AUD-109 (LOW/MEDIUM):** completed loader N+1 remains; worsened by AUD-116.
- **AUD-111 (INFO):** generated binary bundles/RARs remain tracked under `to_install/`; working tree clean after rebrand commit.

## Verification Observed

CI run `50876819954` on `cf0003f` (the rebrand code commit) reported Host tests
success and Build/package success. The subsequent bundle commit `b6226f3` added
only `to_install` artifacts/docs. This audit did not rerun tests/build because
`make test` writes outside `audit/` and the prompt is read-only.

## Open Questions / Decisions for Owner

1. Do you want automatic legacy app/handler cleanup on first BeyondStats launch
   (recommended), or require users to uninstall old BetterStats manually?
2. Is a breaking manual update acceptable for the rebrand, or should a small
   compatibility bootstrap/old-name alias be published?
3. How should a failed/missing legacy stats-directory migration be surfaced?
4. What acceptance criteria close AUD-103/104/105/106/107 from previous audits?
5. Should an actual GitHub release/tag be created at `b6226f3` and old release
   labels renamed? Current GitHub releases still show fork-better-2-stats names.

## What Was NOT Verified

Device install/upgrade on a real PocketBook, QML runtime rendering, actual
on-disk migration with SQLite WAL, network OTA path, and hardware old-handler
behavior. Static code and previously reported CI results only.
