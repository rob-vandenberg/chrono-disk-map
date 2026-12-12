# <img src="art/chrono-disk-map.svg" width="40" alt=""> Chrono Disk Map

See where the space on your disk goes.

Chrono Disk Map scans a disk or a folder and draws what it holds as a map of nested blocks: the bigger the block, the
more space it takes. The largest files and folders stand out at a glance, so you find in seconds what fills your
disk. It looks at home on KDE Plasma and works on GNOME as well, on Debian, Ubuntu, Fedora, openSUSE and their
families.

## What it does

1. **Scan a disk or a folder:** choose a partition, your home folder or any folder; the map grows while the scan
   runs, and the program stays usable all the time.
2. **The map:** every folder is a block holding the blocks of what is inside it. Hover over a block to see its name,
   size and contents; double-click a folder to zoom into it.
3. **Navigation:** Back, Forward, Upper level and Home, like a file manager.
4. **Detail level:** show more or fewer levels of folders at once. The level is shown at the right of the status bar,
   and stops at the deepest folder there is.
5. **Colours:** Flat Colors, or File Classes, which colours each file by its kind (pictures, music, video, archives
   and more), so you see at once what kind of data takes the space.
6. **Free and unknown space:** show the free space of a partition, and the space the scan could not read, as blocks
   of their own.
7. **Filter:** show only what you look for, for example `*.iso`, `>1gb` or `*.jpg;>5mb`. Folder sizes then count only
   what matches.
8. **Several views:** open more views on the same scan, each with its own focus, filter and style.
9. **Changes on the disk:** files that are added, changed or removed while the program runs show in the map at once.
10. **Right-click menu:** Open, Open with, Open containing folder (your file manager opens with the item selected),
    Open Terminal Here, Copy, Cut, Copy path, Rename, Move to Trash, Compress and Extract, colour tags, Properties, and
    the actions other programs add to your file manager's menu.
11. **Colour tags:** mark elements red, yellow, green or blue to find them again.
12. **Export:** write the current view to a text file in a layout you choose, or keep a snapshot of a scan to open
    later without scanning again.
13. **Log:** when something could not be read, a small sign shows in the status bar; click it to see what. Folders
    that Linux keeps private to other accounts are not reported, because that is expected.
14. **Settings:** the look of the map, the colours, the animation and the behaviour, under Edit > Configure.

## Installing

1. The packages are made by `./build.sh` (see Building below) and placed in `dist/`:
   1. Ubuntu, Mint, Debian and their family: `chrono-disk-map-<version>-amd64.deb`
   2. Fedora, openSUSE, Red Hat and their family: `chrono-disk-map-<version>-x86_64.rpm`
2. Open the file. Your software installer (Discover on KDE, Software on GNOME) opens it; choose **Install**.
3. Two entries now appear in your application menu: **Chrono Disk Map** and **Chrono Disk Map (root)**.

To remove it, find Chrono Disk Map in Discover or Software and choose **Uninstall**.

## Running as root

Some folders can only be read by root, so a normal scan cannot see how much space they take. The menu entry
**Chrono Disk Map (root)** starts the program as root: your desktop asks for your password first. Its window title
starts with "Chrono Disk Map (root)", and Rename and Move to Trash are switched off there, so nothing is changed by
accident.

## Keyboard

| Key | Action |
|---|---|
| Ctrl+N | New view |
| Backspace | Go back |
| Shift+Backspace | Go forward |
| Ctrl+Up | Upper level |
| Ctrl+Home | Home |
| Ctrl+- / Ctrl++ | Less / more detail |
| Ctrl+T | File Classes style on/off |
| Ctrl+F | Show free space on/off |
| Ctrl+U | Show unaccessible space on/off |
| Ctrl+1 … Ctrl+4 | Tag red, yellow, green, blue |
| Ctrl+0 | Remove all tags in the view |
| Enter in the filter field | Apply the filter |
| Double-click a folder | Zoom into it |

## Command line

`chrono-disk-map [command]...`, the commands in any number and order:

1. `scan "<path>"`: opens a view scanning the path.
2. `load "<file>"`: opens a snapshot.
3. `filter "<filter>"`: applies the filter to the view opened just before it.
4. `export "<configuration>" "<file>"`: when that view's scan has finished, exports it with the named configuration.
5. `autoclose`: quits the program once every scan, filter and export the command line started is done.

Any action of yours in the window cancels the automatic export and close.

Example:

```bash
chrono-disk-map scan "/home" filter ">1gb" export "Simple file list" "big-files.txt" autoclose
```

## Building

Needs CMake and Qt 6 (Widgets, D-Bus, SVG, Test).

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

`./build.sh` builds the release program and makes the .deb and .rpm packages in `dist/`.

## Licence

GNU Affero General Public License version 3: see `LICENSE`.
