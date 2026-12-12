// HomeEditorPage.h — "customize home": what is on the home page and in which order.
//
//   ON THE HOME PAGE        ↑ ↓ ✕ for each widget
//   ADD A WIDGET            chips for everything not on the home page yet (custom sections too)
//                           [done] — back to the home page
//
// A separate screen without a menu button, opened by a link on the home page.

#pragma once

#include "PageBase.h"

class QVBoxLayout;

namespace compass {

class ChipRow;
namespace Kit {
class Card;
}

class HomeEditorPage : public PageBase
{
    Q_OBJECT

public:
    explicit HomeEditorPage(AppData *app, QWidget *parent = nullptr);

    ChipRow *available() const { return m_available; }

signals:
    void done();

protected:
    void rebuild() override;

private:
    Kit::Card *m_current;
    QVBoxLayout *m_rows;
    Kit::Card *m_addCard;
    ChipRow *m_available = nullptr;
    QVBoxLayout *m_addBody;
};

} // namespace compass
