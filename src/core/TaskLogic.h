// TaskLogic.h — everything you can do with tasks, without windows.
//
// A namespace, not a class: the logic has no state of its own; it only changes
// the given Data or computes something from it. That makes it easy to test:
// pass data and "now" → check the result.
//
// "Now" is always passed as a parameter, never read inside the functions.
// So a test can say "it is 23:59 on 31 December" and check the midnight rollover.
//
// Functions that change a task by id return false if there is no such task.

#pragma once

#include "Models.h"

#include <QDate>
#include <QDateTime>
#include <QList>
#include <QSet>
#include <QTime>

#include <optional>

namespace compass::TaskLogic {

// ---- lookup ----
Task *find(Data &data, const QString &id);
const Task *find(const Data &data, const QString &id);

// ---- changes ----

// A new task goes to the top of the list (as in the HTML version). Empty text → nullptr.
Task *add(Data &data, const QString &text, const QDateTime &now, const QDate &dueDate = {});
bool toggleDone(Data &data, const QString &id, const QDateTime &now);
bool remove(Data &data, const QString &id);
bool togglePin(Data &data, const QString &id);          // ★ task of the day (again to unset)
bool snoozeUntilTomorrow(Data &data, const QString &id, const QDate &today);
bool restore(Data &data, const QString &id);             // bring back from snoozed
bool setNote(Data &data, const QString &id, const QString &note);
bool setDueDate(Data &data, const QString &id, const QDate &date);
bool setDueTime(Data &data, const QString &id, const QTime &time);  // empty time clears it

// Done tasks disappear a day after completion.
bool hasExpiredDone(const Data &data, const QDateTime &now);
int removeExpiredDone(Data &data, const QDateTime &now);  // returns how many were removed

// ---- queries for pages (pointers live until the next data change) ----
bool isSnoozed(const Task &task, const QDate &today);
QList<const Task *> openTasks(const Data &data, const QDate &today);    // not done and not snoozed
QList<const Task *> snoozedTasks(const Data &data, const QDate &today);
QList<const Task *> doneTasks(const Data &data);
QList<const Task *> tasksOn(const Data &data, const QDate &day);       // all tasks with this date
int notDoneCount(const Data &data);                                     // "open tasks: N" in the header
QSet<QDate> datesWithOpenTasks(const Data &data, int year, int month);  // dots in the calendar

// Overdue tasks and today's tasks whose time has come (for the bell).
// Sorted by date and time; untimed tasks come before timed ones on the same day.
QList<const Task *> urgentTasks(const Data &data, const QDateTime &now);

// ---- time in the "hh:mm" field ----

// "1430", "14:30", "930", "9:30" → 14:30 / 09:30. Invalid ("2560", "abc") → empty.
std::optional<QTime> parseTime(const QString &text);
// While digits are typed, insert the colon: "1150" → "11:50", "115" → "1:15".
QString autoColon(const QString &typed);

} // namespace compass::TaskLogic
