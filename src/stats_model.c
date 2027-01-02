#include "stats_model.h"

#include "daemon.h"
#include "db_util.h"
#include "bs_validate.h"
#include "stats_db.h"
#include "tracker.h"
#include "miniz.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define BS_COVER_LIMIT (16U * 1024U * 1024U)

struct bs_context {
    sqlite3 *stats;
    char explorer_path[BS_PATH_MAX];
};

typedef struct {
    int year;
    int month;
    int day;
} bs_date;

typedef struct {
    int64_t book_id;
    bs_date day;
    char title[BS_TITLE_MAX];
    char author[BS_AUTHOR_MAX];
    char words[BS_TITLE_MAX];
    char cover_key[128];
    char cover_path[BS_PATH_MAX];
    int cpage;
    int npage;
    int has_file;
} finished_book;

typedef struct {
    finished_book *items;
    size_t count;
} finished_list;

static void clear_error(bs_error *error)
{
    if (error)
        memset(error, 0, sizeof(*error));
}

static int fail(bs_error *error, int code, const char *message)
{
    if (error) {
        error->code = code;
        snprintf(error->message, sizeof(error->message), "%s",
                 message ? message : "Unknown error");
    }
    return -1;
}

static int sql_fail(bs_error *error, sqlite3 *db, const char *prefix)
{
    char message[BS_MESSAGE_MAX];
    snprintf(message, sizeof(message), "%s: %s", prefix,
             db ? sqlite3_errmsg(db) : "database unavailable");
    return fail(error, 2, message);
}

static int file_exists(const char *path)
{
    return path && *path && access(path, F_OK) == 0;
}

static int safe_cache_key(const char *key);

/* v1.3.1: CBZ covers were extracted from a random ZIP entry instead of the
 * alphabetically first image.  Delete cached covers for CBZ books that still
 * exist on the device so resolve_cover re-extracts them with the fixed order. */
static void invalidate_cbz_covers(const bs_context *context)
{
    static const char marker[] = STATS_DIR "/cbz-cover-fix";
    if (file_exists(marker))
        return;
    sqlite3 *db = bs_open_explorer(context->explorer_path);
    if (!db)
        return;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT lower(hex(f.fast_hash))"
        " FROM files f WHERE lower(f.filename) LIKE '%.cbz'";
    int ok = 0;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK) {
        static const char *exts[] = {".png", ".jpg", ".gif", ".bmp", ".img"};
        int rc;
        ok = 1;
        while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
            const char *key = (const char *)sqlite3_column_text(st, 0);
            if (!safe_cache_key(key))
                continue;
            char path[BS_PATH_MAX];
            size_t e;
            for (e = 0; e < sizeof(exts) / sizeof(exts[0]); ++e) {
                snprintf(path, sizeof(path), COVER_CACHE_DIR "/%s%s", key, exts[e]);
                if (unlink(path) != 0 && errno != ENOENT)
                    ok = 0;
            }
        }
        if (rc != SQLITE_DONE)
            ok = 0;
    }
    sqlite3_finalize(st);
    sqlite3_close(db);
    if (!ok)
        return;
    FILE *f = fopen(marker, "w");
    if (f)
        fclose(f);
}

static int day_of_year(bs_date date)
{
    int out = date.day;
    int month;
    for (month = 1; month < date.month; ++month)
        out += bs_days_in_month(date.year, month);
    return out;
}

static bs_date date_from_day(int year, int day)
{
    bs_date out = {year, 1, day};
    while (out.month < 12 && out.day > bs_days_in_month(year, out.month)) {
        out.day -= bs_days_in_month(year, out.month);
        ++out.month;
    }
    return out;
}

/* Sakamoto's algorithm, converted to Monday=0. */
static int weekday(bs_date date)
{
    static const int offset[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int year = date.year - (date.month < 3);
    int sunday_zero =
        (year + year / 4 - year / 100 + year / 400
         + offset[date.month - 1] + date.day) % 7;
    return (sunday_zero + 6) % 7;
}

static int parse_date(const char *text, bs_date *out)
{
    return bs_parse_date(text, &out->year, &out->month, &out->day);
}

static void format_date(char out[11], bs_date date)
{
    if (date.year < 0 || date.year > 9999 || date.month < 1
        || date.month > 12 || date.day < 1 || date.day > 31) {
        out[0] = '\0';
        return;
    }
    snprintf(out, 11, "%04d-%02d-%02d", date.year, date.month, date.day);
}

/* Exact proleptic Gregorian day number (1970-01-01 = 0), immune to DST. */
static int64_t days_from_civil(bs_date date)
{
    int64_t y = date.year - (date.month <= 2);
    int64_t era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153u * (unsigned)(date.month + (date.month > 2 ? -3 : 9)) + 2u) / 5u
                   + (unsigned)date.day - 1u;
    unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return era * 146097 + (int64_t)doe - 719468;
}

static bs_date civil_from_days(int64_t z)
{
    z += 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    int64_t y = (int64_t)yoe + era * 400;
    unsigned doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    unsigned mp = (5u * doy + 2u) / 153u;
    unsigned d = doy - (153u * mp + 2u) / 5u + 1u;
    unsigned m = mp < 10u ? mp + 3u : mp - 9u;
    bs_date out;
    out.year = (int)(y + (m <= 2u));
    out.month = (int)m;
    out.day = (int)d;
    return out;
}

static int compare_i64(const void *a, const void *b)
{
    int64_t l = *(const int64_t *)a;
    int64_t r = *(const int64_t *)b;
    return (l > r) - (l < r);
}

static void current_local_ym(int *year, int *month)
{
    time_t now = time(NULL);
    struct tm local;
    localtime_r(&now, &local);
    if (year)
        *year = local.tm_year + 1900;
    if (month)
        *month = local.tm_mon + 1;
}

static void normalize_title(const char *title, char out[BS_TITLE_MAX])
{
    size_t at = 0;
    int space = 1;
    const unsigned char *p = (const unsigned char *)title;
    while (*p && at + 1 < BS_TITLE_MAX) {
        unsigned char c = *p++;
        if (isdigit(c)) {
            /* Canonicalize zero-padded numbers ("Vol. 07" == "Vol. 7") while
             * preserving standalone "0" and multi-digit numbers like "10". */
            if (space || (at > 0 && !isdigit((unsigned char)out[at - 1]))) {
                while (c == '0' && isdigit(*p))
                    c = *p++;
            }
            out[at++] = (char)c;
            space = 0;
        } else if (c >= 0x80 || isalpha(c)) {
            out[at++] = c < 0x80 ? (char)tolower(c) : (char)c;
            space = 0;
        } else if (!space) {
            out[at++] = ' ';
            space = 1;
        }
    }
    if (at > 0 && out[at - 1] == ' ')
        --at;
    out[at] = '\0';
}

static int same_book(const char *a, const char *b)
{
    return a && b && *a != '\0' && strcmp(a, b) == 0;
}

static int ends_with_ci(const char *s, const char *suffix)
{
    if (!s || !suffix)
        return 0;
    size_t slen = strlen(s);
    size_t suflen = strlen(suffix);
    return slen >= suflen && strcasecmp(s + slen - suflen, suffix) == 0;
}

static int safe_cache_key(const char *key)
{
    if (!key)
        return 0;
    return bs_valid_cache_key(key, strlen(key));
}

static int safe_zip_path(const char *path)
{
    const char *segment = path;
    const char *p;
    if (!path || !*path || path[0] == '/' || path[0] == '\\'
        || strchr(path, '\\') || strchr(path, ':'))
        return 0;
    for (p = path; ; ++p) {
        if (*p == '/' || *p == '\0') {
            size_t len = (size_t)(p - segment);
            if (len == 2 && segment[0] == '.' && segment[1] == '.')
                return 0;
            if (*p == '\0')
                break;
            segment = p + 1;
        }
    }
    return 1;
}

static int normalized_zip_path(const char *opf, const char *href,
                               char out[BS_PATH_MAX])
{
    if (!href || !*href || *href == '/' || *href == '\\'
        || strchr(href, '\\') || strchr(href, ':'))
        return 0;
    const char *slash = strrchr(opf, '/');
    char joined[BS_PATH_MAX * 2];
    int n = slash
        ? snprintf(joined, sizeof(joined), "%.*s/%s", (int)(slash - opf), opf, href)
        : snprintf(joined, sizeof(joined), "%s", href);
    if (n < 0 || (size_t)n >= sizeof(joined))
        return 0;

    size_t length = 0;
    const char *at = joined;
    while (*at) {
        const char *end = strchr(at, '/');
        size_t segment = end ? (size_t)(end - at) : strlen(at);
        if (segment == 2 && at[0] == '.' && at[1] == '.') {
            if (!length)
                return 0;
            while (length && out[length - 1] != '/')
                --length;
            if (length)
                --length;
        } else if (segment && !(segment == 1 && at[0] == '.')) {
            if (length && length + 1 < BS_PATH_MAX)
                out[length++] = '/';
            if (length + segment >= BS_PATH_MAX)
                return 0;
            memcpy(out + length, at, segment);
            length += segment;
        }
        if (!end)
            break;
        at = end + 1;
    }
    out[length] = '\0';
    return safe_zip_path(out);
}

static void xml_decode(char *text)
{
    struct entity { const char *from; char to; } entities[] = {
        {"&amp;", '&'}, {"&quot;", '"'}, {"&apos;", '\''},
        {"&lt;", '<'}, {"&gt;", '>'}
    };
    char *read = text;
    char *write = text;
    while (*read) {
        size_t i;
        int matched = 0;
        for (i = 0; i < sizeof(entities) / sizeof(entities[0]); ++i) {
            size_t n = strlen(entities[i].from);
            if (strncmp(read, entities[i].from, n) == 0) {
                *write++ = entities[i].to;
                read += n;
                matched = 1;
                break;
            }
        }
        if (!matched)
            *write++ = *read++;
    }
    *write = '\0';
}

