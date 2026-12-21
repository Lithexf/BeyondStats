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
    # Crash-loop guard: two Qt starts that never reach the ready marker within
    # five minutes send the next launch straight to InkView. A successful Qt
    # start clears the counter, and the five-minute window lets it retry later.
    guard_file="$stats_dir/qt-not-ready"
    now=${BETTERSTATS_NOW:-$(date +%s 2>/dev/null || printf '0')}
    failures=0
    last_failure=0
    if [ -f "$guard_file" ]; then
        read -r failures last_failure < "$guard_file" 2>/dev/null || {
            failures=0
            last_failure=0
        }
    fi
    case "$now" in ''|*[!0-9]*) now=0 ;; esac
    case "$failures" in ''|*[!0-9]*) failures=0 ;; esac
    case "$last_failure" in ''|*[!0-9]*) last_failure=0 ;; esac
    skip_qt=0
    if [ "$failures" -ge 2 ] && [ "$now" -gt 0 ] && [ "$last_failure" -gt 0 ] \
        && [ "$now" -ge "$last_failure" ] \
        && [ $((now - last_failure)) -le 300 ]; then
        skip_qt=1
    fi

    if [ "$skip_qt" -eq 1 ]; then
        exec "$inkview_bin" "$@"
    fi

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
        rm -f "$guard_file"
        rm -rf "$ready_dir"
        trap - EXIT HUP INT TERM
        exit "$qt_status"
    fi
    if [ "$now" -gt 0 ] && [ "$last_failure" -gt 0 ] \
        && [ "$now" -ge "$last_failure" ] \
        && [ $((now - last_failure)) -le 300 ]; then
        failures=$((failures + 1))
    else
        failures=1
    fi
    (printf '%s %s\n' "$failures" "$now" > "$guard_file") 2>/dev/null || :
    rm -rf "$ready_dir"
    trap - EXIT HUP INT TERM
fi

exec "$inkview_bin" "$@"
