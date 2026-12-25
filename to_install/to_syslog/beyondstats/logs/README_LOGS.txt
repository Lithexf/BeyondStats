BeyondStats Diagnostic Syslog Folder
====================================

When running the BeyondStats diagnostic syslog build on your PocketBook,
structured JSON Lines telemetry is written automatically to:

    applications/beyondstats/logs/syslog.jsonl

(Rotates automatically to syslog.jsonl.old at 2 MiB.)

Each line is a valid JSON object recording timestamps (wall clock,
CLOCK_BOOTTIME, CLOCK_MONOTONIC), battery %, voltage, status, RAM %,
daemon RSS/CPU ms, wakeup reasons, suppressed -shm events, kernel
deep-sleep duration, battery delta on unlock/wake, reading sessions,
and 5-minute idle/lock breaks.

After testing (e.g., reading + leaving the reader locked overnight),
connect via USB and copy syslog.jsonl for analysis.
