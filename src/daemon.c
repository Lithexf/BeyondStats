#define _GNU_SOURCE
#include "daemon.h"
#include "lockscreen.h"
#include "tracker.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#ifndef PROC_ROOT
#define PROC_ROOT "/proc"
#endif

static volatile sig_atomic_t running = 1;
static int sig_pipe[2] = {-1, -1};

static void on_term(int sig)
{
    int saved_errno = errno;
    (void)sig;
    running = 0;
    if (sig_pipe[1] >= 0) {
        char b = 'Q';
        ssize_t r = write(sig_pipe[1], &b, 1);
        (void)r;
    }
    errno = saved_errno;
}

static void on_wake(int sig)
{
    int saved_errno = errno;
    (void)sig;
    if (sig_pipe[1] >= 0) {
        char b = 'W';
        ssize_t r = write(sig_pipe[1], &b, 1);
        (void)r;
    }
    errno = saved_errno;
}

/* Clock for the reading-presence gaps. It MUST keep counting while the device
 * is suspended: PocketBook suspends the CPU between page turns while a page is
 * being read, so CLOCK_MONOTONIC (which stops during suspend) credited only the
 * few awake seconds around each page turn -- about 4 minutes for 2 hours of
 * reading. CLOCK_BOOTTIME includes suspend and, like MONOTONIC, never steps
 * with the RTC. Locked standby is still excluded by PRESENCE_GAP_SECONDS (a
 * locked device wakes only every few minutes) and by SECONDS_PER_PAGE_CAP. */
static int64_t presence_clock_seconds(void)
{
    struct timespec ts;
#ifdef CLOCK_BOOTTIME
    if (clock_gettime(CLOCK_BOOTTIME, &ts) == 0)
        return (int64_t)ts.tv_sec;
#endif
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0)
        return (int64_t)ts.tv_sec;
    return (int64_t)time(NULL);
}

/* Monotonic clock excluding suspend (CLOCK_MONOTONIC). Used to compute the
 * awake-time rate of reader CPU jiffies so eink-reader's idle ~0.125 jiffy/s
 * awake event loop never registers as active page turns. */
static int64_t awake_clock_seconds(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0)
        return (int64_t)ts.tv_sec;
    return (int64_t)time(NULL);
}

static int configured_poll_seconds(int *overridden)
{
    if (overridden)
        *overridden = 0;
    const char *env = getenv("BEYONDSTATS_POLL_SECONDS");
    if (!env || !*env)
        return POLL_SECONDS;
    char *end = NULL;
    long val = strtol(env, &end, 10);
    if (end == env || *end != '\0' || val < 1 || val > POLL_SECONDS)
        return POLL_SECONDS;
    if (overridden)
        *overridden = 1;
    return (int)val;
}

static int64_t configured_idle_seconds(void)
{
    const char *env = getenv("BEYONDSTATS_IDLE_SECONDS");
    if (!env || !*env)
        return PRESENCE_GAP_SECONDS;
    char *end = NULL;
    long val = strtol(env, &end, 10);
    if (end == env || *end != '\0' || val < 1 || val > PRESENCE_GAP_SECONDS)
        return PRESENCE_GAP_SECONDS;
    return (int64_t)val;
}

static int64_t monotonic_ms(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0)
        return (int64_t)ts.tv_sec * 1000 + (int64_t)(ts.tv_nsec / 1000000);
    return (int64_t)time(NULL) * 1000;
}

static int contains_ci(const char *haystack, size_t len, const char *needle)
{
    size_t nlen = strlen(needle);
    if (nlen == 0 || len < nlen)
        return 0;
    for (size_t i = 0; i + nlen <= len; ++i) {
        size_t j = 0;
        while (j < nlen
               && tolower((unsigned char)haystack[i + j])
                      == tolower((unsigned char)needle[j]))
            ++j;
        if (j == nlen)
            return 1;
    }
    return 0;
}

static int daemon_pid_matches(int pid)
{
    char path[128];
    snprintf(path, sizeof(path), PROC_ROOT "/%d/cmdline", pid);
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    char cmdline[512];
    size_t n = fread(cmdline, 1, sizeof(cmdline), f);
    fclose(f);
    if (n == 0)
        return 0;

    char *arg1 = memchr(cmdline, '\0', n);
    if (!arg1)
        return 0;

    /* Verify argv[0] basename contains "beyondstats" to prevent matching
     * unrelated daemons on PID reuse. */
    const char *base = cmdline;
    for (const char *p = cmdline; p < arg1; ++p)
        if (*p == '/')
            base = p + 1;
    size_t base_len = (size_t)(arg1 - base);
    if (!contains_ci(base, base_len, "beyondstats"))
        return 0;

    static const char expected[] = "--daemon";
    size_t remaining = n - (size_t)(arg1 + 1 - cmdline);
    return remaining >= sizeof(expected)
        && memcmp(arg1 + 1, expected, sizeof(expected)) == 0;
}

static int is_numeric_name(const char *s)
{
    if (!s || !*s)
        return 0;
    while (*s) {
        if (*s < '0' || *s > '9')
            return 0;
        ++s;
    }
    return 1;
}

static int ui_pid_matches(int pid)
{
    if (pid <= 0)
        return 0;
    char path[128];
    int n = snprintf(path, sizeof(path), PROC_ROOT "/%d/cmdline", pid);
    if (n <= 0 || (size_t)n >= sizeof(path))
        return 0;
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    char cmdline[512];
    size_t got = fread(cmdline, 1, sizeof(cmdline), f);
    fclose(f);
    if (got == 0)
        return 0;
    const char *nul = memchr(cmdline, '\0', got);
    const char *end = nul ? nul : (cmdline + got);
    const char *base = cmdline;
    for (const char *p = cmdline; p < end; ++p)
        if (*p == '/')
            base = p + 1;
    size_t base_len = (size_t)(end - base);
    return contains_ci(base, base_len, "beyondstats")
        || contains_ci(base, base_len, "test_daemon");
}

