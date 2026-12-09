// HomePage.cpp

#include "HomePage.h"

#include "core/MoodStats.h"
#include "core/TaskLogic.h"
#include "ui/widgets/Kit.h"
#include "ui/widgets/MoodWidgets.h"
#include "ui/widgets/TaskRow.h"

#include <QBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>

namespace compass {

HomePage::HomePage(AppData *app, QWidget *parent)
    : PageBase(app, AppData::Tasks | AppData::Checkins, parent)
{
    // ---- task of the day ----
    m_mainCard = new Kit::Card(QStringLiteral("task of the day"), this);
    auto *box = new QFrame(m_mainCard);
    box->setObjectName(QStringLiteral("MainTaskBox"));
    m_mainText = new QLabel(box);
    m_mainText->setObjectName(QStringLiteral("MainTaskText"));
    m_mainText->setWordWrap(true);
    auto *unpin = Kit::linkButton(QStringLiteral("unpin"), box);
    unpin->setAccessibleName(QStringLiteral("unpin"));
    connect(unpin, &QToolButton::clicked, this, [this] {
        this->app()->modify(AppData::Tasks, [](Data &d) { d.mainTaskId.clear(); });
    });
    auto *boxLayout = new QHBoxLayout(box);
    boxLayout->setContentsMargins(12, 12, 12, 12);
    boxLayout->setSpacing(10);
    boxLayout->addWidget(m_mainText, 1);
    boxLayout->addWidget(unpin);
    m_mainCard->body()->addWidget(box);

    // ---- mood: form and today's check-ins ----
    m_checkin = new CheckinCard(app, this);
    m_todayCard = new Kit::Card(QStringLiteral("checked in today"), this);
    m_todayList = new QVBoxLayout;
    m_todayList->setSpacing(0);
    m_todayCard->body()->addLayout(m_todayList);

    // ---- task list ----
    m_tasksCard = new Kit::Card(QStringLiteral("tasks"), this);
    m_input = Kit::lineEdit(QStringLiteral("add a task…"), m_tasksCard);
    auto *add = Kit::addButton(m_tasksCard);
    connect(m_input, &QLineEdit::returnPressed, this, &HomePage::addTask);
    connect(add, &QPushButton::clicked, this, &HomePage::addTask);
    auto *inputRow = new QHBoxLayout;
    inputRow->setSpacing(8);
    inputRow->addWidget(m_input, 1);
    inputRow->addWidget(add);
    m_tasksCard->body()->addLayout(inputRow);
    m_tasksCard->body()->addSpacing(10);
    m_list = new QVBoxLayout;
    m_list->setSpacing(0);
    m_tasksCard->body()->addLayout(m_list);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);
    layout->addWidget(m_mainCard);
    layout->addWidget(m_checkin);
    layout->addWidget(m_todayCard);
    layout->addWidget(m_tasksCard);
    layout->addStretch();
}

void HomePage::addTask()
{
    const QString text = m_input->text();
    if (text.trimmed().isEmpty())
        return;
    app()->modify(AppData::Tasks, [&](Data &d) { TaskLogic::add(d, text, QDateTime::currentDateTime()); });
    m_input->clear();
}

void HomePage::rebuild()
{
    const Data &d = app()->data();
    const QDate today = QDate::currentDate();

    // Task of the day: show the card only if there is one.
    const Task *main = d.mainTaskId.isEmpty() ? nullptr : TaskLogic::find(d, d.mainTaskId);
    m_mainCard->setVisible(main && !main->done);
    if (main)
        m_mainText->setText(main->text);

    // Today's check-ins (the card is shown only if there are any).
    m_checkin->refresh();
    Kit::clearLayout(m_todayList);
    const QList<const Checkin *> todayCheckins = MoodStats::onDay(d, today);
    m_todayCard->setVisible(!todayCheckins.isEmpty());
    for (const Checkin *c : todayCheckins)
        m_todayList->addWidget(checkinLabel(*c, m_todayCard));

    Kit::clearLayout(m_list);
    const QList<const Task *> open = TaskLogic::openTasks(d, today);
    const QList<const Task *> done = TaskLogic::doneTasks(d);
    m_tasksCard->setBadge(int(open.size()));

    if (open.isEmpty() && done.isEmpty()) {
        m_list->addWidget(Kit::emptyState(QStringLiteral("nothing here yet, add your first task"), m_tasksCard));
        return;
    }
    for (const Task *t : open) {
        auto *row = new TaskRow(*t, TaskRow::Style::Compact, t->id == d.mainTaskId, m_tasksCard);
        row->connectTo(app());
        m_list->addWidget(row);
    }
    if (!done.isEmpty()) {
        // Done tasks go in a separate group below a line, labelled DONE.
        auto *group = new QFrame(m_tasksCard);
        group->setObjectName(QStringLiteral("DoneGroup"));
        auto *g = new QVBoxLayout(group);
        g->setContentsMargins(0, 8, 0, 0);
        g->setSpacing(0);
        auto *label = new QLabel(QStringLiteral("done"), group);
        label->setObjectName(QStringLiteral("DoneLabel"));
        label->setFont(Kit::capsFont(10, QFont::Normal, 0.8));
        label->setContentsMargins(4, 0, 0, 4);
        g->addWidget(label);
        for (const Task *t : done) {
            auto *row = new TaskRow(*t, TaskRow::Style::Compact, false, group);
            row->connectTo(app());
            g->addWidget(row);
        }
        m_list->addSpacing(8);
        m_list->addWidget(group);
    }
}

} // namespace compass
