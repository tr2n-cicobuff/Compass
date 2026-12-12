// Autostart.h — starting Compass with the system.
//
//   Windows — a value in the registry key HKCU\Software\Microsoft\Windows\CurrentVersion\Run
//             (current user only, no admin rights needed);
//   Linux — the file ~/.config/autostart/compass.desktop (freedesktop standard).
//
// The app starts with --minimized and goes straight to the tray.
// The state is not stored in data.json; it is always read from the system, because the user may have
// turned autostart off in Task Manager, and the setting must not lie.

#pragma once

#include <QString>

namespace compass::Autostart {

bool isSupported();   // not on macOS yet
bool isEnabled();
bool setEnabled(bool enabled);   // false: could not write it

// Launch command: the program path and --minimized.
QString launchCommand();

} // namespace compass::Autostart
