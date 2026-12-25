#ifndef BS_TELEMETRY_H
#define BS_TELEMETRY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int battery_pct;        /* 0..100, or -1 if unavailable */
    int battery_mv;         /* millivolts, or -1 */
    int battery_temp_c10;   /* tenths of deg C, or INT32_MIN if unavailable */
    char battery_status[32];/* "Discharging", "Charging", "Full", or "" */
    int64_t ram_total_kb;
    int64_t ram_avail_kb;
    int64_t ram_used_kb;
    double ram_used_pct;
    int64_t proc_rss_kb;    /* current process VmRSS */
    int64_t proc_cpu_ms;    /* current process utime + stime in ms */
    double load_1m;
} bs_sys_snapshot;

#ifdef BEYONDSTATS_SYSLOG

/* Capture current battery, RAM, RSS, CPU ms, and loadavg from /sys and /proc. */
void bs_telemetry_snapshot(bs_sys_snapshot *out);

/* Append one structured JSONL record to <install_root>/applications/beyondstats/logs/syslog.jsonl.
 * `data_json` must be a valid JSON object string (e.g. "{\"key\":1}") or NULL for {}. */
void bs_telemetry_log(const char *src, const char *event,
                      const bs_sys_snapshot *snap_opt,
                      const char *data_json);

/* Append a JSONL record probing /tmp and /sys/class/power_supply names (safe
 * directory listing only; helps diagnose hardware lock/cover paths on device). */
void bs_telemetry_probe_env(const char *src, const char *reason);

/* JSON-escape a C string into dst (without surrounding quotes). Returns dst. */
char *bs_telemetry_escape(const char *src, char *dst, unsigned long dst_size);

/* Resolve the active syslog.jsonl path (for tests/diagnostics). */
int bs_telemetry_log_path(char *out, unsigned long out_size);

#else

static inline void bs_telemetry_snapshot(bs_sys_snapshot *out)
{
    (void)out;
}

static inline void bs_telemetry_log(const char *src, const char *event,
                                    const bs_sys_snapshot *snap_opt,
                                    const char *data_json)
{
    (void)src;
    (void)event;
    (void)snap_opt;
    (void)data_json;
}

static inline void bs_telemetry_probe_env(const char *src, const char *reason)
{
    (void)src;
    (void)reason;
}

static inline char *bs_telemetry_escape(const char *src, char *dst,
                                        unsigned long dst_size)
{
    (void)src;
    if (dst && dst_size > 0)
        dst[0] = '\0';
    return dst;
}

#endif

#ifdef __cplusplus
}
#endif

#endif
