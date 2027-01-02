#include "app_icons.h"
#include "app_icons_data.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define MAX_VIEW_JSON (4u * 1024u * 1024u)

static int join_path(char *out, size_t size, const char *root,
                     const char *relative)
{
    int n = snprintf(out, size, "%s/%s", root, relative);
    return n > 0 && (size_t)n < size ? 0 : -1;
}

static int make_dirs(const char *path)
{
    char tmp[PATH_MAX];
    size_t length = strlen(path);
    if (length == 0 || length >= sizeof(tmp))
        return -1;
    memcpy(tmp, path, length + 1);
    for (char *p = tmp + 1; *p; ++p) {
        if (*p != '/')
            continue;
        *p = '\0';
        if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
            return -1;
        *p = '/';
    }
    if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
        return -1;
    return 0;
}

static int read_file(const char *path, char **out, size_t *out_len,
                     size_t limit)
{
    *out = NULL;
    *out_len = 0;
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return -1;
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size < 0
        || (size_t)st.st_size > limit) {
        close(fd);
        errno = EFBIG;
        return -1;
    }
    size_t length = (size_t)st.st_size;
    char *data = malloc(length + 1);
    if (!data) {
        close(fd);
        return -1;
    }
    size_t done = 0;
    while (done < length) {
        ssize_t got = read(fd, data + done, length - done);
        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0) {
            free(data);
            close(fd);
            return -1;
        }
        done += (size_t)got;
    }
    close(fd);
    data[length] = '\0';
    *out = data;
    *out_len = length;
    return 0;
}

static int same_content(const char *path, const void *data, size_t length)
{
    struct stat st;
    if (stat(path, &st) != 0 || !S_ISREG(st.st_mode)
        || (size_t)st.st_size != length)
        return 0;
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return 0;
    const unsigned char *bytes = data;
    size_t done = 0;
    int same = 1;
    while (done < length) {
        unsigned char buffer[4096];
        size_t want = length - done;
        if (want > sizeof(buffer))
            want = sizeof(buffer);
        ssize_t got = read(fd, buffer, want);
        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0 || memcmp(buffer, bytes + done, (size_t)got) != 0) {
            same = 0;
            break;
        }
        done += (size_t)got;
    }
    close(fd);
    return same;
}

static int write_atomic(const char *path, const void *data, size_t length)
{
    char tmp[PATH_MAX];
    int n = snprintf(tmp, sizeof(tmp), "%s.tmp.%ld", path, (long)getpid());
    if (n <= 0 || (size_t)n >= sizeof(tmp))
        return -1;
    unlink(tmp);
    int fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC,
                  0644);
    if (fd < 0)
        return -1;
    const unsigned char *bytes = data;
    size_t done = 0;
    while (done < length) {
        ssize_t put = write(fd, bytes + done, length - done);
        if (put < 0 && errno == EINTR)
            continue;
        if (put <= 0) {
            close(fd);
            unlink(tmp);
            return -1;
        }
        done += (size_t)put;
    }
    (void)fsync(fd);
    if (close(fd) != 0 || rename(tmp, path) != 0) {
        unlink(tmp);
        return -1;
    }
    return 0;
}

static int write_if_changed(const char *path, const void *data, size_t length)
{
    if (same_content(path, data, length))
        return 0;
    return write_atomic(path, data, length);
}

static int copy_if_missing(const char *source, const char *dest)
{
    if (access(dest, F_OK) == 0)
        return 0;
    char *data = NULL;
    size_t length = 0;
    if (read_file(source, &data, &length, MAX_VIEW_JSON) != 0)
        return -1;
    int rc = write_atomic(dest, data, length);
    free(data);
    return rc;
}

