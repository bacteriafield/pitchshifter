cmake_minimum_required(VERSION 3.16)
project(PitchShifter VERSION 0.0.2 DESCRIPTION "An vocal 300 like" LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Force Homebrew prefix for Apple Silicon
if(APPLE)
    set(HOMEBREW_PREFIX "/opt/homebrew")
    include_directories(${HOMEBREW_PREFIX}/include)
    link_directories(${HOMEBREW_PREFIX}/lib)
endif()

set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_SOURCE_DIR}/cmake)
include(GNUInstallDirs)

## Path to source-code
set(SRC_DIR ${CMAKE_SOURCE_DIR}/src)
set(CORE_DIR ${SRC_DIR}/core)

#############################################################################
##
##   cmake -S . -B build && cmake --build build     build everything, then open the front panel
##   ctest --test-dir build --output-on-failure     run the checks
##   cmake --build build --target run-gui           open the front panel
##
##   src/core   PitchShifterCore   engine, effects, presets, PortAudio driver
##   src/cli    PitchShifter       command-line program
##   src/qml    pitchshifter-qml   the front panel, in QML
##   src/gui    pcore.so           the engine as a Lua module, + pitchshifter-gui
##
#############################################################################

option(ENABLE_QT   "Build the Qt object helpers (src/core/object.cpp)" ON)
option(BUILD_CLI   "Build the PitchShifter command-line program" ON)
option(BUILD_QML   "Build the QML front panel (needs Qt 6 Quick)" ON)
option(BUILD_GUI   "Build the Lua/IUP front panel (needs Lua 5.4 headers)" ON)
option(BUILD_TESTS "Register the ctest checks" ON)
option(OPEN_GUI_AFTER_BUILD "Open the front panel at the end of every build" ON)
set(IUP_BUNDLE_DIR "" CACHE PATH "IUP runtime to install with the panel (see pkg/fetch-iup.sh)")

set(VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(VERSION_PATCH ${PROJECT_VERSION_PATCH})
set(DISPLAY_VERSION "${PROJECT_VERSION}")

execute_process(
    COMMAND git rev-parse --short HEAD
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_VARIABLE GIT_REVISION
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)
if(NOT GIT_REVISION)
    set(GIT_REVISION "unknown")
endif()

#############################################################################
## Dependencies

## PortAudio: pkg-config first, cmake/findPortAudio.cmake as the fallback
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(PORTAUDIO QUIET IMPORTED_TARGET portaudio-2.0)
endif()

if(TARGET PkgConfig::PORTAUDIO)
    set(PORTAUDIO_TARGET PkgConfig::PORTAUDIO)
else()
    include(findPortAudio)
    set(PORTAUDIO_TARGET PortAudio::PortAudio)
endif()

if(NOT TARGET ${PORTAUDIO_TARGET})
    message(FATAL_ERROR "PortAudio not found! Install with 'sudo apt install portaudio19-dev' or 'brew install portaudio'")
endif()
set(HAVE_PORTAUDIO 1)

find_package(Threads REQUIRED)

## Qt: only the object helpers use it, and nothing links those yet
if(ENABLE_QT)
    find_package(Qt6 COMPONENTS Core QUIET)
    if(Qt6_FOUND)
        set(QT_LIBS Qt6::Core)
    else()
        find_package(Qt5 COMPONENTS Core QUIET)
        if(Qt5_FOUND)
            set(QT_LIBS Qt5::Core)
        else()
            message(STATUS "Qt not found -- skipping the Qt object helpers")
        endif()
    endif()
endif()

## Generated after the dependencies, so the HAVE_* defines are right
configure_file(
    ${CORE_DIR}/config.h.in
    ${CORE_DIR}/config.h
    @ONLY
)

#############################################################################
## Targets

if(BUILD_TESTS)
    enable_testing()
endif()

add_subdirectory(src/core)

if(BUILD_TESTS)
    add_executable(mix_check tests/mix_check.cpp)
    target_link_libraries(mix_check PRIVATE PitchShifter::Core)
    add_test(NAME mix_check COMMAND mix_check)

    # Records files where it runs, so it gets a disposable directory
    add_executable(record_check tests/record_check.cpp)
    target_link_libraries(record_check PRIVATE PitchShifter::Core)
    file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/record_check)
    add_test(NAME record_check COMMAND record_check WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/record_check)
endif()

if(BUILD_CLI)
    add_subdirectory(src/cli)
endif()

# First, so that a build ends by opening this panel and not the Lua one
if(BUILD_QML)
    add_subdirectory(src/qml)
endif()

if(BUILD_GUI)
    add_subdirectory(src/gui)
endif()

#############################################################################
## Install headers

install(DIRECTORY ${SRC_DIR}/core/audio/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/pitchshifter/core/audio
    FILES_MATCHING PATTERN "*.h"
)

install(FILES ${CORE_DIR}/config.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/pitchshifter
)

#############################################################################
## Packages: cpack -G "DEB;RPM" (the release workflow runs it)

install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/pitchshifter)

set(CPACK_PACKAGE_NAME pitchshifter)
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Virtual vocal effects pedal inspired by the DigiTech Vocal 300")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/bacteriafield/pitchshifter")
set(CPACK_PACKAGE_CONTACT "bacteriafield <bacteriafield@users.noreply.github.com>")
set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
set(CPACK_DEBIAN_PACKAGE_SECTION sound)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_RPM_PACKAGE_LICENSE MIT)
set(CPACK_RPM_PACKAGE_GROUP Applications/Multimedia)
set(CPACK_RPM_SPEC_MORE_DEFINE "%define _build_id_links none")
include(CPack)
