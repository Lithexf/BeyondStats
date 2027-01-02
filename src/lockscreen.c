#define _GNU_SOURCE
#include "lockscreen.h"
#include "daemon.h"
#include "stats_model.h"

#include "stb_image.h"
#include "stb_truetype.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#ifdef __linux__
#include <linux/fb.h>
#endif

#ifdef GLOBAL_CFG_PATH
#define BS_CUSTOM_GLOBAL_CFG_PATH 1
#else
#define BS_CUSTOM_GLOBAL_CFG_PATH 0
#define GLOBAL_CFG_PATH "/mnt/ext1/system/config/global.cfg"
#endif
#ifdef SYSTEM_RESOURCES_DIR
#define BS_CUSTOM_SYSTEM_RESOURCES_DIR 1
#else
#define BS_CUSTOM_SYSTEM_RESOURCES_DIR 0
#define SYSTEM_RESOURCES_DIR "/mnt/ext1/system/resources"
#endif
#ifdef LOCKSCREEN_CFG_PATH
#define BS_CUSTOM_LOCKSCREEN_CFG_PATH 1
#else
#define BS_CUSTOM_LOCKSCREEN_CFG_PATH 0
#define LOCKSCREEN_CFG_PATH STATS_DIR "/lockscreen.cfg"
#endif
#ifdef LOCKSCREEN_LOCK_PATH
#define BS_CUSTOM_LOCKSCREEN_LOCK_PATH 1
#else
#define BS_CUSTOM_LOCKSCREEN_LOCK_PATH 0
#define LOCKSCREEN_LOCK_PATH STATS_DIR "/lockscreen.lock"
#endif
#ifndef IV2SH_PATH
#define IV2SH_PATH "/ebrmain/bin/iv2sh"
#endif
#ifndef PROC_ROOT
#define PROC_ROOT "/proc"
#endif
#ifndef FB_DEVICE_PATH
#define FB_DEVICE_PATH "/dev/fb0"
#endif

#define DEFAULT_SCREEN_W 758
#define DEFAULT_SCREEN_H 1024
#define MAX_SCREEN_DIM 4096
#define MIN_SCREEN_DIM 200
#define MAX_COVER_FILE_BYTES (16u * 1024u * 1024u)
#define MAX_FONT_FILE_BYTES (4u * 1024u * 1024u)
/* Throttle same-book active-reading & resume refreshes to at most once per
 * 15 min (book switches and book close still refresh immediately). */
#define LOCKSCREEN_MIN_THROTTLE_SEC 900

/* PocketBook firmware 6.x exact chroma-key transparency color for
 * taskmgr_lock_background*.bmp: RGB(128, 128, 64) / #808040. */
#define PB_TRANSPARENT_R 0x80u
#define PB_TRANSPARENT_G 0x80u
#define PB_TRANSPARENT_B 0x40u

typedef struct {
    int enabled;
    int managed;
    int screen_w;
    int screen_h;
    int has_sig;
    uint64_t last_sig;
} lockscreen_cfg;

static int has_last_sig = 0;
static uint64_t last_card_sig = 0;
static int64_t last_sync_mono = 0;

void bs_lockscreen_reset_cache(void)
{
    has_last_sig = 0;
    last_card_sig = 0;
    last_sync_mono = 0;
}

static int64_t boottime_seconds(void)
{
    struct timespec ts;
#ifdef CLOCK_BOOTTIME
    if (clock_gettime(CLOCK_BOOTTIME, &ts) == 0)
        return (int64_t)ts.tv_sec;
#endif
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0)
        return (int64_t)ts.tv_sec;
    return (int64_t)time(NULL);
}

static int64_t mono_ms(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0)
        return (int64_t)ts.tv_sec * 1000 + (int64_t)(ts.tv_nsec / 1000000);
    return (int64_t)time(NULL) * 1000;
}

static int mkdir_p(const char *path)
{
    if (!path || !*path)
        return -1;
    char tmp[512];
    int n = snprintf(tmp, sizeof(tmp), "%s", path);
    if (n <= 0 || (size_t)n >= sizeof(tmp))
        return -1;
    for (char *p = tmp + 1; *p; ++p) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
                return -1;
            *p = '/';
        }
    }
    if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
        return -1;
    return 0;
}

static const char *lockscreen_cfg_path(char *buf, size_t sz)
{
#if BS_CUSTOM_LOCKSCREEN_CFG_PATH
    (void)buf;
    (void)sz;
    return LOCKSCREEN_CFG_PATH;
#else
    int n = snprintf(buf, sz, "%s/lockscreen.cfg", bs_stats_dir());
    return (n > 0 && (size_t)n < sz) ? buf : LOCKSCREEN_CFG_PATH;
#endif
}

static const char *lockscreen_lock_path(char *buf, size_t sz)
{
#if BS_CUSTOM_LOCKSCREEN_LOCK_PATH
    (void)buf;
    (void)sz;
    return LOCKSCREEN_LOCK_PATH;
#else
    int n = snprintf(buf, sz, "%s/lockscreen.lock", bs_stats_dir());
    return (n > 0 && (size_t)n < sz) ? buf : LOCKSCREEN_LOCK_PATH;
#endif
}

static const char *global_cfg_path(char *buf, size_t sz)
{
#if BS_CUSTOM_GLOBAL_CFG_PATH
    (void)buf;
    (void)sz;
    return GLOBAL_CFG_PATH;
#else
    int n = snprintf(buf, sz, "%s/system/config/global.cfg", bs_install_root());
    return (n > 0 && (size_t)n < sz) ? buf : GLOBAL_CFG_PATH;
#endif
}

static const char *system_resources_dir(char *buf, size_t sz)
{
#if BS_CUSTOM_SYSTEM_RESOURCES_DIR
    (void)buf;
    (void)sz;
    return SYSTEM_RESOURCES_DIR;
#else
    int n = snprintf(buf, sz, "%s/system/resources", bs_install_root());
    return (n > 0 && (size_t)n < sz) ? buf : SYSTEM_RESOURCES_DIR;
#endif
}

static int acquire_lockscreen_lock(void)
{
    if (mkdir_p(bs_stats_dir()) != 0)
        return -1;
    char lock_buf[640];
    const char *lpath = lockscreen_lock_path(lock_buf, sizeof(lock_buf));
    int fd = open(lpath, O_CREAT | O_RDWR | O_CLOEXEC, 0644);
    if (fd < 0)
        return -1;
    while (flock(fd, LOCK_EX) != 0) {
        if (errno != EINTR) {
            close(fd);
            return -1;
        }
    }
    return fd;
}

static void release_lockscreen_lock(int fd)
{
    if (fd >= 0) {
        (void)flock(fd, LOCK_UN);
        close(fd);
    }
}

static void read_cfg(lockscreen_cfg *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    cfg->enabled = 1; /* Automatic on first install/launch */

    char cfg_buf[640];
    FILE *f = fopen(lockscreen_cfg_path(cfg_buf, sizeof(cfg_buf)), "r");
    if (!f)
        return;
    char line[128];
    while (fgets(line, sizeof(line), f)) {
        char *eq = strchr(line, '=');
        if (!eq)
            continue;
        *eq = '\0';
        const char *val_s = eq + 1;
        if (strcmp(line, "last_sig") == 0) {
            char *end = NULL;
            unsigned long long sig = strtoull(val_s, &end, 16);
            if (end != val_s) {
                cfg->has_sig = 1;
                cfg->last_sig = (uint64_t)sig;
            }
            continue;
        }
        long val = strtol(val_s, NULL, 10);
        if (strcmp(line, "enabled") == 0)
            cfg->enabled = val ? 1 : 0;
        else if (strcmp(line, "managed") == 0)
            cfg->managed = val ? 1 : 0;
        else if (strcmp(line, "screen_w") == 0
                 && val >= MIN_SCREEN_DIM && val <= MAX_SCREEN_DIM)
            cfg->screen_w = (int)val;
        else if (strcmp(line, "screen_h") == 0
                 && val >= MIN_SCREEN_DIM && val <= MAX_SCREEN_DIM)
            cfg->screen_h = (int)val;
    }
    fclose(f);
}