static int hex_digit(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

static void percent_decode(char *text)
{
    char *read = text;
    char *write = text;
    while (*read) {
        if (read[0] == '%' && read[1] && read[2]) {
            int hi = hex_digit(read[1]);
            int lo = hex_digit(read[2]);
            if (hi >= 0 && lo >= 0) {
                unsigned char byte = (unsigned char)((hi << 4) | lo);
                if (byte != '\0')
                    *write++ = (char)byte;
                read += 3;
                continue;
            }
        }
        *write++ = *read++;
    }
    *write = '\0';
}

/* Advance *cursor to the next XML tag '<...>', skipping XML comments and CDATA
 * sections and respecting quotes inside tag attributes. */
static int next_xml_tag(const char **cursor, const char *end,
                        const char **tag_start, const char **tag_end)
{
    const char *p = *cursor;
    while (p < end && (p = memchr(p, '<', (size_t)(end - p))) != NULL) {
        if (end - p >= 4 && memcmp(p, "<!--", 4) == 0) {
            const char *q = p + 4;
            const char *close = NULL;
            while ((size_t)(end - q) >= 3) {
                if (q[0] == '-' && q[1] == '-' && q[2] == '>') {
                    close = q + 3;
                    break;
                }
                ++q;
            }
            if (!close) {
                *cursor = end;
                return 0;
            }
            p = close;
            continue;
        }
        if (end - p >= 9 && memcmp(p, "<![CDATA[", 9) == 0) {
            const char *q = p + 9;
            const char *close = NULL;
            while ((size_t)(end - q) >= 3) {
                if (q[0] == ']' && q[1] == ']' && q[2] == '>') {
                    close = q + 3;
                    break;
                }
                ++q;
            }
            if (!close) {
                *cursor = end;
                return 0;
            }
            p = close;
            continue;
        }
        const char *q = p + 1;
        char in_quote = 0;
        while (q < end) {
            if (in_quote) {
                if (*q == in_quote)
                    in_quote = 0;
            } else if (*q == '\'' || *q == '"') {
                in_quote = *q;
            } else if (*q == '>') {
                break;
            }
            ++q;
        }
        if (q >= end) {
            *cursor = end;
            return 0;
        }
        *tag_start = p + 1;
        *tag_end = q;
        *cursor = q + 1;
        return 1;
    }
    *cursor = end;
    return 0;
}

static int xml_attr_ex(const char *tag, size_t tag_len, const char *name,
                       int match_local, char *out, size_t out_size)
{
    const char *p = tag;
    const char *end = tag + tag_len;
    size_t name_len = strlen(name);

    /* Skip element tag name before parsing attributes. */
    while (p < end && !isspace((unsigned char)*p) && *p != '/' && *p != '>')
        ++p;

    while (p < end) {
        while (p < end && (isspace((unsigned char)*p) || *p == '/'))
            ++p;
        if (p >= end)
            break;
        const char *attr_start = p;
        while (p < end && (isalnum((unsigned char)*p) || *p == '-'
                           || *p == '_' || *p == ':' || *p == '.'))
            ++p;
        const char *attr_end = p;
        if (attr_end == attr_start) {
            ++p;
            continue;
        }
        while (p < end && isspace((unsigned char)*p))
            ++p;
        if (p >= end || *p != '=')
            continue;
        ++p;
        while (p < end && isspace((unsigned char)*p))
            ++p;
        if (p >= end || (*p != '\'' && *p != '"'))
            continue;
        char quote = *p++;
        const char *val_start = p;
        while (p < end && *p != quote)
            ++p;
        if (p >= end)
            return 0;
        const char *val_end = p;
        ++p;

        const char *cmp_start = attr_start;
        if (match_local) {
            const char *q;
            for (q = attr_start; q < attr_end; ++q)
                if (*q == ':')
                    cmp_start = q + 1;
        }
        if ((size_t)(attr_end - cmp_start) == name_len
            && memcmp(cmp_start, name, name_len) == 0) {
            if (out_size == 0)
                return 1;
            size_t n = (size_t)(val_end - val_start);
            if (n >= out_size)
                n = out_size - 1;
            memcpy(out, val_start, n);
            out[n] = '\0';
            xml_decode(out);
            return 1;
        }
    }
    return 0;
}

static int xml_attr(const char *tag, size_t tag_len, const char *name,
                    char *out, size_t out_size)
{
    return xml_attr_ex(tag, tag_len, name, 0, out, out_size);
}

static int xml_attr_local(const char *tag, size_t tag_len, const char *name,
                          char *out, size_t out_size)
{
    return xml_attr_ex(tag, tag_len, name, 1, out, out_size);
}

static int has_xml_token(const char *list, const char *token)
{
    size_t tok_len = strlen(token);
    const char *p = list;
    while (*p) {
        while (*p && isspace((unsigned char)*p))
            ++p;
        const char *start = p;
        while (*p && !isspace((unsigned char)*p))
            ++p;
        if ((size_t)(p - start) == tok_len && memcmp(start, token, tok_len) == 0)
            return 1;
    }
    return 0;
}

static int local_tag_is(const char *tag, size_t tag_len, const char *name)
{
    const char *p = tag;
    const char *end = tag + tag_len;
    const char *local = tag;
    while (p < end && !isspace((unsigned char)*p) && *p != '/' && *p != '>') {
        if (*p == ':')
            local = p + 1;
        ++p;
    }
    return (size_t)(p - local) == strlen(name)
        && memcmp(local, name, strlen(name)) == 0;
}

static int find_first_attr(const char *xml, size_t length, const char *tag_name,
                           const char *attr, char *out, size_t out_size)
{
    const char *p = xml;
    const char *end = xml + length;
    const char *tag_start = NULL;
    const char *tag_end = NULL;
    while (next_xml_tag(&p, end, &tag_start, &tag_end)) {
        if (tag_start < tag_end && *tag_start != '/' && *tag_start != '!'
            && *tag_start != '?'
            && local_tag_is(tag_start, (size_t)(tag_end - tag_start), tag_name)
            && xml_attr(tag_start, (size_t)(tag_end - tag_start), attr,
                        out, out_size))
            return 1;
    }
    return 0;
}

static void *zip_entry(mz_zip_archive *zip, const char *name, size_t *size)
{
    if (!name || !bs_valid_zip_entry_name(name, strlen(name)))
        return NULL;
    int index = mz_zip_reader_locate_file(zip, name, NULL, 0);
    mz_zip_archive_file_stat stat;
    if (index < 0 || !mz_zip_reader_file_stat(zip, (mz_uint)index, &stat)
        || stat.m_is_directory || !stat.m_is_supported
        || stat.m_uncomp_size == 0 || stat.m_uncomp_size > BS_COVER_LIMIT
        || (stat.m_comp_size > 0
            && stat.m_uncomp_size
                   > (mz_uint64)stat.m_comp_size * 200 + 65536))
        return NULL;
    return mz_zip_reader_extract_to_heap(zip, (mz_uint)index, size, 0);
}

static int is_raster_media_type(const char *type)
{
    if (!type || strncasecmp(type, "image/", 6) != 0)
        return 0;
    return strcasecmp(type, "image/svg+xml") != 0
        && strcasecmp(type, "image/svg") != 0;
}

static int is_html_href_or_type(const char *type, const char *href)
{
    if (type && *type) {
        if (strncasecmp(type, "image/", 6) == 0)
            return 0;
        if (strstr(type, "html") || strstr(type, "HTML")
            || strstr(type, "xml") || strstr(type, "XML"))
            return 1;
    }
    if (!href || !*href)
        return 0;
    return ends_with_ci(href, ".xhtml") || ends_with_ci(href, ".html")
        || ends_with_ci(href, ".htm") || ends_with_ci(href, ".xml")
        || ends_with_ci(href, ".svg");
}

static int strcasestr_ascii(const char *haystack, const char *needle)
{
    if (!haystack || !needle || !*needle)
        return 0;
    size_t nlen = strlen(needle);
    for (const char *p = haystack; *p; ++p) {
        size_t i;
        for (i = 0; i < nlen && p[i]; ++i) {
            if (tolower((unsigned char)p[i]) != tolower((unsigned char)needle[i]))
                break;
        }
        if (i == nlen)
            return 1;
    }
    return 0;
}

static const char *detect_image_ext(const unsigned char *data, size_t size)
{
    if (!data || size < 4)
        return NULL;
    if (size >= 8 && data[0] == 0x89u && data[1] == 0x50u && data[2] == 0x4eu
        && data[3] == 0x47u && data[4] == 0x0du && data[5] == 0x0au
        && data[6] == 0x1au && data[7] == 0x0au)
        return ".png";
    if (data[0] == 0xffu && data[1] == 0xd8u && data[2] == 0xffu)
        return ".jpg";
    if (size >= 6 && memcmp(data, "GIF8", 4) == 0
        && (data[4] == '7' || data[4] == '9') && data[5] == 'a')
        return ".gif";
    if (data[0] == 'B' && data[1] == 'M')
        return ".bmp";
    if (size >= 12 && memcmp(data, "RIFF", 4) == 0
        && memcmp(data + 8, "WEBP", 4) == 0)
        return ".webp";
    return NULL;
}

static const char *cached_file_image_ext(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    unsigned char hdr[12];
    size_t n = fread(hdr, 1, sizeof(hdr), f);
    fclose(f);
    return detect_image_ext(hdr, n);
}

static int opf_cover_href_ex(const char *xml, size_t length, char *href,
                             size_t href_size, char *doc_href,
                             size_t doc_href_size)
{
    char cover_id[128] = "";
    char href_cover[BS_PATH_MAX] = "";
    char first_img[BS_PATH_MAX] = "";
    if (doc_href && doc_href_size)
        doc_href[0] = '\0';

    const char *p = xml;
    const char *end = xml + length;
    const char *tag_start = NULL;
    const char *tag_end = NULL;
    while (next_xml_tag(&p, end, &tag_start, &tag_end)) {
        if (tag_start >= tag_end || *tag_start == '/' || *tag_start == '!'
            || *tag_start == '?')
            continue;
        size_t tag_len = (size_t)(tag_end - tag_start);
        if (local_tag_is(tag_start, tag_len, "meta")) {
            char name[64];
            if (xml_attr(tag_start, tag_len, "name", name, sizeof(name))
                && strcasecmp(name, "cover") == 0)
                xml_attr(tag_start, tag_len, "content", cover_id, sizeof(cover_id));
        } else if (local_tag_is(tag_start, tag_len, "item")) {
            char props[256] = "";
            char type[64] = "";
            char item_href[BS_PATH_MAX] = "";
            xml_attr(tag_start, tag_len, "properties", props, sizeof(props));
            xml_attr(tag_start, tag_len, "media-type", type, sizeof(type));
            xml_attr(tag_start, tag_len, "href", item_href, sizeof(item_href));
            if (*item_href && has_xml_token(props, "cover-image")
                && !is_html_href_or_type(type, item_href)) {
                snprintf(href, href_size, "%s", item_href);
                return 1;
            }
        }
    }

    p = xml;
    while (*cover_id && next_xml_tag(&p, end, &tag_start, &tag_end)) {
        if (tag_start >= tag_end || *tag_start == '/' || *tag_start == '!'
            || *tag_start == '?')
            continue;
        size_t tag_len = (size_t)(tag_end - tag_start);
        if (local_tag_is(tag_start, tag_len, "item")) {
            char id[128] = "";
            char type[64] = "";
            char item_href[BS_PATH_MAX] = "";
            xml_attr(tag_start, tag_len, "id", id, sizeof(id));
            if (strcmp(id, cover_id) == 0
                && xml_attr(tag_start, tag_len, "href", item_href, sizeof(item_href))) {
                xml_attr(tag_start, tag_len, "media-type", type, sizeof(type));
                if (!is_html_href_or_type(type, item_href)) {
                    snprintf(href, href_size, "%s", item_href);
                    return 1;
                }
                if (doc_href && doc_href_size && !*doc_href)
                    snprintf(doc_href, doc_href_size, "%s", item_href);
            }
        }
    }

    /* Fallbacks for EPUBs without a direct raster cover-image (including
     * Calibre/KCC manga EPUBs): (1) raster image whose id or href mentions
     * "cover", (2) cover XHTML document from <meta name="cover"> or <guide>,
     * (3) first raster image item in the manifest. */
    p = xml;
    while (next_xml_tag(&p, end, &tag_start, &tag_end)) {
        if (tag_start >= tag_end || *tag_start == '/' || *tag_start == '!'
            || *tag_start == '?')
            continue;
        size_t tag_len = (size_t)(tag_end - tag_start);
        if (local_tag_is(tag_start, tag_len, "item")) {
            char id[128] = "";
            char type[64] = "";
            char item_href[BS_PATH_MAX] = "";
            xml_attr(tag_start, tag_len, "id", id, sizeof(id));
            xml_attr(tag_start, tag_len, "media-type", type, sizeof(type));
            xml_attr(tag_start, tag_len, "href", item_href, sizeof(item_href));
            if (!*item_href)
                continue;
            if (is_raster_media_type(type)) {
                if (strcasestr_ascii(id, "cover")) {
                    snprintf(href, href_size, "%s", item_href);
                    return 1;
                }
                if (!*href_cover && strcasestr_ascii(item_href, "cover"))
                    snprintf(href_cover, sizeof(href_cover), "%s", item_href);
                if (!*first_img)
                    snprintf(first_img, sizeof(first_img), "%s", item_href);
            }
        } else if (doc_href && doc_href_size && !*doc_href
                   && local_tag_is(tag_start, tag_len, "reference")) {
            char rtype[64] = "";
            char rhref[BS_PATH_MAX] = "";
            xml_attr(tag_start, tag_len, "type", rtype, sizeof(rtype));
            if (strcasecmp(rtype, "cover") == 0
                && xml_attr(tag_start, tag_len, "href", rhref, sizeof(rhref)))
                snprintf(doc_href, doc_href_size, "%s", rhref);
        }
    }
    if (*href_cover) {
        snprintf(href, href_size, "%s", href_cover);
        return 1;
    }
    if (doc_href && doc_href_size && *doc_href)
        return 0;
    if (*first_img) {
        snprintf(href, href_size, "%s", first_img);
        return 1;
    }
    return 0;
}

static int xhtml_first_image_href(const char *xml, size_t length, char *href,
                                  size_t href_size)
{
    const char *p = xml;
    const char *end = xml + length;
    const char *tag_start = NULL;
    const char *tag_end = NULL;
    while (next_xml_tag(&p, end, &tag_start, &tag_end)) {
        if (tag_start >= tag_end || *tag_start == '/' || *tag_start == '!'
            || *tag_start == '?')
            continue;
        size_t tag_len = (size_t)(tag_end - tag_start);
        if (local_tag_is(tag_start, tag_len, "img")
            && xml_attr(tag_start, tag_len, "src", href, href_size) && *href)
            return 1;
        if (local_tag_is(tag_start, tag_len, "image")
            && xml_attr_local(tag_start, tag_len, "href", href, href_size)
            && *href)
            return 1;
    }
    return 0;
}

static int write_cover(const char *path, const void *data, size_t size)
{
    char temp[BS_PATH_MAX + 32];
    snprintf(temp, sizeof(temp), "%s.tmp.%ld", path, (long)getpid());
    FILE *file = fopen(temp, "wb");
    if (!file)
        return 0;
    int ok = fwrite(data, 1, size, file) == size && fflush(file) == 0;
    if (fclose(file) != 0)
        ok = 0;
    if (ok)
        ok = rename(temp, path) == 0;
    if (!ok)
        unlink(temp);
    return ok;
}

static const char *cover_extension(const char *href)
{
    const char *dot = strrchr(href, '.');
    if (!dot)
        return ".img";
    if (!strcasecmp(dot, ".jpg") || !strcasecmp(dot, ".jpeg"))
        return ".jpg";
    if (!strcasecmp(dot, ".png"))
        return ".png";
    if (!strcasecmp(dot, ".gif"))
        return ".gif";
    if (!strcasecmp(dot, ".bmp"))
        return ".bmp";
    if (!strcasecmp(dot, ".webp"))
        return ".webp";
    return ".img";
}

static int cached_cover(const char *key, char out[BS_PATH_MAX])
{
    static const char *extensions[] = {
        ".png", ".jpg", ".gif", ".bmp", ".webp", ".img"
    };
    size_t i;
    for (i = 0; i < sizeof(extensions) / sizeof(extensions[0]); ++i) {
        snprintf(out, BS_PATH_MAX, COVER_CACHE_DIR "/%s%s", key, extensions[i]);
        if (!file_exists(out))
            continue;
        const char *detected = cached_file_image_ext(out);
        if (!detected) {
            /* Self-heal stale non-image files (e.g. HTML cover wrappers). */
            unlink(out);
            continue;
        }
        if (strcmp(extensions[i], ".img") == 0) {
            char renamed[BS_PATH_MAX];
            snprintf(renamed, sizeof(renamed), COVER_CACHE_DIR "/%s%s",
                     key, detected);
            if (rename(out, renamed) == 0)
                snprintf(out, BS_PATH_MAX, "%s", renamed);
        }
        return 1;
    }
    out[0] = '\0';
    return 0;
}

static int cbz_safe_entry_name(const char *name)
{
    if (!name || !*name)
        return 0;
    size_t len = strlen(name);
    if (len < 1 || len > 511 || name[0] == '/' || name[0] == '\\')
        return 0;
    if (len >= 2 && name[1] == ':')
        return 0;
    size_t comp = 0;
    for (size_t i = 0; i <= len; ++i) {
        char c = i < len ? name[i] : '/';
        unsigned char u = (unsigned char)c;
        if (i < len && (u < 0x20 || u == 0x7f))
            return 0;
        if (c == '/' || c == '\\') {
            if (comp == 0 || (comp == 2 && name[i - 2] == '.' && name[i - 1] == '.')
                || (comp == 1 && name[i - 1] == '.')
                || (comp == 8 && strncasecmp(name + i - comp, "__MACOSX", 8) == 0)
                || (comp >= 2 && name[i - comp] == '.' && name[i - comp + 1] == '_'))
                return 0;
            comp = 0;
        } else {
            ++comp;
        }
    }
    return 1;
}

static void *zip_resolve_href(mz_zip_archive *zip, const char *base_path,
                              const char *raw_href, size_t *size_out)
{
    char href[BS_PATH_MAX] = "";
    char decoded_href[BS_PATH_MAX] = "";
    char entry[BS_PATH_MAX] = "";
    *size_out = 0;
    if (!raw_href || !*raw_href)
        return NULL;
    snprintf(href, sizeof(href), "%s", raw_href);
    char *fragment = strchr(href, '#');
    if (fragment)
        *fragment = '\0';
    char *query = strchr(href, '?');
    if (query)
        *query = '\0';
    if (!*href)
        return NULL;
    snprintf(decoded_href, sizeof(decoded_href), "%s", href);
    percent_decode(decoded_href);

    void *data = NULL;
    if (normalized_zip_path(base_path, decoded_href, entry))
        data = zip_entry(zip, entry, size_out);
    if (!data && strcmp(entry, decoded_href) != 0 && safe_zip_path(decoded_href))
        data = zip_entry(zip, decoded_href, size_out);
    if (!data && strcmp(decoded_href, href) != 0) {
        char raw_entry[BS_PATH_MAX] = "";
        if (normalized_zip_path(base_path, href, raw_entry))
            data = zip_entry(zip, raw_entry, size_out);
    }
    return data;
}

static int is_cbz_junk_entry(const char *filename)
{
    if (!filename || !*filename)
        return 1;
    const char *p = filename;
    while (*p) {
        const char *slash = strpbrk(p, "/\\");
        size_t len = slash ? (size_t)(slash - p) : strlen(p);
        if (slash && len == 8 && strncasecmp(p, "__MACOSX", 8) == 0)
            return 1;
        if (!slash) {
            if (len >= 2 && p[0] == '.' && p[1] == '_')
                return 1;
            break;
        }
        p = slash + 1;
    }
    return 0;
}

static int extract_zip_first_image(mz_zip_archive *zip, const char *key,
                                   int allow_webp, char out[BS_PATH_MAX])
{
    int tried[16];
    int tried_count = 0;
    int pass;
    for (pass = 0; pass < (allow_webp ? 2 : 1); ++pass) {
        int want_webp = (pass == 1);
        while (tried_count < 16) {
            mz_uint i, best_idx = 0;
            int have_best = 0;
            char best_name[MZ_ZIP_MAX_ARCHIVE_FILENAME_SIZE] = {0};
            mz_uint nfiles = mz_zip_reader_get_num_files(zip);
            for (i = 0; i < nfiles; ++i) {
                int skip = 0;
                for (int t = 0; t < tried_count; ++t) {
                    if ((mz_uint)tried[t] == i) {
                        skip = 1;
                        break;
                    }
                }
                if (skip)
                    continue;
                mz_zip_archive_file_stat stat;
                if (!mz_zip_reader_file_stat(zip, i, &stat) || stat.m_is_directory
                    || !stat.m_is_supported || stat.m_uncomp_size == 0
                    || stat.m_uncomp_size > BS_COVER_LIMIT
                    || (stat.m_comp_size > 0
                        && stat.m_uncomp_size
                               > (mz_uint64)stat.m_comp_size * 200 + 65536)
                    || !cbz_safe_entry_name(stat.m_filename)
                    || is_cbz_junk_entry(stat.m_filename))
                    continue;
                const char *extension = cover_extension(stat.m_filename);
                if (!strcmp(extension, ".img"))
                    continue;
                int is_webp = (strcmp(extension, ".webp") == 0);
                if (is_webp != want_webp)
                    continue;
                if (!have_best || strcasecmp(stat.m_filename, best_name) < 0) {
                    best_idx = i;
                    have_best = 1;
                    snprintf(best_name, sizeof(best_name), "%s", stat.m_filename);
                }
            }
            if (!have_best)
                break;
            tried[tried_count++] = (int)best_idx;
            size_t image_size = 0;
            void *image = mz_zip_reader_extract_to_heap(zip, best_idx,
                                                        &image_size, 0);
            const char *real_ext =
                (image && image_size)
                    ? detect_image_ext((const unsigned char *)image, image_size)
                    : NULL;
            if (real_ext && (allow_webp || strcmp(real_ext, ".webp") != 0)) {
                mkdir(STATS_DIR, 0755);
                mkdir(COVER_CACHE_DIR, 0755);
                snprintf(out, BS_PATH_MAX, COVER_CACHE_DIR "/%s%s", key, real_ext);
                int ok = write_cover(out, image, image_size);
                mz_free(image);
                if (ok)
                    return 1;
                out[0] = '\0';
            } else {
                mz_free(image);
            }
        }
    }
    out[0] = '\0';
    return 0;
}

static int extract_epub_cover(const char *epub, const char *key,
                              int allow_webp, char out[BS_PATH_MAX])
{
    if (!file_exists(epub) || !safe_cache_key(key))
        return 0;
    if (cached_cover(key, out))
        return 1;

    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    if (!mz_zip_reader_init_file(&zip, epub, 0))
        return 0;

    size_t container_size = 0;
    char *container = zip_entry(&zip, "META-INF/container.xml", &container_size);
    char opf[BS_PATH_MAX] = "";
    int have_opf = container
        && find_first_attr(container, container_size, "rootfile", "full-path",
                           opf, sizeof(opf))
        && safe_zip_path(opf);
    mz_free(container);

    size_t opf_size = 0;
    char *opf_xml = have_opf ? zip_entry(&zip, opf, &opf_size) : NULL;
    char href[BS_PATH_MAX] = "";
    char doc_href[BS_PATH_MAX] = "";
    int have_href = opf_xml
        && opf_cover_href_ex(opf_xml, opf_size, href, sizeof(href),
                             doc_href, sizeof(doc_href));
    mz_free(opf_xml);

    int ok = 0;
    size_t image_size = 0;
    void *image = NULL;
    const char *real_ext = NULL;

    /* If <meta name="cover"> or <guide> pointed at an XHTML cover page, check
     * its embedded <img>/<image> first so we don't pick a random interior image. */
    if (!have_href && *doc_href) {
        size_t doc_size = 0;
        char *doc_xml = zip_resolve_href(&zip, opf, doc_href, &doc_size);
        if (doc_xml && doc_size) {
            char doc_entry[BS_PATH_MAX] = "";
            char img_href[BS_PATH_MAX] = "";
            if (xhtml_first_image_href(doc_xml, doc_size, img_href,
                                       sizeof(img_href))) {
                char decoded_doc[BS_PATH_MAX] = "";
                snprintf(decoded_doc, sizeof(decoded_doc), "%s", doc_href);
                percent_decode(decoded_doc);
                if (!normalized_zip_path(opf, decoded_doc, doc_entry))
                    snprintf(doc_entry, sizeof(doc_entry), "%s", opf);
                image = zip_resolve_href(&zip, doc_entry, img_href, &image_size);
                real_ext = (image && image_size)
                    ? detect_image_ext((const unsigned char *)image, image_size)
                    : NULL;
                if (!real_ext || (!allow_webp && strcmp(real_ext, ".webp") == 0)) {
                    mz_free(image);
                    image = NULL;
                    real_ext = NULL;
                }
            }
        }
        mz_free(doc_xml);
    }

    if (!image && have_href) {
        image = zip_resolve_href(&zip, opf, href, &image_size);
        real_ext = (image && image_size)
            ? detect_image_ext((const unsigned char *)image, image_size)
            : NULL;
        if (!real_ext || (!allow_webp && strcmp(real_ext, ".webp") == 0)) {
            mz_free(image);
            image = NULL;
            real_ext = NULL;
        }
    }

    if (image && image_size > 0 && real_ext) {
        mkdir(STATS_DIR, 0755);
        mkdir(COVER_CACHE_DIR, 0755);
        snprintf(out, BS_PATH_MAX, COVER_CACHE_DIR "/%s%s", key, real_ext);
        ok = write_cover(out, image, image_size);
        mz_free(image);
    }

    /* Final fallback for non-standard / KCC manga EPUBs: pick the earliest
     * valid raster image directly from the archive. */
    if (!ok)
        ok = extract_zip_first_image(&zip, key, allow_webp, out);

    mz_zip_reader_end(&zip);
    if (!ok)
        out[0] = '\0';
    return ok;
}

static int extract_cbz_cover(const char *cbz, const char *key,
                             int allow_webp, char out[BS_PATH_MAX])
{
    if (!file_exists(cbz) || !safe_cache_key(key))
        return 0;
    if (cached_cover(key, out))
        return 1;

    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    if (!mz_zip_reader_init_file(&zip, cbz, 0))
        return 0;

    int ok = extract_zip_first_image(&zip, key, allow_webp, out);
    mz_zip_reader_end(&zip);
    if (!ok)
        out[0] = '\0';
    return ok;
}

static size_t base64_decode(const char *src, size_t src_len,
                            unsigned char *dst, size_t dst_cap)
{
    static const unsigned char table[256] = {
        ['A']=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,
        ['a']=26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,
        ['0']=52,53,54,55,56,57,58,59,60,61, ['+']=62, ['/']=63
    };
    size_t out = 0;
    unsigned int buf = 0;
    int bits = 0;
    size_t i;
    for (i = 0; i < src_len && out < dst_cap; ++i) {
        unsigned char c = (unsigned char)src[i];
        if (c == '=' || c == '\0') break;
        if (isspace(c)) continue;
        if (!isalnum(c) && c != '+' && c != '/') break;
        buf = (buf << 6) | table[c];
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            dst[out++] = (unsigned char)(buf >> bits);
        }
    }
    return out;
}

