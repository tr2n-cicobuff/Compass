// MoodPage.cpp

#include "MoodPage.h"

#include "core/MoodStats.h"
#include "ui/widgets/Kit.h"
#include "ui/widgets/MoodWidgets.h"

#include <QBoxLayout>
#include <QLabel>
#include <QLocale>

namespace compass {

namespace {

// A "this week" / "last week" column: label, big number, line below.
QFrame *weekColumn(const QString &title, QLabel *&value, QLabel *&sub, QWidget *parent)
{
    auto *col = new QFrame(parent);
    col->setObjectName(QStringLiteral("WeekColumn"));
    auto *label = new QLabel(title, col);
    label->setObjectName(QStringLiteral("WeekLabel"));
    label->setFont(Kit::capsFont(10, QFont::Normal, 0.3));
    value = new QLabel(col);
    value->setObjectName(QStringLiteral("WeekValue"));
    sub = new QLabel(col);
    sub->setObjectName(QStringLiteral("WeekSub"));
    sub->setWordWrap(true);
    auto *l = new QVBoxLayout(col);
    l->setContentsMargins(10, 10, 10, 10);
    l->setSpacing(4);
    l->addWidget(label);
    l->addWidget(value);
    l->addWidget(sub);
    return col;
}

} // namespace

MoodPage::MoodPage(AppData *app, QWidget *parent)
    : PageBase(app, AppData::Checkins, parent)
{
    // ---- this week / last week ----
    auto *weeks = new Kit::Card(QStringLiteral("this week vs last week"), this);
    auto *row = new QHBoxLayout;
    row->setSpacing(10);
    row->addWidget(weekColumn(QStringLiteral("this week"), m_thisValue, m_thisSub, weeks));
    row->addWidget(weekColumn(QStringLiteral("last week"), m_lastValue, m_lastSub, weeks));
    weeks->body()->addLayout(row);
    weeks->body()->addSpacing(10);
    m_summary = new QLabel(weeks);
    m_summary->setObjectName(QStringLiteral("SmallText"));
    m_summary->setWordWrap(true);
    weeks->body()->addWidget(m_summary);

    // ---- frequency ----
    auto *freq = new Kit::Card(QStringLiteral("mood frequency"), this);
    m_bars = new MoodBars(freq);
    m_barsEmpty = Kit::emptyState(QStringLiteral("no mood check-ins yet"), freq);
    freq->body()->addWidget(m_bars);
    freq->body()->addWidget(m_barsEmpty);

    // ---- history ----
    auto *history = new Kit::Card(QStringLiteral("history"), this);
    m_history = new QVBoxLayout;
    m_history->setSpacing(0);
    history->body()->addLayout(m_history);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);
    layout->addWidget(weeks);
    layout->addWidget(freq);
    layout->addWidget(history);
    layout->addStretch();
}

void MoodPage::rebuild()
{
    static const QLocale english(QLocale::English, QLocale::UnitedKingdom);
    const Data &d = app()->data();

    const MoodStats::WeekCompare w = MoodStats::compareWeeks(d, QDateTime::currentDateTime());
    auto avg = [](const std::optional<double> &v) { return v ? QString::number(*v, 'f', 1) : QStringLiteral("—"); };
    m_thisValue->setText(avg(w.thisAvgEnergy));
    m_lastValue->setText(avg(w.lastAvgEnergy));
    // "1 check-in" but "0 / 2 check-ins".
    const auto sub = [](int n) {
        return QStringLiteral("average energy · %1 check-in%2").arg(n).arg(n == 1 ? "" : "s");
    };
    m_thisSub->setText(sub(w.thisCount));
    m_lastSub->setText(sub(w.lastCount));
    m_summary->setText(w.summary);

    const bool empty = d.checkins.isEmpty();
    m_bars->setVisible(!empty);
    m_barsEmpty->setVisible(empty);
    m_bars->setCounts(MoodStats::frequency(d));

    Kit::clearLayout(m_history);
    for (const MoodStats::DayGroup &g : MoodStats::history(d)) {
        auto *header = new QLabel(english.toString(g.day, QStringLiteral("dddd d MMMM")), this);
        header->setObjectName(QStringLiteral("DayHeader"));
        header->setFont(Kit::capsFont(11, QFont::Normal, 0.5));
        m_history->addWidget(header);
        m_history->addSpacing(8);
        for (const Checkin *c : g.checkins)
            m_history->addWidget(checkinLabel(*c, this));
        m_history->addSpacing(8);
    }
    if (empty)
        m_history->addWidget(Kit::emptyState(QStringLiteral("nothing here yet"), this));
}

} // namespace compass
