#include "daemon.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *bs_install_root(void)
{
    const char *env = getenv("BEYONDSTATS_INSTALL_ROOT");
    if (!env || !*env)
        return "/mnt/ext1";
    static char clean[512];
    size_t len = strlen(env);
    if (len >= sizeof(clean))
        return "/mnt/ext1";
    memcpy(clean, env, len + 1);
    while (len > 1 && clean[len - 1] == '/')
        clean[--len] = '\0';
    return clean;
}

const char *bs_stats_dir(void)
{
#if BS_CUSTOM_STATS_DIR
    return STATS_DIR;
#else
    static char buf[600];
    int n = snprintf(buf, sizeof(buf), "%s/system/beyondstats",
                     bs_install_root());
    if (n <= 0 || (size_t)n >= sizeof(buf))
        return STATS_DIR;
    return buf;
#endif
}

const char *stats_db_path(void)
{
    const char *path = getenv("BEYONDSTATS_DB");
    if (path && *path)
        return path;
#if BS_CUSTOM_STATS_DIR
    return STATS_DB;
#else
    static char buf[640];
    int n = snprintf(buf, sizeof(buf), "%s/beyondstats.db", bs_stats_dir());
    if (n <= 0 || (size_t)n >= sizeof(buf))
        return STATS_DB;
    return buf;
#endif
}

const char *explorer_db_path(void)
{
    const char *path = getenv("BEYONDSTATS_EXPLORER_DB");
    if (path && *path)
        return path;
#if BS_CUSTOM_EXPLORER_DB
    return EXPLORER_DB;
#else
    static char buf[640];
    int n = snprintf(buf, sizeof(buf), "%s/system/explorer-3/explorer-3.db",
                     bs_install_root());
    if (n <= 0 || (size_t)n >= sizeof(buf))
        return EXPLORER_DB;
    return buf;
#endif
}
