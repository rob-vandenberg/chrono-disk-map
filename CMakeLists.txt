cmake_minimum_required(VERSION 3.21)
project(chrono-disk-map VERSION 2.0.54 LANGUAGES CXX)

# --- Version ------------------------------------------------------------
# CMakeLists.txt 2.0.54

# --- Version history ----------------------------------------------------
# v2.0.54: The About window is the shared CAboutBox; scroll bars of section 2.6; LICENSE read from the package
# v2.0.53: The About box's licence field border in the frame colour, with rounded corners
# v2.0.52: Scroll bar margin on the sides only, none at the ends
# v2.0.51: The About box's scroll bar drawn by the style like every other one
# v2.0.50: 2 pixels of room around every scroll bar; Check Now's answer keeps the window's height
# v2.0.49: The scroll bar groove in the colour of lists and fields
# v2.0.48: Settings deleted when it closes; Check Now's answer after a click; button corners above 100%
# v2.0.47: 13 languages (the owner set 2.0); Noto Sans JP beside the program in fonts/
# v1.0.46: Page Up and Page Down change the Settings section
# v1.0.45: The detail tips in their old wording
# v1.0.44: Single instance (application-requirements.md 17)
# v1.0.43: Settings > Keyboard shortcuts (application-requirements.md 19)
# v1.0.42: About, Export, Log console and start dialog keep their size; Properties a fixed dialog box
# v1.0.41: The whole slider in the named colours; theme and style files at their newest version; Settings 760 x 529
# v1.0.40: CMessageBox (c_message_box.cpp, copied unchanged from the shared code)
# v1.0.39: The start dialog says "A folder..."
# v1.0.38: Page gaps measured from what is drawn (drawn_column, drawn_gap, drawn_room); Settings 760 x 526
# v1.0.37: Settings first and smallest 760 x 566, the exact fit of General
# v1.0.36: Settings first and smallest 760 x 563, the content only
# v1.0.35: The last check at 31 scales: message boxes, Properties and the colour squares follow the scale
# v1.0.34: The About window; the program icon and the licence in the UI library
# v1.0.33: The update check, the restart and the factory reset (Qt Network, release_check, updater)
# v1.0.32: Settings > General: Language, Theme and UI scaling
# v1.0.31: The Settings window (Edit > Preferences...) replaces the settings dialog
# v1.0.30: UI scaling: every size, window and the map scale with it
# v1.0.29: Every text translatable: the translations, the update_translations step, the language switch
# v1.0.28: The program's own theme and fonts: the shared Chrono theme and style files, Noto Sans, the theme icons
# v1.0.27: Version 1.0 (the owner): the rework into a true Chrono application starts with the documents
# v0.3.26: Open containing folder selects the element in the file manager; an app description for Discover
# v0.3.25: Every icon drawn by us, in art/
# v0.3.24: The detail level stops at the deepest folder and shows in the status bar
# v0.3.23: Quieter log with a status bar sign; running as root
# v0.2.22: Autoclose waits for the scan
# v0.2.21: The command line
# v0.2.20: Edit > Configure
# v0.2.19: Snapshots
# v0.2.18: The export
# v0.2.17: Changes on the disk, the log console
# v0.1.16: The full right-click menu
# v0.1.15: Several views, the new master scan and the scan of a view
# v0.1.14: The colour tags and the right-click menu
# v0.1.13: The filter
# v0.0.12: The scan's progress in the status bar
# v0.0.11: The install rule and the switch for the tests, for the packages
# v0.0.10: The space of a partition; the colour styles
# v0.0.9: Ages as text for the tooltips
# v0.0.8: The views and the map drawing
# v0.0.7: The start dialog
# v0.0.6: The user-interface library: the main window, the settings, our own icons
# v0.0.5: The map layout
# v0.0.4: The scan
# v0.0.3: The mount table and the real disk partitions
# v0.0.2: The core library (the tree in memory, sizes as text)
# v0.0.1: Initial release

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS DBus Network Widgets LinguistTools)
include(cmake/ChronoDiskMapTranslations.cmake)

