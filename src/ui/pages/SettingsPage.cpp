// SettingsPage.cpp

#include "SettingsPage.h"

#include "CustomizationPanel.h"
#include "HelpPanel.h"
#include "core/Backup.h"
#include "core/SectionLogic.h"
#include "core/Storage.h"
#include "system/Autostart.h"
#include "ui/Pages.h"
#include "ui/widgets/Chips.h"
#include "ui/widgets/Kit.h"
#include "ui/widgets/ToggleSwitch.h"

#include <QBoxLayout>
#include <QFileDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QStandardPaths>
#include <QToolButton>

namespace compass {

SettingsPage::SettingsPage(AppData *app, Storage *storage, QWidget *parent)
    : PageBase(app, AppData::Sections | AppData::Prefs, parent)
    , m_storage(storage)
{
    m_groups = new ChipRow(this);
    m_groups->addChip(QStringLiteral("settings"), QStringLiteral("settings"));
    m_groups->addChip(QStringLiteral("customization"), QStringLiteral("customization"));
    m_groups->addChip(QStringLiteral("help"), QStringLiteral("help"));

    m_settingsGroup = buildSettingsGroup();
    m_customization = new CustomizationPanel(app, storage->imagesDir(), this);
    m_helpGroup = new HelpPanel(this);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);
    layout->addWidget(m_groups);
    layout->addWidget(m_settingsGroup);
    layout->addWidget(m_customization);
    layout->addWidget(m_helpGroup);
    layout->addStretch();

    connect(m_groups, &ChipRow::selectionChanged, this, &SettingsPage::showGroup);
    showGroup(QStringLiteral("settings"));
}

void SettingsPage::showGroup(const QString &group)
{
    m_groups->setSelected(group);
    m_settingsGroup->setVisible(group == QLatin1String("settings"));
    m_customization->setVisible(group == QLatin1String("customization"));
    m_helpGroup->setVisible(group == QLatin1String("help"));
}

