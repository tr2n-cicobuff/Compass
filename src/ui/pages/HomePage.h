// HomePage.h — the home page built from widgets (Data::home, see HomeLogic).
//
// Each widget is created once, when it appears on the home page, and is then only
// updated. On rebuild the cards are not recreated but rearranged:
// so an unfinished task in a field or an open schedule editor survives.
// Cards removed from the home page are deleted.
//
// In a wide window (content from 760 px) there are two columns; each widget has its own (HomeWidget::column,
// chosen in the home editor). In a narrow window, one column in list order.

#pragma once

#include "PageBase.h"

#include <QHash>

class QLabel;
class QLineEdit;
class QHBoxLayout;
class QVBoxLayout;

namespace compass {

class CheckinCard;
namespace Kit {
class Card;
}

class HomePage : public PageBase
{
    Q_OBJECT

public:
    explicit HomePage(AppData *app, QWidget *parent = nullptr);

    static constexpr int kTwoColumnsFrom = 760;

    // For tests: the card of a home widget (nullptr if it isn't there).
    QWidget *widgetFor(const QString &type, const QString &param = QString()) const;
    bool isTwoColumns() const { return m_twoColumns; }
    // There are widgets in both the left and the right column. If all are in one, home stays a single
    // column of normal width rather than half of a wide one.
    bool usesBothColumns() const;

signals:
    void columnsChanged();   // usesBothColumns() changed: the window should recompute the width
    void calendarRequested(const QDate &date);
    void sectionRequested(const QString &sectionId);
    void editRequested();

protected:
    void rebuild() override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QWidget *create(const HomeWidget &w);   // the card for a widget
    void placeCards();                      // place cards into columns
    void refreshTaskOfDay();
    void refreshCheckin();
    void refreshTasks();
    void addTask();

    QHBoxLayout *m_columns;
    QVBoxLayout *m_left;
    QVBoxLayout *m_right;
    bool m_twoColumns = false;
    bool m_usedBoth = false;                // previous usesBothColumns() value, to avoid needless signals
    QLabel *m_emptyHint;
    QHash<QString, QWidget *> m_widgets;    // key "type/param" → card

    // Built-in cards (nullptr while not on the home page).
    Kit::Card *m_mainCard = nullptr;
    QLabel *m_mainText = nullptr;
    CheckinCard *m_checkin = nullptr;
    Kit::Card *m_todayCard = nullptr;
    QVBoxLayout *m_todayList = nullptr;
    Kit::Card *m_tasksCard = nullptr;
    QLineEdit *m_input = nullptr;
    QVBoxLayout *m_list = nullptr;
};

} // namespace compass
