// tst_screenshots.cpp — screenshots for the README and visual checks.
//
// Fills the app with fixed demo data and saves a picture of each section
// and popup. The window renders in memory (offscreen), so the shots are clean:
// no desktop around them and identical on any machine.
//
// Output folder: the COMPASS_SCREENSHOTS environment variable (e.g. docs/screenshots).
// Without it the test still takes shots into a temporary folder and checks they were created.
//
// New sections are added here as they are built.

#include "core/AppData.h"
#include "core/HomeLogic.h"
#include "ui/pages/CustomizationPanel.h"
#include "ui/pages/SettingsPage.h"
#include "core/ImageStore.h"
#include "core/SectionLogic.h"
#include "core/MoodStats.h"
#include "core/NotesLogic.h"
#include "core/ReviewLogic.h"
#include "core/Storage.h"
#include "core/TaskLogic.h"
#include "ui/Header.h"
#include "ui/MainWindow.h"
#include "ui/Sidebar.h"
#include "ui/Theme.h"
#include "ui/dialogs/CheckupDialog.h"
#include "ui/pages/CalendarPage.h"
#include "ui/widgets/Chips.h"
#include "ui/widgets/DatePickerPopup.h"
#include "ui/widgets/TaskRow.h"

#include <QApplication>
#include <QDir>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QPainter>
#include <QTest>

#include <memory>

using namespace compass;

