// SectionBuilderPage.h — the custom section builder ("new section" / "edit section").
//
//   name         [............]
//   type         [list of entries] [calendar]       ← only for a new section
//   list:        fields: [name] [text|number|yes/no] ✕   … [+ field]
//   calendar:    mark colour: ■ ■ ■ ■ ■ ■
//                [save] [cancel]
//
// Nothing is saved while editing: the draft lives in the page widgets
// and reaches the data only on "save".

#pragma once

#include "PageBase.h"

class QLabel;
class QLineEdit;
class QVBoxLayout;

namespace compass {

class ChipRow;

class SectionBuilderPage : public PageBase
{
    Q_OBJECT

public:
    explicit SectionBuilderPage(AppData *app, QWidget *parent = nullptr);

    // Open the builder: an empty id means a new section.
    void open(const QString &sectionId);
    QString title() const;   // "new section" / "edit section", for the window title

    QLineEdit *nameEdit() const { return m_name; }
    ChipRow *kindRow() const { return m_kind; }
    ChipRow *colorRow() const { return m_colors; }
    void addField(const Field &field = Field());   // a field row (for the "+ field" button and tests)

signals:
    void finished(const QString &sectionId);   // empty means cancelled

protected:
    void rebuild() override {}   // the draft isn't rebuilt on data changes

private:
    struct FieldRow
    {
        QWidget *row;
        QString id;          // empty for new fields
        QLineEdit *label;
        ChipRow *type;
    };
    void updateKind();
    void save();
    QList<Field> fields() const;

    QString m_editId;
    QLineEdit *m_name;
    QWidget *m_kindBox;
    ChipRow *m_kind;
    QWidget *m_listBox;
    QVBoxLayout *m_fieldRows;
    QList<FieldRow> m_rows;
    QWidget *m_calendarBox;
    ChipRow *m_colors;
    QLabel *m_error;
};

} // namespace compass
