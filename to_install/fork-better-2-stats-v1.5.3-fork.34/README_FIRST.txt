Better Stats fork build - first-test installation bundle
=======================================================

This is the FORK build, not the original upstream release.
Fork: https://github.com/Lithexf/ereader--better-2-stats
Version: v1.5.3-fork.34
Reason for version: next fork patch release; fork.31 originally marked 31 commits ahead of upstream BetterStats v1.4.5.
Build commit: 9ffa0d68b616c62a43b26e8cbd983c55fac00ea2
GitHub Actions run: https://github.com/Lithexf/ereader--better-2-stats/actions/runs/50865983473

This folder contains the three items to copy into the reader's existing
"applications" folder, plus the original installable ZIP:

  BetterStats.app
  icons/betterstats.bmp
  icons/betterstats_f.bmp
  betterstats/activate-release
  betterstats/current
  betterstats/releases/v1.5.3-fork.34/betterstats-qt-softfp
  betterstats/releases/v1.5.3-fork.34/betterstats-inkview-softfp
  betterstats/releases/v1.5.3-fork.34/betterstats-inkview-hardfp
  betterstats/releases/v1.5.3-fork.34/SHA256SUMS
  betterstats/releases/v1.5.3-fork.34/SCRIPTS.SHA256
  betterstats/releases/v1.5.3-fork.34/manifest

Install on the PocketBook
-------------------------

1. Connect the reader by USB and open its internal storage.
2. Open the reader's existing "applications" folder. Create it if missing.
3. Copy these three items from this folder into that existing folder:

     BetterStats.app
     betterstats/
     icons/

   The result on the reader must be:

     applications/BetterStats.app
     applications/icons/betterstats.bmp
     applications/icons/betterstats_f.bmp
     applications/betterstats/current
     applications/betterstats/activate-release
     applications/betterstats/releases/v1.5.3-fork.34/...

   Keep the folder names and release tree as supplied.
4. Safely eject the reader and open the BetterStats app once.

Alternative: extract "BetterStats-v1.5.3-fork.34.zip" into the reader's top-level
directory, allowing its "applications" folder to merge with the existing one.

Bundle validation
-----------------

- Package ZIP SHA-256: 9fbfcf34b6652c127149fd4cc0800c7ee155e27b6b49d78dbe7ce1c93227bc24
- All four entries in releases/v1.5.3-fork.34/SHA256SUMS were verified.
- SCRIPTS.SHA256 matches BetterStats.app and activate-release.
- All three executables are 32-bit ARM EABI5 ELF files.
- Scripts use LF line endings.
- Bundled icons are 106x128 8-bit BMP files, installed before first launch and
  repaired/registered in view.json on every launch.
