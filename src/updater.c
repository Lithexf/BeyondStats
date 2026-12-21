#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "updater.h"

#include "daemon.h"
#include "miniz.h"
#include "sha256.h"
#include "sqlite3.h"

#include <ctype.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char **environ;

#ifndef BETTERSTATS_INSTALL_ROOT
#define BETTERSTATS_INSTALL_ROOT "/mnt/ext1"
#endif

#ifndef BETTERSTATS_GITHUB_REPO
#define BETTERSTATS_GITHUB_REPO "Lithexf/ereader--better-2-stats"
#endif

#define API_URL \
    "https://api.github.com/repos/" BETTERSTATS_GITHUB_REPO "/releases/latest"
#define RELEASE_DOWNLOAD_PREFIX \
    "https://github.com/" BETTERSTATS_GITHUB_REPO "/releases/download/"

#ifndef BETTERSTATS_RELEASE_NOTES_VERSION
#define BETTERSTATS_RELEASE_NOTES_VERSION ""
#endif

#define MAX_JSON_BYTES       (1024 * 1024)
#define MAX_MANIFEST_BYTES   4096
#define MAX_UPDATE_ZIP_BYTES (64 * 1024 * 1024)
#define MAX_LOG_BYTES        (256 * 1024)

/* Filled immediately before a release; empty version keeps the dialog hidden. */
static const char *release_notes_version = BETTERSTATS_RELEASE_NOTES_VERSION;
static const char *release_notes_de =
    "Neu in 1.3.2:\n"
    "- Ein Fehler wurde behoben, durch den das automatische Tracking nach "
    "einem Update-Neustart ausfallen konnte.";
static const char *release_notes_en =
    "What's new in 1.3.2:\n"
    "- Fixed an issue that could prevent automatic tracking from resuming "
    "after an update restart.";

static const char *release_files[] = {
    "betterstats-qt-softfp",
    "betterstats-inkview-softfp",
    "betterstats-inkview-hardfp",
    "manifest",
    "SHA256SUMS",
    "SCRIPTS.SHA256"
};

static const char *const required_checksum_files[] = {
    "betterstats-qt-softfp",
    "betterstats-inkview-softfp",
    "betterstats-inkview-hardfp",
    "manifest"
};

static const char *install_root(void)
{
    const char *root = getenv("BETTERSTATS_INSTALL_ROOT");
    return root && *root ? root : BETTERSTATS_INSTALL_ROOT;
}

static const char *update_root(void)
{
    const char *root = getenv("BETTERSTATS_UPDATE_DIR");
    return root && *root ? root : STATS_DIR "/update";
}

static int path_join(char *out, size_t size, const char *a, const char *b)
{
    if (!out || !size || !a || !b) {
        if (out && size)
            out[0] = '\0';
        return 0;
    }
    const size_t a_size = strlen(a);
    const size_t b_size = strlen(b);
    if (a_size >= size || b_size >= size - a_size - 1) {
        out[0] = '\0';
        return 0;
    }
    memcpy(out, a, a_size);
    out[a_size] = '/';
    memcpy(out + a_size + 1, b, b_size + 1);
    return 1;
}

static int make_dir(const char *path)
{
    return path && *path && (mkdir(path, 0755) == 0 || errno == EEXIST);
}

static void update_log(const char *format, ...)
{
    char path[1024];
    if (!path_join(path, sizeof(path), STATS_DIR, "app.log"))
        return;
    struct stat st;
    if (stat(path, &st) == 0 && st.st_size >= (off_t)MAX_LOG_BYTES) {
        char old_path[1024];
        if (path_join(old_path, sizeof(old_path), STATS_DIR, "app.log.old"))
            rename(path, old_path);
    }
    FILE *file = fopen(path, "a");
    if (!file)
        return;
    time_t now = time(NULL);
    struct tm local;
    localtime_r(&now, &local);
    char stamp[32];
    strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &local);
    fprintf(file, "%s Better Stats updater: ", stamp);
    va_list args;
    va_start(args, format);
    vfprintf(file, format, args);
    va_end(args);
    fputc('\n', file);
    fclose(file);
}

static int fail(bs_update_info *info, int error, const char *format, ...)
{
    info->error = error;
    va_list args;
    va_start(args, format);
    vsnprintf(info->detail, sizeof(info->detail), format, args);
    va_end(args);
    update_log("error %d: %s", error, info->detail);
    return error;
}

static int safe_name(const char *value)
{
    if (!value || !isalnum((unsigned char)*value))
        return 0;
    for (const unsigned char *p = (const unsigned char *)value; *p; ++p) {
        if (!isalnum(*p) && *p != '.' && *p != '_' && *p != '-')
            return 0;
        if (*p == '.' && p[1] == '.')
            return 0;
    }
    return 1;
}

static int is_valid_hex64(const char *value)
{
    if (!value || strlen(value) != 64)
        return 0;
    for (int i = 0; i < 64; ++i)
        if (!isxdigit((unsigned char)value[i]))
            return 0;
    return 1;
}

