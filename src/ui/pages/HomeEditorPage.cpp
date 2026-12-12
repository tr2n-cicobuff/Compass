// HomeEditorPage.cpp

#include "HomeEditorPage.h"

#include "core/HomeLogic.h"
#include "ui/widgets/Chips.h"
#include "ui/widgets/Kit.h"

#include <QBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>

namespace compass {

HomeEditorPage::HomeEditorPage(AppData *app, QWidget *parent)
    : PageBase(app, AppData::Home | AppData::Sections, parent)
{
    m_current = new Kit::Card(QStringLiteral("on the home page"), this);
    m_rows = new QVBoxLayout;
    m_rows->setSpacing(0);
    m_current->body()->addLayout(m_rows);

    m_addCard = new Kit::Card(QStringLiteral("add a widget"), this);
    m_addBody = new QVBoxLayout;
    m_addBody->setSpacing(0);
    m_addCard->body()->addLayout(m_addBody);

    auto *finish = Kit::primaryButton(QStringLiteral("done"), this);
    connect(finish, &QPushButton::clicked, this, &HomeEditorPage::done);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);
    layout->addWidget(Kit::hint(QStringLiteral("widgets show up on the home page in this order. "
                                               "In a wide window the home page has two columns: ← → choose the column. "
                                               "Your own sections can be added here too."),
                                this));
    layout->addWidget(m_current);
    layout->addWidget(m_addCard);
    layout->addWidget(finish, 0, Qt::AlignLeft);
    layout->addStretch();
}

void HomeEditorPage::rebuild()
{
    const Data &d = app()->data();
    const QList<HomeWidget> current = HomeLogic::layout(d);

    Kit::clearLayout(m_rows);
    if (current.isEmpty())
        m_rows->addWidget(Kit::emptyState(QStringLiteral("nothing yet"), m_current));
    for (int i = 0; i < current.size(); ++i) {
        auto *row = new QWidget(m_current);
        row->setObjectName(QStringLiteral("RowLine"));
        row->setAttribute(Qt::WA_StyledBackground);
        auto *name = new QLabel(HomeLogic::label(d, current[i]), row);
        name->setObjectName(QStringLiteral("TaskText"));
        // ← → choose the column in a wide window. The current column's button is disabled and highlighted.
        auto *left = Kit::actionButton(QStringLiteral("←"), QStringLiteral("left column"), row);
        auto *right = Kit::actionButton(QStringLiteral("→"), QStringLiteral("right column"), row);
        left->setEnabled(current[i].column != 0);
        right->setEnabled(current[i].column != 1);
        left->setProperty("current", current[i].column == 0);
        right->setProperty("current", current[i].column == 1);
        connect(left, &QToolButton::clicked, this,
                [this, i] { app()->modify(AppData::Home, [&](Data &data) { HomeLogic::setColumn(data, i, 0); }); });
        connect(right, &QToolButton::clicked, this,
                [this, i] { app()->modify(AppData::Home, [&](Data &data) { HomeLogic::setColumn(data, i, 1); }); });
        auto *up = Kit::actionButton(QStringLiteral("↑"), QStringLiteral("move up"), row);
        auto *down = Kit::actionButton(QStringLiteral("↓"), QStringLiteral("move down"), row);
        auto *remove = Kit::actionButton(QStringLiteral("✕"), QStringLiteral("remove"), row);
        up->setEnabled(i > 0);
        down->setEnabled(i < current.size() - 1);
        connect(up, &QToolButton::clicked, this,
                [this, i] { app()->modify(AppData::Home, [&](Data &data) { HomeLogic::moveWidget(data, i, -1); }); });
        connect(down, &QToolButton::clicked, this,
                [this, i] { app()->modify(AppData::Home, [&](Data &data) { HomeLogic::moveWidget(data, i, +1); }); });
        connect(remove, &QToolButton::clicked, this,
                [this, i] { app()->modify(AppData::Home, [&](Data &data) { HomeLogic::removeWidget(data, i); }); });
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(4, 8, 0, 8);
        h->setSpacing(6);
        h->addWidget(name, 1);
        h->addWidget(left);
        h->addWidget(right);
        h->addSpacing(8);
        h->addWidget(up);
        h->addWidget(down);
        h->addWidget(remove);
        m_rows->addWidget(row);
    }

    // "Add" chips: the chip id is the index in the available list.
    Kit::clearLayout(m_addBody);
    m_available = nullptr;
    const QList<HomeWidget> options = HomeLogic::available(d);
    if (options.isEmpty()) {
        m_addBody->addWidget(Kit::emptyState(QStringLiteral("everything is already on the home page"), m_addCard));
        return;
    }
    m_available = new ChipRow(m_addCard);
    for (int i = 0; i < options.size(); ++i)
        m_available->addChip(QString::number(i), QStringLiteral("+ ") + HomeLogic::label(d, options[i]));
    connect(m_available, &ChipRow::selectionChanged, this, [this, options](const QString &id) {
        const HomeWidget w = options.value(id.toInt());
        app()->modify(AppData::Home, [&](Data &data) { HomeLogic::addWidget(data, w); });
    });
    m_addBody->addWidget(m_available);
}

} // namespace compass
