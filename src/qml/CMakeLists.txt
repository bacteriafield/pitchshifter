## The front panel, in QML: Panel (panel.cpp) is what the unit does, view/ is how
## it looks.
##
##   build/bin/pitchshifter-qml

find_package(Qt6 6.2 COMPONENTS Quick QuickControls2 QUIET)
if(NOT Qt6Quick_FOUND OR NOT Qt6QuickControls2_FOUND)
    message(WARNING "Qt 6 Quick not found -- the QML panel is not built")
    return()
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

add_library(PanelQml OBJECT panel.cpp panel.h)
target_link_libraries(PanelQml PUBLIC PitchShifter::Core Qt6::Core)

add_executable(pitchshifter-qml WIN32 main.cpp panel.qrc)
target_link_libraries(pitchshifter-qml PRIVATE PanelQml Qt6::Quick Qt6::QuickControls2)
install(TARGETS pitchshifter-qml RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(BUILD_TESTS)
    find_package(Qt6 6.2 COMPONENTS Test QUIET)
endif()
if(BUILD_TESTS AND Qt6Test_FOUND)
    # Clicks through the real QML without a display, saving presets in its own directory
    add_executable(qml_check ${CMAKE_SOURCE_DIR}/tests/qml_check.cpp panel.qrc)
    target_link_libraries(qml_check PRIVATE PanelQml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
    file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml_check)
    add_test(NAME qml_check COMMAND qml_check WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml_check)
    set_tests_properties(qml_check PROPERTIES ENVIRONMENT
        "PITCHSHIFTER_DATA=.;QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
endif()

## In ALL, so every build ends with the panel open. Not on CI, which has no
## display, and "|| true" because a panel that can't start isn't a failed build.
if(OPEN_GUI_AFTER_BUILD AND NOT WIN32 AND NOT DEFINED ENV{CI})
    set(RUN_GUI_IN_ALL ALL)
endif()
if(NOT WIN32)
    add_custom_target(run-gui ${RUN_GUI_IN_ALL}
        COMMAND pitchshifter-qml || true
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        USES_TERMINAL
    )
    if(TARGET PitchShifter)
        add_dependencies(run-gui PitchShifter)   # a failed compile opens nothing
    endif()
endif()
