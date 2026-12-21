#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "sha256.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char ABC_HASH[] =
    "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
static const char ABC_HASH_UPPER[] =
    "BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD";

static void write_text(const char *path, const char *content)
{
    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    assert(fwrite(content, 1, strlen(content), f) == strlen(content));
    assert(fclose(f) == 0);
}

int main(void)
{
    /* NIST test vector: SHA-256("abc") */
    bs_sha256 ctx;
    bs_sha256_init(&ctx);
    bs_sha256_update(&ctx, "abc", 3);
    uint8_t hash[32];
    bs_sha256_final(&ctx, hash);
    char hex[65];
    for (int i = 0; i < 32; ++i)
        snprintf(hex + i * 2, 3, "%02x", hash[i]);
    assert(strcmp(hex, ABC_HASH) == 0);

    /* NIST test vector: SHA-256("") */
    bs_sha256_init(&ctx);
    bs_sha256_update(&ctx, "", 0);
    bs_sha256_final(&ctx, hash);
    for (int i = 0; i < 32; ++i)
        snprintf(hex + i * 2, 3, "%02x", hash[i]);
    assert(strcmp(hex,
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") == 0);

    /* NIST test vector: SHA-256("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") */
    bs_sha256_init(&ctx);
    bs_sha256_update(&ctx,
        "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56);
    bs_sha256_final(&ctx, hash);
    for (int i = 0; i < 32; ++i)
        snprintf(hex + i * 2, 3, "%02x", hash[i]);
    assert(strcmp(hex,
        "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1") == 0);

    /* Test bs_sha256_file on regular file, directory, and symlink */
    char tmp[] = "/tmp/bs_sha256_test_XXXXXX";
    int fd = mkstemp(tmp);
    assert(fd >= 0);
    assert(write(fd, "abc", 3) == 3);
    close(fd);
    char file_hex[65];
    assert(bs_sha256_file(tmp, file_hex) == 1);
    assert(strcmp(file_hex, ABC_HASH) == 0);

    char dir[] = "/tmp/bs_sha256_check_XXXXXX";
    assert(mkdtemp(dir) != NULL);
    assert(bs_sha256_file(dir, file_hex) == 0);

    char link_path[256];
    snprintf(link_path, sizeof(link_path), "%s/linkfile", dir);
    assert(symlink(tmp, link_path) == 0);
    assert(bs_sha256_file(link_path, file_hex) == 0);
    unlink(link_path);

    /* Test bs_sha256_check: standard, uppercase hex, binary-mode '*' */
    char file1[256], file2[256], sums[256], line[512];
    snprintf(file1, sizeof(file1), "%s/testfile", dir);
    snprintf(file2, sizeof(file2), "%s/second", dir);
    snprintf(sums, sizeof(sums), "%s/SHA256SUMS", dir);
    write_text(file1, "abc");
    write_text(file2, "abc");

    snprintf(line, sizeof(line), "%s  testfile\n", ABC_HASH);
    write_text(sums, line);
    assert(bs_sha256_check(dir) == 1);

    snprintf(line, sizeof(line), "%s *testfile\n", ABC_HASH_UPPER);
    write_text(sums, line);
    assert(bs_sha256_check(dir) == 1);

    /* Completeness check: required files must all be present */
    const char *required[] = {"testfile", "second"};
    assert(bs_sha256_check_files(dir, required, 2) == 0);

    snprintf(line, sizeof(line), "%s  testfile\n%s  second\n",
             ABC_HASH, ABC_HASH);
    write_text(sums, line);
    assert(bs_sha256_check_files(dir, required, 2) == 1);

    /* Reject path traversal, absolute paths, leading dot, slash, backslash, '..' */
    char outside[256];
    snprintf(outside, sizeof(outside), "%s_outside", dir);
    write_text(outside, "abc");
    const char *outside_base = strrchr(outside, '/') + 1;

    snprintf(line, sizeof(line), "%s  ../%s\n", ABC_HASH, outside_base);
    write_text(sums, line);
    assert(bs_sha256_check(dir) == 0);

    snprintf(line, sizeof(line), "%s  %s\n", ABC_HASH, tmp);
    write_text(sums, line);
    assert(bs_sha256_check(dir) == 0);

    snprintf(line, sizeof(line), "%s  /etc/passwd\n", ABC_HASH);
    write_text(sums, line);
    assert(bs_sha256_check(dir) == 0);

    char hidden[256];
    snprintf(hidden, sizeof(hidden), "%s/.hidden", dir);
    write_text(hidden, "abc");
    snprintf(line, sizeof(line), "%s  .hidden\n", ABC_HASH);
    write_text(sums, line);
    assert(bs_sha256_check(dir) == 0);
    unlink(hidden);

    snprintf(line, sizeof(line), "%s  sub/testfile\n", ABC_HASH);
    write_text(sums, line);
    assert(bs_sha256_check(dir) == 0);

    snprintf(line, sizeof(line), "%s  a\\b\n", ABC_HASH);
    write_text(sums, line);
    assert(bs_sha256_check(dir) == 0);

    snprintf(line, sizeof(line), "%s  a..b\n", ABC_HASH);
    write_text(sums, line);
    assert(bs_sha256_check(dir) == 0);

    /* Tamper with the file and verify check fails */
    snprintf(line, sizeof(line), "%s  testfile\n", ABC_HASH);
    write_text(sums, line);
    write_text(file1, "xyz");
    assert(bs_sha256_check(dir) == 0);

    /* Test bs_sha256_check_targets */
    write_text(file1, "abc");
    char scripts_sums[256];
    snprintf(scripts_sums, sizeof(scripts_sums), "%s/SCRIPTS.SHA256", dir);
    snprintf(line, sizeof(line), "%s  BeyondStats.app\n%s  activate-release\n",
             ABC_HASH, ABC_HASH_UPPER);
    write_text(scripts_sums, line);
    const bs_sha256_target targets[] = {
        {"BeyondStats.app", file1},
        {"activate-release", file2}
    };
    assert(bs_sha256_check_targets(scripts_sums, targets, 2) == 1);

    /* Missing target fails */
    snprintf(line, sizeof(line), "%s  BeyondStats.app\n", ABC_HASH);
    write_text(scripts_sums, line);
    assert(bs_sha256_check_targets(scripts_sums, targets, 2) == 0);

    /* Unknown target fails */
    snprintf(line, sizeof(line),
             "%s  BeyondStats.app\n%s  activate-release\n%s  extra\n",
             ABC_HASH, ABC_HASH, ABC_HASH);
    write_text(scripts_sums, line);
    assert(bs_sha256_check_targets(scripts_sums, targets, 2) == 0);

    /* Tampered target fails */
    snprintf(line, sizeof(line), "%s  BeyondStats.app\n%s  activate-release\n",
             ABC_HASH, ABC_HASH);
    write_text(scripts_sums, line);
    write_text(file2, "tampered");
    assert(bs_sha256_check_targets(scripts_sums, targets, 2) == 0);

    unlink(tmp);
    unlink(outside);
    unlink(file1);
    unlink(file2);
    unlink(sums);
    unlink(scripts_sums);
    rmdir(dir);

    puts("all sha256 tests ok");
    return 0;
}
