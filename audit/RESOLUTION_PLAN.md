# Better Stats — Self-Contained Resolution Plan

This plan is written for an executing engineering agent with **no prior memory of the audit**. Every work package (WP) specifies exact files, symbols, concrete implementation steps, dependencies, acceptance criteria, and verification commands.

---

## Strategy & Order of Attack

1. **Stabilize build, packaging, & CI first (WP-01):** Restore the missing `packaging/BetterStats.app` dispatcher, enforce LF line endings (`.gitattributes`), fix `Makefile` portability, and set up reproducible host testing (Linux/WSL/CI) so every subsequent WP is compiled and verified automatically.
2. **Close security & OTA update integrity holes (WP-02):** Repoint OTA updater to the fork repo (or configurable build macro), include `BetterStats.app` and `activate-release` in verified checksums, fix `chmod 0755`, harden `bs_sha256_check()`, fix cross-FS `rename()` + rollback, and fix `activate-release`.
3. **Fix critical core C data-loss, crash & tracking bugs (WP-03, WP-04, WP-05):** Fix post-midnight restart Day-2 wipe, midnight splits, phantom closed-book time, idle 30 s flash wear, SQLite transactions/WAL/indexes, PID race, `.fb2.gz` gzip decompression, `resolve_cover()` NULL crash, `same_book()` collisions, and streak/threshold consistency.
4. **Fix Qt & InkView UI crashes, leaks, and regressions (WP-06, WP-07):** Fix InkView reload memory leak, missing `hardfp_stubs.c` weak symbols, `SetClip` panel bug, divide-by-zero & alpha inversion; fix Qt `HoverHandler`/`MouseArea` conflict, `StatsBridge` silent errors & `processEvents` re-entrancy, Back-key modal handling, atomic `view.json`, and missing `onDataChanged` listeners.
5. **Harden autostart shell hook & config parser (WP-08):** Fix `.FB2` case sensitivity, partial-override fallback, globbing, and 64-handler off-by-one.
6. **Cleanup, deduplication, tests & docs sync (WP-09):** Remove dead code (`currentBook()`, `stats_book()`, wasted SQL queries), unify duplicated helpers, upgrade vendored `miniz`/`sqlite3`, expand unit test coverage, and align `README.md` + screenshots with reality.

---

## Guardrails for the Executing Agent

1. **One Work Package at a time.** Do not combine unrelated WPs in one commit.
2. **Commit per WP** with an accurate Conventional Commit message (`fix(updater): ...`, `feat(packaging): ...`).
3. **Stay strictly within the WP's file scope.** If a surprise issue outside scope blocks you, stop and report it rather than silently expanding scope.
4. **Run the WP's exact Verification Commands** after editing; never mark a WP done on static inspection alone once a Linux/WSL/Docker toolchain is available.
5. **Stop and ask the human** if any item in "Decisions Needed From Human" below is still unresolved before touching that WP.
6. **Do not break `baseline-original` tag or `backup/baseline-original` branch.**

---

## Decisions Needed From Human Before Execution

| # | Decision | Blocks | Default if unspecified |
|---|---|---|---|
| D1 | **OTA Repo URL (`AUD-007`):** Point `src/updater.c` to `Lithexf/ereader--better-2-stats`, or disable OTA updates by default? | WP-02 | Point to `Lithexf/ereader--better-2-stats` via compile-time `#ifndef BETTERSTATS_GITHUB_REPO` |
| D2 | **Closed-book phantom time (`AUD-004`):** Detect active `eink-reader.app` via `/proc` in `src/daemon.c`, or keep `inotify`-only and cap flush on no-page-turn opens? | WP-04 | Check `/proc` for running `eink-reader.app` (configurable `PROC_ROOT` for host tests) |
| D3 | **Reading-day threshold (`AUD-025`):** Standardize reading-day threshold at `>= 60 s` total/day vs `> 60 s`, and should finished-book-only days count toward `current_streak`? | WP-05 | Keep `>= 60 s` total/day for Streak/Heatmap/Calendar (fix Calendar to filter per-day, not per-book) and `> 60 s` for `avg_session_min` |
| D4 | **Build/Test Host (`AUD-033`):** Will you install WSL2/Docker locally, or add a GitHub Actions Linux CI workflow? | WP-01 | Add `.github/workflows/ci.yml` + fix `Makefile` for Linux & macOS |

---

## Quick Wins (High Impact, Low Effort)

Do these first inside their respective WPs:
1. Add `ClearTimer`, `IvGetScreenModeInversion`, `IvSetAppCapability` to `inkview/hardfp_stubs.c` (3 lines — fixes `AUD-016`).
2. Fix `inkview/main.c:1704` reload memory leak & `SetClip(..., app.height)` (`AUD-017`).
3. Fix `resolve_cover()` NULL check on `path` at `src/stats_model.c:921` (1 line — prevents `SIGSEGV`, `AUD-009`).
4. Add `chmod(path, 0755)` after extracting executables/scripts in `src/updater.c` (`AUD-002`).
5. Add `.gitattributes` enforcing `eol=lf` on `*.sh`, `packaging/activate-release`, `packaging/BetterStats.app`, `Makefile` (`AUD-033`).
6. Separate `hoveredDayIndex` / `selectedDayIndex` in `qt/qml/StreakTab.qml` (`AUD-020`).

---

## Work Packages

