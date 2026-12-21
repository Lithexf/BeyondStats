# Phase 1D — Dependencies (audit 3)

Updated at `b6226f3`.

## Vendored
- **SQLite 3.55.0** (`vendor/sqlite3.c/h`, ~9.8 MB, public domain) — compiled
  `SQLITE_DQS=0 SQLITE_OMIT_LOAD_EXTENSION SQLITE_THREADSAFE=1`; used for app
  DB, firmware DB, JSON1 in updater and icon installer. Host tests bind same
  vendored object.
- **miniz 3.1.2** (header `MZ_VERSION "11.3.2"`, ~350 KB, MIT) — EPUB/CBZ/FB2
  covers and OTA ZIPs. No real extractor fuzzing/coverage gate; malformed archive
  surface remains a test gap (AUD-106).

## Toolchain / build
- Qt builder image pinned by digest in `Makefile`; SDK repo pinned commit
  `754e436…` with SDK submodule; hardfp Debian slim pinned + armhf cross gcc +
  `zlib1g-dev` needed for `inkview.h`.
- Host GCC/MSYS locally; CI Ubuntu runs make test/ASan/fuzz-smoke/check.sh,
  ShellCheck, softfp Qt build, InkView soft/hardfp, package/upload artifact.
- `Makefile`/`CMakeLists` targets renamed `BeyondStats`; CMake compile define
  renamed `BEYONDSTATS_RELEASE_NOTES_VERSION`, still hardcoded `v1.3.2` (AUD-117).
- `tools/make_icon.py` still needs Pillow; emits BMPs + `src/app_icons_data.h`.

## Runtime
- Firmware `libinkview.so`, firmware Qt6/QML `com.pocketbook.controls`,
  `/ebrmain/plugins`; ABI detection by `/lib/ld-linux-armhf.so.3` loader.
- OTA uses firmware Wi-Fi `dlsym` APIs, HTTPS GitHub only; zero account/
  telemetry. Fork repo default changed to `Lithexf/BeyondStats`; old app's OTA
  targets old repo/asset names → no automatic cross-rebrand upgrade (AUD-115).
- No package-manager audit applies; no network vulnerability lookup done in this
  read-only pass. Signature hook still a no-op (AUD-105); trust = TLS + GitHub
  digest + mandatory SHA checks. Tracked bundles/RARs under `to_install/` are
  build artifacts, not dependencies.
- License MIT; upstream reference under `to_install/original-upstream-v1.4.5`
  retains original BetterStats names/binaries and is excluded from runtime refs.
