// SectionLogic.cpp

#include "SectionLogic.h"

#include "HomeLogic.h"

#include <algorithm>

namespace compass::SectionLogic {

namespace {

// Fields from the builder form: empty names → "field", new fields get ids.
QList<Field> cleanFields(const QList<Field> &fields)
{
    QList<Field> out;
    out.reserve(fields.size());
    for (Field f : fields) {
        f.label = f.label.trimmed();
        if (f.label.isEmpty())
            f.label = QStringLiteral("field");
        if (f.id.isEmpty())
            f.id = newId();
        out.append(std::move(f));
    }
    return out;
}

} // namespace

CustomSection *find(Data &data, const QString &id)
{
    for (CustomSection &s : data.customSections) {
        if (s.id == id)
            return &s;
    }
    return nullptr;
}

const CustomSection *find(const Data &data, const QString &id)
{
    return find(const_cast<Data &>(data), id);
}

CustomSection *createList(Data &data, const QString &name, const QList<Field> &fields)
{
    const QString n = name.trimmed();
    if (n.isEmpty() || fields.isEmpty())
        return nullptr;
    CustomSection s;
    s.id = newId();
    s.name = n;
    s.icon = QStringLiteral("▤");
    s.kind = CustomSection::Kind::List;
    s.fields = cleanFields(fields);
    data.customSections.append(std::move(s));
    return &data.customSections.last();
}

CustomSection *createCalendar(Data &data, const QString &name, const QColor &color)
{
    const QString n = name.trimmed();
    if (n.isEmpty())
        return nullptr;
    CustomSection s;
    s.id = newId();
    s.name = n;
    s.icon = QStringLiteral("▦");
    s.kind = CustomSection::Kind::Calendar;
    s.color = color.isValid() ? color : QColor(kColors[1]);
    data.customSections.append(std::move(s));
    return &data.customSections.last();
}

bool update(Data &data, const QString &id, const QString &name, const QList<Field> &fields, const QColor &color)
{
    CustomSection *s = find(data, id);
    const QString n = name.trimmed();
    if (!s || n.isEmpty())
        return false;
    s->name = n;
    if (s->kind == CustomSection::Kind::Calendar) {
        if (color.isValid())
            s->color = color;
        return true;
    }
    if (fields.isEmpty())
        return false;
    s->fields = cleanFields(fields);
    // Values of removed fields can't be shown anywhere, so remove them from entries.
    QSet<QString> ids;
    for (const Field &f : s->fields)
        ids.insert(f.id);
    for (Entry &e : s->entries) {
        for (const QString &key : e.values.keys()) {
            if (!ids.contains(key))
                e.values.remove(key);
        }
    }
    return true;
}

bool remove(Data &data, const QString &id)
{
    const bool removed = data.customSections.removeIf([&](const CustomSection &s) { return s.id == id; }) > 0;
    if (removed) {
        data.home.removeIf([&](const HomeWidget &w) {
            return w.type == QLatin1String(HomeLogic::kSection) && w.param == id;
        });
    }
    return removed;
}

Entry *addEntry(Data &data, const QString &sectionId, const QJsonObject &values, const QDateTime &now)
{
    CustomSection *s = find(data, sectionId);
    if (!s || s->kind != CustomSection::Kind::List)
        return nullptr;
    QJsonObject clean;
    bool anything = false;
    for (const Field &f : std::as_const(s->fields)) {
        const QJsonValue v = values.value(f.id);
        switch (f.type) {
        case FieldType::Text: {
            const QString t = v.toString().trimmed();
            if (!t.isEmpty()) {
                clean.insert(f.id, t);
                anything = true;
            }
            break;
        }
        case FieldType::Number:
            if (v.isDouble()) {
                clean.insert(f.id, v.toDouble());
                anything = true;
            }
            break;
        case FieldType::Check: {
            const bool b = v.toBool();
            clean.insert(f.id, b);
            anything |= b;
            break;
        }
        }
    }
    if (!anything)
        return nullptr;
    Entry e;
    e.id = newId();
    e.createdAt = now;
    e.values = std::move(clean);
    s->entries.prepend(std::move(e));
    return &s->entries.first();
}

bool removeEntry(Data &data, const QString &sectionId, const QString &entryId)
{
    CustomSection *s = find(data, sectionId);
    return s && s->entries.removeIf([&](const Entry &e) { return e.id == entryId; }) > 0;
}

QString displayValue(const Field &field, const QJsonValue &value)
{
    switch (field.type) {
    case FieldType::Check:
        return value.isBool() ? (value.toBool() ? QStringLiteral("yes") : QStringLiteral("no")) : QString();
    case FieldType::Number:
        // 'g' without trailing zeros: 3 → "3", 2.5 → "2.5".
        return value.isDouble() ? QString::number(value.toDouble(), 'g', 12) : QString();
    case FieldType::Text:
        break;
    }
    return value.toString();
}

bool toggleMark(Data &data, const QString &sectionId, const QDate &date)
{
    CustomSection *s = find(data, sectionId);
    if (!s || s->kind != CustomSection::Kind::Calendar || !date.isValid())
        return false;
    if (!s->marks.remove(date))
        s->marks.insert(date);
    return true;
}

int marksInMonth(const CustomSection &section, int year, int month)
{
    return int(std::count_if(section.marks.cbegin(), section.marks.cend(),
                             [&](const QDate &d) { return d.year() == year && d.month() == month; }));
}

} // namespace compass::SectionLogic
