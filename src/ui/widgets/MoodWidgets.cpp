// MoodWidgets.cpp

#include "MoodWidgets.h"

#include "Chips.h"
#include "core/AppData.h"
#include "core/MoodStats.h"
#include "ui/Theme.h"

#include <QBoxLayout>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>

#include <algorithm>

namespace compass {

// ======================= checkinLabel =======================

QLabel *checkinLabel(const Checkin &c, QWidget *parent)
{
    const Theme::Palette &pal = Theme::palette();
    const MoodStats::MoodInfo *mood = MoodStats::find(c.mood);

    // Rich text: Qt understands simple HTML in a QLabel. One widget per line is cheaper
    // than separate QLabels for time, mood, sleep and energy.
    QString html = QStringLiteral("<span style=\"font-family:'IBM Plex Mono'; color:%1;\">%2</span>&nbsp;&nbsp;"
                                  "<span style=\"color:%3; font-weight:500;\">%4</span>")
                       .arg(pal.muted2.name(), c.createdAt.toString(QStringLiteral("HH:mm")),
                            MoodStats::color(c.mood).name(), mood ? QLatin1String(mood->label) : QLatin1String("?"));
    if (!c.sleep.isEmpty()) {
        html += QStringLiteral("&nbsp;&nbsp;<span style=\"font-family:'IBM Plex Mono'; font-size:11px; color:%1;\">sleep %2h</span>")
                    .arg(pal.blue.name(), c.sleep.toHtmlEscaped());
    }
    html += QStringLiteral("&nbsp;&nbsp;<span style=\"font-family:'IBM Plex Mono'; font-size:10px; color:%1;\">%2%3</span>")
                .arg(pal.accent.name(), QString(c.energy, QChar(0x25CF)), QString(5 - c.energy, QChar(0x25CB)));   // ● and ○
    if (!c.note.isEmpty()) {
        html += QStringLiteral("<br><span style=\"color:%1; font-style:italic;\">%2</span>")
                    .arg(pal.muted.name(), c.note.toHtmlEscaped());
    }

    auto *label = new QLabel(html, parent);
    label->setObjectName(QStringLiteral("CheckinRow"));
    label->setTextFormat(Qt::RichText);
    label->setWordWrap(true);
    label->setContentsMargins(0, 0, 0, 10);
    return label;
}

// ======================= MoodBars =======================

namespace {
constexpr int kBarRow = 18;     // row height
constexpr int kLabelW = 76;
constexpr int kCountW = 22;
} // namespace

MoodBars::MoodBars(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setFixedHeight(sizeHint().height());
}

void MoodBars::setCounts(const std::array<int, 8> &counts)
{
    m_counts = counts;
    update();
}

QSize MoodBars::sizeHint() const
{
    return {300, int(MoodStats::kMoods.size()) * kBarRow};
}

void MoodBars::paintEvent(QPaintEvent *)
{
    const Theme::Palette &pal = Theme::palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setFont(Theme::mono(10));

    const int maxCount = qMax(1, *std::max_element(m_counts.begin(), m_counts.end()));
    const int trackX = kLabelW + 8;
    const int trackW = width() - trackX - 8 - kCountW;

    for (std::size_t i = 0; i < MoodStats::kMoods.size(); ++i) {
        const MoodStats::MoodInfo &m = MoodStats::kMoods[i];
        const int y = int(i) * kBarRow;

        p.setPen(pal.muted);
        p.drawText(QRect(0, y, kLabelW, kBarRow - 6), Qt::AlignRight | Qt::AlignVCenter, QLatin1String(m.label));

        // Track and fill. A non-zero fill is at least 4% so it stays visible.
        const QRectF track(trackX, y + 2, trackW, 10);
        p.setPen(QPen(pal.cellBorder, 1));
        p.setBrush(pal.bg);
        p.drawRoundedRect(track, 5, 5);
        if (m_counts[i] > 0) {
            const double share = qMax(0.04, double(m_counts[i]) / maxCount);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor::fromRgb(m.color));
            p.drawRoundedRect(QRectF(track.x() + 1, track.y() + 1, (track.width() - 2) * share, track.height() - 2), 4, 4);
        }

        p.setPen(pal.muted2);
        p.drawText(QRect(trackX + trackW + 8, y, kCountW, kBarRow - 6), Qt::AlignLeft | Qt::AlignVCenter,
                   QString::number(m_counts[i]));
    }
}

