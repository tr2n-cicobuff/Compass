// HomePage.h — the home page built from widgets (Data::home, see HomeLogic).
//
// Each widget is created once, when it appears on the home page, and is then only
// updated. On rebuild the cards are not recreated but rearranged:
// so an unfinished task in a field or an open schedule editor survives.
// Cards removed from the home page are deleted.

#pragma once

#include "PageBase.h"

#include <QHash>

class QLabel;
class QLineEdit;
class QVBoxLayout;

namespace compass {

class CheckinCard;
namespace Kit {
class Card;
}

class HomePage : public PageBase
{
    Q_OBJECT

public:
    explicit HomePage(AppData *app, QWidget *parent = nullptr);

    // For tests: the card of a home widget (nullptr if it isn't there).
    QWidget *widgetFor(const QString &type, const QString &param = QString()) const;

signals:
    void calendarRequested(const QDate &date);
    void sectionRequested(const QString &sectionId);
    void editRequested();

protected:
    void rebuild() override;

private:
    QWidget *create(const HomeWidget &w);   // the card for a widget
    void refreshTaskOfDay();
    void refreshCheckin();
    void refreshTasks();
    void addTask();

    QVBoxLayout *m_column;
    QLabel *m_emptyHint;
    QHash<QString, QWidget *> m_widgets;    // key "type/param" → card

    // Built-in cards (nullptr while not on the home page).
    Kit::Card *m_mainCard = nullptr;
    QLabel *m_mainText = nullptr;
    CheckinCard *m_checkin = nullptr;
    Kit::Card *m_todayCard = nullptr;
    QVBoxLayout *m_todayList = nullptr;
    Kit::Card *m_tasksCard = nullptr;
    QLineEdit *m_input = nullptr;
    QVBoxLayout *m_list = nullptr;
};

} // namespace compass
