# Phase 1C — String & Contract Map

## 1. Environment Variables

| Env Var | Read At | Written / Set At | Documented? | Status / Mismatch |
|---|---|---|---|---|
| `BETTERSTATS_DB` | `src/paths.c:7` | `test/test_daemon.c:54` | No | Undocumented test override |
| `BETTERSTATS_EXPLORER_DB` | `src/paths.c:13` | `test/test_daemon.c:55` | No | Undocumented test override |
| `BETTERSTATS_INSTALL_ROOT` | `src/updater.c:53` | `test/test_updater.c:146`, `test/test_launcher.sh:57` | No | Undocumented; expected by missing `BetterStats.app` |
| `BETTERSTATS_UPDATE_DIR` | `src/updater.c:59` | *(none)* | No | Read in `updater.c`, never set in tests or launcher |
| `BETTERSTATS_BASE` | `packaging/activate-release:4` | `src/updater.c:563`, `test/test_launcher.sh:34` | No | Internal updater ↔ activator contract |
| `BETTERSTATS_READY_FILE` | `qt/src/main.cpp:87` | `test/test_launcher.sh:25` | Indirect (`BUILDING.md:139`) | Expected to be set by missing `BetterStats.app` |
| `BETTERSTATS_ABI` | *(missing `BetterStats.app`)* | `test/test_launcher.sh:74,79` | No | Tested in `test_launcher.sh`, consumer missing |
| `BETTERSTATS_LOADER_ROOT` | *(missing `BetterStats.app`)* | `test/test_launcher.sh:74` | No | Tested in `test_launcher.sh`, consumer missing |
| `QT_PLUGIN_PATH` | `qt/src/main.cpp:27` | `qt/src/main.cpp:28` (`/ebrmain/plugins`) | No | Self-defaulted |
| `QT_QPA_PLATFORM` | `qt/src/main.cpp:29` | `qt/src/main.cpp:30` (`pocketbook2`) | No | Self-defaulted |
| `PACKAGE_VERSION` | `Makefile:10,85-100` | `Makefile:10` (default from `git describe`) | No | Build variable |
| `DEVICE` | `Makefile:13,103-112` | `Makefile:13` (`/Volumes/PB710`) | `BUILDING.md:93` | Hardcoded macOS path |

---

## 2. Hardcoded URLs & External Endpoints

| URL | Locations | Issue |
|---|---|---|
| `https://api.github.com/repos/nikljuel/better-stats/releases/latest` | `src/updater.c:30` | **WRONG REPO FOR FORK!** Points to upstream author's repository, not `Lithexf/ereader--better-2-stats`. |
| `https://github.com/nikljuel/better-stats/releases/download/%s/%s` | `src/updater.c:366`, `test/test_updater.c:67,103,117,127` | **WRONG REPO FOR FORK!** Enforces exact URL match against upstream repo; fork releases would be rejected with `BS_UPDATE_ERR_ASSET`. |
| `https://github.com/fstanis/pocketbook-sdk-qt6` | `Makefile:21`, `BUILDING.md:26,150`, `README.md:167` | Unpinned `git clone --depth 1` |

---

## 3. Hardcoded On-Device Paths & Marker Files

| Concept | Path String | Locations | Consistency |
|---|---|---|---|
| Firmware library DB | `/mnt/ext1/system/explorer-3/explorer-3.db` | `src/daemon.h:5` | Consistent via macro/helper |
| App data dir | `/mnt/ext1/system/pbreadstats` | `src/daemon.h:8` | Consistent via `STATS_DIR` |
| App stats DB | `/mnt/ext1/system/pbreadstats/betterstats.db` | `src/daemon.h:10` | Consistent via `STATS_DB` |
| Daemon PID file | `/tmp/betterstats.pid` (legacy: `STATS_DIR/betterstats.pid`) | `src/daemon.h:12,15` | Consistent |
| Firmware cover cache | `/mnt/ext1/system/cover_chache/hashed` | `src/daemon.h:18` | Note: `cover_chache` is PocketBook's real firmware typo |
| App cover cache | `STATS_DIR/covers` | `src/daemon.h:24` | Consistent |
| CBZ fix marker | `STATS_DIR/cbz-cover-fix` | `src/stats_model.c:93` | Consistent |
| Autostart disabled flag | `STATS_DIR/autostart-disabled` | `src/autostart.c:30` | Consistent |
| Updates disabled flag | `STATS_DIR/updates-disabled` | `src/updater.c:167` | Consistent |
| Release notes seen | `STATS_DIR/release-notes-seen` | `src/updater.c:413` | Consistent |
| App log | `STATS_DIR/app.log` | `src/updater.c:83`, `README.md:124` | **Inconsistency:** `README.md:124` claims rotation at 256 KiB, but `updater.c:84` opens `"a"` with NO size check or rotation! |
| Handler script | `/mnt/ext1/system/bin/betterstats-handler.app` | `src/autostart.c:24-28` | Hardcoded in `autostart.c` |
| Handler marker | `# Better Stats autostart v2` (ownership check: `# Better Stats`) | `src/autostart.c:29,35,283-284,339` | Consistent |
| Extensions config | `/mnt/ext1/system/config/extensions.cfg` & `/ebrmain/config/extensions.cfg` | `src/autostart.c:15,18,39-40` | Hardcoded inside `handler_script` literal even when macros are overridden in tests |
| Desktop view JSON | `/mnt/ext1/system/config/desktop/view.json` | `qt/src/installer.cpp:24` | **No env override** (unlike `updater.c`/`paths.c`) |
| Launcher app | `/mnt/ext1/applications/BetterStats.app` | `src/autostart.c:38`, `qt/src/installer.cpp:15`, `src/updater.c:663,721` | **Missing in repo!** |
| Release base | `/mnt/ext1/applications/betterstats` | `packaging/activate-release:4`, `src/updater.c:622` | Consistent |