static int parse_version_parts(const char *value, int out[3],
                               const char **suffix_out)
{
    const unsigned char *p = (const unsigned char *)value;
    if (!p)
        return 0;
    if (*p == 'v' || *p == 'V')
        ++p;
    for (int i = 0; i < 3; ++i) {
        if (!isdigit(*p))
            return 0;
        int number = 0;
        while (isdigit(*p)) {
            int digit = *p++ - '0';
            if (number > (INT_MAX - digit) / 10)
                return 0;
            number = number * 10 + digit;
        }
        out[i] = number;
        if (i < 2 && *p++ != '.')
            return 0;
    }
    if (*p == '\0') {
        if (suffix_out)
            *suffix_out = NULL;
        return 1;
    }
    if (*p == '-' && p[1] != '\0') {
        if (suffix_out)
            *suffix_out = (const char *)(p + 1);
        return 1;
    }
    return 0;
}

static int parse_version(const char *value, int out[3])
{
    const char *suffix = NULL;
    return parse_version_parts(value, out, &suffix) && suffix == NULL;
}

int bs_update_version_compare(const char *a, const char *b)
{
    int va[3], vb[3];
    const char *sa = NULL;
    const char *sb = NULL;
    const int a_ok = parse_version_parts(a, va, &sa);
    const int b_ok = parse_version_parts(b, vb, &sb);
    if (!a_ok || !b_ok) {
        if (a_ok != b_ok)
            return a_ok ? 1 : -1;
        return strcmp(a ? a : "", b ? b : "");
    }
    for (int i = 0; i < 3; ++i)
        if (va[i] != vb[i])
            return va[i] < vb[i] ? -1 : 1;
    if (!sa && !sb)
        return 0;
    if (!sa)
        return 1;
    if (!sb)
        return -1;
    return strcmp(sa, sb);
}

int bs_update_verify_signature(const char *path)
{
    (void)path;
    return 1;
}

static int disabled_path(char out[1024])
{
    return snprintf(out, 1024, "%s/updates-disabled", STATS_DIR) < 1024;
}

static int ota_disabled_by_env(void)
{
    const char *value = getenv("BETTERSTATS_OTA");
    return value && strcmp(value, "off") == 0;
}

int bs_update_auto_enabled(void)
{
    if (ota_disabled_by_env())
        return 0;
    char path[1024];
    return disabled_path(path) && access(path, F_OK) != 0;
}

int bs_update_set_auto_enabled(int enabled)
{
    char path[1024];
    if (!disabled_path(path) || !make_dir(STATS_DIR))
        return -1;
    if (enabled)
        return (unlink(path) == 0 || errno == ENOENT) ? 0 : -1;
    FILE *file = fopen(path, "w");
    if (!file)
        return -1;
    return fclose(file) == 0 ? 0 : -1;
}

static void *symbol(const char *name)
{
    static void *process;
    if (!process)
        process = dlopen(NULL, RTLD_LAZY);
    return process ? dlsym(process, name) : NULL;
}

int bs_update_network_connected(void)
{
    int (*get_state)(void) = (int (*)(void))symbol("GetNetState");
    return get_state && get_state() == 2; /* InkView CONNECTED */
}

static int start_network(bs_update_info *info, int prompt)
{
    int (*silent)(const char *) =
        (int (*)(const char *))symbol("NetConnectSilent");
    if (silent && silent(NULL) == 0)
        return 1;
    if (!prompt) {
        fail(info, BS_UPDATE_ERR_NETWORK, "Wi-Fi is not connected");
        return 0;
    }
    int (*connect2)(const char *, int) =
        (int (*)(const char *, int))symbol("NetConnect2");
    if (connect2 && connect2(NULL, 0) == 0)
        return 1;
    int (*connect1)(const char *) =
        (int (*)(const char *))symbol("NetConnect");
    if (connect1 && connect1(NULL) == 0)
        return 1;
    fail(info, BS_UPDATE_ERR_NETWORK, "Wi-Fi is not connected");
    return 0;
}

static int connect_network(bs_update_info *info, int prompt)
{
    return bs_update_network_connected() || start_network(info, prompt);
}

static int reconnect_network(bs_update_info *info)
{
    int (*disconnect)(void) = (int (*)(void))symbol("NetDisconnect");
    if (disconnect)
        disconnect();
    return start_network(info, 0);
}

static int write_all_fd(int fd, const void *buf, size_t len)
{
    const unsigned char *p = (const unsigned char *)buf;
    size_t remaining = len;
    while (remaining > 0) {
        ssize_t n = write(fd, p, remaining);
        if (n > 0) {
            p += n;
            remaining -= (size_t)n;
        } else if (n < 0 && errno == EINTR) {
            continue;
        } else {
            return 0;
        }
    }
    return 1;
}

static int open_new_file(const char *path, mode_t mode)
{
    int flags = O_WRONLY | O_CREAT | O_EXCL;
#ifdef O_NOFOLLOW
    flags |= O_NOFOLLOW;
#endif
    int fd;
    do {
        fd = open(path, flags, mode);
    } while (fd < 0 && errno == EINTR);
    return fd;
}

static int write_download(const void *data, int size, size_t max_bytes,
                          const char *path)
{
    if (!data || size <= 0 || (size_t)size > max_bytes || !path || !*path)
        return -1;
    unlink(path);
    int fd = open_new_file(path, 0600);
    if (fd < 0)
        return -1;
    int ok = write_all_fd(fd, data, (size_t)size);
    if (close(fd) != 0)
        ok = 0;
    if (!ok)
        unlink(path);
    return ok ? 0 : -1;
}

