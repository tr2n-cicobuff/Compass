// Models.h — all Compass data as plain structs.
//
// Only fields and JSON conversion here: no logic and no windows.
// So this file can be used by both the app and the tests.
//
// The JSON format almost matches the old HTML version (same field names,
// times in milliseconds, dates as "yyyy-MM-dd" strings). Thanks to that
// LegacyImport converts almost nothing itself: it only extracts images
// and drops removed fields; the regular Data::fromJson does the rest.

#pragma once

#include <QColor>
#include <QDate>
#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTime>

namespace compass {

// New unique id (string without curly braces).
QString newId();

struct Task
{
    QString id;
    QString text;
    QString note;            // note on the task
    bool done = false;
    QDateTime createdAt;
    QDateTime completedAt;   // empty until done
    QDate snoozedUntil;      // snoozed until (empty — not snoozed)
    QDate dueDate;           // calendar date (empty — no date)
    QTime dueTime;           // deadline time (empty — no time)

    QJsonObject toJson() const;
    static Task fromJson(const QJsonObject &o);
};

struct Checkin
{
    QString id;
    QString mood;            // mood id: clear, calm, warm, tired...
    int energy = 3;          // 1..5
    QString sleep;           // "<4", "4-6", "6-8", "8+" or empty
    QString note;
    QDateTime createdAt;
    QDate day;

    QJsonObject toJson() const;
    static Checkin fromJson(const QJsonObject &o);
};

struct JournalEntry
{
    QString id;
    QString title;
    QString text;
    QDateTime createdAt;

    QJsonObject toJson() const;
    static JournalEntry fromJson(const QJsonObject &o);
};

struct Project
{
    QString id;
    QString name;
    QString note;            // "where I left off"

    QJsonObject toJson() const;
    static Project fromJson(const QJsonObject &o);
};

// Review: one struct for both games and movies/books.
// Games have an empty type; media use movie/show/book/anime/manga.
struct Review
{
    QString id;
    QString title;
    QString genre;
    QString type;
    int score = 0;           // 1..10
    QString liked;
    QString disliked;
    QString review;
    QString image;           // file name in images/ (empty — no image)
    QDateTime createdAt;

    QJsonObject toJson() const;
    static Review fromJson(const QJsonObject &o);
};

// A simple list row: wishlist, "now playing", "now watching".
struct ListItem
{
    QString id;
    QString title;
    QString type;            // for media; empty for games
    QDateTime createdAt;

    QJsonObject toJson() const;
    static ListItem fromJson(const QJsonObject &o);
};

enum class FieldType { Text, Number, Check };

struct Field
{
    QString id;
    QString label;
    FieldType type = FieldType::Text;

    QJsonObject toJson() const;
    static Field fromJson(const QJsonObject &o);
};

// An entry of a custom section. values: field id → value (string, number or bool),
// so it is kept as is, in a QJsonObject.
struct Entry
{
    QString id;
    QDateTime createdAt;
    QJsonObject values;

    QJsonObject toJson() const;
    static Entry fromJson(const QJsonObject &o);
};

struct CustomSection
{
    enum class Kind { List, Calendar };

    QString id;
    QString name;
    QString icon;
    Kind kind = Kind::List;
    // Kind::List
    QList<Field> fields;
    QList<Entry> entries;
    // Kind::Calendar
    QColor color;
    QSet<QDate> marks;       // marked days

    QJsonObject toJson() const;
    static CustomSection fromJson(const QJsonObject &o);
};

// Home page widget (used from stage 5).
// type is what it is (taskOfDay, checkin, tasks, ...), param refines it (e.g. a section id).
struct HomeWidget
{
    QString type;
    QString param;
    int column = 0;   // in a wide window: 0 is the left column, 1 the right (narrow: everything in one)

    // The same widget means same type and parameter; the column is only its place.
    bool operator==(const HomeWidget &o) const { return type == o.type && param == o.param; }

    QJsonObject toJson() const;
    static HomeWidget fromJson(const QJsonObject &o);
};

// A home schedule item: repeats every week on this day.
struct ScheduleItem
{
    QString id;
    int weekday = 1;     // 1 = Monday … 7 = Sunday (as QDate::dayOfWeek)
    QTime time;          // empty means no time
    QString title;

    QJsonObject toJson() const;
    static ScheduleItem fromJson(const QJsonObject &o);
};

// A daily checklist item. doneOn is the day it was checked. It is checked only
// if doneOn == today, so the next day the list "resets" by itself.
struct ChecklistItem
{
    QString id;
    QString title;
    QDate doneOn;

    QJsonObject toJson() const;
    static ChecklistItem fromJson(const QJsonObject &o);
};

struct Settings
{
    QString accent = QStringLiteral("green");
    QString bgTone = QStringLiteral("forest");
    QString background;                       // file name of a custom background image
    QString mascotType = QStringLiteral("wolf");
    QString wolfColor = QStringLiteral("grey");
    QString catColor = QStringLiteral("ginger");
    QString owlColor = QStringLiteral("brown");
    QStringList hiddenSections;
    bool notificationsEnabled = false;
    bool closeToTray = false;                 // the close button hides the window to the tray instead of quitting

    QJsonObject toJson() const;
    static Settings fromJson(const QJsonObject &o);
};

// Everything together: exactly what is stored in data.json.
struct Data
{
    static constexpr int FormatVersion = 1;

    QList<Task> tasks;
    QString mainTaskId;
    QList<Checkin> checkins;
    QList<JournalEntry> journal;
    QList<Project> projects;
    QList<Review> games;
    QList<Review> media;
    QList<ListItem> currentGames;
    QList<ListItem> currentMedia;
    QList<ListItem> mediaWishlist;
    QList<CustomSection> customSections;
    QList<HomeWidget> home = defaultHome();   // an empty list means the person removed everything from home
    QList<ScheduleItem> schedule;
    QList<ChecklistItem> checklist;
    Settings settings;

    QJsonObject toJson() const;
    static Data fromJson(const QJsonObject &o);

    // Default home page: task of the day, check-in, tasks.
    static QList<HomeWidget> defaultHome()
    {
        return {{QStringLiteral("taskOfDay"), {}, 0}, {QStringLiteral("checkin"), {}, 1}, {QStringLiteral("tasks"), {}, 0}};
    }
};

} // namespace compass
