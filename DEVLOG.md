# Development log of Chrono Disk Map

Append-only: one entry per finished task.

## 0.0.1 (11 December 2026)

The project is set up: CMake with Qt 6, an empty main window, the test that Qt gets `-nograb`, the documents and the
licence (AGPL-3.0).

## Requirements (11 December 2026)

`REQUIREMENTS.md` (22 requirements) and `SPECIFICATION.md` (17 chapters) written from the study of the reference
program: every screen, setting, text, key, the filter grammar and the export template language, with the differences
Linux needs.

## 0.0.2 (11 December 2026)

Step 1, the base: the mouse trail left `SPECIFICATION.md` (the owner), `REQUIREMENTS.md` R-23 holds the owner's
priorities, `PROJECT-RULES.md` approves every library the work needs. The core library `chrono_disk_map_core`
(no windows): the tree of folders and files in memory (`FileTree`, names in a `NameStore`, 64 bytes a node) and sizes
written as the map writes them (`sizeText`). Tests: `test_size_text`, `test_file_tree`.

## 0.0.3 (11 December 2026)

Step 2, partitions: `MountTable` reads `/proc/self/mountinfo`; `isRealDiskPartition` keeps the disk file systems of
`SPECIFICATION.md` 3.1.2 on a block device (and ZFS); `realDiskPartitions` gives each partition once, at its first
mount point, sorted, with its label from `/dev/disk/by-label` and its kind from `/sys/class/block`. Test:
`test_mount_table`.

## 0.0.4 (11 December 2026)

Step 3, the scan: `Scanner` reads in 2 to 8 worker threads (`readFolder`, with `statx`, never following a symbolic
link below the start place, never triggering an automount) and puts the listings into the tree on the user-interface
thread, at most 4 ms in every 10 ms. Hard links count once; real disk partitions below are entered once; virtual and
network file systems stay empty; unreadable folders are flagged and logged; a folder can be read again, stale
listings ignored; a start place may be a symbolic link. Five review rounds. `/usr` (367,703 entries): the same total
as `du`, 0.43 s with a warm cache. Test: `test_scanner`.

## 0.0.5 (11 December 2026)

Step 4, the map layout: `layoutMap` lays a focus out as a squarified treemap by size on disk, the largest first at
the top left, with "Element proportions" leaning the shapes from 1:4 to 4:1; open folders get a 13 px header and 2 px
padding; folders at the last detail level, or without room, are closed; blocks below the minimum size are not drawn,
and elements too small to ever be drawn are gathered into one rest, so a folder of many files stays cheap.
Test: `test_map_layout`.

## 0.0.6 (11 December 2026)

Step 5, the main window: the user-interface library `chrono_disk_map_ui`; `MainWindow` with the File, Edit, Windows
and Help menus, the twelve toolbar buttons in five groups with their tooltips and keys (everything but New disabled
without a view), the view area, "Master status: Ready", the size and place remembered; `AppSettings` with every
setting of chapter 14 and its default, kept in `~/.config/chrono-disk-map/`; our own 17 SVG icons in `art/`
(toolbar, partition kinds, "/home", "A folder"). Test: `test_main_window`.

## 0.0.7 (11 December 2026)

Step 6, the start dialog: `StartDialog` "Choose your Space" with the tabs "Drives or Paths" (the real disk
partitions with their kind icons and labels, "/home", "A folder"; one click fills the Path field, a double-click
scans at once; the Path row with a message box naming the path and the reason, the dialog staying open; the last path
remembered) and "Snapshots" (laid out; it works from step 15). It opens at the start, once the window is on screen,
and at New, in the middle of the view area. Three review rounds. Test: `test_start_dialog`.

## 0.0.8 (11 December 2026)

