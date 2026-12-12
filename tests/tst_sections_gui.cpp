// tst_sections_gui.cpp — GUI tests for the journal, projects, games and movies/books.
//
// As before, they repeat the manual check: type, click, flip pages,
// and after each step check both the data (AppData) and the screen.

#include "core/AppData.h"
#include "core/ImageStore.h"
#include "core/NotesLogic.h"
#include "core/ReviewLogic.h"
#include "core/Storage.h"
#include "ui/MainWindow.h"
#include "ui/Sidebar.h"
#include "ui/Theme.h"
#include "ui/pages/JournalPage.h"
#include "ui/pages/ProjectsPage.h"
#include "ui/pages/ReviewsPage.h"
#include "ui/widgets/AutoTextEdit.h"
#include "ui/widgets/Chips.h"
#include "ui/widgets/Kit.h"
#include "ui/widgets/ReviewCard.h"
#include "ui/widgets/ReviewForm.h"
#include "ui/widgets/SimpleList.h"

#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include <memory>

using namespace compass;
using ReviewLogic::Kind;
using ReviewLogic::List;

class TestSectionsGui : public QObject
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

    template <typename T>
    T *open(Page page)
    {
        m_window->findChild<NavButton *>(QStringLiteral("nav_") + QLatin1String(pageInfo(page).key))->click();
        settle();
        // Games and media are one class; the right page is the visible one.
        for (T *p : m_window->findChildren<T *>())
            if (p->isVisible())
                return p;
        return nullptr;
    }

    template <typename T>
    static T *child(QWidget *in, const char *name)
    {
        return in->findChild<T *>(QLatin1String(name));
    }

    // Visible widgets of type T on a page (old ones pending deletion are hidden).
    template <typename T>
    static QList<T *> visible(QWidget *in)
    {
        QList<T *> out;
        for (T *w : in->findChildren<T *>())
            if (!w->isHidden())
                out << w;
        return out;
    }

    static QPushButton *buttonWithText(QWidget *in, const QString &text)
    {
        for (QPushButton *b : visible<QPushButton>(in))
            if (b->text() == text)
                return b;
        return nullptr;
    }

    static QStringList cardTitles(QWidget *page)
    {
        QStringList out;
        for (ReviewCard *c : visible<ReviewCard>(page))
            out << c->findChild<QLabel *>(QStringLiteral("ReviewTitle"))->text();
        return out;
    }

    // Click "delete" twice, with confirmation.
    static void confirmDelete(Kit::ConfirmButton *b)
    {
        b->click();
        QVERIFY(b->isArmed());
        QCOMPARE(b->text(), QStringLiteral("sure?"));
        b->click();
        settle();
    }

    void addEntry(JournalPage *page, const QString &title, const QString &text)
    {
        auto *t = child<QLineEdit>(page, "NewEntryTitle");
        auto *body = child<AutoTextEdit>(page, "NewEntryText");
        QTest::keyClicks(t, title);
        QTest::keyClicks(body, text);
        QPushButton *save = buttonWithText(page, QStringLiteral("save"));
        QVERIFY(save && save->isEnabled());
        save->click();
        settle();
    }

    // A cover image in a temporary folder, as if picked in the file dialog.
    QString makePoster()
    {
        QImage img(900, 1200, QImage::Format_RGB32);
        img.fill(QColor(120, 60, 200));
        const QString path = m_dir->filePath(QStringLiteral("poster.png"));
        img.save(path);
        return path;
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
        m_storage = std::make_unique<Storage>(m_app.get(), m_dir->path() + QStringLiteral("/data"));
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

    // ---------------- journal ----------------

    void journalAddAndFlip()
    {
        auto *page = open<JournalPage>(Page::Journal);
        QVERIFY(page);
        QVERIFY(!buttonWithText(page, QStringLiteral("save"))->isEnabled());   // nothing to save without text
        QVERIFY(!child<QWidget>(page, "JournalPaper")->isVisible());

        addEntry(page, QStringLiteral("monday"), QStringLiteral("first page"));
        QCOMPARE(data().journal.size(), 1);
        QCOMPARE(page->counter()->text(), QStringLiteral("1 / 1"));
        QVERIFY(child<QLineEdit>(page, "NewEntryTitle")->text().isEmpty());   // the form is cleared

        addEntry(page, QString(), QStringLiteral("second page"));
        QCOMPARE(page->counter()->text(), QStringLiteral("2 / 2"));            // the new entry opened
        QCOMPARE(child<AutoTextEdit>(page, "JournalText")->toPlainText(), QStringLiteral("second page"));

        QToolButton *back = page->findChild<QToolButton *>(QStringLiteral("JournalNav"));
        QVERIFY(back->text().contains(QLatin1String("back")));
        back->click();
        settle();
        QCOMPARE(page->counter()->text(), QStringLiteral("1 / 2"));
        QCOMPARE(child<QLineEdit>(page, "JournalTitle")->text(), QStringLiteral("monday"));
        QVERIFY(!back->isEnabled());   // this is the first page
    }

    void journalEditInPlace()
    {
        m_app->modify(AppData::Journal, [](Data &d) {
            NotesLogic::addEntry(d, QStringLiteral("old"), QStringLiteral("old text"), QDateTime::currentDateTime().addDays(-1));
            NotesLogic::addEntry(d, QStringLiteral("new"), QStringLiteral("new text"), QDateTime::currentDateTime());
        });
        auto *page = open<JournalPage>(Page::Journal);
        auto *title = child<QLineEdit>(page, "JournalTitle");
        auto *text = child<AutoTextEdit>(page, "JournalText");
        QCOMPARE(title->text(), QStringLiteral("old"));

        // The edit is saved a second after typing stops,
        // and the field stays the same widget (the page doesn't rebuild under the cursor).
        text->setFocus();
        text->moveCursor(QTextCursor::End);
        QTest::keyClicks(text, QStringLiteral(" + more"));
        QTRY_COMPARE_WITH_TIMEOUT(data().journal[1].text, QStringLiteral("old text + more"), 3000);
        QCOMPARE(child<AutoTextEdit>(page, "JournalText"), text);
        QCOMPARE(text->toPlainText(), QStringLiteral("old text + more"));

        // Editing the title then clicking "next" saves to the entry being edited, not the next one.
        title->setFocus();
        title->selectAll();
        QTest::keyClicks(title, QStringLiteral("renamed"));
        page->findChildren<QToolButton *>(QStringLiteral("JournalNav")).last()->click();
        settle();
        QCOMPARE(data().journal[1].title, QStringLiteral("renamed"));
        QCOMPARE(data().journal[0].title, QStringLiteral("new"));
        QCOMPARE(title->text(), QStringLiteral("new"));
    }

    void journalSearch()
    {
        m_app->modify(AppData::Journal, [](Data &d) {
            NotesLogic::addEntry(d, QStringLiteral("trip"), QStringLiteral("train to Gdansk"), QDateTime::currentDateTime());
            NotesLogic::addEntry(d, QString(), QStringLiteral("quiet day"), QDateTime::currentDateTime());
        });
        auto *page = open<JournalPage>(Page::Journal);
        auto *search = child<QLineEdit>(page, "JournalSearch");
        QTest::keyClicks(search, QStringLiteral("GDANSK"));
        settle();
        QCOMPARE(page->counter()->text(), QStringLiteral("1 / 1"));
        QCOMPARE(child<QLineEdit>(page, "JournalTitle")->text(), QStringLiteral("trip"));

        QTest::keyClicks(search, QStringLiteral("xyz"));
        settle();
        QVERIFY(!child<QWidget>(page, "JournalPaper")->isVisible());
        QVERIFY(!visible<QLabel>(page).isEmpty());
        bool found = false;
        for (QLabel *l : visible<QLabel>(page))
            found |= l->text() == QLatin1String("nothing found");
        QVERIFY(found);
    }

    void journalDeleteNeedsConfirmation()
    {
        m_app->modify(AppData::Journal, [](Data &d) {
            NotesLogic::addEntry(d, {}, QStringLiteral("keep me"), QDateTime::currentDateTime());
        });
        auto *page = open<JournalPage>(Page::Journal);
        auto *del = page->findChild<Kit::ConfirmButton *>();
        del->click();
        settle();
        QCOMPARE(data().journal.size(), 1);   // one click is not enough
        QVERIFY(del->isArmed());
        QTRY_VERIFY_WITH_TIMEOUT(!del->isArmed(), 4000);   // after 3 seconds the button resets
        QCOMPARE(del->text(), QStringLiteral("delete"));
        confirmDelete(del);
        QVERIFY(data().journal.isEmpty());
        QVERIFY(!child<QWidget>(page, "JournalPaper")->isVisible());
    }

    // ---------------- projects ----------------

    void projects()
    {
        auto *page = open<ProjectsPage>(Page::Projects);
        QVERIFY(page);
        QLineEdit *input = nullptr;
        for (QLineEdit *e : visible<QLineEdit>(page))
            if (e->placeholderText().startsWith(QLatin1String("new project")))
                input = e;
        QVERIFY(input);
        QTest::keyClicks(input, QStringLiteral("Compass"));
        QTest::keyClick(input, Qt::Key_Return);
        settle();
        QCOMPARE(data().projects.size(), 1);
        QCOMPARE(data().projects[0].name, QStringLiteral("Compass"));
        QVERIFY(input->text().isEmpty());

        // Note: leaving the field saves it.
        QLineEdit *note = nullptr;
        for (QLineEdit *e : visible<QLineEdit>(page))
            if (e->objectName() == QLatin1String("CommentEdit"))
                note = e;
        QVERIFY(note);
        note->setFocus();
        QTest::keyClicks(note, QStringLiteral("stage 4"));
        input->setFocus();
        settle();
        QCOMPARE(data().projects[0].note, QStringLiteral("stage 4"));

        QToolButton *del = nullptr;
        for (QToolButton *b : visible<QToolButton>(page))
            if (b->accessibleName() == QLatin1String("delete project"))
                del = b;
        del->click();
        settle();
        QVERIFY(data().projects.isEmpty());
    }

    // ---------------- games and media ----------------

    void reviewFormAndCover()
    {
        auto *page = open<ReviewsPage>(Page::Games);
        QVERIFY(page);
        ReviewForm *form = page->form();
        QVERIFY(!form->saveButton()->isEnabled());
        QTest::keyClicks(form->titleEdit(), QStringLiteral("Star Garden"));
        QVERIFY(!form->saveButton()->isEnabled());   // not without a score
        form->scores()->chip(QStringLiteral("8"))->click();
        QVERIFY(form->saveButton()->isEnabled());
        QTest::keyClicks(form->genreEdit(), QStringLiteral("cozy"));
        QTest::keyClicks(form->likedEdit(), QStringLiteral("music"));
        form->setCoverFile(makePoster());
        form->saveButton()->click();
        settle();

        QCOMPARE(data().games.size(), 1);
        const Review r = data().games[0];   // a copy: after deletion a reference into the list would dangle
        QCOMPARE(r.score, 8);
        QCOMPARE(r.genre, QStringLiteral("cozy"));
        QCOMPARE(r.liked, QStringLiteral("music"));
        QVERIFY(!r.image.isEmpty());
        const QImage stored(ImageStore::path(r.image, m_storage->imagesDir()));
        QCOMPARE(stored.width(), ImageStore::kMaxWidth);   // the cover was scaled down

        // The card appeared and the form is cleared.
        QCOMPARE(cardTitles(page), QStringList{QStringLiteral("Star Garden")});
        auto *card = visible<ReviewCard>(page).first();
        QCOMPARE(card->findChild<QLabel *>(QStringLiteral("ScoreText"))->text(), QStringLiteral("8/10"));
        QVERIFY(!card->findChild<QLabel *>(QStringLiteral("Cover"))->pixmap().isNull());
        QVERIFY(form->titleEdit()->text().isEmpty());
        QVERIFY(form->scores()->selected().isEmpty());
        QVERIFY(form->coverFile().isEmpty());

        // Deleting a review also deletes its cover file.
        confirmDelete(card->findChild<Kit::ConfirmButton *>());
        QVERIFY(data().games.isEmpty());
        QVERIFY(!QFile::exists(ImageStore::path(r.image, m_storage->imagesDir())));
    }

    void brokenCoverKeepsForm()
    {
        auto *page = open<ReviewsPage>(Page::Games);
        ReviewForm *form = page->form();
        QTest::keyClicks(form->titleEdit(), QStringLiteral("Iron Lantern"));
        form->scores()->chip(QStringLiteral("7"))->click();
        const QString bad = m_dir->filePath(QStringLiteral("not-an-image.png"));
        QFile f(bad);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("definitely not a png");
        f.close();
        form->setCoverFile(bad);
        form->saveButton()->click();
        settle();
        QVERIFY(data().games.isEmpty());                                  // not saved
        QCOMPARE(form->titleEdit()->text(), QStringLiteral("Iron Lantern"));   // nothing was lost
        QVERIFY(form->findChild<QLabel *>(QStringLiteral("ErrorText"))->isVisible());
    }

    void sortAndFilter()
    {
        const QDateTime now = QDateTime::currentDateTime();
        m_app->modify(AppData::Reviews, [&](Data &d) {
            auto add = [&](const char *title, int score, const char *type, int daysAgo) {
                ReviewLogic::Draft r;
                r.title = QLatin1String(title);
                r.score = score;
                r.type = QLatin1String(type);
                ReviewLogic::add(d, Kind::Media, r, now.addDays(-daysAgo));
            };
            add("Dune", 8, "book", 3);
            add("Arcane", 9, "show", 2);
            add("Berserk", 10, "manga", 1);
        });
        auto *page = open<ReviewsPage>(Page::Media);
        QCOMPARE(cardTitles(page), (QStringList{"Berserk", "Arcane", "Dune"}));   // by date

        page->sortRow()->chip(QStringLiteral("score"))->click();
        settle();
        QCOMPARE(cardTitles(page), (QStringList{"Berserk", "Arcane", "Dune"}));
        m_app->modify(AppData::Reviews, [](Data &d) { d.media[2].score = 10; d.media[0].score = 5; });   // Dune 10, Berserk 5
        settle();
        QCOMPARE(cardTitles(page), (QStringList{"Dune", "Arcane", "Berserk"}));

        page->filterRow()->chip(QStringLiteral("book"))->click();
        settle();
        QCOMPARE(cardTitles(page), QStringList{QStringLiteral("Dune")});
        page->filterRow()->chip(QStringLiteral("anime"))->click();
        settle();
        QVERIFY(cardTitles(page).isEmpty());
        page->filterRow()->chip(QStringLiteral("all"))->click();
        settle();
        QCOMPARE(cardTitles(page).size(), 3);
    }

    void simpleLists()
    {
        auto *games = open<ReviewsPage>(Page::Games);
        SimpleList *playing = games->findChild<SimpleList *>();
        QTest::keyClicks(playing->input(), QStringLiteral("Night Ferry"));
        QTest::keyClick(playing->input(), Qt::Key_Return);
        settle();
        QCOMPARE(data().currentGames.size(), 1);
        QVERIFY(data().currentGames[0].type.isEmpty());

        auto *media = open<ReviewsPage>(Page::Media);
        const QList<SimpleList *> lists = media->findChildren<SimpleList *>();
        QCOMPARE(lists.size(), 2);
        SimpleList *wishlist = lists[1];   // the second: "want to watch / read"
        wishlist->types()->chip(QStringLiteral("anime"))->click();
        QTest::keyClicks(wishlist->input(), QStringLiteral("Glass Fox"));
        buttonWithText(wishlist, QStringLiteral("add"))->click();
        settle();
        QCOMPARE(data().mediaWishlist.size(), 1);
        QCOMPARE(data().mediaWishlist[0].type, QStringLiteral("anime"));
        QVERIFY(data().currentMedia.isEmpty());

        // A row with a type and ✕.
        QToolButton *remove = nullptr;
        for (QToolButton *b : visible<QToolButton>(wishlist))
            if (b->accessibleName() == QLatin1String("remove"))
                remove = b;
        QVERIFY(remove);
        remove->click();
        settle();
        QVERIFY(data().mediaWishlist.isEmpty());
    }

    void formSurvivesRebuild()
    {
        auto *page = open<ReviewsPage>(Page::Games);
        QTest::keyClicks(page->form()->titleEdit(), QStringLiteral("half-written"));
        page->form()->scores()->chip(QStringLiteral("6"))->click();
        // Something added to "now playing" rebuilt the page, and the unfinished review is still there.
        SimpleList *playing = page->findChild<SimpleList *>();
        QTest::keyClicks(playing->input(), QStringLiteral("Something"));
        QTest::keyClick(playing->input(), Qt::Key_Return);
        settle();
        QCOMPARE(page->form()->titleEdit()->text(), QStringLiteral("half-written"));
        QCOMPARE(page->form()->scores()->selected(), QStringLiteral("6"));
    }
};

QTEST_MAIN(TestSectionsGui)
#include "tst_sections_gui.moc"
