// MonthGrid.cpp

#include "MonthGrid.h"

#include "ui/Theme.h"

#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QToolButton>

namespace compass {

namespace {

constexpr int kNav = 30;                       // size of the ‹ › buttons
constexpr int kCompactCellMax = 30;            // the small calendar doesn't stretch across the card
constexpr const char *kWeekdays[7] = {"MO", "TU", "WE", "TH", "FR", "SA", "SU"};

} // namespace

MonthGrid::MonthGrid(bool compact, QWidget *parent)
    : QWidget(parent)
    , m_compact(compact)
    , m_month(QDate::currentDate().addDays(1 - QDate::currentDate().day()))
{
    setMouseTracking(true);   // to highlight the hovered cell without clicking
    QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);

    m_prev = new QToolButton(this);
    m_prev->setObjectName(QStringLiteral("CalNav"));
    m_prev->setText(QStringLiteral("‹"));
    m_prev->setAccessibleName(QStringLiteral("previous month"));
    m_next = new QToolButton(this);
    m_next->setObjectName(QStringLiteral("CalNav"));
    m_next->setText(QStringLiteral("›"));
    m_next->setAccessibleName(QStringLiteral("next month"));
    for (QToolButton *b : {m_prev, m_next}) {
        b->setFixedSize(kNav, kNav);
        b->setCursor(Qt::PointingHandCursor);
    }
    connect(m_prev, &QToolButton::clicked, this, [this] { setMonth(m_month.addMonths(-1)); });
    connect(m_next, &QToolButton::clicked, this, [this] { setMonth(m_month.addMonths(1)); });

    m_label = new QLabel(this);
    m_label->setObjectName(QStringLiteral("CalMonth"));
    m_label->setAlignment(Qt::AlignCenter);
    m_label->setFont(Theme::mono(compact ? 12 : 13, QFont::DemiBold));
    updateMonthLabel();
}

void MonthGrid::setMonth(const QDate &anyDayInMonth)
{
    const QDate first(anyDayInMonth.year(), anyDayInMonth.month(), 1);
    if (first == m_month)
        return;
    m_month = first;
    m_hover = QDate();
    updateMonthLabel();
    updateGeometry();   // a month can span 5 or 6 weeks, so the height changes
    update();
    emit monthChanged(m_month);
}

void MonthGrid::setSelected(const QDate &date)
{
    m_selected = date;
    update();
}

void MonthGrid::setDots(const QSet<QDate> &dates)
{
    m_dots = dates;
    update();
}

void MonthGrid::setMarks(const QSet<QDate> &dates, const QColor &color)
{
    m_marks = dates;
    m_markColor = color;
    update();
}

void MonthGrid::updateMonthLabel()
{
    static const QLocale english(QLocale::English, QLocale::UnitedKingdom);
    m_label->setText(english.toString(m_month, QStringLiteral("MMMM yyyy")));
}

int MonthGrid::leadingBlanks() const
{
    return m_month.dayOfWeek() - 1;   // in Qt Monday = 1
}

MonthGrid::Metrics MonthGrid::metrics(int width) const
{
    Metrics m;
    m.gap = m_compact ? 3 : 4;
    m.top = kNav + (m_compact ? 8 : 14);
    m.gridTop = m.top + (m_compact ? 14 : 17);
    m.cell = qMax(16, (width - 6 * m.gap) / 7);
    if (m_compact)
        m.cell = qMin(m.cell, kCompactCellMax);
    m.rows = (leadingBlanks() + m_month.daysInMonth() + 6) / 7;
    // The big calendar spans the full width; the small one is exactly its cells wide and centred.
    m.span = m_compact ? 7 * m.cell + 6 * m.gap : width;
    m.left = (width - m.span) / 2;
    return m;
}

int MonthGrid::heightForWidth(int width) const
{
    const Metrics m = metrics(width);
    return m.gridTop + m.rows * m.cell + (m.rows - 1) * m.gap;
}

QSize MonthGrid::sizeHint() const
{
    const int w = m_compact ? 196 : 380;
    return {w, heightForWidth(w)};
}

QSize MonthGrid::minimumSizeHint() const
{
    return {7 * 24 + 6 * 3, heightForWidth(7 * 24 + 6 * 3)};
}

