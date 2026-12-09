// MoodPage.h — the mood section: week comparison, mood frequency, history by day.

#pragma once

#include "PageBase.h"

class QLabel;
class QVBoxLayout;

namespace compass {

class MoodBars;

class MoodPage : public PageBase
{
    Q_OBJECT

public:
    explicit MoodPage(AppData *app, QWidget *parent = nullptr);

protected:
    void rebuild() override;

private:
    QLabel *m_thisValue;
    QLabel *m_thisSub;
    QLabel *m_lastValue;
    QLabel *m_lastSub;
    QLabel *m_summary;
    MoodBars *m_bars;
    QLabel *m_barsEmpty;
    QVBoxLayout *m_history;
};

} // namespace compass
