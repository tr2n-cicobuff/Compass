// SimpleList.cpp

#include "SimpleList.h"

#include "Chips.h"
#include "Kit.h"
#include "core/ReviewLogic.h"

#include <QBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>

namespace compass {

SimpleList::SimpleList(const QString &placeholder, bool withTypes, QWidget *parent)
    : QWidget(parent)
{
    m_input = Kit::lineEdit(placeholder, this);
    connect(m_input, &QLineEdit::returnPressed, this, &SimpleList::submit);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    if (withTypes) {
        // Media: the field, types below it, then "add", as in the HTML version.
        m_types = new ChipRow(this);
        for (std::string_view t : ReviewLogic::kMediaTypes) {
            const QString id = QString::fromLatin1(t.data(), qsizetype(t.size()));
            m_types->addChip(id, id);
        }
        m_types->setSelected(QStringLiteral("movie"));
        auto *add = Kit::primaryButton(QStringLiteral("add"), this);
        connect(add, &QPushButton::clicked, this, &SimpleList::submit);
        layout->addWidget(m_input);
        layout->addWidget(m_types);
        layout->addWidget(add, 0, Qt::AlignLeft);
    } else {
        auto *add = Kit::addButton(this);
        connect(add, &QPushButton::clicked, this, &SimpleList::submit);
        auto *row = new QHBoxLayout;
        row->setSpacing(8);
        row->addWidget(m_input, 1);
        row->addWidget(add);
        layout->addLayout(row);
    }

    m_rows = new QVBoxLayout;
    m_rows->setSpacing(0);
    layout->addLayout(m_rows);
}

void SimpleList::submit()
{
    const QString title = m_input->text().trimmed();
    if (title.isEmpty())
        return;
    // The type stays selected, so several books in a row need no extra clicks.
    emit addRequested(title, m_types ? m_types->selected() : QString());
    m_input->clear();
}

void SimpleList::setItems(const QList<ListItem> &items)
{
    Kit::clearLayout(m_rows);
    for (const ListItem &item : items) {
        auto *row = new QWidget(this);
        row->setObjectName(QStringLiteral("RowLine"));
        row->setAttribute(Qt::WA_StyledBackground);
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(4, 8, 0, 8);
        h->setSpacing(10);
        if (!item.type.isEmpty()) {
            auto *type = new QLabel(item.type, row);
            type->setObjectName(QStringLiteral("TypeTag"));
            h->addWidget(type);
        }
        auto *title = new QLabel(item.title, row);
        title->setObjectName(QStringLiteral("TaskText"));
        title->setWordWrap(true);
        h->addWidget(title, 1);
        auto *remove = Kit::actionButton(QStringLiteral("✕"), QStringLiteral("remove"), row);
        const QString id = item.id;
        connect(remove, &QToolButton::clicked, this, [this, id] { emit removeRequested(id); });
        h->addWidget(remove);
        m_rows->addWidget(row);
    }
}

} // namespace compass