### WP-01: Restore Launcher, Line Endings, Makefile Portability & CI
- **Resolves:** `AUD-001`, `AUD-033`
- **Effort:** M | **Risk:** Medium | **Dependencies:** None (must run first) | **Parallelizable:** No
- **Files:**
  - Create `packaging/BetterStats.app` (executable POSIX `#!/bin/sh`)
  - Create `.gitattributes`
  - Edit `Makefile`, `tools/Dockerfile.hardfp`, `docs/BUILDING.md`
  - Optional: Create `.github/workflows/ci.yml`
- **Step-by-step instructions:**
  1. Create `.gitattributes` enforcing `text eol=lf` for `*.sh`, `packaging/BetterStats.app`, `packaging/activate-release`, `Makefile`, `*.c`, `*.h`, `*.cpp`, `*.qml`.
  2. Implement `packaging/BetterStats.app` satisfying every assertion in `test/test_launcher.sh`:
     - Respects `BETTERSTATS_INSTALL_ROOT` (default `/mnt/ext1`), `BETTERSTATS_ABI` (default `auto`), `BETTERSTATS_LOADER_ROOT` (default `/`).
     - Reads `$root/applications/betterstats/current`, validates safe release name (alphanumeric start, `[A-Za-z0-9._-]`, rejects `..`, `/`, leading `.` or `-`).
     - Detects ABI: if `BETTERSTATS_ABI=auto`, checks `[ -e "$loader_root/lib/ld-linux-armhf.so.3" ]` -> `hardfp`, else `softfp`.
     - If `$1` is `--daemon` or `--prepare`, `exec`s `$release/betterstats-inkview-$abi "$@"` directly.
     - Otherwise: backgrounds `--daemon`, runs `--prepare` (non-fatal), rotates `app.log` at 256 KiB if needed.
     - If `abi=hardfp`: `exec`s `$release/betterstats-inkview-hardfp "$@"`.
     - If `abi=softfp`: creates a temp `BETTERSTATS_READY_FILE`, runs `$release/betterstats-qt-softfp "$@"`, checks if ready file exists; if Qt exited without creating ready file, falls back to `exec "$release/betterstats-inkview-softfp" "$@"`.
  3. Update `Makefile`:
     - Replace `shasum -a 256` with portable `command -v sha256sum >/dev/null && sha256sum ... || shasum -a 256 ...`.
     - Change `DEVICE := /Volumes/PB710` to `DEVICE ?= /Volumes/PB710`.
     - Remove unused `zlib1g-dev` from `tools/Dockerfile.hardfp`; pin `debian:bookworm-slim` and `QT_IMG` to explicit digests/tags; pin `pocketbook-sdk-qt6` commit SHA in `make sdk`.
     - Update `make test` to compile against vendored `qt/third_party/sqlite3.c` (matching device SQLite 3.45.1) and avoid GNU-only `-rdynamic` on macOS.
  4. Document WSL2/Linux/Docker requirements and `zip` prerequisite in `docs/BUILDING.md`.
- **Rollback notes:** `git checkout -- Makefile tools/Dockerfile.hardfp docs/BUILDING.md && rm -f packaging/BetterStats.app .gitattributes`.
- **Acceptance criteria:**
  - `sh test/test_launcher.sh` exits `0` with `"all launcher tests ok"`.
  - `make test` runs all 8 test suites cleanly on Linux/WSL.
  - `git check-attr eol packaging/BetterStats.app packaging/activate-release` reports `lf`.
- **Verification commands:**
  ```sh
  sh test/test_launcher.sh
  make test
  git ls-files --eol packaging/
  ```

---

