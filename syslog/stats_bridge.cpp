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
#include <QGuiApplication>
#include <QScreen>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

#include "inkview_bridge.h"
#include "installer.h"

extern "C" {
#include "daemon.h"
#include "lockscreen.h"
#include "stats_model.h"
#include "telemetry.h"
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
    if (!qGuiApp || qGuiApp->applicationState() == Qt::ApplicationActive)
        bs_ui_set_active(1);
    if (qGuiApp && qGuiApp->primaryScreen()) {
        const QSize sz = qGuiApp->primaryScreen()->size();
        bs_lockscreen_save_screen_size(sz.width(), sz.height());
    }
    if (bs_lockscreen_is_enabled()) {
        bs_lockscreen_result lres{};
        if (bs_lockscreen_sync(stats_db_path(), explorer_db_path(), 0, 1, &lres) == 0
            && lres.updated) {
            char data[256];
            std::snprintf(data, sizeof(data),
                          "{\"trigger\":\"ui_launch\",\"width\":%d,\"height\":%d,"
                          "\"render_ms\":%d,\"notified_taskmgr\":%s}",
                          lres.width, lres.height, lres.render_ms,
                          lres.notified_taskmgr ? "true" : "false");
            bs_telemetry_log("qt", "lockscreen_updated", nullptr, data);
        }
    }
#ifdef BEYONDSTATS_SYSLOG
    {
        char ver_esc[96], data[256];
        bs_telemetry_escape(update_.current_version, ver_esc, sizeof(ver_esc));
        std::snprintf(data, sizeof(data),
                      "{\"version\":\"%s\",\"auto_updates\":%s}",
                      ver_esc, bs_update_auto_enabled() ? "true" : "false");
        bs_telemetry_log("qt", "ui_launch", nullptr, data);
    }
#endif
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
    if (qGuiApp) {
        connect(qGuiApp, &QGuiApplication::applicationStateChanged, this,
                [this](Qt::ApplicationState state) {
                    if (state == Qt::ApplicationActive) {
                        bs_ui_set_active(1);
                        bool now = isScreenInverted();
                        if (now != inverted_) {
                            inverted_ = now;
                            emit invertedChanged();
                        }
                        checkDataModified();
                        if (inversionTimer_ && !inversionTimer_->isActive())
                            inversionTimer_->start(2000);
                        bs_telemetry_log("qt", "ui_state", nullptr,
                                         "{\"state\":\"active\",\"timers\":\"resumed\"}");
                    } else {
                        bs_ui_set_active(0);
                        if (inversionTimer_) {
                            inversionTimer_->stop();
                            bs_telemetry_log("qt", "ui_state", nullptr,
                                             "{\"state\":\"background\",\"timers\":\"paused\"}");
                        }
                    }
                });
        if (qGuiApp->applicationState() == Qt::ApplicationActive)
            inversionTimer_->start(2000);
    } else {
        inversionTimer_->start(2000);
    }
}

