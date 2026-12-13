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
| 13 | 0.2.17 | File system changes detection, the log console, the taskbar flash after a hidden scan (4.6, 4.7, 4.8, 15.1) | Done |
| 14 | 0.2.18 | Export: the template language, the export window with preview, the five built-in configurations, store, delete, import and export of configurations (13.1) | Done |
| 15 | 0.2.19 | Snapshots: writing and reading `.cdmsnap`, opening one from the start dialog, by dropping it, as a view without change detection (13.2) | Done |
| 16 | 0.2.20 | Settings window Edit > Configure: the five pages with every setting working (look reworked later, the owner) (chapter 14) | Done |
| 17 | 0.2.21 | Command line (scan, load, filter, export, autoclose), the Help menu items, a last check of every key of chapter 17 and of the main window and map against the key captures (15.2, 15.4, chapter 17) | Done |
| 18 | 0.0.11 | Packages: `packaging/`, `.deb` and `.rpm` (R-22); brought forward after step 9 (the owner); a version of its own, as its install rule changes `CMakeLists.txt` (code) | Done |

## The rework into a true Chrono application (the owner, 12 December 2026)

Chrono Disk Map is brought in line with the Chrono application requirements (`application-requirements.md`) (section numbers in
this table refer to it). Versions are 1.0.z from here on (the owner). Every step gets its own changelist and
"Proceed". The shared code is copied from another Chrono program, Chrono IP Scanner (the most complete Chrono program), never
rewritten (10.3). Chrono Disk Map has no Localization section (the owner, Q45).

| Step | Version | What it holds | Status |
|---|---|---|---|
| 19 | 1.0.27 | Documents: `SPECIFICATION.md` chapters 14 and 15.2, decisions 3 (menus follow the desktop) and AB (Enter presses OK), and R-23 brought in line with the requirements document; the owner's answers on the sidebar layout, Localization, the Help menu items, the toolbar icon size and translation written in | Done |
| 20 | 1.0.28 | Fonts and theme: Noto Sans 10pt and Noto Sans Mono carried in the package and used; Fusion with the program's own palette (Light, Dark, Follow the system) from one theme file; menus, dropdown lists, message boxes, Qt's own file dialogs and colour picker in the program's colours; every icon coloured from the palette; `--dark` and `--light`; no fixed colours outside the theme file (9, 14) | Done |
| 21 | 1.0.29 | Translation: every static text through `tr()` (constants through `QT_TR_NOOP`), no sentences glued from pieces, the `update_translations` step (`lupdate`, `.ts`, `.pot`), the US English translator and Qt's own translations built in, the live language switch (`showLanguage`, `showTranslated`); US English only (8) | Done |
| 22 | 1.0.30 | UI scaling: `program_scale`, `scaled_style`, `scaled_sizes`, `exact_font` copied whole; every size in the code through `scaledSize` and `whenScaled`; remembered window sizes kept at 100%; tests offscreen through `ctest` (10) | Done |
| 23 | 1.0.31 | The Settings window: Edit > Preferences... opens "Chrono Disk Map - Settings", a resizable window with the sidebar, the page look of groups in frames, and Restore Defaults, OK, Apply and Cancel; every change takes effect at once, Cancel undoes it with the "Unsaved changes" warning, Enter never presses OK; the five pages Geometry, Animation, Behavior, Look and Styles rebuilt as sections (1 to 6) | Done |
| 24 | 1.0.32 | The General section: Language, Theme and UI scaling, live, stored in the settings group `appearance` (7 to 10) | Done |
| 25 | 1.0.33 | Updates, restart and factory reset: Check for updates with Check Now, the automatic check, the update dialogs (offer, download with the SHA-256 check, PackageKit install, Restart), the one restart function, Factory reset with Delete All Settings (11, 12) | Done |
| 26 | 1.0.34 | The About window: F1 and Help > About, icon, name and version, copyright, GitHub link, Check for Update, the licence text from the package (16) | Done |
| 27 | 1.0.35 | Last check: every window measured at the 31 scales from 50% to 200%, looked at in both themes at 50%, 100% and 200%; `./build.sh` (10.7, 10.9) | Done |
| 27a | 1.0.38 | The page gaps of application-requirements.md section 4 measured from what is drawn; the Settings window 760 x 526 at 100%, General's exact fit at every scale | Done |
| 27b | 1.0.39 | The start dialog says "A folder..." (a dialog opens next) | Done |
| 27c | 1.0.40 | CMessageBox replaces every Qt message box (application-requirements.md 2.1) | Done |
| 27d | 1.0.41 | The whole slider in the named colours; theme and scaling files at their newest version (9.2, 9.3, 10.3) | Done |
| 27e | 1.0.42 | About, Export, Log console and start dialog remember their size; Properties a fixed dialog box (2.3, 2.5, 16) | Done |
| 27f | 1.0.43 | The Keyboard shortcuts section (19) | Done |
| 27g | 1.0.44 | Single instance (17) | Done |
| 27h | 1.0.45 | The toolbar tips of Less and More detail in their old wording ("Ctrl -", "Ctrl +") | Done |
| 27i | 1.0.46 | Page Up and Page Down change the Settings section, outside a number field | Done |
| 28 | 2.0.47 | Add language translations | Done |