Step 7, the views and the map: `ViewManager` opens a view on the chosen place (the first maximized, later ones tiled),
reuses a master scan that covers the place, and frees a scan with its last view; `ViewWindow` holds the filter row
(the filter itself comes in step 10) and the map, with "<path> - full scan..." and "Ready"; `MapWidget` draws the
green bar, the focus header, the folders with their header strips, edges and darker background, closed folders and
files with name and size, in the colours of `map_colours` (level contrast, border contrast), again at the frame rate
while the scan runs. "Master status: Scanning..." while any scan runs. Test: `test_views`.

## 0.0.9 (11 December 2026)

Step 8, mouse and navigation: hover lightens the block under the pointer and its folders above it (the halo);
tooltips for folders ("Containing: N items", "(Double click to zoom)") and files (ages and dates by the settings),
kept open on change; a click selects (white, dark frame, drop shadow); a double-click on a folder zooms in with the
animation (DynaZoom re-arranges the blocks while it grows); Back, Forward, Upper level, Home with the folder left
selected; Less and More detail from 1 to 15; the toolbar buttons follow the active view; the mouse's side buttons go
Back and Forward. Three review rounds. Tests: `test_age_text`, `test_views`.

## 0.0.10 (11 December 2026)

Step 9, colour styles and free space: File Classes style (Ctrl+T) colours files by the class of their extension, and
files with the executable permission by the executables' class; "Show free space" (Ctrl+F) and "Show unaccessible
space" (Ctrl+U) add the blocks "Free space" and "Unknown space" when the focus is a partition's top folder (free and
used space from `statvfs`, unknown = used minus scanned); the toggles show the active view's state; new views take
the settings' defaults. Test: `test_map_layout`, `test_views`.

## 0.0.11 (11 December 2026)