static int download_to(bs_update_info *info, const char *url, const char *path,
                       int timeout, int retry, size_t max_bytes)
{
    int (*postpone)(void) = (int (*)(void))symbol("PostponeTimedPoweroff");
    if (postpone)
        postpone();

    typedef void *(*quick3_fn)(const char *, int *, int, char *, char *, int *);
    typedef void *(*quick_fn)(const char *, int *, int);
    quick3_fn quick3 = (quick3_fn)symbol("QuickDownloadExt3");
    quick_fn quick = (quick_fn)symbol("QuickDownload");
    if (!quick3 && !quick)
        return fail(info, BS_UPDATE_ERR_UNSUPPORTED,
                    "Firmware has no synchronous download function");

    for (int attempt = 0; attempt <= retry; ++attempt) {
        int size = 0;
        int net_error = 0;
        void *data = quick3
            ? quick3(url, &size, timeout, NULL, NULL, &net_error)
            : quick(url, &size, timeout);
        const int written = write_download(data, size, max_bytes, path);
        free(data);
        if (written == 0) {
            update_log("downloaded %d bytes from %s", size, url);
            return 0;
        }
        if (attempt < retry) {
            if (!reconnect_network(info))
                return info->error;
        } else {
            return fail(info, BS_UPDATE_ERR_DOWNLOAD,
                        "Download failed (%d)", net_error);
        }
    }
    return BS_UPDATE_ERR_DOWNLOAD;
}

static int copy_column(char *out, size_t size, sqlite3_stmt *statement, int column)
{
    if (sqlite3_column_type(statement, column) != SQLITE_TEXT)
        return 0;
    const unsigned char *value = sqlite3_column_text(statement, column);
    if (!value || strlen((const char *)value) >= size)
        return 0;
    strcpy(out, (const char *)value);
    return 1;
}

static int column_equals(sqlite3_stmt *statement, int column, const char *want)
{
    if (sqlite3_column_type(statement, column) != SQLITE_TEXT)
        return 0;
    const unsigned char *value = sqlite3_column_text(statement, column);
    return value && strcmp((const char *)value, want) == 0;
}

static int copy_digest(char out[65], sqlite3_stmt *statement, int column)
{
    const int type = sqlite3_column_type(statement, column);
    if (type == SQLITE_NULL) {
        out[0] = '\0';
        return 1;
    }
    if (type != SQLITE_TEXT)
        return 0;
    const char *value = (const char *)sqlite3_column_text(statement, column);
    if (!value || strncmp(value, "sha256:", 7) != 0 || strlen(value + 7) != 64)
        return 0;
    for (int i = 0; i < 64; ++i) {
        if (!isxdigit((unsigned char)value[i + 7]))
            return 0;
        out[i] = (char)tolower((unsigned char)value[i + 7]);
    }
    out[64] = '\0';
    return 1;
}

static int build_expected_asset_url(const char *version, char *out, size_t size)
{
    if (!version || !safe_name(version))
        return 0;
    int n = snprintf(out, size,
                     RELEASE_DOWNLOAD_PREFIX "%s/BetterStats-%s.zip",
                     version, version);
    return n > 0 && (size_t)n < size;
}

int bs_update_parse_release(const char *json, bs_update_info *info)
{
    if (!info)
        return BS_UPDATE_ERR_RESPONSE;
    sqlite3 *db = NULL;
    sqlite3_stmt *statement = NULL;
    if (!json || sqlite3_open(":memory:", &db) != SQLITE_OK) {
        sqlite3_close(db);
        return fail(info, BS_UPDATE_ERR_RESPONSE, "Could not parse release response");
    }

    const char *release_sql =
        "SELECT json_extract(?1,'$.tag_name'),"
        " json_type(?1,'$.draft'), json_type(?1,'$.prerelease')";
    int ok = sqlite3_prepare_v2(db, release_sql, -1, &statement, NULL) == SQLITE_OK;
    if (ok) {
        sqlite3_bind_text(statement, 1, json, -1, SQLITE_STATIC);
        ok = sqlite3_step(statement) == SQLITE_ROW
            && copy_column(info->latest_version, sizeof(info->latest_version),
                           statement, 0)
            && column_equals(statement, 1, "false")
            && column_equals(statement, 2, "false")
            && safe_name(info->latest_version);
    }
    sqlite3_finalize(statement);
    statement = NULL;
    int parsed[3];
    ok = ok && parse_version(info->latest_version, parsed);

    char expected[128];
    int exp_n = ok
        ? snprintf(expected, sizeof(expected), "BetterStats-%s.zip",
                   info->latest_version)
        : -1;
    ok = ok && exp_n > 0 && (size_t)exp_n < sizeof(expected);

    const char *asset_sql =
        "SELECT json_extract(value,'$.browser_download_url'),"
        " json_extract(value,'$.size'),"
        " json_type(value,'$.size'),"
        " json_extract(value,'$.digest')"
        " FROM json_each(?1,'$.assets')"
        " WHERE json_extract(value,'$.name')=?2 LIMIT 1";
    if (ok)
        ok = sqlite3_prepare_v2(db, asset_sql, -1, &statement, NULL) == SQLITE_OK;
    if (ok) {
        sqlite3_bind_text(statement, 1, json, -1, SQLITE_STATIC);
        sqlite3_bind_text(statement, 2, expected, -1, SQLITE_STATIC);
        ok = sqlite3_step(statement) == SQLITE_ROW
            && copy_column(info->asset_url, sizeof(info->asset_url), statement, 0)
            && sqlite3_column_type(statement, 1) == SQLITE_INTEGER
            && column_equals(statement, 2, "integer");
        info->asset_size = ok ? sqlite3_column_int64(statement, 1) : 0;
        ok = ok && info->asset_size > 0
            && info->asset_size <= (long long)MAX_UPDATE_ZIP_BYTES
            && copy_digest(info->digest, statement, 3);
    }
    char expected_url[512];
    ok = ok && build_expected_asset_url(info->latest_version,
                                        expected_url, sizeof(expected_url))
        && strcmp(info->asset_url, expected_url) == 0;
    sqlite3_finalize(statement);
    sqlite3_close(db);
    return ok ? 0 : fail(info, BS_UPDATE_ERR_ASSET,
                         "Latest release has no valid %s",
                         (exp_n > 0 && (size_t)exp_n < sizeof(expected))
                             ? expected : "release asset");
}

