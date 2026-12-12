// ImageStore.cpp

#include "ImageStore.h"

#include "Models.h"

#include <QDir>
#include <QFile>
#include <QImageReader>
#include <QPainter>

namespace compass::ImageStore {

namespace {

bool isPlainName(const QString &name)
{
    return !name.isEmpty() && !name.contains(QLatin1Char('/')) && !name.contains(QLatin1Char('\\'))
           && name != QLatin1String(".") && name != QLatin1String("..");
}

} // namespace

QString path(const QString &fileName, const QString &imagesDir)
{
    return imagesDir + QLatin1Char('/') + fileName;
}

QString importFile(const QString &filePath, const QString &imagesDir, int maxWidth)
{
    QImageReader reader(filePath);
    reader.setAutoTransform(true);   // phone photos: rotate by EXIF, the way people see them
    // Read a large image already scaled down: decoding 4000 px only to shrink it
    // to 440 wastes memory and time. For JPEG this happens during decoding.
    const QSize size = reader.size();
    if (size.isValid() && size.width() > maxWidth)
        reader.setScaledSize(size.scaled(maxWidth, size.height(), Qt::KeepAspectRatio));
    QImage image = reader.read();
    if (image.isNull())
        return {};
    return save(std::move(image), imagesDir, maxWidth);
}

QString save(QImage image, const QString &imagesDir, int maxWidth)
{
    if (image.isNull())
        return {};
    if (image.width() > maxWidth)
        image = image.scaledToWidth(maxWidth, Qt::SmoothTransformation);
    // JPEG has no transparency: transparent areas are filled with the card colour, not black.
    if (image.hasAlphaChannel()) {
        QImage flat(image.size(), QImage::Format_RGB32);
        flat.fill(QColor(0x16, 0x1F, 0x10));
        QPainter(&flat).drawImage(0, 0, image);
        image = std::move(flat);
    }
    if (!QDir().mkpath(imagesDir))
        return {};
    const QString name = newId() + QStringLiteral(".jpg");
    if (!image.save(path(name, imagesDir), "JPG", kQuality))
        return {};
    return name;
}

bool remove(const QString &fileName, const QString &imagesDir)
{
    return isPlainName(fileName) && QFile::remove(path(fileName, imagesDir));
}

} // namespace compass::ImageStore
