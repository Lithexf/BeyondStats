#include "daemon.h"

#include <stdlib.h>

const char *stats_db_path(void)
{
    const char *path = getenv("BEYONDSTATS_DB");
    return (path && *path) ? path : STATS_DB;
}

const char *explorer_db_path(void)
{
    const char *path = getenv("BEYONDSTATS_EXPLORER_DB");
    return (path && *path) ? path : EXPLORER_DB;
}
