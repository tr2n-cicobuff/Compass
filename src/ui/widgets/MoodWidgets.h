// MoodWidgets.h — everything that displays mood:
//   checkinLabel — one check-in as a line (time, mood, sleep, energy, note);
//   MoodBars     — "how often each mood" bars, painted by one widget;
//   CheckinCard  — the "how are you right now" card on home: pick a mood,
//                  energy and a note → save; after a check-in it collapses into one line.

#pragma once

#include "core/Models.h"
#include "Kit.h"

#include <QWidget>

#include <array>

class QPlainTextEdit;
class QPushButton;

namespace compass {

class AppData;
class ChipRow;
class EnergyDots;

// A check-in line is one rich-text QLabel instead of five widgets.
QLabel *checkinLabel(const Checkin &checkin, QWidget *parent = nullptr);

class MoodBars : public QWidget
{
    Q_OBJECT

public:
    explicit MoodBars(QWidget *parent = nullptr);
    void setCounts(const std::array<int, 8> &counts);
    const std::array<int, 8> &counts() const { return m_counts; }
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    std::array<int, 8> m_counts{};
};

class CheckinCard : public Kit::Card
{
    Q_OBJECT

public:
    explicit CheckinCard(AppData *app, QWidget *parent = nullptr);

    // Show the form or the collapsed line depending on whether there are check-ins today.
    void refresh();
    bool isCollapsed() const;

private:
    void save();
    void expand();

    AppData *m_app;
    QWidget *m_form;
    ChipRow *m_moods;
    EnergyDots *m_energy;
    QPlainTextEdit *m_note;
    QPushButton *m_save;
    Kit::ClickableLabel *m_summary;
    bool m_forceForm = false;   // "check in again" clicked: show the form even if already checked in today
};

} // namespace compass
