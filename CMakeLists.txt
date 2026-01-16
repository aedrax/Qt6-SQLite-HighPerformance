cmake_minimum_required(VERSION 3.16)
project(Qt6SQLiteDemo VERSION 1.0 LANGUAGES CXX)

# C++20 requirement
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt6 auto-processing
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find Qt6 components
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql)

# Source files
set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/db/DatabaseManager.cpp
    src/db/DatabaseManager.h
    src/db/DataGenerator.cpp
    src/db/DataGenerator.h
)

# Resource files
set(RESOURCES
    resources/resources.qrc
)

# Create executable
add_executable(Qt6SQLiteDemo ${SOURCES} ${RESOURCES})

# Link Qt6 libraries
target_link_libraries(Qt6SQLiteDemo PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
)

# Include directories
target_include_directories(Qt6SQLiteDemo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/db
)

# Enable testing and add tests subdirectory
option(BUILD_TESTS "Build tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
