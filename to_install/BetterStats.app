#!/bin/sh
set -eu

root=${BETTERSTATS_INSTALL_ROOT:-/mnt/ext1}
base="$root/applications/betterstats"
abi=${BETTERSTATS_ABI:-auto}
loader_root=${BETTERSTATS_LOADER_ROOT:-/}
stats_dir="$root/system/pbreadstats"

version=
if [ -f "$base/current" ]; then
    version=$(sed -n '1p' "$base/current" 2>/dev/null | tr -d '\r') || version=
fi

case "$version" in
    [A-Za-z0-9]*)
        case "$version" in
            *[!A-Za-z0-9._-]*|*..*) version= ;;
        esac
        ;;
    *)
        version=
        ;;
esac

if [ -z "$version" ]; then
    echo "Better Stats: invalid or missing release pointer" >&2
    exit 1
fi

release="$base/releases/$version"
if [ ! -d "$release" ]; then
    echo "Better Stats: release directory not found: $version" >&2
    exit 1
fi

if [ "$abi" = "auto" ]; then
    if [ "$loader_root" = "/" ]; then
        loader_path="/lib/ld-linux-armhf.so.3"
    else
        loader_path="${loader_root%/}/lib/ld-linux-armhf.so.3"
    fi
    if [ -e "$loader_path" ]; then
        abi=hardfp
    else
        abi=softfp
    fi
fi

case "$abi" in
    hardfp|softfp) ;;
    *)
        echo "Better Stats: unsupported ABI: $abi" >&2
        exit 1
        ;;
esac

inkview_bin="$release/betterstats-inkview-$abi"
qt_bin="$release/betterstats-qt-softfp"

case "${1:-}" in
    --daemon|--prepare)
        exec "$inkview_bin" "$@"
        ;;
esac

# Rotate app.log at 256 KiB before starting UI / background daemon.
log_file="$stats_dir/app.log"
if [ -f "$log_file" ]; then
    log_size=$(wc -c < "$log_file" 2>/dev/null | tr -d '[:space:]') || log_size=0
    case "$log_size" in
        ''|*[!0-9]*) log_size=0 ;;
    esac
    if [ "$log_size" -ge 262144 ]; then
        mv -f "$log_file" "$log_file.old" 2>/dev/null || :
    fi
fi

"$inkview_bin" --daemon </dev/null >/dev/null 2>&1 &
"$inkview_bin" --prepare >/dev/null 2>&1 || :

if [ "$abi" = "hardfp" ]; then
    exec "$inkview_bin" "$@"
fi

if [ -f "$qt_bin" ] && [ -x "$qt_bin" ]; then
    ready_dir=$(mktemp -d "${TMPDIR:-/tmp}/betterstats-ready.XXXXXX" 2>/dev/null) || {
        ready_dir="${TMPDIR:-/tmp}/betterstats-ready.$$"
        mkdir -p "$ready_dir"
    }
    ready_file="$ready_dir/ready"
    rm -f "$ready_file"
    trap 'rm -rf "$ready_dir"' EXIT HUP INT TERM

    qt_status=0
    BETTERSTATS_READY_FILE="$ready_file" "$qt_bin" "$@" || qt_status=$?
    if [ -e "$ready_file" ]; then
        rm -rf "$ready_dir"
        trap - EXIT HUP INT TERM
        exit "$qt_status"
    fi
    rm -rf "$ready_dir"
    trap - EXIT HUP INT TERM
fi

exec "$inkview_bin" "$@"
