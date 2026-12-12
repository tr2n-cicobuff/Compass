// MainWindow.h — main window: custom title bar, section menu and the current page.
//
// Structure:
//   TitleBar (bar with window buttons)
//   QScrollArea (everything except the bar scrolls)
//     └ Shell
//         ├ [menu on top — narrow window]
//         └ row: [spacer] [menu on the left — wide window] [Content] [spacer]
//                                                       ├ section title
//                                                       ├ save error line
//                                                       └ QStackedWidget with pages
//
// Pages are created lazily when a section is first opened, not all at startup.

#pragma once

#include "Pages.h"
#include "core/Phrases.h"

#include <QDate>
#include <QDateTime>
#include <QPixmap>
#include <QHash>
#include <QTimer>
#include <QWidget>

#include <array>

class QBoxLayout;
class QLabel;
class QScrollArea;
class QStackedWidget;

namespace compass {

class AppData;
class Header;
class Sidebar;
class Storage;
class TitleBar;

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    MainWindow(AppData *app, Storage *storage, QWidget *parent = nullptr);

    void switchTo(Page page);
    void openSection(const QString &sectionId);      // custom section
    void openHomeEditor();                           // «customize home»
    void openSectionBuilder(const QString &sectionId); // the builder (empty means a new section)
    void openCalendarOn(const QDate &date);          // the calendar opened on this day
    // Morning check-up over the window if there are no check-ins today. Returns true if shown.
    bool showCheckupIfNeeded();
    Page currentPage() const { return m_current; }
    QWidget *currentWidget() const;                  // what is open now (including screens without a menu button)

    // ---- system (stage 6) ----
    class Tray *tray() const { return m_tray; }
    class WindowResizer *resizer() const { return m_resizer; }
    void checkNotifications(const QDateTime &now);   // deadline reminders from the previous check up to now
    void showFromTray();                             // show the window (tray, second instance)
    void quitApp();                                  // really quit, even if the close button hides to the tray

public slots:
    void showSaveError(const QString &error);

protected:
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    QWidget *page(Page page);        // create the page if it does not exist yet
    void updateLayoutMode();         // menu on the left or on top, depending on window width
    QString settingsFile() const;    // window.ini: window size and position
    void removeExpiredTasks();
    void updateContentWidth();       // content column width: 480 / 640 / 900 px
    void onTick();
    void restoreWindowState();
    void showScreen(QWidget *w, const QString &title);   // show a page in the stack
    void syncSections();                           // custom section buttons and pages
    void applySettings();                          // theme, mascot, hidden sections, background

    AppData *m_app;
    Storage *m_storage;

    TitleBar *m_titleBar = nullptr;
    QScrollArea *m_scroll = nullptr;
    QWidget *m_sideColumn = nullptr; // logo + menu
    Sidebar *m_sidebar = nullptr;
    QBoxLayout *m_shellLayout = nullptr;
    QBoxLayout *m_rowLayout = nullptr;
    QWidget *m_content = nullptr;
    QWidget *m_balance = nullptr;    // empty space on the right as wide as the menu: content centred in the window
    Header *m_header = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_error = nullptr;
    QStackedWidget *m_stack = nullptr;

    std::array<QWidget *, kPageCount> m_pages{};  // nullptr — page not created yet
    QHash<QString, QWidget *> m_sectionPages;      // section id → page (created when opened)
    QWidget *m_homeEditor = nullptr;
    class SectionBuilderPage *m_builder = nullptr;
    QString m_currentSection;                      // the open custom section (empty for another screen)
    Page m_current = Page::Home;
    bool m_wide = false;
    bool m_layoutReady = false;
    QTimer m_tick;
    Phrases m_phrases;
    QDate m_today;

    class Tray *m_tray = nullptr;
    class WindowResizer *m_resizer = nullptr;
    QDateTime m_lastNotifyCheck;
    QPixmap m_background;          // custom background image (empty: none)
    QString m_backgroundFile;
    QPixmap m_backgroundScaled;    // already scaled to the window: scaling on every paint is expensive
    bool m_quitting = false;
    bool m_trayHintShown = false;
};

} // namespace compass
