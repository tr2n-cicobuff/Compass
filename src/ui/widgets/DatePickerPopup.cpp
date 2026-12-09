// DatePickerPopup.cpp

#include "DatePickerPopup.h"

#include "MonthGrid.h"

#include <QVBoxLayout>

namespace compass {

DatePickerPopup::DatePickerPopup(const QDate &current, QWidget *parent)
    : Kit::PopupFrame(parent)
{
    setFixedWidth(224);

    m_grid = new MonthGrid(true, this);
    if (current.isValid())
        m_grid->setMonth(current);
    m_grid->setSelected(current);

    connect(m_grid, &MonthGrid::dayClicked, this, [this](const QDate &date) {
        emit picked(date);
        close();
    });

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->addWidget(m_grid);
}

} // namespace compass
