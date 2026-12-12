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
#include "core/ImageStore.h"
#include "core/NotifyLogic.h"
#include "core/SectionLogic.h"
#include "WindowResizer.h"
#include "system/Tray.h"
#include "widgets/MascotWidget.h"
#include "pages/CalendarPage.h"
#include "pages/CustomSectionPage.h"
#include "pages/HomeEditorPage.h"
#include "pages/SectionBuilderPage.h"
#include "pages/SettingsPage.h"
#include "pages/PageBase.h"
#include "pages/HomePage.h"
#include "pages/JournalPage.h"
#include "pages/MoodPage.h"
#include "pages/ProjectsPage.h"
#include "pages/ReviewsPage.h"
#include "pages/PlaceholderPage.h"
#include "pages/TasksPage.h"

#include <QApplication>
#include <QBoxLayout>
#include <QCloseEvent>
#include <QFile>
#include <QGraphicsDropShadowEffect>
#include <QGuiApplication>
#include <QLabel>
#include <QPainter>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>

namespace compass {

namespace {

constexpr int kWideFrom = 700;       // from this width the menu goes to the left (like @media in HTML)
// Content column width: 480 in a narrow window; in a wide one, home up to 900 (two columns)
// and other sections up to 640, since longer task and journal lines are harder to read.
constexpr int kNarrowMaxWidth = 480;
constexpr int kHomeMaxWidth = 900;
constexpr int kPageMaxWidth = 640;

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
    // Counterweight to the menu on the right: an empty widget as wide as the menu column, so the content sits
    // in the centre of the window with the menu to its left (instead of centring the menu + content pair).
    m_balance = new QWidget;
    m_balance->hide();
    m_rowLayout->addWidget(m_balance);
    m_rowLayout->addStretch(1);
    m_shellLayout->addLayout(m_rowLayout);
    m_shellLayout->addStretch();

    m_scroll = new QScrollArea(this);
    m_scroll->viewport()->setAutoFillBackground(false);   // the window background (and image) shows through the scroll area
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
    connect(m_sidebar, &Sidebar::sectionRequested, this, &MainWindow::openSection);

    // ---- tray and notifications ----
    m_tray = new Tray(this);
    connect(m_tray, &Tray::openRequested, this, &MainWindow::showFromTray);
    connect(m_tray, &Tray::quitRequested, this, &MainWindow::quitApp);
    m_lastNotifyCheck = QDateTime::currentDateTime();   // no reminders for old deadlines after start-up

