# PB619 On-Device Telemetry Log Archive (`syslog/device_logs/`)

This folder archives every PocketBook PB619 diagnostic log run collected with the isolated `syslog/` build so regressions, battery drain, deep sleep, and reading-time accuracy can be tracked and compared across releases.

*(Strictly isolated under `syslog/` — never compiled into the main non-telemetry build and excluded from `docs/repomix-output.xml`.)*

## Test Run Comparison (PB619)

| Run | Date | Build | Span | Overnight Deep Sleep | Overnight Drain | Daemon CPU | Reading Time Recorded vs. Actual | Bugs Found & Fixed | Log File |
|---|---|---|---|---|---|---|---|---|---|
| **Run 1** | 2026-12-25 | `f103-syslog` | ~3 h | ~98–99.6% | 0% (20 m locked) | 560 ms | **3 min** vs ~30 min | `eink-reader.app` buffers page turns in RAM until exit → added `/proc/<pid>/stat` CPU-tick sampling on suspend-frozen `CLOCK_MONOTONIC` (`3a0ad40`) | [`run-01_2026-12-25_pb619_f103.log`](run-01_2026-12-25_pb619_f103.log) |
| **Run 2** | 2026-12-25 → 12-26 | `f108-syslog` | 16.66 h | **99.94%** (14.8 h locked) | **0.34%/hr** (5% / 14.8 h) | 200 ms overnight / 1.64 s total | **12.3 min** vs ~43 min active | (1) `eink-reader` uses ~1 jiffy/turn (threshold `2` too high); (2) `session_broken` `>= 30 s` guard swallowed 35–55 s page turns; (3) confirmed `/tmp/lock` is always present (not screen-lock) → fixed in `20564c9` / `b2cd5c7` | [`run-02_2026-12-26_pb619_f108.log`](run-02_2026-12-26_pb619_f108.log) |
| **Run 3** | 2026-12-26 → 12-27 | `f112-syslog` | 24.60 h | **99.96%** (10.8 h locked) | **0.37%/hr** (4% / 10.8 h) | 160 ms overnight / 3.67 s total | **81.8 min** vs ~90 min (**99.9%** on 45-min sitting: 2704/2706 s) | (1) Two `1 s` overnight RTC housekeeping blips (`02:28`, `06:24`); (2) stale-restart midnight row stretch (`09:57`) → fixed via `wake_anchor` & `tracker_note_activity()` gap guard (`5a24ba9` / `b22960e`) | [`run-03_2026-12-27_pb619_f112.log`](run-03_2026-12-27_pb619_f112.log) |
| **Run 4** | 2026-12-27 → 12-28 | `f116-syslog` | 16.01 h (219 lines) | **99.96%** (10.33 h locked) | **0.29%/hr** (3% / 10.33 h) | 100 ms overnight (`9.7 ms/hr`) / 2.28 s total | Short test (power off/on, lock/unlock, quick book switches) | **Verified:** zero overnight RTC `1 s` rows (`01:32` & `05:28` blips ignored by `wake_anchor`), clean power-off/reboot restarts. **New edge case noted (pending more reading logs before fixing):** rapid book-switch delayed `explorer-3.db` `opentime` flush (`fresh == 1`) caused previous book overlap and `0 s`/`2 s` opening rows on newly opened books. | [`run-04_2026-12-28_pb619_f116_syslog.jsonl`](run-04_2026-12-28_pb619_f116_syslog.jsonl) |
| **Run 5** | 2026-12-27 → 12-28 | `f116-syslog` | Extended Run 4 (534 lines, 318 KB) | **99.96%** | **0.29%/hr** | — | Extended reading + Medalist manga series replacement (`Vol. 7` → `Vol. 07`) | Archived prior to deploying `f127-syslog`; exposed zero-padded volume-title mismatch (`Medalist Vol. 7` vs `Medalist Vol. 07`) on Completed covers → fixed in `a516ed0` / `d731e43`. | [`run-05_2026-12-28_pb619_f116_syslog.jsonl`](run-05_2026-12-28_pb619_f116_syslog.jsonl) |
| **Run 6** | 2026-12-28 → 12-29 | `f127-syslog` | 19.73 h (198 lines) | **99.96%** (12.09 h locked) | **0.33%/hr** (4% / 12.09 h) | 110 ms overnight (`9.1 ms/hr`) | Missed `8.5 min` mid-session (`DanMachi - Vol. 02`, `10:03–10:12`) | **Verified:** `Medalist Vol. 7` cover extracted cleanly (`182 KB`), 0 phantom overnight rows, flat `4.92–5.15 MB` RSS. **Found & fixed (`0352674`):** 5 consecutive real page turns used `< 10 ms` CPU (`< 1` 100 Hz jiffy) so `reader_cpu_jiffies` stayed flat at `448` for `305 s` and triggered a false `session_break_idle_lock` → added RAM-only `/proc/<pid>/status` `voluntary_ctxt_switches` detection alongside CPU jiffies. | [`run-06_2026-12-29_pb619_f127_syslog.jsonl`](run-06_2026-12-29_pb619_f127_syslog.jsonl) |
| **Run 7** | 2026-12-29 → 12-30 | `f147-syslog` | ~24.5 h (444 lines, 267 KB) | — | — | — | — | Archived prior to deploying `f162-syslog` (contains `voluntary_ctxt_switches` + transparent bottom-aligned Lock Screen Reading Card with bold `Read today` / `Time read` / `Time left`). | [`run-07_2026-12-30_pb619_f147_syslog.jsonl`](run-07_2026-12-30_pb619_f147_syslog.jsonl) |
| **Run 8** | *(in progress)* | `f174-syslog` | — | — | — | — | — | Deployed to PB619 on 2026-12-30 (Overview-style Lock Screen progress bar + English-only UI + dual-card Streak layout with 1-month heatmap & 7-day reading bar graph + clean Overview `Read:` time). | *(pending)* |

## Future Runs

Before replacing an installed syslog build on the reader, copy the raw JSONL directly into this folder as:

```text
syslog/device_logs/run-XX_YYYY-MM-DD_pb619_fNNN_syslog.jsonl
```
