# Phase 0 — Project Understanding & Build Orientation

**Repository:** `https://github.com/Lithexf/ereader--better-2-stats.git` (forked from upstream `nikljuel/better-stats`)
**Audited Commit:** `d7a94f8eb28210acbbe40935cca48a2f2034f97c` (`HEAD -> main`, clean working tree)
**Audit Date:** 2026-12-21
**Host Environment:** Windows (PowerShell 5.1); no host C compiler (`gcc`/`clang`/`cc`/`cl`), no `make`, no `cmake`, no `docker`, and no installed WSL Linux distro. Python 3 (`py -3`) with SQLite `3.45.3` is available.

---

## 1. Plain-Language Description

**Better Stats** is a standalone reading-statistics application for **stock PocketBook e-ink readers** (built and tested by upstream on PocketBook Era Lite PB710, firmware 6.x). It runs without KOReader, cloud accounts, or network telemetry.

It consists of four runtime parts:
1. **Shell Dispatcher (`applications/BetterStats.app`) — CURRENTLY MISSING FROM REPOSITORY:** Detects device ABI (`softfp` vs `hardfp`), starts the background daemon, runs autostart preparation, attempts the Qt 6 UI on soft-float devices, and falls back to the InkView UI if Qt fails to create its ready file.
2. **Background Tracking Daemon (`betterstats-inkview-{softfp|hardfp} --daemon`):** Polls / `inotify`-watches PocketBook's read-only firmware library SQLite database (`/mnt/ext1/system/explorer-3/explorer-3.db`) and derives reading sessions into its own SQLite database (`/mnt/ext1/system/pbreadstats/betterstats.db`).
3. **Dual Frontends sharing one C core (`src/`):**
   - **Qt 6.8.2 / QML UI (`betterstats-qt-softfp`):** Thin C++ bridge (`qt/src/`) + QML views (`qt/qml/`) linking dynamically to the firmware's `com.pocketbook.controls` QML module and software renderer (`QT_QPA_PLATFORM=pocketbook2`).
   - **Qt-free InkView UI (`betterstats-inkview-softfp` & `betterstats-inkview-hardfp`):** Pure C UI (`inkview/main.c`) rendering the same four tabs (`Overview`, `Streak`, `Calendar`, `Year`) and dialogs directly via `libinkview.so`.
4. **Autostart Hook & OTA Updater (`src/autostart.c`, `src/updater.c`):**
   - Patches `/mnt/ext1/system/config/extensions.cfg` (EPUB, FB2, CBZ) to insert a shell wrapper (`/mnt/ext1/system/bin/betterstats-handler.app`) ahead of the stock reader `eink-reader*.app` so the daemon launches whenever a book opens.
   - Checks GitHub Releases over Wi-Fi via dynamic InkView `dlopen`/`dlsym` network APIs, downloads and validates ZIP bundles, and atomically swaps `applications/betterstats/current` via `packaging/activate-release`.

---

## 2. Codebase Size & Language Breakdown

Excluding `.git/` and vendored C libraries (`qt/third_party/`): **62 files, 12,215 lines**.

| Language / Type | Files | Lines | Notes |
|---|---:|---:|---|
| C | 18 | 7,824 | Shared core (`src/*.c`), InkView UI (`inkview/*.c`), host tests (`test/*.c`) |
| QML | 8 | 2,249 | 7 `.qml` files + `qmldir` |
| C++ | 4 | 727 | Qt entrypoint, bridge, InkView wrapper, icon installer (`qt/src/*.cpp`) |
| C/C++ Header | 12 | 544 | Core, Qt, and test mock (`test/include/sys/inotify.h`) headers |
| Markdown | 3 | 399 | `README.md`, `BUILDING.md`, `KOREADER.md` |
| Makefile | 1 | 132 | Orchestrates SDK fetch, host tests, Docker builds, ZIP packaging, USB deploy |
| Shell | 2 | 118 | `packaging/activate-release`, `test/test_launcher.sh` |
| Python | 1 | 74 | `tools/make_icon.py` (Pillow BMP generator) |
| CMake | 1 | 63 | Cross-build definition for `betterstats-qt-softfp` and `betterstats-inkview-softfp` |
| Text | 2 | 38 | `LICENSE`, `packaging/INSTALL.txt` |
| Config | 2 | 25 | `.gitignore`, `.dockerignore` |
| Qt Resource (XML) | 1 | 15 | `qt/qml/betterstats.qrc` |
| Dockerfile | 1 | 7 | `tools/Dockerfile.hardfp` |
| Images (PNG / BMP) | 6 | 0 | 4 docs screenshots + 2 embedded launcher BMPs |
| **Non-Vendored Total** | **62** | **12,215** | |

**Vendored third-party source (`qt/third_party/`):**
- `qt/third_party/sqlite3.c` (9,273,789 B, 255,680 L) + `sqlite3.h` (654,013 B, 13,355 L) — SQLite `3.45.1`
- `qt/third_party/miniz.c` (330,382 B, 7,833 L) + `miniz.h` (72,542 B, 1,422 L) — miniz `3.0.0`

---

## 3. Build, Test, Lint & Deploy Architecture

Derived directly from `Makefile`, `CMakeLists.txt`, `tools/Dockerfile.hardfp`, and `BUILDING.md`:

