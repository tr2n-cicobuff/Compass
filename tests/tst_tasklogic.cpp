// tst_tasklogic.cpp — task logic without windows.

#include "core/TaskLogic.h"

#include <QTest>

using namespace compass;

namespace {

const QDate kToday(2026, 12, 7);
const QDateTime kNow(kToday, QTime(12, 0));

QString addTask(Data &d, const QString &text, const QDate &due = {}, const QTime &time = {})
{
    Task *t = TaskLogic::add(d, text, kNow, due);
    t->dueTime = time;
    return t->id;
}

QStringList texts(const QList<const Task *> &list)
{
    QStringList out;
    for (const Task *t : list)
        out << t->text;
    return out;
}

} // namespace

class TestTaskLogic : public QObject
{
    Q_OBJECT

private slots:
    void addPutsNewestFirstAndTrims()
    {
        Data d;
        addTask(d, QStringLiteral("first"));
        addTask(d, QStringLiteral("  second  "));
        QCOMPARE(texts(TaskLogic::openTasks(d, kToday)), (QStringList{QStringLiteral("second"), QStringLiteral("first")}));
        QCOMPARE(d.tasks.first().createdAt, kNow);
        QVERIFY(!TaskLogic::add(d, QStringLiteral("   "), kNow));   // an empty one is not added
        QCOMPARE(d.tasks.size(), 2);
    }

    void toggleDoneSetsAndClearsTime()
    {
        Data d;
        const QString id = addTask(d, QStringLiteral("a"));
        QVERIFY(TaskLogic::toggleDone(d, id, kNow));
        QVERIFY(d.tasks[0].done);
        QCOMPARE(d.tasks[0].completedAt, kNow);
        QCOMPARE(TaskLogic::doneTasks(d).size(), 1);
        QVERIFY(TaskLogic::openTasks(d, kToday).isEmpty());

        QVERIFY(TaskLogic::toggleDone(d, id, kNow));
        QVERIFY(!d.tasks[0].done);
        QVERIFY(!d.tasks[0].completedAt.isValid());
        QVERIFY(!TaskLogic::toggleDone(d, QStringLiteral("missing"), kNow));
    }

    void pinRules()
    {
        Data d;
        const QString a = addTask(d, QStringLiteral("a"));
        const QString b = addTask(d, QStringLiteral("b"));
        QVERIFY(TaskLogic::togglePin(d, a));
        QCOMPARE(d.mainTaskId, a);
        QVERIFY(TaskLogic::togglePin(d, b));     // another task takes the star
        QCOMPARE(d.mainTaskId, b);
        QVERIFY(TaskLogic::togglePin(d, b));     // again to unset
        QVERIFY(d.mainTaskId.isEmpty());

        TaskLogic::togglePin(d, a);
        TaskLogic::toggleDone(d, a, kNow);       // completing the task of the day unsets it
        QVERIFY(d.mainTaskId.isEmpty());
        QVERIFY(!TaskLogic::togglePin(d, a));    // a done task cannot be pinned

        TaskLogic::togglePin(d, b);
        TaskLogic::remove(d, b);
        QVERIFY(d.mainTaskId.isEmpty());
    }

    void snoozeAndRestore()
    {
        Data d;
        const QString id = addTask(d, QStringLiteral("later"));
        TaskLogic::togglePin(d, id);
        QVERIFY(TaskLogic::snoozeUntilTomorrow(d, id, kToday));
        QCOMPARE(d.tasks[0].snoozedUntil, kToday.addDays(1));
        QVERIFY(d.mainTaskId.isEmpty());   // a snoozed task stops being the task of the day
        QVERIFY(TaskLogic::openTasks(d, kToday).isEmpty());
        QCOMPARE(TaskLogic::snoozedTasks(d, kToday).size(), 1);

        // Tomorrow the task comes back on its own.
        QCOMPARE(TaskLogic::openTasks(d, kToday.addDays(1)).size(), 1);
        QVERIFY(TaskLogic::snoozedTasks(d, kToday.addDays(1)).isEmpty());

        QVERIFY(TaskLogic::restore(d, id));
        QCOMPARE(TaskLogic::openTasks(d, kToday).size(), 1);
    }

    void noteDateTime()
    {
        Data d;
        const QString id = addTask(d, QStringLiteral("x"));
        QVERIFY(TaskLogic::setNote(d, id, QStringLiteral("  call first ")));
        QCOMPARE(d.tasks[0].note, QStringLiteral("call first"));
        QVERIFY(TaskLogic::setDueDate(d, id, QDate(2026, 12, 20)));
        QVERIFY(TaskLogic::setDueTime(d, id, QTime(9, 5)));
        QCOMPARE(TaskLogic::tasksOn(d, QDate(2026, 12, 20)).size(), 1);
        QVERIFY(TaskLogic::setDueTime(d, id, QTime()));
        QVERIFY(!d.tasks[0].dueTime.isValid());
    }

