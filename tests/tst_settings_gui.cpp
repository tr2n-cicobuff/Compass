// tst_settings_gui.cpp — settings GUI tests (stage 6): tabs, hiding sections,
// colours and mascot, background, notifications, export / import, autostart.

#include "core/AppData.h"
#include "core/Storage.h"
#include "core/TaskLogic.h"
#include "system/Autostart.h"
#include "system/Tray.h"
#include "ui/MainWindow.h"
#include "ui/Sidebar.h"
#include "ui/Theme.h"
#include "ui/pages/CustomizationPanel.h"
#include "ui/pages/SettingsPage.h"
#include "ui/widgets/Chips.h"
#include "ui/widgets/MascotWidget.h"
#include "ui/widgets/ToggleSwitch.h"

#include <QDir>
#include <QFile>
#include <QLabel>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include <memory>

using namespace compass;

class TestSettingsGui : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_dir;
    std::unique_ptr<AppData> m_app;
    std::unique_ptr<Storage> m_storage;
    std::unique_ptr<MainWindow> m_window;

    const Data &data() const { return m_app->data(); }

    static void settle()
    {
        for (int i = 0; i < 5; ++i) {
            QCoreApplication::processEvents();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        }
    }

    SettingsPage *openSettings()
    {
        m_window->switchTo(Page::Settings);
        settle();
        return qobject_cast<SettingsPage *>(m_window->currentWidget());
    }

    NavButton *nav(const char *key) const
    {
        return m_window->findChild<NavButton *>(QStringLiteral("nav_") + QLatin1String(key));
    }

    ToggleSwitch *toggle(QWidget *in, const QString &name) const
    {
        for (ToggleSwitch *t : in->findChildren<ToggleSwitch *>())
            if (t->accessibleName() == name)
                return t;
        return nullptr;
    }

