// tst_legacyimport.cpp — importing a backup from the HTML version.
// The backup below is made up for the test but has exactly the structure of an export from the old Compass.

#include "core/LegacyImport.h"

#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTest>

using namespace compass;

namespace {

// A 1×1 pixel PNG image.
const char *kPng = "data:image/png;base64,"
                   "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mNk+M9QDwADhgGAWjR9awAAAABJRU5ErkJggg==";

QJsonObject legacyBackup()
{
    QJsonObject o = QJsonDocument::fromJson(R"({
        "tasks": [
            {"id": "t1", "text": "Dentist", "done": false, "createdAt": 1765000000000,
             "snoozedUntil": null, "note": "", "dueDate": "2026-12-10", "dueTime": "14:30", "subject": "Math"},
            {"id": "t2", "text": "Old", "done": true, "createdAt": 1765000000000, "completedAt": 1765000100000,
             "snoozedUntil": "2026-12-07", "note": "n"}
        ],
        "mainTaskId": "t1",
        "checkins": [{"id": "c1", "mood": "tired", "energy": 2, "sleep": "4-6", "note": "",
                      "createdAt": 1765000200000, "day": "2026-12-06"}],
        "meds": [{"id": "m1", "name": "something", "timeOfDay": "day"}],
        "medLog": [{"id": "l1", "medId": "m1", "day": "2026-12-06", "takenAt": 1765000300000, "amount": 1}],
        "journal": [{"id": "j1", "title": "", "text": "hello", "createdAt": 1765000400000}],
        "projects": {"postmark": "letters", "notes": ""},
        "games": [{"id": "g1", "title": "Celeste", "genre": "", "score": 9, "liked": "", "disliked": "",
                   "review": "", "image": null, "createdAt": 1765000500000}],
        "media": [{"id": "md1", "title": "Arrival", "type": "movie", "score": 8, "image": "IMG",
                   "createdAt": 1765000600000}],
        "mediaWishlist": [{"id": "w1", "title": "Dune", "type": "book", "createdAt": 1765000700000}],
        "currentGames": [{"id": "cg1", "title": "Hollow Knight", "createdAt": 1765000800000}],
        "currentMedia": [],
        "customSections": [
            {"id": "s1", "name": "Workouts", "icon": "▤", "kind": "list",
             "fields": [{"id": "f1", "label": "Exercise", "type": "text"}, {"id": "f2", "label": "Reps", "type": "number"}],
             "entries": [{"id": "e1", "createdAt": 1765000900000, "values": {"f1": "Squats", "f2": 20}}]},
            {"id": "s2", "name": "Habit", "icon": "▦", "kind": "calendar", "color": "#D97A9A",
             "marks": {"2026-12-01": true, "2026-12-02": false, "2026-12-03": true}}
        ],
        "settings": {"accent": "pink", "wolfColor": "white", "catColor": "ginger", "owlColor": "brown",
                     "mascotType": "cat", "bgTone": "plum", "background": "IMG", "hiddenSections": ["games"],
                     "notificationsEnabled": true, "showMeds": true}
    })").object();

    // Substitute real images for "IMG" (awkward to write inside R"()").
    QJsonArray media = o.value(QLatin1String("media")).toArray();
    QJsonObject m = media[0].toObject();
    m.insert(QStringLiteral("image"), QString::fromLatin1(kPng));
    media[0] = m;
    o.insert(QStringLiteral("media"), media);
    QJsonObject s = o.value(QLatin1String("settings")).toObject();
    s.insert(QStringLiteral("background"), QString::fromLatin1(kPng).replace(QLatin1String("png"), QLatin1String("jpeg"), Qt::CaseSensitive));
    o.insert(QStringLiteral("settings"), s);
    return o;
}

} // namespace

class TestLegacyImport : public QObject
{
    Q_OBJECT

private slots:
    void detectsLegacy()
    {
        QVERIFY(LegacyImport::looksLikeLegacy(legacyBackup()));
        QVERIFY(!LegacyImport::looksLikeLegacy(Data().toJson()));   // our own file format
        QVERIFY(!LegacyImport::looksLikeLegacy(QJsonObject{{QStringLiteral("foo"), 1}}));
    }

