// TitleBar.h — custom title bar instead of the standard window frame.
//
// The window is frameless (Qt::FramelessWindowHint), so the
// minimize / maximize / close buttons and dragging are done here.
// Dragging is handed to the system via startSystemMove(), so
// snapping to screen edges works like for normal windows.

#pragma once

#include <QWidget>

class QLabel;
class QToolButton;

namespace compass {

class TitleBar : public QWidget
{
    Q_OBJECT

public:
    explicit TitleBar(QWidget *parent = nullptr);

    // Window was maximized or restored: update the button icon.
    void setMaximized(bool maximized);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    void toggleMaximized();

    QLabel *m_title = nullptr;
    QToolButton *m_max = nullptr;
};

} // namespace compass
