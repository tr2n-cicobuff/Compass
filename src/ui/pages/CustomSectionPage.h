// CustomSectionPage.h — the page of a custom section.
//
//   list: "add entry" with an input per section field (text, number or a yes/no checkbox),
//              below it entry cards with two-click deletion;
//   calendar: a month; clicking a day toggles a mark, "marked this month: N".
//
// The section kind never changes, so the page builds its widgets once,
// and on data changes only refreshes entries or marks. If the fields were changed
// in the builder, the add form is rebuilt.

#pragma once

#include "PageBase.h"

class QLabel;
class QVBoxLayout;

namespace compass {

class MonthGrid;
namespace Kit {
class Card;
}

class CustomSectionPage : public PageBase
{
    Q_OBJECT

public:
    CustomSectionPage(AppData *app, const QString &sectionId, QWidget *parent = nullptr);
    QString sectionId() const { return m_id; }
    MonthGrid *grid() const { return m_grid; }

protected:
    void rebuild() override;

private:
    void buildForm(const CustomSection &s);
    void addEntry();

    QString m_id;
    // list
    Kit::Card *m_formCard = nullptr;
    QVBoxLayout *m_form = nullptr;
    QList<std::pair<Field, QWidget *>> m_inputs;   // field → its editor
    QString m_formSignature;                       // the fields the form was built from
    Kit::Card *m_entriesCard = nullptr;
    QVBoxLayout *m_entries = nullptr;
    // calendar
    MonthGrid *m_grid = nullptr;
    QLabel *m_stat = nullptr;
};

} // namespace compass
