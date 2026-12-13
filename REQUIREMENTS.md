# Requirements of Chrono Disk Map

What the program must do. Written from the owner's intent; read first in every chat. The detailed description of
every screen, behaviour, value and text is in `SPECIFICATION.md`; where the two differ, this file wins and the
difference is a fault to be reported.

## The intent (the owner, 11 December 2026)

1. Chrono Disk Map shows, on Linux, where the space on a disk goes, as a map of nested blocks (a treemap): every file
   is a block whose area is its size, every folder is a block that holds the blocks of its content.
2. It is an identical copy of the reference program in behaviour, screens, texts and keys, except where Linux makes
   that impossible. Those exceptions are listed in `SPECIFICATION.md`, chapter 16, each with the reason.
3. The reference program's artwork is never used. Every icon and picture is our own, made as an SVG file in `art/`,
   and the program takes them from there.
4. The reference program is never named in the program, its files or its documents (rule G-28).

## Requirements

R-1. **Choose what to scan.** At the start, and at File > New, a dialog offers the real disk partitions of the
     computer, "/home", and "A folder", which opens a folder picker; a path can also be typed. A scan starts from the
     chosen place (`SPECIFICATION.md` chapter 3).

R-2. **Only real disk partitions are offered.** Memory file systems, the system's virtual folders, snap images and
     network shares are never offered as a start choice (the owner, Q8).

R-3. **The scan includes partitions mounted inside it.** A scan of "/" also counts a separate "/home" partition and
     any other real disk partition mounted below it (the owner, Q10). Virtual and network file systems mounted below
     it are never entered (chapter 4).

R-4. **The map grows while the scan runs.** The map is drawn and redrawn during the scan, the totals rise, and the
     program stays responsive at every moment, also on a disk of millions of files (chapter 4).

R-5. **The map.** Folders and files are drawn as nested blocks with name and size, in the colours, borders, headers,
     highlights and shadows of chapter 5. Hovering shows a tooltip; a click selects; a double-click on a folder digs
     into it (the owner, 11 December 2026).

R-6. **Navigation.** Back, Forward, Upper level and Home move through the folders a view has shown, with the toolbar,
     the keys and the mouse (chapter 6).

R-7. **Detail level.** Less detail and More detail change how many levels below the shown folder are drawn
     (chapter 7).

R-8. **Filter.** A filter field limits the map to the files that match: by name mask, size, age, tag, attribute, file
     class and folder name, combined and negated, exactly as the grammar of chapter 8 says. Filtering never freezes
     the program.

R-9. **Colour tags.** Files and folders can be tagged red, yellow, green or blue, and all tags of a view removed at
     once; tags are shown on the blocks and can be filtered on (chapter 9).

R-10. **Colour styles.** The map is coloured in Flat Colors or by File Classes; the colours and the file classes can
      be changed (chapter 10).

R-11. **Free and unaccessible space.** For a whole partition, the free space and the space that could not be read can
      be shown as blocks of their own (chapter 11).

R-12. **Several views.** More than one map can be open at once, each in its own window inside the main window, with
      tiling, cascading and a window list (chapter 12).

R-13. **Live changes.** When "File system changes detection" is on, files that change on disk after the scan are
      updated in the map while it is open (chapter 4.6).

R-14. **Export.** The shown folder and everything below it can be exported to a text file through editable export
      configurations with a header, a detail template per element and a footer, with a live preview, and to a
      snapshot file that can be opened again later (chapter 13).

R-15. **Snapshots.** A saved snapshot can be opened from the start dialog, by dropping it on the dialog, or from the
      command line, and shows the map as it was when it was saved (chapters 3 and 13).

R-16. **Settings.** Edit > Preferences... opens the Settings window with the sections General, Geometry, Animation,
      Behavior, Look and Styles and every setting of chapter 14; the settings are kept between runs.

R-17. **Log console.** Scan warnings (a folder that cannot be read, a changed file that disappeared) are written to a
      log console window; refusals that are normal on Linux are not. The console never opens by itself: a sign in the
      status bar shows that it holds lines, and opens it on a click (chapter 15).

R-18. **Help.** The Help menu holds only "Support website" and "About". "About" (and F1) opens the About window,
      whose "Check for Update" checks by hand (the owner, Q60); "Support website" gets its function later. There are no help windows and no Donate button (the owner, 11 December
      2026; chapter 15.2).

R-19. **Command line.** The program accepts the commands scan, load, filter, export and autoclose (chapter 15.4).

R-20. **Keyboard.** Every function has the keys of chapter 17.

R-21. **Never lose the user's data.** The program never changes, moves or deletes a file on its own; the only action
      that can remove a file is the user's own choice of "Move to Trash" in the right-click menu, after a
      confirmation (chapter 6.5).

R-22. **Linux standards.** Settings in the user's configuration folder, Qt 6 for everything that Qt offers, the
      keyboard never grabbed (rule L-9), and packages for Linux (`.deb` and `.rpm`).

R-23. **What must be identical, and what may differ** (the owner, 11 December 2026). The main window, the map and
      the parts around it (toolbar, filter row, status bar, view windows) must be identical to the reference program
      in look and behaviour. Dialogs that pop up must offer the same functions, but need not look 100 % identical.
      The settings window will be completely reworked after the initial version; until then its look does not
      matter, only that every setting works.

R-24. **Running as root** (the owner, 12 December 2026). A second menu entry, "Chrono Disk Map (root)", starts the
      program as root through the desktop's password window, so the folders only root may read are measured too. As
      root it shows "(root)" in its title and never renames or trashes anything (chapter 15.5).

R-25. **A true Chrono application** (the owner, 12 December 2026). Chrono Disk Map follows
      the Chrono application requirements (`application-requirements.md`): the Settings window, the About window, language, theme,
      UI scaling, the update check, the factory reset and the fonts. Where that document and R-23 disagree, the
      document wins, with two exceptions: the 32 px toolbar icons stay (Q47), and there is no Localization section
      (Q45). Every text goes through `tr()` from roadmap step 21 on; from 2.0.47 on the program speaks the 13 languages
      of `application-requirements.md` 8.2 (roadmap step 28).
