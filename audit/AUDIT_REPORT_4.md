# BeyondStats — Lead Code Audit 4

**Date:** 2026-12-23  
**Audited Commit:** `65078f3416783b51ed3b779dcff00c8c13f85e2b` (`main`, 68 total commits)  
**Prior Audit Report:** `audit/AUDIT_REPORT_3.md` (`b6226f3`, commit 54, 2026-12-21)  
**Mode:** Strictly read-only on codebase; only `audit/` files created/updated. All 12 host test suites (including ASan/UBSan `-Werror`), regression tripwires, and validator fuzz smoke were executed directly against `HEAD` with zero project-file modifications.

---

## Executive Summary

**Not shippable for general/OTA release yet.** Core local reading tracking (`CLOCK_BOOTTIME` + 5-min gap cap), database durability, and host ASan/UBSan tests are healthy, and the fresh USB install bundle (`to_install/live/`) passes checksum verification. However, **over-the-air updates are 100% broken** under the new `f65`/`beyondstats-f66` release naming: the updater rejects every fork release tag, mis-sorts `f99` vs `f100` and `v1.5.6-fork.59` vs `f65`, and expects a hyphenated `BeyondStats-<tag>.zip` while Release 4 ships `BeyondStats_f65.zip` under tag `beyondstats-f66`. Additionally, recent fixes introduced a `view.json` SQL regression for missing/non-standard groups, a legacy `-wal`/`-shm` sidecar corruption hazard in the launcher migration, and a 12 dp InkView Overview tap mismatch, while Qt still eagerly runs all four tabs' N+1 database queries synchronously before startup finishes. Fix WP-01 through WP-06 in `RESOLUTION_PLAN_4.md` before publishing Release 4.

---

## Delta Since Last Audit (`AUDIT_REPORT_3.md` @ `b6226f3` → `65078f3`)

### Resolved
- **AUD-103** (firmware-only completed metadata missing `cpage`/`npage`): **RESOLVED** in `5aff4bf` — `load_finished_metadata()` (`src/stats_model.c:1725-1755`) now falls back to `explorer-3.db` `books_settings`. *(Introduced per-book `explorer-3.db` reopen overhead, merged into AUD-116.)*
- **AUD-113** (legacy `U_betterstats` launcher entry never removed): **RESOLVED** in `bb5e0e0` — `src/app_icons.c:275-305` removes `U_betterstats` once `applications/BetterStats.app` is deleted; tested in `test/test_icons.c:146-177`. *(Introduced SQL edge-case bug AUD-202.)*
- **AUD-117** (stale `BEYONDSTATS_RELEASE_NOTES_VERSION="v1.3.2"` build define): **RESOLVED (build define removed)** in `5aff4bf` — removed from `Makefile` and `CMakeLists.txt`. *(Residual dead `1.3.2` strings in `src/updater.c:54-61` and uncompiled test block tracked under AUD-211 / AUD-106.)*
- **AUD-115** (BetterStats → BeyondStats cross-rebrand OTA): **OWNER-ACCEPTED / DOCUMENTED** in `README.md:68-73` as manual USB upgrade, **but superseded by CRITICAL AUD-201** (BeyondStats → BeyondStats OTA itself is broken).

### Still Open (Carried Forward)
- **AUD-116 (upgraded MEDIUM → HIGH, merged with AUD-109):** Streak and Completed N+1 query storm worsened by per-book `explorer-3.db` reopen in `load_finished_metadata()`.
- **AUD-112 (scoped HIGH → MEDIUM):** Owner opted for manual BetterStats removal, but leaving `betterstats-handler.app` in `extensions.cfg` after deleting `BetterStats.app` causes false `BS_READER_OTHER` warnings and intercepts opens.
- **AUD-104 (MEDIUM):** Updater fixed `sleep(2)` restart race, no pruning of old release dirs, unused `previous` pointer (plus InkView restart-failure state bug).
- **AUD-105 (MEDIUM):** `bs_update_verify_signature()` remains unconditional `return 1`.
- **AUD-106 (MEDIUM — worsened):** `.github/workflows/ci.yml` was deleted (`6a635dd`); still no ShellCheck target, QML lint, real extractor fuzzing, or performance benchmark, while docs still advertise CI/ShellCheck.
- **AUD-108 (LOW):** Dead foundation modules (`bs_log.c`, `bs_time.c`, `bs_check.h`, 4/5 `bs_validate.c` funcs, plus confirmed unused `tracker_open_readonly` and `bs_load_year_books`).
- **AUD-107 (LOW):** Historical `audit/RESOLUTION_PLAN_v2.md` remains truncated at WP-09.
- **AUD-111 (INFO):** ~19 MiB of prebuilt bundles/archives tracked under `to_install/`.

### Regressed / Partially Fixed with New Bugs
- **AUD-114 → AUD-203 (HIGH):** `5aff4bf` added recovery into an existing `$stats_dir`, but iterating `"" "-wal" "-shm"` independently can now move orphaned legacy `betterstats.db-wal`/`-shm` next to an unrelated existing `beyondstats.db`.
- **AUD-113 fix → AUD-202 (HIGH):** `bb5e0e0`'s `clean_sql` breaks or corrupts `view.json` when `$.view.groups` is absent, empty, or contains a group without an `apps` array.
- **Overview UI fix (`4045219`) → AUD-205 (MEDIUM):** `draw_overview()` shifted `top` to `dp(20)`, but `pointer_up()` was left at `dp(32)`.

### Newly Discovered in Audit 4
- **AUD-201 (CRITICAL):** OTA updater completely broken for `f65` / `beyondstats-f66` / `v1.5.6-fork.59` version, tag, and asset naming.
- **AUD-204 (HIGH):** Qt eagerly runs all 4 tabs' synchronous DB/cover loads in `Component.onCompleted` before `BEYONDSTATS_READY_FILE` is written.
- **AUD-206 (MEDIUM):** InkView live reload resets Completed pagination and shifts open `DIALOG_COMPLETED` to the wrong book by index.
- **AUD-207 (MEDIUM):** Cross-module metric inconsistencies (`session_count` > 0 s vs > 60 s, `recovered` inclusion in `today`, `finished_books` in Streak vs `current_streak`, `INT64_MAX` addition UB).
- **AUD-208 (MEDIUM):** Detached Qt OTA `FunctionThread` workers unjoined on exit; InkView Wi-Fi UI prompts called from worker thread.
- **AUD-209 (MEDIUM):** InkView cover placeholder slices 1 byte of multibyte UTF-8 titles (`Ä/Ö/Ü`).
- **AUD-210 (LOW):** `Makefile` `./$(BUILD)/...` breaks absolute `BUILD=`; `test-asan` ignores `BUILD=`; `CMakeLists.txt` reads unused `BEYONDSTATS_VERSION`.
- **AUD-211 (LOW):** Residual `Better-Stats-Handler` German UI leaks, `Better Stats` doc leak, dead `1.3.2` notes prose, stale `README.md`/`HANDOVER.md` bundle paths.
- **AUD-212 (LOW):** Minor UI/lifecycle rough edges (Overview tiles when no book open, missing unit on Total reading time, double `bs_icons_install()` per launch, missing WAL checkpoint in `bs_context_close`).

