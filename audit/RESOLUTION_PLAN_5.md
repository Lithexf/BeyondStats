# BeyondStats — Resolution Plan 5 (Self-Contained Executor Prompt)

> **Status: COMPLETED — SHIPPABLE (2026-12-23)**  
> All findings from `AUDIT_REPORT_5.md` are resolved and verified with zero CRITICAL, zero HIGH, zero MEDIUM, and zero actionable LOW issues remaining:
> - **`AUD-301` (HIGH):** RESOLVED (`63ad250`) — `find_latest_session_row()`, `write_current()` rollback, and 3-session sleep-break + restart regression test.
> - **`AUD-302` (HIGH):** RESOLVED (`5e759e9`) — removed `NetDisconnect`/`reconnect_network()`, single 10 s check, main-thread `bs_update_network_connected()`, `BS_UPDATE_CONNECT_NONE` in Qt worker, 12 s shutdown wait.
> - **`AUD-303` (MEDIUM):** RESOLVED (`02dc854`, final live build) — standardized everywhere to `BeyondStats-fXY` (hyphen per owner decision) across `Makefile`, `to_install/live/`, `to_install/archive/`, and docs.
> - **`AUD-304` (MEDIUM):** RESOLVED (`1b66016`, `408c478`) — unified `recovered = 0` and `<= date('now','localtime')` filters across Overview, Streak, and Calendar with regression tests.
> - **`AUD-305` (MEDIUM):** RESOLVED (`1b66016`) — compact 3-word cover-width titles on Completed shelf; `"Book details"` popup shows full title, full author, Days spent, Time spent reading, and Sessions spent reading without duplication or InkView bottom clipping.
> - **`AUD-306` (MEDIUM):** RESOLVED (`63ad250`, `5b426e4`) — 10×50 ms `acquire_pidfile()` retry loop in `src/daemon.c` and real `/proc/<pid>/exe` upgraded-daemon handoff test in `test/test_daemon.c`.
> - **`AUD-307` (LOW):** RESOLVED (`5e759e9`, `635f26c`) — removed `packaging/activate-release`, dormant release-notes UI/code, `bs_load_year_books()`, and `bs_valid_relative_filename()`.
> - **`AUD-106` (LOW):** RESOLVED (`635f26c`) — added in-memory mutation fuzzing for EPUB OPF, FB2 XML/base64, RFC 1952 gzip, and ZIP/CBZ cover parsers in `test/fuzz/fuzz_smoke.c` and ASan/UBSan fuzz execution in `make check`.
> - **Owner invariants preserved:** Check-only Wi-Fi notifier only (no Wi-Fi downloads/installs/release-notes), no GitHub Actions CI, `BeyondStats-fXY` hyphen naming.

**Paired Audit Report:** `audit/AUDIT_REPORT_5.md`  
**Baseline Commit:** `eccbfe9c3381254ed2ae9419e40a9e1ee329683c` (`main`, commit 80)  
**Target State:** Zero CRITICAL/HIGH findings, clean `make check`, and a freshly built, checksum-verified `to_install/live/` ARM bundle ready to install on PocketBook.

---

## Strategy & Order of Attack

1. **WP-01 — Fix tracker daemon-restart session corruption & daemon upgrade-handoff race (`AUD-301`, `AUD-306`):** Close the HIGH data-integrity bug in `src/tracker.c` first and harden + test `src/daemon.c` upgrade handoff.
2. **WP-02 — Fix Qt update-check thread shutdown & off-main-thread Wi-Fi reconnect (`AUD-302`):** Close the HIGH concurrency/network bug in `src/updater.c` and `qt/src/stats_bridge.cpp`.
3. **WP-03 — Unify Streak/Calendar future-date filters, polish Completed detail dialog, & align `Makefile` ZIP naming (`AUD-304`, `AUD-305`, `AUD-303`):** Small, clean correctness/UX/packaging fixes before cutting the next release bundle.
4. **WP-04 (Optional cleanup) — Trim residual dead code (`AUD-307`) & expand cover-parser fuzzing (`AUD-106`):** Only if owner approves deleting unused `activate-release`/release-notes plumbing; otherwise skip and go straight to building `to_install/live/`.
5. **Final Build — Rebuild `to_install/live/` (`f<N>`) via `bwrap` toolchains & run `make check` (`AUD-303`).**

---

## Guardrails for the Executing Agent

- Execute **strictly sequentially** (`WP-01` → `WP-02` → `WP-03` → optional `WP-04` → live build).
- Commit once per WP under `Lithexf`; never touch files outside the current WP's listed scope.
- Run the WP's exact verification commands after every WP before committing.
- Never reintroduce Wi-Fi ZIP downloads/installs (locked owner decision D1/D4) and never add GitHub Actions CI (locked owner decision D5).
- Do not draft a GitHub release unless explicitly requested.

