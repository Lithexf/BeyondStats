# Phase 1A — Current File Map

Updated in place at `b6226f3` (replaces audit-2 map). Churn remains led by
HANDOVER, Makefile, stats_model.c, stats_bridge.cpp and inkview/main.c.

## Core (`src/`)
- `daemon.{c,h}` — singleton daemon, inotify/poll/reader presence; paths now
  `system/beyondstats/beyondstats.db`; legacy pid `/tmp/beyondstats.pid`.
- `tracker.{c,h}` — schema/migrations/backups, TRUNCATE default/WAL opt-in,
  session splitting at midnight, page cap, recovery.
- `stats_db.{c,h}` — overall aggregates, `logical_session_stats()` shared
  midnight-session merge, `stats_book_activity()` per-book logical sessions.
- `stats_model.{c,h}` — god module (~2,300 lines): view models, per-book
  `estimate_prior_seconds()` shared Completed/Streak helper, completed-book
  enrichment and Streak proportional hour allocation, cover/ZIP extraction.
- `updater.{c,h}` — fork `Lithexf/BeyondStats` release API, mandatory digest,
  checksum validation, ZIP stage/activation/previous pointer; no-op signature
  hook; fixed `sleep(2)` restart and no old-release pruning.
- `autostart.{c,h}` — BeyondStats handler/config patcher; new marker/name only,
  no legacy BetterStats cleanup (AUD-112).
- `file_handler_config.{c,h}` — extensions.cfg parser/patcher preserving other entries.
- `app_icons.{c,h}` + generated `app_icons_data.h` — embedded BMPs and JSON
  `U_beyondstats` installer; additive only (no U_betterstats cleanup).
- `bs_validate.{c,h}`, `bs_log.{c,h}`, `bs_time.{c,h}`, `bs_check.h` — shared
  validators used partly; logging/time/check foundations still no production callers.
- `sha256.{c,h}`, `paths.c`, `db_util.h` — hashing/SUMS, env path overrides,
  strict date/explorer helpers.

## Qt / QML (`qt/`, `qt/qml/`)
- `qt/src/main.cpp` — platform/ready marker/icon inversion provider, calls
  `ensureRegistered()` via shared C icon installer.
- `qt/src/{stats_bridge,inkview_bridge,installer}.{h,cpp}` — QML map bridge/live
  watcher/OTA state, InkView adapter, thin icon installer.
- QML: `main.qml`, `OverviewTab.qml`, `StreakTab.qml`, `CalendarTab.qml`,
  `CompletedTab.qml`, `PanelDialog.qml`, `Tr.qml`; `beyondstats.qrc` and BMPs
  `beyondstats.bmp`/`beyondstats_f.bmp` (renamed resources).

## InkView (`inkview/`)
- `main.c` (~2,700 lines) — all tabs/Completed grid/detail/OTA/settings UI,
  poll reload (~2 s), launcher caption now "BeyondStats", CLI daemon/prepare.
- `hardfp_stubs.c` — hard-float weak-symbol stubs.

## Build / packaging / tests / tools / docs
- `Makefile`, `CMakeLists.txt`, `VERSION` (`v1.5.4-fork.54`) — targets now
  `beyondstats-qt-softfp`, `beyondstats-inkview-{softfp,hardfp}`, package root
  `build-package/BeyondStats`, ZIP `BeyondStats-v1.5.4-fork.54.zip`, output
  dirs `applications/beyondstats`, icons `applications/icons/beyondstats*.bmp`.
- `packaging/BeyondStats.app` — renamed dispatcher (Qt/InkView, crash guard,
  stats migration). Migration is non-atomic and ignores failures (AUD-114).
- `packaging/activate-release`, `packaging/INSTALL.txt` — updated brand.
- `.github/workflows/ci.yml` — artifact `BeyondStats-package`, paths
  `packaging/BeyondStats.app`; Linux test/build/package.
- `test/*` — tracker, daemon, autostart, file config, validation, time,
  consistency (logical sessions + hour allocation), stats_model, sha256,
  updater, icons, launcher, fuzz smoke. Launcher test now checks old data dir
  migration.
- `tools/` — `make_icon.py` generates `beyondstats*.bmp` + C header; check.sh
  runtime-only upstream URL tripwire; hardfp symbols/Dockerfile.
- `docs/` — README moved under docs? current main `README.md` root; guides
  `BUILDING.md`, `KOREADER.md`, `HANDOVER.md`, `README.md` index, `images/`,
  `archive/RELEASE_NOTES_fork_update2.md`.
- `audit/` — reports/plans/notes; `audit/resolution/{BASELINE,LEDGER}.md`;
  audit-3 deliverables added.
- `to_install/beyondstats-v1.5.4-fork.54/` — current verified bundle and docs;
  `to_install/original-upstream-v1.4.5/` — upstream BetterStats reference
  (original branding); `to_install/archive/` — historical RARs.
- `vendor/` — SQLite 3.55.0, miniz 3.1.2 source.
