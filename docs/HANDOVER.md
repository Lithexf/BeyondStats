# BeyondStats — Engineering Handover

**Date:** 2027-01-02  
**Repository:** `https://github.com/Lithexf/BeyondStats`  
**Plans:** [audit/RESOLUTION_PLAN_6.md](../audit/RESOLUTION_PLAN_6.md) (completed across WP-01..WP-12),
[audit/RESOLUTION_PLAN_5.md](../audit/RESOLUTION_PLAN_5.md) (completed; see [audit/AUDIT_5_CLOSURE.md](../audit/AUDIT_5_CLOSURE.md)),
[audit/RESOLUTION_PLAN_4.md](../audit/RESOLUTION_PLAN_4.md) (completed),
[audit/RESOLUTION_PLAN_v2.md](../audit/RESOLUTION_PLAN_v2.md) (superseded), and
[audit/RESOLUTION_PLAN.md](../audit/RESOLUTION_PLAN.md) (v1)

## `BeyondStats-f215` live & `BeyondStats-f216-syslog` builds — Run 9 Fix & Audit 6 Full Remediation (`WP-01`..`WP-12`, 2027-01-02, `80adccd`..`a9b3b97`)

- **Run 9 phantom reading & ETA fix (`80adccd`):**
  - Added awake-CPU rate filtering (`CLOCK_MONOTONIC` vs `CLOCK_BOOTTIME`) in `src/daemon.c` & `syslog/daemon.c` so slow awake idle heartbeats never credit phantom reading time, plus `< 3`-page ETA fallback in `src/stats_model.c`, and archived `syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl`.
- **Audit 6 (`audit/AUDIT_REPORT_6.md` & `audit/RESOLUTION_PLAN_6.md`, `62bde1e`..`c9d9b17`) — all 12 work packages executed with human decisions Q1–Q5 honored:**
  - **WP-01 (`efcdeca` — Daemon/UI lifecycle & resume hardening):** Atomic `UI_ACTIVE_FILE` writes with `/proc/<pid>/cmdline` verification, `SIGUSR1` instant daemon wakeup on UI hide/exit + 1 s awake fail-safe poll when reader stays resident, overflow-safe `cpu_active` vs `cpu_resume_active` split, InkView `EVT_REPAINT` separation + background timer cancellation, and Qt `ApplicationActive` guard.
  - **WP-02 (`43f5087` — Tracker session durability):** Anchor-row-guarded `find_latest_session_row()` widening for buffered midnight splits and `int tracker_flush()` gating `tracker_break_session()` state advancement on flush success.
  - **WP-03 (`9b0aeaa` — Lock-screen clock, concurrency & image hardening):** `CLOCK_BOOTTIME` 15-min throttle (enforced by `tools/check.sh`), 3-level sync force enum (`NORMAL` / `BYPASS_THROTTLE` / `FORCE_REDRAW`), `O_EXCL|O_NOFOLLOW` `write_cfg()`, `flock` around config updates, quantized `< 60 s` duration signatures, stale lock-screen cleanup when last active book finishes, `INT64_MAX`-saturated totals, and pre-decode `stbi_info_from_memory()` (`<= 4096 px`, `<= 16 MP`) guard.
  - **WP-04 (`5d60871` — Stats math & query performance):** Grouped-by-book `HAVING SUM(active_seconds) > 10` in `stats_db.c`, overflow-safe `safe_seconds_from_double()`, `< 3`-page fallback for completed books, finished-book `prior_seconds` included in `lifetime_hours` (`Lifetime >= This Year >= This Month`, Q2), `bs_load_top_reading_book()` (`LIMIT 1`), lazy `cover_title_index`, and O(1) bulk `prefetch_completed_aggs()`.
  - **WP-05 (`f48323a` — Memory & virtualization):** Added `sourceSize` to `CalendarTab.qml` covers, 4-column portrait breakpoint (`650 dp`) + virtualized `GridView` in `CompletedTab.qml`, and deduplicated InkView `LoadPNG8` cover cache.
  - **WP-06 (`8df498e` — Layout, rotation & navigation):** Fixed InkView Overview text heights, landscape scaling & clipping, added `reinit_screen_metrics()` / `EVT_ORIENTATION` + Qt6 `QScreen::geometryChanged` rotation support, shared `overview_book_cover_h()` + dot taps, `28×28 dp` Qt6 dot hitboxes, Qt6 hardware-key navigation, and Settings/Completed dialog clamping.
  - **WP-07 (`4c2e744` — Error UX & Activity tab rename):** Renamed `"Streak"` → `"Activity"` in both UIs and dropped unused streak exports (Q1); split KOReader note vs real Autostart errors; added Qt6 `lockScreenError` and InkView hourglass/error messages; fixed Activity error masking, wrong-year fallback, and atomic graph paging.
  - **WP-08 (`b101b7c` — Syslog integration & telemetry fixes):** Fixed `rparen + 1`, valid truncated JSONL on `> 4096`-byte lines, and `flock()` log rotation in `syslog/telemetry.c`; wired `test-syslog` (normal + ASan/UBSan), `qt-syslog`, `hardfp-syslog`, and zero-telemetry production isolation tripwire into `Makefile` & `tools/check*.sh`.
  - **WP-09 (`22f49c6` — SDK cleanup & build hygiene):** Removed broken symlinks and extraneous junk inside `sdk/` (Q4), left `to_install/archive/`, `docs/repomix-output.xml`, and `LICENSE` untouched (Q3/Q5), cached hardfp vendor `.o` objects with `-w` + `-Werror` on project sources, hardened `Makefile` `deploy` with checksum verification, and added `lint-qml`.
  - **WP-10 (`b17939e` — Core/UI polish & dead-code sweep):** Overflow-free ZIP64 ratio checks, FB2 `allow_webp`, deterministic `bs_daemon_eval_cpu_activity()` seam + unit tests, PID-qualified fuzz temp paths, `q_int64()` in `stats_db.c`, `O_EXCL|O_NOFOLLOW` in `app_icons.c`, InkView `PartialUpdate()` micro-interactions + UTF-8 `short_title()` + `size_t` `invert_bitmap()`, Qt6 Overview/Calendar midnight rollover timers + monogram fallback + Completed header + `< 1m` / `"Read Today"` parity + `InvertedCoverProvider` `#`/`?` fix, removed dead QRC BMPs / `updateDetail` / `STUB(StringWidth)`, and shared runtime `bs_install_root()` helper.
  - **WP-11 (`c9d9b17` — Docs & credits):** Synced `docs/BUILDING.md` (removed obsolete `DE/EN` claim), `README.md`, and `FORK_CHANGES.md` (Activity tab naming, SDK layout, and `stb_image` v2.30 / `stb_truetype` v1.26 credits).
- **ARM release builds & verification (`WP-12`, `a9b3b97`):**
  - Passed full `make check` (all 10 regression tripwires, `sh -n`, hardfp weak-symbol check, 10 host C suites + `test_launcher.sh` + `test-syslog`, ASan/UBSan `-Werror` suites, normal + ASan fuzz smoke).
  - Built & verified **`BeyondStats-f215`** (zero telemetry & zero German strings verified via `strings`, ARM EABI5 softfp + hardfp) in `to_install/live/BeyondStats-f215.zip` (SHA-256 `837e7373bba0eb0075213c6e41105ef7c50ac7bba3bdf58210e86c20b4902e73`).
  - Built & verified **`BeyondStats-f216-syslog`** in `to_install/to_syslog/BeyondStats-f216-syslog.zip` (SHA-256 `f0975f07322e04f7804e4dd66f378565c25492ad7559dd29da6fa9ccfcc69dc6`).

## `BeyondStats-f198` live build — UI Foreground Guard, Suspend-Thaw Filter & `> 10 s` Read Today Threshold (2027-01-01, `27b67e2`, `dc5cdb9`, `1fd27b9`, `54e0035`)

- **On-device phantom `Read Today` diagnosis (`f195-syslog`):**
  - Unplugging the reader, exiting an auto-resumed book after ~2 s, and inspecting BeyondStats credited 4 zero-page sessions (`7 s + 2 s + 84 s + 202 s = 295 s` → `4m`).
  - Root causes: (1) PocketBook keeps `eink-reader` resident in RAM while BeyondStats UI is foreground, so background DB reads / suspend cycles ticked `reader_vcsw_delta = 4..6` with `cpu_delta = 0`; (2) `gap > 2 s` suspend-thaw ticks (`suspended_sec = 137`, `cpu = 0`, `vcsw = 6`) exceeded `READER_ACTIVITY_VCSW = 4` and credited deep sleep as reading; (3) brief `<= 10 s` book opens counted toward `Read Today`.
- **Three-part fix (`27b67e2`):**
  - **Foreground UI guard (`src/daemon.{h,c}`, `syslog/daemon.c`, `qt/src/stats_bridge.cpp`, `syslog/stats_bridge.cpp`, `inkview/main.c`, `syslog/inkview_main.c`):** Added RAM-only (`tmpfs`) marker `/tmp/beyondstats-ui.active` (`bs_ui_set_active(1/0)`, PID-liveness verified via `kill(pid, 0)` so crashes never leave stale locks). While BeyondStats UI is foreground, the daemon ignores resident background `eink-reader` processes.
  - **Suspend-thaw filter (`src/daemon.c`, `syslog/daemon.c`):** For gaps `> 2 s`, require real CPU work (`cpu_delta >= 1`) or a substantial burst (`vcsw_delta >= READER_WAKE_VCSW` = 24) rather than `vcsw >= 4`, eliminating kernel freeze/thaw false credits while preserving 100% of real reading (verified against Run 8).
  - **`> 10 s` `Read Today` threshold (`src/stats_db.c`):** Both `stats_book_activity()` (`today_seconds`) and `stats_overall()` (`today_secs`, used on the lock-screen card) now require `active_seconds > 10`.
  - Added regression tests in `test/test_daemon.c` (foreground UI guard) and `test/test_stats_model.c` (`<= 10 s` excluded vs `11 s` counted); passed full `make check` (9 tripwires, 11 normal + 11 ASan/UBSan `-Werror` suites, normal + ASan fuzz smoke).
- **Archive, ARM builds & device deploy (`dc5cdb9`, `1fd27b9`, `54e0035`):**
  - Archived `BeyondStats-f194` to `to_install/archive/BeyondStats-f194/`.
  - Built & shipped **`BeyondStats-f198`** (non-telemetry live bundle, verified zero telemetry) in `to_install/live/BeyondStats-f198.zip` (SHA-256 `4939890b0c8b0f5dc484a6046b41bdf2ba51d819dfe13196b619184eee85d2e0`).
  - Built & shipped **`BeyondStats-f199-syslog`** in `to_install/to_syslog/BeyondStats-f199-syslog.zip` (SHA-256 `c96668c2d49ac46acc916401157fb284802a063c42af130565e6c21049ec930b`) and deployed it to `<device>/applications/` (`current=f199`, all checksums verified on device).

## `BeyondStats-f194` live build — Streak Lifetime Hours, Single-Screen Overview & High-Contrast Bento Cards (2027-01-01, `8a6a8ec`, `e166535`, `432174a`, `35c75c8`)

- **Streak New-Year rollover resilience (`8a6a8ec`):**
  - Added `lifetime_hours` to `bs_year` (`src/stats_model.{h,c}`, populated from the existing `stats_overall()` call inside `bs_load_year()`) and exposed `lifetimeHours` in `qt/src/stats_bridge.cpp` & `syslog/stats_bridge.cpp`.
  - Swapped Streak KPI #5 from `Longest streak (days)` to **`Lifetime reading hours`** across `qt/qml/StreakTab.qml`, `inkview/main.c`, and `syslog/inkview_main.c` so lifetime progress remains visible after year rollover.
- **No-scroll Overview & high-contrast asymmetric bento cards (`8a6a8ec`):**
  - Scaled Overview vertical padding, cover (`88×132 dp`), and bottom dual-card minimum height (`194 dp`) so the full Overview tab fits on one screen without vertical scrolling on 6" and 7" PocketBook panels.
  - Upgraded both inner sub-cards on the right (`Pages turned` + `WHEN YOU READ`) to solid `2 dp` black borders matching the outer cards and pure solid black text (`GlobalValues.defaultTextColor` / `BLACK`) with `#c8c8c8` bar tracks for crisp e-ink contrast.
  - Redesigned the left `ALL BOOKS` card into a matching asymmetric bento mirror: top `LIBRARY PROGRESS` inner sub-card (with a responsive `54–96 dp` donut + `<finished> / <total>` ratio) and bottom `Lifetime reading` inner mini-card.
- **Archive, ARM builds & device deploy (`e166535`, `432174a`, `35c75c8`):**
  - Archived `BeyondStats-f189` to `to_install/archive/BeyondStats-f189/`.
  - Built & shipped **`BeyondStats-f194`** in `to_install/live/BeyondStats-f194.zip` and **`BeyondStats-f195-syslog`** in `to_install/to_syslog/BeyondStats-f195-syslog.zip`.

## `BeyondStats-f189` live build — Overview Pages Turned, Lifetime Rhythm (`WHEN YOU READ`), Vendored SDK & Privacy Scrub (2027-01-01, `a19d068`, `fff3d35`, `259727d`, `ba9f9aa`, `75c6cc5`, `c72afc7`)

