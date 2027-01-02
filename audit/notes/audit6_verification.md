# BeyondStats — Audit 6 Independent Verification & Master Findings Ledger

**Verifier:** `audit-verifier` (AUDITOR-0 Independent Verifier & False-Positive Killer, read-only on codebase)  
**Date:** 2027-01-02  
**Audited State:** `HEAD` = `5dfa1063115d9057223455af315267af8eb9a6c1` (`main`, commit 201) + uncommitted working-tree diff (`src/daemon.c`, `src/stats_model.c`, `syslog/daemon.c`, `syslog/device_logs/README.md`, `test/test_daemon.c`, `test/test_stats_model.c`, and untracked `syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl`).  
**Prior Audit Baseline:** `audit/AUDIT_REPORT_5.md` (`eccbfe9`, commit 80, 2026-12-23) & `audit/AUDIT_5_CLOSURE.md` (`d534efe` / `BeyondStats-f90`).  
**Overall Verdict:** **NOT SHIPPABLE AS-IS** — 5 verified HIGH bugs (`AUD-601`..`AUD-605`, including silent post-UI tracking loss confirmed in live PB619 `run-09` logs, InkView background `EVT_REPAINT` active-flag leak, buffered midnight/post-break row-adoption regression, suspend-frozen `CLOCK_MONOTONIC` lock-screen throttle, and `CalendarTab.qml` missing `sourceSize` OOM hazard) plus uncommitted Run 9 fixes must be resolved and freshly packaged before releasing.

---

## 1. Verification Audit Trail (False Positives, Corrections & Deduplication)

All 43 raw findings across `audit6_build_deps_packaging.md` (10), `audit6_core_daemon_db.md` (19), and `audit6_ui_frontends.md` (14) plus all 5 updated living reference files (`audit/00_project_understanding.md` .. `audit/04_dependencies.md`) were independently verified directly against source files:

- **Living Reference Files (`00`..`04`):** Verified factually accurate against `HEAD` + uncommitted working tree and **100% privacy-clean** (zero personal usernames or host filesystem paths).
- **Dropped Non-Defect (1):**
  - `CORE-19` (`syslog/` build isolation & device-log privacy posture verified clean) — dropped from the defect ledger because nothing is broken; preserved under **Verified Clean Observations** below.
- **Factually Corrected & Recalibrated (2):**
  - `CORE-11` (`stbi_load_from_memory()` pixel-dimension cap) — `core-auditor` claimed `stb_image` uses its default `STBI_MAX_DIMENSIONS = 1 << 24` allowing `16,000 × 16,000` PNGs. Direct inspection of `vendor/stb_impl.c:8` proves `#define STBI_MAX_DIMENSIONS 8192` is **already defined**. However, an `8192 × 8192` 4-channel RGBA PNG still passes that cap and spikes `~256–320 MiB` peak RAM on 256–512 MiB PocketBook hardware, so the finding is **retained, factually corrected, and downgraded MEDIUM → LOW** (`AUD-629`).
  - `AUD-BDP-08` (`Makefile` `deploy` target) — sub-claim that `mkdir -p` could silently create `/Volumes/PB710/...` when unmounted was **dropped as inaccurate** because `Makefile:221` executes `cp ... "$(DEVICE)/applications/BeyondStats.app"` *before* `mkdir -p` and fails immediately if `$(DEVICE)/applications` does not exist. Stale `.gitattributes` / `.gitignore` rules and unverified `deploy` checksums remain **CONFIRMED** (`AUD-640`).
- **Deduplicated Overlaps (2 sub-items merged):**
  - `CORE-14`'s missing `Makefile` wiring for `syslog/test_telemetry.c` merged into `AUD-625` (`AUD-BDP-02`), and its stale `syslog/README.md:5` citation merged into `AUD-627` (`AUD-BDP-04`); `CORE-14`'s 3 unique C-code defects in `syslog/telemetry.c` remain as `AUD-633`.
- **Cross-Cutting Additions Verified by Verifier:**
  - Verified that InkView UI defects (`AUD-602`, `AUD-615`, `AUD-616`, `AUD-617`, `AUD-618`, `AUD-619`, `AUD-620`, `AUD-621`, `AUD-623`) are duplicated in `syslog/inkview_main.c` and Qt `StatsBridge` defects (`AUD-602`, `AUD-620`, `AUD-621`) are duplicated in `syslog/stats_bridge.cpp`; both mirror paths are listed explicitly in `Location` so Phase 4 fixes do not leave `syslog/` diverged.
  - Verified that `tools/check.sh:29`'s `CLOCK_BOOTTIME` tripwire only greps `src/daemon.c`, which allowed `src/lockscreen.c` to regress onto `CLOCK_MONOTONIC` (`AUD-604`) and left `syslog/daemon.c` unchecked (`AUD-625`).

### Verified Clean Observations (Not Logged as Defects)
- **`syslog/` Isolation & Privacy (`CORE-19`):** `grep -rn "BEYONDSTATS_SYSLOG\|telemetry\.h" src/ qt/ inkview/ Makefile CMakeLists.txt packaging/ tools/` returns 0 hits; live `to_install/live/BeyondStats-f198` ARM binaries contain zero telemetry or German UI strings; zero credentials, tokens, personal usernames, or host desktop paths exist anywhere in tracked source, docs, `syslog/device_logs/`, or `audit/`.
- **English-Only UI Removal:** Zero German strings remain in `src/`, `inkview/`, `qt/`, or `to_install/live/` binaries.
- **Read-Only Checks Passed:** `sh tools/check.sh` (9/9 tripwires + `tools/check_hardfp_symbols.sh`), `sh -n` on all 4 scripts, strict `-fsyntax-only -Wall -Wextra -Werror` on `inkview/main.c` and `syslog/{telemetry,test_telemetry,inkview_main}.c`, and `SHA256SUMS`/`SCRIPTS.SHA256`/ZIP checks on `to_install/{live,to_syslog}/`.

---

## 2. Verified Audit-5 Findings Delta Matrix (`eccbfe9` → `5dfa106` + Working Tree)

| Prior ID | Audit-5 Severity | Original Location | Audit-6 Status | Direct Codebase Evidence (Verified 2027-01-02) |
|---|---|---|---|---|
| `AUD-301` | HIGH | `src/tracker.c:876-925, 966-979` | **REGRESSED / INCOMPLETE → `AUD-603`** | `find_latest_session_row()` and `write_current()` rollback fixed flushed `explorer-3.db` sessions (`63ad250`), **but** subsequent buffered `tracker_note_activity()` rows (`start_time > s->position_ts`) are missed by `WHERE start_time <= s->position_ts` (`src/tracker.c:575, 995`), re-adopting Day-1/pre-break rows after daemon restart or UI switch (`AUD-603`). |
| `AUD-302` | HIGH | `qt/src/stats_bridge.cpp:145-149, 434-447`, `src/updater.c:351-357, 418-436, 659` | **RESOLVED** | `NetDisconnect`/`reconnect_network` removed (`tools/check.sh` tripwire verified); single `CHECK_TIMEOUT_SECS = 10` (`src/updater.c:37, 464`); main-thread `bs_update_network_connected()` (`qt/src/stats_bridge.cpp:471`), worker receives `BS_UPDATE_CONNECT_NONE` (`489`), `~StatsBridge()` waits `12000 ms` (`180-183`). |
| `AUD-303` | MEDIUM | `to_install/live/BUILD_INFO.txt:1-6`, `Makefile:170, 191` | **NAMING RESOLVED; FRESHNESS REOPENED → `AUD-626`** | Hyphen scheme `BeyondStats-fXY` is unified everywhere (`Makefile:198, 216`, `to_install/live/BUILD_INFO.txt` = `BeyondStats-f198`, `to_install/archive/`). However, uncommitted Run 9 fixes in the working tree are not yet committed or packaged into `to_install/{live,to_syslog}/` (`AUD-626`). |
| `AUD-304` | MEDIUM | `src/stats_model.c`, `src/stats_db.c` | **RESOLVED** *(new query drifts logged as `AUD-606`, `AUD-607`)* | `recovered = 0` and `<= date('now','localtime')` are uniformly applied across `src/stats_db.c` (`100-143, 190-200, 276-290, 322-330, 366-371`) and `src/stats_model.c` (`2359-2380, 2517-2520, 2606-2624, 2702-2705, 2837-2841`). New post-f90 metric divergences (`lifetime_hours` vs `year_seconds` and per-row `> 10 s` Read Today) are tracked as `AUD-606` and `AUD-607`. |
| `AUD-305` | MEDIUM | `qt/qml/main.qml:208, 706-741`, `inkview/main.c:1338-1341, 1365-1409` | **RESOLVED** *(residual compact clamp edge case in `AUD-623`)* | Both UIs use `"Book details"` header (`qt/qml/main.qml:197, 235`, `inkview/main.c:1760`) and show full title once in the body with dynamic InkView height. Unclipped stat lines when compact/landscape height clamps are tracked under `AUD-623`. |
| `AUD-306` | MEDIUM | `src/daemon.c:171-187, 446-455, 544-550`, `test/test_daemon.c` | **RESOLVED** | 10×50 ms `acquire_pidfile()` retry loop present in `src/daemon.c:800-805` and `syslog/daemon.c:870-875`; live `/proc/<pid>/exe` upgraded-daemon handoff test present at `test/test_daemon.c:304`. |
| `AUD-307` | LOW | `packaging/activate-release`, `src/updater.c`, UIs, `stats_model.c`, `bs_validate.c` | **RESOLVED** *(minor new leftovers in `AUD-637`, `AUD-640`)* | `packaging/activate-release`, release-notes dialogs, `bs_load_year_books()`, and `bs_valid_relative_filename()` deleted. Residual `.gitattributes` rules (`AUD-640`) and dead `updateDetail` / QRC BMPs (`AUD-637`) tracked separately. |
| `AUD-106` | LOW | `Makefile:117-132`, `test/fuzz/fuzz_smoke.c`, `tools/check.sh` | **PARTIALLY RESOLVED / STILL OPEN (NARROWED) → `AUD-642`** | Cover-parser (`bs_fuzz_cover_parsers`) and lock-screen (`bs_fuzz_lockscreen_render`) mutation fuzzing added to `test/fuzz/fuzz_smoke.c:101, 124` and `make check` (`Makefile:160-161`). `shellcheck` and `qmllint` remain absent (`AUD-642`). |
| `AUD-111` | INFO | `to_install/live/`, `to_install/archive/` | **ESCALATED (INFO → MEDIUM) → `AUD-628`** | Tracked prebuilt binaries under `to_install/` grew 8× in 9 days from ~24 MiB to **191.91 MiB** (91.9% of the 208.80 MiB tracked repo), plus 26-churn `docs/repomix-output.xml` (`AUD-628`). |

