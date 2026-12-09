// TaskLogic.cpp

#include "TaskLogic.h"

#include <algorithm>

namespace compass::TaskLogic {

namespace {

constexpr qint64 kDayMs = 24LL * 60 * 60 * 1000;

// Find a task's index in the list (or -1).
qsizetype indexOf(const Data &data, const QString &id)
{
    for (qsizetype i = 0; i < data.tasks.size(); ++i) {
        if (data.tasks[i].id == id)
            return i;
    }
    return -1;
}

// Shared template for "find a task and do something with it".
template <typename Fn>
bool withTask(Data &data, const QString &id, Fn &&fn)
{
    Task *t = find(data, id);
    if (!t)
        return false;
    fn(*t);
    return true;
}

bool isExpired(const Task &t, const QDateTime &now)
{
    return t.done && t.completedAt.isValid() && t.completedAt.msecsTo(now) > kDayMs;
}

} // namespace

Task *find(Data &data, const QString &id)
{
    const qsizetype i = indexOf(data, id);
    return i < 0 ? nullptr : &data.tasks[i];
}

const Task *find(const Data &data, const QString &id)
{
    const qsizetype i = indexOf(data, id);
    return i < 0 ? nullptr : &data.tasks[i];
}

Task *add(Data &data, const QString &text, const QDateTime &now, const QDate &dueDate)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty())
        return nullptr;
    Task t;
    t.id = newId();
    t.text = trimmed;
    t.createdAt = now;
    t.dueDate = dueDate;
    data.tasks.prepend(std::move(t));
    return &data.tasks.first();
}

bool toggleDone(Data &data, const QString &id, const QDateTime &now)
{
    return withTask(data, id, [&](Task &t) {
        t.done = !t.done;
        t.completedAt = t.done ? now : QDateTime();
        if (t.done && data.mainTaskId == id)
            data.mainTaskId.clear();   // a done task cannot be the task of the day
    });
}

bool remove(Data &data, const QString &id)
{
    const qsizetype i = indexOf(data, id);
    if (i < 0)
        return false;
    data.tasks.removeAt(i);
    if (data.mainTaskId == id)
        data.mainTaskId.clear();
    return true;
}

bool togglePin(Data &data, const QString &id)
{
    const Task *t = find(data, id);
    if (!t || t->done)
        return false;
    data.mainTaskId = data.mainTaskId == id ? QString() : id;
    return true;
}

bool snoozeUntilTomorrow(Data &data, const QString &id, const QDate &today)
{
    return withTask(data, id, [&](Task &t) {
        t.snoozedUntil = today.addDays(1);
        if (data.mainTaskId == id)
            data.mainTaskId.clear();
    });
}

bool restore(Data &data, const QString &id)
{
    return withTask(data, id, [](Task &t) { t.snoozedUntil = QDate(); });
}

bool setNote(Data &data, const QString &id, const QString &note)
{
    return withTask(data, id, [&](Task &t) { t.note = note.trimmed(); });
}

bool setDueDate(Data &data, const QString &id, const QDate &date)
{
    return withTask(data, id, [&](Task &t) { t.dueDate = date; });
}

bool setDueTime(Data &data, const QString &id, const QTime &time)
{
    return withTask(data, id, [&](Task &t) { t.dueTime = time; });
}

bool hasExpiredDone(const Data &data, const QDateTime &now)
{
    return std::any_of(data.tasks.cbegin(), data.tasks.cend(),
                       [&](const Task &t) { return isExpired(t, now); });
}

int removeExpiredDone(Data &data, const QDateTime &now)
{
    // removeIf walks the list once and shifts the remaining items, with no extra copies.
    return int(data.tasks.removeIf([&](const Task &t) { return isExpired(t, now); }));
}

bool isSnoozed(const Task &task, const QDate &today)
{
    return task.snoozedUntil.isValid() && task.snoozedUntil > today;
}

QList<const Task *> openTasks(const Data &data, const QDate &today)
{
    QList<const Task *> out;
    for (const Task &t : data.tasks) {
        if (!t.done && !isSnoozed(t, today))
            out << &t;
    }
    return out;
}

QList<const Task *> snoozedTasks(const Data &data, const QDate &today)
{
    QList<const Task *> out;
    for (const Task &t : data.tasks) {
        if (!t.done && isSnoozed(t, today))
            out << &t;
    }
    return out;
}

QList<const Task *> doneTasks(const Data &data)
{
    QList<const Task *> out;
    for (const Task &t : data.tasks) {
        if (t.done)
            out << &t;
    }
    return out;
}

QList<const Task *> tasksOn(const Data &data, const QDate &day)
{
    QList<const Task *> out;
    for (const Task &t : data.tasks) {
        if (t.dueDate == day)
            out << &t;
    }
    return out;
}

int notDoneCount(const Data &data)
{
    return int(std::count_if(data.tasks.cbegin(), data.tasks.cend(), [](const Task &t) { return !t.done; }));
}

QSet<QDate> datesWithOpenTasks(const Data &data, int year, int month)
{
    QSet<QDate> out;
    for (const Task &t : data.tasks) {
        if (!t.done && t.dueDate.isValid() && t.dueDate.year() == year && t.dueDate.month() == month)
            out.insert(t.dueDate);
    }
    return out;
}

QList<const Task *> urgentTasks(const Data &data, const QDateTime &now)
{
    const QDate today = now.date();
    const QTime time = now.time();
    QList<const Task *> out;
    for (const Task &t : data.tasks) {
        if (t.done || !t.dueDate.isValid() || t.dueDate > today)
            continue;
        // Past days always; today if there is no time or it has already passed.
        if (t.dueDate < today || !t.dueTime.isValid() || t.dueTime <= time)
            out << &t;
    }
    std::sort(out.begin(), out.end(), [](const Task *a, const Task *b) {
        if (a->dueDate != b->dueDate)
            return a->dueDate < b->dueDate;
        if (a->dueTime.isValid() != b->dueTime.isValid())
            return !a->dueTime.isValid();   // untimed first
        return a->dueTime < b->dueTime;
    });
    return out;
}

std::optional<QTime> parseTime(const QString &text)
{
    QString digits;
    for (const QChar c : text) {
        if (c.isDigit())
            digits += c;
        else if (c != QLatin1Char(':') && !c.isSpace())
            return std::nullopt;   // letters and the like are invalid right away
    }
    if (digits.size() < 3 || digits.size() > 4)
        return std::nullopt;
    const int minutes = digits.right(2).toInt();
    const int hours = digits.left(digits.size() - 2).toInt();
    if (hours > 23 || minutes > 59)
        return std::nullopt;
    return QTime(hours, minutes);
}

QString autoColon(const QString &typed)
{
    QString digits;
    for (const QChar c : typed) {
        if (c.isDigit())
            digits += c;
    }
    digits.truncate(4);
    if (digits.size() >= 3)
        digits.insert(digits.size() - 2, QLatin1Char(':'));
    return digits;
}

} // namespace compass::TaskLogic