static int patch_view_json(const char *root)
{
    char view_path[PATH_MAX];
    char backup_path[PATH_MAX];
    char app_path[PATH_MAX];
    char legacy_app_path[PATH_MAX];
    char icon_path[PATH_MAX];
    char focused_path[PATH_MAX];
    if (join_path(view_path, sizeof(view_path), root,
                  "system/config/desktop/view.json") != 0
        || join_path(backup_path, sizeof(backup_path), root,
                     "system/config/desktop/view.json.beyondstats-backup") != 0
        || join_path(app_path, sizeof(app_path), root,
                     "applications/BeyondStats.app") != 0
        || join_path(legacy_app_path, sizeof(legacy_app_path), root,
                     "applications/BetterStats.app") != 0
        || join_path(icon_path, sizeof(icon_path), root,
                     "applications/icons/beyondstats.bmp") != 0
        || join_path(focused_path, sizeof(focused_path), root,
                     "applications/icons/beyondstats_f.bmp") != 0)
        return -1;

    char *raw = NULL;
    size_t raw_length = 0;
    int had_view = 1;
    if (read_file(view_path, &raw, &raw_length, MAX_VIEW_JSON) != 0) {
        if (errno != ENOENT)
            return -1;
        had_view = 0;
        /* A fresh/never-customised installation may not have a view file yet.
         * Build the minimal valid shape the firmware uses. */
        raw = strdup("{\"applications\":{},\"view\":{\"groups\":["
                     "{\"title\":\"@General\",\"apps\":[]}]}}");
        if (!raw)
            return -1;
        raw_length = strlen(raw);
    }

    sqlite3 *db = NULL;
    if (sqlite3_open(":memory:", &db) != SQLITE_OK) {
        sqlite3_close(db);
        free(raw);
        return -1;
    }
    const char *set_sql =
        "SELECT json_set(?1,"
        " '$.applications.U_beyondstats.path', ?2,"
        " '$.applications.U_beyondstats.title', 'BeyondStats',"
        " '$.applications.U_beyondstats.icon', ?3,"
        " '$.applications.U_beyondstats.focused_icon', ?4)"
        " WHERE json_valid(?1)"
        " AND COALESCE(json_type(?1,'$.applications'),'object')='object'";
    sqlite3_stmt *statement = NULL;
    char *updated = NULL;
    if (sqlite3_prepare_v2(db, set_sql, -1, &statement, NULL) != SQLITE_OK
        || sqlite3_bind_text(statement, 1, raw, -1, SQLITE_TRANSIENT) != SQLITE_OK
        || sqlite3_bind_text(statement, 2, app_path, -1, SQLITE_TRANSIENT) != SQLITE_OK
        || sqlite3_bind_text(statement, 3, icon_path, -1, SQLITE_TRANSIENT) != SQLITE_OK
        || sqlite3_bind_text(statement, 4, focused_path, -1, SQLITE_TRANSIENT) != SQLITE_OK
        || sqlite3_step(statement) != SQLITE_ROW) {
        sqlite3_finalize(statement);
        sqlite3_close(db);
        free(raw);
        return -1;
    }
    const unsigned char *text = sqlite3_column_text(statement, 0);
    int length = sqlite3_column_bytes(statement, 0);
    if (text && length >= 0) {
        updated = malloc((size_t)length + 1);
        if (updated) {
            memcpy(updated, text, (size_t)length);
            updated[length] = '\0';
        }
    }
    sqlite3_finalize(statement);
    if (!updated) {
        sqlite3_close(db);
        free(raw);
        return -1;
    }

    const char *group_sql =
        "SELECT CASE"
        " WHEN COALESCE(json_type(?1,'$.view.groups[0].apps'),'')!='array'"
        " THEN ?1"
        " WHEN EXISTS ("
        "   SELECT 1 FROM json_each(?1,'$.view.groups') AS g,"
        "                 json_each(g.value,'$.apps') AS a"
        "   WHERE json_type(g.value,'$.apps')='array' AND a.value='U_beyondstats'"
        " ) THEN ?1"
        " ELSE json_insert(?1,'$.view.groups[0].apps[#]','U_beyondstats')"
        " END WHERE json_valid(?1)";
    char *grouped = NULL;
    if (sqlite3_prepare_v2(db, group_sql, -1, &statement, NULL) != SQLITE_OK
        || sqlite3_bind_text(statement, 1, updated, -1, SQLITE_TRANSIENT) != SQLITE_OK
        || sqlite3_step(statement) != SQLITE_ROW
        || !(text = sqlite3_column_text(statement, 0))
        || !(grouped = strdup((const char *)text))) {
        sqlite3_finalize(statement);
        sqlite3_close(db);
        free(updated);
        free(raw);
        return -1;
    }
    sqlite3_finalize(statement);

    /* Ghost-entry cleanup: the user may remove the old BetterStats app
     * manually, but PocketBook keeps its view.json entry (often with missing
     * icons). Once the old app is gone, drop that stale registration and all
     * group references while leaving missing/empty/non-array groups intact. */
    if (access(legacy_app_path, F_OK) != 0 && errno == ENOENT) {
        const char *clean_sql =
            "SELECT CASE"
            " WHEN json_type(?1,'$.view.groups')='array'"
            "  AND json_array_length(?1,'$.view.groups')>0 THEN"
            "  json_set("
            "    json_remove(?1,'$.applications.U_betterstats'),"
            "    '$.view.groups',json("
            "    (SELECT json_group_array(json(cleaned)) FROM ("
            "      SELECT CASE"
            "        WHEN json_type(g.value,'$.apps')='array' THEN"
            "          json_set(g.value,'$.apps',json("
            "            (SELECT json_group_array(a.value)"
            "             FROM json_each(g.value,'$.apps') AS a"
            "             WHERE a.value!='U_betterstats')))"
            "        ELSE g.value END AS cleaned"
            "      FROM json_each(?1,'$.view.groups') AS g"
            "      ORDER BY CAST(g.key AS INTEGER)"
            "    ))))"
            " ELSE json_remove(?1,'$.applications.U_betterstats')"
            " END WHERE json_valid(?1)";
        char *cleaned = NULL;
        if (sqlite3_prepare_v2(db, clean_sql, -1, &statement, NULL) != SQLITE_OK
            || sqlite3_bind_text(statement, 1, grouped, -1, SQLITE_TRANSIENT) != SQLITE_OK
            || sqlite3_step(statement) != SQLITE_ROW
            || !(text = sqlite3_column_text(statement, 0))
            || !(cleaned = strdup((const char *)text))) {
            sqlite3_finalize(statement);
            sqlite3_close(db);
            free(updated);
            free(grouped);
            free(raw);
            return -1;
        }
        sqlite3_finalize(statement);
        free(grouped);
        grouped = cleaned;
    }
    sqlite3_close(db);

    int rc = 0;
    size_t grouped_length = strlen(grouped);
    if (grouped_length != raw_length
        || memcmp(grouped, raw, raw_length) != 0) {
        if ((had_view && copy_if_missing(view_path, backup_path) != 0)
            || write_atomic(view_path, grouped, grouped_length) != 0)
            rc = -1;
    }
    free(grouped);
    free(updated);
    free(raw);
    return rc;
}

