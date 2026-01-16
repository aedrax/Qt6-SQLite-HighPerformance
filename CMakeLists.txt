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

# =============================================================================
# RPATH Configuration for bundled Qt libraries
# =============================================================================
# Set RPATH to look for libraries relative to executable
set_target_properties(Qt6SQLiteDemo PROPERTIES
    INSTALL_RPATH "$ORIGIN/../lib"
    BUILD_WITH_INSTALL_RPATH FALSE
    SKIP_BUILD_RPATH FALSE
)

# Enable testing and add tests subdirectory
option(BUILD_TESTS "Build tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# =============================================================================
# Installation Configuration
# =============================================================================
include(GNUInstallDirs)

# Define library and plugin directories for deployment
set(DEPLOY_LIB_DIR "lib")
set(DEPLOY_PLUGIN_DIR "plugins")

# Install the main executable (assign to 'application' component)
install(TARGETS Qt6SQLiteDemo
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    COMPONENT application
)

# Install resources (schema.sql for reference)
install(FILES resources/schema.sql
    DESTINATION ${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}
    COMPONENT application
)

# =============================================================================
# Qt Runtime Dependencies Deployment
# =============================================================================
# Get the actual Qt6 installation directory from the found package
get_target_property(_qt6_core_location Qt6::Core LOCATION)
get_filename_component(_qt6_lib_dir "${_qt6_core_location}" DIRECTORY)
get_filename_component(_qt6_root_dir "${_qt6_lib_dir}" DIRECTORY)

message(STATUS "Qt6 library directory: ${_qt6_lib_dir}")
message(STATUS "Qt6 root directory: ${_qt6_root_dir}")

# Store Qt paths for use in install scripts
set(QT6_LIB_DIR "${_qt6_lib_dir}" CACHE INTERNAL "Qt6 library directory")
set(QT6_ROOT_DIR "${_qt6_root_dir}" CACHE INTERNAL "Qt6 root directory")
set(QT6_PLUGIN_DIR "${_qt6_root_dir}/plugins" CACHE INTERNAL "Qt6 plugins directory")

# Create deployment script that copies Qt libraries directly from Qt installation
set(DEPLOY_SCRIPT "${CMAKE_CURRENT_BINARY_DIR}/deploy_qt_libs.cmake")
file(WRITE ${DEPLOY_SCRIPT} "
message(STATUS \"Deploying Qt6 libraries from: ${QT6_LIB_DIR}\")

# List of Qt6 libraries to deploy
set(_qt_libs
    \"libQt6Core.so.6\"
    \"libQt6Gui.so.6\"
    \"libQt6Widgets.so.6\"
    \"libQt6Sql.so.6\"
    \"libQt6DBus.so.6\"
    \"libQt6XcbQpa.so.6\"
    \"libQt6OpenGL.so.6\"
)

# Copy Qt libraries
foreach(_lib \${_qt_libs})
    set(_src \"${QT6_LIB_DIR}/\${_lib}\")
    if(EXISTS \"\${_src}\")
        message(STATUS \"Deploying: \${_lib}\")
        file(INSTALL \"\${_src}\"
            DESTINATION \"\${CMAKE_INSTALL_PREFIX}/${DEPLOY_LIB_DIR}\"
            FOLLOW_SYMLINK_CHAIN
        )
    else()
        message(STATUS \"Skipping (not found): \${_lib}\")
    endif()
endforeach()

# Copy ICU libraries if they exist in Qt directory
file(GLOB _icu_libs \"${QT6_LIB_DIR}/libicu*.so*\")
foreach(_lib \${_icu_libs})
    get_filename_component(_lib_name \"\${_lib}\" NAME)
    message(STATUS \"Deploying ICU: \${_lib_name}\")
    file(INSTALL \"\${_lib}\"
        DESTINATION \"\${CMAKE_INSTALL_PREFIX}/${DEPLOY_LIB_DIR}\"
        FOLLOW_SYMLINK_CHAIN
    )
endforeach()

# Copy Qt plugins
set(_plugin_types platforms sqldrivers imageformats xcbglintegrations wayland-shell-integration)
foreach(_plugin_type \${_plugin_types})
    set(_plugin_src \"${QT6_PLUGIN_DIR}/\${_plugin_type}\")
    if(EXISTS \"\${_plugin_src}\")
        message(STATUS \"Deploying plugins: \${_plugin_type}\")
        file(INSTALL \"\${_plugin_src}\"
            DESTINATION \"\${CMAKE_INSTALL_PREFIX}/${DEPLOY_PLUGIN_DIR}\"
            USE_SOURCE_PERMISSIONS
        )
    endif()
endforeach()
")

install(SCRIPT ${DEPLOY_SCRIPT} COMPONENT application)

# Create qt.conf file at configure time and install it
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/qt.conf"
"[Paths]
Prefix=..
Libraries=lib
Plugins=plugins
")

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/qt.conf"
    DESTINATION ${CMAKE_INSTALL_BINDIR}
    COMPONENT application
)

# =============================================================================
# CPack Configuration - Common Settings
# =============================================================================
include(InstallRequiredSystemLibraries)

set(CPACK_PACKAGE_NAME "Qt6SQLiteDemo")
set(CPACK_PACKAGE_VENDOR "Organization Name")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Qt6 SQLite High-Performance Demo Application")
set(CPACK_PACKAGE_DESCRIPTION "A reference implementation showing how to efficiently display, scroll, and query 5 million records in SQLite without blocking the UI or consuming excessive memory.")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH ${PROJECT_VERSION_PATCH})
set(CPACK_PACKAGE_INSTALL_DIRECTORY ${CPACK_PACKAGE_NAME})
set(CPACK_PACKAGE_CONTACT "paulsorensen5@gmail.com")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/README.md")

# =============================================================================
# CPack DEB Generator Configuration
# =============================================================================
set(CPACK_DEBIAN_PACKAGE_NAME "qt6sqlitedemo")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Paul Sorensen <paulsorensen5@gmail.com>")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "https://github.com/aedrax/Qt6-SQLite-HighPerformance.git")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)  # Auto-detect shared library dependencies
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)  # Use standard naming: <name>_<version>-<release>_<arch>.deb

# =============================================================================
# CPack Archive (TGZ) Generator Configuration
# =============================================================================
set(CPACK_ARCHIVE_COMPONENT_INSTALL OFF)
set(CPACK_ARCHIVE_FILE_NAME "${CPACK_PACKAGE_NAME}-${CPACK_PACKAGE_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")

# =============================================================================
# CPack IFW (Qt Installer Framework) Generator Configuration
# =============================================================================
# Hint paths for finding QtIFW tools
set(CPACK_IFW_ROOT "$ENV{HOME}/Qt/Tools/QtInstallerFramework/4.10" CACHE PATH "Qt Installer Framework root directory")
list(APPEND CMAKE_PREFIX_PATH "${CPACK_IFW_ROOT}")

set(CPACK_IFW_PACKAGE_NAME "Qt6SQLiteDemo")
set(CPACK_IFW_PACKAGE_TITLE "Qt6 SQLite Demo Installer")
set(CPACK_IFW_PACKAGE_PUBLISHER "Your Organization")
set(CPACK_IFW_PACKAGE_START_MENU_DIRECTORY "Qt6SQLiteDemo")
set(CPACK_IFW_PACKAGE_ICON "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.ico")
set(CPACK_IFW_PACKAGE_WINDOW_ICON "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.png")
set(CPACK_IFW_PACKAGE_WIZARD_STYLE "Modern")
set(CPACK_IFW_PACKAGE_MAINTENANCE_TOOL_NAME "MaintenanceTool")
set(CPACK_IFW_TARGET_DIRECTORY "@HomeDir@/${CPACK_PACKAGE_INSTALL_DIRECTORY}")

# =============================================================================
# Source Package Configuration
# =============================================================================
set(CPACK_SOURCE_GENERATOR "TGZ")
set(CPACK_SOURCE_IGNORE_FILES
    \.git/
    \.gitignore
    build/
    _build/
    \.kiro/
    \.vscode/
    ".*~$"
    "\\.swp$"
)
set(CPACK_VERBATIM_VARIABLES YES)

# =============================================================================
# Generator Selection
# =============================================================================
# Default generators (can be overridden with -G on command line)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(CPACK_GENERATOR "TGZ;DEB")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(CPACK_GENERATOR "TGZ;IFW")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    set(CPACK_GENERATOR "TGZ;DragNDrop")
endif()

# =============================================================================
# CPackIFW Component Configuration
# =============================================================================
# Define components BEFORE including CPack for IFW
include(CPackComponent)

cpack_add_component(application
    DISPLAY_NAME "Qt6 SQLite Demo Application"
    DESCRIPTION "The main application executable and required files"
    REQUIRED
)

# Include CPack module (must be after component definitions)
include(CPack)

# Configure IFW-specific component settings
include(CPackIFW OPTIONAL)
if(COMMAND cpack_ifw_configure_component)
    cpack_ifw_configure_component(application
        DISPLAY_NAME "Qt6 SQLite Demo"
        DESCRIPTION "High-performance SQLite demo with Qt6"
        SORTING_PRIORITY 100
        DEFAULT TRUE
    )
endif()
