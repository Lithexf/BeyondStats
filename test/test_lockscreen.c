#define _GNU_SOURCE
#include "lockscreen.h"

#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define TEST_ROOT "/tmp/bs_lockscreen_test"
#define STATS_DB_PATH TEST_ROOT "/stats/beyondstats.db"
#define EXPLORER_DB_PATH TEST_ROOT "/explorer.db"
#define GLOBAL_CFG TEST_ROOT "/global.cfg"
#define LINE_DIR TEST_ROOT "/resources/Line"
#define PORT_BMP LINE_DIR "/taskmgr_lock_background.bmp"
#define LAND_BMP LINE_DIR "/taskmgr_lock_background_landscape.bmp"
#define PORT_ORIG PORT_BMP ".beyondstats-orig"

/* Minimal valid 2x2 RGB PNG (black/white checkerboard) for cover decode tests. */
static const unsigned char SAMPLE_PNG[] = {
    0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d,
    0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02,
    0x08, 0x02, 0x00, 0x00, 0x00, 0xfd, 0xd4, 0x9a, 0x73, 0x00, 0x00, 0x00,
    0x14, 0x49, 0x44, 0x41, 0x54, 0x78, 0x9c, 0x63, 0x60, 0x60, 0x60, 0xf8,
    0xff, 0xff, 0x3f, 0x03, 0x0c, 0xf0, 0xff, 0x1f, 0x00, 0x11, 0xf9, 0x05,
    0xfa, 0xbc, 0x95, 0xa2, 0x8f, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4e,
    0x44, 0xae, 0x42, 0x60, 0x82
};

static void sql_exec(sqlite3 *db, const char *sql)
{
    char *err = NULL;
    if (sqlite3_exec(db, sql, NULL, NULL, &err) != SQLITE_OK) {
        fprintf(stderr, "FAIL sql: %s\n%s\n", err ? err : "?", sql);
        sqlite3_free(err);
        exit(1);
    }
}

static uint32_t read_le32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t read_le16(const unsigned char *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static void assert_valid_bmp24(const char *path, int exp_w, int exp_h)
{
    FILE *f = fopen(path, "rb");
    assert(f != NULL);
    struct stat st;
    assert(fstat(fileno(f), &st) == 0);
    unsigned char hdr[54];
    assert(fread(hdr, 1, sizeof(hdr), f) == sizeof(hdr));
    assert(hdr[0] == 'B' && hdr[1] == 'M');
    uint32_t total = read_le32(hdr + 2);
    uint32_t offset = read_le32(hdr + 10);
    uint32_t dib = read_le32(hdr + 14);
    int32_t w = (int32_t)read_le32(hdr + 18);
    int32_t h = (int32_t)read_le32(hdr + 22);
    uint16_t planes = read_le16(hdr + 26);
    uint16_t bpp = read_le16(hdr + 28);
    uint32_t comp = read_le32(hdr + 30);

    size_t row_stride = (((size_t)exp_w * 3u) + 3u) & ~3u;
    size_t expected_total = 54u + row_stride * (size_t)exp_h;

    assert(offset == 54u);
    assert(dib == 40u);
    assert(w == exp_w);
    assert(h == exp_h);
    assert(planes == 1u);
    assert(bpp == 24u);
    assert(comp == 0u);
    assert((size_t)total == expected_total);
    assert((size_t)st.st_size == expected_total);

    /* Confirm outer background is exact PocketBook transparent chroma-key
     * #808040 (BGR 0x40, 0x80, 0x80), top half is 100% transparent (bottom-aligned
     * card), and card interior has pure white fill + dark ink. */
    size_t trans_px = 0, top_non_trans = 0, white_px = 0, dark_px = 0;
    unsigned char *buf = (unsigned char *)malloc(row_stride);
    assert(buf != NULL);
    for (int row_from_bot = 0; row_from_bot < exp_h; ++row_from_bot) {
        int y = exp_h - 1 - row_from_bot; /* BMP rows are stored bottom-up */
        assert(fread(buf, 1, row_stride, f) == row_stride);
        for (int x = 0; x < exp_w; ++x) {
            unsigned char b = buf[(size_t)x * 3u];
            unsigned char g = buf[(size_t)x * 3u + 1u];
            unsigned char r = buf[(size_t)x * 3u + 2u];
            if (b == 0x40 && g == 0x80 && r == 0x80) {
                ++trans_px;
            } else {
                assert(b == g && g == r); /* Opaque card pixels are pure grayscale */
                if (y < exp_h / 2)
                    ++top_non_trans;
                if (b == 255)
                    ++white_px;
                else if (b <= 68)
                    ++dark_px;
            }
        }
    }
    free(buf);
    fclose(f);
    assert(trans_px > (size_t)exp_w * (size_t)exp_h / 2);
    assert(top_non_trans == 0); /* Card sits cleanly in the lower half */
    assert(white_px > 10000);   /* Solid white card interior */
    assert(dark_px > 500);      /* Black border + cover + text */
}

static int count_files_in_dir(const char *path)
{
    DIR *d = opendir(path);
    if (!d)
        return -1;
    int cnt = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
        ++cnt;
    }
    closedir(d);
    return cnt;
}

