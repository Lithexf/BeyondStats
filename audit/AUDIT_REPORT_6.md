# BeyondStats — Lead Code Audit 6

**Date:** 2027-01-02  
**Audited Branch / Commit:** `main` @ `5dfa1063115d9057223455af315267af8eb9a6c1` (201 total commits; 121 commits since Audit 5) **+ uncommitted working-tree diff** (`src/daemon.c`, `src/stats_model.c`, `syslog/daemon.c`, `syslog/device_logs/README.md`, `test/test_daemon.c`, `test/test_stats_model.c`, and untracked `syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl`)  
**Prior Audit Report:** `audit/AUDIT_REPORT_5.md` (`eccbfe9`, commit 80, 2026-12-23) & `audit/AUDIT_5_CLOSURE.md` (`d534efe`, `BeyondStats-f90`)  
**Paired Resolution Plan:** `audit/RESOLUTION_PLAN_6.md`  
**Mode:** Strictly read-only on codebase; only `audit/` files created or updated in place. All 9 regression tripwires (`tools/check.sh`), `tools/check_hardfp_symbols.sh`, POSIX `sh -n`, strict `-fsyntax-only -Wall -Wextra -Werror` checks on `inkview/main.c` and `syslog/{telemetry,test_telemetry,inkview_main}.c`, release ZIP/SHA-256 verification, and zero-telemetry/zero-German/privacy scans were executed directly against the current repository state.

---

## Executive Summary

**Not shippable as-is — fix 5 verified HIGH bugs (`AUD-601`..`AUD-605`), commit the pending Run 9 fixes, and rebuild the live release bundle before shipping.** The single biggest risk is silent loss of reading time after checking BeyondStats mid-book: exiting the BeyondStats app leaves the background daemon stuck in infinite sleep while the resident PocketBook reader resumes buffered reading (`AUD-601`, confirmed directly in PB619 `run-09` device logs), and on InkView any background screen repaint permanently suppresses tracking (`AUD-602`). Three additional high-severity defects remain: a regression in late-night/post-break buffered session recovery (`AUD-603`), a lock-screen refresh throttle that freezes during PocketBook CPU sleep for hours or days (`AUD-604`), and full-resolution loading of up to 31 book covers at once on the Qt Calendar tab risking out-of-memory crashes (`AUD-605`). Beyond these 5 blockers, 23 MEDIUM defects span contradictory Streak numbers (yearly hours exceeding lifetime hours, zero streak counts shown on the `"Streak"` tab), cross-resolution layout/touch bugs, duplicate 2.33 MB lock-screen writes, an unwired `sdk/` directory, untested `syslog/` duplicates, and 191.91 MiB of archived binaries inside git. Security posture remains strong (zero secrets, check-only HTTPS version check, clean telemetry isolation).

---

## Delta Since Last Audit (`AUDIT_REPORT_5.md` @ `eccbfe9` → `5dfa106` + Working Tree)

### Resolved (5 of 9 Audit-5 Findings Fully Intact)
- **`AUD-302` (HIGH — Qt update worker 5 s wait vs 40 s check; off-main-thread `NetDisconnect`/`NetConnectSilent`):** **RESOLVED** (`5e759e9`) — `NetDisconnect`/`reconnect_network` removed (`tools/check.sh` tripwire verified), single `CHECK_TIMEOUT_SECS = 10` (`src/updater.c:37, 464`), main-thread `bs_update_network_connected()` (`qt/src/stats_bridge.cpp:471`), `BS_UPDATE_CONNECT_NONE` in worker (`489`), and `12000 ms` join wait in `~StatsBridge()` (`180-183`).
- **`AUD-304` (MEDIUM — future-date & `recovered = 1` query filter inconsistency):** **RESOLVED** (`1b66016`, `408c478`) — `recovered = 0` and `<= date('now','localtime')` are uniformly applied across `src/stats_db.c` (`100-143, 190-200, 276-290, 322-330, 366-371`) and `src/stats_model.c` (`2359-2380, 2517-2520, 2606-2624, 2702-2705, 2837-2841`). *(New post-f90 metric drifts — Streak `lifetime_hours` vs `year_seconds` and per-row `> 10 s` `Read Today` — are tracked as `AUD-606` and `AUD-607`.)*
- **`AUD-305` (MEDIUM — Completed book detail dialog duplicated title & tight InkView bottom border):** **RESOLVED** (`1b66016`) — Both frontends use `"Book details"` header (`qt/qml/main.qml:197, 235`, `inkview/main.c:1760`), render title once in body, and size InkView height dynamically. *(Residual unclipped stat lines when clamped on compact/landscape screens tracked under `AUD-623`.)*
- **`AUD-306` (MEDIUM — daemon upgrade handoff PID-unlink race & missing test):** **RESOLVED** (`63ad250`, `5b426e4`) — 10×50 ms `acquire_pidfile()` retry loop in `src/daemon.c:800-805` and `syslog/daemon.c:870-875`; live `/proc/<pid>/exe` handoff test in `test/test_daemon.c:304`.
- **`AUD-307` (LOW — dead `packaging/activate-release`, release-notes UI, `bs_load_year_books()`, `bs_valid_relative_filename()`):** **RESOLVED** (`5e759e9`, `635f26c`) — all removed; zero references remain in `src/`, `qt/`, `inkview/`, `packaging/`, `Makefile`, `test/`. *(Minor new leftovers in `.gitattributes` and Qt QRC/properties tracked as `AUD-640` and `AUD-637`.)*

### Regressed (1 of 9 Audit-5 Findings)
- **`AUD-301` → `AUD-603` (HIGH — `tracker.c` restart row adoption):** Fixed for flushed `explorer-3.db` sessions (`63ad250`), **REGRESSED / INCOMPLETE** after buffered `tracker_note_activity()` (`3a0ad40`) introduced rows with `start_time > s->position_ts`. `tracker_observe(fresh)` still bounds `find_latest_session_row()` at `max_ts = s->position_ts` (`src/tracker.c:575, 995`), missing buffered midnight-split and post-break rows after daemon restart or UI switch.

### Still Open / Reopened / Escalated (3 of 9 Audit-5 Findings)
- **`AUD-303` → `AUD-626` (MEDIUM — `to_install/live/` freshness & naming):** Hyphen naming (`BeyondStats-fXY`) is **RESOLVED** everywhere (`Makefile:198, 216`, `to_install/live/`, `to_install/archive/`). Freshness is **REOPENED** as `AUD-626` because uncommitted Run 9 fixes in the working tree are not yet committed or packaged into `to_install/{live,to_syslog}/` (`f198` / `f199-syslog`) or `docs/repomix-output.xml`.
- **`AUD-111` → `AUD-628` (ESCALATED INFO → MEDIUM — tracked prebuilt binaries in `to_install/`):** Grew 8× in 9 days from ~24 MiB to **191.91 MiB** (91.9% of the 208.80 MiB tracked repo across 29 archive entries + `live/` + `to_syslog/`), alongside 26-churn `docs/repomix-output.xml`.
- **`AUD-106` → `AUD-642` (LOW, narrowed — host quality gate gaps):** Cover-parser (`bs_fuzz_cover_parsers`) and lock-screen (`bs_fuzz_lockscreen_render`) mutation fuzzing were added to `test/fuzz/fuzz_smoke.c` and `make check`; `shellcheck` and `qmllint` remain absent on host (`AUD-642`).

### Newly Introduced Since Audit 5 (38 New Findings)
- **4 new HIGHs:** `AUD-601`, `AUD-602`, `AUD-604`, `AUD-605` (post-UI `poll(-1)` tracking blackout, InkView `EVT_REPAINT` background active-flag leak, `CLOCK_MONOTONIC` suspend-frozen lock-screen throttle, `CalendarTab.qml` missing `sourceSize`).
- **21 new MEDIUMs:** `AUD-606`..`AUD-625`, `AUD-627` (metric/query drifts, UI-active & `lockscreen.cfg` concurrency races, awake-CPU heuristic UB/edge case, duplicate 2.33 MB BMP renders, lock-screen signature/cleanup bugs, O(N×M)/N+1 performance regressions, Qt/InkView layout/clipping/rotation/touch/error/parity bugs, zero-streak `"Streak"` tab, unwired `sdk/`, unverified `syslog/` build/duplication, stale docs/screenshots).
- **13 new LOWs:** `AUD-629`..`AUD-641` (`stb_image` 8192×8192 peak RAM cap, `tracker_flush()` error discard, cover-parser hardening, test coverage/`usleep` fragility, `syslog/telemetry.c` C bugs, minor daemon/db/icon hygiene, InkView `FullUpdate` flashes & Qt midnight rollover, minor UI copy/style drifts, dead QRC/bridge leftovers, compile-time `BEYONDSTATS_INSTALL_ROOT` mismatch, `hardfp` vendor `-w`/caching, stale `.gitattributes`/`.gitignore`/`deploy`, `LICENSE` AI attribution & `stb_truetype` user-font caveat).

---

## Health Scorecard

| Area | Audit 5 | Audit 6 | One-Line Justification |
|---|---:|---:|---|
| **Build & Reproducibility** | 8/10 | **6/10** | Pinned softfp/hardfp Docker builds remain solid, but committed `sdk/` (1.80 MiB + 2 broken symlinks) is unwired from every build file (`AUD-624`), `syslog/` has no `Makefile`/hardfp recipe (`AUD-625`), `hardfp` compiles vendor code without `-w` (`AUD-639`), and uncommitted Run 9 fixes lag `to_install/live/` (`AUD-626`). |
| **Security** | 9/10 | **8/10** | Zero secrets, check-only 10 s in-memory HTTPS updater (`<= 1 MiB`), and verified `syslog/` isolation from shipped binaries; minor hardening debt in `stb_image` 8192×8192 RGBA peak RAM (`AUD-629`), `stb_truetype` user-font fallback (`AUD-641`), ZIP64 ratio wrap (`AUD-631`), and `sdk/` proprietary binary redistribution licensing (`AUD-624`). |
| **Correctness** | 7/10 | **5/10** | Four high-impact runtime bugs: post-UI infinite `poll(-1)` sleep (`AUD-601`), InkView `EVT_REPAINT` background active-flag leak (`AUD-602`), buffered `tracker_observe(fresh)` row-adoption regression (`AUD-603`), and suspend-frozen `CLOCK_MONOTONIC` lock-screen throttle (`AUD-604`), plus Streak `yearHours > lifetimeHours` (`AUD-606`). |
| **Architecture & Maintainability** | 7/10 | **5/10** | Three god modules (`inkview/main.c` 3,072 L, `src/stats_model.c` 2,932 L, `src/lockscreen.c` 1,758 L) plus 5,380 lines of whole-file duplication in `syslog/` (`AUD-625`); `"Streak"` tab displays zero streak metrics while computing 6 unused fields (`AUD-622`); mixed compile-time vs runtime install root (`AUD-638`). |
| **Data & Persistence** | 8/10 | **7/10** | TRUNCATE journal, 5 s busy timeout, read-only UI open, coupled legacy migration, and `recovered = 0` / `<= today` guards hold up, but buffered restart row adoption (`AUD-603`), per-row `> 10 s` `Read Today` mismatch (`AUD-607`), unlocked `lockscreen.cfg` RMW (`AUD-612`), and ignored `tracker_flush()` errors (`AUD-630`) introduce subtle loss/drift. |
| **Performance** | 9/10 | **6/10** | Event-driven `inotify` + `pidfd` + `CLOCK_BOOTTIME` deep sleep is lean, but `CalendarTab.qml` omitting `sourceSize` risks OOM on 31 full-res covers (`AUD-605`), `force = 1` double-renders 2.33 MB BMPs (`AUD-611`), `resolve_cover()` runs O(N×M) library scans (`AUD-614`), `CompletedTab.qml` uses unvirtualized `Repeater` (`AUD-615`), and InkView flashes `FullUpdate()` on every tap (`AUD-635`). |
| **DevEx & Operations** | 8/10 | **6/10** | `make check` runs 9 tripwires + 10 ASan/UBSan suites + cover/lockscreen fuzz smoke, but `to_install/` ballooned 8× to 191.91 MiB (`AUD-628`), `syslog/` is excluded from `make check`/`check.sh` (`AUD-625`), docs/screenshots drifted across 5 files (`AUD-627`), `test_daemon.c` lacks a clock seam (`AUD-632`), and `shellcheck`/`qmllint` are absent (`AUD-642`). |

---

## Top 5 Systemic Root Causes

1. **Incomplete process/clock state-machine guards after adding background UI suppression and buffered tracking (`AUD-601`, `AUD-602`, `AUD-603`, `AUD-604`, `AUD-609`, `AUD-610`):** Reactive patches for phantom reading (`UI_ACTIVE_FILE`, `tracker_note_activity()`, awake-CPU heuristic, `lockscreen.c` throttle) broke round-trip invariants (no daemon wakeup on UI exit, `EVT_REPAINT` re-activating in background, `max_ts = s->position_ts` hiding buffered rows, `CLOCK_MONOTONIC` freezing during PocketBook suspend) because `test_daemon.c` lacks a clock-injection seam and round-trip UI-resume tests (`AUD-632`).
2. **Whole-file copy-paste duplication in `syslog/` with zero `Makefile` / `check.sh` coverage (`AUD-625`, `AUD-633`, plus mirrored UI/daemon fixes across `AUD-601`..`AUD-623`):** Maintaining 5,380 duplicated lines across `syslog/{daemon.c,inkview_main.c,stats_bridge.cpp}` outside `make check`, `tools/check.sh`, and `tools/check_hardfp_symbols.sh` doubles fix surface area, leaves `syslog` hardfp unscripted, and invites silent diagnostic-vs-live drift.
3. **Rapid visual/metric redesigns across 121 commits in 9 days without cross-view or cross-resolution contracts (`AUD-606`, `AUD-607`, `AUD-616`, `AUD-617`, `AUD-618`, `AUD-619`, `AUD-622`, `AUD-623`, `AUD-627`):** Successive single-screen edits removed both streak displays from the `"Streak"` tab, added `lifetime_hours` without aligning `year_seconds`/`month_seconds`, patched `> 10 s` per row in only 2 of 8 SQL queries, shrunk InkView text boxes below font em-size, broke InkView Overview touch hit-targets, and left docs/screenshots out of sync.
4. **Main-thread / full-resolution / uncached media & lock-screen work on constrained e-ink hardware (`AUD-605`, `AUD-611`, `AUD-614`, `AUD-615`, `AUD-620`, `AUD-629`):** Omitting `sourceSize` on 31 Calendar covers, conflating throttle-bypass with signature-bypass on 2.33 MB BMP renders, O(N×M) full-library cover scans, N+1 completed queries, and unvirtualized `Repeater` shelves impose unnecessary RAM, CPU, and flash wear on 256–512 MiB PocketBook SoCs.
5. **Ad-hoc artifact & SDK management inside git (`AUD-624`, `AUD-626`, `AUD-628`, `AUD-639`, `AUD-640`, `AUD-641`):** Archiving every unpacked + zipped ARM release in git pushed `to_install/` to 191.91 MiB (91.9% of repo), committing `sdk/` left it unwired with 2 broken symlinks and unreviewed proprietary `.so`/`.a` binaries, and `LICENSE` received non-standard third-party `(c)` attributions.

