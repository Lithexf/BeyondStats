#include <inkview.h>

#include "app_icons.h"
#include "autostart.h"
#include "daemon.h"
#include "lockscreen.h"
#include "stats_model.h"
#include "telemetry.h"
#include "updater.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>

#pragma weak ClearTimer
#pragma weak DrawApplicationCaption
#pragma weak DrawPanel
#pragma weak GetCaptionHeight
#pragma weak InitPanel
#pragma weak LoadPNG8
#pragma weak PartialUpdate
#pragma weak SetApplicationCaptionHeight
#pragma weak SetPanelType
#pragma weak IvGetScreenModeInversion
#pragma weak IvSetAppCapability

extern _Bool IvGetScreenModeInversion(void);
extern void IvSetAppCapability(int caps);

enum { TAB_OVERVIEW, TAB_STREAK, TAB_CALENDAR, TAB_COMPLETED, TAB_COUNT };
enum {
    DIALOG_NONE,
    DIALOG_DAY,
    DIALOG_COMPLETED,
    DIALOG_SETTINGS
};
enum {
    UPDATE_IDLE,
    UPDATE_AVAILABLE,
    UPDATE_CURRENT,
    UPDATE_ERROR
};

typedef struct {
    bs_context *context;
    bs_error error;
    bs_overall overall;
    bs_reading_list reading;
    int book_idx;
    bs_year year;
    bs_year heatmap_year_data;
    bs_daily_series daily_series;
    bs_month month;
    bs_reading_list completed;
    int completed_page;
    bs_autostart_status autostart;
    bs_update_info update;
    int update_state;
    ifont *tiny;
    ifont *small;
    ifont *small_bold;
    ifont *body;
    ifont *heading;
    ifont *metric;
    ifont *large;
    int width;
    int height;
    int content_height;
    int caption_height;
    int tab_height;
    int tab;
    int real_year;
    int real_month;
    int real_day;
    int calendar_year;
    int calendar_month;
    int loaded_tab;
    int dialog;
    int dialog_index;
    int64_t dialog_book_id;
    int dialog_scroll;
    int auto_update_scheduled;
    int data_watch_scheduled;
    int ui_visible;
    int exiting;
    unsigned long long data_sig;
    int heatmap_year;
    int heatmap_month;
    int heatmap_loaded_year;
    int heatmap_active_day;
    char graph_end_date[11];
    int graph_active_bar;
} app_state;

typedef struct {
    int margin;
    int card_gap;
    int card_w;
    int card_h;
    int card_y;
    int l_card_x;
    int r_card_x;
    int pad;
    int header_y;
    int header_h;
    int footer_y;
    int footer_h;
    int arrow_w;
    int arrow_hit;
    /* Left card: 1-month heatmap */
    int wd_y;
    int wd_h;
    int grid_x;
    int grid_y;
    int grid_w;
    int grid_h;
    int cell;
    int gap;
    /* Right card: 7-day reading bar graph */
    int y_axis_w;
    int y_axis_gap;
    int plot_x;
    int plot_w;
    int plot_top;
    int plot_bottom;
    int plot_h;
    int x_label_h;
    int x_label_gap;
    int legend_y;
} streak_cards_layout;

typedef struct {
    int x;
    int y;
    int w;
    int h;
    int close_x;
    int close_y;
    int close_w;
    int close_h;
    int columns;
    int visible_rows;
    int total_rows;
    int tiles_top;
    int footer_h;
} dialog_layout;

typedef struct {
    int x;
    int y;
    int w;
    int h;
    int close_x;
    int close_y;
    int close_w;
    int close_h;
    int tracking_y;
    int autostart_y;
    int autostart_desc_y;
    int autostart_desc_h;
    int sep_lock_y;
    int lockscreen_sec_y;
    int lockscreen_y;
    int lockscreen_desc_y;
    int lockscreen_desc_h;
    int sep_y;
    int updates_y;
    int update_y;
    int update_hint_y;
    int update_hint_h;
    int version_y;
    int status_y;
    int status_h;
    int row_h;
    int check_y;
    int check_h;
} settings_dialog_layout;

#define COVER_CACHE_SLOTS 32

typedef struct {
    char path[BS_PATH_MAX];
    int width;
    int height;
    ibitmap *bitmap;
    unsigned long long last_used;
} cover_cache_entry;

static app_state app;
static cover_cache_entry cover_cache[COVER_CACHE_SLOTS];
static unsigned long long cover_cache_tick;

