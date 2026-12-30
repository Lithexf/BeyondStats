#ifndef BEYONDSTATS_LOCKSCREEN_H
#define BEYONDSTATS_LOCKSCREEN_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int64_t book_id;
    const char *title;
    const char *author;
    const char *cover_path;
    int percent;           /* 0..100 reading progress */
    int64_t today_seconds; /* reading time for this book today */
    int64_t total_seconds; /* book_seconds + prior_seconds */
    int64_t left_seconds;  /* <= 0 when pace is unknown */
    int german;            /* 1 = German labels, 0 = English */
} bs_lockscreen_card;

typedef struct {
    int updated;          /* 1 if BMPs were written, 0 if skipped/disabled */
    int notified_taskmgr; /* 1 if taskmgr.app reload event was dispatched */
    int width;
    int height;
    int render_ms;
    size_t portrait_bytes;
} bs_lockscreen_result;

/* Returns 1 if the lock screen card feature is enabled (defaults to 1 on first
 * install/launch so it activates automatically), 0 if disabled by user. */
int bs_lockscreen_is_enabled(void);

/* Persists the enabled/disabled flag (0 or 1). Returns 0 on success, -1 on I/O
 * error. Does not itself render or unload; callers pair with sync/unload. */
int bs_lockscreen_set_enabled(int enabled);

/* Saves the device screen size (portrait WxH normalized internally) as a
 * fallback hint when /dev/fb0 is unavailable. */
void bs_lockscreen_save_screen_size(int width, int height);

/* Detects the device portrait screen dimensions (width <= height). */
void bs_lockscreen_detect_screen(int *width_out, int *height_out);

/* Renders a single lock-screen card BMP (24-bit uncompressed Windows BMP) at
 * exact dimensions width x height and writes it atomically to out_path.
 * Returns 0 on success, -1 on error. */
int bs_lockscreen_render_card_bmp(const bs_lockscreen_card *card,
                                  int width, int height,
                                  const char *out_path,
                                  size_t *bytes_out);

/* Refreshes the PocketBook Line-theme lock screen BMPs (portrait + landscape)
 * from the most recently active reading book in stats_db / explorer_db.
 * - If disabled, returns 0 with result->updated = 0.
 * - If force == 0, skips rewriting when the displayed card signature matches
 *   the last successful render (or when throttled inside min_interval_sec).
 * - If notify_taskmgr != 0 and BMPs changed, notifies taskmgr.app while awake
 *   so the next lock shows the updated card without rebooting.
 * Returns 0 on success (including no-op skip), -1 on error. */
int bs_lockscreen_sync(const char *stats_db, const char *explorer_db,
                       int force, int notify_taskmgr,
                       bs_lockscreen_result *result_out);

/* Disables the lock screen card, deletes BeyondStats's lock screen BMPs (or
 * restores any backed-up original .beyondstats-orig files), and notifies
 * taskmgr.app so the default PocketBook lock splash returns immediately.
 * Returns 0 on success, -1 on error. */
int bs_lockscreen_unload(int notify_taskmgr);

/* Resets in-memory deduplication state (used by unit tests). */
void bs_lockscreen_reset_cache(void);

#ifdef BEYONDSTATS_FUZZ_HOOKS
void bs_fuzz_lockscreen_render(const unsigned char *data, size_t length);
#endif

#ifdef __cplusplus
}
#endif

#endif