static int read_plain_file(const char *path, char **data, size_t *size)
{
    struct stat st;
    *data = NULL;
    *size = 0;
    if (stat(path, &st) != 0 || st.st_size <= 0
        || (size_t)st.st_size > BS_COVER_LIMIT)
        return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    *data = malloc((size_t)st.st_size + 1);
    if (!*data) { fclose(f); return 0; }
    *size = fread(*data, 1, (size_t)st.st_size, f);
    fclose(f);
    if (*size != (size_t)st.st_size) {
        free(*data); *data = NULL; *size = 0; return 0;
    }
    (*data)[*size] = '\0';
    return 1;
}

typedef struct {
    char *data;
    size_t size;
    size_t cap;
    size_t limit;
} gzip_buf;

static int gzip_put_cb(const void *chunk, int len, void *user)
{
    gzip_buf *buf = user;
    if (len < 0)
        return 0;
    size_t n = (size_t)len;
    if (n == 0)
        return 1;
    if (n > buf->limit || buf->size > buf->limit - n)
        return 0;
    if (buf->size + n + 1 > buf->cap) {
        size_t next = buf->cap ? buf->cap * 2 : 4096;
        while (next < buf->size + n + 1) {
            if (next >= buf->limit + 1) {
                next = buf->limit + 1;
                break;
            }
            next = next > (buf->limit + 1) / 2 ? buf->limit + 1 : next * 2;
        }
        char *grown = realloc(buf->data, next);
        if (!grown)
            return 0;
        buf->data = grown;
        buf->cap = next;
    }
    memcpy(buf->data + buf->size, chunk, n);
    buf->size += n;
    buf->data[buf->size] = '\0';
    return 1;
}

/* Decompress an RFC 1952 gzip buffer (such as .fb2.gz) using miniz's raw
 * inflate callback API so memory growth is strictly capped at BS_COVER_LIMIT
 * during inflation and the CRC-32 / ISIZE trailer is verified. */
static int gunzip_buffer(const unsigned char *u, size_t raw_size,
                         char **data, size_t *size)
{
    *data = NULL;
    *size = 0;
    if (!u || raw_size < 18 || u[0] != 0x1fu || u[1] != 0x8bu || u[2] != 8u
        || (u[3] & 0xe0u) != 0u)
        return 0;

    unsigned char flg = u[3];
    size_t pos = 10;
    if (flg & 0x04u) { /* FEXTRA */
        if (pos + 2 > raw_size)
            return 0;
        size_t xlen = (size_t)u[pos] | ((size_t)u[pos + 1] << 8);
        pos += 2;
        if (xlen > raw_size - pos)
            return 0;
        pos += xlen;
    }
    if (flg & 0x08u) { /* FNAME */
        while (pos < raw_size && u[pos] != 0)
            ++pos;
        if (pos >= raw_size)
            return 0;
        ++pos;
    }
    if (flg & 0x10u) { /* FCOMMENT */
        while (pos < raw_size && u[pos] != 0)
            ++pos;
        if (pos >= raw_size)
            return 0;
        ++pos;
    }
    if (flg & 0x02u) { /* FHCRC */
        if (pos + 2 > raw_size)
            return 0;
        mz_uint32 hcrc = (mz_uint32)mz_crc32(MZ_CRC32_INIT, u, pos) & 0xffffu;
        mz_uint32 expect_hcrc =
            (mz_uint32)u[pos] | ((mz_uint32)u[pos + 1] << 8);
        if (hcrc != expect_hcrc)
            return 0;
        pos += 2;
    }
    if (pos + 8 > raw_size)
        return 0;

    size_t deflate_len = raw_size - pos - 8;
    if (deflate_len == 0)
        return 0;

    gzip_buf buf = {NULL, 0, 0, BS_COVER_LIMIT};
    size_t in_size = deflate_len;
    int rc = tinfl_decompress_mem_to_callback(u + pos, &in_size, gzip_put_cb,
                                              &buf, 0);
    if (rc != 1 || !buf.data || buf.size == 0) {
        free(buf.data);
        return 0;
    }

    const unsigned char *trailer = u + raw_size - 8;
    mz_uint32 expect_crc = MZ_READ_LE32(trailer);
    mz_uint32 expect_isize = MZ_READ_LE32(trailer + 4);
    mz_uint32 actual_crc = (mz_uint32)mz_crc32(
        MZ_CRC32_INIT, (const unsigned char *)buf.data, buf.size);
    if (actual_crc != expect_crc
        || (mz_uint32)(buf.size & 0xffffffffu) != expect_isize) {
        free(buf.data);
        return 0;
    }

    *data = buf.data;
    *size = buf.size;
    return 1;
}

static int read_gzip_file(const char *path, char **data, size_t *size)
{
    char *raw = NULL;
    size_t raw_size = 0;
    *data = NULL;
    *size = 0;
    if (!read_plain_file(path, &raw, &raw_size))
        return 0;
    int ok = gunzip_buffer((const unsigned char *)raw, raw_size, data, size);
    free(raw);
    return ok;
}

static int fb2_find_cover_in_xml(const char *xml, size_t xml_size,
                                 unsigned char **image_out,
                                 size_t *image_size_out,
                                 char ext_out[16])
{
    *image_out = NULL;
    *image_size_out = 0;
    ext_out[0] = '\0';
    if (!xml || !xml_size)
        return 0;

    /* Find <image ... href="#id"/> inside <coverpage> */
    char cover_id[256] = "";
    const char *p = xml;
    const char *end = xml + xml_size;
    const char *tag_start = NULL;
    const char *tag_end = NULL;
    int in_coverpage = 0;
    while (next_xml_tag(&p, end, &tag_start, &tag_end)) {
        if (tag_start >= tag_end || *tag_start == '!' || *tag_start == '?')
            continue;
        size_t tag_len = (size_t)(tag_end - tag_start);
        if (!in_coverpage) {
            if (*tag_start != '/' && tag_end[-1] != '/'
                && local_tag_is(tag_start, tag_len, "coverpage"))
                in_coverpage = 1;
        } else {
            if (*tag_start == '/') {
                if (tag_len > 1
                    && local_tag_is(tag_start + 1, tag_len - 1, "coverpage"))
                    break;
            } else if (local_tag_is(tag_start, tag_len, "image")) {
                xml_attr_local(tag_start, tag_len, "href", cover_id,
                               sizeof(cover_id));
                break;
            }
        }
    }

    /* Strip leading '#' */
    const char *binary_id = cover_id;
    if (*binary_id == '#') ++binary_id;
    if (!*binary_id)
        return 0;

    /* Find <binary id="binary_id" ...>base64</binary> */
    p = xml;
    while (next_xml_tag(&p, end, &tag_start, &tag_end)) {
        if (tag_start >= tag_end || *tag_start == '/' || *tag_start == '!'
            || *tag_start == '?' || tag_end[-1] == '/')
            continue;
        size_t tag_len = (size_t)(tag_end - tag_start);
        if (!local_tag_is(tag_start, tag_len, "binary"))
            continue;
        char id[256] = "";
        xml_attr(tag_start, tag_len, "id", id, sizeof(id));
        if (strcmp(id, binary_id) != 0)
            continue;
        char content_type[64] = "";
        xml_attr(tag_start, tag_len, "content-type", content_type,
                 sizeof(content_type));
        const char *b64_start = p;
        const char *b64_end = memchr(b64_start, '<', (size_t)(end - b64_start));
        if (!b64_end)
            break;
        size_t b64_len = (size_t)(b64_end - b64_start);
        size_t max_decoded = b64_len * 3 / 4 + 4;
        if (max_decoded > BS_COVER_LIMIT)
            break;
        unsigned char *image = malloc(max_decoded);
        if (!image)
            break;
        size_t image_size = base64_decode(b64_start, b64_len, image, max_decoded);
        if (image_size > 0) {
            size_t ci;
            for (ci = 0; content_type[ci]; ++ci)
                content_type[ci] = (char)tolower((unsigned char)content_type[ci]);
            const char *ext = ".img";
            if (strstr(content_type, "jpeg") || strstr(content_type, "jpg"))
                ext = ".jpg";
            else if (strstr(content_type, "png"))
                ext = ".png";
            else if (strstr(content_type, "gif"))
                ext = ".gif";
            else if (strstr(content_type, "bmp"))
                ext = ".bmp";
            else
                ext = cover_extension(binary_id);
            snprintf(ext_out, 16, "%s", ext);
            *image_out = image;
            *image_size_out = image_size;
            return 1;
        }
        free(image);
        break;
    }
    return 0;
}

