#!/bin/sh
set -eu

tmp=$(mktemp -d "${TMPDIR:-/tmp}/beyondstats-launcher.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
release="$tmp/applications/beyondstats/releases/v1"
calls="$tmp/calls"
mkdir -p "$release" "$tmp/system/pbreadstats"
printf 'legacy-db\n' > "$tmp/system/pbreadstats/betterstats.db"
printf 'legacy-wal\n' > "$tmp/system/pbreadstats/betterstats.db-wal"
printf 'v1\n' > "$tmp/applications/beyondstats/current"
cp packaging/BeyondStats.app "$tmp/applications/BeyondStats.app"
chmod +x "$tmp/applications/BeyondStats.app"

for name in beyondstats-inkview-softfp beyondstats-inkview-hardfp; do
    label=${name##*-}
    sed "s/@LABEL@/$label/" > "$release/$name" <<'SCRIPT'
#!/bin/sh
printf '%s:%s\n' '@LABEL@' "${1:-}" >> "$BEYONDSTATS_TEST_CALLS"
SCRIPT
    chmod +x "$release/$name"
done
cat > "$release/beyondstats-qt-softfp" <<'SCRIPT'
#!/bin/sh
printf 'qt\n' >> "$BEYONDSTATS_TEST_CALLS"
if [ "${BEYONDSTATS_QT_TEST:-fail}" = ready ]; then
    : > "$BEYONDSTATS_READY_FILE"
    exit 0
fi
exit 127
SCRIPT
chmod +x "$release/beyondstats-qt-softfp"
printf 'version=v1\n' > "$release/manifest"
cp packaging/activate-release "$tmp/applications/beyondstats/activate-release"
chmod +x "$tmp/applications/beyondstats/activate-release"
BEYONDSTATS_BASE="$tmp/applications/beyondstats" \
    sh "$tmp/applications/beyondstats/activate-release" v1 >/dev/null
if BEYONDSTATS_BASE="$tmp/applications/beyondstats" \
    sh "$tmp/applications/beyondstats/activate-release" ../escape >/dev/null 2>&1; then
    echo "invalid release was activated" >&2
    exit 1
fi
if BEYONDSTATS_BASE="$tmp/applications/beyondstats" \
    sh "$tmp/applications/beyondstats/activate-release" .. >/dev/null 2>&1; then
    echo "dot release was activated" >&2
    exit 1
fi
for bad_name in -v1 _v1 v1..2; do
    if BEYONDSTATS_BASE="$tmp/applications/beyondstats" \
        sh "$tmp/applications/beyondstats/activate-release" "$bad_name" >/dev/null 2>&1; then
        echo "unsafe release name was activated: $bad_name" >&2
        exit 1
    fi
done
# Reject a directory posing as an executable release binary
bad_dir_rel="$tmp/applications/beyondstats/releases/vbad"
mkdir -p "$bad_dir_rel/beyondstats-qt-softfp"
cp "$release/beyondstats-inkview-softfp" "$release/beyondstats-inkview-hardfp" "$bad_dir_rel/"
printf 'version=vbad\n' > "$bad_dir_rel/manifest"
if BEYONDSTATS_BASE="$tmp/applications/beyondstats" \
    sh "$tmp/applications/beyondstats/activate-release" vbad >/dev/null 2>&1; then
    echo "directory binary was activated" >&2
    exit 1
fi
rm -rf "$bad_dir_rel"
printf 'version=v2\n' > "$release/manifest"
if BEYONDSTATS_BASE="$tmp/applications/beyondstats" \
    sh "$tmp/applications/beyondstats/activate-release" v1 >/dev/null 2>&1; then
    echo "mismatched manifest was activated" >&2
    exit 1
fi
printf 'version=v1\n' > "$release/manifest"

run_launcher() {
    status=0
    BEYONDSTATS_INSTALL_ROOT="$tmp" BEYONDSTATS_TEST_CALLS="$calls" \
        sh "$tmp/applications/BeyondStats.app" "$@" || status=$?
    sleep 1
    return "$status"
}

: > "$calls"
BEYONDSTATS_QT_TEST=ready run_launcher
grep -q '^qt$' "$calls"
grep -q '^softfp:$' "$calls" && { echo "unexpected softfp fallback" >&2; exit 1; }
[ -f "$tmp/system/beyondstats/beyondstats.db" ]
[ ! -e "$tmp/system/pbreadstats" ]
grep -q '^legacy-db$' "$tmp/system/beyondstats/beyondstats.db"

: > "$calls"
BEYONDSTATS_QT_TEST=fail run_launcher
grep -q '^qt$' "$calls"
grep -q '^softfp:$' "$calls"

: > "$calls"
mkdir -p "$tmp/loaders/lib"
: > "$tmp/loaders/lib/ld-linux-armhf.so.3"
BEYONDSTATS_ABI=auto BEYONDSTATS_LOADER_ROOT="$tmp/loaders" run_launcher
grep -q '^hardfp:$' "$calls"
grep -q '^qt$' "$calls" && { echo "Qt ran on hardfp" >&2; exit 1; }

: > "$calls"
BEYONDSTATS_ABI=hardfp run_launcher --daemon
grep -q '^hardfp:--daemon$' "$calls"

# Verify app.log rotation at >= 256 KiB
dd if=/dev/zero of="$tmp/system/beyondstats/app.log" bs=1024 count=260 2>/dev/null
BEYONDSTATS_QT_TEST=ready run_launcher
[ -f "$tmp/system/beyondstats/app.log.old" ]
[ ! -f "$tmp/system/beyondstats/app.log" ]

printf '../escape\n' > "$tmp/applications/beyondstats/current"
if run_launcher; then
    echo "invalid release pointer was accepted" >&2
    exit 1
fi

printf '..\n' > "$tmp/applications/beyondstats/current"
if run_launcher; then
    echo "dot release pointer was accepted" >&2
    exit 1
fi

# Crash-loop guard: two failed Qt starts within five minutes skip Qt on the
# next launch; a successful Qt start after the window clears the counter.
printf 'v1\n' > "$tmp/applications/beyondstats/current"
rm -f "$tmp/system/beyondstats/qt-not-ready"
: > "$calls"
BEYONDSTATS_QT_TEST=fail BEYONDSTATS_NOW=1000 run_launcher
grep -q '^qt$' "$calls"
grep -q '^softfp:$' "$calls"
[ -f "$tmp/system/beyondstats/qt-not-ready" ]

: > "$calls"
BEYONDSTATS_QT_TEST=fail BEYONDSTATS_NOW=1100 run_launcher
grep -q '^qt$' "$calls"
grep -q '^softfp:$' "$calls"
[ "$(cat "$tmp/system/beyondstats/qt-not-ready")" = "2 1100" ]

: > "$calls"
BEYONDSTATS_QT_TEST=fail BEYONDSTATS_NOW=1200 run_launcher
grep -q '^qt$' "$calls" && { echo "Qt did not skip during crash-loop guard" >&2; exit 1; }
grep -q '^softfp:$' "$calls"

: > "$calls"
BEYONDSTATS_QT_TEST=ready BEYONDSTATS_NOW=2001 run_launcher
grep -q '^qt$' "$calls"
grep -q '^softfp:$' "$calls" && { echo "unexpected softfp fallback after recovery" >&2; exit 1; }
[ ! -f "$tmp/system/beyondstats/qt-not-ready" ]

: > "$calls"
BEYONDSTATS_QT_TEST=fail BEYONDSTATS_NOW=2100 run_launcher
grep -q '^qt$' "$calls"

# Interrupted first launch left an empty new directory: recover the legacy DB,
# its WAL/SHM files, and cover cache without overwriting existing BeyondStats DBs.
rm -rf "$tmp/system/beyondstats" "$tmp/system/pbreadstats"
mkdir -p "$tmp/system/beyondstats" "$tmp/system/pbreadstats/covers"
printf 'legacy-db\n' > "$tmp/system/pbreadstats/betterstats.db"
printf 'legacy-wal\n' > "$tmp/system/pbreadstats/betterstats.db-wal"
printf 'legacy-shm\n' > "$tmp/system/pbreadstats/betterstats.db-shm"
printf 'cover-bytes\n' > "$tmp/system/pbreadstats/covers/abc.png"
: > "$calls"
BEYONDSTATS_QT_TEST=ready run_launcher
grep -q '^legacy-db$' "$tmp/system/beyondstats/beyondstats.db"
test -f "$tmp/system/beyondstats/beyondstats.db-wal"
test -f "$tmp/system/beyondstats/beyondstats.db-shm"
test -f "$tmp/system/beyondstats/covers/abc.png"
test ! -e "$tmp/system/pbreadstats/betterstats.db"

# Existing beyondstats.db (TRUNCATE mode, no -wal/-shm) must NEVER inherit
# orphaned legacy betterstats.db-wal/-shm sidecars.
rm -rf "$tmp/system/beyondstats" "$tmp/system/pbreadstats"
mkdir -p "$tmp/system/beyondstats" "$tmp/system/pbreadstats"
printf 'new-db\n' > "$tmp/system/beyondstats/beyondstats.db"
printf 'stale-legacy-db\n' > "$tmp/system/pbreadstats/betterstats.db"
printf 'stale-legacy-wal\n' > "$tmp/system/pbreadstats/betterstats.db-wal"
printf 'stale-legacy-shm\n' > "$tmp/system/pbreadstats/betterstats.db-shm"
: > "$calls"
BEYONDSTATS_QT_TEST=ready run_launcher
grep -q '^new-db$' "$tmp/system/beyondstats/beyondstats.db"
test ! -e "$tmp/system/beyondstats/beyondstats.db-wal"
test ! -e "$tmp/system/beyondstats/beyondstats.db-shm"

# Fresh install with failing Qt creates $stats_dir and records crash-loop guard.
rm -rf "$tmp/system/beyondstats" "$tmp/system/pbreadstats"
: > "$calls"
BEYONDSTATS_QT_TEST=fail BEYONDSTATS_NOW=3000 run_launcher
test -f "$tmp/system/beyondstats/qt-not-ready"
[ "$(cat "$tmp/system/beyondstats/qt-not-ready")" = "1 3000" ]

echo "all launcher tests ok"
