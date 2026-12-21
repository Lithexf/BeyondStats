# Phase 1B — Connection Map (Dependencies, Data Flows & Contracts)

## 1. Runtime Process & IPC Topology

```mermaid
flowchart TD
    FW["PocketBook Firmware / Launcher"] -->|"tap app"| MissingApp["applications/BetterStats.app [MISSING]"]
    FW -->|"open EPUB/FB2/CBZ"| Hook["/mnt/ext1/system/bin/betterstats-handler.app"]
    Hook -->|"backgrounds --daemon"| MissingApp
    Hook -->|"exec stock reader (same PID)"| Reader["/ebrmain/bin/eink-reader.app"]

    MissingApp -->|"reads version"| Current["applications/betterstats/current"]
    MissingApp -->|"--daemon / --prepare"| IVBin["betterstats-inkview-{softfp|hardfp}"]
    MissingApp -->|"softfp GUI 1st try"| QtBin["betterstats-qt-softfp"]
    QtBin -.->|"writes BETTERSTATS_READY_FILE"| MissingApp
    MissingApp -.->|"fallback if no ready file"| IVBin

    Reader -->|"RW"| ExplorerDB[("explorer-3.db")]
    IVBin -->|"--daemon: inotify + RO SQLite"| ExplorerDB
    IVBin -->|"--daemon: RW SQLite"| StatsDB[("betterstats.db")]
    IVBin -->|"--prepare"| ExtCfg["system/config/extensions.cfg"]

    QtBin -->|"RO + RW via stats_model.c"| StatsDB
    QtBin -->|"RO via stats_model.c"| ExplorerDB
    QtBin -->|"writes icons + patches"| ViewJson["system/config/desktop/view.json"]
    QtBin -->|"dlsym QuickDownload*"| GitHub["api.github.com/repos/nikljuel/better-stats [UPSTREAM!]"]
    IVBin -->|"dlsym QuickDownload*"| GitHub
    QtBin & IVBin -->|"fork/exec sh"| Activator["applications/betterstats/activate-release"]
    Activator -->|"atomic rename"| Current
    QtBin & IVBin -->|"iv_ipc_request(MSG_REBOOT)"| FW
```

---

## 2. Internal Module Import / Link Graph

```mermaid
flowchart LR
    subgraph QtTarget["betterstats-qt-softfp (CMake)"]
        QMain["qt/src/main.cpp"] --> QBridge["qt/src/stats_bridge.cpp"]
        QMain --> QIV["qt/src/inkview_bridge.cpp"]
        QMain --> QInst["qt/src/installer.cpp"]
        QMain --> QRC["qt/qml/betterstats.qrc"]
        QBridge --> QIV & QInst & SModel & SUpdater & SPaths
        QInst --> SAutostart
    end

    subgraph IVTarget["betterstats-inkview-{softfp|hardfp}"]
        IVMain["inkview/main.c"] --> SModel & SDaemon & SAutostart & SUpdater & SPaths
    end

    subgraph Core["Shared C Core (src/)"]
        SModel["src/stats_model.c"] --> SDB["src/stats_db.c"] & STracker["src/tracker.c"]
        SDaemon["src/daemon.c"] --> STracker & SPaths["src/paths.c"]
        SAutostart["src/autostart.c"] --> SFHC["src/file_handler_config.c"]
        SUpdater["src/updater.c"] --> SDaemon & SSHA["src/sha256.c"]
    end

    subgraph Vendor["qt/third_party/"]
        SQL["sqlite3.c"]
        MZ["miniz.c"]
    end

    SModel & SDB & STracker & SUpdater --> SQL
    SModel & SUpdater --> MZ
```

**Structural observations:**
- **No circular module dependencies** in C/C++ `#include` graphs.
- **God modules:** `inkview/main.c` (2,133 L — UI rendering, hit-testing, key events, dialogs, DB polling, CLI entry) and `src/stats_model.c` (1,562 L — SQL queries, civil calendar math, book deduplication, EPUB/FB2/CBZ parsers, cover cache migration).
- **Layering violation:** `src/updater.c` directly invokes InkView firmware GUI/network functions via `dlopen(NULL) + dlsym(...)` (`NetConnect2` shows firmware UI dialogs from inside a core C module), and calls `stop_daemon()` from `src/daemon.c`.
- **Host test vs device link mismatch:** `CMakeLists.txt` and `Makefile:hardfp` link vendored `qt/third_party/sqlite3.c` (`3.45.1`), whereas `Makefile:test` links system `-lsqlite3`.

