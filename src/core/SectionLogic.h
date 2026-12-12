// SectionLogic.h — custom sections, without windows.
//
// A section comes in two kinds:
//   list — you define the fields (text / number / yes-no) and add entries;
//   calendar — days of the month you can mark (workouts, "no smoking", watering plants…).
// The kind is chosen on creation and never changes: switching list ↔ calendar
// would lose entries or marks.

#pragma once

#include "Models.h"

#include <QDateTime>
#include <QJsonObject>
#include <QList>

#include <array>

namespace compass::SectionLogic {

// Calendar section colours (as in the HTML version).
inline constexpr std::array<QRgb, 6> kColors{0xD97A9A, 0xA6D93C, 0x6FA3D9, 0xD9B84A, 0xB08AD9, 0xD97A5A};

CustomSection *find(Data &data, const QString &id);
const CustomSection *find(const Data &data, const QString &id);

// A new list section. No name or no fields → nullptr. An empty field name → "field".
CustomSection *createList(Data &data, const QString &name, const QList<Field> &fields);
CustomSection *createCalendar(Data &data, const QString &name, const QColor &color);

// Change a section: the name, plus fields for a list or the colour for a calendar (the rest is ignored).
// If a field is removed, its values are removed from entries too.
bool update(Data &data, const QString &id, const QString &name, const QList<Field> &fields, const QColor &color);

// Delete a section together with its home widgets.
bool remove(Data &data, const QString &id);

// ---- entries of a list section ----

// values: field id → value. Unknown fields are dropped, text is trimmed,
// a number must be a number, yes-no a bool. A completely empty entry is not added (nullptr).
Entry *addEntry(Data &data, const QString &sectionId, const QJsonObject &values, const QDateTime &now);
bool removeEntry(Data &data, const QString &sectionId, const QString &entryId);

// A field value for display: "" when empty, yes/no for a checkbox.
QString displayValue(const Field &field, const QJsonValue &value);

// ---- marks of a calendar section ----

bool toggleMark(Data &data, const QString &sectionId, const QDate &date);
int marksInMonth(const CustomSection &section, int year, int month);

} // namespace compass::SectionLogic