Step 18, brought forward: `packaging/` (the builder image on Ubuntu 22.04 with Qt 6.10.2, the program folder with
Qt's libraries and plugins beside the program, `nfpm.yaml` for the `.deb` and `.rpm`, the desktop entry, `qt.conf`,
Qt's licence texts); the top `CMakeLists.txt` gained the install rule and `CHRONO_DISK_MAP_BUILD_TESTS`.

## 0.0.12 (11 December 2026)

The scan's progress (the owner): a scan of a partition's top folder knows its expected total (the used space of that
partition and of the real partitions mounted below it); the status bar fills from left to right in the theme's
selection colour and reads "Master status: Scanning... 45%", the text in the selected-text colour over the bar; several
scans combine; a plain folder's scan shows text only. `SPECIFICATION.md` 2.4 and 16.12. Tests: `test_scanner`,
`test_main_window`.

## 0.0.12, the application icon (11 December 2026)

`art/chrono-disk-map.svg` follows the Chrono standard (the owner): the blue rounded square, the orange clock at the
bottom right, and a simplified map of three white blocks that reads at 24 x 24 pixels.

## 0.1.13 (11 December 2026)

Step 10, the filter (chapter 8): the whole grammar of 8.6 in `src/core/filter.*`; `src/core/filter_run.*` keeps the
size, length and item count every element shows under the filter, working in 4 ms portions so the program never
freezes, the parts not yet reached drawn faded, elements a running scan adds filtered as they arrive. "filtering n%"
with a bar in the view's status and title, "Master status: Filtering...", a filter that cannot be read in red with the
last valid one kept, one "0b" block when nothing matches, bold headers for folder conditions. Version x.y became 0.1
(the owner). Tests: `test_filter`, `test_views`. On /usr (367,756 elements) a filter applied during the scan matched a
direct count exactly, with the interface never pausing more than 38 ms.

## 0.1.14 (11 December 2026)

Step 11, colour tags and the right-click menu (chapter 9, 6.5): Ctrl+1 to Ctrl+4 (1 to 4 outside the filter field)
tag or untag the selected element or the one under the pointer, Ctrl+0 (0) removes every tag in the view's focus and
below, with the "Tag Consistency Check" message while the view filters; a tag is a triangle fading from the block's
top-left corner; a folder's tag counts for everything below it in the filter, and a tag filter runs again when tags
change. The right-click menu: Open, Open containing folder, Copy path, Zoom in, Move to Trash (asks first with the
element's whole size; on success the element leaves the tree and every view on the scan, a focus inside it moves up),
the four tags and Remove tag. Tests: `test_file_tree`, `test_views` (the Trash test uses Qt's own test Trash).

## 0.1.15 (11 December 2026)

Step 12, several views and the master scans (chapter 12, 4.9): the Windows menu lists every open view by its path,
the active one checked; Tile Horizontally (one above the other) and Tile Vertically (side by side); "Perform a new
master scan" throws the tree away and scans the start place again, every view on it starting at the top and returning
to its folder once the scan has read it; "Scan entire view using master scan" reads the active view's focus folder
again, and a view inside it moves up and comes back the same way. A place the person goes to meanwhile always wins.
The owner's coloured application icon is part of this version. Tests: `test_views`.

## 0.1.16 (11 December 2026)

The full right-click menu (6.5, the owner: everything of the reference's menu that Linux supports): Open with (the
programs for the element's kind from the desktop entries and mimeapps.list, the default first, Other Application...),
Open Terminal Here, the actions installed programs add with KDE's description files, Compress and Extract Here (Ark or
File Roller), Send to device (KDE Connect), Copy and Cut for any file manager, Rename (on the disk and in the map;
a folder renamed during a scan is read again), Properties. KDE's compiled menu plugins are not offered: they cannot be
loaded with the program's own Qt. Tests: `test_desktop_files`, `test_views`.

## 0.2.17 (11 December 2026)

Step 13: file system changes detection (4.6): after a scan the scanned folders are watched with inotify; a changed
folder is read again by the worker threads and brought up to date in the tree (sizes, new and vanished elements, a
filter counting only what changed); changed blocks light up in the hover colour for a second. The log console (15.1)
with "Trash log" and "Dismiss console", popping up on an event; the limit on watches and vanished elements are
logged. The taskbar flashes after a scan that ended while the window was hidden (4.8). Tests: `test_scanner`,
`test_views`.

## 0.2.18 (11 December 2026)

Step 14: the export (13.1): the template language (every tag, the counters, the formatting and special-character
commands, `{script}`, `{nest}`, `{if}` with its six operators), block and fine sorting, the export as the view's filter
shows it, written a little at a time. The window "Chrono Disk Map - Export current view focus" with its toolbar, the
configuration list, the four edit tabs, the preview that follows every edit, and the insert menu of the template
editors. The four text configurations; store, delete, import and export of configurations (`.cdmexport`, XML). Tests:
`test_export`, `test_export_window`.

## 0.2.19 (11 December 2026)

Step 15: snapshots (13.2): `.cdmsnap`, our own binary format with a version number, holds the master scan below the
focus (names, sizes, dates, attributes, tags); written by the export's "Chrono Disk Map snapshot" configuration;
opened from the start dialog (chosen, typed or dropped) or by a drop on the main window, as a view "<path> -
Snapshot" that is never scanned again or watched. A damaged or foreign file is refused with a message and the start
dialog stays open. Tests: `test_snapshot`, `test_views`, `test_export`.

## 0.2.20 (12 December 2026)

Step 16: Edit > Configure (chapter 14): the dialog "Chrono Disk Map Configuration" with Geometry, Animation,
Behavior, Look and Styles, every slider, check box and colour, the File Classes list with add, delete, Description,
Extensions and Class color. OK stores the settings and applies them at once to every open view and scan; Cancel
forgets every change. DynaSmooth now draws fewer frames while the mouse rests. Test: `test_settings_dialog`.

## 0.2.21 (12 December 2026)

Step 17: the command line (15.4): scan and load, several of each and ";" separated paths, filter, export once the scan
and the filter are done, autoclose with exit code 1 when anything failed; anything the person does cancels the
waiting exports and the autoclose; an unknown command gives a message naming it. A relative path is taken from the
folder the program was started in. With autoclose, nothing waits for a click: a path that cannot be opened goes to
the log console and the terminal. The Help menu items stay as they are. A test presses every key of chapter 17. Tests:
`test_command_line`, `test_command_runner`, and `every_key_of_chapter_17_does_its_work` in `test_views`.

## 0.2.22 (12 December 2026)

Autoclose waits until every scan and filter the command line started has finished, also without an export (the
owner). Test: `autoclose_without_an_export_waits_for_the_scan` in `test_command_runner`.

## 0.3.23 (12 December 2026)

The log: refusals that are normal on Linux (folders of root or another user, mounts only their owner may open) are no
longer logged; an entry that cannot be looked at is named itself, and its folder counts as read. The log console never
opens by itself: a warning sign with the number of lines in the status bar opens it; "Popup log console on event" is
gone. A second menu entry "Chrono Disk Map (root)" starts the program as root through pkexec; as root the title says
so and Rename and Move to Trash are off. The start dialog missed once under root: the code has a gap if the window is
on screen before the program waits for it, but that could not be confirmed, so nothing was changed. Tests in
`test_scanner`, `test_views` and `test_settings_dialog`.

## 0.3.24 (12 December 2026)

Every folder knows how many levels lie below it. More detail stops at the deepest level below the focus (up to 15
while a scan runs) and is greyed out there; after the scan, a change on the disk or a move to a shallower focus, a
higher level comes down, so every Less detail changes the picture. The status bar shows the detail level with a
magnifying glass; its signs are 24 by 24 pixels. Tests in `test_file_tree` and `test_views`.

## 0.3.25 (12 December 2026)

Every icon is drawn by us: 21 new SVG files in `art/` (`icon-*.svg`) for the status bar, the log console, the
settings tabs, the right-click menu and the export window. None comes from the desktop's theme any more, so the root
instance shows them too. "Open with" keeps the icon of the program it starts. Test:
`every_icon_is_our_own_and_shows_without_a_desktop_theme` in `test_views`.

## 0.3.26 (12 December 2026)

"Open containing folder" asks the desktop's file manager (D-Bus `org.freedesktop.FileManager1`, `ShowItems`) to open
the folder that holds the element with the element selected, without waiting for it; when no file manager answers,
the folder opens the ordinary way (`src/ui/file_manager.{h,cpp}`). The package installs an app description with
`<pkgname>chrono-disk-map</pkgname>`, so Discover lists the program. Test:
`open_containing_folder_asks_the_file_manager_to_select_the_element` in `test_views`.

## README (12 December 2026)

`README.md` rewritten: what the program does, installing, running as root, the keys, the command line, building
and the licence. No version change.

## GitHub (12 December 2026)

The 21 icons of 0.3.25 (`art/icon-*.svg`) are now in git; `.gitignore` had kept them out, so a fresh download
could not be built. The public repository https://github.com/rob-vandenberg/chrono-disk-map is created, 0.3.26 is
pushed to it and released with its .deb and .rpm.

## 0.3.26, updated (12 December 2026)

The app description `packaging/io.github.rob_vandenberg.chrono_disk_map.metainfo.xml` links to the GitHub repository
as its homepage (the owner, Q42); `appstreamcli validate` is clean. Folded into 0.3.26 (packaging counts as
documentation), pushed with a safe force push, `./build.sh` PASSED (4 bare systems). The GitHub release 0.3.26 still
holds the packages built before the link.

## 1.0.27 (12 December 2026)

Step 19, the documents of the rework into a true Chrono application (the owner: version 1.0). `SPECIFICATION.md`
chapter 14 is now the Settings window of the Chrono application requirements (`application-requirements.md`) (Edit >
Preferences..., six top-level sections General, Geometry, Animation, Behavior, Look, Styles; Styles one page with
three groups), 15.2 and chapter 16 follow the owner's answers Q44 to Q50; `REQUIREMENTS.md` R-25; `ROADMAP.md` steps
19 to 27 (no Localization, Q45); decisions 3 and AB marked replaced.

## 1.0.28 (12 December 2026)

Step 20, fonts and theme. Noto Sans 10pt is the program's font and Noto Sans Mono the export window's, both built in;
their licence ships in the packages. The shared Chrono files (theme, theme painter, scaled style, program scale,
scaled sizes, exact font, toolbar icons, indented menus) are copied whole from Chrono IP Scanner; Fusion with the
program's own palette, Light, Dark or Follow the system, stored as `appearance/theme` (default `system`, no control
until step 24); `--dark` and `--light` for one run. Menus and dropdown lists in `menu_base`; Qt's own file dialogs
and colour picker; the start dialog's white, the green and red signs of the file classes and the red filter text
now come from the theme. Tests: `test_appearance`; `test_views` follows the danger colour. Two reviewers: nothing
real.

## 1.0.29 (12 December 2026)

Step 21, translation (US English only). The live language switch (`language_switch`, copied whole from Chrono IP
Scanner) and `cmake/ChronoDiskMapTranslations.cmake` with the `update_translations` step: `translations/` holds
`chrono-disk-map.ts`, the master `chrono-disk-map.pot` (281 texts) and `chrono-disk-map_en_US.po` with the plural
forms, built into the core library and installed at start by `installUsEnglish()`. Every text a person sees goes
through `tr()` or `QCoreApplication::translate`; counts have plural forms (ages, items, log messages); the main
window, start dialog, views, log console, map and master status set their texts again on a change of language.
Tests: `test_language_switch`; `test_age_text` and `test_views` install US English. Two reviewers: nothing real.

## 1.0.30 (12 December 2026)

Step 22, UI scaling. The shared scaling files are put to work: the scale is read at the start from
`appearance/scale` (100% by default, also for a value that is not a number), kept in `Appearance`, and every fixed
size in the windows goes through `scaledSize` and `whenScaled`. The start dialog (520 x 350 at 100%, the owner), the
export window and the log console keep their size at 100% and grow and shrink with the scale; the toolbar icons
(32 px) and status signs (24 px) are drawn again at every scale. Everything on the map scales: the element font
(exact at every 5%), headers, padding, minimum element size, the bar, text insets, shadow, tag triangles and lines.
Qt's message boxes are spaced and scaled (`window_spacing`, copied whole). Test: `test_ui_scaling`, offscreen on a
1920 x 1080 screen; looked at 50%, 100% and 200% in both themes. Two reviewers: nothing real.

## 1.0.31 (12 December 2026)

Step 23, the Settings window. Edit > "Preferences..." opens "Chrono Disk Map - Settings" (`settings_window` and
`settings_section`, copied from Chrono IP Scanner and adapted; `window_place` and `fixed_dialog` copied whole): the
sidebar with General, Geometry, Animation, Behavior, Look and Styles, none nested, and the pages as groups in frames.
Every change is shown at once in the open views; OK and Apply save it, Cancel, Esc and the close button ask with
"Unsaved changes" and Discard puts back what was saved; Restore Defaults asks and resets the page shown only; Apply is
grey until something changed; Enter never presses OK. First size 760 x 560, smallest 600 x 420, scaled and
remembered. Styles is one page of three groups, its swatches follow a change of theme; a red filter text does too
(P1). The old settings dialog is gone; the stored keys are unchanged. Closing the main window (or File > Exit) while Settings holds unsaved changes asks the same
question first. General stays empty until step 24. Test:
`test_settings_window` replaces `test_settings_dialog`. Looked at 50%, 100% and 200% in both themes.

## 1.0.32 (12 December 2026)

Step 24, Settings > General: "Language" (only "English (United States)" for now), "Theme" (Light, Dark, Follow the
system) and "UI scaling" (50% to 200% in steps of 5%, ticks every 25%, used when the slider is let go), all shown at
once and stored in `appearance` by OK and Apply; Cancel puts back what was saved. A theme asked with `--dark` or
`--light` is stored only when the person picks one (`Appearance::saveTheme` and `saveScale`). Tests: three more in
`test_settings_window`. Looked at 100% and 200% in both themes.

## 1.0.33 (12 December 2026)

Step 25, updates, restart and factory reset, copied from Chrono IP Scanner (`release_check`, `version`, `updater`,
`update_available_dialog`, `program_restart`) and adapted: the releases of `rob-vandenberg/chrono-disk-map`, the
`.deb` and `.rpm` from `/opt/chrono-disk-map`. Settings > General gets "Check for updates" (Daily to Never, Check
Now with its answer) and "Factory reset" (Delete All Settings, which deletes `~/.config/chrono-disk-map/` and starts
again). The automatic check runs 10 seconds after the start and every hour; the offer, download, PackageKit install
and Restart follow `application-requirements.md` 11; the one restart ends the event loop and a `/bin/sh` helper
starts the installed program once the old process is gone. Help > "Check for updates" checks by hand (Q59). Qt
Network is linked and the package carries Qt's TLS plugin. Tests: `test_update`, `test_release_check`,
`test_program_restart` (an old copy with a busy worker and a window that refuses to close ends, the new one starts),
the factory reset warning in `test_settings_window`. Looked at 50%, 100% and 200% in both themes.

## 1.0.34 (12 December 2026)

Step 26, the About window (`about_box`, copied from Chrono IP Scanner): Help > "About" and F1 open "About Chrono
Disk Map", a window of 640 x 480 at 100% that can be enlarged and keeps its size and place, with the measures,
fonts, colours and keyboard of `application-requirements.md` 16. The licence field shows the project's `LICENSE`,
now without hard breaks inside its sentences (the same AGPL-3.0 text, the file the package installs). Check for
Update checks by hand and answers beside itself; a found update closes the window and opens the offer. Help > "Check
for updates" is removed (Q60). Test: `test_about_box`. Looked at 50%, 100% and 200% in both themes.

## 1.0.35 (12 December 2026)

Step 27, the last check. The Settings window's first and smallest size are 760 x 600 at 100%, the title bar
included, so General shows without a scroll bar (the owner). The start dialog's place icons are 64 x 64 with a name
120 wide, cut with "…" (the owner). Every window (main window, start dialog, log console, export, properties, the six
Settings pages, About, the three update dialogs, the Unsaved changes, Restore defaults and Factory reset questions)
was opened afresh at the 31 scales from 50% to 200% in both themes and measured: controls against the size they ask,
words in full, windows following the scale, frame lines at 80% to 115%; and looked at at 50%, 100% and 200%. Fixed:
message box text above 100% wraps at the scaled width, not Qt's fixed 500 px; the Properties dialog takes its
content's height (Qt's default stopped at two thirds of the screen and squeezed it from 170%); the colour squares on
Settings > Styles are scaled once, not twice. Test: `test_start_dialog` checks the icon and name sizes.

## 1.0.36 (12 December 2026)

The Settings window's first and smallest size are 760 x 563 at 100%, the window's content only, without the title
bar (the owner). The title bar is no longer measured and counted. Test: `test_settings_window`. Looked at Settings >
General at 100% in both themes: at 563 the page shows a scroll bar and the bottom edge of the Factory reset frame is
cut at the sidebar's bottom (open with the owner).

## 1.0.37 (12 December 2026)

The Settings window's first and smallest size are 760 x 566 at 100%, content only (the owner): at 563 General was
3 pixels short and showed a scroll bar. Measured at 100% in both themes: no scroll bar, the Factory reset frame's
bottom line on the sidebar's last row. Test: `test_settings_window`.

## 1.0.38 (13 December 2026)

Every gap of a Settings page now runs between what is drawn, as application-requirements.md section 4 says: a new
column layout (`DrawnColumn`) measures the empty room inside each widget's box (by drawing it, after each layout,
since Qt draws nothing while it lays out) and places the items so that gaps A to D are exact; `DrawnGap` keeps gaps E
and F in their rows. The Settings window opens at 760 x 526 at 100%, the sum written next to `firstSize` in
`settings_window.cpp`; at other scales the smallest height is measured from General, and until the person resizes
the window it opens at that height. Measured with a probe at 50% to 200% and after live scale changes: every gap
exact at 100% and 150%, the Factory reset frame's bottom line on the sidebar's bottom row at every scale, no scroll
bar. Tests: `test_settings_window`, `test_update`. Taken in autonomous mode: the horizontal margins of a frame stand
by the controls' boxes (at 100% they draw up to their box edges); a widget with a layout of its own stands by its
box; the first heading stays on the sidebar's top line by its box; the person's own size is kept under the new key
`settings-window/chosen-size-at-full-scale` and the old key, which every close used to fill, is dropped.

