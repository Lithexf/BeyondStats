# Phase 1A — Complete File Map

**Audited at:** `7c0b722` (2026-12-21, `resolution/main`)  
**Previous map:** rewritten in place because it described `d7a94f8`, the missing
launcher, `qt/third_party/` and the removed Year tab.

Counts below are current tracked/source facts. Churn is `git log --name-only`
occurrence count; files not in the top churn list have lower churn.

## Core C (`src/`)

| File | Approx. size / lines | Churn | Purpose |
|---|---:|---:|---|
| `src/autostart.h` | 0.6 KB / 29 | — | `bs_autostart_status` including `third_party_reader` enum and autostart API. |
| `src/autostart.c` | 17 KB / 545 | 2 | Installs/repairs handler script and extensions config, backups, enum status. |
| `src/bs_check.h` | 0.7 KB / 27 | — | Checked-step/formatting helpers. Not included by production sources. |
| `src/bs_log.h`, `src/bs_log.c` | 0.5/2.7 KB | — | Rotating logger API. No production caller found. |
| `src/bs_time.h`, `src/bs_time.c` | 0.4/1.4 KB | — | Wall/monotonic clock hooks and DST-safe local-day helper; only tests call it. |
| `src/bs_validate.h`, `src/bs_validate.c` | 0.5/3.3 KB | — | Length-bounded release/path/ZIP/cache/date validation used by stats ZIP code and fuzz-smoke. |
| `src/daemon.h` | 1.5 KB / 41 | — | Device path macros, `run_daemon`, `stop_daemon`, `stats_db_path`, `explorer_db_path`. |
| `src/daemon.c` | 14 KB / 514 | 3 | flock/poll/self-pipe/inotify loop, PID singleton, `/proc` reader detection, monotonic presence. |
| `src/db_util.h` | 2.5 KB / 62 | — | Shared strict date parser, month helpers, read-only `explorer-3.db` opener with 5 s timeout. |
| `src/file_handler_config.h` | 0.9 KB / 37 | — | Result struct and extensions.cfg patch/parser API. |
| `src/file_handler_config.c` | 9 KB / 282 | 2 | Parses/patches format associations, 64-handler boundary, KOReader/other reader classification. |
| `src/paths.c` | 0.4 KB / 20 | — | `BETTERSTATS_DB` / `BETTERSTATS_EXPLORER_DB` path overrides. |
| `src/sha256.h`, `src/sha256.c` | 0.6/10 KB, 31/357 | — | SHA-256, bounded SUMS parser/path validation, required-file completeness checks. |
| `src/stats_db.h` | 1.2 KB / 27 | — | `overall_stats`, `stats_overall`, `stats_book_progress`. |
| `src/stats_db.c` | 9 KB / 180 | 4 | Aggregate SQL: total hours, logical sessions, pages/min, today seconds, streak. |
| `src/stats_model.h` | 0.3 KB / 124 | 5 | View structs for overall, per-book, year/month, completed reading list. |
| `src/stats_model.c` | 73 KB / 2,124 | 8 | **God module:** SQL view models, date/civil math, completed-list enrichment and extrapolation, cover/cache extraction. |
| `src/tracker.h` | 3.4 KB / 77 | — | `pb_state`, tracker state, poll/presence/page-cap constants. |
| `src/tracker.c` | 31 KB / 880 | 4 | SQLite schema/migration/backup, journal mode, session splitting, page budget, recovery. |
| `src/updater.h` | 1.6 KB / 58 | — | OTA API/error codes, release-note API, signature hook declaration. |
| `src/updater.c` | 41 KB / 1,326 | 4 | GitHub release parse/check/download, SHA-256/checksums, staged install/rollback, previous pointer, restart. |

## Qt / QML (`qt/`)

| File | Approx. size / lines | Churn | Purpose |
|---|---:|---:|---|
| `qt/src/main.cpp` | 4 KB / 105 | 1 | Qt platform setup, ready marker, inverted-cover image provider. |
| `qt/src/inkview_bridge.h/.cpp` | 0.5/2.3 KB | — | Dynamic InkView bridge: screen, language, inversion capability, reboot. |
| `qt/src/installer.h/.cpp` | 0.8/5 KB | 1 | Atomic icon/view.json installer; maps core autostart enum to Qt status. |
| `qt/src/stats_bridge.h` | 2 KB / 79 | 5 | QML-facing bridge properties/invokables; data watcher and update state. |
| `qt/src/stats_bridge.cpp` | 21 KB / 700 | 8 | Map C models to QVariant; per-book/completed data; threaded OTA; watcher/debounce; error surface. |
| `qt/qml/main.qml` | 29 KB / 779 | 4 | Window, four tabs (Overview/Streak/Calendar/Completed), dialogs, key handling, live detail refresh. |
| `qt/qml/OverviewTab.qml` | 17 KB / 392 | 4 | Unfinished-book carousel; per-book today/avg/pages-hour tiles; all-books donut/totals. |
| `qt/qml/StreakTab.qml` | 22 KB / 598 | 2 | Six-metric grid, heatmap horizontal scroller, legend and summary. |
| `qt/qml/CalendarTab.qml` | 10 KB / 309 | 1 | Month grid, covers and day selection. |
| `qt/qml/CompletedTab.qml` | 6 KB / 162 | — | Responsive completed-cover grid, fallback cover, empty/error states, book selection. |
| `qt/qml/PanelDialog.qml` | 4 KB / 126 | 1 | Shared modal panel. |
| `qt/qml/Tr.qml`, `qt/qml/qmldir` | 1.5 KB / 41 | — | DE/EN strings and helpers; singleton registration. |
| `qt/qml/betterstats.qrc` | 0.4 KB | 1 | Resources: QML + two BMP icons. `YearTab.qml` removed, `CompletedTab.qml` added. |
| `qt/qml/betterstats*.bmp` | 13.9 KB each | — | Generated launcher icons. |

