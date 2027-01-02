# Audit 6 Working Notes — Build, Dependencies, Packaging, Docs & String Contracts

**Scope:** `Makefile`, `CMakeLists.txt`, `syslog/CMakeLists.txt`, `packaging/`, `tools/`, `docs/`, `README.md`, `FORK_CHANGES.md`, `LICENSE`, `repomix.config.json`, `vendor/`, `sdk/`, `to_install/`, `.gitignore`, `.gitattributes`, `.dockerignore`, and cross-file string contracts (`audit/03_string_map.md`).  
**Audited State:** `5dfa1063115d9057223455af315267af8eb9a6c1` (`main`, commit 201) + uncommitted working-tree changes (`src/daemon.c`, `src/stats_model.c`, `syslog/daemon.c`, `syslog/device_logs/README.md`, `test/test_daemon.c`, `test/test_stats_model.c`, untracked `syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl`).  
**Date:** 2027-01-02  
**Mode:** Strictly read-only on codebase.

---

## Audit 5 Delta Tracking (Build / Deps / Packaging / Docs Scope)

| Prior Audit 5 ID | Audit 5 Status | Audit 5 Closure (`d534efe`) | Current Audit 6 Status (`5dfa106` + WT) |
|---|---|---|---|
| `AUD-303` (MEDIUM — stale `to_install/live/` & hyphen vs underscore ZIP name) | Open | Resolved (`02dc854`..`d534efe`): standardized hyphen `BeyondStats-fXY` everywhere | **Naming RESOLVED** (`Makefile` and `to_install/live/` both use `BeyondStats-f198.zip`). **Freshness REGRESSED/REOPENED** as `AUD-BDP-03` because working tree has uncommitted Run 9 fixes not yet built into `to_install/{live,to_syslog}/` |
| `AUD-307` (LOW — dead `packaging/activate-release`, empty release-notes UI, dead helpers) | Open | Resolved (`5e759e9`, `635f26c`): deleted `activate-release` and release-notes plumbing | **RESOLVED** (minor leftover `.gitattributes:5,8` rules tracked in `AUD-BDP-08`) |
| `AUD-106` (LOW — unfuzzed cover extractors, missing `shellcheck` & `qmllint`) | Open | Claimed resolved (`635f26c`): added cover & lockscreen fuzzing to `fuzz_smoke.c` | **PARTIALLY RESOLVED:** Cover & lockscreen fuzzing is confirmed in `test/fuzz/fuzz_smoke.c` & `Makefile:143-163`; missing `shellcheck` and `qmllint` remain **STILL OPEN** (`AUD-BDP-10`) |
| `AUD-111` (INFO — ~24 MiB tracked prebuilt bundles under `to_install/`) | Open | Accepted | **ESCALATED (INFO → MEDIUM) as `AUD-BDP-05`:** Grew 8× in 9 days from ~24 MiB to **191.91 MiB** (91.9% of the 208.80 MiB tracked repo) plus 26-churn `docs/repomix-output.xml` |

---

## Findings Summary (This Module)

| Severity | Count | Finding IDs |
|---|---:|---|
| **CRITICAL** | 0 | — |
| **HIGH** | 0 | — |
| **MEDIUM** | 5 | `AUD-BDP-01`, `AUD-BDP-02`, `AUD-BDP-03`, `AUD-BDP-04`, `AUD-BDP-05` |
| **LOW** | 5 | `AUD-BDP-06`, `AUD-BDP-07`, `AUD-BDP-08`, `AUD-BDP-09`, `AUD-BDP-10` |
| **INFO** | 0 | — |
| **Total** | **10** | Categories A, C, D, E, G, H |

---

## Detailed Findings

### [ID: AUD-BDP-01] Vendored `sdk/` (45 files, 1.80 MiB) is completely unwired from all build files, commits 2 broken symlinks & example/CI cruft, and redistributes PocketBook binaries without an SDK license notice
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** G, D — Build / Dependencies & Maintainability
 - **Location:** `sdk/` (commit `fff3d35`), `Makefile:12,38-49,167`, `CMakeLists.txt:13`, `syslog/CMakeLists.txt:14`, `sdk/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/lib32`, `sdk/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/lib32`, `sdk/LICENSE`
 - **Evidence:**
