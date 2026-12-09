// PlaceholderPage.cpp

#include "PlaceholderPage.h"

#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>

namespace compass {

PlaceholderPage::PlaceholderPage(QWidget *parent)
    : QWidget(parent)
{
    // A card (#Card in the stylesheet) with centred grey text.
    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("Card"));

    auto *text = new QLabel(tr("This section arrives in a later stage."), card);
    text->setObjectName(QStringLiteral("EmptyState"));
    text->setAlignment(Qt::AlignCenter);
    text->setWordWrap(true);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 30, 18, 30);
    cardLayout->addWidget(text);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(card);
    layout->addStretch();
}

} // namespace compass
