#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "updater.h"

#include "bs_validate.h"
#include "daemon.h"
#include "sqlite3.h"

#include <ctype.h>
#include <dlfcn.h>
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#ifndef BEYONDSTATS_INSTALL_ROOT
#define BEYONDSTATS_INSTALL_ROOT "/mnt/ext1"
#endif

#ifndef BEYONDSTATS_GITHUB_REPO
#define BEYONDSTATS_GITHUB_REPO "Lithexf/BeyondStats"
#endif

#define API_URL \
    "https://api.github.com/repos/" BEYONDSTATS_GITHUB_REPO "/releases/latest"

#define MAX_JSON_BYTES     (1024 * 1024)
#define MAX_LOG_BYTES      (256 * 1024)
#define CHECK_TIMEOUT_SECS 10

static const char *install_root(void)
{
    const char *root = getenv("BEYONDSTATS_INSTALL_ROOT");
    return root && *root ? root : BEYONDSTATS_INSTALL_ROOT;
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
    char stamp[32] = "0000-00-00 00:00:00";
    if (localtime_r(&now, &local) != NULL)
        strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &local);
    fprintf(file, "%s BeyondStats update-check: ", stamp);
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
    return value && bs_valid_release_name(value, strlen(value));
}

static int parse_positive_int(const char *p, int *out)
{
    if (!p || !isdigit((unsigned char)*p))
        return 0;
    int value = 0;
    while (*p) {
        if (!isdigit((unsigned char)*p))
            return 0;
        int digit = *p++ - '0';
        if (value > (INT_MAX - digit) / 10)
            return 0;
        value = value * 10 + digit;
    }
    if (value <= 0)
        return 0;
    if (out)
        *out = value;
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

/* Recognizes BeyondStats fork build numbers across all fork release styles:
 * - "f65", "f100"
 * - "beyondstats-f59", "beyondstats-f66"
 * - "v1.5.4-fork.54", "v1.5.6-fork.59" */
static int parse_fork_build_number(const char *value, int *num_out)
{
    if (!value || !*value)
        return 0;
    if ((value[0] == 'f' || value[0] == 'F')
        && parse_positive_int(value + 1, num_out))
        return 1;
    static const char prefix[] = "beyondstats-";
    if (strncmp(value, prefix, sizeof(prefix) - 1) == 0) {
        const char *rest = value + sizeof(prefix) - 1;
        if ((rest[0] == 'f' || rest[0] == 'F')
            && parse_positive_int(rest + 1, num_out))
            return 1;
    }
    int parts[3];
    const char *suffix = NULL;
    if (parse_version_parts(value, parts, &suffix) && suffix != NULL
        && strncmp(suffix, "fork.", 5) == 0
        && parse_positive_int(suffix + 5, num_out))
        return 1;
    return 0;
}

static int is_supported_release_tag(const char *value)
{
    int fork_num = 0;
    if (parse_fork_build_number(value, &fork_num))
        return 1;
    int parts[3];
    const char *suffix = NULL;
    return parse_version_parts(value, parts, &suffix) && suffix == NULL;
}

int bs_update_version_compare(const char *a, const char *b)
{
    int fa = 0, fb = 0;
    const int a_fork = parse_fork_build_number(a, &fa);
    const int b_fork = parse_fork_build_number(b, &fb);
    if (a_fork && b_fork)
        return (fa > fb) - (fa < fb);

    int va[3], vb[3];
    const char *sa = NULL;
    const char *sb = NULL;
    const int a_sem = parse_version_parts(a, va, &sa);
    const int b_sem = parse_version_parts(b, vb, &sb);
    /* Fork builds (f65, beyondstats-f66) supersede upstream v1.x releases,
     * while v2.0.0+ semver releases supersede f<N> fork builds. */
    if (a_fork != b_fork) {
        if (a_fork && b_sem)
            return vb[0] < 2 ? 1 : -1;
        if (b_fork && a_sem)
            return va[0] < 2 ? -1 : 1;
        return a_fork ? 1 : -1;
    }
    if (!a_sem || !b_sem) {
        if (a_sem != b_sem)
            return a_sem ? 1 : -1;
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

static int disabled_path(char out[1024])
{
    return snprintf(out, 1024, "%s/updates-disabled", STATS_DIR) < 1024;
}

static int ota_disabled_by_env(void)
{
    const char *value = getenv("BEYONDSTATS_OTA");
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

int bs_update_connect_prompt(void)
{
    if (bs_update_network_connected())
        return 1;
    int (*silent)(const char *) =
        (int (*)(const char *))symbol("NetConnectSilent");
    if (silent && silent(NULL) == 0)
        return 1;
    int (*connect2)(const char *, int) =
        (int (*)(const char *, int))symbol("NetConnect2");
    if (connect2 && connect2(NULL, 0) == 0)
        return 1;
    int (*connect1)(const char *) =
        (int (*)(const char *))symbol("NetConnect");
    if (connect1 && connect1(NULL) == 0)
        return 1;
    return 0;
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

static char *download_json_mem(bs_update_info *info, const char *url,
                               int timeout, size_t max_bytes)
{
    typedef void *(*quick3_fn)(const char *, int *, int, char *, char *, int *);
    typedef void *(*quick_fn)(const char *, int *, int);
    quick3_fn quick3 = (quick3_fn)symbol("QuickDownloadExt3");
    quick_fn quick = (quick_fn)symbol("QuickDownload");
    if (!quick3 && !quick) {
        fail(info, BS_UPDATE_ERR_UNSUPPORTED,
             "Firmware has no synchronous download function");
        return NULL;
    }

    int size = 0;
    int net_error = 0;
    void *data = quick3
        ? quick3(url, &size, timeout, NULL, NULL, &net_error)
        : quick(url, &size, timeout);
    if (!data || size <= 0 || (size_t)size > max_bytes) {
        free(data);
        fail(info, BS_UPDATE_ERR_DOWNLOAD,
             "Release check failed (%d)", net_error);
        return NULL;
    }
    char *json = malloc((size_t)size + 1);
    if (!json) {
        free(data);
        fail(info, BS_UPDATE_ERR_DOWNLOAD, "Out of memory");
        return NULL;
    }
    memcpy(json, data, (size_t)size);
    json[size] = '\0';
    free(data);
    update_log("fetched %d bytes from %s", size, url);
    return json;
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

int bs_update_parse_release(const char *json, bs_update_info *info)
{
    if (!info)
        return BS_UPDATE_ERR_RESPONSE;
    sqlite3 *db = NULL;
    sqlite3_stmt *statement = NULL;
    if (!json || sqlite3_open(":memory:", &db) != SQLITE_OK) {
        sqlite3_close(db);
        return fail(info, BS_UPDATE_ERR_RESPONSE,
                    "Could not parse release response");
    }

    const char *release_sql =
        "SELECT json_extract(?1,'$.tag_name'),"
        " json_type(?1,'$.draft'), json_type(?1,'$.prerelease')"
        " WHERE json_valid(?1)";
    int ok = sqlite3_prepare_v2(db, release_sql, -1, &statement, NULL) == SQLITE_OK;
    if (ok) {
        sqlite3_bind_text(statement, 1, json, -1, SQLITE_STATIC);
        ok = sqlite3_step(statement) == SQLITE_ROW
            && copy_column(info->latest_version, sizeof(info->latest_version),
                           statement, 0)
            && column_equals(statement, 1, "false")
            && column_equals(statement, 2, "false")
            && safe_name(info->latest_version)
            && is_supported_release_tag(info->latest_version);
    }
    sqlite3_finalize(statement);
    sqlite3_close(db);
    if (!ok) {
        info->latest_version[0] = '\0';
        return fail(info, BS_UPDATE_ERR_RESPONSE,
                    "Release response has no valid published tag");
    }
    return 0;
}

int bs_update_read_current(bs_update_info *info)
{
    if (!info)
        return BS_UPDATE_ERR_INSTALL;
    info->current_version[0] = '\0';
    char path[1024];
    if (!path_join(path, sizeof(path), install_root(),
                   "applications/beyondstats/current"))
        return fail(info, BS_UPDATE_ERR_INSTALL, "Current release path too long");
    FILE *file = fopen(path, "r");
    if (!file)
        return fail(info, BS_UPDATE_ERR_INSTALL, "Could not read current release");
    const int ok = fgets(info->current_version, sizeof(info->current_version), file)
        != NULL;
    fclose(file);
    info->current_version[strcspn(info->current_version, "\r\n")] = '\0';
    if (!ok || !safe_name(info->current_version)) {
        info->current_version[0] = '\0';
        return fail(info, BS_UPDATE_ERR_INSTALL, "Current release name is invalid");
    }
    return 0;
}

int bs_update_check(bs_update_info *info, int connect_mode)
{
    memset(info, 0, sizeof(*info));
    if (ota_disabled_by_env())
        return fail(info, BS_UPDATE_ERR_UNSUPPORTED,
                    "Update checks disabled by BEYONDSTATS_OTA=off");
    if (bs_update_read_current(info) != 0)
        return info->error;
    if (connect_mode != BS_UPDATE_CONNECT_NONE
        && !connect_network(info, connect_mode == BS_UPDATE_CONNECT_PROMPT))
        return info->error;

    char *json = download_json_mem(info, API_URL, CHECK_TIMEOUT_SECS,
                                   MAX_JSON_BYTES);
    if (!json)
        return info->error;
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