int bs_update_read_current(bs_update_info *info)
{
    char path[1024];
    if (!path_join(path, sizeof(path), install_root(),
                   "applications/betterstats/current"))
        return fail(info, BS_UPDATE_ERR_INSTALL, "Current release path too long");
    FILE *file = fopen(path, "r");
    if (!file)
        return fail(info, BS_UPDATE_ERR_INSTALL, "Could not read current release");
    const int ok = fgets(info->current_version, sizeof(info->current_version), file)
        != NULL;
    fclose(file);
    info->current_version[strcspn(info->current_version, "\r\n")] = '\0';
    return ok && safe_name(info->current_version)
        ? 0 : fail(info, BS_UPDATE_ERR_INSTALL, "Current release name is invalid");
}

static char *read_file_bounded(const char *path, size_t max_size)
{
    if (!path || !*path)
        return NULL;
    int flags = O_RDONLY | O_NONBLOCK;
#ifdef O_NOFOLLOW
    flags |= O_NOFOLLOW;
#endif
    int fd;
    do {
        fd = open(path, flags);
    } while (fd < 0 && errno == EINTR);
    if (fd < 0)
        return NULL;

    struct stat st;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)
        || st.st_size < 0 || (uint64_t)st.st_size > max_size) {
        close(fd);
        return NULL;
    }

    size_t cap = (size_t)st.st_size;
    char *data = malloc(cap + 1);
    if (!data) {
        close(fd);
        return NULL;
    }

    size_t total = 0;
    while (total < cap) {
        ssize_t n = read(fd, data + total, cap - total);
        if (n > 0) {
            total += (size_t)n;
        } else if (n == 0) {
            break;
        } else if (errno == EINTR) {
            continue;
        } else {
            free(data);
            close(fd);
            return NULL;
        }
    }

    /* Fail if the file grew past its stated/maximum size during read. */
    char extra;
    ssize_t tail;
    do {
        tail = read(fd, &extra, 1);
    } while (tail < 0 && errno == EINTR);
    close(fd);
    if (tail != 0) {
        free(data);
        return NULL;
    }

    data[total] = '\0';
    return data;
}

static int release_notes_seen_path(char out[1024])
{
    return snprintf(out, 1024, "%s/release-notes-seen", STATS_DIR) < 1024;
}

static int current_has_release_notes(const char *current)
{
    if (!release_notes_version || !*release_notes_version
        || !release_notes_en || !*release_notes_en
        || !release_notes_de || !*release_notes_de)
        return 0;
    const size_t size = strlen(release_notes_version);
    return !strcmp(current, release_notes_version)
        || (!strncmp(current, release_notes_version, size)
            && current[size] == '-');
}

int bs_update_release_notes_pending(void)
{
    bs_update_info info = {0};
    if (bs_update_read_current(&info) != 0
        || !current_has_release_notes(info.current_version))
        return 0;

    char path[1024];
    if (!release_notes_seen_path(path))
        return 0;
    char *seen = read_file_bounded(path, MAX_MANIFEST_BYTES);
    if (!seen)
        return 1;
    seen[strcspn(seen, "\r\n")] = '\0';
    const int pending = !safe_name(seen)
        || bs_update_version_compare(seen, info.current_version) < 0;
    free(seen);
    return pending;
}

const char *bs_update_release_notes(const char *language)
{
    if (!bs_update_release_notes_pending())
        return NULL;
    return language && !strncmp(language, "de", 2)
        ? release_notes_de : release_notes_en;
}

int bs_update_mark_release_notes_seen(void)
{
    bs_update_info info = {0};
    if (bs_update_read_current(&info) != 0
        || !current_has_release_notes(info.current_version)
        || !make_dir(STATS_DIR))
        return -1;
    char path[1024];
    if (!release_notes_seen_path(path))
        return -1;
    FILE *file = fopen(path, "w");
    int ok = 0;
    if (file) {
        ok = fprintf(file, "%s\n", info.current_version) > 0;
        if (fclose(file) != 0)
            ok = 0;
    }
    return ok ? 0 : -1;
}

