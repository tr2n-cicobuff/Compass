// AutoTextEdit.h — a multi-line field that grows with its text.
//
// Like autoresize in the HTML version: the height follows the line count (including
// wrapping); the field has no scrolling of its own, the whole page scrolls.
// editingFinished: focus left the field (like QLineEdit), so the edit can be saved.

#pragma once

#include <QPlainTextEdit>

namespace compass {

class AutoTextEdit : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit AutoTextEdit(const QString &placeholder = QString(), int minLines = 2, QWidget *parent = nullptr);

signals:
    void editingFinished();

protected:
    void focusOutEvent(QFocusEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void updateHeight();

    int m_minLines;
};

} // namespace compass
