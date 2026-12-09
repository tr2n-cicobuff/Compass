// DatePickerPopup.h — popup mini calendar for moving a task to another day.
//
// A popup window (Qt::Popup): closes itself on a click outside.
// Deletes itself on close (WA_DeleteOnClose), so it is created with new and not stored.

#pragma once

#include "Kit.h"

#include <QDate>

namespace compass {

class MonthGrid;

class DatePickerPopup : public Kit::PopupFrame
{
    Q_OBJECT

public:
    explicit DatePickerPopup(const QDate &current, QWidget *parent = nullptr);

    MonthGrid *grid() const { return m_grid; }

signals:
    void picked(const QDate &date);

private:
    MonthGrid *m_grid;
};

} // namespace compass
