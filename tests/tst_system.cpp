// tst_system.cpp — autostart, single instance and tray notifications.
//
// Autostart is tested on Linux in a temporary folder (XDG_CONFIG_HOME).
// On Windows the test leaves it alone: no reason to write to the real registry on every test run.

#include "system/Autostart.h"
#include "system/SingleInstance.h"
#include "system/Tray.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUuid>

using namespace compass;

class TestSystem : public QObject
{
    Q_OBJECT

private slots:
    void autostartOnLinux()
    {
#ifndef Q_OS_LINUX
        QSKIP("autostart is checked on Linux only (Windows would touch the real registry)");
#else
        QTemporaryDir dir;
        qputenv("XDG_CONFIG_HOME", dir.path().toUtf8());
        QVERIFY(Autostart::isSupported());
        QVERIFY(!Autostart::isEnabled());
        QVERIFY(Autostart::setEnabled(true));
        QVERIFY(Autostart::isEnabled());
        QFile f(dir.filePath(QStringLiteral("autostart/compass.desktop")));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray text = f.readAll();
        QVERIFY(text.contains("Exec=\""));
        QVERIFY(text.contains("--minimized"));
        f.close();
        QVERIFY(Autostart::setEnabled(false));
        QVERIFY(!Autostart::isEnabled());
        QVERIFY(Autostart::setEnabled(false));   // turning off what is off is not an error
#endif
    }

    void secondInstanceWakesTheFirst()
    {
        const QString key = QStringLiteral("compass-test-") + QUuid::createUuid().toString(QUuid::Id128);
        SingleInstance first(key);
        QVERIFY(first.isPrimary());
        QSignalSpy spy(&first, &SingleInstance::activated);

        SingleInstance second(key);
        QVERIFY(!second.isPrimary());     // the second copy understands it is not the first…
        QVERIFY(spy.wait(2000));          // …and the first one is asked to show its window
    }

    void trayRemembersNotifications()
    {
        Tray tray;
        tray.notify(QStringLiteral("Compass: test"), QStringLiteral("it works"));
        QCOMPARE(tray.sentCount(), 1);
        QCOMPARE(tray.lastTitle(), QStringLiteral("Compass: test"));
        QCOMPARE(tray.lastBody(), QStringLiteral("it works"));
    }
};

QTEST_MAIN(TestSystem)
#include "tst_system.moc"
