BeyondStats fork build - first-test installation bundle
=======================================================

This is the FORK build, not the original upstream release.
Fork: https://github.com/Lithexf/BeyondStats
Version: v1.5.4-fork.54
Reason for version: BeyondStats rebrand release; the fork.54 suffix matches the 54th repository commit.
Build commit: cf0003f022ee59c9b6e4fc5017121a6c0c2dc1df
GitHub Actions run: https://github.com/Lithexf/BeyondStats/actions/runs/50876819954

This folder contains the three items to copy into the reader's existing
"applications" folder, plus the original installable ZIP:

  BeyondStats.app
  icons/beyondstats.bmp
  icons/beyondstats_f.bmp
  beyondstats/activate-release
  beyondstats/current
  beyondstats/releases/v1.5.4-fork.54/beyondstats-qt-softfp
  beyondstats/releases/v1.5.4-fork.54/beyondstats-inkview-softfp
  beyondstats/releases/v1.5.4-fork.54/beyondstats-inkview-hardfp
  beyondstats/releases/v1.5.4-fork.54/SHA256SUMS
  beyondstats/releases/v1.5.4-fork.54/SCRIPTS.SHA256
  beyondstats/releases/v1.5.4-fork.54/manifest

Install on the PocketBook
-------------------------

1. Connect the reader by USB and open its internal storage.
2. Open the reader's existing "applications" folder. Create it if missing.
3. Copy these three items from this folder into that existing folder:

     BeyondStats.app
     beyondstats/
     icons/

   The result on the reader must be:

     applications/BeyondStats.app
     applications/icons/beyondstats.bmp
     applications/icons/beyondstats_f.bmp
     applications/beyondstats/current
     applications/beyondstats/activate-release
     applications/beyondstats/releases/v1.5.4-fork.54/...

   Keep the folder names and release tree as supplied.
4. Safely eject the reader and open the BeyondStats app once.

Alternative: extract "BeyondStats-v1.5.4-fork.54.zip" into the reader's top-level
directory, allowing its "applications" folder to merge with the existing one.

Bundle validation
-----------------

- Package ZIP SHA-256: 9d42afb89ffb1af3ae83df693df6d96d73f8fda333a8d7c96ee30cdec3275da7
- All four entries in releases/v1.5.4-fork.54/SHA256SUMS were verified.
- SCRIPTS.SHA256 matches BeyondStats.app and activate-release.
- All three executables are 32-bit ARM EABI5 ELF files.
- Scripts use LF line endings.
- Bundled icons are 106x128 8-bit BMP files, installed before first launch and
  repaired/registered in view.json on every launch.
