// TasksPage.cpp

#include "TasksPage.h"

#include "core/TaskLogic.h"
#include "ui/widgets/Kit.h"
#include "ui/widgets/TaskRow.h"

#include <QBoxLayout>
#include <QLabel>
#include <QToolButton>

namespace compass {

TasksPage::TasksPage(AppData *app, QWidget *parent)
    : PageBase(app, AppData::Tasks, parent)
{
    m_allCard = new Kit::Card(QStringLiteral("all tasks"), this);
    m_all = new QVBoxLayout;
    m_all->setSpacing(0);
    m_allCard->body()->addLayout(m_all);

    m_snoozedCard = new Kit::Card(QStringLiteral("snoozed"), this);
    m_snoozed = new QVBoxLayout;
    m_snoozed->setSpacing(0);
    m_snoozedCard->body()->addLayout(m_snoozed);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);
    layout->addWidget(m_allCard);
    layout->addWidget(m_snoozedCard);
    layout->addStretch();
}

void TasksPage::rebuild()
{
    const Data &d = app()->data();
    const QDate today = QDate::currentDate();

    // ---- all tasks ----
    Kit::clearLayout(m_all);
    const QList<const Task *> open = TaskLogic::openTasks(d, today);
    const QList<const Task *> done = TaskLogic::doneTasks(d);
    if (open.isEmpty() && done.isEmpty())
        m_all->addWidget(Kit::emptyState(QStringLiteral("nothing here yet, add your first task"), m_allCard));
    for (const Task *t : open) {
        auto *row = new TaskRow(*t, TaskRow::Style::Detailed, t->id == d.mainTaskId, m_allCard);
        row->connectTo(app());
        m_all->addWidget(row);
    }
    if (!done.isEmpty()) {
        auto *label = new QLabel(QStringLiteral("done"), m_allCard);
        label->setObjectName(QStringLiteral("DoneLabel"));
        label->setFont(Kit::capsFont(10, QFont::Normal, 0.8));
        label->setContentsMargins(4, 14, 0, 2);
        m_all->addWidget(label);
        for (const Task *t : done) {
            auto *row = new TaskRow(*t, TaskRow::Style::Detailed, false, m_allCard);
            row->connectTo(app());
            m_all->addWidget(row);
        }
    }

    // ---- snoozed: the card is shown only if there are any ----
    Kit::clearLayout(m_snoozed);
    const QList<const Task *> snoozed = TaskLogic::snoozedTasks(d, today);
    m_snoozedCard->setVisible(!snoozed.isEmpty());
    for (const Task *t : snoozed) {
        auto *row = new QWidget(m_snoozedCard);
        auto *text = new QLabel(t->text, row);
        text->setObjectName(QStringLiteral("SmallText"));
        text->setWordWrap(true);
        auto *restore = Kit::linkButton(QStringLiteral("restore now"), row);
        restore->setAccessibleName(QStringLiteral("restore now"));
        const QString id = t->id;
        connect(restore, &QToolButton::clicked, this, [this, id] {
            app()->modify(AppData::Tasks, [&](Data &data) { TaskLogic::restore(data, id); });
        });
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(4, 6, 4, 6);
        h->setSpacing(10);
        h->addWidget(text, 1);
        h->addWidget(restore);
        m_snoozed->addWidget(row);
    }
}

} // namespace compass