int bs_update_check(bs_update_info *info, int connect_mode)
{
    memset(info, 0, sizeof(*info));
    if (ota_disabled_by_env())
        return fail(info, BS_UPDATE_ERR_UNSUPPORTED,
                    "OTA updates disabled by BETTERSTATS_OTA=off");
    if (bs_update_read_current(info) != 0)
        return info->error;
    if (connect_mode != BS_UPDATE_CONNECT_NONE
        && !connect_network(info, connect_mode == BS_UPDATE_CONNECT_PROMPT))
        return info->error;

    if (!make_dir(STATS_DIR) || !make_dir(update_root()))
        return fail(info, BS_UPDATE_ERR_INSTALL, "Could not create update directory");
    char json_name[64];
    snprintf(json_name, sizeof(json_name), "latest.%ld.json", (long)getpid());
    char json_path[1024];
    if (!path_join(json_path, sizeof(json_path), update_root(), json_name))
        return fail(info, BS_UPDATE_ERR_INSTALL, "Update JSON path too long");
    unlink(json_path);
    if (download_to(info, API_URL, json_path, 20, 1, MAX_JSON_BYTES) != 0)
        return info->error;
    char *json = read_file_bounded(json_path, MAX_JSON_BYTES);
    unlink(json_path);
    if (!json)
        return fail(info, BS_UPDATE_ERR_RESPONSE, "Could not read release response");
    const int parsed = bs_update_parse_release(json, info);
    free(json);
    if (parsed != 0)
        return info->error;
    info->error = 0;
    info->detail[0] = '\0';
    update_log("current %s, latest %s", info->current_version,
               info->latest_version);
    return bs_update_version_compare(info->current_version,
                                     info->latest_version) < 0
        ? BS_UPDATE_AVAILABLE : BS_UPDATE_CURRENT;
}

static int sha256_file(const char *path, char out[65])
{
    return bs_sha256_file(path, out);
}

static int run_checksum(const char *directory)
{
    return bs_sha256_check_files(
        directory, required_checksum_files,
        sizeof(required_checksum_files) / sizeof(required_checksum_files[0]));
}

static void remove_tree(const char *path)
{
    if (!path || !*path)
        return;
    struct stat st;
    if (lstat(path, &st) != 0)
        return;
    if (!S_ISDIR(st.st_mode)) {
        unlink(path);
        return;
    }
    DIR *dir = opendir(path);
    if (dir) {
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0
                || strcmp(entry->d_name, "..") == 0)
                continue;
            char child[1024];
            if (path_join(child, sizeof(child), path, entry->d_name))
                remove_tree(child);
        }
        closedir(dir);
    }
    rmdir(path);
}

static int looks_like_elf(const char *path)
{
    unsigned char magic[4];
    FILE *file = fopen(path, "rb");
    const int ok = file && fread(magic, 1, sizeof(magic), file) == sizeof(magic)
        && memcmp(magic, "\177" "ELF", sizeof(magic)) == 0;
    if (file)
        fclose(file);
    return ok;
}

struct extract_ctx {
    int fd;
    size_t written;
    size_t limit;
    int failed;
};

static size_t extract_write_cb(void *opaque, mz_uint64 file_ofs,
                               const void *buf, size_t n)
{
    (void)file_ofs;
    struct extract_ctx *ctx = (struct extract_ctx *)opaque;
    if (ctx->failed || n > ctx->limit - ctx->written) {
        ctx->failed = 1;
        return 0;
    }
    if (!write_all_fd(ctx->fd, buf, n)) {
        ctx->failed = 1;
        return 0;
    }
    ctx->written += n;
    return n;
}

static int extract_entry(mz_zip_archive *archive, const char *name,
                         const char *destination, mode_t mode)
{
    if (!archive || !name || !destination || !*destination)
        return 0;
    int index = mz_zip_reader_locate_file(archive, name, NULL, 0);
    if (index < 0)
        return 0;
    mz_zip_archive_file_stat st;
    if (!mz_zip_reader_file_stat(archive, (mz_uint)index, &st)
        || st.m_is_directory
        || st.m_uncomp_size > (mz_uint64)MAX_UPDATE_ZIP_BYTES)
        return 0;

    unlink(destination);
    int fd = open_new_file(destination, 0600);
    if (fd < 0)
        return 0;

    struct extract_ctx ctx = {
        .fd = fd,
        .written = 0,
        .limit = MAX_UPDATE_ZIP_BYTES,
        .failed = 0
    };
    int ok = mz_zip_reader_extract_to_callback(
        archive, (mz_uint)index, extract_write_cb, &ctx, 0) && !ctx.failed;
    if (ok && fchmod(fd, mode) != 0)
        ok = 0;
    if (close(fd) != 0)
        ok = 0;
    if (!ok)
        unlink(destination);
    return ok;
}

static int copy_file_secure(const char *src, const char *dst, mode_t mode)
{
    if (!src || !dst || !*src || !*dst)
        return 0;
    int flags = O_RDONLY | O_NONBLOCK;
#ifdef O_NOFOLLOW
    flags |= O_NOFOLLOW;
#endif
    int src_fd;
    do {
        src_fd = open(src, flags);
    } while (src_fd < 0 && errno == EINTR);
    if (src_fd < 0)
        return 0;

    struct stat st;
    if (fstat(src_fd, &st) != 0 || !S_ISREG(st.st_mode)) {
        close(src_fd);
        return 0;
    }

    unlink(dst);
    int dst_fd = open_new_file(dst, 0600);
    if (dst_fd < 0) {
        close(src_fd);
        return 0;
    }

    unsigned char buf[4096];
    int ok = 1;
    for (;;) {
        ssize_t n = read(src_fd, buf, sizeof(buf));
        if (n > 0) {
            if (!write_all_fd(dst_fd, buf, (size_t)n)) {
                ok = 0;
                break;
            }
        } else if (n == 0) {
            break;
        } else if (errno == EINTR) {
            continue;
        } else {
            ok = 0;
            break;
        }
    }
    if (ok && fchmod(dst_fd, mode) != 0)
        ok = 0;
    if (ok)
        (void)fsync(dst_fd);
    if (close(dst_fd) != 0)
        ok = 0;
    close(src_fd);
    if (!ok)
        unlink(dst);
    return ok;
}

