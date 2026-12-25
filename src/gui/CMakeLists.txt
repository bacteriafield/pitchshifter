## The front panel, in QML: Panel (panel.cpp) is what the unit does, view/ is how
## it looks.
##
##   build/bin/pitchshifter-gui

find_package(Qt6 6.2 COMPONENTS Quick QuickControls2 QUIET)
if(NOT Qt6Quick_FOUND OR NOT Qt6QuickControls2_FOUND)
    message(FATAL_ERROR "Qt 6 Quick not found: the front panel needs it. Install it with
  Fedora          sudo dnf install qt6-qtdeclarative-devel
  Debian, Ubuntu  sudo apt install qt6-declarative-dev libqt6opengl6-dev libgl-dev qml6-module-qtquick-controls qml6-module-qtquick-templates qml6-module-qtquick-layouts qml6-module-qtquick-window qml6-module-qtqml-workerscript
  Arch            sudo pacman -S qt6-declarative
  macOS           brew install qt
or build only the text prompt with -DBUILD_GUI=OFF")
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

add_library(Panel OBJECT panel.cpp panel.h)
target_link_libraries(Panel PUBLIC PitchShifter::Core Qt6::Core)

add_executable(pitchshifter-gui WIN32 main.cpp panel.qrc)
target_link_libraries(pitchshifter-gui PRIVATE Panel Qt6::Quick Qt6::QuickControls2)
install(TARGETS pitchshifter-gui RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(UNIX AND NOT APPLE)
    # The application menu entry and its icon
    install(FILES ${CMAKE_SOURCE_DIR}/pkg/linux/pitchshifter.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES ${CMAKE_SOURCE_DIR}/pkg/linux/pitchshifter.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps)
endif()

if(BUILD_TESTS)
    find_package(Qt6 6.2 COMPONENTS Test QUIET)
endif()
if(BUILD_TESTS AND Qt6Test_FOUND)
    # Clicks through the real QML without a display, saving presets in its own directory
    add_executable(panel_check ${CMAKE_SOURCE_DIR}/tests/panel_check.cpp panel.qrc)
    target_link_libraries(panel_check PRIVATE Panel Qt6::Quick Qt6::QuickControls2 Qt6::Test)
    file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/panel_check)
    add_test(NAME panel_check COMMAND panel_check WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/panel_check)
    set_tests_properties(panel_check PROPERTIES ENVIRONMENT
        "PITCHSHIFTER_DATA=.;QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
endif()

## In ALL, so every build ends with the panel open. Not on CI, which has no
## display, and "|| true" because a panel that can't start isn't a failed build.
if(OPEN_GUI_AFTER_BUILD AND NOT WIN32 AND NOT DEFINED ENV{CI})
    set(RUN_GUI_IN_ALL ALL)
endif()
if(NOT WIN32)
    add_custom_target(run-gui ${RUN_GUI_IN_ALL}
        COMMAND pitchshifter-gui || true
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        USES_TERMINAL
    )
    if(TARGET PitchShifter)
        add_dependencies(run-gui PitchShifter)   # a failed compile opens nothing
    endif()
endif()
