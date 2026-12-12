// NotifyLogic.h — which deadline reminders are due. No GUI.
//
// As in the HTML version: for tasks with a date and time, 1 hour, 30 minutes and 5 minutes before
// and at the deadline. A timer checks every 15 seconds.
//
// The function gets two points, the previous check (from) and now (to), and returns
// the thresholds that fall into (from, to]. So there is no need to remember
// what was already sent: each threshold falls into exactly one interval. And after start-up
// from = "now", so old deadlines don't pour out all at once.

#pragma once

#include "Models.h"

#include <QDateTime>
#include <QList>

#include <array>

namespace compass::NotifyLogic {

// How many minutes before the deadline to remind (0: at the deadline).
inline constexpr std::array<int, 4> kMinutesBefore{60, 30, 5, 0};

// If the computer slept and a check missed a threshold by more than 10 minutes, a reminder
// is too late to be useful, so that threshold is skipped.
inline constexpr int kStaleMinutes = 10;

struct Reminder
{
    QString taskId;
    int minutesBefore = 0;
    QString title;   // «in 30 minutes» / «deadline now»
    QString body;    // task text
};

// At most one reminder per task per check (the threshold closest to the deadline).
// Done, snoozed and time-less tasks get no reminders.
QList<Reminder> due(const Data &data, const QDateTime &from, const QDateTime &to);

} // namespace compass::NotifyLogic