private slots:
    void initTestCase()
    {
        Theme::loadFonts();
        Theme::apply(Settings{});
    }

    void init()
    {
        m_dir = std::make_unique<QTemporaryDir>();
        qputenv("XDG_CONFIG_HOME", m_dir->filePath(QStringLiteral("config")).toUtf8());   // autostart goes here
        m_app = std::make_unique<AppData>();
        m_storage = std::make_unique<Storage>(m_app.get(), m_dir->filePath(QStringLiteral("data")));
        m_storage->load();
        m_window = std::make_unique<MainWindow>(m_app.get(), m_storage.get());
        m_window->resize(480, 900);
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        settle();
    }

    void cleanup()
    {
        m_window.reset();
        m_storage.reset();
        m_app.reset();
        m_dir.reset();
        Theme::apply(Settings{});   // the next test starts with the green theme
    }

    void groups()
    {
        SettingsPage *page = openSettings();
        QVERIFY(page);
        QVERIFY(!page->customization()->isVisible());
        page->groups()->chip(QStringLiteral("customization"))->click();
        QVERIFY(page->customization()->isVisible());
        QVERIFY(!page->notificationsToggle()->isVisible());
        page->groups()->chip(QStringLiteral("help"))->click();
        QVERIFY(!page->customization()->isVisible());
        bool helpShown = false;
        for (QLabel *l : page->findChildren<QLabel *>())
            helpShown |= l->isVisible() && l->text() == QLatin1String("custom sections");
        QVERIFY(helpShown);
    }

    void hideSections()
    {
        m_window->switchTo(Page::Games);
        settle();
        SettingsPage *page = openSettings();
        ToggleSwitch *games = toggle(page, QStringLiteral("show games"));
        QVERIFY(games && games->isChecked());
        games->click();
        settle();
        QVERIFY(data().settings.hiddenSections.contains(QStringLiteral("games")));
        QVERIFY(nav("games")->isHidden());
        QVERIFY(!nav("main")->isHidden());
        QVERIFY(!toggle(page, QStringLiteral("show home")));   // home and settings cannot be hidden

        // Hiding the open section goes to home.
        games->click();
        settle();
        QVERIFY(!nav("games")->isHidden());
        m_window->switchTo(Page::Journal);
        m_app->modify(AppData::Prefs, [](Data &d) { d.settings.hiddenSections = {QStringLiteral("journal")}; });
        settle();
        QCOMPARE(m_window->currentPage(), Page::Home);
    }

    void accentAndToneApplyAtOnce()
    {
        SettingsPage *page = openSettings();
        page->showGroup(QStringLiteral("customization"));
        page->customization()->accents()->chip(QStringLiteral("blue"))->click();
        settle();
        QCOMPARE(data().settings.accent, QStringLiteral("blue"));
        QCOMPARE(Theme::palette().accent, QColor(0x6FA3D9));   // the theme is repainted right away
        page->customization()->tones()->chip(QStringLiteral("ocean"))->click();
        settle();
        QCOMPARE(Theme::palette().bg, QColor(0x0D1620));

        // And it is saved to data.json.
        m_storage->flush();
        QFile f(m_storage->dataFile());
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray json = f.readAll();
        QVERIFY(json.contains("\"accent\":\"blue\""));
        QVERIFY(json.contains("\"bgTone\":\"ocean\""));
    }

    void mascotAndFur()
    {
        SettingsPage *page = openSettings();
        page->showGroup(QStringLiteral("customization"));
        CustomizationPanel *c = page->customization();
        QVERIFY(c->furs()->chip(QStringLiteral("grey")));     // the wolf has its own colours
        c->mascots()->chip(QStringLiteral("cat"))->click();
        settle();
        QCOMPARE(data().settings.mascotType, QStringLiteral("cat"));
        QVERIFY(c->furs()->chip(QStringLiteral("ginger")));   // the fur row switched to the cat's
        QCOMPARE(c->furs()->selected(), QStringLiteral("ginger"));
        c->furs()->chip(QStringLiteral("black"))->click();
        settle();
        QCOMPARE(data().settings.catColor, QStringLiteral("black"));
        QCOMPARE(data().settings.wolfColor, QStringLiteral("grey"));   // the wolf's colour is untouched
        // The mascot in the header changed to the cat.
        QCOMPARE(m_window->findChild<MascotWidget *>()->type(), QStringLiteral("cat"));
    }

    void backgroundImage()
    {
        SettingsPage *page = openSettings();
        CustomizationPanel *c = page->customization();
        QImage img(2400, 1600, QImage::Format_RGB32);
        img.fill(QColor(90, 30, 120));
        const QString src = m_dir->filePath(QStringLiteral("bg.png"));
        QVERIFY(img.save(src));
        QVERIFY(c->setBackgroundFile(src));
        settle();
        const QString name = data().settings.background;
        QVERIFY(!name.isEmpty());
        const QString path = m_storage->imagesDir() + QLatin1Char('/') + name;
        QCOMPARE(QImage(path).width(), 1920);   // the background is scaled to screen width, not to 440

        // The window paints the image: the corner under the title is a mix of image and veil, not the plain background.
        const QImage shot = m_window->grab().toImage();
        QVERIFY(shot.pixelColor(5, shot.height() - 5) != Theme::palette().bg);

        c->resetBackground();
        settle();
        QVERIFY(data().settings.background.isEmpty());
        QVERIFY(!QFile::exists(path));   // the old background file is deleted
        QVERIFY(!c->setBackgroundFile(m_dir->filePath(QStringLiteral("missing.png"))));
    }

    void notifications()
    {
        // A task due tomorrow at 12:00: check "1 hour before" with a substituted time.
        const QDateTime deadline(QDate::currentDate().addDays(1), QTime(12, 0));
        m_app->modify(AppData::Tasks, [&](Data &d) {
            Task *t = TaskLogic::add(d, QStringLiteral("dentist"), QDateTime::currentDateTime());
            t->dueDate = deadline.date();
            t->dueTime = deadline.time();
        });
        Tray *tray = m_window->tray();
        const QDateTime before = deadline.addSecs(-3600 - 10);
        m_window->checkNotifications(before);
        m_window->checkNotifications(before.addSecs(20));
        QCOMPARE(tray->sentCount(), 0);   // notifications off: nothing

        SettingsPage *page = openSettings();
        page->notificationsToggle()->click();
        settle();
        QVERIFY(data().settings.notificationsEnabled);
        m_window->checkNotifications(deadline.addSecs(-1800 - 10));
        m_window->checkNotifications(deadline.addSecs(-1800 + 10));
        QCOMPARE(tray->sentCount(), 1);
        QCOMPARE(tray->lastTitle(), QStringLiteral("Compass: in 30 minutes"));
        QCOMPARE(tray->lastBody(), QStringLiteral("dentist"));

        // «test notification».
        for (QToolButton *b : page->findChildren<QToolButton *>())
            if (b->text() == QLatin1String("test notification"))
                b->click();
        QCOMPARE(tray->lastTitle(), QStringLiteral("Compass: test"));
    }

    void trayToggleFollowsAvailability()
    {
        SettingsPage *page = openSettings();
        QCOMPARE(page->trayToggle()->isEnabled(), m_window->tray()->available());
        if (m_window->tray()->available()) {
            page->trayToggle()->click();
            settle();
            QVERIFY(data().settings.closeToTray);
        }
    }

    void exportAndImport()
    {
        m_app->modify(AppData::Tasks, [](Data &d) {
            TaskLogic::add(d, QStringLiteral("keep me"), QDateTime::currentDateTime());
        });
        SettingsPage *page = openSettings();
        const QString file = m_dir->filePath(QStringLiteral("backup.json"));
        QVERIFY(page->exportTo(file));
        QVERIFY(page->backupStatus()->text().startsWith(QLatin1String("exported to")));

        // The data changed after the export…
        m_app->modify(AppData::Tasks, [](Data &d) { d.tasks.clear(); });
        // …the import asks first…
        QVERIFY(page->prepareImport(file));
        QVERIFY(data().tasks.isEmpty());
        // …and only replaces everything after "replace".
        page->confirmImport();
        settle();
        QCOMPARE(data().tasks.size(), 1);
        QCOMPARE(data().tasks[0].text, QStringLiteral("keep me"));
        QVERIFY(page->backupStatus()->text().startsWith(QLatin1String("imported: 1 tasks")));
        // Safety copy of what was there before the import (no tasks).
        const QStringList copies = QDir(m_storage->dir()).entryList({QStringLiteral("data.before-import-*.json")});
        QCOMPARE(copies.size(), 1);

        // Broken file: data untouched, reason shown.
        const QString bad = m_dir->filePath(QStringLiteral("bad.json"));
        QFile f(bad);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("not json at all");
        f.close();
        QVERIFY(page->prepareImport(bad));
        page->confirmImport();
        settle();
        QCOMPARE(data().tasks.size(), 1);
        QVERIFY(page->backupStatus()->text().startsWith(QLatin1String("couldn't import")));
    }

    void autostartToggle()
    {
#ifndef Q_OS_LINUX
        QSKIP("autostart toggle is checked on Linux only");
#else
        SettingsPage *page = openSettings();
        ToggleSwitch *autostart = toggle(page, QStringLiteral("autostart"));
        QVERIFY(autostart && !autostart->isChecked());
        autostart->click();
        QVERIFY(Autostart::isEnabled());
        autostart->click();
        QVERIFY(!Autostart::isEnabled());
#endif
    }
};

QTEST_MAIN(TestSettingsGui)
#include "tst_settings_gui.moc"
