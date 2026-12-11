# Architecture of Chrono Disk Map

1. C++ with Qt 6 Widgets, built with CMake.
2. `src/app/`: the start of the program (`main.cpp`).
5. `src/core/` (library `chrono_disk_map_core`, Qt Core only, tested without a screen): `FileTree`, the tree of one
   master scan, changed and read on the user-interface thread only (the scan's workers hand their findings to that
   thread); `NameStore`, the names' bytes in large blocks; `sizeText`, sizes as the map writes them.
3. `tests/`: the tests, run with CTest.
4. `art/chrono-disk-map.svg`: the application icon, the source of every form of it.
6. `src/core/mount_table.*`: the system's mount table, which mounts are real disk partitions (start choices, and
   which mount points a scan enters).
7. `src/core/scanner.*`, `src/core/folder_reader.*`: the master scan. Worker threads read folders and hand the
   listings over; the user-interface thread puts them into the `FileTree` a little at a time.
8. `src/core/map_layout.*`: where every block of a map goes (`layoutMap`, `MapLayout::blockAt`).
9. `src/ui/` (library `chrono_disk_map_ui`, Qt Widgets): `MainWindow`, `AppSettings` (every setting, kept with
   `QSettings`), and the icons from `art/` as Qt resources.
10. `src/ui/start_dialog.*`: the start dialog; it asks the main window for a scan (`scanRequested`).
11. `src/ui/view_manager.*`, `src/ui/view_window.*`, `src/ui/map_widget.*`, `src/ui/map_colours.*`: the views,
    their master scans, and the drawing of the map.
12. `src/core/partition_space.*`: the free and used space of a partition; `src/core/age_text.*`: ages in words.