---

## 3. Recommended Health Scorecard (0–10)

| Area | Audit 5 | Audit 6 | One-Line Justification |
|---|---:|---:|---|
| **Build & Reproducibility** | 8/10 | **6/10** | Pinned softfp/hardfp Docker builds remain solid, but committed `sdk/` (1.80 MiB + 2 broken symlinks) is unwired from every build file (`AUD-624`), `syslog/` has no `Makefile`/hardfp recipe (`AUD-625`), `hardfp` omits `-w` on vendor files (`AUD-639`), and working-tree Run 9 fixes lag `to_install/live/` (`AUD-626`). |
| **Security** | 9/10 | **8/10** | Zero secrets, check-only 10 s in-memory HTTPS updater (`<= 1 MiB`), and clean `syslog/` isolation; minor hardening debt in 8192×8192 RGBA peak RAM (`AUD-629`), `stb_truetype` user-font fallback (`AUD-641`), ZIP64 ratio wrap (`AUD-631`), and `sdk/` proprietary binary licensing (`AUD-624`). |
| **Correctness** | 7/10 | **5/10** | Four high-impact runtime bugs: post-UI infinite `poll(-1)` sleep (`AUD-601`), InkView `EVT_REPAINT` background active-flag leak (`AUD-602`), buffered `tracker_observe(fresh)` row-adoption regression (`AUD-603`), and suspend-frozen `CLOCK_MONOTONIC` lock-screen throttle (`AUD-604`), plus Streak `yearHours > lifetimeHours` (`AUD-606`). |
| **Architecture & Maintainability** | 7/10 | **5/10** | Three god modules (`inkview/main.c` 3,072 L, `src/stats_model.c` 2,932 L, `src/lockscreen.c` 1,758 L) plus 5,380 lines of whole-file duplication in `syslog/` (`AUD-625`); `"Streak"` tab displays zero streak metrics while computing 6 unused fields (`AUD-622`); mixed compile-time vs runtime install root (`AUD-638`). |
| **Data & Persistence** | 8/10 | **7/10** | TRUNCATE journal, 5 s busy timeout, RO UI open, coupled legacy migration, and `recovered = 0` / `<= today` guards hold up, but buffered restart row adoption (`AUD-603`), per-row `> 10 s` Read Today mismatch (`AUD-607`), unlocked `lockscreen.cfg` RMW (`AUD-612`), and ignored `tracker_flush()` errors (`AUD-630`) introduce subtle loss/drift. |
| **Performance** | 9/10 | **6/10** | `inotify` + `pidfd` deep-sleep architecture is lean, but `CalendarTab.qml` omitting `sourceSize` risks OOM on 31 full-res covers (`AUD-605`), `force=1` double-renders 2.33 MB BMPs (`AUD-611`), `resolve_cover()` runs O(N×M) library scans (`AUD-614`), `CompletedTab.qml` uses unvirtualized `Repeater` (`AUD-615`), and InkView flashes `FullUpdate()` on every tap (`AUD-635`). |
| **DevEx & Operations** | 8/10 | **6/10** | `make check` runs 9 tripwires + 10 ASan/UBSan suites + cover/lockscreen fuzz smoke, but `to_install/` ballooned 8× to 191.91 MiB (`AUD-628`), `syslog/` is excluded from `make check`/`check.sh` (`AUD-625`), docs/screenshots drifted across 5 files (`AUD-627`), `test_daemon.c` lacks a clock seam (`AUD-632`), and `shellcheck`/`qmllint` are absent (`AUD-642`). |

---

## 4. Top 5 Systemic Root Causes

1. **Incomplete process/clock state-machine guards after adding background UI suppression and buffered tracking (`AUD-601`, `AUD-602`, `AUD-603`, `AUD-604`, `AUD-609`, `AUD-610`):** Reactive patches for phantom reading (`UI_ACTIVE_FILE`, `tracker_note_activity()`, awake-CPU heuristic, `lockscreen.c` throttle) broke round-trip invariants (no wakeup on UI exit, `EVT_REPAINT` re-activating in background, `max_ts = s->position_ts` hiding buffered rows, `CLOCK_MONOTONIC` freezing during PocketBook suspend) because `test_daemon.c` lacks a clock seam and round-trip resume tests (`AUD-632`).
2. **Whole-file copy-paste duplication in `syslog/` with zero `Makefile` / `check.sh` coverage (`AUD-625`, `AUD-633`, plus mirrored fixes across `AUD-601`..`AUD-623`):** Maintaining 5,380 duplicated lines across `syslog/{daemon.c,inkview_main.c,stats_bridge.cpp}` outside `make check` and `tools/check.sh` doubles fix surface area, leaves hardfp syslog unscripted, and invites silent diagnostic-vs-live drift.
3. **Rapid visual/metric redesigns across 121 commits in 9 days without cross-view or cross-resolution contracts (`AUD-606`, `AUD-607`, `AUD-616`, `AUD-617`, `AUD-618`, `AUD-619`, `AUD-622`, `AUD-623`, `AUD-627`):** Successive single-screen edits removed both streak readouts from the `"Streak"` tab, added `lifetime_hours` without aligning `year_seconds`/`month_seconds`, patched `> 10 s` per row in 2 of 8 SQL queries, shrunk InkView text rects below font em-size, broke InkView Overview touch hit-targets, and left docs/screenshots out of date.
4. **Main-thread / full-resolution / uncached media & lock-screen work on constrained e-ink hardware (`AUD-605`, `AUD-611`, `AUD-614`, `AUD-615`, `AUD-620`, `AUD-629`):** Omitting `sourceSize` on 31 Calendar covers, conflating throttle-bypass with signature-bypass on 2.33 MB BMP renders, O(N×M) full-library cover scans, N+1 completed queries, and unvirtualized `Repeater` shelves push RAM/CPU/flash overhead far beyond what 256–512 MiB PocketBook SoCs tolerate cleanly.
5. **Ad-hoc artifact & SDK management inside git (`AUD-624`, `AUD-626`, `AUD-628`, `AUD-639`, `AUD-640`, `AUD-641`):** Archiving every unpacked + zipped ARM release in git pushed `to_install/` to 191.91 MiB (91.9% of repo), committing `sdk/` left it unwired with 2 broken symlinks and unreviewed proprietary `.so`/`.a` binaries, and `LICENSE` received non-standard third-party `(c)` attributions.

---

## 5. Verified Findings Summary Table

| Severity | Count | Categories Covered | Verified IDs |
|---|---:|---|---|
| **CRITICAL** | 0 | — | — |
| **HIGH** | 5 | B, E, F, H | `AUD-601`..`AUD-605` |
| **MEDIUM** | 23 | A, B, D, E, F, G, H | `AUD-606`..`AUD-628` |
| **LOW** | 14 | A, B, C, D, E, F, G, H | `AUD-629`..`AUD-642` |
| **INFO** | 0 | — | *(1 clean observation moved out of defect ledger)* |
| **Total** | **42** | **A–H** | 1 regressed (`AUD-603`), 2 carried/reopened (`AUD-626`, `AUD-628`, `AUD-642`), 38 new |

### Source-Note → Final ID Cross-Reference
- **Core (`CORE-01`..`CORE-18`):** `01→601`, `02→603`, `03→604`, `04→606`, `05→607`, `06→609`, `07→610`, `08→611`, `09→612`, `10→613`, `11→629` (corrected & downgraded), `12→608`, `13→614`, `14→633` (deduped w/ `625`/`627`), `15→630`, `16→631`, `17→632`, `18→634`, `19→dropped (clean note)`.
- **UI (`UI-01`..`UI-14`):** `01→602`, `02→605`, `03→616`, `04→617`, `05→618`, `06→619`, `07→620`, `08→621`, `09→622`, `10→615`, `11→623`, `12→635`, `13→636`, `14→637`.
- **Build/Deps/Pkg (`AUD-BDP-01`..`10`):** `01→624`, `02→625`, `03→626`, `04→627`, `05→628`, `06→638`, `07→639`, `08→640` (sub-claim trimmed), `09→641`, `10→642`.

---

## 6. Verified Master Findings Ledger (CRITICAL → INFO)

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
// src/daemon.c:1121-1143
was_active = 0;
...
if (wfd < 0) {
    timeout_ms = poll_secs * 1000;
} else if (!was_active || (t.session_broken && !has_reader_proc)) {
    timeout_ms = -1;
}
```
Live PB619 trace (`syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl`): `ui_exit` at `13:19:50` followed by `poll(-1)` sleeping 235 s until an unrelated `explorer-3.db` `inotify_db` write at `13:23:32` (`"was_active":false`).
 - **What's wrong:** When the user switches from `eink-reader.app` to BeyondStats UI, `beyondstats_ui_active()` forces `reader_pid = 0`, which flushes, clears `was_active = 0`, closes `pidfd`, resets `has_reader_cpu`/`has_reader_vcsw`, and puts the daemon into `poll(..., -1)` watching only `sig_pipe[0]` and `explorer-3/`. When the user closes BeyondStats UI (`bs_ui_set_active(0)` unlinks `/tmp/beyondstats-ui.active`) and returns to the already-resident `eink-reader.app`, nothing wakes the daemon; because `eink-reader` buffers page turns in RAM until close, the daemon remains asleep for the entire resumed sitting.
 - **Impact:** Checking BeyondStats mid-book and returning to reading silently blinds the daemon and drops all subsequent reading time (and potentially final page/completion sync if `eink-reader` exits during debounce).
 - **Root cause / vibe-code pattern:** `27b67e2` suppressed `reader_pid` while `beyondstats_ui_active() == 1` without adding a wakeup mechanism (e.g., `pidfd`/signal/poll while UI is active) when `UI_ACTIVE_FILE` clears; `test/test_daemon.c:654-656` removed `MOCK_READER_PID` immediately after `bs_ui_set_active(0)`.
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
```
```cpp
// qt/src/stats_bridge.cpp:119, 157-158 (identical in syslog/stats_bridge.cpp:120)
bs_ui_set_active(1);
...
if (qGuiApp->applicationState() == Qt::ApplicationActive)
    inversionTimer_->start(2000);
```
 - **What's wrong:** (1) Grouping `EVT_REPAINT` with `EVT_SHOW`/`EVT_FOREGROUND` lets any background repaint (e.g., `taskmgr` thumbnail refresh or unlock repaint) set `app.ui_visible = 1`, rewrite `/tmp/beyondstats-ui.active` with InkView's live PID, run `FullUpdate()`, and re-arm the 2 s timer while hidden. (2) `EVT_HIDE`/`EVT_BACKGROUND` never cancels `automatic_update`, and `check_for_updates()` (`2422`) ignores `app.ui_visible`, allowing `ShowHourglass()`/`Dialog()` over the reader. (3) `StatsBridge`'s constructor writes `bs_ui_set_active(1)` unconditionally before `ApplicationActive`; if the window starts inactive, `applicationStateChanged` never clears it until exit.
 - **Impact:** A background `EVT_REPAINT` permanently suppresses all `eink-reader` tracking and drains battery via 2 s timers until InkView is exited.
 - **Root cause / vibe-code pattern:** `27b67e2` dropped `bs_ui_set_active(1)` into existing `EVT_SHOW || EVT_FOREGROUND || EVT_REPAINT` and constructor blocks without separating repaint from foreground activation.
 - **Related findings:** `AUD-601`, `AUD-609`, `AUD-635`

