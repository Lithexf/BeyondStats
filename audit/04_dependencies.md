# Phase 1D — Dependency Inventory

**Audited at:** `7c0b722` (replaces stale `d7a94f8` dependency list in place).

## Vendored source (`vendor/`)

| Dependency | Version / source evidence | License | Used by | Risks / notes |
|---|---|---|---|---|
| SQLite | `sqlite3.h` `SQLITE_VERSION "3.55.0"`, `sqlite3.c` ~9.8 MB / 259,550 lines | Public Domain | all three device binaries + all host tests | Compiled with `SQLITE_DQS=0`, `SQLITE_OMIT_LOAD_EXTENSION`, `SQLITE_THREADSAFE=1`; host binds vendored object, avoiding system-lib drift. |
| miniz | release 3.1.2 (`miniz.h` `MZ_VERSION "11.3.2"`), ~350 KB | MIT / public-domain-style | cover ZIP/gzip extraction, updater ZIP reader, host tests | Parses untrusted EPUB/CBZ/OTA archives; only deterministic validator smoke exists, no extractor fuzz harness. |

No `package.json`, Cargo, pip lockfile, or package-manager audit applies.
Vendored SQLite/miniz sources are copied amalgamations; update provenance/SHA
is recorded only informally in docs/commits, not a lockfile.

## Build and toolchain dependencies

| Dependency | Pinned where | Notes |
|---|---|---|
| Qt/InkView builder image `ghcr.io/fstanis/pocketbook-sdk-qt6-builder` | `Makefile` digest `sha256:1878...` | Builds Clang 19 + armel Qt/InkView softfp in Docker. |
| `fstanis/pocketbook-sdk-qt6` repo / sdk submodule | `SDK_COMMIT 754e436...` in Makefile; submodule pins PocketBook SDK 6.3.0 commit | Sparse checkout of four needed files; network build dependency. |
| hardfp builder | `tools/Dockerfile.hardfp` Debian digest; `gcc-arm-linux-gnueabihf`, cross libc, `zlib1g-dev` | `zlib1g-dev` is required for `inkview.h` include; CI caught its accidental removal. |
| Host build | `cc`/GCC (CI Ubuntu; local MSYS2 GCC 16.2.0), GNU make, POSIX sh, zip, shellcheck in CI | `make test` compiles vendored SQLite/miniz; `make test-asan` adds ASan/UBSan; `make fuzz-smoke` deterministic smoke. |
| Python/Pillow | `tools/make_icon.py` only | Optional icon regeneration; no pinned requirements file. |

## Runtime / device dependencies

| Library / module | Resolution | Coupling |
|---|---|---|
| `libinkview.so` | link + `#pragma weak` + `dlopen`/`dlsym` | Hardfp stub covers weak symbols; runtime ABI depends on firmware. |
| Qt6 Quick/Qml/Gui/Core and `pocketbook2` QPA | dynamic link to firmware, plugin path default | Qt 6.8.2 firmware ABI; no host runtime/QML test. |
| `com.pocketbook.controls` QML module | imported by QML | Proprietary firmware QML types; not present for host lint. |
| glibc/libm/libpthread/libdl | device firmware | cross builds target glibc >=2.34 per docs. |
| GitHub Releases API | HTTPS via firmware download APIs | fork repo default; requires network only for OTA. |

## Vulnerability / maintenance review

- No third-party package with a live advisory database is managed by npm/pip;
  vendored SQLite/miniz versions are current in the repo (SQLite 3.55.0,
  miniz 3.1.2). I did not run a network vulnerability database lookup in this
  read-only pass.
- `bs_update_verify_signature()` is a no-op returning `1` (`src/updater.c:242`);
  there is no cryptographic signature verification despite the gate/message.
  Integrity currently relies on HTTPS + mandatory GitHub digest + SUMS.
- Untrusted inputs: EPUB/FB2/CBZ files, ZIP entries, GitHub release JSON/ZIP,
  `extensions.cfg`, and firmware DB records. No extractor fuzzing exists yet.
- Generated binaries/ZIPs are tracked in `to_install/`; upstream extracted ELFs
  are intentionally local-only because GitHub push protection false-positives on
  old upstream embedded OAuth-like strings. Official upstream ZIP is tracked
  for reference and is byte-identical to upstream release `v1.4.5`.
- Project license MIT; SQLite public domain; miniz MIT; PocketBook/Qt runtime
  libraries are dynamically linked and not redistributed in source.
