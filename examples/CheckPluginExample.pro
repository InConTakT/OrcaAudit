# Учебный пример динамически загружаемого плагина дополнительной проверки.

TEMPLATE = lib
CONFIG += plugin c++17
CONFIG -= app_bundle

TARGET = examplecheck
DESTDIR = $$PWD

# Интерфейс объявлен в src/core/checkplugin.h (заголовочный, без линковки с приложением).
INCLUDEPATH += $$PWD/../src

QT += core

HEADERS += \
    $$PWD/exampleplugin.h

SOURCES += \
    $$PWD/exampleplugin.cpp
