#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "updater.h"

#include "miniz.h"
#include "sha256.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define TEST_REPO "Lithexf/ereader--better-2-stats"
#define TEST_DL_BASE "https://github.com/" TEST_REPO "/releases/download/"

static int stop_result;

int stop_daemon(void)
{
    return stop_result;
}

static int network_state = 2;
static int failures_remaining;
static int download_count;
static int disconnect_count;
static int silent_connect_count;
static int prompt_connect_count;
static int silent_result;
static unsigned char *mock_zip_data;
static size_t mock_zip_size;

int GetNetState(void)
{
    return network_state;
}

int NetDisconnect(void)
{
    ++disconnect_count;
    network_state = 0;
    return 0;
}

int NetConnectSilent(const char *name)
{
    assert(name == NULL);
    ++silent_connect_count;
    if (silent_result == 0)
        network_state = 2;
    return silent_result;
}

int NetConnect2(const char *name, int flags)
{
    assert(name == NULL);
    assert(flags == 0);
    ++prompt_connect_count;
    return -1;
}

int NetConnect(const char *name)
{
    assert(name == NULL);
    ++prompt_connect_count;
    return -1;
}

void *QuickDownloadExt3(const char *url, int *size, int timeout,
                        char *cookie, char *post, int *error)
{
    static const char response[] =
        "{\"tag_name\":\"v1.2.4\",\"draft\":false,\"prerelease\":false,"
        "\"assets\":[{\"name\":\"BetterStats-v1.2.4.zip\","
        "\"browser_download_url\":\"" TEST_DL_BASE
        "v1.2.4/BetterStats-v1.2.4.zip\",\"size\":123}]}";
    assert(cookie == NULL);
    assert(post == NULL);
    ++download_count;
    *error = 0;
    if (failures_remaining > 0) {
        --failures_remaining;
        *size = 0;
        return NULL;
    }
    if (strstr(url, "releases/latest") != NULL) {
        assert(strstr(url, TEST_REPO) != NULL);
        assert(timeout == 20);
        *size = (int)strlen(response);
        char *data = malloc((size_t)*size);
        assert(data != NULL);
        memcpy(data, response, (size_t)*size);
        return data;
    }
    if (strstr(url, "releases/download/") != NULL) {
        assert(strstr(url, TEST_REPO) != NULL);
        assert(timeout == 60);
        assert(mock_zip_data != NULL && mock_zip_size > 0);
        *size = (int)mock_zip_size;
        unsigned char *data = malloc(mock_zip_size);
        assert(data != NULL);
        memcpy(data, mock_zip_data, mock_zip_size);
        return data;
    }
    assert(0 && "unexpected URL");
    return NULL;
}

static void sha256_bytes_hex(const void *data, size_t len, char out[65])
{
    bs_sha256 ctx;
    bs_sha256_init(&ctx);
    bs_sha256_update(&ctx, data, len);
    uint8_t digest[32];
    bs_sha256_final(&ctx, digest);
    for (int i = 0; i < 32; ++i)
        snprintf(out + i * 2, 3, "%02x", digest[i]);
    out[64] = '\0';
}

static void write_text_file(const char *path, const char *content, mode_t mode)
{
    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    assert(fwrite(content, 1, strlen(content), f) == strlen(content));
    assert(fclose(f) == 0);
    assert(chmod(path, mode) == 0);
}

static char *read_text_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    assert(fseek(f, 0, SEEK_END) == 0);
    long sz = ftell(f);
    assert(sz >= 0);
    rewind(f);
    char *buf = malloc((size_t)sz + 1);
    assert(buf != NULL);
    assert(fread(buf, 1, (size_t)sz, f) == (size_t)sz);
    buf[sz] = '\0';
    fclose(f);
    return buf;
}