- **Overview Global Pages Turned & Lifetime Rhythm (`a19d068`, `259727d`):**
  - Added global `total_pages_turned` and all-time 4-bucket reading rhythm (`rhythm_pct[4]`: Morning 06–12, Afternoon 12–18, Evening 18–22, Night 22–06, Largest-Remainder rounding summing strictly to `100%`, plus rolling 2-hour `peak_hour_start`) to `overall_stats` / `bs_overall` (`src/stats_db.{h,c}`, `src/stats_model.{h,c}`, `qt/src/stats_bridge.cpp`, `syslog/stats_bridge.cpp`).
  - Updated Overview left card `Books finished` to display dynamic `<finished> / <total>` storage ratio, vertically centered Card 1 (`Read Today` / `Avg. Min. / Session` / `Avg. Pages / Hour`), moved `ALL BOOKS` directly beneath the horizontal separator above both cards, and populated the right card with a `Pages turned` mini-card + 4-bar `WHEN YOU READ` rhythm sub-card (`Peak: HH:00 – HH:00`).
  - Added unit tests in `test/test_stats_model.c` (empty DB, backward/recovered/future exclusions, Largest-Remainder `100%` sum, midnight-wraparound `23:00–01:00` peak).
- **Vendored SDK & Privacy Scrub (`fff3d35`, `c72afc7`):**
  - Vendored `fstanis/pocketbook-sdk-qt6` + sparse `SDK-B288` headers/stub libs into `sdk/` (docs/READMEs and nested `.git` stripped).
  - Scrubbed all personal usernames and local filesystem paths across docs, audit notes, and archived logs.
- **Archive & ARM builds (`259727d`, `ba9f9aa`, `75c6cc5`):**
  - Archived `BeyondStats-f183` to `to_install/archive/BeyondStats-f183/`.
  - Built & shipped **`BeyondStats-f189`** (`to_install/live/BeyondStats-f189.zip`) and **`BeyondStats-f190-syslog`** (`to_install/to_syslog/BeyondStats-f190-syslog.zip`).

## `BeyondStats-f183` live build — Lock-Screen Battery/Flash Optimizations (Run 8) & Overview Card UI (2027-01-01, `67bbeca`, `3e02e96`, `4d95522`, `62397d2`)

- **38.6-hour PB619 Run 8 telemetry analysis (`f178-syslog`, 609 JSONL lines, archived to `syslog/device_logs/run-08_2027-01-01_pb619_f178_syslog.jsonl`):**
  - Overnight standby confirmed A+ across two full nights: **99.96% kernel deep sleep**, `0.36–0.39%/hr` battery drain, `~11 ms/hr` daemon CPU, zero overnight lock-screen renders, flat `5.0–6.1 MB` RSS; reading time recorded `117.3 min` (`1.96 h`, 33 pages turned) matching ~2 hours of actual reading.
  - Caught three daytime lock-screen overheads (`8.0 s` out of `11.8 s` total daytime daemon CPU + `~47 MB` flash writes): (1) same-book resume after `>5 min` lock passed `force = 1` (`obs == 1`), triggering 8 unthrottled renders; (2) rendering both portrait and landscape 24-bit BMPs (`4.66 MB` / `~1.0 s`) on a portrait-only reader; (3) a `daemon` + `qt` startup double-render race (`902 ms` + `898 ms`).
- **Lock-screen & daemon optimizations (`67bbeca`):**
  - `src/lockscreen.c`: switched to portrait-only (standing orientation) BMP generation (`LOCKSCREEN_LAYOUT_REV = 6u`, automatically cleaning up/restoring any leftover landscape BMP on upgrade, halving render CPU and flash writes); added `flock` cross-process lock (`STATS_DIR "/lockscreen.lock"`) serializing concurrent daemon/UI syncs to eliminate startup double-renders; raised `LOCKSCREEN_MIN_THROTTLE_SEC` to `900 s` (15 min).
  - `src/daemon.c` & `syslog/daemon.c`: tracked `last_ls_book_id` so only an actual book switch (or `book_close`) passes `force = 1`; same-book resumes after lock and checkpoints respect the 15-minute throttle.
  - Updated `test/test_lockscreen.c` (portrait-only, leftover landscape cleanup, and `fork()` concurrent-sync serialization test) and fixed a Jan 1–10 future-date fixture in `test/test_consistency.c`; passed full `make check` (9 tripwires, 11 normal + 11 ASan/UBSan `-Werror` suites, normal + ASan fuzz smoke).
- **Overview rounded-card UI (`3e02e96`):**
  - Wrapped Overview's per-book stat band (`Read Today`, `Avg. Min. / Session`, `Avg. Pages / Hour`) in a full-width rounded-rectangle card between the two straight horizontal separator lines across `qt/qml/OverviewTab.qml`, `inkview/main.c`, and `syslog/inkview_main.c`.
  - Replaced the flat `ALL BOOKS` row with two equal-width rounded cards side-by-side: left card displays `ALL BOOKS` in a compact triangle layout (smaller `dp(66)` `% finished` donut + `Books finished` on top, `Lifetime reading` centered below); right card is reserved empty for upcoming widgets. Verified via `758×1024` (PB619) and `1264×1680` (Era) visual renders.
- **Archive, ARM builds & PB619 deploy (`67bbeca`, `4d95522`, `62397d2`):**
  - Archived `BeyondStats-f177` to `to_install/archive/BeyondStats-f177/`.
  - Built & shipped **`BeyondStats-f183`** (non-telemetry live bundle, verified zero telemetry) in `to_install/live/BeyondStats-f183.zip` (SHA-256 `2b873ca9d65b01d4d94279c289a37e4e52e30491f1507751dfe07c50429b167a`).
  - Built & shipped **`BeyondStats-f184-syslog`** in `to_install/to_syslog/BeyondStats-f184-syslog.zip` (SHA-256 `e2aee35cbefcee7fbeed6ac0be7a16b5cc8c7627f29040b82c73cd7b8f87d685`) and deployed it to `<device>/applications/` (`current=f184`, all checksums verified on device, `beyondstats.db` untouched).
  - Refreshed code-only `docs/repomix-output.xml`.

## `BeyondStats-f177` live build — Overview Mid-Band Padding & Counter Labels (2026-12-30, `415e017`, `3a5cc98`, `20a6d6e`)

- **Overview UI polish (`415e017`):**
  - Equalized vertical padding above and below the per-book stat band (`Read Today`, `Avg. Min. / Session`, `Avg. Pages / Hour`) between its top and bottom separator lines across `qt/qml/OverviewTab.qml`, `inkview/main.c`, and `syslog/inkview_main.c`.
  - Renamed the global all-books reading-time counter (`overall.total_hours`, summing all tracked `sessions.active_seconds` across all books and all time) from `Total reading time` to **`Lifetime reading`**.
- **Archive, ARM builds & PB619 deploy (`415e017`, `3a5cc98`, `20a6d6e`):**
  - Archived `BeyondStats-f173` to `to_install/archive/BeyondStats-f173/`.
  - Built & shipped **`BeyondStats-f177`** (non-telemetry live bundle, verified zero telemetry) in `to_install/live/BeyondStats-f177.zip` (SHA-256 `faa38cc9718280f113c07c824da17b6df9b3a9a46722163c40166657749d34eb`).
  - Built & shipped **`BeyondStats-f178-syslog`** in `to_install/to_syslog/BeyondStats-f178-syslog.zip` (SHA-256 `6630277a9cdd324d9cbb31e259cfccb15e54f97d9f11ca52412d4df1b3be8678`) and deployed it to `<device>/applications/` (`current=f178`, all checksums verified on device, `beyondstats.db` untouched).
  - Refreshed code-only `docs/repomix-output.xml`.

## `BeyondStats-f173` live build — Remove `~` Prefix from Overview `Read:` Time (2026-12-30, `21c0b8d`, `5af18b6`, `a1f54cd`)

- **Overview formatting cleanup (`21c0b8d`):**
  - Removed the `~` approximation prefix from `Read: …` under the Overview progress bar in `qt/qml/OverviewTab.qml`, `inkview/main.c`, and `syslog/inkview_main.c` while preserving the `book_seconds + prior_seconds` total calculation.
- **Archive, ARM builds & PB619 deploy (`21c0b8d`, `5af18b6`, `a1f54cd`):**
  - Archived `BeyondStats-f169` to `to_install/archive/BeyondStats-f169/`.
  - Built & shipped **`BeyondStats-f173`** (non-telemetry live bundle, verified zero telemetry) in `to_install/live/BeyondStats-f173.zip` (SHA-256 `580f28f3e5e1f2d6c01b569dbc375c76bb11fbd294bbaf527613d66aed7f541a`).
  - Built & shipped **`BeyondStats-f174-syslog`** in `to_install/to_syslog/BeyondStats-f174-syslog.zip` (SHA-256 `62e79a69ab39cd2a7cbd8fa3e427e69224607a2c7b16fa5ec41495af3052bc20`) and deployed it to `<device>/applications/` (`current=f174`, all checksums verified on device, `beyondstats.db` untouched).
  - Refreshed code-only `docs/repomix-output.xml`.

## `BeyondStats-f169` live build — Remove Duplicate Streak Summary Line Above Cards (2026-12-30, `ce0cd13`, `ec2fd6d`, `e218297`)

- **Streak header cleanup (`ce0cd13`):**
  - Removed the redundant `"Current streak: X days · Longest from ..."` summary line (`insightText()` / `streak_insight()`) below the separator in `qt/qml/StreakTab.qml`, `inkview/main.c`, and `syslog/inkview_main.c`, so the dual cards sit cleanly `14 dp` below the separator under the 6× stats grid.
- **Archive, ARM builds & PB619 deploy (`ce0cd13`, `ec2fd6d`, `e218297`):**
  - Archived `BeyondStats-f165` to `to_install/archive/BeyondStats-f165/`.
  - Built & shipped **`BeyondStats-f169`** (non-telemetry live bundle, verified zero telemetry) in `to_install/live/BeyondStats-f169.zip` (SHA-256 `5bd7a5d74da400d82cd6c4603af1ea2ad7d612aa39356d86a7c62daf7a020562`).
  - Built & shipped **`BeyondStats-f170-syslog`** in `to_install/to_syslog/BeyondStats-f170-syslog.zip` (SHA-256 `de82f79835e64f1004ad4325bc1ca54a1d61faa87ed972f458423e79e1e06a04`) and deployed it to `<device>/applications/` (all checksums verified on device, `beyondstats.db` untouched).
  - Refreshed code-only `docs/repomix-output.xml`.

## `BeyondStats-f165` live build — Streak Vertical Spacing Fix, Header-Arrow Heatmap & 7-Day Reading Stats Graph Card (2026-12-30, `a4dfa9e`, `8fe29ba`, `5684fa0`)

- **Indexed raw-seconds daily series API (`a4dfa9e`):**
  - Added `bs_daily_point`, `bs_daily_series` (`BS_DAILY_SERIES_MAX 31`), and `bs_load_daily_series()` in `src/stats_model.{h,c}` querying `beyondstats.db` `sessions` directly (zero `explorer-3.db` opens, indexed `end_time` coarse `±26h` range, `recovered = 0`, `active_seconds > 0`, `HAVING SUM(active_seconds) >= MIN_SESSION_SECONDS`, `<= date('now','localtime')`, DST-safe civil-day arithmetic, and automatic empty `next_end_date` when returning to live today for midnight rollover safety).
  - Exposed `Q_INVOKABLE QVariantMap dailySeries(const QString &endDate, int numDays)` identically in `qt/src/stats_bridge.{h,cpp}` and `syslog/stats_bridge.cpp`.
  - Added comprehensive parity and edge-case tests in `test/test_consistency.c` (Calendar bit-for-bit parity, no prior-time extrapolation leak, midnight-split / 60 s threshold) and `test/test_stats_model.c` (future-date + `recovered=1` guard, cross-year `2023-12-28..2024-01-03`, leap-year `2024-02-28/29`, 60 s threshold, 0 s completion day, missing `explorer-3.db`, invalid inputs).
- **Streak spacing fix & Dual-Card UI across Qt, InkView, and syslog InkView (`a4dfa9e`):**
  - Eliminated the dead whitespace gap between the 6× Streak KPIs and the bottom card area in `qt/qml/StreakTab.qml`, `inkview/main.c`, and `syslog/inkview_main.c`; made the top 6× grid responsive (`3×2` portrait / `6×1` landscape at `>= dp(650)`), compacted the bottom legend strip (`dp(12)` swatches), and stretched both equal-width cards to fill `bottomArea` (`cardGap = dp(16)`).
  - **Left card (1-Month Heatmap):** Moved `‹` / `›` arrows into the unified card header (`[ ‹  Month Year  › ]`, `dp(40)×dp(40)` corner tap targets), reclaiming `+64 dp` inner width, raising the cell cap to `dp(32)`, and vertically centering the 7×6 grid with short month-name fallback on narrow cards (`< dp(240)`).
  - **Right card (7-Day Daily Reading Stats Graph):** Matching rounded-card shell and `[ ‹  Dec 24 – 30  › ]` header; rolling 7 consecutive local calendar days ending today with `‹` / `›` 7-day paging; smart 3-tick Y-axis (`0 / yMax/2 / yMax`) with `1px` `#d8d8d8` guide lines and `#888888` baseline; 7 solid top-rounded vertical bars with short day-of-month X-axis labels; full-column tap zones spotlighting the selected bar (dimming others to `#888888`, black baseline focus tick, footer `Apr 22 · 1h 30m` vs default `Total 5h 36m · avg 48m`); clean `No reading recorded` empty-window pill backdrop; independent left/right card selections with background tap-to-clear.
  - Zero daemon/tracker/lockscreen changes (zero battery impact). Passed full `make check` (9 tripwires, `sh -n`, 11 normal + 11 ASan/UBSan `-Werror` host suites, normal + ASan fuzz smoke) and visual renders at `758×1024` (PB619) and `1264×1680` (Era).
