// CheckupDialog.h — morning check-up: sleep, mood, energy.
//
// Shown at startup if there are no check-ins today yet.
// It is an overlay on the main window rather than a separate window (dimming it, as in HTML):
// a separate dialog would look out of place next to a frameless window, and the overlay moves with it.

#pragma once

#include <QWidget>

class QPushButton;

namespace compass {

class AppData;
class ChipRow;
class EnergyDots;
class MascotWidget;

class CheckupDialog : public QWidget
{
    Q_OBJECT

public:
    // parent is the main window: the overlay covers its whole area.
    CheckupDialog(AppData *app, QWidget *parent);

    ChipRow *sleepChips() const { return m_sleep; }
    ChipRow *moodChips() const { return m_moods; }
    EnergyDots *energy() const { return m_energy; }
    QPushButton *doneButton() const { return m_done; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void updateDone();
    void submit();

    AppData *m_app;
    ChipRow *m_sleep;
    ChipRow *m_moods;
    EnergyDots *m_energy;
    QPushButton *m_done;
};

} // namespace compass
