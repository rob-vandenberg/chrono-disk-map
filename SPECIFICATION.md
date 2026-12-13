# Specification of Chrono Disk Map

How every screen looks and behaves, in enough detail to build it without seeing the reference program. It was
written on 11 December 2026 from 113 captures of the reference program (version 1.3.0.2) and its help texts.
`REQUIREMENTS.md` says what must be built; this file says exactly how it looks and acts.

Conventions:

1. "The program" is Chrono Disk Map. Texts in quotes are shown to the user exactly like that.
2. Sizes in pixels are sizes at 100 % UI scaling; everything, the map included, scales with the UI scaling (the owner,
   Q54). The start dialog is 520 x 350 at 100 % (the owner, Q55). Every window was measured at the 31 scales from
   50 % to 200 % in both themes (step 27): every control as large as it asks, every word in full, every window but
   the main window growing and shrinking with the scale, never past the screen.
3. Colours are given as `#rrggbb`. A colour marked "about" was measured from a capture and may be tuned by eye.
4. **[Interpretation]** marks behaviour the captures do not show directly; it is the builder's reading of the
   reference program, taken under the owner's "Proceed", and listed in `HANDOVER.md` for his review.
5. **[Linux]** marks a deliberate difference from the reference program, explained in chapter 16.
6. Every text the program shows goes through the translation call (R-25). The program is US English only until the
   translations follow; the log console's lines and the messages on the terminal are data and stay as written.
7. Every message box is a `CMessageBox`, the shared message box of the Chrono programs (application-requirements.md
   2.1): it scales completely with the UI scaling, its text wrapping at 500 pixels at 100 %, and shows the program's
   own icons. Only the message boxes Qt's own dialogs show are Qt's, spaced by the program.
8. Every window but the main window keeps its size (at 100 %) and its place between runs, and opens the first time
   centred on the main window (application-requirements.md 2.3): Settings, About, the export window and the log
   console. The start dialog keeps its size, and stands in the middle of the view area (chapter 3).

## 1. Words

1. **Element**: a file, a folder, or a special block (free space, unaccessible space).
2. **Master scan**: one scan of one start place, shared by every view on that place or a place below it.
3. **View**: one map window. It shows one folder of a master scan, its **focus**, with everything below it.
4. **Level**: the depth of an element below the focus; the focus's own children are level 1.

## 2. The main window

1. Title: "Chrono Disk Map 0.0.1" (name and version). When the active view is maximized, its title is added in
   brackets: "Chrono Disk Map 0.0.1 - [/home - Ready]".
2. From top to bottom: the menu bar, the toolbar, the view area (an MDI area: views are child windows inside it),
   the status bar.
3. With no view open, the view area is plain window grey and the start dialog floats in its middle (chapter 3).
4. Status bar, left: "Master status: Ready", or "Master status: Scanning..." while any master scan runs, or
   "Master status: Filtering..." while any view re-filters. A size grip at the right. **[Linux]** While a scan of a
   partition's top folder runs (for example "/"), the status bar fills from left to right with a bar in the theme's
   `highlight` colour, by the space scanned against the used space of that partition and of the real
   partitions mounted below it, and the text gives the share: "Master status: Scanning... 45%". The text is drawn in
   the selected-text colour over the bar and in the normal colour beyond it. Several running scans show their
   combined share. A scan of a plain folder, whose total is unknown until it ends, shows the text only. The share
   stays below 100 % while the scan runs, as the used space also holds what no scan reaches (the owner, 11 December
   2026).
5. The window remembers its size, position and maximized state between runs.
6. One copy runs per person (application-requirements.md 17): a start while the program already runs brings the
   running copy to the front, out of a minimized state, and ends. A start with commands on the command line
   (chapter 15) runs on its own, and so does the root entry (R-24), which counts apart from the person's own copy.

### 2.1 The menu bar

1. **File**: "New" (Ctrl+N) / separator / "Export to file" / separator / "Exit".
2. **Edit**: "Preferences..." (chapter 14).
3. **Windows**: "Show Log Console" / separator / "Tile Horizontally", "Tile Vertically", "Cascade", "Minimize All",
   "Close" / separator / one item per open view, named by its path, the active one checked.
4. **Help**: "Support website", "About" (chapter 15.2).
5. When a view is maximized, its minimize, restore and close buttons sit at the right end of the menu bar.
6. Items that need a view ("Export to file", the view items of Windows) are disabled when no view is open.

### 2.2 The toolbar

Twelve buttons of 32 x 32 pixel icons, in five groups divided by separators. Each has a tooltip with its name and
key. Disabled buttons are drawn in grey. Icons are our own SVG files in `art/` (rule G-51 for the application icon).
Every icon of the program, in every window, menu and the status bar, is drawn by us; none comes from the desktop's
icon theme, so they show the same as root and under every theme (the owner, 12 December 2026). The one exception:
"Open with" and the desktop's service-menu actions show the icon of the program they start.

