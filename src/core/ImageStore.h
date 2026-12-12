// ImageStore.h — review covers in the images/ folder next to data.json.
//
// data.json stores only the file name ("3f2a….jpg"); the image itself is a separate file.
// Covers are scaled to 440 px wide: they are small on screen, and 440 leaves
// headroom for 150–200% Windows scaling. JPEG at quality 85 is about 30–60 KB.

#pragma once

#include <QImage>
#include <QString>

namespace compass::ImageStore {

inline constexpr int kMaxWidth = 440;
inline constexpr int kBackgroundWidth = 1920;   // custom window background image: full screen width
inline constexpr int kQuality = 85;

// Read an image from disk, scale it down and save it into imagesDir. Returns the file name,
// or empty if the file is not an image or couldn't be written.
// maxWidth: the width to scale down to (covers: kMaxWidth, background: kBackgroundWidth).
QString importFile(const QString &path, const QString &imagesDir, int maxWidth = kMaxWidth);

// Same for an image already in memory (tests, pasting from the clipboard).
QString save(QImage image, const QString &imagesDir, int maxWidth = kMaxWidth);

// Delete a cover file. Only a bare file name without folders is accepted:
// even a corrupted data.json can't cause deleting anything outside images/.
bool remove(const QString &fileName, const QString &imagesDir);

QString path(const QString &fileName, const QString &imagesDir);

} // namespace compass::ImageStore