    // Settings changed (by hand or after an import): repaint the window right away.
    connect(m_app, &AppData::changed, this, [this](AppData::Parts parts) {
        if (parts & AppData::Prefs)
            applySettings();
    });
    // Custom sections added, renamed or deleted: update the menu and pages.
    connect(m_app, &AppData::changed, this, [this](AppData::Parts parts) {
        if (parts & AppData::Sections)
            syncSections();
    });
    syncSections();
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
    applySettings();                       // hidden sections and background image from the saved settings
    m_resizer = new WindowResizer(this);   // edge resizing (a frameless window has none of its own)
    updateLayoutMode();
    switchTo(Page::Home);
}

QWidget *MainWindow::page(Page p)
{
    if (static_cast<int>(p) < 0 || p >= Page::Count)   // custom section buttons are Page::Count and must not get here
        p = Page::Home;
    QWidget *&slot = m_pages[static_cast<int>(p)];  // reference to the array slot
    if (!slot) {
        switch (p) {
        case Page::Home: {
            auto *home = new HomePage(m_app);
            connect(home, &HomePage::editRequested, this, &MainWindow::openHomeEditor);
            connect(home, &HomePage::sectionRequested, this, &MainWindow::openSection);
            connect(home, &HomePage::calendarRequested, this, &MainWindow::openCalendarOn);
            connect(home, &HomePage::columnsChanged, this, &MainWindow::updateContentWidth);
            slot = home;
            break;
        }
        case Page::Tasks:    slot = new TasksPage(m_app); break;
        case Page::Calendar: slot = new CalendarPage(m_app); break;
        case Page::Mood:     slot = new MoodPage(m_app); break;
        case Page::Games:    slot = new ReviewsPage(ReviewLogic::Kind::Games, m_app, m_storage->imagesDir()); break;
        case Page::Media:    slot = new ReviewsPage(ReviewLogic::Kind::Media, m_app, m_storage->imagesDir()); break;
        case Page::Projects: slot = new ProjectsPage(m_app); break;
        case Page::Journal:  slot = new JournalPage(m_app); break;
        case Page::Settings: {
            auto *settings = new SettingsPage(m_app, m_storage);
            settings->setTrayAvailable(m_tray->available());
            connect(settings, &SettingsPage::testNotificationRequested, this, [this] {
                m_tray->notify(QStringLiteral("Compass: test"),
                               QStringLiteral("If you can see this notification, everything works!"));
            });
            connect(settings, &SettingsPage::newSectionRequested, this, [this] { openSectionBuilder(QString()); });
            connect(settings, &SettingsPage::editSectionRequested, this, &MainWindow::openSectionBuilder);
            slot = settings;
            break;
        }
        default:             slot = new PlaceholderPage; break;   // sections from later stages
        }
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
    checkNotifications(QDateTime::currentDateTime());
    removeExpiredTasks();
    m_header->refresh();
    const QDate today = QDate::currentDate();
    if (today != m_today) {
        // New day: "today" in the calendar, tasks snoozed until today, etc. — recompute everything.
        m_today = today;
        for (int i = 0; i < m_stack->count(); ++i) {
            if (auto *pageBase = qobject_cast<PageBase *>(m_stack->widget(i)))
                pageBase->refresh();
        }
    }
}

void MainWindow::switchTo(Page p)
{
    m_current = p;
    m_currentSection.clear();
    showScreen(page(p), QString::fromUtf8(pageInfo(p).title));
    m_sidebar->setCurrent(p);
}

void MainWindow::showScreen(QWidget *w, const QString &title)
{
    if (m_stack->indexOf(w) < 0)
        m_stack->addWidget(w);
    // By default QStackedWidget is as tall as its tallest page. So that a short
    // page does not leave empty space at the bottom of the scroll area, hidden pages
    // get an Ignored size policy and the visible one takes as much as it needs.
    for (int i = 0; i < m_stack->count(); ++i) {
        QWidget *other = m_stack->widget(i);
        other->setSizePolicy(QSizePolicy::Preferred, other == w ? QSizePolicy::Preferred : QSizePolicy::Ignored);
    }
    m_stack->setCurrentWidget(w);
    updateContentWidth();   // in a wide window home has a wider column than other sections
    m_title->setText(title);
    m_scroll->verticalScrollBar()->setValue(0);
}

QWidget *MainWindow::currentWidget() const
{
    return m_stack->currentWidget();
}

void MainWindow::openSection(const QString &sectionId)
{
    const CustomSection *s = SectionLogic::find(m_app->data(), sectionId);
    if (!s)
        return;
    QWidget *&slot = m_sectionPages[sectionId];
    if (!slot)
        slot = new CustomSectionPage(m_app, sectionId);
    m_currentSection = sectionId;
    showScreen(slot, s->name);
    m_sidebar->setCurrentSection(sectionId);
}

void MainWindow::openHomeEditor()
{
    if (!m_homeEditor) {
        auto *editor = new HomeEditorPage(m_app);
        connect(editor, &HomeEditorPage::done, this, [this] { switchTo(Page::Home); });
        m_homeEditor = editor;
    }
    m_currentSection.clear();
    showScreen(m_homeEditor, QStringLiteral("customize home"));
    m_sidebar->setCurrent(Page::Home);   // home stays highlighted in the menu
}

void MainWindow::openSectionBuilder(const QString &sectionId)
{
    if (!m_builder) {
        m_builder = new SectionBuilderPage(m_app);
        connect(m_builder, &SectionBuilderPage::finished, this, [this] { switchTo(Page::Settings); });
    }
    m_builder->open(sectionId);
    m_currentSection.clear();
    showScreen(m_builder, m_builder->title());
    m_sidebar->setCurrent(Page::Settings);
}

void MainWindow::openCalendarOn(const QDate &date)
{
    switchTo(Page::Calendar);   // on show the calendar jumps to today…
    if (auto *calendar = qobject_cast<CalendarPage *>(m_pages[static_cast<int>(Page::Calendar)]))
        calendar->selectDate(date);   // …and then to the requested day
}

void MainWindow::syncSections()
{
    const Data &d = m_app->data();
    QList<Sidebar::SectionButton> buttons;
    buttons.reserve(d.customSections.size());
    for (const CustomSection &s : d.customSections)
        buttons.append({s.id, s.icon, s.name});
    m_sidebar->setSections(buttons);

    // Pages of deleted sections are no longer needed.
    for (auto it = m_sectionPages.begin(); it != m_sectionPages.end();) {
        if (SectionLogic::find(d, it.key())) {
            ++it;
            continue;
        }
        QWidget *gone = it.value();
        const bool wasOpen = it.key() == m_currentSection;
        it = m_sectionPages.erase(it);
        if (gone) {
            m_stack->removeWidget(gone);
            gone->deleteLater();
        }
        if (wasOpen)
            switchTo(Page::Home);
    }
    // The open section may have been renamed: update the title and highlight.
    if (const CustomSection *s = m_currentSection.isEmpty() ? nullptr : SectionLogic::find(d, m_currentSection)) {
        m_title->setText(s->name);
        m_sidebar->setCurrentSection(s->id);
    }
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
    // Content is no wider than the limit and the free space (minus the menu column in a wide window).
    const int viewport = m_scroll->viewport()->width();
    const int side = m_wide ? m_sideColumn->sizeHint().width() : 0;
    // Wide home (900) only when widgets are in both columns.
    auto *home = qobject_cast<HomePage *>(m_stack->currentWidget());
    const int limit = !m_wide ? kNarrowMaxWidth : (home && home->usesBothColumns()) ? kHomeMaxWidth : kPageMaxWidth;
    const int w = qBound(200, viewport - side, limit);
    if (m_content->width() != w || m_content->minimumWidth() != w)
        m_content->setFixedWidth(w);
    // The right counterweight takes what fits, up to the menu width. When space is short it shrinks
    // first, so the content shifts right instead of getting narrower.
    const int balance = m_wide ? qBound(0, viewport - side - w, side) : 0;
    m_balance->setFixedWidth(balance);
    m_balance->setVisible(balance > 0);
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
    // "keep running in the tray": the close button only hides the window, the app keeps running
    // (and keeps sending reminders). Quit from the tray icon menu.
    if (!m_quitting && m_app->data().settings.closeToTray && m_tray->available()) {
        hide();
        event->ignore();
        if (!m_trayHintShown) {
            m_trayHintShown = true;
            m_tray->notify(QStringLiteral("Compass is still running"),
                           QStringLiteral("It's in the tray. Right-click the icon to quit."));
        }
        return;
    }
    QWidget::closeEvent(event);
    qApp->quit();   // the window is really closed: the app quits even if there is a tray
}

void MainWindow::checkNotifications(const QDateTime &now)
{
    const QDateTime from = m_lastNotifyCheck;
    m_lastNotifyCheck = now;
    if (!m_app->data().settings.notificationsEnabled)
        return;
    for (const NotifyLogic::Reminder &r : NotifyLogic::due(m_app->data(), from, now))
        m_tray->notify(r.title, r.body);
}

void MainWindow::showFromTray()
{
    show();
    if (isMinimized())
        showNormal();
    raise();
    activateWindow();
}

void MainWindow::quitApp()
{
    m_quitting = true;
    close();
}

void MainWindow::applySettings()
{
    const Settings &s = m_app->data().settings;
    Theme::apply(s);   // new style for the whole app: widgets repaint themselves
    m_header->mascot()->setFromSettings(s);
    // Some colours are baked into text when pages are built (check-in rows, energy dots),
    // so those pages are rebuilt: the visible one now, the others when opened.
    for (int i = 0; i < m_stack->count(); ++i) {
        if (auto *pageBase = qobject_cast<PageBase *>(m_stack->widget(i)))
            pageBase->refresh();
    }

    // Hidden menu sections. If the open one was hidden, go to home.
    for (int i = 0; i < kPageCount; ++i) {
        const PageInfo &info = kPages[i];
        if (info.hideable)
            m_sidebar->setHidden(static_cast<Page>(i), s.hiddenSections.contains(QLatin1String(info.key)));
    }
    if (m_currentSection.isEmpty() && m_stack->currentWidget() == m_pages[static_cast<int>(m_current)]
        && s.hiddenSections.contains(QLatin1String(pageInfo(m_current).key)))
        switchTo(Page::Home);

    // Custom background image: read the file only if it changed.
    if (s.background != m_backgroundFile) {
        m_backgroundFile = s.background;
        m_background = s.background.isEmpty() ? QPixmap()
                                              : QPixmap(ImageStore::path(s.background, m_storage->imagesDir()));
        m_backgroundScaled = QPixmap();
    }
    update();
}

void MainWindow::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);   // background from the style sheet (#Central)
    if (m_background.isNull())
        return;
    QPainter p(this);
    const QRect area = rect().adjusted(0, m_titleBar->height(), 0, 0);
    if (m_backgroundScaled.size() != area.size()) {
        // Like background-size: cover: fill everything, crop the rest around the centre.
        const QPixmap scaled = m_background.scaled(area.size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        m_backgroundScaled = scaled.copy((scaled.width() - area.width()) / 2, (scaled.height() - area.height()) / 2,
                                         area.width(), area.height());
    }
    p.drawPixmap(area.topLeft(), m_backgroundScaled);
    // Veil in the background colour: the image shows, the text stays readable.
    QColor veil = Theme::palette().bg;
    veil.setAlpha(190);
    p.fillRect(area, veil);
}

} // namespace compass
