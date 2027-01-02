# BeyondStats — Resolution Plan 6 (Self-Contained Executor Prompt)

**Paired Audit Report:** `audit/AUDIT_REPORT_6.md`  
**Date:** 2027-01-02  
**Audited Baseline:** `5dfa1063115d9057223455af315267af8eb9a6c1` (`main`, commit 201) + uncommitted working-tree Run 9 fixes (`src/daemon.c`, `src/stats_model.c`, `syslog/daemon.c`, `syslog/device_logs/README.md`, `test/test_daemon.c`, `test/test_stats_model.c`, untracked `syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl`).  
**Target State:** Zero CRITICAL, zero HIGH, and zero unresolved MEDIUM findings across `AUD-601`..`AUD-642`; green `make check` (including `syslog/` coverage); and freshly built, checksum-verified `to_install/live/` and `to_install/to_syslog/` ARM EABI5 bundles verified on PB619 hardware.

---

## 1. Strategy & Order of Attack

Execute strictly in the following order so high-impact data-loss, tracking-blackout, and OOM defects are closed before UI polish, cleanup, and final ARM packaging:

1. **Baseline checkpoint (before WP-01):** Commit the pre-existing uncommitted Run 9 working-tree diff (`src/daemon.c`, `syslog/daemon.c`, `src/stats_model.c`, `test/test_daemon.c`, `test/test_stats_model.c`, `syslog/device_logs/`) as a clean starting commit so every subsequent WP is cleanly isolated and single-commit revertable.
2. **Stabilize daemon & UI-active lifecycle (`WP-01`):** Close the two compounding HIGH bugs where opening/closing BeyondStats UI blinds resident `eink-reader` tracking (`AUD-601`, `AUD-602`), harden `UI_ACTIVE_FILE` atomicity/PID validation (`AUD-609`), and fix the Run 9 awake-CPU bypass/UB (`AUD-610`).
3. **Close tracker persistence regression (`WP-02`):** Fix buffered midnight-split / post-break row adoption (`AUD-603`) and `tracker_flush()` error handling (`AUD-630`).
4. **Fix lock-screen clock, dedup, concurrency & decode cap (`WP-03`):** Switch lock-screen throttle to `CLOCK_BOOTTIME` (`AUD-604`), decouple throttle bypass from signature dedup (`AUD-611`), lock all `lockscreen.cfg` RMWs (`AUD-612`), align `< 60 s` signature + empty-list cleanup + `INT64_MAX` saturation (`AUD-613`), and add pre-decode pixel cap (`AUD-629`).
5. **Unify stats queries & remove core N+1 / O(N×M) scans (`WP-04`):** Align Streak `lifetime_hours` vs `year_seconds`/`month_seconds` (`AUD-606`), unify `Read Today` threshold (`AUD-607`), extend `< 3`-page fallback + overflow safety (`AUD-608`), and optimize cover/completed/lockscreen queries (`AUD-614`).
6. **Eliminate Qt6 cover OOM & shelf virtualization hazards (`WP-05`):** Add `sourceSize` to `CalendarTab.qml` (`AUD-605`), fix `CompletedTab.qml` 6-column portrait breakpoint & switch `Repeater` → `GridView`, and deduplicate InkView `LoadPNG8` caching (`AUD-615`).
7. **Fix UI layout clipping, rotation, touch targets & error states (`WP-06`, `WP-07`):** Repair InkView/Qt6 Overview/dialog clipping & rotation (`AUD-616`..`AUD-619`, `AUD-623`), Settings/Streak error states (`AUD-620`, `AUD-621`), and resolve the `"Streak"` tab identity contradiction (`AUD-622`).
8. **Wire `syslog/` into quality gates & clean up build/repo sustainability (`WP-08`, `WP-09`):** Add `syslog` tests/tripwires/hardfp build to `Makefile` & `tools/check.sh` (`AUD-625`, `AUD-633`); resolve orphaned `sdk/`, `to_install/` 191.91 MiB growth, hardfp vendor caching, VCS rules, `LICENSE`, and lint tooling (`AUD-624`, `AUD-628`, `AUD-639`..`AUD-642`).
9. **Polish, dead-code sweep, docs & final ARM release (`WP-10`, `WP-11`, `WP-12`):** Knock out remaining LOW hardening/parity/test-seam items (`AUD-631`, `AUD-632`, `AUD-634`..`AUD-638`), update docs/screenshots (`AUD-627`), and cut fresh release bundles (`AUD-626`).

### Complete Finding-to-WP Coverage Map (42 / 42 Findings Accounted For)

| WP | Findings Resolved | Severities | Effort |
|---|---|---|---|
| `WP-01` | `AUD-601`, `AUD-602`, `AUD-609`, `AUD-610` | 2 HIGH, 2 MED | `M` |
| `WP-02` | `AUD-603`, `AUD-630` | 1 HIGH, 1 LOW | `S` |
| `WP-03` | `AUD-604`, `AUD-611`, `AUD-612`, `AUD-613`, `AUD-629` | 1 HIGH, 3 MED, 1 LOW | `M` |
| `WP-04` | `AUD-606`, `AUD-607`, `AUD-608`, `AUD-614` | 4 MED | `M` |
| `WP-05` | `AUD-605`, `AUD-615` | 1 HIGH, 1 MED | `M` |
| `WP-06` | `AUD-616`, `AUD-617`, `AUD-618`, `AUD-619`, `AUD-623` | 5 MED | `L` |
| `WP-07` | `AUD-620`, `AUD-621`, `AUD-622` | 3 MED | `M` |
| `WP-08` | `AUD-625`, `AUD-633` | 1 MED, 1 LOW | `M` |
| `WP-09` | `AUD-624`, `AUD-628`, `AUD-639`, `AUD-640`, `AUD-641`, `AUD-642` | 2 MED, 4 LOW | `M` |
| `WP-10` | `AUD-631`, `AUD-632`, `AUD-634`, `AUD-635`, `AUD-636`, `AUD-637`, `AUD-638` | 7 LOW | `L` |
| `WP-11` | `AUD-627` | 1 MED | `S` |
| `WP-12` | `AUD-626` | 1 MED | `M` |

*Zero findings deferred without a WP; all 42 verified findings (`AUD-601`..`AUD-642`) are explicitly mapped.*

---

## 2. Guardrails for the Executing Agent

- **Strict sequential execution:** Execute one WP at a time in order (`WP-01` → `WP-12`). Never start `WP-(N+1)` until `WP-N` passes every acceptance criterion and verification command.
- **One clean commit per WP:** Commit each WP separately with a conventional commit message before advancing. Do not bundle unrelated edits.
- **Strict file scope:** Touch **only** the exact files listed in the active WP. Because `syslog/{daemon.c,inkview_main.c,stats_bridge.cpp}` are mirrored copies of `src/daemon.c`, `inkview/main.c`, and `qt/src/stats_bridge.cpp`, every WP that edits a mirrored file lists **both** paths — keep them strictly in sync.
- **Verify after every WP:** Run the exact verification commands listed in that WP (always including `make check` for C/shell changes).
- **Stop on contradiction:** If real source lines, symbols, or test results contradict the instructions below, **stop immediately** and report the exact discrepancy rather than improvising silently.
- **Locked owner invariants (NEVER violate):**
  - Check-only GitHub version notifier only — never reintroduce Wi-Fi ZIP downloads, package installs, `activate-release`, `NetDisconnect`, or release-notes dialogs.
  - Strict zero-telemetry isolation — never reference `BEYONDSTATS_SYSLOG` or `telemetry.h` from `src/`, `qt/`, `inkview/`, root `CMakeLists.txt`, or shipped `to_install/live/` builds.
  - English-only UI — never reintroduce German strings.
  - Strict `BeyondStats-fXY` hyphen naming and local-only `make check` (no GitHub Actions CI).
  - Privacy rule — never commit personal usernames or absolute local host paths into code, docs, logs, or `audit/`.

---

## 3. Human Decisions Required Before Execution

Confirm these 5 product/repo decisions before executing the noted WPs (defaults allow unambiguous execution if owner does not override):

| # | Blocking WP | Decision Needed | Recommended Default (if not specified) |
|---|---|---|---|
| **Q1** | `WP-07` (`AUD-622`) | `"Streak"` tab displays zero streak numbers anywhere in the app. Restore a compact `Current streak / Best streak` readout on the tab, OR rename the tab (e.g., `"Activity"`) and delete the 6 unused streak computations/exports? | **Option A:** Restore a compact one-line `Current streak: Xd · Best: Yd` sub-strip directly below the 6-KPI grid (above the two cards) in both Qt6 and InkView so `"Streak"` matches its name with minimal vertical footprint. |
| **Q2** | `WP-04` (`AUD-606`) | On the Streak tab, `year_seconds`/`month_seconds` include completed-book `prior_seconds` estimates while `lifetime_hours` excludes them (so `This year` can exceed `Lifetime`). Align `lifetime_hours` to include finished-book `prior_seconds`, OR remove `prior_seconds` from `year_seconds`/`month_seconds` so all three are strictly measured? | **Option A:** Include finished-book `prior_seconds` in `lifetime_hours` (via the same grouped query in `add_finished_book_hour_allocation()`) so `Lifetime >= This Year >= This Month` always holds while preserving estimated historical credit for finished books. |
| **Q3** | `WP-09` (`AUD-628`) | `to_install/` reached 191.91 MiB (91.9% of tracked repo) and `docs/repomix-output.xml` churned 26 times in 9 days. Prune older `to_install/archive/BeyondStats-f*` bundles from git (archiving releases on GitHub Releases instead) and stop committing `docs/repomix-output.xml`? | **Option A:** Keep `to_install/live/`, `to_install/to_syslog/`, and `original-upstream-v1.4.5/` in git; prune older `BeyondStats-f*` archives and `.rar` files from tracked git (after confirming GitHub Releases backup) and `.gitignore` `docs/repomix-output.xml`. *(Do NOT rewrite git history unless explicitly authorized.)* |
| **Q4** | `WP-09` (`AUD-624`) | Committed `sdk/` (45 files, 1.80 MiB, 2 broken symlinks, proprietary PocketBook `.so`/`.a` binaries) is completely unwired from all build files. Delete `sdk/` and keep `make sdk` into gitignored `third_party/`, OR prune `sdk/` and wire all build files to it (after confirming PocketBook SDK-B288 redistribution rights)? | **Option A:** Delete unwired `sdk/` from git and keep pinned `make sdk` → `third_party/pocketbook-sdk-qt6` as the single reproducible SDK path (eliminates broken symlinks and proprietary binary redistribution risk). |
| **Q5** | `WP-09` (`AUD-641`) | `LICENSE:24-33` appends an AI attribution note with third-party `(c)` claims (`Google DeepMind`, `DeepSeek`, `Anthropic`), breaking canonical SPDX `MIT` text. Approve moving attribution (without third-party `(c)` claims) to `README.md` / `NOTICE`? | **Option A:** Restore canonical SPDX `MIT` text in `LICENSE` (lines 1–21) and place factual AI-assistance attribution in `README.md`. |