static int live_daemon_pid_readonly(void)
{
    FILE *f = fopen(PIDFILE, "r");
    if (!f)
        return 0;
    char line[32];
    int pid = 0;
    if (fgets(line, sizeof(line), f)) {
        unsigned int parsed = 0;
        const char *p = line;
        while (*p >= '0' && *p <= '9'
               && parsed <= (2147483647u - (unsigned int)(*p - '0')) / 10u)
            parsed = parsed * 10u + (unsigned int)(*p++ - '0');
        if (p != line && (*p == '\n' || *p == '\0') && parsed > 0)
            pid = (int)parsed;
    }
    fclose(f);
    if (pid <= 0 || pid == (int)getpid())
        return 0;
    if (kill(pid, 0) == 0 && daemon_pid_matches(pid))
        return pid;
    return 0;
}

void bs_ui_set_active(int active)
{
    if (!active) {
        unlink(UI_ACTIVE_FILE);
        int dpid = live_daemon_pid_readonly();
        if (dpid > 0)
            (void)kill(dpid, SIGUSR1);
        return;
    }
    char tmp[256];
    int tn = snprintf(tmp, sizeof(tmp), "%s.tmp.%ld",
                      UI_ACTIVE_FILE, (long)getpid());
    if (tn <= 0 || (size_t)tn >= sizeof(tmp))
        return;
    unlink(tmp);
    int fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC,
                  0644);
    if (fd < 0)
        return;
    char buf[32];
    int n = snprintf(buf, sizeof(buf), "%ld\n", (long)getpid());
    int ok = 0;
    if (n > 0 && (size_t)n < sizeof(buf)) {
        size_t written = 0;
        ok = 1;
        while (written < (size_t)n) {
            ssize_t wr = write(fd, buf + written, (size_t)n - written);
            if (wr < 0) {
                if (errno == EINTR)
                    continue;
                ok = 0;
                break;
            }
            written += (size_t)wr;
        }
    }
    if (close(fd) != 0)
        ok = 0;
    if (!ok || rename(tmp, UI_ACTIVE_FILE) != 0)
        unlink(tmp);
}

static int beyondstats_ui_active(void)
{
    FILE *f = fopen(UI_ACTIVE_FILE, "r");
    if (!f)
        return 0;
    long pid = 0;
    int ok = (fscanf(f, "%ld", &pid) == 1);
    fclose(f);
    if (!ok || pid <= 0 || pid > 2147483647L) {
        unlink(UI_ACTIVE_FILE);
        return 0;
    }
    if ((kill((pid_t)pid, 0) == 0 || errno == EPERM)
        && ui_pid_matches((int)pid))
        return 1;
    unlink(UI_ACTIVE_FILE);
    return 0;
}

static int pid_is_reader(int pid)
{
    if (pid <= 0)
        return 0;
    char path[128];
    int n = snprintf(path, sizeof(path), PROC_ROOT "/%d/cmdline", pid);
    if (n <= 0 || (size_t)n >= sizeof(path))
        return 0;
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    char cmdline[512];
    size_t got = fread(cmdline, 1, sizeof(cmdline), f);
    fclose(f);
    if (got == 0)
        return 0;
    const char *nul = memchr(cmdline, '\0', got);
    size_t arg0_len = nul ? (size_t)(nul - cmdline) : got;
    return contains_ci(cmdline, arg0_len, "eink-reader");
}

/* Detect whether the PocketBook stock reader (eink-reader) is currently active
 * and return its PID (0 if inactive). Revalidates the cached PID in one procfs
 * read before falling back to a full PROC_ROOT scan. */
static int reader_process_pid(int *cached_pid)
{
    if (cached_pid && *cached_pid > 0 && pid_is_reader(*cached_pid))
        return *cached_pid;

    DIR *dir = opendir(PROC_ROOT);
    if (!dir) {
        if (cached_pid)
            *cached_pid = 0;
        return 0;
    }
    struct dirent *ent;
    int found = 0;
    while ((ent = readdir(dir)) != NULL) {
        if (!is_numeric_name(ent->d_name))
            continue;
        long parsed = strtol(ent->d_name, NULL, 10);
        if (parsed <= 0 || parsed > 2147483647L)
            continue;
        if (pid_is_reader((int)parsed)) {
            found = (int)parsed;
            break;
        }
    }
    closedir(dir);
    if (cached_pid)
        *cached_pid = found;
    return found;
}

/* Open a Linux pidfd for the stock reader process when running against the
 * real /proc filesystem and supported by the kernel (Linux 5.3+). Allows
 * poll() to wake immediately when eink-reader exits without periodic polling. */
static int open_reader_pidfd(int pid)
{
#ifdef SYS_pidfd_open
    if (pid <= 0 || strcmp(PROC_ROOT, "/proc") != 0)
        return -1;
    int fd = (int)syscall(SYS_pidfd_open, pid, (unsigned int)0);
    if (fd >= 0) {
        int fl = fcntl(fd, F_GETFD, 0);
        if (fl >= 0)
            (void)fcntl(fd, F_SETFD, fl | FD_CLOEXEC);
    }
    return fd;
#else
    (void)pid;
    return -1;
#endif
}

#define ACTIVE_SAMPLE_SECONDS 1
#define READER_ACTIVITY_JIFFIES 1
#define READER_ACTIVITY_VCSW 4
#define READER_RESUME_VCSW 8
#define READER_WAKE_VCSW 24