static void build_release_zip(const char *version,
                              const char *launcher_script,
                              const char *activator_script,
                              int tamper_script_hash,
                              int omit_hardfp_sum,
                              unsigned char **zip_out,
                              size_t *zip_size_out,
                              char zip_hash_out[65])
{
    static const char qt_elf[] = "\177ELFqt-softfp-payload";
    static const char iv_soft_elf[] = "\177ELFinkview-softfp-payload";
    static const char iv_hard_elf[] = "\177ELFinkview-hardfp-payload";

    char manifest[128];
    snprintf(manifest, sizeof(manifest), "version=%s\n", version);

    char h_qt[65], h_soft[65], h_hard[65], h_man[65], h_app[65], h_act[65];
    sha256_bytes_hex(qt_elf, sizeof(qt_elf) - 1, h_qt);
    sha256_bytes_hex(iv_soft_elf, sizeof(iv_soft_elf) - 1, h_soft);
    sha256_bytes_hex(iv_hard_elf, sizeof(iv_hard_elf) - 1, h_hard);
    sha256_bytes_hex(manifest, strlen(manifest), h_man);
    sha256_bytes_hex(launcher_script, strlen(launcher_script), h_app);
    sha256_bytes_hex(activator_script, strlen(activator_script), h_act);
    if (tamper_script_hash)
        h_app[0] = (h_app[0] == 'a') ? 'b' : 'a';

    char sha_sums[1024];
    if (omit_hardfp_sum) {
        snprintf(sha_sums, sizeof(sha_sums),
                 "%s  betterstats-qt-softfp\n"
                 "%s  betterstats-inkview-softfp\n"
                 "%s  manifest\n",
                 h_qt, h_soft, h_man);
    } else {
        snprintf(sha_sums, sizeof(sha_sums),
                 "%s  betterstats-qt-softfp\n"
                 "%s  betterstats-inkview-softfp\n"
                 "%s  betterstats-inkview-hardfp\n"
                 "%s  manifest\n",
                 h_qt, h_soft, h_hard, h_man);
    }

    char script_sums[512];
    snprintf(script_sums, sizeof(script_sums),
             "%s  BetterStats.app\n"
             "%s  activate-release\n",
             h_app, h_act);

    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    assert(mz_zip_writer_init_heap(&zip, 0, 16384));

    char entry[256];
    snprintf(entry, sizeof(entry),
             "applications/betterstats/releases/%s/betterstats-qt-softfp",
             version);
    assert(mz_zip_writer_add_mem(&zip, entry, qt_elf, sizeof(qt_elf) - 1,
                                 MZ_DEFAULT_COMPRESSION));

    snprintf(entry, sizeof(entry),
             "applications/betterstats/releases/%s/betterstats-inkview-softfp",
             version);
    assert(mz_zip_writer_add_mem(&zip, entry, iv_soft_elf,
                                 sizeof(iv_soft_elf) - 1,
                                 MZ_DEFAULT_COMPRESSION));

    snprintf(entry, sizeof(entry),
             "applications/betterstats/releases/%s/betterstats-inkview-hardfp",
             version);
    assert(mz_zip_writer_add_mem(&zip, entry, iv_hard_elf,
                                 sizeof(iv_hard_elf) - 1,
                                 MZ_DEFAULT_COMPRESSION));

    snprintf(entry, sizeof(entry),
             "applications/betterstats/releases/%s/manifest", version);
    assert(mz_zip_writer_add_mem(&zip, entry, manifest, strlen(manifest),
                                 MZ_DEFAULT_COMPRESSION));

    snprintf(entry, sizeof(entry),
             "applications/betterstats/releases/%s/SHA256SUMS", version);
    assert(mz_zip_writer_add_mem(&zip, entry, sha_sums, strlen(sha_sums),
                                 MZ_DEFAULT_COMPRESSION));

    snprintf(entry, sizeof(entry),
             "applications/betterstats/releases/%s/SCRIPTS.SHA256", version);
    assert(mz_zip_writer_add_mem(&zip, entry, script_sums, strlen(script_sums),
                                 MZ_DEFAULT_COMPRESSION));

    assert(mz_zip_writer_add_mem(&zip, "applications/BetterStats.app",
                                 launcher_script, strlen(launcher_script),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip,
                                 "applications/betterstats/activate-release",
                                 activator_script, strlen(activator_script),
                                 MZ_DEFAULT_COMPRESSION));

    void *buf = NULL;
    size_t sz = 0;
    assert(mz_zip_writer_finalize_heap_archive(&zip, &buf, &sz));
    assert(mz_zip_writer_end(&zip));
    *zip_out = (unsigned char *)buf;
    *zip_size_out = sz;
    sha256_bytes_hex(buf, sz, zip_hash_out);
}

