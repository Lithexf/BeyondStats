# Audit 6 Working Notes — UI Frontends (`inkview/` + `qt/`) & UX Integrity

**Auditor:** UI Frontends & UX Integrity Forensic Auditor (AUDITOR-0 swarm)  
**Audited Commit:** `5dfa106` (`main`, BeyondStats-f198 / f199-syslog)  
**Prior Baseline:** `audit/AUDIT_REPORT_5.md` (`eccbfe9`) & `audit/AUDIT_5_CLOSURE.md` (`d534efe`, BeyondStats-f90)  
**Scope:** Exhaustive read-only inspection of every file in `inkview/` and `qt/`, cross-checked against `CMakeLists.txt`, `src/daemon.{h,c}`, `src/lockscreen.{h,c}`, `src/stats_model.{h,c}`, `src/autostart.{h,c}`, `src/updater.{h,c}`, `tools/check.sh`, and `tools/check_hardfp_symbols.sh`.

---

## 1. Complete File Inspection Inventory

Every file under `inkview/` and `qt/` was read in full:

| File | Lines | Status |
|---|---:|---|
| `inkview/main.c` | 3,072 | Inspected completely; `cc -fsyntax-only -Wall -Wextra -Wshadow -Wconversion` passed (0 warnings) |
| `inkview/hardfp_stubs.c` | 44 | Inspected completely (`STUB(StringWidth)` unused) |
| `qt/src/main.cpp` | 110 | Inspected completely |
| `qt/src/inkview_bridge.h` / `.cpp` | 17 / 87 | Inspected completely |
| `qt/src/installer.h` / `.cpp` | 21 / 61 | Inspected completely |
| `qt/src/stats_bridge.h` / `.cpp` | 94 / 719 | Inspected completely |
| `qt/qml/main.qml` | 705 | Inspected completely |
| `qt/qml/OverviewTab.qml` | 779 | Inspected completely |
| `qt/qml/StreakTab.qml` | 967 | Inspected completely |
| `qt/qml/CalendarTab.qml` | 300 | Inspected completely |
| `qt/qml/CompletedTab.qml` | 180 | Inspected completely |
| `qt/qml/PanelDialog.qml` | 126 | Inspected completely |
| `qt/qml/Tr.qml` | 29 | Inspected completely |
| `qt/qml/beyondstats.qrc` | 14 | Inspected completely (2 unused `.bmp` entries) |
| `qt/qml/qmldir` | 1 | Inspected completely |
| `CMakeLists.txt` | 80 | Inspected completely |

---

## 2. Audit 5 Delta (UI Scope)

| Audit 5 ID | Severity | Prior UI Issue | Audit 6 Status | Evidence |
|---|---|---|---|---|
| `AUD-302` | HIGH | Qt `~StatsBridge()` 5 s wait vs 40 s check; off-main-thread `NetDisconnect`/`NetConnectSilent` | **RESOLVED (Intact)** | `qt/src/stats_bridge.cpp:180-184` waits `12000 ms` against `CHECK_TIMEOUT_SECS = 10` (`src/updater.c:37`); network check/prompt runs on Qt main thread (`stats_bridge.cpp:470-479`); worker receives `BS_UPDATE_CONNECT_NONE` (`line 489`). |
| `AUD-305` | MEDIUM | Completed book detail dialog duplicated title; tight bottom padding on compact InkView screens | **RESOLVED (Mostly; residual compact overflow logged in `UI-11`)** | Header is now `"Book details"` in both `qt/qml/main.qml:197` and `inkview/main.c:1760`; body shows title, author, `Days spent`, `Time spent reading`, `Sessions spent reading`; `completed_detail_layout()` sizes dynamically (`inkview/main.c:1702-1743`). |
| `AUD-307` | LOW | Dead release-notes ("What's new") dialog UI in Qt and InkView | **RESOLVED (Intact)** | All release-notes UI removed from `qt/qml/main.qml` and `inkview/main.c`. New residual dead OTA properties (`updateDetail`, `BS_UPDATE_ERR_INSTALL`) tracked under `UI-14`. |

---

## 3. Feature Parity & English-Only Matrix (InkView vs Qt6 vs Lock Screen)

- **English-only verification:** `grep -rn -E "Buch|Lesen|Statistik|Fehler|Verbindung|Aktualisier|Konnte|nicht|geöffnet|Datenbank" src/ inkview/ qt/` and broader German UI scan returned **ZERO** German strings anywhere in `inkview/`, `qt/`, or `src/`. German removal is complete.
- **Recent feature parity check:**

