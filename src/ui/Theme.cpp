// Theme.cpp

#include "Theme.h"

#include "core/Models.h"

#include <QApplication>
#include <QFontDatabase>

namespace compass::Theme {

namespace {

// Presets from the HTML version. A constexpr array sits ready in the binary,
// nothing is built at startup.
struct Preset
{
    const char *name;
    QRgb first;
    QRgb second;
};

constexpr Preset kAccents[] = {
    {"green", 0xA6D93C, 0x6B9A24},  {"mint", 0x5FD9A8, 0x3A9E77},     {"teal", 0x4ABFB0, 0x2E8A7D},
    {"blue", 0x6FA3D9, 0x4A7BB5},   {"cyan", 0x5AC4D9, 0x3B93A6},     {"lavender", 0x9A8CD9, 0x6F5FB5},
    {"purple", 0xB08AD9, 0x8A63B5}, {"pink", 0xD98AA0, 0xB5637A},     {"rose", 0xD97A9A, 0xB5537A},
    {"red", 0xD97A5A, 0xB5573A},    {"amber", 0xD9B84A, 0xB5942E},    {"gold", 0xD9C25A, 0xB59E3A},
};

// first — window background, second — card background
constexpr Preset kBackgrounds[] = {
    {"forest", 0x10160D, 0x161F10},   {"ocean", 0x0D1620, 0x101F2E}, {"plum", 0x160D1A, 0x211029},
    {"ink", 0x0A0A0A, 0x151515},      {"slate", 0x12161C, 0x181E27}, {"wine", 0x1A0D12, 0x26121A},
    {"espresso", 0x180F0A, 0x241811}, {"midnight", 0x0B0E1C, 0x111528}, {"moss", 0x141A0D, 0x1E2613},
    {"charcoal", 0x151515, 0x1F1F1F},
};

// Find a preset by name; fall back to the first one (green / forest).
template <std::size_t N>
const Preset &findPreset(const Preset (&list)[N], const QString &name)
{
    for (const Preset &p : list) {
        if (name == QLatin1String(p.name))
            return p;
    }
    return list[0];
}

// Blend two colours: t = 0 → a, t = 1 → b. This way helper colours
// (borders, active background) follow the chosen accent and background.
QColor mix(const QColor &a, const QColor &b, double t)
{
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t,
                            a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t);
}

Palette g_palette; // current palette

QString buildStyleSheet(const Palette &p)
{
    // %1, %2... are filled in below via arg(). One big stylesheet for the whole app
    // is cheaper than a separate setStyleSheet on every widget.
    return QStringLiteral(R"(
QWidget { color: %1; }
#Central { background: %2; }
#Shell, #Content { background: transparent; }
QScrollArea { background: transparent; border: none; }
QScrollBar:vertical { background: %2; width: 10px; margin: 0; }
QScrollBar::handle:vertical { background: %3; border-radius: 4px; min-height: 28px; margin: 2px; }
QScrollBar::handle:vertical:hover { background: %4; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }

#TitleBar { background: %5; border-bottom: 1px solid %6; }
#TitleBarLabel { color: %7; }
#TitleBarButton { background: transparent; border: none; color: %7; font-size: 12px; }
#TitleBarButton:hover { background: %8; color: %4; }
#TitleBarClose { background: transparent; border: none; color: %7; font-size: 12px; }
#TitleBarClose:hover { background: #B5573A; color: #FFFFFF; }

#Brand { color: %4; }
#PageTitle { color: %4; }
#Card { background: %5; border: 2px solid %6; border-radius: 10px; }
#EmptyState { color: %9; font-family: "IBM Plex Mono"; font-size: 12px; }
#ErrorText { color: #D9785A; font-family: "IBM Plex Mono"; font-size: 11px; }
QToolTip { background: %5; color: %1; border: 1px solid %3; padding: 4px; }
QDialog, QMessageBox { background: %5; }
QPushButton { background: %2; color: %1; border: 1px solid %3; border-radius: 6px; padding: 6px 14px; }
QPushButton:hover { border-color: %4; color: %4; }
QPushButton:default { border: 2px solid %4; }
)")
        .arg(p.text.name(), p.bg.name(), p.accentDark.name(), p.accent.name(), p.panel.name(),
             p.panelBorder.name(), p.muted.name(), p.activeBg.name(), p.muted2.name())
        // Next: inputs, buttons, task rows, calendar.
        // Split into logical chunks so %1, %2... are easy to match against arg().
        + QStringLiteral(R"(
QLineEdit { background: %1; border: 2px solid %2; border-radius: 8px; padding: 8px 10px; color: %3;
            selection-background-color: %4; selection-color: %5; }
QLineEdit:focus { border-color: %4; }
QLineEdit#CommentEdit { border: 1px solid %6; border-radius: 6px; padding: 4px 8px; color: %7; font-size: 12px; }
QLineEdit#CommentEdit:focus { color: %3; border-color: %8; }
QLineEdit#TimeEdit { border: 1px solid %9; border-radius: 6px; padding: 3px 2px; font-family: "IBM Plex Mono"; font-size: 11px; }
QLineEdit#TimeEdit:focus { border-color: %4; }
QLineEdit#TimeEdit[invalid="true"] { border-color: #D97A5A; }
)")
              .arg(p.bg.name(), p.panelBorder.name(), p.text.name(), p.accent.name(), p.ink.name(),
                   p.separator.name(), p.muted.name(), p.accentDark.name(), p.hoverBorder.name())
        + QStringLiteral(R"(
QPushButton#AddButton { background: %1; color: %2; border: none; border-radius: 8px; padding: 0;
                        font-size: 18px; font-weight: 700; min-width: 38px; max-width: 38px; min-height: 38px; }
QPushButton#AddButton:hover { background: %3; }
QPushButton#DateButton { background: %4; border: 1px solid %5; border-radius: 6px; color: %6; padding: 3px 7px;
                         font-family: "IBM Plex Mono"; font-size: 10px; }
QPushButton#DateButton:hover { border-color: %1; color: %1; }
QToolButton#TaskAction { background: transparent; border: none; color: %7; padding: 2px 4px; font-size: 13px; }
QToolButton#TaskAction:hover { color: %8; }
QToolButton#TaskAction[pinned="true"] { color: %1; }
QToolButton#LinkButton { background: transparent; border: none; color: %9; font-family: "IBM Plex Mono"; font-size: 11px; }
QToolButton#LinkButton:hover { color: %1; }
QPushButton#PrimaryButton { background: %1; color: %2; border: none; border-radius: 8px; padding: 10px 20px; }
QPushButton#PrimaryButton:hover { background: %3; }
QPushButton#PrimaryButton:disabled { background: %10; color: %11; }
QToolButton#SkipButton { background: transparent; border: none; color: %7; }
QToolButton#SkipButton:hover { color: %8; }
QPlainTextEdit { background: %4; border: 2px solid %12; border-radius: 8px; padding: 6px 8px; color: %8; }
QPlainTextEdit:focus { border-color: %1; }
)")
              .arg(p.accent.name(), p.ink.name(), p.accent.lighter(112).name(), p.bg.name(), p.hoverBorder.name(),
                   p.muted.name(), p.muted2.name(), p.text.name(), p.blue.name(),
                   mix(p.panel, p.accent, 0.35).name(), mix(p.panel, p.ink, 0.5).name(), p.panelBorder.name())
        + QStringLiteral(R"(
QLabel#CardTitle { color: #C4D4B4; }
QLabel#CountBadge { color: %1; background: #1A2733; border-radius: 4px; padding: 1px 7px;
                    font-family: "IBM Plex Mono"; font-size: 11px; }
