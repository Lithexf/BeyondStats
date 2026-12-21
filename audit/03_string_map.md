# Phase 1C — String & Contract Map (audit 3)

Updated at `b6226f3`.

## Environment variables (all rebranded)

`BEYONDSTATS_DB`, `BEYONDSTATS_EXPLORER_DB` (`src/paths.c`), `BEYONDSTATS_INSTALL_ROOT`
(updater/installer/launcher), `BEYONDSTATS_UPDATE_DIR`, `BEYONDSTATS_OTA` (off kill
switch), `BEYONDSTATS_POLL_SECONDS`, `BEYONDSTATS_READY_FILE`, `BEYONDSTATS_GITHUB_REPO`
(default `Lithexf/BeyondStats`), `BEYONDSTATS_RELEASE_NOTES_VERSION` (build-defined
stale `v1.3.2`), test/launcher knobs `BEYONDSTATS_ABI/LOADER_ROOT/NOW/QT_TEST/
TEST_CALLS/FALLBACK_READER/APP/USER_EXTENSIONS/SYSTEM_EXTENSIONS/APP_DIRS`.
Old `BETTERSTATS_*` names are no longer accepted. Existing tools/scripts using
old env names will silently fall back; document as breaking change.

## Paths / markers

- Stats: `system/beyondstats/` (`STATS_DIR` in `src/daemon.h:8`), DB
  `beyondstats.db`, covers/cache, log `app.log`, outbox `update/`, flags
  `updates-disabled`, `release-notes-seen`, `autostart-disabled`, `cbz-cover-fix`.
- PID: `/tmp/beyondstats.pid`; legacy pid `STATS_DIR/beyondstats.pid`.
- Launcher paths: `applications/beyondstats/{current,activate-release,releases}`,
  `applications/BeyondStats.app`, icons `applications/icons/beyondstats{,_f}.bmp`,
  desktop id `U_beyondstats`. Old names (`applications/BetterStats.app`,
  `applications/betterstats`, `U_betterstats`, `applications/icons/betterstats*.bmp`)
  remain untouched on upgraded devices → duplicate/legacy risk AUD-112/113.
- Handler: `system/bin/beyondstats-handler.app`, marker `# BeyondStats autostart v3`;
  extensions backup `extensions.cfg.beyondstats-backup`; old
  `betterstats-handler.app`/old marker not cleaned.
- Firmware DB unchanged `/mnt/ext1/system/explorer-3/explorer-3.db` read-only.
- Legacy stats migration: `pbreadstats` → `beyondstats`; `betterstats.db` → `beyondstats.db`
  with `-wal`/`-shm`; legacy strings only in launcher migration/tests (plus docs credits).

## URLs / release names

- API `https://api.github.com/repos/Lithexf/BeyondStats/releases/latest`,
  download `https://github.com/Lithexf/BeyondStats/releases/download/...`
  (`src/updater.c:35-41`); required asset `BeyondStats-<tag>.zip`, entries
  `applications/beyondstats/...`, `BeyondStats.app`, `beyondstats-*`.
- README credit retains `https://github.com/nikljuel/better-stats`.
- GitHub releases still titled `fork-better-2-stats-v1.5.3-fork.51` /
  `...v1.5.2-fork.44`; new tag/release not yet created.
- Build names: package `BeyondStats-v1.5.4-fork.54.zip`, artifact
  `BeyondStats-package`; version suffix must equal commit count (54 at audit).
- Old env/asset/package names are no longer referenced by runtime (except
  legacy migration literals).

## Display / docs

QML window title and InkView caption `BeyondStats`; German/English dialogs,
updater logs, errors, handler messages, README headline/features, FORK_CHANGES
and docs use BeyondStats. `FORK_CHANGES.md` was rewritten to add the rebrand
bullet; docs archive notes kept historical release label. `audit/*` (history)
still uses BetterStats names intentionally; upstream reference keeps original.
