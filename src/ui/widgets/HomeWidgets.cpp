// HomeWidgets.cpp

#include "HomeWidgets.h"

#include "Chips.h"
#include "MonthGrid.h"
#include "core/AppData.h"
#include "core/HomeLogic.h"
#include "core/SectionLogic.h"
#include "core/TaskLogic.h"

#include <QBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QToolButton>

namespace compass {

namespace {

// A "text … ✕" row for lists inside cards.
QWidget *row(QWidget *parent, QWidget *left, QWidget *text, QToolButton *remove)
{
    auto *r = new QWidget(parent);
    r->setObjectName(QStringLiteral("RowLine"));
    r->setAttribute(Qt::WA_StyledBackground);
    auto *h = new QHBoxLayout(r);
    h->setContentsMargins(4, 7, 0, 7);
    h->setSpacing(10);
    if (left) {
        left->setParent(r);
        h->addWidget(left);
    }
    text->setParent(r);
    h->addWidget(text, 1);
    if (remove) {
        remove->setParent(r);
        h->addWidget(remove);
    }
    return r;
}

QLabel *timeLabel(const QTime &t)
{
    auto *l = new QLabel(t.isValid() ? t.toString(QStringLiteral("HH:mm")) : QStringLiteral("—"));
    l->setObjectName(QStringLiteral("ScheduleTime"));
    l->setFixedWidth(44);
    return l;
}

QLabel *textLabel(const QString &text)
{
    auto *l = new QLabel(text);
    l->setObjectName(QStringLiteral("TaskText"));
    l->setWordWrap(true);
    return l;
}

} // namespace

// ======================= HomeCard =======================

HomeCard::HomeCard(const QString &title, AppData *app, QWidget *parent)
    : Kit::Card(title, parent)
    , m_app(app)
{
}

// ======================= ScheduleCard =======================

ScheduleCard::ScheduleCard(AppData *app, QWidget *parent)
    : HomeCard(QStringLiteral("schedule"), app, parent)
{
    auto *toggle = Kit::linkButton(QStringLiteral("edit"), this);
    toggle->setAccessibleName(QStringLiteral("edit schedule"));
    titleRow()->addWidget(toggle);

    m_today = new QVBoxLayout;
    m_today->setSpacing(0);
    body()->addLayout(m_today);

    // ---- week editor (hidden until "edit" is clicked) ----
    m_editor = new QWidget(this);
    m_editor->hide();
    m_days = new ChipRow(m_editor);
    m_days->setCompact(true);
    static constexpr const char *names[] = {"mo", "tu", "we", "th", "fr", "sa", "su"};
    for (int d = 1; d <= 7; ++d)
        m_days->addChip(QString::number(d), QLatin1String(names[d - 1]));
    m_days->setSelected(QString::number(QDate::currentDate().dayOfWeek()));
    connect(m_days, &ChipRow::selectionChanged, this, &ScheduleCard::fillEditorList);

    m_time = Kit::lineEdit(QStringLiteral("hh:mm"), m_editor);
    m_time->setObjectName(QStringLiteral("ScheduleTimeEdit"));
    m_time->setFixedWidth(76);
    m_time->setMaxLength(5);
    connect(m_time, &QLineEdit::textEdited, this, [this](const QString &typed) {
        const QString fixed = TaskLogic::autoColon(typed);
        if (fixed != typed)
            m_time->setText(fixed);
        m_time->setProperty("invalid", false);
        Kit::repolish(m_time);
    });
    m_title = Kit::lineEdit(QStringLiteral("what…"), m_editor);
    m_title->setObjectName(QStringLiteral("ScheduleTitleEdit"));
    auto *add = Kit::addButton(m_editor);
    connect(m_title, &QLineEdit::returnPressed, this, &ScheduleCard::addItem);
    connect(m_time, &QLineEdit::returnPressed, this, &ScheduleCard::addItem);
    connect(add, &QPushButton::clicked, this, &ScheduleCard::addItem);

    auto *inputs = new QHBoxLayout;
    inputs->setSpacing(8);
    inputs->addWidget(m_time);
    inputs->addWidget(m_title, 1);
    inputs->addWidget(add);
    m_dayList = new QVBoxLayout;
    m_dayList->setSpacing(0);

    auto *e = new QVBoxLayout(m_editor);
    e->setContentsMargins(0, 14, 0, 0);
    e->setSpacing(10);
    e->addWidget(Kit::fieldLabel(QStringLiteral("edit the week"), m_editor));
    e->addWidget(m_days);
    e->addLayout(inputs);
    e->addLayout(m_dayList);
    body()->addWidget(m_editor);

    connect(toggle, &QToolButton::clicked, this, [this, toggle] {
        const bool open = !m_editor->isVisible();
        m_editor->setVisible(open);
        toggle->setText(open ? QStringLiteral("done") : QStringLiteral("edit"));
        if (open)
            fillEditorList();
    });
}

bool ScheduleCard::isEditing() const
{
    return m_editor->isVisibleTo(this);
}

void ScheduleCard::refresh()
{
    const Data &d = app()->data();
    const QDate today = QDate::currentDate();
    setTitle(QStringLiteral("schedule · ") + QLocale(QLocale::English).dayName(today.dayOfWeek(), QLocale::LongFormat));
    Kit::clearLayout(m_today);
    const QList<const ScheduleItem *> items = HomeLogic::scheduleFor(d, today.dayOfWeek());
    if (items.isEmpty())
        m_today->addWidget(Kit::emptyState(QStringLiteral("nothing scheduled today"), this));
    for (const ScheduleItem *i : items)
        m_today->addWidget(row(this, timeLabel(i->time), textLabel(i->title), nullptr));
    if (isEditing())
        fillEditorList();
}

void ScheduleCard::fillEditorList()
{
    Kit::clearLayout(m_dayList);
    const int day = m_days->selected().toInt();
    for (const ScheduleItem *i : HomeLogic::scheduleFor(app()->data(), day)) {
        auto *remove = Kit::actionButton(QStringLiteral("✕"), QStringLiteral("remove"));
        const QString id = i->id;
        connect(remove, &QToolButton::clicked, this, [this, id] {
            app()->modify(AppData::Home, [&](Data &d) { HomeLogic::removeScheduleItem(d, id); });
        });
        m_dayList->addWidget(row(m_editor, timeLabel(i->time), textLabel(i->title), remove));
    }
}

void ScheduleCard::addItem()
{
    const QString title = m_title->text();
    const int day = m_days->selected().toInt();
    if (title.trimmed().isEmpty() || day == 0)
        return;
    QTime time;
    if (!m_time->text().trimmed().isEmpty()) {
        const std::optional<QTime> parsed = TaskLogic::parseTime(m_time->text());
        if (!parsed) {
            m_time->setProperty("invalid", true);   // invalid time: highlight and don't add
            Kit::repolish(m_time);
            return;
        }
        time = *parsed;
    }
    app()->modify(AppData::Home, [&](Data &d) { HomeLogic::addScheduleItem(d, day, time, title); });
    m_title->clear();
    m_time->clear();
    m_time->setFocus();   // the next item of the same day starts with the time
}

// ======================= ChecklistCard =======================

ChecklistCard::ChecklistCard(AppData *app, QWidget *parent)
    : HomeCard(QStringLiteral("daily checklist"), app, parent)
{
    m_list = new QVBoxLayout;
    m_list->setSpacing(0);
    body()->addLayout(m_list);
    body()->addSpacing(10);

    m_input = Kit::lineEdit(QStringLiteral("add something to do every day…"), this);
    m_input->setObjectName(QStringLiteral("ChecklistInput"));
    auto *add = Kit::addButton(this);
    connect(m_input, &QLineEdit::returnPressed, this, &ChecklistCard::addItem);
    connect(add, &QPushButton::clicked, this, &ChecklistCard::addItem);
    auto *inputRow = new QHBoxLayout;
    inputRow->setSpacing(8);
    inputRow->addWidget(m_input, 1);
    inputRow->addWidget(add);
    body()->addLayout(inputRow);
}

void ChecklistCard::refresh()
{
    const Data &d = app()->data();
    const QDate today = QDate::currentDate();
    Kit::clearLayout(m_list);
    const int done = HomeLogic::doneCount(d, today);
    setTitle(d.checklist.isEmpty() ? QStringLiteral("daily checklist")
                                   : QStringLiteral("daily checklist · %1/%2").arg(done).arg(d.checklist.size()));
    if (d.checklist.isEmpty())
        m_list->addWidget(Kit::emptyState(QStringLiteral("things to do every day: they reset each morning"), this));
    for (const ChecklistItem &item : d.checklist) {
        const QString id = item.id;
        auto *check = new Kit::CheckButton;
        check->setChecked(HomeLogic::isDone(item, today));
        connect(check, &QAbstractButton::clicked, this, [this, id] {
            app()->modify(AppData::Home,
                          [&](Data &data) { HomeLogic::toggleChecklistItem(data, id, QDate::currentDate()); });
        });
        auto *text = textLabel(item.title);
        text->setProperty("done", check->isChecked());
        auto *remove = Kit::actionButton(QStringLiteral("✕"), QStringLiteral("remove"));
        connect(remove, &QToolButton::clicked, this, [this, id] {
            app()->modify(AppData::Home, [&](Data &data) { HomeLogic::removeChecklistItem(data, id); });
        });
        m_list->addWidget(row(this, check, text, remove));
    }
}

void ChecklistCard::addItem()
{
    const QString text = m_input->text();
    if (text.trimmed().isEmpty())
        return;
    app()->modify(AppData::Home, [&](Data &d) { HomeLogic::addChecklistItem(d, text); });
    m_input->clear();
}

// ======================= MiniCalendarCard =======================

MiniCalendarCard::MiniCalendarCard(AppData *app, QWidget *parent)
    : HomeCard(QStringLiteral("calendar"), app, parent)
{
    m_grid = new MonthGrid(true, this);
    m_grid->setSelected(QDate::currentDate());
    body()->addWidget(m_grid);
    connect(m_grid, &MonthGrid::dayClicked, this, &MiniCalendarCard::dayOpened);
    connect(m_grid, &MonthGrid::monthChanged, this, &MiniCalendarCard::refresh);
}

void MiniCalendarCard::refresh()
{
    const QDate m = m_grid->month();
    m_grid->setSelected(QDate::currentDate());   // a new day moves the highlight
    m_grid->setMonth(m);                          // but don't reset the month the person flipped to
    m_grid->setDots(TaskLogic::datesWithOpenTasks(app()->data(), m.year(), m.month()));
}

// ======================= SectionCard =======================

SectionCard::SectionCard(AppData *app, const QString &sectionId, QWidget *parent)
    : HomeCard(QString(), app, parent)
    , m_id(sectionId)
{
    auto *open = Kit::linkButton(QStringLiteral("open"), this);
    open->setAccessibleName(QStringLiteral("open section"));
    connect(open, &QToolButton::clicked, this, [this] { emit openRequested(m_id); });
    titleRow()->addWidget(open);

    const CustomSection *s = SectionLogic::find(app->data(), sectionId);
    if (s && s->kind == CustomSection::Kind::Calendar) {
        m_grid = new MonthGrid(true, this);
        m_grid->setSelected(QDate::currentDate());
        m_stat = new QLabel(this);
        m_stat->setObjectName(QStringLiteral("SmallInfo"));
        m_stat->setAlignment(Qt::AlignHCenter);   // under the small centred calendar
        body()->addWidget(m_grid);
        body()->addSpacing(6);
        body()->addWidget(m_stat);
        connect(m_grid, &MonthGrid::dayClicked, this, [this](const QDate &date) {
            this->app()->modify(AppData::Sections, [&](Data &d) { SectionLogic::toggleMark(d, m_id, date); });
        });
        connect(m_grid, &MonthGrid::monthChanged, this, &SectionCard::refresh);
    } else {
        m_entries = new QVBoxLayout;
        m_entries->setSpacing(0);
        body()->addLayout(m_entries);
    }
}

void SectionCard::refresh()
{
    const CustomSection *s = SectionLogic::find(app()->data(), m_id);
    if (!s)
        return;   // the section is gone; the home page will drop the card on rebuild
    setTitle(s->name);

    if (m_grid) {
        const QDate m = m_grid->month();
        m_grid->setMarks(s->marks, s->color);
        m_stat->setText(QStringLiteral("marked this month: %1").arg(SectionLogic::marksInMonth(*s, m.year(), m.month())));
        return;
    }

    Kit::clearLayout(m_entries);
    setBadge(int(s->entries.size()));
    if (s->entries.isEmpty()) {
        m_entries->addWidget(Kit::emptyState(QStringLiteral("nothing here yet"), this));
        return;
    }
    // The last three entries, one line each: "field: value · field: value".
    for (qsizetype i = 0; i < qMin<qsizetype>(3, s->entries.size()); ++i) {
        QStringList parts;
        for (const Field &f : s->fields) {
            const QString v = SectionLogic::displayValue(f, s->entries[i].values.value(f.id));
            if (!v.isEmpty())
                parts << f.label + QStringLiteral(": ") + v;
        }
        m_entries->addWidget(row(this, nullptr, textLabel(parts.join(QStringLiteral(" · "))), nullptr));
    }
}

} // namespace compass