StatsBridge::~StatsBridge()
{
    bs_ui_set_active(0);
    bs_telemetry_log("qt", "ui_exit", nullptr, "{}");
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

bool StatsBridge::lockScreenCardEnabled() const
{
    return bs_lockscreen_is_enabled() != 0;
}

QString StatsBridge::lockScreenError() const
{
    return lockScreenError_;
}

void StatsBridge::setLockScreenCardEnabled(bool enabled)
{
    lockScreenError_.clear();
    if (enabled) {
        if (bs_lockscreen_set_enabled(1) != 0) {
            lockScreenError_ = QStringLiteral("Could not save lock screen setting.");
            std::fprintf(stderr, "beyondstats: could not save lock screen setting\n");
        } else {
            bs_lockscreen_result lres{};
            int sync_rc = bs_lockscreen_sync(stats_db_path(), explorer_db_path(),
                                             BS_LOCKSCREEN_SYNC_FORCE_REDRAW, 1, &lres);
            if (sync_rc != 0) {
                lockScreenError_ = QStringLiteral("Could not render lock screen card.");
                std::fprintf(stderr, "beyondstats: could not sync lock screen card\n");
            } else if (lres.updated) {
                char data[256];
                std::snprintf(data, sizeof(data),
                              "{\"trigger\":\"settings_enable\",\"width\":%d,\"height\":%d,"
                              "\"render_ms\":%d,\"notified_taskmgr\":%s}",
                              lres.width, lres.height, lres.render_ms,
                              lres.notified_taskmgr ? "true" : "false");
                bs_telemetry_log("qt", "lockscreen_updated", nullptr, data);
            }
        }
    } else {
        if (bs_lockscreen_unload(1) != 0) {
            lockScreenError_ = QStringLiteral("Could not restore default lock screen.");
            std::fprintf(stderr, "beyondstats: could not unload lock screen card\n");
        } else {
            bs_telemetry_log("qt", "lockscreen_unloaded", nullptr, "{}");
        }
    }
    emit lockScreenCardChanged();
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

    if (qEnvironmentVariable("BEYONDSTATS_OTA") == QLatin1String("off")) {
        if (!automatic) {
            update_.error = BS_UPDATE_ERR_UNSUPPORTED;
            qstrncpy(update_.detail,
                     "Update checks disabled by BEYONDSTATS_OTA=off",
                     sizeof(update_.detail));
            setUpdateState("error");
        }
        return;
    }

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
#ifdef BEYONDSTATS_SYSLOG
        {
            char lat_esc[96], data[256];
            bs_telemetry_escape(res->info.latest_version, lat_esc, sizeof(lat_esc));
            std::snprintf(data, sizeof(data),
                          "{\"automatic\":%s,\"result\":%d,\"latest\":\"%s\",\"error\":%d}",
                          automatic ? "true" : "false", res->result, lat_esc,
                          res->info.error);
            bs_telemetry_log("qt", "ui_update_check", nullptr, data);
        }
#endif
        if (res->result == BS_UPDATE_AVAILABLE) {
            update_ = res->info;
            setUpdateState("available");
            emit updateAvailablePrompt();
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
    out[QStringLiteral("totalPagesTurned")] = static_cast<qlonglong>(stats.total_pages_turned);
    out[QStringLiteral("booksTotal")] = stats.books_total;
    out[QStringLiteral("booksFinished")] = stats.books_finished;
    out[QStringLiteral("finishedFrac")] = stats.finished_fraction;
    out[QStringLiteral("hasRhythm")] = stats.has_rhythm != 0;
    out[QStringLiteral("rhythmMorning")] = stats.rhythm_pct[0];
    out[QStringLiteral("rhythmAfternoon")] = stats.rhythm_pct[1];
    out[QStringLiteral("rhythmEvening")] = stats.rhythm_pct[2];
    out[QStringLiteral("rhythmNight")] = stats.rhythm_pct[3];
    out[QStringLiteral("peakHourStart")] = stats.peak_hour_start;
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
    out[QStringLiteral("monthDaysRead")] = stats.month_days_read;
    out[QStringLiteral("monthSecs")] = qlonglong(stats.month_seconds);
    out[QStringLiteral("monthHours")] = double(stats.month_seconds) / 3600.0;
    out[QStringLiteral("yearSecs")] = qlonglong(stats.year_seconds);
    out[QStringLiteral("yearHours")] = double(stats.year_seconds) / 3600.0;
    out[QStringLiteral("lifetimeHours")] = stats.lifetime_hours;
    out[QStringLiteral("booksFinished")] = stats.books_finished;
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

QVariantMap StatsBridge::dailySeries(const QString &endDate, int numDays)
{
    if (!context_) {
        setLastError(openError_.isEmpty()
                         ? QStringLiteral("Database is not available")
                         : openError_);
        return {};
    }
    const QByteArray endUtf8 = endDate.toUtf8();
    bs_daily_series series{};
    bs_error error{};
    if (bs_load_daily_series(context_,
                             endUtf8.isEmpty() ? nullptr : endUtf8.constData(),
                             numDays, &series, &error) != 0) {
        recordError("bs_load_daily_series", error.code, error.message);
        return {};
    }
    clearLastError();
    QVariantList days;
    days.reserve(series.count);
    for (int i = 0; i < series.count; ++i) {
        const bs_daily_point &pt = series.days[i];
        QVariantMap entry;
        entry[QStringLiteral("date")] = QString::fromLatin1(pt.date);
        entry[QStringLiteral("year")] = pt.year;
        entry[QStringLiteral("month")] = pt.month;
        entry[QStringLiteral("day")] = pt.day;
        entry[QStringLiteral("weekday")] = pt.weekday;
        entry[QStringLiteral("secs")] = qlonglong(pt.seconds);
        days.append(entry);
    }
    QVariantMap out;
    out[QStringLiteral("days")] = days;
    out[QStringLiteral("count")] = series.count;
    out[QStringLiteral("activeDays")] = series.active_days;
    out[QStringLiteral("totalSecs")] = qlonglong(series.total_seconds);
    out[QStringLiteral("maxSecs")] = qlonglong(series.max_seconds);
    out[QStringLiteral("canRetreat")] = series.can_retreat != 0;
    out[QStringLiteral("canAdvance")] = series.can_advance != 0;
    out[QStringLiteral("startDate")] = QString::fromLatin1(series.start_date);
    out[QStringLiteral("endDate")] = QString::fromLatin1(series.end_date);
    out[QStringLiteral("prevEndDate")] = QString::fromLatin1(series.prev_end_date);
    out[QStringLiteral("nextEndDate")] = QString::fromLatin1(series.next_end_date);
    return out;
}
