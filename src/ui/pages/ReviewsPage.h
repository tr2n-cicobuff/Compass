// ReviewsPage.h — the games and movies/books sections. One class for both:
//
//   games:  now playing  →  add a game  →  my games (sorting)
//   media:  now watching / reading  →  want to watch / read  →  write a review
//           →  my reviews (sorting + type filter)
//
// They differ only in Kind and their lists, so two separate pages
// would almost entirely duplicate each other.
//
// The review form is created once and not recreated on rebuild: if, while
// writing a review you add something to "now playing", the unfinished text survives.

#pragma once

#include "PageBase.h"
#include "core/ReviewLogic.h"

class QVBoxLayout;

namespace compass {

class ChipRow;
class ReviewForm;
class SimpleList;

namespace Kit {
class Card;
}

class ReviewsPage : public PageBase
{
    Q_OBJECT

public:
    ReviewsPage(ReviewLogic::Kind kind, AppData *app, const QString &imagesDir, QWidget *parent = nullptr);

    ReviewForm *form() const { return m_form; }
    ChipRow *sortRow() const { return m_sort; }
    ChipRow *filterRow() const { return m_filter; }   // nullptr for games

protected:
    void rebuild() override;

private:
    SimpleList *addList(ReviewLogic::List list, const QString &title, const QString &placeholder);
    void removeReview(const QString &id);

    ReviewLogic::Kind m_kind;
    QString m_imagesDir;
    QList<std::pair<ReviewLogic::List, SimpleList *>> m_lists;
    ReviewForm *m_form;
    Kit::Card *m_reviewsCard;
    ChipRow *m_sort;
    ChipRow *m_filter = nullptr;
    QVBoxLayout *m_cards;
    QVBoxLayout *m_layout;
};

} // namespace compass
