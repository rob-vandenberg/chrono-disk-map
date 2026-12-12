#!/bin/bash
# --- Version ------------------------------------------------------------
# package-check.sh 0.3.23

# --- Version history ----------------------------------------------------
# v0.3.23: Initial release: the root menu entry and its starter

# The project's own package check: runs in every test container after the standard checks
set -e
test -x /usr/bin/chrono-disk-map-root || { echo "/usr/bin/chrono-disk-map-root is missing or not executable"; exit 1; }
test -f /usr/share/applications/chrono-disk-map.desktop || { echo "the normal menu entry is missing"; exit 1; }
grep -qx 'Name=Chrono Disk Map (root)' /usr/share/applications/chrono-disk-map-root.desktop \
    || { echo "the root menu entry is missing"; exit 1; }
grep -qx 'Exec=chrono-disk-map-root' /usr/share/applications/chrono-disk-map-root.desktop \
    || { echo "the root menu entry does not start chrono-disk-map-root"; exit 1; }
echo "  the root menu entry and its starter are installed"
