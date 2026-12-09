// TasksPage.h — the tasks section: all tasks in detail, snoozed ones separately.

#pragma once

#include "PageBase.h"

class QVBoxLayout;

namespace compass {

namespace Kit {
class Card;
}

class TasksPage : public PageBase
{
    Q_OBJECT

public:
    explicit TasksPage(AppData *app, QWidget *parent = nullptr);

protected:
    void rebuild() override;

private:
    Kit::Card *m_allCard;
    QVBoxLayout *m_all;
    Kit::Card *m_snoozedCard;
    QVBoxLayout *m_snoozed;
};

} // namespace compass