---

## Findings Summary Table

### By Severity
| Severity | Count | Finding IDs |
|---|---:|---|
| **CRITICAL** | 0 | — |
| **HIGH** | 5 | `AUD-601`..`AUD-605` |
| **MEDIUM** | 23 | `AUD-606`..`AUD-628` |
| **LOW** | 14 | `AUD-629`..`AUD-642` |
| **INFO** | 0 | *(1 verified-clean isolation observation recorded outside defect ledger)* |
| **Total** | **42** | **5 high, 23 medium, 14 low** |

### By Primary Category (A–H)
| Category | Primary Count | Secondary Coverage | Primary Finding IDs |
|---|---:|---:|---|
| **A — Fake / Incomplete Work (Docs & Tests)** | 2 | 0 | `AUD-627`, `AUD-632` |
| **B — Correctness & Runtime Failures** | 18 | 4 | `AUD-601`..`AUD-604`, `AUD-606`..`AUD-610`, `AUD-612`, `AUD-613`, `AUD-618`, `AUD-620`, `AUD-621`, `AUD-630`, `AUD-631`, `AUD-633`, `AUD-634` |
| **C — Security** | 1 | 2 | `AUD-629` *(secondary: `AUD-631`, `AUD-641`)* |
| **D — Architecture & Maintainability** | 2 | 5 | `AUD-637`, `AUD-638` *(secondary: `AUD-622`, `AUD-624`, `AUD-625`, `AUD-631`, `AUD-634`)* |
| **E — Data & Persistence** | 0 | 6 | *(secondary: `AUD-602`, `AUD-603`, `AUD-607`, `AUD-612`, `AUD-630`, `AUD-638`)* |
| **F — Performance** | 5 | 4 | `AUD-605`, `AUD-611`, `AUD-614`, `AUD-615`, `AUD-635` |
| **G — DevEx, Build & Operations** | 8 | 2 | `AUD-624`..`AUD-626`, `AUD-628`, `AUD-639`..`AUD-642` |
| **H — UX / Product Integrity** | 6 | 11 | `AUD-616`, `AUD-617`, `AUD-619`, `AUD-622`, `AUD-623`, `AUD-636` |
| **Total** | **42** | — | All 42 findings accounted for |

---

## Full Findings List (CRITICAL → INFO)

### [ID: AUD-601] Closing BeyondStats UI leaves the daemon stuck in infinite `poll(-1)` sleep while resident `eink-reader` resumes buffered reading
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B, H — Correctness & Core Feature Failure
- **Location:** `src/daemon.c:874-877, 1099-1143`, `syslog/daemon.c:962-966, 1277-1340`, `test/test_daemon.c:640-660`
- **Evidence:**
```c
// src/daemon.c:874-877
const int reader_pid = beyondstats_ui_active()
    ? 0
    : reader_process_pid(&cached_reader_pid);
const int active = (reader_pid > 0);
```
```c
// src/daemon.c:1121-1143
was_active = 0;
...
has_reader_cpu = 0;
has_reader_vcsw = 0;
...
if (wfd < 0) {
    timeout_ms = poll_secs * 1000;
} else if (!was_active || (t.session_broken && !has_reader_proc)) {
    timeout_ms = -1;
}
```
```json
// Live PB619 confirmation in syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl:
{"ts":"2027-01-02T13:19:50+0100","src":"qt","event":"ui_exit","data":{}}
{"ts":"2027-01-02T13:23:32+0100","src":"daemon","event":"wakeup","data":{"reason":"inotify_db","trigger_file":"explorer-3.db","timeout_ms":-1,"waited_boot_sec":235,"was_active":false}}
```
- **What's wrong:** When a user is reading in `eink-reader.app` and switches to BeyondStats UI, `bs_ui_set_active(1)` causes `beyondstats_ui_active()` to force `reader_pid = 0` (`active = 0`). The daemon flushes, clears `was_active = 0`, closes `pidfd`, resets `has_reader_cpu`/`has_reader_vcsw`, and enters `poll(..., -1)` watching only `sig_pipe[0]` and `wfd` (`explorer-3/`). When the user exits BeyondStats UI (`bs_ui_set_active(0)` unlinks `/tmp/beyondstats-ui.active`) and returns to the already-resident `eink-reader.app`, **nothing wakes the daemon**. Because PocketBook's `eink-reader.app` buffers page turns in RAM until book close, `explorer-3.db` is untouched and the daemon sleeps indefinitely. Even on eventual book close, `was_active` was `0`, so either `eink-reader` exits during the 2 s debounce or `0` seconds are credited for the resumed sitting.
- **Impact:** Checking BeyondStats mid-book and returning to `eink-reader` silently blinds the daemon and drops all subsequent reading time (and potentially final page/completion sync) until another book is opened.
- **Root cause / vibe-code pattern:** `27b67e2` suppressed `reader_pid` when `beyondstats_ui_active()` returned 1 without adding a wakeup mechanism (e.g., polling while `ui_active == 1`, monitoring the UI PID via `pidfd`, or signaling the daemon on UI exit). `test/test_daemon.c:654-656` removed `MOCK_READER_PID` immediately after `bs_ui_set_active(0)`, never testing post-UI resume.
- **Related findings:** `AUD-602`, `AUD-603`, `AUD-609`, `AUD-611`, `AUD-632`

---

### [ID: AUD-602] InkView `EVT_REPAINT` re-asserts `bs_ui_set_active(1)` and restarts 2 s polling while hidden/backgrounded; `automatic_update` ignores visibility; Qt6 sets active before `ApplicationActive`
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B, E, F — Correctness, Data Integrity & Lifecycle
- **Location:** `inkview/main.c:2919, 2930-2949, 2422-2436`, `syslog/inkview_main.c:2931, 2963-2984`, `qt/src/stats_bridge.cpp:119, 138-161`, `syslog/stats_bridge.cpp:120, 160-178`
- **Evidence:**
```c
// inkview/main.c:2930-2948 (identical in syslog/inkview_main.c:2963-2984)
if (type == EVT_HIDE || type == EVT_BACKGROUND) {
    app.ui_visible = 0;
    app.data_watch_scheduled = 0;
    bs_ui_set_active(0);
    return 1;
}
if (type == EVT_SHOW || type == EVT_FOREGROUND || type == EVT_REPAINT) {
    app.ui_visible = 1;
    bs_ui_set_active(1);
    draw();
    ...
    if (!app.data_watch_scheduled) {
        app.data_watch_scheduled = 1;
        SetWeakTimer("beyondstats-data-watch", poll_data_changes, 2000);
    }
    return 1;
}
```
```cpp
// qt/src/stats_bridge.cpp:119, 157-158 (identical in syslog/stats_bridge.cpp:120)
bs_ui_set_active(1);
...
if (qGuiApp->applicationState() == Qt::ApplicationActive)
    inversionTimer_->start(2000);
```
- **What's wrong:**
  1. In `inkview/main.c:2936` (and `syslog/inkview_main.c:2971`), `EVT_REPAINT` is grouped with `EVT_SHOW`/`EVT_FOREGROUND`, so any repaint delivered while the app is hidden or backgrounded (e.g., `taskmgr` thumbnail capture, system overlay dismissal, or unlock repaint) unconditionally sets `app.ui_visible = 1`, re-writes `/tmp/beyondstats-ui.active` with InkView's live PID, runs `FullUpdate()`, and re-arms the 2-second `poll_data_changes` timer.
  2. `EVT_HIDE`/`EVT_BACKGROUND` never cancels `automatic_update` via `ClearTimer`, and `check_for_updates()` (`2422`) only checks `app.exiting` — not `app.ui_visible`. Switching back to a book within 750 ms of opening BeyondStats lets `automatic_update()` pop `ShowHourglass()`/`Dialog()` on top of the reader.
  3. In `qt/src/stats_bridge.cpp:119` (and `syslog/stats_bridge.cpp:120`), `bs_ui_set_active(1)` runs unconditionally in the constructor before `engine.load()` even though line `157` guards `inversionTimer_` on `Qt::ApplicationActive`. If the app starts inactive, `applicationStateChanged` never transitions out to clear the marker until process exit.
- **Impact:** Because `src/daemon.c:187-204, 874` suppresses all `eink-reader` tracking whenever `/tmp/beyondstats-ui.active` holds a live PID, a background `EVT_REPAINT` silently drops all subsequent reading sessions and keeps 2-second timers draining battery until InkView is explicitly exited.
- **Root cause / vibe-code pattern:** `27b67e2` dropped `bs_ui_set_active(1)` into existing `EVT_SHOW || EVT_FOREGROUND || EVT_REPAINT` and constructor blocks without separating foreground activation from repaint events.
- **Related findings:** `AUD-601`, `AUD-609`, `AUD-635`

---

### [ID: AUD-603] `tracker_observe(fresh)` caps `find_latest_session_row()` at `max_ts = s->position_ts`, missing buffered midnight-split and post-break rows after daemon restart or UI switch
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B, E — Correctness & Data Integrity *(Audit-5 `AUD-301` REGRESSED / INCOMPLETE)*
- **Location:** `src/tracker.c:560-592, 995-1024`
- **Evidence:**
```c
// src/tracker.c:569-579
"SELECT start_time, end_time, active_seconds"
" FROM sessions"
" WHERE book_id=?1 AND start_time>=?2"
"   AND start_time<=?3"
" ORDER BY start_time DESC LIMIT 1"

// src/tracker.c:995-1009
int lat_rc = find_latest_session_row(t, s->bookid, s->opentime,
                                     s->position_ts, &lat_start,
                                     &lat_end, &lat_active);
if (lat_rc == 1) {
    if (s->position_ts <= lat_end + PRESENCE_GAP_SECONDS) {
        start_row = lat_start;
        row_base = lat_active;
        adopted_end = lat_end;
        adopted_existing = 1;
    } else {
        start_row = s->position_ts;
    }
}
```
- **What's wrong:** During buffered `eink-reader` reading (`tracker_note_activity()`), `explorer-3.db` is not flushed until book close, so `s->opentime` and `s->position_ts` stay frozen at the open timestamp (e.g., `23:50` = `85800`), while `beyondstats.db` receives newer rows created at local midnight (`00:00` = `86400`) or post-break `wall_now > s->position_ts`. When `tracker_clear_active()` runs (on every BeyondStats UI launch or daemon restart), the next `tracker_observe(fresh)` queries `start_time <= s->position_ts (85800)`:
  1. It skips the Day-2 row (`start_time = 86400`) and any post-break buffered rows (`start_time > s->position_ts`).
  2. It finds Day-1 (`85800..86399`), evaluates `85800 <= 86399 + 300` as true, and re-adopts Day-1.
  3. On the next buffered tick within 5 minutes of midnight (`00:03`), `wall_now - prev_end <= 300` does not break the session; `write_current()` sees `row_start (85800) < end_midnight (86400)` and re-splits Day-1 across midnight, either clamping at `day1_span` (permanently dropping ~77% of new Day-2 reading) or shifting Day-2 reading back into Yesterday.
  4. The fallback `adopt_row(pos_midnight)` at `1012` never fires because `lat_rc == 1` and `s->position_ts == s->opentime`.
- **Impact:** Opening BeyondStats UI or restarting the daemon during a buffered late-night or post-break sitting silently loses or misattributes reading time across calendar days and fragments sessions.
- **Root cause / vibe-code pattern:** `AUD-301` (`63ad250`) bound `max_ts = s->position_ts` assuming `explorer-3.db`'s `position_ts` always advances with persisted rows; buffered `tracker_note_activity()` (`3a0ad40`) broke that assumption without widening `max_ts` (e.g., `max(s->position_ts, time(NULL))`).
- **Related findings:** `AUD-601`, `AUD-630`, `AUD-632`

---

### [ID: AUD-604] Lock-screen 15-minute throttle uses `CLOCK_MONOTONIC` (which freezes during PocketBook CPU suspend), suppressing periodic updates for hours or days
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B, F — Correctness & Hardware Clock Handling
- **Location:** `src/lockscreen.c:88-94, 1561-1564`, `tools/check.sh:29`
- **Evidence:**
```c
// src/lockscreen.c:88-94
static int64_t mono_seconds(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0)
        return (int64_t)ts.tv_sec;
    return (int64_t)time(NULL);
}

// src/lockscreen.c:1561-1564
int64_t now_mono = mono_seconds();
if (!force && has_last_sig && last_sync_mono > 0
    && (now_mono - last_sync_mono) < LOCKSCREEN_MIN_THROTTLE_SEC)
    return 0;
```
- **What's wrong:** As documented in `src/daemon.c:41-47`, PocketBook hardware suspends the CPU between page turns (~95% suspended while reading, 99.96% overnight), halting `CLOCK_MONOTONIC`. `LOCKSCREEN_MIN_THROTTLE_SEC` is `900` (intended as 15 real minutes), but 15 real minutes of reading accrues only ~30–75 awake seconds — so 900 seconds of `CLOCK_MONOTONIC` takes **3–5+ hours of active reading** (and overnight sleep advances it by ~0 s). Every `force = 0` `bs_lockscreen_sync()` call from `daemon.c:977, 999, 1050, 1091` is suppressed for hours.
- **Impact:** Readers leaving a book open across sittings or overnight see stale lock-screen progress, `Read today`, `Time read`, and `Time left` from hours (or yesterday) ago until explicitly closing or switching books.
- **Root cause / vibe-code pattern:** Copied `CLOCK_MONOTONIC` helper into `src/lockscreen.c` instead of using `CLOCK_BOOTTIME` (the exact bug previously fixed in `src/daemon.c`, while `tools/check.sh:29` only greps `src/daemon.c`).
- **Related findings:** `AUD-611`, `AUD-613`, `AUD-625`

