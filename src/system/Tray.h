// Tray.h — the system tray icon and notifications.
//
// Icon menu: open / quit. Clicking the icon shows the window.
// Notifications go through QSystemTrayIcon::showMessage: on Windows 10/11
// this is a regular system notification (with the system sound), on Linux it goes through
// the desktop notification service.
//
// If there is no tray (some Linux desktops, and tests),
// available() == false and notify() only remembers the last message.

#pragma once

#include <QObject>

class QSystemTrayIcon;

namespace compass {

class Tray : public QObject
{
    Q_OBJECT

public:
    explicit Tray(QObject *parent = nullptr);

    bool available() const { return m_icon != nullptr; }
    void notify(const QString &title, const QString &body);

    // For tests: the last message shown and how many in total.
    QString lastTitle() const { return m_lastTitle; }
    QString lastBody() const { return m_lastBody; }
    int sentCount() const { return m_sent; }

signals:
    void openRequested();
    void quitRequested();

private:
    QSystemTrayIcon *m_icon = nullptr;
    QString m_lastTitle;
    QString m_lastBody;
    int m_sent = 0;
};

} // namespace compass
