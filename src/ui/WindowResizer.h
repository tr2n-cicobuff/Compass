// WindowResizer.h — resizing a frameless window by its edges and corners.
//
// A window with Qt::FramelessWindowHint has no system frame to drag.
// The helper watches the mouse: near an edge (6 px) it shows a resize cursor, a press starts a system resize
// via QWindow::startSystemResize(). The system does the resizing, so
// screen-edge snapping and Windows animations work too.
//
// The filter sits on the QWindow, not on widgets: the window gets every mouse move, even over
// buttons and fields without mouseTracking.

#pragma once

#include <QObject>
#include <QPoint>
#include <QSize>

class QWidget;

namespace compass {

class WindowResizer : public QObject
{
    Q_OBJECT

public:
    static constexpr int kMargin = 6;

    explicit WindowResizer(QWidget *window);
    ~WindowResizer() override;

    // Which edges are under the point (window coordinates). Empty: not near an edge. A pure function, for tests.
    static Qt::Edges edgesAt(const QPoint &pos, const QSize &size, int margin = kMargin);
    static Qt::CursorShape cursorFor(Qt::Edges edges);

    Qt::Edges hoveredEdges() const { return m_hovered; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setHovered(Qt::Edges edges);

    QWidget *m_window;
    Qt::Edges m_hovered;
    bool m_cursorOverridden = false;
};

} // namespace compass
