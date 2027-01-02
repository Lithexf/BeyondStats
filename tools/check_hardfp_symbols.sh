#!/bin/sh
# Every #pragma weak symbol used by InkView must exist in the hardfp link stub,
# otherwise the hardfp binary either fails to link or misses optional entry points.
set -eu

cd "$(dirname "$0")/.."
fail=0
symbols=$(sed -n 's/^#pragma[[:space:]][[:space:]]*weak[[:space:]][[:space:]]*\([A-Za-z_][A-Za-z0-9_]*\).*/\1/p' inkview/*.c syslog/inkview_main.c | sort -u)
for symbol in $symbols; do
    if ! grep -q "^STUB($symbol)\$" inkview/hardfp_stubs.c; then
        printf 'missing hardfp stub: %s\n' "$symbol" >&2
        fail=1
    fi
done

if [ "$fail" -ne 0 ]; then
    exit 1
fi
printf 'hardfp weak-symbol stubs are complete\n'
