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
    // Morning check-up over the window if there are no check-ins today. Returns true if shown.
    bool showCheckupIfNeeded();
    Page currentPage() const { return m_current; }

public slots:
    void showSaveError(const QString &error);

protected:
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    QWidget *page(Page page);        // create the page if it does not exist yet
    void updateLayoutMode();         // menu on the left or on top, depending on window width
    QString settingsFile() const;    // window.ini: window size and position
    void removeExpiredTasks();
    void updateContentWidth();       // content column width: up to 480 px
    void onTick();
    void restoreWindowState();

    AppData *m_app;
    Storage *m_storage;

    TitleBar *m_titleBar = nullptr;
    QScrollArea *m_scroll = nullptr;
    QWidget *m_sideColumn = nullptr; // logo + menu
    Sidebar *m_sidebar = nullptr;
    QBoxLayout *m_shellLayout = nullptr;
    QBoxLayout *m_rowLayout = nullptr;
    QWidget *m_content = nullptr;
    Header *m_header = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_error = nullptr;
    QStackedWidget *m_stack = nullptr;

    std::array<QWidget *, kPageCount> m_pages{};  // nullptr — page not created yet
    Page m_current = Page::Home;
    bool m_wide = false;
    bool m_layoutReady = false;
    QTimer m_tick;
    Phrases m_phrases;
    QDate m_today;
};

} // namespace compass
