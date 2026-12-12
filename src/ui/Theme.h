// Theme.h — colours, fonts and the app-wide stylesheet (QSS).
//
// A namespace, not a class: there is nothing to store except the current palette,
// and the functions just compute colours and build the stylesheet string.
//
// Colours come from the HTML version: --salad (accent), --bg, --panel, etc.
// Accent and background tone are chosen in settings (stage 6), so the palette
// is built from Settings rather than hard-coded.

#pragma once

#include <QColor>
#include <QList>
#include <QFont>
#include <QString>

namespace compass {
struct Settings;
}

namespace compass::Theme {

struct Palette
{
    QColor accent;       // --salad
    QColor accentDark;   // --salad-dark
    QColor bg;           // window background
    QColor panel;        // card and menu background
    QColor panelBorder;
    QColor text;
    QColor muted;
    QColor muted2;
    QColor blue;
    QColor ink;          // near black: text shadows, text on accent buttons
    QColor activeBg;     // active menu button background
    QColor hoverBorder;
    QColor danger;       // red for "close" and errors
    QColor separator;    // thin lines between rows
    QColor cellBorder;   // calendar cell border
    QColor warning;      // orange bell and red overdue dates
};

// Register fonts from resources. Once at startup, before any window is created.
void loadFonts();

// Compute the palette from settings, store it as current and apply the stylesheet app-wide.
void apply(const Settings &settings);

// Options for the customization tab: preset name and swatch colour.
struct Swatch
{
    QString name;
    QColor color;
};
QList<Swatch> accentSwatches();
QList<Swatch> backgroundSwatches();   // swatch colour: the card background, slightly lighter so it is visible

// Current palette, for self-painted widgets (menu, mascot...).
const Palette &palette();

// Ready-made fonts of the given pixel size.
QFont sans(int px, int weight = QFont::Normal);
QFont mono(int px, int weight = QFont::Normal);
QFont pixel(int px);   // Press Start 2P: logo and titles

} // namespace compass::Theme