---

### [ID: AUD-603] `tracker_observe(fresh)` caps `find_latest_session_row()` at `max_ts = s->position_ts`, missing buffered midnight-split and post-break rows after daemon restart or UI switch
 - **Severity:** HIGH
 - **Confidence:** CONFIRMED
 - **Category:** B, E — Correctness & Data Integrity *(Audit-5 `AUD-301` REGRESSED/INCOMPLETE)*
 - **Location:** `src/tracker.c:560-592, 995-1024`
 - **Evidence:**
```c
// src/tracker.c:569-579
"SELECT start_time, end_time, active_seconds"
" FROM sessions"
" WHERE book_id=?1 AND start_time>=?2 AND start_time<=?3"
" ORDER BY start_time DESC LIMIT 1"
// src/tracker.c:995-1009
int lat_rc = find_latest_session_row(t, s->bookid, s->opentime,
                                     s->position_ts, &lat_start,
                                     &lat_end, &lat_active);
```
 - **What's wrong:** During buffered `eink-reader` sessions (`tracker_note_activity()`), `explorer-3.db` keeps `s->opentime` and `s->position_ts` frozen at open time (e.g., `23:50`), while `beyondstats.db` inserts newer rows at local midnight (`00:00`) or post-break `wall_now > s->position_ts`. After `tracker_clear_active()` (UI launch or daemon restart), `tracker_observe(fresh)` queries `start_time <= s->position_ts`, **skipping** Day-2 and post-break rows and re-adopting Day-1 (`85800..86399`). On the next buffered tick within 5 min of midnight, `write_current()` re-splits Day-1 across midnight, either clamping and dropping ~77% of new Day-2 reading or shifting Day-2 reading into Yesterday.
 - **Impact:** Opening BeyondStats UI or restarting the daemon during a buffered late-night or post-break sitting silently loses or misattributes reading time across calendar days.
 - **Root cause / vibe-code pattern:** `AUD-301` (`63ad250`) assumed `explorer-3.db`'s `position_ts` advances with persisted rows; buffered `tracker_note_activity()` (`3a0ad40`) broke that invariant without widening `max_ts` (e.g., `max(s->position_ts, time(NULL))`).
 - **Related findings:** `AUD-601`, `AUD-630`, `AUD-632`

---

### [ID: AUD-604] Lock-screen 15-minute throttle uses `CLOCK_MONOTONIC` (which freezes during PocketBook CPU suspend), suppressing periodic updates for hours or days
 - **Severity:** HIGH
 - **Confidence:** CONFIRMED
 - **Category:** B, F — Correctness & Hardware Clock Handling
 - **Location:** `src/lockscreen.c:88-94, 1561-1564`, `tools/check.sh:29`
 - **Evidence:**
```c
// src/lockscreen.c:88-94, 1561-1564
static int64_t mono_seconds(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0)
        return (int64_t)ts.tv_sec;
    return (int64_t)time(NULL);
}
...
if (!force && has_last_sig && last_sync_mono > 0
    && (now_mono - last_sync_mono) < LOCKSCREEN_MIN_THROTTLE_SEC)
    return 0;
```
 - **What's wrong:** PocketBook firmware suspends the CPU between page turns (~95% suspended while reading, 99.96% overnight), halting `CLOCK_MONOTONIC`. Accumulating `LOCKSCREEN_MIN_THROTTLE_SEC = 900` awake seconds takes 3–5+ hours of active reading (and overnight sleep advances it by ~0 s), suppressing every `force = 0` `bs_lockscreen_sync()` call from `daemon.c`.
 - **Impact:** Users leaving a book open across sittings or overnight see hours-old (or yesterday's) progress, `Read today`, `Time read`, and `Time left` on the lock screen until explicitly closing or switching books.
 - **Root cause / vibe-code pattern:** Copied `CLOCK_MONOTONIC` helper instead of `CLOCK_BOOTTIME` (previously fixed in `src/daemon.c`, while `tools/check.sh:29` only greps `src/daemon.c`).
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
    anchors.fill: parent
    source: coverUrl !== ""
            ? (stats.inverted ? "image://inverted-cover/" + encodeURIComponent(coverUrl) : coverUrl)
            : ""
    visible: coverUrl !== "" && status === Image.Ready
    fillMode: Image.PreserveAspectFit
}
```
 - **What's wrong:** Every other QML cover (`OverviewTab.qml:176`, `CompletedTab.qml:139`, `main.qml:581, 637`) sets `sourceSize: Qt.size(Math.ceil(width), Math.ceil(height))` so Qt decodes at thumbnail size and `InvertedCoverProvider::requestImage()` downscales before `invertPixels()`. `CalendarTab.qml` omits `sourceSize`.
 - **Impact:** A month with up to 31 distinct books decodes every cover at full native resolution (often 6–10 MB RGBA each → 100–250 MB RAM on 512 MB PocketBooks) and runs full-resolution CPU pixel inversion in dark mode, risking severe lag or OOM kills.
 - **Root cause / vibe-code pattern:** `sourceSize` was added incrementally to other QML cover components while `CalendarTab.qml` was overlooked.
 - **Related findings:** `AUD-615`

---

### [ID: AUD-606] Streak `year_seconds` and `month_seconds` include estimated `prior_seconds` while `lifetime_hours` excludes them, displaying monthly/yearly hours greater than lifetime hours
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** B, H — Correctness & Product Integrity
 - **Location:** `src/stats_model.c:2638-2652`, `qt/qml/StreakTab.qml:343-359`, `inkview/main.c:1276-1285`, `test/test_stats_model.c:442-444`
 - **Evidence:**
```c
// src/stats_model.c:2639-2645
stats_overall(context->stats, &overall);
out->lifetime_hours = overall.total_hours;
int alloc_rc = add_finished_book_hour_allocation(..., &out->year_seconds, &month_seconds, error);
// test/test_stats_model.c:442-444
assert(year.year_seconds == 6600);                                   /* 1.83 h */
assert(year.lifetime_hours > 0.199 && year.lifetime_hours < 0.201);  /* 0.20 h! */
```
 - **What's wrong:** `bs_load_year()` sets `lifetime_hours = overall.total_hours` (strictly measured sessions), then adds `prior_seconds` estimates for pre-tracking pages of completed books to `year_seconds` and `month_seconds`. Both UIs display all three side-by-side in the 6-KPI grid.
 - **Impact:** Contradictory Streak metrics (e.g., `Hours read this year: 18.4`, `Lifetime reading hours: 6.2`), undermining user trust.
 - **Root cause / vibe-code pattern:** `8a6a8ec` wired `overall.total_hours` into `bs_year` without aligning it with `add_finished_book_hour_allocation()`.
 - **Related findings:** `AUD-607`, `AUD-608`

---

### [ID: AUD-607] Per-row `active_seconds > 10` filter on `Read Today` creates cross-view contradictions and drops short/split segments of real sessions
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** B, E — Correctness & Query Consistency
 - **Location:** `src/stats_db.c:100-103, 132-135, 277-279, 324-326`, `src/stats_model.c:2517-2520, 2606-2633, 2701-2718, 2834-2844`
 - **Evidence:**
```c
// src/stats_db.c:132-135 (and per-book at 324-326)
o->today_secs = (int)q_double(db,
    "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
    " WHERE recovered = 0 AND active_seconds > 10"
    " AND date(end_time,'unixepoch','localtime') = date('now','localtime')");
```
 - **What's wrong:** `today_secs` and per-book `today_seconds` filter raw individual rows by `active_seconds > 10`, whereas `total_hours`/`year_seconds`/`month_seconds` sum all `> 0` rows and Streak/Calendar/`bs_load_daily_series()` group by day `HAVING SUM(active_seconds) >= 60`. Short midnight-split tails (`<= 10 s`) or multiple `<= 10 s` rows summing to `>= 60 s` appear on Calendar/Streak/7-day chart while Overview and Lock Screen show `0m`.
 - **Impact:** Cross-tab daily total disagreements whenever short or midnight-split rows exist today.
 - **Root cause / vibe-code pattern:** `27b67e2` patched `active_seconds > 10` inline into only two SQL queries rather than using a unified logical-session or daily-sum contract.
 - **Related findings:** `AUD-606`, `AUD-613`, `AUD-636`

---

### [ID: AUD-608] Uncommitted `< 3` tracked-page pace fallback omits completed books, and `left_seconds` lacks `isfinite()` / `INT64_MAX` guards
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** B — Correctness & Numerical Safety
 - **Location:** `src/stats_model.c:2170-2179, 2431-2439`
 - **Evidence:**
```c
// src/stats_model.c:2170-2178
double estimate_ppm = pages_per_minute;
if (!completed && tracked_pages < 3 && fallback_pages_per_min > 0.0)
    estimate_ppm = fallback_pages_per_min;
...
if (estimate_ppm > 0 && npage > cpage && !completed)
    out->left_seconds = (int64_t)((npage - cpage) / estimate_ppm * 60.0);