### WP-02: Harden OTA Updater, SHA-256 Verification & Atomic Activation
- **Resolves:** `AUD-002`, `AUD-003`, `AUD-007`, `AUD-008`, `AUD-010`, `AUD-030`, `AUD-038` (release notes version)
- **Effort:** L | **Risk:** High | **Dependencies:** WP-01 | **Parallelizable:** With WP-03..WP-08 after WP-01
- **Files:** `src/updater.h`, `src/updater.c`, `src/sha256.h`, `src/sha256.c`, `packaging/activate-release`, `Makefile`, `test/test_updater.c`, `test/test_sha256.c`, `test/test_launcher.sh`
- **Step-by-step instructions:**
  1. **Fork repo configuration (`src/updater.c:29,366`):** Introduce `#ifndef BETTERSTATS_GITHUB_REPO` defaulting to `"Lithexf/ereader--better-2-stats"` and build both `API_URL` and `expected_url` from it (per Decision D1).
  2. **Require full integrity (`Makefile:106`, `src/updater.c`, `src/sha256.c`):**
     - In `src/sha256.c`: reject any `SHA256SUMS` filename containing `/`, `\`, `..`, or starting with `.`; verify `stat()` is `S_ISREG`; accept optional leading `*` and case-insensitive hex; check `ferror(sums)`; add `bs_sha256_check_files(const char *dir, const char *const *required, size_t n)` that verifies every required file was hashed and matched.
     - In `Makefile`: include `../../BetterStats.app` and `../activate-release` (or store a root `SHA256SUMS` / hash copies inside the release dir before copying) OR mandate GitHub `digest` (`sha256:...`) in `bs_update_install()` when installing `BetterStats.app` and `activate-release`—rejecting updates that lack a verified digest for those scripts.
  3. **Fix `chmod 0755` (`src/updater.c:639-654`):** Explicitly `chmod(dest, 0755)` on all 3 extracted ELFs, `launcher_new`, and `activator_new`, failing install if `chmod` fails.
  4. **Fix cross-FS `EXDEV` & rollback (`src/updater.c:648-705`):**
     - Stage `BetterStats.app.new` in `install_root()/applications/` and `activate-release.new` in `base/` (same filesystem as destinations!), using `O_CREAT|O_EXCL|O_NOFOLLOW`.
     - Verify `bs_update_install()` re-checks `asset_url` prefix and `bs_update_version_compare(current, latest) < 0`.
     - Run `activate-release` on the new version *or* back up old `BetterStats.app`/`activate-release` and restore them on failure; recursively clean `stage` and broken `final` directories (not just hardcoded 5 filenames).
  5. **Fix `bs_update_version_compare()` (`src/updater.c:123-161`):** Parse `X.Y.Z` prefix before optional `-suffix`; compare numeric `[X,Y,Z]` first so `v2.0.0-dirty > v1.2.4` and `v1.2.4-dirty < v1.2.4`.
  6. **Fix `bs_update_parse_release()` & `bs_update_restart()`:**
     - Check `sqlite3_column_type` for boolean/int `draft`/`prerelease` (`json_type(...) = 'false'`), and `json_type(value, '$.size') = 'integer'`.
     - Precompute `launcher` path and `base` string *before* `fork()` (no `getenv`/`setenv` after `fork()`), close FDs `>= 3` in child, retry `waitpid()` on `EINTR`, check `path_join()` return value, bound `read_file()` max size, rotate `app.log` at 256 KiB.
  7. **Harden `packaging/activate-release`:** Require `[ -f "$release/$file" ] && [ -x "$release/$file" ]`, align version regex with `safe_name()` (`[A-Za-z0-9]*`, no leading `-`/`_`), run `sync` before `mv`.
  8. **Add comprehensive `bs_update_install()` tests** in `test/test_updater.c` (using real miniz-generated ZIPs, checking `chmod +x`, tampered script/ELF rejection, rollback on activator failure, `v2.0.0-dirty` compare, and `bs_sha256_check` traversal/completeness tests in `test/test_sha256.c`).
- **Rollback notes:** Revert `src/updater.*`, `src/sha256.*`, `packaging/activate-release`, `Makefile`, and test files.
- **Acceptance criteria:**
  - `test_updater` executes a full `bs_update_install()` end-to-end on a POSIX filesystem with `umask 0022` and passes `activate-release`.
  - `test_sha256` proves `../etc/passwd`, `/etc/passwd`, and partial `SHA256SUMS` missing an ELF are rejected.
  - `grep -rn "nikljuel/better-stats" src/ test/` returns empty.
- **Verification commands:**
  ```sh
  make test
  ! grep -rn "nikljuel/better-stats" src/ test/
  ```

---

### WP-03: Fix Core Tracker Data Integrity, Midnight Splits, Transactions & Flash Wear
- **Resolves:** `AUD-005`, `AUD-013`, `AUD-014`, `AUD-015`, `AUD-027` (tracker parts), `AUD-039` (`paths.c`, `MIGRATE`, `local_day_start`)
- **Effort:** L | **Risk:** High | **Dependencies:** WP-01 | **Parallelizable:** With WP-02, WP-06, WP-07, WP-08
- **Files:** `src/tracker.h`, `src/tracker.c`, `src/paths.c`, `test/test_tracker.c`
- **Step-by-step instructions:**
  1. **WAL mode & indexes (`src/tracker.c:6-36, 65-83`):**
     - Enable `PRAGMA journal_mode=WAL; PRAGMA synchronous=NORMAL;` in `tracker_init()`.
     - Add `CREATE INDEX IF NOT EXISTS idx_sessions_end_time ON sessions(end_time);` and `CREATE INDEX IF NOT EXISTS idx_books_title ON books(lower(trim(title)));`.
     - Replace `SELECT *` in `MIGRATE` with explicit column list.
     - Split schema-init from read-only open (add `tracker_open_readonly` or skip write transaction when schema version `PRAGMA user_version` is already current, eliminating `BEGIN IMMEDIATE` on UI launch).
  2. **Eliminate 30 s idle flash wear (`src/tracker.c:441`):** Cache last upserted `pb_state` fields in `tracker` and call `upsert_book()` ONLY when `bookid`, `title`, `author`, `cover`, `cpage`, `npage`, `completed`, `completed_ts`, or `position_ts` actually changed.
  3. **Fix post-midnight restart Day-2 wipe (`src/tracker.c:354-360`):** When `write_current()` splits into `midnight`, call `t->cur_row_base = adopt_row(t, t->cur_book, midnight);` (distinguishing `SQLITE_BUSY` error from "no row").
  4. **Fix midnight split correctness (`src/tracker.c:335-366, 464-470`):**
     - Wrap `write_current()` in `BEGIN IMMEDIATE` ... `COMMIT` (rolling back and preserving in-memory state if any statement fails!).
     - Wrap `tracker_recover()` in a single transaction.
     - Handle multi-day spans (use `local_day_start(t->cur_row_start) + next_day` for Day 1's end instead of `local_day_start(end_time) - 1`).
     - Pass previous `cur_pages_last` to Day 1's `pages_end` and the new `cpage` to Day 2's `pages_end` so Day 2 receives its actual pages read.
     - Cap Day 1 `active_seconds` to `midnight - t->cur_row_start`.
     - Check `localtime_r` and `mktime` return values in `local_day_start()`.
  5. **Fix `refresh_current()` & NULL guards (`src/tracker.c:58, 134-136, 282-318`):**
     - Guard all `sqlite3_column_text()` results with `val ? (const char *)val : ""`.
     - Clamp `position_ts >= opentime` in `refresh_current()`.
     - Propagate `SQLITE_BUSY`/`SQLITE_ERROR` from `tracker_read_state()` (`-1`, not `1`).
  6. **Fix `src/paths.c:7,13`:** Return default when `path == NULL || *path == '\0'`.
  7. **Fix TOC jump / `prev_pages_end` distortion:** On a fresh session (`fresh == 1`), only adopt `prev_pages_end` if close to current `cpage`, otherwise initialize `pages_start = s->cpage`; clamp single-tick page delta contribution to `cur_row_moved` to a sane per-tick ceiling (e.g., max 20 pages per poll tick).
  8. **Add regression tests** in `test/test_tracker.c` for post-midnight daemon restart, multi-day spans, Day-2 pages, unchanged-tick zero-write check, and replace flaky `'now'` timestamps with fixed epoch tests.
- **Rollback notes:** Revert `src/tracker.*`, `src/paths.c`, `test/test_tracker.c`.
- **Acceptance criteria:**
  - Post-midnight daemon restart test preserves Day-2 `active_seconds` and Day-1 `pages_end`.
  - Idle repeated `tracker_observe()` with unchanged `pb_state` triggers 0 SQLite writes (`sqlite3_total_changes` unchanged).
  - `make test` (`test_tracker`) passes with zero warnings.
- **Verification commands:**
  ```sh
  make test
  ```

---

### WP-04: Fix Daemon Closed-Book Phantom Time, PID Race, Signals & `inotify`
- **Resolves:** `AUD-004`, `AUD-015` (daemon PID race), `AUD-032`, `AUD-035` (`inotify.h` stub), `AUD-039` (`daemon.c` stdio)
- **Effort:** M | **Risk:** Medium | **Dependencies:** WP-01, WP-03 | **Parallelizable:** With WP-02, WP-05, WP-06, WP-07, WP-08
- **Files:** `src/daemon.c`, `src/daemon.h`, `test/test_daemon.c`, `test/include/sys/inotify.h`
- **Step-by-step instructions:**
  1. **Atomic PID singleton (`src/daemon.c:44-95, 154-170`):** Replace check-then-`fopen("w")` with `open(PIDFILE, O_RDWR | O_CREAT, 0644)` + `flock(fd, LOCK_EX | LOCK_NB)`. Hold `fd` open for the daemon's lifetime; truncate & write PID only after acquiring the lock. Check `argv[0]` basename contains `"betterstats"` in `daemon_pid_matches()`.
  2. **Fix `SIGTERM` vs `select()` race & backward clock hang (`src/daemon.c:124-149, 180-195`):**
     - Use a non-blocking self-pipe (written in `on_term()`) included in `select()` alongside `wfd`, eliminating the 30 s hang when `SIGTERM` arrives before `select()`.
     - Replace `time(NULL)` loop timing and `present` gap math with `clock_gettime(CLOCK_MONOTONIC, ...)` (or `CLOCK_BOOTTIME` on Linux with `#ifdef CLOCK_BOOTTIME` fallback to `CLOCK_MONOTONIC`).
     - Guard `wfd < FD_SETSIZE` (or switch `select()` to `poll()`!).
  3. **Detect USB unmount / `IN_IGNORED` (`src/daemon.c:100-149`):** Parse `struct inotify_event` buffers; if `IN_IGNORED` or `IN_UNMOUNT` is received, close and re-arm `watch_library()` once the directory reappears. Fix root-path `*slash = '\0'` edge case.
  4. **Stop crediting phantom time when reader is closed (`src/daemon.c:177-203`, per Decision D2):**
     - Add `reader_process_active()` scanning `PROC_ROOT` for `eink-reader` in `/proc/<pid>/cmdline`.
     - Only increment `present` while a reader process is running; when transitioning from active -> closed, immediately call `tracker_flush(&t, present, now)` and clear active tracking until the reader opens again.
  5. **Redirect stdio to `/dev/null` after `setsid()`** and reset `running = 1` at start of `run_daemon()`.
  6. **Fix `test/include/sys/inotify.h`:** Set `O_NONBLOCK` on `fds[0]` and close/track `fds[1]` without leaking; expand `test/test_daemon.c` to test singleton lock, fast `SIGTERM` (<1 s), and reader-close flush.
