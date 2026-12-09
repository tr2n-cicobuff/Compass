// MascotWidget.h — a pixel mascot that blinks and bobs.
//
// Optimisation: both frames (eyes open / closed) are drawn once into QPixmaps
// and then just blitted. Frames are redrawn only when the animal,
// coat or accent colour changes. Timers run only while the widget is visible.

#pragma once

#include <QPixmap>
#include <QTimer>
#include <QWidget>

namespace compass {

struct Settings;

class MascotWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MascotWidget(QWidget *parent = nullptr);

    // type is wolf / cat / owl, fur is the coat name (grey, ginger...). Unknown values fall back to the first.
    void setMascot(const QString &type, const QString &fur);
    // Same, but the animal and coat come from user settings.
    void setFromSettings(const Settings &settings);
    QString type() const { return m_type; }

    // Redraw the frames (e.g. the accent changed — the mascot's eyes use the accent colour).
    void rebuildFrames();

    bool isBlinking() const { return m_blink; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    QString m_type = QStringLiteral("wolf");
    QString m_fur;
    QPixmap m_open;
    QPixmap m_closed;
    bool m_blink = false;
    bool m_bob = false;
    QTimer m_blinkTimer;
    QTimer m_bobTimer;
};

} // namespace compass
