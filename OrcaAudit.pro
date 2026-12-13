QT += core gui widgets network concurrent sql
CONFIG += c++17
win32:CONFIG -= console

TARGET = OrcaAudit
TEMPLATE = app
DESTDIR = $$PWD/bin

# Всё, что создаётся при сборке, лежит в одной папке build — корень проекта чистый.
OBJECTS_DIR = $$PWD/build/objects
MOC_DIR = $$PWD/build/moc
RCC_DIR = $$PWD/build/rcc

win32:DEFINES += WIN32_LEAN_AND_MEAN NOMINMAX
win32:QMAKE_LFLAGS += -static-libgcc -static-libstdc++

win32:LIBS += -lws2_32 -liphlpapi -lwlanapi -lbthprops

INCLUDEPATH += $$PWD/src

RESOURCES += app.qrc
win32:RC_FILE = app.rc

# В Linux программа ставится в /usr/bin, ярлык и иконка — в общие каталоги.
unix:!macx {
    target.path = /usr/bin
    desktop.files = packaging/orcaaudit.desktop
    desktop.path = /usr/share/applications
    icon.files = packaging/orcaaudit.png
    icon.path = /usr/share/icons/hicolor/256x256/apps
    INSTALLS += target desktop icon
}

HEADERS += \
    src/core/types.h \
    src/core/utils.h \
    src/core/net.h \
    src/core/scanner.h \
    src/core/checks.h \
    src/core/httpclient.h \
    src/core/report.h \
    src/core/storage.h \
    src/core/proxy.h \
    src/core/tls.h \
    src/core/traceroute.h \
    src/core/dns.h \
    src/core/snmp.h \
    src/core/smb.h \
    src/core/checkrules.h \
    src/core/workspace.h \
    src/core/labs.h \
    src/core/checkplugin.h \
    src/core/builtinplugins.h \
    src/core/plugins.h \
    src/core/wireless.h \
    src/ui/theme.h \
    src/ui/navmodel.h \
    src/ui/logpanel.h \
    src/ui/scanworker.h \
    src/ui/tabs.h \
    src/ui/mainwindow.h

SOURCES += \
    src/main.cpp \
    src/core/types.cpp \
    src/core/utils.cpp \
    src/core/net.cpp \
    src/core/scanner.cpp \
    src/core/checks.cpp \
    src/core/httpclient.cpp \
    src/core/report.cpp \
    src/core/storage.cpp \
    src/core/proxy.cpp \
    src/core/tls.cpp \
    src/core/traceroute.cpp \
    src/core/dns.cpp \
    src/core/snmp.cpp \
    src/core/smb.cpp \
    src/core/checkrules.cpp \
    src/core/workspace.cpp \
    src/core/labs.cpp \
    src/core/builtinplugins.cpp \
    src/core/plugins.cpp \
    src/core/wireless.cpp \
    src/ui/theme.cpp \
    src/ui/navmodel.cpp \
    src/ui/logpanel.cpp \
    src/ui/scanworker.cpp \
    src/ui/tabs.cpp \
    src/ui/mainwindow.cpp

# --- Статическая сборка (self-contained .exe) ---
# Активируется сама, когда Qt собран статически (QT_CONFIG += static).
# Тогда в exe попадают только те встроенные плагины, которые реально нужны,
# иначе qmake по умолчанию тянет все форматы картинок вместе с libtiff/libwebp
# и линковка падает.
win32:static {
    QTPLUGIN.platforms = qwindows
    QTPLUGIN.styles = qmodernwindowsstyle
    QTPLUGIN.imageformats = qico
    QTPLUGIN.sqldrivers = qsqlite
    QTPLUGIN.tls = qschannelbackend
    # Внутри exe не должно остаться зависимостей от DLL компилятора.
    QMAKE_LFLAGS += -static -static-libgcc -static-libstdc++ -Wl,--start-group
    QMAKE_LIBS += -Wl,--end-group
    # Библиотеки, которые нужны статическому Qt (шрифты, картинки, шифрование).
    # Повторяем их в конце, иначе линковщик не находит символы из-за порядка.
    LIBS += -lgraphite2 -lbz2 -luuid -lbcrypt -lpng -lpng16 -lz -lfreetype \
            -lharfbuzz -lglib-2.0 -lintl -lpcre2-8 -lpcre2-16 \
            -lbrotlidec -lbrotlicommon -lusp10 -ld2d1 -ldwrite -ld3d11 \
            -ldxgi -ldxguid -ld3d12 -luxtheme -latomic -lssl -lcrypto
}

