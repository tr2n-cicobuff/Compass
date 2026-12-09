// PlaceholderPage.h — temporary placeholder page.
// In later stages each section is replaced with a real page.

#pragma once

#include <QWidget>

namespace compass {

class PlaceholderPage : public QWidget
{
    Q_OBJECT

public:
    explicit PlaceholderPage(QWidget *parent = nullptr);
};

} // namespace compass