class TestScreenshots : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;
    QString m_out;
    std::unique_ptr<AppData> m_app;
    std::unique_ptr<Storage> m_storage;
    std::unique_ptr<MainWindow> m_window;

    static void settle()
    {
        for (int i = 0; i < 5; ++i) {
            QCoreApplication::processEvents();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        }
    }

    // Demo data: a few tasks and two weeks of check-ins.
    static void fillDemo(Data &d, bool withTodayCheckin, const QString &imagesDir)
    {
        const QDateTime now = QDateTime::currentDateTime();
        const QDate today = now.date();
        auto task = [&](const QString &text, const QDate &due = {}, const QTime &time = {}, int hoursAgo = 1) {
            Task *t = TaskLogic::add(d, text, now.addSecs(-3600 * hoursAgo), due);
            t->dueTime = time;
            return t->id;
        };
        const QString done = task(QStringLiteral("Water the plants"), {}, {}, 30);
        TaskLogic::toggleDone(d, done, now.addSecs(-600));
        task(QStringLiteral("Plan the weekend hike"), today.addDays(3), QTime(18, 30), 5);
        task(QStringLiteral("Call the bank"), today.addDays(-1), {}, 4);
        const QString snoozed = task(QStringLiteral("Clean the balcony"), {}, {}, 6);
        TaskLogic::snoozeUntilTomorrow(d, snoozed, today);
        const QString main = task(QStringLiteral("Buy groceries"), {}, {}, 3);
        TaskLogic::setNote(d, main, QStringLiteral("milk, bread, apples"));
        TaskLogic::togglePin(d, main);
        task(QStringLiteral("Write the lab report"), today, QTime(23, 59), 2);

        // Check-ins are identical every time (no randomness) so the shots don't change.
        static const char *moods[] = {"calm", "tired", "clear", "warm", "hazy", "calm", "restless",
                                      "clear", "wired", "calm", "heavy", "warm", "tired"};
        for (int back = 12; back >= 1; --back) {
            const QDateTime when(today.addDays(-back), QTime(9 + back % 8, 15));
            MoodStats::add(d, QLatin1String(moods[back]), 1 + (back * 7) % 5, back % 3 ? QStringLiteral("6-8") : QString(),
                           back % 4 == 0 ? QStringLiteral("went for a walk") : QString(), when);
        }
        if (withTodayCheckin) {
            MoodStats::add(d, QStringLiteral("calm"), 4, QStringLiteral("6-8"), QStringLiteral("quiet morning"),
                           QDateTime(today, QTime(8, 30)));
        }

        // Journal and projects.
        NotesLogic::addEntry(d, QStringLiteral("First snow"), QStringLiteral("Woke up early, everything outside was white."),
                             QDateTime(today.addDays(-6), QTime(7, 40)));
        NotesLogic::addEntry(d, QString(), QStringLiteral("Long shift, but the evening walk helped."),
                             QDateTime(today.addDays(-3), QTime(21, 5)));
        NotesLogic::addEntry(d, QStringLiteral("Stage 4"),
                             QStringLiteral("Journal, projects and reviews are done.\nNext: custom sections and the home editor."),
                             QDateTime(today.addDays(-1), QTime(23, 10)));
        const QString compass = NotesLogic::addProject(d, QStringLiteral("Compass"))->id;
        NotesLogic::setProjectNote(d, compass, QStringLiteral("stage 4: journal, projects, reviews"));
        const QString garden = NotesLogic::addProject(d, QStringLiteral("Balcony garden"))->id;
        NotesLogic::setProjectNote(d, garden, QStringLiteral("buy seeds in March"));
        NotesLogic::addProject(d, QStringLiteral("Polish A2"));

        // Reviews with covers: simple images drawn right here.
        auto cover = [&](QColor a, QColor b) {
            QImage img(220, 310, QImage::Format_RGB32);
            QPainter p(&img);
            QLinearGradient g(0, 0, 0, 310);
            g.setColorAt(0, a);
            g.setColorAt(1, b);
            p.fillRect(img.rect(), g);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 255, 255, 60));
            p.drawEllipse(QPoint(110, 130), 60, 60);
            p.end();
            return ImageStore::save(img, imagesDir);
        };
        auto review = [&](ReviewLogic::Kind kind, const char *title, const char *genre, const char *type, int score,
                          const char *liked, const char *disliked, const QString &image, int daysAgo) {
            ReviewLogic::Draft r;
            r.title = QLatin1String(title);
            r.genre = QLatin1String(genre);
            r.type = QLatin1String(type);
            r.score = score;
            r.liked = QLatin1String(liked);
            r.disliked = QLatin1String(disliked);
            r.image = image;
            ReviewLogic::add(d, kind, r, now.addDays(-daysAgo));
        };
        using ReviewLogic::Kind;
        review(Kind::Games, "Star Garden", "cozy farming", "", 9, "calm music, short days", "",
               cover(QColor(0x3A, 0x7B, 0x5A), QColor(0x14, 0x2A, 0x20)), 9);
        review(Kind::Games, "Iron Lantern", "metroidvania", "", 7, "the map", "too many backtracks",
               cover(QColor(0x9A, 0x5A, 0x3A), QColor(0x2A, 0x14, 0x10)), 2);
        ReviewLogic::addItem(d, ReviewLogic::List::CurrentGames, QStringLiteral("Night Ferry"), {}, now);
        review(Kind::Media, "The Quiet Coast", "drama", "show", 8, "the soundtrack", "slow middle",
               cover(QColor(0x3A, 0x5A, 0x9A), QColor(0x10, 0x18, 0x2A)), 5);
        review(Kind::Media, "Paper Moons", "fantasy", "book", 10, "every page", "", QString(), 1);
        ReviewLogic::addItem(d, ReviewLogic::List::CurrentMedia, QStringLiteral("Small Hours"), QStringLiteral("book"), now);
        ReviewLogic::addItem(d, ReviewLogic::List::Wishlist, QStringLiteral("Harbor Lights"), QStringLiteral("movie"), now);
        ReviewLogic::addItem(d, ReviewLogic::List::Wishlist, QStringLiteral("Glass Fox"), QStringLiteral("anime"), now);

        // Schedule, checklist, custom sections.
        const int wd = today.dayOfWeek();
        HomeLogic::addScheduleItem(d, wd, QTime(9, 0), QStringLiteral("Polish lesson"));
        HomeLogic::addScheduleItem(d, wd, QTime(18, 30), QStringLiteral("Gym"));
        HomeLogic::addScheduleItem(d, wd, QTime(), QStringLiteral("Call grandma"));
        HomeLogic::addScheduleItem(d, wd % 7 + 1, QTime(10, 0), QStringLiteral("Laundry"));
        const QString vitamins = HomeLogic::addChecklistItem(d, QStringLiteral("Vitamins"))->id;
        HomeLogic::addChecklistItem(d, QStringLiteral("Water 2 litres"));
        HomeLogic::addChecklistItem(d, QStringLiteral("10 minutes of stretching"));
        HomeLogic::toggleChecklistItem(d, vitamins, today);

        const QString workouts = SectionLogic::createCalendar(d, QStringLiteral("Workouts"), QColor(0x6FA3D9))->id;
        for (int back : {1, 2, 4, 6, 8, 9, 11, 13})
            SectionLogic::toggleMark(d, workouts, today.addDays(-back));
        CustomSection *books = SectionLogic::createList(
            d, QStringLiteral("Books read"),
            {Field{{}, QStringLiteral("title"), FieldType::Text}, Field{{}, QStringLiteral("pages"), FieldType::Number},
             Field{{}, QStringLiteral("recommend"), FieldType::Check}});
        const QString booksId = books->id;
        const QString title = books->fields[0].id, pages = books->fields[1].id, rec = books->fields[2].id;
        SectionLogic::addEntry(d, booksId, {{title, QStringLiteral("Paper Moons")}, {pages, 412}, {rec, true}},
                               now.addDays(-12));
        SectionLogic::addEntry(d, booksId, {{title, QStringLiteral("Small Hours")}, {pages, 236}, {rec, false}},
                               now.addDays(-3));
    }

    void openWindow(bool withTodayCheckin)
    {
        m_window.reset();
        m_storage.reset();
        m_app = std::make_unique<AppData>();
        m_storage = std::make_unique<Storage>(m_app.get(), m_tmp.path() + QStringLiteral("/data"));
        m_storage->setDelay(60 * 60 * 1000);   // screenshots don't need saving to disk
        Data d;
        fillDemo(d, withTodayCheckin, m_storage->imagesDir());
        m_app->replaceAll(std::move(d));
        m_window = std::make_unique<MainWindow>(m_app.get(), m_storage.get());
        m_window->resize(480, 900);
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        settle();
        m_window->findChild<Header *>()->speak(QStringLiteral("what's the plan for today?"));
    }

    void open(Page page)
    {
        m_window->findChild<NavButton *>(QStringLiteral("nav_") + QLatin1String(pageInfo(page).key))->click();
        settle();
    }

    void save(const QPixmap &pm, const QString &name)
    {
        QVERIFY2(!pm.isNull(), qPrintable(name));
        QVERIFY2(pm.save(m_out + QLatin1Char('/') + name), qPrintable(name));
    }

    // Capture a whole section even if it is taller than the window: the window is made tall temporarily
    // and the image is cropped at the bottom of the content.
    void shootPage(Page page, const QString &name, int width = 480)
    {
        open(page);
        shootCurrent(name, width);
    }

    // Capture what is open now (including screens without a menu button).
    void shootCurrent(const QString &name, int width = 480)
    {
        m_window->resize(width, 3000);
        settle();
        // The bottom of the content is the lower edge of the page's last visible card.
        QWidget *pageWidget = m_window->findChild<QStackedWidget *>()->currentWidget();
        int bottom = 0;
        for (QWidget *child : pageWidget->findChildren<QWidget *>(Qt::FindDirectChildrenOnly))
            if (!child->isHidden())
                bottom = qMax(bottom, child->mapTo(m_window.get(), QPoint(0, child->height())).y());
        const int height = qMin(m_window->height(), bottom + 40);
        save(m_window->grab(QRect(0, 0, m_window->width(), height)), name);
        m_window->resize(480, 900);
        settle();
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_tmp.isValid());
        m_out = qEnvironmentVariable("COMPASS_SCREENSHOTS");
        if (m_out.isEmpty())
            m_out = m_tmp.path() + QStringLiteral("/shots");
        QVERIFY(QDir().mkpath(m_out));
        Theme::loadFonts();
        Theme::apply(Settings{});
    }

    void cleanupTestCase()
    {
        m_window.reset();
        m_storage.reset();
        m_app.reset();
    }

    void pages()
    {
        openWindow(true);
        shootPage(Page::Home, QStringLiteral("01_home.png"));
        shootPage(Page::Calendar, QStringLiteral("02_calendar.png"));
        shootPage(Page::Tasks, QStringLiteral("03_tasks.png"));
        shootPage(Page::Mood, QStringLiteral("04_mood.png"));
        shootPage(Page::Home, QStringLiteral("05_home_wide.png"), 1000);
    }

    void customHome()
    {
        openWindow(true);
        // A home page built in the editor: schedule, checklist, tasks, a calendar section.
        m_app->modify(AppData::Home, [](Data &d) {
            d.home = {{QLatin1String(HomeLogic::kSchedule), {}},
                      {QLatin1String(HomeLogic::kChecklist), {}},
                      {QLatin1String(HomeLogic::kSection), d.customSections[0].id},
                      {QLatin1String(HomeLogic::kTasks), {}}};
        });
        shootPage(Page::Home, QStringLiteral("13_home_custom.png"));
        m_window->openHomeEditor();
        settle();
        shootCurrent(QStringLiteral("14_home_editor.png"));
        shootPage(Page::Settings, QStringLiteral("15_settings.png"));
        m_window->openSectionBuilder(m_app->data().customSections[1].id);
        settle();
        shootCurrent(QStringLiteral("16_section_builder.png"));
        m_window->openSection(m_app->data().customSections[1].id);
        settle();
        shootCurrent(QStringLiteral("17_section_list.png"));
        m_window->openSection(m_app->data().customSections[0].id);
        settle();
        shootCurrent(QStringLiteral("18_section_calendar.png"));
    }

    void settingsShots()
    {
        openWindow(true);
        open(Page::Settings);
        auto *page = qobject_cast<SettingsPage *>(m_window->currentWidget());
        shootCurrent(QStringLiteral("19_settings.png"));
        page->showGroup(QStringLiteral("customization"));
        settle();
        shootCurrent(QStringLiteral("20_customization.png"));
        page->showGroup(QStringLiteral("help"));
        settle();
        shootCurrent(QStringLiteral("21_help.png"));

        // A custom background image and another accent: what a customized Compass can look like.
        QImage bg(1200, 1600, QImage::Format_RGB32);
        QPainter p(&bg);
        QLinearGradient g(0, 0, 1200, 1600);
        g.setColorAt(0, QColor(0x2A, 0x1E, 0x4A));
        g.setColorAt(1, QColor(0x0E, 0x2A, 0x3A));
        p.fillRect(bg.rect(), g);
        p.setPen(Qt::NoPen);
        for (int i = 0; i < 40; ++i) {   // "stars" at fixed positions so the screenshot is the same on every run
            p.setBrush(QColor(255, 255, 255, 40 + (i * 37) % 120));
            p.drawEllipse(QPoint((i * 397) % 1200, (i * 661) % 1600), 3 + i % 4, 3 + i % 4);
        }
        p.end();
        const QString src = m_tmp.filePath(QStringLiteral("demo-bg.png"));
        bg.save(src);
        page->customization()->setBackgroundFile(src);
        m_app->modify(AppData::Prefs, [](Data &d) {
            d.settings.accent = QStringLiteral("lavender");
            d.settings.bgTone = QStringLiteral("midnight");
            d.settings.mascotType = QStringLiteral("owl");
        });
        settle();
        shootPage(Page::Home, QStringLiteral("22_custom_look.png"), 1000);
        m_app->modify(AppData::Prefs, [](Data &d) { d.settings = Settings{}; });
        settle();
    }

    // Stage 7: wide window, home in two columns, other sections up to 640 px.
    void wideShots()
    {
        openWindow(true);
        m_app->modify(AppData::Home, [](Data &d) {
            d.home = {{QLatin1String(HomeLogic::kTaskOfDay), {}, 0},
                      {QLatin1String(HomeLogic::kCheckin), {}, 1},
                      {QLatin1String(HomeLogic::kTasks), {}, 0},
                      {QLatin1String(HomeLogic::kSchedule), {}, 1},
                      {QLatin1String(HomeLogic::kChecklist), {}, 1},
                      {QLatin1String(HomeLogic::kSection), d.customSections[0].id, 0}};
        });
        settle();
        shootPage(Page::Home, QStringLiteral("23_home_two_columns.png"), 1400);
        shootPage(Page::Tasks, QStringLiteral("24_tasks_wide.png"), 1400);
        m_window->openHomeEditor();
        settle();
        shootCurrent(QStringLiteral("25_home_editor_columns.png"), 1400);
    }

    void sections()
    {
        openWindow(true);
        shootPage(Page::Journal, QStringLiteral("09_journal.png"));
        shootPage(Page::Projects, QStringLiteral("10_projects.png"));
        shootPage(Page::Games, QStringLiteral("11_games.png"));
        shootPage(Page::Media, QStringLiteral("12_media.png"));
    }

    void checkup()
    {
        openWindow(false);
        QVERIFY(m_window->showCheckupIfNeeded());
        settle();
        auto *dlg = m_window->findChild<CheckupDialog *>();
        dlg->sleepChips()->chip(QStringLiteral("6-8"))->click();
        dlg->moodChips()->chip(QStringLiteral("calm"))->click();
        settle();
        save(m_window->grab(), QStringLiteral("06_checkup.png"));
        dlg->close();
        settle();
    }

    void popups()
    {
        openWindow(true);

        // The bell with the overdue list.
        auto *bell = m_window->findChild<BellButton *>();
        bell->click();
        settle();
        QWidget *panel = nullptr;
        for (QWidget *w : QApplication::topLevelWidgets())
            if (qobject_cast<BellPanel *>(w) && w->isVisible())
                panel = w;
        QVERIFY(panel);
        save(panel->grab(), QStringLiteral("07_bell.png"));
        panel->close();
        settle();

        // The date picker for a task in the calendar.
        open(Page::Calendar);
        TaskRow *row = m_window->findChild<CalendarPage *>()->findChild<TaskRow *>();
        QVERIFY(row);
        row->findChild<QPushButton *>(QStringLiteral("DateButton"))->click();
        settle();
        QWidget *picker = nullptr;
        for (QWidget *w : QApplication::topLevelWidgets())
            if (qobject_cast<DatePickerPopup *>(w) && w->isVisible())
                picker = w;
        QVERIFY(picker);
        save(picker->grab(), QStringLiteral("08_date_picker.png"));
        picker->close();
        settle();
    }

    void filesExist()
    {
        const QStringList files = QDir(m_out).entryList({QStringLiteral("*.png")});
        QVERIFY2(files.size() >= 25, qPrintable(files.join(QLatin1Char(' '))));
    }
};

QTEST_MAIN(TestScreenshots)
#include "tst_screenshots.moc"