QWidget *SettingsPage::buildSettingsGroup()
{
    auto *group = new QWidget(this);
    auto *v = new QVBoxLayout(group);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(16);

    // ---- notifications ----
    auto *notify = new Kit::Card(QStringLiteral("notifications"), group);
    notify->body()->addWidget(Kit::hint(
        QStringLiteral("tasks with a date and time: a reminder 1 hour, 30 and 5 minutes before the deadline, "
                       "and one more when it is reached. It's a system notification, so it shows up even when "
                       "the window is minimized, as long as Compass is running."),
        notify));
    m_notifications = new ToggleSwitch(QStringLiteral("notifications"));
    connect(m_notifications, &QAbstractButton::clicked, this, [this](bool on) {
        modifyHere(AppData::Prefs, [&](Data &d) { d.settings.notificationsEnabled = on; });
    });
    m_notifyStatus = new QLabel(notify);
    m_notifyStatus->setObjectName(QStringLiteral("SmallInfo"));
    m_notifyStatus->setWordWrap(true);
    m_notifyStatus->hide();
    auto *test = Kit::linkButton(QStringLiteral("test notification"), notify);
    connect(test, &QToolButton::clicked, this, &SettingsPage::testNotificationRequested);
    notify->body()->addSpacing(6);
    notify->body()->addWidget(toggleRow(QStringLiteral("deadline reminders"), m_notifications, notify));
    notify->body()->addWidget(m_notifyStatus);
    notify->body()->addWidget(test, 0, Qt::AlignLeft);
    v->addWidget(notify);

    // ---- autostart and tray ----
    auto *system = new Kit::Card(QStringLiteral("system"), group);
    m_autostart = new ToggleSwitch(QStringLiteral("autostart"));
    connect(m_autostart, &QAbstractButton::clicked, this, [this](bool on) {
        if (!Autostart::setEnabled(on))
            m_autostart->setChecked(Autostart::isEnabled());   // it failed: show the real state
    });
    m_autostartCard = toggleRow(QStringLiteral("launch Compass when the computer starts (it opens in the tray)"),
                                m_autostart, system);
    m_autostartCard->setVisible(Autostart::isSupported());
    m_tray = new ToggleSwitch(QStringLiteral("keep running in tray"));
    connect(m_tray, &QAbstractButton::clicked, this, [this](bool on) {
        modifyHere(AppData::Prefs, [&](Data &d) { d.settings.closeToTray = on; });
    });
    system->body()->addWidget(m_autostartCard);
    system->body()->addWidget(
        toggleRow(QStringLiteral("keep running in the tray when the window is closed"), m_tray, system));
    v->addWidget(system);

    // ---- menu sections ----
    auto *menu = new Kit::Card(QStringLiteral("sections"), group);
    menu->body()->addWidget(Kit::hint(QStringLiteral("hide the sections you don't use from the menu."), menu));
    menu->body()->addSpacing(4);
    for (const PageInfo &info : kPages) {
        if (!info.hideable)
            continue;
        const QString key = QLatin1String(info.key);
        auto *toggle = new ToggleSwitch(QStringLiteral("show ") + QString::fromUtf8(info.title));
        connect(toggle, &QAbstractButton::clicked, this, [this, key](bool shown) {
            modifyHere(AppData::Prefs, [&](Data &d) {
                d.settings.hiddenSections.removeAll(key);
                if (!shown)
                    d.settings.hiddenSections.append(key);
            });
        });
        menu->body()->addWidget(toggleRow(QString::fromUtf8(info.title), toggle, menu));
        m_sectionToggles.append({key, toggle});
    }
    v->addWidget(menu);

    // ---- custom sections ----
    m_sectionsCard = new Kit::Card(QStringLiteral("custom sections"), group);
    m_sectionsCard->body()->addWidget(
        Kit::hint(QStringLiteral("your own sections in the menu: a list with fields you choose, "
                                 "or a calendar to mark days."),
                  m_sectionsCard));
    m_sectionsCard->body()->addSpacing(10);
    m_sections = new QVBoxLayout;
    m_sections->setSpacing(0);
    m_sectionsCard->body()->addLayout(m_sections);
    m_sectionsCard->body()->addSpacing(12);
    auto *create = Kit::primaryButton(QStringLiteral("new section"), m_sectionsCard);
    connect(create, &QPushButton::clicked, this, &SettingsPage::newSectionRequested);
    m_sectionsCard->body()->addWidget(create, 0, Qt::AlignLeft);
    v->addWidget(m_sectionsCard);

    // ---- export / import ----
    auto *backup = new Kit::Card(QStringLiteral("export / import"), group);
    backup->body()->addWidget(Kit::hint(
        QStringLiteral("everything is stored only on this computer. Export saves all your data, images included, "
                       "into one file; import loads such a file back (also backups from the old HTML version)."),
        backup));
    auto *exportButton = Kit::primaryButton(QStringLiteral("export…"), backup);
    auto *importButton = Kit::skipButton(QStringLiteral("import…"), backup);
    connect(exportButton, &QPushButton::clicked, this, [this] {
        const QString start = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
                              + QStringLiteral("/compass-backup-")
                              + QDate::currentDate().toString(Qt::ISODate) + QStringLiteral(".json");
        const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("export"), start,
                                                          QStringLiteral("Compass backup (*.json)"));
        if (!path.isEmpty())
            exportTo(path);
    });
    connect(importButton, &QToolButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(
            this, QStringLiteral("import"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
            QStringLiteral("Compass backup (*.json)"));
        if (!path.isEmpty())
            prepareImport(path);
    });
    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(14);
    buttons->addWidget(exportButton);
    buttons->addWidget(importButton);
    buttons->addStretch();

    // Import confirmation: shown after a file is chosen.
    m_importConfirm = new QFrame(backup);
    m_importConfirm->setObjectName(QStringLiteral("MainTaskBox"));
    m_importQuestion = new QLabel(m_importConfirm);
    m_importQuestion->setObjectName(QStringLiteral("TaskText"));
    m_importQuestion->setWordWrap(true);
    auto *replace = Kit::primaryButton(QStringLiteral("replace"), m_importConfirm);
    auto *cancel = Kit::skipButton(QStringLiteral("cancel"), m_importConfirm);
    connect(replace, &QPushButton::clicked, this, &SettingsPage::confirmImport);
    connect(cancel, &QToolButton::clicked, this, [this] {
        m_pendingImport.clear();
        m_importConfirm->hide();
    });
    auto *confirmButtons = new QHBoxLayout;
    confirmButtons->setSpacing(14);
    confirmButtons->addWidget(replace);
    confirmButtons->addWidget(cancel);
    confirmButtons->addStretch();
    auto *c = new QVBoxLayout(m_importConfirm);
    c->setContentsMargins(12, 12, 12, 12);
    c->setSpacing(10);
    c->addWidget(m_importQuestion);
    c->addLayout(confirmButtons);
    m_importConfirm->hide();

    m_backupStatus = new QLabel(backup);
    m_backupStatus->setObjectName(QStringLiteral("SmallInfo"));
    m_backupStatus->setWordWrap(true);
    m_backupStatus->setTextInteractionFlags(Qt::TextSelectableByMouse);   // the file path can be copied

    backup->body()->addSpacing(10);
    backup->body()->addLayout(buttons);
    backup->body()->addSpacing(10);
    backup->body()->addWidget(m_importConfirm);
    backup->body()->addWidget(m_backupStatus);
    v->addWidget(backup);
    return group;
}

void SettingsPage::setTrayAvailable(bool available)
{
    m_trayAvailable = available;
    rebuild();
}

void SettingsPage::showEvent(QShowEvent *event)
{
    // Autostart may have been turned off outside (Task Manager), so read it from the system every time the page is shown.
    m_autostart->setChecked(Autostart::isEnabled());
    PageBase::showEvent(event);
}

