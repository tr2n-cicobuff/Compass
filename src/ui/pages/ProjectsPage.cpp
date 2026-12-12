// ProjectsPage.cpp

#include "ProjectsPage.h"

#include "core/NotesLogic.h"
#include "ui/widgets/Kit.h"

#include <QBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>

namespace compass {

ProjectsPage::ProjectsPage(AppData *app, QWidget *parent)
    : PageBase(app, AppData::Projects, parent)
{
    m_card = new Kit::Card(QStringLiteral("projects"), this);
    m_list = new QVBoxLayout;
    m_list->setSpacing(0);

    m_input = Kit::lineEdit(QStringLiteral("new project name…"), m_card);
    auto *add = Kit::addButton(m_card);
    connect(add, &QPushButton::clicked, this, &ProjectsPage::addProject);
    connect(m_input, &QLineEdit::returnPressed, this, &ProjectsPage::addProject);
    auto *addRow = new QHBoxLayout;
    addRow->setSpacing(8);
    addRow->addWidget(m_input, 1);
    addRow->addWidget(add);

    m_card->body()->addLayout(m_list);
    m_card->body()->addSpacing(12);
    m_card->body()->addLayout(addRow);

    m_commitTimer.setSingleShot(true);
    m_commitTimer.setInterval(1000);
    connect(&m_commitTimer, &QTimer::timeout, this, &ProjectsPage::commitNotes);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_card);
    layout->addStretch();
}

void ProjectsPage::rebuild()
{
    Kit::clearLayout(m_list);
    m_notes.clear();
    const QList<Project> &projects = app()->data().projects;
    m_card->setBadge(int(projects.size()));
    if (projects.isEmpty())
        m_list->addWidget(Kit::emptyState(QStringLiteral("no projects yet, add one below"), m_card));

    for (const Project &p : projects) {
        auto *row = new QWidget(m_card);
        row->setObjectName(QStringLiteral("RowLine"));
        row->setAttribute(Qt::WA_StyledBackground);
        auto *name = new QLabel(p.name, row);
        name->setObjectName(QStringLiteral("ProjectName"));
        name->setWordWrap(true);
        auto *remove = Kit::linkButton(QStringLiteral("delete"), row);
        remove->setAccessibleName(QStringLiteral("delete project"));
        const QString id = p.id;
        connect(remove, &QToolButton::clicked, this, [this, id] {
            commitNotes();
            app()->modify(AppData::Projects, [&](Data &d) { NotesLogic::removeProject(d, id); });
        });

        auto *note = new QLineEdit(p.note, row);
        note->setObjectName(QStringLiteral("CommentEdit"));
        note->setPlaceholderText(QStringLiteral("where you left off…"));
        note->setProperty("projectId", p.id);
        connect(note, &QLineEdit::textEdited, &m_commitTimer, qOverload<>(&QTimer::start));
        connect(note, &QLineEdit::editingFinished, this, &ProjectsPage::commitNotes);
        m_notes.append(note);

        auto *head = new QHBoxLayout;
        head->addWidget(name, 1);
        head->addWidget(remove);
        auto *v = new QVBoxLayout(row);
        v->setContentsMargins(4, 10, 4, 12);
        v->setSpacing(6);
        v->addLayout(head);
        v->addWidget(note);
        m_list->addWidget(row);
    }
}

void ProjectsPage::commitNotes()
{
    m_commitTimer.stop();
    // First collect what really changed, to avoid touching data needlessly.
    QList<std::pair<QString, QString>> changed;
    for (const QLineEdit *note : std::as_const(m_notes)) {
        const QString id = note->property("projectId").toString();
        for (const Project &p : app()->data().projects) {
            if (p.id == id && p.note != note->text().trimmed())
                changed.append({id, note->text()});
        }
    }
    if (changed.isEmpty())
        return;
    modifyHere(AppData::Projects, [&](Data &d) {
        for (const auto &[id, text] : changed)
            NotesLogic::setProjectNote(d, id, text);
    });
}

void ProjectsPage::addProject()
{
    const QString name = m_input->text();
    if (name.trimmed().isEmpty())
        return;
    commitNotes();   // rows are about to be recreated; an unfinished note must not be lost
    app()->modify(AppData::Projects, [&](Data &d) { NotesLogic::addProject(d, name); });
    m_input->clear();
}

void ProjectsPage::hideEvent(QHideEvent *event)
{
    commitNotes();
    PageBase::hideEvent(event);
}

} // namespace compass
