#ifndef BEYONDSTATS_TEST_INOTIFY_H
#define BEYONDSTATS_TEST_INOTIFY_H

#include <errno.h>
#include <stdint.h>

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

/* Non-Linux host fallback (macOS): signal inotify unavailable so daemon.c
 * exercises its clean timed-poll fallback instead of blocking on a dead pipe. */
static inline int inotify_init1(int flags)
{
    (void)flags;
    errno = ENOSYS;
    return -1;
}

static inline int inotify_add_watch(int fd, const char *path, unsigned int mask)
{
    (void)fd;
    (void)path;
    (void)mask;
    return 0;
}

#endif
