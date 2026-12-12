// ToggleSwitch.cpp

#include "ToggleSwitch.h"

#include "ui/Theme.h"

#include <QBoxLayout>
#include <QLabel>
#include <QPainter>

namespace compass {

ToggleSwitch::ToggleSwitch(const QString &accessibleName, QWidget *parent)
    : QAbstractButton(parent)
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setAccessibleName(accessibleName);
    setFixedSize(sizeHint());
}

void ToggleSwitch::paintEvent(QPaintEvent *)
{
    const Theme::Palette &pal = Theme::palette();
    QPainter p(this);
    // No antialiasing: square edges, like pixel art.
    const QRect track = rect().adjusted(1, 1, -1, -1);
    const QColor edge = isChecked() ? pal.accent : (underMouse() ? pal.hoverBorder : pal.panelBorder);
    p.fillRect(track, isChecked() ? pal.activeBg : pal.bg);
    p.setPen(QPen(edge, 2));
    p.drawRect(track.adjusted(1, 1, -1, -1));
    const int knob = height() - 10;
    const int x = isChecked() ? width() - 5 - knob : 5;
    p.fillRect(QRect(x, 5, knob, knob), isChecked() ? pal.accent : pal.muted);
}

QWidget *toggleRow(const QString &label, ToggleSwitch *toggle, QWidget *parent)
{
    auto *row = new QWidget(parent);
    auto *text = new QLabel(label, row);
    text->setObjectName(QStringLiteral("TaskText"));
    text->setWordWrap(true);
    toggle->setParent(row);
    auto *h = new QHBoxLayout(row);
    h->setContentsMargins(0, 4, 0, 4);
    h->addWidget(text, 1);
    h->addWidget(toggle);
    return row;
}

} // namespace compass
