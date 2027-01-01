# BeyondStats — Resolution Plan 4 (Shippable Release Roadmap)

**Target Baseline:** `65078f3416783b51ed3b779dcff00c8c13f85e2b` (`main`, 2026-12-23)  
**Paired Audit Report:** `audit/AUDIT_REPORT_4.md`  
**Audience:** Independent executing agent with **zero memory** of this audit. Every file path, symbol, edit step, acceptance criterion, and verification command is self-contained below.

---

## Strategy & Order of Attack

Work packages are strictly ordered to bring BeyondStats to **Shippable** status in one clean pass:

1. **WP-01 (CRITICAL — Release & OTA Contract):** Unify `VERSION`, GitHub tag, `Makefile` ZIP naming, and `src/updater.c` version parsing/comparison so OTA actually works for `fX` / `beyondstats-fXX` / `v1.5.x-fork.N` releases, and make `Makefile` out-of-tree safe.
2. **WP-02 (HIGH — Data & Launcher Safety):** Fix `src/app_icons.c` `clean_sql` schema-safety bug and `packaging/BeyondStats.app` legacy `-wal`/`-shm` sidecar corruption hazard + `$stats_dir` guard.
3. **WP-03 (HIGH — Startup & Query Performance):** Eliminate eager 4-tab Qt startup stalls before `BEYONDSTATS_READY_FILE` and replace Streak/Completed's N+1 query + `explorer-3.db` reopen storm with batched queries.
4. **WP-04 (MEDIUM — UI & Concurrency Correctness):** Fix InkView Overview 12 dp tap drift, Completed live-reload index/page bug, UTF-8 initial slicing, Qt worker thread shutdown/Wi-Fi prompt safety, and metric consistency bugs.
5. **WP-05 (MEDIUM — Updater Lifecycle, Autostart Legacy & Security Hygiene):** Harden updater restart wait, release directory pruning, `previous` fallback, `digest: null` check rejection, and optional conditional `betterstats-handler.app` cleanup (pending owner decision).
6. **WP-06 (LOW/MEDIUM — Dead Code Cleanup, Quality Gates & Doc/Brand Polish):** Wire or remove unwired WP-03 foundations (`bs_log`, `bs_time`, `bs_check`, duplicate validators, `bs_load_year_books`), fix German `Better-Stats-Handler` leaks, add `VERSION`-vs-updater & ShellCheck local gates, and sync docs.

---

## Guardrails for the Executing Agent (NON-NEGOTIABLE)

1. **One WP at a time, strictly in order (`WP-01` → `WP-06`).** Do not skip prerequisites.
2. **One clean commit per WP** using the repo's configured Git identity (`Lithexf`). Never squash unrelated WPs together.
3. **Strict scope:** Never modify files outside the current WP's `Files & symbols` list (except adding directly paired unit tests in `test/`). Never edit `vendor/` or `to_install/archive/`.
4. **Verify after every WP:** Run EVERY verification command listed in the WP plus `sh tools/check.sh` and `make test-asan` before committing.
5. **Stop on contradiction:** If any file, line, symbol, or behavior contradicts this plan, **STOP immediately**, report the exact discrepancy to the human owner, and wait for direction.
6. **Do not rebuild/commit `to_install/live/` until all code WPs are verified and a final release commit/tag is chosen by the owner.**

---

## Owner Decisions (Locked In — 2026-12-23)

| # | Scope | Final Decision |
|---|---|---|
| **D1 & D4** | `WP-01` | **Remove in-app Wi-Fi upgrades entirely.** Only check GitHub Releases when Wi-Fi is available; if a newer version exists, display a closeable popup telling the user a new version is available on GitHub (for USB update). No ZIP downloads, extraction, signature verification, or in-app restart over Wi-Fi. |
| **D2** | `WP-04` | **1 minute or more (`>= 60` seconds)** counts as a reading session for both `session_count` and `avg_session_min`. |
| **D3** | `WP-02` | **Flawless data transition between versions:** harden legacy `pbreadstats` → `beyondstats` DB/WAL/SHM/covers migration and clean up orphaned `betterstats-handler.app` once `BetterStats.app` is deleted so data never splits. |
| **D5** | `WP-05` | **No GitHub Actions CI:** keep all quality gates local-only (`make check`) and update docs accordingly. |

---

## Quick Wins List (High Impact, Low Effort)

