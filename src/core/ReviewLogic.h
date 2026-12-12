// ReviewLogic.h — game and movie/book reviews and simple lists, without windows.
//
// Games and media share one Review struct (see Models.h) and differ only by
// their list in Data. Kind picks the list, so no second copy of the code is needed.

#pragma once

#include "Models.h"

#include <QDateTime>
#include <QList>
#include <QString>

#include <array>
#include <string_view>

namespace compass::ReviewLogic {

enum class Kind { Games, Media };
enum class Sort { Date, Score };
enum class List { CurrentGames, CurrentMedia, Wishlist };   // "now playing", "now watching", wishlist

// Media types in display order. The same word is stored in data.
inline constexpr std::array<std::string_view, 5> kMediaTypes{"movie", "show", "book", "anime", "manga"};
bool isMediaType(const QString &type);

// Everything entered in the review form. image is the name of an already saved file (ImageStore).
struct Draft
{
    QString title;
    QString genre;
    QString type;     // media only
    int score = 0;    // 1..10
    QString liked;
    QString disliked;
    QString review;
    QString image;
};

QList<Review> &reviews(Data &data, Kind kind);
const QList<Review> &reviews(const Data &data, Kind kind);

// A new review goes to the top. No title or a score outside 1..10 → nullptr.
// For media an unknown type becomes "movie"; games always have an empty type.
Review *add(Data &data, Kind kind, const Draft &draft, const QDateTime &now);

// Delete a review. image receives its picture name; the caller must delete that file.
bool remove(Data &data, Kind kind, const QString &id, QString *image = nullptr);

// For the page list: filter by type (empty means all) and sorting.
// By score: higher first; equal scores, newer first.
QList<const Review *> sorted(const Data &data, Kind kind, Sort sort, const QString &typeFilter = QString());

// ---- simple lists ----
QList<ListItem> &items(Data &data, List list);
const QList<ListItem> &items(const Data &data, List list);
ListItem *addItem(Data &data, List list, const QString &title, const QString &type, const QDateTime &now);
bool removeItem(Data &data, List list, const QString &id);

} // namespace compass::ReviewLogic
