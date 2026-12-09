// Storage.h — reading and writing data.json.
//
// Location: the user's app data folder; on Windows that is
//   C:/Users/<name>/AppData/Roaming/Compass/data.json
// Images (covers, background) live next to it in images/.
//
// Not saved on every action: a change starts a timer (500 ms),
// and further changes within that time restart it (debounce).
// One write hits the disk instead of ten. flush() is called on exit.

#pragma once

#include "AppData.h"

#include <QObject>
#include <QString>
#include <QTimer>

namespace compass {

class Storage : public QObject
{
    Q_OBJECT

public:
    enum class LoadResult {
        Fresh,      // no file — clean start
        Loaded,     // everything loaded
        Recovered   // file was corrupted: moved aside, started fresh
    };

    // Empty dir means the standard app folder. Tests pass a temporary folder.
    explicit Storage(AppData *app, const QString &dir = QString(), QObject *parent = nullptr);

    static QString defaultDir();

    QString dir() const { return m_dir; }
    QString dataFile() const;
    QString imagesDir() const;
    QString brokenFile() const { return m_brokenFile; } // where the corrupted file was moved

    LoadResult load();

    // Write right now. false on failure (the reason goes to saveFailed).
    bool saveNow();
    // Write only if there are unsaved changes (called on exit).
    bool flush();
    bool hasPendingChanges() const { return m_dirty; }

    void setDelay(int ms) { m_timer.setInterval(ms); }

signals:
    void saveFailed(const QString &error);

private:
    void scheduleSave();

    AppData *m_app;
    QString m_dir;
    QString m_brokenFile;
    QTimer m_timer;
    bool m_dirty = false;
    bool m_loading = false;
};

} // namespace compass
