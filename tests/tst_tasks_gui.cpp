// tst_tasks_gui.cpp — GUI tests for tasks, the calendar and the bell.
//
// They repeat the manual check: type a task, click the checkbox, ★, →, enter a time,
// move it to another day, open the bell. After each action we check
// both the data (AppData) and what is on screen.

#include "core/AppData.h"
#include "core/Storage.h"
#include "core/TaskLogic.h"
#include "ui/Header.h"
#include "ui/MainWindow.h"
#include "ui/Sidebar.h"
#include "ui/Theme.h"
#include "ui/pages/CalendarPage.h"
#include "ui/pages/HomePage.h"
#include "ui/pages/TasksPage.h"
#include "ui/widgets/DatePickerPopup.h"
#include "ui/widgets/Kit.h"
#include "ui/widgets/MonthGrid.h"
#include "ui/widgets/TaskRow.h"

#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include <memory>

using namespace compass;

class TestTasksGui : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_dir;
    std::unique_ptr<AppData> m_app;
    std::unique_ptr<Storage> m_storage;
    std::unique_ptr<MainWindow> m_window;

    const Data &data() const { return m_app->data(); }

    // Let the app process its queue: deferred page rebuilds, showing new rows
    // (layouts also show added widgets via the queue) and deleteLater.
    static void settle()
    {
        for (int i = 0; i < 5; ++i) {
            QCoreApplication::processEvents();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        }
    }

    void open(Page page)
    {
        m_window->findChild<NavButton *>(QStringLiteral("nav_") + QLatin1String(pageInfo(page).key))->click();
        settle();
    }

    template <typename T>
    T *page() const { return m_window->findChild<T *>(); }

    // Visible task rows on a page (old ones pending deletion are hidden).
    template <typename P>
    QList<TaskRow *> rows() const
    {
        QList<TaskRow *> out;
        for (TaskRow *r : page<P>()->template findChildren<TaskRow *>())
            if (!r->isHidden())
                out << r;
        return out;
    }

    template <typename W = QAbstractButton>
    static W *byName(QWidget *parent, const QString &accessibleName)
    {
        for (W *w : parent->findChildren<W *>())
            if (w->accessibleName() == accessibleName && !w->isHidden())
                return w;
        return nullptr;
    }

    static QString rowText(TaskRow *row)
    {
        return row->findChild<QLabel *>(QStringLiteral("TaskText"))->text();
    }

    void typeAndEnter(QLineEdit *edit, const QString &text)
    {
        edit->setFocus();
        QTest::keyClicks(edit, text);
        QTest::keyClick(edit, Qt::Key_Return);
        settle();
    }

    QString addViaHome(const QString &text)
    {
        typeAndEnter(page<HomePage>()->findChild<QLineEdit *>(), text);
        return data().tasks.first().id;
    }

