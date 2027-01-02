CC       ?= cc
CFLAGS   ?= -O2 -Wall -Wextra -std=gnu11
BUILD    ?= build
VENDOR_BUILD ?= build
RUN_BUILD = $(if $(filter /%,$(BUILD)),$(BUILD),./$(BUILD))
ASAN_BUILD ?= build-asan

# Cross-compiler image with the on-device Qt 6.8.2 headers and InkView stubs.
QT_IMG   := ghcr.io/fstanis/pocketbook-sdk-qt6-builder@sha256:1878e90fd4c9b8e736cd49b61f79cbd6fba354f6c12686a3a7c35696f2e2eb06
SDK_COMMIT := 754e436c7c24b4e2695154e2efffbf7447b4130e
HARD_FP_IMG := beyondstats-hardfp-builder
INKVIEW_INCLUDE := third_party/pocketbook-sdk-qt6/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local/include
INKVIEW_APP_SOURCES := inkview/main.c src/tracker.c src/stats_db.c src/stats_model.c \
	  src/daemon.c src/lockscreen.c src/paths.c src/file_handler_config.c src/autostart.c src/app_icons.c src/updater.c \
	  src/bs_validate.c
SYSLOG_INKVIEW_APP_SOURCES := syslog/inkview_main.c src/tracker.c src/stats_db.c src/stats_model.c \
	  syslog/daemon.c syslog/telemetry.c src/lockscreen.c src/paths.c src/file_handler_config.c src/autostart.c src/app_icons.c src/updater.c \
	  src/bs_validate.c
PACKAGE_VERSION ?= $(shell cat docs/VERSION 2>/dev/null || echo dev)
PACKAGE_ROOT := build-package/BeyondStats
PACKAGE_RELEASE := $(PACKAGE_ROOT)/applications/beyondstats/releases/$(PACKAGE_VERSION)
# Device mount point for the dev deploy target (override via `make deploy DEVICE=...`).
DEVICE   ?= /Volumes/PB710

UNAME_S := $(shell uname -s 2>/dev/null || echo Linux)
ifeq ($(UNAME_S),Darwin)
TEST_EXPORT_LDFLAGS := -Wl,-export_dynamic
TEST_DL_LIBS :=
TEST_DAEMON_INOTIFY_INC := -Itest/include
else
TEST_EXPORT_LDFLAGS := -rdynamic
TEST_DL_LIBS := -ldl
TEST_DAEMON_INOTIFY_INC :=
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

$(VENDOR_BUILD)/sqlite3.o: vendor/sqlite3.c
	mkdir -p $(VENDOR_BUILD)
	$(CC) -O2 -std=gnu11 -DSQLITE_DQS=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=1 \
	  -c vendor/sqlite3.c -o $@

$(VENDOR_BUILD)/miniz.o: vendor/miniz.c
	mkdir -p $(VENDOR_BUILD)
	$(CC) -O2 -std=gnu11 -c vendor/miniz.c -o $@

$(VENDOR_BUILD)/stb_impl.o: vendor/stb_impl.c vendor/stb_image.h vendor/stb_truetype.h
	mkdir -p $(VENDOR_BUILD)
	$(CC) -O2 -w -std=gnu11 -Ivendor -c vendor/stb_impl.c -o $@

