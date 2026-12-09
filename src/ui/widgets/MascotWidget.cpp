// MascotWidget.cpp

#include "MascotWidget.h"

#include "core/Models.h"
#include "ui/MascotArt.h"
#include "ui/Theme.h"

#include <QPainter>

namespace compass {

namespace {

constexpr int kPixel = 7;   // on-screen size of one mascot pixel
constexpr int kBob = 3;     // how far it bobs

template <std::size_t N>
const MascotArt::Fur &findFur(const std::array<MascotArt::Fur, N> &list, const QString &name)
{
    for (const MascotArt::Fur &f : list) {
        if (name == QLatin1String(f.name))
            return f;
    }
    return list[0];
}

struct Art
{
    const MascotArt::Frame *open;
    const MascotArt::Frame *closed;
    const MascotArt::Fur *fur;
};

Art artFor(const QString &type, const QString &fur)
{
    if (type == QLatin1String("cat"))
        return {&MascotArt::kCatOpen, &MascotArt::kCatBlink, &findFur(MascotArt::kCatFurs, fur)};
    if (type == QLatin1String("owl"))
        return {&MascotArt::kOwlOpen, &MascotArt::kOwlBlink, &findFur(MascotArt::kOwlFurs, fur)};
    return {&MascotArt::kWolfOpen, &MascotArt::kWolfBlink, &findFur(MascotArt::kWolfFurs, fur)};
}

QColor colorOf(char c, const MascotArt::Fur &fur)
{
    const Theme::Palette &pal = Theme::palette();
    switch (c) {
    case '1': return QColor::fromRgb(MascotArt::kInk);
    case '2': return QColor::fromRgb(fur.fur);
    case '3': return QColor::fromRgb(fur.dark);
    case '4': return QColor::fromRgb(MascotArt::kMuzzle);
    case '5': return pal.accent;
    case '7': return QColor::fromRgb(fur.light);
    case '8': return pal.accentDark;
    case '9': return QColor::fromRgb(MascotArt::kNose);
    case 'P': return QColor::fromRgb(MascotArt::kNoseLight);
    case 'B': return QColor::fromRgb(MascotArt::kBeak);
    default: return {};   // '0' and anything unknown is transparent
    }
}

QPixmap renderFrame(const MascotArt::Frame &frame, const MascotArt::Fur &fur)
{
    const int w = int(frame[0].size());
    int h = 0;
    while (h < int(frame.size()) && !frame[h].empty())
        ++h;

    QPixmap pm(w * kPixel, h * kPixel);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const QColor color = colorOf(frame[y][x], fur);
            if (color.isValid())
                p.fillRect(x * kPixel, y * kPixel, kPixel, kPixel, color);
        }
    }
    return pm;
}

} // namespace

MascotWidget::MascotWidget(QWidget *parent)
    : QWidget(parent)
{
    setAccessibleName(QStringLiteral("mascot"));

    // Blinking: close the eyes for 180 ms every 3.2 s.
    m_blinkTimer.setInterval(3200);
    connect(&m_blinkTimer, &QTimer::timeout, this, [this] {
        m_blink = true;
        update();
        QTimer::singleShot(180, this, [this] {
            m_blink = false;
            update();
        });
    });
    // Bobbing: hop 3 px for 400 ms every 2.6 s.
    m_bobTimer.setInterval(2600);
    connect(&m_bobTimer, &QTimer::timeout, this, [this] {
        m_bob = true;
        update();
        QTimer::singleShot(400, this, [this] {
            m_bob = false;
            update();
        });
    });

    setMascot(m_type, QString());
}

void MascotWidget::setMascot(const QString &type, const QString &fur)
{
    m_type = type;
    m_fur = fur;
    rebuildFrames();
}

void MascotWidget::setFromSettings(const Settings &s)
{
    // Each animal has its own saved coat.
    const QString &fur = s.mascotType == QLatin1String("cat") ? s.catColor
                       : s.mascotType == QLatin1String("owl") ? s.owlColor
                                                               : s.wolfColor;
    setMascot(s.mascotType, fur);
}

void MascotWidget::rebuildFrames()
{
    const Art art = artFor(m_type, m_fur);
    m_open = renderFrame(*art.open, *art.fur);
    m_closed = renderFrame(*art.closed, *art.fur);
    setFixedSize(m_open.width(), m_open.height() + kBob);
    update();
}

void MascotWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.drawPixmap(0, m_bob ? 0 : kBob, m_blink ? m_closed : m_open);
}

void MascotWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    m_blinkTimer.start();
    m_bobTimer.start();
}

void MascotWidget::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);
    m_blinkTimer.stop();   // no need to blink while hidden
    m_bobTimer.stop();
}

} // namespace compass