static int write_cfg(const lockscreen_cfg *cfg)
{
    if (mkdir_p(bs_stats_dir()) != 0)
        return -1;
    char cfg_buf[640];
    const char *cpath = lockscreen_cfg_path(cfg_buf, sizeof(cfg_buf));
    char tmp[700];
    int n = snprintf(tmp, sizeof(tmp), "%s.tmp.%ld",
                     cpath, (long)getpid());
    if (n <= 0 || (size_t)n >= sizeof(tmp))
        return -1;
    unlink(tmp);
    int fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC,
                  0644);
    if (fd < 0)
        return -1;
    FILE *f = fdopen(fd, "wb");
    if (!f) {
        close(fd);
        unlink(tmp);
        return -1;
    }
    int ok = fprintf(f, "enabled=%d\nmanaged=%d\nscreen_w=%d\nscreen_h=%d\n",
                     cfg->enabled ? 1 : 0, cfg->managed ? 1 : 0,
                     cfg->screen_w, cfg->screen_h) > 0;
    if (ok && cfg->has_sig)
        ok = fprintf(f, "last_sig=%016" PRIx64 "\n", cfg->last_sig) > 0;
    if (ok && fflush(f) != 0)
        ok = 0;
    if (ok)
        (void)fsync(fileno(f));
    if (fclose(f) != 0)
        ok = 0;
    if (!ok) {
        unlink(tmp);
        return -1;
    }
    if (rename(tmp, cpath) != 0) {
        unlink(tmp);
        return -1;
    }
    return 0;
}

int bs_lockscreen_is_enabled(void)
{
    lockscreen_cfg cfg;
    read_cfg(&cfg);
    return cfg.enabled;
}

int bs_lockscreen_set_enabled(int enabled)
{
    int lock_fd = acquire_lockscreen_lock();
    lockscreen_cfg cfg;
    read_cfg(&cfg);
    cfg.enabled = enabled ? 1 : 0;
    if (!cfg.enabled) {
        cfg.has_sig = 0;
        cfg.last_sig = 0;
    }
    int rc = write_cfg(&cfg);
    release_lockscreen_lock(lock_fd);
    return rc;
}

void bs_lockscreen_save_screen_size(int width, int height)
{
    if (width < MIN_SCREEN_DIM || height < MIN_SCREEN_DIM
        || width > MAX_SCREEN_DIM || height > MAX_SCREEN_DIM)
        return;
    int pw = width <= height ? width : height;
    int ph = width <= height ? height : width;
    int lock_fd = acquire_lockscreen_lock();
    lockscreen_cfg cfg;
    read_cfg(&cfg);
    if (cfg.screen_w == pw && cfg.screen_h == ph) {
        release_lockscreen_lock(lock_fd);
        return;
    }
    cfg.screen_w = pw;
    cfg.screen_h = ph;
    (void)write_cfg(&cfg);
    release_lockscreen_lock(lock_fd);
}

void bs_lockscreen_detect_screen(int *width_out, int *height_out)
{
    int pw = 0, ph = 0;

#ifdef __linux__
    int fd = open(FB_DEVICE_PATH, O_RDONLY | O_CLOEXEC);
    if (fd >= 0) {
        struct fb_var_screeninfo vinfo;
        memset(&vinfo, 0, sizeof(vinfo));
        if (ioctl(fd, FBIOGET_VSCREENINFO, &vinfo) == 0
            && vinfo.xres >= (unsigned)MIN_SCREEN_DIM
            && vinfo.yres >= (unsigned)MIN_SCREEN_DIM
            && vinfo.xres <= (unsigned)MAX_SCREEN_DIM
            && vinfo.yres <= (unsigned)MAX_SCREEN_DIM) {
            pw = (int)(vinfo.xres <= vinfo.yres ? vinfo.xres : vinfo.yres);
            ph = (int)(vinfo.xres <= vinfo.yres ? vinfo.yres : vinfo.xres);
        }
        close(fd);
    }
#endif

    if (pw == 0 || ph == 0) {
        lockscreen_cfg cfg;
        read_cfg(&cfg);
        if (cfg.screen_w >= MIN_SCREEN_DIM && cfg.screen_h >= MIN_SCREEN_DIM) {
            pw = cfg.screen_w;
            ph = cfg.screen_h;
        }
    }

    if (pw == 0 || ph == 0) {
        pw = DEFAULT_SCREEN_W;
        ph = DEFAULT_SCREEN_H;
    }

    if (width_out)
        *width_out = pw;
    if (height_out)
        *height_out = ph;
}

static void read_global_cfg_theme(char *theme_out, size_t theme_size)
{
    if (theme_out && theme_size > 0)
        snprintf(theme_out, theme_size, "Line");

    char gcfg_buf[640];
    FILE *f = fopen(global_cfg_path(gcfg_buf, sizeof(gcfg_buf)), "r");
    if (!f)
        return;
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (theme_out && strncmp(line, "theme=", 6) == 0 && line[6] != '\0') {
            const char *val = line + 6;
            int safe = 1;
            for (const char *p = val; *p; ++p) {
                if (!isalnum((unsigned char)*p) && *p != '_' && *p != '-') {
                    safe = 0;
                    break;
                }
            }
            size_t vlen = len - 6;
            if (safe && vlen > 0 && vlen < theme_size) {
                memcpy(theme_out, val, vlen);
                theme_out[vlen] = '\0';
            }
        }
    }
    fclose(f);
}

static int build_lock_paths(char *dir_out, size_t dir_sz,
                            char *port_out, size_t port_sz,
                            char *land_out, size_t land_sz)
{
    char theme[64];
    char res_buf[640];
    read_global_cfg_theme(theme, sizeof(theme));
    int n1 = snprintf(dir_out, dir_sz, "%s/%s",
                      system_resources_dir(res_buf, sizeof(res_buf)), theme);
    int n2 = snprintf(port_out, port_sz, "%s/taskmgr_lock_background.bmp",
                      dir_out);
    int n3 = snprintf(land_out, land_sz,
                      "%s/taskmgr_lock_background_landscape.bmp", dir_out);
    if (n1 <= 0 || (size_t)n1 >= dir_sz
        || n2 <= 0 || (size_t)n2 >= port_sz
        || n3 <= 0 || (size_t)n3 >= land_sz)
        return -1;
    return 0;
}

/* Remove any leftover temporary .tmp files created by interrupted writes so
 * stale BMP fragments can never accumulate in system/resources/<theme>/. */
static void sweep_stale_temps(const char *dir)
{
    DIR *d = opendir(dir);
    if (!d)
        return;
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        const char *name = ent->d_name;
        size_t nlen = strlen(name);
        if (strncmp(name, "taskmgr_lock_background", 23) == 0
            && nlen > 4 && strcmp(name + nlen - 4, ".tmp") == 0) {
            char full[640];
            int n = snprintf(full, sizeof(full), "%s/%s", dir, name);
            if (n > 0 && (size_t)n < sizeof(full))
                unlink(full);
        }
    }
    closedir(d);
}

static int copy_file_atomic(const char *src, const char *dst)
{
    FILE *in = fopen(src, "rb");
    if (!in)
        return -1;
    char tmp[600];
    int n = snprintf(tmp, sizeof(tmp), "%s.tmp", dst);
    if (n <= 0 || (size_t)n >= sizeof(tmp)) {
        fclose(in);
        return -1;
    }
    FILE *out = fopen(tmp, "wb");
    if (!out) {
        fclose(in);
        return -1;
    }
    unsigned char buf[16384];
    int ok = 1;
    for (;;) {
        size_t got = fread(buf, 1, sizeof(buf), in);
        if (got > 0 && fwrite(buf, 1, got, out) != got) {
            ok = 0;
            break;
        }
        if (got < sizeof(buf)) {
            if (ferror(in))
                ok = 0;
            break;
        }
    }
    fclose(in);
    if (ok && fflush(out) != 0)
        ok = 0;
    if (ok)
        (void)fsync(fileno(out));
    if (fclose(out) != 0)
        ok = 0;
    if (!ok) {
        unlink(tmp);
        return -1;
    }
    if (rename(tmp, dst) != 0) {
        unlink(tmp);
        return -1;
    }
    return 0;
}

static void backup_if_unmanaged(const char *path, int managed)
{
    if (managed || access(path, F_OK) != 0)
        return;
    char bak[600];
    int n = snprintf(bak, sizeof(bak), "%s.beyondstats-orig", path);
    if (n <= 0 || (size_t)n >= sizeof(bak))
        return;
    if (access(bak, F_OK) == 0)
        return;
    (void)copy_file_atomic(path, bak);
}

