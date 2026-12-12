// Models.cpp — converting structs to JSON and back.
//
// Format rules (same as the old HTML version):
//   point in time (QDateTime) — milliseconds since 1970;
//   date (QDate)               — string "yyyy-MM-dd";
//   time (QTime)               — string "HH:mm".
// Empty optional fields are not written: the file is smaller, and on reading
// a missing field simply stays empty.

#include "Models.h"

#include <QJsonArray>
#include <QUuid>

#include <algorithm>

namespace compass {

QString newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

namespace {

// ---- small helpers so every struct does not repeat the same code ----

QDateTime readMs(const QJsonValue &v)
{
    // A number > 0 is milliseconds. Anything else (null, string, missing) is empty.
    const double ms = v.toDouble(0);
    return ms > 0 ? QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(ms)) : QDateTime();
}

void writeMs(QJsonObject &o, const char *key, const QDateTime &dt)
{
    if (dt.isValid())
        o.insert(QLatin1String(key), static_cast<double>(dt.toMSecsSinceEpoch()));
}

QDate readDate(const QJsonValue &v)
{
    return QDate::fromString(v.toString(), Qt::ISODate);
}

void writeDate(QJsonObject &o, const char *key, const QDate &d)
{
    if (d.isValid())
        o.insert(QLatin1String(key), d.toString(Qt::ISODate));
}

QTime readTime(const QJsonValue &v)
{
    return QTime::fromString(v.toString(), QStringLiteral("HH:mm"));
}

void writeTime(QJsonObject &o, const char *key, const QTime &t)
{
    if (t.isValid())
        o.insert(QLatin1String(key), t.toString(QStringLiteral("HH:mm")));
}

void writeText(QJsonObject &o, const char *key, const QString &s)
{
    if (!s.isEmpty())
        o.insert(QLatin1String(key), s);
}

// List of structs → JSON array. T must have toJson().
template <typename T>
QJsonArray toArray(const QList<T> &list)
{
    QJsonArray a;
    for (const T &item : list)
        a.append(item.toJson());
    return a;
}

// JSON array → list of structs. reserve allocates memory for all items up front
// so the list does not reallocate on every append.
template <typename T>
QList<T> fromArray(const QJsonValue &v)
{
    const QJsonArray a = v.toArray();
    QList<T> list;
    list.reserve(a.size());
    for (const QJsonValue &item : a) {
        if (item.isObject())
            list.append(T::fromJson(item.toObject()));
    }
    return list;
}

QString idOrNew(const QJsonObject &o)
{
    const QString id = o.value(QLatin1String("id")).toString();
    return id.isEmpty() ? newId() : id;
}

} // namespace

// ---------------- Task ----------------

QJsonObject Task::toJson() const
{
    QJsonObject o{{QStringLiteral("id"), id}, {QStringLiteral("text"), text}, {QStringLiteral("done"), done}};
    writeText(o, "note", note);
    writeMs(o, "createdAt", createdAt);
    writeMs(o, "completedAt", completedAt);
    writeDate(o, "snoozedUntil", snoozedUntil);
    writeDate(o, "dueDate", dueDate);
    writeTime(o, "dueTime", dueTime);
    return o;
}

Task Task::fromJson(const QJsonObject &o)
{
    Task t;
    t.id = idOrNew(o);
    t.text = o.value(QLatin1String("text")).toString();
    t.note = o.value(QLatin1String("note")).toString();
    t.done = o.value(QLatin1String("done")).toBool();
    t.createdAt = readMs(o.value(QLatin1String("createdAt")));
    t.completedAt = readMs(o.value(QLatin1String("completedAt")));
    t.snoozedUntil = readDate(o.value(QLatin1String("snoozedUntil")));
    t.dueDate = readDate(o.value(QLatin1String("dueDate")));
    t.dueTime = readTime(o.value(QLatin1String("dueTime")));
    return t;
}

// ---------------- Checkin ----------------

QJsonObject Checkin::toJson() const
{
    QJsonObject o{{QStringLiteral("id"), id}, {QStringLiteral("mood"), mood}, {QStringLiteral("energy"), energy}};
    writeText(o, "sleep", sleep);
    writeText(o, "note", note);
    writeMs(o, "createdAt", createdAt);
    writeDate(o, "day", day);
    return o;
}