---

## Health Scorecard

| Area | Score | Justification |
|---|---:|---|
| **Build & Reproducibility** | **6/10** | Pinned SDK/Docker builds and clean ASan/UBSan `-Werror` host suite, but CI was deleted, `Makefile` breaks on absolute `BUILD=`, and `Makefile` ZIP naming disagrees with the shipped `BeyondStats_f65.zip`. |
| **Security** | **6/10** | Strong archive/path/SHA-256/symlink hardening and zero secrets in repo, but `bs_update_verify_signature()` is still a no-op (`return 1`) and OTA version/asset gating currently blocks legitimate updates. |
| **Correctness** | **5/10** | `CLOCK_BOOTTIME` tracking and midnight splits are solid, but OTA is completely broken (AUD-201), `app_icons.c` cleanup SQL fails on non-standard `view.json` (AUD-202), and InkView has hit-test, reload-index, and UTF-8 bugs. |
| **Architecture & Maintainability** | **5/10** | `stats_model.c` (2,305 L) and `inkview/main.c` (2,705 L) remain god modules; multiple dead foundation modules (`bs_log`, `bs_time`, `bs_check`) coexist with local duplicates across `src/`. |
| **Data & Persistence** | **6/10** | TRUNCATE journal, 5 s busy timeout, and premigrate backups protect `beyondstats.db`, but launcher recovery can attach orphaned `-wal`/`-shm` sidecars onto an existing DB (AUD-203) and UI still opens DB read-write. |
| **Performance** | **4/10** | Qt eagerly loads all 4 tabs synchronously before ready marker (AUD-204), and Streak/Completed execute 6–7 SQLite queries + `explorer-3.db` reopen per finished book on every reload (AUD-116). |
| **DevEx & Operations** | **5/10** | Strong local unit tests and tripwires, but GitHub Actions CI was deleted, ShellCheck/QML lint/extractor fuzzing/benchmarks are absent, and docs/handover drifted behind `to_install/live/` and `f65`. |

---

## Top 5 Systemic Root Causes

1. **Uncoordinated release-contract drift without end-to-end validation:** Versioning changed three times (`v1.4.5` → `v1.5.x-fork.N` → `f65`/`beyondstats-f66`) and packaging was hand-renamed (`BeyondStats_f65.zip`), while `src/updater.c`, `Makefile`, and `test/test_updater.c` remained locked to `v1.2.3`/`BeyondStats-<tag>.zip` with no test reading `VERSION`.
2. **Additive AI-session fixes without checking edge cases or mirror call sites:** `bb5e0e0` added `clean_sql` without `group_sql`'s schema guards; `5aff4bf` added `-wal`/`-shm` recovery without coupling sidecars to the main DB move; `4045219` adjusted `draw_overview()` without updating `pointer_up()`.
3. **Reuse of heavy UI-enrichment paths for summary calculations and eager Qt bootstrapping:** Streak calls full Completed enrichment (`enrich_finished_book` → `load_finished_metadata` + `stats_book_activity`) per book, and `main.qml` instantiates all 4 tabs eagerly at startup.
4. **Incomplete foundation adoption ("half-migrated scaffolding"):** WP-03 introduced `bs_log`, `bs_time`, `bs_check`, `bs_validate`, and `tracker_open_readonly`, then later sessions kept writing local copies (`update_log`, `safe_name`, `safe_cache_key`, `local_day_start`) instead of wiring callers.
5. **Removed CI and untested UI/parser surfaces:** Deleting `.github/workflows/ci.yml` removed ShellCheck enforcement; QML runtime, InkView rendering, real EPUB/FB2/CBZ/gzip fuzzing, and `VERSION`-against-updater checks have no automated gate.

---

## Findings Summary Table

| Severity | Count | Categories Covered | Finding IDs |
|---|---:|---|---|
| **CRITICAL** | 1 | B, G | `AUD-201` |
| **HIGH** | 4 | B, E, F, H | `AUD-202`, `AUD-203`, `AUD-204`, `AUD-116` |
| **MEDIUM** | 9 | B, C, F, G, H | `AUD-205`, `AUD-206`, `AUD-207`, `AUD-208`, `AUD-209`, `AUD-112`, `AUD-104`, `AUD-105`, `AUD-106` |
| **LOW** | 5 | D, G, H | `AUD-210`, `AUD-211`, `AUD-108`, `AUD-212`, `AUD-107` |
| **INFO** | 1 | G | `AUD-111` |
| **Total** | **20** | **A–H** | 11 new, 9 carried/updated |

---

## Full Findings List (CRITICAL → INFO)