- **Rollback notes:** Revert `src/daemon.*`, `test/test_daemon.c`, `test/include/sys/inotify.h`.
- **Acceptance criteria:**
  - Concurrent `run_daemon()` invocations result in exactly 1 running daemon.
  - `stop_daemon()` terminates cleanly in `< 1 s` under repeated `SIGTERM` stress.
  - Closing mock reader process in `test_daemon.c` flushes active session and stops accumulating `present`.
- **Verification commands:**
  ```sh
  make test
  ```

---

### WP-05: Fix Cover Extractors (`.fb2.gz`, NULL Crash, CBZ, EPUB), `same_book()`, and Streak/Calendar Consistency
- **Resolves:** `AUD-006`, `AUD-009`, `AUD-012`, `AUD-025`, `AUD-026`, `AUD-027` (model parts), `AUD-036` (N+1), `AUD-040`
- **Effort:** L | **Risk:** Medium | **Dependencies:** WP-01, WP-03 | **Parallelizable:** With WP-02, WP-04, WP-06, WP-07, WP-08
- **Files:** `src/stats_model.h`, `src/stats_model.c`, `src/stats_db.h`, `src/stats_db.c`, `test/test_stats_model.c`, `test/test_tracker.c`
- **Step-by-step instructions:**
  1. **Fix `resolve_cover()` NULL crash & security (`src/stats_model.c:880-955`):**
     - Guard `if (!path || !*path) continue;` before `strrchr(path, '.')`.
     - Validate `remembered` with `safe_cache_key(remembered)` before using it in cache paths.
     - Parse `storageid` length properly (or store pure `fast_hash` separately) instead of assuming 1-digit `remembered + 1`.
     - Only invoke `extract_epub_cover()` on `.epub` (not `.pdf`/`.mobi`/`.txt`); make `.fb2.zip`/`.fb2.gz` suffix check case-insensitive.
  2. **Fix `.fb2.gz` cover extraction (`src/stats_model.c:732-765`):**
     - Implement a minimal RFC 1952 gzip header parser + `miniz` raw inflate (`tinfl_decompress_mem_to_heap` with `BS_COVER_LIMIT` cap) for `.fb2.gz`, separate from `.fb2.zip` (`mz_zip_reader`).
     - Free 0-byte `zip_entry` results via `mz_free()` (never `free()` on `mz_free` buffers); extract `.fb2` directly by archive index `i`; match any XML namespace prefix ending in `:href` or bare `href`; make `content-type` matching case-insensitive and support `gif`/`bmp`.
  3. **Fix EPUB & CBZ cover extraction (`src/stats_model.c:372-495, 632-675`):**
     - Fix `xml_attr()` to skip quoted values properly when advancing past non-matching attributes; skip `<!-- ... -->` XML comments in `opf_cover_href()`.
     - Percent-decode `%XX` sequences in EPUB OPF `href` before ZIP lookup.
     - In `extract_cbz_cover()`, skip entries whose path starts with `__MACOSX/` or whose basename starts with `._`.
  4. **Fix `same_book()` title collisions (`src/stats_model.c:263-270`):**
     - Change `same_book()` to exact normalized equality (`strcmp(a, b) == 0`) or require subtitle delimiter (`:` / ` - `) in the original title rather than arbitrary word-prefix matching so `"Dune"` and `"Dune Messiah"` never merge.
  5. **Fix `finished_books()` unread desync, `percent` clamp, & N+1 query (`src/stats_model.c`):**
     - Exclude `betterstats.db` `completed=1` rows whose `book_id` currently exists in `explorer-3.db` with `completed=0`.
     - Clamp `out->percent` to `[0, 100]`.
     - Compute `overall_stats` once before the `bs_load_reading_books()` loop instead of inside `enrich_book()`.
     - Deduplicate `books_settings` rows by `bookid` (`ORDER BY profileid`).
  6. **Fix streak/calendar/future-date consistency (`src/stats_db.c:119-150`, `src/stats_model.c:1314, 1468-1472`):**
     - In `stats_overall()` streak query, add `WHERE date(end_time,'unixepoch','localtime') <= date('now','localtime')` and remove `LIMIT 366`.
     - In `bs_load_month()`, filter reading days with total daily `SUM(active_seconds) >= 60` (matching Streak/Heatmap) instead of per-book `HAVING >= 60`.
     - Allow `bs_load_year()` to degrade gracefully to `betterstats.db` if `explorer-3.db` is temporarily locked.
  7. **Add tests** in `test/test_stats_model.c` for `.fb2.gz`, `%20` EPUB href, `__MACOSX/._001.jpg` CBZ, `"Dune"` vs `"Dune Messiah"`, NULL filename, `cpage > npage`, multi-book 40s+40s day in Calendar, and future-dated session in `test_tracker.c`.
