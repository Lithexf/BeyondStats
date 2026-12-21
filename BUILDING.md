# Building Better Stats

Better Stats ships three ARM ELFs behind one small dispatcher:

- `betterstats-qt-softfp` — Qt 6.8.2/QML UI for compatible firmware.
- `betterstats-inkview-softfp` — Qt-free fallback for normal ARM EABI devices.
- `betterstats-inkview-hardfp` — Qt-free hard-float build for PB1030/RK3566.

Qt is never bundled; each executable dynamically links the firmware libraries.
The builds run in Docker, so no host Qt or ARM toolchain is required.

## Prerequisites

- **Linux**, **macOS**, or **Windows with WSL2** (native Windows shells are not
  supported for `make test` or `make package`; `.gitattributes` enforces POSIX
  LF line endings on all scripts and sources across platforms).
- **Docker** (Docker Engine on Linux, Docker Desktop with WSL2 backend on
  Windows, or OrbStack/Docker Desktop on macOS). The pinned Qt6 builder image
  is pulled automatically on first `make qt`.
- **git**, **make**, **zip**, and **sha256sum** (Linux/coreutils) or **shasum**
  (macOS).
- A C compiler (`cc`) on the host for the unit tests (`make test`). Host tests
  compile the vendored `vendor/sqlite3.c` (SQLite 3.55.0) directly with
  `-DSQLITE_DQS=0`, so no host `libsqlite3-dev` package is required.
- Optional: **Python 3 + Pillow** only if you want to regenerate the icons.

GitHub Actions CI (`.github/workflows/ci.yml`) automatically runs `make test`,
`make sdk`, `make qt`, `make hardfp`, and `make package` on Linux and uploads
the resulting `BetterStats-*.zip` artifact.

## One-time setup

```bash
make sdk
```

This fetches [fstanis/pocketbook-sdk-qt6](https://github.com/fstanis/pocketbook-sdk-qt6)
at the pinned commit in `Makefile` into `third_party/` and sparse-checks-out
only the four SDK files the build links against (`inkview.h`, `hwconfig.h` and
two stub libraries) — about 2 MB, not the full 2.6 GB SDK submodule.

## Build

```bash
make qt       # Qt + InkView, soft-float
make hardfp   # InkView, hard-float
make package  # both builds + installable ZIP
```

The outputs are:

```
build-qt/betterstats-qt-softfp
build-qt/betterstats-inkview-softfp
build-hardfp/betterstats-inkview-hardfp
build-package/BetterStats-<version>.zip
```

`make qt` uses the pinned `QT_IMG` image from `Makefile`:

```
docker run --rm -v "$PWD:/src" -w /src \
  ghcr.io/fstanis/pocketbook-sdk-qt6-builder@sha256:... \
  bash -c 'cmake -B build-qt -DCMAKE_TOOLCHAIN_FILE=.../pocketbook.toolchain.cmake \
           && cmake --build build-qt -j8'
```

`make hardfp` builds `tools/Dockerfile.hardfp` locally (pinned `debian:bookworm-slim`
digest) and uses Debian's `arm-linux-gnueabihf` cross compiler. Both InkView
variants use the same C sources. Current outputs require glibc 2.34 or newer; an
older firmware toolchain should be added only if testing finds a supported device
below that baseline.

## Package layout and updates

The ZIP extracts directly onto the reader:

```
applications/BetterStats.app
applications/betterstats/current
applications/betterstats/activate-release
applications/betterstats/releases/<version>/
  betterstats-qt-softfp
  betterstats-inkview-softfp
  betterstats-inkview-hardfp
  manifest
  SHA256SUMS
  SCRIPTS.SHA256
```

The on-device updater reads the latest stable GitHub release (configurable at
build time via `BETTERSTATS_GITHUB_REPO`, defaulting to
`Lithexf/ereader--better-2-stats`) and expects an asset named exactly
`BetterStats-<tag>.zip`. It requires and verifies the asset size and GitHub
SHA-256 digest, stages the entire new release directory and scripts on the
target filesystem, sets `0755` permissions, validates `SHA256SUMS` (all three
binaries and `manifest`) and `SCRIPTS.SHA256` (`BetterStats.app` and
`activate-release`), backs up existing scripts, then runs
`activate-release <version>`. The helper rechecks the release name, manifest and
all three executable files, then syncs and atomically renames a temporary
`current` file. On activation failure the previous scripts and `current` pointer
are rolled back cleanly.

## Deploy (development)

With the reader mounted over USB:

```bash
make deploy                     # uses default DEVICE=/Volumes/PB710
make deploy DEVICE=/mnt/pb710   # override mount point on Linux/WSL
```

## Tests

```bash
make test
```

Builds and runs the tracker, daemon singleton, daemon integration, file-handler
parser, Autostart preference, shared statistics model, updater release
parser/settings and dispatcher/activation checks on the host. No device is
needed.

## Icons

The launcher icons are checked in under `qt/qml/` and embedded into both
frontends (8-bit 106x128 BMP; the focused variant uses a filled disc matching
the firmware's round highlight). `src/app_icons.c` installs them and repairs
the `U_betterstats` entry in `view.json` from both Qt and the Qt-free InkView
`--prepare`/launch paths, so hard-float and fallback readers also get the
icon. To regenerate both BMPs and `src/app_icons_data.h`:

```bash
pip install Pillow   # or: uv run --with pillow make icons
make icons
```

## Project layout

```
src/            shared C core: tracker, statistics model, covers, daemon, setup/icons
inkview/        Qt-free InkView UI and hard-float link stub
qt/src/         thin Qt/QML adapters and icon installer
qt/qml/         the UI (com.pocketbook.controls) + Tr.qml (i18n) + icons
vendor/         vendored SQLite 3.55.0 + miniz 3.1.2 (source only)
third_party/    pocketbook-sdk-qt6 (fetched by `make sdk`, git-ignored)
test/           host-side unit tests
packaging/      runtime dispatcher and atomic release activator
tools/          icon generator and hard-float builder image
```

## How the pieces fit

- `src/*.c` is plain C shared by both UIs. It derives sessions, aggregates every
  tab, extracts book covers, configures autostart, updates releases and runs the
  daemon.
- `qt/src/main.cpp` boots Qt and creates a ready marker after the QML root loads.
  `stats_bridge.cpp` exposes the shared statistics and updater to QML.
- `inkview/main.c` renders the same four tabs and settings directly through
  InkView and also supplies the daemon entry point for both ABIs.
- `packaging/BetterStats.app` selects the ABI, starts tracking, attempts Qt and
  falls back to InkView when no ready marker appears.
- `qt/qml/` is the UI. Text goes through the `Tr` singleton for DE/EN; all
  spacing/colors come from the firmware's `GlobalValues`.

See the toolchain notes in
[fstanis/pocketbook-sdk-qt6](https://github.com/fstanis/pocketbook-sdk-qt6) for
the Qt-side constraints (`rcc --no-zstd`, soft-float ABI and exact Qt version).