### [ID: AUD-201] OTA updater is completely broken for the `fX` / `beyondstats-fXX` / `-fork.N` release naming scheme
- **Severity:** CRITICAL
- **Confidence:** CONFIRMED
- **Category:** B, G — Correctness & DevEx/Release Contract
- **Location:** `src/updater.c:177-240, 455-532, 1019-1040, 1145-1147, 1179`, `Makefile:14, 167-177`, `VERSION:1`, `to_install/live/BeyondStats_f65.zip`, `docs/HANDOVER.md:12, 16`, `test/test_updater.c:420-463`
- **Evidence:**
```c
// src/updater.c:212-216, 491-497, 1019-1021
static int parse_version(const char *value, int out[3])
{
    const char *suffix = NULL;
    return parse_version_parts(value, out, &suffix) && suffix == NULL;
}
// bs_update_parse_release():
ok = ok && parse_version(info->latest_version, parsed);
int exp_n = ok ? snprintf(expected, sizeof(expected), "BeyondStats-%s.zip", info->latest_version) : -1;
```
```c
// src/updater.c:225-229 (bs_update_version_compare)
if (!a_ok || !b_ok) {
    if (a_ok != b_ok)
        return a_ok ? 1 : -1;
    return strcmp(a ? a : "", b ? b : "");
}
```
```makefile
# Makefile:177 vs to_install/live/BeyondStats_f65.zip & VERSION ("f65") & tag "beyondstats-f66"
cd "$(PACKAGE_ROOT)" && zip -qr "../BeyondStats-$(PACKAGE_VERSION).zip" INSTALL.txt applications
```
- **What's wrong:** Four compounding defects make every BeyondStats OTA release unparseable and uninstallable:
  1. `parse_version()` rejects any version that is not strict `v?MAJOR.MINOR.PATCH` with no suffix. It rejects `f65`, `f66`, `beyondstats-f59`, `beyondstats-f66`, and `v1.5.6-fork.59`. Both `bs_update_parse_release()` and `bs_update_install()` call `parse_version()` and fail with `BS_UPDATE_ERR_ASSET`.
  2. `bs_update_version_compare()` ranks semver (`a_ok == 1`) strictly greater than non-semver (`b_ok == 0`), so devices running `v1.5.6-fork.59` treat `f65`/`beyondstats-f66` as a downgrade. For `f99` vs `f100`, neither parses as semver so `strcmp("f99", "f100") > 0` treats `f100` as older than `f99`.
  3. `updater.c` requires a single identical `<version>` string across `tag_name`, download URL `.../download/<v>/BeyondStats-<v>.zip` (hyphen), ZIP entry `applications/beyondstats/releases/<v>/...`, and `manifest` (`version=<v>\n`). In reality, Release 4 uses GitHub tag `beyondstats-f66`, `VERSION`/`manifest`/`releases/` = `f65`, and asset filename `BeyondStats_f65.zip` (underscore), while `Makefile:177` builds `BeyondStats-f65.zip` (hyphen).
  4. `test/test_updater.c` only tests `v1.2.3`/`v1.2.4`, so none of these mismatches failed host tests.
- **Impact:** 100% of OTA update checks and installs fail on every installed BeyondStats reader ("No matching update package found"). Users cannot receive fixes over Wi-Fi; manual USB reinstalls are forced for every release.
- **Root cause / vibe-code pattern:** Release naming was changed in docs/packaging across commits `6019d4a` and `1cd4f3d` without updating `src/updater.c`, `Makefile`, or adding a `VERSION` contract test.
- **Related findings:** `AUD-104`, `AUD-105`, `AUD-210`

---

### [ID: AUD-202] `bs_icons_install()` legacy cleanup SQL corrupts or fails on `view.json` when `$.view.groups` is absent, empty, or contains a group without an `apps` array
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B, E — Correctness & Data Integrity
- **Location:** `src/app_icons.c:275-305`
- **Evidence:**
```c
// src/app_icons.c:275-288
if (access(legacy_app_path, F_OK) != 0) {
    const char *clean_sql =
        "WITH groups AS ("
        " SELECT g.key, g.value,"
        "   json_set(g.value,'$.apps',json("
        "     (SELECT json_group_array(a.value)"
        "      FROM json_each(g.value,'$.apps') AS a"
        "      WHERE a.value!='U_betterstats'))) AS cleaned"
        " FROM json_each(?1,'$.view.groups') AS g"
        ")"
        " SELECT json_set("
        "   json_remove(?1,'$.applications.U_betterstats'),"
        "   '$.view.groups',json_group_array(json(cleaned)))"
        " FROM groups";
```
- **What's wrong:** Unlike `group_sql` right above it (line 251, which guards `COALESCE(json_type(?1,'$.view.groups[0].apps'),'')!='array'`), `clean_sql` unconditionally runs `json_each(?1,'$.view.groups')` and `json_each(g.value,'$.apps')` on every launch whenever `BetterStats.app` does not exist (i.e., **every fresh install**!):
  1. If a firmware `view.json` lacks `$.view.groups` or has a non-array `$.view.groups`, `json_each` errors (aborting `patch_view_json()`, so `U_beyondstats` is never registered) or returns 0 rows causing `json_set(..., '$.view.groups', '[]')` to inject an empty array.
  2. If any group object in `$.view.groups` lacks `$.apps` or has a non-array `apps` field, `json_each(g.value,'$.apps')` injects `"apps":[]` or fails the statement completely.
  3. `json_group_array(json(cleaned))` has no `ORDER BY CAST(g.key AS INTEGER)` guarantee.
  4. `access(legacy_app_path, F_OK) != 0` does not check `errno == ENOENT`.
- **Impact:** On any reader whose firmware `view.json` has a group without `apps` (e.g., folder/separator group) or non-standard `view` structure, `bs_icons_install()` fails completely or mutates unrelated launcher groups.
- **Root cause / vibe-code pattern:** Hotfix commit `bb5e0e0` tested only a happy-path 2-group fixture (`test/test_icons.c:152-157`) and omitted defensive `json_type()` guards.
- **Related findings:** `AUD-212`

---

### [ID: AUD-203] Launcher legacy DB recovery can pair orphaned `betterstats.db-wal`/`-shm` sidecars with an unrelated existing `beyondstats.db`
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** E, B — Data Integrity & Migration Safety
- **Location:** `packaging/BeyondStats.app:13-42, 171`
- **Evidence:**
```sh
# packaging/BeyondStats.app:19-42
if [ -d "$legacy_dir" ] && [ -d "$stats_dir" ]; then
    for suffix in "" "-wal" "-shm"; do
        old_file="$legacy_dir/betterstats.db$suffix"
        new_file="$stats_dir/beyondstats.db$suffix"
        if [ -f "$old_file" ] && [ ! -e "$new_file" ]; then
            ...
```
```sh
# packaging/BeyondStats.app:171
(printf '%s %s\n' "$failures" "$now" > "$guard_file") 2>/dev/null || :
```
- **What's wrong:**
  1. BeyondStats uses `TRUNCATE` journal mode by default (`src/tracker.c:177`), so an existing `system/beyondstats/beyondstats.db` has **no** `-wal` or `-shm` sidecar files. If `system/pbreadstats/betterstats.db-wal` (from an older WAL-mode BetterStats) is still present, the loop skips `suffix=""` (because `beyondstats.db` exists), then **moves `betterstats.db-wal` and `-shm` to `beyondstats.db-wal` and `-shm`**! The same bug repeats at lines 36-41 inside `$stats_dir`.
  2. All migration errors are still silently swallowed (`2>/dev/null || :`), and `$legacy_dir/covers/` is never migrated in the recovery path (lines 19-34).
  3. On a fresh install where `$stats_dir` does not exist yet and Qt exits before `--daemon` runs `mkdir(STATS_DIR)`, line 171 fails silently to write `$stats_dir/qt-not-ready`, disabling the Qt crash-loop guard.
