#include "app_icons.h"
#include "app_icons_data.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>
#include <unistd.h>

static char *read_all(const char *path, size_t *length)
{
    FILE *file = fopen(path, "rb");
    assert(file);
    assert(fseek(file, 0, SEEK_END) == 0);
    long size = ftell(file);
    assert(size >= 0);
    rewind(file);
    char *data = malloc((size_t)size + 1);
    assert(data);
    assert(fread(data, 1, (size_t)size, file) == (size_t)size);
    fclose(file);
    data[size] = '\0';
    *length = (size_t)size;
    return data;
}

static void write_all(const char *path, const char *text)
{
    FILE *file = fopen(path, "wb");
    assert(file);
    size_t length = strlen(text);
    assert(fwrite(text, 1, length, file) == length);
    fclose(file);
}

static char *json_text(sqlite3 *db, const char *sql, const char *json)
{
    sqlite3_stmt *statement = NULL;
    assert(sqlite3_prepare_v2(db, sql, -1, &statement, NULL) == SQLITE_OK);
    assert(sqlite3_bind_text(statement, 1, json, -1, SQLITE_TRANSIENT) == SQLITE_OK);
    assert(sqlite3_step(statement) == SQLITE_ROW);
    const unsigned char *text = sqlite3_column_text(statement, 0);
    assert(text);
    char *copy = strdup((const char *)text);
    assert(copy);
    sqlite3_finalize(statement);
    return copy;
}

static long json_int(sqlite3 *db, const char *sql, const char *json)
{
    sqlite3_stmt *statement = NULL;
    assert(sqlite3_prepare_v2(db, sql, -1, &statement, NULL) == SQLITE_OK);
    assert(sqlite3_bind_text(statement, 1, json, -1, SQLITE_TRANSIENT) == SQLITE_OK);
    assert(sqlite3_step(statement) == SQLITE_ROW);
    long value = sqlite3_column_int64(statement, 0);
    sqlite3_finalize(statement);
    return value;
}

static void expect_path(sqlite3 *db, const char *json, const char *field,
                        const char *expected)
{
    char sql[256];
    snprintf(sql, sizeof(sql), "SELECT json_extract(?1,'%s')", field);
    char *value = json_text(db, sql, json);
    assert(strcmp(value, expected) == 0);
    free(value);
}

int main(void)
{
    /* Both icons are 8-bit palette BMPs sized for the PocketBook launcher. */
    assert(sizeof(bs_icon_normal_bmp) == sizeof(bs_icon_focused_bmp));
    for (int i = 0; i < 2; ++i) {
        const unsigned char *bmp = i ? bs_icon_focused_bmp : bs_icon_normal_bmp;
        assert(bmp[0] == 'B' && bmp[1] == 'M');
        int width = bmp[18] | (bmp[19] << 8);
        int height = bmp[22] | (bmp[23] << 8);
        int bits = bmp[28] | (bmp[29] << 8);
        assert(width == 106 && height == 128 && bits == 8);
    }

    char root_template[] = "/tmp/bs_icons_test_XXXXXX";
    char *root = mkdtemp(root_template);
    assert(root);
    assert(bs_icons_install(root) == 0);

    char path[512];
    snprintf(path, sizeof(path), "%s/applications/icons/betterstats.bmp", root);
    size_t length = 0;
    char *normal = read_all(path, &length);
    assert(length == sizeof(bs_icon_normal_bmp));
    assert(memcmp(normal, bs_icon_normal_bmp, length) == 0);
    free(normal);

    snprintf(path, sizeof(path), "%s/applications/icons/betterstats_f.bmp", root);
    char *focused = read_all(path, &length);
    assert(length == sizeof(bs_icon_focused_bmp));
    assert(memcmp(focused, bs_icon_focused_bmp, length) == 0);
    free(focused);

    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json", root);
    char *first = read_all(path, &length);
    sqlite3 *db = NULL;
    assert(sqlite3_open(":memory:", &db) == SQLITE_OK);
    char expected[512];
    snprintf(expected, sizeof(expected), "%s/applications/icons/betterstats.bmp", root);
    expect_path(db, first, "$.applications.U_betterstats.icon", expected);
    snprintf(expected, sizeof(expected), "%s/applications/icons/betterstats_f.bmp", root);
    expect_path(db, first, "$.applications.U_betterstats.focused_icon", expected);
    snprintf(expected, sizeof(expected), "%s/applications/BetterStats.app", root);
    expect_path(db, first, "$.applications.U_betterstats.path", expected);
    expect_path(db, first, "$.applications.U_betterstats.title", "Better Stats");
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_betterstats'", first) == 1);

    /* Re-running is a no-op: no duplicate group entry and identical JSON. */
    assert(bs_icons_install(root) == 0);
    char *second = read_all(path, &length);
    assert(strcmp(first, second) == 0);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_betterstats'", second) == 1);
    free(second);
    free(first);

    /* Repair an old/broken entry whose icon was wrong and whose group entry
     * was added before the new logo existed. */
    write_all(path,
        "{\"applications\":{\"U_betterstats\":{\"path\":\"/old\","
        "\"title\":\"Old\",\"icon\":{\"path\":\"wrong.bmp\"}}},"
        "\"view\":{\"groups\":[{\"title\":\"@General\","
        "\"apps\":[\"PB_Reader\"]}]}}");
    assert(bs_icons_install(root) == 0);
    char *repaired = read_all(path, &length);
    snprintf(expected, sizeof(expected), "%s/applications/icons/betterstats.bmp", root);
    expect_path(db, repaired, "$.applications.U_betterstats.icon", expected);
    snprintf(expected, sizeof(expected), "%s/applications/BetterStats.app", root);
    expect_path(db, repaired, "$.applications.U_betterstats.path", expected);
    expect_path(db, repaired, "$.applications.U_betterstats.title", "Better Stats");
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_betterstats'", repaired) == 1);
    free(repaired);
    sqlite3_close(db);

    /* Cleanup the temporary tree. */
    snprintf(path, sizeof(path), "%s/applications/icons/betterstats.bmp", root);
    unlink(path);
    snprintf(path, sizeof(path), "%s/applications/icons/betterstats_f.bmp", root);
    unlink(path);
    snprintf(path, sizeof(path), "%s/applications/icons", root);
    rmdir(path);
    snprintf(path, sizeof(path), "%s/applications", root);
    rmdir(path);
    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json.betterstats-backup", root);
    unlink(path);
    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json", root);
    unlink(path);
    snprintf(path, sizeof(path), "%s/system/config/desktop", root);
    rmdir(path);
    snprintf(path, sizeof(path), "%s/system/config", root);
    rmdir(path);
    snprintf(path, sizeof(path), "%s/system", root);
    rmdir(path);
    rmdir(root);
    puts("all icon installer tests ok");
    return 0;
}