- **Rollback notes:** Revert `src/stats_model.*`, `src/stats_db.*`, `test/test_stats_model.c`, `test/test_tracker.c`.
- **Acceptance criteria:**
  - All new & existing assertions in `test_stats_model` and `test_tracker` pass.
  - `.fb2.gz` cover fixture extracts cleanly to `covers/<hash>.png`.
  - `"Dune"` and `"Dune Messiah"` both appear in `books_finished == 2`.
- **Verification commands:**
  ```sh
  make test
  ```

---

### WP-06: Fix InkView UI Memory Leak, Hardfp Stubs, Clipping, Scaling & Hit-Testing
- **Resolves:** `AUD-016`, `AUD-017`, `AUD-018`, `AUD-031`, `AUD-036` (InkView cover cache), `AUD-039` (InkView `EVT_INIT` error)
- **Effort:** L | **Risk:** Medium | **Dependencies:** WP-01 | **Parallelizable:** With WP-02, WP-03, WP-04, WP-05, WP-07, WP-08
- **Files:** `inkview/hardfp_stubs.c`, `inkview/main.c`
- **Step-by-step instructions:**
  1. **Fix `inkview/hardfp_stubs.c`:** Add `STUB(ClearTimer)`, `STUB(IvGetScreenModeInversion)`, `STUB(IvSetAppCapability)` and remove unused `STUB(Dialog3)`.
  2. **Fix reload memory leak (`inkview/main.c:1455-1482, 1704`):** Add `free_loaded_tab()` helper freeing all 3 structs unconditionally (idempotent since `bs_*_free` zeroes pointers) and call it in `load_tab()` *before* checking `app.loaded_tab` (or before setting `app.loaded_tab = -1` in `poll_data_changes()`, `shift_month()`, `shift_year()`).
  3. **Fix `SetClip` bottom panel bug (`inkview/main.c:905, 1292`):** Restore full screen clip with `SetClip(0, 0, app.width, app.height);`.
  4. **Fix `draw_cover()` & multi-slot LRU cache (`inkview/main.c:368-415`):**
     - Guard `if (width <= 1 || height <= 1) return 0;`.
     - Replace 1-slot `cached_cover` with a small fixed LRU cache (e.g., 32 slots, freeing oldest on eviction, and never caching `NULL` failures).
     - When inverting bitmaps (`bitmap->depth == 32`), invert only RGB channels (`i % 4 != 3` / preserve alpha); add `global.cfg` `screen_mode_inverted` fallback (cached, refreshed every 2 s).
  5. **Fix divide-by-zero & layout scaling (`inkview/main.c:181, 719, 979, 1013, 1395, 1891, 1904`):**
     - Scale `dp()` using `imin(app.width, app.height)` (or DPI via `GetDeviceDPI()` if available, clamped reasonably) so landscape and PB1030 don't explode.
     - Guard `calendar_rows() >= 1`, `cell_h >= 1`, `row_h >= 1`, `app.current_month >= 1`, `bar_h >= dp(8)`.
     - Clamp `StreakTab` heatmap `grid_y >= streak_top_bottom() + header_h + dp(8)` so it never overlaps top metrics on short screens.
     - Compute `settings_layout()` Y coordinates dynamically from `out.h` so `update_y` never collides with `check_y`.
  6. **Fix hit-testing, pagination, hardware keys & timer teardown:**
     - Bound calendar tap to `x < margin + 7 * cell_w && y < grid_top + rows * cell_h`.
     - Align detail dialog page count (`(total_rows + visible_rows - 1) / visible_rows`) with scroll step (`visible_rows`) and reserve footer height so captions never overlap `"1/2"`.
     - Ignore tab/month/year hardware keys when `app.dialog != DIALOG_NONE`.
     - Clear `continue_automatic_update` in `EVT_EXIT` and guard `if (app.exiting) return;` in all timer callbacks.
     - Preserve `app.error` if `app.context == NULL` in `load_tab()`.