- **Impact:** Pairing a foreign `-wal` file with an unrelated SQLite DB risks database corruption or rejected frames on next open; silent failures hide broken migrations; crash-loop guard can fail to persist on fresh installs.
- **Root cause / vibe-code pattern:** Independent per-suffix shell loop treating SQLite's coupled DB+WAL+SHM group as three unrelated files.
- **Related findings:** `AUD-114` (prior)

---

### [ID: AUD-204] Qt frontend eagerly loads all four tabs synchronously at startup before writing `BEYONDSTATS_READY_FILE`
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** F, H — Performance & Startup Reliability
- **Location:** `qt/qml/main.qml:180-208`, `qt/qml/OverviewTab.qml:29`, `qt/qml/StreakTab.qml:142`, `qt/qml/CalendarTab.qml:48`, `qt/qml/CompletedTab.qml:25`, `qt/src/main.cpp:100-109`
- **Evidence:**
```qml
// qt/qml/main.qml:180-208 (all 4 tabs instantiated eagerly, not behind Loaders)
OverviewTab { anchors.fill: parent; visible: tabBar.current === 0 }
StreakTab { anchors.fill: parent; visible: tabBar.current === 1 }
CalendarTab { anchors.fill: parent; visible: tabBar.current === 2; ... }
CompletedTab { anchors.fill: parent; visible: tabBar.current === 3; ... }
```
```qml
// Each tab runs Component.onCompleted: refresh() unconditionally during engine.load()
Component.onCompleted: refresh()
```
```cpp
// qt/src/main.cpp:100-109
engine.load(QUrl(QString::fromUtf8(kSceneUrl)));
// BEYONDSTATS_READY_FILE is written ONLY AFTER engine.load() returns
```
- **What's wrong:** During `engine.load()`, all four tabs execute `Component.onCompleted: refresh()` synchronously on the UI thread even though only Overview (`tabBar.current === 0`) is visible. This invokes `stats.overall()`, `stats.readingBooks()`, `stats.year()`, `stats.month()`, and `stats.completedBooks()` — including Streak's N+1 queries (AUD-116) and EPUB/CBZ/FB2 cover extraction for every finished book and every book read this month — all before the first frame renders or `BEYONDSTATS_READY_FILE` is written.
- **Impact:** Severe cold-start freeze on low-CPU e-readers with medium/large libraries; if the user backs out or the device kills the process during startup extraction, `qt-not-ready` increments and trips the Qt crash-loop fallback to InkView.
- **Root cause / vibe-code pattern:** Each QML tab copied `Component.onCompleted: refresh()` + `onVisibleChanged: if (visible) refresh()` without gating initial load on `visible`.
- **Related findings:** `AUD-116`

---

### [ID: AUD-116] Severe N+1 query and `explorer-3.db` reopen storm on Streak and Completed loads
- **Severity:** HIGH *(upgraded from MEDIUM; merges AUD-109)*
- **Confidence:** CONFIRMED
- **Category:** F — Performance
- **Location:** `src/stats_model.c:1703-1769, 1842-1873, 1931-1984, 2046-2165`
- **Evidence:**
```c
// src/stats_model.c:1725-1755 (called inside loop for EVERY finished book)
if (metadata->npage <= 0) {
    sqlite3 *explorer = bs_open_explorer(context->explorer_path);
    ...
    "SELECT IFNULL(b.author,''), IFNULL(s.cpage,0), IFNULL(s.npage,0)"
    " FROM (SELECT bookid,cpage,npage, ROW_NUMBER() OVER (PARTITION BY bookid ...) AS rn FROM books_settings) s ..."
    sqlite3_close(explorer);
}
```
```c
// src/stats_model.c:1938-1980 (add_finished_book_hour_allocation inside bs_load_year)
if (finished_books(context, 0, 1, &finished, error) != 0) // 2nd full finished_books() call in bs_load_year!
stats_overall(context->stats, &overall);                  // 1st of 2 stats_overall() calls in bs_load_year!
for (size_t i = 0; i < finished.count; ++i) {
    enrich_finished_book(&book, context, source, &overall); // runs stats_book_activity() CTE unused by Streak!
    session_seconds_in_period(..., year, 0);
    session_seconds_in_period(..., now_year, now_month);
}
```
- **What's wrong:** Every Streak load (`bs_load_year`) calls `finished_books()` twice (lines 2047 and 2136), calls `stats_overall()` twice (lines 1941 and 2161), and for every finished book executes 6–7 SQLite queries including `stats_book_activity()`'s full-table window-function CTE (whose outputs Streak discards) AND opens/closes `explorer-3.db` with a full `books_settings` window scan whenever `stats.books.npage <= 0`. `bs_load_completed_books()` hits the same per-book metadata/explorer reopen loop.
- **Impact:** On readers with 100–500 finished books, every Streak/Completed reload (and every 2 s live-data change) executes thousands of SQLite prepares/scans synchronously on the UI thread, causing multi-second freezes and flash/battery drain.
- **Root cause / vibe-code pattern:** Reusing `enrich_finished_book()`/`enrich_book()` inside Streak instead of a single grouped SQL query, plus `5aff4bf` adding a per-book `bs_open_explorer()` fallback inside `load_finished_metadata()`.
- **Related findings:** `AUD-204`, `AUD-109` (merged)

---

### [ID: AUD-205] InkView Overview book-switcher hit-test drifted 12 dp out of sync with `draw_overview()`
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, H — Correctness & UX
- **Location:** `inkview/main.c:625` vs `inkview/main.c:2488`
- **Evidence:**
```c
// inkview/main.c:625 (draw_overview, updated in 4045219)
int top = content_top() + dp(20);
// inkview/main.c:2488 (pointer_up, NOT updated)
int top = content_top() + dp(32);
int cover_h = dp(165);
```
- **What's wrong:** Commit `4045219` tightened Overview top padding from `dp(32)` to `dp(20)` in `draw_overview()`, but left the touch hit-test in `pointer_up()` at `dp(32)`.
- **Impact:** On InkView (hard-float and soft-float fallback devices), tapping the upper 12 dp of the cover/arrow region fails to switch books, while taps 12 dp below the cover trigger book switching.
- **Root cause / vibe-code pattern:** Duplicated layout magic numbers between draw and pointer-up functions instead of a shared layout helper.
- **Related findings:** `AUD-206`

