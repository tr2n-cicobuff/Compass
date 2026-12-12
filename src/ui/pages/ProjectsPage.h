// ProjectsPage.h — the projects section: a project list with a "where you left off" note.
//
// The note is saved in place (without rebuilding the page), like journal text:
// on leaving the field or after a second of no typing.

#pragma once

#include "PageBase.h"

class QLineEdit;
class QVBoxLayout;

namespace compass {

namespace Kit {
class Card;
}

class ProjectsPage : public PageBase
{
    Q_OBJECT

public:
    explicit ProjectsPage(AppData *app, QWidget *parent = nullptr);

protected:
    void rebuild() override;
    void hideEvent(QHideEvent *event) override;

private:
    void addProject();
    void commitNotes();   // save all changed notes

    Kit::Card *m_card;
    QVBoxLayout *m_list;
    QLineEdit *m_input;
    QList<QLineEdit *> m_notes;   // note fields of the current rows; the project id is in property("projectId")
    QTimer m_commitTimer;
};

} // namespace compass