```
 - **What's wrong:** (1) `left_seconds` casts `(double)` directly to `int64_t` without `isfinite()` or `>= (double)INT64_MAX` saturation (unlike `estimate_prior_seconds()` at `2124-2128`), risking float-to-int UB on tiny `estimate_ppm`. (2) Restricting `tracked_pages < 3` to `!completed` allows completed books with 1–2 slow tracked pages in `enrich_book()` (`2171`) and `add_finished_book_hour_allocation()` (`2433-2438`) to extrapolate hundreds of bogus `prior_seconds`.
 - **Impact:** Inflated Completed/Streak hours for books finished with 1–2 slow tracked pages; theoretical float-to-int UB.
 - **Root cause / vibe-code pattern:** Narrowly patched the Run 9 in-progress ETA symptom without applying the same `< 3`-page guard to `completed == 1` or reusing `estimate_prior_seconds()`'s clamping helper.
 - **Related findings:** `AUD-606`

---

### [ID: AUD-609] `bs_ui_set_active(1)` vs `beyondstats_ui_active()` has a truncation-unlink race and unverified PID-reuse hazard
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** B — Concurrency & Process Validation
 - **Location:** `src/daemon.c:169-204`, `syslog/daemon.c:170-205`
 - **Evidence:**
```c
// src/daemon.c:175-184, 223-230
int fd = open(UI_ACTIVE_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);
...
int ok = (fscanf(f, "%ld", &pid) == 1);
if (!ok || pid <= 0 || pid > 2147483647L) { unlink(UI_ACTIVE_FILE); return 0; }
if (kill((pid_t)pid, 0) == 0 || errno == EPERM) return 1;
```
 - **What's wrong:** (1) Opening `UI_ACTIVE_FILE` with `O_TRUNC` creates a race window where `beyondstats_ui_active()` reads EOF and unlinks the file, disabling the guard for the entire UI session; atomic temp+`rename()` eliminates this. (2) Unlike `daemon_pid_matches()`, `beyondstats_ui_active()` never checks `/proc/<pid>/cmdline`, so an OOM/`SIGKILL`'d UI whose PID is reused permanently disables tracking until reboot.
 - **Impact:** Either phantom reading during UI use (truncation race) or permanent tracking blackout after unclean UI exit + PID reuse.
 - **Root cause / vibe-code pattern:** Quick `/tmp` flag file added in `27b67e2` without reusing atomic write+rename and `/proc/<pid>/cmdline` validation already used elsewhere in `daemon.c`.
 - **Related findings:** `AUD-601`, `AUD-602`

---

### [ID: AUD-610] Uncommitted `susp_dt > 3 && awake_dt <= 12` CPU-activity bypass can falsely credit locked standby time on short firmware wakeups and has signed overflow UB
 - **Severity:** MEDIUM
 - **Confidence:** LIKELY *(code path & signed overflow UB CONFIRMED; hardware false-credit frequency depends on firmware wakeup profile)*
 - **Category:** B — Correctness & Untested Edge Case
 - **Location:** `src/daemon.c:910-928, 1069-1078`, `syslog/daemon.c:1001-1015, 1252-1261`
 - **Evidence:**
```c
// src/daemon.c:925-928
if ((int64_t)cpu_delta * 3 >= awake_dt
    || (susp_dt > 3 && awake_dt <= 12)) {
    cpu_active = 1;
}
```
 - **What's wrong:** (1) When `!t.session_broken` (locked `< 300 s`), any background RTC/Wi-Fi/battery wakeup (`susp_dt > 3`, `awake_dt <= 12`) with 1 `eink-reader` jiffy sets `cpu_active = 1`, crediting up to 299 s of locked suspend time and resetting `last_activity_mono`. (2) When `t.session_broken`, `wake_housekeeping` (`1069-1072`) only filters `gap <= 2`, so a 3–12 s locked firmware wakeup with 1 jiffy resumes a phantom session. (3) `(int64_t)cpu_delta * 3` invokes signed overflow UB if `cpu_delta > INT64_MAX / 3` (use `cpu_delta >= (uint64_t)(awake_dt + 2) / 3`). (4) Zero unit tests cover `susp_dt > 3` or `wake_housekeeping`.
 - **Impact:** Potential false standby credit / phantom sessions on short firmware wakeups; non-UB-safe arithmetic.
 - **Root cause / vibe-code pattern:** Reactive Run 9 heuristic without modeling non-reading suspend/thaw wakeups or adding a clock seam to `test_daemon.c`.
 - **Related findings:** `AUD-632`

---

### [ID: AUD-611] `bs_lockscreen_sync(..., force=1, ...)` bypasses signature deduplication, causing duplicate 2.33 MB BMP renders on UI launch / book close
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** F — Performance & Flash Wear
 - **Location:** `src/daemon.c:1119-1120`, `syslog/daemon.c:1296-1297`, `src/lockscreen.c:1625-1635`
 - **Evidence:**
```c
// src/daemon.c:1119-1120
(void)bs_lockscreen_sync(stats_db_path(), t.explorer_path, 1, 1, NULL);
// src/lockscreen.c:1626-1627
if (!force && (sig_matches_mem || sig_matches_cfg) && access(port_path, F_OK) == 0)
```
Live PB619 `run-09` trace: `qt` `ui_launch` renders 2,330,678 bytes (582 ms) at `13:19:30`, and `daemon` `book_close` immediately re-renders the identical 2,330,678 bytes (1,365 ms) at `13:19:32`.
 - **What's wrong:** `force = 1` conflates skipping the 15-minute throttle (`1562`) with skipping the content signature dedup (`1626`). Opening BeyondStats UI while a book is open triggers two back-to-back 2.33 MB BMP renders and two `iv2sh` events within 2 seconds.
 - **Impact:** ~2 s unnecessary CPU spike and ~4.66 MB flash wear per UI open / unchanged book close.
 - **Root cause / vibe-code pattern:** Single boolean `force` parameter overloaded for both throttle bypass and forced content redraw.
 - **Related findings:** `AUD-601`, `AUD-604`, `AUD-613`

---

### [ID: AUD-612] Unlocked concurrent read-modify-write of `lockscreen.cfg` with a shared non-PID `.tmp` path
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** B, E — Concurrency & Persistence
 - **Location:** `src/lockscreen.c:188-254, 1567-1574, 1664-1674`
 - **Evidence:**
```c
// src/lockscreen.c:193, 228-254
int n = snprintf(tmp, sizeof(tmp), "%s.tmp", LOCKSCREEN_CFG_PATH); // no PID!
int bs_lockscreen_set_enabled(int enabled) { ... return write_cfg(&cfg); } // unlocked!
void bs_lockscreen_save_screen_size(int width, int height) { ... (void)write_cfg(&cfg); } // unlocked!
```
 - **What's wrong:** `bs_lockscreen_sync()` and `bs_lockscreen_unload()` hold `acquire_lockscreen_lock()`, but `bs_lockscreen_set_enabled()` and `bs_lockscreen_save_screen_size()` read-modify-write `lockscreen.cfg` without locking, and `write_cfg()` writes to a single shared `lockscreen.cfg.tmp` path.
 - **Impact:** Concurrent UI launch/toggle + daemon sync can truncate `lockscreen.cfg.tmp`, fail `rename()` with `ENOENT`, or clobber `enabled`/`screen_w`/`screen_h` with stale values.
 - **Root cause / vibe-code pattern:** `acquire_lockscreen_lock()` added in `67bbeca` to only two of four `write_cfg()` paths.
 - **Related findings:** `AUD-611`, `AUD-632`

---

### [ID: AUD-613] `lockscreen.c` signature hash disagrees with `format_duration_hm()` for `1..59 s`, leaves stale BMP when last book is finished, and lacks `INT64_MAX` saturation
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** B, H — Correctness & UX Integrity
 - **Location:** `src/lockscreen.c:1099-1119, 1528-1536, 1600-1608`
 - **Evidence:**
```c
// format_duration_hm() renders 0->"0m", 1..59->"< 1m", 60..89->"1m",
// while compute_card_signature() hashes:
int64_t today_min = card->today_seconds > 0 ? (card->today_seconds + 30) / 60 : 0;
// list.count == 0 returns 0 without restoring/removing managed BMP:
if (list.count == 0) { bs_reading_list_free(&list); release_lockscreen_lock(lock_fd); return 0; }
// Unchecked addition:
int64_t total_secs = (top->book_seconds > 0 ? top->book_seconds : 0)
                   + (top->prior_seconds > 0 ? top->prior_seconds : 0);
```
 - **What's wrong:** (1) `0 → 20 s` (`"0m" → "< 1m"`) and `45 → 75 s` (`"< 1m" → "1m"`) hash identically, skipping BMP updates. (2) Finishing the last open book (`list.count == 0`) leaves the finished book permanently frozen on the lock screen. (3) `top->book_seconds + top->prior_seconds` lacks saturation despite `estimate_prior_seconds()` being able to return `INT64_MAX`.
 - **Impact:** Stale lock-screen durations, stale finished book stuck on lock screen, theoretical signed overflow UB.
 - **Root cause / vibe-code pattern:** Signature quantization omitted `format_duration_hm()`'s `< 60` bucket; `list.count == 0` early-return omitted cleanup.
 - **Related findings:** `AUD-604`, `AUD-607`, `AUD-611`

---

### [ID: AUD-614] `resolve_cover()` runs O(N × M) full-library scans on coverless books; `bs_load_completed_books()` has N+1 queries; `bs_lockscreen_sync()` enriches all reading books just to take `books[0]`
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** F — Performance & I/O Efficiency
 - **Location:** `src/stats_model.c:1663-1726, 1967-1972, 2241, 2276-2292, 2747`, `src/lockscreen.c:1591-1606`
 - **Evidence:**
```c
// src/stats_model.c:1667-1677 (inside resolve_cover(), called inside loops)
"SELECT b.id, IFNULL(b.title,''), ... FROM books_impl b JOIN files f ON f.book_id=b.id"
" LEFT JOIN folders fo ON fo.id=f.folder_id ORDER BY f.modification_time DESC,f.storageid ASC"
```
 - **What's wrong:** (1) Every coverless book triggers a full-table JOIN + ORDER BY scan of `explorer-3.db` inside loops in `finished_books()`, `bs_load_reading_books()`, and `bs_load_month()`. (2) `bs_load_completed_books()` executes 4 SQLite queries per completed book via `enrich_finished_book()` (N+1: 800 queries for 200 books). (3) `bs_lockscreen_sync()` loads and enriches all active reading books via `bs_load_reading_books()` only to read `list.books[0]`.
 - **Impact:** Noticeable UI lag on Completed/Calendar tabs and prolonged daemon CPU wakeups on large PocketBook libraries.
 - **Root cause / vibe-code pattern:** Adding fallback scans inside per-item helpers and reusing full-list loaders instead of batching/limiting to `LIMIT 1`.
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
Repeater { model: tab.books ... }
```
```c
// inkview/main.c:423-437
if (cover_cache[i].width == width && cover_cache[i].height == height && strcmp(...) == 0) ...
else if (dot && !strcasecmp(dot, ".png"))
    bitmap = LoadPNG8 ? LoadPNG8(path) : LoadPNGStretch(...);
```
 - **What's wrong:** (1) `dp(600)` is narrower than standard portrait width (`~632 dp`; compare `StreakTab.qml:333` using `dp(650)`), giving Qt6 portrait users 6 cramped columns instead of InkView's 4. (2) Unvirtualized `Repeater` eagerly decodes all 200+ covers on large Completed shelves. (3) `LoadPNG8(path)` returns full native resolution regardless of `(width, height)`, yet the cache keys on `(path, width, height)`, caching up to 3 duplicate full-res copies of the same PNG across tabs.
 - **Impact:** Cramped Qt6 portrait shelf, high RAM/CPU spike on large Completed lists, and wasted InkView cover-cache slots.
 - **Root cause / vibe-code pattern:** Inconsistent breakpoint (`dp(600)` vs `dp(650)`), non-virtualized `Repeater`, and `LoadPNG8` added into a size-keyed JPEG cache.
 - **Related findings:** `AUD-605`, `AUD-636`

