// JournalPage.h — the journal section: a new entry and the book of entries.
//
// The book is flipped with ‹ back / next ›; the first page is the oldest entry.
// The title and text of the open page are edited in place. An edit is saved
// on leaving the field, flipping, searching, leaving the section, and a second
// after typing stops (in case the app is closed right away).
//
// The page widgets are created once; rebuild() only changes their content.
// So a field is never recreated under the cursor and doesn't lose focus.

#pragma once

#include "PageBase.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QToolButton;

namespace compass {

class AutoTextEdit;

namespace Kit {
class Card;
class ConfirmButton;
}

class JournalPage : public PageBase
{
    Q_OBJECT

public:
    explicit JournalPage(AppData *app, QWidget *parent = nullptr);

    // For tests: what is open now.
    QString shownId() const { return m_shownId; }
    QLabel *counter() const { return m_counter; }

protected:
    void rebuild() override;
    void hideEvent(QHideEvent *event) override;

private:
    void addEntry();
    void go(int delta);
    void commitEdits();   // save the open page's edit, if any

    // ---- new entry ----
    QLineEdit *m_newTitle;
    AutoTextEdit *m_newText;
    QPushButton *m_newSave;

    // ---- book ----
    Kit::Card *m_bookCard;
    QLineEdit *m_search;
    QWidget *m_page;
    QLabel *m_date;
    QLineEdit *m_title;
    AutoTextEdit *m_text;
    Kit::ConfirmButton *m_delete;
    QLabel *m_empty;
    QToolButton *m_prev;
    QToolButton *m_next;
    QLabel *m_counter;

    int m_index = 0;
    QString m_shownId;
    QString m_jumpTo;     // open the new entry after adding
    QTimer m_commitTimer;
};

} // namespace compass
