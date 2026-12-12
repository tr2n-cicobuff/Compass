// Tray.cpp

#include "Tray.h"

#include <QApplication>
#include <QMenu>
#include <QSystemTrayIcon>

namespace compass {

Tray::Tray(QObject *parent)
    : QObject(parent)
{
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return;

    m_icon = new QSystemTrayIcon(QApplication::windowIcon(), this);
    m_icon->setToolTip(QStringLiteral("Compass"));

    // QSystemTrayIcon has no parent widget, so we own the menu and delete it together with Tray.
    auto *menu = new QMenu;
    connect(this, &QObject::destroyed, menu, &QObject::deleteLater);
    menu->addAction(QStringLiteral("open"), this, &Tray::openRequested);
    menu->addSeparator();
    menu->addAction(QStringLiteral("quit"), this, &Tray::quitRequested);
    m_icon->setContextMenu(menu);

    connect(m_icon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick)
            emit openRequested();
    });
    connect(m_icon, &QSystemTrayIcon::messageClicked, this, &Tray::openRequested);
    m_icon->show();
}

void Tray::notify(const QString &title, const QString &body)
{
    m_lastTitle = title;
    m_lastBody = body;
    ++m_sent;
    if (m_icon)
        m_icon->showMessage(title, body, QApplication::windowIcon(), 8000);
}

} // namespace compass
