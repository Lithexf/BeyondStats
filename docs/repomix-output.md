This file is a merged representation of a subset of the codebase, containing files not matching ignore patterns, combined into a single document by Repomix.

# File Summary

## Purpose
This file contains a packed representation of a subset of the repository's contents that is considered the most important context.
It is designed to be easily consumable by AI systems for analysis, code review,
or other automated processes.

## File Format
The content is organized as follows:
1. This summary section
2. Repository information
3. Directory structure
4. Repository files (if enabled)
5. Multiple file entries, each consisting of:
  a. A header with the file path (## File: path/to/file)
  b. The full contents of the file in a code block

## Usage Guidelines
- This file should be treated as read-only. Any changes should be made to the
  original repository files, not this packed version.
- When processing this file, use the file path to distinguish
  between different files in the repository.
- Be aware that this file may contain sensitive information. Handle it with
  the same level of security as you would the original repository.

## Notes
- Some files may have been excluded based on .gitignore rules and Repomix's configuration
- Binary files are not included in this packed representation. Please refer to the Repository Structure section for a complete list of file paths, including binary files
- Files matching these patterns are excluded: vendor/**, to_install/**, third_party/**, build*/**, audit/**, docs/archive/**, docs/images/**, docs/repomix-output.*, src/app_icons_data.h, qt/qml/*.bmp
- Files matching patterns in .gitignore are excluded
- Files matching default ignore patterns are excluded
- Files are sorted by Git change count (files with more changes are at the bottom)

# Directory Structure
````
docs/
  BUILDING.md
  HANDOVER.md
  KOREADER.md
  README.md
inkview/
  hardfp_stubs.c
  main.c
packaging/
  BeyondStats.app
  INSTALL.txt
qt/
  qml/
    beyondstats.qrc
    CalendarTab.qml
    CompletedTab.qml
    main.qml
    OverviewTab.qml
    PanelDialog.qml
    qmldir
    StreakTab.qml
    Tr.qml
  src/
    inkview_bridge.cpp
    inkview_bridge.h
    installer.cpp
    installer.h
    main.cpp
    stats_bridge.cpp
    stats_bridge.h
src/
  app_icons.c
  app_icons.h
  autostart.c
  autostart.h
  bs_validate.c
  bs_validate.h
  daemon.c
  daemon.h
  db_util.h
  file_handler_config.c
  file_handler_config.h
  paths.c
  stats_db.c
  stats_db.h
  stats_model.c
  stats_model.h
  tracker.c
  tracker.h
  updater.c
  updater.h
test/
  fuzz/
    fuzz_smoke.c
  include/
    sys/
      inotify.h
  test_autostart.c
  test_consistency.c
  test_daemon.c
  test_file_handler_config.c
  test_icons.c
  test_launcher.sh
  test_stats_model.c
  test_tracker.c
  test_updater.c
  test_validate.c
tools/
  check_hardfp_symbols.sh
  check.sh
  Dockerfile.hardfp
  make_icon.py
.dockerignore
.gitattributes
.gitignore
CMakeLists.txt
FORK_CHANGES.md
LICENSE
Makefile
README.md
repomix.config.json
VERSION
````

# Files

## File: repomix.config.json
````json
{
  "$schema": "https://repomix.com/schemas/latest/schema.json",
  "input": {
    "maxFileSize": 52428800
  },
  "output": {
    "filePath": "docs/repomix-output.md",
    "style": "markdown",
    "parsableStyle": false,
    "fileSummary": true,
    "directoryStructure": true,
    "files": true,
    "removeComments": false,
    "removeEmptyLines": false,
    "compress": false,
    "topFilesLength": 10,
    "showLineNumbers": false,
    "copyToClipboard": false,
    "git": {
      "sortByChanges": true,
      "sortByChangesMaxCommits": 100
    }
  },
  "include": [],
  "ignore": {
    "useGitignore": true,
    "useDefaultPatterns": true,
    "customPatterns": [
      "vendor/**",
      "to_install/**",
      "third_party/**",
      "build*/**",
      "audit/**",
      "docs/archive/**",
      "docs/images/**",
      "docs/repomix-output.*",
      "src/app_icons_data.h",
      "qt/qml/*.bmp"
    ]
  },
  "security": {
    "enableSecurityCheck": true
  }
}
````

## File: docs/README.md
````markdown
# Documentation

- [BUILDING.md](BUILDING.md) — toolchain, cross-builds, packaging, tests.
- [HANDOVER.md](HANDOVER.md) — architecture, verification history, operations.
- [KOREADER.md](KOREADER.md) — coexistence notes for KOReader setups.
- [repomix-output.md](repomix-output.md) — Repomix summed codebase snapshot (regenerate with `repomix`).
- [images/](images/) — README screenshots.
- [../audit/](../audit/) — forensic audit reports, resolution plans and notes.
- [../FORK_CHANGES.md](../FORK_CHANGES.md) — short fork-vs-upstream changelog.
````

## File: qt/qml/beyondstats.qrc
````
<RCC>
    <qresource prefix="/">
        <file>qmldir</file>
        <file>Tr.qml</file>
        <file>main.qml</file>
        <file>PanelDialog.qml</file>
        <file>OverviewTab.qml</file>
        <file>StreakTab.qml</file>
        <file>CalendarTab.qml</file>
        <file>CompletedTab.qml</file>
        <file>beyondstats.bmp</file>
        <file>beyondstats_f.bmp</file>
    </qresource>
</RCC>
````

## File: qt/qml/qmldir
````
singleton Tr 1.0 Tr.qml
````

## File: qt/qml/Tr.qml
````
pragma Singleton
import QtQuick

/* Bilingual: German by default, English when the device language != de.
 * t(de, en) picks inline; month/weekday names as arrays. */
QtObject {
    readonly property bool de: (typeof deviceLang === "undefined")
                               || deviceLang === ""
                               || deviceLang.substring(0, 2) === "de"

    function t(deStr, enStr) {
        return de ? deStr : enStr;
    }

    readonly property var monthsShort: de
        ? ["Jan", "Feb", "Mär", "Apr", "Mai", "Jun",
           "Jul", "Aug", "Sep", "Okt", "Nov", "Dez"]
        : ["Jan", "Feb", "Mar", "Apr", "May", "Jun",
           "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"]

    readonly property var monthsFull: de
        ? ["Januar", "Februar", "März", "April", "Mai", "Juni", "Juli",
           "August", "September", "Oktober", "November", "Dezember"]
        : ["January", "February", "March", "April", "May", "June", "July",
           "August", "September", "October", "November", "December"]

    readonly property var weekdaysShort: de
        ? ["Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"]
        : ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"]

    // Reading time "1h 05m" / "12 min"
    function fmtHM(secs) {
        var s = secs || 0;
        var h = Math.floor(s / 3600);
        var m = Math.floor((s % 3600) / 60);
        if (h > 0)
            return h + "h " + (m < 10 ? "0" : "") + m + "m";
        return de ? (m + " Min") : (m + " min");
    }
}
````

## File: qt/src/inkview_bridge.h
````c
#pragma once

#include <QString>

struct ScreenSize {
    int width = 0;
    int height = 0;
    int panelHeight = 0;
};

/* Initializes InkView (TASK_MAKEACTIVE) and returns the panel metrics.
 * inkview.h stays in this one TU; its macros collide with Qt. */
ScreenSize openInkViewScreen();
QString inkViewFontFamily();
QString inkViewLang(); /* e.g. "de", "en" */
void rebootPocketBook();
bool isScreenInverted();
void enableScreenInversion();
````

## File: src/file_handler_config.h
````c
#ifndef FILE_HANDLER_CONFIG_H
#define FILE_HANDLER_CONFIG_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int ok;
    int entry_found;
    int changed;
    int handler_present;
    int handler_ready;
    int koreader_present;
    int other_reader_present;
    size_t entry_start;
    size_t entry_size;
    char stock_handler[128];
    char *output;
    size_t output_size;
    char error[128];
} handler_config_result;

int patch_handler_config(const char *input, size_t input_size,
                         const char *format, const char *handler_name,
                         int enable, handler_config_result *out);
void free_handler_config(handler_config_result *result);

#ifdef __cplusplus
}
#endif

#endif
````

## File: tools/check_hardfp_symbols.sh
````bash
#!/bin/sh
# Every #pragma weak symbol used by InkView must exist in the hardfp link stub,
# otherwise the hardfp binary either fails to link or misses optional entry points.
set -eu

cd "$(dirname "$0")/.."
fail=0
symbols=$(sed -n 's/^#pragma[[:space:]][[:space:]]*weak[[:space:]][[:space:]]*\([A-Za-z_][A-Za-z0-9_]*\).*/\1/p' inkview/*.c | sort -u)
for symbol in $symbols; do
    if ! grep -q "^STUB($symbol)\$" inkview/hardfp_stubs.c; then
        printf 'missing hardfp stub: %s\n' "$symbol" >&2
        fail=1
    fi
done

if [ "$fail" -ne 0 ]; then
    exit 1
fi
printf 'hardfp weak-symbol stubs are complete\n'
````

## File: .dockerignore
````
**
!tools/Dockerfile.hardfp
````

## File: LICENSE
````
MIT License

Copyright (c) 2026 Niklas Jülicher

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
````

## File: inkview/hardfp_stubs.c
````c
/* Link-only InkView stub for hard-float firmware. The real symbols are supplied
 * by /ebrmain/lib/libinkview.so on the reader. */
#define STUB(name) void name(void) {}

STUB(ClearScreen)
STUB(ClearTimer)
STUB(CloseApp)
STUB(CloseFont)
STUB(DimArea)
STUB(Dialog)
STUB(DrawApplicationCaption)
STUB(DrawBitmapRect)
STUB(DrawLine)
STUB(DrawPanel)
STUB(DrawRect)
STUB(DrawSymbol)
STUB(DrawTextRect)
STUB(FillArea)
STUB(FullUpdate)
STUB(GetCaptionHeight)
STUB(InitPanel)
STUB(InkViewMain)
STUB(IvGetScreenModeInversion)
STUB(IvSetAppCapability)
STUB(LoadBitmap)
STUB(LoadJPEG)
STUB(LoadPNGStretch)
STUB(LoadPNG8)
STUB(Message)
STUB(OpenFont)
STUB(PanelHeight)
STUB(ScreenHeight)
STUB(ScreenWidth)
STUB(SetClip)
STUB(SetWeakTimer)
STUB(SetApplicationCaptionHeight)
STUB(SetFont)
STUB(SetPanelType)
STUB(ShowHourglass)
STUB(StringWidth)
STUB(TextRectHeight)
STUB(HideHourglass)
STUB(currentLang)
STUB(iv_get_default_font)
STUB(iv_ipc_request)
````

## File: qt/qml/PanelDialog.qml
````
import QtQuick
import com.pocketbook.controls

/* Modal panel in the firmware look: title row with X, content as children.
 * Closes via X or a tap on the dimmed background. */
Item {
    id: dlg

    anchors.fill: parent
    visible: false
    z: 10

    property string title: ""
    default property alias content: contentSlot.data
    property alias footer: footerSlot.data
    signal dismissed()

    function dismiss() {
        if (!visible)
            return
        visible = false
        dismissed()
    }

    Rectangle {
        anchors.fill: parent
        color: GlobalValues.defaultTextColor
        opacity: 0.35

        MouseArea {
            anchors.fill: parent
            onClicked: dlg.dismiss()
        }
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(GlobalValues.defaultDialogWidth,
                        dlg.width - Global.dp(40))
        height: Math.min(
            Global.dp(96) + contentSlot.implicitHeight
            + (footerSlot.implicitHeight > 0
               ? Global.dp(12) + footerSlot.implicitHeight : 0),
            dlg.height - Global.dp(80))
        color: GlobalValues.defaultBackgroundColor
        border.width: GlobalValues.dialogBorderWidth
        border.color: GlobalValues.defaultTextColor

        MouseArea { anchors.fill: parent } // swallows taps inside the panel

        Item {
            id: titleBar

            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.topMargin: Global.dp(16)
            anchors.leftMargin: Global.dp(20)
            anchors.rightMargin: Global.dp(20)
            height: Global.dp(48)

            StyledText {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.right: closeBox.left
                styledFont: FontStyles.Heading4
                color: GlobalValues.defaultTextColor
                text: dlg.title
                elide: Text.ElideRight
            }

            Item {
                id: closeBox
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: Global.dp(48)
                height: Global.dp(48)

                StyledText {
                    anchors.centerIn: parent
                    styledFont: FontStyles.Heading4
                    color: GlobalValues.defaultTextColor
                    text: "X"
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: dlg.dismiss()
                }
            }
        }

        Flickable {
            anchors.top: titleBar.bottom
            anchors.topMargin: Global.dp(16)
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: footerSlot.top
            anchors.leftMargin: Global.dp(20)
            anchors.rightMargin: Global.dp(20)
            anchors.bottomMargin: footerSlot.implicitHeight > 0
                                  ? Global.dp(12) : 0
            contentHeight: contentSlot.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            Column {
                id: contentSlot
                width: parent.width
                spacing: Global.dp(12)
            }
        }

        Column {
            id: footerSlot

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: Global.dp(20)
            anchors.rightMargin: Global.dp(20)
            anchors.bottomMargin: Global.dp(16)
            spacing: Global.dp(12)
        }
    }
}
````

## File: qt/src/inkview_bridge.cpp
````cpp
#include "inkview_bridge.h"

#include <dlfcn.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <inkview.h>

namespace {

void *inkViewLibrary()
{
    static void *library = dlopen("libinkview.so", RTLD_LAZY | RTLD_LOCAL);
    return library;
}

} // namespace

ScreenSize openInkViewScreen()
{
    InitInkview(TASK_MAKEACTIVE);
    return {ScreenWidth(), ScreenHeight(), PanelHeight()};
}

QString inkViewFontFamily()
{
    const char *family = iv_get_default_font(FONT_FAMILY);
    return family != nullptr ? QString::fromUtf8(family) : QString();
}

QString inkViewLang()
{
    const char *lang = currentLang();
    return lang != nullptr ? QString::fromUtf8(lang) : QString();
}

void rebootPocketBook()
{
    iv_ipc_request(MSG_REBOOT, 1, nullptr, 0, 0);
}

bool isScreenInverted()
{
    using GetScreenModeInversion = bool (*)();
    static const GetScreenModeInversion getInversion = []() {
        void *lib = inkViewLibrary();
        return lib ? reinterpret_cast<GetScreenModeInversion>(
                         dlsym(lib, "IvGetScreenModeInversion"))
                   : nullptr;
    }();
    if (getInversion)
        return getInversion();

    static constexpr const char *kGlobalCfg = "/mnt/ext1/system/config/global.cfg";
    static bool hasCached = false;
    static bool cachedInverted = false;
    static time_t cachedMtime = 0;
    static off_t cachedSize = -1;

    struct stat st {};
    if (stat(kGlobalCfg, &st) != 0) {
        hasCached = false;
        cachedInverted = false;
        cachedMtime = 0;
        cachedSize = -1;
        return false;
    }
    if (hasCached && st.st_mtime == cachedMtime && st.st_size == cachedSize)
        return cachedInverted;

    iconfig *cfg = OpenConfig(kGlobalCfg, nullptr);
    if (!cfg)
        return cachedInverted;
    cachedInverted = ReadInt(cfg, "screen_mode_inverted", 0) != 0;
    CloseConfigNoSave(cfg);
    cachedMtime = st.st_mtime;
    cachedSize = st.st_size;
    hasCached = true;
    return cachedInverted;
}

void enableScreenInversion()
{
    using SetAppCapability = void (*)(int);
    static const SetAppCapability setCapability = []() {
        void *lib = inkViewLibrary();
        return lib ? reinterpret_cast<SetAppCapability>(
                         dlsym(lib, "IvSetAppCapability"))
                   : nullptr;
    }();
    if (setCapability)
        setCapability(1); // APP_CAPABILITY_SUPPORT_SCREEN_INVERSION
}
````

## File: src/app_icons.h
````c
#ifndef BEYONDSTATS_APP_ICONS_H
#define BEYONDSTATS_APP_ICONS_H

#ifdef __cplusplus
extern "C" {
#endif

/* Install the embedded PocketBook launcher icons and register/repair the
 * U_beyondstats entry in system/config/desktop/view.json. Shared by the Qt
 * entry point and the Qt-free InkView --prepare path (including hard-float
 * devices where the Qt binary never runs). Returns 0 on success/no-op. */
int bs_icons_install(const char *root);

#ifdef __cplusplus
}
#endif

#endif
````

## File: src/autostart.h
````c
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
````

## File: src/bs_validate.c
````c
#include "bs_validate.h"

#include "db_util.h"

#include <string.h>

int bs_valid_release_name(const char *value, size_t length)
{
    if (!value || length < 1 || length > 128)
        return 0;
    unsigned char first = (unsigned char)value[0];
    if (!((first >= 'A' && first <= 'Z') || (first >= 'a' && first <= 'z')
          || (first >= '0' && first <= '9')))
        return 0;
    for (size_t i = 0; i < length; ++i) {
        unsigned char c = (unsigned char)value[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
              || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return 0;
        if (c == '.' && i + 1 < length && value[i + 1] == '.')
            return 0;
    }
    return 1;
}

int bs_valid_zip_entry_name(const char *value, size_t length)
{
    if (!value || length < 1 || length > 511 || value[0] == '/')
        return 0;
    if (length >= 2 && value[1] == ':')
        return 0;
    size_t component = 0;
    for (size_t i = 0; i <= length; ++i) {
        char c = i < length ? value[i] : '/';
        unsigned char u = (unsigned char)c;
        if (i < length && (u < 0x20 || u == 0x7f || c == '\\'))
            return 0;
        if (c == '/') {
            if (component == 0 || (component == 2 && value[i - 2] == '.'
                                   && value[i - 1] == '.')
                || (component == 1 && value[i - 1] == '.')
                || (component == 8
                    && memcmp(value + i - component, "__MACOSX", 8) == 0)
                || (component >= 2 && value[i - component] == '.'
                    && value[i - component + 1] == '_')) {
                return 0;
            }
            component = 0;
        } else {
            ++component;
        }
    }
    return 1;
}

int bs_valid_cache_key(const char *value, size_t length)
{
    if (!value || length < 1 || length > 128)
        return 0;
    for (size_t i = 0; i < length; ++i) {
        unsigned char c = (unsigned char)value[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
              || (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return 0;
    }
    return 1;
}

int bs_parse_date_strict(const char *value, size_t length,
                         int *year, int *month, int *day)
{
    if (!value || length != 10 || value[4] != '-' || value[7] != '-')
        return 0;
    for (size_t i = 0; i < length; ++i) {
        if (i == 4 || i == 7)
            continue;
        if (value[i] < '0' || value[i] > '9')
            return 0;
    }
    int y = (value[0] - '0') * 1000 + (value[1] - '0') * 100
          + (value[2] - '0') * 10 + value[3] - '0';
    int m = (value[5] - '0') * 10 + value[6] - '0';
    int d = (value[8] - '0') * 10 + value[9] - '0';
    if (m < 1 || m > 12 || d < 1 || d > bs_days_in_month(y, m))
        return 0;
    if (year)
        *year = y;
    if (month)
        *month = m;
    if (day)
        *day = d;
    return 1;
}
````

## File: src/bs_validate.h
````c
#ifndef BS_VALIDATE_H
#define BS_VALIDATE_H

#include <stddef.h>

int bs_valid_release_name(const char *value, size_t length);
int bs_valid_zip_entry_name(const char *value, size_t length);
int bs_valid_cache_key(const char *value, size_t length);
int bs_parse_date_strict(const char *value, size_t length,
                         int *year, int *month, int *day);

#endif
````

## File: src/daemon.h
````c
#ifndef DAEMON_H
#define DAEMON_H

#ifndef EXPLORER_DB
#define EXPLORER_DB "/mnt/ext1/system/explorer-3/explorer-3.db"
#endif
#ifndef STATS_DIR
#define STATS_DIR "/mnt/ext1/system/beyondstats"
#endif
#define STATS_DB STATS_DIR "/beyondstats.db"
#ifndef PIDFILE
#define PIDFILE "/tmp/beyondstats.pid"
#endif
#ifndef LEGACY_PIDFILE
#define LEGACY_PIDFILE STATS_DIR "/beyondstats.pid"
#endif
#ifndef COVER_DIR
#define COVER_DIR "/mnt/ext1/system/cover_chache/hashed"
#endif
/* Our own cover cache, keyed by the same "<storageid><hex fast_hash>" string
 * that books.cover keeps -- so a cached image stays reachable after the
 * firmware forgets the book. */
#ifndef COVER_CACHE_DIR
#define COVER_CACHE_DIR STATS_DIR "/covers"
#endif

#ifdef __cplusplus
extern "C" {
#endif

int run_daemon(void);
int stop_daemon(void);
const char *stats_db_path(void);
const char *explorer_db_path(void);

#ifdef __cplusplus
}
#endif

#endif
````

## File: src/file_handler_config.c
````c
#include "file_handler_config.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *start;
    size_t length;
} slice;

static int slice_equal(slice value, const char *text)
{
    size_t length = strlen(text);
    return value.length == length && memcmp(value.start, text, length) == 0;
}

static int slice_equal_fold(slice value, const char *text)
{
    size_t length = strlen(text);
    size_t i;
    if (value.length != length)
        return 0;
    for (i = 0; i < length; ++i)
        if (tolower((unsigned char)value.start[i])
            != tolower((unsigned char)text[i]))
            return 0;
    return 1;
}

static int stock_reader(slice app)
{
    static const char prefix[] = "eink-reader";
    static const char suffix[] = ".app";
    size_t i;
    if (app.length < sizeof(prefix) - 1 + sizeof(suffix) - 1
        || memcmp(app.start, prefix, sizeof(prefix) - 1)
        || memcmp(app.start + app.length - sizeof(suffix) + 1,
                  suffix, sizeof(suffix) - 1))
        return 0;
    for (i = 0; i < app.length; ++i) {
        unsigned char c = (unsigned char)app.start[i];
        if (!isalnum(c) && c != '_' && c != '-' && c != '.')
            return 0;
    }
    return 1;
}

static void set_error(handler_config_result *out, const char *message)
{
    snprintf(out->error, sizeof(out->error), "%s", message);
}

void free_handler_config(handler_config_result *result)
{
    if (!result)
        return;
    free(result->output);
    memset(result, 0, sizeof(*result));
}

int patch_handler_config(const char *input, size_t input_size,
                         const char *format, const char *handler_name,
                         int enable, handler_config_result *out)
{
    if (!out)
        return -1;
    memset(out, 0, sizeof(*out));
    if (!input || !format || !*format || !handler_name || !*handler_name) {
        set_error(out, "Invalid arguments");
        return -1;
    }

    size_t handler_len = strlen(handler_name);
    size_t fmt_len = strlen(format);
    size_t output_cap = input_size + handler_len + 2;
    out->output = malloc(output_cap);
    if (!out->output) {
        set_error(out, "Out of memory");
        return -1;
    }
    memcpy(out->output, input, input_size);
    out->output[input_size] = '\0';
    out->output_size = input_size;

    int all_ready = 1;
    size_t line_start = 0;
    while (line_start < out->output_size) {
        char *buf = out->output;
        const char *newline = memchr(buf + line_start, '\n',
                                     out->output_size - line_start);
        size_t line_end = newline ? (size_t)(newline - buf) : out->output_size;
        size_t content_end = line_end;
        if (content_end > line_start && buf[content_end - 1] == '\r')
            --content_end;
        const char *line = buf + line_start;
        size_t line_length = content_end - line_start;
        const char *c1 = memchr(line, ':', line_length);
        if (c1 && (size_t)(c1 - line) == fmt_len
            && slice_equal_fold((slice){line, fmt_len}, format)) {
            if (!out->entry_found) {
                out->entry_found = 1;
                out->entry_start = line_start;
                out->entry_size = (newline ? line_end + 1 : line_end) - line_start;
            }
            const char *end = line + line_length;
            const char *c2 = memchr(c1 + 1, ':', (size_t)(end - c1 - 1));
            const char *c3 = c2 ? memchr(c2 + 1, ':', (size_t)(end - c2 - 1)) : NULL;
            const char *c4 = c3 ? memchr(c3 + 1, ':', (size_t)(end - c3 - 1)) : NULL;
            if (!c4) {
                set_error(out, "Malformed config entry");
                goto fail;
            }

            slice apps[64];
            size_t app_count = 0;
            const char *at = c3 + 1;
            int too_many = 0;
            while (at <= c4) {
                const char *comma = memchr(at, ',', (size_t)(c4 - at));
                const char *app_s = at;
                const char *app_e = comma ? comma : c4;
                while (app_s < app_e && (*app_s == ' ' || *app_s == '\t'))
                    ++app_s;
                while (app_e > app_s && (app_e[-1] == ' ' || app_e[-1] == '\t'))
                    --app_e;
                if (app_e > app_s) {
                    if (app_count == sizeof(apps) / sizeof(apps[0])) {
                        too_many = 1;
                        break;
                    }
                    apps[app_count++] = (slice){app_s, (size_t)(app_e - app_s)};
                }
                if (!comma)
                    break;
                at = comma + 1;
            }
            if (too_many) {
                set_error(out, "Too many handlers");
                goto fail;
            }

            size_t i, stock_index = app_count, handler_count = 0;
            int line_has_stock = 0;
            for (i = 0; i < app_count; ++i) {
                if (slice_equal(apps[i], handler_name)) {
                    out->handler_present = 1;
                    ++handler_count;
                }
                if (stock_index == app_count && stock_reader(apps[i])) {
                    stock_index = i;
                    line_has_stock = 1;
                    if (!*out->stock_handler) {
                        snprintf(out->stock_handler, sizeof(out->stock_handler),
                                 "%.*s", (int)apps[i].length, apps[i].start);
                    }
                }
            }
            for (i = 0; i < stock_index; ++i) {
                if (slice_equal(apps[i], handler_name))
                    continue;
                if (slice_equal_fold(apps[i], "koreader.app")
                    || slice_equal_fold(apps[i], "koreader"))
                    out->koreader_present = 1;
                else
                    out->other_reader_present = 1;
            }
            int line_ready = line_has_stock && handler_count == 1
                && stock_index > 0
                && slice_equal(apps[stock_index - 1], handler_name);
            all_ready = all_ready && line_ready;
            if (enable && !line_has_stock) {
                set_error(out, "No native reader found");
                goto fail;
            }

            char joined[4096];
            size_t joined_size = 0;
            for (i = 0; i < app_count; ++i) {
                if (slice_equal(apps[i], handler_name))
                    continue;
                if (enable && i == stock_index) {
                    if (joined_size)
                        joined[joined_size++] = ',';
                    if (joined_size + handler_len >= sizeof(joined)) {
                        set_error(out, "Handler entry is too long");
                        goto fail;
                    }
                    memcpy(joined + joined_size, handler_name, handler_len);
                    joined_size += handler_len;
                }
                if (joined_size)
                    joined[joined_size++] = ',';
                if (joined_size + apps[i].length >= sizeof(joined)) {
                    set_error(out, "Handler entry is too long");
                    goto fail;
                }
                memcpy(joined + joined_size, apps[i].start, apps[i].length);
                joined_size += apps[i].length;
            }
            if (!enable && handler_count > 0 && joined_size == 0) {
                set_error(out, "Cannot remove sole handler");
                goto fail;
            }

            size_t app_start = (size_t)(c3 + 1 - buf);
            size_t app_end = (size_t)(c4 - buf);
            size_t old_app_len = app_end - app_start;
            int line_changed = joined_size != old_app_len
                || memcmp(joined, buf + app_start, joined_size) != 0;
            if (line_changed) {
                out->changed = 1;
                size_t suffix = out->output_size - app_end;
                size_t new_size = app_start + joined_size + suffix;
                if (new_size + 1 > output_cap) {
                    size_t next_cap = new_size + handler_len + 64;
                    char *grown = realloc(out->output, next_cap);
                    if (!grown) {
                        set_error(out, "Out of memory");
                        goto fail;
                    }
                    out->output = grown;
                    output_cap = next_cap;
                }
                memmove(out->output + app_start + joined_size,
                        out->output + app_end, suffix);
                memcpy(out->output + app_start, joined, joined_size);
                out->output[new_size] = '\0';
                out->output_size = new_size;
                line_end = line_end - old_app_len + joined_size;
            }
        }
        if (!newline)
            break;
        line_start = line_end + 1;
    }

    if (!out->entry_found) {
        set_error(out, "No entry found");
        goto fail;
    }
    out->handler_ready = all_ready;
    out->ok = 1;
    return 0;

fail:
    free(out->output);
    out->output = NULL;
    out->output_size = 0;
    return -1;
}
````

## File: test/test_validate.c
````c
#include "bs_validate.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int release(const char *s)
{
    return bs_valid_release_name(s, strlen(s));
}

static int zip_entry(const char *s)
{
    return bs_valid_zip_entry_name(s, strlen(s));
}

static int cache_key(const char *s)
{
    return bs_valid_cache_key(s, strlen(s));
}

int main(void)
{
    assert(release("v1.3.2"));
    assert(release("3cace1e"));
    assert(release("A"));
    assert(!release(""));
    assert(!release("-v1"));
    assert(!release("_v1"));
    assert(!release(".hidden"));
    assert(!release("v1..2"));
    assert(!release("../escape"));
    assert(!release("a/b"));
    assert(!release("a b"));
    char long_name[160];
    memset(long_name, 'a', sizeof(long_name));
    long_name[129] = '\0';
    assert(!release(long_name));
    long_name[128] = '\0';
    assert(release(long_name));

    assert(zip_entry("OPS/content.opf"));
    assert(zip_entry("images/my cover.png"));
    assert(!zip_entry(""));
    assert(!zip_entry("/etc/passwd"));
    assert(!zip_entry("C:/windows"));
    assert(!zip_entry("../escape"));
    assert(!zip_entry("a//b"));
    assert(!zip_entry("a/./b"));
    assert(!zip_entry("a\\b"));
    assert(!zip_entry("__MACOSX/._cover.png"));
    assert(!zip_entry("comic/._001.jpg"));
    assert(!zip_entry("bad\x01name"));
    assert(!bs_valid_zip_entry_name("ab\0cd", 5));

    assert(cache_key("1aa"));
    assert(cache_key("dead_beef-01"));
    assert(!cache_key(""));
    assert(!cache_key("../escape"));
    assert(!cache_key("a/b"));
    assert(!cache_key("a b"));
    char long_key[140];
    memset(long_key, 'a', sizeof(long_key));
    long_key[129] = '\0';
    assert(!cache_key(long_key));
    long_key[128] = '\0';
    assert(cache_key(long_key));

    int y = 0, m = 0, d = 0;
    assert(bs_parse_date_strict("2024-02-29", 10, &y, &m, &d));
    assert(y == 2024 && m == 2 && d == 29);
    assert(!bs_parse_date_strict("2024-02-31", 10, NULL, NULL, NULL));
    assert(!bs_parse_date_strict("2023-02-29", 10, NULL, NULL, NULL));
    assert(!bs_parse_date_strict("2024-13-01", 10, NULL, NULL, NULL));
    assert(!bs_parse_date_strict("2024-1-01", 10, NULL, NULL, NULL));
    assert(!bs_parse_date_strict("2024-01-0a", 10, NULL, NULL, NULL));
    assert(!bs_parse_date_strict("2024-01-01x", 11, NULL, NULL, NULL));
    assert(!bs_parse_date_strict(NULL, 10, NULL, NULL, NULL));

    puts("all validation tests ok");
    return 0;
}
````

## File: qt/qml/CompletedTab.qml
````
import QtQuick
import com.pocketbook.controls
import "."

Item {
    id: tab

    property var books: []
    readonly property bool hasError: stats.lastError !== ""
    readonly property real sideMargin: GlobalValues.defaultViewSideMargin
    readonly property real gap: Global.dp(16)
    readonly property int columns: width >= Global.dp(600) ? 6
                                      : width >= Global.dp(430) ? 4 : 3
    readonly property real cellWidth:
        Math.max(1, (width - 2 * sideMargin - (columns - 1) * gap) / columns)
    readonly property real coverHeight: cellWidth * 1.42
    signal bookSelected(var book)

    function refresh() {
        var b = stats.completedBooks();
        if (stats.lastError === "")
            books = b;
    }

    function shortTitle(title) {
        var text = (title || "").trim();
        if (text === "")
            return "";
        var words = text.split(/\s+/);
        if (words.length <= 3)
            return text;
        return words.slice(0, 3).join(" ") + "…";
    }

    Component.onCompleted: if (visible) refresh()
    onVisibleChanged: if (visible) refresh()

    Connections {
        target: stats
        function onDataChanged() {
            if (tab.visible)
                tab.refresh();
        }
    }

    Column {
        visible: tab.hasError
        anchors.centerIn: parent
        width: parent.width - 2 * tab.sideMargin
        spacing: Global.dp(8)

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.Heading4
            color: GlobalValues.defaultTextColor
            wrapMode: Text.Wrap
            text: Tr.t("Statistiken konnten nicht geladen werden",
                       "Could not load statistics")
        }

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: stats.lastError
        }
    }

    Column {
        visible: !tab.hasError && tab.books.length === 0
        anchors.centerIn: parent
        width: parent.width - 2 * tab.sideMargin
        spacing: Global.dp(8)

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.Heading4
            color: GlobalValues.defaultTextColor
            wrapMode: Text.Wrap
            text: Tr.t("Noch keine Bücher beendet",
                       "No completed books yet")
        }

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: Tr.t("Markiere ein Buch in der Bibliothek als gelesen, um es hier zu sehen.",
                       "Mark a book as read in the library to see it here.")
        }
    }

    Flickable {
        id: scroller
        visible: !tab.hasError && tab.books.length > 0
        anchors.fill: parent
        contentWidth: width
        contentHeight: grid.height + Global.dp(32)
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Grid {
            id: grid
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.leftMargin: tab.sideMargin
            anchors.topMargin: Global.dp(18)
            width: parent.width - 2 * tab.sideMargin
            columns: tab.columns
            columnSpacing: tab.gap
            rowSpacing: Global.dp(22)

            Repeater {
                model: tab.books

                Item {
                    required property var modelData
                    width: tab.cellWidth
                    height: tab.coverHeight + Global.dp(54)

                    Item {
                        id: coverBox
                        width: parent.width
                        height: tab.coverHeight

                        Image {
                            id: coverImage
                            readonly property string coverUrl: modelData.coverUrl || ""
                            anchors.fill: parent
                            source: coverUrl !== ""
                                    ? (stats.inverted
                                       ? "image://inverted-cover/" + encodeURIComponent(coverUrl)
                                       : coverUrl)
                                    : ""
                            visible: coverUrl !== "" && status === Image.Ready
                            sourceSize: Qt.size(Math.ceil(width), Math.ceil(height))
                            fillMode: Image.PreserveAspectFit
                        }

                        Rectangle {
                            visible: !coverImage.visible
                            anchors.fill: parent
                            color: "transparent"
                            border.width: Global.dp(1)
                            border.color: GlobalValues.defaultBorderColor

                            StyledText {
                                anchors.centerIn: parent
                                styledFont: FontStyles.Heading2
                                color: GlobalValues.defaultDisabledTextColor
                                text: (modelData.title || "?").charAt(0)
                            }
                        }
                    }

                    StyledText {
                        anchors.top: coverBox.bottom
                        anchors.topMargin: Global.dp(6)
                        width: coverBox.width
                        styledFont: FontStyles.BodyXS
                        color: GlobalValues.defaultTextColor
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        text: tab.shortTitle(modelData.title)
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: tab.bookSelected(modelData)
                    }
                }
            }
        }
    }
}
````

## File: qt/src/installer.h
````c
#pragma once

#include <QString>

struct AutostartStatus {
    bool enabled = false;
    bool available = false;
    int thirdPartyReader = 0;
    QString message;
};

/* Registers the app's launcher icon on first run, so distribution stays a
 * single-file copy: the icon travels inside the binary as a Qt resource and is
 * written to the device plus wired into the launcher config on first launch. */
void ensureRegistered();

/* EPUB/FB2/CBZ proxy setup. All writes stay below /mnt/ext1 and preserve the
 * existing handler order; BeyondStats is placed directly before the stock
 * reader so another default reader remains untouched. */
AutostartStatus autostartStatus();
AutostartStatus setAutostartEnabled(bool enabled);
````

## File: qt/src/main.cpp
````cpp
#include <QByteArray>
#include <QFile>
#include <QFont>
#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickImageProvider>
#include <QQuickWindow>
#include <QString>
#include <QTimer>
#include <QUrl>

#include "inkview_bridge.h"
#include "installer.h"
#include "stats_bridge.h"

namespace {

constexpr const char *kPluginPath = "/ebrmain/plugins";
constexpr const char *kQmlPath = "/ebrmain/qml";
constexpr const char *kPlatformName = "pocketbook2";
constexpr const char *kSceneUrl = "qrc:/main.qml";

void selectPlatformPlugin()
{
    if (qEnvironmentVariableIsEmpty("QT_PLUGIN_PATH"))
        qputenv("QT_PLUGIN_PATH", QByteArray(kPluginPath));
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", QByteArray(kPlatformName));
}

class InvertedCoverProvider final : public QQuickImageProvider {
public:
    InvertedCoverProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

    QImage requestImage(const QString &id, QSize *size,
                        const QSize &requestedSize) override
    {
        if (id.isEmpty())
            return {};
        const QString url = QUrl::fromPercentEncoding(id.toUtf8());
        const QString localFile = QUrl(url).toLocalFile();
        if (localFile.isEmpty())
            return {};
        QImage image(localFile);
        if (image.isNull())
            return {};
        if (size)
            *size = image.size();
        if (requestedSize.width() > 0 && requestedSize.height() > 0) {
            image = image.scaled(requestedSize, Qt::KeepAspectRatio,
                                 Qt::SmoothTransformation);
        } else if (requestedSize.width() > 0) {
            image = image.scaledToWidth(requestedSize.width(),
                                        Qt::SmoothTransformation);
        } else if (requestedSize.height() > 0) {
            image = image.scaledToHeight(requestedSize.height(),
                                         Qt::SmoothTransformation);
        }
        image.invertPixels();
        return image;
    }
};

} // namespace

int main(int argc, char *argv[])
{
    selectPlatformPlugin();
    QCoreApplication::setSetuidAllowed(true);

    const ScreenSize screen = openInkViewScreen();
    enableScreenInversion();

    // Register the launcher icon, refreshing it if this build ships a new one.
    ensureRegistered();

    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);

    QGuiApplication app(argc, argv);

    const QString fontFamily = inkViewFontFamily();
    if (!fontFamily.isEmpty())
        QGuiApplication::setFont(QFont(fontFamily));

    StatsBridge stats;

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("inverted-cover"),
                            new InvertedCoverProvider);
    engine.addImportPath(QString::fromUtf8(kQmlPath));
    engine.rootContext()->setContextProperty(QStringLiteral("stats"), &stats);
    engine.rootContext()->setContextProperty(QStringLiteral("deviceLang"),
                                              inkViewLang());
    engine.rootContext()->setContextProperty(QStringLiteral("screenW"), screen.width);
    engine.rootContext()->setContextProperty(QStringLiteral("screenH"), screen.height);
    engine.rootContext()->setContextProperty(QStringLiteral("panelH"), screen.panelHeight);

    engine.load(QUrl(QString::fromUtf8(kSceneUrl)));
    if (engine.rootObjects().isEmpty())
        return 1;

    const QByteArray readyPath = qgetenv("BEYONDSTATS_READY_FILE");
    if (!readyPath.isEmpty()) {
        QFile ready(QString::fromUtf8(readyPath));
        if (ready.open(QIODevice::WriteOnly | QIODevice::Truncate))
            ready.close();
    }
    QTimer::singleShot(750, &stats, &StatsBridge::automaticUpdate);
    return app.exec();
}
````

## File: src/db_util.h
````c
#ifndef DB_UTIL_H
#define DB_UTIL_H

#include "bs_validate.h"

#include <sqlite3.h>
#include <string.h>

/* Shared, internal helpers for the read-only firmware database and ISO dates. */

static inline int bs_is_leap_year(int year)
{
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

static inline int bs_days_in_month(int year, int month)
{
    static const unsigned char days[] =
        {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12)
        return 0;
    return days[month - 1] + (month == 2 && bs_is_leap_year(year));
}

/* Parse a strict, calendar-valid YYYY-MM-DD date. */
static inline int bs_parse_date(const char *text, int *year, int *month,
                                int *day)
{
    if (!text)
        return 0;
    return bs_parse_date_strict(text, strlen(text), year, month, day);
}

/* Always open the firmware library briefly and read-only. */
static inline sqlite3 *bs_open_explorer(const char *path)
{
    sqlite3 *db = NULL;
    if (!path || !*path
        || sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK) {
        if (db)
            sqlite3_close(db);
        return NULL;
    }
    sqlite3_busy_timeout(db, 5000);
    return db;
}

#endif
````

## File: src/paths.c
````c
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
````

## File: test/fuzz/fuzz_smoke.c
````c
#include "bs_validate.h"
#include "file_handler_config.h"
#include "stats_model.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Deterministic smoke corpus for the fuzz-friendly validation, config, and
 * cover-parser entry points (EPUB OPF XML, FB2 XML/base64, RFC 1952 gzip, and
 * ZIP/CBZ archive validation). Exercises arbitrary and grammar-seeded bytes so
 * ASan/UBSan catches memory or parsing bugs on malformed inputs. */
static uint32_t state = 0x9e3779b9u;
static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

int main(void)
{
    unsigned char buffer[520];
    for (int iteration = 0; iteration < 50000; ++iteration) {
        size_t length = next_random() % sizeof(buffer);
        for (size_t i = 0; i < sizeof(buffer); ++i)
            buffer[i] = (unsigned char)next_random();
        const char *text = (const char *)buffer;
        int year = 0, month = 0, day = 0;
        volatile int sink = 0;
        sink += bs_valid_release_name(text, length);
        sink += bs_valid_zip_entry_name(text, length);
        sink += bs_valid_cache_key(text, length);
        sink += bs_parse_date_strict(text, length, &year, &month, &day);
        (void)sink;
    }

    static const char *const formats[] = {"epub", "fb2", "cbz"};
    for (int iteration = 0; iteration < 10000; ++iteration) {
        size_t length = next_random() % sizeof(buffer);
        for (size_t i = 0; i < length; ++i) {
            unsigned r = next_random() % 40;
            if (r == 0)
                buffer[i] = '\n';
            else if (r == 1)
                buffer[i] = ':';
            else if (r == 2)
                buffer[i] = ',';
            else if (r == 3)
                buffer[i] = '#';
            else if (r == 4)
                buffer[i] = '\0';
            else
                buffer[i] = (unsigned char)(32 + (next_random() % 95));
        }
        handler_config_result res;
        memset(&res, 0, sizeof(res));
        patch_handler_config((const char *)buffer, length,
                             formats[iteration % 3], "beyondstats-handler.app",
                             iteration & 1, &res);
        free_handler_config(&res);
    }

    /* Cover parser mutation smoke (AUD-106): mix raw random bytes with XML,
     * FB2 coverpage/binary, RFC 1952 gzip, and ZIP magic prefixes. */
    static const char *const seeds[] = {
        "<package><metadata><meta name=\"cover\" content=\"c1\"/></metadata>"
        "<manifest><item id=\"c1\" href=\"cover.jpg\" media-type=\"image/jpeg\"/></manifest>",
        "<FictionBook><description><title-info><coverpage>"
        "<image l:href=\"#c.png\"/></coverpage></title-info></description>"
        "<binary id=\"c.png\" content-type=\"image/png\">iVBORw0KGgo=</binary></FictionBook>",
        "\x1f\x8b\x08\x00\x00\x00\x00\x00\x00\x03",
        "PK\x03\x04\x14\x00\x00\x00\x08\x00"
    };
    for (int iteration = 0; iteration < 5000; ++iteration) {
        size_t length = next_random() % sizeof(buffer);
        if ((iteration & 3) != 0) {
            const char *seed = seeds[iteration % 4];
            size_t seed_len = (iteration % 4 == 2 || iteration % 4 == 3)
                                  ? 10u
                                  : strlen(seed);
            if (seed_len > sizeof(buffer))
                seed_len = sizeof(buffer);
            memcpy(buffer, seed, seed_len);
            if (length < seed_len)
                length = seed_len;
            for (size_t i = seed_len; i < length; ++i)
                buffer[i] = (unsigned char)next_random();
            /* Mutate 1..4 bytes inside the seeded prefix too. */
            unsigned flips = 1u + (next_random() % 4u);
            for (unsigned f = 0; f < flips && length > 0; ++f) {
                size_t pos = next_random() % length;
                buffer[pos] ^= (unsigned char)(1u + (next_random() % 255u));
            }
        } else {
            for (size_t i = 0; i < length; ++i)
                buffer[i] = (unsigned char)next_random();
        }
        bs_fuzz_cover_parsers(buffer, length);
    }

    puts("validation & cover-parser fuzz smoke ok");
    return 0;
}
````

## File: test/include/sys/inotify.h
````c
#ifndef BEYONDSTATS_TEST_INOTIFY_H
#define BEYONDSTATS_TEST_INOTIFY_H

#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>

#define IN_NONBLOCK 0x01
#define IN_CLOEXEC 0x02
#define IN_MODIFY 0x04
#define IN_CLOSE_WRITE 0x08
#define IN_CREATE 0x10
#define IN_MOVED_TO 0x20
#define IN_UNMOUNT 0x2000
#define IN_IGNORED 0x8000

struct inotify_event {
    int wd;
    uint32_t mask;
    uint32_t cookie;
    uint32_t len;
    char name[];
};

static int bs_inotify_write_fd = -1;

static inline int inotify_init1(int flags)
{
    int fds[2];
    if (pipe(fds) != 0)
        return -1;
    if (flags & IN_NONBLOCK) {
        int fl = fcntl(fds[0], F_GETFL, 0);
        if (fl >= 0)
            fcntl(fds[0], F_SETFL, fl | O_NONBLOCK);
        fl = fcntl(fds[1], F_GETFL, 0);
        if (fl >= 0)
            fcntl(fds[1], F_SETFL, fl | O_NONBLOCK);
    }
    if (flags & IN_CLOEXEC) {
        fcntl(fds[0], F_SETFD, FD_CLOEXEC);
        fcntl(fds[1], F_SETFD, FD_CLOEXEC);
    }
    if (bs_inotify_write_fd >= 0)
        close(bs_inotify_write_fd);
    bs_inotify_write_fd = fds[1];
    return fds[0];
}

static inline int inotify_add_watch(int fd, const char *path, unsigned int mask)
{
    (void)fd;
    (void)path;
    (void)mask;
    return 0;
}

#endif
````

## File: test/test_file_handler_config.c
````c
#include "file_handler_config.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static handler_config_result patch(const char *format, const char *config,
                                   int enable)
{
    handler_config_result out;
    patch_handler_config(config, strlen(config), format,
                         "beyondstats-handler.app", enable, &out);
    return out;
}

int main(void)
{
    const char *stock =
        "# user config\r\n"
        "pdf:@PDF_file:1:eink-reader_with_pdfium.app:ICON_PDF\r\n"
        "epub:@EPUB_file:1:eink-reader_with_blink.app,eink-reader_with_epub2.app:ICON_EPUB\r\n";
    const char *wanted =
        "# user config\r\n"
        "pdf:@PDF_file:1:eink-reader_with_pdfium.app:ICON_PDF\r\n"
        "epub:@EPUB_file:1:beyondstats-handler.app,eink-reader_with_blink.app,eink-reader_with_epub2.app:ICON_EPUB\r\n";

    handler_config_result enabled = patch("epub", stock, 1);
    assert(enabled.ok && enabled.changed && !enabled.handler_present);
    assert(strcmp(enabled.stock_handler, "eink-reader_with_blink.app") == 0);
    assert(enabled.output_size == strlen(wanted));
    assert(memcmp(enabled.output, wanted, enabled.output_size) == 0);

    handler_config_result repeated = patch("epub", enabled.output, 1);
    assert(repeated.ok && !repeated.changed && repeated.handler_present
           && repeated.handler_ready);
    handler_config_result disabled = patch("epub", enabled.output, 0);
    assert(disabled.ok && disabled.changed && disabled.handler_present);
    assert(disabled.output_size == strlen(stock));
    assert(memcmp(disabled.output, stock, disabled.output_size) == 0);
    free_handler_config(&enabled);
    free_handler_config(&repeated);
    free_handler_config(&disabled);

    const char *ko =
        "epub:@EPUB_file:1:KOReader.App,eink-reader.app:ICON_EPUB\n";
    handler_config_result koreader = patch("epub", ko, 1);
    assert(koreader.ok && koreader.koreader_present
           && !koreader.other_reader_present && koreader.changed);
    assert(strstr(koreader.output,
        "KOReader.App,beyondstats-handler.app,eink-reader.app"));
    free_handler_config(&koreader);

    handler_config_result foreign = patch("epub",
        "epub:@EPUB_file:1:plato.app,eink-reader.app:ICON_EPUB\n", 1);
    assert(foreign.ok && foreign.changed && !foreign.koreader_present
           && foreign.other_reader_present);
    assert(strstr(foreign.output, "plato.app,beyondstats-handler.app,eink-reader.app"));
    free_handler_config(&foreign);

    handler_config_result second = patch("epub",
        "epub:@EPUB_file:1:plato.app,beyondstats-handler.app,eink-reader.app:ICON_EPUB\n",
        0);
    assert(second.ok && second.handler_present && second.handler_ready);
    free_handler_config(&second);

    handler_config_result misplaced = patch("epub",
        "epub:@EPUB_file:1:beyondstats-handler.app,plato.app,eink-reader.app:ICON_EPUB\n",
        1);
    assert(misplaced.ok && misplaced.changed && !misplaced.handler_ready);
    assert(strstr(misplaced.output,
        "plato.app,beyondstats-handler.app,eink-reader.app"));
    free_handler_config(&misplaced);

    handler_config_result duplicate = patch("epub",
        "epub:@EPUB_file:1:beyondstats-handler.app,koreader.app,beyondstats-handler.app,eink-reader.app:ICON_EPUB\n",
        1);
    assert(duplicate.ok && duplicate.changed);
    assert(strstr(duplicate.output,
        "koreader.app,beyondstats-handler.app,eink-reader.app"));
    free_handler_config(&duplicate);

    handler_config_result later_koreader = patch("epub",
        "epub:@EPUB_file:1:eink-reader.app,koreader.app:ICON_EPUB\n", 0);
    assert(later_koreader.ok && !later_koreader.koreader_present
           && !later_koreader.other_reader_present);
    free_handler_config(&later_koreader);

    handler_config_result malformed = patch("epub",
        "epub:@EPUB_file:1:eink-reader.app\n", 1);
    assert(!malformed.ok && malformed.entry_found);
    free_handler_config(&malformed);
    handler_config_result missing = patch("epub",
        "pdf:@PDF_file:1:eink-reader.app:ICON_PDF\n", 1);
    assert(!missing.ok && !missing.entry_found);
    free_handler_config(&missing);

    handler_config_result uppercase = patch("epub",
        "EPUB:@EPUB_file:1:eink-reader.app:ICON_EPUB\n", 1);
    assert(uppercase.ok && uppercase.changed);
    free_handler_config(&uppercase);

    /* FB2 format support */
    const char *fb2_stock =
        "epub:@EPUB_file:1:eink-reader.app:ICON_EPUB\n"
        "fb2:@FB2_file:1:eink-reader.app:ICON_FB2\n";
    handler_config_result fb2_enabled = patch("fb2", fb2_stock, 1);
    assert(fb2_enabled.ok && fb2_enabled.changed);
    assert(strstr(fb2_enabled.output, "fb2:@FB2_file:1:beyondstats-handler.app,eink-reader.app:ICON_FB2"));
    /* epub line should be untouched */
    assert(strstr(fb2_enabled.output, "epub:@EPUB_file:1:eink-reader.app:ICON_EPUB"));
    free_handler_config(&fb2_enabled);

    handler_config_result fb2_missing = patch("fb2",
        "epub:@EPUB_file:1:eink-reader.app:ICON_EPUB\n", 1);
    assert(!fb2_missing.ok);
    free_handler_config(&fb2_missing);

    const char *cbz_stock =
        "cbz:@CBZ_file:1:eink-reader.app:ICON_CBZ\n";
    handler_config_result cbz_enabled = patch("cbz", cbz_stock, 1);
    assert(cbz_enabled.ok && cbz_enabled.changed);
    assert(strstr(cbz_enabled.output,
        "cbz:@CBZ_file:1:beyondstats-handler.app,eink-reader.app:ICON_CBZ"));
    free_handler_config(&cbz_enabled);

    /* Chain: patch epub then fb2 */
    handler_config_result chain1 = patch("epub", fb2_stock, 1);
    assert(chain1.ok && chain1.changed);
    handler_config_result chain2 = patch("fb2", chain1.output, 1);
    assert(chain2.ok && chain2.changed);
    assert(strstr(chain2.output, "epub:@EPUB_file:1:beyondstats-handler.app,eink-reader.app:ICON_EPUB"));
    assert(strstr(chain2.output, "fb2:@FB2_file:1:beyondstats-handler.app,eink-reader.app:ICON_FB2"));
    free_handler_config(&chain1);
    free_handler_config(&chain2);

    /* NULL input guard & output freed on error */
    {
        handler_config_result null_in;
        assert(patch_handler_config(NULL, 0, "epub", "beyondstats-handler.app",
                                    1, &null_in) == -1);
        assert(!null_in.ok && null_in.output == NULL);
    }

    /* 64-handler boundary: 64 handlers must succeed, 65 must fail */
    {
        char line64[2048];
        char line65[2048];
        size_t pos = (size_t)snprintf(line64, sizeof(line64), "epub:@EPUB:1:");
        for (int i = 0; i < 63; ++i)
            pos += (size_t)snprintf(line64 + pos, sizeof(line64) - pos, "h%d.app,", i);
        snprintf(line64 + pos, sizeof(line64) - pos, "eink-reader.app:ICON_EPUB\n");

        handler_config_result r64 = patch("epub", line64, 1);
        assert(r64.ok && r64.changed);
        assert(strstr(r64.output, "beyondstats-handler.app,eink-reader.app"));
        free_handler_config(&r64);

        pos = (size_t)snprintf(line65, sizeof(line65), "epub:@EPUB:1:");
        for (int i = 0; i < 64; ++i)
            pos += (size_t)snprintf(line65 + pos, sizeof(line65) - pos, "h%d.app,", i);
        snprintf(line65 + pos, sizeof(line65) - pos, "eink-reader.app:ICON_EPUB\n");

        handler_config_result r65 = patch("epub", line65, 1);
        assert(!r65.ok && r65.output == NULL);
        free_handler_config(&r65);
    }

    /* Spaces/tabs around commas are trimmed cleanly */
    {
        const char *spaced =
            "epub:@EPUB_file:1: koreader.app , eink-reader.app :ICON_EPUB\n";
        handler_config_result r = patch("epub", spaced, 1);
        assert(r.ok && r.koreader_present && r.changed);
        assert(strstr(r.output, "koreader.app,beyondstats-handler.app,eink-reader.app"));
        free_handler_config(&r);
    }

    /* handler_ready requires a stock handler, and sole handler cannot be removed */
    {
        const char *sole =
            "epub:@EPUB_file:1:beyondstats-handler.app:ICON_EPUB\n";
        handler_config_result r = patch("epub", sole, 0);
        assert(!r.ok && !r.handler_ready && r.output == NULL);
        free_handler_config(&r);
    }

    /* Duplicate format lines are all patched on enable and all cleaned on disable */
    {
        const char *dup_lines =
            "epub:@EPUB_file:1:eink-reader.app:ICON_EPUB\n"
            "fb2:@FB2_file:1:eink-reader.app:ICON_FB2\n"
            "epub:@EPUB_file:1:koreader.app,eink-reader.app:ICON_EPUB\n";
        handler_config_result en = patch("epub", dup_lines, 1);
        assert(en.ok && en.changed && en.koreader_present);
        assert(strstr(en.output, "epub:@EPUB_file:1:beyondstats-handler.app,eink-reader.app:ICON_EPUB\n"));
        assert(strstr(en.output, "epub:@EPUB_file:1:koreader.app,beyondstats-handler.app,eink-reader.app:ICON_EPUB\n"));

        handler_config_result chk = patch("epub", en.output, 1);
        assert(chk.ok && !chk.changed && chk.handler_ready);

        handler_config_result dis = patch("epub", en.output, 0);
        assert(dis.ok && dis.changed);
        assert(strstr(dis.output, "beyondstats-handler.app") == NULL);
        assert(strcmp(dis.output, dup_lines) == 0);
        free_handler_config(&en);
        free_handler_config(&chk);
        free_handler_config(&dis);
    }

    puts("all file-handler config tests ok");
    return 0;
}
````

## File: tools/Dockerfile.hardfp
````
FROM debian:bookworm-slim@sha256:8fc23199a66929a35c183c2592c022cd5a99f07fd512fc0e1b9cee4b7329fe2c

RUN apt-get update \
    && apt-get install -y --no-install-recommends gcc-arm-linux-gnueabihf \
       libc6-dev-armhf-cross zlib1g-dev \
    && rm -rf /var/lib/apt/lists/*
````

## File: tools/make_icon.py
````python
#!/usr/bin/env python3
"""Generates the PocketBook launcher icons (8-bit BMP) for BeyondStats.
The mark combines an open book (reading) with three rising bars (statistics).
The plain variant is black on white; the _f variant is the firmware's focused
style, a filled black disc with the glyph knocked out -- a disc, not the full
canvas, so it matches the round highlight the stock apps use.

With a second argument this also emits the C header used by the Qt-free
InkView icon installer, keeping both frontends and the embedded bytes in sync.
"""
import os
import sys
from PIL import Image, ImageDraw

W, H = 106, 128
SS = 4  # supersampling for smooth edges

CX, CY = W // 2, H // 2
RADIUS = 51                     # focus disc: full canvas width, minus a hair


def draw_icon(focused):
    """focused=False: black glyph on white. focused=True: white glyph on a
    black disc, canvas corners left white."""
    im = Image.new("L", (W * SS, H * SS), 255)
    d = ImageDraw.Draw(im)
    s = SS
    fg = 0
    cut = 255

    if focused:
        d.ellipse([(CX - RADIUS) * s, (CY - RADIUS) * s,
                   (CX + RADIUS) * s, (CY + RADIUS) * s], fill=0)
        fg = 255
        cut = 0

    def points(coords):
        return [(int(x * s), int(y * s)) for x, y in coords]

    # Rising bars above the pages. Rounded tops keep the silhouette soft at
    # the reader's low launcher resolution.
    bar_w = 12
    gap = 5
    heights = [16, 25, 34]
    base_y = 62
    xs = CX - (3 * bar_w + 2 * gap) // 2
    for index, height in enumerate(heights):
        x = xs + index * (bar_w + gap)
        d.rounded_rectangle(
            [x * s, (base_y - height) * s,
             (x + bar_w - 1) * s, base_y * s],
            radius=3 * s, fill=fg)

    # Solid open book; the two cuts suggest page edges without thin outline
    # strokes that disappear on a 106 px e-ink launcher.
    left = points([(15, 69), (51, 79), (51, 106), (15, 92)])
    right = points([(91, 69), (55, 79), (55, 106), (91, 92)])
    d.polygon(left, fill=fg)
    d.polygon(right, fill=fg)
    spine = [(CX - 2, 77), (CX + 2, 77), (CX + 2, 108), (CX - 2, 108)]
    d.polygon(points(spine), fill=cut)
    for offset in (82, 91):
        d.line(points([(22, offset), (45, offset + 7)]),
               fill=cut, width=2 * s)
        d.line(points([(84, offset), (61, offset + 7)]),
               fill=cut, width=2 * s)

    im = im.resize((W, H), Image.LANCZOS)
    return im.convert("P", palette=Image.ADAPTIVE, colors=16)


def emit_header(bmp_dir, header_path):
    with open(os.path.join(bmp_dir, "beyondstats.bmp"), "rb") as f:
        normal = f.read()
    with open(os.path.join(bmp_dir, "beyondstats_f.bmp"), "rb") as f:
        focused = f.read()

    def array(name, data):
        rows = []
        for offset in range(0, len(data), 16):
            rows.append("    " + ", ".join(
                "0x%02x" % b for b in data[offset:offset + 16]))
        return ("static const unsigned char %s[] = {\n%s\n};\n"
                % (name, ",\n".join(rows)))

    with open(header_path, "w", newline="\n") as f:
        f.write("/* Generated by tools/make_icon.py -- do not edit by hand. */\n")
        f.write("#ifndef BEYONDSTATS_APP_ICONS_DATA_H\n")
        f.write("#define BEYONDSTATS_APP_ICONS_DATA_H\n\n")
        f.write(array("bs_icon_normal_bmp", normal))
        f.write("\n")
        f.write(array("bs_icon_focused_bmp", focused))
        f.write("\n#endif\n")


def main(outdir, header_path=None):
    os.makedirs(outdir, exist_ok=True)
    draw_icon(focused=False).save(os.path.join(outdir, "beyondstats.bmp"))
    draw_icon(focused=True).save(os.path.join(outdir, "beyondstats_f.bmp"))
    if header_path:
        emit_header(outdir, header_path)
        print("written:", header_path)
    print("written:", outdir)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else ".",
         sys.argv[2] if len(sys.argv) > 2 else None)
````

## File: docs/KOREADER.md
````markdown
# Experimental KOReader support

Coexistence support shipped in v1.3.1. Future phases are tracked below.

## Implemented

The current change only covers coexistence with KOReader's PocketBook file
associations:

- A user `system/config/extensions.cfg` is treated as a partial override. For
  EPUB, FB2 and CBZ, BeyondStats uses the user entry when present and otherwise
  inherits the firmware entry from `/ebrmain/config/extensions.cfg`.
- Existing comments, unrelated entries and reader order are preserved. The
  original user configuration is backed up before it is changed.
- `beyondstats-handler.app` is placed immediately before the first stock
  `eink-reader*.app`. A preceding KOReader or other third-party reader therefore
  remains the default.
- When selected through "Open with", the handler only searches entries after
  itself before falling back to the stock reader. This avoids opening KOReader
  again through the BeyondStats entry.
- Autostart status and both UIs describe this mixed-reader setup instead of
  disabling the setting whenever KOReader is present.
- Malformed user entries fail visibly instead of silently falling back to the
  firmware configuration.

Automated coverage includes KOReader marker-only files (including the reported
`#koreader\n#beyondstats` file without a trailing newline), partial overrides,
real KOReader associations, third-party readers, repeated preparation,
disabling, malformed entries, and live execution of the generated handler
against mock readers. `make test` runs these host checks; build the Qt, InkView
soft-float/hard-float, and package targets locally. The device checks below
are still outstanding.

## Not implemented

- No read-only import from KOReader's `statistics.sqlite3`.
- No import consent, settings switch, combined statistics, or removal of an
  imported BeyondStats copy.
- No daemon pause/resume based on `/tmp/koreader.pid`.
- No live KOReader progress, close, or completion bridge/plugin.
- No writes to KOReader data or PocketBook's `explorer-3.db` are planned.

## Risks and required device testing

This has not yet been validated on a PocketBook Era Lite. Do not advertise or
release it until these checks pass:

1. Install KOReader before and after BeyondStats.
2. Change KOReader file associations after both installation orders.
3. Confirm that a normal tap opens the configured default reader.
4. Confirm that "Open with -> BeyondStats" opens the stock reader and tracks
   it without looping back to KOReader.
5. Check restart caching, display names, and G-sensor rotation.

KOReader may rewrite the user `extensions.cfg` when its associations change and
remove the BeyondStats hook. The intended recovery is that the next BeyondStats
launch repairs only its own entry; this still needs the device test.
Also, when KOReader precedes the handler, a normal tap starts KOReader directly,
so the BeyondStats handler and daemon do not run for that opening.

## Later phases

Only after the coexistence behavior is proven on-device should historical
statistics be imported read-only from
`/mnt/ext1/applications/koreader/settings/statistics.sqlite3`. Existing signals
such as `/tmp/.current` should be reused where sufficient. An optional KOReader
plugin is only justified for live progress, close, and completion events that
cannot be obtained safely otherwise; it must never modify `explorer-3.db`.
````

## File: packaging/BeyondStats.app
````
#!/bin/sh
set -eu

root=${BEYONDSTATS_INSTALL_ROOT:-/mnt/ext1}
base="$root/applications/beyondstats"
abi=${BEYONDSTATS_ABI:-auto}
loader_root=${BEYONDSTATS_LOADER_ROOT:-/}
stats_dir="$root/system/beyondstats"

# One-time upgrade from the former BetterStats name. Keep reading history and
# cover cache: move the old data directory, then rename its database files as
# one coupled SQLite group (never attach legacy -wal/-shm onto an existing DB).
legacy_dir="$root/system/pbreadstats"
move_file_safe() {
    src=$1
    dst=$2
    if mv "$src" "$dst" 2>/dev/null; then
        return 0
    fi
    if cp "$src" "$dst" 2>/dev/null; then
        if command -v cmp >/dev/null 2>&1; then
            if ! cmp -s "$src" "$dst"; then
                rm -f "$dst"
                echo "BeyondStats: migration copy verification failed: $src" >&2
                return 1
            fi
        fi
        rm -f "$src" 2>/dev/null || :
        return 0
    fi
    echo "BeyondStats: could not migrate $src to $dst" >&2
    return 1
}

if [ -d "$legacy_dir" ] && [ ! -e "$stats_dir" ]; then
    mv "$legacy_dir" "$stats_dir" 2>/dev/null \
        || echo "BeyondStats: could not move $legacy_dir to $stats_dir" >&2
fi
# Recover when the destination already exists (for example after an interrupted
# first launch), or when moving the directory was not possible. Never overwrite
# an existing BeyondStats database or attach stale WAL/SHM sidecars to it.
if [ -d "$legacy_dir" ] && [ -d "$stats_dir" ]; then
    if [ -f "$legacy_dir/betterstats.db" ] && [ ! -e "$stats_dir/beyondstats.db" ]; then
        if move_file_safe "$legacy_dir/betterstats.db" "$stats_dir/beyondstats.db"; then
            for suffix in "-wal" "-shm"; do
                old_file="$legacy_dir/betterstats.db$suffix"
                new_file="$stats_dir/beyondstats.db$suffix"
                if [ -f "$old_file" ] && [ ! -e "$new_file" ]; then
                    move_file_safe "$old_file" "$new_file" || :
                fi
            done
        fi
    fi
    if [ -d "$legacy_dir/covers" ] && [ ! -e "$stats_dir/covers" ]; then
        mv "$legacy_dir/covers" "$stats_dir/covers" 2>/dev/null \
            || echo "BeyondStats: could not migrate legacy cover cache" >&2
    fi
fi
if [ -d "$stats_dir" ] && [ -f "$stats_dir/betterstats.db" ] && [ ! -e "$stats_dir/beyondstats.db" ]; then
    if move_file_safe "$stats_dir/betterstats.db" "$stats_dir/beyondstats.db"; then
        for suffix in "-wal" "-shm"; do
            legacy_db="$stats_dir/betterstats.db$suffix"
            if [ -f "$legacy_db" ] && [ ! -e "$stats_dir/beyondstats.db$suffix" ]; then
                move_file_safe "$legacy_db" "$stats_dir/beyondstats.db$suffix" || :
            fi
        done
    fi
fi

version=
if [ -f "$base/current" ]; then
    version=$(sed -n '1p' "$base/current" 2>/dev/null | tr -d '\r') || version=
fi

case "$version" in
    [A-Za-z0-9]*)
        case "$version" in
            *[!A-Za-z0-9._-]*|*..*) version= ;;
        esac
        ;;
    *)
        version=
        ;;
esac

if [ -z "$version" ]; then
    echo "BeyondStats: invalid or missing release pointer" >&2
    exit 1
fi

release="$base/releases/$version"
if [ ! -d "$release" ]; then
    echo "BeyondStats: release directory not found: $version" >&2
    exit 1
fi

if [ "$abi" = "auto" ]; then
    if [ "$loader_root" = "/" ]; then
        loader_path="/lib/ld-linux-armhf.so.3"
    else
        loader_path="${loader_root%/}/lib/ld-linux-armhf.so.3"
    fi
    if [ -e "$loader_path" ]; then
        abi=hardfp
    else
        abi=softfp
    fi
fi

case "$abi" in
    hardfp|softfp) ;;
    *)
        echo "BeyondStats: unsupported ABI: $abi" >&2
        exit 1
        ;;
esac

inkview_bin="$release/beyondstats-inkview-$abi"
qt_bin="$release/beyondstats-qt-softfp"

case "${1:-}" in
    --daemon|--prepare)
        exec "$inkview_bin" "$@"
        ;;
esac

# Rotate app.log at 256 KiB before starting UI / background daemon.
log_file="$stats_dir/app.log"
if [ -f "$log_file" ]; then
    log_size=$(wc -c < "$log_file" 2>/dev/null | tr -d '[:space:]') || log_size=0
    case "$log_size" in
        ''|*[!0-9]*) log_size=0 ;;
    esac
    if [ "$log_size" -ge 262144 ]; then
        mv -f "$log_file" "$log_file.old" 2>/dev/null || :
    fi
fi

"$inkview_bin" --daemon </dev/null >/dev/null 2>&1 &
if "$inkview_bin" --prepare >/dev/null 2>&1; then
    export BEYONDSTATS_PREPARED=1
fi

if [ "$abi" = "hardfp" ]; then
    exec "$inkview_bin" "$@"
fi

if [ -f "$qt_bin" ] && [ -x "$qt_bin" ]; then
    # Crash-loop guard: two Qt starts that never reach the ready marker within
    # five minutes send the next launch straight to InkView. A successful Qt
    # start clears the counter, and the five-minute window lets it retry later.
    guard_file="$stats_dir/qt-not-ready"
    now=${BEYONDSTATS_NOW:-$(date +%s 2>/dev/null || printf '0')}
    failures=0
    last_failure=0
    if [ -f "$guard_file" ]; then
        read -r failures last_failure < "$guard_file" 2>/dev/null || {
            failures=0
            last_failure=0
        }
    fi
    case "$now" in ''|*[!0-9]*) now=0 ;; esac
    case "$failures" in ''|*[!0-9]*) failures=0 ;; esac
    case "$last_failure" in ''|*[!0-9]*) last_failure=0 ;; esac
    skip_qt=0
    if [ "$failures" -ge 2 ] && [ "$now" -gt 0 ] && [ "$last_failure" -gt 0 ] \
        && [ "$now" -ge "$last_failure" ] \
        && [ $((now - last_failure)) -le 300 ]; then
        skip_qt=1
    fi

    if [ "$skip_qt" -eq 1 ]; then
        exec "$inkview_bin" "$@"
    fi

    ready_dir=$(mktemp -d "${TMPDIR:-/tmp}/beyondstats-ready.XXXXXX" 2>/dev/null) || {
        ready_dir="${TMPDIR:-/tmp}/beyondstats-ready.$$"
        mkdir -p "$ready_dir"
    }
    ready_file="$ready_dir/ready"
    rm -f "$ready_file"
    trap 'rm -rf "$ready_dir"' EXIT HUP INT TERM

    qt_status=0
    BEYONDSTATS_READY_FILE="$ready_file" "$qt_bin" "$@" || qt_status=$?
    if [ -e "$ready_file" ]; then
        rm -f "$guard_file"
        rm -rf "$ready_dir"
        trap - EXIT HUP INT TERM
        exit "$qt_status"
    fi
    if [ "$now" -gt 0 ] && [ "$last_failure" -gt 0 ] \
        && [ "$now" -ge "$last_failure" ] \
        && [ $((now - last_failure)) -le 300 ]; then
        failures=$((failures + 1))
    else
        failures=1
    fi
    mkdir -p "$stats_dir" 2>/dev/null || :
    (printf '%s %s\n' "$failures" "$now" > "$guard_file") 2>/dev/null || :
    rm -rf "$ready_dir"
    trap - EXIT HUP INT TERM
fi

exec "$inkview_bin" "$@"
````

## File: packaging/INSTALL.txt
````
BeyondStats - Installation

1. Extract the ZIP.
2. Copy "BeyondStats.app", the "beyondstats" folder and the "icons"
   folder into the existing "applications" folder on your reader.
3. Eject the reader and open BeyondStats once.

On first launch automatic tracking is set up, and both Qt and InkView
register the custom launcher icon. If the desktop still shows a cached
generic icon, restart the reader once. No immediate reboot is needed after
installing or enabling Autostart.
If automatic tracking interferes with G-sensor rotation,
turn Autostart off in Settings and open BeyondStats once
after each reboot to start tracking manually. Restart the
reader when prompted after turning Autostart off.
When Wi-Fi is available, BeyondStats checks GitHub for newer releases
and shows a notification popup; install future updates manually via USB.
````

## File: qt/qml/CalendarTab.qml
````
import QtQuick
import com.pocketbook.controls
import "."

Item {
    id: tab

    property int year: new Date().getFullYear()
    property int month: new Date().getMonth() + 1
    property var m: ({ ndays: 30, firstWeekday: 0, days: [] })
    property int thisYear: new Date().getFullYear()
    property int thisMonth: new Date().getMonth() + 1
    readonly property bool canGoBack: year > 1970 || (year === 1970 && month > 1)
    readonly property bool canAdvance: year < thisYear
                                       || (year === thisYear
                                           && month < thisMonth)
    readonly property bool hasError: stats.lastError !== ""

    readonly property var monthNames: Tr.monthsFull

    signal daySelected(int year, int month, int day, string title, var entry)

    function refresh() {
        var now = new Date();
        thisYear = now.getFullYear();
        thisMonth = now.getMonth() + 1;
        var data = stats.month(year, month);
        if (data && typeof data === "object" && (data.ndays || 0) > 0)
            m = data;
    }

    function shiftMonth(delta) {
        if (delta > 0 && !canAdvance)
            return;
        if (delta < 0 && !canGoBack)
            return;
        var mo = month + delta;
        var y = year;
        if (mo < 1) { mo = 12; y--; }
        if (mo > 12) { mo = 1; y++; }
        if (y < 1970)
            return;
        month = mo;
        year = y;
        refresh();
    }

    Component.onCompleted: if (visible) refresh()
    onVisibleChanged: if (visible) refresh()

    Connections {
        target: stats
        function onDataChanged() {
            if (tab.visible)
                tab.refresh();
        }
    }

    readonly property int rows: Math.max(
        1, Math.ceil(((m.firstWeekday || 0) + (m.ndays || 0)) / 7))
    readonly property real sideMargin: GlobalValues.defaultViewSideMargin

    // Month row with large paging zones
    Item {
        id: monthRow

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: GlobalValues.defaultListItemHeight

        StyledText {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: tab.sideMargin
            styledFont: FontStyles.Heading3
            color: GlobalValues.defaultTextColor
            opacity: tab.canGoBack ? 1.0 : 0.3
            text: "‹"
        }

        StyledText {
            anchors.centerIn: parent
            styledFont: FontStyles.Heading4
            color: GlobalValues.defaultTextColor
            text: tab.monthNames[tab.month - 1] + " " + tab.year
        }

        StyledText {
            anchors.verticalCenter: parent.verticalCenter
            anchors.right: parent.right
            anchors.rightMargin: tab.sideMargin
            styledFont: FontStyles.Heading3
            color: GlobalValues.defaultTextColor
            opacity: tab.canAdvance ? 1.0 : 0.3
            text: "›"
        }

        MouseArea {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: parent.width / 3
            enabled: tab.canGoBack
            onClicked: tab.shiftMonth(-1)
        }

        MouseArea {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: parent.width / 3
            enabled: tab.canAdvance
            onClicked: tab.shiftMonth(1)
        }
    }

    Column {
        visible: tab.hasError
        anchors.centerIn: parent
        width: parent.width - 2 * tab.sideMargin
        spacing: Global.dp(8)

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.Heading4
            color: GlobalValues.defaultTextColor
            wrapMode: Text.Wrap
            text: Tr.t("Statistiken konnten nicht geladen werden",
                       "Could not load statistics")
        }

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: stats.lastError
        }
    }

    // Weekday headers
    Row {
        id: weekdayRow
        visible: !tab.hasError

        anchors.top: monthRow.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin
        height: Global.dp(30)

        Repeater {
            model: Tr.weekdaysShort

            Item {
                required property string modelData
                width: parent.width / 7
                height: parent.height

                StyledText {
                    anchors.centerIn: parent
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultDisabledTextColor
                    text: modelData
                }
            }
        }
    }

    function fmtHM(secs) { return Tr.fmtHM(secs); }

    function openDay(day, entry) {
        var dateLabel = Tr.de
            ? (day + ". " + monthNames[month - 1])
            : (monthNames[month - 1] + " " + day);
        daySelected(year, month, day, dateLabel + "  ·  " + fmtHM(entry.secs), entry);
    }

    // Grid: the cover of the most-read book per reading day
    Item {
        id: grid
        visible: !tab.hasError

        anchors.top: weekdayRow.bottom
        anchors.topMargin: Global.dp(6)
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Global.dp(16)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin

        readonly property real cw: width / 7
        readonly property real ch: height / tab.rows

        Repeater {
            model: tab.m.ndays

            Rectangle {
                id: cell

                required property int index

                readonly property int day: index + 1
                readonly property int cellIdx: tab.m.firstWeekday + index
                readonly property var entry: (tab.m.days || [])[index]
                                             || ({ secs: 0, books: [] })
                readonly property var topBook: (entry.books || [])[0] || null

                x: (cellIdx % 7) * grid.cw
                y: Math.floor(cellIdx / 7) * grid.ch
                width: grid.cw
                height: grid.ch
                color: "transparent"
                border.width: 1
                border.color: GlobalValues.defaultBorderColor

                StyledText {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.margins: Global.dp(5)
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultTextColor
                    text: cell.day
                }

                // Cover: full cell height, out to the right edge; the left
                // keeps room for the day number.
                Item {
                    id: coverBox

                    visible: cell.topBook !== null
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    anchors.right: parent.right
                    anchors.margins: Global.dp(3)
                    anchors.leftMargin: 0
                    width: grid.cw - Global.dp(30)

                    Image {
                        id: coverImg
                        readonly property string coverUrl:
                            cell.topBook ? (cell.topBook.coverUrl || "") : ""
                        anchors.fill: parent
                        source: coverUrl !== ""
                                ? (stats.inverted
                                   ? "image://inverted-cover/" + encodeURIComponent(coverUrl)
                                   : coverUrl)
                                : ""
                        visible: coverUrl !== "" && status === Image.Ready
                        fillMode: Image.PreserveAspectFit
                        horizontalAlignment: Image.AlignRight
                    }

                    Rectangle {
                        visible: !coverImg.visible
                        anchors.fill: parent
                        color: "transparent"
                        border.width: 1
                        border.color: GlobalValues.defaultBorderColor

                        StyledText {
                            anchors.centerIn: parent
                            styledFont: FontStyles.BodyLBold
                            color: GlobalValues.defaultDisabledTextColor
                            text: cell.topBook
                                  ? (cell.topBook.title || "?").charAt(0) : ""
                        }
                    }

                    // "+n" when several books on that day
                    Rectangle {
                        visible: (cell.entry.books || []).length > 1
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.margins: -Global.dp(4)
                        width: Global.dp(26)
                        height: Global.dp(26)
                        radius: width / 2
                        color: GlobalValues.defaultTextColor

                        StyledText {
                            anchors.centerIn: parent
                            styledFont: FontStyles.BodyXS
                            color: GlobalValues.defaultBackgroundColor
                            text: "+" + ((cell.entry.books || []).length - 1)
                        }
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: (cell.entry.secs || 0) > 0
                    onClicked: tab.openDay(cell.day, cell.entry)
                }
            }
        }
    }
}
````

## File: qt/qml/StreakTab.qml
````
import QtQuick
import com.pocketbook.controls
import "."

Item {
    id: tab

    property var yr: ({
        heat: [], startWeekday: 0, ndays: 365, daysRead: 0,
        currentStreak: 0, bestStreak: 0, bestStreakStart: "",
        monthDaysRead: 0, monthSecs: 0, monthHours: 0,
        yearSecs: 0, yearHours: 0, booksFinished: 0,
        longestStreak: 0, longestStreakStart: ""
    })
    property int yearNum: new Date().getFullYear()
    property int monthNum: new Date().getMonth() + 1
    property int dayNum: new Date().getDate()
    property int hoveredDayIndex: -1
    property int selectedDayIndex: -1
    readonly property int activeDayIndex: hoveredDayIndex >= 0
                                          ? hoveredDayIndex : selectedDayIndex
    property bool hasAutoScrolled: false
    readonly property bool hasError: stats.lastError !== ""
    readonly property real sideMargin: GlobalValues.defaultViewSideMargin

    function fmtHours(hours) {
        var v = Number(hours);
        if (!isFinite(v) || v <= 0)
            return "0";
        return v.toFixed(1);
    }

    function parseIsoDate(iso) {
        if (!iso || iso.length !== 10)
            return null;
        var y = parseInt(iso.substring(0, 4), 10);
        var m = parseInt(iso.substring(5, 7), 10);
        var d = parseInt(iso.substring(8, 10), 10);
        if (!isFinite(y) || !isFinite(m) || !isFinite(d) || m < 1 || m > 12)
            return null;
        return { year: y, month: m, day: d };
    }

    function dateForDayIndex(index) {
        if (index < 0)
            return null;
        var dim = [31, (tab.yr.ndays || 365) === 366 ? 29 : 28,
                   31, 30, 31, 30, 31, 31, 30, 31, 30, 31];
        var rem = index;
        for (var m = 0; m < 12; m++) {
            if (rem < dim[m])
                return { year: tab.yearNum, month: m + 1, day: rem + 1 };
            rem -= dim[m];
        }
        return null;
    }

    function tooltipText() {
        if (activeDayIndex < 0 || activeDayIndex >= (yr.ndays || 0))
            return "";
        var dt = dateForDayIndex(activeDayIndex);
        if (!dt)
            return "";
        var when = Tr.de
            ? (dt.day + ". " + Tr.monthsShort[dt.month - 1])
            : (Tr.monthsShort[dt.month - 1] + " " + dt.day);
        var st = (yr.heat || [])[activeDayIndex] || 0;
        var label = st === 2
            ? Tr.t("Buch beendet", "Book finished")
            : st === 1
              ? Tr.t("Gelesen", "Read")
              : Tr.t("Nicht gelesen", "Not read");
        return when + " · " + label;
    }

    function insightText() {
        var cur = Number(yr.currentStreak) || 0;
        var longest = Number(yr.longestStreak) || 0;
        if (longest <= 0)
            return Tr.t("Noch keine Lese-Serie — heute ist ein guter Tag, um eine zu starten.",
                        "No reading streak yet — today is a good day to start one.");
        var p = parseIsoDate(yr.longestStreakStart || yr.bestStreakStart || "");
        var curPart = Tr.de
            ? ("Aktuelle Serie: " + cur + (cur === 1 ? " Tag" : " Tage"))
            : ("Current streak: " + cur + (cur === 1 ? " day" : " days"));
        if (!p)
            return curPart;
        var when = Tr.de
            ? (p.day + ". " + Tr.monthsShort[p.month - 1]
               + (p.year !== yearNum ? " " + p.year : ""))
            : (Tr.monthsShort[p.month - 1] + " " + p.day
               + (p.year !== yearNum ? ", " + p.year : ""));
        return Tr.de
            ? (curPart + " · Längste seit " + when + " (" + longest
               + (longest === 1 ? " Tag)" : " Tage)"))
            : (curPart + " · Longest from " + when + " (" + longest
               + (longest === 1 ? " day)" : " days)"));
    }

    function scrollToCurrentWeek() {
        if (heatmapFlick.contentWidth <= heatmapFlick.width) {
            heatmapFlick.contentX = 0;
            return;
        }
        var now = new Date();
        var start = new Date(tab.yearNum, 0, 1);
        var doy = Math.max(0, Math.min((tab.yr.ndays || 365) - 1,
                           Math.floor((now - start) / 86400000)));
        var week = Math.floor((doy + (tab.yr.startWeekday || 0)) / 7);
        var weekX = heatmap.cellX(week);
        var maxX = Math.max(0, heatmapFlick.contentWidth - heatmapFlick.width);
        var target = weekX - heatmapFlick.width * 0.75;
        heatmapFlick.contentX = Math.max(0, Math.min(maxX, target));
    }

    function scrollHeatmapBy(delta) {
        var maxX = Math.max(0, heatmapFlick.contentWidth - heatmapFlick.width);
        heatmapFlick.contentX = Math.max(0, Math.min(maxX, heatmapFlick.contentX + delta));
    }

    function refresh() {
        var now = new Date();
        var newYear = now.getFullYear();
        if (newYear !== yearNum)
            hasAutoScrolled = false;
        yearNum = newYear;
        monthNum = now.getMonth() + 1;
        dayNum = now.getDate();
        var data = stats.year(yearNum);
        if (data && typeof data === "object" && (data.ndays || 0) > 0)
            yr = data;
        if (hoveredDayIndex >= (yr.ndays || 0))
            hoveredDayIndex = -1;
        if (selectedDayIndex >= (yr.ndays || 0))
            selectedDayIndex = -1;
        if (!hasAutoScrolled) {
            hasAutoScrolled = true;
            Qt.callLater(scrollToCurrentWeek);
        }
    }

    Component.onCompleted: if (visible) refresh()
    onVisibleChanged: if (visible) refresh()
    Component.onDestruction: {
        dayRolloverTimer.stop();
        hoveredDayIndex = -1;
        selectedDayIndex = -1;
    }

    Connections {
        target: stats
        function onDataChanged() {
            if (tab.visible)
                tab.refresh();
        }
    }

    Timer {
        id: dayRolloverTimer
        interval: 60000
        repeat: true
        running: tab.visible
        onTriggered: {
            var now = new Date();
            if (now.getFullYear() !== tab.yearNum
                    || (now.getMonth() + 1) !== tab.monthNum
                    || now.getDate() !== tab.dayNum)
                tab.refresh();
        }
    }

    Column {
        visible: tab.hasError
        anchors.centerIn: parent
        width: parent.width - 2 * tab.sideMargin
        spacing: Global.dp(8)

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.Heading4
            color: GlobalValues.defaultTextColor
            wrapMode: Text.Wrap
            text: Tr.t("Statistiken konnten nicht geladen werden",
                       "Could not load statistics")
        }

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: stats.lastError
        }
    }

    // Top section: 6-metric responsive grid + streak summary
    Column {
        id: headBlock
        visible: !tab.hasError

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin
        spacing: Global.dp(14)

        Item { width: 1; height: Global.dp(6) }

        Grid {
            id: statsGrid

            width: parent.width
            columns: width >= Global.dp(460) ? 3 : 2
            columnSpacing: Global.dp(12)
            rowSpacing: Global.dp(14)

            readonly property real cellWidth:
                (width - (columns - 1) * columnSpacing) / columns

            Repeater {
                model: [
                    {
                        v: String(Number(tab.yr.monthDaysRead) || 0),
                        l: Tr.t("Lesetage diesen Monat", "Days read this month")
                    },
                    {
                        v: tab.fmtHours(tab.yr.monthHours),
                        l: Tr.t("Stunden diesen Monat", "Hours read this month")
                    },
                    {
                        v: String(Number(tab.yr.daysRead) || 0),
                        l: Tr.t("Lesetage dieses Jahr", "Days read this year")
                    },
                    {
                        v: tab.fmtHours(tab.yr.yearHours),
                        l: Tr.t("Stunden dieses Jahr", "Hours read this year")
                    },
                    {
                        v: String(Number(tab.yr.booksFinished) || 0),
                        l: Tr.t("Bücher dieses Jahr", "Books read this year")
                    },
                    {
                        v: String(Number(tab.yr.longestStreak) || 0),
                        l: Tr.t("Längste Serie (Tage)", "Longest streak (days)")
                    }
                ]

                Column {
                    required property var modelData
                    width: statsGrid.cellWidth
                    spacing: Global.dp(3)

                    StyledText {
                        width: parent.width
                        styledFont: FontStyles.Heading2
                        color: GlobalValues.defaultTextColor
                        text: modelData.v
                        elide: Text.ElideRight
                    }

                    StyledText {
                        width: parent.width
                        styledFont: FontStyles.BodyS
                        color: GlobalValues.defaultDisabledTextColor
                        text: modelData.l
                        wrapMode: Text.Wrap
                    }
                }
            }
        }

        Rectangle {
            width: parent.width
            height: GlobalValues.defaultSolidSeparatorThickness
            color: GlobalValues.defaultBorderColor
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultTextColor
            text: tab.insightText()
            wrapMode: Text.Wrap
        }
    }

    // Legend pinned to the bottom edge
    Flow {
        id: legend
        visible: !tab.hasError

        anchors.bottom: parent.bottom
        anchors.bottomMargin: Global.dp(14)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin
        spacing: Global.dp(16)

        Repeater {
            model: [
                { c: "#d8d8d8", dot: false, l: Tr.t("nicht gelesen", "not read") },
                { c: GlobalValues.defaultTextColor, dot: false, l: Tr.t("gelesen", "read") },
                { c: GlobalValues.defaultTextColor, dot: true, l: Tr.t("Buch beendet", "book finished") }
            ]

            Row {
                required property var modelData
                spacing: Global.dp(6)

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: Global.dp(15)
                    height: Global.dp(15)
                    radius: Global.dp(3)
                    color: modelData.c

                    Rectangle {
                        visible: modelData.dot
                        anchors.centerIn: parent
                        width: Global.dp(5)
                        height: width
                        radius: width / 2
                        color: GlobalValues.defaultBackgroundColor
                    }
                }

                StyledText {
                    anchors.verticalCenter: parent.verticalCenter
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultDisabledTextColor
                    text: modelData.l
                }
            }
        }
    }

    // Single-row heatmap anchored at the bottom above the legend, horizontally
    // scrollable on narrow screens so cells stay legible and evenly sized.
    Item {
        id: heatmapSection
        visible: !tab.hasError
        clip: true

        anchors.top: headBlock.bottom
        anchors.topMargin: Global.dp(14)
        anchors.bottom: legend.top
        anchors.bottomMargin: Global.dp(12)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin

        readonly property real maxFlickH: Math.max(
            0, height - heatmapHeader.height - Global.dp(18))

        Item {
            id: heatmapHeader

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: heatmapFlick.top
            anchors.bottomMargin: Global.dp(8)
            height: Global.dp(28)

            StyledText {
                anchors.left: parent.left
                anchors.right: scrollButtons.visible ? scrollButtons.left : parent.right
                anchors.rightMargin: Global.dp(8)
                anchors.verticalCenter: parent.verticalCenter
                styledFont: FontStyles.Caption1
                color: tab.activeDayIndex >= 0
                       ? GlobalValues.defaultTextColor
                       : GlobalValues.defaultDisabledTextColor
                elide: Text.ElideRight
                text: {
                    if (tab.activeDayIndex >= 0)
                        return tab.tooltipText();
                    var days = Number(tab.yr.daysRead) || 0;
                    return days + (days === 1
                        ? Tr.t(" LESETAG IN ", " READING DAY IN ")
                        : Tr.t(" LESETAGE IN ", " READING DAYS IN ")) + tab.yearNum;
                }
            }

            Row {
                id: scrollButtons
                visible: heatmapFlick.contentWidth > heatmapFlick.width + 1
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: Global.dp(16)

                Item {
                    width: Global.dp(32)
                    height: Global.dp(28)

                    StyledText {
                        anchors.centerIn: parent
                        styledFont: FontStyles.Heading4
                        color: GlobalValues.defaultTextColor
                        opacity: heatmapFlick.contentX > 1 ? 1.0 : 0.3
                        text: "‹"
                    }

                    MouseArea {
                        anchors.fill: parent
                        enabled: heatmapFlick.contentX > 1
                        onClicked: tab.scrollHeatmapBy(-heatmapFlick.width * 0.7)
                    }
                }

                Item {
                    width: Global.dp(32)
                    height: Global.dp(28)

                    StyledText {
                        anchors.centerIn: parent
                        styledFont: FontStyles.Heading4
                        color: GlobalValues.defaultTextColor
                        opacity: heatmapFlick.contentX
                                 < heatmapFlick.contentWidth - heatmapFlick.width - 1
                                 ? 1.0 : 0.3
                        text: "›"
                    }

                    MouseArea {
                        anchors.fill: parent
                        enabled: heatmapFlick.contentX
                                 < heatmapFlick.contentWidth - heatmapFlick.width - 1
                        onClicked: tab.scrollHeatmapBy(heatmapFlick.width * 0.7)
                    }
                }
            }
        }

        Flickable {
            id: heatmapFlick

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: scrollTrack.top
            anchors.bottomMargin: scrollTrack.visible ? Global.dp(6) : 0
            height: Math.min(heatmap.totalH, heatmapSection.maxFlickH)
            contentWidth: heatmap.totalW
            contentHeight: heatmap.totalH
            flickableDirection: Flickable.HorizontalFlick
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            onWidthChanged: if (tab.hasAutoScrolled) Qt.callLater(tab.scrollToCurrentWeek)

            Item {
                id: heatmap

                readonly property int totalWeeks:
                    Math.max(1, Math.ceil(((tab.yr.startWeekday || 0)
                                           + (tab.yr.ndays || 365)) / 7))
                readonly property real labelH: Global.dp(24)
                readonly property real minCell: Global.dp(16)
                readonly property real maxCell: Global.dp(24)
                readonly property real availH: Math.max(0, heatmapSection.maxFlickH)
                readonly property real cellFromW:
                    heatmapFlick.width / (totalWeeks + (totalWeeks - 1) * 0.18)
                readonly property real cellFromH:
                    Math.max(0, (availH - labelH) / (7 + 6 * 0.18))
                readonly property real cell:
                    cellFromW >= minCell
                    ? Math.max(Global.dp(4), Math.min(cellFromW, cellFromH, maxCell))
                    : Math.max(Global.dp(4), Math.min(cellFromH, maxCell))
                readonly property real gap: Math.max(1, cell * 0.18)
                readonly property real gridH: 7 * cell + 6 * gap
                readonly property real totalW:
                    Math.max(heatmapFlick.width,
                             totalWeeks * cell + Math.max(0, totalWeeks - 1) * gap)
                readonly property real totalH: gridH + labelH

                width: totalW
                height: totalH

                function cellX(week) {
                    return week * (cell + gap);
                }

                Repeater {
                    model: tab.yr.ndays || 0

                    Rectangle {
                        required property int index

                        readonly property int slot: index + (tab.yr.startWeekday || 0)
                        readonly property int week: Math.floor(slot / 7)
                        readonly property int state_: (tab.yr.heat || [])[index] || 0
                        readonly property bool selected: tab.activeDayIndex === index

                        x: heatmap.cellX(week)
                        y: (slot % 7) * (heatmap.cell + heatmap.gap)
                        width: heatmap.cell
                        height: heatmap.cell
                        radius: Math.max(1, heatmap.cell * 0.15)
                        color: state_ > 0 ? GlobalValues.defaultTextColor : "#d8d8d8"
                        border.width: selected ? Math.max(1, Global.dp(2)) : 0
                        border.color: state_ > 0
                                      ? GlobalValues.defaultDisabledTextColor
                                      : GlobalValues.defaultTextColor

                        Rectangle {
                            visible: parent.state_ === 2
                            anchors.centerIn: parent
                            width: Math.max(4, heatmap.cell * 0.3)
                            height: width
                            radius: width / 2
                            color: GlobalValues.defaultBackgroundColor
                        }

                        HoverHandler {
                            onHoveredChanged: {
                                if (hovered)
                                    tab.hoveredDayIndex = index;
                                else if (tab.hoveredDayIndex === index)
                                    tab.hoveredDayIndex = -1;
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                tab.selectedDayIndex =
                                    tab.selectedDayIndex === index ? -1 : index;
                            }
                        }
                    }
                }

                // Month labels beneath the single-row heatmap
                Repeater {
                    model: Tr.monthsShort

                    StyledText {
                        required property string modelData
                        required property int index

                        readonly property int firstDoy: {
                            var doy = 0;
                            var dim = [31, 28, 31, 30, 31, 30,
                                       31, 31, 30, 31, 30, 31];
                            if ((tab.yr.ndays || 365) === 366)
                                dim[1] = 29;
                            for (var i = 0; i < index; i++)
                                doy += dim[i];
                            return doy;
                        }
                        readonly property int week:
                            Math.floor((firstDoy + (tab.yr.startWeekday || 0)) / 7)

                        x: heatmap.cellX(week)
                        y: heatmap.gridH + Global.dp(4)
                        styledFont: FontStyles.BodyXS
                        color: GlobalValues.defaultDisabledTextColor
                        text: modelData
                    }
                }
            }
        }

        // Subtle horizontal scroll indicator when heatmap overflows width
        Rectangle {
            id: scrollTrack

            visible: heatmapFlick.contentWidth > heatmapFlick.width + 1
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: visible ? Global.dp(4) : 0
            radius: height / 2
            color: "#e4e4e4"

            Rectangle {
                height: parent.height
                radius: height / 2
                color: GlobalValues.defaultDisabledTextColor
                width: heatmapFlick.contentWidth > 0
                       ? Math.max(Global.dp(24),
                                  parent.width * heatmapFlick.width
                                  / heatmapFlick.contentWidth)
                       : 0
                x: {
                    var maxScroll = heatmapFlick.contentWidth - heatmapFlick.width;
                    if (maxScroll <= 0)
                        return 0;
                    return (parent.width - width) * heatmapFlick.contentX / maxScroll;
                }
            }
        }
    }
}
````

## File: src/app_icons.c
````c
#include "app_icons.h"
#include "app_icons_data.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define MAX_VIEW_JSON (4u * 1024u * 1024u)

static int join_path(char *out, size_t size, const char *root,
                     const char *relative)
{
    int n = snprintf(out, size, "%s/%s", root, relative);
    return n > 0 && (size_t)n < size ? 0 : -1;
}

static int make_dirs(const char *path)
{
    char tmp[PATH_MAX];
    size_t length = strlen(path);
    if (length == 0 || length >= sizeof(tmp))
        return -1;
    memcpy(tmp, path, length + 1);
    for (char *p = tmp + 1; *p; ++p) {
        if (*p != '/')
            continue;
        *p = '\0';
        if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
            return -1;
        *p = '/';
    }
    if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
        return -1;
    return 0;
}

static int read_file(const char *path, char **out, size_t *out_len,
                     size_t limit)
{
    *out = NULL;
    *out_len = 0;
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return -1;
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size < 0
        || (size_t)st.st_size > limit) {
        close(fd);
        errno = EFBIG;
        return -1;
    }
    size_t length = (size_t)st.st_size;
    char *data = malloc(length + 1);
    if (!data) {
        close(fd);
        return -1;
    }
    size_t done = 0;
    while (done < length) {
        ssize_t got = read(fd, data + done, length - done);
        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0) {
            free(data);
            close(fd);
            return -1;
        }
        done += (size_t)got;
    }
    close(fd);
    data[length] = '\0';
    *out = data;
    *out_len = length;
    return 0;
}

static int same_content(const char *path, const void *data, size_t length)
{
    struct stat st;
    if (stat(path, &st) != 0 || !S_ISREG(st.st_mode)
        || (size_t)st.st_size != length)
        return 0;
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return 0;
    const unsigned char *bytes = data;
    size_t done = 0;
    int same = 1;
    while (done < length) {
        unsigned char buffer[4096];
        size_t want = length - done;
        if (want > sizeof(buffer))
            want = sizeof(buffer);
        ssize_t got = read(fd, buffer, want);
        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0 || memcmp(buffer, bytes + done, (size_t)got) != 0) {
            same = 0;
            break;
        }
        done += (size_t)got;
    }
    close(fd);
    return same;
}

static int write_atomic(const char *path, const void *data, size_t length)
{
    char tmp[PATH_MAX];
    int n = snprintf(tmp, sizeof(tmp), "%s.tmp.%ld", path, (long)getpid());
    if (n <= 0 || (size_t)n >= sizeof(tmp))
        return -1;
    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd < 0)
        return -1;
    const unsigned char *bytes = data;
    size_t done = 0;
    while (done < length) {
        ssize_t put = write(fd, bytes + done, length - done);
        if (put < 0 && errno == EINTR)
            continue;
        if (put <= 0) {
            close(fd);
            unlink(tmp);
            return -1;
        }
        done += (size_t)put;
    }
    (void)fsync(fd);
    if (close(fd) != 0 || rename(tmp, path) != 0) {
        unlink(tmp);
        return -1;
    }
    return 0;
}

static int write_if_changed(const char *path, const void *data, size_t length)
{
    if (same_content(path, data, length))
        return 0;
    return write_atomic(path, data, length);
}

static int copy_if_missing(const char *source, const char *dest)
{
    if (access(dest, F_OK) == 0)
        return 0;
    char *data = NULL;
    size_t length = 0;
    if (read_file(source, &data, &length, MAX_VIEW_JSON) != 0)
        return -1;
    int rc = write_atomic(dest, data, length);
    free(data);
    return rc;
}

static int patch_view_json(const char *root)
{
    char view_path[PATH_MAX];
    char backup_path[PATH_MAX];
    char app_path[PATH_MAX];
    char legacy_app_path[PATH_MAX];
    char icon_path[PATH_MAX];
    char focused_path[PATH_MAX];
    if (join_path(view_path, sizeof(view_path), root,
                  "system/config/desktop/view.json") != 0
        || join_path(backup_path, sizeof(backup_path), root,
                     "system/config/desktop/view.json.beyondstats-backup") != 0
        || join_path(app_path, sizeof(app_path), root,
                     "applications/BeyondStats.app") != 0
        || join_path(legacy_app_path, sizeof(legacy_app_path), root,
                     "applications/BetterStats.app") != 0
        || join_path(icon_path, sizeof(icon_path), root,
                     "applications/icons/beyondstats.bmp") != 0
        || join_path(focused_path, sizeof(focused_path), root,
                     "applications/icons/beyondstats_f.bmp") != 0)
        return -1;

    char *raw = NULL;
    size_t raw_length = 0;
    int had_view = 1;
    if (read_file(view_path, &raw, &raw_length, MAX_VIEW_JSON) != 0) {
        if (errno != ENOENT)
            return -1;
        had_view = 0;
        /* A fresh/never-customised installation may not have a view file yet.
         * Build the minimal valid shape the firmware uses. */
        raw = strdup("{\"applications\":{},\"view\":{\"groups\":["
                     "{\"title\":\"@General\",\"apps\":[]}]}}");
        if (!raw)
            return -1;
        raw_length = strlen(raw);
    }

    sqlite3 *db = NULL;
    if (sqlite3_open(":memory:", &db) != SQLITE_OK) {
        sqlite3_close(db);
        free(raw);
        return -1;
    }
    const char *set_sql =
        "SELECT json_set(?1,"
        " '$.applications.U_beyondstats.path', ?2,"
        " '$.applications.U_beyondstats.title', 'BeyondStats',"
        " '$.applications.U_beyondstats.icon', ?3,"
        " '$.applications.U_beyondstats.focused_icon', ?4)"
        " WHERE json_valid(?1)"
        " AND COALESCE(json_type(?1,'$.applications'),'object')='object'";
    sqlite3_stmt *statement = NULL;
    char *updated = NULL;
    if (sqlite3_prepare_v2(db, set_sql, -1, &statement, NULL) != SQLITE_OK
        || sqlite3_bind_text(statement, 1, raw, -1, SQLITE_TRANSIENT) != SQLITE_OK
        || sqlite3_bind_text(statement, 2, app_path, -1, SQLITE_TRANSIENT) != SQLITE_OK
        || sqlite3_bind_text(statement, 3, icon_path, -1, SQLITE_TRANSIENT) != SQLITE_OK
        || sqlite3_bind_text(statement, 4, focused_path, -1, SQLITE_TRANSIENT) != SQLITE_OK
        || sqlite3_step(statement) != SQLITE_ROW) {
        sqlite3_finalize(statement);
        sqlite3_close(db);
        free(raw);
        return -1;
    }
    const unsigned char *text = sqlite3_column_text(statement, 0);
    int length = sqlite3_column_bytes(statement, 0);
    if (text && length >= 0) {
        updated = malloc((size_t)length + 1);
        if (updated) {
            memcpy(updated, text, (size_t)length);
            updated[length] = '\0';
        }
    }
    sqlite3_finalize(statement);
    if (!updated) {
        sqlite3_close(db);
        free(raw);
        return -1;
    }

    const char *group_sql =
        "SELECT CASE"
        " WHEN COALESCE(json_type(?1,'$.view.groups[0].apps'),'')!='array'"
        " THEN ?1"
        " WHEN EXISTS (SELECT 1 FROM json_each(?1,'$.view.groups[0].apps')"
        "              WHERE value='U_beyondstats') THEN ?1"
        " ELSE json_insert(?1,'$.view.groups[0].apps[#]','U_beyondstats')"
        " END WHERE json_valid(?1)";
    char *grouped = NULL;
    if (sqlite3_prepare_v2(db, group_sql, -1, &statement, NULL) != SQLITE_OK
        || sqlite3_bind_text(statement, 1, updated, -1, SQLITE_TRANSIENT) != SQLITE_OK
        || sqlite3_step(statement) != SQLITE_ROW
        || !(text = sqlite3_column_text(statement, 0))
        || !(grouped = strdup((const char *)text))) {
        sqlite3_finalize(statement);
        sqlite3_close(db);
        free(updated);
        free(raw);
        return -1;
    }
    sqlite3_finalize(statement);

    /* Ghost-entry cleanup: the user may remove the old BetterStats app
     * manually, but PocketBook keeps its view.json entry (often with missing
     * icons). Once the old app is gone, drop that stale registration and all
     * group references while leaving missing/empty/non-array groups intact. */
    if (access(legacy_app_path, F_OK) != 0 && errno == ENOENT) {
        const char *clean_sql =
            "SELECT CASE"
            " WHEN json_type(?1,'$.view.groups')='array'"
            "  AND json_array_length(?1,'$.view.groups')>0 THEN"
            "  json_set("
            "    json_remove(?1,'$.applications.U_betterstats'),"
            "    '$.view.groups',json("
            "    (SELECT json_group_array(json(cleaned)) FROM ("
            "      SELECT CASE"
            "        WHEN json_type(g.value,'$.apps')='array' THEN"
            "          json_set(g.value,'$.apps',json("
            "            (SELECT json_group_array(a.value)"
            "             FROM json_each(g.value,'$.apps') AS a"
            "             WHERE a.value!='U_betterstats')))"
            "        ELSE g.value END AS cleaned"
            "      FROM json_each(?1,'$.view.groups') AS g"
            "      ORDER BY CAST(g.key AS INTEGER)"
            "    ))))"
            " ELSE json_remove(?1,'$.applications.U_betterstats')"
            " END WHERE json_valid(?1)";
        char *cleaned = NULL;
        if (sqlite3_prepare_v2(db, clean_sql, -1, &statement, NULL) != SQLITE_OK
            || sqlite3_bind_text(statement, 1, grouped, -1, SQLITE_TRANSIENT) != SQLITE_OK
            || sqlite3_step(statement) != SQLITE_ROW
            || !(text = sqlite3_column_text(statement, 0))
            || !(cleaned = strdup((const char *)text))) {
            sqlite3_finalize(statement);
            sqlite3_close(db);
            free(updated);
            free(grouped);
            free(raw);
            return -1;
        }
        sqlite3_finalize(statement);
        free(grouped);
        grouped = cleaned;
    }
    sqlite3_close(db);

    int rc = 0;
    size_t grouped_length = strlen(grouped);
    if (grouped_length != raw_length
        || memcmp(grouped, raw, raw_length) != 0) {
        if ((had_view && copy_if_missing(view_path, backup_path) != 0)
            || write_atomic(view_path, grouped, grouped_length) != 0)
            rc = -1;
    }
    free(grouped);
    free(updated);
    free(raw);
    return rc;
}

int bs_icons_install(const char *root)
{
    if (!root || !*root)
        return -1;
    char clean[PATH_MAX];
    size_t length = strlen(root);
    if (length >= sizeof(clean))
        return -1;
    memcpy(clean, root, length + 1);
    while (length > 1 && clean[length - 1] == '/')
        clean[--length] = '\0';

    char apps_dir[PATH_MAX];
    char config_dir[PATH_MAX];
    char icon_path[PATH_MAX];
    char focused_path[PATH_MAX];
    if (join_path(apps_dir, sizeof(apps_dir), clean,
                  "applications/icons") != 0
        || join_path(config_dir, sizeof(config_dir), clean,
                     "system/config/desktop") != 0
        || join_path(icon_path, sizeof(icon_path), clean,
                     "applications/icons/beyondstats.bmp") != 0
        || join_path(focused_path, sizeof(focused_path), clean,
                     "applications/icons/beyondstats_f.bmp") != 0
        || make_dirs(apps_dir) != 0 || make_dirs(config_dir) != 0)
        return -1;

    int rc = 0;
    if (write_if_changed(icon_path, bs_icon_normal_bmp,
                         sizeof(bs_icon_normal_bmp)) != 0
        || write_if_changed(focused_path, bs_icon_focused_bmp,
                            sizeof(bs_icon_focused_bmp)) != 0)
        rc = -1;
    if (patch_view_json(clean) != 0)
        rc = -1;
    return rc;
}
````

## File: src/autostart.c
````c
#define _GNU_SOURCE
#include "autostart.h"

#include "daemon.h"
#include "file_handler_config.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef SYSTEM_EXTENSIONS
#define SYSTEM_EXTENSIONS "/ebrmain/config/extensions.cfg"
#endif
#ifndef USER_EXTENSIONS
#define USER_EXTENSIONS "/mnt/ext1/system/config/extensions.cfg"
#endif
#ifndef EXTENSIONS_BACKUP
#define EXTENSIONS_BACKUP "/mnt/ext1/system/config/extensions.cfg.beyondstats-backup"
#endif
#ifndef HANDLER_DIR
#define HANDLER_DIR "/mnt/ext1/system/bin"
#endif
#define HANDLER_NAME "beyondstats-handler.app"
#ifndef HANDLER_PATH
#define HANDLER_PATH HANDLER_DIR "/" HANDLER_NAME
#endif
#define LEGACY_HANDLER_NAME "betterstats-handler.app"
#define LEGACY_HANDLER_PATH HANDLER_DIR "/" LEGACY_HANDLER_NAME
#define HANDLER_MARKER "# BeyondStats autostart v3"
#define AUTOSTART_DISABLED STATS_DIR "/autostart-disabled"
#define MAX_CONFIG_SIZE (1024U * 1024U)

static const char handler_script[] =
    "#!/bin/sh\n"
    "# BeyondStats autostart v3\n"
    "self=\"beyondstats-handler.app\"\n"
    "app=\"${BEYONDSTATS_APP:-/mnt/ext1/applications/BeyondStats.app}\"\n"
    "user_cfg=\"${BEYONDSTATS_USER_EXTENSIONS:-/mnt/ext1/system/config/extensions.cfg}\"\n"
    "sys_cfg=\"${BEYONDSTATS_SYSTEM_EXTENSIONS:-/ebrmain/config/extensions.cfg}\"\n"
    "app_dirs=\"${BEYONDSTATS_APP_DIRS:-/ebrmain/bin:/mnt/ext1/system/bin:/mnt/ext1/applications}\"\n"
    "fallback_reader=\"${BEYONDSTATS_FALLBACK_READER:-/ebrmain/bin/eink-reader.app}\"\n"
    "\n"
    "[ -f \"$app\" ] && [ -x \"$app\" ] && \"$app\" --daemon </dev/null >/dev/null 2>&1 &\n"
    "\n"
    "find_app() {\n"
    "    case \"$1\" in\n"
    "        ''|.*|*/*|*..*) return 1 ;;\n"
    "    esac\n"
    "    f_ifs=$IFS\n"
    "    IFS=:\n"
    "    set -f\n"
    "    for dir in $app_dirs; do\n"
    "        if [ -n \"$dir\" ] && [ -f \"$dir/$1\" ] && [ -x \"$dir/$1\" ]; then\n"
    "            set +f\n"
    "            IFS=$f_ifs\n"
    "            printf '%s\\n' \"$dir/$1\"\n"
    "            return 0\n"
    "        fi\n"
    "    done\n"
    "    set +f\n"
    "    IFS=$f_ifs\n"
    "    return 1\n"
    "}\n"
    "\n"
    "trim() {\n"
    "    val=$(printf '%s' \"$1\" | tr -d '\\r')\n"
    "    val=${val#\"${val%%[! \t]*}\"}\n"
    "    val=${val%\"${val##*[! \t]}\"}\n"
    "    printf '%s' \"$val\"\n"
    "}\n"
    "\n"
    "resolve_from_cfg() {\n"
    "    cfg_file=$1\n"
    "    require_self=$2\n"
    "    [ -f \"$cfg_file\" ] || return 1\n"
    "    apps=$(grep -i \"^$fmt:\" \"$cfg_file\" 2>/dev/null | head -n 1 | cut -d: -f4)\n"
    "    [ -n \"$apps\" ] || return 1\n"
    "    after_self=0\n"
    "    [ \"$require_self\" = 0 ] && after_self=1\n"
    "    r_ifs=$IFS\n"
    "    IFS=,\n"
    "    set -f\n"
    "    for raw in $apps; do\n"
    "        name=$(trim \"$raw\")\n"
    "        [ -n \"$name\" ] || continue\n"
    "        if [ \"$after_self\" = 0 ]; then\n"
    "            [ \"$name\" = \"$self\" ] && after_self=1\n"
    "            continue\n"
    "        fi\n"
    "        [ \"$name\" = \"$self\" ] && continue\n"
    "        if candidate=$(find_app \"$name\"); then\n"
    "            set +f\n"
    "            IFS=$r_ifs\n"
    "            printf '%s\\n' \"$candidate\"\n"
    "            return 0\n"
    "        fi\n"
    "        case \"$name\" in\n"
    "            *_with_*)\n"
    "                if candidate=$(find_app \"${name%%_with_*}.app\"); then\n"
    "                    set +f\n"
    "                    IFS=$r_ifs\n"
    "                    printf '%s\\n' \"$candidate\"\n"
    "                    return 0\n"
    "                fi\n"
    "                ;;\n"
    "        esac\n"
    "    done\n"
    "    set +f\n"
    "    IFS=$r_ifs\n"
    "    return 1\n"
    "}\n"
    "\n"
    "fmt=epub\n"
    "case \"$1\" in\n"
    "    *.[fF][bB]2|*.[fF][bB]2.[zZ][iI][pP]|*.[fF][bB]2.[gG][zZ]) fmt=fb2 ;;\n"
    "    *.[cC][bB][zZ]) fmt=cbz ;;\n"
    "esac\n"
    "\n"
    "reader=$(resolve_from_cfg \"$user_cfg\" 1) || reader=$(resolve_from_cfg \"$sys_cfg\" 0) || reader=\"\"\n"
    "[ -n \"$reader\" ] || reader=\"$fallback_reader\"\n"
    "exec \"$reader\" \"$@\"\n";

static void message(bs_autostart_status *out, const char *text)
{
    snprintf(out->message, sizeof(out->message), "%s", text ? text : "");
}

static int exists(const char *path)
{
    return access(path, F_OK) == 0;
}

static int legacy_app_deleted(void)
{
    const char *root = getenv("BEYONDSTATS_INSTALL_ROOT");
    if (!root || !*root)
        root = "/mnt/ext1";
    char path[512];
    int n = snprintf(path, sizeof(path), "%s/applications/BetterStats.app", root);
    if (n <= 0 || (size_t)n >= sizeof(path))
        return 0;
    return access(path, F_OK) != 0 && errno == ENOENT;
}

static int ensure_parent_dir(const char *path)
{
    char dir[512];
    int n = snprintf(dir, sizeof(dir), "%s", path);
    if (n <= 0 || (size_t)n >= sizeof(dir))
        return 0;
    char *slash = strrchr(dir, '/');
    if (!slash || slash == dir)
        return 1;
    *slash = '\0';
    for (char *p = dir + 1; *p; ++p) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(dir, 0755) != 0 && errno != EEXIST)
                return 0;
            *p = '/';
        }
    }
    return mkdir(dir, 0755) == 0 || errno == EEXIST;
}

static int read_file(const char *path, char **data, size_t *size)
{
    struct stat stat_value;
    *data = NULL;
    *size = 0;
    if (stat(path, &stat_value) != 0 || !S_ISREG(stat_value.st_mode)
        || stat_value.st_size < 0
        || (size_t)stat_value.st_size > MAX_CONFIG_SIZE)
        return 0;
    FILE *file = fopen(path, "rb");
    if (!file)
        return 0;
    *data = malloc((size_t)stat_value.st_size + 1);
    if (!*data) {
        fclose(file);
        return 0;
    }
    *size = fread(*data, 1, (size_t)stat_value.st_size, file);
    int ok = !ferror(file) && *size == (size_t)stat_value.st_size;
    fclose(file);
    (*data)[*size] = '\0';
    if (!ok) {
        free(*data);
        *data = NULL;
        *size = 0;
    }
    return ok;
}

static int write_file_mode(const char *path, const char *data, size_t size,
                           mode_t mode)
{
    if (!ensure_parent_dir(path))
        return 0;

    char temp[512];
    int fd = -1;
    for (int attempt = 0; attempt < 32; ++attempt) {
        int n = snprintf(temp, sizeof(temp), "%s.tmp.%ld.%d",
                         path, (long)getpid(), attempt);
        if (n <= 0 || (size_t)n >= sizeof(temp))
            return 0;
        fd = open(temp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, mode);
        if (fd >= 0)
            break;
        if (errno != EEXIST)
            return 0;
    }
    if (fd < 0)
        return 0;

    size_t written = 0;
    while (written < size) {
        ssize_t n = write(fd, data + written, size - written);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        if (n == 0)
            break;
        written += (size_t)n;
    }
    int ok = written == size;
    if (ok && fchmod(fd, mode) != 0)
        ok = 0;
    if (ok && fsync(fd) != 0)
        ok = 0;
    if (close(fd) != 0)
        ok = 0;
    if (ok)
        ok = rename(temp, path) == 0;
    if (!ok)
        unlink(temp);
    return ok;
}

static int write_file(const char *path, const char *data, size_t size)
{
    return write_file_mode(path, data, size, 0644);
}

static const char *formats[] = {"epub", "fb2", "cbz"};
#define FORMAT_COUNT (sizeof(formats) / sizeof(formats[0]))

static int active_config(char **data, size_t *size)
{
    return read_file(exists(USER_EXTENSIONS) ? USER_EXTENSIONS : SYSTEM_EXTENSIONS,
                     data, size);
}

static int append_entry(char **data, size_t *size, const char *entry,
                        size_t entry_size)
{
    size_t separator = *size && (*data)[*size - 1] != '\n';
    if (*size + separator + entry_size > MAX_CONFIG_SIZE)
        return 0;
    char *grown = realloc(*data, *size + separator + entry_size + 1);
    if (!grown)
        return 0;
    *data = grown;
    if (separator)
        (*data)[(*size)++] = '\n';
    memcpy(*data + *size, entry, entry_size);
    *size += entry_size;
    (*data)[*size] = '\0';
    return 1;
}

/* PocketBook treats the user file as a per-format override. KOReader can
 * therefore leave it with only #koreader (or only the formats it owns). Fill
 * just our missing formats from the firmware file and preserve everything the
 * user file already contains. */
static int complete_config(const char *input, size_t input_size,
                           char **data, size_t *size)
{
    char *system = NULL;
    size_t system_size = 0;
    *data = malloc(input_size + 1);
    if (!*data)
        return 0;
    memcpy(*data, input, input_size);
    (*data)[input_size] = '\0';
    *size = input_size;

    size_t i;
    for (i = 0; i < FORMAT_COUNT; ++i) {
        handler_config_result current;
        patch_handler_config(*data, *size, formats[i], HANDLER_NAME, 0,
                             &current);
        if (current.ok) {
            free_handler_config(&current);
            continue;
        }
        int malformed = current.entry_found;
        free_handler_config(&current);
        if (malformed)
            goto failure;
        if (!system && !read_file(SYSTEM_EXTENSIONS, &system, &system_size))
            goto failure;

        handler_config_result fallback;
        patch_handler_config(system, system_size, formats[i], HANDLER_NAME, 0,
                             &fallback);
        if (!fallback.ok) {
            int invalid = fallback.entry_found;
            free_handler_config(&fallback);
            if (invalid)
                goto failure;
            continue;
        }
        int ok = append_entry(data, size, system + fallback.entry_start,
                              fallback.entry_size);
        free_handler_config(&fallback);
        if (!ok)
            goto failure;
    }
    free(system);
    return 1;

failure:
    free(system);
    free(*data);
    *data = NULL;
    *size = 0;
    return 0;
}

static int installed_handler(char **data, size_t *size)
{
    return read_file(HANDLER_PATH, data, size);
}

static int contains(const char *data, size_t size, const char *needle)
{
    size_t n = strlen(needle);
    size_t i;
    for (i = 0; i + n <= size; ++i)
        if (memcmp(data + i, needle, n) == 0)
            return 1;
    return 0;
}

static void remove_legacy_handler_file(void)
{
    char *legacy = NULL;
    size_t legacy_size = 0;
    if (!read_file(LEGACY_HANDLER_PATH, &legacy, &legacy_size))
        return;
    int owned = contains(legacy, legacy_size, "# BetterStats")
        || contains(legacy, legacy_size, "# Better Stats");
    free(legacy);
    if (owned)
        unlink(LEGACY_HANDLER_PATH);
}

static int write_handler(void)
{
    char *installed = NULL;
    size_t installed_size = 0;
    if (installed_handler(&installed, &installed_size)
        && installed_size == sizeof(handler_script) - 1
        && memcmp(installed, handler_script, installed_size) == 0
        && access(HANDLER_PATH, X_OK) == 0) {
        free(installed);
        return 1;
    }
    free(installed);
    return write_file_mode(HANDLER_PATH, handler_script,
                           sizeof(handler_script) - 1, 0755);
}

static int preference_enabled(void)
{
    return access(AUTOSTART_DISABLED, F_OK) != 0;
}

static int can_write_preference(int enabled)
{
    if (enabled) {
        if (access(AUTOSTART_DISABLED, F_OK) != 0 && errno == ENOENT)
            return 1;
        return access(STATS_DIR, W_OK) == 0;
    }
    struct stat st;
    if (stat(STATS_DIR, &st) != 0) {
        if (mkdir(STATS_DIR, 0755) != 0 && errno != EEXIST)
            return 0;
        if (stat(STATS_DIR, &st) != 0)
            return 0;
    }
    return S_ISDIR(st.st_mode) && access(STATS_DIR, W_OK) == 0;
}

static int write_preference(int enabled)
{
    if (enabled)
        return unlink(AUTOSTART_DISABLED) == 0 || errno == ENOENT;
    return write_file_mode(AUTOSTART_DISABLED, "", 0, 0644);
}

void bs_autostart_get(bs_autostart_status *out)
{
    char *raw = NULL, *config = NULL;
    size_t raw_size = 0, config_size = 0;
    char *handler = NULL;
    size_t handler_size = 0;
    memset(out, 0, sizeof(*out));
    if (!active_config(&raw, &raw_size)
        || !complete_config(raw, raw_size, &config, &config_size)) {
        free(raw);
        message(out, "Handler configuration is unavailable");
        return;
    }
    free(raw);
    int supported = 0, ready = 0, any_present = 0;
    int any_koreader = 0, any_other_reader = 0;
    size_t i;
    for (i = 0; i < FORMAT_COUNT; ++i) {
        handler_config_result parsed;
        patch_handler_config(config, config_size, formats[i],
                             HANDLER_NAME, 0, &parsed);
        if (parsed.ok && *parsed.stock_handler) {
            ++supported;
            if (parsed.handler_present) any_present = 1;
            if (parsed.handler_ready) ++ready;
            if (parsed.koreader_present) any_koreader = 1;
            if (parsed.other_reader_present) any_other_reader = 1;
        }
        free_handler_config(&parsed);
    }
    free(config);
    if (!supported) {
        message(out, "Handler configuration is unavailable");
        return;
    }
    int handler_exists = installed_handler(&handler, &handler_size);
    int owned = handler_exists && contains(handler, handler_size, "# BeyondStats");
    int current = handler_exists && access(HANDLER_PATH, X_OK) == 0
        && contains(handler, handler_size, HANDLER_MARKER);
    free(handler);
    out->enabled = ready == supported && current;
    out->available = !handler_exists || owned;
    if (any_koreader)
        out->third_party_reader = BS_READER_KOREADER;
    else if (any_other_reader)
        out->third_party_reader = BS_READER_OTHER;
    else
        out->third_party_reader = BS_READER_NONE;

    if (handler_exists && !owned)
        message(out, "Handler path is already in use");
    else if (any_koreader)
        message(out, "KOReader association detected");
    else if (any_other_reader)
        message(out, "Another reader is registered");
    else if (any_present && !out->enabled)
        message(out, "BeyondStats handler needs updating");
}

static int apply_autostart(int enabled, bs_autostart_status *out)
{
    char *original = NULL, *complete = NULL;
    size_t original_size = 0, complete_size = 0;
    char *handler = NULL;
    size_t handler_size = 0;
    const char *failure = NULL;
    handler_config_result results[FORMAT_COUNT];
    handler_config_result legacy_results[FORMAT_COUNT];
    memset(results, 0, sizeof(results));
    memset(legacy_results, 0, sizeof(legacy_results));
    memset(out, 0, sizeof(*out));
    if (!active_config(&original, &original_size)) {
        message(out, "Handler configuration is unavailable");
        return 0;
    }
    const char *input = original;
    size_t input_size = original_size;
    int any_changed = 0, supported = 0;
    int clean_legacy = legacy_app_deleted();
    if (enabled) {
        if (!complete_config(original, original_size, &complete,
                             &complete_size)) {
            failure = "Handler configuration is unavailable";
            goto cleanup;
        }
        input = complete;
        input_size = complete_size;
        any_changed = complete_size != original_size
            || memcmp(complete, original, original_size) != 0;
    }
    size_t i;
    if (clean_legacy) {
        for (i = 0; i < FORMAT_COUNT; ++i) {
            patch_handler_config(input, input_size, formats[i],
                                 LEGACY_HANDLER_NAME, 0, &legacy_results[i]);
            if (legacy_results[i].ok) {
                if (legacy_results[i].changed)
                    any_changed = 1;
                input = legacy_results[i].output;
                input_size = legacy_results[i].output_size;
            }
        }
    }
    for (i = 0; i < FORMAT_COUNT; ++i) {
        patch_handler_config(input, input_size, formats[i],
                             HANDLER_NAME, enabled, &results[i]);
        if (results[i].ok) {
            ++supported;
            if (results[i].changed) any_changed = 1;
            input = results[i].output;
            input_size = results[i].output_size;
        }
    }
    if (enabled && !supported) {
        failure = "Handler configuration is unavailable";
        goto cleanup;
    }
    int handler_exists = installed_handler(&handler, &handler_size);
    int owned = handler_exists && contains(handler, handler_size, "# BeyondStats");
    free(handler);
    if (enabled && handler_exists && !owned) {
        failure = "Handler path is already in use";
        goto cleanup;
    }
    if (enabled && !write_handler()) {
        failure = "Could not install handler";
        goto cleanup;
    }
    if (any_changed) {
        if (!exists(EXTENSIONS_BACKUP)
            && !write_file(EXTENSIONS_BACKUP, original, original_size)) {
            failure = "Could not create extensions.cfg backup";
            goto cleanup;
        }
        if (!write_file(USER_EXTENSIONS, input, input_size)) {
            failure = "Could not write extensions.cfg";
            goto cleanup;
        }
    }
    if (clean_legacy)
        remove_legacy_handler_file();
    if (!enabled && owned)
        unlink(HANDLER_PATH);
    free(original);
    free(complete);
    for (i = 0; i < FORMAT_COUNT; ++i) {
        free_handler_config(&legacy_results[i]);
        free_handler_config(&results[i]);
    }
    bs_autostart_get(out);
    return out->enabled == !!enabled;
cleanup:
    free(original);
    free(complete);
    for (i = 0; i < FORMAT_COUNT; ++i) {
        free_handler_config(&legacy_results[i]);
        free_handler_config(&results[i]);
    }
    bs_autostart_get(out);
    message(out, failure);
    return 0;
}

void bs_autostart_set(int enabled, bs_autostart_status *out)
{
    if (!can_write_preference(enabled)) {
        bs_autostart_get(out);
        message(out, "Could not save autostart setting");
        return;
    }
    if (!apply_autostart(enabled, out))
        return;
    if (!write_preference(enabled)) {
        apply_autostart(!enabled, out);
        bs_autostart_get(out);
        message(out, "Could not save autostart setting");
    }
}

int bs_autostart_prepare(bs_autostart_status *out)
{
    return apply_autostart(preference_enabled(), out);
}
````

## File: src/tracker.h
````c
#ifndef TRACKER_H
#define TRACKER_H

#include <stdint.h>
#include <sqlite3.h>

#define POLL_SECONDS 30
/* Ceiling on what one page of reading may be worth, borrowed from the
 * winst0niuss fork. Presence alone cannot tell reading from a book lying open
 * on an awake device; the pages actually turned can. Loose on purpose: the
 * measured pace is 90-103 s a page, so this never bites during real reading and
 * only caps the pathological case. */
#define SECONDS_PER_PAGE_CAP 300
/* How long a gap between two daemon loops may be and still count as the daemon
 * having been continuously present. Reading time is the sum of such gaps. The
 * device suspends between page turns, so while a page is being read the loop
 * only comes round at the next page turn: the gap IS the time spent on that
 * page. It therefore matches the per-page ceiling -- any page read within
 * 5 minutes counts in full (the measured pace is 90-103 s a page; the former
 * 120 s limit dropped every slower page entirely). Longer gaps are treated as
 * the reader having walked away / locked the device and are not credited. */
#define PRESENCE_GAP_SECONDS SECONDS_PER_PAGE_CAP
/* Ceiling on single-tick page delta contribution to cur_row_moved so TOC jumps
 * do not inflate the page-time budget. */
#define MAX_PAGES_PER_TICK 20
/* Settle time after a library write before reading it back; also breaks the
 * self-trigger loop our own read would otherwise cause. */
#define DEBOUNCE_SECONDS 2

/* Latest reading state from the firmware DB (explorer-3.db). */
typedef struct {
    int64_t bookid;
    int64_t opentime;    /* session start (last open) */
    int64_t position_ts; /* last position update */
    int cpage, npage, completed;
    int64_t completed_ts;
    char title[256];
    char author[256];
    char cover[128];     /* "<storageid><hex-fast_hash>" or "" */
} pb_state;

typedef struct {
    sqlite3 *stats;
    const char *explorer_path;
    int64_t cur_book, cur_open, cur_pos_ts;
    int64_t cur_row_base;    /* active_seconds the row already had when adopted */
    int64_t cur_row_present; /* presence total when the row was adopted */
    int64_t cur_last_present;/* presence total at the last persisted endpoint */
    int64_t cur_budget_used; /* page-budget seconds assigned to earlier day rows */
    int cur_row_moved;       /* pages moved since, as distance -- back counts too */
    int cur_pages_last;      /* last cpage seen, to measure that distance */
    int64_t cur_row_start; /* start_time of the row we currently write to */
    int session_broken;      /* 1 after an idle/sleep break (> PRESENCE_GAP_SECONDS) */
    int has_last_book;
    pb_state last_book;      /* cached last upserted book metadata to avoid idle writes */
} tracker;

/* Opens/creates our own stats DB. 0 = ok. */
int tracker_init(tracker *t, const char *stats_path, const char *explorer_path);
/* Opens an already-initialized stats DB read-only without any write lock. 0 = ok. */
int tracker_open_readonly(tracker *t, const char *stats_path, const char *explorer_path);
/* Reads the most recently opened book state. 0 = ok, 1 = no book, <0 = error. */
int tracker_read_state(const char *explorer_path, pb_state *out);
/* Backfills sessions created while no daemon was running. */
int tracker_recover(tracker *t);
/* One poll tick. present is the daemon's own cumulative count of seconds it was
 * demonstrably running (see PRESENCE_GAP_SECONDS). The firmware's endpoints
 * span standby as well as reading and cannot tell them apart, so the session's
 * time comes from this counter rather than from the endpoints. */
int tracker_observe(tracker *t, const pb_state *s, int64_t present);
/* Writes the current session through end_time. Call before any code path that
 * would lose the in-memory presence counter (book switch, daemon exit). Safe
 * to call when no session is active. */
void tracker_flush(tracker *t, int64_t present, int64_t end_time);
/* Flushes and ends the current session after a long idle/sleep gap while the
 * reader stayed open, so subsequent reading starts a new session row. */
void tracker_break_session(tracker *t, int64_t present);
/* Clears active in-memory session tracking (e.g. after reader closes). */
void tracker_clear_active(tracker *t);
void tracker_close(tracker *t);

#endif
````

## File: src/updater.h
````c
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

/* Public for host-side parser and version comparison tests. */
int bs_update_parse_release(const char *json, bs_update_info *info);
int bs_update_version_compare(const char *a, const char *b);

#ifdef __cplusplus
}
#endif

#endif
````

## File: test/test_autostart.c
````c
#define _GNU_SOURCE
#include "autostart.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define ROOT "/tmp/bs_autostart_test"
#define CONFIG_DIR ROOT "/config"
#define BIN_DIR ROOT "/bin"
#define MOCK_BIN_DIR ROOT "/mock-bin"
#define STATS_PATH ROOT "/stats"
#define CONFIG_PATH CONFIG_DIR "/extensions.cfg"
#define SYSTEM_CONFIG_PATH CONFIG_DIR "/system-extensions.cfg"
#define BACKUP_PATH CONFIG_DIR "/extensions.cfg.backup"
#define HANDLER_PATH_TEST BIN_DIR "/beyondstats-handler.app"
#define DISABLED_PATH STATS_PATH "/autostart-disabled"
#define INVOKED_LOG ROOT "/invoked.log"

static const char stock_config[] =
    "fb2:@FB2_file:1:eink-reader.app:ICON_FB2\n"
    "epub:@EPUB_file:1:eink-reader_with_blink.app,eink-reader_with_epub2.app:ICON_EPUB\n"
    "cbz:@CBZ_file:1:eink-reader.app:ICON_CBZ\n";

static void write_text(const char *path, const char *text)
{
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    assert(fwrite(text, 1, strlen(text), file) == strlen(text));
    assert(fclose(file) == 0);
}

static char *read_text(const char *path)
{
    FILE *file = fopen(path, "rb");
    assert(file != NULL);
    assert(fseek(file, 0, SEEK_END) == 0);
    long size = ftell(file);
    assert(size >= 0 && fseek(file, 0, SEEK_SET) == 0);
    char *text = malloc((size_t)size + 1);
    assert(text != NULL);
    assert(fread(text, 1, (size_t)size, file) == (size_t)size);
    text[size] = '\0';
    assert(fclose(file) == 0);
    return text;
}

static void write_exec_script(const char *path, const char *body)
{
    write_text(path, body);
    assert(chmod(path, 0755) == 0);
}

static void run_handler(const char *book_arg, char *out, size_t out_size)
{
    unlink(INVOKED_LOG);
    pid_t pid = fork();
    assert(pid >= 0);
    if (pid == 0) {
        setenv("BEYONDSTATS_APP", MOCK_BIN_DIR "/BeyondStats.app", 1);
        setenv("BEYONDSTATS_USER_EXTENSIONS", CONFIG_PATH, 1);
        setenv("BEYONDSTATS_SYSTEM_EXTENSIONS", SYSTEM_CONFIG_PATH, 1);
        setenv("BEYONDSTATS_APP_DIRS", MOCK_BIN_DIR, 1);
        setenv("BEYONDSTATS_FALLBACK_READER", MOCK_BIN_DIR "/eink-reader.app", 1);
        execl("/bin/sh", "sh", HANDLER_PATH_TEST, book_arg, (char *)NULL);
        _exit(127);
    }
    int status = 0;
    assert(waitpid(pid, &status, 0) == pid);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    char *logged = read_text(INVOKED_LOG);
    snprintf(out, out_size, "%s", logged);
    free(logged);
}

static void reset_files(void)
{
    mkdir(ROOT, 0755);
    mkdir(CONFIG_DIR, 0755);
    mkdir(BIN_DIR, 0755);
    mkdir(MOCK_BIN_DIR, 0755);
    mkdir(STATS_PATH, 0755);
    unlink(CONFIG_PATH);
    unlink(SYSTEM_CONFIG_PATH);
    unlink(BACKUP_PATH);
    unlink(HANDLER_PATH_TEST);
    unlink(DISABLED_PATH);
    unlink(INVOKED_LOG);
    write_text(SYSTEM_CONFIG_PATH, stock_config);
    write_text(CONFIG_PATH, stock_config);
}

int main(void)
{
    bs_autostart_status status;
    reset_files();

    assert(bs_autostart_prepare(&status));
    assert(status.enabled);
    assert(status.third_party_reader == BS_READER_NONE);
    assert(access(HANDLER_PATH_TEST, X_OK) == 0);
    char *config = read_text(CONFIG_PATH);
    assert(strstr(config, "fb2:@FB2_file:1:beyondstats-handler.app,eink-reader.app"));
    assert(strstr(config, "epub:@EPUB_file:1:beyondstats-handler.app,eink-reader_with_blink.app"));
    assert(strstr(config, "cbz:@CBZ_file:1:beyondstats-handler.app,eink-reader.app"));
    free(config);

    assert(rmdir(STATS_PATH) == 0);
    write_text(STATS_PATH, "not a directory");
    bs_autostart_set(0, &status);
    assert(status.enabled);
    assert(strstr(status.message, "Could not save autostart setting"));
    assert(access(HANDLER_PATH_TEST, F_OK) == 0);
    assert(unlink(STATS_PATH) == 0);
    assert(mkdir(STATS_PATH, 0755) == 0);

    bs_autostart_set(0, &status);
    assert(!status.enabled);
    assert(access(DISABLED_PATH, F_OK) == 0);
    assert(access(HANDLER_PATH_TEST, F_OK) != 0);
    config = read_text(CONFIG_PATH);
    assert(strstr(config, "beyondstats-handler.app") == NULL);
    free(config);

    assert(bs_autostart_prepare(&status));
    assert(!status.enabled);
    assert(access(HANDLER_PATH_TEST, F_OK) != 0);

    bs_autostart_set(1, &status);
    assert(status.enabled);
    assert(access(DISABLED_PATH, F_OK) != 0);
    assert(access(HANDLER_PATH_TEST, F_OK) == 0);

    /* KOReader leaves a marker-only user file after all associations are
     * disabled. Missing formats must inherit their firmware entries without
     * discarding either KOReader's marker or unrelated comments. */
    reset_files();
    const char *markers = "#koreader\n#beyondstats";
    write_text(CONFIG_PATH, markers);
    bs_autostart_get(&status);
    assert(!status.enabled && status.available);
    assert(bs_autostart_prepare(&status));
    assert(status.enabled && status.available);
    config = read_text(CONFIG_PATH);
    assert(strstr(config, markers) == config);
    assert(strstr(config,
        "epub:@EPUB_file:1:beyondstats-handler.app,eink-reader_with_blink.app"));
    assert(strstr(config,
        "fb2:@FB2_file:1:beyondstats-handler.app,eink-reader.app"));
    assert(strstr(config,
        "cbz:@CBZ_file:1:beyondstats-handler.app,eink-reader.app"));
    char *unchanged = strdup(config);
    assert(unchanged != NULL);
    free(config);
    assert(bs_autostart_prepare(&status));
    config = read_text(CONFIG_PATH);
    assert(strcmp(config, unchanged) == 0);
    free(unchanged);
    free(config);
    char *backup = read_text(BACKUP_PATH);
    assert(strcmp(backup, markers) == 0);
    free(backup);
    char *handler = read_text(HANDLER_PATH_TEST);
    assert(strstr(handler, "# BeyondStats autostart v3"));
    assert(strstr(handler, "after_self=0"));
    free(handler);

    bs_autostart_set(0, &status);
    assert(!status.enabled);
    config = read_text(CONFIG_PATH);
    assert(strstr(config, markers) == config);
    assert(strstr(config, "beyondstats-handler.app") == NULL);
    free(config);

    /* When KOReader owns a format, keep it first and put BeyondStats directly
     * before the stock reader so selecting BeyondStats uses the stock path. */
    reset_files();
    const char *mixed =
        "#koreader\n"
        "pdf:@PDF_file:1:koreader.app,eink-reader.app:ICON_PDF\n"
        "epub:@EPUB_file:1:koreader.app,eink-reader.app:ICON_EPUB";
    write_text(CONFIG_PATH, mixed);
    assert(bs_autostart_prepare(&status));
    assert(status.enabled && status.available);
    assert(status.third_party_reader == BS_READER_KOREADER);
    assert(strcmp(status.message, "KOReader association detected") == 0);
    config = read_text(CONFIG_PATH);
    assert(strstr(config,
        "pdf:@PDF_file:1:koreader.app,eink-reader.app:ICON_PDF"));
    assert(strstr(config,
        "epub:@EPUB_file:1:koreader.app,beyondstats-handler.app,eink-reader.app"));
    free(config);
    backup = read_text(BACKUP_PATH);
    assert(strcmp(backup, mixed) == 0);
    free(backup);

    bs_autostart_set(0, &status);
    assert(!status.enabled && status.available);
    config = read_text(CONFIG_PATH);
    assert(strstr(config,
        "epub:@EPUB_file:1:koreader.app,eink-reader.app:ICON_EPUB"));
    assert(strstr(config, "beyondstats-handler.app") == NULL);
    free(config);

    reset_files();
    write_text(CONFIG_PATH,
        "epub:@EPUB_file:1:plato.app,eink-reader.app:ICON_EPUB\n");
    assert(bs_autostart_prepare(&status));
    assert(status.enabled && status.available);
    assert(status.third_party_reader == BS_READER_OTHER);
    assert(strcmp(status.message, "Another reader is registered") == 0);
    config = read_text(CONFIG_PATH);
    assert(strstr(config,
        "plato.app,beyondstats-handler.app,eink-reader.app"));
    free(config);

    /* A present but malformed user entry is not silently shadowed by the
     * firmware fallback. */
    reset_files();
    const char *malformed =
        "#koreader\n"
        "epub:@EPUB_file:1:eink-reader.app";
    write_text(CONFIG_PATH, malformed);
    bs_autostart_get(&status);
    assert(!status.enabled && !status.available);
    assert(strcmp(status.message,
                  "Handler configuration is unavailable") == 0);
    assert(!bs_autostart_prepare(&status));
    config = read_text(CONFIG_PATH);
    assert(strcmp(config, malformed) == 0);
    free(config);
    assert(access(HANDLER_PATH_TEST, F_OK) != 0);

    /* Non-executable handler must be detected as not enabled and repaired by prepare(). */
    reset_files();
    assert(bs_autostart_prepare(&status));
    assert(status.enabled);
    assert(chmod(HANDLER_PATH_TEST, 0644) == 0);
    bs_autostart_get(&status);
    assert(!status.enabled && status.available);
    assert(bs_autostart_prepare(&status));
    assert(status.enabled && access(HANDLER_PATH_TEST, X_OK) == 0);

    /* Failing apply_autostart() in bs_autostart_set() must NOT persist autostart-disabled. */
    reset_files();
    unlink(CONFIG_PATH);
    unlink(SYSTEM_CONFIG_PATH);
    bs_autostart_set(0, &status);
    assert(access(DISABLED_PATH, F_OK) != 0);

    /* Live execution of generated beyondstats-handler.app on Book.FB2,
     * KOReader partial overrides, and eink-reader_with_blink.app. */
    reset_files();
    write_exec_script(MOCK_BIN_DIR "/BeyondStats.app", "#!/bin/sh\nexit 0\n");
    write_exec_script(MOCK_BIN_DIR "/eink-reader.app",
                      "#!/bin/sh\nprintf 'eink-reader:%s' \"$1\" > " INVOKED_LOG "\n");
    write_exec_script(MOCK_BIN_DIR "/eink-reader_with_blink.app",
                      "#!/bin/sh\nprintf 'blink:%s' \"$1\" > " INVOKED_LOG "\n");
    write_exec_script(MOCK_BIN_DIR "/fb2-reader.app",
                      "#!/bin/sh\nprintf 'fb2-reader:%s' \"$1\" > " INVOKED_LOG "\n");
    write_exec_script(MOCK_BIN_DIR "/cbz-reader.app",
                      "#!/bin/sh\nprintf 'cbz-reader:%s' \"$1\" > " INVOKED_LOG "\n");

    write_text(SYSTEM_CONFIG_PATH,
               "fb2:@FB2_file:1:fb2-reader.app,eink-reader.app:ICON_FB2\n"
               "epub:@EPUB_file:1:eink-reader_with_blink.app,eink-reader.app:ICON_EPUB\n"
               "cbz:@CBZ_file:1:cbz-reader.app,eink-reader.app:ICON_CBZ\n");
    write_text(CONFIG_PATH,
               "fb2:@FB2_file:1:eink-reader.app:ICON_FB2\n"
               "epub:@EPUB_file:1:eink-reader_with_blink.app,eink-reader.app:ICON_EPUB\n"
               "cbz:@CBZ_file:1:eink-reader.app:ICON_CBZ\n");
    assert(bs_autostart_prepare(&status));
    assert(status.enabled);

    /* Case 1: eink-reader_with_blink.app selected for .epub */
    char invoked[256];
    run_handler("/books/Novel.EPUB", invoked, sizeof(invoked));
    assert(strcmp(invoked, "blink:/books/Novel.EPUB") == 0);

    /* Case 2: Uppercase Book.FB2, Book.FB2.ZIP, Book.FB2.GZ match fb2: */
    write_text(CONFIG_PATH,
               "fb2:@FB2_file:1: beyondstats-handler.app , ../evil.app , fb2-reader.app :ICON_FB2\r\n"
               "epub:@EPUB_file:1:beyondstats-handler.app,eink-reader_with_blink.app:ICON_EPUB\r\n");
    run_handler("/books/Book.FB2", invoked, sizeof(invoked));
    assert(strcmp(invoked, "fb2-reader:/books/Book.FB2") == 0);
    run_handler("/books/Book.FB2.ZIP", invoked, sizeof(invoked));
    assert(strcmp(invoked, "fb2-reader:/books/Book.FB2.ZIP") == 0);
    run_handler("/books/Book.FB2.GZ", invoked, sizeof(invoked));
    assert(strcmp(invoked, "fb2-reader:/books/Book.FB2.GZ") == 0);

    /* Case 3: KOReader partial override (user config lacks fb2:) falls back to system config */
    write_text(CONFIG_PATH,
               "#koreader\n"
               "epub:@EPUB_file:1:koreader.app,beyondstats-handler.app,eink-reader.app:ICON_EPUB\n");
    run_handler("/books/Partial.FB2", invoked, sizeof(invoked));
    assert(strcmp(invoked, "fb2-reader:/books/Partial.FB2") == 0);

    /* Case 4: User config lacks beyondstats-handler.app on epub: falls back to system config */
    write_text(CONFIG_PATH,
               "#koreader\n"
               "epub:@EPUB_file:1:koreader.app:ICON_EPUB\n");
    run_handler("/books/Fallback.epub", invoked, sizeof(invoked));
    assert(strcmp(invoked, "blink:/books/Fallback.epub") == 0);

    /* Case 5: CBZ matches cbz: */
    run_handler("/books/Comic.CBZ", invoked, sizeof(invoked));
    assert(strcmp(invoked, "cbz-reader:/books/Comic.CBZ") == 0);

    /* Case 6: Legacy betterstats-handler.app is kept while BetterStats.app
     * exists, then removed from extensions.cfg and bin/ once deleted. */
    reset_files();
    mkdir(ROOT "/applications", 0755);
    assert(setenv("BEYONDSTATS_INSTALL_ROOT", ROOT, 1) == 0);
    write_text(ROOT "/applications/BetterStats.app", "#!/bin/sh\n");
    write_exec_script(BIN_DIR "/betterstats-handler.app",
                      "#!/bin/sh\n# BetterStats autostart v2\n");
    write_text(CONFIG_PATH,
        "fb2:@FB2_file:1:betterstats-handler.app,eink-reader.app:ICON_FB2\n"
        "epub:@EPUB_file:1:betterstats-handler.app,eink-reader.app:ICON_EPUB\n"
        "cbz:@CBZ_file:1:betterstats-handler.app,eink-reader.app:ICON_CBZ\n");
    assert(bs_autostart_prepare(&status));
    assert(status.enabled);
    assert(access(BIN_DIR "/betterstats-handler.app", F_OK) == 0);
    config = read_text(CONFIG_PATH);
    assert(strstr(config, "betterstats-handler.app") != NULL);
    free(config);

    assert(unlink(ROOT "/applications/BetterStats.app") == 0);
    assert(bs_autostart_prepare(&status));
    assert(status.enabled);
    assert(status.third_party_reader == BS_READER_NONE);
    assert(access(BIN_DIR "/betterstats-handler.app", F_OK) != 0);
    config = read_text(CONFIG_PATH);
    assert(strstr(config, "betterstats-handler.app") == NULL);
    assert(strstr(config, "beyondstats-handler.app,eink-reader.app") != NULL);
    free(config);
    unsetenv("BEYONDSTATS_INSTALL_ROOT");

    puts("all autostart tests ok");
    return 0;
}
````

## File: test/test_daemon.c
````c
#define _GNU_SOURCE
#include "daemon.h"
#include "tracker.h"

#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define TEST_DIR "/tmp/bs_daemon_test"
#define PROC_DIR TEST_DIR "/proc"
#define STATS_DB_TEST TEST_DIR "/stats.db"
#define EXPLORER_DB_TEST TEST_DIR "/explorer.db"
#define MOCK_READER_PID 99999

static void write_cmdline_args(pid_t pid, const char *arg0, const char *arg1)
{
    char directory[128];
    char path[160];
    snprintf(directory, sizeof(directory), PROC_DIR "/%d", (int)pid);
    assert(mkdir(directory, 0755) == 0 || errno == EEXIST);
    snprintf(path, sizeof(path), "%s/cmdline", directory);
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    assert(fwrite(arg0, 1, strlen(arg0) + 1, file) == strlen(arg0) + 1);
    if (arg1)
        assert(fwrite(arg1, 1, strlen(arg1) + 1, file) == strlen(arg1) + 1);
    assert(fclose(file) == 0);
}

static void write_exe_link(pid_t pid, const char *target)
{
    char directory[128];
    char path[160];
    snprintf(directory, sizeof(directory), PROC_DIR "/%d", (int)pid);
    assert(mkdir(directory, 0755) == 0 || errno == EEXIST);
    snprintf(path, sizeof(path), "%s/exe", directory);
    unlink(path);
    assert(symlink(target, path) == 0);
}

static void remove_cmdline(pid_t pid)
{
    char directory[128];
    char path[160];
    snprintf(directory, sizeof(directory), PROC_DIR "/%d", (int)pid);
    snprintf(path, sizeof(path), "%s/cmdline", directory);
    unlink(path);
    snprintf(path, sizeof(path), "%s/exe", directory);
    unlink(path);
    rmdir(directory);
}

static double elapsed(const struct timespec *start, const struct timespec *end)
{
    return (double)(end->tv_sec - start->tv_sec)
        + (double)(end->tv_nsec - start->tv_nsec) / 1000000000.0;
}

static void sql_exec(sqlite3 *db, const char *sql)
{
    char *err = NULL;
    if (sqlite3_exec(db, sql, NULL, NULL, &err) != SQLITE_OK) {
        fprintf(stderr, "FAIL sql: %s\n%s\n", err ? err : "?", sql);
        sqlite3_free(err);
        exit(1);
    }
}

static long sql_q1(const char *db_path, const char *sql)
{
    sqlite3 *db = NULL;
    assert(sqlite3_open_v2(db_path, &db, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK);
    sqlite3_busy_timeout(db, 1000);
    sqlite3_stmt *st = NULL;
    long val = -999;
    assert(sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK);
    if (sqlite3_step(st) == SQLITE_ROW)
        val = (long)sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    sqlite3_close(db);
    return val;
}

static pid_t spawn_daemon(const char *exe)
{
    pid_t child = fork();
    assert(child >= 0);
    if (child == 0) {
        execl(exe, exe, "--daemon", (char *)NULL);
        _exit(127);
    }
    write_cmdline_args(child, "/mnt/ext1/applications/beyondstats/beyondstats-inkview-softfp",
                       "--daemon");
    return child;
}

static void wait_for_pidfile(void)
{
    for (int i = 0; i < 200 && access(PIDFILE, F_OK) != 0; ++i)
        usleep(10 * 1000);
    assert(access(PIDFILE, F_OK) == 0);
}

static int read_pidfile_val(void)
{
    FILE *f = fopen(PIDFILE, "r");
    if (!f)
        return 0;
    int pid = 0;
    if (fscanf(f, "%d", &pid) != 1)
        pid = 0;
    fclose(f);
    return pid;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--daemon") == 0)
        return run_daemon();

    mkdir(TEST_DIR, 0755);
    mkdir(PROC_DIR, 0755);
    unlink(PIDFILE);
    unlink(LEGACY_PIDFILE);
    unlink(STATS_DB_TEST);
    unlink(STATS_DB_TEST "-wal");
    unlink(STATS_DB_TEST "-shm");
    unlink(EXPLORER_DB_TEST);
    remove_cmdline(MOCK_READER_PID);

    /* Empty env variables must fall back to compiled defaults (AUD-039). */
    assert(setenv("BEYONDSTATS_DB", "", 1) == 0);
    assert(setenv("BEYONDSTATS_EXPLORER_DB", "", 1) == 0);
    assert(strcmp(stats_db_path(), STATS_DB) == 0);
    assert(strcmp(explorer_db_path(), EXPLORER_DB) == 0);

    /* Unrelated process with --daemon arg must NOT be matched or killed. */
    {
        pid_t dummy = fork();
        assert(dummy >= 0);
        if (dummy == 0) {
            sleep(30);
            _exit(0);
        }
        write_cmdline_args(dummy, "/usr/bin/other-service", "--daemon");
        FILE *pf = fopen(PIDFILE, "wb");
        assert(pf != NULL);
        fprintf(pf, "%d\n", (int)dummy);
        assert(fclose(pf) == 0);

        assert(stop_daemon() == 0);
        assert(kill(dummy, 0) == 0); /* Still alive: not mistaken for beyondstats */
        kill(dummy, SIGKILL);
        waitpid(dummy, NULL, 0);
        remove_cmdline(dummy);
    }

    FILE *explorer = fopen(EXPLORER_DB_TEST, "wb");
    assert(explorer != NULL && fclose(explorer) == 0);
    assert(setenv("BEYONDSTATS_DB", STATS_DB_TEST, 1) == 0);
    assert(setenv("BEYONDSTATS_EXPLORER_DB", EXPLORER_DB_TEST, 1) == 0);
    unsetenv("BEYONDSTATS_POLL_SECONDS");

    /* Test 1: Singleton lock + fast SIGTERM (< 1.0 s) across repeated cycles. */
    for (int cycle = 0; cycle < 3; ++cycle) {
        pid_t child = spawn_daemon(argv[0]);
        wait_for_pidfile();
        usleep(150 * 1000); /* Let the daemon block in poll(). */
        assert(read_pidfile_val() == (int)child);

        if (cycle == 0) {
            /* Concurrent second daemon must exit 0 immediately without replacing PIDFILE. */
            pid_t dup = fork();
            assert(dup >= 0);
            if (dup == 0) {
                execl(argv[0], argv[0], "--daemon", (char *)NULL);
                _exit(127);
            }
            int dup_status = 0;
            assert(waitpid(dup, &dup_status, 0) == dup);
            assert(WIFEXITED(dup_status) && WEXITSTATUS(dup_status) == 0);
            assert(kill(child, 0) == 0);
            assert(read_pidfile_val() == (int)child);
        }

        struct timespec start, end;
        assert(clock_gettime(CLOCK_MONOTONIC, &start) == 0);
        int stopped = stop_daemon();
        assert(clock_gettime(CLOCK_MONOTONIC, &end) == 0);
        if (stopped != 0)
            kill(child, SIGKILL);

        int status = 0;
        assert(waitpid(child, &status, 0) == child);
        remove_cmdline(child);
        assert(stopped == 0);
        assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
        assert(elapsed(&start, &end) < 1.0);
        assert(access(PIDFILE, F_OK) != 0);
    }

    /* Test 2: Reader-close flush & zero phantom time while eink-reader is closed. */
    unlink(STATS_DB_TEST);
    unlink(STATS_DB_TEST "-wal");
    unlink(STATS_DB_TEST "-shm");
    unlink(EXPLORER_DB_TEST);
    {
        sqlite3 *exp = NULL;
        assert(sqlite3_open(EXPLORER_DB_TEST, &exp) == SQLITE_OK);
        sql_exec(exp,
                 "CREATE TABLE books_impl (id INTEGER PRIMARY KEY, title TEXT, author TEXT);"
                 "CREATE TABLE files (book_id INTEGER, storageid INTEGER, fast_hash BLOB);"
                 "CREATE TABLE books_settings (bookid INTEGER, profileid INTEGER,"
                 " position TEXT, position_ts INTEGER, cpage INTEGER, npage INTEGER,"
                 " opentime INTEGER, completed INTEGER, completed_ts INTEGER);");
        long t0 = (long)time(NULL) - 10;
        char sql[512];
        snprintf(sql, sizeof sql,
                 "INSERT INTO books_impl VALUES (7,'DaemonBook','Author');"
                 "INSERT INTO files VALUES (7,1,x'aabb');"
                 "INSERT INTO books_settings VALUES (7,1,'p',%ld,10,300,%ld,0,0);",
                 t0, t0);
        sql_exec(exp, sql);
        sqlite3_close(exp);
    }

    assert(setenv("BEYONDSTATS_POLL_SECONDS", "1", 1) == 0);
    write_cmdline_args(MOCK_READER_PID, "/ebrmain/bin/eink-reader.app",
                       "/mnt/ext1/books/demo.epub");

    pid_t child = spawn_daemon(argv[0]);
    wait_for_pidfile();

    /* Let the daemon observe the open book while eink-reader is active. */
    usleep(2200 * 1000);
    /* Simulate closing eink-reader.app -> daemon must flush immediately and
     * stop accumulating present while the reader is closed. */
    remove_cmdline(MOCK_READER_PID);
    usleep(1600 * 1000);

    long flushed = sql_q1(STATS_DB_TEST,
                          "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
                          " WHERE book_id=7");
    assert(flushed >= 1);

    /* Wait 2.5 s more with reader closed: zero phantom time may be added. */
    usleep(2500 * 1000);
    assert(stop_daemon() == 0);
    int status = 0;
    assert(waitpid(child, &status, 0) == child);
    remove_cmdline(child);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);

    long after_closed = sql_q1(STATS_DB_TEST,
                               "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
                               " WHERE book_id=7");
    assert(after_closed == flushed);

    /* Test 3 (AUD-306): Upgraded-daemon handoff when existing daemon's
     * /proc/<pid>/exe points to an older release path. */
    {
        pid_t old_daemon = spawn_daemon(argv[0]);
        wait_for_pidfile();
        usleep(150 * 1000);
        assert(read_pidfile_val() == (int)old_daemon);
        write_exe_link(old_daemon,
                       "/mnt/ext1/applications/beyondstats/releases/f75/beyondstats-inkview-softfp");

        pid_t new_daemon = spawn_daemon(argv[0]);
        /* Wait for old_daemon to exit gracefully on SIGTERM from new_daemon. */
        int old_status = 0;
        assert(waitpid(old_daemon, &old_status, 0) == old_daemon);
        assert(WIFEXITED(old_status) && WEXITSTATUS(old_status) == 0);
        remove_cmdline(old_daemon);

        /* Wait until PIDFILE reflects new_daemon's PID. */
        for (int i = 0; i < 200 && read_pidfile_val() != (int)new_daemon; ++i)
            usleep(10 * 1000);
        assert(read_pidfile_val() == (int)new_daemon);
        assert(kill(new_daemon, 0) == 0);

        /* Cleanly stop the upgraded daemon. */
        assert(stop_daemon() == 0);
        int new_status = 0;
        assert(waitpid(new_daemon, &new_status, 0) == new_daemon);
        remove_cmdline(new_daemon);
        assert(WIFEXITED(new_status) && WEXITSTATUS(new_status) == 0);
        assert(access(PIDFILE, F_OK) != 0);
    }

    puts("all daemon tests ok");
    return 0;
}
````

## File: test/test_icons.c
````c
#include "app_icons.h"
#include "app_icons_data.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>
#include <unistd.h>

static char *read_all(const char *path, size_t *length)
{
    FILE *file = fopen(path, "rb");
    assert(file);
    assert(fseek(file, 0, SEEK_END) == 0);
    long size = ftell(file);
    assert(size >= 0);
    rewind(file);
    char *data = malloc((size_t)size + 1);
    assert(data);
    assert(fread(data, 1, (size_t)size, file) == (size_t)size);
    fclose(file);
    data[size] = '\0';
    *length = (size_t)size;
    return data;
}

static void write_all(const char *path, const char *text)
{
    FILE *file = fopen(path, "wb");
    assert(file);
    size_t length = strlen(text);
    assert(fwrite(text, 1, length, file) == length);
    fclose(file);
}

static char *json_text(sqlite3 *db, const char *sql, const char *json)
{
    sqlite3_stmt *statement = NULL;
    assert(sqlite3_prepare_v2(db, sql, -1, &statement, NULL) == SQLITE_OK);
    assert(sqlite3_bind_text(statement, 1, json, -1, SQLITE_TRANSIENT) == SQLITE_OK);
    assert(sqlite3_step(statement) == SQLITE_ROW);
    const unsigned char *text = sqlite3_column_text(statement, 0);
    assert(text);
    char *copy = strdup((const char *)text);
    assert(copy);
    sqlite3_finalize(statement);
    return copy;
}

static long json_int(sqlite3 *db, const char *sql, const char *json)
{
    sqlite3_stmt *statement = NULL;
    assert(sqlite3_prepare_v2(db, sql, -1, &statement, NULL) == SQLITE_OK);
    assert(sqlite3_bind_text(statement, 1, json, -1, SQLITE_TRANSIENT) == SQLITE_OK);
    assert(sqlite3_step(statement) == SQLITE_ROW);
    long value = sqlite3_column_int64(statement, 0);
    sqlite3_finalize(statement);
    return value;
}

static void expect_path(sqlite3 *db, const char *json, const char *field,
                        const char *expected)
{
    char sql[256];
    snprintf(sql, sizeof(sql), "SELECT json_extract(?1,'%s')", field);
    char *value = json_text(db, sql, json);
    assert(strcmp(value, expected) == 0);
    free(value);
}

int main(void)
{
    /* Both icons are 8-bit palette BMPs sized for the PocketBook launcher. */
    assert(sizeof(bs_icon_normal_bmp) == sizeof(bs_icon_focused_bmp));
    for (int i = 0; i < 2; ++i) {
        const unsigned char *bmp = i ? bs_icon_focused_bmp : bs_icon_normal_bmp;
        assert(bmp[0] == 'B' && bmp[1] == 'M');
        int width = bmp[18] | (bmp[19] << 8);
        int height = bmp[22] | (bmp[23] << 8);
        int bits = bmp[28] | (bmp[29] << 8);
        assert(width == 106 && height == 128 && bits == 8);
    }

    char root_template[] = "/tmp/bs_icons_test_XXXXXX";
    char *root = mkdtemp(root_template);
    assert(root);
    assert(bs_icons_install(root) == 0);

    char path[512];
    snprintf(path, sizeof(path), "%s/applications/icons/beyondstats.bmp", root);
    size_t length = 0;
    char *normal = read_all(path, &length);
    assert(length == sizeof(bs_icon_normal_bmp));
    assert(memcmp(normal, bs_icon_normal_bmp, length) == 0);
    free(normal);

    snprintf(path, sizeof(path), "%s/applications/icons/beyondstats_f.bmp", root);
    char *focused = read_all(path, &length);
    assert(length == sizeof(bs_icon_focused_bmp));
    assert(memcmp(focused, bs_icon_focused_bmp, length) == 0);
    free(focused);

    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json", root);
    char *first = read_all(path, &length);
    sqlite3 *db = NULL;
    assert(sqlite3_open(":memory:", &db) == SQLITE_OK);
    char expected[512];
    snprintf(expected, sizeof(expected), "%s/applications/icons/beyondstats.bmp", root);
    expect_path(db, first, "$.applications.U_beyondstats.icon", expected);
    snprintf(expected, sizeof(expected), "%s/applications/icons/beyondstats_f.bmp", root);
    expect_path(db, first, "$.applications.U_beyondstats.focused_icon", expected);
    snprintf(expected, sizeof(expected), "%s/applications/BeyondStats.app", root);
    expect_path(db, first, "$.applications.U_beyondstats.path", expected);
    expect_path(db, first, "$.applications.U_beyondstats.title", "BeyondStats");
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_beyondstats'", first) == 1);

    /* Re-running is a no-op: no duplicate group entry and identical JSON. */
    assert(bs_icons_install(root) == 0);
    char *second = read_all(path, &length);
    assert(strcmp(first, second) == 0);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_beyondstats'", second) == 1);
    free(second);
    free(first);

    /* Repair an old/broken entry whose icon was wrong and whose group entry
     * was added before the new logo existed. */
    write_all(path,
        "{\"applications\":{\"U_beyondstats\":{\"path\":\"/old\","
        "\"title\":\"Old\",\"icon\":{\"path\":\"wrong.bmp\"}}},"
        "\"view\":{\"groups\":[{\"title\":\"@General\","
        "\"apps\":[\"PB_Reader\"]}]}}");
    assert(bs_icons_install(root) == 0);
    char *repaired = read_all(path, &length);
    snprintf(expected, sizeof(expected), "%s/applications/icons/beyondstats.bmp", root);
    expect_path(db, repaired, "$.applications.U_beyondstats.icon", expected);
    snprintf(expected, sizeof(expected), "%s/applications/BeyondStats.app", root);
    expect_path(db, repaired, "$.applications.U_beyondstats.path", expected);
    expect_path(db, repaired, "$.applications.U_beyondstats.title", "BeyondStats");
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_beyondstats'", repaired) == 1);
    free(repaired);

    /* A legacy entry is preserved while its app exists, then both its
     * application entry and group references are removed after the user
     * deletes the old BetterStats app. */
    snprintf(path, sizeof(path), "%s/applications/BetterStats.app", root);
    write_all(path, "legacy app");
    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json", root);
    write_all(path,
        "{\"applications\":{\"U_betterstats\":{\"path\":\"/old\","
        "\"title\":\"Better Stats\"},\"U_beyondstats\":{\"path\":\"/new\"}},"
        "\"view\":{\"groups\":[{\"title\":\"@General\","
        "\"apps\":[\"U_betterstats\",\"U_beyondstats\"]},"
        "{\"title\":\"@Services\",\"apps\":[\"PB_Cloud\",\"U_betterstats\"]}]}}");
    assert(bs_icons_install(root) == 0);
    char *legacy_kept = read_all(path, &length);
    assert(json_int(db, "SELECT json_type(?1,'$.applications.U_betterstats')='object'",
                    legacy_kept) == 1);
    snprintf(path, sizeof(path), "%s/applications/BetterStats.app", root);
    assert(unlink(path) == 0);
    assert(bs_icons_install(root) == 0);
    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json", root);
    char *legacy_gone = read_all(path, &length);
    assert(json_int(db, "SELECT json_type(?1,'$.applications.U_betterstats') IS NULL",
                    legacy_gone) == 1);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups') AS g,"
                        " json_each(g.value,'$.apps') AS a"
                        " WHERE a.value='U_betterstats'", legacy_gone) == 0);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_beyondstats'", legacy_gone) == 1);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[1].apps')"
                        " WHERE value='PB_Cloud'", legacy_gone) == 1);
    free(legacy_kept);
    free(legacy_gone);

    /* Non-standard view.json shapes (no view object, empty groups, or a group
     * without an apps array) must not fail or mutate unrelated groups. */
    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json", root);
    write_all(path, "{\"applications\":{\"U_betterstats\":{\"path\":\"/old\"}}}");
    assert(bs_icons_install(root) == 0);
    char *no_view = read_all(path, &length);
    assert(json_int(db, "SELECT json_type(?1,'$.applications.U_betterstats') IS NULL",
                    no_view) == 1);
    assert(json_int(db, "SELECT json_type(?1,'$.applications.U_beyondstats')='object'",
                    no_view) == 1);
    assert(json_int(db, "SELECT json_type(?1,'$.view') IS NULL", no_view) == 1);
    free(no_view);

    write_all(path, "{\"applications\":{},\"view\":{\"groups\":[]}}");
    assert(bs_icons_install(root) == 0);
    char *empty_groups = read_all(path, &length);
    assert(json_int(db, "SELECT json_array_length(?1,'$.view.groups')",
                    empty_groups) == 0);
    free(empty_groups);

    write_all(path,
        "{\"applications\":{},\"view\":{\"groups\":["
        "{\"title\":\"@General\",\"apps\":[\"U_betterstats\",\"PB_Reader\"]},"
        "{\"title\":\"@Divider\"}]}}");
    assert(bs_icons_install(root) == 0);
    char *mixed_groups = read_all(path, &length);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_betterstats'", mixed_groups) == 0);
    assert(json_int(db, "SELECT COUNT(*) FROM json_each(?1,'$.view.groups[0].apps')"
                        " WHERE value='U_beyondstats'", mixed_groups) == 1);
    assert(json_int(db, "SELECT json_type(?1,'$.view.groups[1].apps') IS NULL",
                    mixed_groups) == 1);
    free(mixed_groups);

    sqlite3_close(db);

    /* Cleanup the temporary tree. */
    snprintf(path, sizeof(path), "%s/applications/icons/beyondstats.bmp", root);
    unlink(path);
    snprintf(path, sizeof(path), "%s/applications/icons/beyondstats_f.bmp", root);
    unlink(path);
    snprintf(path, sizeof(path), "%s/applications/icons", root);
    rmdir(path);
    snprintf(path, sizeof(path), "%s/applications", root);
    rmdir(path);
    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json.beyondstats-backup", root);
    unlink(path);
    snprintf(path, sizeof(path), "%s/system/config/desktop/view.json", root);
    unlink(path);
    snprintf(path, sizeof(path), "%s/system/config/desktop", root);
    rmdir(path);
    snprintf(path, sizeof(path), "%s/system/config", root);
    rmdir(path);
    snprintf(path, sizeof(path), "%s/system", root);
    rmdir(path);
    rmdir(root);
    puts("all icon installer tests ok");
    return 0;
}
````

## File: .gitattributes
````
* text=auto
.gitattributes text eol=lf
*.sh text eol=lf
packaging/BeyondStats.app text eol=lf
packaging/activate-release text eol=lf
packaging/INSTALL.txt text eol=lf
to_install/**/BeyondStats.app text eol=lf
to_install/**/activate-release text eol=lf
to_install/**/current text eol=lf
to_install/**/manifest text eol=lf
to_install/**/SHA256SUMS text eol=lf
to_install/**/SCRIPTS.SHA256 text eol=lf
to_install/**/*.txt text eol=lf
Makefile text eol=lf
CMakeLists.txt text eol=lf
tools/Dockerfile.* text eol=lf
*.c text eol=lf
*.h text eol=lf
*.cpp text eol=lf
*.qml text eol=lf
*.qrc text eol=lf
qmldir text eol=lf
*.py text eol=lf
*.yml text eol=lf
*.yaml text eol=lf
*.md text eol=lf
*.png binary
*.bmp binary
*.zip binary
````

## File: qt/src/installer.cpp
````cpp
#include "installer.h"

#include <cstdio>

#include <QByteArray>
#include <QString>

extern "C" {
#include "app_icons.h"
#include "autostart.h"
}

namespace {

constexpr const char *kDefaultInstallRoot = "/mnt/ext1";

QByteArray installRoot()
{
    const QByteArray env = qgetenv("BEYONDSTATS_INSTALL_ROOT");
    QByteArray root = env.isEmpty()
        ? QByteArray(kDefaultInstallRoot) : env;
    while (root.size() > 1 && root.endsWith('/'))
        root.chop(1);
    return root;
}

AutostartStatus fromCore(const bs_autostart_status &source)
{
    AutostartStatus out;
    out.enabled = source.enabled != 0;
    out.available = source.available != 0;
    out.thirdPartyReader = source.third_party_reader;
    out.message = QString::fromUtf8(source.message);
    return out;
}

} // namespace

void ensureRegistered()
{
    if (qgetenv("BEYONDSTATS_PREPARED") == "1")
        return;
    /* Shared C installer: same icons and view.json repair path as the
     * Qt-free InkView --prepare entry point used on hard-float readers. */
    if (bs_icons_install(installRoot().constData()) != 0)
        std::fprintf(stderr, "beyondstats: could not register launcher icon\n");
}

AutostartStatus autostartStatus()
{
    bs_autostart_status status{};
    bs_autostart_get(&status);
    return fromCore(status);
}

AutostartStatus setAutostartEnabled(bool enabled)
{
    bs_autostart_status status{};
    bs_autostart_set(enabled, &status);
    return fromCore(status);
}
````

## File: test/test_updater.c
````c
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
        FILE *vf = fopen("VERSION", "r");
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

    puts("all updater tests ok");
    return 0;
}
````

## File: tools/check.sh
````bash
#!/bin/sh
# Regression tripwires for defects that previously escaped review.
set -eu

cd "$(dirname "$0")/.."
fail=0
cr=$(printf '\r')

fail_if_found() {
    label=$1
    shift
    if "$@"; then
        printf 'TRIPWIRE FAILED: %s\n' "$label" >&2
        fail=1
    else
        printf 'tripwire ok: %s\n' "$label"
    fi
}

# Only runtime/build inputs matter here. Documentation legitimately links to
# the upstream repository (README credits) and must not trip the OTA check.
fail_if_found "upstream OTA URL returned" \
    grep -R -I -q -n 'nikljuel/better-stats' src test qt inkview packaging Makefile CMakeLists.txt
fail_if_found "processEvents in Qt stats bridge" \
    grep -q -n 'processEvents(' qt/src/stats_bridge.cpp
fail_if_found "truncating QIODevice in Qt installer" \
    grep -q -n 'QIODevice::Truncate' qt/src/installer.cpp
fail_if_found "reading presence clock excludes suspend (needs CLOCK_BOOTTIME)" \
    sh -c '! grep -q "clock_gettime(CLOCK_BOOTTIME" src/daemon.c'
fail_if_found "content-height SetClip regression" \
    grep -q -n 'SetClip(0, 0, app.width, app.content_height)' inkview/main.c
fail_if_found "test -x without regular-file guard" \
    sh -c 'grep -n "\\[[[:space:]]*-x[[:space:]]" packaging/BeyondStats.app test/*.sh tools/*.sh | grep -v "\\[ -f " | grep -q .'
fail_if_found "legacy Better-Stats-Handler branding in UI/core" \
    grep -R -I -q -n 'Better-Stats-Handler' src qt inkview
fail_if_found "removed Wi-Fi OTA install/restart/disconnect path returned" \
    grep -R -I -q -n -E 'bs_update_install|bs_update_restart|NetDisconnect|bs_update_release_notes' src qt inkview

if LC_ALL=C grep -l "$cr" packaging/BeyondStats.app test/*.sh tools/*.sh >/dev/null 2>&1; then
    printf 'TRIPWIRE FAILED: CRLF in shipped scripts\n' >&2
    fail=1
else
    printf 'tripwire ok: shipped scripts use LF\n'
fi

# Heuristic only: sqlite3_column_text() may legally be passed after a NULL guard,
# so report direct uses for manual review without failing the build.
uses=$(grep -R -I -n -E 'strcmp\([^;]*sqlite3_column_text|strlen\([^;]*sqlite3_column_text|strrchr\([^;]*sqlite3_column_text' --include='*.c' src inkview qt 2>/dev/null || true)
if [ -n "$uses" ]; then
    printf 'tripwire warning: review direct sqlite3_column_text() uses:\n%s\n' "$uses" >&2
fi

if ! sh tools/check_hardfp_symbols.sh; then
    fail=1
fi

if [ "$fail" -ne 0 ]; then
    exit 1
fi
printf 'all regression tripwires passed\n'
````

## File: qt/src/stats_bridge.h
````c
#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

#include "updater.h"

#include <QPointer>
#include <QThread>

class QFileSystemWatcher;
class QTimer;
struct bs_context;

/* Bridge between QML and the existing C modules (tracker/stats_db). */
class StatsBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool inverted READ inverted NOTIFY invertedChanged)
    Q_PROPERTY(bool automaticUpdates READ automaticUpdates NOTIFY updateChanged)
    Q_PROPERTY(QString updateState READ updateState NOTIFY updateChanged)
    Q_PROPERTY(QString currentVersion READ currentVersion NOTIFY updateChanged)
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY updateChanged)
    Q_PROPERTY(int updateError READ updateError NOTIFY updateChanged)
    Q_PROPERTY(QString updateErrorKey READ updateErrorKey NOTIFY updateChanged)
    Q_PROPERTY(QString updateDetail READ updateDetail NOTIFY updateChanged)
    Q_PROPERTY(bool updateBusy READ updateBusy NOTIFY updateChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit StatsBridge(QObject *parent = nullptr);
    ~StatsBridge() override;

    Q_INVOKABLE QVariantMap overall();
    Q_INVOKABLE QVariantList readingBooks();
    Q_INVOKABLE QVariantList completedBooks();
    Q_INVOKABLE QVariantMap month(int year, int mon);
    Q_INVOKABLE QVariantMap year(int y);
    Q_INVOKABLE QVariantMap autostartStatus();
    Q_INVOKABLE QVariantMap setAutostartEnabled(bool enabled);
    Q_INVOKABLE void rebootDevice();
    Q_INVOKABLE void setAutomaticUpdates(bool enabled);
    Q_INVOKABLE void checkForUpdates();

    bool inverted() const;
    bool automaticUpdates() const;
    QString updateState() const;
    QString currentVersion() const;
    QString latestVersion() const;
    int updateError() const;
    QString updateErrorKey() const;
    QString updateDetail() const;
    bool updateBusy() const;
    QString lastError() const;
    void automaticUpdate();

signals:
    void invertedChanged();
    void updateChanged();
    void dataChanged();
    void lastErrorChanged();

private:
    void checkForUpdates(bool automatic);
    void setUpdateState(const char *state);
    void setLastError(const QString &message);
    void clearLastError();
    void recordError(const char *op, int code, const char *message);
    void setupDataWatcher();
    void refreshWatchedPaths();
    bool isPathWatched(const QString &dbPath) const;
    bool hasActiveDataWatch() const;
    QString currentDataFingerprint() const;
    void checkDataModified();

    bs_context *context_ = nullptr;
    bs_update_info update_{};
    QString updateState_ = QStringLiteral("idle");
    QString lastError_;
    QString openError_;
    bool inverted_ = false;
    bool updateBusy_ = false;
    QFileSystemWatcher *watcher_ = nullptr;
    QTimer *debounceTimer_ = nullptr;
    QTimer *inversionTimer_ = nullptr;
    QPointer<QThread> updateWorker_;
    QString dataFingerprint_;
};
````

## File: src/daemon.c
````c
#define _GNU_SOURCE
#include "daemon.h"
#include "tracker.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#ifndef PROC_ROOT
#define PROC_ROOT "/proc"
#endif

static volatile sig_atomic_t running = 1;
static int sig_pipe[2] = {-1, -1};

static void on_term(int sig)
{
    int saved_errno = errno;
    (void)sig;
    running = 0;
    if (sig_pipe[1] >= 0) {
        char b = 1;
        ssize_t r = write(sig_pipe[1], &b, 1);
        (void)r;
    }
    errno = saved_errno;
}

/* Clock for the reading-presence gaps. It MUST keep counting while the device
 * is suspended: PocketBook suspends the CPU between page turns while a page is
 * being read, so CLOCK_MONOTONIC (which stops during suspend) credited only the
 * few awake seconds around each page turn -- about 4 minutes for 2 hours of
 * reading. CLOCK_BOOTTIME includes suspend and, like MONOTONIC, never steps
 * with the RTC. Locked standby is still excluded by PRESENCE_GAP_SECONDS (a
 * locked device wakes only every few minutes) and by SECONDS_PER_PAGE_CAP. */
static int64_t presence_clock_seconds(void)
{
    struct timespec ts;
#ifdef CLOCK_BOOTTIME
    if (clock_gettime(CLOCK_BOOTTIME, &ts) == 0)
        return (int64_t)ts.tv_sec;
#endif
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0)
        return (int64_t)ts.tv_sec;
    return (int64_t)time(NULL);
}

static int configured_poll_seconds(void)
{
    const char *env = getenv("BEYONDSTATS_POLL_SECONDS");
    if (!env || !*env)
        return POLL_SECONDS;
    char *end = NULL;
    long val = strtol(env, &end, 10);
    if (end == env || *end != '\0' || val < 1 || val > POLL_SECONDS)
        return POLL_SECONDS;
    return (int)val;
}

static int contains_ci(const char *haystack, size_t len, const char *needle)
{
    size_t nlen = strlen(needle);
    if (nlen == 0 || len < nlen)
        return 0;
    for (size_t i = 0; i + nlen <= len; ++i) {
        size_t j = 0;
        while (j < nlen
               && tolower((unsigned char)haystack[i + j])
                      == tolower((unsigned char)needle[j]))
            ++j;
        if (j == nlen)
            return 1;
    }
    return 0;
}

static int daemon_pid_matches(int pid)
{
    char path[128];
    snprintf(path, sizeof(path), PROC_ROOT "/%d/cmdline", pid);
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    char cmdline[512];
    size_t n = fread(cmdline, 1, sizeof(cmdline), f);
    fclose(f);
    if (n == 0)
        return 0;

    char *arg1 = memchr(cmdline, '\0', n);
    if (!arg1)
        return 0;

    /* Verify argv[0] basename contains "beyondstats" to prevent matching
     * unrelated daemons on PID reuse. */
    const char *base = cmdline;
    for (const char *p = cmdline; p < arg1; ++p)
        if (*p == '/')
            base = p + 1;
    size_t base_len = (size_t)(arg1 - base);
    if (!contains_ci(base, base_len, "beyondstats"))
        return 0;

    static const char expected[] = "--daemon";
    size_t remaining = n - (size_t)(arg1 + 1 - cmdline);
    return remaining >= sizeof(expected)
        && memcmp(arg1 + 1, expected, sizeof(expected)) == 0;
}

static int is_numeric_name(const char *s)
{
    if (!s || !*s)
        return 0;
    while (*s) {
        if (*s < '0' || *s > '9')
            return 0;
        ++s;
    }
    return 1;
}

/* Detect whether the PocketBook stock reader (eink-reader) is currently active
 * by scanning PROC_ROOT for /proc/<pid>/cmdline whose argv[0] contains
 * "eink-reader". */
static int reader_process_active(void)
{
    DIR *dir = opendir(PROC_ROOT);
    if (!dir)
        return 0;
    struct dirent *ent;
    int active = 0;
    while ((ent = readdir(dir)) != NULL) {
        if (!is_numeric_name(ent->d_name))
            continue;
        char path[128];
        int n = snprintf(path, sizeof(path), PROC_ROOT "/%s/cmdline", ent->d_name);
        if (n <= 0 || (size_t)n >= sizeof(path))
            continue;
        FILE *f = fopen(path, "rb");
        if (!f)
            continue;
        char cmdline[512];
        size_t got = fread(cmdline, 1, sizeof(cmdline), f);
        fclose(f);
        if (got == 0)
            continue;
        const char *nul = memchr(cmdline, '\0', got);
        size_t arg0_len = nul ? (size_t)(nul - cmdline) : got;
        if (contains_ci(cmdline, arg0_len, "eink-reader")) {
            active = 1;
            break;
        }
    }
    closedir(dir);
    return active;
}

/* Returns 1 if the running daemon PID is the same executable (or cannot be
 * distinguished, e.g. in mock PROC_ROOT tests), 0 if it is a different/deleted
 * executable from an older release that should be replaced on upgrade. */
static int daemon_exe_matches_self(int pid)
{
    char self_exe[512];
    ssize_t self_len = readlink("/proc/self/exe", self_exe, sizeof(self_exe) - 1);
    if (self_len <= 0)
        return 1;
    self_exe[self_len] = '\0';

    char other_link[128];
    snprintf(other_link, sizeof(other_link), PROC_ROOT "/%d/exe", pid);
    char other_exe[512];
    ssize_t other_len = readlink(other_link, other_exe, sizeof(other_exe) - 1);
    if (other_len <= 0)
        return 1;
    other_exe[other_len] = '\0';
    return strcmp(self_exe, other_exe) == 0;
}

/* Only remove a stale PID file if no live daemon currently holds its flock. */
static void cleanup_stale_pidfile(void)
{
    int fd = open(PIDFILE, O_RDWR | O_CLOEXEC);
    if (fd < 0)
        return;
    if (flock(fd, LOCK_EX | LOCK_NB) == 0)
        unlink(PIDFILE);
    close(fd);
}

/* A stale PID can point at an unrelated process after USB mode. */
static int active_daemon_pid(void)
{
    FILE *f = fopen(PIDFILE, "r");
    if (!f)
        return 0;
    char line[32];
    int pid = 0;
    if (fgets(line, sizeof(line), f)) {
        unsigned int parsed = 0;
        const char *p = line;
        while (*p >= '0' && *p <= '9'
               && parsed <= (2147483647u - (unsigned int)(*p - '0')) / 10u)
            parsed = parsed * 10u + (unsigned int)(*p++ - '0');
        if (p != line && (*p == '\n' || *p == '\0') && parsed > 0)
            pid = (int)parsed;
    }
    fclose(f);
    if (pid == (int)getpid())
        return 0;
    if (pid > 0 && kill(pid, 0) == 0 && daemon_pid_matches(pid))
        return pid;
    cleanup_stale_pidfile();
    return 0;
}

int stop_daemon(void)
{
    int pid = active_daemon_pid();
    if (pid <= 0)
        return 0;
    if (kill(pid, SIGTERM) != 0)
        return active_daemon_pid() ? -1 : 0;

    const struct timespec slice = {0, 50 * 1000 * 1000};
    for (int i = 0; i < 100; ++i) {
        if (active_daemon_pid() != pid)
            return 0;
        nanosleep(&slice, NULL);
    }
    return active_daemon_pid() == pid ? -1 : 0;
}

/* Atomically acquire the singleton lock on PIDFILE and write our PID.
 * Returns >= 0 (lock fd to hold until exit), -1 if already locked by another
 * daemon, or -2 on I/O error. */
static int acquire_pidfile(void)
{
    int fd = open(PIDFILE, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    if (fd < 0)
        return -2;
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
        int err = errno;
        close(fd);
        return (err == EWOULDBLOCK || err == EAGAIN) ? -1 : -2;
    }
    char buf[32];
    int len = snprintf(buf, sizeof(buf), "%d\n", (int)getpid());
    if (len <= 0 || ftruncate(fd, 0) != 0 || lseek(fd, 0, SEEK_SET) != 0) {
        close(fd);
        return -2;
    }
    size_t written = 0;
    while (written < (size_t)len) {
        ssize_t n = write(fd, buf + written, (size_t)len - written);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            close(fd);
            return -2;
        }
        written += (size_t)n;
    }
    return fd;
}

static void redirect_stdio(void)
{
    int devnull = open("/dev/null", O_RDWR);
    if (devnull < 0)
        return;
    dup2(devnull, STDIN_FILENO);
    dup2(devnull, STDOUT_FILENO);
    dup2(devnull, STDERR_FILENO);
    if (devnull > STDERR_FILENO)
        close(devnull);
}

static void close_inherited_fds(void)
{
    long limit = sysconf(_SC_OPEN_MAX);
    if (limit < 3 || limit > 4096)
        limit = 1024;
    for (int fd = 3; fd < (int)limit; ++fd)
        close(fd);
}

static int setup_signal_pipe(void)
{
    if (pipe(sig_pipe) != 0) {
        sig_pipe[0] = -1;
        sig_pipe[1] = -1;
        return -1;
    }
    for (int i = 0; i < 2; ++i) {
        int fl = fcntl(sig_pipe[i], F_GETFL, 0);
        if (fl < 0 || fcntl(sig_pipe[i], F_SETFL, fl | O_NONBLOCK) != 0
            || fcntl(sig_pipe[i], F_SETFD, FD_CLOEXEC) != 0) {
            close(sig_pipe[0]);
            close(sig_pipe[1]);
            sig_pipe[0] = -1;
            sig_pipe[1] = -1;
            return -1;
        }
    }
    return 0;
}

static void close_signal_pipe(void)
{
    int w = sig_pipe[1];
    int r = sig_pipe[0];
    sig_pipe[1] = -1;
    sig_pipe[0] = -1;
    if (w >= 0)
        close(w);
    if (r >= 0)
        close(r);
}

/* Watch the directory rather than the file: SQLite writes journals next to the
 * database and may replace it, so a watch on the file alone would go stale.
 * Returns -1 if inotify is unavailable; the caller then falls back to waiting. */
static int watch_library(const char *db_path)
{
    if (!db_path || !*db_path)
        return -1;
    int fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (fd < 0)
        return -1;
    char dir[512];
    int n = snprintf(dir, sizeof(dir), "%s", db_path);
    if (n <= 0 || (size_t)n >= sizeof(dir)) {
        close(fd);
        return -1;
    }
    char *slash = strrchr(dir, '/');
    if (!slash) {
        close(fd);
        return -1;
    }
    if (slash == dir)
        dir[1] = '\0';
    else
        *slash = '\0';
    if (inotify_add_watch(fd, dir,
                          IN_MODIFY | IN_CLOSE_WRITE | IN_CREATE | IN_MOVED_TO) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

static void drain_inotify(int fd, int *watch_lost)
{
    char buf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
    for (;;) {
        ssize_t n = read(fd, buf, sizeof(buf));
        if (n <= 0) {
            if (n < 0 && errno == EINTR)
                continue;
            break;
        }
        ssize_t off = 0;
        while (off + (ssize_t)sizeof(struct inotify_event) <= n) {
            const struct inotify_event *ev =
                (const struct inotify_event *)(const void *)(buf + off);
            if (ev->mask & (IN_IGNORED | IN_UNMOUNT))
                *watch_lost = 1;
            size_t step = sizeof(struct inotify_event) + (size_t)ev->len;
            if (step > (size_t)(n - off))
                break;
            off += (ssize_t)step;
        }
    }
}

/* Blocks until the firmware touches the library database, a termination signal
 * arrives via sig_pipe, or the timeout runs out. Uses poll() (no FD_SETSIZE
 * limit, kernel monotonic timeout immune to backward RTC jumps). */
static void wait_for_library_change(int *wfd, int poll_secs)
{
    struct pollfd pfds[2];
    nfds_t nfds = 0;
    pfds[nfds].fd = sig_pipe[0];
    pfds[nfds].events = POLLIN;
    pfds[nfds].revents = 0;
    ++nfds;

    if (*wfd >= 0) {
        pfds[nfds].fd = *wfd;
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        ++nfds;
    }

    int rc = poll(pfds, nfds, poll_secs * 1000);
    if (rc <= 0 || !running)
        return;
    if (pfds[0].revents & POLLIN)
        return;

    if (nfds == 2 && (pfds[1].revents & (POLLIN | POLLERR | POLLHUP | POLLNVAL))) {
        int watch_lost = (pfds[1].revents & (POLLERR | POLLHUP | POLLNVAL)) != 0;
        if (pfds[1].revents & POLLIN)
            drain_inotify(*wfd, &watch_lost);
        if (watch_lost) {
            close(*wfd);
            *wfd = -1;
            return;
        }
        /* Our own read of the library reopens its WAL and touches -shm in the
         * very directory we watch, so an unthrottled loop re-triggers itself
         * forever. Settle first (interruptible by SIGTERM), then drain. */
        struct pollfd sp = {sig_pipe[0], POLLIN, 0};
        poll(&sp, 1, DEBOUNCE_SECONDS * 1000);
        if (!running)
            return;
        drain_inotify(*wfd, &watch_lost);
        if (watch_lost) {
            close(*wfd);
            *wfd = -1;
        }
    }
}

int run_daemon(void)
{
    running = 1;
    setsid();
    redirect_stdio();
    close_inherited_fds();

    mkdir(STATS_DIR, 0755);
    unlink(LEGACY_PIDFILE);

    int pid_fd = acquire_pidfile();
    if (pid_fd == -1) {
        int existing = active_daemon_pid();
        if (existing > 0 && !daemon_exe_matches_self(existing)
            && stop_daemon() == 0) {
            const struct timespec retry_slice = {0, 50 * 1000 * 1000};
            for (int attempt = 0; attempt < 10 && pid_fd == -1; ++attempt) {
                pid_fd = acquire_pidfile();
                if (pid_fd == -1)
                    nanosleep(&retry_slice, NULL);
            }
        }
        if (pid_fd == -1)
            return 0; /* Another daemon instance already holds the lock. */
    }
    if (pid_fd < 0)
        return 1;

    if (setup_signal_pipe() != 0) {
        unlink(PIDFILE);
        close(pid_fd);
        return 1;
    }

    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_handler = on_term;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGTERM, &action, NULL) != 0
        || sigaction(SIGINT, &action, NULL) != 0) {
        close_signal_pipe();
        unlink(PIDFILE);
        close(pid_fd);
        return 1;
    }

    tracker t;
    if (tracker_init(&t, stats_db_path(), explorer_db_path()) != 0) {
        close_signal_pipe();
        unlink(PIDFILE);
        close(pid_fd);
        return 1;
    }
    tracker_recover(&t);
    int wfd = watch_library(t.explorer_path);
    const int poll_secs = configured_poll_seconds();
    int64_t last_mono = 0;
    int64_t present = 0;
    int was_active = 0;

    while (running) {
        if (wfd < 0)
            wfd = watch_library(t.explorer_path);

        const int64_t mono_now = presence_clock_seconds();
        const int active = reader_process_active();

        if (active) {
            /* Our own presence while the reader is active is the measurement.
             * While reading, the loop comes round at least at every page turn
             * (time spent on a page, suspend included); a gap longer than
             * PRESENCE_GAP_SECONDS means the reader walked away or locked it. */
            if (was_active && last_mono > 0) {
                const int64_t gap = mono_now - last_mono;
                if (gap > 0 && gap <= PRESENCE_GAP_SECONDS)
                    present += gap;
                else if (gap > PRESENCE_GAP_SECONDS)
                    tracker_break_session(&t, present);
            }
            last_mono = mono_now;
            was_active = 1;

            pb_state s;
            if (tracker_read_state(t.explorer_path, &s) == 0)
                tracker_observe(&t, &s, present);
        } else {
            if (was_active) {
                if (last_mono > 0) {
                    const int64_t gap = mono_now - last_mono;
                    if (gap > 0 && gap <= PRESENCE_GAP_SECONDS)
                        present += gap;
                }
                tracker_flush(&t, present, (int64_t)time(NULL));
                tracker_clear_active(&t);
                was_active = 0;
            }
            last_mono = 0;
        }

        if (!running)
            break;
        wait_for_library_change(&wfd, poll_secs);
    }

    if (was_active) {
        const int64_t mono_now = presence_clock_seconds();
        if (last_mono > 0) {
            const int64_t gap = mono_now - last_mono;
            if (gap > 0 && gap <= PRESENCE_GAP_SECONDS)
                present += gap;
        }
        tracker_flush(&t, present, (int64_t)time(NULL));
    }

    if (wfd >= 0)
        close(wfd);
    tracker_close(&t);
    close_signal_pipe();
    unlink(PIDFILE);
    close(pid_fd);
    return 0;
}
````

## File: src/stats_db.h
````c
#ifndef STATS_DB_H
#define STATS_DB_H

#include <stdint.h>
#include <sqlite3.h>

/* A book must be actively read for at least one minute (>= 60 s)
 * to count as a reading session in session_count / avg_session_min. */
#define MIN_SESSION_SECONDS 60
/* Consecutive positive rows for the same book separated by at most this many
 * seconds (e.g. midnight splits or briefly leaving to check stats/Home) belong
 * to one logical reading session. Matches PRESENCE_GAP_SECONDS (5 minutes). */
#define SESSION_MERGE_GAP_SECONDS 300

typedef struct {
    double total_hours;
    int session_count;
    double avg_session_min;
    double pages_per_min;      /* nur aus Sessions mit bekannten Seiten */
    int streak_days;
    int today_secs;
} overall_stats;

int stats_overall(sqlite3 *db, overall_stats *o);
/* Total time + speed for a book (speed <= 0 if unknown), plus net forward
 * tracked pages if non-NULL. */
void stats_book_progress(sqlite3 *db, int64_t bookid, int64_t *secs,
                         double *pages_per_min, int *tracked_pages);
/* Per-book activity. Sessions merge contiguous midnight-split rows using the
 * same logical-session rules as stats_overall(); reading days are distinct
 * local calendar dates with positive tracked activity. */
int stats_book_activity(sqlite3 *db, int64_t bookid, int *today_seconds,
                        int *reading_days, int *session_count,
                        double *avg_session_min);
/* Earliest and latest local calendar dates (YYYY-MM-DD) with positive
 * non-recovered reading sessions for a book. Returns 1 if found, 0 if none,
 * -1 on error. */
int stats_book_span_dates(sqlite3 *db, int64_t bookid,
                          char first_date[11], char last_date[11]);

#endif
````

## File: src/stats_model.h
````c
#ifndef STATS_MODEL_H
#define STATS_MODEL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BS_TITLE_MAX 256
#define BS_AUTHOR_MAX 256
#define BS_PATH_MAX 512
#define BS_MESSAGE_MAX 192

typedef struct bs_context bs_context;

typedef struct {
    int code;
    char message[BS_MESSAGE_MAX];
} bs_error;

typedef struct {
    char title[BS_TITLE_MAX];
    char author[BS_AUTHOR_MAX];
    char cover_path[BS_PATH_MAX];
    char date[11];
    int64_t seconds;
} bs_book;

typedef struct {
    int today_secs;
    double avg_session_min;
    double pages_per_min;
    double total_hours;
    int books_total;
    int books_finished;
    double finished_fraction;
    int streak_days;
} bs_overall;

typedef struct {
    int64_t book_id;
    int ok;
    char title[BS_TITLE_MAX];
    char author[BS_AUTHOR_MAX];
    char cover_path[BS_PATH_MAX];
    int percent;
    int completed;
    int64_t book_seconds;
    int64_t prior_seconds; /* estimated reading time for untracked earlier pages */
    int64_t left_seconds;
    int today_seconds;     /* reading time for this book today */
    int reading_days;      /* distinct local calendar days with activity */
    int days_spent;        /* inclusive calendar days from first read to completion/last read; 0 if unknown */
    int session_count;     /* recorded reading sessions for this book */
    double avg_session_min;
    double pages_per_min;
} bs_current_book;

typedef struct {
    int heat[366];
    int days;
    int start_weekday; /* Monday = 0 */
    int days_read;
    int current_streak;
    int best_streak;
    char best_streak_start[11];
    int month_days_read;
    int64_t month_seconds;
    int64_t year_seconds;
    int books_finished;
    int longest_streak;
    char longest_streak_start[11];
} bs_year;

typedef struct {
    int64_t seconds;
    bs_book *books;
    size_t book_count;
} bs_month_day;

typedef struct {
    int days;
    int first_weekday; /* Monday = 0 */
    bs_month_day day[31];
} bs_month;

int bs_context_open(bs_context **out, const char *stats_path,
                    const char *explorer_path, bs_error *error);
void bs_context_close(bs_context *context);

int bs_load_overall(bs_context *context, bs_overall *out, bs_error *error);
int bs_load_year(bs_context *context, int year, bs_year *out, bs_error *error);
int bs_load_month(bs_context *context, int year, int month, bs_month *out,
                  bs_error *error);

typedef struct {
    bs_current_book *books;
    size_t count;
} bs_reading_list;

int bs_load_reading_books(bs_context *context, bs_reading_list *out,
                          bs_error *error);
int bs_load_completed_books(bs_context *context, bs_reading_list *out,
                            bs_error *error);
void bs_reading_list_free(bs_reading_list *list);

void bs_month_free(bs_month *month);

#ifdef BEYONDSTATS_FUZZ_HOOKS
void bs_fuzz_cover_parsers(const unsigned char *data, size_t length);
#endif

#ifdef __cplusplus
}
#endif

#endif
````

## File: src/tracker.c
````c
#include "tracker.h"
#include "db_util.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#define TRACKER_SCHEMA_VERSION 1

static const char *SCHEMA =
    "CREATE TABLE IF NOT EXISTS sessions ("
    "  book_id INTEGER NOT NULL,"
    "  start_time INTEGER NOT NULL,"   /* = opentime aus explorer-3 */
    "  end_time INTEGER NOT NULL,"     /* = letztes position_ts */
    "  active_seconds INTEGER NOT NULL DEFAULT 0,"
    "  pages_start INTEGER,"           /* NULL = unbekannt */
    "  pages_end INTEGER,"
    "  recovered INTEGER NOT NULL DEFAULT 0,"
    "  PRIMARY KEY (book_id, start_time));"
    "CREATE TABLE IF NOT EXISTS books ("
    "  book_id INTEGER PRIMARY KEY,"
    "  title TEXT, author TEXT, cover TEXT,"
    "  cpage INTEGER, npage INTEGER, completed INTEGER,"
    "  completed_ts INTEGER NOT NULL DEFAULT 0,"
    "  last_seen INTEGER);"
    "CREATE TABLE IF NOT EXISTS sessions_archived ("
    "  book_id INTEGER NOT NULL,"
    "  start_time INTEGER NOT NULL,"
    "  end_time INTEGER NOT NULL,"
    "  active_seconds INTEGER NOT NULL DEFAULT 0,"
    "  pages_start INTEGER,"
    "  pages_end INTEGER,"
    "  recovered INTEGER NOT NULL DEFAULT 0,"
    "  PRIMARY KEY (book_id, start_time));"
    "CREATE INDEX IF NOT EXISTS idx_sessions_end_time ON sessions(end_time);"
    "CREATE INDEX IF NOT EXISTS idx_books_title ON books(lower(trim(title)));";

/* Moves estimated sessions into an archive so they no longer pollute stats.
 * Idempotent, runs when unarchived recovered rows exist. */
static const char *MIGRATE =
    "INSERT OR IGNORE INTO sessions_archived"
    " (book_id, start_time, end_time, active_seconds,"
    "  pages_start, pages_end, recovered)"
    " SELECT book_id, start_time, end_time, active_seconds,"
    "  pages_start, pages_end, recovered"
    " FROM sessions WHERE recovered = 1;"
    "DELETE FROM sessions WHERE recovered = 1;";

static int eq_ci(const char *a, const char *b)
{
    if (!a || !b)
        return 0;
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

static int exec1(sqlite3 *db, const char *sql)
{
    char *err = NULL;
    if (sqlite3_exec(db, sql, NULL, NULL, &err) != SQLITE_OK) {
        fprintf(stderr, "sql error: %s\n", err ? err : "?");
        sqlite3_free(err);
        return -1;
    }
    return 0;
}

static int query_int(sqlite3 *db, const char *sql, int *out)
{
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return -1;
    int rc = sqlite3_step(st);
    int ok = 0;
    if (rc == SQLITE_ROW) {
        *out = sqlite3_column_int(st, 0);
        ok = 1;
    } else if (rc == SQLITE_DONE) {
        ok = 0;
    } else {
        ok = -1;
    }
    sqlite3_finalize(st);
    return ok;
}

static int journal_mode_ok(sqlite3 *db)
{
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, "PRAGMA journal_mode", -1, &st, NULL) != SQLITE_OK)
        return 0;
    int ok = 0;
    if (sqlite3_step(st) == SQLITE_ROW) {
        const char *mode = (const char *)sqlite3_column_text(st, 0);
        ok = eq_ci(mode, "memory");
#ifdef BS_USE_WAL
        ok = ok || eq_ci(mode, "wal");
#else
        ok = ok || eq_ci(mode, "truncate");
#endif
    }
    sqlite3_finalize(st);
    return ok;
}

static int backup_before_migration(sqlite3 *source, const char *stats_path)
{
    char backup_path[1024];
    int n = snprintf(backup_path, sizeof(backup_path), "%s.premigrate",
                     stats_path ? stats_path : "");
    if (!stats_path || !*stats_path || n <= 0 || (size_t)n >= sizeof(backup_path))
        return -1;
    backup_path[n] = '\0';
    sqlite3 *destination = NULL;
    if (sqlite3_open(backup_path, &destination) != SQLITE_OK) {
        if (destination)
            sqlite3_close(destination);
        return -1;
    }
    sqlite3_backup *backup = sqlite3_backup_init(destination, "main",
                                                 source, "main");
    int ok = 0;
    if (backup) {
        int step = sqlite3_backup_step(backup, -1);
        int finish = sqlite3_backup_finish(backup);
        ok = step == SQLITE_DONE && finish == SQLITE_OK;
    }
    if (sqlite3_close(destination) != SQLITE_OK)
        ok = 0;
    return ok ? 0 : -1;
}

static int migrate_completed_ts(sqlite3 *db)
{
    sqlite3_stmt *st = NULL;
    int found = 0;
    if (sqlite3_prepare_v2(db, "PRAGMA table_info(books)", -1, &st, NULL)
        != SQLITE_OK)
        return -1;
    int step_rc;
    while ((step_rc = sqlite3_step(st)) == SQLITE_ROW) {
        const char *col = (const char *)sqlite3_column_text(st, 1);
        if (col && strcmp(col, "completed_ts") == 0)
            found = 1;
    }
    sqlite3_finalize(st);
    if (step_rc != SQLITE_DONE)
        return -1;
    return found ? 0 : exec1(db,
        "ALTER TABLE books ADD COLUMN completed_ts INTEGER NOT NULL DEFAULT 0");
}

int tracker_init(tracker *t, const char *stats_path, const char *explorer_path)
{
    memset(t, 0, sizeof(*t));
    t->explorer_path = explorer_path;
    struct stat before_open;
    int existed = stat(stats_path, &before_open) == 0 && before_open.st_size > 0;
    if (sqlite3_open(stats_path, &t->stats) != SQLITE_OK) {
        tracker_close(t);
        return -1;
    }
    sqlite3_busy_timeout(t->stats, 5000);

    /* The device exposes its internal storage over USB mass-storage mode.
     * TRUNCATE keeps the database self-contained; WAL sidecars could be lost
     * from a copied database. WAL remains opt-in with -DBS_USE_WAL. */
#ifdef BS_USE_WAL
    const char *journal = "PRAGMA journal_mode=WAL";
#else
    const char *journal = "PRAGMA journal_mode=TRUNCATE";
#endif

    /* Fast path: when schema version is already current and no unarchived
     * recovered rows remain, skip the BEGIN IMMEDIATE write transaction so UI
     * launches never contend with the daemon's writer. Non-WAL journal modes
     * revert to SQLite's DELETE default per connection, so restore the
     * connection mode before returning without touching the schema. */
    int user_version = 0;
    if (query_int(t->stats, "PRAGMA user_version", &user_version) == 1
        && user_version >= TRACKER_SCHEMA_VERSION) {
        int has_recovered = 0;
        int rec_rc = query_int(t->stats,
                               "SELECT 1 FROM sessions WHERE recovered = 1 LIMIT 1",
                               &has_recovered);
        if (rec_rc == 0) {
            if (!journal_mode_ok(t->stats) && exec1(t->stats, journal) != 0) {
                tracker_close(t);
                return -1;
            }
            if (exec1(t->stats, "PRAGMA synchronous=NORMAL") != 0) {
                tracker_close(t);
                return -1;
            }
            return 0;
        }
    }

    if (existed && user_version < TRACKER_SCHEMA_VERSION
        && backup_before_migration(t->stats, stats_path) != 0) {
        tracker_close(t);
        return -1;
    }
    if (exec1(t->stats, journal) != 0
        || exec1(t->stats, "PRAGMA synchronous=NORMAL") != 0) {
        tracker_close(t);
        return -1;
    }

    if (exec1(t->stats, "BEGIN IMMEDIATE") != 0
        || exec1(t->stats, SCHEMA) != 0
        || migrate_completed_ts(t->stats) != 0
        || exec1(t->stats, MIGRATE) != 0
        || exec1(t->stats, "PRAGMA user_version = 1") != 0
        || exec1(t->stats, "COMMIT") != 0) {
        sqlite3_exec(t->stats, "ROLLBACK", NULL, NULL, NULL);
        tracker_close(t);
        return -1;
    }
    return 0;
}

int tracker_open_readonly(tracker *t, const char *stats_path,
                          const char *explorer_path)
{
    memset(t, 0, sizeof(*t));
    t->explorer_path = explorer_path;
    if (sqlite3_open_v2(stats_path, &t->stats, SQLITE_OPEN_READONLY, NULL)
        != SQLITE_OK) {
        tracker_close(t);
        return -1;
    }
    sqlite3_busy_timeout(t->stats, 2000);
    sqlite3_stmt *st = NULL;
    int user_version = 0;
    if (sqlite3_prepare_v2(t->stats, "PRAGMA user_version", -1, &st, NULL)
            != SQLITE_OK
        || sqlite3_step(st) != SQLITE_ROW) {
        sqlite3_finalize(st);
        tracker_close(t);
        return -1;
    }
    user_version = sqlite3_column_int(st, 0);
    sqlite3_finalize(st);
    st = NULL;
    if (user_version < 1
        || sqlite3_prepare_v2(t->stats,
                              "SELECT recovered FROM sessions LIMIT 0", -1, &st,
                              NULL) != SQLITE_OK) {
        sqlite3_finalize(st);
        tracker_close(t);
        return -1;
    }
    sqlite3_finalize(st);
    return 0;
}

void tracker_clear_active(tracker *t)
{
    if (!t)
        return;
    t->cur_book = 0;
    t->cur_open = 0;
    t->cur_pos_ts = 0;
    t->cur_row_base = 0;
    t->cur_row_present = 0;
    t->cur_last_present = 0;
    t->cur_budget_used = 0;
    t->cur_row_moved = 0;
    t->cur_pages_last = 0;
    t->cur_row_start = 0;
    t->session_broken = 0;
    t->has_last_book = 0;
}

void tracker_close(tracker *t)
{
    if (t->stats) {
#ifdef BS_USE_WAL
        sqlite3_wal_checkpoint_v2(t->stats, NULL, SQLITE_CHECKPOINT_TRUNCATE,
                                  NULL, NULL);
#endif
        sqlite3_close(t->stats);
    }
    t->stats = NULL;
}

static const char *STATE_SQL =
    "SELECT s.bookid, s.opentime, s.position_ts,"
    "  IFNULL(s.cpage,0), IFNULL(s.npage,0), IFNULL(s.completed,0),"
    "  IFNULL(s.completed_ts,0),"
    "  IFNULL(b.title,''), IFNULL(b.author,''),"
    "  IFNULL((SELECT f.storageid || lower(hex(f.fast_hash)) FROM files f"
    "          WHERE f.book_id = s.bookid ORDER BY f.storageid LIMIT 1), '')"
    " FROM books_settings s JOIN books_impl b ON b.id = s.bookid"
    " WHERE s.opentime > 0 AND s.position_ts > 0"
    " ORDER BY s.opentime DESC LIMIT 1";

static void fill_state(sqlite3_stmt *st, pb_state *out)
{
    memset(out, 0, sizeof(*out));
    out->bookid = sqlite3_column_int64(st, 0);
    out->opentime = sqlite3_column_int64(st, 1);
    out->position_ts = sqlite3_column_int64(st, 2);
    /* The firmware stamps opentime when the book opens but only refreshes
     * position_ts on a page turn, so between the two position_ts still holds
     * the *previous* session's value. Reading it raw ends a session before it
     * started and makes the first page turn look like a huge gap. Clamp once
     * here, where both readers pass through. */
    if (out->position_ts < out->opentime)
        out->position_ts = out->opentime;
    out->cpage = sqlite3_column_int(st, 3);
    out->npage = sqlite3_column_int(st, 4);
    out->completed = sqlite3_column_int(st, 5);
    out->completed_ts = sqlite3_column_int64(st, 6);
    const char *title = (const char *)sqlite3_column_text(st, 7);
    const char *author = (const char *)sqlite3_column_text(st, 8);
    const char *cover = (const char *)sqlite3_column_text(st, 9);
    snprintf(out->title, sizeof(out->title), "%s", title ? title : "");
    snprintf(out->author, sizeof(out->author), "%s", author ? author : "");
    snprintf(out->cover, sizeof(out->cover), "%s", cover ? cover : "");
}

int tracker_read_state(const char *explorer_path, pb_state *out)
{
    sqlite3 *db = bs_open_explorer(explorer_path);
    if (!db)
        return -1;
    sqlite3_stmt *st = NULL;
    int rc = -1;
    if (sqlite3_prepare_v2(db, STATE_SQL, -1, &st, NULL) == SQLITE_OK) {
        int step_rc = sqlite3_step(st);
        if (step_rc == SQLITE_ROW) {
            fill_state(st, out);
            rc = 0;
        } else if (step_rc == SQLITE_DONE) {
            rc = 1;
        } else {
            rc = -1;
        }
    }
    sqlite3_finalize(st);
    sqlite3_close(db);
    return rc;
}

static int book_state_equal(const pb_state *a, const pb_state *b)
{
    return a->bookid == b->bookid
        && a->position_ts == b->position_ts
        && a->cpage == b->cpage
        && a->npage == b->npage
        && a->completed == b->completed
        && a->completed_ts == b->completed_ts
        && strcmp(a->title, b->title) == 0
        && strcmp(a->author, b->author) == 0
        && strcmp(a->cover, b->cover) == 0;
}

static int upsert_book(tracker *t, const pb_state *s)
{
    sqlite3_stmt *st = NULL;
    const char *sql =
        "INSERT INTO books"
        " (book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
        " VALUES (?1,?2,?3,?4,?5,?6,?7,?8,?9)"
        " ON CONFLICT(book_id) DO UPDATE SET title=?2, author=?3,"
        /* Never trade a known cover key for an empty one: the key is derived
         * from the firmware's files row, which disappears when the book is
         * deleted, while the cached image itself stays. Overwriting here is
         * what made the picture of a finished-and-deleted book unreachable. */
        "  cover = CASE WHEN ?4 = '' THEN cover ELSE ?4 END,"
        "  cpage=?5, npage=?6, completed=?7, completed_ts=?8, last_seen=?9";
    if (sqlite3_prepare_v2(t->stats, sql, -1, &st, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(st, 1, s->bookid);
    sqlite3_bind_text(st, 2, s->title, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 3, s->author, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 4, s->cover, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(st, 5, s->cpage);
    sqlite3_bind_int(st, 6, s->npage);
    sqlite3_bind_int(st, 7, s->completed);
    sqlite3_bind_int64(st, 8, s->completed_ts);
    sqlite3_bind_int64(st, 9, s->position_ts);
    int rc = sqlite3_step(st) == SQLITE_DONE ? 0 : -1;
    sqlite3_finalize(st);
    return rc;
}

/* pages_end of this book's last earlier session: 1 if found, 0 if none, -1 on error. */
static int prev_pages_end(tracker *t, int64_t bookid, int64_t before, int *val_out)
{
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT pages_end FROM sessions WHERE book_id=?1 AND start_time<?2"
        " AND pages_end IS NOT NULL ORDER BY start_time DESC LIMIT 1";
    if (sqlite3_prepare_v2(t->stats, sql, -1, &st, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(st, 1, bookid);
    sqlite3_bind_int64(st, 2, before);
    int step_rc = sqlite3_step(st);
    int rc = -1;
    if (step_rc == SQLITE_ROW) {
        *val_out = sqlite3_column_int(st, 0);
        rc = 1;
    } else if (step_rc == SQLITE_DONE) {
        rc = 0;
    }
    sqlite3_finalize(st);
    return rc;
}

/* Local midnight (as epoch) of the day ts falls into. Returns -1 on error. */
static int64_t local_day_start(int64_t ts)
{
    time_t tt = (time_t)ts;
    struct tm tm;
    if (!localtime_r(&tt, &tm))
        return -1;
    tm.tm_hour = 0;
    tm.tm_min = 0;
    tm.tm_sec = 0;
    tm.tm_isdst = -1;
    time_t res = mktime(&tm);
    if (res == (time_t)-1)
        return -1;
    return (int64_t)res;
}

/* Local midnight (as epoch) of the calendar day following ts. Returns -1 on error. */
static int64_t next_local_day_start(int64_t ts)
{
    time_t tt = (time_t)ts;
    struct tm tm;
    if (!localtime_r(&tt, &tm))
        return -1;
    tm.tm_mday += 1;
    tm.tm_hour = 0;
    tm.tm_min = 0;
    tm.tm_sec = 0;
    tm.tm_isdst = -1;
    time_t res = mktime(&tm);
    if (res == (time_t)-1)
        return -1;
    return (int64_t)res;
}

static int insert_session_explicit(tracker *t, int64_t bookid, int64_t start_time,
                                   int64_t end_time, int has_ps, int pages_start,
                                   int pages_end)
{
    sqlite3_stmt *st = NULL;
    const char *sql =
        "INSERT OR IGNORE INTO sessions"
        " (book_id, start_time, end_time, pages_start, pages_end)"
        " VALUES (?1,?2,?3,?4,?5)";
    if (sqlite3_prepare_v2(t->stats, sql, -1, &st, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(st, 1, bookid);
    sqlite3_bind_int64(st, 2, start_time);
    sqlite3_bind_int64(st, 3, end_time);
    if (has_ps)
        sqlite3_bind_int(st, 4, pages_start);
    else
        sqlite3_bind_null(st, 4);
    sqlite3_bind_int(st, 5, pages_end);
    int rc = sqlite3_step(st) == SQLITE_DONE ? 0 : -1;
    sqlite3_finalize(st);
    return rc;
}

static int insert_session(tracker *t, int64_t bookid, int64_t start_time,
                          int64_t end_time, int cpage, int pages_start_known)
{
    int prev = -1;
    int prev_rc = prev_pages_end(t, bookid, start_time, &prev);
    if (prev_rc < 0)
        return -1;
    int has_ps = 0;
    int ps = cpage;
    if (prev_rc == 1 && prev >= 0) {
        int diff = cpage > prev ? cpage - prev : prev - cpage;
        if (!pages_start_known || diff <= MAX_PAGES_PER_TICK) {
            ps = prev;
            has_ps = 1;
        } else {
            /* Large jump from previous session (e.g. TOC jump or re-read):
             * start cleanly at the current page instead of distorting pace. */
            ps = cpage;
            has_ps = 1;
        }
    } else if (pages_start_known) {
        ps = cpage;
        has_ps = 1;
    }
    return insert_session_explicit(t, bookid, start_time, end_time,
                                   has_ps, ps, cpage);
}

/* Sets a session row's end and time. Deliberately SET, not +=: the firmware
 * only reports where a session began and when its last page turn was, so the
 * row is recomputed from those endpoints every time one of them moves. */
static int set_session(tracker *t, int64_t bookid, int64_t start_time,
                       int64_t end_time, int64_t active, int pages_end)
{
    sqlite3_stmt *st = NULL;
    const char *sql =
        "UPDATE sessions SET end_time=?1, active_seconds=?2,"
        " pages_end=?3 WHERE book_id=?4 AND start_time=?5";
    if (sqlite3_prepare_v2(t->stats, sql, -1, &st, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(st, 1, end_time);
    sqlite3_bind_int64(st, 2, active);
    sqlite3_bind_int(st, 3, pages_end);
    sqlite3_bind_int64(st, 4, bookid);
    sqlite3_bind_int64(st, 5, start_time);
    int rc = sqlite3_step(st) == SQLITE_DONE ? 0 : -1;
    sqlite3_finalize(st);
    return rc;
}

/* Take over a row that already exists after a daemon restart. Its persisted
 * time becomes the floor we build on instead of overwriting it with zero.
 * Returns 1 if row exists, 0 if no row, -1 on SQLite error. */
static int adopt_row(tracker *t, int64_t bookid, int64_t start_time,
                     int64_t *active_out)
{
    sqlite3_stmt *st = NULL;
    *active_out = 0;
    if (sqlite3_prepare_v2(t->stats,
                           "SELECT active_seconds FROM sessions"
                           " WHERE book_id=?1 AND start_time=?2",
                           -1, &st, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(st, 1, bookid);
    sqlite3_bind_int64(st, 2, start_time);
    int step_rc = sqlite3_step(st);
    int rc = -1;
    if (step_rc == SQLITE_ROW) {
        *active_out = sqlite3_column_int64(st, 0);
        rc = 1;
    } else if (step_rc == SQLITE_DONE) {
        rc = 0;
    }
    sqlite3_finalize(st);
    return rc;
}

/* Find the latest row for this open session (covering uninterrupted,
 * post-break, or post-midnight rows on daemon restart).
 * Returns 1 if found, 0 if none, -1 on SQLite error. */
static int find_latest_session_row(tracker *t, int64_t bookid,
                                   int64_t min_start, int64_t max_ts,
                                   int64_t *start_out, int64_t *end_out,
                                   int64_t *active_out)
{
    sqlite3_stmt *st = NULL;
    *start_out = 0;
    *end_out = 0;
    *active_out = 0;
    if (sqlite3_prepare_v2(t->stats,
                           "SELECT start_time, end_time, active_seconds"
                           " FROM sessions"
                           " WHERE book_id=?1 AND start_time>=?2"
                           "   AND start_time<=?3"
                           " ORDER BY start_time DESC LIMIT 1",
                           -1, &st, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(st, 1, bookid);
    sqlite3_bind_int64(st, 2, min_start);
    sqlite3_bind_int64(st, 3, max_ts);
    int step_rc = sqlite3_step(st);
    int rc = -1;
    if (step_rc == SQLITE_ROW) {
        *start_out = sqlite3_column_int64(st, 0);
        *end_out = sqlite3_column_int64(st, 1);
        *active_out = sqlite3_column_int64(st, 2);
        rc = 1;
    } else if (step_rc == SQLITE_DONE) {
        rc = 0;
    }
    sqlite3_finalize(st);
    return rc;
}

/* Clamp single-tick page jumps (e.g. TOC jumps) so they cannot inflate the
 * page-time ceiling, while still allowing multi-hour sparse firmware flushes. */
static int clamp_page_delta(int delta, int64_t dt_present)
{
    if (delta <= 0)
        return 0;
    int64_t max_delta = MAX_PAGES_PER_TICK;
    if (dt_present > POLL_SECONDS)
        max_delta += (dt_present - POLL_SECONDS) / 60;
    if (max_delta > 1000000)
        max_delta = 1000000;
    return delta > (int)max_delta ? (int)max_delta : delta;
}

/* What an observed row may claim: the time the daemon was demonstrably running
 * since the row began, but never more than the pages actually turned make
 * plausible. Presence alone would credit a book lying open on an awake device. */
static int64_t measured(int64_t present, int pages, int64_t used)
{
    if (present < 0)
        present = 0;
    if (pages < 0)
        pages = 0;
    int64_t by_pages = (int64_t)pages * SECONDS_PER_PAGE_CAP - used;
    if (by_pages < 0)
        by_pages = 0;
    return present < by_pages ? present : by_pages;
}

/* Pick up the final firmware endpoint when a book switch raced past our last
 * observation. Net page progress only needs the first and final cpage. */
static void refresh_current(tracker *t, int64_t present)
{
    sqlite3 *db = bs_open_explorer(t->explorer_path);
    if (!db)
        return;
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
                           "SELECT position_ts,IFNULL(cpage,0)"
                           " FROM books_settings WHERE bookid=?1 AND opentime=?2"
                           " ORDER BY profileid LIMIT 1",
                           -1, &st, NULL) == SQLITE_OK) {
        sqlite3_bind_int64(st, 1, t->cur_book);
        sqlite3_bind_int64(st, 2, t->cur_open);
        if (sqlite3_step(st) == SQLITE_ROW) {
            int64_t position_ts = sqlite3_column_int64(st, 0);
            if (position_ts < t->cur_open)
                position_ts = t->cur_open;
            const int cpage = sqlite3_column_int(st, 1);
            int delta = cpage > t->cur_pages_last
                ? cpage - t->cur_pages_last
                : t->cur_pages_last - cpage;
            t->cur_row_moved += clamp_page_delta(delta,
                                                 present - t->cur_last_present);
            t->cur_pages_last = cpage;
            sqlite3_stmt *update = NULL;
            if (sqlite3_prepare_v2(t->stats,
                                   "UPDATE books SET cpage=?1,last_seen=?2"
                                   " WHERE book_id=?3",
                                   -1, &update, NULL) == SQLITE_OK) {
                sqlite3_bind_int(update, 1, cpage);
                sqlite3_bind_int64(update, 2, position_ts);
                sqlite3_bind_int64(update, 3, t->cur_book);
                if (sqlite3_step(update) == SQLITE_DONE)
                    t->has_last_book = 0;
            }
            sqlite3_finalize(update);
        }
    }
    sqlite3_finalize(st);
    sqlite3_close(db);
}

static int64_t calc_row_active(int64_t row_base, int64_t row_start,
                               int64_t row_present, int row_moved,
                               int64_t budget_used, int64_t present,
                               int64_t end_time)
{
    int64_t active = row_base
        + measured(present - row_present, row_moved, budget_used);
    const int64_t span = end_time >= row_start
        ? end_time - row_start + 1 : 0;
    if (active > span && span >= row_base)
        active = span;
    return active;
}

/* Persist the current row at a real boundary, splitting it if that boundary
 * crossed local midnight without another firmware position update. Wrapped in
 * a single transaction so in-memory state is preserved on any SQLite failure. */
static int write_current(tracker *t, int64_t present, int64_t end_time,
                         int day1_pages_end, int new_pages_last,
                         int new_row_moved)
{
    if (end_time < t->cur_pos_ts)
        end_time = t->cur_pos_ts;
    if (end_time < t->cur_row_start)
        end_time = t->cur_row_start;

    int64_t row_start = t->cur_row_start;
    int64_t row_base = t->cur_row_base;
    int64_t row_present = t->cur_row_present;
    int64_t budget_used = t->cur_budget_used;
    const int row_moved = new_row_moved;

    if (exec1(t->stats, "BEGIN IMMEDIATE") != 0)
        return -1;

    const int64_t end_midnight = local_day_start(end_time);
    if (end_midnight >= 0 && row_start < end_midnight) {
        int64_t day1_next = next_local_day_start(row_start);
        if (day1_next < 0 || day1_next > end_midnight)
            day1_next = end_midnight;
        int64_t day1_end = day1_next - 1;
        if (day1_end < row_start)
            day1_end = row_start;

        int64_t gained = present - row_present;
        if (gained < 0)
            gained = 0;

        const int64_t day1_span = day1_next - row_start;
        const int64_t dayN_span = end_time - end_midnight;
        const int64_t active_span = day1_span + dayN_span;
        const int64_t before = active_span > 0
            ? gained * day1_span / active_span : 0;
        const int64_t credit = measured(gained, row_moved, budget_used);
        const int64_t before_credit = gained > 0
            ? credit * before / gained : 0;

        int64_t day1_active = row_base + before_credit;
        if (day1_active > day1_span && day1_span >= row_base)
            day1_active = day1_span;
        const int64_t used_day1 = day1_active > row_base
            ? day1_active - row_base : 0;

        int64_t existing_day2 = 0;
        const int day2_exists = adopt_row(t, t->cur_book, end_midnight,
                                          &existing_day2);
        if (day2_exists < 0)
            goto rollback;

        if (!(day2_exists > 0 && used_day1 == 0)) {
            if (set_session(t, t->cur_book, row_start, day1_end,
                            day1_active, day1_pages_end) != 0)
                goto rollback;
        }
        if (day2_exists == 0) {
            if (insert_session_explicit(t, t->cur_book, end_midnight, end_time,
                                        1, day1_pages_end, new_pages_last) != 0)
                goto rollback;
        }
        row_start = end_midnight;
        row_base = day2_exists > 0 ? existing_day2 : 0;
        row_present = present - (gained - before);
        budget_used += used_day1;
    }

    const int64_t active = calc_row_active(row_base, row_start, row_present,
                                           row_moved, budget_used,
                                           present, end_time);
    if (set_session(t, t->cur_book, row_start, end_time,
                    active, new_pages_last) != 0)
        goto rollback;

    if (exec1(t->stats, "COMMIT") != 0)
        goto rollback;

    t->cur_row_start = row_start;
    t->cur_row_base = row_base;
    t->cur_row_present = row_present;
    t->cur_budget_used = budget_used;
    t->cur_row_moved = row_moved;
    t->cur_pages_last = new_pages_last;
    t->cur_last_present = present;
    return 0;

rollback:
    sqlite3_exec(t->stats, "ROLLBACK", NULL, NULL, NULL);
    return -1;
}

void tracker_flush(tracker *t, int64_t present, int64_t end_time)
{
    if (!t || t->cur_book <= 0 || t->session_broken)
        return;
    const int64_t pending = present - t->cur_last_present;
    int64_t logical_end = t->cur_pos_ts;
    if (pending > 0 && end_time > logical_end) {
        logical_end += pending;
        if (logical_end > end_time)
            logical_end = end_time;
    }
    const int prev_pages = t->cur_pages_last;
    refresh_current(t, present);
    write_current(t, present, logical_end, prev_pages,
                  t->cur_pages_last, t->cur_row_moved);
}

void tracker_break_session(tracker *t, int64_t present)
{
    if (!t || t->cur_book <= 0)
        return;
    if (!t->session_broken) {
        tracker_flush(t, present, t->cur_pos_ts);
        t->session_broken = 1;
    }
    t->cur_last_present = present;
}

int tracker_recover(tracker *t)
{
    sqlite3 *db = bs_open_explorer(t->explorer_path);
    if (!db)
        return -1;
    const char *sql =
        "SELECT s.bookid, s.opentime, s.position_ts,"
        "  IFNULL(s.cpage,0), IFNULL(s.npage,0), IFNULL(s.completed,0),"
        "  IFNULL(s.completed_ts,0),"
        "  IFNULL(b.title,''), IFNULL(b.author,''),"
        "  IFNULL((SELECT f.storageid || lower(hex(f.fast_hash)) FROM files f"
        "          WHERE f.book_id = s.bookid ORDER BY f.storageid LIMIT 1), '')"
        " FROM books_settings s JOIN books_impl b ON b.id = s.bookid"
        " WHERE (s.opentime > 0 AND s.position_ts > 0)"
        "    OR (s.completed = 1 AND s.completed_ts > 0)";
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK) {
        sqlite3_close(db);
        return -1;
    }
    if (exec1(t->stats, "BEGIN IMMEDIATE") != 0) {
        sqlite3_finalize(st);
        sqlite3_close(db);
        return -1;
    }
    int n = 0;
    int step_rc;
    while ((step_rc = sqlite3_step(st)) == SQLITE_ROW) {
        pb_state s;
        fill_state(st, &s);
        if (upsert_book(t, &s) != 0) {
            sqlite3_exec(t->stats, "ROLLBACK", NULL, NULL, NULL);
            sqlite3_finalize(st);
            sqlite3_close(db);
            return -1;
        }
        n++;
    }
    sqlite3_finalize(st);
    sqlite3_close(db);
    if (step_rc != SQLITE_DONE || exec1(t->stats, "COMMIT") != 0) {
        sqlite3_exec(t->stats, "ROLLBACK", NULL, NULL, NULL);
        return -1;
    }
    t->has_last_book = 0;
    return n;
}

int tracker_observe(tracker *t, const pb_state *s, int64_t present)
{
    if (!s || s->bookid <= 0)
        return 0;

    /* Marking a book finished does not necessarily turn a page. Persist its
     * metadata before the position-based early return, but skip redundant
     * writes when nothing changed to avoid 30 s idle flash wear. */
    if (!t->has_last_book || !book_state_equal(&t->last_book, s)) {
        if (upsert_book(t, s) == 0) {
            t->last_book = *s;
            t->has_last_book = 1;
        }
    }

    const int fresh = (s->bookid != t->cur_book || s->opentime != t->cur_open);
    if (!fresh && s->position_ts <= t->cur_pos_ts)
        return 0;

    if (fresh) {
        tracker_flush(t, present, s->opentime - 1);

        int64_t start_row = s->opentime;
        int64_t row_base = 0;
        int adopted_existing = 0;

        /* Inspect the latest existing row in [opentime, position_ts]:
         * - If within PRESENCE_GAP_SECONDS of position_ts, adopt it (handles
         *   normal restart, post-midnight, and in-progress post-break rows).
         * - If older than PRESENCE_GAP_SECONDS, the daemon restarted after a
         *   long break while the book stayed open: start a fresh row at
         *   position_ts instead of overwriting an earlier row's end_time. */
        int64_t lat_start = 0;
        int64_t lat_end = 0;
        int64_t lat_active = 0;
        int lat_rc = find_latest_session_row(t, s->bookid, s->opentime,
                                             s->position_ts, &lat_start,
                                             &lat_end, &lat_active);
        if (lat_rc < 0)
            return -1;
        if (lat_rc == 1) {
            if (s->position_ts <= lat_end + PRESENCE_GAP_SECONDS) {
                start_row = lat_start;
                row_base = lat_active;
                adopted_existing = 1;
            } else {
                start_row = s->position_ts;
            }
        }

        const int64_t pos_midnight = local_day_start(s->position_ts);
        if (!adopted_existing && lat_rc == 0 && pos_midnight >= 0
            && s->opentime < pos_midnight) {
            int64_t day2_base = 0;
            int day2_rc = adopt_row(t, s->bookid, pos_midnight, &day2_base);
            if (day2_rc < 0)
                return -1;
            if (day2_rc == 1) {
                start_row = pos_midnight;
                row_base = day2_base;
                adopted_existing = 1;
            }
        }

        if (!adopted_existing) {
            if (insert_session(t, s->bookid, start_row, s->position_ts,
                               s->cpage, 1) != 0)
                return -1;
            if (adopt_row(t, s->bookid, start_row, &row_base) < 0)
                return -1;
        }

        tracker saved = *t;
        t->cur_book = s->bookid;
        t->cur_open = s->opentime;
        t->cur_row_start = start_row;
        t->cur_row_base = row_base;
        t->cur_row_present = present;
        t->cur_last_present = present;
        t->cur_budget_used = 0;
        t->cur_row_moved = 1; /* the page being read counts */
        t->cur_pages_last = s->cpage;
        t->cur_pos_ts = s->position_ts;
        t->session_broken = 0;

        if (write_current(t, present, s->position_ts, s->cpage, s->cpage, 1) != 0) {
            *t = saved;
            return -1;
        }
        return 1;
    }

    if (t->session_broken) {
        /* Reader stayed open across a > PRESENCE_GAP_SECONDS sleep/pause and
         * the user just turned a page to start a new reading session. */
        int64_t first_page = present - t->cur_last_present;
        if (first_page < 0)
            first_page = 0;
        if (first_page > SECONDS_PER_PAGE_CAP)
            first_page = SECONDS_PER_PAGE_CAP;

        int64_t min_start = t->cur_pos_ts + 1;
        if (s->position_ts - t->cur_pos_ts > PRESENCE_GAP_SECONDS)
            min_start = t->cur_pos_ts + PRESENCE_GAP_SECONDS + 1;
        const int64_t pos_midnight = local_day_start(s->position_ts);
        if (pos_midnight >= 0 && t->cur_pos_ts < pos_midnight
            && min_start < pos_midnight)
            min_start = pos_midnight;

        int64_t new_start = s->position_ts - first_page;
        if (new_start < min_start)
            new_start = min_start;
        if (new_start > s->position_ts)
            new_start = s->position_ts;
        if (first_page > s->position_ts - new_start)
            first_page = s->position_ts - new_start;

        const int prev_pages = t->cur_pages_last;
        const int delta = s->cpage > prev_pages
            ? s->cpage - prev_pages
            : prev_pages - s->cpage;
        const int moved = 1 + clamp_page_delta(delta, first_page);

        int64_t row_base = 0;
        if (insert_session(t, s->bookid, new_start, s->position_ts,
                           s->cpage, 1) != 0)
            return -1;
        if (adopt_row(t, s->bookid, new_start, &row_base) < 0)
            return -1;

        tracker saved = *t;
        t->cur_row_start = new_start;
        t->cur_row_base = row_base;
        t->cur_row_present = present - first_page;
        t->cur_last_present = present - first_page;
        t->cur_budget_used = 0;
        t->cur_row_moved = moved;
        t->cur_pages_last = s->cpage;
        t->cur_pos_ts = s->position_ts;
        t->session_broken = 0;

        if (write_current(t, present, s->position_ts, prev_pages,
                          s->cpage, moved) != 0) {
            *t = saved;
            return -1;
        }
        return 1;
    }

    /* Distance, not difference: reading backwards to check something is still
     * reading, and a session that ends on an earlier page than it started must
     * not end up with a page budget of zero. Clamp single-tick TOC jumps. */
    const int delta = s->cpage > t->cur_pages_last
        ? s->cpage - t->cur_pages_last
        : t->cur_pages_last - s->cpage;
    const int new_row_moved = t->cur_row_moved
        + clamp_page_delta(delta, present - t->cur_last_present);
    const int day1_pages_end = t->cur_pages_last;

    if (write_current(t, present, s->position_ts, day1_pages_end,
                      s->cpage, new_row_moved) != 0)
        return -1;
    t->cur_pos_ts = s->position_ts;
    return 2;
}
````

## File: src/updater.c
````c
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "updater.h"

#include "bs_validate.h"
#include "daemon.h"
#include "sqlite3.h"

#include <ctype.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#ifndef BEYONDSTATS_INSTALL_ROOT
#define BEYONDSTATS_INSTALL_ROOT "/mnt/ext1"
#endif

#ifndef BEYONDSTATS_GITHUB_REPO
#define BEYONDSTATS_GITHUB_REPO "Lithexf/BeyondStats"
#endif

#define API_URL \
    "https://api.github.com/repos/" BEYONDSTATS_GITHUB_REPO "/releases/latest"

#define MAX_JSON_BYTES     (1024 * 1024)
#define MAX_LOG_BYTES      (256 * 1024)
#define CHECK_TIMEOUT_SECS 10

static const char *install_root(void)
{
    const char *root = getenv("BEYONDSTATS_INSTALL_ROOT");
    return root && *root ? root : BEYONDSTATS_INSTALL_ROOT;
}

static const char *update_root(void)
{
    const char *root = getenv("BEYONDSTATS_UPDATE_DIR");
    return root && *root ? root : STATS_DIR "/update";
}

static int path_join(char *out, size_t size, const char *a, const char *b)
{
    if (!out || !size || !a || !b) {
        if (out && size)
            out[0] = '\0';
        return 0;
    }
    const size_t a_size = strlen(a);
    const size_t b_size = strlen(b);
    if (a_size >= size || b_size >= size - a_size - 1) {
        out[0] = '\0';
        return 0;
    }
    memcpy(out, a, a_size);
    out[a_size] = '/';
    memcpy(out + a_size + 1, b, b_size + 1);
    return 1;
}

static int make_dir(const char *path)
{
    return path && *path && (mkdir(path, 0755) == 0 || errno == EEXIST);
}

static void update_log(const char *format, ...)
{
    char path[1024];
    if (!path_join(path, sizeof(path), STATS_DIR, "app.log"))
        return;
    struct stat st;
    if (stat(path, &st) == 0 && st.st_size >= (off_t)MAX_LOG_BYTES) {
        char old_path[1024];
        if (path_join(old_path, sizeof(old_path), STATS_DIR, "app.log.old"))
            rename(path, old_path);
    }
    FILE *file = fopen(path, "a");
    if (!file)
        return;
    time_t now = time(NULL);
    struct tm local;
    char stamp[32] = "0000-00-00 00:00:00";
    if (localtime_r(&now, &local) != NULL)
        strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &local);
    fprintf(file, "%s BeyondStats update-check: ", stamp);
    va_list args;
    va_start(args, format);
    vfprintf(file, format, args);
    va_end(args);
    fputc('\n', file);
    fclose(file);
}

static int fail(bs_update_info *info, int error, const char *format, ...)
{
    info->error = error;
    va_list args;
    va_start(args, format);
    vsnprintf(info->detail, sizeof(info->detail), format, args);
    va_end(args);
    update_log("error %d: %s", error, info->detail);
    return error;
}

static int safe_name(const char *value)
{
    return value && bs_valid_release_name(value, strlen(value));
}

static int parse_positive_int(const char *p, int *out)
{
    if (!p || !isdigit((unsigned char)*p))
        return 0;
    int value = 0;
    while (*p) {
        if (!isdigit((unsigned char)*p))
            return 0;
        int digit = *p++ - '0';
        if (value > (INT_MAX - digit) / 10)
            return 0;
        value = value * 10 + digit;
    }
    if (value <= 0)
        return 0;
    if (out)
        *out = value;
    return 1;
}

static int parse_version_parts(const char *value, int out[3],
                               const char **suffix_out)
{
    const unsigned char *p = (const unsigned char *)value;
    if (!p)
        return 0;
    if (*p == 'v' || *p == 'V')
        ++p;
    for (int i = 0; i < 3; ++i) {
        if (!isdigit(*p))
            return 0;
        int number = 0;
        while (isdigit(*p)) {
            int digit = *p++ - '0';
            if (number > (INT_MAX - digit) / 10)
                return 0;
            number = number * 10 + digit;
        }
        out[i] = number;
        if (i < 2 && *p++ != '.')
            return 0;
    }
    if (*p == '\0') {
        if (suffix_out)
            *suffix_out = NULL;
        return 1;
    }
    if (*p == '-' && p[1] != '\0') {
        if (suffix_out)
            *suffix_out = (const char *)(p + 1);
        return 1;
    }
    return 0;
}

/* Recognizes BeyondStats fork build numbers across all fork release styles:
 * - "f65", "f100"
 * - "beyondstats-f59", "beyondstats-f66"
 * - "v1.5.4-fork.54", "v1.5.6-fork.59" */
static int parse_fork_build_number(const char *value, int *num_out)
{
    if (!value || !*value)
        return 0;
    if ((value[0] == 'f' || value[0] == 'F')
        && parse_positive_int(value + 1, num_out))
        return 1;
    static const char prefix[] = "beyondstats-";
    if (strncmp(value, prefix, sizeof(prefix) - 1) == 0) {
        const char *rest = value + sizeof(prefix) - 1;
        if ((rest[0] == 'f' || rest[0] == 'F')
            && parse_positive_int(rest + 1, num_out))
            return 1;
    }
    int parts[3];
    const char *suffix = NULL;
    if (parse_version_parts(value, parts, &suffix) && suffix != NULL
        && strncmp(suffix, "fork.", 5) == 0
        && parse_positive_int(suffix + 5, num_out))
        return 1;
    return 0;
}

static int is_supported_release_tag(const char *value)
{
    int fork_num = 0;
    if (parse_fork_build_number(value, &fork_num))
        return 1;
    int parts[3];
    const char *suffix = NULL;
    return parse_version_parts(value, parts, &suffix) && suffix == NULL;
}

int bs_update_version_compare(const char *a, const char *b)
{
    int fa = 0, fb = 0;
    const int a_fork = parse_fork_build_number(a, &fa);
    const int b_fork = parse_fork_build_number(b, &fb);
    if (a_fork && b_fork)
        return (fa > fb) - (fa < fb);

    int va[3], vb[3];
    const char *sa = NULL;
    const char *sb = NULL;
    const int a_sem = parse_version_parts(a, va, &sa);
    const int b_sem = parse_version_parts(b, vb, &sb);
    /* Fork builds (f65, beyondstats-f66) supersede upstream v1.x releases. */
    if (a_fork != b_fork) {
        if (a_fork && b_sem && vb[0] < 2)
            return 1;
        if (b_fork && a_sem && va[0] < 2)
            return -1;
        return a_fork ? 1 : -1;
    }
    if (!a_sem || !b_sem) {
        if (a_sem != b_sem)
            return a_sem ? 1 : -1;
        return strcmp(a ? a : "", b ? b : "");
    }
    for (int i = 0; i < 3; ++i)
        if (va[i] != vb[i])
            return va[i] < vb[i] ? -1 : 1;
    if (!sa && !sb)
        return 0;
    if (!sa)
        return 1;
    if (!sb)
        return -1;
    return strcmp(sa, sb);
}

static int disabled_path(char out[1024])
{
    return snprintf(out, 1024, "%s/updates-disabled", STATS_DIR) < 1024;
}

static int ota_disabled_by_env(void)
{
    const char *value = getenv("BEYONDSTATS_OTA");
    return value && strcmp(value, "off") == 0;
}

int bs_update_auto_enabled(void)
{
    if (ota_disabled_by_env())
        return 0;
    char path[1024];
    return disabled_path(path) && access(path, F_OK) != 0;
}

int bs_update_set_auto_enabled(int enabled)
{
    char path[1024];
    if (!disabled_path(path) || !make_dir(STATS_DIR))
        return -1;
    if (enabled)
        return (unlink(path) == 0 || errno == ENOENT) ? 0 : -1;
    FILE *file = fopen(path, "w");
    if (!file)
        return -1;
    return fclose(file) == 0 ? 0 : -1;
}

static void *symbol(const char *name)
{
    static void *process;
    if (!process)
        process = dlopen(NULL, RTLD_LAZY);
    return process ? dlsym(process, name) : NULL;
}

int bs_update_network_connected(void)
{
    int (*get_state)(void) = (int (*)(void))symbol("GetNetState");
    return get_state && get_state() == 2; /* InkView CONNECTED */
}

int bs_update_connect_prompt(void)
{
    if (bs_update_network_connected())
        return 1;
    int (*silent)(const char *) =
        (int (*)(const char *))symbol("NetConnectSilent");
    if (silent && silent(NULL) == 0)
        return 1;
    int (*connect2)(const char *, int) =
        (int (*)(const char *, int))symbol("NetConnect2");
    if (connect2 && connect2(NULL, 0) == 0)
        return 1;
    int (*connect1)(const char *) =
        (int (*)(const char *))symbol("NetConnect");
    if (connect1 && connect1(NULL) == 0)
        return 1;
    return 0;
}

static int start_network(bs_update_info *info, int prompt)
{
    int (*silent)(const char *) =
        (int (*)(const char *))symbol("NetConnectSilent");
    if (silent && silent(NULL) == 0)
        return 1;
    if (!prompt) {
        fail(info, BS_UPDATE_ERR_NETWORK, "Wi-Fi is not connected");
        return 0;
    }
    int (*connect2)(const char *, int) =
        (int (*)(const char *, int))symbol("NetConnect2");
    if (connect2 && connect2(NULL, 0) == 0)
        return 1;
    int (*connect1)(const char *) =
        (int (*)(const char *))symbol("NetConnect");
    if (connect1 && connect1(NULL) == 0)
        return 1;
    fail(info, BS_UPDATE_ERR_NETWORK, "Wi-Fi is not connected");
    return 0;
}

static int connect_network(bs_update_info *info, int prompt)
{
    return bs_update_network_connected() || start_network(info, prompt);
}

static int write_all_fd(int fd, const void *buf, size_t len)
{
    const unsigned char *p = (const unsigned char *)buf;
    size_t remaining = len;
    while (remaining > 0) {
        ssize_t n = write(fd, p, remaining);
        if (n > 0) {
            p += n;
            remaining -= (size_t)n;
        } else if (n < 0 && errno == EINTR) {
            continue;
        } else {
            return 0;
        }
    }
    return 1;
}

static int open_new_file(const char *path, mode_t mode)
{
    int flags = O_WRONLY | O_CREAT | O_EXCL;
#ifdef O_NOFOLLOW
    flags |= O_NOFOLLOW;
#endif
    int fd;
    do {
        fd = open(path, flags, mode);
    } while (fd < 0 && errno == EINTR);
    return fd;
}

static int write_download(const void *data, int size, size_t max_bytes,
                          const char *path)
{
    if (!data || size <= 0 || (size_t)size > max_bytes || !path || !*path)
        return -1;
    unlink(path);
    int fd = open_new_file(path, 0600);
    if (fd < 0)
        return -1;
    int ok = write_all_fd(fd, data, (size_t)size);
    if (close(fd) != 0)
        ok = 0;
    if (!ok)
        unlink(path);
    return ok ? 0 : -1;
}

static int download_to(bs_update_info *info, const char *url, const char *path,
                       int timeout, size_t max_bytes)
{
    typedef void *(*quick3_fn)(const char *, int *, int, char *, char *, int *);
    typedef void *(*quick_fn)(const char *, int *, int);
    quick3_fn quick3 = (quick3_fn)symbol("QuickDownloadExt3");
    quick_fn quick = (quick_fn)symbol("QuickDownload");
    if (!quick3 && !quick)
        return fail(info, BS_UPDATE_ERR_UNSUPPORTED,
                    "Firmware has no synchronous download function");

    int size = 0;
    int net_error = 0;
    void *data = quick3
        ? quick3(url, &size, timeout, NULL, NULL, &net_error)
        : quick(url, &size, timeout);
    const int written = write_download(data, size, max_bytes, path);
    free(data);
    if (written == 0) {
        update_log("fetched %d bytes from %s", size, url);
        return 0;
    }
    return fail(info, BS_UPDATE_ERR_DOWNLOAD,
                "Release check failed (%d)", net_error);
}

static int copy_column(char *out, size_t size, sqlite3_stmt *statement, int column)
{
    if (sqlite3_column_type(statement, column) != SQLITE_TEXT)
        return 0;
    const unsigned char *value = sqlite3_column_text(statement, column);
    if (!value || strlen((const char *)value) >= size)
        return 0;
    strcpy(out, (const char *)value);
    return 1;
}

static int column_equals(sqlite3_stmt *statement, int column, const char *want)
{
    if (sqlite3_column_type(statement, column) != SQLITE_TEXT)
        return 0;
    const unsigned char *value = sqlite3_column_text(statement, column);
    return value && strcmp((const char *)value, want) == 0;
}

int bs_update_parse_release(const char *json, bs_update_info *info)
{
    if (!info)
        return BS_UPDATE_ERR_RESPONSE;
    sqlite3 *db = NULL;
    sqlite3_stmt *statement = NULL;
    if (!json || sqlite3_open(":memory:", &db) != SQLITE_OK) {
        sqlite3_close(db);
        return fail(info, BS_UPDATE_ERR_RESPONSE,
                    "Could not parse release response");
    }

    const char *release_sql =
        "SELECT json_extract(?1,'$.tag_name'),"
        " json_type(?1,'$.draft'), json_type(?1,'$.prerelease')"
        " WHERE json_valid(?1)";
    int ok = sqlite3_prepare_v2(db, release_sql, -1, &statement, NULL) == SQLITE_OK;
    if (ok) {
        sqlite3_bind_text(statement, 1, json, -1, SQLITE_STATIC);
        ok = sqlite3_step(statement) == SQLITE_ROW
            && copy_column(info->latest_version, sizeof(info->latest_version),
                           statement, 0)
            && column_equals(statement, 1, "false")
            && column_equals(statement, 2, "false")
            && safe_name(info->latest_version)
            && is_supported_release_tag(info->latest_version);
    }
    sqlite3_finalize(statement);
    sqlite3_close(db);
    if (!ok) {
        info->latest_version[0] = '\0';
        return fail(info, BS_UPDATE_ERR_RESPONSE,
                    "Release response has no valid published tag");
    }
    return 0;
}

int bs_update_read_current(bs_update_info *info)
{
    char path[1024];
    if (!path_join(path, sizeof(path), install_root(),
                   "applications/beyondstats/current"))
        return fail(info, BS_UPDATE_ERR_INSTALL, "Current release path too long");
    FILE *file = fopen(path, "r");
    if (!file)
        return fail(info, BS_UPDATE_ERR_INSTALL, "Could not read current release");
    const int ok = fgets(info->current_version, sizeof(info->current_version), file)
        != NULL;
    fclose(file);
    info->current_version[strcspn(info->current_version, "\r\n")] = '\0';
    return ok && safe_name(info->current_version)
        ? 0 : fail(info, BS_UPDATE_ERR_INSTALL, "Current release name is invalid");
}

static char *read_file_bounded(const char *path, size_t max_size)
{
    if (!path || !*path)
        return NULL;
    int flags = O_RDONLY | O_NONBLOCK;
#ifdef O_NOFOLLOW
    flags |= O_NOFOLLOW;
#endif
    int fd;
    do {
        fd = open(path, flags);
    } while (fd < 0 && errno == EINTR);
    if (fd < 0)
        return NULL;

    struct stat st;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)
        || st.st_size < 0 || (uint64_t)st.st_size > max_size) {
        close(fd);
        return NULL;
    }

    size_t cap = (size_t)st.st_size;
    char *data = malloc(cap + 1);
    if (!data) {
        close(fd);
        return NULL;
    }

    size_t total = 0;
    while (total < cap) {
        ssize_t n = read(fd, data + total, cap - total);
        if (n > 0) {
            total += (size_t)n;
        } else if (n == 0) {
            break;
        } else if (errno == EINTR) {
            continue;
        } else {
            free(data);
            close(fd);
            return NULL;
        }
    }

    char extra;
    ssize_t tail;
    do {
        tail = read(fd, &extra, 1);
    } while (tail < 0 && errno == EINTR);
    close(fd);
    if (tail != 0) {
        free(data);
        return NULL;
    }

    data[total] = '\0';
    return data;
}

int bs_update_check(bs_update_info *info, int connect_mode)
{
    memset(info, 0, sizeof(*info));
    if (ota_disabled_by_env())
        return fail(info, BS_UPDATE_ERR_UNSUPPORTED,
                    "Update checks disabled by BEYONDSTATS_OTA=off");
    if (bs_update_read_current(info) != 0)
        return info->error;
    if (connect_mode != BS_UPDATE_CONNECT_NONE
        && !connect_network(info, connect_mode == BS_UPDATE_CONNECT_PROMPT))
        return info->error;

    if (!make_dir(STATS_DIR) || !make_dir(update_root()))
        return fail(info, BS_UPDATE_ERR_INSTALL, "Could not create update directory");
    char json_name[64];
    snprintf(json_name, sizeof(json_name), "latest.%ld.json", (long)getpid());
    char json_path[1024];
    if (!path_join(json_path, sizeof(json_path), update_root(), json_name))
        return fail(info, BS_UPDATE_ERR_INSTALL, "Update JSON path too long");
    unlink(json_path);
    if (download_to(info, API_URL, json_path, CHECK_TIMEOUT_SECS,
                    MAX_JSON_BYTES) != 0)
        return info->error;
    char *json = read_file_bounded(json_path, MAX_JSON_BYTES);
    unlink(json_path);
    if (!json)
        return fail(info, BS_UPDATE_ERR_RESPONSE, "Could not read release response");
    const int parsed = bs_update_parse_release(json, info);
    free(json);
    if (parsed != 0)
        return info->error;
    info->error = 0;
    info->detail[0] = '\0';
    update_log("current %s, latest %s", info->current_version,
               info->latest_version);
    return bs_update_version_compare(info->current_version,
                                     info->latest_version) < 0
        ? BS_UPDATE_AVAILABLE : BS_UPDATE_CURRENT;
}
````

## File: test/test_consistency.c
````c
#include "stats_model.h"
#include "tracker.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static void exec_sql(sqlite3 *db, const char *sql)
{
    char *error = NULL;
    if (sqlite3_exec(db, sql, NULL, NULL, &error) != SQLITE_OK) {
        fprintf(stderr, "%s\n%s\n", error ? error : "SQL failed", sql);
        exit(1);
    }
}

int main(void)
{
    setenv("TZ", "UTC", 1);
    tzset();
    const char *stats_path = "/tmp/bs_consistency_stats.db";
    const char *explorer_path = "/tmp/bs_consistency_explorer.db";
    unlink(stats_path);
    unlink(explorer_path);

    sqlite3 *explorer = NULL;
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    exec_sql(explorer,
        "CREATE TABLE books_impl(id INTEGER PRIMARY KEY,title TEXT,author TEXT);"
        "CREATE TABLE folders(id INTEGER PRIMARY KEY,name TEXT);"
        "CREATE TABLE files(book_id INTEGER,storageid INTEGER,fast_hash BLOB,"
        " folder_id INTEGER,filename TEXT,modification_time INTEGER);"
        "CREATE TABLE books_settings(bookid INTEGER,profileid INTEGER,position TEXT,"
        " position_ts INTEGER,cpage INTEGER,npage INTEGER,opentime INTEGER,"
        " completed INTEGER,completed_ts INTEGER);"
        "INSERT INTO folders VALUES(1,'/tmp');"
        "INSERT INTO books_impl VALUES(1,'Alpha','Ada'),(2,'Beta','Bea');"
        "INSERT INTO files VALUES(1,1,x'aa',1,'alpha.epub',1),"
        " (2,1,x'bb',1,'beta.epub',1);"
        "INSERT INTO books_settings VALUES"
        " (1,1,'p',strftime('%s','now'),10,100,strftime('%s','now','-5 minutes'),1,"
        " strftime('%s','now')),"
        " (2,1,'p',strftime('%s','now'),5,100,strftime('%s','now','-5 minutes'),0,0);");
    sqlite3_close(explorer);

    tracker setup;
    assert(tracker_init(&setup, stats_path, explorer_path) == 0);
    exec_sql(setup.stats,
        "INSERT INTO books(book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
        " VALUES(1,'Alpha','Ada','',10,100,1,strftime('%s','now'),strftime('%s','now')),"
        "        (2,'Beta','Bea','',5,100,0,0,strftime('%s','now'));"
        "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
        " VALUES"
        " (1,strftime('%s','now','-80 seconds'),strftime('%s','now','-40 seconds'),40,9,10,0),"
        " (2,strftime('%s','now','-40 seconds'),strftime('%s','now'),40,NULL,NULL,0);");
    tracker_close(&setup);

    bs_error error;
    bs_context *context = NULL;
    assert(bs_context_open(&context, stats_path, explorer_path, &error) == 0);

    time_t now = time(NULL);
    struct tm local;
    assert(localtime_r(&now, &local) != NULL);
    int year = local.tm_year + 1900;
    int month = local.tm_mon + 1;

    bs_overall overall;
    assert(bs_load_overall(context, &overall, &error) == 0);
    bs_year yr;
    assert(bs_load_year(context, year, &yr, &error) == 0);
    bs_month mon;
    assert(bs_load_month(context, year, month, &mon, &error) == 0);

    /* Two 40 s books make one >=60 s reading day in Overview, Streak, Calendar. */
    assert(overall.today_secs == 80);
    assert(overall.streak_days == 1);
    assert(yr.heat[local.tm_yday] != 0);
    assert(yr.days_read == 1);
    assert(yr.current_streak == 1);
    assert(mon.day[local.tm_mday - 1].seconds == 80);
    assert(mon.day[local.tm_mday - 1].book_count == 2);

    /* Streak hours share Completed's extrapolation: raw 80 s for the two
     * sessions plus Alpha's 3960 s prior estimate, allocated to its session
     * date (today, so both monthly and yearly totals see it). */
    assert(yr.month_seconds == 4040);
    assert(yr.year_seconds == 4040);

    /* Finished-book totals agree between Overview, Streak and Completed. */
    assert(overall.books_finished == 1);
    assert(yr.books_finished == 1);

    /* Completed shelf: detail fields and the existing extrapolation math are
     * shared with Overview. One tracked page of a 100-page book in 40 s
     * implies 1.5 pages/min and 99 prior pages -> 3960 + 40 = 4000 seconds.
     * Sessions under 60 s do not count toward session_count. */
    bs_reading_list done;
    assert(bs_load_completed_books(context, &done, &error) == 0);
    assert(done.count == 1);
    assert(done.books[0].ok && done.books[0].completed);
    assert(strcmp(done.books[0].title, "Alpha") == 0);
    assert(strcmp(done.books[0].author, "Ada") == 0);
    assert(done.books[0].reading_days == 1);
    assert(done.books[0].days_spent == 1);
    assert(done.books[0].session_count == 0);
    assert(done.books[0].book_seconds == 40);
    assert(done.books[0].prior_seconds == 3960);
    assert(done.books[0].today_seconds == 40);
    bs_reading_list_free(&done);

    /* Overview must scope its displayed-book cards to that book's ID. Alpha
     * is completed, so only Beta remains and Beta's today/session values must
     * be 40 s / 0 sessions (< 60 s), not the combined 80 s daily total. */
    bs_reading_list active;
    assert(bs_load_reading_books(context, &active, &error) == 0);
    assert(active.count == 1);
    assert(strcmp(active.books[0].title, "Beta") == 0);
    assert(active.books[0].today_seconds == 40);
    assert(active.books[0].session_count == 0);
    assert(active.books[0].book_seconds == 40);
    /* Beta has no tracked pages, so its measured pace must remain zero rather
     * than borrowing Alpha's/global pages-per-minute for display. */
    assert(active.books[0].pages_per_min == 0.0);
    bs_reading_list_free(&active);

    /* A contiguous midnight-split read is one logical session. These two raw
     * rows are 40 s each and merge to 80 s (>= 60 s), so both session_count
     * and avg_session_min count it (while today's 40 s open is excluded). */
    sqlite3 *raw = NULL;
    assert(sqlite3_open(stats_path, &raw) == SQLITE_OK);
    exec_sql(raw,
        "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
        " VALUES"
        " (2,strftime('%s','2020-01-01 23:59:19'),strftime('%s','2020-01-01 23:59:59'),40,NULL,NULL,0),"
        " (2,strftime('%s','2020-01-02 00:00:00'),strftime('%s','2020-01-02 00:00:40'),40,NULL,NULL,0);");
    sqlite3_close(raw);

    bs_reading_list merged;
    assert(bs_load_reading_books(context, &merged, &error) == 0);
    assert(merged.count == 1);
    assert(merged.books[0].today_seconds == 40);
    assert(merged.books[0].reading_days == 3);
    assert(merged.books[0].session_count == 1);
    assert(merged.books[0].avg_session_min > 1.33
           && merged.books[0].avg_session_min < 1.34);
    assert(merged.books[0].pages_per_min == 0.0);
    bs_reading_list_free(&merged);

    /* Exact 60-second boundary counts as a qualifying session. */
    raw = NULL;
    assert(sqlite3_open(stats_path, &raw) == SQLITE_OK);
    exec_sql(raw,
        "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
        " VALUES"
        " (2,strftime('%s','2020-01-03 10:00:00'),strftime('%s','2020-01-03 10:01:00'),60,NULL,NULL,0);");
    sqlite3_close(raw);
    assert(bs_load_reading_books(context, &merged, &error) == 0);
    assert(merged.count == 1);
    assert(merged.books[0].session_count == 2);
    assert(merged.books[0].avg_session_min > 1.16
           && merged.books[0].avg_session_min < 1.17);
    bs_reading_list_free(&merged);

    /* Completed book spanning two months of the current year: raw 2000 s
     * (1000 s in January, 1000 s this month), 90 tracked pages at 2.7 pages/min
     * -> 222 s prior. Allocation keeps raw time on its dates and scales prior
     * proportionally: year gets all 222 s; month gets 111 s unless this month
     * is January (then all 222 s). The Completed total is 2222 s. */
    sqlite3 *raw_explorer = NULL;
    assert(sqlite3_open(explorer_path, &raw_explorer) == SQLITE_OK);
    exec_sql(raw_explorer,
        "INSERT INTO books_impl VALUES(3,'Gamma','Gina');"
        "INSERT INTO files VALUES(3,1,x'cc',1,'gamma.epub',1);"
        "INSERT INTO books_settings VALUES"
        " (3,1,'p',strftime('%s','now'),100,100,strftime('%s','now'),1,"
        " strftime('%s','now'));");
    sqlite3_close(raw_explorer);
    raw = NULL;
    assert(sqlite3_open(stats_path, &raw) == SQLITE_OK);
    exec_sql(raw,
        "INSERT INTO books(book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
        " VALUES(3,'Gamma','Gina','',100,100,1,strftime('%s','now'),strftime('%s','now'));"
        "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
        " VALUES"
        " (3,strftime('%s','now','start of year','+10 days'),"
        "     strftime('%s','now','start of year','+10 days','+1000 seconds'),1000,10,50,0),"
        " (3,strftime('%s','now','-1000 seconds'),strftime('%s','now'),1000,50,100,0);");
    sqlite3_close(raw);

    bs_year allocated;
    assert(bs_load_year(context, year, &allocated, &error) == 0);
    assert(allocated.year_seconds == 4040 + 2222);
    assert(allocated.month_seconds
           == 4040 + (local.tm_mon == 0 ? 2222 : 1111));
    bs_reading_list completed;
    assert(bs_load_completed_books(context, &completed, &error) == 0);
    assert(completed.count == 2);
    const bs_current_book *gamma = NULL;
    for (size_t i = 0; i < completed.count; ++i)
        if (strcmp(completed.books[i].title, "Gamma") == 0)
            gamma = &completed.books[i];
    assert(gamma);
    assert(strcmp(gamma->author, "Gina") == 0);
    assert(gamma->book_seconds == 2000);
    assert(gamma->prior_seconds == 222);
    assert(gamma->book_seconds + gamma->prior_seconds == 2222);
    assert(gamma->days_spent >= gamma->reading_days);
    bs_reading_list_free(&completed);

    /* Explicit calendar span test for Completed detail:
     * - Book 4 (Delta): read on 2025-05-01 and 2025-05-03 (2 active days),
     *   marked completed on 2025-05-10 -> days_spent == 10 (inclusive span
     *   from start to finish), reading_days == 2, session_count == 2.
     * - Book 5 (Epsilon): marked completed on 2025-05-12 with zero tracked
     *   sessions -> days_spent == 0 (unknown -> UI shows "—"). */
    raw_explorer = NULL;
    assert(sqlite3_open(explorer_path, &raw_explorer) == SQLITE_OK);
    exec_sql(raw_explorer,
        "INSERT INTO books_impl VALUES(4,'Delta','Dan'),(5,'Epsilon','Eva');"
        "INSERT INTO files VALUES(4,1,x'dd',1,'delta.epub',1),(5,1,x'ee',1,'epsilon.epub',1);"
        "INSERT INTO books_settings VALUES"
        " (4,1,'p',strftime('%s','2025-05-03 12:00:00','utc'),200,200,"
        "  strftime('%s','2025-05-03 11:00:00','utc'),1,"
        "  strftime('%s','2025-05-10 12:00:00','utc')),"
        " (5,1,'p',strftime('%s','2025-05-12 12:00:00','utc'),150,150,"
        "  strftime('%s','2025-05-12 12:00:00','utc'),1,"
        "  strftime('%s','2025-05-12 12:00:00','utc'));");
    sqlite3_close(raw_explorer);
    raw = NULL;
    assert(sqlite3_open(stats_path, &raw) == SQLITE_OK);
    exec_sql(raw,
        "INSERT INTO books(book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
        " VALUES"
        " (4,'Delta','Dan','',200,200,1,strftime('%s','2025-05-10 12:00:00','utc'),"
        "  strftime('%s','2025-05-03 12:00:00','utc')),"
        " (5,'Epsilon','Eva','',150,150,1,strftime('%s','2025-05-12 12:00:00','utc'),"
        "  strftime('%s','2025-05-12 12:00:00','utc'));"
        "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
        " VALUES"
        " (4,strftime('%s','2025-05-01 12:00:00','utc'),strftime('%s','2025-05-01 13:00:00','utc'),3600,1,60,0),"
        " (4,strftime('%s','2025-05-03 12:00:00','utc'),strftime('%s','2025-05-03 12:30:00','utc'),1800,60,90,0);");
    sqlite3_close(raw);

    bs_reading_list span_check;
    assert(bs_load_completed_books(context, &span_check, &error) == 0);
    const bs_current_book *delta = NULL;
    const bs_current_book *epsilon = NULL;
    for (size_t i = 0; i < span_check.count; ++i) {
        if (strcmp(span_check.books[i].title, "Delta") == 0)
            delta = &span_check.books[i];
        else if (strcmp(span_check.books[i].title, "Epsilon") == 0)
            epsilon = &span_check.books[i];
    }
    assert(delta && epsilon);
    assert(strcmp(delta->author, "Dan") == 0);
    assert(delta->reading_days == 2);
    assert(delta->days_spent == 10);
    assert(delta->session_count == 2);
    assert(strcmp(epsilon->author, "Eva") == 0);
    assert(epsilon->reading_days == 0);
    assert(epsilon->days_spent == 0);
    assert(epsilon->session_count == 0);
    bs_reading_list_free(&span_check);

    /* Scale test: 200 completed books verify single-query grouped allocation
     * and Completed shelf agree without N+1 slowdown. */
    raw_explorer = NULL;
    assert(sqlite3_open(explorer_path, &raw_explorer) == SQLITE_OK);
    exec_sql(raw_explorer, "BEGIN;");
    raw = NULL;
    assert(sqlite3_open(stats_path, &raw) == SQLITE_OK);
    exec_sql(raw, "BEGIN;");
    for (int id = 100; id < 300; ++id) {
        char sql[512];
        snprintf(sql, sizeof(sql),
                 "INSERT INTO books_impl VALUES(%d,'Scale %d','Author %d');"
                 "INSERT INTO files VALUES(%d,1,x'01',1,'scale%d.epub',1);"
                 "INSERT INTO books_settings VALUES(%d,1,'p',strftime('%%s','now'),"
                 "100,100,strftime('%%s','now'),1,strftime('%%s','now'));",
                 id, id, id, id, id, id);
        exec_sql(raw_explorer, sql);
        snprintf(sql, sizeof(sql),
                 "INSERT INTO books(book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
                 " VALUES(%d,'Scale %d','Author %d','',100,100,1,strftime('%%s','now'),strftime('%%s','now'));"
                 "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,pages_end,recovered)"
                 " VALUES(%d,strftime('%%s','now','-600 seconds'),strftime('%%s','now'),600,50,100,0);",
                 id, id, id, id);
        exec_sql(raw, sql);
    }
    exec_sql(raw_explorer, "COMMIT;");
    exec_sql(raw, "COMMIT;");
    sqlite3_close(raw_explorer);
    sqlite3_close(raw);

    bs_year scaled_year;
    assert(bs_load_year(context, year, &scaled_year, &error) == 0);
    assert(scaled_year.books_finished == 202);
    /* Each of the 200 scale books has 600 s raw + 600 s prior = 1200 s. */
    assert(scaled_year.year_seconds == 4040 + 2222 + 200 * 1200);
    assert(scaled_year.month_seconds
           == 4040 + (local.tm_mon == 0 ? 2222 : 1111) + 200 * 1200);
    bs_reading_list scaled_done;
    assert(bs_load_completed_books(context, &scaled_done, &error) == 0);
    assert(scaled_done.count == 204);
    bs_reading_list_free(&scaled_done);

    bs_month_free(&mon);
    bs_context_close(context);
    unlink(explorer_path);
    unlink(stats_path);
    unlink("/tmp/bs_consistency_stats.db.premigrate");
    puts("all consistency tests ok");
    return 0;
}
````

## File: test/test_launcher.sh
````bash
#!/bin/sh
set -eu

tmp=$(mktemp -d "${TMPDIR:-/tmp}/beyondstats-launcher.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
release="$tmp/applications/beyondstats/releases/v1"
calls="$tmp/calls"
mkdir -p "$release" "$tmp/system/pbreadstats"
printf 'legacy-db\n' > "$tmp/system/pbreadstats/betterstats.db"
printf 'legacy-wal\n' > "$tmp/system/pbreadstats/betterstats.db-wal"
printf 'v1\n' > "$tmp/applications/beyondstats/current"
cp packaging/BeyondStats.app "$tmp/applications/BeyondStats.app"
chmod +x "$tmp/applications/BeyondStats.app"

for name in beyondstats-inkview-softfp beyondstats-inkview-hardfp; do
    label=${name##*-}
    sed "s/@LABEL@/$label/" > "$release/$name" <<'SCRIPT'
#!/bin/sh
printf '%s:%s\n' '@LABEL@' "${1:-}" >> "$BEYONDSTATS_TEST_CALLS"
SCRIPT
    chmod +x "$release/$name"
done
cat > "$release/beyondstats-qt-softfp" <<'SCRIPT'
#!/bin/sh
printf 'qt\n' >> "$BEYONDSTATS_TEST_CALLS"
if [ "${BEYONDSTATS_QT_TEST:-fail}" = ready ]; then
    : > "$BEYONDSTATS_READY_FILE"
    exit 0
fi
exit 127
SCRIPT
chmod +x "$release/beyondstats-qt-softfp"
printf 'version=v1\n' > "$release/manifest"

run_launcher() {
    status=0
    BEYONDSTATS_INSTALL_ROOT="$tmp" BEYONDSTATS_TEST_CALLS="$calls" \
        sh "$tmp/applications/BeyondStats.app" "$@" || status=$?
    sleep 1
    return "$status"
}

: > "$calls"
BEYONDSTATS_QT_TEST=ready run_launcher
grep -q '^qt$' "$calls"
grep -q '^softfp:$' "$calls" && { echo "unexpected softfp fallback" >&2; exit 1; }
[ -f "$tmp/system/beyondstats/beyondstats.db" ]
[ ! -e "$tmp/system/pbreadstats" ]
grep -q '^legacy-db$' "$tmp/system/beyondstats/beyondstats.db"

: > "$calls"
BEYONDSTATS_QT_TEST=fail run_launcher
grep -q '^qt$' "$calls"
grep -q '^softfp:$' "$calls"

: > "$calls"
mkdir -p "$tmp/loaders/lib"
: > "$tmp/loaders/lib/ld-linux-armhf.so.3"
BEYONDSTATS_ABI=auto BEYONDSTATS_LOADER_ROOT="$tmp/loaders" run_launcher
grep -q '^hardfp:$' "$calls"
grep -q '^qt$' "$calls" && { echo "Qt ran on hardfp" >&2; exit 1; }

: > "$calls"
BEYONDSTATS_ABI=hardfp run_launcher --daemon
grep -q '^hardfp:--daemon$' "$calls"

# Verify app.log rotation at >= 256 KiB
dd if=/dev/zero of="$tmp/system/beyondstats/app.log" bs=1024 count=260 2>/dev/null
BEYONDSTATS_QT_TEST=ready run_launcher
[ -f "$tmp/system/beyondstats/app.log.old" ]
[ ! -f "$tmp/system/beyondstats/app.log" ]

printf '../escape\n' > "$tmp/applications/beyondstats/current"
if run_launcher; then
    echo "invalid release pointer was accepted" >&2
    exit 1
fi

printf '..\n' > "$tmp/applications/beyondstats/current"
if run_launcher; then
    echo "dot release pointer was accepted" >&2
    exit 1
fi

# Crash-loop guard: two failed Qt starts within five minutes skip Qt on the
# next launch; a successful Qt start after the window clears the counter.
printf 'v1\n' > "$tmp/applications/beyondstats/current"
rm -f "$tmp/system/beyondstats/qt-not-ready"
: > "$calls"
BEYONDSTATS_QT_TEST=fail BEYONDSTATS_NOW=1000 run_launcher
grep -q '^qt$' "$calls"
grep -q '^softfp:$' "$calls"
[ -f "$tmp/system/beyondstats/qt-not-ready" ]

: > "$calls"
BEYONDSTATS_QT_TEST=fail BEYONDSTATS_NOW=1100 run_launcher
grep -q '^qt$' "$calls"
grep -q '^softfp:$' "$calls"
[ "$(cat "$tmp/system/beyondstats/qt-not-ready")" = "2 1100" ]

: > "$calls"
BEYONDSTATS_QT_TEST=fail BEYONDSTATS_NOW=1200 run_launcher
grep -q '^qt$' "$calls" && { echo "Qt did not skip during crash-loop guard" >&2; exit 1; }
grep -q '^softfp:$' "$calls"

: > "$calls"
BEYONDSTATS_QT_TEST=ready BEYONDSTATS_NOW=2001 run_launcher
grep -q '^qt$' "$calls"
grep -q '^softfp:$' "$calls" && { echo "unexpected softfp fallback after recovery" >&2; exit 1; }
[ ! -f "$tmp/system/beyondstats/qt-not-ready" ]

: > "$calls"
BEYONDSTATS_QT_TEST=fail BEYONDSTATS_NOW=2100 run_launcher
grep -q '^qt$' "$calls"

# Interrupted first launch left an empty new directory: recover the legacy DB,
# its WAL/SHM files, and cover cache without overwriting existing BeyondStats DBs.
rm -rf "$tmp/system/beyondstats" "$tmp/system/pbreadstats"
mkdir -p "$tmp/system/beyondstats" "$tmp/system/pbreadstats/covers"
printf 'legacy-db\n' > "$tmp/system/pbreadstats/betterstats.db"
printf 'legacy-wal\n' > "$tmp/system/pbreadstats/betterstats.db-wal"
printf 'legacy-shm\n' > "$tmp/system/pbreadstats/betterstats.db-shm"
printf 'cover-bytes\n' > "$tmp/system/pbreadstats/covers/abc.png"
: > "$calls"
BEYONDSTATS_QT_TEST=ready run_launcher
grep -q '^legacy-db$' "$tmp/system/beyondstats/beyondstats.db"
test -f "$tmp/system/beyondstats/beyondstats.db-wal"
test -f "$tmp/system/beyondstats/beyondstats.db-shm"
test -f "$tmp/system/beyondstats/covers/abc.png"
test ! -e "$tmp/system/pbreadstats/betterstats.db"

# Existing beyondstats.db (TRUNCATE mode, no -wal/-shm) must NEVER inherit
# orphaned legacy betterstats.db-wal/-shm sidecars.
rm -rf "$tmp/system/beyondstats" "$tmp/system/pbreadstats"
mkdir -p "$tmp/system/beyondstats" "$tmp/system/pbreadstats"
printf 'new-db\n' > "$tmp/system/beyondstats/beyondstats.db"
printf 'stale-legacy-db\n' > "$tmp/system/pbreadstats/betterstats.db"
printf 'stale-legacy-wal\n' > "$tmp/system/pbreadstats/betterstats.db-wal"
printf 'stale-legacy-shm\n' > "$tmp/system/pbreadstats/betterstats.db-shm"
: > "$calls"
BEYONDSTATS_QT_TEST=ready run_launcher
grep -q '^new-db$' "$tmp/system/beyondstats/beyondstats.db"
test ! -e "$tmp/system/beyondstats/beyondstats.db-wal"
test ! -e "$tmp/system/beyondstats/beyondstats.db-shm"

# Fresh install with failing Qt creates $stats_dir and records crash-loop guard.
rm -rf "$tmp/system/beyondstats" "$tmp/system/pbreadstats"
: > "$calls"
BEYONDSTATS_QT_TEST=fail BEYONDSTATS_NOW=3000 run_launcher
test -f "$tmp/system/beyondstats/qt-not-ready"
[ "$(cat "$tmp/system/beyondstats/qt-not-ready")" = "1 3000" ]

echo "all launcher tests ok"
````

## File: docs/BUILDING.md
````markdown
# Building BeyondStats

BeyondStats ships three ARM ELFs behind one small dispatcher:

- `beyondstats-qt-softfp` — Qt 6.8.2/QML UI for compatible firmware.
- `beyondstats-inkview-softfp` — Qt-free fallback for normal ARM EABI devices.
- `beyondstats-inkview-hardfp` — Qt-free hard-float build for PB1030/RK3566.

Qt is never bundled; each executable dynamically links the firmware libraries.
The builds run in Docker, so no host Qt or ARM toolchain is required.

## Prerequisites

- **Linux**, **macOS**, or **Windows with WSL2** (native Windows shells are not
  supported for `make test` or `make package`; `.gitattributes` enforces POSIX
  LF line endings on all scripts and sources across platforms).
- **Docker** (Docker Engine on Linux, Docker Desktop with WSL2 backend on
  Windows, or OrbStack/Docker Desktop on macOS). The pinned Qt6 builder image
  is pulled automatically on first `make qt`.
- **git**, **make**, **zip**, and **sha256sum** (Linux/coreutils) or **shasum**
  (macOS).
- A C compiler (`cc`) on the host for the unit tests (`make test`). Host tests
  compile the vendored `vendor/sqlite3.c` (SQLite 3.55.0) directly with
  `-DSQLITE_DQS=0`, so no host `libsqlite3-dev` package is required.
- Optional: **Python 3 + Pillow** only if you want to regenerate the icons.

Automatic GitHub Actions CI is not enabled. Run `make test`, `make sdk`,
`make qt`, `make hardfp`, and `make package` directly on a Linux host (the
same commands the former workflow used).

## One-time setup

```bash
make sdk
```

This fetches [fstanis/pocketbook-sdk-qt6](https://github.com/fstanis/pocketbook-sdk-qt6)
at the pinned commit in `Makefile` into `third_party/` and sparse-checks-out
only the four SDK files the build links against (`inkview.h`, `hwconfig.h` and
two stub libraries) — about 2 MB, not the full 2.6 GB SDK submodule.

## Build

```bash
make qt       # Qt + InkView, soft-float
make hardfp   # InkView, hard-float
make package  # both builds + installable ZIP
```

The outputs are:

```
build-qt/beyondstats-qt-softfp
build-qt/beyondstats-inkview-softfp
build-hardfp/beyondstats-inkview-hardfp
build-package/BeyondStats-<version>.zip
```

`make qt` uses the pinned `QT_IMG` image from `Makefile`:

```
docker run --rm -v "$PWD:/src" -w /src \
  ghcr.io/fstanis/pocketbook-sdk-qt6-builder@sha256:... \
  bash -c 'cmake -B build-qt -DCMAKE_TOOLCHAIN_FILE=.../pocketbook.toolchain.cmake \
           && cmake --build build-qt -j8'
```

`make hardfp` builds `tools/Dockerfile.hardfp` locally (pinned `debian:bookworm-slim`
digest) and uses Debian's `arm-linux-gnueabihf` cross compiler. Both InkView
variants use the same C sources. Current outputs require glibc 2.34 or newer; an
older firmware toolchain should be added only if testing finds a supported device
below that baseline.

## Package layout and updates

The ZIP extracts directly onto the reader:

```
applications/BeyondStats.app
applications/icons/beyondstats.bmp
applications/icons/beyondstats_f.bmp
applications/beyondstats/current
applications/beyondstats/releases/<version>/
  beyondstats-qt-softfp
  beyondstats-inkview-softfp
  beyondstats-inkview-hardfp
  manifest
  SHA256SUMS
  SCRIPTS.SHA256
```

The on-device update checker queries the latest stable GitHub release
(configurable at build time via `BEYONDSTATS_GITHUB_REPO`, defaulting to
`Lithexf/BeyondStats`) when Wi-Fi is available. If a newer version is found,
BeyondStats shows a closeable notification popup directing the user to download
the release ZIP from GitHub and install it manually via USB. BeyondStats does
not download, extract, or install packages over Wi-Fi.

When packaging via `make package`, the build generates `manifest`, `SHA256SUMS`
(all three binaries and `manifest`), and `SCRIPTS.SHA256` (`BeyondStats.app`)
for release integrity verification. Release packages follow the naming scheme
`BeyondStats-f<commit_count>.zip` (for example `BeyondStats-f90.zip`).

## Deploy (development)

With the reader mounted over USB:

```bash
make deploy                     # uses default DEVICE=/Volumes/PB710
make deploy DEVICE=/mnt/pb710   # override mount point on Linux/WSL
```

## Tests

```bash
make check   # full local gate: tripwires, shell syntax, host tests, ASan/UBSan, fuzz smoke
make test    # host tests only
```

Builds and runs the tracker, daemon singleton, daemon integration, file-handler
parser, Autostart preference, shared statistics model, update-check release
parser/settings and launcher dispatcher checks on the host. No device is
needed.

## Icons

The launcher icons are checked in under `qt/qml/` and embedded into both
frontends (8-bit 106x128 BMP; the focused variant uses a filled disc matching
the firmware's round highlight). `src/app_icons.c` installs them and repairs
the `U_beyondstats` entry in `view.json` from both Qt and the Qt-free InkView
`--prepare`/launch paths, so hard-float and fallback readers also get the
icon. To regenerate both BMPs and `src/app_icons_data.h`:

```bash
pip install Pillow   # or: uv run --with pillow make icons
make icons
```

## Project layout

See the project tree in [README.md](../README.md#project-layout). Fetched SDK
files live in the git-ignored `third_party/` directory.

## Runtime data flow

```text
stock reader <--> explorer-3.db (read-only)
                       |
                       v
                 tracker / daemon ---> beyondstats.db
                                            |
                                            v
                             stats_model --> Qt QML UI
                                         \--> InkView UI
```

## How the pieces fit

- `src/*.c` is plain C shared by both UIs. It derives sessions, aggregates every
  tab, extracts book covers, configures autostart, checks for newer releases
  and runs the daemon.
- `qt/src/main.cpp` boots Qt and creates a ready marker after the QML root loads.
  `stats_bridge.cpp` exposes the shared statistics and updater to QML.
- `inkview/main.c` renders the same four tabs and settings directly through
  InkView and also supplies the daemon entry point for both ABIs.
- `packaging/BeyondStats.app` selects the ABI, starts tracking, attempts Qt and
  falls back to InkView when no ready marker appears.
- `qt/qml/` is the UI. Text goes through the `Tr` singleton for DE/EN; all
  spacing/colors come from the firmware's `GlobalValues`.

See the toolchain notes in
[fstanis/pocketbook-sdk-qt6](https://github.com/fstanis/pocketbook-sdk-qt6) for
the Qt-side constraints (`rcc --no-zstd`, soft-float ABI and exact Qt version).
````

## File: qt/qml/OverviewTab.qml
````
import QtQuick
import com.pocketbook.controls
import "."

Item {
    id: tab

    property var ov: ({})
    property var books: []
    property int bookIdx: 0
    property var book: books.length > 0 ? books[bookIdx] : ({})
    property string errorMessage: stats.lastError
    readonly property bool hasError: errorMessage !== "" || stats.lastError !== ""

    function refresh() {
        var o = stats.overall();
        var err = stats.lastError;
        if (o && Object.keys(o).length > 0)
            ov = o;
        var b = stats.readingBooks();
        if (stats.lastError === "" && err === "") {
            books = b;
            if (bookIdx >= books.length)
                bookIdx = Math.max(0, books.length - 1);
        }
        errorMessage = stats.lastError !== "" ? stats.lastError : err;
    }

    Component.onCompleted: if (visible) refresh()
    onVisibleChanged: if (visible) refresh()

    Connections {
        target: stats
        function onDataChanged() {
            if (tab.visible)
                tab.refresh();
        }
    }

    Column {
        visible: tab.hasError
        anchors.centerIn: parent
        width: parent.width - 2 * GlobalValues.defaultViewSideMargin
        spacing: Global.dp(8)

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.Heading4
            color: GlobalValues.defaultTextColor
            wrapMode: Text.Wrap
            text: Tr.t("Statistiken konnten nicht geladen werden",
                       "Could not load statistics")
        }

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: tab.errorMessage !== "" ? tab.errorMessage : stats.lastError
        }
    }

    // Fits on one screen with bottom clearance above the firmware nav bar;
    // falls back to vertical scrolling only on unusually small screens/large fonts.
    Flickable {
        anchors.fill: parent
        anchors.bottomMargin: Global.dp(24)
        visible: !tab.hasError
        clip: true
        contentWidth: width
        contentHeight: overviewColumn.height + Global.dp(28)
        flickableDirection: Flickable.VerticalFlick
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentHeight > height

        Column {
            id: overviewColumn
            x: GlobalValues.defaultViewSideMargin
            y: Global.dp(12)
            width: parent.width - 2 * GlobalValues.defaultViewSideMargin
            spacing: Global.dp(14)

            // Current book with side arrows
            Item {
                id: bookSection
                width: parent.width
                height: bookRow.height
                visible: tab.book.ok === true

                // Left arrow
                StyledText {
                    visible: tab.books.length > 1
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    styledFont: FontStyles.Heading3
                    color: GlobalValues.defaultTextColor
                    opacity: tab.bookIdx > 0 ? 1.0 : 0.3
                    text: "‹"
                }

                MouseArea {
                    visible: tab.books.length > 1
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: parent.width / 3
                    enabled: tab.bookIdx > 0
                    onClicked: tab.bookIdx--
                }

                // Right arrow
                StyledText {
                    visible: tab.books.length > 1
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.right: parent.right
                    styledFont: FontStyles.Heading3
                    color: GlobalValues.defaultTextColor
                    opacity: tab.bookIdx < tab.books.length - 1 ? 1.0 : 0.3
                    text: "›"
                }

                MouseArea {
                    visible: tab.books.length > 1
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: parent.width / 3
                    enabled: tab.bookIdx < tab.books.length - 1
                    onClicked: tab.bookIdx++
                }

                Row {
                    id: bookRow
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width - (tab.books.length > 1 ? Global.dp(60) : 0)
                    spacing: Global.dp(20)

                    Image {
                        id: cover
                        readonly property string coverUrl: tab.book.coverUrl || ""
                        source: coverUrl !== ""
                                ? (stats.inverted
                                   ? "image://inverted-cover/" + encodeURIComponent(coverUrl)
                                   : coverUrl)
                                : ""
                        visible: coverUrl !== "" && status !== Image.Error
                        width: Global.dp(110)
                        height: Global.dp(165)
                        sourceSize: Qt.size(Math.ceil(width), Math.ceil(height))
                        fillMode: Image.PreserveAspectFit
                    }

                    Column {
                        width: parent.width
                               - (cover.visible ? cover.width + Global.dp(20) : 0)
                        spacing: Global.dp(5)

                        StyledText {
                            width: parent.width
                            styledFont: FontStyles.Heading4
                            color: GlobalValues.defaultTextColor
                            text: tab.book.title || ""
                            wrapMode: Text.Wrap
                            maximumLineCount: 2
                            elide: Text.ElideRight
                        }

                        StyledText {
                            width: parent.width
                            styledFont: FontStyles.BodyS
                            color: GlobalValues.defaultDisabledTextColor
                            text: tab.book.author || ""
                            elide: Text.ElideRight
                        }

                        Item { width: 1; height: Global.dp(2) }

                        StyledText {
                            styledFont: FontStyles.Body
                            color: GlobalValues.defaultTextColor
                            text: Tr.t("Fortschritt: ", "Progress: ")
                                  + Math.max(0, Math.min(100, tab.book.percent || 0)) + " %"
                        }

                        ProgressBar {
                            width: parent.width
                            height: Global.dp(10)
                            minValue: 0
                            maxValue: 100
                            value: {
                                var pct = Math.max(0, Math.min(100, tab.book.percent || 0));
                                return pct > 0 && width > 0
                                       ? Math.max(pct, maxValue * height / width)
                                       : 0;
                            }
                        }

                        StyledText {
                            width: parent.width
                            styledFont: FontStyles.BodyS
                            color: GlobalValues.defaultDisabledTextColor
                            elide: Text.ElideRight
                            text: (tab.book.priorSecs || 0) > 0
                                  ? Tr.t("Gelesen: ca. ", "Read: ~")
                                    + Tr.fmtHM((tab.book.bookSecs || 0)
                                               + (tab.book.priorSecs || 0))
                                  : Tr.t("Gelesen: ", "Read: ")
                                    + Tr.fmtHM(tab.book.bookSecs)
                        }

                        StyledText {
                            visible: (tab.book.priorSecs || 0) > 0
                            width: parent.width
                            styledFont: FontStyles.BodyXS
                            color: GlobalValues.defaultDisabledTextColor
                            elide: Text.ElideRight
                            text: (tab.book.bookSecs || 0) > 0
                                  ? Tr.fmtHM(tab.book.bookSecs)
                                    + Tr.t(" erfasst · ca. ", " tracked · ~")
                                    + Tr.fmtHM(tab.book.priorSecs)
                                    + Tr.t(" davor", " prior")
                                  : Tr.t("Geschätzt aus Lesetempo",
                                         "Estimated from reading speed")
                        }

                        StyledText {
                            visible: (tab.book.leftSecs || 0) > 0
                            width: parent.width
                            styledFont: FontStyles.BodyS
                            color: GlobalValues.defaultDisabledTextColor
                            elide: Text.ElideRight
                            text: Tr.t("Noch ca. ", "About ") + Tr.fmtHM(tab.book.leftSecs)
                        }
                    }
                }
            }

            // Page dots
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: tab.books.length > 1
                spacing: Global.dp(8)
                Repeater {
                    model: tab.books.length
                    Rectangle {
                        required property int index
                        width: Global.dp(8)
                        height: width
                        radius: width / 2
                        color: index === tab.bookIdx
                               ? GlobalValues.defaultTextColor
                               : "transparent"
                        border.width: index === tab.bookIdx ? 0 : Global.dp(1)
                        border.color: GlobalValues.defaultTextColor
                        MouseArea {
                            anchors.fill: parent
                            onClicked: tab.bookIdx = index
                        }
                    }
                }
            }

            StyledText {
                visible: tab.books.length === 0
                styledFont: FontStyles.Body
                color: GlobalValues.defaultDisabledTextColor
                text: Tr.t("Noch kein Buch geöffnet", "No book opened yet")
            }

            Rectangle {
                visible: tab.book.ok === true
                width: parent.width
                height: GlobalValues.defaultSolidSeparatorThickness
                color: GlobalValues.defaultBorderColor
            }

            // Kennzahlen-Kacheln
            Row {
                visible: tab.book.ok === true
                width: parent.width

                Repeater {
                    model: [
                        { v: Tr.fmtHM(tab.book.todaySecs || 0),
                          l: Tr.t("Dieses Buch heute", "This book today") },
                        { v: Math.round(tab.book.avgSessionMin || 0) + "",
                          l: Tr.t("Dieses Buch Ø Min/Session",
                                  "This book avg min/session") },
                        { v: (tab.book.pagesPerMin || 0) > 0
                             ? ((tab.book.pagesPerMin || 0) * 60).toFixed(0) : "—",
                          l: Tr.t("Dieses Buch Seiten pro Stunde",
                                  "This book pages per hour") }
                    ]

                    Column {
                        required property var modelData
                        width: parent.width / 3
                        spacing: Global.dp(4)

                        StyledText {
                            styledFont: FontStyles.Heading2
                            color: GlobalValues.defaultTextColor
                            text: modelData.v
                        }

                        StyledText {
                            width: parent.width - Global.dp(12)
                            styledFont: FontStyles.BodyS
                            color: GlobalValues.defaultDisabledTextColor
                            text: modelData.l
                            wrapMode: Text.Wrap
                        }
                    }
                }
            }

            Rectangle {
                width: parent.width
                height: GlobalValues.defaultSolidSeparatorThickness
                color: GlobalValues.defaultBorderColor
            }

            StyledText {
                styledFont: FontStyles.Caption1
                color: GlobalValues.defaultDisabledTextColor
                text: Tr.t("ALLE BÜCHER", "ALL BOOKS")
            }

            // Donut + figures in one row, caption below each
            Row {
                width: parent.width
                spacing: Global.dp(16)

                // Column 1: donut with caption below
                Column {
                    width: (parent.width - 2 * Global.dp(16)) / 3
                    spacing: Global.dp(6)

                    Item {
                        id: donut
                        width: Global.dp(96)
                        height: width

                        property real frac: Math.max(0, Math.min(1, Number(tab.ov.finishedFrac) || 0))

                        onFracChanged: donutCanvas.requestPaint()

                        Canvas {
                            id: donutCanvas
                            anchors.fill: parent
                            onPaint: {
                                var ctx = getContext("2d");
                                ctx.reset();
                                var cx = width / 2, cy = height / 2;
                                var r = width / 2 - Global.dp(6);
                                ctx.lineWidth = Global.dp(11);
                                /* light ring: defaultBorderColor is nearly
                                 * black on the grayscale panel */
                                ctx.strokeStyle = "#d8d8d8";
                                ctx.beginPath();
                                ctx.arc(cx, cy, r, 0, 2 * Math.PI);
                                ctx.stroke();
                                if (donut.frac > 0) {
                                    ctx.strokeStyle = GlobalValues.defaultTextColor;
                                    ctx.beginPath();
                                    ctx.arc(cx, cy, r, -Math.PI / 2,
                                            -Math.PI / 2 + donut.frac * 2 * Math.PI);
                                    ctx.stroke();
                                }
                            }
                        }

                        StyledText {
                            anchors.centerIn: parent
                            styledFont: FontStyles.BodyLBold
                            color: GlobalValues.defaultTextColor
                            text: Math.round(donut.frac * 100) + " %"
                        }
                    }

                    StyledText {
                        width: parent.width - Global.dp(8)
                        styledFont: FontStyles.BodyS
                        color: GlobalValues.defaultDisabledTextColor
                        text: Tr.t("deiner Bücher beendet", "of your books finished")
                        wrapMode: Text.Wrap
                    }
                }

                // Columns 2+3: number on top (at donut height), caption below
                Repeater {
                    model: [
                        { v: (tab.ov.booksFinished || 0) + "", l: Tr.t("Bücher beendet", "Books finished") },
                        { v: (tab.ov.totalHours || 0).toFixed(1) + Tr.t(" Std", " h"), l: Tr.t("Lesezeit gesamt", "Total reading time") }
                    ]

                    Column {
                        required property var modelData
                        width: (parent.width - 2 * Global.dp(16)) / 3
                        spacing: Global.dp(6)

                        Item {
                            width: parent.width
                            height: donut.height

                            StyledText {
                                anchors.verticalCenter: parent.verticalCenter
                                styledFont: FontStyles.Heading2
                                color: GlobalValues.defaultTextColor
                                text: modelData.v
                            }
                        }

                        StyledText {
                            width: parent.width - Global.dp(8)
                            styledFont: FontStyles.BodyS
                            color: GlobalValues.defaultDisabledTextColor
                            text: modelData.l
                            wrapMode: Text.Wrap
                        }
                    }
                }
            }
        }
    }
}
````

## File: test/test_stats_model.c
````c
#include "stats_model.h"
#include "stats_db.h"
#include "tracker.h"
#include "miniz.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static void sql(sqlite3 *db, const char *statement)
{
    char *error = NULL;
    if (sqlite3_exec(db, statement, NULL, NULL, &error) != SQLITE_OK) {
        fprintf(stderr, "%s\n%s\n", error ? error : "SQL failed", statement);
        exit(1);
    }
}

static bs_current_book only_reading_book(bs_context *context, bs_error *error)
{
    bs_reading_list list;
    assert(bs_load_reading_books(context, &list, error) == 0);
    assert(list.count == 1);
    bs_current_book book = list.books[0];
    bs_reading_list_free(&list);
    return book;
}

static void make_epub(const char *path)
{
    static const char container[] =
        "<container><rootfiles><rootfile full-path='OPS/content.opf'/>"
        "</rootfiles></container>";
    static const char opf[] =
        "<package><manifest><item id='cover' href='../images/cover.png'"
        " media-type='image/png' properties='cover-image'/></manifest></package>";
    static const unsigned char png[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,
        0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,
        0x08,0x06,0x00,0x00,0x00,0x1f,0x15,0xc4,0x89,0x00,0x00,0x00,
        0x0d,0x49,0x44,0x41,0x54,0x08,0xd7,0x63,0xf8,0xcf,0xc0,0xf0,
        0x1f,0x00,0x05,0x00,0x01,0xff,0x89,0x99,0x3d,0x1d,0x00,0x00,
        0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82
    };
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    assert(mz_zip_writer_init_file(&zip, path, 0));
    assert(mz_zip_writer_add_mem(&zip, "META-INF/container.xml", container,
                                 sizeof(container) - 1, MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "OPS/content.opf", opf,
                                 sizeof(opf) - 1, MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "images/cover.png", png, sizeof(png),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_finalize_archive(&zip));
    assert(mz_zip_writer_end(&zip));
}

static void make_fb2(const char *path)
{
    static const char fb2[] =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<FictionBook xmlns=\"http://www.gribuser.ru/xml/fictionbook/2.0\""
        " xmlns:l=\"http://www.w3.org/1999/xlink\">\n"
        "<description><title-info><coverpage>"
        "<image l:href=\"#cover.png\"/>"
        "</coverpage></title-info></description>\n"
        "<binary id=\"cover.png\" content-type=\"image/png\">"
        "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVQI12P4"
        "z8DwHwAFAAH/iZk9HQAAAABJRU5ErkJggg=="
        "</binary>\n"
        "</FictionBook>\n";
    FILE *f = fopen(path, "wb");
    assert(f);
    assert(fwrite(fb2, 1, sizeof(fb2) - 1, f) == sizeof(fb2) - 1);
    assert(fclose(f) == 0);
}

static void make_cbz(const char *path)
{
    static const char metadata[] = "<ComicInfo/>";
    static const unsigned char png[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,
        0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,
        0x08,0x06,0x00,0x00,0x00,0x1f,0x15,0xc4,0x89,0x00,0x00,0x00,
        0x0d,0x49,0x44,0x41,0x54,0x08,0xd7,0x63,0xf8,0xcf,0xc0,0xf0,
        0x1f,0x00,0x05,0x00,0x01,0xff,0x89,0x99,0x3d,0x1d,0x00,0x00,
        0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82
    };
    static const unsigned char jpg[] = {0xff, 0xd8, 0xff, 0xd9};
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    assert(mz_zip_writer_init_file(&zip, path, 0));
    assert(mz_zip_writer_add_mem(&zip, "ComicInfo.xml", metadata,
                                 sizeof(metadata) - 1, MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "002.jpg", jpg, sizeof(jpg),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "001.png", png, sizeof(png),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_finalize_archive(&zip));
    assert(mz_zip_writer_end(&zip));
}

static void make_epub_percent(const char *path)
{
    static const char container[] =
        "<container><rootfiles><rootfile full-path='OPS/content.opf'/>"
        "</rootfiles></container>";
    static const char opf[] =
        "<package><metadata>"
        "<!-- <meta name='cover' content='wrong'/> -->"
        "</metadata><manifest>"
        "<item id='cover' alt='desc href=\"wrong.png\"'"
        " properties='svg cover-image' href='../images/my%20cover.png'"
        " media-type='image/png'/>"
        "</manifest></package>";
    static const unsigned char png[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,
        0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,
        0x08,0x06,0x00,0x00,0x00,0x1f,0x15,0xc4,0x89,0x00,0x00,0x00,
        0x0d,0x49,0x44,0x41,0x54,0x08,0xd7,0x63,0xf8,0xcf,0xc0,0xf0,
        0x1f,0x00,0x05,0x00,0x01,0xff,0x89,0x99,0x3d,0x1d,0x00,0x00,
        0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82
    };
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    assert(mz_zip_writer_init_file(&zip, path, 0));
    assert(mz_zip_writer_add_mem(&zip, "META-INF/container.xml", container,
                                 sizeof(container) - 1, MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "OPS/content.opf", opf,
                                 sizeof(opf) - 1, MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "images/my cover.png", png, sizeof(png),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_finalize_archive(&zip));
    assert(mz_zip_writer_end(&zip));
}

static void make_cbz_macosx(const char *path)
{
    static const unsigned char junk[] = {0x00, 0x05, 0x16, 0x07};
    static const unsigned char png[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,
        0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,
        0x08,0x06,0x00,0x00,0x00,0x1f,0x15,0xc4,0x89,0x00,0x00,0x00,
        0x0d,0x49,0x44,0x41,0x54,0x08,0xd7,0x63,0xf8,0xcf,0xc0,0xf0,
        0x1f,0x00,0x05,0x00,0x01,0xff,0x89,0x99,0x3d,0x1d,0x00,0x00,
        0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82
    };
    static const unsigned char jpg[] = {0xff, 0xd8, 0xff, 0xd9};
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    assert(mz_zip_writer_init_file(&zip, path, 0));
    assert(mz_zip_writer_add_mem(&zip, "__MACOSX/._001.jpg", junk, sizeof(junk),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "._000.png", junk, sizeof(junk),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "002.jpg", jpg, sizeof(jpg),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_add_mem(&zip, "001.png", png, sizeof(png),
                                 MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_finalize_archive(&zip));
    assert(mz_zip_writer_end(&zip));
}

static void make_fb2_gz(const char *path)
{
    static const char fb2[] =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<FictionBook xmlns=\"http://www.gribuser.ru/xml/fictionbook/2.0\""
        " xmlns:xl=\"http://www.w3.org/1999/xlink\">\n"
        "<description><title-info><coverpage>"
        "<!-- <image xl:href=\"#wrong.png\"/> -->"
        "<image xl:href=\"#cover.png\"/>"
        "</coverpage></title-info></description>\n"
        "<binary id=\"cover.png\" content-type=\"IMAGE/PNG\">"
        "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVQI12P4"
        "z8DwHwAFAAH/iZk9HQAAAABJRU5ErkJggg=="
        "</binary>\n"
        "</FictionBook>\n";
    size_t fb2_len = sizeof(fb2) - 1;
    size_t comp_len = 0;
    void *comp = tdefl_compress_mem_to_heap(fb2, fb2_len, &comp_len,
                                            TDEFL_DEFAULT_MAX_PROBES);
    assert(comp != NULL && comp_len > 0);
    unsigned char hdr[10] = {0x1f, 0x8b, 8, 0x08, 0, 0, 0, 0, 0, 3};
    static const char fname[] = "book.fb2";
    mz_uint32 crc = (mz_uint32)mz_crc32(MZ_CRC32_INIT,
                                        (const unsigned char *)fb2, fb2_len);
    mz_uint32 isize = (mz_uint32)fb2_len;
    unsigned char trailer[8] = {
        (unsigned char)(crc & 0xffu),
        (unsigned char)((crc >> 8) & 0xffu),
        (unsigned char)((crc >> 16) & 0xffu),
        (unsigned char)((crc >> 24) & 0xffu),
        (unsigned char)(isize & 0xffu),
        (unsigned char)((isize >> 8) & 0xffu),
        (unsigned char)((isize >> 16) & 0xffu),
        (unsigned char)((isize >> 24) & 0xffu)
    };
    FILE *f = fopen(path, "wb");
    assert(f);
    assert(fwrite(hdr, 1, sizeof(hdr), f) == sizeof(hdr));
    assert(fwrite(fname, 1, sizeof(fname), f) == sizeof(fname));
    assert(fwrite(comp, 1, comp_len, f) == comp_len);
    assert(fwrite(trailer, 1, sizeof(trailer), f) == sizeof(trailer));
    assert(fclose(f) == 0);
    mz_free(comp);
}

static void make_fb2_zip(const char *path)
{
    static const char fb2[] =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<FictionBook><description><title-info><coverpage>"
        "<image href=\"#cover.png\"/>"
        "</coverpage></title-info></description>\n"
        "<binary id=\"cover.png\" content-type=\"image/png\">"
        "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVQI12P4"
        "z8DwHwAFAAH/iZk9HQAAAABJRU5ErkJggg=="
        "</binary></FictionBook>\n";
    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    assert(mz_zip_writer_init_file(&zip, path, 0));
    assert(mz_zip_writer_add_mem(&zip, "nested/story.fb2", fb2,
                                 sizeof(fb2) - 1, MZ_DEFAULT_COMPRESSION));
    assert(mz_zip_writer_finalize_archive(&zip));
    assert(mz_zip_writer_end(&zip));
}

int main(void)
{
    char explorer_path[128];
    char stats_path[128];
    char epub_path[128];
    char epub_name[64];
    char fb2_path[128];
    char fb2_name[64];
    char cbz_path[128];
    char cbz_name[64];
    char epub_pct_path[128];
    char epub_pct_name[64];
    char cbz_mac_path[128];
    char cbz_mac_name[64];
    char fb2_gz_path[128];
    char fb2_gz_name[64];
    char fb2_zip_path[128];
    char fb2_zip_name[64];
    char streak_stats_path[128];
    snprintf(explorer_path, sizeof(explorer_path), "/tmp/bs_model_%ld_explorer.db",
             (long)getpid());
    snprintf(stats_path, sizeof(stats_path), "/tmp/bs_model_%ld_stats.db",
             (long)getpid());
    snprintf(streak_stats_path, sizeof(streak_stats_path),
             "/tmp/bs_model_%ld_streak.db", (long)getpid());
    snprintf(epub_name, sizeof(epub_name), "bs_model_%ld.epub", (long)getpid());
    snprintf(epub_path, sizeof(epub_path), "/tmp/%s", epub_name);
    snprintf(fb2_name, sizeof(fb2_name), "bs_model_%ld.fb2", (long)getpid());
    snprintf(fb2_path, sizeof(fb2_path), "/tmp/%s", fb2_name);
    snprintf(cbz_name, sizeof(cbz_name), "bs_model_%ld.cbz", (long)getpid());
    snprintf(cbz_path, sizeof(cbz_path), "/tmp/%s", cbz_name);
    snprintf(epub_pct_name, sizeof(epub_pct_name), "bs_model_%ld_pct.epub",
             (long)getpid());
    snprintf(epub_pct_path, sizeof(epub_pct_path), "/tmp/%s", epub_pct_name);
    snprintf(cbz_mac_name, sizeof(cbz_mac_name), "bs_model_%ld_mac.cbz",
             (long)getpid());
    snprintf(cbz_mac_path, sizeof(cbz_mac_path), "/tmp/%s", cbz_mac_name);
    snprintf(fb2_gz_name, sizeof(fb2_gz_name), "bs_model_%ld.FB2.GZ",
             (long)getpid());
    snprintf(fb2_gz_path, sizeof(fb2_gz_path), "/tmp/%s", fb2_gz_name);
    snprintf(fb2_zip_name, sizeof(fb2_zip_name), "bs_model_%ld.fb2.zip",
             (long)getpid());
    snprintf(fb2_zip_path, sizeof(fb2_zip_path), "/tmp/%s", fb2_zip_name);
    unlink(explorer_path);
    unlink(stats_path);
    unlink(streak_stats_path);
    unlink(epub_path);
    unlink(fb2_path);
    unlink(cbz_path);
    unlink(epub_pct_path);
    unlink(cbz_mac_path);
    unlink(fb2_gz_path);
    unlink(fb2_zip_path);
    unlink("/tmp/bs_model_cache/covers/aa.png");
    unlink("/tmp/bs_model_cache/covers/dd.png");
    unlink("/tmp/bs_model_cache/covers/ee.png");
    unlink("/tmp/bs_model_cache/covers/ee.jpg");
    unlink("/tmp/bs_model_cache/covers/f1.png");
    unlink("/tmp/bs_model_cache/covers/f2.png");
    unlink("/tmp/bs_model_cache/covers/f3.png");
    unlink("/tmp/bs_model_cache/covers/f4.png");
    rmdir("/tmp/bs_model_cache/covers");
    unlink("/tmp/bs_model_cache/cbz-cover-fix");
    rmdir("/tmp/bs_model_cache");
    unlink("/tmp/bs_model_firmware_covers/1bb.png");
    rmdir("/tmp/bs_model_firmware_covers");
    assert(mkdir("/tmp/bs_model_cache", 0700) == 0);
    assert(mkdir("/tmp/bs_model_cache/covers", 0700) == 0);
    assert(mkdir("/tmp/bs_model_firmware_covers", 0700) == 0);
    setenv("TZ", "UTC", 1);
    tzset();

    sqlite3 *explorer = NULL;
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    sql(explorer,
        "CREATE TABLE books_impl(id INTEGER PRIMARY KEY,title TEXT,author TEXT);"
        "CREATE TABLE folders(id INTEGER PRIMARY KEY,name TEXT);"
        "CREATE TABLE files(book_id INTEGER,storageid INTEGER,fast_hash BLOB,"
        " folder_id INTEGER,filename TEXT,modification_time INTEGER);"
        "CREATE TABLE books_settings(bookid INTEGER,profileid INTEGER,position TEXT,"
        " position_ts INTEGER,cpage INTEGER,npage INTEGER,opentime INTEGER,"
        " completed INTEGER,completed_ts INTEGER);"
        "INSERT INTO folders VALUES(1,'/missing');"
        "INSERT INTO books_impl VALUES(1,'Alpha','Ada'),(2,'Beta','Bea'),"
        " (3,'Gamma','Gina');"
        "INSERT INTO files VALUES(1,1,x'aa',1,'alpha.epub',2),"
        " (2,1,x'bb',1,'beta.epub',2),"
        " (2,1,x'cc',1,'beta-old.epub',1),"
        " (3,1,x'dd',1,'gamma.fb2',3);"
        "INSERT INTO books_settings VALUES"
        " (1,1,'p',1700000060,25,100,1700000000,0,0),"
        " (2,1,'p',0,100,100,0,1,strftime('%s','2024-02-29 18:00:00')),"
        " (3,1,'p',1699999900,200,200,1699999800,1,strftime('%s','2024-01-15 10:00:00'));"
    );
    char update[2048];
    int un = snprintf(update, sizeof(update),
             "UPDATE folders SET name='/tmp';UPDATE files SET filename='%s'"
             " WHERE book_id=1;UPDATE files SET filename='%s'"
             " WHERE book_id=3;INSERT INTO files VALUES"
             " (99,1,x'ee',1,'%s',1)", epub_name, fb2_name, cbz_name);
    assert(un > 0 && (size_t)un < sizeof(update));
    sql(explorer, update);
    sqlite3_close(explorer);
    make_epub(epub_path);
    make_fb2(fb2_path);
    make_cbz(cbz_path);
    FILE *firmware_cover = fopen("/tmp/bs_model_firmware_covers/1bb.png", "wb");
    assert(firmware_cover);
    assert(fputs("cover", firmware_cover) >= 0);
    assert(fclose(firmware_cover) == 0);
    FILE *stale_cbz_cover = fopen("/tmp/bs_model_cache/covers/ee.jpg", "wb");
    assert(stale_cbz_cover);
    assert(fputs("stale", stale_cbz_cover) >= 0);
    assert(fclose(stale_cbz_cover) == 0);

    tracker setup;
    assert(tracker_init(&setup, stats_path, explorer_path) == 0);
    sql(setup.stats,
        "INSERT OR REPLACE INTO books"
        " (book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
        " VALUES(1,'Alpha','Ada','1aa',25,100,0,0,0),"
        " (2,'Beta','Bea','1bb',100,100,1,"
        "  strftime('%s','2024-02-29 18:00:00'),0),"
        " (3,'Gamma','Gina','1dd',200,200,1,"
        "  strftime('%s','2024-01-15 10:00:00'),0);"
        "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,pages_start,"
        " pages_end,recovered) VALUES"
        " (1,strftime('%s','2024-02-28 11:50:00'),strftime('%s','2024-02-28 12:00:00'),"
        " 600,10,20,0),"
        " (2,strftime('%s','2024-02-29 17:58:00'),strftime('%s','2024-02-29 18:00:00'),"
        " 120,98,100,0);"
    );
    tracker_close(&setup);

    bs_error error;
    bs_context *context = NULL;
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    sql(explorer, "BEGIN EXCLUSIVE");
    assert(bs_context_open(&context, stats_path, explorer_path, &error) == 0);
    assert(access("/tmp/bs_model_cache/covers/ee.jpg", F_OK) == 0);
    assert(access("/tmp/bs_model_cache/cbz-cover-fix", F_OK) != 0);
    bs_context_close(context);
    sql(explorer, "ROLLBACK");
    sqlite3_close(explorer);

    context = NULL;
    assert(bs_context_open(&context, stats_path, explorer_path, &error) == 0);
    assert(access("/tmp/bs_model_cache/covers/ee.jpg", F_OK) != 0);
    assert(access("/tmp/bs_model_cache/cbz-cover-fix", F_OK) == 0);

    bs_overall overall;
    assert(bs_load_overall(context, &overall, &error) == 0);
    assert(overall.books_total == 3 && overall.books_finished == 2);

    bs_current_book current = only_reading_book(context, &error);
    assert(current.ok && current.percent == 25);
    assert(strcmp(current.title, "Alpha") == 0);
    assert(strcmp(current.author, "Ada") == 0);
    /* Alpha is at cpage=25/100 with 10 tracked pages (10->20 in 600s = 1 p/min):
     * 24 completed pages - 10 tracked = 14 untracked pages -> 840s prior. */
    assert(current.book_seconds == 600);
    assert(current.prior_seconds == 840);
    /* Book tracked from page 1 has no untracked prior time. */
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    sql(explorer, "UPDATE books_settings SET cpage=11 WHERE bookid=1");
    sqlite3_close(explorer);
    current = only_reading_book(context, &error);
    assert(current.prior_seconds == 0);
    /* Restore cpage=25 for remaining checks. */
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    sql(explorer, "UPDATE books_settings SET cpage=25 WHERE bookid=1");
    sqlite3_close(explorer);
    current = only_reading_book(context, &error);
    /* Our own cache is keyed by the hash alone, without the storage id: the
     * same book is indexed once per storage, so a key carrying it would give
     * one book two names and orphan the cached image whenever the row order
     * flips. The firmware's own cache below keeps the storage id, because the
     * firmware picks that name. */
    assert(strcmp(current.cover_path, "/tmp/bs_model_cache/covers/aa.png") == 0);
    assert(strstr(current.cover_path, "/1aa.png") == NULL);
    assert(access(current.cover_path, R_OK) == 0);

    /* CBZ metadata is not a page; use the first image in archive order. */
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    snprintf(update, sizeof(update),
             "UPDATE files SET fast_hash=x'ee',filename='%s' WHERE book_id=1",
             cbz_name);
    sql(explorer, update);
    sqlite3_close(explorer);
    current = only_reading_book(context, &error);
    assert(strcmp(current.cover_path, "/tmp/bs_model_cache/covers/ee.png") == 0);
    assert(access(current.cover_path, R_OK) == 0);
    FILE *broken_cbz = fopen(cbz_path, "wb");
    assert(broken_cbz);
    assert(fputs("not a zip", broken_cbz) >= 0);
    assert(fclose(broken_cbz) == 0);
    current = only_reading_book(context, &error);
    assert(strcmp(current.cover_path, "/tmp/bs_model_cache/covers/ee.png") == 0);
    assert(unlink(current.cover_path) == 0);
    current = only_reading_book(context, &error);
    assert(current.cover_path[0] == '\0');

    bs_year year;
    assert(bs_load_year(context, 2024, &year, &error) == 0);
    assert(year.days == 366 && year.start_weekday == 0);
    assert(year.days_read == 3 && year.best_streak == 2);
    assert(strcmp(year.best_streak_start, "2024-02-28") == 0);
    /* Raw 720 s plus Beta's completed-book estimate: 2 tracked pages in
     * 120 s (1 page/min), 98 untracked pages -> 5880 prior seconds. */
    assert(year.year_seconds == 6600);
    assert(year.books_finished == 2);
    assert(year.longest_streak == 2);
    assert(strcmp(year.longest_streak_start, "2024-02-28") == 0);

    /* A completed book spanning years allocates its prior estimate by the
     * recorded seconds in each local calendar year. Adding an equal 120 s
     * session in 2023 keeps 1 page/min: recorded 240 s, prior 5760 s. */
    {
        sqlite3 *stdb = NULL;
        assert(sqlite3_open(stats_path, &stdb) == SQLITE_OK);
        sql(stdb,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,"
            " pages_start,pages_end,recovered) VALUES"
            " (2,strftime('%s','2023-12-31 10:00:00'),"
            " strftime('%s','2023-12-31 10:02:00'),120,96,98,0)");
        sqlite3_close(stdb);
        assert(bs_load_year(context, 2024, &year, &error) == 0);
        assert(year.year_seconds == 3600);
        assert(bs_load_year(context, 2023, &year, &error) == 0);
        assert(year.year_seconds == 3000);
        assert(sqlite3_open(stats_path, &stdb) == SQLITE_OK);
        sql(stdb, "DELETE FROM sessions WHERE start_time < "
                  "strftime('%s','2024-01-01 00:00:00')");
        sqlite3_close(stdb);
        assert(bs_load_year(context, 2024, &year, &error) == 0);
        assert(year.year_seconds == 6600);
    }

    /* Cross-year streak (2023-12-30..2024-01-02 = 4 days) & same-day session
     * deduplication: longest_streak spans full history while year metrics stay
     * scoped to the requested calendar year. */
    {
        sqlite3 *stdb = NULL;
        assert(sqlite3_open(stats_path, &stdb) == SQLITE_OK);
        sql(stdb,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,recovered) VALUES"
            " (1,strftime('%s','2023-12-30 10:00:00'),strftime('%s','2023-12-30 10:10:00'),600,0),"
            " (1,strftime('%s','2023-12-30 18:00:00'),strftime('%s','2023-12-30 18:05:00'),300,0),"
            " (1,strftime('%s','2023-12-31 10:00:00'),strftime('%s','2023-12-31 10:10:00'),600,0),"
            " (1,strftime('%s','2024-01-01 10:00:00'),strftime('%s','2024-01-01 10:10:00'),600,0),"
            " (1,strftime('%s','2024-01-02 10:00:00'),strftime('%s','2024-01-02 10:10:00'),600,0)");
        sqlite3_close(stdb);

        assert(bs_load_year(context, 2024, &year, &error) == 0);
        assert(year.days_read == 5);
        /* Raw 1920 s plus the same 5880 s Beta estimate. */
        assert(year.year_seconds == 7800);
        assert(year.books_finished == 2);
        assert(year.longest_streak == 4);
        assert(strcmp(year.longest_streak_start, "2023-12-30") == 0);

        /* Clean up extra sessions so later assertions see original fixtures. */
        assert(sqlite3_open(stats_path, &stdb) == SQLITE_OK);
        sql(stdb, "DELETE FROM sessions WHERE start_time < strftime('%s','2024-02-01 00:00:00')");
        sqlite3_close(stdb);
    }

    bs_month month;
    assert(bs_load_month(context, 2024, 2, &month, &error) == 0);
    assert(month.days == 29 && month.first_weekday == 3);
    assert(month.day[27].seconds == 600 && month.day[27].book_count == 1);
    assert(month.day[28].seconds == 120 && month.day[28].book_count == 1);
    bs_month_free(&month);

    bs_reading_list done;
    assert(bs_load_completed_books(context, &done, &error) == 0);
    assert(done.count == 2);
    /* Completed shelf orders newest completion first: Beta (Feb 29), Gamma (Jan 15). */
    assert(strcmp(done.books[0].title, "Beta") == 0);
    assert(strcmp(done.books[0].cover_path,
                  "/tmp/bs_model_firmware_covers/1bb.png") == 0);
    assert(strcmp(done.books[1].title, "Gamma") == 0);
    /* FB2 cover was extracted via base64 decode */
    assert(access("/tmp/bs_model_cache/covers/dd.png", R_OK) == 0);
    assert(strcmp(done.books[1].cover_path,
                  "/tmp/bs_model_cache/covers/dd.png") == 0);
    bs_reading_list_free(&done);

    /* Returning a loan can remove every firmware row for it. Exact completion
     * dates, calendar sessions and remembered covers must survive locally. */
    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    sql(explorer,
        "DELETE FROM files WHERE book_id IN (2,3);"
        "DELETE FROM books_settings WHERE bookid IN (2,3);"
        "DELETE FROM books_impl WHERE id IN (2,3)");
    sqlite3_close(explorer);

    assert(bs_load_overall(context, &overall, &error) == 0);
    assert(overall.books_finished == 2);
    assert(bs_load_year(context, 2024, &year, &error) == 0);
    assert(year.heat[14] == 2 && year.heat[59] == 2);
    assert(bs_load_month(context, 2024, 2, &month, &error) == 0);
    assert(month.day[28].book_count == 1);
    assert(strcmp(month.day[28].books[0].title, "Beta") == 0);
    assert(strcmp(month.day[28].books[0].cover_path,
                  "/tmp/bs_model_firmware_covers/1bb.png") == 0);
    bs_month_free(&month);
    assert(bs_load_completed_books(context, &done, &error) == 0);
    assert(done.count == 2);
    assert(strcmp(done.books[0].title, "Beta") == 0);
    assert(strcmp(done.books[0].cover_path,
                  "/tmp/bs_model_firmware_covers/1bb.png") == 0);
    assert(strcmp(done.books[1].title, "Gamma") == 0);
    assert(strcmp(done.books[1].cover_path,
                  "/tmp/bs_model_cache/covers/dd.png") == 0);
    bs_reading_list_free(&done);

    /* WP-05 regressions: .fb2.gz, .fb2.zip, EPUB %20 href + XML comments,
     * CBZ __MACOSX/._ skip, NULL filename, percent clamp, books_settings dedup,
     * same_book() non-collision ("Dune" vs "Dune Messiah"), unread desync,
     * multi-book 40s+40s Calendar day, multi-digit storageid & safe_cache_key,
     * bs_load_year() graceful degradation, and future-date / >366d streak. */
    make_fb2_gz(fb2_gz_path);
    make_fb2_zip(fb2_zip_path);
    make_epub_percent(epub_pct_path);
    make_cbz_macosx(cbz_mac_path);

    assert(sqlite3_open(explorer_path, &explorer) == SQLITE_OK);
    un = snprintf(update, sizeof(update),
             "INSERT INTO books_impl VALUES"
             " (10,'GzBook','Author'),(11,'ZipBook','Author'),"
             " (12,'PctBook','Author'),(13,'MacCbz','Author'),"
             " (14,'NullFile','Author'),(15,'PdfBook','Author'),"
             " (20,'Dune','Frank Herbert'),(21,'Dune Messiah','Frank Herbert'),"
             " (50,'UnmarkedUnread','Author');"
             "INSERT INTO files VALUES"
             " (10,1,x'f1',1,'%s',10),(11,1,x'f2',1,'%s',10),"
             " (12,1,x'f3',1,'%s',10),(13,1,x'f4',1,'%s',10),"
             " (14,1,x'f5',1,NULL,10),(15,1,x'f6',1,'manual.pdf',10),"
             " (20,1,x'a1',1,'dune.epub',10),(21,1,x'a2',1,'dune2.epub',10),"
             " (50,1,x'a3',1,'unread.epub',10);",
             fb2_gz_name, fb2_zip_name, epub_pct_name, cbz_mac_name);
    assert(un > 0 && (size_t)un < sizeof(update));
    sql(explorer, update);
    sql(explorer,
        "INSERT INTO books_settings VALUES"
        " (10,1,'p',1710000100,150,100,1710000010,0,0),"
        " (10,2,'p',1710000100,10,100,1710000010,0,0),"
        " (11,1,'p',1710000100,-5,100,1710000009,0,0),"
        " (12,1,'p',1710000100,50,100,1710000008,0,0),"
        " (13,1,'p',1710000100,50,100,1710000007,0,0),"
        " (14,1,'p',1710000100,10,100,1710000006,0,0),"
        " (15,1,'p',1710000100,10,100,1710000005,0,0),"
        " (20,1,'p',0,100,100,0,1,strftime('%s','2025-03-10 12:00:00')),"
        " (21,1,'p',0,100,100,0,1,strftime('%s','2025-03-11 12:00:00')),"
        " (50,1,'p',0,10,100,0,0,0);");
    sqlite3_close(explorer);

    /* Reading list: deduped books_settings (id 10 once with profile 1 cpage=150),
     * percent clamped to [0, 100], .fb2.gz / .fb2.zip / %20 EPUB / __MACOSX CBZ
     * extracted cleanly, NULL filename & .pdf do not crash or mis-extract. */
    bs_reading_list reading;
    assert(bs_load_reading_books(context, &reading, &error) == 0);
    assert(reading.count == 7); /* ids 10,11,12,13,14,15 + original id 1 */
    assert(strcmp(reading.books[0].title, "GzBook") == 0);
    assert(reading.books[0].percent == 100);
    assert(reading.books[0].left_seconds == 0);
    assert(strcmp(reading.books[0].cover_path,
                  "/tmp/bs_model_cache/covers/f1.png") == 0);
    assert(access("/tmp/bs_model_cache/covers/f1.png", R_OK) == 0);
    assert(strcmp(reading.books[1].title, "ZipBook") == 0);
    assert(reading.books[1].percent == 0);
    assert(strcmp(reading.books[1].cover_path,
                  "/tmp/bs_model_cache/covers/f2.png") == 0);
    assert(strcmp(reading.books[2].title, "PctBook") == 0);
    assert(strcmp(reading.books[2].cover_path,
                  "/tmp/bs_model_cache/covers/f3.png") == 0);
    assert(strcmp(reading.books[3].title, "MacCbz") == 0);
    assert(strcmp(reading.books[3].cover_path,
                  "/tmp/bs_model_cache/covers/f4.png") == 0);
    assert(strcmp(reading.books[4].title, "NullFile") == 0);
    assert(reading.books[4].cover_path[0] == '\0');
    assert(strcmp(reading.books[5].title, "PdfBook") == 0);
    assert(reading.books[5].cover_path[0] == '\0');
    bs_reading_list_free(&reading);

    /* Unread desync + same_book() non-collision ("Dune" vs "Dune Messiah")
     * + multi-digit storageid cover & tainted cover key rejection. */
    {
        sqlite3 *stdb = NULL;
        assert(sqlite3_open(stats_path, &stdb) == SQLITE_OK);
        sql(stdb,
            "INSERT OR REPLACE INTO books"
            " (book_id,title,author,cover,cpage,npage,completed,completed_ts,last_seen)"
            " VALUES"
            " (10,'GzBook','Author','',100,100,0,0,0),"
            " (11,'ZipBook','Author','',100,100,0,0,0),"
            " (50,'UnmarkedUnread','Author','',100,100,1,"
            "  strftime('%s','2025-03-12 12:00:00'),0),"
            " (60,'MultiDigitStorage','Author','12dd',100,100,1,"
            "  strftime('%s','2025-04-01 12:00:00'),0),"
            " (61,'BadKeyBook','Author','../evil',100,100,1,"
            "  strftime('%s','2025-04-02 12:00:00'),0);"
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,recovered)"
            " VALUES"
            " (10,strftime('%s','2024-02-10 10:00:00'),strftime('%s','2024-02-10 10:00:40'),40,0),"
            " (11,strftime('%s','2024-02-10 11:00:00'),strftime('%s','2024-02-10 11:00:40'),40,0),"
            " (10,strftime('%s','2024-02-11 10:00:00'),strftime('%s','2024-02-11 10:00:20'),20,0),"
            " (11,strftime('%s','2024-02-11 11:00:00'),strftime('%s','2024-02-11 11:00:20'),20,0);");
        sqlite3_close(stdb);
    }
    assert(bs_load_completed_books(context, &done, &error) == 0);
    /* 6 completed books total (newest first): BadKeyBook, MultiDigitStorage,
     * Dune Messiah, Dune, Beta, Gamma. UnmarkedUnread must be excluded! */
    assert(done.count == 6);
    assert(strcmp(done.books[0].title, "BadKeyBook") == 0);
    assert(done.books[0].cover_path[0] == '\0');
    assert(strcmp(done.books[1].title, "MultiDigitStorage") == 0);
    assert(strcmp(done.books[1].cover_path,
                  "/tmp/bs_model_cache/covers/dd.png") == 0);
    assert(strcmp(done.books[2].title, "Dune Messiah") == 0);
    assert(strcmp(done.books[3].title, "Dune") == 0);
    bs_reading_list_free(&done);

    /* Calendar multi-book 40s + 40s = 80s day qualifies; 20s + 20s = 40s does not. */
    assert(bs_load_month(context, 2024, 2, &month, &error) == 0);
    assert(month.day[9].seconds == 80 && month.day[9].book_count == 2);
    assert(month.day[10].seconds == 0 && month.day[10].book_count == 0);
    bs_month_free(&month);

    /* bs_load_year() degrades gracefully when explorer-3.db is unavailable. */
    {
        bs_context *local_ctx = NULL;
        assert(bs_context_open(&local_ctx, stats_path,
                               "/tmp/bs_model_nonexistent_explorer.db",
                               &error) == 0);
        assert(bs_load_year(local_ctx, 2024, &year, &error) == 0);
        assert(year.books_finished == 2);
        assert(year.heat[40] == 1); /* 2024-02-10 (day 41): 40s + 40s >= 60s */
        assert(year.heat[41] == 0); /* 2024-02-11 (day 42): 20s + 20s < 60s */
        bs_context_close(local_ctx);
    }

    /* AUD-025 / AUD-304: future-dated and recovered=1 sessions must not break
     * current streak or inflate Streak/Calendar/Overview totals, and streaks
     * longer than 366 days must not be truncated by LIMIT 366. */
    {
        tracker st_tr;
        assert(tracker_init(&st_tr, streak_stats_path, explorer_path) == 0);
        sql(st_tr.stats,
            "INSERT INTO sessions(book_id,start_time,end_time,active_seconds,recovered)"
            " VALUES"
            " (1,strftime('%s','now'),strftime('%s','now'),120,0),"
            " (1,strftime('%s','now','-1 days'),strftime('%s','now','-1 days'),120,0),"
            " (1,strftime('%s','now','+5 days'),strftime('%s','now','+5 days'),300,0),"
            " (1,strftime('%s','now','-60 seconds'),strftime('%s','now','-30 seconds'),900,1);");
        overall_stats os;
        assert(stats_overall(st_tr.stats, &os) == 0);
        assert(os.streak_days == 2);
        assert(os.today_secs == 120);
        assert(os.total_hours > 0.066 && os.total_hours < 0.067); /* 240 s only */

        bs_context *st_ctx = NULL;
        assert(bs_context_open(&st_ctx, streak_stats_path,
                               "/tmp/bs_model_nonexistent_explorer.db",
                               &error) == 0);
        time_t now_t = time(NULL);
        struct tm now_tm;
        assert(localtime_r(&now_t, &now_tm) != NULL);
        int cur_y = now_tm.tm_year + 1900;
        int cur_m = now_tm.tm_mon + 1;
        bs_year cur_yr;
        assert(bs_load_year(st_ctx, cur_y, &cur_yr, &error) == 0);
        /* Neither the +5 days (300 s) nor recovered=1 (900 s) rows may inflate
         * year_seconds or month_seconds. Yesterday could cross a month/year
         * boundary, so valid measured seconds in cur_y are 120 or 240. */
        assert(cur_yr.year_seconds == 120 || cur_yr.year_seconds == 240);
        assert(cur_yr.month_seconds == 120 || cur_yr.month_seconds == 240);
        bs_month cur_mon;
        assert(bs_load_month(st_ctx, cur_y, cur_m, &cur_mon, &error) == 0);
        int64_t mon_sum = 0;
        for (int d = 0; d < cur_mon.days; ++d)
            mon_sum += cur_mon.day[d].seconds;
        assert(mon_sum == cur_yr.month_seconds);
        bs_month_free(&cur_mon);
        bs_context_close(st_ctx);

        sql(st_tr.stats, "DELETE FROM sessions");
        sql(st_tr.stats,
            "WITH RECURSIVE d(n) AS (SELECT 0 UNION ALL SELECT n+1 FROM d WHERE n<369)"
            " INSERT INTO sessions(book_id,start_time,end_time,active_seconds,recovered)"
            " SELECT 1, strftime('%s','now','-'||n||' days'),"
            "           strftime('%s','now','-'||n||' days'), 120, 0 FROM d;");
        assert(stats_overall(st_tr.stats, &os) == 0);
        assert(os.streak_days == 370);
        tracker_close(&st_tr);
    }

    bs_context_close(context);
    unlink("/tmp/bs_model_cache/covers/aa.png");
    unlink("/tmp/bs_model_cache/covers/dd.png");
    unlink("/tmp/bs_model_cache/covers/ee.png");
    unlink("/tmp/bs_model_cache/covers/ee.jpg");
    unlink("/tmp/bs_model_cache/covers/f1.png");
    unlink("/tmp/bs_model_cache/covers/f2.png");
    unlink("/tmp/bs_model_cache/covers/f3.png");
    unlink("/tmp/bs_model_cache/covers/f4.png");
    rmdir("/tmp/bs_model_cache/covers");
    unlink("/tmp/bs_model_cache/cbz-cover-fix");
    rmdir("/tmp/bs_model_cache");
    unlink("/tmp/bs_model_firmware_covers/1bb.png");
    rmdir("/tmp/bs_model_firmware_covers");
    unlink(epub_path);
    unlink(fb2_path);
    unlink(cbz_path);
    unlink(epub_pct_path);
    unlink(cbz_mac_path);
    unlink(fb2_gz_path);
    unlink(fb2_zip_path);
    unlink(explorer_path);
    unlink(stats_path);
    unlink(streak_stats_path);
    puts("all stats-model tests ok");
    return 0;
}
````

## File: src/stats_db.c
````c
#include "stats_db.h"
#include "db_util.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static double q_double(sqlite3 *db, const char *sql)
{
    sqlite3_stmt *st = NULL;
    double v = 0;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK &&
        sqlite3_step(st) == SQLITE_ROW)
        v = sqlite3_column_double(st, 0);
    sqlite3_finalize(st);
    return v;
}

/* Shared logical-session rule used by overall and per-book aggregates.
 * bookid == 0 means all books. Consecutive positive rows for the same book
 * separated by <= SESSION_MERGE_GAP_SECONDS (covering midnight splits and
 * brief exits such as checking stats or Home) merge into one logical session;
 * recovered and zero-second rows are excluded. */
static int logical_session_stats(sqlite3 *db, int64_t bookid,
                                 int *positive_count, int *long_count,
                                 double *avg_long_minutes)
{
    if (positive_count)
        *positive_count = 0;
    if (long_count)
        *long_count = 0;
    if (avg_long_minutes)
        *avg_long_minutes = 0.0;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "WITH ordered AS ("
        "  SELECT book_id, start_time, end_time, active_seconds,"
        "    MAX(end_time) OVER ("
        "      PARTITION BY book_id ORDER BY start_time"
        "      ROWS BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING"
        "    ) AS prev_end"
        "  FROM sessions"
        "  WHERE recovered = 0 AND active_seconds > 0"
        "    AND (?1 = 0 OR book_id = ?1)"
        "),"
        "flagged AS ("
        "  SELECT book_id, start_time, active_seconds,"
        "    CASE WHEN prev_end IS NOT NULL"
        "      AND start_time <= prev_end + ?3"
        "    THEN 0 ELSE 1 END AS is_new"
        "  FROM ordered"
        "),"
        "grouped AS ("
        "  SELECT book_id, active_seconds,"
        "    SUM(is_new) OVER ("
        "      PARTITION BY book_id ORDER BY start_time"
        "      ROWS UNBOUNDED PRECEDING"
        "    ) AS grp"
        "  FROM flagged"
        "),"
        "logical_sessions AS ("
        "  SELECT book_id, SUM(active_seconds) AS active_seconds"
        "  FROM grouped"
        "  GROUP BY book_id, grp"
        ")"
        "SELECT"
        " IFNULL(SUM(CASE WHEN active_seconds > 0 THEN 1 ELSE 0 END),0),"
        " IFNULL(SUM(CASE WHEN active_seconds >= ?2 THEN 1 ELSE 0 END),0),"
        " IFNULL(AVG(CASE WHEN active_seconds >= ?2 THEN active_seconds END)/60.0,0.0)"
        " FROM logical_sessions";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK) {
        sqlite3_finalize(st);
        return -1;
    }
    sqlite3_bind_int64(st, 1, bookid);
    sqlite3_bind_int(st, 2, MIN_SESSION_SECONDS);
    sqlite3_bind_int(st, 3, SESSION_MERGE_GAP_SECONDS);
    int rc = -1;
    if (sqlite3_step(st) == SQLITE_ROW) {
        if (positive_count)
            *positive_count = sqlite3_column_int(st, 0);
        if (long_count)
            *long_count = sqlite3_column_int(st, 1);
        if (avg_long_minutes)
            *avg_long_minutes = sqlite3_column_double(st, 2);
        rc = 0;
    }
    sqlite3_finalize(st);
    return rc;
}

int stats_overall(sqlite3 *db, overall_stats *o)
{
    if (!o)
        return -1;
    memset(o, 0, sizeof(*o));
    if (!db)
        return -1;
    o->total_hours = q_double(db,
        "SELECT SUM(active_seconds)/3600.0 FROM sessions"
        " WHERE recovered = 0"
        " AND date(end_time,'unixepoch','localtime') <= date('now','localtime')");
    /* recovered = 1 is a wall-clock estimate, not measured reading: exclude it
     * and future-dated rows from totals and derived metrics.
     * Re-merge rows within SESSION_MERGE_GAP_SECONDS (midnight splits and brief
     * interruptions), then count only sessions >= MIN_SESSION_SECONDS (>= 1 min)
     * so accidental or brief book opens do not distort session_count / avg. */
    logical_session_stats(db, 0, NULL, &o->session_count,
                          &o->avg_session_min);
    double mins = q_double(db,
        "SELECT SUM(s.active_seconds)/60.0 FROM sessions s"
        " JOIN books b ON b.book_id=s.book_id"
        " WHERE s.pages_start IS NOT NULL AND s.pages_end IS NOT NULL"
        " AND b.npage > 0 AND s.active_seconds > 0 AND s.recovered = 0");
    double pages = q_double(db,
        "SELECT SUM(s.pages_end - s.pages_start) FROM sessions s"
        " JOIN books b ON b.book_id=s.book_id"
        " WHERE s.pages_start IS NOT NULL AND s.pages_end > s.pages_start"
        " AND b.npage > 0 AND s.active_seconds > 0 AND s.recovered = 0");
    if (mins > 0)
        o->pages_per_min = pages / mins;
    o->today_secs = (int)q_double(db,
        "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
        " WHERE recovered = 0"
        " AND date(end_time,'unixepoch','localtime') = date('now','localtime')");

    /* Streak: consecutive reading days up to today (or yesterday). */
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT date(end_time,'unixepoch','localtime') d FROM sessions"
        " WHERE recovered = 0"
        " AND date(end_time,'unixepoch','localtime') <= date('now','localtime')"
        " GROUP BY d HAVING SUM(active_seconds) >= 60 ORDER BY d DESC";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK) {
        /* Compare noon to noon: "now" would let a day-before-yesterday entry
         * still look like a 1.5-day gap shortly after midnight. */
        time_t now = time(NULL);
        struct tm tnow;
        if (localtime_r(&now, &tnow) != NULL) {
            tnow.tm_hour = 12;
            tnow.tm_min = 0;
            tnow.tm_sec = 0;
            tnow.tm_isdst = -1;
            int streak = 0;
            time_t expect = mktime(&tnow);
            while (expect != (time_t)-1 && sqlite3_step(st) == SQLITE_ROW) {
                const char *d = (const char *)sqlite3_column_text(st, 0);
                struct tm tm;
                int year, month, mday;
                if (!bs_parse_date(d, &year, &month, &mday))
                    break;
                memset(&tm, 0, sizeof(tm));
                tm.tm_year = year - 1900;
                tm.tm_mon = month - 1;
                tm.tm_mday = mday;
                tm.tm_hour = 12;
                tm.tm_isdst = -1;
                time_t day = mktime(&tm);
                if (day == (time_t)-1)
                    break;
                double diff = difftime(expect, day) / 86400.0;
                if (streak == 0 && diff < -0.4)
                    continue; /* guard against clock skew into the future */
                if (streak == 0 && diff > 1.6)
                    break; /* read neither today nor yesterday -> streak 0 */
                if (streak > 0 && (diff < 0.4 || diff > 1.6))
                    break;
                streak++;
                expect = day;
            }
            o->streak_days = streak;
        }
    }
    sqlite3_finalize(st);
    return 0;
}

void stats_book_progress(sqlite3 *db, int64_t bookid, int64_t *secs,
                         double *pages_per_min, int *tracked_pages)
{
    if (secs)
        *secs = 0;
    if (pages_per_min)
        *pages_per_min = 0;
    if (tracked_pages)
        *tracked_pages = 0;
    if (!db)
        return;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT IFNULL(SUM(CASE WHEN s.recovered = 0"
        "   AND date(s.end_time,'unixepoch','localtime') <= date('now','localtime')"
        "   THEN s.active_seconds ELSE 0 END),0),"
        " IFNULL(SUM(CASE WHEN s.pages_start IS NOT NULL"
        "   AND s.pages_end > s.pages_start AND s.active_seconds > 0"
        "   AND s.recovered = 0 AND b.npage > 0"
        "   THEN s.pages_end - s.pages_start END),0),"
        " IFNULL(SUM(CASE WHEN s.pages_start IS NOT NULL"
        "   AND s.pages_end IS NOT NULL AND s.recovered = 0 AND b.npage > 0"
        "   THEN s.active_seconds END),0)"
        " FROM sessions s LEFT JOIN books b ON b.book_id=s.book_id"
        " WHERE s.book_id = ?1";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK) {
        sqlite3_bind_int64(st, 1, bookid);
        if (sqlite3_step(st) == SQLITE_ROW) {
            if (secs)
                *secs = sqlite3_column_int64(st, 0);
            double pages = sqlite3_column_double(st, 1);
            double s = sqlite3_column_double(st, 2);
            if (tracked_pages)
                *tracked_pages = (int)pages;
            if (s > 0 && pages_per_min)
                *pages_per_min = pages / (s / 60.0);
        }
    }
    sqlite3_finalize(st);
}

int stats_book_activity(sqlite3 *db, int64_t bookid, int *today_seconds,
                        int *reading_days, int *session_count,
                        double *avg_session_min)
{
    if (today_seconds)
        *today_seconds = 0;
    if (reading_days)
        *reading_days = 0;
    if (session_count)
        *session_count = 0;
    if (avg_session_min)
        *avg_session_min = 0.0;
    if (!db || bookid <= 0)
        return -1;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT"
        " IFNULL(SUM(CASE WHEN recovered=0"
        "   AND date(end_time,'unixepoch','localtime')"
        "       = date('now','localtime') THEN active_seconds ELSE 0 END),0),"
        " COUNT(DISTINCT CASE WHEN active_seconds>0 AND recovered=0"
        "   THEN date(end_time,'unixepoch','localtime') END)"
        " FROM sessions WHERE book_id=?1";
    int ok = 0;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK) {
        sqlite3_bind_int64(st, 1, bookid);
        if (sqlite3_step(st) == SQLITE_ROW) {
            int today = sqlite3_column_int(st, 0);
            if (today_seconds)
                *today_seconds = today > 0 ? today : 0;
            if (reading_days)
                *reading_days = sqlite3_column_int(st, 1);
            ok = 1;
        }
    }
    sqlite3_finalize(st);
    int qualifying = 0;
    double average = 0.0;
    if (logical_session_stats(db, bookid, NULL, &qualifying, &average) != 0)
        return -1;
    if (session_count)
        *session_count = qualifying;
    if (avg_session_min)
        *avg_session_min = average;
    return ok ? 0 : -1;
}

int stats_book_span_dates(sqlite3 *db, int64_t bookid,
                          char first_date[11], char last_date[11])
{
    if (first_date)
        first_date[0] = '\0';
    if (last_date)
        last_date[0] = '\0';
    if (!db || bookid <= 0)
        return -1;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT"
        " MIN(date(start_time,'unixepoch','localtime')),"
        " MAX(date(end_time,'unixepoch','localtime'))"
        " FROM sessions"
        " WHERE book_id=?1 AND active_seconds>0 AND recovered=0";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK) {
        sqlite3_finalize(st);
        return -1;
    }
    sqlite3_bind_int64(st, 1, bookid);
    int rc = 0;
    if (sqlite3_step(st) == SQLITE_ROW) {
        const char *first = (const char *)sqlite3_column_text(st, 0);
        const char *last = (const char *)sqlite3_column_text(st, 1);
        if (first && *first && last && *last) {
            if (first_date)
                snprintf(first_date, 11, "%s", first);
            if (last_date)
                snprintf(last_date, 11, "%s", last);
            rc = 1;
        }
    } else {
        rc = -1;
    }
    sqlite3_finalize(st);
    return rc;
}
````

## File: CMakeLists.txt
````
cmake_minimum_required(VERSION 3.21)
project(beyondstats CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-Wall -Wextra)
endif()

add_subdirectory(third_party/pocketbook-sdk-qt6)

pocketbook_add_app(BeyondStats
  SOURCES
    qt/src/main.cpp
    qt/src/inkview_bridge.cpp
    qt/src/stats_bridge.cpp
    qt/src/installer.cpp
    src/tracker.c
    src/stats_db.c
    src/stats_model.c
    src/daemon.c
    src/paths.c
    src/file_handler_config.c
    src/autostart.c
    src/app_icons.c
    src/updater.c
    src/bs_validate.c
    vendor/sqlite3.c
    vendor/miniz.c
  QRC qt/qml/beyondstats.qrc
)

set_target_properties(BeyondStats PROPERTIES
  OUTPUT_NAME "beyondstats-qt-softfp"
  SUFFIX ""
)

target_include_directories(BeyondStats PRIVATE vendor src qt/src)
target_compile_definitions(BeyondStats PRIVATE
  SQLITE_DQS=0 SQLITE_OMIT_LOAD_EXTENSION SQLITE_THREADSAFE=1
  )
target_link_libraries(BeyondStats PRIVATE m pthread dl)

# Qt-free fallback and daemon. The default builder produces the classic
# PocketBook softfp ABI; the hardfp target builds the same source list separately.
add_executable(BeyondStatsInkView
  inkview/main.c
  src/tracker.c
  src/stats_db.c
  src/stats_model.c
  src/daemon.c
  src/paths.c
  src/file_handler_config.c
  src/autostart.c
  src/app_icons.c
  src/updater.c
  src/bs_validate.c
  vendor/sqlite3.c
  vendor/miniz.c
)
set_target_properties(BeyondStatsInkView PROPERTIES
  OUTPUT_NAME "beyondstats-inkview-softfp"
  SUFFIX ""
)
target_include_directories(BeyondStatsInkView PRIVATE vendor src)
target_compile_definitions(BeyondStatsInkView PRIVATE
  SQLITE_DQS=0 SQLITE_OMIT_LOAD_EXTENSION SQLITE_THREADSAFE=1
  )
target_link_libraries(BeyondStatsInkView PRIVATE PocketBook::InkView m pthread dl)

# Keep warnings actionable: third-party amalgamations are not project code.
set_source_files_properties(vendor/sqlite3.c vendor/miniz.c
  PROPERTIES COMPILE_OPTIONS "-w")
````

## File: test/test_tracker.c
````c
/* Host test: session derivation from explorer-3-like snapshots. */
#include "../src/tracker.h"
#include "../src/stats_db.h"
#include "../src/db_util.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define EXP_DB "/tmp/bs_test_explorer.db"
#define ST_DB "/tmp/bs_test_stats.db"

static void ex(sqlite3 *db, const char *sql)
{
    char *err = NULL;
    if (sqlite3_exec(db, sql, NULL, NULL, &err) != SQLITE_OK) {
        fprintf(stderr, "FAIL sql: %s\n%s\n", err ? err : "?", sql);
        exit(1);
    }
}

static sqlite3 *make_explorer(void)
{
    unlink(EXP_DB);
    sqlite3 *db;
    assert(sqlite3_open(EXP_DB, &db) == SQLITE_OK);
    ex(db, "CREATE TABLE books_impl (id INTEGER PRIMARY KEY, title TEXT, author TEXT);"
           "CREATE TABLE files (book_id INTEGER, storageid INTEGER, fast_hash BLOB);"
           "CREATE TABLE books_settings (bookid INTEGER, profileid INTEGER,"
           " position TEXT, position_ts INTEGER, cpage INTEGER, npage INTEGER,"
           " opentime INTEGER, completed INTEGER, completed_ts INTEGER);");
    ex(db, "INSERT INTO books_impl VALUES (7,'Testbuch','Autorin');"
           "INSERT INTO files VALUES (7,1,x'aabb');"
           "INSERT INTO books_settings VALUES (7,1,'p',1000,10,300,1000,0,0);");
    return db;
}

static void set_state(sqlite3 *db, long open, long pos, int cpage)
{
    char sql[256];
    snprintf(sql, sizeof(sql),
             "UPDATE books_settings SET opentime=%ld, position_ts=%ld, cpage=%d"
             " WHERE bookid=7", open, pos, cpage);
    ex(db, sql);
}

static long q1(sqlite3 *db, const char *sql)
{
    sqlite3_stmt *st;
    long v = -999;
    assert(sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK);
    if (sqlite3_step(st) == SQLITE_ROW)
        v = (long)sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    return v;
}

static int64_t mk_local(int y, int m, int d, int hh, int mm, int ss)
{
    struct tm tm;
    memset(&tm, 0, sizeof(tm));
    tm.tm_year = y - 1900;
    tm.tm_mon = m - 1;
    tm.tm_mday = d;
    tm.tm_hour = hh;
    tm.tm_min = mm;
    tm.tm_sec = ss;
    tm.tm_isdst = -1;
    time_t res = mktime(&tm);
    assert(res != (time_t)-1);
    return (int64_t)res;
}

int main(void)
{
    /* Fixed zone: the day-boundary logic is local-time based. */
    setenv("TZ", "Europe/Berlin", 1);
    tzset();
    int parse_year = 0, parse_month = 0, parse_day = 0;
    assert(bs_parse_date("2024-02-29", &parse_year, &parse_month, &parse_day));
    assert(parse_year == 2024 && parse_month == 2 && parse_day == 29);
    assert(!bs_parse_date("2024-02-31", NULL, NULL, NULL));
    assert(!bs_parse_date("2023-02-29", NULL, NULL, NULL));
    assert(!bs_parse_date("2024-13-01", NULL, NULL, NULL));
    assert(!bs_parse_date("2024-1-01", NULL, NULL, NULL));
    assert(!bs_parse_date(NULL, NULL, NULL, NULL));

    sqlite3 *exp = make_explorer();
    unlink(ST_DB);
    unlink(ST_DB ".premigrate");

    /* Upgrade the pre-completed_ts schema in place, preserving its rows. */
    sqlite3 *legacy = NULL;
    assert(sqlite3_open(ST_DB, &legacy) == SQLITE_OK);
    ex(legacy, "CREATE TABLE books (book_id INTEGER PRIMARY KEY,title TEXT,"
               " author TEXT,cover TEXT,cpage INTEGER,npage INTEGER,"
               " completed INTEGER,last_seen INTEGER);"
               "INSERT INTO books VALUES(99,'Alt','A','',1,2,1,3)");
    sqlite3_close(legacy);

    tracker t;
    assert(tracker_init(&t, ST_DB, EXP_DB) == 0);
    assert(access(ST_DB ".premigrate", F_OK) == 0);
    assert(q1(t.stats, "SELECT completed_ts FROM books WHERE book_id=99") == 0);
    ex(t.stats, "DELETE FROM books WHERE book_id=99");

    /* read_state returns the book incl. metadata + cover hash */
    pb_state s;
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(s.bookid == 7 && s.opentime == 1000 && s.cpage == 10);
    assert(strcmp(s.title, "Testbuch") == 0);
    assert(strcmp(s.cover, "1aabb") == 0);
    assert(s.completed_ts == 0);

    /* New session observed: a row starts at zero, pages_start = cpage */
    assert(tracker_observe(&t, &s, 0) == 1);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions") == 1);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions") == 0);
    assert(q1(t.stats, "SELECT pages_start FROM sessions") == 10);

    /* Finishing or unfinishing does not require a page turn, but both changes
     * must still reach the durable book row. */
    ex(exp, "UPDATE books_settings SET completed=1,completed_ts=12345"
            " WHERE bookid=7");
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 0) == 0);
    assert(q1(t.stats, "SELECT completed_ts FROM books WHERE book_id=7") == 12345);
    ex(exp, "UPDATE books_settings SET completed=0,completed_ts=0 WHERE bookid=7");
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 0) == 0);
    assert(q1(t.stats, "SELECT completed FROM books WHERE book_id=7") == 0);
    assert(q1(t.stats, "SELECT completed_ts FROM books WHERE book_id=7") == 0);

    /* Page turn after 60s: active += 60 */
    set_state(exp, 1000, 1060, 12);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 60) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions") == 60);
    assert(q1(t.stats, "SELECT pages_end FROM sessions") == 12);

    /* The firmware only moves the session's end, so the row is recomputed from
     * its endpoints -- it stays one session, it does not accumulate. */
    set_state(exp, 1000, 1060 + 3600, 45); /* 35 pages: page ceiling not in play */
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 3660) == 2);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions") == 1);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=1000") == 3660);
    assert(q1(t.stats, "SELECT end_time FROM sessions WHERE start_time=1000") == 4660);
    assert(q1(t.stats, "SELECT pages_end FROM sessions WHERE start_time=1000") == 45);

    /* No new position_ts -> nothing happens */
    assert(tracker_observe(&t, &s, 0) == 0);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions") == 1);

    /* An observed session is NOT capped: its off-time was measured, so the
     * remainder is real reading however long it is. */
    set_state(exp, 1000, 1000 + 10 * 3600, 400); /* 390 pages */
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 10 * 3600) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=1000")
           == 10 * 3600);

    /* New opentime = new session; pages_start = pages_end of the old one */
    set_state(exp, 90000, 90005, 402);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 5) == 1);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions") == 2);
    assert(q1(t.stats, "SELECT pages_start FROM sessions WHERE start_time=90000") == 400);
    /* A row starts at zero: presence is only counted from the moment the daemon
     * saw the session, never backdated to the firmware's opentime. */
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=90000") == 0);

    /* Recovery: books are imported, but no sessions are created */
    tracker_close(&t);
    set_state(exp, 20000, 20000 + 1200, 40);
    ex(exp, "INSERT INTO books_impl VALUES(8,'Fertig','Autor');"
            "INSERT INTO books_settings VALUES(8,1,'p',0,0,0,0,1,23456)");
    assert(tracker_init(&t, ST_DB, EXP_DB) == 0);
    assert(tracker_recover(&t) >= 1);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions") == 2);
    assert(q1(t.stats, "SELECT completed_ts FROM books WHERE book_id=8") == 23456);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=8") == 0);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE start_time=20000") == 0);
    ex(t.stats, "DELETE FROM books WHERE book_id=8");
    ex(exp, "DELETE FROM books_settings WHERE bookid=8;"
            "DELETE FROM books_impl WHERE id=8");
    tracker_recover(&t); /* idempotent */
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions") == 2);

    /* Archive migration: recovered rows from a pre-fix DB are moved */
    ex(t.stats, "INSERT OR IGNORE INTO sessions (book_id,start_time,end_time,"
                "active_seconds,recovered) VALUES (80,2000000,2001200,1200,1)");
    tracker_close(&t);
    assert(tracker_init(&t, ST_DB, EXP_DB) == 0);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=80") == 0);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions_archived WHERE book_id=80") == 1);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions_archived"
                       " WHERE book_id=80") == 1200);
    ex(t.stats, "DELETE FROM sessions_archived WHERE book_id=80");

    /* Stale position_ts live: the daemon starts mid-session, then the first
     * page turn must count only the time since opentime -- not the whole bogus
     * gap back to the stale position_ts. */
    set_state(exp, 200000, 199000, 80);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(s.position_ts == 200000); /* clamped on read */
    assert(tracker_observe(&t, &s, 0) == 1);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=200000") == 0);
    set_state(exp, 200000, 200120, 82);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 120) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=200000") == 120);

    /* Short pauses between page turns count in full */
    set_state(exp, 400000, 400000, 90);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 0) == 1);
    set_state(exp, 400000, 400000 + 60, 95);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 60) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=400000") == 60);

    /* Sparse observation is the normal case, not an error: the firmware only
     * flushes when a session ends, so one late observation must still yield the
     * full session rather than a zero-length row. */
    set_state(exp, 400000, 400000 + 60 + 3600, 130); /* 40 pages: ceiling clear */
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 3660) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=400000") == 3660);
    assert(q1(t.stats, "SELECT end_time FROM sessions WHERE start_time=400000") == 403660);
    assert(q1(t.stats, "SELECT pages_end FROM sessions WHERE start_time=400000") == 130);

    /* An hour of wall clock, but the daemon was only present for ten minutes of
     * it -- the rest the device was locked. Only the presence counts. */
    set_state(exp, 500000, 500000, 200);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 1000) == 1);
    set_state(exp, 500000, 500000 + 3600, 210);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 1000 + 600) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=500000") == 600);

    /* The page ceiling bounds an awake device nobody was reading on: the page
     * being read plus two turns = 3 pages of budget, however long we sat. */
    set_state(exp, 600000, 600000, 300);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 5000) == 1);
    set_state(exp, 600000, 600000 + 7200, 302); /* 2 h present, 2 pages */
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 5000 + 7200) == 2);
    assert(q1(t.stats, "SELECT SUM(active_seconds) FROM sessions"
                       " WHERE start_time IN (600000,601200)")
           == 3 * SECONDS_PER_PAGE_CAP);

    /* Session across local midnight is split so both days get their time */
    set_state(exp, 82500, 82500, 20); /* 1970-01-01 23:55 CET */
    /* (the 400000 session is still current, so a new opentime starts this one) */
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 0) == 1);
    set_state(exp, 82500, 82900, 22); /* 1970-01-02 00:01:40 CET */
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 400) == 2);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=82500") == 300);
    assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=82800") == 100);
    assert(q1(t.stats, "SELECT date(end_time,'unixepoch','localtime')='1970-01-01'"
                       " FROM sessions WHERE start_time=82500") == 1);
    assert(q1(t.stats, "SELECT date(end_time,'unixepoch','localtime')='1970-01-02'"
                       " FROM sessions WHERE start_time=82800") == 1);
    /* Day 1 keeps the pre-midnight page (20) and Day 2 receives its actual pages (20 -> 22). */
    assert(q1(t.stats, "SELECT pages_end FROM sessions WHERE start_time=82500") == 20);
    assert(q1(t.stats, "SELECT pages_start FROM sessions WHERE start_time=82800") == 20);
    assert(q1(t.stats, "SELECT pages_end FROM sessions WHERE start_time=82800") == 22);

    /* A deleted book loses its files row, so the firmware can no longer supply
     * a cover key -- but the image we cached under it is still on disk. The
     * upsert must therefore never trade a known key for an empty one. */
    ex(t.stats, "INSERT INTO books (book_id,title,cover) VALUES (99,'Weg','1deadbeef')"
                " ON CONFLICT(book_id) DO UPDATE SET cover='1deadbeef'");
    {
        pb_state gone;
        memset(&gone, 0, sizeof gone);
        gone.bookid = 99;
        gone.opentime = 700000;
        gone.position_ts = 700060;
        snprintf(gone.title, sizeof gone.title, "Weg");
        gone.cover[0] = '\0'; /* files row is gone */
        assert(tracker_observe(&t, &gone, 700060) == 1);
        assert(q1(t.stats, "SELECT cover='1deadbeef' FROM books WHERE book_id=99") == 1);
    }
    /* A real key still overwrites, otherwise a moved book would keep a stale one */
    {
        pb_state back;
        memset(&back, 0, sizeof back);
        back.bookid = 99;
        back.opentime = 700100;
        back.position_ts = 700160;
        snprintf(back.title, sizeof back.title, "Weg");
        snprintf(back.cover, sizeof back.cover, "2cafebabe");
        assert(tracker_observe(&t, &back, 700160) == 1);
        assert(q1(t.stats, "SELECT cover='2cafebabe' FROM books WHERE book_id=99") == 1);
    }
    ex(t.stats, "DELETE FROM books WHERE book_id=99;"
                "DELETE FROM sessions WHERE book_id=99");
    t.cur_book = 0; /* the probe book is gone; don't resume it */

    /* A daemon restart must not wipe the row it takes over. The presence
     * counter starts at zero again, so without adopting the persisted value the
     * first observation would set an open session back to nothing. */
    {
        pb_state r;
        memset(&r, 0, sizeof r);
        r.bookid = 55;
        r.opentime = 800000;
        snprintf(r.title, sizeof r.title, "Neustart");
        r.position_ts = 800060; r.cpage = 10;
        assert(tracker_observe(&t, &r, 0) == 1);
        r.position_ts = 800300; r.cpage = 20;
        assert(tracker_observe(&t, &r, 240) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=800000") == 240);

        tracker_close(&t);
        assert(tracker_init(&t, ST_DB, EXP_DB) == 0);
        r.position_ts = 800600; r.cpage = 30;
        assert(tracker_observe(&t, &r, 0) == 1); /* fresh tracker, counter at 0 */
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=800000") == 240);
        r.position_ts = 800900; r.cpage = 40;
        assert(tracker_observe(&t, &r, 120) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=800000") == 360);
    }

    /* Reading backwards is reading. A session ending on an earlier page than it
     * started must not lose its time to a page budget of zero. */
    {
        pb_state b;
        memset(&b, 0, sizeof b);
        b.bookid = 56;
        b.opentime = 900000;
        snprintf(b.title, sizeof b.title, "Rueckwaerts");
        b.position_ts = 900060; b.cpage = 100;
        assert(tracker_observe(&t, &b, 0) == 1);
        b.position_ts = 900600; b.cpage = 120;
        assert(tracker_observe(&t, &b, 540) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=900000") == 540);
        b.position_ts = 900900; b.cpage = 90; /* back past the start page */
        assert(tracker_observe(&t, &b, 840) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE start_time=900000") == 840);
    }

    /* Recovery populates books; the daemon then tracks a fresh session. */
    set_state(exp, 950000, 950500, 300);
    tracker_close(&t);
    assert(tracker_init(&t, ST_DB, EXP_DB) == 0);
    assert(tracker_recover(&t) >= 1);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE start_time=950000") == 0);
    assert(q1(t.stats, "SELECT book_id FROM books WHERE book_id=7") == 7);
    assert(tracker_read_state(EXP_DB, &s) == 0);
    assert(tracker_observe(&t, &s, 0) == 1);
    assert(q1(t.stats, "SELECT recovered FROM sessions WHERE start_time=950000") == 0);

    ex(t.stats, "DELETE FROM books WHERE book_id IN (55,56);"
                "DELETE FROM sessions WHERE book_id IN (55,56)");
    t.cur_book = 0;

    /* Book switch flushes the old book's accumulated time. */
    {
        pb_state a, b;
        memset(&a, 0, sizeof a);
        a.bookid = 70; a.opentime = 1100000;
        snprintf(a.title, sizeof a.title, "FlushA");
        a.position_ts = 1100000; a.cpage = 10;
        assert(tracker_observe(&t, &a, 0) == 1);
        a.position_ts = 1100060; a.cpage = 12;
        assert(tracker_observe(&t, &a, 60) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=70 AND start_time=1100000") == 60);
        /* 200 more seconds pass with no page turn, then switch to book B. */
        memset(&b, 0, sizeof b);
        b.bookid = 71; b.opentime = 1100261;
        snprintf(b.title, sizeof b.title, "FlushB");
        b.position_ts = 1100320; b.cpage = 5;
        assert(tracker_observe(&t, &b, 260) == 1);
        /* Flush captured the full 260s (1 initial + 2 turns → cap 900 > 260). */
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=70 AND start_time=1100000") == 260);
        assert(q1(t.stats, "SELECT end_time FROM sessions"
                           " WHERE book_id=70 AND start_time=1100000") == 1100260);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id IN (70,71);"
                "DELETE FROM books WHERE book_id IN (70,71)");
    t.cur_book = 0;

    /* A book switch may arrive before the old book's final DB write was
     * observed. Flush reads that stable old row once and keeps its final page. */
    {
        pb_state a, b;
        ex(exp, "INSERT INTO books_impl VALUES(74,'FinalPage','Autor');"
                "INSERT INTO books_settings"
                " VALUES(74,1,'p',1400000,10,100,1400000,0,0)");
        assert(tracker_read_state(EXP_DB, &a) == 0);
        assert(a.bookid == 74 && a.cpage == 10);
        assert(tracker_observe(&t, &a, 0) == 1);
        ex(exp, "UPDATE books_settings SET position_ts=1400180,cpage=13"
                " WHERE bookid=74");

        memset(&b, 0, sizeof b);
        b.bookid = 75; b.opentime = 1400201; b.position_ts = 1400201;
        b.cpage = 4; b.npage = 100;
        snprintf(b.title, sizeof b.title, "NextBook");
        assert(tracker_observe(&t, &b, 200) == 1);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=74 AND start_time=1400000") == 13);
        assert(q1(t.stats, "SELECT cpage FROM books WHERE book_id=74") == 13);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=74 AND start_time=1400000") == 200);
        assert(q1(t.stats, "SELECT end_time FROM sessions"
                           " WHERE book_id=74 AND start_time=1400000") == 1400200);
    }
    ex(exp, "DELETE FROM books_settings WHERE bookid=74;"
            "DELETE FROM books_impl WHERE id=74");
    ex(t.stats, "DELETE FROM sessions WHERE book_id IN (74,75);"
                "DELETE FROM books WHERE book_id IN (74,75)");
    t.cur_book = 0;

    /* tracker_flush persists in-memory time (simulates daemon exit). */
    {
        pb_state f;
        memset(&f, 0, sizeof f);
        f.bookid = 72; f.opentime = 1200000;
        snprintf(f.title, sizeof f.title, "FlushMe");
        f.position_ts = 1200000; f.cpage = 15;
        assert(tracker_observe(&t, &f, 0) == 1);
        f.position_ts = 1200060; f.cpage = 17;
        assert(tracker_observe(&t, &f, 60) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE start_time=1200000") == 60);
        /* 120 more seconds, no page turn. Without flush this would be lost. */
        tracker_flush(&t, 180, 1200180);
        /* 1 initial + 2 turns → cap 900 > 180, so full 180s credited. */
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE start_time=1200000") == 180);
        assert(q1(t.stats, "SELECT end_time FROM sessions"
                           " WHERE start_time=1200000") == 1200180);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=72;"
                "DELETE FROM books WHERE book_id=72");
    t.cur_book = 0;

    /* Reading one page without turning: position_ts updates but cpage stays.
     * The initial page budget (1) caps at SECONDS_PER_PAGE_CAP. */
    {
        pb_state np;
        memset(&np, 0, sizeof np);
        np.bookid = 73; np.opentime = 1300000;
        snprintf(np.title, sizeof np.title, "NoPageTurn");
        np.position_ts = 1300000; np.cpage = 5;
        assert(tracker_observe(&t, &np, 0) == 1);
        np.position_ts = 1300060; /* position_ts moved, cpage didn't */
        assert(tracker_observe(&t, &np, 60) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE start_time=1300000") == 60);
        np.position_ts = 1300400;
        assert(tracker_observe(&t, &np, 400) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE start_time=1300000") == SECONDS_PER_PAGE_CAP);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=73;"
                "DELETE FROM books WHERE book_id=73");
    t.cur_book = 0;

    /* A no-turn exit across midnight is split without granting the one-page
     * ceiling once per day. Total credit remains one page = 300 seconds. */
    {
        pb_state m;
        memset(&m, 0, sizeof m);
        m.bookid = 76; m.opentime = 82500; m.position_ts = 82500;
        m.cpage = 20; m.npage = 100;
        snprintf(m.title, sizeof m.title, "MidnightFlush");
        assert(tracker_observe(&t, &m, 0) == 1);
        tracker_flush(&t, 400, 82900);
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=76") == 2);
        assert(q1(t.stats, "SELECT SUM(active_seconds) FROM sessions"
                           " WHERE book_id=76") == SECONDS_PER_PAGE_CAP);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=76 AND start_time=82500") == 225);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=76 AND start_time=82800") == 75);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=76;"
                "DELETE FROM books WHERE book_id=76");
    t.cur_book = 0;

    /* Pages/hour uses net forward progress over all measured reading time.
     * The unchanged page contributes time but no page to the numerator. */
    overall_stats o;
    int64_t book_secs = 0;
    double book_pages_per_min = 0;
    int book_tracked_pages = 0;
    ex(t.stats, "DELETE FROM sessions;"
                "UPDATE books SET completed=1,npage=300 WHERE book_id=7;"
                "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,pages_start,pages_end)"
                " VALUES (7,1,120,120,7,7),(7,121,300,180,9,10)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.pages_per_min > 0.199 && o.pages_per_min < 0.201);
    stats_book_progress(t.stats, 7, &book_secs, &book_pages_per_min,
                        &book_tracked_pages);
    assert(book_secs == 300);
    assert(book_tracked_pages == 1);
    assert(book_pages_per_min > 0.199 && book_pages_per_min < 0.201);

    /* Avg min/session & session count: books read for >= 1 minute (>= 60 s)
     * count as sessions; accidental opens (< 60 s) and recovered rows are
     * ignored, and midnight-split rows of the same book re-merge into one. */
    ex(t.stats, "DELETE FROM sessions;"
                "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,recovered) VALUES"
                " (7,1000,1000,0,0),"
                " (7,2000,2020,20,0),"
                " (7,3000,3059,59,0),"
                " (7,5000,6000,1000,1)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.session_count == 0);
    assert(o.avg_session_min == 0.0);

    ex(t.stats, "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,recovered) VALUES"
                " (7,4000,4060,60,0)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.session_count == 1);
    assert(o.avg_session_min > 0.999 && o.avg_session_min < 1.001);

    ex(t.stats, "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,recovered) VALUES"
                " (7,10000,10061,61,0),"
                " (7,20000,20599,599,0)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.session_count == 3);
    assert(o.avg_session_min > 3.999 && o.avg_session_min < 4.001);

    /* Midnight split (82799 = 1970-01-01 23:59:59 CET, 82800 = 1970-01-02 00:00:00 CET)
     * merges into one logical session (600 + 600 = 1200 s = 20 min). */
    ex(t.stats, "DELETE FROM sessions;"
                "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,recovered) VALUES"
                " (7,82200,82799,600,0),"
                " (7,82800,83400,600,0)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.session_count == 1);
    assert(o.avg_session_min > 19.999 && o.avg_session_min < 20.001);

    /* Midnight split of 40 s + 40 s = 80 s (>= 60 s) counts as one session. */
    ex(t.stats, "DELETE FROM sessions;"
                "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,recovered) VALUES"
                " (7,82760,82799,40,0),"
                " (7,82800,82840,40,0)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.session_count == 1);
    assert(o.avg_session_min > 1.332 && o.avg_session_min < 1.334);

    /* Brief interruption (<= 300 s, e.g. checking BeyondStats for 60 s) merges
     * into one logical session (40 min + 20 min = 60 min), while a later 20 min
     * session separated by > 300 s is distinct -> average = (60 + 20)/2 = 40 min.
     * Accidental opens (< 60 s) are excluded; zero-second rows do not bridge. */
    ex(t.stats, "DELETE FROM sessions;"
                "INSERT INTO sessions"
                " (book_id,start_time,end_time,active_seconds,recovered) VALUES"
                " (7,10000,12400,2400,0),"
                " (7,12460,13660,1200,0),"
                " (7,15000,15030,30,0),"
                " (7,16000,16000,0,0),"
                " (7,20000,21200,1200,0)");
    assert(stats_overall(t.stats, &o) == 0);
    assert(o.session_count == 2);
    assert(o.avg_session_min > 39.999 && o.avg_session_min < 40.001);
    {
        int bk_sessions = 0;
        double bk_avg = 0.0;
        assert(stats_book_activity(t.stats, 7, NULL, NULL,
                                   &bk_sessions, &bk_avg) == 0);
        assert(bk_sessions == 2);
        assert(bk_avg > 39.999 && bk_avg < 40.001);
    }

    /* Sleep/lock break (> PRESENCE_GAP_SECONDS) while eink-reader stays open
     * (same opentime): reading 1 h, locking overnight without closing the book,
     * and reading 20 min next morning must produce TWO distinct sessions
     * (60 min + 20 min -> 40 min avg) without corrupting Day 1's 3600 s row! */
    {
        ex(t.stats, "DELETE FROM sessions;");
        tracker_clear_active(&t);
        /* Day 1: 2024-06-10 21:00 local -> 22:00 local (1 hour, 40 pages). */
        int64_t d1_open = mk_local(2024, 6, 10, 21, 0, 0);
        pb_state br;
        memset(&br, 0, sizeof(br));
        br.bookid = 88;
        br.opentime = d1_open;
        br.position_ts = d1_open;
        br.cpage = 10;
        br.npage = 300;
        snprintf(br.title, sizeof(br.title), "SleepBreakBook");
        assert(tracker_observe(&t, &br, 0) == 1);
        for (int p = 1; p <= 40; ++p) {
            br.cpage = 10 + p;
            br.position_ts = d1_open + (int64_t)p * 90;
            assert(tracker_observe(&t, &br, (int64_t)p * 90) == 2);
        }
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=88") == 1);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE book_id=88")
               == 3600);

        /* Overnight sleep (> 5 min gap): daemon calls tracker_break_session. */
        tracker_break_session(&t, 3600);
        /* Brief unlock with no page turn must NOT create a row or mutate Day 1. */
        assert(tracker_observe(&t, &br, 3630) == 0);
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=88") == 1);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE book_id=88")
               == 3600);
        /* Another idle gap resets cur_last_present so abandoned wake isn't credited. */
        tracker_break_session(&t, 3630);
        /* Flushing while broken must be a no-op. */
        tracker_flush(&t, 3690, d1_open + 5000);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions WHERE book_id=88")
               == 3600);

        /* Day 2: 2024-06-11 09:00 local -> 09:20 local (20 min, 15 pages),
         * SAME opentime because eink-reader was never closed! */
        int64_t d2_start = mk_local(2024, 6, 11, 9, 0, 0);
        for (int p = 1; p <= 15; ++p) {
            br.cpage = 50 + p;
            br.position_ts = d2_start + (int64_t)p * 80;
            assert(tracker_observe(&t, &br, 3630 + (int64_t)p * 80) >= 1);
        }
        tracker_flush(&t, 3630 + 1200, d2_start + 1200);

        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=88") == 2);
        /* Day 1 row must still have its exact 3600 s untouched! */
        {
            char check_sql[256];
            snprintf(check_sql, sizeof(check_sql),
                     "SELECT active_seconds FROM sessions"
                     " WHERE book_id=88 AND start_time=%lld",
                     (long long)d1_open);
            assert(q1(t.stats, check_sql) == 3600);
        }
        assert(q1(t.stats, "SELECT SUM(active_seconds) FROM sessions WHERE book_id=88")
               == 4800);
        int bk_sessions = 0;
        double bk_avg = 0.0;
        assert(stats_book_activity(t.stats, 88, NULL, NULL,
                                   &bk_sessions, &bk_avg) == 0);
        assert(bk_sessions == 2);
        assert(bk_avg > 39.999 && bk_avg < 40.001);
        char first_d[11], last_d[11];
        assert(stats_book_span_dates(t.stats, 88, first_d, last_d) == 1);
        assert(strcmp(first_d, "2024-06-10") == 0);
        assert(strcmp(last_d, "2024-06-11") == 0);
        assert(stats_book_span_dates(t.stats, 9999, first_d, last_d) == 0);
        assert(first_d[0] == '\0' && last_d[0] == '\0');

        /* AUD-301 regression: daemon restart after a >5m gap while the book
         * stayed open across an earlier sleep break must start a third row
         * instead of overwriting Row 1's end_time across Row 2! */
        tracker_clear_active(&t);
        int64_t d2_later = d2_start + 3600; /* 1 hour later, same opentime */
        br.cpage = 66;
        br.position_ts = d2_later;
        assert(tracker_observe(&t, &br, 0) == 1);
        for (int p = 1; p <= 10; ++p) {
            br.cpage = 66 + p;
            br.position_ts = d2_later + (int64_t)p * 60;
            assert(tracker_observe(&t, &br, (int64_t)p * 60) == 2);
        }
        tracker_flush(&t, 600, d2_later + 600);
        assert(q1(t.stats, "SELECT COUNT(*) FROM sessions WHERE book_id=88") == 3);
        {
            char check_sql[256];
            snprintf(check_sql, sizeof(check_sql),
                     "SELECT end_time FROM sessions"
                     " WHERE book_id=88 AND start_time=%lld",
                     (long long)d1_open);
            assert(q1(t.stats, check_sql) == d1_open + 3600);
        }
        assert(stats_book_activity(t.stats, 88, NULL, NULL,
                                   &bk_sessions, &bk_avg) == 0);
        assert(bk_sessions == 3);
        /* (60 + 20 + 10) / 3 = 30.0 min */
        assert(bk_avg > 29.999 && bk_avg < 30.001);
        tracker_clear_active(&t);
    }

    /* Device-safe journal mode (WAL only under -DBS_USE_WAL), schema version,
     * indexes, and read-only open. */
    {
        sqlite3_stmt *jm = NULL;
        assert(sqlite3_prepare_v2(t.stats, "PRAGMA journal_mode", -1, &jm, NULL)
               == SQLITE_OK);
        assert(sqlite3_step(jm) == SQLITE_ROW);
        const char *mode = (const char *)sqlite3_column_text(jm, 0);
#ifdef BS_USE_WAL
        assert(mode && strcmp(mode, "wal") == 0);
#else
        assert(mode && strcmp(mode, "truncate") == 0);
#endif
        sqlite3_finalize(jm);
    }
    assert(q1(t.stats, "PRAGMA user_version") >= 1);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sqlite_master WHERE type='index'"
                       " AND name='idx_sessions_end_time'") == 1);
    assert(q1(t.stats, "SELECT COUNT(*) FROM sqlite_master WHERE type='index'"
                       " AND name='idx_books_title'") == 1);
    {
        tracker ro;
        assert(tracker_open_readonly(&ro, ST_DB, EXP_DB) == 0);
        assert(q1(ro.stats, "PRAGMA user_version") >= 1);
        tracker_close(&ro);
    }

    /* Unchanged-tick zero-write check: repeated idle observations must not
     * rewrite the books row or touch flash. */
    {
        pb_state idle;
        memset(&idle, 0, sizeof idle);
        idle.bookid = 77; idle.opentime = 1500000; idle.position_ts = 1500000;
        idle.cpage = 12; idle.npage = 200;
        snprintf(idle.title, sizeof idle.title, "IdleBook");
        assert(tracker_observe(&t, &idle, 0) == 1);
        int changes_before = sqlite3_total_changes(t.stats);
        assert(tracker_observe(&t, &idle, 30) == 0);
        assert(tracker_observe(&t, &idle, 60) == 0);
        assert(sqlite3_total_changes(t.stats) == changes_before);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=77;"
                "DELETE FROM books WHERE book_id=77");
    tracker_clear_active(&t);

    /* Post-midnight daemon restart must preserve Day-2 active_seconds and
     * Day-1 pages_end instead of wiping Day 2 back to 0. */
    {
        pb_state pm;
        memset(&pm, 0, sizeof pm);
        pm.bookid = 78; pm.opentime = 82500; pm.position_ts = 82500;
        pm.cpage = 20; pm.npage = 300;
        snprintf(pm.title, sizeof pm.title, "PostMidnight");
        assert(tracker_observe(&t, &pm, 0) == 1);
        pm.position_ts = 83400; pm.cpage = 28; /* 1970-01-02 00:10 CET */
        assert(tracker_observe(&t, &pm, 900) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=78 AND start_time=82500") == 300);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=78 AND start_time=82500") == 20);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=78 AND start_time=82800") == 600);
        assert(q1(t.stats, "SELECT pages_start FROM sessions"
                           " WHERE book_id=78 AND start_time=82800") == 20);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=78 AND start_time=82800") == 28);

        /* Simulate daemon restart while book stays open on Day 2 */
        tracker_close(&t);
        assert(tracker_init(&t, ST_DB, EXP_DB) == 0);
        assert(tracker_observe(&t, &pm, 0) == 1);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=78 AND start_time=82500") == 300);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=78 AND start_time=82500") == 20);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=78 AND start_time=82800") == 600);
        pm.position_ts = 83520; pm.cpage = 30;
        assert(tracker_observe(&t, &pm, 120) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=78 AND start_time=82800") == 720);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=78 AND start_time=82800") == 30);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=78;"
                "DELETE FROM books WHERE book_id=78");
    tracker_clear_active(&t);

    /* Multi-day span: Day 1 must stay on Jan 1 (not Jan 3) and cap at Day 1's span. */
    {
        pb_state md;
        memset(&md, 0, sizeof md);
        md.bookid = 79; md.opentime = 82500; md.position_ts = 82500;
        md.cpage = 10; md.npage = 300;
        snprintf(md.title, sizeof md.title, "MultiDay");
        assert(tracker_observe(&t, &md, 0) == 1);
        /* Resume 3 days later: 1970-01-04 00:01:40 CET = 82800 + 2*86400 + 100 = 255700 */
        md.position_ts = 255700; md.cpage = 15;
        assert(tracker_observe(&t, &md, 400) == 2);
        assert(q1(t.stats, "SELECT date(end_time,'unixepoch','localtime')='1970-01-01'"
                           " FROM sessions WHERE book_id=79 AND start_time=82500") == 1);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=79 AND start_time=82500") == 300);
        assert(q1(t.stats, "SELECT date(end_time,'unixepoch','localtime')='1970-01-04'"
                           " FROM sessions WHERE book_id=79 AND start_time=255600") == 1);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=79 AND start_time=255600") == 100);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=79 AND start_time=82500") == 10);
        assert(q1(t.stats, "SELECT pages_start FROM sessions"
                           " WHERE book_id=79 AND start_time=255600") == 10);
        assert(q1(t.stats, "SELECT pages_end FROM sessions"
                           " WHERE book_id=79 AND start_time=255600") == 15);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=79;"
                "DELETE FROM books WHERE book_id=79");
    tracker_clear_active(&t);

    /* TOC jump clamping: jumping 200 pages in one 30 s tick must not grant
     * 200 pages of budget; fresh session far from prev_pages_end starts at cpage. */
    {
        pb_state toc;
        memset(&toc, 0, sizeof toc);
        toc.bookid = 81; toc.opentime = 1600000; toc.position_ts = 1600000;
        toc.cpage = 10; toc.npage = 500;
        snprintf(toc.title, sizeof toc.title, "TocJump");
        assert(tracker_observe(&t, &toc, 0) == 1);
        toc.position_ts = 1600030; toc.cpage = 210; /* 200-page TOC jump in 30 s */
        assert(tracker_observe(&t, &toc, 30) == 2);
        /* Leave open 10 hours without turning another page */
        toc.position_ts = 1636030;
        assert(tracker_observe(&t, &toc, 36030) == 2);
        assert(q1(t.stats, "SELECT active_seconds FROM sessions"
                           " WHERE book_id=81 AND start_time=1600000")
               == (1 + MAX_PAGES_PER_TICK) * SECONDS_PER_PAGE_CAP);

        /* Next session starts back at page 10 (200 pages away from 210) */
        toc.opentime = 1700000; toc.position_ts = 1700000; toc.cpage = 10;
        assert(tracker_observe(&t, &toc, 36030) == 1);
        assert(q1(t.stats, "SELECT pages_start FROM sessions"
                           " WHERE book_id=81 AND start_time=1700000") == 10);
    }
    ex(t.stats, "DELETE FROM sessions WHERE book_id=81;"
                "DELETE FROM books WHERE book_id=81");
    tracker_clear_active(&t);

    /* Streak: anchored at local noon (DST/midnight safe), one day of gap ends it,
     * < 60 s/day never counts. */
    {
        time_t now = time(NULL);
        struct tm tm0, tm1, tm2;
        localtime_r(&now, &tm0);
        tm0.tm_hour = 12; tm0.tm_min = 0; tm0.tm_sec = 0; tm0.tm_isdst = -1;
        tm1 = tm0; tm1.tm_mday -= 1;
        tm2 = tm0; tm2.tm_mday -= 2;
        long d0 = (long)mktime(&tm0);
        long d1 = (long)mktime(&tm1);
        long d2 = (long)mktime(&tm2);
        char sql[512];

        ex(t.stats, "DELETE FROM sessions");
        snprintf(sql, sizeof sql,
                 "INSERT INTO sessions (book_id,start_time,end_time,active_seconds)"
                 " VALUES (7, %ld, %ld, 120)", d2, d2);
        ex(t.stats, sql);
        assert(stats_overall(t.stats, &o) == 0);
        assert(o.streak_days == 0);

        ex(t.stats, "DELETE FROM sessions");
        snprintf(sql, sizeof sql,
                 "INSERT INTO sessions (book_id,start_time,end_time,active_seconds)"
                 " VALUES (7, %ld, %ld, 120), (7, %ld, %ld, 120), (7, %ld, %ld, 30)",
                 d0, d0, d1, d1, d2, d2);
        ex(t.stats, sql);
        assert(stats_overall(t.stats, &o) == 0);
        assert(o.streak_days == 2);
    }

    tracker_close(&t);
    sqlite3_close(exp);
    unlink(ST_DB ".premigrate");
    printf("all tracker tests ok\n");
    return 0;
}
````

## File: qt/qml/main.qml
````
import QtQuick
import QtQuick.Window
import com.pocketbook.controls
import "."

Window {
    id: root

    visible: true
    width: screenW
    height: screenH - panelH
    color: GlobalValues.defaultBackgroundColor
    title: "BeyondStats"

    function dismissTopDialog() {
        if (restartDialog.visible) {
            restartDialog.dismiss()
            return true
        }
        if (updateDialog.visible) {
            updateDialog.dismiss()
            return true
        }
        if (settingsDialog.visible) {
            settingsDialog.dismiss()
            return true
        }
        if (dayDialog.visible) {
            dayDialog.dismiss()
            return true
        }
        if (completedBookDialog.visible) {
            completedBookDialog.dismiss()
            return true
        }
        return false
    }

    AppHeader {
        id: appHeader

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right

        title: root.title
        onClose: Qt.quit()

        Rectangle {
            width: GlobalValues.defaultListItemHeight
            height: GlobalValues.defaultListItemHeight
            radius: width / 2
            color: settingsTap.pressed
                   ? GlobalValues.defaultTextColor : "transparent"

            Canvas {
                anchors.centerIn: parent
                width: parent.width * 0.45
                height: parent.height * 0.45
                property bool inv: settingsTap.pressed
                onInvChanged: requestPaint()
                onPaint: {
                    var ctx = getContext("2d");
                    ctx.clearRect(0, 0, width, height);
                    ctx.fillStyle = inv
                        ? GlobalValues.defaultBackgroundColor
                        : GlobalValues.defaultTextColor;
                    var barH = Math.max(Math.round(height / 10), 1);
                    var gap = (height - 3 * barH) / 2;
                    for (var i = 0; i < 3; i++)
                        ctx.fillRect(0, i * (barH + gap), width, barH);
                }
            }

            TapHandler {
                id: settingsTap
                onTapped: {
                    settingsDialog.refresh()
                    settingsDialog.visible = true
                }
            }
        }
    }

    // Firmware-style tab bar: four large zones, active tab underlined.
    Item {
        id: tabBar

        anchors.top: appHeader.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: GlobalValues.defaultListItemHeight

        property int current: 0
        onCurrentChanged: {
            if (dayDialog.visible)
                dayDialog.dismiss()
            if (completedBookDialog.visible)
                completedBookDialog.dismiss()
        }

        Row {
            anchors.fill: parent

            Repeater {
                model: [Tr.t("Übersicht", "Overview"), Tr.t("Serie", "Streak"),
                        Tr.t("Kalender", "Calendar"),
                        Tr.t("Beendet", "Completed")]

                Item {
                    required property string modelData
                    required property int index

                    width: tabBar.width / 4
                    height: tabBar.height

                    StyledText {
                        anchors.centerIn: parent
                        styledFont: index === tabBar.current
                                    ? FontStyles.BodyLBold : FontStyles.BodyL
                        color: index === tabBar.current
                               ? GlobalValues.defaultTextColor
                               : GlobalValues.defaultDisabledTextColor
                        text: modelData
                    }

                    Rectangle {
                        visible: index === tabBar.current
                        anchors.bottom: parent.bottom
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: parent.width * 0.55
                        height: Global.dp(4)
                        color: GlobalValues.defaultTextColor
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: tabBar.current = index
                    }
                }
            }
        }

        Rectangle {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            height: GlobalValues.defaultSolidSeparatorThickness
            color: GlobalValues.defaultBorderColor
        }
    }

    FocusScope {
        anchors.top: tabBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        focus: true

        Keys.onPressed: function (event) {
            if (event.key === Qt.Key_Home) {
                event.accepted = true;
                Qt.quit();
            } else if (event.key === Qt.Key_Back || event.key === Qt.Key_Escape) {
                event.accepted = true;
                if (!root.dismissTopDialog())
                    Qt.quit();
            }
        }

        OverviewTab {
            anchors.fill: parent
            visible: tabBar.current === 0
        }

        StreakTab {
            anchors.fill: parent
            visible: tabBar.current === 1
        }

        CalendarTab {
            anchors.fill: parent
            visible: tabBar.current === 2
            onDaySelected: function (year, month, day, title, entry) {
                dayDialog.year = year;
                dayDialog.month = month;
                dayDialog.day = day;
                dayDialog.title = title;
                dayDialog.entry = entry;
                dayDialog.visible = true;
            }
        }

        CompletedTab {
            anchors.fill: parent
            visible: tabBar.current === 3
            onBookSelected: function (book) {
                completedBookDialog.book = book;
                completedBookDialog.title = Tr.t("Buchdetails", "Book details");
                completedBookDialog.visible = true;
            }
        }
    }

    Connections {
        target: stats

        function onUpdateChanged() {
            if (stats.updateState === "available" && !settingsDialog.visible)
                updateDialog.visible = true
        }

        function onDataChanged() {
            if (dayDialog.visible && dayDialog.year > 0 && dayDialog.month > 0
                    && dayDialog.day > 0) {
                var mData = stats.month(dayDialog.year, dayDialog.month)
                if (stats.lastError === "" && mData && mData.days) {
                    var updated = mData.days[dayDialog.day - 1]
                    if (updated && (updated.secs || 0) > 0) {
                        var dateLabel = Tr.de
                            ? (dayDialog.day + ". " + Tr.monthsFull[dayDialog.month - 1])
                            : (Tr.monthsFull[dayDialog.month - 1] + " " + dayDialog.day)
                        dayDialog.title = dateLabel + "  ·  " + Tr.fmtHM(updated.secs)
                        dayDialog.entry = updated
                    } else {
                        dayDialog.dismiss()
                    }
                }
            }
            if (!completedBookDialog.visible)
                return
            var refreshed = stats.completedBooks()
            if (stats.lastError !== "")
                return
            var wanted = String(completedBookDialog.book.bookId || "")
            for (var i = 0; i < refreshed.length; ++i) {
                if (String(refreshed[i].bookId || "") === wanted) {
                    completedBookDialog.book = refreshed[i]
                    completedBookDialog.title = Tr.t("Buchdetails", "Book details")
                    return
                }
            }
            completedBookDialog.dismiss()
        }
    }

    PanelDialog {
        id: updateDialog

        title: Tr.t("Neue Version verfügbar", "New version available")

        StyledText {
            width: parent.width
            styledFont: FontStyles.Body
            color: GlobalValues.defaultTextColor
            wrapMode: Text.Wrap
            text: Tr.t("Neue Version (%1) verfügbar.\n\nLink:\ngithub.com/Lithexf/BeyondStats",
                       "New version (%1) is available.\n\nCheck the following link:\ngithub.com/Lithexf/BeyondStats").arg(stats.latestVersion)
        }

        footer: Rectangle {
            width: parent.width
            height: Global.dp(48)
            color: GlobalValues.defaultTextColor

            StyledText {
                anchors.centerIn: parent
                styledFont: FontStyles.BodyLBold
                color: GlobalValues.defaultBackgroundColor
                text: Tr.t("Schließen", "Close")
            }

            MouseArea {
                anchors.fill: parent
                onClicked: updateDialog.dismiss()
            }
        }
    }

    PanelDialog {
        id: restartDialog
        z: 11

        title: Tr.t("Neustart erforderlich", "Restart required")

        Row {
            width: parent.width
            spacing: Global.dp(16)

            Rectangle {
                width: Global.dp(44)
                height: width
                radius: width / 2
                color: "transparent"
                border.width: GlobalValues.dialogBorderWidth
                border.color: GlobalValues.defaultTextColor

                StyledText {
                    anchors.centerIn: parent
                    styledFont: FontStyles.Heading3
                    color: GlobalValues.defaultTextColor
                    text: "?"
                }
            }

            StyledText {
                width: parent.width - Global.dp(60)
                styledFont: FontStyles.Body
                color: GlobalValues.defaultTextColor
                wrapMode: Text.Wrap
                text: Tr.t(
                    "Autostart ist ausgeschaltet. Starte den Reader neu, damit Bücher direkt im Stock-Reader geöffnet werden und der G-Sensor wieder funktioniert.",
                    "Autostart is off. Restart the reader so books open directly in the stock reader and G-sensor rotation works again.")
            }
        }

        Row {
            width: parent.width
            spacing: Global.dp(12)

            Rectangle {
                width: (parent.width - parent.spacing) / 2
                height: Global.dp(48)
                color: GlobalValues.defaultTextColor

                StyledText {
                    anchors.centerIn: parent
                    styledFont: FontStyles.BodyLBold
                    color: GlobalValues.defaultBackgroundColor
                    text: Tr.t("Jetzt neu starten", "Restart now")
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: stats.rebootDevice()
                }
            }

            Rectangle {
                width: (parent.width - parent.spacing) / 2
                height: Global.dp(48)
                color: GlobalValues.defaultBackgroundColor
                border.width: GlobalValues.dialogBorderWidth
                border.color: GlobalValues.defaultTextColor

                StyledText {
                    anchors.centerIn: parent
                    styledFont: FontStyles.BodyLBold
                    color: GlobalValues.defaultTextColor
                    text: Tr.t("Später", "Later")
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: restartDialog.dismiss()
                }
            }
        }
    }

    PanelDialog {
        id: settingsDialog

        title: Tr.t("Einstellungen", "Settings")
        property var status: ({ enabled: false, available: false, message: "" })

        function refresh() {
            status = stats.autostartStatus()
        }

        function updateStatusText() {
            if (stats.updateState === "checking")
                return Tr.t("Suche nach neuer Version …", "Checking for new version …")
            if (stats.updateState === "available")
                return Tr.t("Neue Version auf GitHub: ", "New version on GitHub: ")
                       + stats.latestVersion
            if (stats.updateState === "current")
                return Tr.t("BeyondStats ist aktuell.", "BeyondStats is up to date.")
            if (stats.updateState !== "error")
                return Tr.t("Noch nicht geprüft.", "Not checked yet.")
            if (stats.updateErrorKey === "network" || stats.updateError === -1)
                return Tr.t("Keine WLAN-Verbindung.", "No Wi-Fi connection.")
            if (stats.updateErrorKey === "download" || stats.updateError === -2)
                return Tr.t("Prüfung fehlgeschlagen.", "Update check failed.")
            if (stats.updateErrorKey === "response" || stats.updateError === -3)
                return Tr.t("Release-Antwort ungültig.", "Invalid release response.")
            if (stats.updateErrorKey === "unsupported" || stats.updateError === -7)
                return Tr.t("Diese Firmware unterstützt WLAN-Prüfungen nicht.",
                            "This firmware does not support Wi-Fi update checks.")
            if (stats.updateErrorKey === "settings")
                return Tr.t("Update-Einstellung konnte nicht gespeichert werden.",
                            "Could not save update setting.")
            return Tr.t("Prüfung fehlgeschlagen.", "Update check failed.")
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyLBold
            color: GlobalValues.defaultTextColor
            text: Tr.t("Tracking", "Tracking")
        }

        SettingsBitmapTextSwitcher {
            width: parent.width
            height: GlobalValues.defaultListItemHeight
            title: Tr.t("Autostart", "Autostart")
            switch_value: settingsDialog.status.enabled === true
            enabled: settingsDialog.status.available === true
                     || settingsDialog.status.enabled === true
            opacity: enabled ? 1 : 0.45

            onAction: {
                var wanted = !settingsDialog.status.enabled
                settingsDialog.status = stats.setAutostartEnabled(wanted)
                if (settingsDialog.status.enabled === wanted && !wanted) {
                    restartDialog.visible = true
                }
            }
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: settingsDialog.status.thirdPartyReader !== 0
                ? settingsDialog.status.enabled === true
                  ? Tr.t("Der andere Reader bleibt Standard. Der BeyondStats-Handler ist zusätzlich vor dem Stock-Reader installiert.",
                         "The other reader remains the default. The BeyondStats handler is also installed before the stock reader.")
                  : Tr.t("Der andere Reader bleibt Standard. Beim Aktivieren bleibt seine Zuordnung unverändert.",
                         "The other reader remains the default. Enabling leaves its association unchanged.")
                : settingsDialog.status.enabled === true
                  ? Tr.t("Tracking startet automatisch bei EPUB, FB2 und CBZ. Auf manchen Geräten kann dadurch die G-Sensor-Drehung im Reader ausfallen.",
                         "Tracking starts automatically for EPUB, FB2, and CBZ. On some devices this can disable G-sensor rotation in the reader.")
                  : Tr.t("Öffne BeyondStats einmal nach jedem Neustart, um Tracking zu starten. Bücher öffnen direkt im Stock-Reader und die G-Sensor-Drehung bleibt verfügbar.",
                         "Open BeyondStats once after each restart to start tracking. Books open directly in the stock reader and G-sensor rotation remains available.")
        }

        StyledText {
            readonly property bool isThirdPartyNote:
                settingsDialog.status.thirdPartyReader !== 0
            visible: settingsDialog.status.message !== ""
                     && (!isThirdPartyNote || settingsDialog.status.enabled !== true)
            width: parent.width
            styledFont: FontStyles.BodyS
            color: isThirdPartyNote
                   ? GlobalValues.defaultDisabledTextColor
                   : GlobalValues.defaultTextColor
            wrapMode: Text.Wrap
            text: settingsDialog.status.thirdPartyReader === 1
                ? Tr.t("KOReader ist eingetragen. Beim Aktivieren bleibt KOReader Standard.",
                       "KOReader is registered. Enabling keeps it as the default.")
                : settingsDialog.status.thirdPartyReader === 2
                ? Tr.t("Ein anderer Reader ist eingetragen. Beim Aktivieren bleibt er Standard.",
                       "Another reader is registered. Enabling keeps it as the default.")
                : Tr.t("Grund: ", "Reason: ") + settingsDialog.status.message
        }

        Rectangle {
            width: parent.width
            height: GlobalValues.defaultSolidSeparatorThickness
            color: GlobalValues.defaultBorderColor
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyLBold
            color: GlobalValues.defaultTextColor
            text: Tr.t("Updates", "Updates")
        }

        SettingsBitmapTextSwitcher {
            width: parent.width
            height: GlobalValues.defaultListItemHeight
            title: Tr.t("Automatisch nach Updates suchen",
                        "Check for updates automatically")
            switch_value: stats.automaticUpdates
            onAction: stats.setAutomaticUpdates(!stats.automaticUpdates)
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: Tr.t(
                "Prüft beim Start über bekanntes WLAN, ob eine neue Version auf GitHub verfügbar ist.",
                "Checks on launch over known Wi-Fi whether a new version is available on GitHub.")
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            text: Tr.t("Installiert: ", "Installed: ")
                  + (stats.currentVersion === "" ? "–" : stats.currentVersion)
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyS
            color: stats.updateState === "error"
                   ? GlobalValues.defaultTextColor
                   : GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: settingsDialog.updateStatusText()
        }

        Rectangle {
            property bool busy: stats.updateBusy
                                || stats.updateState === "checking"
            width: parent.width
            height: Global.dp(48)
            color: GlobalValues.defaultBackgroundColor
            border.width: GlobalValues.dialogBorderWidth
            border.color: busy ? GlobalValues.defaultDisabledTextColor
                               : GlobalValues.defaultTextColor

            StyledText {
                anchors.centerIn: parent
                styledFont: FontStyles.BodyLBold
                color: parent.busy ? GlobalValues.defaultDisabledTextColor
                                   : GlobalValues.defaultTextColor
                text: Tr.t("Jetzt prüfen", "Check now")
            }

            MouseArea {
                anchors.fill: parent
                enabled: !parent.busy
                onClicked: stats.checkForUpdates()
            }
        }
    }

    // Day dialog: covers side by side, only the reading time per book below;
    // total time is in the title row.
    PanelDialog {
        id: dayDialog

        property int year: 0
        property int month: 0
        property int day: 0
        property var entry: ({ secs: 0, books: [] })

        Flow {
            width: parent.width
            spacing: Global.dp(16)

            Repeater {
                model: dayDialog.entry.books || []

                Column {
                    required property var modelData
                    spacing: Global.dp(6)

                    Item {
                        width: Global.dp(100)
                        height: Global.dp(150)

                        Image {
                            id: dayDlgCover
                            readonly property string coverUrl: modelData.coverUrl || ""
                            anchors.fill: parent
                            source: coverUrl !== ""
                                    ? (stats.inverted
                                       ? "image://inverted-cover/" + encodeURIComponent(coverUrl)
                                       : coverUrl)
                                    : ""
                            visible: coverUrl !== "" && status === Image.Ready
                            sourceSize: Qt.size(Math.ceil(width), Math.ceil(height))
                            fillMode: Image.PreserveAspectFit
                        }

                        Rectangle {
                            visible: !dayDlgCover.visible
                            anchors.fill: parent
                            color: "transparent"
                            border.width: 1
                            border.color: GlobalValues.defaultBorderColor

                            StyledText {
                                anchors.centerIn: parent
                                styledFont: FontStyles.Heading3
                                color: GlobalValues.defaultDisabledTextColor
                                text: (modelData.title || "?").charAt(0)
                            }
                        }
                    }

                    StyledText {
                        anchors.horizontalCenter: parent.horizontalCenter
                        styledFont: FontStyles.BodyS
                        color: GlobalValues.defaultTextColor
                        text: Tr.fmtHM(modelData.secs)
                    }
                }
            }
        }
    }

    // Completed-book detail: cover, title, author, calendar days spent from
    // start to finish, total reading time, and qualifying session count.
    PanelDialog {
        id: completedBookDialog

        property var book: ({})

        Row {
            width: parent.width
            spacing: Global.dp(20)

            Item {
                width: Global.dp(110)
                height: Global.dp(156)

                Image {
                    id: completedDetailCover
                    readonly property string coverUrl: completedBookDialog.book.coverUrl || ""
                    anchors.fill: parent
                    source: coverUrl !== ""
                            ? (stats.inverted
                               ? "image://inverted-cover/" + encodeURIComponent(coverUrl)
                               : coverUrl)
                            : ""
                    visible: coverUrl !== "" && status === Image.Ready
                    sourceSize: Qt.size(Math.ceil(width), Math.ceil(height))
                    fillMode: Image.PreserveAspectFit
                }

                Rectangle {
                    visible: !completedDetailCover.visible
                    anchors.fill: parent
                    color: "transparent"
                    border.width: Global.dp(1)
                    border.color: GlobalValues.defaultBorderColor

                    StyledText {
                        anchors.centerIn: parent
                        styledFont: FontStyles.Heading2
                        color: GlobalValues.defaultDisabledTextColor
                        text: (completedBookDialog.book.title || "?").charAt(0)
                    }
                }
            }

            Column {
                width: parent.width - Global.dp(110) - Global.dp(20)
                spacing: Global.dp(8)

                StyledText {
                    width: parent.width
                    styledFont: FontStyles.Heading4
                    color: GlobalValues.defaultTextColor
                    wrapMode: Text.Wrap
                    text: completedBookDialog.book.title || ""
                }

                StyledText {
                    visible: (completedBookDialog.book.author || "") !== ""
                    width: parent.width
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultDisabledTextColor
                    wrapMode: Text.Wrap
                    text: completedBookDialog.book.author || ""
                }

                StyledText {
                    width: parent.width
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultTextColor
                    text: Tr.t("Benötigte Tage: ", "Days spent: ")
                          + ((completedBookDialog.book.daysSpent || 0) > 0
                             ? completedBookDialog.book.daysSpent : "—")
                }

                StyledText {
                    width: parent.width
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultTextColor
                    text: Tr.t("Lesezeit: ", "Time spent reading: ")
                          + Tr.fmtHM(completedBookDialog.book.totalSecs || 0)
                }

                StyledText {
                    width: parent.width
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultTextColor
                    text: Tr.t("Lesesitzungen: ", "Sessions spent reading: ")
                          + (completedBookDialog.book.sessionCount || 0)
                }
            }
        }
    }
}
````

## File: .gitignore
````
# Build output
build*/
*.app
!packaging/BeyondStats.app
!to_install/live/BeyondStats.app
!to_install/archive/beyondstats-v1.5.6-fork.59/BeyondStats.app
!to_install/archive/original-upstream-v1.4.5/BetterStats.app

# The upstream reference is tracked as the official ZIP + text metadata. Its
# extracted ELF copies stay local because GitHub push protection false-positives
# on OAuth strings embedded in those upstream binaries.
to_install/archive/original-upstream-v1.4.5/betterstats/releases/*/betterstats-*

# Fetched by `make sdk` (see BUILDING.md)
third_party/pocketbook-sdk-qt6/
third_party/pocketbook-sdk-hardfp/


# macOS
.DS_Store

# scratch
*.tmp

# Private design references (personal screenshots)
references/

# Community feedback (not in repo)
community/
````

## File: VERSION
````
f90
````

## File: qt/src/stats_bridge.cpp
````cpp
#include "stats_bridge.h"

#include <cstdio>
#include <functional>
#include <limits>
#include <memory>
#include <utility>

#include <QCoreApplication>
#include <QDateTime>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

#include "inkview_bridge.h"
#include "installer.h"

extern "C" {
#include "daemon.h"
#include "stats_model.h"
}

namespace {

constexpr int kUpdateErrSettings = -101;

/* QThread::create() routes through std::async/std::future. On the armel
 * softfp target that instantiates futex symbols which the device's libstdc++
 * does not export. A plain QThread subclass keeps the same worker-thread
 * behavior without depending on that C++ runtime path. */
class FunctionThread final : public QThread {
public:
    explicit FunctionThread(std::function<void()> function)
        : function_(std::move(function)) {}

protected:
    void run() override { function_(); }

private:
    std::function<void()> function_;
};

QString coverUrl(const char *path)
{
    return path && *path ? QUrl::fromLocalFile(QString::fromUtf8(path)).toString()
                         : QString();
}

QVariantMap bookMap(const bs_book &book)
{
    QVariantMap out;
    out[QStringLiteral("title")] = QString::fromUtf8(book.title);
    out[QStringLiteral("coverUrl")] = coverUrl(book.cover_path);
    out[QStringLiteral("secs")] = qlonglong(book.seconds);
    if (*book.date) {
        const QString iso = QString::fromLatin1(book.date);
        if (iso.length() == 10 && iso.at(4) == QLatin1Char('-')
            && iso.at(7) == QLatin1Char('-')) {
            out[QStringLiteral("dateStr")] = iso.mid(8, 2) + QLatin1Char('.')
                + iso.mid(5, 2) + QLatin1Char('.');
        }
    }
    return out;
}

QVariantMap currentBookMap(const bs_current_book &b)
{
    QVariantMap m;
    m[QStringLiteral("bookId")] = qlonglong(b.book_id);
    m[QStringLiteral("ok")] = b.ok != 0;
    m[QStringLiteral("title")] = QString::fromUtf8(b.title);
    m[QStringLiteral("author")] = QString::fromUtf8(b.author);
    m[QStringLiteral("percent")] = b.percent;
    m[QStringLiteral("completed")] = b.completed != 0;
    m[QStringLiteral("coverUrl")] = coverUrl(b.cover_path);
    const qlonglong raw = qMax<qlonglong>(0, b.book_seconds);
    const qlonglong prior = qMax<qlonglong>(0, b.prior_seconds);
    const qlonglong maxVal = std::numeric_limits<qlonglong>::max();
    m[QStringLiteral("bookSecs")] = raw;
    m[QStringLiteral("priorSecs")] = prior;
    m[QStringLiteral("totalSecs")] = (raw > maxVal - prior) ? maxVal : (raw + prior);
    m[QStringLiteral("leftSecs")] = qMax<qlonglong>(0, b.left_seconds);
    m[QStringLiteral("todaySecs")] = qMax(0, b.today_seconds);
    m[QStringLiteral("readingDays")] = qMax(0, b.reading_days);
    m[QStringLiteral("daysSpent")] = qMax(0, b.days_spent);
    m[QStringLiteral("sessionCount")] = qMax(0, b.session_count);
    m[QStringLiteral("avgSessionMin")] = qMax(0.0, b.avg_session_min);
    m[QStringLiteral("pagesPerMin")] = qMax(0.0, b.pages_per_min);
    return m;
}

QVariantMap autostartMap(const AutostartStatus &status)
{
    QVariantMap out;
    out[QStringLiteral("enabled")] = status.enabled;
    out[QStringLiteral("available")] = status.available;
    out[QStringLiteral("thirdPartyReader")] = status.thirdPartyReader;
    out[QStringLiteral("message")] = status.message;
    return out;
}

} // namespace

StatsBridge::StatsBridge(QObject *parent) : QObject(parent)
{
    bs_error error{};
    if (bs_context_open(&context_, stats_db_path(), explorer_db_path(), &error) != 0) {
        context_ = nullptr;
        recordError("bs_context_open", error.code, error.message);
        openError_ = lastError_;
    }
    bs_update_read_current(&update_);
    inverted_ = isScreenInverted();
    setupDataWatcher();
    inversionTimer_ = new QTimer(this);
    connect(inversionTimer_, &QTimer::timeout, this, [this] {
        bool now = isScreenInverted();
        if (now != inverted_) {
            inverted_ = now;
            emit invertedChanged();
        }
        if (!hasActiveDataWatch())
            checkDataModified();
    });
    inversionTimer_->start(2000);
}

StatsBridge::~StatsBridge()
{
    if (inversionTimer_)
        inversionTimer_->stop();
    if (debounceTimer_)
        debounceTimer_->stop();
    if (watcher_) {
        watcher_->disconnect(this);
        const QStringList files = watcher_->files();
        if (!files.isEmpty())
            watcher_->removePaths(files);
        const QStringList dirs = watcher_->directories();
        if (!dirs.isEmpty())
            watcher_->removePaths(dirs);
    }
    if (updateWorker_) {
        updateWorker_->disconnect(this);
        if (updateWorker_->isRunning())
            updateWorker_->wait(12000);
    }
    if (context_)
        bs_context_close(context_);
}

void StatsBridge::setLastError(const QString &message)
{
    if (lastError_ == message)
        return;
    lastError_ = message;
    emit lastErrorChanged();
}

void StatsBridge::clearLastError()
{
    if (!context_)
        return;
    setLastError(QString());
}

void StatsBridge::recordError(const char *op, int code, const char *message)
{
    const QString msg = (message && *message)
        ? QString::fromUtf8(message)
        : QStringLiteral("Database error (%1)").arg(code);
    std::fprintf(stderr, "beyondstats: %s failed (code %d): %s\n",
                 op, code, msg.toUtf8().constData());
    setLastError(msg);
}

QString StatsBridge::currentDataFingerprint() const
{
    const QString statsPath = QString::fromUtf8(stats_db_path());
    const QString explorerPath = QString::fromUtf8(explorer_db_path());
    const QStringList paths = {
        statsPath, statsPath + QStringLiteral("-wal"),
        explorerPath, explorerPath + QStringLiteral("-wal")
    };
    QString out;
    for (const QString &path : paths) {
        QFileInfo info(path);
        if (info.exists()) {
            out += QString::number(info.size()) + QLatin1Char(':')
                + QString::number(info.lastModified().toMSecsSinceEpoch())
                + QLatin1Char(';');
        } else {
            out += QStringLiteral("-;");
        }
    }
    return out;
}

void StatsBridge::refreshWatchedPaths()
{
    if (!watcher_)
        return;
    const QString statsPath = QString::fromUtf8(stats_db_path());
    const QString explorerPath = QString::fromUtf8(explorer_db_path());
    const QStringList candidates = {
        statsPath,
        statsPath + QStringLiteral("-wal"),
        QFileInfo(statsPath).absolutePath(),
        explorerPath,
        explorerPath + QStringLiteral("-wal"),
        QFileInfo(explorerPath).absolutePath()
    };
    const QStringList watchedFiles = watcher_->files();
    const QStringList watchedDirs = watcher_->directories();
    for (const QString &path : candidates) {
        if (path.isEmpty() || !QFileInfo::exists(path))
            continue;
        if (!watchedFiles.contains(path) && !watchedDirs.contains(path))
            watcher_->addPath(path);
    }
}

bool StatsBridge::isPathWatched(const QString &dbPath) const
{
    if (!watcher_ || dbPath.isEmpty())
        return false;
    const QStringList watchedFiles = watcher_->files();
    const QStringList watchedDirs = watcher_->directories();
    const QString dir = QFileInfo(dbPath).absolutePath();
    if (!watchedDirs.contains(dir))
        return false;
    if (QFileInfo::exists(dbPath) && !watchedFiles.contains(dbPath))
        return false;
    const QString walPath = dbPath + QStringLiteral("-wal");
    if (QFileInfo::exists(walPath) && !watchedFiles.contains(walPath))
        return false;
    return true;
}

bool StatsBridge::hasActiveDataWatch() const
{
    return isPathWatched(QString::fromUtf8(stats_db_path()))
        && isPathWatched(QString::fromUtf8(explorer_db_path()));
}

void StatsBridge::setupDataWatcher()
{
    dataFingerprint_ = currentDataFingerprint();
    watcher_ = new QFileSystemWatcher(this);
    debounceTimer_ = new QTimer(this);
    debounceTimer_->setSingleShot(true);
    debounceTimer_->setInterval(400);
    connect(debounceTimer_, &QTimer::timeout, this, &StatsBridge::checkDataModified);
    auto scheduleCheck = [this](const QString &) {
        refreshWatchedPaths();
        if (debounceTimer_)
            debounceTimer_->start();
    };
    connect(watcher_, &QFileSystemWatcher::fileChanged, this, scheduleCheck);
    connect(watcher_, &QFileSystemWatcher::directoryChanged, this, scheduleCheck);
    refreshWatchedPaths();
}

void StatsBridge::checkDataModified()
{
    refreshWatchedPaths();
    const QString fingerprint = currentDataFingerprint();
    if (fingerprint != dataFingerprint_) {
        dataFingerprint_ = fingerprint;
        emit dataChanged();
    }
}

QVariantMap StatsBridge::autostartStatus()
{
    return autostartMap(::autostartStatus());
}

QVariantMap StatsBridge::setAutostartEnabled(bool enabled)
{
    return autostartMap(::setAutostartEnabled(enabled));
}

void StatsBridge::rebootDevice()
{
    rebootPocketBook();
}

bool StatsBridge::inverted() const
{
    return inverted_;
}

bool StatsBridge::automaticUpdates() const
{
    return bs_update_auto_enabled();
}

QString StatsBridge::updateState() const
{
    return updateState_;
}

QString StatsBridge::currentVersion() const
{
    return QString::fromLatin1(update_.current_version);
}

QString StatsBridge::latestVersion() const
{
    return QString::fromLatin1(update_.latest_version);
}

int StatsBridge::updateError() const
{
    return update_.error;
}

QString StatsBridge::updateErrorKey() const
{
    switch (update_.error) {
    case BS_UPDATE_ERR_NETWORK:
        return QStringLiteral("network");
    case BS_UPDATE_ERR_DOWNLOAD:
        return QStringLiteral("download");
    case BS_UPDATE_ERR_RESPONSE:
        return QStringLiteral("response");
    case BS_UPDATE_ERR_INSTALL:
        return QStringLiteral("install");
    case BS_UPDATE_ERR_UNSUPPORTED:
        return QStringLiteral("unsupported");
    case kUpdateErrSettings:
        return QStringLiteral("settings");
    default:
        return QString();
    }
}

QString StatsBridge::updateDetail() const
{
    return QString::fromUtf8(update_.detail);
}

bool StatsBridge::updateBusy() const
{
    return updateBusy_;
}

QString StatsBridge::lastError() const
{
    return lastError_;
}

void StatsBridge::setUpdateState(const char *state)
{
    updateState_ = QString::fromLatin1(state);
    emit updateChanged();
}

void StatsBridge::setAutomaticUpdates(bool enabled)
{
    if (bs_update_set_auto_enabled(enabled) != 0) {
        std::fprintf(stderr, "beyondstats: could not save automatic update setting\n");
        if (!updateBusy_) {
            update_.error = kUpdateErrSettings;
            qstrncpy(update_.detail, "Could not save update setting",
                     sizeof(update_.detail));
            setUpdateState("error");
        } else {
            emit updateChanged();
        }
        return;
    }
    if (!updateBusy_ && updateState_ == QLatin1String("error")
        && update_.error == kUpdateErrSettings) {
        update_.error = 0;
        update_.detail[0] = '\0';
        setUpdateState("idle");
        return;
    }
    emit updateChanged();
}

void StatsBridge::checkForUpdates()
{
    checkForUpdates(false);
}

void StatsBridge::checkForUpdates(bool automatic)
{
    if (updateBusy_)
        return;

    struct CheckResult {
        bs_update_info info{};
        int result = BS_UPDATE_ERR_NETWORK;
    };
    auto res = std::make_shared<CheckResult>();
    res->info = update_;
    res->info.error = 0;
    res->info.detail[0] = '\0';

    if (automatic) {
        if (!bs_update_network_connected())
            return;
    } else if (!bs_update_connect_prompt()) {
        update_.error = BS_UPDATE_ERR_NETWORK;
        qstrncpy(update_.detail, "Wi-Fi is not connected",
                 sizeof(update_.detail));
        setUpdateState("error");
        return;
    }

    updateBusy_ = true;
    if (!automatic) {
        setUpdateState("checking");
    } else {
        emit updateChanged();
    }

    QThread *worker = new FunctionThread([res] {
        res->result = bs_update_check(&res->info, BS_UPDATE_CONNECT_NONE);
    });
    updateWorker_ = worker;
    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    connect(worker, &QThread::finished, this, [this, res, automatic] {
        updateBusy_ = false;
        if (res->result == BS_UPDATE_AVAILABLE) {
            update_ = res->info;
            setUpdateState("available");
        } else if (res->result == BS_UPDATE_CURRENT) {
            update_ = res->info;
            setUpdateState("current");
        } else if (automatic) {
            std::fprintf(stderr,
                         "beyondstats: automatic update check failed (%d): %s\n",
                         res->info.error, res->info.detail);
            emit updateChanged();
        } else {
            update_ = res->info;
            setUpdateState("error");
        }
    }, Qt::QueuedConnection);
    worker->start();
}

void StatsBridge::automaticUpdate()
{
    if (updateBusy_)
        return;
    if (automaticUpdates())
        checkForUpdates(true);
}

QVariantMap StatsBridge::overall()
{
    if (!context_) {
        setLastError(openError_.isEmpty()
                         ? QStringLiteral("Database is not available")
                         : openError_);
        return {};
    }
    bs_overall stats{};
    bs_error error{};
    if (bs_load_overall(context_, &stats, &error) != 0) {
        recordError("bs_load_overall", error.code, error.message);
        return {};
    }
    clearLastError();
    QVariantMap out;
    out[QStringLiteral("todaySecs")] = stats.today_secs;
    out[QStringLiteral("avgSessionMin")] = stats.avg_session_min;
    out[QStringLiteral("pagesPerMin")] = stats.pages_per_min;
    out[QStringLiteral("totalHours")] = stats.total_hours;
    out[QStringLiteral("booksTotal")] = stats.books_total;
    out[QStringLiteral("booksFinished")] = stats.books_finished;
    out[QStringLiteral("finishedFrac")] = stats.finished_fraction;
    out[QStringLiteral("streakDays")] = stats.streak_days;
    return out;
}

QVariantList StatsBridge::readingBooks()
{
    if (!context_) {
        setLastError(openError_.isEmpty()
                         ? QStringLiteral("Database is not available")
                         : openError_);
        return {};
    }
    bs_reading_list list{};
    bs_error error{};
    if (bs_load_reading_books(context_, &list, &error) != 0) {
        recordError("bs_load_reading_books", error.code, error.message);
        return {};
    }
    clearLastError();
    QVariantList out;
    for (size_t i = 0; i < list.count; ++i)
        out.append(currentBookMap(list.books[i]));
    bs_reading_list_free(&list);
    return out;
}

QVariantList StatsBridge::completedBooks()
{
    if (!context_) {
        setLastError(openError_.isEmpty()
                         ? QStringLiteral("Database is not available")
                         : openError_);
        return {};
    }
    bs_reading_list list{};
    bs_error error{};
    if (bs_load_completed_books(context_, &list, &error) != 0) {
        recordError("bs_load_completed_books", error.code, error.message);
        return {};
    }
    clearLastError();
    QVariantList out;
    for (size_t i = 0; i < list.count; ++i)
        out.append(currentBookMap(list.books[i]));
    bs_reading_list_free(&list);
    return out;
}

QVariantMap StatsBridge::year(int value)
{
    if (!context_) {
        setLastError(openError_.isEmpty()
                         ? QStringLiteral("Database is not available")
                         : openError_);
        return {};
    }
    bs_year stats{};
    bs_error error{};
    if (bs_load_year(context_, value, &stats, &error) != 0) {
        recordError("bs_load_year", error.code, error.message);
        return {};
    }
    clearLastError();
    QVariantList heat;
    heat.reserve(stats.days);
    for (int i = 0; i < stats.days; ++i)
        heat.append(stats.heat[i]);
    QVariantMap out;
    out[QStringLiteral("heat")] = heat;
    out[QStringLiteral("startWeekday")] = stats.start_weekday;
    out[QStringLiteral("ndays")] = stats.days;
    out[QStringLiteral("daysRead")] = stats.days_read;
    out[QStringLiteral("currentStreak")] = stats.current_streak;
    out[QStringLiteral("bestStreak")] = stats.best_streak;
    out[QStringLiteral("bestStreakStart")] =
        QString::fromLatin1(stats.best_streak_start);
    out[QStringLiteral("monthDaysRead")] = stats.month_days_read;
    out[QStringLiteral("monthSecs")] = qlonglong(stats.month_seconds);
    out[QStringLiteral("monthHours")] = double(stats.month_seconds) / 3600.0;
    out[QStringLiteral("yearSecs")] = qlonglong(stats.year_seconds);
    out[QStringLiteral("yearHours")] = double(stats.year_seconds) / 3600.0;
    out[QStringLiteral("booksFinished")] = stats.books_finished;
    out[QStringLiteral("longestStreak")] = stats.longest_streak;
    out[QStringLiteral("longestStreakStart")] =
        QString::fromLatin1(stats.longest_streak_start);
    return out;
}

QVariantMap StatsBridge::month(int yearValue, int monthValue)
{
    if (!context_) {
        setLastError(openError_.isEmpty()
                         ? QStringLiteral("Database is not available")
                         : openError_);
        return {};
    }
    bs_month month{};
    bs_error error{};
    if (bs_load_month(context_, yearValue, monthValue, &month, &error) != 0) {
        recordError("bs_load_month", error.code, error.message);
        return {};
    }
    clearLastError();
    QVariantList days;
    for (int day = 0; day < month.days; ++day) {
        QVariantList books;
        for (size_t i = 0; i < month.day[day].book_count; ++i)
            books.append(bookMap(month.day[day].books[i]));
        QVariantMap entry;
        entry[QStringLiteral("secs")] = qlonglong(month.day[day].seconds);
        entry[QStringLiteral("books")] = books;
        days.append(entry);
    }
    QVariantMap out;
    out[QStringLiteral("ndays")] = month.days;
    out[QStringLiteral("firstWeekday")] = month.first_weekday;
    out[QStringLiteral("days")] = days;
    bs_month_free(&month);
    return out;
}
````

## File: FORK_CHANGES.md
````markdown
# BeyondStats — Changes from Upstream

*Compared with upstream BetterStats v1.4.5; current build: `BeyondStats-f90` (`f90`, commit `cdb8751`).*

- **New name: BeyondStats** — fully renamed app, launcher IDs/icons, release packages, executables, environment variables, and user-facing documents; reading history is migrated automatically from the old data directory.

- **New Completed shelf** — replaced the Year tab with a responsive cover grid with short 2–3 word titles beneath each cover and a full per-book detail popup on tap: full title, full author name, calendar days spent from start to finish, estimated total reading time (i have installed the app while i was 40% into a book, so i made function that is able to estimate the reading speed from before i had the app - meaning it can calculate the reading time, even if it wasnt recorded), and session count.
- **Truly per-book Overview** — today’s time, average session, and pages/hour follow the selected book; missing pace shows `—`, not another book’s speed.
- **Unified reading hours** — Streak’s month/year totals use the same completed-book estimate as the Completed tab, allocated across the dates actually read.
- **Smarter sessions** — midnight-split reads and brief interruptions (≤ 5 minutes, e.g. checking stats or Home) merge into one logical session, while sleep/lock breaks (> 5 minutes) cleanly start a new session even if the book stays open; reading days use deduplicated local dates. Sessions of 1 minute or more count as reading sessions, while shorter accidental openings (< 1 minute) are excluded from session counts and averages.
- **Launcher, actually working** — restored the app dispatcher, soft-/hard-float launch paths, Qt crash-loop fallback, a new launcher logo installed/repaired for both Qt and InkView, and automatic cleanup of stale `U_betterstats` launcher entries and `betterstats-handler.app` once `BetterStats.app` is deleted.
- **Check-only update notifications** — checks GitHub Releases when Wi-Fi is available and shows a closeable popup with the GitHub link when a newer version is available for manual USB installation (no in-app Wi-Fi downloads, installs, or release-notes dialogs).
- **More reliable tracking** — singleton daemon with automatic upgrade handoff (no reboot needed after USB updates), `CLOCK_BOOTTIME` presence timing across CPU suspend with a 5-minute page-turn gap cap, overnight-safe session breaks, migration backups, and fixes for phantom reading time.
- **Faster startup & library queries** — lazy-loaded Qt tabs, read-only UI database opens, and single-query Streak/Completed allocation instead of per-book N+1 queries.
- **Less fragile readers** — safer cover extraction for EPUB/FB2/CBZ, proper `.fb2.gz`, cache limits, and hardened ZIP handling.
- **UI fixes** — live data refresh (including open Calendar/Completed dialogs), reliable hit-testing, UTF-8 cover fallback initials, correct dark/inverted presentation, Overview bottom clearance / clipped scrolling above the bottom nav bar, and better Qt/InkView consistency.
- **Autostart without collateral damage** — preserves existing reader associations and recognizes KOReader/other handler setups.
- **Modern dependencies** — SQLite 3.55.0 and miniz 3.1.2.
- **Real quality gates** — local `make check` target running host tests, ASan/UBSan, regression tripwires, ASan cover-parser/validator/config fuzz smoke, and optional ShellCheck.
````

## File: inkview/main.c
````c
#include <inkview.h>

#include "app_icons.h"
#include "autostart.h"
#include "daemon.h"
#include "stats_model.h"
#include "updater.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>

#pragma weak ClearTimer
#pragma weak DrawApplicationCaption
#pragma weak DrawPanel
#pragma weak GetCaptionHeight
#pragma weak InitPanel
#pragma weak LoadPNG8
#pragma weak SetApplicationCaptionHeight
#pragma weak SetPanelType
#pragma weak IvGetScreenModeInversion
#pragma weak IvSetAppCapability

extern _Bool IvGetScreenModeInversion(void);
extern void IvSetAppCapability(int caps);

enum { TAB_OVERVIEW, TAB_STREAK, TAB_CALENDAR, TAB_COMPLETED, TAB_COUNT };
enum {
    DIALOG_NONE,
    DIALOG_DAY,
    DIALOG_COMPLETED,
    DIALOG_SETTINGS
};
enum {
    UPDATE_IDLE,
    UPDATE_AVAILABLE,
    UPDATE_CURRENT,
    UPDATE_ERROR
};

typedef struct {
    bs_context *context;
    bs_error error;
    bs_overall overall;
    bs_reading_list reading;
    int book_idx;
    bs_year year;
    bs_month month;
    bs_reading_list completed;
    int completed_page;
    bs_autostart_status autostart;
    bs_update_info update;
    int update_state;
    ifont *tiny;
    ifont *small;
    ifont *body;
    ifont *heading;
    ifont *metric;
    ifont *large;
    int width;
    int height;
    int content_height;
    int caption_height;
    int tab_height;
    int tab;
    int current_year;
    int current_month;
    int real_year;
    int real_month;
    int real_day;
    int calendar_year;
    int calendar_month;
    int german;
    int loaded_tab;
    int dialog;
    int dialog_index;
    int64_t dialog_book_id;
    int dialog_scroll;
    int auto_update_scheduled;
    int data_watch_scheduled;
    int exiting;
    unsigned long long data_sig;
    int heatmap_scroll;
    int heatmap_auto_scrolled;
    int heatmap_active_day;
} app_state;

typedef struct {
    int margin;
    int view_x;
    int view_w;
    int header_y;
    int header_h;
    int prev_x;
    int next_x;
    int btn_w;
    int grid_y;
    int grid_h;
    int label_h;
    int track_y;
    int cell;
    int gap;
    int total_weeks;
    int content_w;
    int max_scroll;
    int legend_y;
} streak_heatmap_layout;

typedef struct {
    int x;
    int y;
    int w;
    int h;
    int close_x;
    int close_y;
    int close_w;
    int close_h;
    int columns;
    int visible_rows;
    int total_rows;
    int tiles_top;
    int footer_h;
    int content_h;
} dialog_layout;

typedef struct {
    int x;
    int y;
    int w;
    int h;
    int close_x;
    int close_y;
    int close_w;
    int close_h;
    int tracking_y;
    int autostart_y;
    int autostart_desc_y;
    int autostart_desc_h;
    int sep_y;
    int updates_y;
    int update_y;
    int update_hint_y;
    int update_hint_h;
    int version_y;
    int status_y;
    int status_h;
    int row_h;
    int check_y;
    int check_h;
} settings_dialog_layout;

#define COVER_CACHE_SLOTS 32

typedef struct {
    char path[BS_PATH_MAX];
    int width;
    int height;
    ibitmap *bitmap;
    unsigned long long last_used;
} cover_cache_entry;

static app_state app;
static cover_cache_entry cover_cache[COVER_CACHE_SLOTS];
static unsigned long long cover_cache_tick;

static const char *months_de[] =
    {"Jan", "Feb", "Mär", "Apr", "Mai", "Jun", "Jul", "Aug", "Sep", "Okt", "Nov", "Dez"};
static const char *months_en[] =
    {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
static const char *months_full_de[] =
    {"Januar", "Februar", "März", "April", "Mai", "Juni", "Juli", "August",
     "September", "Oktober", "November", "Dezember"};
static const char *months_full_en[] =
    {"January", "February", "March", "April", "May", "June", "July", "August",
     "September", "October", "November", "December"};
static const char *weekdays_de[] = {"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"};
static const char *weekdays_en[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
static const char *tabs_de[] = {"Übersicht", "Serie", "Kalender", "Beendet"};
static const char *tabs_en[] = {"Overview", "Streak", "Calendar", "Completed"};

static int imin(int a, int b)
{
    return a < b ? a : b;
}

static int imax(int a, int b)
{
    return a > b ? a : b;
}

static int dp(int logical)
{
    int base = imin(app.width, app.height);
    if (base <= 0)
        base = 632;
    return (logical * base + 316) / 632;
}

static const char *tr(const char *de, const char *en)
{
    return app.german ? de : en;
}

static const char *month_name(int month)
{
    if (month < 1 || month > 12)
        month = 1;
    return app.german ? months_de[month - 1] : months_en[month - 1];
}

static const char *month_full_name(int month)
{
    if (month < 1 || month > 12)
        month = 1;
    return app.german ? months_full_de[month - 1] : months_full_en[month - 1];
}

static int64_t add_i64_sat(int64_t a, int64_t b)
{
    if (a < 0)
        a = 0;
    if (b < 0)
        b = 0;
    return a > INT64_MAX - b ? INT64_MAX : a + b;
}

static void format_time(int64_t seconds, char out[32])
{
    if (seconds < 0)
        seconds = 0;
    int64_t hours = seconds / 3600;
    int minutes = (int)((seconds % 3600) / 60);
    if (hours)
        snprintf(out, 32, "%lldh %02dm", (long long)hours, minutes);
    else
        snprintf(out, 32, "%d %s", minutes, tr("Min", "min"));
}

static void set_font(ifont *font, int color)
{
    SetFont(font, color);
}

static void draw_dialog_border(int x, int y, int w, int h)
{
    int border = imax(2, dp(2));
    FillArea(x, y, w, border, BLACK);
    FillArea(x, y + h - border, w, border, BLACK);
    FillArea(x, y, border, h, BLACK);
    FillArea(x + w - border, y, border, h, BLACK);
}

static void text(int x, int y, int width, int height, const char *value,
                 int flags)
{
    DrawTextRect(x, y, width, height, value ? value : "", flags);
}

static void fill_circle(int center_x, int center_y, int radius, int color)
{
    int y;
    int radius_squared = radius * radius;
    for (y = -radius; y <= radius; ++y) {
        int x = radius;
        while (x > 0 && x * x + y * y > radius_squared)
            --x;
        FillArea(center_x - x, center_y + y, x * 2 + 1, 1, color);
    }
}

static void draw_circle(int center_x, int center_y, int radius, int color)
{
    int steps = 72;
    double step = 2 * 3.14159265358979323846 / steps;
    for (int i = 0; i < steps; ++i) {
        double a = i * step;
        DrawLine(center_x + (int)(cos(a) * radius),
                 center_y + (int)(sin(a) * radius),
                 center_x + (int)(cos(a + step) * radius),
                 center_y + (int)(sin(a + step) * radius), color);
    }
}

static void fill_round_rect(int x, int y, int width, int height,
                            int radius, int color)
{
    if (width <= 0 || height <= 0)
        return;
    radius = imin(radius, imin(width, height) / 2);
    if (radius <= 0) {
        FillArea(x, y, width, height, color);
        return;
    }
    FillArea(x + radius, y, width - radius * 2, height, color);
    FillArea(x, y + radius, width, height - radius * 2, color);
    fill_circle(x + radius, y + radius, radius, color);
    fill_circle(x + width - radius - 1, y + radius, radius, color);
    fill_circle(x + radius, y + height - radius - 1, radius, color);
    fill_circle(x + width - radius - 1, y + height - radius - 1, radius, color);
}

static void draw_settings_icon(int center_x, int center_y)
{
    int w = dp(18);
    int bar_h = dp(2);
    int gap = dp(5);
    int x = center_x - w / 2;
    int i;
    for (i = -1; i <= 1; ++i)
        FillArea(x, center_y + i * (bar_h + gap) - bar_h / 2,
                 w, bar_h, BLACK);
}

static void draw_home_icon(int center_x, int center_y)
{
    int size = dp(24);
    int roof_h = dp(10);
    int top = center_y - size / 2;
    int i;
    for (i = 0; i < roof_h; ++i) {
        int half = (i + 1) * size / (roof_h * 2);
        FillArea(center_x - half, top + i, half * 2, 1, BLACK);
    }
    int body_y = top + roof_h;
    FillArea(center_x - size / 2 + dp(3), body_y,
             size - dp(6), size - roof_h, BLACK);
    FillArea(center_x - dp(3), center_y + dp(4),
             dp(6), dp(8), WHITE);
}

static void draw_donut(int center_x, int center_y, int radius,
                       int thickness, double fraction)
{
    const double pi = 3.14159265358979323846;
    int inner = imax(0, radius - thickness);
    if (fraction < 0.0)
        fraction = 0.0;
    if (fraction > 1.0)
        fraction = 1.0;

    fill_circle(center_x, center_y, radius, 0xd8d8d8);
    if (fraction >= 1.0)
        fill_circle(center_x, center_y, radius, BLACK);
    if (inner > 0)
        fill_circle(center_x, center_y, inner, WHITE);

    if (fraction > 0.0 && fraction < 1.0) {
        double sweep = fraction * 2.0 * pi;
        int radius_squared = radius * radius;
        int inner_squared = inner * inner;
        for (int y = -radius; y <= radius; ++y) {
            int run_start = 0;
            int in_run = 0;
            for (int x = -radius; x <= radius; ++x) {
                int distance = x * x + y * y;
                int filled = distance <= radius_squared
                    && distance > inner_squared;
                if (filled) {
                    double angle = atan2((double)y, (double)x) + pi / 2.0;
                    if (angle < 0.0)
                        angle += 2.0 * pi;
                    filled = angle <= sweep;
                }
                if (filled && !in_run) {
                    run_start = x;
                    in_run = 1;
                } else if (!filled && in_run) {
                    FillArea(center_x + run_start, center_y + y,
                             x - run_start, 1, BLACK);
                    in_run = 0;
                }
            }
            if (in_run)
                FillArea(center_x + run_start, center_y + y,
                         radius - run_start + 1, 1, BLACK);
        }
    }
}

static void separator(int y)
{
    int margin = dp(28);
    DrawLine(margin, y, app.width - margin, y, BLACK);
}

static void free_cover_cache(void)
{
    int i;
    for (i = 0; i < COVER_CACHE_SLOTS; ++i) {
        free(cover_cache[i].bitmap);
        memset(&cover_cache[i], 0, sizeof(cover_cache[i]));
    }
    cover_cache_tick = 0;
}

static ibitmap *load_cover(const char *path, int width, int height)
{
    const char *dot;
    ibitmap *bitmap = NULL;
    int i;
    int victim = 0;
    if (!path || !*path || width <= 0 || height <= 0)
        return NULL;
    for (i = 0; i < COVER_CACHE_SLOTS; ++i) {
        if (cover_cache[i].bitmap
            && cover_cache[i].width == width
            && cover_cache[i].height == height
            && strcmp(cover_cache[i].path, path) == 0) {
            cover_cache[i].last_used = ++cover_cache_tick;
            return cover_cache[i].bitmap;
        }
    }
    dot = strrchr(path, '.');
    if (dot && (!strcasecmp(dot, ".jpg") || !strcasecmp(dot, ".jpeg")))
        bitmap = LoadJPEG(path, width, height, 100, 100, 0);
    else if (dot && !strcasecmp(dot, ".png"))
        bitmap = LoadPNG8
            ? LoadPNG8(path)
            : LoadPNGStretch(path, width, height, 0, DITHER_PATTERN);
    else
        bitmap = LoadBitmap(path);
    if (!bitmap)
        return NULL;

    for (i = 0; i < COVER_CACHE_SLOTS; ++i) {
        if (!cover_cache[i].bitmap) {
            victim = i;
            break;
        }
        if (cover_cache[i].last_used < cover_cache[victim].last_used)
            victim = i;
    }
    free(cover_cache[victim].bitmap);
    memset(&cover_cache[victim], 0, sizeof(cover_cache[victim]));
    snprintf(cover_cache[victim].path, sizeof(cover_cache[victim].path),
             "%s", path);
    cover_cache[victim].width = width;
    cover_cache[victim].height = height;
    cover_cache[victim].bitmap = bitmap;
    cover_cache[victim].last_used = ++cover_cache_tick;
    return bitmap;
}

static int is_screen_inverted(void)
{
    static int cached = 0;
    static int have_cache = 0;
    static time_t last_check = 0;
    static time_t cfg_mtime = 0;
    static off_t cfg_size = -1;
    static const char cfg_path[] = "/mnt/ext1/system/config/global.cfg";

    if (IvGetScreenModeInversion)
        return IvGetScreenModeInversion() ? 1 : 0;

    time_t now = time(NULL);
    if (have_cache && now >= last_check && (now - last_check) < 2)
        return cached;
    last_check = now;

    struct stat st;
    if (stat(cfg_path, &st) != 0) {
        cached = 0;
        have_cache = 1;
        cfg_mtime = 0;
        cfg_size = -1;
        return 0;
    }
    if (have_cache && st.st_mtime == cfg_mtime && st.st_size == cfg_size)
        return cached;

    int inverted = 0;
    FILE *file = fopen(cfg_path, "r");
    if (file) {
        char line[256];
        while (fgets(line, sizeof(line), file)) {
            char *p = line;
            while (*p == ' ' || *p == '\t')
                ++p;
            if (strncmp(p, "screen_mode_inverted", 20) == 0) {
                p += 20;
                while (*p == ' ' || *p == '\t')
                    ++p;
                if (*p == '=') {
                    ++p;
                    while (*p == ' ' || *p == '\t')
                        ++p;
                    inverted = atoi(p) != 0;
                    break;
                }
            }
        }
        fclose(file);
    }
    cached = inverted;
    have_cache = 1;
    cfg_mtime = st.st_mtime;
    cfg_size = st.st_size;
    return cached;
}

static void invert_bitmap(ibitmap *bitmap)
{
    int r, i;
    int height, scanline;
    if (!bitmap)
        return;
    height = (int)bitmap->height;
    scanline = (int)bitmap->scanline;
    if (height <= 0 || scanline <= 0)
        return;
    if (bitmap->depth == 32) {
        for (r = 0; r < height; ++r) {
            unsigned char *row = bitmap->data + r * scanline;
            for (i = 0; i < scanline; ++i) {
                if ((i & 3) != 3)
                    row[i] = (unsigned char)~row[i];
            }
        }
    } else {
        int size = scanline * height;
        for (i = 0; i < size; ++i)
            bitmap->data[i] = (unsigned char)~bitmap->data[i];
    }
}

static int draw_cover(const char *path, const char *title,
                      int x, int y, int width, int height)
{
    if (width <= 1 || height <= 1)
        return 0;
    width &= ~1;
    height &= ~1;
    ibitmap *bitmap = load_cover(path, width, height);
    if (bitmap) {
        int inverted = is_screen_inverted();
        if (inverted)
            invert_bitmap(bitmap);
        DrawBitmapRect(x, y, width, height, bitmap,
                       ALIGN_FIT | ALIGN_CENTER | VALIGN_MIDDLE);
        if (inverted)
            invert_bitmap(bitmap);
        return 1;
    }
    DrawRect(x, y, width, height, LGRAY);
    char initial[5] = "?";
    if (title && *title) {
        unsigned char lead = (unsigned char)title[0];
        size_t len = 0;
        if ((lead & 0x80) == 0)
            len = 1;
        else if ((lead & 0xE0) == 0xC0)
            len = 2;
        else if ((lead & 0xF0) == 0xE0)
            len = 3;
        else if ((lead & 0xF8) == 0xF0)
            len = 4;
        for (size_t i = 1; i < len; ++i) {
            if (!title[i] || ((unsigned char)title[i] & 0xC0) != 0x80) {
                len = 0;
                break;
            }
        }
        if (len > 0) {
            memcpy(initial, title, len);
            initial[len] = '\0';
        }
    }
    set_font(app.heading, DGRAY);
    text(x, y, width, height, initial, ALIGN_CENTER | VALIGN_MIDDLE);
    return 0;
}

static int content_top(void)
{
    return app.caption_height + app.tab_height;
}

static int overview_book_top(void)
{
    return content_top() + dp(20);
}

static void draw_header(void)
{
    int caption = app.caption_height;
    int tab_top = caption;
    if (DrawApplicationCaption) {
        irect title = {dp(56), 0, app.width - dp(112), caption,
                       ALIGN_CENTER | VALIGN_MIDDLE | DOTS};
        DrawApplicationCaption("BeyondStats", &title);
    } else {
        set_font(app.heading, BLACK);
        text(0, 0, app.width, caption, "BeyondStats",
             ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
    }
    draw_home_icon(dp(28), caption / 2);
    set_font(app.body, BLACK);
    draw_settings_icon(app.width - dp(28), caption / 2);
    DrawLine(0, caption - 1, app.width, caption - 1, LGRAY);

    int i;
    for (i = 0; i < TAB_COUNT; ++i) {
        int x = i * app.width / TAB_COUNT;
        int width = (i + 1) * app.width / TAB_COUNT - x;
        set_font(i == app.tab ? app.heading : app.body,
                 i == app.tab ? BLACK : 0x888888);
        text(x, tab_top, width, app.tab_height,
             app.german ? tabs_de[i] : tabs_en[i],
             ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
        if (i == app.tab)
            FillArea(x + width * 9 / 40,
                     tab_top + app.tab_height - dp(4),
                     width * 22 / 40, dp(4), BLACK);
    }
    DrawLine(0, tab_top + app.tab_height - 1, app.width,
             tab_top + app.tab_height - 1, LGRAY);
}

static void draw_metric_column(int x, int y, int width,
                               const char *value, const char *label)
{
    set_font(app.metric, BLACK);
    text(x, y, width - dp(8), dp(40), value,
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    set_font(app.small, 0x888888);
    text(x, y + dp(42), width - dp(8), dp(44), label,
         ALIGN_LEFT | VALIGN_TOP);
}

static void draw_overview(void)
{
    int margin = dp(28);
    int top = overview_book_top();
    int multi = app.reading.count > 1;
    int arrow_w = multi ? dp(30) : 0;
    int book_x = margin + arrow_w;
    int book_w = app.width - margin * 2 - arrow_w * 2;
    int cover_w = dp(110);
    int cover_h = dp(165);
    int info_x = book_x + cover_w + dp(20);
    int info_w = book_w - cover_w - dp(20);
    bs_current_book *cur = app.reading.count > 0
        ? &app.reading.books[app.book_idx] : NULL;

    if (multi) {
        set_font(app.heading, BLACK);
        if (app.book_idx > 0)
            DrawSymbol(margin, top + cover_h / 2 - dp(9), ARROW_LEFT);
        if (app.book_idx < (int)app.reading.count - 1)
            DrawSymbol(app.width - margin - dp(18), top + cover_h / 2 - dp(9),
                       ARROW_RIGHT);
    }

    int text_bottom = top + dp(60);

    if (cur && cur->ok) {
        draw_cover(cur->cover_path, cur->title,
                   book_x, top, cover_w, cover_h);
        set_font(app.heading, BLACK);
        text(info_x, top, info_w, dp(48), cur->title,
             ALIGN_LEFT | VALIGN_TOP | DOTS);
        set_font(app.small, 0x888888);
        text(info_x, top + dp(48), info_w, dp(34), cur->author,
             ALIGN_LEFT | VALIGN_TOP | DOTS);

        int percent = imax(0, imin(100, cur->percent));
        char value[96];
        snprintf(value, sizeof(value), "%s: %d %%",
                 tr("Fortschritt", "Progress"), percent);
        set_font(app.body, BLACK);
        text(info_x, top + dp(86), info_w, dp(34), value,
             ALIGN_LEFT | VALIGN_MIDDLE);
        int bar_y = top + dp(126);
        int bar_h = imax(2, dp(10));
        fill_round_rect(info_x, bar_y, info_w, bar_h, bar_h / 2, 0xeeeeee);
        int progress_w = info_w * percent / 100;
        if (progress_w > 0) {
            progress_w = imin(info_w, imax(progress_w, bar_h));
            fill_round_rect(info_x, bar_y, progress_w, bar_h,
                            bar_h / 2, BLACK);
        }

        char formatted[32];
        int line_y = bar_y + dp(18);
        set_font(app.small, 0x888888);
        if (cur->prior_seconds > 0) {
            format_time(add_i64_sat(cur->book_seconds, cur->prior_seconds),
                        formatted);
            snprintf(value, sizeof(value), "%s%s",
                     tr("Gelesen: ca. ", "Read: ~"), formatted);
            text(info_x, line_y, info_w, dp(26), value,
                 ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
            line_y += dp(26);
            set_font(app.tiny, 0x888888);
            if (cur->book_seconds > 0) {
                char prior_fmt[32];
                format_time(cur->book_seconds, formatted);
                format_time(cur->prior_seconds, prior_fmt);
                snprintf(value, sizeof(value), "%s %s%s%s",
                         formatted,
                         tr("erfasst · ca. ", "tracked · ~"),
                         prior_fmt,
                         tr(" davor", " prior"));
            } else {
                snprintf(value, sizeof(value), "%s",
                         tr("Geschätzt aus Lesetempo",
                            "Estimated from reading speed"));
            }
            text(info_x, line_y, info_w, dp(22), value,
                 ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
            line_y += dp(24);
            set_font(app.small, 0x888888);
        } else {
            format_time(cur->book_seconds, formatted);
            snprintf(value, sizeof(value), "%s: %s",
                     tr("Gelesen", "Read"), formatted);
            text(info_x, line_y, info_w, dp(28), value,
                 ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
            line_y += dp(30);
        }
        if (cur->left_seconds > 0) {
            format_time(cur->left_seconds, formatted);
            snprintf(value, sizeof(value), "%s %s", tr("Noch ca.", "About"), formatted);
            text(info_x, line_y, info_w, dp(28), value,
                 ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
            line_y += dp(28);
        }
        text_bottom = line_y;
    } else {
        set_font(app.body, 0x888888);
        text(margin, top, app.width - margin * 2, dp(60),
             tr("Noch kein Buch geöffnet", "No book opened yet"),
             ALIGN_LEFT | VALIGN_MIDDLE);
    }

    int cover_bottom = top + cover_h;
    int section_bottom = imax(cover_bottom, text_bottom);

    if (multi) {
        int dots_y = section_bottom + dp(8);
        int dot_r = dp(4);
        int dot_gap = dp(8);
        int dots_w = (int)app.reading.count * (dot_r * 2 + dot_gap) - dot_gap;
        int dots_x = app.width / 2 - dots_w / 2;
        for (int i = 0; i < (int)app.reading.count; ++i) {
            int cx = dots_x + i * (dot_r * 2 + dot_gap) + dot_r;
            int cy = dots_y + dot_r;
            if (i == app.book_idx)
                fill_circle(cx, cy, dot_r, BLACK);
            else
                draw_circle(cx, cy, dot_r, BLACK);
        }
        section_bottom = dots_y + dot_r * 2;
    }

    int column_w = (app.width - margin * 2) / 3;
    char value[64];
    int second_separator = section_bottom + dp(14);
    if (cur && cur->ok) {
        int first_separator = section_bottom + dp(14);
        separator(first_separator);
        int metrics_top = first_separator + dp(14);
        format_time(cur->today_seconds, value);
        draw_metric_column(margin, metrics_top, column_w, value,
                           tr("Buch heute", "Book today"));
        snprintf(value, sizeof(value), "%.0f", cur->avg_session_min);
        draw_metric_column(margin + column_w, metrics_top, column_w, value,
                           tr("Buch \xc3\x98 Min/Session", "Book avg min/session"));
        if (cur->pages_per_min > 0)
            snprintf(value, sizeof(value), "%.0f", cur->pages_per_min * 60);
        else
            snprintf(value, sizeof(value), "%s", "—");
        draw_metric_column(margin + column_w * 2, metrics_top, column_w, value,
                           tr("Buch Seiten/Stunde", "Book pages/hour"));
        second_separator = metrics_top + dp(90);
    }
    separator(second_separator);
    set_font(app.small, 0x888888);
    text(margin, second_separator + dp(12), app.width - margin * 2, dp(28),
         tr("ALLE BÜCHER", "ALL BOOKS"), ALIGN_LEFT | VALIGN_MIDDLE);

    int all_top = second_separator + dp(44);
    int donut_size = dp(96);
    int donut_center_x = margin + donut_size / 2;
    int donut_center_y = all_top + donut_size / 2;
    double finished_fraction = app.overall.finished_fraction;
    if (finished_fraction < 0.0)
        finished_fraction = 0.0;
    if (finished_fraction > 1.0)
        finished_fraction = 1.0;
    draw_donut(donut_center_x, donut_center_y, donut_size / 2 - dp(2),
               dp(11), finished_fraction);
    snprintf(value, sizeof(value), "%d %%",
             (int)(finished_fraction * 100.0 + 0.5));
    set_font(app.heading, BLACK);
    text(margin, all_top, donut_size, donut_size, value,
         ALIGN_CENTER | VALIGN_MIDDLE);
    set_font(app.small, 0x888888);
    text(margin, all_top + donut_size + dp(6), column_w - dp(8), dp(48),
         tr("deiner Bücher beendet", "of your books finished"),
         ALIGN_LEFT | VALIGN_TOP);

    int number_y = all_top + donut_size / 2 - dp(24);
    snprintf(value, sizeof(value), "%d", app.overall.books_finished);
    draw_metric_column(margin + column_w, number_y, column_w, value,
                       tr("Bücher beendet", "Books finished"));
    snprintf(value, sizeof(value), "%.1f%s", app.overall.total_hours,
             tr(" Std", " h"));
    draw_metric_column(margin + column_w * 2, number_y, column_w, value,
                       tr("Lesezeit gesamt", "Total reading time"));
}

static void format_hours(int64_t seconds, char out[32])
{
    if (seconds <= 0) {
        snprintf(out, 32, "0");
        return;
    }
    snprintf(out, 32, "%.1f", (double)seconds / 3600.0);
}

static void streak_insight(char out[256])
{
    int year = 0;
    int month = 0;
    int day = 0;
    int longest = app.year.longest_streak;
    const char *start = *app.year.longest_streak_start
        ? app.year.longest_streak_start : app.year.best_streak_start;
    if (longest <= 0) {
        snprintf(out, 256, "%s",
                 tr("Noch keine Lese-Serie — heute ist ein guter Tag, um eine zu starten.",
                    "No reading streak yet — today is a good day to start one."));
        return;
    }
    char cur_part[96];
    if (app.german)
        snprintf(cur_part, sizeof(cur_part), "Aktuelle Serie: %d %s",
                 app.year.current_streak,
                 app.year.current_streak == 1 ? "Tag" : "Tage");
    else
        snprintf(cur_part, sizeof(cur_part), "Current streak: %d %s",
                 app.year.current_streak,
                 app.year.current_streak == 1 ? "day" : "days");
    if (sscanf(start, "%d-%d-%d", &year, &month, &day) != 3
        || month < 1 || month > 12) {
        snprintf(out, 256, "%s", cur_part);
        return;
    }
    char when[64];
    if (app.german) {
        if (year != app.real_year)
            snprintf(when, sizeof(when), "%d. %s %d", day, month_name(month), year);
        else
            snprintf(when, sizeof(when), "%d. %s", day, month_name(month));
        snprintf(out, 256, "%s · Längste seit %s (%d %s)",
                 cur_part, when, longest, longest == 1 ? "Tag" : "Tage");
    } else {
        if (year != app.real_year)
            snprintf(when, sizeof(when), "%s %d, %d", month_name(month), day, year);
        else
            snprintf(when, sizeof(when), "%s %d", month_name(month), day);
        snprintf(out, 256, "%s · Longest from %s (%d %s)",
                 cur_part, when, longest, longest == 1 ? "day" : "days");
    }
}

static int month_first_day(int month, int leap)
{
    static const int starts[] =
        {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    return starts[month - 1] + (leap && month > 2);
}

static void day_index_to_md(int index, int ndays, int *month_out, int *day_out)
{
    static const int dim_base[] =
        {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int rem = index;
    for (int m = 0; m < 12; ++m) {
        int d = dim_base[m] + (m == 1 && ndays == 366 ? 1 : 0);
        if (rem < d) {
            *month_out = m + 1;
            *day_out = rem + 1;
            return;
        }
        rem -= d;
    }
    *month_out = 12;
    *day_out = 31;
}

static streak_heatmap_layout streak_layout(int grid_bottom)
{
    streak_heatmap_layout l;
    memset(&l, 0, sizeof(l));
    l.margin = dp(28);
    l.view_x = l.margin;
    l.view_w = imax(1, app.width - l.margin * 2);
    l.legend_y = app.content_height - dp(38);
    l.label_h = dp(24);
    l.header_h = dp(28);
    l.btn_w = dp(34);
    l.next_x = l.view_x + l.view_w - l.btn_w;
    l.prev_x = l.next_x - l.btn_w - dp(8);

    int total_slots = app.year.start_weekday + (app.year.days > 0 ? app.year.days : 365);
    l.total_weeks = (total_slots + 6) / 7;
    if (l.total_weeks < 1)
        l.total_weeks = 1;

    int min_grid_y = grid_bottom + l.header_h + dp(8);
    int avail_h = (l.legend_y - dp(16)) - grid_bottom - l.header_h - dp(14);
    int grid_avail_h = avail_h - l.label_h - dp(12);
    int min_cell = dp(16);
    int max_cell = dp(24);
    int cell_w = (l.view_w * 100) / (l.total_weeks * 100 + (l.total_weeks - 1) * 18);
    int cell_h = grid_avail_h > 0 ? (grid_avail_h * 100) / (700 + 6 * 18) : imax(2, dp(6));
    if (cell_h < imax(2, dp(6)))
        cell_h = imax(2, dp(6));
    if (cell_w >= min_cell)
        l.cell = imax(2, imin(cell_w, imin(cell_h, max_cell)));
    else if (cell_h >= min_cell)
        l.cell = imin(cell_h, max_cell);
    else
        l.cell = imax(2, cell_h);
    l.gap = imax(1, l.cell * 18 / 100);
    l.grid_h = 7 * l.cell + 6 * l.gap;
    l.content_w = l.total_weeks * l.cell + (l.total_weeks - 1) * l.gap;
    if (l.content_w < l.view_w)
        l.content_w = l.view_w;
    l.max_scroll = imax(0, l.content_w - l.view_w);
    l.track_y = l.legend_y - dp(18);
    int block_bottom = l.max_scroll > 0 ? l.track_y - dp(8) : l.legend_y - dp(14);
    l.grid_y = block_bottom - l.label_h - l.grid_h;
    if (l.grid_y < min_grid_y) {
        l.grid_y = min_grid_y;
        int fit_h = block_bottom - l.label_h - l.grid_y;
        if (fit_h > 0) {
            int fit_cell = (fit_h * 100) / (700 + 6 * 18);
            if (fit_cell < l.cell) {
                l.cell = imax(2, fit_cell);
                l.gap = imax(1, l.cell * 18 / 100);
                l.grid_h = 7 * l.cell + 6 * l.gap;
                l.content_w = l.total_weeks * l.cell + (l.total_weeks - 1) * l.gap;
                if (l.content_w < l.view_w)
                    l.content_w = l.view_w;
                l.max_scroll = imax(0, l.content_w - l.view_w);
            }
        }
    }
    l.header_y = l.grid_y - l.header_h - dp(6);
    return l;
}

static int streak_top_bottom(void)
{
    int margin = dp(28);
    int width = app.width - margin * 2;
    int cols = width >= dp(460) ? 3 : 2;
    int rows = (6 + cols - 1) / cols;
    int top = content_top() + dp(12);
    int row_h = dp(84);
    int grid_end = top + rows * row_h;
    return grid_end + dp(54);
}

static void streak_auto_scroll(const streak_heatmap_layout *l)
{
    if (l->max_scroll <= 0) {
        app.heatmap_scroll = 0;
        return;
    }
    time_t now = time(NULL);
    struct tm local;
    localtime_r(&now, &local);
    int doy = local.tm_yday;
    if (doy < 0)
        doy = 0;
    if (app.year.days > 0 && doy >= app.year.days)
        doy = app.year.days - 1;
    int week = (doy + app.year.start_weekday) / 7;
    int week_x = week * (l->cell + l->gap);
    int target = week_x - l->view_w * 3 / 4;
    app.heatmap_scroll = imax(0, imin(l->max_scroll, target));
}

static void draw_streak(void)
{
    int margin = dp(28);
    int top = content_top() + dp(12);
    int width = app.width - margin * 2;
    int cols = width >= dp(460) ? 3 : 2;
    int col_w = width / cols;
    int row_h = dp(84);

    char vals[6][32];
    const char *labels[6];
    snprintf(vals[0], sizeof(vals[0]), "%d", app.year.month_days_read);
    labels[0] = tr("Lesetage diesen Monat", "Days read this month");
    format_hours(app.year.month_seconds, vals[1]);
    labels[1] = tr("Stunden diesen Monat", "Hours read this month");
    snprintf(vals[2], sizeof(vals[2]), "%d", app.year.days_read);
    labels[2] = tr("Lesetage dieses Jahr", "Days read this year");
    format_hours(app.year.year_seconds, vals[3]);
    labels[3] = tr("Stunden dieses Jahr", "Hours read this year");
    snprintf(vals[4], sizeof(vals[4]), "%d", app.year.books_finished);
    labels[4] = tr("Bücher dieses Jahr", "Books read this year");
    snprintf(vals[5], sizeof(vals[5]), "%d", app.year.longest_streak);
    labels[5] = tr("Längste Serie (Tage)", "Longest streak (days)");

    int i;
    for (i = 0; i < 6; ++i) {
        int col = i % cols;
        int row = i / cols;
        draw_metric_column(margin + col * col_w, top + row * row_h,
                           col_w, vals[i], labels[i]);
    }

    int rows = (6 + cols - 1) / cols;
    int sep_y = top + rows * row_h + dp(4);
    separator(sep_y);

    char value[256];
    streak_insight(value);
    set_font(app.small, BLACK);
    text(margin, sep_y + dp(10), width, dp(38), value,
         ALIGN_LEFT | VALIGN_TOP);

    streak_heatmap_layout l = streak_layout(streak_top_bottom());
    if (!app.heatmap_auto_scrolled) {
        app.heatmap_auto_scrolled = 1;
        streak_auto_scroll(&l);
    }
    if (app.heatmap_scroll > l.max_scroll)
        app.heatmap_scroll = l.max_scroll;
    if (app.heatmap_scroll < 0)
        app.heatmap_scroll = 0;

    int header_w = l.max_scroll > 0 ? l.prev_x - l.view_x - dp(8) : l.view_w;
    if (app.heatmap_active_day >= 0 && app.heatmap_active_day < app.year.days) {
        int m = 1, d = 1;
        day_index_to_md(app.heatmap_active_day, app.year.days, &m, &d);
        int st = app.year.heat[app.heatmap_active_day];
        const char *st_label = st == 2
            ? tr("Buch beendet", "Book finished")
            : st == 1 ? tr("Gelesen", "Read")
                      : tr("Nicht gelesen", "Not read");
        if (app.german)
            snprintf(value, sizeof(value), "%d. %s · %s", d, month_name(m), st_label);
        else
            snprintf(value, sizeof(value), "%s %d · %s", month_name(m), d, st_label);
        set_font(app.small, BLACK);
    } else {
        snprintf(value, sizeof(value), "%d %s %d", app.year.days_read,
                 tr("LESETAGE IN", "READING DAYS IN"), app.real_year);
        set_font(app.small, 0x888888);
    }
    text(l.view_x, l.header_y, header_w, l.header_h, value,
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);

    if (l.max_scroll > 0) {
        set_font(app.heading, app.heatmap_scroll > 0 ? BLACK : 0xbbbbbb);
        text(l.prev_x, l.header_y, l.btn_w, l.header_h, "‹",
             ALIGN_CENTER | VALIGN_MIDDLE);
        set_font(app.heading, app.heatmap_scroll < l.max_scroll ? BLACK : 0xbbbbbb);
        text(l.next_x, l.header_y, l.btn_w, l.header_h, "›",
             ALIGN_CENTER | VALIGN_MIDDLE);
    }

    int clip_h = imax(1, imin(l.grid_h + l.label_h, l.legend_y - l.grid_y));
    SetClip(l.view_x, l.grid_y, l.view_w, clip_h);
    for (i = 0; i < app.year.days; ++i) {
        int slot = app.year.start_weekday + i;
        int week = slot / 7;
        int x = l.view_x + week * (l.cell + l.gap) - app.heatmap_scroll;
        if (x + l.cell < l.view_x || x > l.view_x + l.view_w)
            continue;
        int y = l.grid_y + (slot % 7) * (l.cell + l.gap);
        int state = app.year.heat[i];
        fill_round_rect(x, y, l.cell, l.cell, imax(1, l.cell / 7),
                        state ? BLACK : 0xd8d8d8);
        if (state == 2)
            fill_circle(x + l.cell / 2, y + l.cell / 2,
                        imax(dp(2), l.cell * 15 / 100), WHITE);
        if (i == app.heatmap_active_day)
            DrawRect(x, y, l.cell, l.cell, state ? 0x888888 : BLACK);
    }
    int leap = app.year.days == 366;
    set_font(app.tiny, 0x888888);
    for (i = 0; i < 12; ++i) {
        int week = (month_first_day(i + 1, leap) + app.year.start_weekday) / 7;
        int x = l.view_x + week * (l.cell + l.gap) - app.heatmap_scroll;
        if (x + dp(38) < l.view_x || x > l.view_x + l.view_w)
            continue;
        int y = l.grid_y + l.grid_h + dp(4);
        text(x, y, dp(38), l.label_h, month_name(i + 1),
             ALIGN_LEFT | VALIGN_TOP | DOTS);
    }
    SetClip(0, 0, app.width, app.height);

    if (l.max_scroll > 0) {
        int track_h = imax(2, dp(4));
        int thumb_w = imax(dp(24), l.view_w * l.view_w / l.content_w);
        int thumb_x = l.view_x + (l.view_w - thumb_w) * app.heatmap_scroll / l.max_scroll;
        fill_round_rect(l.view_x, l.track_y, l.view_w, track_h, track_h / 2, 0xe4e4e4);
        fill_round_rect(thumb_x, l.track_y, thumb_w, track_h, track_h / 2, 0x888888);
    }

    int legend_x = l.margin;
    int legend_cell = dp(15);
    fill_round_rect(legend_x, l.legend_y, legend_cell, legend_cell,
                    dp(3), 0xd8d8d8);
    set_font(app.small, 0x888888);
    text(legend_x + legend_cell + dp(6), l.legend_y - dp(5), dp(84), dp(28),
         tr("nicht gelesen", "not read"), ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    legend_x += dp(112);
    fill_round_rect(legend_x, l.legend_y, legend_cell, legend_cell, dp(3), BLACK);
    text(legend_x + legend_cell + dp(6), l.legend_y - dp(5), dp(62), dp(28),
         tr("gelesen", "read"), ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    legend_x += dp(88);
    fill_round_rect(legend_x, l.legend_y, legend_cell, legend_cell, dp(3), BLACK);
    fill_circle(legend_x + legend_cell / 2, l.legend_y + legend_cell / 2,
                dp(3), WHITE);
    text(legend_x + legend_cell + dp(6), l.legend_y - dp(5), dp(112), dp(28),
         tr("Buch beendet", "book finished"),
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
}

static int calendar_rows(void)
{
    int rows = (app.month.first_weekday + app.month.days + 6) / 7;
    return imax(1, rows);
}

static int calendar_grid_top(void)
{
    return content_top() + dp(58) + dp(30) + dp(6);
}

static int calendar_can_retreat(void)
{
    return app.calendar_year > 1970 || app.calendar_month > 1;
}

static int calendar_can_advance(void)
{
    return app.calendar_year < app.real_year
        || (app.calendar_year == app.real_year
            && app.calendar_month < app.real_month);
}

static void draw_calendar(void)
{
    int margin = dp(28);
    int top = content_top();
    int month_h = dp(58);
    int weekdays_h = dp(30);
    char title[64];
    snprintf(title, sizeof(title), "%s %d", month_full_name(app.calendar_month),
             app.calendar_year);

    set_font(app.heading, BLACK);
    text(0, top, app.width, month_h, title, ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
    set_font(app.heading, BLACK);
    if (calendar_can_retreat())
        DrawSymbol(margin, top + month_h / 2 - dp(9), ARROW_LEFT);
    if (calendar_can_advance())
        DrawSymbol(app.width - margin - dp(18), top + month_h / 2 - dp(9),
                   ARROW_RIGHT);

    int cell_w = imax(1, (app.width - margin * 2) / 7);
    int i;
    set_font(app.small, 0x888888);
    for (i = 0; i < 7; ++i)
        text(margin + i * cell_w, top + month_h, cell_w, weekdays_h,
             app.german ? weekdays_de[i] : weekdays_en[i],
             ALIGN_CENTER | VALIGN_MIDDLE);

    int grid_top = calendar_grid_top();
    int rows = calendar_rows();
    int cell_h = imax(1, (app.content_height - grid_top - dp(16)) / rows);
    for (i = 0; i < app.month.days; ++i) {
        int index = app.month.first_weekday + i;
        int x = margin + (index % 7) * cell_w;
        int y = grid_top + (index / 7) * cell_h;
        DrawRect(x, y, cell_w, cell_h, LGRAY);
        char day[8];
        snprintf(day, sizeof(day), "%d", i + 1);
        set_font(app.small, BLACK);
        text(x + dp(5), y + dp(3), dp(28), dp(26), day,
             ALIGN_LEFT | VALIGN_TOP);
        if (app.month.day[i].book_count) {
            bs_book *book = &app.month.day[i].books[0];
            int cover_x = x + dp(30);
            int cover_y = y + dp(3);
            int cover_w = cell_w - dp(33);
            int cover_h = cell_h - dp(6);
            draw_cover(book->cover_path, book->title,
                       cover_x, cover_y, cover_w, cover_h);
            if (app.month.day[i].book_count > 1) {
                int badge = dp(26);
                int badge_x = x + cell_w - badge / 2 - dp(2);
                int badge_y = y + cell_h - badge / 2 - dp(2);
                fill_circle(badge_x, badge_y, badge / 2, BLACK);
                char count[16];
                snprintf(count, sizeof(count), "+%u",
                         (unsigned)(app.month.day[i].book_count - 1));
                set_font(app.tiny, WHITE);
                text(badge_x - badge / 2, badge_y - badge / 2,
                     badge, badge, count, ALIGN_CENTER | VALIGN_MIDDLE);
            }
        }
    }
}

typedef struct {
    int margin;
    int gap;
    int columns;
    int cell_w;
    int cover_h;
    int tile_h;
    int grid_top;
    int visible_rows;
} completed_layout;

static completed_layout completed_grid_layout(void)
{
    completed_layout out;
    memset(&out, 0, sizeof(out));
    out.margin = dp(28);
    out.gap = dp(16);
    int target = dp(112);
    int cols = (app.width - 2 * out.margin + out.gap)
        / imax(1, target + out.gap);
    out.columns = imax(2, imin(6, cols));
    out.cell_w = (app.width - 2 * out.margin
                  - (out.columns - 1) * out.gap) / out.columns;
    out.cover_h = out.cell_w * 3 / 2;
    out.tile_h = out.cover_h + dp(42);
    out.grid_top = content_top() + dp(74);
    int available = app.content_height - out.grid_top - dp(48);
    out.visible_rows = imax(1, available / imax(1, out.tile_h + out.gap));
    return out;
}

static void short_title(const char *src, char *dst, size_t dst_size)
{
    if (!dst || dst_size == 0)
        return;
    dst[0] = '\0';
    if (!src)
        return;
    while (*src == ' ' || *src == '\t' || *src == '\r' || *src == '\n')
        ++src;
    const char *p = src;
    const char *end = src;
    int words = 0;
    int truncated = 0;
    while (*p) {
        while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n')
            ++p;
        end = p;
        ++words;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
            ++p;
        if (words >= 3 && *p) {
            truncated = 1;
            break;
        }
    }
    size_t len = (size_t)(end - src);
    const char *ellipsis = truncated ? "\xe2\x80\xa6" : "";
    size_t elen = strlen(ellipsis);
    if (len + elen >= dst_size)
        len = dst_size > elen + 1 ? dst_size - elen - 1 : 0;
    memcpy(dst, src, len);
    memcpy(dst + len, ellipsis, elen);
    dst[len + elen] = '\0';
}

static void draw_completed(void)
{
    int margin = dp(28);
    int top = content_top() + dp(18);
    char heading[96];
    snprintf(heading, sizeof(heading), "%u %s",
             (unsigned)app.completed.count,
             app.completed.count == 1 ? tr("Buch beendet", "completed book")
                                       : tr("Bücher beendet", "completed books"));
    set_font(app.large, BLACK);
    text(margin, top, app.width - margin * 2, dp(42), heading,
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);

    if (!app.completed.count) {
        set_font(app.body, 0x888888);
        text(margin, content_top() + dp(130), app.width - margin * 2, dp(90),
             tr("Noch keine Bücher beendet",
                "No completed books yet"),
             ALIGN_CENTER | VALIGN_MIDDLE);
        return;
    }

    completed_layout layout = completed_grid_layout();
    int per_page = layout.columns * layout.visible_rows;
    int pages = ((int)app.completed.count + per_page - 1) / per_page;
    if (app.completed_page < 0)
        app.completed_page = 0;
    if (app.completed_page >= pages)
        app.completed_page = pages - 1;
    int start = app.completed_page * per_page;
    int end = imin((int)app.completed.count, start + per_page);
    for (int i = start; i < end; ++i) {
        int slot = i - start;
        int col = slot % layout.columns;
        int row = slot / layout.columns;
        int x = layout.margin + col * (layout.cell_w + layout.gap);
        int y = layout.grid_top + row * (layout.tile_h + layout.gap);
        bs_current_book *book = &app.completed.books[i];
        draw_cover(book->cover_path, book->title, x, y,
                   layout.cell_w, layout.cover_h);
        char label[128];
        short_title(book->title, label, sizeof(label));
        set_font(app.tiny, BLACK);
        text(x, y + layout.cover_h + dp(4), layout.cell_w, dp(34), label,
             ALIGN_CENTER | VALIGN_TOP | DOTS);
    }
    if (pages > 1) {
        char page[64];
        snprintf(page, sizeof(page), "%s %d / %d",
                 tr("Seite", "Page"), app.completed_page + 1, pages);
        set_font(app.small, 0x888888);
        text(margin, app.content_height - dp(34), app.width - margin * 2,
             dp(26), page, ALIGN_CENTER | VALIGN_MIDDLE);
    }
}

static dialog_layout completed_detail_layout(void)
{
    dialog_layout out;
    memset(&out, 0, sizeof(out));
    int margin = dp(20);
    int w = imax(dp(200), imin(dp(560), app.width - margin * 2));
    int available = imax(dp(160), app.content_height - content_top());
    int cover_w = dp(110);
    int cover_h = dp(156);
    int info_w = imax(dp(80), w - dp(48) - cover_w - dp(20));
    int text_h = dp(104);
    if (app.dialog_index >= 0 && app.dialog_index < (int)app.completed.count) {
        const bs_current_book *book = &app.completed.books[app.dialog_index];
        set_font(app.body, BLACK);
        int title_h = imax(dp(28),
            imin(dp(96), TextRectHeight(info_w, book->title,
                                        ALIGN_LEFT | VALIGN_TOP) + dp(4)));
        int author_h = 0;
        if (book->author[0]) {
            set_font(app.small, 0x888888);
            author_h = imax(dp(24),
                imin(dp(64), TextRectHeight(info_w, book->author,
                                            ALIGN_LEFT | VALIGN_TOP) + dp(4)));
        }
        text_h = title_h + dp(6) + (author_h ? author_h + dp(8) : 0) + dp(96);
    }
    int body_h = imax(cover_h, text_h);
    int wanted_h = dp(72) + body_h + dp(28);
    int max_h = imax(dp(220), available - dp(40));
    int h = imin(wanted_h, max_h);
    if (h < dp(240))
        h = imin(dp(240), max_h);
    out.w = w;
    out.h = h;
    out.x = (app.width - w) / 2;
    out.y = content_top() + imax(0, (available - h) / 2);
    out.close_w = dp(48);
    out.close_h = dp(48);
    out.close_x = out.x + w - dp(20) - out.close_w;
    out.close_y = out.y + dp(10);
    return out;
}

static void draw_completed_detail(void)
{
    if (app.dialog_index < 0
        || app.dialog_index >= (int)app.completed.count)
        return;
    bs_current_book *book = &app.completed.books[app.dialog_index];
    dialog_layout layout = completed_detail_layout();
    DimArea(0, content_top(), app.width,
            app.content_height - content_top(), 0x777777);
    FillArea(layout.x, layout.y, layout.w, layout.h, WHITE);
    draw_dialog_border(layout.x, layout.y, layout.w, layout.h);

    set_font(app.heading, BLACK);
    text(layout.x + dp(20), layout.y + dp(16),
         layout.w - dp(40) - layout.close_w, dp(40),
         tr("Buchdetails", "Book details"),
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    text(layout.close_x, layout.close_y, layout.close_w, layout.close_h, "X",
         ALIGN_CENTER | VALIGN_MIDDLE);

    int cover_w = dp(110);
    int cover_h = dp(156);
    int left = layout.x + dp(24);
    int top = layout.y + dp(72);
    draw_cover(book->cover_path, book->title, left, top, cover_w, cover_h);
    int info_x = left + cover_w + dp(20);
    int info_w = layout.x + layout.w - dp(24) - info_x;
    char value[128];
    char duration[32];
    int line_y = top + dp(2);
    set_font(app.body, BLACK);
    int title_h = imax(dp(28),
        imin(dp(96), TextRectHeight(info_w, book->title,
                                    ALIGN_LEFT | VALIGN_TOP) + dp(4)));
    text(info_x, line_y, info_w, title_h, book->title,
         ALIGN_LEFT | VALIGN_TOP);
    line_y += title_h + dp(6);
    if (book->author[0]) {
        set_font(app.small, 0x888888);
        int author_h = imax(dp(24),
            imin(dp(64), TextRectHeight(info_w, book->author,
                                        ALIGN_LEFT | VALIGN_TOP) + dp(4)));
        text(info_x, line_y, info_w, author_h, book->author,
             ALIGN_LEFT | VALIGN_TOP);
        line_y += author_h + dp(8);
    }
    if (book->days_spent > 0)
        snprintf(value, sizeof(value), "%s: %d",
                 tr("Benötigte Tage", "Days spent"), book->days_spent);
    else
        snprintf(value, sizeof(value), "%s: —",
                 tr("Benötigte Tage", "Days spent"));
    set_font(app.small, BLACK);
    text(info_x, line_y, info_w, dp(28), value, ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    line_y += dp(32);
    format_time(add_i64_sat(book->book_seconds, book->prior_seconds), duration);
    snprintf(value, sizeof(value), "%s: %s",
             tr("Lesezeit", "Time spent reading"), duration);
    text(info_x, line_y, info_w, dp(28), value, ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    line_y += dp(32);
    snprintf(value, sizeof(value), "%s: %d",
             tr("Lesesitzungen", "Sessions spent reading"),
             imax(0, book->session_count));
    text(info_x, line_y, info_w, dp(28), value, ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
}

static bs_book *dialog_books(size_t *count)
{
    if (app.dialog == DIALOG_DAY && app.dialog_index >= 0
        && app.dialog_index < app.month.days) {
        *count = app.month.day[app.dialog_index].book_count;
        return app.month.day[app.dialog_index].books;
    }
    *count = 0;
    return NULL;
}

static dialog_layout detail_dialog_layout(size_t count)
{
    dialog_layout out;
    memset(&out, 0, sizeof(out));
    int margin = dp(20);
    int width = imax(dp(160), imin(dp(560), app.width - margin * 2));
    int inner_width = imax(dp(100), width - dp(40));
    int tile_w = imax(1, dp(100));
    int gap = dp(16);
    int columns = (inner_width + gap) / imax(1, tile_w + gap);
    if (columns < 1)
        columns = 1;
    int total_rows = (int)((count + (size_t)columns - 1) / (size_t)columns);
    if (total_rows < 1)
        total_rows = 1;
    int tile_h = imax(1, dp(150) + dp(30));
    int header = dp(16) + dp(40) + dp(16);
    int available = imax(dp(120), app.content_height - content_top());
    int max_height = imax(dp(100), available - dp(20));
    int footer_single = dp(20);
    int footer_paged = dp(36);
    int needed_single = header + total_rows * tile_h
                        + (total_rows - 1) * gap + footer_single;
    int footer = needed_single > max_height ? footer_paged : footer_single;
    int visible_rows = (max_height - header - footer + gap)
                       / imax(1, tile_h + gap);
    if (visible_rows < 1)
        visible_rows = 1;
    if (visible_rows >= total_rows) {
        visible_rows = total_rows;
        footer = footer_single;
    }
    int tiles_h = visible_rows * tile_h + (visible_rows - 1) * gap;
    int height = header + tiles_h + footer;
    out.w = width;
    out.h = imin(height, max_height);
    out.content_h = tiles_h;
    out.x = (app.width - out.w) / 2;
    out.y = content_top() + (available - out.h) / 2;
    out.close_w = dp(48);
    out.close_h = dp(48);
    out.close_x = out.x + out.w - dp(20) - out.close_w;
    out.close_y = out.y + dp(10);
    out.columns = columns;
    out.visible_rows = visible_rows;
    out.total_rows = total_rows;
    out.tiles_top = out.y + header;
    out.footer_h = footer;
    return out;
}

static void draw_detail_dialog(void)
{
    if (app.dialog == DIALOG_COMPLETED) {
        draw_completed_detail();
        return;
    }
    size_t count;
    bs_book *books = dialog_books(&count);
    if (!books || !count)
        return;
    dialog_layout layout = detail_dialog_layout(count);
    DimArea(0, content_top(), app.width,
            app.content_height - content_top(), 0x777777);
    FillArea(layout.x, layout.y, layout.w, layout.h, WHITE);
    draw_dialog_border(layout.x, layout.y, layout.w, layout.h);

    char title[128];
    char total[32];
    format_time(app.month.day[app.dialog_index].seconds, total);
    if (app.german)
        snprintf(title, sizeof(title), "%d. %s  ·  %s",
                 app.dialog_index + 1, month_full_name(app.calendar_month), total);
    else
        snprintf(title, sizeof(title), "%s %d  ·  %s",
                 month_full_name(app.calendar_month), app.dialog_index + 1, total);
    set_font(app.heading, BLACK);
    text(layout.x + dp(20), layout.y + dp(16),
         layout.w - dp(40) - layout.close_w, dp(40), title,
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    text(layout.close_x, layout.close_y, layout.close_w, layout.close_h, "X",
         ALIGN_CENTER | VALIGN_MIDDLE);

    int tile_w = dp(100);
    int cover_h = dp(150);
    int gap = dp(16);
    int tile_h = cover_h + dp(30);
    int visible_rows = imax(1, layout.visible_rows);
    int total_rows = imax(1, layout.total_rows);
    int pages = (total_rows + visible_rows - 1) / visible_rows;
    int max_scroll = pages > 1 ? (pages - 1) * visible_rows : 0;
    if (app.dialog_scroll < 0)
        app.dialog_scroll = 0;
    if (app.dialog_scroll > max_scroll)
        app.dialog_scroll = max_scroll;
    app.dialog_scroll = (app.dialog_scroll / visible_rows) * visible_rows;

    int tiles_bottom = layout.y + layout.h - layout.footer_h;
    size_t i;
    for (i = 0; i < count; ++i) {
        int row = (int)i / layout.columns - app.dialog_scroll;
        if (row < 0)
            continue;
        if (row >= visible_rows)
            break;
        int column = (int)i % layout.columns;
        int x = layout.x + dp(20) + column * (tile_w + gap);
        int y = layout.tiles_top + row * (tile_h + gap);
        if (row > 0 && y + tile_h > tiles_bottom)
            break;
        draw_cover(books[i].cover_path, books[i].title,
                   x, y, tile_w, cover_h);
        char caption[32];
        format_time(books[i].seconds, caption);
        set_font(app.small, BLACK);
        text(x, y + cover_h + dp(5), tile_w, dp(25), caption,
             ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
    }
    if (pages > 1) {
        int page = app.dialog_scroll / visible_rows + 1;
        char indicator[32];
        snprintf(indicator, sizeof(indicator), "%d/%d", page, pages);
        set_font(app.small, DGRAY);
        text(layout.x, tiles_bottom + dp(4),
             layout.w, imax(dp(20), layout.footer_h - dp(8)), indicator,
             ALIGN_CENTER | VALIGN_MIDDLE);
    }
}

static const char *update_error_text(void)
{
    switch (app.update.error) {
    case BS_UPDATE_ERR_NETWORK:
        return tr("Keine WLAN-Verbindung.", "No Wi-Fi connection.");
    case BS_UPDATE_ERR_DOWNLOAD:
        return tr("Prüfung fehlgeschlagen.", "Update check failed.");
    case BS_UPDATE_ERR_RESPONSE:
        return tr("Release-Antwort ungültig.", "Invalid release response.");
    case BS_UPDATE_ERR_UNSUPPORTED:
        return tr("Diese Firmware unterstützt WLAN-Prüfungen nicht.",
                  "This firmware does not support Wi-Fi update checks.");
    default:
        return tr("Prüfung fehlgeschlagen.", "Update check failed.");
    }
}

static const char *settings_autostart_desc(void)
{
    int mixed_reader = app.autostart.third_party_reader != BS_READER_NONE;
    if (mixed_reader) {
        return app.autostart.enabled
            ? tr("Der andere Reader bleibt Standard. Der BeyondStats-Handler ist zusätzlich vor dem Stock-Reader installiert.",
                 "The other reader remains the default. The BeyondStats handler is also installed before the stock reader.")
            : tr("Der andere Reader bleibt Standard. Beim Aktivieren bleibt seine Zuordnung unverändert.",
                 "The other reader remains the default. Enabling leaves its association unchanged.");
    }
    return app.autostart.enabled
        ? tr("Tracking startet automatisch bei EPUB, FB2 und CBZ. Auf manchen Geräten kann dadurch die G-Sensor-Drehung ausfallen.",
             "Tracking starts automatically for EPUB, FB2, and CBZ. On some devices this can disable G-sensor rotation.")
        : tr("Öffne BeyondStats einmal nach jedem Neustart, um Tracking zu starten. Bücher öffnen direkt im Stock-Reader und der G-Sensor bleibt verfügbar.",
             "Open BeyondStats once after each restart to start tracking. Books open directly in the stock reader and the G-sensor remains available.");
}

static const char *settings_update_hint(void)
{
    return tr("Prüft beim Start über bekanntes WLAN, ob eine neue Version auf GitHub verfügbar ist.",
              "Checks on launch over known Wi-Fi whether a new version is available on GitHub.");
}

static void settings_update_status(char *out, size_t size)
{
    if (app.update_state == UPDATE_AVAILABLE && *app.update.latest_version) {
        snprintf(out, size, "%s%s",
                 tr("Neue Version auf GitHub: ", "New version on GitHub: "),
                 app.update.latest_version);
    } else if (app.update_state == UPDATE_CURRENT) {
        snprintf(out, size, "%s",
                 tr("BeyondStats ist aktuell.", "BeyondStats is up to date."));
    } else if (app.update_state == UPDATE_ERROR) {
        snprintf(out, size, "%s", update_error_text());
    } else {
        snprintf(out, size, "%s",
                 tr("Noch nicht geprüft.", "Not checked yet."));
    }
}

static settings_dialog_layout settings_layout(void)
{
    settings_dialog_layout out;
    memset(&out, 0, sizeof(out));
    int margin = dp(20);
    int available = imax(dp(120), app.content_height - content_top());
    int max_h = imax(dp(100), available - dp(20));
    out.w = imax(dp(200), imin(dp(560), app.width - margin * 2));
    int inner_w = imax(dp(100), out.w - dp(40));

    int header_h = dp(64);
    int sec_h = dp(26);
    int row_h = dp(52);
    int check_h = dp(46);
    int sep_gap = dp(10);
    int ver_h = dp(24);
    int bottom_pad = dp(18);

    char status_buf[160];
    settings_update_status(status_buf, sizeof(status_buf));

    set_font(app.small, DGRAY);
    int auto_desc_h = TextRectHeight(inner_w, settings_autostart_desc(),
                                     ALIGN_LEFT | VALIGN_TOP);
    auto_desc_h = imax(dp(24), imin(dp(96), auto_desc_h + dp(4)));

    int upd_hint_h = TextRectHeight(inner_w, settings_update_hint(),
                                    ALIGN_LEFT | VALIGN_TOP);
    upd_hint_h = imax(dp(22), imin(dp(54), upd_hint_h + dp(4)));

    int status_h = TextRectHeight(inner_w, status_buf,
                                  ALIGN_LEFT | VALIGN_TOP);
    status_h = imax(dp(22), imin(dp(44), status_h + dp(2)));

    int gap_after_desc = dp(10);
    int gap_after_hint = dp(6);
    int gap_after_ver = dp(2);
    int gap_after_status = dp(10);

    int total_h = header_h + sec_h + row_h + auto_desc_h + gap_after_desc
        + sep_gap + sec_h + row_h + upd_hint_h + gap_after_hint
        + ver_h + gap_after_ver + status_h + gap_after_status
        + check_h + bottom_pad;

    if (total_h > max_h) {
        int overflow = total_h - max_h;
        int trim;

        trim = imin(overflow, imax(0, auto_desc_h - dp(22)));
        auto_desc_h -= trim;
        overflow -= trim;

        trim = imin(overflow, imax(0, upd_hint_h - dp(18)));
        upd_hint_h -= trim;
        overflow -= trim;

        trim = imin(overflow, imax(0, (row_h - dp(36)) * 2));
        row_h -= trim / 2;
        overflow -= (trim / 2) * 2;

        trim = imin(overflow, imax(0, check_h - dp(34)));
        check_h -= trim;
        overflow -= trim;

        if (overflow > 0) {
            int save = imin(overflow, imax(0, gap_after_desc - dp(4)));
            gap_after_desc -= save;
            overflow -= save;
            save = imin(overflow, imax(0, sep_gap - dp(4)));
            sep_gap -= save;
            overflow -= save;
            save = imin(overflow, imax(0, gap_after_hint - dp(2)));
            gap_after_hint -= save;
            overflow -= save;
            save = imin(overflow, imax(0, gap_after_status - dp(4)));
            gap_after_status -= save;
            overflow -= save;
            save = imin(overflow, imax(0, bottom_pad - dp(8)));
            bottom_pad -= save;
            overflow -= save;
            save = imin(overflow, imax(0, header_h - dp(52)));
            header_h -= save;
            overflow -= save;
            save = imin(overflow, imax(0, status_h - dp(18)));
            status_h -= save;
            overflow -= save;
        }

        total_h = header_h + sec_h + row_h + auto_desc_h + gap_after_desc
            + sep_gap + sec_h + row_h + upd_hint_h + gap_after_hint
            + ver_h + gap_after_ver + status_h + gap_after_status
            + check_h + bottom_pad;
    }

    out.h = imin(total_h, max_h);
    out.x = (app.width - out.w) / 2;
    out.y = content_top() + (available - out.h) / 2;
    out.close_w = dp(48);
    out.close_h = dp(48);
    out.close_x = out.x + out.w - dp(20) - out.close_w;
    out.close_y = out.y + dp(10);
    out.row_h = imax(1, row_h);
    out.check_h = imax(1, check_h);

    int cur = out.y + header_h;
    out.tracking_y = cur;
    cur += sec_h;
    out.autostart_y = cur;
    cur += out.row_h;
    out.autostart_desc_y = cur;
    out.autostart_desc_h = auto_desc_h;
    cur += auto_desc_h + gap_after_desc;
    out.sep_y = cur;
    cur += sep_gap;
    out.updates_y = cur;
    cur += sec_h;
    out.update_y = cur;
    cur += out.row_h;
    out.update_hint_y = cur;
    out.update_hint_h = upd_hint_h;
    cur += upd_hint_h + gap_after_hint;
    out.version_y = cur;
    cur += ver_h + gap_after_ver;
    out.status_y = cur;
    out.status_h = status_h;
    cur += status_h + gap_after_status;
    out.check_y = cur;
    return out;
}

static void draw_toggle(int x, int y, int enabled, int value)
{
    int width = dp(52);
    int height = dp(28);
    int radius = height / 2;
    int track = enabled ? (value ? BLACK : LGRAY) : 0xdddddd;
    fill_round_rect(x, y, width, height, radius, track);
    fill_circle(value ? x + width - radius : x + radius,
                y + radius, radius - dp(3), WHITE);
}

static void draw_settings_dialog(void)
{
    settings_dialog_layout layout = settings_layout();
    int inner_x = layout.x + dp(20);
    int inner_w = layout.w - dp(40);
    int toggle_w = dp(52);
    int enabled = app.autostart.available || app.autostart.enabled;
    char version[160];
    char status[160];

    DimArea(0, content_top(), app.width,
            app.content_height - content_top(), 0x777777);
    FillArea(layout.x, layout.y, layout.w, layout.h, WHITE);
    draw_dialog_border(layout.x, layout.y, layout.w, layout.h);

    set_font(app.heading, BLACK);
    text(inner_x, layout.y + dp(16),
         inner_w - layout.close_w, dp(40),
         tr("Einstellungen", "Settings"),
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    text(layout.close_x, layout.close_y,
         layout.close_w, layout.close_h, "X",
         ALIGN_CENTER | VALIGN_MIDDLE);

    set_font(app.heading, BLACK);
    text(inner_x, layout.tracking_y, inner_w, dp(26),
         tr("Tracking", "Tracking"), ALIGN_LEFT | VALIGN_MIDDLE);
    set_font(app.body, enabled ? BLACK : DGRAY);
    text(inner_x, layout.autostart_y,
         inner_w - toggle_w - dp(20), layout.row_h,
         tr("Autostart", "Autostart"),
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    draw_toggle(layout.x + layout.w - dp(20) - toggle_w,
                layout.autostart_y + (layout.row_h - dp(28)) / 2,
                enabled, app.autostart.enabled);
    set_font(app.small, DGRAY);
    text(inner_x, layout.autostart_desc_y,
         inner_w, layout.autostart_desc_h,
         settings_autostart_desc(),
         ALIGN_LEFT | VALIGN_TOP);

    DrawLine(inner_x, layout.sep_y,
             layout.x + layout.w - dp(20), layout.sep_y, LGRAY);
    set_font(app.heading, BLACK);
    text(inner_x, layout.updates_y, inner_w, dp(26),
         tr("Updates", "Updates"), ALIGN_LEFT | VALIGN_MIDDLE);
    set_font(app.body, BLACK);
    text(inner_x, layout.update_y,
         inner_w - toggle_w - dp(20), layout.row_h,
         tr("Automatisch nach Updates suchen",
            "Check for updates automatically"),
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    draw_toggle(layout.x + layout.w - dp(20) - toggle_w,
                layout.update_y + (layout.row_h - dp(28)) / 2,
                1, bs_update_auto_enabled());
    set_font(app.small, DGRAY);
    text(inner_x, layout.update_hint_y,
         inner_w, layout.update_hint_h,
         settings_update_hint(),
         ALIGN_LEFT | VALIGN_TOP);

    snprintf(version, sizeof(version), "%s: %s",
             tr("Installiert", "Installed"),
             *app.update.current_version ? app.update.current_version : "–");
    text(inner_x, layout.version_y, inner_w, dp(24), version,
         ALIGN_LEFT | VALIGN_MIDDLE | DOTS);

    settings_update_status(status, sizeof(status));
    set_font(app.small, app.update_state == UPDATE_ERROR ? BLACK : DGRAY);
    text(inner_x, layout.status_y, inner_w, layout.status_h, status,
         ALIGN_LEFT | VALIGN_TOP | DOTS);

    DrawRect(inner_x, layout.check_y, inner_w, layout.check_h, BLACK);
    set_font(app.heading, BLACK);
    text(inner_x, layout.check_y, inner_w, layout.check_h,
         tr("Jetzt prüfen", "Check now"),
         ALIGN_CENTER | VALIGN_MIDDLE);
}

static void draw_error(void)
{
    set_font(app.heading, BLACK);
    text(dp(32), content_top() + dp(60), app.width - dp(64), dp(60),
         tr("Statistiken konnten nicht geladen werden",
            "Statistics could not be loaded"),
         ALIGN_CENTER | VALIGN_MIDDLE);
    set_font(app.body, DGRAY);
    text(dp(48), content_top() + dp(140), app.width - dp(96), dp(180),
         app.error.message, ALIGN_CENTER | VALIGN_TOP);
}

static void free_loaded_tab(void)
{
    bs_reading_list_free(&app.reading);
    bs_month_free(&app.month);
    bs_reading_list_free(&app.completed);
    app.loaded_tab = -1;
}

static int load_tab(void)
{
    if (!app.context) {
        if (app.error.code == 0) {
            app.error.code = 1;
            snprintf(app.error.message, sizeof(app.error.message),
                     "%s", "Statistics database is not open");
        }
        return 0;
    }
    if (app.loaded_tab == app.tab)
        return app.error.code == 0;
    memset(&app.error, 0, sizeof(app.error));
    free_loaded_tab();
    app.loaded_tab = app.tab;
    int ok;
    if (app.tab == TAB_OVERVIEW) {
        ok = bs_load_overall(app.context, &app.overall, &app.error) == 0
            && bs_load_reading_books(app.context, &app.reading, &app.error) == 0;
        if (app.book_idx >= (int)app.reading.count)
            app.book_idx = imax(0, (int)app.reading.count - 1);
    }
    else if (app.tab == TAB_STREAK)
        ok = bs_load_year(app.context, app.real_year, &app.year, &app.error) == 0;
    else if (app.tab == TAB_CALENDAR) {
        ok = bs_load_month(app.context, app.calendar_year, app.calendar_month,
                           &app.month, &app.error) == 0;
        if (ok && app.dialog == DIALOG_DAY
            && (app.dialog_index < 0 || app.dialog_index >= app.month.days
                || !app.month.day[app.dialog_index].book_count)) {
            app.dialog = DIALOG_NONE;
            app.dialog_index = -1;
        }
    } else {
        ok = bs_load_completed_books(app.context, &app.completed,
                                     &app.error) == 0;
        if (ok && app.dialog == DIALOG_COMPLETED) {
            int found = -1;
            for (size_t i = 0; i < app.completed.count; ++i) {
                if (app.completed.books[i].book_id == app.dialog_book_id) {
                    found = (int)i;
                    break;
                }
            }
            if (found >= 0) {
                app.dialog_index = found;
            } else {
                app.dialog_index = -1;
                app.dialog = DIALOG_NONE;
            }
        }
    }
    if (!ok)
        fprintf(stderr, "BeyondStats: %s\n", app.error.message);
    return ok;
}

static void draw(void)
{
    ClearScreen();
    draw_header();
    if (!load_tab())
        draw_error();
    else if (app.tab == TAB_OVERVIEW)
        draw_overview();
    else if (app.tab == TAB_STREAK)
        draw_streak();
    else if (app.tab == TAB_CALENDAR)
        draw_calendar();
    else
        draw_completed();
    if (app.dialog == DIALOG_COMPLETED
        && (app.dialog_index < 0
            || app.dialog_index >= (int)app.completed.count))
        app.dialog = DIALOG_NONE;
    if (app.dialog == DIALOG_SETTINGS)
        draw_settings_dialog();
    else if (app.dialog != DIALOG_NONE)
        draw_detail_dialog();
    if (DrawPanel)
        DrawPanel(NULL, "", "", -1);
    FullUpdate();
}

static void shift_month(int delta)
{
    if (delta > 0 && !calendar_can_advance())
        return;
    if (delta < 0 && !calendar_can_retreat())
        return;
    free_loaded_tab();
    app.calendar_month += delta;
    if (app.calendar_month < 1) {
        app.calendar_month = 12;
        --app.calendar_year;
    } else if (app.calendar_month > 12) {
        app.calendar_month = 1;
        ++app.calendar_year;
    }
    app.dialog = DIALOG_NONE;
    draw();
}

static void show_day(int day)
{
    if (day < 1 || day > app.month.days
        || !app.month.day[day - 1].book_count)
        return;
    app.dialog = DIALOG_DAY;
    app.dialog_index = day - 1;
    app.dialog_scroll = 0;
    draw();
}

static void shift_completed_page(int delta)
{
    completed_layout layout = completed_grid_layout();
    int per_page = imax(1, layout.columns * layout.visible_rows);
    int pages = imax(1, ((int)app.completed.count + per_page - 1) / per_page);
    int page = imax(0, imin(pages - 1, app.completed_page + delta));
    if (page == app.completed_page)
        return;
    app.completed_page = page;
    draw();
}

static void show_completed_book(int index)
{
    if (index < 0 || index >= (int)app.completed.count)
        return;
    app.dialog = DIALOG_COMPLETED;
    app.dialog_index = index;
    app.dialog_book_id = app.completed.books[index].book_id;
    app.dialog_scroll = 0;
    draw();
}

static void check_for_updates(int automatic)
{
    if (app.exiting)
        return;
    if (automatic && (!bs_update_auto_enabled() || !bs_update_network_connected()))
        return;
    bs_update_info checked;
    memset(&checked, 0, sizeof(checked));
    ShowHourglass();
    int result = bs_update_check(
        &checked, automatic ? BS_UPDATE_CONNECT_NONE
                            : BS_UPDATE_CONNECT_PROMPT);
    HideHourglass();
    if (app.exiting)
        return;
    if (result == BS_UPDATE_AVAILABLE) {
        app.update = checked;
        app.update_state = UPDATE_AVAILABLE;
        if (app.dialog == DIALOG_SETTINGS)
            draw();
        char message[320];
        snprintf(message, sizeof(message),
                 tr("Neue Version (%s) verfügbar.\n\nLink:\ngithub.com/Lithexf/BeyondStats",
                    "New version (%s) is available.\n\nCheck the following link:\ngithub.com/Lithexf/BeyondStats"),
                 app.update.latest_version);
        Dialog(ICON_INFORMATION,
               tr("Neue Version verfügbar", "New version available"),
               message, tr("Schließen", "Close"), NULL, NULL);
    } else if (result == BS_UPDATE_CURRENT) {
        app.update = checked;
        app.update_state = UPDATE_CURRENT;
        if (app.dialog == DIALOG_SETTINGS)
            draw();
        if (!automatic) {
            Message(ICON_INFORMATION, tr("Update", "Update"),
                    tr("BeyondStats ist aktuell.",
                       "BeyondStats is up to date."),
                    5000);
        }
    } else if (!automatic) {
        app.update = checked;
        app.update_state = UPDATE_ERROR;
        if (app.dialog == DIALOG_SETTINGS)
            draw();
        Message(ICON_WARNING, tr("Update", "Update"),
                update_error_text(), 5000);
    }
}

static void restart_dialog_handler(int button)
{
    if (app.exiting)
        return;
    if (button == 1)
        iv_ipc_request(MSG_REBOOT, 1, NULL, 0, 0);
}

static void show_settings(void)
{
    bs_autostart_get(&app.autostart);
    bs_update_info current;
    memset(&current, 0, sizeof(current));
    if (bs_update_read_current(&current) == 0 && *current.current_version)
        snprintf(app.update.current_version,
                 sizeof(app.update.current_version),
                 "%s", current.current_version);
    app.dialog = DIALOG_SETTINGS;
    draw();
}

static unsigned long long file_sig(const char *path)
{
    struct stat st;
    if (!path || stat(path, &st) != 0)
        return 0;
    return ((unsigned long long)st.st_mtime * 1099511628211ULL)
        ^ ((unsigned long long)st.st_size * 14695981039346656037ULL);
}

static unsigned long long compute_data_sig(void)
{
    char wal[BS_PATH_MAX + 8];
    unsigned long long sig = 14695981039346656037ULL;
    const char *stats = stats_db_path();
    const char *explorer = explorer_db_path();
    sig ^= file_sig(stats);
    sig *= 1099511628211ULL;
    snprintf(wal, sizeof(wal), "%s-wal", stats);
    sig ^= file_sig(wal);
    sig *= 1099511628211ULL;
    sig ^= file_sig(explorer);
    sig *= 1099511628211ULL;
    snprintf(wal, sizeof(wal), "%s-wal", explorer);
    sig ^= file_sig(wal);
    return sig;
}

static void poll_data_changes(void)
{
    if (app.exiting)
        return;
    time_t now = time(NULL);
    struct tm local;
    localtime_r(&now, &local);
    int y = local.tm_year + 1900;
    int m = local.tm_mon + 1;
    int d = local.tm_mday;
    int date_changed = (y != app.real_year || m != app.real_month || d != app.real_day);
    if (date_changed) {
        if (y != app.real_year) {
            app.heatmap_auto_scrolled = 0;
            app.heatmap_active_day = -1;
        }
        if (app.current_year == app.real_year) {
            app.current_year = y;
            app.current_month = m;
        }
        if (app.calendar_year == app.real_year
            && app.calendar_month == app.real_month) {
            app.calendar_year = y;
            app.calendar_month = m;
        }
        app.real_year = y;
        app.real_month = m;
        app.real_day = d;
    }
    unsigned long long sig = compute_data_sig();
    if (date_changed || sig != app.data_sig) {
        app.data_sig = sig;
        if (app.dialog == DIALOG_NONE || app.dialog == DIALOG_DAY
            || app.dialog == DIALOG_COMPLETED) {
            free_loaded_tab();
            draw();
        } else {
            app.loaded_tab = -1;
        }
    }
    if (!app.exiting)
        SetWeakTimer("beyondstats-data-watch", poll_data_changes, 2000);
}

static void automatic_update(void)
{
    if (app.exiting)
        return;
    check_for_updates(1);
}

static int point_in(int x, int y, int left, int top, int width, int height)
{
    return x >= left && x < left + width && y >= top && y < top + height;
}

static void settings_pointer_up(int x, int y)
{
    settings_dialog_layout layout = settings_layout();
    int inner_x = layout.x + dp(20);
    int inner_w = layout.w - dp(40);

    if (!point_in(x, y, layout.x, layout.y, layout.w, layout.h)
        || point_in(x, y, layout.close_x, layout.close_y,
                    layout.close_w, layout.close_h)) {
        app.dialog = DIALOG_NONE;
        draw();
        return;
    }
    if (point_in(x, y, inner_x, layout.autostart_y,
                 inner_w, layout.row_h)) {
        int wanted;
        if (!app.autostart.available && !app.autostart.enabled)
            return;
        wanted = !app.autostart.enabled;
        bs_autostart_set(wanted, &app.autostart);
        draw();
        if (app.autostart.enabled == wanted && !wanted)
            Dialog(ICON_QUESTION,
                   tr("Neustart erforderlich", "Restart required"),
                   tr("Autostart ist ausgeschaltet. Starte den Reader neu, damit Bücher direkt im Stock-Reader geöffnet werden und der G-Sensor wieder funktioniert.",
                      "Autostart is off. Restart the reader so books open directly in the stock reader and G-sensor rotation works again."),
                   tr("Jetzt neu starten", "Restart now"),
                   tr("Später", "Later"), restart_dialog_handler);
        else if (app.autostart.enabled != wanted)
            Message(ICON_WARNING, tr("Autostart", "Autostart"),
                    app.autostart.message, 5000);
        return;
    }
    if (point_in(x, y, inner_x, layout.update_y,
                 inner_w, layout.row_h)) {
        if (bs_update_set_auto_enabled(!bs_update_auto_enabled()) != 0)
            Message(ICON_WARNING, tr("Update", "Update"),
                    tr("Einstellung konnte nicht gespeichert werden.",
                       "The setting could not be saved."), 5000);
        else
            draw();
        return;
    }
    if (point_in(x, y, inner_x, layout.check_y,
                 inner_w, layout.check_h)) {
        check_for_updates(0);
        return;
    }
}

static void detail_scroll_pages(int delta_pages)
{
    size_t count;
    if (!dialog_books(&count) || !count)
        return;
    dialog_layout layout = detail_dialog_layout(count);
    int visible_rows = imax(1, layout.visible_rows);
    int total_rows = imax(1, layout.total_rows);
    int pages = (total_rows + visible_rows - 1) / visible_rows;
    if (pages <= 1)
        return;
    int max_scroll = (pages - 1) * visible_rows;
    int next = app.dialog_scroll + delta_pages * visible_rows;
    if (next < 0)
        next = 0;
    if (next > max_scroll)
        next = max_scroll;
    if (next != app.dialog_scroll) {
        app.dialog_scroll = next;
        draw();
    }
}

static void pointer_up(int x, int y)
{
    if (app.dialog == DIALOG_SETTINGS) {
        settings_pointer_up(x, y);
        return;
    }
    if (app.dialog == DIALOG_COMPLETED) {
        dialog_layout layout = completed_detail_layout();
        if (!point_in(x, y, layout.x, layout.y, layout.w, layout.h)
            || point_in(x, y, layout.close_x, layout.close_y,
                        layout.close_w, layout.close_h)) {
            app.dialog = DIALOG_NONE;
            draw();
        }
        return;
    }
    if (app.dialog != DIALOG_NONE) {
        size_t count;
        dialog_books(&count);
        dialog_layout layout = detail_dialog_layout(count);
        if (!point_in(x, y, layout.x, layout.y, layout.w, layout.h)
            || point_in(x, y, layout.close_x, layout.close_y,
                        layout.close_w, layout.close_h)) {
            app.dialog = DIALOG_NONE;
            draw();
            return;
        }
        if (y >= layout.tiles_top) {
            int mid = (layout.tiles_top + layout.y + layout.h) / 2;
            detail_scroll_pages(y >= mid ? 1 : -1);
        }
        return;
    }
    if (y < app.caption_height) {
        if (x < dp(70))
            CloseApp();
        else if (x > app.width - dp(70))
            show_settings();
        return;
    }
    if (y >= app.caption_height && y < content_top()) {
        if (app.width > 0) {
            int next_tab = imax(0, imin(TAB_COUNT - 1, x * TAB_COUNT / app.width));
            if (next_tab != app.tab) {
                app.tab = next_tab;
                app.completed_page = 0;
            }
        }
        app.dialog = DIALOG_NONE;
        draw();
        return;
    }
    if (app.tab == TAB_CALENDAR && app.error.code == 0) {
        if (y >= content_top() && y < content_top() + dp(58)) {
            if (x < app.width / 3)
                shift_month(-1);
            else if (x >= app.width * 2 / 3)
                shift_month(1);
            return;
        }
        int margin = dp(28);
        int grid_top = calendar_grid_top();
        int rows = calendar_rows();
        int cell_w = imax(1, (app.width - margin * 2) / 7);
        int cell_h = imax(1, (app.content_height - grid_top - dp(16)) / rows);
        if (x >= margin && x < margin + 7 * cell_w
            && y >= grid_top && y < grid_top + rows * cell_h) {
            int cell = (y - grid_top) / cell_h * 7 + (x - margin) / cell_w;
            show_day(cell - app.month.first_weekday + 1);
        }
    } else if (app.tab == TAB_COMPLETED && app.error.code == 0) {
        completed_layout layout = completed_grid_layout();
        int per_page = imax(1, layout.columns * layout.visible_rows);
        int pages = imax(1, ((int)app.completed.count + per_page - 1) / per_page);
        if (pages > 1 && y >= app.content_height - dp(46)) {
            if (x < app.width / 3)
                shift_completed_page(-1);
            else if (x >= app.width * 2 / 3)
                shift_completed_page(1);
            return;
        }
        int col_step = layout.cell_w + layout.gap;
        int row_step = layout.tile_h + layout.gap;
        int rel_x = x - layout.margin;
        int rel_y = y - layout.grid_top;
        if (rel_x >= 0 && rel_y >= 0) {
            int col = rel_x / col_step;
            int row = rel_y / row_step;
            if (col < layout.columns && row < layout.visible_rows
                && rel_x % col_step < layout.cell_w
                && rel_y % row_step < layout.tile_h) {
                int index = app.completed_page * per_page
                    + row * layout.columns + col;
                show_completed_book(index);
            }
        }
    } else if (app.tab == TAB_STREAK && app.error.code == 0) {
        streak_heatmap_layout l = streak_layout(streak_top_bottom());
        if (l.max_scroll > 0
            && point_in(x, y, l.prev_x, l.header_y - dp(4),
                        l.btn_w, l.header_h + dp(8))) {
            app.heatmap_scroll = imax(0, app.heatmap_scroll - l.view_w * 7 / 10);
            draw();
            return;
        }
        if (l.max_scroll > 0
            && point_in(x, y, l.next_x, l.header_y - dp(4),
                        l.btn_w, l.header_h + dp(8))) {
            app.heatmap_scroll = imin(l.max_scroll,
                                      app.heatmap_scroll + l.view_w * 7 / 10);
            draw();
            return;
        }
        if (point_in(x, y, l.view_x, l.grid_y, l.view_w, l.grid_h)) {
            int step = imax(1, l.cell + l.gap);
            int week = (x - l.view_x + app.heatmap_scroll) / step;
            int row = (y - l.grid_y) / step;
            if (week >= 0 && row >= 0 && row < 7) {
                int idx = week * 7 + row - app.year.start_weekday;
                if (idx >= 0 && idx < app.year.days) {
                    app.heatmap_active_day =
                        app.heatmap_active_day == idx ? -1 : idx;
                    draw();
                    return;
                }
            }
        }
        if (app.heatmap_active_day >= 0) {
            app.heatmap_active_day = -1;
            draw();
        }
    } else if (app.tab == TAB_OVERVIEW && app.error.code == 0
               && app.reading.count > 1) {
        int top = overview_book_top();
        int cover_h = dp(165);
        if (y >= top && y < top + cover_h) {
            if (x < app.width / 3 && app.book_idx > 0) {
                --app.book_idx;
                draw();
            } else if (x >= app.width * 2 / 3
                       && app.book_idx < (int)app.reading.count - 1) {
                ++app.book_idx;
                draw();
            }
        }
    }
}

static int handler(int type, int par1, int par2)
{
    if (type == EVT_INIT) {
        if (IvSetAppCapability)
            IvSetAppCapability(1); /* APP_CAPABILITY_SUPPORT_SCREEN_INVERSION */
        if (SetPanelType)
            SetPanelType(PANEL_ENABLED);
        if (InitPanel)
            InitPanel();
        app.width = ScreenWidth();
        app.height = ScreenHeight();
        app.content_height = app.height - PanelHeight();
        app.caption_height = dp(58);
        app.tab_height = dp(58);
        if (SetApplicationCaptionHeight)
            SetApplicationCaptionHeight(app.caption_height);
        if (GetCaptionHeight) {
            int native_height = GetCaptionHeight();
            if (native_height >= dp(40) && native_height <= dp(80))
                app.caption_height = native_height;
        }
        const char *language = currentLang();
        app.german = !language || !*language || !strncmp(language, "de", 2);
        const char *family = iv_get_default_font(FONT_FAMILY);
        app.tiny = OpenFont(family, dp(14), 1);
        app.small = OpenFont(family, dp(16), 1);
        app.body = OpenFont(family, dp(18), 1);
        app.heading = OpenFont(iv_get_default_font(FONT_BOLD), dp(20), 1);
        app.metric = OpenFont(iv_get_default_font(FONT_BOLD), dp(30), 1);
        app.large = OpenFont(iv_get_default_font(FONT_BOLD), dp(40), 1);
        time_t now = time(NULL);
        struct tm local;
        localtime_r(&now, &local);
        app.current_year = local.tm_year + 1900;
        app.current_month = local.tm_mon + 1;
        app.real_year = app.current_year;
        app.real_month = app.current_month;
        app.real_day = local.tm_mday;
        app.calendar_year = app.current_year;
        app.calendar_month = app.current_month;
        app.loaded_tab = -1;
        app.dialog = DIALOG_NONE;
        app.update_state = UPDATE_IDLE;
        app.heatmap_active_day = -1;
        app.exiting = 0;
        bs_context_open(&app.context, stats_db_path(), explorer_db_path(), &app.error);
        bs_autostart_get(&app.autostart);
        bs_update_read_current(&app.update);
        app.data_sig = compute_data_sig();
        return 1;
    }
    if (type == EVT_SHOW || type == EVT_REPAINT) {
        draw();
        if (!app.auto_update_scheduled) {
            app.auto_update_scheduled = 1;
            SetWeakTimer("beyondstats-update", automatic_update, 750);
        }
        if (!app.data_watch_scheduled) {
            app.data_watch_scheduled = 1;
            SetWeakTimer("beyondstats-data-watch", poll_data_changes, 2000);
        }
        return 1;
    }
    if (type == EVT_POINTERUP) {
        pointer_up(par1, par2);
        return 1;
    }
    if (type == EVT_KEYUP) {
        if (app.dialog != DIALOG_NONE) {
            if (par1 == IV_KEY_HOME) {
                CloseApp();
                return 1;
            }
            if (par1 == IV_KEY_BACK) {
                app.dialog = DIALOG_NONE;
                draw();
                return 1;
            }
            if (app.dialog == DIALOG_DAY) {
                if (par1 == IV_KEY_UP || par1 == IV_KEY_PREV
                    || par1 == IV_KEY_PREV2)
                    detail_scroll_pages(-1);
                else if (par1 == IV_KEY_DOWN || par1 == IV_KEY_NEXT
                         || par1 == IV_KEY_NEXT2)
                    detail_scroll_pages(1);
            }
            return 1;
        }
        if (par1 == IV_KEY_BACK || par1 == IV_KEY_HOME) {
            CloseApp();
            return 1;
        }
        if (par1 == IV_KEY_MENU) {
            show_settings();
            return 1;
        }
        if (app.tab == TAB_CALENDAR
            && (par1 == IV_KEY_PREV || par1 == IV_KEY_PREV2)) {
            shift_month(-1);
            return 1;
        }
        if (app.tab == TAB_CALENDAR
            && (par1 == IV_KEY_NEXT || par1 == IV_KEY_NEXT2)) {
            shift_month(1);
            return 1;
        }
        if (app.tab == TAB_COMPLETED
            && (par1 == IV_KEY_PREV || par1 == IV_KEY_PREV2)) {
            shift_completed_page(-1);
            return 1;
        }
        if (app.tab == TAB_COMPLETED
            && (par1 == IV_KEY_NEXT || par1 == IV_KEY_NEXT2)) {
            shift_completed_page(1);
            return 1;
        }
        if (par1 == IV_KEY_LEFT || par1 == IV_KEY_PREV || par1 == IV_KEY_PREV2) {
            app.tab = (app.tab + TAB_COUNT - 1) % TAB_COUNT;
            app.completed_page = 0;
            app.dialog = DIALOG_NONE;
            draw();
            return 1;
        }
        if (par1 == IV_KEY_RIGHT || par1 == IV_KEY_NEXT || par1 == IV_KEY_NEXT2) {
            app.tab = (app.tab + 1) % TAB_COUNT;
            app.completed_page = 0;
            app.dialog = DIALOG_NONE;
            draw();
            return 1;
        }
    }
    if (type == EVT_EXIT) {
        app.exiting = 1;
        if (ClearTimer) {
            ClearTimer(poll_data_changes);
            ClearTimer(automatic_update);
        }
        free_cover_cache();
        free_loaded_tab();
        bs_context_close(app.context);
        app.context = NULL;
        if (app.tiny)
            CloseFont(app.tiny);
        if (app.small)
            CloseFont(app.small);
        if (app.body)
            CloseFont(app.body);
        if (app.heading)
            CloseFont(app.heading);
        if (app.metric)
            CloseFont(app.metric);
        if (app.large)
            CloseFont(app.large);
        return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--daemon") == 0)
        return run_daemon();
    if (argc > 1 && strcmp(argv[1], "--prepare") == 0) {
        bs_autostart_status status;
        const char *root = getenv("BEYONDSTATS_INSTALL_ROOT");
        if (!root || !*root)
            root = "/mnt/ext1";
        int icons_ok = bs_icons_install(root) == 0;
        return (bs_autostart_prepare(&status) && icons_ok) ? 0 : 1;
    }
    /* Also repair the launcher entry when InkView runs without --prepare
     * (direct launch / hard-float fallback). */
    {
        const char *prepared = getenv("BEYONDSTATS_PREPARED");
        if (!prepared || strcmp(prepared, "1") != 0) {
            const char *root = getenv("BEYONDSTATS_INSTALL_ROOT");
            if (!root || !*root)
                root = "/mnt/ext1";
            if (bs_icons_install(root) != 0)
                fprintf(stderr, "BeyondStats: icon installation failed\n");
        }
    }
    InkViewMain(handler);
    return 0;
}
````

## File: Makefile
````makefile
CC       ?= cc
CFLAGS   ?= -O2 -Wall -Wextra -std=gnu11
BUILD    ?= build
VENDOR_BUILD ?= build
RUN_BUILD = $(if $(filter /%,$(BUILD)),$(BUILD),./$(BUILD))
ASAN_BUILD ?= build-asan

# Cross-compiler image with the on-device Qt 6.8.2 headers and InkView stubs.
QT_IMG   := ghcr.io/fstanis/pocketbook-sdk-qt6-builder@sha256:1878e90fd4c9b8e736cd49b61f79cbd6fba354f6c12686a3a7c35696f2e2eb06
SDK_COMMIT := 754e436c7c24b4e2695154e2efffbf7447b4130e
HARD_FP_IMG := beyondstats-hardfp-builder
INKVIEW_INCLUDE := third_party/pocketbook-sdk-qt6/sdk/SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local/include
INKVIEW_SOURCES := inkview/main.c src/tracker.c src/stats_db.c src/stats_model.c \
	  src/daemon.c src/paths.c src/file_handler_config.c src/autostart.c src/app_icons.c src/updater.c \
	  src/bs_validate.c \
	  vendor/sqlite3.c vendor/miniz.c
PACKAGE_VERSION ?= $(shell cat VERSION 2>/dev/null || echo dev)
PACKAGE_ROOT := build-package/BeyondStats
PACKAGE_RELEASE := $(PACKAGE_ROOT)/applications/beyondstats/releases/$(PACKAGE_VERSION)
# Device mount point for the dev deploy target (override via `make deploy DEVICE=...`).
DEVICE   ?= /Volumes/PB710

UNAME_S := $(shell uname -s 2>/dev/null || echo Linux)
ifeq ($(UNAME_S),Darwin)
TEST_EXPORT_LDFLAGS := -Wl,-export_dynamic
TEST_DL_LIBS :=
else
TEST_EXPORT_LDFLAGS := -rdynamic
TEST_DL_LIBS := -ldl
endif
TEST_SQLITE_LIBS := -lpthread -lm

# ---- One-time setup: fetch the PocketBook Qt6 SDK (sparse, ~2 MB) ----
# Clones fstanis/pocketbook-sdk-qt6 at a pinned commit and its SDK submodule,
# checking out only the four files the build needs (inkview.h, hwconfig.h and two stub libs).
sdk:
	@if [ ! -d third_party/pocketbook-sdk-qt6 ]; then \
	  git init third_party/pocketbook-sdk-qt6 && \
	  git -C third_party/pocketbook-sdk-qt6 remote add origin \
	    https://github.com/fstanis/pocketbook-sdk-qt6; \
	fi
	git -C third_party/pocketbook-sdk-qt6 fetch --depth 1 origin $(SDK_COMMIT)
	git -C third_party/pocketbook-sdk-qt6 checkout --force FETCH_HEAD
	cd third_party/pocketbook-sdk-qt6 && \
	  git submodule update --init --depth 1 --filter=blob:none sdk && \
	  git -C sdk sparse-checkout set \
	    SDK-B288/usr/arm-obreey-linux-gnueabi/sysroot/usr/local

$(VENDOR_BUILD)/sqlite3.o: vendor/sqlite3.c
	mkdir -p $(VENDOR_BUILD)
	$(CC) -O2 -std=gnu11 -DSQLITE_DQS=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=1 \
	  -c vendor/sqlite3.c -o $@

$(VENDOR_BUILD)/miniz.o: vendor/miniz.c
	mkdir -p $(VENDOR_BUILD)
	$(CC) -O2 -std=gnu11 -c vendor/miniz.c -o $@

# ---- Host tests: tracker session logic (no device needed) ----
test: $(VENDOR_BUILD)/sqlite3.o $(VENDOR_BUILD)/miniz.o
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Isrc -Ivendor -o $(BUILD)/test_tracker test/test_tracker.c \
	  src/tracker.c src/stats_db.c src/bs_validate.c $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/test_tracker
	$(CC) $(CFLAGS) -Itest/include -Isrc -Ivendor \
	  -DSTATS_DIR='"/tmp/bs_daemon_test"' \
	  -DPIDFILE='"/tmp/bs_daemon_test/daemon.pid"' \
	  -DLEGACY_PIDFILE='"/tmp/bs_daemon_test/legacy.pid"' \
	  -DPROC_ROOT='"/tmp/bs_daemon_test/proc"' \
	  -o $(BUILD)/test_daemon test/test_daemon.c src/daemon.c src/tracker.c src/paths.c \
	  src/bs_validate.c $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/test_daemon
	$(CC) $(CFLAGS) -Isrc -o $(BUILD)/test_file_handler_config \
	  test/test_file_handler_config.c src/file_handler_config.c
	$(RUN_BUILD)/test_file_handler_config
	$(CC) $(CFLAGS) -Isrc \
	  -DSTATS_DIR='"/tmp/bs_autostart_test/stats"' \
	  -DSYSTEM_EXTENSIONS='"/tmp/bs_autostart_test/config/system-extensions.cfg"' \
	  -DUSER_EXTENSIONS='"/tmp/bs_autostart_test/config/extensions.cfg"' \
	  -DEXTENSIONS_BACKUP='"/tmp/bs_autostart_test/config/extensions.cfg.backup"' \
	  -DHANDLER_DIR='"/tmp/bs_autostart_test/bin"' \
	  -o $(BUILD)/test_autostart test/test_autostart.c \
	  src/autostart.c src/file_handler_config.c
	$(RUN_BUILD)/test_autostart
	$(CC) $(CFLAGS) -Isrc -Ivendor -o $(BUILD)/test_validate \
	  test/test_validate.c src/bs_validate.c
	$(RUN_BUILD)/test_validate
	$(CC) $(CFLAGS) -Isrc -Ivendor -o $(BUILD)/test_icons \
	  test/test_icons.c src/app_icons.c $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/test_icons
	$(CC) $(CFLAGS) -Isrc -Ivendor -DSTATS_DIR='"/tmp/bs_model_cache"' \
	  -DCOVER_DIR='"/tmp/bs_model_firmware_covers"' \
	  -o $(BUILD)/test_consistency test/test_consistency.c \
	  src/stats_model.c src/tracker.c src/stats_db.c src/bs_validate.c \
	  $(VENDOR_BUILD)/miniz.o $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/test_consistency
	$(CC) $(CFLAGS) -DSTATS_DIR='"/tmp/bs_model_cache"' \
	  -DCOVER_DIR='"/tmp/bs_model_firmware_covers"' \
	  -Isrc -Ivendor -o $(BUILD)/test_stats_model \
	  test/test_stats_model.c src/stats_model.c src/tracker.c src/stats_db.c \
	  src/bs_validate.c \
	  $(VENDOR_BUILD)/miniz.o $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/test_stats_model
	$(CC) $(CFLAGS) $(TEST_EXPORT_LDFLAGS) -DSTATS_DIR='"/tmp/bs_update_test"' \
	  -Isrc -Ivendor -o $(BUILD)/test_updater \
	  test/test_updater.c src/updater.c src/bs_validate.c $(VENDOR_BUILD)/sqlite3.o \
	  $(TEST_SQLITE_LIBS) $(TEST_DL_LIBS)
	$(RUN_BUILD)/test_updater
	sh test/test_launcher.sh

# Host tests with ASan/UBSan. Project sources are warnings-as-errors; the
# vendored SQLite/miniz objects stay uninstrumented for speed.
test-asan:
	$(MAKE) test BUILD=$(ASAN_BUILD) \
	  CFLAGS="-O1 -g -Wall -Wextra -Werror -std=gnu11 -fsanitize=address,undefined -fno-omit-frame-pointer"

# Short deterministic mutation smoke for validators, config, and cover parsers.
fuzz-smoke: $(VENDOR_BUILD)/sqlite3.o $(VENDOR_BUILD)/miniz.o
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -DBEYONDSTATS_FUZZ_HOOKS -Isrc -Ivendor -o $(BUILD)/fuzz_smoke \
	  test/fuzz/fuzz_smoke.c src/bs_validate.c src/file_handler_config.c \
	  src/stats_model.c src/tracker.c src/stats_db.c \
	  $(VENDOR_BUILD)/miniz.o $(VENDOR_BUILD)/sqlite3.o $(TEST_SQLITE_LIBS)
	$(RUN_BUILD)/fuzz_smoke

# Full local quality gate (tripwires, host tests, ASan/UBSan, fuzz smoke, shell syntax).
check:
	sh tools/check.sh
	sh -n packaging/BeyondStats.app test/test_launcher.sh tools/check.sh tools/check_hardfp_symbols.sh
	@if command -v shellcheck >/dev/null 2>&1; then \
	  shellcheck packaging/BeyondStats.app test/test_launcher.sh tools/check.sh tools/check_hardfp_symbols.sh; \
	fi
	$(MAKE) test
	$(MAKE) test-asan
	$(MAKE) fuzz-smoke
	$(MAKE) fuzz-smoke BUILD=$(ASAN_BUILD) \
	  CFLAGS="-O1 -g -Wall -Wextra -Werror -std=gnu11 -fsanitize=address,undefined -fno-omit-frame-pointer"

# ---- Build the app (single ELF, links the device's Qt at runtime) ----
qt:
	docker run --rm -v "$(CURDIR):/src" -w /src $(QT_IMG) bash -c '\
	  cmake -B build-qt -DCMAKE_TOOLCHAIN_FILE=/src/third_party/pocketbook-sdk-qt6/cmake/pocketbook.toolchain.cmake \
	  && cmake --build build-qt -j8'
	@echo "Built build-qt/beyondstats-qt-softfp and build-qt/beyondstats-inkview-softfp"

# ---- Qt-free InkView build for hard-float PocketBooks (PB1030/RK3566) ----
hardfp:
	sh tools/check_hardfp_symbols.sh
	docker build -q -t $(HARD_FP_IMG) -f tools/Dockerfile.hardfp .
	mkdir -p build-hardfp
	docker run --rm -v "$(CURDIR):/src" -w /src $(HARD_FP_IMG) sh -c '\
	  arm-linux-gnueabihf-gcc -fPIC -shared -Wl,-soname,libinkview.so \
	    inkview/hardfp_stubs.c -o build-hardfp/libinkview.so \
	  && arm-linux-gnueabihf-gcc $(CFLAGS) -DPLATFORM_FC \
	    -DSQLITE_DQS=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=1 \
	    -march=armv7-a -mfpu=neon -mfloat-abi=hard \
	    -I$(INKVIEW_INCLUDE) -Isrc -Ivendor $(INKVIEW_SOURCES) \
	    -Lbuild-hardfp -Wl,--no-as-needed -linkview -Wl,--as-needed \
	    -lm -lpthread -ldl -o build-hardfp/beyondstats-inkview-hardfp'
	@echo "Built build-hardfp/beyondstats-inkview-hardfp"

# ---- Installable bundle: launcher + one atomic release directory ----
package: qt hardfp
	@test -x packaging/BeyondStats.app || { \
	  echo "packaging/BeyondStats.app is missing or not executable" >&2; exit 1; }
	@case "$(PACKAGE_VERSION)" in \
	  [A-Za-z0-9]*) case "$(PACKAGE_VERSION)" in \
	    *[!A-Za-z0-9._-]*|*..*) echo "Invalid PACKAGE_VERSION: $(PACKAGE_VERSION)" >&2; exit 1;; \
	  esac;; \
	  *) echo "Invalid PACKAGE_VERSION: $(PACKAGE_VERSION)" >&2; exit 1;; \
	esac
	rm -rf "$(PACKAGE_ROOT)"
	rm -f "build-package/BeyondStats-$(PACKAGE_VERSION).zip"
	mkdir -p "$(PACKAGE_RELEASE)"
	cp packaging/BeyondStats.app "$(PACKAGE_ROOT)/applications/BeyondStats.app"
	mkdir -p "$(PACKAGE_ROOT)/applications/icons"
	cp qt/qml/beyondstats.bmp qt/qml/beyondstats_f.bmp \
	  "$(PACKAGE_ROOT)/applications/icons/"
	cp build-qt/beyondstats-qt-softfp build-qt/beyondstats-inkview-softfp \
	  build-hardfp/beyondstats-inkview-hardfp "$(PACKAGE_RELEASE)/"
	chmod +x "$(PACKAGE_ROOT)/applications/BeyondStats.app" "$(PACKAGE_RELEASE)"/*
	printf '%s\n' "$(PACKAGE_VERSION)" > "$(PACKAGE_ROOT)/applications/beyondstats/current"
	printf 'version=%s\n' "$(PACKAGE_VERSION)" > "$(PACKAGE_RELEASE)/manifest"
	cd "$(PACKAGE_RELEASE)" && { \
	  set -e; \
	  if command -v sha256sum >/dev/null 2>&1; then H="sha256sum"; else H="shasum -a 256"; fi; \
	  $$H beyondstats-qt-softfp beyondstats-inkview-softfp beyondstats-inkview-hardfp manifest > SHA256SUMS; \
	  printf '%s  BeyondStats.app\n' "$$($$H ../../../BeyondStats.app | awk '{print $$1}')" > SCRIPTS.SHA256; \
	}
	cp packaging/INSTALL.txt "$(PACKAGE_ROOT)/INSTALL.txt"
	cd "$(PACKAGE_ROOT)" && zip -qr "../BeyondStats-$(PACKAGE_VERSION).zip" INSTALL.txt applications
	@echo "Built build-package/BeyondStats-$(PACKAGE_VERSION).zip"

# ---- Dev deploy to a USB-mounted reader ----
deploy: package
	cp "$(PACKAGE_ROOT)/applications/BeyondStats.app" "$(DEVICE)/applications/BeyondStats.app"
	mkdir -p "$(DEVICE)/applications/beyondstats/releases"
	mkdir -p "$(DEVICE)/applications/icons"
	cp qt/qml/beyondstats.bmp qt/qml/beyondstats_f.bmp \
	  "$(DEVICE)/applications/icons/"
	cp -R "$(PACKAGE_ROOT)/applications/beyondstats/releases/$(PACKAGE_VERSION)" \
	  "$(DEVICE)/applications/beyondstats/releases/"
	cp "$(PACKAGE_ROOT)/applications/beyondstats/current" \
	  "$(DEVICE)/applications/beyondstats/current"
	rm -f "$(DEVICE)/applications/._BeyondStats.app"
	sync

# ---- Regenerate the launcher icons (needs Pillow) ----
icons:
	python3 tools/make_icon.py qt/qml src/app_icons_data.h

clean:
	rm -rf build build-asan build-qt build-hardfp build-package

.PHONY: sdk test test-asan fuzz-smoke check qt hardfp package deploy icons clean
````

## File: docs/HANDOVER.md
````markdown
# BeyondStats — Engineering Handover

**Date:** 2026-12-23  
**Repository:** `https://github.com/Lithexf/BeyondStats`  
**Plans:** [audit/RESOLUTION_PLAN_5.md](../audit/RESOLUTION_PLAN_5.md) (current),
[audit/RESOLUTION_PLAN_4.md](../audit/RESOLUTION_PLAN_4.md) (completed),
[audit/RESOLUTION_PLAN_v2.md](../audit/RESOLUTION_PLAN_v2.md) (superseded), and
[audit/RESOLUTION_PLAN.md](../audit/RESOLUTION_PLAN.md) (v1)

## `BeyondStats-f90` shippable live build & full Audit 5 closure (2026-12-23, `408c478`..`cdb8751`)

- **Closed all remaining Audit 5 MEDIUM/LOW items (`AUD-304`, `AUD-306`, `AUD-307`, `AUD-106`):**
  - **`408c478` (`AUD-304`):** unified `recovered = 0` and
    `<= date('now','localtime')` filters across `stats_overall()`,
    `stats_book_progress()`, `bs_load_year()`, `add_finished_book_hour_allocation()`,
    and `bs_load_month()`, with regression assertions in `test/test_stats_model.c`.
  - **`5b426e4` (`AUD-306`):** added a live `/proc/<pid>/exe` upgraded-daemon
    handoff test in `test/test_daemon.c`.
  - **`635f26c` (`AUD-307`, `AUD-106`):** removed remaining unused
    `bs_load_year_books()` and `bs_valid_relative_filename()` (migrating all
    test coverage to `bs_load_completed_books()`), refactored RFC 1952 gzip and
    FB2 XML cover extraction into pure in-memory helpers, added 5,000-iteration
    grammar-seeded mutation fuzzing for EPUB OPF, FB2 XML/base64, gzip, and
    ZIP/CBZ cover parsers in `test/fuzz/fuzz_smoke.c`, and added ASan/UBSan
    `fuzz-smoke` to `make check`.
  - **`cdb8751`:** marked [audit/RESOLUTION_PLAN_5.md](../audit/RESOLUTION_PLAN_5.md)
    complete (zero CRITICAL/HIGH/MEDIUM/actionable LOW findings) and archived
    `BeyondStats-f85` to `to_install/archive/BeyondStats-f85/`.
- **`BeyondStats-f90` live bundle:**
  - Built all three ARM EABI5 binaries (`beyondstats-qt-softfp`,
    `beyondstats-inkview-softfp`, `beyondstats-inkview-hardfp`) from commit 90
    (`cdb8751`) rootlessly via `bwrap`.
  - Populated `to_install/live/` with `BeyondStats-f90.zip` (SHA-256
    `41c44ac708706b0d08688b5d1138ef2af84f76e434f31292ebacecb53aa6706c`),
    verified `SHA256SUMS` / `SCRIPTS.SHA256` (`BeyondStats.app` only), and
    passed full `make check` (9 tripwires, `sh -n`, 10 normal + 10 ASan/UBSan
    `-Werror` suites, and normal + ASan/UBSan cover-parser fuzz smoke).
  - No GitHub release drafted (per owner request); ready for USB testing from
    `to_install/live/`.

## `BeyondStats-f85` live build & Audit 5 remediation (2026-12-23, `eccbfe9`..`02dc854`)

- **Completed book details (`eccbfe9`, `1b66016`):**
  - `src/stats_db.{h,c}` + `src/stats_model.{h,c}` + `qt/src/stats_bridge.cpp`:
    added `stats_book_span_dates()` and `days_spent` / `daysSpent` computing
    inclusive calendar days spent from start to finish (`completed_at` / latest
    session vs. earliest session).
  - `qt/qml/CompletedTab.qml`, `qt/qml/main.qml`, `inkview/main.c`: show
    compact 3-word truncated titles under each cover on the Completed shelf
    (constrained to cover width), and open a `"Book details"` / `"Buchdetails"`
    popup on tap displaying full wrapping title, full wrapping author name,
    Days spent, Time spent reading (`h m`), and Sessions spent reading.
- **Audit 5 WP-01..WP-04 (`9d4d94e`, `63ad250`, `5e759e9`, `1b66016`, `02dc854`):**
  - **WP-01 (`63ad250`):** replaced `adopt_recent_row()` in `src/tracker.c`
    with `find_latest_session_row()` so daemon restarts after `> 5 min` sleep
    breaks start a new row instead of overwriting Row 1's `end_time` across
    Row 2 (`AUD-301`); added rollback on `write_current()` failure and
    10×50 ms `acquire_pidfile()` retry after `stop_daemon()` in `src/daemon.c`
    (`AUD-306`).
  - **WP-02 (`5e759e9`):** removed `packaging/activate-release` and all dormant
    release-notes / "What's new" code & UI (`bs_update_release_notes*`,
    `releaseNotesDialog`, `draw_release_dialog`); removed `NetDisconnect` /
    `reconnect_network()`; kept only the single-attempt (10 s) check-only
    Wi-Fi notifier popup with link + Close button, checking
    `bs_update_network_connected()` on the Qt main thread and joining worker
    threads with a 12 s wait in `~StatsBridge()` (`AUD-302`).
  - **WP-03 (`1b66016`):** added `<= date('now','localtime')` guards to
    Streak year/month sums and finished-book hour allocation (`AUD-304`) plus
    Completed grid/dialog refinements.
  - **WP-04 (`02dc854`):** standardized release and archive naming everywhere
    to `BeyondStats-fXY` (hyphen, never underscore) across `to_install/archive/`
    (`BeyondStats-f33.rar`, `BeyondStats-f51.rar`, `BeyondStats-f59/`,
    `BeyondStats-f65/`, `BeyondStats-f75/`) and `docs/BUILDING.md`.
- **`BeyondStats-f85` live bundle:**
  - Built all three ARM EABI5 binaries (`beyondstats-qt-softfp`,
    `beyondstats-inkview-softfp`, `beyondstats-inkview-hardfp`) from commit 85
    (`02dc854`) rootlessly via `bwrap`.
  - Populated `to_install/live/` with `BeyondStats-f85.zip` (SHA-256
    `3bb827a1d1d9bccfd2f92c0009d62bc80dd0c0c9cd9594337220e9ddae79a16e`),
    verified `SHA256SUMS` / `SCRIPTS.SHA256` (`BeyondStats.app` only), and
    passed full `make check` (tripwires, shell syntax, 10 host test suites,
    10 ASan/UBSan `-Werror` suites, and `fuzz-smoke`).
  - No GitHub release drafted (per owner request); ready for USB testing from
    `to_install/live/`.

## `BeyondStats-f75` live build & session-average fixes (2026-12-23, `7fe6641`, `bd5e46e`)

- **Session boundary & `avg min/session` fixes (`7fe6641`):**
  - `src/stats_db.{h,c}`: merged consecutive positive same-book rows within
    `SESSION_MERGE_GAP_SECONDS` (300 s) into one logical session (covering both
    midnight splits and brief exits such as checking BeyondStats or Home),
    excluded zero-second rows from bridging, and kept the `>= 60 s` qualifying
    session threshold for both `session_count` and `avg_session_min`.
  - `src/tracker.{h,c}` + `src/daemon.c`: added `tracker_break_session()` on
    idle/sleep gaps `> PRESENCE_GAP_SECONDS` (5 min) while `eink-reader` stays
    open so separate sittings create distinct session rows instead of merging
    across hours or rewriting Day 1's `active_seconds` on overnight sleep;
    brief unlocks without page turns create zero rows.
  - `src/daemon.c`: compared `/proc/<pid>/exe` against `/proc/self/exe` when
    `daemon.pid` is already locked and gracefully replaced an older-release
    daemon on startup without requiring a reboot.
  - Verified with `make test-asan` (all 10 suites under ASan/UBSan `-Werror`),
    `sh tools/check.sh`, and InkView `-fsyntax-only -Werror`.
- **`BeyondStats-f75` live bundle (`bd5e46e`):**
  - Built all three ARM EABI5 binaries (`beyondstats-qt-softfp`,
    `beyondstats-inkview-softfp`, `beyondstats-inkview-hardfp`) from commit 75
    (`7fe6641`) rootlessly via `bwrap` and `~/.cache/beyondstats-toolchains/`.
  - Archived previous `f65` bundle to `to_install/archive/BeyondStats-f65/`
    (and later archived `f75` to `to_install/archive/BeyondStats-f75/`).
  - Populated `to_install/live/` with `BeyondStats-f75.zip` (SHA-256
    `dfd13ba8f45e89e065aef860da4340b02d005fc2f3efc6c918981970b14b05e6`),
    verified `SHA256SUMS` / `SCRIPTS.SHA256`, bumped `VERSION` to `f75`, and
    updated `packaging/INSTALL.txt` & `to_install/README_FIRST.txt`.
  - No GitHub release drafted (per owner request); ready for USB testing from
    `to_install/live/`.

## Audit 4 remediation — WP-01 through WP-05 (2026-12-23, `2f83425`..`77be5e6`)

Executed [audit/RESOLUTION_PLAN_4.md](../audit/RESOLUTION_PLAN_4.md) under locked
owner decisions D1–D5:

- **WP-01 (`2f83425`, Check-only updater, D1 & D4):** removed all Wi-Fi ZIP download,
  extraction, staging, activation, signature stub, and restart code from
  `src/updater.{h,c}`, Qt, and InkView. Kept only read-only GitHub Releases
  version checks when Wi-Fi is available, displaying a closeable popup directing
  the user to `github.com/Lithexf/BeyondStats` for manual USB updates. Fixed
  `f<N>` / `beyondstats-f<N>` / `vM.m.p-fork.<N>` version parsing and
  `QThread` shutdown/main-thread Wi-Fi prompt safety (`AUD-208`).
- **WP-02 (`8330f5c`, Migration & legacy cleanup, D3):** hardened `src/app_icons.c`
  `view.json` legacy cleanup (`ENOENT` guard, array guards, integer group
  ordering); coupled legacy `-wal`/`-shm` migration in `packaging/BeyondStats.app`
  to whether `betterstats.db` moved and added legacy `covers/` recovery; added
  automatic `betterstats-handler.app` cleanup in `src/autostart.c` once
  `BetterStats.app` is deleted.
- **WP-03 (`355ab28`, Performance):** lazy-loaded Qt tabs (`if (visible) refresh()`),
  eliminated per-book `explorer-3.db` reopens in Completed, and replaced N+1
  SQLite queries in `bs_load_year()` with a single grouped query + binary search.
- **WP-04 (`dc4c387`, Sessions & UI polish, D2):** unified qualifying reading session
  threshold to `>= 60` seconds for both `session_count` and `avg_session_min`,
  excluded recovered rows from `today_secs`, guarded `bs_load_year()` against
  future dates, added saturating duration sums, fixed InkView Overview arrow hit
  area (`AUD-205`), Completed page/dialog stability across live reload
  (`AUD-206`), UTF-8 cover fallback initials (`AUD-209`), Qt Calendar day-dialog
  refresh, Overview empty-book layout and `h`/`Std` unit, and `BEYONDSTATS_PREPARED=1`
  deduplication.
- **WP-05 (`77be5e6`, Cleanup, local `make check`, & docs, D5):** wired `bs_valid_cache_key`,
  `bs_parse_date_strict`, and `tracker_open_readonly`; removed dead `bs_log`,
  `bs_time`, `bs_check`, and unused `sha256` files; fixed remaining
  `Better-Stats-Handler` / `Better Stats` brand leaks; expanded `fuzz_smoke.c`
  to `patch_handler_config`; added `make check` local gate (no GitHub Actions
  CI); synced docs.

## Release 4 (`BeyondStats-f65` / draft `beyondstats-f66`) build & `to_install/` cleanup (2026-12-22, `1cd4f3d`)

- Built all three ARM EABI5 binaries (`beyondstats-qt-softfp`, `beyondstats-inkview-softfp`, `beyondstats-inkview-hardfp`) from commit 65 (`70886eb`) on Linux Mint without Docker by unpacking the pinned OCI toolchain images into `~/.cache/beyondstats-toolchains/` and running the exact Makefile build commands rootlessly via `bwrap`.
- Passed `sh tools/check.sh` and `make test` on host; verified all 3 ARM ELF outputs and `SHA256SUMS` / `SCRIPTS.SHA256`.
- Adopted the `fX` release naming (`VERSION` set to `f65`, package ZIP `BeyondStats-f65.zip`, SHA-256 `163caae7516e11f5230393074a1c695471c0aa66a0c8ed2c5a2b8f3b6d515fbd`); app display name remains `BeyondStats`.
- Reorganized `to_install/`:
  - `to_install/live/` holds the latest ready-to-drag bundle (`BeyondStats.app`, `icons/`, `beyondstats/`, `BeyondStats-f65.zip`, `INSTALL.txt`, `BUILD_INFO.txt`).
  - `to_install/archive/` holds older builds (`BeyondStats-f59/`, `original-upstream-v1.4.5/`, and legacy `.rar` archives).
- Saved GitHub Draft Release **Release 4 - BeyondStats f66** (`beyondstats-f66`, targeting `main`) with `BeyondStats-f65.zip` attached; ready for the owner to publish.

## Overview bottom padding / nav-bar overlap fix (2026-12-22, `4045219`)

- Symptom: on-device photo of the Qt Overview tab showed the bottom "ALL BOOKS"
  row overflowing into the firmware bottom navigation bar (`of your books
  finished` had its second line clipped, and `Books finished` / `Total reading
  time` sat directly on top of the bottom bar line).
- Root cause: extra book metadata lines (`priorSecs` + `leftSecs`), page dots,
  and longer wrapped per-book metric labels pushed the unclipped `Column`
  beyond the available tab viewport height.
- Fix (`qt/qml/OverviewTab.qml`):
  - Tightened vertical rhythm (`spacing` 20 -> 14 dp, book metadata `spacing`
    8 -> 5 dp, inner spacer 6 -> 2 dp, donut 110 -> 96 dp with 11 dp stroke,
    caption `spacing` 8 -> 6 dp), saving ~98 dp so the entire tab fits above
    the bottom bar.
  - Replaced the plain container with a clipped `Flickable`
    (`anchors.bottomMargin: Global.dp(24)`, `interactive: contentHeight > height`)
    so content cannot draw into the bottom navigation bar and falls back to
    vertical scroll only on unusually small screens or large font scales.
- Fix (`inkview/main.c`): applied matching tighter vertical spacing and 96 dp
  donut sizing in `draw_overview()`.
- Verification: `sh tools/check.sh` passed.
- **Release status:** both `50e179e` (daemon `CLOCK_BOOTTIME` / 300 s gap) and
  `4045219` (Overview bottom padding) are included in the `BeyondStats-f65`
  bundle shipped in `to_install/live/` (`1cd4f3d`) and drafted as
  `beyondstats-f66` on GitHub.

## Overview "This book today" undercount fix (2026-12-22, `50e179e`)

- Symptom: about 2 h of reading showed as ~4 min in Overview's "This book
  today" (and in every raw session total, since all of them come from the
  same `sessions.active_seconds`).
- Root cause: commit `3747359` (v2 WP-06) removed `CLOCK_BOOTTIME` from the
  daemon's presence clock and kept only `CLOCK_MONOTONIC`, which stops while
  the device is suspended. PocketBook suspends the CPU between page turns
  while a page is being read, so only the awake seconds around each page turn
  were credited.
- Fix: `src/daemon.c` `presence_clock_seconds()` uses `CLOCK_BOOTTIME`
  (falling back to `CLOCK_MONOTONIC`). That clock includes suspend and still
  never steps with the RTC. Locked standby stays excluded by
  `PRESENCE_GAP_SECONDS` and `SECONDS_PER_PAGE_CAP`. `tools/check.sh`
  now has a tripwire that fails if the daemon stops using `CLOCK_BOOTTIME`.
- `PRESENCE_GAP_SECONDS` raised from 120 s to `SECONDS_PER_PAGE_CAP` (300 s).
  With suspend counted, each gap is the time spent on one page, so the old
  limit dropped every page read slower than 2 minutes entirely. Gaps above
  5 minutes are still treated as walked away / locked.
- "Today" has never had a minimum: every recorded second counts. The 60 s
  `MIN_SESSION_SECONDS` filter applies only to the session count and average
  session length (`logical_session_stats()`).
- Overview itself was confirmed to use raw measured data only:
  `stats_book_activity()` sums `active_seconds` for this book today, and
  per-book pages/hour is measured pace only. The extrapolation
  (`estimate_prior_seconds()`) appears in Overview only in the book header's
  "Read: ~X" line, broken down as "tracked · ~prior". Otherwise it is used by
  Completed and Streak.
- Already-recorded undercounted sessions cannot be recovered; new sessions
  are measured correctly once the fixed daemon runs on the device.

## Audit 2 decisions applied (2026-12-21)

- Midnight-split reads now count as one logical session for per-book
  `session_count` and average session time; the new `stats_book_activity()`
  helper reuses `logical_session_stats()` from `stats_overall()`.
- Per-book pages/hour now shows an em dash ("no estimate") when no
  book-specific pace was measured. The overall pages/minute fallback is used
  only inside the existing `prior_seconds` extrapolation estimate, never as a
  displayed Overview value.
- Regression coverage was added in `test/test_consistency.c` for the 40 s +
  40 s midnight merge, today/session scoping, and missing per-book pace.

## Launcher logo fix (2026-12-21)

- Replaced the old launcher glyph with a new 106x128 8-bit BMP mark (solid
  open book + rising bars) in normal and focused variants. `tools/make_icon.py`
  regenerates both `qt/qml/beyondstats*.bmp` files and embeds them as
  `src/app_icons_data.h`.
- Root causes fixed: the old installer returned as soon as `U_beyondstats`
  existed, so stale/broken entries were never repaired; icon registration ran
  only in Qt `main()`, so hard-float readers (which exec InkView directly) and
  Qt-fallback paths could miss it entirely.
- Added shared `src/app_icons.c` (`bs_icons_install()`): atomically writes the
  two BMPs, updates the existing/creates the `U_beyondstats` view.json entry
  with absolute `icon`/`focused_icon` paths, appends it once to the first app
  group, backs up the original view.json, and creates a minimal view when
  absent. It is called from Qt `ensureRegistered()` and InkView `--prepare` plus
  normal InkView launch. `test/test_icons.c` covers exact embedded bytes,
  idempotent reinstall, and repair of an old wrong entry.

## Repository organization (2026-12-21)

- Guides and internal handover now live under `docs/` (`BUILDING.md`,
  `KOREADER.md`, `HANDOVER.md`, plus a `docs/README.md` index); preview images
  moved to `docs/images/`.
- Resolution records were consolidated under `audit/resolution/`; audit reports,
  maps, plans and notes remain under `audit/`.
- Main `README.md` was tightened and now includes an annotated ASCII layout and
  runtime data-flow graph.

## Unified Streak and Completed reading hours (2026-12-21)

- Extracted `estimate_prior_seconds()` from `enrich_book()` so Completed and
  Streak share the exact extrapolation formula (tracked-page speed, 5-page /
  5% offset guard, fallback). `enrich_finished_book()` is shared by
  `bs_load_completed_books()` and the new Streak allocation.
- `bs_load_year()` keeps raw recorded seconds for in-progress books, then adds
  `prior_seconds` only for finished books. Allocation rule: every recorded
  session stays on its own local calendar date; the prior estimate is split
  proportionally by `recorded seconds in period / total recorded seconds for
  the book`. A book entirely inside the requested month/year therefore adds
  exactly its Completed `book_seconds + prior_seconds` total to Streak. A book
  spanning periods contributes its pieces, never its full total twice.
- Allocation uses local-time `strftime` year/month filters, clamps negative
  values, skips zero/negative prior or recorded time, and falls back to raw
  recorded time when pages/speed/progress are unavailable. Completed totals
  remain `book_seconds + prior_seconds`; in-progress and Overview raw totals
  are unchanged.
- Tests cover: completed book wholly in the current month/year (4000 s equals
  the Completed detail), a 1000 s/1000 s two-month book splitting a 222 s
  prior estimate into 111 s + 111 s, a cross-year split (2880 s + 2880 s), and
  fallback to raw when prior is zero.

## Rebrand to BeyondStats (2026-12-21)

- Renamed the app, launcher, install directory, versioned binaries, QML
  resources, icons, updater assets, environment variables and documentation
  from BetterStats to BeyondStats. The upstream credit and original reference
  ZIP keep their original Better Stats names.
- The launcher migrates the former `system/pbreadstats` data directory and
  renames its database/WAL files to `system/beyondstats/beyondstats.db`, so
  existing reading history and settings survive the rebrand.
- Version and release folder use the total commit count: `v1.5.6-fork.59`
  corresponds to the 59th repository commit.

## Audit 3 remediation (2026-12-21)

- Owner decision: BeyondStats does **not** automatically remove the legacy
  BetterStats app, handler, launcher entry or icons. Users remove the old app
  manually; the README documents this and that the rebrand requires a manual
  USB install rather than old Check now.
- Hardened the legacy stats migration: recover legacy DB+WAL+SHM into an
  already-existing BeyondStats directory, never overwrite a new database, and
  verify/fallback-copy before removing a legacy file. Launcher tests cover the
  successful directory move and the existing-destination recovery path.
- Removed the stale `v1.3.2` release-notes build definition; release notes are
  disabled until versioned with the current build rather than showing old text.
- Completed-book metadata falls back to firmware `books_settings` when the
  stats `books` row is missing.

## Launcher ghost-entry fix (2026-12-21)

- On-device diagnosis after installing f59: `D:\system\config\desktop\view.json`
  still contained legacy `U_betterstats` in both `applications` and the
  `@General` group. Its app and `betterstats*.bmp` files had been deleted by
  the user, so the firmware showed the stale "Better Stats" tile without an
  icon. `U_beyondstats` was already correctly registered with the new icons,
  but the running launcher cached the old view until reboot.
- Device-side repair: removed `U_betterstats` and its group references directly
  from the reader's view.json (backup:
  `system/config/desktop/view.json.pre-beyondstats-cleanup`). After safe eject
  and reboot the owner confirmed BeyondStats appears in the top app row with
  its logo.
- Code fix: `bs_icons_install()` now removes the stale legacy `U_betterstats`
  registration and all group references **only when**
  `applications/BetterStats.app` no longer exists. If the old app still
  exists, its entry is preserved per the owner's manual-cleanup decision.
  `test/test_icons.c` covers both cases (old entry kept while app exists,
  removed from applications and every group after it is deleted).
- Old `betterstats-handler.app` and its extensions.cfg references remain on the
  device by design; the owner handles legacy cleanup manually.

## Historical State (v1.5.6-fork.59)

Fork build version: **v1.5.6-fork.59** - BeyondStats rebrand/audit-fix release,
with the commit-count suffix matching the 59th repository commit. Upstream BetterStats
v1.4.5 is kept separately as the reference baseline.

The v1 plan is fully implemented. The v2 re-audit is on branch
`resolution/main`; its implemented work is verified by GitHub Actions run
`50881605569` and the refreshed `v1.5.6-fork.59` install bundle is in `to_install/`.
The supplied v2 file ends after WP-09, so WP-10 through WP-17 are not defined
and cannot be executed from it; exact status and remaining partial gates are
tracked in [audit/resolution/LEDGER.md](../audit/resolution/LEDGER.md).

| Work package | Status | Commit / notes |
|---|---|---|
| WP-01 Build, launcher, line endings, Makefile, CI | Complete | `d55e5a6` |
| WP-02 OTA updater / SHA-256 / atomic activation | Complete | `2aed565` |
| WP-03 Tracker integrity, midnight splits, WAL, idle writes | Complete | `a3d8787` |
| WP-04 Daemon singleton, poll/self-pipe, inotify, reader tracking | Complete | `bc11a95` |
| WP-05 Cover extractors, `same_book`, finished/streak consistency | Complete | `60d8cea` |
| WP-06 InkView stubs, leak, clipping, covers, scaling, hit testing | Complete | `58dc323` |
| WP-07 Qt/QML bridge, dialogs, atomic `view.json`, live refresh | Complete | `68859d2` |
| WP-08 Autostart handler, config parser, reader-type enum | Complete | `c839d2b`; final enum wiring fixed in `8e7a482` |
| WP-09 Cleanup, vendor upgrades, documentation sync | Complete | `6f7ca80` |

### Completed Subpage and Overview Scoping (latest feature)

- **Removed Year UI:** deleted `qt/qml/YearTab.qml`, removed its QRC entry,
  removed `StatsBridge::yearBooks()`, removed the `docs/year.png` preview, and
  replaced InkView's `TAB_YEAR`/`draw_year`/`shift_year`/month-dialog code with
  the Completed tab. The model-level `bs_load_year_books()` helper remains as a
  tested shared statistics API for compatibility; no UI route calls it.
- **Completed tab:** added `qt/qml/CompletedTab.qml`, wired as tab index 3 in
  `main.qml` (English "Completed", German "Beendet") and `TAB_COMPLETED` in
  InkView. It shows a responsive cover grid using
  `StatsBridge::completedBooks()` / `bs_load_completed_books()`. Missing art
  renders the existing bordered initial-letter fallback; zero books renders a
  clear empty state. Qt scrolls the grid; InkView paginates with Prev/Next.
- **Detail view:** clicking a completed cover opens `completedBookDialog` (Qt)
  or `DIALOG_COMPLETED` (InkView), showing title, cover, days read, time spent
  and session count. `bookId` is included in the bridge map so the open Qt
  detail dialog can be refreshed from live data.
- **Completed stats:** for each finished book (from the shared
  `finished_books()` list, newest first), `enrich_book()` runs the existing
  `stats_book_progress()` and extrapolation path: raw measured
  `book_seconds` + `prior_seconds` = `total_secs`. `prior_seconds` uses the
  existing 1-based `cpage`/`npage` formula, ignores tiny <5-page offsets, and
  uses overall pages/minute only for that prior-time estimate when the book
  has no measured speed. It guards
  `pages_per_minute <= 0`, missing `npage`, zero progress delta, short sessions,
  and clamps negative raw time to zero. Bridge values are clamped non-negative
  before QML formatting (`Tr.fmtHM`, e.g. `2h 05m`).
- **Days/sessions:** `reading_days` is
  `COUNT(DISTINCT date(end_time,'unixepoch','localtime'))` over positive,
  non-recovered sessions for that exact `book_id`. `session_count` counts
  positive **logical** sessions: `stats_book_activity()` shares the
  `logical_session_stats()` SQL in `stats_db.c` with `stats_overall()`, merging
  contiguous midnight-split rows before counting and averaging (>60 s). Dates
  remain deduplicated in local time.
- **Overview scoping fix:** `enrich_book()` now fills per-book `today_seconds`,
  `reading_days`, `session_count`, `avg_session_min` (sessions >60 s) and
  `pages_per_min` from SQL restricted to `book_id=?1`. Displayed pages/minute
  is the book's measured pace only; when it is zero the global fallback is used
  solely inside the prior-time estimate, never for the tile. Overview's tiles
  now read `tab.book.*` and are labelled "This book today / avg min/session /
  pages per hour" in Qt and InkView. Global all-books totals remain separately
  labelled in the bottom "All books" section. When a book has no measured pace,
  both UIs show an em dash ("no estimate") instead of the global pace.
  Completed Alpha's 40 s cannot
  appear as Beta's today/session time (asserted in `test_consistency.c`).
- **Reactive updates:** existing Qt `QFileSystemWatcher`/fingerprint
  `dataChanged` listener remains; `CompletedTab` refreshes on completion,
  visibility and `onDataChanged`, and `main.qml`'s `stats.onDataChanged`
  handler refreshes an open detail dialog by `bookId` (or dismisses it if the
  book disappeared). Overview/Streak/Calendar keep their guarded handlers.
  InkView's existing 2-second data-signature poll (`poll_data_changes`) now
  reloads and redraws a visible Completed or day dialog. All Qt connections are
  owned by QML objects/StatsBridge and cleaned up on destruction; no manual
  listener remains mounted after tab/dialog unmount.
- **Known follow-ups / edge cases:** recovered rows are intentionally excluded.
  If a completed book has no `npage` or no session
  rows its time/days remain safely zero/raw. Qt QML runtime and PocketBook
  on-device rendering still need the CI/device smoke checks below.
- **Build verification:** GitHub Actions run `50881605569` on `6019d4a`
  passed Linux host tests, ASan/UBSan, tripwires, ShellCheck, Qt soft-float,
  InkView soft/hard-float compile, and packaging. The `to_install/` v1.5.6-fork.59
  bundle was refreshed from artifact `17473905609`.

### Resolution Plan v2 re-audit

- **WP-00 / WP-03** — baseline/ledger added; shared validation, logging,
  time/DST, checked-I/O header, and `VERSION` added with unit tests.
- **WP-01** — added the Qt two-failure/five-minute crash-loop guard and tests;
  CMake is C11; packaging checks its scripts; hardfp image needs `zlib1g-dev`
  because `inkview.h` includes `zlib.h` (plan assumption corrected).
- **WP-02** — added `make test-asan`, `tools/check.sh`,
  `tools/check_hardfp_symbols.sh`, and CI steps for ASan/UBSan, tripwires, and
  ShellCheck. The deliberate tripwire probe failed as expected.
- **WP-04** — added working `BEYONDSTATS_OTA=off` kill-switch and test.
  Added an atomic `previous` pointer and the D5 mode-(a) signature hook;
  release pruning and deterministic restart handshake remain unimplemented.
- **WP-05** — default journal changed from WAL to TRUNCATE, WAL opt-in via
  `-DBS_USE_WAL`; busy timeout is 5000 ms; pre-migration backup + test added.
- **WP-06** — daemon uses `CLOCK_MONOTONIC` only and closes inherited fds.
- **WP-07** — cover limit reduced to 8 MiB and ZIP entry names validated.
  ZIP compression-ratio cap added; `make fuzz-smoke` now mutates validator
  inputs. Full extractor/parser fuzz coverage remains unimplemented.
- **WP-08** — added cross-tab consistency test; performance benchmark remains
  unimplemented.
- **WP-09** — existing handler/parser behavior remains green; ShellCheck clean.
- **WP-10 through WP-17** are referenced by the v2 prompt but have no
  work-package text in the supplied 461-line file, so they are `NOT DEFINED`.

### Work completed in the final pass

1. **`8e7a482` — WP-08 follow-up**
   - The core already exposed `third_party_reader`, but the Qt bridge did not
     export it and both UIs still compared English `message` strings.
   - `AutostartStatus` now carries `thirdPartyReader`; `autostartMap()` exposes
     it as `thirdPartyReader`; InkView and `main.qml` now branch on the enum
     value instead of status prose.

2. **`6f7ca80` — WP-09**
   - Removed dead APIs/state: `StatsBridge::currentBook()`,
     `bs_load_current_book()`, `stats_book()`, `bs_book.source_path`,
     `overall_stats.{books_total,books_finished,week_pages}`, and the unused
     `today_pages` / `week_secs` fields and queries.
   - Added [src/db_util.h](../src/db_util.h) for shared strict date parsing,
     calendar helpers, and the read-only `explorer-3.db` opener. Removed the
     duplicated implementations from tracker/stats model/stats DB.
   - Moved vendored code from `qt/third_party/` to [vendor/](../vendor/) and
     updated `Makefile` and `CMakeLists.txt`.
   - Upgraded SQLite to **3.55.0** and miniz to **3.1.2**.
   - Added `-DSQLITE_DQS=0` to host tests, CMake targets, and the hard-float
     build. Project sources are compiled with `-Wall -Wextra`; the vendor
     amalgamations are exempted with `-w`.
   - Updated [README.md](../README.md), [BUILDING.md](BUILDING.md), and
     [KOREADER.md](KOREADER.md) to remove the old nonexistent-daemon claims and
     document the actual tracking model, metrics, fork links, and build layout.
   - Regenerated the stale Overview and Streak previews in [docs/](./);
     README now labels previews as illustrative sample data.
   - Extended [test/test_tracker.c](../test/test_tracker.c) to cover the shared
     strict date parser, including impossible dates such as `2024-02-31`.
   - Updated [test/test_stats_model.c](../test/test_stats_model.c) to exercise the
     reading-books API instead of the removed single-current-book API.

3. **`8ed5836` — armel linker CI follow-up**
   - The first Linux CI run reached 100% linking of the Qt target, then failed
     on armel with undefined `std::__atomic_futex_unsigned_base` symbols.
   - `QThread::create()` in Qt 6.8 expands to `std::async`, whose `std::future`
     implementation emits futex calls that the device's armel libstdc++ does
     not export.
   - Replaced the three `QThread::create()` calls in
     [qt/src/stats_bridge.cpp](../qt/src/stats_bridge.cpp) with a small
     `FunctionThread : QThread` subclass. It preserves the worker-thread
     behavior and `finished`/`deleteLater` cleanup without using
     `std::async`/`std::future`.
   - The next CI run linked both soft-float targets successfully.

4. **`3cace1e` — hardfp CI build follow-up**
   - The hardfp compile initially failed because `inkview.h` includes `zlib.h`,
     while the cross-build image had dropped `zlib1g-dev` as apparently unused.
   - Restored the header package in `tools/Dockerfile.hardfp`. The hardfp build
     and final ZIP packaging then passed in CI.

## Verification Already Performed

Run on a Windows host using a local MSYS2 install with GCC 16.2.0 and GNU Make
4.4.1. All eight host suites pass via `make test`:

- `test_tracker`
- `test_daemon`
- `test_file_handler_config`
- `test_autostart`
- `test_stats_model`
- `test_sha256`
- `test_updater`
- `test_launcher.sh`

The suite also passes with the test compiler flags upgraded to
`-Wall -Wextra -Werror`; no warnings came from project sources. The only
compiler diagnostic is miniz's upstream `#pragma message` about stdio file I/O.

Additional checks performed:

- `git status --short` was empty after the code commits.
- Searches for the removed dead symbols return no hits in project source.
- Searches for QML/InkView comparisons against the autostart message strings
  return no hits.
- `vendor/sqlite3.h` reports `SQLITE_VERSION "3.55.0"`.
- `Makefile` and `CMakeLists.txt` both contain `-DSQLITE_DQS=0`.
- No upstream `nikljuel/better-stats` references remain in `src/` or `test/`.
- No `processEvents` remains in the stats bridge and no
  `QIODevice::Truncate` remains in the installer.
- All four QML tabs have `onDataChanged` handlers guarded by visibility.

### Linux CI build and package evidence

- Latest verified workflow run: `50881605569`, commit
`6019d4a1f79e2af49e1528338dc7ee4b49758047`.
- `Host tests`: success — Linux host suite, ASan/UBSan target, tripwires, and
  ShellCheck.
- `Build and package release`: success — SDK fetch, `make qt`, `make hardfp`,
  `make package`, and artifact upload.
- Artifact `BeyondStats-package` (id `17473905609`) contains
  `BeyondStats-v1.5.6-fork.59.zip`, SHA-256
`139cfbefc0dc5c08a4b40e22a90a31fecad723c6478ab021de74b1531fb709ce`.
- The refreshed bundle was flattened into `to_install/` and re-validated:
  both script checksums and all four `SHA256SUMS` entries match; the three
  executables are ARM EABI5 ELF files (two soft-float, one hard-float with VFP
  argument registers); scripts use LF endings and have mode `0755` in the ZIP.

## Remaining Device Verification

The Linux cross-build and packaging are verified. The following hardware checks
still need a PocketBook:

1. Copy the files from `to_install/live/` (`BeyondStats.app`, `beyondstats/`
   and `icons/`) into the reader's existing `applications` folder. Do NOT
   install from `to_install/archive/original-upstream-v1.4.5/`, which is only the
   unmodified upstream reference release. Then run an on-device smoke test:
   install via USB, verify Overview/Streak/Calendar/Completed metrics, read
   EPUB/FB2/CBZ, check phantom-time behavior, dark-mode covers, Back-key dialog
   handling, and Wi-Fi version-check notification popup.
2. Specifically exercise the newly wired autostart reader-type enum in Qt and
   InkView settings, since host tests cover the C enum values but not the UI
   presentation.

The original upstream reference folder includes the official
`BetterStats-v1.4.5.zip` archive and text metadata in git. Its extracted ELF
copies remain local-only because GitHub push protection rejects them on
false-positive Google OAuth client strings; extract the tracked ZIP if a local
executable copy of upstream is needed.

## Useful Commands

On Linux/WSL with Docker available:

```sh
make test
make sdk
make qt
make hardfp
make package
```

Expected test output ends with:

```text
all tracker tests ok
all daemon tests ok
all file-handler config tests ok
all autostart tests ok
all stats-model tests ok
all sha256 tests ok
all updater tests ok
all launcher tests ok
```

## Local Windows Toolchain Notes (Historical)

If running host tests on Windows via MSYS2:

- Configure the MSYS2 root mount with `acl,override` so `chmod`/`X_OK`
  tests work on NTFS.
- Run with `MSYS=winsymlinks:nativestrict` so symlink rejection tests create
  real links.
- A normal Linux host does not need any of these MSYS2 adjustments.

## Key Files for the Next Engineer

- [audit/RESOLUTION_PLAN_4.md](../audit/RESOLUTION_PLAN_4.md) — current Audit 4
  remediation plan and verification criteria.
- [audit/AUDIT_REPORT_4.md](../audit/AUDIT_REPORT_4.md) — latest full audit findings.
- [Makefile](../Makefile) — `make check`, host tests, cross builds, packaging.
- [CMakeLists.txt](../CMakeLists.txt) — Qt/InkView target definitions and vendor
  source list.
- [src/db_util.h](../src/db_util.h) — shared date/database helpers.
- [qt/src/installer.cpp](../qt/src/installer.cpp) and
  [qt/qml/main.qml](../qt/qml/main.qml) — Qt autostart enum plumbing and update popup.
- [inkview/main.c](../inkview/main.c) — InkView UI, autostart enum usage, and update popup.
- GitHub Actions CI is intentionally not enabled; use the local `make check`
  and build targets above.
- `to_install/live/` — latest prebuilt bundle; `to_install/archive/` holds older
  fork builds and the unmodified upstream v1.4.5 reference.

No known unresolved code item remains from the plan; the open work is on-device
verification listed above.
````

## File: src/stats_model.c
````c
#include "stats_model.h"

#include "daemon.h"
#include "db_util.h"
#include "bs_validate.h"
#include "stats_db.h"
#include "tracker.h"
#include "miniz.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define BS_COVER_LIMIT (8U * 1024U * 1024U)

struct bs_context {
    sqlite3 *stats;
    char explorer_path[BS_PATH_MAX];
};

typedef struct {
    int year;
    int month;
    int day;
} bs_date;

typedef struct {
    int64_t book_id;
    bs_date day;
    char title[BS_TITLE_MAX];
    char author[BS_AUTHOR_MAX];
    char words[BS_TITLE_MAX];
    char cover_key[128];
    char cover_path[BS_PATH_MAX];
    int cpage;
    int npage;
    int has_file;
} finished_book;

typedef struct {
    finished_book *items;
    size_t count;
} finished_list;

static void clear_error(bs_error *error)
{
    if (error)
        memset(error, 0, sizeof(*error));
}

static int fail(bs_error *error, int code, const char *message)
{
    if (error) {
        error->code = code;
        snprintf(error->message, sizeof(error->message), "%s",
                 message ? message : "Unknown error");
    }
    return -1;
}

static int sql_fail(bs_error *error, sqlite3 *db, const char *prefix)
{
    char message[BS_MESSAGE_MAX];
    snprintf(message, sizeof(message), "%s: %s", prefix,
             db ? sqlite3_errmsg(db) : "database unavailable");
    return fail(error, 2, message);
}

static int file_exists(const char *path)
{
    return path && *path && access(path, F_OK) == 0;
}

static int safe_cache_key(const char *key);

/* v1.3.1: CBZ covers were extracted from a random ZIP entry instead of the
 * alphabetically first image.  Delete cached covers for CBZ books that still
 * exist on the device so resolve_cover re-extracts them with the fixed order. */
static void invalidate_cbz_covers(const bs_context *context)
{
    static const char marker[] = STATS_DIR "/cbz-cover-fix";
    if (file_exists(marker))
        return;
    sqlite3 *db = bs_open_explorer(context->explorer_path);
    if (!db)
        return;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT lower(hex(f.fast_hash))"
        " FROM files f WHERE lower(f.filename) LIKE '%.cbz'";
    int ok = 0;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK) {
        static const char *exts[] = {".png", ".jpg", ".gif", ".bmp", ".img"};
        int rc;
        ok = 1;
        while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
            const char *key = (const char *)sqlite3_column_text(st, 0);
            if (!safe_cache_key(key))
                continue;
            char path[BS_PATH_MAX];
            size_t e;
            for (e = 0; e < sizeof(exts) / sizeof(exts[0]); ++e) {
                snprintf(path, sizeof(path), COVER_CACHE_DIR "/%s%s", key, exts[e]);
                if (unlink(path) != 0 && errno != ENOENT)
                    ok = 0;
            }
        }
        if (rc != SQLITE_DONE)
            ok = 0;
    }
    sqlite3_finalize(st);
    sqlite3_close(db);
    if (!ok)
        return;
    FILE *f = fopen(marker, "w");
    if (f)
        fclose(f);
}

static int day_of_year(bs_date date)
{
    int out = date.day;
    int month;
    for (month = 1; month < date.month; ++month)
        out += bs_days_in_month(date.year, month);
    return out;
}

static bs_date date_from_day(int year, int day)
{
    bs_date out = {year, 1, day};
    while (out.month < 12 && out.day > bs_days_in_month(year, out.month)) {
        out.day -= bs_days_in_month(year, out.month);
        ++out.month;
    }
    return out;
}

/* Sakamoto's algorithm, converted to Monday=0. */
static int weekday(bs_date date)
{
    static const int offset[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int year = date.year - (date.month < 3);
    int sunday_zero =
        (year + year / 4 - year / 100 + year / 400
         + offset[date.month - 1] + date.day) % 7;
    return (sunday_zero + 6) % 7;
}

static int parse_date(const char *text, bs_date *out)
{
    return bs_parse_date(text, &out->year, &out->month, &out->day);
}

static void format_date(char out[11], bs_date date)
{
    if (date.year < 0 || date.year > 9999 || date.month < 1
        || date.month > 12 || date.day < 1 || date.day > 31) {
        out[0] = '\0';
        return;
    }
    snprintf(out, 11, "%04d-%02d-%02d", date.year, date.month, date.day);
}

/* Exact proleptic Gregorian day number (1970-01-01 = 0), immune to DST. */
static int64_t days_from_civil(bs_date date)
{
    int64_t y = date.year - (date.month <= 2);
    int64_t era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153u * (unsigned)(date.month + (date.month > 2 ? -3 : 9)) + 2u) / 5u
                   + (unsigned)date.day - 1u;
    unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return era * 146097 + (int64_t)doe - 719468;
}

static bs_date civil_from_days(int64_t z)
{
    z += 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    int64_t y = (int64_t)yoe + era * 400;
    unsigned doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    unsigned mp = (5u * doy + 2u) / 153u;
    unsigned d = doy - (153u * mp + 2u) / 5u + 1u;
    unsigned m = mp < 10u ? mp + 3u : mp - 9u;
    bs_date out;
    out.year = (int)(y + (m <= 2u));
    out.month = (int)m;
    out.day = (int)d;
    return out;
}

static int compare_i64(const void *a, const void *b)
{
    int64_t l = *(const int64_t *)a;
    int64_t r = *(const int64_t *)b;
    return (l > r) - (l < r);
}

static void current_local_ym(int *year, int *month)
{
    time_t now = time(NULL);
    struct tm local;
    localtime_r(&now, &local);
    if (year)
        *year = local.tm_year + 1900;
    if (month)
        *month = local.tm_mon + 1;
}

static void normalize_title(const char *title, char out[BS_TITLE_MAX])
{
    size_t at = 0;
    int space = 1;
    const unsigned char *p = (const unsigned char *)title;
    while (*p && at + 1 < BS_TITLE_MAX) {
        unsigned char c = *p++;
        if (c >= 0x80 || isalnum(c)) {
            out[at++] = c < 0x80 ? (char)tolower(c) : (char)c;
            space = 0;
        } else if (!space) {
            out[at++] = ' ';
            space = 1;
        }
    }
    if (at > 0 && out[at - 1] == ' ')
        --at;
    out[at] = '\0';
}

static int same_book(const char *a, const char *b)
{
    return a && b && *a != '\0' && strcmp(a, b) == 0;
}

static int ends_with_ci(const char *s, const char *suffix)
{
    if (!s || !suffix)
        return 0;
    size_t slen = strlen(s);
    size_t suflen = strlen(suffix);
    return slen >= suflen && strcasecmp(s + slen - suflen, suffix) == 0;
}

static int safe_cache_key(const char *key)
{
    if (!key)
        return 0;
    return bs_valid_cache_key(key, strlen(key));
}

static int safe_zip_path(const char *path)
{
    const char *segment = path;
    const char *p;
    if (!path || !*path || path[0] == '/' || path[0] == '\\'
        || strchr(path, '\\') || strchr(path, ':'))
        return 0;
    for (p = path; ; ++p) {
        if (*p == '/' || *p == '\0') {
            size_t len = (size_t)(p - segment);
            if (len == 2 && segment[0] == '.' && segment[1] == '.')
                return 0;
            if (*p == '\0')
                break;
            segment = p + 1;
        }
    }
    return 1;
}

static int normalized_zip_path(const char *opf, const char *href,
                               char out[BS_PATH_MAX])
{
    if (!href || !*href || *href == '/' || *href == '\\'
        || strchr(href, '\\') || strchr(href, ':'))
        return 0;
    const char *slash = strrchr(opf, '/');
    char joined[BS_PATH_MAX * 2];
    int n = slash
        ? snprintf(joined, sizeof(joined), "%.*s/%s", (int)(slash - opf), opf, href)
        : snprintf(joined, sizeof(joined), "%s", href);
    if (n < 0 || (size_t)n >= sizeof(joined))
        return 0;

    size_t length = 0;
    const char *at = joined;
    while (*at) {
        const char *end = strchr(at, '/');
        size_t segment = end ? (size_t)(end - at) : strlen(at);
        if (segment == 2 && at[0] == '.' && at[1] == '.') {
            if (!length)
                return 0;
            while (length && out[length - 1] != '/')
                --length;
            if (length)
                --length;
        } else if (segment && !(segment == 1 && at[0] == '.')) {
            if (length && length + 1 < BS_PATH_MAX)
                out[length++] = '/';
            if (length + segment >= BS_PATH_MAX)
                return 0;
            memcpy(out + length, at, segment);
            length += segment;
        }
        if (!end)
            break;
        at = end + 1;
    }
    out[length] = '\0';
    return safe_zip_path(out);
}

static void xml_decode(char *text)
{
    struct entity { const char *from; char to; } entities[] = {
        {"&amp;", '&'}, {"&quot;", '"'}, {"&apos;", '\''},
        {"&lt;", '<'}, {"&gt;", '>'}
    };
    char *read = text;
    char *write = text;
    while (*read) {
        size_t i;
        int matched = 0;
        for (i = 0; i < sizeof(entities) / sizeof(entities[0]); ++i) {
            size_t n = strlen(entities[i].from);
            if (strncmp(read, entities[i].from, n) == 0) {
                *write++ = entities[i].to;
                read += n;
                matched = 1;
                break;
            }
        }
        if (!matched)
            *write++ = *read++;
    }
    *write = '\0';
}

static int hex_digit(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

static void percent_decode(char *text)
{
    char *read = text;
    char *write = text;
    while (*read) {
        if (read[0] == '%' && read[1] && read[2]) {
            int hi = hex_digit(read[1]);
            int lo = hex_digit(read[2]);
            if (hi >= 0 && lo >= 0) {
                unsigned char byte = (unsigned char)((hi << 4) | lo);
                if (byte != '\0')
                    *write++ = (char)byte;
                read += 3;
                continue;
            }
        }
        *write++ = *read++;
    }
    *write = '\0';
}

/* Advance *cursor to the next XML tag '<...>', skipping XML comments and CDATA
 * sections and respecting quotes inside tag attributes. */
static int next_xml_tag(const char **cursor, const char *end,
                        const char **tag_start, const char **tag_end)
{
    const char *p = *cursor;
    while (p < end && (p = memchr(p, '<', (size_t)(end - p))) != NULL) {
        if (end - p >= 4 && memcmp(p, "<!--", 4) == 0) {
            const char *q = p + 4;
            const char *close = NULL;
            while ((size_t)(end - q) >= 3) {
                if (q[0] == '-' && q[1] == '-' && q[2] == '>') {
                    close = q + 3;
                    break;
                }
                ++q;
            }
            if (!close) {
                *cursor = end;
                return 0;
            }
            p = close;
            continue;
        }
        if (end - p >= 9 && memcmp(p, "<![CDATA[", 9) == 0) {
            const char *q = p + 9;
            const char *close = NULL;
            while ((size_t)(end - q) >= 3) {
                if (q[0] == ']' && q[1] == ']' && q[2] == '>') {
                    close = q + 3;
                    break;
                }
                ++q;
            }
            if (!close) {
                *cursor = end;
                return 0;
            }
            p = close;
            continue;
        }
        const char *q = p + 1;
        char in_quote = 0;
        while (q < end) {
            if (in_quote) {
                if (*q == in_quote)
                    in_quote = 0;
            } else if (*q == '\'' || *q == '"') {
                in_quote = *q;
            } else if (*q == '>') {
                break;
            }
            ++q;
        }
        if (q >= end) {
            *cursor = end;
            return 0;
        }
        *tag_start = p + 1;
        *tag_end = q;
        *cursor = q + 1;
        return 1;
    }
    *cursor = end;
    return 0;
}

static int xml_attr_ex(const char *tag, size_t tag_len, const char *name,
                       int match_local, char *out, size_t out_size)
{
    const char *p = tag;
    const char *end = tag + tag_len;
    size_t name_len = strlen(name);

    /* Skip element tag name before parsing attributes. */
    while (p < end && !isspace((unsigned char)*p) && *p != '/' && *p != '>')
        ++p;

    while (p < end) {
        while (p < end && (isspace((unsigned char)*p) || *p == '/'))
            ++p;
        if (p >= end)
            break;
        const char *attr_start = p;
        while (p < end && (isalnum((unsigned char)*p) || *p == '-'
                           || *p == '_' || *p == ':' || *p == '.'))
            ++p;
        const char *attr_end = p;
        if (attr_end == attr_start) {
            ++p;
            continue;
        }
        while (p < end && isspace((unsigned char)*p))
            ++p;
        if (p >= end || *p != '=')
            continue;
        ++p;
        while (p < end && isspace((unsigned char)*p))
            ++p;
        if (p >= end || (*p != '\'' && *p != '"'))
            continue;
        char quote = *p++;
        const char *val_start = p;
        while (p < end && *p != quote)
            ++p;
        if (p >= end)
            return 0;
        const char *val_end = p;
        ++p;

        const char *cmp_start = attr_start;
        if (match_local) {
            const char *q;
            for (q = attr_start; q < attr_end; ++q)
                if (*q == ':')
                    cmp_start = q + 1;
        }
        if ((size_t)(attr_end - cmp_start) == name_len
            && memcmp(cmp_start, name, name_len) == 0) {
            if (out_size == 0)
                return 1;
            size_t n = (size_t)(val_end - val_start);
            if (n >= out_size)
                n = out_size - 1;
            memcpy(out, val_start, n);
            out[n] = '\0';
            xml_decode(out);
            return 1;
        }
    }
    return 0;
}

static int xml_attr(const char *tag, size_t tag_len, const char *name,
                    char *out, size_t out_size)
{
    return xml_attr_ex(tag, tag_len, name, 0, out, out_size);
}

static int xml_attr_local(const char *tag, size_t tag_len, const char *name,
                          char *out, size_t out_size)
{
    return xml_attr_ex(tag, tag_len, name, 1, out, out_size);
}

static int has_xml_token(const char *list, const char *token)
{
    size_t tok_len = strlen(token);
    const char *p = list;
    while (*p) {
        while (*p && isspace((unsigned char)*p))
            ++p;
        const char *start = p;
        while (*p && !isspace((unsigned char)*p))
            ++p;
        if ((size_t)(p - start) == tok_len && memcmp(start, token, tok_len) == 0)
            return 1;
    }
    return 0;
}

static int local_tag_is(const char *tag, size_t tag_len, const char *name)
{
    const char *p = tag;
    const char *end = tag + tag_len;
    const char *local = tag;
    while (p < end && !isspace((unsigned char)*p) && *p != '/' && *p != '>') {
        if (*p == ':')
            local = p + 1;
        ++p;
    }
    return (size_t)(p - local) == strlen(name)
        && memcmp(local, name, strlen(name)) == 0;
}

static int find_first_attr(const char *xml, size_t length, const char *tag_name,
                           const char *attr, char *out, size_t out_size)
{
    const char *p = xml;
    const char *end = xml + length;
    const char *tag_start = NULL;
    const char *tag_end = NULL;
    while (next_xml_tag(&p, end, &tag_start, &tag_end)) {
        if (tag_start < tag_end && *tag_start != '/' && *tag_start != '!'
            && *tag_start != '?'
            && local_tag_is(tag_start, (size_t)(tag_end - tag_start), tag_name)
            && xml_attr(tag_start, (size_t)(tag_end - tag_start), attr,
                        out, out_size))
            return 1;
    }
    return 0;
}

static void *zip_entry(mz_zip_archive *zip, const char *name, size_t *size)
{
    if (!name || !bs_valid_zip_entry_name(name, strlen(name)))
        return NULL;
    int index = mz_zip_reader_locate_file(zip, name, NULL, 0);
    mz_zip_archive_file_stat stat;
    if (index < 0 || !mz_zip_reader_file_stat(zip, (mz_uint)index, &stat)
        || stat.m_is_directory || !stat.m_is_supported
        || stat.m_uncomp_size == 0 || stat.m_uncomp_size > BS_COVER_LIMIT
        || (stat.m_comp_size > 0
            && stat.m_uncomp_size
                   > (mz_uint64)stat.m_comp_size * 200 + 65536))
        return NULL;
    return mz_zip_reader_extract_to_heap(zip, (mz_uint)index, size, 0);
}

static int opf_cover_href(const char *xml, size_t length, char *href,
                          size_t href_size)
{
    char cover_id[128] = "";
    const char *p = xml;
    const char *end = xml + length;
    const char *tag_start = NULL;
    const char *tag_end = NULL;
    while (next_xml_tag(&p, end, &tag_start, &tag_end)) {
        if (tag_start >= tag_end || *tag_start == '/' || *tag_start == '!'
            || *tag_start == '?')
            continue;
        size_t tag_len = (size_t)(tag_end - tag_start);
        if (local_tag_is(tag_start, tag_len, "meta")) {
            char name[64];
            if (xml_attr(tag_start, tag_len, "name", name, sizeof(name))
                && strcmp(name, "cover") == 0)
                xml_attr(tag_start, tag_len, "content", cover_id, sizeof(cover_id));
        } else if (local_tag_is(tag_start, tag_len, "item")) {
            char props[256] = "";
            char item_href[BS_PATH_MAX] = "";
            xml_attr(tag_start, tag_len, "properties", props, sizeof(props));
            xml_attr(tag_start, tag_len, "href", item_href, sizeof(item_href));
            if (*item_href && has_xml_token(props, "cover-image")) {
                snprintf(href, href_size, "%s", item_href);
                return 1;
            }
        }
    }

    p = xml;
    while (*cover_id && next_xml_tag(&p, end, &tag_start, &tag_end)) {
        if (tag_start >= tag_end || *tag_start == '/' || *tag_start == '!'
            || *tag_start == '?')
            continue;
        size_t tag_len = (size_t)(tag_end - tag_start);
        if (local_tag_is(tag_start, tag_len, "item")) {
            char id[128] = "";
            xml_attr(tag_start, tag_len, "id", id, sizeof(id));
            if (strcmp(id, cover_id) == 0
                && xml_attr(tag_start, tag_len, "href", href, href_size))
                return 1;
        }
    }

    /* Common malformed EPUB fallback: image item whose id contains cover. */
    p = xml;
    while (next_xml_tag(&p, end, &tag_start, &tag_end)) {
        if (tag_start >= tag_end || *tag_start == '/' || *tag_start == '!'
            || *tag_start == '?')
            continue;
        size_t tag_len = (size_t)(tag_end - tag_start);
        if (local_tag_is(tag_start, tag_len, "item")) {
            char id[128] = "";
            char type[64] = "";
            xml_attr(tag_start, tag_len, "id", id, sizeof(id));
            xml_attr(tag_start, tag_len, "media-type", type, sizeof(type));
            size_t i;
            for (i = 0; id[i]; ++i)
                id[i] = (char)tolower((unsigned char)id[i]);
            if (strstr(id, "cover") && strncasecmp(type, "image/", 6) == 0
                && xml_attr(tag_start, tag_len, "href", href, href_size))
                return 1;
        }
    }
    return 0;
}

static int write_cover(const char *path, const void *data, size_t size)
{
    char temp[BS_PATH_MAX + 32];
    snprintf(temp, sizeof(temp), "%s.tmp.%ld", path, (long)getpid());
    FILE *file = fopen(temp, "wb");
    if (!file)
        return 0;
    int ok = fwrite(data, 1, size, file) == size && fflush(file) == 0;
    if (fclose(file) != 0)
        ok = 0;
    if (ok)
        ok = rename(temp, path) == 0;
    if (!ok)
        unlink(temp);
    return ok;
}

static const char *cover_extension(const char *href)
{
    const char *dot = strrchr(href, '.');
    if (!dot)
        return ".img";
    if (!strcasecmp(dot, ".jpg") || !strcasecmp(dot, ".jpeg"))
        return ".jpg";
    if (!strcasecmp(dot, ".png"))
        return ".png";
    if (!strcasecmp(dot, ".gif"))
        return ".gif";
    if (!strcasecmp(dot, ".bmp"))
        return ".bmp";
    return ".img";
}

static int cached_cover(const char *key, char out[BS_PATH_MAX])
{
    static const char *extensions[] = {".png", ".jpg", ".gif", ".bmp", ".img"};
    size_t i;
    for (i = 0; i < sizeof(extensions) / sizeof(extensions[0]); ++i) {
        snprintf(out, BS_PATH_MAX, COVER_CACHE_DIR "/%s%s", key, extensions[i]);
        if (file_exists(out))
            return 1;
    }
    out[0] = '\0';
    return 0;
}

static int extract_epub_cover(const char *epub, const char *key,
                              char out[BS_PATH_MAX])
{
    if (!file_exists(epub) || !safe_cache_key(key))
        return 0;
    if (cached_cover(key, out))
        return 1;

    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    if (!mz_zip_reader_init_file(&zip, epub, 0))
        return 0;

    size_t container_size = 0;
    char *container = zip_entry(&zip, "META-INF/container.xml", &container_size);
    char opf[BS_PATH_MAX] = "";
    int ok = container
        && find_first_attr(container, container_size, "rootfile", "full-path",
                           opf, sizeof(opf))
        && safe_zip_path(opf);
    mz_free(container);

    size_t opf_size = 0;
    char *opf_xml = ok ? zip_entry(&zip, opf, &opf_size) : NULL;
    char href[BS_PATH_MAX] = "";
    ok = opf_xml && opf_cover_href(opf_xml, opf_size, href, sizeof(href));
    mz_free(opf_xml);

    char entry[BS_PATH_MAX] = "";
    char decoded_href[BS_PATH_MAX] = "";
    if (ok) {
        char *fragment = strchr(href, '#');
        if (fragment)
            *fragment = '\0';
        snprintf(decoded_href, sizeof(decoded_href), "%s", href);
        percent_decode(decoded_href);
        ok = normalized_zip_path(opf, decoded_href, entry);
    }

    size_t image_size = 0;
    void *image = ok ? zip_entry(&zip, entry, &image_size) : NULL;
    if (!image && ok && strcmp(entry, decoded_href) != 0
        && safe_zip_path(decoded_href))
        image = zip_entry(&zip, decoded_href, &image_size);
    if (!image && ok && strcmp(decoded_href, href) != 0) {
        char raw_entry[BS_PATH_MAX] = "";
        if (normalized_zip_path(opf, href, raw_entry))
            image = zip_entry(&zip, raw_entry, &image_size);
    }
    ok = image != NULL && image_size > 0;
    if (ok) {
        mkdir(STATS_DIR, 0755);
        mkdir(COVER_CACHE_DIR, 0755);
        snprintf(out, BS_PATH_MAX, COVER_CACHE_DIR "/%s%s", key,
                 cover_extension(decoded_href));
        ok = write_cover(out, image, image_size);
    }
    mz_free(image);
    mz_zip_reader_end(&zip);
    if (!ok)
        out[0] = '\0';
    return ok;
}

static int is_cbz_junk_entry(const char *filename)
{
    if (!filename || !*filename)
        return 1;
    const char *p = filename;
    while (*p) {
        const char *slash = strpbrk(p, "/\\");
        size_t len = slash ? (size_t)(slash - p) : strlen(p);
        if (slash && len == 8 && strncasecmp(p, "__MACOSX", 8) == 0)
            return 1;
        if (!slash) {
            if (len >= 2 && p[0] == '.' && p[1] == '_')
                return 1;
            break;
        }
        p = slash + 1;
    }
    return 0;
}

static int extract_cbz_cover(const char *cbz, const char *key,
                             char out[BS_PATH_MAX])
{
    if (!file_exists(cbz) || !safe_cache_key(key))
        return 0;
    if (cached_cover(key, out))
        return 1;

    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    if (!mz_zip_reader_init_file(&zip, cbz, 0))
        return 0;

    int ok = 0;
    mz_uint i, best_idx = 0;
    int have_best = 0;
    char best_name[MZ_ZIP_MAX_ARCHIVE_FILENAME_SIZE] = {0};
    const char *best_ext = NULL;
    for (i = 0; i < mz_zip_reader_get_num_files(&zip); ++i) {
        mz_zip_archive_file_stat stat;
        if (!mz_zip_reader_file_stat(&zip, i, &stat) || stat.m_is_directory
            || !stat.m_is_supported || stat.m_uncomp_size == 0
            || stat.m_uncomp_size > BS_COVER_LIMIT
            || (stat.m_comp_size > 0
                && stat.m_uncomp_size
                       > (mz_uint64)stat.m_comp_size * 200 + 65536)
            || !bs_valid_zip_entry_name(stat.m_filename,
                                        strlen(stat.m_filename))
            || is_cbz_junk_entry(stat.m_filename))
            continue;
        const char *extension = cover_extension(stat.m_filename);
        if (!strcmp(extension, ".img"))
            continue;
        if (!have_best || strcasecmp(stat.m_filename, best_name) < 0) {
            best_idx = i;
            have_best = 1;
            snprintf(best_name, sizeof(best_name), "%s", stat.m_filename);
            best_ext = extension;
        }
    }
    if (have_best) {
        size_t image_size = 0;
        void *image = mz_zip_reader_extract_to_heap(&zip, best_idx,
                                                     &image_size, 0);
        if (image && image_size) {
            mkdir(STATS_DIR, 0755);
            mkdir(COVER_CACHE_DIR, 0755);
            snprintf(out, BS_PATH_MAX, COVER_CACHE_DIR "/%s%s", key, best_ext);
            ok = write_cover(out, image, image_size);
        }
        mz_free(image);
    }
    mz_zip_reader_end(&zip);
    if (!ok)
        out[0] = '\0';
    return ok;
}

static size_t base64_decode(const char *src, size_t src_len,
                            unsigned char *dst, size_t dst_cap)
{
    static const unsigned char table[256] = {
        ['A']=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,
        ['a']=26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,
        ['0']=52,53,54,55,56,57,58,59,60,61, ['+']=62, ['/']=63
    };
    size_t out = 0;
    unsigned int buf = 0;
    int bits = 0;
    size_t i;
    for (i = 0; i < src_len && out < dst_cap; ++i) {
        unsigned char c = (unsigned char)src[i];
        if (c == '=' || c == '\0') break;
        if (isspace(c)) continue;
        if (!isalnum(c) && c != '+' && c != '/') break;
        buf = (buf << 6) | table[c];
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            dst[out++] = (unsigned char)(buf >> bits);
        }
    }
    return out;
}

static int read_plain_file(const char *path, char **data, size_t *size)
{
    struct stat st;
    *data = NULL;
    *size = 0;
    if (stat(path, &st) != 0 || st.st_size <= 0
        || (size_t)st.st_size > BS_COVER_LIMIT)
        return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    *data = malloc((size_t)st.st_size + 1);
    if (!*data) { fclose(f); return 0; }
    *size = fread(*data, 1, (size_t)st.st_size, f);
    fclose(f);
    if (*size != (size_t)st.st_size) {
        free(*data); *data = NULL; *size = 0; return 0;
    }
    (*data)[*size] = '\0';
    return 1;
}

typedef struct {
    char *data;
    size_t size;
    size_t cap;
    size_t limit;
} gzip_buf;

static int gzip_put_cb(const void *chunk, int len, void *user)
{
    gzip_buf *buf = user;
    if (len < 0)
        return 0;
    size_t n = (size_t)len;
    if (n == 0)
        return 1;
    if (n > buf->limit || buf->size > buf->limit - n)
        return 0;
    if (buf->size + n + 1 > buf->cap) {
        size_t next = buf->cap ? buf->cap * 2 : 4096;
        while (next < buf->size + n + 1) {
            if (next >= buf->limit + 1) {
                next = buf->limit + 1;
                break;
            }
            next = next > (buf->limit + 1) / 2 ? buf->limit + 1 : next * 2;
        }
        char *grown = realloc(buf->data, next);
        if (!grown)
            return 0;
        buf->data = grown;
        buf->cap = next;
    }
    memcpy(buf->data + buf->size, chunk, n);
    buf->size += n;
    buf->data[buf->size] = '\0';
    return 1;
}

/* Decompress an RFC 1952 gzip buffer (such as .fb2.gz) using miniz's raw
 * inflate callback API so memory growth is strictly capped at BS_COVER_LIMIT
 * during inflation and the CRC-32 / ISIZE trailer is verified. */
static int gunzip_buffer(const unsigned char *u, size_t raw_size,
                         char **data, size_t *size)
{
    *data = NULL;
    *size = 0;
    if (!u || raw_size < 18 || u[0] != 0x1fu || u[1] != 0x8bu || u[2] != 8u
        || (u[3] & 0xe0u) != 0u)
        return 0;

    unsigned char flg = u[3];
    size_t pos = 10;
    if (flg & 0x04u) { /* FEXTRA */
        if (pos + 2 > raw_size)
            return 0;
        size_t xlen = (size_t)u[pos] | ((size_t)u[pos + 1] << 8);
        pos += 2;
        if (xlen > raw_size - pos)
            return 0;
        pos += xlen;
    }
    if (flg & 0x08u) { /* FNAME */
        while (pos < raw_size && u[pos] != 0)
            ++pos;
        if (pos >= raw_size)
            return 0;
        ++pos;
    }
    if (flg & 0x10u) { /* FCOMMENT */
        while (pos < raw_size && u[pos] != 0)
            ++pos;
        if (pos >= raw_size)
            return 0;
        ++pos;
    }
    if (flg & 0x02u) { /* FHCRC */
        if (pos + 2 > raw_size)
            return 0;
        mz_uint32 hcrc = (mz_uint32)mz_crc32(MZ_CRC32_INIT, u, pos) & 0xffffu;
        mz_uint32 expect_hcrc =
            (mz_uint32)u[pos] | ((mz_uint32)u[pos + 1] << 8);
        if (hcrc != expect_hcrc)
            return 0;
        pos += 2;
    }
    if (pos + 8 > raw_size)
        return 0;

    size_t deflate_len = raw_size - pos - 8;
    if (deflate_len == 0)
        return 0;

    gzip_buf buf = {NULL, 0, 0, BS_COVER_LIMIT};
    size_t in_size = deflate_len;
    int rc = tinfl_decompress_mem_to_callback(u + pos, &in_size, gzip_put_cb,
                                              &buf, 0);
    if (rc != 1 || !buf.data || buf.size == 0) {
        free(buf.data);
        return 0;
    }

    const unsigned char *trailer = u + raw_size - 8;
    mz_uint32 expect_crc = MZ_READ_LE32(trailer);
    mz_uint32 expect_isize = MZ_READ_LE32(trailer + 4);
    mz_uint32 actual_crc = (mz_uint32)mz_crc32(
        MZ_CRC32_INIT, (const unsigned char *)buf.data, buf.size);
    if (actual_crc != expect_crc
        || (mz_uint32)(buf.size & 0xffffffffu) != expect_isize) {
        free(buf.data);
        return 0;
    }

    *data = buf.data;
    *size = buf.size;
    return 1;
}

static int read_gzip_file(const char *path, char **data, size_t *size)
{
    char *raw = NULL;
    size_t raw_size = 0;
    *data = NULL;
    *size = 0;
    if (!read_plain_file(path, &raw, &raw_size))
        return 0;
    int ok = gunzip_buffer((const unsigned char *)raw, raw_size, data, size);
    free(raw);
    return ok;
}

static int fb2_find_cover_in_xml(const char *xml, size_t xml_size,
                                 unsigned char **image_out,
                                 size_t *image_size_out,
                                 char ext_out[16])
{
    *image_out = NULL;
    *image_size_out = 0;
    ext_out[0] = '\0';
    if (!xml || !xml_size)
        return 0;

    /* Find <image ... href="#id"/> inside <coverpage> */
    char cover_id[256] = "";
    const char *p = xml;
    const char *end = xml + xml_size;
    const char *tag_start = NULL;
    const char *tag_end = NULL;
    int in_coverpage = 0;
    while (next_xml_tag(&p, end, &tag_start, &tag_end)) {
        if (tag_start >= tag_end || *tag_start == '!' || *tag_start == '?')
            continue;
        size_t tag_len = (size_t)(tag_end - tag_start);
        if (!in_coverpage) {
            if (*tag_start != '/' && tag_end[-1] != '/'
                && local_tag_is(tag_start, tag_len, "coverpage"))
                in_coverpage = 1;
        } else {
            if (*tag_start == '/') {
                if (tag_len > 1
                    && local_tag_is(tag_start + 1, tag_len - 1, "coverpage"))
                    break;
            } else if (local_tag_is(tag_start, tag_len, "image")) {
                xml_attr_local(tag_start, tag_len, "href", cover_id,
                               sizeof(cover_id));
                break;
            }
        }
    }

    /* Strip leading '#' */
    const char *binary_id = cover_id;
    if (*binary_id == '#') ++binary_id;
    if (!*binary_id)
        return 0;

    /* Find <binary id="binary_id" ...>base64</binary> */
    p = xml;
    while (next_xml_tag(&p, end, &tag_start, &tag_end)) {
        if (tag_start >= tag_end || *tag_start == '/' || *tag_start == '!'
            || *tag_start == '?' || tag_end[-1] == '/')
            continue;
        size_t tag_len = (size_t)(tag_end - tag_start);
        if (!local_tag_is(tag_start, tag_len, "binary"))
            continue;
        char id[256] = "";
        xml_attr(tag_start, tag_len, "id", id, sizeof(id));
        if (strcmp(id, binary_id) != 0)
            continue;
        char content_type[64] = "";
        xml_attr(tag_start, tag_len, "content-type", content_type,
                 sizeof(content_type));
        const char *b64_start = p;
        const char *b64_end = memchr(b64_start, '<', (size_t)(end - b64_start));
        if (!b64_end)
            break;
        size_t b64_len = (size_t)(b64_end - b64_start);
        size_t max_decoded = b64_len * 3 / 4 + 4;
        if (max_decoded > BS_COVER_LIMIT)
            break;
        unsigned char *image = malloc(max_decoded);
        if (!image)
            break;
        size_t image_size = base64_decode(b64_start, b64_len, image, max_decoded);
        if (image_size > 0) {
            size_t ci;
            for (ci = 0; content_type[ci]; ++ci)
                content_type[ci] = (char)tolower((unsigned char)content_type[ci]);
            const char *ext = ".img";
            if (strstr(content_type, "jpeg") || strstr(content_type, "jpg"))
                ext = ".jpg";
            else if (strstr(content_type, "png"))
                ext = ".png";
            else if (strstr(content_type, "gif"))
                ext = ".gif";
            else if (strstr(content_type, "bmp"))
                ext = ".bmp";
            else
                ext = cover_extension(binary_id);
            snprintf(ext_out, 16, "%s", ext);
            *image_out = image;
            *image_size_out = image_size;
            return 1;
        }
        free(image);
        break;
    }
    return 0;
}

static int extract_fb2_cover(const char *path, const char *key,
                             char out[BS_PATH_MAX])
{
    if (!file_exists(path) || !safe_cache_key(key))
        return 0;
    if (cached_cover(key, out))
        return 1;

    char *xml = NULL;
    size_t xml_size = 0;
    int xml_is_mz = 0;

    if (ends_with_ci(path, ".zip")) {
        mz_zip_archive zip;
        memset(&zip, 0, sizeof(zip));
        if (!mz_zip_reader_init_file(&zip, path, 0))
            return 0;
        mz_uint count = mz_zip_reader_get_num_files(&zip);
        mz_uint i;
        for (i = 0; i < count; ++i) {
            mz_zip_archive_file_stat st;
            if (!mz_zip_reader_file_stat(&zip, i, &st) || st.m_is_directory
                || !st.m_is_supported || st.m_uncomp_size == 0
                || st.m_uncomp_size > BS_COVER_LIMIT
                || (st.m_comp_size > 0
                    && st.m_uncomp_size
                           > (mz_uint64)st.m_comp_size * 200 + 65536)
                || !bs_valid_zip_entry_name(st.m_filename,
                                            strlen(st.m_filename)))
                continue;
            if (ends_with_ci(st.m_filename, ".fb2")) {
                xml = mz_zip_reader_extract_to_heap(&zip, i, &xml_size, 0);
                xml_is_mz = 1;
                break;
            }
        }
        mz_zip_reader_end(&zip);
    } else if (ends_with_ci(path, ".gz")) {
        read_gzip_file(path, &xml, &xml_size);
    } else {
        read_plain_file(path, &xml, &xml_size);
    }
    if (!xml || !xml_size) {
        if (xml_is_mz)
            mz_free(xml);
        else
            free(xml);
        return 0;
    }

    int ok = 0;
    unsigned char *image = NULL;
    size_t image_size = 0;
    char ext[16] = "";
    if (fb2_find_cover_in_xml(xml, xml_size, &image, &image_size, ext)) {
        mkdir(STATS_DIR, 0755);
        mkdir(COVER_CACHE_DIR, 0755);
        snprintf(out, BS_PATH_MAX, COVER_CACHE_DIR "/%s%s", key, ext);
        ok = write_cover(out, image, image_size);
        free(image);
    }
    if (xml_is_mz)
        mz_free(xml);
    else
        free(xml);
    if (!ok) out[0] = '\0';
    return ok;
}

static int remembered_cover_key(sqlite3 *stats, int64_t bookid,
                                const char *title, char key[128])
{
    sqlite3_stmt *statement = NULL;
    key[0] = '\0';
    if (!stats)
        return 0;
    if (bookid > 0) {
        const char *id_sql =
            "SELECT cover FROM books WHERE book_id=?1"
            " AND cover IS NOT NULL AND cover<>'' LIMIT 1";
        if (sqlite3_prepare_v2(stats, id_sql, -1, &statement, NULL) == SQLITE_OK) {
            sqlite3_bind_int64(statement, 1, bookid);
            if (sqlite3_step(statement) == SQLITE_ROW) {
                const char *val = (const char *)sqlite3_column_text(statement, 0);
                if (safe_cache_key(val))
                    snprintf(key, 128, "%s", val);
            }
        }
        sqlite3_finalize(statement);
        if (*key != '\0')
            return 1;
    }
    if (!title || !*title)
        return 0;
    statement = NULL;
    const char *sql =
        "SELECT cover FROM books WHERE lower(trim(title))=lower(trim(?1))"
        " AND cover IS NOT NULL AND cover<>'' LIMIT 1";
    if (sqlite3_prepare_v2(stats, sql, -1, &statement, NULL) != SQLITE_OK)
        return 0;
    sqlite3_bind_text(statement, 1, title, -1, SQLITE_TRANSIENT);
    if (sqlite3_step(statement) == SQLITE_ROW) {
        const char *val = (const char *)sqlite3_column_text(statement, 0);
        if (safe_cache_key(val))
            snprintf(key, 128, "%s", val);
    }
    sqlite3_finalize(statement);
    return *key != '\0';
}

static void resolve_cover_rows(sqlite3_stmt *statement,
                               char remembered[128],
                               char remembered_hash[128],
                               char fallback[BS_PATH_MAX],
                               char out[BS_PATH_MAX])
{
    while (sqlite3_step(statement) == SQLITE_ROW) {
        const char *path = (const char *)sqlite3_column_text(statement, 0);
        /* Our own cache is keyed by the hash alone. The same book is
         * indexed once per storage, so the firmware's "<storageid><hash>"
         * would give one book two keys and flip between them whenever the
         * row order changes -- orphaning the cached image each time. */
        const char *key = (const char *)sqlite3_column_text(statement, 1);
        const char *fw_key = (const char *)sqlite3_column_text(statement, 2);
        if (safe_cache_key(key) && safe_cache_key(fw_key)) {
            snprintf(remembered, 128, "%s", fw_key);
            snprintf(remembered_hash, 128, "%s", key);
            if (!*fallback && !cached_cover(key, fallback)) {
                snprintf(fallback, BS_PATH_MAX, COVER_DIR "/%s.png", fw_key);
                if (!file_exists(fallback))
                    fallback[0] = '\0';
            }
            if (!path || !*path)
                continue;
            if (ends_with_ci(path, ".fb2") || ends_with_ci(path, ".fb2.zip")
                || ends_with_ci(path, ".fb2.gz")) {
                if (extract_fb2_cover(path, key, out))
                    break;
            } else if (ends_with_ci(path, ".cbz")) {
                if (extract_cbz_cover(path, key, out))
                    break;
            } else if (ends_with_ci(path, ".epub")) {
                if (extract_epub_cover(path, key, out))
                    break;
            }
        }
    }
}

static void resolve_cover(sqlite3 *explorer, sqlite3 *stats, int64_t bookid,
                          const char *title, char out[BS_PATH_MAX])
{
    sqlite3_stmt *statement = NULL;
    char remembered[128] = "";
    char remembered_hash[128] = "";
    char fallback[BS_PATH_MAX] = "";
    out[0] = '\0';
    if (bookid <= 0 && (!title || !*title))
        return;

    if (explorer && bookid > 0) {
        const char *id_sql =
            "SELECT IFNULL(fo.name,'')||'/'||f.filename,"
            " lower(hex(f.fast_hash)),"
            " f.storageid||lower(hex(f.fast_hash))"
            " FROM files f LEFT JOIN folders fo ON fo.id=f.folder_id"
            " WHERE f.book_id=?1"
            " ORDER BY f.modification_time DESC,f.storageid ASC";
        if (sqlite3_prepare_v2(explorer, id_sql, -1, &statement, NULL)
            == SQLITE_OK) {
            sqlite3_bind_int64(statement, 1, bookid);
            resolve_cover_rows(statement, remembered, remembered_hash,
                               fallback, out);
        }
        sqlite3_finalize(statement);
        statement = NULL;
    }

    if (!*out && explorer && title && *title) {
        const char *sql =
            "SELECT IFNULL(fo.name,'')||'/'||f.filename,"
            " lower(hex(f.fast_hash)),"
            " f.storageid||lower(hex(f.fast_hash))"
            " FROM books_impl b JOIN files f ON f.book_id=b.id"
            " LEFT JOIN folders fo ON fo.id=f.folder_id"
            " WHERE lower(trim(b.title))=lower(trim(?1))"
            " ORDER BY f.modification_time DESC,f.storageid ASC";
        if (sqlite3_prepare_v2(explorer, sql, -1, &statement, NULL)
            == SQLITE_OK) {
            sqlite3_bind_text(statement, 1, title, -1, SQLITE_TRANSIENT);
            resolve_cover_rows(statement, remembered, remembered_hash,
                               fallback, out);
        }
        sqlite3_finalize(statement);
    }

    if (!*out && *fallback)
        snprintf(out, BS_PATH_MAX, "%s", fallback);
    if (!*out && !*remembered)
        remembered_cover_key(stats, bookid, title, remembered);
    if (!*out && safe_cache_key(remembered)) {
        /* Try the exact hash when known, the full remembered key, then strip
         * a 1..4 digit storageid prefix before falling back to firmware cache. */
        int found = 0;
        if (safe_cache_key(remembered_hash))
            found = cached_cover(remembered_hash, out);
        if (!found)
            found = cached_cover(remembered, out);
        if (!found) {
            size_t skip;
            for (skip = 1;
                 skip <= 4 && isdigit((unsigned char)remembered[skip - 1])
                 && remembered[skip] != '\0';
                 ++skip) {
                if (cached_cover(remembered + skip, out)) {
                    found = 1;
                    break;
                }
            }
        }
        if (!found) {
            snprintf(out, BS_PATH_MAX, COVER_DIR "/%s.png", remembered);
            if (!file_exists(out))
                out[0] = '\0';
        }
    }
}

static void finished_free(finished_list *list)
{
    free(list->items);
    memset(list, 0, sizeof(*list));
}

static int finished_add(finished_list *list, int64_t book_id, bs_date day,
                        const char *title, const char *author, int cpage,
                        int npage, const char *cover_key, int has_file)
{
    char words[BS_TITLE_MAX];
    normalize_title(title, words);
    size_t i;
    for (i = 0; i < list->count; ++i)
        if (same_book(list->items[i].words, words))
            break;
    if (i == list->count) {
        finished_book *grown = realloc(list->items,
            (list->count + 1) * sizeof(*list->items));
        if (!grown)
            return -1;
        list->items = grown;
        memset(&list->items[list->count], 0, sizeof(*list->items));
        list->items[list->count].book_id = book_id;
        list->items[list->count].day = day;
        snprintf(list->items[list->count].title, BS_TITLE_MAX, "%s", title);
        snprintf(list->items[list->count].author, BS_AUTHOR_MAX, "%s",
                 author ? author : "");
        snprintf(list->items[list->count].words, BS_TITLE_MAX, "%s", words);
        snprintf(list->items[list->count].cover_key,
                 sizeof(list->items[list->count].cover_key), "%s",
                 cover_key ? cover_key : "");
        list->items[list->count].cpage = cpage;
        list->items[list->count].npage = npage;
        list->items[list->count].has_file = has_file;
        ++list->count;
        return 0;
    }

    finished_book *book = &list->items[i];
    int new_day = day.year * 10000 + day.month * 100 + day.day;
    int old_day = book->day.year * 10000 + book->day.month * 100 + book->day.day;
    if (new_day < old_day)
        book->day = day;
    if (book_id > 0 && (book->book_id <= 0 || (has_file && !book->has_file)))
        book->book_id = book_id;
    if (has_file && !book->has_file) {
        snprintf(book->title, BS_TITLE_MAX, "%s", title);
        snprintf(book->words, BS_TITLE_MAX, "%s", words);
        book->has_file = 1;
    }
    if (!*book->author && author && *author)
        snprintf(book->author, BS_AUTHOR_MAX, "%s", author);
    if (!*book->cover_key && cover_key && *cover_key)
        snprintf(book->cover_key, sizeof(book->cover_key), "%s", cover_key);
    if (book->npage <= 0 && npage > 0) {
        book->cpage = cpage;
        book->npage = npage;
    }
    return 0;
}

/* Returns 0 on SQLITE_DONE, -1 on SQLite error/busy, -2 on OOM. */
static int finished_collect(sqlite3_stmt *statement, sqlite3_stmt *unread_check,
                            finished_list *out)
{
    int rc;
    while ((rc = sqlite3_step(statement)) == SQLITE_ROW) {
        bs_date day;
        int64_t book_id = sqlite3_column_int64(statement, 0);
        const char *date = (const char *)sqlite3_column_text(statement, 1);
        const char *title = (const char *)sqlite3_column_text(statement, 2);
        const char *author = (const char *)sqlite3_column_text(statement, 4);
        int cpage = sqlite3_column_int(statement, 5);
        int npage = sqlite3_column_int(statement, 6);
        const char *cover_key = (const char *)sqlite3_column_text(statement, 7);
        if (!parse_date(date, &day))
            continue;
        if (unread_check && book_id > 0) {
            int skip = 0;
            sqlite3_reset(unread_check);
            sqlite3_clear_bindings(unread_check);
            sqlite3_bind_int64(unread_check, 1, book_id);
            if (sqlite3_step(unread_check) == SQLITE_ROW
                && sqlite3_column_int(unread_check, 0) == 0)
                skip = 1;
            sqlite3_reset(unread_check);
            if (skip)
                continue;
        }
        if (finished_add(out, book_id, day, title ? title : "?",
                         author ? author : "", cpage, npage,
                         cover_key ? cover_key : "",
                         sqlite3_column_int(statement, 3)) != 0)
            return -2;
    }
    return rc == SQLITE_DONE ? 0 : -1;
}

static int finished_compare(const void *a, const void *b)
{
    const finished_book *left = a;
    const finished_book *right = b;
    int l = left->day.year * 10000 + left->day.month * 100 + left->day.day;
    int r = right->day.year * 10000 + right->day.month * 100 + right->day.day;
    return (l > r) - (l < r);
}

static int finished_books(bs_context *context, int with_covers,
                          int allow_local_only, finished_list *out,
                          bs_error *error)
{
    memset(out, 0, sizeof(*out));
    sqlite3 *db = bs_open_explorer(context->explorer_path);
    if (!db && !allow_local_only)
        return fail(error, 3, "Firmware library database is unavailable");

    sqlite3_stmt *statement = NULL;
    sqlite3_stmt *unread_check = NULL;
    if (db) {
        const char *sql =
            "SELECT b.id, date(s.completed_ts,'unixepoch','localtime'),"
            " IFNULL(b.title,'?'),"
            " EXISTS(SELECT 1 FROM files f WHERE f.book_id=b.id),"
            " IFNULL(b.author,''), IFNULL(s.cpage,0), IFNULL(s.npage,0), ''"
            " FROM ("
            "   SELECT bookid, cpage, npage, completed, completed_ts,"
            "     ROW_NUMBER() OVER ("
            "       PARTITION BY bookid ORDER BY profileid ASC, rowid ASC"
            "     ) AS rn"
            "   FROM books_settings"
            " ) s JOIN books_impl b ON b.id=s.bookid"
            " WHERE s.rn=1 AND s.completed=1 AND s.completed_ts>0"
            " ORDER BY s.completed_ts";
        if (sqlite3_prepare_v2(db, sql, -1, &statement, NULL) != SQLITE_OK) {
            if (!allow_local_only) {
                sql_fail(error, db, "Unsupported firmware library schema");
                sqlite3_close(db);
                return -1;
            }
            sqlite3_close(db);
            db = NULL;
        } else {
            int collect_rc = finished_collect(statement, NULL, out);
            sqlite3_finalize(statement);
            statement = NULL;
            if (collect_rc == -2) {
                sqlite3_close(db);
                finished_free(out);
                return fail(error, 4, "Out of memory");
            }
            if (collect_rc != 0) {
                if (!allow_local_only) {
                    sql_fail(error, db, "Could not load finished books");
                    sqlite3_close(db);
                    finished_free(out);
                    return -1;
                }
                sqlite3_close(db);
                db = NULL;
                finished_free(out);
            }
        }
    }

    if (db) {
        const char *unread_sql =
            "SELECT completed FROM books_settings"
            " WHERE bookid=?1 ORDER BY profileid ASC, rowid ASC LIMIT 1";
        if (sqlite3_prepare_v2(db, unread_sql, -1, &unread_check, NULL)
            != SQLITE_OK) {
            if (!allow_local_only) {
                sql_fail(error, db, "Unsupported firmware library schema");
                sqlite3_close(db);
                finished_free(out);
                return -1;
            }
            unread_check = NULL;
        }
    }

    const char *saved_sql =
        "SELECT book_id, date(completed_ts,'unixepoch','localtime'),"
        " IFNULL(title,'?'), 0,"
        " IFNULL(author,''), IFNULL(cpage,0), IFNULL(npage,0), IFNULL(cover,'')"
        " FROM books WHERE completed=1 AND completed_ts>0 ORDER BY completed_ts";
    if (sqlite3_prepare_v2(context->stats, saved_sql, -1, &statement, NULL)
        != SQLITE_OK) {
        sqlite3_finalize(unread_check);
        if (db)
            sqlite3_close(db);
        finished_free(out);
        return sql_fail(error, context->stats,
                        "Could not load saved finished books");
    }
    int saved_rc = finished_collect(statement, unread_check, out);
    sqlite3_finalize(statement);
    sqlite3_finalize(unread_check);
    if (saved_rc != 0) {
        if (db)
            sqlite3_close(db);
        finished_free(out);
        if (saved_rc == -2)
            return fail(error, 4, "Out of memory");
        return sql_fail(error, context->stats,
                        "Could not load saved finished books");
    }
    if (out->count > 1)
        qsort(out->items, out->count, sizeof(*out->items), finished_compare);

    if (with_covers) {
        size_t i;
        for (i = 0; i < out->count; ++i)
            resolve_cover(db, context->stats, out->items[i].book_id,
                          out->items[i].title, out->items[i].cover_path);
    }
    if (db)
        sqlite3_close(db);
    return 0;
}

int bs_context_open(bs_context **out, const char *stats_path,
                    const char *explorer_path, bs_error *error)
{
    clear_error(error);
    if (!out || !stats_path || !explorer_path)
        return fail(error, 1, "Invalid statistics context");
    *out = calloc(1, sizeof(**out));
    if (!*out)
        return fail(error, 4, "Out of memory");
    snprintf((*out)->explorer_path, sizeof((*out)->explorer_path), "%s",
             explorer_path);
    tracker setup;
    if (tracker_open_readonly(&setup, stats_path, explorer_path) != 0
        && tracker_init(&setup, stats_path, explorer_path) != 0) {
        bs_context_close(*out);
        *out = NULL;
        return fail(error, 2, "Statistics database is unavailable");
    }
    (*out)->stats = setup.stats;
    invalidate_cbz_covers(*out);
    return 0;
}

void bs_context_close(bs_context *context)
{
    if (!context)
        return;
    if (context->stats) {
#ifdef BS_USE_WAL
        sqlite3_wal_checkpoint_v2(context->stats, NULL,
                                  SQLITE_CHECKPOINT_TRUNCATE, NULL, NULL);
#endif
        sqlite3_close(context->stats);
    }
    free(context);
}

int bs_load_overall(bs_context *context, bs_overall *out, bs_error *error)
{
    clear_error(error);
    if (!context || !out)
        return fail(error, 1, "Invalid overview request");
    memset(out, 0, sizeof(*out));
    overall_stats overall;
    stats_overall(context->stats, &overall);
    out->today_secs = overall.today_secs;
    out->avg_session_min = overall.avg_session_min;
    out->pages_per_min = overall.pages_per_min;
    out->total_hours = overall.total_hours;
    out->streak_days = overall.streak_days;

    finished_list finished;
    if (finished_books(context, 0, 0, &finished, error) != 0)
        return -1;
    out->books_finished = (int)finished.count;
    finished_free(&finished);

    sqlite3 *db = bs_open_explorer(context->explorer_path);
    if (!db)
        return fail(error, 3, "Firmware library database is unavailable");
    sqlite3_stmt *statement = NULL;
    const char *sql =
        "SELECT COUNT(DISTINCT lower(trim(IFNULL(b.title,'?'))))"
        " FROM books_impl b JOIN files f ON f.book_id=b.id";
    if (sqlite3_prepare_v2(db, sql, -1, &statement, NULL) == SQLITE_OK
        && sqlite3_step(statement) == SQLITE_ROW)
        out->books_total = sqlite3_column_int(statement, 0);
    else {
        sql_fail(error, db, "Unsupported firmware library schema");
        sqlite3_finalize(statement);
        sqlite3_close(db);
        return -1;
    }
    sqlite3_finalize(statement);
    sqlite3_close(db);
    if (out->books_total < out->books_finished)
        out->books_total = out->books_finished;
    out->finished_fraction = out->books_total
        ? (double)out->books_finished / out->books_total : 0.0;
    return 0;
}

static void enrich_book_activity(bs_current_book *out, sqlite3 *stats,
                                 int64_t bookid, const bs_date *completed_day)
{
    stats_book_activity(stats, bookid, &out->today_seconds,
                        &out->reading_days, &out->session_count,
                        &out->avg_session_min);
    if (out->avg_session_min < 0.0)
        out->avg_session_min = 0.0;

    out->days_spent = 0;
    char first_str[11];
    char last_str[11];
    if (stats_book_span_dates(stats, bookid, first_str, last_str) == 1) {
        bs_date first_day;
        bs_date end_day;
        if (parse_date(first_str, &first_day)) {
            if (!parse_date(last_str, &end_day))
                end_day = first_day;
            int64_t first_civil = days_from_civil(first_day);
            int64_t end_civil = days_from_civil(end_day);
            if (completed_day && completed_day->year > 0) {
                int64_t done_civil = days_from_civil(*completed_day);
                if (done_civil > end_civil)
                    end_civil = done_civil;
            }
            int64_t span = end_civil - first_civil + 1;
            if (span < 1)
                span = 1;
            if (span > INT_MAX)
                span = INT_MAX;
            out->days_spent = (int)span;
        }
    }
}

/* Shared reading-time estimate used by both Completed and Streak. It returns
 * the estimated duration of pages read before tracking began. Callers keep the
 * measured book_seconds unchanged; Completed displays book_seconds +
 * prior_seconds, while Streak allocates prior_seconds proportionally below. */
static int64_t estimate_prior_seconds(int completed, int cpage, int npage,
                                      int tracked_pages,
                                      double pages_per_minute)
{
    if (!(pages_per_minute > 0.0) || !isfinite(pages_per_minute)
        || npage <= 0)
        return 0;
    int read_pages = completed ? npage : (cpage > 1 ? cpage - 1 : 0);
    if (read_pages <= 0)
        return 0;
    if (read_pages > npage)
        read_pages = npage;
    int untracked_pages = read_pages - tracked_pages;
    if (untracked_pages <= 0)
        return 0;
    /* Ignore tiny offsets (< 5 pages and < 5%) such as flipping past a
     * cover/TOC before the first tracker tick. */
    if (untracked_pages < 5 && untracked_pages * 20 < npage)
        return 0;
    double seconds = untracked_pages / pages_per_minute * 60.0;
    if (!isfinite(seconds) || seconds <= 0.0)
        return 0;
    if (seconds >= (double)INT64_MAX)
        return INT64_MAX;
    return (int64_t)(seconds + 0.5);
}

static void enrich_book(bs_current_book *out, sqlite3 *explorer, sqlite3 *stats,
                        int64_t bookid, const char *title, const char *author,
                        int cpage, int npage, int completed,
                        const bs_date *completed_day,
                        const char *cover_key, double fallback_pages_per_min)
{
    out->book_id = bookid;
    out->ok = 1;
    snprintf(out->title, sizeof(out->title), "%s", title ? title : "");
    snprintf(out->author, sizeof(out->author), "%s", author ? author : "");
    double progress = completed ? 1.0
        : (npage > 0 ? (double)cpage / npage : 0.0);
    if (progress < 0.0)
        progress = 0.0;
    else if (progress > 1.0)
        progress = 1.0;
    out->percent = (int)(progress * 100.0 + 0.5);
    out->completed = completed != 0;
    if (explorer)
        resolve_cover(explorer, stats, bookid, title, out->cover_path);
    if (!*out->cover_path && safe_cache_key(cover_key)) {
        snprintf(out->cover_path, sizeof(out->cover_path), COVER_DIR "/%s.png",
                 cover_key);
        if (!file_exists(out->cover_path))
            out->cover_path[0] = '\0';
    }
    double pages_per_minute = 0;
    int tracked_pages = 0;
    stats_book_progress(stats, bookid, &out->book_seconds, &pages_per_minute,
                        &tracked_pages);
    if (out->book_seconds < 0)
        out->book_seconds = 0;
    /* Displayed pages/hour must be strictly book-scoped. The all-books
     * fallback is only for estimating untracked prior time below. */
    out->pages_per_min = pages_per_minute > 0 ? pages_per_minute : 0.0;
    if (pages_per_minute <= 0)
        pages_per_minute = fallback_pages_per_min;
    enrich_book_activity(out, stats, bookid, completed_day);
    out->prior_seconds = estimate_prior_seconds(completed, cpage, npage,
                                                tracked_pages,
                                                pages_per_minute);
    if (pages_per_minute > 0 && npage > cpage && !completed)
        out->left_seconds =
            (int64_t)((npage - cpage) / pages_per_minute * 60.0);
}

/* Enrich a completed book using metadata already fetched by finished_books()
 * (avoiding per-book explorer-3.db reopens). */
static void enrich_finished_book(bs_current_book *book, bs_context *context,
                                 const finished_book *source,
                                 const overall_stats *overall)
{
    enrich_book(book, NULL, context->stats, source->book_id, source->title,
                source->author, source->cpage, source->npage, 1,
                &source->day, source->cover_key, overall->pages_per_min);
}

int bs_load_reading_books(bs_context *context, bs_reading_list *out,
                          bs_error *error)
{
    clear_error(error);
    if (!context || !out)
        return fail(error, 1, "Invalid reading-books request");
    memset(out, 0, sizeof(*out));
    sqlite3 *explorer = bs_open_explorer(context->explorer_path);
    if (!explorer)
        return fail(error, 3, "Firmware library database is unavailable");
    const char *sql =
        "SELECT s.bookid, IFNULL(s.cpage,0), IFNULL(s.npage,0),"
        "  IFNULL(b.title,''), IFNULL(b.author,''),"
        "  IFNULL((SELECT f.storageid || lower(hex(f.fast_hash)) FROM files f"
        "          WHERE f.book_id = s.bookid ORDER BY f.storageid LIMIT 1), '')"
        " FROM ("
        "   SELECT bookid, cpage, npage, opentime, completed,"
        "     ROW_NUMBER() OVER ("
        "       PARTITION BY bookid ORDER BY profileid ASC, rowid ASC"
        "     ) AS rn"
        "   FROM books_settings"
        " ) s JOIN books_impl b ON b.id = s.bookid"
        " WHERE s.rn = 1 AND s.opentime > 0 AND s.completed = 0"
        "  AND EXISTS(SELECT 1 FROM files f WHERE f.book_id = s.bookid)"
        " ORDER BY s.opentime DESC";
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(explorer, sql, -1, &st, NULL) != SQLITE_OK) {
        sql_fail(error, explorer, "Could not load reading books");
        sqlite3_close(explorer);
        return -1;
    }
    overall_stats overall;
    stats_overall(context->stats, &overall);
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        bs_current_book *grown = realloc(out->books,
            (out->count + 1) * sizeof(*grown));
        if (!grown) {
            sqlite3_finalize(st);
            sqlite3_close(explorer);
            bs_reading_list_free(out);
            return fail(error, 4, "Out of memory");
        }
        out->books = grown;
        bs_current_book *book = &out->books[out->count];
        memset(book, 0, sizeof(*book));
        const char *title = (const char *)sqlite3_column_text(st, 3);
        const char *author = (const char *)sqlite3_column_text(st, 4);
        const char *cover = (const char *)sqlite3_column_text(st, 5);
        enrich_book(book, explorer, context->stats,
                    sqlite3_column_int64(st, 0),
                    title ? title : "",
                    author ? author : "",
                    sqlite3_column_int(st, 1),
                    sqlite3_column_int(st, 2),
                    0,
                    NULL,
                    cover ? cover : "",
                    overall.pages_per_min);
        ++out->count;
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) {
        sql_fail(error, explorer, "Could not load reading books");
        sqlite3_close(explorer);
        bs_reading_list_free(out);
        return -1;
    }
    sqlite3_close(explorer);
    return 0;
}

int bs_load_completed_books(bs_context *context, bs_reading_list *out,
                            bs_error *error)
{
    clear_error(error);
    if (!context || !out)
        return fail(error, 1, "Invalid completed-books request");
    memset(out, 0, sizeof(*out));
    finished_list finished;
    if (finished_books(context, 1, 0, &finished, error) != 0)
        return -1;
    overall_stats overall;
    stats_overall(context->stats, &overall);
    for (size_t i = finished.count; i > 0; --i) {
        finished_book *source = &finished.items[i - 1];
        bs_current_book *grown = realloc(out->books,
            (out->count + 1) * sizeof(*grown));
        if (!grown) {
            finished_free(&finished);
            bs_reading_list_free(out);
            return fail(error, 4, "Out of memory");
        }
        out->books = grown;
        bs_current_book *book = &out->books[out->count];
        memset(book, 0, sizeof(*book));
        enrich_finished_book(book, context, source, &overall);
        snprintf(book->cover_path, sizeof(book->cover_path), "%s",
                 source->cover_path);
        ++out->count;
    }
    finished_free(&finished);
    return 0;
}

void bs_reading_list_free(bs_reading_list *list)
{
    if (!list)
        return;
    free(list->books);
    memset(list, 0, sizeof(*list));
}

typedef struct {
    int64_t book_id;
    int64_t recorded;
    int tracked_pages;
    double paced_seconds;
    int64_t raw_year;
    int64_t raw_month;
    int stats_cpage;
    int stats_npage;
} book_period_agg;

static const book_period_agg *find_book_agg(const book_period_agg *items,
                                            size_t count, int64_t book_id)
{
    size_t lo = 0, hi = count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (items[mid].book_id < book_id)
            lo = mid + 1;
        else if (items[mid].book_id > book_id)
            hi = mid;
        else
            return &items[mid];
    }
    return NULL;
}

static int64_t add_seconds_clamped(int64_t current, int64_t extra)
{
    if (extra <= 0)
        return current;
    if (current > INT64_MAX - extra)
        return INT64_MAX;
    return current + extra;
}

/* Streak hours use the same finished-book estimates as Completed. Allocation
 * runs a single grouped SQLite query over sessions + books instead of N+1
 * per-book queries or explorer-3.db reopens, keeping the exact same
 * estimate_prior_seconds() math and proportional date allocation. */
static int add_finished_book_hour_allocation(bs_context *context,
                                             const finished_list *finished,
                                             const overall_stats *overall,
                                             int year, int now_year,
                                             int now_month,
                                             int64_t *year_seconds,
                                             int64_t *month_seconds,
                                             bs_error *error)
{
    if (!finished || finished->count == 0)
        return 0;

    const char *sql =
        "SELECT s.book_id,"
        " IFNULL(SUM(s.active_seconds),0),"
        " IFNULL(SUM(CASE WHEN s.pages_start IS NOT NULL"
        "   AND s.pages_end > s.pages_start AND s.active_seconds > 0"
        "   AND s.recovered = 0 AND b.npage > 0"
        "   THEN s.pages_end - s.pages_start END),0),"
        " IFNULL(SUM(CASE WHEN s.pages_start IS NOT NULL"
        "   AND s.pages_end IS NOT NULL AND s.recovered = 0 AND b.npage > 0"
        "   THEN s.active_seconds END),0),"
        " IFNULL(SUM(CASE WHEN strftime('%Y',s.end_time,'unixepoch','localtime')"
        "   =printf('%04d',?1)"
        "   AND date(s.end_time,'unixepoch','localtime')<=date('now','localtime')"
        "   THEN s.active_seconds ELSE 0 END),0),"
        " IFNULL(SUM(CASE WHEN ?2 > 0"
        "   AND strftime('%Y-%m',s.end_time,'unixepoch','localtime')"
        "   =printf('%04d-%02d',?1,?2)"
        "   AND date(s.end_time,'unixepoch','localtime')<=date('now','localtime')"
        "   THEN s.active_seconds ELSE 0 END),0),"
        " IFNULL(b.cpage,0), IFNULL(b.npage,0)"
        " FROM sessions s LEFT JOIN books b ON b.book_id=s.book_id"
        " WHERE s.recovered = 0"
        "   AND date(s.end_time,'unixepoch','localtime') <= date('now','localtime')"
        " GROUP BY s.book_id ORDER BY s.book_id ASC";

    sqlite3_stmt *statement = NULL;
    if (sqlite3_prepare_v2(context->stats, sql, -1, &statement, NULL) != SQLITE_OK)
        return sql_fail(error, context->stats, "Could not aggregate book hours");

    sqlite3_bind_int(statement, 1, year);
    sqlite3_bind_int(statement, 2, (year == now_year && now_month > 0) ? now_month : 0);

    book_period_agg *aggs = NULL;
    size_t agg_count = 0, agg_cap = 0;
    int rc;
    while ((rc = sqlite3_step(statement)) == SQLITE_ROW) {
        if (agg_count == agg_cap) {
            size_t next = agg_cap ? agg_cap * 2 : 32;
            book_period_agg *grown = realloc(aggs, next * sizeof(*grown));
            if (!grown) {
                sqlite3_finalize(statement);
                free(aggs);
                return fail(error, 4, "Out of memory");
            }
            aggs = grown;
            agg_cap = next;
        }
        book_period_agg *row = &aggs[agg_count++];
        row->book_id = sqlite3_column_int64(statement, 0);
        row->recorded = sqlite3_column_int64(statement, 1);
        row->tracked_pages = sqlite3_column_int(statement, 2);
        row->paced_seconds = sqlite3_column_double(statement, 3);
        row->raw_year = sqlite3_column_int64(statement, 4);
        row->raw_month = sqlite3_column_int64(statement, 5);
        row->stats_cpage = sqlite3_column_int(statement, 6);
        row->stats_npage = sqlite3_column_int(statement, 7);
    }
    sqlite3_finalize(statement);
    if (rc != SQLITE_DONE) {
        free(aggs);
        return sql_fail(error, context->stats, "Could not aggregate book hours");
    }

    for (size_t i = 0; i < finished->count; ++i) {
        const finished_book *source = &finished->items[i];
        if (source->book_id <= 0)
            continue;
        const book_period_agg *agg = find_book_agg(aggs, agg_count, source->book_id);
        if (!agg || agg->recorded <= 0)
            continue;

        int cpage = agg->stats_npage > 0 ? agg->stats_cpage : source->cpage;
        int npage = agg->stats_npage > 0 ? agg->stats_npage : source->npage;
        double ppm = (agg->paced_seconds > 0.0)
            ? (double)agg->tracked_pages / (agg->paced_seconds / 60.0) : 0.0;
        if (ppm <= 0.0)
            ppm = overall->pages_per_min;
        int64_t prior = estimate_prior_seconds(1, cpage, npage,
                                               agg->tracked_pages, ppm);
        if (prior <= 0)
            continue;

        int64_t recorded = agg->recorded;
        int64_t raw_year = agg->raw_year > 0 ? agg->raw_year : 0;
        if (raw_year > recorded)
            raw_year = recorded;
        if (raw_year > 0) {
            int64_t extra_year = raw_year == recorded
                ? prior
                : (int64_t)((double)prior * (double)raw_year
                            / (double)recorded + 0.5);
            if (extra_year > prior)
                extra_year = prior;
            *year_seconds = add_seconds_clamped(*year_seconds, extra_year);
        }

        if (month_seconds && year == now_year && now_month > 0) {
            int64_t raw_month = agg->raw_month > 0 ? agg->raw_month : 0;
            if (raw_month > recorded)
                raw_month = recorded;
            if (raw_month > 0) {
                int64_t extra_month = raw_month == recorded
                    ? prior
                    : (int64_t)((double)prior * (double)raw_month
                                / (double)recorded + 0.5);
                if (extra_month > prior)
                    extra_month = prior;
                *month_seconds = add_seconds_clamped(*month_seconds,
                                                      extra_month);
            }
        }
    }
    free(aggs);
    return 0;
}

static int push_day(int64_t **days, size_t *count, size_t *cap, int64_t day)
{
    if (*count == *cap) {
        size_t next = *cap ? *cap * 2 : 64;
        int64_t *grown = realloc(*days, next * sizeof(*grown));
        if (!grown)
            return -1;
        *days = grown;
        *cap = next;
    }
    (*days)[(*count)++] = day;
    return 0;
}

int bs_load_year(bs_context *context, int year, bs_year *out, bs_error *error)
{
    clear_error(error);
    if (!context || !out || year < 1970 || year > 9999)
        return fail(error, 1, "Invalid year request");
    memset(out, 0, sizeof(*out));
    out->days = bs_is_leap_year(year) ? 366 : 365;
    out->start_weekday = weekday((bs_date){year, 1, 1});

    int now_year = 0, now_month = 0;
    current_local_ym(&now_year, &now_month);
    time_t now_ts = time(NULL);
    struct tm now_tm;
    int64_t today_civil = INT64_MAX;
    if (localtime_r(&now_ts, &now_tm) != NULL) {
        bs_date today_date = {now_tm.tm_year + 1900, now_tm.tm_mon + 1,
                              now_tm.tm_mday};
        today_civil = days_from_civil(today_date);
    }
    unsigned char month_days[31];
    memset(month_days, 0, sizeof(month_days));

    int64_t *all_days = NULL;
    size_t all_count = 0, all_cap = 0;

    sqlite3_stmt *statement = NULL;
    const char *sql =
        "SELECT date(end_time,'unixepoch','localtime') FROM sessions"
        " WHERE recovered = 0"
        "   AND date(end_time,'unixepoch','localtime') <= date('now','localtime')"
        " GROUP BY 1 HAVING SUM(active_seconds)>=60";
    if (sqlite3_prepare_v2(context->stats, sql, -1, &statement, NULL) != SQLITE_OK)
        return sql_fail(error, context->stats, "Could not load reading year");
    int rc;
    while ((rc = sqlite3_step(statement)) == SQLITE_ROW) {
        bs_date date;
        if (!parse_date((const char *)sqlite3_column_text(statement, 0), &date))
            continue;
        if (date.year == year)
            out->heat[day_of_year(date) - 1] = 1;
        if (year == now_year && date.year == now_year && date.month == now_month
            && date.day >= 1 && date.day <= 31)
            month_days[date.day - 1] = 1;
        if (push_day(&all_days, &all_count, &all_cap,
                     days_from_civil(date)) != 0) {
            sqlite3_finalize(statement);
            free(all_days);
            return fail(error, 4, "Out of memory");
        }
    }
    sqlite3_finalize(statement);
    if (rc != SQLITE_DONE) {
        free(all_days);
        return sql_fail(error, context->stats, "Could not load reading year");
    }

    finished_list finished;
    if (finished_books(context, 0, 1, &finished, error) != 0) {
        free(all_days);
        return -1;
    }
    size_t i;
    for (i = 0; i < finished.count; ++i) {
        bs_date day = finished.items[i].day;
        int64_t civil = days_from_civil(day);
        if (civil > today_civil)
            continue;
        if (day.year == year) {
            out->heat[day_of_year(day) - 1] = 2;
            ++out->books_finished;
        }
        if (year == now_year && day.year == now_year && day.month == now_month
            && day.day >= 1 && day.day <= 31)
            month_days[day.day - 1] = 1;
        if (push_day(&all_days, &all_count, &all_cap, civil) != 0) {
            finished_free(&finished);
            free(all_days);
            return fail(error, 4, "Out of memory");
        }
    }
    if (year == now_year) {
        for (i = 0; i < 31; ++i)
            if (month_days[i])
                ++out->month_days_read;
    }

    /* All-time longest streak across full reading history (deduplicated). */
    if (all_count > 0) {
        qsort(all_days, all_count, sizeof(*all_days), compare_i64);
        int run_all = 1;
        int best_all = 1;
        int64_t best_all_start = all_days[0];
        int64_t run_start = all_days[0];
        int64_t prev = all_days[0];
        for (i = 1; i < all_count; ++i) {
            if (all_days[i] == prev)
                continue;
            if (all_days[i] == prev + 1) {
                ++run_all;
            } else {
                run_all = 1;
                run_start = all_days[i];
            }
            prev = all_days[i];
            if (run_all > best_all) {
                best_all = run_all;
                best_all_start = run_start;
            }
        }
        out->longest_streak = best_all;
        format_date(out->longest_streak_start, civil_from_days(best_all_start));
    }
    free(all_days);

    /* Total reading seconds for the requested calendar year & current month. */
    const char *year_secs_sql =
        "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
        " WHERE recovered = 0"
        "   AND strftime('%Y',end_time,'unixepoch','localtime')=printf('%04d',?1)"
        "   AND date(end_time,'unixepoch','localtime')<=date('now','localtime')";
    if (sqlite3_prepare_v2(context->stats, year_secs_sql, -1, &statement, NULL)
        == SQLITE_OK) {
        sqlite3_bind_int(statement, 1, year);
        if (sqlite3_step(statement) == SQLITE_ROW)
            out->year_seconds = sqlite3_column_int64(statement, 0);
    }
    sqlite3_finalize(statement);

    if (year == now_year) {
        const char *month_secs_sql =
            "SELECT IFNULL(SUM(active_seconds),0) FROM sessions"
            " WHERE recovered = 0"
            "   AND strftime('%Y-%m',end_time,'unixepoch','localtime')"
            " =printf('%04d-%02d',?1,?2)"
            "   AND date(end_time,'unixepoch','localtime')<=date('now','localtime')";
        if (sqlite3_prepare_v2(context->stats, month_secs_sql, -1, &statement, NULL)
            == SQLITE_OK) {
            sqlite3_bind_int(statement, 1, now_year);
            sqlite3_bind_int(statement, 2, now_month);
            if (sqlite3_step(statement) == SQLITE_ROW)
                out->month_seconds = sqlite3_column_int64(statement, 0);
        }
        sqlite3_finalize(statement);
    }
    if (out->year_seconds < 0)
        out->year_seconds = 0;
    if (out->month_seconds < 0)
        out->month_seconds = 0;
    overall_stats overall;
    stats_overall(context->stats, &overall);
    int64_t month_seconds =
        (year == now_year) ? out->month_seconds : 0;
    int alloc_rc = add_finished_book_hour_allocation(
        context, &finished, &overall, year, now_year,
        (year == now_year) ? now_month : 0,
        &out->year_seconds, &month_seconds, error);
    finished_free(&finished);
    if (alloc_rc != 0)
        return -1;
    if (year == now_year)
        out->month_seconds = month_seconds;

    int run = 0;
    int best_start_day = 0;
    for (i = 0; i < (size_t)out->days; ++i) {
        if (out->heat[i]) {
            ++out->days_read;
            ++run;
            if (run > out->best_streak) {
                out->best_streak = run;
                best_start_day = (int)i - run + 2;
            }
        } else {
            run = 0;
        }
    }
    if (best_start_day)
        format_date(out->best_streak_start, date_from_day(year, best_start_day));
    if (now_year == year)
        out->current_streak = overall.streak_days;
    return 0;
}

void bs_month_free(bs_month *month)
{
    if (!month)
        return;
    int i;
    for (i = 0; i < 31; ++i)
        free(month->day[i].books);
    memset(month, 0, sizeof(*month));
}

int bs_load_month(bs_context *context, int year, int month, bs_month *out,
                  bs_error *error)
{
    clear_error(error);
    if (!context || !out || year < 1970 || year > 9999
        || month < 1 || month > 12)
        return fail(error, 1, "Invalid month request");
    memset(out, 0, sizeof(*out));
    out->days = bs_days_in_month(year, month);
    out->first_weekday = weekday((bs_date){year, month, 1});
    const char *sql =
        "WITH month_sessions AS ("
        "  SELECT CAST(strftime('%d',s.end_time,'unixepoch','localtime') AS INTEGER) AS day_num,"
        "         s.book_id,"
        "         IFNULL(b.title,'?') AS title,"
        "         IFNULL(b.cover,'') AS cover,"
        "         s.active_seconds"
        "  FROM sessions s LEFT JOIN books b ON b.book_id=s.book_id"
        "  WHERE s.recovered = 0"
        "    AND strftime('%Y-%m',s.end_time,'unixepoch','localtime')"
        "        =printf('%04d-%02d',?1,?2)"
        "    AND date(s.end_time,'unixepoch','localtime')<=date('now','localtime')"
        "),"
        "qualifying_days AS ("
        "  SELECT day_num FROM month_sessions"
        "  GROUP BY day_num"
        "  HAVING SUM(active_seconds)>=60"
        ")"
        "SELECT m.day_num, MIN(m.title), MAX(m.cover), SUM(m.active_seconds),"
        "       MIN(m.book_id)"
        " FROM month_sessions m"
        " JOIN qualifying_days q ON q.day_num = m.day_num"
        " GROUP BY m.day_num, lower(trim(m.title))"
        " HAVING SUM(m.active_seconds)>0"
        " ORDER BY m.day_num, 4 DESC";
    sqlite3_stmt *statement = NULL;
    if (sqlite3_prepare_v2(context->stats, sql, -1, &statement, NULL) != SQLITE_OK)
        return sql_fail(error, context->stats, "Could not load reading month");
    sqlite3_bind_int(statement, 1, year);
    sqlite3_bind_int(statement, 2, month);
    sqlite3 *explorer = bs_open_explorer(context->explorer_path);
    int rc;
    while ((rc = sqlite3_step(statement)) == SQLITE_ROW) {
        int day = sqlite3_column_int(statement, 0);
        if (day < 1 || day > out->days)
            continue;
        bs_month_day *target = &out->day[day - 1];
        bs_book *grown = realloc(target->books,
                                 (target->book_count + 1) * sizeof(*grown));
        if (!grown) {
            sqlite3_finalize(statement);
            if (explorer)
                sqlite3_close(explorer);
            bs_month_free(out);
            return fail(error, 4, "Out of memory");
        }
        target->books = grown;
        bs_book *book = &target->books[target->book_count++];
        memset(book, 0, sizeof(*book));
        const char *title = (const char *)sqlite3_column_text(statement, 1);
        snprintf(book->title, sizeof(book->title), "%s", title ? title : "?");
        book->seconds = sqlite3_column_int64(statement, 3);
        int64_t book_id = sqlite3_column_int64(statement, 4);
        resolve_cover(explorer, context->stats, book_id, book->title,
                      book->cover_path);
        if (!*book->cover_path) {
            const char *key = (const char *)sqlite3_column_text(statement, 2);
            if (safe_cache_key(key)) {
                snprintf(book->cover_path, sizeof(book->cover_path),
                         COVER_DIR "/%s.png", key);
                if (!file_exists(book->cover_path))
                    book->cover_path[0] = '\0';
            }
        }
        target->seconds += book->seconds;
    }
    sqlite3_finalize(statement);
    if (explorer)
        sqlite3_close(explorer);
    if (rc != SQLITE_DONE) {
        bs_month_free(out);
        return sql_fail(error, context->stats, "Could not load reading month");
    }
    return 0;
}

#ifdef BEYONDSTATS_FUZZ_HOOKS
void bs_fuzz_cover_parsers(const unsigned char *data, size_t length)
{
    if (!data)
        return;

    char href[BS_PATH_MAX];
    href[0] = '\0';
    (void)opf_cover_href((const char *)data, length, href, sizeof(href));
    if (*href)
        (void)cover_extension(href);

    unsigned char *img = NULL;
    size_t img_size = 0;
    char ext[16];
    if (fb2_find_cover_in_xml((const char *)data, length, &img, &img_size, ext))
        free(img);

    char *gz = NULL;
    size_t gz_size = 0;
    if (gunzip_buffer(data, length, &gz, &gz_size)) {
        if (fb2_find_cover_in_xml(gz, gz_size, &img, &img_size, ext))
            free(img);
        free(gz);
    }

    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    if (mz_zip_reader_init_mem(&zip, data, length, 0)) {
        mz_uint count = mz_zip_reader_get_num_files(&zip);
        if (count > 16)
            count = 16;
        for (mz_uint i = 0; i < count; ++i) {
            mz_zip_archive_file_stat st;
            if (!mz_zip_reader_file_stat(&zip, i, &st))
                continue;
            (void)is_cbz_junk_entry(st.m_filename);
            (void)bs_valid_zip_entry_name(st.m_filename, strlen(st.m_filename));
            size_t entry_size = 0;
            void *entry = zip_entry(&zip, st.m_filename, &entry_size);
            if (entry)
                mz_free(entry);
        }
        mz_zip_reader_end(&zip);
    }
}
#endif
````

## File: README.md
````markdown
# BeyondStats

Reading statistics for stock PocketBook e-readers — no KOReader, account, cloud,
or telemetry required. BeyondStats turns your reading activity into a clean,
e-ink-friendly stats app right on your device.

Fork of [nikljuel/better-stats](https://github.com/nikljuel/better-stats). See
[FORK_CHANGES.md](FORK_CHANGES.md) for everything that changed since upstream
v1.4.5.

> Tested on **PocketBook Era Lite (PB710), firmware 6.x**.

| Overview | Streak | Calendar |
|:---:|:---:|:---:|
| ![Overview](docs/images/overview.png) | ![Streak](docs/images/streak.png) | ![Calendar](docs/images/calendar.png) |

## What it does

- **Four views:**
  - **Overview** — your currently reading books with progress, today's reading
    time, average session length, and reading speed, plus overall library totals.
  - **Streak** — current and longest reading streaks, yearly activity heatmap,
    and monthly/yearly reading totals.
  - **Calendar** — day-by-day reading history and which books you read each day.
  - **Completed** — a cover shelf of your finished books with short titles
    under each cover; tap any cover to see the full title, full author name,
    calendar days spent from start to finish, estimated reading time, and
    session count.
- **Per-book stats & consistent totals:** Today's time, average session length,
  and pages/hour belong strictly to the book you're viewing. If you installed
  BeyondStats partway through a book, it estimates your earlier reading time
  from your reading pace — and Streak's monthly and yearly totals match the
  Completed shelf.
- **Accurate reading sessions:**
  - Only reads of **1 minute or more** count as sessions, so quick accidental
    opens don't skew your stats.
  - Reading past midnight or stepping away briefly (up to 5 minutes, e.g., to
    check stats or the home screen) stays one continuous session.
  - Putting your reader down or locking it for longer than 5 minutes cleanly
    ends the session and starts a fresh one when you resume.
- **Automatic & local:** Works automatically with the stock PocketBook reader
  for EPUB, FB2, and CBZ books, displays real book covers, and reads completion
  status directly from your PocketBook library without altering it.
- **Offline-first & private:** All reading data stays on your reader. When
  Wi-Fi is on, BeyondStats optionally checks GitHub for a newer release and
  shows a closeable popup if one is available (can be turned off in Settings).
- **Bilingual:** Supports German and English automatically based on your
  reader's language.

## Install & update

1. Grab the latest release ZIP from [`to_install/live/`](to_install/live/) (or
   GitHub Releases) and extract it.
2. Connect your PocketBook over USB and copy `BeyondStats.app`, `beyondstats/`,
   and `icons/` into your reader's existing `applications/` folder.
3. Eject safely and open **BeyondStats** once. Tracking and the custom app icon
   are set up automatically (if the home screen still shows a cached generic
   icon, restart the reader once).

**Updating BeyondStats:** Updates are installed manually over USB by copying the
new files over the old ones — no reboot is required. BeyondStats notifies you
when a newer release is posted on GitHub, or you can check manually in
**Settings → Check now**.

**Upgrading from BetterStats:** Copy BeyondStats over USB as above. Your
existing reading history, covers, and settings transfer automatically. Once you
delete the old `BetterStats.app`, BeyondStats cleans up the leftover old
launcher entry and file handler automatically.

**Rotation tip:** Automatic tracking is enabled by default. If it interferes
with G-sensor screen rotation on your reader, turn off Autostart in Settings
and open BeyondStats once after a reboot to start tracking manually.

## Versioning

Releases use the naming scheme `BeyondStats-f<commit_count>` — for example,
**BeyondStats-f90** was built from commit 90 (`Fork + 90`). On your reader,
the app always appears simply as **BeyondStats**.

## Project layout

```text
BeyondStats
|
+-- README.md                  overview & install guide
+-- FORK_CHANGES.md            changelog vs upstream
+-- VERSION                    current release number
+-- Makefile / CMakeLists.txt  build, test, package
|
+-- src/                       shared core (tracking, stats, covers, icons, update check)
+-- qt/                        Qt frontend & app icons
+-- inkview/                   fallback InkView frontend
+-- packaging/                 launcher & install notes
+-- test/                      automated tests
+-- tools/                     icon generator & check scripts
+-- vendor/                    bundled SQLite & miniz
+-- docs/                      BUILDING, HANDOVER, KOREADER, screenshots
+-- audit/                     audit reports & remediation plans
\-- to_install/                prebuilt bundles
    +-- live/                  <-- latest ready-to-install bundle
    \-- archive/               older builds & original upstream v1.4.5
```

## Documentation & development

All technical details, build instructions, architecture notes, and audit
records live in `docs/` and `audit/`:

- [FORK_CHANGES.md](FORK_CHANGES.md) — changelog compared to upstream BetterStats v1.4.5
- [docs/BUILDING.md](docs/BUILDING.md) — project layout, architecture, cross-builds, packaging, and local `make check`
- [docs/HANDOVER.md](docs/HANDOVER.md) — internal workings, lifecycle, and engineering history
- [docs/KOREADER.md](docs/KOREADER.md) — coexistence notes if you also use KOReader
- [audit/](audit/) — code audit reports and remediation plans

## Credits and license

Cross-compilation builds on
[fstanis/pocketbook-sdk-qt6](https://github.com/fstanis/pocketbook-sdk-qt6),
and the app bundles [SQLite](https://www.sqlite.org/) (public domain) and
[miniz](https://github.com/richgel999/miniz) (MIT).

MIT — see [LICENSE](LICENSE). Not affiliated with PocketBook; use at your own
risk.
````
