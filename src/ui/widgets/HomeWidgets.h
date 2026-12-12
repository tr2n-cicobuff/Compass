// HomeWidgets.h — cards the home page can be built from.
//
//   ScheduleCard     — today's schedule; "edit" opens the week editor right inside the card;
//   ChecklistCard    — daily checklist: checkmarks reset by themselves the next day;
//   MiniCalendarCard — a small month with task dots; clicking a day opens the calendar;
//   SectionCard      — a custom section: a calendar with marks or the latest list entries.
//
// Every card lives while its widget is on the home page and updates via refresh(),
// so whatever was being typed into a card field is not lost.

#pragma once

#include "Kit.h"

#include <QDate>

class QLineEdit;
class QVBoxLayout;

namespace compass {

class AppData;
class ChipRow;
class MonthGrid;

class HomeCard : public Kit::Card
{
    Q_OBJECT

public:
    HomeCard(const QString &title, AppData *app, QWidget *parent = nullptr);
    virtual void refresh() = 0;

protected:
    AppData *app() const { return m_app; }

private:
    AppData *m_app;
};

class ScheduleCard : public HomeCard
{
    Q_OBJECT

public:
    explicit ScheduleCard(AppData *app, QWidget *parent = nullptr);
    void refresh() override;
    bool isEditing() const;

private:
    void addItem();
    void fillEditorList();

    QVBoxLayout *m_today;
    QWidget *m_editor;
    ChipRow *m_days;
    QLineEdit *m_time;
    QLineEdit *m_title;
    QVBoxLayout *m_dayList;
};

class ChecklistCard : public HomeCard
{
    Q_OBJECT

public:
    explicit ChecklistCard(AppData *app, QWidget *parent = nullptr);
    void refresh() override;

private:
    void addItem();

    QVBoxLayout *m_list;
    QLineEdit *m_input;
};

class MiniCalendarCard : public HomeCard
{
    Q_OBJECT

public:
    explicit MiniCalendarCard(AppData *app, QWidget *parent = nullptr);
    void refresh() override;
    MonthGrid *grid() const { return m_grid; }

signals:
    void dayOpened(const QDate &date);

private:
    MonthGrid *m_grid;
};

class SectionCard : public HomeCard
{
    Q_OBJECT

public:
    SectionCard(AppData *app, const QString &sectionId, QWidget *parent = nullptr);
    void refresh() override;
    QString sectionId() const { return m_id; }
    MonthGrid *grid() const { return m_grid; }

signals:
    void openRequested(const QString &sectionId);

private:
    QString m_id;
    MonthGrid *m_grid = nullptr;     // calendar only
    QLabel *m_stat = nullptr;
    QVBoxLayout *m_entries = nullptr; // list only
};

} // namespace compass
