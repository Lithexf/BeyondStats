# Building BeyondStats

BeyondStats ships three ARM ELFs behind one small dispatcher:

- `beyondstats-qt-softfp` — Qt 6.8.2/QML UI for compatible firmware.
- `beyondstats-inkview-softfp` — Qt-free fallback for normal ARM EABI devices.
- `beyondstats-inkview-hardfp` — Qt-free hard-float build for PB1030/RK3566.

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

Automatic GitHub Actions CI is not enabled. Run `make test`, `make sdk`,
`make qt`, `make hardfp`, and `make package` directly on a Linux host (the
same commands the former workflow used).

## One-time setup

```bash
make sdk
```

This fetches [fstanis/pocketbook-sdk-qt6](https://github.com/fstanis/pocketbook-sdk-qt6)
at the pinned commit in `Makefile` into git-ignored `third_party/` and
sparse-checks-out only the four SDK files the Docker cross-builds link against
(`inkview.h`, `hwconfig.h` and two stub libraries) — about 2 MB, not the full
2.6 GB SDK submodule. (A cleaned local reference copy of the PocketBook Qt6 /
SDK-B288 headers and stub libraries is also retained under `sdk/`.)

## Build

```bash
make qt       # Qt + InkView, soft-float
make hardfp   # InkView, hard-float
make package  # both builds + installable ZIP
```

The outputs are:

```
build-qt/beyondstats-qt-softfp
build-qt/beyondstats-inkview-softfp
build-hardfp/beyondstats-inkview-hardfp
build-package/BeyondStats-<version>.zip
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
applications/BeyondStats.app
applications/icons/beyondstats.bmp
applications/icons/beyondstats_f.bmp
applications/beyondstats/current
applications/beyondstats/releases/<version>/
  beyondstats-qt-softfp
  beyondstats-inkview-softfp
  beyondstats-inkview-hardfp
  manifest
  SHA256SUMS
  SCRIPTS.SHA256
```

The on-device update checker queries the latest stable GitHub release
(configurable at build time via `BEYONDSTATS_GITHUB_REPO`, defaulting to
`Lithexf/BeyondStats`) when Wi-Fi is available. If a newer version is found,
BeyondStats shows a closeable notification popup directing the user to download
the release ZIP from GitHub and install it manually via USB. BeyondStats does
not download, extract, or install packages over Wi-Fi.

When packaging via `make package`, the build generates `manifest`, `SHA256SUMS`
(all three binaries and `manifest`), and `SCRIPTS.SHA256` (`BeyondStats.app`)
for release integrity verification. Release packages follow the naming scheme
`BeyondStats-f<commit_count>.zip` (for example `BeyondStats-f101.zip`).

## Deploy (development)

With the reader mounted over USB:

```bash
make deploy                     # uses default DEVICE=/Volumes/PB710
make deploy DEVICE=/mnt/pb710   # override mount point on Linux/WSL
```

## Tests

```bash
make check       # full local gate: tripwires, shell syntax, host tests, syslog tests, ASan/UBSan, fuzz smoke
make test        # host tests only
make test-syslog # isolated diagnostic telemetry unit tests
make lint-qml    # run qmllint in the Qt6 builder image (when available)
```

Builds and runs the tracker, daemon singleton, daemon integration, file-handler
parser, Autostart preference, shared statistics model, update-check release
parser/settings and launcher dispatcher checks on the host. No device is
needed.

## Icons

The launcher icons are checked in under `qt/qml/` and embedded into both
frontends (8-bit 106x128 BMP; the focused variant uses a filled disc matching
the firmware's round highlight). `src/app_icons.c` installs them and repairs
the `U_beyondstats` entry in `view.json` from both Qt and the Qt-free InkView
`--prepare`/launch paths, so hard-float and fallback readers also get the
icon. To regenerate both BMPs and `src/app_icons_data.h`:

```bash
pip install Pillow   # or: uv run --with pillow make icons
make icons
```

## Project layout

See the project tree in [README.md](../README.md#project-layout). Docker
cross-build SDK files fetched by `make sdk` live in the git-ignored
`third_party/` directory; a cleaned PocketBook SDK reference copy also lives in
`sdk/`.

## Runtime data flow

```text
stock reader <--> explorer-3.db (read-only)
                       |
                       v
                 tracker / daemon ---> beyondstats.db
                                            |
                                            v
                             stats_model --> Qt QML UI
                                         \--> InkView UI
```

## How the pieces fit

- `src/*.c` is plain C shared by both UIs. It derives sessions, aggregates every
  tab, extracts book covers, configures autostart, checks for newer releases
  and runs the daemon.
- `qt/src/main.cpp` boots Qt and creates a ready marker after the QML root loads.
  `stats_bridge.cpp` exposes the shared statistics and updater to QML.
- `inkview/main.c` renders the same four tabs and settings directly through
  InkView and also supplies the daemon entry point for both ABIs.
- `packaging/BeyondStats.app` selects the ABI, starts tracking, attempts Qt and
  falls back to InkView when no ready marker appears.
- `qt/qml/` is the UI. Copy is English-only (with date and duration helpers in
  the `Tr` singleton); all spacing/colors come from the firmware's
  `GlobalValues`.

See the toolchain notes in
[fstanis/pocketbook-sdk-qt6](https://github.com/fstanis/pocketbook-sdk-qt6) for
the Qt-side constraints (`rcc --no-zstd`, soft-float ABI and exact Qt version).
