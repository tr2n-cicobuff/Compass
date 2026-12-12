// tst_homelogic.cpp — home layout, schedule and checklist without windows.

#include "core/HomeLogic.h"
#include "core/SectionLogic.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

using namespace compass;
namespace H = HomeLogic;

namespace {

HomeWidget w(const char *type, const QString &param = {})
{
    return {QLatin1String(type), param};
}

QStringList types(const QList<HomeWidget> &list)
{
    QStringList out;
    for (const HomeWidget &x : list)
        out << x.type;
    return out;
}

} // namespace

class TestHomeLogic : public QObject
{
    Q_OBJECT

private slots:
    void defaultAndEmptyLayout()
    {
        Data d;
        QCOMPARE(types(H::layout(d)), (QStringList{"taskOfDay", "checkin", "tasks"}));

        // An old file without "home" gets the default home page; an empty "home" stays empty.
        QJsonObject json = d.toJson();
        json.remove(QStringLiteral("home"));
        QCOMPARE(Data::fromJson(json).home, Data::defaultHome());
        d.home.clear();
        QVERIFY(Data::fromJson(d.toJson()).home.isEmpty());
    }

    void addMoveRemove()
    {
        Data d;
        QVERIFY(H::addWidget(d, w(H::kChecklist)));
        QVERIFY(!H::addWidget(d, w(H::kChecklist)));          // not a second time
        QVERIFY(!H::addWidget(d, w("unknown")));
        QVERIFY(!H::addWidget(d, w(H::kSection, QStringLiteral("no-such-section"))));

        QVERIFY(H::moveWidget(d, 3, -1));                      // checklist up
        QCOMPARE(types(H::layout(d)), (QStringList{"taskOfDay", "checkin", "checklist", "tasks"}));
        QVERIFY(!H::moveWidget(d, 0, -1));                     // nothing above the first
        QVERIFY(!H::moveWidget(d, 3, +1));
        QVERIFY(H::removeWidget(d, 0));
        QCOMPARE(types(H::layout(d)), (QStringList{"checkin", "checklist", "tasks"}));
    }

    void availableListsWhatIsMissing()
    {
        Data d;
        const QString id = SectionLogic::createList(d, QStringLiteral("Books"), {Field{{}, QStringLiteral("t"), FieldType::Text}})->id;
        QList<HomeWidget> av = H::available(d);
        QCOMPARE(types(av), (QStringList{"schedule", "checklist", "miniCalendar", "section"}));
        QCOMPARE(av.last().param, id);
        QCOMPARE(H::label(d, av.last()), QStringLiteral("Books"));
        QCOMPARE(H::label(d, w(H::kChecklist)), QStringLiteral("daily checklist"));
        H::addWidget(d, av.last());
        QCOMPARE(types(H::available(d)), (QStringList{"schedule", "checklist", "miniCalendar"}));
    }

    void unknownWidgetsAreSkippedAndCleaned()
    {
        Data d;
        d.home = {w("old-widget"), w(H::kTasks), w(H::kSection, QStringLiteral("gone")), w(H::kTasks)};
        QCOMPARE(types(H::layout(d)), QStringList{QStringLiteral("tasks")});
        // The editor index is the layout() index: remove "tasks" at index 0.
        QVERIFY(H::removeWidget(d, 0));
        QVERIFY(d.home.isEmpty());
    }

    // Stage 7: a new widget goes to the column with fewer widgets (on a tie, the left one).
    void addWidgetBalancesColumns()
    {
        Data d;
        d.home.clear();   // empty home
        QVERIFY(H::addWidget(d, w(H::kTasks)));
        QVERIFY(H::addWidget(d, w(H::kCheckin)));
        QVERIFY(H::addWidget(d, w(H::kSchedule)));
        QCOMPARE(d.home.at(0).column, 0);
        QCOMPARE(d.home.at(1).column, 1);
        QCOMPARE(d.home.at(2).column, 0);
    }