| # | Tooltip text | Key | Icon idea (our own drawing) | Kind |
|---|---|---|---|---|
| 1 | "New view (Ctrl+N)" | Ctrl+N | a window with a green plus | button |
| 2 | "Go back (Backspace)" | Backspace | a round arrow pointing left; grey when disabled, green when enabled | button |
| 3 | "Go forward (Shift+Backspace)" | Shift+Backspace | the same, pointing right | button |
| 4 | "Upper level (Ctrl+Up)" | Ctrl+Up | a folder with a green arrow up | button |
| 5 | "Home (Ctrl+Home)" | Ctrl+Home | a house | button |
| 6 | "Perform a new master scan" | | two blue arrows in a circle | button |
| 7 | "Scan entire view using master scan" | | a page with two grey arrows in a circle | button |
| 8 | "Less detail (Ctrl -)" | Ctrl+- | a solid blue cube | button |
| 9 | "More detail (Ctrl +)" | Ctrl++ | a lighter, glassy blue cube | button |
| 10 | "File Classes style (Ctrl+T)" | Ctrl+T | three cubes in yellow, blue and green | toggle |
| 11 | "Show free space (Ctrl+F)" | Ctrl+F | a green star | toggle |
| 12 | "Show unaccessible (or not yet scanned) space (Ctrl+U)" | Ctrl+U | a small ghost | toggle |

A tooltip names the key its action has now (the first, as in the menu), and no key when it has none, so a key
changed in Settings > Keyboard shortcuts shows at once (chapter 14.6). A key that ends in "-" or "+" stands after a
space: "Ctrl -" (the owner, 13 December 2026). The table gives the standard keys.

1. Groups: [1] | [2 3 4 5] | [6 7] | [8 9] | [10 11 12].
2. All buttons except 1 are disabled when no view is open. Back and Forward follow the history (chapter 6);
   Upper level and Home are disabled at the top of the scan.
3. A toggle that is on is drawn pressed in.

## 3. The start dialog "Choose your Space"

Opens at program start when no command line scan is given, and at File > New / Ctrl+N. A small resizable dialog
(about 330 x 275 pixels) in the middle of the view area, with a close button and a size grip. It has two tabs.

### 3.1 Tab "Drives or Paths"

1. A white area with a grid of large icons (64 x 64) with a label under each, 120 wide; a longer label is cut with
   "…" (the owner, 12 December 2026). Four per row, a vertical scroll bar
   when needed. **[Linux]** The entries, in this order:
   1. One entry per real disk partition that is mounted, sorted by mount point: its icon by kind (hard disk, solid
      state, removable/USB, optical disc), its label "<file system label> (<mount point>)", or "(<mount point>)"
      without a label, for example "(/)" and "Data (/mnt/data)".
   2. "/home", always, also when it is no partition of its own (the owner, 11 December 2026).
   3. "A folder...": a folder icon (the three dots: a dialog opens next); it opens the desktop's folder picker, and the chosen folder is scanned at once.
2. A real disk partition is a mounted block device with a disk file system: ext2, ext3, ext4, btrfs, xfs, f2fs, jfs,
   reiserfs, zfs, vfat, exfat, ntfs, ntfs3, fuseblk on a block device (NTFS through FUSE), hfsplus and iso9660/udf for
   optical discs. Never offered: tmpfs, devtmpfs, proc, sysfs, cgroup, overlay, squashfs (snap images), autofs,
   network file systems (nfs, cifs, smb, sshfs) and every other kind (the owner, Q8). When one partition is mounted at
   several places, only its first mount point is offered.
3. A single click selects an entry and puts its path in the Path field; a double-click starts the scan at once.
4. Bottom row: a button "Path:" that opens the folder picker and fills the field, a text field, and a button "Start".
   "Start" and Enter scan the path in the field. A path that does not exist or cannot be read shows a message box
   naming the path and the reason, and the dialog stays open.
5. The dialog remembers the last path that was scanned and fills the field with it the next time.

### 3.2 Tab "Snapshots"

1. A white area with the centred text "Drop here a snapshot, or choose one". Dropping a snapshot file on it opens it.
2. Bottom row: a button "File:" that opens a file picker for snapshot files, a text field, and "Start", which opens
   the snapshot in a new view. A file that is no valid snapshot shows a message box and the dialog stays open.

### 3.3 After Start

The dialog closes and a new view opens on the chosen place. If a master scan already covers that place (the same
folder or a folder above it), the view uses it and shows at once; otherwise a new master scan starts.

## 4. Scanning

1. The scan runs in worker threads; the user interface never waits for it. The map redraws during the scan at the
   animation frame rate (chapter 14.2), showing what is known so far, and the total in the header rises.
2. During the scan the view's title is "<path> - full scan..." and the status text in the filter row is
   "full scan..."; when done, both say "Ready".
