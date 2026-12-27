# PB619 On-Device Telemetry Log Archive (`syslog/device_logs/`)

This folder archives every PocketBook PB619 diagnostic log run collected with the isolated `syslog/` build so regressions, battery drain, deep sleep, and reading-time accuracy can be tracked and compared across releases.

*(Strictly isolated under `syslog/` — never compiled into the main non-telemetry build and excluded from `docs/repomix-output.xml`.)*

## Test Run Comparison (PB619)

| Run | Date | Build | Span | Overnight Deep Sleep | Overnight Drain | Daemon CPU | Reading Time Recorded vs. Actual | Bugs Found & Fixed | Log File |
|---|---|---|---|---|---|---|---|---|---|
| **Run 1** | 2026-12-25 | `f103-syslog` | ~3 h | ~98–99.6% | 0% (20 m locked) | 560 ms | **3 min** vs ~30 min | `eink-reader.app` buffers page turns in RAM until exit → added `/proc/<pid>/stat` CPU-tick sampling on suspend-frozen `CLOCK_MONOTONIC` (`3a0ad40`) | [`run-01_2026-12-25_pb619_f103.log`](run-01_2026-12-25_pb619_f103.log) |
| **Run 2** | 2026-12-25 → 12-26 | `f108-syslog` | 16.66 h | **99.94%** (14.8 h locked) | **0.34%/hr** (5% / 14.8 h) | 200 ms overnight / 1.64 s total | **12.3 min** vs ~43 min active | (1) `eink-reader` uses ~1 jiffy/turn (threshold `2` too high); (2) `session_broken` `>= 30 s` guard swallowed 35–55 s page turns; (3) confirmed `/tmp/lock` is always present (not screen-lock) → fixed in `20564c9` / `b2cd5c7` | [`run-02_2026-12-26_pb619_f108.log`](run-02_2026-12-26_pb619_f108.log) |
| **Run 3** | 2026-12-26 → 12-27 | `f112-syslog` | 24.60 h | **99.96%** (10.8 h locked) | **0.37%/hr** (4% / 10.8 h) | 160 ms overnight / 3.67 s total | **81.8 min** vs ~90 min (**99.9%** on 45-min sitting: 2704/2706 s) | (1) Two `1 s` overnight RTC housekeeping blips (`02:28`, `06:24`); (2) stale-restart midnight row stretch (`09:57`) → fixed via `wake_anchor` & `tracker_note_activity()` gap guard (`5a24ba9` / `b22960e`) | [`run-03_2026-12-27_pb619_f112.log`](run-03_2026-12-27_pb619_f112.log) |
| **Run 4** | *(in progress)* | `f116-syslog` | — | — | — | — | — | Deployed to PB619 on 2026-12-27 to verify zero overnight RTC blips and clean restarts. | *(pending)* |

## Future Runs

Before replacing an installed syslog build on the reader, copy the raw JSONL directly into this folder as:

```text
syslog/device_logs/run-XX_YYYY-MM-DD_pb619_fNNN_syslog.jsonl
```