## 1.0.39 (13 December 2026)

The start dialog's folder item reads "A folder...", since the folder picker opens next (the owner). The first of
the blocks that bring the program in line with application-requirements.md (the owner's changelist of 13 December;
the Localization section struck). Test: `test_start_dialog`.

## 1.0.40 (13 December 2026)

Every message box is now a `CMessageBox`, copied unchanged from the shared code (`c_message_box.h` and `.cpp`
1.0.3); `main.cpp` hands it the program's scaling and its own icons from the style. The spacing filter for Qt's
message boxes stays for the boxes Qt's own file dialogs show (the shared README, item 5). Measured: the Factory reset
question is 250 x 64 at 50 %, 500 x 128 at 100 % and 1000 x 256 at 200 %, its text wrapped alike at every scale.
Tests: `test_export_window`, `test_settings_window`, `test_update`, `test_views`, `test_start_dialog`.

## 1.0.41 (13 December 2026)

The slider is drawn whole in the named colours of application-requirements.md 9.2: `slider_groove`, the blue
`slider_fill` up to the handle, `slider_handle` with a `button_border` outline, and `slider_tick` for the tick marks
(before: only the groove, the rest Fusion's). `theme`, `theme_painter` and `scaled_style` were copied whole from
Chrono IP Scanner's newest (scaled_style 1.5.134, with "a slider as tall as its handle reaches"); `program_scale`,
`scaled_sizes` and `exact_font` were already the same. All 51 named colours now match the master table. The slider
now draws 22 pixels high, so General's exact fit is 760 x 529 at 100% (measured: the Factory reset frame level with
the sidebar at 50%, 100%, 150% and 200%; gaps C and F exact). Tests: `test_appearance`, `test_settings_window`,
`test_ui_scaling`.