---

### [ID: AUD-605] `CalendarTab.qml` omits `sourceSize` on cover `Image`s, causing full-resolution decode of up to 31 covers simultaneously and full-res CPU inversion in dark mode
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** F — Performance & Memory
- **Location:** `qt/qml/CalendarTab.qml:241-254`, `qt/src/main.cpp:51-62`
- **Evidence:**
```qml
// qt/qml/CalendarTab.qml:241-254 (missing sourceSize!)
Image {
    id: coverImg
    readonly property string coverUrl:
        cell.topBook ? (cell.topBook.coverUrl || "") : ""
    anchors.fill: parent
    source: coverUrl !== ""
            ? (stats.inverted
               ? "image://inverted-cover/" + encodeURIComponent(coverUrl)
               : coverUrl)
            : ""
    visible: coverUrl !== "" && status === Image.Ready
    fillMode: Image.PreserveAspectFit
    horizontalAlignment: Image.AlignRight
}
```
- **What's wrong:** Every other cover `Image` in Qt6 (`OverviewTab.qml:176`, `CompletedTab.qml:139`, `main.qml:581, 637`) sets `sourceSize: Qt.size(Math.ceil(width), Math.ceil(height))` so Qt decodes covers at thumbnail size and `InvertedCoverProvider::requestImage()` (`qt/src/main.cpp:51-60`) downscales before calling `image.invertPixels()`. `CalendarTab.qml` omits `sourceSize` entirely.
- **Impact:** On a month with up to 31 distinct books, Qt6 decodes every cover at native EPUB/CBZ resolution (often 1000×1500+ px = 6–10 MB RGBA each → 100–250 MB uncompressed RAM on 512 MB PocketBook devices), software-downscales them on paint, and in dark mode runs `invertPixels()` over every full-resolution pixel — risking severe Calendar lag or OOM kills.
- **Root cause / vibe-code pattern:** `sourceSize` was added to other QML cover components across earlier passes while `CalendarTab.qml` was missed.
- **Related findings:** `AUD-615`

---

### [ID: AUD-606] Streak `year_seconds` and `month_seconds` include estimated `prior_seconds` while `lifetime_hours` excludes them, displaying monthly/yearly hours greater than lifetime hours
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, H — Correctness & Product Integrity
- **Location:** `src/stats_model.c:2638-2652`, `qt/qml/StreakTab.qml:343-359`, `inkview/main.c:1276-1285`, `test/test_stats_model.c:442-444`
- **Evidence:**
```c
// src/stats_model.c:2638-2651
overall_stats overall;
stats_overall(context->stats, &overall);
out->lifetime_hours = overall.total_hours;
int64_t month_seconds =
    (year == now_year) ? out->month_seconds : 0;
int alloc_rc = add_finished_book_hour_allocation(
    context, &finished, &overall, year, now_year,
    (year == now_year) ? now_month : 0,
    &out->year_seconds, &month_seconds, error);
```
```c
// test/test_stats_model.c:442-444
assert(year.year_seconds == 6600);                                   /* 1.83 h */
assert(year.books_finished == 2);
assert(year.lifetime_hours > 0.199 && year.lifetime_hours < 0.201);  /* 0.20 h! */
```
- **What's wrong:** `bs_load_year()` sets `out->lifetime_hours = overall.total_hours` (purely measured `sessions` seconds), then adds `add_finished_book_hour_allocation()` (extrapolated `prior_seconds` for pre-tracking pages of completed books) to `out->year_seconds` and `out->month_seconds`. Both Qt and InkView Streak tabs display all three in the same 6-KPI grid. Whenever any finished book has `prior_seconds > 0`, `yearHours` (and `monthHours`) can mathematically exceed `lifetimeHours` (9× larger in `test_stats_model.c:442-444`).
- **Impact:** Contradictory numbers on the Streak screen (e.g., `Hours read this year: 18.4`, `Lifetime reading hours: 6.2`), eroding user trust in reading statistics.
- **Root cause / vibe-code pattern:** `8a6a8ec` added `lifetime_hours = overall.total_hours` directly to `bs_year` without aligning it with `year_seconds`/`month_seconds`.
- **Related findings:** `AUD-607`, `AUD-608`

---

### [ID: AUD-607] Per-row `active_seconds > 10` filter on `Read Today` creates cross-view contradictions and drops short/split segments of real sessions
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, E — Correctness & Query Consistency
- **Location:** `src/stats_db.c:100-103, 132-135, 277-279, 324-326`, `src/stats_model.c:2517-2520, 2606-2633, 2701-2718, 2834-2844`
- **Evidence:**
```c
// src/stats_db.c:132-135 (and same per-row > 10 filter at 324-326)
o->today_secs = (int)q_double(db,
    "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
    " WHERE recovered = 0 AND active_seconds > 10"
    " AND date(end_time,'unixepoch','localtime') = date('now','localtime')");
```
- **What's wrong:** `stats_overall().today_secs` and `stats_book_activity().today_seconds` filter **raw individual rows** by `active_seconds > 10`, whereas `total_hours`/`stats_book_progress().secs`/`year_seconds`/`month_seconds` include all `> 0` rows, and `streak_days`, `bs_load_year()`, `bs_load_month()`, and `bs_load_daily_series()` group by day `HAVING SUM(active_seconds) >= 60` (summing all rows including `<= 10 s`). A post-midnight tail of `8 s` or brief split rows (`<= 10 s` each summing to `>= 60 s`) can appear on Calendar, Streak, and the 7-day chart while Overview `Read Today` and Lock Screen `Read today` show `0m`.
- **Impact:** Subtle day-total discrepancies between Overview/Lock Screen vs Calendar/Streak/Daily Chart whenever short or midnight-split rows exist today.
- **Root cause / vibe-code pattern:** `27b67e2` patched `active_seconds > 10` inline into only two SQL queries instead of enforcing a shared logical-session or daily-sum threshold contract.
- **Related findings:** `AUD-606`, `AUD-613`, `AUD-636`

---

### [ID: AUD-608] Uncommitted `< 3` tracked-page pace fallback omits completed books, and `left_seconds` lacks `isfinite()` / `INT64_MAX` guards
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B — Correctness & Numerical Safety
- **Location:** `src/stats_model.c:2170-2179, 2431-2439`
- **Evidence:**
```c
// src/stats_model.c:2170-2179 (uncommitted working-tree diff)
double estimate_ppm = pages_per_minute;
if (!completed && tracked_pages < 3 && fallback_pages_per_min > 0.0)
    estimate_ppm = fallback_pages_per_min;
out->prior_seconds = estimate_prior_seconds(completed, cpage, npage,
                                            tracked_pages,
                                            estimate_ppm);
if (estimate_ppm > 0 && npage > cpage && !completed)
    out->left_seconds =
        (int64_t)((npage - cpage) / estimate_ppm * 60.0);
```
- **What's wrong:**
  1. `left_seconds` casts `(double)` directly to `int64_t` without the `isfinite(seconds)` and `seconds >= (double)INT64_MAX` saturation guards that `estimate_prior_seconds()` (`2124-2128`) performs; on a tiny `estimate_ppm` when `fallback_pages_per_min == 0`, `(int64_t)` conversion invokes undefined behavior.
  2. Restricting `tracked_pages < 3` to `!completed` leaves completed books with only 1–2 slow tracked pages in `enrich_book()` (`2171`) and `add_finished_book_hour_allocation()` (`2433-2438`) extrapolating hundreds of hours into `prior_seconds`, Completed hours, and Streak `year_seconds`/`month_seconds`.
- **Impact:** Wildly inflated `prior_seconds` on completed books with 1–2 slow tracked pages; theoretical float-to-int UB on `left_seconds`.
- **Root cause / vibe-code pattern:** Narrowly patched the Run 9 in-progress `left_seconds` symptom without harmonizing `completed == 1` or reusing `estimate_prior_seconds()`'s clamping logic.
- **Related findings:** `AUD-606`

---

### [ID: AUD-609] `bs_ui_set_active(1)` vs `beyondstats_ui_active()` has a truncation-unlink race and unverified PID-reuse hazard
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B — Concurrency & Process Validation
- **Location:** `src/daemon.c:169-204`, `syslog/daemon.c:170-205`
- **Evidence:**
```c
// src/daemon.c:175-184, 189-203
int fd = open(UI_ACTIVE_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);
...
FILE *f = fopen(UI_ACTIVE_FILE, "r");
...
int ok = (fscanf(f, "%ld", &pid) == 1);
fclose(f);
if (!ok || pid <= 0 || pid > 2147483647L) {
    unlink(UI_ACTIVE_FILE);
    return 0;
}
if (kill((pid_t)pid, 0) == 0 || errno == EPERM)
    return 1;
```
- **What's wrong:**
  1. `bs_ui_set_active(1)` truncates `UI_ACTIVE_FILE` in place (`O_TRUNC`) before `write()`. If `beyondstats_ui_active()` reads the file in that window, `fscanf()` hits EOF (`ok == 0`) and immediately unlinks `UI_ACTIVE_FILE`, silently disabling the foreground guard for the entire UI session. Atomic temp-file + `rename()` closes this race.
  2. Unlike `daemon_pid_matches()` (`src/daemon.c:124-155`), `beyondstats_ui_active()` trusts `kill(pid, 0)` without verifying `/proc/<pid>/cmdline`. If the UI is OOM/`SIGKILL`'d and its PID is reused by any long-lived firmware process, `beyondstats_ui_active()` permanently returns `1` and disables all reading tracking until reboot.
- **Impact:** Either phantom reading during UI use (truncation race) or permanent tracking blackout after unclean UI crash + PID reuse.
- **Root cause / vibe-code pattern:** Non-atomic `/tmp` flag file added in `27b67e2` without reusing the atomic write+rename and `/proc/<pid>/cmdline` validation already used in `daemon.c`.
- **Related findings:** `AUD-601`, `AUD-602`

---

### [ID: AUD-610] Uncommitted `susp_dt > 3 && awake_dt <= 12` CPU-activity bypass can falsely credit locked standby time on short firmware wakeups and has signed overflow UB
- **Severity:** MEDIUM
- **Confidence:** LIKELY *(code path & signed overflow UB CONFIRMED; hardware false-credit frequency depends on firmware wakeup profile)*
- **Category:** B — Correctness & Untested Edge Case
- **Location:** `src/daemon.c:910-928, 1069-1078`, `syslog/daemon.c:1001-1015, 1252-1261`
- **Evidence:**
```c
// src/daemon.c:910-928 (uncommitted working-tree diff)
const int64_t awake_dt =
    (awake_now > last_cpu_awake) ? (awake_now - last_cpu_awake) : 1;
const int64_t boot_dt =
    (mono_now > last_cpu_boot) ? (mono_now - last_cpu_boot) : awake_dt;
const int64_t susp_dt =
    (boot_dt > awake_dt) ? (boot_dt - awake_dt) : 0;
if ((int64_t)cpu_delta * 3 >= awake_dt
    || (susp_dt > 3 && awake_dt <= 12)) {
    cpu_active = 1;
}
```
- **What's wrong:**
  1. When `!t.session_broken` (locked `< 300 s`), any background RTC/Wi-Fi/battery wakeup that thaws the CPU (`susp_dt > 3`, `awake_dt <= 12`) and lets `eink-reader` tick 1 jiffy sets `cpu_active = 1`, crediting up to 299 s of locked suspend time and resetting `last_activity_mono`.
  2. When `t.session_broken` is true, `wake_housekeeping` (`1069-1072`) only suppresses `1`-jiffy blips with `gap <= 2`; a locked overnight wakeup staying awake 3–12 s with 1 jiffy satisfies `susp_dt > 3 && awake_dt <= 12` and `wake_housekeeping == 0`, resuming a phantom session.
  3. `(int64_t)cpu_delta * 3` casts `uint64_t` to signed `int64_t` before multiplying (signed overflow UB if `cpu_delta > INT64_MAX / 3`; rewriting as `cpu_delta >= (uint64_t)(awake_dt + 2) / 3` is overflow-free).
  4. `test/test_daemon.c` has no clock-injection seam for `CLOCK_BOOTTIME != CLOCK_MONOTONIC`, leaving both `susp_dt > 3` and `wake_housekeeping` untested.
- **Impact:** Short firmware wakeups during locked standby can inflate reading time or start phantom sessions; arithmetic is not UB-safe on extreme values.
- **Root cause / vibe-code pattern:** Heuristic added reactively from Run 9's awake-idle trace without modeling non-reading suspend/thaw wakeups or adding a clock seam to unit tests.
- **Related findings:** `AUD-632`

---

