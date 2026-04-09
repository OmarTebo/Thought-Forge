cmake_minimum_required(VERSION 3.16)
project(ThoughtForge VERSION 1.0.0 LANGUAGES CXX)

# Require C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable Qt's auto-generation tools
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

# Tell CMake where MSYS2 Qt6 is
set(CMAKE_PREFIX_PATH "D:/Software/msys2/ucrt64")

# Find Qt6 (Requiring at least 6.10 as requested)
find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Widgets WebEngineWidgets)

# Source files
set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/VaultEngine.cpp
    src/SidebarExplorer.cpp
    src/WorkspaceArea.cpp
    src/WikiLinkCompleter.cpp
    include/MainWindow.h
    include/VaultEngine.h
    include/SidebarExplorer.h
    include/WorkspaceArea.h
    include/WikiLinkCompleter.h
)

add_executable(ThoughtForge WIN32 ${SOURCES})

target_include_directories(ThoughtForge PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(ThoughtForge PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::WebEngineWidgets
)

