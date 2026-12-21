#ifndef SHA256_H
#define SHA256_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t state[8];
    uint64_t count;
    uint8_t buf[64];
} bs_sha256;

typedef struct {
    const char *name;
    const char *path;
} bs_sha256_target;

void bs_sha256_init(bs_sha256 *ctx);
void bs_sha256_update(bs_sha256 *ctx, const void *data, size_t len);
void bs_sha256_final(bs_sha256 *ctx, uint8_t out[32]);

/* Hash a regular file and write the 64-char lowercase hex digest to out[65]. */
int bs_sha256_file(const char *path, char out[65]);

/* Verify SHA256SUMS in `directory`: returns 1 on success, 0 on failure. */
int bs_sha256_check(const char *directory);

/* Verify SHA256SUMS in `directory` and ensure every filename in `required`
 * was verified. Returns 1 on success, 0 on failure. */
int bs_sha256_check_files(const char *directory,
                          const char *const *required,
                          size_t required_count);

/* Verify a checksum manifest at `sums_path` against explicit (name, path)
 * targets. Every target must match and unknown entries are rejected. */
int bs_sha256_check_targets(const char *sums_path,
                            const bs_sha256_target *targets,
                            size_t target_count);

#ifdef __cplusplus
}
#endif

#endif
