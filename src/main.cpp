// main.cpp — entry point: load data, apply the theme, open the window.

#include "core/AppData.h"
#include "core/Storage.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QIcon>
#include <QMessageBox>

using namespace compass;

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    // Qt picks the data folder from the application name: .../AppData/Roaming/Compass
    QApplication::setApplicationName(QStringLiteral("Compass"));
    QApplication::setApplicationVersion(QStringLiteral("0.1.0"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/compass.png")));

    Theme::loadFonts();

    AppData data;
    Storage storage(&data);
    const Storage::LoadResult loaded = storage.load();

    Theme::apply(data.data().settings);

    MainWindow window(&data, &storage);
    window.show();
    window.showCheckupIfNeeded();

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