static void remove_or_restore(const char *path)
{
    char tmp[600];
    if (snprintf(tmp, sizeof(tmp), "%s.tmp", path) < (int)sizeof(tmp))
        unlink(tmp);

    char bak[600];
    int n = snprintf(bak, sizeof(bak), "%s.beyondstats-orig", path);
    if (n > 0 && (size_t)n < sizeof(bak) && access(bak, F_OK) == 0) {
        if (rename(bak, path) == 0)
            return;
    }
    unlink(path);
}

static int is_numeric(const char *s)
{
    if (!s || !*s)
        return 0;
    while (*s) {
        if (*s < '0' || *s > '9')
            return 0;
        ++s;
    }
    return 1;
}

static int find_taskmgr_pid(void)
{
    DIR *dir = opendir(PROC_ROOT);
    if (!dir)
        return 0;
    int found = 0;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        if (!is_numeric(ent->d_name))
            continue;
        long pid = strtol(ent->d_name, NULL, 10);
        if (pid <= 0 || pid > 2147483647L)
            continue;
        char path[128];
        snprintf(path, sizeof(path), PROC_ROOT "/%ld/comm", pid);
        FILE *f = fopen(path, "r");
        if (!f)
            continue;
        char comm[64];
        if (fgets(comm, sizeof(comm), f)) {
            size_t len = strlen(comm);
            while (len > 0 && (comm[len - 1] == '\n' || comm[len - 1] == '\r'))
                comm[--len] = '\0';
            if (strcmp(comm, "taskmgr.app") == 0) {
                found = (int)pid;
                fclose(f);
                break;
            }
        }
        fclose(f);
    }
    closedir(dir);
    return found;
}

/* Dispatch EVT_CONFIGCHANGED (154) to taskmgr.app via /ebrmain/bin/iv2sh using
 * double-fork so the daemon never blocks and never leaves a zombie process. */
static int notify_taskmgr_reload(void)
{
    if (access(IV2SH_PATH, X_OK) != 0)
        return 0;
    int pid = find_taskmgr_pid();
    if (pid <= 0)
        return 0;

    char pid_str[32];
    snprintf(pid_str, sizeof(pid_str), "%d", pid);

    pid_t child = fork();
    if (child < 0)
        return 0;
    if (child == 0) {
        pid_t grand = fork();
        if (grand == 0) {
            int devnull = open("/dev/null", O_RDWR);
            if (devnull >= 0) {
                dup2(devnull, STDIN_FILENO);
                dup2(devnull, STDOUT_FILENO);
                dup2(devnull, STDERR_FILENO);
                if (devnull > STDERR_FILENO)
                    close(devnull);
            }
            char *argv[] = {
                (char *)"iv2sh",
                (char *)"SendEventTo",
                pid_str,
                (char *)"154",
                (char *)"0",
                NULL
            };
            execv(IV2SH_PATH, argv);
            _exit(127);
        }
        _exit(0);
    }
    int status = 0;
    while (waitpid(child, &status, 0) < 0 && errno == EINTR)
        ;
    return 1;
}

/* ---- Pure-C transparent-background canvas & TrueType/bitmap renderer ---- */

typedef struct {
    unsigned char *px;     /* W * H grayscale (0 = black, 255 = white) */
    unsigned char *opaque; /* W * H mask: 0 = PocketBook transparent #808040, 1 = opaque */
    int w;
    int h;
    int opaque_y0; /* Bounding rows for fast-pathing transparent outer rows */
    int opaque_y1;
} canvas;

typedef struct {
    unsigned char *data;
    stbtt_fontinfo info;
    int ok;
} tt_font;

typedef struct {
    tt_font bold;
    tt_font reg;
    unsigned char *cover_px;
    int cover_w;
    int cover_h;
} render_assets;

static unsigned char *read_bounded_file(const char *path, size_t max_bytes,
                                        size_t *size_out)
{
    if (!path || !*path || !size_out)
        return NULL;
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    struct stat st;
    if (fstat(fileno(f), &st) != 0 || !S_ISREG(st.st_mode)
        || st.st_size <= 0 || (uint64_t)st.st_size > max_bytes) {
        fclose(f);
        return NULL;
    }
    size_t sz = (size_t)st.st_size;
    unsigned char *buf = (unsigned char *)malloc(sz);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    if (fread(buf, 1, sz, f) != sz) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *size_out = sz;
    return buf;
}

static void load_font_from_candidates(tt_font *font,
                                      const char *const *paths, size_t count)
{
    memset(font, 0, sizeof(*font));
    for (size_t i = 0; i < count; ++i) {
        size_t sz = 0;
        unsigned char *data =
            read_bounded_file(paths[i], MAX_FONT_FILE_BYTES, &sz);
        if (!data)
            continue;
        int offset = stbtt_GetFontOffsetForIndex(data, 0);
        if (offset >= 0 && stbtt_InitFont(&font->info, data, offset)) {
            font->data = data;
            font->ok = 1;
            return;
        }
        free(data);
    }
}

static void free_font(tt_font *font)
{
    free(font->data);
    font->data = NULL;
    font->ok = 0;
}

static void load_render_assets(render_assets *a, const char *cover_path)
{
    memset(a, 0, sizeof(*a));
    /* Prefer read-only firmware fonts in /ebrmain/fonts/; fall back to
     * user-installed /mnt/ext1/system/fonts/ (bounded by MAX_FONT_FILE_BYTES)
     * and desktop Linux paths for host tests. */
    static const char *const bold_fonts[] = {
        "/ebrmain/fonts/Roboto-Bold.ttf",
        "/mnt/ext1/system/fonts/Roboto-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSansBold.ttf",
        "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf"
    };
    static const char *const reg_fonts[] = {
        "/ebrmain/fonts/Roboto-Regular.ttf",
        "/mnt/ext1/system/fonts/Roboto-Regular.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf"
    };
    load_font_from_candidates(&a->bold, bold_fonts,
                              sizeof(bold_fonts) / sizeof(bold_fonts[0]));
    load_font_from_candidates(&a->reg, reg_fonts,
                              sizeof(reg_fonts) / sizeof(reg_fonts[0]));

    if (cover_path && *cover_path) {
        size_t fsize = 0;
        unsigned char *raw =
            read_bounded_file(cover_path, MAX_COVER_FILE_BYTES, &fsize);
        if (raw) {
            int iw = 0, ih = 0, comp = 0;
            unsigned char *img = NULL;
            if (stbi_info_from_memory(raw, (int)fsize, &iw, &ih, &comp)
                && iw > 0 && ih > 0 && iw <= 4096 && ih <= 4096
                && (int64_t)iw * (int64_t)ih <= 16000000LL) {
                img = stbi_load_from_memory(raw, (int)fsize, &iw, &ih, &comp, 1);
            }
            free(raw);
            if (img && iw > 0 && ih > 0) {
                a->cover_px = img;
                a->cover_w = iw;
                a->cover_h = ih;
            } else {
                stbi_image_free(img);
            }
        }
    }
}

static void free_render_assets(render_assets *a)
{
    free_font(&a->bold);
    free_font(&a->reg);
    if (a->cover_px) {
        stbi_image_free(a->cover_px);
        a->cover_px = NULL;
    }
    a->cover_w = 0;
    a->cover_h = 0;
}

static inline void blend_pixel(canvas *c, int x, int y,
                               unsigned char gray, unsigned char alpha)
{
    if (x < 0 || y < 0 || x >= c->w || y >= c->h || alpha == 0)
        return;
    size_t idx = (size_t)y * (size_t)c->w + (size_t)x;
    c->opaque[idx] = 1;
    if (alpha == 255) {
        c->px[idx] = gray;
    } else {
        unsigned int inv = 255u - (unsigned int)alpha;
        c->px[idx] = (unsigned char)(((unsigned int)gray * (unsigned int)alpha
                                      + (unsigned int)c->px[idx] * inv + 127u) / 255u);
    }
}

