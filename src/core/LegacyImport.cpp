// LegacyImport.cpp

#include "LegacyImport.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>

namespace compass::LegacyImport {

namespace {

// "data:image/png;base64,AAAA..." → file images/<id>.png; returns the file name.
// Empty string: there was no image or it could not be saved.
QString saveDataUrl(const QString &url, const QString &imagesDir, Result &result)
{
    if (url.isEmpty())
        return {};

    static const QLatin1String prefix("data:image/");
    const qsizetype comma = url.indexOf(QLatin1Char(','));
    const qsizetype semicolon = url.indexOf(QLatin1Char(';'));
    if (!url.startsWith(prefix) || comma < 0 || semicolon < 0 || semicolon > comma) {
        result.warnings << QStringLiteral("Skipped an image in an unknown format");
        return {};
    }

    // Image type between "data:image/" and ";": jpeg, png, webp, gif...
    QString ext = url.mid(prefix.size(), semicolon - prefix.size()).toLower();
    if (ext == QLatin1String("jpeg"))
        ext = QStringLiteral("jpg");

    // QStringView is a view into the string without copying: base64 can be hundreds of KB.
    const QByteArray bytes = QByteArray::fromBase64(QStringView(url).mid(comma + 1).toLatin1());
    if (bytes.isEmpty()) {
        result.warnings << QStringLiteral("Skipped an empty image");
        return {};
    }

    QDir().mkpath(imagesDir);
    const QString name = newId() + QLatin1Char('.') + ext;
    QFile file(imagesDir + QLatin1Char('/') + name);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) {
        result.warnings << QStringLiteral("Could not save image %1").arg(name);
        return {};
    }
    ++result.imagesSaved;
    return name;
}

// Walk an array (games or media) and replace image data URLs with file names.
QJsonArray extractImages(QJsonArray items, const QString &imagesDir, Result &result)
{
    for (qsizetype i = 0; i < items.size(); ++i) {
        QJsonObject item = items.at(i).toObject();
        const QString url = item.value(QLatin1String("image")).toString();
        if (url.isEmpty())
            continue;
        item.insert(QStringLiteral("image"), saveDataUrl(url, imagesDir, result));
        items.replace(i, item);
    }
    return items;
}

} // namespace

bool looksLikeLegacy(const QJsonObject &backup)
{
    return !backup.contains(QLatin1String("version"))
        && (backup.contains(QLatin1String("tasks")) || backup.contains(QLatin1String("settings")));
}

Result fromHtmlBackup(QJsonObject backup, const QString &imagesDir)
{
    Result result;

    // 1. Review and background images → separate files.
    backup.insert(QStringLiteral("games"),
                  extractImages(backup.value(QLatin1String("games")).toArray(), imagesDir, result));
    backup.insert(QStringLiteral("media"),
                  extractImages(backup.value(QLatin1String("media")).toArray(), imagesDir, result));

    QJsonObject settings = backup.value(QLatin1String("settings")).toObject();
    const QString bg = settings.value(QLatin1String("background")).toString();
    if (!bg.isEmpty())
        settings.insert(QStringLiteral("background"), saveDataUrl(bg, imagesDir, result));
    backup.insert(QStringLiteral("settings"), settings);

    // 2. Very old project format: { "name": "note", ... } → array.
    const QJsonValue projects = backup.value(QLatin1String("projects"));
    if (projects.isObject()) {
        const QJsonObject old = projects.toObject();
        QJsonArray list;
        for (auto it = old.begin(); it != old.end(); ++it) {
            QString name = it.key();
            if (!name.isEmpty())
                name[0] = name[0].toUpper();
            list.append(QJsonObject{{QStringLiteral("name"), name},
                                    {QStringLiteral("note"), it.value().toString()}});
        }
        backup.insert(QStringLiteral("projects"), list);
    }

    // 3. Removed fields (meds, medLog, subject...) are simply not read by Data::fromJson.
    result.data = Data::fromJson(backup);
    return result;
}

} // namespace compass::LegacyImport
