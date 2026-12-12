// Autostart.cpp

#include "Autostart.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>

namespace compass::Autostart {

namespace {

#if defined(Q_OS_WIN)
const QString kRunKey = QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run");
const QString kValue = QStringLiteral("Compass");
#elif defined(Q_OS_LINUX)
QString desktopFile()
{
    // QStandardPaths honours XDG_CONFIG_HOME; the test points it at a temporary folder.
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
           + QStringLiteral("/autostart/compass.desktop");
}
#endif

} // namespace

QString launchCommand()
{
    // The path is quoted: it may contain spaces ("C:/Program Files/…").
    return QLatin1Char('"') + QDir::toNativeSeparators(QCoreApplication::applicationFilePath())
           + QStringLiteral("\" --minimized");
}

bool isSupported()
{
#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
    return true;
#else
    return false;
#endif
}

bool isEnabled()
{
#if defined(Q_OS_WIN)
    return QSettings(kRunKey, QSettings::NativeFormat).contains(kValue);
#elif defined(Q_OS_LINUX)
    return QFile::exists(desktopFile());
#else
    return false;
#endif
}

bool setEnabled(bool enabled)
{
#if defined(Q_OS_WIN)
    QSettings run(kRunKey, QSettings::NativeFormat);
    if (enabled)
        run.setValue(kValue, launchCommand());
    else
        run.remove(kValue);
    run.sync();
    return run.status() == QSettings::NoError;
#elif defined(Q_OS_LINUX)
    const QString path = desktopFile();
    if (!enabled)
        return !QFile::exists(path) || QFile::remove(path);
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write("[Desktop Entry]\nType=Application\nName=Compass\nExec=" + launchCommand().toUtf8()
               + "\nX-GNOME-Autostart-enabled=true\n");
    return file.commit();
#else
    Q_UNUSED(enabled);
    return false;
#endif
}

} // namespace compass::Autostart
