Better Stats test bundles - WHICH ONE TO INSTALL
=================================================

For testing the Lithexf fork, install ONLY from:

    fork-better-2-stats-v1.5.2-fork.33/

That folder contains the fork build from commit 7e60215 and the v1.5.2-fork.33
installation instructions.

DO NOT install from:

    original-upstream-v1.4.5/

That folder is the unmodified original upstream BetterStats release by
nikljuel, kept only for reference/comparison. It does not include the fork
fixes or the new Completed subpage. Its official ZIP and metadata are tracked;
extracted ELF copies remain local because of GitHub push protection.

Quick install of the fork build:
  1. Open the reader's existing "applications" folder.
  2. Copy "fork-better-2-stats-v1.5.2-fork.33/BetterStats.app" into it.
  3. Copy "fork-better-2-stats-v1.5.2-fork.33/betterstats/" into it (merge/replace the old
     betterstats folder if present).
  4. Copy "fork-better-2-stats-v1.5.2-fork.33/icons/" into the existing applications folder
     (as applications/icons; it contains betterstats.bmp and betterstats_f.bmp).
  5. Eject safely and open BetterStats on the reader. If the desktop still shows a
     cached generic icon, restart the reader once.

Do not copy both bundles to the reader.
