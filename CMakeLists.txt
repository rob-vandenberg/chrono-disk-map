cmake_minimum_required(VERSION 3.21)
project(chrono-disk-map VERSION 0.0.5 LANGUAGES CXX)

# --- Version ------------------------------------------------------------
# CMakeLists.txt 0.0.5

# --- Version history ----------------------------------------------------
# v0.0.5: The map layout
# v0.0.4: The scan
# v0.0.3: The mount table and the real disk partitions
# v0.0.2: The core library (the tree in memory, sizes as text)
# v0.0.1: Initial release

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# The core: everything without windows (the tree in memory, the scan, the layout), tested without a screen
add_library(chrono_disk_map_core STATIC
    src/core/file_tree.cpp
    src/core/file_tree.h
    src/core/folder_reader.cpp
    src/core/folder_reader.h
    src/core/map_layout.cpp
    src/core/map_layout.h
    src/core/mount_table.cpp
    src/core/mount_table.h
    src/core/name_store.cpp
    src/core/name_store.h
    src/core/scanner.cpp
    src/core/scanner.h
    src/core/size_text.cpp
    src/core/size_text.h
)
target_include_directories(chrono_disk_map_core PUBLIC src)
target_link_libraries(chrono_disk_map_core PUBLIC Qt6::Core)

# The start of the program, shared by the program and its tests
add_library(chrono_disk_map_app STATIC
    src/app/qt_arguments.cpp
    src/app/qt_arguments.h
)
target_include_directories(chrono_disk_map_app PUBLIC src)
target_link_libraries(chrono_disk_map_app PUBLIC Qt6::Core)

qt_add_executable(chrono-disk-map src/app/main.cpp)
target_link_libraries(chrono-disk-map PRIVATE chrono_disk_map_app Qt6::Widgets)
target_compile_definitions(chrono-disk-map PRIVATE CHRONO_DISK_MAP_VERSION="${PROJECT_VERSION}")
# The application icon is taken from art/ only (G-51)
qt_add_resources(chrono-disk-map "art" PREFIX "/" BASE art FILES art/chrono-disk-map.svg)

enable_testing()
add_subdirectory(tests)