Knock these out early if triaging before a full pass (each is `S` effort):
- **WP-02A:** Guard `clean_sql` in `src/app_icons.c:275-305` against missing/empty/non-array `$.view.groups` and `$.apps` (`AUD-202`).
- **WP-02B:** Couple `-wal`/`-shm` migration in `packaging/BeyondStats.app:19-42` strictly to whether `betterstats.db` itself was moved, and add `mkdir -p "$stats_dir"` before writing `qt-not-ready` (`AUD-203`).
- **WP-04A:** Fix `inkview/main.c:2488` (`dp(32)` → `dp(20)`) and `inkview/main.c:564` UTF-8 codepoint initial (`AUD-205`, `AUD-209`).
- **WP-06D:** Fix German `Better-Stats-Handler` → `BeyondStats-Handler` in `qt/qml/main.qml:504` and `inkview/main.c:1622` (`AUD-211`).

---

## Sequential Work Packages

### WP-01 — Fix OTA Version/Tag/Asset Contract & Makefile Portability
- **Resolves:** `AUD-201` (CRITICAL), `AUD-210` (LOW)
- **Prerequisites:** Owner decision **D1**
- **Estimated effort:** `M`
- **Risk & rollback:** Medium (touches OTA parser and build rules). Rollback: `git revert` single WP-01 commit.
- **Files & symbols:**
  - `src/updater.c`: `parse_version_parts()`, `parse_version()`, `bs_update_version_compare()`, `build_expected_asset_url()`, `bs_update_parse_release()`, `bs_update_install()`
  - `Makefile`: `test`, `test-asan`, `fuzz-smoke`, `package` targets
  - `CMakeLists.txt`: line 4 (`BEYONDSTATS_VERSION`)
  - `tools/check.sh`: add `VERSION` vs updater self-consistency check
  - `test/test_updater.c`: add `fX`, `beyondstats-fXX`, `v1.5.6-fork.59` → `f65` → `f100` comparison, parsing, and install tests
- **Step-by-step instructions:**
  1. In `src/updater.c`, add a helper `parse_fork_build_number(const char *value, int *num_out)` that strictly parses:
     - `f<digits>` (e.g., `f65`, `f100`, requiring `digits > 0` and integer overflow guard)
     - `beyondstats-f<digits>` (if Decision D1 keeps `beyondstats-fXX` tags)
     - `v<M>.<m>.<p>-fork.<digits>` (extracting the fork build number `<digits>` for upgrade comparison from legacy `v1.5.4-fork.54` / `v1.5.6-fork.59` installations!)
  2. Update `parse_version()` (or rename to `is_supported_release_version()`) so `bs_update_parse_release()` and `bs_update_install()` accept BOTH classic `vM.m.p` AND the canonical fork format chosen in D1 (e.g., `f<N>`), while still rejecting malformed/path-traversal strings via `safe_name()`.
  3. Update `bs_update_version_compare(a, b)`:
     - If BOTH `a` and `b` yield a fork build number (from `f<N>`, `beyondstats-f<N>`, or `vM.m.p-fork.<N>`), compare those integers numerically so `v1.5.6-fork.59 < f65 < f66 < f100`!
     - If one is classic `vM.m.p` (upstream <= `v1.4.5`) and the other is a fork build (`f<N>`), treat fork builds `f<N>` as newer than upstream `v1.x` (or compare cleanly per D1).
     - Preserve existing semver comparison for `vM.m.p[-suffix]` pairs so all existing tests stay valid.
  4. Align `build_expected_asset_url()`, `bs_update_parse_release()`, `bs_update_install()`, and `Makefile:177` on ONE exact asset name & manifest contract per D1:
     - If D1 = `f<N>` + `BeyondStats-f<N>.zip`: tag_name `f66` (or strip optional `beyondstats-` prefix when deriving release dir `f66` if tag is `beyondstats-f66`, ensuring `manifest` and `releases/<ver>` match cleanly). Ensure `Makefile:177` produces the exact filename expected by `updater.c` and documented in `docs/BUILDING.md`.
  5. In `Makefile`:
     - Replace `./$(BUILD)/test_*` and `./$(BUILD)/fuzz_smoke` with `$(if $(filter /%,$(BUILD)),,$(CURDIR)/)$(BUILD)/test_*` (or invoke `"$(BUILD)/test_*"` when `BUILD` starts with `/` and `./$(BUILD)/test_*` otherwise) so `make test BUILD=/tmp/...` works.
     - In `test-asan`, use `ASAN_BUILD ?= build-asan` and pass `BUILD=$(ASAN_BUILD)` so callers can override it.
  6. In `CMakeLists.txt:4`, either pass `-DBEYONDSTATS_VERSION="${BEYONDSTATS_VERSION}"` to both targets (and log/use it if desired) or remove the unused `file(STRINGS ...)` line.
  7. In `test/test_updater.c`, add assertions covering:
     - `bs_update_version_compare("v1.5.6-fork.59", "f65") < 0`
     - `bs_update_version_compare("f65", "f66") < 0`
     - `bs_update_version_compare("f99", "f100") < 0`
     - `bs_update_parse_release()` succeeding on a real JSON payload matching the current `VERSION` file (read `VERSION` at test runtime!) and rejecting mismatched asset names/URLs.
     - End-to-end `bs_update_install()` upgrading from `v1.5.6-fork.59` → `f65` → `f100`.
