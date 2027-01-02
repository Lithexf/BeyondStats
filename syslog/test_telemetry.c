#define _GNU_SOURCE
#include "telemetry.h"

#include <assert.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void assert_valid_json(sqlite3 *db, const char *line)
{
    sqlite3_stmt *st = NULL;
    assert(sqlite3_prepare_v2(db, "SELECT json_valid(?1)", -1, &st, NULL)
           == SQLITE_OK);
    sqlite3_bind_text(st, 1, line, -1, SQLITE_TRANSIENT);
    assert(sqlite3_step(st) == SQLITE_ROW);
    int valid = sqlite3_column_int(st, 0);
    sqlite3_finalize(st);
    if (!valid) {
        fprintf(stderr, "INVALID JSON LINE: %s\n", line);
        exit(1);
    }
}

int main(void)
{
    /* Escaping check */
    char esc[64];
    bs_telemetry_escape("a\"b\\c\nd\te\x01", esc, sizeof(esc));
    assert(strcmp(esc, "a\\\"b\\\\c\\nd\\te\\u0001") == 0);

    /* Snapshot sanity */
    bs_sys_snapshot snap;
    bs_telemetry_snapshot(&snap);
    assert(snap.ram_total_kb > 0);
    assert(snap.ram_used_pct >= 0.0 && snap.ram_used_pct <= 100.0);
    assert(snap.proc_rss_kb > 0);

    /* Path resolution under BEYONDSTATS_INSTALL_ROOT */
    unsetenv("BEYONDSTATS_SYSLOG_DIR");
    assert(setenv("BEYONDSTATS_INSTALL_ROOT", "/tmp/bs_telemetry_test", 1) == 0);
    char log_path[512];
    assert(bs_telemetry_log_path(log_path, sizeof(log_path)));
    assert(strcmp(log_path,
                  "/tmp/bs_telemetry_test/applications/beyondstats/logs/syslog.jsonl")
           == 0);

    mkdir("/tmp/bs_telemetry_test", 0755);
    unlink(log_path);

    bs_telemetry_log("daemon", "test_event", &snap,
                     "{\"book_id\":42,\"title\":\"Dune \\\"Special\\\"\",\"credited_sec\":120}");
    bs_telemetry_probe_env("daemon", "unit_test");

    /* AUD-633: oversized > 4096-byte payload must still emit valid JSONL
     * with "truncated":true rather than slicing mid-JSON. */
    char huge[5000];
    huge[0] = '{';
    huge[1] = '"';
    huge[2] = 'x';
    huge[3] = '"';
    huge[4] = ':';
    huge[5] = '"';
    memset(huge + 6, 'A', sizeof(huge) - 9);
    huge[sizeof(huge) - 3] = '"';
    huge[sizeof(huge) - 2] = '}';
    huge[sizeof(huge) - 1] = '\0';
    bs_telemetry_log("daemon", "huge_event", &snap, huge);

    sqlite3 *db = NULL;
    assert(sqlite3_open(":memory:", &db) == SQLITE_OK);

    FILE *f = fopen(log_path, "r");
    assert(f != NULL);
    char line[4096];
    int lines = 0;
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = '\0';
        assert_valid_json(db, line);
        if (lines == 0) {
            assert(strstr(line, "\"event\":\"test_event\"") != NULL);
            assert(strstr(line, "\"credited_sec\":120") != NULL);
            assert(strstr(line, "\"ram_used_pct\":") != NULL);
            assert(strstr(line, "\"battery_pct\":") != NULL);
        } else if (lines == 1) {
            assert(strstr(line, "\"event\":\"env_probe\"") != NULL);
            assert(strstr(line, "\"tmp_entries\":[") != NULL);
            assert(strstr(line, "\"power_supplies\":[") != NULL);
        } else if (lines == 2) {
            assert(strstr(line, "\"event\":\"huge_event\"") != NULL);
            assert(strstr(line, "\"truncated\":true") != NULL);
        }
        ++lines;
    }
    fclose(f);
    sqlite3_close(db);
    assert(lines == 3);

    unlink(log_path);
    puts("all telemetry tests ok");
    return 0;
}
