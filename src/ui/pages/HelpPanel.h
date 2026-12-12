// HelpPanel.h — the "help" tab: one card with a short tip per section.
// Text only, no data, so it is a plain widget rather than a PageBase page.

#pragma once

#include <QWidget>

namespace compass {

class HelpPanel : public QWidget
{
    Q_OBJECT

public:
    explicit HelpPanel(QWidget *parent = nullptr);
};

} // namespace compass