---

### [ID: AUD-206] InkView live reload resets Completed pagination and shifts open `DIALOG_COMPLETED` to the wrong book
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, H — Correctness & UX
- **Location:** `inkview/main.c:1312-1317, 1915-1922, 2199-2207`, `qt/qml/main.qml:220-235`
- **Evidence:**
```c
// inkview/main.c:1915-1922 & 2199-2204
static void free_loaded_tab(void) {
    ...
    app.completed_page = 0;
    app.loaded_tab = -1;
}
// poll_data_changes():
if (app.dialog == DIALOG_NONE || app.dialog == DIALOG_DAY || app.dialog == DIALOG_COMPLETED) {
    free_loaded_tab();
    draw();
}
```
- **What's wrong:** On any DB timestamp/size change while viewing Completed in InkView, `poll_data_changes()` calls `free_loaded_tab()`, unconditionally resetting `app.completed_page = 0`, while keeping the raw integer `app.dialog_index`. Because completed books are sorted newest-first, if a new book finishes (or one is marked unread), `app.dialog_index` now points to a different book. (By contrast, Qt `main.qml:226-234` matches by `bookId` — though Qt still does not refresh an open `dayDialog` on `onDataChanged`.)
- **Impact:** Users browsing page 2+ of Completed snap back to page 1 on background DB activity, and an open Completed detail dialog can silently display a different book.
- **Root cause / vibe-code pattern:** Raw index tracking in InkView rather than persisting `dialog_book_id` and preserving `completed_page` on in-place reload.
- **Related findings:** `AUD-205`

---

### [ID: AUD-207] Cross-module metric inconsistencies and `INT64_MAX` addition UB
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B — Correctness
- **Location:** `src/stats_db.h:7-9`, `src/stats_db.c:101, 115-117, 122-124, 224-230, 246`, `src/stats_model.c:1646-1648, 2019-2067`, `qt/src/stats_bridge.cpp:83`, `inkview/main.c:679, 1350`
- **Evidence:**
```c
// src/stats_db.h:7-9
/* A book must be actively read for strictly more than one minute (> 60 s)
 * to count as a reading session in session_count / avg_session_min. */
#define MIN_SESSION_SECONDS 60
// src/stats_db.c:101 (stats_overall) vs 246 (stats_book_activity)
logical_session_stats(db, 0, NULL, &o->session_count, &o->avg_session_min); // > 60s
logical_session_stats(db, bookid, &positive, NULL, &average);               // > 0s!
```
```cpp
// qt/src/stats_bridge.cpp:79-83 (and inkview/main.c:679, 1350)
const qlonglong raw = qMax<qlonglong>(0, b.book_seconds);
const qlonglong prior = qMax<qlonglong>(0, b.prior_seconds); // may be INT64_MAX!
m[QStringLiteral("totalSecs")] = raw + prior; // signed int64 overflow UB
```
- **What's wrong:**
  1. `stats_book_activity()` passes `&positive` (`> 0 s`) as `session_count`, contradicting `stats_db.h:7-8` and `stats_overall.session_count` (`> 60 s`). A book with five 10-second accidental opens displays `Sessions: 5` in Completed and `avg min/session: 0` in Overview.
  2. `stats_overall.today_secs` (`stats_db.c:115-117`) includes `recovered = 1` rows, whereas `stats_book_activity.today_seconds` (`stats_db.c:225`) excludes `recovered = 1`.
  3. `bs_load_year()` (`stats_model.c:2019-2067`) includes `finished_books` completion dates in `days_read`, `month_days_read`, `best_streak`, and `longest_streak` and does not filter future dates (`<= date('now','localtime')`), whereas `current_streak` (`stats_db.c:122-124`) uses only `sessions >= 60 s` with `<= today`. Thus `best_streak` / `longest_streak` can disagree with `current_streak` for the exact same run.
  4. `estimate_prior_seconds()` (`stats_model.c:1646-1647`) clamps to `INT64_MAX`, so `raw + prior` (`stats_bridge.cpp:83`) and `book_seconds + prior_seconds` (`inkview/main.c:679, 1350`) overflow signed 64-bit integers (UB), and `inkview/main.c:247` (`format_time`) does not clamp negative inputs.
- **Impact:** Conflicting counts/streaks across tabs and potential signed-overflow UB on extreme/corrupt pace values.
- **Root cause / vibe-code pattern:** Incrementally patched SQL queries across separate sessions without a unified metric specification.
- **Related findings:** `AUD-116`

---

### [ID: AUD-208] Detached Qt OTA worker threads are not joined on exit, and InkView Wi-Fi prompts run on a worker thread
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED (unjoined threads) / LIKELY (InkView GUI thread safety)
- **Category:** B, F — Concurrency & Lifecycle
- **Location:** `qt/src/stats_bridge.cpp:129-146, 434-509`, `src/updater.c:304-311`
- **Evidence:**
```cpp
// qt/src/stats_bridge.cpp:434-437 (same pattern at 476 & 489)
QThread *worker = new FunctionThread([res, connectMode] {
    res->result = bs_update_check(&res->info, connectMode);
});
connect(worker, &QThread::finished, worker, &QObject::deleteLater);
```
- **What's wrong:** `FunctionThread` workers are heap-allocated without parent/tracking and never waited on in `~StatsBridge()`. If the user quits BeyondStats during a 20–60 s download or install, `main()` exits and destroys static state while `bs_update_install()` is still writing/renaming release files. Additionally, manual "Check now" passes `BS_UPDATE_CONNECT_PROMPT`, causing `start_network()` (`src/updater.c:304-311`) to invoke InkView UI dialogs (`NetConnect2`/`NetConnect`) from a background `QThread`.
- **Impact:** Abrupt exit during OTA can crash or leave half-staged temp files; calling InkView modal UI from a non-main thread is unsafe on firmware builds.
- **Root cause / vibe-code pattern:** Replaced `QThread::create()` with `FunctionThread` in `8ed5836` without adding lifetime tracking or main-thread Wi-Fi prompting.
- **Related findings:** `AUD-201`, `AUD-104`

---

