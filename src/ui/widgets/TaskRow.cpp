// TaskRow.cpp

#include "TaskRow.h"

#include "DatePickerPopup.h"
#include "Kit.h"
#include "core/AppData.h"
#include "core/TaskLogic.h"
#include "ui/Theme.h"

#include <QBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QToolButton>

namespace compass {

namespace {

// Dates in the UI are English regardless of the Windows language.
const QLocale &english()
{
    static const QLocale l(QLocale::English, QLocale::UnitedKingdom);
    return l;
}

} // namespace

TaskRow::TaskRow(const Task &task, Style style, bool pinned, QWidget *parent)
    : QWidget(parent)
    , m_id(task.id)
    , m_note(task.note)
    , m_time(task.dueTime)
    , m_date(task.dueDate)
{
    // Detailed and day rows have a line below them (#RowLine style).
    if (style != Style::Compact) {
        setObjectName(QStringLiteral("RowLine"));
        setAttribute(Qt::WA_StyledBackground);
    }

    auto *check = new Kit::CheckButton(this);
    check->setChecked(task.done);
    check->setAccessibleName(task.done ? QStringLiteral("undo") : QStringLiteral("done"));
    connect(check, &QAbstractButton::clicked, this, [this] { emit toggleRequested(m_id); });

    auto *text = new QLabel(task.text, this);
    text->setObjectName(QStringLiteral("TaskText"));
    text->setWordWrap(true);
    text->setTextInteractionFlags(Qt::TextSelectableByMouse);
    if (task.done) {
        text->setProperty("done", true);
        QFont f = text->font();
        f.setStrikeOut(true);
        text->setFont(f);
    }

    auto *row = new QHBoxLayout;
    row->setSpacing(style == Style::Day ? 8 : 10);
    row->addWidget(check, 0, style == Style::Detailed ? Qt::AlignTop : Qt::AlignVCenter);

    if (style == Style::Detailed) {
        // Text, the dates line and the comment field are stacked vertically.
        auto *body = new QVBoxLayout;
        body->setSpacing(3);
        body->addWidget(text);
        QString info = QStringLiteral("added ") + english().toString(task.createdAt, QStringLiteral("d MMMM, HH:mm"));
        if (task.dueDate.isValid())
            info += QStringLiteral(" · due ") + english().toString(task.dueDate, QStringLiteral("d MMMM"));
        auto *infoLabel = new QLabel(info, this);
        infoLabel->setObjectName(QStringLiteral("SmallInfo"));
        infoLabel->setWordWrap(true);
        body->addWidget(infoLabel);

        m_comment = new QLineEdit(task.note, this);
        m_comment->setObjectName(QStringLiteral("CommentEdit"));
        m_comment->setPlaceholderText(QStringLiteral("comment…"));
        connect(m_comment, &QLineEdit::editingFinished, this, [this] {
            const QString note = m_comment->text().trimmed();
            if (note != m_note) {
                m_note = note;
                emit noteEdited(m_id, note);
            }
        });
        body->addSpacing(3);
        body->addWidget(m_comment);
        row->addLayout(body, 1);
    } else {
        row->addWidget(text, 1);
    }

    if (style == Style::Day) {
        auto *dateButton = new QPushButton(english().toString(task.dueDate, QStringLiteral("d MMM")), this);
        dateButton->setObjectName(QStringLiteral("DateButton"));
        dateButton->setToolTip(QStringLiteral("move to another day"));
        dateButton->setCursor(Qt::PointingHandCursor);
        connect(dateButton, &QPushButton::clicked, this, [this, dateButton] { emit dateRequested(m_id, dateButton); });
        row->addWidget(dateButton);

        m_timeEdit = new QLineEdit(task.dueTime.isValid() ? task.dueTime.toString(QStringLiteral("HH:mm")) : QString(), this);
        m_timeEdit->setObjectName(QStringLiteral("TimeEdit"));
        m_timeEdit->setPlaceholderText(QStringLiteral("hh:mm"));
        m_timeEdit->setToolTip(QStringLiteral("time (optional)"));
        m_timeEdit->setAlignment(Qt::AlignCenter);
        m_timeEdit->setFixedWidth(52);
        m_timeEdit->setMaxLength(5);
        // While typing, insert the colon and clear the red border.
        connect(m_timeEdit, &QLineEdit::textEdited, this, [this](const QString &typed) {
            const QString fixed = TaskLogic::autoColon(typed);
            if (fixed != typed)
                m_timeEdit->setText(fixed);
            if (m_timeEdit->property("invalid").toBool()) {
                m_timeEdit->setProperty("invalid", false);
                Kit::repolish(m_timeEdit);
            }
        });
        connect(m_timeEdit, &QLineEdit::editingFinished, this, &TaskRow::finishTimeEdit);
        row->addWidget(m_timeEdit);
    }

    // ★ and → only for open tasks and not in the calendar.
    if (style != Style::Day && !task.done) {
        auto *pin = Kit::actionButton(QStringLiteral("★"), QStringLiteral("make it the task of the day"), this);
        pin->setProperty("pinned", pinned);
        connect(pin, &QToolButton::clicked, this, [this] { emit pinRequested(m_id); });
        auto *postpone = Kit::actionButton(QStringLiteral("→"), QStringLiteral("snooze until tomorrow"), this);
        connect(postpone, &QToolButton::clicked, this, [this] { emit postponeRequested(m_id); });
        row->addWidget(pin, 0, Qt::AlignTop);
        row->addWidget(postpone, 0, Qt::AlignTop);
    }
    auto *remove = Kit::actionButton(QStringLiteral("✕"), QStringLiteral("delete"), this);
    connect(remove, &QToolButton::clicked, this, [this] { emit deleteRequested(m_id); });
    row->addWidget(remove, 0, style == Style::Detailed ? Qt::AlignTop : Qt::AlignVCenter);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(4, style == Style::Compact ? 7 : 9, 4, style == Style::Compact ? 7 : 9);
    outer->addLayout(row);
}

void TaskRow::finishTimeEdit()
{
    const QString text = m_timeEdit->text().trimmed();
    QTime time;
    if (!text.isEmpty()) {
        const std::optional<QTime> parsed = TaskLogic::parseTime(text);
        if (!parsed) {
            // Invalid time is not saved; the field is highlighted red instead.
            m_timeEdit->setProperty("invalid", true);
            Kit::repolish(m_timeEdit);
            return;
        }
        time = *parsed;
        m_timeEdit->setText(time.toString(QStringLiteral("HH:mm")));
    }
    if (time != m_time) {
        m_time = time;
        emit timeEdited(m_id, time);
    }
}

void TaskRow::connectTo(AppData *app)
{
    // Each lambda changes data via TaskLogic → AppData emits changed(Tasks)
    // → every page showing tasks rebuilds.
    auto change = [app](auto &&fn) { app->modify(AppData::Tasks, fn); };

    connect(this, &TaskRow::toggleRequested, app, [change](const QString &id) {
        change([&](Data &d) { TaskLogic::toggleDone(d, id, QDateTime::currentDateTime()); });
    });
    connect(this, &TaskRow::deleteRequested, app, [change](const QString &id) {
        change([&](Data &d) { TaskLogic::remove(d, id); });
    });
    connect(this, &TaskRow::pinRequested, app, [change](const QString &id) {
        change([&](Data &d) { TaskLogic::togglePin(d, id); });
    });
    connect(this, &TaskRow::postponeRequested, app, [change](const QString &id) {
        change([&](Data &d) { TaskLogic::snoozeUntilTomorrow(d, id, QDate::currentDate()); });
    });
    connect(this, &TaskRow::noteEdited, app, [change](const QString &id, const QString &note) {
        change([&](Data &d) { TaskLogic::setNote(d, id, note); });
    });
    connect(this, &TaskRow::timeEdited, app, [change](const QString &id, const QTime &time) {
        change([&](Data &d) { TaskLogic::setDueTime(d, id, time); });
    });
    connect(this, &TaskRow::dateRequested, this, [this, app](const QString &id, QWidget *anchor) {
        auto *popup = new DatePickerPopup(m_date);
        connect(popup, &DatePickerPopup::picked, app, [app, id](const QDate &date) {
            app->modify(AppData::Tasks, [&](Data &d) { TaskLogic::setDueDate(d, id, date); });
        });
        popup->showBelow(anchor);
    });
}

} // namespace compass
