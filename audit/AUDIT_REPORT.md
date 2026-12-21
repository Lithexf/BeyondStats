# Better Stats — Forensic Code Audit Report (`AUDITOR-0`)

**Repository:** `https://github.com/Lithexf/ereader--better-2-stats.git`
**Audited Revision:** `d7a94f8eb28210acbbe40935cca48a2f2034f97c` (`main`, clean working tree)
**Audit Mode:** Strictly read-only forensic review (no project files modified)

---

## Executive Summary

**Verdict: NOT SHIPPABLE.** The repository cannot currently produce an installable package or pass its own test suite because the main runtime dispatcher script (`packaging/BetterStats.app`) is missing from git. Even after restoring it, deploying this fork to a PocketBook carries severe operational and security risks: the OTA updater silently fails execute-bit checks on POSIX filesystems, skips integrity verification for its two executed shell scripts when GitHub's digest is omitted, and points at the upstream author's GitHub repository (`nikljuel/better-stats`), which would overwrite your fork on launch. Core tracking also suffers from phantom reading time when the reader is closed, data loss on post-midnight daemon restarts, broken `.fb2.gz` covers, and several regressions introduced in the two most recent AI-generated commits (`a4f9350`, `d7a94f8`), including a live-reload memory leak and broken hard-float dark-mode stubs in InkView plus broken tap-to-select tooltips in Qt. Fix the build/packaging blocker, updater security holes, and tracking/UI regressions in `RESOLUTION_PLAN.md` before building a release.

---

## Health Scorecard

| Area | Score | Justification |
|---|---:|---|
| **Build & Packaging** | **2 / 10** | `packaging/BetterStats.app` missing (blocks `make package` & `make test`), unpinned Docker/SDK, macOS-only `Makefile`, CRLF script checkout on Windows. |
| **Security** | **3 / 10** | Unverified shell scripts in OTA ZIP when digest is absent, `SHA256SUMS` path traversal + completeness bypass, hardcoded upstream OTA URLs without signing, shell globbing in `handler_script`. |
| **Correctness** | **4 / 10** | Phantom reading time while reader closed, post-midnight restart wipes Day 2, `.fb2.gz` cover extraction broken, `same_book()` merges distinct titles, InkView reload leak & missing hardfp stubs, Qt tooltip tap conflict. |
| **Architecture** | **5 / 10** | Reasonable C-core separation undermined by two god files (`inkview/main.c` 2,133 L, `src/stats_model.c` 1,562 L), duplicated dual-UI logic/strings, and fragile prose-string contracts. |
| **Data & Persistence** | **4 / 10** | No SQLite transactions or WAL mode on core writes, missing `sessions(end_time)` index, unconditional 30 s idle flash writes, non-atomic `view.json` truncation, swallowed DB errors. |
| **Performance** | **5 / 10** | Lightweight C core degraded by single-slot InkView cover thrashing, N+1 `stats_overall()` loop, 2 s `global.cfg` disk re-parses, and 1,460 eager QML heatmap objects. |
| **DevEx & Testing** | **3 / 10** | Zero CI or static analysis, 0% coverage on `bs_update_install()` and `handler_script`, broken `test/include/sys/inotify.h` stub, host tests link system SQLite instead of vendored 3.45.1. |

---

## Top 5 Systemic Root Causes

1. **Missing Build/CI Gate & Unverified Commits:** No CI workflow, no local compiler/Docker on the dev host, and missing `packaging/BetterStats.app` allowed both the squashed baseline and two subsequent AI-authored commits (`a4f9350`, `d7a94f8`) to be pushed without ever compiling or running `make test`.
2. **Dual-UI Maintenance Split Without Shared Presentation Contracts:** All 4 tabs, 4 dialogs, error translations, and reactive refresh flows are hand-duplicated between QML (`qt/qml/*.qml`) and a 2,133-line C file (`inkview/main.c`), causing constant feature and bug divergence.
3. **Unchecked I/O, Swallowed Errors & Non-Atomic State Mutations:** SQLite errors (`sqlite3_step`, `bs_error`), filesystem calls (`chmod`, `QFile::copy`, `write`), and multi-step mutations (`write_current` midnight split, `bs_update_install`, `patchViewJson`) lack transactions, rollbacks, or error propagation.
4. **Documentation & Architecture Drift:** `README.md` describes a 1 s `CLOCK_BOOTTIME` foreground-task daemon that does not exist in `src/daemon.c`/`src/tracker.c`; upstream URLs and v1.3.2 release notes remain hardcoded in the fork.
5. **Untrusted-Input & Boundary Blind Spots:** `SHA256SUMS` paths, ZIP entries, EPUB/FB2/CBZ metadata, `extensions.cfg` lines, SQLite nullable columns, and screen dimensions lack defensive validation.

---

## Findings Summary

| Severity | Count | Categories Covered |
|---|---:|---|
| **CRITICAL** | 6 | Build/Ops (1), Security (1), Correctness (4) |
| **HIGH** | 16 | Security (2), Correctness (9), Data (2), Architecture/UX (3) |
| **MEDIUM** | 13 | Security (2), Correctness (5), Performance (2), Build/DevEx (4) |
| **LOW** | 4 | Correctness (2), Architecture/Dead Code (2) |
| **INFO** | 2 | Docs/UX Consistency (2) |
| **Total** | **41** | *(Related local defects grouped into systemic findings where appropriate)* |

---

## Full Findings List

### CRITICAL

### [ID: AUD-001] `packaging/BetterStats.app` is missing from the repository
- **Severity:** CRITICAL
- **Confidence:** CONFIRMED
- **Category:** G (DevEx, build & operations)
- **Location:** `packaging/` (absent), `Makefile:98`, `test/test_launcher.sh:10`, `.gitignore:3-4`
- **Evidence:**
  ```makefile
  # Makefile:98
  cp packaging/BetterStats.app "$(PACKAGE_ROOT)/applications/BetterStats.app"
  ```
  `git ls-files packaging/` returns only `packaging/INSTALL.txt` and `packaging/activate-release`.
- **What's wrong:** The POSIX shell dispatcher that detects ABI (`softfp`/`hardfp`), starts `--daemon`, runs `--prepare`, launches Qt with `BETTERSTATS_READY_FILE`, and falls back to InkView is completely absent from git.
- **Impact:** `make package`, `make deploy`, and `make test` (`test/test_launcher.sh`) unconditionally fail; no installable device bundle can be built, and `bs_update_restart()` / `betterstats-handler.app` have no shipped launcher to invoke.
- **Root cause / vibe-code pattern:** Squashed baseline import (`91a2622`) dropped `.app` files despite `.gitignore:4` (`!packaging/BetterStats.app`), and no CI or `make test` ran before committing.
- **Related findings:** AUD-002, AUD-003, AUD-033

### [ID: AUD-002] `bs_update_install()` never calls `chmod(0755)` on extracted executables or scripts
- **Severity:** CRITICAL
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `src/updater.c:639-654`, `qt/third_party/miniz.c:5228`, `packaging/activate-release:14-16`, `src/autostart.c:41`
- **Evidence:**
  ```c
  // src/updater.c:640-650 (no chmod() anywhere in src/updater.c)
  ok = extract_entry(&archive, archive_path, destination);
  ...
  ok = extract_entry(&archive, "applications/BetterStats.app", launcher_new)
      && extract_entry(&archive, "applications/betterstats/activate-release", activator_new);
  ```
  ```sh
  # packaging/activate-release:14-16
  for file in betterstats-qt-softfp betterstats-inkview-softfp betterstats-inkview-hardfp; do
      [ -x "$release/$file" ] || { echo "incomplete release: $file" >&2; exit 1; }
  done
  ```