static void fill_rect(canvas *c, int x, int y, int w, int h, unsigned char gray)
{
    if (w <= 0 || h <= 0)
        return;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > c->w ? c->w : x + w;
    int y1 = y + h > c->h ? c->h : y + h;
    for (int yy = y0; yy < y1; ++yy) {
        size_t off = (size_t)yy * (size_t)c->w + (size_t)x0;
        size_t cnt = (size_t)(x1 - x0);
        memset(c->px + off, gray, cnt);
        memset(c->opaque + off, 1, cnt);
    }
}

static void draw_rect_outline(canvas *c, int x, int y, int w, int h,
                              int thick, unsigned char gray)
{
    if (w <= 0 || h <= 0 || thick <= 0)
        return;
    fill_rect(c, x, y, w, thick, gray);
    fill_rect(c, x, y + h - thick, w, thick, gray);
    fill_rect(c, x, y, thick, h, gray);
    fill_rect(c, x + w - thick, y, thick, h, gray);
}

/* Draw a rounded pill-shaped solid rectangle inside the opaque white card,
 * anti-aliasing smoothly against the existing canvas pixels. */
static void fill_pill_rect(canvas *c, int x, int y, int w, int h,
                           unsigned char gray)
{
    if (w <= 0 || h <= 0)
        return;
    double r = (double)h * 0.5;
    if (r > (double)w * 0.5)
        r = (double)w * 0.5;
    double cy = (double)y + (double)h * 0.5;
    double lx = (double)x + r;
    double rx = (double)(x + w) - r;

    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > c->w ? c->w : x + w;
    int y1 = y + h > c->h ? c->h : y + h;

    for (int py = y0; py < y1; ++py) {
        double pcy = (double)py + 0.5 - cy;
        for (int px = x0; px < x1; ++px) {
            double pcx = (double)px + 0.5;
            double dx = 0.0;
            if (pcx < lx)
                dx = lx - pcx;
            else if (pcx > rx)
                dx = pcx - rx;
            double dist = sqrt(dx * dx + pcy * pcy);
            if (dist <= r - 0.5) {
                blend_pixel(c, px, py, gray, 255);
            } else if (dist < r + 0.5) {
                double cov = (r + 0.5) - dist;
                if (cov < 0.0)
                    cov = 0.0;
                if (cov > 1.0)
                    cov = 1.0;
                blend_pixel(c, px, py, gray,
                            (unsigned char)(cov * 255.0 + 0.5));
            }
        }
    }
}

/* Draw an Overview-style rounded progress bar (light gray track + solid black
 * fill) with the same minimum pill fill width used in OverviewTab.qml. */
static void draw_progress_bar(canvas *c, int x, int y, int w, int h,
                              int percent)
{
    if (w <= 4 || h <= 2)
        return;
    int pct = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
    /* 0xDD quantizes cleanly to 221 (13*17) on 16-level e-ink, matching #d8d8d8. */
    fill_pill_rect(c, x, y, w, h, 0xDD);
    if (pct > 0) {
        int fill_w = (int)floor((double)w * (double)pct / 100.0 + 0.5);
        if (fill_w < h)
            fill_w = h;
        if (fill_w > w)
            fill_w = w;
        fill_pill_rect(c, x, y, fill_w, h, 0x00);
    }
}

/* Fill an opaque white rounded card with a crisp black border.
 * Outer boundary uses a strict binary cutoff so pixels outside the rounded
 * corners remain exact PocketBook transparent #808040 (zero halo artifacts);
 * inner border edge anti-aliases smoothly against the white card fill. */
static void draw_opaque_rounded_card(canvas *c, int x, int y, int w, int h,
                                     int radius, int thick,
                                     unsigned char fill_gray,
                                     unsigned char border_gray)
{
    if (w <= 0 || h <= 0)
        return;
    if (radius < 0)
        radius = 0;
    if (radius * 2 > w)
        radius = w / 2;
    if (radius * 2 > h)
        radius = h / 2;

    const double r_out = (double)radius;
    const double r_in = (double)(radius > thick ? radius - thick : 0);

    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > c->w ? c->w : x + w;
    int y1 = y + h > c->h ? c->h : y + h;
    c->opaque_y0 = y0;
    c->opaque_y1 = y1;

    for (int py = y0; py < y1; ++py) {
        int dy_top = (y + radius) - py;
        int dy_bot = py - (y + h - 1 - radius);
        int cy = dy_top > 0 ? dy_top : (dy_bot > 0 ? dy_bot : 0);

        if (cy == 0) {
            /* Middle straight band: full opaque white fill + left/right borders. */
            fill_rect(c, x, py, w, 1, fill_gray);
            fill_rect(c, x, py, thick, 1, border_gray);
            fill_rect(c, x + w - thick, py, thick, 1, border_gray);
            continue;
        }

        /* Straight center span between the two rounded corners. */
        if (w > radius * 2) {
            unsigned char mid_gray =
                (py < y + thick || py >= y + h - thick) ? border_gray : fill_gray;
            fill_rect(c, x + radius, py, w - radius * 2, 1, mid_gray);
        }

        /* Rounded left & right corner regions only. */
        int bands[2][2] = {
            { x0, x + radius < x1 ? x + radius : x1 },
            { x + w - radius > x0 ? x + w - radius : x0, x1 }
        };
        for (int b = 0; b < 2; ++b) {
            for (int px = bands[b][0]; px < bands[b][1]; ++px) {
                int dx_left = (x + radius) - px;
                int dx_right = px - (x + w - 1 - radius);
                int cx = dx_left > 0 ? dx_left : (dx_right > 0 ? dx_right : 0);
                double dist = sqrt((double)cx * (double)cx
                                   + (double)cy * (double)cy);
                if (dist > r_out)
                    continue; /* Stay strictly transparent (#808040) outside card */
                /* Inside outer rounded boundary: always opaque! */
                size_t idx = (size_t)py * (size_t)c->w + (size_t)px;
                c->opaque[idx] = 1;
                if (dist >= r_in + 0.5) {
                    c->px[idx] = border_gray;
                } else if (dist <= r_in - 0.5) {
                    c->px[idx] = fill_gray;
                } else {
                    double cov = dist - (r_in - 0.5);
                    if (cov < 0.0)
                        cov = 0.0;
                    if (cov > 1.0)
                        cov = 1.0;
                    c->px[idx] = fill_gray;
                    blend_pixel(c, px, py, border_gray,
                                (unsigned char)(cov * 255.0 + 0.5));
                }
            }
        }
    }
}

/* Decode next UTF-8 codepoint; advances *p. Returns 0 at NUL. */
static uint32_t utf8_next(const char **p)
{
    const unsigned char *s = (const unsigned char *)*p;
    if (!s || !*s)
        return 0;
    unsigned char c0 = s[0];
    if (c0 < 0x80) {
        *p += 1;
        return c0;
    }
    if ((c0 & 0xE0) == 0xC0 && (s[1] & 0xC0) == 0x80) {
        *p += 2;
        return ((uint32_t)(c0 & 0x1F) << 6) | (uint32_t)(s[1] & 0x3F);
    }
    if ((c0 & 0xF0) == 0xE0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
        *p += 3;
        return ((uint32_t)(c0 & 0x0F) << 12) | ((uint32_t)(s[1] & 0x3F) << 6)
             | (uint32_t)(s[2] & 0x3F);
    }
    if ((c0 & 0xF8) == 0xF0 && (s[1] & 0xC0) == 0x80
        && (s[2] & 0xC0) == 0x80 && (s[3] & 0xC0) == 0x80) {
        *p += 4;
        return ((uint32_t)(c0 & 0x07) << 18) | ((uint32_t)(s[1] & 0x3F) << 12)
             | ((uint32_t)(s[2] & 0x3F) << 6) | (uint32_t)(s[3] & 0x3F);
    }
    *p += 1;
    return '?';
}

/* Tiny 5x7 fallback glyph renderer when no TTF is present (headless host tests). */
static void draw_fallback_char(canvas *c, int x, int y, int px_size,
                               uint32_t cp, unsigned char gray)
{
    int scale = px_size / 8;
    if (scale < 1)
        scale = 1;
    if (cp == ' ')
        return;
    draw_rect_outline(c, x, y, 4 * scale, 6 * scale, scale, gray);
}

