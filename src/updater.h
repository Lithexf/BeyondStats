#ifndef UPDATER_H
#define UPDATER_H

#ifdef __cplusplus
extern "C" {
#endif

enum {
    BS_UPDATE_CURRENT = 0,
    BS_UPDATE_AVAILABLE = 1,
    BS_UPDATE_ERR_NETWORK = -1,
    BS_UPDATE_ERR_DOWNLOAD = -2,
    BS_UPDATE_ERR_RESPONSE = -3,
    BS_UPDATE_ERR_INSTALL = -6,
    BS_UPDATE_ERR_UNSUPPORTED = -7
};

enum {
    BS_UPDATE_CONNECT_NONE = 0,
    BS_UPDATE_CONNECT_PROMPT = 1,
    BS_UPDATE_CONNECT_SILENT = 2
};

typedef struct {
    char current_version[64];
    char latest_version[64];
    int error;
    char detail[256];
} bs_update_info;

int bs_update_auto_enabled(void);
int bs_update_set_auto_enabled(int enabled);
int bs_update_network_connected(void);
int bs_update_connect_prompt(void);
int bs_update_read_current(bs_update_info *info);
int bs_update_check(bs_update_info *info, int connect_mode);
/* Embedded, per-release notes shared by the Qt and InkView frontends. */
int bs_update_release_notes_pending(void);
const char *bs_update_release_notes(const char *language);
int bs_update_mark_release_notes_seen(void);

/* Public for host-side parser and version comparison tests. */
int bs_update_parse_release(const char *json, bs_update_info *info);
int bs_update_version_compare(const char *a, const char *b);

#ifdef __cplusplus
}
#endif

#endif
