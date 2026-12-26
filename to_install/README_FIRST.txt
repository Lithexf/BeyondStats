BeyondStats test bundles - WHICH ONE TO INSTALL
================================================

For testing BeyondStats, install ONLY from:

    live/

That folder contains the latest BeyondStats build (BeyondStats-f110, commit 20564c9).

For on-device battery/performance diagnostics (same app + JSONL telemetry logs
written to applications/beyondstats/logs/syslog.jsonl), use:

    to_syslog/

Older releases and the unmodified original upstream BetterStats v1.4.5 reference
are kept under:

    archive/

Quick install:
  1. Open the reader's existing "applications" folder.
  2. Copy BeyondStats.app, beyondstats/ and icons/ from the current bundle folder
     into it (merge/replace the old folder if one exists).
  3. Eject safely and open BeyondStats on the reader. If the desktop still shows
     a cached generic icon, restart the reader once.

Existing reading history is migrated automatically from system/pbreadstats to
system/beyondstats on the first launch of this release.
Do not copy both bundles to the reader.
