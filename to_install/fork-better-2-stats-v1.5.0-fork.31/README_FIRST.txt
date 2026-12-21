Better Stats fork build - first-test installation bundle
=======================================================

This is the FORK build, not the original upstream release.
Fork: https://github.com/Lithexf/ereader--better-2-stats
Version: v1.5.0-fork.31
Reason for version: 31 commits ahead of upstream BetterStats v1.4.5.
Build commit: 66a1b296e8ce28fcd981002e9059b3fa53cd4619
GitHub Actions run: https://github.com/Lithexf/ereader--better-2-stats/actions/runs/50843100807

This folder contains the two items to copy into the reader's existing
"applications" folder, plus the original installable ZIP:

  BetterStats.app
  betterstats/activate-release
  betterstats/current
  betterstats/releases/v1.5.0-fork.31/betterstats-qt-softfp
  betterstats/releases/v1.5.0-fork.31/betterstats-inkview-softfp
  betterstats/releases/v1.5.0-fork.31/betterstats-inkview-hardfp
  betterstats/releases/v1.5.0-fork.31/SHA256SUMS
  betterstats/releases/v1.5.0-fork.31/SCRIPTS.SHA256
  betterstats/releases/v1.5.0-fork.31/manifest

Install on the PocketBook
-------------------------

1. Connect the reader by USB and open its internal storage.
2. Open the reader's existing "applications" folder. Create it if missing.
3. Copy these two items from this folder into that existing folder:

     BetterStats.app
     betterstats/

   The result on the reader must be:

     applications/BetterStats.app
     applications/betterstats/current
     applications/betterstats/activate-release
     applications/betterstats/releases/v1.5.0-fork.31/...

   Keep the folder names and release tree as supplied.
4. Safely eject the reader and open the BetterStats app once.

Alternative: extract "BetterStats-v1.5.0-fork.31.zip" into the reader's top-level
directory, allowing its "applications" folder to merge with the existing one.

Bundle validation
-----------------

- Package ZIP SHA-256: 6f8cca51114f78b84236018c1484eec3a5c636535e4a4a9aee99d2b183955217
- All four entries in releases/v1.5.0-fork.31/SHA256SUMS were verified.
- SCRIPTS.SHA256 matches BetterStats.app and activate-release.
- All three executables are 32-bit ARM EABI5 ELF files.
- Scripts use LF line endings.
