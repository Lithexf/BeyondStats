# Raw Audit Notes — Updater, Crypto, Autostart & Packaging

Captured from read-only subagent `Updater & Security Auditor` (`cdd21c68`) for Phase 2 independent verification:

- **SEC-01 [CRITICAL]**: `BetterStats.app` and `activate-release` excluded from `SHA256SUMS` (`Makefile:103`), and `copy_digest()` (`src/updater.c:304-308`) accepts null/absent GitHub digest. Both shell scripts are executed without integrity verification.
- **SEC-02 [HIGH]**: `bs_sha256_check()` (`src/sha256.c:139-165`) allows `../` path traversal + special-file DoS + completeness bypass (`return checked > 0` without verifying required release files).
- **SEC-03 [HIGH]**: `src/updater.c:29-30,252-287,364-366` hardcoded upstream repo `nikljuel/better-stats`, no TLS pinning/redirect-downgrade control, unbounded RAM download into signed `int size`.
- **SEC-04 [LOW]**: `bs_update_install()` (`src/updater.c:562-567`) doesn't re-validate `asset_url` or reject downgrades.
- **SEC-05 [MEDIUM]**: Predictable temp files without `O_EXCL`/`O_NOFOLLOW`, TOCTOU between SHA-256 and `mz_zip_reader_init_file`, no updater concurrency lock.
- **SEC-06 [MEDIUM]**: Unquoted `$apps` globbing without `set -f`, `../` traversal and `[ -x ]` matching directories in `handler_script` (`src/autostart.c:43-68`).
- **BUG-01 [CRITICAL]**: `bs_update_install()` (`src/updater.c:632-655`) never calls `chmod(..., 0755)` on extracted ELFs/scripts (`miniz.c:5228` uses `fopen("wb")` -> `0644`), breaking `activate-release` `[ -x ]` and `BetterStats.app`.
- **BUG-02 [HIGH]**: Cross-filesystem `rename()` (`EXDEV`) between `update_root()` and `install_root()`, plus non-atomic overwrite of `BetterStats.app` & `activate-release` BEFORE `run_activator()` with no rollback.
- **BUG-03 [MEDIUM]**: `bs_update_version_compare()` (`src/updater.c:123-161`) treats `-dirty`/dev versions as older than any semver release -> offers downgrades.
- **BUG-04 [MEDIUM]**: `bs_update_restart()` (`src/updater.c:712-727`) inherits all parent FDs, uses `sleep(2)` race, calls `getenv`/`setenv` after `fork()` in multithreaded Qt process, doesn't retry `waitpid` on `EINTR`.
- **BUG-05 [MEDIUM]**: `bs_update_parse_release()` misparses null/string `draft`/`prerelease`, `CAST(... AS INTEGER)` coercion, `path_join()` silent empty string, unbounded `read_file()`, unbounded `app.log`.
- **BUG-06 [LOW]**: Hardcoded `release_notes_version = "v1.3.2"` (`src/updater.c:33`).
- **BUG-07 [MEDIUM]**: `bs_sha256_check()` rejects `*filename` binary mode and uppercase hex, ignores `ferror()`.
- **BUG-08 [HIGH]**: `handler_script` (`src/autostart.c:34-73`) misses uppercase `.FB2`, breaks partial-override fallback when user `extensions.cfg` lacks format, loses `argv[0]` engine selector on `*_with_*`.
- **BUG-09 [MEDIUM]**: `src/autostart.c` ignores `chmod` errors, skips `X_OK` check in `bs_autostart_get`, misses parent `mkdir` for `USER_EXTENSIONS`, desyncs preference on failure, leaves stale copied entries on disable.
- **BUG-10 [MEDIUM]**: `src/file_handler_config.c` 64-handler off-by-one, `handler_ready` false positive without stock reader, single-line match only, whitespace breaks `stock_reader()`.
- **PKG-01 [CRITICAL]**: `packaging/BetterStats.app` missing from repo.
- **PKG-02 [MEDIUM]**: `packaging/activate-release` `[ -x ]` accepts directories, allows `-v1`, no `sync` before `mv`, no `SHA256SUMS` check.
- **PKG-03 [MEDIUM]**: Missing `.gitattributes` causes CRLF line endings in shell scripts on Windows.
- **PKG-04 [MEDIUM]**: `Makefile` portability (`shasum`, `-rdynamic`, macOS `/Volumes/PB710`, unpinned Docker/SDK, colliding `/tmp/bs_*`).
- **TEST-01..05 [HIGH/MEDIUM]**: 0% coverage of `bs_update_install()`, `handler_script` never executed, `test_sha256` / `test_file_handler_config` / `test_launcher.sh` blind spots.