- **Acceptance criteria:**
  - `bs_update_parse_release()` and `bs_update_install()` accept and activate releases matching `VERSION` and `f100`.
  - `v1.5.6-fork.59 < f65 < f99 < f100` holds in `bs_update_version_compare()`.
  - `Makefile:177` output filename matches `build_expected_asset_url()` character-for-character.
  - `make test BUILD=/tmp/bs_test_out && rm -rf /tmp/bs_test_out` passes.
- **Verification commands:**
```sh
sh tools/check.sh
make test BUILD=/tmp/bs_wp01_test && rm -rf /tmp/bs_wp01_test
make test-asan && rm -rf build-asan
make fuzz-smoke BUILD=/tmp/bs_wp01_fuzz && rm -rf /tmp/bs_wp01_fuzz
```

---

### WP-02 — Harden Icon `view.json` Cleanup & Launcher Legacy DB Migration
- **Resolves:** `AUD-202` (HIGH), `AUD-203` (HIGH)
- **Prerequisites:** `WP-01`
- **Estimated effort:** `S`
- **Risk & rollback:** Low-Medium (touches `view.json` JSON query and launcher shell script). Rollback: `git revert` WP-02 commit.
- **Files & symbols:**
  - `src/app_icons.c`: `patch_view_json()`
  - `test/test_icons.c`: add edge-case `view.json` tests
  - `packaging/BeyondStats.app`: legacy migration block (lines 10-42) and crash-loop guard directory creation (lines 120-174)
  - `test/test_launcher.sh`: add WAL/SHM-isolation, covers recovery, and fresh-install crash-guard tests
- **Step-by-step instructions:**
  1. In `src/app_icons.c:275-305`:
     - Change `if (access(legacy_app_path, F_OK) != 0)` to `if (access(legacy_app_path, F_OK) != 0 && errno == ENOENT)`.
     - Rewrite `clean_sql` safely:
       - Always remove `$.applications.U_betterstats` via `json_remove(?1, '$.applications.U_betterstats')`.
       - ONLY rebuild `$.view.groups` when `json_type(?1, '$.view.groups') = 'array'` AND `json_array_length(?1, '$.view.groups') > 0`.
       - Inside the group map, preserve any group whose `json_type(g.value, '$.apps') != 'array'` completely untouched (`CASE WHEN json_type(g.value,'$.apps')='array' THEN json_set(g.value,'$.apps', json((SELECT json_group_array(a.value) FROM json_each(g.value,'$.apps') AS a WHERE a.value!='U_betterstats'))) ELSE g.value END`).
       - Order group reconstruction deterministically with `ORDER BY CAST(g.key AS INTEGER)`.
  2. In `test/test_icons.c`, add regression tests for `bs_icons_install()` when `BetterStats.app` does NOT exist and `view.json` has:
     - No `view` object at all (`{"applications":{"U_betterstats":{}}}`)
     - Empty `groups` (`{"applications":{},"view":{"groups":[]}}`)
     - A group without an `apps` key (`{"applications":{},"view":{"groups":[{"title":"@General","apps":["U_betterstats"]},{"title":"@Divider"}]}}`)
     - Verify `bs_icons_install()` returns `0`, registers `U_beyondstats`, preserves `@Divider` without adding `"apps":[]`, and preserves group ordering.
  3. In `packaging/BeyondStats.app:10-42`:
     - In the recovery block (`if [ -d "$legacy_dir" ] && [ -d "$stats_dir" ]`):
       - ONLY attempt moving `-wal` and `-shm` if `betterstats.db` itself existed AND `beyondstats.db` did NOT exist AND moving `betterstats.db` succeeded! Never move `-wal`/`-shm` next to an already-existing `beyondstats.db`.
       - Also recover `$legacy_dir/covers` if `[ -d "$legacy_dir/covers" ] && [ ! -e "$stats_dir/covers" ]`.
       - Apply the exact same coupled rule to the in-place rename block (lines 35-42): only rename `betterstats.db-wal`/`-shm` if `betterstats.db` was actually renamed to `beyondstats.db` in that pass.
       - Log migration failures to stderr (or `$stats_dir/app.log`) instead of silently discarding them with `2>/dev/null`.
     - Before writing `$guard_file` (`$stats_dir/qt-not-ready`) at line 171, ensure `mkdir -p "$stats_dir" 2>/dev/null || :`.
  4. In `test/test_launcher.sh`, add regression tests proving:
     - When `beyondstats.db` already exists AND `pbreadstats/betterstats.db-wal` exists, `beyondstats.db` is untouched AND `beyondstats.db-wal` is **NOT** created.
     - Fresh install (no `$stats_dir` yet) with failing Qt still creates `$stats_dir/qt-not-ready`.