## 1.0.42 (13 December 2026)

The About box, the export window and the log console keep their size (at 100%) and their place between runs, and
open centred on the main window the first time; the start dialog keeps its size and stays in the middle of the view
area (application-requirements.md 2.3). `WindowPlace`, unused until now, was reworked for it: no title bar counted,
the size stored at 100% as it hides. The About box drops its old pixel geometry. Properties is a dialog box of a
fixed size with only a close button (2.5): a `FixedDialog`, which now gives wrapped text the height it needs at the
dialog's width. Tests: `test_about_box`, `test_export_window`, `test_views`, `test_start_dialog`, `test_update`.

## 1.0.43 (13 December 2026)

Settings > Keyboard shortcuts, as application-requirements.md section 19: every action of the main window with its
keys in one list that scrolls; × removes a key at once, + opens "Press the new key" (Esc cancels, a modifier alone is
no key); a key another action has asks first, Tab and Shift+Tab are reserved. A change works at once (5.2):
Cancel puts the keys back, OK keeps them. `KeyboardShortcuts` holds the actions
and keeps only the changed keys under `keyboard-shortcuts/<id>`. Tests: `test_keyboard_shortcuts` (new),
`test_settings_window`.

## 1.0.44 (13 December 2026)

Single instance (application-requirements.md 17): a start without commands finds the running copy through a local
socket named after the user's number, asks it to come to the front and ends; the first copy listens. A start with
commands runs on its own and does not listen; root has its own number, so the root entry runs beside the person's
copy. A socket file left by a copy that crashed is taken away. `SingleInstance` in `src/app`. Tests:
`test_single_instance` (new), `test_qt_arguments`; on this machine a second start ended in 0.04 s.

