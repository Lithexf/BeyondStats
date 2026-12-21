Older build: [Release 2 - fork.51](https://github.com/Lithexf/BeyondStats/releases/tag/fork_update2)  
Current build: [Release 3 - BeyondStats f59](https://github.com/Lithexf/BeyondStats/releases/tag/beyondstats-f59)

**Changes since the latest release (besides the BeyondStats rebrand):**

- **Hardened upgrade migration** — existing BeyondStats folders now recover legacy BetterStats DB, WAL and SHM files without overwriting newer data; copy fallback is verified before removing legacy files.
- **Firmware metadata fallback** — completed books missing a `books` row use page metadata from the firmware database, so their estimated reading time is still available.
- **Removed stale release notes** — the old `v1.3.2` release-notes definition no longer causes outdated notes to appear.
- **Clearer manual upgrade path** — the README documents that the renamed app needs a USB install, old BetterStats is left untouched by choice, and the old app should be removed manually after confirming BeyondStats works.
- **BeyondStats branding** — new app/package/executable names with plain **BeyondStats** display title (no version number in the reader UI).

**Install:** Unzip this release archive. Put the `beyondstats` folder, the `icons` folder and the `BeyondStats.app` file into the PocketBook’s `/applications` folder over USB. Existing reading history migrates automatically; remove the old BetterStats app manually after confirming BeyondStats works.

**Changes:** 76 files changed, with +1240 additions, -972 deletions.

**Total 8 commits** for this release.  
**Full Changelog**: https://github.com/Lithexf/BeyondStats/compare/fork_update2...beyondstats-f59
