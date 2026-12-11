# --- Version ------------------------------------------------------------
# tests/CMakeLists.txt 0.0.1

# --- Version history ----------------------------------------------------
# v0.0.1: Initial release

find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(test_qt_arguments test_qt_arguments.cpp)
target_link_libraries(test_qt_arguments PRIVATE chrono_disk_map_app Qt6::Test)
add_test(NAME test_qt_arguments COMMAND test_qt_arguments)
set_tests_properties(test_qt_arguments PROPERTIES TIMEOUT 20)
