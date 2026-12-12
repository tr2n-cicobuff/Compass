// CustomizationPanel.h — the "customization" tab in settings:
//
//   mascot          [wolf] [cat] [owl]
//   mascot color ■ ■ ■ ■ (each animal has its own set)
//   accent color    ■ × 12
//   background      ■ × 10
//   background image [choose an image]  reset
//
// Every click changes Settings through AppData right away; the window repaints without a restart.

#pragma once

#include <QWidget>

class QPushButton;
class QToolButton;

namespace compass {

class AppData;
class ChipRow;

class CustomizationPanel : public QWidget
{
    Q_OBJECT

public:
    CustomizationPanel(AppData *app, const QString &imagesDir, QWidget *parent = nullptr);

    void refresh();   // show the current settings
    // Custom background image (the button opens a file dialog and calls this; tests call it directly).
    bool setBackgroundFile(const QString &path);
    void resetBackground();

    ChipRow *mascots() const { return m_mascots; }
    ChipRow *furs() const { return m_furs; }
    ChipRow *accents() const { return m_accents; }
    ChipRow *tones() const { return m_tones; }

private:
    void fillFurs(const QString &mascot);

    AppData *m_app;
    QString m_imagesDir;
    ChipRow *m_mascots;
    ChipRow *m_furs;
    QString m_fursFor;   // which animal the fur row is currently for
    ChipRow *m_accents;
    ChipRow *m_tones;
    QPushButton *m_bgButton;
    QToolButton *m_bgReset;
};

} // namespace compass
