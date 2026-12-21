#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "sha256.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
    0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
    0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
    0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
    0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

#define RR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
#define CH(x, y, z) (((x) & (y)) ^ (~(x) & (z)))
#define MAJ(x, y, z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define EP0(x) (RR(x, 2) ^ RR(x, 13) ^ RR(x, 22))
#define EP1(x) (RR(x, 6) ^ RR(x, 11) ^ RR(x, 25))
#define SIG0(x) (RR(x, 7) ^ RR(x, 18) ^ ((x) >> 3))
#define SIG1(x) (RR(x, 17) ^ RR(x, 19) ^ ((x) >> 10))

static void transform(uint32_t state[8], const uint8_t block[64])
{
    uint32_t w[64];
    for (int i = 0; i < 16; ++i)
        w[i] = (uint32_t)block[i * 4] << 24
             | (uint32_t)block[i * 4 + 1] << 16
             | (uint32_t)block[i * 4 + 2] << 8
             | (uint32_t)block[i * 4 + 3];
    for (int i = 16; i < 64; ++i)
        w[i] = SIG1(w[i - 2]) + w[i - 7] + SIG0(w[i - 15]) + w[i - 16];

    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    uint32_t e = state[4], f = state[5], g = state[6], h = state[7];
    for (int i = 0; i < 64; ++i) {
        uint32_t t1 = h + EP1(e) + CH(e, f, g) + K[i] + w[i];
        uint32_t t2 = EP0(a) + MAJ(a, b, c);
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }
    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
    state[4] += e; state[5] += f; state[6] += g; state[7] += h;
}

void bs_sha256_init(bs_sha256 *ctx)
{
    ctx->state[0] = 0x6a09e667; ctx->state[1] = 0xbb67ae85;
    ctx->state[2] = 0x3c6ef372; ctx->state[3] = 0xa54ff53a;
    ctx->state[4] = 0x510e527f; ctx->state[5] = 0x9b05688c;
    ctx->state[6] = 0x1f83d9ab; ctx->state[7] = 0x5be0cd19;
    ctx->count = 0;
}

void bs_sha256_update(bs_sha256 *ctx, const void *data, size_t len)
{
    const uint8_t *p = (const uint8_t *)data;
    size_t buffered = (size_t)(ctx->count & 63);
    ctx->count += len;
    if (buffered && buffered + len >= 64) {
        size_t fill = 64 - buffered;
        memcpy(ctx->buf + buffered, p, fill);
        transform(ctx->state, ctx->buf);
        p += fill;
        len -= fill;
        buffered = 0;
    }
    while (len >= 64) {
        transform(ctx->state, p);
        p += 64;
        len -= 64;
    }
    if (len)
        memcpy(ctx->buf + buffered, p, len);
}

void bs_sha256_final(bs_sha256 *ctx, uint8_t out[32])
{
    uint64_t bits = ctx->count * 8;
    uint8_t pad = 0x80;
    bs_sha256_update(ctx, &pad, 1);
    pad = 0;
    while ((ctx->count & 63) != 56)
        bs_sha256_update(ctx, &pad, 1);
    uint8_t len_be[8];
    for (int i = 7; i >= 0; --i) {
        len_be[i] = (uint8_t)bits;
        bits >>= 8;
    }
    bs_sha256_update(ctx, len_be, 8);
    for (int i = 0; i < 8; ++i) {
        out[i * 4]     = (uint8_t)(ctx->state[i] >> 24);
        out[i * 4 + 1] = (uint8_t)(ctx->state[i] >> 16);
        out[i * 4 + 2] = (uint8_t)(ctx->state[i] >> 8);
        out[i * 4 + 3] = (uint8_t)(ctx->state[i]);
    }
}

static int open_regular_readonly(const char *path)
{
    if (!path || !*path)
        return -1;
    int flags = O_RDONLY | O_NONBLOCK;
#ifdef O_NOFOLLOW
    flags |= O_NOFOLLOW;
#endif
    int fd;
    do {
        fd = open(path, flags);
    } while (fd < 0 && errno == EINTR);
    if (fd < 0)
        return -1;
    struct stat st;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
        close(fd);
        return -1;
    }
    return fd;
}

int bs_sha256_file(const char *path, char out[65])
{
    if (!path || !out)
        return 0;
    int fd = open_regular_readonly(path);
    if (fd < 0)
        return 0;
    bs_sha256 ctx;
    bs_sha256_init(&ctx);
    uint8_t buf[4096];
    for (;;) {
        ssize_t n = read(fd, buf, sizeof(buf));
        if (n > 0) {
            bs_sha256_update(&ctx, buf, (size_t)n);
        } else if (n == 0) {
            break;
        } else if (errno == EINTR) {
            continue;
        } else {
            close(fd);
            return 0;
        }
    }
    if (close(fd) != 0)
        return 0;
    uint8_t hash[32];
    bs_sha256_final(&ctx, hash);
    for (int i = 0; i < 32; ++i)
        snprintf(out + i * 2, 3, "%02x", hash[i]);
    out[64] = '\0';
    return 1;
}