- **Archive & ARM builds (`a4dfa9e`, `8fe29ba`, `5684fa0`):**
  - Archived `BeyondStats-f161` to `to_install/archive/BeyondStats-f161/`.
  - Built & shipped **`BeyondStats-f165`** (non-telemetry live bundle, verified zero telemetry across all 3 ARM binaries) in `to_install/live/BeyondStats-f165.zip` (SHA-256 `b07dafc3187a03b2310c4cf3239da2a01a2a7b0c88a0278c4215a99f77eacb94`).
  - Built & shipped **`BeyondStats-f166-syslog`** in `to_install/to_syslog/BeyondStats-f166-syslog.zip` (SHA-256 `83925ed0951c23a5b2fb0a7994e079340d720c09859948dd225b75add418e69f`).
  - Refreshed code-only `docs/repomix-output.xml`.

## `BeyondStats-f161` live build — Compact 1-Month Rounded Streak Heatmap Card (2026-12-30, `7e731aa`, `b2da55f`, `0c441ce`)

- **Compact 1-month rounded heatmap card (`7e731aa`):**
  - Redesigned the Streak tab heatmap across `qt/qml/StreakTab.qml`, `inkview/main.c`, and `syslog/inkview_main.c` from a full-width scrolling yearly strip into a compact, half-width rounded-outline card on the bottom-left (reserving the bottom-right half cleanly for upcoming widgets).
  - Displays one calendar month at a time (`M T W T F S S` 7-column grid, always reserving 6 rows so card height never jumps across months, same black / gray / white-dot square styling), flanked directly by left (`‹`) and right (`›`) month-navigation arrows supporting cross-year paging while keeping top-section KPIs anchored to the current year/month, plus a card footer showing monthly reading days or the tapped day tooltip (`Apr 22 · Book finished`).
- **Archive, builds & PB619 deploy (`7e731aa`, `b2da55f`, `0c441ce`):**
  - Archived `BeyondStats-f157` to `to_install/archive/BeyondStats-f157/` and preserved PB619 Run 7 (`f147-syslog`, 444 JSONL lines) in `syslog/device_logs/run-07_2026-12-30_pb619_f147_syslog.jsonl`.
  - Built & shipped **`BeyondStats-f161`** (non-telemetry live bundle, verified zero telemetry) in `to_install/live/BeyondStats-f161.zip` (SHA-256 `e8dd44dc55949df5ab071da812e4785c4266b4f89cada2fe9d046b4cd2926f0b`).
  - Built & shipped **`BeyondStats-f162-syslog`** in `to_install/to_syslog/BeyondStats-f162-syslog.zip` (SHA-256 `126e509bc0590ac013d1e59f07588b721985842100200cecb9993ee0f667a34d`) and deployed it to `<device>/applications/` (replacing `f147-syslog`, all checksums verified on device, `beyondstats.db` untouched).
  - Refreshed code-only `docs/repomix-output.xml`.

## `BeyondStats-f157` live build — English-Only Cleanup (2026-12-30, `9827281`, `e9f8166`, `a9f2599`)

- **Complete removal of German localization & language switching (`9827281`):**
  - `src/lockscreen.{h,c}` & `test/test_lockscreen.c`: Removed `card.german`, `language=` parsing in `global.cfg`, and all German lock-screen label ternaries; bumped `LOCKSCREEN_LAYOUT_REV` to `5u` so any device upgrading automatically refreshes its lock screen BMP in English.
  - `qt/src/{inkview_bridge.h,inkview_bridge.cpp,main.cpp}` & `qt/qml/{Tr.qml,main.qml,OverviewTab.qml,StreakTab.qml,CalendarTab.qml,CompletedTab.qml}`: Removed `inkViewLang()`, `deviceLang` context property, `Tr.de`, `Tr.t()`, and all German strings/arrays so Qt renders directly in English.
  - `inkview/main.c`, `syslog/inkview_main.c`, & `inkview/hardfp_stubs.c`: Removed `app.german`, `currentLang()`, `tr()`, and all `*_de` string tables so InkView renders directly in English.
  - Passed full `make check` (9 tripwires, `sh -n`, 11 normal + 11 ASan/UBSan `-Werror` host suites, normal + ASan fuzz smoke) and binary `strings` verification confirming zero German strings and zero telemetry in the live ARM binaries.
- **Archive & builds (`9827281`, `e9f8166`, `a9f2599`):**
  - Archived `BeyondStats-f153` to `to_install/archive/BeyondStats-f153/`.
  - Built & shipped **`BeyondStats-f157`** (non-telemetry live bundle) in `to_install/live/BeyondStats-f157.zip` (SHA-256 `c0aed31fc82361380d4a4c789566f1893d48d41553546ed8200f760cb4d44770`).
  - Built & shipped **`BeyondStats-f158-syslog`** in `to_install/to_syslog/BeyondStats-f158-syslog.zip` (SHA-256 `7d10c8854649384ad4c1abd20a3675da634b96be326c0ff7e28514b5b901125f`).
  - Removed bilingual/German references from `README.md` and `FORK_CHANGES.md`, and refreshed code-only `docs/repomix-output.xml`.

## `BeyondStats-f153` live build — Overview-Style Progress Bar on Lock Screen Card (2026-12-30, `22486a2`, `b5eb101`, `52bd0fc`)

- **Lock screen progress bar (`22486a2`):**
  - Added `int percent` (`0..100`) to `bs_lockscreen_card` (`src/lockscreen.h`) and wired `top->percent` from `bs_current_book` into `bs_lockscreen_sync()` (`src/lockscreen.c`, zero extra SQLite queries).
  - Replaced the plain gray divider below Author with an Overview-style **`Progress: XX %`** (`Fortschritt: XX %` in DE) bold label and a full-width anti-aliased rounded pill progress bar (`fill_pill_rect()` + `draw_progress_bar()`: `0xDD` light-gray e-ink track + solid `0x00` black fill with minimum pill-cap width matching `OverviewTab.qml`).
  - Hashed clamped `percent` into `compute_card_signature()` and bumped `LOCKSCREEN_LAYOUT_REV` to `4u` so upgrading from `f146`/`f147` automatically refreshes the lock screen BMP once on next launch/book open; capped landscape title wrapping to 2 lines so the card stays strictly below the vertical midpoint on `1024×758`.
  - Updated `bs_fuzz_lockscreen_render()` and `test/test_lockscreen.c` (including `0%`, `1%`, `68%`, `100%` edge tests). Passed all 11 ASan/UBSan `-Werror` suites, 9 regression tripwires, ASan fuzz smoke, and visual `758×1024` composite inspection over a simulated book page.
- **Archive & builds (`22486a2`, `b5eb101`, `52bd0fc`):**
  - Archived `BeyondStats-f146` to `to_install/archive/BeyondStats-f146/`.
  - Built & shipped **`BeyondStats-f153`** (non-telemetry live bundle, verified zero telemetry) in `to_install/live/BeyondStats-f153.zip` (SHA-256 `0a6b2a2c6aa8182c471c0c15a728b833bd897a2cf1853f941e364b13c813599d`).
  - Built & shipped **`BeyondStats-f154-syslog`** in `to_install/to_syslog/BeyondStats-f154-syslog.zip` (SHA-256 `dcdcf006f098e0d3173959ba16d7d471245c7d18c9b8410e6273c124d4cc7275`).
  - Refreshed code-only `docs/repomix-output.xml`.

## `BeyondStats-f146` live build — Lock Screen Bold Stat Labels & Read Today Row (2026-12-29, `b8b4535`, `a732156`, `330cdbb`)

- **Lock screen card typography & today reading stat (`b8b4535`):**
  - Added `int64_t today_seconds` to `bs_lockscreen_card` (`src/lockscreen.h`) and wired `top->today_seconds` (the same per-book today total already computed for Overview — zero extra SQLite queries) into `bs_lockscreen_sync()` (`src/lockscreen.c`).
  - Made all three stat row labels (`Read today` / `Heute gelesen`, `Time read` / `Gelesen`, `Time left` / `Verbleibend`) **bold black** (`f_bold`, matching their values) and placed **`Read today`** directly above **`Time read`** and **`Time left`**.
  - Included `today_min` in `compute_card_signature()` and bumped `LOCKSCREEN_LAYOUT_REV` to `3u` so upgrading from `f143` automatically regenerates the lock screen BMP once on next launch/book open. Updated `bs_fuzz_lockscreen_render()` and `test/test_lockscreen.c`; passed `tools/check.sh`, ASan/UBSan `-Werror` tests, and visual `758×1024` composite inspection over a simulated book page.
- **Archive, builds & PB619 deploy (`b8b4535`, `a732156`, `330cdbb`):**
  - Archived `BeyondStats-f142` to `to_install/archive/BeyondStats-f142/`.
  - Built & shipped **`BeyondStats-f146`** (non-telemetry live bundle) in `to_install/live/BeyondStats-f146.zip` (SHA-256 `7d32c46cc9a754e216b3c00265594d653f7dc4f650b35c541d48c59e6ff4e408`).
  - Built & shipped **`BeyondStats-f147-syslog`** in `to_install/to_syslog/BeyondStats-f147-syslog.zip` (SHA-256 `d79307592cc670679b2f13eb1e17bcfac73e35915246b98001437ee94cb84478`) and deployed it to `<device>/applications/` with all checksums verified and `beyondstats.db` untouched.
  - Refreshed code-only `docs/repomix-output.xml`.
  - Replaced outdated BetterStats screenshots in `docs/images/` with updated 1264×1680 lossless grayscale BeyondStats 4-tab captures (`overview.png`, `streak.png`, `calendar.png`, `completed.png`) and updated `README.md` (`a60ad66`).

## `BeyondStats-f142` live build — Overview Book Summary Cleanup (2026-12-29, `3605f08`, `d2d0d0e`, `f959c07`)

- **Overview UI cleanup (`3605f08`):**
  - Removed the redundant `tracked · ~prior` / `Estimated from reading speed` breakdown line under `Read:` in `qt/qml/OverviewTab.qml`, `inkview/main.c`, and `syslog/inkview_main.c` (total `Read:` time continues to include the prior estimate).
  - Updated the remaining-time line from `About Xh Ym` (`Noch ca. Xh Ym`) to **`Until end: about Xh Ym`** (`Bis Ende: ca. Xh Ym`) across Qt and InkView.
- **Archive, builds & PB619 deploy (`3605f08`, `d2d0d0e`, `f959c07`):**
  - Archived `BeyondStats-f138` to `to_install/archive/BeyondStats-f138/`.
  - Built & shipped **`BeyondStats-f142`** (non-telemetry live bundle) in `to_install/live/BeyondStats-f142.zip` (SHA-256 `0a87fe0b9255832c894d0f1a1d42cd1965602b2ae47afabda80f0b2602e88c28`).
  - Built & shipped **`BeyondStats-f143-syslog`** in `to_install/to_syslog/BeyondStats-f143-syslog.zip` (SHA-256 `7850885fdd14f76a2ce633baef2008bdaf63f03f7558b5c204e3130b0d804aff`) and deployed it to `<device>/applications/` with all checksums verified and `beyondstats.db` untouched.
  - Refreshed code-only `docs/repomix-output.xml`.

## `BeyondStats-f138` live build — Transparent Bottom-Aligned Lock Screen Card & Battery Polish (2026-12-29, `5af2b95`, `25f3742`, `9de84da`)

- **Transparent `#808040` overlay + bottom alignment (`5af2b95`):**
  - Updated `src/lockscreen.c` to fill everything outside the rounded card with PocketBook's exact chroma-key transparency color (`RGB 128,128,64` / `#808040`, BGR `0x40,0x80,0x80`) using a strict binary outer edge (zero halo artifacts) and solid white `#FFFFFF` fill strictly inside the card, so the last-read page stays visible underneath.
  - Anchored the card to the bottom edge with balanced padding (`~46 px` scaled, matching left/right margins), leaving the upper ~70% of the page visible.
- **Battery & zero-BMP-buildup hardening (`5af2b95`):**
  - Persisted `last_sig` (with `LOCKSCREEN_LAYOUT_REV = 2`) in `system/beyondstats/lockscreen.cfg` so `daemon`, Qt, and InkView share deduplication across processes (eliminating duplicate startup renders observed on PB619 `f135-syslog`).
  - Shared decoded cover bitmap & loaded TrueType fonts once across portrait + landscape renders, fast-pathed all transparent outer rows above/below the card via a prefilled row buffer (~30% faster render), increased active-reading checkpoint throttle to `600 s` (10 min; book open/switch and book close remain immediate), and added `sweep_stale_temps()` on sync/unload so partial `.tmp` fragments never accumulate.
  - Expanded `test/test_lockscreen.c` to verify exact `#808040` chroma-key outer pixels, 100% transparent upper half, cross-process `last_sig` deduplication, and stale `.tmp` cleanup. Full `make check` and isolated `syslog` ASan/UBSan tests passed.
- **Archive & builds (`5af2b95`, `25f3742`, `9de84da`):**
  - Archived `BeyondStats-f134` to `to_install/archive/BeyondStats-f134/`.
  - Built & shipped **`BeyondStats-f138`** (non-telemetry live bundle) in `to_install/live/BeyondStats-f138.zip` (SHA-256 `b1f6a552579b3190761d97a1182358769957ba8a5b69d9a429da91bec655599c`).
  - Built & shipped **`BeyondStats-f139-syslog`** in `to_install/to_syslog/BeyondStats-f139-syslog.zip` (SHA-256 `6413d05d1c5cbe4d1b0bcab7bc13546f1163cb3202d79c646a2c77dbaf7c017a`).
  - Refreshed code-only `docs/repomix-output.xml`.

