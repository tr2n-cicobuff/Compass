// MoodStats.cpp

#include "MoodStats.h"

#include <algorithm>
#include <map>

namespace compass::MoodStats {

namespace {

constexpr qint64 kTwoWeeksMs = 14LL * 24 * 60 * 60 * 1000;

bool isNegative(const QString &mood)
{
    return mood == QLatin1String("heavy") || mood == QLatin1String("wired") || mood == QLatin1String("restless");
}

bool isOld(const Checkin &c, const QDateTime &now)
{
    return c.createdAt.isValid() && c.createdAt.msecsTo(now) >= kTwoWeeksMs;
}

} // namespace

const MoodInfo *find(const QString &id)
{
    for (const MoodInfo &m : kMoods) {
        if (id == QLatin1String(m.id))
            return &m;
    }
    return nullptr;
}

QColor color(const QString &id)
{
    const MoodInfo *m = find(id);
    return m ? QColor::fromRgb(m->color) : QColor(0x8F, 0x8F, 0x8F);
}

Checkin &add(Data &data, const QString &mood, int energy, const QString &sleep, const QString &note,
             const QDateTime &now)
{
    Checkin c;
    c.id = newId();
    c.mood = mood;
    c.energy = qBound(1, energy, 5);
    c.sleep = sleep;
    c.note = note.trimmed();
    c.createdAt = now;
    c.day = now.date();
    data.checkins.prepend(std::move(c));
    return data.checkins.first();
}

QList<const Checkin *> onDay(const Data &data, const QDate &day)
{
    QList<const Checkin *> out;
    for (const Checkin &c : data.checkins) {
        if (c.day == day)
            out << &c;
    }
    // Newest first, even if the file order is off (e.g. after an import).
    std::stable_sort(out.begin(), out.end(), [](const Checkin *a, const Checkin *b) { return a->createdAt > b->createdAt; });
    return out;
}

std::optional<QString> latestMoodToday(const Data &data, const QDate &today)
{
    const QList<const Checkin *> list = onDay(data, today);
    if (list.isEmpty())
        return std::nullopt;
    return list.first()->mood;
}

std::array<int, kMoods.size()> frequency(const Data &data)
{
    std::array<int, kMoods.size()> counts{};   // {} means all zeros
    for (const Checkin &c : data.checkins) {
        for (std::size_t i = 0; i < kMoods.size(); ++i) {
            if (c.mood == QLatin1String(kMoods[i].id)) {
                ++counts[i];
                break;
            }
        }
    }
    return counts;
}

QList<DayGroup> history(const Data &data)
{
    // std::map keeps keys sorted, so days come out in order.
    std::map<QDate, QList<const Checkin *>> byDay;
    for (const Checkin &c : data.checkins)
        byDay[c.day] << &c;

    QList<DayGroup> out;
    out.reserve(qsizetype(byDay.size()));
    for (auto it = byDay.rbegin(); it != byDay.rend(); ++it) {   // from the end, so the most recent come first
        QList<const Checkin *> list = std::move(it->second);
        std::stable_sort(list.begin(), list.end(), [](const Checkin *a, const Checkin *b) { return a->createdAt > b->createdAt; });
        out.append({it->first, std::move(list)});
    }
    return out;
}

WeekCompare compareWeeks(const Data &data, const QDateTime &now)
{
    const QDateTime thisStart(now.date().addDays(-6), QTime(0, 0));
    const QDateTime lastStart = thisStart.addDays(-7);

    WeekCompare w;
    int thisEnergy = 0, lastEnergy = 0, thisNeg = 0, lastNeg = 0;
    for (const Checkin &c : data.checkins) {
        if (c.createdAt >= thisStart) {
            ++w.thisCount;
            thisEnergy += c.energy;
            thisNeg += isNegative(c.mood);
        } else if (c.createdAt >= lastStart) {
            ++w.lastCount;
            lastEnergy += c.energy;
            lastNeg += isNegative(c.mood);
        }
    }
    if (w.thisCount)
        w.thisAvgEnergy = double(thisEnergy) / w.thisCount;
    if (w.lastCount)
        w.lastAvgEnergy = double(lastEnergy) / w.lastCount;

    if (w.thisCount == 0)
        w.summary = QStringLiteral("no check-ins this week yet.");
    else if (w.lastCount == 0)
        w.summary = QStringLiteral("no data for last week, nothing to compare yet.");
    else if (thisNeg < lastNeg)
        w.summary = QStringLiteral("this week looks a bit steadier than last week.");
    else if (thisNeg > lastNeg)
        w.summary = QStringLiteral("this week was a bit harder than last week, and that's okay.");
    else
        w.summary = QStringLiteral("similar to last week, no big changes.");
    return w;
}

bool hasOld(const Data &data, const QDateTime &now)
{
    return std::any_of(data.checkins.cbegin(), data.checkins.cend(), [&](const Checkin &c) { return isOld(c, now); });
}

int removeOld(Data &data, const QDateTime &now)
{
    return int(data.checkins.removeIf([&](const Checkin &c) { return isOld(c, now); }));
}

} // namespace compass::MoodStats