# ---- Host tests: tracker session logic (no device needed) ----
test: $(VENDOR_BUILD)/sqlite3.o $(VENDOR_BUILD)/miniz.o $(VENDOR_BUILD)/stb_impl.o
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Isrc -Ivendor -o $(BUILD)/test_tracker test/test_tracker.c \
	  src/tracker.c src/stats_db.c src/bs_validate.c $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/test_tracker
	$(CC) $(CFLAGS) $(TEST_DAEMON_INOTIFY_INC) -Isrc -Ivendor \
	  -DSTATS_DIR='"/tmp/bs_daemon_test"' \
	  -DPIDFILE='"/tmp/bs_daemon_test/daemon.pid"' \
	  -DLEGACY_PIDFILE='"/tmp/bs_daemon_test/legacy.pid"' \
	  -DUI_ACTIVE_FILE='"/tmp/bs_daemon_test/ui.active"' \
	  -DPROC_ROOT='"/tmp/bs_daemon_test/proc"' \
	  -DGLOBAL_CFG_PATH='"/tmp/bs_daemon_test/global.cfg"' \
	  -DSYSTEM_RESOURCES_DIR='"/tmp/bs_daemon_test/resources"' \
	  -DIV2SH_PATH='"/nonexistent/iv2sh"' \
	  -DFB_DEVICE_PATH='"/nonexistent/fb0"' \
	  -o $(BUILD)/test_daemon test/test_daemon.c src/daemon.c src/lockscreen.c \
	  src/stats_model.c src/stats_db.c src/tracker.c src/paths.c \
	  src/bs_validate.c $(VENDOR_BUILD)/miniz.o $(VENDOR_BUILD)/stb_impl.o \
	  $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/test_daemon
	$(CC) $(CFLAGS) -Isrc -Ivendor \
	  -DSTATS_DIR='"/tmp/bs_lockscreen_test/stats"' \
	  -DCOVER_DIR='"/tmp/bs_lockscreen_test/fw_covers"' \
	  -DGLOBAL_CFG_PATH='"/tmp/bs_lockscreen_test/global.cfg"' \
	  -DSYSTEM_RESOURCES_DIR='"/tmp/bs_lockscreen_test/resources"' \
	  -DPROC_ROOT='"/tmp/bs_lockscreen_test/proc"' \
	  -DIV2SH_PATH='"/nonexistent/iv2sh"' \
	  -DFB_DEVICE_PATH='"/nonexistent/fb0"' \
	  -o $(BUILD)/test_lockscreen test/test_lockscreen.c src/lockscreen.c \
	  src/stats_model.c src/stats_db.c src/tracker.c src/paths.c src/bs_validate.c \
	  $(VENDOR_BUILD)/miniz.o $(VENDOR_BUILD)/stb_impl.o \
	  $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/test_lockscreen
	$(CC) $(CFLAGS) -Isrc -o $(BUILD)/test_file_handler_config \
	  test/test_file_handler_config.c src/file_handler_config.c
	$(RUN_BUILD)/test_file_handler_config
	$(CC) $(CFLAGS) -Isrc \
	  -DSTATS_DIR='"/tmp/bs_autostart_test/stats"' \
	  -DSYSTEM_EXTENSIONS='"/tmp/bs_autostart_test/config/system-extensions.cfg"' \
	  -DUSER_EXTENSIONS='"/tmp/bs_autostart_test/config/extensions.cfg"' \
	  -DEXTENSIONS_BACKUP='"/tmp/bs_autostart_test/config/extensions.cfg.backup"' \
	  -DHANDLER_DIR='"/tmp/bs_autostart_test/bin"' \
	  -o $(BUILD)/test_autostart test/test_autostart.c \
	  src/autostart.c src/paths.c src/file_handler_config.c
	$(RUN_BUILD)/test_autostart
	$(CC) $(CFLAGS) -Isrc -Ivendor -o $(BUILD)/test_validate \
	  test/test_validate.c src/bs_validate.c
	$(RUN_BUILD)/test_validate
	$(CC) $(CFLAGS) -Isrc -Ivendor -o $(BUILD)/test_icons \
	  test/test_icons.c src/app_icons.c $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/test_icons
	$(CC) $(CFLAGS) -Isrc -Ivendor -DSTATS_DIR='"/tmp/bs_model_cache"' \
	  -DCOVER_DIR='"/tmp/bs_model_firmware_covers"' \
	  -o $(BUILD)/test_consistency test/test_consistency.c \
	  src/stats_model.c src/tracker.c src/stats_db.c src/bs_validate.c \
	  $(VENDOR_BUILD)/miniz.o $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/test_consistency
	$(CC) $(CFLAGS) -DSTATS_DIR='"/tmp/bs_model_cache"' \
	  -DCOVER_DIR='"/tmp/bs_model_firmware_covers"' \
	  -Isrc -Ivendor -o $(BUILD)/test_stats_model \
	  test/test_stats_model.c src/stats_model.c src/tracker.c src/stats_db.c \
	  src/bs_validate.c \
	  $(VENDOR_BUILD)/miniz.o $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/test_stats_model
	$(CC) $(CFLAGS) $(TEST_EXPORT_LDFLAGS) -DSTATS_DIR='"/tmp/bs_update_test"' \
	  -Isrc -Ivendor -o $(BUILD)/test_updater \
	  test/test_updater.c src/updater.c src/paths.c src/bs_validate.c $(VENDOR_BUILD)/sqlite3.o \
	  $(TEST_SQLITE_LIBS) $(TEST_DL_LIBS)
	$(RUN_BUILD)/test_updater
	sh test/test_launcher.sh

