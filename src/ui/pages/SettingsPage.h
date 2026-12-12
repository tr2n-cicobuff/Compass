// SettingsPage.h — settings. Chips at the top, as in the HTML version:
//
//   settings — notifications, autostart, tray, menu sections, custom sections, export / import;
//   customization — mascot, colours, background (CustomizationPanel);
//   help — short tips for each section (HelpPanel).
//
// Everything applies at once: settings change through AppData (Prefs), the window listens
// to that change and repaints itself. There is no separate "save" button.

#pragma once

#include "PageBase.h"

class QLabel;
class QPushButton;
class QVBoxLayout;

namespace compass {

class ChipRow;
class CustomizationPanel;
class Storage;
class ToggleSwitch;
namespace Kit {
class Card;
}

class SettingsPage : public PageBase
{
    Q_OBJECT

public:
    SettingsPage(AppData *app, Storage *storage, QWidget *parent = nullptr);

    void setTrayAvailable(bool available);
    void showGroup(const QString &group);   // "settings" / "customization" / "help"

    // Export and import without file dialogs (buttons call these after the dialog; tests call them directly).
    bool exportTo(const QString &path);
    bool prepareImport(const QString &path);   // check the file and ask "replace everything?"
    void confirmImport();

    // For tests.
    ChipRow *groups() const { return m_groups; }
    CustomizationPanel *customization() const { return m_customization; }
    ToggleSwitch *notificationsToggle() const { return m_notifications; }
    ToggleSwitch *trayToggle() const { return m_tray; }
    QLabel *backupStatus() const { return m_backupStatus; }

signals:
    void newSectionRequested();
    void editSectionRequested(const QString &sectionId);
    void testNotificationRequested();

protected:
    void rebuild() override;
    void showEvent(QShowEvent *event) override;

private:
    QWidget *buildSettingsGroup();
    void rebuildSections();

    Storage *m_storage;
    ChipRow *m_groups;
    QWidget *m_settingsGroup;
    CustomizationPanel *m_customization;
    QWidget *m_helpGroup;

    ToggleSwitch *m_notifications = nullptr;
    QLabel *m_notifyStatus = nullptr;
    QWidget *m_autostartCard = nullptr;
    ToggleSwitch *m_autostart = nullptr;
    ToggleSwitch *m_tray = nullptr;
    QList<std::pair<QString, ToggleSwitch *>> m_sectionToggles;   // section key → switch
    Kit::Card *m_sectionsCard = nullptr;
    QVBoxLayout *m_sections = nullptr;
    QLabel *m_backupStatus = nullptr;
    QWidget *m_importConfirm = nullptr;
    QLabel *m_importQuestion = nullptr;
    QString m_pendingImport;
    bool m_trayAvailable = true;
};

} // namespace compass
