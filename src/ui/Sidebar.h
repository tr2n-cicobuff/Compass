// Sidebar.h — section menu in a pixel frame with vines on the sides.
//
// Two modes, as in the HTML version:
//   Vertical   — wide window: narrow column on the left, buttons stacked;
//   Horizontal — narrow window (under 700 px): menu on top, buttons in several rows.
// Buttons are placed manually in doLayout() without a QLayout: this makes it easier
// to wrap and centre rows, and the layout need not be rebuilt when the mode changes.

#pragma once

#include "Pages.h"

#include <QAbstractButton>
#include <QPixmap>
#include <QWidget>

#include <array>

namespace compass {

// One menu button. Paints itself: icon and label (side by side or stacked).
class NavButton : public QAbstractButton
{
    Q_OBJECT

public:
    NavButton(Page page, QWidget *parent = nullptr);
    // A custom section button: its own icon and name, a section id instead of a Page.
    NavButton(const QString &sectionId, const QString &icon, const QString &name, QWidget *parent = nullptr);

    Page page() const { return m_page; }
    QString sectionId() const { return m_sectionId; }
    void setVerticalLook(bool vertical);   // icon above the label or to its left

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void measure();

    Page m_page;
    QString m_sectionId;   // empty for built-in sections
    QString m_icon;
    QString m_label;
    int m_iconW = 0;    // icon and label widths, computed once in the constructor
    int m_labelW = 0;
    int m_labelH = 0;
    bool m_vertical = true;
    bool m_hover = false;
};

class Sidebar : public QWidget
{
    Q_OBJECT

public:
    enum class Mode { Vertical, Horizontal };

    explicit Sidebar(QWidget *parent = nullptr);

    void setMode(Mode mode);
    Mode mode() const { return m_mode; }

    void setCurrent(Page page);
    void setCurrentSection(const QString &sectionId);
    void setHidden(Page page, bool hidden);   // hide a section from the menu (stage 6)

    // Custom section buttons go before settings. Recreated on every call.
    struct SectionButton
    {
        QString id;
        QString icon;
        QString name;
    };
    void setSections(const QList<SectionButton> &sections);

    QSize sizeHint() const override;

signals:
    void pageRequested(compass::Page page);
    void sectionRequested(const QString &sectionId);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    int doLayout(int width, bool apply) const;  // place the buttons; returns the required height
    QList<NavButton *> ordered() const;         // menu order: built-in, custom sections, settings
    void relayout();

    std::array<NavButton *, kPageCount> m_buttons{};
    QList<NavButton *> m_sectionButtons;
    QColor m_vineColor;                 // colour the vine tiles were drawn with
    QPixmap m_vineLeft, m_vineRight;    // tile cache: redrawn only when the accent changes
    Mode m_mode = Mode::Vertical;
};

} // namespace compass