static int is_safe_checksum_name(const char *name)
{
    if (!name || !*name || name[0] == '.')
        return 0;
    for (const unsigned char *p = (const unsigned char *)name; *p; ++p) {
        if (*p == '/' || *p == '\\' || *p < 0x20 || *p == 0x7f)
            return 0;
        if (*p == '.' && p[1] == '.')
            return 0;
    }
    return 1;
}

static int parse_checksum_line(char *line, char expected[65],
                               const char **filename_out)
{
    size_t len = strlen(line);
    if (len < 66 || line[64] != ' ')
        return 0;
    for (int i = 0; i < 64; ++i) {
        unsigned char c = (unsigned char)line[i];
        if (!isxdigit(c))
            return 0;
        expected[i] = (char)tolower(c);
    }
    expected[64] = '\0';
    const char *filename = line + 65;
    if (*filename == ' ' || *filename == '*')
        ++filename;
    if (!is_safe_checksum_name(filename))
        return 0;
    *filename_out = filename;
    return 1;
}

static FILE *open_sums_stream(const char *path)
{
    int fd = open_regular_readonly(path);
    if (fd < 0)
        return NULL;
    FILE *stream = fdopen(fd, "r");
    if (!stream)
        close(fd);
    return stream;
}

int bs_sha256_check_files(const char *directory,
                          const char *const *required,
                          size_t required_count)
{
    if (!directory || !*directory || (required_count > 0 && !required))
        return 0;
    char sums_path[1024];
    int n = snprintf(sums_path, sizeof(sums_path), "%s/SHA256SUMS", directory);
    if (n < 0 || (size_t)n >= sizeof(sums_path))
        return 0;
    FILE *sums = open_sums_stream(sums_path);
    if (!sums)
        return 0;

    unsigned char *seen = NULL;
    if (required_count > 0) {
        seen = calloc(required_count, 1);
        if (!seen) {
            fclose(sums);
            return 0;
        }
    }

    char line[512];
    int checked = 0;
    int ok = 1;
    while (fgets(line, (int)sizeof(line), sums)) {
        size_t raw_len = strlen(line);
        if (raw_len == sizeof(line) - 1 && line[raw_len - 1] != '\n') {
            if (fgetc(sums) != EOF) {
                ok = 0;
                break;
            }
        }
        line[strcspn(line, "\r\n")] = '\0';
        if (!*line)
            continue;
        char expected[65];
        const char *filename = NULL;
        if (!parse_checksum_line(line, expected, &filename)) {
            ok = 0;
            break;
        }
        char file_path[1024];
        n = snprintf(file_path, sizeof(file_path), "%s/%s", directory, filename);
        if (n < 0 || (size_t)n >= sizeof(file_path)) {
            ok = 0;
            break;
        }
        char actual[65];
        if (!bs_sha256_file(file_path, actual) || strcmp(expected, actual) != 0) {
            ok = 0;
            break;
        }
        for (size_t i = 0; i < required_count; ++i) {
            if (required[i] && strcmp(filename, required[i]) == 0)
                seen[i] = 1;
        }
        ++checked;
    }
    if (ferror(sums) || checked <= 0)
        ok = 0;
    for (size_t i = 0; ok && i < required_count; ++i) {
        if (!seen[i])
            ok = 0;
    }
    free(seen);
    fclose(sums);
    return ok;
}

int bs_sha256_check(const char *directory)
{
    return bs_sha256_check_files(directory, NULL, 0);
}

int bs_sha256_check_targets(const char *sums_path,
                            const bs_sha256_target *targets,
                            size_t target_count)
{
    if (!sums_path || !*sums_path || !targets || target_count == 0)
        return 0;
    FILE *sums = open_sums_stream(sums_path);
    if (!sums)
        return 0;
    unsigned char *seen = calloc(target_count, 1);
    if (!seen) {
        fclose(sums);
        return 0;
    }

    char line[512];
    int ok = 1;
    while (fgets(line, (int)sizeof(line), sums)) {
        size_t raw_len = strlen(line);
        if (raw_len == sizeof(line) - 1 && line[raw_len - 1] != '\n') {
            if (fgetc(sums) != EOF) {
                ok = 0;
                break;
            }
        }
        line[strcspn(line, "\r\n")] = '\0';
        if (!*line)
            continue;
        char expected[65];
        const char *filename = NULL;
        if (!parse_checksum_line(line, expected, &filename)) {
            ok = 0;
            break;
        }
        size_t idx = target_count;
        for (size_t i = 0; i < target_count; ++i) {
            if (targets[i].name && strcmp(targets[i].name, filename) == 0) {
                idx = i;
                break;
            }
        }
        if (idx == target_count || !targets[idx].path) {
            ok = 0;
            break;
        }
        char actual[65];
        if (!bs_sha256_file(targets[idx].path, actual)
            || strcmp(expected, actual) != 0) {
            ok = 0;
            break;
        }
        seen[idx] = 1;
    }
    if (ferror(sums))
        ok = 0;
    for (size_t i = 0; ok && i < target_count; ++i) {
        if (!seen[i])
            ok = 0;
    }
    free(seen);
    fclose(sums);
    return ok;
}