- **What's wrong:** `miniz` extracts entries via `fopen(..., "wb")` (`0666 & ~umask`, non-executable). `bs_update_install()` never sets `+x` on the three ARM ELFs, `BetterStats.app`, or `activate-release`.
- **Impact:** On any filesystem enforcing execute bits (ext4, tmpfs, host Linux, or vfat with `showexec`/`fmask=0111`), OTA activation fails unconditionally at `[ -x ]`, and `BetterStats.app` loses `+x` (breaking `[ -x "$app" ]` in `betterstats-handler.app`). Only masked accidentally on vfat mounts with `fmask=0000`.
- **Root cause / vibe-code pattern:** `bs_update_install()` has 0% unit-test coverage (`AUD-035`).
- **Related findings:** AUD-003, AUD-010, AUD-035

### [ID: AUD-003] `BetterStats.app` and `activate-release` bypass integrity verification when GitHub `digest` is absent
- **Severity:** CRITICAL
- **Confidence:** CONFIRMED
- **Category:** C (Security)
- **Location:** `Makefile:106`, `src/updater.c:298-315`, `src/updater.c:599-614`, `src/updater.c:648-654`, `src/updater.c:691-705`
- **Evidence:**
  ```makefile
  # Makefile:106
  cd "$(PACKAGE_RELEASE)" && shasum -a 256 betterstats-* > SHA256SUMS
  ```
  ```c
  // src/updater.c:302-304
  if (!value) {
      out[0] = '\0';
      return sqlite3_column_type(statement, column) == SQLITE_NULL;
  }
  ```
- **What's wrong:** `SHA256SUMS` hashes only `betterstats-*`, excluding `BetterStats.app` and `activate-release`. `copy_digest()` explicitly permits a missing/`null` GitHub asset digest, falling back solely to the self-contained `SHA256SUMS` inside the same untrusted ZIP.
- **Impact:** When `digest` is absent/stripped, `activate-release` (immediately executed via `/bin/sh` at `src/updater.c:564`) and `BetterStats.app` (executed on every launch) have zero integrity or authenticity verification—allowing silent tampering or undetected corruption.
- **Root cause / vibe-code pattern:** Release packaging and updater verification were built without an end-to-end threat model or cryptographic signature.
- **Related findings:** AUD-007, AUD-008, AUD-010

### [ID: AUD-004] Phantom reading time credited while the reader app is closed
- **Severity:** CRITICAL
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `src/daemon.c:177-203`, `src/tracker.c:368-381, 448`
- **Evidence:**
  ```c
  // src/daemon.c:186-191
  const time_t loop_now = time(NULL);
  const time_t gap = last_loop ? loop_now - last_loop : 0;
  if (gap > 0 && gap <= PRESENCE_GAP_SECONDS)
      present += gap;
  last_loop = loop_now;
  ```
- **What's wrong:** `run_daemon()` never checks whether `eink-reader.app` is running, foreground, or unlocked. Any time the device is awake (home screen, library, settings, BetterStats UI, USB menu), `present` ticks up every 30 s (`POLL_SECONDS <= 120`). On the next book switch or daemon exit, `tracker_flush()` credits all accumulated non-reading time (up to `cur_row_moved * 300 s`) to the previously opened book.
- **Impact:** Accidental book opens followed by browsing the library get padded into 1–5 minute sessions (distorting `avg_session_min`, `today_secs`, `total_hours`, and `pages_per_min`), and closing a book after reading 10 pages then using the device for 40 minutes adds 40 phantom minutes.
- **Root cause / vibe-code pattern:** `README.md:53-70` describes foreground-task and keylock detection that was never implemented in `src/daemon.c`.
- **Related findings:** AUD-011, AUD-014

### [ID: AUD-005] Daemon restart during a post-midnight session wipes Day 2's tracked `active_seconds` to 0
- **Severity:** CRITICAL
- **Confidence:** CONFIRMED
- **Category:** E (Data & persistence)
- **Location:** `src/tracker.c:340-366, 449-457`
- **Evidence:**
  ```c
  // src/tracker.c:354-360
  insert_session(t, t->cur_book, midnight, end_time, t->cur_pages_last, 0);
  t->cur_row_start = midnight;
  t->cur_row_base = 0;
  ```
- **What's wrong:** If a book opened on Day 1 crosses midnight into Day 2 (persisting e.g. 600 s in row `(book, midnight)`) and the daemon restarts while the book remains open, `tracker_observe()` adopts Day 1's row (`cur_row_start = opentime`), then `write_current()` splits across `midnight`, leaves the existing Day-2 row via `INSERT OR IGNORE`, resets `cur_row_base = 0` without calling `adopt_row(t, book, midnight)`, and overwrites Day 2's `active_seconds` with `0` (also overwriting Day 1's `pages_end` with Day 2's page).
- **Impact:** Permanent silent data loss of post-midnight reading time whenever the daemon restarts (e.g., on OTA update restart or crash recovery).
- **Root cause / vibe-code pattern:** `adopt_row()` was bolted on for single-day restarts without accounting for `write_current()`'s midnight split state machine.
- **Related findings:** AUD-013, AUD-015

### [ID: AUD-006] `.fb2.gz` cover extraction calls `mz_zip_reader_init_file()` on a raw gzip stream
- **Severity:** CRITICAL
- **Confidence:** CONFIRMED
- **Category:** A (Fake or incomplete work)
- **Location:** `src/stats_model.c:742-751`
- **Evidence:**
  ```c
  // src/stats_model.c:742-748
  const char *dot = strrchr(path, '.');
  int is_zip = dot && (!strcasecmp(dot, ".zip") || !strcasecmp(dot, ".gz"));
  if (is_zip) {
      mz_zip_archive zip;
      memset(&zip, 0, sizeof(zip));
      if (!mz_zip_reader_init_file(&zip, path, 0))
          return 0;
  ```
- **What's wrong:** `.fb2.gz` files are RFC 1952 gzip streams, not PKZIP archives. `mz_zip_reader_init_file()` only reads ZIP central directories and fails on every `.fb2.gz` file.
- **Impact:** Cover extraction is 100% non-functional for every `.fb2.gz` ebook despite explicit `.fb2.gz` handling in `src/autostart.c:53` and `src/stats_model.c:923`.
- **Root cause / vibe-code pattern:** Classic vibe-code conflation of `.gz` with `.zip` without a single `.fb2.gz` test case.
- **Related findings:** AUD-026, AUD-035

---

### HIGH

### [ID: AUD-007] OTA updater is hardcoded to upstream `nikljuel/better-stats` with no code signing or TLS hardening
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** C (Security)
- **Location:** `src/updater.c:29-30, 270-276, 365-367`, `test/test_updater.c:67, 103, 117, 127`
- **Evidence:**
  ```c
  // src/updater.c:29-30, 365-366
  #define API_URL "https://api.github.com/repos/nikljuel/better-stats/releases/latest"
  snprintf(expected_url, sizeof(expected_url),
           "https://github.com/nikljuel/better-stats/releases/download/%s/%s", ...);
  ```
- **What's wrong:** Both the GitHub API endpoint and the enforced asset download URL prefix point to upstream `nikljuel/better-stats` instead of this fork (`Lithexf/ereader--better-2-stats`). Additionally, `QuickDownloadExt3`/`QuickDownload` buffers the entire response in RAM with a signed 32-bit `int size` (no upper bound) and relies blindly on firmware TLS with no cryptographic release signing.
- **Impact:** Auto-update on launch will silently offer to replace this fork with upstream `nikljuel/better-stats` binaries, wiping all fork features. Fork releases from `Lithexf/ereader--better-2-stats` would be rejected with `BS_UPDATE_ERR_ASSET`.
- **Root cause / vibe-code pattern:** Fork created from upstream without reconfiguring update endpoints.
- **Related findings:** AUD-003, AUD-008, AUD-038

### [ID: AUD-008] Path traversal, special-file DoS, and completeness bypass in `bs_sha256_check()`
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** C (Security)
- **Location:** `src/sha256.c:131-168`
- **Evidence:**
  ```c
  // src/sha256.c:148-166
  char *filename = line + 65;
  if (*filename == ' ') ++filename;
  ...
  n = snprintf(file_path, sizeof(file_path), "%s/%s", directory, filename);
  if (!bs_sha256_file(file_path, actual)) goto fail;
  ...
  return checked > 0;
  ```