| Recent Feature | InkView (`inkview/main.c`) | Qt6 / QML (`qt/`) | Parity Verdict |
|---|---|---|---|
| Overview rounded per-book card & labels (`Read Today`, `Avg. Min. / Session`, `Avg. Pages / Hour`) | Implemented (`lines 772-816`) | Implemented (`OverviewTab.qml:288-341`) | **MATCH** |
| Overview `~` removed (`Read: ...`) & `Until end: about ...` | Implemented (`lines 727, 733`) | Implemented (`OverviewTab.qml:230, 241`) | **MATCH** |
| Overview `ALL BOOKS` header + Left bento (`LIBRARY PROGRESS` donut + `<finished> / <total>` + `Lifetime reading`) | Implemented (`lines 820-904`) | Implemented (`OverviewTab.qml:357-588`) | **MATCH** (InkView text boxes undersized — `UI-03`; compact overflow — `UI-04`) |
| Overview Right card (`Pages turned` + `WHEN YOU READ` 4-bucket bars + `Peak: HH:00 – HH:00`) | Implemented (`lines 907-986`) | Implemented (`OverviewTab.qml:591-774`) | **PARTIAL** (Qt6 bolds peak row, InkView does not; InkView `lbl_h = dp(14)` clips `app.small` — `UI-03`) |
| Overview single-screen fit | Portrait only; overflows status panel in landscape (`UI-04`) | `Flickable` fallback when `contentHeight > height` (`OverviewTab.qml:91-101`) | **DIVERGED** (`UI-04`) |
| Streak 6 KPIs incl. `Lifetime reading hours` swap | Implemented (`lines 1274-1291`) | Implemented (`StreakTab.qml:340-366`) | **MATCH** (but ZERO streak counts remain on `"Streak"` tab — `UI-09`) |
| Streak 1-month heatmap card + 7-day daily stats graph | Implemented (`lines 1304-1492`) | Implemented (`StreakTab.qml:451-966`) | **MATCH** (error/fallback flaws — `UI-08`) |
| `bs_ui_set_active(1/0)` lifecycle guard | Implemented (`lines 2919, 2933, 2938, 3020`) | Implemented (`stats_bridge.cpp:119, 142, 152, 166`) | **DEFECTIVE** (`EVT_REPAINT` re-activates in background; Qt eager startup write — `UI-01`) |
| Lock screen card toggle & `bs_lockscreen_sync` | Implemented (`lines 2211-2225, 2608-2625, 2923-2926`) | Implemented (`main.qml:450-471`, `stats_bridge.cpp:120-125, 331-348`) | **PARTIAL** (silent error swallowing & main-thread blocking — `UI-07`) |
| Lock screen card labels vs Overview (`src/lockscreen.c:1450-1470`) | `Read Today`, truncated `0 min` for `<60s` | `Read Today`, truncated `0 min` for `<60s` | **MINOR DRIFT** (Lock screen uses `"Read today"`, rounded `(secs+30)/60`, `"< 1m"` for `<60s` — `UI-13`) |
| Completed cover grid & Book details dialog | 4 cols portrait, `"N completed books"` header, paginated | 6 cols portrait (`UI-10`), no header, unvirtualized `Repeater` (`UI-10`) | **DIVERGED** (`UI-10`, `UI-13`) |

---

## 4. Findings Summary

| Severity | Count | Finding IDs |
|---|---:|---|
| **CRITICAL** | 0 | — |
| **HIGH** | 2 | `UI-01`, `UI-02` |
| **MEDIUM** | 9 | `UI-03`, `UI-04`, `UI-05`, `UI-06`, `UI-07`, `UI-08`, `UI-09`, `UI-10`, `UI-11` |
| **LOW** | 3 | `UI-12`, `UI-13`, `UI-14` |
| **INFO** | 0 | — |
| **Total** | **14** | 14 new/post-Audit-5 findings (0 Audit-5 regressions) |

---

## 5. Full Findings List (CRITICAL -> INFO)

### [ID: UI-01] InkView `EVT_REPAINT` re-asserts `bs_ui_set_active(1)` and restarts 2 s polling even while hidden/backgrounded; `automatic_update` ignores visibility; Qt6 sets active before `ApplicationActive`
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B, E, F — Correctness, Data Integrity & Lifecycle
- **Audit-5 Delta:** NEW (introduced in `27b67e2`)
- **Location:** `inkview/main.c:2919, 2930-2949, 2422-2436, 2564-2569`, `qt/src/stats_bridge.cpp:119, 138-161`
- **Evidence:**
```c
// inkview/main.c:2930-2948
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
// qt/src/stats_bridge.cpp:119, 157-158
bs_ui_set_active(1);
...
if (qGuiApp->applicationState() == Qt::ApplicationActive)
    inversionTimer_->start(2000);
```
- **What's wrong:**
  1. In `inkview/main.c:2936`, `EVT_REPAINT` is grouped with `EVT_SHOW`/`EVT_FOREGROUND`, so any repaint sent while the app is hidden or backgrounded (e.g., `taskmgr` thumbnail capture, system overlay dismissal during task switch, or unlock repaint) unconditionally sets `app.ui_visible = 1`, re-writes `/tmp/beyondstats-ui.active` with InkView's live PID, runs `FullUpdate()`, and re-arms the 2-second `poll_data_changes` timer.
  2. `EVT_HIDE`/`EVT_BACKGROUND` (`line 2930`) does not cancel `automatic_update` (or `poll_data_changes`) via `ClearTimer`, and `check_for_updates()` (`line 2422`) only checks `app.exiting` — not `app.ui_visible`. Switching back to a book within 750 ms of opening BeyondStats lets `automatic_update()` pop `ShowHourglass()` / `Dialog()` on top of the reader.
  3. In `qt/src/stats_bridge.cpp:119`, `bs_ui_set_active(1)` is written unconditionally in the constructor before `engine.load()`, even though line 157 explicitly guards `inversionTimer_` on `qGuiApp->applicationState() == Qt::ApplicationActive`. If the app starts inactive and never enters `ApplicationActive`, `applicationStateChanged` never transitions out to clear the marker until process exit.