static int extract_fb2_cover(const char *path, const char *key,
                             char out[BS_PATH_MAX])
{
    if (!file_exists(path) || !safe_cache_key(key))
        return 0;
    if (cached_cover(key, out))
        return 1;

    char *xml = NULL;
    size_t xml_size = 0;
    int xml_is_mz = 0;

    if (ends_with_ci(path, ".zip")) {
        mz_zip_archive zip;
        memset(&zip, 0, sizeof(zip));
        if (!mz_zip_reader_init_file(&zip, path, 0))
            return 0;
        mz_uint count = mz_zip_reader_get_num_files(&zip);
        mz_uint i;
        for (i = 0; i < count; ++i) {
            mz_zip_archive_file_stat st;
            if (!mz_zip_reader_file_stat(&zip, i, &st) || st.m_is_directory
                || !st.m_is_supported || st.m_uncomp_size == 0
                || st.m_uncomp_size > BS_COVER_LIMIT
                || (st.m_comp_size > 0
                    && st.m_uncomp_size
                           > (mz_uint64)st.m_comp_size * 200 + 65536)
                || !bs_valid_zip_entry_name(st.m_filename,
                                            strlen(st.m_filename)))
                continue;
            if (ends_with_ci(st.m_filename, ".fb2")) {
                xml = mz_zip_reader_extract_to_heap(&zip, i, &xml_size, 0);
                xml_is_mz = 1;
                break;
            }
        }
        mz_zip_reader_end(&zip);
    } else if (ends_with_ci(path, ".gz")) {
        read_gzip_file(path, &xml, &xml_size);
    } else {
        read_plain_file(path, &xml, &xml_size);
    }
    if (!xml || !xml_size) {
        if (xml_is_mz)
            mz_free(xml);
        else
            free(xml);
        return 0;
    }

    int ok = 0;
    unsigned char *image = NULL;
    size_t image_size = 0;
    char ext[16] = "";
    if (fb2_find_cover_in_xml(xml, xml_size, &image, &image_size, ext)) {
        const char *real_ext = detect_image_ext(image, image_size);
        if (real_ext) {
            mkdir(STATS_DIR, 0755);
            mkdir(COVER_CACHE_DIR, 0755);
            snprintf(out, BS_PATH_MAX, COVER_CACHE_DIR "/%s%s", key, real_ext);
            ok = write_cover(out, image, image_size);
        }
        free(image);
    }
    if (xml_is_mz)
        mz_free(xml);
    else
        free(xml);
    if (!ok) out[0] = '\0';
    return ok;
}

static int remembered_cover_key(sqlite3 *stats, int64_t bookid,
                                const char *title, char key[128])
{
    sqlite3_stmt *statement = NULL;
    key[0] = '\0';
    if (!stats)
        return 0;
    if (bookid > 0) {
        const char *id_sql =
            "SELECT cover FROM books WHERE book_id=?1"
            " AND cover IS NOT NULL AND cover<>'' LIMIT 1";
        if (sqlite3_prepare_v2(stats, id_sql, -1, &statement, NULL) == SQLITE_OK) {
            sqlite3_bind_int64(statement, 1, bookid);
            if (sqlite3_step(statement) == SQLITE_ROW) {
                const char *val = (const char *)sqlite3_column_text(statement, 0);
                if (safe_cache_key(val))
                    snprintf(key, 128, "%s", val);
            }
        }
        sqlite3_finalize(statement);
        if (*key != '\0')
            return 1;
    }
    if (!title || !*title)
        return 0;
    statement = NULL;
    const char *sql =
        "SELECT cover FROM books WHERE lower(trim(title))=lower(trim(?1))"
        " AND cover IS NOT NULL AND cover<>'' LIMIT 1";
    if (sqlite3_prepare_v2(stats, sql, -1, &statement, NULL) != SQLITE_OK)
        return 0;
    sqlite3_bind_text(statement, 1, title, -1, SQLITE_TRANSIENT);
    if (sqlite3_step(statement) == SQLITE_ROW) {
        const char *val = (const char *)sqlite3_column_text(statement, 0);
        if (safe_cache_key(val))
            snprintf(key, 128, "%s", val);
    }
    sqlite3_finalize(statement);
    return *key != '\0';
}

static int find_firmware_cover(const char *fw_key, const char *hash_key,
                               char out[BS_PATH_MAX])
{
    static const char *exts[] = {".png", ".jpg", ".jpeg"};
    const char *keys[2] = {fw_key, hash_key};
    out[0] = '\0';
    for (int k = 0; k < 2; ++k) {
        if (!safe_cache_key(keys[k]))
            continue;
        for (size_t e = 0; e < sizeof(exts) / sizeof(exts[0]); ++e) {
            snprintf(out, BS_PATH_MAX, COVER_DIR "/%s%s", keys[k], exts[e]);
            if (file_exists(out))
                return 1;
        }
    }
    if (strncmp(COVER_DIR, "/mnt/ext1/", 10) == 0) {
        for (int k = 0; k < 2; ++k) {
            if (!safe_cache_key(keys[k]))
                continue;
            for (size_t e = 0; e < sizeof(exts) / sizeof(exts[0]); ++e) {
                snprintf(out, BS_PATH_MAX, "/mnt/ext1/system/cache/cover/%s%s",
                         keys[k], exts[e]);
                if (file_exists(out))
                    return 1;
            }
        }
    }
    out[0] = '\0';
    return 0;
}

static void resolve_cover_rows(sqlite3_stmt *statement, int64_t bookid,
                               char remembered[128],
                               char remembered_hash[128],
                               char fallback[BS_PATH_MAX],
                               char out[BS_PATH_MAX])
{
    while (sqlite3_step(statement) == SQLITE_ROW) {
        const char *path = (const char *)sqlite3_column_text(statement, 0);
        /* Our own cache is keyed by the hash alone. The same book is
         * indexed once per storage, so the firmware's "<storageid><hash>"
         * would give one book two keys and flip between them whenever the
         * row order changes -- orphaning the cached image each time. */
        const char *key = (const char *)sqlite3_column_text(statement, 1);
        const char *fw_key = (const char *)sqlite3_column_text(statement, 2);
        char synth_key[64] = "";
        if (!safe_cache_key(key) && bookid > 0) {
            snprintf(synth_key, sizeof(synth_key), "book_%lld",
                     (long long)bookid);
            key = synth_key;
        }
        if (safe_cache_key(key)) {
            if (safe_cache_key(fw_key))
                snprintf(remembered, 128, "%s", fw_key);
            snprintf(remembered_hash, 128, "%s", key);
            if (!*fallback && !cached_cover(key, fallback))
                (void)find_firmware_cover(fw_key, key, fallback);
            if (!path || !*path)
                continue;
            int allow_webp = (*fallback == '\0');
            if (ends_with_ci(path, ".fb2") || ends_with_ci(path, ".fb2.zip")
                || ends_with_ci(path, ".fb2.gz")) {
                if (extract_fb2_cover(path, key, out))
                    break;
            } else if (ends_with_ci(path, ".cbz")) {
                if (extract_cbz_cover(path, key, allow_webp, out))
                    break;
            } else if (ends_with_ci(path, ".epub")) {
                if (extract_epub_cover(path, key, allow_webp, out))
                    break;
            }
        }
    }
}

typedef struct {
    int64_t book_id;
    char norm_title[BS_TITLE_MAX];
    char path[BS_PATH_MAX];
    char hash_key[128];
    char fw_key[128];
} cover_title_entry;

typedef struct {
    cover_title_entry *items;
    size_t count;
    int built;
} cover_title_index;

static void cover_title_index_free(cover_title_index *idx)
{
    if (!idx)
        return;
    free(idx->items);
    memset(idx, 0, sizeof(*idx));
}

static void cover_title_index_build(sqlite3 *explorer, cover_title_index *idx)
{
    if (!explorer || !idx || idx->built)
        return;
    idx->built = 1;
    sqlite3_stmt *st = NULL;
    const char *nsql =
        "SELECT b.id, IFNULL(b.title,''),"
        " IFNULL(fo.name,'')||'/'||f.filename,"
        " lower(hex(f.fast_hash)),"
        " f.storageid||lower(hex(f.fast_hash))"
        " FROM books_impl b JOIN files f ON f.book_id=b.id"
        " LEFT JOIN folders fo ON fo.id=f.folder_id"
        " ORDER BY f.modification_time DESC,f.storageid ASC";
    if (sqlite3_prepare_v2(explorer, nsql, -1, &st, NULL) != SQLITE_OK)
        return;
    size_t cap = 0;
    while (sqlite3_step(st) == SQLITE_ROW) {
        const char *cand_title = (const char *)sqlite3_column_text(st, 1);
        if (!cand_title || !*cand_title)
            continue;
        char norm[BS_TITLE_MAX];
        normalize_title(cand_title, norm);
        if (!*norm)
            continue;
        if (idx->count == cap) {
            size_t next = cap ? cap * 2 : 64;
            cover_title_entry *grown = realloc(idx->items, next * sizeof(*grown));
            if (!grown)
                break;
            idx->items = grown;
            cap = next;
        }
        cover_title_entry *e = &idx->items[idx->count++];
        memset(e, 0, sizeof(*e));
        e->book_id = sqlite3_column_int64(st, 0);
        snprintf(e->norm_title, sizeof(e->norm_title), "%s", norm);
        const char *path = (const char *)sqlite3_column_text(st, 2);
        const char *key = (const char *)sqlite3_column_text(st, 3);
        const char *fw_key = (const char *)sqlite3_column_text(st, 4);
        if (path)
            snprintf(e->path, sizeof(e->path), "%s", path);
        if (key)
            snprintf(e->hash_key, sizeof(e->hash_key), "%s", key);
        if (fw_key)
            snprintf(e->fw_key, sizeof(e->fw_key), "%s", fw_key);
    }
    sqlite3_finalize(st);
}

static void resolve_cover(sqlite3 *explorer, sqlite3 *stats, int64_t bookid,
                          const char *title, cover_title_index *title_idx,
                          char out[BS_PATH_MAX])
{
    sqlite3_stmt *statement = NULL;
    char remembered[128] = "";
    char remembered_hash[128] = "";
    char fallback[BS_PATH_MAX] = "";
    out[0] = '\0';
    if (bookid <= 0 && (!title || !*title))
        return;

    if (explorer && bookid > 0) {
        const char *id_sql =
            "SELECT IFNULL(fo.name,'')||'/'||f.filename,"
            " lower(hex(f.fast_hash)),"
            " f.storageid||lower(hex(f.fast_hash))"
            " FROM files f LEFT JOIN folders fo ON fo.id=f.folder_id"
            " WHERE f.book_id=?1"
            " ORDER BY f.modification_time DESC,f.storageid ASC";
        if (sqlite3_prepare_v2(explorer, id_sql, -1, &statement, NULL)
            == SQLITE_OK) {
            sqlite3_bind_int64(statement, 1, bookid);
            resolve_cover_rows(statement, bookid, remembered, remembered_hash,
                               fallback, out);
        }
        sqlite3_finalize(statement);
        statement = NULL;
    }

    if (!*out && explorer && title && *title) {
        const char *sql =
            "SELECT IFNULL(fo.name,'')||'/'||f.filename,"
            " lower(hex(f.fast_hash)),"
            " f.storageid||lower(hex(f.fast_hash))"
            " FROM books_impl b JOIN files f ON f.book_id=b.id"
            " LEFT JOIN folders fo ON fo.id=f.folder_id"
            " WHERE lower(trim(b.title))=lower(trim(?1))"
            " ORDER BY f.modification_time DESC,f.storageid ASC";
        if (sqlite3_prepare_v2(explorer, sql, -1, &statement, NULL)
            == SQLITE_OK) {
            sqlite3_bind_text(statement, 1, title, -1, SQLITE_TRANSIENT);
            resolve_cover_rows(statement, bookid, remembered, remembered_hash,
                               fallback, out);
        }
        sqlite3_finalize(statement);
        statement = NULL;
    }

    /* Normalized-title match when a completed book was re-imported with
     * slightly different punctuation or zero-padded volume numbering
     * (e.g. "Medalist Vol. 7" vs "Medalist Vol. 07"). Uses a lazy batch
     * index so coverless books never trigger O(N*M) full SQLite JOIN scans. */
    if (!*out && explorer && title && *title) {
        char want_norm[BS_TITLE_MAX];
        normalize_title(title, want_norm);
        if (*want_norm) {
            cover_title_index local_idx;
            memset(&local_idx, 0, sizeof(local_idx));
            cover_title_index *idx = title_idx ? title_idx : &local_idx;
            cover_title_index_build(explorer, idx);
            for (size_t i = 0; i < idx->count; ++i) {
                const cover_title_entry *e = &idx->items[i];
                if (!same_book(want_norm, e->norm_title))
                    continue;
                const char *key = e->hash_key;
                const char *fw_key = e->fw_key;
                const char *path = e->path;
                char synth_key[64] = "";
                if (!safe_cache_key(key) && e->book_id > 0) {
                    snprintf(synth_key, sizeof(synth_key), "book_%lld",
                             (long long)e->book_id);
                    key = synth_key;
                }
                if (!safe_cache_key(key))
                    continue;
                if (safe_cache_key(fw_key))
                    snprintf(remembered, 128, "%s", fw_key);
                snprintf(remembered_hash, 128, "%s", key);
                if (!*fallback && !cached_cover(key, fallback))
                    (void)find_firmware_cover(fw_key, key, fallback);
                if (!*path)
                    continue;
                int allow_webp = (*fallback == '\0');
                if (ends_with_ci(path, ".fb2")
                    || ends_with_ci(path, ".fb2.zip")
                    || ends_with_ci(path, ".fb2.gz")) {
                    if (extract_fb2_cover(path, key, out))
                        break;
                } else if (ends_with_ci(path, ".cbz")) {
                    if (extract_cbz_cover(path, key, allow_webp, out))
                        break;
                } else if (ends_with_ci(path, ".epub")) {
                    if (extract_epub_cover(path, key, allow_webp, out))
                        break;
                }
            }
            if (!title_idx)
                cover_title_index_free(&local_idx);
        }
    }

    if (!*out && *fallback)
        snprintf(out, BS_PATH_MAX, "%s", fallback);
    if (!*out && !*remembered)
        remembered_cover_key(stats, bookid, title, remembered);
    if (!*out && (safe_cache_key(remembered) || safe_cache_key(remembered_hash))) {
        /* Try the exact hash when known, the full remembered key, then strip
         * a 1..4 digit storageid prefix before falling back to firmware cache. */
        int found = 0;
        if (safe_cache_key(remembered_hash))
            found = cached_cover(remembered_hash, out);
        if (!found && safe_cache_key(remembered))
            found = cached_cover(remembered, out);
        if (!found && safe_cache_key(remembered)) {
            size_t skip;
            for (skip = 1;
                 skip <= 4 && isdigit((unsigned char)remembered[skip - 1])
                 && remembered[skip] != '\0';
                 ++skip) {
                if (cached_cover(remembered + skip, out)) {
                    found = 1;
                    break;
                }
            }
        }
        if (!found)
            (void)find_firmware_cover(remembered, remembered_hash, out);
    }
}