- **What's wrong:** `filename` from `SHA256SUMS` is not validated against `..`, `/`, or special files (`S_ISREG`), and `bs_sha256_check()` returns success as soon as `checked > 0` without checking that all required release binaries were verified. It also rejects valid binary-mode `*filename` prefixes and uppercase hex digests, and ignores `ferror(sums)`.
- **Impact:** A crafted `SHA256SUMS` can verify a single dummy file (leaving all 3 ELFs unverified), read outside `directory`, or hang indefinitely on `../../../../dev/zero` / a FIFO.
- **Root cause / vibe-code pattern:** Minimal happy-path parser tested only with one benign `SHA256SUMS` line (`test/test_sha256.c:64`).
- **Related findings:** AUD-003, AUD-007

### [ID: AUD-009] Direct NULL pointer dereference in `resolve_cover()` when `files.filename` is NULL
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `src/stats_model.c:901-925`
- **Evidence:**
  ```c
  // src/stats_model.c:901, 909-910, 921-923
  const char *path = (const char *)sqlite3_column_text(statement, 0);
  if (source && !*source)
      snprintf(source, BS_PATH_MAX, "%s", path ? path : "");
  ...
  const char *ext = strrchr(path, '.');
  int is_fb2z = !is_fb2 && path[0] && ...
  ```
- **What's wrong:** `IFNULL(fo.name,'') || '/' || f.filename` returns `NULL` if `f.filename` is `NULL` (or on SQLite OOM). Line 910 guards `path ? path : ""`, yet lines 921 and 923 dereference `path` directly.
- **Impact:** Immediate `SIGSEGV` crash when loading Overview, Calendar, or Year views if any `files` row has a NULL filename.
- **Root cause / vibe-code pattern:** Partial NULL guard added at one line and forgotten 11 lines below.
- **Related findings:** AUD-027

### [ID: AUD-010] Cross-filesystem `rename()` (`EXDEV`) and non-atomic overwrite with no rollback in `bs_update_install()`
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `src/updater.c:648-705`
- **Evidence:**
  ```c
  // src/updater.c:648-649, 691-698
  path_join(launcher_new, sizeof(launcher_new), update_root(), "BetterStats.app.new");
  path_join(activator_new, sizeof(activator_new), update_root(), "activate-release.new");
  ...
  ok = ok && rename(launcher_new, launcher) == 0
      && rename(activator_new, activator) == 0;
  if (ok) { sync(); ok = run_activator(base, info->latest_version, activator); }
  ```
- **What's wrong:** New scripts are staged in `update_root()` (`BETTERSTATS_UPDATE_DIR` / `STATS_DIR/update`) and `rename()`d into `install_root()` (`EXDEV` if on different filesystems). Worse, `BetterStats.app` and `activate-release` are permanently overwritten **before** `run_activator()` succeeds, with no rollback; `remove_release()` also fails with `ENOTEMPTY` if any unexpected file exists in a failed `final` directory.
- **Impact:** Failed activation (including due to `AUD-002`) leaves a mismatched new `BetterStats.app` running against the old `current` release, contradicting `docs/BUILDING.md:77-80`.
- **Root cause / vibe-code pattern:** Staging directory chosen under `STATS_DIR` instead of alongside destination, and `bs_update_install()` never tested.
- **Related findings:** AUD-002, AUD-035

### [ID: AUD-011] Severe documentation vs. implementation drift (`README.md` describes a nonexistent daemon)
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** A (Fake or incomplete work)
- **Location:** `README.md:53-70, 124` vs `src/daemon.c`, `src/tracker.c`, `src/updater.c:83-101`
- **Evidence:** `README.md:53-69` claims 1-second sampling, `CLOCK_BOOTTIME`, foreground InkView task + keylock detection, PID/start-time binding, RTC rollback freezing, 60 s checkpointing, in-memory marker sampling, and `app.log` rotation at 256 KiB. None of these exist in `src/daemon.c` (30 s `select` + `time(NULL)`), `src/tracker.c`, or `src/updater.c` (`fopen(..., "a")` unbounded).
- **Impact:** Misleads developers and users about accuracy, battery/flash behavior, and clock-jump safety.
- **Root cause / vibe-code pattern:** `README.md` appears copied from a different upstream revision/branch than the C sources in commit `91a2622`.
- **Related findings:** AUD-004, AUD-014, AUD-040

### [ID: AUD-012] `same_book()` word-prefix matching silently merges distinct finished books
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `src/stats_model.c:263-270, 960-995`
- **Evidence:**
  ```c
  // src/stats_model.c:263-270
  static int same_book(const char *a, const char *b) {
      size_t alen = strlen(a), blen = strlen(b);
      size_t short_len = alen < blen ? alen : blen;
      const char *longer = alen < blen ? b : a;
      return short_len > 0 && memcmp(a, b, short_len) == 0
          && (alen == blen || longer[short_len] == ' ');
  }
  ```
- **What's wrong:** Treats any title that is a word-boundary prefix of another title as the same book.
- **Impact:** Distinct sequels and unrelated titles (`"Dune"` & `"Dune Messiah"`, `"Foundation"` & `"Foundation and Empire"`, `"It"` & `"It Ends with Us"`) collapse into a single finished book, undercounting `books_finished`, erasing books from `YearTab`, and dropping completion markers from `StreakTab`.
- **Root cause / vibe-code pattern:** Over-broad subtitle-deduplication heuristic with no negative collision tests.
- **Related findings:** AUD-035

### [ID: AUD-013] Midnight split logic corrupts multi-day spans, smears overnight standby, and zeroes Day-2 page counts
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `src/tracker.c:335-366, 464-470`, `src/tracker.c:282-318`
- **Evidence:**
  ```c
  // src/tracker.c:339-358
  const int64_t midnight = local_day_start(end_time);
  if (t->cur_row_start < midnight) {
      ...
      set_session(t, t->cur_book, t->cur_row_start, midnight - 1,
                  t->cur_row_base + before_credit, t->cur_pages_last);
      insert_session(t, t->cur_book, midnight, end_time, t->cur_pages_last, 0);
  ```
- **What's wrong:** (1) Multi-day open books move Day 1's `end_time` to `Day N-1 23:59:59`, bucketing Day 1's reading onto an empty intermediate day. (2) Wall-clock proportional splitting smears pre-sleep reading across overnight standby into Day 2. (3) `cur_pages_last` is updated to Day 2's page *before* `write_current()`, assigning all pages to Day 1 and leaving Day 2 with `pages_start == pages_end` (0 pages). (4) Day 1 `cur_row_base + before_credit` is not capped to `midnight - cur_row_start`. (5) `refresh_current()` queries `WHERE bookid=?1 AND opentime=?2`, matching zero rows when the same book is reopened, and writes unclamped `position_ts` to `books.last_seen`.
- **Impact:** Distorted daily/monthly totals, zeroed Day-2 page speed, and lost final page turns on same-book reopen.
- **Root cause / vibe-code pattern:** Single-midnight assumption baked into a stateful flush path (`test_tracker.c:244` even asserts the buggy `pages_start == 22`).
- **Related findings:** AUD-005, AUD-015

### [ID: AUD-014] Unconditional SQLite write on every 30 s idle tick + wall-clock hang on backward RTC jump
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** E (Data & persistence) / F (Performance)
- **Location:** `src/tracker.c:441-445`, `src/daemon.c:124-133, 185-192`
- **Evidence:**
  ```c
  // src/tracker.c:441-444
  upsert_book(t, s);
  const int fresh = (s->bookid != t->cur_book || s->opentime != t->cur_open);
  if (!fresh && s->position_ts <= t->cur_pos_ts) return 0;
  ```
  ```c
  // src/daemon.c:126-130
  const time_t due = time(NULL) + POLL_SECONDS;
  while (running && time(NULL) < due) { ... }
  ```
