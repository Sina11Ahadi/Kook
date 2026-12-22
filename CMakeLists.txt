cmake_minimum_required(VERSION 3.22)
project(Kook VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(KOOK_BUILD_APP "Build the Qt 6 QML desktop application" ON)
option(KOOK_BUILD_TESTS "Build unit tests" ON)
option(KOOK_BUILD_TOOLS "Build command-line analysis tools" ON)

add_subdirectory(core)

if(KOOK_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(KOOK_BUILD_TOOLS)
    add_subdirectory(tools)
endif()

if(KOOK_BUILD_APP)
    find_package(Qt6 6.4 QUIET COMPONENTS Quick QuickControls2 Multimedia LinguistTools)
    if(Qt6_FOUND)
        add_subdirectory(app)
    else()
        message(WARNING "Qt 6 (Quick, QuickControls2, Multimedia, LinguistTools) not found. Skipping app build. Run scripts/install-deps-ubuntu.sh to install dependencies.")
    endif()
endif()
