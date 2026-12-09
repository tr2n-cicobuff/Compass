# Compass

A small desktop launcher for everyday life: tasks with deadlines, a calendar, mood check-ins,
a journal, projects, game and movie/book reviews, and custom sections — with a pixel-art mascot.

Written in C++17 with Qt 6 Widgets. Everything is stored locally in one JSON file;
nothing is sent over the network.

> Personal learning project. Not intended for commercial use.

## Build

Requirements: Qt 6.4+ (Core, Gui, Widgets, Test), CMake 3.19+, a C++17 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build      # unit tests for the core library
```

Or open `CMakeLists.txt` in Qt Creator.

## Structure

- `src/core` — data model, JSON storage with debounced saving, import of old backups (no GUI, unit-tested)
- `src/ui` — frameless main window, navigation, pages
- `tests` — Qt Test unit tests
- `resources` — fonts and icons

## License

Code: [PolyForm Noncommercial 1.0.0](LICENSE).
Fonts: IBM Plex and Press Start 2P, both under the SIL Open Font License 1.1 (see `resources/fonts`).