static void test_end_to_end_install(void)
{
    umask(0022);
    network_state = 2;
    failures_remaining = 0;

    char root[] = "/tmp/bs_update_e2e_XXXXXX";
    assert(mkdtemp(root) != NULL);
    assert(setenv("BETTERSTATS_INSTALL_ROOT", root, 1) == 0);

    char apps[256], base[256], releases[256];
    char cur_path[512], launcher_path[512], activator_path[512];
    snprintf(apps, sizeof(apps), "%s/applications", root);
    snprintf(base, sizeof(base), "%s/applications/betterstats", root);
    snprintf(releases, sizeof(releases), "%s/applications/betterstats/releases", root);
    snprintf(cur_path, sizeof(cur_path), "%s/current", base);
    snprintf(launcher_path, sizeof(launcher_path), "%s/BetterStats.app", apps);
    snprintf(activator_path, sizeof(activator_path), "%s/activate-release", base);

    assert(mkdir(apps, 0755) == 0);
    assert(mkdir(base, 0755) == 0);
    assert(mkdir(releases, 0755) == 0);

    const char *old_launcher = "#!/bin/sh\necho old-launcher\n";
    const char *old_activator = "#!/bin/sh\necho old-activator\n";
    write_text_file(cur_path, "v1.2.3\n", 0644);
    write_text_file(launcher_path, old_launcher, 0755);
    write_text_file(activator_path, old_activator, 0755);

    char *real_activator = read_text_file("packaging/activate-release");
    assert(real_activator != NULL);

    /* 1. Missing digest is rejected */
    bs_update_info info = {0};
    strcpy(info.latest_version, "v1.2.4");
    snprintf(info.asset_url, sizeof(info.asset_url),
             TEST_DL_BASE "v1.2.4/BetterStats-v1.2.4.zip");
    info.asset_size = 100;
    info.digest[0] = '\0';
    assert(bs_update_install(&info) == BS_UPDATE_ERR_CORRUPT);

    /* 2. Downgrade / same-version install is rejected */
    memset(&info, 0, sizeof(info));
    strcpy(info.latest_version, "v1.2.3");
    snprintf(info.asset_url, sizeof(info.asset_url),
             TEST_DL_BASE "v1.2.3/BetterStats-v1.2.3.zip");
    info.asset_size = 100;
    memset(info.digest, 'a', 64);
    info.digest[64] = '\0';
    assert(bs_update_install(&info) == BS_UPDATE_ERR_ASSET);

    /* 3. Untrusted asset URL is rejected */
    memset(&info, 0, sizeof(info));
    strcpy(info.latest_version, "v1.2.4");
    strcpy(info.asset_url, "https://evil.example/BetterStats-v1.2.4.zip");
    info.asset_size = 100;
    memset(info.digest, 'a', 64);
    info.digest[64] = '\0';
    assert(bs_update_install(&info) == BS_UPDATE_ERR_ASSET);

    /* 4. Tampered script checksum is rejected even when ZIP digest matches */
    unsigned char *zip_buf = NULL;
    size_t zip_len = 0;
    char zip_hash[65];
    build_release_zip("v1.2.4", "#!/bin/sh\necho new\n", real_activator,
                      1, 0, &zip_buf, &zip_len, zip_hash);
    mock_zip_data = zip_buf;
    mock_zip_size = zip_len;
    memset(&info, 0, sizeof(info));
    strcpy(info.latest_version, "v1.2.4");
    snprintf(info.asset_url, sizeof(info.asset_url),
             TEST_DL_BASE "v1.2.4/BetterStats-v1.2.4.zip");
    info.asset_size = (long long)zip_len;
    strcpy(info.digest, zip_hash);
    assert(bs_update_install(&info) == BS_UPDATE_ERR_CORRUPT);
    mz_free(zip_buf);

    /* 5. Incomplete SHA256SUMS (missing ELF) is rejected */
    build_release_zip("v1.2.4", "#!/bin/sh\necho new\n", real_activator,
                      0, 1, &zip_buf, &zip_len, zip_hash);
    mock_zip_data = zip_buf;
    mock_zip_size = zip_len;
    memset(&info, 0, sizeof(info));
    strcpy(info.latest_version, "v1.2.4");
    snprintf(info.asset_url, sizeof(info.asset_url),
             TEST_DL_BASE "v1.2.4/BetterStats-v1.2.4.zip");
    info.asset_size = (long long)zip_len;
    strcpy(info.digest, zip_hash);
    assert(bs_update_install(&info) == BS_UPDATE_ERR_CORRUPT);
    mz_free(zip_buf);

    /* 6. Failing activator triggers rollback of BetterStats.app & activate-release */
    build_release_zip("v1.2.4", "#!/bin/sh\necho broken-new\n",
                      "#!/bin/sh\nexit 1\n",
                      0, 0, &zip_buf, &zip_len, zip_hash);
    mock_zip_data = zip_buf;
    mock_zip_size = zip_len;
    memset(&info, 0, sizeof(info));
    strcpy(info.latest_version, "v1.2.4");
    snprintf(info.asset_url, sizeof(info.asset_url),
             TEST_DL_BASE "v1.2.4/BetterStats-v1.2.4.zip");
    info.asset_size = (long long)zip_len;
    strcpy(info.digest, zip_hash);
    assert(bs_update_install(&info) == BS_UPDATE_ERR_INSTALL);
    mz_free(zip_buf);

    char *restored_launcher = read_text_file(launcher_path);
    char *restored_activator = read_text_file(activator_path);
    char *unchanged_current = read_text_file(cur_path);
    assert(restored_launcher && strcmp(restored_launcher, old_launcher) == 0);
    assert(restored_activator && strcmp(restored_activator, old_activator) == 0);
    assert(unchanged_current && strcmp(unchanged_current, "v1.2.3\n") == 0);
    free(restored_launcher);
    free(restored_activator);
    free(unchanged_current);

    /* 7. Full end-to-end valid install with real activate-release and umask 0022 */
    const char *new_launcher = "#!/bin/sh\necho new-launcher\n";
    build_release_zip("v1.2.4", new_launcher, real_activator,
                      0, 0, &zip_buf, &zip_len, zip_hash);
    mock_zip_data = zip_buf;
    mock_zip_size = zip_len;
    memset(&info, 0, sizeof(info));
    strcpy(info.latest_version, "v1.2.4");
    snprintf(info.asset_url, sizeof(info.asset_url),
             TEST_DL_BASE "v1.2.4/BetterStats-v1.2.4.zip");
    info.asset_size = (long long)zip_len;
    strcpy(info.digest, zip_hash);
    assert(bs_update_install(&info) == 0);
    mz_free(zip_buf);
    mock_zip_data = NULL;
    mock_zip_size = 0;

    char *new_current = read_text_file(cur_path);
    assert(new_current && strcmp(new_current, "v1.2.4\n") == 0);
    free(new_current);

    char *installed_launcher = read_text_file(launcher_path);
    assert(installed_launcher && strcmp(installed_launcher, new_launcher) == 0);
    free(installed_launcher);

    /* Verify 0755 permissions on all 3 ELFs, BetterStats.app, and activate-release */
    struct stat st;
    assert(stat(launcher_path, &st) == 0 && (st.st_mode & 0777) == 0755);
    assert(stat(activator_path, &st) == 0 && (st.st_mode & 0777) == 0755);
    const char *elfs[] = {
        "betterstats-qt-softfp",
        "betterstats-inkview-softfp",
        "betterstats-inkview-hardfp"
    };
    for (int i = 0; i < 3; ++i) {
        char elf_path[512];
        snprintf(elf_path, sizeof(elf_path), "%s/v1.2.4/%s", releases, elfs[i]);
        assert(stat(elf_path, &st) == 0 && (st.st_mode & 0777) == 0755);
    }

    free(real_activator);
}