void SettingsPage::rebuild()
{
    const Settings &s = app()->data().settings;
    m_notifications->setChecked(s.notificationsEnabled);
    m_notifyStatus->setVisible(!m_trayAvailable);
    m_notifyStatus->setText(QStringLiteral("the system tray isn't available here, so notifications can't be shown"));
    m_tray->setChecked(s.closeToTray);
    m_tray->setEnabled(m_trayAvailable);
    for (const auto &[key, toggle] : std::as_const(m_sectionToggles))
        toggle->setChecked(!s.hiddenSections.contains(key));
    m_customization->refresh();
    rebuildSections();
}

void SettingsPage::rebuildSections()
{
    Kit::clearLayout(m_sections);
    const QList<CustomSection> &sections = app()->data().customSections;
    if (sections.isEmpty())
        m_sections->addWidget(Kit::emptyState(QStringLiteral("no custom sections yet"), m_sectionsCard));

    for (const CustomSection &s : sections) {
        auto *row = new QWidget(m_sectionsCard);
        row->setObjectName(QStringLiteral("RowLine"));
        row->setAttribute(Qt::WA_StyledBackground);
        auto *name = new QLabel(s.icon + QStringLiteral("  ") + s.name, row);
        name->setObjectName(QStringLiteral("ProjectName"));
        const QDate today = QDate::currentDate();
        const QString meta = s.kind == CustomSection::Kind::Calendar
                                 ? QStringLiteral("calendar · %1 this month")
                                       .arg(SectionLogic::marksInMonth(s, today.year(), today.month()))
                                 : QStringLiteral("%1 fields · %2 entries").arg(s.fields.size()).arg(s.entries.size());
        auto *info = new QLabel(meta, row);
        info->setObjectName(QStringLiteral("SmallInfo"));
        auto *edit = Kit::linkButton(QStringLiteral("edit"), row);
        edit->setAccessibleName(QStringLiteral("edit ") + s.name);
        auto *remove = new Kit::ConfirmButton(QStringLiteral("delete"), row);
        const QString id = s.id;
        connect(edit, &QToolButton::clicked, this, [this, id] { emit editSectionRequested(id); });
        connect(remove, &Kit::ConfirmButton::confirmed, this,
                [this, id] { app()->modify(AppData::Sections | AppData::Home, [&](Data &d) { SectionLogic::remove(d, id); }); });

        auto *text = new QVBoxLayout;
        text->setSpacing(2);
        text->addWidget(name);
        text->addWidget(info);
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(4, 10, 0, 10);
        h->setSpacing(8);
        h->addLayout(text, 1);
        h->addWidget(edit);
        h->addWidget(remove);
        m_sections->addWidget(row);
    }
}

bool SettingsPage::exportTo(const QString &path)
{
    QString error;
    if (!Backup::exportTo(path, app()->data(), m_storage->imagesDir(), &error)) {
        m_backupStatus->setText(QStringLiteral("couldn't export: ") + error);
        return false;
    }
    m_backupStatus->setText(QStringLiteral("exported to ") + QDir::toNativeSeparators(path));
    return true;
}

bool SettingsPage::prepareImport(const QString &path)
{
    // First only check the file (images are not extracted yet; confirm does that).
    QFile f(path);
    if (!f.exists()) {
        m_backupStatus->setText(QStringLiteral("couldn't open the file"));
        return false;
    }
    m_pendingImport = path;
    m_importQuestion->setText(QStringLiteral("Replace all current data with “%1”? A copy of the current data "
                                             "is saved next to data.json first.")
                                  .arg(QFileInfo(path).fileName()));
    m_importConfirm->show();
    m_backupStatus->clear();
    return true;
}

void SettingsPage::confirmImport()
{
    const QString path = m_pendingImport;
    m_pendingImport.clear();
    m_importConfirm->hide();
    if (path.isEmpty())
        return;

    Backup::ImportResult r = Backup::importFrom(path, m_storage->imagesDir());
    if (!r.ok) {
        m_backupStatus->setText(QStringLiteral("couldn't import: ") + r.error);   // data is untouched
        return;
    }
    const QString copy = Backup::saveSafetyCopy(app()->data(), m_storage->dir(), QDateTime::currentDateTime());
    if (copy.isEmpty()) {
        m_backupStatus->setText(QStringLiteral("couldn't save a copy of the current data, so nothing was imported"));
        return;
    }
    const int tasks = int(r.data.tasks.size());
    app()->replaceAll(std::move(r.data));
    QString status = QStringLiteral("imported: %1 tasks, %2 images. The previous data was saved to %3")
                         .arg(tasks)
                         .arg(r.imagesSaved)
                         .arg(QDir::toNativeSeparators(copy));
    if (!r.warnings.isEmpty())
        status += QStringLiteral("\n") + r.warnings.join(QLatin1Char('\n'));
    m_backupStatus->setText(status);
}

} // namespace compass
