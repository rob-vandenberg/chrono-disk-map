# Roadmap of Chrono Disk Map

The build in steps (the owner, 11 December 2026). Every step is one new version, committed (and pushed as the
delivery level allows) when it is done. Chapter numbers refer to `SPECIFICATION.md`.

| Step | Version | What it holds | Status |
|---|---|---|---|
| Setup | 0.0.1 | The project: CMake with Qt 6, an empty main window, the `-nograb` test, documents, licence | Done |
| Requirements | 0.0.1 | `REQUIREMENTS.md` and `SPECIFICATION.md` | Done |
| 1 | 0.0.2 | Base: the mouse trail out of the specification, the owner's priorities into the requirements; the code split into a core library (no windows) and a user-interface library; the tree of folders and files in memory, compact enough for millions of files; sizes written as in 5.2 | Done |
| 2 | 0.0.3 | Partitions: the real disk partitions from the system's mount table, their labels and kinds (hard disk, solid state, removable, optical), each only at its first mount point (3.1) | Done |
| 3 | 0.0.4 | Scan: in worker threads, size and size on disk, hard links once, symbolic links not followed, partitions below entered, virtual and network file systems skipped, unreadable folders counted as unaccessible, stop, rescan of one folder, progress for a live map (chapter 4) | Done |
| 4 | 0.0.5 | Map layout: where every block goes, folder headers, minimum element size, detail levels (5.1, 5.2, chapter 7, 14.1) | Done |
| 5 | 0.0.6 | Main window: title, menu bar, toolbar with our own twelve SVG icons, view area, status bar, remembered size and place; the settings kept between runs, with their defaults (chapter 2) | Done |
| 6 | 0.0.7 | Start dialog "Choose your Space": the partition grid, "/home", "A folder", the Path row, the last path remembered, the Snapshots tab (opening a snapshot comes in step 15) (chapter 3) | Done |
| 7 | 0.0.8 | View window and map drawing: filter row, blocks with colours, borders, headers, level contrast, drop shadow and sizes; redrawn live during the scan; "full scan..." and "Ready"; a view reuses a master scan that covers its place (3.3, 5.1, 5.2) | Done |
| 8 | 0.0.9 | Mouse and navigation: hover and halo, tooltips, selection, double-click zoom with its animation, Back, Forward, Upper level, Home, Less and More detail, their keys (5.3, chapters 6, 7, 17) | Done |
| 9 | 0.0.10 | Colour styles (Flat Colors, File Classes) and the free and unaccessible space blocks (chapters 10, 11) | Done |
| Progress | 0.0.12 | The scan's progress as a bar in the status bar, "Master status: Scanning... 45%" (2.4, the owner) | Done |
| 10 | 0.1.13 | Filter: the whole grammar, filtering in the background without freezing, a filter that cannot be read turns red, "Filtering..." (chapter 8) | Done |
| 11 | 0.1.14 | Colour tags and our own right-click menu, with Move to Trash after a confirmation (chapter 9, 6.5) | Done |
| 12 | 0.1.15 | Several views and master scans: the Windows menu, tiling, cascading, maximized title, "Perform a new master scan", "Scan entire view using master scan" (chapter 12, 4.9) | Done |
| Menu | 0.1.16 | The full right-click menu: Open with, Open Terminal Here, the actions of installed programs, Compress, Extract, Send to device, Copy, Cut, Rename, Properties (6.5, the owner) | Done |
| 13 | 0.1.17 | File system changes detection, the log console, the taskbar flash after a hidden scan (4.6, 4.7, 4.8, 15.1) | Not started |
| 14 | 0.1.18 | Export: the template language, the export window with preview, the five built-in configurations, store, delete, import and export of configurations (13.1) | Not started |
| 15 | 0.1.19 | Snapshots: writing and reading `.cdmsnap`, opening one from the start dialog, by dropping it, as a view without change detection (13.2) | Not started |
| 16 | 0.1.20 | Settings window Edit > Configure: the five pages with every setting working (look reworked later, the owner) (chapter 14) | Not started |
| 17 | 0.1.21 | Command line (scan, load, filter, export, autoclose), the Help menu items, a last check of every key of chapter 17 and of the main window and map against the key captures (15.2, 15.4, chapter 17) | Not started |
| 18 | 0.0.11 | Packages: `packaging/`, `.deb` and `.rpm` (R-22); brought forward after step 9 (the owner); a version of its own, as its install rule changes `CMakeLists.txt` (code) | Done |
