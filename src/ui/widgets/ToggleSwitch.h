// ToggleSwitch.h — a pixel-style on/off switch, as in the HTML version.
//
//   off: [■    ]  grey        on: [    ■]  accent colour
//
// It is an ordinary checkable button (QAbstractButton): toggled(bool) and isChecked()
// work like QCheckBox, but it paints itself.

#pragma once

#include <QAbstractButton>

namespace compass {

class ToggleSwitch : public QAbstractButton
{
    Q_OBJECT

public:
    explicit ToggleSwitch(const QString &accessibleName, QWidget *parent = nullptr);
    QSize sizeHint() const override { return {40, 22}; }

protected:
    void paintEvent(QPaintEvent *event) override;
};

// A settings row: label on the left, switch on the right.
QWidget *toggleRow(const QString &label, ToggleSwitch *toggle, QWidget *parent);

} // namespace compass
