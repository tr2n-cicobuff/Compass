// tst_storage.cpp — saving and loading data.json.
// Each test works in a temporary folder; real data is never touched.

#include "core/AppData.h"
#include "core/Storage.h"

#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTest>

using namespace compass;

class TestStorage : public QObject
{
    Q_OBJECT

private:
    // Data with every field the format supports filled in.
    static Data sampleData()
    {
        Data d;
        Task t;
        t.id = newId();
        t.text = QStringLiteral("Write report");
        t.note = QStringLiteral("before Friday");
        t.createdAt = QDateTime::fromMSecsSinceEpoch(1765000000000);
        t.dueDate = QDate(2026, 12, 10);
        t.dueTime = QTime(14, 30);
        t.snoozedUntil = QDate(2026, 12, 8);
        d.tasks << t;
        d.mainTaskId = t.id;

        Task done;
        done.id = newId();
        done.text = QStringLiteral("Buy milk");
        done.done = true;
        done.createdAt = QDateTime::fromMSecsSinceEpoch(1765000001000);
        done.completedAt = QDateTime::fromMSecsSinceEpoch(1765000002000);
        d.tasks << done;

        Checkin c;
        c.id = newId();
        c.mood = QStringLiteral("calm");
        c.energy = 4;
        c.sleep = QStringLiteral("6-8");
        c.note = QStringLiteral("good morning");
        c.createdAt = QDateTime::fromMSecsSinceEpoch(1765000003000);
        c.day = QDate(2026, 12, 6);
        d.checkins << c;

        d.journal << JournalEntry{newId(), QStringLiteral("Day one"), QStringLiteral("Text"),
                                  QDateTime::fromMSecsSinceEpoch(1765000004000)};
        d.projects << Project{newId(), QStringLiteral("Compass"), QStringLiteral("stage 1")};

        Review r;
        r.id = newId();
        r.title = QStringLiteral("Arrival");
        r.type = QStringLiteral("movie");
        r.score = 8;
        r.liked = QStringLiteral("sound");
        r.image = QStringLiteral("cover.jpg");
        r.createdAt = QDateTime::fromMSecsSinceEpoch(1765000005000);
        d.media << r;
        d.mediaWishlist << ListItem{newId(), QStringLiteral("Dune"), QStringLiteral("book"),
                                    QDateTime::fromMSecsSinceEpoch(1765000006000)};

        CustomSection list;
        list.id = newId();
        list.name = QStringLiteral("Workouts");
        list.icon = QStringLiteral("▤");
        list.fields << Field{QStringLiteral("f1"), QStringLiteral("Exercise"), FieldType::Text}
                    << Field{QStringLiteral("f2"), QStringLiteral("Reps"), FieldType::Number}
                    << Field{QStringLiteral("f3"), QStringLiteral("Done"), FieldType::Check};
        list.entries << Entry{newId(), QDateTime::fromMSecsSinceEpoch(1765000007000),
                              QJsonObject{{QStringLiteral("f1"), QStringLiteral("Squats")},
                                          {QStringLiteral("f2"), 20},
                                          {QStringLiteral("f3"), true}}};
        d.customSections << list;

        CustomSection cal;
        cal.id = newId();
        cal.name = QStringLiteral("Habit");
        cal.icon = QStringLiteral("▦");
        cal.kind = CustomSection::Kind::Calendar;
        cal.color = QColor(QStringLiteral("#d97a9a"));
        cal.marks << QDate(2026, 12, 1) << QDate(2026, 12, 3);
        d.customSections << cal;

        d.home << HomeWidget{QStringLiteral("tasks"), QString()};
        d.settings.accent = QStringLiteral("blue");
        d.settings.mascotType = QStringLiteral("owl");
        d.settings.hiddenSections << QStringLiteral("games");
        d.settings.notificationsEnabled = true;
        return d;
    }

    // Compare via JSON: identical JSON means identical data.
    static QByteArray asJson(const Data &d)
    {
        return QJsonDocument(d.toJson()).toJson(QJsonDocument::Compact);
    }

private slots:
    void freshStart()
    {
        QTemporaryDir dir;
        AppData app;
        Storage storage(&app, dir.path());

        QCOMPARE(storage.load(), Storage::LoadResult::Fresh);
        QVERIFY(app.data().tasks.isEmpty());
        QCOMPARE(app.data().settings.accent, QStringLiteral("green"));
        QVERIFY(!storage.hasPendingChanges());   // loading by itself does not require a save
        QVERIFY(!QFile::exists(storage.dataFile()));

        QVERIFY(storage.saveNow());
        QVERIFY(QFile::exists(storage.dataFile()));
    }