// ======================= CheckinCard =======================

CheckinCard::CheckinCard(AppData *app, QWidget *parent)
    : Kit::Card(QStringLiteral("how are you right now"), parent)
    , m_app(app)
{
    m_form = new QWidget(this);
    m_moods = new ChipRow(m_form);
    for (const MoodStats::MoodInfo &m : MoodStats::kMoods)
        m_moods->addChip(QLatin1String(m.id), QLatin1String(m.label), QColor::fromRgb(m.color));
    m_energy = new EnergyDots(m_form);
    m_note = new QPlainTextEdit(m_form);
    m_note->setPlaceholderText(QStringLiteral("what's going on…"));
    m_note->setFixedHeight(58);
    m_note->setTabChangesFocus(true);
    m_save = Kit::primaryButton(QStringLiteral("save"), m_form);
    m_save->setEnabled(false);   // nothing to save without a selected mood
    connect(m_moods, &ChipRow::selectionChanged, this, [this] { m_save->setEnabled(!m_moods->selected().isEmpty()); });
    connect(m_save, &QPushButton::clicked, this, &CheckinCard::save);

    auto *f = new QVBoxLayout(m_form);
    f->setContentsMargins(0, 0, 0, 0);
    f->setSpacing(0);
    f->addWidget(Kit::fieldLabel(QStringLiteral("mood"), m_form));
    f->addWidget(m_moods);
    f->addSpacing(14);
    f->addWidget(Kit::fieldLabel(QStringLiteral("energy"), m_form));
    f->addWidget(m_energy);
    f->addSpacing(14);
    f->addWidget(Kit::fieldLabel(QStringLiteral("a short note, if you like"), m_form));
    f->addWidget(m_note);
    f->addSpacing(12);
    f->addWidget(m_save, 0, Qt::AlignLeft);

    m_summary = new Kit::ClickableLabel(this);
    m_summary->setObjectName(QStringLiteral("CheckinSummary"));
    m_summary->setTextFormat(Qt::RichText);
    m_summary->setWordWrap(true);
    m_summary->setCursor(Qt::PointingHandCursor);
    connect(m_summary, &Kit::ClickableLabel::clicked, this, &CheckinCard::expand);

    body()->addWidget(m_form);
    body()->addWidget(m_summary);
    refresh();
}

bool CheckinCard::isCollapsed() const
{
    return m_form->isHidden();
}

void CheckinCard::refresh()
{
    const QList<const Checkin *> today = MoodStats::onDay(m_app->data(), QDate::currentDate());
    const bool collapse = !today.isEmpty() && !m_forceForm;
    m_form->setVisible(!collapse);
    m_summary->setVisible(collapse);
    if (collapse) {
        const Checkin *c = today.first();
        const MoodStats::MoodInfo *m = MoodStats::find(c->mood);
        QString text = QStringLiteral("checked in: <b style=\"color:%1;\">%2</b>")
                           .arg(MoodStats::color(c->mood).name(), m ? QLatin1String(m->label) : QLatin1String("?"));
        if (!c->note.isEmpty())
            text += QStringLiteral(" · ") + c->note.toHtmlEscaped();
        text += QStringLiteral(" · click to check in again");
        m_summary->setText(text);
    }
}

void CheckinCard::expand()
{
    m_forceForm = true;
    refresh();
}

void CheckinCard::save()
{
    const QString mood = m_moods->selected();
    if (mood.isEmpty())
        return;
    const int energy = m_energy->value();
    const QString note = m_note->toPlainText();
    m_app->modify(AppData::Checkins, [&](Data &d) {
        MoodStats::add(d, mood, energy, QString(), note, QDateTime::currentDateTime());
    });

    // Reset the form for next time and collapse the card.
    m_moods->setSelected(QString());
    m_energy->setValue(3);
    m_note->clear();
    m_save->setEnabled(false);
    m_forceForm = false;
    refresh();
}

} // namespace compass
