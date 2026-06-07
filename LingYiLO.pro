QT += core widgets network sql multimedia
CONFIG += c++17
TARGET = LingYiLO
TEMPLATE = app

# Windows 7+ API support
win32:DEFINES += _WIN32_WINNT=0x0601 WINVER=0x0601

SOURCES += \
    src/main.cpp \
    src/app/Application.cpp \
    src/app/SettingsManager.cpp \
    src/core/AiClient.cpp \
    src/core/IdleWatcher.cpp \
    src/core/ScreenCapture.cpp \
    src/core/WindowWatcher.cpp \
    src/core/Pipeline.cpp \
    src/storage/LocalDb.cpp \
    src/storage/TemplateStore.cpp \
    src/ui/FloatBall.cpp \
    src/ui/MainPanel.cpp \
    src/ui/BubbleNotify.cpp \
    src/ui/ChatView.cpp \
    src/ui/DiagnosisView.cpp \
    src/ui/SettingsDialog.cpp \
    src/ui/HistoryWindow.cpp \
    src/ui/WindowPickerWindow.cpp \
    src/ui/TemplateEditorWindow.cpp \
    src/ui/TemplateListWindow.cpp \
    src/ui/DevLoginDialog.cpp \
    src/ui/PluginContainer.cpp

HEADERS += \
    src/app/Application.h \
    src/app/SettingsManager.h \
    src/core/AiClient.h \
    src/core/IdleWatcher.h \
    src/core/ScreenCapture.h \
    src/core/WindowWatcher.h \
    src/core/Pipeline.h \
    src/storage/LocalDb.h \
    src/storage/TemplateStore.h \
    src/ui/FloatBall.h \
    src/ui/MainPanel.h \
    src/ui/BubbleNotify.h \
    src/ui/ChatView.h \
    src/ui/DiagnosisView.h \
    src/ui/SettingsDialog.h \
    src/ui/HistoryWindow.h \
    src/ui/WindowPickerWindow.h \
    src/ui/TemplateEditorWindow.h \
    src/ui/TemplateListWindow.h \
    src/ui/DevLoginDialog.h \
    src/ui/PluginContainer.h \
    src/ui/LyStyle.h

INCLUDEPATH += src
RESOURCES += resources/resources.qrc
