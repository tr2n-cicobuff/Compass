// Chips.h — chip buttons (single choice) and 1–5 energy dots.
//
// ChipRow — a row of chips that wraps to the next line when it doesn't fit.
// Only one can be selected. A chip may have its own colour (moods),
// otherwise the selected one uses the accent colour.
// EnergyDots — five squares: clicking the third fills the first three.

#pragma once

#include <QAbstractButton>
#include <QColor>
#include <QList>
#include <QWidget>

namespace compass {

class ChipButton : public QAbstractButton
{
    Q_OBJECT

public:
    ChipButton(const QString &id, const QString &label, const QColor &color, QWidget *parent = nullptr);
    QString id() const { return m_id; }
    void setPadding(int horizontal) { m_padding = horizontal; updateGeometry(); }
    void setSwatch(bool swatch) { m_swatch = swatch; update(); }   // unselected ones keep their colour too
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_id;
    QColor m_color;   // invalid means accent colour
    int m_padding = 28;   // total padding left and right of the text
    bool m_swatch = false;
};

class ChipRow : public QWidget
{
    Q_OBJECT

public:
    explicit ChipRow(QWidget *parent = nullptr);

    void addChip(const QString &id, const QString &label, const QColor &color = QColor());
    // Narrow chips (scores 1–10): less padding so the row fits on one line.
    void setCompact(bool compact) { m_compact = compact; }
    // Colour swatches (picking a section colour): each chip's symbol in its own colour, even unselected.
    void setSwatches(bool swatches) { m_swatches = swatches; }
    QString selected() const { return m_selected; }
    void setSelected(const QString &id);   // an empty id clears the selection
    ChipButton *chip(const QString &id) const;

    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void selectionChanged(const QString &id);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    int doLayout(int width, bool apply) const;   // same trick as in Sidebar

    QList<ChipButton *> m_chips;
    QString m_selected;
    bool m_compact = false;
    bool m_swatches = false;
};

class EnergyDots : public QWidget
{
    Q_OBJECT

public:
    explicit EnergyDots(QWidget *parent = nullptr);
    int value() const { return m_value; }
    void setValue(int value);   // 1..5
    QRect dotRect(int n) const; // where dot number n (1..5) is, for tests
    QSize sizeHint() const override;

signals:
    void valueChanged(int value);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    int m_value = 3;
};

} // namespace compass
