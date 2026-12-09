// TitleBar.cpp

#include "TitleBar.h"

#include "Theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QToolButton>
#include <QWindow>

namespace compass {

namespace {

QToolButton *makeButton(const QString &text, const QString &tip, const char *objectName, QWidget *parent)
{
    auto *b = new QToolButton(parent);
    b->setObjectName(QLatin1String(objectName));
    b->setText(text);
    b->setToolTip(tip);
    b->setAccessibleName(tip);
    b->setFixedSize(42, 34);
    b->setFocusPolicy(Qt::NoFocus);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

} // namespace

TitleBar::TitleBar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("TitleBar"));
    setFixedHeight(34);
    // Without this flag a plain QWidget does not paint its stylesheet background (#TitleBar { background: ... }).
    setAttribute(Qt::WA_StyledBackground);

    m_title = new QLabel(QStringLiteral("compass"), this);
    m_title->setObjectName(QStringLiteral("TitleBarLabel"));
    QFont f = Theme::mono(11);
    f.setCapitalization(QFont::AllUppercase);
    f.setLetterSpacing(QFont::AbsoluteSpacing, 0.9);
    m_title->setFont(f);

    auto *minimize = makeButton(QStringLiteral("─"), tr("minimize"), "TitleBarButton", this);
    m_max = makeButton(QStringLiteral("▢"), tr("maximize"), "TitleBarButton", this);
    auto *close = makeButton(QStringLiteral("✕"), tr("close"), "TitleBarClose", this);

    connect(minimize, &QToolButton::clicked, this, [this] { window()->showMinimized(); });
    connect(m_max, &QToolButton::clicked, this, &TitleBar::toggleMaximized);
    connect(close, &QToolButton::clicked, this, [this] { window()->close(); });

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 0, 4, 0);
    layout->setSpacing(2);
    layout->addWidget(m_title);
    layout->addStretch();
    layout->addWidget(minimize);
    layout->addWidget(m_max);
    layout->addWidget(close);
}

void TitleBar::setMaximized(bool maximized)
{
    m_max->setText(maximized ? QStringLiteral("❐") : QStringLiteral("▢"));
    m_max->setToolTip(maximized ? tr("restore") : tr("maximize"));
}

void TitleBar::toggleMaximized()
{
    QWidget *w = window();
    if (w->isMaximized())
        w->showNormal();
    else
        w->showMaximized();
}

void TitleBar::mousePressEvent(QMouseEvent *event)
{
    // Left button pressed on the bar: let the system move the window.
    if (event->button() == Qt::LeftButton && window()->windowHandle()) {
        window()->windowHandle()->startSystemMove();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        toggleMaximized();
}

} // namespace compass
