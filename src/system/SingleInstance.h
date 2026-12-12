// SingleInstance.h — only one Compass runs at a time.
//
// The first copy opens a "mailbox" (QLocalServer) with a name unique to
// the user. A second copy knocks on it: if someone answers, it asks the first one
// to show its window and exits. Two copies would write to the same data.json
// and overwrite each other's changes.

#pragma once

#include <QObject>

class QLocalServer;

namespace compass {

class SingleInstance : public QObject
{
    Q_OBJECT

public:
    explicit SingleInstance(const QString &key, QObject *parent = nullptr);

    // true: we are the first copy (and listen for others); false: the first is already running
    // and has been asked to show its window.
    bool isPrimary() const { return m_primary; }

signals:
    void activated();   // another copy asked to show the window

private:
    QLocalServer *m_server = nullptr;
    bool m_primary = false;
};

} // namespace compass