# The core: everything without windows (the tree in memory, the scan, the layout), tested without a screen
add_library(chrono_disk_map_core STATIC
    src/core/release_check.cpp
    src/core/release_check.h
    src/core/version.cpp
    src/core/version.h
    src/core/age_text.cpp
    src/core/age_text.h
    src/core/applications.cpp
    src/core/applications.h
    src/core/desktop_entry.cpp
    src/core/desktop_entry.h
    src/core/file_tree.cpp
    src/core/file_tree.h
    src/core/filter.cpp
    src/core/filter.h
    src/core/change_watcher.cpp
    src/core/change_watcher.h
    src/core/command_line.cpp
    src/core/command_line.h
    src/core/root_mode.h
    src/core/export_configurations.cpp
    src/core/export_configurations.h
    src/core/export_template.cpp
    src/core/export_template.h
    src/core/filter_run.cpp
    src/core/filter_run.h
    src/core/folder_reader.cpp
    src/core/folder_reader.h
    src/core/launcher.cpp
    src/core/launcher.h
    src/core/map_layout.cpp
    src/core/map_layout.h
    src/core/mount_table.cpp
    src/core/mount_table.h
    src/core/name_store.cpp
    src/core/name_store.h
    src/core/partition_space.cpp
    src/core/partition_space.h
    src/core/scanner.cpp
    src/core/scanner.h
    src/core/service_menus.cpp
    src/core/service_menus.h
    src/core/size_text.cpp
    src/core/snapshot.cpp
    src/core/snapshot.h
    src/core/us_english.cpp
    src/core/us_english.h
    src/core/size_text.h
)
target_include_directories(chrono_disk_map_core PUBLIC src)
target_link_libraries(chrono_disk_map_core PUBLIC Qt6::Core)
target_compile_definitions(chrono_disk_map_core PRIVATE CHRONO_DISK_MAP_VERSION="${PROJECT_VERSION}")
# The translations inside the core library, so the program and every test have the same US English plural forms
chrono_disk_map_add_translations(chrono_disk_map_core)

