#include "stats_model.h"
#include "stats_db.h"
#include "tracker.h"
#include "miniz.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static void sql(sqlite3 *db, const char *statement)
{
    char *error = NULL;
    if (sqlite3_exec(db, statement, NULL, NULL, &error) != SQLITE_OK) {
        fprintf(stderr, "%s\n%s\n", error ? error : "SQL failed", statement);
        exit(1);
    }
}

static bs_current_book only_reading_book(bs_context *context, bs_error *error)
{
    bs_reading_list list;
    assert(bs_load_reading_books(context, &list, error) == 0);
    assert(list.count == 1);
    bs_current_book book = list.books[0];
    bs_reading_list_free(&list);
    return book;
}

static void make_epub(const char *path)
{
    static const char container[] =
        "<container><rootfiles><rootfile full-path='OPS/content.opf'/>"
        "</rootfiles></container>";
    static const char opf[] =
        "<package><manifest><item id='cover' href='../images/cover.png'"
        " media-type='image/png' properties='cover-image'/></manifest></package>";
    static const unsigned char png[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,
        0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,
        0x08,0x06,0x00,0x00,0x00,0x1f,0x15,0xc4,0x89,0x00,0x00,0x00,
        0x0d,0x49,0x44,0x41,0x54,0x08,0xd7,0x63,0xf8,0xcf,0xc0,0xf0,
        0x1f,0x00,0x05,0x00,0x01,0xff,0x89,0x99,0x3d,0x1d,0x00,0x00,
        0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82
    };
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    assert(mz_zip_writer_init_file(&zip, path, 0));
    assert(mz_zip_writer_add_mem(&zip, "META-INF/container.xml", container,
                                 sizeof(container) - 1, MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "OPS/content.opf", opf,
                                 sizeof(opf) - 1, MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "images/cover.png", png, sizeof(png),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_finalize_archive(&zip));
    assert(mz_zip_writer_end(&zip));
}

static void make_fb2(const char *path)
{
    static const char fb2[] =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<FictionBook xmlns=\"http://www.gribuser.ru/xml/fictionbook/2.0\""
        " xmlns:l=\"http://www.w3.org/1999/xlink\">\n"
        "<description><title-info><coverpage>"
        "<image l:href=\"#cover.png\"/>"
        "</coverpage></title-info></description>\n"
        "<binary id=\"cover.png\" content-type=\"image/png\">"
        "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVQI12P4"
        "z8DwHwAFAAH/iZk9HQAAAABJRU5ErkJggg=="
        "</binary>\n"
        "</FictionBook>\n";
    FILE *f = fopen(path, "wb");
    assert(f);
    assert(fwrite(fb2, 1, sizeof(fb2) - 1, f) == sizeof(fb2) - 1);
    assert(fclose(f) == 0);
}

static void make_cbz(const char *path)
{
    static const char metadata[] = "<ComicInfo/>";
    static const unsigned char png[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,
        0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,
        0x08,0x06,0x00,0x00,0x00,0x1f,0x15,0xc4,0x89,0x00,0x00,0x00,
        0x0d,0x49,0x44,0x41,0x54,0x08,0xd7,0x63,0xf8,0xcf,0xc0,0xf0,
        0x1f,0x00,0x05,0x00,0x01,0xff,0x89,0x99,0x3d,0x1d,0x00,0x00,
        0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82
    };
    static const unsigned char jpg[] = {0xff, 0xd8, 0xff, 0xd9};
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    assert(mz_zip_writer_init_file(&zip, path, 0));
    assert(mz_zip_writer_add_mem(&zip, "ComicInfo.xml", metadata,
                                 sizeof(metadata) - 1, MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "002.jpg", jpg, sizeof(jpg),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "001.png", png, sizeof(png),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_finalize_archive(&zip));
    assert(mz_zip_writer_end(&zip));
}

static void make_epub_percent(const char *path)
{
    static const char container[] =
        "<container><rootfiles><rootfile full-path='OPS/content.opf'/>"
        "</rootfiles></container>";
    static const char opf[] =
        "<package><metadata>"
        "<!-- <meta name='cover' content='wrong'/> -->"
        "</metadata><manifest>"
        "<item id='cover' alt='desc href=\"wrong.png\"'"
        " properties='svg cover-image' href='../images/my%20cover.png'"
        " media-type='image/png'/>"
        "</manifest></package>";
    static const unsigned char png[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,
        0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,
        0x08,0x06,0x00,0x00,0x00,0x1f,0x15,0xc4,0x89,0x00,0x00,0x00,
        0x0d,0x49,0x44,0x41,0x54,0x08,0xd7,0x63,0xf8,0xcf,0xc0,0xf0,
        0x1f,0x00,0x05,0x00,0x01,0xff,0x89,0x99,0x3d,0x1d,0x00,0x00,
        0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82
    };
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    assert(mz_zip_writer_init_file(&zip, path, 0));
    assert(mz_zip_writer_add_mem(&zip, "META-INF/container.xml", container,
                                 sizeof(container) - 1, MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "OPS/content.opf", opf,
                                 sizeof(opf) - 1, MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "images/my cover.png", png, sizeof(png),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_finalize_archive(&zip));
    assert(mz_zip_writer_end(&zip));
}

static void make_cbz_macosx(const char *path)
{
    static const unsigned char junk[] = {0x00, 0x05, 0x16, 0x07};
    static const unsigned char png[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,
        0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,
        0x08,0x06,0x00,0x00,0x00,0x1f,0x15,0xc4,0x89,0x00,0x00,0x00,
        0x0d,0x49,0x44,0x41,0x54,0x08,0xd7,0x63,0xf8,0xcf,0xc0,0xf0,
        0x1f,0x00,0x05,0x00,0x01,0xff,0x89,0x99,0x3d,0x1d,0x00,0x00,
        0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82
    };
    static const unsigned char jpg[] = {0xff, 0xd8, 0xff, 0xd9};
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    assert(mz_zip_writer_init_file(&zip, path, 0));
    assert(mz_zip_writer_add_mem(&zip, "__MACOSX/._001.jpg", junk, sizeof(junk),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "._000.png", junk, sizeof(junk),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "002.jpg", jpg, sizeof(jpg),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "001.png", png, sizeof(png),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_finalize_archive(&zip));
    assert(mz_zip_writer_end(&zip));
}

static void make_fb2_gz(const char *path)
{
    static const char fb2[] =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<FictionBook xmlns=\"http://www.gribuser.ru/xml/fictionbook/2.0\""
        " xmlns:xl=\"http://www.w3.org/1999/xlink\">\n"
        "<description><title-info><coverpage>"
        "<!-- <image xl:href=\"#wrong.png\"/> -->"
        "<image xl:href=\"#cover.png\"/>"
        "</coverpage></title-info></description>\n"
        "<binary id=\"cover.png\" content-type=\"IMAGE/PNG\">"
        "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVQI12P4"
        "z8DwHwAFAAH/iZk9HQAAAABJRU5ErkJggg=="
        "</binary>\n"
        "</FictionBook>\n";
    size_t fb2_len = sizeof(fb2) - 1;
    size_t comp_len = 0;
    void *comp = tdefl_compress_mem_to_heap(fb2, fb2_len, &comp_len,
                                            TDEFL_DEFAULT_MAX_PROBES);
    assert(comp != NULL && comp_len > 0);
    unsigned char hdr[10] = {0x1f, 0x8b, 8, 0x08, 0, 0, 0, 0, 0, 3};
    static const char fname[] = "book.fb2";
    mz_uint32 crc = (mz_uint32)mz_crc32(MZ_CRC32_INIT,
                                        (const unsigned char *)fb2, fb2_len);
    mz_uint32 isize = (mz_uint32)fb2_len;
    unsigned char trailer[8] = {
        (unsigned char)(crc & 0xffu),
        (unsigned char)((crc >> 8) & 0xffu),
        (unsigned char)((crc >> 16) & 0xffu),
        (unsigned char)((crc >> 24) & 0xffu),
        (unsigned char)(isize & 0xffu),
        (unsigned char)((isize >> 8) & 0xffu),
        (unsigned char)((isize >> 16) & 0xffu),
        (unsigned char)((isize >> 24) & 0xffu)
    };
    FILE *f = fopen(path, "wb");
    assert(f);
    assert(fwrite(hdr, 1, sizeof(hdr), f) == sizeof(hdr));
    assert(fwrite(fname, 1, sizeof(fname), f) == sizeof(fname));
    assert(fwrite(comp, 1, comp_len, f) == comp_len);
    assert(fwrite(trailer, 1, sizeof(trailer), f) == sizeof(trailer));
    assert(fclose(f) == 0);
    mz_free(comp);
}

static void make_fb2_zip(const char *path)
{
    static const char fb2[] =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<FictionBook><description><title-info><coverpage>"
        "<image href=\"#cover.png\"/>"
        "</coverpage></title-info></description>\n"
        "<binary id=\"cover.png\" content-type=\"image/png\">"
        "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVQI12P4"
        "z8DwHwAFAAH/iZk9HQAAAABJRU5ErkJggg=="
        "</binary></FictionBook>\n";
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    assert(mz_zip_writer_init_file(&zip, path, 0));
    assert(mz_zip_writer_add_mem(&zip, "nested/story.fb2", fb2,
                                 sizeof(fb2) - 1, MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_finalize_archive(&zip));
    assert(mz_zip_writer_end(&zip));
}

int main(void)
{
    char explorer_path[128];
    char stats_path[128];
    char epub_path[128];
    char epub_name[64];
    char fb2_path[128];
    char fb2_name[64];
    char cbz_path[128];
    char cbz_name[64];
    char epub_pct_path[128];
    char epub_pct_name[64];
    char cbz_mac_path[128];
    char cbz_mac_name[64];
    char fb2_gz_path[128];
    char fb2_gz_name[64];
    char fb2_zip_path[128];
    char fb2_zip_name[64];
    char streak_stats_path[128];
    snprintf(explorer_path, sizeof(explorer_path), "/tmp/bs_model_%ld_explorer.db",
             (long)getpid());
    snprintf(stats_path, sizeof(stats_path), "/tmp/bs_model_%ld_stats.db",
             (long)getpid());
    snprintf(streak_stats_path, sizeof(streak_stats_path),
             "/tmp/bs_model_%ld_streak.db", (long)getpid());
    snprintf(epub_name, sizeof(epub_name), "bs_model_%ld.epub", (long)getpid());
    snprintf(epub_path, sizeof(epub_path), "/tmp/%s", epub_name);
    snprintf(fb2_name, sizeof(fb2_name), "bs_model_%ld.fb2", (long)getpid());
    snprintf(fb2_path, sizeof(fb2_path), "/tmp/%s", fb2_name);
    snprintf(cbz_name, sizeof(cbz_name), "bs_model_%ld.cbz", (long)getpid());
    snprintf(cbz_path, sizeof(cbz_path), "/tmp/%s", cbz_name);
    snprintf(epub_pct_name, sizeof(epub_pct_name), "bs_model_%ld_pct.epub",
             (long)getpid());
    snprintf(epub_pct_path, sizeof(epub_pct_path), "/tmp/%s", epub_pct_name);
    snprintf(cbz_mac_name, sizeof(cbz_mac_name), "bs_model_%ld_mac.cbz",
             (long)getpid());
    snprintf(cbz_mac_path, sizeof(cbz_mac_path), "/tmp/%s", cbz_mac_name);
    snprintf(fb2_gz_name, sizeof(fb2_gz_name), "bs_model_%ld.FB2.GZ",
             (long)getpid());
    snprintf(fb2_gz_path, sizeof(fb2_gz_path), "/tmp/%s", fb2_gz_name);
    snprintf(fb2_zip_name, sizeof(fb2_zip_name), "bs_model_%ld.fb2.zip",
             (long)getpid());
    snprintf(fb2_zip_path, sizeof(fb2_zip_path), "/tmp/%s", fb2_zip_name);
    unlink(explorer_path);
    unlink(stats_path);
    unlink(streak_stats_path);
    unlink(epub_path);
    unlink(fb2_path);
    unlink(cbz_path);
    unlink(epub_pct_path);
    unlink(cbz_mac_path);
    unlink(fb2_gz_path);
    unlink(fb2_zip_path);
    unlink("/tmp/bs_model_cache/covers/aa.png");
    unlink("/tmp/bs_model_cache/covers/dd.png");
    unlink("/tmp/bs_model_cache/covers/ee.png");
    unlink("/tmp/bs_model_cache/covers/ee.jpg");
    unlink("/tmp/bs_model_cache/covers/f1.png");
    unlink("/tmp/bs_model_cache/covers/f2.png");
    unlink("/tmp/bs_model_cache/covers/f3.png");
    unlink("/tmp/bs_model_cache/covers/f4.png");
    rmdir("/tmp/bs_model_cache/covers");
    unlink("/tmp/bs_model_cache/cbz-cover-fix");
    rmdir("/tmp/bs_model_cache");
    unlink("/tmp/bs_model_firmware_covers/1bb.png");
    rmdir("/tmp/bs_model_firmware_covers");
    assert(mkdir("/tmp/bs_model_cache", 0700) == 0);
    assert(mkdir("/tmp/bs_model_cache/covers", 0700) == 0);
    assert(mkdir("/tmp/bs_model_firmware_covers", 0700) == 0);
    setenv("TZ", "UTC", 1);
    tzset();

    sqlite3 *explorer = NULL;
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    sql(explorer,
        "CREATE TABLE books_impl(id INTEGER PRIMARY KEY,title TEXT,author TEXT);"
        "CREATE TABLE folders(id INTEGER PRIMARY KEY,name TEXT);"
        "CREATE TABLE files(book_id INTEGER,storageid INTEGER,fast_hash BLOB,"
        " folder_id INTEGER,filename TEXT,modification_time INTEGER);"
        "CREATE TABLE books_settings(bookid INTEGER,profileid INTEGER,position TEXT,"
        " position_ts INTEGER,cpage INTEGER,npage INTEGER,opentime INTEGER,"
        " completed INTEGER,completed_ts INTEGER);"
        "INSERT INTO folders VALUES(1,'/missing');"
        "INSERT INTO books_impl VALUES(1,'Alpha','Ada'),(2,'Beta','Bea'),"
        " (3,'Gamma','Gina');"
        "INSERT INTO files VALUES(1,1,x'aa',1,'alpha.epub',2),"
        " (2,1,x'bb',1,'beta.epub',2),"
        " (2,1,x'cc',1,'beta-old.epub',1),"
        " (3,1,x'dd',1,'gamma.fb2',3);"
        "INSERT INTO books_settings VALUES"
        " (1,1,'p',1700000060,25,100,1700000000,0,0),"
        " (2,1,'p',0,100,100,0,1,strftime('%s','2024-02-29 18:00:00')),"
        " (3,1,'p',1699999900,200,200,1699999800,1,strftime('%s','2024-01-15 10:00:00'));"
    );
    char update[2048];
    int un = snprintf(update, sizeof(update),
             "UPDATE folders SET name='/tmp';UPDATE files SET filename='%s'"
             " WHERE book_id=1;UPDATE files SET filename='%s'"
             " WHERE book_id=3;INSERT INTO files VALUES"
             " (99,1,x'ee',1,'%s',1)", epub_name, fb2_name, cbz_name);
    assert(un > 0 && (size_t)un < sizeof(update));
    sql(explorer, update);
    sqlite3_close(explorer);
    make_epub(epub_path);
    make_fb2(fb2_path);
    make_cbz(cbz_path);
    FILE *firmware_cover = fopen("/tmp/bs_model_firmware_covers/1bb.png", "wb");
    assert(firmware_cover);
    assert(fputs("cover", firmware_cover) >= 0);
    assert(fclose(firmware_cover) == 0);
    FILE *stale_cbz_cover = fopen("/tmp/bs_model_cache/covers/ee.jpg", "wb");
    assert(stale_cbz_cover);
    assert(fputs("stale", stale_cbz_cover) >= 0);
    assert(fclose(stale_cbz_cover) == 0);

    tracker setup;
    assert(tracker_init(&setup, stats_path, explorer_path) == 0);
    sql(setup.stats,
        "INSERT OR REPLACE INTO books"
        " (book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
        " VALUES(1,'Alpha','Ada','1aa',25,100,0,0,0),"
        " (2,'Beta','Bea','1bb',100,100,1,"
        "  strftime('%s','2024-02-29 18:00:00'),0),"
        " (3,'Gamma','Gina','1dd',200,200,1,"
        "  strftime('%s','2024-01-15 10:00:00'),0);"
        "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,"
        " pages_end,recovered) VALUES"
        " (1,strftime('%s','2024-02-28 11:50:00'),strftime('%s','2024-02-28 12:00:00'),"
        " 600,10,20,0),"
        " (2,strftime('%s','2024-02-29 17:58:00'),strftime('%s','2024-02-29 18:00:00'),"
        " 120,98,100,0);"
    );
    tracker_close(&setup);

    bs_error error;
    bs_context *context = NULL;
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    sql(explorer, "BEGIN EXCLUSIVE");
    assert(bs_context_open(&context, stats_path, explorer_path, &error) == 0);
    assert(access("/tmp/bs_model_cache/covers/ee.jpg", F_OK) == 0);
    assert(access("/tmp/bs_model_cache/cbz-cover-fix", F_OK) != 0);
    bs_context_close(context);
    sql(explorer, "ROLLBACK");
    sqlite3_close(explorer);

    context = NULL;
    assert(bs_context_open(&context, stats_path, explorer_path, &error) == 0);
    assert(access("/tmp/bs_model_cache/covers/ee.jpg", F_OK) != 0);
    assert(access("/tmp/bs_model_cache/cbz-cover-fix", F_OK) == 0);

    bs_overall overall;
    assert(bs_load_overall(context, &overall, &error) == 0);
    assert(overall.books_total == 3 && overall.books_finished == 2);

    bs_current_book current = only_reading_book(context, &error);
    assert(current.ok && current.percent == 25);
    assert(strcmp(current.title, "Alpha") == 0);
    assert(strcmp(current.author, "Ada") == 0);
    /* Alpha is at cpage=25/100 with 10 tracked pages (10->20 in 600s = 1 p/min):
     * 24 completed pages - 10 tracked = 14 untracked pages -> 840s prior. */
    assert(current.book_seconds == 600);
    assert(current.prior_seconds == 840);
    /* Book tracked from page 1 has no untracked prior time. */
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    sql(explorer, "UPDATE books_settings SET cpage=11 WHERE bookid=1");
    sqlite3_close(explorer);
    current = only_reading_book(context, &error);
    assert(current.prior_seconds == 0);
    /* Restore cpage=25 for remaining checks. */
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    sql(explorer, "UPDATE books_settings SET cpage=25 WHERE bookid=1");
    sqlite3_close(explorer);
    current = only_reading_book(context, &error);
    /* Our own cache is keyed by the hash alone, without the storage id: the
     * same book is indexed once per storage, so a key carrying it would give
     * one book two names and orphan the cached image whenever the row order
     * flips. The firmware's own cache below keeps the storage id, because the
     * firmware picks that name. */
    assert(strcmp(current.cover_path, "/tmp/bs_model_cache/covers/aa.png") == 0);
    assert(strstr(current.cover_path, "/1aa.png") == NULL);
    assert(access(current.cover_path, R_OK) == 0);

    /* CBZ metadata is not a page; use the first image in archive order. */
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    snprintf(update, sizeof(update),
             "UPDATE files SET fast_hash=x'ee',filename='%s' WHERE book_id=1",
             cbz_name);
    sql(explorer, update);
    sqlite3_close(explorer);
    current = only_reading_book(context, &error);
    assert(strcmp(current.cover_path, "/tmp/bs_model_cache/covers/ee.png") == 0);
    assert(access(current.cover_path, R_OK) == 0);
    FILE *broken_cbz = fopen(cbz_path, "wb");
    assert(broken_cbz);
    assert(fputs("not a zip", broken_cbz) >= 0);
    assert(fclose(broken_cbz) == 0);
    current = only_reading_book(context, &error);
    assert(strcmp(current.cover_path, "/tmp/bs_model_cache/covers/ee.png") == 0);
    assert(unlink(current.cover_path) == 0);
    current = only_reading_book(context, &error);
    assert(current.cover_path[0] == '\0');

    bs_year year;
    assert(bs_load_year(context, 2024, &year, &error) == 0);
    assert(year.days == 366 && year.start_weekday == 0);
    assert(year.days_read == 3 && year.best_streak == 2);
    assert(strcmp(year.best_streak_start, "2024-02-28") == 0);
    /* Raw 720 s plus Beta's completed-book estimate: 2 tracked pages in
     * 120 s (1 page/min), 98 untracked pages -> 5880 prior seconds. */
    assert(year.year_seconds == 6600);
    assert(year.books_finished == 2);
    /* AUD-606: lifetime_hours includes finished-book prior_seconds so
     * Lifetime >= This Year >= This Month (720 + 5880 = 6600 s = 1.8333 h). */
    assert(year.lifetime_hours * 3600.0 + 1.0 >= (double)year.year_seconds);
    assert(year.lifetime_hours > 1.83 && year.lifetime_hours < 1.84);
    assert(year.longest_streak == 2);
    assert(strcmp(year.longest_streak_start, "2024-02-28") == 0);

    /* A completed book spanning years allocates its prior estimate by the
     * recorded seconds in each local calendar year. Adding an equal 120 s
     * session in 2023 keeps 1 page/min: recorded 240 s, prior 5760 s. */
    {
        sqlite3 *stdb = NULL;
        assert(sqlite3_open(stats_path, &stdb) == SQLITE_OK);
        sql(stdb,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,"
            " pages_start,pages_end,recovered) VALUES"
            " (2,strftime('%s','2023-12-31 10:00:00'),"
            " strftime('%s','2023-12-31 10:02:00'),120,96,98,0)");
        sqlite3_close(stdb);
        assert(bs_load_year(context, 2024, &year, &error) == 0);
        assert(year.year_seconds == 3600);
        assert(bs_load_year(context, 2023, &year, &error) == 0);
        assert(year.year_seconds == 3000);
        assert(sqlite3_open(stats_path, &stdb) == SQLITE_OK);
        sql(stdb, "DELETE FROM sessions WHERE start_time < "
                  "strftime('%s','2024-01-01 00:00:00')");
        sqlite3_close(stdb);
        assert(bs_load_year(context, 2024, &year, &error) == 0);
        assert(year.year_seconds == 6600);
    }

    /* Cross-year streak (2023-12-30..2024-01-02 = 4 days) & same-day session
     * deduplication: longest_streak spans full history while year metrics stay
     * scoped to the requested calendar year. */
    {
        sqlite3 *stdb = NULL;
        assert(sqlite3_open(stats_path, &stdb) == SQLITE_OK);
        sql(stdb,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,recovered) VALUES"
            " (1,strftime('%s','2023-12-30 10:00:00'),strftime('%s','2023-12-30 10:10:00'),600,0),"
            " (1,strftime('%s','2023-12-30 18:00:00'),strftime('%s','2023-12-30 18:05:00'),300,0),"
            " (1,strftime('%s','2023-12-31 10:00:00'),strftime('%s','2023-12-31 10:10:00'),600,0),"
            " (1,strftime('%s','2024-01-01 10:00:00'),strftime('%s','2024-01-01 10:10:00'),600,0),"
            " (1,strftime('%s','2024-01-02 10:00:00'),strftime('%s','2024-01-02 10:10:00'),600,0)");
        sqlite3_close(stdb);

        assert(bs_load_year(context, 2024, &year, &error) == 0);
        assert(year.days_read == 5);
        /* Raw 1920 s plus the same 5880 s Beta estimate. */
        assert(year.year_seconds == 7800);
        assert(year.books_finished == 2);
        assert(year.longest_streak == 4);
        assert(strcmp(year.longest_streak_start, "2023-12-30") == 0);

        /* Clean up extra sessions so later assertions see original fixtures. */
        assert(sqlite3_open(stats_path, &stdb) == SQLITE_OK);
        sql(stdb, "DELETE FROM sessions WHERE start_time < strftime('%s','2024-02-01 00:00:00')");
        sqlite3_close(stdb);
    }

    bs_month month;
    assert(bs_load_month(context, 2024, 2, &month, &error) == 0);
    assert(month.days == 29 && month.first_weekday == 3);
    assert(month.day[27].seconds == 600 && month.day[27].book_count == 1);
    assert(month.day[28].seconds == 120 && month.day[28].book_count == 1);
    bs_month_free(&month);

    bs_reading_list done;
    assert(bs_load_completed_books(context, &done, &error) == 0);
    assert(done.count == 2);
    /* Completed shelf orders newest completion first: Beta (Feb 29), Gamma (Jan 15). */
    assert(strcmp(done.books[0].title, "Beta") == 0);
    assert(strcmp(done.books[0].cover_path,
                  "/tmp/bs_model_firmware_covers/1bb.png") == 0);
    assert(strcmp(done.books[1].title, "Gamma") == 0);
    /* FB2 cover was extracted via base64 decode */
    assert(access("/tmp/bs_model_cache/covers/dd.png", R_OK) == 0);
    assert(strcmp(done.books[1].cover_path,
                  "/tmp/bs_model_cache/covers/dd.png") == 0);
    bs_reading_list_free(&done);

    /* Returning a loan can remove every firmware row for it. Exact completion
     * dates, calendar sessions and remembered covers must survive locally. */
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    sql(explorer,
        "DELETE FROM files WHERE book_id IN (2,3);"
        "DELETE FROM books_settings WHERE bookid IN (2,3);"
        "DELETE FROM books_impl WHERE id IN (2,3)");
    sqlite3_close(explorer);

    assert(bs_load_overall(context, &overall, &error) == 0);
    assert(overall.books_finished == 2);
    assert(bs_load_year(context, 2024, &year, &error) == 0);
    assert(year.heat[14] == 2 && year.heat[59] == 2);
    assert(bs_load_month(context, 2024, 2, &month, &error) == 0);
    assert(month.day[28].book_count == 1);
    assert(strcmp(month.day[28].books[0].title, "Beta") == 0);
    assert(strcmp(month.day[28].books[0].cover_path,
                  "/tmp/bs_model_firmware_covers/1bb.png") == 0);
    bs_month_free(&month);
    assert(bs_load_completed_books(context, &done, &error) == 0);
    assert(done.count == 2);
    assert(strcmp(done.books[0].title, "Beta") == 0);
    assert(strcmp(done.books[0].cover_path,
                  "/tmp/bs_model_firmware_covers/1bb.png") == 0);
    assert(strcmp(done.books[1].title, "Gamma") == 0);
    assert(strcmp(done.books[1].cover_path,
                  "/tmp/bs_model_cache/covers/dd.png") == 0);
    bs_reading_list_free(&done);

    /* WP-05 regressions: .fb2.gz, .fb2.zip, EPUB %20 href + XML comments,
     * CBZ __MACOSX/._ skip, NULL filename, percent clamp, books_settings dedup,
     * same_book() non-collision ("Dune" vs "Dune Messiah"), unread desync,
     * multi-book 40s+40s Calendar day, multi-digit storageid & safe_cache_key,
     * bs_load_year() graceful degradation, and future-date / >366d streak. */
    make_fb2_gz(fb2_gz_path);
    make_fb2_zip(fb2_zip_path);
    make_epub_percent(epub_pct_path);
    make_cbz_macosx(cbz_mac_path);

    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    un = snprintf(update, sizeof(update),
             "INSERT INTO books_impl VALUES"
             " (10,'GzBook','Author'),(11,'ZipBook','Author'),"
             " (12,'PctBook','Author'),(13,'MacCbz','Author'),"
             " (14,'NullFile','Author'),(15,'PdfBook','Author'),"
             " (20,'Dune','Frank Herbert'),(21,'Dune Messiah','Frank Herbert'),"
             " (50,'UnmarkedUnread','Author');"
             "INSERT INTO files VALUES"
             " (10,1,x'f1',1,'%s',10),(11,1,x'f2',1,'%s',10),"
             " (12,1,x'f3',1,'%s',10),(13,1,x'f4',1,'%s',10),"
             " (14,1,x'f5',1,NULL,10),(15,1,x'f6',1,'manual.pdf',10),"
             " (20,1,x'a1',1,'dune.epub',10),(21,1,x'a2',1,'dune2.epub',10),"
             " (50,1,x'a3',1,'unread.epub',10);",
             fb2_gz_name, fb2_zip_name, epub_pct_name, cbz_mac_name);
    assert(un > 0 && (size_t)un < sizeof(update));
    sql(explorer, update);
    sql(explorer,
        "INSERT INTO books_settings VALUES"
        " (10,1,'p',1710000100,150,100,1710000010,0,0),"
        " (10,2,'p',1710000100,10,100,1710000010,0,0),"
        " (11,1,'p',1710000100,-5,100,1710000009,0,0),"
        " (12,1,'p',1710000100,50,100,1710000008,0,0),"
        " (13,1,'p',1710000100,50,100,1710000007,0,0),"
        " (14,1,'p',1710000100,10,100,1710000006,0,0),"
        " (15,1,'p',1710000100,10,100,1710000005,0,0),"
        " (20,1,'p',0,100,100,0,1,strftime('%s','2025-03-10 12:00:00')),"
        " (21,1,'p',0,100,100,0,1,strftime('%s','2025-03-11 12:00:00')),"
        " (50,1,'p',0,10,100,0,0,0);");
    sqlite3_close(explorer);

    /* Reading list: deduped books_settings (id 10 once with profile 1 cpage=150),
     * percent clamped to [0, 100], .fb2.gz / .fb2.zip / %20 EPUB / __MACOSX CBZ
     * extracted cleanly, NULL filename & .pdf do not crash or mis-extract. */
    bs_reading_list reading;
    assert(bs_load_reading_books(context, &reading, &error) == 0);
    assert(reading.count == 7); /* ids 10,11,12,13,14,15 + original id 1 */
    assert(strcmp(reading.books[0].title, "GzBook") == 0);
    assert(reading.books[0].percent == 100);
    assert(reading.books[0].left_seconds == 0);
    assert(strcmp(reading.books[0].cover_path,
                  "/tmp/bs_model_cache/covers/f1.png") == 0);
    assert(access("/tmp/bs_model_cache/covers/f1.png", R_OK) == 0);
    assert(strcmp(reading.books[1].title, "ZipBook") == 0);
    assert(reading.books[1].percent == 0);
    assert(strcmp(reading.books[1].cover_path,
                  "/tmp/bs_model_cache/covers/f2.png") == 0);
    assert(strcmp(reading.books[2].title, "PctBook") == 0);
    assert(strcmp(reading.books[2].cover_path,
                  "/tmp/bs_model_cache/covers/f3.png") == 0);
    assert(strcmp(reading.books[3].title, "MacCbz") == 0);
    assert(strcmp(reading.books[3].cover_path,
                  "/tmp/bs_model_cache/covers/f4.png") == 0);
    assert(strcmp(reading.books[4].title, "NullFile") == 0);
    assert(reading.books[4].cover_path[0] == '\0');
    assert(strcmp(reading.books[5].title, "PdfBook") == 0);
    assert(reading.books[5].cover_path[0] == '\0');
    bs_reading_list_free(&reading);

    /* Unread desync + same_book() non-collision ("Dune" vs "Dune Messiah")
     * + multi-digit storageid cover & tainted cover key rejection. */
    {
        sqlite3 *stdb = NULL;
        assert(sqlite3_open(stats_path, &stdb) == SQLITE_OK);
        sql(stdb,
            "INSERT OR REPLACE INTO books"
            " (book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
            " VALUES"
            " (10,'GzBook','Author','',100,100,0,0,0),"
            " (11,'ZipBook','Author','',100,100,0,0,0),"
            " (50,'UnmarkedUnread','Author','',100,100,1,"
            "  strftime('%s','2025-03-12 12:00:00'),0),"
            " (60,'MultiDigitStorage','Author','12dd',100,100,1,"
            "  strftime('%s','2025-04-01 12:00:00'),0),"
            " (61,'BadKeyBook','Author','../evil',100,100,1,"
            "  strftime('%s','2025-04-02 12:00:00'),0);"
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,recovered)"
            " VALUES"
            " (10,strftime('%s','2024-02-10 10:00:00'),strftime('%s','2024-02-10 10:00:40'),40,0),"
            " (11,strftime('%s','2024-02-10 11:00:00'),strftime('%s','2024-02-10 11:00:40'),40,0),"
            " (10,strftime('%s','2024-02-11 10:00:00'),strftime('%s','2024-02-11 10:00:20'),20,0),"
            " (11,strftime('%s','2024-02-11 11:00:00'),strftime('%s','2024-02-11 11:00:20'),20,0);");
        sqlite3_close(stdb);
    }
    assert(bs_load_completed_books(context, &done, &error) == 0);
    /* 6 completed books total (newest first): BadKeyBook, MultiDigitStorage,
     * Dune Messiah, Dune, Beta, Gamma. UnmarkedUnread must be excluded! */
    assert(done.count == 6);
    assert(strcmp(done.books[0].title, "BadKeyBook") == 0);
    assert(done.books[0].cover_path[0] == '\0');
    assert(strcmp(done.books[1].title, "MultiDigitStorage") == 0);
    assert(strcmp(done.books[1].cover_path,
                  "/tmp/bs_model_cache/covers/dd.png") == 0);
    assert(strcmp(done.books[2].title, "Dune Messiah") == 0);
    assert(strcmp(done.books[3].title, "Dune") == 0);
    bs_reading_list_free(&done);

    /* Calendar multi-book 40s + 40s = 80s day qualifies; 20s + 20s = 40s does not. */
    assert(bs_load_month(context, 2024, 2, &month, &error) == 0);
    assert(month.day[9].seconds == 80 && month.day[9].book_count == 2);
    assert(month.day[10].seconds == 0 && month.day[10].book_count == 0);
    bs_month_free(&month);

    /* bs_load_year() degrades gracefully when explorer-3.db is unavailable. */
    {
        bs_context *local_ctx = NULL;
        assert(bs_context_open(&local_ctx, stats_path,
                               "/tmp/bs_model_nonexistent_explorer.db",
                               &error) == 0);
        assert(bs_load_year(local_ctx, 2024, &year, &error) == 0);
        assert(year.books_finished == 2);
        assert(year.heat[40] == 1); /* 2024-02-10 (day 41): 40s + 40s >= 60s */
        assert(year.heat[41] == 0); /* 2024-02-11 (day 42): 20s + 20s < 60s */
        bs_context_close(local_ctx);
    }

    /* AUD-025 / AUD-304: future-dated and recovered=1 sessions must not break
     * current streak or inflate Streak/Calendar/Overview totals, and streaks
     * longer than 366 days must not be truncated by LIMIT 366. */
    {
        tracker st_tr;
        assert(tracker_init(&st_tr, streak_stats_path, explorer_path) == 0);
        sql(st_tr.stats,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,recovered)"
            " VALUES"
            " (1,strftime('%s','now'),strftime('%s','now'),120,0),"
            " (1,strftime('%s','now','-1 days'),strftime('%s','now','-1 days'),120,0),"
            " (1,strftime('%s','now','+5 days'),strftime('%s','now','+5 days'),300,0),"
            " (1,strftime('%s','now','-60 seconds'),strftime('%s','now','-30 seconds'),900,1);");
        overall_stats os;
        assert(stats_overall(st_tr.stats, &os) == 0);
        assert(os.streak_days == 2);
        assert(os.today_secs == 120);
        assert(os.total_hours > 0.066 && os.total_hours < 0.067); /* 240 s only */

        bs_context *st_ctx = NULL;
        assert(bs_context_open(&st_ctx, streak_stats_path,
                               "/tmp/bs_model_nonexistent_explorer.db",
                               &error) == 0);
        time_t now_t = time(NULL);
        struct tm now_tm;
        assert(localtime_r(&now_t, &now_tm) != NULL);
        int cur_y = now_tm.tm_year + 1900;
        int cur_m = now_tm.tm_mon + 1;
        bs_year cur_yr;
        assert(bs_load_year(st_ctx, cur_y, &cur_yr, &error) == 0);
        /* Neither the +5 days (300 s) nor recovered=1 (900 s) rows may inflate
         * year_seconds or month_seconds. Yesterday could cross a month/year
         * boundary, so valid measured seconds in cur_y are 120 or 240. */
        assert(cur_yr.year_seconds == 120 || cur_yr.year_seconds == 240);
        assert(cur_yr.month_seconds == 120 || cur_yr.month_seconds == 240);
        bs_month cur_mon;
        assert(bs_load_month(st_ctx, cur_y, cur_m, &cur_mon, &error) == 0);
        int64_t mon_sum = 0;
        for (int d = 0; d < cur_mon.days; ++d)
            mon_sum += cur_mon.day[d].seconds;
        assert(mon_sum == cur_yr.month_seconds);
        bs_month_free(&cur_mon);

        /* Daily series future-date & recovered=1 guard + clamp to today. */
        bs_daily_series future_ds;
        assert(bs_load_daily_series(st_ctx, "2099-12-31", 7, &future_ds, &error) == 0);
        assert(future_ds.count == 7);
        assert(future_ds.can_advance == 0);
        assert(future_ds.next_end_date[0] == '\0');
        assert(future_ds.total_seconds == 240);
        assert(future_ds.active_days == 2);
        assert(future_ds.days[6].seconds == 120);
        assert(future_ds.days[5].seconds == 120);

        bs_context_close(st_ctx);

        sql(st_tr.stats, "DELETE FROM sessions");
        sql(st_tr.stats,
            "WITH RECURSIVE d(n) AS (SELECT 0 UNION ALL SELECT n+1 FROM d WHERE n<369)"
            " INSERT INTO sessions(book_id,start_time,end_time,active_seconds,recovered)"
            " SELECT 1, strftime('%s','now','-'||n||' days'),"
            "           strftime('%s','now','-'||n||' days'), 120, 0 FROM d;");
        assert(stats_overall(st_tr.stats, &os) == 0);
        assert(os.streak_days == 370);
        tracker_close(&st_tr);
    }

    /* Completed-screen manga cover regressions:
     * (1) KCC/manga EPUB with numbered images and no "cover" id/href/meta,
     * (2) EPUB where <meta name="cover"> points to cover.xhtml + stale bad .img,
     * (3) Windows-packed CBZ with backslash entry paths + NULL fast_hash,
     * (4) Firmware .jpg cover fallback when file cannot be extracted (.cbr). */
    {
        static const unsigned char png1[] = {
            0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,
            0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,
            0x08,0x06,0x00,0x00,0x00,0x1f,0x15,0xc4,0x89,0x00,0x00,0x00,
            0x0d,0x49,0x44,0x41,0x54,0x08,0xd7,0x63,0xf8,0xcf,0xc0,0xf0,
            0x1f,0x00,0x05,0x00,0x01,0xff,0x89,0x99,0x3d,0x1d,0x00,0x00,
            0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82
        };
        static const unsigned char jpg1[] = {0xff, 0xd8, 0xff, 0xe0, 0x00, 0x10, 0xff, 0xd9};
        const char *kcc_epub = "/tmp/bs_model_medalist7.epub";
        const char *xhtml_epub = "/tmp/bs_model_medalist8.epub";
        const char *win_cbz = "/tmp/bs_model_medalist5.cbz";
        unlink(kcc_epub);
        unlink(xhtml_epub);
        unlink(win_cbz);
        unlink("/tmp/bs_model_cache/covers/70.jpg");
        unlink("/tmp/bs_model_cache/covers/71.png");
        unlink("/tmp/bs_model_cache/covers/71.img");
        unlink("/tmp/bs_model_cache/covers/book_72.jpg");
        unlink("/tmp/bs_model_firmware_covers/173.jpg");

        /* (1) KCC manga EPUB */
        {
            static const char cont[] =
                "<container><rootfiles><rootfile full-path='OEBPS/content.opf'/>"
                "</rootfiles></container>";
            static const char opf[] =
                "<package><manifest>"
                "<item id='p1' href='Images/0001.jpg' media-type='image/jpeg'/>"
                "<item id='p2' href='Images/0002.jpg' media-type='image/jpeg'/>"
                "</manifest></package>";
            mz_zip_archive z;
            memset(&z, 0, sizeof(z));
            assert(mz_zip_writer_init_file(&z, kcc_epub, 0));
            assert(mz_zip_writer_add_mem(&z, "META-INF/container.xml", cont, sizeof(cont) - 1, MZ_DEFAULT_COMPRESSION));
            assert(mz_zip_writer_add_mem(&z, "OEBPS/content.opf", opf, sizeof(opf) - 1, MZ_DEFAULT_COMPRESSION));
            assert(mz_zip_writer_add_mem(&z, "OEBPS/Images/0001.jpg", jpg1, sizeof(jpg1), MZ_DEFAULT_COMPRESSION));
            assert(mz_zip_writer_finalize_archive(&z));
            assert(mz_zip_writer_end(&z));
        }

        /* (2) XHTML cover wrapper + stale invalid cached .img */
        {
            static const char cont[] =
                "<container><rootfiles><rootfile full-path='OEBPS/content.opf'/>"
                "</rootfiles></container>";
            static const char opf[] =
                "<package><metadata><meta name='cover' content='cover_doc'/></metadata>"
                "<manifest>"
                "<item id='cover_doc' href='Text/cover.xhtml' media-type='application/xhtml+xml'/>"
                "<item id='img0' href='Images/front.png' media-type='image/png'/>"
                "</manifest></package>";
            static const char xhtml[] =
                "<html><body><img src='../Images/front.png'/></body></html>";
            mz_zip_archive z;
            memset(&z, 0, sizeof(z));
            assert(mz_zip_writer_init_file(&z, xhtml_epub, 0));
            assert(mz_zip_writer_add_mem(&z, "META-INF/container.xml", cont, sizeof(cont) - 1, MZ_DEFAULT_COMPRESSION));
            assert(mz_zip_writer_add_mem(&z, "OEBPS/content.opf", opf, sizeof(opf) - 1, MZ_DEFAULT_COMPRESSION));
            assert(mz_zip_writer_add_mem(&z, "OEBPS/Text/cover.xhtml", xhtml, sizeof(xhtml) - 1, MZ_DEFAULT_COMPRESSION));
            assert(mz_zip_writer_add_mem(&z, "OEBPS/Images/front.png", png1, sizeof(png1), MZ_DEFAULT_COMPRESSION));
            assert(mz_zip_writer_finalize_archive(&z));
            assert(mz_zip_writer_end(&z));

            FILE *bad = fopen("/tmp/bs_model_cache/covers/71.img", "wb");
            assert(bad);
            assert(fputs("<html>not an image</html>", bad) >= 0);
            assert(fclose(bad) == 0);
        }

        /* (3) Windows backslash CBZ */
        {
            mz_zip_archive z;
            memset(&z, 0, sizeof(z));
            assert(mz_zip_writer_init_file(&z, win_cbz, 0));
            assert(mz_zip_writer_add_mem(&z, "Medalist v05\\001.jpg", jpg1, sizeof(jpg1), MZ_DEFAULT_COMPRESSION));
            assert(mz_zip_writer_finalize_archive(&z));
            assert(mz_zip_writer_end(&z));
        }

        /* (4) Firmware .jpg cover */
        {
            FILE *fw = fopen("/tmp/bs_model_firmware_covers/173.jpg", "wb");
            assert(fw);
            assert(fwrite(jpg1, 1, sizeof(jpg1), fw) == sizeof(jpg1));
            assert(fclose(fw) == 0);
        }

        assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
        sql(explorer,
            "INSERT INTO books_impl VALUES"
            " (70,'Medalist Vol. 7','Tsurumaikada'),"
            " (71,'Medalist Vol. 8','Tsurumaikada'),"
            " (72,'Medalist v05','Tsurumaikada'),"
            " (73,'Medalist Vol. 6','Tsurumaikada'),"
            " (74,'Medalist Vol. 9','Tsurumaikada'),"
            " (75,'Medalist Vol. 09','Tsurumaikada');"
            "INSERT INTO files VALUES"
            " (70,1,x'70',1,'bs_model_medalist7.epub',10),"
            " (71,1,x'71',1,'bs_model_medalist8.epub',10),"
            " (72,1,NULL,1,'bs_model_medalist5.cbz',10),"
            " (73,1,x'73',1,'bs_model_medalist6.cbr',10),"
            " (75,1,x'75',1,'bs_model_medalist7.epub',10);"
            "INSERT INTO books_settings VALUES"
            " (70,1,'p',0,193,193,0,1,strftime('%s','2026-12-27 10:00:00')),"
            " (71,1,'p',0,179,179,0,1,strftime('%s','2026-12-27 11:00:00')),"
            " (72,1,'p',0,170,170,0,1,strftime('%s','2026-12-27 12:00:00')),"
            " (73,1,'p',0,180,180,0,1,strftime('%s','2026-12-27 13:00:00')),"
            " (74,1,'p',0,185,185,0,1,strftime('%s','2026-12-27 14:00:00'));");
        sqlite3_close(explorer);

        bs_reading_list mdone;
        assert(bs_load_completed_books(context, &mdone, &error) == 0);
        int found70 = 0, found71 = 0, found72 = 0, found73 = 0, found74 = 0;
        for (size_t i = 0; i < mdone.count; ++i) {
            if (strcmp(mdone.books[i].title, "Medalist Vol. 7") == 0) {
                assert(strcmp(mdone.books[i].cover_path, "/tmp/bs_model_cache/covers/70.jpg") == 0);
                found70 = 1;
            } else if (strcmp(mdone.books[i].title, "Medalist Vol. 8") == 0) {
                assert(strcmp(mdone.books[i].cover_path, "/tmp/bs_model_cache/covers/71.png") == 0);
                assert(access("/tmp/bs_model_cache/covers/71.img", F_OK) != 0);
                found71 = 1;
            } else if (strcmp(mdone.books[i].title, "Medalist v05") == 0) {
                assert(strcmp(mdone.books[i].cover_path, "/tmp/bs_model_cache/covers/book_72.jpg") == 0);
                found72 = 1;
            } else if (strcmp(mdone.books[i].title, "Medalist Vol. 6") == 0) {
                assert(strcmp(mdone.books[i].cover_path, "/tmp/bs_model_firmware_covers/173.jpg") == 0);
                found73 = 1;
            } else if (strcmp(mdone.books[i].title, "Medalist Vol. 9") == 0) {
                assert(strcmp(mdone.books[i].cover_path, "/tmp/bs_model_cache/covers/75.jpg") == 0);
                found74 = 1;
            }
        }
        assert(found70 && found71 && found72 && found73 && found74);
        bs_reading_list_free(&mdone);

        unlink(kcc_epub);
        unlink(xhtml_epub);
        unlink(win_cbz);
        unlink("/tmp/bs_model_cache/covers/70.jpg");
        unlink("/tmp/bs_model_cache/covers/71.png");
        unlink("/tmp/bs_model_cache/covers/book_72.jpg");
        unlink("/tmp/bs_model_cache/covers/75.jpg");
        unlink("/tmp/bs_model_firmware_covers/173.jpg");
    }

    /* bs_load_daily_series(): cross-year, leap-year, 60s threshold, 0s
     * completion day, missing explorer.db, and invalid-input validation. */
    {
        sqlite3 *stdb = NULL;
        assert(sqlite3_open(stats_path, &stdb) == SQLITE_OK);
        sql(stdb,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,recovered) VALUES"
            " (1,strftime('%s','2023-12-30 10:00:00'),strftime('%s','2023-12-30 10:10:00'),600,0),"
            " (1,strftime('%s','2023-12-30 18:00:00'),strftime('%s','2023-12-30 18:05:00'),300,0),"
            " (1,strftime('%s','2023-12-31 10:00:00'),strftime('%s','2023-12-31 10:10:00'),600,0),"
            " (1,strftime('%s','2024-01-01 10:00:00'),strftime('%s','2024-01-01 10:10:00'),600,0),"
            " (1,strftime('%s','2024-01-02 10:00:00'),strftime('%s','2024-01-02 10:10:00'),600,0);");
        sqlite3_close(stdb);

        bs_daily_series ds;
        /* Cross-year window: 2023-12-28 .. 2024-01-03 */
        assert(bs_load_daily_series(context, "2024-01-03", 7, &ds, &error) == 0);
        assert(ds.count == 7);
        assert(strcmp(ds.start_date, "2023-12-28") == 0);
        assert(strcmp(ds.end_date, "2024-01-03") == 0);
        assert(strcmp(ds.prev_end_date, "2023-12-27") == 0);
        assert(ds.can_retreat == 1 && ds.can_advance == 1);
        assert(ds.days[0].year == 2023 && ds.days[0].month == 12 && ds.days[0].day == 28);
        assert(ds.days[4].year == 2024 && ds.days[4].month == 1 && ds.days[4].day == 1);
        assert(ds.days[4].weekday == 0); /* 2024-01-01 is Monday */
        assert(ds.active_days == 4);
        assert(ds.total_seconds == 2700);
        assert(ds.max_seconds == 900);

        /* Leap-year Feb 28 / Feb 29 window */
        assert(bs_load_daily_series(context, "2024-03-02", 7, &ds, &error) == 0);
        assert(strcmp(ds.start_date, "2024-02-25") == 0);
        assert(ds.days[3].month == 2 && ds.days[3].day == 28 && ds.days[3].seconds == 600);
        assert(ds.days[4].month == 2 && ds.days[4].day == 29 && ds.days[4].seconds == 120);
        assert(ds.days[5].month == 3 && ds.days[5].day == 1 && ds.days[5].seconds == 0);

        /* 60s daily threshold (2024-02-10: 40+40=80 qualifies; 2024-02-11: 20+20=40 -> 0) */
        assert(bs_load_daily_series(context, "2024-02-12", 7, &ds, &error) == 0);
        assert(ds.days[4].day == 10 && ds.days[4].seconds == 80);
        assert(ds.days[5].day == 11 && ds.days[5].seconds == 0);

        /* 0-second book completion day (Gamma on 2024-01-15) must stay 0s */
        assert(bs_load_daily_series(context, "2024-01-16", 7, &ds, &error) == 0);
        assert(ds.days[5].day == 15 && ds.days[5].seconds == 0);

        /* Graceful degradation without explorer-3.db + invalid inputs */
        bs_context *local_ctx = NULL;
        assert(bs_context_open(&local_ctx, stats_path,
                               "/tmp/bs_model_nonexistent_explorer.db",
                               &error) == 0);
        assert(bs_load_daily_series(local_ctx, "2024-01-03", 7, &ds, &error) == 0);
        assert(ds.total_seconds == 2700);
        assert(bs_load_daily_series(local_ctx, "2024-01-03", 0, &ds, &error) != 0);
        assert(bs_load_daily_series(local_ctx, "2024-01-03", 32, &ds, &error) != 0);
        assert(bs_load_daily_series(local_ctx, "2024-02-30", 7, &ds, &error) != 0);
        assert(bs_load_daily_series(local_ctx, "1969-12-31", 7, &ds, &error) != 0);
        bs_context_close(local_ctx);
    }

    /* Global total_pages_turned + Lifetime Rhythm (4 time-of-day buckets,
     * Largest-Remainder sum == 100%, wraparound 23:00-01:00 peak, empty DB,
     * and exclusion of recovered=1, future-dated, and backward-page rows). */
    {
        char rhythm_path[128];
        snprintf(rhythm_path, sizeof(rhythm_path), "/tmp/bs_model_%ld_rhythm.db",
                 (long)getpid());
        unlink(rhythm_path);

        tracker rtr;
        assert(tracker_init(&rtr, rhythm_path, explorer_path) == 0);

        /* Empty DB baseline */
        overall_stats os;
        assert(stats_overall(rtr.stats, &os) == 0);
        assert(os.total_pages_turned == 0);
        assert(os.has_rhythm == 0);
        assert(os.peak_hour_start == -1);
        for (int b = 0; b < 4; ++b)
            assert(os.rhythm_pct[b] == 0);

        /* Seed sessions in UTC (TZ=UTC set at top of main):
         * - Morning 09:00..09:10:     600s, +15 pages
         * - Afternoon 14:00..14:15:   500s, +25 pages
         * - Afternoon 14:20..14:25:   100s, backward 50->40 (must not subtract)
         * - Evening 19:00..19:10:     600s, +10 pages
         * - Night 23:20..23:40:       700s, +20 pages  (hr=23)
         * - Night 00:20..00:40:       500s, +30 pages  (hr=0 -> pair 23+0 = 1200s peak!)
         * - recovered=1 at 10:05:     9000s, +999 pages (must be excluded)
         * - Future date at +5 days:   9000s, +888 pages (must be excluded)
         * Valid total_pages_turned = 15 + 25 + 10 + 20 + 30 = 100.
         * Valid rhythm seconds = 600 + 600 + 600 + 1200 = 3000:
         *   Morning=20%, Afternoon=20%, Evening=20%, Night=40%. */
        sql(rtr.stats,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,"
            " pages_start,pages_end,recovered) VALUES"
            " (1,strftime('%s','2024-05-01 09:00:00'),strftime('%s','2024-05-01 09:10:00'),600,10,25,0),"
            " (1,strftime('%s','2024-05-01 14:00:00'),strftime('%s','2024-05-01 14:15:00'),500,25,50,0),"
            " (1,strftime('%s','2024-05-01 14:20:00'),strftime('%s','2024-05-01 14:25:00'),100,50,40,0),"
            " (2,strftime('%s','2024-05-02 19:00:00'),strftime('%s','2024-05-02 19:10:00'),600,1,11,0),"
            " (2,strftime('%s','2024-05-02 23:20:00'),strftime('%s','2024-05-02 23:40:00'),700,11,31,0),"
            " (2,strftime('%s','2024-05-03 00:20:00'),strftime('%s','2024-05-03 00:40:00'),500,31,61,0),"
            " (1,strftime('%s','2024-05-03 10:05:00'),strftime('%s','2024-05-03 10:35:00'),9000,1,1000,1),"
            " (1,strftime('%s','now','+5 days'),strftime('%s','now','+5 days'),9000,1,889,0);");

        bs_context *rctx = NULL;
        assert(bs_context_open(&rctx, rhythm_path, explorer_path, &error) == 0);
        bs_overall rov;
        assert(bs_load_overall(rctx, &rov, &error) == 0);
        assert(rov.total_pages_turned == 100);
        assert(rov.has_rhythm == 1);
        assert(rov.rhythm_pct[0] == 20);
        assert(rov.rhythm_pct[1] == 20);
        assert(rov.rhythm_pct[2] == 20);
        assert(rov.rhythm_pct[3] == 40);
        assert(rov.rhythm_pct[0] + rov.rhythm_pct[1]
               + rov.rhythm_pct[2] + rov.rhythm_pct[3] == 100);
        assert(rov.peak_hour_start == 23);

        /* Largest-Remainder rounding check: 3 equal buckets (1/3 each -> 34+33+33 = 100) */
        sql(rtr.stats, "DELETE FROM sessions");
        sql(rtr.stats,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,"
            " pages_start,pages_end,recovered) VALUES"
            " (1,strftime('%s','2024-05-01 08:00:00'),strftime('%s','2024-05-01 08:10:00'),100,1,5,0),"
            " (1,strftime('%s','2024-05-01 13:00:00'),strftime('%s','2024-05-01 13:10:00'),100,5,10,0),"
            " (1,strftime('%s','2024-05-01 20:00:00'),strftime('%s','2024-05-01 20:10:00'),100,10,20,0);");
        assert(bs_load_overall(rctx, &rov, &error) == 0);
        assert(rov.total_pages_turned == 19);
        assert(rov.has_rhythm == 1);
        assert(rov.rhythm_pct[0] + rov.rhythm_pct[1]
               + rov.rhythm_pct[2] + rov.rhythm_pct[3] == 100);
        assert(rov.rhythm_pct[3] == 0);

        /* Brief <= 10 s book opens today must NOT count in Read Today
         * (overall.today_secs or per-book today_seconds), while split rows on
         * the same book summing > 10 s DO count (AUD-607). */
        sql(rtr.stats, "DELETE FROM sessions");
        sql(rtr.stats,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,recovered) VALUES"
            " (1,strftime('%s','now','-2 seconds'),strftime('%s','now'),2,0),"
            " (2,strftime('%s','now','-10 seconds'),strftime('%s','now'),10,0);");
        assert(stats_overall(rtr.stats, &os) == 0);
        assert(os.today_secs == 0);
        int book_today = -1;
        assert(stats_book_activity(rtr.stats, 1, &book_today, NULL, NULL, NULL) == 0);
        assert(book_today == 0);

        /* Adding a 5 s split tail on book 2 -> 10 + 5 = 15 s (> 10 s) counts! */
        sql(rtr.stats,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,recovered) VALUES"
            " (2,strftime('%s','now','-5 seconds'),strftime('%s','now'),5,0);");
        assert(stats_overall(rtr.stats, &os) == 0);
        assert(os.today_secs == 15);
        assert(stats_book_activity(rtr.stats, 2, &book_today, NULL, NULL, NULL) == 0);
        assert(book_today == 15);

        sql(rtr.stats,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,recovered) VALUES"
            " (1,strftime('%s','now','-11 seconds'),strftime('%s','now'),11,0);");
        assert(stats_overall(rtr.stats, &os) == 0);
        assert(os.today_secs == 28);
        assert(stats_book_activity(rtr.stats, 1, &book_today, NULL, NULL, NULL) == 0);
        assert(book_today == 13);

        /* Regression: both in-progress and completed books with < 3 tracked
         * pages use all-books fallback pace, and bs_load_top_reading_book()
         * matches bs_load_reading_books().books[0]. */
        sql(rtr.stats, "DELETE FROM sessions; DELETE FROM books;");
        sql(rtr.stats,
            "INSERT INTO books(book_id,title,author,npage) VALUES"
            " (1,'Alpha','A',100),(99,'NewBook','N',163);");
        sql(rtr.stats,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,"
            " pages_start,pages_end,recovered) VALUES"
            " (1,strftime('%s','2024-05-01 10:00:00'),strftime('%s','2024-05-01 11:00:00'),3600,1,31,0),"
            " (99,strftime('%s','2024-05-02 10:00:00'),strftime('%s','2024-05-02 11:00:00'),3600,7,8,0);");
        assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
        sql(explorer,
            "INSERT INTO books_impl(id,title,author) VALUES (99,'NewBook','N');"
            "INSERT INTO files VALUES (99,1,x'99',1,'newbook.epub',10);"
            "INSERT INTO books_settings VALUES"
            " (99,1,'p',1710000900,8,163,1710000900,0,0);");
        sqlite3_close(explorer);
        bs_reading_list new_list;
        assert(bs_load_reading_books(rctx, &new_list, &error) == 0);
        assert(new_list.count > 0);
        bs_current_book top_single;
        int top_found = 0;
        assert(bs_load_top_reading_book(rctx, &top_single, &top_found, &error) == 0);
        assert(top_found == 1);
        assert(top_single.book_id == new_list.books[0].book_id);
        assert(top_single.left_seconds == new_list.books[0].left_seconds);
        const bs_current_book *nb = NULL;
        for (size_t i = 0; i < new_list.count; ++i) {
            if (new_list.books[i].book_id == 99) {
                nb = &new_list.books[i];
                break;
            }
        }
        assert(nb != NULL);
        assert(nb->left_seconds > 30000 && nb->left_seconds < 40000);
        bs_reading_list_free(&new_list);

        bs_context_close(rctx);
        tracker_close(&rtr);
        unlink(rhythm_path);
    }

    bs_context_close(context);
    unlink("/tmp/bs_model_cache/covers/aa.png");
    unlink("/tmp/bs_model_cache/covers/dd.png");
    unlink("/tmp/bs_model_cache/covers/ee.png");
    unlink("/tmp/bs_model_cache/covers/ee.jpg");
    unlink("/tmp/bs_model_cache/covers/f1.png");
    unlink("/tmp/bs_model_cache/covers/f2.png");
    unlink("/tmp/bs_model_cache/covers/f3.png");
    unlink("/tmp/bs_model_cache/covers/f4.png");
    rmdir("/tmp/bs_model_cache/covers");
    unlink("/tmp/bs_model_cache/cbz-cover-fix");
    rmdir("/tmp/bs_model_cache");
    unlink("/tmp/bs_model_firmware_covers/1bb.png");
    rmdir("/tmp/bs_model_firmware_covers");
    unlink(epub_path);
    unlink(fb2_path);
    unlink(cbz_path);
    unlink(epub_pct_path);
    unlink(cbz_mac_path);
    unlink(fb2_gz_path);
    unlink(fb2_zip_path);
    unlink(explorer_path);
    unlink(stats_path);
    unlink(streak_stats_path);
    puts("all stats-model tests ok");
    return 0;
}
