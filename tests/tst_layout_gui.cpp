// tst_layout_gui.cpp — stage 7 GUI tests: column width in a wide window, two home columns,
// choosing a column in the editor, resize edges, the about card.

#include "app/Version.h"
#include "core/AppData.h"
#include "core/HomeLogic.h"
#include "core/Storage.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"
#include "ui/WindowResizer.h"
#include "ui/pages/HelpPanel.h"
#include "ui/pages/HomeEditorPage.h"
#include "ui/pages/HomePage.h"

#include <QLabel>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include <memory>

using namespace compass;
namespace H = HomeLogic;

class TestLayoutGui : public QObject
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

    // Content column width is the open page's width (the page fills the column).
    int contentWidth() const { return m_window->currentWidget()->width(); }

    void resizeTo(int w, int h = 860)
    {
        m_window->resize(w, h);
        settle();
    }

    // Left or right home column: the right one has a noticeably larger x.
    bool inRightColumn(QWidget *card) const { return card->mapTo(home(), QPoint(0, 0)).x() > home()->width() / 3; }

    QList<QToolButton *> editorButtons(const QString &name) const
    {
        QList<QToolButton *> out;
        for (QToolButton *b : m_window->currentWidget()->findChildren<QToolButton *>())
            if (!b->isHidden() && b->accessibleName() == name)
                out << b;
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
        m_window->resize(480, 860);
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

    // Narrow window as before: at most 480, one column.
    void narrowStaysNarrow()
    {
        QVERIFY(contentWidth() <= 480);
        QVERIFY(!home()->isTwoColumns());
    }

    // Full screen: home wider than 480 (up to 900), other sections up to 640.
    void wideWidths()
    {
        resizeTo(1400);
        QVERIFY2(contentWidth() > 640 && contentWidth() <= 900, qPrintable(QString::number(contentWidth())));
        QVERIFY(home()->isTwoColumns());

        m_window->switchTo(Page::Tasks);
        settle();
        QVERIFY2(contentWidth() > 480 && contentWidth() <= 640, qPrintable(QString::number(contentWidth())));

        m_window->switchTo(Page::Home);
        settle();
        QVERIFY(contentWidth() > 640);
    }

    // Content centred in the window, menu to its left (not the menu + content pair centred).
    void contentIsCentered()
    {
        for (int w : {1400, 1920}) {
            resizeTo(w);
            for (Page p : {Page::Home, Page::Tasks}) {
                m_window->switchTo(p);
                settle();
                QWidget *page = m_window->currentWidget();
                const int center = page->mapTo(m_window.get(), QPoint(page->width() / 2, 0)).x();
                QVERIFY2(qAbs(center - m_window->width() / 2) <= 12,
                         qPrintable(QStringLiteral("window %1, center %2").arg(w).arg(center)));
            }
        }
    }

    // All widgets in one column (old data without "column"): home is one column
    // of normal section width, cards full width, not half.
    void allInOneColumn()
    {
        m_app->modify(AppData::Home, [](Data &d) {
            for (HomeWidget &w : d.home)
                w.column = 0;
        });
        resizeTo(1400);
        QVERIFY(!home()->usesBothColumns());
        QVERIFY(!home()->isTwoColumns());
        QVERIFY2(contentWidth() <= 640, qPrintable(QString::number(contentWidth())));
        QWidget *tasks = home()->widgetFor(QLatin1String(H::kTasks));
        QVERIFY2(tasks->width() >= home()->width() - 2,
                 qPrintable(QStringLiteral("%1 of %2").arg(tasks->width()).arg(home()->width())));

        // One widget to the right: two columns and a wide home again.
        m_app->modify(AppData::Home, [](Data &d) { H::setColumn(d, 1, 1); });
        settle();
        QVERIFY(home()->usesBothColumns());
        QVERIFY(home()->isTwoColumns());
        QVERIFY(contentWidth() > 640);
    }

    // Medium width: the menu is on the left already, but there is not enough room for two columns.
    void mediumIsOneColumn()
    {
        resizeTo(760);
        QVERIFY(!home()->isTwoColumns());
    }

    // Cards follow the columns from data; when narrowed, everything goes back to one column.
    void cardsFollowColumns()
    {
        resizeTo(1400);
        QWidget *checkin = home()->widgetFor(QLatin1String(H::kCheckin));
        QWidget *tasks = home()->widgetFor(QLatin1String(H::kTasks));
        QVERIFY(checkin && tasks);
        QVERIFY(inRightColumn(checkin));   // check-in is on the right by default
        QVERIFY(!inRightColumn(tasks));

        resizeTo(480);
        QVERIFY(!home()->isTwoColumns());
        QVERIFY(!inRightColumn(checkin));
        QVERIFY(checkin->isVisible());
        QVERIFY(checkin->width() >= home()->width() - 2);   // full width, not half
    }

    // ← → in the editor change the column; the current column's button is disabled.
    void editorColumnButtons()
    {
        resizeTo(1400);
        m_window->openHomeEditor();
        settle();
        QVERIFY(qobject_cast<HomeEditorPage *>(m_window->currentWidget()));

        const int tasksIndex = 2;   // taskOfDay, checkin, tasks
        QCOMPARE(data().home.at(tasksIndex).type, QLatin1String(H::kTasks));
        QList<QToolButton *> rights = editorButtons(QStringLiteral("right column"));
        QList<QToolButton *> lefts = editorButtons(QStringLiteral("left column"));
        QCOMPARE(rights.size(), data().home.size());
        QVERIFY(!lefts.at(tasksIndex)->isEnabled());   // tasks are already on the left
        QVERIFY(rights.at(tasksIndex)->isEnabled());

        rights.at(tasksIndex)->click();
        settle();
        QCOMPARE(data().home.at(tasksIndex).column, 1);
        QVERIFY(!editorButtons(QStringLiteral("right column")).at(tasksIndex)->isEnabled());

        m_window->switchTo(Page::Home);
        settle();
        QVERIFY(inRightColumn(home()->widgetFor(QLatin1String(H::kTasks))));
    }

    // The column is saved to data.json and read back.
    void columnSurvivesSave()
    {
        m_app->modify(AppData::Home, [](Data &d) { H::setColumn(d, 0, 1); });
        QVERIFY(m_storage->saveNow());
        AppData other;
        Storage reload(&other, m_dir->path());
        reload.load();
        QCOMPARE(other.data().home.at(0).column, 1);
    }

    // Resize edges: corners are two edges, the middle is none.
    void resizerEdges()
    {
        const QSize s(500, 400);
        QCOMPARE(WindowResizer::edgesAt({250, 200}, s), Qt::Edges());
        QCOMPARE(WindowResizer::edgesAt({2, 200}, s), Qt::Edges(Qt::LeftEdge));
        QCOMPARE(WindowResizer::edgesAt({497, 200}, s), Qt::Edges(Qt::RightEdge));
        QCOMPARE(WindowResizer::edgesAt({250, 1}, s), Qt::Edges(Qt::TopEdge));
        QCOMPARE(WindowResizer::edgesAt({250, 399}, s), Qt::Edges(Qt::BottomEdge));
        QCOMPARE(WindowResizer::edgesAt({0, 0}, s), Qt::LeftEdge | Qt::TopEdge);
        QCOMPARE(WindowResizer::edgesAt({499, 399}, s), Qt::RightEdge | Qt::BottomEdge);
        QCOMPARE(WindowResizer::edgesAt({6, 6}, s), Qt::Edges());   // just past the 6 px band

        QCOMPARE(WindowResizer::cursorFor(Qt::LeftEdge | Qt::TopEdge), Qt::SizeFDiagCursor);
        QCOMPARE(WindowResizer::cursorFor(Qt::RightEdge | Qt::TopEdge), Qt::SizeBDiagCursor);
        QCOMPARE(WindowResizer::cursorFor(Qt::BottomEdge), Qt::SizeVerCursor);
        QCOMPARE(WindowResizer::cursorFor(Qt::LeftEdge), Qt::SizeHorCursor);
        QCOMPARE(WindowResizer::cursorFor({}), Qt::ArrowCursor);
    }

    // Mouse moves at an edge change the cursor; a maximized window doesn't resize.
    void resizerHover()
    {
        WindowResizer *r = m_window->resizer();
        QVERIFY(r);
        QWindow *win = m_window->windowHandle();
        QTest::mouseMove(win, QPoint(m_window->width() - 2, 300));
        settle();
        QCOMPARE(r->hoveredEdges(), Qt::Edges(Qt::RightEdge));
        QVERIFY(QApplication::overrideCursor());

        QTest::mouseMove(win, QPoint(m_window->width() / 2, 300));
        settle();
        QCOMPARE(r->hoveredEdges(), Qt::Edges());
        QVERIFY(!QApplication::overrideCursor());

        m_window->showMaximized();
        settle();
        QTest::mouseMove(win, QPoint(2, 300));
        settle();
        QCOMPARE(r->hoveredEdges(), Qt::Edges());
    }

    // About shows the version from CMake.
    void aboutShowsVersion()
    {
        HelpPanel help;
        auto *version = help.findChild<QLabel *>(QStringLiteral("AboutVersion"));
        QVERIFY(version);
        QVERIFY(version->text().endsWith(QLatin1String(COMPASS_VERSION)));
        QCOMPARE(QCoreApplication::applicationVersion().isEmpty() ||
                     QCoreApplication::applicationVersion() == QLatin1String(COMPASS_VERSION),
                 true);
        QCOMPARE(QStringLiteral(COMPASS_VERSION), QStringLiteral("1.0.0"));
    }
};

QTEST_MAIN(TestLayoutGui)
#include "tst_layout_gui.moc"
