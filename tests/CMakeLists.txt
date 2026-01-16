cmake_minimum_required(VERSION 3.16)

# Enable testing
enable_testing()

# Find Qt6 Test component
find_package(Qt6 REQUIRED COMPONENTS Core Sql Test)

# Include directories for tests
set(TEST_INCLUDE_DIRS
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/db
)

# Database Manager source files (needed for tests)
set(DB_SOURCES
    ${CMAKE_SOURCE_DIR}/src/db/DatabaseManager.cpp
    ${CMAKE_SOURCE_DIR}/src/db/DatabaseManager.h
)

# DataGenerator source files (needed for generator tests)
set(GENERATOR_SOURCES
    ${CMAKE_SOURCE_DIR}/src/db/DataGenerator.cpp
    ${CMAKE_SOURCE_DIR}/src/db/DataGenerator.h
)

# Property tests for DatabaseManager
add_executable(tst_database_properties
    property/tst_database_properties.cpp
    ${DB_SOURCES}
    ${CMAKE_SOURCE_DIR}/resources/resources.qrc
)

target_include_directories(tst_database_properties PRIVATE ${TEST_INCLUDE_DIRS})

target_link_libraries(tst_database_properties PRIVATE
    Qt6::Core
    Qt6::Sql
    Qt6::Test
)

# Add test to CTest
add_test(NAME DatabaseProperties COMMAND tst_database_properties)

# Set test properties for better output
set_tests_properties(DatabaseProperties PROPERTIES
    TIMEOUT 120
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)


# Property tests for DataGenerator
add_executable(tst_generator_properties
    property/tst_generator_properties.cpp
    ${DB_SOURCES}
    ${GENERATOR_SOURCES}
    ${CMAKE_SOURCE_DIR}/resources/resources.qrc
)

target_include_directories(tst_generator_properties PRIVATE ${TEST_INCLUDE_DIRS})

target_link_libraries(tst_generator_properties PRIVATE
    Qt6::Core
    Qt6::Sql
    Qt6::Test
)

# Add test to CTest
add_test(NAME GeneratorProperties COMMAND tst_generator_properties)

# Set test properties for better output
set_tests_properties(GeneratorProperties PROPERTIES
    TIMEOUT 120
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)


# Property tests for Model/View behavior
add_executable(tst_model_properties
    property/tst_model_properties.cpp
    ${DB_SOURCES}
    ${CMAKE_SOURCE_DIR}/resources/resources.qrc
)

target_include_directories(tst_model_properties PRIVATE ${TEST_INCLUDE_DIRS})

target_link_libraries(tst_model_properties PRIVATE
    Qt6::Core
    Qt6::Sql
    Qt6::Test
)

# Add test to CTest
add_test(NAME ModelProperties COMMAND tst_model_properties)

# Set test properties for better output
set_tests_properties(ModelProperties PROPERTIES
    TIMEOUT 120
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