Checkin Checkin::fromJson(const QJsonObject &o)
{
    Checkin c;
    c.id = idOrNew(o);
    c.mood = o.value(QLatin1String("mood")).toString();
    c.energy = qBound(1, o.value(QLatin1String("energy")).toInt(3), 5);
    c.sleep = o.value(QLatin1String("sleep")).toString();
    c.note = o.value(QLatin1String("note")).toString();
    c.createdAt = readMs(o.value(QLatin1String("createdAt")));
    c.day = readDate(o.value(QLatin1String("day")));
    if (!c.day.isValid() && c.createdAt.isValid())
        c.day = c.createdAt.date();
    return c;
}

// ---------------- JournalEntry ----------------

QJsonObject JournalEntry::toJson() const
{
    QJsonObject o{{QStringLiteral("id"), id}, {QStringLiteral("text"), text}};
    writeText(o, "title", title);
    writeMs(o, "createdAt", createdAt);
    return o;
}

JournalEntry JournalEntry::fromJson(const QJsonObject &o)
{
    JournalEntry j;
    j.id = idOrNew(o);
    j.title = o.value(QLatin1String("title")).toString();
    j.text = o.value(QLatin1String("text")).toString();
    j.createdAt = readMs(o.value(QLatin1String("createdAt")));
    return j;
}

// ---------------- Project ----------------

QJsonObject Project::toJson() const
{
    QJsonObject o{{QStringLiteral("id"), id}, {QStringLiteral("name"), name}};
    writeText(o, "note", note);
    return o;
}

Project Project::fromJson(const QJsonObject &o)
{
    Project p;
    p.id = idOrNew(o);
    p.name = o.value(QLatin1String("name")).toString();
    p.note = o.value(QLatin1String("note")).toString();
    return p;
}

// ---------------- Review ----------------

QJsonObject Review::toJson() const
{
    QJsonObject o{{QStringLiteral("id"), id}, {QStringLiteral("title"), title}, {QStringLiteral("score"), score}};
    writeText(o, "genre", genre);
    writeText(o, "type", type);
    writeText(o, "liked", liked);
    writeText(o, "disliked", disliked);
    writeText(o, "review", review);
    writeText(o, "image", image);
    writeMs(o, "createdAt", createdAt);
    return o;
}

Review Review::fromJson(const QJsonObject &o)
{
    Review r;
    r.id = idOrNew(o);
    r.title = o.value(QLatin1String("title")).toString();
    r.genre = o.value(QLatin1String("genre")).toString();
    r.type = o.value(QLatin1String("type")).toString();
    r.score = qBound(0, o.value(QLatin1String("score")).toInt(), 10);
    r.liked = o.value(QLatin1String("liked")).toString();
    r.disliked = o.value(QLatin1String("disliked")).toString();
    r.review = o.value(QLatin1String("review")).toString();
    r.image = o.value(QLatin1String("image")).toString();
    r.createdAt = readMs(o.value(QLatin1String("createdAt")));
    return r;
}

// ---------------- ListItem ----------------

QJsonObject ListItem::toJson() const
{
    QJsonObject o{{QStringLiteral("id"), id}, {QStringLiteral("title"), title}};
    writeText(o, "type", type);
    writeMs(o, "createdAt", createdAt);
    return o;
}

ListItem ListItem::fromJson(const QJsonObject &o)
{
    ListItem i;
    i.id = idOrNew(o);
    i.title = o.value(QLatin1String("title")).toString();
    i.type = o.value(QLatin1String("type")).toString();
    i.createdAt = readMs(o.value(QLatin1String("createdAt")));
    return i;
}

// ---------------- Field / Entry ----------------

QJsonObject Field::toJson() const
{
    static const char *names[] = {"text", "number", "check"};
    return {{QStringLiteral("id"), id},
            {QStringLiteral("label"), label},
            {QStringLiteral("type"), QLatin1String(names[static_cast<int>(type)])}};
}

Field Field::fromJson(const QJsonObject &o)
{
    Field f;
    f.id = idOrNew(o);
    f.label = o.value(QLatin1String("label")).toString();
    const QString t = o.value(QLatin1String("type")).toString();
    f.type = t == QLatin1String("number") ? FieldType::Number
           : t == QLatin1String("check")  ? FieldType::Check
                                          : FieldType::Text;
    return f;
}

QJsonObject Entry::toJson() const
{
    QJsonObject o{{QStringLiteral("id"), id}, {QStringLiteral("values"), values}};
    writeMs(o, "createdAt", createdAt);
    return o;
}

Entry Entry::fromJson(const QJsonObject &o)
{
    Entry e;
    e.id = idOrNew(o);
    e.createdAt = readMs(o.value(QLatin1String("createdAt")));
    e.values = o.value(QLatin1String("values")).toObject();
    return e;
}

