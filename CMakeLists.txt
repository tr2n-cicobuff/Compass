# Compass — build.
# compass_core is the windowless logic (a static library) used by both the app and the tests,
# so core is compiled only once.

cmake_minimum_required(VERSION 3.19)
project(Compass VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(COMPASS_BUILD_TESTS "Build unit tests" ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets Network)

# Common settings for all targets.
add_library(compass_options INTERFACE)
target_compile_definitions(compass_options INTERFACE
    QT_USE_QSTRINGBUILDER          # string concatenation with + without intermediate copies
    QT_NO_URL_CAST_FROM_STRING
    QT_DISABLE_DEPRECATED_BEFORE=0x060400)
if(MSVC)
    target_compile_options(compass_options INTERFACE /utf-8 /W4)
else()
    target_compile_options(compass_options INTERFACE -Wall -Wextra)
endif()

# ---- core: data and logic ----
add_library(compass_core STATIC
    src/core/Models.h src/core/Models.cpp
    src/core/AppData.h src/core/AppData.cpp
    src/core/Storage.h src/core/Storage.cpp
    src/core/LegacyImport.h src/core/LegacyImport.cpp
    src/core/TaskLogic.h src/core/TaskLogic.cpp
    src/core/MoodStats.h src/core/MoodStats.cpp
    src/core/Phrases.h src/core/Phrases.cpp
    src/core/NotesLogic.h src/core/NotesLogic.cpp
    src/core/ReviewLogic.h src/core/ReviewLogic.cpp
    src/core/ImageStore.h src/core/ImageStore.cpp
    src/core/SectionLogic.h src/core/SectionLogic.cpp
    src/core/HomeLogic.h src/core/HomeLogic.cpp
    src/core/NotifyLogic.h src/core/NotifyLogic.cpp
    src/core/Backup.h src/core/Backup.cpp)
target_include_directories(compass_core PUBLIC src)
# The version number goes into one generated header, used by both the about card and main.cpp.
configure_file(src/app/Version.h.in ${CMAKE_BINARY_DIR}/generated/app/Version.h @ONLY)
target_include_directories(compass_core PUBLIC ${CMAKE_BINARY_DIR}/generated)
target_link_libraries(compass_core PUBLIC Qt6::Core Qt6::Gui compass_options)

# ---- UI: also a library, so GUI tests can create real windows ----
qt_add_library(compass_ui STATIC
    # window frame
    src/ui/Theme.h src/ui/Theme.cpp
    src/ui/Pages.h
    src/ui/TitleBar.h src/ui/TitleBar.cpp
    src/ui/Sidebar.h src/ui/Sidebar.cpp
    src/ui/MainWindow.h src/ui/MainWindow.cpp
    src/ui/WindowResizer.h src/ui/WindowResizer.cpp
    src/ui/Header.h src/ui/Header.cpp
    src/ui/MascotArt.h
    # widgets
    src/ui/widgets/Kit.h src/ui/widgets/Kit.cpp
    src/ui/widgets/TaskRow.h src/ui/widgets/TaskRow.cpp
    src/ui/widgets/MonthGrid.h src/ui/widgets/MonthGrid.cpp
    src/ui/widgets/DatePickerPopup.h src/ui/widgets/DatePickerPopup.cpp
    src/ui/widgets/Chips.h src/ui/widgets/Chips.cpp
    src/ui/widgets/MascotWidget.h src/ui/widgets/MascotWidget.cpp
    src/ui/widgets/SkyClock.h src/ui/widgets/SkyClock.cpp
    src/ui/widgets/MoodWidgets.h src/ui/widgets/MoodWidgets.cpp
    src/ui/widgets/AutoTextEdit.h src/ui/widgets/AutoTextEdit.cpp
    src/ui/widgets/SimpleList.h src/ui/widgets/SimpleList.cpp
    src/ui/widgets/ReviewForm.h src/ui/widgets/ReviewForm.cpp
    src/ui/widgets/ReviewCard.h src/ui/widgets/ReviewCard.cpp
    src/ui/widgets/HomeWidgets.h src/ui/widgets/HomeWidgets.cpp
    src/ui/widgets/ToggleSwitch.h src/ui/widgets/ToggleSwitch.cpp
    src/ui/dialogs/CheckupDialog.h src/ui/dialogs/CheckupDialog.cpp
    # pages
    src/ui/pages/PageBase.h src/ui/pages/PageBase.cpp
    src/ui/pages/PlaceholderPage.h src/ui/pages/PlaceholderPage.cpp
    src/ui/pages/HomePage.h src/ui/pages/HomePage.cpp
    src/ui/pages/TasksPage.h src/ui/pages/TasksPage.cpp
    src/ui/pages/CalendarPage.h src/ui/pages/CalendarPage.cpp
    src/ui/pages/MoodPage.h src/ui/pages/MoodPage.cpp
    src/ui/pages/JournalPage.h src/ui/pages/JournalPage.cpp
    src/ui/pages/ProjectsPage.h src/ui/pages/ProjectsPage.cpp
    src/ui/pages/ReviewsPage.h src/ui/pages/ReviewsPage.cpp
    src/ui/pages/HomeEditorPage.h src/ui/pages/HomeEditorPage.cpp
    src/ui/pages/SettingsPage.h src/ui/pages/SettingsPage.cpp
    src/ui/pages/CustomizationPanel.h src/ui/pages/CustomizationPanel.cpp
    src/ui/pages/HelpPanel.h src/ui/pages/HelpPanel.cpp
    src/ui/pages/SectionBuilderPage.h src/ui/pages/SectionBuilderPage.cpp
    src/ui/pages/CustomSectionPage.h src/ui/pages/CustomSectionPage.cpp)
# System: tray, autostart, single instance. Network is needed for QLocalServer.
target_sources(compass_ui PRIVATE
    src/system/Tray.h src/system/Tray.cpp
    src/system/Autostart.h src/system/Autostart.cpp
    src/system/SingleInstance.h src/system/SingleInstance.cpp)
target_link_libraries(compass_ui PUBLIC compass_core Qt6::Widgets Qt6::Network)
# Fonts and the icon are embedded in the binary. qt_add_resources makes sure
# the static library's resources are linked into both the app and the tests.
qt_add_resources(compass_ui "compass_resources"
    PREFIX "/"
    BASE resources
    FILES
        resources/icons/compass.png
        resources/phrases.json
        resources/fonts/IBMPlexSans-Regular.ttf
        resources/fonts/IBMPlexSans-Medium.ttf
        resources/fonts/IBMPlexSans-SemiBold.ttf
        resources/fonts/IBMPlexMono-Regular.ttf
        resources/fonts/IBMPlexMono-Medium.ttf
        resources/fonts/IBMPlexMono-Bold.ttf
        resources/fonts/PressStart2P-Regular.ttf)

# ---- application ----
set(APP_SOURCES src/main.cpp)
if(WIN32)
    # Icon and version in the .exe properties; the .rc is generated from a template with the version number.
    configure_file(resources/compass.rc.in ${CMAKE_BINARY_DIR}/generated/compass.rc @ONLY)
    list(APPEND APP_SOURCES ${CMAKE_BINARY_DIR}/generated/compass.rc)
endif()
qt_add_executable(Compass WIN32 ${APP_SOURCES})
target_link_libraries(Compass PRIVATE compass_ui)

# ---- ready-to-ship folder: cmake --build . --target deploy ----
# Puts Compass.exe and all required Qt DLLs (windeployqt) into deploy/Compass and packs a zip.
# The target is not part of the normal build; it runs only when named.
if(WIN32)
    find_program(WINDEPLOYQT windeployqt HINTS "${Qt6_DIR}/../../../bin")
    if(WINDEPLOYQT)
        set(DEPLOY_DIR ${CMAKE_BINARY_DIR}/deploy/Compass)
        add_custom_target(deploy
            COMMAND ${CMAKE_COMMAND} -E rm -rf ${CMAKE_BINARY_DIR}/deploy
            COMMAND ${CMAKE_COMMAND} -E make_directory ${DEPLOY_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:Compass> ${DEPLOY_DIR}
            COMMAND ${WINDEPLOYQT} --release --no-translations --no-system-d3d-compiler
                    --no-opengl-sw ${DEPLOY_DIR}/$<TARGET_FILE_NAME:Compass>
            COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_SOURCE_DIR}/LICENSE ${DEPLOY_DIR}
            COMMAND ${CMAKE_COMMAND} -E chdir ${CMAKE_BINARY_DIR}/deploy
                    ${CMAKE_COMMAND} -E tar cf Compass-${PROJECT_VERSION}-windows.zip --format=zip Compass
            DEPENDS Compass
            COMMENT "Packing Compass ${PROJECT_VERSION} with windeployqt"
            VERBATIM)
    else()
        message(STATUS "windeployqt not found: the deploy target is unavailable")
    endif()
endif()

# ---- tests ----
if(COMPASS_BUILD_TESTS)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    enable_testing()
    # Logic tests: core only, no windows.
    foreach(name tst_storage tst_legacyimport tst_tasklogic tst_moodstats tst_phrases tst_notes tst_reviewlogic tst_sectionlogic tst_homelogic tst_notifylogic tst_backup)
        qt_add_executable(${name} tests/${name}.cpp)
        target_link_libraries(${name} PRIVATE compass_core Qt6::Test)
        target_compile_definitions(${name} PRIVATE COMPASS_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
        add_test(NAME ${name} COMMAND ${name})
    endforeach()
    # GUI tests: create real windows and click buttons.
    # The offscreen platform renders windows in memory; no display needed.
    foreach(name tst_mainwindow tst_layout_gui tst_tasks_gui tst_mood_gui tst_sections_gui tst_home_gui tst_custom_gui tst_system tst_settings_gui tst_screenshots)
        qt_add_executable(${name} tests/${name}.cpp)
        target_link_libraries(${name} PRIVATE compass_ui Qt6::Test)
        add_test(NAME ${name} COMMAND ${name} -platform offscreen)
    endforeach()
endif()