static void finished_free(finished_list *list)
{
    free(list->items);
    memset(list, 0, sizeof(*list));
}

static int finished_add(finished_list *list, int64_t book_id, bs_date day,
                        const char *title, const char *author, int cpage,
                        int npage, const char *cover_key, int has_file)
{
    char words[BS_TITLE_MAX];
    normalize_title(title, words);
    size_t i;
    for (i = 0; i < list->count; ++i)
        if (same_book(list->items[i].words, words))
            break;
    if (i == list->count) {
        finished_book *grown = realloc(list->items,
            (list->count + 1) * sizeof(*list->items));
        if (!grown)
            return -1;
        list->items = grown;
        memset(&list->items[list->count], 0, sizeof(*list->items));
        list->items[list->count].book_id = book_id;
        list->items[list->count].day = day;
        snprintf(list->items[list->count].title, BS_TITLE_MAX, "%s", title);
        snprintf(list->items[list->count].author, BS_AUTHOR_MAX, "%s",
                 author ? author : "");
        snprintf(list->items[list->count].words, BS_TITLE_MAX, "%s", words);
        snprintf(list->items[list->count].cover_key,
                 sizeof(list->items[list->count].cover_key), "%s",
                 cover_key ? cover_key : "");
        list->items[list->count].cpage = cpage;
        list->items[list->count].npage = npage;
        list->items[list->count].has_file = has_file;
        ++list->count;
        return 0;
    }

    finished_book *book = &list->items[i];
    int new_day = day.year * 10000 + day.month * 100 + day.day;
    int old_day = book->day.year * 10000 + book->day.month * 100 + book->day.day;
    if (new_day < old_day)
        book->day = day;
    if (book_id > 0 && (book->book_id <= 0 || (has_file && !book->has_file)))
        book->book_id = book_id;
    if (has_file && !book->has_file) {
        snprintf(book->title, BS_TITLE_MAX, "%s", title);
        snprintf(book->words, BS_TITLE_MAX, "%s", words);
        book->has_file = 1;
    }
    if (!*book->author && author && *author)
        snprintf(book->author, BS_AUTHOR_MAX, "%s", author);
    if (!*book->cover_key && cover_key && *cover_key)
        snprintf(book->cover_key, sizeof(book->cover_key), "%s", cover_key);
    if (book->npage <= 0 && npage > 0) {
        book->cpage = cpage;
        book->npage = npage;
    }
    return 0;
}

/* Returns 0 on SQLITE_DONE, -1 on SQLite error/busy, -2 on OOM. */
static int finished_collect(sqlite3_stmt *statement, sqlite3_stmt *unread_check,
                            finished_list *out)
{
    int rc;
    while ((rc = sqlite3_step(statement)) == SQLITE_ROW) {
        bs_date day;
        int64_t book_id = sqlite3_column_int64(statement, 0);
        const char *date = (const char *)sqlite3_column_text(statement, 1);
        const char *title = (const char *)sqlite3_column_text(statement, 2);
        const char *author = (const char *)sqlite3_column_text(statement, 4);
        int cpage = sqlite3_column_int(statement, 5);
        int npage = sqlite3_column_int(statement, 6);
        const char *cover_key = (const char *)sqlite3_column_text(statement, 7);
        if (!parse_date(date, &day))
            continue;
        if (unread_check && book_id > 0) {
            int skip = 0;
            sqlite3_reset(unread_check);
            sqlite3_clear_bindings(unread_check);
            sqlite3_bind_int64(unread_check, 1, book_id);
            if (sqlite3_step(unread_check) == SQLITE_ROW
                && sqlite3_column_int(unread_check, 0) == 0)
                skip = 1;
            sqlite3_reset(unread_check);
            if (skip)
                continue;
        }
        if (finished_add(out, book_id, day, title ? title : "?",
                         author ? author : "", cpage, npage,
                         cover_key ? cover_key : "",
                         sqlite3_column_int(statement, 3)) != 0)
            return -2;
    }
    return rc == SQLITE_DONE ? 0 : -1;
}

static int finished_compare(const void *a, const void *b)
{
    const finished_book *left = a;
    const finished_book *right = b;
    int l = left->day.year * 10000 + left->day.month * 100 + left->day.day;
    int r = right->day.year * 10000 + right->day.month * 100 + right->day.day;
    return (l > r) - (l < r);
}

static int finished_books(bs_context *context, int with_covers,
                          int allow_local_only, finished_list *out,
                          bs_error *error)
{
    memset(out, 0, sizeof(*out));
    sqlite3 *db = bs_open_explorer(context->explorer_path);
    if (!db && !allow_local_only)
        return fail(error, 3, "Firmware library database is unavailable");

    sqlite3_stmt *statement = NULL;
    sqlite3_stmt *unread_check = NULL;
    if (db) {
        const char *sql =
            "SELECT b.id, date(s.completed_ts,'unixepoch','localtime'),"
            " IFNULL(b.title,'?'),"
            " EXISTS(SELECT 1 FROM files f WHERE f.book_id=b.id),"
            " IFNULL(b.author,''), IFNULL(s.cpage,0), IFNULL(s.npage,0), ''"
            " FROM ("
            "   SELECT bookid, cpage, npage, completed, completed_ts,"
            "     ROW_NUMBER() OVER ("
            "       PARTITION BY bookid ORDER BY profileid ASC, rowid ASC"
            "     ) AS rn"
            "   FROM books_settings"
            " ) s JOIN books_impl b ON b.id=s.bookid"
            " WHERE s.rn=1 AND s.completed=1 AND s.completed_ts>0"
            " ORDER BY s.completed_ts";
        if (sqlite3_prepare_v2(db, sql, -1, &statement, NULL) != SQLITE_OK) {
            if (!allow_local_only) {
                sql_fail(error, db, "Unsupported firmware library schema");
                sqlite3_close(db);
                return -1;
            }
            sqlite3_close(db);
            db = NULL;
        } else {
            int collect_rc = finished_collect(statement, NULL, out);
            sqlite3_finalize(statement);
            statement = NULL;
            if (collect_rc == -2) {
                sqlite3_close(db);
                finished_free(out);
                return fail(error, 4, "Out of memory");
            }
            if (collect_rc != 0) {
                if (!allow_local_only) {
                    sql_fail(error, db, "Could not load finished books");
                    sqlite3_close(db);
                    finished_free(out);
                    return -1;
                }
                sqlite3_close(db);
                db = NULL;
                finished_free(out);
            }
        }
    }

    if (db) {
        const char *unread_sql =
            "SELECT completed FROM books_settings"
            " WHERE bookid=?1 ORDER BY profileid ASC, rowid ASC LIMIT 1";
        if (sqlite3_prepare_v2(db, unread_sql, -1, &unread_check, NULL)
            != SQLITE_OK) {
            if (!allow_local_only) {
                sql_fail(error, db, "Unsupported firmware library schema");
                sqlite3_close(db);
                finished_free(out);
                return -1;
            }
            unread_check = NULL;
        }
    }

    const char *saved_sql =
        "SELECT book_id, date(completed_ts,'unixepoch','localtime'),"
        " IFNULL(title,'?'), 0,"
        " IFNULL(author,''), IFNULL(cpage,0), IFNULL(npage,0), IFNULL(cover,'')"
        " FROM books WHERE completed=1 AND completed_ts>0 ORDER BY completed_ts";
    if (sqlite3_prepare_v2(context->stats, saved_sql, -1, &statement, NULL)
        != SQLITE_OK) {
        sqlite3_finalize(unread_check);
        if (db)
            sqlite3_close(db);
        finished_free(out);
        return sql_fail(error, context->stats,
                        "Could not load saved finished books");
    }
    int saved_rc = finished_collect(statement, unread_check, out);
    sqlite3_finalize(statement);
    sqlite3_finalize(unread_check);
    if (saved_rc != 0) {
        if (db)
            sqlite3_close(db);
        finished_free(out);
        if (saved_rc == -2)
            return fail(error, 4, "Out of memory");
        return sql_fail(error, context->stats,
                        "Could not load saved finished books");
    }
    if (out->count > 1)
        qsort(out->items, out->count, sizeof(*out->items), finished_compare);

    if (with_covers) {
        cover_title_index title_idx;
        memset(&title_idx, 0, sizeof(title_idx));
        size_t i;
        for (i = 0; i < out->count; ++i)
            resolve_cover(db, context->stats, out->items[i].book_id,
                          out->items[i].title, &title_idx,
                          out->items[i].cover_path);
        cover_title_index_free(&title_idx);
    }
    if (db)
        sqlite3_close(db);
    return 0;
}

int bs_context_open(bs_context **out, const char *stats_path,
                    const char *explorer_path, bs_error *error)
{
    clear_error(error);
    if (!out || !stats_path || !explorer_path)
        return fail(error, 1, "Invalid statistics context");
    *out = calloc(1, sizeof(**out));
    if (!*out)
        return fail(error, 4, "Out of memory");
    snprintf((*out)->explorer_path, sizeof((*out)->explorer_path), "%s",
             explorer_path);
    tracker setup;
    if (tracker_open_readonly(&setup, stats_path, explorer_path) != 0
        && tracker_init(&setup, stats_path, explorer_path) != 0) {
        bs_context_close(*out);
        *out = NULL;
        return fail(error, 2, "Statistics database is unavailable");
    }
    (*out)->stats = setup.stats;
    invalidate_cbz_covers(*out);
    return 0;
}

void bs_context_close(bs_context *context)
{
    if (!context)
        return;
    if (context->stats) {
#ifdef BS_USE_WAL
        sqlite3_wal_checkpoint_v2(context->stats, NULL,
                                  SQLITE_CHECKPOINT_TRUNCATE, NULL, NULL);
#endif
        sqlite3_close(context->stats);
    }
    free(context);
}

int bs_load_overall(bs_context *context, bs_overall *out, bs_error *error)
{
    clear_error(error);
    if (!context || !out)
        return fail(error, 1, "Invalid overview request");
    memset(out, 0, sizeof(*out));
    overall_stats overall;
    stats_overall(context->stats, &overall);
    out->today_secs = overall.today_secs;
    out->avg_session_min = overall.avg_session_min;
    out->pages_per_min = overall.pages_per_min;
    out->total_hours = overall.total_hours;
    out->total_pages_turned = overall.total_pages_turned;
    out->streak_days = overall.streak_days;
    for (int i = 0; i < 4; ++i)
        out->rhythm_pct[i] = overall.rhythm_pct[i];
    out->has_rhythm = overall.has_rhythm;
    out->peak_hour_start = overall.peak_hour_start;

    finished_list finished;
    if (finished_books(context, 0, 0, &finished, error) != 0)
        return -1;
    out->books_finished = (int)finished.count;
    finished_free(&finished);

    sqlite3 *db = bs_open_explorer(context->explorer_path);
    if (!db)
        return fail(error, 3, "Firmware library database is unavailable");
    sqlite3_stmt *statement = NULL;
    const char *sql =
        "SELECT COUNT(DISTINCT lower(trim(IFNULL(b.title,'?'))))"
        " FROM books_impl b JOIN files f ON f.book_id=b.id";
    if (sqlite3_prepare_v2(db, sql, -1, &statement, NULL) == SQLITE_OK
        && sqlite3_step(statement) == SQLITE_ROW)
        out->books_total = sqlite3_column_int(statement, 0);
    else {
        sql_fail(error, db, "Unsupported firmware library schema");
        sqlite3_finalize(statement);
        sqlite3_close(db);
        return -1;
    }
    sqlite3_finalize(statement);
    sqlite3_close(db);
    if (out->books_total < out->books_finished)
        out->books_total = out->books_finished;
    out->finished_fraction = out->books_total
        ? (double)out->books_finished / out->books_total : 0.0;
    return 0;
}

static void enrich_book_activity(bs_current_book *out, sqlite3 *stats,
                                 int64_t bookid, const bs_date *completed_day)
{
    stats_book_activity(stats, bookid, &out->today_seconds,
                        &out->reading_days, &out->session_count,
                        &out->avg_session_min);
    if (out->avg_session_min < 0.0)
        out->avg_session_min = 0.0;

    out->days_spent = 0;
    char first_str[11];
    char last_str[11];
    if (stats_book_span_dates(stats, bookid, first_str, last_str) == 1) {
        bs_date first_day;
        bs_date end_day;
        if (parse_date(first_str, &first_day)) {
            if (!parse_date(last_str, &end_day))
                end_day = first_day;
            int64_t first_civil = days_from_civil(first_day);
            int64_t end_civil = days_from_civil(end_day);
            if (completed_day && completed_day->year > 0) {
                int64_t done_civil = days_from_civil(*completed_day);
                if (done_civil > end_civil)
                    end_civil = done_civil;
            }
            int64_t span = end_civil - first_civil + 1;
            if (span < 1)
                span = 1;
            if (span > INT_MAX)
                span = INT_MAX;
            out->days_spent = (int)span;
        }
    }
}

