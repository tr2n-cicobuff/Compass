// Pages.h — the app's sections: icon, title, whether it can be hidden.
//
// One array for the whole app: the menu builds its buttons from it, the window its titles,
// and settings (stage 6) its "show section" toggles.

#pragma once

#include <QLatin1String>

namespace compass {

enum class Page {
    Home,
    Calendar,
    Tasks,
    Mood,
    Games,
    Media,
    Projects,
    Journal,
    Settings,
    Count   // not a section, the number of sections (handy for arrays)
};

constexpr int kPageCount = static_cast<int>(Page::Count);

struct PageInfo
{
    const char *key;      // name in settings (hiddenSections)
    const char *icon;     // icon character (UTF-8)
    const char *title;    // title in the menu and header
    bool hideable;        // can be hidden in settings
};

// Order matches enum Page.
inline constexpr PageInfo kPages[kPageCount] = {
    {"main", "⌂", "home", false},
    {"calendar", "▦", "calendar", true},
    {"tasks", "☑", "tasks", true},
    {"mood", "◈", "mood", true},
    {"games", "★", "games", true},
    {"media", "▶", "movies/books", true},
    {"projects", "▣", "projects", true},
    {"journal", "✎", "journal", true},
    {"settings", "⚙", "settings", false},
};

inline constexpr const PageInfo &pageInfo(Page p)
{
    return kPages[static_cast<int>(p)];
}

} // namespace compass