- **Impact:** Because `src/daemon.c:187-204, 874` suppresses all `eink-reader` tracking whenever `/tmp/beyondstats-ui.active` exists and its PID is alive, a background `EVT_REPAINT` silently drops **all** subsequent reading sessions in `eink-reader` and keeps the 2-second polling timer draining battery until BeyondStats is explicitly exited.
- **Root cause / vibe-code pattern:** Commit `27b67e2` dropped `bs_ui_set_active(1)` into the existing `EVT_SHOW || EVT_FOREGROUND || EVT_REPAINT` branch and into `StatsBridge`'s constructor without separating foreground activation from repaint events.
- **Related findings:** `UI-12`

---

### [ID: UI-02] `CalendarTab.qml` omits `sourceSize` on cover `Image`s, causing full-resolution decode of up to 31 covers simultaneously and full-res CPU inversion in dark mode
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** F — Performance & Memory
- **Audit-5 Delta:** NEW
- **Location:** `qt/qml/CalendarTab.qml:241-254`, `qt/src/main.cpp:51-62`
- **Evidence:**
```qml
// qt/qml/CalendarTab.qml:241-254 (NO sourceSize!)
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
- **What's wrong:** Every other cover `Image` in Qt6 (`OverviewTab.qml:176`, `CompletedTab.qml:139`, `main.qml:581`, `main.qml:637`) sets `sourceSize: Qt.size(Math.ceil(width), Math.ceil(height))` so Qt decodes covers at thumbnail size and `InvertedCoverProvider::requestImage()` (`qt/src/main.cpp:51-60`) downscales before calling `image.invertPixels()`. `CalendarTab.qml` omits `sourceSize` entirely.
- **Impact:** On a month with many distinct books (up to 31 tiles), Qt6 decodes every cover at native EPUB/CBZ resolution (often 1000×1500+ px = 6–10 MB RGBA each -> 100–250 MB uncompressed RAM on 512 MB PocketBook devices), software-downscales them on paint, and in dark mode runs `invertPixels()` over every full-resolution pixel — risking severe Calendar lag or OOM kills.
- **Root cause / vibe-code pattern:** `sourceSize` was added to other QML cover components across earlier passes while `CalendarTab.qml` was missed.
- **Related findings:** `UI-10`

---

### [ID: UI-03] InkView `draw_overview()` places `app.small` (`dp(16)`) and `app.tiny` (`dp(14)`) text inside undersized `dp(14)`–`dp(16)` boxes, causing clipping or dropped lines in bento/rhythm cards
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** H, B — UX & Rendering Correctness
- **Audit-5 Delta:** NEW (introduced in `a19d068` / `8a6a8ec`)
- **Location:** `inkview/main.c:848-850, 920-922, 929-931, 946, 955-969, 984-986, 2895-2896`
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
...
int by = ry + lbl_h + gap_lb;
fill_round_rect(row_x, by, row_w, bar_h, bar_h / 2, 0xc8c8c8);
```
- **What's wrong:** `app.small` is opened at `dp(16)` (FreeType line height ~19–22 dp) and `app.tiny` at `dp(14)` (~17–18 dp). Every other `app.small` call in `inkview/main.c` (`lines 703, 728, 1555, 1697, 1800, 1933, 2248`) uses `dp(24)`–`dp(28)`, and every other `app.tiny` call (`lines 1234, 1408, 1477, 1575`) uses `dp(18)`–`dp(22)`. In the new `draw_overview()` bottom cards, `app.small` is crammed into `lbl_h = dp(14)` (strictly smaller than the font em-size, with the bar only `dp(2)` below!) at `line 946` and `dp(16)` at `lines 849, 930`; `app.tiny` is crammed into `dp(14)`–`dp(16)` at `lines 821, 903, 921, 985`.
- **Impact:** On `600x800` (`dp(14) = 13 px` for a `15 px` font) and other PocketBook resolutions, InkView `DrawTextRect` clips descenders (`g`, `p`, `y`), overlaps the rhythm progress bars, or drops lines entirely when box height < font height.
- **Root cause / vibe-code pattern:** Bento/rhythm cards were compacted to fit one portrait screen in `8a6a8ec` by shrinking rect heights without checking `OpenFont` sizes defined at the bottom of `inkview/main.c`.
- **Related findings:** `UI-04`

---