## `BeyondStats-f134` live build & E-Ink Lock Screen Reading Card (2026-12-29, `df4c6a1`, `7114df3`, `f634830`)

- **Custom E-Ink Lock Screen Progress Card (`df4c6a1`):**
  - Added pure-C `src/lockscreen.{h,c}` backed by pinned public-domain `vendor/stb_image.h`, `vendor/stb_truetype.h`, and warning-isolated `vendor/stb_impl.c` (zero extra runtime shared libraries; works identically on softfp, hardfp, host, and ASan/UBSan).
  - Renders a centered white-background, crisp black-bordered reading progress card (portrait `W×H` + landscape `H×W`, auto-detected via `/dev/fb0` `FBIOGET_VSCREENINFO` with UI-saved fallback) displaying the active book's small 16-level grayscale cover thumbnail (or monogram box), wrapped bold UTF-8 title, author, total reading time (`book_seconds + prior_seconds`), and remaining time from pace (`left_seconds` or `—`), with bilingual EN/DE labels.
  - Writes atomically (`tmp` → `rename()`) strictly to `/mnt/ext1/system/resources/<theme>/taskmgr_lock_background.bmp` and `_landscape.bmp` (only 2 files ever exist — zero image spam), deduplicates via FNV-1a card signature, backs up any pre-existing user BMP once to `.beyondstats-orig`, and dispatches `EVT_CONFIGCHANGED` (`154`) to `taskmgr.app` via double-fork `/ebrmain/bin/iv2sh` while awake so the lock screen updates live without rebooting (never fired during idle break / suspend).
  - Wired into `src/daemon.c` & `syslog/daemon.c` (book open/switch, 5-min throttled active checkpoints, book close), Qt Settings (`qt/src/stats_bridge.{h,cpp}`, `qt/qml/main.qml`, `syslog/stats_bridge.cpp`), and InkView Settings (`inkview/main.c`, `syslog/inkview_main.c`). Enabled automatically on first launch; toggling OFF cleanly unloads/restores `.beyondstats-orig` or PocketBook's built-in lock splash while leaving `pb_offlogo.bmp` untouched.
  - Added `test/test_lockscreen.c` (BMP format, cover/monogram rendering, UTF-8 wrapping, `.beyondstats-orig` backup/restore, zero-spam count, deduplication) and lock-screen mutation fuzzing in `test/fuzz/fuzz_smoke.c`. Passed full `make check` (11 normal + 11 ASan/UBSan `-Werror` host suites, normal + ASan fuzz smoke) and isolated `syslog` ASan/UBSan tests (`88` JSONL lines, `7` `lockscreen_updated` events).
- **Archive, builds & PB619 deploy (`df4c6a1`, `7114df3`, `f634830`):**
  - Archived `BeyondStats-f130` to `to_install/archive/BeyondStats-f130/`.
  - Built & shipped **`BeyondStats-f134`** (non-telemetry live bundle) in `to_install/live/BeyondStats-f134.zip` (SHA-256 `c660f1117b634e5f2004b18dbab8f95b94c18d5cdd6071ee37d034f4f2b34188`).
  - Built & shipped **`BeyondStats-f135-syslog`** in `to_install/to_syslog/BeyondStats-f135-syslog.zip` (SHA-256 `9d2bcfadd8c059fa17a9f125e05f5788d9e79863670db8c25fff783c38905484`), deployed it to `<device>/applications/`, verified all checksums on device, and confirmed `system/beyondstats/beyondstats.db` untouched.
  - Refreshed code-only `docs/repomix-output.xml`.

## `BeyondStats-f130` live build & sub-10 ms `voluntary_ctxt_switches` page-turn detection (2026-12-29, `0352674`, `bfa052b`, `4619bf8`)

- **19.7-hour PB619 Run 6 validation (`f127-syslog`, 198 JSONL lines, 0 errors):**
  - **Battery & deep sleep verified A+:** Overnight locked 12.09 h (`21:55 → 10:00`) achieved **99.96% kernel deep sleep** (`110 ms` daemon CPU = `9.1 ms/hr`, `0.33%/hr` battery drain, zero phantom rows); afternoon locked 5.47 h achieved **99.88% deep sleep** (`0.37%/hr`, zero phantom rows); RSS stayed flat at `4.92–5.15 MB`.
  - **Medalist cover fix verified on device:** `system/beyondstats/covers/2765940844c1463ac7fa04d5ae2c3762.jpg` (`182,149` bytes) extracted cleanly for completed `Medalist Vol. 7` via normalized-title fallback.
  - **Sub-10 ms page-turn edge case caught & fixed (`0352674`):** During a continuous `DanMachi - Vol. 02` session (`10:03:40 → 10:12:11`), five real page turns (`43 s`, `105 s`, `56 s`, `42 s`, `57 s`) each used `< 10 ms` CPU (`< 1` Linux 100 Hz jiffy), keeping `reader_cpu_jiffies` flat at `448` for `305 s` until ticking `449` five seconds past `idle_secs = 300`, dropping `8.5 min` via a false `session_break_idle_lock`.
  - Added RAM-only `read_reader_vcsw()` reading `voluntary_ctxt_switches:` from `/proc/<pid>/status` inside the existing suspend-frozen `CLOCK_MONOTONIC` awake loop (`src/daemon.c` & `syslog/daemon.c`, zero extra wakeups, zero flash I/O): `READER_ACTIVITY_VCSW = 4` keeps active sessions alive across sub-10 ms page turns, `READER_RESUME_VCSW = 8` resumes buffered sessions cleanly, and `READER_WAKE_VCSW = 24` suppresses overnight RTC housekeeping blips inside `wake_anchor`.
  - Added `test/test_daemon.c` Test 6 covering sub-10 ms page turns (`0` CPU jiffies delta, `+10` `vcsw`), `+1` background noise idle break, `+2` broken-state noise suppression, and `+12` buffered resume. Passed full `make check` and isolated `syslog` ASan/UBSan tests (`65` valid JSONL lines, `31` `reader_vcsw` fields).
- **Archive, builds & PB619 deploy (`0352674`, `bfa052b`, `4619bf8`):**
  - Archived PB619 Run 6 (`syslog/device_logs/run-06_2026-12-29_pb619_f127_syslog.jsonl`) and archived `BeyondStats-f126` to `to_install/archive/BeyondStats-f126/`.
  - Built & shipped **`BeyondStats-f130`** (non-telemetry live bundle) in `to_install/live/BeyondStats-f130.zip` (SHA-256 `b671f8872b1662b1eb5e978b5d33d717465bc990059d781145b9502ce0e78bbf`).
  - Built & shipped **`BeyondStats-f131-syslog`** in `to_install/to_syslog/BeyondStats-f131-syslog.zip` (SHA-256 `43e161074d8bad240f5b402a90d741f71e6a8d031066089bb13d2ff4b5c518ac`), deployed it to `<device>/applications/` (replacing `f127-syslog`), verified all checksums on device, and confirmed `system/beyondstats/beyondstats.db` untouched.
  - Refreshed code-only `docs/repomix-output.xml`.

## `BeyondStats-f126` live build, owl icon, 3×2 Streak order & manga cover fixes (2026-12-28, `a516ed0`, `d731e43`, `2219f8a`)

- **New reading-owl launcher icon (`a516ed0`):**
  - Updated `tools/make_icon.py` to draw a 16-level e-ink gray reading owl with pie-chart eyes holding an open book (`SS = 8`), and regenerated `qt/qml/beyondstats.bmp`, `qt/qml/beyondstats_f.bmp`, and `src/app_icons_data.h` (`106×128`, `13,942` bytes each).
- **Streak 3×2 stat order (`a516ed0`):**
  - Locked `qt/qml/StreakTab.qml`, `inkview/main.c` (`draw_streak` + `streak_top_bottom`), and `syslog/inkview_main.c` to 3 columns × 2 rows: Row 1 = Hours read this month / Days read this month / Hours read this year; Row 2 = Days read this year / Longest streak (days) / Books read this year.
- **Completed-screen & manga cover harvesting fixes (`a516ed0`, `d731e43`):**
  - Live PB619 inspection showed why completed `Medalist Vol. 7` displayed a white box with `M`: the user had replaced the old EPUB folder with KCC-converted `Manga/Medalist_converted/` titled `Medalist Vol. 07`, so `resolve_cover()`'s exact title match missed it.
  - Hardened `src/stats_model.c` (with 5 new regression tests in `test/test_stats_model.c` and expanded fuzz targets): zero-padded numeric normalization in `normalize_title()` (`"Vol. 07"` ↔ `"Vol. 7"`) + normalized-title cover fallback, XHTML cover wrapper `<img>`/`<image>` parsing, KCC/manga EPUB `href`/first-image/ZIP fallbacks, Windows backslash CBZ paths, 16 MiB cover limit, `NULL` `fast_hash` synthesized `book_<id>` key, magic-byte validation + self-healing `cached_cover()`, and `.png`/`.jpg`/`.jpeg` firmware cache lookups.
  - Passed full `make check` (9 tripwires, `sh -n`, 10 normal + 10 ASan/UBSan `-Werror` host suites, normal + ASan fuzz smoke) and isolated `syslog` ASan/UBSan tests + 50-line JSONL validation.
- **License & PB619 logs (`50dc91b`, `1d2b60e`, `bd5de8b`, `d731e43`):**
  - Updated `LICENSE` with `Copyright (c) 2026 Lithexf` alongside the original BetterStats MIT notice.
  - Archived PB619 Run 4 (`run-04_2026-12-28_pb619_f116_syslog.jsonl`, 219 lines — verified 99.96% overnight deep sleep, `0.29%/hr` drain, zero overnight RTC `1 s` rows) and Run 5 (`run-05_2026-12-28_pb619_f116_syslog.jsonl`, 534 lines).
- **Bundles built & deployed (`2219f8a`):**
  - Archived `BeyondStats-f114` to `to_install/archive/BeyondStats-f114/`.
  - Built & shipped **`BeyondStats-f126`** (non-telemetry live bundle) in `to_install/live/BeyondStats-f126.zip` (SHA-256 `d42c4075641a4b95cedf8f719b8e89af9a832adc55ef027bc77bb83f330a8eee`).
  - Built & shipped **`BeyondStats-f127-syslog`** in `to_install/to_syslog/BeyondStats-f127-syslog.zip` (SHA-256 `3947d3833da548133c55bb353a382209e8aa12458169cc9fd9f640d6a27c73bd`), deployed it to `<device>/applications/` with the new owl icons, verified all checksums on device, and confirmed `system/beyondstats/beyondstats.db` untouched.
  - Refreshed code-only `docs/repomix-output.xml`.

## `BeyondStats-f114` live build & overnight RTC / stale-restart polish (2026-12-27, `5a24ba9`, `9971d27`, `b22960e`, `000e191`, `66c98ab`)

- **24.6-hour PB619 validation (`f112-syslog`, 648 JSONL lines):**
  - **Reading-time accuracy confirmed:** A ~1.5-hour reading day (`DanMachi - Vol. 02`, pages `97 → 115`) recorded `81.8 min` (`2,704 s / 2,706 s = 99.9%` across a continuous 45-minute sitting; `539 s + 676 s = 100%` the prior afternoon).
  - **Battery & deep sleep confirmed A+:** Across 10.82 hours overnight locked (`21:33 → 08:23`), **99.96% kernel deep sleep** (`16 s` awake / `38,962 s`), **160 ms** daemon CPU all night, **4% drop (`0.37%/hr`)**, and flat **5.0–5.2 MB RSS** across 24.6 h.
  - **Two edge cases caught & fixed (`5a24ba9`, `b22960e`):**
    1. `src/daemon.c` & `syslog/daemon.c`: added `wake_anchor` tracking so a `1`-jiffy `eink-reader` housekeeping tick within `<= 2 s` of an hourly overnight RTC alarm (`>= idle_secs` sleep) is ignored instead of inserting a `1`-second SQLite row overnight (zero extra wakeups, zero impact on real page turns).
    2. `src/tracker.c` & `test/test_tracker.c`: guarded `tracker_note_activity()` when `wall_now - prev_end > PRESENCE_GAP_SECONDS` so a daemon restart hours after `explorer-3.db` was last flushed breaks cleanly into a fresh Day-2 row instead of stretching yesterday's closed row across midnight.
- **Bundles built & deployed:**
  - Archived `BeyondStats-f110` to `to_install/archive/BeyondStats-f110/` (`5a24ba9`), passed full `make check` + isolated `syslog` ASan/UBSan tests + 50-line JSONL validation.
  - Built & shipped **`BeyondStats-f114`** (non-telemetry live bundle) in `to_install/live/BeyondStats-f114.zip` (SHA-256 `c235feace9ebe96cd1dd1843646aa6462d5aa1d00550d6c132f79c32ae21a8b0`, `9971d27`).
  - Built & shipped **`BeyondStats-f116-syslog`** in `to_install/to_syslog/BeyondStats-f116-syslog.zip` (SHA-256 `03bc3db5944f49368fad024c5b8d51cbeeebcba2e155855c99f4ebd0c9d2bd5b`) and deployed it to the USB-mounted PB619 (replacing old `f112` + old `syslog.jsonl` while keeping `system/beyondstats/beyondstats.db` untouched).
- **Code-only Repomix snapshot & PB619 device-log archive (`000e191`, `66c98ab`):**
  - Tightened `repomix.config.json` to exclude all `**/*.md`, `docs/**`, `packaging/INSTALL.txt`, `LICENSE`, `repomix.config.json`, `vendor/**`, `to_install/**`, `audit/**`, and `syslog/**` while keeping `CMakeLists.txt` and all production/test/build code, and regenerated `docs/repomix-output.xml` (**61 pure code/build/test files**, 175,318 tokens, Secretlint clean).
  - Created `syslog/device_logs/` with `README.md` (cross-run summary table) and preserved PB619 logs from Runs 1–3 (`f103`, `f108`, `f112`) for future regression comparisons.

