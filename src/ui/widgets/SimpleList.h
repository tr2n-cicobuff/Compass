// SimpleList.h — a short "title (+ type) + ✕" list with an add field.
//
// One widget for three places: "now playing" in games, "now watching / reading"
// and "want to watch / read" in media. withTypes: media has a type row
// (movie, show, book...) and an "add" button; games get just a field and "+".
//
// Like TaskRow, the list never changes data itself: it emits signals and the page calls ReviewLogic.

#pragma once

#include "core/Models.h"

#include <QWidget>

class QLineEdit;
class QVBoxLayout;

namespace compass {

class ChipRow;

class SimpleList : public QWidget
{
    Q_OBJECT

public:
    SimpleList(const QString &placeholder, bool withTypes, QWidget *parent = nullptr);

    void setItems(const QList<ListItem> &items);
    QLineEdit *input() const { return m_input; }
    ChipRow *types() const { return m_types; }   // nullptr without types

signals:
    void addRequested(const QString &title, const QString &type);
    void removeRequested(const QString &id);

private:
    void submit();

    QLineEdit *m_input;
    ChipRow *m_types = nullptr;
    QVBoxLayout *m_rows;
};

} // namespace compass
