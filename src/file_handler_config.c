#include "file_handler_config.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *start;
    size_t length;
} slice;

static int slice_equal(slice value, const char *text)
{
    size_t length = strlen(text);
    return value.length == length && memcmp(value.start, text, length) == 0;
}

static int slice_equal_fold(slice value, const char *text)
{
    size_t length = strlen(text);
    size_t i;
    if (value.length != length)
        return 0;
    for (i = 0; i < length; ++i)
        if (tolower((unsigned char)value.start[i])
            != tolower((unsigned char)text[i]))
            return 0;
    return 1;
}

static int stock_reader(slice app)
{
    static const char prefix[] = "eink-reader";
    static const char suffix[] = ".app";
    size_t i;
    if (app.length < sizeof(prefix) - 1 + sizeof(suffix) - 1
        || memcmp(app.start, prefix, sizeof(prefix) - 1)
        || memcmp(app.start + app.length - sizeof(suffix) + 1,
                  suffix, sizeof(suffix) - 1))
        return 0;
    for (i = 0; i < app.length; ++i) {
        unsigned char c = (unsigned char)app.start[i];
        if (!isalnum(c) && c != '_' && c != '-' && c != '.')
            return 0;
    }
    return 1;
}

static void set_error(handler_config_result *out, const char *message)
{
    snprintf(out->error, sizeof(out->error), "%s", message);
}

void free_handler_config(handler_config_result *result)
{
    if (!result)
        return;
    free(result->output);
    memset(result, 0, sizeof(*result));
}

