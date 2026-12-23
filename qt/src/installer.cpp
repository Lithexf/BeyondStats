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