- **Acceptance criteria:**
  - All new `test_icons` and `test_launcher.sh` edge cases pass under ASan/UBSan.
  - Existing `beyondstats.db` can never inherit orphaned legacy `-wal`/`-shm` files.
- **Verification commands:**
```sh
sh tools/check.sh
sh -n packaging/BeyondStats.app test/test_launcher.sh
make test-asan && rm -rf build-asan
```

---

### WP-03 — Fix Qt Eager Startup Stall & Eliminate Streak/Completed N+1 Query Storm
- **Resolves:** `AUD-204` (HIGH), `AUD-116` (HIGH / merged `AUD-109`)
- **Prerequisites:** `WP-02`
- **Estimated effort:** `L`
- **Risk & rollback:** Medium (refactors SQL aggregation in `stats_model.c` and QML tab lifecycle). Rollback: `git revert` WP-03 commit.
- **Files & symbols:**
  - `qt/qml/OverviewTab.qml`, `qt/qml/StreakTab.qml`, `qt/qml/CalendarTab.qml`, `qt/qml/CompletedTab.qml`
  - `src/stats_model.c`: `load_finished_metadata()`, `enrich_finished_book()`, `add_finished_book_hour_allocation()`, `bs_load_year()`, `bs_load_completed_books()`, `finished_books()`
  - `test/test_consistency.c`, `test/test_stats_model.c`: add scale/query-count or timing sanity test (e.g., 200 finished books)
- **Step-by-step instructions:**
  1. **Qt lazy tab loading (`AUD-204`):**
     - In `OverviewTab.qml:29`, `StreakTab.qml:142`, `CalendarTab.qml:48`, `CompletedTab.qml:25`, change `Component.onCompleted: refresh()` to `Component.onCompleted: if (visible) refresh()`.
     - Because `onVisibleChanged: if (visible) refresh()` already exists in all 4 tabs, only the initial visible tab (Overview) refreshes during `engine.load()` before `BEYONDSTATS_READY_FILE` is written; Streak, Calendar, and Completed load on first tap.
  2. **Eliminate duplicate `finished_books()` & `stats_overall()` calls in `bs_load_year()` (`AUD-116`):**
     - Keep the `finished_list finished` loaded at `src/stats_model.c:2047` alive until after `add_finished_book_hour_allocation()` instead of freeing it at line 2068 and reloading it at line 1938.
     - Compute `overall_stats overall` ONCE in `bs_load_year()` and pass `&overall` to `add_finished_book_hour_allocation()` and reuse `overall.streak_days` at line 2162.
  3. **Eliminate per-book `explorer-3.db` reopen and unused `stats_book_activity()` in Streak & Completed (`AUD-116`):**
     - In `finished_books()`, fetch `cpage`, `npage`, and `author` directly in the existing `explorer-3.db` query (`s.cpage`, `s.npage`, `IFNULL(b.author,'')`) and store them on `finished_book`! That eliminates the per-book `bs_open_explorer()` fallback in `load_finished_metadata()` completely.
     - In `add_finished_book_hour_allocation()`, do **NOT** call `enrich_finished_book()` / `enrich_book()` / `stats_book_activity()`. Instead:
       - Run ONE grouped SQLite query on `context->stats` that returns per `book_id`:
         - `total_recorded_seconds` (`SUM(active_seconds)`)
         - `tracked_pages` & `paced_seconds` (same formula as `stats_book_progress()`)
         - `year_recorded_seconds` (`SUM(CASE WHEN strftime('%Y', ...) = ?1 THEN active_seconds ELSE 0 END)`)
         - `month_recorded_seconds` (`SUM(CASE WHEN strftime('%Y-%m', ...) = ?2 THEN active_seconds ELSE 0 END)`)
         - `stats_cpage`, `stats_npage` (via `LEFT JOIN books`)
       - Feed each finished book's aggregated row directly into the exact same `estimate_prior_seconds()` helper and proportional allocation formula.
     - In `bs_load_completed_books()`, pass the already-loaded `finished_book` metadata (`cpage`, `npage`, `author`) to avoid reopening `explorer-3.db` per book.
  4. **Add regression test:** In `test/test_stats_model.c` (or `test/test_consistency.c`), insert 200 finished books with sessions across 2 years, verify `bs_load_year()` and `bs_load_completed_books()` match exact expected hour totals and complete in well under 500 ms under non-ASan host build.
