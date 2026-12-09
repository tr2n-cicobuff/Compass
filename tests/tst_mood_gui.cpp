// tst_mood_gui.cpp — GUI tests: the morning check-up, checking in on home,
// the mood section, the mascot and its phrases, the sky clock.

#include "core/AppData.h"
#include "core/MoodStats.h"
#include "core/Storage.h"
#include "ui/Header.h"
#include "ui/MainWindow.h"
#include "ui/Sidebar.h"
#include "ui/Theme.h"
#include "ui/dialogs/CheckupDialog.h"
#include "ui/pages/HomePage.h"
#include "ui/pages/MoodPage.h"
#include "ui/widgets/Chips.h"
#include "ui/widgets/MascotWidget.h"
#include "ui/widgets/MoodWidgets.h"
#include "ui/widgets/SkyClock.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include <memory>

using namespace compass;

class TestMoodGui : public QObject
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

    void open(Page page)
    {
        m_window->findChild<NavButton *>(QStringLiteral("nav_") + QLatin1String(pageInfo(page).key))->click();
        settle();
    }

    CheckupDialog *checkup() const { return m_window->findChild<CheckupDialog *>(); }
    CheckinCard *checkinCard() const { return m_window->findChild<CheckinCard *>(); }
    Header *header() const { return m_window->findChild<Header *>(); }

    // All phrases for a mood from the built-in file, to check the mascot stayed on topic.
    static QStringList moodPhrases(const QString &mood)
    {
        QFile f(QStringLiteral(":/phrases.json"));
        if (!f.open(QIODevice::ReadOnly))
            return {};
        QStringList out;
        for (const QJsonValue &v : QJsonDocument::fromJson(f.readAll()).object()[QLatin1String("moods")][mood].toArray())
            out << v.toString();
        return out;
    }

    void addCheckin(const QString &mood, int energy, const QDateTime &when)
    {
        m_app->modify(AppData::Checkins, [&](Data &d) { MoodStats::add(d, mood, energy, {}, {}, when); });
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

    // ---------------- morning check-up ----------------

    void checkupFlow()
    {
        QVERIFY(m_window->showCheckupIfNeeded());
        CheckupDialog *dlg = checkup();
        QVERIFY(dlg && dlg->isVisible());
        QCOMPARE(dlg->geometry(), m_window->rect());   // covers the whole window
        QVERIFY(!dlg->doneButton()->isEnabled());

        dlg->sleepChips()->chip(QStringLiteral("6-8"))->click();
        QVERIFY(!dlg->doneButton()->isEnabled());      // not allowed without a mood yet
        dlg->moodChips()->chip(QStringLiteral("warm"))->click();
        QVERIFY(dlg->doneButton()->isEnabled());
        QTest::mouseClick(dlg->energy(), Qt::LeftButton, {}, dlg->energy()->dotRect(5).center());
        QCOMPARE(dlg->energy()->value(), 5);

        dlg->doneButton()->click();
        settle();
        QVERIFY(!checkup());                           // the overlay closed and was deleted
        QCOMPARE(data().checkins.size(), 1);
        const Checkin &c = data().checkins.first();
        QCOMPARE(c.mood, QStringLiteral("warm"));
        QCOMPARE(c.sleep, QStringLiteral("6-8"));
        QCOMPARE(c.energy, 5);
        QVERIFY(moodPhrases(QStringLiteral("warm")).contains(header()->bubbleText()));   // the mascot replied to the mood
        QVERIFY(checkinCard()->isCollapsed());

        // The check-up doesn't appear a second time in a day.
        QVERIFY(!m_window->showCheckupIfNeeded());
    }

    void checkupSkip()
    {
        m_window->showCheckupIfNeeded();
        auto *skip = checkup()->findChild<QToolButton *>(QStringLiteral("SkipButton"));
        skip->click();
        settle();
        QVERIFY(!checkup());
        QVERIFY(data().checkins.isEmpty());
        QVERIFY(m_window->showCheckupIfNeeded());   // still no check-in, so it asks again tomorrow (and on next launch)
    }

    void checkupFollowsWindowSize()
    {
        m_window->showCheckupIfNeeded();
        m_window->resize(900, 700);
        settle();
        QCOMPARE(checkup()->geometry(), m_window->rect());
    }

    // ---------------- check-in on home ----------------

    void homeCheckinSavesAndCollapses()
    {
        CheckinCard *card = checkinCard();
        QVERIFY(!card->isCollapsed());
        auto *save = card->findChild<QPushButton *>(QStringLiteral("PrimaryButton"));
        QVERIFY(!save->isEnabled());

        card->findChild<ChipRow *>()->chip(QStringLiteral("tired"))->click();
        QVERIFY(save->isEnabled());
        auto *note = card->findChild<QPlainTextEdit *>();
        QTest::keyClicks(note, QStringLiteral("long day"));
        save->click();
        settle();

        QCOMPARE(data().checkins.size(), 1);
        QCOMPARE(data().checkins[0].note, QStringLiteral("long day"));
        QCOMPARE(data().checkins[0].energy, 3);
        QVERIFY(data().checkins[0].sleep.isEmpty());
        QVERIFY(card->isCollapsed());
        auto *summary = card->findChild<QLabel *>(QStringLiteral("CheckinSummary"));
        QVERIFY(summary->text().contains(QLatin1String("tired")));
        QVERIFY(summary->text().contains(QLatin1String("long day")));
        QVERIFY(note->toPlainText().isEmpty());   // the form is cleared for next time

        // The "checked in today" card shows the check-in.
        int rows = 0;
        for (QLabel *l : m_window->findChild<HomePage *>()->findChildren<QLabel *>(QStringLiteral("CheckinRow")))
            rows += !l->isHidden();
        QCOMPARE(rows, 1);
        QVERIFY(moodPhrases(QStringLiteral("tired")).contains(header()->bubbleText()));
    }

    void summaryClickOpensFormAgain()
    {
        addCheckin(QStringLiteral("calm"), 3, QDateTime::currentDateTime());
        settle();
        CheckinCard *card = checkinCard();
        QVERIFY(card->isCollapsed());
        auto *summary = card->findChild<QLabel *>(QStringLiteral("CheckinSummary"));
        QTest::mouseClick(summary, Qt::LeftButton);
        QVERIFY(!card->isCollapsed());
    }

    // ---------------- mood section ----------------

    void moodPageStatistics()
    {
        const QDateTime now = QDateTime::currentDateTime();
        addCheckin(QStringLiteral("calm"), 4, now);
        addCheckin(QStringLiteral("calm"), 2, now.addDays(-1));
        addCheckin(QStringLiteral("heavy"), 1, now.addDays(-8));
        open(Page::Mood);
        auto *page = m_window->findChild<MoodPage *>();

        QStringList values;
        for (QLabel *l : page->findChildren<QLabel *>(QStringLiteral("WeekValue")))
            values << l->text();
        QCOMPARE(values, (QStringList{QStringLiteral("3.0"), QStringLiteral("1.0")}));

        const auto counts = page->findChild<MoodBars *>()->counts();
        QCOMPARE(counts[1], 2);   // calm
        QCOMPARE(counts[7], 1);   // heavy

        int days = 0;
        for (QLabel *l : page->findChildren<QLabel *>(QStringLiteral("DayHeader")))
            days += !l->isHidden();
        QCOMPARE(days, 3);

        // A new check-in while the section is open updates the stats automatically.
        addCheckin(QStringLiteral("clear"), 5, now);
        settle();
        QCOMPARE(page->findChild<MoodBars *>()->counts()[0], 1);
    }

    void moodPageEmpty()
    {
        open(Page::Mood);
        auto *page = m_window->findChild<MoodPage *>();
        QVERIFY(page->findChild<MoodBars *>()->isHidden());
        QVERIFY(page->findChild<QLabel *>(QStringLiteral("EmptyState")));
    }

    // ---------------- mascot, phrases, clock ----------------

    void mascotFollowsSettings()
    {
        auto *mascot = header()->findChild<MascotWidget *>();
        QCOMPARE(mascot->type(), QStringLiteral("wolf"));
        const QSize wolfSize = mascot->size();
        m_app->modify(AppData::Prefs, [](Data &d) { d.settings.mascotType = QStringLiteral("cat"); });
        QCOMPARE(mascot->type(), QStringLiteral("cat"));
        QVERIFY(mascot->width() > wolfSize.width());   // the cat is wider than the wolf (18 pixels vs 14)
    }

    void mascotBlinks()
    {
        auto *mascot = header()->findChild<MascotWidget *>();
        QTRY_VERIFY_WITH_TIMEOUT(mascot->isBlinking(), 4000);   // closes its eyes every 3.2 s
        QTRY_VERIFY_WITH_TIMEOUT(!mascot->isBlinking(), 1000);  // and quickly opens them
    }

    void skyColors()
    {
        QCOMPARE(SkyDot::colorAt(0), QColor(20, 24, 55));     // midnight
        QCOMPARE(SkyDot::colorAt(24), QColor(20, 24, 55));
        QCOMPARE(SkyDot::colorAt(15), QColor(140, 200, 240)); // the brightest sky
        QVERIFY(SkyDot::colorAt(12).blue() > SkyDot::colorAt(22).blue());
        QCOMPARE(SkyDot::phaseIcon(6.5), QStringLiteral("◐"));
        QCOMPARE(SkyDot::phaseIcon(12), QStringLiteral("☀"));
        QCOMPARE(SkyDot::phaseIcon(18), QStringLiteral("◑"));
        QCOMPARE(SkyDot::phaseIcon(2), QStringLiteral("☾"));
        // The clock shows the current time (or the previous minute if the test hit the rollover).
        const QString shown = m_window->findChild<QLabel *>(QStringLiteral("SkyTime"))->text();
        const QTime now = QTime::currentTime();
        QVERIFY(shown == now.toString(QStringLiteral("HH:mm")) || shown == now.addSecs(-60).toString(QStringLiteral("HH:mm")));
    }
};

QTEST_MAIN(TestMoodGui)
#include "tst_mood_gui.moc"
