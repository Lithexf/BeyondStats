#define _GNU_SOURCE
#include "telemetry.h"

#ifdef BEYONDSTATS_SYSLOG

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#ifndef BEYONDSTATS_INSTALL_ROOT
#define BEYONDSTATS_INSTALL_ROOT "/mnt/ext1"
#endif

#define SYSLOG_MAX_BYTES (2 * 1024 * 1024)

static const char *install_root(void)
{
    const char *env = getenv("BEYONDSTATS_INSTALL_ROOT");
    return (env && *env) ? env : BEYONDSTATS_INSTALL_ROOT;
}

static int ensure_dir(const char *path)
{
    return path && *path && (mkdir(path, 0755) == 0 || errno == EEXIST);
}

static int resolve_log_dir(char *out, size_t out_size)
{
    const char *override = getenv("BEYONDSTATS_SYSLOG_DIR");
    if (override && *override) {
        int n = snprintf(out, out_size, "%s", override);
        return n > 0 && (size_t)n < out_size;
    }
    int n = snprintf(out, out_size, "%s/applications/beyondstats/logs",
                     install_root());
    return n > 0 && (size_t)n < out_size;
}

int bs_telemetry_log_path(char *out, unsigned long out_size)
{
    char dir[768];
    if (!resolve_log_dir(dir, sizeof(dir)))
        return 0;
    int n = snprintf(out, (size_t)out_size, "%s/syslog.jsonl", dir);
    return n > 0 && (unsigned long)n < out_size;
}

static int ensure_log_dir(char *dir_out, size_t dir_size)
{
    const char *override = getenv("BEYONDSTATS_SYSLOG_DIR");
    if (override && *override) {
        int n = snprintf(dir_out, dir_size, "%s", override);
        if (n <= 0 || (size_t)n >= dir_size)
            return 0;
        return ensure_dir(dir_out);
    }
    char p1[768], p2[768];
    const char *root = install_root();
    if (snprintf(p1, sizeof(p1), "%s/applications", root) >= (int)sizeof(p1))
        return 0;
    (void)ensure_dir(p1);
    if (snprintf(p2, sizeof(p2), "%s/applications/beyondstats", root) >= (int)sizeof(p2))
        return 0;
    (void)ensure_dir(p2);
    if (snprintf(dir_out, dir_size, "%s/applications/beyondstats/logs", root)
        >= (int)dir_size)
        return 0;
    return ensure_dir(dir_out);
}

char *bs_telemetry_escape(const char *src, char *dst, unsigned long dst_size)
{
    if (!dst || dst_size == 0)
        return dst;
    size_t j = 0;
    size_t lim = (size_t)dst_size - 1;
    if (!src) {
        dst[0] = '\0';
        return dst;
    }
    for (const unsigned char *p = (const unsigned char *)src; *p && j < lim; ++p) {
        unsigned char c = *p;
        if (c == '"' || c == '\\') {
            if (j + 2 > lim)
                break;
            dst[j++] = '\\';
            dst[j++] = (char)c;
        } else if (c == '\n') {
            if (j + 2 > lim)
                break;
            dst[j++] = '\\';
            dst[j++] = 'n';
        } else if (c == '\r') {
            if (j + 2 > lim)
                break;
            dst[j++] = '\\';
            dst[j++] = 'r';
        } else if (c == '\t') {
            if (j + 2 > lim)
                break;
            dst[j++] = '\\';
            dst[j++] = 't';
        } else if (c < 0x20) {
            if (j + 6 > lim)
                break;
            int w = snprintf(dst + j, lim - j + 1, "\\u%04x", (unsigned)c);
            if (w <= 0)
                break;
            j += (size_t)w;
        } else {
            dst[j++] = (char)c;
        }
    }
    dst[j] = '\0';
    return dst;
}

static int read_first_line(const char *path, char *buf, size_t size)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return 0;
    int ok = fgets(buf, (int)size, f) != NULL;
    fclose(f);
    if (!ok)
        return 0;
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

