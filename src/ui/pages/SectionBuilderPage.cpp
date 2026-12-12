// SectionBuilderPage.cpp

#include "SectionBuilderPage.h"

#include "core/SectionLogic.h"
#include "ui/widgets/Chips.h"
#include "ui/widgets/Kit.h"

#include <QBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>

namespace compass {

namespace {

const char *typeId(FieldType t)
{
    switch (t) {
    case FieldType::Number: return "number";
    case FieldType::Check:  return "check";
    case FieldType::Text:   break;
    }
    return "text";
}

FieldType typeFromId(const QString &id)
{
    return id == QLatin1String("number") ? FieldType::Number
         : id == QLatin1String("check")  ? FieldType::Check
                                         : FieldType::Text;
}

} // namespace

SectionBuilderPage::SectionBuilderPage(AppData *app, QWidget *parent)
    : PageBase(app, AppData::Parts(), parent)
{
    auto *card = new Kit::Card(QString(), this);

    m_name = Kit::lineEdit(QStringLiteral("e.g. workouts, books, plants…"), card);
    m_name->setObjectName(QStringLiteral("SectionName"));

    m_kindBox = new QWidget(card);
    m_kind = new ChipRow(m_kindBox);
    m_kind->addChip(QStringLiteral("list"), QStringLiteral("list of entries"));
    m_kind->addChip(QStringLiteral("calendar"), QStringLiteral("calendar"));
    connect(m_kind, &ChipRow::selectionChanged, this, &SectionBuilderPage::updateKind);
    auto *k = new QVBoxLayout(m_kindBox);
    k->setContentsMargins(0, 0, 0, 0);
    k->setSpacing(8);
    k->addWidget(Kit::fieldLabel(QStringLiteral("type"), m_kindBox));
    k->addWidget(m_kind);

    // ---- list fields ----
    m_listBox = new QWidget(card);
    m_fieldRows = new QVBoxLayout;
    m_fieldRows->setSpacing(10);
    auto *addField = Kit::linkButton(QStringLiteral("+ field"), m_listBox);
    addField->setAccessibleName(QStringLiteral("add field"));
    connect(addField, &QToolButton::clicked, this, [this] { this->addField(); });
    auto *l = new QVBoxLayout(m_listBox);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(8);
    l->addWidget(Kit::fieldLabel(QStringLiteral("fields"), m_listBox));
    l->addWidget(Kit::hint(QStringLiteral("what each entry has: text, a number or a yes/no checkbox"), m_listBox));
    l->addLayout(m_fieldRows);
    l->addWidget(addField, 0, Qt::AlignLeft);

    // ---- calendar colour ----
    m_calendarBox = new QWidget(card);
    m_colors = new ChipRow(m_calendarBox);
    m_colors->setSwatches(true);
    for (QRgb rgb : SectionLogic::kColors) {
        const QColor c(rgb);
        m_colors->addChip(c.name(), QStringLiteral("■"), c);
    }
    auto *c = new QVBoxLayout(m_calendarBox);
    c->setContentsMargins(0, 0, 0, 0);
    c->setSpacing(8);
    c->addWidget(Kit::fieldLabel(QStringLiteral("mark color"), m_calendarBox));
    c->addWidget(m_colors);

    m_error = new QLabel(card);
    m_error->setObjectName(QStringLiteral("ErrorText"));
    m_error->hide();

    auto *saveButton = Kit::primaryButton(QStringLiteral("save"), card);
    connect(saveButton, &QPushButton::clicked, this, &SectionBuilderPage::save);
    auto *cancel = Kit::skipButton(QStringLiteral("cancel"), card);
    connect(cancel, &QToolButton::clicked, this, [this] { emit finished(QString()); });
    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(14);
    buttons->addWidget(saveButton);
    buttons->addWidget(cancel);
    buttons->addStretch();

    card->body()->setSpacing(14);
    card->body()->addWidget(Kit::fieldLabel(QStringLiteral("name"), card));
    card->body()->addWidget(m_name);
    card->body()->addWidget(m_kindBox);
    card->body()->addWidget(m_listBox);
    card->body()->addWidget(m_calendarBox);
    card->body()->addWidget(m_error);
    card->body()->addLayout(buttons);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(card);
    layout->addStretch();
}

QString SectionBuilderPage::title() const
{
    return m_editId.isEmpty() ? QStringLiteral("new section") : QStringLiteral("edit section");
}

void SectionBuilderPage::open(const QString &sectionId)
{
    m_editId = sectionId;
    for (const FieldRow &r : std::as_const(m_rows)) {
        r.row->hide();
        r.row->deleteLater();
    }
    m_rows.clear();
    m_error->hide();

    const CustomSection *s = sectionId.isEmpty() ? nullptr : SectionLogic::find(app()->data(), sectionId);
    if (!s)
        m_editId.clear();
    m_name->setText(s ? s->name : QString());
    m_kind->setSelected(s && s->kind == CustomSection::Kind::Calendar ? QStringLiteral("calendar") : QStringLiteral("list"));
    m_kindBox->setVisible(!s);   // the kind is chosen only on creation
    m_colors->setSelected((s && s->kind == CustomSection::Kind::Calendar ? s->color : QColor(SectionLogic::kColors[1])).name());
    if (s && s->kind == CustomSection::Kind::List) {
        for (const Field &f : s->fields)
            addField(f);
    } else {
        addField();   // a new list gets one empty field to start with
    }
    updateKind();
    m_name->setFocus();
}

void SectionBuilderPage::addField(const Field &field)
{
    FieldRow r;
    r.id = field.id;
    r.row = new QWidget(m_listBox);
    r.label = Kit::lineEdit(QStringLiteral("field name…"), r.row);
    r.label->setText(field.label);
    r.type = new ChipRow(r.row);
    r.type->setCompact(true);
    r.type->addChip(QStringLiteral("text"), QStringLiteral("text"));
    r.type->addChip(QStringLiteral("number"), QStringLiteral("number"));
    r.type->addChip(QStringLiteral("check"), QStringLiteral("yes/no"));
    r.type->setSelected(QLatin1String(typeId(field.type)));
    auto *remove = Kit::actionButton(QStringLiteral("✕"), QStringLiteral("remove field"), r.row);
    QWidget *rowWidget = r.row;
    connect(remove, &QToolButton::clicked, this, [this, rowWidget] {
        for (qsizetype i = 0; i < m_rows.size(); ++i) {
            if (m_rows[i].row == rowWidget) {
                m_rows.removeAt(i);
                break;
            }
        }
        rowWidget->hide();
        rowWidget->deleteLater();
    });

    auto *top = new QHBoxLayout;
    top->setSpacing(6);
    top->addWidget(r.label, 1);
    top->addWidget(remove);
    auto *v = new QVBoxLayout(r.row);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(6);
    v->addLayout(top);
    v->addWidget(r.type);
    m_fieldRows->addWidget(r.row);
    m_rows.append(r);
}

void SectionBuilderPage::updateKind()
{
    const bool calendar = m_kind->selected() == QLatin1String("calendar");
    m_listBox->setVisible(!calendar);
    m_calendarBox->setVisible(calendar);
}

QList<Field> SectionBuilderPage::fields() const
{
    QList<Field> out;
    for (const FieldRow &r : m_rows) {
        Field f;
        f.id = r.id;
        f.label = r.label->text();
        f.type = typeFromId(r.type->selected());
        out.append(f);
    }
    return out;
}

void SectionBuilderPage::save()
{
    const QString name = m_name->text().trimmed();
    const bool calendar = m_kind->selected() == QLatin1String("calendar");
    QString error;
    if (name.isEmpty())
        error = QStringLiteral("give the section a name");
    else if (!calendar && m_rows.isEmpty())
        error = QStringLiteral("add at least one field");
    if (!error.isEmpty()) {
        m_error->setText(error);
        m_error->show();
        return;
    }

    const QColor color(m_colors->selected());
    QString id = m_editId;
    app()->modify(AppData::Sections, [&](Data &d) {
        if (!id.isEmpty()) {
            SectionLogic::update(d, id, name, fields(), color);
            return;
        }
        const CustomSection *s = calendar ? SectionLogic::createCalendar(d, name, color)
                                          : SectionLogic::createList(d, name, fields());
        if (s)
            id = s->id;
    });
    emit finished(id);
}

} // namespace compass
