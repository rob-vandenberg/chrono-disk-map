# --- Version ------------------------------------------------------------
# tests/CMakeLists.txt 2.0.54

# --- Version history ----------------------------------------------------
# v2.0.54: test_about_window replaces test_about_box: the shared CAboutBox
# v2.0.47: The user interface tests run with the computer's language set to US English, whatever this machine's
# v1.0.44: test_single_instance
# v1.0.43: test_keyboard_shortcuts
# v1.0.34: test_about_box
# v1.0.33: test_update, test_release_check and test_program_restart with its probe
# v1.0.31: The test of the Settings window replaces the test of the settings dialog
# v1.0.30: The test of the UI scaling, on an offscreen screen of 1920 x 1080
# v1.0.29: The test of the live language switch
# v1.0.28: The test of the theme and the fonts
# v0.2.21: The tests of the command line
# v0.2.20: The test of the settings window
# v0.2.19: The test of snapshots
# v0.2.18: The test of the export
# v0.1.16: The test of the desktop files and menu additions
# v0.1.13: The test of the filter
# v0.0.9: The test of the ages as text
# v0.0.8: The test of the views and the map
# v0.0.7: The test of the start dialog
# v0.0.6: The test of the main window, run without a screen
# v0.0.5: The test of the map layout
# v0.0.4: The test of the scan
# v0.0.3: The test of the mount table
# v0.0.2: The tests of the core: sizes as text, the tree in memory
# v0.0.1: Initial release

find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(test_qt_arguments test_qt_arguments.cpp)
target_link_libraries(test_qt_arguments PRIVATE chrono_disk_map_app Qt6::Test)
add_test(NAME test_qt_arguments COMMAND test_qt_arguments)
set_tests_properties(test_qt_arguments PROPERTIES TIMEOUT 20)

qt_add_executable(test_single_instance test_single_instance.cpp)
target_link_libraries(test_single_instance PRIVATE chrono_disk_map_app Qt6::Test)
add_test(NAME test_single_instance COMMAND test_single_instance)
set_tests_properties(test_single_instance PROPERTIES TIMEOUT 20)

# A test of the core, without a screen
function(add_core_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE chrono_disk_map_core Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 60)
endfunction()

add_core_test(test_size_text)
add_core_test(test_file_tree)
add_core_test(test_mount_table)
add_core_test(test_scanner)
add_core_test(test_map_layout)
add_core_test(test_age_text)
add_core_test(test_filter)
add_core_test(test_desktop_files)
add_core_test(test_export)
add_core_test(test_snapshot)
add_core_test(test_command_line)

# A test of the user interface, run without a screen
function(add_ui_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE chrono_disk_map_ui Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LC_ALL=en_US.UTF-8;LANGUAGE=en_US")
endfunction()

add_ui_test(test_main_window)
add_ui_test(test_start_dialog)
add_ui_test(test_views)
add_ui_test(test_export_window)
add_ui_test(test_appearance)
target_compile_definitions(test_appearance PRIVATE CHRONO_DISK_MAP_FONTS="${PROJECT_SOURCE_DIR}/fonts")
add_ui_test(test_settings_window)
add_ui_test(test_keyboard_shortcuts)
add_ui_test(test_update)
add_ui_test(test_about_window)
add_core_test(test_release_check)
# The restart: a probe program that is the old copy, and the test that runs it (application-requirements.md 11.5)
qt_add_executable(restart_probe restart_probe.cpp)
target_link_libraries(restart_probe PRIVATE chrono_disk_map_ui)
add_ui_test(test_program_restart)
add_dependencies(test_program_restart restart_probe)
add_ui_test(test_language_switch)

# The UI scaling, offscreen on a screen of 1920 x 1080, so 200% is never cut down to the screen
# (application-requirements.md 10.8 trap 19)
qt_add_executable(test_ui_scaling test_ui_scaling.cpp)
target_link_libraries(test_ui_scaling PRIVATE chrono_disk_map_ui Qt6::Test)
add_test(NAME test_ui_scaling COMMAND test_ui_scaling)
set_tests_properties(test_ui_scaling PROPERTIES TIMEOUT 60
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen:configfile=${CMAKE_CURRENT_SOURCE_DIR}/offscreen_1920x1080.json;LC_ALL=en_US.UTF-8;LANGUAGE=en_US")
add_ui_test(test_command_runner)