- **Acceptance criteria:**
  - `grep -n 'Component.onCompleted: refresh()' qt/qml/*.qml` returns **zero** hits.
  - `bs_load_year()` calls `finished_books()` once, `stats_overall()` once, opens `explorer-3.db` at most once, and executes O(1) SQLite queries (independent of finished-book count) for hour allocation.
  - All existing `test_consistency` and `test_stats_model` assertions remain identical and pass.
- **Verification commands:**
```sh
! grep -n 'Component.onCompleted: refresh()' qt/qml/*.qml
sh tools/check.sh
make test-asan && rm -rf build-asan
```

---

### WP-04 — Fix InkView UI Bugs, Metric Inconsistencies & Qt Thread Lifecycle
- **Resolves:** `AUD-205` (MEDIUM), `AUD-206` (MEDIUM), `AUD-207` (MEDIUM), `AUD-208` (MEDIUM), `AUD-209` (MEDIUM), `AUD-212` (LOW)
- **Prerequisites:** `WP-03`, Owner decision **D2**
- **Estimated effort:** `M`
- **Risk & rollback:** Medium (touches InkView UI, `stats_db.c`, `stats_bridge.cpp`). Rollback: `git revert` WP-04 commit.
- **Files & symbols:**
  - `inkview/main.c`: `draw_overview()`, `pointer_up()`, `draw_cover()`, `format_time()`, `free_loaded_tab()`, `poll_data_changes()`, `show_completed_book()`, `draw_completed_detail()`, `main()`
  - `src/stats_db.c` / `src/stats_db.h`: `stats_overall()`, `stats_book_activity()`
  - `src/stats_model.c`: `bs_load_year()`, `bs_context_close()`
  - `qt/src/stats_bridge.cpp` / `.h`: `~StatsBridge()`, `checkForUpdates()`, `installUpdate()`, `currentBookMap()`
  - `qt/qml/OverviewTab.qml`, `qt/qml/main.qml`
  - `test/test_consistency.c`, `test/test_stats_model.c`
- **Step-by-step instructions:**
  1. **InkView Overview hit-test (`AUD-205`):** Extract `static int overview_book_top(void) { return content_top() + dp(20); }` and use it in BOTH `draw_overview()` (`inkview/main.c:625`) and `pointer_up()` (`inkview/main.c:2488`).
  2. **InkView UTF-8 cover initial (`AUD-209`):** In `draw_cover()` (`inkview/main.c:564`), copy the full first UTF-8 codepoint (1–4 bytes, validating continuation bytes `0x80..0xBF`) into `char initial[5]` instead of slicing `title[0]`.
  3. **InkView Completed live-reload preservation (`AUD-206`):**
     - Add `int64_t dialog_book_id;` to `app_state`. Set it in `show_completed_book()`.
     - Split `free_loaded_tab()` so live reload in `poll_data_changes()` preserves `app.completed_page` (clamping to valid page count after reload) and re-resolves `app.dialog_index` by matching `app.completed.books[i].book_id == app.dialog_book_id` (closing `DIALOG_COMPLETED` only if the book disappeared).
     - In `qt/qml/main.qml:220-235`, also refresh `dayDialog` when `dayDialog.visible` on `onDataChanged` (or track `selectedDay` on `CalendarTab`).
  4. **Metric consistency & overflow safety (`AUD-207`):**
     - Per Decision **D2**: if excluding `<= 60 s` opens, change `stats_db.c:246` from `logical_session_stats(db, bookid, &positive, NULL, &average)` to pass `&long_sessions` for `session_count` (matching `stats_db.h:7-8` and `stats_overall`) and update `test/test_consistency.c`. Otherwise update `stats_db.h:7-8` doc comment to document the deliberate distinction.
     - Filter `recovered = 0` consistently in `stats_overall.today_secs` (`stats_db.c:115-117`) to match `stats_book_activity.today_seconds`.
     - Filter `date(end_time,'unixepoch','localtime') <= date('now','localtime')` in `bs_load_year()` (`stats_model.c:2019-2020`) and filter `finished_books` dates `<= today` so future-dated rows cannot inflate `days_read` or `longest_streak`.
     - Add saturating addition `bs_add_i64_sat(a, b)` for `raw + prior` in `qt/src/stats_bridge.cpp:83` and `book_seconds + prior_seconds` in `inkview/main.c:679, 1350`; clamp `seconds < 0` to `0` in `inkview/main.c:247` (`format_time`).
  5. **Qt worker thread lifecycle & Wi-Fi prompt safety (`AUD-208`):**
     - Track active OTA `QThread *worker_` in `StatsBridge` (with `QPointer<QThread>`). In `~StatsBridge()`, if `worker_` is running, call `worker_->wait(5000)` before closing `context_`.
     - For `BS_UPDATE_CONNECT_PROMPT` in Qt `checkForUpdates(false)`, invoke `bs_update_network_connected()` / Wi-Fi connect prompt on the main thread (or add a thin `bs_update_connect_prompt()` call before spawning the download worker thread) so InkView modal dialogs are never launched from a background thread.
  6. **Minor polish (`AUD-212`):**
     - In `OverviewTab.qml:280` and `inkview/main.c:750`, either hide the per-book KPI row when no book is open (`tab.book.ok === true` / `cur && cur->ok`) or display `"—"` cleanly.
     - Append `" h"` / `" Std"` (or clarify label) on Overview's "Total reading time" (`OverviewTab.qml:395`, `inkview/main.c:797-799`).
     - In `src/stats_model.c:1560-1561`, add `#ifdef BS_USE_WAL sqlite3_wal_checkpoint_v2(...) #endif` before `sqlite3_close()` to match `tracker_close()`.
     - Log a warning to `stderr` if `bs_icons_install()` returns non-zero in `qt/src/installer.cpp:41` and `inkview/main.c:2701` (and skip the redundant call if `BEYONDSTATS_PREPARED=1` is exported by `BeyondStats.app` after `--prepare` succeeds).
