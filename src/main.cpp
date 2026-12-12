// main.cpp — entry point: load data, apply the theme, open the window.

#include "app/Version.h"
#include "core/AppData.h"
#include "core/Storage.h"
#include "system/SingleInstance.h"
#include "system/Tray.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QCryptographicHash>
#include <QIcon>
#include <QMessageBox>

using namespace compass;

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    // Qt picks the data folder from the application name: .../AppData/Roaming/Compass
    QApplication::setApplicationName(QStringLiteral("Compass"));
    QApplication::setApplicationVersion(QStringLiteral(COMPASS_VERSION));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/compass.png")));

    // Only one running copy: a second one asks the first to show its window and exits.
    // The "mailbox" name depends on the data folder, so every user has their own.
    const QByteArray userKey =
        QCryptographicHash::hash(Storage::defaultDir().toUtf8(), QCryptographicHash::Md5).toHex().left(12);
    SingleInstance instance(QStringLiteral("compass-") + QString::fromLatin1(userKey));
    if (!instance.isPrimary())
        return 0;

    Theme::loadFonts();

    AppData data;
    Storage storage(&data);
    const Storage::LoadResult loaded = storage.load();

    Theme::apply(data.data().settings);

    MainWindow window(&data, &storage);
    QObject::connect(&instance, &SingleInstance::activated, &window, &MainWindow::showFromTray);

    // --minimized: started by autostart, go straight to the tray (if there is one; otherwise show the window as usual).
    const bool minimized = QCoreApplication::arguments().contains(QStringLiteral("--minimized"));
    if (!(minimized && window.tray()->available())) {
        window.show();
        window.showCheckupIfNeeded();
    }

    // First run or recovery: create data.json right away so the file exists.
    if (loaded != Storage::LoadResult::Loaded)
        storage.saveNow();

    if (loaded == Storage::LoadResult::Recovered) {
        QMessageBox::warning(&window, QStringLiteral("Compass"),
                             QObject::tr("The data file was damaged, so Compass started with empty data.\n"
                                         "The damaged file was kept here:\n%1")
                                 .arg(storage.brokenFile()));
    }

    // Before quitting, write out anything still waiting in the autosave timer.
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &storage, &Storage::flush);

    return app.exec();
}
