// HomeLogic.cpp

#include "HomeLogic.h"

#include "SectionLogic.h"

#include <algorithm>

namespace compass::HomeLogic {

namespace {

struct Builtin
{
    const char *type;
    const char *label;
};

// Built-in widgets in the order the editor offers them.
constexpr Builtin kBuiltins[] = {
    {kTaskOfDay, "task of the day"}, {kCheckin, "check-in"},        {kTasks, "tasks"},
    {kSchedule, "schedule"},         {kChecklist, "daily checklist"}, {kMiniCalendar, "mini calendar"},
};

bool isBuiltin(const QString &type)
{
    return std::any_of(std::begin(kBuiltins), std::end(kBuiltins),
                       [&](const Builtin &b) { return type == QLatin1String(b.type); });
}

bool isShowable(const Data &data, const HomeWidget &w)
{
    if (w.type == QLatin1String(kSection))
        return SectionLogic::find(data, w.param) != nullptr;
    return isBuiltin(w.type);
}

} // namespace

QList<HomeWidget> layout(const Data &data)
{
    QList<HomeWidget> out;
    out.reserve(data.home.size());
    for (const HomeWidget &w : data.home) {
        if (isShowable(data, w) && !out.contains(w))
            out.append(w);
    }
    return out;
}

QList<HomeWidget> available(const Data &data)
{
    const QList<HomeWidget> current = layout(data);
    QList<HomeWidget> out;
    for (const Builtin &b : kBuiltins) {
        const HomeWidget w{QLatin1String(b.type), QString()};
        if (!current.contains(w))
            out.append(w);
    }
    for (const CustomSection &s : data.customSections) {
        const HomeWidget w{QLatin1String(kSection), s.id};
        if (!current.contains(w))
            out.append(w);
    }
    return out;
}

QString label(const Data &data, const HomeWidget &widget)
{
    if (widget.type == QLatin1String(kSection)) {
        const CustomSection *s = SectionLogic::find(data, widget.param);
        return s ? s->name : QStringLiteral("section");
    }
    for (const Builtin &b : kBuiltins) {
        if (widget.type == QLatin1String(b.type))
            return QLatin1String(b.label);
    }
    return widget.type;
}

// The editor shows layout(), so before changing the layout remove from data.home
// what isn't shown; otherwise editor row numbers and data indices would diverge.
void normalize(Data &data)
{
    data.home = layout(data);
}

bool addWidget(Data &data, const HomeWidget &widget)
{
    normalize(data);
    if (!isShowable(data, widget) || data.home.contains(widget))
        return false;
    // The column with fewer widgets; on a tie, the left one.
    const auto right = std::count_if(data.home.cbegin(), data.home.cend(), [](const HomeWidget &w) { return w.column == 1; });
    HomeWidget w = widget;
    w.column = right < data.home.size() - right ? 1 : 0;
    data.home.append(w);
    return true;
}

bool moveWidget(Data &data, int index, int delta)
{
    normalize(data);
    const int to = index + delta;
    if (index < 0 || index >= data.home.size() || to < 0 || to >= data.home.size())
        return false;
    data.home.move(index, to);
    return true;
}

bool removeWidget(Data &data, int index)
{
    normalize(data);
    if (index < 0 || index >= data.home.size())
        return false;
    data.home.removeAt(index);
    return true;
}

bool setColumn(Data &data, int index, int column)
{
    normalize(data);
    if (index < 0 || index >= data.home.size() || (column != 0 && column != 1) || data.home[index].column == column)
        return false;
    data.home[index].column = column;
    return true;
}

// ---- schedule ----

ScheduleItem *addScheduleItem(Data &data, int weekday, const QTime &time, const QString &title)
{
    const QString t = title.trimmed();
    if (t.isEmpty() || weekday < 1 || weekday > 7)
        return nullptr;
    ScheduleItem item;
    item.id = newId();
    item.weekday = weekday;
    item.time = time;
    item.title = t;
    data.schedule.append(std::move(item));
    return &data.schedule.last();
}

bool removeScheduleItem(Data &data, const QString &id)
{
    return data.schedule.removeIf([&](const ScheduleItem &i) { return i.id == id; }) > 0;
}

QList<const ScheduleItem *> scheduleFor(const Data &data, int weekday)
{
    QList<const ScheduleItem *> out;
    for (const ScheduleItem &i : data.schedule) {
        if (i.weekday == weekday)
            out.append(&i);
    }
    std::stable_sort(out.begin(), out.end(), [](const ScheduleItem *a, const ScheduleItem *b) {
        if (a->time.isValid() != b->time.isValid())
            return a->time.isValid();   // timed ones first
        return a->time < b->time;
    });
    return out;
}

// ---- checklist ----

ChecklistItem *addChecklistItem(Data &data, const QString &title)
{
    const QString t = title.trimmed();
    if (t.isEmpty())
        return nullptr;
    ChecklistItem item;
    item.id = newId();
    item.title = t;
    data.checklist.append(std::move(item));
    return &data.checklist.last();
}

bool removeChecklistItem(Data &data, const QString &id)
{
    return data.checklist.removeIf([&](const ChecklistItem &i) { return i.id == id; }) > 0;
}

bool toggleChecklistItem(Data &data, const QString &id, const QDate &today)
{
    for (ChecklistItem &i : data.checklist) {
        if (i.id == id) {
            i.doneOn = isDone(i, today) ? QDate() : today;
            return true;
        }
    }
    return false;
}

int doneCount(const Data &data, const QDate &today)
{
    return int(std::count_if(data.checklist.cbegin(), data.checklist.cend(),
                             [&](const ChecklistItem &i) { return isDone(i, today); }));
}

} // namespace compass::HomeLogic