// ---------------- CustomSection ----------------

QJsonObject CustomSection::toJson() const
{
    QJsonObject o{{QStringLiteral("id"), id}, {QStringLiteral("name"), name}, {QStringLiteral("icon"), icon}};
    if (kind == Kind::Calendar) {
        o.insert(QStringLiteral("kind"), QStringLiteral("calendar"));
        o.insert(QStringLiteral("color"), color.name());
        // Marked days are stored as in the HTML version: { "2026-12-06": true, ... }
        QJsonObject m;
        for (const QDate &d : marks)
            m.insert(d.toString(Qt::ISODate), true);
        o.insert(QStringLiteral("marks"), m);
    } else {
        o.insert(QStringLiteral("kind"), QStringLiteral("list"));
        o.insert(QStringLiteral("fields"), toArray(fields));
        o.insert(QStringLiteral("entries"), toArray(entries));
    }
    return o;
}

CustomSection CustomSection::fromJson(const QJsonObject &o)
{
    CustomSection s;
    s.id = idOrNew(o);
    s.name = o.value(QLatin1String("name")).toString();
    s.kind = o.value(QLatin1String("kind")).toString() == QLatin1String("calendar") ? Kind::Calendar : Kind::List;
    s.icon = o.value(QLatin1String("icon")).toString();
    if (s.icon.isEmpty())
        s.icon = s.kind == Kind::Calendar ? QStringLiteral("▦") : QStringLiteral("▤");

    if (s.kind == Kind::Calendar) {
        s.color = QColor(o.value(QLatin1String("color")).toString());
        if (!s.color.isValid())
            s.color = QColor(0xA6, 0xD9, 0x3C);
        const QJsonObject m = o.value(QLatin1String("marks")).toObject();
        s.marks.reserve(m.size());
        for (auto it = m.begin(); it != m.end(); ++it) {
            const QDate d = QDate::fromString(it.key(), Qt::ISODate);
            if (d.isValid() && it.value().toBool())
                s.marks.insert(d);
        }
    } else {
        s.fields = fromArray<Field>(o.value(QLatin1String("fields")));
        s.entries = fromArray<Entry>(o.value(QLatin1String("entries")));
    }
    return s;
}

// ---------------- HomeWidget ----------------

QJsonObject HomeWidget::toJson() const
{
    QJsonObject o{{QStringLiteral("type"), type}};
    writeText(o, "param", param);
    if (column != 0)
        o.insert(QStringLiteral("column"), column);   // the left column is the default, not written
    return o;
}

HomeWidget HomeWidget::fromJson(const QJsonObject &o)
{
    return {o.value(QLatin1String("type")).toString(), o.value(QLatin1String("param")).toString(),
            o.value(QLatin1String("column")).toInt() == 1 ? 1 : 0};
}

// ---------------- ScheduleItem / ChecklistItem ----------------

QJsonObject ScheduleItem::toJson() const
{
    QJsonObject o{{QStringLiteral("id"), id}, {QStringLiteral("weekday"), weekday}, {QStringLiteral("title"), title}};
    writeTime(o, "time", time);
    return o;
}

ScheduleItem ScheduleItem::fromJson(const QJsonObject &o)
{
    ScheduleItem s;
    s.id = idOrNew(o);
    s.weekday = qBound(1, o.value(QLatin1String("weekday")).toInt(1), 7);
    s.time = readTime(o.value(QLatin1String("time")));
    s.title = o.value(QLatin1String("title")).toString();
    return s;
}

QJsonObject ChecklistItem::toJson() const
{
    QJsonObject o{{QStringLiteral("id"), id}, {QStringLiteral("title"), title}};
    writeDate(o, "doneOn", doneOn);
    return o;
}

ChecklistItem ChecklistItem::fromJson(const QJsonObject &o)
{
    ChecklistItem c;
    c.id = idOrNew(o);
    c.title = o.value(QLatin1String("title")).toString();
    c.doneOn = readDate(o.value(QLatin1String("doneOn")));
    return c;
}

// ---------------- Settings ----------------

QJsonObject Settings::toJson() const
{
    QJsonObject o{{QStringLiteral("accent"), accent},
                  {QStringLiteral("bgTone"), bgTone},
                  {QStringLiteral("mascotType"), mascotType},
                  {QStringLiteral("wolfColor"), wolfColor},
                  {QStringLiteral("catColor"), catColor},
                  {QStringLiteral("owlColor"), owlColor},
                  {QStringLiteral("hiddenSections"), QJsonArray::fromStringList(hiddenSections)},
                  {QStringLiteral("notificationsEnabled"), notificationsEnabled},
                  {QStringLiteral("closeToTray"), closeToTray}};
    writeText(o, "background", background);
    return o;
}

