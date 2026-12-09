// Header.cpp

#include "Header.h"

#include "Theme.h"
#include "core/AppData.h"
#include "core/TaskLogic.h"
#include "widgets/Kit.h"

#include <QBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>

namespace compass {

namespace {

const QLocale &english()
{
    static const QLocale l(QLocale::English, QLocale::UnitedKingdom);
    return l;
}

// Bell in a 16×16 square (like the SVG in the HTML version). The path is built once.
const QPainterPath &bellPath()
{
    static const QPainterPath path = [] {
        QPainterPath p;
        p.moveTo(3.4, 9.8);
        p.lineTo(3.4, 7.2);
        p.cubicTo(3.4, 4.6, 5.4, 2.6, 8.0, 2.6);
        p.cubicTo(10.6, 2.6, 12.6, 4.6, 12.6, 7.2);
        p.lineTo(12.6, 9.8);
        p.lineTo(13.7, 11.7);
        p.lineTo(13.7, 12.5);
        p.lineTo(2.3, 12.5);
        p.lineTo(2.3, 11.7);
        p.closeSubpath();
        p.addRoundedRect(QRectF(7.1, 1.0, 1.8, 2.4), 0.9, 0.9);   // loop on top
        p.moveTo(6.1, 13.3);
        p.arcTo(QRectF(6.1, 11.4, 3.8, 3.8), 180, 180);         // clapper below
        p.closeSubpath();
        return p;
    }();
    return path;
}

} // namespace

// ======================= BellButton =======================

BellButton::BellButton(QWidget *parent)
    : QAbstractButton(parent)
{
    setCursor(Qt::PointingHandCursor);
    setFixedSize(sizeHint());
    setToolTip(QStringLiteral("deadlines"));
    setAccessibleName(QStringLiteral("deadlines"));
}

void BellButton::setCount(int count)
{
    if (count == m_count)
        return;
    m_count = count;
    update();
}

void BellButton::paintEvent(QPaintEvent *)
{
    const Theme::Palette &pal = Theme::palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Colour: orange if anything is overdue, accent on hover, muted otherwise.
    const QColor color = m_hover ? pal.accent : m_count > 0 ? QColor(0xD9, 0x92, 0x4A) : pal.muted;
    p.save();
    p.translate(4, 5);
    p.scale(15.0 / 16, 15.0 / 16);
    p.fillPath(bellPath(), color);
    p.restore();

    if (m_count > 0) {
        const QString text = m_count > 9 ? QStringLiteral("9+") : QString::number(m_count);
        QFont f = Theme::mono(9, QFont::Bold);
        p.setFont(f);
        const int w = qMax(14, p.fontMetrics().horizontalAdvance(text) + 6);
        const QRectF badge(width() - w, 0, w, 14);
        p.setPen(QPen(pal.panel, 1.5));
        p.setBrush(pal.warning);
        p.drawRoundedRect(badge, 7, 7);
        p.setPen(pal.ink);
        p.drawText(badge, Qt::AlignCenter, text);
    }
}

void BellButton::enterEvent(QEnterEvent *event)
{
    m_hover = true;
    update();
    QAbstractButton::enterEvent(event);
}

void BellButton::leaveEvent(QEvent *event)
{
    m_hover = false;
    update();
    QAbstractButton::leaveEvent(event);
}

// ======================= BellPanel =======================

BellPanel::BellPanel(AppData *app, QWidget *parent)
    : Kit::PopupFrame(parent)
    , m_app(app)
{
    setFixedWidth(260);

    auto *title = new QLabel(QStringLiteral("deadlines"), this);
    title->setObjectName(QStringLiteral("PopupTitle"));
    title->setFont(Kit::capsFont(11, QFont::Normal, 0.6));

    m_list = new QVBoxLayout;
    m_list->setSpacing(0);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(8);
    layout->addWidget(title);
    layout->addLayout(m_list);

    // While the panel is open, a checked task disappears from the list right away.
    connect(m_app, &AppData::changed, this, [this](AppData::Parts parts) {
        if (parts & AppData::Tasks)
            rebuild();
    });
    rebuild();
}

void BellPanel::rebuild()
{
    Kit::clearLayout(m_list);
    const QDateTime now = QDateTime::currentDateTime();
    const QList<const Task *> urgent = TaskLogic::urgentTasks(m_app->data(), now);
    if (urgent.isEmpty()) {
        m_list->addWidget(Kit::emptyState(QStringLiteral("no deadlines"), this));
    }
    for (const Task *t : urgent) {
        auto *row = new QWidget(this);
        row->setObjectName(QStringLiteral("RowLine"));
        row->setAttribute(Qt::WA_StyledBackground);
        auto *check = new Kit::CheckButton(row);
        check->setAccessibleName(QStringLiteral("done"));
        const QString id = t->id;
        connect(check, &QAbstractButton::clicked, m_app, [app = m_app, id] {
            app->modify(AppData::Tasks, [&](Data &d) { TaskLogic::toggleDone(d, id, QDateTime::currentDateTime()); });
        });
        auto *text = new QLabel(t->text, row);
        text->setObjectName(QStringLiteral("TaskText"));
        text->setWordWrap(true);
        QString when = t->dueDate == now.date() ? QStringLiteral("today")
                                                : english().toString(t->dueDate, QStringLiteral("d MMM"));
        if (t->dueTime.isValid())
            when += QStringLiteral(" · ") + t->dueTime.toString(QStringLiteral("HH:mm"));
        auto *date = new QLabel(when, row);
        date->setObjectName(QStringLiteral("UrgentDate"));

        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(0, 6, 0, 6);
        h->setSpacing(8);
        h->addWidget(check);
        h->addWidget(text, 1);
        h->addWidget(date);
        m_list->addWidget(row);
    }
    adjustSize();
}

// ======================= Header =======================

Header::Header(AppData *app, QWidget *parent)
    : QWidget(parent)
    , m_app(app)
{
    m_bell = new BellButton(this);
    connect(m_bell, &QAbstractButton::clicked, this, [this] {
        if (m_panel) {           // second click closes it
            m_panel->close();
            return;
        }
        m_panel = new BellPanel(m_app);
        m_panel->showBelow(m_bell, true);
    });

    m_date = new QLabel(this);
    m_date->setObjectName(QStringLiteral("HeaderDate"));
    m_date->setAlignment(Qt::AlignRight);
    m_count = new QLabel(this);
    m_count->setObjectName(QStringLiteral("HeaderCount"));
    m_count->setAlignment(Qt::AlignRight);

    auto *topRow = new QHBoxLayout;
    topRow->setSpacing(8);
    topRow->addStretch();
    topRow->addWidget(m_bell);

    auto *right = new QVBoxLayout;
    right->setSpacing(3);
    right->addLayout(topRow);
    right->addSpacing(2);
    right->addWidget(m_date);
    right->addWidget(m_count);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addStretch(1);       // space for the mascot (stage 3)
    layout->addLayout(right);

    connect(m_app, &AppData::changed, this, [this](AppData::Parts parts) {
        if (parts & AppData::Tasks)
            refresh();
    });
    refresh();
}

void Header::refresh()
{
    const QDateTime now = QDateTime::currentDateTime();
    m_date->setText(english().toString(now.date(), QStringLiteral("dddd d MMMM")));
    m_count->setText(QStringLiteral("open tasks: %1").arg(TaskLogic::notDoneCount(m_app->data())));
    m_bell->setCount(int(TaskLogic::urgentTasks(m_app->data(), now).size()));
}

} // namespace compass
