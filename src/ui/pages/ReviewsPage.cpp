// ReviewsPage.cpp

#include "ReviewsPage.h"

#include "core/ImageStore.h"
#include "ui/widgets/Chips.h"
#include "ui/widgets/Kit.h"
#include "ui/widgets/ReviewCard.h"
#include "ui/widgets/ReviewForm.h"
#include "ui/widgets/SimpleList.h"

#include <QBoxLayout>
#include <QLabel>

namespace compass {

using ReviewLogic::Kind;
using ReviewLogic::List;

ReviewsPage::ReviewsPage(Kind kind, AppData *app, const QString &imagesDir, QWidget *parent)
    : PageBase(app, AppData::Reviews, parent)
    , m_kind(kind)
    , m_imagesDir(imagesDir)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(16);

    const bool games = kind == Kind::Games;
    if (games) {
        addList(List::CurrentGames, QStringLiteral("now playing"), QStringLiteral("what are you playing right now…"));
    } else {
        addList(List::CurrentMedia, QStringLiteral("now watching / reading"), QStringLiteral("title…"));
        addList(List::Wishlist, QStringLiteral("want to watch / read"), QStringLiteral("title…"));
    }

    // ---- form ----
    auto *formCard = new Kit::Card(games ? QStringLiteral("add a game") : QStringLiteral("write a review"), this);
    m_form = new ReviewForm(kind, imagesDir, formCard);
    formCard->body()->addWidget(m_form);
    connect(m_form, &ReviewForm::submitted, this, [this](const ReviewLogic::Draft &draft) {
        this->app()->modify(AppData::Reviews,
                            [&](Data &d) { ReviewLogic::add(d, m_kind, draft, QDateTime::currentDateTime()); });
    });
    m_layout->addWidget(formCard);

    // ---- review list ----
    m_reviewsCard = new Kit::Card(games ? QStringLiteral("my games") : QStringLiteral("my reviews"), this);
    m_sort = new ChipRow(m_reviewsCard);
    m_sort->addChip(QStringLiteral("date"), QStringLiteral("by date"));
    m_sort->addChip(QStringLiteral("score"), QStringLiteral("by score"));
    m_sort->setSelected(QStringLiteral("date"));
    // Sorting and filtering only change the view, not data, so rebuild right away.
    connect(m_sort, &ChipRow::selectionChanged, this, &ReviewsPage::rebuild);
    m_reviewsCard->body()->addWidget(m_sort);
    m_reviewsCard->body()->addSpacing(8);

    if (!games) {
        m_filter = new ChipRow(m_reviewsCard);
        m_filter->addChip(QStringLiteral("all"), QStringLiteral("all"));
        for (std::string_view t : ReviewLogic::kMediaTypes) {
            const QString id = QString::fromLatin1(t.data(), qsizetype(t.size()));
            m_filter->addChip(id, id);
        }
        m_filter->setSelected(QStringLiteral("all"));
        connect(m_filter, &ChipRow::selectionChanged, this, &ReviewsPage::rebuild);
        m_reviewsCard->body()->addWidget(m_filter);
        m_reviewsCard->body()->addSpacing(8);
    }

    m_cards = new QVBoxLayout;
    m_cards->setSpacing(10);
    m_reviewsCard->body()->addLayout(m_cards);
    m_layout->addWidget(m_reviewsCard);
    m_layout->addStretch();
}

SimpleList *ReviewsPage::addList(List list, const QString &title, const QString &placeholder)
{
    auto *card = new Kit::Card(title, this);
    auto *simple = new SimpleList(placeholder, list != List::CurrentGames, card);
    card->body()->addWidget(simple);
    connect(simple, &SimpleList::addRequested, this, [this, list](const QString &text, const QString &type) {
        app()->modify(AppData::Reviews,
                      [&](Data &d) { ReviewLogic::addItem(d, list, text, type, QDateTime::currentDateTime()); });
    });
    connect(simple, &SimpleList::removeRequested, this, [this, list](const QString &id) {
        app()->modify(AppData::Reviews, [&](Data &d) { ReviewLogic::removeItem(d, list, id); });
    });
    m_lists.append({list, simple});
    m_layout->addWidget(card);
    return simple;
}

void ReviewsPage::rebuild()
{
    const Data &d = app()->data();
    for (const auto &[list, widget] : std::as_const(m_lists))
        widget->setItems(ReviewLogic::items(d, list));

    Kit::clearLayout(m_cards);
    const auto sort = m_sort->selected() == QLatin1String("score") ? ReviewLogic::Sort::Score : ReviewLogic::Sort::Date;
    const QString filter = m_filter && m_filter->selected() != QLatin1String("all") ? m_filter->selected() : QString();
    const QList<const Review *> reviews = ReviewLogic::sorted(d, m_kind, sort, filter);
    m_reviewsCard->setBadge(int(ReviewLogic::reviews(d, m_kind).size()));

    if (reviews.isEmpty()) {
        QString text;
        if (ReviewLogic::reviews(d, m_kind).isEmpty())
            text = m_kind == Kind::Games ? QStringLiteral("no reviews yet, add your first game")
                                         : QStringLiteral("no reviews yet");
        else
            text = QStringLiteral("nothing of this type");
        m_cards->addWidget(Kit::emptyState(text, m_reviewsCard));
        return;
    }
    for (const Review *r : reviews) {
        auto *card = new ReviewCard(*r, m_imagesDir, m_reviewsCard);
        connect(card, &ReviewCard::removeRequested, this, &ReviewsPage::removeReview);
        m_cards->addWidget(card);
    }
}

void ReviewsPage::removeReview(const QString &id)
{
    QString image;
    app()->modify(AppData::Reviews, [&](Data &d) { ReviewLogic::remove(d, m_kind, id, &image); });
    // Nobody needs the cover any more: delete the file so images/ doesn't collect junk.
    if (!image.isEmpty())
        ImageStore::remove(image, m_imagesDir);
}

} // namespace compass
