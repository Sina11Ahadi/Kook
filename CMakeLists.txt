cmake_minimum_required(VERSION 3.22)
project(Kook VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(ANDROID)
    set(_default_desktop_extras OFF)
else()
    set(_default_desktop_extras ON)
endif()

option(KOOK_BUILD_APP "Build the Qt 6 QML application" ON)
option(KOOK_BUILD_TESTS "Build unit tests" ${_default_desktop_extras})
option(KOOK_BUILD_TOOLS "Build command-line analysis tools" ${_default_desktop_extras})

add_subdirectory(core)

if(KOOK_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(KOOK_BUILD_TOOLS)
    add_subdirectory(tools)
endif()

if(KOOK_BUILD_APP)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Multimedia LinguistTools)
    find_package(Qt6 6.4 QUIET COMPONENTS Svg)
    add_subdirectory(app)
endif()

if(NOT ANDROID)
    include(GNUInstallDirs)
    if(KOOK_BUILD_TOOLS)
        install(TARGETS kook_analyze RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    endif()

    set(CPACK_PACKAGE_NAME "kook")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Santur tuner specialized for Persian dastgahs and Western keys")
    set(CPACK_GENERATOR "DEB")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Sina11Ahadi <sinaahadi1383@gmail.com>")
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6quick6, libqt6multimedia6, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-dialogs")
    include(CPack)
endif()