```makefile
# Makefile:12, 167
INKVIEW_INCLUDE := third_party/pocketbook-sdk-qt6/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local/include
...
cmake -B build-qt -DCMAKE_TOOLCHAIN_FILE=/src/third_party/pocketbook-sdk-qt6/cmake/pocketbook.toolchain.cmake
```
```cmake
# CMakeLists.txt:13 & syslog/CMakeLists.txt:14
add_subdirectory(third_party/pocketbook-sdk-qt6)
add_subdirectory("${ROOT}/third_party/pocketbook-sdk-qt6" "${CMAKE_CURRENT_BINARY_DIR}/pb_sdk")
```
```text
# Direct inspection of git ls-files sdk/ (45 entries, 1.80 MiB):
SYMLINK exists=False  sdk/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/lib32 -> lib
SYMLINK exists=False  sdk/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/lib32 -> lib
FILE    1374428       sdk/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local/lib/libinkview.so
FILE     141190       sdk/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local/lib/libhwconfig.static.a
FILE     107332       sdk/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local/lib/libhwconfig.so
+ 17 files in sdk/example/, sdk/.github/workflows/builder-image.yml, sdk/tools/Dockerfile, sdk/sdk/SDK-B288/{hglog,.gdbinit}
```
 - **What's wrong:** Commit `fff3d35` copied `third_party/pocketbook-sdk-qt6` into tracked `sdk/`, **but** (1) zero build files (`Makefile`, `CMakeLists.txt`, `syslog/CMakeLists.txt`) were updated to point at `sdk/`, so `make qt` / `make hardfp` still require running `make sdk` into `third_party/` and `sdk/` is completely orphaned; (2) the copy brought in 2 dangling symlinks (`lib32 -> lib`, `usr/lib32 -> lib`) that throw `ENOENT` in recursive file walkers/archivers, plus 17 unrelated kitchen-sink example files, an upstream GitHub Actions workflow, a Dockerfile, and Mercurial history logs (`hglog`); and (3) `sdk/` commits PocketBook's compiled `SDK-B288` libraries (`libinkview.so`, `libhwconfig.{so,static.a}`) and headers under `sdk/LICENSE` (MIT, Copyright Filip Stanis for the CMake wrapper only) with no PocketBook SDK license attribution/redistribution check.
 - **Impact:** Developers get conflicting instructions (`README.md` vs `docs/BUILDING.md`), builds ignore the vendored `sdk/` entirely, broken symlinks trip tooling/Windows checkouts, and committing third-party proprietary `.so`/`.a` binaries creates an unreviewed redistribution risk.
 - **Root cause / vibe-code pattern:** Quick vendor copy from `third_party/pocketbook-sdk-qt6` into `sdk/` (removing only `.git` and markdown) without updating build files, pruning `example/`/`.github/`/symlinks, or checking SDK binary redistribution terms.
 - **Related findings:** `AUD-BDP-04`

---

### [ID: AUD-BDP-02] `syslog/` diagnostic variant is completely absent from `Makefile`, `make check`, `tools/check.sh`, and `tools/check_hardfp_symbols.sh` despite shipping 3 duplicated binaries
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** G, D — Build / Operations & Duplication Risk
 - **Location:** `Makefile:65-163`, `tools/check.sh:22-55`, `tools/check_hardfp_symbols.sh:8`, `syslog/CMakeLists.txt:1-92`, `syslog/test_telemetry.c:1-86`, `syslog/daemon.c`, `syslog/inkview_main.c`, `syslog/stats_bridge.cpp`
 - **Evidence:**
