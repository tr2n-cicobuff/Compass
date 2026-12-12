// tst_backup.cpp — exporting and importing data as one file.

#include "core/Backup.h"
#include "core/ImageStore.h"
#include "core/ReviewLogic.h"
#include "core/TaskLogic.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

using namespace compass;

class TestBackup : public QObject
{
    Q_OBJECT

private:
    // Data with a cover and a background: the images are in the first "computer's" images/.
    static Data sample(const QString &imagesDir)
    {
        Data d;
        TaskLogic::add(d, QStringLiteral("water plants"), QDateTime::currentDateTime());
        QImage cover(300, 400, QImage::Format_RGB32);
        cover.fill(QColor(200, 100, 50));
        ReviewLogic::Draft r;
        r.title = QStringLiteral("Celeste");
        r.score = 10;
        r.image = ImageStore::save(cover, imagesDir);
        ReviewLogic::add(d, ReviewLogic::Kind::Games, r, QDateTime::currentDateTime());
        QImage bg(800, 500, QImage::Format_RGB32);
        bg.fill(QColor(20, 40, 60));
        d.settings.background = ImageStore::save(bg, imagesDir, ImageStore::kBackgroundWidth);
        d.settings.accent = QStringLiteral("blue");
        return d;
    }

private slots:
    void roundTripWithImages()
    {
        QTemporaryDir a, b;
        const QString imagesA = a.filePath(QStringLiteral("images")), imagesB = b.filePath(QStringLiteral("images"));
        const Data original = sample(imagesA);
        const QString file = a.filePath(QStringLiteral("backup.json"));
        QVERIFY(Backup::exportTo(file, original, imagesA));

        // Images are embedded in the file, not links to the first computer's files.
        QFile f(file);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QJsonObject json = QJsonDocument::fromJson(f.readAll()).object();
        QVERIFY(json.value(QLatin1String("games")).toArray()[0].toObject().value(QLatin1String("image"))
                    .toString().startsWith(QLatin1String("data:image/jpeg;base64,")));

        // "Second computer": an empty images folder.
        const Backup::ImportResult r = Backup::importFrom(file, imagesB);
        QVERIFY2(r.ok, qPrintable(r.error));
        QCOMPARE(r.imagesSaved, 2);
        QCOMPARE(r.data.tasks[0].text, QStringLiteral("water plants"));
        QCOMPARE(r.data.games[0].title, QStringLiteral("Celeste"));
        QCOMPARE(r.data.settings.accent, QStringLiteral("blue"));
        QCOMPARE(QImage(ImageStore::path(r.data.games[0].image, imagesB)).size(), QSize(300, 400));
        QCOMPARE(QImage(ImageStore::path(r.data.settings.background, imagesB)).width(), 800);
    }

    void missingImageIsDropped()
    {
        QTemporaryDir dir;
        Data d;
        ReviewLogic::Draft r;
        r.title = QStringLiteral("Ghost");
        r.score = 5;
        r.image = QStringLiteral("deleted-by-hand.jpg");
        ReviewLogic::add(d, ReviewLogic::Kind::Media, r, QDateTime::currentDateTime());
        const QJsonObject json = QJsonDocument::fromJson(Backup::exportJson(d, dir.path())).object();
        QVERIFY(!json.value(QLatin1String("media")).toArray()[0].toObject().contains(QLatin1String("image")));
    }

    void htmlBackupIsAccepted()
    {
        QTemporaryDir dir;
        const QString file = dir.filePath(QStringLiteral("old.json"));
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"({"tasks":[{"id":"t1","text":"from html","createdAt":1700000000000}],
                    "projects":{"garden":"seeds"}})");
        f.close();
        const Backup::ImportResult r = Backup::importFrom(file, dir.filePath(QStringLiteral("images")));
        QVERIFY(r.ok);
        QCOMPARE(r.data.tasks[0].text, QStringLiteral("from html"));
        QCOMPARE(r.data.projects[0].name, QStringLiteral("Garden"));
    }

    void badFilesAreRejected_data()
    {
        QTest::addColumn<QByteArray>("content");
        QTest::addColumn<QString>("errorPart");
        QTest::newRow("broken json") << QByteArray("{\"tasks\": [") << QStringLiteral("broken JSON");
        QTest::newRow("array") << QByteArray("[1, 2, 3]") << QStringLiteral("broken JSON");
        QTest::newRow("other app") << QByteArray(R"({"name": "something else"})") << QStringLiteral("doesn't look like");
        QTest::newRow("newer version") << QByteArray(R"({"version": 99, "tasks": []})") << QStringLiteral("newer version");
    }

    void badFilesAreRejected()
    {
        QFETCH(QByteArray, content);
        QFETCH(QString, errorPart);
        QTemporaryDir dir;
        const QString file = dir.filePath(QStringLiteral("bad.json"));
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(content);
        f.close();
        const Backup::ImportResult r = Backup::importFrom(file, dir.path());
        QVERIFY(!r.ok);
        QVERIFY2(r.error.contains(errorPart), qPrintable(r.error));
        QVERIFY(!Backup::importFrom(dir.filePath(QStringLiteral("missing.json")), dir.path()).ok);
    }

    void safetyCopy()
    {
        QTemporaryDir dir;
        Data d;
        TaskLogic::add(d, QStringLiteral("keep me"), QDateTime::currentDateTime());
        // The data folder doesn't exist yet (data never saved); the copy is still written.
        const QString path = Backup::saveSafetyCopy(d, dir.filePath(QStringLiteral("not-yet")),
                                                     QDateTime(QDate(2026, 12, 12), QTime(3, 15, 7)));
        QCOMPARE(QFileInfo(path).fileName(), QStringLiteral("data.before-import-2026-12-12-031507.json"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(Data::fromJson(QJsonDocument::fromJson(f.readAll()).object()).tasks[0].text, QStringLiteral("keep me"));
    }
};

QTEST_GUILESS_MAIN(TestBackup)
#include "tst_backup.moc"
