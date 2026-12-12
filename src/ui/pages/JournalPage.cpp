// JournalPage.cpp

#include "JournalPage.h"

#include "core/NotesLogic.h"
#include "ui/widgets/AutoTextEdit.h"
#include "ui/widgets/Kit.h"

#include <QBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QToolButton>

namespace compass {

namespace {

QToolButton *navButton(const QString &text, QWidget *parent)
{
    auto *b = new QToolButton(parent);
    b->setObjectName(QStringLiteral("JournalNav"));
    b->setText(text);
    b->setAccessibleName(text);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

} // namespace

JournalPage::JournalPage(AppData *app, QWidget *parent)
    : PageBase(app, AppData::Journal, parent)
{
    // ---- new entry ----
    auto *newCard = new Kit::Card(QStringLiteral("new entry"), this);
    m_newTitle = Kit::lineEdit(QStringLiteral("title (optional)…"), newCard);
    m_newText = new AutoTextEdit(QStringLiteral("what's happening, what's on your mind…"), 3, newCard);
    m_newTitle->setObjectName(QStringLiteral("NewEntryTitle"));
    m_newText->setObjectName(QStringLiteral("NewEntryText"));
    m_newSave = Kit::primaryButton(QStringLiteral("save"), newCard);
    m_newSave->setEnabled(false);
    connect(m_newText, &QPlainTextEdit::textChanged, this,
            [this] { m_newSave->setEnabled(!m_newText->toPlainText().trimmed().isEmpty()); });
    connect(m_newSave, &QPushButton::clicked, this, &JournalPage::addEntry);
    newCard->body()->setSpacing(10);
    newCard->body()->addWidget(m_newTitle);
    newCard->body()->addWidget(m_newText);
    newCard->body()->addWidget(m_newSave, 0, Qt::AlignLeft);

    // ---- book ----
    m_bookCard = new Kit::Card(QStringLiteral("journal"), this);
    m_search = Kit::lineEdit(QStringLiteral("search the journal…"), m_bookCard);
    m_search->setObjectName(QStringLiteral("JournalSearch"));
    m_search->setClearButtonEnabled(true);
    connect(m_search, &QLineEdit::textChanged, this, [this] {
        commitEdits();
        m_index = 0;
        rebuild();
    });

    m_page = new QFrame(m_bookCard);
    m_page->setObjectName(QStringLiteral("JournalPaper"));
    m_date = new QLabel(m_page);
    m_date->setObjectName(QStringLiteral("SmallInfo"));
    m_delete = new Kit::ConfirmButton(QStringLiteral("delete"), m_page);
    connect(m_delete, &Kit::ConfirmButton::confirmed, this, [this] {
        const QString id = m_shownId;
        m_shownId.clear();   // this page is going away, so its edits are no longer saved
        this->app()->modify(AppData::Journal, [&](Data &d) { NotesLogic::removeEntry(d, id); });
    });
    m_title = new QLineEdit(m_page);
    m_title->setObjectName(QStringLiteral("JournalTitle"));
    m_title->setPlaceholderText(QStringLiteral("title…"));
    m_text = new AutoTextEdit(QStringLiteral("entry text…"), 3, m_page);
    m_text->setObjectName(QStringLiteral("JournalText"));
    m_empty = Kit::emptyState(QString(), m_bookCard);

    // Saving edits: immediately on leaving the field, or after a second of no typing.
    m_commitTimer.setSingleShot(true);
    m_commitTimer.setInterval(1000);
    connect(&m_commitTimer, &QTimer::timeout, this, &JournalPage::commitEdits);
    connect(m_title, &QLineEdit::textEdited, &m_commitTimer, qOverload<>(&QTimer::start));
    connect(m_text, &QPlainTextEdit::textChanged, this, [this] {
        if (m_text->hasFocus())   // we change the text ourselves when flipping; that is not an edit
            m_commitTimer.start();
    });
    connect(m_title, &QLineEdit::editingFinished, this, &JournalPage::commitEdits);
    connect(m_text, &AutoTextEdit::editingFinished, this, &JournalPage::commitEdits);

    auto *pageTop = new QHBoxLayout;
    pageTop->addWidget(m_date);
    pageTop->addStretch();
    pageTop->addWidget(m_delete);
    auto *p = new QVBoxLayout(m_page);
    p->setContentsMargins(16, 12, 16, 16);
    p->setSpacing(6);
    p->addLayout(pageTop);
    p->addWidget(m_title);
    p->addWidget(m_text);

    m_prev = navButton(QStringLiteral("‹ back"), m_bookCard);
    m_next = navButton(QStringLiteral("next ›"), m_bookCard);
    m_counter = new QLabel(m_bookCard);
    m_counter->setObjectName(QStringLiteral("SmallInfo"));
    m_counter->setAlignment(Qt::AlignCenter);
    connect(m_prev, &QToolButton::clicked, this, [this] { go(-1); });
    connect(m_next, &QToolButton::clicked, this, [this] { go(+1); });
    auto *nav = new QHBoxLayout;
    nav->addWidget(m_prev);
    nav->addWidget(m_counter, 1);
    nav->addWidget(m_next);

    m_bookCard->body()->setSpacing(12);
    m_bookCard->body()->addWidget(m_search);
    m_bookCard->body()->addWidget(m_page);
    m_bookCard->body()->addWidget(m_empty);
    m_bookCard->body()->addLayout(nav);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);
    layout->addWidget(newCard);
    layout->addWidget(m_bookCard);
    layout->addStretch();
}

void JournalPage::rebuild()
{
    const QList<const JournalEntry *> pages = NotesLogic::pages(app()->data(), m_search->text());
    m_bookCard->setBadge(int(app()->data().journal.size()));

    if (!m_jumpTo.isEmpty()) {
        for (qsizetype i = 0; i < pages.size(); ++i) {
            if (pages[i]->id == m_jumpTo)
                m_index = int(i);
        }
        m_jumpTo.clear();
    }
    m_index = qBound(0, m_index, qMax(0, int(pages.size()) - 1));

    const bool any = !pages.isEmpty();
    m_page->setVisible(any);
    m_empty->setVisible(!any);
    m_prev->setEnabled(any && m_index > 0);
    m_next->setEnabled(any && m_index < pages.size() - 1);
    if (!any) {
        m_shownId.clear();
        m_empty->setText(m_search->text().trimmed().isEmpty() ? QStringLiteral("empty so far, write the first page")
                                                              : QStringLiteral("nothing found"));
        m_counter->clear();
        return;
    }

    const JournalEntry *e = pages[m_index];
    m_shownId = e->id;
    m_date->setText(QLocale(QLocale::English).toString(e->createdAt, QStringLiteral("d MMMM yyyy, HH:mm")));
    m_title->setText(e->title);
    if (m_text->toPlainText() != e->text)   // don't touch the field needlessly: setPlainText resets the cursor
        m_text->setPlainText(e->text);
    m_counter->setText(QStringLiteral("%1 / %2").arg(m_index + 1).arg(pages.size()));
}

void JournalPage::commitEdits()
{
    m_commitTimer.stop();
    if (m_shownId.isEmpty())
        return;
    const QString id = m_shownId;
    const QString title = m_title->text();
    const QString text = m_text->toPlainText();
    const JournalEntry *e = nullptr;
    for (const JournalEntry &j : app()->data().journal) {
        if (j.id == id)
            e = &j;
    }
    if (!e)
        return;
    // Compare first: if nothing changed, leave the data alone and don't trigger a save.
    if (e->title == title.trimmed() && (e->text == text.trimmed() || text.trimmed().isEmpty()))
        return;
    modifyHere(AppData::Journal, [&](Data &d) {
        NotesLogic::setEntryTitle(d, id, title);
        NotesLogic::setEntryText(d, id, text);
    });
}

void JournalPage::addEntry()
{
    QString id;
    app()->modify(AppData::Journal, [&](Data &d) {
        if (const JournalEntry *e = NotesLogic::addEntry(d, m_newTitle->text(), m_newText->toPlainText(),
                                                         QDateTime::currentDateTime()))
            id = e->id;
    });
    if (id.isEmpty())
        return;
    m_newTitle->clear();
    m_newText->clear();
    m_search->clear();   // otherwise the new entry might not match the search
    m_jumpTo = id;       // opens on rebuild
}

void JournalPage::go(int delta)
{
    commitEdits();
    m_index += delta;
    rebuild();
}

void JournalPage::hideEvent(QHideEvent *event)
{
    commitEdits();   // switched section: don't lose what was typed
    PageBase::hideEvent(event);
}

} // namespace compass