static int measure_text_width(const tt_font *font, float px_size,
                              const char *text, size_t max_bytes)
{
    if (!text || !*text)
        return 0;
    if (!font || !font->ok) {
        int chars = 0;
        const char *p = text;
        const char *end = max_bytes ? text + max_bytes : NULL;
        while (*p && (!end || p < end)) {
            (void)utf8_next(&p);
            ++chars;
        }
        int step = (int)(px_size * 0.6f);
        return chars * (step > 4 ? step : 4);
    }

    float scale = stbtt_ScaleForPixelHeight(&font->info, px_size);
    float width = 0.0f;
    uint32_t prev = 0;
    const char *p = text;
    const char *end = max_bytes ? text + max_bytes : NULL;
    while (*p && (!end || p < end)) {
        uint32_t cp = utf8_next(&p);
        if (prev)
            width += (float)stbtt_GetCodepointKernAdvance(&font->info,
                                                          (int)prev, (int)cp)
                   * scale;
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&font->info, (int)cp, &adv, &lsb);
        width += (float)adv * scale;
        prev = cp;
    }
    return (int)ceilf(width);
}

static void draw_text_line(canvas *c, const tt_font *font, float px_size,
                           int x, int top_y, const char *text,
                           unsigned char gray)
{
    if (!text || !*text)
        return;
    if (!font || !font->ok) {
        int step = (int)(px_size * 0.6f);
        if (step < 4)
            step = 4;
        const char *p = text;
        int cur_x = x;
        while (*p) {
            uint32_t cp = utf8_next(&p);
            draw_fallback_char(c, cur_x, top_y, (int)px_size, cp, gray);
            cur_x += step;
        }
        return;
    }

    float scale = stbtt_ScaleForPixelHeight(&font->info, px_size);
    int ascent = 0, descent = 0, line_gap = 0;
    stbtt_GetFontVMetrics(&font->info, &ascent, &descent, &line_gap);
    float baseline = (float)top_y + (float)ascent * scale;

    float cur_x = (float)x;
    uint32_t prev = 0;
    const char *p = text;
    while (*p) {
        uint32_t cp = utf8_next(&p);
        if (prev)
            cur_x += (float)stbtt_GetCodepointKernAdvance(&font->info,
                                                          (int)prev, (int)cp)
                   * scale;
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&font->info, (int)cp, &adv, &lsb);

        int ix0 = 0, iy0 = 0, ix1 = 0, iy1 = 0;
        stbtt_GetCodepointBitmapBoxSubpixel(&font->info, (int)cp, scale, scale,
                                            0.0f, 0.0f, &ix0, &iy0, &ix1, &iy1);
        int gw = ix1 - ix0;
        int gh = iy1 - iy0;
        if (gw > 0 && gh > 0 && gw <= 512 && gh <= 512) {
            unsigned char *bmp = (unsigned char *)malloc((size_t)gw * (size_t)gh);
            if (bmp) {
                stbtt_MakeCodepointBitmapSubpixel(&font->info, bmp, gw, gh, gw,
                                                  scale, scale, 0.0f, 0.0f,
                                                  (int)cp);
                int gx0 = (int)floorf(cur_x) + ix0;
                int gy0 = (int)floorf(baseline) + iy0;
                for (int gy = 0; gy < gh; ++gy) {
                    for (int gx = 0; gx < gw; ++gx) {
                        unsigned char a = bmp[(size_t)gy * (size_t)gw + (size_t)gx];
                        if (a > 0)
                            blend_pixel(c, gx0 + gx, gy0 + gy, gray, a);
                    }
                }
                free(bmp);
            }
        }
        cur_x += (float)adv * scale;
        prev = cp;
    }
}

/* Word-wrap UTF-8 text into up to max_lines lines fitting within max_w px. */
static int wrap_text(const tt_font *font, float px_size, const char *src,
                     int max_w, int max_lines, char lines[][256])
{
    if (!src || !*src || max_lines <= 0 || max_w <= 16)
        return 0;

    int count = 0;
    const char *p = src;
    while (*p && count < max_lines) {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
            ++p;
        if (!*p)
            break;

        const char *line_start = p;
        const char *last_fit = p;
        const char *last_space = NULL;
        int overflow = 0;

        while (*p) {
            if (*p == '\n' || *p == '\r')
                break;
            const char *next = p;
            (void)utf8_next(&next);
            size_t seg_len = (size_t)(next - line_start);
            if (seg_len >= 250) {
                overflow = 1;
                break;
            }
            int w = measure_text_width(font, px_size, line_start, seg_len);
            if (w > max_w) {
                overflow = 1;
                break;
            }
            last_fit = next;
            if (*p == ' ')
                last_space = p;
            p = next;
        }

        const char *cut = last_fit;
        if (overflow && last_space && last_space > line_start)
            cut = last_space;
        if (cut == line_start && *p) {
            const char *next = p;
            (void)utf8_next(&next);
            cut = next;
        }

        size_t out_len = (size_t)(cut - line_start);
        while (out_len > 0 && line_start[out_len - 1] == ' ')
            --out_len;
        if (out_len > 250)
            out_len = 250;
        memcpy(lines[count], line_start, out_len);
        lines[count][out_len] = '\0';

        p = cut;
        while (*p == ' ' || *p == '\t')
            ++p;
        if (*p == '\r' || *p == '\n')
            ++p;

        if (count == max_lines - 1 && *p) {
            static const char ell[] = "\xE2\x80\xA6"; /* U+2026 */
            while (out_len > 0) {
                char probe[256];
                snprintf(probe, sizeof(probe), "%.*s%s",
                         (int)out_len, lines[count], ell);
                if (measure_text_width(font, px_size, probe, 0) <= max_w) {
                    snprintf(lines[count], 256, "%s", probe);
                    break;
                }
                --out_len;
                while (out_len > 0
                       && (((unsigned char)lines[count][out_len]) & 0xC0) == 0x80)
                    --out_len;
                while (out_len > 0 && lines[count][out_len - 1] == ' ')
                    --out_len;
            }
            if (out_len == 0)
                snprintf(lines[count], 256, "%s", ell);
        }
        ++count;
    }
    return count;
}

static void format_duration_hm(int64_t secs, char *out, size_t out_sz)
{
    if (secs <= 0) {
        snprintf(out, out_sz, "0m");
        return;
    }
    if (secs < 60) {
        snprintf(out, out_sz, "< 1m");
        return;
    }
    int64_t total_min = (secs + 30) / 60;
    int64_t hours = total_min / 60;
    int64_t mins = total_min % 60;
    if (hours > 0 && mins > 0)
        snprintf(out, out_sz, "%lldh %lldm",
                 (long long)hours, (long long)mins);
    else if (hours > 0)
        snprintf(out, out_sz, "%lldh", (long long)hours);
    else
        snprintf(out, out_sz, "%lldm", (long long)mins);
}

static int draw_cover_bitmap(canvas *c, const unsigned char *img,
                             int iw, int ih,
                             int box_x, int box_y, int box_w, int box_h)
{
    if (!img || iw <= 0 || ih <= 0 || box_w <= 4 || box_h <= 4)
        return 0;

    double sx = (double)box_w / (double)iw;
    double sy = (double)box_h / (double)ih;
    double sc = sx < sy ? sx : sy;
    int dw = (int)floor((double)iw * sc + 0.5);
    int dh = (int)floor((double)ih * sc + 0.5);
    if (dw < 1)
        dw = 1;
    if (dh < 1)
        dh = 1;
    if (dw > box_w)
        dw = box_w;
    if (dh > box_h)
        dh = box_h;

    int ox = box_x + (box_w - dw) / 2;
    int oy = box_y + (box_h - dh) / 2;

    for (int dy = 0; dy < dh; ++dy) {
        int y0 = (int)floor((double)dy * (double)ih / (double)dh);
        int y1 = (int)ceil((double)(dy + 1) * (double)ih / (double)dh);
        if (y0 < 0)
            y0 = 0;
        if (y1 > ih)
            y1 = ih;
        if (y1 <= y0)
            y1 = y0 + 1 <= ih ? y0 + 1 : ih;

        for (int dx = 0; dx < dw; ++dx) {
            int x0 = (int)floor((double)dx * (double)iw / (double)dw);
            int x1 = (int)ceil((double)(dx + 1) * (double)iw / (double)dw);
            if (x0 < 0)
                x0 = 0;
            if (x1 > iw)
                x1 = iw;
            if (x1 <= x0)
                x1 = x0 + 1 <= iw ? x0 + 1 : iw;

            unsigned long sum = 0;
            unsigned long cnt = 0;
            for (int sy_i = y0; sy_i < y1; ++sy_i) {
                const unsigned char *row = img + (size_t)sy_i * (size_t)iw;
                for (int sx_i = x0; sx_i < x1; ++sx_i) {
                    sum += row[sx_i];
                    ++cnt;
                }
            }
            unsigned char g = cnt ? (unsigned char)(sum / cnt) : 255;
            blend_pixel(c, ox + dx, oy + dy, g, 255);
        }
    }

    draw_rect_outline(c, ox, oy, dw, dh, 1, 0x44);
    return 1;
}

