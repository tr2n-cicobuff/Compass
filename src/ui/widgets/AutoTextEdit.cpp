// AutoTextEdit.cpp

#include "AutoTextEdit.h"

#include <QAbstractTextDocumentLayout>
#include <QScrollBar>

namespace compass {

AutoTextEdit::AutoTextEdit(const QString &placeholder, int minLines, QWidget *parent)
    : QPlainTextEdit(parent)
    , m_minLines(minLines)
{
    setPlaceholderText(placeholder);
    setTabChangesFocus(true);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    // QPlainTextEdit measures document size in lines, and it changes with every
    // keystroke and when lines rewrap after a width change.
    connect(document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged, this,
            &AutoTextEdit::updateHeight);
    updateHeight();
}

void AutoTextEdit::updateHeight()
{
    const int lines = qMax(m_minLines, qCeil(document()->documentLayout()->documentSize().height()));
    // Everything around the text: frame and stylesheet padding (field size minus its text area).
    const int chrome = height() - viewport()->height();
    const int h = lines * fontMetrics().lineSpacing() + 2 * int(document()->documentMargin()) + chrome;
    if (h != height())
        setFixedHeight(h);
    verticalScrollBar()->setValue(0);   // all text is visible, so scrolling stays at the top
}

void AutoTextEdit::focusOutEvent(QFocusEvent *event)
{
    QPlainTextEdit::focusOutEvent(event);
    emit editingFinished();
}

void AutoTextEdit::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);
    updateHeight();
}

void AutoTextEdit::showEvent(QShowEvent *event)
{
    QPlainTextEdit::showEvent(event);
    updateHeight();   // by show time the stylesheet is applied, so frame padding is known exactly
}

} // namespace compass