## `BeyondStats-f110` live build & 1-jiffy PB619 buffered-reading fix (2026-12-26, `20564c9`, `ad72854`, `b2cd5c7`)

- **16.7-hour PB619 overnight + reading log findings (`f108-syslog`):**
  - **Battery & deep sleep verified A+:** Across 14.8 hours locked overnight (`20:33 → 11:50`), PB619 stayed in **99.94% kernel deep sleep** (`31 s` awake out of `53,136 s`), BeyondStats daemon consumed only **200 ms CPU all night** (`~13.5 ms/hr`), RAM stayed flat at **5.0–5.2 MB**, and battery dropped only **5% (`0.34%/hr`, `99% → 94%`)**. All 17 overnight wakeups were PocketBook's own 59-minute (`3,541 s`) firmware RTC alarm; `/tmp/lock` stayed `true` continuously even while actively reading (confirmed not a lock-screen indicator).
  - **Reading-time undercount caught & root-caused:** A 61.7-minute morning session (`11:50 → 12:52`, pages `77 → 89`, ~43 min of `< 5 min` page turns) recorded only `12.3 min` (`740 s`) in `beyondstats.db` due to two exact causes: (1) `eink-reader.app` uses only `~1` jiffy (`10 ms`) per page turn (35 jiffies across 60 min / 12 pages), so `READER_ACTIVITY_JIFFIES = 2` with per-tick `last_reader_cpu` resets dropped 1-jiffy page turns and triggered false idle breaks; (2) once `session_broken` flipped `true`, `loop_boot_delta >= 30` treated every normal 35–55 s page-turn suspend as a wake-from-lock and skipped CPU checks for ~15 min until `explorer-3.db-wal` flushed.
- **Fixes applied (`20564c9`, `b2cd5c7`):**
  - `src/daemon.c` & `syslog/daemon.c`: lowered `READER_ACTIVITY_JIFFIES` from `2` to `1` and only advance `last_reader_cpu` on init/wrap or consumed activity; changed the `session_broken` wake-from-lock threshold from `loop_boot_delta >= 30` to `loop_boot_delta >= idle_secs` (`300 s`, matching the observed `609–3,542 s` overnight wakeups vs `25–215 s` active page turns) and fixed the `gap >= idle_secs` branch so a real page turn on resume is never skipped; logged `reader_cpu_jiffies` on `wakeup` events in `syslog/daemon.c`.
  - `src/tracker.c`: guarded normal `tracker_observe()` writes with `max(s->position_ts, t->cur_activity_ts)` so delayed firmware `explorer-3.db-wal` flushes (observed 5 min behind wall clock on PB619) never rewind `end_time` backwards.
  - `test/test_daemon.c`: updated Test 5 to use 1-jiffy page-turn increments (`cpu += 1`) for both active reading and buffered resume. Full `make check` and isolated `syslog` ASan/UBSan tests + 50-line JSONL validation passed.
- **Bundles built & deployed:**
  - Archived `BeyondStats-f106` to `to_install/archive/BeyondStats-f106/` (`20564c9`).
  - Built & shipped **`BeyondStats-f110`** (non-telemetry live bundle) in `to_install/live/BeyondStats-f110.zip` (SHA-256 `a8ee50853d101903cf7b16174cad56660d05304ebfe607c43b7fdb2f660813cf`, `ad72854`), updated `README.md`, `FORK_CHANGES.md`, `to_install/README_FIRST.txt`, and refreshed `docs/repomix-output.xml`.
  - Built & shipped **`BeyondStats-f112-syslog`** in `to_install/to_syslog/BeyondStats-f112-syslog.zip` (SHA-256 `c7e352999fec2cbaddce699949fe4494fbb64fb83c146f404cc82ca71cf8f7e6`) and deployed it to the USB-mounted PB619 (replacing old `f108` + old `syslog.jsonl` while keeping `system/beyondstats/beyondstats.db` untouched).

## `BeyondStats-f106` live build & buffered `eink-reader` reading-time fix (2026-12-25, `3a0ad40`, `75b5727`, `cec1eb1`)

- **On-device PB619 diagnostic findings:** Analyzing `applications/beyondstats/logs/syslog.jsonl` from PocketBook PB619 confirmed the overnight battery-drain fix worked (0.56 s daemon CPU over 3+ hours, 98–99.6% kernel deep sleep, 0% battery drop across 20 min locked), **but** revealed why Overview undercounted ~30 min of reading as 3 min: stock `eink-reader.app` buffers page turns in RAM and does not write `explorer-3.db` for the entire reading session (54 minutes in the trace) until the book is closed.
- **Zero-battery-regression fix (`3a0ad40`):**
  - `src/tracker.{h,c}`: Added `cur_activity_ts` and `tracker_note_activity(t, present, wall_now)` to keep the active session budget aligned with verified reading time, checkpointing to `beyondstats.db` at most once every `>= 60 s` of active reading (zero idle writes) and creating a fresh session row on buffered post-lock resume; fixed `tracker_break_session()` to flush through `max(cur_activity_ts, cur_pos_ts)` and `tracker_observe()` so exit flushes with changed `cpage` always land even when `position_ts <= cur_pos_ts`.
  - `src/daemon.c`: Added RAM-only `/proc/<pid>/stat` (`utime + stime`) CPU-tick sampling (`READER_ACTIVITY_JIFFIES = 2`) on an awake-only `CLOCK_MONOTONIC` 1 s poll timer while a book is open (`-1` infinite sleep when no book is open). Because `CLOCK_MONOTONIC` freezes completely during CPU suspend, this causes **0 wakeups while locked/suspended overnight**, credits `present += gap` on active buffered page turns, breaks cleanly after 5 minutes of flat reader CPU with 0 idle seconds credited, and handles buffered post-lock resumes cleanly.
  - `test/test_tracker.c` & `test/test_daemon.c`: Added regression coverage for 35-min buffered PB619 reading, overnight lock break + Day-2 resume, and live mock `/proc/<pid>/stat` CPU activity / flat-CPU idle break / buffered resume / exit flush. Full `make check` passed (9 tripwires, `sh -n`, 10 normal + 10 ASan/UBSan `-Werror` host suites, normal + ASan cover-parser fuzzing).
- **`BeyondStats-f106` live bundle (`75b5727`):**
  - Archived `BeyondStats-f101` to `to_install/archive/BeyondStats-f101/`, built all three ARM EABI5 binaries rootlessly via `bwrap`, populated `to_install/live/` with `BeyondStats-f106.zip` (SHA-256 `5b7f158d7f9e8dc54914b1afa9963a95493084605e2692f6681e5474bb03a080`), updated `README.md` (explicitly noting that the logger variant is separate and test-only while the main build tracks/stores zero telemetry), `FORK_CHANGES.md`, `to_install/README_FIRST.txt`, and refreshed `docs/repomix-output.xml`.
- **Isolated Diagnostic Syslog Variant updated to `BeyondStats-f108-syslog` (`cec1eb1`):**
  - Mirrored the exact buffered-reading fix into `syslog/daemon.c`, added `reader_cpu_jiffies`, `reader_cpu_delta`, `tmp_lock` (`/tmp/lock` probe observed on PB619), `buffered_activity`, and `session_resume_buffered` JSONL events; verified under ASan/UBSan `-Werror` with all 50 emitted JSONL lines validated via `json.loads()`.
  - Built and packaged `to_install/to_syslog/BeyondStats-f108-syslog.zip` (SHA-256 `322f333b364527febd32ff22c59c668a100163daa67156331320976b4ad8602a`) and deployed it to the attached PB619 over USB (replacing old `f103` while leaving `system/beyondstats/beyondstats.db` untouched).

## Isolated Diagnostic Syslog Variant (`syslog/` & `to_install/to_syslog/`, 2026-12-25, `4822c8e`, `9361eab`)

- **Strict separation from main app:** All diagnostic telemetry code lives exclusively under `syslog/` (`telemetry.{h,c}`, `daemon.c`, `stats_bridge.cpp`, `inkview_main.c`, `CMakeLists.txt`, `test_telemetry.c`, `README.md`). The production codebase (`src/`, `qt/`, `inkview/`, `CMakeLists.txt`, `Makefile`, `test/`) and `to_install/live/` (`BeyondStats-f101`) remain 100% non-telemetry and untouched.
- **On-device JSONL output:** Installed from `to_install/to_syslog/` (`BeyondStats-f103-syslog.zip`, SHA-256 `6857b6612d4f42644db795b73204e7bee5912b478e66363fce674d8a532e712a`, with pre-created `beyondstats/logs/`). Writes event-driven, self-contained JSON Lines (no extra polling timers; auto-rotates at 2 MiB) to `applications/beyondstats/logs/syslog.jsonl` recording wall/boot/monotonic timestamps, battery `%`/status/mV/temp, RAM `%`, process RSS & CPU ms, wakeup reasons, suppressed `-shm` count, kernel deep-sleep duration (`suspended_sec`), battery delta & `drain_pct_per_hr` on unlock/wake, reading sessions, 5-minute idle/lock breaks, UI foreground/background state, and `/tmp` + `/sys/class/power_supply` directory probes (`env_probe`).
- **Verification:** `syslog/test_telemetry.c` and `test/test_daemon.c` linked against `syslog/{daemon.c,telemetry.c}` passed under ASan/UBSan `-Werror` (all 40 emitted daemon JSONL lines validated with Python `json.loads()`); all three ARM EABI5 binaries built cleanly via `bwrap` and passed `SHA256SUMS` / `SCRIPTS.SHA256` / ZIP integrity checks.

## `BeyondStats-f101` live build & overnight battery-drain fix (2026-12-25, `eb128f4`, `334f5f2`, `af837ff`)

- **Symptom:** PocketBook drained >10% battery overnight while locked with Wi-Fi off when a book was left open in `eink-reader.app`.
- **Root causes found & fixed (`eb128f4`):**
  1. **2-second `-shm` self-trigger loop (`src/daemon.c`):** `watch_library()` watched all files in `explorer-3/` without filtering out `explorer-3.db-shm`, and `drain_inotify()` ran *before* `tracker_read_state()` rather than after. Because `eink-reader.app` remains alive while locked, each `tracker_read_state()` touched `-shm`, immediately re-triggering `poll()` every `DEBOUNCE_SECONDS` (2 s) all night. Fixed by filtering `inotify` events strictly to `explorer-3.db` / `-wal` / `-journal` (ignoring `-shm` in place), skipping SQLite opens whenever the `(mtime, size)` `stat()` fingerprint is unchanged, and draining `wfd` right after `tracker_read_state()`.
  2. **Unconditional 30 s polling & idle/lock accounting (`src/daemon.c`):** Replaced fixed 30 s polling with true event-driven infinite sleep (`poll(..., -1)`) whenever no book is open (`!was_active`) or after 5 minutes without a page turn (`session_broken == 1`). Idle/lock gaps now measure from `last_activity_mono` (last real book open or page turn, not poll wakeups), so 5 minutes of no activity cleanly ends the session with **0 idle/locked seconds** credited and drops into infinite sleep until the next DB write. Added cached reader PID validation (1 procfs read instead of full `/proc` scans) and Linux `pidfd_open()` support for instant reader-exit wakeups with zero intermediate polling; also captures any final page/completion write on book close.
  3. **Background UI timers (`qt/src/stats_bridge.cpp`, `qt/qml/StreakTab.qml`, `inkview/main.c`):** Paused Qt `inversionTimer_` (2 s) and `dayRolloverTimer` (60 s) when `QGuiApplication::applicationState() != Qt::ApplicationActive`, and paused InkView `poll_data_changes` (2 s) on `EVT_HIDE` / `EVT_BACKGROUND` (resuming and refreshing on foreground).
  4. **Tests (`test/test_daemon.c`, `Makefile`, `test/include/sys/inotify.h`):** Switched Linux host `test_daemon` to real kernel `<sys/inotify.h>` (with clean `ENOSYS` fallback on macOS) and added Test 4 verifying `-shm` spam is ignored, idle/lock timeout credits 0 seconds and enters infinite sleep, and the next real DB write wakes the daemon to start Session 2.
- **`BeyondStats-f101` live bundle:**
  - Archived `BeyondStats-f97` to `to_install/archive/BeyondStats-f97/` (`334f5f2`) and built all three ARM EABI5 binaries from commit 101 rootlessly via `bwrap`.
  - Populated `to_install/live/` with `BeyondStats-f101.zip` (SHA-256
    `2d226080af4e9c7a72ec39f182901fc98e5c5129176953c4cdc9e66977ac2d9f`),
    refreshed `docs/repomix-output.xml`, and passed full `make check` (9 tripwires, `sh -n`, 10 normal + 10 ASan/UBSan `-Werror` suites, normal + ASan cover-parser fuzzing). No GitHub release drafted.

## `BeyondStats-f97` live build & second-opinion hardening (2026-12-23, `17394b4`, `c9e88c8`, `9875ef5`)