## 1.0.45 (13 December 2026)

The toolbar tips of Less detail and More detail read "Less detail (Ctrl -)" and "More detail (Ctrl +)" again, as
before 1.0.43 (the owner): a key that ends in "-" or "+" stands after a space in a tip; the tips still follow the
keys of Settings > Keyboard shortcuts. `STATUS.md` brought up to date. Tests: `test_main_window`,
`test_language_switch`, `test_keyboard_shortcuts`.

## 1.0.46 (13 December 2026)

Page Up and Page Down go to the Settings section above and below, wherever the focus is in the window, sliders,
lists and dropdowns included; a number field keeps them; nothing happens at the first and the last section (the
owner). The master no longer gives Page Up and Page Down to the UI scaling slider. The window watches the keys
before the field with the focus gets them. Tests: `test_settings_window`, `test_keyboard_shortcuts`.

## 2.0.47 (13 December 2026)

Roadmap step 28: the program speaks the 13 languages of the requirements (8.2): US and UK English, Spanish,
Portuguese (Portugal), French, German, Dutch, Italian, Norwegian (Bokmål), Swedish, Finnish, Danish and Japanese.
The owner set the version to 2.0. Settings > General lists them in their own words, the language in use at the top;
a choice shows at once and Cancel puts the old one back. The first start takes the computer's language when the
program has it, else US English; Restore Defaults takes it again; an unknown stored language shows US English.
Twelve new `.po` files (texts Chrono IP Scanner has word for word are taken from it, Qt's own message box texts
from Qt), Qt's texts for Portuguese and Norwegian in `translations/qt/`, and Noto Sans JP beside the program for a
computer without a Japanese font, with its licence and the package check. Tests: `test_appearance`,
`test_language_switch` (every file loads, German and back, every word fits in every language),
`test_settings_window`; the interface tests run with the computer's language set to US English.