---

## 4. Quick Wins List (High Impact, Low Effort)

Knock these out early inside their respective WPs for immediate stability and memory relief:
1. **`AUD-605` (HIGH — `WP-05`, ~2 lines):** Add `sourceSize: Qt.size(Math.max(1, Math.ceil(width)), Math.max(1, Math.ceil(height)))` to `coverImg` in `qt/qml/CalendarTab.qml:241-254` — immediately eliminates 100–250 MB full-res cover decode & dark-mode CPU inversion spikes.
2. **`AUD-604` (HIGH — `WP-03`, ~5 lines):** Switch `mono_seconds()` in `src/lockscreen.c:88-94` from `CLOCK_MONOTONIC` to `CLOCK_BOOTTIME` — immediately fixes hours-long frozen lock-screen throttle during PocketBook deep sleep.
3. **`AUD-602` (HIGH — `WP-01`, ~15 lines):** Split `EVT_REPAINT` from `EVT_SHOW || EVT_FOREGROUND` in `inkview/main.c:2936` (and `syslog/inkview_main.c:2971`), cancel timers on `EVT_HIDE`, and guard Qt6 constructor `bs_ui_set_active(1)` on `ApplicationActive`.
4. **`AUD-603` (HIGH — `WP-02`, ~10 lines):** Widen `find_latest_session_row()` `max_ts` in `src/tracker.c:995` from stale `s->position_ts` to `max(s->position_ts, wall_now)` — immediately prevents buffered midnight/post-break row loss after UI switches or daemon restarts.
5. **`AUD-619` (MEDIUM — `WP-06`, ~4 lines):** Replace hardcoded `dp(165)` with shared `overview_book_cover_h()` (`dp(132)`) in `inkview/main.c:2859` (and `syslog/inkview_main.c:2871`) and expand Qt6 Overview dot `MouseArea` to `dp(28)`.

---

## 5. Sequential Work Packages

### Pre-Flight Step (Before `WP-01`)
Verify the existing uncommitted Run 9 changes pass `make check` and commit them cleanly so `WP-01` starts on a clean working tree:
```sh
git status --short
make check
```
If clean, commit the 6 modified files + `syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl` as a baseline commit (`chore: checkpoint Run 9 awake-CPU filter and <3-page ETA fallback before Audit 6 fixes`).

---

### WP-01 — Fix Post-UI Daemon Blindness, UI-Active Lifecycle & Awake-CPU Edge Cases
- **Goal:** Ensure closing or backgrounding BeyondStats UI immediately resumes daemon tracking of an already-resident `eink-reader`, stop background `EVT_REPAINT` from falsely locking `/tmp/beyondstats-ui.active`, harden `UI_ACTIVE_FILE` against truncation races and PID reuse, and fix the Run 9 awake-CPU bypass/UB.
- **Resolves:** `AUD-601` (HIGH), `AUD-602` (HIGH), `AUD-609` (MEDIUM), `AUD-610` (MEDIUM)
- **Prerequisite:** Pre-Flight Step (clean working tree)
- **Estimated Effort:** `M`
- **Risk / Rollback:** Medium — touches core daemon poll loop and both UI lifecycle handlers; isolated to one commit (`git revert` cleanly rolls back).
- **Exact Files & Symbols:**
  - `src/daemon.c` & `syslog/daemon.c`: `bs_ui_set_active()`, `beyondstats_ui_active()`, `ui_pid_matches()` (new helper), `on_signal()`, `run_daemon()` (poll timeout & `cpu_active` rate check)
  - `inkview/main.c` & `syslog/inkview_main.c`: `main_handler()` (`EVT_HIDE`/`EVT_BACKGROUND`, `EVT_SHOW`/`EVT_FOREGROUND`, `EVT_REPAINT`), `check_for_updates()`
  - `qt/src/stats_bridge.cpp` & `syslog/stats_bridge.cpp`: `StatsBridge::StatsBridge()`
  - `test/test_daemon.c`: add post-UI resident reader resume test + atomic `UI_ACTIVE_FILE` / stale-PID test
- **Step-by-Step Instructions:**
  1. **Atomic & verified `UI_ACTIVE_FILE` (`AUD-609`):** In `src/daemon.c:169-204` and `syslog/daemon.c:170-205`:
     - In `bs_ui_set_active(1)`: write `<pid>\n` to a PID-qualified temp file `/tmp/beyondstats-ui.active.tmp.<pid>` using `open(..., O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644)`, write all bytes, `close(fd)`, and atomically `rename(tmp, UI_ACTIVE_FILE)` (unlink `tmp` on error).
     - Add `static int ui_pid_matches(int pid)` mirroring `daemon_pid_matches()` (`src/daemon.c:124-155`): read `/proc/<pid>/cmdline` and confirm `argv[0]` basename contains `"beyondstats"` (allow unit-test override if `MOCK_UI_PID` or test binary name is detected, or check basename matches `"beyondstats"` / `"test_daemon"`).
     - In `beyondstats_ui_active()`: after `kill((pid_t)pid, 0) == 0 || errno == EPERM`, also verify `ui_pid_matches((int)pid)`. If `kill()` returns `ESRCH` OR `!ui_pid_matches()`, unlink `UI_ACTIVE_FILE` and return `0`.
  2. **Wake daemon immediately when UI exits/backgrounds (`AUD-601`):** In `src/daemon.c` and `syslog/daemon.c`:
     - Install a dedicated `SIGUSR1` handler (or extend `on_signal()` to write `'W'` to `sig_pipe[1]` for `SIGUSR1` without setting `running = 0`, while `SIGTERM`/`SIGINT` write `'Q'` and set `running = 0`).
     - In `bs_ui_set_active(0)`: after `unlink(UI_ACTIVE_FILE)`, read the live daemon PID via `active_daemon_pid()` (without unlinking `PIDFILE` on read failure) and call `kill(dpid, SIGUSR1)` so the daemon wakes out of `poll()` instantaneously.
     - Additionally, inside `run_daemon()`: track `const int ui_active = beyondstats_ui_active();` separately from `reader_pid`. When `ui_active != 0` AND `reader_process_pid(&cached_reader_pid) > 0`, do NOT enter `timeout_ms = -1` — keep `timeout_ms = ACTIVE_SAMPLE_SECONDS * 1000` (1 s of awake `CLOCK_MONOTONIC` time; still freezes to 0 wakeups in deep sleep) as a fail-safe in case the UI is `SIGKILL`'d before `bs_ui_set_active(0)` runs.
  3. **Fix InkView `EVT_REPAINT` & Qt6 startup active-flag leak (`AUD-602`):**
     - In `inkview/main.c:2930-2949` and `syslog/inkview_main.c:2963-2984`:
       - In `EVT_HIDE || EVT_BACKGROUND`: cancel both timers via `if (ClearTimer) { ClearTimer(poll_data_changes); ClearTimer(automatic_update); }`, set `app.auto_update_scheduled = 0;`, `app.data_watch_scheduled = 0;`, `app.ui_visible = 0;`, `bs_ui_set_active(0);`.
       - Handle `EVT_REPAINT` in its own branch: `if (type == EVT_REPAINT) { if (app.ui_visible) draw(); return 1; }` — NEVER mutate `app.ui_visible`, NEVER call `bs_ui_set_active(1)`, and NEVER arm timers on `EVT_REPAINT`.
       - In `check_for_updates()` (`inkview/main.c:2422`, `syslog/inkview_main.c`): return early if `app.exiting || !app.ui_visible`.
     - In `qt/src/stats_bridge.cpp:119` and `syslog/stats_bridge.cpp:120`: only call `bs_ui_set_active(1)` inside the constructor when `!qGuiApp || qGuiApp->applicationState() == Qt::ApplicationActive`.
  4. **Fix awake-CPU signed overflow UB & standby wakeup bypass (`AUD-610`):**
     - In `src/daemon.c:925-928` and `syslog/daemon.c:1012-1015`: replace `(int64_t)cpu_delta * 3 >= awake_dt` with overflow-safe `cpu_delta >= (uint64_t)(awake_dt + 2) / 3`.
     - Tighten the post-suspend clause `|| (susp_dt > 3 && awake_dt <= 12)`: require `cpu_delta >= 2 || (vcsw_ok && vcsw_delta >= READER_RESUME_VCSW)` when `susp_dt > 3` so a single 1-jiffy background RTC/Wi-Fi thaw during locked standby cannot falsely credit up to 299 s or resume a broken session.
  5. **Regression tests (`test/test_daemon.c`):** Extend the UI-active test (`lines 640-660`) so `MOCK_READER_PID` stays alive after `bs_ui_set_active(0)`, simulate subsequent reader CPU ticks without writing `explorer-3.db`, and assert the daemon wakes promptly and credits active reading seconds. Also assert a dead/unrelated PID written to `UI_ACTIVE_FILE` is rejected and unlinked.
