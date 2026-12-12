// ReviewLogic.cpp

#include "ReviewLogic.h"

#include <algorithm>

namespace compass::ReviewLogic {

bool isMediaType(const QString &type)
{
    return std::any_of(kMediaTypes.begin(), kMediaTypes.end(), [&](std::string_view t) {
        return type == QLatin1String(t.data(), qsizetype(t.size()));
    });
}

QList<Review> &reviews(Data &data, Kind kind)
{
    return kind == Kind::Games ? data.games : data.media;
}

const QList<Review> &reviews(const Data &data, Kind kind)
{
    return kind == Kind::Games ? data.games : data.media;
}

Review *add(Data &data, Kind kind, const Draft &draft, const QDateTime &now)
{
    const QString title = draft.title.trimmed();
    if (title.isEmpty() || draft.score < 1 || draft.score > 10)
        return nullptr;
    Review r;
    r.id = newId();
    r.title = title;
    r.genre = draft.genre.trimmed();
    if (kind == Kind::Media)
        r.type = isMediaType(draft.type) ? draft.type : QStringLiteral("movie");
    r.score = draft.score;
    r.liked = draft.liked.trimmed();
    r.disliked = draft.disliked.trimmed();
    r.review = draft.review.trimmed();
    r.image = draft.image;
    r.createdAt = now;
    QList<Review> &list = reviews(data, kind);
    list.prepend(std::move(r));
    return &list.first();
}

bool remove(Data &data, Kind kind, const QString &id, QString *image)
{
    QList<Review> &list = reviews(data, kind);
    for (qsizetype i = 0; i < list.size(); ++i) {
        if (list[i].id == id) {
            if (image)
                *image = list[i].image;
            list.removeAt(i);
            return true;
        }
    }
    return false;
}

QList<const Review *> sorted(const Data &data, Kind kind, Sort sort, const QString &typeFilter)
{
    const QList<Review> &list = reviews(data, kind);
    QList<const Review *> out;
    out.reserve(list.size());
    for (const Review &r : list) {
        if (typeFilter.isEmpty() || r.type == typeFilter)
            out.append(&r);
    }
    // Sort pointers, not the reviews themselves: no need to copy structs with long texts.
    std::stable_sort(out.begin(), out.end(), [sort](const Review *a, const Review *b) {
        if (sort == Sort::Score && a->score != b->score)
            return a->score > b->score;
        return a->createdAt > b->createdAt;
    });
    return out;
}

QList<ListItem> &items(Data &data, List list)
{
    switch (list) {
    case List::CurrentGames: return data.currentGames;
    case List::CurrentMedia: return data.currentMedia;
    case List::Wishlist:     break;
    }
    return data.mediaWishlist;
}

const QList<ListItem> &items(const Data &data, List list)
{
    return items(const_cast<Data &>(data), list);   // the same function, read-only
}

ListItem *addItem(Data &data, List list, const QString &title, const QString &type, const QDateTime &now)
{
    const QString trimmed = title.trimmed();
    if (trimmed.isEmpty())
        return nullptr;
    ListItem item;
    item.id = newId();
    item.title = trimmed;
    if (list != List::CurrentGames)
        item.type = isMediaType(type) ? type : QStringLiteral("movie");
    item.createdAt = now;
    QList<ListItem> &target = items(data, list);
    target.prepend(std::move(item));
    return &target.first();
}

bool removeItem(Data &data, List list, const QString &id)
{
    return items(data, list).removeIf([&](const ListItem &i) { return i.id == id; }) > 0;
}

} // namespace compass::ReviewLogic
