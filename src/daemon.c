#define _GNU_SOURCE
#include "daemon.h"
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
        char b = 1;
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

static int configured_poll_seconds(void)
{
    const char *env = getenv("BEYONDSTATS_POLL_SECONDS");
    if (!env || !*env)
        return POLL_SECONDS;
    char *end = NULL;
    long val = strtol(env, &end, 10);
    if (end == env || *end != '\0' || val < 1 || val > POLL_SECONDS)
        return POLL_SECONDS;
    return (int)val;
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

/* Detect whether the PocketBook stock reader (eink-reader) is currently active
 * by scanning PROC_ROOT for /proc/<pid>/cmdline whose argv[0] contains
 * "eink-reader". */
static int reader_process_active(void)
{
    DIR *dir = opendir(PROC_ROOT);
    if (!dir)
        return 0;
    struct dirent *ent;
    int active = 0;
    while ((ent = readdir(dir)) != NULL) {
        if (!is_numeric_name(ent->d_name))
            continue;
        char path[128];
        int n = snprintf(path, sizeof(path), PROC_ROOT "/%s/cmdline", ent->d_name);
        if (n <= 0 || (size_t)n >= sizeof(path))
            continue;
        FILE *f = fopen(path, "rb");
        if (!f)
            continue;
        char cmdline[512];
        size_t got = fread(cmdline, 1, sizeof(cmdline), f);
        fclose(f);
        if (got == 0)
            continue;
        const char *nul = memchr(cmdline, '\0', got);
        size_t arg0_len = nul ? (size_t)(nul - cmdline) : got;
        if (contains_ci(cmdline, arg0_len, "eink-reader")) {
            active = 1;
            break;
        }
    }
    closedir(dir);
    return active;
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

static void drain_inotify(int fd, int *watch_lost)
{
    char buf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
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
            off += (ssize_t)step;
        }
    }
}

/* Blocks until the firmware touches the library database, a termination signal
 * arrives via sig_pipe, or the timeout runs out. Uses poll() (no FD_SETSIZE
 * limit, kernel monotonic timeout immune to backward RTC jumps). */
static void wait_for_library_change(int *wfd, int poll_secs)
{
    struct pollfd pfds[2];
    nfds_t nfds = 0;
    pfds[nfds].fd = sig_pipe[0];
    pfds[nfds].events = POLLIN;
    pfds[nfds].revents = 0;
    ++nfds;

    if (*wfd >= 0) {
        pfds[nfds].fd = *wfd;
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        ++nfds;
    }

    int rc = poll(pfds, nfds, poll_secs * 1000);
    if (rc <= 0 || !running)
        return;
    if (pfds[0].revents & POLLIN)
        return;

    if (nfds == 2 && (pfds[1].revents & (POLLIN | POLLERR | POLLHUP | POLLNVAL))) {
        int watch_lost = (pfds[1].revents & (POLLERR | POLLHUP | POLLNVAL)) != 0;
        if (pfds[1].revents & POLLIN)
            drain_inotify(*wfd, &watch_lost);
        if (watch_lost) {
            close(*wfd);
            *wfd = -1;
            return;
        }
        /* Our own read of the library reopens its WAL and touches -shm in the
         * very directory we watch, so an unthrottled loop re-triggers itself
         * forever. Settle first (interruptible by SIGTERM), then drain. */
        struct pollfd sp = {sig_pipe[0], POLLIN, 0};
        poll(&sp, 1, DEBOUNCE_SECONDS * 1000);
        if (!running)
            return;
        drain_inotify(*wfd, &watch_lost);
        if (watch_lost) {
            close(*wfd);
            *wfd = -1;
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
    if (sigaction(SIGTERM, &action, NULL) != 0
        || sigaction(SIGINT, &action, NULL) != 0) {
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
    const int poll_secs = configured_poll_seconds();
    int64_t last_mono = 0;
    int64_t present = 0;
    int was_active = 0;

    while (running) {
        if (wfd < 0)
            wfd = watch_library(t.explorer_path);

        const int64_t mono_now = presence_clock_seconds();
        const int active = reader_process_active();

        if (active) {
            /* Our own presence while the reader is active is the measurement.
             * While reading, the loop comes round at least at every page turn
             * (time spent on a page, suspend included); a gap longer than
             * PRESENCE_GAP_SECONDS means the reader walked away or locked it. */
            if (was_active && last_mono > 0) {
                const int64_t gap = mono_now - last_mono;
                if (gap > 0 && gap <= PRESENCE_GAP_SECONDS)
                    present += gap;
                else if (gap > PRESENCE_GAP_SECONDS)
                    tracker_break_session(&t, present);
            }
            last_mono = mono_now;
            was_active = 1;

            pb_state s;
            if (tracker_read_state(t.explorer_path, &s) == 0)
                tracker_observe(&t, &s, present);
        } else {
            if (was_active) {
                if (last_mono > 0) {
                    const int64_t gap = mono_now - last_mono;
                    if (gap > 0 && gap <= PRESENCE_GAP_SECONDS)
                        present += gap;
                }
                tracker_flush(&t, present, (int64_t)time(NULL));
                tracker_clear_active(&t);
                was_active = 0;
            }
            last_mono = 0;
        }

        if (!running)
            break;
        wait_for_library_change(&wfd, poll_secs);
    }

    if (was_active) {
        const int64_t mono_now = presence_clock_seconds();
        if (last_mono > 0) {
            const int64_t gap = mono_now - last_mono;
            if (gap > 0 && gap <= PRESENCE_GAP_SECONDS)
                present += gap;
        }
        tracker_flush(&t, present, (int64_t)time(NULL));
    }

    if (wfd >= 0)
        close(wfd);
    tracker_close(&t);
    close_signal_pipe();
    unlink(PIDFILE);
    close(pid_fd);
    return 0;
}