    void setColumn()
    {
        Data d;
        const int last = d.home.size() - 1;
        const int before = d.home.at(last).column;
        QVERIFY(H::setColumn(d, last, 1 - before));
        QCOMPARE(d.home.at(last).column, 1 - before);
        QVERIFY(!H::setColumn(d, last, 1 - before));   // already there
        QVERIFY(!H::setColumn(d, last, 2));            // no such column
        QVERIFY(!H::setColumn(d, -1, 0));
        QVERIFY(!H::setColumn(d, d.home.size(), 0));
        // The top-to-bottom order doesn't change.
        QCOMPARE(types(d.home), types(H::layout(d)));
    }

    // The column is written to JSON only when it is the right one, so old files don't change.
    void columnInJson()
    {
        Data d;
        d.home[0].column = 1;
        d.home[1].column = 0;
        const QJsonObject json = d.toJson();
        const QJsonArray arr = json.value(QLatin1String("home")).toArray();
        QCOMPARE(arr.at(0).toObject().value(QLatin1String("column")).toInt(), 1);
        QVERIFY(!arr.at(1).toObject().contains(QLatin1String("column")));

        QJsonObject broken = json;
        QJsonArray a2 = arr;
        QJsonObject first = a2.at(0).toObject();
        first.insert(QLatin1String("column"), 7);   // garbage reads as left
        a2.replace(0, first);
        broken.insert(QLatin1String("home"), a2);
        QCOMPARE(Data::fromJson(broken).home.at(0).column, 0);
        QCOMPARE(Data::fromJson(json).home.at(0).column, 1);
    }

    void schedule()
    {
        Data d;
        QVERIFY(!H::addScheduleItem(d, 8, QTime(9, 0), QStringLiteral("x")));
        QVERIFY(!H::addScheduleItem(d, 1, QTime(9, 0), QStringLiteral(" ")));
        H::addScheduleItem(d, 1, QTime(14, 30), QStringLiteral("piano"));
        H::addScheduleItem(d, 1, QTime(), QStringLiteral("call mom"));
        H::addScheduleItem(d, 1, QTime(9, 0), QStringLiteral("English"));
        const QString other = H::addScheduleItem(d, 3, QTime(10, 0), QStringLiteral("gym"))->id;
        QStringList titles;
        for (const ScheduleItem *i : H::scheduleFor(d, 1))
            titles << i->title;
        QCOMPARE(titles, (QStringList{"English", "piano", "call mom"}));   // by time, untimed last
        QCOMPARE(H::scheduleFor(d, 3).size(), 1);
        QVERIFY(H::scheduleFor(d, 7).isEmpty());
        QVERIFY(H::removeScheduleItem(d, other));
        QVERIFY(H::scheduleFor(d, 3).isEmpty());

        const Data back = Data::fromJson(d.toJson());
        QCOMPARE(back.schedule.size(), 3);
        QCOMPARE(back.schedule[0].time, QTime(14, 30));
    }

    void checklistResetsEveryDay()
    {
        Data d;
        const QDate today(2026, 12, 11);
        const QString a = H::addChecklistItem(d, QStringLiteral("vitamins"))->id;
        H::addChecklistItem(d, QStringLiteral("water plants"));
        QVERIFY(H::toggleChecklistItem(d, a, today));
        QVERIFY(H::isDone(d.checklist[0], today));
        QCOMPARE(H::doneCount(d, today), 1);

        // Tomorrow there is no checkmark, with no timers or resets.
        QVERIFY(!H::isDone(d.checklist[0], today.addDays(1)));
        QCOMPARE(H::doneCount(d, today.addDays(1)), 0);

        H::toggleChecklistItem(d, a, today);                     // uncheck today
        QCOMPARE(H::doneCount(d, today), 0);
        QVERIFY(H::removeChecklistItem(d, a));
        QCOMPARE(d.checklist.size(), 1);
        QVERIFY(!H::addChecklistItem(d, QStringLiteral("  ")));
    }
};

QTEST_APPLESS_MAIN(TestHomeLogic)
#include "tst_homelogic.moc"
