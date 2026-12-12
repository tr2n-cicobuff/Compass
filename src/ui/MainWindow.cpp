// MainWindow.cpp

#include "MainWindow.h"

#include "Header.h"
#include "Sidebar.h"
#include "Theme.h"
#include "TitleBar.h"
#include "core/AppData.h"
#include "core/Storage.h"
#include "core/MoodStats.h"
#include "core/TaskLogic.h"
#include "dialogs/CheckupDialog.h"
#include "pages/CalendarPage.h"
#include "pages/PageBase.h"
#include "pages/HomePage.h"
#include "pages/JournalPage.h"
#include "pages/MoodPage.h"
#include "pages/ProjectsPage.h"
#include "pages/ReviewsPage.h"
#include "pages/PlaceholderPage.h"
#include "pages/TasksPage.h"

#include <QBoxLayout>
#include <QCloseEvent>
#include <QFile>
#include <QGraphicsDropShadowEffect>
#include <QGuiApplication>
#include <QLabel>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>

namespace compass {

namespace {

constexpr int kWideFrom = 700;       // from this width the menu goes to the left (like @media in HTML)
constexpr int kContentMaxWidth = 480;

// Hard text shadow without blur, like text-shadow in HTML.
void addTextShadow(QWidget *w, int offset)
{
    auto *shadow = new QGraphicsDropShadowEffect(w);
    shadow->setBlurRadius(0);
    shadow->setOffset(offset, offset);
    shadow->setColor(Theme::palette().ink);
    w->setGraphicsEffect(shadow);
}

} // namespace

MainWindow::MainWindow(AppData *app, Storage *storage, QWidget *parent)
    : QWidget(parent, Qt::Window | Qt::FramelessWindowHint)
    , m_app(app)
    , m_storage(storage)
{
    setObjectName(QStringLiteral("Central"));
    setAttribute(Qt::WA_StyledBackground);
    setWindowTitle(QStringLiteral("Compass"));
    setMinimumSize(380, 560);

    m_titleBar = new TitleBar(this);

    // ---- left (or top) column: logo and menu ----
    m_sideColumn = new QWidget;
    auto *brand = new QLabel(QStringLiteral("compass"), m_sideColumn);
    brand->setObjectName(QStringLiteral("Brand"));
    brand->setFont(Theme::pixel(14));
    brand->setAlignment(Qt::AlignCenter);
    addTextShadow(brand, 1);
    m_sidebar = new Sidebar(m_sideColumn);
    auto *sideLayout = new QVBoxLayout(m_sideColumn);
    sideLayout->setSpacing(8);
    sideLayout->addWidget(brand);
    sideLayout->addWidget(m_sidebar);
    // The menu column does not stretch vertically: spare space goes below the page.
    m_sideColumn->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

    // ---- content column ----
    auto *content = new QWidget;
    content->setObjectName(QStringLiteral("Content"));
    m_content = content;

    // Mascot phrases: a custom file in the data folder (if phrases.json is placed there),
    // otherwise the built-in one.
    const QString customPhrases = m_storage->dir() + QStringLiteral("/phrases.json");
    m_phrases = Phrases::load(QFile::exists(customPhrases) ? customPhrases : QStringLiteral(":/phrases.json"));
    m_header = new Header(m_app, &m_phrases, content);

    m_title = new QLabel(content);
    m_title->setObjectName(QStringLiteral("PageTitle"));
    m_title->setFont(Theme::pixel(18));
    addTextShadow(m_title, 2);

    m_error = new QLabel(content);
    m_error->setObjectName(QStringLiteral("ErrorText"));
    m_error->setWordWrap(true);
    m_error->hide();

    m_stack = new QStackedWidget(content);

    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(20, 18, 20, 40);
    contentLayout->setSpacing(0);
    contentLayout->addWidget(m_header);
    contentLayout->addSpacing(6);
    contentLayout->addWidget(m_title);
    contentLayout->addSpacing(8);
    contentLayout->addWidget(m_error);
    contentLayout->addSpacing(14);
    contentLayout->addWidget(m_stack);
    contentLayout->addStretch();

    // ---- Shell: menu + content, inside the scroll area ----
    auto *shell = new QWidget;
    shell->setObjectName(QStringLiteral("Shell"));
    m_shellLayout = new QVBoxLayout(shell);
    m_shellLayout->setContentsMargins(0, 0, 0, 0);
    m_shellLayout->setSpacing(0);

    m_rowLayout = new QHBoxLayout;
    m_rowLayout->setContentsMargins(0, 0, 0, 0);
    m_rowLayout->setSpacing(0);
    // The content width is set manually (updateContentWidth), and the side spacers
    // split the rest evenly, centring the row.
    m_rowLayout->addStretch(1);
    m_rowLayout->addWidget(content, 0, Qt::AlignTop);
    m_rowLayout->addStretch(1);
    m_shellLayout->addLayout(m_rowLayout);
    m_shellLayout->addStretch();

    m_scroll = new QScrollArea(this);
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setWidget(shell);
    // Get notified of every viewport width change (including when a scrollbar appears).
    m_scroll->viewport()->installEventFilter(this);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(m_titleBar);
    root->addWidget(m_scroll);

    connect(m_sidebar, &Sidebar::pageRequested, this, &MainWindow::switchTo);
    connect(m_storage, &Storage::saveFailed, this, &MainWindow::showSaveError);

    // Every 15 seconds: refresh the header (the bell depends on time), remove done
    // tasks older than a day, and rebuild pages if a new day has started.
    m_today = QDate::currentDate();
    m_tick.setInterval(15 * 1000);
    connect(&m_tick, &QTimer::timeout, this, &MainWindow::onTick);
    m_tick.start();
    removeExpiredTasks();

    m_layoutReady = true;
    restoreWindowState();
    updateLayoutMode();
    switchTo(Page::Home);
}

QWidget *MainWindow::page(Page p)
{
    QWidget *&slot = m_pages[static_cast<int>(p)];  // reference to the array slot
    if (!slot) {
        switch (p) {
        case Page::Home:     slot = new HomePage(m_app); break;
        case Page::Tasks:    slot = new TasksPage(m_app); break;
        case Page::Calendar: slot = new CalendarPage(m_app); break;
        case Page::Mood:     slot = new MoodPage(m_app); break;
        case Page::Games:    slot = new ReviewsPage(ReviewLogic::Kind::Games, m_app, m_storage->imagesDir()); break;
        case Page::Media:    slot = new ReviewsPage(ReviewLogic::Kind::Media, m_app, m_storage->imagesDir()); break;
        case Page::Projects: slot = new ProjectsPage(m_app); break;
        case Page::Journal:  slot = new JournalPage(m_app); break;
        default:             slot = new PlaceholderPage; break;   // sections from later stages
        }
        m_stack->addWidget(slot);
    }
    return slot;
}

void MainWindow::removeExpiredTasks()
{
    // Check first: if there is nothing to remove, leave the data alone and don't trigger a save.
    const QDateTime now = QDateTime::currentDateTime();
    if (TaskLogic::hasExpiredDone(m_app->data(), now))
        m_app->modify(AppData::Tasks, [&](Data &d) { TaskLogic::removeExpiredDone(d, now); });
    // Mood check-ins older than two weeks are no longer needed either.
    if (MoodStats::hasOld(m_app->data(), now))
        m_app->modify(AppData::Checkins, [&](Data &d) { MoodStats::removeOld(d, now); });
}

bool MainWindow::showCheckupIfNeeded()
{
    if (!MoodStats::onDay(m_app->data(), QDate::currentDate()).isEmpty())
        return false;
    auto *dialog = new CheckupDialog(m_app, this);
    dialog->show();
    return true;
}

void MainWindow::onTick()
{
    removeExpiredTasks();
    m_header->refresh();
    const QDate today = QDate::currentDate();
    if (today != m_today) {
        // New day: "today" in the calendar, tasks snoozed until today, etc. — recompute everything.
        m_today = today;
        for (QWidget *w : m_pages) {
            if (auto *pageBase = qobject_cast<PageBase *>(w))
                pageBase->refresh();
        }
    }
}

void MainWindow::switchTo(Page p)
{
    QWidget *w = page(p);

    // By default QStackedWidget is as tall as its tallest page. So that a short
    // page does not leave empty space at the bottom of the scroll area, hidden pages
    // get an Ignored size policy and the visible one takes as much as it needs.
    for (QWidget *other : m_pages) {
        if (other)
            other->setSizePolicy(QSizePolicy::Preferred, other == w ? QSizePolicy::Preferred : QSizePolicy::Ignored);
    }
    m_stack->setCurrentWidget(w);

    m_current = p;
    m_sidebar->setCurrent(p);
    m_title->setText(QString::fromUtf8(pageInfo(p).title));
    m_scroll->verticalScrollBar()->setValue(0);
}

void MainWindow::showSaveError(const QString &error)
{
    m_error->setText(tr("Could not save: %1").arg(error));
    m_error->show();
}

void MainWindow::updateLayoutMode()
{
    if (!m_layoutReady)
        return;
    const bool wide = width() >= kWideFrom;
    if (wide == m_wide && m_sideColumn->parentWidget())
        return;
    m_wide = wide;

    // Move the menu column from one place to the other. removeWidget only
    // takes it out of the layout; the widget itself stays alive.
    m_shellLayout->removeWidget(m_sideColumn);
    m_rowLayout->removeWidget(m_sideColumn);

    auto *sideLayout = static_cast<QBoxLayout *>(m_sideColumn->layout());
    if (wide) {
        m_sidebar->setMode(Sidebar::Mode::Vertical);
        sideLayout->setContentsMargins(16, 24, 0, 24);
        m_rowLayout->insertWidget(1, m_sideColumn, 0, Qt::AlignTop);
    } else {
        m_sidebar->setMode(Sidebar::Mode::Horizontal);
        sideLayout->setContentsMargins(12, 12, 12, 0);
        m_shellLayout->insertWidget(0, m_sideColumn);
    }
    m_sideColumn->show();
    updateContentWidth();
}

void MainWindow::updateContentWidth()
{
    // Content is at most 480 px and no wider than the free space (minus the menu column in a wide window).
    int available = m_scroll->viewport()->width();
    if (m_wide)
        available -= m_sideColumn->sizeHint().width();
    const int w = qBound(200, available, kContentMaxWidth);
    if (m_content->width() != w || m_content->minimumWidth() != w)
        m_content->setFixedWidth(w);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_scroll->viewport() && event->type() == QEvent::Resize)
        updateContentWidth();
    return QWidget::eventFilter(watched, event);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateLayoutMode();
}

void MainWindow::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::WindowStateChange)
        m_titleBar->setMaximized(isMaximized());
    QWidget::changeEvent(event);
}

QString MainWindow::settingsFile() const
{
    return m_storage->dir() + QStringLiteral("/window.ini");
}

void MainWindow::restoreWindowState()
{
    QSettings ini(settingsFile(), QSettings::IniFormat);
    const QByteArray geometry = ini.value(QStringLiteral("geometry")).toByteArray();
    if (geometry.isEmpty() || !restoreGeometry(geometry)) {
        // First run: 480×820 centred on screen (smaller if the screen is short).
        const QRect screen = QGuiApplication::primaryScreen()->availableGeometry();
        const QSize size(480, qMin(820, screen.height() - 40));
        resize(size);
        move(screen.center() - QPoint(size.width() / 2, size.height() / 2));
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    QSettings ini(settingsFile(), QSettings::IniFormat);
    ini.setValue(QStringLiteral("geometry"), saveGeometry());
    QWidget::closeEvent(event);
}

} // namespace compass