```sh
# tools/check.sh:23,29,31,37,48 (zero coverage of syslog/)
grep -R -I -q -n 'nikljuel/better-stats' src test qt inkview packaging Makefile CMakeLists.txt
sh -c '! grep -q "clock_gettime(CLOCK_BOOTTIME" src/daemon.c'
grep -q -n 'SetClip(0, 0, app.width, app.content_height)' inkview/main.c
grep -R -I -q -n -E 'bs_update_install|bs_update_restart|NetDisconnect|bs_update_release_notes' src qt inkview
```
```sh
# tools/check_hardfp_symbols.sh:8
symbols=$(sed -n 's/^#pragma[[:space:]][[:space:]]*weak[[:space:]][[:space:]]*\([A-Za-z_][A-Za-z0-9_]*\).*/\1/p' inkview/*.c | sort -u)
```
```text
# Duplicated files & diff sizes vs clean counterparts:
src/daemon.c (1,190 L)          vs syslog/daemon.c (1,498 L):      +366 / -58 lines
qt/src/stats_bridge.cpp (719 L) vs syslog/stats_bridge.cpp (771 L): +58 / -6 lines
inkview/main.c (3,072 L)        vs syslog/inkview_main.c (3,111 L): +44 / -5 lines
```
 - **What's wrong:** The `syslog/` build is a real shipped diagnostic artifact (`to_install/to_syslog/BeyondStats-f199-syslog.zip`, built 21 times since Audit 5), yet:
   1. `Makefile` has **zero** targets for compiling/testing `syslog/test_telemetry.c`, cross-compiling `syslog` softfp/hardfp, or packaging `BeyondStats-fNNN-syslog.zip`. `syslog/CMakeLists.txt` builds only softfp (`beyondstats-qt-softfp`, `beyondstats-inkview-softfp`) — the `beyondstats-inkview-hardfp` binary shipped in `to_install/to_syslog/` has no checked-in build recipe at all.
   2. `make check` never compiles or runs `syslog/test_telemetry.c` (nor syntax-checks `syslog/daemon.c`, `syslog/inkview_main.c`, or `syslog/stats_bridge.cpp`), and `tools/check.sh` / `tools/check_hardfp_symbols.sh` skip `syslog/` entirely.
   3. Because `syslog/` maintains full file copies of 5,380 lines across `daemon.c`, `inkview_main.c`, and `stats_bridge.cpp`, any fix applied to `src/` or `inkview/` can silently diverge in `syslog/` (invalidating on-device diagnostic runs) without any automated check catching it.
 - **Impact:** Non-reproducible syslog hardfp builds, untested `syslog/telemetry.c` regressions, and high risk of silent behavior drift between the diagnostic build tested on PB619 and the production `live` build.
 - **Root cause / vibe-code pattern:** Copy-pasting whole files into `syslog/` to isolate telemetry, followed by ad-hoc shell/bwrap release builds instead of adding `make test-syslog` / `make package-syslog` targets and extending `tools/check.sh`.
 - **Related findings:** `AUD-BDP-03`, `AUD-BDP-04`

---

### [ID: AUD-BDP-03] Uncommitted Run 9 fixes in working tree are not yet committed or packaged in `to_install/live/`, `to_install/to_syslog/`, or `docs/repomix-output.xml`
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** G, H — Release Packaging & Working-Tree Sync
 - **Location:** `src/daemon.c`, `src/stats_model.c`, `syslog/daemon.c`, `syslog/device_logs/README.md`, `syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl`, `to_install/live/BUILD_INFO.txt:1-6`, `to_install/to_syslog/BUILD_INFO.txt:1-7`, `docs/repomix-output.xml`
 - **Evidence:**
```text
# git status -sb
## main...origin/main
 M src/daemon.c
 M src/stats_model.c
 M syslog/daemon.c
 M syslog/device_logs/README.md
 M test/test_daemon.c
 M test/test_stats_model.c
?? syslog/device_logs/run-09_2027-01-02_pb619_f199_syslog.jsonl
```
```text
# to_install/live/BUILD_INFO.txt:1-2
Release: BeyondStats-f198
Build commit: dc5cdb9
# docs/repomix-output.xml check:
contains awake_clock_seconds? False
contains tracked_pages < 3? False
```
 - **What's wrong:** The working tree contains critical Run 9 fixes (the `CLOCK_MONOTONIC` awake-CPU rate filter addressing a verified 16% battery drain / 109.5-min phantom reading bug when a book sits open awake, plus the `< 3` tracked-page ETA fallback preventing 200+ hour `"Until end"` estimates) and the untracked Run 9 log file. Meanwhile `to_install/live/` (`f198`), `to_install/to_syslog/` (`f199-syslog`), `VERSION` (`f198`), and `docs/repomix-output.xml` all predate these changes.
 - **Impact:** Shipping `to_install/live/BeyondStats-f198.zip` right now ships the Run 9 awake-idle battery/phantom-time bug and single-page ETA blowup; running `repomix` consumers see stale code.
 - **Root cause / vibe-code pattern:** Audit 6 was initiated right after applying the Run 9 fixes and before committing, bumping `VERSION`, and cutting the next release bundles.
 - **Related findings:** `AUD-BDP-05`

