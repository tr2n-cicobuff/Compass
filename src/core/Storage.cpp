// Storage.cpp

#include "Storage.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSaveFile>
#include <QStandardPaths>

namespace compass {

Storage::Storage(AppData *app, const QString &dir, QObject *parent)
    : QObject(parent)
    , m_app(app)
    , m_dir(dir.isEmpty() ? defaultDir() : dir)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(500);
    connect(&m_timer, &QTimer::timeout, this, &Storage::saveNow);
    connect(m_app, &AppData::changed, this, &Storage::scheduleSave);
}

QString Storage::defaultDir()
{
    // AppDataLocation = .../AppData/Roaming/<app name>; the name is set in main.cpp.
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

QString Storage::dataFile() const
{
    return m_dir + QStringLiteral("/data.json");
}

QString Storage::imagesDir() const
{
    return m_dir + QStringLiteral("/images");
}

Storage::LoadResult Storage::load()
{
    // While loading, the changed signal from replaceAll must not trigger a save:
    // there is no point writing back a file that was just read.
    m_loading = true;
    LoadResult result = LoadResult::Fresh;
    Data data;

    QFile file(dataFile());
    if (file.open(QIODevice::ReadOnly)) {
        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
        file.close();

        if (error.error == QJsonParseError::NoError && doc.isObject()) {
            data = Data::fromJson(doc.object());
            result = LoadResult::Loaded;
        } else {
            // The file is corrupted (e.g. a power cut while an older program was writing it).
            // Don't delete it, move it aside: something may still be recoverable by hand.
            m_brokenFile = m_dir + QStringLiteral("/data.broken-")
                         + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"))
                         + QStringLiteral(".json");
            QFile::rename(dataFile(), m_brokenFile);
            result = LoadResult::Recovered;
        }
    }

    m_app->replaceAll(std::move(data));
    m_loading = false;
    m_dirty = false;
    m_timer.stop();
    return result;
}

void Storage::scheduleSave()
{
    if (m_loading)
        return;
    m_dirty = true;
    m_timer.start(); // start() on a running timer restarts the countdown — that is the debounce
}

bool Storage::saveNow()
{
    m_timer.stop();

    if (!QDir().mkpath(m_dir)) {
        emit saveFailed(tr("Cannot create folder %1").arg(m_dir));
        return false;
    }

    // QSaveFile writes to a temporary file and replaces data.json only at the end.
    // If writing is interrupted, the old data.json stays intact.
    QSaveFile file(dataFile());
    if (!file.open(QIODevice::WriteOnly)) {
        emit saveFailed(file.errorString());
        return false;
    }
    // Compact: no indentation or newlines, so the file is smaller and faster to write.
    file.write(QJsonDocument(m_app->data().toJson()).toJson(QJsonDocument::Compact));
    if (!file.commit()) {
        emit saveFailed(file.errorString());
        return false;
    }

    m_dirty = false;
    return true;
}

bool Storage::flush()
{
    return m_dirty ? saveNow() : true;
}

} // namespace compass
