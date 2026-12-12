// Chips.cpp

#include "Chips.h"

#include "ui/Theme.h"

#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>

namespace compass {

namespace {

constexpr int kGap = 6;
constexpr int kDot = 20;

QFont chipFont(bool bold)
{
    return Theme::mono(12, bold ? QFont::DemiBold : QFont::Normal);
}

} // namespace

// ======================= ChipButton =======================

ChipButton::ChipButton(const QString &id, const QString &label, const QColor &color, QWidget *parent)
    : QAbstractButton(parent)
    , m_id(id)
    , m_color(color)
{
    setText(label);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setAccessibleName(label);
    setFocusPolicy(Qt::TabFocus);
}

QSize ChipButton::sizeHint() const
{
    const QFontMetrics fm(chipFont(true));   // measured in bold so a chip doesn't change width when selected
    return {fm.horizontalAdvance(text()) + m_padding, fm.height() + 18};
}

void ChipButton::paintEvent(QPaintEvent *)
{
    const Theme::Palette &pal = Theme::palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QColor active = m_color.isValid() ? m_color : pal.accent;
    const QRectF box = QRectF(rect()).adjusted(1, 1, -1, -1);

    if (isChecked()) {
        p.setPen(QPen(active, 2));
        p.setBrush(active);
    } else {
        p.setPen(QPen(underMouse() || hasFocus() ? pal.accent : pal.hoverBorder, 2));
        p.setBrush(pal.bg);
    }
    p.drawRoundedRect(box, 6, 6);

    p.setFont(chipFont(isChecked()));
    p.setPen(isChecked() ? pal.ink : (m_swatch ? active : QColor(0x9A, 0xAA, 0x88)));
    p.drawText(rect(), Qt::AlignCenter, text());
}

// ======================= ChipRow =======================

ChipRow::ChipRow(QWidget *parent)
    : QWidget(parent)
{
    QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

void ChipRow::addChip(const QString &id, const QString &label, const QColor &color)
{
    auto *chip = new ChipButton(id, label, color, this);
    if (m_compact)
        chip->setPadding(16);
    chip->setSwatch(m_swatches);
    connect(chip, &QAbstractButton::clicked, this, [this, id] {
        setSelected(id);
        emit selectionChanged(id);
    });
    m_chips << chip;
    updateGeometry();
}

void ChipRow::setSelected(const QString &id)
{
    m_selected = id;
    for (ChipButton *c : std::as_const(m_chips))
        c->setChecked(c->id() == id);
}

ChipButton *ChipRow::chip(const QString &id) const
{
    for (ChipButton *c : m_chips) {
        if (c->id() == id)
            return c;
    }
    return nullptr;
}

int ChipRow::doLayout(int width, bool apply) const
{
    // Place chips left to right, wrapping to a new row when they don't fit.
    int x = 0, y = 0, rowHeight = 0;
    for (ChipButton *c : m_chips) {
        const QSize s = c->sizeHint();
        if (x > 0 && x + s.width() > width) {
            x = 0;
            y += rowHeight + kGap;
            rowHeight = 0;
        }
        if (apply)
            c->setGeometry(x, y, s.width(), s.height());
        x += s.width() + kGap;
        rowHeight = qMax(rowHeight, s.height());
    }
    return y + rowHeight;
}

int ChipRow::heightForWidth(int width) const
{
    return doLayout(width, false);
}

QSize ChipRow::sizeHint() const
{
    return {320, heightForWidth(320)};
}

QSize ChipRow::minimumSizeHint() const
{
    int widest = 0;
    for (ChipButton *c : m_chips)
        widest = qMax(widest, c->sizeHint().width());
    return {widest, heightForWidth(widest)};
}

void ChipRow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    const int h = doLayout(event->size().width(), true);
    if (minimumHeight() != h)
        setMinimumHeight(h);   // safety net in case the layout didn't ask heightForWidth
}

// ======================= EnergyDots =======================

EnergyDots::EnergyDots(QWidget *parent)
    : QWidget(parent)
{
    setCursor(Qt::PointingHandCursor);
    setFixedSize(sizeHint());
    setAccessibleName(QStringLiteral("energy"));
}

QSize EnergyDots::sizeHint() const
{
    return {5 * kDot + 4 * kGap, kDot};
}

QRect EnergyDots::dotRect(int n) const
{
    return {(n - 1) * (kDot + kGap), 0, kDot, kDot};
}

void EnergyDots::setValue(int value)
{
    value = qBound(1, value, 5);
    if (value == m_value)
        return;
    m_value = value;
    update();
    emit valueChanged(value);
}

void EnergyDots::paintEvent(QPaintEvent *)
{
    const Theme::Palette &pal = Theme::palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    for (int n = 1; n <= 5; ++n) {
        const bool on = n <= m_value;
        p.setPen(QPen(on ? pal.accent : QColor(0x4A, 0x4A, 0x3A), 2));
        p.setBrush(on ? pal.accent : QColor(0x2A, 0x2A, 0x1F));
        p.drawRoundedRect(QRectF(dotRect(n)).adjusted(1, 1, -1, -1), 4, 4);
    }
}

void EnergyDots::mouseReleaseEvent(QMouseEvent *event)
{
    for (int n = 1; n <= 5; ++n) {
        if (dotRect(n).contains(event->position().toPoint())) {
            setValue(n);
            return;
        }
    }
}

} // namespace compass