---

### [ID: AUD-BDP-04] Stale and contradictory documentation & screenshots across `syslog/README.md`, `docs/BUILDING.md`, `README.md`, `FORK_CHANGES.md`, and `docs/images/`
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** A, G — Documentation Integrity
 - **Location:** `syslog/README.md:5`, `docs/BUILDING.md:38,142,168`, `README.md:13-15,126-127,153-154`, `FORK_CHANGES.md:19`, `docs/images/overview.png`, `docs/images/streak.png`
 - **Evidence:**
```markdown
# syslog/README.md:5 (83 versions stale)
The compiled, ready-to-install PocketBook bundle lives in [`../to_install/to_syslog/`](../to_install/to_syslog/) (`BeyondStats-f116-syslog.zip`, SHA-256 `03bc3db5944f49368fad024c5b8d51cbeeebcba2e155855c99f4ebd0c9d2bd5b`).

# docs/BUILDING.md:168 (German removed in f157 / 9827281)
- `qt/qml/` is the UI. Text goes through the `Tr` singleton for DE/EN; all

# README.md:126,153-154 & FORK_CHANGES.md:19 (omits stb_image 2.30 & stb_truetype 1.26)
+-- vendor/                    bundled SQLite & miniz
... and the app bundles [SQLite](https://www.sqlite.org/) (public domain) and [miniz](https://github.com/richgel999/miniz) (MIT).
```
```text
# git log -n 1 --date=short --format="%h %ad %s" -- docs/images/
a60ad66 2026-12-29 docs: replace outdated BetterStats screenshots with updated BeyondStats 4-tab UI captures
```
 - **What's wrong:** Five concrete doc-vs-code mismatches:
   1. `syslog/README.md:5` points to `BeyondStats-f116-syslog.zip` (and its SHA-256), while `to_install/to_syslog/` contains `BeyondStats-f199-syslog.zip` (`c96668c...`).
   2. `docs/BUILDING.md:168` claims `qt/qml/Tr.qml` provides DE/EN translation, though all German strings and language switching were deleted in `f157` (`9827281`).
   3. `docs/BUILDING.md:38,142` states SDK files live only in gitignored `third_party/`, directly contradicting `README.md:127` (`sdk/ vendored PocketBook Qt6 & SDK-B288 headers/stub libs`).
   4. `README.md:126,153-154` and `FORK_CHANGES.md:19` fail to document or credit `vendor/stb_image.h` (v2.30), `vendor/stb_truetype.h` (v1.26), and `vendor/stb_impl.c` (added in `f134` for lock-screen rendering).
   5. `docs/images/overview.png` and `docs/images/streak.png` embedded in `README.md:15` were captured at `f146` (2026-12-29), predating the `f161`–`f194` Overview asymmetric bento (`LIBRARY PROGRESS`, `Pages turned`, `WHEN YOU READ`) and Streak dual-card (1-month heatmap + 7-day bar graph + `Lifetime reading hours`) redesigns described immediately below them.
 - **Impact:** Misleads users (wrong screenshots, wrong syslog filename/SHA-256) and contributors (wrong SDK path, false i18n claim, incomplete third-party attribution).
 - **Root cause / vibe-code pattern:** Rapid UI/feature churn across 121 commits in 9 days where `README.md` / `HANDOVER.md` were updated per release while `docs/BUILDING.md`, `syslog/README.md`, `docs/images/`, and `vendor/` credits were skipped.
 - **Related findings:** `AUD-BDP-01`, `AUD-BDP-02`

---

### [ID: AUD-BDP-05] Tracked binary artifacts under `to_install/` grew 8× to 191.91 MiB (91.9% of repo) alongside 26-churn `docs/repomix-output.xml`
 - **Severity:** MEDIUM
 - **Confidence:** CONFIRMED
 - **Category:** G — DevEx & Repository Sustainability
 - **Location:** `to_install/archive/` (29 entries), `to_install/live/`, `to_install/to_syslog/`, `docs/repomix-output.xml`
 - **Evidence:**
