cmake_minimum_required(VERSION 3.21)
project(beyondstats_syslog CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-Wall -Wextra)
endif()

get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
add_subdirectory("${ROOT}/third_party/pocketbook-sdk-qt6" "${CMAKE_CURRENT_BINARY_DIR}/pb_sdk")

pocketbook_add_app(BeyondStats
  SOURCES
    "${ROOT}/qt/src/main.cpp"
    "${ROOT}/qt/src/inkview_bridge.cpp"
    "${ROOT}/qt/src/stats_bridge.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/stats_bridge.cpp"
    "${ROOT}/qt/src/installer.cpp"
    "${ROOT}/src/tracker.c"
    "${ROOT}/src/stats_db.c"
    "${ROOT}/src/stats_model.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/daemon.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/telemetry.c"
    "${ROOT}/src/lockscreen.c"
    "${ROOT}/src/paths.c"
    "${ROOT}/src/file_handler_config.c"
    "${ROOT}/src/autostart.c"
    "${ROOT}/src/app_icons.c"
    "${ROOT}/src/updater.c"
    "${ROOT}/src/bs_validate.c"
    "${ROOT}/vendor/sqlite3.c"
    "${ROOT}/vendor/miniz.c"
    "${ROOT}/vendor/stb_impl.c"
  QRC "${ROOT}/qt/qml/beyondstats.qrc"
)

set_target_properties(BeyondStats PROPERTIES
  OUTPUT_NAME "beyondstats-qt-softfp"
  SUFFIX ""
)

target_include_directories(BeyondStats PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${ROOT}/vendor"
  "${ROOT}/src"
  "${ROOT}/qt/src"
)
target_compile_definitions(BeyondStats PRIVATE
  BEYONDSTATS_SYSLOG=1
  SQLITE_DQS=0 SQLITE_OMIT_LOAD_EXTENSION SQLITE_THREADSAFE=1
)
target_link_libraries(BeyondStats PRIVATE m pthread dl)

add_executable(BeyondStatsInkView
  "${CMAKE_CURRENT_SOURCE_DIR}/inkview_main.c"
  "${ROOT}/src/tracker.c"
  "${ROOT}/src/stats_db.c"
  "${ROOT}/src/stats_model.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/daemon.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/telemetry.c"
  "${ROOT}/src/lockscreen.c"
  "${ROOT}/src/paths.c"
  "${ROOT}/src/file_handler_config.c"
  "${ROOT}/src/autostart.c"
  "${ROOT}/src/app_icons.c"
  "${ROOT}/src/updater.c"
  "${ROOT}/src/bs_validate.c"
  "${ROOT}/vendor/sqlite3.c"
  "${ROOT}/vendor/miniz.c"
  "${ROOT}/vendor/stb_impl.c"
)
set_target_properties(BeyondStatsInkView PROPERTIES
  OUTPUT_NAME "beyondstats-inkview-softfp"
  SUFFIX ""
)
target_include_directories(BeyondStatsInkView PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${ROOT}/vendor"
  "${ROOT}/src"
)
target_compile_definitions(BeyondStatsInkView PRIVATE
  BEYONDSTATS_SYSLOG=1
  SQLITE_DQS=0 SQLITE_OMIT_LOAD_EXTENSION SQLITE_THREADSAFE=1
)
target_link_libraries(BeyondStatsInkView PRIVATE PocketBook::InkView m pthread dl)

set_source_files_properties("${ROOT}/vendor/sqlite3.c" "${ROOT}/vendor/miniz.c" "${ROOT}/vendor/stb_impl.c"
  PROPERTIES COMPILE_OPTIONS "-w")
