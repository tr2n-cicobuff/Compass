// TaskRow.h — a single task row. Used on three pages in three styles:
//
//   Compact  — home:          [✓] text              ★ → ✕
//   Detailed — tasks section: [✓] text              ★ → ✕
//                                 added 7 December, 12:00 · due 10 December
//                                 [comment...]
//   Day      — calendar day:  [✓] text   [10 Dec] [14:30]  ✕
//
// The row never changes data itself: it only reports clicks via signals.
// connectTo(app) wires these signals to TaskLogic: one line on the page
// instead of eight identical connect calls.

#pragma once

#include "core/Models.h"

#include <QWidget>

class QLabel;
class QLineEdit;

namespace compass {

class AppData;

class TaskRow : public QWidget
{
    Q_OBJECT

public:
    enum class Style { Compact, Detailed, Day };

    TaskRow(const Task &task, Style style, bool pinned, QWidget *parent = nullptr);

    QString taskId() const { return m_id; }

    // Wire the row's controls to data: checkbox, delete, ★, →, comment, time, date.
    void connectTo(AppData *app);

signals:
    void toggleRequested(const QString &id);
    void deleteRequested(const QString &id);
    void pinRequested(const QString &id);
    void postponeRequested(const QString &id);
    void noteEdited(const QString &id, const QString &note);
    void timeEdited(const QString &id, const QTime &time);       // empty time clears it
    void dateRequested(const QString &id, QWidget *anchor);      // open the date picker under the button

private:
    void finishTimeEdit();

    QString m_id;
    QString m_note;      // previous comment text, to avoid saving when unchanged
    QTime m_time;
    QDate m_date;
    QLineEdit *m_timeEdit = nullptr;
    QLineEdit *m_comment = nullptr;
};

} // namespace compass