---

### [ID: AUD-616] InkView `draw_overview()` places `app.small` (`dp(16)`) and `app.tiny` (`dp(14)`) text inside undersized `dp(14)`–`dp(16)` boxes, clipping or dropping bento/rhythm text
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** H, B — UX & Rendering Correctness
 - **Location:** `inkview/main.c:821, 848-850, 903, 920-922, 929-931, 946, 955-969, 984-986, 2895-2896`, `syslog/inkview_main.c` (same lines +~12)
 - **Evidence:**
```c
// inkview/main.c:2895-2896 vs 946-969
app.tiny = OpenFont(family, dp(14), 1);
app.small = OpenFont(family, dp(16), 1);
...
int lbl_h = dp(14); // strictly smaller than dp(16) font em-size!
set_font(app.small, BLACK);
text(row_x, ry, ..., lbl_h, r_labels[r], ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
```
 - **What's wrong:** `app.small` (`dp(16)`, line height ~19–22 dp) and `app.tiny` (`dp(14)`, line height ~17–18 dp) are drawn inside `dp(14)`–`dp(16)` boxes in the new Overview bottom bento/rhythm cards (all other callers in `inkview/main.c` give `app.small` `dp(24)`–`dp(28)` and `app.tiny` `dp(18)`–`dp(22)`).
 - **Impact:** Descender clipping, bar overlap, or dropped text lines in InkView Overview bottom cards across PocketBook resolutions.
 - **Root cause / vibe-code pattern:** Compacted Overview card rect heights in `8a6a8ec` without checking `OpenFont` pixel heights.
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
readonly property real topH: Math.max(Global.dp(116), height - pad * 2 - Global.dp(6) - botH)
...
height: Math.max(Global.dp(134), parent.height - y - rhythmCard.pad)
```
 - **What's wrong:** (1) In InkView landscape (`app.content_height ≈ 590 dp`), `b_card_y (428..470 dp) + dp(194) = 622..664 dp > 590 dp`; with no scroll/clip, `DrawPanel()` slices off `32..74 dp` of `Lifetime reading`, `Night`, and `Peak:`. (2) In Qt6, `libraryProgressCard` (`topH = dp(116)`, no `clip: true`) spills `"of your books finished"` out of its border, and `rhythmSubCard` (`dp(134)`) overlaps its 4 rows with `rhythmFooter` on landscape screens or 1.4× accessibility `FontStyles.fontScale`.
 - **Impact:** Clipped/overlapping Overview bottom cards in landscape mode or with accessibility large fonts.
 - **Root cause / vibe-code pattern:** Hardcoded portrait-only card minimums (`194`, `116`, `134`) instead of metric-derived heights or InkView scroll/clip support.
 - **Related findings:** `AUD-616`, `AUD-618`, `AUD-623`

---

### [ID: AUD-618] Neither InkView nor Qt6 handles screen rotation (`EVT_ORIENTATION` / dynamic window resize)
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** B, H — Correctness & UX
 - **Location:** `inkview/main.c:2873-2900`, `syslog/inkview_main.c`, `qt/src/main.cpp:73, 94-96`, `qt/qml/main.qml:10-11`
 - **Evidence:**
```c
// inkview/main.c:2882-2885 (EVT_INIT only; EVT_ORIENTATION unhandled)
app.width = ScreenWidth(); app.height = ScreenHeight(); app.content_height = app.height - PanelHeight();
```
```qml
// qt/qml/main.qml:10-11 (static C++ context integers)
width: screenW; height: screenH - panelH
```
 - **What's wrong:** Both UIs capture screen dimensions once at startup and ignore rotation/resize events (InkView never handles `EVT_ORIENTATION`, never reloads fonts/invalidates `cover_cache`; Qt6 binds `Window` size to static ints).
 - **Impact:** Rotating the PocketBook while BeyondStats is open clips the UI and misaligns all touch hit-targets.
 - **Root cause / vibe-code pattern:** Startup-only dimension capture with no orientation handler.
 - **Related findings:** `AUD-617`

---

### [ID: AUD-619] InkView Overview touch hit-target (`dp(165)`) drifted from drawn cover height (`dp(132)`); page dots untappable in InkView and tiny (`8×8 dp`) in Qt6; Qt6 lacks hardware-key navigation
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** H, B — Touch Hit-Targets & Navigation Parity
 - **Location:** `inkview/main.c:679, 749-764, 2856-2870`, `syslog/inkview_main.c:2871`, `qt/qml/OverviewTab.qml:254-268`, `qt/qml/main.qml:158-167`
 - **Evidence:**
```c
// inkview/main.c:679 vs 2858-2860
int cover_h = dp(132);
...
int top = overview_book_top();
int cover_h = dp(165); // drifted!
```
```qml
// qt/qml/OverviewTab.qml:255-265
width: Global.dp(8); height: width; ... MouseArea { anchors.fill: parent; ... }
```
 - **What's wrong:** (1) `8a6a8ec` shrank InkView Overview `cover_h` to `dp(132)` without updating `pointer_up()` (`dp(165)`), bleeding the hit zone below the separator while leaving page dots untappable. (2) Qt6 Overview page dots have `8×8 dp` (~1.3 mm) touch targets. (3) Qt6 `main.qml:158-167` only handles `Home`/`Back`/`Escape`, lacking InkView's physical `Left`/`Right`/`Prev`/`Next`/`Menu` hardware button support.
 - **Impact:** Misaligned InkView touch zones, virtually untappable Qt6 page dots, and dead physical buttons in Qt6.
 - **Root cause / vibe-code pattern:** Duplicated `cover_h` constant instead of shared layout helper; hardware-key navigation implemented only in InkView.
 - **Related findings:** None

---

### [ID: AUD-620] Settings error-handling & main-thread gaps: Qt6 hides Autostart errors for KOReader/third-party users and silently swallows Lock Screen errors; InkView swallows `bs_lockscreen_unload`/`sync` errors
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** B, H, F — Error Handling, UX & Responsiveness
 - **Location:** `qt/qml/main.qml:426-442`, `qt/src/stats_bridge.cpp:124-125, 336-348`, `syslog/stats_bridge.cpp:364-386`, `inkview/main.c:2608-2625, 2924-2926`, `syslog/inkview_main.c:2620-2635`
 - **Evidence:**
```qml
// qt/qml/main.qml:437-441 (overrides status.message whenever thirdPartyReader is 1 or 2!)
text: settingsDialog.status.thirdPartyReader === 1 ? "KOReader is registered..."
    : settingsDialog.status.thirdPartyReader === 2 ? "Another reader is registered..."
    : "Reason: " + settingsDialog.status.message
```
```cpp
// qt/src/stats_bridge.cpp:336-348 (stderr-only / void cast)
if (bs_lockscreen_set_enabled(1) != 0) std::fprintf(stderr, ...);
else (void)bs_lockscreen_sync(..., 1, 1, nullptr);
```
 - **What's wrong:** (1) On devices with KOReader/third-party readers, Qt6's ternary hides real `bs_autostart_set()` errors behind the static note (or hides the label completely when disabling fails). (2) Qt6 `setLockScreenCardEnabled()` logs only to `stderr` and discards `bs_lockscreen_sync()`'s return code. (3) InkView discards `bs_lockscreen_sync()` and `bs_lockscreen_unload()` errors. (4) Both UIs run full 2.33 MB BMP render + `fsync` synchronously on the UI main thread.
 - **Impact:** Silent toggle/lockscreen failures with no user feedback and main-thread UI stalls during BMP render/fsync.
 - **Root cause / vibe-code pattern:** Shared QML text slot for note + error; lock-screen toggle lacked the error-surfacing pattern used by `setAutomaticUpdates()`.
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
var data = stats.year(yearNum); // fails -> sets lastError
loadGraphSeries();              // succeeds -> calls clearLastError(), wiping error banner!
```
```c
// inkview/main.c:1045-1048 & 2816
return &app.year; // returns CURRENT year's heat[] under PAST year's header!
(void)bs_load_daily_series(app.context, app.graph_end_date, 7, &app.daily_series, &ignored);
```
 - **What's wrong:** (1) `StreakTab.qml` binds `hasError` to shared `stats.lastError`, so a succeeding `loadGraphSeries()` wipes a failed `stats.year()`, rendering an all-zero KPI grid with no error banner. (2) `bs_load_daily_series()` zeroes `out` before querying SQLite (`src/stats_model.c:2772`); on transient `SQLITE_BUSY` in InkView `pointer_up()`, `can_retreat` and `can_advance` become `0`, trapping the user on an empty card. (3) Both UIs silently display the wrong year's heatmap squares under the new `"Month YYYY"` header when loading a past year fails.
 - **Impact:** Transient DB errors cause misleading all-zero KPIs, wrong-year heatmaps, or permanently disabled navigation arrows.
 - **Root cause / vibe-code pattern:** Shared `stats.lastError` across independent calls and discarded `bs_error` structs in arrow handlers.
 - **Related findings:** None

