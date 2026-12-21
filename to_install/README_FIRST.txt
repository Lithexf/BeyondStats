Better Stats - first-test installation bundle
===============================================

Version: v1.3.2
Build commit: bf7ea539f95a1a104cfafc5caf0f256be4d74806
GitHub Actions run: https://github.com/Lithexf/ereader--better-2-stats/actions/runs/50840984995
Status: Linux host tests (including ASan/UBSan), Qt/hardfp builds, and packaging passed.

This folder contains the two items to copy into the reader's existing
"applications" folder, plus the original installable ZIP:

  BetterStats.app
  betterstats/activate-release
  betterstats/current
  betterstats/releases/v1.3.2/betterstats-qt-softfp
  betterstats/releases/v1.3.2/betterstats-inkview-softfp
  betterstats/releases/v1.3.2/betterstats-inkview-hardfp
  betterstats/releases/v1.3.2/SHA256SUMS
  betterstats/releases/v1.3.2/SCRIPTS.SHA256
  betterstats/releases/v1.3.2/manifest

Install on the PocketBook
-------------------------

1. Connect the reader by USB and open its internal storage.
2. Open the reader's existing "applications" folder. Create it at the top level
   if it does not exist.
3. Copy these two items from this folder into that existing folder:

     BetterStats.app
     betterstats/

   The result on the reader must be:

     applications/BetterStats.app
     applications/betterstats/current
     applications/betterstats/activate-release
     applications/betterstats/releases/v1.3.2/...

   Keep the folder names and the release tree as supplied.
4. Safely eject the reader and open the BetterStats app once.

Alternative: extract "BetterStats-v1.3.2.zip" into the reader's top-level
directory, allowing its "applications" folder to merge with the existing one.

The soft-float launcher skips Qt after two failed ready checks within five
minutes and falls back to InkView; a successful Qt start resets that counter.

Bundle validation
-----------------

- Package ZIP SHA-256: 57c21a639c57a7a2e42192b62b61b49ae598b977f3cfe0bd7b6200cd712c862d
- All four entries in releases/v1.3.2/SHA256SUMS were verified.
- SCRIPTS.SHA256 matches the supplied BetterStats.app and activate-release.
- All three executables are 32-bit ARM EABI5 ELF files.
- Scripts use LF line endings.
