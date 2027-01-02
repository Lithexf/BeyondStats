# BeyondStats

Reading statistics for stock PocketBook e-readers — no KOReader, account, cloud,
or telemetry required. BeyondStats turns your reading activity into a clean,
e-ink-friendly stats app right on your device.

Fork of [nikljuel/better-stats](https://github.com/nikljuel/better-stats). See
[FORK_CHANGES.md](FORK_CHANGES.md) for everything that changed since upstream
v1.4.5.

> Tested on **PocketBook Era Lite (PB710), firmware 6.x**.

| Overview | Activity | Calendar | Completed |
|:---:|:---:|:---:|:---:|
| ![Overview](docs/images/overview.png) | ![Activity](docs/images/streak.png) | ![Calendar](docs/images/calendar.png) | ![Completed](docs/images/completed.png) |

## What it does

- **Four views:**
  - **Overview** — your currently reading books with progress (`Read` and
    `Until end`), per-book `Read Today`, `Avg. Min. / Session`, and
    `Avg. Pages / Hour` inside a vertically centered rounded card, plus a
    single-screen `ALL BOOKS` dual-card bento section: `LIBRARY PROGRESS`
    (responsive `% finished` ring + `<finished> / <total>` books counter) and
    `Lifetime reading` on the left, paired with global `Pages turned` and your
    4-bar `WHEN YOU READ` Lifetime Rhythm (`Morning`, `Afternoon`, `Evening`,
    `Night` + peak 2-hour window) on the right.
  - **Activity** — monthly, yearly, and lifetime reading hours, monthly/yearly
    reading days, books read this year, and two equal side-by-side rounded
    cards: a compact 1-month heatmap card (`‹ Month Year ›`) on the left and a
    7-day daily reading bar graph (`‹ Date Range ›`, tap any bar for exact
    daily time) on the right.
  - **Calendar** — day-by-day reading history and which books you read each day.
  - **Completed** — a cover shelf of your finished books with short titles
    under each cover; tap any cover to see the full title, full author name,
    calendar days spent from start to finish, estimated reading time, and
    session count.
- **Per-book stats & consistent totals:** Today's time, average session length,
  and pages/hour belong strictly to the book you're viewing. If you installed
  BeyondStats partway through a book, it estimates your earlier reading time
  from your reading pace — and Activity's monthly, yearly, and lifetime totals
  match the Completed shelf.
- **Accurate reading sessions:**
  - Brief accidental book opens (`<= 10 seconds`) are ignored in `Read Today`,
    and only reads of **1 minute or more** count toward session averages.
  - Browsing BeyondStats or waking from deep sleep never falsely credits
    background reader time.
  - Reading past midnight or stepping away briefly (up to 5 minutes, e.g., to
    check stats or the home screen) stays one continuous session.
  - Putting your reader down or locking it for longer than 5 minutes cleanly
    ends the session and starts a fresh one when you resume.
- **Automatic & local:** Works automatically with the stock PocketBook reader
  for EPUB, FB2, and CBZ books, displays real book covers, and reads completion
  status directly from your PocketBook library without altering it.
- **Lock screen reading card:** Automatically overlays a crisp white-filled
  e-ink progress card along the bottom of your lock screen (with transparent
  background so your last-read page stays visible above it) showing your
  current book's cover, title, author, Overview-style progress bar (`Progress:
  XX %`), time read today, total time read, and estimated time remaining,
  updated live while awake with zero extra wakeups or image buildup. Can be
  switched off anytime in **Settings** to cleanly restore PocketBook's default
  lock screen.
- **Battery-friendly:** Event-driven background tracking sleeps completely with
  zero wakeups when no book is open or while the device is locked/suspended,
  detects buffered page turns during active reading without touching flash,
  ends sessions cleanly after 5 minutes of inactivity, and pauses UI timers
  while backgrounded.
- **Offline-first & private (zero telemetry):** All reading data stays strictly
  on your reader. The main BeyondStats build does **not** track, log, or store
  any telemetry, diagnostics, or usage analytics. When Wi-Fi is on, BeyondStats
  optionally checks GitHub for a newer release and shows a closeable popup if
  one is available (can be turned off in Settings).
- **Separate test-only logger variant:** This repository also contains a
  completely isolated, test-only diagnostic logger build (`syslog/` and
  `to_install/to_syslog/`) used solely for local on-device battery and
  performance debugging. It is never part of the main BeyondStats build in
  `to_install/live/` and is not meant for normal everyday use.

## Install & update

1. Grab the latest release ZIP from [`to_install/live/`](to_install/live/) (currently **`BeyondStats-f215.zip`**, or GitHub Releases) and extract it.
2. Connect your PocketBook over USB and copy `BeyondStats.app`, `beyondstats/`,
   and `icons/` into your reader's existing `applications/` folder.
3. Eject safely and open **BeyondStats** once. Tracking and the custom app icon
   are set up automatically (if the home screen still shows a cached generic
   icon, restart the reader once; you can freely move the BeyondStats icon into
   any desktop folder afterward).

**Updating BeyondStats:** Updates are installed manually over USB by copying the
new files over the old ones — no reboot is required. BeyondStats notifies you
when a newer release is posted on GitHub, or you can check manually in
**Settings → Check now**.

**Upgrading from BetterStats:** Copy BeyondStats over USB as above. Your
existing reading history, covers, and settings transfer automatically. Once you
delete the old `BetterStats.app`, BeyondStats cleans up the leftover old
launcher entry and file handler automatically.

**Rotation tip:** Automatic tracking is enabled by default. If it interferes
with G-sensor screen rotation on your reader, turn off Autostart in Settings
and open BeyondStats once after a reboot to start tracking manually.

## Versioning

Releases use the naming scheme `BeyondStats-f<commit_count>` — for example,
**BeyondStats-f215** was built from commit 215 (`Fork + 215`). On your reader,
the app always appears simply as **BeyondStats**.

## Project layout

```text
BeyondStats
|
+-- README.md                  overview & install guide
+-- FORK_CHANGES.md            changelog vs upstream
+-- VERSION                    current release number
+-- Makefile / CMakeLists.txt  build, test, package
+-- repomix.config.json        Repomix XML code-pack configuration
|
+-- src/                       shared core (tracking, stats, covers, icons, update check)
+-- qt/                        Qt frontend & app icons
+-- inkview/                   fallback InkView frontend
+-- packaging/                 launcher & install notes
+-- test/                      automated tests & fuzz smoke
+-- tools/                     icon generator & check scripts
+-- vendor/                    bundled SQLite, miniz, stb_image & stb_truetype
+-- sdk/                       cleaned PocketBook Qt6 & SDK-B288 headers/stub libs (cross-builds fetch pinned SDK into git-ignored third_party/)
+-- docs/                      BUILDING, HANDOVER, KOREADER, repomix-output.xml, screenshots
+-- audit/                     audit reports & remediation plans
+-- syslog/                    separate, test-only diagnostic logger variant & archived test logs (not in main build)
\-- to_install/                prebuilt bundles
    +-- live/                  <-- latest ready-to-install main bundle (BeyondStats-f215, zero telemetry)
    +-- to_syslog/             separate test-only diagnostic logger bundle
    \-- archive/               older builds & original upstream v1.4.5
```

## Documentation & development

All technical details, build instructions, architecture notes, and audit
records live in `docs/` and `audit/`:

- [FORK_CHANGES.md](FORK_CHANGES.md) — changelog compared to upstream BetterStats v1.4.5
- [docs/BUILDING.md](docs/BUILDING.md) — architecture, runtime data flow, cross-builds, packaging, and local `make check`
- [docs/HANDOVER.md](docs/HANDOVER.md) — internal workings, lifecycle, and engineering history
- [docs/KOREADER.md](docs/KOREADER.md) — coexistence notes if you also use KOReader
- [docs/repomix-output.xml](docs/repomix-output.xml) — code-only XML snapshot of the source, build, and test files (excludes docs/READMEs; regenerate with `repomix`)
- [audit/](audit/) — code audit reports, remediation plans, and closure verification

## Credits and license

Cross-compilation builds on
[fstanis/pocketbook-sdk-qt6](https://github.com/fstanis/pocketbook-sdk-qt6),
and the app bundles [SQLite](https://www.sqlite.org/) (public domain),
[miniz](https://github.com/richgel999/miniz) (MIT), and
[stb_image](https://github.com/nothings/stb) v2.30 /
[stb_truetype](https://github.com/nothings/stb) v1.26 (public domain / MIT).

MIT — see [LICENSE](LICENSE). Not affiliated with PocketBook; use at your own
risk.
