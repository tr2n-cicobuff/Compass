// HomeLogic.h — the home page built from widgets, the schedule and the daily checklist. No windows.
//
// The home layout is a list of HomeWidget {type, param} in Data::home, top to bottom.
// Each widget can be on the home page only once. param is used only by
// a custom section widget: it holds the section id.

#pragma once

#include "Models.h"

#include <QList>

namespace compass::HomeLogic {

// Widget types (strings in data.json).
inline constexpr char kTaskOfDay[] = "taskOfDay";
inline constexpr char kCheckin[] = "checkin";
inline constexpr char kTasks[] = "tasks";
inline constexpr char kSchedule[] = "schedule";
inline constexpr char kChecklist[] = "checklist";
inline constexpr char kMiniCalendar[] = "miniCalendar";
inline constexpr char kSection[] = "section";

// Widgets that can actually be shown: unknown types and sections
// that no longer exist are skipped (e.g. after importing an old file).
QList<HomeWidget> layout(const Data &data);

// What else can go on the home page: built-in widgets and custom sections not on it yet.
QList<HomeWidget> available(const Data &data);

// Name for the editor: "task of the day", "daily checklist", a section name...
QString label(const Data &data, const HomeWidget &widget);

// index is the position in layout(). Unknown widgets are removed from data.home in the process.
// A new widget goes to the end, into the column with fewer widgets. A duplicate returns false.
bool addWidget(Data &data, const HomeWidget &widget);
bool moveWidget(Data &data, int index, int delta);           // -1 up, +1 down
bool removeWidget(Data &data, int index);
// Widget column in a wide window (0: left, 1: right).
bool setColumn(Data &data, int index, int column);

// ---- schedule ----

ScheduleItem *addScheduleItem(Data &data, int weekday, const QTime &time, const QString &title);
bool removeScheduleItem(Data &data, const QString &id);
// Items of a weekday by time; untimed items go last.
QList<const ScheduleItem *> scheduleFor(const Data &data, int weekday);

// ---- daily checklist ----

ChecklistItem *addChecklistItem(Data &data, const QString &title);
bool removeChecklistItem(Data &data, const QString &id);
bool toggleChecklistItem(Data &data, const QString &id, const QDate &today);
inline bool isDone(const ChecklistItem &item, const QDate &today) { return item.doneOn == today; }
int doneCount(const Data &data, const QDate &today);

} // namespace compass::HomeLogic
