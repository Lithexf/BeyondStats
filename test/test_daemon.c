#define _GNU_SOURCE
#include "daemon.h"
#include "tracker.h"

#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define TEST_DIR "/tmp/bs_daemon_test"
#define PROC_DIR TEST_DIR "/proc"
#define STATS_DB_TEST TEST_DIR "/stats.db"
#define EXPLORER_DB_TEST TEST_DIR "/explorer.db"
#define MOCK_READER_PID 99999

static void write_cmdline_args(pid_t pid, const char *arg0, const char *arg1)
{
    char directory[128];
    char path[160];
    snprintf(directory, sizeof(directory), PROC_DIR "/%d", (int)pid);
    assert(mkdir(directory, 0755) == 0 || errno == EEXIST);
    snprintf(path, sizeof(path), "%s/cmdline", directory);
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    assert(fwrite(arg0, 1, strlen(arg0) + 1, file) == strlen(arg0) + 1);
    if (arg1)
        assert(fwrite(arg1, 1, strlen(arg1) + 1, file) == strlen(arg1) + 1);
    assert(fclose(file) == 0);
}

static void write_exe_link(pid_t pid, const char *target)
{
    char directory[128];
    char path[160];
    snprintf(directory, sizeof(directory), PROC_DIR "/%d", (int)pid);
    assert(mkdir(directory, 0755) == 0 || errno == EEXIST);
    snprintf(path, sizeof(path), "%s/exe", directory);
    unlink(path);
    assert(symlink(target, path) == 0);
}

static void write_proc_stat(pid_t pid, unsigned long utime, unsigned long stime)
{
    char directory[128];
    char path[160];
    snprintf(directory, sizeof(directory), PROC_DIR "/%d", (int)pid);
    assert(mkdir(directory, 0755) == 0 || errno == EEXIST);
    snprintf(path, sizeof(path), "%s/stat", directory);
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    fprintf(file, "%d (eink-reader.app) S 1 1 1 0 -1 4194304 10 0 0 0 %lu %lu 0 0 20 0 1 0 100\n",
            (int)pid, utime, stime);
    assert(fclose(file) == 0);
}

static void write_proc_status(pid_t pid, unsigned long vcsw)
{
    char directory[128];
    char path[160];
    snprintf(directory, sizeof(directory), PROC_DIR "/%d", (int)pid);
    assert(mkdir(directory, 0755) == 0 || errno == EEXIST);
    snprintf(path, sizeof(path), "%s/status", directory);
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    fprintf(file,
            "Name:\teink-reader.app\n"
            "State:\tS (sleeping)\n"
            "voluntary_ctxt_switches:\t%lu\n"
            "nonvoluntary_ctxt_switches:\t5\n",
            vcsw);
    assert(fclose(file) == 0);
}

static void remove_cmdline(pid_t pid)
{
    char directory[128];
    char path[160];
    snprintf(directory, sizeof(directory), PROC_DIR "/%d", (int)pid);
    snprintf(path, sizeof(path), "%s/cmdline", directory);
    unlink(path);
    snprintf(path, sizeof(path), "%s/stat", directory);
    unlink(path);
    snprintf(path, sizeof(path), "%s/status", directory);
    unlink(path);
    snprintf(path, sizeof(path), "%s/exe", directory);
    unlink(path);
    rmdir(directory);
}

static double elapsed(const struct timespec *start, const struct timespec *end)
{
    return (double)(end->tv_sec - start->tv_sec)
        + (double)(end->tv_nsec - start->tv_nsec) / 1000000000.0;
}

static void sql_exec(sqlite3 *db, const char *sql)
{
    char *err = NULL;
    if (sqlite3_exec(db, sql, NULL, NULL, &err) != SQLITE_OK) {
        fprintf(stderr, "FAIL sql: %s\n%s\n", err ? err : "?", sql);
        sqlite3_free(err);
        exit(1);
    }
}

