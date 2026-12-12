#pragma once

#include <unistd.h>

// --- Version ------------------------------------------------------------
// root_mode.h 0.3.23

// --- Version history ----------------------------------------------------
// v0.3.23: Initial release

// The program runs as root (the menu entry "Chrono Disk Map (root)"): it reads every folder, but changes nothing on
// the disk, so a slip of the mouse never renames or trashes a system file
inline bool& rootModeForTests()  // a test sets it to see the program as root sees it
{
    static bool forced = false;
    return forced;
}

inline bool runsAsRoot()
{
    return geteuid() == 0 || rootModeForTests();
}
