// tst_home_gui.cpp — GUI tests for the widget-based home page:
// the home editor, schedule, checklist, mini calendar.

#include "core/AppData.h"
#include "core/HomeLogic.h"
#include "core/Storage.h"
#include "ui/MainWindow.h"
#include "ui/Sidebar.h"
#include "ui/Theme.h"
#include "ui/pages/CalendarPage.h"
#include "ui/pages/HomeEditorPage.h"
#include "ui/pages/HomePage.h"
#include "ui/widgets/Chips.h"
#include "ui/widgets/HomeWidgets.h"
#include "ui/widgets/Kit.h"
#include "ui/widgets/MonthGrid.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include <memory>

using namespace compass;
namespace H = HomeLogic;

class TestHomeGui : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_dir;
    std::unique_ptr<AppData> m_app;
    std::unique_ptr<Storage> m_storage;
    std::unique_ptr<MainWindow> m_window;

    const Data &data() const { return m_app->data(); }

    static void settle()
    {
        for (int i = 0; i < 5; ++i) {
            QCoreApplication::processEvents();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        }
    }

    HomePage *home() const { return m_window->findChild<HomePage *>(); }

    void addWidget(const char *type, const QString &param = {})
    {
        m_app->modify(AppData::Home, [&](Data &d) { H::addWidget(d, {QLatin1String(type), param}); });
        settle();
    }

    template <typename T>
    static T *visibleChild(QWidget *in, const QString &accessible)
    {
        for (T *w : in->findChildren<T *>())
            if (!w->isHidden() && w->accessibleName() == accessible)
                return w;
        return nullptr;
    }

    // Home page cards top to bottom.
    QList<QWidget *> homeOrder() const
    {
        QList<std::pair<int, QWidget *>> cards;
        for (const HomeWidget &w : H::layout(data())) {
            QWidget *c = home()->widgetFor(w.type, w.param);
            if (c)
                cards.append({c->mapTo(home(), QPoint(0, 0)).y(), c});
        }
        std::sort(cards.begin(), cards.end(), [](auto &a, auto &b) { return a.first < b.first; });
        QList<QWidget *> out;
        for (auto &c : cards)
            out << c.second;
        return out;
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
        m_window.reset();
        m_storage.reset();
        m_app.reset();
        m_dir.reset();
    }

    void defaultHome()
    {
        QVERIFY(home()->widgetFor(QLatin1String(H::kTasks)));
        QVERIFY(home()->widgetFor(QLatin1String(H::kCheckin)));
        QVERIFY(home()->widgetFor(QLatin1String(H::kTaskOfDay)));
        QVERIFY(!home()->widgetFor(QLatin1String(H::kSchedule)));
    }

    void editorAddMoveRemove()
    {
        visibleChild<QToolButton>(home(), QStringLiteral("customize home"))->click();
        settle();
        auto *editor = qobject_cast<HomeEditorPage *>(m_window->currentWidget());
        QVERIFY(editor);

        // Add the checklist: it goes to the end.
        ChipButton *chip = nullptr;
        for (ChipButton *c : editor->available()->findChildren<ChipButton *>())
            if (c->text() == QLatin1String("+ daily checklist"))
                chip = c;
        QVERIFY(chip);
        chip->click();
        settle();
        QCOMPARE(data().home.last().type, QLatin1String(H::kChecklist));

        // ↑ on the last row moves the checklist above tasks.
        QList<QToolButton *> ups;
        for (QToolButton *b : editor->findChildren<QToolButton *>())
            if (!b->isHidden() && b->accessibleName() == QLatin1String("move up"))
                ups << b;
        QCOMPARE(ups.size(), 4);
        QVERIFY(!ups.first()->isEnabled());   // the first can't move up
        ups.last()->click();
        settle();
        QCOMPARE(data().home[2].type, QLatin1String(H::kChecklist));

        // ✕ on the first row removes the task of the day from home.
        for (QToolButton *b : editor->findChildren<QToolButton *>())
            if (!b->isHidden() && b->accessibleName() == QLatin1String("remove")) {
                b->click();
                break;
            }
        settle();
        QCOMPARE(data().home.size(), 3);
        QCOMPARE(data().home[0].type, QLatin1String(H::kCheckin));

        // "done" goes back home, cards in the new order.
        for (QPushButton *b : editor->findChildren<QPushButton *>())
            if (b->text() == QLatin1String("done"))
                b->click();
        settle();
        QCOMPARE(m_window->currentWidget(), home());
        QVERIFY(!home()->widgetFor(QLatin1String(H::kTaskOfDay)));
        const QList<QWidget *> order = homeOrder();
        QCOMPARE(order.size(), 3);
        QVERIFY(qobject_cast<ChecklistCard *>(order[1]));
        QCOMPARE(order[2], home()->widgetFor(QLatin1String(H::kTasks)));
    }

    void cardsSurviveRebuild()
    {
        // An unfinished task in the field survives a home page rebuild.
        QLineEdit *input = nullptr;
        for (QLineEdit *e : home()->widgetFor(QLatin1String(H::kTasks))->findChildren<QLineEdit *>())
            input = e;
        QTest::keyClicks(input, QStringLiteral("half-typed"));
        QWidget *tasksCard = home()->widgetFor(QLatin1String(H::kTasks));
        addWidget(H::kChecklist);
        QCOMPARE(home()->widgetFor(QLatin1String(H::kTasks)), tasksCard);   // the same card
        QCOMPARE(input->text(), QStringLiteral("half-typed"));
    }

    void schedule()
    {
        addWidget(H::kSchedule);
        auto *card = qobject_cast<ScheduleCard *>(home()->widgetFor(QLatin1String(H::kSchedule)));
        QVERIFY(card);
        QVERIFY(!card->isEditing());
        visibleChild<QToolButton>(card, QStringLiteral("edit schedule"))->click();
        settle();
        QVERIFY(card->isEditing());

        auto *time = card->findChild<QLineEdit *>(QStringLiteral("ScheduleTimeEdit"));
        auto *title = card->findChild<QLineEdit *>(QStringLiteral("ScheduleTitleEdit"));
        QTest::keyClicks(time, QStringLiteral("930"));
        QCOMPARE(time->text(), QStringLiteral("9:30"));   // the colon was inserted automatically
        QTest::keyClicks(title, QStringLiteral("English"));
        QTest::keyClick(title, Qt::Key_Return);
        settle();
        QCOMPARE(data().schedule.size(), 1);
        QCOMPARE(data().schedule[0].weekday, QDate::currentDate().dayOfWeek());
        QCOMPARE(data().schedule[0].time, QTime(9, 30));
        QVERIFY(title->text().isEmpty());

        // For today: the time and title are shown.
        bool shown = false;
        for (QLabel *l : card->findChildren<QLabel *>())
            shown |= !l->isHidden() && l->text() == QLatin1String("09:30");
        QVERIFY(shown);

        // Invalid time: highlighted, nothing added.
        QTest::keyClicks(time, QStringLiteral("2599"));
        QTest::keyClicks(title, QStringLiteral("nope"));
        QTest::keyClick(title, Qt::Key_Return);
        settle();
        QCOMPARE(data().schedule.size(), 1);
        QVERIFY(time->property("invalid").toBool());

        // Another weekday: the item goes there and isn't shown today.
        const int other = QDate::currentDate().dayOfWeek() % 7 + 1;
        card->findChild<ChipRow *>()->chip(QString::number(other))->click();
        time->clear();
        title->clear();
        QTest::keyClicks(title, QStringLiteral("gym"));
        QTest::keyClick(title, Qt::Key_Return);
        settle();
        QCOMPARE(data().schedule.size(), 2);
        QCOMPARE(data().schedule[1].weekday, other);
        QVERIFY(!data().schedule[1].time.isValid());

        // ✕ in the editor removes an item of the selected day.
        visibleChild<QToolButton>(card, QStringLiteral("remove"))->click();
        settle();
        QCOMPARE(data().schedule.size(), 1);
        QCOMPARE(data().schedule[0].title, QStringLiteral("English"));
    }

    void checklist()
    {
        addWidget(H::kChecklist);
        auto *card = qobject_cast<ChecklistCard *>(home()->widgetFor(QLatin1String(H::kChecklist)));
        auto *input = card->findChild<QLineEdit *>(QStringLiteral("ChecklistInput"));
        QTest::keyClicks(input, QStringLiteral("vitamins"));
        QTest::keyClick(input, Qt::Key_Return);
        settle();
        QCOMPARE(data().checklist.size(), 1);
        auto title = [card] { return card->findChild<QLabel *>(QStringLiteral("CardTitle"))->text(); };
        QCOMPARE(title(), QStringLiteral("daily checklist · 0/1"));

        auto checkbox = [card] {
            for (Kit::CheckButton *b : card->findChildren<Kit::CheckButton *>())
                if (!b->isHidden())
                    return b;
            return static_cast<Kit::CheckButton *>(nullptr);
        };
        checkbox()->click();
        settle();
        QCOMPARE(data().checklist[0].doneOn, QDate::currentDate());
        QVERIFY(checkbox()->isChecked());
        QCOMPARE(title(), QStringLiteral("daily checklist · 1/1"));

        // "The next day came": a checkmark from yesterday doesn't count.
        m_app->modify(AppData::Home, [](Data &d) { d.checklist[0].doneOn = QDate::currentDate().addDays(-1); });
        settle();
        QVERIFY(!checkbox()->isChecked());
        QCOMPARE(title(), QStringLiteral("daily checklist · 0/1"));
    }

    void miniCalendarOpensCalendar()
    {
        addWidget(H::kMiniCalendar);
        auto *card = qobject_cast<MiniCalendarCard *>(home()->widgetFor(QLatin1String(H::kMiniCalendar)));
        QVERIFY(card);
        const QDate today = QDate::currentDate();
        const QDate target = today.day() == 1 ? today.addDays(1) : QDate(today.year(), today.month(), 1);
        QTest::mouseClick(card->grid(), Qt::LeftButton, {}, card->grid()->dayRect(target).center());
        settle();
        QCOMPARE(m_window->currentPage(), Page::Calendar);
        QCOMPARE(m_window->findChild<CalendarPage *>()->selectedDate(), target);
    }

    void emptyHome()
    {
        m_app->modify(AppData::Home, [](Data &d) { d.home.clear(); });
        settle();
        QVERIFY(!home()->widgetFor(QLatin1String(H::kTasks)));
        bool hint = false;
        for (QLabel *l : home()->findChildren<QLabel *>())
            hint |= l->isVisible() && l->text().startsWith(QLatin1String("the home page is empty"));
        QVERIFY(hint);
        QVERIFY(visibleChild<QToolButton>(home(), QStringLiteral("customize home")));
    }
};

QTEST_MAIN(TestHomeGui)
#include "tst_home_gui.moc"