- **Rollback notes:** Revert `inkview/hardfp_stubs.c` and `inkview/main.c`.
- **Acceptance criteria:**
  - `make qt` and `make hardfp` both build with zero new warnings.
  - `nm -D build-hardfp/libinkview.so` contains `ClearTimer`, `IvGetScreenModeInversion`, and `IvSetAppCapability`.
  - No `SetClip(0, 0, app.width, app.content_height)` remains in `inkview/main.c`.
- **Verification commands:**
  ```sh
  make qt && make hardfp
  ! grep -n "SetClip(0, 0, app.width, app.content_height)" inkview/main.c
  ```

---

### WP-07: Fix Qt/QML Bridge, Tooltips, Modal Handling, Atomic `view.json`, and Live Refresh
- **Resolves:** `AUD-019`, `AUD-020`, `AUD-021`, `AUD-022`, `AUD-023`, `AUD-029`, `AUD-036` (Qt parts), `AUD-039` (Qt parts)
- **Effort:** L | **Risk:** Medium | **Dependencies:** WP-01 | **Parallelizable:** With WP-02..WP-06, WP-08
- **Files:** `qt/src/installer.cpp`, `qt/src/inkview_bridge.cpp`, `qt/src/main.cpp`, `qt/src/stats_bridge.h`, `qt/src/stats_bridge.cpp`, `qt/qml/main.qml`, `qt/qml/OverviewTab.qml`, `qt/qml/StreakTab.qml`, `qt/qml/CalendarTab.qml`, `qt/qml/YearTab.qml`, `qt/qml/PanelDialog.qml`
- **Step-by-step instructions:**
  1. **Atomic `view.json` & icon writes (`qt/src/installer.cpp:32-94`):** Use `QSaveFile` (checks `write()` and `commit()`); verify backup `QFile::copy` succeeds before modifying `view.json`; honor `BETTERSTATS_INSTALL_ROOT`.
  2. **Fix `StatsBridge` error handling, thread safety & caching (`qt/src/stats_bridge.{h,cpp}`, `qt/src/inkview_bridge.cpp`):**
     - Expose `Q_PROPERTY(QString lastError ...)` and log `bs_error.message` to `stderr`; guard `context_ == nullptr`.
     - Add an `updateBusy_` guard preventing re-entrant `checkForUpdates()` / `automaticUpdate()` / `installUpdate()`, and move blocking `bs_update_check()`/`bs_update_install()` off the GUI thread (e.g., `QThread::create` + `QMetaObject::invokeMethod` back to main thread, removing `processEvents()`).
     - Preserve `update_.detail` / separate error codes for settings-save and restart failure; don't clobber `updateState_` with silent auto-check errors.
     - Cache `IvGetScreenModeInversion` `dlsym` pointer in `inkview_bridge.cpp` and check `global.cfg` mtime before re-parsing.
     - Change `debounceTimer_` in `StatsBridge` to trailing debounce (`debounceTimer_->start()` unconditionally) and remove redundant 2 s `checkDataModified()` polling when `QFileSystemWatcher` is active.
     - Validate `iso.length() == 10` in `bookMap()`.
  3. **Fix `InvertedCoverProvider` (`qt/src/main.cpp:37-45`, QML tabs):** Guard empty `coverUrl` in QML (`coverUrl ? (stats.inverted ? "image://inverted-cover/..." : coverUrl) : ""`) and in `requestImage()` return early on empty `localFile`; honor `requestedSize` scaling when valid.
  4. **Fix `StreakTab.qml` (`AUD-020`, `AUD-021`, `AUD-029`):**
     - Split `property int hoveredDayIndex: -1` and `property int selectedDayIndex: -1`, with `readonly property int activeDayIndex: hoveredDayIndex >= 0 ? hoveredDayIndex : selectedDayIndex`.
     - Check `if (tab.visible)` in `onDataChanged()`.
     - Include `now.getDate() !== tab.dayNum` in `dayRolloverTimer` and reset `hasAutoScrolled = false` on year rollover.
     - Anchor `heatmapFlick` safely below `headBlock` (clamp height to `heatmapSection.height`) so it never overlaps on landscape screens.
     - Wrap `legend` using `Flow` and pluralize `"1 READING DAY"` / `"1 LESETAG"`.
  5. **Wire `stats.onDataChanged` (guarded by `if (visible)`)** on `OverviewTab.qml`, `CalendarTab.qml`, and `YearTab.qml`, and show an inline error state when `stats.lastError !== ""`.
  6. **Fix `main.qml`, `CalendarTab.qml`, `YearTab.qml`, `OverviewTab.qml`, `PanelDialog.qml`:**
     - Dismiss whichever dialog is currently open on `Qt.Key_Back`/`Qt.Key_Escape` before calling `Qt.quit()` (keep `Qt.Key_Home` exiting immediately).
     - Lift `dayDialog` and `monthDialog` (or expose active-dialog dismiss signals) so `PanelDialog` covers `appHeader` & `tabBar` and dismisses on tab switch.
     - Refresh `thisYear`/`thisMonth` inside `CalendarTab.refresh()` & `YearTab.refresh()`; bound `CalendarTab` year `>= 1970`; localize English day dialog title (`"April 15"`).
     - Add `clip: true` to `YearTab` mini-cover `Row`, clamp `barH >= Global.dp(8)`, clamp `OverviewTab` `donut.frac` to `[0, 1]`, and show Autostart error message regardless of `status.enabled`.
     - Center `closeBox` vertically in `PanelDialog.qml` `titleBar`.
