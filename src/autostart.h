#ifndef AUTOSTART_H
#define AUTOSTART_H

#ifdef __cplusplus
extern "C" {
#endif

enum {
    BS_READER_NONE = 0,
    BS_READER_KOREADER = 1,
    BS_READER_OTHER = 2
};

typedef struct {
    int enabled;
    int available;
    int third_party_reader;
    char message[192];
} bs_autostart_status;

void bs_autostart_get(bs_autostart_status *out);
void bs_autostart_set(int enabled, bs_autostart_status *out);
int bs_autostart_prepare(bs_autostart_status *out);

#ifdef __cplusplus
}
#endif

#endif
