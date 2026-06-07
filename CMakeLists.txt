cmake_minimum_required(VERSION 3.16)
project(LingYiLO VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Win7 兼容：Qt 5.15.2
find_package(Qt5 5.15 REQUIRED COMPONENTS
    Core Widgets Network Sql Multimedia
)

set(SOURCES
    src/main.cpp
    src/app/Application.cpp
    src/app/SettingsManager.cpp
    src/core/AiClient.cpp
    src/core/IdleWatcher.cpp
    src/core/ScreenCapture.cpp
    src/core/WindowWatcher.cpp
    src/core/Pipeline.cpp
    src/storage/LocalDb.cpp
    src/storage/TemplateStore.cpp
    src/ui/FloatBall.cpp
    src/ui/MainPanel.cpp
    src/ui/BubbleNotify.cpp
    src/ui/ChatView.cpp
    src/ui/DiagnosisView.cpp
    src/ui/SettingsDialog.cpp
    src/ui/HistoryWindow.cpp
    src/ui/DevLoginDialog.cpp
    src/ui/TemplateListWindow.cpp
    src/ui/TemplateEditorWindow.cpp
    src/ui/WindowPickerWindow.cpp
)

add_executable(LingYiLO WIN32 ${SOURCES} resources/resources.qrc)

target_include_directories(LingYiLO PRIVATE src)

target_link_libraries(LingYiLO PRIVATE
    Qt5::Core Qt5::Widgets Qt5::Network Qt5::Sql Qt5::Multimedia
)

if(WIN32)
    target_sources(LingYiLO PRIVATE
        src/platform/win/GlobalHook.cpp
        src/platform/win/WindowCapture.cpp
        src/platform/win/UiaFiller.cpp
    )
    target_link_libraries(LingYiLO PRIVATE user32 gdi32 dwmapi ole32 oleacc uiautomationcore)
    target_compile_options(LingYiLO PRIVATE /utf-8)
endif()

if(APPLE)
    target_sources(LingYiLO PRIVATE
        src/platform/mac/GlobalHook.cpp
        src/platform/mac/WindowCapture.cpp
    )
    target_link_libraries(LingYiLO PRIVATE "-framework AppKit" "-framework ApplicationServices")
endif()