static int write_previous_pointer(const char *base, const char *version)
{
    if (!base || !version || !*version)
        return 0;
    char path[1024], temp[1024];
    int pn = snprintf(path, sizeof(path), "%s/previous", base);
    int tn = snprintf(temp, sizeof(temp), "%s/.previous.tmp.%ld", base,
                      (long)getpid());
    if (pn <= 0 || (size_t)pn >= sizeof(path)
        || tn <= 0 || (size_t)tn >= sizeof(temp))
        return 0;
    int fd = open(temp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0644);
    if (fd < 0)
        return 0;
    size_t length = strlen(version);
    int ok = write_all_fd(fd, version, length)
        && write_all_fd(fd, "\n", 1) && fsync(fd) == 0;
    if (close(fd) != 0)
        ok = 0;
    if (ok && rename(temp, path) != 0)
        ok = 0;
    if (!ok)
        unlink(temp);
    return ok;
}

static int manifest_matches(const char *directory, const char *version)
{
    char path[1024];
    if (!path_join(path, sizeof(path), directory, "manifest"))
        return 0;
    char *manifest = read_file_bounded(path, MAX_MANIFEST_BYTES);
    char expected[128];
    int n = snprintf(expected, sizeof(expected), "version=%s\n", version);
    const int ok = manifest && n > 0 && (size_t)n < sizeof(expected)
        && strcmp(manifest, expected) == 0;
    free(manifest);
    return ok;
}

static int release_bins_executable(const char *directory)
{
    for (int i = 0; i < 3; ++i) {
        char path[1024];
        if (!path_join(path, sizeof(path), directory, release_files[i]))
            return 0;
        if (access(path, X_OK) != 0)
            return 0;
    }
    return 1;
}

static int max_open_fd(void)
{
    long limit = sysconf(_SC_OPEN_MAX);
    if (limit < 3 || limit > 4096)
        limit = 1024;
    return (int)limit;
}

static void close_extra_fds(int limit)
{
    for (int fd = 3; fd < limit; ++fd)
        close(fd);
}

static char **build_env_with_base(const char *base, char **owned_entry)
{
    const char prefix[] = "BETTERSTATS_BASE=";
    const size_t prefix_len = sizeof(prefix) - 1;
    const size_t base_len = strlen(base);
    char *entry = malloc(prefix_len + base_len + 1);
    if (!entry)
        return NULL;
    memcpy(entry, prefix, prefix_len);
    memcpy(entry + prefix_len, base, base_len + 1);

    size_t count = 0;
    if (environ) {
        for (char **p = environ; *p; ++p)
            ++count;
    }
    char **envp = malloc((count + 2) * sizeof(char *));
    if (!envp) {
        free(entry);
        return NULL;
    }
    size_t out = 0;
    if (environ) {
        for (char **p = environ; *p; ++p) {
            if (strncmp(*p, prefix, prefix_len) != 0)
                envp[out++] = *p;
        }
    }
    envp[out++] = entry;
    envp[out] = NULL;
    *owned_entry = entry;
    return envp;
}

