// tst_custom_gui.cpp — GUI tests for custom sections: the builder, the menu button,
// list entries, calendar marks, renaming and deleting.

#include "core/AppData.h"
#include "core/HomeLogic.h"
#include "core/SectionLogic.h"
#include "core/Storage.h"
#include "ui/MainWindow.h"
#include "ui/Sidebar.h"
#include "ui/Theme.h"
#include "ui/pages/CustomSectionPage.h"
#include "ui/pages/HomePage.h"
#include "ui/pages/SectionBuilderPage.h"
#include "ui/pages/SettingsPage.h"
#include "ui/widgets/Chips.h"
#include "ui/widgets/HomeWidgets.h"
#include "ui/widgets/Kit.h"
#include "ui/widgets/MonthGrid.h"

#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include <memory>

using namespace compass;

class TestCustomGui : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_dir;
    std::unique_ptr<AppData> m_app;
    std::unique_ptr<Storage> m_storage;
    std::unique_ptr<MainWindow> m_window;

    const Data &data() const { return m_app->data(); }

    static void settle()
    {
        for (int i = 0; i < 5; ++i) {
            QCoreApplication::processEvents();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        }
    }

    NavButton *sectionButton(const QString &id) const
    {
        for (NavButton *b : m_window->findChildren<NavButton *>(QStringLiteral("nav_section_") + id))
            if (!b->isHidden())
                return b;
        return nullptr;
    }

    QString makeList()
    {
        QString id;
        m_app->modify(AppData::Sections, [&](Data &d) {
            id = SectionLogic::createList(d, QStringLiteral("Books"),
                                          {Field{{}, QStringLiteral("title"), FieldType::Text},
                                           Field{{}, QStringLiteral("pages"), FieldType::Number},
                                           Field{{}, QStringLiteral("liked"), FieldType::Check}})
                     ->id;
        });
        settle();
        return id;
    }

    QString makeCalendar()
    {
        QString id;
        m_app->modify(AppData::Sections, [&](Data &d) {
            id = SectionLogic::createCalendar(d, QStringLiteral("Workouts"), QColor(0x6FA3D9))->id;
        });
        settle();
        return id;
    }

    static QPushButton *button(QWidget *in, const QString &text)
    {
        for (QPushButton *b : in->findChildren<QPushButton *>())
            if (!b->isHidden() && b->text() == text)
                return b;
        return nullptr;
    }

