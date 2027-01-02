#ifndef DAEMON_H
#define DAEMON_H

#include <stdint.h>

#ifdef EXPLORER_DB
#define BS_CUSTOM_EXPLORER_DB 1
#else
#define BS_CUSTOM_EXPLORER_DB 0
#define EXPLORER_DB "/mnt/ext1/system/explorer-3/explorer-3.db"
#endif
#ifdef STATS_DIR
#define BS_CUSTOM_STATS_DIR 1
#else
#define BS_CUSTOM_STATS_DIR 0
#define STATS_DIR "/mnt/ext1/system/beyondstats"
#endif
#define STATS_DB STATS_DIR "/beyondstats.db"
#ifndef PIDFILE
#define PIDFILE "/tmp/beyondstats.pid"
#endif
#ifndef LEGACY_PIDFILE
#define LEGACY_PIDFILE STATS_DIR "/beyondstats.pid"
#endif
#ifndef UI_ACTIVE_FILE
#define UI_ACTIVE_FILE "/tmp/beyondstats-ui.active"
#endif
#ifndef COVER_DIR
#define COVER_DIR "/mnt/ext1/system/cover_chache/hashed"
#endif
/* Our own cover cache, keyed by the same "<storageid><hex fast_hash>" string
 * that books.cover keeps -- so a cached image stays reachable after the
 * firmware forgets the book. */
#ifndef COVER_CACHE_DIR
#define COVER_CACHE_DIR STATS_DIR "/covers"
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int cpu_active;
    int cpu_resume_active;
    int wake_housekeeping;
    int reader_resumed;
} bs_cpu_activity_eval;

void bs_daemon_eval_cpu_activity(uint64_t cpu_delta, int64_t awake_dt,
                                 int64_t boot_dt, int vcsw_ok,
                                 uint64_t vcsw_delta, int wake_anchor,
                                 int has_activity_anchor, int64_t gap,
                                 bs_cpu_activity_eval *out);

int run_daemon(void);
int stop_daemon(void);
void bs_ui_set_active(int active);
const char *bs_install_root(void);
const char *bs_stats_dir(void);
const char *stats_db_path(void);
const char *explorer_db_path(void);

#ifdef __cplusplus
}
#endif

#endif
