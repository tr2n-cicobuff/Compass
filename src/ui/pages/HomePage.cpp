// HomePage.cpp

#include "HomePage.h"

#include "core/HomeLogic.h"
#include "core/MoodStats.h"
#include "core/TaskLogic.h"
#include "ui/widgets/HomeWidgets.h"
#include "ui/widgets/Kit.h"
#include "ui/widgets/MoodWidgets.h"
#include "ui/widgets/TaskRow.h"

#include <QBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>

namespace compass {

namespace H = HomeLogic;

namespace {

QString keyOf(const HomeWidget &w)
{
    return w.type + QLatin1Char('/') + w.param;
}

} // namespace

HomePage::HomePage(AppData *app, QWidget *parent)
    : PageBase(app, AppData::Tasks | AppData::Checkins | AppData::Home | AppData::Sections, parent)
{
    // Two columns side by side. In one-column mode the right one is empty with stretch 0,
    // and the left one takes the full width.
    m_left = new QVBoxLayout;
    m_left->setSpacing(16);
    m_right = new QVBoxLayout;
    m_right->setSpacing(16);
    m_columns = new QHBoxLayout;
    m_columns->setSpacing(16);
    m_columns->addLayout(m_left, 1);
    m_columns->addLayout(m_right, 0);
    auto *columns = m_columns;

    m_emptyHint = Kit::emptyState(QStringLiteral("the home page is empty, add widgets below"), this);

    auto *customize = Kit::linkButton(QStringLiteral("customize home"), this);
    customize->setAccessibleName(QStringLiteral("customize home"));
    connect(customize, &QToolButton::clicked, this, &HomePage::editRequested);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    layout->addWidget(m_emptyHint);
    layout->addLayout(columns);
    layout->addWidget(customize, 0, Qt::AlignHCenter);
    layout->addStretch();
}

QWidget *HomePage::widgetFor(const QString &type, const QString &param) const
{
    return m_widgets.value(type + QLatin1Char('/') + param);
}

QWidget *HomePage::create(const HomeWidget &w)
{
    if (w.type == QLatin1String(H::kTaskOfDay)) {
        m_mainCard = new Kit::Card(QStringLiteral("task of the day"), this);
        auto *box = new QFrame(m_mainCard);
        box->setObjectName(QStringLiteral("MainTaskBox"));
        m_mainText = new QLabel(box);
        m_mainText->setObjectName(QStringLiteral("MainTaskText"));
        m_mainText->setWordWrap(true);
        auto *unpin = Kit::linkButton(QStringLiteral("unpin"), box);
        unpin->setAccessibleName(QStringLiteral("unpin"));
        connect(unpin, &QToolButton::clicked, this, [this] {
            app()->modify(AppData::Tasks, [](Data &d) { d.mainTaskId.clear(); });
        });
        auto *boxLayout = new QHBoxLayout(box);
        boxLayout->setContentsMargins(12, 12, 12, 12);
        boxLayout->setSpacing(10);
        boxLayout->addWidget(m_mainText, 1);
        boxLayout->addWidget(unpin);
        m_mainCard->body()->addWidget(box);
        return m_mainCard;
    }

    if (w.type == QLatin1String(H::kCheckin)) {
        // The check-in is two cards: the "how are you" form and today's check-ins.
        auto *wrap = new QWidget(this);
        m_checkin = new CheckinCard(app(), wrap);
        m_todayCard = new Kit::Card(QStringLiteral("checked in today"), wrap);
        m_todayList = new QVBoxLayout;
        m_todayList->setSpacing(0);
        m_todayCard->body()->addLayout(m_todayList);
        auto *v = new QVBoxLayout(wrap);
        v->setContentsMargins(0, 0, 0, 0);
        v->setSpacing(16);
        v->addWidget(m_checkin);
        v->addWidget(m_todayCard);
        return wrap;
    }

    if (w.type == QLatin1String(H::kTasks)) {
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
        return m_tasksCard;
    }

    if (w.type == QLatin1String(H::kSchedule))
        return new ScheduleCard(app(), this);
    if (w.type == QLatin1String(H::kChecklist))
        return new ChecklistCard(app(), this);
    if (w.type == QLatin1String(H::kMiniCalendar)) {
        auto *card = new MiniCalendarCard(app(), this);
        connect(card, &MiniCalendarCard::dayOpened, this, &HomePage::calendarRequested);
        return card;
    }
    if (w.type == QLatin1String(H::kSection)) {
        auto *card = new SectionCard(app(), w.param, this);
        connect(card, &SectionCard::openRequested, this, &HomePage::sectionRequested);
        return card;
    }
    return nullptr;
}

void HomePage::rebuild()
{
    const QList<HomeWidget> layout = H::layout(app()->data());

    // 1. Remove cards that are no longer on the home page.
    QSet<QString> wanted;
    for (const HomeWidget &w : layout)
        wanted.insert(keyOf(w));
    for (auto it = m_widgets.begin(); it != m_widgets.end();) {
        if (wanted.contains(it.key())) {
            ++it;
            continue;
        }
        QWidget *gone = it.value();
        if (gone == m_mainCard)
            m_mainCard = nullptr, m_mainText = nullptr;
        else if (m_checkin && gone->isAncestorOf(m_checkin))
            m_checkin = nullptr, m_todayCard = nullptr, m_todayList = nullptr;
        else if (gone == m_tasksCard)
            m_tasksCard = nullptr, m_input = nullptr, m_list = nullptr;
        gone->hide();
        gone->deleteLater();   // a button inside the card may have caused this change
        it = m_widgets.erase(it);
    }

    // 2. Create the missing cards and place them in columns.
    for (const HomeWidget &w : layout) {
        if (!m_widgets.contains(keyOf(w))) {
            if (QWidget *card = create(w))
                m_widgets.insert(keyOf(w), card);
        }
    }
    placeCards();
    m_emptyHint->setVisible(layout.isEmpty());

    // 3. Refresh the content.
    refreshTaskOfDay();
    refreshCheckin();
    refreshTasks();
    for (QWidget *w : std::as_const(m_widgets)) {
        if (auto *card = qobject_cast<HomeCard *>(w))
            card->refresh();
    }
}

bool HomePage::usesBothColumns() const
{
    bool left = false, right = false;
    for (const HomeWidget &w : H::layout(app()->data())) {
        if (!m_widgets.contains(keyOf(w)))
            continue;
        (w.column == 1 ? right : left) = true;
    }
    return left && right;
}

void HomePage::placeCards()
{
    const bool both = usesBothColumns();
    m_twoColumns = both && width() >= kTwoColumnsFrom;
    // takeAt only removes items from the layout; the cards themselves stay alive.
    for (QVBoxLayout *column : {m_left, m_right}) {
        while (column->count() > 0)
            delete column->takeAt(0);
    }
    for (const HomeWidget &w : H::layout(app()->data())) {
        QWidget *card = m_widgets.value(keyOf(w));
        if (!card)
            continue;
        (m_twoColumns && w.column == 1 ? m_right : m_left)->addWidget(card);
        card->show();
    }
    // Columns stick to the top: a short column doesn't stretch its cards.
    m_left->addStretch();
    if (m_twoColumns)
        m_right->addStretch();
    m_columns->setStretch(1, m_twoColumns ? 1 : 0);
    if (both != m_usedBoth) {
        m_usedBoth = both;
        emit columnsChanged();
    }
    refreshTaskOfDay();   // show() above also showed an empty "task of the day"; hide it again if there is none
}

void HomePage::resizeEvent(QResizeEvent *event)
{
    PageBase::resizeEvent(event);
    if ((m_usedBoth && width() >= kTwoColumnsFrom) != m_twoColumns)
        placeCards();
}

void HomePage::refreshTaskOfDay()
{
    if (!m_mainCard)
        return;
    const Data &d = app()->data();
    const Task *main = d.mainTaskId.isEmpty() ? nullptr : TaskLogic::find(d, d.mainTaskId);
    // Without a task of the day the card is hidden but keeps its place in the layout.
    m_mainCard->setVisible(main && !main->done);
    if (main)
        m_mainText->setText(main->text);
}

void HomePage::refreshCheckin()
{
    if (!m_checkin)
        return;
    m_checkin->refresh();
    Kit::clearLayout(m_todayList);
    const QList<const Checkin *> today = MoodStats::onDay(app()->data(), QDate::currentDate());
    m_todayCard->setVisible(!today.isEmpty());
    for (const Checkin *c : today)
        m_todayList->addWidget(checkinLabel(*c, m_todayCard));
}

void HomePage::addTask()
{
    const QString text = m_input->text();
    if (text.trimmed().isEmpty())
        return;
    app()->modify(AppData::Tasks, [&](Data &d) { TaskLogic::add(d, text, QDateTime::currentDateTime()); });
    m_input->clear();
}

void HomePage::refreshTasks()
{
    if (!m_tasksCard)
        return;
    const Data &d = app()->data();
    Kit::clearLayout(m_list);
    const QList<const Task *> open = TaskLogic::openTasks(d, QDate::currentDate());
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
