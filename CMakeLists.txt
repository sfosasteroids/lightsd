cmake_minimum_required(VERSION 3.10)
project(lightsd VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

include(GNUInstallDirs)
find_package(Qt5 REQUIRED COMPONENTS Core DBus)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GIO REQUIRED IMPORTED_TARGET gio-2.0)
pkg_check_modules(MLITE REQUIRED IMPORTED_TARGET mlite5)

set(LIGHTSD_DATADIR ${CMAKE_INSTALL_FULL_DATADIR}/lightsd)
set(LIGHTSD_SYSCONFDIR ${CMAKE_INSTALL_FULL_SYSCONFDIR}/lightsd)

add_executable(lightsd
    src/main.cpp
    src/config.h
    src/description.cpp
    src/backend.cpp
    src/backends/sysfsframebackend.cpp
    src/backends/sysfsfilesbackend.cpp
    src/backends/ledsclassbackend.cpp
    src/effects/effect.cpp
    src/effects/metereffect.cpp
    src/effects/sequenceeffect.cpp
    src/effects/sweepeffect.cpp
    src/effects/randomeffect.cpp
    src/effects/filleffect.cpp
    src/effects/pulseeffect.cpp
    src/effects/holdeffect.cpp
    src/effects/frameseffect.cpp
    src/effects/rastereffect.cpp
    src/effects/chaineffect.cpp
    src/output.cpp
    src/settings.cpp
    src/sources/dbusmonitor.cpp
    src/sources/powersource.cpp
    src/sources/motionsource.cpp
    src/sources/notificationsource.cpp
    src/sources/callsource.cpp
    src/sources/keepalive.cpp
    src/engine.cpp
    src/service.cpp
)
target_include_directories(lightsd PRIVATE src)
target_compile_definitions(lightsd PRIVATE
    LIGHTSD_DATADIR="${LIGHTSD_DATADIR}"
    LIGHTSD_SYSCONFDIR="${LIGHTSD_SYSCONFDIR}"
    LIGHTSD_VERSION="${PROJECT_VERSION}"
    QT_NO_KEYWORDS)
target_link_libraries(lightsd PRIVATE Qt5::Core Qt5::DBus PkgConfig::GIO PkgConfig::MLITE)

install(TARGETS lightsd RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(PROGRAMS data/lightsd-permissions DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}/lightsd)
install(FILES systemd/lightsd.service DESTINATION lib/systemd/user)
install(FILES systemd/lightsd-permissions.service DESTINATION lib/systemd/system)
install(DIRECTORY DESTINATION ${LIGHTSD_DATADIR}/devices)
install(FILES settings/lights.json DESTINATION ${CMAKE_INSTALL_DATADIR}/jolla-settings/entries)
install(FILES settings/LightsPage.qml settings/LightsEventSection.qml DESTINATION ${CMAKE_INSTALL_DATADIR}/jolla-settings/pages/lights)