# Host tests with ASan/UBSan. Project sources are warnings-as-errors; the
# vendored SQLite/miniz objects stay uninstrumented for speed.
test-asan:
	$(MAKE) test BUILD=$(ASAN_BUILD) \
	  CFLAGS="-O1 -g -Wall -Wextra -Werror -std=gnu11 -fsanitize=address,undefined -fno-omit-frame-pointer"

# Short deterministic mutation smoke for validators, config, and cover parsers.
fuzz-smoke: $(VENDOR_BUILD)/sqlite3.o $(VENDOR_BUILD)/miniz.o $(VENDOR_BUILD)/stb_impl.o
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -DBEYONDSTATS_FUZZ_HOOKS -Isrc -Ivendor -o $(BUILD)/fuzz_smoke \
	  test/fuzz/fuzz_smoke.c src/bs_validate.c src/file_handler_config.c \
	  src/stats_model.c src/lockscreen.c src/tracker.c src/stats_db.c src/paths.c \
	  $(VENDOR_BUILD)/miniz.o $(VENDOR_BUILD)/stb_impl.o $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/fuzz_smoke

# Isolated syslog telemetry unit test (normal + ASan/UBSan).
test-syslog: $(VENDOR_BUILD)/sqlite3.o
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -DBEYONDSTATS_SYSLOG=1 -Isrc -Isyslog -Ivendor \
	  -o $(BUILD)/test_telemetry syslog/test_telemetry.c syslog/telemetry.c \
	  $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/test_telemetry
	$(CC) -fsyntax-only $(CFLAGS) -DBEYONDSTATS_SYSLOG=1 -Isrc -Isyslog -Ivendor syslog/daemon.c

# Full local quality gate (tripwires, host tests, ASan/UBSan, fuzz smoke, shell syntax).
check:
	sh tools/check.sh
	sh -n packaging/BeyondStats.app test/test_launcher.sh tools/check.sh tools/check_hardfp_symbols.sh
	@if command -v shellcheck >/dev/null 2>&1; then \
	  shellcheck packaging/BeyondStats.app test/test_launcher.sh tools/check.sh tools/check_hardfp_symbols.sh; \
	else \
	  echo "warning: shellcheck not installed; shell lint skipped (syntax checked via sh -n)" >&2; \
	fi
	$(MAKE) test
	$(MAKE) test-syslog
	$(MAKE) test-asan
	$(MAKE) test-syslog BUILD=$(ASAN_BUILD) \
	  CFLAGS="-O1 -g -Wall -Wextra -Werror -std=gnu11 -fsanitize=address,undefined -fno-omit-frame-pointer"
	$(MAKE) fuzz-smoke
	$(MAKE) fuzz-smoke BUILD=$(ASAN_BUILD) \
	  CFLAGS="-O1 -g -Wall -Wextra -Werror -std=gnu11 -fsanitize=address,undefined -fno-omit-frame-pointer"

