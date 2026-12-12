// PageBase.h — common page base: "rebuild when my data changes".
//
// How it works:
//   1. A page declares which data parts it cares about (e.g. AppData::Tasks).
//   2. changed(Tasks) arrives: if the page is visible, a rebuild is queued
//      (0 ms timer); if hidden, it is just marked dirty.
//   3. Several changes in a row produce one rebuild (the timer restarts).
//   4. A hidden page rebuilds only when it is opened (showEvent).
//
// Why not rebuild immediately: a task row button emits a signal → data changes →
// deleting rows right then would delete the button whose signal is still running.
// Through the queue the rebuild happens after the signal has finished.

#pragma once

#include "core/AppData.h"

#include <QTimer>
#include <QWidget>

#include <utility>

namespace compass {

class PageBase : public QWidget
{
    Q_OBJECT

public:
    PageBase(AppData *app, AppData::Parts watched, QWidget *parent = nullptr);

    // Request a rebuild (e.g. a new day has started).
    void refresh();

protected:
    virtual void rebuild() = 0;
    AppData *app() const { return m_app; }
    void markDirty() { m_dirty = true; }   // rebuild on next show

    // Change data without rebuilding this page. For in-place editing:
    // you type in a field, the text is saved, and the field is not recreated and keeps focus.
    // Other pages watching this data update as usual.
    template <typename Fn>
    void modifyHere(AppData::Parts parts, Fn &&fn)
    {
        m_ownChange = true;
        m_app->modify(parts, std::forward<Fn>(fn));
        m_ownChange = false;
    }
    void showEvent(QShowEvent *event) override;

private:
    AppData *m_app;
    AppData::Parts m_watched;
    QTimer m_timer;
    bool m_dirty = true;   // a new page has never been built
    bool m_ownChange = false;
};

} // namespace compass
