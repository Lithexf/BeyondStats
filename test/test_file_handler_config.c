#include "file_handler_config.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static handler_config_result patch(const char *format, const char *config,
                                   int enable)
{
    handler_config_result out;
    patch_handler_config(config, strlen(config), format,
                         "betterstats-handler.app", enable, &out);
    return out;
}

int main(void)
{
    const char *stock =
        "# user config\r\n"
        "pdf:@PDF_file:1:eink-reader_with_pdfium.app:ICON_PDF\r\n"
        "epub:@EPUB_file:1:eink-reader_with_blink.app,eink-reader_with_epub2.app:ICON_EPUB\r\n";
    const char *wanted =
        "# user config\r\n"
        "pdf:@PDF_file:1:eink-reader_with_pdfium.app:ICON_PDF\r\n"
        "epub:@EPUB_file:1:betterstats-handler.app,eink-reader_with_blink.app,eink-reader_with_epub2.app:ICON_EPUB\r\n";

    handler_config_result enabled = patch("epub", stock, 1);
    assert(enabled.ok && enabled.changed && !enabled.handler_present);
    assert(strcmp(enabled.stock_handler, "eink-reader_with_blink.app") == 0);
    assert(enabled.output_size == strlen(wanted));
    assert(memcmp(enabled.output, wanted, enabled.output_size) == 0);

    handler_config_result repeated = patch("epub", enabled.output, 1);
    assert(repeated.ok && !repeated.changed && repeated.handler_present
           && repeated.handler_ready);
    handler_config_result disabled = patch("epub", enabled.output, 0);
    assert(disabled.ok && disabled.changed && disabled.handler_present);
    assert(disabled.output_size == strlen(stock));
    assert(memcmp(disabled.output, stock, disabled.output_size) == 0);
    free_handler_config(&enabled);
    free_handler_config(&repeated);
    free_handler_config(&disabled);

    const char *ko =
        "epub:@EPUB_file:1:KOReader.App,eink-reader.app:ICON_EPUB\n";
    handler_config_result koreader = patch("epub", ko, 1);
    assert(koreader.ok && koreader.koreader_present
           && !koreader.other_reader_present && koreader.changed);
    assert(strstr(koreader.output,
        "KOReader.App,betterstats-handler.app,eink-reader.app"));
    free_handler_config(&koreader);

    handler_config_result foreign = patch("epub",
        "epub:@EPUB_file:1:plato.app,eink-reader.app:ICON_EPUB\n", 1);
    assert(foreign.ok && foreign.changed && !foreign.koreader_present
           && foreign.other_reader_present);
    assert(strstr(foreign.output, "plato.app,betterstats-handler.app,eink-reader.app"));
    free_handler_config(&foreign);

    handler_config_result second = patch("epub",
        "epub:@EPUB_file:1:plato.app,betterstats-handler.app,eink-reader.app:ICON_EPUB\n",
        0);
    assert(second.ok && second.handler_present && second.handler_ready);
    free_handler_config(&second);

    handler_config_result misplaced = patch("epub",
        "epub:@EPUB_file:1:betterstats-handler.app,plato.app,eink-reader.app:ICON_EPUB\n",
        1);
    assert(misplaced.ok && misplaced.changed && !misplaced.handler_ready);
    assert(strstr(misplaced.output,
        "plato.app,betterstats-handler.app,eink-reader.app"));
    free_handler_config(&misplaced);

    handler_config_result duplicate = patch("epub",
        "epub:@EPUB_file:1:betterstats-handler.app,koreader.app,betterstats-handler.app,eink-reader.app:ICON_EPUB\n",
        1);
    assert(duplicate.ok && duplicate.changed);
    assert(strstr(duplicate.output,
        "koreader.app,betterstats-handler.app,eink-reader.app"));
    free_handler_config(&duplicate);

    handler_config_result later_koreader = patch("epub",
        "epub:@EPUB_file:1:eink-reader.app,koreader.app:ICON_EPUB\n", 0);
    assert(later_koreader.ok && !later_koreader.koreader_present
           && !later_koreader.other_reader_present);
    free_handler_config(&later_koreader);

    handler_config_result malformed = patch("epub",
        "epub:@EPUB_file:1:eink-reader.app\n", 1);
    assert(!malformed.ok && malformed.entry_found);
    free_handler_config(&malformed);
    handler_config_result missing = patch("epub",
        "pdf:@PDF_file:1:eink-reader.app:ICON_PDF\n", 1);
    assert(!missing.ok && !missing.entry_found);
    free_handler_config(&missing);

    handler_config_result uppercase = patch("epub",
        "EPUB:@EPUB_file:1:eink-reader.app:ICON_EPUB\n", 1);
    assert(uppercase.ok && uppercase.changed);
    free_handler_config(&uppercase);

    /* FB2 format support */
    const char *fb2_stock =
        "epub:@EPUB_file:1:eink-reader.app:ICON_EPUB\n"
        "fb2:@FB2_file:1:eink-reader.app:ICON_FB2\n";
    handler_config_result fb2_enabled = patch("fb2", fb2_stock, 1);
    assert(fb2_enabled.ok && fb2_enabled.changed);
    assert(strstr(fb2_enabled.output, "fb2:@FB2_file:1:betterstats-handler.app,eink-reader.app:ICON_FB2"));
    /* epub line should be untouched */
    assert(strstr(fb2_enabled.output, "epub:@EPUB_file:1:eink-reader.app:ICON_EPUB"));
    free_handler_config(&fb2_enabled);

    handler_config_result fb2_missing = patch("fb2",
        "epub:@EPUB_file:1:eink-reader.app:ICON_EPUB\n", 1);
    assert(!fb2_missing.ok);
    free_handler_config(&fb2_missing);

    const char *cbz_stock =
        "cbz:@CBZ_file:1:eink-reader.app:ICON_CBZ\n";
    handler_config_result cbz_enabled = patch("cbz", cbz_stock, 1);
    assert(cbz_enabled.ok && cbz_enabled.changed);
    assert(strstr(cbz_enabled.output,
        "cbz:@CBZ_file:1:betterstats-handler.app,eink-reader.app:ICON_CBZ"));
    free_handler_config(&cbz_enabled);

    /* Chain: patch epub then fb2 */
    handler_config_result chain1 = patch("epub", fb2_stock, 1);
    assert(chain1.ok && chain1.changed);
    handler_config_result chain2 = patch("fb2", chain1.output, 1);
    assert(chain2.ok && chain2.changed);
    assert(strstr(chain2.output, "epub:@EPUB_file:1:betterstats-handler.app,eink-reader.app:ICON_EPUB"));
    assert(strstr(chain2.output, "fb2:@FB2_file:1:betterstats-handler.app,eink-reader.app:ICON_FB2"));
    free_handler_config(&chain1);
    free_handler_config(&chain2);

    /* NULL input guard & output freed on error */
    {
        handler_config_result null_in;
        assert(patch_handler_config(NULL, 0, "epub", "betterstats-handler.app",
                                    1, &null_in) == -1);
        assert(!null_in.ok && null_in.output == NULL);
    }

    /* 64-handler boundary: 64 handlers must succeed, 65 must fail */
    {
        char line64[2048];
        char line65[2048];
        size_t pos = (size_t)snprintf(line64, sizeof(line64), "epub:@EPUB:1:");
        for (int i = 0; i < 63; ++i)
            pos += (size_t)snprintf(line64 + pos, sizeof(line64) - pos, "h%d.app,", i);
        snprintf(line64 + pos, sizeof(line64) - pos, "eink-reader.app:ICON_EPUB\n");

        handler_config_result r64 = patch("epub", line64, 1);
        assert(r64.ok && r64.changed);
        assert(strstr(r64.output, "betterstats-handler.app,eink-reader.app"));
        free_handler_config(&r64);

        pos = (size_t)snprintf(line65, sizeof(line65), "epub:@EPUB:1:");
        for (int i = 0; i < 64; ++i)
            pos += (size_t)snprintf(line65 + pos, sizeof(line65) - pos, "h%d.app,", i);
        snprintf(line65 + pos, sizeof(line65) - pos, "eink-reader.app:ICON_EPUB\n");

        handler_config_result r65 = patch("epub", line65, 1);
        assert(!r65.ok && r65.output == NULL);
        free_handler_config(&r65);
    }

    /* Spaces/tabs around commas are trimmed cleanly */
    {
        const char *spaced =
            "epub:@EPUB_file:1: koreader.app , eink-reader.app :ICON_EPUB\n";
        handler_config_result r = patch("epub", spaced, 1);
        assert(r.ok && r.koreader_present && r.changed);
        assert(strstr(r.output, "koreader.app,betterstats-handler.app,eink-reader.app"));
        free_handler_config(&r);
    }

    /* handler_ready requires a stock handler, and sole handler cannot be removed */
    {
        const char *sole =
            "epub:@EPUB_file:1:betterstats-handler.app:ICON_EPUB\n";
        handler_config_result r = patch("epub", sole, 0);
        assert(!r.ok && !r.handler_ready && r.output == NULL);
        free_handler_config(&r);
    }

    /* Duplicate format lines are all patched on enable and all cleaned on disable */
    {
        const char *dup_lines =
            "epub:@EPUB_file:1:eink-reader.app:ICON_EPUB\n"
            "fb2:@FB2_file:1:eink-reader.app:ICON_FB2\n"
            "epub:@EPUB_file:1:koreader.app,eink-reader.app:ICON_EPUB\n";
        handler_config_result en = patch("epub", dup_lines, 1);
        assert(en.ok && en.changed && en.koreader_present);
        assert(strstr(en.output, "epub:@EPUB_file:1:betterstats-handler.app,eink-reader.app:ICON_EPUB\n"));
        assert(strstr(en.output, "epub:@EPUB_file:1:koreader.app,betterstats-handler.app,eink-reader.app:ICON_EPUB\n"));

        handler_config_result chk = patch("epub", en.output, 1);
        assert(chk.ok && !chk.changed && chk.handler_ready);

        handler_config_result dis = patch("epub", en.output, 0);
        assert(dis.ok && dis.changed);
        assert(strstr(dis.output, "betterstats-handler.app") == NULL);
        assert(strcmp(dis.output, dup_lines) == 0);
        free_handler_config(&en);
        free_handler_config(&chk);
        free_handler_config(&dis);
    }

    puts("all file-handler config tests ok");
    return 0;
}