- **Acceptance Criteria:**
  - Closing or hiding BeyondStats UI while `eink-reader` remains open wakes the daemon within <= 1 s and resumes buffered reading attribution.
  - Background `EVT_REPAINT` in InkView never writes `/tmp/beyondstats-ui.active` or arms timers.
  - `UI_ACTIVE_FILE` is written via temp+`rename()` and validated against `/proc/<pid>/cmdline`.
  - `(int64_t)cpu_delta * 3` is eliminated; `make check` passes with zero ASan/UBSan findings.
- **Verification Commands:**
  ```sh
  ! grep -n 'cpu_delta \* 3' src/daemon.c syslog/daemon.c
  ! grep -n 'EVT_FOREGROUND || type == EVT_REPAINT' inkview/main.c syslog/inkview_main.c
  make check
  cc -fsyntax-only -Wall -Wextra -Werror -std=gnu11 -DPLATFORM_FC \
    -Ithird_party/pocketbook-sdk-qt6/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local/include \
    -Isrc -Ivendor inkview/main.c
  ```

---

### WP-02 — Fix Buffered Tracker Row-Adoption Regression & Flush Error Handling
- **Goal:** Ensure `tracker_observe(fresh)` finds buffered midnight-split and post-break rows created at `start_time > s->position_ts` after UI switch or daemon restart, and prevent `tracker_flush()` from silently discarding `SQLITE_BUSY` errors.
- **Resolves:** `AUD-603` (HIGH), `AUD-630` (LOW)
- **Prerequisite:** `WP-01`
- **Estimated Effort:** `S`
- **Risk / Rollback:** Low — isolated to `src/tracker.{h,c}` and `test/test_tracker.c`; single-commit revertable.
- **Exact Files & Symbols:**
  - `src/tracker.h`: `tracker_flush()` return type (`void` → `int`)
  - `src/tracker.c`: `find_latest_session_row()`, `tracker_flush()`, `tracker_break_session()`, `tracker_observe()` (`fresh` branch)
  - `test/test_tracker.c`: add buffered midnight-split + `tracker_clear_active()` + resume regression test and buffered post-break + `tracker_clear_active()` + resume test
- **Step-by-Step Instructions:**
  1. **Widen `find_latest_session_row()` upper bound (`AUD-603`):**
     - In `src/tracker.c:995`, compute `const int64_t now_ts = (int64_t)time(NULL);` and `const int64_t lookup_max = (now_ts > s->position_ts) ? now_ts : s->position_ts;` (guarding against negative/zero `now_ts`).
     - Pass `lookup_max` as `max_ts` to `find_latest_session_row(t, s->bookid, s->opentime, lookup_max, &lat_start, &lat_end, &lat_active)`.
     - Compute `const int64_t ref_ts = (s->position_ts > lat_end) ? s->position_ts : ((now_ts > s->position_ts && lat_start > s->position_ts) ? now_ts : s->position_ts);` — specifically:
       - If `lat_rc == 1`:
         - If `lat_end >= s->position_ts` (buffered row at/past frozen `s->position_ts`): adopt `(lat_start, lat_active, lat_end)` if `now_ts <= lat_end + PRESENCE_GAP_SECONDS`; otherwise start a fresh row at `now_ts` (NOT stretching `lat_start` or `s->opentime`).
         - Else (`lat_end < s->position_ts`, i.e., `explorer-3.db` advanced): preserve exact `AUD-301` logic (`s->position_ts <= lat_end + PRESENCE_GAP_SECONDS` → adopt; else new row at `s->position_ts`).
     - Ensure `effective_end` and `t->cur_pos_ts`/`t->cur_activity_ts` adopt `lat_end` when `lat_end > s->position_ts` so `write_current()` never rewinds `end_time` or re-splits Day-1!
  2. **Propagate `tracker_flush()` error (`AUD-630`):**
     - Change `int tracker_flush(tracker *t, int64_t present, int64_t end_time)` in `src/tracker.h` and `src/tracker.c:776-791` to return `0` on no-op or `write_current(...)`'s return value (`0` / `-1`).
     - In `tracker_break_session()` (`src/tracker.c:895-908`): check `if (tracker_flush(t, present, end_ts) == 0)` before advancing `t->cur_pos_ts`; if flush fails on `SQLITE_BUSY`, leave `cur_last_present` untouched or log cleanly without silently dropping the buffered delta on the next tick.
  3. **Regression tests (`test/test_tracker.c`):**
     - Test A: Open book at `23:50` (`opentime = position_ts = 23:50`), call `tracker_note_activity()` across midnight to `00:02` (creating Day-1 and Day-2 rows while `explorer-3.db` stays frozen at `23:50`), call `tracker_clear_active()`, call `tracker_observe()` with frozen `s` (`23:50`), then `tracker_note_activity()` at `00:04`. Assert Day-1 is unchanged, Day-2 receives 100% of the new `00:02..00:04` seconds, and zero seconds are lost or shifted to Day-1.
     - Test B: Same scenario after a `> 300 s` sleep break creating a buffered Row 2 (`start_time > s->position_ts`); assert Row 2 is adopted cleanly and Row 1 is untouched.
- **Acceptance Criteria:**
  - Buffered midnight-split and post-break rows are preserved with 0 lost seconds across `tracker_clear_active()` / daemon restart.
  - `tracker_flush()` returns `int` and propagates `write_current()` errors.
  - `make check` passes (normal + ASan/UBSan).
- **Verification Commands:**
  ```sh
  make check
  ```

---

### WP-03 — Fix Lock-Screen `CLOCK_BOOTTIME` Throttle, Dedup, Config Locking, Empty-List Cleanup & Cover Pixel Cap
- **Goal:** Ensure periodic lock-screen updates fire every 15 real minutes across CPU suspend, eliminate duplicate 2.33 MB BMP renders on UI open, serialize all `lockscreen.cfg` mutations, fix `< 60 s` signature drift and empty-reading-list cleanup, and cap decoded cover pixels before `stbi_load_from_memory()`.
- **Resolves:** `AUD-604` (HIGH), `AUD-611` (MEDIUM), `AUD-612` (MEDIUM), `AUD-613` (MEDIUM), `AUD-629` (LOW)
- **Prerequisite:** `WP-02`
- **Estimated Effort:** `M`
- **Risk / Rollback:** Low — isolated to `src/lockscreen.{h,c}`, callers, `tools/check.sh`, and `test/test_lockscreen.c`.
- **Exact Files & Symbols:**
  - `src/lockscreen.h`: define `BS_LOCKSCREEN_SYNC_NORMAL = 0`, `BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE = 1`, `BS_LOCKSCREEN_SYNC_FORCE_REDRAW = 2` (backwards-compatible with `int force`)
  - `src/lockscreen.c`: `mono_seconds()` → `boottime_seconds()`, `write_cfg()`, `bs_lockscreen_set_enabled()`, `bs_lockscreen_save_screen_size()`, `load_render_assets()`, `compute_card_signature()`, `bs_lockscreen_sync()`, `unload_managed_locked()` (new helper shared with `bs_lockscreen_unload()`)
  - `src/daemon.c:1119`, `syslog/daemon.c:1296`, `qt/src/stats_bridge.cpp:341`, `syslog/stats_bridge.cpp:375`, `inkview/main.c:2616`, `syslog/inkview_main.c:2627`
  - `tools/check.sh:29`
  - `test/test_lockscreen.c`
- **Step-by-Step Instructions:**
  1. **Switch throttle clock to `CLOCK_BOOTTIME` (`AUD-604`):**
     - In `src/lockscreen.c:88-94`, replace `clock_gettime(CLOCK_MONOTONIC, &ts)` with `#ifdef CLOCK_BOOTTIME` `clock_gettime(CLOCK_BOOTTIME, &ts)` (falling back to `CLOCK_MONOTONIC`, then `time(NULL)`). Keep `mono_ms()` for render-duration profiling only.
     - Extend `tools/check.sh:29` tripwire to verify `clock_gettime(CLOCK_BOOTTIME` is present in `src/lockscreen.c` as well as `src/daemon.c`.
  2. **Decouple throttle bypass from content-signature dedup (`AUD-611`):**
     - In `src/lockscreen.c:1561-1564`: skip the 15-min throttle when `force >= 1`.
     - In `src/lockscreen.c:1626-1627`: skip the content-signature dedup ONLY when `force >= 2` (`BS_LOCKSCREEN_SYNC_FORCE_REDRAW`).
     - Pass `force = 1` (`BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE`) from `daemon.c:1119` / `syslog/daemon.c:1296` (book close / UI launch) so identical stats are deduplicated against `cfg.last_sig`, and pass `force = 2` (`BS_LOCKSCREEN_SYNC_FORCE_REDRAW`) only when the user explicitly toggles Lock Screen ON in Settings (`stats_bridge.cpp`, `inkview/main.c`).
  3. **Lock all `lockscreen.cfg` RMWs & PID-qualify temp file (`AUD-612`):**
     - In `src/lockscreen.c:193` (`write_cfg()`): use `%s.tmp.%ld` with `(long)getpid()` and open via `open(tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644)` + `fdopen()`.
     - Wrap `bs_lockscreen_set_enabled()` (`228-238`) and `bs_lockscreen_save_screen_size()` (`240-254`) in `acquire_lockscreen_lock()` / `release_lockscreen_lock()`.
  4. **Align signature quantization, clean up on `list.count == 0`, saturate `total_secs` (`AUD-613`):**
     - Add helper `static int64_t quantize_duration_sig(int64_t secs)`: return `0` if `secs <= 0`, `-2` (or `1` with `>= 60` mapped to `((secs + 30) / 60) + 1`) for `1..59`, so `0`, `1..59`, and `>= 60` map to strictly distinct buckets matching `format_duration_hm()`.
     - Factor `unload_managed_locked(lockscreen_cfg *cfg, int notify_taskmgr)` out of `bs_lockscreen_unload()`. In `bs_lockscreen_sync()` when `list.count == 0` (`1600-1604`): if `cfg.managed` or managed BMP exists, call `unload_managed_locked(&cfg, notify_taskmgr)` so finishing the last book clears the stale card.
     - Compute `total_secs` with `INT64_MAX` saturation (`if (prior > INT64_MAX - book) total_secs = INT64_MAX;`).
  5. **Pre-decode pixel cap (`AUD-629`):**
     - In `src/lockscreen.c:646-653`, before `stbi_load_from_memory()`, call `stbi_info_from_memory(raw, (int)fsize, &iw, &ih, &comp)` and reject unless `iw > 0 && ih > 0 && iw <= 4096 && ih <= 4096 && (int64_t)iw * (int64_t)ih <= 16000000LL` (preventing 8192×8192 RGBA PNGs from spiking ~320 MiB RAM on PocketBook).
  6. **Tests (`test/test_lockscreen.c`):** Add tests for: (a) `0 → 20 s` and `45 → 75 s` producing distinct signatures; (b) `force = 1` skipping re-render when `sig == cfg.last_sig` while `force = 2` redraws; (c) `list.count == 0` removing/restoring the managed BMP; (d) a crafted 5000×5000 PNG header cleanly rejected without decoding.
