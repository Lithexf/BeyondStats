# Phase 1D — Dependency Inventory

Updated in place at `eccbfe9` (2026-12-23; replaces Audit 4 inventory).

## Vendored Source Dependencies (`vendor/`)

| Dependency | Version | Files & Size | License | Build Flags & Usage | Audit Status |
|---|---|---|---|---|---|
| **SQLite** | `3.55.0` | `vendor/sqlite3.c` (9.8 MB), `vendor/sqlite3.h` (700 KB) | Public domain | `-DSQLITE_DQS=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=1`; used for `beyondstats.db`, read-only `explorer-3.db`, and in-memory JSON1 (`updater.c`, `app_icons.c`) | Actively used across all binaries & host tests; compiled with `-w` in CMake and cached across host runs via `VENDOR_BUILD` |
| **miniz** | `3.1.2` (`MZ_VERSION "11.3.2"`) | `vendor/miniz.c` (350 KB), `vendor/miniz.h` (77 KB) | MIT | EPUB/CBZ/FB2 ZIP & `.fb2.gz` raw inflate (`stats_model.c` only — no longer used by `updater.c`) | Actively used; still lacks a direct cover-extractor fuzz harness (AUD-106) |

## Cross-Build Toolchain Dependencies

| Component | Pin / Source | Usage | Audit Status |
|---|---|---|---|
| **PocketBook Qt6 Builder OCI image** | `ghcr.io/fstanis/pocketbook-sdk-qt6-builder@sha256:1878e90f...` (`Makefile:8`) | `make qt` (`beyondstats-qt-softfp`, `beyondstats-inkview-softfp`) | Digest-pinned; also unpacked locally in `~/.cache/beyondstats-toolchains/qt6` and verified via `bwrap` at `eccbfe9` (zero warnings) |
| **PocketBook SDK Qt6 repo** | `fstanis/pocketbook-sdk-qt6` @ `754e436c7c...` (`Makefile:9`) | `make sdk` (sparse checkout of `inkview.h`, `hwconfig.h`, stub libs) | Commit-pinned; present locally in gitignored `third_party/` |
| **Hard-float builder image** | `debian:bookworm-slim@sha256:8fc23199...` (`tools/Dockerfile.hardfp:1`) + `gcc-arm-linux-gnueabihf`, `libc6-dev-armhf-cross`, `zlib1g-dev` | `make hardfp` (`beyondstats-inkview-hardfp`) | Digest-pinned base image; also unpacked locally in `~/.cache/beyondstats-toolchains/bookworm` and verified via `bwrap` at `7fe6641` |
| **Python 3 + Pillow** | Optional host tool (`tools/make_icon.py`) | `make icons` (regenerates BMPs + `src/app_icons_data.h`) | Optional; checked-in BMPs and header verified byte-identical |

## On-Device Firmware Runtime Dependencies

- `/ebrmain/lib/libinkview.so` — dynamically linked by all 3 binaries (weak-symbol checked by `tools/check_hardfp_symbols.sh`); Wi-Fi & download functions (`GetNetState`, `NetConnectSilent`, `NetConnect2`, `NetConnect`, `NetDisconnect`, `QuickDownloadExt3`, `QuickDownload`) resolved via `dlsym(dlopen(NULL, RTLD_LAZY), ...)` for check-only GitHub release lookup. (`PostponeTimedPoweroff` no longer used after OTA removal.)
- Firmware Qt 6.8.2 libraries, `com.pocketbook.controls` QML module (`/ebrmain/qml`), and `pocketbook2` QPA plugin (`/ebrmain/plugins`) — dynamically linked by `beyondstats-qt-softfp` only (never bundled).
- Standard POSIX/Linux runtime: `libc`, `libm`, `libpthread`, `libdl`, `/bin/sh`, `/lib/ld-linux-armhf.so.3` (ABI probe).

## Vulnerability, Licensing & Governance Notes

- **Hallucinated / suspicious packages:** None. Zero package-manager ecosystems (`npm`/`pip`/`cargo`) in runtime or build.
- **Supply-chain posture:** Greatly simplified since Audit 4 — Wi-Fi ZIP download/extraction/activation and custom `src/sha256.c` were removed per owner decision D1/D4; network surface is now a single read-only HTTPS GET of GitHub's `/releases/latest` JSON (`<= 1 MiB`), parsed strictly in SQLite JSON1 for `tag_name`, `draft == false`, and `prerelease == false`.
- **Licensing:** Project is MIT (`LICENSE`); SQLite is public domain; miniz is MIT; upstream reference ZIP in `to_install/archive/original-upstream-v1.4.5/` is MIT. No licensing conflicts.
- **Local quality gate:** `make check` covers tripwires, `sh -n`, `make test`, `make test-asan`, `make fuzz-smoke`, and optional `shellcheck` (GitHub Actions CI intentionally omitted per owner decision D5).
