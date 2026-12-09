// Header.h — the header above the section title.
//
// On the right: the deadline bell, the date and "open tasks: N".
// Stage 3 adds the mascot with a speech bubble (left) and the sky clock (next to the bell).

#pragma once

#include "widgets/Kit.h"

#include <QAbstractButton>
#include <QPointer>
#include <QWidget>

class QLabel;
class QVBoxLayout;

namespace compass {

class AppData;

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
    explicit Header(AppData *app, QWidget *parent = nullptr);

    // Refresh the date, counter and bell (called when tasks change and every 15 seconds).
    void refresh();

    BellButton *bell() const { return m_bell; }

private:
    AppData *m_app;
    BellButton *m_bell;
    QLabel *m_date;
    QLabel *m_count;
    QPointer<BellPanel> m_panel;   // resets itself when the panel closes and is deleted
};

} // namespace compass