QRect MonthGrid::dayRect(const QDate &date) const
{
    if (date.year() != m_month.year() || date.month() != m_month.month())
        return {};
    const Metrics m = metrics(width());
    const int index = leadingBlanks() + date.day() - 1;
    const int row = index / 7;
    return {columnX(index % 7, m), m.gridTop + row * (m.cell + m.gap), m.cell, m.cell};
}

int MonthGrid::columnX(int col, const Metrics &m) const
{
    // Cells fill the grid width: the remainder of the division is spread across columns.
    const int extra = m.span - (7 * m.cell + 6 * m.gap);
    return m.left + col * (m.cell + m.gap) + extra * col / 6;
}

QDate MonthGrid::dayAt(const QPoint &pos) const
{
    // At most 31 days: a simple loop is faster and clearer than any formula.
    for (int day = 1; day <= m_month.daysInMonth(); ++day) {
        const QDate d(m_month.year(), m_month.month(), day);
        if (dayRect(d).contains(pos))
            return d;
    }
    return {};
}

void MonthGrid::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // Arrows sit at the grid edges (the small calendar's grid is narrower than the card).
    const Metrics m = metrics(width());
    m_prev->move(m.left, 0);
    m_next->move(m.left + m.span - kNav, 0);
    m_label->setGeometry(m.left + kNav, 0, m.span - 2 * kNav, kNav);
    // Safety net: if the layout didn't ask heightForWidth, keep the required height ourselves.
    const int h = heightForWidth(width());
    if (minimumHeight() != h)
        setMinimumHeight(h);
}

void MonthGrid::paintEvent(QPaintEvent *)
{
    const Theme::Palette &pal = Theme::palette();
    const Metrics m = metrics(width());
    const QDate today = QDate::currentDate();

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Weekday names.
    QFont small = Theme::mono(9);
    p.setFont(small);
    p.setPen(pal.muted2);
    for (int col = 0; col < 7; ++col) {
        p.drawText(QRect(columnX(col, m), m.top, m.cell, m.gridTop - m.top - 4), Qt::AlignHCenter | Qt::AlignBottom,
                   QLatin1String(kWeekdays[col]));
    }

    const QFont normal = Theme::mono(m_compact ? 10 : 12);
    QFont bold = normal;
    bold.setBold(true);

    for (int day = 1; day <= m_month.daysInMonth(); ++day) {
        const QDate d(m_month.year(), m_month.month(), day);
        const QRectF r = QRectF(dayRect(d)).adjusted(1, 1, -1, -1);
        const bool marked = m_marks.contains(d);
        const bool selected = d == m_selected;

        // Border: accent when selected, dark accent for today, lighter on hover.
        QColor border = pal.cellBorder;
        if (selected)
            border = pal.accent;
        else if (d == today)
            border = pal.accentDark;
        else if (d == m_hover)
            border = pal.hoverBorder;
        else if (marked)
            border = Qt::transparent;

        p.setPen(QPen(border, 2));
        p.setBrush(marked ? m_markColor : pal.bg);
        p.drawRoundedRect(r, 6, 6);

        p.setFont(selected || marked ? bold : normal);
        p.setPen(marked ? pal.ink : selected ? pal.accent : pal.muted);
        p.drawText(r, Qt::AlignCenter, QString::number(day));

        if (m_dots.contains(d)) {
            p.setPen(Qt::NoPen);
            p.setBrush(pal.accent);
            p.drawEllipse(QPointF(r.center().x(), r.bottom() - 5), 2, 2);
        }
    }
}

void MonthGrid::mouseMoveEvent(QMouseEvent *event)
{
    const QDate d = dayAt(event->position().toPoint());
    setCursor(d.isValid() ? Qt::PointingHandCursor : Qt::ArrowCursor);
    if (d != m_hover) {
        m_hover = d;
        update();
    }
}

void MonthGrid::leaveEvent(QEvent *)
{
    m_hover = QDate();
    update();
}

void MonthGrid::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;
    const QDate d = dayAt(event->position().toPoint());
    if (d.isValid())
        emit dayClicked(d);
}

} // namespace compass
