#include "stats_bridge.h"

#include <cstdio>
#include <memory>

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
constexpr int kUpdateErrRestart = -102;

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
    std::fprintf(stderr, "betterstats: %s failed (code %d): %s\n",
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
    case BS_UPDATE_ERR_ASSET:
        return QStringLiteral("asset");
    case BS_UPDATE_ERR_CORRUPT:
        return QStringLiteral("corrupt");
    case BS_UPDATE_ERR_INSTALL:
        return QStringLiteral("install");
    case BS_UPDATE_ERR_UNSUPPORTED:
        return QStringLiteral("unsupported");
    case kUpdateErrSettings:
        return QStringLiteral("settings");
    case kUpdateErrRestart:
        return QStringLiteral("restart");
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

QString StatsBridge::releaseNotes(const QString &language)
{
    const QByteArray name = language.toUtf8();
    const char *notes = bs_update_release_notes(name.constData());
    releaseNotesPending_ = notes && *notes;
    return releaseNotesPending_ ? QString::fromUtf8(notes) : QString();
}

void StatsBridge::dismissReleaseNotes()
{
    if (!releaseNotesPending_)
        return;
    bs_update_mark_release_notes_seen();
    releaseNotesPending_ = false;
    if (automaticUpdateDeferred_) {
        automaticUpdateDeferred_ = false;
        QTimer::singleShot(0, this, &StatsBridge::automaticUpdate);
    }
}

void StatsBridge::setUpdateState(const char *state)
{
    updateState_ = QString::fromLatin1(state);
    emit updateChanged();
}

void StatsBridge::setAutomaticUpdates(bool enabled)
{
    if (bs_update_set_auto_enabled(enabled) != 0) {
        std::fprintf(stderr, "betterstats: could not save automatic update setting\n");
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

    const int connectMode = automatic ? BS_UPDATE_CONNECT_SILENT
                                      : BS_UPDATE_CONNECT_PROMPT;
    updateBusy_ = true;
    if (!automatic) {
        setUpdateState("checking");
    } else {
        emit updateChanged();
    }

    QThread *worker = QThread::create([res, connectMode] {
        res->result = bs_update_check(&res->info, connectMode);
    });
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
                         "betterstats: automatic update check failed (%d): %s\n",
                         res->info.error, res->info.detail);
            emit updateChanged();
        } else {
            update_ = res->info;
            setUpdateState("error");
        }
    }, Qt::QueuedConnection);
    worker->start();
}

void StatsBridge::installUpdate()
{
    if (updateBusy_ || updateState_ != QLatin1String("available"))
        return;

    struct InstallResult {
        bs_update_info info{};
        int result = BS_UPDATE_ERR_INSTALL;
    };
    auto res = std::make_shared<InstallResult>();
    res->info = update_;
    res->info.error = 0;
    res->info.detail[0] = '\0';

    updateBusy_ = true;
    setUpdateState("downloading");

    QThread *worker = QThread::create([res] {
        res->result = bs_update_install(&res->info);
    });
    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    connect(worker, &QThread::finished, this, [this, res] {
        update_ = res->info;
        if (res->result != 0) {
            updateBusy_ = false;
            setUpdateState("error");
            return;
        }
        setUpdateState("restarting");
        auto restartRc = std::make_shared<int>(-1);
        QThread *restartWorker = QThread::create([restartRc] {
            *restartRc = bs_update_restart();
        });
        connect(restartWorker, &QThread::finished, restartWorker,
                &QObject::deleteLater);
        connect(restartWorker, &QThread::finished, this, [this, restartRc] {
            updateBusy_ = false;
            if (*restartRc != 0) {
                update_.error = kUpdateErrRestart;
                qstrncpy(update_.detail, "Could not restart Better Stats",
                         sizeof(update_.detail));
                setUpdateState("error");
                return;
            }
            emit updateChanged();
            QTimer::singleShot(200, QCoreApplication::instance(),
                               &QCoreApplication::quit);
        }, Qt::QueuedConnection);
        restartWorker->start();
    }, Qt::QueuedConnection);
    worker->start();
}