- **Acceptance criteria:**
  - `draw_overview()` and `pointer_up()` share `overview_book_top()`.
  - Multibyte UTF-8 title initial (`"Über"`) extracts `"Ü"`, not `0xC3`.
  - No signed overflow UB on `INT64_MAX` `prior_seconds`.
  - `~StatsBridge()` joins any running OTA worker thread cleanly.
- **Verification commands:**
```sh
sh tools/check.sh
make test-asan && rm -rf build-asan
```

---

### WP-05 — Updater Lifecycle Hardening, Signature Policy & Conditional Legacy Handler Cleanup
- **Resolves:** `AUD-104` (MEDIUM), `AUD-105` (MEDIUM), `AUD-112` (MEDIUM)
- **Prerequisites:** `WP-04`, Owner decisions **D3**, **D4**
- **Estimated effort:** `M`
- **Risk & rollback:** Medium (touches OTA restart/pruning and autostart config). Rollback: `git revert` WP-05 commit.
- **Files & symbols:**
  - `src/updater.c`: `copy_digest()`, `bs_update_install()`, `bs_update_restart()`, `bs_update_verify_signature()`, add `prune_old_releases()`
  - `packaging/BeyondStats.app`: read `previous` fallback if `current` release is missing/broken
  - `inkview/main.c`: `install_update()` (lines 2057-2062)
  - `src/autostart.c`: conditional `betterstats-handler.app` cleanup when `BetterStats.app` is absent (if D3 = Yes)
  - `test/test_updater.c`, `test/test_launcher.sh`, `test/test_autostart.c`
- **Step-by-step instructions:**
  1. **Reject `digest: null` during check (`AUD-105`):** In `src/updater.c:437-440` (`copy_digest()`), return `0` when `type == SQLITE_NULL` (or reject empty digest in `bs_update_parse_release()`) so `bs_update_check()` never advertises an unverified release that cannot be installed. Update `test/test_updater.c:445-453` accordingly.
  2. **Signature policy (`AUD-105`, per D4):**
     - If D4 = Ed25519: vendor a compact audited Ed25519 verifier (e.g., TweetNaCl / Monocypher `crypto_ed25519_check`), embed the owner's public key, require `<asset>.sig` in the release, and verify in `bs_update_verify_signature()`.
     - If D4 = TLS + SHA-256 only: document the explicit trust boundary in `src/updater.h` / `docs/BUILDING.md` and remove the misleading no-op `bs_update_verify_signature()` hook so no caller mistakes it for cryptographic signing.
  3. **Deterministic restart wait (`AUD-104`):** In `src/updater.c:1288-1315` (`bs_update_restart()`), record `pid_t parent = getpid();` before `fork()`. In the child, poll `kill(parent, 0) == 0` in 50 ms `nanosleep()` steps (up to 5 s max) instead of blind `sleep(2)`, then `execl("/bin/sh", "sh", launcher, NULL)`.
  4. **Release pruning & `previous` fallback (`AUD-104`):**
     - After successful activation + `write_previous_pointer()` in `bs_update_install()`, prune entries in `applications/beyondstats/releases/` other than `info->latest_version` and `current_info.current_version` (keep latest + previous = 2 releases max).
     - In `packaging/BeyondStats.app:65-69`, if `$release` does not exist or lacks the required `$inkview_bin`, fall back to validating and running the version in `$base/previous` (if valid via the same `case` check) before exiting 1.
     - In `inkview/main.c:2057-2062`, when `bs_update_restart() != 0`, set `app.update_state = UPDATE_ERROR;` and redraw if Settings is open.
  5. **Conditional legacy handler cleanup (`AUD-112`, if D3 = Yes):**
     - In `src/autostart.c`, when `applications/BetterStats.app` does not exist (`access(..., F_OK) != 0 && errno == ENOENT`), remove `betterstats-handler.app` from `extensions.cfg` (via `patch_handler_config(..., "betterstats-handler.app", 0, ...)`) and unlink `system/bin/betterstats-handler.app` ONLY if it contains `# BetterStats autostart` marker. Preserve it completely while `BetterStats.app` still exists. Add tests in `test/test_autostart.c`.