int bs_icons_install(const char *root)
{
    if (!root || !*root)
        return -1;
    char clean[PATH_MAX];
    size_t length = strlen(root);
    if (length >= sizeof(clean))
        return -1;
    memcpy(clean, root, length + 1);
    while (length > 1 && clean[length - 1] == '/')
        clean[--length] = '\0';

    char apps_dir[PATH_MAX];
    char config_dir[PATH_MAX];
    char icon_path[PATH_MAX];
    char focused_path[PATH_MAX];
    if (join_path(apps_dir, sizeof(apps_dir), clean,
                  "applications/icons") != 0
        || join_path(config_dir, sizeof(config_dir), clean,
                     "system/config/desktop") != 0
        || join_path(icon_path, sizeof(icon_path), clean,
                     "applications/icons/beyondstats.bmp") != 0
        || join_path(focused_path, sizeof(focused_path), clean,
                     "applications/icons/beyondstats_f.bmp") != 0
        || make_dirs(apps_dir) != 0 || make_dirs(config_dir) != 0)
        return -1;

    int rc = 0;
    if (write_if_changed(icon_path, bs_icon_normal_bmp,
                         sizeof(bs_icon_normal_bmp)) != 0
        || write_if_changed(focused_path, bs_icon_focused_bmp,
                            sizeof(bs_icon_focused_bmp)) != 0)
        rc = -1;
    if (patch_view_json(clean) != 0)
        rc = -1;
    return rc;
}