### [ID: UI-04] Overview bottom cards overflow under the status panel in InkView on landscape/compact screens, and inner sub-cards overflow in Qt6 on compact viewports or accessibility font scaling
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** H, B — Layout & Cross-Resolution Integrity
- **Audit-5 Delta:** NEW (introduced in `a19d068` / `8a6a8ec`)
- **Location:** `inkview/main.c:830-846, 912-927, 941-952, 2364-2366`, `qt/qml/OverviewTab.qml:374-452, 504-512, 647-757`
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
  1. **InkView:** In landscape (`800x600`, `1024x758`, `1448x1072`, `1680x1264`), `imin(w, h) == height` so `app.height == 632 dp` and `app.content_height ≈ 590 dp`. With a current book (`left_seconds > 0`, `multi > 1`), `b_card_y` reaches `dp(428..470)`. `b_card_h` clamps to `dp(194)`, pushing card bottoms to `dp(622..664) > app.content_height (590 dp)`. Because InkView Overview has no scrolling and no `SetClip`, `DrawPanel()` (`line 2365`) slices off the bottom `32..74 dp` (`Lifetime reading` mini-card + `Night` bar + `Peak:` footer).
  2. **Qt6:** Even though `OverviewTab.qml` has a `Flickable` fallback, `libraryProgressCard` floors `topH` at `dp(116)` (`libBodyArea.height ≈ dp(79)`) while `donutSz (dp(54)) + dp(5) + 2-line BodyXS (~dp(30)) ≈ dp(89) > dp(79)` without `clip: true`, spilling `"of your books finished"` out of the inner card border. Similarly, `rhythmSubCard` floors at `dp(134)` (`rhythmBarsArea ≈ dp(80)`, or `~dp(62)` at 1.4× PocketBook accessibility `FontStyles.fontScale`), while 4 rows require `dp(100..124)`, causing rows to collide vertically and overlap `rhythmFooter`.
- **Impact:** Cut-off bottom cards in InkView landscape and overlapping/spilled text inside both Overview bento cards in Qt6 on landscape screens or with accessibility large fonts enabled.
- **Root cause / vibe-code pattern:** Layout constants (`194`, `116`, `134`) were tuned visually for a single portrait resolution (`PB619` / default font scale) instead of deriving minimum heights from text metrics or providing InkView scroll/clip handling.
- **Related findings:** `UI-03`, `UI-05`, `UI-11`

---

### [ID: UI-05] Neither InkView nor Qt6 handles screen rotation (`EVT_ORIENTATION` / dynamic window resize)
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, H — Correctness & UX
- **Audit-5 Delta:** NEW
- **Location:** `inkview/main.c:2873-2900`, `qt/src/main.cpp:73, 94-96`, `qt/qml/main.qml:10-11`
- **Evidence:**
```c
// inkview/main.c:2882-2885 (only in EVT_INIT; EVT_ORIENTATION is never handled)
app.width = ScreenWidth();
app.height = ScreenHeight();
app.content_height = app.height - PanelHeight();
```
```qml
// qt/qml/main.qml:10-11 (static C++ context properties from startup)
width: screenW
height: screenH - panelH
```
- **What's wrong:** Both frontends capture screen width, height, and panel height once at startup. InkView ignores `EVT_ORIENTATION` (`inkview.h:346`) completely without updating `app.width`/`app.height`/`app.content_height`, reloading fonts, or invalidating `cover_cache`; Qt6 binds root `Window` dimensions to static startup integers instead of dynamic screen geometry.
- **Impact:** Rotating a PocketBook (via G-sensor or manual rotation menu) while BeyondStats is open leaves portrait coordinates drawn onto a landscape framebuffer (or vice versa), clipping the UI and shifting all touch hit-targets away from visible controls.
- **Root cause / vibe-code pattern:** Startup-only screen metric initialization copied across both frontends with no orientation-change handler.
- **Related findings:** `UI-04`

---

### [ID: UI-06] InkView Overview touch hit-target (`dp(165)`) drifted from drawn cover height (`dp(132)`); page dots untappable in InkView and tiny (`8×8 dp`) in Qt6; Qt6 lacks hardware-key tab/page navigation
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** H, B — Touch Hit-Targets & Navigation Parity
- **Audit-5 Delta:** NEW (hit-target drift introduced in `8a6a8ec`)
- **Location:** `inkview/main.c:679, 749-764, 2856-2870`, `qt/qml/OverviewTab.qml:254-268`, `qt/qml/main.qml:158-167`
- **Evidence:**
```c
// inkview/main.c:679 vs 2858-2860
int cover_h = dp(132);
...
int top = overview_book_top();
int cover_h = dp(165);
if (y >= top && y < top + cover_h) {
```
```qml
// qt/qml/OverviewTab.qml:256-267
width: Global.dp(8)
height: width
...
MouseArea { anchors.fill: parent; onClicked: tab.bookIdx = index }
```
- **What's wrong:**
  1. `8a6a8ec` reduced InkView Overview `cover_h` from `dp(165)` to `dp(132)`, but `pointer_up()` (`line 2859`) kept the hardcoded `dp(165)`. For books without `left_seconds`, the hit zone bleeds past the first separator (`top + dp(164)`); for books with `left_seconds`, the page dots (`top + dp(170)..dp(178)`) sit outside it and have no tap handler at all.
  2. In `OverviewTab.qml:256-268`, each page dot's `MouseArea` is only `8×8 dp` (~1.3 mm on 300 PPI PocketBook screens), making direct dot selection nearly impossible by finger.
  3. `qt/qml/main.qml:158-167` only handles `Qt.Key_Home`, `Qt.Key_Back`, and `Qt.Key_Escape`, omitting the hardware `Left`/`Right`/`Prev`/`Next`/`Menu` navigation supported by InkView (`inkview/main.c:2954-3017`) for button-equipped PocketBook models (Era, Verse Pro, InkPad 4, PB619).
