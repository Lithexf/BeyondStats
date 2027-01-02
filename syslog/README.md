# BeyondStats — Isolated Diagnostic Syslog Variant (`syslog/`)

This folder holds the **completely separate** diagnostic/telemetry logging build of BeyondStats, isolated from the main non-telemetry codebase (`src/`, `qt/`, `inkview/`).

The compiled, ready-to-install PocketBook bundle lives in [`../to_install/to_syslog/`](../to_install/to_syslog/) (`BeyondStats-f216-syslog.zip`, SHA-256 `f0975f07322e04f7804e4dd66f378565c25492ad7559dd29da6fa9ccfcc69dc6`).

## Contents

- `telemetry.{h,c}` — JSONL logger (`/sys/class/power_supply/*`, `/proc/meminfo`, `/proc/self/{status,stat}`, `/proc/loadavg`, `CLOCK_BOOTTIME` vs `CLOCK_MONOTONIC`, 2 MiB rotation).
- `daemon.c`, `stats_bridge.cpp`, `inkview_main.c` — instrumented counterparts compiled instead of the clean originals only for this variant.
- `CMakeLists.txt` — standalone softfp Qt + InkView build referencing untouched shared modules from `../src/`, `../qt/`, and `../vendor/`.
- `test_telemetry.c` — unit test verifying JSON escaping, system snapshot parsing, and SQLite `json_valid()` compliance.
- `device_logs/` — archived PB619 on-device logs and cross-run comparison table ([`device_logs/README.md`](device_logs/README.md)).

## Where logs are written on the PocketBook

When you install the bundle from `to_install/to_syslog/` into your reader's `applications/` folder, structured JSON Lines logs are written directly inside the app's install folder:

```text
applications/beyondstats/logs/syslog.jsonl
```

(Auto-rotates to `syslog.jsonl.old` at 2 MiB so it can never fill storage.)

## What each JSONL line records

Every event line is a single valid JSON object (safe to inspect with any AI agent, Python, or `jq`) containing:
- **Timestamps & clocks:** `ts` (local ISO-8601), `epoch`, `boot_s` (`CLOCK_BOOTTIME`), `mono_s` (`CLOCK_MONOTONIC`), `pid`, `src` (`daemon` | `qt` | `inkview`), `event`.
- **System snapshot (`sys`):** `battery_pct`, `battery_status`, `battery_mv`, `battery_temp_c`, `ram_total_kb`, `ram_used_kb`, `ram_used_pct`, `proc_rss_kb` (our process RAM), `proc_cpu_ms` (cumulative CPU ms consumed by our process), `load_1m`.
- **Event payload (`data`):**
  - `daemon_start` / `daemon_stop` — configuration and total reading presence.
  - `env_probe` — safe directory listing of `/tmp` and `/sys/class/power_supply` on startup and after first deep-sleep wake (helps spot hardware lock/cover paths).
  - `wakeup` — wake `reason` (`inotify_db`, `pidfd_exit`, `timeout`, `signal`), exact `trigger_file`, suppressed `ignored_inotify` (`-shm`) count, `waited_boot_sec`, `awake_sec`, `suspended_sec`, `suspend_detected`, `battery_before_pct`, `battery_after_pct`, `battery_delta_pct`, plus `tmp_lock` (`/tmp/lock` presence check) and `reader_cpu_jiffies` / `reader_cpu_delta`.
  - `unlock_or_wake_from_suspend` — logged on any deep sleep `>= 30 s`, including computed `drain_pct_per_hr` and `tmp_lock`.
  - `book_open` / `page_turn` / `buffered_activity` / `session_resume_after_lock` / `session_resume_buffered` — book ID, title, `cpage`/`npage`, `gap_sec`, `credited_sec`, `present_total_sec`, `reader_pid`, `pidfd_active`, `reader_cpu_delta`.
  - `session_break_idle_lock` — triggered after 5 minutes of no page turns or reader CPU activity (`idle_gap_sec`, `entering_infinite_sleep`, `tmp_lock`).
  - `book_close` — final flush and drop into infinite sleep.
  - `ui_launch` / `ui_state` (`active` vs `background`, timers paused/resumed) / `ui_update_check` / `ui_exit`.

No background polling timer is added for logging — events are written strictly on real wakeups/transitions so the logger itself does not cause battery drain.