    void importsEverything()
    {
        QTemporaryDir dir;
        const QString images = dir.path() + QStringLiteral("/images");
        const LegacyImport::Result r = LegacyImport::fromHtmlBackup(legacyBackup(), images);
        const Data &d = r.data;

        // Tasks
        QCOMPARE(d.tasks.size(), 2);
        QCOMPARE(d.tasks[0].dueDate, QDate(2026, 12, 10));
        QCOMPARE(d.tasks[0].dueTime, QTime(14, 30));
        QVERIFY(!d.tasks[0].snoozedUntil.isValid());
        QCOMPARE(d.tasks[1].snoozedUntil, QDate(2026, 12, 7));
        QVERIFY(d.tasks[1].done);
        QCOMPARE(d.tasks[1].completedAt.toMSecsSinceEpoch(), qint64(1765000100000));
        QCOMPARE(d.mainTaskId, QStringLiteral("t1"));

        // Check-ins and journal
        QCOMPARE(d.checkins.size(), 1);
        QCOMPARE(d.checkins[0].energy, 2);
        QCOMPARE(d.checkins[0].day, QDate(2026, 12, 6));
        QCOMPARE(d.journal[0].text, QStringLiteral("hello"));

        // Old project format (object) converted to a list
        QCOMPARE(d.projects.size(), 2);
        QStringList names{d.projects[0].name, d.projects[1].name};
        names.sort();
        QCOMPARE(names, (QStringList{QStringLiteral("Notes"), QStringLiteral("Postmark")}));

        // Reviews and lists
        QCOMPARE(d.games[0].score, 9);
        QVERIFY(d.games[0].image.isEmpty());
        QCOMPARE(d.media[0].type, QStringLiteral("movie"));
        QCOMPARE(d.mediaWishlist[0].title, QStringLiteral("Dune"));
        QCOMPARE(d.currentGames[0].title, QStringLiteral("Hollow Knight"));

        // Custom sections
        QCOMPARE(d.customSections.size(), 2);
        QCOMPARE(d.customSections[0].entries[0].values.value(QLatin1String("f2")).toInt(), 20);
        QCOMPARE(d.customSections[1].kind, CustomSection::Kind::Calendar);
        QCOMPARE(d.customSections[1].marks.size(), 2);   // a false mark does not count
        QCOMPARE(d.customSections[1].color, QColor(0xD9, 0x7A, 0x9A));

        // Settings
        QCOMPARE(d.settings.accent, QStringLiteral("pink"));
        QCOMPARE(d.settings.mascotType, QStringLiteral("cat"));
        QCOMPARE(d.settings.hiddenSections, QStringList{QStringLiteral("games")});
        QVERIFY(d.settings.notificationsEnabled);

        // Removed fields did not make it into the new format
        const QByteArray json = QJsonDocument(d.toJson()).toJson();
        QVERIFY(!json.contains("meds"));
        QVERIFY(!json.contains("medLog"));
        QVERIFY(!json.contains("subject"));
        QVERIFY(!json.contains("showMeds"));
        QVERIFY(!json.contains("data:image"));

        // Images were saved as files and can be opened
        QCOMPARE(r.imagesSaved, 2);
        QVERIFY(r.warnings.isEmpty());
        QVERIFY(d.media[0].image.endsWith(QLatin1String(".png")));
        QVERIFY(d.settings.background.endsWith(QLatin1String(".jpg")));
        QImage img(images + QLatin1Char('/') + d.media[0].image);
        QCOMPARE(img.size(), QSize(1, 1));
        QVERIFY(QFile::exists(images + QLatin1Char('/') + d.settings.background));
    }

    void badImageGivesWarning()
    {
        QTemporaryDir dir;
        QJsonObject o = legacyBackup();
        QJsonArray games = o.value(QLatin1String("games")).toArray();
        QJsonObject g = games[0].toObject();
        g.insert(QStringLiteral("image"), QStringLiteral("not a data url"));
        games[0] = g;
        o.insert(QStringLiteral("games"), games);

        const LegacyImport::Result r = LegacyImport::fromHtmlBackup(o, dir.path());
        QVERIFY(r.data.games[0].image.isEmpty());
        QCOMPARE(r.warnings.size(), 1);
    }
};

QTEST_GUILESS_MAIN(TestLegacyImport)
#include "tst_legacyimport.moc"