### [ID: AUD-209] InkView cover placeholder slices a single byte of multibyte UTF-8 titles
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, H — Correctness & i18n/UX
- **Location:** `inkview/main.c:564`
- **Evidence:**
```c
// inkview/main.c:564
char initial[2] = {title && *title ? *title : '?', '\0'};
```
- **What's wrong:** Extracting only `title[0]` into a 2-byte buffer cuts multibyte UTF-8 characters (e.g., German `Ä`, `Ö`, `Ü`, French `É`, Cyrillic, CJK) after byte 0, producing an invalid UTF-8 sequence.
- **Impact:** Any book without a cover whose title starts with a non-ASCII character renders a broken glyph/mojibake on InkView Overview, Calendar, and Completed tabs (BeyondStats explicitly targets German users).
- **Root cause / vibe-code pattern:** ASCII assumption in C string code while QML used UTF-16 `.charAt(0)`.
- **Related findings:** None

---

### [ID: AUD-112] Orphaned `betterstats-handler.app` in `extensions.cfg` after user deletes `BetterStats.app` triggers false third-party reader state
- **Severity:** MEDIUM *(scoped down from HIGH after owner decision to keep BetterStats manual-removal)*
- **Confidence:** CONFIRMED
- **Category:** B, H — Upgrade UX & Autostart
- **Location:** `src/autostart.c:420-440`, `src/file_handler_config.c:160-168`, `README.md:68-73`
- **Evidence:**
```c
// src/file_handler_config.c:160-168
for (i = 0; i < stock_index; ++i) {
    if (slice_equal(apps[i], handler_name))
        continue;
    if (slice_equal_fold(apps[i], "koreader.app") || ...)
        out->koreader_present = 1;
    else
        out->other_reader_present = 1;
}
```
- **What's wrong:** `README.md:71` instructs upgrading users to delete `BetterStats.app` manually, and `app_icons.c` cleans `U_betterstats` once `BetterStats.app` is gone — **but nothing removes `betterstats-handler.app` from `system/config/extensions.cfg` or `system/bin/` even after `BetterStats.app` is deleted**. Because `betterstats-handler.app` sits ahead of `eink-reader.app`, BeyondStats's Settings UI misreports `BS_READER_OTHER` ("Another reader is registered") and every book open still passes through the orphaned legacy handler first.
- **Impact:** Upgraded users who follow `README.md` get confusing "Another reader is registered" messages and depend on an unmaintained legacy handler script on every book open.
- **Root cause / vibe-code pattern:** `bb5e0e0` added conditional cleanup for `U_betterstats` once `BetterStats.app` is deleted, but did not apply the exact same conditional rule to `betterstats-handler.app`.
- **Related findings:** `AUD-202`, `AUD-211`

---

### [ID: AUD-104] Updater uses fixed `sleep(2)` restart race, never prunes old releases, writes unused `previous` pointer, and InkView leaves stale state on restart failure
- **Severity:** MEDIUM *(carried forward)*
- **Confidence:** CONFIRMED
- **Category:** G, B — Operations & Reliability
- **Location:** `src/updater.c:1279-1315`, `packaging/BeyondStats.app:44-69`, `inkview/main.c:2057-2062`
- **Evidence:**
```c
// src/updater.c:1312-1313
sleep(2);
execl("/bin/sh", "sh", launcher, (char *)NULL);
```
```c
// inkview/main.c:2057-2062
if (bs_update_restart() == 0) {
    CloseApp();
} else {
    Message(ICON_WARNING, tr("Update", "Update"),
            tr("Neustart fehlgeschlagen.", "Restart failed."), 5000);
}
```
- **What's wrong:** (1) `bs_update_restart()` uses a blind `sleep(2)` instead of waiting for the parent PID to exit; (2) `applications/beyondstats/releases/` accumulates ~4.5 MB per update indefinitely with no retention pruning; (3) `write_previous_pointer()` writes `applications/beyondstats/previous`, which `BeyondStats.app` never reads as a fallback if `current` is broken; (4) InkView does not clear `UPDATE_AVAILABLE` or set `UPDATE_ERROR` when `bs_update_restart()` fails.
- **Impact:** Restart race on slow e-ink shutdowns, unbounded flash usage over repeated OTA updates, dead rollback pointer, and misleading UI button after failed restart.
- **Root cause / vibe-code pattern:** Partial WP-04 execution in `audit/resolution/LEDGER.md:56-57`.
- **Related findings:** `AUD-201`, `AUD-105`

---

### [ID: AUD-105] OTA signature verification hook is an unconditional no-op (`return 1`), and `digest: null` passes `bs_update_check()`
- **Severity:** MEDIUM *(carried forward)*
- **Confidence:** CONFIRMED
- **Category:** C — Security
- **Location:** `src/updater.c:242-246, 434-440, 1087-1091`
- **Evidence:**
```c
// src/updater.c:242-246
int bs_update_verify_signature(const char *path)
{
    (void)path;
    return 1;
}
// src/updater.c:437-440
if (type == SQLITE_NULL) {
    out[0] = '\0';
    return 1;
}
```
- **What's wrong:** `bs_update_verify_signature()` always returns `1`, so OTA authenticity relies solely on firmware TLS + GitHub API digest (no pinned Ed25519 signing key against GitHub account compromise). Separately, `copy_digest()` accepts `null` during `bs_update_check()`, causing the UI to announce an available update that unconditionally fails at `bs_update_install():1041` ("Release has no verified SHA-256 digest").
- **Impact:** Compromise of the GitHub account/release can deliver arbitrary ARM binaries to readers; releases lacking a GitHub digest trigger a guaranteed error after the user clicks Install.
- **Root cause / vibe-code pattern:** D5 mode-(a) placeholder hook left unimplemented; check vs install digest policy mismatch.
- **Related findings:** `AUD-201`, `AUD-104`

---