static int read_int_file(const char *path, int *out)
{
    char line[64];
    if (!read_first_line(path, line, sizeof(line)))
        return 0;
    char *end = NULL;
    long v = strtol(line, &end, 10);
    if (end == line)
        return 0;
    *out = (int)v;
    return 1;
}

static void read_battery(bs_sys_snapshot *out)
{
    out->battery_pct = -1;
    out->battery_mv = -1;
    out->battery_temp_c10 = INT32_MIN;
    out->battery_status[0] = '\0';

    DIR *dir = opendir("/sys/class/power_supply");
    if (!dir)
        return;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        if (ent->d_name[0] == '.')
            continue;
        char base[256];
        char p[320];
        char type[32];
        if (snprintf(base, sizeof(base), "/sys/class/power_supply/%s",
                     ent->d_name) >= (int)sizeof(base))
            continue;
        if (snprintf(p, sizeof(p), "%s/type", base) < (int)sizeof(p)
            && read_first_line(p, type, sizeof(type))) {
            if (strcasecmp(type, "Battery") != 0)
                continue;
        }
        int cap = -1;
        if (snprintf(p, sizeof(p), "%s/capacity", base) < (int)sizeof(p)
            && read_int_file(p, &cap)) {
            out->battery_pct = cap;
        } else {
            continue;
        }
        if (snprintf(p, sizeof(p), "%s/status", base) < (int)sizeof(p))
            (void)read_first_line(p, out->battery_status,
                                  sizeof(out->battery_status));
        int uv = 0;
        if (snprintf(p, sizeof(p), "%s/voltage_now", base) < (int)sizeof(p)
            && read_int_file(p, &uv)) {
            out->battery_mv = uv > 10000 ? uv / 1000 : uv;
        }
        int temp = 0;
        if (snprintf(p, sizeof(p), "%s/temp", base) < (int)sizeof(p)
            && read_int_file(p, &temp)) {
            out->battery_temp_c10 = temp;
        }
        break;
    }
    closedir(dir);
}

static void read_meminfo(bs_sys_snapshot *out)
{
    FILE *f = fopen("/proc/meminfo", "r");
    if (!f)
        return;
    int64_t total = 0, avail = -1, free_kb = 0, buffers = 0, cached = 0;
    char line[128];
    while (fgets(line, sizeof(line), f)) {
        long long val = 0;
        if (sscanf(line, "MemTotal: %lld kB", &val) == 1)
            total = (int64_t)val;
        else if (sscanf(line, "MemAvailable: %lld kB", &val) == 1)
            avail = (int64_t)val;
        else if (sscanf(line, "MemFree: %lld kB", &val) == 1)
            free_kb = (int64_t)val;
        else if (sscanf(line, "Buffers: %lld kB", &val) == 1)
            buffers = (int64_t)val;
        else if (sscanf(line, "Cached: %lld kB", &val) == 1)
            cached = (int64_t)val;
    }
    fclose(f);
    if (avail < 0)
        avail = free_kb + buffers + cached;
    if (avail > total)
        avail = total;
    out->ram_total_kb = total;
    out->ram_avail_kb = avail;
    out->ram_used_kb = total > avail ? total - avail : 0;
    out->ram_used_pct = total > 0
        ? ((double)out->ram_used_kb * 100.0 / (double)total)
        : 0.0;
}

static void read_proc_self(bs_sys_snapshot *out)
{
    FILE *f = fopen("/proc/self/status", "r");
    if (f) {
        char line[128];
        while (fgets(line, sizeof(line), f)) {
            long long val = 0;
            if (sscanf(line, "VmRSS: %lld kB", &val) == 1) {
                out->proc_rss_kb = (int64_t)val;
                break;
            }
        }
        fclose(f);
    }
    f = fopen("/proc/self/stat", "r");
    if (f) {
        char buf[512];
        size_t n = fread(buf, 1, sizeof(buf) - 1, f);
        fclose(f);
        buf[n] = '\0';
        char *rparen = strrchr(buf, ')');
        if (rparen) {
            unsigned long utime = 0, stime = 0;
            /* Fields after ') ': state(3) ppid(4) pgrp(5) session(6) tty(7)
             * tpgid(8) flags(9) minflt(10) cminflt(11) majflt(12) cmajflt(13)
             * utime(14) stime(15). */
            if (sscanf(rparen + 1,
                       " %*c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %lu %lu",
                       &utime, &stime) == 2) {
                long hz = sysconf(_SC_CLK_TCK);
                if (hz <= 0)
                    hz = 100;
                out->proc_cpu_ms =
                    (int64_t)(((uint64_t)(utime + stime) * 1000ULL)
                              / (uint64_t)hz);
            }
        }
    }
    f = fopen("/proc/loadavg", "r");
    if (f) {
        double l1 = 0.0;
        if (fscanf(f, "%lf", &l1) == 1)
            out->load_1m = l1;
        fclose(f);
    }
}

