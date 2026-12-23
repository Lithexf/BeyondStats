#define _GNU_SOURCE
#include "autostart.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define ROOT "/tmp/bs_autostart_test"
#define CONFIG_DIR ROOT "/config"
#define BIN_DIR ROOT "/bin"
#define MOCK_BIN_DIR ROOT "/mock-bin"
#define STATS_PATH ROOT "/stats"
#define CONFIG_PATH CONFIG_DIR "/extensions.cfg"
#define SYSTEM_CONFIG_PATH CONFIG_DIR "/system-extensions.cfg"
#define BACKUP_PATH CONFIG_DIR "/extensions.cfg.backup"
#define HANDLER_PATH_TEST BIN_DIR "/beyondstats-handler.app"
#define DISABLED_PATH STATS_PATH "/autostart-disabled"
#define INVOKED_LOG ROOT "/invoked.log"

static const char stock_config[] =
    "fb2:@FB2_file:1:eink-reader.app:ICON_FB2\n"
    "epub:@EPUB_file:1:eink-reader_with_blink.app,eink-reader_with_epub2.app:ICON_EPUB\n"
    "cbz:@CBZ_file:1:eink-reader.app:ICON_CBZ\n";

static void write_text(const char *path, const char *text)
{
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    assert(fwrite(text, 1, strlen(text), file) == strlen(text));
    assert(fclose(file) == 0);
}

static char *read_text(const char *path)
{
    FILE *file = fopen(path, "rb");
    assert(file != NULL);
    assert(fseek(file, 0, SEEK_END) == 0);
    long size = ftell(file);
    assert(size >= 0 && fseek(file, 0, SEEK_SET) == 0);
    char *text = malloc((size_t)size + 1);
    assert(text != NULL);
    assert(fread(text, 1, (size_t)size, file) == (size_t)size);
    text[size] = '\0';
    assert(fclose(file) == 0);
    return text;
}

static void write_exec_script(const char *path, const char *body)
{
    write_text(path, body);
    assert(chmod(path, 0755) == 0);
}

static void run_handler(const char *book_arg, char *out, size_t out_size)
{
    unlink(INVOKED_LOG);
    pid_t pid = fork();
    assert(pid >= 0);
    if (pid == 0) {
        setenv("BEYONDSTATS_APP", MOCK_BIN_DIR "/BeyondStats.app", 1);
        setenv("BEYONDSTATS_USER_EXTENSIONS", CONFIG_PATH, 1);
        setenv("BEYONDSTATS_SYSTEM_EXTENSIONS", SYSTEM_CONFIG_PATH, 1);
        setenv("BEYONDSTATS_APP_DIRS", MOCK_BIN_DIR, 1);
        setenv("BEYONDSTATS_FALLBACK_READER", MOCK_BIN_DIR "/eink-reader.app", 1);
        execl("/bin/sh", "sh", HANDLER_PATH_TEST, book_arg, (char *)NULL);
        _exit(127);
    }
    int status = 0;
    assert(waitpid(pid, &status, 0) == pid);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    char *logged = read_text(INVOKED_LOG);
    snprintf(out, out_size, "%s", logged);
    free(logged);
}

static void reset_files(void)
{
    mkdir(ROOT, 0755);
    mkdir(CONFIG_DIR, 0755);
    mkdir(BIN_DIR, 0755);
    mkdir(MOCK_BIN_DIR, 0755);
    mkdir(STATS_PATH, 0755);
    unlink(CONFIG_PATH);
    unlink(SYSTEM_CONFIG_PATH);
    unlink(BACKUP_PATH);
    unlink(HANDLER_PATH_TEST);
    unlink(DISABLED_PATH);
    unlink(INVOKED_LOG);
    write_text(SYSTEM_CONFIG_PATH, stock_config);
    write_text(CONFIG_PATH, stock_config);
}

