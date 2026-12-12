// CustomSectionPage.cpp

#include "CustomSectionPage.h"

#include "core/SectionLogic.h"
#include "ui/widgets/Kit.h"
#include "ui/widgets/MonthGrid.h"

#include <QBoxLayout>
#include <QCheckBox>
#include <QDoubleValidator>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>

namespace compass {

CustomSectionPage::CustomSectionPage(AppData *app, const QString &sectionId, QWidget *parent)
    : PageBase(app, AppData::Sections, parent)
    , m_id(sectionId)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    const CustomSection *s = SectionLogic::find(app->data(), sectionId);
    if (s && s->kind == CustomSection::Kind::Calendar) {
        auto *card = new Kit::Card(QString(), this);
        m_grid = new MonthGrid(false, card);
        m_grid->setSelected(QDate::currentDate());
        m_stat = new QLabel(card);
        m_stat->setObjectName(QStringLiteral("SmallInfo"));
        card->body()->addWidget(m_grid);
        card->body()->addSpacing(10);
        card->body()->addWidget(m_stat);
        card->body()->addSpacing(4);
        card->body()->addWidget(Kit::hint(QStringLiteral("click a day to mark it, click again to unmark"), card));
        connect(m_grid, &MonthGrid::dayClicked, this, [this](const QDate &date) {
            this->app()->modify(AppData::Sections, [&](Data &d) { SectionLogic::toggleMark(d, m_id, date); });
        });
        connect(m_grid, &MonthGrid::monthChanged, this, &CustomSectionPage::rebuild);
        layout->addWidget(card);
    } else {
        m_formCard = new Kit::Card(QStringLiteral("add entry"), this);
        m_form = new QVBoxLayout;
        m_form->setSpacing(10);
        m_formCard->body()->addLayout(m_form);
        m_formCard->body()->addSpacing(12);
        auto *add = Kit::primaryButton(QStringLiteral("add"), m_formCard);
        connect(add, &QPushButton::clicked, this, &CustomSectionPage::addEntry);
        m_formCard->body()->addWidget(add, 0, Qt::AlignLeft);

        m_entriesCard = new Kit::Card(QStringLiteral("entries"), this);
        m_entries = new QVBoxLayout;
        m_entries->setSpacing(10);
        m_entriesCard->body()->addLayout(m_entries);
        layout->addWidget(m_formCard);
        layout->addWidget(m_entriesCard);
    }
    layout->addStretch();
}

void CustomSectionPage::buildForm(const CustomSection &s)
{
    // Field signature: if the fields didn't change, leave the form alone so typed input survives.
    QString signature;
    for (const Field &f : s.fields)
        signature += f.id + QLatin1Char(':') + f.label + QLatin1Char(':') + QString::number(int(f.type)) + QLatin1Char(';');
    if (signature == m_formSignature)
        return;
    m_formSignature = signature;
    Kit::clearLayout(m_form);
    m_inputs.clear();
    for (const Field &f : s.fields) {
        QWidget *input = nullptr;
        if (f.type == FieldType::Check) {
            auto *box = new QCheckBox(f.label, m_formCard);
            box->setObjectName(QStringLiteral("FieldCheck"));
            input = box;
        } else {
            auto *edit = Kit::lineEdit(f.label + QStringLiteral("…"), m_formCard);
            if (f.type == FieldType::Number) {
                // Numbers only; a dot as the separator regardless of the Windows language.
                auto *v = new QDoubleValidator(edit);
                v->setLocale(QLocale::c());
                edit->setValidator(v);
            }
            connect(edit, &QLineEdit::returnPressed, this, &CustomSectionPage::addEntry);
            input = edit;
        }
        input->setAccessibleName(f.label);
        m_form->addWidget(input);
        m_inputs.append({f, input});
    }
}

void CustomSectionPage::addEntry()
{
    QJsonObject values;
    for (const auto &[field, input] : std::as_const(m_inputs)) {
        if (auto *box = qobject_cast<QCheckBox *>(input)) {
            values.insert(field.id, box->isChecked());
            continue;
        }
        const QString text = static_cast<QLineEdit *>(input)->text().trimmed();
        if (text.isEmpty())
            continue;
        if (field.type == FieldType::Number) {
            bool ok = false;
            const double n = QLocale::c().toDouble(QString(text).replace(QLatin1Char(','), QLatin1Char('.')), &ok);
            if (ok)
                values.insert(field.id, n);
        } else {
            values.insert(field.id, text);
        }
    }
    bool added = false;
    app()->modify(AppData::Sections, [&](Data &d) {
        added = SectionLogic::addEntry(d, m_id, values, QDateTime::currentDateTime()) != nullptr;
    });
    if (!added)
        return;   // an empty entry: keep the form
    for (const auto &[field, input] : std::as_const(m_inputs)) {
        if (auto *box = qobject_cast<QCheckBox *>(input))
            box->setChecked(false);
        else
            static_cast<QLineEdit *>(input)->clear();
    }
}

void CustomSectionPage::rebuild()
{
    const CustomSection *s = SectionLogic::find(app()->data(), m_id);
    if (!s)
        return;   // the section was deleted; the window will remove the page

    if (m_grid) {
        const QDate m = m_grid->month();
        m_grid->setMarks(s->marks, s->color);
        m_stat->setText(QStringLiteral("marked in %1: %2")
                            .arg(QLocale(QLocale::English).monthName(m.month()))
                            .arg(SectionLogic::marksInMonth(*s, m.year(), m.month())));
        return;
    }

    buildForm(*s);
    Kit::clearLayout(m_entries);
    m_entriesCard->setBadge(int(s->entries.size()));
    if (s->entries.isEmpty()) {
        m_entries->addWidget(Kit::emptyState(QStringLiteral("nothing here yet"), m_entriesCard));
        return;
    }
    const QLocale en(QLocale::English);
    for (const Entry &e : s->entries) {
        auto *card = new QFrame(m_entriesCard);
        card->setObjectName(QStringLiteral("ReviewCard"));
        auto *v = new QVBoxLayout(card);
        v->setContentsMargins(12, 10, 12, 6);
        v->setSpacing(4);
        for (const Field &f : s->fields) {
            const QString value = SectionLogic::displayValue(f, e.values.value(f.id));
            if (value.isEmpty())
                continue;
            auto *line = new QLabel(QStringLiteral("<b>%1</b>&nbsp;&nbsp;%2").arg(f.label.toHtmlEscaped(), value.toHtmlEscaped()),
                                    card);
            line->setObjectName(QStringLiteral("SmallText"));
            line->setWordWrap(true);
            v->addWidget(line);
        }
        auto *date = new QLabel(en.toString(e.createdAt, QStringLiteral("d MMM yyyy, HH:mm")), card);
        date->setObjectName(QStringLiteral("SmallInfo"));
        auto *remove = new Kit::ConfirmButton(QStringLiteral("delete"), card);
        const QString entryId = e.id;
        connect(remove, &Kit::ConfirmButton::confirmed, this, [this, entryId] {
            app()->modify(AppData::Sections, [&](Data &d) { SectionLogic::removeEntry(d, m_id, entryId); });
        });
        auto *bottom = new QHBoxLayout;
        bottom->addWidget(date);
        bottom->addStretch();
        bottom->addWidget(remove);
        v->addLayout(bottom);
        m_entries->addWidget(card);
    }
}

} // namespace compass