### [ID: AUD-106] Automated CI was deleted with no local ShellCheck/QML-lint/extractor-fuzz/benchmark gates, and release-notes tests are silently uncompiled
- **Severity:** MEDIUM *(carried forward & worsened)*
- **Confidence:** CONFIRMED
- **Category:** G, A — DevEx, Quality Gates & Test Honesty
- **Location:** Deleted `.github/workflows/ci.yml` (`6a635dd`), `Makefile:47-119`, `tools/check.sh`, `test/fuzz/fuzz_smoke.c`, `test/test_updater.c:548-582`, `README.md:30`, `FORK_CHANGES.md:18`
- **Evidence:**
```c
// test/test_updater.c:548 (NEVER defined in Makefile or CMakeLists.txt anymore!)
#ifdef BEYONDSTATS_RELEASE_NOTES_VERSION
...
#endif
```
```markdown
<!-- FORK_CHANGES.md:18 -->
- **Real quality gates** — host tests, ASan/UBSan, regression tripwires, fuzz smoke, ShellCheck, and reproducible CI release packaging.
```
- **What's wrong:** (1) `.github/workflows/ci.yml` was deleted (`6a635dd`), yet `FORK_CHANGES.md:18` still claims "ShellCheck, and reproducible CI release packaging" and `README.md:30` still claims local ShellCheck targets; (2) `tools/check.sh` does not run `shellcheck` (even optionally) or validate `VERSION` against `updater.c`; (3) `test/fuzz/fuzz_smoke.c` only fuzzes `bs_validate.c` (5 simple string validators), NOT the untrusted XML, EPUB, FB2, gzip, ZIP, JSON, or `extensions.cfg` parsers; (4) `test/test_updater.c:548-582` is dead code behind `#ifdef BEYONDSTATS_RELEASE_NOTES_VERSION`; (5) no QML syntax/lint check (`qmllint`) or Streak/Completed performance benchmark exists.
- **Impact:** Regressions (like AUD-201, AUD-202, AUD-205) ship undetected to `to_install/live/` and GitHub draft releases.
- **Root cause / vibe-code pattern:** CI removal and constant cleanup without migrating checks into local scripts or updating docs/tests.
- **Related findings:** `AUD-201`, `AUD-210`, `AUD-211`

---

### [ID: AUD-210] `Makefile` breaks on absolute `BUILD=` paths, `test-asan` ignores `BUILD=`, and `CMakeLists.txt` reads unused `BEYONDSTATS_VERSION`
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** G — Build Hygiene
- **Location:** `Makefile:54,62,65,74,77,80,83,89,96,99,104,110,118`, `CMakeLists.txt:4`
- **Evidence:**
```text
$ make test BUILD=/tmp/bs_audit_build
.//tmp/bs_audit_build/test_tracker
make: .//tmp/bs_audit_build/test_tracker: No such file or directory
make: *** [Makefile:52: test] Error 127
```
```cmake
# CMakeLists.txt:4 (never referenced anywhere else in CMakeLists.txt)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" BEYONDSTATS_VERSION LIMIT_COUNT 1)
```
- **What's wrong:** `Makefile` prepends `./` to `$(BUILD)/test_*` and `$(BUILD)/fuzz_smoke`, breaking any absolute `BUILD=/tmp/...` out-of-tree run; `test-asan` hardcodes `BUILD=build-asan` instead of `BUILD?=` or `ASAN_BUILD?=build-asan`; `CMakeLists.txt:4` reads `VERSION` into an unused variable.
- **Impact:** Out-of-tree host test builds fail; `CMakeLists.txt` implies version embedding that does not happen.
- **Root cause / vibe-code pattern:** Relative-path assumption in Makefile rules and leftover line after `5aff4bf` removed `-DBEYONDSTATS_RELEASE_NOTES_VERSION`.
- **Related findings:** `AUD-201`

---

### [ID: AUD-211] Residual "Better Stats" brand leaks, dead `1.3.2` release-notes prose, and stale `README.md`/`HANDOVER.md` paths
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** H, D — Product Integrity & Docs
- **Location:** `qt/qml/main.qml:504`, `inkview/main.c:1622`, `docs/KOREADER.md:56`, `src/updater.c:54-61`, `README.md:30, 116`, `FORK_CHANGES.md:18`, `docs/HANDOVER.md:4, 189, 404, 476`
- **Evidence:**
```qml
// qt/qml/main.qml:504 (exact same leak in inkview/main.c:1622)
Tr.t("Der andere Reader bleibt Standard. Der Better-Stats-Handler ist zusätzlich vor dem Stock-Reader installiert.",
     "The other reader remains the default. The BeyondStats handler is also installed before the stock reader.")
```
```text
// README.md:116
    +-- beyondstats-v1.5.6-fork.59/   <-- test this bundle
```
- **What's wrong:** German Settings UI in both Qt and InkView still says `Better-Stats-Handler`; `docs/KOREADER.md:56` still says `Better Stats`; `src/updater.c:54-61` still embeds hardcoded `1.3.2` release notes; `README.md:116` still points to the archived `beyondstats-v1.5.6-fork.59/` directory instead of `to_install/live/`; `docs/HANDOVER.md` still contains a personal Windows path (`C:\Users\marti\Desktop\programming\ebook`) and stale `v1.5.6-fork.59` "Current State" section.
- **Impact:** Confusing brand/install instructions for users and next-session engineers.
- **Root cause / vibe-code pattern:** Partial search-and-replace during rebrand and `to_install/live/` reorganization.
- **Related findings:** `AUD-106`

---

### [ID: AUD-108] Dead/unwired foundation modules and test-only production APIs compiled into all three binaries
- **Severity:** LOW *(carried forward & expanded)*
- **Confidence:** CONFIRMED
- **Category:** D — Architecture & Maintainability
- **Location:** `src/bs_log.{c,h}`, `src/bs_time.{c,h}`, `src/bs_check.h`, `src/bs_validate.{c,h}`, `src/tracker.c:229`, `src/stats_model.c:2261-2305`, `Makefile:12`, `CMakeLists.txt:33-35, 66-68`
- **Evidence:**
```text
rg results across src/ qt/ inkview/:
- bs_log_write / bs_log_set_path: 0 callers anywhere (not even tests)
- bs_now_wall / bs_now_mono / bs_local_day_start: 0 production callers (test_time.c only)
- bs_step_ok / BS_STEP_OK / bs_snprintf (bs_check.h): 0 callers anywhere
- bs_valid_{release_name,relative_filename,cache_key} / bs_parse_date_strict: 0 production callers (duplicated by updater.c:safe_name, sha256.c:is_safe_checksum_name, stats_model.c:safe_cache_key, db_util.h:bs_parse_date)
- tracker_open_readonly: 0 production callers (test_tracker.c only; bs_context_open uses RW tracker_init)
- bs_load_year_books / bs_year_books_free: 0 UI callers (tests only)
```
- **What's wrong:** Multiple modules compiled into all three ARM binaries are either completely unused or duplicated by local static helpers in `updater.c`, `sha256.c`, `tracker.c`, and `stats_model.c`.
- **Impact:** Dead code bloat and drift risk between duplicated validators/loggers/date helpers.
- **Root cause / vibe-code pattern:** WP-03 added foundations without a follow-up migration WP, and Year tab removal left `bs_load_year_books()` orphaned.
- **Related findings:** `AUD-116`, `AUD-212`