int main(void)
{
    stop_result = -1;
    assert(bs_update_restart() == -1);
    stop_result = 0;

    assert(bs_update_version_compare("v1.2.3", "v1.2.4") < 0);
    assert(bs_update_version_compare("v2.0.0", "v1.99.99") > 0);
    assert(bs_update_version_compare("v1.2.3", "v1.2.3") == 0);
    assert(bs_update_version_compare("v1.2.8-era-test", "v1.2.8") < 0);
    assert(bs_update_version_compare("v1.3.0-dirty", "v1.3.0") < 0);
    assert(bs_update_version_compare("v2.0.0-dirty", "v1.2.4") > 0);
    assert(bs_update_version_compare("v1.2.4", "v2.0.0-dirty") < 0);
    assert(bs_update_version_compare("v1.2.4-dirty", "v1.2.4") < 0);
    assert(bs_update_version_compare("v1.2.4", "v1.2.4-dirty") > 0);

    char json[2048];
    snprintf(json, sizeof(json),
        "{\"tag_name\":\"v1.1.0\",\"draft\":false,\"prerelease\":false,"
        "\"assets\":[{\"name\":\"BetterStats-v1.1.0.zip\","
        "\"browser_download_url\":\"" TEST_DL_BASE
        "v1.1.0/BetterStats-v1.1.0.zip\","
        "\"size\":123,\"digest\":\"sha256:AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
        "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\"}]}");
    bs_update_info info = {0};
    assert(bs_update_parse_release(json, &info) == 0);
    assert(strcmp(info.latest_version, "v1.1.0") == 0);
    assert(info.asset_size == 123);
    assert(strcmp(info.digest,
        "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa") == 0);

    snprintf(json, sizeof(json),
        "{\"tag_name\":\"v1.1.0\",\"draft\":false,\"prerelease\":false,"
        "\"assets\":[{\"name\":\"BetterStats-v1.1.0.zip\","
        "\"browser_download_url\":\"" TEST_DL_BASE
        "v1.1.0/BetterStats-v1.1.0.zip\","
        "\"size\":123,\"digest\":null}]}");
    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release(json, &info) == 0);
    assert(info.digest[0] == '\0');

    snprintf(json, sizeof(json),
        "{\"tag_name\":\"v1.1.0\",\"draft\":false,\"prerelease\":false,"
        "\"assets\":[{\"name\":\"BetterStats-v1.1.0.zip\","
        "\"browser_download_url\":\"" TEST_DL_BASE
        "v1.1.0/BetterStats-v1.1.0.zip\","
        "\"size\":123,\"digest\":\"md5:bad\"}]}");
    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release(json, &info) == BS_UPDATE_ERR_ASSET);

    /* Reject string draft/prerelease, missing draft/prerelease, and non-integer size */
    snprintf(json, sizeof(json),
        "{\"tag_name\":\"v1.1.0\",\"draft\":\"true\",\"prerelease\":false,"
        "\"assets\":[{\"name\":\"BetterStats-v1.1.0.zip\","
        "\"browser_download_url\":\"" TEST_DL_BASE
        "v1.1.0/BetterStats-v1.1.0.zip\",\"size\":123}]}");
    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release(json, &info) == BS_UPDATE_ERR_ASSET);

    snprintf(json, sizeof(json),
        "{\"tag_name\":\"v1.1.0\",\"draft\":false,\"prerelease\":false,"
        "\"assets\":[{\"name\":\"BetterStats-v1.1.0.zip\","
        "\"browser_download_url\":\"" TEST_DL_BASE
        "v1.1.0/BetterStats-v1.1.0.zip\",\"size\":\"123\"}]}");
    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release(json, &info) == BS_UPDATE_ERR_ASSET);

    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release("{\"tag_name\":\"v1.1.0\",\"assets\":[]}",
                                   &info) == BS_UPDATE_ERR_ASSET);

    mkdir("/tmp/bs_update_test", 0755);
    unlink("/tmp/bs_update_test/updates-disabled");
    unlink("/tmp/bs_update_test/release-notes-seen");
    assert(bs_update_auto_enabled());
    assert(bs_update_set_auto_enabled(0) == 0);
    assert(!bs_update_auto_enabled());
    assert(bs_update_set_auto_enabled(1) == 0);
    assert(bs_update_auto_enabled());

    /* Runtime OTA kill-switch: no network, no automatic checks, no install. */
    setenv("BETTERSTATS_OTA", "off", 1);
    assert(!bs_update_auto_enabled());
    int download_before_kill = download_count;
    memset(&info, 0, sizeof(info));
    assert(bs_update_check(&info, BS_UPDATE_CONNECT_NONE)
           == BS_UPDATE_ERR_UNSUPPORTED);
    assert(download_count == download_before_kill);
    assert(strstr(info.detail, "BETTERSTATS_OTA") != NULL);
    unsetenv("BETTERSTATS_OTA");
    assert(bs_update_auto_enabled());

    setenv("BETTERSTATS_INSTALL_ROOT", "/tmp/bs_update_install", 1);
    mkdir("/tmp/bs_update_install", 0755);
    mkdir("/tmp/bs_update_install/applications", 0755);
    mkdir("/tmp/bs_update_install/applications/betterstats", 0755);
    FILE *current = fopen(
        "/tmp/bs_update_install/applications/betterstats/current", "w");
    assert(current != NULL);
    assert(fputs("v1.2.3\n", current) >= 0);
    assert(fclose(current) == 0);

    failures_remaining = 1;
    memset(&info, 0, sizeof(info));
    assert(bs_update_check(&info, BS_UPDATE_CONNECT_NONE)
           == BS_UPDATE_AVAILABLE);
    assert(download_count == 2);
    assert(disconnect_count == 1);
    assert(silent_connect_count == 1);
    assert(strcmp(info.latest_version, "v1.2.4") == 0);

    network_state = 0;
    download_count = 0;
    disconnect_count = 0;
    silent_connect_count = 0;
    memset(&info, 0, sizeof(info));
    assert(bs_update_check(&info, BS_UPDATE_CONNECT_SILENT)
           == BS_UPDATE_AVAILABLE);
    assert(download_count == 1);
    assert(disconnect_count == 0);
    assert(silent_connect_count == 1);
    assert(prompt_connect_count == 0);

    network_state = 0;
    download_count = 0;
    silent_connect_count = 0;
    silent_result = -1;
    memset(&info, 0, sizeof(info));
    assert(bs_update_check(&info, BS_UPDATE_CONNECT_SILENT)
           == BS_UPDATE_ERR_NETWORK);
    assert(download_count == 0);
    assert(silent_connect_count == 1);
    assert(prompt_connect_count == 0);

