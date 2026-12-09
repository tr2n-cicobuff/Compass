// HomePage.h — home page: task of the day, "how are you", today's check-ins, task list.
// In stage 5 the home page will be built from user-chosen widgets.

#pragma once

#include "PageBase.h"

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

protected:
    void rebuild() override;

private:
    void addTask();

    Kit::Card *m_mainCard;
    CheckinCard *m_checkin;
    Kit::Card *m_todayCard;
    QVBoxLayout *m_todayList;
    QLabel *m_mainText;
    Kit::Card *m_tasksCard;
    QLineEdit *m_input;
    QVBoxLayout *m_list;
};

} // namespace compass
