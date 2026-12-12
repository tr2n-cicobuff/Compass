// MonthGrid.h — month grid with ‹ › arrows.
//
// One widget for three places: the task calendar, the task date picker
// and the mark calendar of a custom section (stage 5).
//
// Days are not separate buttons but cells painted in paintEvent:
// 42 buttons per calendar would be 42 styled objects; this is one widget.
// Height depends on width (square cells), hence heightForWidth.

#pragma once

#include <QColor>
#include <QDate>
#include <QSet>
#include <QWidget>

class QLabel;
class QToolButton;

namespace compass {

class MonthGrid : public QWidget
{
    Q_OBJECT

public:
    // compact is the smaller variant for the popup date picker.
    explicit MonthGrid(bool compact = false, QWidget *parent = nullptr);

    QDate month() const { return m_month; }          // always the 1st of the month
    void setMonth(const QDate &anyDayInMonth);
    QDate selected() const { return m_selected; }
    void setSelected(const QDate &date);
    void setDots(const QSet<QDate> &dates);           // dot under the number (has tasks)
    void setMarks(const QSet<QDate> &dates, const QColor &color);  // filled days (stage 5)

    // Where this day's cell is on the widget (empty if not in the shown month). Used by tests.
    QRect dayRect(const QDate &date) const;

    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void dayClicked(const QDate &date);
    void monthChanged(const QDate &firstDay);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    struct Metrics
    {
        int top;     // where the weekday row starts
        int gridTop; // where the cells start
        int cell;    // cell side
        int gap;
        int rows;
        int left;    // where the grid starts (centred for the small one)
        int span;    // grid width
    };
    Metrics metrics(int width) const;
    int columnX(int col, const Metrics &m) const;
    int leadingBlanks() const;            // empty cells before the 1st (weeks start on Monday)
    QDate dayAt(const QPoint &pos) const;
    void updateMonthLabel();

    bool m_compact;
    QDate m_month;
    QDate m_selected;
    QDate m_hover;
    QSet<QDate> m_dots;
    QSet<QDate> m_marks;
    QColor m_markColor;
    QToolButton *m_prev;
    QToolButton *m_next;
    QLabel *m_label;
};

} // namespace compass
