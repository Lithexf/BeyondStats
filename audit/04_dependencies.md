# Phase 1D — Dependency Inventory

Updated in place at `5dfa106` + uncommitted working-tree changes (2027-01-02; replaces Audit 5 inventory at `eccbfe9`).

## Vendored Source Dependencies (`vendor/`, 10.88 MiB)

| Dependency | Version | Files & Size | License | Build Flags & Usage | Audit Status |
|---|---|---|---|---|---|
| **SQLite** | `3.55.0` | `vendor/sqlite3.c` (9.34 MiB), `vendor/sqlite3.h` (684 KiB) | Public domain | `-DSQLITE_DQS=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=1`; `beyondstats.db`, RO `explorer-3.db`, in-memory JSON1 (`updater.c`, `app_icons.c`) | Actively used across all binaries & tests; compiled with `-w` in CMake and cached in `VENDOR_BUILD`, **but** compiled with `-Wall -Wextra` (no `-w`) in `Makefile` `hardfp` (`AUD-BDP-07`) |
| **miniz** | `3.1.2` (`MZ_VERSION "11.3.2"`) | `vendor/miniz.c` (343 KiB), `vendor/miniz.h` (76 KiB) | MIT | EPUB/CBZ/FB2 ZIP & `.fb2.gz` raw inflate (`stats_model.c` only) | Actively used; cover parsers now mutation-fuzzed in `test/fuzz/fuzz_smoke.c` (Audit 5 `AUD-106` cover-fuzzing half resolved); also lacks `-w` in `Makefile` `hardfp` |
| **stb_image** | `v2.30` | `vendor/stb_image.h` (277 KiB) via `vendor/stb_impl.c` (12 L) | Public domain / MIT dual | `STBI_ONLY_JPEG`, `STBI_ONLY_PNG`, `STBI_NO_STDIO`, `STBI_MAX_DIMENSIONS 8192`; decodes book covers for lock screen card (`src/lockscreen.c`) | **New since Audit 5 (`f134`).** Actively used; compiled with `-w` in CMake/host `Makefile`; omitted from `README.md` & `FORK_CHANGES.md` Credits (`AUD-BDP-04`) |
| **stb_truetype** | `v1.26` | `vendor/stb_truetype.h` (195 KiB) via `vendor/stb_impl.c` | Public domain / MIT dual | Renders UTF-8 titles/authors/stats on lock screen BMP (`src/lockscreen.c`) | **New since Audit 5 (`f134`).** Upstream header carries explicit warning: *"NO SECURITY GUARANTEE -- DO NOT USE THIS ON UNTRUSTED FONT FILES"* (`AUD-BDP-09`); loads `/ebrmain/fonts/Roboto-*.ttf` first, falling back to user-writable `/mnt/ext1/system/fonts/Roboto-*.ttf` (capped at 4 MiB). Omitted from `README.md` & `FORK_CHANGES.md` (`AUD-BDP-04`) |

## Cross-Build Toolchain & SDK Dependencies

| Component | Pin / Source | Usage | Audit Status |
|---|---|---|---|
| **PocketBook Qt6 Builder OCI image** | `ghcr.io/fstanis/pocketbook-sdk-qt6-builder@sha256:1878e90f...` (`Makefile:9`) | `make qt` (`beyondstats-qt-softfp`, `beyondstats-inkview-softfp`) | Digest-pinned |
| **PocketBook SDK Qt6 (`third_party/` vs `sdk/`)** | `fstanis/pocketbook-sdk-qt6` @ `754e436c7c...` (`Makefile:10`) | `Makefile:12,38-49,167`, `CMakeLists.txt:13`, `syslog/CMakeLists.txt:14` still use gitignored `third_party/pocketbook-sdk-qt6` | **Split/orphaned (`AUD-BDP-01`):** `fff3d35` vendored 45 files (1.80 MiB) into `sdk/`, but zero build files reference `sdk/`. `sdk/` also commits **2 broken symlinks** (`sysroot/lib32 -> lib`, `sysroot/usr/lib32 -> lib`), 17 `example/` files, `.github/workflows/builder-image.yml`, `hglog`/`.gdbinit`, and PocketBook SDK-B288 binary libs (`libinkview.so`, `libhwconfig.{so,static.a}`) without PocketBook's SDK license notice |
| **Hard-float builder image** | `debian:bookworm-slim@sha256:8fc23199...` (`tools/Dockerfile.hardfp:1`) + `gcc-arm-linux-gnueabihf`, `libc6-dev-armhf-cross`, `zlib1g-dev` | `make hardfp` (`beyondstats-inkview-hardfp`); `zlib1g-dev` needed because `inkview.h:24` includes `<zlib.h>` | Digest-pinned base image; apt packages unpinned (Debian bookworm stable) |
| **Python 3 + Pillow** | Optional host tool (`tools/make_icon.py`) | `make icons` (regenerates 106×128 reading-owl BMPs + `src/app_icons_data.h`) | Optional; checked-in BMPs and `src/app_icons_data.h` verified byte-identical |