static void draw_cover_monogram(canvas *c, const tt_font *bold,
                                const char *title,
                                int box_x, int box_y, int box_w, int box_h)
{
    fill_rect(c, box_x, box_y, box_w, box_h, 0xF5);
    draw_rect_outline(c, box_x, box_y, box_w, box_h, 2, 0x33);

    char initial[8] = "?";
    if (title && *title) {
        const char *p = title;
        while (*p == ' ' || *p == '\t')
            ++p;
        if (*p) {
            const char *next = p;
            (void)utf8_next(&next);
            size_t len = (size_t)(next - p);
            if (len > 0 && len < sizeof(initial)) {
                memcpy(initial, p, len);
                initial[len] = '\0';
                if (len == 1)
                    initial[0] = (char)toupper((unsigned char)initial[0]);
            }
        }
    }
    float fsz = (float)box_w * 0.42f;
    int tw = measure_text_width(bold, fsz, initial, 0);
    int tx = box_x + (box_w - tw) / 2;
    int ty = box_y + (box_h - (int)fsz) / 2;
    draw_text_line(c, bold, fsz, tx, ty, initial, 0x22);
}

static void write_le16(unsigned char *p, uint16_t v)
{
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
}

static void write_le32(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
    p[2] = (unsigned char)((v >> 16) & 0xFFu);
    p[3] = (unsigned char)((v >> 24) & 0xFFu);
}

/* Write uncompressed 24-bit Windows BMP atomically via tmp + rename.
 * Transparent pixels (opaque == 0) emit exact PocketBook #808040 (BGR 40,80,80).
 * Purely transparent rows above/below the card write a pre-filled row directly. */
static int write_bmp24_atomic(const canvas *c, const char *out_path,
                              size_t *bytes_out)
{
    if (!c || !c->px || !c->opaque || c->w <= 0 || c->h <= 0
        || !out_path || !*out_path)
        return -1;

    const size_t row_raw = (size_t)c->w * 3u;
    const size_t row_stride = (row_raw + 3u) & ~3u;
    const size_t pixel_bytes = row_stride * (size_t)c->h;
    const size_t total_bytes = 54u + pixel_bytes;

    char tmp[600];
    int n = snprintf(tmp, sizeof(tmp), "%s.tmp", out_path);
    if (n <= 0 || (size_t)n >= sizeof(tmp))
        return -1;

    FILE *f = fopen(tmp, "wb");
    if (!f)
        return -1;

    unsigned char hdr[54];
    memset(hdr, 0, sizeof(hdr));
    hdr[0] = 'B';
    hdr[1] = 'M';
    write_le32(hdr + 2, (uint32_t)total_bytes);
    write_le32(hdr + 10, 54u);
    write_le32(hdr + 14, 40u);
    write_le32(hdr + 18, (uint32_t)c->w);
    write_le32(hdr + 22, (uint32_t)c->h);
    write_le16(hdr + 26, 1u);
    write_le16(hdr + 28, 24u);
    write_le32(hdr + 34, (uint32_t)pixel_bytes);
    write_le32(hdr + 38, 8346u);
    write_le32(hdr + 42, 8346u);

    unsigned char *trans_row = (unsigned char *)calloc(1, row_stride);
    unsigned char *row = (unsigned char *)calloc(1, row_stride);
    if (!trans_row || !row) {
        free(trans_row);
        free(row);
        fclose(f);
        unlink(tmp);
        return -1;
    }
    for (int x = 0; x < c->w; ++x) {
        trans_row[(size_t)x * 3u + 0u] = PB_TRANSPARENT_B;
        trans_row[(size_t)x * 3u + 1u] = PB_TRANSPARENT_G;
        trans_row[(size_t)x * 3u + 2u] = PB_TRANSPARENT_R;
    }

    int ok = (fwrite(hdr, 1, sizeof(hdr), f) == sizeof(hdr));
    for (int y = c->h - 1; ok && y >= 0; --y) {
        if (y < c->opaque_y0 || y >= c->opaque_y1) {
            if (fwrite(trans_row, 1, row_stride, f) != row_stride)
                ok = 0;
            continue;
        }
        const unsigned char *src_px = c->px + (size_t)y * (size_t)c->w;
        const unsigned char *src_op = c->opaque + (size_t)y * (size_t)c->w;
        for (int x = 0; x < c->w; ++x) {
            if (!src_op[x]) {
                row[(size_t)x * 3u + 0u] = PB_TRANSPARENT_B;
                row[(size_t)x * 3u + 1u] = PB_TRANSPARENT_G;
                row[(size_t)x * 3u + 2u] = PB_TRANSPARENT_R;
            } else {
                unsigned char g =
                    (unsigned char)(((unsigned int)src_px[x] + 8u) / 17u * 17u);
                row[(size_t)x * 3u + 0u] = g;
                row[(size_t)x * 3u + 1u] = g;
                row[(size_t)x * 3u + 2u] = g;
            }
        }
        if (fwrite(row, 1, row_stride, f) != row_stride)
            ok = 0;
    }
    free(trans_row);
    free(row);

    if (ok && fflush(f) != 0)
        ok = 0;
    if (ok)
        (void)fsync(fileno(f));
    if (fclose(f) != 0)
        ok = 0;
    if (!ok) {
        unlink(tmp);
        return -1;
    }
    if (rename(tmp, out_path) != 0) {
        unlink(tmp);
        return -1;
    }
    if (bytes_out)
        *bytes_out = total_bytes;
    return 0;
}

