QT += core gui qml quick quickcontrols2 dbus network

CONFIG += c++17 release
TARGET = citrus
TEMPLATE = app

INCLUDEPATH += /usr/include/LayerShellQt
LIBS += -lLayerShellQtInterface

HEADERS += \
    src/backend.h \
    src/cli.h \
    src/converter.h \
    src/filepicker.h \
    src/overlay.h \
    src/portalfilepicker.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/backend.cpp \
    src/cli.cpp \
    src/converter.cpp \
    src/overlay.cpp \
    src/portalfilepicker.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