Settings Settings::fromJson(const QJsonObject &o)
{
    Settings s; // defaults are already set in the struct declaration

    // Read a string only if present and non-empty, otherwise keep the default.
    auto text = [&o](const char *key, QString &target) {
        const QString v = o.value(QLatin1String(key)).toString();
        if (!v.isEmpty())
            target = v;
    };
    text("accent", s.accent);
    text("bgTone", s.bgTone);
    text("background", s.background);
    text("mascotType", s.mascotType);
    text("wolfColor", s.wolfColor);
    text("catColor", s.catColor);
    text("owlColor", s.owlColor);

    static const QStringList mascots{QStringLiteral("wolf"), QStringLiteral("cat"), QStringLiteral("owl")};
    if (!mascots.contains(s.mascotType))
        s.mascotType = QStringLiteral("wolf");

    for (const QJsonValue &v : o.value(QLatin1String("hiddenSections")).toArray())
        s.hiddenSections.append(v.toString());
    s.notificationsEnabled = o.value(QLatin1String("notificationsEnabled")).toBool();
    s.closeToTray = o.value(QLatin1String("closeToTray")).toBool();
    return s;
}

// ---------------- Data ----------------

QJsonObject Data::toJson() const
{
    QJsonObject o;
    o.insert(QStringLiteral("version"), FormatVersion);
    o.insert(QStringLiteral("tasks"), toArray(tasks));
    writeText(o, "mainTaskId", mainTaskId);
    o.insert(QStringLiteral("checkins"), toArray(checkins));
    o.insert(QStringLiteral("journal"), toArray(journal));
    o.insert(QStringLiteral("projects"), toArray(projects));
    o.insert(QStringLiteral("games"), toArray(games));
    o.insert(QStringLiteral("media"), toArray(media));
    o.insert(QStringLiteral("currentGames"), toArray(currentGames));
    o.insert(QStringLiteral("currentMedia"), toArray(currentMedia));
    o.insert(QStringLiteral("mediaWishlist"), toArray(mediaWishlist));
    o.insert(QStringLiteral("customSections"), toArray(customSections));
    o.insert(QStringLiteral("home"), toArray(home));
    o.insert(QStringLiteral("schedule"), toArray(schedule));
    o.insert(QStringLiteral("checklist"), toArray(checklist));
    o.insert(QStringLiteral("settings"), settings.toJson());
    return o;
}

Data Data::fromJson(const QJsonObject &o)
{
    Data d;
    d.tasks = fromArray<Task>(o.value(QLatin1String("tasks")));
    d.mainTaskId = o.value(QLatin1String("mainTaskId")).toString();
    d.checkins = fromArray<Checkin>(o.value(QLatin1String("checkins")));
    d.journal = fromArray<JournalEntry>(o.value(QLatin1String("journal")));
    d.projects = fromArray<Project>(o.value(QLatin1String("projects")));
    d.games = fromArray<Review>(o.value(QLatin1String("games")));
    d.media = fromArray<Review>(o.value(QLatin1String("media")));
    d.currentGames = fromArray<ListItem>(o.value(QLatin1String("currentGames")));
    d.currentMedia = fromArray<ListItem>(o.value(QLatin1String("currentMedia")));
    d.mediaWishlist = fromArray<ListItem>(o.value(QLatin1String("mediaWishlist")));
    d.customSections = fromArray<CustomSection>(o.value(QLatin1String("customSections")));
    // No "home" field (an old file or an HTML-version backup): the default home page.
    // Present but empty: the person removed everything, so keep it that way.
    if (o.contains(QLatin1String("home")))
        d.home = fromArray<HomeWidget>(o.value(QLatin1String("home")));
    d.schedule = fromArray<ScheduleItem>(o.value(QLatin1String("schedule")));
    d.checklist = fromArray<ChecklistItem>(o.value(QLatin1String("checklist")));
    d.settings = Settings::fromJson(o.value(QLatin1String("settings")).toObject());

    // The task of the day must exist and be open, otherwise reset it.
    if (!d.mainTaskId.isEmpty()) {
        const auto it = std::find_if(d.tasks.cbegin(), d.tasks.cend(),
                                     [&d](const Task &t) { return t.id == d.mainTaskId; });
        if (it == d.tasks.cend() || it->done)
            d.mainTaskId.clear();
    }
    return d;
}

} // namespace compass
