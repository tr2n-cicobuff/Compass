// SettingsPage.cpp

#include "SettingsPage.h"

#include "core/SectionLogic.h"
#include "ui/widgets/Kit.h"

#include <QBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>

namespace compass {

SettingsPage::SettingsPage(AppData *app, QWidget *parent)
    : PageBase(app, AppData::Sections, parent)
{
    m_sectionsCard = new Kit::Card(QStringLiteral("custom sections"), this);
    m_sectionsCard->body()->addWidget(
        Kit::hint(QStringLiteral("your own sections in the menu: a list with fields you choose, "
                                 "or a calendar to mark days."),
                  m_sectionsCard));
    m_sectionsCard->body()->addSpacing(10);
    m_sections = new QVBoxLayout;
    m_sections->setSpacing(0);
    m_sectionsCard->body()->addLayout(m_sections);
    m_sectionsCard->body()->addSpacing(12);
    auto *create = Kit::primaryButton(QStringLiteral("new section"), m_sectionsCard);
    connect(create, &QPushButton::clicked, this, &SettingsPage::newSectionRequested);
    m_sectionsCard->body()->addWidget(create, 0, Qt::AlignLeft);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);
    layout->addWidget(m_sectionsCard);
    layout->addStretch();
}

void SettingsPage::rebuild()
{
    Kit::clearLayout(m_sections);
    const QList<CustomSection> &sections = app()->data().customSections;
    if (sections.isEmpty())
        m_sections->addWidget(Kit::emptyState(QStringLiteral("no custom sections yet"), m_sectionsCard));

    for (const CustomSection &s : sections) {
        auto *row = new QWidget(m_sectionsCard);
        row->setObjectName(QStringLiteral("RowLine"));
        row->setAttribute(Qt::WA_StyledBackground);
        auto *name = new QLabel(s.icon + QStringLiteral("  ") + s.name, row);
        name->setObjectName(QStringLiteral("ProjectName"));
        const QDate today = QDate::currentDate();
        const QString meta = s.kind == CustomSection::Kind::Calendar
                                 ? QStringLiteral("calendar · %1 this month")
                                       .arg(SectionLogic::marksInMonth(s, today.year(), today.month()))
                                 : QStringLiteral("%1 fields · %2 entries").arg(s.fields.size()).arg(s.entries.size());
        auto *info = new QLabel(meta, row);
        info->setObjectName(QStringLiteral("SmallInfo"));
        auto *edit = Kit::linkButton(QStringLiteral("edit"), row);
        edit->setAccessibleName(QStringLiteral("edit ") + s.name);
        auto *remove = new Kit::ConfirmButton(QStringLiteral("delete"), row);
        const QString id = s.id;
        connect(edit, &QToolButton::clicked, this, [this, id] { emit editSectionRequested(id); });
        connect(remove, &Kit::ConfirmButton::confirmed, this,
                [this, id] { app()->modify(AppData::Sections | AppData::Home, [&](Data &d) { SectionLogic::remove(d, id); }); });

        auto *text = new QVBoxLayout;
        text->setSpacing(2);
        text->addWidget(name);
        text->addWidget(info);
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(4, 10, 0, 10);
        h->setSpacing(8);
        h->addLayout(text, 1);
        h->addWidget(edit);
        h->addWidget(remove);
        m_sections->addWidget(row);
    }
}

} // namespace compass
