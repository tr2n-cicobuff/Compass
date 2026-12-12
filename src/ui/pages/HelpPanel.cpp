// HelpPanel.cpp

#include "HelpPanel.h"

#include "app/Version.h"
#include "ui/widgets/Kit.h"

#include <QLabel>

#include <QBoxLayout>

namespace compass {

namespace {

struct Topic
{
    const char *title;
    const char *text;
};

// All texts in one place: if a section changes, edit only here.
constexpr Topic kTopics[] = {
    {"home", "Built from widgets: check-in, task of the day, tasks, schedule, daily checklist, mini calendar and "
             "your own sections. \"customize home\" at the bottom changes what is shown and in which order."},
    {"tasks", "★ pins a task as the task of the day, → snoozes it until tomorrow. Give a task a date and a time to "
              "get reminders. Completed tasks disappear on their own a day later."},
    {"calendar", "Click a day to see or add tasks for that date. Days with unfinished tasks have a dot. The bell in "
                 "the header lists everything that is overdue or due now."},
    {"mood", "A quick check-in: mood, sleep and energy. The mascot reacts to the latest one. The mood page compares "
             "this week with the last and shows how often each mood came up."},
    {"schedule & checklist", "Schedule: things that repeat every week on the same day. Daily checklist: things to "
                             "do every day; the checkmarks reset by themselves each morning."},
    {"journal", "Write an entry, then flip through them like a book. Edit the open page right in place: it saves "
                "when you leave the field or stop typing for a second."},
    {"games, movies & books", "Keep what you're playing or watching now, a wishlist, and reviews with a score, a "
                              "cover and what you liked or didn't."},
    {"custom sections", "Settings → custom sections → new section. A list with your own fields (text, number, "
                        "yes/no) or a calendar where you mark days. It gets its own button in the menu."},
    {"your data", "Everything stays on this computer, in data.json in the app data folder. Export makes one file with "
                  "all data and images; import loads it back. Before an import a copy of the current data is kept."},
};

} // namespace

HelpPanel::HelpPanel(QWidget *parent)
    : QWidget(parent)
{
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(16);
    for (const Topic &t : kTopics) {
        auto *card = new Kit::Card(QLatin1String(t.title), this);
        card->body()->addWidget(Kit::hint(QLatin1String(t.text), card));
        v->addWidget(card);
    }

    // About: the version and where the app came from.
    auto *about = new Kit::Card(QStringLiteral("about"), this);
    about->setObjectName(QStringLiteral("AboutCard"));
    auto *version = new QLabel(QStringLiteral("Compass %1").arg(QLatin1String(COMPASS_VERSION)), about);
    version->setObjectName(QStringLiteral("AboutVersion"));
    about->body()->addWidget(version);
    about->body()->addWidget(Kit::hint(
        QStringLiteral("A personal desktop compass: tasks, calendar, mood, journal and your own sections. "
                       "It started as an HTML app on Tauri and was rewritten in C++ and Qt 6. "
                       "Free for non-commercial use (PolyForm Noncommercial 1.0.0)."),
        about));
    v->addWidget(about);
}

} // namespace compass
