// CustomizationPanel.cpp

#include "CustomizationPanel.h"

#include "core/AppData.h"
#include "core/ImageStore.h"
#include "ui/MascotArt.h"
#include "ui/Theme.h"
#include "ui/widgets/Chips.h"
#include "ui/widgets/Kit.h"

#include <QBoxLayout>
#include <QFileDialog>
#include <QPushButton>
#include <QStandardPaths>
#include <QToolButton>

namespace compass {

namespace {

// Colours of the chosen animal: name and fur colour for the swatch.
template <std::size_t N>
void addFurs(ChipRow *row, const std::array<MascotArt::Fur, N> &furs)
{
    for (const MascotArt::Fur &f : furs)
        row->addChip(QLatin1String(f.name), QStringLiteral("■"), QColor::fromRgb(f.fur));
}

ChipRow *swatchRow(const QList<Theme::Swatch> &swatches, QWidget *parent)
{
    auto *row = new ChipRow(parent);
    row->setSwatches(true);
    row->setCompact(true);
    for (const Theme::Swatch &s : swatches)
        row->addChip(s.name, QStringLiteral("■"), s.color);
    return row;
}

} // namespace

CustomizationPanel::CustomizationPanel(AppData *app, const QString &imagesDir, QWidget *parent)
    : QWidget(parent)
    , m_app(app)
    , m_imagesDir(imagesDir)
{
    auto *mascotCard = new Kit::Card(QStringLiteral("mascot"), this);
    m_mascots = new ChipRow(mascotCard);
    m_mascots->addChip(QStringLiteral("wolf"), QStringLiteral("wolf"));
    m_mascots->addChip(QStringLiteral("cat"), QStringLiteral("cat"));
    m_mascots->addChip(QStringLiteral("owl"), QStringLiteral("owl"));
    m_furs = new ChipRow(mascotCard);
    m_furs->setSwatches(true);
    m_furs->setCompact(true);
    mascotCard->body()->addWidget(m_mascots);
    mascotCard->body()->addSpacing(12);
    mascotCard->body()->addWidget(Kit::fieldLabel(QStringLiteral("color"), mascotCard));
    mascotCard->body()->addSpacing(6);
    mascotCard->body()->addWidget(m_furs);
    connect(m_mascots, &ChipRow::selectionChanged, this, [this](const QString &type) {
        m_app->modify(AppData::Prefs, [&](Data &d) { d.settings.mascotType = type; });
    });

    auto *accentCard = new Kit::Card(QStringLiteral("accent color"), this);
    m_accents = swatchRow(Theme::accentSwatches(), accentCard);
    accentCard->body()->addWidget(m_accents);
    connect(m_accents, &ChipRow::selectionChanged, this, [this](const QString &name) {
        m_app->modify(AppData::Prefs, [&](Data &d) { d.settings.accent = name; });
    });

    auto *toneCard = new Kit::Card(QStringLiteral("background tone"), this);
    m_tones = swatchRow(Theme::backgroundSwatches(), toneCard);
    toneCard->body()->addWidget(m_tones);
    connect(m_tones, &ChipRow::selectionChanged, this, [this](const QString &name) {
        m_app->modify(AppData::Prefs, [&](Data &d) { d.settings.bgTone = name; });
    });

    auto *bgCard = new Kit::Card(QStringLiteral("background image"), this);
    bgCard->body()->addWidget(Kit::hint(QStringLiteral("your own picture behind everything, slightly darkened "
                                                       "so the text stays readable."),
                                        bgCard));
    m_bgButton = new QPushButton(QStringLiteral("choose an image"), bgCard);
    m_bgButton->setObjectName(QStringLiteral("FileButton"));
    m_bgButton->setCursor(Qt::PointingHandCursor);
    connect(m_bgButton, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(
            this, QStringLiteral("background image"),
            QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
            QStringLiteral("Images (*.png *.jpg *.jpeg *.webp *.bmp)"));
        if (!path.isEmpty())
            setBackgroundFile(path);
    });
    m_bgReset = Kit::linkButton(QStringLiteral("reset background"), bgCard);
    connect(m_bgReset, &QToolButton::clicked, this, &CustomizationPanel::resetBackground);
    bgCard->body()->addSpacing(8);
    bgCard->body()->addWidget(m_bgButton);
    bgCard->body()->addWidget(m_bgReset, 0, Qt::AlignLeft);

    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(16);
    v->addWidget(mascotCard);
    v->addWidget(accentCard);
    v->addWidget(toneCard);
    v->addWidget(bgCard);
    refresh();
}

void CustomizationPanel::fillFurs(const QString &mascot)
{
    if (mascot == m_fursFor)
        return;
    m_fursFor = mascot;
    // The fur row is recreated: every animal has its own set.
    auto *old = m_furs;
    m_furs = new ChipRow(old->parentWidget());
    m_furs->setSwatches(true);
    m_furs->setCompact(true);
    if (mascot == QLatin1String("cat"))
        addFurs(m_furs, MascotArt::kCatFurs);
    else if (mascot == QLatin1String("owl"))
        addFurs(m_furs, MascotArt::kOwlFurs);
    else
        addFurs(m_furs, MascotArt::kWolfFurs);
    // replaceWidget returns the old layout item; we delete it ourselves (the widget itself is deleted below).
    delete old->parentWidget()->layout()->replaceWidget(old, m_furs);
    old->hide();
    old->deleteLater();
    connect(m_furs, &ChipRow::selectionChanged, this, [this](const QString &fur) {
        m_app->modify(AppData::Prefs, [&](Data &d) {
            QString &target = d.settings.mascotType == QLatin1String("cat")   ? d.settings.catColor
                              : d.settings.mascotType == QLatin1String("owl") ? d.settings.owlColor
                                                                              : d.settings.wolfColor;
            target = fur;
        });
    });
}

void CustomizationPanel::refresh()
{
    const Settings &s = m_app->data().settings;
    m_mascots->setSelected(s.mascotType);
    fillFurs(s.mascotType);
    m_furs->setSelected(s.mascotType == QLatin1String("cat")   ? s.catColor
                        : s.mascotType == QLatin1String("owl") ? s.owlColor
                                                               : s.wolfColor);
    m_accents->setSelected(s.accent);
    m_tones->setSelected(s.bgTone);
    const bool hasBg = !s.background.isEmpty();
    m_bgButton->setText(hasBg ? QStringLiteral("change the image") : QStringLiteral("choose an image"));
    m_bgButton->setProperty("chosen", hasBg);
    Kit::repolish(m_bgButton);
    m_bgReset->setVisible(hasBg);
}

bool CustomizationPanel::setBackgroundFile(const QString &path)
{
    const QString name = ImageStore::importFile(path, m_imagesDir, ImageStore::kBackgroundWidth);
    if (name.isEmpty())
        return false;
    QString old;
    m_app->modify(AppData::Prefs, [&](Data &d) {
        old = d.settings.background;
        d.settings.background = name;
    });
    if (!old.isEmpty())
        ImageStore::remove(old, m_imagesDir);   // the previous background image is no longer needed
    return true;
}

void CustomizationPanel::resetBackground()
{
    QString old;
    m_app->modify(AppData::Prefs, [&](Data &d) {
        old = d.settings.background;
        d.settings.background.clear();
    });
    if (!old.isEmpty())
        ImageStore::remove(old, m_imagesDir);
}

} // namespace compass
