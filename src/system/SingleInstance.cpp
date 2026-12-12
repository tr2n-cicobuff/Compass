// SingleInstance.cpp

#include "SingleInstance.h"

#include <QLocalServer>
#include <QLocalSocket>

namespace compass {

SingleInstance::SingleInstance(const QString &key, QObject *parent)
    : QObject(parent)
{
    // 1. Is someone already listening? Then this is a second copy: ask it to show its window.
    {
        QLocalSocket socket;
        socket.connectToServer(key);
        if (socket.waitForConnected(300)) {
            socket.write("show");
            socket.waitForBytesWritten(300);
            socket.disconnectFromServer();
            return;   // m_primary == false
        }
    }

    // 2. Nobody there: we are first. The name may be left over from a crashed copy (on Linux it is
    //    a socket file), so remove it first.
    m_server = new QLocalServer(this);
    m_server->setSocketOptions(QLocalServer::UserAccessOption);   // this user only
    if (!m_server->listen(key)) {
        QLocalServer::removeServer(key);
        m_server->listen(key);
    }
    m_primary = true;
    connect(m_server, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket *client = m_server->nextPendingConnection()) {
            connect(client, &QLocalSocket::disconnected, client, &QObject::deleteLater);
            emit activated();
        }
    });
}

} // namespace compass
