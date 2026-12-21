cmake_minimum_required(VERSION 3.21)
project(betterstats CXX C)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" BETTERSTATS_VERSION LIMIT_COUNT 1)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-Wall -Wextra)
endif()

add_subdirectory(third_party/pocketbook-sdk-qt6)

pocketbook_add_app(BetterStats
  SOURCES
    qt/src/main.cpp
    qt/src/inkview_bridge.cpp
    qt/src/stats_bridge.cpp
    qt/src/installer.cpp
    src/tracker.c
    src/stats_db.c
    src/stats_model.c
    src/daemon.c
    src/paths.c
    src/file_handler_config.c
    src/autostart.c
    src/app_icons.c
    src/updater.c
    src/sha256.c
    src/bs_log.c
    src/bs_validate.c
    src/bs_time.c
    vendor/sqlite3.c
    vendor/miniz.c
  QRC qt/qml/betterstats.qrc
)

set_target_properties(BetterStats PROPERTIES
  OUTPUT_NAME "betterstats-qt-softfp"
  SUFFIX ""
)

target_include_directories(BetterStats PRIVATE vendor src qt/src)
target_compile_definitions(BetterStats PRIVATE
  SQLITE_DQS=0 SQLITE_OMIT_LOAD_EXTENSION SQLITE_THREADSAFE=1
  BETTERSTATS_RELEASE_NOTES_VERSION="v1.3.2")
target_link_libraries(BetterStats PRIVATE m pthread dl)

# Qt-free fallback and daemon. The default builder produces the classic
# PocketBook softfp ABI; the hardfp target builds the same source list separately.
add_executable(BetterStatsInkView
  inkview/main.c
  src/tracker.c
  src/stats_db.c
  src/stats_model.c
  src/daemon.c
  src/paths.c
  src/file_handler_config.c
  src/autostart.c
  src/app_icons.c
  src/updater.c
  src/sha256.c
  src/bs_log.c
  src/bs_validate.c
  src/bs_time.c
  vendor/sqlite3.c
  vendor/miniz.c
)
set_target_properties(BetterStatsInkView PROPERTIES
  OUTPUT_NAME "betterstats-inkview-softfp"
  SUFFIX ""
)
target_include_directories(BetterStatsInkView PRIVATE vendor src)
target_compile_definitions(BetterStatsInkView PRIVATE
  SQLITE_DQS=0 SQLITE_OMIT_LOAD_EXTENSION SQLITE_THREADSAFE=1
  BETTERSTATS_RELEASE_NOTES_VERSION="v1.3.2")
target_link_libraries(BetterStatsInkView PRIVATE PocketBook::InkView m pthread dl)

# Keep warnings actionable: third-party amalgamations are not project code.
set_source_files_properties(vendor/sqlite3.c vendor/miniz.c
  PROPERTIES COMPILE_OPTIONS "-w")
