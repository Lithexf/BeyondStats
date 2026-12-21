# Phase 1C — String & Contract Map

**Audited at:** `7c0b722` (replaces stale `d7a94f8` content in place).

## Environment variables and marker strings

| Name | Read / set | Status |
|---|---|---|
| `BETTERSTATS_DB`, `BETTERSTATS_EXPLORER_DB` | `src/paths.c:7,13` | DB path overrides, undocumented but used by tests. |
| `BETTERSTATS_INSTALL_ROOT` | `updater.c:81`, `installer.cpp:24`, launcher/activator | Overrides `/mnt/ext1`; used in launcher/updater tests. |
| `BETTERSTATS_UPDATE_DIR` | `updater.c:87` | Overrides update staging dir; test/ops knob. |
| `BETTERSTATS_OTA` | `updater.c:255` | Runtime kill switch; exact `"off"` disables auto/check/install. |
| `BETTERSTATS_POLL_SECONDS` | `daemon.c:49` | Clamped 1..POLL_SECONDS, test override. |
| `BETTERSTATS_READY_FILE` | `qt/src/main.cpp:104`; launcher creates/passes it | Qt readiness handshake. |
| `BETTERSTATS_GITHUB_REPO` | compile-time override in `updater.c:34` | Default is fork `Lithexf/ereader--better-2-stats`. |
| `BETTERSTATS_RELEASE_NOTES_VERSION` | `Makefile:99`, `CMakeLists.txt:47,77` | Hardcoded `"v1.3.2"` build definition; app version is now `v1.5.0-fork.31` (AUD-110). |
| `BETTERSTATS_BASE` | `packaging/activate-release`, `updater.c` | Internal activator base path contract. |
| `BETTERSTATS_ABI`, `BETTERSTATS_LOADER_ROOT`, `BETTERSTATS_NOW`, `BETTERSTATS_QT_TEST`, `BETTERSTATS_TEST_CALLS`, `BETTERSTATS_FALLBACK_READER` | `packaging/BetterStats.app`, tests | Test/launcher overrides; undocumented in user docs. |
| `QT_PLUGIN_PATH`, `QT_QPA_PLATFORM` | `qt/src/main.cpp:27-30` | Self-defaulted to firmware plugin/platform. |
| `PACKAGE_VERSION` | `Makefile:11` from VERSION | `v1.5.0-fork.31`; release ZIP/release dir use it. |
| `DEVICE` | `Makefile:17` | Dev deploy mount, default `/Volumes/PB710`. |

## Paths / constants

| Concept | String / macro | Locations |
|---|---|---|
| Firmware DB | `/mnt/ext1/system/explorer-3/explorer-3.db` | `src/daemon.h:5` |
| App dir / DB | `/mnt/ext1/system/pbreadstats`, `/betterstats.db` | `src/daemon.h:8-10` |
| PID / legacy PID | `/tmp/betterstats.pid`, `STATS_DIR/betterstats.pid` | `src/daemon.h:12-15` |
| Cover firmware/cache | `cover_chache/hashed`, `STATS_DIR/covers` | `src/daemon.h:18,24` |
| App log & rotation | `STATS_DIR/app.log`, `.old`, 256 KiB | launcher `packaging/BetterStats.app`, `bs_log.c`; `updater.c` own `update_log` path |
| Autostart disable / OTA disable / notes seen | `autostart-disabled`, `updates-disabled`, `release-notes-seen` | `src/autostart.c`, `src/updater.c` |
| Handler | `/mnt/ext1/system/bin/betterstats-handler.app` | `src/autostart.c` |
| Crash-loop marker | `STATS_DIR/qt-not-ready` containing `failures epoch` | `packaging/BetterStats.app` (new) |
| Update root | install root + `/system/pbreadstats/updates` or env override | `src/updater.c` |
| Release layout | `applications/betterstats/releases/<version>/` | launcher/updater/activator |
| `release_notes_version` | `"v1.3.2"` | `src/updater.c:53` via build def; stale vs `VERSION` |

## External URLs

| URL / template | Usage | Notes |
|---|---|---|
| `https://api.github.com/repos/<BETTERSTATS_GITHUB_REPO>/releases/latest` | updater check | Compile-time default fork repo |
| `https://github.com/<BETTERSTATS_GITHUB_REPO>/releases/download/<tag>/<asset>` | updater install | Asset URL is checked against expected template |
| `https://github.com/fstanis/pocketbook-sdk-qt6` | SDK bootstrap | pinned commit in `Makefile`, docs link |
| `https://github.com/nikljuel/better-stats` | `to_install/original-upstream-v1.4.5/ORIGINAL_INFO.txt` | reference only, not OTA |

## String/interface contracts and mismatches

- **Qt autostart enum:** `thirdPartyReader` values `BS_READER_NONE/KOREADER/OTHER`
  (0/1/2) cross C → `AutostartStatus` → `QVariantMap` → QML. Both QML and
  InkView now branch on integer values; status `.message` remains display prose.
- **Update errors/states:** C enum `BS_UPDATE_ERR_*`; QML maps via string keys
  `updateErrorKey` (`network`, `download`, `response`, `asset`, `corrupt`,
  `unsupported`, `settings`, `restart`). InkView switches on enum.
- **Completed bridge keys:** `bookId`, `title`, `author`, `coverUrl`, `percent`,
  `completed`, `bookSecs`, `priorSecs`, `totalSecs`, `leftSecs`, `todaySecs`,
  `readingDays`, `sessionCount`, `avgSessionMin`, `pagesPerMin`.
- **i18n:** English/German duplicated in Qt `Tr.t()` and InkView `tr()`;
  Recently added labels `Beendet/Completed`, `Dieses Buch heute/This book today`,
  `Sitzungen/Sessions` exist in both UI code paths.
- **QML resource contract:** `betterstats.qrc` lists CompletedTab and no
  YearTab; `main.qml` tab index 3 is Completed; no residual `yearBooks` bridge.
- **Session/day thresholds:** `MIN_SESSION_SECONDS=60` is strict `>60` for
  `stats_overall` average; per-book average also uses `>60` raw rows; streak /
  calendar use `>=60` aggregate. Deliberate documented split (D3) but the new
  per-book raw calculation does not share the logical-session merge CTE.
- **Magic numbers:** page cap `SECONDS_PER_PAGE_CAP=300`, poll 30 s, presence
  gap 120 s, crash-loop 2 failures / 300 s, cover cap 8 MiB, ZIP ratio 200×,
  log/rotation 256 KiB, update JSON/zip bounds in `updater.c`, `MAX_UPDATE_*`.