- **What's wrong:** `upsert_book()` runs a rollback-journal `INSERT ... ON CONFLICT DO UPDATE` (creating/fsyncing/unlinking journal on flash) every 30 seconds even when nothing changed. Separately, `wait_for_library_change()` uses `time(NULL)` rather than `CLOCK_MONOTONIC`, hanging indefinitely if the RTC steps backward when inotify is unavailable.
- **Impact:** Continuous e-reader flash wear, battery drain, and unnecessary UI live-reload triggers (`StatsBridge::dataChanged()` / InkView `poll_data_changes()` fire every 30 s because `betterstats.db` mtime updates on idle ticks!).
- **Root cause / vibe-code pattern:** Early `upsert_book()` added to capture completion changes without dirty-checking against cached state.
- **Related findings:** AUD-004, AUD-015, AUD-021

### [ID: AUD-015] Missing SQLite transactions, unchecked write/read errors, no WAL mode, and PID file TOCTOU race
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** E (Data & persistence)
- **Location:** `src/tracker.c:65-83, 156-271, 335-366, 383-414`, `src/daemon.c:44-68, 88-95, 154-170`, `src/stats_db.c:34-154`, `src/stats_model.c:971, 1213, 1318, 1477`
- **Evidence:**
  ```c
  // src/daemon.c:88-95 (truncates PIDFILE without O_EXCL / flock)
  static void write_pidfile(void) {
      FILE *f = fopen(PIDFILE, "w");
      if (f) { fprintf(f, "%d\n", (int)getpid()); fclose(f); }
  }
  ```
- **What's wrong:** (1) `write_current()` executes 3 separate auto-committed writes on midnight split without a transaction or `sqlite3_step` error checks; `adopt_row()` returns `0` on `SQLITE_BUSY` (wiping active time); `tracker_recover()` performs N separate auto-commit transactions; WAL mode is never enabled on `betterstats.db`. (2) `daemon.c` has a check-then-write PID race without `flock()`, and `fopen("w")` truncation causes a concurrent `active_daemon_pid()` to parse `0` and `unlink(PIDFILE)`. (3) Multiple SQLite read helpers ignore `sqlite3_step` errors and return partial/zeroed data with rc `0`.
- **Impact:** Duplicate daemons racing on `betterstats.db`, corrupted mid-split rows on `SQLITE_BUSY`/`ENOSPC`, and silent zeroed stats on transient lock contention.
- **Root cause / vibe-code pattern:** Fire-and-forget SQLite calls and non-atomic PID handling across multiple modules.
- **Related findings:** AUD-005, AUD-014, AUD-019

### [ID: AUD-016] Missing weak symbols in `inkview/hardfp_stubs.c` silently disable dark-mode inversion and timer cleanup on hardfp
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `inkview/hardfp_stubs.c:1-43` vs `inkview/main.c:16, 24-28, 398, 1986, 2095-2098`
- **Evidence:**
  ```c
  // inkview/main.c:16, 24-28
  #pragma weak ClearTimer
  #pragma weak IvGetScreenModeInversion
  #pragma weak IvSetAppCapability
  ```
  None of these three appear in `inkview/hardfp_stubs.c` (unlike the other 7 `#pragma weak` symbols).
- **What's wrong:** When linking non-PIE `betterstats-inkview-hardfp` against dummy `build-hardfp/libinkview.so`, GNU `ld` finds no symbol in any input DSO for these weak references and resolves them statically to `0` (omitting dynamic relocations).
- **Impact:** On hard-float PocketBooks (PB1030/RK3566), `IvSetAppCapability`, `IvGetScreenModeInversion`, and `ClearTimer` permanently evaluate to `NULL`: dark mode is never supported, covers are never inverted, and timers are never cleared on exit.
- **Root cause / vibe-code pattern:** New InkView calls added to `inkview/main.c` (including in commit `d7a94f8`) without updating `inkview/hardfp_stubs.c` or running `make hardfp`.
- **Related findings:** AUD-017, AUD-018

### [ID: AUD-017] Memory leak on every live DB reload in `inkview/main.c` + bottom panel clipped by `SetClip`
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures) / F (Performance)
- **Location:** `inkview/main.c:905, 1292, 1458-1462, 1504-1505, 1704-1706`
- **Evidence:**
  ```c
  // inkview/main.c:1702-1706
  if (date_changed || sig != app.data_sig) {
      app.data_sig = sig;
      app.loaded_tab = -1;
      if (app.dialog == DIALOG_NONE) draw();
  }
  // inkview/main.c:1458-1462
  if (app.loaded_tab == TAB_OVERVIEW) bs_reading_list_free(&app.reading);
  if (app.loaded_tab == TAB_CALENDAR) bs_month_free(&app.month);
  if (app.loaded_tab == TAB_YEAR)     bs_year_books_free(&app.year_books);
  ```
  And `SetClip(0, 0, app.width, app.content_height);` at lines `905` and `1292` before `DrawPanel()` at line `1505`.
- **What's wrong:** (1) Setting `app.loaded_tab = -1` bypasses all three `bs_*_free()` calls in `load_tab()`, while `bs_load_*` immediately `memset`s the output struct—leaking every previous book array on every DB write (amplified to every 30 s by `AUD-014`!). (2) Restoring `SetClip` to `app.content_height` instead of `app.height` clips out `[app.content_height, app.height)` where `DrawPanel()` draws the system status bar.
- **Impact:** Steady heap leak while app is open + missing/unpainted PocketBook bottom panel after viewing Streak tab or Release Notes dialog.
- **Root cause / vibe-code pattern:** Introduced directly in commit `d7a94f8` without compiling or running under Valgrind/ASan or on device.
- **Related findings:** AUD-014, AUD-016, AUD-031

### [ID: AUD-018] `inkview/main.c` unchecked divide-by-zero & 32-bit alpha corruption in `draw_cover()`
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `inkview/main.c:398-406, 979, 1013, 1891-1893, 1904-1906`
- **Evidence:**
  ```c
  // inkview/main.c:1891-1893
  int cell_h = (app.content_height - grid_top - dp(16)) / calendar_rows();
  if (x >= margin && x < app.width - margin && y >= grid_top) {
      int cell = (y - grid_top) / cell_h * 7 + (x - margin) / cell_w;
  }
  ```
  ```c
  // inkview/main.c:400-402
  if (inverted)
      for (int i = 0; i < size; ++i) bitmap->data[i] = ~bitmap->data[i];
  ```
- **What's wrong:** (1) `calendar_rows()` returns `0` if `days == 0`, and `cell_h`/`row_h` can truncate to `0` on short/landscape screens (`SIGFPE` on draw or tap). (2) Bitwise-inverting all bytes of `bitmap->data` inverts alpha bytes on 32-bit PNG bitmaps (making opaque covers transparent), lacks the `global.cfg` fallback used in Qt, and does not guard `width <= 0 || height <= 0`.
- **Impact:** Crash (`SIGFPE`) on edge/empty layouts and invisible PNG covers in dark mode on InkView.
- **Root cause / vibe-code pattern:** Raw integer division without `imax(1, ...)` guards and assumption of 8-bit grayscale-only bitmaps.
- **Related findings:** AUD-016, AUD-031

### [ID: AUD-019] Silent error swallowing in `StatsBridge` causes `CalendarTab` `ch = Infinity` and blank Qt views
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures) / H (UX/product integrity)
- **Location:** `qt/src/stats_bridge.cpp:56, 301-435`, `qt/qml/CalendarTab.qml:38, 146`, `qt/qml/StreakTab.qml:119-121`
- **Evidence:**
  ```cpp
  // qt/src/stats_bridge.cpp:56, 418
  bs_context_open(&context_, stats_db_path(), explorer_db_path(), &error); // unchecked
  if (bs_load_month(context_, yearValue, monthValue, &month, &error) != 0) return {};
  ```
  ```qml
  // qt/qml/CalendarTab.qml:38, 146
  readonly property int rows: Math.ceil((m.firstWeekday + m.ndays) / 7)
  readonly property real ch: height / tab.rows
  ```