- **Impact:** Misaligned touch zones on InkView Overview, virtually untappable dots in Qt6 Overview, and non-functional physical page-turn/menu buttons in Qt6.
- **Root cause / vibe-code pattern:** `cover_h` was duplicated between `draw_overview()` and `pointer_up()` instead of using a shared layout helper (similar to Audit 4's `AUD-205`), and keyboard navigation was implemented only in InkView.
- **Related findings:** None

---

### [ID: UI-07] Settings error-handling & main-thread gaps: Qt6 hides Autostart errors for KOReader/third-party users and silently swallows Lock Screen errors; InkView swallows `bs_lockscreen_unload`/`bs_lockscreen_sync` errors
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, H, F — Error Handling, UX & Responsiveness
- **Audit-5 Delta:** NEW (lock screen added in `df4c6a1`)
- **Location:** `qt/qml/main.qml:426-442`, `qt/src/stats_bridge.cpp:124-125, 336-348`, `inkview/main.c:2608-2625, 2924-2926`
- **Evidence:**
```qml
// qt/qml/main.qml:426-442
StyledText {
    readonly property bool isThirdPartyNote:
        settingsDialog.status.thirdPartyReader !== 0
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
// qt/src/stats_bridge.cpp:336-348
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
  1. When `bs_autostart_set()` fails on a device with KOReader or another third-party reader, `src/autostart.c` populates `out->third_party_reader != 0` AND writes the failure reason (e.g., `"Could not write extensions.cfg"`) into `out->message`. In `qt/qml/main.qml:437-441`, the ternary overrides `status.message` whenever `thirdPartyReader` is `1` or `2` (and hides the text completely if `enabled === true` when disabling fails), swallowing the real error.
  2. `StatsBridge::setLockScreenCardEnabled()` (`stats_bridge.cpp:336-348`) logs save/unload failures only to `stderr` and casts away `bs_lockscreen_sync()`'s return code — giving the user zero UI error feedback when the switch snaps back or when BMP rendering fails.
  3. `inkview/main.c:2616, 2621` casts away `(void)bs_lockscreen_sync(...)` and `(void)bs_lockscreen_unload(1)`, silently ignoring unload/render failures (unlike `bs_lockscreen_set_enabled(1)` on `line 2612`).
  4. Both UIs run `bs_lockscreen_sync()` (full-screen 24-bit BMP render + `fsync` + `taskmgr` IPC) synchronously on the UI main thread during launch and Settings toggle (without `ShowHourglass()` in InkView or worker offload in Qt6).
- **Impact:** Failed settings changes appear as unresponsive toggles or broken lock screen cards with no explanation, and toggling/launching stalls the UI thread during BMP write/fsync.
- **Root cause / vibe-code pattern:** `thirdPartyReader` note and failure `message` share one QML `StyledText` slot; lock screen toggle was wired faster than `setAutomaticUpdates()` (which properly surfaces `kUpdateErrSettings`).
- **Related findings:** None

---

### [ID: UI-08] Streak tab error masking & wrong-year heatmap fallback in Qt6 and InkView; InkView 7-day graph traps user on empty disabled card after transient DB failure
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B, H — Error States & Data Integrity
- **Audit-5 Delta:** NEW (introduced with Streak heatmap/graph cards)
- **Location:** `qt/qml/StreakTab.qml:36, 169-187, 222-244`, `qt/src/stats_bridge.cpp:601-718`, `inkview/main.c:1033-1049, 2808-2836`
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
// inkview/main.c:1045-1048 & 2813-2818
if (app.heatmap_loaded_year == app.heatmap_year
    && app.heatmap_year_data.days > 0)
    return &app.heatmap_year_data;
return &app.year; // silently returns CURRENT year's heat[] under PAST year's header!
...
(void)bs_load_daily_series(app.context, app.graph_end_date, 7,
                           &app.daily_series, &ignored);
```
- **What's wrong:**
  1. **Qt6 error masking:** `StreakTab.qml:36` binds `hasError` directly to the shared `stats.lastError`. If `stats.year(yearNum)` fails (`yr` stays empty/stale) and the immediately following `loadGraphSeries()` (`stats.dailySeries()`) succeeds, `StatsBridge::dailySeries()` (`stats_bridge.cpp:692`) calls `clearLastError()`, wiping out the failure and rendering an all-zero KPI grid with no error banner. (`OverviewTab.qml:40-50` fixes this via local `errorMessage`; `StreakTab.qml` did not.)
  2. **InkView dead-end graph on error:** `bs_load_daily_series()` executes `memset(out, 0, sizeof(*out))` (`src/stats_model.c:2772`) before querying SQLite. On a transient `SQLITE_BUSY`/I/O error inside `pointer_up()` (`inkview/main.c:2816, 2831`), the error is discarded and `app.daily_series` is zeroed (`count=0`, `can_retreat=0`, `can_advance=0`), leaving both navigation arrows permanently disabled and trapping the user on an empty `"Last 7 days"` card until switching tabs.
  3. **Wrong-year heatmap fallback (both UIs):** When paging the heatmap card into a previous year (`viewYear != yearNum` / `heatmap_year != real_year`), if `bs_load_year()` fails, `inkview/main.c:1048` returns `&app.year` and `StreakTab.qml:174-176` retains the previous `cardYr`, silently displaying **wrong year's** heatmap squares and weekday alignment under the new `"Month YYYY"` header.
- **Impact:** Transient DB errors produce misleading all-zero stats, wrong-year heatmaps, or dead navigation controls instead of clear recovery/error states.
- **Root cause / vibe-code pattern:** Shared mutable `stats.lastError` across independent calls and ignored `bs_error` structs in interactive arrow handlers.
- **Related findings:** None

---

### [ID: UI-09] `"Streak"` tab displays zero streak metrics anywhere in either frontend while still computing and exporting 5 unused streak fields
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** H, D — UX / Product Integrity & Dead Plumbing
- **Audit-5 Delta:** NEW (introduced by `ce0cd13` + `8a6a8ec`)
- **Location:** `inkview/main.c:202, 1274-1291`, `qt/qml/main.qml:106`, `qt/qml/StreakTab.qml:10, 13, 316, 340-366`, `qt/src/stats_bridge.cpp:547, 625-628, 636-638`
- **Evidence:**
```qml
// qt/qml/StreakTab.qml:316, 340-366
// Top section: responsive 6-metric grid (3x2 portrait, 6x1 landscape) + streak summary
// 6 tiles: Hours read this month, Days read this month, Hours read this year,
//          Days read this year, Lifetime reading hours, Books read this year.
// (Zero currentStreak or longestStreak displayed anywhere!)
```
- **What's wrong:** Commit `ce0cd13` removed the streak summary line above the cards (because tile #5 showed longest streak), and commit `8a6a8ec` then replaced tile #5 with `"Lifetime reading hours"`. As a result, the tab still named `"Streak"` — and the entire BeyondStats app — displays **neither current streak nor longest streak anywhere**, even though `bs_load_year()` and `StatsBridge` still compute and export `currentStreak`, `bestStreak`, `bestStreakStart`, `longestStreak`, `longestStreakStart`, and `streakDays`.
- **Impact:** Direct UX contradiction: users tapping the `"Streak"` tab cannot view any streak number. (Needs human owner decision: either restore a compact streak readout or rename the tab e.g. `"Activity"` / `"Stats"` and drop dead streak plumbing.)
- **Root cause / vibe-code pattern:** Two consecutive AI edits (`ce0cd13`, `8a6a8ec`) each removed one of the two streak displays without noticing the other had already been removed.
- **Related findings:** `UI-14`

---

### [ID: UI-10] `CompletedTab.qml` uses 6 columns on portrait screens, eagerly instantiates all covers with `Repeater` instead of `GridView`, and InkView `LoadPNG8` caches full-res PNG duplicates
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** F, H — Performance & Layout Parity
- **Audit-5 Delta:** NEW
- **Location:** `qt/qml/CompletedTab.qml:12-13, 96-178`, `inkview/main.c:422-438, 1598-1601`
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
// inkview/main.c:423-437
if (cover_cache[i].bitmap && cover_cache[i].width == width
    && cover_cache[i].height == height && strcmp(cover_cache[i].path, path) == 0)
...
else if (dot && !strcasecmp(dot, ".png"))
    bitmap = LoadPNG8 ? LoadPNG8(path) : LoadPNGStretch(...);
```
- **What's wrong:**
  1. `CompletedTab.qml:12` sets the 6-column threshold at `Global.dp(600)`, which is *below* portrait width on standard PocketBook screens (~`632 dp`; compare `StreakTab.qml:333` which uses `Global.dp(650)` for landscape). Portrait users get 6 cramped columns (`~82 dp` wide) instead of 4 (InkView `inkview/main.c:1598-1601` computes 4 columns on `632 dp` portrait).
  2. `CompletedTab.qml:96-178` uses `Flickable + Grid + Repeater` instead of virtualized `GridView`. A library with 200+ completed books instantiates and decodes all 200+ cover images simultaneously when opening the Completed tab.
  3. In `inkview/main.c:422-438`, `LoadPNG8(path)` decodes PNGs at full native resolution regardless of `width`/`height`, yet caches them keyed by `(path, width, height)` — storing up to 3 full-resolution copies of the same PNG cover across Overview, Calendar, and Completed slots.
- **Impact:** Cramped 6-column portrait shelf in Qt6, high RAM/CPU spike on large Completed libraries in Qt6, and wasted RAM/cache eviction churn for PNG covers in InkView.
- **Root cause / vibe-code pattern:** Inconsistent breakpoint (`dp(600)` vs `dp(650)`), quick `Repeater` layout instead of `GridView`, and `LoadPNG8` swapped into a size-keyed JPEG cache.
- **Related findings:** `UI-02`, `UI-13`

---

### [ID: UI-11] InkView Settings dialog overlaps header with `"Tracking"` and clips multi-line descriptions on landscape/compact screens; Completed detail dialog overflows bottom border when clamped
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** H — Layout & Clipping
- **Audit-5 Delta:** NEW (Settings grew after adding Lock screen section in `df4c6a1`; residual compact case from `AUD-305`)
- **Location:** `inkview/main.c:1728-1809, 2053-2109, 2182-2245`
- **Evidence:**
```c
// inkview/main.c:2096-2098, 2121-2122, 2183-2189
save = imin(overflow, imax(0, header_h - dp(52)));
header_h -= save;
...
out.tracking_y = out.y + header_h; // can shrink to out.y + dp(52)
...
text(inner_x, layout.y + dp(16), inner_w - layout.close_w, dp(40), "Settings", ...); // bottom = out.y + dp(56)
text(layout.close_x, layout.close_y, layout.close_w, layout.close_h, "X", ...);     // bottom = out.y + dp(58)
```
- **What's wrong:**
  1. Adding the Lock screen section pushed InkView Settings natural height to `~dp(616)`. On landscape screens (`available ≈ dp(474)`, `max_h ≈ dp(454)`), `settings_layout()` trims all 3 description heights down to `dp(18..22)` (1 line) and shrinks `header_h` to `dp(52)`. `draw_settings_dialog()` still draws `"Settings"` (`out.y + dp(16..56)`) and `"X"` (`out.y + dp(10..58)`), overlapping `"Tracking"` (`out.y + dp(52)`) by `4–6 dp`, and draws all 3 descriptions with `ALIGN_LEFT | VALIGN_TOP` (no `SetClip`, no `DOTS`), causing clipped or bleeding text.
  2. In `draw_completed_detail()` (`inkview/main.c:1731, 1775-1808`), if `wanted_h > max_h` on compact/landscape screens with long titles/authors, `title` and `author` are clipped via `SetClip`, but `"Days spent"`, `"Time spent reading"`, and `"Sessions spent reading"` are drawn unclipped and can extend past `layout.y + layout.h`.
- **Impact:** Overlapping/truncated Settings text and dialog border overflow on compact or landscape InkView screens (Qt6 avoids this via `Flickable` in `PanelDialog.qml:93-112`).
- **Root cause / vibe-code pattern:** Adding a third Settings section without adding pagination/scrolling or synchronizing `header_h` trim with fixed title/close coordinates.
- **Related findings:** `UI-04`, `UI-05`

---

### [ID: UI-12] InkView performs full-screen `ClearScreen()` + `FullUpdate()` flashes on every micro-interaction; Qt6 `OverviewTab` and `CalendarTab` miss midnight/month rollover
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** F, H — E-Ink UX & Parity
- **Audit-5 Delta:** NEW
- **Location:** `inkview/main.c:2342-2367, 2618, 2802, 2847`, `qt/qml/OverviewTab.qml`, `qt/qml/CalendarTab.qml:23-30`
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
// qt/qml/CalendarTab.qml:23-30 (no rollover timer; never advances year/month on month change)
function refresh() {
    var now = new Date();
    thisYear = now.getFullYear();
    thisMonth = now.getMonth() + 1;
    var data = stats.month(year, month);
```
- **What's wrong:**
  1. Every InkView tap — selecting a heatmap day (`line 2802`), selecting a 7-day graph bar (`line 2847`), toggling a Settings switch (`line 2618/2622/2632`), or switching Overview books — clears the entire screen, redraws all headers/covers, and invokes `FullUpdate()` instead of `PartialUpdate()`/`SoftUpdate()`, causing repeated full black-white e-ink flashes.
  2. Unlike `StreakTab.qml:264-279` (60 s `dayRolloverTimer`) and `inkview/main.c:2529-2546` (2 s date check across all tabs), neither `OverviewTab.qml` nor `CalendarTab.qml` detects midnight rollover when idle, so `Read Today` stays stale after midnight without DB writes, and `CalendarTab.qml` never auto-advances from the previous month to the new current month even on `refresh()`.
- **Impact:** Flashy, slower interactive feedback on InkView e-ink screens, and stale `"Read Today"` / month view after midnight in Qt6.
- **Root cause / vibe-code pattern:** Single `draw()` helper reused for both full tab transitions and in-place selection toggles; `dayRolloverTimer` added only when building `StreakTab.qml`.
- **Related findings:** `UI-01`

---

### [ID: UI-13] Minor visual, label, and edge-case parity drifts between Qt6, InkView, and Lock Screen card
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** H — Visual & Copy Consistency
- **Audit-5 Delta:** NEW
- **Location:** `qt/qml/OverviewTab.qml:165-182, 230-232, 309, 480, 698-735`, `qt/qml/CompletedTab.qml:16, 83-92`, `qt/qml/CalendarTab.qml:239, 294`, `qt/qml/main.qml:422-423, 470`, `inkview/main.c:359, 697, 746, 955, 1651-1658, 1692-1699, 1936-1944, 1975-1981, 2267, 2391`, `src/lockscreen.c:1105-1119, 1468`
- **Evidence & Details:**
  1. **Missing cover fallback in `OverviewTab.qml:165-182`:** When `coverUrl` is empty or fails to load, `OverviewTab.qml` collapses the cover area completely instead of showing a bordered monogram box like InkView (`inkview/main.c:563-589`), Lock Screen (`src/lockscreen.c:1430`), and all other Qt6 views (`CalendarTab`, `CompletedTab`, `dayDialog`, `completedBookDialog`).
  2. **Completed header & pagination cues:** `CompletedTab.qml` omits the `"N completed books"` header shown in `inkview/main.c:1651-1658`. Conversely, InkView Completed (`line 1692`) and Day dialog (`line 1936`) show `"Page 1 / 2"` / `"1/2"` with no `‹`/`›` touch arrows.
  3. **`Read Today` `< 60 s` & rounding mismatch vs Lock Screen:** For `11..59 s` (which passes `27b67e2`'s `> 10 s` threshold), Overview (Qt6 & InkView) displays `"0 min"` (floor truncation), while Lock Screen (`src/lockscreen.c:1105-1109`) displays `"< 1m"` and rounds `(secs + 30) / 60` (e.g., `1m 45s` -> `"2m"` on lock screen vs `"1 min"` in Overview); Lock Screen also uses `"Read today"` vs Overview's `"Read Today"`.
  4. **Minor layout/style drifts:** `OverviewTab.qml:480` donut track `#cccccc` vs InkView `0xd8d8d8` (`line 359`); `OverviewTab.qml:719-733` bolds the peak `"WHEN YOU READ"` row while `inkview/main.c:955` keeps regular weight; `CalendarTab.qml:239` computes `grid.cw - Global.dp(30)` without `Math.max(0, ...)` and gates taps on `secs > 0` (`line 294`) vs InkView's `book_count > 0` (`line 2391`); `OverviewTab.qml:231-232` re-sums `bookSecs + priorSecs` in JS instead of using `tab.book.totalSecs`; error heading reads `"Could not load statistics"` (Qt6) vs `"Statistics could not be loaded"` (InkView); slight wording drift in Settings Autostart/Lock screen hints.
- **Impact:** Polish and cross-frontend visual/numeric consistency only.
- **Root cause / vibe-code pattern:** Parallel edits to Qt6, InkView, and Lock Screen across separate sessions without shared formatting constants or copy definitions.
- **Related findings:** `UI-10`

---

### [ID: UI-14] Dead QRC assets, dead OTA/bridge properties, unused fields/stubs, and minor UTF-8/integer edge cases
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** D, B — Maintainability & Edge-Case Hardening
- **Audit-5 Delta:** NEW (partially succeeds `AUD-307`)
- **Location:** `qt/qml/beyondstats.qrc:11-12`, `qt/src/installer.h:12-14`, `qt/src/stats_bridge.h:27`, `qt/src/stats_bridge.cpp:80, 90, 384-385, 395-398, 547, 625-628, 636-638`, `qt/src/main.cpp:42-43`, `inkview/main.c:148, 539, 1637-1645, 1858`, `inkview/hardfp_stubs.c:40`
- **Evidence:**
```xml
<!-- qt/qml/beyondstats.qrc:11-12 (never referenced via qrc:/; icons come from src/app_icons_data.h) -->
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
- **What's wrong:**
  1. `qt/qml/beyondstats.qrc:11-12` embeds `beyondstats.bmp` and `beyondstats_f.bmp` (~28 KB) into `beyondstats-qt-softfp` even though `qt/src/installer.cpp:45` delegates to `bs_icons_install()` (which uses C byte arrays in `src/app_icons_data.h`), leaving the QRC assets unused and `qt/src/installer.h:12-14` comment stale.
  2. Dead OTA leftovers in `StatsBridge`: `updateDetail` `Q_PROPERTY` (`stats_bridge.h:27`, `stats_bridge.cpp:395-398`) is never read in QML, and `BS_UPDATE_ERR_INSTALL -> "install"` (`stats_bridge.cpp:384-385`) maps a removed OTA error code unhandled in QML.
  3. Unused `QVariantMap` entries (`completed`, `readingDays`, plus the 6 streak fields noted in `UI-09`), unused `dialog_layout.content_h` (`inkview/main.c:148, 1858`), and unused `STUB(StringWidth)` (`inkview/hardfp_stubs.c:40`).
  4. `inkview/main.c:1637-1645` (`short_title()`): if 3 long non-ASCII words exceed `124` bytes, `len` truncates at a raw byte boundary without stepping back past UTF-8 continuation bytes (`0x80..0xBF`), emitting invalid UTF-8 before `…`.
  5. `inkview/main.c:539` (`invert_bitmap()`): `int size = scanline * height` uses signed `int` instead of `size_t`.
  6. `qt/src/main.cpp:42-43` (`InvertedCoverProvider`): calling `QUrl::fromPercentEncoding(id.toUtf8())` before `QUrl(url)` would treat any literal `#` or `?` in an unhashed cover path as URL fragment/query and truncate `localFile`.
- **Impact:** Minor binary bloat (~28 KB), dead code maintenance noise, and low-probability edge-case bugs on extreme filenames/titles.
- **Root cause / vibe-code pattern:** Incremental feature swaps (`app_icons.c` consolidation, OTA removal, Streak KPI swap) without cleanup passes.
- **Related findings:** `UI-09`