### [ID: AUD-611] `bs_lockscreen_sync(..., force=1, ...)` bypasses signature deduplication, causing duplicate 2.33 MB BMP renders on UI launch / book close
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** F — Performance & Flash Wear
- **Location:** `src/daemon.c:1119-1120`, `syslog/daemon.c:1296-1297`, `src/lockscreen.c:1625-1635`
- **Evidence:**
```c
// src/daemon.c:1119-1120 (runs on book close AND BeyondStats UI launch)
(void)bs_lockscreen_sync(stats_db_path(), t.explorer_path, 1, 1, NULL);

// src/lockscreen.c:1625-1628
const int sig_matches_mem = (has_last_sig && sig == last_card_sig);
const int sig_matches_cfg = (cfg.has_sig && sig == cfg.last_sig);
if (!force && (sig_matches_mem || sig_matches_cfg)
    && access(port_path, F_OK) == 0) {
```
```json
// Live PB619 confirmation in syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl:
{"ts":"2027-01-02T13:19:30+0100","src":"qt","event":"lockscreen_updated","data":{"trigger":"ui_launch","render_ms":582,"portrait_bytes":2330678}}
{"ts":"2027-01-02T13:19:32+0100","src":"daemon","event":"lockscreen_updated","data":{"trigger":"book_close","render_ms":1365,"portrait_bytes":2330678}}
```
- **What's wrong:** `force = 1` conflates two distinct policies: (a) bypassing the 15-minute time throttle (`1562`), and (b) bypassing content signature deduplication (`1626`). When BeyondStats UI opens while a book is open, Qt renders and writes the 2.33 MB BMP; 1–2 seconds later, the daemon sees `beyondstats_ui_active() == 1`, runs the `book_close` path with `force = 1`, and immediately re-renders and rewrites the identical 2.33 MB BMP plus a second `iv2sh` notification.
- **Impact:** ~2 s unnecessary CPU spike and ~4.66 MB flash wear per UI launch from a book (or any unchanged book close).
- **Root cause / vibe-code pattern:** Single boolean `force` parameter overloaded for both throttle bypass and forced content redraw.
- **Related findings:** `AUD-601`, `AUD-604`, `AUD-613`, `AUD-620`

---

### [ID: AUD-612] Unlocked concurrent read-modify-write of `lockscreen.cfg` with a shared non-PID `.tmp` path
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, E — Concurrency & Persistence
- **Location:** `src/lockscreen.c:188-254, 1567-1574, 1664-1674`
- **Evidence:**
```c
// src/lockscreen.c:193, 228-254
int n = snprintf(tmp, sizeof(tmp), "%s.tmp", LOCKSCREEN_CFG_PATH);
...
int bs_lockscreen_set_enabled(int enabled)
{
    lockscreen_cfg cfg;
    read_cfg(&cfg);
    cfg.enabled = enabled ? 1 : 0;
    ...
    return write_cfg(&cfg); /* NO acquire_lockscreen_lock()! */
}

void bs_lockscreen_save_screen_size(int width, int height)
{
    ...
    read_cfg(&cfg);
    ...
    (void)write_cfg(&cfg); /* NO acquire_lockscreen_lock()! */
}
```
- **What's wrong:** `bs_lockscreen_sync()` (`1567`) and `bs_lockscreen_unload()` (`1690`) serialize access via `acquire_lockscreen_lock()`, but `bs_lockscreen_set_enabled()` and `bs_lockscreen_save_screen_size()` read-modify-write `lockscreen.cfg` without acquiring the lock. Furthermore, `write_cfg()` writes to a single shared `lockscreen.cfg.tmp` path (no PID suffix). Concurrent UI startup/toggle and daemon sync can truncate `lockscreen.cfg.tmp`, fail `rename()` with `ENOENT`, or overwrite fresh `enabled`/`screen_w`/`screen_h` values with stale config state.
- **Impact:** Config write failures, lost user toggle state, or corrupted `lockscreen.cfg` during concurrent UI launch and daemon sync.
- **Root cause / vibe-code pattern:** `acquire_lockscreen_lock()` was added in `67bbeca` to only two of four `write_cfg()` call paths while keeping the non-PID `.tmp` filename.
- **Related findings:** `AUD-611`, `AUD-632`

---

### [ID: AUD-613] `lockscreen.c` signature hash disagrees with `format_duration_hm()` for `1..59 s`, leaves stale BMP when last book is finished, and lacks `INT64_MAX` saturation
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, H — Correctness & UX Integrity
- **Location:** `src/lockscreen.c:1099-1119, 1528-1536, 1600-1608`
- **Evidence:**
```c
// src/lockscreen.c:1101-1109 (display formatting: 0->"0m", 1..59->"< 1m", 60..89->"1m")
if (secs <= 0) { snprintf(out, out_sz, "0m"); return; }
if (secs < 60) { snprintf(out, out_sz, "< 1m"); return; }
int64_t total_min = (secs + 30) / 60;

// src/lockscreen.c:1528-1530 (signature hashing omits < 60 bucket)
int64_t today_min = card->today_seconds > 0 ? (card->today_seconds + 30) / 60 : 0;
int64_t read_min = card->total_seconds > 0 ? (card->total_seconds + 30) / 60 : 0;
int64_t left_min = card->left_seconds > 0 ? (card->left_seconds + 30) / 60 : -1;

// src/lockscreen.c:1600-1608
if (list.count == 0) {
    bs_reading_list_free(&list);
    release_lockscreen_lock(lock_fd);
    return 0;
}
...
int64_t total_secs = (top->book_seconds > 0 ? top->book_seconds : 0)
                   + (top->prior_seconds > 0 ? top->prior_seconds : 0);
```
- **What's wrong:**
  1. `compute_card_signature()` maps both `0` and `1..29` to `0`, and both `30..59` and `60..89` to `1`, so `"0m" → "< 1m"` (`0 → 20 s`) and `"< 1m" → "1m"` (`45 → 75 s`) produce identical signatures and skip BMP redraws.
  2. When the user finishes their last active book (`list.count == 0`), `bs_lockscreen_sync()` returns `0` without clearing/restoring the managed BMP, leaving the completed book frozen on the lock screen indefinitely.
  3. `top->book_seconds + top->prior_seconds` lacks overflow saturation even though `estimate_prior_seconds()` (`src/stats_model.c:2127`) can return `INT64_MAX`.
- **Impact:** Stale `"0m"`/`"< 1m"` durations on lock screen; completed book stuck on lock screen when no other book is open; theoretical signed overflow UB.
- **Root cause / vibe-code pattern:** Signature quantization duplicated `format_duration_hm()` without its `< 60 s` branch; `list.count == 0` early-return omitted managed-BMP cleanup.
- **Related findings:** `AUD-604`, `AUD-607`, `AUD-611`, `AUD-632`

---

### [ID: AUD-614] `resolve_cover()` runs O(N × M) full-library scans on coverless books; `bs_load_completed_books()` has N+1 queries; `bs_lockscreen_sync()` enriches all reading books just to take `books[0]`
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** F — Performance & I/O Efficiency
- **Location:** `src/stats_model.c:1663-1726, 1967-1972, 2241, 2276-2292, 2747`, `src/lockscreen.c:1591-1606`
- **Evidence:**
```c
// src/stats_model.c:1667-1677 (inside resolve_cover(), called inside loops)
const char *nsql =
    "SELECT b.id, IFNULL(b.title,''),"
    " IFNULL(fo.name,'')||'/'||f.filename,"
    " lower(hex(f.fast_hash)),"
    " f.storageid||lower(hex(f.fast_hash))"
    " FROM books_impl b JOIN files f ON f.book_id=b.id"
    " LEFT JOIN folders fo ON fo.id=f.folder_id"
    " ORDER BY f.modification_time DESC,f.storageid ASC";
```
```c
// src/lockscreen.c:1591-1606
int load_rc = bs_load_reading_books(ctx, &list, &err);
...
const bs_current_book *top = &list.books[0];
```
- **What's wrong:**
  1. For every coverless book (PDFs, TXTs, deleted books), `resolve_cover()` runs a full-table JOIN + ORDER BY scan of `explorer-3.db` and calls `normalize_title()` on every row. Called inside loops in `finished_books()`, `bs_load_reading_books()`, and `bs_load_month()`, a 1,000-book library with 50 coverless completed books scans 50,000 rows per Completed-tab open.
  2. `bs_load_completed_books()` (`2276-2292`) calls `enrich_finished_book()` per book, issuing 4 separate SQLite queries (`stats_book_progress`, `stats_book_activity` ×2, `stats_book_span_dates`) per completed book (800 queries for 200 finished books).
  3. Every daemon/UI `bs_lockscreen_sync()` calls `bs_load_reading_books()`, enriching and resolving covers for *every* unfinished book in `explorer-3.db` only to use `list.books[0]` and discard the rest.
- **Impact:** Sluggish Completed/Calendar tab loads and unnecessarily long daemon CPU wakeups during lock-screen sync on large PocketBook libraries.
- **Root cause / vibe-code pattern:** Adding an unindexed linear-scan fallback inside a per-item helper and reusing full-list loaders instead of pre-indexing or `LIMIT 1`.
- **Related findings:** `AUD-611`, `AUD-615`

---

### [ID: AUD-615] `CompletedTab.qml` uses 6 columns on portrait screens, eagerly instantiates all covers with `Repeater` instead of `GridView`, and InkView `LoadPNG8` caches full-res PNG duplicates
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** F, H — Performance & Layout Parity
- **Location:** `qt/qml/CompletedTab.qml:12-13, 96-178`, `inkview/main.c:422-438, 1598-1601`, `syslog/inkview_main.c:422-438, 1598-1601`
- **Evidence:**
```qml
// qt/qml/CompletedTab.qml:12-13, 116-122
readonly property int columns: width >= Global.dp(600) ? 6
                                  : width >= Global.dp(430) ? 4 : 3
...
Repeater {
    model: tab.books
    Item { ... Image { ... } }
}
```
```c
// inkview/main.c:423-437 (identical in syslog/inkview_main.c)
if (cover_cache[i].bitmap && cover_cache[i].width == width
    && cover_cache[i].height == height && strcmp(cover_cache[i].path, path) == 0)
...
else if (dot && !strcasecmp(dot, ".png"))
    bitmap = LoadPNG8 ? LoadPNG8(path) : LoadPNGStretch(...);
```
- **What's wrong:**
  1. `CompletedTab.qml:12` switches to 6 columns at `Global.dp(600)`, which is *below* portrait width on standard PocketBook screens (`~632 dp`; compare `StreakTab.qml:333` using `Global.dp(650)`). Portrait users get 6 cramped columns (`~82 dp` wide) instead of InkView's 4 (`inkview/main.c:1598-1601`).
  2. `CompletedTab.qml:96-178` uses `Flickable + Grid + Repeater` instead of virtualized `GridView`, eagerly decoding all 200+ completed covers simultaneously.
  3. In `inkview/main.c:422-438`, `LoadPNG8(path)` decodes PNGs at full native resolution regardless of `(width, height)`, yet caches them keyed by `(path, width, height)`, storing up to 3 duplicate full-resolution copies across Overview, Calendar, and Completed slots.
- **Impact:** Cramped 6-column portrait shelf in Qt6, RAM/CPU spike on large Completed libraries, and wasted InkView cover-cache slots.
- **Root cause / vibe-code pattern:** Inconsistent breakpoint (`dp(600)` vs `dp(650)`), quick `Repeater` layout, and `LoadPNG8` swapped into a size-keyed JPEG cache.
- **Related findings:** `AUD-605`, `AUD-614`, `AUD-636`

---

### [ID: AUD-616] InkView `draw_overview()` places `app.small` (`dp(16)`) and `app.tiny` (`dp(14)`) text inside undersized `dp(14)`–`dp(16)` boxes, clipping or dropping bento/rhythm text
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** H, B — UX & Rendering Correctness
- **Location:** `inkview/main.c:821, 848-850, 903, 920-922, 929-931, 946, 955-969, 984-986, 2895-2896`, `syslog/inkview_main.c` (mirrored lines +~12)
- **Evidence:**
```c
// inkview/main.c:2895-2896
app.tiny = OpenFont(family, dp(14), 1);
app.small = OpenFont(family, dp(16), 1);

// inkview/main.c:946-969
int lbl_h = dp(14);
...
set_font(app.small, BLACK);
text(row_x, ry, imax(dp(20), row_w - pct_w - dp(4)), lbl_h,
     r_labels[r], ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
int by = ry + lbl_h + gap_lb;
fill_round_rect(row_x, by, row_w, bar_h, bar_h / 2, 0xc8c8c8);
```
- **What's wrong:** `app.small` is opened at `dp(16)` (FreeType line height ~19–22 dp) and `app.tiny` at `dp(14)` (~17–18 dp). Every other caller in `inkview/main.c` gives `app.small` `dp(24)`–`dp(28)` and `app.tiny` `dp(18)`–`dp(22)`. In the new Overview bottom cards, `app.small` is placed inside `lbl_h = dp(14)` (strictly smaller than em-size, with the bar only `dp(2)` below) at `946` and `dp(16)` at `849, 930`; `app.tiny` is placed inside `dp(14)`–`dp(16)` at `821, 903, 921, 985`.
- **Impact:** On `600×800` (`dp(14) = 13 px` for a `15 px` font) and other PocketBook screens, InkView `DrawTextRect` clips descenders (`g`, `p`, `y`), overlaps rhythm progress bars, or drops lines when box height < font height.
- **Root cause / vibe-code pattern:** Bento/rhythm cards were compacted to fit one portrait screen in `8a6a8ec` by shrinking rect heights without checking `OpenFont` sizes defined at the bottom of `inkview/main.c`.
- **Related findings:** `AUD-617`

---

