#!/bin/sh
# Regression tripwires for defects that previously escaped review.
set -eu

cd "$(dirname "$0")/.."
fail=0
cr=$(printf '\r')

fail_if_found() {
    label=$1
    shift
    if "$@"; then
        printf 'TRIPWIRE FAILED: %s\n' "$label" >&2
        fail=1
    else
        printf 'tripwire ok: %s\n' "$label"
    fi
}

# Only runtime/build inputs matter here. Documentation legitimately links to
# the upstream repository (README credits) and must not trip the OTA check.
fail_if_found "upstream OTA URL returned" \
    grep -R -I -q -n 'nikljuel/better-stats' src test qt inkview syslog/daemon.c syslog/inkview_main.c syslog/stats_bridge.cpp packaging Makefile CMakeLists.txt syslog/CMakeLists.txt
fail_if_found "processEvents in Qt stats bridge" \
    grep -q -n 'processEvents(' qt/src/stats_bridge.cpp syslog/stats_bridge.cpp
fail_if_found "truncating QIODevice in Qt installer" \
    grep -q -n 'QIODevice::Truncate' qt/src/installer.cpp
fail_if_found "reading presence clock excludes suspend (needs CLOCK_BOOTTIME)" \
    sh -c '! grep -q "clock_gettime(CLOCK_BOOTTIME" src/daemon.c || ! grep -q "clock_gettime(CLOCK_BOOTTIME" src/lockscreen.c || ! grep -q "clock_gettime(CLOCK_BOOTTIME" syslog/daemon.c'
fail_if_found "content-height SetClip regression" \
    grep -q -n 'SetClip(0, 0, app.width, app.content_height)' inkview/main.c syslog/inkview_main.c
fail_if_found "test -x without regular-file guard" \
    sh -c 'grep -n "\\[[[:space:]]*-x[[:space:]]" packaging/BeyondStats.app test/*.sh tools/*.sh | grep -v "\\[ -f " | grep -q .'
fail_if_found "legacy Better-Stats-Handler branding in UI/core" \
    grep -R -I -q -n 'Better-Stats-Handler' src qt inkview syslog/daemon.c syslog/inkview_main.c syslog/stats_bridge.cpp
fail_if_found "removed Wi-Fi OTA install/restart/disconnect path returned" \
    grep -R -I -q -n -E 'bs_update_install|bs_update_restart|NetDisconnect|bs_update_release_notes' src qt inkview syslog/daemon.c syslog/inkview_main.c syslog/stats_bridge.cpp
fail_if_found "telemetry leaked into production build sources" \
    grep -R -I -q -n -E 'BEYONDSTATS_SYSLOG|telemetry\.h|bs_telemetry_' src qt inkview CMakeLists.txt

if LC_ALL=C grep -l "$cr" packaging/BeyondStats.app test/*.sh tools/*.sh >/dev/null 2>&1; then
    printf 'TRIPWIRE FAILED: CRLF in shipped scripts\n' >&2
    fail=1
else
    printf 'tripwire ok: shipped scripts use LF\n'
fi

# Heuristic only: sqlite3_column_text() may legally be passed after a NULL guard,
# so report direct uses for manual review without failing the build.
uses=$(grep -R -I -n -E 'strcmp\([^;]*sqlite3_column_text|strlen\([^;]*sqlite3_column_text|strrchr\([^;]*sqlite3_column_text' --include='*.c' src inkview qt 2>/dev/null || true)
if [ -n "$uses" ]; then
    printf 'tripwire warning: review direct sqlite3_column_text() uses:\n%s\n' "$uses" >&2
fi

if ! sh tools/check_hardfp_symbols.sh; then
    fail=1
fi

if [ "$fail" -ne 0 ]; then
    exit 1
fi
printf 'all regression tripwires passed\n'
