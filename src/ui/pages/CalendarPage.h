// CalendarPage.h — task calendar: month grid and the tasks of the selected day.
//
// Each time the section opens, today is selected (as in the HTML version).

#pragma once

#include "PageBase.h"

#include <QDate>

class QLineEdit;
class QVBoxLayout;

namespace compass {

class MonthGrid;
namespace Kit {
class Card;
}

class CalendarPage : public PageBase
{
    Q_OBJECT

public:
    explicit CalendarPage(AppData *app, QWidget *parent = nullptr);

    QDate selectedDate() const { return m_selected; }
    void selectDate(const QDate &date);
    MonthGrid *grid() const { return m_grid; }

protected:
    void rebuild() override;
    void showEvent(QShowEvent *event) override;

private:
    void addTask();

    QDate m_selected;
    MonthGrid *m_grid;
    Kit::Card *m_dayCard;
    QLineEdit *m_input;
    QVBoxLayout *m_list;
};

} // namespace compass