### [ID: AUD-617] Overview bottom cards overflow under the status panel in InkView landscape/compact screens, and inner sub-cards overflow in Qt6 on compact viewports or accessibility font scaling
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** H, B — Layout & Cross-Resolution Integrity
- **Location:** `inkview/main.c:830-846, 912-927, 941-952, 2364-2366`, `syslog/inkview_main.c`, `qt/qml/OverviewTab.qml:374-452, 504-512, 647-757`
- **Evidence:**
```c
// inkview/main.c:830-831
int b_card_y = second_separator + dp(24);
int b_card_h = imax(dp(194), app.content_height - b_card_y - dp(8));
```
```qml
// qt/qml/OverviewTab.qml:399-400, 652
readonly property real topH: Math.max(
    Global.dp(116), height - pad * 2 - Global.dp(6) - botH)
...
height: Math.max(Global.dp(134), parent.height - y - rhythmCard.pad)
```
- **What's wrong:**
  1. **InkView:** In landscape (`800×600`, `1024×758`, `1448×1072`, `1680×1264`), `app.content_height ≈ 590 dp`. With an active book (`left_seconds > 0`, `multi > 1`), `b_card_y` reaches `dp(428..470)` and `b_card_h` clamps to `dp(194)`, pushing card bottoms to `dp(622..664) > 590 dp`. Without scrolling or `SetClip`, `DrawPanel()` (`2365`) slices off the bottom `32..74 dp` (`Lifetime reading` mini-card, `Night` bar, and `Peak:` footer).
  2. **Qt6:** `libraryProgressCard` floors `topH` at `dp(116)` (`libBodyArea ≈ dp(79)`) while `donutSz (dp(54)) + dp(5) + 2-line BodyXS (~dp(30)) ≈ dp(89)` with no `clip: true`, spilling `"of your books finished"` past the inner card border. `rhythmSubCard` floors at `dp(134)` (`rhythmBarsArea ≈ dp(80)`, or `~dp(62)` at 1.4× accessibility `FontStyles.fontScale`), while 4 rows require `dp(100..124)`, colliding vertically with `rhythmFooter`.
- **Impact:** Cut-off bottom cards in InkView landscape and overlapping/spilled text inside Overview bento cards in Qt6 on landscape screens or accessibility large fonts.
- **Root cause / vibe-code pattern:** Layout floors (`194`, `116`, `134`) tuned for a single portrait resolution at default font scale instead of deriving minimum heights from text metrics or supporting InkView scroll/clip.
- **Related findings:** `AUD-616`, `AUD-618`, `AUD-623`

---

### [ID: AUD-618] Neither InkView nor Qt6 handles screen rotation (`EVT_ORIENTATION` / dynamic window resize)
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, H — Correctness & UX
- **Location:** `inkview/main.c:2873-2900`, `syslog/inkview_main.c`, `qt/src/main.cpp:73, 94-96`, `qt/qml/main.qml:10-11`
- **Evidence:**
```c
// inkview/main.c:2882-2885 (only in EVT_INIT; EVT_ORIENTATION never handled)
app.width = ScreenWidth();
app.height = ScreenHeight();
app.content_height = app.height - PanelHeight();
```
```qml
// qt/qml/main.qml:10-11 (static startup C++ context properties)
width: screenW
height: screenH - panelH
```
- **What's wrong:** Both frontends read screen width, height, and panel height once at startup. InkView ignores `EVT_ORIENTATION` without updating dimensions, reloading fonts, or invalidating `cover_cache`; Qt6 binds root `Window` dimensions to static startup integers instead of dynamic screen geometry.
- **Impact:** Rotating a PocketBook (via G-sensor or rotation menu) while BeyondStats is open renders portrait coordinates onto a landscape framebuffer (or vice versa), clipping the UI and shifting all touch hit-targets.
- **Root cause / vibe-code pattern:** Startup-only screen metric initialization duplicated across both frontends with no orientation-change handler.
- **Related findings:** `AUD-617`

---

### [ID: AUD-619] InkView Overview touch hit-target (`dp(165)`) drifted from drawn cover height (`dp(132)`); page dots untappable in InkView and tiny (`8×8 dp`) in Qt6; Qt6 lacks hardware-key navigation
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** H, B — Touch Hit-Targets & Navigation Parity
- **Location:** `inkview/main.c:679, 749-764, 2856-2870`, `syslog/inkview_main.c:2871`, `qt/qml/OverviewTab.qml:254-268`, `qt/qml/main.qml:158-167`
- **Evidence:**
```c
// inkview/main.c:679 vs 2858-2860 (same drift in syslog/inkview_main.c:2871)
int cover_h = dp(132);
...
int top = overview_book_top();
int cover_h = dp(165);
if (y >= top && y < top + cover_h) {
```
```qml
// qt/qml/OverviewTab.qml:255-267
width: Global.dp(8)
height: width
...
MouseArea { anchors.fill: parent; onClicked: tab.bookIdx = index }
```
- **What's wrong:**
  1. `8a6a8ec` shrank InkView Overview `cover_h` from `dp(165)` to `dp(132)`, but `pointer_up()` kept `dp(165)`. When `left_seconds == 0`, the touch zone bleeds past the first separator (`top + dp(164)`); when `left_seconds > 0`, page dots sit outside it with no tap handler at all.
  2. In `OverviewTab.qml:255-267`, each page dot's `MouseArea` is only `8×8 dp` (~1.3 mm on 300 PPI screens), nearly untappable by finger.
  3. `qt/qml/main.qml:158-167` handles only `Qt.Key_Home`, `Qt.Key_Back`, and `Qt.Key_Escape`, omitting InkView's hardware `Left`/`Right`/`Prev`/`Next`/`Menu` button navigation (`inkview/main.c:2954-3017`).
