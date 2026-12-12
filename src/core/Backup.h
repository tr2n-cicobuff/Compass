// Backup.h — export and import of all data as one file.
//
// Export: an ordinary data.json, except that images (covers and background) are embedded as
// "data:image/jpeg;base64,…" strings, as in HTML-version backups. The file is
// self-contained: move it to another computer and everything opens.
//
// Import understands both our file and an HTML-version backup: images are extracted to images/
// by the same code as in LegacyImport. A file that doesn't look like Compass data
// is rejected, and the current data is left untouched.

#pragma once

#include "Models.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

namespace compass::Backup {

// Data with embedded images, human-readable (indented).
QByteArray exportJson(const Data &data, const QString &imagesDir);
bool exportTo(const QString &path, const Data &data, const QString &imagesDir, QString *error = nullptr);

struct ImportResult
{
    bool ok = false;
    QString error;        // why it failed (to show to the user)
    Data data;
    int imagesSaved = 0;
    QStringList warnings; // for example, a broken image inside the file
};

ImportResult importFrom(const QString &path, const QString &imagesDir);

// Safety net before an import: the current data goes to data.before-import-<date-time>.json
// next to data.json. Returns the copy's path (empty: could not write it).
QString saveSafetyCopy(const Data &current, const QString &dataDir, const QDateTime &now);

} // namespace compass::Backup
