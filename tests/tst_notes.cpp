// tst_notes.cpp — journal and projects without windows.

#include "core/NotesLogic.h"

#include <QTest>

using namespace compass;

namespace {

const QDateTime kNow(QDate(2026, 12, 10), QTime(12, 0));

QStringList texts(const QList<const JournalEntry *> &list)
{
    QStringList out;
    for (const JournalEntry *e : list)
        out << e->text;
    return out;
}

} // namespace

class TestNotes : public QObject
{
    Q_OBJECT

private slots:
    void addEntryStoresNewestFirst()
    {
        Data d;
        NotesLogic::addEntry(d, QStringLiteral("  day one  "), QStringLiteral("  rain  "), kNow);
        NotesLogic::addEntry(d, {}, QStringLiteral("sun"), kNow.addDays(1));
        QCOMPARE(d.journal.size(), 2);
        QCOMPARE(d.journal[0].text, QStringLiteral("sun"));     // newest first in data
        QCOMPARE(d.journal[1].title, QStringLiteral("day one"));
        QCOMPARE(d.journal[1].text, QStringLiteral("rain"));
        QVERIFY(!NotesLogic::addEntry(d, QStringLiteral("title only"), QStringLiteral("   "), kNow));
        QCOMPARE(d.journal.size(), 2);
    }

    void pagesReadLikeABook()
    {
        Data d;
        for (const char *t : {"one", "two", "three"})
            NotesLogic::addEntry(d, {}, QLatin1String(t), kNow);
        QCOMPARE(texts(NotesLogic::pages(d)), (QStringList{"one", "two", "three"}));   // oldest first
    }

    void searchMatchesTitleAndTextIgnoringCase()
    {
        Data d;
        NotesLogic::addEntry(d, QStringLiteral("Trip"), QStringLiteral("train to Gdansk"), kNow);
        NotesLogic::addEntry(d, {}, QStringLiteral("quiet day at home"), kNow);
        NotesLogic::addEntry(d, QStringLiteral("work"), QStringLiteral("long TRIP report"), kNow);
        QCOMPARE(texts(NotesLogic::pages(d, QStringLiteral("trip"))),
                 (QStringList{"train to Gdansk", "long TRIP report"}));
        QCOMPARE(NotesLogic::pages(d, QStringLiteral("  ")).size(), 3);   // spaces mean no filter
        QVERIFY(NotesLogic::pages(d, QStringLiteral("nothing")).isEmpty());
    }

    void editEntryReportsRealChangesOnly()
    {
        Data d;
        const QString id = NotesLogic::addEntry(d, {}, QStringLiteral("text"), kNow)->id;
        QVERIFY(NotesLogic::setEntryTitle(d, id, QStringLiteral(" new title ")));
        QCOMPARE(d.journal[0].title, QStringLiteral("new title"));
        QVERIFY(!NotesLogic::setEntryTitle(d, id, QStringLiteral("new title")));   // the same value is not a change
        QVERIFY(NotesLogic::setEntryText(d, id, QStringLiteral("edited")));
        QVERIFY(!NotesLogic::setEntryText(d, id, QStringLiteral("  ")));           // text is not erased
        QCOMPARE(d.journal[0].text, QStringLiteral("edited"));
        QVERIFY(!NotesLogic::setEntryText(d, QStringLiteral("missing"), QStringLiteral("x")));
    }

    void removeEntry()
    {
        Data d;
        const QString id = NotesLogic::addEntry(d, {}, QStringLiteral("a"), kNow)->id;
        NotesLogic::addEntry(d, {}, QStringLiteral("b"), kNow);
        QVERIFY(NotesLogic::removeEntry(d, id));
        QVERIFY(!NotesLogic::removeEntry(d, id));
        QCOMPARE(texts(NotesLogic::pages(d)), QStringList{QStringLiteral("b")});
    }

    void projects()
    {
        Data d;
        QVERIFY(!NotesLogic::addProject(d, QStringLiteral("  ")));
        const QString a = NotesLogic::addProject(d, QStringLiteral(" Compass "))->id;
        NotesLogic::addProject(d, QStringLiteral("Postmark"));
        QCOMPARE(d.projects[0].name, QStringLiteral("Compass"));   // projects stay in the order added
        QCOMPARE(d.projects[1].name, QStringLiteral("Postmark"));

        QVERIFY(NotesLogic::setProjectNote(d, a, QStringLiteral(" stage 4 ")));
        QCOMPARE(d.projects[0].note, QStringLiteral("stage 4"));
        QVERIFY(!NotesLogic::setProjectNote(d, a, QStringLiteral("stage 4")));
        QVERIFY(NotesLogic::removeProject(d, a));
        QCOMPARE(d.projects.size(), 1);
    }
};

QTEST_APPLESS_MAIN(TestNotes)
#include "tst_notes.moc"