static int render_card_with_assets(const bs_lockscreen_card *card,
                                   const render_assets *assets,
                                   int width, int height,
                                   const char *out_path,
                                   size_t *bytes_out)
{
    if (!card || !assets || !out_path || !*out_path
        || width < MIN_SCREEN_DIM || height < MIN_SCREEN_DIM
        || width > MAX_SCREEN_DIM || height > MAX_SCREEN_DIM)
        return -1;

    size_t npix = (size_t)width * (size_t)height;
    canvas c;
    c.w = width;
    c.h = height;
    c.opaque_y0 = 0;
    c.opaque_y1 = 0;
    c.px = (unsigned char *)malloc(npix);
    c.opaque = (unsigned char *)calloc(1, npix); /* 0 = transparent #808040 */
    if (!c.px || !c.opaque) {
        free(c.px);
        free(c.opaque);
        return -1;
    }
    memset(c.px, 255, npix);

    const tt_font *f_bold = assets->bold.ok ? &assets->bold
                                            : (assets->reg.ok ? &assets->reg : NULL);
    const tt_font *f_reg = assets->reg.ok ? &assets->reg : f_bold;

    const double short_side = (double)(width < height ? width : height);
    const double s = short_side / 758.0;
    const int is_landscape = (width > height);

    const int card_w = (int)floor((double)width * (is_landscape ? 0.70 : 0.88) + 0.5);
    const int pad = (int)floor(26.0 * s + 0.5);
    const int col_gap = (int)floor(24.0 * s + 0.5);
    const int cov_w = (int)floor(144.0 * s + 0.5);
    const int cov_h = (int)floor(216.0 * s + 0.5);
    const int text_w = card_w - pad * 2 - cov_w - col_gap;

    const float title_px = (float)(27.0 * s);
    const float author_px = (float)(19.5 * s);
    const float prog_px = (float)(19.5 * s);
    const float stat_px = (float)(21.0 * s);

    const int title_lh = (int)floor(title_px * 1.24f + 0.5f);
    const int author_lh = (int)floor(author_px * 1.28f + 0.5f);
    const int prog_lh = (int)floor(prog_px * 1.24f + 0.5f);
    const int stat_lh = (int)floor(stat_px * 1.38f + 0.5f);

    const char *title_str = (card->title && *card->title) ? card->title : "Untitled";
    const char *author_str = (card->author && *card->author) ? card->author : "";

    char title_lines[3][256];
    int max_title_lines = is_landscape ? 2 : 3;
    int n_title = wrap_text(f_bold, title_px, title_str, text_w,
                            max_title_lines, title_lines);
    char author_lines[2][256];
    int n_author = author_str[0]
        ? wrap_text(f_reg, author_px, author_str, text_w, 2, author_lines)
        : 0;

    const int gap_title_author = (int)floor(6.0 * s + 0.5);
    const int gap_before_prog = (int)floor(11.0 * s + 0.5);
    const int gap_prog_bar = (int)floor(6.0 * s + 0.5);
    const int prog_bar_h = (int)floor(11.0 * s + 0.5);
    const int gap_after_prog = (int)floor(13.0 * s + 0.5);
    const int gap_stats = (int)floor(6.0 * s + 0.5);

    int text_h = n_title * title_lh;
    if (n_author > 0)
        text_h += gap_title_author + n_author * author_lh;
    text_h += gap_before_prog + prog_lh + gap_prog_bar + prog_bar_h
            + gap_after_prog + stat_lh * 3 + gap_stats * 2;

    const int inner_h = text_h > cov_h ? text_h : cov_h;
    const int card_h = inner_h + pad * 2;
    const int card_x = (width - card_w) / 2;
    /* Anchor card near the bottom edge with balanced padding (matching the
     * side margins), leaving the upper portion of the page visible beneath. */
    const int bottom_pad = (int)floor(46.0 * s + 0.5);
    int card_y = height - card_h - bottom_pad;
    if (card_y < 0)
        card_y = (height - card_h) / 2;
    if (card_y < 0)
        card_y = 0;

    const int border_thick = (int)floor(2.5 * s + 0.5);
    const int border_radius = (int)floor(14.0 * s + 0.5);

    /* Solid white card with crisp black rounded border; everything outside
     * stays exact PocketBook transparent #808040. */
    draw_opaque_rounded_card(&c, card_x, card_y, card_w, card_h, border_radius,
                             border_thick > 2 ? border_thick : 2, 0xFF, 0x00);

    /* Left column: small book cover centered vertically inside card. */
    const int cov_x = card_x + pad;
    const int cov_y = card_y + (card_h - cov_h) / 2;
    if (!draw_cover_bitmap(&c, assets->cover_px, assets->cover_w, assets->cover_h,
                           cov_x, cov_y, cov_w, cov_h))
        draw_cover_monogram(&c, f_bold, title_str, cov_x, cov_y, cov_w, cov_h);

    /* Right column: title, author, Overview-style progress bar, and bold stats. */
    const int tx = cov_x + cov_w + col_gap;
    int ty = card_y + (card_h - text_h) / 2;

    for (int i = 0; i < n_title; ++i) {
        draw_text_line(&c, f_bold, title_px, tx, ty, title_lines[i], 0x00);
        ty += title_lh;
    }
    if (n_author > 0) {
        ty += gap_title_author;
        for (int i = 0; i < n_author; ++i) {
            draw_text_line(&c, f_reg, author_px, tx, ty, author_lines[i], 0x33);
            ty += author_lh;
        }
    }

    const int pct = card->percent < 0 ? 0 : (card->percent > 100 ? 100 : card->percent);
    char prog_buf[48];
    snprintf(prog_buf, sizeof(prog_buf), "Progress: %d %%", pct);

    ty += gap_before_prog;
    draw_text_line(&c, f_bold, prog_px, tx, ty, prog_buf, 0x00);
    ty += prog_lh + gap_prog_bar;
    draw_progress_bar(&c, tx, ty, text_w, prog_bar_h > 6 ? prog_bar_h : 6, pct);
    ty += prog_bar_h + gap_after_prog;

    char today_buf[48];
    char read_buf[48];
    char left_buf[48];
    format_duration_hm(card->today_seconds, today_buf, sizeof(today_buf));
    format_duration_hm(card->total_seconds, read_buf, sizeof(read_buf));
    if (card->left_seconds > 0)
        format_duration_hm(card->left_seconds, left_buf, sizeof(left_buf));
    else
        snprintf(left_buf, sizeof(left_buf), "\xE2\x80\x94");

    const char *lbl_today = "Read Today";
    const char *lbl_read = "Time read";
    const char *lbl_left = "Time left";

    int today_vw = measure_text_width(f_bold, stat_px, today_buf, 0);
    int read_vw = measure_text_width(f_bold, stat_px, read_buf, 0);
    int left_vw = measure_text_width(f_bold, stat_px, left_buf, 0);

    draw_text_line(&c, f_bold, stat_px, tx, ty, lbl_today, 0x00);
    draw_text_line(&c, f_bold, stat_px, tx + text_w - today_vw, ty, today_buf, 0x00);
    ty += stat_lh + gap_stats;

    draw_text_line(&c, f_bold, stat_px, tx, ty, lbl_read, 0x00);
    draw_text_line(&c, f_bold, stat_px, tx + text_w - read_vw, ty, read_buf, 0x00);
    ty += stat_lh + gap_stats;

    draw_text_line(&c, f_bold, stat_px, tx, ty, lbl_left, 0x00);
    draw_text_line(&c, f_bold, stat_px, tx + text_w - left_vw, ty, left_buf, 0x00);

    int rc = write_bmp24_atomic(&c, out_path, bytes_out);
    free(c.px);
    free(c.opaque);
    return rc;
}

int bs_lockscreen_render_card_bmp(const bs_lockscreen_card *card,
                                  int width, int height,
                                  const char *out_path,
                                  size_t *bytes_out)
{
    if (!card || !out_path || !*out_path)
        return -1;
    render_assets assets;
    load_render_assets(&assets, card->cover_path);
    int rc = render_card_with_assets(card, &assets, width, height,
                                     out_path, bytes_out);
    free_render_assets(&assets);
    return rc;
}