---

## 4. String-as-Contract Mismatches & Fragile Couplings

| Contract | Producer | Consumer(s) | Issue / Fragility |
|---|---|---|---|
| **Autostart status messages** | `src/autostart.c:288-295` (`"KOReader association detected"`, `"Another reader is registered"`) | `qt/qml/main.qml:403-404,424-427`, `inkview/main.c:1357-1359` | **Fragile English string equality as enum!** UI branches on exact English prose strings rather than an integer status flag/enum. Any typo or wording edit breaks mixed-reader UI messaging silently. |
| **Update error codes** | `src/updater.h:8-18` (`BS_UPDATE_ERR_* = -1..-7`) | `qt/qml/main.qml:386-399` (raw magic ints `-1..-5,-7`), `inkview/main.c:1553-1575` (enum switch) | **Divergence risk:** QML hardcodes raw integer literals (`-1`, `-2`, `-3`, `-4`, `-5`, `-7`; skips `-6` into fallback) instead of string error keys or exported enum constants. |
| **Update state strings** | `qt/src/stats_bridge.cpp` (`"idle"`, `"checking"`, `"downloading"`, `"restarting"`, `"available"`, `"current"`, `"error"`) | `qt/qml/main.qml:170,185,371-385,507,515-517,541` | Untyped string literals across C++ & QML; InkView doesn't use these states at all (uses modal `Dialog`/`Message`). |
| **Release notes version** | `src/updater.c:33` (`static const char *release_notes_version = "v1.3.2";`) | `bs_update_release_notes_pending()` (`src/updater.c:426`) | **Hardcoded stale version `"v1.3.2"`!** Any fork release version other than `v1.3.2*` silently suppresses release notes, and if packaged as `v1.3.2*` it displays upstream's old v1.3.2 notes. |
| **Session threshold inconsistency** | `src/stats_db.h:9` (`MIN_SESSION_SECONDS = 60`, used with `> 60`) vs `src/stats_db.c:120`, `src/stats_model.c:1322,1445` (hardcoded `>= 60`) | Streak/Calendar/Heatmap vs Avg min/session | Session average uses strictly `> 60` (`>= 61s`), while daily streak, heatmap, and calendar still use hardcoded `>= 60`. Intentional or subtle discrepancy—not centralized. |
| **InkView weak symbols vs `hardfp_stubs.c`** | `inkview/main.c:15-24` (`#pragma weak`) | `inkview/hardfp_stubs.c:5-43` | 7 symbols are in BOTH `#pragma weak` and `hardfp_stubs.c`; `Dialog3` is in `hardfp_stubs.c` but unused; `ClearTimer`, `IvGetScreenModeInversion`, `IvSetAppCapability` are `#pragma weak` only. |
| **QML i18n (`Tr.qml`) vs InkView (`tr()`)** | `qt/qml/*.qml` vs `inkview/main.c` | Both UIs | Every German & English string is duplicated manually across QML and C. Minor copy drifts exist (e.g. `main.qml:410` `"G-Sensor-Drehung im Reader ausfallen"` vs `inkview/main.c:1395` `"G-Sensor-Drehung ausfallen"`). |

---

## 5. Notable Magic Numbers & Constants

| Value | Location(s) | Meaning |
|---|---|---|
| `POLL_SECONDS = 30`, `PRESENCE_GAP_SECONDS = 120`, `SECONDS_PER_PAGE_CAP = 300`, `DEBOUNCE_SECONDS = 2` | `src/tracker.h:7-24` | Daemon sampling, sleep-gap cutoff, 5 min/page cap, inotify settle |
| `MIN_SESSION_SECONDS = 60` | `src/stats_db.h:9` | Strictly `> 60 s` session average cutoff |
| `BS_COVER_LIMIT = 20 * 1024 * 1024` (20 MiB) | `src/stats_model.c:19` | Max single cover/FB2 file size loaded into RAM |
| `MAX_CONFIG_SIZE = 1024 * 1024` (1 MiB) | `src/autostart.c:31` | Max `extensions.cfg` read size |
| `632` | `inkview/main.c:156` (`dp()`) | Reference logical screen width (PB710) |
| `2015` | `qt/qml/YearTab.qml:67,99`, `inkview/main.c:892,1521` | Hardcoded minimum year boundary on Year tab |
| `750` ms / `2000` ms / `400` ms / `60000` ms | `qt/src/main.cpp:93`, `stats_bridge.cpp:74,142`, `StreakTab.qml:148`, `inkview/main.c:2014,2018` | Auto-update delay, inversion/DB poll interval, watcher debounce, rollover timer |
| `20` s / `60` s | `src/updater.c:473,590` | HTTP download timeouts (release JSON vs ZIP) |
| `50 * 100 ms` (5 s) | `src/daemon.c:73-74` | `stop_daemon()` wait loop |
| `sleep(2)` | `src/updater.c:718` | Delay before relaunching `BetterStats.app` after update |
