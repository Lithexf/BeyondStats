# BeyondStats — Changes from Upstream

*Compared with upstream BetterStats v1.4.5; current build: `BeyondStats_f65` (`f65`, Release 4 draft `beyondstats-f66`).*

- **New name: BeyondStats** — fully renamed app, launcher IDs/icons, release packages, executables, environment variables, and user-facing documents; reading history is migrated automatically from the old data directory.

- **New Completed shelf** — replaced the Year tab with a responsive cover grid and per-book detail: days read, estimated completion time (i have installed the app while i was 40% into a book, so i made function that is able to estimate the reading speed from before i had the app - meaning it can calculate the reading time, even if it wasnt recorded), and session count.
- **Truly per-book Overview** — today’s time, average session, and pages/hour follow the selected book; missing pace shows `—`, not another book’s speed.
- **Unified reading hours** — Streak’s month/year totals use the same completed-book estimate as the Completed tab, allocated across the dates actually read.
- **Smarter sessions** — midnight-split reads count as one logical session; reading days use deduplicated local dates. Sessions of 1 minute or less are excluded from session averages, so accidental openings don’t skew the numbers.
- **Launcher, actually working** — restored the app dispatcher, soft-/hard-float launch paths, Qt crash-loop fallback, a new launcher logo installed/repaired for both Qt and InkView, and automatic cleanup of stale `U_betterstats` entries once `BetterStats.app` is deleted.
- **Safer OTA updates** — fork-owned release feed, pinned asset URLs, enforced digest/checksums, archive/path hardening, atomic activation, and rollback pointer.
- **More reliable tracking** — singleton daemon, `CLOCK_BOOTTIME` presence timing across CPU suspend with a 5-minute page-turn gap cap, midnight-safe recovery, migration backups, and fixes for phantom reading time.
- **Less fragile readers** — safer cover extraction for EPUB/FB2/CBZ, proper `.fb2.gz`, cache limits, and hardened ZIP handling.
- **UI fixes** — live data refresh, reliable dialogs and hit-testing, correct dark/inverted presentation, Overview bottom clearance / clipped scrolling above the bottom nav bar, and better Qt/InkView consistency.
- **Autostart without collateral damage** — preserves existing reader associations and recognizes KOReader/other handler setups.
- **Modern dependencies** — SQLite 3.55.0 and miniz 3.1.2.
- **Real quality gates** — host tests, ASan/UBSan, regression tripwires, fuzz smoke, ShellCheck, and reproducible CI release packaging.