static int64_t safe_seconds_from_double(double seconds)
{
    if (!isfinite(seconds) || seconds <= 0.0)
        return 0;
    if (seconds >= (double)INT64_MAX)
        return INT64_MAX;
    return (int64_t)(seconds + 0.5);
}

/* Shared reading-time estimate used by both Completed and Streak. It returns
 * the estimated duration of pages read before tracking began. Callers keep the
 * measured book_seconds unchanged; Completed displays book_seconds +
 * prior_seconds, while Streak allocates prior_seconds proportionally below. */
static int64_t estimate_prior_seconds(int completed, int cpage, int npage,
                                      int tracked_pages,
                                      double pages_per_minute)
{
    if (!(pages_per_minute > 0.0) || !isfinite(pages_per_minute)
        || npage <= 0)
        return 0;
    int read_pages = completed ? npage : (cpage > 1 ? cpage - 1 : 0);
    if (read_pages <= 0)
        return 0;
    if (read_pages > npage)
        read_pages = npage;
    int untracked_pages = read_pages - tracked_pages;
    if (untracked_pages <= 0)
        return 0;
    /* Ignore tiny offsets (< 5 pages and < 5%) such as flipping past a
     * cover/TOC before the first tracker tick. */
    if (untracked_pages < 5 && untracked_pages * 20 < npage)
        return 0;
    return safe_seconds_from_double(untracked_pages / pages_per_minute * 60.0);
}

static void enrich_book(bs_current_book *out, sqlite3 *explorer, sqlite3 *stats,
                        int64_t bookid, const char *title, const char *author,
                        int cpage, int npage, int completed,
                        const bs_date *completed_day,
                        const char *cover_key, double fallback_pages_per_min,
                        cover_title_index *title_idx)
{
    out->book_id = bookid;
    out->ok = 1;
    snprintf(out->title, sizeof(out->title), "%s", title ? title : "");
    snprintf(out->author, sizeof(out->author), "%s", author ? author : "");
    double progress = completed ? 1.0
        : (npage > 0 ? (double)cpage / npage : 0.0);
    if (progress < 0.0)
        progress = 0.0;
    else if (progress > 1.0)
        progress = 1.0;
    out->percent = (int)(progress * 100.0 + 0.5);
    out->completed = completed != 0;
    if (explorer)
        resolve_cover(explorer, stats, bookid, title, title_idx, out->cover_path);
    if (!*out->cover_path && safe_cache_key(cover_key))
        (void)find_firmware_cover(cover_key, NULL, out->cover_path);
    double pages_per_minute = 0;
    int tracked_pages = 0;
    stats_book_progress(stats, bookid, &out->book_seconds, &pages_per_minute,
                        &tracked_pages);
    if (out->book_seconds < 0)
        out->book_seconds = 0;
    /* Displayed pages/hour must be strictly book-scoped. The all-books
     * fallback is only for estimating untracked prior time and remaining time
     * below. */
    out->pages_per_min = pages_per_minute > 0 ? pages_per_minute : 0.0;
    if (pages_per_minute <= 0)
        pages_per_minute = fallback_pages_per_min;
    enrich_book_activity(out, stats, bookid, completed_day);
    /* For any book (in-progress or completed) with fewer than 3 tracked pages,
     * a single slow opening/TOC page can skew the per-book pace wildly. Fall
     * back to the reader's all-books pace until >= 3 pages are tracked. */
    double estimate_ppm = pages_per_minute;
    if (tracked_pages < 3 && fallback_pages_per_min > 0.0)
        estimate_ppm = fallback_pages_per_min;
    out->prior_seconds = estimate_prior_seconds(completed, cpage, npage,
                                                tracked_pages,
                                                estimate_ppm);
    if (estimate_ppm > 0 && npage > cpage && !completed)
        out->left_seconds =
            safe_seconds_from_double((npage - cpage) / estimate_ppm * 60.0);
}

typedef struct {
    int64_t book_id;
    int64_t book_seconds;
    int tracked_pages;
    double paced_seconds;
    int today_seconds;
    int reading_days;
    char first_day[11];
    char last_day[11];
    int session_count;
    double avg_session_min;
} completed_book_agg;

static const completed_book_agg *find_completed_agg(const completed_book_agg *items,
                                                    size_t count, int64_t book_id)
{
    size_t lo = 0, hi = count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (items[mid].book_id < book_id)
            lo = mid + 1;
        else if (items[mid].book_id > book_id)
            hi = mid;
        else
            return &items[mid];
    }
    return NULL;
}

static int prefetch_completed_aggs(sqlite3 *stats, completed_book_agg **out_items,
                                   size_t *out_count)
{
    *out_items = NULL;
    *out_count = 0;
    if (!stats)
        return 0;
    const char *sql1 =
        "SELECT book_id,"
        " IFNULL(SUM(active_seconds),0),"
        " IFNULL(SUM(CASE WHEN pages_start IS NOT NULL AND pages_end > pages_start"
        "   AND active_seconds > 0 THEN pages_end - pages_start ELSE 0 END),0),"
        " IFNULL(SUM(CASE WHEN pages_start IS NOT NULL AND pages_end IS NOT NULL"
        "   AND active_seconds > 0 THEN active_seconds ELSE 0 END),0),"
        " CASE WHEN IFNULL(SUM(CASE WHEN active_seconds > 0"
        "   AND date(end_time,'unixepoch','localtime') = date('now','localtime')"
        "   THEN active_seconds ELSE 0 END),0) > 10"
        "  THEN IFNULL(SUM(CASE WHEN active_seconds > 0"
        "   AND date(end_time,'unixepoch','localtime') = date('now','localtime')"
        "   THEN active_seconds ELSE 0 END),0) ELSE 0 END,"
        " COUNT(DISTINCT CASE WHEN active_seconds > 0"
        "   THEN date(end_time,'unixepoch','localtime') END),"
        " MIN(CASE WHEN active_seconds > 0"
        "   THEN date(end_time,'unixepoch','localtime') END),"
        " MAX(CASE WHEN active_seconds > 0"
        "   THEN date(end_time,'unixepoch','localtime') END)"
        " FROM sessions"
        " WHERE recovered = 0"
        "   AND date(end_time,'unixepoch','localtime') <= date('now','localtime')"
        " GROUP BY book_id ORDER BY book_id ASC";
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(stats, sql1, -1, &st, NULL) != SQLITE_OK)
        return -1;
    completed_book_agg *items = NULL;
    size_t count = 0, cap = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (count == cap) {
            size_t next = cap ? cap * 2 : 32;
            completed_book_agg *grown = realloc(items, next * sizeof(*grown));
            if (!grown) {
                sqlite3_finalize(st);
                free(items);
                return -1;
            }
            items = grown;
            cap = next;
        }
        completed_book_agg *a = &items[count++];
        memset(a, 0, sizeof(*a));
        a->book_id = sqlite3_column_int64(st, 0);
        a->book_seconds = sqlite3_column_int64(st, 1);
        a->tracked_pages = sqlite3_column_int(st, 2);
        a->paced_seconds = sqlite3_column_double(st, 3);
        a->today_seconds = sqlite3_column_int(st, 4);
        a->reading_days = sqlite3_column_int(st, 5);
        const char *fday = (const char *)sqlite3_column_text(st, 6);
        const char *lday = (const char *)sqlite3_column_text(st, 7);
        if (fday)
            snprintf(a->first_day, sizeof(a->first_day), "%s", fday);
        if (lday)
            snprintf(a->last_day, sizeof(a->last_day), "%s", lday);
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) {
        free(items);
        return -1;
    }

    const char *sql2 =
        "WITH ordered AS ("
        "  SELECT book_id, start_time, end_time, active_seconds,"
        "    MAX(end_time) OVER ("
        "      PARTITION BY book_id ORDER BY start_time"
        "      ROWS BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING"
        "    ) AS prev_end"
        "  FROM sessions"
        "  WHERE recovered = 0 AND active_seconds > 0"
        "    AND date(end_time,'unixepoch','localtime') <= date('now','localtime')"
        "),"
        "flagged AS ("
        "  SELECT book_id, start_time, active_seconds,"
        "    CASE WHEN prev_end IS NOT NULL"
        "      AND start_time <= prev_end + ?2"
        "    THEN 0 ELSE 1 END AS is_new"
        "  FROM ordered"
        "),"
        "grouped AS ("
        "  SELECT book_id, active_seconds,"
        "    SUM(is_new) OVER ("
        "      PARTITION BY book_id ORDER BY start_time"
        "      ROWS UNBOUNDED PRECEDING"
        "    ) AS grp"
        "  FROM flagged"
        "),"
        "logical_sessions AS ("
        "  SELECT book_id, SUM(active_seconds) AS active_seconds"
        "  FROM grouped GROUP BY book_id, grp"
        ")"
        "SELECT book_id,"
        " IFNULL(SUM(CASE WHEN active_seconds >= ?1 THEN 1 ELSE 0 END),0),"
        " IFNULL(AVG(CASE WHEN active_seconds >= ?1 THEN active_seconds END)/60.0,0.0)"
        " FROM logical_sessions GROUP BY book_id ORDER BY book_id ASC";
    st = NULL;
    if (sqlite3_prepare_v2(stats, sql2, -1, &st, NULL) == SQLITE_OK) {
        sqlite3_bind_int(st, 1, MIN_SESSION_SECONDS);
        sqlite3_bind_int(st, 2, SESSION_MERGE_GAP_SECONDS);
        while (sqlite3_step(st) == SQLITE_ROW) {
            int64_t bid = sqlite3_column_int64(st, 0);
            completed_book_agg *a =
                (completed_book_agg *)find_completed_agg(items, count, bid);
            if (a) {
                a->session_count = sqlite3_column_int(st, 1);
                a->avg_session_min = sqlite3_column_double(st, 2);
                if (a->avg_session_min < 0.0)
                    a->avg_session_min = 0.0;
            }
        }
    }
    sqlite3_finalize(st);
    *out_items = items;
    *out_count = count;
    return 0;
}

/* Enrich a completed book using prefetched O(1) aggregates (zero per-book SQL). */
static void enrich_finished_book(bs_current_book *out,
                                 const finished_book *source,
                                 const overall_stats *overall,
                                 const completed_book_agg *agg)
{
    out->book_id = source->book_id;
    out->ok = 1;
    snprintf(out->title, sizeof(out->title), "%s", source->title);
    snprintf(out->author, sizeof(out->author), "%s", source->author);
    out->percent = 100;
    out->completed = 1;
    if (!*out->cover_path && safe_cache_key(source->cover_key))
        (void)find_firmware_cover(source->cover_key, NULL, out->cover_path);

    int tracked_pages = 0;
    double pages_per_minute = 0.0;
    if (agg) {
        out->book_seconds = agg->book_seconds > 0 ? agg->book_seconds : 0;
        tracked_pages = agg->tracked_pages;
        if (agg->paced_seconds > 0.0)
            pages_per_minute = (double)tracked_pages / (agg->paced_seconds / 60.0);
        out->today_seconds = agg->today_seconds > 0 ? agg->today_seconds : 0;
        out->reading_days = agg->reading_days > 0 ? agg->reading_days : 0;
        out->session_count = agg->session_count > 0 ? agg->session_count : 0;
        out->avg_session_min = agg->avg_session_min > 0.0 ? agg->avg_session_min : 0.0;
        bs_date first_day, end_day;
        if (agg->first_day[0] && parse_date(agg->first_day, &first_day)) {
            if (!agg->last_day[0] || !parse_date(agg->last_day, &end_day))
                end_day = first_day;
            int64_t first_civil = days_from_civil(first_day);
            int64_t end_civil = days_from_civil(end_day);
            if (source->day.year > 0) {
                int64_t done_civil = days_from_civil(source->day);
                if (done_civil > end_civil)
                    end_civil = done_civil;
            }
            int64_t span = end_civil - first_civil + 1;
            if (span < 1)
                span = 1;
            if (span > INT_MAX)
                span = INT_MAX;
            out->days_spent = (int)span;
        }
    }
    out->pages_per_min = pages_per_minute > 0.0 ? pages_per_minute : 0.0;
    double estimate_ppm = pages_per_minute > 0.0
        ? pages_per_minute : overall->pages_per_min;
    if (tracked_pages < 3 && overall->pages_per_min > 0.0)
        estimate_ppm = overall->pages_per_min;
    out->prior_seconds = estimate_prior_seconds(1, source->cpage, source->npage,
                                                tracked_pages, estimate_ppm);
}

int bs_load_reading_books(bs_context *context, bs_reading_list *out,
                          bs_error *error)
{
    clear_error(error);
    if (!context || !out)
        return fail(error, 1, "Invalid reading-books request");
    memset(out, 0, sizeof(*out));
    sqlite3 *explorer = bs_open_explorer(context->explorer_path);
    if (!explorer)
        return fail(error, 3, "Firmware library database is unavailable");
    const char *sql =
        "SELECT s.bookid, IFNULL(s.cpage,0), IFNULL(s.npage,0),"
        "  IFNULL(b.title,''), IFNULL(b.author,''),"
        "  IFNULL((SELECT f.storageid || lower(hex(f.fast_hash)) FROM files f"
        "          WHERE f.book_id = s.bookid ORDER BY f.storageid LIMIT 1), '')"
        " FROM ("
        "   SELECT bookid, cpage, npage, opentime, completed,"
        "     ROW_NUMBER() OVER ("
        "       PARTITION BY bookid ORDER BY profileid ASC, rowid ASC"
        "     ) AS rn"
        "   FROM books_settings"
        " ) s JOIN books_impl b ON b.id = s.bookid"
        " WHERE s.rn = 1 AND s.opentime > 0 AND s.completed = 0"
        "  AND EXISTS(SELECT 1 FROM files f WHERE f.book_id = s.bookid)"
        " ORDER BY s.opentime DESC";
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(explorer, sql, -1, &st, NULL) != SQLITE_OK) {
        sql_fail(error, explorer, "Could not load reading books");
        sqlite3_close(explorer);
        return -1;
    }
    overall_stats overall;
    stats_overall(context->stats, &overall);
    cover_title_index title_idx;
    memset(&title_idx, 0, sizeof(title_idx));
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        bs_current_book *grown = realloc(out->books,
            (out->count + 1) * sizeof(*grown));
        if (!grown) {
            cover_title_index_free(&title_idx);
            sqlite3_finalize(st);
            sqlite3_close(explorer);
            bs_reading_list_free(out);
            return fail(error, 4, "Out of memory");
        }
        out->books = grown;
        bs_current_book *book = &out->books[out->count];
        memset(book, 0, sizeof(*book));
        const char *title = (const char *)sqlite3_column_text(st, 3);
        const char *author = (const char *)sqlite3_column_text(st, 4);
        const char *cover = (const char *)sqlite3_column_text(st, 5);
        enrich_book(book, explorer, context->stats,
                    sqlite3_column_int64(st, 0),
                    title ? title : "",
                    author ? author : "",
                    sqlite3_column_int(st, 1),
                    sqlite3_column_int(st, 2),
                    0,
                    NULL,
                    cover ? cover : "",
                    overall.pages_per_min,
                    &title_idx);
        ++out->count;
    }
    cover_title_index_free(&title_idx);
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) {
        sql_fail(error, explorer, "Could not load reading books");
        sqlite3_close(explorer);
        bs_reading_list_free(out);
        return -1;
    }
    sqlite3_close(explorer);
    return 0;
}

