cmake_minimum_required(VERSION 3.21)
project(chrono-disk-map VERSION 0.0.1 LANGUAGES CXX)

# --- Version ------------------------------------------------------------
# CMakeLists.txt 0.0.1

# --- Version history ----------------------------------------------------
# v0.0.1: Initial release

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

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