- **Acceptance criteria:**
  - `test_updater` verifies old releases beyond `(current, previous)` are pruned and `digest: null` is rejected at parse time.
  - `test_launcher.sh` verifies fallback to `previous` when `current` points to a missing release dir.
  - If D3 = Yes, `test_autostart` verifies `betterstats-handler.app` is kept while `BetterStats.app` exists and removed once deleted.
- **Verification commands:**
```sh
sh tools/check.sh
make test-asan && rm -rf build-asan
```

---

### WP-06 — Dead Code Cleanup, Quality Gates, Brand Leaks & Doc Sync
- **Resolves:** `AUD-106` (MEDIUM), `AUD-108` (LOW), `AUD-211` (LOW), `AUD-107` (LOW)
- **Prerequisites:** `WP-05`, Owner decision **D5**
- **Estimated effort:** `M`
- **Risk & rollback:** Low (dead-code removal, docs, test/check scripts). Rollback: `git revert` WP-06 commit.
- **Files & symbols:**
  - `src/bs_log.{c,h}`, `src/bs_time.{c,h}`, `src/bs_check.h`, `src/bs_validate.{c,h}`, `src/updater.c`, `src/sha256.c`, `src/stats_model.{c,h}`, `src/tracker.{c,h}`
  - `qt/qml/main.qml:504`, `inkview/main.c:1622`, `docs/KOREADER.md:56`
  - `README.md`, `FORK_CHANGES.md`, `docs/HANDOVER.md`, `docs/BUILDING.md`
  - `tools/check.sh`, `Makefile`, `CMakeLists.txt`, `test/test_updater.c`, `test/fuzz/fuzz_smoke.c`