## On-Device Firmware Runtime Dependencies

- `/ebrmain/lib/libinkview.so` — dynamically linked by all 3 binaries (weak-symbol checked for `inkview/*.c` by `tools/check_hardfp_symbols.sh`, **not** checked for `syslog/inkview_main.c`); Wi-Fi & download functions (`GetNetState`, `NetConnectSilent`, `NetConnect2`, `NetConnect`, `QuickDownloadExt3`, `QuickDownload`) resolved via `dlsym(dlopen(NULL, RTLD_LAZY), ...)`. (`NetDisconnect` and `currentLang` removed since Audit 5.)
- Firmware Qt 6.8.2 libraries, `com.pocketbook.controls` QML module (`/ebrmain/qml`), and `pocketbook2` QPA plugin (`/ebrmain/plugins`) — dynamically linked by `beyondstats-qt-softfp` only.
- `/ebrmain/bin/iv2sh` — invoked via double-fork by `src/lockscreen.c` to notify `taskmgr.app` (`EVT_CONFIGCHANGED = 154`) while awake.
- `/ebrmain/fonts/Roboto-{Bold,Regular}.ttf` (and fallback `/mnt/ext1/system/fonts/...`) — read by `src/lockscreen.c` via `stb_truetype`.
- Standard POSIX/Linux runtime: `libc`, `libm`, `libpthread`, `libdl`, `/bin/sh`, `/dev/fb0`, `/proc`, `/sys/class/power_supply/*` (`syslog/` only), `/lib/ld-linux-armhf.so.3`.

## Vulnerability, Licensing & Governance Notes

- **Hallucinated / suspicious packages:** None. Zero package-manager ecosystems (`npm`/`pip`/`cargo`) in runtime or build.
- **Supply-chain posture:** Lean and auditable; single read-only HTTPS GET to GitHub `/releases/latest` (`<= 1 MiB`, 10 s timeout, parsed in-memory via SQLite JSON1).
- **Licensing flags (`AUD-BDP-01`, `AUD-BDP-09`):**
  1. `LICENSE:24-33` appends a non-standard AI attribution & third-party `(c)` notice block (`Google DeepMind`, `DeepSeek Co. Ltd.`, `Anthropic Co.`) below the MIT text, which can confuse automated SPDX/GitHub license detectors.
  2. `sdk/` commits PocketBook's proprietary `SDK-B288` headers and compiled `.so`/`.a` stubs (`libinkview.so` 1.37 MB, `libhwconfig.{so,static.a}`) alongside only `sdk/LICENSE` (MIT, Copyright Filip Stanis for the CMake wrapper), with no PocketBook SDK license notice.
  3. `vendor/stb_truetype.h` is public domain / MIT, with an explicit upstream warning against untrusted font inputs.
- **Local quality gate gaps (`AUD-BDP-02`, `AUD-BDP-10`):** `make check` covers 10 C suites + `test_launcher.sh` + ASan/UBSan + cover/lockscreen fuzz smoke, but omits `syslog/test_telemetry.c`, `shellcheck` (not installed locally), and `qmllint` (absent).
