cmake_minimum_required(VERSION 3.16)
project(OrcaAudit LANGUAGES CXX)

if(WIN32)
    enable_language(RC)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network Concurrent Sql)

set(ORCAAUDIT_HEADERS
    src/core/types.h
    src/core/utils.h
    src/core/net.h
    src/core/scanner.h
    src/core/checks.h
    src/core/httpclient.h
    src/core/report.h
    src/core/storage.h
    src/core/proxy.h
    src/core/tls.h
    src/core/traceroute.h
    src/core/dns.h
    src/core/snmp.h
    src/core/smb.h
    src/core/checkrules.h
    src/core/workspace.h
    src/core/labs.h
    src/core/checkplugin.h
    src/core/builtinplugins.h
    src/core/plugins.h
    src/core/wireless.h
    src/ui/theme.h
    src/ui/navmodel.h
    src/ui/logpanel.h
    src/ui/scanworker.h
    src/ui/tabs.h
    src/ui/mainwindow.h
)

set(ORCAAUDIT_SOURCES
    src/main.cpp
    src/core/types.cpp
    src/core/utils.cpp
    src/core/net.cpp
    src/core/scanner.cpp
    src/core/checks.cpp
    src/core/httpclient.cpp
    src/core/report.cpp
    src/core/storage.cpp
    src/core/proxy.cpp
    src/core/tls.cpp
    src/core/traceroute.cpp
    src/core/dns.cpp
    src/core/snmp.cpp
    src/core/smb.cpp
    src/core/checkrules.cpp
    src/core/workspace.cpp
    src/core/labs.cpp
    src/core/builtinplugins.cpp
    src/core/plugins.cpp
    src/core/wireless.cpp
    src/ui/theme.cpp
    src/ui/navmodel.cpp
    src/ui/logpanel.cpp
    src/ui/scanworker.cpp
    src/ui/tabs.cpp
    src/ui/mainwindow.cpp
    app.qrc
)

if(WIN32)
    list(APPEND ORCAAUDIT_SOURCES app.rc)
endif()

add_executable(OrcaAudit WIN32 ${ORCAAUDIT_SOURCES} ${ORCAAUDIT_HEADERS})
target_include_directories(OrcaAudit PRIVATE src)
if(WIN32)
    target_compile_definitions(OrcaAudit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()
target_link_libraries(OrcaAudit PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Concurrent
    Qt6::Sql
)

if(WIN32)
    target_link_libraries(OrcaAudit PRIVATE ws2_32 iphlpapi wlanapi bthprops)
endif()

set_target_properties(OrcaAudit PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# Установка в Linux: программа в /usr/bin, ярлык и иконка — в общие каталоги.
if(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    install(TARGETS OrcaAudit RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
    install(FILES packaging/orcaaudit.desktop
            DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
    install(FILES packaging/orcaaudit.png
            DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps"
            RENAME orcaaudit.png)
endif()
