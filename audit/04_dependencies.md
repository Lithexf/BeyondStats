# Phase 1D — Dependency Inventory

## 1. Vendored Source Dependencies (`qt/third_party/`)

| Dependency | Files | Version | License | Used By | Notes / Risks |
|---|---|---|---|---|---|
| **SQLite** | `qt/third_party/sqlite3.c`, `sqlite3.h` | **3.45.1** (released 2024-01-30) | Public Domain | `betterstats-qt-softfp`, `betterstats-inkview-softfp`, `betterstats-inkview-hardfp` | Compiled with `SQLITE_OMIT_LOAD_EXTENSION SQLITE_THREADSAFE=1`. Used both for `betterstats.db` / `explorer-3.db` and for JSON parsing (`json_extract`/`json_each`) in `src/updater.c`. Host `make test` links **system `-lsqlite3`** instead of vendored `sqlite3.c`, creating a version/compile-flag mismatch between host tests and device binaries! |
| **miniz** | `qt/third_party/miniz.c`, `miniz.h` | **3.0.0** (released 2022) | Public Domain / MIT ("Unlicense" statement in `miniz.h:6`, cited as MIT in `README.md:169`) | `src/stats_model.c` (EPUB/CBZ/FB2.zip covers), `src/updater.c` (release ZIP extraction), `test_stats_model`, `test_updater` | Older than latest miniz 3.0.2+; check CVE exposure for malformed ZIP handling (`miniz.c` parses untrusted ebook files & downloaded release ZIPs). |

## 2. Build-Time & SDK External Dependencies (Unpinned / Fetched)

| Dependency | Location / Reference | Pinning Status | Risk |
|---|---|---|---|
| `ghcr.io/fstanis/pocketbook-sdk-qt6-builder` | `Makefile:4` | **UNPINNED (`:latest` implicit)** | Non-reproducible builds; upstream image changes can silently break Qt ABI or compiler behavior. |
| `https://github.com/fstanis/pocketbook-sdk-qt6` (+ `sdk` submodule) | `Makefile:20-26`, `CMakeLists.txt:7` | **UNPINNED (`--depth 1` default branch)** | Non-reproducible SDK headers/CMake helpers; `make sdk` clones whatever is HEAD on GitHub. |
| `debian:bookworm-slim` | `tools/Dockerfile.hardfp:1` | **Tag only (no digest)** | Package versions (`gcc-arm-linux-gnueabihf`, `libc6-dev-armhf-cross`, `zlib1g-dev`) drift over time. |
| `zlib1g-dev` (in `Dockerfile.hardfp`) | `tools/Dockerfile.hardfp:5` | **UNUSED!** | Installed in hardfp Docker image (`tools/Dockerfile.hardfp:5`), yet `Makefile:70-81` never passes `-lz` and uses vendored `miniz.c` instead! |
| Host `libsqlite3` (`-lsqlite3`) | `Makefile:32,40,57,65` | **Unpinned host system lib** | Host tests run against host SQLite version, not vendored `3.45.1`; older host SQLite without JSON1 or window functions would fail tests even though device works (or vice versa). |
| Python 3 + `Pillow` | `tools/make_icon.py:8`, `BUILDING.md:17` | **Unpinned, optional** | Only needed for `make icons`; no `requirements.txt` or `pyproject.toml`. |
| Host CLI tools (`shasum`, `zip`, `cc`, `sh`, `make`, `docker`, `git`) | `Makefile` | **Implicit** | `shasum` (`Makefile:97`) is macOS/Perl-specific (many Linux distros only ship `sha256sum`, not `shasum`); `Makefile` is completely non-functional on native Windows PowerShell/CMD. |

## 3. Target Runtime Firmware Dependencies (Dynamically Linked on PocketBook)

| Library / QML Module | Linked / Loaded By | Resolution Mechanism | Risk |
|---|---|---|---|
| `libinkview.so` | `qt/src/inkview_bridge.cpp`, `inkview/main.c`, `src/updater.c` | Direct link (`PocketBook::InkView` / `-linkview`) + `#pragma weak` + `dlopen("libinkview.so")` + `dlopen(NULL) + dlsym(...)` | **Symbol drift risk:** `inkview/hardfp_stubs.c` must match every non-weak InkView symbol called by `inkview/main.c`; `dlopen(NULL)` in `src/updater.c` assumes `libinkview.so` symbols are globally visible (`RTLD_GLOBAL`). |
| Firmware Qt 6.8.2 + `pocketbook2` QPA plugin (`/ebrmain/plugins`) | `betterstats-qt-softfp` | Dynamic link + `QT_PLUGIN_PATH` / `QT_QPA_PLATFORM` | Tightly coupled to firmware Qt 6.8.2 ABI and `rcc --no-zstd`; guarded by launcher fallback (which is currently broken due to missing `packaging/BetterStats.app`). |
| `com.pocketbook.controls` (`/ebrmain/qml`) | `qt/qml/*.qml` | QML import (`GlobalValues`, `FontStyles`, `Global`, `AppHeader`, `StyledText`, `ProgressBar`, `SettingsBitmapTextSwitcher`) | Undocumented proprietary firmware QML module; no local type stubs or `qmllint` possible. |
| `libm`, `libpthread`, `libdl`, `glibc >= 2.34` | All 3 ELFs | Dynamic link (`CMakeLists.txt:36,62`, `Makefile:79`) | Hard-float binaries built on Debian Bookworm link glibc 2.36 symbols; `BUILDING.md:56` notes glibc >= 2.34 requirement with no compatibility check on device. |

## 4. Known-Vulnerability & Licensing Summary

- **No package-manager audit command applicable** (pure C/C++/QML project with vendored C source files; no `package.json`, `Cargo.toml`, or `requirements.txt`).
- **Vulnerability exposure (manual inspection):**
  - `sqlite3.c` `3.45.1` (Jan 2024): several post-3.45.1 SQLite patches exist (up to 3.49+ in 2025/2026), though attack surface is limited to local `explorer-3.db`, `betterstats.db`, and GitHub release JSON string passed to `json_extract()`.
  - `miniz.c` `3.0.0` (2022): parses untrusted sideloaded `.epub`/`.cbz`/`.fb2.zip` archives and downloaded OTA ZIPs; upgrading to latest miniz release (or verifying against known heap-OOB / integer-overflow ZIP CVEs in 3.0.0) is advisable.
- **Licensing:**
  - Project: MIT (`LICENSE`, Copyright 2026 Niklas Jülicher).
  - SQLite: Public Domain (compatible).
  - miniz: Public Domain / Unlicense / MIT (compatible).
  - `pocketbook-sdk-qt6`: GPL/LGPL/vendor stub headers — only linked dynamically against device firmware libraries; verify SDK license terms if redistributing binaries.
- **Hallucinated packages:** None detected.