- **Rollback notes:** Revert `qt/src/*` and `qt/qml/*`.
- **Acceptance criteria:**
  - `make qt` builds cleanly with zero QML/C++ errors.
  - `grep -n "processEvents" qt/src/stats_bridge.cpp` returns empty.
  - `grep -n "QIODevice::Truncate" qt/src/installer.cpp` returns empty.
  - All 4 QML tabs subscribe to `stats.onDataChanged` guarded by `visible`.
- **Verification commands:**
  ```sh
  make qt
  ! grep -n "processEvents" qt/src/stats_bridge.cpp
  ! grep -n "QIODevice::Truncate" qt/src/installer.cpp
  ```

---

### WP-08: Harden Autostart Shell Wrapper & `extensions.cfg` Parser
- **Resolves:** `AUD-024`, `AUD-028`, `AUD-037` (autostart enum)
- **Effort:** M | **Risk:** Medium | **Dependencies:** WP-01 | **Parallelizable:** With WP-02..WP-07
- **Files:** `src/autostart.h`, `src/autostart.c`, `src/file_handler_config.h`, `src/file_handler_config.c`, `qt/src/installer.{h,cpp}`, `qt/qml/main.qml`, `inkview/main.c`, `test/test_autostart.c`, `test/test_file_handler_config.c`
- **Step-by-step instructions:**
  1. **Replace prose-string contracts with an integer enum (`src/autostart.h`):** Add `int third_party_reader;` (`BS_READER_NONE`, `BS_READER_KOREADER`, `BS_READER_OTHER`) on `bs_autostart_status` and switch both `main.qml` and `inkview/main.c` from exact English string comparisons to the enum.
  2. **Fix `handler_script` (`src/autostart.c:34-73`):**
     - Add `set -f` before splitting `$apps` on `IFS=,`; trim whitespace/`\r`.
     - Case-insensitive matching for `.fb2`, `.fb2.zip`, `.fb2.gz` (`*.[fF][bB]2|*.[fF][bB]2.[zZ][iI][pP]|*.[fF][bB]2.[gG][zZ]`).
     - If user `extensions.cfg` lacks `^$fmt:` (or lacks `$self`), fall back to `/ebrmain/config/extensions.cfg` before defaulting to `/ebrmain/bin/eink-reader.app`.
     - Require `[ -f "$dir/$1" ] && [ -x "$dir/$1" ]` in `find_app`, reject `..`/`/` in `$1`, use `printf '%s\n'`.
  3. **Fix `src/autostart.c` C layer:**
     - Create parent dir of `USER_EXTENSIONS` before writing; check `chmod(HANDLER_PATH, 0755) == 0` on temp file *before* `rename()`; verify `access(HANDLER_PATH, X_OK) == 0` in `bs_autostart_get()`; use `O_CREAT|O_EXCL|O_NOFOLLOW` and retry `EINTR` in `write_file()`; persist `autostart-disabled` *only after* `apply_autostart()` succeeds.
  4. **Fix `src/file_handler_config.c`:**
     - Fix 64-handler off-by-one (`if (comma && app_count == 64)`), trim spaces around commas, require `*out->stock_handler` for `handler_ready`, reject removing the sole handler on `enable == 0`, handle duplicate format lines, free `out->output` on error return, guard `input == NULL`.
  5. **Execute the generated `betterstats-handler.app`** in `test/test_autostart.c` against mock `Book.FB2`, KOReader partial overrides, and `eink-reader_with_blink.app`.
