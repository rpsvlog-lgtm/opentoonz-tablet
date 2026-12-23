cmake_minimum_required(VERSION 3.21)

project(OpenToonzMobile VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Quick
    QuickControls2
    OpenGL
)

qt_standard_project_setup(REQUIRES 6.5)

set(APP_SOURCES
    src/main.cpp
    src/engine/BrushEngine.h
    src/engine/BrushEngine.cpp
    src/engine/CanvasRenderer.h
    src/engine/CanvasRenderer.cpp
    src/engine/CanvasView.h
    src/engine/CanvasView.cpp
    src/input/StylusTracker.h
)

qt_add_executable(opentoonz_tablet
    ${APP_SOURCES}
)

if(ANDROID)
    set_target_properties(opentoonz_tablet PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        QT_ANDROID_ABIS "arm64-v8a"
        QT_ANDROID_MIN_SDK_VERSION 30
        QT_ANDROID_TARGET_SDK_VERSION 34
    )
endif()

qt_add_qml_module(opentoonz_tablet
    URI OpenToonzMobile
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/CanvasView.qml
    RESOURCES
        qml/components/icons/brush.svg
        qml/components/icons/eraser.svg
        qml/components/icons/onion-skin.svg
        qml/components/icons/play.svg
        qml/components/icons/redo.svg
        qml/components/icons/undo.svg
)

target_include_directories(opentoonz_tablet PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

target_link_libraries(opentoonz_tablet PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::OpenGL
)