void StatsBridge::automaticUpdate()
{
    if (releaseNotesPending_) {
        automaticUpdateDeferred_ = true;
        return;
    }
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
    out[QStringLiteral("todayPages")] = stats.today_pages;
    out[QStringLiteral("weekSecs")] = stats.week_secs;
    out[QStringLiteral("avgSessionMin")] = stats.avg_session_min;
    out[QStringLiteral("pagesPerMin")] = stats.pages_per_min;
    out[QStringLiteral("totalHours")] = stats.total_hours;
    out[QStringLiteral("booksTotal")] = stats.books_total;
    out[QStringLiteral("booksFinished")] = stats.books_finished;
    out[QStringLiteral("finishedFrac")] = stats.finished_fraction;
    out[QStringLiteral("streakDays")] = stats.streak_days;
    return out;
}

QVariantMap StatsBridge::currentBook()
{
    if (!context_) {
        setLastError(openError_.isEmpty()
                         ? QStringLiteral("Database is not available")
                         : openError_);
        return {{QStringLiteral("ok"), false}};
    }
    bs_current_book book{};
    bs_error error{};
    if (bs_load_current_book(context_, &book, &error) != 0) {
        recordError("bs_load_current_book", error.code, error.message);
        return {{QStringLiteral("ok"), false}};
    }
    clearLastError();
    QVariantMap out;
    out[QStringLiteral("ok")] = book.ok != 0;
    if (!book.ok)
        return out;
    out[QStringLiteral("title")] = QString::fromUtf8(book.title);
    out[QStringLiteral("author")] = QString::fromUtf8(book.author);
    out[QStringLiteral("percent")] = book.percent;
    out[QStringLiteral("completed")] = book.completed != 0;
    out[QStringLiteral("coverUrl")] = coverUrl(book.cover_path);
    out[QStringLiteral("bookSecs")] = qlonglong(book.book_seconds);
    out[QStringLiteral("priorSecs")] = qlonglong(book.prior_seconds);
    out[QStringLiteral("leftSecs")] = qlonglong(book.left_seconds);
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
    for (size_t i = 0; i < list.count; ++i) {
        const bs_current_book &b = list.books[i];
        QVariantMap m;
        m[QStringLiteral("ok")] = b.ok != 0;
        m[QStringLiteral("title")] = QString::fromUtf8(b.title);
        m[QStringLiteral("author")] = QString::fromUtf8(b.author);
        m[QStringLiteral("percent")] = b.percent;
        m[QStringLiteral("completed")] = b.completed != 0;
        m[QStringLiteral("coverUrl")] = coverUrl(b.cover_path);
        m[QStringLiteral("bookSecs")] = qlonglong(b.book_seconds);
        m[QStringLiteral("priorSecs")] = qlonglong(b.prior_seconds);
        m[QStringLiteral("leftSecs")] = qlonglong(b.left_seconds);
        out.append(m);
    }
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

QVariantMap StatsBridge::yearBooks(int value)
{
    if (!context_) {
        setLastError(openError_.isEmpty()
                         ? QStringLiteral("Database is not available")
                         : openError_);
        return {};
    }
    bs_year_books books{};
    bs_error error{};
    if (bs_load_year_books(context_, value, &books, &error) != 0) {
        recordError("bs_load_year_books", error.code, error.message);
        return {};
    }
    clearLastError();
    QVariantList months;
    for (int month = 0; month < 12; ++month) {
        QVariantList entries;
        for (size_t i = 0; i < books.month_count[month]; ++i)
            entries.append(bookMap(books.month[month][i]));
        months.append(QVariant(entries));
    }
    QVariantMap out;
    out[QStringLiteral("months")] = months;
    out[QStringLiteral("total")] = books.total;
    bs_year_books_free(&books);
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
