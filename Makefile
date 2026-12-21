CFLAGS   := -O2 -Wall -Wextra -std=gnu99

# Cross-compiler image with the on-device Qt 6.8.2 headers and InkView stubs.
QT_IMG   := ghcr.io/fstanis/pocketbook-sdk-qt6-builder@sha256:1878e90fd4c9b8e736cd49b61f79cbd6fba354f6c12686a3a7c35696f2e2eb06
SDK_COMMIT := 754e436c7c24b4e2695154e2efffbf7447b4130e
HARD_FP_IMG := betterstats-hardfp-builder
INKVIEW_INCLUDE := third_party/pocketbook-sdk-qt6/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local/include
INKVIEW_SOURCES := inkview/main.c src/tracker.c src/stats_db.c src/stats_model.c \
	  src/daemon.c src/paths.c src/file_handler_config.c src/autostart.c src/updater.c \
	  src/sha256.c qt/third_party/sqlite3.c qt/third_party/miniz.c
PACKAGE_VERSION ?= $(shell git describe --tags --always --dirty 2>/dev/null || echo dev)
PACKAGE_ROOT := build-package/BetterStats
PACKAGE_RELEASE := $(PACKAGE_ROOT)/applications/betterstats/releases/$(PACKAGE_VERSION)
# Device mount point for the dev deploy target (override via `make deploy DEVICE=...`).
DEVICE   ?= /Volumes/PB710

UNAME_S := $(shell uname -s 2>/dev/null || echo Linux)
ifeq ($(UNAME_S),Darwin)
TEST_EXPORT_LDFLAGS := -Wl,-export_dynamic
TEST_DL_LIBS :=
else
TEST_EXPORT_LDFLAGS := -rdynamic
TEST_DL_LIBS := -ldl
endif
TEST_SQLITE_LIBS := -lpthread -lm

# ---- One-time setup: fetch the PocketBook Qt6 SDK (sparse, ~2 MB) ----
# Clones fstanis/pocketbook-sdk-qt6 at a pinned commit and its SDK submodule,
# checking out only the four files the build needs (inkview.h, hwconfig.h and two stub libs).
sdk:
	@if [ ! -d third_party/pocketbook-sdk-qt6 ]; then \
	  git init third_party/pocketbook-sdk-qt6 && \
	  git -C third_party/pocketbook-sdk-qt6 remote add origin \
	    https://github.com/fstanis/pocketbook-sdk-qt6; \
	fi
	git -C third_party/pocketbook-sdk-qt6 fetch --depth 1 origin $(SDK_COMMIT)
	git -C third_party/pocketbook-sdk-qt6 checkout --force FETCH_HEAD
	cd third_party/pocketbook-sdk-qt6 && \
	  git submodule update --init --depth 1 --filter=blob:none sdk && \
	  git -C sdk sparse-checkout set \
	    SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local

# ---- Host tests: tracker session logic (no device needed) ----
test:
	mkdir -p build
	cc -O2 -std=gnu99 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=1 \
	  -c qt/third_party/sqlite3.c -o build/sqlite3.o
	cc -O2 -std=gnu99 -c qt/third_party/miniz.c -o build/miniz.o
	cc $(CFLAGS) -Iqt/third_party -o build/test_tracker test/test_tracker.c \
	  src/tracker.c src/stats_db.c build/sqlite3.o $(TEST_SQLITE_LIBS)
	./build/test_tracker
	cc $(CFLAGS) -Itest/include -Isrc -Iqt/third_party \
	  -DSTATS_DIR='"/tmp/bs_daemon_test"' \
	  -DPIDFILE='"/tmp/bs_daemon_test/daemon.pid"' \
	  -DLEGACY_PIDFILE='"/tmp/bs_daemon_test/legacy.pid"' \
	  -DPROC_ROOT='"/tmp/bs_daemon_test/proc"' \
	  -o build/test_daemon test/test_daemon.c src/daemon.c src/tracker.c src/paths.c \
	  build/sqlite3.o $(TEST_SQLITE_LIBS)
	./build/test_daemon
	cc $(CFLAGS) -Isrc -o build/test_file_handler_config \
	  test/test_file_handler_config.c src/file_handler_config.c
	./build/test_file_handler_config
	cc $(CFLAGS) -Isrc \
	  -DSTATS_DIR='"/tmp/bs_autostart_test/stats"' \
	  -DSYSTEM_EXTENSIONS='"/tmp/bs_autostart_test/config/system-extensions.cfg"' \
	  -DUSER_EXTENSIONS='"/tmp/bs_autostart_test/config/extensions.cfg"' \
	  -DEXTENSIONS_BACKUP='"/tmp/bs_autostart_test/config/extensions.cfg.backup"' \
	  -DHANDLER_DIR='"/tmp/bs_autostart_test/bin"' \
	  -o build/test_autostart test/test_autostart.c \
	  src/autostart.c src/file_handler_config.c
	./build/test_autostart
	cc $(CFLAGS) -DSTATS_DIR='"/tmp/bs_model_cache"' \
	  -DCOVER_DIR='"/tmp/bs_model_firmware_covers"' \
	  -Isrc -Iqt/third_party -o build/test_stats_model \
	  test/test_stats_model.c src/stats_model.c src/tracker.c src/stats_db.c \
	  build/miniz.o build/sqlite3.o $(TEST_SQLITE_LIBS)
	./build/test_stats_model
	cc $(CFLAGS) -Isrc -o build/test_sha256 \
	  test/test_sha256.c src/sha256.c
	./build/test_sha256
	cc $(CFLAGS) $(TEST_EXPORT_LDFLAGS) -DSTATS_DIR='"/tmp/bs_update_test"' \
	  -DBETTERSTATS_RELEASE_NOTES_VERSION='"v1.3.2"' \
	  -Isrc -Iqt/third_party -o build/test_updater \
	  test/test_updater.c src/updater.c src/sha256.c build/miniz.o build/sqlite3.o \
	  $(TEST_SQLITE_LIBS) $(TEST_DL_LIBS)
	./build/test_updater
	sh test/test_launcher.sh