- **What's wrong:** Every `bs_error` in `StatsBridge` is discarded without logging or notifying QML. Returning `{}` makes `CalendarTab` evaluate `Math.ceil((undefined + undefined) / 7) -> 0` and `ch = height / 0 = Infinity`, and makes `StreakTab` overwrite its default `yr` with `{}` (floating month labels, no cells). InkView properly renders `draw_error()`.
- **Impact:** Database/permission errors silently render broken/empty layouts or `Infinity` coordinates in Qt instead of an error screen.
- **Root cause / vibe-code pattern:** Thin QML wrapper dropped `bs_error` rather than exposing an `errorMessage` property.
- **Related findings:** AUD-015, AUD-021

### [ID: AUD-020] `HoverHandler` + `MouseArea` conflict breaks tap-to-select heatmap tooltip in `StreakTab.qml`
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures) / H (UX/product integrity)
- **Location:** `qt/qml/StreakTab.qml:468-484`
- **Evidence:**
  ```qml
  HoverHandler {
      onHoveredChanged: {
          if (hovered) tab.activeDayIndex = index;
          else if (tab.activeDayIndex === index) tab.activeDayIndex = -1;
      }
  }
  MouseArea {
      anchors.fill: parent
      onClicked: tab.activeDayIndex = tab.activeDayIndex === index ? -1 : index;
  }
  ```
- **What's wrong:** Both handlers mutate the same `activeDayIndex` property. On mouse or touch-synthesizing QPA (`pocketbook2`), hover/press sets `activeDayIndex = index` before `onClicked` fires, causing `onClicked` to immediately toggle it back to `-1` (and pointer exit clears it to `-1`).
- **Impact:** Tapping a day cell on the heatmap fails to keep the tooltip visible.
- **Root cause / vibe-code pattern:** Combined desktop hover and touch-tap state into a single index without separating `hoveredDayIndex` from `selectedDayIndex` (introduced in commit `d7a94f8`).
- **Related findings:** AUD-021, AUD-029

### [ID: AUD-021] Missing `stats.onDataChanged` listeners on Overview/Calendar/Year tabs + hidden-tab refresh waste
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** D (Architecture & maintainability) / H (UX/product integrity)
- **Location:** `qt/qml/StreakTab.qml:138-143`, `qt/qml/OverviewTab.qml`, `qt/qml/CalendarTab.qml`, `qt/qml/YearTab.qml`
- **Evidence:** Only `StreakTab.qml:140` listens to `stats.onDataChanged`, calling `tab.refresh()` unconditionally even when `tab.visible === false`. None of the other 3 tabs subscribe.
- **What's wrong:** Qt live-refresh is wired only to `StreakTab` (and wastes full-year SQLite queries while `StreakTab` is hidden), whereas InkView live-refreshes whichever tab is currently visible.
- **Impact:** Overview, Calendar, and Year tabs stay stale in Qt until tab-switched, while hidden `StreakTab` runs DB queries on every daemon write.
- **Root cause / vibe-code pattern:** Scoped commit `d7a94f8` added `dataChanged` to `StatsBridge` but only connected `StreakTab.qml` without checking `tab.visible`.
- **Related findings:** AUD-014, AUD-019, AUD-029

### [ID: AUD-022] Synchronous network/install I/O on Qt GUI thread + `processEvents()` re-entrancy race + Back-key kills app over dialogs
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures) / H (UX/product integrity)
- **Location:** `qt/src/stats_bridge.cpp:230-296`, `qt/qml/main.qml:135-143`
- **Evidence:**
  ```cpp
  // qt/src/stats_bridge.cpp:230-235
  void StatsBridge::setUpdateState(const char *state) {
      updateState_ = QString::fromLatin1(state);
      emit updateChanged();
      QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
  }
  ```
  ```qml
  // qt/qml/main.qml:135-143
  if (event.key === Qt.Key_Back || event.key === Qt.Key_Escape || event.key === Qt.Key_Home) {
      event.accepted = true;
      if (releaseNotesDialog.visible) releaseNotesDialog.dismiss()
      else Qt.quit();
  }
  ```
- **What's wrong:** (1) `bs_update_check()` and `bs_update_install()` block the Qt main thread for tens of seconds, and `processEvents(ExcludeUserInputEvents)` still dispatches pending timers (`automaticUpdate`), allowing re-entrant mutation of `update_` with no C++ busy guard. (2) Pressing hardware `Back` while `settingsDialog`, `updateDialog`, `restartDialog`, `dayDialog`, or `monthDialog` is open quits the entire app instead of closing the dialog (opposite of InkView).
- **Impact:** UI freeze and potential state corruption during concurrent manual/auto update checks; unexpected app exits when dismissing dialogs with the Back button.
- **Root cause / vibe-code pattern:** Synchronous C API wrapped in Qt without worker thread/busy flag; Back-key handler updated only for `releaseNotesDialog`.
- **Related findings:** AUD-029, AUD-030

### [ID: AUD-023] Non-atomic in-place truncation of firmware `view.json` in `qt/src/installer.cpp`
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** E (Data & persistence)
- **Location:** `qt/src/installer.cpp:44-46, 67, 89-93`
- **Evidence:**
  ```cpp
  // qt/src/installer.cpp:67, 89-93
  if (!QFile::exists(QLatin1String(kBackup)))
      QFile::copy(QLatin1String(kViewJson), QLatin1String(kBackup));
  ...
  if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
      file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
      file.close();
  }
  ```
- **What's wrong:** `QFile::copy` return value is unchecked, and `/mnt/ext1/system/config/desktop/view.json` is truncated in-place without `QSaveFile`, write-size checking, or `fsync()`. Same non-atomic write for icon BMPs.
- **Impact:** Power loss or full flash during write corrupts PocketBook's desktop launcher configuration (`view.json`).
- **Root cause / vibe-code pattern:** Simple `QFile::Truncate` used instead of `QSaveFile` / temp-file + `rename()`.
- **Related findings:** AUD-010, AUD-015

### [ID: AUD-024] Embedded `betterstats-handler.app` script breaks on uppercase `.FB2`, partial `extensions.cfg`, and `*_with_*` engines
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `src/autostart.c:34-73`
- **Evidence:**
  ```sh
  # src/autostart.c:39-40, 52-55
  cfg="/mnt/ext1/system/config/extensions.cfg"
  [ -f "$cfg" ] || cfg="/ebrmain/config/extensions.cfg"
  case "$1" in
      *.fb2|*.fb2.zip|*.fb2.gz) fmt=fb2 ;;
      *.[cC][bB][zZ]) fmt=cbz ;;
  esac
  ```
- **What's wrong:** (1) `.FB2`/`.FB2.ZIP`/`.FB2.GZ` are matched case-sensitively, routing uppercase FB2 books to `epub`. (2) Checks only `[ -f "$cfg" ]`, never falling back to `/ebrmain/config/extensions.cfg` when user `extensions.cfg` lacks the format line. (3) Unquoted `for name in $apps` lacks `set -f` (globbing) and fails on whitespace/CRLF; `find_app` uses `[ -x ]` without `-f` (matches directories) and allows `../`. (4) Drops `argv[0]` engine selector when resolving `eink-reader_with_blink.app` to `eink-reader.app`.
- **Impact:** Uppercase FB2 files or KOReader-rewritten configs can launch the wrong reader/engine.
- **Root cause / vibe-code pattern:** `test/test_autostart.c` never executes the generated shell script (`AUD-035`).
- **Related findings:** AUD-028, AUD-035

### [ID: AUD-025] Reading-day thresholds diverge (`> 60` vs `>= 60`), per-book calendar filter drops valid days, and future-dated sessions break `streak_days`
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `src/stats_db.h:9`, `src/stats_db.c:78, 120-150`, `src/stats_model.c:1314, 1468-1472`
- **Evidence:**
  ```sql
  -- src/stats_model.c:1470-1471 (bs_load_month)
  GROUP BY 1,lower(trim(IFNULL(b.title,'?')))
  HAVING SUM(s.active_seconds)>=60 ORDER BY 1,4 DESC
  ```
  ```c
  // src/stats_db.c:143-147
  double diff = difftime(expect, day) / 86400.0;
  if (streak == 0 && diff > 1.6) break; // negative diff (future date!) does NOT break
  ```