static const char *months_en[] =
    {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
static const char *months_full_en[] =
    {"January", "February", "March", "April", "May", "June", "July", "August",
     "September", "October", "November", "December"};
static const char *weekdays_en[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
static const char *tabs_en[] = {"Overview", "Activity", "Calendar", "Completed"};

static int imin(int a, int b)
{
    return a < b ? a : b;
}

static int imax(int a, int b)
{
    return a > b ? a : b;
}

static int dp(int logical)
{
    int base = imin(app.width, app.height);
    if (base <= 0)
        base = 632;
    return (logical * base + 316) / 632;
}

static const char *month_name(int month)
{
    if (month < 1 || month > 12)
        month = 1;
    return months_en[month - 1];
}

static const char *month_full_name(int month)
{
    if (month < 1 || month > 12)
        month = 1;
    return months_full_en[month - 1];
}

static int64_t add_i64_sat(int64_t a, int64_t b)
{
    if (a < 0)
        a = 0;
    if (b < 0)
        b = 0;
    return a > INT64_MAX - b ? INT64_MAX : a + b;
}

static void format_time(int64_t seconds, char out[32])
{
    if (seconds < 0)
        seconds = 0;
    if (seconds > 0 && seconds < 60) {
        snprintf(out, 32, "< 1m");
        return;
    }
    int64_t hours = seconds / 3600;
    int minutes = (int)((seconds % 3600) / 60);
    if (hours)
        snprintf(out, 32, "%lldh %02dm", (long long)hours, minutes);
    else
        snprintf(out, 32, "%d min", minutes);
}

static void set_font(ifont *font, int color)
{
    SetFont(font, color);
}

static void draw_dialog_border(int x, int y, int w, int h)
{
    int border = imax(2, dp(2));
    FillArea(x, y, w, border, BLACK);
    FillArea(x, y + h - border, w, border, BLACK);
    FillArea(x, y, border, h, BLACK);
    FillArea(x + w - border, y, border, h, BLACK);
}

static void text(int x, int y, int width, int height, const char *value,
                 int flags)
{
    DrawTextRect(x, y, width, height, value ? value : "", flags);
}

static void fill_circle(int center_x, int center_y, int radius, int color)
{
    int y;
    int radius_squared = radius * radius;
    for (y = -radius; y <= radius; ++y) {
        int x = radius;
        while (x > 0 && x * x + y * y > radius_squared)
            --x;
        FillArea(center_x - x, center_y + y, x * 2 + 1, 1, color);
    }
}

static void draw_circle(int center_x, int center_y, int radius, int color)
{
    int steps = 72;
    double step = 2 * 3.14159265358979323846 / steps;
    for (int i = 0; i < steps; ++i) {
        double a = i * step;
        DrawLine(center_x + (int)(cos(a) * radius),
                 center_y + (int)(sin(a) * radius),
                 center_x + (int)(cos(a + step) * radius),
                 center_y + (int)(sin(a + step) * radius), color);
    }
}

static void fill_round_rect(int x, int y, int width, int height,
                            int radius, int color)
{
    if (width <= 0 || height <= 0)
        return;
    radius = imin(radius, imin(width, height) / 2);
    if (radius <= 0) {
        FillArea(x, y, width, height, color);
        return;
    }
    FillArea(x + radius, y, width - radius * 2, height, color);
    FillArea(x, y + radius, width, height - radius * 2, color);
    fill_circle(x + radius, y + radius, radius, color);
    fill_circle(x + width - radius - 1, y + radius, radius, color);
    fill_circle(x + radius, y + height - radius - 1, radius, color);
    fill_circle(x + width - radius - 1, y + height - radius - 1, radius, color);
}

static void draw_settings_icon(int center_x, int center_y)
{
    int w = dp(18);
    int bar_h = dp(2);
    int gap = dp(5);
    int x = center_x - w / 2;
    int i;
    for (i = -1; i <= 1; ++i)
        FillArea(x, center_y + i * (bar_h + gap) - bar_h / 2,
                 w, bar_h, BLACK);
}

static void draw_home_icon(int center_x, int center_y)
{
    int size = dp(24);
    int roof_h = dp(10);
    int top = center_y - size / 2;
    int i;
    for (i = 0; i < roof_h; ++i) {
        int half = (i + 1) * size / (roof_h * 2);
        FillArea(center_x - half, top + i, half * 2, 1, BLACK);
    }
    int body_y = top + roof_h;
    FillArea(center_x - size / 2 + dp(3), body_y,
             size - dp(6), size - roof_h, BLACK);
    FillArea(center_x - dp(3), center_y + dp(4),
             dp(6), dp(8), WHITE);
}

static void draw_donut(int center_x, int center_y, int radius,
                       int thickness, double fraction)
{
    const double pi = 3.14159265358979323846;
    int inner = imax(0, radius - thickness);
    if (fraction < 0.0)
        fraction = 0.0;
    if (fraction > 1.0)
        fraction = 1.0;

    fill_circle(center_x, center_y, radius, 0xcccccc);
    if (fraction >= 1.0)
        fill_circle(center_x, center_y, radius, BLACK);
    if (inner > 0)
        fill_circle(center_x, center_y, inner, WHITE);

    if (fraction > 0.0 && fraction < 1.0) {
        double sweep = fraction * 2.0 * pi;
        int radius_squared = radius * radius;
        int inner_squared = inner * inner;
        for (int y = -radius; y <= radius; ++y) {
            int run_start = 0;
            int in_run = 0;
            for (int x = -radius; x <= radius; ++x) {
                int distance = x * x + y * y;
                int filled = distance <= radius_squared
                    && distance > inner_squared;
                if (filled) {
                    double angle = atan2((double)y, (double)x) + pi / 2.0;
                    if (angle < 0.0)
                        angle += 2.0 * pi;
                    filled = angle <= sweep;
                }
                if (filled && !in_run) {
                    run_start = x;
                    in_run = 1;
                } else if (!filled && in_run) {
                    FillArea(center_x + run_start, center_y + y,
                             x - run_start, 1, BLACK);
                    in_run = 0;
                }
            }
            if (in_run)
                FillArea(center_x + run_start, center_y + y,
                         radius - run_start + 1, 1, BLACK);
        }
    }
}

static void separator(int y)
{
    int margin = dp(28);
    DrawLine(margin, y, app.width - margin, y, BLACK);
}

static void free_cover_cache(void)
{
    int i;
    for (i = 0; i < COVER_CACHE_SLOTS; ++i) {
        free(cover_cache[i].bitmap);
        memset(&cover_cache[i], 0, sizeof(cover_cache[i]));
    }
    cover_cache_tick = 0;
}

static ibitmap *load_cover(const char *path, int width, int height)
{
    const char *dot;
    ibitmap *bitmap = NULL;
    int i;
    int victim = 0;
    if (!path || !*path || width <= 0 || height <= 0)
        return NULL;
    dot = strrchr(path, '.');
    const int is_png8 = (dot && !strcasecmp(dot, ".png") && LoadPNG8 != NULL);
    const int cache_w = is_png8 ? 0 : width;
    const int cache_h = is_png8 ? 0 : height;
    for (i = 0; i < COVER_CACHE_SLOTS; ++i) {
        if (cover_cache[i].bitmap
            && cover_cache[i].width == cache_w
            && cover_cache[i].height == cache_h
            && strcmp(cover_cache[i].path, path) == 0) {
            cover_cache[i].last_used = ++cover_cache_tick;
            return cover_cache[i].bitmap;
        }
    }
    if (dot && (!strcasecmp(dot, ".jpg") || !strcasecmp(dot, ".jpeg")))
        bitmap = LoadJPEG(path, width, height, 100, 100, 0);
    else if (dot && !strcasecmp(dot, ".png"))
        bitmap = LoadPNG8
            ? LoadPNG8(path)
            : LoadPNGStretch(path, width, height, 0, DITHER_PATTERN);
    else
        bitmap = LoadBitmap(path);
    if (!bitmap)
        return NULL;

    for (i = 0; i < COVER_CACHE_SLOTS; ++i) {
        if (!cover_cache[i].bitmap) {
            victim = i;
            break;
        }
        if (cover_cache[i].last_used < cover_cache[victim].last_used)
            victim = i;
    }
    free(cover_cache[victim].bitmap);
    memset(&cover_cache[victim], 0, sizeof(cover_cache[victim]));
    snprintf(cover_cache[victim].path, sizeof(cover_cache[victim].path),
             "%s", path);
    cover_cache[victim].width = cache_w;
    cover_cache[victim].height = cache_h;
    cover_cache[victim].bitmap = bitmap;
    cover_cache[victim].last_used = ++cover_cache_tick;
    return bitmap;
}

static int is_screen_inverted(void)
{
    static int cached = 0;
    static int have_cache = 0;
    static time_t last_check = 0;
    static time_t cfg_mtime = 0;
    static off_t cfg_size = -1;
    char cfg_path[640];
    snprintf(cfg_path, sizeof(cfg_path), "%s/system/config/global.cfg",
             bs_install_root());

    if (IvGetScreenModeInversion)
        return IvGetScreenModeInversion() ? 1 : 0;

    time_t now = time(NULL);
    if (have_cache && now >= last_check && (now - last_check) < 2)
        return cached;
    last_check = now;

    struct stat st;
    if (stat(cfg_path, &st) != 0) {
        cached = 0;
        have_cache = 1;
        cfg_mtime = 0;
        cfg_size = -1;
        return 0;
    }
    if (have_cache && st.st_mtime == cfg_mtime && st.st_size == cfg_size)
        return cached;

    int inverted = 0;
    FILE *file = fopen(cfg_path, "r");
    if (file) {
        char line[256];
        while (fgets(line, sizeof(line), file)) {
            char *p = line;
            while (*p == ' ' || *p == '\t')
                ++p;
            if (strncmp(p, "screen_mode_inverted", 20) == 0) {
                p += 20;
                while (*p == ' ' || *p == '\t')
                    ++p;
                if (*p == '=') {
                    ++p;
                    while (*p == ' ' || *p == '\t')
                        ++p;
                    inverted = atoi(p) != 0;
                    break;
                }
            }
        }
        fclose(file);
    }
    cached = inverted;
    have_cache = 1;
    cfg_mtime = st.st_mtime;
    cfg_size = st.st_size;
    return cached;
}

static void invert_bitmap(ibitmap *bitmap)
{
    size_t r, i;
    size_t height, scanline;
    if (!bitmap)
        return;
    if (bitmap->height <= 0 || bitmap->scanline <= 0)
        return;
    height = (size_t)bitmap->height;
    scanline = (size_t)bitmap->scanline;
    if (bitmap->depth == 32) {
        for (r = 0; r < height; ++r) {
            unsigned char *row = bitmap->data + r * scanline;
            for (i = 0; i < scanline; ++i) {
                if ((i & 3u) != 3u)
                    row[i] = (unsigned char)~row[i];
            }
        }
    } else {
        size_t size = scanline * height;
        for (i = 0; i < size; ++i)
            bitmap->data[i] = (unsigned char)~bitmap->data[i];
    }
}

static int draw_cover(const char *path, const char *title,
                      int x, int y, int width, int height)
{
    if (width <= 1 || height <= 1)
        return 0;
    width &= ~1;
    height &= ~1;
    ibitmap *bitmap = load_cover(path, width, height);
    if (bitmap) {
        int inverted = is_screen_inverted();
        if (inverted)
            invert_bitmap(bitmap);
        DrawBitmapRect(x, y, width, height, bitmap,
                       ALIGN_FIT | ALIGN_CENTER | VALIGN_MIDDLE);
        if (inverted)
            invert_bitmap(bitmap);
        return 1;
    }
    DrawRect(x, y, width, height, LGRAY);
    char initial[5] = "?";
    if (title && *title) {
        unsigned char lead = (unsigned char)title[0];
        size_t len = 0;
        if ((lead & 0x80) == 0)
            len = 1;
        else if ((lead & 0xE0) == 0xC0)
            len = 2;
        else if ((lead & 0xF0) == 0xE0)
            len = 3;
        else if ((lead & 0xF8) == 0xF0)
            len = 4;
        for (size_t i = 1; i < len; ++i) {
            if (!title[i] || ((unsigned char)title[i] & 0xC0) != 0x80) {
                len = 0;
                break;
            }
        }
        if (len > 0) {
            memcpy(initial, title, len);
            initial[len] = '\0';
        }
    }
    set_font(app.heading, DGRAY);
    text(x, y, width, height, initial, ALIGN_CENTER | VALIGN_MIDDLE);
    return 0;
}

static int content_top(void)
{
    return app.caption_height + app.tab_height;
}

static int overview_book_top(void)
{
    return content_top() + dp(10);
}

static void draw_header(void)
{
    int caption = app.caption_height;
    int tab_top = caption;
    if (DrawApplicationCaption) {
        irect title = {dp(56), 0, app.width - dp(112), caption,
                       ALIGN_CENTER | VALIGN_MIDDLE | DOTS};
        DrawApplicationCaption("BeyondStats", &title);
    } else {
        set_font(app.heading, BLACK);
        text(0, 0, app.width, caption, "BeyondStats",
             ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
    }
    draw_home_icon(dp(28), caption / 2);
    set_font(app.body, BLACK);
    draw_settings_icon(app.width - dp(28), caption / 2);
    DrawLine(0, caption - 1, app.width, caption - 1, LGRAY);

    int i;
    for (i = 0; i < TAB_COUNT; ++i) {
        int x = i * app.width / TAB_COUNT;
        int width = (i + 1) * app.width / TAB_COUNT - x;
        set_font(i == app.tab ? app.heading : app.body,
                 i == app.tab ? BLACK : 0x888888);
        text(x, tab_top, width, app.tab_height,
             tabs_en[i],
             ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
        if (i == app.tab)
            FillArea(x + width * 9 / 40,
                     tab_top + app.tab_height - dp(4),
                     width * 22 / 40, dp(4), BLACK);
    }
    DrawLine(0, tab_top + app.tab_height - 1, app.width,
             tab_top + app.tab_height - 1, LGRAY);
}

static void draw_metric_column(int x, int y, int width,
                               const char *value, const char *label)
{
    set_font(app.metric, BLACK);
    text(x, y, width - dp(8), dp(40), value,
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    set_font(app.small, 0x888888);
    text(x, y + dp(42), width - dp(8), dp(44), label,
         ALIGN_LEFT | VALIGN_TOP);
}

static void draw_card_frame(int x, int y, int w, int h);
static void draw_card_frame_r(int x, int y, int w, int h, int rad);

static void format_pages(int64_t pages, char out[32])
{
    if (pages < 0)
        pages = 0;
    char raw[24];
    snprintf(raw, sizeof(raw), "%lld", (long long)pages);
    size_t len = strlen(raw);
    size_t pos = 0;
    for (size_t i = 0; i < len && pos + 4 < 32; ++i) {
        if (i > 0 && (len - i) % 3 == 0)
            out[pos++] = ',';
        out[pos++] = raw[i];
    }
    out[pos++] = ' ';
    out[pos++] = 'p';
    out[pos] = '\0';
}

static int overview_book_cover_h(void)
{
    return app.width > app.height ? dp(96) : dp(132);
}

static void draw_overview(void)
{
    SetClip(0, content_top(), app.width,
            imax(0, app.content_height - content_top()));
    int margin = dp(28);
    int top = overview_book_top();
    int multi = app.reading.count > 1;
    int arrow_w = multi ? dp(30) : 0;
    int book_x = margin + arrow_w;
    int book_w = app.width - margin * 2 - arrow_w * 2;
    int cover_h = overview_book_cover_h();
    int cover_w = cover_h * 2 / 3;
    int info_x = book_x + cover_w + dp(18);
    int info_w = book_w - cover_w - dp(18);
    bs_current_book *cur = app.reading.count > 0
        ? &app.reading.books[app.book_idx] : NULL;

    if (multi) {
        set_font(app.heading, BLACK);
        if (app.book_idx > 0)
            DrawSymbol(margin, top + cover_h / 2 - dp(9), ARROW_LEFT);
        if (app.book_idx < (int)app.reading.count - 1)
            DrawSymbol(app.width - margin - dp(18), top + cover_h / 2 - dp(9),
                       ARROW_RIGHT);
    }

    int text_bottom = top + dp(60);

    if (cur && cur->ok) {
        draw_cover(cur->cover_path, cur->title,
                   book_x, top, cover_w, cover_h);
        set_font(app.heading, BLACK);
        text(info_x, top, info_w, dp(40), cur->title,
             ALIGN_LEFT | VALIGN_TOP | DOTS);
        set_font(app.small, 0x888888);
        text(info_x, top + dp(40), info_w, dp(26), cur->author,
             ALIGN_LEFT | VALIGN_TOP | DOTS);

        int percent = imax(0, imin(100, cur->percent));
        char value[96];
        snprintf(value, sizeof(value), "Progress: %d %%", percent);
        set_font(app.body, BLACK);
        text(info_x, top + dp(70), info_w, dp(28), value,
             ALIGN_LEFT | VALIGN_MIDDLE);
        int bar_y = top + dp(102);
        int bar_h = imax(2, dp(8));
        fill_round_rect(info_x, bar_y, info_w, bar_h, bar_h / 2, 0xeeeeee);
        int progress_w = info_w * percent / 100;
        if (progress_w > 0) {
            progress_w = imin(info_w, imax(progress_w, bar_h));
            fill_round_rect(info_x, bar_y, progress_w, bar_h,
                            bar_h / 2, BLACK);
        }

        char formatted[32];
        int line_y = bar_y + dp(14);
        set_font(app.small, 0x888888);
        format_time(add_i64_sat(cur->book_seconds, cur->prior_seconds),
                    formatted);
        snprintf(value, sizeof(value), "Read: %s", formatted);
        text(info_x, line_y, info_w, dp(24), value,
             ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
        line_y += dp(24);
        if (cur->left_seconds > 0) {
            format_time(cur->left_seconds, formatted);
            snprintf(value, sizeof(value), "Until end: about %s", formatted);
            text(info_x, line_y, info_w, dp(24), value,
                 ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
            line_y += dp(24);
        }
        text_bottom = line_y;
    } else {
        set_font(app.body, 0x888888);
        text(margin, top, app.width - margin * 2, dp(60),
             "No book opened yet",
             ALIGN_LEFT | VALIGN_MIDDLE);
    }

    int cover_bottom = top + cover_h;
    int section_bottom = imax(cover_bottom, text_bottom);

    if (multi) {
        int dots_y = section_bottom + dp(6);
        int dot_r = dp(4);
        int dot_gap = dp(8);
        int dots_w = (int)app.reading.count * (dot_r * 2 + dot_gap) - dot_gap;
        int dots_x = app.width / 2 - dots_w / 2;
        for (int i = 0; i < (int)app.reading.count; ++i) {
            int cx = dots_x + i * (dot_r * 2 + dot_gap) + dot_r;
            int cy = dots_y + dot_r;
            if (i == app.book_idx)
                fill_circle(cx, cy, dot_r, BLACK);
            else
                draw_circle(cx, cy, dot_r, BLACK);
        }
        section_bottom = dots_y + dot_r * 2;
    }

    int content_w = imax(dp(200), app.width - margin * 2);
    char value[64];
    int second_separator = section_bottom + dp(10);
    if (cur && cur->ok) {
        int first_separator = section_bottom + dp(10);
        separator(first_separator);
        int card_y = first_separator + dp(8);
        int card_pad_x = dp(14);
        int card_pad_y = dp(10);
        int inner_w = imax(dp(120), content_w - card_pad_x * 2);
        int col_w = inner_w / 3;
        const char *m_labels[3] = {
            "Read Today",
            "Avg. Min. / Session",
            "Avg. Pages / Hour"
        };
        char m_vals[3][32];
        format_time(cur->today_seconds, m_vals[0]);
        snprintf(m_vals[1], sizeof(m_vals[1]), "%.0f", cur->avg_session_min);
        if (cur->pages_per_min > 0)
            snprintf(m_vals[2], sizeof(m_vals[2]), "%.0f", cur->pages_per_min * 60);
        else
            snprintf(m_vals[2], sizeof(m_vals[2]), "%s", "—");

        int val_h = dp(32);
        int gap_vl = dp(2);
        int col_lbl_h[3];
        int max_lbl_h = dp(18);
        set_font(app.small, 0x888888);
        for (int m = 0; m < 3; ++m) {
            int h = TextRectHeight(col_w - dp(8), m_labels[m],
                                   ALIGN_LEFT | VALIGN_TOP);
            col_lbl_h[m] = imax(dp(18), imin(h, dp(40)));
            if (col_lbl_h[m] > max_lbl_h)
                max_lbl_h = col_lbl_h[m];
        }
        int card_h = card_pad_y * 2 + val_h + gap_vl + max_lbl_h;
        draw_card_frame(margin, card_y, content_w, card_h);

        for (int m = 0; m < 3; ++m) {
            int mx = margin + card_pad_x + m * col_w;
            int col_h = val_h + gap_vl + col_lbl_h[m];
            int my = card_y + (card_h - col_h) / 2;
            set_font(app.metric, BLACK);
            text(mx, my, col_w - dp(8), val_h, m_vals[m],
                 ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
            set_font(app.small, 0x888888);
            text(mx, my + val_h + gap_vl, col_w - dp(8), col_lbl_h[m],
                 m_labels[m], ALIGN_LEFT | VALIGN_TOP);
        }
        second_separator = card_y + card_h + dp(8);
    }
    separator(second_separator);

    set_font(app.tiny, 0x888888);
    text(margin, second_separator + dp(3), content_w, dp(18),
         "ALL BOOKS", ALIGN_LEFT | VALIGN_MIDDLE);

    /* Bottom dual-card row: Left = ALL BOOKS triangle card,
     * Right = Pages turned & Lifetime Rhythm */
    int card_gap = dp(12);
    int card_w = imax(dp(120), (content_w - card_gap) / 2);
    int l_card_x = margin;
    int r_card_x = margin + content_w - card_w;
    int b_card_y = second_separator + dp(24);
    int avail_card_h = imax(dp(160), app.content_height - b_card_y - dp(8));
    int b_card_h = app.width > app.height ? avail_card_h : imax(dp(194), avail_card_h);

    draw_card_frame(l_card_x, b_card_y, card_w, b_card_h);
    draw_card_frame(r_card_x, b_card_y, card_w, b_card_h);

    /* ==================== LEFT CARD: LIBRARY PROGRESS & LIFETIME READING ==================== */
    int l_pad = dp(8);
    int l_in_x = l_card_x + l_pad;
    int l_in_w = imax(dp(80), card_w - l_pad * 2);
    int bot_box_h = imax(dp(56), imin(dp(84), b_card_h / 4));
    int top_box_h = imax(dp(106), b_card_h - l_pad * 2 - dp(6) - bot_box_h);
    int top_box_y = b_card_y + l_pad;
    int bot_box_y = top_box_y + top_box_h + dp(6);

    draw_card_frame_r(l_in_x, top_box_y, l_in_w, top_box_h, dp(8));
    draw_card_frame_r(l_in_x, bot_box_y, l_in_w, bot_box_h, dp(8));

    set_font(app.small_bold ? app.small_bold : app.small, BLACK);
    text(l_in_x + dp(8), top_box_y + dp(4), l_in_w - dp(16), dp(20),
         "LIBRARY PROGRESS", ALIGN_LEFT | VALIGN_MIDDLE | DOTS);

    int inner_x = l_in_x + dp(6);
    int inner_w = imax(dp(64), l_in_w - dp(12));
    int half_gap = dp(6);
    int half_w = imax(dp(30), (inner_w - half_gap) / 2);
    int avail_top_h = imax(dp(68), top_box_h - dp(28));
    int max_donut_w = half_w * 84 / 100;
    int max_donut_h = imax(dp(48), avail_top_h - dp(40)) * 88 / 100;
    int donut_size = imax(dp(48), imin(dp(96), imin(max_donut_w, max_donut_h)));
    int ring_w = imax(dp(6), donut_size * 115 / 1000);
    int top_block_h = donut_size + dp(6) + dp(32);
    int tri_y = top_box_y + dp(24) + imax(0, (avail_top_h - top_block_h) / 2);

    /* Top-left vertex: responsive circular progress ring */
    int donut_x = inner_x + (half_w - donut_size) / 2;
    int donut_y = tri_y;
    double finished_fraction = app.overall.finished_fraction;
    if (finished_fraction < 0.0)
        finished_fraction = 0.0;
    if (finished_fraction > 1.0)
        finished_fraction = 1.0;
    draw_donut(donut_x + donut_size / 2, donut_y + donut_size / 2,
               donut_size / 2 - dp(2), ring_w, finished_fraction);
    snprintf(value, sizeof(value), "%d %%",
             (int)(finished_fraction * 100.0 + 0.5));
    set_font(donut_size >= dp(74) ? app.heading : app.small, BLACK);
    text(donut_x, donut_y, donut_size, donut_size, value,
         ALIGN_CENTER | VALIGN_MIDDLE);
    set_font(app.tiny, BLACK);
    text(inner_x, donut_y + donut_size + dp(4), half_w, dp(32),
         "of your books finished", ALIGN_CENTER | VALIGN_TOP);

    /* Top-right vertex: Books finished / total books in storage */
    int tr_x = inner_x + half_w + half_gap;
    snprintf(value, sizeof(value), "%d / %d",
             app.overall.books_finished, app.overall.books_total);
    set_font(strlen(value) > 7 ? app.heading : app.metric, BLACK);
    text(tr_x, tri_y, half_w, donut_size, value,
         ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
    set_font(app.tiny, BLACK);
    text(tr_x, tri_y + donut_size + dp(4), half_w, dp(32),
         "Books finished", ALIGN_CENTER | VALIGN_TOP);

    /* Bottom mini-card: Lifetime reading centered */
    int lt_val_h = dp(30);
    int lt_lbl_h = dp(18);
    int lt_y = bot_box_y + imax(dp(3), (bot_box_h - (lt_val_h + dp(2) + lt_lbl_h)) / 2);
    snprintf(value, sizeof(value), "%.1f h", app.overall.total_hours);
    set_font(app.metric, BLACK);
    text(l_in_x + dp(6), lt_y, l_in_w - dp(12), lt_val_h, value,
         ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
    set_font(app.tiny, BLACK);
    text(l_in_x + dp(6), lt_y + lt_val_h + dp(2), l_in_w - dp(12), lt_lbl_h,
         "Lifetime reading", ALIGN_CENTER | VALIGN_MIDDLE | DOTS);

    /* ==================== RIGHT CARD: PAGES TURNED & LIFETIME RHYTHM ==================== */
    int r_pad = dp(8);
    int r_in_x = r_card_x + r_pad;
    int r_in_w = imax(dp(80), card_w - r_pad * 2);

    /* Top inner mini-card: global total pages turned (same thick black border) */
    int mini_y = b_card_y + r_pad;
    int mini_h = dp(48);
    draw_card_frame_r(r_in_x, mini_y, r_in_w, mini_h, dp(8));
    char pages_str[32];
    format_pages(app.overall.total_pages_turned, pages_str);
    set_font(strlen(pages_str) > 8 ? app.body : app.heading, BLACK);
    text(r_in_x + dp(6), mini_y + dp(3), r_in_w - dp(12), dp(24),
         pages_str, ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
    set_font(app.tiny, BLACK);
    text(r_in_x + dp(6), mini_y + dp(27), r_in_w - dp(12), dp(18),
         "Pages turned", ALIGN_CENTER | VALIGN_MIDDLE | DOTS);

    /* Bottom inner sub-card: WHEN YOU READ (same thick black border & pure black text) */
    int sub_y = mini_y + mini_h + dp(6);
    int sub_h = imax(dp(116), b_card_y + b_card_h - r_pad - sub_y);
    draw_card_frame_r(r_in_x, sub_y, r_in_w, sub_h, dp(8));

    set_font(app.small_bold ? app.small_bold : app.small, BLACK);
    text(r_in_x + dp(8), sub_y + dp(4), r_in_w - dp(16), dp(20),
         "WHEN YOU READ", ALIGN_LEFT | VALIGN_MIDDLE | DOTS);

    int has_rhythm = app.overall.has_rhythm != 0;
    int max_rhythm_pct = 0;
    if (has_rhythm) {
        for (int r = 0; r < 4; ++r) {
            int p = imax(0, imin(100, app.overall.rhythm_pct[r]));
            if (p > max_rhythm_pct)
                max_rhythm_pct = p;
        }
    }

    static const char *const r_labels[4] = {
        "Morning \xc2\xb7 06\xe2\x80\x93" "12",
        "Afternoon \xc2\xb7 12\xe2\x80\x93" "18",
        "Evening \xc2\xb7 18\xe2\x80\x93" "22",
        "Night \xc2\xb7 22\xe2\x80\x93" "06"
    };
    int bars_top = sub_y + dp(24);
    int bars_bottom = sub_y + sub_h - dp(21);
    int slot_h = imax(dp(22), (bars_bottom - bars_top) / 4);
    int row_x = r_in_x + dp(8);
    int row_w = imax(dp(40), r_in_w - dp(16));
    int lbl_h = dp(20);
    int bar_h = imax(2, dp(5));
    int gap_lb = dp(2);
    int row_h = lbl_h + gap_lb + bar_h;
    int pct_w = dp(38);
    SetClip(r_in_x + dp(2), bars_top, imax(0, r_in_w - dp(4)),
            imax(0, bars_bottom - bars_top));
    for (int r = 0; r < 4; ++r) {
        int ry = bars_top + r * slot_h + imax(0, (slot_h - row_h) / 2);
        int pct = has_rhythm ? imax(0, imin(100, app.overall.rhythm_pct[r])) : 0;
        int is_peak = (has_rhythm && pct > 0 && pct == max_rhythm_pct);
        ifont *row_font = (is_peak && app.small_bold) ? app.small_bold : app.small;

        set_font(row_font, BLACK);
        text(row_x, ry, imax(dp(20), row_w - pct_w - dp(4)), lbl_h,
             r_labels[r], ALIGN_LEFT | VALIGN_MIDDLE | DOTS);

        char pct_str[16];
        if (has_rhythm)
            snprintf(pct_str, sizeof(pct_str), "%d%%", pct);
        else
            snprintf(pct_str, sizeof(pct_str), "\xe2\x80\x94");
        set_font(row_font, BLACK);
        text(row_x + row_w - pct_w, ry, pct_w, lbl_h,
             pct_str, ALIGN_RIGHT | VALIGN_MIDDLE);

        int by = ry + lbl_h + gap_lb;
        fill_round_rect(row_x, by, row_w, bar_h, bar_h / 2, 0xc8c8c8);
        if (has_rhythm && pct > 0) {
            int fw = row_w * pct / 100;
            fw = imin(row_w, imax(fw, bar_h));
            fill_round_rect(row_x, by, fw, bar_h, bar_h / 2, BLACK);
        }
    }
    SetClip(0, content_top(), app.width,
            imax(0, app.content_height - content_top()));

    if (has_rhythm && app.overall.peak_hour_start >= 0) {
        int h0 = app.overall.peak_hour_start % 24;
        int h1 = (h0 + 2) % 24;
        snprintf(value, sizeof(value), "Peak: %02d:00 \xe2\x80\x93 %02d:00", h0, h1);
    } else {
        snprintf(value, sizeof(value), "No reading data yet");
    }
    set_font(app.tiny, BLACK);
    text(r_in_x + dp(6), sub_y + sub_h - dp(20), r_in_w - dp(12), dp(18),
         value, ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
    SetClip(0, 0, app.width, app.height);
}

static void format_hours(int64_t seconds, char out[32])
{
    if (seconds <= 0) {
        snprintf(out, 32, "0");
        return;
    }
    snprintf(out, 32, "%.1f", (double)seconds / 3600.0);
}

static int is_leap_year(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static int days_in_month(int year, int month)
{
    static const int dim_base[] =
        {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12)
        month = 1;
    return dim_base[month - 1] + (month == 2 && is_leap_year(year) ? 1 : 0);
}

static int month_first_day(int month, int leap)
{
    static const int starts[] =
        {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    if (month < 1 || month > 12)
        month = 1;
    return starts[month - 1] + (leap && month > 2);
}

static int heatmap_can_retreat(void)
{
    return app.heatmap_year > 1970 || app.heatmap_month > 1;
}

static int heatmap_can_advance(void)
{
    return app.heatmap_year < app.real_year
        || (app.heatmap_year == app.real_year
            && app.heatmap_month < app.real_month);
}

static const bs_year *streak_card_year(void)
{
    if (app.heatmap_year == app.real_year)
        return &app.year;
    if (app.heatmap_loaded_year != app.heatmap_year && app.context) {
        bs_error ignored;
        memset(&ignored, 0, sizeof(ignored));
        memset(&app.heatmap_year_data, 0, sizeof(app.heatmap_year_data));
        if (bs_load_year(app.context, app.heatmap_year,
                         &app.heatmap_year_data, &ignored) == 0)
            app.heatmap_loaded_year = app.heatmap_year;
    }
    if (app.heatmap_loaded_year == app.heatmap_year
        && app.heatmap_year_data.days > 0)
        return &app.heatmap_year_data;
    return NULL;
}

static int graph_nice_ceiling_min(int64_t max_secs)
{
    static const int steps[] =
        {10, 20, 30, 60, 90, 120, 180, 240, 360, 480, 720};
    if (max_secs <= 0)
        return 60;
    int64_t m = (max_secs + 59) / 60;
    for (size_t i = 0; i < sizeof(steps) / sizeof(steps[0]); ++i) {
        if (m <= steps[i])
            return steps[i];
    }
    int64_t rounded = ((m + 119) / 120) * 120;
    return rounded > 1440 ? 1440 : (int)rounded;
}

static void graph_fmt_tick(int mins, char *out, size_t sz)
{
    if (mins <= 0)
        snprintf(out, sz, "0");
    else if (mins < 60)
        snprintf(out, sz, "%dm", mins);
    else if (mins % 60 == 0)
        snprintf(out, sz, "%dh", mins / 60);
    else
        snprintf(out, sz, "%.1fh", (double)mins / 60.0);
}

static void graph_fmt_compact_dur(int64_t secs, char *out, size_t sz)
{
    if (secs <= 0) {
        snprintf(out, sz, "0m");
        return;
    }
    if (secs < 60) {
        snprintf(out, sz, "<1m");
        return;
    }
    int64_t h = secs / 3600;
    int m = (int)((secs % 3600) / 60);
    if (h > 0)
        snprintf(out, sz, "%lldh %02dm", (long long)h, m);
    else
        snprintf(out, sz, "%dm", m);
}

static void graph_format_title(const bs_daily_series *s, int compact,
                               char *out, size_t sz)
{
    if (!s || s->count <= 0) {
        snprintf(out, sz, "Last 7 days");
        return;
    }
    const bs_daily_point *first = &s->days[0];
    const bs_daily_point *last = &s->days[s->count - 1];
    const char *m1 = month_name(first->month);
    const char *m2 = month_name(last->month);
    const char *sep = compact ? "\xe2\x80\x93" : " \xe2\x80\x93 ";
    if (first->year == last->year && first->month == last->month) {
        if (last->year != app.real_year) {
            if (compact)
                snprintf(out, sz, "%s %d%s%d '%02d",
                         m1, first->day, sep, last->day, last->year % 100);
            else
                snprintf(out, sz, "%s %d%s%d, %d",
                         m1, first->day, sep, last->day, last->year);
        } else {
            snprintf(out, sz, "%s %d%s%d", m1, first->day, sep, last->day);
        }
    } else if (last->year != app.real_year) {
        snprintf(out, sz, "%s %d%s%s %d '%02d",
                 m1, first->day, sep, m2, last->day, last->year % 100);
    } else {
        snprintf(out, sz, "%s %d%s%s %d",
                 m1, first->day, sep, m2, last->day);
    }
}

static void graph_format_footer(const bs_daily_series *s, int active_bar,
                                char *out, size_t sz)
{
    if (s && active_bar >= 0 && active_bar < s->count) {
        const bs_daily_point *pt = &s->days[active_bar];
        if (pt->seconds > 0 && pt->seconds < 60) {
            snprintf(out, sz, "%s %d · <1 min",
                     month_name(pt->month), pt->day);
        } else {
            char dur[32];
            format_time(pt->seconds, dur);
            snprintf(out, sz, "%s %d · %s",
                     month_name(pt->month), pt->day, dur);
        }
        return;
    }
    if (!s || s->total_seconds <= 0) {
        snprintf(out, sz, "0 min total");
        return;
    }
    if (s->total_seconds < 60) {
        snprintf(out, sz, "<1 min total");
        return;
    }
    char tot_s[32], avg_s[32];
    int64_t avg = s->total_seconds / imax(1, s->count);
    graph_fmt_compact_dur(s->total_seconds, tot_s, sizeof(tot_s));
    graph_fmt_compact_dur(avg, avg_s, sizeof(avg_s));
    snprintf(out, sz, "Total %s · avg %s", tot_s, avg_s);
}

static void draw_card_frame_r(int x, int y, int w, int h, int rad)
{
    int border = imax(2, dp(2));
    fill_round_rect(x, y, w, h, rad, BLACK);
    fill_round_rect(x + border, y + border, w - border * 2, h - border * 2,
                    imax(1, rad - border), WHITE);
}

static void draw_card_frame(int x, int y, int w, int h)
{
    draw_card_frame_r(x, y, w, h, dp(12));
}

static void draw_top_round_bar(int x, int y, int w, int h,
                               int radius, int color)
{
    if (w <= 0 || h <= 0)
        return;
    int r = imin(radius, imin(w / 3, h / 2));
    if (r <= 0) {
        FillArea(x, y, w, h, color);
        return;
    }
    fill_round_rect(x, y, w, h, r, color);
    FillArea(x, y + h - r, w, r, color);
}

static int streak_cols(void)
{
    int margin = dp(28);
    int width = app.width - margin * 2;
    return width >= dp(650) ? 6 : 3;
}

static int streak_top_bottom(void)
{
    int cols = streak_cols();
    int rows = (6 + cols - 1) / cols;
    int top = content_top() + dp(12);
    int row_h = dp(84);
    return top + rows * row_h + dp(4);
}

static streak_cards_layout streak_layout(int top_bottom)
{
    streak_cards_layout l;
    memset(&l, 0, sizeof(l));
    l.margin = dp(28);
    int content_w = imax(dp(240), app.width - l.margin * 2);
    l.legend_y = app.content_height - dp(32);

    l.card_gap = dp(16);
    l.card_w = imax(dp(120), (content_w - l.card_gap) / 2);
    l.l_card_x = l.margin;
    l.r_card_x = l.margin + content_w - l.card_w;
    l.pad = dp(12);
    l.arrow_w = dp(28);
    l.arrow_hit = dp(40);
    l.header_h = dp(26);
    l.footer_h = dp(22);

    int area_top = top_bottom + dp(14);
    int area_bottom = l.legend_y - dp(12);
    int area_h = imax(dp(140), area_bottom - area_top);

    l.card_y = area_top;
    l.card_h = area_h;
    l.header_y = l.card_y + l.pad;
    l.footer_y = l.card_y + l.card_h - l.pad - l.footer_h;

    /* Left card: full inner width reclaimed with arrows in header row */
    int inner_w = imax(dp(40), l.card_w - l.pad * 2);
    int body_top = l.header_y + l.header_h + dp(8);
    int body_bottom = l.footer_y - dp(8);
    int body_h = imax(dp(40), body_bottom - body_top);
    l.wd_h = dp(18);
    int wd_gap = dp(4);
    int max_grid_h = imax(dp(40), body_h - l.wd_h - wd_gap);

    int cell_w = (inner_w * 100) / (700 + 6 * 18);
    int cell_h = (max_grid_h * 100) / (600 + 5 * 18);
    l.cell = imax(dp(6), imin(imin(cell_w, cell_h), dp(32)));
    l.gap = imax(1, l.cell * 18 / 100);
    l.grid_w = 7 * l.cell + 6 * l.gap;
    l.grid_h = 6 * l.cell + 5 * l.gap;

    int content_block_h = l.wd_h + wd_gap + l.grid_h;
    l.wd_y = body_top + imax(0, (body_h - content_block_h) / 2);
    l.grid_x = l.l_card_x + (l.card_w - l.grid_w) / 2;
    l.grid_y = l.wd_y + l.wd_h + wd_gap;

    /* Right card: 7-day reading bar graph plot region */
    l.y_axis_w = dp(34);
    l.y_axis_gap = dp(6);
    l.x_label_h = dp(18);
    l.x_label_gap = dp(4);
    int footer_gap = dp(6);
    l.plot_x = l.r_card_x + l.pad + l.y_axis_w + l.y_axis_gap;
    l.plot_w = imax(dp(40), inner_w - l.y_axis_w - l.y_axis_gap);
    l.plot_top = l.header_y + l.header_h + dp(18);
    l.plot_bottom = imax(l.plot_top + dp(40),
                         l.footer_y - footer_gap - l.x_label_h - l.x_label_gap);
    l.plot_h = imax(dp(40), l.plot_bottom - l.plot_top);
    return l;
}

static void draw_streak(void)
{
    int margin = dp(28);
    int top = content_top() + dp(12);
    int width = app.width - margin * 2;
    int cols = streak_cols();
    int col_w = width / cols;
    int row_h = dp(84);

    char vals[6][32];
    const char *labels[6];
    format_hours(app.year.month_seconds, vals[0]);
    labels[0] = "Hours read this month";
    snprintf(vals[1], sizeof(vals[1]), "%d", app.year.month_days_read);
    labels[1] = "Days read this month";
    format_hours(app.year.year_seconds, vals[2]);
    labels[2] = "Hours read this year";
    snprintf(vals[3], sizeof(vals[3]), "%d", app.year.days_read);
    labels[3] = "Days read this year";
    if (app.year.lifetime_hours > 0.0)
        snprintf(vals[4], sizeof(vals[4]), "%.1f", app.year.lifetime_hours);
    else
        snprintf(vals[4], sizeof(vals[4]), "0");
    labels[4] = "Lifetime reading hours";
    snprintf(vals[5], sizeof(vals[5]), "%d", app.year.books_finished);
    labels[5] = "Books read this year";

    int i;
    for (i = 0; i < 6; ++i) {
        int col = i % cols;
        int row = i / cols;
        draw_metric_column(margin + col * col_w, top + row * row_h,
                           col_w, vals[i], labels[i]);
    }

    int rows = (6 + cols - 1) / cols;
    int sep_y = top + rows * row_h + dp(4);
    separator(sep_y);

    char value[256];
    streak_cards_layout l = streak_layout(streak_top_bottom());
    const bs_year *cyr = streak_card_year();
    int leap = is_leap_year(app.heatmap_year);
    int ndays = days_in_month(app.heatmap_year, app.heatmap_month);
    int doy0 = month_first_day(app.heatmap_month, leap);
    int first_wd = cyr ? ((cyr->start_weekday + doy0) % 7) : 0;
    int compact_card = l.card_w < dp(240);

    /* ==================== LEFT CARD: 1-MONTH HEATMAP ==================== */
    draw_card_frame(l.l_card_x, l.card_y, l.card_w, l.card_h);

    /* Unified header: [ ‹  Month Year  › ] */
    snprintf(value, sizeof(value), "%s %d",
             compact_card ? month_name(app.heatmap_month)
                          : month_full_name(app.heatmap_month),
             app.heatmap_year);
    set_font(app.heading, BLACK);
    text(l.l_card_x + l.pad + l.arrow_w, l.header_y,
         imax(dp(20), l.card_w - (l.pad + l.arrow_w) * 2), l.header_h,
         value, ALIGN_CENTER | VALIGN_MIDDLE | DOTS);

    set_font(app.heading, heatmap_can_retreat() ? BLACK : 0xbbbbbb);
    text(l.l_card_x + l.pad, l.header_y, l.arrow_w, l.header_h,
         "\xe2\x80\xb9", ALIGN_CENTER | VALIGN_MIDDLE);
    set_font(app.heading, heatmap_can_advance() ? BLACK : 0xbbbbbb);
    text(l.l_card_x + l.card_w - l.pad - l.arrow_w, l.header_y,
         l.arrow_w, l.header_h, "\xe2\x80\xba", ALIGN_CENTER | VALIGN_MIDDLE);

    if (!cyr) {
        set_font(app.small, 0x888888);
        text(l.l_card_x + l.pad, l.wd_y, l.card_w - l.pad * 2,
             imax(dp(30), l.footer_y - l.wd_y),
             "Could not load year", ALIGN_CENTER | VALIGN_MIDDLE);
    } else {
        /* Weekday initials aligned over the 7 grid columns. */
        static const char *wd_init[7] = {"M", "T", "W", "T", "F", "S", "S"};
        set_font(app.tiny, 0x888888);
        for (i = 0; i < 7; ++i) {
            int cx = l.grid_x + i * (l.cell + l.gap);
            text(cx, l.wd_y, l.cell, l.wd_h, wd_init[i],
                 ALIGN_CENTER | VALIGN_MIDDLE);
        }

        /* Single-month heatmap squares. */
        int read_cnt = 0;
        for (i = 0; i < ndays; ++i) {
            int slot = first_wd + i;
            int col = slot % 7;
            int row = slot / 7;
            int cx = l.grid_x + col * (l.cell + l.gap);
            int cy = l.grid_y + row * (l.cell + l.gap);
            int idx = doy0 + i;
            int state = (idx >= 0 && idx < cyr->days) ? cyr->heat[idx] : 0;
            if (state > 0)
                ++read_cnt;
            fill_round_rect(cx, cy, l.cell, l.cell, imax(1, l.cell / 7),
                            state ? BLACK : 0xd8d8d8);
            if (state == 2)
                fill_circle(cx + l.cell / 2, cy + l.cell / 2,
                            imax(dp(2), l.cell * 15 / 100), WHITE);
            if (i + 1 == app.heatmap_active_day)
                DrawRect(cx, cy, l.cell, l.cell, state ? 0x888888 : BLACK);
        }

        /* Left card footer: selected day tooltip or monthly reading-day summary. */
        if (app.heatmap_active_day >= 1 && app.heatmap_active_day <= ndays) {
            int idx = doy0 + app.heatmap_active_day - 1;
            int st = (idx >= 0 && idx < cyr->days) ? cyr->heat[idx] : 0;
            const char *st_label = st == 2
                ? "Book finished"
                : st == 1 ? "Read"
                          : "Not read";
            snprintf(value, sizeof(value), "%s %d · %s",
                     month_name(app.heatmap_month), app.heatmap_active_day, st_label);
            set_font(app.tiny, BLACK);
        } else {
            snprintf(value, sizeof(value), "%d %s",
                     read_cnt, read_cnt == 1 ? "reading day" : "reading days");
            set_font(app.tiny, 0x888888);
        }
        text(l.l_card_x + l.pad, l.footer_y, l.card_w - l.pad * 2, l.footer_h,
             value, ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
    }

    /* ==================== RIGHT CARD: DAILY STATS GRAPH ==================== */
    draw_card_frame(l.r_card_x, l.card_y, l.card_w, l.card_h);

    /* Unified header: [ ‹  Dec 24 – 30  › ] */
    graph_format_title(&app.daily_series, compact_card, value, sizeof(value));
    set_font(app.heading, BLACK);
    text(l.r_card_x + l.pad + l.arrow_w, l.header_y,
         imax(dp(20), l.card_w - (l.pad + l.arrow_w) * 2), l.header_h,
         value, ALIGN_CENTER | VALIGN_MIDDLE | DOTS);

    set_font(app.heading, app.daily_series.can_retreat ? BLACK : 0xbbbbbb);
    text(l.r_card_x + l.pad, l.header_y, l.arrow_w, l.header_h,
         "\xe2\x80\xb9", ALIGN_CENTER | VALIGN_MIDDLE);
    set_font(app.heading, app.daily_series.can_advance ? BLACK : 0xbbbbbb);
    text(l.r_card_x + l.card_w - l.pad - l.arrow_w, l.header_y,
         l.arrow_w, l.header_h, "\xe2\x80\xba", ALIGN_CENTER | VALIGN_MIDDLE);

    /* Y-axis ticks (yMax, yMax/2, 0) + horizontal guide lines + baseline */
    int y_max_min = graph_nice_ceiling_min(app.daily_series.max_seconds);
    int64_t y_max_secs = (int64_t)y_max_min * 60;
    int tick_mins[3] = {y_max_min, y_max_min / 2, 0};
    int tick_y[3] = {l.plot_top, l.plot_top + l.plot_h / 2, l.plot_bottom};
    for (i = 0; i < 3; ++i) {
        char tbuf[16];
        graph_fmt_tick(tick_mins[i], tbuf, sizeof(tbuf));
        set_font(app.tiny, 0x888888);
        text(l.r_card_x + l.pad, tick_y[i] - dp(9), l.y_axis_w, dp(18),
             tbuf, ALIGN_RIGHT | VALIGN_MIDDLE);
        if (i == 2)
            FillArea(l.plot_x, tick_y[i], l.plot_w, imax(1, dp(1)), 0x888888);
        else
            FillArea(l.plot_x, tick_y[i], l.plot_w, 1, 0xd8d8d8);
    }

    /* 7 solid vertical bars + X-axis day numbers */
    int bar_cnt = app.daily_series.count;
    if (bar_cnt > 0) {
        int slot_w = imax(1, l.plot_w / bar_cnt);
        int bar_w = imax(dp(10), imin(slot_w * 56 / 100, dp(24)));
        int has_sel = app.graph_active_bar >= 0
                      && app.graph_active_bar < bar_cnt;
        for (i = 0; i < bar_cnt; ++i) {
            int sx = l.plot_x + (i * l.plot_w) / bar_cnt;
            int sx_next = l.plot_x + ((i + 1) * l.plot_w) / bar_cnt;
            int sw = imax(1, sx_next - sx);
            int bx = sx + (sw - bar_w) / 2;
            int64_t secs = app.daily_series.days[i].seconds;
            int selected = (has_sel && app.graph_active_bar == i);
            int bar_color = (!has_sel || selected) ? BLACK : 0x888888;
            if (secs > 0) {
                int raw_h = (int)((secs * (int64_t)l.plot_h) / y_max_secs);
                int bar_h = imin(l.plot_h, imax(imax(3, dp(3)), raw_h));
                draw_top_round_bar(bx, l.plot_bottom - bar_h, bar_w, bar_h,
                                   dp(3), bar_color);
            }
            if (selected)
                FillArea(bx, l.plot_bottom, bar_w, imax(2, dp(2)), BLACK);
            char day_s[8];
            snprintf(day_s, sizeof(day_s), "%d", app.daily_series.days[i].day);
            set_font(app.tiny, selected ? BLACK : 0x888888);
            text(sx, l.plot_bottom + l.x_label_gap, sw, l.x_label_h,
                 day_s, ALIGN_CENTER | VALIGN_MIDDLE);
        }
    }

    /* Empty-window message over white pill backdrop so 50% gridline stays clean */
    if (app.daily_series.total_seconds <= 0) {
        int pill_h = dp(24);
        int pill_w = imin(l.plot_w - dp(8), dp(148));
        if (pill_w > dp(20)) {
            int pill_x = l.plot_x + (l.plot_w - pill_w) / 2;
            int pill_y = l.plot_top + (l.plot_h - pill_h) / 2;
            fill_round_rect(pill_x, pill_y, pill_w, pill_h, dp(4), WHITE);
            set_font(app.tiny, 0x888888);
            text(pill_x + dp(4), pill_y, pill_w - dp(8), pill_h,
                 "No reading recorded", ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
        }
    }

    /* Right card footer: selected bar details or window total + daily average */
    graph_format_footer(&app.daily_series, app.graph_active_bar,
                        value, sizeof(value));
    set_font(app.tiny,
             (app.graph_active_bar >= 0
              && app.graph_active_bar < app.daily_series.count)
             ? BLACK : 0x888888);
    text(l.r_card_x + l.pad, l.footer_y, l.card_w - l.pad * 2, l.footer_h,
         value, ALIGN_CENTER | VALIGN_MIDDLE | DOTS);

    /* Compact legend pinned cleanly to the bottom edge */
    int legend_x = l.margin;
    int legend_cell = dp(12);
    fill_round_rect(legend_x, l.legend_y, legend_cell, legend_cell,
                    dp(3), 0xd8d8d8);
    set_font(app.tiny, 0x888888);
    text(legend_x + legend_cell + dp(5), l.legend_y - dp(4), dp(72), dp(20),
         "not read", ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    legend_x += dp(96);
    fill_round_rect(legend_x, l.legend_y, legend_cell, legend_cell,
                    dp(3), BLACK);
    text(legend_x + legend_cell + dp(5), l.legend_y - dp(4), dp(50), dp(20),
         "read", ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    legend_x += dp(72);
    fill_round_rect(legend_x, l.legend_y, legend_cell, legend_cell,
                    dp(3), BLACK);
    fill_circle(legend_x + legend_cell / 2, l.legend_y + legend_cell / 2,
                imax(2, dp(2)), WHITE);
    text(legend_x + legend_cell + dp(5), l.legend_y - dp(4), dp(104), dp(20),
         "book finished",
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
}

static int calendar_rows(void)
{
    int rows = (app.month.first_weekday + app.month.days + 6) / 7;
    return imax(1, rows);
}

static int calendar_grid_top(void)
{
    return content_top() + dp(58) + dp(30) + dp(6);
}

static int calendar_can_retreat(void)
{
    return app.calendar_year > 1970 || app.calendar_month > 1;
}

static int calendar_can_advance(void)
{
    return app.calendar_year < app.real_year
        || (app.calendar_year == app.real_year
            && app.calendar_month < app.real_month);
}

static void draw_calendar(void)
{
    int margin = dp(28);
    int top = content_top();
    int month_h = dp(58);
    int weekdays_h = dp(30);
    char title[64];
    snprintf(title, sizeof(title), "%s %d", month_full_name(app.calendar_month),
             app.calendar_year);

    set_font(app.heading, BLACK);
    text(0, top, app.width, month_h, title, ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
    set_font(app.heading, BLACK);
    if (calendar_can_retreat())
        DrawSymbol(margin, top + month_h / 2 - dp(9), ARROW_LEFT);
    if (calendar_can_advance())
        DrawSymbol(app.width - margin - dp(18), top + month_h / 2 - dp(9),
                   ARROW_RIGHT);

    int cell_w = imax(1, (app.width - margin * 2) / 7);
    int i;
    set_font(app.small, 0x888888);
    for (i = 0; i < 7; ++i)
        text(margin + i * cell_w, top + month_h, cell_w, weekdays_h,
             weekdays_en[i],
             ALIGN_CENTER | VALIGN_MIDDLE);

    int grid_top = calendar_grid_top();
    int rows = calendar_rows();
    int cell_h = imax(1, (app.content_height - grid_top - dp(16)) / rows);
    for (i = 0; i < app.month.days; ++i) {
        int index = app.month.first_weekday + i;
        int x = margin + (index % 7) * cell_w;
        int y = grid_top + (index / 7) * cell_h;
        DrawRect(x, y, cell_w, cell_h, LGRAY);
        char day[8];
        snprintf(day, sizeof(day), "%d", i + 1);
        set_font(app.small, BLACK);
        text(x + dp(5), y + dp(3), dp(28), dp(26), day,
             ALIGN_LEFT | VALIGN_TOP);
        if (app.month.day[i].book_count) {
            bs_book *book = &app.month.day[i].books[0];
            int cover_x = x + dp(30);
            int cover_y = y + dp(3);
            int cover_w = cell_w - dp(33);
            int cover_h = cell_h - dp(6);
            draw_cover(book->cover_path, book->title,
                       cover_x, cover_y, cover_w, cover_h);
            if (app.month.day[i].book_count > 1) {
                int badge = dp(26);
                int badge_x = x + cell_w - badge / 2 - dp(2);
                int badge_y = y + cell_h - badge / 2 - dp(2);
                fill_circle(badge_x, badge_y, badge / 2, BLACK);
                char count[16];
                snprintf(count, sizeof(count), "+%u",
                         (unsigned)(app.month.day[i].book_count - 1));
                set_font(app.tiny, WHITE);
                text(badge_x - badge / 2, badge_y - badge / 2,
                     badge, badge, count, ALIGN_CENTER | VALIGN_MIDDLE);
            }
        }
    }
}

typedef struct {
    int margin;
    int gap;
    int columns;
    int cell_w;
    int cover_h;
    int tile_h;
    int grid_top;
    int visible_rows;
} completed_layout;

static completed_layout completed_grid_layout(void)
{
    completed_layout out;
    memset(&out, 0, sizeof(out));
    out.margin = dp(28);
    out.gap = dp(16);
    int target = dp(112);
    int cols = (app.width - 2 * out.margin + out.gap)
        / imax(1, target + out.gap);
    out.columns = imax(2, imin(6, cols));
    out.cell_w = (app.width - 2 * out.margin
                  - (out.columns - 1) * out.gap) / out.columns;
    out.cover_h = out.cell_w * 3 / 2;
    out.tile_h = out.cover_h + dp(42);
    out.grid_top = content_top() + dp(74);
    int available = app.content_height - out.grid_top - dp(48);
    out.visible_rows = imax(1, available / imax(1, out.tile_h + out.gap));
    return out;
}

static void short_title(const char *src, char *dst, size_t dst_size)
{
    if (!dst || dst_size == 0)
        return;
    dst[0] = '\0';
    if (!src)
        return;
    while (*src == ' ' || *src == '\t' || *src == '\r' || *src == '\n')
        ++src;
    const char *p = src;
    const char *end = src;
    int words = 0;
    int truncated = 0;
    while (*p) {
        while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n')
            ++p;
        end = p;
        ++words;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
            ++p;
        if (words >= 3 && *p) {
            truncated = 1;
            break;
        }
    }
    size_t len = (size_t)(end - src);
    const char *ellipsis = truncated ? "\xe2\x80\xa6" : "";
    size_t elen = strlen(ellipsis);
    if (len + elen >= dst_size) {
        len = dst_size > elen + 1 ? dst_size - elen - 1 : 0;
        while (len > 0 && (((unsigned char)src[len]) & 0xC0u) == 0x80u)
            --len;
    }
    memcpy(dst, src, len);
    memcpy(dst + len, ellipsis, elen);
    dst[len + elen] = '\0';
}

static void draw_completed(void)
{
    int margin = dp(28);
    int top = content_top() + dp(18);
    char heading[96];
    snprintf(heading, sizeof(heading), "%u %s",
             (unsigned)app.completed.count,
             app.completed.count == 1 ? "completed book"
                                       : "completed books");
    set_font(app.large, BLACK);
    text(margin, top, app.width - margin * 2, dp(42), heading,
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);

    if (!app.completed.count) {
        set_font(app.body, 0x888888);
        text(margin, content_top() + dp(130), app.width - margin * 2, dp(90),
             "No completed books yet",
             ALIGN_CENTER | VALIGN_MIDDLE);
        return;
    }

    completed_layout layout = completed_grid_layout();
    int per_page = layout.columns * layout.visible_rows;
    int pages = ((int)app.completed.count + per_page - 1) / per_page;
    if (app.completed_page < 0)
        app.completed_page = 0;
    if (app.completed_page >= pages)
        app.completed_page = pages - 1;
    int start = app.completed_page * per_page;
    int end = imin((int)app.completed.count, start + per_page);
    for (int i = start; i < end; ++i) {
        int slot = i - start;
        int col = slot % layout.columns;
        int row = slot / layout.columns;
        int x = layout.margin + col * (layout.cell_w + layout.gap);
        int y = layout.grid_top + row * (layout.tile_h + layout.gap);
        bs_current_book *book = &app.completed.books[i];
        draw_cover(book->cover_path, book->title, x, y,
                   layout.cell_w, layout.cover_h);
        char label[128];
        short_title(book->title, label, sizeof(label));
        set_font(app.tiny, BLACK);
        text(x, y + layout.cover_h + dp(4), layout.cell_w, dp(34), label,
             ALIGN_CENTER | VALIGN_TOP | DOTS);
    }
    if (pages > 1) {
        char page[64];
        snprintf(page, sizeof(page), "Page %d / %d",
                 app.completed_page + 1, pages);
        set_font(app.small, 0x888888);
        text(margin, app.content_height - dp(34), app.width - margin * 2,
             dp(26), page, ALIGN_CENTER | VALIGN_MIDDLE);
    }
}

static dialog_layout completed_detail_layout(void)
{
    dialog_layout out;
    memset(&out, 0, sizeof(out));
    int margin = dp(20);
    int w = imax(dp(200), imin(dp(560), app.width - margin * 2));
    int available = imax(dp(160), app.content_height - content_top());
    int cover_w = dp(110);
    int cover_h = dp(156);
    int info_w = imax(dp(80), w - dp(48) - cover_w - dp(20));
    int text_h = dp(104);
    if (app.dialog_index >= 0 && app.dialog_index < (int)app.completed.count) {
        const bs_current_book *book = &app.completed.books[app.dialog_index];
        set_font(app.body, BLACK);
        int title_h = imax(dp(28),
            imin(dp(96), TextRectHeight(info_w, book->title,
                                        ALIGN_LEFT | VALIGN_TOP) + dp(4)));
        int author_h = 0;
        if (book->author[0]) {
            set_font(app.small, 0x888888);
            author_h = imax(dp(24),
                imin(dp(64), TextRectHeight(info_w, book->author,
                                            ALIGN_LEFT | VALIGN_TOP) + dp(4)));
        }
        text_h = title_h + dp(6) + (author_h ? author_h + dp(8) : 0) + dp(96);
    }
    int body_h = imax(cover_h, text_h);
    int wanted_h = dp(72) + body_h + dp(28);
    int max_h = imax(dp(220), available - dp(40));
    int h = imin(wanted_h, max_h);
    if (h < dp(240))
        h = imin(dp(240), max_h);
    out.w = w;
    out.h = h;
    out.x = (app.width - w) / 2;
    out.y = content_top() + imax(0, (available - h) / 2);
    out.close_w = dp(48);
    out.close_h = dp(48);
    out.close_x = out.x + w - dp(20) - out.close_w;
    out.close_y = out.y + dp(10);
    return out;
}

static void draw_completed_detail(void)
{
    if (app.dialog_index < 0
        || app.dialog_index >= (int)app.completed.count)
        return;
    bs_current_book *book = &app.completed.books[app.dialog_index];
    dialog_layout layout = completed_detail_layout();
    DimArea(0, content_top(), app.width,
            app.content_height - content_top(), 0x777777);
    FillArea(layout.x, layout.y, layout.w, layout.h, WHITE);
    draw_dialog_border(layout.x, layout.y, layout.w, layout.h);

    set_font(app.heading, BLACK);
    text(layout.x + dp(20), layout.y + dp(16),
         layout.w - dp(40) - layout.close_w, dp(40),
         "Book details",
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    text(layout.close_x, layout.close_y, layout.close_w, layout.close_h, "X",
         ALIGN_CENTER | VALIGN_MIDDLE);

    int cover_w = dp(110);
    int cover_h = dp(156);
    int left = layout.x + dp(24);
    int top = layout.y + dp(72);
    draw_cover(book->cover_path, book->title, left, top, cover_w, cover_h);
    int info_x = left + cover_w + dp(20);
    int info_w = layout.x + layout.w - dp(24) - info_x;
    char value[128];
    char duration[32];
    int line_y = top + dp(2);
    int max_info_y = layout.y + layout.h - dp(12);
    int stats_needed = dp(96);
    int avail_header = imax(dp(48), max_info_y - line_y - stats_needed);
    set_font(app.body, BLACK);
    int title_cap = imin(dp(96), imax(dp(28), avail_header * 6 / 10));
    int title_h = imax(dp(28),
        imin(title_cap, TextRectHeight(info_w, book->title,
                                       ALIGN_LEFT | VALIGN_TOP) + dp(4)));
    SetClip(info_x, line_y, info_w, imax(0, imin(title_h, max_info_y - line_y)));
    text(info_x, line_y, info_w, title_h, book->title,
         ALIGN_LEFT | VALIGN_TOP);
    SetClip(0, 0, app.width, app.height);
    line_y += title_h + dp(6);
    if (book->author[0]) {
        set_font(app.small, 0x888888);
        int author_cap = imin(dp(64), imax(dp(24), max_info_y - line_y - stats_needed - dp(8)));
        int author_h = imax(dp(24),
            imin(author_cap, TextRectHeight(info_w, book->author,
                                            ALIGN_LEFT | VALIGN_TOP) + dp(4)));
        SetClip(info_x, line_y, info_w, imax(0, imin(author_h, max_info_y - line_y)));
        text(info_x, line_y, info_w, author_h, book->author,
             ALIGN_LEFT | VALIGN_TOP);
        SetClip(0, 0, app.width, app.height);
        line_y += author_h + dp(8);
    }
    SetClip(info_x, line_y, info_w, imax(0, max_info_y - line_y));
    if (book->days_spent > 0)
        snprintf(value, sizeof(value), "Days spent: %d", book->days_spent);
    else
        snprintf(value, sizeof(value), "Days spent: —");
    set_font(app.small, BLACK);
    text(info_x, line_y, info_w, dp(28), value, ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    line_y += dp(32);
    format_time(add_i64_sat(book->book_seconds, book->prior_seconds), duration);
    snprintf(value, sizeof(value), "Time spent reading: %s", duration);
    text(info_x, line_y, info_w, dp(28), value, ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    line_y += dp(32);
    snprintf(value, sizeof(value), "Sessions spent reading: %d",
             imax(0, book->session_count));
    text(info_x, line_y, info_w, dp(28), value, ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    SetClip(0, 0, app.width, app.height);
}

static bs_book *dialog_books(size_t *count)
{
    if (app.dialog == DIALOG_DAY && app.dialog_index >= 0
        && app.dialog_index < app.month.days) {
        *count = app.month.day[app.dialog_index].book_count;
        return app.month.day[app.dialog_index].books;
    }
    *count = 0;
    return NULL;
}

static dialog_layout detail_dialog_layout(size_t count)
{
    dialog_layout out;
    memset(&out, 0, sizeof(out));
    int margin = dp(20);
    int width = imax(dp(160), imin(dp(560), app.width - margin * 2));
    int inner_width = imax(dp(100), width - dp(40));
    int tile_w = imax(1, dp(100));
    int gap = dp(16);
    int columns = (inner_width + gap) / imax(1, tile_w + gap);
    if (columns < 1)
        columns = 1;
    int total_rows = (int)((count + (size_t)columns - 1) / (size_t)columns);
    if (total_rows < 1)
        total_rows = 1;
    int tile_h = imax(1, dp(150) + dp(30));
    int header = dp(16) + dp(40) + dp(16);
    int available = imax(dp(120), app.content_height - content_top());
    int max_height = imax(dp(100), available - dp(20));
    int footer_single = dp(20);
    int footer_paged = dp(36);
    int needed_single = header + total_rows * tile_h
                        + (total_rows - 1) * gap + footer_single;
    int footer = needed_single > max_height ? footer_paged : footer_single;
    int visible_rows = (max_height - header - footer + gap)
                       / imax(1, tile_h + gap);
    if (visible_rows < 1)
        visible_rows = 1;
    if (visible_rows >= total_rows) {
        visible_rows = total_rows;
        footer = footer_single;
    }
    int tiles_h = visible_rows * tile_h + (visible_rows - 1) * gap;
    int height = header + tiles_h + footer;
    out.w = width;
    out.h = imin(height, max_height);
    out.x = (app.width - out.w) / 2;
    out.y = content_top() + (available - out.h) / 2;
    out.close_w = dp(48);
    out.close_h = dp(48);
    out.close_x = out.x + out.w - dp(20) - out.close_w;
    out.close_y = out.y + dp(10);
    out.columns = columns;
    out.visible_rows = visible_rows;
    out.total_rows = total_rows;
    out.tiles_top = out.y + header;
    out.footer_h = footer;
    return out;
}

static void draw_detail_dialog(void)
{
    if (app.dialog == DIALOG_COMPLETED) {
        draw_completed_detail();
        return;
    }
    size_t count;
    bs_book *books = dialog_books(&count);
    if (!books || !count)
        return;
    dialog_layout layout = detail_dialog_layout(count);
    DimArea(0, content_top(), app.width,
            app.content_height - content_top(), 0x777777);
    FillArea(layout.x, layout.y, layout.w, layout.h, WHITE);
    draw_dialog_border(layout.x, layout.y, layout.w, layout.h);

    char title[128];
    char total[32];
    format_time(app.month.day[app.dialog_index].seconds, total);
    snprintf(title, sizeof(title), "%s %d  ·  %s",
             month_full_name(app.calendar_month), app.dialog_index + 1, total);
    set_font(app.heading, BLACK);
    text(layout.x + dp(20), layout.y + dp(16),
         layout.w - dp(40) - layout.close_w, dp(40), title,
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    text(layout.close_x, layout.close_y, layout.close_w, layout.close_h, "X",
         ALIGN_CENTER | VALIGN_MIDDLE);

    int tile_w = dp(100);
    int cover_h = dp(150);
    int gap = dp(16);
    int tile_h = cover_h + dp(30);
    int visible_rows = imax(1, layout.visible_rows);
    int total_rows = imax(1, layout.total_rows);
    int pages = (total_rows + visible_rows - 1) / visible_rows;
    int max_scroll = pages > 1 ? (pages - 1) * visible_rows : 0;
    if (app.dialog_scroll < 0)
        app.dialog_scroll = 0;
    if (app.dialog_scroll > max_scroll)
        app.dialog_scroll = max_scroll;
    app.dialog_scroll = (app.dialog_scroll / visible_rows) * visible_rows;

    int tiles_bottom = layout.y + layout.h - layout.footer_h;
    size_t i;
    for (i = 0; i < count; ++i) {
        int row = (int)i / layout.columns - app.dialog_scroll;
        if (row < 0)
            continue;
        if (row >= visible_rows)
            break;
        int column = (int)i % layout.columns;
        int x = layout.x + dp(20) + column * (tile_w + gap);
        int y = layout.tiles_top + row * (tile_h + gap);
        if (row > 0 && y + tile_h > tiles_bottom)
            break;
        draw_cover(books[i].cover_path, books[i].title,
                   x, y, tile_w, cover_h);
        char caption[32];
        format_time(books[i].seconds, caption);
        set_font(app.small, BLACK);
        text(x, y + cover_h + dp(5), tile_w, dp(25), caption,
             ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
    }
    if (pages > 1) {
        int page = app.dialog_scroll / visible_rows + 1;
        char indicator[32];
        snprintf(indicator, sizeof(indicator), "%d/%d", page, pages);
        set_font(app.small, DGRAY);
        text(layout.x, tiles_bottom + dp(4),
             layout.w, imax(dp(20), layout.footer_h - dp(8)), indicator,
             ALIGN_CENTER | VALIGN_MIDDLE);
    }
}

static const char *update_error_text(void)
{
    switch (app.update.error) {
    case BS_UPDATE_ERR_NETWORK:
        return "No Wi-Fi connection.";
    case BS_UPDATE_ERR_DOWNLOAD:
        return "Update check failed.";
    case BS_UPDATE_ERR_RESPONSE:
        return "Invalid release response.";
    case BS_UPDATE_ERR_UNSUPPORTED:
        return "This firmware does not support Wi-Fi update checks.";
    default:
        return "Update check failed.";
    }
}

static const char *settings_autostart_desc(void)
{
    if (!app.autostart.available && !app.autostart.enabled
        && app.autostart.message[0])
        return app.autostart.message;
    int mixed_reader = app.autostart.third_party_reader != BS_READER_NONE;
    if (mixed_reader) {
        return app.autostart.enabled
            ? "The other reader remains the default. The BeyondStats handler is also installed before the stock reader."
            : "The other reader remains the default. Enabling leaves its association unchanged.";
    }
    return app.autostart.enabled
        ? "Tracking starts automatically for EPUB, FB2, and CBZ. On some devices this can disable G-sensor rotation."
        : "Open BeyondStats once after each restart to start tracking. Books open directly in the stock reader and the G-sensor remains available.";
}

static const char *settings_lockscreen_desc(void)
{
    return "Shows your current book, reading time, and time left on the lock screen. Turning off restores the default lock screen.";
}

static const char *settings_update_hint(void)
{
    return "Checks on launch over known Wi-Fi whether a new version is available on GitHub.";
}

static void settings_update_status(char *out, size_t size)
{
    if (app.update_state == UPDATE_AVAILABLE && *app.update.latest_version) {
        snprintf(out, size, "New version on GitHub: %s",
                 app.update.latest_version);
    } else if (app.update_state == UPDATE_CURRENT) {
        snprintf(out, size, "BeyondStats is up to date.");
    } else if (app.update_state == UPDATE_ERROR) {
        snprintf(out, size, "%s", update_error_text());
    } else {
        snprintf(out, size, "Not checked yet.");
    }
}

static settings_dialog_layout settings_layout(void)
{
    settings_dialog_layout out;
    memset(&out, 0, sizeof(out));
    int margin = dp(20);
    int available = imax(dp(120), app.content_height - content_top());
    int max_h = imax(dp(100), available - dp(20));
    out.w = imax(dp(200), imin(dp(560), app.width - margin * 2));
    int inner_w = imax(dp(100), out.w - dp(40));

    int header_h = dp(64);
    int sec_h = dp(26);
    int row_h = dp(52);
    int check_h = dp(46);
    int sep_gap = dp(10);
    int ver_h = dp(24);
    int bottom_pad = dp(18);

    char status_buf[160];
    settings_update_status(status_buf, sizeof(status_buf));

    set_font(app.small, DGRAY);
    int auto_desc_h = TextRectHeight(inner_w, settings_autostart_desc(),
                                     ALIGN_LEFT | VALIGN_TOP);
    auto_desc_h = imax(dp(24), imin(dp(96), auto_desc_h + dp(4)));

    int lock_desc_h = TextRectHeight(inner_w, settings_lockscreen_desc(),
                                     ALIGN_LEFT | VALIGN_TOP);
    lock_desc_h = imax(dp(22), imin(dp(64), lock_desc_h + dp(4)));

    int upd_hint_h = TextRectHeight(inner_w, settings_update_hint(),
                                    ALIGN_LEFT | VALIGN_TOP);
    upd_hint_h = imax(dp(22), imin(dp(54), upd_hint_h + dp(4)));

    int status_h = TextRectHeight(inner_w, status_buf,
                                  ALIGN_LEFT | VALIGN_TOP);
    status_h = imax(dp(22), imin(dp(44), status_h + dp(2)));

    int gap_after_desc = dp(10);
    int gap_after_lock = dp(10);
    int gap_after_hint = dp(6);
    int gap_after_ver = dp(2);
    int gap_after_status = dp(10);

    int total_h = header_h + sec_h + row_h + auto_desc_h + gap_after_desc
        + sep_gap + sec_h + row_h + lock_desc_h + gap_after_lock
        + sep_gap + sec_h + row_h + upd_hint_h + gap_after_hint
        + ver_h + gap_after_ver + status_h + gap_after_status
        + check_h + bottom_pad;

    if (total_h > max_h) {
        int overflow = total_h - max_h;
        int trim;

        trim = imin(overflow, imax(0, auto_desc_h - dp(22)));
        auto_desc_h -= trim;
        overflow -= trim;

        trim = imin(overflow, imax(0, lock_desc_h - dp(20)));
        lock_desc_h -= trim;
        overflow -= trim;

        trim = imin(overflow, imax(0, upd_hint_h - dp(18)));
        upd_hint_h -= trim;
        overflow -= trim;

        trim = imin(overflow, imax(0, (row_h - dp(36)) * 3));
        row_h -= trim / 3;
        overflow -= (trim / 3) * 3;

        trim = imin(overflow, imax(0, check_h - dp(34)));
        check_h -= trim;
        overflow -= trim;

        if (overflow > 0) {
            int save = imin(overflow, imax(0, gap_after_desc - dp(4)));
            gap_after_desc -= save;
            overflow -= save;
            save = imin(overflow, imax(0, gap_after_lock - dp(4)));
            gap_after_lock -= save;
            overflow -= save;
            save = imin(overflow, imax(0, (sep_gap - dp(4)) * 2));
            sep_gap -= save / 2;
            overflow -= (save / 2) * 2;
            save = imin(overflow, imax(0, gap_after_hint - dp(2)));
            gap_after_hint -= save;
            overflow -= save;
            save = imin(overflow, imax(0, gap_after_status - dp(4)));
            gap_after_status -= save;
            overflow -= save;
            save = imin(overflow, imax(0, bottom_pad - dp(8)));
            bottom_pad -= save;
            overflow -= save;
            save = imin(overflow, imax(0, header_h - dp(60)));
            header_h -= save;
            overflow -= save;
            save = imin(overflow, imax(0, status_h - dp(18)));
            status_h -= save;
            overflow -= save;
        }

        total_h = header_h + sec_h + row_h + auto_desc_h + gap_after_desc
            + sep_gap + sec_h + row_h + lock_desc_h + gap_after_lock
            + sep_gap + sec_h + row_h + upd_hint_h + gap_after_hint
            + ver_h + gap_after_ver + status_h + gap_after_status
            + check_h + bottom_pad;
    }

    out.h = imin(total_h, max_h);
    out.x = (app.width - out.w) / 2;
    out.y = content_top() + (available - out.h) / 2;
    out.close_w = dp(48);
    out.close_h = dp(48);
    out.close_x = out.x + out.w - dp(20) - out.close_w;
    out.close_y = out.y + dp(10);
    out.row_h = imax(1, row_h);
    out.check_h = imax(1, check_h);

    int cur = out.y + header_h;
    out.tracking_y = cur;
    cur += sec_h;
    out.autostart_y = cur;
    cur += out.row_h;
    out.autostart_desc_y = cur;
    out.autostart_desc_h = auto_desc_h;
    cur += auto_desc_h + gap_after_desc;
    out.sep_lock_y = cur;
    cur += sep_gap;
    out.lockscreen_sec_y = cur;
    cur += sec_h;
    out.lockscreen_y = cur;
    cur += out.row_h;
    out.lockscreen_desc_y = cur;
    out.lockscreen_desc_h = lock_desc_h;
    cur += lock_desc_h + gap_after_lock;
    out.sep_y = cur;
    cur += sep_gap;
    out.updates_y = cur;
    cur += sec_h;
    out.update_y = cur;
    cur += out.row_h;
    out.update_hint_y = cur;
    out.update_hint_h = upd_hint_h;
    cur += upd_hint_h + gap_after_hint;
    out.version_y = cur;
    cur += ver_h + gap_after_ver;
    out.status_y = cur;
    out.status_h = status_h;
    cur += status_h + gap_after_status;
    out.check_y = cur;
    return out;
}

static void draw_toggle(int x, int y, int enabled, int value)
{
    int width = dp(52);
    int height = dp(28);
    int radius = height / 2;
    int track = enabled ? (value ? BLACK : LGRAY) : 0xdddddd;
    fill_round_rect(x, y, width, height, radius, track);
    fill_circle(value ? x + width - radius : x + radius,
                y + radius, radius - dp(3), WHITE);
}

static void draw_settings_dialog_ex(int draw_backdrop)
{
    settings_dialog_layout layout = settings_layout();
    int inner_x = layout.x + dp(20);
    int inner_w = layout.w - dp(40);
    int toggle_w = dp(52);
    int enabled = app.autostart.available || app.autostart.enabled;
    char version[160];
    char status[160];

    if (draw_backdrop)
        DimArea(0, content_top(), app.width,
                app.content_height - content_top(), 0x777777);
    FillArea(layout.x, layout.y, layout.w, layout.h, WHITE);
    draw_dialog_border(layout.x, layout.y, layout.w, layout.h);

    set_font(app.heading, BLACK);
    text(inner_x, layout.y + dp(16),
         inner_w - layout.close_w, dp(40),
         "Settings",
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    text(layout.close_x, layout.close_y,
         layout.close_w, layout.close_h, "X",
         ALIGN_CENTER | VALIGN_MIDDLE);

    set_font(app.heading, BLACK);
    text(inner_x, layout.tracking_y, inner_w, dp(26),
         "Tracking", ALIGN_LEFT | VALIGN_MIDDLE);
    set_font(app.body, enabled ? BLACK : DGRAY);
    text(inner_x, layout.autostart_y,
         inner_w - toggle_w - dp(20), layout.row_h,
         "Autostart",
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    draw_toggle(layout.x + layout.w - dp(20) - toggle_w,
                layout.autostart_y + (layout.row_h - dp(28)) / 2,
                enabled, app.autostart.enabled);
    set_font(app.small, DGRAY);
    SetClip(inner_x, layout.autostart_desc_y, inner_w,
            imax(0, layout.autostart_desc_h));
    text(inner_x, layout.autostart_desc_y,
         inner_w, layout.autostart_desc_h,
         settings_autostart_desc(),
         ALIGN_LEFT | VALIGN_TOP | DOTS);
    SetClip(0, 0, app.width, app.height);

    DrawLine(inner_x, layout.sep_lock_y,
             layout.x + layout.w - dp(20), layout.sep_lock_y, LGRAY);
    set_font(app.heading, BLACK);
    text(inner_x, layout.lockscreen_sec_y, inner_w, dp(26),
         "Lock screen", ALIGN_LEFT | VALIGN_MIDDLE);
    set_font(app.body, BLACK);
    text(inner_x, layout.lockscreen_y,
         inner_w - toggle_w - dp(20), layout.row_h,
         "Reading card on lock screen",
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    draw_toggle(layout.x + layout.w - dp(20) - toggle_w,
                layout.lockscreen_y + (layout.row_h - dp(28)) / 2,
                1, bs_lockscreen_is_enabled());
    set_font(app.small, DGRAY);
    SetClip(inner_x, layout.lockscreen_desc_y, inner_w,
            imax(0, layout.lockscreen_desc_h));
    text(inner_x, layout.lockscreen_desc_y,
         inner_w, layout.lockscreen_desc_h,
         settings_lockscreen_desc(),
         ALIGN_LEFT | VALIGN_TOP | DOTS);
    SetClip(0, 0, app.width, app.height);

    DrawLine(inner_x, layout.sep_y,
             layout.x + layout.w - dp(20), layout.sep_y, LGRAY);
    set_font(app.heading, BLACK);
    text(inner_x, layout.updates_y, inner_w, dp(26),
         "Updates", ALIGN_LEFT | VALIGN_MIDDLE);
    set_font(app.body, BLACK);
    text(inner_x, layout.update_y,
         inner_w - toggle_w - dp(20), layout.row_h,
         "Check for updates automatically",
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    draw_toggle(layout.x + layout.w - dp(20) - toggle_w,
                layout.update_y + (layout.row_h - dp(28)) / 2,
                1, bs_update_auto_enabled());
    set_font(app.small, DGRAY);
    SetClip(inner_x, layout.update_hint_y, inner_w,
            imax(0, layout.update_hint_h));
    text(inner_x, layout.update_hint_y,
         inner_w, layout.update_hint_h,
         settings_update_hint(),
         ALIGN_LEFT | VALIGN_TOP | DOTS);
    SetClip(0, 0, app.width, app.height);

    snprintf(version, sizeof(version), "Installed: %s",
             *app.update.current_version ? app.update.current_version : "–");
    text(inner_x, layout.version_y, inner_w, dp(24), version,
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);

    settings_update_status(status, sizeof(status));
    set_font(app.small, app.update_state == UPDATE_ERROR ? BLACK : DGRAY);
    text(inner_x, layout.status_y, inner_w, layout.status_h, status,
         ALIGN_LEFT | VALIGN_TOP | DOTS);

    DrawRect(inner_x, layout.check_y, inner_w, layout.check_h, BLACK);
    set_font(app.heading, BLACK);
    text(inner_x, layout.check_y, inner_w, layout.check_h,
         "Check now",
         ALIGN_CENTER | VALIGN_MIDDLE);
}

static void draw_error(void)
{
    set_font(app.heading, BLACK);
    text(dp(32), content_top() + dp(60), app.width - dp(64), dp(60),
         "Statistics could not be loaded",
         ALIGN_CENTER | VALIGN_MIDDLE);
    set_font(app.body, DGRAY);
    text(dp(48), content_top() + dp(140), app.width - dp(96), dp(180),
         app.error.message, ALIGN_CENTER | VALIGN_TOP);
}

static void free_loaded_tab(void)
{
    bs_reading_list_free(&app.reading);
    bs_month_free(&app.month);
    bs_reading_list_free(&app.completed);
    app.heatmap_loaded_year = 0;
    app.loaded_tab = -1;
}

static int load_tab(void)
{
    if (!app.context) {
        if (app.error.code == 0) {
            app.error.code = 1;
            snprintf(app.error.message, sizeof(app.error.message),
                     "%s", "Statistics database is not open");
        }
        return 0;
    }
    if (app.loaded_tab == app.tab)
        return app.error.code == 0;
    memset(&app.error, 0, sizeof(app.error));
    free_loaded_tab();
    app.loaded_tab = app.tab;
    int ok;
    if (app.tab == TAB_OVERVIEW) {
        ok = bs_load_overall(app.context, &app.overall, &app.error) == 0
            && bs_load_reading_books(app.context, &app.reading, &app.error) == 0;
        if (app.book_idx >= (int)app.reading.count)
            app.book_idx = imax(0, (int)app.reading.count - 1);
    }
    else if (app.tab == TAB_STREAK)
        ok = bs_load_year(app.context, app.real_year, &app.year, &app.error) == 0
            && bs_load_daily_series(app.context, app.graph_end_date, 7,
                                    &app.daily_series, &app.error) == 0;
    else if (app.tab == TAB_CALENDAR) {
        ok = bs_load_month(app.context, app.calendar_year, app.calendar_month,
                           &app.month, &app.error) == 0;
        if (ok && app.dialog == DIALOG_DAY
            && (app.dialog_index < 0 || app.dialog_index >= app.month.days
                || !app.month.day[app.dialog_index].book_count)) {
            app.dialog = DIALOG_NONE;
            app.dialog_index = -1;
        }
    } else {
        ok = bs_load_completed_books(app.context, &app.completed,
                                     &app.error) == 0;
        if (ok && app.dialog == DIALOG_COMPLETED) {
            int found = -1;
            for (size_t i = 0; i < app.completed.count; ++i) {
                if (app.completed.books[i].book_id == app.dialog_book_id) {
                    found = (int)i;
                    break;
                }
            }
            if (found >= 0) {
                app.dialog_index = found;
            } else {
                app.dialog_index = -1;
                app.dialog = DIALOG_NONE;
            }
        }
    }
    if (!ok)
        fprintf(stderr, "BeyondStats: %s\n", app.error.message);
    return ok;
}

static void draw(void)
{
    ClearScreen();
    draw_header();
    if (!load_tab())
        draw_error();
    else if (app.tab == TAB_OVERVIEW)
        draw_overview();
    else if (app.tab == TAB_STREAK)
        draw_streak();
    else if (app.tab == TAB_CALENDAR)
        draw_calendar();
    else
        draw_completed();
    if (app.dialog == DIALOG_COMPLETED
        && (app.dialog_index < 0
            || app.dialog_index >= (int)app.completed.count))
        app.dialog = DIALOG_NONE;
    if (app.dialog == DIALOG_SETTINGS)
        draw_settings_dialog_ex(1);
    else if (app.dialog != DIALOG_NONE)
        draw_detail_dialog();
    if (DrawPanel)
        DrawPanel(NULL, "", "", -1);
    FullUpdate();
}

static void redraw_settings_partial(void)
{
    if (!PartialUpdate || app.dialog != DIALOG_SETTINGS) {
        draw();
        return;
    }
    settings_dialog_layout layout = settings_layout();
    draw_settings_dialog_ex(0);
    PartialUpdate(layout.x, layout.y, layout.w, layout.h);
}

static void redraw_streak_rect(int x, int y, int w, int h)
{
    if (!PartialUpdate || w <= 0 || h <= 0) {
        draw();
        return;
    }
    SetClip(x, y, w, h);
    FillArea(x, y, w, h, WHITE);
    draw_streak();
    SetClip(0, 0, app.width, app.height);
    PartialUpdate(x, y, w, h);
}

static void shift_month(int delta)
{
    if (delta > 0 && !calendar_can_advance())
        return;
    if (delta < 0 && !calendar_can_retreat())
        return;
    free_loaded_tab();
    app.calendar_month += delta;
    if (app.calendar_month < 1) {
        app.calendar_month = 12;
        --app.calendar_year;
    } else if (app.calendar_month > 12) {
        app.calendar_month = 1;
        ++app.calendar_year;
    }
    app.dialog = DIALOG_NONE;
    draw();
}

static void show_day(int day)
{
    if (day < 1 || day > app.month.days
        || !app.month.day[day - 1].book_count)
        return;
    app.dialog = DIALOG_DAY;
    app.dialog_index = day - 1;
    app.dialog_scroll = 0;
    draw();
}

static void shift_completed_page(int delta)
{
    completed_layout layout = completed_grid_layout();
    int per_page = imax(1, layout.columns * layout.visible_rows);
    int pages = imax(1, ((int)app.completed.count + per_page - 1) / per_page);
    int page = imax(0, imin(pages - 1, app.completed_page + delta));
    if (page == app.completed_page)
        return;
    app.completed_page = page;
    draw();
}

static void show_completed_book(int index)
{
    if (index < 0 || index >= (int)app.completed.count)
        return;
    app.dialog = DIALOG_COMPLETED;
    app.dialog_index = index;
    app.dialog_book_id = app.completed.books[index].book_id;
    app.dialog_scroll = 0;
    draw();
}

static void check_for_updates(int automatic)
{
    if (app.exiting || !app.ui_visible)
        return;
    if (automatic && (!bs_update_auto_enabled() || !bs_update_network_connected()))
        return;
    bs_update_info checked;
    memset(&checked, 0, sizeof(checked));
    ShowHourglass();
    int result = bs_update_check(
        &checked, automatic ? BS_UPDATE_CONNECT_NONE
                            : BS_UPDATE_CONNECT_PROMPT);
    HideHourglass();
    if (app.exiting)
        return;
    if (result == BS_UPDATE_AVAILABLE) {
        app.update = checked;
        app.update_state = UPDATE_AVAILABLE;
        if (app.dialog == DIALOG_SETTINGS)
            draw();
        char message[320];
        snprintf(message, sizeof(message),
                 "New version (%s) is available.\n\nCheck the following link:\ngithub.com/Lithexf/BeyondStats",
                 app.update.latest_version);
        Dialog(ICON_INFORMATION,
               "New version available",
               message, "Close", NULL, NULL);
    } else if (result == BS_UPDATE_CURRENT) {
        app.update = checked;
        app.update_state = UPDATE_CURRENT;
        if (app.dialog == DIALOG_SETTINGS)
            draw();
        if (!automatic) {
            Message(ICON_INFORMATION, "Update",
                    "BeyondStats is up to date.",
                    5000);
        }
    } else if (!automatic) {
        app.update = checked;
        app.update_state = UPDATE_ERROR;
        if (app.dialog == DIALOG_SETTINGS)
            draw();
        Message(ICON_WARNING, "Update",
                update_error_text(), 5000);
    }
}

static void restart_dialog_handler(int button)
{
    if (app.exiting)
        return;
    if (button == 1)
        iv_ipc_request(MSG_REBOOT, 1, NULL, 0, 0);
}

static void show_settings(void)
{
    bs_autostart_get(&app.autostart);
    bs_update_info current;
    memset(&current, 0, sizeof(current));
    if (bs_update_read_current(&current) == 0 && *current.current_version)
        snprintf(app.update.current_version,
                 sizeof(app.update.current_version),
                 "%s", current.current_version);
    app.dialog = DIALOG_SETTINGS;
    draw();
}

static unsigned long long file_sig(const char *path)
{
    struct stat st;
    if (!path || stat(path, &st) != 0)
        return 0;
    return ((unsigned long long)st.st_mtime * 1099511628211ULL)
        ^ ((unsigned long long)st.st_size * 14695981039346656037ULL);
}

static unsigned long long compute_data_sig(void)
{
    char wal[BS_PATH_MAX + 8];
    unsigned long long sig = 14695981039346656037ULL;
    const char *stats = stats_db_path();
    const char *explorer = explorer_db_path();
    sig ^= file_sig(stats);
    sig *= 1099511628211ULL;
    snprintf(wal, sizeof(wal), "%s-wal", stats);
    sig ^= file_sig(wal);
    sig *= 1099511628211ULL;
    sig ^= file_sig(explorer);
    sig *= 1099511628211ULL;
    snprintf(wal, sizeof(wal), "%s-wal", explorer);
    sig ^= file_sig(wal);
    return sig;
}

static void poll_data_changes(void)
{
    if (app.exiting || !app.ui_visible) {
        app.data_watch_scheduled = 0;
        return;
    }
    time_t now = time(NULL);
    struct tm local;
    localtime_r(&now, &local);
    int y = local.tm_year + 1900;
    int m = local.tm_mon + 1;
    int d = local.tm_mday;
    int date_changed = (y != app.real_year || m != app.real_month || d != app.real_day);
    if (date_changed) {
        if (app.heatmap_year == app.real_year
            && app.heatmap_month == app.real_month) {
            app.heatmap_year = y;
            app.heatmap_month = m;
            app.heatmap_active_day = -1;
        }
        app.graph_active_bar = -1;
        if (app.calendar_year == app.real_year
            && app.calendar_month == app.real_month) {
            app.calendar_year = y;
            app.calendar_month = m;
        }
        app.real_year = y;
        app.real_month = m;
        app.real_day = d;
    }
    unsigned long long sig = compute_data_sig();
    if (date_changed || sig != app.data_sig) {
        app.data_sig = sig;
        if (app.dialog == DIALOG_NONE || app.dialog == DIALOG_DAY
            || app.dialog == DIALOG_COMPLETED) {
            free_loaded_tab();
            draw();
        } else {
            app.loaded_tab = -1;
        }
    }
    if (!app.exiting && app.ui_visible)
        SetWeakTimer("beyondstats-data-watch", poll_data_changes, 2000);
    else
        app.data_watch_scheduled = 0;
}

static void automatic_update(void)
{
    if (app.exiting)
        return;
    check_for_updates(1);
}

static int point_in(int x, int y, int left, int top, int width, int height)
{
    return x >= left && x < left + width && y >= top && y < top + height;
}

static void settings_pointer_up(int x, int y)
{
    settings_dialog_layout layout = settings_layout();
    int inner_x = layout.x + dp(20);
    int inner_w = layout.w - dp(40);

    if (!point_in(x, y, layout.x, layout.y, layout.w, layout.h)
        || point_in(x, y, layout.close_x, layout.close_y,
                    layout.close_w, layout.close_h)) {
        app.dialog = DIALOG_NONE;
        draw();
        return;
    }
    if (point_in(x, y, inner_x, layout.autostart_y,
                 inner_w, layout.row_h)) {
        int wanted;
        if (!app.autostart.available && !app.autostart.enabled)
            return;
        wanted = !app.autostart.enabled;
        bs_autostart_set(wanted, &app.autostart);
        redraw_settings_partial();
        if (app.autostart.enabled == wanted && !wanted)
            Dialog(ICON_QUESTION,
                   "Restart required",
                   "Autostart is off. Restart the reader so books open directly in the stock reader and G-sensor rotation works again.",
                   "Restart now",
                   "Later", restart_dialog_handler);
        else if (app.autostart.enabled != wanted)
            Message(ICON_WARNING, "Autostart",
                    app.autostart.message, 5000);
        return;
    }
    if (point_in(x, y, inner_x, layout.lockscreen_y,
                 inner_w, layout.row_h)) {
        int wanted = !bs_lockscreen_is_enabled();
        if (wanted) {
            if (bs_lockscreen_set_enabled(1) != 0)
                Message(ICON_WARNING, "Lock screen",
                        "The setting could not be saved.", 5000);
            else {
                bs_lockscreen_result lres;
                ShowHourglass();
                int sync_rc = bs_lockscreen_sync(
                    stats_db_path(), explorer_db_path(),
                    BS_LOCKSCREEN_SYNC_FORCE_REDRAW, 1, &lres);
                HideHourglass();
                if (sync_rc == 0 && lres.updated) {
                    char data[256];
                    snprintf(data, sizeof(data),
                             "{\"trigger\":\"settings_enable\",\"width\":%d,"
                             "\"height\":%d,\"render_ms\":%d,"
                             "\"notified_taskmgr\":%s}",
                             lres.width, lres.height, lres.render_ms,
                             lres.notified_taskmgr ? "true" : "false");
                    bs_telemetry_log("inkview", "lockscreen_updated", NULL, data);
                }
                redraw_settings_partial();
                if (sync_rc != 0)
                    Message(ICON_WARNING, "Lock screen",
                            "The lock screen card could not be updated.", 5000);
            }
        } else {
            ShowHourglass();
            int unload_rc = bs_lockscreen_unload(1);
            HideHourglass();
            if (unload_rc == 0)
                bs_telemetry_log("inkview", "lockscreen_unloaded", NULL, "{}");
            redraw_settings_partial();
            if (unload_rc != 0)
                Message(ICON_WARNING, "Lock screen",
                        "The default lock screen could not be restored.", 5000);
        }
        return;
    }
    if (point_in(x, y, inner_x, layout.update_y,
                 inner_w, layout.row_h)) {
        if (bs_update_set_auto_enabled(!bs_update_auto_enabled()) != 0)
            Message(ICON_WARNING, "Update",
                    "The setting could not be saved.", 5000);
        else
            redraw_settings_partial();
        return;
    }
    if (point_in(x, y, inner_x, layout.check_y,
                 inner_w, layout.check_h)) {
        check_for_updates(0);
        return;
    }
}

static void detail_scroll_pages(int delta_pages)
{
    size_t count;
    if (!dialog_books(&count) || !count)
        return;
    dialog_layout layout = detail_dialog_layout(count);
    int visible_rows = imax(1, layout.visible_rows);
    int total_rows = imax(1, layout.total_rows);
    int pages = (total_rows + visible_rows - 1) / visible_rows;
    if (pages <= 1)
        return;
    int max_scroll = (pages - 1) * visible_rows;
    int next = app.dialog_scroll + delta_pages * visible_rows;
    if (next < 0)
        next = 0;
    if (next > max_scroll)
        next = max_scroll;
    if (next != app.dialog_scroll) {
        app.dialog_scroll = next;
        draw();
    }
}

static void pointer_up(int x, int y)
{
    if (app.dialog == DIALOG_SETTINGS) {
        settings_pointer_up(x, y);
        return;
    }
    if (app.dialog == DIALOG_COMPLETED) {
        dialog_layout layout = completed_detail_layout();
        if (!point_in(x, y, layout.x, layout.y, layout.w, layout.h)
            || point_in(x, y, layout.close_x, layout.close_y,
                        layout.close_w, layout.close_h)) {
            app.dialog = DIALOG_NONE;
            draw();
        }
        return;
    }
    if (app.dialog != DIALOG_NONE) {
        size_t count;
        dialog_books(&count);
        dialog_layout layout = detail_dialog_layout(count);
        if (!point_in(x, y, layout.x, layout.y, layout.w, layout.h)
            || point_in(x, y, layout.close_x, layout.close_y,
                        layout.close_w, layout.close_h)) {
            app.dialog = DIALOG_NONE;
            draw();
            return;
        }
        if (y >= layout.tiles_top) {
            int mid = (layout.tiles_top + layout.y + layout.h) / 2;
            detail_scroll_pages(y >= mid ? 1 : -1);
        }
        return;
    }
    if (y < app.caption_height) {
        if (x < dp(70))
            CloseApp();
        else if (x > app.width - dp(70))
            show_settings();
        return;
    }
    if (y >= app.caption_height && y < content_top()) {
        if (app.width > 0) {
            int next_tab = imax(0, imin(TAB_COUNT - 1, x * TAB_COUNT / app.width));
            if (next_tab != app.tab) {
                app.tab = next_tab;
                app.completed_page = 0;
            }
        }
        app.dialog = DIALOG_NONE;
        draw();
        return;
    }
    if (app.tab == TAB_CALENDAR && app.error.code == 0) {
        if (y >= content_top() && y < content_top() + dp(58)) {
            if (x < app.width / 3)
                shift_month(-1);
            else if (x >= app.width * 2 / 3)
                shift_month(1);
            return;
        }
        int margin = dp(28);
        int grid_top = calendar_grid_top();
        int rows = calendar_rows();
        int cell_w = imax(1, (app.width - margin * 2) / 7);
        int cell_h = imax(1, (app.content_height - grid_top - dp(16)) / rows);
        if (x >= margin && x < margin + 7 * cell_w
            && y >= grid_top && y < grid_top + rows * cell_h) {
            int cell = (y - grid_top) / cell_h * 7 + (x - margin) / cell_w;
            show_day(cell - app.month.first_weekday + 1);
        }
    } else if (app.tab == TAB_COMPLETED && app.error.code == 0) {
        completed_layout layout = completed_grid_layout();
        int per_page = imax(1, layout.columns * layout.visible_rows);
        int pages = imax(1, ((int)app.completed.count + per_page - 1) / per_page);
        if (pages > 1 && y >= app.content_height - dp(46)) {
            if (x < app.width / 3)
                shift_completed_page(-1);
            else if (x >= app.width * 2 / 3)
                shift_completed_page(1);
            return;
        }
        int col_step = layout.cell_w + layout.gap;
        int row_step = layout.tile_h + layout.gap;
        int rel_x = x - layout.margin;
        int rel_y = y - layout.grid_top;
        if (rel_x >= 0 && rel_y >= 0) {
            int col = rel_x / col_step;
            int row = rel_y / row_step;
            if (col < layout.columns && row < layout.visible_rows
                && rel_x % col_step < layout.cell_w
                && rel_y % row_step < layout.tile_h) {
                int index = app.completed_page * per_page
                    + row * layout.columns + col;
                show_completed_book(index);
            }
        }
    } else if (app.tab == TAB_STREAK && app.error.code == 0) {
        streak_cards_layout l = streak_layout(streak_top_bottom());
        /* Left card: prev/next month header corner arrows */
        if (heatmap_can_retreat()
            && point_in(x, y, l.l_card_x, l.card_y, l.arrow_hit, l.arrow_hit)) {
            app.heatmap_month -= 1;
            if (app.heatmap_month < 1) {
                app.heatmap_month = 12;
                --app.heatmap_year;
            }
            app.heatmap_active_day = -1;
            draw();
            return;
        }
        if (heatmap_can_advance()
            && point_in(x, y, l.l_card_x + l.card_w - l.arrow_hit, l.card_y,
                        l.arrow_hit, l.arrow_hit)) {
            app.heatmap_month += 1;
            if (app.heatmap_month > 12) {
                app.heatmap_month = 1;
                ++app.heatmap_year;
            }
            app.heatmap_active_day = -1;
            draw();
            return;
        }
        /* Left card: heatmap day cells */
        if (point_in(x, y, l.grid_x, l.grid_y, l.grid_w, l.grid_h)) {
            const bs_year *cyr = streak_card_year();
            if (cyr) {
                int leap = is_leap_year(app.heatmap_year);
                int ndays = days_in_month(app.heatmap_year, app.heatmap_month);
                int doy0 = month_first_day(app.heatmap_month, leap);
                int first_wd = (cyr->start_weekday + doy0) % 7;
                int step = imax(1, l.cell + l.gap);
                int col = (x - l.grid_x) / step;
                int row = (y - l.grid_y) / step;
                if (col >= 0 && col < 7 && row >= 0 && row < 6) {
                    int day = row * 7 + col - first_wd + 1;
                    if (day >= 1 && day <= ndays) {
                        app.heatmap_active_day =
                            app.heatmap_active_day == day ? -1 : day;
                        redraw_streak_rect(l.l_card_x, l.card_y,
                                           l.card_w, l.card_h);
                        return;
                    }
                }
            }
        }
        /* Right card: prev/next 7-day window header corner arrows */
        if (app.daily_series.can_retreat && app.daily_series.prev_end_date[0]
            && point_in(x, y, l.r_card_x, l.card_y, l.arrow_hit, l.arrow_hit)) {
            if (app.context) {
                bs_daily_series next;
                bs_error ignored;
                memset(&next, 0, sizeof(next));
                memset(&ignored, 0, sizeof(ignored));
                if (bs_load_daily_series(app.context,
                                         app.daily_series.prev_end_date, 7,
                                         &next, &ignored) == 0) {
                    snprintf(app.graph_end_date, sizeof(app.graph_end_date),
                             "%s", app.daily_series.prev_end_date);
                    app.daily_series = next;
                    app.graph_active_bar = -1;
                }
            }
            draw();
            return;
        }
        if (app.daily_series.can_advance
            && point_in(x, y, l.r_card_x + l.card_w - l.arrow_hit, l.card_y,
                        l.arrow_hit, l.arrow_hit)) {
            if (app.context) {
                bs_daily_series next;
                bs_error ignored;
                memset(&next, 0, sizeof(next));
                memset(&ignored, 0, sizeof(ignored));
                if (bs_load_daily_series(app.context,
                                         app.daily_series.next_end_date, 7,
                                         &next, &ignored) == 0) {
                    snprintf(app.graph_end_date, sizeof(app.graph_end_date),
                             "%s", app.daily_series.next_end_date);
                    app.daily_series = next;
                    app.graph_active_bar = -1;
                }
            }
            draw();
            return;
        }
        /* Right card: 7 bar column full-height tap zones */
        if (app.daily_series.count > 0
            && point_in(x, y, l.plot_x, l.plot_top - dp(4),
                        l.plot_w,
                        l.plot_h + dp(4) + l.x_label_gap + l.x_label_h)) {
            int idx = (x - l.plot_x) * app.daily_series.count
                      / imax(1, l.plot_w);
            if (idx >= 0 && idx < app.daily_series.count) {
                app.graph_active_bar =
                    app.graph_active_bar == idx ? -1 : idx;
                redraw_streak_rect(l.r_card_x, l.card_y,
                                   l.card_w, l.card_h);
                return;
            }
        }
        if (app.heatmap_active_day >= 0 || app.graph_active_bar >= 0) {
            app.heatmap_active_day = -1;
            app.graph_active_bar = -1;
            redraw_streak_rect(l.l_card_x, l.card_y,
                               l.r_card_x + l.card_w - l.l_card_x, l.card_h);
        }
    } else if (app.tab == TAB_OVERVIEW && app.error.code == 0
               && app.reading.count > 1) {
        int top = overview_book_top();
        int cover_h = overview_book_cover_h();
        if (y >= top && y < top + cover_h) {
            if (x < app.width / 3 && app.book_idx > 0) {
                --app.book_idx;
                draw();
            } else if (x >= app.width * 2 / 3
                       && app.book_idx < (int)app.reading.count - 1) {
                ++app.book_idx;
                draw();
            }
        } else if (y >= top + cover_h && y < top + cover_h + dp(34)) {
            int dot_r = dp(4);
            int dot_gap = dp(8);
            int step = dot_r * 2 + dot_gap;
            int dots_w = (int)app.reading.count * step - dot_gap;
            int dots_x = app.width / 2 - dots_w / 2;
            int pad = dp(10);
            if (x >= dots_x - pad && x <= dots_x + dots_w + pad) {
                int idx = (x - dots_x + dot_gap / 2) / imax(1, step);
                if (idx < 0)
                    idx = 0;
                if (idx >= (int)app.reading.count)
                    idx = (int)app.reading.count - 1;
                if (idx != app.book_idx) {
                    app.book_idx = idx;
                    draw();
                }
            }
        }
    }
}

static void reinit_screen_metrics(void)
{
    if (app.tiny) { CloseFont(app.tiny); app.tiny = NULL; }
    if (app.small) { CloseFont(app.small); app.small = NULL; }
    if (app.small_bold) { CloseFont(app.small_bold); app.small_bold = NULL; }
    if (app.body) { CloseFont(app.body); app.body = NULL; }
    if (app.heading) { CloseFont(app.heading); app.heading = NULL; }
    if (app.metric) { CloseFont(app.metric); app.metric = NULL; }
    if (app.large) { CloseFont(app.large); app.large = NULL; }
    free_cover_cache();

    app.width = ScreenWidth();
    app.height = ScreenHeight();
    app.content_height = app.height - PanelHeight();
    app.caption_height = dp(58);
    app.tab_height = dp(58);
    if (SetApplicationCaptionHeight)
        SetApplicationCaptionHeight(app.caption_height);
    if (GetCaptionHeight) {
        int native_height = GetCaptionHeight();
        if (native_height >= dp(40) && native_height <= dp(80))
            app.caption_height = native_height;
    }
    const char *family = iv_get_default_font(FONT_FAMILY);
    app.tiny = OpenFont(family, dp(14), 1);
    app.small = OpenFont(family, dp(16), 1);
    app.small_bold = OpenFont(iv_get_default_font(FONT_BOLD), dp(16), 1);
    app.body = OpenFont(family, dp(18), 1);
    app.heading = OpenFont(iv_get_default_font(FONT_BOLD), dp(20), 1);
    app.metric = OpenFont(iv_get_default_font(FONT_BOLD), dp(30), 1);
    app.large = OpenFont(iv_get_default_font(FONT_BOLD), dp(40), 1);
    bs_lockscreen_save_screen_size(app.width, app.height);
}

static int handler(int type, int par1, int par2)
{
    if (type == EVT_INIT) {
        if (IvSetAppCapability)
            IvSetAppCapability(1); /* APP_CAPABILITY_SUPPORT_SCREEN_INVERSION */
        if (SetPanelType)
            SetPanelType(PANEL_ENABLED);
        if (InitPanel)
            InitPanel();
        reinit_screen_metrics();
        time_t now = time(NULL);
        struct tm local;
        localtime_r(&now, &local);
        app.real_year = local.tm_year + 1900;
        app.real_month = local.tm_mon + 1;
        app.real_day = local.tm_mday;
        app.calendar_year = app.real_year;
        app.calendar_month = app.real_month;
        app.heatmap_year = app.real_year;
        app.heatmap_month = app.real_month;
        app.heatmap_loaded_year = 0;
        app.loaded_tab = -1;
        app.dialog = DIALOG_NONE;
        app.update_state = UPDATE_IDLE;
        app.heatmap_active_day = -1;
        app.graph_end_date[0] = '\0';
        app.graph_active_bar = -1;
        app.exiting = 0;
        bs_ui_set_active(1);
        bs_context_open(&app.context, stats_db_path(), explorer_db_path(), &app.error);
        bs_autostart_get(&app.autostart);
        bs_update_read_current(&app.update);
        bs_lockscreen_save_screen_size(app.width, app.height);
        if (bs_lockscreen_is_enabled()) {
            bs_lockscreen_result lres;
            if (bs_lockscreen_sync(stats_db_path(), explorer_db_path(),
                                   0, 1, &lres) == 0 && lres.updated) {
                char data[256];
                snprintf(data, sizeof(data),
                         "{\"trigger\":\"ui_launch\",\"width\":%d,"
                         "\"height\":%d,\"render_ms\":%d,"
                         "\"notified_taskmgr\":%s}",
                         lres.width, lres.height, lres.render_ms,
                         lres.notified_taskmgr ? "true" : "false");
                bs_telemetry_log("inkview", "lockscreen_updated", NULL, data);
            }
        }
        app.data_sig = compute_data_sig();
#ifdef BEYONDSTATS_SYSLOG
        {
            char ver_esc[96], data[256];
            bs_telemetry_escape(app.update.current_version, ver_esc, sizeof(ver_esc));
            snprintf(data, sizeof(data),
                     "{\"version\":\"%s\",\"autostart\":%s}",
                     ver_esc, app.autostart.enabled ? "true" : "false");
            bs_telemetry_log("inkview", "ui_launch", NULL, data);
        }
#endif
        return 1;
    }
    if (type == EVT_HIDE || type == EVT_BACKGROUND) {
        app.ui_visible = 0;
        app.data_watch_scheduled = 0;
        app.auto_update_scheduled = 0;
        if (ClearTimer) {
            ClearTimer(poll_data_changes);
            ClearTimer(automatic_update);
        }
        bs_ui_set_active(0);
        bs_telemetry_log("inkview", "ui_state", NULL,
                         "{\"state\":\"background\",\"timers\":\"paused\"}");
        return 1;
    }
    if (type == EVT_ORIENTATION) {
        reinit_screen_metrics();
        if (app.ui_visible)
            draw();
        return 1;
    }
    if (type == EVT_REPAINT) {
        if (app.ui_visible)
            draw();
        return 1;
    }
    if (type == EVT_SHOW || type == EVT_FOREGROUND) {
        if (!app.ui_visible)
            bs_telemetry_log("inkview", "ui_state", NULL,
                             "{\"state\":\"foreground\",\"timers\":\"resumed\"}");
        app.ui_visible = 1;
        bs_ui_set_active(1);
        draw();
        if (!app.auto_update_scheduled) {
            app.auto_update_scheduled = 1;
            SetWeakTimer("beyondstats-update", automatic_update, 750);
        }
        if (!app.data_watch_scheduled) {
            app.data_watch_scheduled = 1;
            SetWeakTimer("beyondstats-data-watch", poll_data_changes, 2000);
        }
        return 1;
    }
    if (type == EVT_POINTERUP) {
        pointer_up(par1, par2);
        return 1;
    }
    if (type == EVT_KEYUP) {
        if (app.dialog != DIALOG_NONE) {
            if (par1 == IV_KEY_HOME) {
                CloseApp();
                return 1;
            }
            if (par1 == IV_KEY_BACK) {
                app.dialog = DIALOG_NONE;
                draw();
                return 1;
            }
            if (app.dialog == DIALOG_DAY) {
                if (par1 == IV_KEY_UP || par1 == IV_KEY_PREV
                    || par1 == IV_KEY_PREV2)
                    detail_scroll_pages(-1);
                else if (par1 == IV_KEY_DOWN || par1 == IV_KEY_NEXT
                         || par1 == IV_KEY_NEXT2)
                    detail_scroll_pages(1);
            }
            return 1;
        }
        if (par1 == IV_KEY_BACK || par1 == IV_KEY_HOME) {
            CloseApp();
            return 1;
        }
        if (par1 == IV_KEY_MENU) {
            show_settings();
            return 1;
        }
        if (app.tab == TAB_CALENDAR
            && (par1 == IV_KEY_PREV || par1 == IV_KEY_PREV2)) {
            shift_month(-1);
            return 1;
        }
        if (app.tab == TAB_CALENDAR
            && (par1 == IV_KEY_NEXT || par1 == IV_KEY_NEXT2)) {
            shift_month(1);
            return 1;
        }
        if (app.tab == TAB_COMPLETED
            && (par1 == IV_KEY_PREV || par1 == IV_KEY_PREV2)) {
            shift_completed_page(-1);
            return 1;
        }
        if (app.tab == TAB_COMPLETED
            && (par1 == IV_KEY_NEXT || par1 == IV_KEY_NEXT2)) {
            shift_completed_page(1);
            return 1;
        }
        if (par1 == IV_KEY_LEFT || par1 == IV_KEY_PREV || par1 == IV_KEY_PREV2) {
            app.tab = (app.tab + TAB_COUNT - 1) % TAB_COUNT;
            app.completed_page = 0;
            app.dialog = DIALOG_NONE;
            draw();
            return 1;
        }
        if (par1 == IV_KEY_RIGHT || par1 == IV_KEY_NEXT || par1 == IV_KEY_NEXT2) {
            app.tab = (app.tab + 1) % TAB_COUNT;
            app.completed_page = 0;
            app.dialog = DIALOG_NONE;
            draw();
            return 1;
        }
    }
    if (type == EVT_EXIT) {
        app.exiting = 1;
        bs_ui_set_active(0);
        bs_telemetry_log("inkview", "ui_exit", NULL, "{}");
        if (ClearTimer) {
            ClearTimer(poll_data_changes);
            ClearTimer(automatic_update);
        }
        free_cover_cache();
        free_loaded_tab();
        bs_context_close(app.context);
        app.context = NULL;
        if (app.tiny)
            CloseFont(app.tiny);
        if (app.small)
            CloseFont(app.small);
        if (app.small_bold)
            CloseFont(app.small_bold);
        if (app.body)
            CloseFont(app.body);
        if (app.heading)
            CloseFont(app.heading);
        if (app.metric)
            CloseFont(app.metric);
        if (app.large)
            CloseFont(app.large);
        return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--daemon") == 0)
        return run_daemon();
    if (argc > 1 && strcmp(argv[1], "--prepare") == 0) {
        bs_autostart_status status;
        int icons_ok = bs_icons_install(bs_install_root()) == 0;
        return (bs_autostart_prepare(&status) && icons_ok) ? 0 : 1;
    }
    /* Also repair the launcher entry when InkView runs without --prepare
     * (direct launch / hard-float fallback). */
    {
        const char *prepared = getenv("BEYONDSTATS_PREPARED");
        if (!prepared || strcmp(prepared, "1") != 0) {
            if (bs_icons_install(bs_install_root()) != 0)
                fprintf(stderr, "BeyondStats: icon installation failed\n");
        }
    }
    InkViewMain(handler);
    return 0;
}
