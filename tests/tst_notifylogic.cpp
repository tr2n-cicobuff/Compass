// tst_notifylogic.cpp — deadline reminders without windows and without waiting.

#include "core/NotifyLogic.h"
#include "core/TaskLogic.h"

#include <QTest>

using namespace compass;

namespace {

const QDate kDay(2026, 12, 12);

QDateTime at(int h, int m, int s = 0, int dayOffset = 0)
{
    return QDateTime(kDay.addDays(dayOffset), QTime(h, m, s));
}

Data withTask(const QTime &due, const QDate &date = kDay)
{
    Data d;
    Task *t = TaskLogic::add(d, QStringLiteral("dentist"), at(8, 0));
    t->dueDate = date;
    t->dueTime = due;
    return d;
}

QList<int> minutes(const QList<NotifyLogic::Reminder> &list)
{
    QList<int> out;
    for (const auto &r : list)
        out << r.minutesBefore;
    return out;
}

} // namespace

class TestNotifyLogic : public QObject
{
    Q_OBJECT

private slots:
    void eachThresholdOnce()
    {
        const Data d = withTask(QTime(15, 0));
        // Checks every 15 seconds from 13:59:50 to 15:00:10: four reminders, each exactly once.
        QList<int> got;
        for (QDateTime t = at(13, 59, 50); t < at(15, 0, 10); t = t.addSecs(15))
            got += minutes(NotifyLogic::due(d, t, t.addSecs(15)));
        QCOMPARE(got, (QList<int>{60, 30, 5, 0}));
    }

    void textsAndIds()
    {
        const Data d = withTask(QTime(15, 0));
        QList<NotifyLogic::Reminder> r = NotifyLogic::due(d, at(13, 59, 55), at(14, 0, 5));
        QCOMPARE(r.size(), 1);
        QCOMPARE(r[0].title, QStringLiteral("Compass: in 1 hour"));
        QCOMPARE(r[0].body, QStringLiteral("dentist"));
        QCOMPARE(r[0].taskId, d.tasks[0].id);
        QCOMPARE(NotifyLogic::due(d, at(14, 29, 55), at(14, 30, 5))[0].title, QStringLiteral("Compass: in 30 minutes"));
        QCOMPARE(NotifyLogic::due(d, at(14, 59, 55), at(15, 0, 5))[0].title, QStringLiteral("Compass: deadline now"));
    }

    void startupDoesNotFloodOldDeadlines()
    {
        // The app started at 16:00: from == to, nothing is sent.
        const Data d = withTask(QTime(15, 0));
        QVERIFY(NotifyLogic::due(d, at(16, 0), at(16, 0)).isEmpty());
        QVERIFY(NotifyLogic::due(d, at(16, 0), at(16, 0, 15)).isEmpty());
    }

    void afterSleepOnlyTheClosestFreshThreshold()
    {
        const Data d = withTask(QTime(15, 0));
        // The computer slept from 13:00 to 14:50: "1 hour" and "30 minutes" were missed by more than 10 minutes,
        // too late to remind, so nothing is sent.
        QVERIFY(NotifyLogic::due(d, at(13, 0), at(14, 50)).isEmpty());
        // Woke at 14:58 after sleeping since 14:20: missed "30 minutes" (long ago) and "5 minutes" (recent),
        // so one reminder arrives: "5 minutes".
        QCOMPARE(minutes(NotifyLogic::due(d, at(14, 20), at(14, 58))), QList<int>{5});
    }

    void skippedTasks()
    {
        Data d = withTask(QTime(15, 0));
        d.tasks[0].done = true;
        QVERIFY(NotifyLogic::due(d, at(13, 59, 55), at(14, 0, 5)).isEmpty());   // done

        d = withTask(QTime());                                                    // no time
        QVERIFY(NotifyLogic::due(d, at(0, 0), at(23, 59)).isEmpty());

        d = withTask(QTime(15, 0));
        d.tasks[0].snoozedUntil = kDay.addDays(1);                                   // snoozed until tomorrow
        QVERIFY(NotifyLogic::due(d, at(13, 59, 55), at(14, 0, 5)).isEmpty());
    }

    void acrossMidnight()
    {
        // Deadline tomorrow at 00:20: "1 hour before" is today at 23:20.
        const Data d = withTask(QTime(0, 20), kDay.addDays(1));
        QCOMPARE(minutes(NotifyLogic::due(d, at(23, 19, 55), at(23, 20, 5))), QList<int>{60});
        QCOMPARE(minutes(NotifyLogic::due(d, at(0, 14, 55, 1), at(0, 15, 5, 1))), QList<int>{5});
    }
};

QTEST_APPLESS_MAIN(TestNotifyLogic)
#include "tst_notifylogic.moc"
