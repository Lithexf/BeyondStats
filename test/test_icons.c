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
    snprintf(path, sizeof(path), "%s/applications/icons/beyondstats.bmp", root);
    size_t length = 0;
    char *normal = read_all(path, &length);
    assert(length == sizeof(bs_icon_normal_bmp));
    assert(memcmp(normal, bs_icon_normal_bmp, length) == 0);
    free(normal);

    snprintf(path, sizeof(path), "%s/applications/icons/beyondstats_f.bmp", root);
    char *focused = read_all(path, &length);
    assert(length == sizeof(bs_icon_focused_bmp));
    assert(memcmp(focused, bs_icon_focused_bmp, length) == 0);
    free(focused);

    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json", root);
    char *first = read_all(path, &length);
    sqlite3 *db = NULL;
    assert(sqlite3_open(":memory:", &db) == SQLITE_OK);
    char expected[512];
    snprintf(expected, sizeof(expected), "%s/applications/icons/beyondstats.bmp", root);
    expect_path(db, first, "$.applications.U_beyondstats.icon", expected);
    snprintf(expected, sizeof(expected), "%s/applications/icons/beyondstats_f.bmp", root);
    expect_path(db, first, "$.applications.U_beyondstats.focused_icon", expected);
    snprintf(expected, sizeof(expected), "%s/applications/BeyondStats.app", root);
    expect_path(db, first, "$.applications.U_beyondstats.path", expected);
    expect_path(db, first, "$.applications.U_beyondstats.title", "BeyondStats");
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_beyondstats'", first) == 1);

    /* Re-running is a no-op: no duplicate group entry and identical JSON. */
    assert(bs_icons_install(root) == 0);
    char *second = read_all(path, &length);
    assert(strcmp(first, second) == 0);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_beyondstats'", second) == 1);
    free(second);
    free(first);

    /* Repair an old/broken entry whose icon was wrong and whose group entry
     * was added before the new logo existed. */
    write_all(path,
        "{\"applications\":{\"U_beyondstats\":{\"path\":\"/old\","
        "\"title\":\"Old\",\"icon\":{\"path\":\"wrong.bmp\"}}},"
        "\"view\":{\"groups\":[{\"title\":\"@General\","
        "\"apps\":[\"PB_Reader\"]}]}}");
    assert(bs_icons_install(root) == 0);
    char *repaired = read_all(path, &length);
    snprintf(expected, sizeof(expected), "%s/applications/icons/beyondstats.bmp", root);
    expect_path(db, repaired, "$.applications.U_beyondstats.icon", expected);
    snprintf(expected, sizeof(expected), "%s/applications/BeyondStats.app", root);
    expect_path(db, repaired, "$.applications.U_beyondstats.path", expected);
    expect_path(db, repaired, "$.applications.U_beyondstats.title", "BeyondStats");
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_beyondstats'", repaired) == 1);
    free(repaired);

    /* If the user moved U_beyondstats to another desktop folder/group, do not
     * duplicate it back into group 0. */
    write_all(path,
        "{\"applications\":{\"U_beyondstats\":{\"path\":\"/old\"}},"
        "\"view\":{\"groups\":[{\"title\":\"@General\",\"apps\":[\"PB_Reader\"]},"
        "{\"title\":\"@Reading\",\"apps\":[\"U_beyondstats\"]}]}}");
    assert(bs_icons_install(root) == 0);
    char *moved = read_all(path, &length);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_beyondstats'", moved) == 0);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[1].apps')"
                        " WHERE value='U_beyondstats'", moved) == 1);
    free(moved);

    /* A legacy entry is preserved while its app exists, then both its
     * application entry and group references are removed after the user
     * deletes the old BetterStats app. */
    snprintf(path, sizeof(path), "%s/applications/BetterStats.app", root);
    write_all(path, "legacy app");
    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json", root);
    write_all(path,
        "{\"applications\":{\"U_betterstats\":{\"path\":\"/old\","
        "\"title\":\"Better Stats\"},\"U_beyondstats\":{\"path\":\"/new\"}},"
        "\"view\":{\"groups\":[{\"title\":\"@General\","
        "\"apps\":[\"U_betterstats\",\"U_beyondstats\"]},"
        "{\"title\":\"@Services\",\"apps\":[\"PB_Cloud\",\"U_betterstats\"]}]}}");
    assert(bs_icons_install(root) == 0);
    char *legacy_kept = read_all(path, &length);
    assert(json_int(db, "SELECT json_type(?1,'$.applications.U_betterstats')='object'",
                    legacy_kept) == 1);
    snprintf(path, sizeof(path), "%s/applications/BetterStats.app", root);
    assert(unlink(path) == 0);
    assert(bs_icons_install(root) == 0);
    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json", root);
    char *legacy_gone = read_all(path, &length);
    assert(json_int(db, "SELECT json_type(?1,'$.applications.U_betterstats') IS NULL",
                    legacy_gone) == 1);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups') AS g,"
                        " json_each(g.value,'$.apps') AS a"
                        " WHERE a.value='U_betterstats'", legacy_gone) == 0);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_beyondstats'", legacy_gone) == 1);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[1].apps')"
                        " WHERE value='PB_Cloud'", legacy_gone) == 1);
    free(legacy_kept);
    free(legacy_gone);

    /* Non-standard view.json shapes (no view object, empty groups, or a group
     * without an apps array) must not fail or mutate unrelated groups. */
    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json", root);
    write_all(path, "{\"applications\":{\"U_betterstats\":{\"path\":\"/old\"}}}");
    assert(bs_icons_install(root) == 0);
    char *no_view = read_all(path, &length);
    assert(json_int(db, "SELECT json_type(?1,'$.applications.U_betterstats') IS NULL",
                    no_view) == 1);
    assert(json_int(db, "SELECT json_type(?1,'$.applications.U_beyondstats')='object'",
                    no_view) == 1);
    assert(json_int(db, "SELECT json_type(?1,'$.view') IS NULL", no_view) == 1);
    free(no_view);

    write_all(path, "{\"applications\":{},\"view\":{\"groups\":[]}}");
    assert(bs_icons_install(root) == 0);
    char *empty_groups = read_all(path, &length);
    assert(json_int(db, "SELECT json_array_length(?1,'$.view.groups')",
                    empty_groups) == 0);
    free(empty_groups);

    write_all(path,
        "{\"applications\":{},\"view\":{\"groups\":["
        "{\"title\":\"@General\",\"apps\":[\"U_betterstats\",\"PB_Reader\"]},"
        "{\"title\":\"@Divider\"}]}}");
    assert(bs_icons_install(root) == 0);
    char *mixed_groups = read_all(path, &length);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_betterstats'", mixed_groups) == 0);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_beyondstats'", mixed_groups) == 1);
    assert(json_int(db, "SELECT json_type(?1,'$.view.groups[1].apps') IS NULL",
                    mixed_groups) == 1);
    free(mixed_groups);

    sqlite3_close(db);

    /* Cleanup the temporary tree. */
    snprintf(path, sizeof(path), "%s/applications/icons/beyondstats.bmp", root);
    unlink(path);
    snprintf(path, sizeof(path), "%s/applications/icons/beyondstats_f.bmp", root);
    unlink(path);
    snprintf(path, sizeof(path), "%s/applications/icons", root);
    rmdir(path);
    snprintf(path, sizeof(path), "%s/applications", root);
    rmdir(path);
    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json.beyondstats-backup", root);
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
