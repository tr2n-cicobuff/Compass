// tst_mainwindow.cpp — GUI tests for the main window.
//
// The test creates a real window but renders it in memory (offscreen platform)
// and clicks buttons via QTest::mouseClick, just like a manual check would.
// Data goes to a temporary folder; the real data.json is never touched.

#include "core/AppData.h"
#include "core/Storage.h"
#include "ui/MainWindow.h"
#include "ui/Sidebar.h"
#include "ui/Theme.h"

#include <QFile>
#include <QLabel>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include <memory>

using namespace compass;

class TestMainWindow : public QObject
{
    Q_OBJECT

private:
    // Everything one window needs. Recreated for every test (init)
    // so tests do not affect each other.
    std::unique_ptr<QTemporaryDir> m_dir;
    std::unique_ptr<AppData> m_app;
    std::unique_ptr<Storage> m_storage;
    std::unique_ptr<MainWindow> m_window;

    NavButton *nav(const char *key) const
    {
        return m_window->findChild<NavButton *>(QStringLiteral("nav_") + QLatin1String(key));
    }
    QString title() const
    {
        return m_window->findChild<QLabel *>(QStringLiteral("PageTitle"))->text();
    }
    QStackedWidget *stack() const { return m_window->findChild<QStackedWidget *>(); }
    Sidebar *sidebar() const { return m_window->findChild<Sidebar *>(); }

    void openWindow(QSize size = QSize(480, 820))
    {
        m_window = std::make_unique<MainWindow>(m_app.get(), m_storage.get());
        m_window->resize(size);
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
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
        openWindow();
    }

    void cleanup()
    {
        m_window.reset();
        m_storage.reset();
        m_app.reset();
        m_dir.reset();
    }

    // --- navigation ---

    void startsOnHome()
    {
        QCOMPARE(m_window->currentPage(), Page::Home);
        QCOMPARE(title(), QStringLiteral("home"));
        QVERIFY(nav("main")->isChecked());
    }

    void everyMenuButtonOpensItsPage()
    {
        for (int i = 0; i < kPageCount; ++i) {
            const PageInfo &info = kPages[i];
            NavButton *button = nav(info.key);
            QVERIFY2(button, info.key);
            QTest::mouseClick(button, Qt::LeftButton);

            QCOMPARE(m_window->currentPage(), static_cast<Page>(i));
            QCOMPARE(title(), QString::fromUtf8(info.title));
            QVERIFY(button->isChecked());
            // Exactly one button is highlighted.
            int checked = 0;
            for (NavButton *b : m_window->findChildren<NavButton *>())
                checked += b->isChecked();
            QCOMPARE(checked, 1);
        }
    }

    void pagesAreCreatedLazily()
    {
        QCOMPARE(stack()->count(), 1);                     // only home at startup
        QTest::mouseClick(nav("tasks"), Qt::LeftButton);
        QTest::mouseClick(nav("journal"), Qt::LeftButton);
        QCOMPARE(stack()->count(), 3);
        QTest::mouseClick(nav("tasks"), Qt::LeftButton);   // revisiting does not create a new page
        QTest::mouseClick(nav("main"), Qt::LeftButton);
        QCOMPARE(stack()->count(), 3);
    }

    // --- menu on top / on the left ---

    void narrowWindowPutsMenuOnTop()
    {
        QCOMPARE(sidebar()->mode(), Sidebar::Mode::Horizontal);
        // The menu is above the section title.
        const QLabel *t = m_window->findChild<QLabel *>(QStringLiteral("PageTitle"));
        QVERIFY(sidebar()->mapTo(m_window.get(), QPoint(0, sidebar()->height())).y()
                <= t->mapTo(m_window.get(), QPoint(0, 0)).y());
    }

    void wideWindowPutsMenuOnLeft()
    {
        m_window->resize(1000, 800);
        QCOMPARE(sidebar()->mode(), Sidebar::Mode::Vertical);
        const QLabel *t = m_window->findChild<QLabel *>(QStringLiteral("PageTitle"));
        QVERIFY(sidebar()->mapTo(m_window.get(), QPoint(sidebar()->width(), 0)).x()
                <= t->mapTo(m_window.get(), QPoint(0, 0)).x());

        m_window->resize(480, 820);   // and back
        QCOMPARE(sidebar()->mode(), Sidebar::Mode::Horizontal);
    }

    void menuButtonsFitAndDoNotOverlap_data()
    {
        QTest::addColumn<int>("width");
        QTest::newRow("narrow 380") << 380;
        QTest::newRow("narrow 480") << 480;
        QTest::newRow("narrow 690") << 690;
        QTest::newRow("wide 900") << 900;
    }

    void menuButtonsFitAndDoNotOverlap()
    {
        QFETCH(int, width);
        m_window->resize(width, 820);
        const QRect area = sidebar()->rect();
        const QList<NavButton *> buttons = sidebar()->findChildren<NavButton *>();
        QCOMPARE(buttons.size(), kPageCount);
        for (int i = 0; i < buttons.size(); ++i) {
            QVERIFY2(area.contains(buttons[i]->geometry()), qPrintable(buttons[i]->objectName()));
            QVERIFY(buttons[i]->width() >= buttons[i]->sizeHint().width() || sidebar()->mode() == Sidebar::Mode::Vertical);
            for (int j = i + 1; j < buttons.size(); ++j)
                QVERIFY2(!buttons[i]->geometry().intersects(buttons[j]->geometry()),
                         qPrintable(buttons[i]->objectName() + QLatin1String(" / ") + buttons[j]->objectName()));
        }
    }

    void hiddenSectionDisappearsFromMenu()
    {
        sidebar()->setHidden(Page::Games, true);
        QVERIFY(nav("games")->isHidden());
        sidebar()->setHidden(Page::Games, false);
        QVERIFY(!nav("games")->isHidden());
    }

    // --- window ---

    void closeButtonClosesWindow()
    {
        QToolButton *close = nullptr;
        for (QToolButton *b : m_window->findChildren<QToolButton *>())
            if (b->accessibleName() == QLatin1String("close"))
                close = b;
        QVERIFY(close);
        QTest::mouseClick(close, Qt::LeftButton);
        QVERIFY(!m_window->isVisible());
    }

    void windowSizeIsRememberedAfterClose()
    {
        m_window->resize(560, 700);
        m_window->close();
        QVERIFY(QFile::exists(m_dir->path() + QStringLiteral("/window.ini")));

        m_window.reset();
        m_window = std::make_unique<MainWindow>(m_app.get(), m_storage.get());
        QCOMPARE(m_window->size(), QSize(560, 700));
    }

    void saveErrorIsShown()
    {
        auto *error = m_window->findChild<QLabel *>(QStringLiteral("ErrorText"));
        QVERIFY(error->isHidden());
        emit m_storage->saveFailed(QStringLiteral("disk is full"));
        QVERIFY(!error->isHidden());
        QVERIFY(error->text().contains(QLatin1String("disk is full")));
    }
};

QTEST_MAIN(TestMainWindow)
#include "tst_mainwindow.moc"
