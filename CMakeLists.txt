cmake_minimum_required(VERSION 3.16)

project(PowerGridMonitoring VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(APPLE AND EXISTS "/opt/homebrew/opt/qtbase")
    list(PREPEND CMAKE_PREFIX_PATH "/opt/homebrew/opt/qtbase")
endif()
if(APPLE AND EXISTS "/usr/local/opt/qtbase")
    list(PREPEND CMAKE_PREFIX_PATH "/usr/local/opt/qtbase")
endif()
if(APPLE AND EXISTS "/opt/homebrew/opt/qt")
    list(PREPEND CMAKE_PREFIX_PATH "/opt/homebrew/opt/qt")
endif()

option(POWERGRID_BUILD_GUI "Build the Qt 6 dashboard" ON)

add_library(powergrid_core
    src/SegmentTree.cpp
    src/HeavyLightDecomposition.cpp
    src/PowerGrid.cpp
    src/TreeValidator.cpp
    src/SampleCases.cpp
    src/ConsoleApp.cpp
)
target_include_directories(powergrid_core PUBLIC include)

if(MSVC)
    target_compile_options(powergrid_core PRIVATE /W4)
else()
    target_compile_options(powergrid_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(powergrid_tests tests/test_main.cpp)
target_link_libraries(powergrid_tests PRIVATE powergrid_core)
if(MSVC)
    target_compile_options(powergrid_tests PRIVATE /W4)
else()
    target_compile_options(powergrid_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_test(NAME powergrid_tests COMMAND powergrid_tests)

set(POWERGRID_GUI_SOURCES
    gui/MainWindow.cpp
    gui/GridSession.cpp
    gui/DashboardPage.cpp
    gui/PowerGridPage.cpp
    gui/HLDPage.cpp
    gui/SegmentTreePage.cpp
    gui/OperationsPage.cpp
    gui/TestCasesPage.cpp
    gui/AlgorithmPage.cpp
    gui/ZoomView.cpp
    gui/Icons.cpp
)

set(POWERGRID_HAS_GUI OFF)
if(POWERGRID_BUILD_GUI)
    find_package(Qt6 QUIET COMPONENTS Widgets)
    if(Qt6_FOUND)
        set(POWERGRID_HAS_GUI ON)
        set(CMAKE_AUTOMOC ON)
        add_library(powergrid_gui STATIC ${POWERGRID_GUI_SOURCES})
        target_include_directories(powergrid_gui PUBLIC gui include)
        target_link_libraries(powergrid_gui PUBLIC powergrid_core Qt6::Widgets)
        if(MSVC)
            target_compile_options(powergrid_gui PRIVATE /W4)
        else()
            target_compile_options(powergrid_gui PRIVATE -Wall -Wextra -Wpedantic)
        endif()

        add_executable(powergrid src/main.cpp)
        target_link_libraries(powergrid PRIVATE powergrid_gui)
        target_compile_definitions(powergrid PRIVATE POWERGRID_HAS_GUI=1)
        if(MSVC)
            target_compile_options(powergrid PRIVATE /W4)
        else()
            target_compile_options(powergrid PRIVATE -Wall -Wextra -Wpedantic)
        endif()

        add_executable(powergrid_gui_smoke tests/gui_smoke.cpp)
        target_link_libraries(powergrid_gui_smoke PRIVATE powergrid_gui)
        set_target_properties(powergrid_gui_smoke PROPERTIES AUTOMOC OFF)
        if(MSVC)
            target_compile_options(powergrid_gui_smoke PRIVATE /W4)
        else()
            target_compile_options(powergrid_gui_smoke PRIVATE -Wall -Wextra -Wpedantic)
        endif()
        add_test(NAME powergrid_gui_smoke COMMAND powergrid_gui_smoke)
        set_tests_properties(powergrid_gui_smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
        message(STATUS "Qt ${Qt6_VERSION} found. Dashboard will be built.")
    else()
        message(WARNING
            "Qt 6 Widgets was not found. Building console-only powergrid. "
            "Install Qt 6, set CMAKE_PREFIX_PATH to the Qt kit, and reconfigure.")
    endif()
endif()

if(NOT POWERGRID_HAS_GUI)
    add_executable(powergrid src/main.cpp)
    target_link_libraries(powergrid PRIVATE powergrid_core)
    if(MSVC)
        target_compile_options(powergrid PRIVATE /W4)
    else()
        target_compile_options(powergrid PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()