int bs_load_top_reading_book(bs_context *context, bs_current_book *out,
                             int *found_out, bs_error *error)
{
    clear_error(error);
    if (found_out)
        *found_out = 0;
    if (!context || !out)
        return fail(error, 1, "Invalid reading-book request");
    memset(out, 0, sizeof(*out));
    sqlite3 *explorer = bs_open_explorer(context->explorer_path);
    if (!explorer)
        return fail(error, 3, "Firmware library database is unavailable");
    const char *sql =
        "SELECT s.bookid, IFNULL(s.cpage,0), IFNULL(s.npage,0),"
        "  IFNULL(b.title,''), IFNULL(b.author,''),"
        "  IFNULL((SELECT f.storageid || lower(hex(f.fast_hash)) FROM files f"
        "          WHERE f.book_id = s.bookid ORDER BY f.storageid LIMIT 1), '')"
        " FROM ("
        "   SELECT bookid, cpage, npage, opentime, completed,"
        "     ROW_NUMBER() OVER ("
        "       PARTITION BY bookid ORDER BY profileid ASC, rowid ASC"
        "     ) AS rn"
        "   FROM books_settings"
        " ) s JOIN books_impl b ON b.id = s.bookid"
        " WHERE s.rn = 1 AND s.opentime > 0 AND s.completed = 0"
        "  AND EXISTS(SELECT 1 FROM files f WHERE f.book_id = s.bookid)"
        " ORDER BY s.opentime DESC LIMIT 1";
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(explorer, sql, -1, &st, NULL) != SQLITE_OK) {
        sql_fail(error, explorer, "Could not load reading book");
        sqlite3_close(explorer);
        return -1;
    }
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW) {
        overall_stats overall;
        stats_overall(context->stats, &overall);
        const char *title = (const char *)sqlite3_column_text(st, 3);
        const char *author = (const char *)sqlite3_column_text(st, 4);
        const char *cover = (const char *)sqlite3_column_text(st, 5);
        enrich_book(out, explorer, context->stats,
                    sqlite3_column_int64(st, 0),
                    title ? title : "",
                    author ? author : "",
                    sqlite3_column_int(st, 1),
                    sqlite3_column_int(st, 2),
                    0,
                    NULL,
                    cover ? cover : "",
                    overall.pages_per_min,
                    NULL);
        if (found_out)
            *found_out = 1;
    } else if (rc != SQLITE_DONE) {
        sql_fail(error, explorer, "Could not load reading book");
        sqlite3_finalize(st);
        sqlite3_close(explorer);
        return -1;
    }
    sqlite3_finalize(st);
    sqlite3_close(explorer);
    return 0;
}

int bs_load_completed_books(bs_context *context, bs_reading_list *out,
                            bs_error *error)
{
    clear_error(error);
    if (!context || !out)
        return fail(error, 1, "Invalid completed-books request");
    memset(out, 0, sizeof(*out));
    finished_list finished;
    if (finished_books(context, 1, 0, &finished, error) != 0)
        return -1;
    overall_stats overall;
    stats_overall(context->stats, &overall);
    completed_book_agg *aggs = NULL;
    size_t agg_count = 0;
    if (prefetch_completed_aggs(context->stats, &aggs, &agg_count) != 0) {
        finished_free(&finished);
        return sql_fail(error, context->stats, "Could not aggregate completed books");
    }
    for (size_t i = finished.count; i > 0; --i) {
        finished_book *source = &finished.items[i - 1];
        bs_current_book *grown = realloc(out->books,
            (out->count + 1) * sizeof(*grown));
        if (!grown) {
            free(aggs);
            finished_free(&finished);
            bs_reading_list_free(out);
            return fail(error, 4, "Out of memory");
        }
        out->books = grown;
        bs_current_book *book = &out->books[out->count];
        memset(book, 0, sizeof(*book));
        const completed_book_agg *agg =
            find_completed_agg(aggs, agg_count, source->book_id);
        enrich_finished_book(book, source, &overall, agg);
        snprintf(book->cover_path, sizeof(book->cover_path), "%s",
                 source->cover_path);
        ++out->count;
    }
    free(aggs);
    finished_free(&finished);
    return 0;
}

void bs_reading_list_free(bs_reading_list *list)
{
    if (!list)
        return;
    free(list->books);
    memset(list, 0, sizeof(*list));
}

typedef struct {
    int64_t book_id;
    int64_t recorded;
    int tracked_pages;
    double paced_seconds;
    int64_t raw_year;
    int64_t raw_month;
    int stats_cpage;
    int stats_npage;
} book_period_agg;

static const book_period_agg *find_book_agg(const book_period_agg *items,
                                            size_t count, int64_t book_id)
{
    size_t lo = 0, hi = count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (items[mid].book_id < book_id)
            lo = mid + 1;
        else if (items[mid].book_id > book_id)
            hi = mid;
        else
            return &items[mid];
    }
    return NULL;
}

static int64_t add_seconds_clamped(int64_t current, int64_t extra)
{
    if (extra <= 0)
        return current;
    if (current > INT64_MAX - extra)
        return INT64_MAX;
    return current + extra;
}

/* Streak hours use the same finished-book estimates as Completed. Allocation
 * runs a single grouped SQLite query over sessions + books instead of N+1
 * per-book queries or explorer-3.db reopens, keeping the exact same
 * estimate_prior_seconds() math and proportional date allocation. */
static int add_finished_book_hour_allocation(bs_context *context,
                                             const finished_list *finished,
                                             const overall_stats *overall,
                                             int year, int now_year,
                                             int now_month,
                                             int64_t *year_seconds,
                                             int64_t *month_seconds,
                                             int64_t *lifetime_prior_seconds,
                                             bs_error *error)
{
    if (!finished || finished->count == 0)
        return 0;

    const char *sql =
        "SELECT s.book_id,"
        " IFNULL(SUM(s.active_seconds),0),"
        " IFNULL(SUM(CASE WHEN s.pages_start IS NOT NULL"
        "   AND s.pages_end > s.pages_start AND s.active_seconds > 0"
        "   AND s.recovered = 0 AND b.npage > 0"
        "   THEN s.pages_end - s.pages_start END),0),"
        " IFNULL(SUM(CASE WHEN s.pages_start IS NOT NULL"
        "   AND s.pages_end IS NOT NULL AND s.recovered = 0 AND b.npage > 0"
        "   THEN s.active_seconds END),0),"
        " IFNULL(SUM(CASE WHEN strftime('%Y',s.end_time,'unixepoch','localtime')"
        "   =printf('%04d',?1)"
        "   AND date(s.end_time,'unixepoch','localtime')<=date('now','localtime')"
        "   THEN s.active_seconds ELSE 0 END),0),"
        " IFNULL(SUM(CASE WHEN ?2 > 0"
        "   AND strftime('%Y-%m',s.end_time,'unixepoch','localtime')"
        "   =printf('%04d-%02d',?1,?2)"
        "   AND date(s.end_time,'unixepoch','localtime')<=date('now','localtime')"
        "   THEN s.active_seconds ELSE 0 END),0),"
        " IFNULL(b.cpage,0), IFNULL(b.npage,0)"
        " FROM sessions s LEFT JOIN books b ON b.book_id=s.book_id"
        " WHERE s.recovered = 0"
        "   AND date(s.end_time,'unixepoch','localtime') <= date('now','localtime')"
        " GROUP BY s.book_id ORDER BY s.book_id ASC";

    sqlite3_stmt *statement = NULL;
    if (sqlite3_prepare_v2(context->stats, sql, -1, &statement, NULL) != SQLITE_OK)
        return sql_fail(error, context->stats, "Could not aggregate book hours");

    sqlite3_bind_int(statement, 1, year);
    sqlite3_bind_int(statement, 2, (year == now_year && now_month > 0) ? now_month : 0);

    book_period_agg *aggs = NULL;
    size_t agg_count = 0, agg_cap = 0;
    int rc;
    while ((rc = sqlite3_step(statement)) == SQLITE_ROW) {
        if (agg_count == agg_cap) {
            size_t next = agg_cap ? agg_cap * 2 : 32;
            book_period_agg *grown = realloc(aggs, next * sizeof(*grown));
            if (!grown) {
                sqlite3_finalize(statement);
                free(aggs);
                return fail(error, 4, "Out of memory");
            }
            aggs = grown;
            agg_cap = next;
        }
        book_period_agg *row = &aggs[agg_count++];
        row->book_id = sqlite3_column_int64(statement, 0);
        row->recorded = sqlite3_column_int64(statement, 1);
        row->tracked_pages = sqlite3_column_int(statement, 2);
        row->paced_seconds = sqlite3_column_double(statement, 3);
        row->raw_year = sqlite3_column_int64(statement, 4);
        row->raw_month = sqlite3_column_int64(statement, 5);
        row->stats_cpage = sqlite3_column_int(statement, 6);
        row->stats_npage = sqlite3_column_int(statement, 7);
    }
    sqlite3_finalize(statement);
    if (rc != SQLITE_DONE) {
        free(aggs);
        return sql_fail(error, context->stats, "Could not aggregate book hours");
    }

    for (size_t i = 0; i < finished->count; ++i) {
        const finished_book *source = &finished->items[i];
        if (source->book_id <= 0)
            continue;
        const book_period_agg *agg = find_book_agg(aggs, agg_count, source->book_id);
        if (!agg || agg->recorded <= 0)
            continue;

        /* Prefer live explorer-3.db page counts (source->npage) just like
         * enrich_finished_book() on Completed, falling back to stats.db when
         * the book is no longer in explorer-3.db (e.g. returned loan). */
        int cpage = source->npage > 0 ? source->cpage : agg->stats_cpage;
        int npage = source->npage > 0 ? source->npage : agg->stats_npage;
        double ppm = (agg->paced_seconds > 0.0)
            ? (double)agg->tracked_pages / (agg->paced_seconds / 60.0) : 0.0;
        if ((ppm <= 0.0 || agg->tracked_pages < 3) && overall->pages_per_min > 0.0)
            ppm = overall->pages_per_min;
        int64_t prior = estimate_prior_seconds(1, cpage, npage,
                                               agg->tracked_pages, ppm);
        if (prior <= 0)
            continue;
        if (lifetime_prior_seconds)
            *lifetime_prior_seconds =
                add_seconds_clamped(*lifetime_prior_seconds, prior);

        int64_t recorded = agg->recorded;
        int64_t raw_year = agg->raw_year > 0 ? agg->raw_year : 0;
        if (raw_year > recorded)
            raw_year = recorded;
        if (raw_year > 0) {
            int64_t extra_year = raw_year == recorded
                ? prior
                : (int64_t)((double)prior * (double)raw_year
                            / (double)recorded + 0.5);
            if (extra_year > prior)
                extra_year = prior;
            *year_seconds = add_seconds_clamped(*year_seconds, extra_year);
        }

        if (month_seconds && year == now_year && now_month > 0) {
            int64_t raw_month = agg->raw_month > 0 ? agg->raw_month : 0;
            if (raw_month > recorded)
                raw_month = recorded;
            if (raw_month > 0) {
                int64_t extra_month = raw_month == recorded
                    ? prior
                    : (int64_t)((double)prior * (double)raw_month
                                / (double)recorded + 0.5);
                if (extra_month > prior)
                    extra_month = prior;
                *month_seconds = add_seconds_clamped(*month_seconds,
                                                      extra_month);
            }
        }
    }
    free(aggs);
    return 0;
}

static int push_day(int64_t **days, size_t *count, size_t *cap, int64_t day)
{
    if (*count == *cap) {
        size_t next = *cap ? *cap * 2 : 64;
        int64_t *grown = realloc(*days, next * sizeof(*grown));
        if (!grown)
            return -1;
        *days = grown;
        *cap = next;
    }
    (*days)[(*count)++] = day;
    return 0;
}