/* Read voluntary_ctxt_switches from PROC_ROOT/<pid>/status. Returns 0 on
 * success, -1 if unavailable. Detects sub-10 ms page turns (which consume < 1
 * Linux 100 Hz CPU jiffy) with zero flash I/O and zero extra wakeups. */
static int read_reader_vcsw(int pid, uint64_t *out)
{
    if (pid <= 0 || !out)
        return -1;
    char path[128];
    int n = snprintf(path, sizeof(path), PROC_ROOT "/%d/status", pid);
    if (n <= 0 || (size_t)n >= sizeof(path))
        return -1;
    FILE *f = fopen(path, "r");
    if (!f)
        return -1;
    char line[256];
    int found = 0;
    static const char prefix[] = "voluntary_ctxt_switches:";
    const size_t plen = sizeof(prefix) - 1;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, prefix, plen) == 0) {
            const char *p = line + plen;
            while (*p == ' ' || *p == '\t')
                ++p;
            char *end = NULL;
            unsigned long long val = strtoull(p, &end, 10);
            if (end != p) {
                *out = (uint64_t)val;
                found = 1;
            }
            break;
        }
    }
    fclose(f);
    return found ? 0 : -1;
}

/* Read total CPU ticks (utime + stime, in clock jiffies) consumed by pid from
 * PROC_ROOT/<pid>/stat. Returns 0 on success, -1 if unavailable. Used to
 * detect active page turns while eink-reader buffers explorer-3.db in RAM
 * until book close, with zero SQLite opens and zero flash I/O. */
static int read_reader_cpu_jiffies(int pid, uint64_t *out)
{
    if (pid <= 0 || !out)
        return -1;
    char path[128];
    int n = snprintf(path, sizeof(path), PROC_ROOT "/%d/stat", pid);
    if (n <= 0 || (size_t)n >= sizeof(path))
        return -1;
    FILE *f = fopen(path, "r");
    if (!f)
        return -1;
    char buf[512];
    size_t got = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    if (got == 0)
        return -1;
    buf[got] = '\0';
    char *rparen = strrchr(buf, ')');
    if (!rparen)
        return -1;
    unsigned long long utime = 0, stime = 0;
    if (sscanf(rparen + 1,
               " %*c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %llu %llu",
               &utime, &stime) != 2)
        return -1;
    *out = (uint64_t)utime + (uint64_t)stime;
    return 0;
}

void bs_daemon_eval_cpu_activity(uint64_t cpu_delta, int64_t awake_dt,
                                 int64_t boot_dt, int vcsw_ok,
                                 uint64_t vcsw_delta, int wake_anchor,
                                 int has_activity_anchor, int64_t gap,
                                 bs_cpu_activity_eval *out)
{
    if (!out)
        return;
    memset(out, 0, sizeof(*out));
    if (awake_dt < 1)
        awake_dt = 1;
    if (boot_dt < awake_dt)
        boot_dt = awake_dt;
    const int64_t susp_dt = boot_dt - awake_dt;
    if (cpu_delta >= READER_ACTIVITY_JIFFIES) {
        /* Real page turns either burn >= 0.33 jiffies/awake-sec
         * (overflow-safe ceil(awake_dt / 3)) or occur right after
         * a > 3 s deep-sleep pause between pages. While broken
         * (locked standby), post-suspend resume requires >= 2
         * jiffies or >= READER_RESUME_VCSW so a 1-jiffy RTC/Wi-Fi
         * thaw never resumes a phantom session. */
        const uint64_t needed_jiffies =
            (uint64_t)(awake_dt / 3) + (uint64_t)((awake_dt % 3) != 0);
        const int cpu_rate_ok = (cpu_delta >= needed_jiffies);
        if (cpu_rate_ok || (susp_dt > 3 && awake_dt <= 12))
            out->cpu_active = 1;
        if (cpu_rate_ok
            || (susp_dt > 3 && awake_dt <= 12
                && (cpu_delta >= 2
                    || (vcsw_ok && vcsw_delta >= READER_RESUME_VCSW)))) {
            out->cpu_resume_active = 1;
        }
    }
    /* Ignore small firmware resume/suspend blips within 2 s of an hourly RTC
     * wakeup so locked overnight alarms never create 1-second rows. */
    out->wake_housekeeping =
        (wake_anchor && has_activity_anchor && gap <= 2
         && cpu_delta < 2 && vcsw_delta < READER_WAKE_VCSW);
    out->reader_resumed =
        (out->cpu_resume_active
         || (vcsw_ok
             && vcsw_delta >= (gap > 2
                               ? READER_WAKE_VCSW
                               : READER_RESUME_VCSW)));
}

typedef struct {
    int db_ok;
    off_t db_size;
    time_t db_mtime;
    long db_mtime_nsec;
    int wal_ok;
    off_t wal_size;
    time_t wal_mtime;
    long wal_mtime_nsec;
} db_fingerprint;

static void read_db_fingerprint(const char *db_path, db_fingerprint *out)
{
    memset(out, 0, sizeof(*out));
    if (!db_path || !*db_path)
        return;
    struct stat st;
    if (stat(db_path, &st) == 0) {
        out->db_ok = 1;
        out->db_size = st.st_size;
        out->db_mtime = st.st_mtim.tv_sec;
        out->db_mtime_nsec = st.st_mtim.tv_nsec;
    }
    char wal_path[600];
    int n = snprintf(wal_path, sizeof(wal_path), "%s-wal", db_path);
    if (n > 0 && (size_t)n < sizeof(wal_path) && stat(wal_path, &st) == 0) {
        out->wal_ok = 1;
        out->wal_size = st.st_size;
        out->wal_mtime = st.st_mtim.tv_sec;
        out->wal_mtime_nsec = st.st_mtim.tv_nsec;
    }
}