## 2.0.48 (13 December 2026)

Three faults the owner found in 2.0.47. (1) A discarded UI scaling came back: the Settings window was never deleted
when it closed, because its closeEvent takes every close event to ask about unsaved changes, so WA_DeleteOnClose
never acted and QDialog::done only hid it; Edit > Preferences... showed the same window again with every discarded
value, and the next touch set it again. The window is now deleted when it finishes, and opens new from what is
saved. (2) Check Now's answer stood again in a new Settings window: it now stands only after Check Now was clicked
in that window. (3) Light dots on the corners of every button above 100% UI scaling: theme_painter's RealPixels
rounded the enlarged 100% rectangle outwards, so the outline lay a pixel outside the control and its rounded
corners were cut off; it now takes the pixels where the middles of the first and last pixel land, the control's
own rectangle at every scale. Found with probes in scratchpad/. Tests: `test_settings_window`, `test_ui_scaling`,
`test_update`, `test_language_switch`, `test_about_box`, `test_appearance`.

## 2.0.49 and 2.0.50 (13 December 2026)

2.0.49: the scroll bar groove had the window's own colour, so its arrows floated on the window; it now has the
colour of lists and fields, #1a1c1f dark and #ffffff light (the owner). 2.0.50: (1) every scroll bar of the program
keeps 2 pixels of room on all four sides (the owner): the style makes it 4 pixels thicker and longer and places,
draws and hits its parts inside that room; the About box's handle keeps its place inside its own border. (2) Check
Now's answer made the Settings window 10 pixels higher and showed General's scroll bar, already in 2.0.47: the
wrapping answer was measured at a guessed width (2 lines) and its smallest height at its narrowest width (one word
on each line), so General asked for 537 pixels where 465 were shown. The answer now asks for the height its text
needs at the width it really has. Found with scratchpad/answerprobe. Tests: `test_settings_window`,
`test_ui_scaling`, `test_about_box`.