QLabel#TaskText { color: %2; font-size: 13px; }
QLabel#TaskText[done="true"] { color: %3; }
QLabel#SmallText { color: %6; font-size: 13px; }
QLabel#SmallInfo { color: %3; font-family: "IBM Plex Mono"; font-size: 10px; }
QLabel#DoneLabel { color: %3; }
QLabel#Hint { background: %4; border-left: 2px solid %5; border-radius: 4px; padding: 8px 10px; color: %6; font-size: 12px; }
QFrame#DoneGroup { border-top: 1px solid %7; }
QWidget#RowLine { border-bottom: 1px solid %7; }
QFrame#MainTaskBox { background: %8; border: 2px solid %5; border-radius: 8px; }
QLabel#MainTaskText { color: %9; font-size: 14px; font-weight: 600; }
QLabel#HeaderDate { color: %6; font-family: "IBM Plex Mono"; font-size: 12px; }
QLabel#HeaderCount { color: %1; font-family: "IBM Plex Mono"; font-size: 11px; }
QLabel#UrgentDate { color: #D97A5A; font-family: "IBM Plex Mono"; font-size: 10px; }
QToolButton#CalNav { background: %4; border: 2px solid %10; border-radius: 6px; color: %6; font-size: 14px; }
QToolButton#CalNav:hover { border-color: %9; color: %9; }
QLabel#CalMonth { color: %2; }
QLabel#FieldLabel { color: #8FA07E; }
QLabel#SkyTime { color: %2; font-family: "IBM Plex Mono"; font-size: 15px; }
QLabel#SpeechBubble { color: %9; background: %8; border: 1px solid %5; border-radius: 8px; padding: 6px 10px;
                      font-family: "IBM Plex Mono"; font-size: 11px; }
