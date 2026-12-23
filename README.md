# BeyondStats

Reading statistics for stock PocketBook e-readers — no KOReader, account, cloud,
or telemetry. BeyondStats turns the reading history your firmware already keeps
into an e-ink-friendly stats app.

Fork of [nikljuel/better-stats](https://github.com/nikljuel/better-stats). See
[FORK_CHANGES.md](FORK_CHANGES.md) for what's different from upstream v1.4.5.

> Built and tested on **PocketBook Era Lite (PB710), firmware 6.x**. Soft-float
> builds include Qt and InkView fallback UIs; hard-float builds target
> PB1030/RK3566 hardware.

## Versioning

Release names follow the commit count: **f65** means the release was built from
the 65th commit (`Fork + 65`). The installed app still shows simply
**BeyondStats** — release numbers appear only in tags and package names.

## Fork highlights

This fork is based on upstream v1.4.5 and adds:

- **Completed shelf** — responsive cover grid with reading days, estimated total reading time, and session count; replaces the Year tab.
- **Consistent book hours** — Completed extrapolates time from tracked reading speed; Streak's month/year totals use the same estimate, allocated across the dates actually read.
- **Strictly per-book stats** — Overview's time, session average, and pages/hour follow the selected book.
- **Reliable sessions** — midnight splits count once, opens of 1 minute or more count as reading sessions (shorter accidental opens are excluded), and reading days are deduplicated.
- **Working launcher** — app dispatcher, soft-/hard-float launch paths, Qt crash-loop fallback, autostart handling, and an installed launcher logo.
- **Hardened tracking and update notifications** — monotonic/idle-safe tracking, database recovery and backups, safer cover extraction, and Wi-Fi check-only GitHub version notifications (updates are installed manually via USB).
- **Modern foundations** — refreshed SQLite/miniz dependencies, updated UI fixes, live refresh, and a local `make check` gate (host tests, ASan/UBSan, regression tripwires, fuzz smoke, and optional ShellCheck).

The copy-ready changelog is in [FORK_CHANGES.md](FORK_CHANGES.md).

| Overview | Streak | Calendar |
|:---:|:---:|:---:|
| ![Overview](docs/images/overview.png) | ![Streak](docs/images/streak.png) | ![Calendar](docs/images/calendar.png) |

## Features

- **Four tabs:** Overview (unfinished books + per-book stats), Streak (metrics +
  heatmap), Calendar (daily reading), and Completed (finished-book covers,
  days read, estimated time, session count).
- **Per-book accuracy:** today's time, session average, pages/hour, and estimated
  total reading time use the selected book's data. Midnight-split reads count as
  one logical session. Streak's month/year hours reuse the Completed tab's
  completed-book estimates, allocated across the dates actually read.
- **Automatic tracking:** the EPUB/FB2/CBZ handler starts a background daemon,
  then runs the stock reader. It measures foreground reader time with a
  monotonic clock, caps idle credit by page progress, and never writes to
  `explorer-3.db`.
- **Real covers and local stats:** EPUB/FB2/CBZ cover extraction, completion
  state straight from the firmware Library, bilingual DE/EN UI.
- **Update notifications (check-only):** when Wi-Fi is available, BeyondStats
  checks GitHub Releases and shows a closeable popup if a newer version is
  available to download and install via USB (toggleable in Settings; no in-app
  Wi-Fi downloads or installs).
- **Native feel:** Qt on compatible soft-float firmware, automatic InkView
  fallback, hard-float InkView build, and a launcher icon installed on all paths.

## Install

1. Download the release ZIP and extract it into the reader's top-level
   directory (or copy `BeyondStats.app`, `beyondstats/`, and `icons/` into the
   existing `applications/` folder).
2. Eject safely and open **BeyondStats** once. Autostart and the launcher icon
   are registered on first launch; restart the reader once if the old generic
   icon is still cached.
3. When Wi-Fi is available, BeyondStats checks GitHub for newer releases and
   shows a closeable popup when one is available (or check manually from
   **Settings → Check now**). Updates are installed manually via USB using the
   latest release ZIP from GitHub.

**Upgrading from BetterStats:** copy the BeyondStats bundle over USB. Existing
reading history, WAL/SHM journals, covers, and settings migrate automatically
from `system/pbreadstats/` to `system/beyondstats/`. Once you manually delete
the old `BetterStats.app`, BeyondStats automatically cleans up the stale
`U_betterstats` launcher entry and `betterstats-handler.app` file handler.

The launcher detects hard/soft-float ABI. Soft-float devices try Qt first and
fall back to InkView if Qt cannot create its view. Autostart is enabled by
default; turn it off in Settings if the file handler interferes with G-sensor
rotation. See [docs/HANDOVER.md](docs/HANDOVER.md) for lifecycle and recovery
details.

Reading data stays in `system/beyondstats/`; the only network access is a
read-only version check against
[this fork's GitHub repository](https://github.com/Lithexf/BeyondStats)
when Wi-Fi is available, and firmware configuration edits are backed up.

## Project layout

```text
BeyondStats
|
+-- README.md                  project overview
+-- FORK_CHANGES.md            short changelog vs upstream
+-- VERSION                    current fork release
+-- Makefile / CMakeLists.txt  build, test, package
|
+-- src/                       shared C core
|   +-- tracker.c, daemon.c    sessions, midnight split, background daemon
|   +-- stats_db.c, stats_model.c   SQL aggregates, view models, covers
|   +-- updater.c              check-only GitHub release version checker
|   +-- autostart.c, file_handler_config.c
|   +-- app_icons.c(.h)        shared launcher icon/view.json installer
|   +-- app_icons_data.h       generated embedded BMP bytes
|   \-- bs_validate.c(.h), db_util.h  input validation & DB helpers
|
+-- qt/                        Qt 6 / QML frontend (soft-float)
|   +-- src/                   entrypoint, bridges, installer adapter
|   \-- qml/                   views, Tr.qml, resources, BMP icons
|
+-- inkview/                   Qt-free InkView UI + hard-float link stubs
+-- packaging/                 launcher, atomic activator, INSTALL.txt
+-- test/                      host tests, fuzz smoke, launcher tests
+-- tools/                     icon generator, Dockerfile, check scripts
+-- vendor/                    SQLite 3.55.0 + miniz 3.1.2 source
+-- docs/                      BUILDING, HANDOVER, KOREADER, images
+-- audit/                     audit reports, resolution plans, notes
\-- to_install/                prebuilt bundles
    +-- live/                  <-- latest ready-to-install bundle
    \-- archive/               older fork builds & upstream v1.4.5 reference
```

Runtime data flow:

```text
stock reader <--> explorer-3.db (read-only)
                       |
                       v
                 tracker / daemon ---> beyondstats.db
                                            |
                                            v
                             stats_model --> Qt QML UI
                                         \--> InkView UI
```

## Build and test

```sh
make sdk                  # fetch pinned PocketBook SDK (once)
make package              # Qt + InkView + hard-float + installable ZIP
make check                # full local quality gate (tripwires, tests, ASan/UBSan, fuzz smoke)
make test                 # host suite only
make test-asan            # ASan/UBSan suite only
make fuzz-smoke           # validator/parser fuzz smoke
sh tools/check.sh         # regression tripwires
```

Full toolchain, cross-build, icon, and packaging notes are in
[docs/BUILDING.md](docs/BUILDING.md). Architecture and verification history lives
in [docs/HANDOVER.md](docs/HANDOVER.md); KOReader coexistence is covered in
[docs/KOREADER.md](docs/KOREADER.md).

## Credits and license

Cross-compilation and the Qt/InkView bridge build on
[fstanis/pocketbook-sdk-qt6](https://github.com/fstanis/pocketbook-sdk-qt6).
Bundles [SQLite 3.55.0](https://www.sqlite.org/) (public domain) and
[miniz 3.1.2](https://github.com/richgel999/miniz) (MIT) as source.

MIT — see [LICENSE](LICENSE). Not affiliated with PocketBook; use at your own
risk.
