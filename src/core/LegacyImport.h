// LegacyImport.h — importing a backup from the old HTML version of Compass.
//
// The format is almost the same as ours (see Models.h), with three differences:
//   1. images are stored inline as "data:image/jpeg;base64,..." strings —
//      they are saved as separate files in images/ and only the file name is kept;
//   2. there are removed fields (meds, medLog, task subject, showMeds) — they are not read;
//   3. very old backups store projects as an object, not an array — converted.
// Everything else is handled by the regular Data::fromJson.

#pragma once

#include "Models.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace compass::LegacyImport {

struct Result
{
    Data data;
    int imagesSaved = 0;
    QStringList warnings;   // what failed (for example, a broken image)
};

// An HTML-version backup differs from our file by having no "version" field.
bool looksLikeLegacy(const QJsonObject &backup);

// imagesDir is where images are saved (Storage::imagesDir()).
Result fromHtmlBackup(QJsonObject backup, const QString &imagesDir);

} // namespace compass::LegacyImport
