// SkyClock.h — a clock and a circle showing the sky colour for the time of day.
//
// The sky colour shifts smoothly: night is dark blue, morning purple, day light blue,
// evening purple again. The circle shows a phase icon: ◐ dawn, ☀ day, ◑ sunset, ☾ night.
//
// Optimisation: update at the start of each minute rather than every second,
// since hours and minutes don't change sooner anyway.

#pragma once

#include <QColor>
#include <QTimer>
#include <QWidget>

class QLabel;

namespace compass {

// Small sky circle. A separate class so it can be drawn for any hour (tests).
class SkyDot : public QWidget
{
    Q_OBJECT

public:
    explicit SkyDot(QWidget *parent = nullptr);
    void setHour(double hour);     // 0..24, the fraction is minutes
    double hour() const { return m_hour; }

    static QColor colorAt(double hour);   // sky colour at this hour
    static QString phaseIcon(double hour);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    double m_hour = 12;
};

class SkyClock : public QWidget
{
    Q_OBJECT

public:
    explicit SkyClock(QWidget *parent = nullptr);
    void refresh();   // show the current time

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void scheduleNextMinute();

    QLabel *m_time;
    SkyDot *m_dot;
    QTimer m_timer;
};

} // namespace compass