- **8 verified fixes from external second-opinion review (`17394b4`):**
  - `src/daemon.c`: verified `(st_dev, st_ino)` after `flock()` in both
    `acquire_pidfile()` and `cleanup_stale_pidfile()` to close the concurrent
    unlink/recreate PID-file inode race.
  - `src/tracker.c`: prevented re-adopting an existing session row from
    rewinding `end_time` backwards or doing an unnecessary flash write when
    `s->position_ts <= lat_end`; guarded `PRAGMA user_version = 1` against
    downgrading newer schema versions.
  - `src/stats_model.c`: aligned `add_finished_book_hour_allocation()` with
    `enrich_finished_book()` to prefer live `source->npage` from
    `explorer-3.db` over cached `stats.db` so Streak and Completed hours stay
    identical across font-size/page-count changes.
  - `src/stats_db.c`: added `date(end_time,'unixepoch','localtime') <= date('now','localtime')`
    to `logical_session_stats()`, `stats_overall()` pace, `stats_book_progress()`,
    `stats_book_activity()` reading days, and `stats_book_span_dates()`.
  - `qt/src/stats_bridge.{h,cpp}` + `qt/qml/main.qml`: added dedicated
    `updateAvailablePrompt()` signal + `updateDialog.z: 11` so manual
    **Settings → Check now** displays the GitHub update popup above Settings
    and dismissed popups never re-open on unrelated `updateChanged()` signals;
    checked `BEYONDSTATS_OTA=off` before prompting for Wi-Fi.
  - `src/updater.c`: fixed `v2.0.0+` semver vs `f<N>` ordering in
    `bs_update_version_compare()`, parsed the in-memory `QuickDownloadExt3`
    JSON directly without writing/unlinking temp flash files, and cleared
    `info->current_version` on error in `bs_update_read_current()`.
  - `src/app_icons.c`: checked all `$.view.groups[*].apps` arrays so moving
    BeyondStats into another desktop folder does not duplicate it into group 0.
  - `packaging/BeyondStats.app`, `inkview/main.c`, `qt/qml/StreakTab.qml`:
    atomic temp-file + `cmp -s` + `mv` fallback in `move_file_safe()`,
    `SetClip` bounds on InkView Completed detail title/author, surfaced
    `autostart.message` when disabled, singular `1 LESETAG IN` / `1 READING DAY IN`,
    removed dead `current_year`/`current_month`, and UTC-based DST-safe
    day-of-year calculation in `StreakTab.qml`.
  - *(Note: review item #1 regarding `src/autostart.c` `trim()` was verified as
    a false positive — the C string literal uses single-backslash `[! \t]`,
    emitting an actual ASCII TAB byte `0x09`.)*
- **`BeyondStats-f97` live bundle:**
  - Archived `BeyondStats-f90` to `to_install/archive/BeyondStats-f90/`
    (`c9e88c8`) and built all three ARM EABI5 binaries from commit 97 rootlessly
    via `bwrap`.
  - Populated `to_install/live/` with `BeyondStats-f97.zip` (SHA-256
    `160fc091984d8a1488c90c387968d3f17a419fefa15ccf4d7f8b3ae3e9f4a894`),
    configured Repomix (`repomix.config.json` → `docs/repomix-output.xml`,
    70 tracked files, Secretlint clean), and passed full `make check`
    (`9875ef5`). No GitHub release drafted (per owner request); ready for USB
    testing from `to_install/live/`.

## `BeyondStats-f90` shippable live build & full Audit 5 closure (2026-12-23, `408c478`..`cdb8751`)

- **Closed all remaining Audit 5 MEDIUM/LOW items (`AUD-304`, `AUD-306`, `AUD-307`, `AUD-106`):**
  - **`408c478` (`AUD-304`):** unified `recovered = 0` and
    `<= date('now','localtime')` filters across `stats_overall()`,
    `stats_book_progress()`, `bs_load_year()`, `add_finished_book_hour_allocation()`,
    and `bs_load_month()`, with regression assertions in `test/test_stats_model.c`.
  - **`5b426e4` (`AUD-306`):** added a live `/proc/<pid>/exe` upgraded-daemon
    handoff test in `test/test_daemon.c`.
  - **`635f26c` (`AUD-307`, `AUD-106`):** removed remaining unused
    `bs_load_year_books()` and `bs_valid_relative_filename()` (migrating all
    test coverage to `bs_load_completed_books()`), refactored RFC 1952 gzip and
    FB2 XML cover extraction into pure in-memory helpers, added 5,000-iteration
    grammar-seeded mutation fuzzing for EPUB OPF, FB2 XML/base64, gzip, and
    ZIP/CBZ cover parsers in `test/fuzz/fuzz_smoke.c`, and added ASan/UBSan
    `fuzz-smoke` to `make check`.
  - **`cdb8751`:** marked [audit/RESOLUTION_PLAN_5.md](../audit/RESOLUTION_PLAN_5.md)
    complete (zero CRITICAL/HIGH/MEDIUM/actionable LOW findings) and archived
    `BeyondStats-f85` to `to_install/archive/BeyondStats-f85/`.
- **`BeyondStats-f90` live bundle:**
  - Built all three ARM EABI5 binaries (`beyondstats-qt-softfp`,
    `beyondstats-inkview-softfp`, `beyondstats-inkview-hardfp`) from commit 90
    (`cdb8751`) rootlessly via `bwrap`.
  - Populated `to_install/live/` with `BeyondStats-f90.zip` (SHA-256
    `41c44ac708706b0d08688b5d1138ef2af84f76e434f31292ebacecb53aa6706c`),
    verified `SHA256SUMS` / `SCRIPTS.SHA256` (`BeyondStats.app` only), and
    passed full `make check` (9 tripwires, `sh -n`, 10 normal + 10 ASan/UBSan
    `-Werror` suites, and normal + ASan/UBSan cover-parser fuzz smoke).
  - No GitHub release drafted (per owner request); ready for USB testing from
    `to_install/live/`.

## `BeyondStats-f85` live build & Audit 5 remediation (2026-12-23, `eccbfe9`..`02dc854`)

- **Completed book details (`eccbfe9`, `1b66016`):**
  - `src/stats_db.{h,c}` + `src/stats_model.{h,c}` + `qt/src/stats_bridge.cpp`:
    added `stats_book_span_dates()` and `days_spent` / `daysSpent` computing
    inclusive calendar days spent from start to finish (`completed_at` / latest
    session vs. earliest session).
  - `qt/qml/CompletedTab.qml`, `qt/qml/main.qml`, `inkview/main.c`: show
    compact 3-word truncated titles under each cover on the Completed shelf
    (constrained to cover width), and open a `"Book details"` / `"Buchdetails"`
    popup on tap displaying full wrapping title, full wrapping author name,
    Days spent, Time spent reading (`h m`), and Sessions spent reading.
- **Audit 5 WP-01..WP-04 (`9d4d94e`, `63ad250`, `5e759e9`, `1b66016`, `02dc854`):**
  - **WP-01 (`63ad250`):** replaced `adopt_recent_row()` in `src/tracker.c`
    with `find_latest_session_row()` so daemon restarts after `> 5 min` sleep
    breaks start a new row instead of overwriting Row 1's `end_time` across
    Row 2 (`AUD-301`); added rollback on `write_current()` failure and
    10×50 ms `acquire_pidfile()` retry after `stop_daemon()` in `src/daemon.c`
    (`AUD-306`).
  - **WP-02 (`5e759e9`):** removed `packaging/activate-release` and all dormant
    release-notes / "What's new" code & UI (`bs_update_release_notes*`,
    `releaseNotesDialog`, `draw_release_dialog`); removed `NetDisconnect` /
    `reconnect_network()`; kept only the single-attempt (10 s) check-only
    Wi-Fi notifier popup with link + Close button, checking
    `bs_update_network_connected()` on the Qt main thread and joining worker
    threads with a 12 s wait in `~StatsBridge()` (`AUD-302`).
  - **WP-03 (`1b66016`):** added `<= date('now','localtime')` guards to
    Streak year/month sums and finished-book hour allocation (`AUD-304`) plus
    Completed grid/dialog refinements.
  - **WP-04 (`02dc854`):** standardized release and archive naming everywhere
    to `BeyondStats-fXY` (hyphen, never underscore) across `to_install/archive/`
    (`BeyondStats-f33.rar`, `BeyondStats-f51.rar`, `BeyondStats-f59/`,
    `BeyondStats-f65/`, `BeyondStats-f75/`) and `docs/BUILDING.md`.
- **`BeyondStats-f85` live bundle:**
  - Built all three ARM EABI5 binaries (`beyondstats-qt-softfp`,
    `beyondstats-inkview-softfp`, `beyondstats-inkview-hardfp`) from commit 85
    (`02dc854`) rootlessly via `bwrap`.
  - Populated `to_install/live/` with `BeyondStats-f85.zip` (SHA-256
    `3bb827a1d1d9bccfd2f92c0009d62bc80dd0c0c9cd9594337220e9ddae79a16e`),
    verified `SHA256SUMS` / `SCRIPTS.SHA256` (`BeyondStats.app` only), and
    passed full `make check` (tripwires, shell syntax, 10 host test suites,
    10 ASan/UBSan `-Werror` suites, and `fuzz-smoke`).
  - No GitHub release drafted (per owner request); ready for USB testing from
    `to_install/live/`.

## `BeyondStats-f75` live build & session-average fixes (2026-12-23, `7fe6641`, `bd5e46e`)

- **Session boundary & `avg min/session` fixes (`7fe6641`):**
  - `src/stats_db.{h,c}`: merged consecutive positive same-book rows within
    `SESSION_MERGE_GAP_SECONDS` (300 s) into one logical session (covering both
    midnight splits and brief exits such as checking BeyondStats or Home),
    excluded zero-second rows from bridging, and kept the `>= 60 s` qualifying
    session threshold for both `session_count` and `avg_session_min`.
  - `src/tracker.{h,c}` + `src/daemon.c`: added `tracker_break_session()` on
    idle/sleep gaps `> PRESENCE_GAP_SECONDS` (5 min) while `eink-reader` stays
    open so separate sittings create distinct session rows instead of merging
    across hours or rewriting Day 1's `active_seconds` on overnight sleep;
    brief unlocks without page turns create zero rows.
  - `src/daemon.c`: compared `/proc/<pid>/exe` against `/proc/self/exe` when
    `daemon.pid` is already locked and gracefully replaced an older-release
    daemon on startup without requiring a reboot.
  - Verified with `make test-asan` (all 10 suites under ASan/UBSan `-Werror`),
    `sh tools/check.sh`, and InkView `-fsyntax-only -Werror`.
- **`BeyondStats-f75` live bundle (`bd5e46e`):**
  - Built all three ARM EABI5 binaries (`beyondstats-qt-softfp`,
    `beyondstats-inkview-softfp`, `beyondstats-inkview-hardfp`) from commit 75
    (`7fe6641`) rootlessly via `bwrap` and `~/.cache/beyondstats-toolchains/`.
  - Archived previous `f65` bundle to `to_install/archive/BeyondStats-f65/`
    (and later archived `f75` to `to_install/archive/BeyondStats-f75/`).
  - Populated `to_install/live/` with `BeyondStats-f75.zip` (SHA-256
    `dfd13ba8f45e89e065aef860da4340b02d005fc2f3efc6c918981970b14b05e6`),
    verified `SHA256SUMS` / `SCRIPTS.SHA256`, bumped `VERSION` to `f75`, and
    updated `packaging/INSTALL.txt` & `to_install/README_FIRST.txt`.
  - No GitHub release drafted (per owner request); ready for USB testing from
    `to_install/live/`.

## Audit 4 remediation — WP-01 through WP-05 (2026-12-23, `2f83425`..`77be5e6`)

Executed [audit/RESOLUTION_PLAN_4.md](../audit/RESOLUTION_PLAN_4.md) under locked
owner decisions D1–D5:

- **WP-01 (`2f83425`, Check-only updater, D1 & D4):** removed all Wi-Fi ZIP download,
  extraction, staging, activation, signature stub, and restart code from
  `src/updater.{h,c}`, Qt, and InkView. Kept only read-only GitHub Releases
  version checks when Wi-Fi is available, displaying a closeable popup directing
  the user to `github.com/Lithexf/BeyondStats` for manual USB updates. Fixed
  `f<N>` / `beyondstats-f<N>` / `vM.m.p-fork.<N>` version parsing and
  `QThread` shutdown/main-thread Wi-Fi prompt safety (`AUD-208`).
- **WP-02 (`8330f5c`, Migration & legacy cleanup, D3):** hardened `src/app_icons.c`
  `view.json` legacy cleanup (`ENOENT` guard, array guards, integer group
  ordering); coupled legacy `-wal`/`-shm` migration in `packaging/BeyondStats.app`
  to whether `betterstats.db` moved and added legacy `covers/` recovery; added
  automatic `betterstats-handler.app` cleanup in `src/autostart.c` once
  `BetterStats.app` is deleted.
- **WP-03 (`355ab28`, Performance):** lazy-loaded Qt tabs (`if (visible) refresh()`),
  eliminated per-book `explorer-3.db` reopens in Completed, and replaced N+1
  SQLite queries in `bs_load_year()` with a single grouped query + binary search.
- **WP-04 (`dc4c387`, Sessions & UI polish, D2):** unified qualifying reading session
  threshold to `>= 60` seconds for both `session_count` and `avg_session_min`,
  excluded recovered rows from `today_secs`, guarded `bs_load_year()` against
  future dates, added saturating duration sums, fixed InkView Overview arrow hit
  area (`AUD-205`), Completed page/dialog stability across live reload
  (`AUD-206`), UTF-8 cover fallback initials (`AUD-209`), Qt Calendar day-dialog
  refresh, Overview empty-book layout and `h`/`Std` unit, and `BEYONDSTATS_PREPARED=1`
  deduplication.
- **WP-05 (`77be5e6`, Cleanup, local `make check`, & docs, D5):** wired `bs_valid_cache_key`,
  `bs_parse_date_strict`, and `tracker_open_readonly`; removed dead `bs_log`,
  `bs_time`, `bs_check`, and unused `sha256` files; fixed remaining
  `Better-Stats-Handler` / `Better Stats` brand leaks; expanded `fuzz_smoke.c`
  to `patch_handler_config`; added `make check` local gate (no GitHub Actions
  CI); synced docs.