# The user interface: the windows, the map, the settings; the icons from art/ (G-51)
add_library(chrono_disk_map_ui STATIC
    src/ui/app_settings.cpp
    src/ui/app_settings.h
    src/ui/command_runner.cpp
    src/ui/command_runner.h
    src/ui/export_window.cpp
    src/ui/export_window.h
    src/ui/file_clipboard.cpp
    src/ui/file_clipboard.h
    src/ui/file_manager.cpp
    src/ui/file_manager.h
    src/ui/log_console.cpp
    src/ui/log_console.h
    src/ui/main_window.cpp
    src/ui/main_window.h
    src/ui/map_colours.cpp
    src/ui/map_colours.h
    src/ui/map_widget.cpp
    src/ui/map_widget.h
    src/ui/properties_dialog.cpp
    src/ui/properties_dialog.h
    src/ui/start_dialog.cpp
    src/ui/start_dialog.h
    src/ui/status_progress.cpp
    src/ui/status_progress.h
    src/ui/program_restart.cpp
    src/ui/program_restart.h
    src/ui/update_available_dialog.cpp
    src/ui/update_available_dialog.h
    src/ui/updater.cpp
    src/ui/updater.h
    src/ui/view_manager.cpp
    src/ui/view_manager.h
    src/ui/view_window.cpp
    src/ui/view_window.h
    src/ui/indented_menu_style.cpp
    src/ui/language_switch.cpp
    src/ui/language_switch.h
    src/ui/indented_menu_style.h
    src/ui/window_spacing.cpp
    src/ui/window_spacing.h
    src/ui/toolbar_icon.cpp
    src/ui/toolbar_icon.h
    src/ui/c_about_box.cpp
    src/ui/keyboard_shortcuts.cpp
    src/ui/c_message_box.cpp
    src/ui/c_message_box.h
    src/ui/c_about_box.h
    src/ui/fixed_dialog.cpp
    src/ui/fixed_dialog.h
    src/ui/window_place.cpp
    src/ui/window_place.h
    src/ui/settings/section_general.cpp
    src/ui/settings/section_general.h
    src/ui/settings/section_map.cpp
    src/ui/settings/section_map.h
    src/ui/settings/section_styles.cpp
    src/ui/settings/section_shortcuts.cpp
    src/ui/settings/key_capture_dialog.cpp
    src/ui/settings/section_styles.h
    src/ui/settings/drawn_column.cpp
    src/ui/settings/drawn_column.h
    src/ui/settings/drawn_gap.cpp
    src/ui/settings/drawn_gap.h
    src/ui/settings/drawn_room.cpp
    src/ui/settings/drawn_room.h
    src/ui/settings/settings_section.cpp
    src/ui/settings/settings_section.h
    src/ui/settings/settings_sections.cpp
    src/ui/settings/settings_sections.h
    src/ui/settings/settings_window.cpp
    src/ui/settings/settings_window.h
    src/ui/settings/appearance.cpp
    src/ui/settings/appearance.h
    src/ui/settings/exact_font.cpp
    src/ui/settings/exact_font.h
    src/ui/settings/program_scale.cpp
    src/ui/settings/program_scale.h
    src/ui/settings/scaled_sizes.cpp
    src/ui/settings/scaled_sizes.h
    src/ui/settings/scaled_style.cpp
    src/ui/settings/scaled_style.h
    src/ui/settings/theme.cpp
    src/ui/settings/theme.h
    src/ui/settings/theme_painter.cpp
    src/ui/settings/theme_painter.h
)
# The shared Chrono files (src/ui/settings/, copied whole) include each other as "settings/..." from src/ui
target_include_directories(chrono_disk_map_ui PUBLIC src/ui)
target_link_libraries(chrono_disk_map_ui PUBLIC chrono_disk_map_core Qt6::DBus Qt6::Network Qt6::Widgets)
# The program's own fonts, Noto Sans and Noto Sans Mono (application-requirements.md 14)
qt_add_resources(chrono_disk_map_ui "fonts" PREFIX "/fonts" BASE fonts FILES
    fonts/NotoSans-Regular.ttf
    fonts/NotoSans-Bold.ttf
    fonts/NotoSansMono-Regular.ttf
)
# The icons Qt asks the style for (OK, Cancel, Close, message boxes, file dialogs), once per theme (9.4)
file(GLOB chrono_disk_map_theme_icons RELATIVE "${PROJECT_SOURCE_DIR}" CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/art/icons-dark/*.svg" "${PROJECT_SOURCE_DIR}/art/icons-light/*.svg")
qt_add_resources(chrono_disk_map_ui "theme_icons" PREFIX "/" FILES ${chrono_disk_map_theme_icons})
qt_add_resources(chrono_disk_map_ui "icons" PREFIX "/" BASE art FILES
    art/icon-dismiss.svg
    art/icon-export-delete.svg
    art/icon-export-export.svg
    art/icon-export-import.svg
    art/icon-export-save.svg
    art/icon-export-store.svg
    art/icon-menu-compress.svg
    art/icon-menu-copy.svg
    art/icon-menu-cut.svg
    art/icon-menu-properties.svg
    art/icon-menu-send-to-device.svg
    art/icon-menu-terminal.svg
    art/icon-pencil.svg
    art/icon-settings-animation.svg
    art/icon-settings-behavior.svg
    art/icon-settings-geometry.svg
    art/icon-settings-look.svg
    art/icon-settings-styles.svg
    art/icon-status-detail.svg
    art/icon-status-warning.svg
    art/icon-trash.svg
    art/partition-hard-disk.svg
    art/partition-optical.svg
    art/partition-removable.svg
    art/partition-solid-state.svg
    art/place-folder.svg
    art/place-home.svg
    art/toolbar-back.svg
    art/toolbar-file-classes.svg
    art/toolbar-forward.svg
    art/toolbar-free-space.svg
    art/toolbar-home.svg
    art/toolbar-less-detail.svg
    art/toolbar-master-scan.svg
    art/toolbar-more-detail.svg
    art/toolbar-new-view.svg
    art/toolbar-scan-view.svg
    art/toolbar-unknown-space.svg
    art/toolbar-upper-level.svg
)

# The start of the program, shared by the program and its tests
add_library(chrono_disk_map_app STATIC
    src/app/qt_arguments.cpp
    src/app/qt_arguments.h
    src/app/single_instance.cpp
    src/app/single_instance.h
)
target_include_directories(chrono_disk_map_app PUBLIC src)
target_link_libraries(chrono_disk_map_app PUBLIC Qt6::Core Qt6::Network)

qt_add_executable(chrono-disk-map src/app/main.cpp)
target_link_libraries(chrono-disk-map PRIVATE chrono_disk_map_app chrono_disk_map_ui Qt6::Widgets)
target_compile_definitions(chrono-disk-map PRIVATE CHRONO_DISK_MAP_VERSION="${PROJECT_VERSION}")
# The application icon is taken from art/ only (G-51)
qt_add_resources(chrono_disk_map_ui "art" PREFIX "/" BASE art FILES art/chrono-disk-map.svg)
# The project's own LICENSE, for the About window of a copy that runs from its source (application-requirements.md 16)
target_compile_definitions(chrono_disk_map_ui PRIVATE CHRONO_DISK_MAP_SOURCE_LICENSE="${PROJECT_SOURCE_DIR}/LICENSE")

install(TARGETS chrono-disk-map RUNTIME DESTINATION .)

# The Japanese font (Noto Sans JP, OFL): files beside the program in fonts/, read only on a computer without a Japanese
# font (application-requirements.md 8.3 item 8). Files, not resources: 9 MB the program reads only when it needs them.
set(chrono_disk_map_japanese_fonts
    "${PROJECT_SOURCE_DIR}/fonts/NotoSansJP-Regular.otf"
    "${PROJECT_SOURCE_DIR}/fonts/NotoSansJP-Bold.otf")
add_custom_command(TARGET chrono-disk-map POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:chrono-disk-map>/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${chrono_disk_map_japanese_fonts} "$<TARGET_FILE_DIR:chrono-disk-map>/fonts")
install(FILES ${chrono_disk_map_japanese_fonts} DESTINATION fonts)

option(CHRONO_DISK_MAP_BUILD_TESTS "Build the tests (a release build leaves them out)" ON)
if(CHRONO_DISK_MAP_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
