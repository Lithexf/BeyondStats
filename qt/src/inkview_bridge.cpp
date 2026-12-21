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