static int db_fingerprint_equal(const db_fingerprint *a,
                                const db_fingerprint *b)
{
    return a->db_ok == b->db_ok
        && a->db_size == b->db_size
        && a->db_mtime == b->db_mtime
        && a->db_mtime_nsec == b->db_mtime_nsec
        && a->wal_ok == b->wal_ok
        && a->wal_size == b->wal_size
        && a->wal_mtime == b->wal_mtime
        && a->wal_mtime_nsec == b->wal_mtime_nsec;
}

/* Returns 1 if the running daemon PID is the same executable (or cannot be
 * distinguished, e.g. in mock PROC_ROOT tests), 0 if it is a different/deleted
 * executable from an older release that should be replaced on upgrade. */
static int daemon_exe_matches_self(int pid)
{
    char self_exe[512];
    ssize_t self_len = readlink("/proc/self/exe", self_exe, sizeof(self_exe) - 1);
    if (self_len <= 0)
        return 1;
    self_exe[self_len] = '\0';

    char other_link[128];
    snprintf(other_link, sizeof(other_link), PROC_ROOT "/%d/exe", pid);
    char other_exe[512];
    ssize_t other_len = readlink(other_link, other_exe, sizeof(other_exe) - 1);
    if (other_len <= 0)
        return 1;
    other_exe[other_len] = '\0';
    return strcmp(self_exe, other_exe) == 0;
}

/* Only remove a stale PID file if no live daemon currently holds its flock
 * and the locked fd still refers to the current path on disk. */
static void cleanup_stale_pidfile(void)
{
    int fd = open(PIDFILE, O_RDWR | O_CLOEXEC);
    if (fd < 0)
        return;
    if (flock(fd, LOCK_EX | LOCK_NB) == 0) {
        struct stat fd_st, path_st;
        if (fstat(fd, &fd_st) == 0 && stat(PIDFILE, &path_st) == 0
            && fd_st.st_dev == path_st.st_dev
            && fd_st.st_ino == path_st.st_ino)
            unlink(PIDFILE);
    }
    close(fd);
}

/* A stale PID can point at an unrelated process after USB mode. */
static int active_daemon_pid(void)
{
    FILE *f = fopen(PIDFILE, "r");
    if (!f)
        return 0;
    char line[32];
    int pid = 0;
    if (fgets(line, sizeof(line), f)) {
        unsigned int parsed = 0;
        const char *p = line;
        while (*p >= '0' && *p <= '9'
               && parsed <= (2147483647u - (unsigned int)(*p - '0')) / 10u)
            parsed = parsed * 10u + (unsigned int)(*p++ - '0');
        if (p != line && (*p == '\n' || *p == '\0') && parsed > 0)
            pid = (int)parsed;
    }
    fclose(f);
    if (pid == (int)getpid())
        return 0;
    if (pid > 0 && kill(pid, 0) == 0 && daemon_pid_matches(pid))
        return pid;
    cleanup_stale_pidfile();
    return 0;
}

int stop_daemon(void)
{
    int pid = active_daemon_pid();
    if (pid <= 0)
        return 0;
    if (kill(pid, SIGTERM) != 0)
        return active_daemon_pid() ? -1 : 0;

    const struct timespec slice = {0, 50 * 1000 * 1000};
    for (int i = 0; i < 100; ++i) {
        if (active_daemon_pid() != pid)
            return 0;
        nanosleep(&slice, NULL);
    }
    return active_daemon_pid() == pid ? -1 : 0;
}

/* Atomically acquire the singleton lock on PIDFILE and write our PID.
 * Verifies (st_dev, st_ino) after locking so we never hold a lock on a
 * concurrently unlinked inode.
 * Returns >= 0 (lock fd to hold until exit), -1 if already locked by another
 * daemon, or -2 on I/O error. */
static int acquire_pidfile(void)
{
    for (int attempt = 0; attempt < 5; ++attempt) {
        int fd = open(PIDFILE, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
        if (fd < 0)
            return -2;
        if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
            int err = errno;
            close(fd);
            return (err == EWOULDBLOCK || err == EAGAIN) ? -1 : -2;
        }
        struct stat fd_st, path_st;
        if (fstat(fd, &fd_st) != 0 || stat(PIDFILE, &path_st) != 0
            || fd_st.st_dev != path_st.st_dev
            || fd_st.st_ino != path_st.st_ino) {
            close(fd);
            continue;
        }
        char buf[32];
        int len = snprintf(buf, sizeof(buf), "%d\n", (int)getpid());
        if (len <= 0 || ftruncate(fd, 0) != 0 || lseek(fd, 0, SEEK_SET) != 0) {
            close(fd);
            return -2;
        }
        size_t written = 0;
        while (written < (size_t)len) {
            ssize_t n = write(fd, buf + written, (size_t)len - written);
            if (n < 0) {
                if (errno == EINTR)
                    continue;
                close(fd);
                return -2;
            }
            written += (size_t)n;
        }
        return fd;
    }
    return -1;
}

static void redirect_stdio(void)
{
    int devnull = open("/dev/null", O_RDWR);
    if (devnull < 0)
        return;
    dup2(devnull, STDIN_FILENO);
    dup2(devnull, STDOUT_FILENO);
    dup2(devnull, STDERR_FILENO);
    if (devnull > STDERR_FILENO)
        close(devnull);
}

static void close_inherited_fds(void)
{
    long limit = sysconf(_SC_OPEN_MAX);
    if (limit < 3 || limit > 4096)
        limit = 1024;
    for (int fd = 3; fd < (int)limit; ++fd)
        close(fd);
}

