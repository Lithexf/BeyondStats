#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "updater.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define TEST_REPO "Lithexf/BeyondStats"

static int network_state = 2;
static int failures_remaining;
static int download_count;
static int disconnect_count;
static int silent_connect_count;
static int prompt_connect_count;
static int silent_result;
static const char *mock_release_json =
    "{\"tag_name\":\"beyondstats-f66\",\"draft\":false,\"prerelease\":false}";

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
    assert(cookie == NULL);
    assert(post == NULL);
    ++download_count;
    *error = 0;
    if (failures_remaining > 0) {
        --failures_remaining;
        *size = 0;
        return NULL;
    }
    /* Update checker must ONLY query the GitHub releases/latest metadata endpoint. */
    assert(strstr(url, "releases/latest") != NULL);
    assert(strstr(url, TEST_REPO) != NULL);
    assert(timeout == 10);
    *size = (int)strlen(mock_release_json);
    char *data = malloc((size_t)*size);
    assert(data != NULL);
    memcpy(data, mock_release_json, (size_t)*size);
    return data;
}

static void write_current(const char *version)
{
    FILE *current = fopen(
        "/tmp/bs_update_install/applications/beyondstats/current", "w");
    assert(current != NULL);
    assert(fprintf(current, "%s\n", version) > 0);
    assert(fclose(current) == 0);
}