- **Rollback notes:** Revert autostart & file-handler config files and tests.
- **Acceptance criteria:**
  - `test_file_handler_config` tests 64 handlers, spaces around commas, and sole-handler disable.
  - `test_autostart` executes `betterstats-handler.app` on `Book.FB2` and verifies it invokes the `fb2:` reader.
- **Verification commands:**
  ```sh
  make test
  ```

---

### WP-09: Code Cleanup, Vendored Library Upgrades & Documentation Sync
- **Resolves:** `AUD-011`, `AUD-034`, `AUD-035` (remaining coverage), `AUD-037` (dedup), `AUD-038`, `AUD-041`
- **Effort:** M | **Risk:** Low | **Dependencies:** WP-02 through WP-08 | **Parallelizable:** No (final pass)
- **Files:** `src/stats_db.{h,c}`, `src/stats_model.{h,c}`, `qt/src/stats_bridge.{h,cpp}`, `third_party/` (move from `qt/third_party/`), `CMakeLists.txt`, `Makefile`, `README.md`, `docs/KOREADER.md`, `docs/*.png`
- **Step-by-step instructions:**
  1. Remove unused `StatsBridge::currentBook()`, `bs_load_current_book()`, `stats_book()`, `overall_stats.{books_total,books_finished,week_pages}` queries, and `bs_book.source_path`.
  2. Deduplicate `parse_date()` and `open_explorer()` into one shared internal helper header (`src/db_util.h`).
  3. Move `qt/third_party/{sqlite3,miniz}.{c,h}` to top-level `vendor/` (updating `CMakeLists.txt` and `Makefile`), and upgrade `miniz` to latest `3.0.2+` and `sqlite3` to latest 3.x amalgamation with `-DSQLITE_DQS=0`.
  4. Update `README.md`, `docs/KOREADER.md`, and `docs/*.png` screenshots so every claim matches actual implemented behavior (daemon model, "Pages per hour", 6-metric Streak grid + single-row scrollable heatmap, prior-time estimation, and fork repo links).
- **Rollback notes:** Revert commit.
- **Acceptance criteria:**
  - `make test`, `make qt`, `make hardfp`, and `make package` all succeed cleanly.
  - Zero dead-code / `-Wall -Wextra` warnings on project source files.
- **Verification commands:**
  ```sh
  make test && make package
  ```

---

## Suggested Test Strategy & Minimal "Golden Path" Smoke Test

### Automated Host Suite (`make test` in CI & WSL2)
Run all 8 test targets compiled with `-Wall -Wextra -Werror -fsanitize=address,undefined` (on host tests) linking vendored `sqlite3.c`:
1. `test_tracker`: session tracking, midnight split + post-midnight restart, multi-day spans, `avg_session_min > 60s`, future-date streak immunity, zero-write idle ticks.
2. `test_daemon`: `flock` singleton, fast `< 1 s` `SIGTERM`, reader-close flush.
3. `test_stats_model`: EPUB (`%20` href), FB2, `.fb2.zip`, `.fb2.gz`, CBZ (`__MACOSX`), `same_book` non-collision, `prior_seconds`, cross-year `longest_streak`, multi-book calendar day.
4. `test_file_handler_config` & `test_autostart`: 64-handler boundary, live execution of generated `betterstats-handler.app` on `.epub`/`.FB2`/`.cbz` + KOReader configs.
5. `test_sha256` & `test_updater`: traversal/completeness rejection + full end-to-end `bs_update_install()` with `chmod +x` and rollback.
6. `test_launcher.sh`: `BetterStats.app` ABI selection, Qt ready-file fallback, and `activate-release` validation.

### Minimal On-Device "Golden Path" Smoke Test (PocketBook USB Deploy)
1. Extract `BetterStats-<version>.zip` onto reader; open **BetterStats**.
2. Verify Overview shows current book, progress, `priorSecs` estimate (for mid-book read), `Avg min/session`, `Pages per hour`, and donut.
3. Verify Streak shows 6-metric grid + single-row scrollable heatmap; tap a day cell and confirm tooltip stays visible.
4. Open an `.epub`, `.FB2`, and `.cbz` from Library -> confirm reader opens normally and daemon starts; read 2 pages (>61 s), close book to Home screen for 3 min, open BetterStats -> confirm no phantom Home-screen minutes were added and UI refreshes cleanly.
5. Toggle dark/inverted mode -> confirm covers invert cleanly on both Qt and InkView (including PNG covers).
6. Press hardware `Back` inside Settings/Day dialog -> confirm dialog closes without quitting app.
7. Run **Settings -> Check now** against a test release on `Lithexf/ereader--better-2-stats` -> confirm download, checksum verify, atomic activation, and clean restart.