static int setup_signal_pipe(void)
{
    if (pipe(sig_pipe) != 0) {
        sig_pipe[0] = -1;
        sig_pipe[1] = -1;
        return -1;
    }
    for (int i = 0; i < 2; ++i) {
        int fl = fcntl(sig_pipe[i], F_GETFL, 0);
        if (fl < 0 || fcntl(sig_pipe[i], F_SETFL, fl | O_NONBLOCK) != 0
            || fcntl(sig_pipe[i], F_SETFD, FD_CLOEXEC) != 0) {
            close(sig_pipe[0]);
            close(sig_pipe[1]);
            sig_pipe[0] = -1;
            sig_pipe[1] = -1;
            return -1;
        }
    }
    return 0;
}

static void close_signal_pipe(void)
{
    int w = sig_pipe[1];
    int r = sig_pipe[0];
    sig_pipe[1] = -1;
    sig_pipe[0] = -1;
    if (w >= 0)
        close(w);
    if (r >= 0)
        close(r);
}

/* Watch the directory rather than the file: SQLite writes journals next to the
 * database and may replace it, so a watch on the file alone would go stale.
 * Returns -1 if inotify is unavailable; the caller then falls back to waiting. */
static int watch_library(const char *db_path)
{
    if (!db_path || !*db_path)
        return -1;
    int fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (fd < 0)
        return -1;
    char dir[512];
    int n = snprintf(dir, sizeof(dir), "%s", db_path);
    if (n <= 0 || (size_t)n >= sizeof(dir)) {
        close(fd);
        return -1;
    }
    char *slash = strrchr(dir, '/');
    if (!slash) {
        close(fd);
        return -1;
    }
    if (slash == dir)
        dir[1] = '\0';
    else
        *slash = '\0';
    if (inotify_add_watch(fd, dir,
                          IN_MODIFY | IN_CLOSE_WRITE | IN_CREATE | IN_MOVED_TO) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

static const char *db_basename(const char *db_path)
{
    if (!db_path)
        return "";
    const char *slash = strrchr(db_path, '/');
    return slash ? slash + 1 : db_path;
}

/* Only treat writes to the database file itself, its -wal, or its -journal as
 * relevant library changes. Explicitly ignore -shm (which our own read-only
 * SQLite opens touch) and unrelated files to prevent self-trigger wake loops. */
static int is_relevant_db_name(const char *name, const char *base)
{
    if (!name || !*name || !base || !*base)
        return 0;
    size_t blen = strlen(base);
    if (strncmp(name, base, blen) != 0)
        return 0;
    const char *suffix = name + blen;
    return suffix[0] == '\0'
        || strcmp(suffix, "-wal") == 0
        || strcmp(suffix, "-journal") == 0;
}

static int drain_inotify(int fd, const char *db_base, int *watch_lost)
{
    char buf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
    int relevant = 0;
    for (;;) {
        ssize_t n = read(fd, buf, sizeof(buf));
        if (n <= 0) {
            if (n < 0 && errno == EINTR)
                continue;
            break;
        }
        ssize_t off = 0;
        while (off + (ssize_t)sizeof(struct inotify_event) <= n) {
            const struct inotify_event *ev =
                (const struct inotify_event *)(const void *)(buf + off);
            if (ev->mask & (IN_IGNORED | IN_UNMOUNT))
                *watch_lost = 1;
            size_t step = sizeof(struct inotify_event) + (size_t)ev->len;
            if (step > (size_t)(n - off))
                break;
            if (ev->len > 0) {
                /* Ensure name is NUL-terminated within ev->len. */
                const char *nm = ev->name;
                if (memchr(nm, '\0', ev->len) != NULL
                    && is_relevant_db_name(nm, db_base))
                    relevant = 1;
            }
            off += (ssize_t)step;
        }
    }
    return relevant;
}

static void discard_pending_inotify(int *wfd, const char *db_base)
{
    if (!wfd || *wfd < 0)
        return;
    int watch_lost = 0;
    (void)drain_inotify(*wfd, db_base, &watch_lost);
    if (watch_lost) {
        close(*wfd);
        *wfd = -1;
    }
}

/* Blocks until a relevant firmware DB file changes, the stock reader exits
 * (via pidfd), a termination signal arrives via sig_pipe, or timeout_ms runs
 * out (-1 = wait indefinitely with zero CPU wakeups). Ignores -shm and other
 * unrelated inotify events in place without waking the main loop. */
static void wait_for_events(int *wfd, const char *db_base, int pidfd,
                            int timeout_ms)
{
    const int64_t deadline = timeout_ms >= 0 ? monotonic_ms() + timeout_ms : -1;

    while (running) {
        struct pollfd pfds[3];
        nfds_t nfds = 0;
        int wfd_idx = -1;
        int pidfd_idx = -1;

        pfds[nfds].fd = sig_pipe[0];
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        ++nfds;

        if (*wfd >= 0) {
            wfd_idx = (int)nfds;
            pfds[nfds].fd = *wfd;
            pfds[nfds].events = POLLIN;
            pfds[nfds].revents = 0;
            ++nfds;
        }

        if (pidfd >= 0) {
            pidfd_idx = (int)nfds;
            pfds[nfds].fd = pidfd;
            pfds[nfds].events = POLLIN;
            pfds[nfds].revents = 0;
            ++nfds;
        }

        int wait_ms = -1;
        if (deadline >= 0) {
            int64_t rem = deadline - monotonic_ms();
            if (rem <= 0)
                return;
            wait_ms = rem > 2147483647LL ? 2147483647 : (int)rem;
        }

        int rc = poll(pfds, nfds, wait_ms);
        if (rc < 0) {
            if (errno == EINTR)
                continue;
            return;
        }
        if (rc == 0 || !running)
            return;
        if (pfds[0].revents & POLLIN) {
            char drain[64];
            while (read(sig_pipe[0], drain, sizeof(drain)) > 0) {}
            return;
        }
        if (pidfd_idx >= 0
            && (pfds[pidfd_idx].revents & (POLLIN | POLLERR | POLLHUP | POLLNVAL)))
            return;

        if (wfd_idx >= 0
            && (pfds[wfd_idx].revents & (POLLIN | POLLERR | POLLHUP | POLLNVAL))) {
            int watch_lost =
                (pfds[wfd_idx].revents & (POLLERR | POLLHUP | POLLNVAL)) != 0;
            int relevant = 0;
            if (pfds[wfd_idx].revents & POLLIN)
                relevant = drain_inotify(*wfd, db_base, &watch_lost);
            if (watch_lost) {
                close(*wfd);
                *wfd = -1;
                return;
            }
            if (!relevant)
                continue;

            /* Brief settle after a real DB write so a multi-step firmware
             * commit finishes before we read it (interruptible by SIGTERM or
             * reader exit). */
            struct pollfd sp[2];
            nfds_t snfds = 0;
            sp[snfds].fd = sig_pipe[0];
            sp[snfds].events = POLLIN;
            sp[snfds].revents = 0;
            ++snfds;
            if (pidfd >= 0) {
                sp[snfds].fd = pidfd;
                sp[snfds].events = POLLIN;
                sp[snfds].revents = 0;
                ++snfds;
            }
            poll(sp, snfds, DEBOUNCE_SECONDS * 1000);
            if (!running)
                return;
            (void)drain_inotify(*wfd, db_base, &watch_lost);
            if (watch_lost) {
                close(*wfd);
                *wfd = -1;
            }
            return;
        }
    }
}

int run_daemon(void)
{
    running = 1;
    setsid();
    redirect_stdio();
    close_inherited_fds();

    mkdir(STATS_DIR, 0755);
    unlink(LEGACY_PIDFILE);

    int pid_fd = acquire_pidfile();
    if (pid_fd == -1) {
        int existing = active_daemon_pid();
        if (existing > 0 && !daemon_exe_matches_self(existing)
            && stop_daemon() == 0) {
            const struct timespec retry_slice = {0, 50 * 1000 * 1000};
            for (int attempt = 0; attempt < 10 && pid_fd == -1; ++attempt) {
                pid_fd = acquire_pidfile();
                if (pid_fd == -1)
                    nanosleep(&retry_slice, NULL);
            }
        }
        if (pid_fd == -1)
            return 0; /* Another daemon instance already holds the lock. */
    }
    if (pid_fd < 0)
        return 1;

    if (setup_signal_pipe() != 0) {
        unlink(PIDFILE);
        close(pid_fd);
        return 1;
    }

    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_handler = on_term;
    sigemptyset(&action.sa_mask);
    struct sigaction wake_action;
    memset(&wake_action, 0, sizeof(wake_action));
    wake_action.sa_handler = on_wake;
    sigemptyset(&wake_action.sa_mask);
    if (sigaction(SIGTERM, &action, NULL) != 0
        || sigaction(SIGINT, &action, NULL) != 0
        || sigaction(SIGUSR1, &wake_action, NULL) != 0) {
        close_signal_pipe();
        unlink(PIDFILE);
        close(pid_fd);
        return 1;
    }

    tracker t;
    if (tracker_init(&t, stats_db_path(), explorer_db_path()) != 0) {
        close_signal_pipe();
        unlink(PIDFILE);
        close(pid_fd);
        return 1;
    }
    tracker_recover(&t);
    int wfd = watch_library(t.explorer_path);
    const char *db_base = db_basename(t.explorer_path);
    int poll_override = 0;
    const int poll_secs = configured_poll_seconds(&poll_override);
    const int64_t idle_secs = configured_idle_seconds();
    int64_t last_activity_mono = 0;
    int wake_anchor = 0;
    int64_t prev_loop_mono = 0;
    int64_t present = 0;
    int was_active = 0;
    int64_t last_ls_book_id = 0;
    int cached_reader_pid = 0;
    int pidfd = -1;
    int pidfd_pid = 0;
    int has_db_sig = 0;
    db_fingerprint last_db_sig;
    memset(&last_db_sig, 0, sizeof(last_db_sig));
    int has_reader_cpu = 0;
    uint64_t last_reader_cpu = 0;
    int64_t last_cpu_awake = 0;
    int64_t last_cpu_boot = 0;
    int has_reader_vcsw = 0;
    uint64_t last_reader_vcsw = 0;

    while (running) {
        if (wfd < 0)
            wfd = watch_library(t.explorer_path);

        const int64_t mono_now = presence_clock_seconds();
        const int64_t awake_now = awake_clock_seconds();
        const int64_t loop_boot_delta =
            (prev_loop_mono > 0 && mono_now > prev_loop_mono)
                ? (mono_now - prev_loop_mono)
                : 0;
        prev_loop_mono = mono_now;
        const int ui_active = beyondstats_ui_active();
        const int raw_reader_pid = reader_process_pid(&cached_reader_pid);
        const int reader_pid = ui_active ? 0 : raw_reader_pid;
        const int active = (reader_pid > 0);

        if (reader_pid != pidfd_pid) {
            if (pidfd >= 0) {
                close(pidfd);
                pidfd = -1;
            }
            pidfd_pid = reader_pid;
            has_reader_cpu = 0;
            last_reader_cpu = 0;
            last_cpu_awake = 0;
            last_cpu_boot = 0;
            has_reader_vcsw = 0;
            last_reader_vcsw = 0;
            if (reader_pid > 0)
                pidfd = open_reader_pidfd(reader_pid);
        }

        if (active) {
            uint64_t cur_reader_vcsw = 0;
            const int vcsw_ok =
                (read_reader_vcsw(reader_pid, &cur_reader_vcsw) == 0);
            uint64_t vcsw_delta = 0;
            if (vcsw_ok) {
                if (has_reader_vcsw && cur_reader_vcsw >= last_reader_vcsw)
                    vcsw_delta = cur_reader_vcsw - last_reader_vcsw;
                last_reader_vcsw = cur_reader_vcsw;
                has_reader_vcsw = 1;
            }
            uint64_t cur_reader_cpu = 0;
            const int cpu_ok =
                (read_reader_cpu_jiffies(reader_pid, &cur_reader_cpu) == 0);
            uint64_t cpu_delta = 0;
            int64_t sample_awake_dt = 1;
            int64_t sample_boot_dt = 1;
            if (cpu_ok) {
                if (has_reader_cpu && cur_reader_cpu >= last_reader_cpu)
                    cpu_delta = cur_reader_cpu - last_reader_cpu;
                if (!has_reader_cpu || cur_reader_cpu < last_reader_cpu) {
                    last_reader_cpu = cur_reader_cpu;
                    last_cpu_awake = awake_now;
                    last_cpu_boot = mono_now;
                    has_reader_cpu = 1;
                } else if (cpu_delta >= READER_ACTIVITY_JIFFIES) {
                    sample_awake_dt =
                        (awake_now > last_cpu_awake)
                            ? (awake_now - last_cpu_awake)
                            : 1;
                    sample_boot_dt =
                        (mono_now > last_cpu_boot)
                            ? (mono_now - last_cpu_boot)
                            : sample_awake_dt;
                    last_reader_cpu = cur_reader_cpu;
                    last_cpu_awake = awake_now;
                    last_cpu_boot = mono_now;
                }
            }
            const int64_t eval_gap =
                (last_activity_mono > 0 && mono_now > last_activity_mono)
                    ? (mono_now - last_activity_mono)
                    : 0;
            bs_cpu_activity_eval cpu_eval;
            bs_daemon_eval_cpu_activity(cpu_delta, sample_awake_dt,
                                        sample_boot_dt, vcsw_ok, vcsw_delta,
                                        wake_anchor, last_activity_mono > 0,
                                        eval_gap, &cpu_eval);
            const int cpu_active = cpu_eval.cpu_active;

            db_fingerprint cur_sig;
            read_db_fingerprint(t.explorer_path, &cur_sig);
            const int db_changed =
                !has_db_sig || !db_fingerprint_equal(&cur_sig, &last_db_sig);

            if (db_changed) {
                pb_state s;
                const int read_rc = tracker_read_state(t.explorer_path, &s);
                discard_pending_inotify(&wfd, db_base);
                last_db_sig = cur_sig;
                has_db_sig = 1;

                if (read_rc == 0) {
                    const int64_t gap =
                        (was_active && last_activity_mono > 0)
                            ? (mono_now - last_activity_mono)
                            : 0;
                    if (was_active && last_activity_mono > 0
                        && gap >= idle_secs) {
                        /* >= 5 min without activity (locked or untouched):
                         * end the previous session with 0 idle seconds added,
                         * then let the new page turn start a fresh session. */
                        tracker_break_session(&t, present);
                        int obs = tracker_observe(&t, &s, present);
                        if (obs > 0) {
                            const int book_switched =
                                (last_ls_book_id != 0 && t.cur_book > 0
                                 && t.cur_book != last_ls_book_id);
                            if (t.cur_book > 0)
                                last_ls_book_id = t.cur_book;
                            (void)bs_lockscreen_sync(stats_db_path(),
                                                     t.explorer_path,
                                                     book_switched, 1, NULL);
                            last_activity_mono = presence_clock_seconds();
                            wake_anchor = 0;
                        } else {
                            last_activity_mono =
                                (loop_boot_delta >= idle_secs) ? mono_now : 0;
                            wake_anchor =
                                (loop_boot_delta >= idle_secs) ? 1 : 0;
                        }
                    } else {
                        const int64_t candidate =
                            present + (gap > 0 ? gap : 0);
                        int obs = tracker_observe(&t, &s, candidate);
                        if (obs > 0) {
                            present = candidate;
                            const int book_switched =
                                (last_ls_book_id != 0 && t.cur_book > 0
                                 && t.cur_book != last_ls_book_id);
                            if (t.cur_book > 0)
                                last_ls_book_id = t.cur_book;
                            (void)bs_lockscreen_sync(stats_db_path(),
                                                     t.explorer_path,
                                                     book_switched, 1, NULL);
                            last_activity_mono = presence_clock_seconds();
                            wake_anchor = 0;
                        } else if (was_active && !t.session_broken
                                   && last_activity_mono > 0
                                   && (mono_now - last_activity_mono)
                                          >= idle_secs) {
                            tracker_break_session(&t, present);
                            last_activity_mono =
                                (loop_boot_delta >= idle_secs) ? mono_now : 0;
                            wake_anchor =
                                (loop_boot_delta >= idle_secs) ? 1 : 0;
                        }
                    }
                }
                if (!was_active) {
                    was_active = 1;
                    if (last_activity_mono == 0)
                        last_activity_mono = mono_now;
                }
            } else {
                /* DB unchanged: zero SQLite opens, zero flash I/O. Track
                 * buffered eink-reader page turns via its RAM /proc stat CPU
                 * ticks so active reading counts even when explorer-3.db is
                 * only flushed when the book closes. */
                if (!was_active) {
                    was_active = 1;
                    last_activity_mono = mono_now;
                } else {
                    const int64_t gap =
                        (last_activity_mono > 0 && mono_now > last_activity_mono)
                            ? (mono_now - last_activity_mono)
                            : 0;
                    if (!t.session_broken) {
                        if (last_activity_mono > 0 && gap >= idle_secs) {
                            tracker_break_session(&t, present);
                            last_activity_mono =
                                (loop_boot_delta >= idle_secs) ? mono_now : 0;
                            wake_anchor =
                                (loop_boot_delta >= idle_secs) ? 1 : 0;
                        } else if (t.cur_book > 0
                                   && (cpu_active
                                       || vcsw_delta >= (gap > 2
                                                         ? READER_WAKE_VCSW
                                                         : READER_ACTIVITY_VCSW))
                                   && last_activity_mono > 0 && gap > 0) {
                            present += gap;
                            last_activity_mono = mono_now;
                            wake_anchor = 0;
                            if (tracker_note_activity(&t, present,
                                                      (int64_t)time(NULL)) == 2)
                                (void)bs_lockscreen_sync(stats_db_path(),
                                                         t.explorer_path,
                                                         0, 1, NULL);
                        }
                    } else {
                        if (loop_boot_delta >= idle_secs) {
                            /* Woke from a >= idle_secs suspend/lock while book
                             * stayed open: set wake anchor, wait for real
                             * page-turn work before crediting. */
                            last_activity_mono = mono_now;
                            wake_anchor = 1;
                        } else {
                            if (last_activity_mono > 0 && gap >= idle_secs) {
                                last_activity_mono = 0;
                                wake_anchor = 0;
                            }
                            bs_daemon_eval_cpu_activity(
                                cpu_delta, sample_awake_dt, sample_boot_dt,
                                vcsw_ok, vcsw_delta, wake_anchor,
                                last_activity_mono > 0, gap, &cpu_eval);
                            if (t.cur_book > 0
                                && cpu_eval.reader_resumed
                                && !cpu_eval.wake_housekeeping) {
                                const int64_t credited =
                                    (last_activity_mono > 0 && gap > 0
                                     && gap < idle_secs)
                                        ? gap
                                        : 0;
                                present += credited;
                                last_activity_mono = mono_now;
                                wake_anchor = 0;
                                if (tracker_note_activity(&t, present,
                                                          (int64_t)time(NULL)) == 2)
                                    (void)bs_lockscreen_sync(stats_db_path(),
                                                             t.explorer_path,
                                                             0, 1, NULL);
                            }
                        }
                    }
                }
            }
        } else {
            if (was_active) {
                if (!t.session_broken && last_activity_mono > 0) {
                    const int64_t gap = mono_now - last_activity_mono;
                    if (gap > 0 && gap < idle_secs)
                        present += gap;
                }
                /* Capture any final page turn or completion written right as
                 * eink-reader exited during debounce. */
                db_fingerprint cur_sig;
                read_db_fingerprint(t.explorer_path, &cur_sig);
                if (!has_db_sig
                    || !db_fingerprint_equal(&cur_sig, &last_db_sig)) {
                    pb_state s;
                    if (tracker_read_state(t.explorer_path, &s) == 0)
                        tracker_observe(&t, &s, present);
                    discard_pending_inotify(&wfd, db_base);
                }
                tracker_flush(&t, present, (int64_t)time(NULL));
                tracker_clear_active(&t);
                (void)bs_lockscreen_sync(stats_db_path(), t.explorer_path,
                                         1, 1, NULL);
                was_active = 0;
            }
            last_activity_mono = 0;
            wake_anchor = 0;
            has_db_sig = 0;
            has_reader_cpu = 0;
            last_reader_cpu = 0;
            last_cpu_awake = 0;
            last_cpu_boot = 0;
            has_reader_vcsw = 0;
            last_reader_vcsw = 0;
        }

        if (!running)
            break;

        const int has_reader_proc = has_reader_cpu || has_reader_vcsw;
        int timeout_ms;
        if (wfd < 0) {
            timeout_ms = poll_secs * 1000;
        } else if (!was_active || (t.session_broken && !has_reader_proc)) {
            /* If BeyondStats UI is foreground while eink-reader stays open in
             * the background, keep a 1 s awake-only fail-safe poll (freezes to
             * 0 wakeups in deep sleep) in case the UI is SIGKILL'd before
             * sending SIGUSR1. Otherwise sleep indefinitely. */
            timeout_ms = (ui_active && raw_reader_pid > 0)
                ? (ACTIVE_SAMPLE_SECONDS * 1000)
                : -1;
        } else if (has_reader_proc) {
            /* Book is open: wait 1 s of AWAKE CLOCK_MONOTONIC time. During CPU
             * deep sleep / lock screen CLOCK_MONOTONIC freezes (zero wakeups
             * overnight); during active reading it wakes after ~1 page turn to
             * sample eink-reader CPU ticks without touching flash or SQLite. */
            timeout_ms = ACTIVE_SAMPLE_SECONDS * 1000;
        } else {
            int64_t elapsed = (last_activity_mono > 0
                               && mono_now > last_activity_mono)
                                  ? (mono_now - last_activity_mono)
                                  : 0;
            int64_t remaining = idle_secs - elapsed;
            if (remaining < 1)
                remaining = 1;
            if (pidfd >= 0 && !poll_override) {
                timeout_ms = (int)(remaining * 1000);
            } else {
                int wait_s = remaining < poll_secs
                                 ? (int)remaining
                                 : poll_secs;
                if (wait_s < 1)
                    wait_s = 1;
                timeout_ms = wait_s * 1000;
            }
        }
        wait_for_events(&wfd, db_base, pidfd, timeout_ms);
    }

    if (was_active) {
        if (!t.session_broken && last_activity_mono > 0) {
            const int64_t mono_now = presence_clock_seconds();
            const int64_t gap = mono_now - last_activity_mono;
            if (gap > 0 && gap < idle_secs)
                present += gap;
        }
        tracker_flush(&t, present, (int64_t)time(NULL));
    }

    if (pidfd >= 0)
        close(pidfd);
    if (wfd >= 0)
        close(wfd);
    tracker_close(&t);
    close_signal_pipe();
    unlink(PIDFILE);
    close(pid_fd);
    return 0;
}