#ifdef BETTERSTATS_RELEASE_NOTES_VERSION
    current = fopen(
        "/tmp/bs_update_install/applications/betterstats/current", "w");
    assert(current != NULL);
    assert(fputs("v1.3.2-dirty\n", current) >= 0);
    assert(fclose(current) == 0);
    assert(bs_update_release_notes_pending());
    assert(bs_update_release_notes("de") != NULL);
    assert(strstr(bs_update_release_notes("de"), "Tracking") != NULL);
    assert(strstr(bs_update_release_notes("en"), "tracking") != NULL);
    assert(bs_update_mark_release_notes_seen() == 0);
    assert(!bs_update_release_notes_pending());

    current = fopen(
        "/tmp/bs_update_install/applications/betterstats/current", "w");
    assert(current != NULL);
    assert(fputs("v1.3.2\n", current) >= 0);
    assert(fclose(current) == 0);
    assert(bs_update_release_notes_pending());
    assert(bs_update_mark_release_notes_seen() == 0);
    assert(!bs_update_release_notes_pending());

    FILE *seen = fopen("/tmp/bs_update_test/release-notes-seen", "w");
    assert(seen != NULL);
    assert(fputs("v1.3.3\n", seen) >= 0);
    assert(fclose(seen) == 0);
    assert(!bs_update_release_notes_pending());

    current = fopen(
        "/tmp/bs_update_install/applications/betterstats/current", "w");
    assert(current != NULL);
    assert(fputs("v1.3.3\n", current) >= 0);
    assert(fclose(current) == 0);
    assert(!bs_update_release_notes_pending());
#endif

    test_end_to_end_install();

    puts("all updater tests ok");
    return 0;
}
