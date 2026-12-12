// NotifyLogic.cpp

#include "NotifyLogic.h"

#include "TaskLogic.h"

namespace compass::NotifyLogic {

namespace {

QString titleFor(int minutes)
{
    switch (minutes) {
    case 0:  return QStringLiteral("Compass: deadline now");
    case 60: return QStringLiteral("Compass: in 1 hour");
    default: return QStringLiteral("Compass: in %1 minutes").arg(minutes);
    }
}

} // namespace

QList<Reminder> due(const Data &data, const QDateTime &from, const QDateTime &to)
{
    QList<Reminder> out;
    if (!from.isValid() || !to.isValid() || to <= from)
        return out;
    for (const Task &t : data.tasks) {
        if (t.done || !t.dueDate.isValid() || !t.dueTime.isValid() || TaskLogic::isSnoozed(t, to.date()))
            continue;
        const QDateTime deadline(t.dueDate, t.dueTime);
        // Thresholds go from far to near: the last match is the one closest to the deadline.
        int found = -1;
        for (int minutes : kMinutesBefore) {
            const QDateTime moment = deadline.addSecs(-60LL * minutes);
            if (moment > from && moment <= to && moment.secsTo(to) <= 60LL * kStaleMinutes)
                found = minutes;
        }
        if (found >= 0)
            out.append({t.id, found, titleFor(found), t.text});
    }
    return out;
}

} // namespace compass::NotifyLogic
