// ReviewCard.cpp

#include "ReviewCard.h"

#include "Kit.h"
#include "core/ImageStore.h"
#include "ui/Theme.h"

#include <QBoxLayout>
#include <QLabel>
#include <QPixmapCache>

namespace compass {

namespace {

// The cover cropped around its centre to the frame size (like object-fit: cover in CSS).
QPixmap coverPixmap(const QString &file, const QString &imagesDir, qreal dpr)
{
    const QString key = QStringLiteral("cover:%1@%2").arg(file).arg(dpr);
    QPixmap pm;
    if (QPixmapCache::find(key, &pm))
        return pm;
    const QPixmap src(ImageStore::path(file, imagesDir));
    if (src.isNull())
        return {};
    const QSize target = QSize(ReviewCard::kCoverW, ReviewCard::kCoverH) * dpr;
    const QPixmap scaled = src.scaled(target, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    pm = scaled.copy((scaled.width() - target.width()) / 2, (scaled.height() - target.height()) / 2,
                     target.width(), target.height());
    pm.setDevicePixelRatio(dpr);   // the image stays sharp on a 150% scaled screen
    QPixmapCache::insert(key, pm);
    return pm;
}

// A "LIKED / text" block. Empty blocks are not shown.
void addSection(QVBoxLayout *layout, const QString &label, const QString &text, QWidget *parent)
{
    if (text.isEmpty())
        return;
    auto *l = new QLabel(label, parent);
    l->setObjectName(QStringLiteral("FieldLabel"));
    l->setFont(Kit::capsFont(10, QFont::Normal, 0.8));
    auto *t = new QLabel(text, parent);
    t->setObjectName(QStringLiteral("SmallText"));
    t->setWordWrap(true);
    t->setTextInteractionFlags(Qt::TextSelectableByMouse);   // your own text can be copied
    layout->addSpacing(8);
    layout->addWidget(l);
    layout->addSpacing(2);
    layout->addWidget(t);
}

} // namespace

ReviewCard::ReviewCard(const Review &r, const QString &imagesDir, QWidget *parent)
    : QFrame(parent)
    , m_id(r.id)
{
    setObjectName(QStringLiteral("ReviewCard"));

    auto *cover = new QLabel(this);
    cover->setObjectName(QStringLiteral("Cover"));
    cover->setFixedSize(kCoverW, kCoverH);
    if (!r.image.isEmpty())
        cover->setPixmap(coverPixmap(r.image, imagesDir, devicePixelRatioF()));

    auto *title = new QLabel(r.title, this);
    title->setObjectName(QStringLiteral("ReviewTitle"));
    title->setWordWrap(true);

    QStringList meta;
    if (!r.type.isEmpty())
        meta << r.type;
    if (!r.genre.isEmpty())
        meta << r.genre;
    auto *badge = new QLabel(meta.join(QStringLiteral(" · ")), this);
    badge->setObjectName(QStringLiteral("SmallInfo"));
    badge->setVisible(!meta.isEmpty());

    auto *score = new QLabel(QStringLiteral("%1/10").arg(r.score), this);
    score->setObjectName(QStringLiteral("ScoreText"));
    score->setAccessibleName(QStringLiteral("score"));

    auto *info = new QVBoxLayout;
    info->setSpacing(4);
    info->addWidget(title);
    info->addWidget(badge);
    info->addStretch();
    info->addWidget(score);

    auto *top = new QHBoxLayout;
    top->setSpacing(12);
    top->addWidget(cover, 0, Qt::AlignTop);
    top->addLayout(info, 1);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 8);
    layout->setSpacing(0);
    layout->addLayout(top);
    addSection(layout, QStringLiteral("liked"), r.liked, this);
    addSection(layout, QStringLiteral("disliked"), r.disliked, this);
    addSection(layout, QStringLiteral("review"), r.review, this);

    auto *remove = new Kit::ConfirmButton(QStringLiteral("delete"), this);
    connect(remove, &Kit::ConfirmButton::confirmed, this, [this] { emit removeRequested(m_id); });
    layout->addSpacing(4);
    layout->addWidget(remove, 0, Qt::AlignRight);
}

} // namespace compass