void bs_telemetry_snapshot(bs_sys_snapshot *out)
{
    if (!out)
        return;
    memset(out, 0, sizeof(*out));
    read_battery(out);
    read_meminfo(out);
    read_proc_self(out);
}

static int64_t clock_secs(clockid_t clk)
{
    struct timespec ts;
    if (clock_gettime(clk, &ts) == 0)
        return (int64_t)ts.tv_sec;
    return -1;
}

static void append_line(const char *line, size_t len)
{
    char dir[768];
    if (!ensure_log_dir(dir, sizeof(dir)))
        return;
    char path[896];
    if (snprintf(path, sizeof(path), "%s/syslog.jsonl", dir) >= (int)sizeof(path))
        return;

    char lock_path[896];
    int lock_fd = -1;
    if (snprintf(lock_path, sizeof(lock_path), "%s/syslog.lock", dir)
        < (int)sizeof(lock_path)) {
        lock_fd = open(lock_path, O_CREAT | O_RDWR | O_CLOEXEC, 0644);
        if (lock_fd >= 0) {
            while (flock(lock_fd, LOCK_EX) != 0) {
                if (errno != EINTR) {
                    close(lock_fd);
                    lock_fd = -1;
                    break;
                }
            }
        }
    }

    struct stat st;
    if (stat(path, &st) == 0 && st.st_size >= (off_t)SYSLOG_MAX_BYTES) {
        char old_path[920];
        if (snprintf(old_path, sizeof(old_path), "%s/syslog.jsonl.old", dir)
            < (int)sizeof(old_path))
            (void)rename(path, old_path);
    }

    int fd = open(path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    if (fd >= 0) {
        size_t written = 0;
        while (written < len) {
            ssize_t n = write(fd, line + written, len - written);
            if (n > 0) {
                written += (size_t)n;
            } else if (n < 0 && errno == EINTR) {
                continue;
            } else {
                break;
            }
        }
        close(fd);
    }
    if (lock_fd >= 0) {
        (void)flock(lock_fd, LOCK_UN);
        close(lock_fd);
    }
}

void bs_telemetry_log(const char *src, const char *event,
                      const bs_sys_snapshot *snap_opt,
                      const char *data_json)
{
    bs_sys_snapshot local_snap;
    const bs_sys_snapshot *s = snap_opt;
    if (!s) {
        bs_telemetry_snapshot(&local_snap);
        s = &local_snap;
    }

    time_t now = time(NULL);
    struct tm lt;
    char ts_buf[40] = "1970-01-01T00:00:00";
    if (localtime_r(&now, &lt) != NULL)
        strftime(ts_buf, sizeof(ts_buf), "%Y-%m-%dT%H:%M:%S%z", &lt);

#ifdef CLOCK_BOOTTIME
    int64_t boot_s = clock_secs(CLOCK_BOOTTIME);
#else
    int64_t boot_s = -1;
#endif
    int64_t mono_s = clock_secs(CLOCK_MONOTONIC);

    char src_esc[64], ev_esc[96], st_esc[64];
    bs_telemetry_escape(src ? src : "app", src_esc, sizeof(src_esc));
    bs_telemetry_escape(event ? event : "unknown", ev_esc, sizeof(ev_esc));
    bs_telemetry_escape(s->battery_status, st_esc, sizeof(st_esc));

    char temp_str[32];
    if (s->battery_temp_c10 == INT32_MIN)
        snprintf(temp_str, sizeof(temp_str), "null");
    else
        snprintf(temp_str, sizeof(temp_str), "%.1f",
                 (double)s->battery_temp_c10 / 10.0);

    const char *data = (data_json && data_json[0] == '{') ? data_json : "{}";

    char line[4096];
    int n = snprintf(
        line, sizeof(line),
        "{\"ts\":\"%s\",\"epoch\":%lld,\"boot_s\":%lld,\"mono_s\":%lld,"
        "\"pid\":%ld,\"src\":\"%s\",\"event\":\"%s\","
        "\"sys\":{\"battery_pct\":%d,\"battery_status\":\"%s\","
        "\"battery_mv\":%d,\"battery_temp_c\":%s,"
        "\"ram_total_kb\":%lld,\"ram_used_kb\":%lld,\"ram_used_pct\":%.1f,"
        "\"proc_rss_kb\":%lld,\"proc_cpu_ms\":%lld,\"load_1m\":%.2f},"
        "\"data\":%s}\n",
        ts_buf, (long long)now, (long long)boot_s, (long long)mono_s,
        (long)getpid(), src_esc, ev_esc,
        s->battery_pct, st_esc, s->battery_mv, temp_str,
        (long long)s->ram_total_kb, (long long)s->ram_used_kb, s->ram_used_pct,
        (long long)s->proc_rss_kb, (long long)s->proc_cpu_ms, s->load_1m,
        data);
    if (n > 0 && (size_t)n < sizeof(line)) {
        append_line(line, (size_t)n);
    } else if (n > 0) {
        int tn = snprintf(
            line, sizeof(line),
            "{\"ts\":\"%s\",\"epoch\":%lld,\"boot_s\":%lld,\"mono_s\":%lld,"
            "\"pid\":%ld,\"src\":\"%s\",\"event\":\"%s\","
            "\"truncated\":true,\"data\":{}}\n",
            ts_buf, (long long)now, (long long)boot_s, (long long)mono_s,
            (long)getpid(), src_esc, ev_esc);
        if (tn > 0 && (size_t)tn < sizeof(line))
            append_line(line, (size_t)tn);
    }
}

static size_t append_dir_list(const char *dir_path, char *dst, size_t dst_size,
                              size_t pos)
{
    DIR *d = opendir(dir_path);
    if (!d)
        return pos;
    struct dirent *ent;
    int first = 1;
    int count = 0;
    while ((ent = readdir(d)) != NULL && count < 40) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0)
            continue;
        char esc[128];
        bs_telemetry_escape(ent->d_name, esc, sizeof(esc));
        int w = snprintf(dst + pos, dst_size - pos, "%s\"%s\"",
                         first ? "" : ",", esc);
        if (w <= 0 || pos + (size_t)w >= dst_size - 4)
            break;
        pos += (size_t)w;
        first = 0;
        ++count;
    }
    closedir(d);
    return pos;
}

void bs_telemetry_probe_env(const char *src, const char *reason)
{
    char data[2048];
    char r_esc[64];
    bs_telemetry_escape(reason ? reason : "probe", r_esc, sizeof(r_esc));
    size_t pos = 0;
    int w = snprintf(data, sizeof(data), "{\"reason\":\"%s\",\"tmp_entries\":[",
                     r_esc);
    if (w <= 0 || (size_t)w >= sizeof(data))
        return;
    pos = append_dir_list("/tmp", data, sizeof(data) - 512, (size_t)w);
    w = snprintf(data + pos, sizeof(data) - pos, "],\"power_supplies\":[");
    if (w <= 0 || pos + (size_t)w >= sizeof(data) - 64)
        return;
    pos += (size_t)w;
    pos = append_dir_list("/sys/class/power_supply", data, sizeof(data) - 32,
                          pos);
    snprintf(data + pos, sizeof(data) - pos, "]}");
    bs_telemetry_log(src, "env_probe", NULL, data);
}

#endif