QLabel#CheckinSummary { background: %4; border: 2px dashed %11; border-radius: 8px; padding: 10px 12px;
                        color: #9AAA88; font-family: "IBM Plex Mono"; font-size: 12px; }
QLabel#CheckinSummary:hover { border-color: %9; }
QLabel#ModalTitle { color: %9; font-family: "IBM Plex Mono"; font-size: 14px; }
QFrame#ModalCard { background: %12; border: 3px solid %5; border-radius: 10px; }
QFrame#WeekColumn { background: %4; border: 1px solid %13; border-radius: 8px; }
QLabel#WeekLabel { color: %6; }
QLabel#WeekValue { color: %9; font-family: "IBM Plex Mono"; font-size: 18px; }
QLabel#WeekSub { color: %3; font-size: 11px; }
QLabel#DayHeader { color: #8FA07E; border-bottom: 1px solid %13; padding-bottom: 4px; }
QLabel#PopupTitle { color: %9; }
)")
              .arg(p.blue.name(), p.text.name(), p.muted2.name(), p.bg.name(), p.accentDark.name(), p.muted.name(),
                   p.separator.name(), p.activeBg.name(), p.accent.name(), p.hoverBorder.name(),
                   p.panelBorder.name(), p.panel.name(), p.cellBorder.name())
        // Journal, projects, reviews.
        + QStringLiteral(R"(
QToolButton#LinkButton[armed="true"] { color: #D97A5A; }
QPushButton#FileButton { background: %1; border: 2px dashed %2; border-radius: 8px; padding: 9px 12px;
                         color: %3; text-align: left; font-family: "IBM Plex Mono"; font-size: 12px; }
QPushButton#FileButton:hover { border-color: %4; color: %4; }
QPushButton#FileButton[chosen="true"] { border-style: solid; color: %5; }
QFrame#ReviewCard { background: %1; border: 1px solid %6; border-radius: 8px; }
QLabel#Cover { background: %7; border: 1px solid %6; border-radius: 4px; }
QLabel#ReviewTitle { color: %5; font-size: 14px; font-weight: 600; }
QLabel#ScoreText { color: %4; font-family: "IBM Plex Mono"; font-size: 14px; font-weight: 700; }
QLabel#TypeTag { color: %8; background: %7; border-radius: 4px; padding: 1px 6px;
                 font-family: "IBM Plex Mono"; font-size: 10px; }
QLabel#ProjectName { color: %5; font-size: 14px; font-weight: 600; }
QFrame#JournalPaper { background: %1; border: 1px solid %6; border-left: 3px solid %9; border-radius: 8px; }
QLineEdit#JournalTitle { background: transparent; border: none; border-bottom: 1px dashed %6; border-radius: 0;
                         padding: 4px 0; color: %5; font-size: 15px; font-weight: 600; }
QLineEdit#JournalTitle:focus { border-bottom-color: %4; }
QPlainTextEdit#JournalText { background: transparent; border: none; padding: 2px 0; color: %5; font-size: 13px; }
QToolButton#JournalNav { background: %1; border: 2px solid %6; border-radius: 6px; color: %3; padding: 5px 12px;
                         font-family: "IBM Plex Mono"; font-size: 11px; }