```text
# Direct size measurement across all 540 tracked files (208.80 MiB total):
to_install     :  191.91 MiB  (91.9% — 26 BeyondStats-f* archives + 2 .rar + upstream + live + to_syslog)
vendor         :   10.88 MiB
sdk            :    1.80 MiB
syslog         :    1.55 MiB
docs           :    1.23 MiB  (incl. docs/repomix-output.xml: 0.82 MiB, churned 26 times since Dec 23)
src+qt+inkview :    0.77 MiB
```
 - **What's wrong:** At Audit 5 (`f75`), `to_install/` was ~24 MiB (`AUD-111`, INFO). Nine days later (`f198`), archiving every release as **both** an unpacked directory of 3 ARM ELFs (~5.1 MiB) **and** a duplicate `.zip` (~2.1 MiB) pushed `to_install/` to **191.91 MiB** across 29 archive entries (plus legacy `BeyondStats-f33.rar` and `BeyondStats-f51.rar`). In addition, regenerating and committing `docs/repomix-output.xml` (0.82 MiB) 26 times in 9 days adds ~21 MiB of redundant XML diffs to git history for a derived snapshot.
 - **Impact:** At ~7 MiB per release (2–3 releases/day), the repo is on pace to exceed GitHub's soft 1 GiB repository limit within weeks, making clones/fetches slow and bloated.
 - **Root cause / vibe-code pattern:** Treating git `to_install/archive/` as a release artifact store instead of GitHub Releases, and committing auto-generated `docs/repomix-output.xml` on every release commit.
 - **Related findings:** (Escalates Audit 5 `AUD-111` INFO → MEDIUM); `AUD-BDP-03`

---

### [ID: AUD-BDP-06] Cross-file `BEYONDSTATS_INSTALL_ROOT` contract mismatch: `src/lockscreen.c` and `STATS_DIR` hardcode `/mnt/ext1` at compile time
 - **Severity:** LOW
 - **Confidence:** CONFIRMED
 - **Category:** D, E — String Contract & Configuration Consistency
 - **Location:** `src/lockscreen.c:31,34,37,40`, `src/daemon.h:5,8,21`, `src/autostart.c:34,139`, `src/updater.c:41,246`, `packaging/BeyondStats.app:4,8`
 - **Evidence:**
```c
// src/lockscreen.c:31-40 (compile-time only — ignores BEYONDSTATS_INSTALL_ROOT)
#define GLOBAL_CFG_PATH "/mnt/ext1/system/config/global.cfg"
#define SYSTEM_RESOURCES_DIR "/mnt/ext1/system/resources"
#define LOCKSCREEN_CFG_PATH STATS_DIR "/lockscreen.cfg"
#define LOCKSCREEN_LOCK_PATH STATS_DIR "/lockscreen.lock"

// src/updater.c:41 vs 246 (mixed runtime vs compile-time root!)
const char *root = getenv("BEYONDSTATS_INSTALL_ROOT");
...
return snprintf(out, 1024, "%s/updates-disabled", STATS_DIR) < 1024;
```
 - **What's wrong:** `packaging/BeyondStats.app:4,8`, `src/updater.c:41`, `src/autostart.c:139`, `qt/src/installer.cpp:19`, `inkview/main.c`, and `syslog/telemetry.c:26` dynamically resolve `BEYONDSTATS_INSTALL_ROOT` at runtime. In contrast, `STATS_DIR` (`src/daemon.h:8`), `COVER_DIR` (`src/daemon.h:21`), `GLOBAL_CFG_PATH` & `SYSTEM_RESOURCES_DIR` (`src/lockscreen.c:31,34`), `AUTOSTART_DISABLED` (`src/autostart.c:34`), and `updates-disabled` (`src/updater.c:246`) ignore `BEYONDSTATS_INSTALL_ROOT` and hardcode `/mnt/ext1/...` at compile time.
 - **Impact:** No breakage on standard PocketBook firmware (always `/mnt/ext1`), but any integration test or non-standard environment setting `BEYONDSTATS_INSTALL_ROOT=/tmp/...` silently reads/writes `lockscreen.cfg`, `updates-disabled`, and `autostart-disabled` under `/mnt/ext1` unless every macro is separately overridden via `-D...`.
 - **Root cause / vibe-code pattern:** Incremental addition of `lockscreen.c` and flag files using compile-time `#define STATS_DIR` macros instead of a shared runtime `bs_install_root()` helper.
 - **Related findings:** None

---