private slots:
    void initTestCase()
    {
        Theme::loadFonts();
        Theme::apply(Settings{});
    }

    void init()
    {
        m_dir = std::make_unique<QTemporaryDir>();
        m_app = std::make_unique<AppData>();
        m_storage = std::make_unique<Storage>(m_app.get(), m_dir->path());
        m_storage->load();
        m_window = std::make_unique<MainWindow>(m_app.get(), m_storage.get());
        m_window->resize(480, 900);
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        settle();
    }

    void cleanup()
    {
        m_window.reset();
        m_storage.reset();
        m_app.reset();
        m_dir.reset();
    }

    void builderCreatesListSection()
    {
        m_window->switchTo(Page::Settings);
        settle();
        button(m_window->currentWidget(), QStringLiteral("new section"))->click();
        settle();
        auto *builder = qobject_cast<SectionBuilderPage *>(m_window->currentWidget());
        QVERIFY(builder);
        QVERIFY(builder->kindRow()->isVisible());   // a new section's kind can be chosen

        // No name: an error, nothing created.
        button(builder, QStringLiteral("save"))->click();
        settle();
        QVERIFY(data().customSections.isEmpty());
        QVERIFY(builder->findChild<QLabel *>(QStringLiteral("ErrorText"))->isVisible());

        QTest::keyClicks(builder->nameEdit(), QStringLiteral("Plants"));
        // The first field already exists: name it and add a second, numeric one.
        QList<QLineEdit *> labels;
        for (QLineEdit *e : builder->findChildren<QLineEdit *>())
            if (!e->isHidden() && e->placeholderText().startsWith(QLatin1String("field name")))
                labels << e;
        QCOMPARE(labels.size(), 1);
        QTest::keyClicks(labels[0], QStringLiteral("name"));
        for (QToolButton *b : builder->findChildren<QToolButton *>())
            if (b->accessibleName() == QLatin1String("add field"))
                b->click();
        settle();
        QLineEdit *second = nullptr;
        ChipRow *secondType = nullptr;
        for (QLineEdit *e : builder->findChildren<QLineEdit *>())
            if (!e->isHidden() && e->placeholderText().startsWith(QLatin1String("field name")) && e != labels[0]) {
                second = e;
                secondType = e->parentWidget()->findChild<ChipRow *>();
            }
        QVERIFY(second && secondType);
        QTest::keyClicks(second, QStringLiteral("watered every N days"));
        secondType->chip(QStringLiteral("number"))->click();
        button(builder, QStringLiteral("save"))->click();
        settle();

        QCOMPARE(data().customSections.size(), 1);
        const CustomSection &s = data().customSections[0];
        QCOMPARE(s.name, QStringLiteral("Plants"));
        QCOMPARE(s.kind, CustomSection::Kind::List);
        QCOMPARE(s.fields.size(), 2);
        QCOMPARE(s.fields[1].type, FieldType::Number);
        QCOMPARE(m_window->currentPage(), Page::Settings);   // after "save", back to settings
        QVERIFY(qobject_cast<SettingsPage *>(m_window->currentWidget()));
        QVERIFY(sectionButton(s.id));                         // a menu button
    }

    void builderCreatesCalendar()
    {
        m_window->openSectionBuilder(QString());
        settle();
        auto *builder = qobject_cast<SectionBuilderPage *>(m_window->currentWidget());
        QTest::keyClicks(builder->nameEdit(), QStringLiteral("Water"));
        builder->kindRow()->chip(QStringLiteral("calendar"))->click();
        QVERIFY(builder->colorRow()->isVisible());
        builder->colorRow()->chip(QColor(0xD9B84A).name())->click();
        button(builder, QStringLiteral("save"))->click();
        settle();
        QCOMPARE(data().customSections[0].kind, CustomSection::Kind::Calendar);
        QCOMPARE(data().customSections[0].color, QColor(0xD9B84A));
    }

    void listEntries()
    {
        const QString id = makeList();
        sectionButton(id)->click();
        settle();
        auto *page = qobject_cast<CustomSectionPage *>(m_window->currentWidget());
        QVERIFY(page);
        QList<QLineEdit *> inputs;
        for (QLineEdit *e : page->findChildren<QLineEdit *>())
            if (!e->isHidden())
                inputs << e;
        QCOMPARE(inputs.size(), 2);   // title and pages; liked is a checkbox
        QTest::keyClicks(inputs[0], QStringLiteral("Dune"));
        QTest::keyClicks(inputs[1], QStringLiteral("12,5"));   // a comma works too
        page->findChild<QCheckBox *>()->setChecked(true);
        button(page, QStringLiteral("add"))->click();
        settle();

        const CustomSection &s = data().customSections[0];
        QCOMPARE(s.entries.size(), 1);
        QCOMPARE(s.entries[0].values.value(s.fields[0].id).toString(), QStringLiteral("Dune"));
        QCOMPARE(s.entries[0].values.value(s.fields[1].id).toDouble(), 12.5);
        QVERIFY(s.entries[0].values.value(s.fields[2].id).toBool());
        QVERIFY(inputs[0]->text().isEmpty());   // the form is cleared
        QVERIFY(!page->findChild<QCheckBox *>()->isChecked());

        // An empty entry can't be added, and the form doesn't change.
        button(page, QStringLiteral("add"))->click();
        settle();
        QCOMPARE(data().customSections[0].entries.size(), 1);

        // Deleting takes two clicks.
        Kit::ConfirmButton *del = nullptr;
        for (Kit::ConfirmButton *b : page->findChildren<Kit::ConfirmButton *>())
            if (!b->isHidden())
                del = b;
        del->click();
        del->click();
        settle();
        QVERIFY(data().customSections[0].entries.isEmpty());
    }

    void calendarMarks()
    {
        const QString id = makeCalendar();
        m_window->openSection(id);
        settle();
        auto *page = qobject_cast<CustomSectionPage *>(m_window->currentWidget());
        QVERIFY(page && page->grid());
        const QDate day(QDate::currentDate().year(), QDate::currentDate().month(), 3);
        QTest::mouseClick(page->grid(), Qt::LeftButton, {}, page->grid()->dayRect(day).center());
        settle();
        QVERIFY(data().customSections[0].marks.contains(day));
        QLabel *stat = nullptr;
        for (QLabel *l : page->findChildren<QLabel *>())
            if (l->text().startsWith(QLatin1String("marked in")))
                stat = l;
        QVERIFY(stat->text().endsWith(QLatin1String(": 1")));
        QTest::mouseClick(page->grid(), Qt::LeftButton, {}, page->grid()->dayRect(day).center());
        settle();
        QVERIFY(data().customSections[0].marks.isEmpty());
        QVERIFY(stat->text().endsWith(QLatin1String(": 0")));
    }

    void renameUpdatesMenuAndTitle()
    {
        const QString id = makeList();
        m_window->openSection(id);
        settle();
        m_window->openSectionBuilder(id);
        settle();
        auto *builder = qobject_cast<SectionBuilderPage *>(m_window->currentWidget());
        QVERIFY(!builder->kindRow()->isVisible());   // the kind can no longer change
        QCOMPARE(builder->nameEdit()->text(), QStringLiteral("Books"));
        builder->nameEdit()->selectAll();
        QTest::keyClicks(builder->nameEdit(), QStringLiteral("Reading"));
        button(builder, QStringLiteral("save"))->click();
        settle();
        QCOMPARE(data().customSections[0].name, QStringLiteral("Reading"));
        QCOMPARE(data().customSections[0].fields.size(), 3);   // the fields were not lost
        QCOMPARE(sectionButton(id)->accessibleName(), QStringLiteral("Reading"));
    }

    void deleteRemovesEverywhere()
    {
        const QString id = makeCalendar();
        m_app->modify(AppData::Home, [&](Data &d) { HomeLogic::addWidget(d, {QLatin1String(HomeLogic::kSection), id}); });
        m_window->openSection(id);
        settle();
        QVERIFY(m_window->findChild<HomePage *>()->widgetFor(QLatin1String(HomeLogic::kSection), id));

        // Section deleted while open: the menu, home page and the page itself are all cleaned up.
        m_app->modify(AppData::Sections | AppData::Home, [&](Data &d) { SectionLogic::remove(d, id); });
        settle();
        QVERIFY(!sectionButton(id));
        QCOMPARE(m_window->currentWidget(), m_window->findChild<HomePage *>());
        QVERIFY(!m_window->findChild<HomePage *>()->widgetFor(QLatin1String(HomeLogic::kSection), id));
        QVERIFY(m_window->findChildren<CustomSectionPage *>().isEmpty());
    }

    void deleteFromSettingsNeedsConfirmation()
    {
        makeList();
        m_window->switchTo(Page::Settings);
        settle();
        Kit::ConfirmButton *del = m_window->currentWidget()->findChild<Kit::ConfirmButton *>();
        del->click();
        settle();
        QCOMPARE(data().customSections.size(), 1);
        del->click();
        settle();
        QVERIFY(data().customSections.isEmpty());
    }

    void homeSectionCards()
    {
        const QString cal = makeCalendar();
        const QString list = makeList();
        m_app->modify(AppData::Home, [&](Data &d) {
            HomeLogic::addWidget(d, {QLatin1String(HomeLogic::kSection), cal});
            HomeLogic::addWidget(d, {QLatin1String(HomeLogic::kSection), list});
        });
        m_window->switchTo(Page::Home);
        settle();
        auto *home = m_window->findChild<HomePage *>();
        auto *calCard = qobject_cast<SectionCard *>(home->widgetFor(QLatin1String(HomeLogic::kSection), cal));
        QVERIFY(calCard && calCard->grid());
        const QDate today = QDate::currentDate();
        QTest::mouseClick(calCard->grid(), Qt::LeftButton, {}, calCard->grid()->dayRect(today).center());
        settle();
        QVERIFY(SectionLogic::find(data(), cal)->marks.contains(today));   // marked right from the home page

        auto *listCard = qobject_cast<SectionCard *>(home->widgetFor(QLatin1String(HomeLogic::kSection), list));
        QVERIFY(listCard && !listCard->grid());
        for (QToolButton *b : listCard->findChildren<QToolButton *>())
            if (b->accessibleName() == QLatin1String("open section"))
                b->click();
        settle();
        auto *page = qobject_cast<CustomSectionPage *>(m_window->currentWidget());
        QVERIFY(page);
        QCOMPARE(page->sectionId(), list);
        QVERIFY(sectionButton(list)->isChecked());
    }
};

QTEST_MAIN(TestCustomGui)
#include "tst_custom_gui.moc"
