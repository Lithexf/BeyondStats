#include "bs_log.h"

#include "daemon.h"

#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static char log_path[512] = STATS_DIR "/app.log";

void bs_log_set_path(const char *path)
{
    if (path && *path)
        snprintf(log_path, sizeof(log_path), "%s", path);
}

static const char *level_name(bs_log_level level)
{
    switch (level) {
    case BS_LOG_ERROR: return "ERROR";
    case BS_LOG_WARN:  return "WARN";
    case BS_LOG_INFO:  return "INFO";
    case BS_LOG_DEBUG: return "DEBUG";
    }
    return "INFO";
}

void bs_log_write(bs_log_level level, const char *format, ...)
{
    char message[1024];
    va_list args;
    va_start(args, format);
    int body = vsnprintf(message, sizeof(message), format ? format : "", args);
    va_end(args);
    if (body < 0)
        return;
    message[sizeof(message) - 1] = '\0';

    char line[1200];
    int length = snprintf(line, sizeof(line), "%lld [%s] %s\n",
                          (long long)time(NULL), level_name(level), message);
    if (length <= 0)
        return;
    if ((size_t)length >= sizeof(line))
        length = (int)sizeof(line) - 1;

    struct stat st;
    if (stat(log_path, &st) == 0
        && (st.st_size >= (off_t)BS_LOG_MAX_BYTES
            || st.st_size + length > (off_t)BS_LOG_MAX_BYTES)) {
        char old_path[520];
        if (snprintf(old_path, sizeof(old_path), "%s.old", log_path)
            < (int)sizeof(old_path)) {
            if (rename(log_path, old_path) != 0)
                unlink(log_path);
        }
    }

    int fd = open(log_path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    if (fd < 0)
        return;
    const char *data = line;
    size_t remaining = (size_t)length;
    while (remaining > 0) {
        ssize_t written = write(fd, data, remaining);
        if (written > 0) {
            data += written;
            remaining -= (size_t)written;
        } else if (written < 0) {
            break;
        } else {
            break;
        }
    }
    close(fd);
}