- **Step-by-step instructions:**
  1. **Fix German brand leaks & stale prose (`AUD-211`):**
     - `qt/qml/main.qml:504` and `inkview/main.c:1622`: replace `Better-Stats-Handler` with `BeyondStats-Handler`.
     - `docs/KOREADER.md:56`: replace `Better Stats` with `BeyondStats`.
     - `src/updater.c:54-61`: remove hardcoded `1.3.2` release-notes strings (replace with empty strings or current-release notes if `BEYONDSTATS_RELEASE_NOTES_VERSION` is wired) and either remove or compile/run `test/test_updater.c:548-582` with an explicit `-D` target so there is no dead `#ifdef` test block.
  2. **Resolve unwired foundations (`AUD-108`):**
     - Wire `bs_valid_release_name` (in `updater.c:safe_name`), `bs_valid_relative_filename` (in `sha256.c:is_safe_checksum_name`), `bs_valid_cache_key` (in `stats_model.c:safe_cache_key`), and `bs_parse_date_strict` (in `db_util.h`), OR remove dead unused files (`bs_log.{c,h}`, `bs_time.{c,h}`, `bs_check.h`) from `Makefile` and `CMakeLists.txt` if not adopting them — do not ship unreferenced `.c` files in all 3 ARM binaries.
     - Either switch `bs_context_open()` to try `tracker_open_readonly()` first (falling back to `tracker_init()` only if DB doesn't exist / needs migration) or remove dead `tracker_open_readonly()`.
     - Remove unused `bs_load_year_books()` / `bs_year_books_free()` (or clearly mark deprecated if kept for tests).
  3. **Strengthen local quality gates (`AUD-106`, per D5):**
     - Add a `make check` target in `Makefile` running `sh tools/check.sh`, `make test`, `make test-asan`, `make fuzz-smoke`, and (when `shellcheck` is installed) `shellcheck packaging/BeyondStats.app packaging/activate-release tools/*.sh test/test_launcher.sh`.
     - Add a tripwire in `tools/check.sh` banning `Better-Stats-Handler` / `Better Stats` in `src/ qt/ inkview/`.
     - Expand `test/fuzz/fuzz_smoke.c` to also feed mutated buffers into `patch_handler_config()` (`src/file_handler_config.c`) and `bs_update_parse_release()` (`src/updater.c`) so real parsers — not just 5 tiny string checks — are mutation-tested.
     - If D5 chooses CI restoration, add a minimal `.github/workflows/host-tests.yml` running `make check`.
  4. **Sync docs (`AUD-211`, `AUD-107`):**
     - Update `README.md:30, 116` (`to_install/live/` and `to_install/archive/`, accurate local `make check` commands).
     - Update `FORK_CHANGES.md:18` so it matches actual CI/local gate reality (D5).
     - Scrub `<local-windows-path>` personal paths and stale `v1.5.6-fork.59` "Current State" sections in `docs/HANDOVER.md`.
     - Add a one-line header note in `audit/RESOLUTION_PLAN_v2.md` marking it superseded by `RESOLUTION_PLAN_4.md`.
- **Acceptance criteria:**
  - `grep -rn 'Better-Stats-Handler\|Better Stats' src qt inkview docs/KOREADER.md` returns empty.
  - Zero unreferenced `.c` files compiled into `CMakeLists.txt` or `Makefile` `INKVIEW_SOURCES`.
  - `make check` runs end-to-end and passes cleanly.
- **Verification commands:**
```sh
! grep -rn 'Better-Stats-Handler\|Better Stats' src qt inkview docs/KOREADER.md
sh tools/check.sh
make test-asan && rm -rf build-asan
make fuzz-smoke BUILD=/tmp/bs_wp06_fuzz && rm -rf /tmp/bs_wp06_fuzz
```

---

## Test Strategy & Golden-Path Smoke Test

### Automated Regression Matrix (Host)
1. **Tripwires:** `sh tools/check.sh` (must stay green on every commit; includes `CLOCK_BOOTTIME`, `processEvents`, `QIODevice::Truncate`, `SetClip`, weak-symbol stubs, LF endings, and new brand/version checks).
2. **Sanitizers:** `make test-asan` (`-Wall -Wextra -Werror -fsanitize=address,undefined`) covering all 12 suites + new WP-01..WP-06 tests.
3. **Parser mutation smoke:** `make fuzz-smoke` (validators + `patch_handler_config` + `bs_update_parse_release`).
4. **Shell syntax & lint:** `sh -n` and `shellcheck` on `packaging/BeyondStats.app`, `packaging/activate-release`, `tools/*.sh`, `test/test_launcher.sh`.

### On-Device Golden-Path Smoke Test (PocketBook Era Lite / PB710 + hard-float if available)
Run after building the final post-WP-06 package (`make package`) and copying `to_install/live/` via USB:
1. **Fresh & upgrade launch:** Open BeyondStats → confirm custom icon in top app row, no ghost `Better Stats` tile, fast cold start (Overview loads immediately without waiting for Completed covers).
2. **Overview tab:** Verify bottom "ALL BOOKS" row sits cleanly above the firmware nav bar; switch books by tapping left/right arrows (both Qt and InkView fallback); verify `This book today`, `avg min/session`, and `pages/hour` are book-scoped.
3. **Reading tracking (`CLOCK_BOOTTIME`):** Open an EPUB via stock reader, turn 5+ pages over ~10 minutes including CPU-suspend pauses (2–3 min per page), close book → reopen BeyondStats and confirm full ~10 min credited (not ~10–30 s) and zero phantom time after reader closes.
4. **Streak, Calendar & Completed:** Verify Streak loads smoothly without freeze, completed-book hours match between Completed detail and Streak totals, German umlaut titles without covers render proper initial on InkView, and Back key dismisses dialogs cleanly.
5. **OTA end-to-end:** Publish a real test release matching the D1 contract on `Lithexf/BeyondStats` → Settings → **Check now** → verify release is detected, downloaded, SHA-256 verified, activated atomically, old releases pruned, and BeyondStats restarts cleanly into the new version.
6. **Legacy migration safety:** Test launching with a pre-existing `system/beyondstats/beyondstats.db` alongside a stale `system/pbreadstats/betterstats.db-wal` → confirm `beyondstats.db` opens cleanly with no foreign `-wal` copied over.
