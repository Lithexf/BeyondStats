# Raw Audit Notes — Core C Engine & Tests

Captured from read-only subagent `Core C Engine Auditor` (`bcdcda18`) for Phase 2 independent verification:

- **C1 [CRITICAL]**: Phantom reading time credited while reader is closed (`src/daemon.c:177-203`, `src/tracker.c:368-381,448`).
- **C2 [CRITICAL]**: Daemon restart during post-midnight session wipes Day 2 `active_seconds` to 0 (`src/tracker.c:340-366,449-457`).
- **C3 [CRITICAL]**: `.fb2.gz` cover extraction calls `mz_zip_reader_init_file()` on raw gzip stream (`src/stats_model.c:756-777`).
- **H1 [HIGH]**: NULL dereference of `path` in `resolve_cover()` (`src/stats_model.c:876-894`).
- **H2 [HIGH]**: `same_book()` prefix-matching merges distinct books like `"Dune"` & `"Dune Messiah"` (`src/stats_model.c:260-267,936-965`).
- **H3 [HIGH]**: Severe `README.md:53-70` vs `src/daemon.c`/`src/tracker.c` drift (1s `CLOCK_BOOTTIME` + foreground task + keylock + 60s checkpoint vs actual 30s inotify + `time(NULL)`).
- **H4 [HIGH]**: Unconditional `upsert_book` write on every 30s idle tick -> flash wear (`src/tracker.c:441-445`).
- **H5 [HIGH]**: Midnight split bugs (multi-day span moves Day 1 to Day 2, overnight standby smear, Day 2 gets 0 pages, Day 1 active > wall span) (`src/tracker.c:335-366,464-470`).
- **H6 [HIGH]**: Future-dated session breaks `streak_days` (`src/stats_db.c:134-147`).
- **H7 [HIGH]**: PID file TOCTOU race (`fopen("w")` truncation triggers concurrent `unlink(PIDFILE)`) (`src/daemon.c:45-68,88-95,154-170`).
- **H8 [HIGH]**: Missing SQLite transactions & unchecked write errors in `write_current`/`tracker_recover`, no WAL mode (`src/tracker.c`).
- **H9 [HIGH]**: Per-book `HAVING SUM >= 60` in `bs_load_month` drops multi-book reading days (<60s each, >=60s total), and `> 60` vs `>= 60` threshold divergence (`src/stats_db.h:9`, `src/stats_model.c:1468-1469`).
- **H10 [HIGH]**: `refresh_current()` fails on same-book reopen, ignores `position_ts` for `logical_end`, writes unclamped `last_seen` (`src/tracker.c:280-318,368-381`).
- **H11 [HIGH]**: `xml_attr` quoted-value bug, XML comments not skipped, EPUB `href` never percent-decoded (`src/stats_model.c:340-377,412-462,505-525`).
- **H12 [HIGH]**: Wall-clock `time(NULL)` in `wait_for_library_change()` hangs daemon on backward RTC jump (`src/daemon.c:123-130,185-188`).
- **M1..M15 [MEDIUM]**: Unchecked `sqlite3_column_text` NULL returns, `daemon_pid_matches` ignores `argv[0]`, SIGTERM vs `select()` 30s race, `inotify` lost after USB remount & no `FD_SETSIZE`, silent SQLite error swallowing, `streak_days` `LIMIT 366` & finished-book discrepancy, FB2 cover bugs (memory leak, `free` vs `mz_free`, namespace prefixes, 40 MiB peak RAM), CBZ `__MACOSX/._*` bug, `remembered` missing `safe_cache_key` & 1-digit `storageid` assumption, unmarking unread never clears `betterstats.db`, unclamped `percent`, TOC jump defeating `SECONDS_PER_PAGE_CAP`, `bs_context_open` `BEGIN IMMEDIATE` & N+1 `stats_overall`, `local_day_start` `mktime` error & 32-bit `time_t`, broken `test/include/sys/inotify.h`.
- **L1..L5 [LOW]**: Empty env var in `paths.c`, stdio FDs open after `setsid()`, `MIGRATE SELECT *`, dead `stats_book()`, wasted queries for `week_pages`/`books_total`/`books_finished` in `stats_overall`.
