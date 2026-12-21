Better Stats - first-test installation bundle
===============================================

Version: v1.3.2
Build commit: 459f6d0a3db8ac0ce977bacef5eb37bf1078e9a1
GitHub Actions run: https://github.com/Lithexf/ereader--better-2-stats/actions/runs/50827959587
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

   Keep the folder names and the release tree as supplied. Do not rename
   "current" or the "releases/v1.3.2" folder.
4. Safely eject the reader and open the BetterStats app once.

Alternative: extract "BetterStats-v1.3.2.zip" into the reader's top-level
directory, allowing its "applications" folder to merge with the existing one.
The ZIP preserves Unix executable bits when extracted on Linux/macOS.

The soft-float launcher now skips Qt after two failed ready checks within five
minutes and falls back to InkView; a successful Qt start resets that counter.

If the app does not start:
- Check that applications/betterstats/current contains exactly: v1.3.2
- Check that applications/betterstats/releases/v1.3.2 exists and is populated.
- Check the reader log at system/pbreadstats/app.log.

Bundle validation
-----------------

- Package ZIP SHA-256:
  98cea50a75a61773f9ce98e7d50b60903d3d8183282a61a9ac4187594f02e013
- All four entries in betterstats/releases/v1.3.2/SHA256SUMS were verified.
- SCRIPTS.SHA256 matches the supplied BetterStats.app and activate-release.
- All three executables are 32-bit ARM EABI5 ELF files:
  * betterstats-qt-softfp is ARMv7 soft-float ABI.
  * betterstats-inkview-softfp is ARMv7 soft-float ABI.
  * betterstats-inkview-hardfp is ARMv7 hard-float (VFP argument registers).
- BetterStats.app and activate-release use LF line endings.