---

## Human Decisions Required Before Execution

| # | Question | Default if not specified |
|---|---|---|
| Q1 | Remove duplicated title inside Completed detail body (keep title in dialog header only, freeing space for Author + stats)? (`AUD-305`) | Remove duplicate inner title in both Qt and InkView |
| Q2 | Delete unused `packaging/activate-release` and dormant empty release-notes dialog UI? (`AUD-307`) | Skip WP-04 (leave dormant) unless owner confirms deletion |
| Q3 | Change `Makefile` ZIP output from `BeyondStats-$(PACKAGE_VERSION).zip` to `BeyondStats_$(PACKAGE_VERSION).zip` to match `to_install/live/`? (`AUD-303`) | Standardize on underscore `BeyondStats_$(PACKAGE_VERSION).zip` |

---

## Sequential Work Packages

### WP-01 — Fix Tracker Restart Adoption Bug & Harden Daemon Upgrade Handoff
- **Goal:** Prevent daemon restarts after a sleep break from overwriting an earlier `opentime` row's `end_time` across newer rows, prevent state mutation before `write_current()` commits, and eliminate the PID-unlink retry race in daemon upgrade handoff.
- **Resolves:** `AUD-301` (HIGH), `AUD-306` (MEDIUM)
- **Prerequisite:** None (start here)
- **Estimated Effort:** `S`
- **Risk / Rollback:** Low — isolated to `src/tracker.c`, `src/daemon.c`, `test/test_tracker.c`, `test/test_daemon.c`; single-commit revertable.
- **Files & Symbols:**
  - `src/tracker.c`: `adopt_recent_row()`, `tracker_observe()` (`fresh` and `session_broken` branches)
  - `src/daemon.c`: `run_daemon()` (`acquire_pidfile()` retry loop after `stop_daemon()`)
  - `test/test_tracker.c`: add daemon-restart-after-sleep-break regression test
  - `test/test_daemon.c`: add upgrade-handoff / retry verification
- **Step-by-Step Instructions:**
  1. In `src/tracker.c`, replace `adopt_recent_row()` with `find_latest_session_row(tracker *t, int64_t bookid, int64_t min_start, int64_t max_ts, int64_t *start_out, int64_t *end_out, int64_t *active_out)` querying:
     ```sql
     SELECT start_time, end_time, active_seconds FROM sessions
     WHERE book_id=?1 AND start_time>=?2 AND start_time<=?3
     ORDER BY start_time DESC LIMIT 1
     ```
  2. In `tracker_observe()`'s `fresh` branch (`src/tracker.c:866-926`):
     - Call `find_latest_session_row(t, s->bookid, s->opentime, s->position_ts, &lat_start, &lat_end, &lat_active)`.
     - If a row exists (`rc == 1`):
       - If `s->position_ts <= lat_end + PRESENCE_GAP_SECONDS`: adopt `(lat_start, lat_active)` (handles both uninterrupted `opentime`, post-midnight, and in-progress post-break rows!).
       - Else (`s->position_ts > lat_end + PRESENCE_GAP_SECONDS` — daemon restarted *after* a >5-minute break while `eink-reader` stayed open with stale `s->opentime`!): do **NOT** overwrite `lat_start` or `s->opentime`! Instead, insert and adopt a **new** row at `start_row = s->position_ts` (guaranteed `> lat_end + PRESENCE_GAP_SECONDS`) with `row_base = 0`!
     - Only if `rc == 0` (no row in `[s->opentime, s->position_ts]` yet): fall back to `insert_session(t, s->bookid, s->opentime, s->position_ts, s->cpage, 1)` + `adopt_row(t, s->bookid, s->opentime, &row_base)` as before.
  3. In both `fresh` (`911-924`) and `session_broken` (`966-979`), save previous `t->cur_*` fields (or write into a local `tracker saved = *t;` and restore `*t = saved;` if `write_current(...) != 0`) so a failed `write_current()` never leaves in-memory state ahead of SQLite!
  4. In `src/daemon.c:446-454`, after `stop_daemon() == 0`, retry `acquire_pidfile()` up to 10 times with a 50 ms `nanosleep` if it transiently returns `-1`, covering the tiny window between `unlink(PIDFILE)` and `close(pid_fd)` in the exiting daemon.
  5. Add a regression test in `test/test_tracker.c`:
     - Book 89 opened at `1000`, Row 1 `1000..4600` (3600 s), sleep break, Row 2 `11800..13000` (1200 s).
     - Simulate daemon restart (`tracker_clear_active(&t)`) and next page turn at `13600` (`opentime = 1000`, `position_ts = 13600`, `present = 0`), followed by 10 min reading (`13600..14200`).
     - Assert 3 distinct rows exist, Row 1 still has `end_time == 4600` and `active_seconds == 3600`, Row 2 still has `end_time == 13000` and `active_seconds == 1200`, and `stats_book_activity()` reports `session_count == 3` and `avg_session_min == 30.0` (`(60+20+10)/3`).