- **Acceptance Criteria:**
  - `src/lockscreen.c` uses `CLOCK_BOOTTIME` for throttle checks.
  - Opening UI while a book is open renders the lock-screen BMP at most once (zero duplicate renders on book close when stats are unchanged).
  - All 4 `write_cfg()` callers hold `lockscreen.lock` and write PID-qualified temp files.
  - Finishing the last active book clears/restores the lock screen.
  - Covers `> 4096` px or `> 16 MP` are rejected prior to decode.
- **Verification Commands:**
  ```sh
  grep -n 'CLOCK_BOOTTIME' src/lockscreen.c
  grep -n 'stbi_info_from_memory' src/lockscreen.c
  make check
  ```

---

### WP-04 — Unify Stats Queries, Extend `< 3`-Page Pace Fallback & Eliminate Core N+1 / O(N×M) Scans
- **Goal:** Guarantee `Lifetime >= This Year >= This Month` on Streak, unify `Read Today` filtering across views, extend `< 3`-page fallback and overflow safety to completed books & `left_seconds`, and eliminate O(N×M) cover scans, Completed N+1 queries, and full-list enrichment during lock-screen sync.
- **Resolves:** `AUD-606` (MEDIUM), `AUD-607` (MEDIUM), `AUD-608` (MEDIUM), `AUD-614` (MEDIUM)
- **Prerequisite:** `WP-03` + Human Decision **Q2** (default applied if unspecified)
- **Estimated Effort:** `M`
- **Risk / Rollback:** Medium — modifies SQL aggregations in `stats_db.c` and `stats_model.c`; verify carefully against `test_stats_model` and `test_consistency`.
- **Exact Files & Symbols:**
  - `src/stats_db.c`: `stats_overall()`, `stats_book_activity()`
  - `src/stats_model.h` & `src/stats_model.c`: `safe_seconds_from_double()` (new helper), `enrich_book()`, `add_finished_book_hour_allocation()`, `bs_load_year()`, `resolve_cover()` + pre-indexed normalized-title lookup cache, `bs_load_completed_books()`, `bs_load_top_reading_book()` (new)
  - `src/lockscreen.c:1591`: switch from `bs_load_reading_books()` to `bs_load_top_reading_book()`
  - `test/test_stats_model.c`, `test/test_consistency.c`
- **Step-by-Step Instructions:**
  1. **Align Streak `lifetime_hours` with `year_seconds` / `month_seconds` (`AUD-606`, Q2):**
     - **Default (Q2 Option A):** Extend `add_finished_book_hour_allocation()` to also accumulate `int64_t *lifetime_prior_seconds_out` across ALL finished books (regardless of `year`), and set `out->lifetime_hours = overall.total_hours + (double)lifetime_prior_seconds / 3600.0` (with overflow safety) so `lifetime_hours * 3600.0 >= year_seconds >= month_seconds` is a mathematical invariant. *(If owner picks Q2 Option B instead: drop `add_finished_book_hour_allocation()` from `bs_load_year()` so all three are strictly measured.)*
     - Update `test/test_stats_model.c:442-444` to assert `year.lifetime_hours * 3600.0 + 1.0 >= (double)year.year_seconds`.
  2. **Unify `Read Today` `> 10 s` threshold (`AUD-607`):**
     - In `src/stats_db.c:132-135` (`stats_overall`) and `src/stats_db.c:324-326` (`stats_book_activity`): replace raw per-row `active_seconds > 10` with a grouped-by-book (or logical-session) sum check: e.g., `SELECT IFNULL(SUM(day_secs),0) FROM (SELECT SUM(active_seconds) AS day_secs FROM sessions WHERE recovered=0 AND date(end_time,'unixepoch','localtime')=date('now','localtime') GROUP BY book_id HAVING SUM(active_seconds) > 10)` (and for `stats_book_activity`, `CASE WHEN SUM(...) > 10 THEN SUM(...) ELSE 0 END`). This preserves noise rejection for single `<= 10 s` accidental opens while never dropping legitimate `<= 10 s` midnight tails or split rows.
  3. **Extend `< 3`-page fallback & add `left_seconds` overflow guard (`AUD-608`):**
     - Add `static int64_t safe_seconds_from_double(double seconds)` returning `0` if `!isfinite(seconds) || seconds <= 0.0`, `INT64_MAX` if `seconds >= (double)INT64_MAX`, else `(int64_t)(seconds + 0.5)`.
     - Use `safe_seconds_from_double()` in both `estimate_prior_seconds()` and `enrich_book()` (`left_seconds`).
     - Remove the `!completed` restriction on `tracked_pages < 3 && fallback_pages_per_min > 0.0` in `enrich_book()` (`src/stats_model.c:2171`) AND apply the exact same `agg->tracked_pages < 3 && overall->pages_per_min > 0.0` guard in `add_finished_book_hour_allocation()` (`src/stats_model.c:2433-2438`).
  4. **Eliminate O(N×M) cover scans, Completed N+1 & lock-screen full-list load (`AUD-614`):**
     - Add `int bs_load_top_reading_book(bs_context *context, bs_current_book *out, int *found_out, bs_error *error)` querying `LIMIT 1` in `explorer-3.db` and enriching only that single book; call it from `src/lockscreen.c:1591`.
     - Replace `resolve_cover()`'s per-call full-library JOIN scan (`src/stats_model.c:1667-1677`) with a single optional `title_cover_index` built once per batch loader (`finished_books()`, `bs_load_reading_books()`, `bs_load_month()`) or an indexed exact/prefix lookup so coverless books never re-scan `books_impl JOIN files` N times.
     - In `bs_load_completed_books()` (`src/stats_model.c:2276-2292`), prefetch per-book progress, reading days, session counts/avg, and span dates in grouped SQL queries (reducing `4*N` queries to `O(1)` queries, matching `add_finished_book_hour_allocation()`).
  5. **Tests:** Add assertions in `test/test_stats_model.c` and `test/test_consistency.c` for: `lifetime_hours >= year_seconds/3600`, split `<= 10 s` rows summing `> 10 s` counting toward `Read Today`, completed book with 1 slow tracked page using `fallback_pages_per_min`, and `bs_load_top_reading_book()` parity with `bs_load_reading_books().books[0]`.
- **Acceptance Criteria:**
  - `year.lifetime_hours * 3600 >= year.year_seconds >= year.month_seconds` holds on all test cases.
  - Completed books with `< 3` tracked pages never explode `prior_seconds`; `left_seconds` cannot invoke float-to-int UB.
  - `bs_lockscreen_sync()` enriches at most 1 book; `bs_load_completed_books()` executes `O(1)` SQL queries regardless of finished-book count; `resolve_cover()` never executes an O(N×M) full-table scan.
- **Verification Commands:**
  ```sh
  make check
  ```

---

### WP-05 — Fix Qt6 Calendar `sourceSize` OOM, Completed Shelf Virtualization & InkView PNG Cache
- **Goal:** Prevent full-resolution cover decode & CPU pixel-inversion OOMs on Calendar, align Completed shelf portrait columns (4 cols) and virtualize large shelves with `GridView`, and eliminate duplicate full-res PNG caching in InkView.
- **Resolves:** `AUD-605` (HIGH), `AUD-615` (MEDIUM)
- **Prerequisite:** `WP-04`
- **Estimated Effort:** `M`
- **Risk / Rollback:** Low — isolated to 2 QML files and `cover_cache` in InkView.
- **Exact Files & Symbols:**
  - `qt/qml/CalendarTab.qml:241-254` (`coverImg`)
  - `qt/qml/CompletedTab.qml:12-13, 96-178` (`columns`, `Flickable`/`Grid`/`Repeater` → `GridView`)
  - `inkview/main.c:415-445` & `syslog/inkview_main.c:415-445` (`load_cover_bitmap()`)
