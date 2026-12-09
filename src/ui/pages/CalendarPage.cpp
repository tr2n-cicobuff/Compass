// CalendarPage.cpp

#include "CalendarPage.h"

#include "core/TaskLogic.h"
#include "ui/widgets/Kit.h"
#include "ui/widgets/MonthGrid.h"
#include "ui/widgets/TaskRow.h"

#include <QBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>

namespace compass {

CalendarPage::CalendarPage(AppData *app, QWidget *parent)
    : PageBase(app, AppData::Tasks, parent)
    , m_selected(QDate::currentDate())
{
    // ---- month ----
    auto *monthCard = new Kit::Card(QString(), this);
    monthCard->body()->addWidget(Kit::hint(
        QStringLiteral("click a day to see or add tasks for that date. days with tasks have a dot underneath."),
        monthCard));
    monthCard->body()->addSpacing(12);
    m_grid = new MonthGrid(false, monthCard);
    monthCard->body()->addWidget(m_grid);
    connect(m_grid, &MonthGrid::dayClicked, this, &CalendarPage::selectDate);
    connect(m_grid, &MonthGrid::monthChanged, this, [this] {
        // Month changed: dots are needed for the new month.
        m_grid->setDots(TaskLogic::datesWithOpenTasks(this->app()->data(), m_grid->month().year(), m_grid->month().month()));
    });

    // ---- selected day ----
    m_dayCard = new Kit::Card(QStringLiteral("today"), this);
    m_input = Kit::lineEdit(QStringLiteral("add a task for this day…"), m_dayCard);
    auto *add = Kit::addButton(m_dayCard);
    connect(m_input, &QLineEdit::returnPressed, this, &CalendarPage::addTask);
    connect(add, &QPushButton::clicked, this, &CalendarPage::addTask);
    auto *inputRow = new QHBoxLayout;
    inputRow->setSpacing(8);
    inputRow->addWidget(m_input, 1);
    inputRow->addWidget(add);
    m_dayCard->body()->addLayout(inputRow);
    m_dayCard->body()->addSpacing(10);
    m_list = new QVBoxLayout;
    m_list->setSpacing(0);
    m_dayCard->body()->addLayout(m_list);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);
    layout->addWidget(monthCard);
    layout->addWidget(m_dayCard);
    layout->addStretch();
}

void CalendarPage::showEvent(QShowEvent *event)
{
    // Section opened: back to today and the current month.
    m_selected = QDate::currentDate();
    m_grid->setMonth(m_selected);
    markDirty();
    PageBase::showEvent(event);
}

void CalendarPage::selectDate(const QDate &date)
{
    m_selected = date;
    m_grid->setMonth(date);
    refresh();
}

void CalendarPage::addTask()
{
    const QString text = m_input->text();
    if (text.trimmed().isEmpty())
        return;
    const QDate day = m_selected;
    app()->modify(AppData::Tasks, [&](Data &d) { TaskLogic::add(d, text, QDateTime::currentDateTime(), day); });
    m_input->clear();
}

void CalendarPage::rebuild()
{
    static const QLocale english(QLocale::English, QLocale::UnitedKingdom);
    const Data &d = app()->data();

    m_grid->setSelected(m_selected);
    m_grid->setDots(TaskLogic::datesWithOpenTasks(d, m_grid->month().year(), m_grid->month().month()));

    m_dayCard->setTitle(m_selected == QDate::currentDate() ? QStringLiteral("today")
                                                           : english.toString(m_selected, QStringLiteral("dddd d MMMM")));

    Kit::clearLayout(m_list);
    const QList<const Task *> tasks = TaskLogic::tasksOn(d, m_selected);
    if (tasks.isEmpty())
        m_list->addWidget(Kit::emptyState(QStringLiteral("nothing for this day yet"), m_dayCard));
    for (const Task *t : tasks) {
        auto *row = new TaskRow(*t, TaskRow::Style::Day, false, m_dayCard);
        row->connectTo(app());
        m_list->addWidget(row);
    }
}

} // namespace compass