- **What's wrong:** (1) Reading two books for 40 s each on one day (80 s total) lights up the Streak heatmap (`>= 60` per day) but disappears completely from Calendar (`>= 60` per book). (2) A single future-dated session (from RTC glitch) anchors `expect` in the future and wipes `streak_days` to `1`. (3) `streak_days` has `LIMIT 366` and ignores finished-book days counted by `bs_load_year`. (4) Session average uses `> 60` while daily counts use `>= 60`.
- **Impact:** Contradictory numbers between Overview, Streak, and Calendar tabs; broken current streak after any clock jump.
- **Root cause / vibe-code pattern:** Independent SQL queries written per tab without a shared reading-day definition.
- **Related findings:** AUD-004, AUD-013

### [ID: AUD-026] EPUB/FB2/CBZ cover extraction defects (un-decoded `%20` hrefs, broken XML parser, `__MACOSX` CBZ bug, FB2 leaks & unvalidated cache keys)
- **Severity:** HIGH
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures) / C (Security)
- **Location:** `src/stats_model.c:372-415, 444-495, 550-680, 742-955`
- **Evidence:**
  ```c
  // src/stats_model.c:655 (extract_cbz_cover)
  if (!have_best || strcasecmp(stat.m_filename, best_name) < 0)
  // src/stats_model.c:948 (resolve_cover — unvalidated remembered key + 1-digit storageid)
  const char *hash = remembered[0] && remembered[1] ? remembered + 1 : remembered;
  ```
- **What's wrong:** (1) `extract_epub_cover` never percent-decodes OPF `href` (`%20`/UTF-8 paths fail), `xml_attr` breaks on spaces inside quoted values, and `opf_cover_href` doesn't skip XML comments. (2) `extract_cbz_cover` picks `__MACOSX/._001.jpg` before `001.jpg` (`'_'` < `'a'`, and before `a-z` folders). (3) `extract_fb2_cover` leaks 0-byte `zip_entry` buffers, calls `free()` instead of `mz_free()`, checks only `l:href`/`xlink:href`, uses case-sensitive `content-type`, and buffers up to ~40 MiB peak RAM. (4) `resolve_cover()` uses `remembered` from `books.cover` without `safe_cache_key()`, assumes 1-digit `storageid` (`remembered + 1`), matches by `lower(trim(title))` instead of `book_id`, and invokes `extract_epub_cover()` on `.pdf`/`.mobi`/`.txt`.
- **Impact:** Missing/corrupt book covers on real-world EPUBs, CBZs, and FB2s; high RAM spikes on e-ink devices; minor path-traversal risk if `betterstats.db` is tainted.
- **Root cause / vibe-code pattern:** Hand-rolled XML/archive parsers without real-world ebook corpus testing.
- **Related findings:** AUD-006, AUD-009

---

### MEDIUM

### [ID: AUD-027] Unchecked `sqlite3_column_text()` NULL returns & `percent` unclamped & unread-book desync
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `src/tracker.c:58, 134-136`, `src/stats_model.c:892, 993, 1018, 1167, 1272, 1495`, `src/tracker.c:235, 464`
- **Evidence:** `src/tracker.c:58` passes `sqlite3_column_text(st, 1)` directly to `strcmp()`; `src/stats_model.c:1167` computes `out->percent = (int)(progress * 100 + 0.5)` without clamping to `[0, 100]` despite clamping `read_pages <= npage` right below; `finished_books()` unions `betterstats.db` `completed=1` rows even if `explorer-3.db` now has `completed=0`; `insert_session` uses `prev_pages_end` across gaps and `cur_row_moved` lets TOC jumps inflate the page-time ceiling.
- **Impact:** Crash on SQLite OOM, `>100%` progress bars on bad metadata, unmarking a book unread fails to remove it from finished counts, and TOC jumps inflate pace/ceiling.
- **Root cause / vibe-code pattern:** Missing defensive guards across data-conversion boundaries.
- **Related findings:** AUD-009, AUD-012

### [ID: AUD-028] `autostart.c`, `file_handler_config.c`, and `activate-release` edge-case & atomicity defects
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures) / C (Security)
- **Location:** `src/autostart.c:113-132, 248-257, 357-419`, `src/file_handler_config.c:32-47, 106-143`, `packaging/activate-release:6-21`
- **Evidence:** `src/file_handler_config.c:114` rejects exactly 64 handlers (off-by-one); `handler_ready` (`:140`) is false-positive when no stock reader exists; `src/autostart.c` skips `X_OK` check, ignores `chmod()` failure, misses `mkdir` for `/mnt/ext1/system/config`, writes `autostart-disabled` before `apply_autostart()` succeeds, and leaves predictable PID temp files without `O_EXCL`/`O_NOFOLLOW`; `activate-release` uses `[ -x ]` (accepts directories), allows `-v1` (rejected by `safe_name()`), and omits `sync` before `mv`.
- **Impact:** Silent autostart desync on fresh devices or non-executable handlers; potential 0-byte `current` pointer on power loss during activation.
- **Root cause / vibe-code pattern:** Missing negative-path and POSIX edge-case tests.
- **Related findings:** AUD-002, AUD-024, AUD-035

### [ID: AUD-029] Qt UI bugs: date rollover, `InvertedCoverProvider` empty URLs, non-modal dialogs, `YearTab` overflow, `StreakTab` landscape overlap, misleading Settings errors
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures) / H (UX/product integrity)
- **Location:** `qt/qml/StreakTab.qml:148-152, 413-420`, `qt/qml/CalendarTab.qml:11-12, 196, 244`, `qt/qml/YearTab.qml:10-12, 186, 239`, `qt/qml/main.qml:370-453`, `qt/src/main.cpp:37-45`, `qt/src/stats_bridge.cpp:205-248`
- **Evidence:** (1) `CalendarTab`/`YearTab` freeze `thisYear`/`thisMonth` at launch; `StreakTab` `dayRolloverTimer` ignores day changes (`getDate()`). (2) `InvertedCoverProvider` receives `"image://inverted-cover/"` for every coverless book in dark mode (null `QImage` errors) and ignores `requestedSize`. (3) `dayDialog`/`monthDialog` live inside tab `FocusScope`, leaving header/tabBar clickable underneath. (4) `YearTab` mini-covers lack `clip: true` and overflow off-screen. (5) `StreakTab` bottom-anchored heatmap overlaps `headBlock` on short/landscape screens (both Qt and InkView). (6) `setAutomaticUpdates`/`bs_update_restart` failures map to `"The update could not be installed"`, and Autostart disable failure is hidden when `enabled === true`.
- **Impact:** Degraded UX across dark mode, landscape/long-running sessions, and error states.
- **Root cause / vibe-code pattern:** Incremental QML edits without device/responsive matrix testing.
- **Related findings:** AUD-020, AUD-021, AUD-022

### [ID: AUD-030] `bs_update_version_compare()`, `bs_update_restart()`, `bs_update_parse_release()`, and `updater.c` temp/lock hazards
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures) / C (Security)
- **Location:** `src/updater.c:63-101, 123-161, 329-372, 390-406, 478-485, 548-568, 712-727`
- **Evidence:** `bs_update_version_compare("v2.0.0-dirty", "v1.2.4")` returns `-1` (offers downgrade); `bs_update_restart()` leaks all parent FDs, races via `sleep(2)`, calls `getenv`/`setenv` after `fork()` in multithreaded Qt; `bs_update_parse_release()` treats missing/`"true"` string `draft`/`prerelease` as `0`; `path_join()` silently returns `""` on overflow; predictable temp files lack `O_EXCL`/lock; `app.log` grows unbounded.
- **Impact:** Dev builds prompt downgrades; flaky restarts after update; potential deadlock/FD contention on slow e-ink hardware.
- **Root cause / vibe-code pattern:** C POSIX fork/exec and JSON parsing shortcuts without integration tests.
- **Related findings:** AUD-002, AUD-007, AUD-010