# ---- Build the app (single ELF, links the device's Qt at runtime) ----
qt:
	docker run --rm -v "$(CURDIR):/src" -w /src $(QT_IMG) bash -c '\
	  cmake -B build-qt -DCMAKE_TOOLCHAIN_FILE=/src/third_party/pocketbook-sdk-qt6/cmake/pocketbook.toolchain.cmake \
	  && cmake --build build-qt -j8'
	@echo "Built build-qt/beyondstats-qt-softfp and build-qt/beyondstats-inkview-softfp"

# ---- Qt-free InkView build for hard-float PocketBooks (PB1030/RK3566) ----
hardfp:
	sh tools/check_hardfp_symbols.sh
	docker build -q -t $(HARD_FP_IMG) -f tools/Dockerfile.hardfp .
	mkdir -p build-hardfp/vendor
	docker run --rm -v "$(CURDIR):/src" -w /src $(HARD_FP_IMG) sh -c '\
	  set -e; \
	  arm-linux-gnueabihf-gcc -fPIC -shared -Wl,-soname,libinkview.so \
	    inkview/hardfp_stubs.c -o build-hardfp/libinkview.so; \
	  if [ ! -f build-hardfp/vendor/sqlite3.o ] || [ vendor/sqlite3.c -nt build-hardfp/vendor/sqlite3.o ]; then \
	    arm-linux-gnueabihf-gcc -O2 -w -std=gnu11 -DSQLITE_DQS=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=1 \
	      -march=armv7-a -mfpu=neon -mfloat-abi=hard -c vendor/sqlite3.c -o build-hardfp/vendor/sqlite3.o; \
	  fi; \
	  if [ ! -f build-hardfp/vendor/miniz.o ] || [ vendor/miniz.c -nt build-hardfp/vendor/miniz.o ]; then \
	    arm-linux-gnueabihf-gcc -O2 -w -std=gnu11 \
	      -march=armv7-a -mfpu=neon -mfloat-abi=hard -c vendor/miniz.c -o build-hardfp/vendor/miniz.o; \
	  fi; \
	  if [ ! -f build-hardfp/vendor/stb_impl.o ] || [ vendor/stb_impl.c -nt build-hardfp/vendor/stb_impl.o ]; then \
	    arm-linux-gnueabihf-gcc -O2 -w -std=gnu11 -Ivendor \
	      -march=armv7-a -mfpu=neon -mfloat-abi=hard -c vendor/stb_impl.c -o build-hardfp/vendor/stb_impl.o; \
	  fi; \
	  arm-linux-gnueabihf-gcc $(CFLAGS) -Werror -DPLATFORM_FC \
	    -march=armv7-a -mfpu=neon -mfloat-abi=hard \
	    -I$(INKVIEW_INCLUDE) -Isrc -Ivendor $(INKVIEW_APP_SOURCES) \
	    build-hardfp/vendor/sqlite3.o build-hardfp/vendor/miniz.o build-hardfp/vendor/stb_impl.o \
	    -Lbuild-hardfp -Wl,--no-as-needed -linkview -Wl,--as-needed \
	    -lm -lpthread -ldl -o build-hardfp/beyondstats-inkview-hardfp'
	@echo "Built build-hardfp/beyondstats-inkview-hardfp"

# ---- Isolated syslog diagnostic builds (never mixed into live builds) ----
qt-syslog:
	docker run --rm -v "$(CURDIR):/src" -w /src $(QT_IMG) bash -c '\
	  cmake -S syslog -B build-qt-syslog -DCMAKE_TOOLCHAIN_FILE=/src/third_party/pocketbook-sdk-qt6/cmake/pocketbook.toolchain.cmake \
	  && cmake --build build-qt-syslog -j8'
	@echo "Built build-qt-syslog/beyondstats-qt-softfp and build-qt-syslog/beyondstats-inkview-softfp"

