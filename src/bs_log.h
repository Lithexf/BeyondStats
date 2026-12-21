#ifndef BS_LOG_H
#define BS_LOG_H

typedef enum {
    BS_LOG_ERROR = 0,
    BS_LOG_WARN,
    BS_LOG_INFO,
    BS_LOG_DEBUG
} bs_log_level;

#define BS_LOG_MAX_BYTES (256U * 1024U)

void bs_log_set_path(const char *path);
void bs_log_write(bs_log_level level, const char *format, ...);

#endif
