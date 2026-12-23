# BeyondStats — Changes from Upstream

*Compared with upstream BetterStats v1.4.5; current build: `BeyondStats-f97` (`f97`, commit `c9e88c8`).*

- **New name: BeyondStats** — fully renamed app, launcher IDs/icons, release packages, executables, environment variables, and user-facing documents; reading history is migrated automatically from the old data directory.

- **New Completed shelf** — replaced the Year tab with a responsive cover grid with short 2–3 word titles beneath each cover and a full per-book detail popup on tap: full title, full author name, calendar days spent from start to finish, estimated total reading time (i have installed the app while i was 40% into a book, so i made function that is able to estimate the reading speed from before i had the app - meaning it can calculate the reading time, even if it wasnt recorded), and session count.
- **Truly per-book Overview** — today’s time, average session, and pages/hour follow the selected book; missing pace shows `—`, not another book’s speed.
- **Unified reading hours** — Streak’s month/year totals use the same completed-book estimate as the Completed tab, allocated across the dates actually read.
- **Smarter sessions** — midnight-split reads and brief interruptions (≤ 5 minutes, e.g. checking stats or Home) merge into one logical session, while sleep/lock breaks (> 5 minutes) cleanly start a new session even if the book stays open; reading days use deduplicated local dates. Sessions of 1 minute or more count as reading sessions, while shorter accidental openings (< 1 minute) are excluded from session counts and averages.
- **Launcher, actually working** — restored the app dispatcher, soft-/hard-float launch paths, Qt crash-loop fallback, a new launcher logo installed/repaired for both Qt and InkView, and automatic cleanup of stale `U_betterstats` launcher entries and `betterstats-handler.app` once `BetterStats.app` is deleted.
- **Check-only update notifications** — checks GitHub Releases when Wi-Fi is available and shows a closeable popup with the GitHub link when a newer version is available for manual USB installation (no in-app Wi-Fi downloads, installs, or release-notes dialogs).
- **More reliable tracking** — singleton daemon with automatic upgrade handoff (no reboot needed after USB updates), `CLOCK_BOOTTIME` presence timing across CPU suspend with a 5-minute page-turn gap cap, overnight-safe session breaks, migration backups, and fixes for phantom reading time.
- **Faster startup & library queries** — lazy-loaded Qt tabs, read-only UI database opens, and single-query Streak/Completed allocation instead of per-book N+1 queries.
- **Less fragile readers** — safer cover extraction for EPUB/FB2/CBZ, proper `.fb2.gz`, cache limits, and hardened ZIP handling.
- **UI fixes** — live data refresh (including open Calendar/Completed dialogs), reliable hit-testing, UTF-8 cover fallback initials, correct dark/inverted presentation, Overview bottom clearance / clipped scrolling above the bottom nav bar, and better Qt/InkView consistency.
- **Autostart without collateral damage** — preserves existing reader associations and recognizes KOReader/other handler setups.
- **Modern dependencies** — SQLite 3.55.0 and miniz 3.1.2.
- **Real quality gates** — local `make check` target running host tests, ASan/UBSan, regression tripwires, ASan cover-parser/validator/config fuzz smoke, and optional ShellCheck.