3. Sizes: the **size** of a file is its length in bytes; its **size on disk** is the space its blocks take
   (`st_blocks` x 512). The map uses the size on disk, as the reference program does ("Normally, the size condition
   works on disk size"). A folder's size is the sum of its content plus its own entry's blocks.
4. **[Linux]** A file with several hard links is counted once, at the first path found. Symbolic links are never
   followed; a link counts as the small size of the link itself.
5. **[Linux]** The scan enters real disk partitions mounted below the start place (the owner, Q10), and never enters
   the other kinds of chapter 3.1.2 (for example /proc, /sys, /dev, /run, network shares); those folders show as an
   empty folder of size 0.
6. **File system changes detection** (setting, on by default): after the scan, the program watches the scanned
   folders (inotify) and updates sizes and blocks when files are created, changed, moved or removed. A changed block
   is briefly drawn in the hover colour. If the system's limit on watches is reached, a warning goes to the log
   console and the rest of the tree is not watched. The status bar may show "Scanning..." while it processes changes.
7. A folder that cannot be read is counted as unaccessible space (chapter 11) and logged when "Log scan warnings" is
   on. A refusal that is normal on Linux is not logged: a folder of root or another user, or a mount only its owner
   may open (such as a cloud drive). A refusal of the person's own folder is logged, and so is every other error. When
   one entry of a folder cannot be looked at but the folder itself was read, the log names that entry, and the folder
   counts as read.
8. When a scan ends while the main window is minimized or behind other windows, and "Flash window after scan if
   hidden" is on, the window asks for attention (taskbar flash).
9. "Perform a new master scan" throws the master scan away and scans its start place again; every view on it
   redraws. "Scan entire view using master scan" scans again only the focus folder of the active view and puts the
   result into the master scan.

## 5. The map

### 5.1 Layout of a view window

From top to bottom inside a view window:

1. **Filter row** (about 22 px): the word "Filter", a wide text field, a button "Filter", and at the right a status
   text of about 70 px ("full scan...", "Ready", or a small progress bar with "filtering 31%" while re-filtering).
2. **Map area**, filling the rest. At its left edge a vertical bar of 6 px, green `#10b010` (about) on grey: its filled
   height, from the bottom, is the size of the focus divided by the size of the whole master scan (the focus at the
   top of the scan fills it completely; a folder of 3.9 GB in a scan of 20.7 GB fills 19 %).
3. Across the top of the map, a header line of about 13 px for the focus: "<path> - <size>", for example
   "/home - 20.7GB" at the top of the scan, and only the folder name when zoomed in ("System32 - 3.9GB").

### 5.2 Blocks

1. The focus's content fills the map area as a squarified treemap: every element is a rectangle whose area is in
   proportion to its size on disk. With "Sort items" on, the larger elements come first (top left). "Element
   proportions" moves the preferred shape of the rectangles between tall and wide.
2. **Folder block**: a header strip of about 13 px at the top with "<name> - <size>" left-aligned in the element font;
   text that does not fit ends with "...". Below the header, 2 px inside its border, the blocks of its content.
   Colour: header strip and edges in the folder colour; the background between children in the folder colour made
   darker by the level contrast (chapter 14.4). Measured on the default settings: header `#f5c89e`, background
   `#c39b73`, border `#8a6a4a` (about).
3. **File block**: the file colour, a 1 px darker border, and two centred lines "<name>" and "<size>". Text is cut
   off at the block's edge (no "..."); a block too small for text shows none. Measured default: fill `#80aad8`,
   border `#5a7ea8` (about).
4. A block smaller than the "Minimum element size" is not drawn as its own block; its space stays part of its
   folder's background.
5. Each deeper level is drawn slightly darker than the level above it, by the "Level contrast" setting; borders are
   sharper or softer by the "Border contrast" setting.
6. Sizes are written with units of 1024: below 1 KB "<n>b" ("0b"); "<n>KB" without decimals up to 1023 KB
   ("4KB", "936KB", "1000KB"); above that one decimal: "1.3MB", "350.6MB", "20.7GB", "1.2TB".

### 5.3 The mouse on the map

1. **Hover** (setting "Mouse hover"): the block under the pointer is drawn lighter (a file `#dbe9f8`, about; a
   folder's header lighter). With "Hilight halo levels" above zero, the folders above it are lightened too, one
   level less per step, up to that number of levels. **[Interpretation]**
2. **Tooltip**: after a short rest, a tooltip shows:
   1. for a folder: its name; its size and size on disk "14.6MB [14.8MB]"; "Containing: <n> items"; and
      "(Double click to zoom)";
   2. for a file: its name; its size; and, with "Show file age" on, "Created: 3 years ago", "Modified: 2 days ago",
      "Accessed: 5 minutes ago"; with "Show file date and time" on, the date and time in the desktop's format
      (both may be on). **[Interpretation]** for the exact wording of the age lines.
   With "Keep open on change" on, the tooltip stays open and updates while the pointer moves from block to block.
3. **Click**: selects the block. A selected block is drawn white with a 1 px dark frame and, with "Drop shadow" on,
   a 3 px shadow to the right and below, so it seems raised. A selected folder shows a white header and frame, its
   content unchanged. One block is selected at a time.
4. **Double-click on a folder**: zooms into it: it becomes the focus (chapter 6). With a zoom animation duration
   above zero, its block grows smoothly to fill the map; with "DynaZoom" on, the blocks re-arrange during the
   animation instead of only scaling.
5. **Double-click on a file**: does nothing. **[Interpretation]**
6. **Right-click**: the context menu of chapter 6.5.
7. **Mouse buttons back/forward** (the side buttons): Back and Forward. **[Linux]** convenience, no change of the
   reference's behaviour.

## 6. Navigation

1. Every view keeps a history of the folders it was focused on.
2. **Back** (Backspace) returns to the previous focus; the folder that was left stays selected, so the user sees
   where they were. **Forward** (Shift+Backspace) undoes a Back.
3. **Upper level** (Ctrl+Up) focuses the parent of the focus, selecting the folder that was left.
4. **Home** (Ctrl+Home) focuses the start place of the master scan.
5. **Context menu [Linux]**: the reference shows the operating system's own file menu with what installed
   programs add to it. The program offers everything of it that Linux supports (the owner, 11 December 2026), in this
   order; what does not apply to the element is left out:
   1. "Open" (the default program), "Open with" (the programs installed for that kind of file, the default first,
      and "Other Application..." to choose any installed program), "Open containing folder" (the file manager
      opens the folder that holds the element, with the element selected, for a file and a folder alike; when no
      file manager answers, the folder that holds it opens the ordinary way; the owner, 12 December 2026),
      "Open Terminal Here"
      (the terminal KDE is set to use, otherwise the first installed of konsole, gnome-terminal, xfce4-terminal,
      xterm).
   2. The actions installed programs add with KDE's description files (`kio/servicemenus`,
      `kservices5/ServiceMenus`) that fit the element's kind and work on one element: at the top level, in their own
      submenu, or under "Actions". A file of the person's own counts only when it is executable, as KDE asks.
   3. "Compress" (Ark: "Here (as ZIP)", "Here (as TAR.GZ)"; or File Roller's "Compress..."), "Extract Here" on
      archives, and "Send to device" (the paired KDE Connect devices within reach), each only when its program is
      installed. KDE's compiled menu plugins cannot be loaded by this program and are not offered.
   4. "Copy" and "Cut" (for Paste in any file manager), "Copy path", "Rename..." (a name that exists, holds "/" or is
      empty is refused with a message; the element keeps its place under its new name).
   5. "Zoom in" (folders only), "Move to Trash" (with a confirmation that names the element and its size; the element
      leaves the map afterwards), the four tag colours and "Remove tag", and "Properties" (name, place, kind, size,
      size on disk, items, owner, permissions, times; a dialog box of a fixed size with only a close button, centred
      on the main window).
   6. The top folder of the scan can be neither renamed nor moved to the Trash. The program never deletes
      permanently.

## 7. Detail level

1. The detail level is the number of levels below the focus that are drawn with their own blocks, 1 to 15. A view
   starts at "Initial detail level" (default 3).
2. A folder at the last drawn level is drawn as one closed block in the folder colour, with its name and size centred
   like a file, its content hidden.
3. **More detail** (Ctrl++) adds one level, **Less detail** (Ctrl+-) takes one away; the map redraws at once. More
   detail stops at the deepest level below the focus that holds anything, and its button is greyed out there; once the
   scan is done, a focus that holds fewer levels brings the level down to them, so every Less detail changes the
   picture (the owner, 12 December 2026). The status bar shows the active view's level at its right end: a magnifying
   glass with the number, tooltip "Detail level N (Ctrl+- / Ctrl++)".
4. When there is no room to draw a level's blocks with text, they are drawn as empty framed boxes.

## 8. The filter

1. Typing in the filter field enables the "Filter" button; the button or Enter applies the filter; the button greys
   out again once the applied filter equals the text. Empty text and Enter show everything again.
2. While a filter is applied the map shows only the elements that match, and every folder's size and the header
   total are the totals of what matches. A folder that holds no match disappears.
3. Applying runs in the background: the status text shows a progress bar and "filtering <n>%", the view title says
   "<path> - filtering <n>%", the status bar says "Master status: Filtering...", and the map redraws as it goes,
   parts not yet filtered drawn faded. The program stays fully usable; the reference program froze for 9 seconds
   on 20 GB, which this program must never do.
4. When nothing matches, the map is one block in the folder colour with the focus name and "0b" centred, and the
   left bar is empty.
6. **The grammar** (case-insensitive). A filter is a list of conditions separated by ";". An element is shown when
   it meets every condition. A condition that starts with "|" is negated (the element is shown when it does **not**
   meet it).
   1. **Name mask**: `*.jpg`, `report?.txt`: the usual wildcards `*` and `?` on the file name.
   2. **Size**: `>100mb`, `<16k`, `>1gb`. Units b, kb (k), mb (m), gb (g), tb (t). By default on the size on disk;
      a prefix chooses: `disksize`, `clustersize`, `d` (size on disk) or `filesize`, `logicalsize`, `size`, `s`
      (the length in bytes): `s>1mb`, `d<16k`.
   3. **Age**: `>2weeks`, `<1day`, `m<10s`. Units seconds (s), minutes, hours, days, weeks, months, years, with
      short and plural forms. By default on the modification time; a prefix chooses: `create`/`c`, `access`/`a`,
      `modify`/`m`. `m<10s` shows changes as they happen (with change detection on). **[Linux]** "create" is the
      file's birth time when the file system records it, otherwise its status change time.
   4. **Tag**: `:red`, `:yellow`, `:green`, `:blue`, `:all`, or `:tag:red`; combinations with "+" (and) and "-"
      (not): `:tag:red+yellow`, `:tag:r+y`. Several tag conditions joined by ";" mean "any of them" only when written
      as one `:tag:` with "+"; `:red;:yellow` follows rule 6 (every condition).
   5. **Attribute** **[Linux]**: `:attr:` with `hidden` (h, name starts with "."), `readonly` (r, the user may not
      write it), `executable` (x), `symlink` (l), `sparse` (sp, size on disk smaller than its size), combined with
      "+" and "-": `:attr:h-x`, `:attr:h,-x`, `|:attr:h`.
   6. **File class**: `:class:Audio/Music`; names may hold spaces without quotes; `|:class:...` negates.
   7. **Folder name**: a mask that starts with "\" matches files whose path holds a folder matching the mask at any
      depth: `\temp`, `\*cache*`; `|\progr*` excludes them. Matching folders are drawn with a **bold** header. The
      "\" means "folder", not the root.
   8. Examples that must work: `*.jpg;>100kb;>2weeks`, `:red;:yellow`, `:tag:red+yellow`, `|*.exe;|*.dll`,
      `|*.exe;|*.dll;\*temp*;|\*windows*`, `:attr:h-x`, `|:attr:h`.
   9. A condition that cannot be read turns the field's text red and leaves the last valid filter applied.
      **[Interpretation]**

## 9. Colour tags

1. Ctrl+1 red, Ctrl+2 yellow, Ctrl+3 green, Ctrl+4 blue tag or untag the selected element (or, when none is
   selected, the one under the pointer). With the filter field not focused, 1, 2, 3, 4 and 0 work without Ctrl.
2. Ctrl+0 removes every tag in the current view's focus and below.
3. A tag is drawn as a small triangle (about 14 px) in the top-left corner of the block, in the tag colour fading to
   transparent towards the block's middle.
4. A folder's tag is inherited by everything below it for filtering, but is not drawn on the children, to keep the
   map calm.
5. Tags survive filtering and new filters. They belong to the master scan and are kept in snapshots. They are not
   kept after the program closes otherwise. **[Interpretation]**
6. Ctrl+0 while a filter runs shows a message box "Tag Consistency Check" with "Please wait the end of filtering
   process" and an OK button, and does nothing else.

## 10. Colour styles

1. Two styles: **Flat Colors** and **File Classes**. A new view starts with the "Default view style" of the
   settings; File Classes style (Ctrl+T, toolbar 10) toggles it for the active view.
2. Flat Colors uses five colours, changeable in the settings: Drive `#ff9900`, Folder `#ffcc99`,
   File (default) `#99ccff`, Free space `#008000`, Unknown space `#808080`. The drive colour is used for the block of
   a whole partition (its mount point) inside a scan. The map draws these base colours shaded by level (chapter 5.2).
3. File Classes colours each file by the class its extension belongs to; files of no class keep the default file
   colour, folders keep the folder colour. Default classes:

| Class | Colour | Extensions |
|---|---|---|
| Archives/Disk images | `#0000ff` | zip;7zip;rar;iso, and for Linux also 7z;tar;gz;tgz;bz2;xz;zst;img;deb;rpm;appimage |
| Audio/Music | `#ff80c0` (about) | mp3;flac;ogg;opus;wav;m4a;aac;wma |
| Executables/System files | `#ffff00` | exe;dll;sys;so;ko;bin;run;sh, and every file with the executable permission |
| Pictures/Images | `#00ff00` | jpg;jpeg;png;gif;bmp;webp;tif;tiff;svg;heic;raw |
| Video/Movies | `#ff0000` | mp4;mkv;avi;mov;webm;wmv;mpg;mpeg;m4v |

   **[Interpretation]** for the extension lists beyond the one the captures show (zip;7zip;rar;iso).

## 11. Free and unaccessible space

1. **Show free space** (Ctrl+F): when the focus is the mount point of a partition, an extra block "Free space" in the
   free-space colour shows the free space of that partition, laid out like a file. Elsewhere it has no effect.
2. **Show unaccessible (or not yet scanned) space** (Ctrl+U): when the focus is a mount point, an extra block
   "Unknown space" in the unknown-space colour shows the partition's used space that the scan did not reach
   (folders without permission, or not yet scanned): used space minus scanned size. Elsewhere it has no effect.
3. The settings "Show free space on new views" and "Show unknown space on new views" set their state for new views.

## 12. Several views

1. Every view is a child window in the view area with its own title "<path> - Ready" (or "- full scan...",
   "- filtering <n>%"), its own filter row, map, history, detail level and style.
2. Child windows can be moved, resized, minimized, maximized and closed. A maximized view fills the view area and its
   title joins the main window's title.
3. Windows > Tile Horizontally / Tile Vertically / Cascade / Minimize All / Close act as in every MDI program;
   opening a second view tiles the views automatically.
4. Closing the last view on a master scan frees that scan.

## 13. Export

### 13.1 The export window

1. File > Export to file opens a resizable window "Chrono Disk Map - Export current view focus". It exports the focus
   of the active view and everything below it, as the current filter shows it.
2. Top: a toolbar: "Export to file" | "Store configuration", "Delete configuration" | "Import configuration",
   "Export configuration" (tooltips with these texts).
3. Below: "Configuration", a toggle button "Edit configuration" (a wrench), and a list of configurations.
4. With "Edit configuration" off, the rest of the window is the preview ("Preview (may show partial data)", a
   read-only text in a fixed-width font). With it on, above the preview: four tabs **Global parameters**, **Header**,
   **Detail**, **Footer**.
5. **Global parameters**: "Preferred file name" (text), "Preferred file extension" (text, for example
   "Text file (*.txt)|*.txt", with the hint "Example: TextFile|*.txt"), "Block sorting" (list: "It doesn't matter",
   "Files first", "Folders first"), "Fine sorting" (list: "It doesn't matter", "Sort by size", "Sort by name") with a
   check box "Descending".
6. **Header**, **Detail**, **Footer**: a template editor in a fixed-width font. The header is written once at the
   start, the detail once for every element (depth first, in the chosen sorting), the footer once at the end.
7. The preview follows every change at once; for a large tree it may show only the first part ("partial data").
8. Right-click in a template editor opens a menu that inserts the text of the chosen item at the cursor:
   1. Tags > Folder/File > Path: `<%pathfile%>` (full path and name), `<%path%>` (folder), `<%file%>` (name with
      extension), `<%filename%>` (name without extension), `<%fileext%>` (extension).
   2. Tags > Folder/File > Size: `<%size%>`, `<%sizebytes%>`, `<%disksize%>`, `<%disksizebytes%>` (formatted as in
      chapter 5.2, or as a plain number of bytes).
   3. Tags > Folder/File > Date and Time > File create / File modify / File access: `<%filecreatedate%>`,
      `<%filecreatetime%>`, `<%filecreateage%>`, and the same with `modify` and `access`.
   4. Tags > Folder/File > Attributes: `<%isfile%>`, `<%isfolder%>`, `<%iscontainer%>` (a folder or partition),
      `<%containsfiles%>`, `<%containsfolders%>`, `<%containscontainers%>` (each "true" or "false"),
      `<%nestinglevel%>` (0 for the focus, 1 for its children).
   5. Tags > Counters: `<%count%>`, `<%filecount%>`, `<%foldercount%>`, `<%containercount%>` (everything below the
      element) and `<%localcount%>`, `<%localfilecount%>`, `<%localfoldercount%>`, `<%localcontainercount%>` (direct
      children only). In the header and footer they count the whole export.
   6. Commands > Formatting: `{&br}` (new line), `{&tab}`, `{leftpad{text}{padtext}{length}}`,
      `{rightpad{text}{padtext}{length}}`.
   7. Commands > Special chars: `{&curlyop}` "{", `{&curlycl}` "}", `{&angleop}` "<", `{&anglecl}` ">".
   8. Commands > Scripting: `{script}` (marks the template as a script: plain line breaks and spaces in it are
      ignored, only `{&br}` and `{&tab}` write them), `{nest{text}}` (writes text once per nesting level,
      **[Interpretation]**), `{if{v1}==v2?{result}}` and `{if{v1}==v2?{result}:{else}}` with the operators
      `==`, `!=`, `<`, `<=`, `>`, `>=` (numbers compare as numbers, everything else as text).
9. The program comes with these configurations, which can be edited and stored, but not deleted:
   1. "Chrono Disk Map snapshot": the binary snapshot of chapter 13.2; it shows "This is a hard coded binary
      configuration, edit and preview not available" and has no edit tabs.
   2. "First level folders": detail
      `{script}{ if {<%nestinglevel%>} == {1} ? { if {<%isfolder%>} == {true} ? {{&br}<%pathfile%> [<%disksize%>]{&br}} } }`;
      block sorting "Folders first", fine sorting "Sort by size", descending; file name "First level".
   3. "Grouped by folder": detail
      `{script}{ if {<%isfile%>} == {true} ? {  [{leftpad{<%disksize%>}{ }{8}}] <%file%>{&br}} : { if {<%containsfiles%>} == {true} ? {{&br}<%pathfile%> [<%disksize%>]{&br}} } }`.
      Output:
      ```
      /home/user [20.7GB]
        [   5.8MB] video.mp4
        [   1.0MB] notes.pdf
      ```
   4. "Simple file list": detail `{ if {<%isfile%>} == {true} ? {<%pathfile%>{&br}}}`: one full path per line.
   5. "Summary": empty detail, footer giving "Total size: 20.7GB", "Folders   : 4", "Files     : 98".
10. "Export to file" opens a save dialog with the preferred name and extension, and writes the whole export (not the
    preview) as UTF-8 text. A file that cannot be written shows a message box with the reason; nothing is lost.
11. "Store configuration" saves the edits under a name the user types (a new name makes a new configuration);
    "Delete configuration" removes a user's configuration after a confirmation; "Import configuration" and
    "Export configuration" read and write one configuration as a file of our own format (`.cdmexport`, XML).

### 13.2 Snapshots

1. A snapshot holds the master scan below the exported focus (names, sizes, dates, attributes, tags) in a binary file
   of our own format, extension `.cdmsnap`. **[Linux]** It cannot open the reference program's snapshots.
2. Opening a snapshot (start dialog, drop, command line `load`) opens a view on it that behaves like a finished scan,
   without change detection; its title says "<path> - Snapshot". **[Interpretation]** for the title.

## 14. Settings (Edit > Preferences...)

Edit > "Preferences..." opens the window "Chrono Disk Map - Settings". It is built exactly as
the Chrono application requirements (`application-requirements.md`) says (the owner, 12 December 2026): a resizable window with a
sidebar of sections on the left, the page of the chosen section on the right, and Restore Defaults, OK, Apply and
Cancel below the page. Every change takes effect at once; OK and Apply store it, Cancel undoes it (with the "Unsaved
changes" warning), Enter never presses OK and Esc is Cancel. A page is a column of groups, each a heading with a frame
under it; the controls inside a frame do not repeat its heading. Every text is in sentence case. Settings live in
the user's configuration folder (`QSettings`). The gaps of a page run between what is drawn: the ink of a text and
the outline of a control or frame (application-requirements.md section 4). The window opens at 760 x 529 pixels at
100%, the content only, without the title bar: the exact fit of General, the bottom line of its Factory reset frame
level with the bottom of the sidebar, added up from those gaps (the owner, 13 December 2026). At other scales the
height is measured from General as it is laid out, since text and controls do not grow exactly with the scale. It is
never smaller than that and keeps its first size until the person resizes it; that size and the place are remembered
between runs. A page taller
than the window scrolls.

The sidebar holds seven sections, none of them nested (the owner, Q44): General, Geometry, Animation, Behavior, Look,
Styles and Keyboard shortcuts. The sidebar has no icons. Page Up and Page Down go to the section above and below,
wherever the keyboard focus is in the window: on the sliders, in the lists and the dropdowns too. A number field
keeps them for itself. At General Page Up does nothing, at Keyboard shortcuts Page Down (the owner, 13 December
2026). **[Interpretation]** The grouping of the settings into frames below is the
builder's (taken in autonomous mode).

### 14.0 General

The five groups of the requirements document, in its order and with its defaults: Language, Theme, UI scaling,
Check for updates (with Check Now) and Factory reset (Delete All Settings). Chrono Disk Map has no Localization
section (the owner, Q45).

1. "Language": a dropdown with the 13 languages of `application-requirements.md` 8.2, each in its own words and
   never translated: Dansk, Deutsch, English (United Kingdom), English (United States), Español, Français, Italiano,
   Nederlands, Norsk bokmål, Português (Portugal), Suomi, Svenska and 日本語. The language in use when Settings opens
   stands at the top, the others follow in the order of their names; 20 rows before a scroll bar. A choice is shown
   at once in every open window. Stored as `appearance/language`, a code (`en_US`, `en_GB`, `nl`, `pt_PT`, `nb`, ...).
   The first start of each person stores the computer's language when the program has it (language with country
   first, then the language alone: `nl_BE` gives `nl`; another English gives US English, Brazilian Portuguese gives
   US English), otherwise US English; Restore Defaults chooses that language again. A stored language the program
   does not have shows US English. Qt's own texts (buttons, file dialogs) come from Qt's translation of the language,
   or from the program's own `translations/qt/qtbase_pt_PT.ts` and `qtbase_nb.ts`, which Qt lacks. On a computer
   without a Japanese font, Noto Sans JP from `fonts/` beside the program shows the Japanese characters.
2. "Theme": the round buttons "Light", "Dark" and "Follow the system"; a click shows the theme at once. Stored as
   `appearance/theme`. A theme asked with `--dark` or `--light` for one run is stored only when the person picks
   one here.
3. "UI scaling": a slider from 50% to 200% in steps of 5%, a tick every 25%, the percentage on its right; the new
   scale is used when the mouse button is let go (the arrow keys use it at once, one step of 5% each). Stored as
   `appearance/scale`.

4. "Check for updates": a dropdown with Daily, Weekly, Monthly, Quarterly and Never (one, seven, 30 and 90 days; the
   default Daily), 30% wider than its longest item, and "Check Now" to its right with its answer beside it. The
   answer stands only after Check Now was clicked in the Settings window that is open: a window opened again starts
   without it. The
   check, the offer, the download with GitHub's SHA-256 fingerprint, the install through PackageKit and the Restart
   follow section 11 of `application-requirements.md` exactly (the owner, Q46). The program looks for the releases
   of `rob-vandenberg/chrono-disk-map` carrying a file ending in `-amd64.deb` or `-x86_64.rpm`; a copy not installed
   from a package cannot update itself.
5. "Factory reset": "Delete All Settings" asks with the warning of section 12.1, then deletes the program's settings
   folder (`~/.config/chrono-disk-map/`) after the event loop has ended and starts the program again. Snapshots and
   exports the person saved elsewhere are not touched.

Cancel puts the language, theme and scale back as they were saved last.

### 14.1 Geometry

| Group | Control | Ends | Default |
|---|---|---|---|
| "Element font size" | slider | "Small" … "Big" | 25 % (about 8 pt) |
| "Minimum element size (pixel)" | slider | "Small" … "Big" | 50 % (about 8 px) |
| "Element proportions" | slider | "Tall" … "Wide" | 55 % |
| "Initial detail level" | slider | "1" … "15" | 3 |
| "Map" | check boxes "Show free space on new views" (off), "Show unknown space on new views" (off), "Sort items" (on) | | |

### 14.2 Animation

| Group | Control | Ends | Default |
|---|---|---|---|
| "Zoom animation duration" | slider, and under it the check box "DynaZoom (elements do arrange during zoom)" | "Fast" … "Slow" | 55 % (about 300 ms; "Fast" end = no animation); DynaZoom off |
| "Animation smoothness (framerate)" | slider, and under it the check box "DynaSmooth (framerate depends on user interaction)" | "Smooth" … "Jerky" | 50 % (about 30 frames per second); DynaSmooth on (fewer frames while the user does nothing) |

### 14.3 Behavior

1. Group "File system": "File system changes detection" (on). **[Linux]** The reference's "Scan Alternate Data
   Streams" does not exist on Linux and is left out.
2. Group "Main window": "Flash window after scan if hidden" (on).
3. Group "Element tooltip": "Keep open on change" (on), "Show file date and time" (off), "Show file age" (on).
4. Group "Log": "Log scan warnings" (on).

### 14.4 Look

| Group | Control | Ends | Default |
|---|---|---|---|
| "Level contrast" | slider | "Flat" … "Deep" | 20 % |
| "Border contrast" | slider | "Smooth" … "Hard" | 55 % |
| "Hilight halo levels" | slider | "Quiet" … "Psychedelic" | 30 % |
| "Effects" | check boxes "Mouse hover" and "Drop shadow" | | both on |

### 14.5 Styles

The colours of the map, which belong to Chrono Disk Map alone and are not part of General > Theme (the owner, Q49).
One page with three groups, without inner tabs:

1. "Default view style": a dropdown with "Flat colors" and "File classes".
2. "Flat colors": five labelled colour swatches (Drive, Folder, File (default), Free space, Unknown space); a click
   opens the colour picker.
3. "File classes": a list of classes, each a colour square and its description; "+" adds a class and "x" deletes the
   selected one; below: "Description" (text), "Extensions" (text, separated by ";") and "Class color" (a swatch).
   Changing the fields changes the selected class. The list takes the height the window leaves, at least four
   classes.

### 14.6 Keyboard shortcuts

As application-requirements.md section 19. Every action of the main window stands in the list, in the order of the
menus, then the toolbar, then the tags: New, Export to file, Exit, Preferences..., Show Log Console, Tile
Horizontally, Tile Vertically, Cascade, Minimize All, Close, Support website, About, Go back, Go forward, Upper level,
Home, Perform a new master scan, Scan entire view using master scan, Less detail, More detail, File Classes style,
Show free space, Show unaccessible space, Tag red, Tag yellow, Tag green, Tag blue and Remove all tags. Their standard
keys are those of chapter 2 and 9.1. **[Interpretation]** No group headings and no row for Esc. Every action works in
the whole main window, so every key that another action already has asks first (19.5). Tab and Shift+Tab are
reserved: they move between the fields (19.6). The commands of the map's context menu act on the element clicked,
and have no keys. Only the keys the person changed are kept in the settings, so a later standard key reaches the person.

## 15. Log console, Help menu and command line

### 15.1 Log console

Windows > Show Log Console opens a tool window "Chrono Disk Map Log Console": a toolbar with "Trash log" (empties
it) and "Dismiss console" (closes it), and a read-only text with one line per event, newest last, each with its time:
a folder that could not be read and why, a watched file that vanished, the inotify limit reached. It never opens by
itself: while the log holds lines, a yellow warning sign with their number shows at the right end of the status bar,
with the tooltip "N messages in the log console. Click to open."; a click opens the console, and "Trash log" makes
the sign disappear (the owner, 12 December 2026). The signs in the status bar are drawn at 24 by 24 pixels.

### 15.2 Help

The program has no help windows: the reference's filtering, tagging and command line help are left out (the
owner, 11 December 2026). Help > "About" (and F1) opens the About window of
the Chrono application requirements (`application-requirements.md`) section 16. The About window's "Check for Update" checks by hand; the
menu entry Help > "Check for updates" was removed once the About window came (the owner, Q60). The Help menu holds
"Support website" and "About". "Support website" does nothing for now.

### 15.3 Exit

File > Exit and closing the main window quit at once, without a question; running scans stop. The one exception: while
the Settings window holds changes that are not saved, its "Unsaved changes" question comes first, and its Cancel
keeps the program open.

### 15.4 Command line

`chrono-disk-map [command]...`, the commands in any number and order:

1. `scan "<path>"`: opens a new view scanning the path; several `scan` commands, or paths separated by ";", open
   several views.
2. `load "<file>"`: opens a snapshot; several allowed, as with scan.
3. `filter "<filter>"`: applies the filter to the view of the scan or load just before it.
4. `export "<name>" "<file>"`: when that view's scan has finished, exports it with the named configuration
   (case-sensitive) to the file. Any filter change, stop or other action by the user cancels the automatic export.
5. `autoclose`: quits the program after all automatic exports are done, and in any case not before every scan and
   filter the command line started has finished; any action by the user cancels it.

Example: `chrono-disk-map scan "/home" filter ">1gb" export "Simple file list" "big-files.txt" autoclose`.

### 15.5 Running as root

The package installs a second menu entry, "Chrono Disk Map (root)", which starts the program as root through
`pkexec` (the desktop asks the password), so it reads the folders only root may read. As root the window title
starts with "Chrono Disk Map (root)", Rename and Move to Trash are off, and the program uses root's own settings
(the owner, 12 December 2026).

### 15.6 Software centres

The package installs an app description (`/usr/share/metainfo/io.github.rob_vandenberg.chrono_disk_map.metainfo.xml`)
that names the package, so software centres such as Discover list the installed program (the owner, 12 December
2026).

## 16. Differences from the reference program, and why

1. Partitions and "/home" and "A folder..." instead of drive letters (Linux has no drive letters; the owner).
2. Only real disk partitions are offered; virtual and network file systems are never offered nor entered (the owner,
   Q8; their sizes are not space on a disk).
3. Hard links counted once, symbolic links not followed (Linux file systems have them; counting twice would lie).
4. Attribute filter with Linux attributes (hidden, readonly, executable, symlink, sparse) instead of the Windows ones.
5. No "Scan Alternate Data Streams" setting (Linux has no such streams).
6. Our own right-click menu instead of the operating system's (Linux has no common file menu).
7. Our own snapshot and export-configuration formats; the reference's files cannot be read.
8. "create" time is the birth time where the file system keeps it, otherwise the status change time.
9. Filtering in the background, never freezing (the reference froze; rule G-2).
10. Our own artwork, names and links (the owner; rule G-28).
11. No Donate button and no help windows; the Help menu holds "Support website" and "About"
    (the owner, 11 December 2026).
12. The scan's progress as a bar in the status bar (2.4): the reference program shows only "Scanning..." (the owner,
    11 December 2026).
