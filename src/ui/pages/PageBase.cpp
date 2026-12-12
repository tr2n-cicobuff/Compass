// PageBase.cpp

#include "PageBase.h"

namespace compass {

PageBase::PageBase(AppData *app, AppData::Parts watched, QWidget *parent)
    : QWidget(parent)
    , m_app(app)
    , m_watched(watched)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(0);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        m_dirty = false;
        rebuild();
    });
    connect(m_app, &AppData::changed, this, [this](AppData::Parts parts) {
        if ((parts & m_watched) && !m_ownChange)
            refresh();
    });
}

void PageBase::refresh()
{
    if (isVisible())
        m_timer.start();
    else
        m_dirty = true;
}

void PageBase::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_dirty) {
        // Build right away, before the first paint, so the stale version doesn't flash.
        m_dirty = false;
        m_timer.stop();
        rebuild();
    }
}

} // namespace compass