hardfp-syslog:
	sh tools/check_hardfp_symbols.sh
	docker build -q -t $(HARD_FP_IMG) -f tools/Dockerfile.hardfp .
	mkdir -p build-hardfp/vendor build-hardfp-syslog
	docker run --rm -v "$(CURDIR):/src" -w /src $(HARD_FP_IMG) sh -c '\
	  set -e; \
	  arm-linux-gnueabihf-gcc -fPIC -shared -Wl,-soname,libinkview.so \
	    inkview/hardfp_stubs.c -o build-hardfp-syslog/libinkview.so; \
	  if [ ! -f build-hardfp/vendor/sqlite3.o ] || [ vendor/sqlite3.c -nt build-hardfp/vendor/sqlite3.o ]; then \
	    arm-linux-gnueabihf-gcc -O2 -w -std=gnu11 -DSQLITE_DQS=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=1 \
	      -march=armv7-a -mfpu=neon -mfloat-abi=hard -c vendor/sqlite3.c -o build-hardfp/vendor/sqlite3.o; \
	  fi; \
	  if [ ! -f build-hardfp/vendor/miniz.o ] || [ vendor/miniz.c -nt build-hardfp/vendor/miniz.o ]; then \
	    arm-linux-gnueabihf-gcc -O2 -w -std=gnu11 \
	      -march=armv7-a -mfpu=neon -mfloat-abi=hard -c vendor/miniz.c -o build-hardfp/vendor/miniz.o; \
	  fi; \
	  if [ ! -f build-hardfp/vendor/stb_impl.o ] || [ vendor/stb_impl.c -nt build-hardfp/vendor/stb_impl.o ]; then \
	    arm-linux-gnueabihf-gcc -O2 -w -std=gnu11 -Ivendor \
	      -march=armv7-a -mfpu=neon -mfloat-abi=hard -c vendor/stb_impl.c -o build-hardfp/vendor/stb_impl.o; \
	  fi; \
	  arm-linux-gnueabihf-gcc $(CFLAGS) -Werror -DPLATFORM_FC -DBEYONDSTATS_SYSLOG=1 \
	    -march=armv7-a -mfpu=neon -mfloat-abi=hard \
	    -I$(INKVIEW_INCLUDE) -Isrc -Isyslog -Ivendor $(SYSLOG_INKVIEW_APP_SOURCES) \
	    build-hardfp/vendor/sqlite3.o build-hardfp/vendor/miniz.o build-hardfp/vendor/stb_impl.o \
	    -Lbuild-hardfp-syslog -Wl,--no-as-needed -linkview -Wl,--as-needed \
	    -lm -lpthread -ldl -o build-hardfp-syslog/beyondstats-inkview-hardfp'
	@echo "Built build-hardfp-syslog/beyondstats-inkview-hardfp"

# ---- Optional containerized QML lint (runs qmllint inside QT_IMG if available) ----
lint-qml:
	docker run --rm -v "$(CURDIR):/src" -w /src $(QT_IMG) bash -c '\
	  QML=$$(command -v qmllint || find /usr /opt -name qmllint 2>/dev/null | head -n 1); \
	  if [ -n "$$QML" ]; then "$$QML" qt/qml/*.qml; else echo "qmllint not present in $(QT_IMG)"; fi'