static uint64_t fnv1a_bytes(uint64_t h, const void *data, size_t len)
{
    const unsigned char *p = (const unsigned char *)data;
    for (size_t i = 0; i < len; ++i) {
        h ^= (uint64_t)p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

/* Bump card layout revision whenever visual geometry or output policy changes
 * so upgrades refresh once and clean up any leftover landscape BMP. */
#define LOCKSCREEN_LAYOUT_REV 7u

static int64_t quantize_duration_sig(int64_t secs, int dash_when_zero)
{
    if (secs <= 0)
        return dash_when_zero ? -1 : 0;
    if (secs < 60)
        return 1; /* Matches "< 1m" bucket in format_duration_hm() */
    if (secs > INT64_MAX - 30)
        return (INT64_MAX / 60) + 1;
    return ((secs + 30) / 60) + 1;
}

static uint64_t compute_card_signature(const bs_lockscreen_card *card,
                                       int w, int h)
{
    uint64_t hval = 14695981039346656037ULL;
    uint32_t rev = LOCKSCREEN_LAYOUT_REV;
    int pct = card->percent < 0 ? 0 : (card->percent > 100 ? 100 : card->percent);
    int64_t today_sig = quantize_duration_sig(card->today_seconds, 0);
    int64_t read_sig = quantize_duration_sig(card->total_seconds, 0);
    int64_t left_sig = quantize_duration_sig(card->left_seconds, 1);
    hval = fnv1a_bytes(hval, &rev, sizeof(rev));
    hval = fnv1a_bytes(hval, &card->book_id, sizeof(card->book_id));
    hval = fnv1a_bytes(hval, &pct, sizeof(pct));
    hval = fnv1a_bytes(hval, &today_sig, sizeof(today_sig));
    hval = fnv1a_bytes(hval, &read_sig, sizeof(read_sig));
    hval = fnv1a_bytes(hval, &left_sig, sizeof(left_sig));
    hval = fnv1a_bytes(hval, &w, sizeof(w));
    hval = fnv1a_bytes(hval, &h, sizeof(h));
    if (card->title)
        hval = fnv1a_bytes(hval, card->title, strlen(card->title));
    if (card->author)
        hval = fnv1a_bytes(hval, card->author, strlen(card->author));
    if (card->cover_path && *card->cover_path) {
        hval = fnv1a_bytes(hval, card->cover_path, strlen(card->cover_path));
        struct stat st;
        if (stat(card->cover_path, &st) == 0) {
            hval = fnv1a_bytes(hval, &st.st_size, sizeof(st.st_size));
            hval = fnv1a_bytes(hval, &st.st_mtime, sizeof(st.st_mtime));
        }
    }
    return hval;
}

static int unload_managed_locked(lockscreen_cfg *cfg, int disable_feature)
{
    if (disable_feature)
        cfg->enabled = 0;
    cfg->managed = 0;
    cfg->has_sig = 0;
    cfg->last_sig = 0;
    int cfg_rc = write_cfg(cfg);

    char dir[512], port_path[560], land_path[560];
    if (build_lock_paths(dir, sizeof(dir), port_path, sizeof(port_path),
                         land_path, sizeof(land_path)) == 0) {
        sweep_stale_temps(dir);
        remove_or_restore(port_path);
        remove_or_restore(land_path);
    }

    bs_lockscreen_reset_cache();
    return cfg_rc;
}

int bs_lockscreen_sync(const char *stats_db, const char *explorer_db,
                       int force, int notify_taskmgr,
                       bs_lockscreen_result *result_out)
{
    if (result_out)
        memset(result_out, 0, sizeof(*result_out));

    int64_t now_boot = boottime_seconds();
    if (force < BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE
        && has_last_sig && last_sync_mono > 0
        && (now_boot - last_sync_mono) < LOCKSCREEN_MIN_THROTTLE_SEC)
        return 0;

    /* Serialize concurrent daemon + UI syncs so startup never double-renders. */
    int lock_fd = acquire_lockscreen_lock();

    lockscreen_cfg cfg;
    read_cfg(&cfg);
    if (!cfg.enabled) {
        release_lockscreen_lock(lock_fd);
        return 0;
    }

    char dir[512], port_path[560], land_path[560];
    if (build_lock_paths(dir, sizeof(dir), port_path, sizeof(port_path),
                         land_path, sizeof(land_path)) != 0) {
        release_lockscreen_lock(lock_fd);
        return -1;
    }

    bs_context *ctx = NULL;
    bs_error err;
    memset(&err, 0, sizeof(err));
    if (bs_context_open(&ctx, stats_db, explorer_db, &err) != 0) {
        release_lockscreen_lock(lock_fd);
        return -1;
    }

    bs_current_book top_book;
    memset(&top_book, 0, sizeof(top_book));
    int found = 0;
    int load_rc = bs_load_top_reading_book(ctx, &top_book, &found, &err);
    bs_context_close(ctx);
    if (load_rc != 0) {
        release_lockscreen_lock(lock_fd);
        return -1;
    }

    if (!found) {
        int cleared = 0;
        if (cfg.managed) {
            (void)unload_managed_locked(&cfg, 0);
            cleared = 1;
        }
        release_lockscreen_lock(lock_fd);
        if (cleared && notify_taskmgr)
            (void)notify_taskmgr_reload();
        return 0;
    }

    const bs_current_book *top = &top_book;
    const int64_t bsecs = top->book_seconds > 0 ? top->book_seconds : 0;
    const int64_t psecs = top->prior_seconds > 0 ? top->prior_seconds : 0;
    const int64_t total_secs =
        (psecs > INT64_MAX - bsecs) ? INT64_MAX : (bsecs + psecs);

    bs_lockscreen_card card;
    memset(&card, 0, sizeof(card));
    card.book_id = top->book_id;
    card.title = top->title;
    card.author = top->author;
    card.cover_path = top->cover_path;
    card.percent = top->percent;
    card.today_seconds = top->today_seconds > 0 ? top->today_seconds : 0;
    card.total_seconds = total_secs;
    card.left_seconds = top->left_seconds;

    int pw = 0, ph = 0;
    bs_lockscreen_detect_screen(&pw, &ph);
    uint64_t sig = compute_card_signature(&card, pw, ph);

    const int sig_matches_mem = (has_last_sig && sig == last_card_sig);
    const int sig_matches_cfg = (cfg.has_sig && sig == cfg.last_sig);
    if (force < BS_LOCKSCREEN_SYNC_FORCE_REDRAW
        && (sig_matches_mem || sig_matches_cfg)
        && access(port_path, F_OK) == 0) {
        has_last_sig = 1;
        last_card_sig = sig;
        last_sync_mono = now_boot;
        release_lockscreen_lock(lock_fd);
        return 0;
    }

    if (mkdir_p(dir) != 0) {
        release_lockscreen_lock(lock_fd);
        return -1;
    }

    sweep_stale_temps(dir);
    backup_if_unmanaged(port_path, cfg.managed);
    /* Portrait-only mode: clean up any landscape BMP left by an earlier build
     * (or restore any original user landscape backup if one existed). */
    if (cfg.managed && access(land_path, F_OK) == 0)
        remove_or_restore(land_path);

    int64_t t0 = mono_ms();
    render_assets assets;
    load_render_assets(&assets, card.cover_path);
    size_t port_bytes = 0;
    int rc1 = render_card_with_assets(&card, &assets, pw, ph, port_path, &port_bytes);
    free_render_assets(&assets);
    int render_ms = (int)(mono_ms() - t0);

    if (rc1 != 0) {
        release_lockscreen_lock(lock_fd);
        return -1;
    }

    cfg.managed = 1;
    cfg.screen_w = pw;
    cfg.screen_h = ph;
    cfg.has_sig = 1;
    cfg.last_sig = sig;
    (void)write_cfg(&cfg);

    has_last_sig = 1;
    last_card_sig = sig;
    last_sync_mono = now_boot;
    release_lockscreen_lock(lock_fd);

    int notified = notify_taskmgr ? notify_taskmgr_reload() : 0;
    if (result_out) {
        result_out->updated = 1;
        result_out->notified_taskmgr = notified;
        result_out->width = pw;
        result_out->height = ph;
        result_out->render_ms = render_ms;
        result_out->portrait_bytes = port_bytes;
    }
    return 0;
}

int bs_lockscreen_unload(int notify_taskmgr)
{
    int lock_fd = acquire_lockscreen_lock();
    lockscreen_cfg cfg;
    read_cfg(&cfg);
    int cfg_rc = unload_managed_locked(&cfg, 1);
    release_lockscreen_lock(lock_fd);
    if (notify_taskmgr)
        (void)notify_taskmgr_reload();
    return cfg_rc;
}

#ifdef BEYONDSTATS_FUZZ_HOOKS
void bs_fuzz_lockscreen_render(const unsigned char *data, size_t length)
{
    if (!data || length < 8)
        return;
    char title[64], author[64];
    size_t tlen = data[0] % 48;
    size_t alen = data[1] % 48;
    if (2 + tlen + alen > length)
        return;
    memcpy(title, data + 2, tlen);
    title[tlen] = '\0';
    memcpy(author, data + 2 + tlen, alen);
    author[alen] = '\0';

    char cov_buf[128];
    char bmp_buf[128];
    snprintf(cov_buf, sizeof(cov_buf), "/tmp/bs_fuzz_lock_cov_%ld.bin",
             (long)getpid());
    snprintf(bmp_buf, sizeof(bmp_buf), "/tmp/bs_fuzz_lock_%ld.bmp",
             (long)getpid());
    const char *cov_path = cov_buf;
    const unsigned char *cov = data + 2 + tlen + alen;
    size_t cov_len = length - (2 + tlen + alen);
    if (cov_len > 0) {
        FILE *f = fopen(cov_path, "wb");
        if (f) {
            (void)fwrite(cov, 1, cov_len, f);
            fclose(f);
        }
    } else {
        cov_path = "";
    }

    bs_lockscreen_card card;
    memset(&card, 0, sizeof(card));
    card.book_id = 1;
    card.title = title;
    card.author = author;
    card.cover_path = cov_path;
    card.percent = (int)(data[0] % 105) - 2;
    card.today_seconds = (int64_t)data[1] * 17;
    card.total_seconds = (int64_t)data[0] * 123;
    card.left_seconds = (data[1] & 1) ? (int64_t)data[1] * 211 : 0;

    (void)bs_lockscreen_render_card_bmp(&card, 320, 420, bmp_buf, NULL);
    unlink(bmp_buf);
    unlink(cov_buf);
}
#endif