private slots:
    void initTestCase()
    {
        Theme::loadFonts();
        Theme::apply(Settings{});
    }

    void init()
    {
        m_dir = std::make_unique<QTemporaryDir>();
        m_app = std::make_unique<AppData>();
        m_storage = std::make_unique<Storage>(m_app.get(), m_dir->path());
        m_storage->load();
        m_window = std::make_unique<MainWindow>(m_app.get(), m_storage.get());
        m_window->resize(480, 900);
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        settle();
    }

    void cleanup()
    {
        // Close popups a test left open.
        for (QWidget *w : QApplication::topLevelWidgets())
            if (qobject_cast<Kit::PopupFrame *>(w))
                w->close();
        settle();
        m_window.reset();
        m_storage.reset();
        m_app.reset();
        m_dir.reset();
    }

    // ---------------- home ----------------

    void emptyListShowsHint()
    {
        QVERIFY(rows<HomePage>().isEmpty());
        QVERIFY(page<HomePage>()->findChild<QLabel *>(QStringLiteral("EmptyState")));
    }

    void addTaskWithEnterAndButton()
    {
        auto *input = page<HomePage>()->findChild<QLineEdit *>();
        typeAndEnter(input, QStringLiteral("Buy milk"));
        QCOMPARE(data().tasks.size(), 1);
        QCOMPARE(data().tasks[0].text, QStringLiteral("Buy milk"));
        QVERIFY(input->text().isEmpty());

        QTest::keyClicks(input, QStringLiteral("Call mom"));
        byName<QPushButton>(page<HomePage>(), QStringLiteral("add"))->click();
        settle();
        QCOMPARE(data().tasks.size(), 2);

        const QList<TaskRow *> list = rows<HomePage>();
        QCOMPARE(list.size(), 2);
        QCOMPARE(rowText(list[0]), QStringLiteral("Call mom"));   // newest first
        QCOMPARE(m_window->findChild<QLabel *>(QStringLiteral("HeaderCount"))->text(), QStringLiteral("open tasks: 2"));
        // Counter in the "tasks" card title (hidden on the task-of-the-day card).
        QString badge;
        for (QLabel *l : page<HomePage>()->findChildren<QLabel *>(QStringLiteral("CountBadge")))
            if (!l->isHidden())
                badge = l->text();
        QCOMPARE(badge, QStringLiteral("2"));
    }

    void blankInputAddsNothing()
    {
        typeAndEnter(page<HomePage>()->findChild<QLineEdit *>(), QStringLiteral("    "));
        QVERIFY(data().tasks.isEmpty());
    }

    void completeAndUndo()
    {
        addViaHome(QStringLiteral("Wash dishes"));
        byName(rows<HomePage>()[0], QStringLiteral("done"))->click();
        settle();
        QVERIFY(data().tasks[0].done);
        // The row moved to the DONE group and is struck through.
        TaskRow *row = rows<HomePage>()[0];
        QCOMPARE(row->parentWidget()->objectName(), QStringLiteral("DoneGroup"));
        QVERIFY(row->findChild<QLabel *>(QStringLiteral("TaskText"))->font().strikeOut());
        QCOMPARE(m_window->findChild<QLabel *>(QStringLiteral("HeaderCount"))->text(), QStringLiteral("open tasks: 0"));

        byName(rows<HomePage>()[0], QStringLiteral("undo"))->click();
        settle();
        QVERIFY(!data().tasks[0].done);
    }

    void deleteTask()
    {
        addViaHome(QStringLiteral("a"));
        addViaHome(QStringLiteral("b"));
        byName(rows<HomePage>()[0], QStringLiteral("delete"))->click();
        settle();
        QCOMPARE(data().tasks.size(), 1);
        QCOMPARE(rowText(rows<HomePage>()[0]), QStringLiteral("a"));
    }

    void pinAndUnpin()
    {
        const QString id = addViaHome(QStringLiteral("Finish lab"));
        // The task-of-the-day text sits in a frame inside the "task of the day" card.
        QWidget *mainCard = page<HomePage>()->findChild<QLabel *>(QStringLiteral("MainTaskText"))->parentWidget()->parentWidget();
        QVERIFY(mainCard->isHidden());

        byName(rows<HomePage>()[0], QStringLiteral("make it the task of the day"))->click();
        settle();
        QCOMPARE(data().mainTaskId, id);
        QVERIFY(!mainCard->isHidden());
        QCOMPARE(page<HomePage>()->findChild<QLabel *>(QStringLiteral("MainTaskText"))->text(), QStringLiteral("Finish lab"));

        byName<QToolButton>(page<HomePage>(), QStringLiteral("unpin"))->click();
        settle();
        QVERIFY(data().mainTaskId.isEmpty());
        QVERIFY(mainCard->isHidden());
    }

    void snoozeAndRestore()
    {
        addViaHome(QStringLiteral("Later"));
        byName(rows<HomePage>()[0], QStringLiteral("snooze until tomorrow"))->click();
        settle();
        QCOMPARE(data().tasks[0].snoozedUntil, QDate::currentDate().addDays(1));
        QVERIFY(rows<HomePage>().isEmpty());

        open(Page::Tasks);
        QVERIFY(rows<TasksPage>().isEmpty());
        auto *restore = byName<QToolButton>(page<TasksPage>(), QStringLiteral("restore now"));
        QVERIFY(restore);
        restore->click();
        settle();
        QVERIFY(!data().tasks[0].snoozedUntil.isValid());
        QCOMPARE(rows<TasksPage>().size(), 1);
        QVERIFY(!byName<QToolButton>(page<TasksPage>(), QStringLiteral("restore now")));
    }

    // ---------------- tasks section ----------------

    void commentIsSaved()
    {
        addViaHome(QStringLiteral("Report"));
        open(Page::Tasks);
        auto *comment = rows<TasksPage>()[0]->findChild<QLineEdit *>(QStringLiteral("CommentEdit"));
        QVERIFY(comment);
        typeAndEnter(comment, QStringLiteral("  before Friday "));
        QCOMPARE(data().tasks[0].note, QStringLiteral("before Friday"));
        // The comment survives the rebuild.
        QCOMPARE(rows<TasksPage>()[0]->findChild<QLineEdit *>(QStringLiteral("CommentEdit"))->text(),
                 QStringLiteral("before Friday"));
    }

    void pagesStayInSync()
    {
        addViaHome(QStringLiteral("shared task"));
        open(Page::Tasks);
        open(Page::Calendar);
        open(Page::Tasks);
        byName(rows<TasksPage>()[0], QStringLiteral("delete"))->click();
        settle();
        open(Page::Home);   // home was hidden — it must rebuild when shown
        QVERIFY(rows<HomePage>().isEmpty());
    }

    // ---------------- calendar ----------------

    void calendarAddsTaskOnClickedDay()
    {
        open(Page::Calendar);
        auto *cal = page<CalendarPage>();
        QCOMPARE(cal->selectedDate(), QDate::currentDate());

        // A day in the same month, but not today.
        const QDate today = QDate::currentDate();
        const QDate day = today.day() < today.daysInMonth() ? today.addDays(1) : today.addDays(-1);
        QTest::mouseClick(cal->grid(), Qt::LeftButton, {}, cal->grid()->dayRect(day).center());
        settle();
        QCOMPARE(cal->selectedDate(), day);

        typeAndEnter(cal->findChild<QLineEdit *>(), QStringLiteral("Dentist"));
        QCOMPARE(data().tasks[0].dueDate, day);
        QCOMPARE(rows<CalendarPage>().size(), 1);
        QVERIFY(TaskLogic::datesWithOpenTasks(data(), day.year(), day.month()).contains(day));

        // A dated task is also on home (it lists all open tasks).
        open(Page::Home);
        QCOMPARE(rows<HomePage>().size(), 1);
    }

    void reopeningCalendarSelectsToday()
    {
        open(Page::Calendar);
        page<CalendarPage>()->selectDate(QDate::currentDate().addDays(-40));
        open(Page::Home);
        open(Page::Calendar);
        QCOMPARE(page<CalendarPage>()->selectedDate(), QDate::currentDate());
        QCOMPARE(page<CalendarPage>()->grid()->month().month(), QDate::currentDate().month());
    }

    void monthNavigation()
    {
        open(Page::Calendar);
        MonthGrid *grid = page<CalendarPage>()->grid();
        const QDate start = grid->month();
        byName<QToolButton>(grid, QStringLiteral("next month"))->click();
        QCOMPARE(grid->month(), start.addMonths(1));
        byName<QToolButton>(grid, QStringLiteral("previous month"))->click();
        byName<QToolButton>(grid, QStringLiteral("previous month"))->click();
        QCOMPARE(grid->month(), start.addMonths(-1));
    }

    void timeFieldAutoColonAndValidation()
    {
        open(Page::Calendar);
        typeAndEnter(page<CalendarPage>()->findChild<QLineEdit *>(), QStringLiteral("Meeting"));
        auto *time = rows<CalendarPage>()[0]->findChild<QLineEdit *>(QStringLiteral("TimeEdit"));
        QVERIFY(time);

        time->setFocus();
        QTest::keyClicks(time, QStringLiteral("1430"));
        QCOMPARE(time->text(), QStringLiteral("14:30"));   // the colon was inserted automatically
        QTest::keyClick(time, Qt::Key_Return);
        settle();
        QCOMPARE(data().tasks[0].dueTime, QTime(14, 30));

        // Invalid time: red border, data unchanged.
        time = rows<CalendarPage>()[0]->findChild<QLineEdit *>(QStringLiteral("TimeEdit"));
        time->setFocus();
        time->selectAll();
        QTest::keyClicks(time, QStringLiteral("2599"));
        QTest::keyClick(time, Qt::Key_Return);
        settle();
        QVERIFY(time->property("invalid").toBool());
        QCOMPARE(data().tasks[0].dueTime, QTime(14, 30));

        // Clearing the time removes it.
        time->selectAll();
        QTest::keyClick(time, Qt::Key_Backspace);
        QVERIFY(!time->property("invalid").toBool());   // the red border disappears as soon as editing starts
        QTest::keyClick(time, Qt::Key_Return);
        settle();
        QVERIFY(!data().tasks[0].dueTime.isValid());
    }

    void moveTaskToAnotherDay()
    {
        open(Page::Calendar);
        typeAndEnter(page<CalendarPage>()->findChild<QLineEdit *>(), QStringLiteral("Move me"));
        auto *dateButton = rows<CalendarPage>()[0]->findChild<QPushButton *>(QStringLiteral("DateButton"));
        dateButton->click();
        settle();

        DatePickerPopup *popup = nullptr;
        for (QWidget *w : QApplication::topLevelWidgets())
            if (auto *p = qobject_cast<DatePickerPopup *>(w); p && p->isVisible())
                popup = p;
        QVERIFY(popup);
        QCOMPARE(popup->grid()->selected(), QDate::currentDate());

        const QDate today = QDate::currentDate();
        const QDate target = today.day() > 1 ? today.addDays(-1) : today.addDays(1);
        QTest::mouseClick(popup->grid(), Qt::LeftButton, {}, popup->grid()->dayRect(target).center());
        settle();

        QCOMPARE(data().tasks[0].dueDate, target);
        QVERIFY(rows<CalendarPage>().isEmpty());   // the task left today
        page<CalendarPage>()->selectDate(target);
        settle();
        QCOMPARE(rows<CalendarPage>().size(), 1);
    }

    // ---------------- bell ----------------

    void bellCountsOverdueAndCompletes()
    {
        auto *bell = m_window->findChild<BellButton *>();
        QCOMPARE(bell->count(), 0);

        const QDate yesterday = QDate::currentDate().addDays(-1);
        m_app->modify(AppData::Tasks, [&](Data &d) {
            TaskLogic::add(d, QStringLiteral("overdue"), QDateTime::currentDateTime(), yesterday);
            TaskLogic::add(d, QStringLiteral("future"), QDateTime::currentDateTime(), QDate::currentDate().addDays(5));
        });
        settle();
        QCOMPARE(bell->count(), 1);

        bell->click();
        settle();
        BellPanel *panel = nullptr;
        for (QWidget *w : QApplication::topLevelWidgets())
            if (auto *p = qobject_cast<BellPanel *>(w); p && p->isVisible())
                panel = p;
        QVERIFY(panel);
        QVERIFY(panel->findChild<QLabel *>(QStringLiteral("UrgentDate")));

        byName(panel, QStringLiteral("done"))->click();
        settle();
        QCOMPARE(bell->count(), 0);
        QVERIFY(TaskLogic::find(data(), data().tasks[1].id)->done);   // "overdue" is second (newest first)
        QVERIFY(panel->findChild<QLabel *>(QStringLiteral("EmptyState")));
    }
};

QTEST_MAIN(TestTasksGui)
#include "tst_tasks_gui.moc"