### [ID: AUD-BDP-07] `Makefile` `hardfp` target compiles vendored amalgamations (`sqlite3.c`, `miniz.c`, `stb_impl.c`) with project `$(CFLAGS)` (no `-w`) and without caching
 - **Severity:** LOW
 - **Confidence:** CONFIRMED
 - **Category:** G — Build Hygiene
 - **Location:** `Makefile:13-16,179-184`, `CMakeLists.txt:79-80`
 - **Evidence:**
```makefile
# Makefile:13-16, 179-184
INKVIEW_SOURCES := inkview/main.c src/tracker.c ... \
  vendor/sqlite3.c vendor/miniz.c vendor/stb_impl.c
...
arm-linux-gnueabihf-gcc $(CFLAGS) -DPLATFORM_FC \
  ... -I$(INKVIEW_INCLUDE) -Isrc -Ivendor $(INKVIEW_SOURCES) ...
```
```cmake
# CMakeLists.txt:79-80 (properly isolates vendor warnings)
set_source_files_properties(vendor/sqlite3.c vendor/miniz.c vendor/stb_impl.c
  PROPERTIES COMPILE_OPTIONS "-w")
```
 - **What's wrong:** Both `CMakeLists.txt:79-80` and host `Makefile:51-63` isolate third-party amalgamations (`vendor/sqlite3.c`, `vendor/miniz.c`, `vendor/stb_impl.c`) from `-Wall -Wextra`/`-Werror` and compile them into cached `.o` files. `Makefile` `hardfp` compiles all `$(INKVIEW_SOURCES)` in one command with `$(CFLAGS)` (`-O2 -Wall -Wextra`), breaking strict `CFLAGS="... -Werror"` hardfp builds on third-party warnings and recompiling 9.34 MiB `sqlite3.c` every run.
 - **Impact:** Cannot run `make hardfp CFLAGS="-O2 -Wall -Wextra -Werror -std=gnu11"` cleanly; slower iterative hardfp cross-builds.
 - **Root cause / vibe-code pattern:** Inline shell one-liner in `Makefile:176-184` expanded over time by appending `vendor/stb_impl.c` to `INKVIEW_SOURCES`.
 - **Related findings:** None

---

### [ID: AUD-BDP-08] Stale rules in `.gitattributes` and `.gitignore`, plus unverified `Makefile` `deploy` target
 - **Severity:** LOW
 - **Confidence:** CONFIRMED
 - **Category:** G — Build / VCS Hygiene
 - **Location:** `.gitattributes:5,8`, `.gitignore:3,7`, `Makefile:21,220-231`
 - **Evidence:**
```text
# .gitattributes:5,8 (packaging/activate-release was deleted in 5e759e9)
packaging/activate-release text eol=lf
to_install/**/activate-release text eol=lf

# .gitignore:3,7 (archive was renamed to BeyondStats-f59; 25+ BeyondStats-f*/BeyondStats.app had to be force-added)
*.app
!to_install/archive/beyondstats-v1.5.6-fork.59/BeyondStats.app
```
 - **What's wrong:**
   1. `.gitattributes:5,8` still list deleted `activate-release` paths.
   2. `.gitignore:7` still un-ignores old `beyondstats-v1.5.6-fork.59/BeyondStats.app` (renamed to `BeyondStats-f59`) while line 3 ignores `*.app`, forcing every new `to_install/archive/BeyondStats-f*/BeyondStats.app` to be `git add -f`'d (a single `!to_install/**/BeyondStats.app` would match cleanly).
   3. `Makefile:220-231` (`deploy`) copies files to `$(DEVICE)` (macOS default `/Volumes/PB710`) without verifying `SHA256SUMS`/`SCRIPTS.SHA256` after copying and without checking that `$(DEVICE)/applications` exists before `mkdir -p` (which can silently create `/Volumes/PB710/...` locally if unmounted).
 - **Impact:** Minor VCS friction and risk of silent local-directory writes if `make deploy` is run without the reader mounted.
 - **Root cause / vibe-code pattern:** Cleanup of `activate-release` and archive renames did not update `.gitattributes`/`.gitignore`; `deploy` was written as a quick macOS convenience target.
 - **Related findings:** `AUD-BDP-05`

---