### [ID: AUD-031] InkView UI defects: hit-test/pagination errors, `dp()` scaling breakage on PB1030/landscape, `continue_automatic_update` exit race, Qt parity gaps
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures) / H (UX/product integrity)
- **Location:** `inkview/main.c:181-184, 1232, 1284, 1311-1318, 1395-1486, 1723-1748, 1845-1968, 2053-2093`
- **Evidence:** (1) Calendar right-edge remainder pixels map to Monday of next week (`(x - margin) / cell_w == 7`). (2) Detail dialog paginates by `visible_rows` while indicator counts 1 row/page (`1/4` -> `4/4`) and captions overlap the indicator. (3) Hardware keys act behind open Settings/Day/Month dialogs. (4) `dp()` scales purely by `app.width / 632`, inflating UI 2.94× on PB1030 / landscape and colliding `settings_layout`'s fixed `update_y` with `check_y`. (5) `continue_automatic_update` timer is not cleared on `EVT_EXIT` and lacks `app.exiting` check. (6) InkView Settings lacks update status text & `"Install update"` button present in Qt.
- **Impact:** Mis-taps, broken landscape/large-screen layouts, and potential use-after-free on fast exit after dismissing release notes.
- **Root cause / vibe-code pattern:** Manual pixel math duplicated in a 2,133-line single-file UI without layout abstractions.
- **Related findings:** AUD-016, AUD-017, AUD-018

### [ID: AUD-032] Daemon robustness: `daemon_pid_matches()` ignores `argv[0]`, `SIGTERM` vs `select()` 30 s race, and `inotify` lost after USB remount
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `src/daemon.c:25-41, 78-85, 100-149, 180-195`
- **Evidence:** `daemon_pid_matches()` checks only `argv[1] == "--daemon"` (ignoring `argv[0]`); `SIGTERM` arriving before `select()` blocks for 30 s while `stop_daemon()` times out after 5 s; `wait_for_library_change()` discards `IN_UNMOUNT`/`IN_IGNORED` events after USB mode without re-adding the watch and omits `wfd < FD_SETSIZE`.
- **Impact:** `stop_daemon()` intermittently fails during OTA updates; inotify tracking permanently degrades to 30 s polling after every USB connection; risk of killing an unrelated `--daemon` process on PID reuse.
- **Root cause / vibe-code pattern:** Simplified signal/PID/inotify loop without `pselect`/self-pipe or event inspection.
- **Related findings:** AUD-015, AUD-030

### [ID: AUD-033] Build reproducibility, cross-platform portability, and CRLF shell-script checkout defects
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** G (DevEx, build & operations)
- **Location:** `Makefile:1-131`, `CMakeLists.txt:1-62`, `tools/Dockerfile.hardfp:1-6`, `.gitattributes` (missing), `docs/BUILDING.md:12-18`
- **Evidence:** (1) No `.gitattributes`: `packaging/activate-release` and `test/test_launcher.sh` check out with CRLF on Windows (`i/lf w/crlf`), breaking Linux `/bin/sh` if packaged from Windows. (2) Unpinned Docker image (`ghcr.io/fstanis/pocketbook-sdk-qt6-builder`), unpinned `git clone --depth 1` SDK, unpinned `debian:bookworm-slim`, unused `zlib1g-dev` in `Dockerfile.hardfp`. (3) macOS-specific `shasum -a 256`, `DEVICE := /Volumes/PB710`, Linux-only `-rdynamic`, missing `zip`/`shasum` in `docs/BUILDING.md`, no Windows build path. (4) `make test` links host `-lsqlite3` instead of vendored `qt/third_party/sqlite3.c`; `CMakeLists.txt` lacks `-Wall -Wextra` and `CMAKE_C_STANDARD`.
- **Impact:** Non-reproducible builds, broken Linux/Windows packaging, and host-test vs device SQLite divergence.
- **Root cause / vibe-code pattern:** Written interactively on a single macOS machine with no CI pipeline.
- **Related findings:** AUD-001, AUD-034, AUD-035

### [ID: AUD-034] Outdated vendored `miniz` (3.0.0) and `sqlite3` (3.45.1) + misplaced `qt/third_party/` directory
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** C (Security) / D (Architecture & maintainability)
- **Location:** `qt/third_party/miniz.h:4`, `qt/third_party/sqlite3.h:146`, `CMakeLists.txt:30-31, 54-55`
- **Evidence:** `miniz.c 3.0.0` (2022) and `SQLITE_VERSION "3.45.1"` (2024-01-30) live inside `qt/third_party/` despite being compiled into the Qt-free InkView binaries and host tests.
- **Impact:** `miniz 3.0.0` parses untrusted EPUB/CBZ/OTA ZIP archives without 3.0.2+ bug/security fixes; misleading folder structure.
- **Root cause / vibe-code pattern:** Early Qt-only prototype expanded to InkView without relocating shared vendor code.
- **Related findings:** AUD-006, AUD-033

### [ID: AUD-035] Severe test blind spots & broken `test/include/sys/inotify.h` stub
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** A (Fake or incomplete work) / G (DevEx, build & operations)
- **Location:** `test/test_updater.c`, `test/test_autostart.c`, `test/test_daemon.c`, `test/test_stats_model.c`, `test/test_tracker.c`, `test/test_launcher.sh`, `test/include/sys/inotify.h:13-18`
- **Evidence:** 0% coverage of `bs_update_install()` (149 lines), `handler_script` execution, `bs_load_reading_books()`, `.fb2.gz`/`.fb2.zip`, `__MACOSX` CBZs, and `test_daemon.c` tracking loop; `test/include/sys/inotify.h` leaks `fds[1]` and ignores `IN_NONBLOCK` (deadlocking if ever written to); `test_tracker.c:529-544` uses wall-clock `'now'` (flaky across midnight/DST).
- **Impact:** Critical defects (`AUD-002`, `AUD-003`, `AUD-005`, `AUD-006`, `AUD-010`, `AUD-024`) shipped undetected.
- **Root cause / vibe-code pattern:** Tests added selectively for happy paths without coverage measurement.
- **Related findings:** AUD-001, AUD-002, AUD-006, AUD-024

### [ID: AUD-036] Performance & flash-wear hotspots across UI and SQLite queries
- **Severity:** MEDIUM
- **Confidence:** CONFIRMED
- **Category:** F (Performance) / E (Data & persistence)
- **Location:** `inkview/main.c:368-395`, `qt/src/inkview_bridge.cpp:40-54`, `qt/src/stats_bridge.cpp:58-154`, `qt/qml/StreakTab.qml:435-485`, `src/stats_model.c:1091, 1182-1277`, `src/tracker.c:6-36`
- **Evidence:** (1) InkView `cached_cover` is a single slot (Calendar/Year redraws re-decode up to 31+ JPEGs/PNGs from flash every frame, and caches `NULL` failures). (2) `isScreenInverted()` re-runs `dlsym` and re-parses `global.cfg` from disk every 2 s on older firmware. (3) `bs_load_reading_books()` calls `stats_overall()` (9 full-table scans) per book lacking book speed (N+1); `sessions` lacks an `end_time` index; `bs_context_open()` runs a `BEGIN IMMEDIATE` write transaction on UI open. (4) `StreakTab.qml` eagerly instantiates ~1,460 QML items on startup while hidden. (5) `StatsBridge` uses leading-edge throttle instead of trailing debounce and polls `checkDataModified()` every 2 s redundantly.
- **Impact:** Sluggish e-ink tab switching, higher battery drain, and lock contention between UI and daemon.
- **Root cause / vibe-code pattern:** Prototype-grade caching and querying never profiled on low-CPU e-ink hardware.
- **Related findings:** AUD-014, AUD-015, AUD-021

---

### LOW