QToolButton#JournalNav:hover { border-color: %4; color: %4; }
QToolButton#JournalNav:disabled { color: %10; border-color: %11; }
QToolButton#TaskAction:disabled { color: %11; }
QToolButton#TaskAction[current="true"]:disabled { color: %4; }
QLabel#ScheduleTime { color: %4; font-family: "IBM Plex Mono"; font-size: 12px; }
QCheckBox#FieldCheck { color: %5; spacing: 10px; font-size: 13px; }
QCheckBox#FieldCheck::indicator { width: 16px; height: 16px; border: 2px solid %2; border-radius: 4px; background: %1; }
QCheckBox#FieldCheck::indicator:hover { border-color: %4; }
QCheckBox#FieldCheck::indicator:checked { background: %4; border-color: %4; }
)")
              .arg(p.bg.name(), p.hoverBorder.name(), p.muted.name(), p.accent.name(), p.text.name(),
                   p.panelBorder.name(), p.panel.name(), p.blue.name(), p.accentDark.name(), p.muted2.name(),
                   p.separator.name());
}

} // namespace

void loadFonts()
{
    static const char *files[] = {
        ":/fonts/IBMPlexSans-Regular.ttf", ":/fonts/IBMPlexSans-Medium.ttf", ":/fonts/IBMPlexSans-SemiBold.ttf",
        ":/fonts/IBMPlexMono-Regular.ttf", ":/fonts/IBMPlexMono-Medium.ttf", ":/fonts/IBMPlexMono-Bold.ttf",
        ":/fonts/PressStart2P-Regular.ttf",
    };
    for (const char *f : files)
        QFontDatabase::addApplicationFont(QLatin1String(f));
}

void apply(const Settings &settings)
{
    const Preset &accent = findPreset(kAccents, settings.accent);
    const Preset &bg = findPreset(kBackgrounds, settings.bgTone);

    Palette p;
    p.accent = QColor::fromRgb(accent.first);
    p.accentDark = QColor::fromRgb(accent.second);
    p.bg = QColor::fromRgb(bg.first);
    p.panel = QColor::fromRgb(bg.second);
    p.text = QColor(0xEA, 0xEA, 0xDE);
    p.muted = QColor(0x7A, 0x8A, 0x6E);
    p.muted2 = QColor(0x5A, 0x66, 0x50);
    p.blue = QColor(0x6F, 0xA3, 0xD9);
    p.ink = QColor(0x1A, 0x1A, 0x14);
    p.danger = QColor(0xB5, 0x57, 0x3A);
    p.panelBorder = mix(p.panel, p.accentDark, 0.22);
    p.activeBg = mix(p.bg, p.accentDark, 0.12);
    p.hoverBorder = mix(p.panel, p.muted, 0.35);
    p.separator = mix(p.panel, p.accentDark, 0.1);
    p.cellBorder = mix(p.bg, p.accentDark, 0.2);
    p.warning = QColor(0xD9, 0x7A, 0x5A);
    g_palette = p;

    // The default font is set via setFont, not in the stylesheet: a font-family
    // on all QWidgets in QSS would override setFont on the logo and titles.
    QApplication::setFont(sans(13));
    qApp->setStyleSheet(buildStyleSheet(p));
}

QList<Swatch> accentSwatches()
{
    QList<Swatch> out;
    for (const Preset &p : kAccents)
        out.append({QLatin1String(p.name), QColor::fromRgb(p.first)});
    return out;
}

QList<Swatch> backgroundSwatches()
{
    QList<Swatch> out;
    for (const Preset &p : kBackgrounds)
        out.append({QLatin1String(p.name), QColor::fromRgb(p.second).lighter(260)});
    return out;
}

const Palette &palette()
{
    return g_palette;
}

QFont sans(int px, int weight)
{
    QFont f(QStringLiteral("IBM Plex Sans"));
    f.setPixelSize(px);
    f.setWeight(static_cast<QFont::Weight>(weight));
    return f;
}

QFont mono(int px, int weight)
{
    QFont f(QStringLiteral("IBM Plex Mono"));
    f.setStyleHint(QFont::Monospace);
    f.setPixelSize(px);
    f.setWeight(static_cast<QFont::Weight>(weight));
    return f;
}

QFont pixel(int px)
{
    QFont f(QStringLiteral("Press Start 2P"));
    f.setPixelSize(px);
    f.setHintingPreference(QFont::PreferNoHinting);
    f.setStyleStrategy(QFont::NoAntialias); // pixel font without blurred edges
    return f;
}

} // namespace compass::Theme
