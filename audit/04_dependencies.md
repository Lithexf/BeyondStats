# Phase 1D — Dependency Inventory

Updated in place at `65078f3` (2026-12-23; replaces Audit 3 inventory).

## Vendored Source Dependencies (`vendor/`)

| Dependency | Version | Files & Size | License | Build Flags & Usage | Audit Status |
|---|---|---|---|---|---|
| **SQLite** | `3.55.0` | `vendor/sqlite3.c` (9.8 MB), `vendor/sqlite3.h` (700 KB) | Public domain | `-DSQLITE_DQS=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=1`; used for `beyondstats.db`, read-only `explorer-3.db`, and in-memory JSON1 (`updater.c`, `app_icons.c`) | Actively used across all binaries & host tests; compiled with `-w` in CMake |
| **miniz** | `3.1.2` (`MZ_VERSION "11.3.2"`) | `vendor/miniz.c` (350 KB), `vendor/miniz.h` (77 KB) | MIT | EPUB/CBZ/FB2 ZIP & `.fb2.gz` raw inflate (`stats_model.c`) and OTA ZIP extraction (`updater.c`) | Actively used; no real extractor fuzzing gate yet (AUD-106) |

## Cross-Build Toolchain Dependencies

| Component | Pin / Source | Usage | Audit Status |
|---|---|---|---|
| **PocketBook Qt6 Builder OCI image** | `ghcr.io/fstanis/pocketbook-sdk-qt6-builder@sha256:1878e90f...` (`Makefile:6`) | `make qt` (`beyondstats-qt-softfp`, `beyondstats-inkview-softfp`) | Digest-pinned; reproducible (Docker not installed on this host, not executed in Audit 4) |
| **PocketBook SDK Qt6 repo** | `fstanis/pocketbook-sdk-qt6` @ `754e436c7c...` (`Makefile:7`) | `make sdk` (sparse checkout of `inkview.h`, `hwconfig.h`, stub libs) | Commit-pinned; present locally in gitignored `third_party/` |
| **Hard-float builder image** | `debian:bookworm-slim@sha256:8fc23199...` (`tools/Dockerfile.hardfp:1`) + `gcc-arm-linux-gnueabihf`, `libc6-dev-armhf-cross`, `zlib1g-dev` | `make hardfp` (`beyondstats-inkview-hardfp`) | Digest-pinned base image; apt package versions unpinned (standard Debian bookworm); `zlib1g-dev` required by `inkview.h` |
| **Python 3 + Pillow** | Optional host tool (`tools/make_icon.py`) | `make icons` (regenerates BMPs + `src/app_icons_data.h`) | Optional; checked-in BMPs and header verified byte-identical |

## On-Device Firmware Runtime Dependencies

- `/ebrmain/lib/libinkview.so` — dynamically linked by all 3 binaries (weak-symbol checked by `tools/check_hardfp_symbols.sh`); Wi-Fi & download functions (`GetNetState`, `NetConnectSilent`, `NetConnect2`, `NetConnect`, `NetDisconnect`, `QuickDownloadExt3`, `QuickDownload`, `PostponeTimedPoweroff`) resolved via `dlsym(dlopen(NULL, RTLD_LAZY), ...)`.
- Firmware Qt 6.8.2 libraries, `com.pocketbook.controls` QML module (`/ebrmain/qml`), and `pocketbook2` QPA plugin (`/ebrmain/plugins`) — dynamically linked by `beyondstats-qt-softfp` only (never bundled).
- Standard POSIX/Linux runtime: `libc`, `libm`, `libpthread`, `libdl`, `/bin/sh`, `/lib/ld-linux-armhf.so.3` (ABI probe).

## Vulnerability, Licensing & Governance Notes

- **Hallucinated / suspicious packages:** None. Zero package-manager ecosystems (`npm`/`pip`/`cargo`) in runtime or build.
- **Vulnerability audit:** No automated CVE scanner applies to vendored C amalgamations; network CVE lookup not performed in this audit. SQLite 3.55.0 and miniz 3.1.2 were refreshed in WP-09 (`6f7ca80`).
- **Cryptographic supply-chain gap:** OTA relies on firmware HTTPS TLS + GitHub Releases SHA-256 digest + in-ZIP `SHA256SUMS`/`SCRIPTS.SHA256`, but `bs_update_verify_signature()` remains an unconditional `return 1` no-op (AUD-105), and OTA itself is currently broken by version/asset mismatches (AUD-201).
- **Licensing:** Project is MIT (`LICENSE`); SQLite is public domain; miniz is MIT; upstream reference ZIP in `to_install/archive/original-upstream-v1.4.5/` is MIT. No licensing conflicts.
- **CI / Static Analysis gap:** `.github/workflows/ci.yml` was deleted (`6a635dd`); `shellcheck` is not installed locally and not enforced by `tools/check.sh` (AUD-106).
