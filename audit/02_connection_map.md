# Phase 1B — Connection Map (audit 3)

Updated at `b6226f3`.

## Runtime topology

```text
PocketBook firmware
  |-- tap app --> applications/BeyondStats.app
  |                 |-- applications/beyondstats/releases/<version>/
  |                 |     beyondstats-qt-softfp (softfp first)
  |                 |     beyondstats-inkview-softfp / -hardfp
  |                 \-- system/beyondstats/{beyondstats.db,covers,app.log}
  |-- open EPUB/FB2/CBZ --> system/bin/beyondstats-handler.app
  |                            |-- --daemon (beyondstats-inkview-*)
  |                            \-- exec stock eink-reader
  |-- firmware RW <--> system/explorer-3/explorer-3.db
  |                      ^ read-only from daemon/Qt/InkView
  |-- view.json <-- U_beyondstats entry + applications/icons/beyondstats*.bmp
  \-- reboot IPC <-- updater / Settings
```

Legacy/upgrade path: old `system/pbreadstats` is moved to `system/beyondstats`
and `betterstats.db*` renamed by the launcher. Old `applications/BetterStats.app`,
old `applications/betterstats/`, old `betterstats-handler.app` and old
`U_betterstats` registration are **not** removed — old and new can both run
(AUD-112/113). This is the key connection gap.

## Modules

- C core: `tracker.c` reads `explorer-3.db`/writes `betterstats.db`;
  `stats_model.c` uses `stats_db.c`, tracker, `bs_validate.c`, miniz and
  reads explorer metadata/covers; Qt and InkView both link the core.
- `daemon.c` owns DB singleton/reader presence. `autostart.c` writes handler and
  patches extensions.cfg. `updater.c` uses firmware Wi-Fi `dlsym`, `sha256.c`,
  miniz, activation script, daemon stop/restart. `app_icons.c` writes icons and
  patches `view.json` via in-memory SQLite JSON functions.
- `qt/src/main.cpp` → installers/bridge → QML; QML resource now
  `beyondstats.qrc` with rebranded BMP names.
- `inkview/main.c` calls same C model/autostart/updater directly.

## Data contracts

- DB default path `system/beyondstats/beyondstats.db`; stats dir now renamed.
  Host tests compile with macro overrides (`/tmp/bs_*`).
- QML bridge keys unchanged (`bookId/title/author/coverUrl/...`,
  `monthHours/yearHours`, `totalHours`).
- Completed and Streak share `estimate_prior_seconds()` /
  `enrich_finished_book()`. Streak allocation: raw sessions stay on local date;
  prior estimated seconds distributed by `period recorded / total recorded`.
  In-progress books remain raw. New N+1 cost on every year reload (AUD-116).
- OTA expects fork repo `Lithexf/BeyondStats`, asset naming
  `BeyondStats-<tag>.zip`, package paths `applications/beyondstats/...` and
  `BeyondStats.app`. Old fork release packages use old names → cross-rebrand
  OTA incompatible (AUD-115).
- Env vars renamed `BEYONDSTATS_*`; legacy names are no longer read (README
  documents current only). Tests updated.
- Header/update display names: QML title `BeyondStats`, InkView caption, view
  title `BeyondStats`; handler marker `# BeyondStats autostart v3`.
