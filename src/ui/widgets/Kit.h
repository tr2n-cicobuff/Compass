// Kit.h — small shared UI pieces: card, checkbox, inputs and buttons in one style.
//
// Everything that was a CSS class in HTML (.card, .checkbox, .add-btn, .hint-text...)
// is created by one function here so pages don't repeat the same setup.
// Colours come from the shared stylesheet (Theme.cpp) by objectName: "Card", "AddButton", "Hint"...

#pragma once

#include <QAbstractButton>
#include <QFrame>
#include <QTimer>
#include <QToolButton>
#include <QPointer>
#include <QLabel>

class QHBoxLayout;
class QLabel;
class QLayout;
class QMouseEvent;
class QLineEdit;
class QPushButton;
class QToolButton;
class QVBoxLayout;

namespace compass::Kit {

// Square 18×18 checkbox, like .checkbox in HTML. Paints itself.
class CheckButton : public QAbstractButton
{
    Q_OBJECT

public:
    explicit CheckButton(QWidget *parent = nullptr);
    QSize sizeHint() const override { return {18, 18}; }

protected:
    void paintEvent(QPaintEvent *event) override;
};

// Base for popups (date picker, deadline list): close on an outside click,
// delete themselves on close and paint their own rounded frame (QSS does not paint
// the background of a translucent popup).
class PopupFrame : public QFrame
{
    Q_OBJECT

public:
    explicit PopupFrame(QWidget *parent = nullptr);
    // Show below a widget, centred or right-aligned to it, staying on screen.
    void showBelow(QWidget *anchor, bool alignRight = false);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QPointer<QWidget> m_anchor;   // the button the popup was opened under
};

// Card with a title: frame, UPPERCASE title, optional counter to its right.
class Card : public QFrame
{
    Q_OBJECT

public:
    explicit Card(const QString &title = QString(), QWidget *parent = nullptr);

    QVBoxLayout *body() const { return m_body; }     // content goes here
    QHBoxLayout *titleRow() const { return m_titleRow; }
    void setTitle(const QString &title);
    void setBadge(int count);                         // 0 hides the counter

private:
    QVBoxLayout *m_body;
    QWidget *m_header;
    QHBoxLayout *m_titleRow;
    QLabel *m_title;
    QLabel *m_badge;
};

// Monospace UPPERCASE letter-spaced font for card titles and labels.
QFont capsFont(int px, int weight, double spacing);

QLabel *emptyState(const QString &text, QWidget *parent = nullptr);
QLabel *hint(const QString &text, QWidget *parent = nullptr);
QLineEdit *lineEdit(const QString &placeholder, QWidget *parent = nullptr);
QPushButton *addButton(QWidget *parent = nullptr);                      // green "+"
QToolButton *linkButton(const QString &text, QWidget *parent = nullptr); // text button: "unpin", "restore now"
QToolButton *actionButton(const QString &text, const QString &tip, QWidget *parent = nullptr); // ★ → ✕
QPushButton *primaryButton(const QString &text, QWidget *parent = nullptr);  // green button: "save", "done"
QToolButton *skipButton(const QString &text, QWidget *parent = nullptr);     // underlined grey: "skip"
QLabel *fieldLabel(const QString &text, QWidget *parent = nullptr);          // label above a field: MOOD, ENERGY

// A clickable label (the "checked in: … — click to check in again" line).
class ClickableLabel : public QLabel
{
    Q_OBJECT

public:
    using QLabel::QLabel;

signals:
    void clicked();

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;
};

// A two-click "delete" button: the first click shows "sure?" (in red) for 3 seconds,
// the second confirms. No modal dialog: no reaching for another button,
// and an accidental click deletes nothing.
class ConfirmButton : public QToolButton
{
    Q_OBJECT

public:
    explicit ConfirmButton(const QString &text = QStringLiteral("delete"), QWidget *parent = nullptr);
    bool isArmed() const { return m_armed; }

signals:
    void confirmed();

private:
    void setArmed(bool armed);

    QString m_text;
    QTimer *m_timer;
    bool m_armed = false;
};

// Remove all widgets from a layout. deleteLater is safe even if the signal
// came from one of them (they are deleted after the signal finishes).
void clearLayout(QLayout *layout);

// Re-apply the stylesheet after a property change (setProperty("done", true) etc.).
void repolish(QWidget *widget);

} // namespace compass::Kit