---

## 3. End-to-End Frontend ↔ Backend ↔ Database Link Verification

| UI Feature | Qt QML Call Site | C++ Bridge (`stats_bridge.cpp`) | InkView Call Site (`inkview/main.c`) | Core Function (`src/`) | Data Sources | Status / Gaps |
|---|---|---|---|---|---|---|
| Overview KPIs & Donut | `OverviewTab.qml:14` `stats.overall()` | `StatsBridge::overall()` (`:207`) | `load_tab()` (`:1467`) | `bs_load_overall()` → `stats_overall()` + `finished_books()` + `explorer-3.db` | `sessions`, `books`, `books_impl`, `files`, `books_settings` | **Gap:** Qt silently returns `{}` on `bs_error` (`stats_bridge.cpp:211`), never showing an error state; InkView draws `draw_error()`. |
| Overview Current Books Carousel | `OverviewTab.qml:15` `stats.readingBooks()` | `StatsBridge::readingBooks()` (`:247`) | `load_tab()` (`:1468`) | `bs_load_reading_books()` → `enrich_book()` → `stats_book_progress()` + `resolve_cover()` | `books_settings`, `books_impl`, `files`, `folders`, `sessions`, `books`, EPUB/FB2/CBZ | **Gap:** Does not subscribe to `stats.onDataChanged` in Qt. |
| Single Current Book | *(NONE)* | `StatsBridge::currentBook()` (`:225`) | *(NONE)* | `bs_load_current_book()` | Same as above | **Dangling / Dead:** Exposed to QML, never called by either UI. |
| Streak 6-Metric Grid & Heatmap | `StreakTab.qml:120` `stats.year(yearNum)` | `StatsBridge::year()` (`:272`) | `load_tab()` (`:1473`) | `bs_load_year()` → `stats_overall()` + `finished_books()` | `sessions`, `books`, `books_settings`, `books_impl` | **Connected end-to-end.** Subscribes to `stats.onDataChanged` in Qt & `poll_data_changes` in InkView. |
| Calendar Month Grid & Day Dialog | `CalendarTab.qml:20` `stats.month(y,m)` | `StatsBridge::month()` (`:324`) | `load_tab()` (`:1475`) | `bs_load_month()` → `resolve_cover()` | `sessions`, `books`, `books_impl`, `files`, `folders` | **Gap:** Does not subscribe to `stats.onDataChanged` in Qt. |
| Year Finished Books & Month Dialog | `YearTab.qml:43` `stats.yearBooks(y)` | `StatsBridge::yearBooks()` (`:304`) | `load_tab()` (`:1478`) | `bs_load_year_books()` → `finished_books()` + `resolve_cover()` | `books_settings`, `books_impl`, `files`, `books` | **Gap:** Does not subscribe to `stats.onDataChanged` in Qt. |
| Autostart Toggle | `main.qml:367,422` | `autostartStatus()` / `setAutostartEnabled()` → `installer.cpp` | `show_settings()` / `settings_pointer_up()` | `bs_autostart_get()` / `bs_autostart_set()` → `patch_handler_config()` | `extensions.cfg`, `betterstats-handler.app`, `autostart-disabled` | **Connected.** Uses exact English string matching on `status.message` in both UIs. |
| Reboot Device | `main.qml:334` `stats.rebootDevice()` | `rebootPocketBook()` (`inkview_bridge.cpp:34`) | `restart_dialog_handler()` (`:1633`) | `iv_ipc_request(MSG_REBOOT, ...)` | PocketBook IPC | **Connected.** |
| OTA Update Check / Install / Restart | `main.qml:16,184,252,483,536,555` | `StatsBridge::checkForUpdates` / `installUpdate` / `releaseNotes` | `check_for_updates()` / `install_update()` / `automatic_update()` | `bs_update_*` → `bs_sha256_*` → `stop_daemon()` → `activate-release` | GitHub API (`nikljuel/better-stats`), ZIP, `current`, `BetterStats.app` | **Broken for fork & missing `BetterStats.app`:** Hardcoded to upstream repo; restart execs `BetterStats.app`. |

---

## 4. Event / Listener / Timer / IPC Flows

