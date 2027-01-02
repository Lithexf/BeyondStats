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

/* Sync force levels for bs_lockscreen_sync():
 * - BS_LOCKSCREEN_SYNC_NORMAL (0): respect 15-min throttle & content-signature dedup.
 * - BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE (1): bypass 15-min throttle (e.g. book
 *   close/switch) while still skipping identical content signatures.
 * - BS_LOCKSCREEN_SYNC_FORCE_REDRAW (2): bypass both throttle and dedup (e.g.
 *   explicit user Settings re-enable). */
#define BS_LOCKSCREEN_SYNC_NORMAL          0
#define BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE 1
#define BS_LOCKSCREEN_SYNC_FORCE_REDRAW    2

/* Refreshes the PocketBook Line-theme portrait lock screen BMP from the most
 * recently active reading book in stats_db / explorer_db.
 * - If disabled, returns 0 with result->updated = 0.
 * - If force == BS_LOCKSCREEN_SYNC_NORMAL, respects the 15-min throttle and
 *   content-signature dedup.
 * - If force == BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE, bypasses the throttle but
 *   still deduplicates identical content signatures.
 * - If force >= BS_LOCKSCREEN_SYNC_FORCE_REDRAW, forces a fresh render.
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