static long sql_q1(const char *db_path, const char *sql)
{
    sqlite3 *db = NULL;
    assert(sqlite3_open_v2(db_path, &db, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK);
    sqlite3_busy_timeout(db, 1000);
    sqlite3_stmt *st = NULL;
    long val = -999;
    assert(sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK);
    if (sqlite3_step(st) == SQLITE_ROW)
        val = (long)sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    sqlite3_close(db);
    return val;
}

static pid_t spawn_daemon(const char *exe)
{
    pid_t child = fork();
    assert(child >= 0);
    if (child == 0) {
        execl(exe, exe, "--daemon", (char *)NULL);
        _exit(127);
    }
    write_cmdline_args(child, "/mnt/ext1/applications/beyondstats/beyondstats-inkview-softfp",
                       "--daemon");
    return child;
}

static void wait_for_pidfile(void)
{
    for (int i = 0; i < 200 && access(PIDFILE, F_OK) != 0; ++i)
        usleep(10 * 1000);
    assert(access(PIDFILE, F_OK) == 0);
}

static int read_pidfile_val(void)
{
    FILE *f = fopen(PIDFILE, "r");
    if (!f)
        return 0;
    int pid = 0;
    if (fscanf(f, "%d", &pid) != 1)
        pid = 0;
    fclose(f);
    return pid;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--daemon") == 0)
        return run_daemon();

    mkdir(TEST_DIR, 0755);
    mkdir(PROC_DIR, 0755);
    unlink(PIDFILE);
    unlink(LEGACY_PIDFILE);
    unlink(STATS_DB_TEST);
    unlink(STATS_DB_TEST "-wal");
    unlink(STATS_DB_TEST "-shm");
    unlink(EXPLORER_DB_TEST);
    remove_cmdline(MOCK_READER_PID);

    /* Empty env variables must fall back to compiled defaults (AUD-039). */
    assert(setenv("BEYONDSTATS_DB", "", 1) == 0);
    assert(setenv("BEYONDSTATS_EXPLORER_DB", "", 1) == 0);
    assert(strcmp(stats_db_path(), STATS_DB) == 0);
    assert(strcmp(explorer_db_path(), EXPLORER_DB) == 0);

    /* Unrelated process with --daemon arg must NOT be matched or killed. */
    {
        pid_t dummy = fork();
        assert(dummy >= 0);
        if (dummy == 0) {
            sleep(30);
            _exit(0);
        }
        write_cmdline_args(dummy, "/usr/bin/other-service", "--daemon");
        FILE *pf = fopen(PIDFILE, "wb");
        assert(pf != NULL);
        fprintf(pf, "%d\n", (int)dummy);
        assert(fclose(pf) == 0);

        assert(stop_daemon() == 0);
        assert(kill(dummy, 0) == 0); /* Still alive: not mistaken for beyondstats */
        kill(dummy, SIGKILL);
        waitpid(dummy, NULL, 0);
        remove_cmdline(dummy);
    }

    FILE *explorer = fopen(EXPLORER_DB_TEST, "wb");
    assert(explorer != NULL && fclose(explorer) == 0);
    assert(setenv("BEYONDSTATS_DB", STATS_DB_TEST, 1) == 0);
    assert(setenv("BEYONDSTATS_EXPLORER_DB", EXPLORER_DB_TEST, 1) == 0);
    unsetenv("BEYONDSTATS_POLL_SECONDS");

    /* Test 1: Singleton lock + fast SIGTERM (< 1.0 s) across repeated cycles. */
    for (int cycle = 0; cycle < 3; ++cycle) {
        pid_t child = spawn_daemon(argv[0]);
        wait_for_pidfile();
        usleep(150 * 1000); /* Let the daemon block in poll(). */
        assert(read_pidfile_val() == (int)child);

        if (cycle == 0) {
            /* Concurrent second daemon must exit 0 immediately without replacing PIDFILE. */
            pid_t dup = fork();
            assert(dup >= 0);
            if (dup == 0) {
                execl(argv[0], argv[0], "--daemon", (char *)NULL);
                _exit(127);
            }
            int dup_status = 0;
            assert(waitpid(dup, &dup_status, 0) == dup);
            assert(WIFEXITED(dup_status) && WEXITSTATUS(dup_status) == 0);
            assert(kill(child, 0) == 0);
            assert(read_pidfile_val() == (int)child);
        }

        struct timespec start, end;
        assert(clock_gettime(CLOCK_MONOTONIC, &start) == 0);
        int stopped = stop_daemon();
        assert(clock_gettime(CLOCK_MONOTONIC, &end) == 0);
        if (stopped != 0)
            kill(child, SIGKILL);

        int status = 0;
        assert(waitpid(child, &status, 0) == child);
        remove_cmdline(child);
        assert(stopped == 0);
        assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
        assert(elapsed(&start, &end) < 1.0);
        assert(access(PIDFILE, F_OK) != 0);
    }

    /* Test 2: Reader-close flush & zero phantom time while eink-reader is closed. */
    unlink(STATS_DB_TEST);
    unlink(STATS_DB_TEST "-wal");
    unlink(STATS_DB_TEST "-shm");
    unlink(EXPLORER_DB_TEST);
    {
        sqlite3 *exp = NULL;
        assert(sqlite3_open(EXPLORER_DB_TEST, &exp) == SQLITE_OK);
        sql_exec(exp,
                 "CREATE TABLE books_impl (id INTEGER PRIMARY KEY, title TEXT, author TEXT);"
                 "CREATE TABLE files (book_id INTEGER, storageid INTEGER, fast_hash BLOB);"
                 "CREATE TABLE books_settings (bookid INTEGER, profileid INTEGER,"
                 " position TEXT, position_ts INTEGER, cpage INTEGER, npage INTEGER,"
                 " opentime INTEGER, completed INTEGER, completed_ts INTEGER);");
        long t0 = (long)time(NULL) - 10;
        char sql[512];
        snprintf(sql, sizeof sql,
                 "INSERT INTO books_impl VALUES (7,'DaemonBook','Author');"
                 "INSERT INTO files VALUES (7,1,x'aabb');"
                 "INSERT INTO books_settings VALUES (7,1,'p',%ld,10,300,%ld,0,0);",
                 t0, t0);
        sql_exec(exp, sql);
        sqlite3_close(exp);
    }

    assert(setenv("BEYONDSTATS_POLL_SECONDS", "1", 1) == 0);
    write_cmdline_args(MOCK_READER_PID, "/ebrmain/bin/eink-reader.app",
                       "/mnt/ext1/books/demo.epub");

    pid_t child = spawn_daemon(argv[0]);
    wait_for_pidfile();

    /* Let the daemon observe the open book while eink-reader is active. */
    usleep(2200 * 1000);
    /* Simulate closing eink-reader.app -> daemon must flush immediately and
     * stop accumulating present while the reader is closed. */
    remove_cmdline(MOCK_READER_PID);
    usleep(1600 * 1000);

    long flushed = sql_q1(STATS_DB_TEST,
                          "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
                          " WHERE book_id=7");
    assert(flushed >= 1);

    /* Wait 2.5 s more with reader closed: zero phantom time may be added. */
    usleep(2500 * 1000);
    assert(stop_daemon() == 0);
    int status = 0;
    assert(waitpid(child, &status, 0) == child);
    remove_cmdline(child);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);

    long after_closed = sql_q1(STATS_DB_TEST,
                               "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
                               " WHERE book_id=7");
    assert(after_closed == flushed);

    /* Test 3 (AUD-306): Upgraded-daemon handoff when existing daemon's
     * /proc/<pid>/exe points to an older release path. */
    {
        pid_t old_daemon = spawn_daemon(argv[0]);
        wait_for_pidfile();
        usleep(150 * 1000);
        assert(read_pidfile_val() == (int)old_daemon);
        write_exe_link(old_daemon,
                       "/mnt/ext1/applications/beyondstats/releases/f75/beyondstats-inkview-softfp");

        pid_t new_daemon = spawn_daemon(argv[0]);
        /* Wait for old_daemon to exit gracefully on SIGTERM from new_daemon. */
        int old_status = 0;
        assert(waitpid(old_daemon, &old_status, 0) == old_daemon);
        assert(WIFEXITED(old_status) && WEXITSTATUS(old_status) == 0);
        remove_cmdline(old_daemon);

        /* Wait until PIDFILE reflects new_daemon's PID. */
        for (int i = 0; i < 200 && read_pidfile_val() != (int)new_daemon; ++i)
            usleep(10 * 1000);
        assert(read_pidfile_val() == (int)new_daemon);
        assert(kill(new_daemon, 0) == 0);

        /* Cleanly stop the upgraded daemon. */
        assert(stop_daemon() == 0);
        int new_status = 0;
        assert(waitpid(new_daemon, &new_status, 0) == new_daemon);
        remove_cmdline(new_daemon);
        assert(WIFEXITED(new_status) && WEXITSTATUS(new_status) == 0);
        assert(access(PIDFILE, F_OK) != 0);
    }

    /* Test 4: Idle/lock auto-break (0 idle seconds credited, -shm ignored,
     * infinite sleep after idle timeout, instant wake on next real DB write). */
    unlink(STATS_DB_TEST);
    unlink(STATS_DB_TEST "-wal");
    unlink(STATS_DB_TEST "-shm");
    unlink(EXPLORER_DB_TEST);
    unlink(EXPLORER_DB_TEST "-shm");
    {
        sqlite3 *exp = NULL;
        assert(sqlite3_open(EXPLORER_DB_TEST, &exp) == SQLITE_OK);
        sql_exec(exp,
                 "CREATE TABLE books_impl (id INTEGER PRIMARY KEY, title TEXT, author TEXT);"
                 "CREATE TABLE files (book_id INTEGER, storageid INTEGER, fast_hash BLOB);"
                 "CREATE TABLE books_settings (bookid INTEGER, profileid INTEGER,"
                 " position TEXT, position_ts INTEGER, cpage INTEGER, npage INTEGER,"
                 " opentime INTEGER, completed INTEGER, completed_ts INTEGER);");
        long t0 = (long)time(NULL) - 700;
        char sql[512];
        snprintf(sql, sizeof sql,
                 "INSERT INTO books_impl VALUES (8,'SleepBook','Author');"
                 "INSERT INTO files VALUES (8,1,x'ccdd');"
                 "INSERT INTO books_settings VALUES (8,1,'p',%ld,10,300,%ld,0,0);",
                 t0, t0);
        sql_exec(exp, sql);
        sqlite3_close(exp);

        assert(setenv("BEYONDSTATS_POLL_SECONDS", "1", 1) == 0);
        assert(setenv("BEYONDSTATS_IDLE_SECONDS", "2", 1) == 0);
        write_cmdline_args(MOCK_READER_PID, "/ebrmain/bin/eink-reader.app",
                           "/mnt/ext1/books/sleep.epub");

        pid_t d = spawn_daemon(argv[0]);
        wait_for_pidfile();
        usleep(500 * 1000); /* Initial observation of book 8 */

        /* Spam -shm writes (simulating WAL shm touches): must be ignored and
         * must NOT prevent the 2 s idle/lock timeout from firing. */
        for (int i = 0; i < 6; ++i) {
            FILE *shm = fopen(EXPLORER_DB_TEST "-shm", "wb");
            assert(shm != NULL);
            fputc('a' + i, shm);
            assert(fclose(shm) == 0);
            usleep(200 * 1000);
        }
        /* Wait past the 2 s idle timeout -> daemon breaks session with 0 idle
         * seconds and drops into infinite sleep (poll timeout = -1). */
        usleep(1800 * 1000);
        assert(sql_q1(STATS_DB_TEST,
                      "SELECT COUNT(*) FROM sessions WHERE book_id=8") == 1);
        assert(sql_q1(STATS_DB_TEST,
                      "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
                      " WHERE book_id=8") == 0);

        /* Now simulate a real page turn while daemon is in infinite sleep:
         * inotify must wake it and start a 2nd distinct session row. */
        assert(sqlite3_open(EXPLORER_DB_TEST, &exp) == SQLITE_OK);
        snprintf(sql, sizeof sql,
                 "UPDATE books_settings SET position_ts=%ld, cpage=11 WHERE bookid=8;",
                 t0 + 600);
        sql_exec(exp, sql);
        sqlite3_close(exp);

        /* Wait for DEBOUNCE_SECONDS (2 s) + commit. */
        long rows = 0;
        for (int i = 0; i < 40; ++i) {
            rows = sql_q1(STATS_DB_TEST,
                          "SELECT COUNT(*) FROM sessions WHERE book_id=8");
            if (rows >= 2)
                break;
            usleep(150 * 1000);
        }
        assert(rows == 2);

        remove_cmdline(MOCK_READER_PID);
        assert(stop_daemon() == 0);
        int st = 0;
        assert(waitpid(d, &st, 0) == d);
        remove_cmdline(d);
        assert(WIFEXITED(st) && WEXITSTATUS(st) == 0);
        unsetenv("BEYONDSTATS_IDLE_SECONDS");
        unlink(EXPLORER_DB_TEST "-shm");
    }

    /* Test 5: Buffered reading (PB619 eink-reader) tracked via /proc/<pid>/stat
     * CPU ticks with ZERO explorer-3.db writes during reading, clean idle break
     * when CPU stops ticking, and buffered resume when CPU ticks again. */
    unlink(STATS_DB_TEST);
    unlink(STATS_DB_TEST "-wal");
    unlink(STATS_DB_TEST "-shm");
    unlink(EXPLORER_DB_TEST);
    {
        sqlite3 *exp = NULL;
        assert(sqlite3_open(EXPLORER_DB_TEST, &exp) == SQLITE_OK);
        sql_exec(exp,
                 "CREATE TABLE books_impl (id INTEGER PRIMARY KEY, title TEXT, author TEXT);"
                 "CREATE TABLE files (book_id INTEGER, storageid INTEGER, fast_hash BLOB);"
                 "CREATE TABLE books_settings (bookid INTEGER, profileid INTEGER,"
                 " position TEXT, position_ts INTEGER, cpage INTEGER, npage INTEGER,"
                 " opentime INTEGER, completed INTEGER, completed_ts INTEGER);");
        long t0 = (long)time(NULL) - 10;
        char sql[512];
        snprintf(sql, sizeof sql,
                 "INSERT INTO books_impl VALUES (9,'BufferedPB619','Author');"
                 "INSERT INTO files VALUES (9,1,x'eeff');"
                 "INSERT INTO books_settings VALUES (9,1,'p',%ld,71,300,%ld,0,0);",
                 t0, t0);
        sql_exec(exp, sql);
        sqlite3_close(exp);

        assert(setenv("BEYONDSTATS_POLL_SECONDS", "1", 1) == 0);
        assert(setenv("BEYONDSTATS_IDLE_SECONDS", "3", 1) == 0);
        write_cmdline_args(MOCK_READER_PID, "/ebrmain/bin/eink-reader.app",
                           "/mnt/ext1/books/danmachi.epub");
        unsigned long cpu = 100;
        write_proc_stat(MOCK_READER_PID, cpu, 10);

        pid_t d = spawn_daemon(argv[0]);
        wait_for_pidfile();
        usleep(400 * 1000); /* Initial observation of book 9 */

        /* Actively turn pages for 4.2 s (> 3 s idle_secs!) WITHOUT writing
         * explorer.db: even 1-jiffy eink-reader CPU ticks keep the session
         * alive and accumulate reading time. */
        for (int i = 0; i < 4; ++i) {
            usleep(1050 * 1000);
            cpu += 1;
            write_proc_stat(MOCK_READER_PID, cpu, 10);
        }
        usleep(400 * 1000);

        /* Now sit idle (flat CPU) past the 3 s idle timeout -> daemon flushes
         * the active reading time and breaks the session with 0 idle time added. */
        usleep(3600 * 1000);
        long rows_after_break = sql_q1(STATS_DB_TEST,
                                       "SELECT COUNT(*) FROM sessions WHERE book_id=9");
        long active_after_break = sql_q1(STATS_DB_TEST,
                                         "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
                                         " WHERE book_id=9");
        assert(rows_after_break == 1);
        assert(active_after_break >= 3 && active_after_break <= 6);

        /* Resume turning pages (2 jiffies after 4 s awake idle) while
         * explorer.db is STILL untouched -> daemon starts a 2nd session row
         * via buffered resume (a single 1-jiffy tick after >= 4 s awake with
         * no suspend is filtered as idle heartbeat noise). */
        cpu += 2;
        write_proc_stat(MOCK_READER_PID, cpu, 10);
        long rows_after_resume = 0;
        for (int i = 0; i < 30; ++i) {
            rows_after_resume = sql_q1(STATS_DB_TEST,
                                       "SELECT COUNT(*) FROM sessions WHERE book_id=9");
            if (rows_after_resume >= 2)
                break;
            usleep(150 * 1000);
        }
        assert(rows_after_resume == 2);

        /* Simulate eink-reader flushing cpage=76 on exit. */
        assert(sqlite3_open(EXPLORER_DB_TEST, &exp) == SQLITE_OK);
        snprintf(sql, sizeof sql,
                 "UPDATE books_settings SET position_ts=%ld, cpage=76 WHERE bookid=9;",
                 (long)time(NULL));
        sql_exec(exp, sql);
        sqlite3_close(exp);
        usleep(400 * 1000);
        remove_cmdline(MOCK_READER_PID);
        usleep(2600 * 1000);

        long final_page = sql_q1(STATS_DB_TEST,
                                 "SELECT pages_end FROM sessions WHERE book_id=9"
                                 " ORDER BY start_time DESC LIMIT 1");
        assert(final_page == 76);

        assert(stop_daemon() == 0);
        int st = 0;
        assert(waitpid(d, &st, 0) == d);
        remove_cmdline(d);
        assert(WIFEXITED(st) && WEXITSTATUS(st) == 0);
        unsetenv("BEYONDSTATS_IDLE_SECONDS");
    }

    /* Test 6: Sub-10 ms page turns (0 CPU jiffies delta, voluntary_ctxt_switches
     * advancing via /proc/<pid>/status) keep a buffered session alive without
     * false idle breaks, while tiny background noise (<= 2 vcsw) still breaks
     * cleanly at idle_secs and >= 8 vcsw resumes. */
    unlink(STATS_DB_TEST);
    unlink(STATS_DB_TEST "-wal");
    unlink(STATS_DB_TEST "-shm");
    unlink(EXPLORER_DB_TEST);
    {
        sqlite3 *exp = NULL;
        assert(sqlite3_open(EXPLORER_DB_TEST, &exp) == SQLITE_OK);
        sql_exec(exp,
                 "CREATE TABLE books_impl (id INTEGER PRIMARY KEY, title TEXT, author TEXT);"
                 "CREATE TABLE files (book_id INTEGER, storageid INTEGER, fast_hash BLOB);"
                 "CREATE TABLE books_settings (bookid INTEGER, profileid INTEGER,"
                 " position TEXT, position_ts INTEGER, cpage INTEGER, npage INTEGER,"
                 " opentime INTEGER, completed INTEGER, completed_ts INTEGER);");
        long t0 = (long)time(NULL) - 10;
        char sql[512];
        snprintf(sql, sizeof sql,
                 "INSERT INTO books_impl VALUES (10,'FastPageTurn','Author');"
                 "INSERT INTO files VALUES (10,1,x'1122');"
                 "INSERT INTO books_settings VALUES (10,1,'p',%ld,20,300,%ld,0,0);",
                 t0, t0);
        sql_exec(exp, sql);
        sqlite3_close(exp);

        assert(setenv("BEYONDSTATS_POLL_SECONDS", "1", 1) == 0);
        assert(setenv("BEYONDSTATS_IDLE_SECONDS", "3", 1) == 0);
        write_cmdline_args(MOCK_READER_PID, "/ebrmain/bin/eink-reader.app",
                           "/mnt/ext1/books/fast.epub");
        write_proc_stat(MOCK_READER_PID, 448, 0); /* Flat CPU jiffies! */
        unsigned long vcsw = 1000;
        write_proc_status(MOCK_READER_PID, vcsw);

        pid_t d = spawn_daemon(argv[0]);
        wait_for_pidfile();
        usleep(400 * 1000);

        /* Turn pages for 4.2 s (> 3 s idle_secs) with 0 CPU jiffies delta,
         * advancing only voluntary_ctxt_switches by +10 per page turn. */
        for (int i = 0; i < 4; ++i) {
            usleep(1050 * 1000);
            vcsw += 10;
            write_proc_status(MOCK_READER_PID, vcsw);
        }
        usleep(400 * 1000);

        /* Now sit idle with only tiny background noise (+1 vcsw/sec, below
         * READER_ACTIVITY_VCSW = 4): must STILL break cleanly at 3 s! */
        for (int i = 0; i < 4; ++i) {
            usleep(950 * 1000);
            vcsw += 1;
            write_proc_status(MOCK_READER_PID, vcsw);
        }
        long rows_after_break = sql_q1(STATS_DB_TEST,
                                       "SELECT COUNT(*) FROM sessions WHERE book_id=10");
        long active_after_break = sql_q1(STATS_DB_TEST,
                                         "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
                                         " WHERE book_id=10");
        assert(rows_after_break == 1);
        assert(active_after_break >= 3 && active_after_break <= 6);

        /* Tiny +2 vcsw noise while broken must NOT resume a phantom session. */
        vcsw += 2;
        write_proc_status(MOCK_READER_PID, vcsw);
        usleep(1300 * 1000);
        assert(sql_q1(STATS_DB_TEST,
                      "SELECT COUNT(*) FROM sessions WHERE book_id=10") == 1);

        /* Real sub-10 ms page turn (+12 vcsw, still 0 CPU jiffies) resumes! */
        vcsw += 12;
        write_proc_status(MOCK_READER_PID, vcsw);
        long rows_after_resume = 0;
        for (int i = 0; i < 30; ++i) {
            rows_after_resume = sql_q1(STATS_DB_TEST,
                                       "SELECT COUNT(*) FROM sessions WHERE book_id=10");
            if (rows_after_resume >= 2)
                break;
            usleep(150 * 1000);
        }
        assert(rows_after_resume == 2);

        remove_cmdline(MOCK_READER_PID);
        assert(stop_daemon() == 0);
        int st = 0;
        assert(waitpid(d, &st, 0) == d);
        remove_cmdline(d);
        assert(WIFEXITED(st) && WEXITSTATUS(st) == 0);
        unsetenv("BEYONDSTATS_IDLE_SECONDS");
    }

    /* Regression: while BeyondStats UI is active in the foreground, a resident
     * background eink-reader process (even with CPU/vcsw blips) must NOT open
     * or credit phantom reading sessions. */
    {
        unlink(STATS_DB_TEST);
        unlink(STATS_DB_TEST "-wal");
        unlink(STATS_DB_TEST "-shm");
        unlink(EXPLORER_DB_TEST);
        unlink(PIDFILE);
        unlink(UI_ACTIVE_FILE);

        sqlite3 *exp = NULL;
        assert(sqlite3_open(EXPLORER_DB_TEST, &exp) == SQLITE_OK);
        sql_exec(exp,
                 "CREATE TABLE books_impl (id INTEGER PRIMARY KEY, title TEXT, author TEXT);"
                 "CREATE TABLE files (book_id INTEGER, storageid INTEGER, fast_hash BLOB);"
                 "CREATE TABLE books_settings (bookid INTEGER, profileid INTEGER,"
                 " position TEXT, position_ts INTEGER, cpage INTEGER, npage INTEGER,"
                 " opentime INTEGER, completed INTEGER, completed_ts INTEGER);"
                 "INSERT INTO books_impl VALUES (20,'Resident Book','Author');"
                 "INSERT INTO files VALUES (20,1,x'2233');"
                 "INSERT INTO books_settings VALUES (20,1,'p',1798700010,50,200,1798700000,0,0);");
        sqlite3_close(exp);

        write_cmdline_args(MOCK_READER_PID,
                           "/ebrmain/bin/eink-reader.app",
                           "/mnt/ext1/books/resident.epub");
        write_proc_stat(MOCK_READER_PID, 500, 0);
        write_proc_status(MOCK_READER_PID, 2000);

        /* Mark BeyondStats UI foreground (using our own live PID + mock
         * cmdline matching beyondstats). */
        write_cmdline_args(getpid(), "/ebrmain/bin/beyondstats-qt-softfp", NULL);
        bs_ui_set_active(1);

        pid_t d = spawn_daemon(argv[0]);
        wait_for_pidfile();
        usleep(400 * 1000);

        for (int i = 0; i < 3; ++i) {
            usleep(600 * 1000);
            write_proc_stat(MOCK_READER_PID, 500 + (unsigned long)(i + 1) * 5, 0);
            write_proc_status(MOCK_READER_PID, 2000 + (unsigned long)(i + 1) * 15);
        }
        assert(sql_q1(STATS_DB_TEST,
                      "SELECT COUNT(*) FROM sessions WHERE book_id=20") == 0);

        /* AUD-601 regression: closing BeyondStats UI while eink-reader stays
         * resident MUST wake the daemon promptly (SIGUSR1 + fail-safe) and
         * resume buffered reading tracking without any explorer-3.db write. */
        bs_ui_set_active(0);
        unsigned long post_cpu = 520;
        unsigned long post_vcsw = 2050;
        for (int i = 0; i < 3; ++i) {
            usleep(800 * 1000);
            post_cpu += 3;
            post_vcsw += 12;
            write_proc_stat(MOCK_READER_PID, post_cpu, 0);
            write_proc_status(MOCK_READER_PID, post_vcsw);
        }
        long resumed_rows = sql_q1(STATS_DB_TEST,
                                   "SELECT COUNT(*) FROM sessions WHERE book_id=20");
        assert(resumed_rows >= 1);

        /* AUD-609 regression: a PID-reused non-beyondstats process in
         * UI_ACTIVE_FILE must be rejected and unlinked instead of blinding
         * the daemon. */
        write_cmdline_args(getpid(), "/bin/sh", NULL);
        bs_ui_set_active(1);
        for (int i = 0; i < 20; ++i) {
            if (access(UI_ACTIVE_FILE, F_OK) != 0)
                break;
            usleep(150 * 1000);
        }
        assert(access(UI_ACTIVE_FILE, F_OK) != 0);

        remove_cmdline(getpid());
        remove_cmdline(MOCK_READER_PID);
        assert(stop_daemon() == 0);
        int st = 0;
        assert(waitpid(d, &st, 0) == d);
        remove_cmdline(d);
        assert(WIFEXITED(st) && WEXITSTATUS(st) == 0);
    }

    /* Regression: eink-reader's idle 2 Hz awake event loop (+2 vcsw/s and +1
     * CPU jiffy every ~6-8 awake seconds with 0 suspend) must NOT keep a
     * session alive past idle_secs and must NOT resume a broken session, while
     * a real awake page-turn burst (+2 jiffies within 1 s) DOES resume. */
    {
        unlink(STATS_DB_TEST);
        unlink(STATS_DB_TEST "-wal");
        unlink(STATS_DB_TEST "-shm");
        unlink(EXPLORER_DB_TEST);
        unlink(PIDFILE);

        sqlite3 *exp = NULL;
        assert(sqlite3_open(EXPLORER_DB_TEST, &exp) == SQLITE_OK);
        sql_exec(exp,
                 "CREATE TABLE books_impl (id INTEGER PRIMARY KEY, title TEXT, author TEXT);"
                 "CREATE TABLE files (book_id INTEGER, storageid INTEGER, fast_hash BLOB);"
                 "CREATE TABLE books_settings (bookid INTEGER, profileid INTEGER,"
                 " position TEXT, position_ts INTEGER, cpage INTEGER, npage INTEGER,"
                 " opentime INTEGER, completed INTEGER, completed_ts INTEGER);");
        long t0 = (long)time(NULL) - 10;
        char sql[512];
        snprintf(sql, sizeof sql,
                 "INSERT INTO books_impl VALUES (21,'IdleHeartbeatBook','Author');"
                 "INSERT INTO files VALUES (21,1,x'3344');"
                 "INSERT INTO books_settings VALUES (21,1,'p',%ld,7,163,%ld,0,0);",
                 t0, t0);
        sql_exec(exp, sql);
        sqlite3_close(exp);

        assert(setenv("BEYONDSTATS_POLL_SECONDS", "1", 1) == 0);
        assert(setenv("BEYONDSTATS_IDLE_SECONDS", "3", 1) == 0);
        write_cmdline_args(MOCK_READER_PID,
                           "/ebrmain/bin/eink-reader.app",
                           "/mnt/ext1/books/danmachi3.epub");
        unsigned long cpu = 200;
        unsigned long vcsw = 3000;
        write_proc_stat(MOCK_READER_PID, cpu, 10);
        write_proc_status(MOCK_READER_PID, vcsw);

        pid_t d = spawn_daemon(argv[0]);
        wait_for_pidfile();
        usleep(400 * 1000);

        /* Active page turns for 2 s (+1 jiffy/s -> 1.0 jiffy/awake-sec). */
        for (int i = 0; i < 2; ++i) {
            usleep(1000 * 1000);
            cpu += 1;
            vcsw += 2;
            write_proc_stat(MOCK_READER_PID, cpu, 10);
            write_proc_status(MOCK_READER_PID, vcsw);
        }

        /* Now sit idle awake for 5 s while simulating the 2 Hz idle heartbeat
         * (+2 vcsw every 1 s, +1 CPU jiffy once after 5 awake seconds).
         * The daemon MUST break at idle_secs=3 and MUST NOT resume on the
         * slow +1 jiffy heartbeat at t=5 s. */
        for (int i = 1; i <= 5; ++i) {
            usleep(1000 * 1000);
            vcsw += 2;
            if (i == 5)
                cpu += 1;
            write_proc_stat(MOCK_READER_PID, cpu, 10);
            write_proc_status(MOCK_READER_PID, vcsw);
        }
        usleep(400 * 1000);

        long rows_idle = sql_q1(STATS_DB_TEST,
                                "SELECT COUNT(*) FROM sessions WHERE book_id=21");
        long active_idle = sql_q1(STATS_DB_TEST,
                                  "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
                                  " WHERE book_id=21");
        assert(rows_idle == 1);
        assert(active_idle >= 1 && active_idle <= 4);

        /* Another slow +1 jiffy heartbeat 5 s later still must NOT resume. */
        for (int i = 1; i <= 5; ++i) {
            usleep(1000 * 1000);
            vcsw += 2;
            if (i == 5)
                cpu += 1;
            write_proc_stat(MOCK_READER_PID, cpu, 10);
            write_proc_status(MOCK_READER_PID, vcsw);
        }
        usleep(400 * 1000);
        assert(sql_q1(STATS_DB_TEST,
                      "SELECT COUNT(*) FROM sessions WHERE book_id=21") == 1);

        /* A real page turn (+2 jiffies within 1 s) DOES resume cleanly. */
        usleep(1000 * 1000);
        cpu += 2;
        vcsw += 2;
        write_proc_stat(MOCK_READER_PID, cpu, 10);
        write_proc_status(MOCK_READER_PID, vcsw);
        long rows_resumed = 0;
        for (int i = 0; i < 30; ++i) {
            rows_resumed = sql_q1(STATS_DB_TEST,
                                  "SELECT COUNT(*) FROM sessions WHERE book_id=21");
            if (rows_resumed >= 2)
                break;
            usleep(150 * 1000);
        }
        assert(rows_resumed == 2);

        remove_cmdline(MOCK_READER_PID);
        assert(stop_daemon() == 0);
        int st = 0;
        assert(waitpid(d, &st, 0) == d);
        remove_cmdline(d);
        assert(WIFEXITED(st) && WEXITSTATUS(st) == 0);
        unsetenv("BEYONDSTATS_IDLE_SECONDS");
    }

    /* Deterministic unit checks for bs_daemon_eval_cpu_activity() covering
     * post-suspend inter-page turns, locked RTC wake_housekeeping, and
     * overflow-safe awake_dt thresholds (zero usleep). */
    {
        bs_cpu_activity_eval ev;

        /* Normal awake page turn: 1 jiffy in 1 awake sec -> active & resume. */
        bs_daemon_eval_cpu_activity(1, 1, 1, 1, 2, 0, 1, 1, &ev);
        assert(ev.cpu_active == 1);
        assert(ev.cpu_resume_active == 1);
        assert(ev.reader_resumed == 1);
        assert(ev.wake_housekeeping == 0);

        /* Slow awake idle heartbeat: 1 jiffy over 30 awake sec -> rejected. */
        bs_daemon_eval_cpu_activity(1, 30, 30, 1, 2, 0, 1, 30, &ev);
        assert(ev.cpu_active == 0);
        assert(ev.cpu_resume_active == 0);
        assert(ev.reader_resumed == 0);

        /* Overflow-safe huge awake_dt near INT64_MAX must not wrap. */
        bs_daemon_eval_cpu_activity(1, INT64_MAX - 1, INT64_MAX - 1, 1, 0,
                                    0, 1, 10, &ev);
        assert(ev.cpu_active == 0);
        assert(ev.cpu_resume_active == 0);

        /* Active inter-page turn right after deep sleep (susp_dt=38 s,
         * awake_dt=4 s so cpu_rate_ok=0, cpu_delta=1, vcsw_delta=2): keeps
         * active reading alive (cpu_active=1), but does NOT falsely resume
         * a broken standby session. */
        bs_daemon_eval_cpu_activity(1, 4, 42, 1, 2, 0, 1, 42, &ev);
        assert(ev.cpu_active == 1);
        assert(ev.cpu_resume_active == 0);
        assert(ev.reader_resumed == 0);

        /* Post-suspend broken resume with >= 2 jiffies -> allowed. */
        bs_daemon_eval_cpu_activity(2, 4, 42, 1, 2, 0, 1, 42, &ev);
        assert(ev.cpu_active == 1);
        assert(ev.cpu_resume_active == 1);
        assert(ev.reader_resumed == 1);

        /* Post-suspend broken resume with 1 jiffy + >= 12 vcsw -> allowed. */
        bs_daemon_eval_cpu_activity(1, 4, 42, 1, 12, 0, 1, 42, &ev);
        assert(ev.cpu_resume_active == 1);
        assert(ev.reader_resumed == 1);

        /* Hourly RTC wake housekeeping within 2 s of wake anchor -> suppressed. */
        bs_daemon_eval_cpu_activity(1, 1, 1, 1, 5, 1, 1, 1, &ev);
        assert(ev.wake_housekeeping == 1);

        /* Genuine page turn after wake anchor (cpu_delta=3) -> not housekeeping. */
        bs_daemon_eval_cpu_activity(3, 1, 1, 1, 20, 1, 1, 1, &ev);
        assert(ev.wake_housekeeping == 0);
        assert(ev.reader_resumed == 1);
    }

    puts("all daemon tests ok");
    return 0;
}
