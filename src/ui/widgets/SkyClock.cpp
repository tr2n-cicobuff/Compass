// SkyClock.cpp

#include "SkyClock.h"

#include "ui/Theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QTime>

#include <cmath>

namespace compass {

namespace {

// Sky colour stops by hour (as in the HTML version), blended smoothly in between.
struct Stop
{
    double hour;
    int r, g, b;
};
constexpr Stop kStops[] = {
    {0, 20, 24, 55},    {5, 26, 30, 62},     {6, 80, 65, 130},  {8, 135, 130, 195}, {10, 120, 180, 230},
    {15, 140, 200, 240}, {17, 130, 115, 185}, {19, 100, 75, 145}, {21, 48, 40, 88},   {24, 20, 24, 55},
};

} // namespace

// ======================= SkyDot =======================

SkyDot::SkyDot(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(26, 26);
    setToolTip(QStringLiteral("sky right now"));
}

QColor SkyDot::colorAt(double hour)
{
    double h = std::fmod(hour, 24.0);
    if (h < 0)
        h += 24.0;
    for (std::size_t i = 0; i + 1 < std::size(kStops); ++i) {
        const Stop &a = kStops[i];
        const Stop &b = kStops[i + 1];
        if (h >= a.hour && h <= b.hour) {
            const double t = (h - a.hour) / (b.hour - a.hour);
            return QColor(int(std::lround(a.r + (b.r - a.r) * t)), int(std::lround(a.g + (b.g - a.g) * t)),
                          int(std::lround(a.b + (b.b - a.b) * t)));
        }
    }
    return QColor(16, 22, 30);
}

QString SkyDot::phaseIcon(double hour)
{
    if (hour >= 5 && hour < 8)
        return QStringLiteral("◐");
    if (hour >= 8 && hour < 17)
        return QStringLiteral("☀");
    if (hour >= 17 && hour < 21)
        return QStringLiteral("◑");
    return QStringLiteral("☾");
}

void SkyDot::setHour(double hour)
{
    m_hour = hour;
    update();
}

void SkyDot::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // A gradient of the real sky colours ±3.5 hours around now:
    // it shows where the day is heading, towards dawn or sunset.
    QLinearGradient g(QPointF(4, 0), QPointF(width() - 4, height()));   // diagonal, like 160deg in CSS
    constexpr int steps = 6;
    for (int i = 0; i < steps; ++i) {
        const double offset = double(i) / (steps - 1);
        g.setColorAt(offset, colorAt(m_hour - 3.5 + 7.0 * offset));
    }
    p.setPen(QPen(Theme::palette().ink, 2));
    p.setBrush(g);
    p.drawEllipse(QRectF(rect()).adjusted(1, 1, -1, -1));

    QFont f;
    f.setPixelSize(13);
    p.setFont(f);
    p.setPen(QColor(255, 255, 255, 235));
    p.drawText(rect(), Qt::AlignCenter, phaseIcon(m_hour));
}

// ======================= SkyClock =======================

SkyClock::SkyClock(QWidget *parent)
    : QWidget(parent)
{
    m_time = new QLabel(this);
    m_time->setObjectName(QStringLiteral("SkyTime"));
    m_dot = new SkyDot(this);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    layout->addWidget(m_time);
    layout->addWidget(m_dot);

    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        refresh();
        scheduleNextMinute();
    });
    refresh();
}

void SkyClock::refresh()
{
    const QTime now = QTime::currentTime();
    m_time->setText(now.toString(QStringLiteral("HH:mm")));
    m_dot->setHour(now.hour() + now.minute() / 60.0);
}

void SkyClock::scheduleNextMinute()
{
    // Milliseconds until the next minute starts (+50 ms margin).
    const QTime now = QTime::currentTime();
    m_timer.start(60000 - (now.second() * 1000 + now.msec()) + 50);
}

void SkyClock::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    refresh();
    scheduleNextMinute();
}

void SkyClock::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);
    m_timer.stop();
}

} // namespace compass