# ---- Installable bundle: launcher + one atomic release directory ----
package: qt hardfp
	@test -x packaging/BeyondStats.app || { \
	  echo "packaging/BeyondStats.app is missing or not executable" >&2; exit 1; }
	@case "$(PACKAGE_VERSION)" in \
	  [A-Za-z0-9]*) case "$(PACKAGE_VERSION)" in \
	    *[!A-Za-z0-9._-]*|*..*) echo "Invalid PACKAGE_VERSION: $(PACKAGE_VERSION)" >&2; exit 1;; \
	  esac;; \
	  *) echo "Invalid PACKAGE_VERSION: $(PACKAGE_VERSION)" >&2; exit 1;; \
	esac
	rm -rf "$(PACKAGE_ROOT)"
	rm -f "build-package/BeyondStats-$(PACKAGE_VERSION).zip"
	mkdir -p "$(PACKAGE_RELEASE)"
	cp packaging/BeyondStats.app "$(PACKAGE_ROOT)/applications/BeyondStats.app"
	mkdir -p "$(PACKAGE_ROOT)/applications/icons"
	cp qt/qml/beyondstats.bmp qt/qml/beyondstats_f.bmp \
	  "$(PACKAGE_ROOT)/applications/icons/"
	cp build-qt/beyondstats-qt-softfp build-qt/beyondstats-inkview-softfp \
	  build-hardfp/beyondstats-inkview-hardfp "$(PACKAGE_RELEASE)/"
	chmod +x "$(PACKAGE_ROOT)/applications/BeyondStats.app" "$(PACKAGE_RELEASE)"/*
	printf '%s\n' "$(PACKAGE_VERSION)" > "$(PACKAGE_ROOT)/applications/beyondstats/current"
	printf 'version=%s\n' "$(PACKAGE_VERSION)" > "$(PACKAGE_RELEASE)/manifest"
	cd "$(PACKAGE_RELEASE)" && { \
	  set -e; \
	  if command -v sha256sum >/dev/null 2>&1; then H="sha256sum"; else H="shasum -a 256"; fi; \
	  $$H beyondstats-qt-softfp beyondstats-inkview-softfp beyondstats-inkview-hardfp manifest > SHA256SUMS; \
	  printf '%s  BeyondStats.app\n' "$$($$H ../../../BeyondStats.app | awk '{print $$1}')" > SCRIPTS.SHA256; \
	}
	cp packaging/INSTALL.txt "$(PACKAGE_ROOT)/INSTALL.txt"
	cd "$(PACKAGE_ROOT)" && zip -qr "../BeyondStats-$(PACKAGE_VERSION).zip" INSTALL.txt applications
	@echo "Built build-package/BeyondStats-$(PACKAGE_VERSION).zip"

# ---- Dev deploy to a USB-mounted reader ----
deploy: package
	@test -d "$(DEVICE)/applications" || { \
	  echo "Device applications directory not found: $(DEVICE)/applications" >&2; exit 1; }
	cp "$(PACKAGE_ROOT)/applications/BeyondStats.app" "$(DEVICE)/applications/BeyondStats.app"
	mkdir -p "$(DEVICE)/applications/beyondstats/releases"
	mkdir -p "$(DEVICE)/applications/icons"
	cp qt/qml/beyondstats.bmp qt/qml/beyondstats_f.bmp \
	  "$(DEVICE)/applications/icons/"
	cp -R "$(PACKAGE_ROOT)/applications/beyondstats/releases/$(PACKAGE_VERSION)" \
	  "$(DEVICE)/applications/beyondstats/releases/"
	cp "$(PACKAGE_ROOT)/applications/beyondstats/current" \
	  "$(DEVICE)/applications/beyondstats/current"
	rm -f "$(DEVICE)/applications/._BeyondStats.app"
	(cd "$(DEVICE)/applications/beyondstats/releases/$(PACKAGE_VERSION)" && \
	  sha256sum -c SHA256SUMS && \
	  printf '%s  ../../../BeyondStats.app\n' "$$(awk '{print $$1}' SCRIPTS.SHA256)" | sha256sum -c -)
	sync

# ---- Regenerate the launcher icons (needs Pillow) ----
icons:
	python3 tools/make_icon.py qt/qml src/app_icons_data.h

clean:
	rm -rf build build-asan build-qt build-qt-syslog build-hardfp build-hardfp-syslog build-package

.PHONY: sdk test test-syslog test-asan fuzz-smoke check qt qt-syslog hardfp hardfp-syslog lint-qml package deploy icons clean
