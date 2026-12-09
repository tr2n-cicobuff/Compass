// Header.h — the header above the section title.
//
// Left: the mascot and its phrase (changes every 9 seconds and right after a new check-in).
// Right: the sky clock, the deadline bell, the date and "open tasks: N".

#pragma once

#include "widgets/Kit.h"

#include <QAbstractButton>
#include <QPointer>
#include <QTimer>
#include <QWidget>

class QLabel;
class QVBoxLayout;

namespace compass {

class AppData;
class MascotWidget;
class Phrases;
class SkyClock;

// Bell with a red count in the corner. Paints itself.
class BellButton : public QAbstractButton
{
    Q_OBJECT

public:
    explicit BellButton(QWidget *parent = nullptr);
    void setCount(int count);
    int count() const { return m_count; }
    QSize sizeHint() const override { return {28, 24}; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    int m_count = 0;
    bool m_hover = false;
};

// Popup list of overdue tasks under the bell.
class BellPanel : public Kit::PopupFrame
{
    Q_OBJECT

public:
    explicit BellPanel(AppData *app, QWidget *parent = nullptr);

private:
    void rebuild();

    AppData *m_app;
    QVBoxLayout *m_list;
};

class Header : public QWidget
{
    Q_OBJECT

public:
    // phrases are owned by MainWindow; the header only reads them.
    Header(AppData *app, const Phrases *phrases, QWidget *parent = nullptr);

    // Refresh the date, counter and bell (called when tasks change and every 15 seconds).
    void refresh();

    BellButton *bell() const { return m_bell; }
    MascotWidget *mascot() const { return m_mascot; }
    QString bubbleText() const;
    void speak(const QString &text);   // show a phrase
    void speakAboutMood();             // phrase for today's latest mood

private:
    void onDataChanged(int parts);

    AppData *m_app;
    const Phrases *m_phrases;
    MascotWidget *m_mascot;
    QLabel *m_bubble;
    SkyClock *m_clock;
    QTimer m_bubbleTimer;
    bool m_greeted = false;
    QString m_lastCheckinId;   // used to detect a new check-in
    BellButton *m_bell;
    QLabel *m_date;
    QLabel *m_count;
    QPointer<BellPanel> m_panel;   // resets itself when the panel closes and is deleted
};

} // namespace compass