- **Impact:** Misaligned InkView Overview touch zones, virtually untappable Qt6 page dots, and non-functional physical page-turn/menu buttons in Qt6 on button-equipped PocketBook models.
- **Root cause / vibe-code pattern:** Duplicated `cover_h` constant instead of a shared layout helper (same pattern as Audit 4's `AUD-205`); hardware-key support implemented only in InkView.
- **Related findings:** None

---

### [ID: AUD-620] Settings error-handling & main-thread gaps: Qt6 hides Autostart errors for KOReader/third-party users and silently swallows Lock Screen errors; InkView swallows `bs_lockscreen_unload`/`sync` errors
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, H, F — Error Handling, UX & Responsiveness
- **Location:** `qt/qml/main.qml:426-442`, `qt/src/stats_bridge.cpp:124-125, 336-348`, `syslog/stats_bridge.cpp:364-386`, `inkview/main.c:2608-2625, 2924-2926`, `syslog/inkview_main.c:2620-2635`
- **Evidence:**
```qml
// qt/qml/main.qml:426-442
StyledText {
    readonly property bool isThirdPartyNote: settingsDialog.status.thirdPartyReader !== 0
    visible: settingsDialog.status.message !== ""
             && (!isThirdPartyNote || settingsDialog.status.enabled !== true)
    ...
    text: settingsDialog.status.thirdPartyReader === 1
        ? "KOReader is registered. Enabling keeps it as the default."
        : settingsDialog.status.thirdPartyReader === 2
        ? "Another reader is registered. Enabling keeps it as the default."
        : "Reason: " + settingsDialog.status.message
}
```
```cpp
// qt/src/stats_bridge.cpp:336-348 (identical in syslog/stats_bridge.cpp:364-386)
void StatsBridge::setLockScreenCardEnabled(bool enabled)
{
    if (enabled) {
        if (bs_lockscreen_set_enabled(1) != 0)
            std::fprintf(stderr, "beyondstats: could not save lock screen setting\n");
        else
            (void)bs_lockscreen_sync(stats_db_path(), explorer_db_path(), 1, 1, nullptr);
    } else {
        if (bs_lockscreen_unload(1) != 0)
            std::fprintf(stderr, "beyondstats: could not unload lock screen card\n");
    }
    emit lockScreenCardChanged();
}
```
- **What's wrong:**
  1. When `bs_autostart_set()` fails on a device with KOReader or another third-party reader, `qt/qml/main.qml:437-441` overrides `status.message` with the static third-party note (or hides the label completely when disabling fails), swallowing the real failure reason.
  2. Qt6 `setLockScreenCardEnabled()` logs save/unload failures only to `stderr` and discards `bs_lockscreen_sync()`'s return code — giving zero UI feedback.
  3. `inkview/main.c:2616, 2621` (and `syslog/inkview_main.c:2627, 2632`) discard `(void)bs_lockscreen_sync(...)` and `(void)bs_lockscreen_unload(1)` failures.
  4. Both UIs run `bs_lockscreen_sync()` (full-screen 24-bit BMP render + `fsync` + `taskmgr` IPC) synchronously on the UI main thread during launch and Settings toggle.
- **Impact:** Failed settings toggles appear broken or unresponsive with no explanation, and toggling/launching stalls the UI main thread during BMP write/`fsync`.
- **Root cause / vibe-code pattern:** Shared QML text slot for note and failure message; lock-screen toggle lacked the error-surfacing pattern used by `setAutomaticUpdates()`.
- **Related findings:** `AUD-611`

---

### [ID: AUD-621] Streak tab error masking & wrong-year heatmap fallback in Qt6 and InkView; InkView 7-day graph traps user on empty disabled card after transient DB failure
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, H — Error States & Data Integrity
- **Location:** `qt/qml/StreakTab.qml:36, 169-187, 222-244`, `qt/src/stats_bridge.cpp:601-718`, `syslog/stats_bridge.cpp`, `inkview/main.c:1033-1049, 2808-2836`, `syslog/inkview_main.c`
- **Evidence:**
```qml
// qt/qml/StreakTab.qml:36, 235-239
readonly property bool hasError: stats.lastError !== ""
...
var data = stats.year(yearNum);
if (data && typeof data === "object" && (data.ndays || 0) > 0)
    yr = data;
loadCardYear();
loadGraphSeries(); // calls stats.dailySeries() -> clearLastError() on success!
```
```c
// inkview/main.c:1045-1048 & 2816-2817
if (app.heatmap_loaded_year == app.heatmap_year
    && app.heatmap_year_data.days > 0)
    return &app.heatmap_year_data;
return &app.year; // silently returns CURRENT year's heat[] under PAST year's header!
...
(void)bs_load_daily_series(app.context, app.graph_end_date, 7,
                           &app.daily_series, &ignored);
```
- **What's wrong:**
  1. **Qt6 error masking:** `StreakTab.qml:36` binds `hasError` directly to shared `stats.lastError`. If `stats.year(yearNum)` fails and `loadGraphSeries()` (`stats.dailySeries()`) succeeds, `clearLastError()` wipes the error and renders an all-zero KPI grid with no error banner. (`OverviewTab.qml:40-50` avoids this with local `errorMessage`.)
  2. **InkView dead-end graph on error:** `bs_load_daily_series()` executes `memset(out, 0, sizeof(*out))` (`src/stats_model.c:2772`) before querying SQLite. On transient `SQLITE_BUSY` in `pointer_up()` (`2816, 2831`), discarding the error leaves `app.daily_series` zeroed (`count=0`, `can_retreat=0`, `can_advance=0`), permanently disabling both navigation arrows until tab switch.
  3. **Wrong-year heatmap fallback (both UIs):** When paging into a previous year and `bs_load_year()` fails, `inkview/main.c:1048` returns `&app.year` and `StreakTab.qml:174-176` retains prior `cardYr`, displaying the wrong year's heatmap squares and weekday alignment under the new `"Month YYYY"` header.
- **Impact:** Transient DB errors produce misleading all-zero stats, wrong-year heatmaps, or dead navigation controls.
- **Root cause / vibe-code pattern:** Shared mutable `stats.lastError` across independent bridge calls and ignored `bs_error` outputs in interactive arrow handlers.
- **Related findings:** None

---

### [ID: AUD-622] `"Streak"` tab displays zero streak metrics anywhere in either frontend while still computing and exporting 6 unused streak fields
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** H, D — UX / Product Integrity & Dead Plumbing
- **Location:** `inkview/main.c:202, 1274-1291`, `qt/qml/main.qml:106`, `qt/qml/StreakTab.qml:10, 13, 316, 340-366`, `qt/src/stats_bridge.cpp:547, 625-628, 636-638`
- **Evidence:**
```qml
// qt/qml/StreakTab.qml:340-366 (and identical 6 tiles in inkview/main.c:1273-1291):
// 1. Hours read this month   2. Days read this month   3. Hours read this year
// 4. Days read this year     5. Lifetime reading hours 6. Books read this year
// grep -rn 'streak|Streak' qt/qml/ inkview/main.c src/lockscreen.c -> 0 displayed streak numbers!
```
- **What's wrong:** Commit `ce0cd13` removed the streak summary line above the cards (while tile #5 still displayed longest streak), and commit `8a6a8ec` then replaced tile #5 with `"Lifetime reading hours"`. As a result, the tab still named `"Streak"` — and the entire BeyondStats app — renders **neither current streak nor longest streak anywhere**, while `bs_load_year()`, `stats_overall()`, and `StatsBridge` still compute and export `currentStreak`, `bestStreak`, `bestStreakStart`, `longestStreak`, `longestStreakStart`, and `streakDays`.
- **Impact:** Direct UX contradiction: users opening the `"Streak"` tab cannot see any streak number. *(Requires owner decision: restore a compact streak readout or rename the tab and remove unused streak plumbing.)*
- **Root cause / vibe-code pattern:** Two consecutive AI UI edits (`ce0cd13`, `8a6a8ec`) each removed one of the two streak displays without checking whether the other still existed.
- **Related findings:** `AUD-637`

---

### [ID: AUD-623] InkView Settings dialog overlaps header with `"Tracking"` and clips multi-line descriptions on landscape/compact screens; Completed detail dialog overflows bottom border when clamped
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** H — Layout & Clipping
- **Location:** `inkview/main.c:1728-1809, 2053-2109, 2182-2245`, `syslog/inkview_main.c`
- **Evidence:**
```c
// inkview/main.c:2096-2098, 2121-2122, 2183-2189
save = imin(overflow, imax(0, header_h - dp(52)));
header_h -= save;
...
out.tracking_y = out.y + header_h; // shrinks to out.y + dp(52)
...
text(inner_x, layout.y + dp(16), inner_w - layout.close_w, dp(40), "Settings", ...); // bottom y+56
text(layout.close_x, layout.close_y, layout.close_w, layout.close_h, "X", ...);     // bottom y+58
```
- **What's wrong:**
  1. Adding the Lock screen section increased InkView Settings natural height to `~dp(616)`. On landscape screens (`available ≈ dp(474)`), `settings_layout()` compresses all 3 description heights to 1 line (`dp(18..22)`) and shrinks `header_h` to `dp(52)`, causing `"Settings"` (`+dp(56)`) and `"X"` (`+dp(58)`) to overlap `"Tracking"` (`+dp(52)`) by `4–6 dp`, while drawing the 3 multi-line descriptions unclipped (`ALIGN_LEFT | VALIGN_TOP`, no `SetClip`/`DOTS`).
  2. In `draw_completed_detail()` (`1731, 1775-1808`), when `wanted_h > max_h` on compact/landscape screens with long titles/authors, title and author are clipped via `SetClip`, but `"Days spent"`, `"Time spent reading"`, and `"Sessions spent reading"` draw unclipped and can extend below `layout.y + layout.h`.
- **Impact:** Overlapping/bleeding text in Settings and Completed detail dialogs on compact or landscape InkView screens (Qt6 avoids this via `Flickable` in `PanelDialog.qml:93-112`).
- **Root cause / vibe-code pattern:** Adding a third Settings section without pagination/scrolling or synchronizing `header_h` trim with fixed header/close coordinates.
- **Related findings:** `AUD-617`, `AUD-618`

---

### [ID: AUD-624] Vendored `sdk/` (45 files, 1.80 MiB) is completely unwired from all build files, commits 2 broken symlinks & example/CI cruft, and redistributes PocketBook binaries without an SDK license notice
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** G, D — Build / Dependencies & Maintainability
- **Location:** `sdk/` (`fff3d35`), `Makefile:12, 38-49, 167`, `CMakeLists.txt:13`, `syslog/CMakeLists.txt:14`, `sdk/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/{lib32,usr/lib32}`, `sdk/LICENSE`
- **Evidence:**
```makefile
# Makefile:12, 167 & CMakeLists.txt:13 & syslog/CMakeLists.txt:14
INKVIEW_INCLUDE := third_party/pocketbook-sdk-qt6/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local/include
add_subdirectory(third_party/pocketbook-sdk-qt6)
add_subdirectory("${ROOT}/third_party/pocketbook-sdk-qt6" "${CMAKE_CURRENT_BINARY_DIR}/pb_sdk")
```
```text
# Direct check of sdk/ (45 files, 1.80 MiB):
SYMLINK (broken) sdk/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/lib32 -> lib
SYMLINK (broken) sdk/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/lib32 -> lib
+ 17 files in sdk/example/, sdk/.github/workflows/builder-image.yml, sdk/tools/Dockerfile, hglog, .gdbinit
+ PocketBook binaries: libinkview.so (1.37 MB), libhwconfig.static.a (141 KB), libhwconfig.so (107 KB)
```
- **What's wrong:** Commit `fff3d35` copied `third_party/pocketbook-sdk-qt6` into tracked `sdk/`, **but** (1) zero build files (`Makefile`, `CMakeLists.txt`, `syslog/CMakeLists.txt`) reference `sdk/`, leaving it completely orphaned while builds still require `make sdk` into `third_party/`; (2) the copy committed 2 dangling symlinks (`lib32 -> lib`, `usr/lib32 -> lib`) plus 17 unrelated example files, an upstream GitHub Actions workflow, a Dockerfile, and Mercurial logs (`hglog`); and (3) it commits PocketBook's proprietary compiled `.so`/`.a` SDK-B288 binaries alongside only `sdk/LICENSE` (MIT for Filip Stanis's CMake wrapper) with no PocketBook SDK redistribution check.
- **Impact:** Conflicting developer docs (`README.md` vs `docs/BUILDING.md`), broken symlinks tripping recursive tools/Windows checkouts, and unreviewed third-party proprietary binary redistribution risk.
- **Root cause / vibe-code pattern:** Quick vendor copy from `third_party/pocketbook-sdk-qt6` into `sdk/` without updating build files, pruning non-SDK cruft, or reviewing binary licensing.
- **Related findings:** `AUD-627`, `AUD-641`

---

### [ID: AUD-625] `syslog/` diagnostic variant is completely absent from `Makefile`, `make check`, `tools/check.sh`, and `tools/check_hardfp_symbols.sh` despite shipping 3 duplicated binaries
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** G, D — Build / Operations & Duplication Risk
- **Location:** `Makefile:65-163`, `tools/check.sh:22-55`, `tools/check_hardfp_symbols.sh:8`, `syslog/CMakeLists.txt:1-92`, `syslog/test_telemetry.c:1-86`, `syslog/{daemon.c,inkview_main.c,stats_bridge.cpp}`
- **Evidence:**
```text
# grep -rn 'syslog' Makefile tools/check.sh tools/check_hardfp_symbols.sh
(0 matches)

# Whole-file copies in syslog/ (5,380 lines):
src/daemon.c (1,190 L)          vs syslog/daemon.c (1,498 L)
qt/src/stats_bridge.cpp (719 L) vs syslog/stats_bridge.cpp (771 L)
inkview/main.c (3,072 L)        vs syslog/inkview_main.c (3,111 L)
```
- **What's wrong:** `to_install/to_syslog/BeyondStats-f199-syslog.zip` has been built 21 times since Audit 5, yet:
  1. `Makefile` has zero targets to compile/run `syslog/test_telemetry.c`, cross-compile `syslog` softfp/hardfp, or package `BeyondStats-fNNN-syslog.zip` (`syslog/CMakeLists.txt` builds only softfp; the shipped `beyondstats-inkview-hardfp` binary has no checked-in build recipe).
  2. `make check`, `tools/check.sh`, and `tools/check_hardfp_symbols.sh` skip `syslog/` entirely.
  3. Maintaining 5,380 lines of whole-file copies without automated parity/tripwire checks invites silent drift between on-device diagnostic runs and production `live` binaries.
- **Impact:** Non-reproducible syslog hardfp builds, untested `telemetry.c` regressions, and high drift risk between diagnostic and live builds.
- **Root cause / vibe-code pattern:** Copy-pasting whole files into `syslog/` for telemetry isolation followed by ad-hoc `bwrap` release builds rather than adding `Makefile` targets and extending `tools/check.sh`.
- **Related findings:** `AUD-626`, `AUD-627`, `AUD-633`, `AUD-604`

---

### [ID: AUD-626] Uncommitted Run 9 fixes in working tree are not yet committed or packaged in `to_install/live/`, `to_install/to_syslog/`, or `docs/repomix-output.xml`
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** G, H — Release Packaging & Working-Tree Sync *(Audit-5 `AUD-303` Freshness Reopened)*
- **Location:** `src/daemon.c`, `src/stats_model.c`, `syslog/daemon.c`, `syslog/device_logs/README.md`, `syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl`, `to_install/live/BUILD_INFO.txt`, `to_install/to_syslog/BUILD_INFO.txt`, `docs/repomix-output.xml`
- **Evidence:**
```text
# git status --short
 M src/daemon.c
 M src/stats_model.c
 M syslog/daemon.c
 M syslog/device_logs/README.md
 M test/test_daemon.c
 M test/test_stats_model.c
?? syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl

# to_install/live/BUILD_INFO.txt:1-2
Release: BeyondStats-f198
Build commit: dc5cdb9
```
- **What's wrong:** The working tree holds uncommitted Run 9 fixes (the `CLOCK_MONOTONIC` awake-CPU rate filter for awake-idle battery drain/phantom time, plus the `< 3`-page ETA fallback preventing 200+ hour `"Until end"` blowups) and the untracked Run 9 JSONL log. `to_install/live/` (`f198`), `to_install/to_syslog/` (`f199-syslog`), `VERSION` (`f198`), and `docs/repomix-output.xml` all predate these changes (as well as Audit 6's 5 HIGH fixes).
- **Impact:** Installing `to_install/live/BeyondStats-f198.zip` right now ships the Run 9 awake-idle phantom-time bug and single-page ETA blowup; `repomix-output.xml` reflects stale code.
- **Root cause / vibe-code pattern:** Audit 6 was launched right after applying Run 9 fixes and before committing, bumping `VERSION`, and cutting fresh release bundles.
- **Related findings:** `AUD-628`

---

### [ID: AUD-627] Stale and contradictory documentation & screenshots across `syslog/README.md`, `docs/BUILDING.md`, `README.md`, `FORK_CHANGES.md`, and `docs/images/`
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** A, G — Documentation Integrity
- **Location:** `syslog/README.md:5`, `docs/BUILDING.md:38, 142, 168`, `README.md:13-15, 126-127, 153-154`, `FORK_CHANGES.md:19`, `docs/images/overview.png`, `docs/images/streak.png`
- **Evidence:**
```markdown
# syslog/README.md:5 (83 versions stale)
... (`BeyondStats-f116-syslog.zip`, SHA-256 `03bc3db5944f49368fad024c5b8d51cbeeebcba2e155855c99f4ebd0c9d2bd5b`).

# docs/BUILDING.md:168 (German removed in f157 / 9827281)
- `qt/qml/` is the UI. Text goes through the `Tr` singleton for DE/EN; all

# README.md:126, 153-154 & FORK_CHANGES.md:19 (omits stb_image 2.30 & stb_truetype 1.26)
+-- vendor/                    bundled SQLite & miniz
```
- **What's wrong:** Five verified doc-vs-code mismatches:
  1. `syslog/README.md:5` cites `BeyondStats-f116-syslog.zip` and its SHA-256 instead of `BeyondStats-f199-syslog.zip`.
  2. `docs/BUILDING.md:168` claims `Tr.qml` provides DE/EN translation although all German strings were deleted in `f157`.
  3. `docs/BUILDING.md:38, 142` states SDK files live only in gitignored `third_party/`, contradicting `README.md:127` (`sdk/ vendored PocketBook Qt6 & SDK-B288 headers/stub libs`).
  4. `README.md:126, 153-154` and `FORK_CHANGES.md:19` omit `vendor/stb_image.h` (v2.30), `vendor/stb_truetype.h` (v1.26), and `vendor/stb_impl.c` from `vendor/` docs and Credits.
  5. `docs/images/overview.png` and `docs/images/streak.png` (captured at `f146`) predate the `f161`–`f194` Overview asymmetric bento and Streak dual-card redesigns described in `README.md`.
- **Impact:** Misleads users (wrong screenshots, wrong syslog filename/SHA-256) and contributors (wrong SDK path, false i18n claim, incomplete third-party attribution).
- **Root cause / vibe-code pattern:** Rapid UI/feature churn across 121 commits where `README.md`/`HANDOVER.md` were updated per release while `docs/BUILDING.md`, `syslog/README.md`, `docs/images/`, and `vendor/` credits were skipped.
- **Related findings:** `AUD-624`, `AUD-625`

---

### [ID: AUD-628] Tracked binary artifacts under `to_install/` grew 8× to 191.91 MiB (91.9% of repo) alongside 26-churn `docs/repomix-output.xml`
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** G — DevEx & Repository Sustainability *(Escalates Audit-5 `AUD-111` INFO → MEDIUM)*
- **Location:** `to_install/archive/` (29 entries), `to_install/live/`, `to_install/to_syslog/`, `docs/repomix-output.xml`
- **Evidence:**
```text
# du -sh to_install/* (540 tracked files total = 208.80 MiB):
179M  to_install/archive   (26 BeyondStats-f* unpacked + duplicate .zip + 2 .rar + upstream)
7.1M  to_install/to_syslog
7.0M  to_install/live
# docs/repomix-output.xml: 0.82 MiB, recommitted 26 times in 9 days (~21 MiB git churn)
```
- **What's wrong:** At Audit 5 (`f75`), `to_install/` was ~24 MiB (`AUD-111`, INFO). Nine days later (`f198`), archiving every release as **both** unpacked ARM ELFs (~5.1 MiB) **and** a duplicate `.zip` (~2.1 MiB) pushed `to_install/` to **191.91 MiB** (91.9% of all tracked bytes), alongside 26 commits regenerating 0.82 MiB `docs/repomix-output.xml`.
- **Impact:** At ~7 MiB/release (2–3 releases/day), git history is on pace to breach GitHub's soft 1 GiB limit within weeks, making clones and fetches slow and bloated.
- **Root cause / vibe-code pattern:** Treating `to_install/archive/` in git as a release artifact store instead of GitHub Releases, and committing auto-generated `repomix-output.xml` on every release.
- **Related findings:** `AUD-626`, `AUD-640`

---

### [ID: AUD-629] `stbi_load_from_memory()` in `lockscreen.c` lacks a pre-decode pixel cap below `STBI_MAX_DIMENSIONS = 8192` (~256–320 MiB peak RAM spike on large RGBA PNGs)
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** C, F — Security & Memory Safety
- **Location:** `src/lockscreen.c:644-661`, `vendor/stb_impl.c:8`
- **Evidence:**
```c
// vendor/stb_impl.c:8 (caps each axis at 8192)
#define STBI_MAX_DIMENSIONS 8192

// src/lockscreen.c:646-653 (no stbi_info_from_memory() check before decode)
unsigned char *raw = read_bounded_file(cover_path, MAX_COVER_FILE_BYTES, &fsize);
if (raw) {
    int iw = 0, ih = 0, comp = 0;
    unsigned char *img = stbi_load_from_memory(raw, (int)fsize, &iw, &ih, &comp, 1);
```
- **What's wrong:** Although `vendor/stb_impl.c:8` already bounds each axis to `8192` (blocking larger dimensions) and `read_bounded_file()` caps compressed input at 16 MiB, a small compressed `8192 × 8192` 4-channel RGBA PNG still passes both checks and allocates `256 MiB` (4-channel native PNG decode) + `64 MiB` (1-channel grayscale output) = `~320 MiB` peak RAM on a 256–512 MiB swapless PocketBook. Calling `stbi_info_from_memory()` first and rejecting `iw <= 0 || ih <= 0 || iw > 4096 || ih > 4096 || (int64_t)iw * ih > 16000000` closes this cheaply.
- **Impact:** Crafted or oversized high-resolution RGBA PNG book covers could OOM-kill the daemon or UI on memory-constrained PocketBook hardware.
- **Root cause / vibe-code pattern:** Relied solely on `STBI_MAX_DIMENSIONS 8192` without bounding total decoded pixels before calling `stbi_load_from_memory()`.
- **Related findings:** `AUD-631`, `AUD-632`

---

### [ID: AUD-630] `tracker_flush()` ignores `write_current()` failure (`void`), allowing `tracker_break_session()` to silently drop up to 59 s of buffered reading on `SQLITE_BUSY`
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** B, E — Error Handling & Persistence
- **Location:** `src/tracker.c:776-791, 895-908`
- **Evidence:**
```c
// src/tracker.c:789-791
write_current(t, present, logical_end, prev_pages,
              t->cur_pages_last, t->cur_row_moved);
// src/tracker.c:902-907
tracker_flush(t, present, end_ts);
if (end_ts > t->cur_pos_ts)
    t->cur_pos_ts = end_ts;
t->session_broken = 1;
t->cur_last_present = present;
```
- **What's wrong:** `tracker_flush()` returns `void` and discards `write_current()`'s `-1` failure status. `tracker_break_session()` then unconditionally sets `t->session_broken = 1` and advances `t->cur_last_present = present`. If SQLite returns `SQLITE_BUSY` past the 5 s timeout, up to 59 s of buffered activity since the last 60 s checkpoint is silently dropped.
- **Impact:** Low-probability silent loss of up to 59 s of buffered reading time under rare DB lock contention.
- **Root cause / vibe-code pattern:** `AUD-301` added rollback inside `tracker_observe()` and `tracker_note_activity()`, but left `tracker_flush()` as `void`.
- **Related findings:** `AUD-603`

---

### [ID: AUD-631] Cover-parser hardening & hygiene gaps: ZIP64 ratio overflow, FB2 WebP caching, dead `ext_out`, and duplicated CBZ junk filter
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** B, C, D — Parser Robustness & Maintainability
- **Location:** `src/stats_model.c:593-595, 875-902, 938-956, 985-987, 1399-1413, 1448-1450, 1478-1485`
- **Evidence:**
```c
// src/stats_model.c:593-595 (also 985-987, 1448-1450)
|| (stat.m_comp_size > 0
    && stat.m_uncomp_size > (mz_uint64)stat.m_comp_size * 200 + 65536)

// src/stats_model.c:1478-1485
if (fb2_find_cover_in_xml(xml, xml_size, &image, &image_size, ext)) {
    const char *real_ext = detect_image_ext(image, image_size);
    if (real_ext) { /* no allow_webp check; ext is unused */
```
- **What's wrong:**
  1. `(mz_uint64)stat.m_comp_size * 200 + 65536` wraps modulo 2^64 on crafted ZIP64 headers with `m_comp_size > UINT64_MAX / 200` (check `stat.m_uncomp_size > 65536 && (stat.m_uncomp_size - 65536) / 200 > stat.m_comp_size`).
  2. `extract_fb2_cover()` ignores `allow_webp` (unlike EPUB/CBZ), caching `.webp` covers that `stb_image` (Lock Screen) and InkView cannot decode.
  3. `fb2_find_cover_in_xml()` computes `ext_out` (`1399-1413`), which is ignored by `extract_fb2_cover()`.
  4. `cbz_safe_entry_name()` (`875-902`) and `is_cbz_junk_entry()` (`938-956`) duplicate `__MACOSX` and `._` checks back-to-back.
- **Impact:** Minor parser hygiene; crafted ZIP64 ratio edge case; rare WebP FB2 covers fail to render in Lock Screen / InkView.
- **Root cause / vibe-code pattern:** Incremental cover-extraction patches across multiple sessions without consolidating shared helpers.
- **Related findings:** `AUD-629`

---

### [ID: AUD-632] Test suite coverage blind spots and wall-clock `usleep()` fragility
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** A, G — Test Coverage & Reliability
- **Location:** `test/test_daemon.c:459-773`, `test/test_tracker.c:920-1021`, `test/test_lockscreen.c:273-365`, `src/lockscreen.c:1729-1756`
- **Evidence:**
```c
// test/test_daemon.c:654-656: calls bs_ui_set_active(0), then immediately deletes MOCK_READER_PID
// (never tests post-UI resume -> missed AUD-601)
// src/lockscreen.c:1729, 1754: fixed non-PID /tmp/bs_fuzz_lock.bmp & /tmp/bs_fuzz_lock_cov.bin
```
- **What's wrong:**
  1. `test/test_daemon.c` never tests resuming reading in a resident `eink-reader` after `bs_ui_set_active(0)` (`AUD-601`), lacks a clock-injection seam for `CLOCK_BOOTTIME != CLOCK_MONOTONIC` (leaving `susp_dt > 3 && awake_dt <= 12` and `wake_housekeeping` untested), and relies on ~35 s of real `usleep()` sleeps with tight bounds (`active_after_break >= 3 && <= 6`, `active_idle >= 1 && <= 4`) that can flake under host load or ASan.
  2. `test/test_tracker.c` omits buffered midnight-split / post-break restart tests where `s->position_ts == s->opentime` (`AUD-603`).
  3. `test/test_lockscreen.c` omits `list.count == 0` cleanup, `1..59 s` signature transitions (`AUD-613`), concurrent `lockscreen.cfg` RMW (`AUD-612`), and large-dimension PNG cover tests (`AUD-629`).
  4. `bs_fuzz_lockscreen_render()` writes to fixed `/tmp/bs_fuzz_lock.bmp` and `/tmp/bs_fuzz_lock_cov.bin` without a PID suffix.
- **Impact:** High-severity regressions (`AUD-601`, `AUD-603`, `AUD-604`) passed `make check`; `test_daemon` is slow and vulnerable to scheduler jitter.
- **Root cause / vibe-code pattern:** Tests added strictly for each immediately observed failure case instead of round-trip state transitions and injected-clock seams.
- **Related findings:** `AUD-601`, `AUD-603`, `AUD-610`, `AUD-612`, `AUD-613`, `AUD-629`

---

### [ID: AUD-633] `syslog/telemetry.c` has a 1-byte OOB read edge case, mid-JSON truncation at 4 KiB, and unlocked log rotation
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** B — Diagnostic Tooling Correctness
- **Location:** `syslog/telemetry.c:255-263, 309-315, 388-393`
- **Evidence:**
```c
// syslog/telemetry.c:255-263
char *rparen = strrchr(buf, ')');
if (rparen) {
    unsigned long utime = 0, stime = 0;
    if (sscanf(rparen + 2, ...)) // 1-byte OOB if rparen[1] == '\0'

// syslog/telemetry.c:388-393
if (n > 0) {
    size_t len = (size_t)n < sizeof(line) ? (size_t)n : sizeof(line) - 1;
    if (line[len - 1] != '\n')
        line[len - 1] = '\n'; // truncates mid-JSON -> invalid JSONL
    append_line(line, len);
}
```
- **What's wrong:**
  1. If `')'` is the final byte of `/proc/self/stat`'s buffer (`rparen[1] == '\0'`), `rparen + 2` reads 1 byte past NUL (`src/daemon.c:348` safely uses `sscanf(rparen + 1, " %*c ...")`).
  2. Lines exceeding `4096` bytes truncate mid-JSON and overwrite the last byte with `\n`, emitting malformed JSONL.
  3. `append_line()` runs `stat() >= 2 MiB` + `rename()` without a lock while both `daemon` and UI processes log concurrently; simultaneous rotation can overwrite `syslog.jsonl.old`.
- **Impact:** Strictly isolated to diagnostic `syslog/` builds (never compiled into live binaries); minor log corruption risk.
- **Root cause / vibe-code pattern:** Standalone diagnostic helper excluded from `Makefile`'s ASan test gate (`AUD-625`).
- **Related findings:** `AUD-625`

---

### [ID: AUD-634] Minor consistency & hygiene defects across `daemon.c`, `stats_db.c`, `lockscreen.h`, and `app_icons.c`
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** B, D — Code Consistency & Minor Hygiene
- **Location:** `src/daemon.c:1103, 1126-1129, 1175`, `syslog/daemon.c:1280, 1304-1307, 1353`, `src/stats_db.c:104, 132`, `src/lockscreen.h:54`, `src/app_icons.c:124`
- **Evidence:**
```c
// src/daemon.c:1103 & 1175 vs 963 & 1033: exit/close checks gap <= idle_secs vs break gap >= idle_secs
// src/lockscreen.h:54: "Refreshes the PocketBook Line-theme lock screen BMPs (portrait + landscape)"
// src/app_icons.c:124: open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644); // lacks O_EXCL | O_NOFOLLOW
```
- **What's wrong:** (1) Exit/close credit checks `gap <= idle_secs` while break detection checks `gap >= idle_secs` (1 s boundary inconsistency). (2) `!active` reset omits `last_cpu_awake = 0; last_cpu_boot = 0;` (benign due to `has_reader_cpu = 0`, but inconsistent with `885-888`). (3) `stats_db.c:104, 132` round-trip integer sums through `q_double()` without range clamping. (4) `src/lockscreen.h:54` comment still claims `(portrait + landscape)` after `67bbeca` switched to portrait-only. (5) `src/app_icons.c:124` opens temp files without `O_EXCL | O_NOFOLLOW` (unlike `src/autostart.c:212`).
- **Impact:** Negligible runtime impact; minor maintainability and static-hygiene debt.
- **Root cause / vibe-code pattern:** Incremental edits across AI sessions leaving small boundary/comment inconsistencies.
- **Related findings:** None

---

### [ID: AUD-635] InkView performs full-screen `ClearScreen()` + `FullUpdate()` flashes on every micro-interaction; Qt6 `OverviewTab` and `CalendarTab` miss midnight/month rollover
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** F, H — E-Ink UX & Parity
- **Location:** `inkview/main.c:2342-2367, 2618, 2802, 2847`, `syslog/inkview_main.c`, `qt/qml/OverviewTab.qml`, `qt/qml/CalendarTab.qml:23-30`
- **Evidence:**
```c
// inkview/main.c:2342-2367
static void draw(void) {
    ClearScreen();
    draw_header();
    ...
    FullUpdate();
}
```
```qml
// qt/qml/CalendarTab.qml:23-30 (no rollover timer; never advances year/month on month rollover)
function refresh() {
    var now = new Date();
    thisYear = now.getFullYear();
    thisMonth = now.getMonth() + 1;
    var data = stats.month(year, month);
```
- **What's wrong:**
  1. Every InkView micro-interaction (heatmap day tap, 7-day bar tap, Settings switch toggle, Overview book pager) calls `ClearScreen()` + `FullUpdate()` instead of `PartialUpdate()`/`SoftUpdate()`, causing repeated full black-white e-ink flashes.
  2. Unlike `StreakTab.qml:264-279` (60 s `dayRolloverTimer`) and `inkview/main.c:2529-2546` (2 s date check), neither `OverviewTab.qml` nor `CalendarTab.qml` detects midnight rollover while idle, and `CalendarTab.qml` never auto-advances from the previous month on month change.
- **Impact:** Flashy e-ink interactions on InkView and stale `"Read Today"` / month display after midnight in Qt6.
- **Root cause / vibe-code pattern:** Single `draw()` helper reused for both tab transitions and in-place toggles; rollover timer added only when writing `StreakTab.qml`.
- **Related findings:** `AUD-602`

---

### [ID: AUD-636] Minor visual, label, and edge-case parity drifts between Qt6, InkView, and Lock Screen card
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** H — Visual & Copy Consistency
- **Location:** `qt/qml/OverviewTab.qml:165-182, 230-232, 309, 480, 698-735`, `qt/qml/CompletedTab.qml:16, 83-92`, `qt/qml/CalendarTab.qml:239, 294`, `qt/qml/main.qml:422-423, 470`, `inkview/main.c:359, 697, 746, 955, 1651-1658, 1692-1699, 1936-1944, 2391`, `src/lockscreen.c:1105-1119, 1468`
- **Evidence:**
```qml
// qt/qml/OverviewTab.qml:165-182: hides cover slot completely when coverUrl is empty (no monogram box)
// qt/qml/CalendarTab.qml:239, 294: width: grid.cw - Global.dp(30) (no Math.max(0, ...)); taps gated on secs > 0
```
```c
// src/lockscreen.c:1105-1109, 1468: displays "< 1m" for 1..59 s, rounds (secs+30)/60, labels "Read today"
// Overview (Qt6 & InkView): displays "0 min" (floor) for 11..59 s, labels "Read Today"
```
- **What's wrong:** (1) `OverviewTab.qml` collapses missing covers instead of showing a bordered monogram box like InkView, Lock Screen, and all other Qt6 tabs. (2) `CompletedTab.qml` omits InkView's `"N completed books"` header, while InkView Completed and Day dialogs lack `‹`/`›` pagination touch arrows. (3) `11..59 s` renders as `"0 min"` in Overview vs `"< 1m"` on Lock Screen (and `1m 45s` → `"1 min"` vs `"2m"`), with casing drift `"Read Today"` vs `"Read today"`. (4) Minor color/weight/copy drifts: donut track `#cccccc` vs `0xd8d8d8`, bold peak rhythm row only in Qt6, `CalendarTab.qml:239` missing `Math.max(0, ...)` and gating taps on `secs > 0` vs InkView `book_count > 0`, error title `"Could not load statistics"` vs `"Statistics could not be loaded"`.
- **Impact:** Polish and cross-frontend consistency only.
- **Root cause / vibe-code pattern:** Parallel UI edits across separate sessions without shared formatting constants or copy definitions.
- **Related findings:** `AUD-607`, `AUD-615`

---

### [ID: AUD-637] Dead QRC assets, dead OTA/bridge properties, unused fields/stubs, and minor UTF-8/integer/URL edge cases
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** D, B — Maintainability & Edge-Case Hardening
- **Location:** `qt/qml/beyondstats.qrc:11-12`, `qt/src/installer.h:12-14`, `qt/src/stats_bridge.h:27`, `qt/src/stats_bridge.cpp:80, 90, 384-385, 395-398, 547, 625-628, 636-638`, `qt/src/main.cpp:42-43`, `inkview/main.c:148, 539, 1637-1645, 1858`, `inkview/hardfp_stubs.c:40`
- **Evidence:**
```xml
<!-- qt/qml/beyondstats.qrc:11-12 (~28 KB unused; icons come from src/app_icons_data.h) -->
<file>beyondstats.bmp</file>
<file>beyondstats_f.bmp</file>
```
```c
// inkview/main.c:1640-1644 (raw byte chop can split UTF-8 codepoint before U+2026)
if (len + elen >= dst_size)
    len = dst_size > elen + 1 ? dst_size - elen - 1 : 0;
memcpy(dst, src, len);
memcpy(dst + len, ellipsis, elen);
```
- **What's wrong:** (1) `beyondstats.qrc:11-12` embeds ~28 KB of unused BMPs (`qt/src/installer.cpp:45` uses `src/app_icons_data.h`), leaving `installer.h:12-14` comment stale. (2) `StatsBridge` retains unread `updateDetail` `Q_PROPERTY` and removed `BS_UPDATE_ERR_INSTALL -> "install"` mapping. (3) Unused `QVariantMap` keys (`completed`, `readingDays`, plus the 6 streak fields in `AUD-622`), unused `dialog_layout.content_h` (`inkview/main.c:148, 1858`), and unused `STUB(StringWidth)` (`inkview/hardfp_stubs.c:40`). (4) `short_title()` (`inkview/main.c:1640-1644`) can slice a multi-byte UTF-8 sequence before `…`. (5) `invert_bitmap()` (`539`) uses signed `int` for `scanline * height`. (6) `InvertedCoverProvider` (`qt/src/main.cpp:42-43`) decodes percent-encoding before `QUrl(url)`, truncating unhashed paths containing literal `#` or `?`.
- **Impact:** ~28 KB binary bloat, dead-code noise, and low-probability edge cases on extreme non-ASCII titles or special-character paths.
- **Root cause / vibe-code pattern:** Post-consolidation and post-OTA leftovers without a cleanup pass.
- **Related findings:** `AUD-622`

---

### [ID: AUD-638] Cross-file `BEYONDSTATS_INSTALL_ROOT` contract mismatch: `src/lockscreen.c` and `STATS_DIR` hardcode `/mnt/ext1` at compile time
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** D, E — String Contract & Configuration Consistency
- **Location:** `src/lockscreen.c:31, 34, 37, 40`, `src/daemon.h:5, 8, 21`, `src/autostart.c:34, 139`, `src/updater.c:41, 246`, `packaging/BeyondStats.app:4, 8`
- **Evidence:**
```c
// src/lockscreen.c:31-40 (compile-time only)
#define GLOBAL_CFG_PATH "/mnt/ext1/system/config/global.cfg"
#define SYSTEM_RESOURCES_DIR "/mnt/ext1/system/resources"
#define LOCKSCREEN_CFG_PATH STATS_DIR "/lockscreen.cfg"

// src/updater.c:41 vs 246 (mixed runtime vs compile-time root)
const char *root = getenv("BEYONDSTATS_INSTALL_ROOT");
...
return snprintf(out, 1024, "%s/updates-disabled", STATS_DIR) < 1024;
```
- **What's wrong:** `packaging/BeyondStats.app:4, 8`, `src/updater.c:41`, `src/autostart.c:139`, `qt/src/installer.cpp:19`, `inkview/main.c`, and `syslog/telemetry.c:26` dynamically honor `BEYONDSTATS_INSTALL_ROOT` at runtime, whereas `STATS_DIR` (`src/daemon.h:8`), `COVER_DIR` (`21`), `GLOBAL_CFG_PATH`/`SYSTEM_RESOURCES_DIR` (`src/lockscreen.c:31, 34`), `AUTOSTART_DISABLED` (`src/autostart.c:34`), and `updates-disabled` (`src/updater.c:246`) hardcode `/mnt/ext1/...` at compile time.
- **Impact:** No breakage on standard PocketBook firmware (always `/mnt/ext1`), but integration tests overriding `BEYONDSTATS_INSTALL_ROOT` silently read/write under `/mnt/ext1` unless every macro is separately overridden via `-D`.
- **Root cause / vibe-code pattern:** Incremental additions using compile-time `#define STATS_DIR` macros instead of a shared runtime `bs_install_root()` helper.
- **Related findings:** None

---

### [ID: AUD-639] `Makefile` `hardfp` target compiles vendored amalgamations (`sqlite3.c`, `miniz.c`, `stb_impl.c`) with project `$(CFLAGS)` (no `-w`) and without caching
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** G — Build Hygiene
- **Location:** `Makefile:13-16, 179-184`, `CMakeLists.txt:79-80`
- **Evidence:**
```makefile
# Makefile:13-16, 179-184 (no -w isolation, no cached vendor .o)
INKVIEW_SOURCES := inkview/main.c ... vendor/sqlite3.c vendor/miniz.c vendor/stb_impl.c
...
arm-linux-gnueabihf-gcc $(CFLAGS) -DPLATFORM_FC ... $(INKVIEW_SOURCES) ...
```
- **What's wrong:** Unlike `CMakeLists.txt:79-80` (`-w`) and host `Makefile:51-63` (`VENDOR_BUILD` cached `.o`), `Makefile`'s `hardfp` target compiles all vendored amalgamations (`sqlite3.c`, `miniz.c`, `stb_impl.c`) together with project `$(CFLAGS)` (`-Wall -Wextra`) from scratch on every run.
- **Impact:** Strict `make hardfp CFLAGS="... -Werror"` fails on third-party warnings, and iterative hardfp builds recompile 9.34 MiB `sqlite3.c` every time.
- **Root cause / vibe-code pattern:** Inline shell one-liner expanded over time by appending `vendor/stb_impl.c` to `INKVIEW_SOURCES`.
- **Related findings:** None

---

### [ID: AUD-640] Stale rules in `.gitattributes` and `.gitignore`, plus `Makefile` `deploy` skips checksum verification
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** G — Build / VCS Hygiene
- **Location:** `.gitattributes:5, 8`, `.gitignore:3, 7`, `Makefile:21, 220-231`
- **Evidence:**
```text
# .gitattributes:5, 8 (packaging/activate-release deleted in 5e759e9)
packaging/activate-release text eol=lf
to_install/**/activate-release text eol=lf

# .gitignore:3, 7 (archive was renamed to BeyondStats-f59)
*.app
!to_install/archive/beyondstats-v1.5.6-fork.59/BeyondStats.app
```
- **What's wrong:** (1) `.gitattributes:5, 8` reference deleted `activate-release` paths. (2) `.gitignore:7` still un-ignores old `beyondstats-v1.5.6-fork.59/BeyondStats.app` while line 3 ignores `*.app`, forcing `git add -f` for archived `.app` launchers. (3) `Makefile:220-231` (`deploy`) copies binaries to `$(DEVICE)` without verifying `SHA256SUMS`/`SCRIPTS.SHA256` on the target media.
- **Impact:** Minor VCS friction and unverified dev deploys.
- **Root cause / vibe-code pattern:** Cleanup of `activate-release` and archive renames did not update `.gitattributes`/`.gitignore`.
- **Related findings:** `AUD-628`

---

### [ID: AUD-641] Non-standard AI attribution & third-party `(c)` block appended to `LICENSE`, plus `stb_truetype.h` untrusted-font security caveat on user-writable `/mnt/ext1/system/fonts/`
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** G, C — Licensing & Supply-Chain Security
- **Location:** `LICENSE:24-33`, `vendor/stb_truetype.h:4-11`, `src/lockscreen.c:57, 623-638`
- **Evidence:**
```text
# LICENSE:24-33
Partial Ai Development Attribution Note:
...
(c) Google DeepMind: Gemini, Antigravity
(c) DeepSeek Co. Ltd.
(c) Anthropic Co. Claude Opus & Sonnet
```
```c
// vendor/stb_truetype.h:6-9
//    NO SECURITY GUARANTEE -- DO NOT USE THIS ON UNTRUSTED FONT FILES
// src/lockscreen.c:624-625
"/ebrmain/fonts/Roboto-Bold.ttf",
"/mnt/ext1/system/fonts/Roboto-Bold.ttf",
```
- **What's wrong:**
  1. Appending freeform attribution text and third-party `(c)` copyright notices inside `LICENSE` departs from canonical SPDX `MIT`, which can cause GitHub/`licensee` to classify the repository license as `"Other"` and improperly asserts copyright on behalf of AI vendors. Attribution belongs in `README.md` or `NOTICE`.
  2. `vendor/stb_truetype.h` explicitly disclaims memory safety on untrusted font files (`stbtt_InitFont` takes no buffer length). When `/ebrmain/fonts/Roboto-*.ttf` is absent, `src/lockscreen.c:625, 633` falls back to user-writable `/mnt/ext1/system/fonts/Roboto-*.ttf` (capped at 4 MiB, `src/lockscreen.c:57`) without validating table bounds.
- **Impact:** Automated license detection failure / legal ambiguity in `LICENSE`; low-probability OOB read/crash if a malformed font is placed in `/mnt/ext1/system/fonts/` on firmware lacking `/ebrmain/fonts/Roboto-*.ttf`.
- **Root cause / vibe-code pattern:** Adding AI credits directly to `LICENSE` instead of `README.md`/`NOTICE`; adopting single-header `stb_truetype` for zero-dep lock-screen text rendering.
- **Related findings:** `AUD-624`

---

### [ID: AUD-642] Host quality gate still lacks installed `shellcheck` and QML static linting (`qmllint`)
- **Severity:** LOW *(Narrowed carryover from Audit-5 `AUD-106`)*
- **Confidence:** CONFIRMED
- **Category:** G — DevEx & Verification
- **Location:** `Makefile:152-163`, `qt/qml/*.qml` (7 files, 3,086 lines)
- **Evidence:**
```text
# Direct host check (2027-01-02):
shellcheck: absent
qmllint: absent
```
```makefile
# Makefile:155-157 (silently skipped when absent)
@if command -v shellcheck >/dev/null 2>&1; then \
  shellcheck packaging/BeyondStats.app test/test_launcher.sh tools/check.sh tools/check_hardfp_symbols.sh; \
fi
```
- **What's wrong:** Cover-parser and lock-screen mutation fuzzing closed the fuzzing half of Audit 5's `AUD-106`, but `shellcheck` is still not installed on host (silently skipped by `make check`) and 3,086 lines of heavily churned QML have no static lint gate (`qmllint` absent).
- **Impact:** QML syntax/binding typos in `OverviewTab.qml` / `StreakTab.qml` / `main.qml` are caught only on real PocketBook hardware; POSIX shell checks rely on `sh -n` and `test_launcher.sh`.
- **Root cause / vibe-code pattern:** Optional `shellcheck` never backed by container tooling; `qmllint` not wired into the Docker `QT_IMG` build step.
- **Related findings:** `AUD-625`

---

## Open Questions for the Human Owner

1. **`"Streak"` tab identity (`AUD-622`):** Should we restore a compact `Current streak / Longest streak` readout on the `"Streak"` tab, or rename the tab (e.g., `"Activity"` / `"Stats"`) and delete the 6 unused streak fields/computations?
2. **Streak `yearHours`/`monthHours` vs `lifetimeHours` (`AUD-606`):** Should `lifetime_hours` include completed-book `prior_seconds` estimates so `Lifetime >= This Year >= This Month` always holds, or should `year_seconds`/`month_seconds` switch to strictly measured sessions (matching `lifetime_hours`)?
3. **`to_install/archive/` & `docs/repomix-output.xml` repo bloat (`AUD-628`):** Now at `191.91 MiB` (91.9% of tracked bytes). Should older `to_install/archive/BeyondStats-f*` directories be pruned from git (relying on GitHub Releases for historical downloads, keeping only `to_install/live/` and `to_install/to_syslog/` in git) and `docs/repomix-output.xml` generated on demand rather than committed every release?
4. **Vendored `sdk/` (`AUD-624`):** Should `Makefile`, `CMakeLists.txt`, and `syslog/CMakeLists.txt` be wired to a pruned `sdk/` (removing broken symlinks, `example/`, `.github/` — after verifying PocketBook SDK-B288 redistribution terms), or should `sdk/` be deleted in favor of `make sdk` into `third_party/`?
5. **`LICENSE` AI attribution block (`AUD-641`):** Approve moving `LICENSE:24-33` (and removing third-party `(c)` claims) into `README.md` or `NOTICE` so `LICENSE` remains pure SPDX `MIT`?

---

## What Was NOT or Could NOT Be Verified

- **Host compiled test & sanitizer suites (`make test`, `make test-asan`, `make fuzz-smoke`):** Not executed in this audit pass because they write compiled binaries under `build/` and `build-asan/` inside the project tree, which violates Prime Directive #1/#2 (strict read-only outside `audit/`). Must be run by the executing agent after every work package in `RESOLUTION_PLAN_6.md`.
- **ARM cross-compilation (`make qt`, `make hardfp`, `syslog/CMakeLists.txt`) and package build (`make package`):** Not executed for the same read-only reason (`build-qt/`, `build-hardfp/`, `build-package/`).
- **On-device PocketBook hardware behavior:** Live Qt 6.8.2 QML rendering (`com.pocketbook.controls`, accessibility `FontStyles.fontScale`), InkView rendering/touch/rotation across `600×800`..`1264×1680`, real CPU-suspend `CLOCK_BOOTTIME` vs `CLOCK_MONOTONIC` wakeup profiles (including `AUD-610` firmware wakeup frequency), `taskmgr.app` `EVT_CONFIGCHANGED` lock-screen refresh, and live Wi-Fi `QuickDownloadExt3` checks against GitHub Releases.
- **`shellcheck` & `qmllint`:** Neither tool is installed on the host (`AUD-642`).
- **Verified Clean in Read-Only Mode:** `sh tools/check.sh` (9/9 tripwires + `tools/check_hardfp_symbols.sh`), `sh -n` on all 4 shell scripts, strict `cc -fsyntax-only -Wall -Wextra -Werror` on `inkview/main.c` and `syslog/{telemetry,test_telemetry,inkview_main}.c`, `SHA256SUMS`/`SCRIPTS.SHA256`/ZIP integrity on `to_install/{live,to_syslog}/`, zero telemetry strings and zero German UI strings in `to_install/live/` ARM binaries, and zero personal usernames/local paths across tracked files and `audit/`.
