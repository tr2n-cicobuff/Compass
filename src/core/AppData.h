// AppData.h — the single place where all data lives at runtime.
//
// Windows read data via data() (read-only) and change it via modify().
// After every change AppData emits changed() with flags saying which part
// of the data changed. A window redraws only what concerns it, and Storage
// uses the same signal to schedule a save.
//
// Pages don't know about each other: a task checked in the calendar → AppData emits
// changed(Tasks) → home, the task list and the bell update themselves.

#pragma once

#include "Models.h"

#include <QFlags>
#include <QObject>

#include <utility>

namespace compass {

class AppData : public QObject
{
    Q_OBJECT

public:
    // Data parts. Flags can be combined: Tasks | Settings.
    enum Part {
        Tasks    = 1 << 0,
        Checkins = 1 << 1,
        Journal  = 1 << 2,
        Projects = 1 << 3,
        Reviews  = 1 << 4,   // games, media, wishlist, "now playing/watching"
        Sections = 1 << 5,   // custom sections
        Home     = 1 << 6,   // home page layout
        Prefs    = 1 << 7,   // Settings (not named Settings to avoid clashing with the struct)
        All      = 0xFF
    };
    Q_DECLARE_FLAGS(Parts, Part)
    Q_FLAG(Parts)

    explicit AppData(QObject *parent = nullptr);

    const Data &data() const { return m_data; }

    // Replace all data at once (loading a file, importing a backup).
    void replaceAll(Data data);

    // Change data: fn receives Data& and edits it, then changed(parts) is emitted.
    // Example: app.modify(AppData::Tasks, [](Data &d) { d.tasks.append(task); });
    template <typename Fn>
    void modify(Parts parts, Fn &&fn)
    {
        std::forward<Fn>(fn)(m_data);
        emit changed(parts);
    }

signals:
    void changed(compass::AppData::Parts parts);

private:
    Data m_data;
};

} // namespace compass

Q_DECLARE_OPERATORS_FOR_FLAGS(compass::AppData::Parts)
