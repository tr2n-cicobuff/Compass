// tst_moodstats.cpp — check-ins and statistics without windows.

#include "core/MoodStats.h"

#include <QTest>

#include <numeric>

using namespace compass;

namespace {

const QDate kToday(2026, 12, 7);
const QDateTime kNow(kToday, QTime(20, 0));

void addAt(Data &d, const QString &mood, int energy, const QDateTime &when)
{
    MoodStats::add(d, mood, energy, {}, {}, when);
}

} // namespace

class TestMoodStats : public QObject
{
    Q_OBJECT

private slots:
    void moodTable()
    {
        QCOMPARE(MoodStats::kMoods.size(), std::size_t(8));
        QVERIFY(MoodStats::find(QStringLiteral("calm")));
        QVERIFY(!MoodStats::find(QStringLiteral("dragon")));
        QCOMPARE(MoodStats::color(QStringLiteral("clear")), QColor(0xA6, 0xD9, 0x3C));
    }

    void addClampsAndTrims()
    {
        Data d;
        Checkin &c = MoodStats::add(d, QStringLiteral("tired"), 9, QStringLiteral("4-6"), QStringLiteral("  slept badly "), kNow);
        QCOMPARE(c.energy, 5);
        QCOMPARE(c.note, QStringLiteral("slept badly"));
        QCOMPARE(c.day, kToday);
        QCOMPARE(c.sleep, QStringLiteral("4-6"));
        QVERIFY(!c.id.isEmpty());
    }

    void todayAndLatest()
    {
        Data d;
        QVERIFY(!MoodStats::latestMoodToday(d, kToday));
        addAt(d, QStringLiteral("calm"), 3, kNow.addDays(-1));
        addAt(d, QStringLiteral("tired"), 2, kNow.addSecs(-3600));
        addAt(d, QStringLiteral("clear"), 4, kNow);
        QCOMPARE(MoodStats::onDay(d, kToday).size(), 2);
        QCOMPARE(*MoodStats::latestMoodToday(d, kToday), QStringLiteral("clear"));
        QCOMPARE(*MoodStats::latestMoodToday(d, kToday.addDays(-1)), QStringLiteral("calm"));
    }

    void frequencyCounts()
    {
        Data d;
        addAt(d, QStringLiteral("calm"), 3, kNow);
        addAt(d, QStringLiteral("calm"), 3, kNow);
        addAt(d, QStringLiteral("heavy"), 1, kNow);
        addAt(d, QStringLiteral("unknown"), 1, kNow);   // unknown is not counted
        const auto f = MoodStats::frequency(d);
        QCOMPARE(f[1], 2);   // calm is second in the table
        QCOMPARE(f[7], 1);   // heavy is last
        QCOMPARE(std::accumulate(f.begin(), f.end(), 0), 3);
    }

    void historyGroupsByDayNewestFirst()
    {
        Data d;
        addAt(d, QStringLiteral("calm"), 3, QDateTime(kToday.addDays(-2), QTime(9, 0)));
        addAt(d, QStringLiteral("warm"), 3, QDateTime(kToday, QTime(8, 0)));
        addAt(d, QStringLiteral("clear"), 3, QDateTime(kToday, QTime(18, 0)));
        const QList<MoodStats::DayGroup> h = MoodStats::history(d);
        QCOMPARE(h.size(), 2);
        QCOMPARE(h[0].day, kToday);
        QCOMPARE(h[0].checkins.size(), 2);
        QCOMPARE(h[0].checkins[0]->mood, QStringLiteral("clear"));   // within a day, newest first too
        QCOMPARE(h[1].day, kToday.addDays(-2));
    }

    void weekCompare()
    {
        Data d;
        MoodStats::WeekCompare w = MoodStats::compareWeeks(d, kNow);
        QCOMPARE(w.thisCount, 0);
        QVERIFY(!w.thisAvgEnergy);
        QVERIFY(w.summary.contains(QLatin1String("no check-ins")));

        // This week: today and 6 days ago (still this week). Last week: 7 and 13 days ago.
        addAt(d, QStringLiteral("calm"), 4, kNow);
        addAt(d, QStringLiteral("clear"), 2, QDateTime(kToday.addDays(-6), QTime(0, 1)));
        w = MoodStats::compareWeeks(d, kNow);
        QCOMPARE(w.thisCount, 2);
        QCOMPARE(*w.thisAvgEnergy, 3.0);
        QVERIFY(w.summary.contains(QLatin1String("no data for last week")));

        addAt(d, QStringLiteral("heavy"), 1, QDateTime(kToday.addDays(-7), QTime(12, 0)));
        addAt(d, QStringLiteral("wired"), 2, QDateTime(kToday.addDays(-13), QTime(12, 0)));
        addAt(d, QStringLiteral("calm"), 5, QDateTime(kToday.addDays(-14), QTime(12, 0)));   // no longer counted
        w = MoodStats::compareWeeks(d, kNow);
        QCOMPARE(w.lastCount, 2);
        QCOMPARE(*w.lastAvgEnergy, 1.5);
        QVERIFY(w.summary.contains(QLatin1String("steadier")));   // fewer heavy days this week

        addAt(d, QStringLiteral("heavy"), 1, kNow);
        addAt(d, QStringLiteral("restless"), 1, kNow);
        addAt(d, QStringLiteral("wired"), 1, kNow);
        QVERIFY(MoodStats::compareWeeks(d, kNow).summary.contains(QLatin1String("harder")));
    }

    void twoWeekWindow()
    {
        Data d;
        addAt(d, QStringLiteral("calm"), 3, kNow.addDays(-14));
        addAt(d, QStringLiteral("calm"), 3, kNow.addDays(-13));
        addAt(d, QStringLiteral("calm"), 3, kNow);
        QVERIFY(MoodStats::hasOld(d, kNow));
        QCOMPARE(MoodStats::removeOld(d, kNow), 1);
        QCOMPARE(d.checkins.size(), 2);
        QVERIFY(!MoodStats::hasOld(d, kNow));
    }
};

QTEST_GUILESS_MAIN(TestMoodStats)
#include "tst_moodstats.moc"
