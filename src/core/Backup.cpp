// Backup.cpp

#include "Backup.h"

#include "ImageStore.h"
#include "LegacyImport.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace compass::Backup {

namespace {

// Image file → "data:image/jpeg;base64,…". No file: empty string.
QString toDataUrl(const QString &fileName, const QString &imagesDir)
{
    if (fileName.isEmpty())
        return {};
    QFile f(ImageStore::path(fileName, imagesDir));
    if (!f.open(QIODevice::ReadOnly))
        return {};
    QString type = QFileInfo(fileName).suffix().toLower();
    if (type == QLatin1String("jpg"))
        type = QStringLiteral("jpeg");
    return QStringLiteral("data:image/%1;base64,").arg(type) + QString::fromLatin1(f.readAll().toBase64());
}

QJsonArray embedImages(QJsonArray list, const QString &imagesDir)
{
    for (QJsonValueRef v : list) {
        QJsonObject o = v.toObject();
        const QString image = o.value(QLatin1String("image")).toString();
        if (!image.isEmpty()) {
            const QString url = toDataUrl(image, imagesDir);
            if (url.isEmpty())
                o.remove(QStringLiteral("image"));   // no file: don't point to nothing
            else
                o.insert(QStringLiteral("image"), url);
            v = o;
        }
    }
    return list;
}

// Does it look like Compass data: at least one known field.
bool looksLikeCompass(const QJsonObject &o)
{
    static const char *keys[] = {"tasks", "checkins", "journal", "projects", "games", "media", "settings"};
    for (const char *k : keys) {
        if (o.contains(QLatin1String(k)))
            return true;
    }
    return false;
}

} // namespace

QByteArray exportJson(const Data &data, const QString &imagesDir)
{
    QJsonObject o = data.toJson();
    o.insert(QStringLiteral("games"), embedImages(o.value(QLatin1String("games")).toArray(), imagesDir));
    o.insert(QStringLiteral("media"), embedImages(o.value(QLatin1String("media")).toArray(), imagesDir));
    QJsonObject settings = o.value(QLatin1String("settings")).toObject();
    const QString bg = toDataUrl(data.settings.background, imagesDir);
    if (bg.isEmpty())
        settings.remove(QStringLiteral("background"));
    else
        settings.insert(QStringLiteral("background"), bg);
    o.insert(QStringLiteral("settings"), settings);
    return QJsonDocument(o).toJson(QJsonDocument::Indented);
}

bool exportTo(const QString &path, const Data &data, const QString &imagesDir, QString *error)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(exportJson(data, imagesDir)) < 0 || !file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

ImportResult importFrom(const QString &path, const QString &imagesDir)
{
    ImportResult r;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        r.error = QStringLiteral("couldn't open the file");
        return r;
    }
    QJsonParseError parse;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &parse);
    if (parse.error != QJsonParseError::NoError || !doc.isObject()) {
        r.error = QStringLiteral("this file isn't a valid backup (broken JSON)");
        return r;
    }
    const QJsonObject o = doc.object();
    if (!looksLikeCompass(o)) {
        r.error = QStringLiteral("this file doesn't look like a Compass backup");
        return r;
    }
    if (o.value(QLatin1String("version")).toInt() > Data::FormatVersion) {
        r.error = QStringLiteral("this backup was made by a newer version of Compass");
        return r;
    }
    // Both our export and the HTML backup store images as data:image strings; one piece of code extracts them.
    LegacyImport::Result imported = LegacyImport::fromHtmlBackup(o, imagesDir);
    r.ok = true;
    r.data = std::move(imported.data);
    r.imagesSaved = imported.imagesSaved;
    r.warnings = imported.warnings;
    return r;
}

QString saveSafetyCopy(const Data &current, const QString &dataDir, const QDateTime &now)
{
    QDir().mkpath(dataDir);   // the folder may not exist yet if data was never saved
    const QString path = dataDir + QStringLiteral("/data.before-import-")
                         + now.toString(QStringLiteral("yyyy-MM-dd-HHmmss")) + QStringLiteral(".json");
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {};
    file.write(QJsonDocument(current.toJson()).toJson(QJsonDocument::Compact));
    return file.commit() ? path : QString();
}

} // namespace compass::Backup
