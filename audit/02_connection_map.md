# Phase 1B — Connection Map

**Audited at:** `7c0b722` (replaces the stale `d7a94f8` map in place).

## Runtime process topology

```mermaid
flowchart TD
    FW["PocketBook firmware"] -->|tap app| App["applications/BetterStats.app"]
    FW -->|open EPUB/FB2/CBZ| Hook["system/bin/betterstats-handler.app"]
    Hook -->|--daemon| App
    Hook -->|exec stock reader| Reader["/ebrmain/bin/eink-reader.app"]
    App -->|current version| Current["applications/betterstats/current"]
    App -->|--daemon/--prepare| IV["betterstats-inkview-{softfp,hardfp}"]
    App -->|softfp first| QT["betterstats-qt-softfp"]
    QT -->|ready marker| App
    App -->|fallback| IV
    Reader <-->|firmware RW| Explorer[("explorer-3.db")]
    IV -->|daemon RO + WAL/journal| Explorer
    IV -->|daemon RW| Stats[("betterstats.db")]
    QT -->|watch stats + explorer, RO/RW| Explorer
    QT -->|watch stats, RO/RW| Stats
    QT -->|atomic installer| View["view.json + icons"]
    QT & IV -->|HTTPS checks/download| GitHub["fork GitHub Releases API"]
    QT & IV -->|fork+exec sh| Activator["applications/betterstats/activate-release"]
    Activator -->|atomic rename| Current
    QT & IV -->|reboot IPC / stop daemon| FW
```

`BetterStats.app` detects hardfp by loader presence, starts the background
daemon, runs `--prepare`, tries Qt on softfp, and uses a crash-loop counter
(`$stats_dir/qt-not-ready`: two unready launches in 300 s skip Qt). Upstream
references remain only in reference ZIP/docs, not in runtime OTA URLs.

## Internal module graph

```mermaid
flowchart LR
    subgraph Qt["betterstats-qt-softfp"]
      QMain[qt/src/main.cpp] --> QBridge[stats_bridge.cpp]
      QMain --> QIV[inkview_bridge.cpp]
      QMain --> QInst[installer.cpp]
      QMain --> QRC[qrc resources: 7 QML files]
      QBridge --> QIV & QInst & Model[stats_model.c] & Upd[updater.c]
      QInst --> Auto[autostart.c]
    end
    subgraph Ink["betterstats-inkview-{softfp,hardfp}"]
      IMain[inkview/main.c] --> Model & Daemon[daemon.c] & Auto & Upd
    end
    Model --> SDB[stats_db.c] & Trk[tracker.c] & Val[bs_validate.c] & MZ[miniz.c]
    SDB & Trk & Upd --> SQL[sqlite3.c]
    Trk & Util[db_util.h] --> SQL
    Daemon --> Trk & Paths[paths.c] & Util
    Auto --> FHC[file_handler_config.c]
    Upd --> Daemon & SHA[sha256.c] & Val & MZ
```

No circular include chain was found. `updater.c` still reaches device networking
through runtime `dlsym` and calls `stop_daemon` directly (layering leak). The v2
foundations `bs_log.c`, `bs_time.c`, and `bs_check.h` are linked/built but not
integrated into production call paths.

## Data / query links

| Feature | Qt entry | InkView entry | Core/DB | Status |
|---|---|---|---|---|
| Overview | `OverviewTab.refresh()` → `overall()`, `readingBooks()` | `load_tab(TAB_OVERVIEW)` | `bs_load_overall` + `bs_load_reading_books`; `stats_model.c:1609` enriches per-book activity | Wired; see AUD-102 scoping leakage |
| Completed grid/detail | `CompletedTab.refresh()` → `completedBooks()`; `main.qml` modal | `TAB_COMPLETED` → `bs_load_completed_books`, detail overlay | `finished_books()` + `enrich_book()` + activity SQL | Wired; see AUD-101/103/109 |
| Streak | `StreakTab.refresh()` → `year(y)` | `TAB_STREAK` → `bs_load_year` | `bs_year`, heatmap arrays | Wired, untouched |
| Calendar | `CalendarTab.refresh()` → `month(y,m)` | `TAB_CALENDAR` → `bs_load_month` | month/day arrays + covers | Wired, covers resolved per returned book |
| Year | **removed** | **removed** | `bs_load_year_books()` remains model API used only by tests/legacy | Dead UI; retained shared API |
| Autostart | settings dialog → `autostartStatus/setAutostartEnabled` | settings overlay | `bs_autostart_*` + config parser | Enum propagated through Qt map and both UIs |
| OTA | `StatsBridge::checkForUpdates` worker thread → updater | automatic/settings check | `bs_update_check/install/restart` | Wired; retention/handshake partial |
| Live refresh Qt | `QFileSystemWatcher` on stats/explorer DB+WAL + 2 s inversion timer | — | `StatsBridge::checkDataModified` emits `dataChanged` | Overview/Streak/Calendar/Completed + open detail wired |
| Live refresh InkView | — | `poll_data_changes` weak timer 2 s | fingerprints DB mtime/size (and WAL) | Reloads/redraws Completed and day dialogs while open |

## Session definitions / consistency

- `stats_overall` (used by Overview/Streak) counts logical sessions using a
  `LAG(end_time)` window and merges adjacent midnight-split rows, excluding
  recovered rows and sessions `<=60 s` for average.
- New per-book `enrich_book_activity` counts **raw positive session rows**
  (`active_seconds>0`, `recovered=0`) for `session_count` and computes
  `AVG(active_seconds) WHERE active_seconds>60` without merging midnight rows.
  This is a second, divergent definition (AUD-101).
- Completed extrapolation reuses `stats_book_progress` + `prior_seconds`
  (`book_seconds + prior_seconds`), but metadata (`cpage/npage`) is read only
  from the stats `books` table; firmware-only completed entries can have
  `npage=0` before daemon recovery (AUD-103).

## External / build connections

- `BETTERSTATS_GITHUB_REPO` default `Lithexf/ereader--better-2-stats` drives
  API/release download URLs (`updater.c:35-41`). Asset size/name/digest and
  release-version checks precede download/extraction.
- Runtime internet is only GitHub release endpoints via firmware download APIs;
  no analytics/auth/cloud.
- Build: GitHub Actions uses pinned Qt builder digest (`Makefile:6`) and pinned
  SDK commit; hardfp Dockerfile pins Debian digest and re-adds `zlib1g-dev`
  because `inkview.h` includes `zlib.h`. Host tests compile vendored SQLite
  3.55.0/miniz 3.1.2; cross CMake/Makefile compile same vendored files.
- Artifact chain: CI `make package` → `to_install/fork-better-2-stats-v1.5.0-fork.31/`
  plus original upstream reference ZIP/metadata. `make deploy` copies the fork
  tree to `DEVICE` mount.
