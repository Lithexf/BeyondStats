#pragma once

#include <QString>

struct AutostartStatus {
    bool enabled = false;
    bool available = false;
    int thirdPartyReader = 0;
    QString message;
};

/* Registers the app's launcher icon on first run via the shared C icon
 * installer (src/app_icons.c): embedded icon BMP bytes are written to the
 * device and wired into the launcher view.json on first launch. */
void ensureRegistered();

/* EPUB/FB2/CBZ proxy setup. All writes stay below /mnt/ext1 and preserve the
 * existing handler order; BeyondStats is placed directly before the stock
 * reader so another default reader remains untouched. */
AutostartStatus autostartStatus();
AutostartStatus setAutostartEnabled(bool enabled);