    void expiredDoneAreRemovedAfterADay()
    {
        Data d;
        const QString old = addTask(d, QStringLiteral("old"));
        const QString fresh = addTask(d, QStringLiteral("fresh"));
        addTask(d, QStringLiteral("open"));
        TaskLogic::toggleDone(d, old, kNow.addSecs(-25 * 3600));
        TaskLogic::toggleDone(d, fresh, kNow.addSecs(-23 * 3600));

        QVERIFY(TaskLogic::hasExpiredDone(d, kNow));
        QCOMPARE(TaskLogic::removeExpiredDone(d, kNow), 1);
        QCOMPARE(texts({&d.tasks[0], &d.tasks[1]}), (QStringList{QStringLiteral("open"), QStringLiteral("fresh")}));
        QVERIFY(!TaskLogic::hasExpiredDone(d, kNow));
    }

    void countsAndCalendarDots()
    {
        Data d;
        addTask(d, QStringLiteral("a"), QDate(2026, 12, 3));
        addTask(d, QStringLiteral("b"), QDate(2026, 12, 3));
        const QString done = addTask(d, QStringLiteral("c"), QDate(2026, 12, 9));
        addTask(d, QStringLiteral("d"), QDate(2027, 1, 2));
        const QString snoozed = addTask(d, QStringLiteral("e"));
        TaskLogic::toggleDone(d, done, kNow);
        TaskLogic::snoozeUntilTomorrow(d, snoozed, kToday);

        QCOMPARE(TaskLogic::notDoneCount(d), 4);   // snoozed tasks count in the header too
        QCOMPARE(TaskLogic::datesWithOpenTasks(d, 2026, 12), QSet<QDate>{QDate(2026, 12, 3)});
        QCOMPARE(TaskLogic::datesWithOpenTasks(d, 2027, 1), QSet<QDate>{QDate(2027, 1, 2)});
        QCOMPARE(TaskLogic::tasksOn(d, QDate(2026, 12, 9)).size(), 1);   // a done task is still shown on its day
    }

    void urgentTasksForBell()
    {
        Data d;
        addTask(d, QStringLiteral("future"), kToday.addDays(1));
        addTask(d, QStringLiteral("today later"), kToday, QTime(18, 0));
        addTask(d, QStringLiteral("today passed"), kToday, QTime(11, 30));
        addTask(d, QStringLiteral("today no time"), kToday);
        addTask(d, QStringLiteral("yesterday"), kToday.addDays(-1), QTime(23, 0));
        addTask(d, QStringLiteral("no date"));
        const QString done = addTask(d, QStringLiteral("done overdue"), kToday.addDays(-3));
        TaskLogic::toggleDone(d, done, kNow);

        QCOMPARE(texts(TaskLogic::urgentTasks(d, kNow)),
                 (QStringList{QStringLiteral("yesterday"), QStringLiteral("today no time"), QStringLiteral("today passed")}));

        // At exactly 18:00 "today later" becomes urgent too.
        QCOMPARE(TaskLogic::urgentTasks(d, QDateTime(kToday, QTime(18, 0))).size(), 4);
        // After midnight "future" becomes today's untimed task.
        QCOMPARE(TaskLogic::urgentTasks(d, QDateTime(kToday.addDays(1), QTime(0, 1))).size(), 5);
    }

    void parseTime_data()
    {
        QTest::addColumn<QString>("input");
        QTest::addColumn<QTime>("expected");   // empty is invalid input
        QTest::newRow("1430") << "1430" << QTime(14, 30);
        QTest::newRow("14:30") << "14:30" << QTime(14, 30);
        QTest::newRow("930") << "930" << QTime(9, 30);
        QTest::newRow("9:05") << "9:05" << QTime(9, 5);
        QTest::newRow("0000") << "0000" << QTime(0, 0);
        QTest::newRow("2359") << "2359" << QTime(23, 59);
        QTest::newRow("2400") << "2400" << QTime();
        QTest::newRow("1260") << "1260" << QTime();
        QTest::newRow("12") << "12" << QTime();
        QTest::newRow("12345") << "12345" << QTime();
        QTest::newRow("ab:cd") << "ab:cd" << QTime();
        QTest::newRow("empty") << "" << QTime();
    }

    void parseTime()
    {
        QFETCH(QString, input);
        QFETCH(QTime, expected);
        const std::optional<QTime> t = TaskLogic::parseTime(input);
        QCOMPARE(t.has_value(), expected.isValid());
        if (t)
            QCOMPARE(*t, expected);
    }

    void autoColon()
    {
        QCOMPARE(TaskLogic::autoColon(QStringLiteral("1")), QStringLiteral("1"));
        QCOMPARE(TaskLogic::autoColon(QStringLiteral("11")), QStringLiteral("11"));
        QCOMPARE(TaskLogic::autoColon(QStringLiteral("115")), QStringLiteral("1:15"));
        QCOMPARE(TaskLogic::autoColon(QStringLiteral("1150")), QStringLiteral("11:50"));
        QCOMPARE(TaskLogic::autoColon(QStringLiteral("11:509")), QStringLiteral("11:50"));
        QCOMPARE(TaskLogic::autoColon(QStringLiteral("1a2")), QStringLiteral("12"));
    }
};

QTEST_GUILESS_MAIN(TestTaskLogic)
#include "tst_tasklogic.moc"