---

### [ID: AUD-212] Minor UI/UX & lifecycle rough edges across Overview, icon registration, and WAL close
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** H, D — UX & Resource Hygiene
- **Location:** `qt/qml/OverviewTab.qml:280-316, 395`, `inkview/main.c:750-764, 797-799, 2701`, `qt/src/installer.cpp:41`, `packaging/BeyondStats.app:114`, `src/stats_model.c:1560-1561`, `qt/qml/main.qml:220-235`
- **Evidence:**
  - `OverviewTab.qml:280-316` & `inkview/main.c:750-764`: "This book today / avg min/session / pages per hour" row remains visible showing `0 min / 0 / —` even when `books.length === 0` ("No book opened yet").
  - `OverviewTab.qml:395` & `inkview/main.c:797-799`: "Total reading time" renders a bare decimal (`12.3`) with no `"h"` / `"Std"` unit (unlike Streak whose label explicitly says "Hours read...").
  - `packaging/BeyondStats.app:114` runs `--prepare` (which calls `bs_icons_install`), then both Qt (`installer.cpp:41`) and InkView (`inkview/main.c:2701`) immediately call `bs_icons_install()` a second time and discard the return code without logging.
  - `src/stats_model.c:1560-1561` (`bs_context_close`) calls `sqlite3_close()` directly without `#ifdef BS_USE_WAL sqlite3_wal_checkpoint_v2(...)` (unlike `tracker_close()`).
  - `qt/qml/main.qml:220-235` refreshes `completedBookDialog` on `onDataChanged`, but does not refresh an open `dayDialog`.
- **Impact:** Minor polish/UX inconsistencies and redundant startup I/O.
- **Root cause / vibe-code pattern:** Feature additions applied locally to one dialog/path without symmetric cleanup.
- **Related findings:** `AUD-202`, `AUD-206`

---

### [ID: AUD-107] Historical `audit/RESOLUTION_PLAN_v2.md` remains truncated at WP-09 while referencing WP-10..17
- **Severity:** LOW *(carried forward)*
- **Confidence:** CONFIRMED
- **Category:** G, D — Documentation Hygiene
- **Location:** `audit/RESOLUTION_PLAN_v2.md` (ends after WP-09), `audit/resolution/LEDGER.md:99-103`
- **Evidence:** `LEDGER.md:99-103` explicitly records `WP-10 through WP-17 — NOT DEFINED` because the supplied v2 file ends at line 461.
- **Impact:** Minor historical confusion for future agents reading `audit/`; fully superseded once `RESOLUTION_PLAN_4.md` is executed.
- **Root cause / vibe-code pattern:** Truncated artifact from an earlier AI session.
- **Related findings:** None

---

### [ID: AUD-111] ~19 MiB of prebuilt ARM binaries and archives tracked in git under `to_install/`
- **Severity:** INFO *(carried forward)*
- **Confidence:** CONFIRMED
- **Category:** G — Repository Hygiene
- **Location:** `to_install/live/` and `to_install/archive/` (`du -sh to_install` = 19 MiB)
- **Evidence:** `to_install/live/` and `to_install/archive/` contain unpacked ARM ELFs, `.zip` bundles, and legacy `.rar` archives tracked directly in git history.
- **Impact:** Repo clone size grows with every release commit. Intentional for the owner's USB drag-and-drop workflow; worth migrating to GitHub Releases only once OTA (AUD-201) is reliable.
- **Root cause / vibe-code pattern:** Manual release-bundling workflow in git.
- **Related findings:** `AUD-201`

---

## Open Questions for the Human Owner

1. **Canonical Release Naming Contract (blocks WP-01 / AUD-201):** Which single naming convention should govern `VERSION`, GitHub tag, ZIP asset filename, `releases/<ver>/`, and `manifest`?
   - **Option A (Recommended — minimal & clean):** `VERSION = f66`, GitHub tag = `f66` (or `beyondstats-f66` mapped cleanly), ZIP asset = `BeyondStats-f66.zip` (matching `Makefile:177` hyphen convention), numeric fork-version comparator supporting `v1.5.6-fork.59` → `f66` → `f100` seamlessly.
   - **Option B:** Keep underscore ZIP `BeyondStats_f65.zip` and update `Makefile:177` + `src/updater.c` + `docs/BUILDING.md` to match.
2. **Orphaned `betterstats-handler.app` cleanup (AUD-112):** Should `bs_autostart_prepare()` automatically remove legacy `betterstats-handler.app` from `extensions.cfg` and `system/bin/` **only when `applications/BetterStats.app` no longer exists** (mirroring the exact conditional ghost-entry rule you already approved in `bb5e0e0` for `U_betterstats`)?
3. **Per-book `session_count` rule (AUD-207):** Should Completed's "Sessions" count exclude `<= 60 s` accidental opens (matching `stats_db.h` and Overview's `avg_session_min`), or intentionally count all `> 0 s` opens (and update `stats_db.h` + docs accordingly)?
4. **OTA Cryptographic Signing (AUD-105):** Do you want real Ed25519 signature verification (requiring a private release signing key in your build workflow) or formally accept GitHub TLS + SHA-256 digest as the final threat model and remove the misleading no-op hook?
5. **CI Restoration (AUD-106):** Should CI remain permanently local-only (update `FORK_CHANGES.md`/`README.md` and add a `make check` / `make shellcheck` local gate), or restore a lightweight host-test-only workflow?

---

## What Was NOT or Could NOT Be Verified

- **Real PocketBook hardware behavior:** On-device Qt 6.8.2 QML rendering, `com.pocketbook.controls` layout/clipping, firmware `view.json` schema variations, G-sensor rotation under `beyondstats-handler.app`, CPU suspend `CLOCK_BOOTTIME` accuracy, and real Wi-Fi `QuickDownloadExt3`/`NetConnect2` OTA flow.
- **Docker ARM cross-builds (`make qt`, `make hardfp`, `make package`):** `docker` is not installed on this audit host (the prebuilt ARM ELFs in `to_install/live/` were inspected with `file` and `sha256sum -c` instead).
- **`shellcheck` static analysis:** `shellcheck` is not installed on this audit host (`sh -n` POSIX syntax check was run on all 5 shell scripts instead).
- **QML static lint (`qmllint`):** Not installed on this audit host.
- **Live GitHub Releases API response:** No outbound network calls were made (read-only audit).
