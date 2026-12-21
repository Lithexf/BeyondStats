Better Stats - first-test installation bundle
===============================================

Build: 3cace1e2bda0f041a918ce86fe9ff05e1f3aa4fe
GitHub Actions run: https://github.com/Lithexf/ereader--better-2-stats/actions/runs/50820458971
Status: both host-test and build/package jobs passed.

This folder contains the two items to copy into the reader's existing
"applications" folder, plus the original installable ZIP:

  BetterStats.app
  betterstats/activate-release
  betterstats/current
  betterstats/releases/3cace1e/betterstats-qt-softfp
  betterstats/releases/3cace1e/betterstats-inkview-softfp
  betterstats/releases/3cace1e/betterstats-inkview-hardfp
  betterstats/releases/3cace1e/SHA256SUMS
  betterstats/releases/3cace1e/SCRIPTS.SHA256
  betterstats/releases/3cace1e/manifest

Install on the PocketBook
-------------------------

1. Connect the reader by USB and open its internal storage.
2. Open the reader's existing "applications" folder.
   If there is no "applications" folder at the top level, create it.
3. Copy these two items from this folder into that existing folder:

     BetterStats.app
     betterstats/

   The result on the reader must be:

     applications/BetterStats.app
     applications/betterstats/current
     applications/betterstats/activate-release
     applications/betterstats/releases/3cace1e/...

   Keep the folder names and the release tree exactly as supplied. Do not
   rename "current" or the "releases/3cace1e" folder.
4. Safely eject the reader and open the BetterStats app once.

Alternative: extract "BetterStats-3cace1e.zip" into the reader's top-level
directory, allowing its "applications" folder to merge with the existing one.
The ZIP is the canonical package and preserves the Unix executable bits when
extracted on Linux/macOS.

On soft-float readers the dispatcher starts the Qt UI first and falls back to
the InkView UI if Qt does not become ready. Hard-float readers start the
InkView hardfp binary directly.

If the app does not start:
- Check that applications/betterstats/current contains exactly: 3cace1e
- Check that applications/betterstats/releases/3cace1e exists and is populated.
- Check the reader log at system/pbreadstats/app.log.

Bundle validation
-----------------

- Package ZIP SHA-256:
  d4f438dc6274e92e74275e3f91ae81e15863f6fa07213600f041e07a9d65719d
- All four entries in betterstats/releases/3cace1e/SHA256SUMS were verified
  successfully.
- SCRIPTS.SHA256 matches the supplied BetterStats.app and activate-release.
- All three executables are 32-bit ARM EABI5 ELF files:
  * betterstats-qt-softfp is ARMv7 soft-float ABI.
  * betterstats-inkview-softfp is ARMv7 soft-float ABI.
  * betterstats-inkview-hardfp is ARMv7 hard-float (VFP argument registers).
- BetterStats.app and activate-release use LF line endings.

This is a development build from commit 3cace1e, not a tagged release.
