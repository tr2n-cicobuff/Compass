// MoodStats.h — mood check-ins and their statistics. No windows.
//
// As in TaskLogic, "now" is passed as a parameter, so tests can check
// weeks, midnight and the two-week window without waiting.

#pragma once

#include "Models.h"

#include <QColor>
#include <QDate>
#include <QDateTime>
#include <QList>

#include <array>
#include <optional>

namespace compass::MoodStats {

struct MoodInfo
{
    const char *id;      // stored in data: "clear", "calm"...
    const char *label;   // shown in the UI
    QRgb color;
};

// 8 moods in display order. constexpr: the table is built at compile time.
inline constexpr std::array<MoodInfo, 8> kMoods{{
    {"clear", "clear", 0xA6D93C},
    {"calm", "calm", 0x6FC9A0},
    {"warm", "warm", 0xD98AA0},
    {"tired", "tired", 0x8F8FA8},
    {"hazy", "hazy", 0x6FA3D9},
    {"restless", "restless", 0xC46FD9},
    {"wired", "wired", 0xD9B84A},
    {"heavy", "heavy", 0xD97A5A},
}};

// Sleep options in the morning check-up.
inline constexpr std::array<const char *, 4> kSleepOptions{{"<4", "4-6", "6-8", "8+"}};

const MoodInfo *find(const QString &id);   // nullptr for an unknown mood
QColor color(const QString &id);           // mood colour (grey for unknown)

// A new check-in goes to the top of the list. sleep is empty or one of kSleepOptions.
Checkin &add(Data &data, const QString &mood, int energy, const QString &sleep, const QString &note,
             const QDateTime &now);

QList<const Checkin *> onDay(const Data &data, const QDate &day);   // newest first
std::optional<QString> latestMoodToday(const Data &data, const QDate &today);

// How many times each mood was logged (in kMoods order).
std::array<int, kMoods.size()> frequency(const Data &data);

// History by day, most recent day first.
struct DayGroup
{
    QDate day;
    QList<const Checkin *> checkins;
};
QList<DayGroup> history(const Data &data);

// "This week vs last": this = last 7 days including today, last = the 7 days before.
struct WeekCompare
{
    int thisCount = 0;
    int lastCount = 0;
    std::optional<double> thisAvgEnergy;   // empty if there were no check-ins
    std::optional<double> lastAvgEnergy;
    QString summary;                       // a one-line conclusion, as in the HTML version
};
WeekCompare compareWeeks(const Data &data, const QDateTime &now);

// Check-ins are kept for 2 weeks (the statistics need no more).
bool hasOld(const Data &data, const QDateTime &now);
int removeOld(Data &data, const QDateTime &now);

} // namespace compass::MoodStats
