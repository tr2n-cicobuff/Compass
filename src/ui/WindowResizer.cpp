// WindowResizer.cpp

#include "WindowResizer.h"

#include <QApplication>
#include <QMouseEvent>
#include <QWidget>
#include <QWindow>

namespace compass {

WindowResizer::WindowResizer(QWidget *window)
    : QObject(window)
    , m_window(window)
{
    // The QWindow exists once the widget becomes a window; create it right away.
    m_window->winId();
    m_window->windowHandle()->installEventFilter(this);
}

WindowResizer::~WindowResizer()
{
    if (m_cursorOverridden)
        QApplication::restoreOverrideCursor();   // don't leave the resize cursor on the whole app
}

Qt::Edges WindowResizer::edgesAt(const QPoint &pos, const QSize &size, int margin)
{
    Qt::Edges edges;
    if (pos.x() < margin)
        edges |= Qt::LeftEdge;
    else if (pos.x() >= size.width() - margin)
        edges |= Qt::RightEdge;
    if (pos.y() < margin)
        edges |= Qt::TopEdge;
    else if (pos.y() >= size.height() - margin)
        edges |= Qt::BottomEdge;
    return edges;
}

Qt::CursorShape WindowResizer::cursorFor(Qt::Edges edges)
{
    const bool l = edges & Qt::LeftEdge, r = edges & Qt::RightEdge;
    const bool t = edges & Qt::TopEdge, b = edges & Qt::BottomEdge;
    if ((l && t) || (r && b))
        return Qt::SizeFDiagCursor;   // ↖↘
    if ((r && t) || (l && b))
        return Qt::SizeBDiagCursor;   // ↗↙
    if (l || r)
        return Qt::SizeHorCursor;
    if (t || b)
        return Qt::SizeVerCursor;
    return Qt::ArrowCursor;
}

void WindowResizer::setHovered(Qt::Edges edges)
{
    if (edges == m_hovered)
        return;
    m_hovered = edges;
    // An override cursor: otherwise a button at the edge would show its own pointing hand.
    if (m_cursorOverridden) {
        QApplication::restoreOverrideCursor();
        m_cursorOverridden = false;
    }
    if (edges) {
        QApplication::setOverrideCursor(cursorFor(edges));
        m_cursorOverridden = true;
    }
}

bool WindowResizer::eventFilter(QObject *watched, QEvent *event)
{
    // A maximized window is not resized.
    if (m_window->isMaximized() || m_window->isFullScreen()) {
        setHovered({});
        return QObject::eventFilter(watched, event);
    }
    switch (event->type()) {
    case QEvent::MouseMove: {
        auto *e = static_cast<QMouseEvent *>(event);
        if (e->buttons() == Qt::NoButton)
            setHovered(edgesAt(e->position().toPoint(), m_window->size()));
        break;
    }
    case QEvent::MouseButtonPress: {
        auto *e = static_cast<QMouseEvent *>(event);
        const Qt::Edges edges = edgesAt(e->position().toPoint(), m_window->size());
        if (e->button() == Qt::LeftButton && edges) {
            m_window->windowHandle()->startSystemResize(edges);
            return true;   // a press at the edge resizes instead of clicking the widget underneath
        }
        break;
    }
    case QEvent::Leave:
        setHovered({});
        break;
    default:
        break;
    }
    return QObject::eventFilter(watched, event);
}

} // namespace compass
