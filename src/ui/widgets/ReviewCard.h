// ReviewCard.h — a single review card in "my games" / "my reviews".
//
//   [cover]    Title
//              movie · sci-fi        9/10
//   LIKED     ...
//   DISLIKED  ...
//   REVIEW    ...
//                                  delete
//
// Covers are cached in QPixmapCache: when the list rebuilds, the image is not read
// from disk again but taken already scaled from memory.

#pragma once

#include "core/Models.h"

#include <QFrame>

namespace compass {

class ReviewCard : public QFrame
{
    Q_OBJECT

public:
    static constexpr int kCoverW = 64;
    static constexpr int kCoverH = 90;

    ReviewCard(const Review &review, const QString &imagesDir, QWidget *parent = nullptr);
    QString reviewId() const { return m_id; }

signals:
    void removeRequested(const QString &id);

private:
    QString m_id;
};

} // namespace compass
