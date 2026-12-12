// Kit.cpp

#include "Kit.h"

#include "ui/Theme.h"

#include <QBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QStyle>
#include <QToolButton>

namespace compass::Kit {

// ======================= CheckButton =======================

CheckButton::CheckButton(QWidget *parent)
    : QAbstractButton(parent)
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFixedSize(18, 18);
}

void CheckButton::paintEvent(QPaintEvent *)
{
    const Theme::Palette &pal = Theme::palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF box = QRectF(rect()).adjusted(1, 1, -1, -1);
    if (isChecked()) {
        p.setPen(QPen(pal.accent, 2));
        p.setBrush(pal.accent);
    } else {
        p.setPen(QPen(underMouse() ? pal.accent : QColor(0x4A, 0x5A, 0x3E), 2));
        p.setBrush(Qt::NoBrush);
    }
    p.drawRoundedRect(box, 3, 3);
}

// ======================= PopupFrame =======================

PopupFrame::PopupFrame(QWidget *parent)
    : QFrame(parent, Qt::Popup | Qt::FramelessWindowHint)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setAttribute(Qt::WA_TranslucentBackground);   // rounded corners without a square background around them
}

void PopupFrame::showBelow(QWidget *anchor, bool alignRight)
{
    m_anchor = anchor;
    adjustSize();
    const QRect screen = anchor->screen()->availableGeometry();
    const int x = alignRight ? anchor->width() - width() : anchor->width() / 2 - width() / 2;
    QPoint pos = anchor->mapToGlobal(QPoint(x, anchor->height() + 6));
    pos.setX(qBound(screen.left() + 8, pos.x(), screen.right() - width() - 8));
    if (pos.y() + height() > screen.bottom())   // no room below — open above the widget
        pos.setY(anchor->mapToGlobal(QPoint(0, 0)).y() - height() - 6);
    move(pos);
    show();
}

void PopupFrame::paintEvent(QPaintEvent *)
{
    const Theme::Palette &pal = Theme::palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(pal.accentDark, 2));
    p.setBrush(pal.panel);
    p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 10, 10);
}

// A click outside a popup closes it, and Qt replays that click to the widget under the cursor.
// If the click was on the button that opened the popup, it would get the click and reopen it.
// WA_NoMouseReplay tells Qt not to pass the click on, so the button acts as a toggle.
void PopupFrame::mousePressEvent(QMouseEvent *event)
{
    if (m_anchor && !rect().contains(event->position().toPoint())) {
        const QRect anchorRect(m_anchor->mapToGlobal(QPoint(0, 0)), m_anchor->size());
        if (anchorRect.contains(event->globalPosition().toPoint()))
            setAttribute(Qt::WA_NoMouseReplay);
    }
    QFrame::mousePressEvent(event);
}

// ======================= Card =======================

Card::Card(const QString &title, QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("Card"));

    m_title = new QLabel(this);
    m_title->setObjectName(QStringLiteral("CardTitle"));
    m_title->setFont(capsFont(13, QFont::DemiBold, 0.8));

    m_badge = new QLabel(this);
    m_badge->setObjectName(QStringLiteral("CountBadge"));
    m_badge->hide();

    // The title row is a separate widget: for an untitled card it is hidden entirely
    // together with the spacing below it.
    m_header = new QWidget(this);
    m_titleRow = new QHBoxLayout(m_header);
    m_titleRow->setContentsMargins(0, 0, 0, 14);
    m_titleRow->setSpacing(8);
    m_title->setParent(m_header);
    m_badge->setParent(m_header);
    m_titleRow->addWidget(m_title);
    m_titleRow->addWidget(m_badge);
    m_titleRow->addStretch();

    m_body = new QVBoxLayout(this);
    m_body->setContentsMargins(18, 18, 18, 18);
    m_body->setSpacing(0);
    m_body->addWidget(m_header);

    setTitle(title);
}

void Card::setTitle(const QString &title)
{
    m_title->setText(title);
    m_header->setVisible(!title.isEmpty());
}

void Card::setBadge(int count)
{
    m_badge->setVisible(count > 0);
    m_badge->setText(QString::number(count));
}

// ======================= ConfirmButton =======================

