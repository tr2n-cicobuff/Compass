// SettingsPage.h — settings. For now it only has "custom sections":
// a list of custom sections (edit / delete) and a "new section" button.
// Other cards (colours, mascot, menu sections, export…) come in stage 6.

#pragma once

#include "PageBase.h"

class QVBoxLayout;

namespace compass {

namespace Kit {
class Card;
}

class SettingsPage : public PageBase
{
    Q_OBJECT

public:
    explicit SettingsPage(AppData *app, QWidget *parent = nullptr);

signals:
    void newSectionRequested();
    void editSectionRequested(const QString &sectionId);

protected:
    void rebuild() override;

private:
    Kit::Card *m_sectionsCard;
    QVBoxLayout *m_sections;
};

} // namespace compass
