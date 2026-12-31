cmake_minimum_required(VERSION 3.21)

if(POLICY CMP0141)
    cmake_policy(SET CMP0141 NEW)
endif()

# Parse canonical semantic version from AeroCore/Version.h (single source of truth)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/AeroCore/Version.h" _pp_version_header)
string(REGEX MATCH "#define[ \t]+POCKETPILOT_VERSION_MAJOR[ \t]+([0-9]+)" _ "${_pp_version_header}")
set(_pp_ver_major "${CMAKE_MATCH_1}")
string(REGEX MATCH "#define[ \t]+POCKETPILOT_VERSION_MINOR[ \t]+([0-9]+)" _ "${_pp_version_header}")
set(_pp_ver_minor "${CMAKE_MATCH_1}")
string(REGEX MATCH "#define[ \t]+POCKETPILOT_VERSION_PATCH[ \t]+([0-9]+)" _ "${_pp_version_header}")
set(_pp_ver_patch "${CMAKE_MATCH_1}")
if("${_pp_ver_major}" STREQUAL "" OR "${_pp_ver_minor}" STREQUAL "" OR "${_pp_ver_patch}" STREQUAL "")
    message(FATAL_ERROR "Failed to parse POCKETPILOT_VERSION_* macros from AeroCore/Version.h")
endif()

project(PocketPilot
    VERSION "${_pp_ver_major}.${_pp_ver_minor}.${_pp_ver_patch}"
    DESCRIPTION "C++17 / Qt 6 Aviation Flight Computer & High-Altitude Aerodynamics Workbench"
    LANGUAGES CXX
)

option(POCKETPILOT_BUILD_GUI "Build the Qt 6 desktop GUI application" ON)
option(POCKETPILOT_BUILD_TESTS "Build standalone headless AeroCore verification test suites" ON)
option(POCKETPILOT_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(pocketpilot_apply_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive- /sdl /utf-8 /fp:precise)
        if(POCKETPILOT_WARNINGS_AS_ERRORS)
            target_compile_options(${target_name} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
        if(POCKETPILOT_WARNINGS_AS_ERRORS)
            target_compile_options(${target_name} PRIVATE -Werror)
        endif()
    endif()
endfunction()

# -----------------------------------------------------------------------------
# 1. Headless, UI-Independent Aeronautical Physics & Navigation Library
# -----------------------------------------------------------------------------
add_library(AeroCore STATIC
    AeroCore/AtmosphereModel.h
    AeroCore/AtmosphereModel.cpp
    AeroCore/CompressibilityModel.h
    AeroCore/CompressibilityModel.cpp
    AeroCore/FlightEnvelope.h
    AeroCore/FlightEnvelope.cpp
    AeroCore/NavigationCore.h
    AeroCore/NavigationCore.cpp
    AeroCore/UnitConverter.h
    AeroCore/Version.h
)
add_library(AeroCore::AeroCore ALIAS AeroCore)

target_include_directories(AeroCore
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}"
)

pocketpilot_apply_warnings(AeroCore)

# -----------------------------------------------------------------------------
# 2. Headless Verification Tests (No Qt dependency — runs in Debug & Release)
# -----------------------------------------------------------------------------
if(POCKETPILOT_BUILD_TESTS)
    include(CTest)

    add_executable(AerodynamicsVerification
        Tests/AerodynamicsVerification.cpp
        Tests/TestMacros.h
    )
    target_link_libraries(AerodynamicsVerification PRIVATE AeroCore::AeroCore)

    add_executable(E6BComprehensiveTests
        Tests/E6BComprehensiveTests.cpp
        Tests/TestMacros.h
    )
    target_link_libraries(E6BComprehensiveTests PRIVATE AeroCore::AeroCore)

    pocketpilot_apply_warnings(AerodynamicsVerification)
    pocketpilot_apply_warnings(E6BComprehensiveTests)

    add_test(NAME AeroCore.AerodynamicsVerification COMMAND AerodynamicsVerification)
    add_test(NAME AeroCore.E6BComprehensiveTests COMMAND E6BComprehensiveTests)
endif()

# -----------------------------------------------------------------------------
# 3. Qt 6 Desktop Application (Optional so headless CI can test AeroCore alone)
# -----------------------------------------------------------------------------
if(POCKETPILOT_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Svg)

    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)

    set(POCKETPILOT_GUI_SOURCES
        main.cpp
        PocketPilot.h
        PocketPilot.cpp
        PocketPilot.qrc
        Tabs/UiHelpers.h
        Tabs/HighAltitudeTab.h
        Tabs/HighAltitudeTab.cpp
        Tabs/WindNavTab.h
        Tabs/WindNavTab.cpp
        Tabs/AltimetryTab.h
        Tabs/AltimetryTab.cpp
        Tabs/AirspeedLabTab.h
        Tabs/AirspeedLabTab.cpp
        Tabs/FlightPlanTab.h
        Tabs/FlightPlanTab.cpp
        Tabs/ClimbDescentTab.h
        Tabs/ClimbDescentTab.cpp
        Tabs/E6BWheelTab.h
        Tabs/E6BWheelTab.cpp
        Tabs/RunwayHoldTab.h
        Tabs/RunwayHoldTab.cpp
        Tabs/ConverterLogTab.h
        Tabs/ConverterLogTab.cpp
        Widgets/AviationIcons.h
        Widgets/AviationIcons.cpp
        Widgets/ThemeManager.h
        Widgets/ThemeManager.cpp
        Widgets/AtmosphereChartWidget.h
        Widgets/AtmosphereChartWidget.cpp
        Widgets/FlightEnvelopeWidget.h
        Widgets/FlightEnvelopeWidget.cpp
        Widgets/WindTriangleWidget.h
        Widgets/WindTriangleWidget.cpp
        Widgets/E6BCircularWidget.h
        Widgets/E6BCircularWidget.cpp
        Widgets/RunwayCrosswindWidget.h
        Widgets/RunwayCrosswindWidget.cpp
        Widgets/HoldingPatternWidget.h
        Widgets/HoldingPatternWidget.cpp
    )

    if(WIN32)
        list(APPEND POCKETPILOT_GUI_SOURCES PocketPilot.rc)
    endif()

    add_executable(PocketPilot WIN32 ${POCKETPILOT_GUI_SOURCES})
    target_link_libraries(PocketPilot
        PRIVATE
            AeroCore::AeroCore
            Qt6::Core
            Qt6::Gui
            Qt6::Widgets
            Qt6::Svg
    )

    pocketpilot_apply_warnings(PocketPilot)
    if(MSVC)
        target_compile_options(PocketPilot PRIVATE
            /external:anglebrackets /external:W0
            $<$<CONFIG:Release>:/Z7>
        )
        target_link_options(PocketPilot PRIVATE
            $<$<CONFIG:Release>:/DEBUG /OPT:REF /OPT:ICF>
        )
    endif()
endif()
