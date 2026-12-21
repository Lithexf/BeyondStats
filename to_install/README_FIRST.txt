BeyondStats test bundles - WHICH ONE TO INSTALL
================================================

For testing BeyondStats, install ONLY from:

    beyondstats-v1.5.4-fork.54/

That folder contains the BeyondStats build from commit cf0003f and the
v1.5.4-fork.54 installation instructions.

DO NOT install from:

    original-upstream-v1.4.5/

That folder is the unmodified original upstream BetterStats release by
nikljuel, kept only for reference/comparison. It does not include the fork
fixes or the new Completed subpage. Its official ZIP and metadata are tracked;
extracted ELF copies remain local because of GitHub push protection.

Quick install:
  1. Open the reader's existing "applications" folder.
  2. Copy BeyondStats.app, beyondstats/ and icons/ from the current bundle folder
     into it (merge/replace the old folder if one exists).
  3. Eject safely and open BeyondStats on the reader. If the desktop still shows
     a cached generic icon, restart the reader once.

Existing reading history is migrated automatically from system/pbreadstats to
system/beyondstats on the first launch of this release.
Do not copy both bundles to the reader.
