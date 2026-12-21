#ifndef BEYONDSTATS_TEST_INOTIFY_H
#define BEYONDSTATS_TEST_INOTIFY_H

#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>

#define IN_NONBLOCK 0x01
#define IN_CLOEXEC 0x02
#define IN_MODIFY 0x04
#define IN_CLOSE_WRITE 0x08
#define IN_CREATE 0x10
#define IN_MOVED_TO 0x20
#define IN_UNMOUNT 0x2000
#define IN_IGNORED 0x8000

struct inotify_event {
    int wd;
    uint32_t mask;
    uint32_t cookie;
    uint32_t len;
    char name[];
};

static int bs_inotify_write_fd = -1;

static inline int inotify_init1(int flags)
{
    int fds[2];
    if (pipe(fds) != 0)
        return -1;
    if (flags & IN_NONBLOCK) {
        int fl = fcntl(fds[0], F_GETFL, 0);
        if (fl >= 0)
            fcntl(fds[0], F_SETFL, fl | O_NONBLOCK);
        fl = fcntl(fds[1], F_GETFL, 0);
        if (fl >= 0)
            fcntl(fds[1], F_SETFL, fl | O_NONBLOCK);
    }
    if (flags & IN_CLOEXEC) {
        fcntl(fds[0], F_SETFD, FD_CLOEXEC);
        fcntl(fds[1], F_SETFD, FD_CLOEXEC);
    }
    if (bs_inotify_write_fd >= 0)
        close(bs_inotify_write_fd);
    bs_inotify_write_fd = fds[1];
    return fds[0];
}

static inline int inotify_add_watch(int fd, const char *path, unsigned int mask)
{
    (void)fd;
    (void)path;
    (void)mask;
    return 0;
}

#endif