static void clean_test_root(void)
{
    assert(system("rm -rf " TEST_ROOT) == 0);
    assert(mkdir(TEST_ROOT, 0755) == 0);
    assert(mkdir(TEST_ROOT "/stats", 0755) == 0);
    assert(mkdir(TEST_ROOT "/stats/covers", 0755) == 0);
    assert(mkdir(TEST_ROOT "/fw_covers", 0755) == 0);
    assert(mkdir(TEST_ROOT "/resources", 0755) == 0);
    assert(mkdir(LINE_DIR, 0755) == 0);
    assert(mkdir(TEST_ROOT "/proc", 0755) == 0);
}

int main(void)
{
    clean_test_root();
    bs_lockscreen_reset_cache();

    /* 1. Enabled by default on first install/launch. */
    assert(bs_lockscreen_is_enabled() == 1);

    /* 2. Screen size normalization & detection fallback. */
    bs_lockscreen_save_screen_size(1024, 758);
    int w = 0, h = 0;
    bs_lockscreen_detect_screen(&w, &h);
    assert(w == 758 && h == 1024);

    /* 3. Direct render tests: monogram fallback + real PNG cover + UTF-8. */
    const char *sample_cover = TEST_ROOT "/sample_cover.png";
    {
        FILE *f = fopen(sample_cover, "wb");
        assert(f != NULL);
        assert(fwrite(SAMPLE_PNG, 1, sizeof(SAMPLE_PNG), f) == sizeof(SAMPLE_PNG));
        assert(fclose(f) == 0);
    }
    {
        bs_lockscreen_card card;
        memset(&card, 0, sizeof(card));
        card.book_id = 1;
        card.title = "Is It Wrong to Try to Pick Up Girls in a Dungeon? — Vol. 02 (Árvíztűrő)";
        card.author = "Fujino Ōmori";
        card.cover_path = sample_cover;
        card.percent = 68;
        card.today_seconds = 54 * 60;
        card.total_seconds = 4 * 3600 + 20 * 60;
        card.left_seconds = 6 * 3600 + 15 * 60;

        size_t bytes = 0;
        assert(bs_lockscreen_render_card_bmp(&card, 758, 1024,
                                             TEST_ROOT "/direct_port.bmp",
                                             &bytes) == 0);
        assert(bytes > 2000000);
        assert_valid_bmp24(TEST_ROOT "/direct_port.bmp", 758, 1024);

        /* Landscape + missing cover monogram + 0% / unknown pace. */
        card.cover_path = "/nonexistent/cover.jpg";
        card.percent = 0;
        card.left_seconds = 0;
        assert(bs_lockscreen_render_card_bmp(&card, 1024, 758,
                                             TEST_ROOT "/direct_land.bmp",
                                             NULL) == 0);
        assert_valid_bmp24(TEST_ROOT "/direct_land.bmp", 1024, 758);

        /* Edge percents: 1% minimum pill cap and 100% full fill. */
        card.percent = 1;
        assert(bs_lockscreen_render_card_bmp(&card, 758, 1024,
                                             TEST_ROOT "/direct_p1.bmp",
                                             NULL) == 0);
        assert_valid_bmp24(TEST_ROOT "/direct_p1.bmp", 758, 1024);
        card.percent = 100;
        assert(bs_lockscreen_render_card_bmp(&card, 758, 1024,
                                             TEST_ROOT "/direct_p100.bmp",
                                             NULL) == 0);
        assert_valid_bmp24(TEST_ROOT "/direct_p100.bmp", 758, 1024);
    }

    /* 4. Full DB sync, one-time backup of pre-existing user BMP, zero spam,
     *    deduplication, and clean restore/unload. */
    {
        FILE *cfg = fopen(GLOBAL_CFG, "wb");
        assert(cfg != NULL);
        fprintf(cfg, "theme=Line\n");
        assert(fclose(cfg) == 0);

        /* Plant a pre-existing user lock BMP to verify .beyondstats-orig backup. */
        FILE *orig = fopen(PORT_BMP, "wb");
        assert(orig != NULL);
        fprintf(orig, "USER_ORIGINAL_LOCK_BMP");
        assert(fclose(orig) == 0);

        /* Seed explorer.db + beyondstats.db with an active book. */
        sqlite3 *exp = NULL;
        assert(sqlite3_open(EXPLORER_DB_PATH, &exp) == SQLITE_OK);
        sql_exec(exp,
                 "CREATE TABLE books_impl (id INTEGER PRIMARY KEY, title TEXT, author TEXT);"
                 "CREATE TABLE folders (id INTEGER PRIMARY KEY, name TEXT);"
                 "CREATE TABLE files (book_id INTEGER, folder_id INTEGER, filename TEXT,"
                 " storageid INTEGER, fast_hash BLOB);"
                 "CREATE TABLE books_settings (bookid INTEGER, profileid INTEGER,"
                 " position TEXT, position_ts INTEGER, cpage INTEGER, npage INTEGER,"
                 " opentime INTEGER, completed INTEGER, completed_ts INTEGER);");
        long now = (long)time(NULL) - 120;
        char sql[1024];
        snprintf(sql, sizeof(sql),
                 "INSERT INTO books_impl VALUES (42,'DanMachi - Vol. 02','Fujino Omori');"
                 "INSERT INTO folders VALUES (1,'/tmp');"
                 "INSERT INTO files VALUES (42,1,'danmachi.epub',1,x'aabbccdd');"
                 "INSERT INTO books_settings VALUES (42,1,'p',%ld,120,300,%ld,0,0);",
                 now, now - 3600);
        sql_exec(exp, sql);
        sqlite3_close(exp);

        sqlite3 *sdb = NULL;
        assert(sqlite3_open(STATS_DB_PATH, &sdb) == SQLITE_OK);
        sql_exec(sdb,
                 "CREATE TABLE books (book_id INTEGER PRIMARY KEY, title TEXT, author TEXT,"
                 " cover TEXT, npage INTEGER, completed INTEGER, completed_ts INTEGER);"
                 "CREATE TABLE sessions (id INTEGER PRIMARY KEY AUTOINCREMENT,"
                 " book_id INTEGER, start_time INTEGER, end_time INTEGER,"
                 " active_seconds INTEGER, pages_start INTEGER, pages_end INTEGER,"
                 " recovered INTEGER DEFAULT 0);");
        snprintf(sql, sizeof(sql),
                 "INSERT INTO books VALUES (42,'DanMachi - Vol. 02','Fujino Omori','1aabbccdd',300,0,0);"
                 "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
                 " VALUES (42,%ld,%ld,7200,20,120,0);",
                 now - 7200, now);
        sql_exec(sdb, sql);
        sqlite3_close(sdb);

        /* Put cached cover under stats/covers/1aabbccdd.png */
        FILE *cf = fopen(TEST_ROOT "/stats/covers/1aabbccdd.png", "wb");
        assert(cf != NULL);
        assert(fwrite(SAMPLE_PNG, 1, sizeof(SAMPLE_PNG), cf) == sizeof(SAMPLE_PNG));
        assert(fclose(cf) == 0);

        bs_lockscreen_result res;
        assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH, 1, 0, &res) == 0);
        assert(res.updated == 1);
        assert(res.width == 758 && res.height == 1024);
        assert_valid_bmp24(PORT_BMP, 758, 1024);
        /* Portrait-only mode must not generate a landscape BMP. */
        assert(access(LAND_BMP, F_OK) != 0);
        assert(access(PORT_ORIG, F_OK) == 0);

        /* Unchanged stats with force=0 must skip rewriting -- even across
         * processes (simulated by resetting in-memory cache). */
        assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH, 0, 0, &res) == 0);
        assert(res.updated == 0);
        bs_lockscreen_reset_cache();
        assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH, 0, 0, &res) == 0);
        assert(res.updated == 0);

        /* Plant a stale .tmp fragment and a leftover landscape BMP from an
         * earlier build; verify sync sweeps both cleanly. */
        {
            FILE *stale = fopen(PORT_BMP ".stale.tmp", "wb");
            assert(stale != NULL && fclose(stale) == 0);
            FILE *old_land = fopen(LAND_BMP, "wb");
            assert(old_land != NULL && fclose(old_land) == 0);
        }

        /* AUD-611: force=1 bypasses throttle but still deduplicates identical
         * card content; force=2 forces a fresh redraw. */
        assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH,
                                  BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE, 0, &res) == 0);
        assert(res.updated == 0);
        for (int i = 0; i < 5; ++i) {
            assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH,
                                      BS_LOCKSCREEN_SYNC_FORCE_REDRAW, 0, &res) == 0);
            assert(res.updated == 1);
        }
        /* Strictly 2 files: portrait BMP and the 1 orig backup (no landscape). */
        assert(access(PORT_BMP ".stale.tmp", F_OK) != 0);
        assert(access(LAND_BMP, F_OK) != 0);
        assert(count_files_in_dir(LINE_DIR) == 2);

        /* AUD-613: < 60 s transitions (0 -> 20 s and 45 -> 75 s) must produce
         * distinct signatures and trigger updates when throttle is bypassed.
         * Keep pages_start=pages_end during this check so left_seconds stays 0. */
        {
            sqlite3 *sdb = NULL;
            assert(sqlite3_open(STATS_DB_PATH, &sdb) == SQLITE_OK);
            sql_exec(sdb, "UPDATE sessions SET active_seconds = 0, pages_start = 120, pages_end = 120 WHERE book_id = 42;");
            sqlite3_close(sdb);
            assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH,
                                      BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE, 0, &res) == 0);
            assert(res.updated == 1);

            assert(sqlite3_open(STATS_DB_PATH, &sdb) == SQLITE_OK);
            sql_exec(sdb, "UPDATE sessions SET active_seconds = 20 WHERE book_id = 42;");
            sqlite3_close(sdb);
            assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH,
                                      BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE, 0, &res) == 0);
            assert(res.updated == 1);

            assert(sqlite3_open(STATS_DB_PATH, &sdb) == SQLITE_OK);
            sql_exec(sdb, "UPDATE sessions SET active_seconds = 45 WHERE book_id = 42;");
            sqlite3_close(sdb);
            assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH,
                                      BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE, 0, &res) == 0);
            assert(res.updated == 0); /* Still in "< 1m" bucket */

            assert(sqlite3_open(STATS_DB_PATH, &sdb) == SQLITE_OK);
            sql_exec(sdb, "UPDATE sessions SET active_seconds = 75 WHERE book_id = 42;");
            sqlite3_close(sdb);
            assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH,
                                      BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE, 0, &res) == 0);
            assert(res.updated == 1);

            assert(sqlite3_open(STATS_DB_PATH, &sdb) == SQLITE_OK);
            sql_exec(sdb, "UPDATE sessions SET active_seconds = 7200, pages_start = 20, pages_end = 120 WHERE book_id = 42;");
            sqlite3_close(sdb);
            assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH,
                                      BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE, 0, &res) == 0);
            assert(res.updated == 1);
        }

        /* AUD-629: oversized 5000x5000 PNG cover header must be rejected
         * pre-decode without crashing or OOMing; card still renders fallback. */
        {
            static const unsigned char BIG_PNG_HDR[] = {
                0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A,
                0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52,
                0x00, 0x00, 0x13, 0x88, /* width = 5000 */
                0x00, 0x00, 0x13, 0x88, /* height = 5000 */
                0x08, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
            };
            const char *big_path = TEST_ROOT "/big_cover.png";
            FILE *bf = fopen(big_path, "wb");
            assert(bf != NULL);
            assert(fwrite(BIG_PNG_HDR, 1, sizeof(BIG_PNG_HDR), bf) == sizeof(BIG_PNG_HDR));
            assert(fclose(bf) == 0);
            bs_lockscreen_card big_card = {
                .book_id = 99, .title = "Huge Cover", .author = "Tester",
                .cover_path = big_path, .percent = 10, .today_seconds = 60,
                .total_seconds = 600, .left_seconds = 1200
            };
            assert(bs_lockscreen_render_card_bmp(&big_card, 320, 420,
                                                 TEST_ROOT "/big_out.bmp", NULL) == 0);
            unlink(big_path);
            unlink(TEST_ROOT "/big_out.bmp");
        }

        /* AUD-613: finishing the last active book (list.count == 0) must
         * restore/clear the managed lock screen instead of leaving a stale card. */
        {
            sqlite3 *edb = NULL;
            assert(sqlite3_open(EXPLORER_DB_PATH, &edb) == SQLITE_OK);
            sql_exec(edb, "UPDATE books_settings SET completed = 1 WHERE bookid = 42;");
            sqlite3_close(edb);
            assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH,
                                      BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE, 0, &res) == 0);
            assert(access(PORT_ORIG, F_OK) != 0);
            assert(bs_lockscreen_is_enabled() == 1); /* Still enabled for next book! */
            /* Re-open book 42 and re-render so unload test below sees managed state. */
            assert(sqlite3_open(EXPLORER_DB_PATH, &edb) == SQLITE_OK);
            sql_exec(edb, "UPDATE books_settings SET completed = 0 WHERE bookid = 42;");
            sqlite3_close(edb);
            assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH,
                                      BS_LOCKSCREEN_SYNC_BYPASS_THROTTLE, 0, &res) == 0);
            assert(res.updated == 1);
            assert(access(PORT_ORIG, F_OK) == 0);
        }

        /* Unload: must restore USER_ORIGINAL_LOCK_BMP, remove landscape BMP,
         * and disable future syncs. */
        assert(bs_lockscreen_unload(0) == 0);
        assert(bs_lockscreen_is_enabled() == 0);
        assert(access(PORT_ORIG, F_OK) != 0);
        assert(access(LAND_BMP, F_OK) != 0);
        assert(count_files_in_dir(LINE_DIR) == 1);
        {
            FILE *check = fopen(PORT_BMP, "rb");
            assert(check != NULL);
            char buf[64] = {0};
            size_t got = fread(buf, 1, sizeof(buf) - 1, check);
            fclose(check);
            assert(got == strlen("USER_ORIGINAL_LOCK_BMP"));
            assert(strcmp(buf, "USER_ORIGINAL_LOCK_BMP") == 0);
        }

        /* While disabled, sync is a strict no-op. */
        assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH, 1, 0, &res) == 0);
        assert(res.updated == 0);

        /* Remove original, re-enable, test concurrent daemon+UI sync via fork()
         * (flock must serialize so strictly 1 process renders), then unload. */
        unlink(PORT_BMP);
        assert(bs_lockscreen_set_enabled(1) == 0);
        bs_lockscreen_reset_cache();
        {
            int pipefd[2];
            assert(pipe(pipefd) == 0);
            pid_t pid = fork();
            assert(pid >= 0);
            if (pid == 0) {
                close(pipefd[0]);
                bs_lockscreen_result cres;
                int crc = bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH, 0, 0, &cres);
                int out_val = (crc == 0 && cres.updated) ? 1 : (crc == 0 ? 0 : -1);
                ssize_t wr = write(pipefd[1], &out_val, sizeof(out_val));
                (void)wr;
                close(pipefd[1]);
                _exit(0);
            }
            close(pipefd[1]);
            bs_lockscreen_result pres;
            assert(bs_lockscreen_sync(STATS_DB_PATH, EXPLORER_DB_PATH, 0, 0, &pres) == 0);
            int child_upd = -1;
            assert(read(pipefd[0], &child_upd, sizeof(child_upd)) == (ssize_t)sizeof(child_upd));
            close(pipefd[0]);
            int st = 0;
            assert(waitpid(pid, &st, 0) == pid);
            assert(child_upd == 0 || child_upd == 1);
            assert((pres.updated ? 1 : 0) + child_upd == 1);
        }
        assert(count_files_in_dir(LINE_DIR) == 1);
        assert(access(LAND_BMP, F_OK) != 0);
        assert(bs_lockscreen_unload(0) == 0);
        assert(count_files_in_dir(LINE_DIR) == 0);
    }

    assert(system("rm -rf " TEST_ROOT) == 0);
    puts("all lockscreen tests ok");
    return 0;
}