## Release 4 (`BeyondStats-f65` / draft `beyondstats-f66`) build & `to_install/` cleanup (2026-12-22, `1cd4f3d`)

- Built all three ARM EABI5 binaries (`beyondstats-qt-softfp`, `beyondstats-inkview-softfp`, `beyondstats-inkview-hardfp`) from commit 65 (`70886eb`) on Linux Mint without Docker by unpacking the pinned OCI toolchain images into `~/.cache/beyondstats-toolchains/` and running the exact Makefile build commands rootlessly via `bwrap`.
- Passed `sh tools/check.sh` and `make test` on host; verified all 3 ARM ELF outputs and `SHA256SUMS` / `SCRIPTS.SHA256`.
- Adopted the `fX` release naming (`VERSION` set to `f65`, package ZIP `BeyondStats-f65.zip`, SHA-256 `163caae7516e11f5230393074a1c695471c0aa66a0c8ed2c5a2b8f3b6d515fbd`); app display name remains `BeyondStats`.
- Reorganized `to_install/`:
  - `to_install/live/` holds the latest ready-to-drag bundle (`BeyondStats.app`, `icons/`, `beyondstats/`, `BeyondStats-f65.zip`, `INSTALL.txt`, `BUILD_INFO.txt`).
  - `to_install/archive/` holds older builds (`BeyondStats-f59/`, `original-upstream-v1.4.5/`, and legacy `.rar` archives).
- Saved GitHub Draft Release **Release 4 - BeyondStats f66** (`beyondstats-f66`, targeting `main`) with `BeyondStats-f65.zip` attached; ready for the owner to publish.

## Overview bottom padding / nav-bar overlap fix (2026-12-22, `4045219`)

- Symptom: on-device photo of the Qt Overview tab showed the bottom "ALL BOOKS"
  row overflowing into the firmware bottom navigation bar (`of your books
  finished` had its second line clipped, and `Books finished` / `Total reading
  time` sat directly on top of the bottom bar line).
- Root cause: extra book metadata lines (`priorSecs` + `leftSecs`), page dots,
  and longer wrapped per-book metric labels pushed the unclipped `Column`
  beyond the available tab viewport height.
- Fix (`qt/qml/OverviewTab.qml`):
  - Tightened vertical rhythm (`spacing` 20 -> 14 dp, book metadata `spacing`
    8 -> 5 dp, inner spacer 6 -> 2 dp, donut 110 -> 96 dp with 11 dp stroke,
    caption `spacing` 8 -> 6 dp), saving ~98 dp so the entire tab fits above
    the bottom bar.
  - Replaced the plain container with a clipped `Flickable`
    (`anchors.bottomMargin: Global.dp(24)`, `interactive: contentHeight > height`)
    so content cannot draw into the bottom navigation bar and falls back to
    vertical scroll only on unusually small screens or large font scales.
- Fix (`inkview/main.c`): applied matching tighter vertical spacing and 96 dp
  donut sizing in `draw_overview()`.
- Verification: `sh tools/check.sh` passed.
- **Release status:** both `50e179e` (daemon `CLOCK_BOOTTIME` / 300 s gap) and
  `4045219` (Overview bottom padding) are included in the `BeyondStats-f65`
  bundle shipped in `to_install/live/` (`1cd4f3d`) and drafted as
  `beyondstats-f66` on GitHub.

## Overview "This book today" undercount fix (2026-12-22, `50e179e`)

- Symptom: about 2 h of reading showed as ~4 min in Overview's "This book
  today" (and in every raw session total, since all of them come from the
  same `sessions.active_seconds`).
- Root cause: commit `3747359` (v2 WP-06) removed `CLOCK_BOOTTIME` from the
  daemon's presence clock and kept only `CLOCK_MONOTONIC`, which stops while
  the device is suspended. PocketBook suspends the CPU between page turns
  while a page is being read, so only the awake seconds around each page turn
  were credited.
- Fix: `src/daemon.c` `presence_clock_seconds()` uses `CLOCK_BOOTTIME`
  (falling back to `CLOCK_MONOTONIC`). That clock includes suspend and still
  never steps with the RTC. Locked standby stays excluded by
  `PRESENCE_GAP_SECONDS` and `SECONDS_PER_PAGE_CAP`. `tools/check.sh`
  now has a tripwire that fails if the daemon stops using `CLOCK_BOOTTIME`.
- `PRESENCE_GAP_SECONDS` raised from 120 s to `SECONDS_PER_PAGE_CAP` (300 s).
  With suspend counted, each gap is the time spent on one page, so the old
  limit dropped every page read slower than 2 minutes entirely. Gaps above
  5 minutes are still treated as walked away / locked.
- "Today" has never had a minimum: every recorded second counts. The 60 s
  `MIN_SESSION_SECONDS` filter applies only to the session count and average
  session length (`logical_session_stats()`).
- Overview itself was confirmed to use raw measured data only:
  `stats_book_activity()` sums `active_seconds` for this book today, and
  per-book pages/hour is measured pace only. The extrapolation
  (`estimate_prior_seconds()`) appears in Overview only in the book header's
  "Read: ~X" line, broken down as "tracked · ~prior". Otherwise it is used by
  Completed and Streak.
- Already-recorded undercounted sessions cannot be recovered; new sessions
  are measured correctly once the fixed daemon runs on the device.

## Audit 2 decisions applied (2026-12-21)

- Midnight-split reads now count as one logical session for per-book
  `session_count` and average session time; the new `stats_book_activity()`
  helper reuses `logical_session_stats()` from `stats_overall()`.
- Per-book pages/hour now shows an em dash ("no estimate") when no
  book-specific pace was measured. The overall pages/minute fallback is used
  only inside the existing `prior_seconds` extrapolation estimate, never as a
  displayed Overview value.
- Regression coverage was added in `test/test_consistency.c` for the 40 s +
  40 s midnight merge, today/session scoping, and missing per-book pace.

## Launcher logo fix (2026-12-21)

- Replaced the old launcher glyph with a new 106x128 8-bit BMP mark (solid
  open book + rising bars) in normal and focused variants. `tools/make_icon.py`
  regenerates both `qt/qml/beyondstats*.bmp` files and embeds them as
  `src/app_icons_data.h`.
- Root causes fixed: the old installer returned as soon as `U_beyondstats`
  existed, so stale/broken entries were never repaired; icon registration ran
  only in Qt `main()`, so hard-float readers (which exec InkView directly) and
  Qt-fallback paths could miss it entirely.
- Added shared `src/app_icons.c` (`bs_icons_install()`): atomically writes the
  two BMPs, updates the existing/creates the `U_beyondstats` view.json entry
  with absolute `icon`/`focused_icon` paths, appends it once to the first app
  group, backs up the original view.json, and creates a minimal view when
  absent. It is called from Qt `ensureRegistered()` and InkView `--prepare` plus
  normal InkView launch. `test/test_icons.c` covers exact embedded bytes,
  idempotent reinstall, and repair of an old wrong entry.

## Repository organization (2026-12-21)

- Guides and internal handover now live under `docs/` (`BUILDING.md`,
  `KOREADER.md`, `HANDOVER.md`, plus a `docs/README.md` index); preview images
  moved to `docs/images/`.
- Resolution records were consolidated under `audit/resolution/`; audit reports,
  maps, plans and notes remain under `audit/`.
- Main `README.md` was tightened and now includes an annotated ASCII layout and
  runtime data-flow graph.

## Unified Streak and Completed reading hours (2026-12-21)

- Extracted `estimate_prior_seconds()` from `enrich_book()` so Completed and
  Streak share the exact extrapolation formula (tracked-page speed, 5-page /
  5% offset guard, fallback). `enrich_finished_book()` is shared by
  `bs_load_completed_books()` and the new Streak allocation.
- `bs_load_year()` keeps raw recorded seconds for in-progress books, then adds
  `prior_seconds` only for finished books. Allocation rule: every recorded
  session stays on its own local calendar date; the prior estimate is split
  proportionally by `recorded seconds in period / total recorded seconds for
  the book`. A book entirely inside the requested month/year therefore adds
  exactly its Completed `book_seconds + prior_seconds` total to Streak. A book
  spanning periods contributes its pieces, never its full total twice.
- Allocation uses local-time `strftime` year/month filters, clamps negative
  values, skips zero/negative prior or recorded time, and falls back to raw
  recorded time when pages/speed/progress are unavailable. Completed totals
  remain `book_seconds + prior_seconds`; in-progress and Overview raw totals
  are unchanged.
- Tests cover: completed book wholly in the current month/year (4000 s equals
  the Completed detail), a 1000 s/1000 s two-month book splitting a 222 s
  prior estimate into 111 s + 111 s, a cross-year split (2880 s + 2880 s), and
  fallback to raw when prior is zero.

## Rebrand to BeyondStats (2026-12-21)

- Renamed the app, launcher, install directory, versioned binaries, QML
  resources, icons, updater assets, environment variables and documentation
  from BetterStats to BeyondStats. The upstream credit and original reference
  ZIP keep their original Better Stats names.
- The launcher migrates the former `system/pbreadstats` data directory and
  renames its database/WAL files to `system/beyondstats/beyondstats.db`, so
  existing reading history and settings survive the rebrand.
- Version and release folder use the total commit count: `v1.5.6-fork.59`
  corresponds to the 59th repository commit.

## Audit 3 remediation (2026-12-21)

- Owner decision: BeyondStats does **not** automatically remove the legacy
  BetterStats app, handler, launcher entry or icons. Users remove the old app
  manually; the README documents this and that the rebrand requires a manual
  USB install rather than old Check now.
- Hardened the legacy stats migration: recover legacy DB+WAL+SHM into an
  already-existing BeyondStats directory, never overwrite a new database, and
  verify/fallback-copy before removing a legacy file. Launcher tests cover the
  successful directory move and the existing-destination recovery path.
- Removed the stale `v1.3.2` release-notes build definition; release notes are
  disabled until versioned with the current build rather than showing old text.
- Completed-book metadata falls back to firmware `books_settings` when the
  stats `books` row is missing.

## Launcher ghost-entry fix (2026-12-21)

- On-device diagnosis after installing f59: `<device>/system/config/desktop/view.json`
  still contained legacy `U_betterstats` in both `applications` and the
  `@General` group. Its app and `betterstats*.bmp` files had been deleted by
  the user, so the firmware showed the stale "Better Stats" tile without an
  icon. `U_beyondstats` was already correctly registered with the new icons,
  but the running launcher cached the old view until reboot.
- Device-side repair: removed `U_betterstats` and its group references directly
  from the reader's view.json (backup:
  `system/config/desktop/view.json.pre-beyondstats-cleanup`). After safe eject
  and reboot the owner confirmed BeyondStats appears in the top app row with
  its logo.
- Code fix: `bs_icons_install()` now removes the stale legacy `U_betterstats`
  registration and all group references **only when**
  `applications/BetterStats.app` no longer exists. If the old app still
  exists, its entry is preserved per the owner's manual-cleanup decision.
  `test/test_icons.c` covers both cases (old entry kept while app exists,
  removed from applications and every group after it is deleted).
- Old `betterstats-handler.app` and its extensions.cfg references remain on the
  device by design; the owner handles legacy cleanup manually.

## Historical State (v1.5.6-fork.59)

Fork build version: **v1.5.6-fork.59** - BeyondStats rebrand/audit-fix release,
with the commit-count suffix matching the 59th repository commit. Upstream BetterStats
v1.4.5 is kept separately as the reference baseline.

The v1 plan is fully implemented. The v2 re-audit is on branch
`resolution/main`; its implemented work is verified by GitHub Actions run
`50881605569` and the refreshed `v1.5.6-fork.59` install bundle is in `to_install/`.
The supplied v2 file ends after WP-09, so WP-10 through WP-17 are not defined
and cannot be executed from it; exact status and remaining partial gates are
tracked in [audit/resolution/LEDGER.md](../audit/resolution/LEDGER.md).

| Work package | Status | Commit / notes |
|---|---|---|
| WP-01 Build, launcher, line endings, Makefile, CI | Complete | `d55e5a6` |
| WP-02 OTA updater / SHA-256 / atomic activation | Complete | `2aed565` |
| WP-03 Tracker integrity, midnight splits, WAL, idle writes | Complete | `a3d8787` |
| WP-04 Daemon singleton, poll/self-pipe, inotify, reader tracking | Complete | `bc11a95` |
| WP-05 Cover extractors, `same_book`, finished/streak consistency | Complete | `60d8cea` |
| WP-06 InkView stubs, leak, clipping, covers, scaling, hit testing | Complete | `58dc323` |
| WP-07 Qt/QML bridge, dialogs, atomic `view.json`, live refresh | Complete | `68859d2` |
| WP-08 Autostart handler, config parser, reader-type enum | Complete | `c839d2b`; final enum wiring fixed in `8e7a482` |
| WP-09 Cleanup, vendor upgrades, documentation sync | Complete | `6f7ca80` |

### Completed Subpage and Overview Scoping (latest feature)

- **Removed Year UI:** deleted `qt/qml/YearTab.qml`, removed its QRC entry,
  removed `StatsBridge::yearBooks()`, removed the `docs/year.png` preview, and
  replaced InkView's `TAB_YEAR`/`draw_year`/`shift_year`/month-dialog code with
  the Completed tab. The model-level `bs_load_year_books()` helper remains as a
  tested shared statistics API for compatibility; no UI route calls it.