int main(void)
{
    /* Classic semver comparison */
    assert(bs_update_version_compare("v1.2.3", "v1.2.4") < 0);
    assert(bs_update_version_compare("v2.0.0", "v1.99.99") > 0);
    assert(bs_update_version_compare("v1.2.3", "v1.2.3") == 0);
    assert(bs_update_version_compare("v1.2.8-era-test", "v1.2.8") < 0);
    assert(bs_update_version_compare("v1.3.0-dirty", "v1.3.0") < 0);
    assert(bs_update_version_compare("v2.0.0-dirty", "v1.2.4") > 0);
    assert(bs_update_version_compare("v1.2.4", "v2.0.0-dirty") < 0);
    assert(bs_update_version_compare("v1.2.4-dirty", "v1.2.4") < 0);
    assert(bs_update_version_compare("v1.2.4", "v1.2.4-dirty") > 0);

    /* Fork release naming: fX, beyondstats-fX, and v1.5.x-fork.N */
    assert(bs_update_version_compare("v1.4.5", "f65") < 0);
    assert(bs_update_version_compare("v1.5.4-fork.54", "v1.5.6-fork.59") < 0);
    assert(bs_update_version_compare("v1.5.6-fork.59", "f65") < 0);
    assert(bs_update_version_compare("f65", "beyondstats-f66") < 0);
    assert(bs_update_version_compare("f66", "beyondstats-f66") == 0);
    assert(bs_update_version_compare("f99", "f100") < 0);
    assert(bs_update_version_compare("beyondstats-f100", "f99") > 0);
    assert(bs_update_version_compare("f66", "f65") > 0);
    assert(bs_update_version_compare("f90", "v2.0.0") < 0);
    assert(bs_update_version_compare("v2.0.0", "f90") > 0);
    assert(bs_update_version_compare("beyondstats-f90", "v2.1.0") < 0);
    assert(bs_update_version_compare("v2.1.0", "beyondstats-f90") > 0);

    /* Parse valid fork and classic tags */
    bs_update_info info = {0};
    assert(bs_update_parse_release(
        "{\"tag_name\":\"f65\",\"draft\":false,\"prerelease\":false}", &info) == 0);
    assert(strcmp(info.latest_version, "f65") == 0);

    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release(
        "{\"tag_name\":\"beyondstats-f66\",\"draft\":false,\"prerelease\":false}",
        &info) == 0);
    assert(strcmp(info.latest_version, "beyondstats-f66") == 0);

    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release(
        "{\"tag_name\":\"v1.5.6-fork.59\",\"draft\":false,\"prerelease\":false}",
        &info) == 0);
    assert(strcmp(info.latest_version, "v1.5.6-fork.59") == 0);

    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release(
        "{\"tag_name\":\"v1.1.0\",\"draft\":false,\"prerelease\":false}", &info) == 0);
    assert(strcmp(info.latest_version, "v1.1.0") == 0);

    /* Current repo VERSION must always be accepted as a valid tag */
    {
        FILE *vf = fopen("docs/VERSION", "r");
        assert(vf != NULL);
        char ver[64] = {0};
        assert(fgets(ver, sizeof(ver), vf) != NULL);
        fclose(vf);
        ver[strcspn(ver, "\r\n")] = '\0';
        char json[256];
        snprintf(json, sizeof(json),
                 "{\"tag_name\":\"%s\",\"draft\":false,\"prerelease\":false}", ver);
        memset(&info, 0, sizeof(info));
        assert(bs_update_parse_release(json, &info) == 0);
        assert(strcmp(info.latest_version, ver) == 0);
    }

    /* Reject drafts, prereleases, string booleans, invalid tags, malformed JSON */
    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release(
        "{\"tag_name\":\"f66\",\"draft\":true,\"prerelease\":false}", &info)
        == BS_UPDATE_ERR_RESPONSE);

    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release(
        "{\"tag_name\":\"f66\",\"draft\":false,\"prerelease\":true}", &info)
        == BS_UPDATE_ERR_RESPONSE);

    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release(
        "{\"tag_name\":\"f66\",\"draft\":\"false\",\"prerelease\":false}", &info)
        == BS_UPDATE_ERR_RESPONSE);

    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release(
        "{\"tag_name\":\"../evil\",\"draft\":false,\"prerelease\":false}", &info)
        == BS_UPDATE_ERR_RESPONSE);

    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release(
        "{\"tag_name\":\"not-a-version\",\"draft\":false,\"prerelease\":false}", &info)
        == BS_UPDATE_ERR_RESPONSE);

    memset(&info, 0, sizeof(info));
    assert(bs_update_parse_release("{broken json", &info) == BS_UPDATE_ERR_RESPONSE);

    mkdir("/tmp/bs_update_test", 0755);
    unlink("/tmp/bs_update_test/updates-disabled");
    assert(bs_update_auto_enabled());
    assert(bs_update_set_auto_enabled(0) == 0);
    assert(!bs_update_auto_enabled());
    assert(bs_update_set_auto_enabled(1) == 0);
    assert(bs_update_auto_enabled());

    /* Runtime kill-switch: no network check when BEYONDSTATS_OTA=off */
    setenv("BEYONDSTATS_OTA", "off", 1);
    assert(!bs_update_auto_enabled());
    int download_before_kill = download_count;
    memset(&info, 0, sizeof(info));
    assert(bs_update_check(&info, BS_UPDATE_CONNECT_NONE)
           == BS_UPDATE_ERR_UNSUPPORTED);
    assert(download_count == download_before_kill);
    assert(strstr(info.detail, "BEYONDSTATS_OTA") != NULL);
    unsetenv("BEYONDSTATS_OTA");
    assert(bs_update_auto_enabled());

    setenv("BEYONDSTATS_INSTALL_ROOT", "/tmp/bs_update_install", 1);
    mkdir("/tmp/bs_update_install", 0755);
    mkdir("/tmp/bs_update_install/applications", 0755);
    mkdir("/tmp/bs_update_install/applications/beyondstats", 0755);
    write_current("f65");

    /* Download error fails cleanly without dropping Wi-Fi (no NetDisconnect) */
    failures_remaining = 1;
    memset(&info, 0, sizeof(info));
    assert(bs_update_check(&info, BS_UPDATE_CONNECT_NONE) == BS_UPDATE_ERR_DOWNLOAD);
    assert(download_count == 1);
    assert(disconnect_count == 0);
    assert(silent_connect_count == 0);

    /* Successful check detects beyondstats-f66 > f65 */
    failures_remaining = 0;
    download_count = 0;
    memset(&info, 0, sizeof(info));
    assert(bs_update_check(&info, BS_UPDATE_CONNECT_NONE) == BS_UPDATE_AVAILABLE);
    assert(download_count == 1);
    assert(disconnect_count == 0);
    assert(strcmp(info.latest_version, "beyondstats-f66") == 0);

    /* Up-to-date when current is f66 and latest tag is beyondstats-f66 */
    write_current("f66");
    memset(&info, 0, sizeof(info));
    assert(bs_update_check(&info, BS_UPDATE_CONNECT_NONE) == BS_UPDATE_CURRENT);

    /* Upgrade detection from v1.5.6-fork.59 -> beyondstats-f66 */
    write_current("v1.5.6-fork.59");
    network_state = 0;
    download_count = 0;
    disconnect_count = 0;
    silent_connect_count = 0;
    memset(&info, 0, sizeof(info));
    assert(bs_update_check(&info, BS_UPDATE_CONNECT_SILENT) == BS_UPDATE_AVAILABLE);
    assert(download_count == 1);
    assert(disconnect_count == 0);
    assert(silent_connect_count == 1);
    assert(prompt_connect_count == 0);

    /* No Wi-Fi available -> silent check returns BS_UPDATE_ERR_NETWORK without prompt */
    network_state = 0;
    download_count = 0;
    silent_connect_count = 0;
    silent_result = -1;
    memset(&info, 0, sizeof(info));
    assert(bs_update_check(&info, BS_UPDATE_CONNECT_SILENT) == BS_UPDATE_ERR_NETWORK);
    assert(download_count == 0);
    assert(silent_connect_count == 1);
    assert(prompt_connect_count == 0);

    /* bs_update_read_current() must clear stale current_version on error */
    write_current("../bad");
    memset(&info, 0, sizeof(info));
    strcpy(info.current_version, "stale-ver");
    assert(bs_update_read_current(&info) == BS_UPDATE_ERR_INSTALL);
    assert(info.current_version[0] == '\0');

    puts("all updater tests ok");
    return 0;
}
