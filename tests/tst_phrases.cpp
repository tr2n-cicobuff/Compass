// tst_phrases.cpp — picking mascot phrases.

#include "core/Phrases.h"

#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTest>

using namespace compass;

namespace {

Phrases sample()
{
    return Phrases::fromJson(QJsonDocument::fromJson(R"({
        "greeting": "hello there",
        "moods": {"calm": ["calm 1", "calm 2"], "tired": []},
        "idle": ["idle 1"],
        "species": {"wolf": ["wolf 1"], "owl": ["owl 1"]},
        "owlFacts": ["fact 1"]
    })").object());
}

} // namespace

class TestPhrases : public QObject
{
    Q_OBJECT

private slots:
    void moodLinesForKnownMood()
    {
        const Phrases p = sample();
        QRandomGenerator rng(1);
        for (int i = 0; i < 50; ++i)
            QVERIFY(p.pick(QStringLiteral("calm"), QStringLiteral("wolf"), rng).startsWith(QLatin1String("calm")));
    }

    void idleMixesSpecies()
    {
        const Phrases p = sample();
        QRandomGenerator rng(2);
        QSet<QString> seen;
        for (int i = 0; i < 100; ++i)
            seen << p.pick(QString(), QStringLiteral("wolf"), rng);
        QCOMPARE(seen, (QSet<QString>{QStringLiteral("idle 1"), QStringLiteral("wolf 1")}));

        // An empty mood list (tired) also gives a regular phrase, not an empty string.
        QVERIFY(!p.pick(QStringLiteral("tired"), QStringLiteral("cat"), rng).isEmpty());
    }

    void owlSometimesSharesFacts()
    {
        const Phrases p = sample();
        QRandomGenerator rng(3);
        int facts = 0;
        for (int i = 0; i < 1000; ++i)
            facts += p.pick(QStringLiteral("calm"), QStringLiteral("owl"), rng) == QLatin1String("fact 1");
        QVERIFY2(facts > 60 && facts < 200, qPrintable(QString::number(facts)));   // about 12%

        // Other animals don't share facts.
        for (int i = 0; i < 200; ++i)
            QVERIFY(p.pick(QStringLiteral("calm"), QStringLiteral("cat"), rng) != QLatin1String("fact 1"));
    }

    void greetingAndFallbacks()
    {
        QCOMPARE(sample().greeting(), QStringLiteral("hello there"));
        const Phrases empty = Phrases::fromJson({});
        QVERIFY(empty.isEmpty());
        QRandomGenerator rng(4);
        QCOMPARE(empty.pick(QString(), QStringLiteral("wolf"), rng), QStringLiteral("hi!"));
        QCOMPARE(empty.greeting(), QStringLiteral("what's the plan for today?"));
        QVERIFY(Phrases::load(QStringLiteral("/no/such/file.json")).isEmpty());
    }

    void loadsFromFile()
    {
        QTemporaryDir dir;
        QFile f(dir.path() + QStringLiteral("/phrases.json"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"({"idle": ["from file"]})");
        f.close();
        QRandomGenerator rng(5);
        QCOMPARE(Phrases::load(f.fileName()).pick(QString(), QStringLiteral("cat"), rng), QStringLiteral("from file"));
    }

    void bundledFileIsValid()
    {
        // The built-in file must load and contain all 8 moods.
        const Phrases p = Phrases::load(QStringLiteral(COMPASS_SOURCE_DIR "/resources/phrases.json"));
        QVERIFY(!p.isEmpty());
        for (const char *mood : {"clear", "calm", "warm", "tired", "hazy", "restless", "wired", "heavy"})
            QVERIFY2(p.hasMood(QLatin1String(mood)), mood);
    }
};

QTEST_GUILESS_MAIN(TestPhrases)
#include "tst_phrases.moc"
