#include "installer.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

extern "C" {
#include "autostart.h"
}

namespace {

constexpr const char *kDefaultInstallRoot = "/mnt/ext1";
constexpr const char *kIconRel = "applications/icons/betterstats.bmp";
constexpr const char *kIconFocusedRel = "applications/icons/betterstats_f.bmp";
constexpr const char *kAppId = "U_betterstats";

QString installRoot()
{
    const QByteArray env = qgetenv("BETTERSTATS_INSTALL_ROOT");
    QString root = env.isEmpty() ? QString::fromLatin1(kDefaultInstallRoot)
                                 : QString::fromUtf8(env);
    while (root.size() > 1 && root.endsWith(QLatin1Char('/')))
        root.chop(1);
    return root;
}

bool writeFileAtomically(const QString &path, const QByteArray &data)
{
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly))
        return false;
    const qint64 written = out.write(data);
    if (written != data.size()) {
        out.cancelWriting();
        return false;
    }
    return out.commit();
}

/* Compare rather than skip when the file is already there: the icons ship with
 * the app and change between releases, so an existing install must pick the new
 * one up. Skipping on equal content keeps this a no-op on every later start
 * instead of rewriting flash each time. */
void writeResourceIfChanged(const QString &resource, const QString &dest)
{
    QFile src(resource);
    if (!src.open(QIODevice::ReadOnly))
        return;
    const QByteArray data = src.readAll();
    QFile existing(dest);
    if (existing.open(QIODevice::ReadOnly)) {
        const bool same = existing.readAll() == data;
        existing.close();
        if (same)
            return;
    }
    writeFileAtomically(dest, data);
}

void patchViewJson(const QString &rootDir)
{
    const QString viewJsonPath =
        rootDir + QStringLiteral("/system/config/desktop/view.json");
    const QString backupPath =
        rootDir + QStringLiteral("/system/config/desktop/view.json.betterstats-backup");
    const QString appPath =
        rootDir + QStringLiteral("/applications/BetterStats.app");

    QFile file{viewJsonPath};
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QByteArray raw = file.readAll();
    file.close();
    QJsonParseError error;
    QJsonDocument document = QJsonDocument::fromJson(raw, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        return;
    QJsonObject root = document.object();
    QJsonObject apps = root.value(QStringLiteral("applications")).toObject();
    if (apps.contains(QLatin1String(kAppId)))
        return;
    if (!QFile::exists(backupPath)) {
        if (!QFile::copy(viewJsonPath, backupPath))
            return;
    }

    QJsonObject entry;
    entry[QStringLiteral("path")] = appPath;
    entry[QStringLiteral("title")] = QStringLiteral("Better Stats");
    entry[QStringLiteral("icon")] =
        QJsonObject{{QStringLiteral("path"), QLatin1String(kIconRel)}};
    entry[QStringLiteral("focused_icon")] =
        QJsonObject{{QStringLiteral("path"), QLatin1String(kIconFocusedRel)}};
    apps[QLatin1String(kAppId)] = entry;
    root[QStringLiteral("applications")] = apps;

    QJsonObject view = root.value(QStringLiteral("view")).toObject();
    QJsonArray groups = view.value(QStringLiteral("groups")).toArray();
    if (!groups.isEmpty()) {
        QJsonObject first = groups.at(0).toObject();
        QJsonArray list = first.value(QStringLiteral("apps")).toArray();
        list.append(QLatin1String(kAppId));
        first[QStringLiteral("apps")] = list;
        groups.replace(0, first);
        view[QStringLiteral("groups")] = groups;
        root[QStringLiteral("view")] = view;
    }
    const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Indented);
    writeFileAtomically(viewJsonPath, payload);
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
    const QString root = installRoot();
    const QString iconDir = root + QStringLiteral("/applications/icons");
    QDir().mkpath(iconDir);
    writeResourceIfChanged(QStringLiteral(":/betterstats.bmp"),
                           iconDir + QStringLiteral("/betterstats.bmp"));
    writeResourceIfChanged(QStringLiteral(":/betterstats_f.bmp"),
                           iconDir + QStringLiteral("/betterstats_f.bmp"));
    patchViewJson(root);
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