### [ID: AUD-037] Fragile English-string contracts, raw error-code literals, and duplicated helpers
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** D (Architecture & maintainability)
- **Location:** `src/autostart.c:288-295`, `qt/qml/main.qml:386-453`, `inkview/main.c:1357-1359, 1553-1575`, `src/stats_db.c:17-32`, `src/stats_model.c:167-180`
- **Evidence:** Both UIs branch on exact English strings (`"KOReader association detected"`, `"Another reader is registered"`); `main.qml` hardcodes `-1..-7` magic ints instead of named error keys; `parse_date()`, `open_explorer()`, and `read_file()` are copy-pasted across files with subtly different validation (`stats_db.c`'s `parse_date` accepts `2024-02-31`).
- **Impact:** Silent UI regression on any wording or enum edit.
- **Root cause / vibe-code pattern:** Separate modules/sessions writing ad-hoc helpers instead of shared utilities and typed enums.
- **Related findings:** AUD-029, AUD-031

### [ID: AUD-038] Dead code, unused SQL queries, and stale hardcoded release notes `"v1.3.2"`
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** D (Architecture & maintainability)
- **Location:** `src/updater.c:33-41`, `qt/src/stats_bridge.h:28`, `src/stats_model.h:26, 34-35, 92`, `src/stats_db.c:100-116, 191`, `inkview/hardfp_stubs.c:10`
- **Evidence:** `release_notes_version = "v1.3.2"` is hardcoded; `StatsBridge::currentBook()`, `bs_load_current_book()`, `stats_book()`, `STUB(Dialog3)`, `bs_book.source_path`, `overall_stats.week_pages`, and `bs_overall.{today_pages, week_secs}` are unused in production UI (yet `stats_overall()` executes 3 wasted SQL queries for `books_total`, `books_finished`, and `week_pages` on every call).
- **Impact:** Maintenance clutter, wasted SQL scans, and stale/hidden release notes on fork releases.
- **Root cause / vibe-code pattern:** Features evolved (`readingBooks()` replaced `currentBook()`, `bs_load_overall()` replaced `stats_overall()` book counts) without removing superseded code.
- **Related findings:** AUD-007, AUD-036

### [ID: AUD-039] Minor C/QML boundary & hygiene defects
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `src/paths.c:7, 13`, `src/daemon.c:17, 152`, `src/tracker.c:34-35, 210-220`, `qt/src/stats_bridge.cpp:32-36`, `qt/src/installer.cpp:15-26`, `qt/qml/PanelDialog.qml:70-75`, `qt/qml/CalendarTab.qml:23-32, 122, 189`, `qt/qml/OverviewTab.qml:286`, `qt/qml/YearTab.qml:138`, `qt/qml/StreakTab.qml:97-105, 232, 306`, `inkview/main.c:1465, 2002`
- **Evidence:** `paths.c` treats `BETTERSTATS_DB=""` as valid (opens temporary DB) instead of checking `*path`; `daemon.c` leaves stdio FDs open after `setsid()`; `MIGRATE` uses `SELECT *`; `local_day_start()` ignores `mktime()` `-1`; `bookMap()` slices `date` without length check; `CalendarTab` has no lower year bound (fails `< 1970`) and uses German `"15. April"` format in English mode; `OverviewTab` donut `frac` unclamped; `PanelDialog` `closeBox` (`48dp`) overflows `titleBar` (`40dp`); `StreakTab` unpluralized `"1 READING DAYS"`; InkView `load_tab()` overwrites `EVT_INIT` open error message.
- **Impact:** Edge-case glitches, minor visual misalignments, and harder diagnostics.
- **Root cause / vibe-code pattern:** Lack of static analysis (`-Wall -Wextra`, `qmllint`) and edge-case checklist.
- **Related findings:** AUD-029, AUD-031

### [ID: AUD-040] `bs_load_year(ctx, year, ...)` always populates `month_*` for the current month and fails if `explorer-3.db` is briefly unavailable
- **Severity:** LOW
- **Confidence:** CONFIRMED
- **Category:** B (Correctness & runtime failures)
- **Location:** `src/stats_model.c:1303-1425`
- **Evidence:** `bs_load_year()` uses `current_local_ym(&now_year, &now_month)` for `month_days_read`/`month_seconds` regardless of `year`, and aborts with `-1` if `finished_books()` cannot open `explorer-3.db` even though local `betterstats.db` has all session/book history.
- **Impact:** Calling `bs_load_year()` for historical years mixes current-month stats into historical structs; transient lock on `explorer-3.db` blanks the entire Streak tab.
- **Root cause / vibe-code pattern:** Month stats piggybacked onto `bs_load_year()` in commit `d7a94f8`.
- **Related findings:** AUD-019

---

### INFO

### [ID: AUD-041] Outdated screenshots, `README.md` feature copy, and minor Qt/InkView copy drift
- **Severity:** INFO
- **Confidence:** CONFIRMED
- **Category:** A (Fake or incomplete work) / H (UX/product integrity)
- **Location:** `README.md:16, 19, 21`, `docs/images/overview.png`, `docs/images/streak.png`, `qt/qml/main.qml:267, 434-438`, `inkview/main.c:1451-1454`, `docs/KOREADER.md:29`
- **Evidence:** `README.md` says "pages per minute" (UI displays "Pages per hour"), "no scrolling" (`StreakTab` now scrolls horizontally), and describes the old 2-counter Streak tab; `docs/*.png` predate commits `a4f9350`/`d7a94f8`; `docs/KOREADER.md:29` claims `make test` passes despite missing `BetterStats.app`; Settings Autostart copy has minor phrasing differences between Qt and InkView.
- **Impact:** Documentation and screenshots misrepresent current UI and test state.
- **Root cause / vibe-code pattern:** Docs not updated alongside code changes.
- **Related findings:** AUD-001, AUD-011

---

## Open Questions for the Human Owner

1. **OTA Update Target (`AUD-007`):** Should OTA updates be repointed to `Lithexf/ereader--better-2-stats`, or disabled/made opt-in until you publish signed GitHub releases?
2. **Reading-Time Tracking Model (`AUD-004`, `AUD-011`):** Do you want to implement true reader-process / foreground / keylock detection in `src/daemon.c` (as `README.md` already claims, requiring PocketBook device testing on `/proc` & InkView/keylock signals), OR keep the simpler `inotify` model and update `README.md` + stop crediting closed-book time via `/proc` `eink-reader.app` presence?
3. **Target Device Matrix (`AUD-016`, `AUD-031`):** Which PocketBook models/firmwares are you actually targeting (e.g., PB710 Era Lite softfp only, or also PB1030 hardfp / landscape / older firmware)?
4. **Build Environment (`AUD-033`):** Will you build and test via **WSL2 + Docker Desktop** on Windows, or GitHub Actions CI (Linux runner) producing release ZIPs automatically?
5. **Day Threshold Consistency (`AUD-025`):** Should a "reading day" (Streak, Heatmap, Calendar) require `>= 60 s` total per day or strictly `> 60 s` (matching `MIN_SESSION_SECONDS` for `avg_session_min`)? And should marking a book finished without reading time still count as a reading day for `current_streak`?

---

## What Was NOT / Could NOT Be Verified

- **Actual compilation & binary execution:** No host C/C++ compiler (`gcc`/`clang`/`cl`), `make`, `cmake`, `docker`, or installed WSL distro exists on this Windows host. All findings were verified via forensic source inspection, Python 3.45.3 SQLite query execution, and lexer-level syntax verification.
- **On-device PocketBook firmware behavior:** `com.pocketbook.controls` QML runtime APIs, `pocketbook2` QPA touch/hover synthesis (`AUD-020`), `libinkview.so` actual runtime `SetClip`/`DrawPanel` interaction (`AUD-017` marked `LIKELY` for `DrawPanel` clip behavior), `QuickDownloadExt3` TLS/redirect behavior (`AUD-007`), and `explorer-3.db` multi-profile schemas could not be executed against real hardware.
- **Upstream `packaging/BetterStats.app` original contents:** Not present in git history (squashed 1-commit baseline `91a2622`); its required contract is fully recoverable from `test/test_launcher.sh`, `README.md`, `docs/BUILDING.md`, and `qt/src/main.cpp`.