- **Acceptance Criteria:**
  - Restarting the daemon after a sleep break never modifies earlier rows' `end_time` or merges distinct sittings.
  - Failed `write_current()` leaves `tracker` state unchanged.
  - All host and ASan/UBSan tests pass with `-Wall -Wextra -Werror`.
- **Verification Commands:**
  ```sh
  make test-asan && sh tools/check.sh
  ```

---

### WP-02 — Fix Qt Update-Check Thread Exit & Remove Off-Main-Thread Wi-Fi Reconnect
- **Goal:** Prevent `~StatsBridge()` from exiting while a blocking download thread is still running, and ensure InkView network APIs (`NetConnectSilent`, `NetDisconnect`) are never invoked from a Qt background worker thread.
- **Resolves:** `AUD-302` (HIGH)
- **Prerequisite:** WP-01
- **Estimated Effort:** `S`
- **Risk / Rollback:** Low — isolated to `src/updater.c` and `qt/src/stats_bridge.cpp`.
- **Files & Symbols:**
  - `src/updater.c`: `download_to()`, `bs_update_check()`, remove unused `reconnect_network()`
  - `qt/src/stats_bridge.cpp`: `StatsBridge::~StatsBridge()`, `StatsBridge::checkForUpdates(bool)`
- **Step-by-Step Instructions:**
  1. In `src/updater.c:659`, reduce the read-only GitHub tag JSON fetch timeout from `20 s` with `retry=1` (40 s worst case) to **`timeout=10, retry=0`** (10 s single attempt — this is a tiny <10 KB JSON check, not a 64 MB OTA download!), and remove `reconnect_network()` from `download_to()` so a transient GitHub failure never calls `NetDisconnect()`/`NetConnectSilent()` off the main thread or drops the user's Wi-Fi!
  2. In `qt/src/stats_bridge.cpp:426-445`:
     - For `automatic == true`: call `bs_update_network_connected()` (or `NetConnectSilent` via a small main-thread helper `bs_update_connect_silent()` in `src/updater.{h,c}`) **on the main thread** before spawning `FunctionThread`, and pass `BS_UPDATE_CONNECT_NONE` into the worker thread so **zero** InkView `NetConnect*` calls ever run off the main thread!
     - Wait: keep `automatic == true` completely silent and non-blocking if Wi-Fi is not already connected (`if (automatic && !bs_update_network_connected()) return;` — matches the user's requirement: *"check the repo if wifi is available"*!).
  3. In `qt/src/stats_bridge.cpp:145-149`: increase `updateWorker_->wait(12000)` (exceeding the 10 s `QuickDownloadExt3` timeout) so the worker thread is guaranteed to finish cleanly before `~StatsBridge()` returns!
  4. Verify `test/test_updater.c` still passes 100% (update any retry-expectation test if one exists).
- **Acceptance Criteria:**
  - `src/updater.c` contains zero `NetDisconnect` calls.
  - `qt/src/stats_bridge.cpp` always passes `BS_UPDATE_CONNECT_NONE` to the worker thread, and `~StatsBridge()` wait timeout (`12000 ms`) exceeds `download_to()` worst-case timeout (`10 s`).
  - Automatic check only runs network fetch when Wi-Fi is already connected (`bs_update_network_connected()`).
- **Verification Commands:**
  ```sh
  ! grep -n 'NetDisconnect' src/updater.c
  make test-asan && sh tools/check.sh
  ```

---

### WP-03 — Unify Future-Date Streak Filters, Polish Completed Dialog Layout, & Align `Makefile` ZIP Name
- **Goal:** Close minor query consistency, Completed dialog layout, and packaging filename discrepancies before cutting the next release bundle.
- **Resolves:** `AUD-304` (MEDIUM), `AUD-305` (MEDIUM), `AUD-303` (MEDIUM, Makefile portion)
- **Prerequisite:** WP-02
- **Estimated Effort:** `S`
- **Risk / Rollback:** Low — isolated to `src/stats_model.c`, `qt/qml/main.qml`, `inkview/main.c`, `Makefile`.
- **Files & Symbols:**
  - `src/stats_model.c`: `bs_load_year()` (`year_secs_sql`, `month_secs_sql`), `add_finished_book_hour_allocation()`
  - `qt/qml/main.qml`: `completedBookDialog`
  - `inkview/main.c`: `completed_detail_layout()`, `draw_completed_detail()`
  - `Makefile`: `package` target ZIP filename (`BeyondStats_$(PACKAGE_VERSION).zip`)
- **Step-by-Step Instructions:**
  1. In `src/stats_model.c`, add `AND date(end_time,'unixepoch','localtime') <= date('now','localtime')` to `year_secs_sql` (`2168`), `month_secs_sql` (`2180`), and the `raw_year`/`raw_month` `CASE` predicates in `add_finished_book_hour_allocation()` (`1939-1943`) so future clock-skewed rows cannot inflate Streak hours while excluded from heatmap/streaks.
  2. In `qt/qml/main.qml` (`completedBookDialog`, lines `706-741`) and `inkview/main.c` (`draw_completed_detail()`, lines `1381-1409`): remove the redundant inner `title` line (since the dialog header already displays `book.title`) so the right column cleanly displays **Author** (if non-empty, bold/primary or muted), **Days spent**, **Time spent reading**, and **Sessions spent reading** with comfortable padding even on compact screens. *(Confirm Q1 with owner first.)*
  3. In `Makefile:170, 191, 192`: change `BeyondStats-$(PACKAGE_VERSION).zip` → `BeyondStats_$(PACKAGE_VERSION).zip` (and update `docs/BUILDING.md:56` to match). *(Confirm Q3 with owner first.)*
- **Acceptance Criteria:**
  - Future-dated sessions contribute 0 seconds to Streak year/month totals.
  - Completed dialog displays title (in header), cover, author, Days spent, Time spent reading, Sessions spent reading cleanly with no duplicate title and ample bottom margin on InkView.
  - `Makefile` ZIP naming matches `to_install/live/BeyondStats_<ver>.zip`.
- **Verification Commands:**
  ```sh
  make check
  cc -fsyntax-only -Wall -Wextra -Werror -std=gnu11 -DPLATFORM_FC \
    -Ithird_party/pocketbook-sdk-qt6/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local/include \
    -Isrc -Ivendor inkview/main.c
  ```

---

### WP-04 (Optional) — Remove Dormant OTA/Release-Notes Dead Code & Add Cover-Parser Fuzzing
- **Goal:** Remove unused `packaging/activate-release`, permanently empty release-notes dialog UI, and test-only helpers (only if approved in Q2), and add a fuzz smoke pass over cover XML/FB2/ZIP helpers.
- **Resolves:** `AUD-307` (LOW), `AUD-106` (LOW)
- **Prerequisite:** WP-03 + Owner confirmation on Q2
- **Estimated Effort:** `M`

---

### Final Release Build — Cut Fresh `to_install/live/` Bundle (`AUD-303`)
- **Goal:** After WP-01..WP-03 (and optional WP-04) are committed and `make check` is green, bump `VERSION` to `f<commit_count>`, archive `to_install/live/` (`f75`) to `to_install/archive/beyondstats-f75/`, rebuild all 3 ARM EABI5 binaries via the cached `bwrap` toolchains (`~/.cache/beyondstats-toolchains/{qt6,bookworm}`), package `to_install/live/BeyondStats_f<N>.zip`, verify `file` / `SHA256SUMS` / `SCRIPTS.SHA256`, update `to_install/README_FIRST.txt`, `FORK_CHANGES.md`, and `docs/HANDOVER.md`, commit under `Lithexf`, and push (no GitHub release draft unless requested).

---

## Quick Wins List
1. **WP-01 (`AUD-301`):** ~25 lines in `src/tracker.c` eliminate the daemon-restart session-corruption bug.
2. **WP-02 (`AUD-302`):** Switching `download_to()` to `timeout=10, retry=0`, removing `NetDisconnect()`, and waiting `12000 ms` in `~StatsBridge()` fixes both the exit hang and off-main-thread InkView Wi-Fi calls in ~20 lines.
3. **WP-03 (`AUD-304` + `AUD-305`):** ~15 lines align future-date filtering and clean up the Completed detail dialog spacing.

---

## Golden-Path On-Device Smoke Test (After Rebuilding `to_install/live/`)
1. Copy `to_install/live/{BeyondStats.app, beyondstats/, icons/}` into PocketBook `applications/` over USB; eject (do **not** reboot).
2. Open **BeyondStats** → confirm upgraded daemon replaces old daemon automatically, launcher icon renders, Overview loads quickly (lazy tabs).
3. Read an EPUB for 5+ min, lock cover for >6 min without closing the book, unlock and read 5+ min → confirm Overview shows 2 distinct sessions with accurate `avg min/session` and no Day-1 overwrite overnight.
4. Briefly leave book to check BeyondStats (<5 min) and resume reading → confirm it stays 1 continuous session.
5. Open **Completed** tab and tap a finished book cover → confirm **Title**, **Cover**, **Author**, **Days spent** (calendar span from start to finish, or `—` if untracked), **Time spent reading (`h m`)**, and **Sessions spent reading** render cleanly without clipping.
6. With Wi-Fi on, tap **Settings → Check now** (and test closing the app mid-check) → confirm clean check-only popup / status with no hang or Wi-Fi drop.