## InkView (`inkview/`)

| File | Approx. size / lines | Churn | Purpose |
|---|---:|---:|---|
| `inkview/main.c` | 93 KB / 2,637 | 6 | **God file:** entire InkView UI, four tabs including Completed grid/detail/pagination, settings/release dialogs, poller, CLI/daemon entry. |
| `inkview/hardfp_stubs.c` | 1 KB / 46 | — | Weak/optional InkView symbols for hard-float link stub. |

## Tests / build / packaging / tools / docs

| File | Churn | Purpose |
|---|---:|---|
| `test/test_tracker.c` | 6 | Tracker session, midnight, migration, idle, logical-session, DST-related tests. |
| `test/test_stats_model.c` | 5 | Covers, cache, model, finished/year, month, error tests. |
| `test/test_updater.c` | 2 | Release parser/version/download mocks, checksums, rollback, OTA switch, release notes. |
| `test/test_autostart.c` | 2 | Handler/config/parser/execution tests. |
| `test/test_daemon.c` | 2 | Singleton, self-pipe, inotify rearm, reader presence, shutdown. |
| `test/test_sha256.c`, `test/test_validate.c`, `test/test_time.c`, `test/test_consistency.c`, `test/test_launcher.sh`, `test/test_file_handler_config.c` | — | Crypto, validation, DST/clock, cross-tab consistency, launcher/crash guard, file config. |
| `test/fuzz/fuzz_smoke.c` | — | 50k deterministic mutations over validator entry points only. |
| `test/include/sys/inotify.h` | — | Pipe-backed inotify test shim. |
| `Makefile`, `CMakeLists.txt`, `VERSION` | 9/4/— | Build/test/package definitions; version `v1.5.0-fork.31`. |
| `.github/workflows/ci.yml` | 4 | Linux host/ASan/tripwire/fuzz/ShellCheck and Docker cross-build/package jobs. |
| `packaging/BetterStats.app`, `packaging/activate-release`, `packaging/INSTALL.txt` | — | Dispatcher with Qt crash-loop guard; atomic activator; user instructions. |
| `tools/Dockerfile.hardfp`, `tools/make_icon.py` | 2/— | Hardfp cross builder (includes `zlib1g-dev` for `inkview.h`); icon generator. |
| `tools/check.sh`, `tools/check_hardfp_symbols.sh` | — | Tripwires and weak-symbol parity check. |
| `README.md`, `docs/BUILDING.md`, `docs/KOREADER.md`, `docs/HANDOVER.md`, `audit/resolution/{BASELINE,LEDGER}.md` | 4/— | User/dev docs, operational handover and v2 ledger. |
| `docs/images/overview.png`, `docs/images/streak.png`, `docs/images/calendar.png` | — | Current previews; Year preview removed. |

## Vendored and generated assets

- `vendor/sqlite3.c` ≈9.8 MB, 259,550 lines; `vendor/sqlite3.h` ≈700 KB — SQLite 3.55.0.
- `vendor/miniz.c` ≈350 KB, 6,794 lines; `vendor/miniz.h` ≈77 KB — miniz 3.1.2.
- `to_install/fork-better-2-stats-v1.5.0-fork.31/` — tracked fork release artifacts, ZIP and instructions.
- `to_install/original-upstream-v1.4.5/` — tracked upstream ZIP, metadata and scripts; extracted upstream ELF copies are ignored locally.
- `audit/` — prior reports/plans and this audit. `build/` and `build-asan/` are ignored local build outputs.

## Orphans / duplication / placement observations

- Orphan production code: `bs_log.c` has no caller outside itself; `bs_check.h`
  has no production include; `bs_time.c` is only linked/tested, not called by
  app logic; `bs_valid_relative_filename` and `bs_valid_cache_key` are only
  exercised by tests/fuzz.
- `stats_model.c` and `inkview/main.c` remain god modules; duplicate session
  aggregation definitions now exist between `stats_db.c` and the new per-book
  activity SQL in `stats_model.c` and already disagree for midnight splits.
- Generated/release artifacts are tracked under `to_install/` (deliberate, but
  this is binary bloat and supply-chain review surface).
- `audit/RESOLUTION_PLAN_v2.md` is a tracked planning document truncated at
  WP-09 while referring to WP-10–17.
