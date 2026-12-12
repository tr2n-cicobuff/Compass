// tst_reviewlogic.cpp — reviews, lists and covers without windows.

#include "core/ImageStore.h"
#include "core/ReviewLogic.h"

#include <QDir>
#include <QFile>
#include <QImageReader>
#include <QTemporaryDir>
#include <QTest>

using namespace compass;
using ReviewLogic::Kind;
using ReviewLogic::List;
using ReviewLogic::Sort;

namespace {

const QDateTime kNow(QDate(2026, 12, 10), QTime(12, 0));

ReviewLogic::Draft draft(const QString &title, int score, const QString &type = {})
{
    ReviewLogic::Draft d;
    d.title = title;
    d.score = score;
    d.type = type;
    return d;
}

QStringList titles(const QList<const Review *> &list)
{
    QStringList out;
    for (const Review *r : list)
        out << r->title;
    return out;
}

} // namespace

class TestReviewLogic : public QObject
{
    Q_OBJECT

private slots:
    void addValidatesTitleAndScore()
    {
        Data d;
        QVERIFY(!ReviewLogic::add(d, Kind::Games, draft(QStringLiteral(" "), 7), kNow));
        QVERIFY(!ReviewLogic::add(d, Kind::Games, draft(QStringLiteral("Hades"), 0), kNow));
        QVERIFY(!ReviewLogic::add(d, Kind::Games, draft(QStringLiteral("Hades"), 11), kNow));
        ReviewLogic::Draft full = draft(QStringLiteral("  Hades "), 9, QStringLiteral("book"));
        full.genre = QStringLiteral(" roguelike ");
        full.liked = QStringLiteral(" music ");
        const Review *r = ReviewLogic::add(d, Kind::Games, full, kNow);
        QVERIFY(r);
        QCOMPARE(r->title, QStringLiteral("Hades"));
        QCOMPARE(r->genre, QStringLiteral("roguelike"));
        QCOMPARE(r->liked, QStringLiteral("music"));
        QVERIFY(r->type.isEmpty());                 // games have no type
        QVERIFY(d.media.isEmpty());                 // the game did not end up in media
    }

    void mediaTypeIsChecked()
    {
        Data d;
        ReviewLogic::add(d, Kind::Media, draft(QStringLiteral("Dune"), 8, QStringLiteral("book")), kNow);
        ReviewLogic::add(d, Kind::Media, draft(QStringLiteral("???"), 5, QStringLiteral("podcast")), kNow);
        QCOMPARE(d.media[1].type, QStringLiteral("book"));
        QCOMPARE(d.media[0].type, QStringLiteral("movie"));   // unknown type → movie
    }

    void sortByDateAndScore()
    {
        Data d;
        ReviewLogic::add(d, Kind::Games, draft(QStringLiteral("old 8"), 8), kNow);
        ReviewLogic::add(d, Kind::Games, draft(QStringLiteral("mid 5"), 5), kNow.addDays(1));
        ReviewLogic::add(d, Kind::Games, draft(QStringLiteral("new 8"), 8), kNow.addDays(2));
        QCOMPARE(titles(ReviewLogic::sorted(d, Kind::Games, Sort::Date)),
                 (QStringList{"new 8", "mid 5", "old 8"}));
        // Equal scores: newer first.
        QCOMPARE(titles(ReviewLogic::sorted(d, Kind::Games, Sort::Score)),
                 (QStringList{"new 8", "old 8", "mid 5"}));
    }

    void filterByType()
    {
        Data d;
        ReviewLogic::add(d, Kind::Media, draft(QStringLiteral("Dune"), 8, QStringLiteral("book")), kNow);
        ReviewLogic::add(d, Kind::Media, draft(QStringLiteral("Arcane"), 9, QStringLiteral("show")), kNow);
        ReviewLogic::add(d, Kind::Media, draft(QStringLiteral("Berserk"), 10, QStringLiteral("manga")), kNow);
        QCOMPARE(titles(ReviewLogic::sorted(d, Kind::Media, Sort::Date, QStringLiteral("show"))),
                 QStringList{QStringLiteral("Arcane")});
        QCOMPARE(ReviewLogic::sorted(d, Kind::Media, Sort::Date).size(), 3);
        QVERIFY(ReviewLogic::sorted(d, Kind::Media, Sort::Date, QStringLiteral("anime")).isEmpty());
    }

    void removeReturnsImage()
    {
        Data d;
        ReviewLogic::Draft dr = draft(QStringLiteral("Celeste"), 10);
        dr.image = QStringLiteral("cover.jpg");
        const QString id = ReviewLogic::add(d, Kind::Games, dr, kNow)->id;
        QString image;
        QVERIFY(ReviewLogic::remove(d, Kind::Games, id, &image));
        QCOMPARE(image, QStringLiteral("cover.jpg"));
        QVERIFY(!ReviewLogic::remove(d, Kind::Games, id));
        QVERIFY(d.games.isEmpty());
    }

    void simpleLists()
    {
        Data d;
        QVERIFY(!ReviewLogic::addItem(d, List::Wishlist, QStringLiteral(" "), {}, kNow));
        ReviewLogic::addItem(d, List::CurrentGames, QStringLiteral("Hollow Knight"), QStringLiteral("book"), kNow);
        ReviewLogic::addItem(d, List::Wishlist, QStringLiteral("Dune 2"), QStringLiteral("movie"), kNow);
        const QString id = ReviewLogic::addItem(d, List::Wishlist, QStringLiteral("Frieren"), QStringLiteral("anime"), kNow)->id;
        QVERIFY(d.currentGames[0].type.isEmpty());   // "now playing" has no type
        QCOMPARE(d.mediaWishlist[0].title, QStringLiteral("Frieren"));   // newest first
        QCOMPARE(d.mediaWishlist[0].type, QStringLiteral("anime"));
        QVERIFY(ReviewLogic::removeItem(d, List::Wishlist, id));
        QVERIFY(!ReviewLogic::removeItem(d, List::CurrentMedia, id));
        QCOMPARE(d.mediaWishlist.size(), 1);
    }

    void imageStoreScalesAndRemoves()
    {
        QTemporaryDir dir;
        const QString images = dir.filePath(QStringLiteral("images"));
        QImage big(1200, 1800, QImage::Format_ARGB32);
        big.fill(QColor(200, 80, 40, 128));

        // Through a file on disk, as when choosing a cover in the dialog.
        const QString src = dir.filePath(QStringLiteral("poster.png"));
        QVERIFY(big.save(src));
        const QString name = ImageStore::importFile(src, images);
        QVERIFY(name.endsWith(QLatin1String(".jpg")));
        const QImage stored(ImageStore::path(name, images));
        QCOMPARE(stored.width(), ImageStore::kMaxWidth);
        QCOMPARE(stored.height(), 660);   // aspect ratio kept

        // A small image is not enlarged.
        QImage small(100, 50, QImage::Format_RGB32);
        small.fill(Qt::blue);
        QCOMPARE(QImage(ImageStore::path(ImageStore::save(small, images), images)).width(), 100);

        QVERIFY(ImageStore::importFile(dir.filePath(QStringLiteral("missing.png")), images).isEmpty());
        QVERIFY(ImageStore::remove(name, images));
        QVERIFY(!QFile::exists(ImageStore::path(name, images)));
        // Paths with folders are rejected: only a file inside images/ is deleted.
        QVERIFY(!ImageStore::remove(QStringLiteral("../poster.png"), images));
        QVERIFY(QFile::exists(src));
    }
};

QTEST_GUILESS_MAIN(TestReviewLogic)
#include "tst_reviewlogic.moc"
