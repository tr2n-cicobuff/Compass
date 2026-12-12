// tst_sectionlogic.cpp — custom sections without windows.

#include "core/HomeLogic.h"
#include "core/SectionLogic.h"

#include <QJsonDocument>
#include <QTest>

using namespace compass;

namespace {

const QDateTime kNow(QDate(2026, 12, 11), QTime(12, 0));

Field field(const char *label, FieldType type)
{
    Field f;
    f.label = QLatin1String(label);
    f.type = type;
    return f;
}

} // namespace

class TestSectionLogic : public QObject
{
    Q_OBJECT

private slots:
    void createList()
    {
        Data d;
        QVERIFY(!SectionLogic::createList(d, QStringLiteral(" "), {field("a", FieldType::Text)}));
        QVERIFY(!SectionLogic::createList(d, QStringLiteral("Books"), {}));   // not without fields
        const CustomSection *s = SectionLogic::createList(
            d, QStringLiteral(" Workouts "), {field(" exercise ", FieldType::Text), field("", FieldType::Number)});
        QVERIFY(s);
        QCOMPARE(s->name, QStringLiteral("Workouts"));
        QCOMPARE(s->kind, CustomSection::Kind::List);
        QCOMPARE(s->fields[0].label, QStringLiteral("exercise"));
        QCOMPARE(s->fields[1].label, QStringLiteral("field"));   // empty field name
        QVERIFY(!s->fields[0].id.isEmpty() && s->fields[0].id != s->fields[1].id);
    }

    void entriesAreCleaned()
    {
        Data d;
        const CustomSection *s = SectionLogic::createList(
            d, QStringLiteral("Workouts"),
            {field("what", FieldType::Text), field("minutes", FieldType::Number), field("outside", FieldType::Check)});
        const QString id = s->id;
        const QString what = s->fields[0].id, minutes = s->fields[1].id, outside = s->fields[2].id;

        // A completely empty entry is not added.
        QVERIFY(!SectionLogic::addEntry(d, id, {{what, QStringLiteral("  ")}, {outside, false}}, kNow));

        const Entry *e = SectionLogic::addEntry(
            d, id, {{what, QStringLiteral(" run ")}, {minutes, 30}, {outside, true}, {QStringLiteral("junk"), 1}}, kNow);
        QVERIFY(e);
        QCOMPARE(e->values.value(what).toString(), QStringLiteral("run"));
        QCOMPARE(e->values.value(minutes).toDouble(), 30.0);
        QVERIFY(e->values.value(outside).toBool());
        QVERIFY(!e->values.contains(QStringLiteral("junk")));   // unknown field

        // A number given as a string is not a number.
        const Entry *e2 = SectionLogic::addEntry(d, id, {{minutes, QStringLiteral("ten")}, {outside, true}}, kNow);
        QVERIFY(!e2->values.contains(minutes));
        QCOMPARE(d.customSections[0].entries.size(), 2);
        QCOMPARE(d.customSections[0].entries[0].id, e2->id);   // newest first

        QVERIFY(SectionLogic::removeEntry(d, id, e2->id));
        QCOMPARE(d.customSections[0].entries.size(), 1);
    }

    void displayValue()
    {
        const Field num = field("n", FieldType::Number), check = field("c", FieldType::Check),
                    text = field("t", FieldType::Text);
        QCOMPARE(SectionLogic::displayValue(num, 3.0), QStringLiteral("3"));
        QCOMPARE(SectionLogic::displayValue(num, 2.5), QStringLiteral("2.5"));
        QCOMPARE(SectionLogic::displayValue(check, true), QStringLiteral("yes"));
        QCOMPARE(SectionLogic::displayValue(check, false), QStringLiteral("no"));
        QCOMPARE(SectionLogic::displayValue(check, QJsonValue()), QString());
        QCOMPARE(SectionLogic::displayValue(text, QStringLiteral("hi")), QStringLiteral("hi"));
    }

    void updateDropsValuesOfRemovedFields()
    {
        Data d;
        CustomSection *s = SectionLogic::createList(d, QStringLiteral("Books"),
                                                    {field("title", FieldType::Text), field("pages", FieldType::Number)});
        const QString id = s->id;
        const Field title = s->fields[0];
        SectionLogic::addEntry(d, id, {{title.id, QStringLiteral("Dune")}, {s->fields[1].id, 412}}, kNow);

        Field rating = field("rating", FieldType::Number);
        QVERIFY(SectionLogic::update(d, id, QStringLiteral("Reading"), {title, rating}, {}));
        const CustomSection &u = d.customSections[0];
        QCOMPARE(u.name, QStringLiteral("Reading"));
        QCOMPARE(u.fields.size(), 2);
        QCOMPARE(u.fields[0].id, title.id);   // the remaining field kept its id, so values stay
        QCOMPARE(u.entries[0].values.value(title.id).toString(), QStringLiteral("Dune"));
        QCOMPARE(u.entries[0].values.size(), 1);   // the value of the removed "pages" field is gone
        QVERIFY(!SectionLogic::update(d, id, QStringLiteral("Reading"), {}, {}));   // a list without fields is not allowed
    }

    void calendarMarks()
    {
        Data d;
        const QString id = SectionLogic::createCalendar(d, QStringLiteral("Workout"), QColor(0x6FA3D9))->id;
        QCOMPARE(d.customSections[0].icon, QStringLiteral("▦"));
        QVERIFY(SectionLogic::toggleMark(d, id, QDate(2026, 12, 1)));
        SectionLogic::toggleMark(d, id, QDate(2026, 12, 5));
        SectionLogic::toggleMark(d, id, QDate(2026, 11, 30));
        QCOMPARE(SectionLogic::marksInMonth(d.customSections[0], 2026, 12), 2);
        SectionLogic::toggleMark(d, id, QDate(2026, 12, 5));   // again to unset
        QCOMPARE(SectionLogic::marksInMonth(d.customSections[0], 2026, 12), 1);

        // Marks survive a JSON round trip.
        const Data back = Data::fromJson(d.toJson());
        QCOMPARE(back.customSections[0].marks.size(), 2);
        QCOMPARE(back.customSections[0].color, QColor(0x6FA3D9));
    }

    void removeAlsoRemovesHomeWidget()
    {
        Data d;
        const QString id = SectionLogic::createCalendar(d, QStringLiteral("Water"), {})->id;
        QVERIFY(HomeLogic::addWidget(d, {QLatin1String(HomeLogic::kSection), id}));
        QCOMPARE(d.home.size(), 4);
        QVERIFY(SectionLogic::remove(d, id));
        QVERIFY(d.customSections.isEmpty());
        QCOMPARE(d.home, Data::defaultHome());
    }
};

QTEST_APPLESS_MAIN(TestSectionLogic)
#include "tst_sectionlogic.moc"