- **Step-by-Step Instructions:**
  1. **Add `sourceSize` to `CalendarTab.qml` (`AUD-605`):**
     - In `qt/qml/CalendarTab.qml:241-254`, add:
       ```qml
       sourceSize: Qt.size(Math.max(1, Math.ceil(width)),
                           Math.max(1, Math.ceil(height)))
       ```
       (matching `OverviewTab.qml:176`, `CompletedTab.qml:139`, and `main.qml:581, 637`).
  2. **Fix `CompletedTab.qml` breakpoint & virtualize (`AUD-615`):**
     - Change line 12 from `width >= Global.dp(600) ? 6` to `width >= Global.dp(650) ? 6` (matching `StreakTab.qml:333` and InkView's 4-column portrait layout on `632 dp` PocketBook screens).
     - Replace the `Flickable { Grid { Repeater { model: tab.books ... } } }` block (`lines 96-178`) with a virtualized `GridView` (`cellWidth: tab.cellWidth + tab.gap`, `cellHeight: tab.coverHeight + Global.dp(54) + tab.gap`, `clip: true`, `boundsBehavior: Flickable.StopAtBounds`, `cacheBuffer: Math.round(height)`) so 200+ completed books decode only visible covers + 1 viewport buffer. Preserve tap → `tab.bookSelected(modelData)`.
  3. **Deduplicate InkView `LoadPNG8` cover cache (`AUD-615`):**
     - In `inkview/main.c:422-438` and `syslog/inkview_main.c`, when `dot && !strcasecmp(dot, ".png") && LoadPNG8 != NULL`, use a sentinel cache key `cache_w = 0, cache_h = 0` for both lookup and insertion so one native-resolution PNG bitmap is shared across Overview, Calendar, and Completed instead of caching 3 full-res copies.
- **Acceptance Criteria:**
  - Every `Image` loading `coverUrl` across `qt/qml/*.qml` specifies `sourceSize`.
  - `CompletedTab.qml` uses `GridView` (zero `Repeater` over `tab.books`) and renders 4 columns on `632 dp` portrait screens.
  - InkView caches each `LoadPNG8` PNG path at most once.
- **Verification Commands:**
  ```sh
  grep -n 'sourceSize' qt/qml/CalendarTab.qml
  ! grep -n 'Repeater' qt/qml/CompletedTab.qml
  make check
  cc -fsyntax-only -Wall -Wextra -Werror -std=gnu11 -DPLATFORM_FC \
    -Ithird_party/pocketbook-sdk-qt6/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local/include \
    -Isrc -Ivendor inkview/main.c
  ```

---

### WP-06 — Fix Overview/Dialog Clipping, Screen Rotation & Touch/Hardware-Key Parity
- **Goal:** Eliminate text clipping and landscape/accessibility overflow in Overview and dialogs across InkView and Qt6, implement screen rotation handling in both UIs, fix InkView's drifted Overview touch hit-target, enlarge Qt6 page dots, and add Qt6 hardware-button navigation.
- **Resolves:** `AUD-616` (MEDIUM), `AUD-617` (MEDIUM), `AUD-618` (MEDIUM), `AUD-619` (MEDIUM), `AUD-623` (MEDIUM)
- **Prerequisite:** `WP-05`
- **Estimated Effort:** `L`
- **Risk / Rollback:** Medium — layout geometry changes across `inkview/main.c`, `syslog/inkview_main.c`, `qt/qml/{OverviewTab,main}.qml`, and `qt/src/main.cpp`. Keep commits clean and verify strict `-Werror` InkView syntax.
- **Exact Files & Symbols:**
  - `inkview/main.c` & `syslog/inkview_main.c`: `overview_book_cover_h()` (new), `draw_overview()`, `pointer_up()`, `settings_layout()`, `draw_settings_dialog()`, `completed_detail_layout()`, `draw_completed_detail()`, `init_fonts()` / `reinit_screen_metrics()` (new), `main_handler()` (`EVT_ORIENTATION`)
  - `qt/qml/OverviewTab.qml`: `libraryProgressCard`, `rhythmSubCard`, page-dot `MouseArea`
  - `qt/qml/main.qml`: `Window` dimensions, `Keys.onPressed`
  - `qt/src/main.cpp`: dynamic screen geometry exposure
- **Step-by-Step Instructions:**
  1. **Fix InkView Overview undersized text boxes (`AUD-616`):**
     - In `inkview/main.c` (lines `821, 848-850, 903, 920-922, 929-931, 946, 955-969, 984-986`) and `syslog/inkview_main.c`: raise all `app.small` (`dp(16)`) box heights from `dp(14)`–`dp(16)` to `>= dp(20)` (and `app.tiny` (`dp(14)`) boxes to `>= dp(18)`), adjusting vertical rhythm spacing (`bar_h = dp(5)`, `gap_lb = dp(3)`) so labels never clip descenders or touch progress bars.
  2. **Fix Overview landscape/compact & accessibility overflow (`AUD-617`):**
     - In `inkview/main.c` & `syslog/inkview_main.c`: clip `draw_overview()` to `(0, content_top(), app.width, app.content_height - content_top())` (remembering to restore `SetClip(0, 0, app.width, app.height)` before `DrawPanel()` — do NOT regress `tools/check.sh` tripwire #5!). In landscape (`app.width > app.height`), compact `cover_h` / top padding proportionally so `b_card_y + b_card_h <= app.content_height - dp(8)` with zero clipping.
     - In `qt/qml/OverviewTab.qml`: add `clip: true` to `libraryProgressCard` and `rhythmSubCard`; compute `topH` and `rhythmSubCard.height` from `Math.max(..., <children implicitHeight + padding>)` so `Flickable` scrolls cleanly on landscape screens or 1.4× `FontStyles.fontScale` instead of overlapping borders/footer.
  3. **Handle screen rotation (`AUD-618`):**
     - In `inkview/main.c` & `syslog/inkview_main.c`: extract screen/font initialization into `reinit_screen_metrics()` (closes old fonts if non-NULL, frees `cover_cache` bitmaps, re-reads `ScreenWidth()`/`ScreenHeight()`/`PanelHeight()`, reopens fonts, saves screen size via `bs_lockscreen_save_screen_size()`), call it from `EVT_INIT` AND on `EVT_ORIENTATION` followed by `draw()`.
     - In `qt/src/main.cpp` & `qt/qml/main.qml`: expose dynamic `screenW`/`screenH` via a `QObject` property updated on `QScreen::geometryChanged` (or bind `Window` to `Screen.width` / `Screen.height - panelH` using `QtQuick.Window`) so rotation resizes QML cleanly.
  4. **Fix InkView hit-target drift, Qt6 dot hit area & hardware keys (`AUD-619`):**
     - In `inkview/main.c` & `syslog/inkview_main.c`: add `static int overview_book_cover_h(void)` returning the exact drawn cover height (`dp(132)` in portrait, scaled in landscape), use it in BOTH `draw_overview()` and `pointer_up()`, and add tap handling on the Overview page-dot row.
     - In `qt/qml/OverviewTab.qml:254-268`: wrap each `8×8 dp` visual dot inside a `Global.dp(28) × Global.dp(28)` transparent touch target `Item` with `MouseArea { anchors.fill: parent }`.
     - In `qt/qml/main.qml:158-167`: handle `Qt.Key_Left`/`Qt.Key_Right` (switch active tab when no dialog is open), `Qt.Key_PageUp`/`Qt.Key_PageDown` (page active tab's books/months/completed), and `Qt.Key_Menu` (toggle `settingsDialog`).
  5. **Fix InkView Settings & Completed detail clamping (`AUD-623`):**
     - In `inkview/main.c` & `syslog/inkview_main.c`: clamp `header_h >= dp(60)` in `settings_layout()`, apply `SetClip` + `DOTS` around each Settings description, and in `draw_completed_detail()` clip the right-column stats block to `layout.y + layout.h - dp(12)` (reducing title/author caps proportionally when `wanted_h > max_h`).
- **Acceptance Criteria:**
  - `grep -n 'int cover_h = dp(165)' inkview/main.c syslog/inkview_main.c` returns empty.
  - `EVT_ORIENTATION` is handled in both `inkview/main.c` and `syslog/inkview_main.c`.
  - No `app.small` text box in `draw_overview()` is `< dp(20)` and no `app.tiny` box is `< dp(18)`.
  - `tools/check.sh` tripwire #5 (`SetClip`) continues to pass.
- **Verification Commands:**
  ```sh
  ! grep -n 'int cover_h = dp(165)' inkview/main.c syslog/inkview_main.c
  grep -n 'EVT_ORIENTATION' inkview/main.c syslog/inkview_main.c
  sh tools/check.sh
  cc -fsyntax-only -Wall -Wextra -Werror -std=gnu11 -DPLATFORM_FC \
    -Ithird_party/pocketbook-sdk-qt6/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local/include \
    -Isrc -Ivendor inkview/main.c
  ```

---

### WP-07 — Fix Settings & Streak Error Handling and Resolve `"Streak"` Tab Identity
- **Goal:** Stop masking Autostart errors for KOReader/third-party users, surface Lock Screen toggle/sync/unload errors cleanly in both UIs without silent stalls, fix Streak error masking and wrong-year/dead-end fallbacks, and resolve the `"Streak"` tab showing zero streak metrics.
- **Resolves:** `AUD-620` (MEDIUM), `AUD-621` (MEDIUM), `AUD-622` (MEDIUM)
- **Prerequisite:** `WP-06` + Human Decision **Q1** (default applied if unspecified)
- **Estimated Effort:** `M`
- **Risk / Rollback:** Low — isolated to UI views, `StatsBridge`, and `inkview/main.c` (+ `syslog/` mirrors).
- **Exact Files & Symbols:**
  - `qt/qml/main.qml:426-475` (`settingsDialog`), `qt/qml/StreakTab.qml:36, 169-244, 340-375`
  - `qt/src/stats_bridge.h`, `qt/src/stats_bridge.cpp:336-348`, `syslog/stats_bridge.cpp:364-386`
  - `inkview/main.c:1033-1049, 1273-1305, 2608-2625, 2808-2836`, `syslog/inkview_main.c`
- **Step-by-Step Instructions:**
  1. **Fix Settings error handling & feedback (`AUD-620`):**
     - In `qt/qml/main.qml:426-442`: split the third-party reader informational note (`visible: isThirdPartyNote && !settingsDialog.status.enabled`) and the failure error text (`visible: settingsDialog.status.message !== "" && settingsDialog.status.error !== 0`, or when `bs_autostart_set()` failed) into **two distinct `StyledText` items** so real write errors are never hidden by `"KOReader is registered..."`.
     - In `qt/src/stats_bridge.h` + `qt/src/stats_bridge.cpp` + `syslog/stats_bridge.cpp`: add `Q_PROPERTY(QString lockScreenError READ lockScreenError NOTIFY lockScreenCardChanged)`, set it when `bs_lockscreen_set_enabled()`, `bs_lockscreen_sync()`, or `bs_lockscreen_unload()` fails (clearing on success), and display it below the Lock screen toggle in `qt/qml/main.qml`.
     - In `inkview/main.c:2608-2625` & `syslog/inkview_main.c`: show `ShowHourglass()` before `bs_lockscreen_sync()`/`bs_lockscreen_unload()`, call `HideHourglass()` after, and check both return values — showing `Message(ICON_WARNING, "Lock screen", ...)` on failure.
  2. **Fix Streak error masking, wrong-year fallback & dead-end graph (`AUD-621`):**
     - In `qt/qml/StreakTab.qml`: add local `property string yearError: ""`, capture `yearError = stats.lastError` immediately after `stats.year(yearNum)` (before `loadCardYear()` / `loadGraphSeries()`), bind `hasError` to `yearError !== ""`, and add `property bool cardYearFailed: false` so a failed past-year `loadCardYear()` renders a clean `"Could not load year"` placeholder instead of silently showing the wrong year's heatmap squares.
     - In `inkview/main.c` & `syslog/inkview_main.c`:
       - In `pointer_up()` (`2808-2836`): load `bs_load_daily_series()` into a stack-local `bs_daily_series next;` and ONLY copy `app.daily_series = next;` + `app.graph_end_date` when `rc == 0` (leaving existing data and working arrows intact on transient `SQLITE_BUSY`, optionally showing a brief `Message`).
       - In `streak_card_year()` (`1033-1049`): return `NULL` when loading a past year fails, and have `draw_streak()` render a muted `"Could not load year"` inside the heatmap card instead of silently returning `&app.year`.
  3. **Resolve `"Streak"` tab zero-streak contradiction (`AUD-622`, Q1):**
     - **Default (Q1 Option A):** Restore a single compact centered status strip (`"Current streak: Xd  ·  Best streak: Yd"`) directly between the 6-KPI grid and the two cards in BOTH `qt/qml/StreakTab.qml` and `inkview/main.c` (+ `syslog/inkview_main.c`), using `currentStreak` and `longestStreak` already computed by `bs_load_year()`. *(If owner selects Q1 Option B instead: rename tab `"Streak"` → `"Activity"` in both UIs and drop the 6 unused streak fields from `StatsBridge`.)*
- **Acceptance Criteria:**
  - Autostart errors on KOReader systems are displayed verbatim in Qt6 Settings.
  - Lock screen save/sync/unload failures surface user-visible error messages in both Qt6 and InkView.
  - `StreakTab.qml` no longer masks `stats.year()` errors behind `loadGraphSeries()`, and InkView graph navigation cannot trap the user with disabled arrows on transient DB error.
  - `"Streak"` tab either displays live current & best streak metrics (Option A) or is renamed with dead streak exports removed (Option B).
- **Verification Commands:**
  ```sh
  sh tools/check.sh
  cc -fsyntax-only -Wall -Wextra -Werror -std=gnu11 -DPLATFORM_FC \
    -Ithird_party/pocketbook-sdk-qt6/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local/include \
    -Isrc -Ivendor inkview/main.c
  ```

---

### WP-08 — Wire `syslog/` Into `Makefile`, `make check` & `tools/check.sh`, and Fix `syslog/telemetry.c` Bugs
- **Goal:** Eliminate blind spots in the diagnostic `syslog/` build by integrating its unit tests, syntax checks, hardfp recipe, and regression tripwires into `Makefile` / `tools/check.sh`, and fix the 3 C defects in `syslog/telemetry.c`.
- **Resolves:** `AUD-625` (MEDIUM), `AUD-633` (LOW)
- **Prerequisite:** `WP-07`
- **Estimated Effort:** `M`
- **Risk / Rollback:** Low — strictly scoped to `Makefile`, `tools/check*.sh`, and `syslog/telemetry.c`; never leaks `syslog/` into production targets.
- **Exact Files & Symbols:**
  - `Makefile`: add `test-syslog`, `hardfp-syslog`, `package-syslog` targets; hook `test-syslog` (normal + ASan/UBSan) into `check`
  - `tools/check.sh`: include `syslog/` in OTA/branding/CLOCK_BOOTTIME/SetClip tripwires, and add an explicit isolation tripwire asserting `BEYONDSTATS_SYSLOG` / `telemetry.h` never appear in `src/`, `qt/`, `inkview/`, or root `CMakeLists.txt`
  - `tools/check_hardfp_symbols.sh`: scan `syslog/inkview_main.c` in addition to `inkview/*.c`
  - `syslog/telemetry.c`: `sample_process_stat()` (`rparen + 1`), `bs_telemetry_log()` (valid JSON on truncation), `append_line()` (`flock()` rotation)
  - `syslog/test_telemetry.c`: add test cases for truncated `/proc/self/stat` edge and oversized `> 4096`-byte payload JSON validity
- **Step-by-Step Instructions:**
  1. **Fix `syslog/telemetry.c` (`AUD-633`):**
     - Line `261`: change `sscanf(rparen + 2, "%*c ...")` to `sscanf(rparen + 1, " %*c ...")` (eliminating 1-byte OOB when `rparen[1] == '\0'`).
     - Lines `388-393`: when `n >= (int)sizeof(line)`, emit a valid truncated JSONL record (e.g., `snprintf(line, sizeof(line), "{\"ts\":\"%s\",\"src\":\"%s\",\"event\":\"%s\",\"truncated\":true}\n", ...)` instead of slicing mid-JSON).
     - Lines `309-315` (`append_line()`): open a sibling lockfile (`<log_dir>/syslog.lock`) with `flock(fd, LOCK_EX)` around the `stat() >= 2 MiB` + `rename()` + `open(O_APPEND)` critical section so concurrent daemon + UI logging cannot clobber `syslog.jsonl.old`.
  2. **Wire `syslog/` into `Makefile` & tripwires (`AUD-625`):**
     - Add `test-syslog` target compiling & running `syslog/test_telemetry.c` + `syslog/telemetry.c` under both normal and ASan/UBSan `-Wall -Wextra -Werror`, and invoke it from `make check`.
     - Add `hardfp-syslog` target mirroring `hardfp` with `-DBEYONDSTATS_SYSLOG=1 -Isyslog`, compiling `syslog/inkview_main.c`, `syslog/daemon.c`, and `syslog/telemetry.c` cleanly into `build-hardfp-syslog/beyondstats-inkview-hardfp`.
     - Update `tools/check.sh` to check `syslog/` for `CLOCK_BOOTTIME`, `SetClip`, branding, and removed OTA paths, AND add a dedicated zero-telemetry isolation tripwire for `src/ qt/ inkview/ CMakeLists.txt`.
     - Update `tools/check_hardfp_symbols.sh:8` to scan `inkview/*.c syslog/inkview_main.c`.
- **Acceptance Criteria:**
  - `make check` builds and runs `syslog/test_telemetry.c` under both normal and ASan/UBSan `-Werror`.
  - `tools/check.sh` enforces zero telemetry in `src/`/`qt/`/`inkview/` and checks `syslog/` against all regression tripwires.
  - `syslog/telemetry.c` has zero `rparen + 2`, produces valid JSONL on `> 4096`-byte inputs, and serializes log rotation with `flock()`.
- **Verification Commands:**
  ```sh
  ! grep -n 'rparen + 2' syslog/telemetry.c
  make test-syslog
  make check
  ```

---

### WP-09 — Clean Up Orphaned `sdk/`, Repo Binary Bloat, Hardfp Vendor Caching, VCS Rules, `LICENSE` & Lint Gates
- **Goal:** Resolve the unwired `sdk/` directory (2 broken symlinks + proprietary binary licensing), rein in 191.91 MiB `to_install/` growth, isolate hardfp vendor compilation with `-w` caching, clean stale `.gitattributes`/`.gitignore`/`deploy`, restore canonical SPDX `MIT` `LICENSE`, and wire containerized `shellcheck` / `qmllint` checks.
- **Resolves:** `AUD-624` (MEDIUM), `AUD-628` (MEDIUM), `AUD-639` (LOW), `AUD-640` (LOW), `AUD-641` (LOW), `AUD-642` (LOW)
- **Prerequisite:** `WP-08` + Human Decisions **Q3**, **Q4**, **Q5** (defaults applied if unspecified)
- **Estimated Effort:** `M`
- **Risk / Rollback:** Low–Medium — touches build/VCS metadata and archive pruning; confirm GitHub Releases backup before pruning `to_install/archive/`.
- **Exact Files & Symbols:**
  - `sdk/` (per Q4), `Makefile`, `CMakeLists.txt`, `syslog/CMakeLists.txt`
  - `to_install/archive/`, `docs/repomix-output.xml` (per Q3)
  - `.gitattributes:5,8`, `.gitignore:3,7`
  - `LICENSE:24-33`, `README.md` (per Q5)
  - `src/lockscreen.c:623-638` (document or tighten user-font trust boundary if desired)
- **Step-by-Step Instructions:**
  1. **Resolve orphaned `sdk/` (`AUD-624`, Q4):**
     - **Default (Q4 Option A):** `git rm -r sdk/` so gitignored `third_party/pocketbook-sdk-qt6` populated by pinned `make sdk` is the single SDK source of truth (eliminating broken symlinks and proprietary `.so`/`.a` redistribution). *(If owner picks Option B: delete broken symlinks, `sdk/example/`, `sdk/.github/`, `sdk/tools/`, `hglog`, `.gdbinit`, add PocketBook SDK license notice, and update `Makefile`, `CMakeLists.txt`, `syslog/CMakeLists.txt` to point at `sdk/`.)*
  2. **Reign in `to_install/` & `repomix-output.xml` bloat (`AUD-628`, Q3):**
     - **Default (Q3 Option A):** Confirm prior releases are archived on GitHub Releases, then `git rm -r` obsolete `to_install/archive/BeyondStats-f*` directories and `.rar` files (retaining `to_install/live/`, `to_install/to_syslog/`, `to_install/README_FIRST.txt`, and `to_install/archive/original-upstream-v1.4.5/`). Remove tracked `docs/repomix-output.xml` (`git rm docs/repomix-output.xml`) and add `docs/repomix-output.xml` to `.gitignore` with a `make repomix` convenience target for on-demand generation.
  3. **Cache hardfp vendor `.o` objects with `-w` (`AUD-639`):**
     - In `Makefile` `hardfp` (and `hardfp-syslog`) targets, compile `vendor/sqlite3.c`, `vendor/miniz.c`, and `vendor/stb_impl.c` into `build-hardfp/vendor/*.o` with `-w` (skipping rebuild when `.o` is newer than source), then link project sources compiled with `$(CFLAGS) -Wall -Wextra -Werror`.
  4. **Clean `.gitattributes`, `.gitignore` & harden `deploy` (`AUD-640`):**
     - Remove deleted `activate-release` entries from `.gitattributes:5,8`.
     - Replace `.gitignore:7` (`!to_install/archive/beyondstats-v1.5.6-fork.59/BeyondStats.app`) with `!to_install/**/BeyondStats.app`.
     - In `Makefile` `deploy` (`220-231`): verify `$(DEVICE)/applications` exists up front and run `sha256sum -c SHA256SUMS` / `SCRIPTS.SHA256` on the copied device files before `sync`.
  5. **Restore canonical SPDX `MIT` `LICENSE` (`AUD-641`, Q5):**
     - Remove lines `22-33` from `LICENSE` so it matches canonical SPDX `MIT`; move factual AI-development attribution (without third-party `(c)` copyright claims) to `README.md`.
     - Document the read-only `/ebrmain/fonts/` primary path vs user-writable `/mnt/ext1/system/fonts/` fallback in `src/lockscreen.c:623` (or restrict fallback to read-only firmware fonts if owner prefers strict untrusted-font defense).
  6. **Add containerized `shellcheck` & `qmllint` targets (`AUD-642`):**
     - Add a `lint-qml` target in `Makefile` running `qmllint` inside `$(QT_IMG)` over `qt/qml/*.qml` (if available in the builder image) and document/wire `shellcheck` into the build toolchain so `make check` warns visibly when `shellcheck` is skipped rather than failing silently.
- **Acceptance Criteria:**
  - Zero broken symlinks in repo (`find . -xtype l` excluding `.git` / `third_party` / `build*` returns empty).
  - `LICENSE` is pure canonical MIT (21 lines, zero `(c)` AI vendor claims).
  - `.gitattributes` has zero `activate-release` lines; `.gitignore` un-ignores all `to_install/**/BeyondStats.app`.
  - `make hardfp` builds cleanly with `-Werror` on project files while vendor amalgamations compile with `-w`.
- **Verification Commands:**
  ```sh
  ! grep -n 'activate-release' .gitattributes
  ! grep -n 'DeepMind\|Anthropic\|DeepSeek' LICENSE
  find . -maxdepth 6 -not -path './.git*' -not -path './third_party*' -not -path './build*' -xtype l
  make check
  ```

---

### WP-10 — Core & UI Polish, Dead-Code Sweep, Cover Hardening & Test-Seam Reliability
- **Goal:** Close all remaining LOW hardening, dead-code, UX-parity, runtime-root, and test-reliability findings before final documentation and release packaging.
- **Resolves:** `AUD-631` (LOW), `AUD-632` (LOW), `AUD-634` (LOW), `AUD-635` (LOW), `AUD-636` (LOW), `AUD-637` (LOW), `AUD-638` (LOW)
- **Prerequisite:** `WP-09`
- **Estimated Effort:** `L`
- **Risk / Rollback:** Low — incremental hardening and polish; keep each sub-group clean and verified via `make check`.
- **Exact Files & Symbols:**
  - `src/stats_model.c`: ZIP64 ratio checks (`593, 985, 1448`), `extract_fb2_cover()` (`allow_webp`, drop unused `ext`), `cbz_safe_entry_name()` / `is_cbz_junk_entry()`
  - `src/daemon.c`, `syslog/daemon.c`, `test/test_daemon.c`, `src/lockscreen.c:1729-1756`: clock seam, `gap < idle_secs` unification, `last_cpu_{awake,boot}` reset, PID-qualified fuzz paths
  - `src/stats_db.c:104, 132` (`q_int64()`), `src/lockscreen.h:54` (comment), `src/app_icons.c:124` (`O_EXCL | O_NOFOLLOW`)
  - `src/paths.c`, `src/daemon.h`, `src/lockscreen.c`, `src/autostart.c`, `src/updater.c`: shared runtime `bs_install_root()` helper
  - `inkview/main.c`, `syslog/inkview_main.c`, `inkview/hardfp_stubs.c`: `PartialUpdate()`/`SoftUpdate()` micro-interactions, `short_title()` UTF-8 boundary fix, `invert_bitmap()` `size_t`, drop `content_h` & `STUB(StringWidth)`
  - `qt/qml/{beyondstats.qrc,OverviewTab.qml,CalendarTab.qml,CompletedTab.qml,main.qml}`, `qt/src/{installer.h,stats_bridge.h,stats_bridge.cpp,main.cpp}`, `syslog/stats_bridge.cpp`: remove dead QRC BMPs & `updateDetail`/`BS_UPDATE_ERR_INSTALL`, add rollover timers to Overview/Calendar, add Overview monogram fallback & Completed header, unify `Read Today` `< 60 s` display (`< 1m`) & capitalization, fix `InvertedCoverProvider` `QUrl` handling
- **Step-by-Step Instructions:**
  1. **Cover-parser hardening (`AUD-631`):** Replace `stat.m_uncomp_size > (mz_uint64)stat.m_comp_size * 200 + 65536` at all 3 sites (`src/stats_model.c:594, 986, 1449`) with `stat.m_uncomp_size > 65536 && (stat.m_uncomp_size - 65536) / 200 > stat.m_comp_size`; honor `allow_webp` in `extract_fb2_cover()` and drop unused `ext_out`; merge duplicated `__MACOSX`/`._` checks in `cbz_safe_entry_name()`/`is_cbz_junk_entry()`.
  2. **Test seams & fuzz temp hygiene (`AUD-632`):** Extract `daemon_eval_cpu_activity(uint64_t cpu_delta, int64_t awake_dt, int64_t boot_dt, uint64_t vcsw_delta, int session_broken, int wake_anchor, int64_t gap)` into a unit-testable helper tested deterministically in `test/test_daemon.c` (covering `susp_dt > 3` and `wake_housekeeping` with zero `usleep()`); qualify `bs_fuzz_lockscreen_render()` temp paths (`src/lockscreen.c:1729, 1754`) with `(long)getpid()`.
  3. **Core consistency & hygiene (`AUD-634`):** Align exit/close credit in `daemon.c`/`syslog/daemon.c` to `gap < idle_secs` matching `gap >= idle_secs`; zero `last_cpu_awake = 0; last_cpu_boot = 0;` on `!active`; add `q_int64()` in `src/stats_db.c` for `total_pages_turned` and `today_secs`; update `src/lockscreen.h:54` comment to portrait-only; add `O_EXCL | O_NOFOLLOW` to `write_atomic()` in `src/app_icons.c:124`.
  4. **InkView partial refresh & Qt6 midnight rollover (`AUD-635`):** Add `redraw_rect(x, y, w, h)` using `PartialUpdate()` for InkView heatmap day selection, graph bar selection, and Settings toggle redraws; add 60 s `dayRolloverTimer` to `OverviewTab.qml` and `CalendarTab.qml` (advancing `year`/`month` if user was viewing the current month across midnight).
  5. **UI parity polish (`AUD-636`):** Add bordered monogram cover fallback in `OverviewTab.qml:165-182`; add `"N completed books"` header to `CompletedTab.qml`; align `Read Today` `< 60 s` formatting (`"< 1m"` for `11..59 s`) and `"Read Today"` casing across Overview and Lock Screen; align donut track color, bold peak row in InkView, `CalendarTab.qml:239` `Math.max(0, grid.cw - Global.dp(30))`, and tap guard `bookCount > 0`.
  6. **Dead assets & edge-case sweep (`AUD-637`):** Remove `<file>beyondstats.bmp</file>` and `<file>beyondstats_f.bmp</file>` from `qt/qml/beyondstats.qrc` and update `qt/src/installer.h` comment; remove dead `updateDetail` `Q_PROPERTY` and `BS_UPDATE_ERR_INSTALL` case from `StatsBridge` (and `syslog/stats_bridge.cpp`); remove unused `dialog_layout.content_h` and `STUB(StringWidth)`; step back past UTF-8 continuation bytes (`(dst[len] & 0xC0) == 0x80`) in `short_title()`; use `size_t` in `invert_bitmap()`; fix `InvertedCoverProvider` (`qt/src/main.cpp:42-43`) to decode via `QUrl(id)` or `QByteArray::fromPercentEncoding()` on a file path directly without fragment truncation.
  7. **Runtime `BEYONDSTATS_INSTALL_ROOT` helper (`AUD-638`):** Add `const char *bs_install_root(void)` (reading `BEYONDSTATS_INSTALL_ROOT`, defaulting to `"/mnt/ext1"`) and route `STATS_DIR`, `GLOBAL_CFG_PATH`, `SYSTEM_RESOURCES_DIR`, `AUTOSTART_DISABLED`, and `updates-disabled` through it when not explicitly overridden by test macros.
- **Acceptance Criteria:**
  - All 3 ZIP64 ratio checks are overflow-free; `bs_fuzz_lockscreen_render()` uses PID-qualified temp paths.
  - `qt/qml/beyondstats.qrc` contains zero `.bmp` entries; `updateDetail` and `STUB(StringWidth)` are removed.
  - `make check` (including ASan/UBSan + fuzz smoke + `test-syslog`) passes 100% cleanly.
- **Verification Commands:**
  ```sh
  ! grep -n '\.bmp' qt/qml/beyondstats.qrc
  ! grep -n 'updateDetail' qt/src/stats_bridge.h qt/src/stats_bridge.cpp syslog/stats_bridge.cpp
  ! grep -n 'STUB(StringWidth)' inkview/hardfp_stubs.c
  make check
  ```

---

### WP-11 — Synchronize Documentation, Third-Party Credits & Screenshots
- **Goal:** Eliminate all 5 verified doc-vs-code mismatches across user and contributor documentation.
- **Resolves:** `AUD-627` (MEDIUM)
- **Prerequisite:** `WP-10`
- **Estimated Effort:** `S`
- **Risk / Rollback:** Negligible — documentation and screenshots only.
- **Exact Files & Symbols:**
  - `syslog/README.md:5`
  - `docs/BUILDING.md:38, 142, 168`
  - `README.md:13-15, 126-127, 153-154`
  - `FORK_CHANGES.md:19`
  - `docs/HANDOVER.md`
  - `docs/images/overview.png`, `docs/images/streak.png`
- **Step-by-Step Instructions:**
  1. Update `syslog/README.md:5` to reference the current syslog package filename & SHA-256 (updated once finalized in `WP-12`).
  2. Update `docs/BUILDING.md:168` to state `Tr` provides English date/duration helpers (removing the obsolete DE/EN claim), and align `docs/BUILDING.md:38, 142` and `README.md:127` with the `WP-09` SDK path decision (`Q4`).
  3. Add `stb_image` v2.30 and `stb_truetype` v1.26 (public domain / MIT) to `README.md:126, 153-154` and `FORK_CHANGES.md:19`.
  4. Recapture `docs/images/overview.png` and `docs/images/streak.png` on-device after `WP-12` deploys (or note pending device capture explicitly until hardware smoke finishes).
  5. Verify zero personal usernames or local filesystem paths across all updated docs.
- **Acceptance Criteria:**
  - `docs/BUILDING.md` has zero `DE/EN` claims.
  - `README.md` and `FORK_CHANGES.md` credit `stb_image` and `stb_truetype`.
  - `syslog/README.md` cites the exact current `to_install/to_syslog/` ZIP and SHA-256.
- **Verification Commands:**
  ```sh
  ! grep -n 'DE/EN' docs/BUILDING.md
  grep -n 'stb_image' README.md FORK_CHANGES.md
  ! grep -rnE '(/Users/|/Desktop/|Desktop\\)' README.md FORK_CHANGES.md docs/ syslog/README.md
  ```

---

### WP-12 — Build, Verify & Package Fresh ARM Release Bundles (`live` + `syslog`)
- **Goal:** Ship all Run 9 and Audit 6 (`WP-01`..`WP-11`) fixes into freshly compiled, checksum-verified `to_install/live/` and `to_install/to_syslog/` ARM EABI5 packages.
- **Resolves:** `AUD-626` (MEDIUM)
- **Prerequisite:** `WP-11` (all prior WPs committed and `make check` green)
- **Estimated Effort:** `M`
- **Risk / Rollback:** Low — rebuilds release binaries from verified source; previous release remains tagged in git / GitHub Releases.
- **Exact Files & Symbols:**
  - `VERSION`
  - `to_install/live/` (`BeyondStats.app`, `beyondstats/`, `icons/`, `BeyondStats-f<N>.zip`, `BUILD_INFO.txt`)
  - `to_install/to_syslog/` (`BeyondStats.app`, `beyondstats/`, `icons/`, `BeyondStats-f<N+1>-syslog.zip`, `BUILD_INFO.txt`)
  - `to_install/README_FIRST.txt`, `syslog/README.md:5`, `docs/HANDOVER.md`
- **Step-by-Step Instructions:**
  1. Run `make check` on the clean tree and confirm 100% PASS (tripwires, `sh -n`, 10 host suites, `test-syslog`, ASan/UBSan suites, ASan/UBSan fuzz smoke).
  2. Bump `VERSION` to `f<commit_count>` (`BeyondStats-f<N>`).
  3. Cross-compile all 3 ARM EABI5 binaries (`beyondstats-qt-softfp`, `beyondstats-inkview-softfp`, `beyondstats-inkview-hardfp`) for `live` (`make qt && make hardfp && make package`) and for `syslog` (`syslog/CMakeLists.txt` + `make hardfp-syslog && make package-syslog`).
  4. Verify on BOTH bundles:
     - `file` reports ARM EABI5 dynamic executables (softfp vs hardfp).
     - `sha256sum -c SHA256SUMS` and `SCRIPTS.SHA256` PASS.
     - `python3 -m zipfile -t BeyondStats-*.zip` PASS.
     - `strings` on all 3 `to_install/live/` binaries returns **0 matches** for `syslog.jsonl`, `bs_telemetry`, or German UI strings.
  5. Update `to_install/live/BUILD_INFO.txt`, `to_install/to_syslog/BUILD_INFO.txt`, `to_install/README_FIRST.txt`, `syslog/README.md:5`, and `docs/HANDOVER.md` with exact commit hashes and ZIP SHA-256 digests.
- **Acceptance Criteria:**
  - `to_install/live/` and `to_install/to_syslog/` match current `HEAD` with 100% verified checksums and zero telemetry in `live`.
  - All 42 findings (`AUD-601`..`AUD-642`) are closed.
- **Verification Commands:**
  ```sh
  make check
  (cd to_install/live/beyondstats/releases/"$(cat VERSION)" && sha256sum -c SHA256SUMS && sha256sum -c SCRIPTS.SHA256)
  ! strings to_install/live/beyondstats/releases/"$(cat VERSION)"/beyondstats-* | grep -E 'syslog\.jsonl|bs_telemetry'
  ```

---

## 6. Test Strategy & Golden-Path On-Device Smoke Test (PB619 / Era)

### Automated Host Gate (Required After Every WP)
- `make check` — runs all `tools/check.sh` tripwires (including `CLOCK_BOOTTIME` in `src/daemon.c` + `src/lockscreen.c` + `syslog/daemon.c` and zero-telemetry isolation), `tools/check_hardfp_symbols.sh` (including `syslog/inkview_main.c`), `sh -n`, all 10 host C suites + `test_launcher.sh` + `test-syslog`, all ASan/UBSan `-Wall -Wextra -Werror` suites, and normal + ASan/UBSan `fuzz-smoke`.

### On-Device PocketBook Golden-Path Smoke Test (After `WP-12`)
1. **Live Upgrade Handoff (No Reboot):** Copy `to_install/live/{BeyondStats.app, beyondstats/, icons/}` over USB to `applications/`; eject safely. Open BeyondStats and verify upgraded daemon replaces old daemon cleanly and owl launcher icon renders.
2. **Mid-Book UI Switch & Resident Reader Resume (`AUD-601`, `AUD-602`, `AUD-609`):** Open an EPUB in `eink-reader`, read 3+ pages (~2 min), switch to BeyondStats UI without closing the book, check Overview (verify lock-screen BMP renders **once**, not twice — `AUD-611`), exit BeyondStats UI, and return directly to the open book in `eink-reader`. Read 4+ more pages (~3 min), then close the book. Reopen BeyondStats and confirm **all ~5 min** were recorded with zero lost post-UI reading time.
3. **Buffered Midnight / Sleep-Break Continuity (`AUD-603`, `AUD-610`):** Leave a book open across a >6-minute lock/sleep break (and across midnight if testing overnight), read 3+ pages after waking, briefly open BeyondStats UI, then resume reading. Verify distinct sessions are preserved without overwriting Day-1 or losing Day-2 seconds, and verify idle awake book screen does NOT accrue phantom reading time.
4. **Lock-Screen Throttle, Accuracy & Last-Book Cleanup (`AUD-604`, `AUD-613`):** With Lock Screen card enabled, read for 20+ real minutes with normal screen-off/suspend pauses between pages — confirm lock-screen `Read today`, `Time read`, and `Time left` refresh after ~15 real minutes (not hours). Mark the only active book finished and confirm the stale finished book is cleared from the lock screen.
5. **Overview, Streak, Calendar & Completed UI Verification (`AUD-605`, `AUD-606`, `AUD-615`..`AUD-623`):**
   - **Overview:** Verify zero text clipping in `LIBRARY PROGRESS`, `Lifetime reading`, `Pages turned`, and `WHEN YOU READ`; test book-pager swipe/tap + dot taps + physical buttons; rotate portrait ↔ landscape and confirm clean re-layout and accurate touch targets.
   - **Streak:** Confirm `Lifetime >= This Year >= This Month`, verify streak readout (per Q1), test `<`/`>` paging on both 1-month heatmap and 7-day bar graph.
   - **Calendar:** Open a busy reading month in BOTH light and inverted dark mode; confirm fast scrolling and zero memory spike (`sourceSize` active).
   - **Completed:** Confirm 4-column portrait shelf, smooth scrolling on large libraries, and clean `"Book details"` popup without clipping.
   - **Settings:** Toggle Autostart, Lock Screen card, and Automatic Updates; confirm Settings fits cleanly in landscape with no `"Settings"`/`"Tracking"` overlap and surfaces real errors if a file is read-only.
6. **Check-Only Update Notifier:** With Wi-Fi connected, tap **Settings → Check now** and also test closing BeyondStats mid-check; confirm clean status/popup within 10 s and clean exit with zero Wi-Fi disconnect or hang.
