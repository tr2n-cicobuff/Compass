// CheckupDialog.cpp

#include "CheckupDialog.h"

#include "core/AppData.h"
#include "core/MoodStats.h"
#include "ui/Theme.h"
#include "ui/widgets/Chips.h"
#include "ui/widgets/Kit.h"
#include "ui/widgets/MascotWidget.h"

#include <QBoxLayout>
#include <QEvent>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QToolButton>

namespace compass {

CheckupDialog::CheckupDialog(AppData *app, QWidget *parent)
    : QWidget(parent)
    , m_app(app)
{
    setObjectName(QStringLiteral("CheckupDialog"));

    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("ModalCard"));
    card->setMaximumWidth(340);

    auto *mascot = new MascotWidget(card);
    mascot->setFromSettings(app->data().settings);

    auto *title = new QLabel(QStringLiteral("hi! quick check-in"), card);
    title->setObjectName(QStringLiteral("ModalTitle"));
    title->setAlignment(Qt::AlignCenter);

    m_sleep = new ChipRow(card);
    for (const char *s : MoodStats::kSleepOptions)
        m_sleep->addChip(QLatin1String(s), QLatin1String(s) + QStringLiteral(" h"));
    m_moods = new ChipRow(card);
    for (const MoodStats::MoodInfo &m : MoodStats::kMoods)
        m_moods->addChip(QLatin1String(m.id), QLatin1String(m.label), QColor::fromRgb(m.color));
    m_energy = new EnergyDots(card);

    auto *skip = Kit::skipButton(QStringLiteral("skip"), card);
    m_done = Kit::primaryButton(QStringLiteral("done"), card);
    connect(m_sleep, &ChipRow::selectionChanged, this, &CheckupDialog::updateDone);
    connect(m_moods, &ChipRow::selectionChanged, this, &CheckupDialog::updateDone);
    connect(skip, &QToolButton::clicked, this, &QWidget::close);
    connect(m_done, &QPushButton::clicked, this, &CheckupDialog::submit);
    updateDone();

    auto *actions = new QHBoxLayout;
    actions->addWidget(skip);
    actions->addStretch();
    actions->addWidget(m_done);

    auto *c = new QVBoxLayout(card);
    c->setContentsMargins(24, 20, 24, 24);
    c->setSpacing(0);
    c->addWidget(mascot, 0, Qt::AlignHCenter);
    c->addSpacing(8);
    c->addWidget(title);
    c->addSpacing(20);
    c->addWidget(Kit::fieldLabel(QStringLiteral("how much did you sleep?"), card));
    c->addWidget(m_sleep);
    c->addSpacing(16);
    c->addWidget(Kit::fieldLabel(QStringLiteral("mood"), card));
    c->addWidget(m_moods);
    c->addSpacing(16);
    c->addWidget(Kit::fieldLabel(QStringLiteral("energy"), card));
    c->addWidget(m_energy);
    c->addSpacing(20);
    c->addLayout(actions);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->addStretch();
    layout->addWidget(card, 0, Qt::AlignHCenter);
    layout->addStretch();

    setAttribute(Qt::WA_DeleteOnClose);
    // The overlay tracks the parent window size and always covers it fully.
    parent->installEventFilter(this);
    setGeometry(parent->rect());
    raise();
}

bool CheckupDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == parentWidget() && event->type() == QEvent::Resize)
        setGeometry(parentWidget()->rect());
    return QWidget::eventFilter(watched, event);
}

void CheckupDialog::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), QColor(8, 12, 6, 217));   // dims the main window (85%)
}

void CheckupDialog::updateDone()
{
    m_done->setEnabled(!m_sleep->selected().isEmpty() && !m_moods->selected().isEmpty());
}

void CheckupDialog::submit()
{
    const QString sleep = m_sleep->selected();
    const QString mood = m_moods->selected();
    if (sleep.isEmpty() || mood.isEmpty())
        return;
    const int energy = m_energy->value();
    m_app->modify(AppData::Checkins, [&](Data &d) {
        MoodStats::add(d, mood, energy, sleep, QString(), QDateTime::currentDateTime());
    });
    close();
}

} // namespace compass