- **Completed tab:** added `qt/qml/CompletedTab.qml`, wired as tab index 3 in
  `main.qml` (English "Completed", German "Beendet") and `TAB_COMPLETED` in
  InkView. It shows a responsive cover grid using
  `StatsBridge::completedBooks()` / `bs_load_completed_books()`. Missing art
  renders the existing bordered initial-letter fallback; zero books renders a
  clear empty state. Qt scrolls the grid; InkView paginates with Prev/Next.
- **Detail view:** clicking a completed cover opens `completedBookDialog` (Qt)
  or `DIALOG_COMPLETED` (InkView), showing title, cover, days read, time spent
  and session count. `bookId` is included in the bridge map so the open Qt
  detail dialog can be refreshed from live data.
- **Completed stats:** for each finished book (from the shared
  `finished_books()` list, newest first), `enrich_book()` runs the existing
  `stats_book_progress()` and extrapolation path: raw measured
  `book_seconds` + `prior_seconds` = `total_secs`. `prior_seconds` uses the
  existing 1-based `cpage`/`npage` formula, ignores tiny <5-page offsets, and
  uses overall pages/minute only for that prior-time estimate when the book
  has no measured speed. It guards
  `pages_per_minute <= 0`, missing `npage`, zero progress delta, short sessions,
  and clamps negative raw time to zero. Bridge values are clamped non-negative
  before QML formatting (`Tr.fmtHM`, e.g. `2h 05m`).
- **Days/sessions:** `reading_days` is
  `COUNT(DISTINCT date(end_time,'unixepoch','localtime'))` over positive,
  non-recovered sessions for that exact `book_id`. `session_count` counts
  positive **logical** sessions: `stats_book_activity()` shares the
  `logical_session_stats()` SQL in `stats_db.c` with `stats_overall()`, merging
  contiguous midnight-split rows before counting and averaging (>60 s). Dates
  remain deduplicated in local time.
- **Overview scoping fix:** `enrich_book()` now fills per-book `today_seconds`,
  `reading_days`, `session_count`, `avg_session_min` (sessions >60 s) and
  `pages_per_min` from SQL restricted to `book_id=?1`. Displayed pages/minute
  is the book's measured pace only; when it is zero the global fallback is used
  solely inside the prior-time estimate, never for the tile. Overview's tiles
  now read `tab.book.*` and are labelled "This book today / avg min/session /
  pages per hour" in Qt and InkView. Global all-books totals remain separately
  labelled in the bottom "All books" section. When a book has no measured pace,
  both UIs show an em dash ("no estimate") instead of the global pace.
  Completed Alpha's 40 s cannot
  appear as Beta's today/session time (asserted in `test_consistency.c`).
- **Reactive updates:** existing Qt `QFileSystemWatcher`/fingerprint
  `dataChanged` listener remains; `CompletedTab` refreshes on completion,
  visibility and `onDataChanged`, and `main.qml`'s `stats.onDataChanged`
  handler refreshes an open detail dialog by `bookId` (or dismisses it if the
  book disappeared). Overview/Streak/Calendar keep their guarded handlers.
  InkView's existing 2-second data-signature poll (`poll_data_changes`) now
  reloads and redraws a visible Completed or day dialog. All Qt connections are
  owned by QML objects/StatsBridge and cleaned up on destruction; no manual
  listener remains mounted after tab/dialog unmount.
- **Known follow-ups / edge cases:** recovered rows are intentionally excluded.
  If a completed book has no `npage` or no session
  rows its time/days remain safely zero/raw. Qt QML runtime and PocketBook
  on-device rendering still need the CI/device smoke checks below.
- **Build verification:** GitHub Actions run `50881605569` on `6019d4a`
  passed Linux host tests, ASan/UBSan, tripwires, ShellCheck, Qt soft-float,
  InkView soft/hard-float compile, and packaging. The `to_install/` v1.5.6-fork.59
  bundle was refreshed from artifact `17473905609`.

### Resolution Plan v2 re-audit

- **WP-00 / WP-03** — baseline/ledger added; shared validation, logging,
  time/DST, checked-I/O header, and `VERSION` added with unit tests.
- **WP-01** — added the Qt two-failure/five-minute crash-loop guard and tests;
  CMake is C11; packaging checks its scripts; hardfp image needs `zlib1g-dev`
  because `inkview.h` includes `zlib.h` (plan assumption corrected).
- **WP-02** — added `make test-asan`, `tools/check.sh`,
  `tools/check_hardfp_symbols.sh`, and CI steps for ASan/UBSan, tripwires, and
  ShellCheck. The deliberate tripwire probe failed as expected.
- **WP-04** — added working `BEYONDSTATS_OTA=off` kill-switch and test.
  Added an atomic `previous` pointer and the D5 mode-(a) signature hook;
  release pruning and deterministic restart handshake remain unimplemented.
- **WP-05** — default journal changed from WAL to TRUNCATE, WAL opt-in via
  `-DBS_USE_WAL`; busy timeout is 5000 ms; pre-migration backup + test added.
- **WP-06** — daemon uses `CLOCK_MONOTONIC` only and closes inherited fds.
- **WP-07** — cover limit reduced to 8 MiB and ZIP entry names validated.
  ZIP compression-ratio cap added; `make fuzz-smoke` now mutates validator
  inputs. Full extractor/parser fuzz coverage remains unimplemented.
- **WP-08** — added cross-tab consistency test; performance benchmark remains
  unimplemented.
- **WP-09** — existing handler/parser behavior remains green; ShellCheck clean.
- **WP-10 through WP-17** are referenced by the v2 prompt but have no
  work-package text in the supplied 461-line file, so they are `NOT DEFINED`.

### Work completed in the final pass

1. **`8e7a482` — WP-08 follow-up**
   - The core already exposed `third_party_reader`, but the Qt bridge did not
     export it and both UIs still compared English `message` strings.
   - `AutostartStatus` now carries `thirdPartyReader`; `autostartMap()` exposes
     it as `thirdPartyReader`; InkView and `main.qml` now branch on the enum
     value instead of status prose.

2. **`6f7ca80` — WP-09**
   - Removed dead APIs/state: `StatsBridge::currentBook()`,
     `bs_load_current_book()`, `stats_book()`, `bs_book.source_path`,
     `overall_stats.{books_total,books_finished,week_pages}`, and the unused
     `today_pages` / `week_secs` fields and queries.
   - Added [src/db_util.h](../src/db_util.h) for shared strict date parsing,
     calendar helpers, and the read-only `explorer-3.db` opener. Removed the
     duplicated implementations from tracker/stats model/stats DB.
   - Moved vendored code from `qt/third_party/` to [vendor/](../vendor/) and
     updated `Makefile` and `CMakeLists.txt`.
   - Upgraded SQLite to **3.55.0** and miniz to **3.1.2**.
   - Added `-DSQLITE_DQS=0` to host tests, CMake targets, and the hard-float
     build. Project sources are compiled with `-Wall -Wextra`; the vendor
     amalgamations are exempted with `-w`.
   - Updated [README.md](../README.md), [BUILDING.md](BUILDING.md), and
     [KOREADER.md](KOREADER.md) to remove the old nonexistent-daemon claims and
     document the actual tracking model, metrics, fork links, and build layout.
   - Regenerated the stale Overview and Streak previews in [docs/](./);
     README now labels previews as illustrative sample data.
   - Extended [test/test_tracker.c](../test/test_tracker.c) to cover the shared
     strict date parser, including impossible dates such as `2024-02-31`.
   - Updated [test/test_stats_model.c](../test/test_stats_model.c) to exercise the
     reading-books API instead of the removed single-current-book API.

3. **`8ed5836` — armel linker CI follow-up**
   - The first Linux CI run reached 100% linking of the Qt target, then failed
     on armel with undefined `std::__atomic_futex_unsigned_base` symbols.
   - `QThread::create()` in Qt 6.8 expands to `std::async`, whose `std::future`
     implementation emits futex calls that the device's armel libstdc++ does
     not export.
   - Replaced the three `QThread::create()` calls in
     [qt/src/stats_bridge.cpp](../qt/src/stats_bridge.cpp) with a small
     `FunctionThread : QThread` subclass. It preserves the worker-thread
     behavior and `finished`/`deleteLater` cleanup without using
     `std::async`/`std::future`.
   - The next CI run linked both soft-float targets successfully.

4. **`3cace1e` — hardfp CI build follow-up**
   - The hardfp compile initially failed because `inkview.h` includes `zlib.h`,
     while the cross-build image had dropped `zlib1g-dev` as apparently unused.
   - Restored the header package in `tools/Dockerfile.hardfp`. The hardfp build
     and final ZIP packaging then passed in CI.

## Verification Already Performed

Run on a Windows host using a local MSYS2 install with GCC 16.2.0 and GNU Make
4.4.1. All eight host suites pass via `make test`:

- `test_tracker`
- `test_daemon`
- `test_file_handler_config`
- `test_autostart`
- `test_stats_model`
- `test_sha256`
- `test_updater`
- `test_launcher.sh`

The suite also passes with the test compiler flags upgraded to
`-Wall -Wextra -Werror`; no warnings came from project sources. The only
compiler diagnostic is miniz's upstream `#pragma message` about stdio file I/O.

Additional checks performed:

- `git status --short` was empty after the code commits.
- Searches for the removed dead symbols return no hits in project source.
- Searches for QML/InkView comparisons against the autostart message strings
  return no hits.
- `vendor/sqlite3.h` reports `SQLITE_VERSION "3.55.0"`.
- `Makefile` and `CMakeLists.txt` both contain `-DSQLITE_DQS=0`.
- No upstream `nikljuel/better-stats` references remain in `src/` or `test/`.
- No `processEvents` remains in the stats bridge and no
  `QIODevice::Truncate` remains in the installer.
- All four QML tabs have `onDataChanged` handlers guarded by visibility.

### Linux CI build and package evidence

- Latest verified workflow run: `50881605569`, commit
`6019d4a1f79e2af49e1528338dc7ee4b49758047`.
- `Host tests`: success — Linux host suite, ASan/UBSan target, tripwires, and
  ShellCheck.
- `Build and package release`: success — SDK fetch, `make qt`, `make hardfp`,
  `make package`, and artifact upload.
- Artifact `BeyondStats-package` (id `17473905609`) contains
  `BeyondStats-v1.5.6-fork.59.zip`, SHA-256
`139cfbefc0dc5c08a4b40e22a90a31fecad723c6478ab021de74b1531fb709ce`.
- The refreshed bundle was flattened into `to_install/` and re-validated:
  both script checksums and all four `SHA256SUMS` entries match; the three
  executables are ARM EABI5 ELF files (two soft-float, one hard-float with VFP
  argument registers); scripts use LF endings and have mode `0755` in the ZIP.

## Remaining Device Verification

The Linux cross-build and packaging are verified. The following hardware checks
still need a PocketBook:

1. Copy the files from `to_install/live/` (`BeyondStats.app`, `beyondstats/`
   and `icons/`) into the reader's existing `applications` folder. Do NOT
   install from `to_install/archive/original-upstream-v1.4.5/`, which is only the
   unmodified upstream reference release. Then run an on-device smoke test:
   install via USB, verify Overview/Streak/Calendar/Completed metrics, read
   EPUB/FB2/CBZ, check phantom-time behavior, dark-mode covers, Back-key dialog
   handling, and Wi-Fi version-check notification popup.
2. Specifically exercise the newly wired autostart reader-type enum in Qt and
   InkView settings, since host tests cover the C enum values but not the UI
   presentation.

The original upstream reference folder includes the official
`BetterStats-v1.4.5.zip` archive and text metadata in git. Its extracted ELF
copies remain local-only because GitHub push protection rejects them on
false-positive Google OAuth client strings; extract the tracked ZIP if a local
executable copy of upstream is needed.

## Useful Commands

On Linux/WSL with Docker available:

```sh
make test
make sdk
make qt
make hardfp
make package
```

Expected test output ends with:

```text
all tracker tests ok
all daemon tests ok
all file-handler config tests ok
all autostart tests ok
all stats-model tests ok
all sha256 tests ok
all updater tests ok
all launcher tests ok
```

## Local Windows Toolchain Notes (Historical)

If running host tests on Windows via MSYS2:

- Configure the MSYS2 root mount with `acl,override` so `chmod`/`X_OK`
  tests work on NTFS.
- Run with `MSYS=winsymlinks:nativestrict` so symlink rejection tests create
  real links.
- A normal Linux host does not need any of these MSYS2 adjustments.

## Key Files for the Next Engineer

- [audit/RESOLUTION_PLAN_4.md](../audit/RESOLUTION_PLAN_4.md) — current Audit 4
  remediation plan and verification criteria.
- [audit/AUDIT_REPORT_4.md](../audit/AUDIT_REPORT_4.md) — latest full audit findings.
- [Makefile](../Makefile) — `make check`, host tests, cross builds, packaging.
- [CMakeLists.txt](../CMakeLists.txt) — Qt/InkView target definitions and vendor
  source list.
- [src/db_util.h](../src/db_util.h) — shared date/database helpers.
- [qt/src/installer.cpp](../qt/src/installer.cpp) and
  [qt/qml/main.qml](../qt/qml/main.qml) — Qt autostart enum plumbing and update popup.
- [inkview/main.c](../inkview/main.c) — InkView UI, autostart enum usage, and update popup.
- GitHub Actions CI is intentionally not enabled; use the local `make check`
  and build targets above.
- `to_install/live/` — latest prebuilt bundle; `to_install/archive/` holds older
  fork builds and the unmodified upstream v1.4.5 reference.

No known unresolved code item remains from the plan; the open work is on-device
verification listed above.