int bs_load_year(bs_context *context, int year, bs_year *out, bs_error *error)
{
    clear_error(error);
    if (!context || !out || year < 1970 || year > 9999)
        return fail(error, 1, "Invalid year request");
    memset(out, 0, sizeof(*out));
    out->days = bs_is_leap_year(year) ? 366 : 365;
    out->start_weekday = weekday((bs_date){year, 1, 1});

    int now_year = 0, now_month = 0;
    current_local_ym(&now_year, &now_month);
    time_t now_ts = time(NULL);
    struct tm now_tm;
    int64_t today_civil = INT64_MAX;
    if (localtime_r(&now_ts, &now_tm) != NULL) {
        bs_date today_date = {now_tm.tm_year + 1900, now_tm.tm_mon + 1,
                              now_tm.tm_mday};
        today_civil = days_from_civil(today_date);
    }
    unsigned char month_days[31];
    memset(month_days, 0, sizeof(month_days));

    int64_t *all_days = NULL;
    size_t all_count = 0, all_cap = 0;

    sqlite3_stmt *statement = NULL;
    const char *sql =
        "SELECT date(end_time,'unixepoch','localtime') FROM sessions"
        " WHERE recovered = 0"
        "   AND date(end_time,'unixepoch','localtime') <= date('now','localtime')"
        " GROUP BY 1 HAVING SUM(active_seconds)>=60";
    if (sqlite3_prepare_v2(context->stats, sql, -1, &statement, NULL) != SQLITE_OK)
        return sql_fail(error, context->stats, "Could not load reading year");
    int rc;
    while ((rc = sqlite3_step(statement)) == SQLITE_ROW) {
        bs_date date;
        if (!parse_date((const char *)sqlite3_column_text(statement, 0), &date))
            continue;
        if (date.year == year)
            out->heat[day_of_year(date) - 1] = 1;
        if (year == now_year && date.year == now_year && date.month == now_month
            && date.day >= 1 && date.day <= 31)
            month_days[date.day - 1] = 1;
        if (push_day(&all_days, &all_count, &all_cap,
                     days_from_civil(date)) != 0) {
            sqlite3_finalize(statement);
            free(all_days);
            return fail(error, 4, "Out of memory");
        }
    }
    sqlite3_finalize(statement);
    if (rc != SQLITE_DONE) {
        free(all_days);
        return sql_fail(error, context->stats, "Could not load reading year");
    }

    finished_list finished;
    if (finished_books(context, 0, 1, &finished, error) != 0) {
        free(all_days);
        return -1;
    }
    size_t i;
    for (i = 0; i < finished.count; ++i) {
        bs_date day = finished.items[i].day;
        int64_t civil = days_from_civil(day);
        if (civil > today_civil)
            continue;
        if (day.year == year) {
            out->heat[day_of_year(day) - 1] = 2;
            ++out->books_finished;
        }
        if (year == now_year && day.year == now_year && day.month == now_month
            && day.day >= 1 && day.day <= 31)
            month_days[day.day - 1] = 1;
        if (push_day(&all_days, &all_count, &all_cap, civil) != 0) {
            finished_free(&finished);
            free(all_days);
            return fail(error, 4, "Out of memory");
        }
    }
    if (year == now_year) {
        for (i = 0; i < 31; ++i)
            if (month_days[i])
                ++out->month_days_read;
    }

    /* All-time longest streak across full reading history (deduplicated). */
    if (all_count > 0) {
        qsort(all_days, all_count, sizeof(*all_days), compare_i64);
        int run_all = 1;
        int best_all = 1;
        int64_t best_all_start = all_days[0];
        int64_t run_start = all_days[0];
        int64_t prev = all_days[0];
        for (i = 1; i < all_count; ++i) {
            if (all_days[i] == prev)
                continue;
            if (all_days[i] == prev + 1) {
                ++run_all;
            } else {
                run_all = 1;
                run_start = all_days[i];
            }
            prev = all_days[i];
            if (run_all > best_all) {
                best_all = run_all;
                best_all_start = run_start;
            }
        }
        out->longest_streak = best_all;
        format_date(out->longest_streak_start, civil_from_days(best_all_start));
    }
    free(all_days);

    /* Total reading seconds for the requested calendar year & current month. */
    const char *year_secs_sql =
        "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
        " WHERE recovered = 0"
        "   AND strftime('%Y',end_time,'unixepoch','localtime')=printf('%04d',?1)"
        "   AND date(end_time,'unixepoch','localtime')<=date('now','localtime')";
    if (sqlite3_prepare_v2(context->stats, year_secs_sql, -1, &statement, NULL)
        == SQLITE_OK) {
        sqlite3_bind_int(statement, 1, year);
        if (sqlite3_step(statement) == SQLITE_ROW)
            out->year_seconds = sqlite3_column_int64(statement, 0);
    }
    sqlite3_finalize(statement);

    if (year == now_year) {
        const char *month_secs_sql =
            "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
            " WHERE recovered = 0"
            "   AND strftime('%Y-%m',end_time,'unixepoch','localtime')"
            " =printf('%04d-%02d',?1,?2)"
            "   AND date(end_time,'unixepoch','localtime')<=date('now','localtime')";
        if (sqlite3_prepare_v2(context->stats, month_secs_sql, -1, &statement, NULL)
            == SQLITE_OK) {
            sqlite3_bind_int(statement, 1, now_year);
            sqlite3_bind_int(statement, 2, now_month);
            if (sqlite3_step(statement) == SQLITE_ROW)
                out->month_seconds = sqlite3_column_int64(statement, 0);
        }
        sqlite3_finalize(statement);
    }
    if (out->year_seconds < 0)
        out->year_seconds = 0;
    if (out->month_seconds < 0)
        out->month_seconds = 0;
    overall_stats overall;
    stats_overall(context->stats, &overall);
    int64_t month_seconds =
        (year == now_year) ? out->month_seconds : 0;
    int64_t lifetime_prior_seconds = 0;
    int alloc_rc = add_finished_book_hour_allocation(
        context, &finished, &overall, year, now_year,
        (year == now_year) ? now_month : 0,
        &out->year_seconds, &month_seconds,
        &lifetime_prior_seconds, error);
    finished_free(&finished);
    if (alloc_rc != 0)
        return -1;
    out->lifetime_hours =
        overall.total_hours + (double)lifetime_prior_seconds / 3600.0;
    if (year == now_year)
        out->month_seconds = month_seconds;

    int run = 0;
    int best_start_day = 0;
    for (i = 0; i < (size_t)out->days; ++i) {
        if (out->heat[i]) {
            ++out->days_read;
            ++run;
            if (run > out->best_streak) {
                out->best_streak = run;
                best_start_day = (int)i - run + 2;
            }
        } else {
            run = 0;
        }
    }
    if (best_start_day)
        format_date(out->best_streak_start, date_from_day(year, best_start_day));
    if (now_year == year)
        out->current_streak = overall.streak_days;
    return 0;
}

void bs_month_free(bs_month *month)
{
    if (!month)
        return;
    int i;
    for (i = 0; i < 31; ++i)
        free(month->day[i].books);
    memset(month, 0, sizeof(*month));
}

int bs_load_month(bs_context *context, int year, int month, bs_month *out,
                  bs_error *error)
{
    clear_error(error);
    if (!context || !out || year < 1970 || year > 9999
        || month < 1 || month > 12)
        return fail(error, 1, "Invalid month request");
    memset(out, 0, sizeof(*out));
    out->days = bs_days_in_month(year, month);
    out->first_weekday = weekday((bs_date){year, month, 1});
    const char *sql =
        "WITH month_sessions AS ("
        "  SELECT CAST(strftime('%d',s.end_time,'unixepoch','localtime') AS INTEGER) AS day_num,"
        "         s.book_id,"
        "         IFNULL(b.title,'?') AS title,"
        "         IFNULL(b.cover,'') AS cover,"
        "         s.active_seconds"
        "  FROM sessions s LEFT JOIN books b ON b.book_id=s.book_id"
        "  WHERE s.recovered = 0"
        "    AND strftime('%Y-%m',s.end_time,'unixepoch','localtime')"
        "        =printf('%04d-%02d',?1,?2)"
        "    AND date(s.end_time,'unixepoch','localtime')<=date('now','localtime')"
        "),"
        "qualifying_days AS ("
        "  SELECT day_num FROM month_sessions"
        "  GROUP BY day_num"
        "  HAVING SUM(active_seconds)>=60"
        ")"
        "SELECT m.day_num, MIN(m.title), MAX(m.cover), SUM(m.active_seconds),"
        "       MIN(m.book_id)"
        " FROM month_sessions m"
        " JOIN qualifying_days q ON q.day_num = m.day_num"
        " GROUP BY m.day_num, lower(trim(m.title))"
        " HAVING SUM(m.active_seconds)>0"
        " ORDER BY m.day_num, 4 DESC";
    sqlite3_stmt *statement = NULL;
    if (sqlite3_prepare_v2(context->stats, sql, -1, &statement, NULL) != SQLITE_OK)
        return sql_fail(error, context->stats, "Could not load reading month");
    sqlite3_bind_int(statement, 1, year);
    sqlite3_bind_int(statement, 2, month);
    sqlite3 *explorer = bs_open_explorer(context->explorer_path);
    cover_title_index title_idx;
    memset(&title_idx, 0, sizeof(title_idx));
    int rc;
    while ((rc = sqlite3_step(statement)) == SQLITE_ROW) {
        int day = sqlite3_column_int(statement, 0);
        if (day < 1 || day > out->days)
            continue;
        bs_month_day *target = &out->day[day - 1];
        bs_book *grown = realloc(target->books,
                                 (target->book_count + 1) * sizeof(*grown));
        if (!grown) {
            cover_title_index_free(&title_idx);
            sqlite3_finalize(statement);
            if (explorer)
                sqlite3_close(explorer);
            bs_month_free(out);
            return fail(error, 4, "Out of memory");
        }
        target->books = grown;
        bs_book *book = &target->books[target->book_count++];
        memset(book, 0, sizeof(*book));
        const char *title = (const char *)sqlite3_column_text(statement, 1);
        snprintf(book->title, sizeof(book->title), "%s", title ? title : "?");
        book->seconds = sqlite3_column_int64(statement, 3);
        int64_t book_id = sqlite3_column_int64(statement, 4);
        resolve_cover(explorer, context->stats, book_id, book->title,
                      &title_idx, book->cover_path);
        if (!*book->cover_path) {
            const char *key = (const char *)sqlite3_column_text(statement, 2);
            if (safe_cache_key(key))
                (void)find_firmware_cover(key, NULL, book->cover_path);
        }
        target->seconds += book->seconds;
    }
    cover_title_index_free(&title_idx);
    sqlite3_finalize(statement);
    if (explorer)
        sqlite3_close(explorer);
    if (rc != SQLITE_DONE) {
        bs_month_free(out);
        return sql_fail(error, context->stats, "Could not load reading month");
    }
    return 0;
}

int bs_load_daily_series(bs_context *context, const char *end_date,
                         int num_days, bs_daily_series *out, bs_error *error)
{
    clear_error(error);
    if (!context || !out || num_days < 1 || num_days > BS_DAILY_SERIES_MAX)
        return fail(error, 1, "Invalid daily series request");
    memset(out, 0, sizeof(*out));

    time_t now = time(NULL);
    struct tm local;
    localtime_r(&now, &local);
    bs_date today = {
        local.tm_year + 1900,
        local.tm_mon + 1,
        local.tm_mday
    };
    int64_t today_civil = days_from_civil(today);
    int64_t end_civil = today_civil;

    if (end_date && *end_date) {
        bs_date parsed;
        if (!parse_date(end_date, &parsed)
            || parsed.year < 1970 || parsed.year > 9999)
            return fail(error, 1, "Invalid daily series request");
        end_civil = days_from_civil(parsed);
        if (end_civil > today_civil)
            end_civil = today_civil;
    }

    int64_t start_civil = end_civil - (int64_t)(num_days - 1);
    if (start_civil < 0)
        start_civil = 0;
    int actual_days = (int)(end_civil - start_civil + 1);
    if (actual_days < 1)
        actual_days = 1;
    if (actual_days > BS_DAILY_SERIES_MAX)
        actual_days = BS_DAILY_SERIES_MAX;

    out->count = actual_days;
    for (int i = 0; i < actual_days; ++i) {
        bs_date d = civil_from_days(start_civil + (int64_t)i);
        bs_daily_point *pt = &out->days[i];
        pt->year = d.year;
        pt->month = d.month;
        pt->day = d.day;
        pt->weekday = weekday(d);
        pt->seconds = 0;
        format_date(pt->date, d);
    }

    format_date(out->start_date, civil_from_days(start_civil));
    format_date(out->end_date, civil_from_days(end_civil));
    out->can_retreat = start_civil > 0 ? 1 : 0;
    if (out->can_retreat)
        format_date(out->prev_end_date, civil_from_days(start_civil - 1));
    out->can_advance = end_civil < today_civil ? 1 : 0;
    if (out->can_advance) {
        int64_t next_end = end_civil + (int64_t)num_days;
        if (next_end < today_civil)
            format_date(out->next_end_date, civil_from_days(next_end));
        /* Leaving next_end_date empty when advancing reaches today keeps the UI
         * anchored to live "today" across midnight rollovers. */
    }

    int64_t min_ts = start_civil > 1 ? (start_civil - 1) * 86400LL - 7200LL : 0;
    int64_t max_ts = (end_civil + 2) * 86400LL + 7200LL;

    const char *sql =
        "SELECT date(end_time,'unixepoch','localtime') AS d,"
        "       SUM(active_seconds)"
        " FROM sessions"
        " WHERE recovered = 0 AND active_seconds > 0"
        "   AND end_time >= ?1 AND end_time <= ?2"
        "   AND date(end_time,'unixepoch','localtime') >= ?3"
        "   AND date(end_time,'unixepoch','localtime') <= ?4"
        "   AND date(end_time,'unixepoch','localtime') <= date('now','localtime')"
        " GROUP BY d"
        " HAVING SUM(active_seconds) >= ?5"
        " ORDER BY d ASC";
    sqlite3_stmt *statement = NULL;
    if (sqlite3_prepare_v2(context->stats, sql, -1, &statement, NULL) != SQLITE_OK)
        return sql_fail(error, context->stats, "Could not load daily reading series");
    sqlite3_bind_int64(statement, 1, min_ts);
    sqlite3_bind_int64(statement, 2, max_ts);
    sqlite3_bind_text(statement, 3, out->start_date, -1, SQLITE_STATIC);
    sqlite3_bind_text(statement, 4, out->end_date, -1, SQLITE_STATIC);
    sqlite3_bind_int(statement, 5, MIN_SESSION_SECONDS);

    int rc;
    while ((rc = sqlite3_step(statement)) == SQLITE_ROW) {
        const char *day_str = (const char *)sqlite3_column_text(statement, 0);
        if (!day_str)
            continue;
        bs_date row_date;
        if (!parse_date(day_str, &row_date))
            continue;
        int64_t idx = days_from_civil(row_date) - start_civil;
        if (idx < 0 || idx >= (int64_t)actual_days)
            continue;
        int64_t secs = sqlite3_column_int64(statement, 1);
        if (secs <= 0)
            continue;
        out->days[idx].seconds = secs;
        out->active_days++;
        out->total_seconds += secs;
        if (secs > out->max_seconds)
            out->max_seconds = secs;
    }
    sqlite3_finalize(statement);
    if (rc != SQLITE_DONE)
        return sql_fail(error, context->stats, "Could not load daily reading series");
    return 0;
}

#ifdef BEYONDSTATS_FUZZ_HOOKS
void bs_fuzz_cover_parsers(const unsigned char *data, size_t length)
{
    if (!data)
        return;

    char href[BS_PATH_MAX];
    char doc_href[BS_PATH_MAX];
    href[0] = '\0';
    doc_href[0] = '\0';
    (void)opf_cover_href_ex((const char *)data, length, href, sizeof(href),
                            doc_href, sizeof(doc_href));
    if (*href)
        (void)cover_extension(href);
    (void)xhtml_first_image_href((const char *)data, length, href, sizeof(href));
    (void)detect_image_ext(data, length);

    unsigned char *img = NULL;
    size_t img_size = 0;
    char ext[16];
    if (fb2_find_cover_in_xml((const char *)data, length, &img, &img_size, ext))
        free(img);

    char *gz = NULL;
    size_t gz_size = 0;
    if (gunzip_buffer(data, length, &gz, &gz_size)) {
        if (fb2_find_cover_in_xml(gz, gz_size, &img, &img_size, ext))
            free(img);
        free(gz);
    }

    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    if (mz_zip_reader_init_mem(&zip, data, length, 0)) {
        mz_uint count = mz_zip_reader_get_num_files(&zip);
        if (count > 16)
            count = 16;
        for (mz_uint i = 0; i < count; ++i) {
            mz_zip_archive_file_stat st;
            if (!mz_zip_reader_file_stat(&zip, i, &st))
                continue;
            (void)is_cbz_junk_entry(st.m_filename);
            (void)cbz_safe_entry_name(st.m_filename);
            (void)bs_valid_zip_entry_name(st.m_filename, strlen(st.m_filename));
            size_t entry_size = 0;
            void *entry = zip_entry(&zip, st.m_filename, &entry_size);
            if (entry)
                mz_free(entry);
        }
        mz_zip_reader_end(&zip);
    }
}
#endif