    void roundTrip()
    {
        QTemporaryDir dir;
        const Data original = sampleData();
        {
            AppData app;
            Storage storage(&app, dir.path());
            app.replaceAll(original);
            QVERIFY(storage.saveNow());
        }

        AppData app;
        Storage storage(&app, dir.path());
        QCOMPARE(storage.load(), Storage::LoadResult::Loaded);
        QCOMPARE(asJson(app.data()), asJson(original));

        const Data &d = app.data();
        QCOMPARE(d.tasks.size(), 2);
        QCOMPARE(d.tasks[0].dueTime, QTime(14, 30));
        QCOMPARE(d.tasks[0].dueDate, QDate(2026, 12, 10));
        QCOMPARE(d.mainTaskId, d.tasks[0].id);
        QCOMPARE(d.customSections[1].marks.size(), 2);
        QVERIFY(d.customSections[1].marks.contains(QDate(2026, 12, 3)));
        QCOMPARE(d.customSections[0].fields[1].type, FieldType::Number);
        QCOMPARE(d.settings.mascotType, QStringLiteral("owl"));
    }

    void debouncedSave()
    {
        QTemporaryDir dir;
        AppData app;
        Storage storage(&app, dir.path());
        storage.load();
        storage.setDelay(50);

        // Three changes in a row must result in a single write after the delay.
        for (int i = 0; i < 3; ++i) {
            app.modify(AppData::Tasks, [i](Data &d) {
                Task t;
                t.id = newId();
                t.text = QStringLiteral("task %1").arg(i);
                d.tasks << t;
            });
        }
        QVERIFY(storage.hasPendingChanges());
        QVERIFY(!QFile::exists(storage.dataFile()));   // not written yet
        QTRY_VERIFY_WITH_TIMEOUT(!storage.hasPendingChanges(), 2000);
        QVERIFY(QFile::exists(storage.dataFile()));

        AppData reloaded;
        Storage second(&reloaded, dir.path());
        second.load();
        QCOMPARE(reloaded.data().tasks.size(), 3);
    }

    void flushOnExit()
    {
        QTemporaryDir dir;
        AppData app;
        Storage storage(&app, dir.path());
        storage.load();
        storage.setDelay(60000);   // the timer won't fire in time — flush() must save
        app.modify(AppData::Journal, [](Data &d) { d.journal << JournalEntry{newId(), {}, QStringLiteral("x"), {}}; });
        QVERIFY(storage.flush());
        QVERIFY(!storage.hasPendingChanges());
        QVERIFY(QFile::exists(storage.dataFile()));
    }

    void brokenFileIsKept()
    {
        QTemporaryDir dir;
        {
            QFile f(dir.path() + QStringLiteral("/data.json"));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("{ this is not json");
        }
        AppData app;
        Storage storage(&app, dir.path());
        QCOMPARE(storage.load(), Storage::LoadResult::Recovered);
        QVERIFY(app.data().tasks.isEmpty());
        QVERIFY(!QFile::exists(storage.dataFile()));
        QVERIFY(QFile::exists(storage.brokenFile()));   // the corrupted file was moved aside, not deleted
    }

    void invalidValuesAreClamped()
    {
        const QJsonObject o = QJsonDocument::fromJson(R"({
            "tasks": [{"text": "no id"}],
            "mainTaskId": "missing",
            "checkins": [{"mood": "calm", "energy": 99}],
            "games": [{"title": "x", "score": -5}],
            "settings": {"mascotType": "dragon"}
        })").object();
        const Data d = Data::fromJson(o);
        QVERIFY(!d.tasks[0].id.isEmpty());          // id assigned automatically
        QVERIFY(d.mainTaskId.isEmpty());            // no task with that id — reset
        QCOMPARE(d.checkins[0].energy, 5);
        QCOMPARE(d.games[0].score, 0);
        QCOMPARE(d.settings.mascotType, QStringLiteral("wolf"));
    }
};

QTEST_GUILESS_MAIN(TestStorage)
#include "tst_storage.moc"