ConfirmButton::ConfirmButton(const QString &text, QWidget *parent)
    : QToolButton(parent)
    , m_text(text)
    , m_timer(new QTimer(this))
{
    setObjectName(QStringLiteral("LinkButton"));
    setText(text);
    setAccessibleName(text);
    setCursor(Qt::PointingHandCursor);
    m_timer->setSingleShot(true);
    m_timer->setInterval(3000);
    connect(m_timer, &QTimer::timeout, this, [this] { setArmed(false); });
    connect(this, &QToolButton::clicked, this, [this] {
        if (!m_armed) {
            setArmed(true);
            return;
        }
        setArmed(false);
        emit confirmed();
    });
}

void ConfirmButton::setArmed(bool armed)
{
    m_armed = armed;
    setText(armed ? QStringLiteral("sure?") : m_text);
    setProperty("armed", armed);
    repolish(this);
    if (armed)
        m_timer->start();
    else
        m_timer->stop();
}

// ======================= helpers =======================

QFont capsFont(int px, int weight, double spacing)
{
    QFont f = Theme::mono(px, weight);
    f.setCapitalization(QFont::AllUppercase);
    f.setLetterSpacing(QFont::AbsoluteSpacing, spacing);
    return f;
}

QLabel *emptyState(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    l->setObjectName(QStringLiteral("EmptyState"));
    l->setAlignment(Qt::AlignCenter);
    l->setWordWrap(true);
    l->setContentsMargins(4, 12, 4, 12);
    return l;
}

QLabel *hint(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    l->setObjectName(QStringLiteral("Hint"));
    l->setWordWrap(true);
    return l;
}

QLineEdit *lineEdit(const QString &placeholder, QWidget *parent)
{
    auto *e = new QLineEdit(parent);
    e->setPlaceholderText(placeholder);
    e->setMinimumHeight(38);
    return e;
}

QPushButton *addButton(QWidget *parent)
{
    auto *b = new QPushButton(QStringLiteral("+"), parent);
    b->setObjectName(QStringLiteral("AddButton"));
    b->setCursor(Qt::PointingHandCursor);
    b->setAccessibleName(QStringLiteral("add"));
    return b;
}

QToolButton *linkButton(const QString &text, QWidget *parent)
{
    auto *b = new QToolButton(parent);
    b->setObjectName(QStringLiteral("LinkButton"));
    b->setText(text);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

QToolButton *actionButton(const QString &text, const QString &tip, QWidget *parent)
{
    auto *b = new QToolButton(parent);
    b->setObjectName(QStringLiteral("TaskAction"));
    b->setText(text);
    b->setToolTip(tip);
    b->setAccessibleName(tip);
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::TabFocus);
    return b;
}

QPushButton *primaryButton(const QString &text, QWidget *parent)
{
    auto *b = new QPushButton(text, parent);
    b->setObjectName(QStringLiteral("PrimaryButton"));
    b->setCursor(Qt::PointingHandCursor);
    b->setFont(Theme::mono(12, QFont::Bold));
    return b;
}

QToolButton *skipButton(const QString &text, QWidget *parent)
{
    auto *b = new QToolButton(parent);
    b->setObjectName(QStringLiteral("SkipButton"));
    b->setText(text);
    b->setAccessibleName(text);
    b->setCursor(Qt::PointingHandCursor);
    QFont f = Theme::mono(11);
    f.setUnderline(true);
    b->setFont(f);
    return b;
}

QLabel *fieldLabel(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    l->setObjectName(QStringLiteral("FieldLabel"));
    l->setFont(capsFont(11, QFont::Normal, 0.5));
    l->setContentsMargins(0, 0, 0, 8);
    return l;
}

void ClickableLabel::mouseReleaseEvent(QMouseEvent *event)
{
    QLabel::mouseReleaseEvent(event);
    if (rect().contains(event->position().toPoint()))
        emit clicked();
}

void clearLayout(QLayout *layout)
{
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *w = item->widget()) {
            w->hide();          // remove from screen immediately
            w->deleteLater();   // and delete once the current signal finishes
        } else if (QLayout *child = item->layout()) {
            clearLayout(child);
        }
        delete item;
    }
}

void repolish(QWidget *widget)
{
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

} // namespace compass::Kit