| Emitter / Source | Mechanism | Listener / Consumer | Cleanup on Exit / Unmount |
|---|---|---|---|
| `explorer-3.db` dir changes | `inotify` + `select(30s)` (`src/daemon.c:94-147`) | `run_daemon()` loop → `tracker_observe()` | `close(wfd)`, `tracker_close()`, `unlink(PIDFILE)` on `SIGTERM`/`SIGINT` |
| `betterstats.db` / `explorer-3.db` changes (Qt) | `QFileSystemWatcher` + 400 ms `debounceTimer_` + 2 s `inversionTimer_` (`qt/src/stats_bridge.cpp:63-157`) | `StatsBridge::dataChanged()` → `StreakTab.qml:140` ONLY (`OverviewTab`, `CalendarTab`, `YearTab` NOT subscribed) | `~StatsBridge()` stops timers & removes paths |
| Local day/month rollover (Qt) | `dayRolloverTimer` (60 s, running when `tab.visible`) (`StreakTab.qml:146-157`) | `StreakTab.qml:refresh()` | `Component.onDestruction` stops timer |
| `betterstats.db` / `explorer-3.db` changes (InkView) | `SetWeakTimer("betterstats-data-watch", poll_data_changes, 2000)` (`inkview/main.c:1681`) | Invalidates `app.loaded_tab = -1` and calls `draw()` | `app.exiting = 1` + `if (ClearTimer) ClearTimer(...)` in `EVT_EXIT` |
| Screen inversion toggle (Qt) | `inversionTimer_` (2 s) (`stats_bridge.cpp:63`) | `StatsBridge::invertedChanged()` → QML cover `Image.source` | Stopped in `~StatsBridge()` |
| Auto-update on launch | Qt: `QTimer::singleShot(750)` (`qt/src/main.cpp:93`); InkView: `SetWeakTimer("betterstats-update", ..., 750)` (`inkview/main.c:2014`) | `automaticUpdate()` / `automatic_update()` → `bs_update_check(..., SILENT)` | InkView clears in `EVT_EXIT`; Qt parented to `&stats` |
| Daemon shutdown on update | `stop_daemon()` sends `SIGTERM` (`src/daemon.c:69`) | `on_term()` sets `running = 0` | Waits up to 5 s (50 × 100 ms) |

---

## 5. Database Schema ↔ Queries Drift Check

| Database | Table | Column | Written By | Read By | Drift / Issues |
|---|---|---|---|---|---|
| `betterstats.db` | `sessions` | `book_id, start_time, end_time, active_seconds, pages_start, pages_end, recovered` | `src/tracker.c` | `src/stats_db.c`, `src/stats_model.c` | **No secondary indexes** (only PK `(book_id, start_time)`); queries filter/group by `end_time` full-table scanning `sessions`. |
| `betterstats.db` | `sessions_archived` | Same 7 columns | `MIGRATE` in `src/tracker.c:32-34` | **NEVER READ** | Write-only archive table; grows forever if recovered rows ever existed, never exposed or pruned. |
| `betterstats.db` | `books` | `book_id, title, author, cover, cpage, npage, completed, completed_ts, last_seen` | `src/tracker.c` (`upsert_book`, `refresh_current`) | `stats_db.c`, `stats_model.c` | `author`, `cpage`, `last_seen` are written to `books` in `betterstats.db` but **never read back** from `betterstats.db` (always read from `explorer-3.db`). `books.title` has no index despite `WHERE lower(trim(title))=lower(trim(?1))` lookups in `remembered_cover_key()`. |
| `explorer-3.db` (firmware, RO) | `books_impl`, `books_settings`, `files`, `folders` | `id, title, author, bookid, profileid, opentime, position_ts, cpage, npage, completed, completed_ts, book_id, storageid, fast_hash, folder_id, filename, modification_time, name` | PocketBook firmware | `src/tracker.c`, `src/stats_model.c` | `books_settings` can have multiple rows per `bookid` (`profileid` exists — see `tracker.c:242`), yet `STATE_SQL`, `tracker_recover()`, `finished_books()`, and `bs_load_reading_books()` do NOT filter by `profileid`! |

### Unused Computed Struct / Map Fields
- `overall_stats.week_pages` (`src/stats_db.h:14`, computed via SQL query at `src/stats_db.c:68-71`) is **never read anywhere** in the entire codebase (wasted SQL query on every `stats_overall()` call!).
- `bs_overall.today_pages` & `bs_overall.week_secs` (`src/stats_model.h:34-35`) are exposed to QML (`todayPages`, `weekSecs`) and loaded in InkView, but **never displayed in either UI**.
- `bs_book.source_path` (`src/stats_model.h:26`) is populated by `resolve_cover()` in `bs_load_month()` (`src/stats_model.c:1464`) and **never read anywhere**.