---

### [ID: AUD-622] `"Streak"` tab displays zero streak metrics anywhere in either frontend while still computing and exporting 6 unused streak fields
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** H, D — UX / Product Integrity & Dead Plumbing
 - **Location:** `inkview/main.c:202, 1274-1291`, `qt/qml/main.qml:106`, `qt/qml/StreakTab.qml:10, 13, 316, 340-366`, `qt/src/stats_bridge.cpp:547, 625-628, 636-638`
 - **Evidence:**
```qml
// qt/qml/StreakTab.qml:340-366 (and inkview/main.c:1273-1291):
// 6 tiles: Hours read this month, Days read this month, Hours read this year,
//          Days read this year, Lifetime reading hours, Books read this year.
// Zero currentStreak or longestStreak rendered anywhere in the entire app!
```
 - **What's wrong:** Commit `ce0cd13` removed the streak summary line (when tile #5 still showed longest streak), and `8a6a8ec` then replaced tile #5 with `Lifetime reading hours`. The tab named `"Streak"` now displays neither current nor longest streak anywhere, while `bs_load_year()` and `StatsBridge` still compute and export 6 unused streak fields.
 - **Impact:** Direct UX contradiction — tapping `"Streak"` shows zero streaks. *(Requires human owner decision: restore a compact streak readout or rename the tab and drop dead streak plumbing.)*
 - **Root cause / vibe-code pattern:** Two consecutive AI UI edits each removed one of the two streak displays without noticing the other was gone.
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
header_h -= save; // out.tracking_y = out.y + dp(52), colliding with "Settings" (y+56) & "X" (y+58)!
```
 - **What's wrong:** (1) On InkView landscape (`available ≈ dp(474)`), `settings_layout()` shrinks `header_h` to `dp(52)` while `"Settings"` (`+dp(56)`) and `"X"` (`+dp(58)`) stay fixed, overlapping `"Tracking"` by 4–6 dp, and draws 3 descriptions unclipped into 1-line boxes. (2) In `draw_completed_detail()`, when clamped on compact/landscape screens with long titles/authors, the 3 stat lines are drawn unclipped and can extend past `layout.y + layout.h`.
 - **Impact:** Overlapping/bleeding text in Settings and Completed detail dialogs on compact/landscape InkView screens.
 - **Root cause / vibe-code pattern:** Added third Settings section without scrolling/pagination or syncing `header_h` trim with title/close coordinates.
 - **Related findings:** `AUD-617`, `AUD-618`

---

### [ID: AUD-624] Vendored `sdk/` (45 files, 1.80 MiB) is completely unwired from all build files, commits 2 broken symlinks & example/CI cruft, and redistributes PocketBook binaries without an SDK license notice
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** G, D — Build / Dependencies & Maintainability
 - **Location:** `sdk/` (`fff3d35`), `Makefile:12, 38-49, 167`, `CMakeLists.txt:13`, `syslog/CMakeLists.txt:14`, `sdk/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/{lib32,usr/lib32}`, `sdk/LICENSE`
 - **Evidence:**
```makefile
# Makefile:12, 167 & CMakeLists.txt:13 & syslog/CMakeLists.txt:14 — all still reference third_party/
INKVIEW_INCLUDE := third_party/pocketbook-sdk-qt6/sdk/SDK-B288/.../include
add_subdirectory(third_party/pocketbook-sdk-qt6)
```
Dangling symlinks verified: `sdk/.../sysroot/lib32 -> lib` and `sysroot/usr/lib32 -> lib`; plus `sdk/example/` (17 files), `sdk/.github/workflows/builder-image.yml`, `hglog`, `.gdbinit`, and proprietary PocketBook `.so`/`.a` binaries (`1.62 MiB`) under only `sdk/LICENSE` (MIT for CMake wrapper).
 - **What's wrong:** `sdk/` is completely orphaned from every build file, ships 2 broken symlinks + upstream example/CI junk, and commits PocketBook proprietary SDK binaries without an explicit SDK license/redistribution check.
 - **Impact:** Conflicting build docs, tooling errors on dangling symlinks, and unreviewed proprietary binary redistribution risk.
 - **Root cause / vibe-code pattern:** Quick copy from `third_party/pocketbook-sdk-qt6` without updating build files, pruning non-SDK cruft, or checking license terms.
 - **Related findings:** `AUD-627`, `AUD-641`

---

### [ID: AUD-625] `syslog/` diagnostic variant is completely absent from `Makefile`, `make check`, `tools/check.sh`, and `tools/check_hardfp_symbols.sh` despite shipping 3 duplicated binaries
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** G, D — Build / Operations & Duplication Risk
 - **Location:** `Makefile:65-163`, `tools/check.sh:22-55`, `tools/check_hardfp_symbols.sh:8`, `syslog/CMakeLists.txt:1-92`, `syslog/test_telemetry.c:1-86`, `syslog/{daemon.c,inkview_main.c,stats_bridge.cpp}`
 - **Evidence:** `grep -rn 'syslog' Makefile tools/check.sh tools/check_hardfp_symbols.sh` returns **0 matches**. `syslog/` duplicates 5,380 lines across `daemon.c` (1,498 L), `inkview_main.c` (3,111 L), and `stats_bridge.cpp` (771 L), and `syslog/CMakeLists.txt` only builds softfp (no checked-in recipe for `to_install/to_syslog`'s `beyondstats-inkview-hardfp`).
 - **What's wrong:** `syslog/test_telemetry.c` is never built or executed by `make test`/`make check`; `tools/check.sh` and `tools/check_hardfp_symbols.sh` skip `syslog/` completely; and `syslog` hardfp builds have no checked-in build recipe.
 - **Impact:** Non-reproducible syslog hardfp builds, untested `telemetry.c` regressions, and high risk of silent behavioral drift between diagnostic PB619 runs and production `live` binaries.
 - **Root cause / vibe-code pattern:** Whole-file copy isolation followed by ad-hoc shell/bwrap builds instead of `Makefile` targets and tripwire coverage.
 - **Related findings:** `AUD-626`, `AUD-627`, `AUD-633`

---

### [ID: AUD-626] Uncommitted Run 9 fixes in working tree are not yet committed or packaged in `to_install/live/`, `to_install/to_syslog/`, or `docs/repomix-output.xml`
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** G, H — Release Packaging & Working-Tree Sync *(Audit-5 `AUD-303` Freshness Reopened)*
 - **Location:** `src/daemon.c`, `src/stats_model.c`, `syslog/daemon.c`, `syslog/device_logs/README.md`, `syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl`, `to_install/live/BUILD_INFO.txt`, `to_install/to_syslog/BUILD_INFO.txt`, `docs/repomix-output.xml`
 - **Evidence:** `git diff --stat` shows 6 modified files (`+250/-16`) plus untracked `run-09` JSONL; `to_install/live/` (`BeyondStats-f198`, commit `dc5cdb9`), `to_install/to_syslog/` (`f199-syslog`), `VERSION` (`f198`), and `docs/repomix-output.xml` all predate the awake-CPU filter and `< 3`-page ETA fallback.
 - **What's wrong:** Shipped bundles and `repomix-output.xml` do not yet include the uncommitted Run 9 fixes (or the fixes for Audit 6's 5 HIGH bugs).
 - **Impact:** Installing `to_install/live/BeyondStats-f198.zip` today ships the Run 9 awake-idle battery/phantom-time bug and single-page ETA blowup.
 - **Root cause / vibe-code pattern:** Audit 6 started after applying Run 9 fixes and before committing/packaging the next release.
 - **Related findings:** `AUD-628`

---

### [ID: AUD-627] Stale and contradictory documentation & screenshots across `syslog/README.md`, `docs/BUILDING.md`, `README.md`, `FORK_CHANGES.md`, and `docs/images/`
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** A, G — Documentation Integrity
 - **Location:** `syslog/README.md:5`, `docs/BUILDING.md:38, 142, 168`, `README.md:13-15, 126-127, 153-154`, `FORK_CHANGES.md:19`, `docs/images/overview.png`, `docs/images/streak.png`
 - **Evidence:**
   - `syslog/README.md:5`: cites `BeyondStats-f116-syslog.zip` (83 versions stale vs `f199-syslog`).
   - `docs/BUILDING.md:168`: claims `Tr` is for DE/EN (German removed in `f157`); lines `38, 142` say SDK lives only in gitignored `third_party/` (contradicting `README.md:127`).
   - `README.md:126, 153-154` & `FORK_CHANGES.md:19`: omit `vendor/stb_image.h` (2.30) and `vendor/stb_truetype.h` (1.26) from `vendor/` and Credits.
   - `docs/images/{overview,streak}.png`: captured at `f146`, predating the `f161`–`f194` Overview bento and Streak dual-card redesigns.
 - **What's wrong:** Five concrete doc-vs-code mismatches across user and developer docs.
 - **Impact:** Misleads users (wrong screenshots, wrong syslog filename/hash) and contributors (wrong SDK/i18n/attribution docs).
 - **Root cause / vibe-code pattern:** Rapid release churn updated `README.md`/`HANDOVER.md` selectively while skipping secondary docs, credits, and screenshots.
 - **Related findings:** `AUD-624`, `AUD-625`

---

### [ID: AUD-628] Tracked binary artifacts under `to_install/` grew 8× to 191.91 MiB (91.9% of repo) alongside 26-churn `docs/repomix-output.xml`
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** G — DevEx & Repository Sustainability *(Escalates Audit-5 `AUD-111` INFO → MEDIUM)*
 - **Location:** `to_install/archive/` (29 entries), `to_install/live/`, `to_install/to_syslog/`, `docs/repomix-output.xml`
 - **Evidence:** `du -sh to_install/*` confirms `193M` on disk (`179M` in `to_install/archive/`, `7.1M` in `to_syslog/`, `7.0M` in `live/`; `191.91 MiB` of `208.80 MiB` tracked files = `91.9%`). `docs/repomix-output.xml` (`0.82 MiB`) was recommitted 26 times in 9 days.
 - **What's wrong:** Every release archives both unpacked ARM ELFs (~5.1 MiB) and a duplicate `.zip` (~2.1 MiB) in git alongside 2 legacy `.rar` archives, while `docs/repomix-output.xml` adds ~21 MiB of redundant XML churn.
 - **Impact:** At ~7 MiB/release, git history is on track to breach GitHub's soft 1 GiB limit within weeks, slowing clones and fetches.
 - **Root cause / vibe-code pattern:** Using `to_install/archive/` in git instead of GitHub Releases as an archive store, and committing auto-generated `repomix-output.xml` on every release.
 - **Related findings:** `AUD-626`, `AUD-640`

---

### [ID: AUD-629] `stbi_load_from_memory()` in `lockscreen.c` lacks a pre-decode pixel cap below `STBI_MAX_DIMENSIONS = 8192` (~256–320 MiB peak RAM spike on large RGBA PNGs)
 - **Severity:** LOW *(verified & downgraded from `CORE-11` MEDIUM)*
 - **Confidence:** CONFIRMED
 - **Category:** C, F — Security & Memory Safety
 - **Location:** `src/lockscreen.c:644-661`, `vendor/stb_impl.c:8`
 - **Evidence:**
```c
// vendor/stb_impl.c:8 (already caps at 8192, NOT default 1<<24)
#define STBI_MAX_DIMENSIONS 8192
// src/lockscreen.c:646-653 (no stbi_info_from_memory() check before decode)
unsigned char *img = stbi_load_from_memory(raw, (int)fsize, &iw, &ih, &comp, 1);
```
 - **What's wrong:** Although `vendor/stb_impl.c:8` caps each axis at `8192`, a small compressed `8192 × 8192` 4-channel RGBA PNG still passes `STBI_MAX_DIMENSIONS` and `MAX_COVER_FILE_BYTES (16 MiB)` and allocates `256 MiB` (4-ch decode buffer) + `64 MiB` (1-ch output) = `~320 MiB` peak RAM on 256–512 MiB PocketBook hardware. Calling `stbi_info_from_memory()` first and rejecting `iw > 4096 || ih > 4096 || (int64_t)iw * ih > 16000000` closes this cheaply.
 - **Impact:** Crafted or huge RGBA PNG covers could OOM-kill the daemon or UI on memory-constrained PocketBooks.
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
// src/tracker.c:789-791 & 902-907
write_current(t, present, logical_end, prev_pages, t->cur_pages_last, t->cur_row_moved); // return ignored
...
tracker_flush(t, present, end_ts);
t->session_broken = 1; t->cur_last_present = present;
```
 - **What's wrong:** `tracker_flush()` returns `void` and discards `write_current()`'s `-1` error; `tracker_break_session()` then advances `cur_last_present` and marks `session_broken = 1` unconditionally.
 - **Impact:** Low-probability loss of up to 59 s of buffered reading since the last 60 s checkpoint under rare `SQLITE_BUSY` timeouts.
 - **Root cause / vibe-code pattern:** `AUD-301` added rollback to `tracker_observe()` / `tracker_note_activity()` but left `tracker_flush()` as `void`.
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
stat.m_uncomp_size > (mz_uint64)stat.m_comp_size * 200 + 65536
// src/stats_model.c:1478-1485: no allow_webp check; ext is unused
```
 - **What's wrong:** (1) `(mz_uint64)stat.m_comp_size * 200 + 65536` wraps modulo 2^64 on crafted ZIP64 headers (`m_comp_size > UINT64_MAX / 200`). (2) `extract_fb2_cover()` ignores `allow_webp`, caching `.webp` covers that `stb_image`/InkView cannot decode. (3) `fb2_find_cover_in_xml()`'s `ext_out` is unused. (4) `cbz_safe_entry_name()` and `is_cbz_junk_entry()` duplicate `__MACOSX`/`._` filtering.
 - **Impact:** Minor parser hygiene; crafted ZIP64 wrap edge case; rare WebP FB2 covers fail in Lock Screen/InkView.
 - **Root cause / vibe-code pattern:** Incremental cover-extraction patches across multiple sessions without consolidating shared helpers.
 - **Related findings:** `AUD-629`

---

### [ID: AUD-632] Test suite coverage blind spots and wall-clock `usleep()` fragility
 - **Severity:** LOW
 - **Confidence:** CONFIRMED
 - **Category:** A, G — Test Coverage & Reliability
 - **Location:** `test/test_daemon.c:459-773`, `test/test_tracker.c:920-1021`, `test/test_lockscreen.c:273-365`, `src/lockscreen.c:1729-1756`
 - **Evidence:** `test/test_daemon.c:654-656` deletes `MOCK_READER_PID` immediately after `bs_ui_set_active(0)` (never testing post-UI resume, missing `AUD-601`), lacks a clock-injection seam for `CLOCK_BOOTTIME != CLOCK_MONOTONIC` (missing `AUD-610` & `wake_housekeeping`), and relies on ~35 s of real `usleep()` sleeps with tight `[1..4]`/`[3..6]` bounds; `test_tracker.c` omits buffered midnight/post-break restart tests (`AUD-603`); `test_lockscreen.c` omits `list.count == 0`, `1..59 s` sigs, and concurrent `lockscreen.cfg` RMW (`AUD-612`, `AUD-613`); `bs_fuzz_lockscreen_render()` (`src/lockscreen.c:1729, 1754`) uses non-PID-qualified `/tmp/bs_fuzz_lock*` paths.
 - **Impact:** High-severity regressions shipped past `make check`; `test_daemon` is slow and susceptible to CI/host jitter.
 - **Root cause / vibe-code pattern:** Point-fix tests written strictly for each prior symptom rather than round-trip state transitions and injected clocks.
 - **Related findings:** `AUD-601`, `AUD-603`, `AUD-610`, `AUD-612`, `AUD-613`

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
if (rparen) { if (sscanf(rparen + 2, ...)) ... } // OOB if rparen[1] == '\0'
// syslog/telemetry.c:388-393: truncates >4096-byte line mid-JSON and appends '\n'
```
 - **What's wrong:** (1) `rparen + 2` reads 1 byte past NUL if `')'` is the final byte of `/proc/self/stat` (`src/daemon.c:348` safely uses `rparen + 1`). (2) Oversized lines (`>= 4096` B) truncate mid-JSON, emitting invalid JSONL. (3) Concurrent `daemon` + UI rotation (`stat() >= 2 MiB` + `rename()`) runs unlocked and can overwrite `syslog.jsonl.old`.
 - **Impact:** Strictly isolated to diagnostic `syslog/` builds; minor log corruption risk.
 - **Root cause / vibe-code pattern:** Standalone diagnostic helper not exercised by `make test-asan` (`AUD-625`).
 - **Related findings:** `AUD-625`

---

### [ID: AUD-634] Minor consistency & hygiene defects across `daemon.c`, `stats_db.c`, `lockscreen.h`, and `app_icons.c`
 - **Severity:** LOW
 - **Confidence:** CONFIRMED
 - **Category:** B, D — Code Consistency & Minor Hygiene
 - **Location:** `src/daemon.c:1103, 1126-1129, 1175`, `syslog/daemon.c:1280, 1304-1307, 1353`, `src/stats_db.c:104, 132`, `src/lockscreen.h:54`, `src/app_icons.c:124`
 - **Evidence:** Exit/close credit uses `gap <= idle_secs` (`1103, 1175`) vs break check `gap >= idle_secs` (`963, 1033`); `!active` reset omits `last_cpu_awake = 0; last_cpu_boot = 0;` (`1126-1129`); `stats_db.c:104, 132` round-trip integer sums through `q_double()`; `src/lockscreen.h:54` comment still mentions `(portrait + landscape)`; `src/app_icons.c:124` opens temp files without `O_EXCL | O_NOFOLLOW`.
 - **Impact:** Negligible runtime impact; minor hygiene debt.
 - **Root cause / vibe-code pattern:** Incremental edits across sessions leaving small boundary/comment inconsistencies.
 - **Related findings:** None

---

### [ID: AUD-635] InkView performs full-screen `ClearScreen()` + `FullUpdate()` flashes on every micro-interaction; Qt6 `OverviewTab` and `CalendarTab` miss midnight/month rollover
 - **Severity:** LOW
 - **Confidence:** CONFIRMED
 - **Category:** F, H — E-Ink UX & Parity
 - **Location:** `inkview/main.c:2342-2367, 2618, 2802, 2847`, `syslog/inkview_main.c`, `qt/qml/OverviewTab.qml`, `qt/qml/CalendarTab.qml:23-30`
 - **Evidence:** `inkview/main.c:2342-2367` runs `ClearScreen()` + `FullUpdate()` on every tap (heatmap day, 7-day bar, Settings toggle, book pager); `OverviewTab.qml` and `CalendarTab.qml` lack `StreakTab.qml:264-279`'s `dayRolloverTimer`, and `CalendarTab.qml` never auto-advances on month rollover.
 - **Impact:** Flashy InkView micro-interactions and stale midnight/month displays in idle Qt6 tabs.
 - **Root cause / vibe-code pattern:** Single `draw()` helper reused for full transitions and small toggles; rollover timer added only to `StreakTab.qml`.
 - **Related findings:** `AUD-602`

---

### [ID: AUD-636] Minor visual, label, and edge-case parity drifts between Qt6, InkView, and Lock Screen card
 - **Severity:** LOW
 - **Confidence:** CONFIRMED
 - **Category:** H — Visual & Copy Consistency
 - **Location:** `qt/qml/OverviewTab.qml:165-182, 230-232, 309, 480, 698-735`, `qt/qml/CompletedTab.qml:16, 83-92`, `qt/qml/CalendarTab.qml:239, 294`, `qt/qml/main.qml:422-423, 470`, `inkview/main.c:359, 697, 746, 955, 1651-1658, 1692-1699, 1936-1944, 2391`, `src/lockscreen.c:1105-1119, 1468`
 - **Evidence:** (1) `OverviewTab.qml:165-182` collapses empty covers instead of showing a monogram box like InkView/Lock Screen/other Qt tabs. (2) `CompletedTab.qml` omits InkView's `"N completed books"` header; InkView Completed/Day pagination lacks touch arrows. (3) For `11..59 s`, Overview shows `"0 min"` (floor) while Lock Screen shows `"< 1m"` and rounds `(secs+30)/60`, and uses `"Read today"` vs `"Read Today"`. (4) Minor color/weight/copy drifts (donut track `#cccccc` vs `0xd8d8d8`, bold peak row only in Qt6, `CalendarTab.qml:239` missing `Math.max(0, ...)` and gating taps on `secs > 0` vs InkView `book_count > 0`, error title wording).
 - **Impact:** Polish and cross-frontend consistency only.
 - **Root cause / vibe-code pattern:** Parallel UI edits without shared formatting helpers or copy constants.
 - **Related findings:** `AUD-607`, `AUD-615`

---

### [ID: AUD-637] Dead QRC assets, dead OTA/bridge properties, unused fields/stubs, and minor UTF-8/integer/URL edge cases
 - **Severity:** LOW
 - **Confidence:** CONFIRMED
 - **Category:** D, B — Maintainability & Edge-Case Hardening
 - **Location:** `qt/qml/beyondstats.qrc:11-12`, `qt/src/installer.h:12-14`, `qt/src/stats_bridge.h:27`, `qt/src/stats_bridge.cpp:80, 90, 384-385, 395-398, 547, 625-628, 636-638`, `qt/src/main.cpp:42-43`, `inkview/main.c:148, 539, 1637-1645, 1858`, `inkview/hardfp_stubs.c:40`
 - **Evidence:** `beyondstats.qrc:11-12` embeds unused `beyondstats{,_f}.bmp` (~28 KB; icons come from `src/app_icons_data.h`); `updateDetail` `Q_PROPERTY` and `BS_UPDATE_ERR_INSTALL` are unread in QML; `dialog_layout.content_h` and `STUB(StringWidth)` are unused; `short_title()` (`inkview/main.c:1640-1644`) can split a multi-byte UTF-8 codepoint before `…`; `invert_bitmap()` (`539`) uses signed `int` for `scanline * height`; `InvertedCoverProvider` (`qt/src/main.cpp:42-43`) decodes percent-encoding before `QUrl(url)` (truncating paths containing literal `#`/`?`).
 - **Impact:** ~28 KB binary bloat, dead code noise, and low-probability edge cases on extreme titles/filenames.
 - **Root cause / vibe-code pattern:** Post-consolidation and post-OTA leftovers without a cleanup sweep.
 - **Related findings:** `AUD-622`

---

### [ID: AUD-638] Cross-file `BEYONDSTATS_INSTALL_ROOT` contract mismatch: `src/lockscreen.c` and `STATS_DIR` hardcode `/mnt/ext1` at compile time
 - **Severity:** LOW
 - **Confidence:** CONFIRMED
 - **Category:** D, E — String Contract & Configuration Consistency
 - **Location:** `src/lockscreen.c:31, 34, 37, 40`, `src/daemon.h:5, 8, 21`, `src/autostart.c:34, 139`, `src/updater.c:41, 246`, `packaging/BeyondStats.app:4, 8`
 - **Evidence:** `src/updater.c:41`, `src/autostart.c:139`, `packaging/BeyondStats.app:4`, `qt/src/installer.cpp:19`, and `syslog/telemetry.c:26` read `BEYONDSTATS_INSTALL_ROOT` at runtime, whereas `STATS_DIR` (`src/daemon.h:8`), `GLOBAL_CFG_PATH`/`SYSTEM_RESOURCES_DIR` (`src/lockscreen.c:31, 34`), `AUTOSTART_DISABLED` (`src/autostart.c:34`), and `updates-disabled` (`src/updater.c:246`) hardcode `/mnt/ext1/...` at compile time.
 - **Impact:** No breakage on stock PocketBook firmware (`/mnt/ext1`), but integration tests overriding `BEYONDSTATS_INSTALL_ROOT` still touch `/mnt/ext1` unless every macro is overridden via `-D`.
 - **Root cause / vibe-code pattern:** Added flag files and `lockscreen.c` using compile-time `#define` macros instead of a shared runtime `bs_install_root()` helper.
 - **Related findings:** None

---

### [ID: AUD-639] `Makefile` `hardfp` target compiles vendored amalgamations (`sqlite3.c`, `miniz.c`, `stb_impl.c`) with project `$(CFLAGS)` (no `-w`) and without caching
 - **Severity:** LOW
 - **Confidence:** CONFIRMED
 - **Category:** G — Build Hygiene
 - **Location:** `Makefile:13-16, 179-184`, `CMakeLists.txt:79-80`
 - **Evidence:** `Makefile:179-184` compiles `$(INKVIEW_SOURCES)` (including `vendor/sqlite3.c`, `vendor/miniz.c`, `vendor/stb_impl.c`) in one shell command with `$(CFLAGS)` (`-Wall -Wextra`), unlike `CMakeLists.txt:79-80` (`-w`) and host `VENDOR_BUILD` caching.
 - **Impact:** Strict `make hardfp CFLAGS="... -Werror"` fails on third-party warnings, and every hardfp build recompiles 9.34 MiB `sqlite3.c` from scratch.
 - **Root cause / vibe-code pattern:** Inline shell one-liner expanded over time without splitting cached vendor `.o` objects.
 - **Related findings:** None

---

### [ID: AUD-640] Stale rules in `.gitattributes` and `.gitignore`, plus `Makefile` `deploy` skips checksum verification
 - **Severity:** LOW *(inaccurate `mkdir -p` sub-claim dropped during verification)*
 - **Confidence:** CONFIRMED
 - **Category:** G — Build / VCS Hygiene
 - **Location:** `.gitattributes:5, 8`, `.gitignore:3, 7`, `Makefile:21, 220-231`
 - **Evidence:** `.gitattributes:5, 8` still reference deleted `activate-release`; `.gitignore:7` still un-ignores old `beyondstats-v1.5.6-fork.59/BeyondStats.app` (renamed to `BeyondStats-f59`) while line 3 ignores `*.app`; `Makefile:220-231` (`deploy`) copies binaries to `$(DEVICE)` without verifying `SHA256SUMS`/`SCRIPTS.SHA256`.
 - **Impact:** Minor VCS friction (`git add -f` needed for archived `.app` files) and unverified dev deploys.
 - **Root cause / vibe-code pattern:** Cleanup of `activate-release` and archive renames did not update `.gitattributes`/`.gitignore`.
 - **Related findings:** `AUD-628`

---

### [ID: AUD-641] Non-standard AI attribution & third-party `(c)` block appended to `LICENSE`, plus `stb_truetype.h` untrusted-font caveat on user-writable `/mnt/ext1/system/fonts/`
 - **Severity:** LOW
 - **Confidence:** CONFIRMED
 - **Category:** G, C — Licensing & Supply-Chain Security
 - **Location:** `LICENSE:24-33`, `vendor/stb_truetype.h:4-11`, `src/lockscreen.c:57, 623-638`
 - **Evidence:** `LICENSE:24-33` appends `Partial Ai Development Attribution Note:` and `(c) Google DeepMind` / `(c) DeepSeek Co. Ltd.` / `(c) Anthropic Co.` below the MIT license text; `vendor/stb_truetype.h:6-9` warns *"NO SECURITY GUARANTEE -- DO NOT USE THIS ON UNTRUSTED FONT FILES"*, while `src/lockscreen.c:625, 633` falls back to user-writable `/mnt/ext1/system/fonts/Roboto-*.ttf` if `/ebrmain/fonts/` is absent.
 - **Impact:** Automated SPDX/GitHub license classifiers may flag `LICENSE` as `"Other"` and third-party copyright claims create legal ambiguity; low-probability OOB read if a malformed font is placed in `/mnt/ext1/system/fonts/` on firmware missing `/ebrmain/fonts/Roboto-*.ttf`.
 - **Root cause / vibe-code pattern:** Appended attribution directly to `LICENSE` instead of `README.md`/`NOTICE`; selected single-header `stb_truetype` for zero-dep lock-screen rendering.
 - **Related findings:** `AUD-624`

---

### [ID: AUD-642] Host quality gate still lacks installed `shellcheck` and QML static linting (`qmllint`)
 - **Severity:** LOW *(Narrowed carryover from Audit-5 `AUD-106`)*
 - **Confidence:** CONFIRMED
 - **Category:** G — DevEx & Verification
 - **Location:** `Makefile:152-163`, `qt/qml/*.qml` (7 files, 3,086 lines)
 - **Evidence:** Direct host check: `shellcheck: absent`, `qmllint: absent`. `Makefile:155-157` silently skips `shellcheck`, and 3,086 lines of heavily churned QML have no static lint gate.
 - **Impact:** QML syntax/binding regressions are caught only on real PocketBook hardware; shell scripts rely solely on `sh -n` and `test_launcher.sh`.
 - **Root cause / vibe-code pattern:** Optional host `shellcheck` never backed by container tooling; `qmllint` not wired into the Docker `QT_IMG` build step.
 - **Related findings:** `AUD-625`

---

## 7. Open Questions for the Human Owner (For Phase 4 Report & Resolution Plan)

1. **`"Streak"` tab identity (`AUD-622`):** Should we restore a compact `Current streak / Longest streak` readout on the `"Streak"` tab, OR rename the tab (e.g., `"Activity"` / `"Stats"`) and remove the 6 unused streak computations/exports?
2. **Streak `yearHours`/`monthHours` vs `lifetimeHours` (`AUD-606`):** Should `lifetime_hours` include completed-book `prior_seconds` estimates so `Lifetime >= This Year >= This Month`, OR should `year_seconds`/`month_seconds` switch to strictly measured sessions (matching `lifetime_hours`)?
3. **`to_install/archive/` & `docs/repomix-output.xml` growth (`AUD-628`):** Now at `191.91 MiB` (91.9% of repo). Should older `to_install/archive/BeyondStats-f*` bundles be pruned from git (keeping only `live/`, `to_syslog/`, and GitHub Releases for history) and `docs/repomix-output.xml` generated on demand rather than committed every release?
4. **Vendored `sdk/` (`AUD-624`):** Should `Makefile` / `CMakeLists.txt` / `syslog/CMakeLists.txt` be wired to a pruned `sdk/` (dropping broken symlinks, `example/`, `.github/` — after confirming PocketBook SDK-B288 redistribution terms), OR should `sdk/` be deleted in favor of `make sdk` into `third_party/`?
5. **`LICENSE` AI attribution block (`AUD-641`):** Approve moving lines `24-33` of `LICENSE` (removing third-party `(c)` claims) into `README.md` / `NOTICE` so `LICENSE` remains pure SPDX `MIT`?