# ---- Build the app (single ELF, links the device's Qt at runtime) ----
qt:
	docker run --rm -v "$(CURDIR):/src" -w /src $(QT_IMG) bash -c '\
	  cmake -B build-qt -DCMAKE_TOOLCHAIN_FILE=/src/third_party/pocketbook-sdk-qt6/cmake/pocketbook.toolchain.cmake \
	  && cmake --build build-qt -j8'
	@echo "Built build-qt/betterstats-qt-softfp and build-qt/betterstats-inkview-softfp"

# ---- Qt-free InkView build for hard-float PocketBooks (PB1030/RK3566) ----
hardfp:
	docker build -q -t $(HARD_FP_IMG) -f tools/Dockerfile.hardfp .
	mkdir -p build-hardfp
	docker run --rm -v "$(CURDIR):/src" -w /src $(HARD_FP_IMG) sh -c '\
	  arm-linux-gnueabihf-gcc -fPIC -shared -Wl,-soname,libinkview.so \
	    inkview/hardfp_stubs.c -o build-hardfp/libinkview.so \
	  && arm-linux-gnueabihf-gcc $(CFLAGS) -DPLATFORM_FC \
	    -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=1 \
	    -march=armv7-a -mfpu=neon -mfloat-abi=hard \
	    -I$(INKVIEW_INCLUDE) -Isrc -Iqt/third_party $(INKVIEW_SOURCES) \
	    -Lbuild-hardfp -Wl,--no-as-needed -linkview -Wl,--as-needed \
	    -lm -lpthread -ldl -o build-hardfp/betterstats-inkview-hardfp'
	@echo "Built build-hardfp/betterstats-inkview-hardfp"

# ---- Installable bundle: launcher + one atomic release directory ----
package: qt hardfp
	@case "$(PACKAGE_VERSION)" in \
	  [A-Za-z0-9]*) case "$(PACKAGE_VERSION)" in \
	    *[!A-Za-z0-9._-]*|*..*) echo "Invalid PACKAGE_VERSION: $(PACKAGE_VERSION)" >&2; exit 1;; \
	  esac;; \
	  *) echo "Invalid PACKAGE_VERSION: $(PACKAGE_VERSION)" >&2; exit 1;; \
	esac
	rm -rf "$(PACKAGE_ROOT)"
	rm -f "build-package/BetterStats-$(PACKAGE_VERSION).zip"
	mkdir -p "$(PACKAGE_RELEASE)"
	cp packaging/BetterStats.app "$(PACKAGE_ROOT)/applications/BetterStats.app"
	cp build-qt/betterstats-qt-softfp build-qt/betterstats-inkview-softfp \
	  build-hardfp/betterstats-inkview-hardfp "$(PACKAGE_RELEASE)/"
	chmod +x "$(PACKAGE_ROOT)/applications/BetterStats.app" "$(PACKAGE_RELEASE)"/*
	cp packaging/activate-release "$(PACKAGE_ROOT)/applications/betterstats/activate-release"
	chmod +x "$(PACKAGE_ROOT)/applications/betterstats/activate-release"
	printf '%s\n' "$(PACKAGE_VERSION)" > "$(PACKAGE_ROOT)/applications/betterstats/current"
	printf 'version=%s\n' "$(PACKAGE_VERSION)" > "$(PACKAGE_RELEASE)/manifest"
	cd "$(PACKAGE_RELEASE)" && { \
	  set -e; \
	  if command -v sha256sum >/dev/null 2>&1; then H="sha256sum"; else H="shasum -a 256"; fi; \
	  $$H betterstats-qt-softfp betterstats-inkview-softfp betterstats-inkview-hardfp manifest > SHA256SUMS; \
	  printf '%s  BetterStats.app\n' "$$($$H ../../../BetterStats.app | awk '{print $$1}')" > SCRIPTS.SHA256; \
	  printf '%s  activate-release\n' "$$($$H ../../activate-release | awk '{print $$1}')" >> SCRIPTS.SHA256; \
	}
	cp packaging/INSTALL.txt "$(PACKAGE_ROOT)/INSTALL.txt"
	cd "$(PACKAGE_ROOT)" && zip -qr "../BetterStats-$(PACKAGE_VERSION).zip" INSTALL.txt applications
	@echo "Built build-package/BetterStats-$(PACKAGE_VERSION).zip"

# ---- Dev deploy to a USB-mounted reader ----
deploy: package
	cp "$(PACKAGE_ROOT)/applications/BetterStats.app" "$(DEVICE)/applications/BetterStats.app"
	mkdir -p "$(DEVICE)/applications/betterstats/releases"
	cp -R "$(PACKAGE_ROOT)/applications/betterstats/releases/$(PACKAGE_VERSION)" \
	  "$(DEVICE)/applications/betterstats/releases/"
	cp "$(PACKAGE_ROOT)/applications/betterstats/current" \
	  "$(DEVICE)/applications/betterstats/current"
	cp "$(PACKAGE_ROOT)/applications/betterstats/activate-release" \
	  "$(DEVICE)/applications/betterstats/activate-release"
	rm -f "$(DEVICE)/applications/._BetterStats.app"
	sync

# ---- Regenerate the launcher icons (needs Pillow) ----
icons:
	python3 tools/make_icon.py qt/qml

clean:
	rm -rf build build-qt build-hardfp build-package

.PHONY: sdk test qt hardfp package deploy icons clean