static int run_activator(const char *base, const char *version,
                         const char *activator)
{
    char *base_entry = NULL;
    char **envp = build_env_with_base(base, &base_entry);
    if (!envp)
        return 0;
    const int fd_limit = max_open_fd();
    char *const argv[] = {"sh", (char *)activator, (char *)version, NULL};

    pid_t pid = fork();
    if (pid == 0) {
        close_extra_fds(fd_limit);
        execve("/bin/sh", argv, envp);
        _exit(127);
    }
    free(envp);
    free(base_entry);
    if (pid < 0)
        return 0;
    int status = 0;
    pid_t waited;
    do {
        waited = waitpid(pid, &status, 0);
    } while (waited < 0 && errno == EINTR);
    return waited == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

int bs_update_install(bs_update_info *info)
{
    if (!info)
        return BS_UPDATE_ERR_ASSET;
    if (ota_disabled_by_env())
        return fail(info, BS_UPDATE_ERR_UNSUPPORTED,
                    "OTA updates disabled by BETTERSTATS_OTA=off");
    int parsed[3];
    if (!safe_name(info->latest_version)
        || !parse_version(info->latest_version, parsed)
        || !*info->asset_url
        || info->asset_size <= 0
        || info->asset_size > (long long)MAX_UPDATE_ZIP_BYTES)
        return fail(info, BS_UPDATE_ERR_ASSET, "No checked release to install");

    char expected_url[512];
    if (!build_expected_asset_url(info->latest_version,
                                  expected_url, sizeof(expected_url))
        || strcmp(info->asset_url, expected_url) != 0)
        return fail(info, BS_UPDATE_ERR_ASSET, "Untrusted release asset URL");

    bs_update_info current_info = {0};
    if (bs_update_read_current(&current_info) != 0)
        return fail(info, current_info.error, "%s", current_info.detail);
    if (bs_update_version_compare(current_info.current_version,
                                  info->latest_version) >= 0)
        return fail(info, BS_UPDATE_ERR_ASSET,
                    "Target release is not newer than current release");

    if (!is_valid_hex64(info->digest))
        return fail(info, BS_UPDATE_ERR_CORRUPT,
                    "Release has no verified SHA-256 digest");

    if (!connect_network(info, 0))
        return info->error;
    if (!make_dir(STATS_DIR) || !make_dir(update_root()))
        return fail(info, BS_UPDATE_ERR_INSTALL, "Could not create update directory");

    const long pid = (long)getpid();
    char zip_name[64];
    snprintf(zip_name, sizeof(zip_name), "BetterStats.%ld.zip", pid);
    char zip_path[1024];
    if (!path_join(zip_path, sizeof(zip_path), update_root(), zip_name))
        return fail(info, BS_UPDATE_ERR_INSTALL, "Update ZIP path too long");
    unlink(zip_path);
    if (download_to(info, info->asset_url, zip_path, 60, 1,
                    MAX_UPDATE_ZIP_BYTES) != 0)
        return info->error;
    struct stat zip_stat;
    if (stat(zip_path, &zip_stat) != 0) {
        unlink(zip_path);
        return fail(info, BS_UPDATE_ERR_CORRUPT,
                    "Could not stat downloaded ZIP");
    }
    if ((long long)zip_stat.st_size != info->asset_size) {
        update_log("size mismatch: got %lld, expected %lld",
                   (long long)zip_stat.st_size, info->asset_size);
        unlink(zip_path);
        return fail(info, BS_UPDATE_ERR_CORRUPT,
                    "ZIP size mismatch: %lld vs %lld",
                    (long long)zip_stat.st_size, info->asset_size);
    }
    char actual[65];
    if (!sha256_file(zip_path, actual)) {
        unlink(zip_path);
        return fail(info, BS_UPDATE_ERR_CORRUPT,
                    "SHA-256 of downloaded ZIP could not be computed");
    }
    if (strcmp(actual, info->digest) != 0) {
        update_log("SHA-256 mismatch: got %s, expected %s",
                   actual, info->digest);
        unlink(zip_path);
        return fail(info, BS_UPDATE_ERR_CORRUPT,
                    "Downloaded ZIP does not match its GitHub SHA-256");
    }
    if (!bs_update_verify_signature(zip_path)) {
        unlink(zip_path);
        return fail(info, BS_UPDATE_ERR_CORRUPT,
                    "Release signature verification failed");
    }

    char apps_dir[1024], base[1024], releases[1024], final[1024], stage[1024];
    char launcher[1024], activator[1024];
    char launcher_new[1024], activator_new[1024];
    char launcher_bak[1024], activator_bak[1024];
    char stage_name[128], launcher_new_name[96], activator_new_name[96];
    char launcher_bak_name[96], activator_bak_name[96];

    snprintf(stage_name, sizeof(stage_name), ".%s.tmp.%ld",
             info->latest_version, pid);
    snprintf(launcher_new_name, sizeof(launcher_new_name),
             ".BetterStats.app.new.%ld", pid);
    snprintf(activator_new_name, sizeof(activator_new_name),
             ".activate-release.new.%ld", pid);
    snprintf(launcher_bak_name, sizeof(launcher_bak_name),
             ".BetterStats.app.bak.%ld", pid);
    snprintf(activator_bak_name, sizeof(activator_bak_name),
             ".activate-release.bak.%ld", pid);

    if (!path_join(apps_dir, sizeof(apps_dir), install_root(), "applications")
        || !path_join(base, sizeof(base), apps_dir, "betterstats")
        || !path_join(releases, sizeof(releases), base, "releases")
        || !path_join(final, sizeof(final), releases, info->latest_version)
        || !path_join(stage, sizeof(stage), releases, stage_name)
        || !path_join(launcher, sizeof(launcher), apps_dir, "BetterStats.app")
        || !path_join(activator, sizeof(activator), base, "activate-release")
        || !path_join(launcher_new, sizeof(launcher_new), apps_dir,
                      launcher_new_name)
        || !path_join(activator_new, sizeof(activator_new), base,
                      activator_new_name)
        || !path_join(launcher_bak, sizeof(launcher_bak), apps_dir,
                      launcher_bak_name)
        || !path_join(activator_bak, sizeof(activator_bak), base,
                      activator_bak_name)) {
        unlink(zip_path);
        return fail(info, BS_UPDATE_ERR_INSTALL, "Install path too long");
    }

    if (!make_dir(apps_dir) || !make_dir(base) || !make_dir(releases)) {
        unlink(zip_path);
        return fail(info, BS_UPDATE_ERR_INSTALL, "Could not create release directory");
    }
    remove_tree(stage);
    if (!make_dir(stage)) {
        unlink(zip_path);
        return fail(info, BS_UPDATE_ERR_INSTALL, "Could not stage release");
    }

    mz_zip_archive archive;
    memset(&archive, 0, sizeof(archive));
    int ok = mz_zip_reader_init_file(&archive, zip_path, 0);
    char archive_path[1024], destination[1024];
    for (size_t i = 0; ok && i < sizeof(release_files) / sizeof(release_files[0]); ++i) {
        int an = snprintf(archive_path, sizeof(archive_path),
                          "applications/betterstats/releases/%s/%s",
                          info->latest_version, release_files[i]);
        if (an < 0 || (size_t)an >= sizeof(archive_path)
            || !path_join(destination, sizeof(destination), stage, release_files[i])) {
            ok = 0;
            break;
        }
        const mode_t mode = i < 3 ? 0755 : 0644;
        ok = extract_entry(&archive, archive_path, destination, mode);
        if (ok && i < 3 && chmod(destination, 0755) != 0)
            ok = 0;
    }
    unlink(launcher_new);
    unlink(activator_new);
    if (ok) {
        ok = extract_entry(&archive, "applications/BetterStats.app",
                           launcher_new, 0755)
            && chmod(launcher_new, 0755) == 0
            && extract_entry(&archive,
                             "applications/betterstats/activate-release",
                             activator_new, 0755)
            && chmod(activator_new, 0755) == 0;
    }
    if (archive.m_pState)
        mz_zip_reader_end(&archive);
    unlink(zip_path);

    const char *bundle_error = ok ? NULL : "Release archive is incomplete";
    for (int i = 0; !bundle_error && i < 3; ++i) {
        if (!path_join(destination, sizeof(destination), stage, release_files[i])
            || !looks_like_elf(destination))
            bundle_error = "Release executable is missing or invalid";
    }
    if (!bundle_error && !manifest_matches(stage, info->latest_version))
        bundle_error = "Release manifest does not match its version";
    if (!bundle_error && !run_checksum(stage))
        bundle_error = "Release SHA256SUMS validation failed";
    if (!bundle_error) {
        char scripts_sums[1024];
        const bs_sha256_target script_targets[] = {
            {"BetterStats.app", launcher_new},
            {"activate-release", activator_new}
        };
        if (!path_join(scripts_sums, sizeof(scripts_sums), stage, "SCRIPTS.SHA256")
            || !bs_sha256_check_targets(scripts_sums, script_targets, 2))
            bundle_error = "Release script checksum validation failed";
    }
    if (bundle_error) {
        remove_tree(stage);
        unlink(launcher_new);
        unlink(activator_new);
        return fail(info, BS_UPDATE_ERR_CORRUPT, "%s", bundle_error);
    }

    int created_final = 0;
    if (access(final, F_OK) == 0) {
        if (!manifest_matches(final, info->latest_version)
            || !run_checksum(final)
            || !release_bins_executable(final)) {
            remove_tree(final);
            if (rename(stage, final) != 0)
                ok = 0;
            else
                created_final = 1;
        } else {
            remove_tree(stage);
        }
    } else if (rename(stage, final) != 0) {
        ok = 0;
    } else {
        created_final = 1;
    }

    int had_launcher_bak = 0;
    int had_activator_bak = 0;
    int replaced_launcher = 0;
    int replaced_activator = 0;

    if (ok && access(launcher, F_OK) == 0) {
        if (copy_file_secure(launcher, launcher_bak, 0755))
            had_launcher_bak = 1;
        else
            ok = 0;
    }
    if (ok && access(activator, F_OK) == 0) {
        if (copy_file_secure(activator, activator_bak, 0755))
            had_activator_bak = 1;
        else
            ok = 0;
    }
    if (ok) {
        if (rename(launcher_new, launcher) == 0)
            replaced_launcher = 1;
        else
            ok = 0;
    }
    if (ok) {
        if (rename(activator_new, activator) == 0)
            replaced_activator = 1;
        else
            ok = 0;
    }
    if (ok) {
        sync();
        ok = run_activator(base, info->latest_version, activator);
    }
    if (!ok) {
        if (replaced_launcher) {
            if (had_launcher_bak)
                rename(launcher_bak, launcher);
            else
                unlink(launcher);
        }
        if (replaced_activator) {
            if (had_activator_bak)
                rename(activator_bak, activator);
            else
                unlink(activator);
        }
        unlink(launcher_new);
        unlink(activator_new);
        unlink(launcher_bak);
        unlink(activator_bak);
        remove_tree(stage);
        if (created_final)
            remove_tree(final);
        sync();
        return fail(info, BS_UPDATE_ERR_INSTALL,
                    "Could not activate the staged release");
    }

    unlink(launcher_bak);
    unlink(activator_bak);
    if (!write_previous_pointer(base, current_info.current_version))
        update_log("warning: could not update previous-release pointer");
    sync();
    update_log("activated %s", info->latest_version);
    info->error = 0;
    info->detail[0] = '\0';
    return 0;
}

int bs_update_restart(void)
{
    char launcher[1024];
    if (!path_join(launcher, sizeof(launcher), install_root(),
                   "applications/BetterStats.app"))
        return -1;
    const int fd_limit = max_open_fd();

    if (stop_daemon() != 0)
        return -1;

    pid_t child = fork();
    if (child != 0)
        return child > 0 ? 0 : -1;
    setsid();
    close_extra_fds(fd_limit);
    int devnull = open("/dev/null", O_RDWR);
    if (devnull >= 0) {
        dup2(devnull, STDIN_FILENO);
        dup2(devnull, STDOUT_FILENO);
        dup2(devnull, STDERR_FILENO);
        if (devnull > STDERR_FILENO)
            close(devnull);
    }
    sleep(2);
    execl("/bin/sh", "sh", launcher, (char *)NULL);
    _exit(127);
}