| Target / Step | Command | Requirements | Output / Behavior |
|---|---|---|---|
| SDK bootstrap | `make sdk` | `git`, internet | Shallow sparse-clones `fstanis/pocketbook-sdk-qt6` into `third_party/pocketbook-sdk-qt6` (git-ignored) |
| Host tests | `make test` | POSIX `cc`, `libsqlite3-dev`, `sh` | Compiles & runs 7 C test binaries in `build/` + runs `test/test_launcher.sh` |
| Soft-float build | `make qt` | Docker (`ghcr.io/fstanis/pocketbook-sdk-qt6-builder`), `make sdk` | Builds `build-qt/betterstats-qt-softfp` and `build-qt/betterstats-inkview-softfp` via CMake |
| Hard-float build | `make hardfp` | Docker (builds `tools/Dockerfile.hardfp` on `debian:bookworm-slim`), `make sdk` | Compiles `inkview/hardfp_stubs.c` into dummy `libinkview.so`, then links `build-hardfp/betterstats-inkview-hardfp` |
| Release ZIP | `make package` | `qt`, `hardfp`, `shasum`, `zip`, `packaging/BetterStats.app` | Stages 3 ELFs + `manifest` + `SHA256SUMS` + `activate-release` + `BetterStats.app` into `build-package/BetterStats-<version>.zip` |
| Dev deploy | `make deploy` | `package`, USB reader at `DEVICE=/Volumes/PB710` | Copies bundle to macOS mount path |
| Icons | `make icons` | `python3` + `Pillow` | Regenerates `qt/qml/betterstats{,_f}.bmp` |
| Lint / CI / Hooks | **NONE** | — | No `.github/workflows/`, no clang-format/clang-tidy/cppcheck/qmllint, no git hooks |

---

## 4. Git History & Distinct Code Eras

Only **3 commits** exist in this fork (plus local restore tag `baseline-original` & branch `backup/baseline-original` on `91a2622`):

| Commit | Date | Author | Subject | Scope |
|---|---|---|---|---|
| `91a2622` | 2026-09-07 | Niklas Jülicher | `baseline` | 66 files squashed import from upstream `nikljuel/better-stats` (missing `packaging/BetterStats.app`; contains `README.md` describing a newer daemon than `src/daemon.c`) |
| `a4f9350` | 2026-12-21 | Lithexf | `feat: add inkview frontend and stats persistence backend` | 9 files (+216/-20): changed `avg_session_min` to CTE merging midnight splits + `> 60 s`; added `prior_seconds` estimation to `stats_db`/`stats_model`/Qt/InkView. *(Misleading AI-generated commit message.)* |
| `d7a94f8` | 2026-12-21 | Lithexf | `feat: add statistics UI for inkview and qt clients` | 7 files (+1096/-176): redesigned Streak tab to 6-metric grid + single-row scrollable heatmap + `QFileSystemWatcher` / InkView DB polling. *(Misleading AI-generated commit message.)* |

**Distinct stylistic eras detected:**
1. **Upstream baseline era (`91a2622`):** Compact C99 style, static helper functions, German/English mixed comments, explicit `/* ... */` block comments explaining hardware quirks (PB710, WAL self-triggering, KOReader markers). Noticeably, `README.md` appears to belong to a *later* upstream revision than `src/daemon.c`/`src/tracker.c`.
2. **Fork AI-assisted modification era (`a4f9350`, `d7a94f8`):** SQLite window-function CTEs, Howard Hinnant civil-date math, `QFileSystemWatcher` reactive wiring, single-row `Flickable` QML + InkView `SetClip` horizontal scrolling, generic AI-generated commit titles.

---

## 5. Build & Run Verification Status

| Check | Status | Evidence / Reason |
|---|---|---|
| `make sdk` / `make qt` / `make hardfp` | **UNVERIFIED (Blocked on host)** | `docker`, `make`, `cmake` are not installed on this Windows host (`Get-Command` returned NOT FOUND). |
| `make package` | **CONFIRMED BROKEN (by static inspection)** | `Makefile:89` runs `cp packaging/BetterStats.app ...`, and `packaging/BetterStats.app` does **not exist** in the repo. |
| `make test` (C tests) | **UNVERIFIED (Blocked on host)** | No `cc`/`gcc`/`clang`/`cl` or installed WSL distro (`wsl --list -v` reports no Linux distro installed). |
| `test/test_launcher.sh` | **CONFIRMED BROKEN (by static inspection)** | `test/test_launcher.sh:10` runs `cp packaging/BetterStats.app ...`, which does not exist. |
| Static SQL & lexer checks (Python 3.45.3 SQLite) | **PASS** | SQLite CTE queries in `stats_db.c` and `stats_model.c` parse and pass synthetic SQL tests; C/C++/QML delimiter balance passes. |

---

## 6. Assumptions Made

1. Target device runs ARM Linux (glibc >= 2.34 per `BUILDING.md:56`) with PocketBook firmware 6.x providing `/ebrmain/lib/libinkview.so`, `/ebrmain/plugins`, `/ebrmain/qml` (`com.pocketbook.controls`), and SQLite library DB `/mnt/ext1/system/explorer-3/explorer-3.db`.
2. Because no host C/C++ compiler or PocketBook SDK headers (`inkview.h`, Qt 6.8.2 headers) are present locally, compiler-only issues (exact header prototypes, strict `-Wall -Wextra` warnings on ARM cross-compilers, Qt MOC/QML engine runtime errors) are flagged as `LIKELY` or `SUSPECTED` where not provable purely from source inspection.