### [ID: AUD-BDP-09] Non-standard AI attribution & third-party `(c)` block appended to `LICENSE`, plus `stb_truetype.h` untrusted-font security caveat on user-writable `/mnt/ext1/system/fonts/`
 - **Severity:** LOW
 - **Confidence:** CONFIRMED
 - **Category:** G, C — Licensing & Supply-Chain Security
 - **Location:** `LICENSE:24-33`, `vendor/stb_truetype.h:4-11`, `src/lockscreen.c:57,603-605,623-638`
 - **Evidence:**
```text
# LICENSE:24-33
---
Partial Ai Development Attribution Note:
...
(c) Google DeepMind: Gemini, Antigravity
(c) DeepSeek Co. Ltd.
(c) Anthropic Co. Claude Opus & Sonnet
```
```c
// vendor/stb_truetype.h:6-9
//    NO SECURITY GUARANTEE -- DO NOT USE THIS ON UNTRUSTED FONT FILES
// This library does no range checking of the offsets found in the file,
// meaning an attacker can use it to read arbitrary memory.

// src/lockscreen.c:624-625 (falls back to user-writable USB storage)
"/ebrmain/fonts/Roboto-Bold.ttf",
"/mnt/ext1/system/fonts/Roboto-Bold.ttf",
```
 - **What's wrong:**
   1. Appending freeform attribution text and third-party `(c)` copyright claims inside the root `LICENSE` file departs from canonical SPDX `MIT` text, which can cause GitHub / `licensee` to classify the license as `"Other"` instead of `MIT` and improperly asserts copyright on behalf of AI vendors. Attribution belongs in `README.md` or a separate `NOTICE` file.
   2. `vendor/stb_truetype.h` explicitly disclaims memory-safety on untrusted font files (and `stbtt_InitFont` takes no buffer length). While `src/lockscreen.c:624,632` prefers read-only firmware `/ebrmain/fonts/Roboto-*.ttf`, if absent it loads user-writable `/mnt/ext1/system/fonts/Roboto-*.ttf` (capped at 4 MiB, `src/lockscreen.c:57`) without validating table bounds.
 - **Impact:** Automated license detection failure / legal ambiguity in `LICENSE`; low-probability OOB read/crash in daemon/UI if a malformed `Roboto-*.ttf` is placed in `/mnt/ext1/system/fonts/` on a device lacking `/ebrmain/fonts/Roboto-*.ttf`.
 - **Root cause / vibe-code pattern:** Adding AI credits directly to `LICENSE` instead of `README.md`; choosing single-header `stb_truetype` for zero-dependency lock-screen text rendering.
 - **Related findings:** `AUD-BDP-01`

---

### [ID: AUD-BDP-10] Host quality gate still lacks installed `shellcheck` and QML static linting (`qmllint`)
 - **Severity:** LOW
 - **Confidence:** CONFIRMED
 - **Category:** G — DevEx & Verification
 - **Location:** `Makefile:152-163`, `qt/qml/*.qml` (7 files, 3,086 lines)
 - **Evidence:**
```text
# Direct host tool check (2027-01-02):
shellcheck: NOT INSTALLED
qmllint: NOT INSTALLED
```
```makefile
# Makefile:155-157 (silently skipped when absent)
@if command -v shellcheck >/dev/null 2>&1; then \
  shellcheck packaging/BeyondStats.app test/test_launcher.sh tools/check.sh tools/check_hardfp_symbols.sh; \
fi
```
 - **What's wrong:** Audit 5's `AUD-106` cover-extractor fuzzing gap was cleanly resolved (`test/fuzz/fuzz_smoke.c` now fuzzes EPUB/FB2/gzip/ZIP/CBZ cover parsers AND lockscreen rendering under ASan/UBSan). However, the remaining half persists: `shellcheck` is still not installed on the build host (silently skipped by `make check`), and `3,086` lines of QML (heavily rewritten in `f161`–`f194` for bento Overview and dual-card Streak) have zero static syntax/property linting in `make check` (`qmllint` absent).
 - **Impact:** QML syntax/binding typos or deprecated-property regressions in `OverviewTab.qml` / `StreakTab.qml` / `main.qml` are only caught on real PocketBook hardware; POSIX shell subtleties rely on `sh -n` and `test_launcher.sh`.
 - **Root cause / vibe-code pattern:** Optional `if command -v shellcheck` check never made mandatory or backed by container tooling; Qt6 QML lint not wired into the Docker `QT_IMG` build step.
 - **Related findings:** (Narrowed carryover from Audit 5 `AUD-106`)