13. The Settings window, the About window, the theme (Light, Dark, Follow the system, the program's own colours in
    every window and menu), Noto Sans 10pt as the program's font, UI scaling, translatable texts and the update check
    follow the Chrono application requirements (`application-requirements.md`), as in every Chrono program (the owner, 12 December
    2026). The 32 px toolbar icons stay as in the reference program (the owner, Q47).

## 17. Keys

| Key | Action |
|---|---|
| Ctrl+N | New view (start dialog) |
| Backspace | Go back |
| Shift+Backspace | Go forward |
| Ctrl+Up | Upper level |
| Ctrl+Home | Home |
| Ctrl+- / Ctrl++ (also Ctrl+= and the keypad) | Less / more detail |
| Ctrl+T | File Classes style on/off |
| Ctrl+F | Show free space on/off |
| Ctrl+U | Show unaccessible space on/off |
| Ctrl+1 … Ctrl+4 | Tag red, yellow, green, blue (1 … 4 without Ctrl outside the filter field) |
| Ctrl+0 | Remove all tags in the view (0 without Ctrl outside the filter field) |
| Enter in the filter field | Apply the filter |
| Double-click a folder | Zoom into it |

The keys act on the active view. Backspace and the digits without Ctrl never act while the filter field has the
focus, where they edit the text.