int patch_handler_config(const char *input, size_t input_size,
                         const char *format, const char *handler_name,
                         int enable, handler_config_result *out)
{
    if (!out)
        return -1;
    memset(out, 0, sizeof(*out));
    if (!input || !format || !*format || !handler_name || !*handler_name) {
        set_error(out, "Invalid arguments");
        return -1;
    }

    size_t handler_len = strlen(handler_name);
    size_t fmt_len = strlen(format);
    size_t output_cap = input_size + handler_len + 2;
    out->output = malloc(output_cap);
    if (!out->output) {
        set_error(out, "Out of memory");
        return -1;
    }
    memcpy(out->output, input, input_size);
    out->output[input_size] = '\0';
    out->output_size = input_size;

    int all_ready = 1;
    size_t line_start = 0;
    while (line_start < out->output_size) {
        char *buf = out->output;
        const char *newline = memchr(buf + line_start, '\n',
                                     out->output_size - line_start);
        size_t line_end = newline ? (size_t)(newline - buf) : out->output_size;
        size_t content_end = line_end;
        if (content_end > line_start && buf[content_end - 1] == '\r')
            --content_end;
        const char *line = buf + line_start;
        size_t line_length = content_end - line_start;
        const char *c1 = memchr(line, ':', line_length);
        if (c1 && (size_t)(c1 - line) == fmt_len
            && slice_equal_fold((slice){line, fmt_len}, format)) {
            if (!out->entry_found) {
                out->entry_found = 1;
                out->entry_start = line_start;
                out->entry_size = (newline ? line_end + 1 : line_end) - line_start;
            }
            const char *end = line + line_length;
            const char *c2 = memchr(c1 + 1, ':', (size_t)(end - c1 - 1));
            const char *c3 = c2 ? memchr(c2 + 1, ':', (size_t)(end - c2 - 1)) : NULL;
            const char *c4 = c3 ? memchr(c3 + 1, ':', (size_t)(end - c3 - 1)) : NULL;
            if (!c4) {
                set_error(out, "Malformed config entry");
                goto fail;
            }

            slice apps[64];
            size_t app_count = 0;
            const char *at = c3 + 1;
            int too_many = 0;
            while (at <= c4) {
                const char *comma = memchr(at, ',', (size_t)(c4 - at));
                const char *app_s = at;
                const char *app_e = comma ? comma : c4;
                while (app_s < app_e && (*app_s == ' ' || *app_s == '\t'))
                    ++app_s;
                while (app_e > app_s && (app_e[-1] == ' ' || app_e[-1] == '\t'))
                    --app_e;
                if (app_e > app_s) {
                    if (app_count == sizeof(apps) / sizeof(apps[0])) {
                        too_many = 1;
                        break;
                    }
                    apps[app_count++] = (slice){app_s, (size_t)(app_e - app_s)};
                }
                if (!comma)
                    break;
                at = comma + 1;
            }
            if (too_many) {
                set_error(out, "Too many handlers");
                goto fail;
            }

            size_t i, stock_index = app_count, handler_count = 0;
            int line_has_stock = 0;
            for (i = 0; i < app_count; ++i) {
                if (slice_equal(apps[i], handler_name)) {
                    out->handler_present = 1;
                    ++handler_count;
                }
                if (stock_index == app_count && stock_reader(apps[i])) {
                    stock_index = i;
                    line_has_stock = 1;
                    if (!*out->stock_handler) {
                        snprintf(out->stock_handler, sizeof(out->stock_handler),
                                 "%.*s", (int)apps[i].length, apps[i].start);
                    }
                }
            }
            for (i = 0; i < stock_index; ++i) {
                if (slice_equal(apps[i], handler_name))
                    continue;
                if (slice_equal_fold(apps[i], "koreader.app")
                    || slice_equal_fold(apps[i], "koreader"))
                    out->koreader_present = 1;
                else
                    out->other_reader_present = 1;
            }
            int line_ready = line_has_stock && handler_count == 1
                && stock_index > 0
                && slice_equal(apps[stock_index - 1], handler_name);
            all_ready = all_ready && line_ready;
            if (enable && !line_has_stock) {
                set_error(out, "No native reader found");
                goto fail;
            }

            char joined[4096];
            size_t joined_size = 0;
            for (i = 0; i < app_count; ++i) {
                if (slice_equal(apps[i], handler_name))
                    continue;
                if (enable && i == stock_index) {
                    if (joined_size)
                        joined[joined_size++] = ',';
                    if (joined_size + handler_len >= sizeof(joined)) {
                        set_error(out, "Handler entry is too long");
                        goto fail;
                    }
                    memcpy(joined + joined_size, handler_name, handler_len);
                    joined_size += handler_len;
                }
                if (joined_size)
                    joined[joined_size++] = ',';
                if (joined_size + apps[i].length >= sizeof(joined)) {
                    set_error(out, "Handler entry is too long");
                    goto fail;
                }
                memcpy(joined + joined_size, apps[i].start, apps[i].length);
                joined_size += apps[i].length;
            }
            if (!enable && handler_count > 0 && joined_size == 0) {
                set_error(out, "Cannot remove sole handler");
                goto fail;
            }

            size_t app_start = (size_t)(c3 + 1 - buf);
            size_t app_end = (size_t)(c4 - buf);
            size_t old_app_len = app_end - app_start;
            int line_changed = joined_size != old_app_len
                || memcmp(joined, buf + app_start, joined_size) != 0;
            if (line_changed) {
                out->changed = 1;
                size_t suffix = out->output_size - app_end;
                size_t new_size = app_start + joined_size + suffix;
                if (new_size + 1 > output_cap) {
                    size_t next_cap = new_size + handler_len + 64;
                    char *grown = realloc(out->output, next_cap);
                    if (!grown) {
                        set_error(out, "Out of memory");
                        goto fail;
                    }
                    out->output = grown;
                    output_cap = next_cap;
                }
                memmove(out->output + app_start + joined_size,
                        out->output + app_end, suffix);
                memcpy(out->output + app_start, joined, joined_size);
                out->output[new_size] = '\0';
                out->output_size = new_size;
                line_end = line_end - old_app_len + joined_size;
            }
        }
        if (!newline)
            break;
        line_start = line_end + 1;
    }

    if (!out->entry_found) {
        set_error(out, "No entry found");
        goto fail;
    }
    out->handler_ready = all_ready;
    out->ok = 1;
    return 0;

fail:
    free(out->output);
    out->output = NULL;
    out->output_size = 0;
    return -1;
}