int main(void)
{
    bs_autostart_status status;
    reset_files();

    assert(bs_autostart_prepare(&status));
    assert(status.enabled);
    assert(status.third_party_reader == BS_READER_NONE);
    assert(access(HANDLER_PATH_TEST, X_OK) == 0);
    char *config = read_text(CONFIG_PATH);
    assert(strstr(config, "fb2:@FB2_file:1:beyondstats-handler.app,eink-reader.app"));
    assert(strstr(config, "epub:@EPUB_file:1:beyondstats-handler.app,eink-reader_with_blink.app"));
    assert(strstr(config, "cbz:@CBZ_file:1:beyondstats-handler.app,eink-reader.app"));
    free(config);

    assert(rmdir(STATS_PATH) == 0);
    write_text(STATS_PATH, "not a directory");
    bs_autostart_set(0, &status);
    assert(status.enabled);
    assert(strstr(status.message, "Could not save autostart setting"));
    assert(access(HANDLER_PATH_TEST, F_OK) == 0);
    assert(unlink(STATS_PATH) == 0);
    assert(mkdir(STATS_PATH, 0755) == 0);

    bs_autostart_set(0, &status);
    assert(!status.enabled);
    assert(access(DISABLED_PATH, F_OK) == 0);
    assert(access(HANDLER_PATH_TEST, F_OK) != 0);
    config = read_text(CONFIG_PATH);
    assert(strstr(config, "beyondstats-handler.app") == NULL);
    free(config);

    assert(bs_autostart_prepare(&status));
    assert(!status.enabled);
    assert(access(HANDLER_PATH_TEST, F_OK) != 0);

    bs_autostart_set(1, &status);
    assert(status.enabled);
    assert(access(DISABLED_PATH, F_OK) != 0);
    assert(access(HANDLER_PATH_TEST, F_OK) == 0);

    /* KOReader leaves a marker-only user file after all associations are
     * disabled. Missing formats must inherit their firmware entries without
     * discarding either KOReader's marker or unrelated comments. */
    reset_files();
    const char *markers = "#koreader\n#beyondstats";
    write_text(CONFIG_PATH, markers);
    bs_autostart_get(&status);
    assert(!status.enabled && status.available);
    assert(bs_autostart_prepare(&status));
    assert(status.enabled && status.available);
    config = read_text(CONFIG_PATH);
    assert(strstr(config, markers) == config);
    assert(strstr(config,
        "epub:@EPUB_file:1:beyondstats-handler.app,eink-reader_with_blink.app"));
    assert(strstr(config,
        "fb2:@FB2_file:1:beyondstats-handler.app,eink-reader.app"));
    assert(strstr(config,
        "cbz:@CBZ_file:1:beyondstats-handler.app,eink-reader.app"));
    char *unchanged = strdup(config);
    assert(unchanged != NULL);
    free(config);
    assert(bs_autostart_prepare(&status));
    config = read_text(CONFIG_PATH);
    assert(strcmp(config, unchanged) == 0);
    free(unchanged);
    free(config);
    char *backup = read_text(BACKUP_PATH);
    assert(strcmp(backup, markers) == 0);
    free(backup);
    char *handler = read_text(HANDLER_PATH_TEST);
    assert(strstr(handler, "# BeyondStats autostart v3"));
    assert(strstr(handler, "after_self=0"));
    free(handler);

    bs_autostart_set(0, &status);
    assert(!status.enabled);
    config = read_text(CONFIG_PATH);
    assert(strstr(config, markers) == config);
    assert(strstr(config, "beyondstats-handler.app") == NULL);
    free(config);

    /* When KOReader owns a format, keep it first and put BeyondStats directly
     * before the stock reader so selecting BeyondStats uses the stock path. */
    reset_files();
    const char *mixed =
        "#koreader\n"
        "pdf:@PDF_file:1:koreader.app,eink-reader.app:ICON_PDF\n"
        "epub:@EPUB_file:1:koreader.app,eink-reader.app:ICON_EPUB";
    write_text(CONFIG_PATH, mixed);
    assert(bs_autostart_prepare(&status));
    assert(status.enabled && status.available);
    assert(status.third_party_reader == BS_READER_KOREADER);
    assert(strcmp(status.message, "KOReader association detected") == 0);
    config = read_text(CONFIG_PATH);
    assert(strstr(config,
        "pdf:@PDF_file:1:koreader.app,eink-reader.app:ICON_PDF"));
    assert(strstr(config,
        "epub:@EPUB_file:1:koreader.app,beyondstats-handler.app,eink-reader.app"));
    free(config);
    backup = read_text(BACKUP_PATH);
    assert(strcmp(backup, mixed) == 0);
    free(backup);

    bs_autostart_set(0, &status);
    assert(!status.enabled && status.available);
    config = read_text(CONFIG_PATH);
    assert(strstr(config,
        "epub:@EPUB_file:1:koreader.app,eink-reader.app:ICON_EPUB"));
    assert(strstr(config, "beyondstats-handler.app") == NULL);
    free(config);

    reset_files();
    write_text(CONFIG_PATH,
        "epub:@EPUB_file:1:plato.app,eink-reader.app:ICON_EPUB\n");
    assert(bs_autostart_prepare(&status));
    assert(status.enabled && status.available);
    assert(status.third_party_reader == BS_READER_OTHER);
    assert(strcmp(status.message, "Another reader is registered") == 0);
    config = read_text(CONFIG_PATH);
    assert(strstr(config,
        "plato.app,beyondstats-handler.app,eink-reader.app"));
    free(config);

    /* A present but malformed user entry is not silently shadowed by the
     * firmware fallback. */
    reset_files();
    const char *malformed =
        "#koreader\n"
        "epub:@EPUB_file:1:eink-reader.app";
    write_text(CONFIG_PATH, malformed);
    bs_autostart_get(&status);
    assert(!status.enabled && !status.available);
    assert(strcmp(status.message,
                  "Handler configuration is unavailable") == 0);
    assert(!bs_autostart_prepare(&status));
    config = read_text(CONFIG_PATH);
    assert(strcmp(config, malformed) == 0);
    free(config);
    assert(access(HANDLER_PATH_TEST, F_OK) != 0);

    /* Non-executable handler must be detected as not enabled and repaired by prepare(). */
    reset_files();
    assert(bs_autostart_prepare(&status));
    assert(status.enabled);
    assert(chmod(HANDLER_PATH_TEST, 0644) == 0);
    bs_autostart_get(&status);
    assert(!status.enabled && status.available);
    assert(bs_autostart_prepare(&status));
    assert(status.enabled && access(HANDLER_PATH_TEST, X_OK) == 0);

    /* Failing apply_autostart() in bs_autostart_set() must NOT persist autostart-disabled. */
    reset_files();
    unlink(CONFIG_PATH);
    unlink(SYSTEM_CONFIG_PATH);
    bs_autostart_set(0, &status);
    assert(access(DISABLED_PATH, F_OK) != 0);

    /* Live execution of generated beyondstats-handler.app on Book.FB2,
     * KOReader partial overrides, and eink-reader_with_blink.app. */
    reset_files();
    write_exec_script(MOCK_BIN_DIR "/BeyondStats.app", "#!/bin/sh\nexit 0\n");
    write_exec_script(MOCK_BIN_DIR "/eink-reader.app",
                      "#!/bin/sh\nprintf 'eink-reader:%s' \"$1\" > " INVOKED_LOG "\n");
    write_exec_script(MOCK_BIN_DIR "/eink-reader_with_blink.app",
                      "#!/bin/sh\nprintf 'blink:%s' \"$1\" > " INVOKED_LOG "\n");
    write_exec_script(MOCK_BIN_DIR "/fb2-reader.app",
                      "#!/bin/sh\nprintf 'fb2-reader:%s' \"$1\" > " INVOKED_LOG "\n");
    write_exec_script(MOCK_BIN_DIR "/cbz-reader.app",
                      "#!/bin/sh\nprintf 'cbz-reader:%s' \"$1\" > " INVOKED_LOG "\n");

    write_text(SYSTEM_CONFIG_PATH,
               "fb2:@FB2_file:1:fb2-reader.app,eink-reader.app:ICON_FB2\n"
               "epub:@EPUB_file:1:eink-reader_with_blink.app,eink-reader.app:ICON_EPUB\n"
               "cbz:@CBZ_file:1:cbz-reader.app,eink-reader.app:ICON_CBZ\n");
    write_text(CONFIG_PATH,
               "fb2:@FB2_file:1:eink-reader.app:ICON_FB2\n"
               "epub:@EPUB_file:1:eink-reader_with_blink.app,eink-reader.app:ICON_EPUB\n"
               "cbz:@CBZ_file:1:eink-reader.app:ICON_CBZ\n");
    assert(bs_autostart_prepare(&status));
    assert(status.enabled);

    /* Case 1: eink-reader_with_blink.app selected for .epub */
    char invoked[256];
    run_handler("/books/Novel.EPUB", invoked, sizeof(invoked));
    assert(strcmp(invoked, "blink:/books/Novel.EPUB") == 0);

    /* Case 2: Uppercase Book.FB2, Book.FB2.ZIP, Book.FB2.GZ match fb2: */
    write_text(CONFIG_PATH,
               "fb2:@FB2_file:1: beyondstats-handler.app , ../evil.app , fb2-reader.app :ICON_FB2\r\n"
               "epub:@EPUB_file:1:beyondstats-handler.app,eink-reader_with_blink.app:ICON_EPUB\r\n");
    run_handler("/books/Book.FB2", invoked, sizeof(invoked));
    assert(strcmp(invoked, "fb2-reader:/books/Book.FB2") == 0);
    run_handler("/books/Book.FB2.ZIP", invoked, sizeof(invoked));
    assert(strcmp(invoked, "fb2-reader:/books/Book.FB2.ZIP") == 0);
    run_handler("/books/Book.FB2.GZ", invoked, sizeof(invoked));
    assert(strcmp(invoked, "fb2-reader:/books/Book.FB2.GZ") == 0);

    /* Case 3: KOReader partial override (user config lacks fb2:) falls back to system config */
    write_text(CONFIG_PATH,
               "#koreader\n"
               "epub:@EPUB_file:1:koreader.app,beyondstats-handler.app,eink-reader.app:ICON_EPUB\n");
    run_handler("/books/Partial.FB2", invoked, sizeof(invoked));
    assert(strcmp(invoked, "fb2-reader:/books/Partial.FB2") == 0);

    /* Case 4: User config lacks beyondstats-handler.app on epub: falls back to system config */
    write_text(CONFIG_PATH,
               "#koreader\n"
               "epub:@EPUB_file:1:koreader.app:ICON_EPUB\n");
    run_handler("/books/Fallback.epub", invoked, sizeof(invoked));
    assert(strcmp(invoked, "blink:/books/Fallback.epub") == 0);

    /* Case 5: CBZ matches cbz: */
    run_handler("/books/Comic.CBZ", invoked, sizeof(invoked));
    assert(strcmp(invoked, "cbz-reader:/books/Comic.CBZ") == 0);

    /* Case 6: Legacy betterstats-handler.app is kept while BetterStats.app
     * exists, then removed from extensions.cfg and bin/ once deleted. */
    reset_files();
    mkdir(ROOT "/applications", 0755);
    assert(setenv("BEYONDSTATS_INSTALL_ROOT", ROOT, 1) == 0);
    write_text(ROOT "/applications/BetterStats.app", "#!/bin/sh\n");
    write_exec_script(BIN_DIR "/betterstats-handler.app",
                      "#!/bin/sh\n# BetterStats autostart v2\n");
    write_text(CONFIG_PATH,
        "fb2:@FB2_file:1:betterstats-handler.app,eink-reader.app:ICON_FB2\n"
        "epub:@EPUB_file:1:betterstats-handler.app,eink-reader.app:ICON_EPUB\n"
        "cbz:@CBZ_file:1:betterstats-handler.app,eink-reader.app:ICON_CBZ\n");
    assert(bs_autostart_prepare(&status));
    assert(status.enabled);
    assert(access(BIN_DIR "/betterstats-handler.app", F_OK) == 0);
    config = read_text(CONFIG_PATH);
    assert(strstr(config, "betterstats-handler.app") != NULL);
    free(config);

    assert(unlink(ROOT "/applications/BetterStats.app") == 0);
    assert(bs_autostart_prepare(&status));
    assert(status.enabled);
    assert(status.third_party_reader == BS_READER_NONE);
    assert(access(BIN_DIR "/betterstats-handler.app", F_OK) != 0);
    config = read_text(CONFIG_PATH);
    assert(strstr(config, "betterstats-handler.app") == NULL);
    assert(strstr(config, "beyondstats-handler.app,eink-reader.app") != NULL);
    free(config);
    unsetenv("BEYONDSTATS_INSTALL_ROOT");

    puts("all autostart tests ok");
    return 0;
}
